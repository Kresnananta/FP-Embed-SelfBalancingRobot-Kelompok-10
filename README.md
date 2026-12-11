# Self-Balancing Robot — Final Project Praktikum Sistem Tertanam

> Laporan resmi proyek akhir Praktikum Sistem Tertanam (Lab B401, FTEIC — ITS).  
> Untuk dokumentasi teknis mendalam (persamaan fisika, bedah kode per modul, peta register I2C, desain CAD/PCB v2, protokol WebSocket, dan hasil benchmark simulator), lihat **[TECHNICAL_DOCUMENTATION.md](TECHNICAL_DOCUMENTATION.md)**.

---

## 1. Judul & Identitas Kelompok
- **Judul Proyek:** Self-Balancing Robot Berbasis ESP32 dengan Sensor Fusion Madgwick AHRS, Kendali PID Dual-Core 500 Hz, dan Web Remote Landscape
- **Kelompok:** Kelompok 10
- **Anggota:**
  1. `Anak Agung Ngurah Agung Kresna Ananta` — `5024241085`
  2. `Yoga Andreas Hutajulu` — `5024241021`
  3. `Valian Tsaqif Hidayat` — `5024241070`

---

## 2. Latar Belakang & Tujuan
Self-Balancing Robot merupakan prototipe robot beroda dua yang bekerja berdasarkan prinsip *inverted pendulum* (bandul terbalik), yaitu sistem non-linear yang secara alami tidak stabil dan membutuhkan koreksi torsi roda secara terus-menerus dalam *closed-loop real-time* agar tetap berdiri tegak maupun bergerak terkendali.

Proyek ini mengintegrasikan seluruh kompetensi praktikum Sistem Tertanam (Modul 1–5): konfigurasi periferal mikrokontroler, pengendalian motor DC berbasis PWM, antarmuka I2C dan debugging serial, multitasking dual-core dengan penjadwalan deterministik serta failsafe watchdog, hingga *sensor fusion* dan sistem kendali umpan balik PID.

**Target Performa & Spesifikasi Lintasan (Bunker Challenge):**
- Mampu berdiri tegak secara mandiri di titik start tanpa penyangga eksternal (**Target Skor 80**).
- Mampu melaju lurus secara stabil melalui kendali jarak jauh berbasis smartphone (*WiFi SoftAP + WebSocket*) hingga Checkpoint 1 (**Skor 85**).
- Mampu bermanuver halus melewati tikungan S-slalom menuju Checkpoint 2 dan Checkpoint 3 (**Skor 90–100**).
- Memenuhi batas dimensi fisik Guidebook (Lebar ≤ 20 cm, Tinggi ≤ 30 cm): dimensi aktual robot v2 adalah **16,58 cm (L) × 7,80 cm (P) × 19,57 cm (T)** dengan massa total **~420 gram**.

---

## 3. Spesifikasi Hardware & Bill of Materials (BOM)

| No | Komponen | Spesifikasi Aktual | Jumlah | Biaya Riil (Rp) |
| :-: | :--- | :--- | :-: | ---: |
| 1 | Mikrokontroler | ESP32 DevKitC 38-Pin USB-C (Dual-Core Xtensa LX6 240 MHz, WiFi) | 1 | `[Isi biaya]` |
| 2 | Sensor IMU | GY-521 MPU-6050 (6-axis Accel ±4g + Gyro ±1000°/s, I2C `0x68`, dipasang di Deck 1 dekat poros roda) | 1 | `[Isi biaya]` |
| 3 | Motor Driver | TB6612FNG Dual MOSFET H-Bridge (merah, dipasang di PCB perfboard 7×9 cm) | 1 | `[Isi biaya]` |
| 4 | Motor DC | Motor DC Gearbox Kuning TT 1:48 (3–6V, hasil *motor matching* kembar start PWM ~50) | 2 | `[Isi biaya]` |
| 5 | Roda | Roda Karet TT ICHIBOT (Ø67,4 mm) + 2× Spacer Ring PLA 1,4 mm | 2 | `[Isi biaya]` |
| 6 | Sumber Daya | Baterai 2× EVE 18650 Li-Ion Seri 2S (7,4V–8,4V) + Holder + Saklar Rocker | 1 set | `[Isi biaya]` |
| 7 | Regulator & Proteksi Daya | Buck Converter LM2596 + Voltmeter Digital (`5,00V` eksternal di bawah Deck 3) + 2× Elko 470µF + Resistor R1 10kΩ | 1 set | `[Isi biaya]` |
| 8 | Sasis / Body | 3D Print PLA v2 (6 part modular 0-support, ~101,4 g, hex nut traps) + 18× baut M3×15mm & 4× M3×30mm | 1 set | `[Isi biaya]` |
| 9 | Kabel & Konektor | Perfboard Double-Sided 7×9 cm, Female Header, 5× Konektor JST-XH 2,54 mm, Kabel AWG 22/24 | 1 set | `[Isi biaya]` |
| | **Total Biaya Riil** | | | **`Rp [Total]`** |

---

## 4. Arsitektur Sistem & Wiring Diagram

### 4.1 Blok Diagram Sistem (Dual-Core FreeRTOS ESP32)
```mermaid
flowchart LR
    subgraph CORE0["ESP32 Core 0 — Komunikasi & UI"]
        UI["Smartphone Browser (Landscape D-Pad + Kelajuan + Live Tuning)"]
        AP["WiFi SoftAP + HTTP + WebSocket (:80 / :81)"]
        NVS["NVS Flash ESP32 (Simpan 8 Parameter)"]
        FS["Failsafe Watchdog (450 ms)"]
        UI <--> AP
        AP <--> NVS
        AP --> FS
    end
    subgraph CORE1["ESP32 Core 1 — Real-Time Control Loop 500 Hz (2 ms)"]
        IMU["GY-521 MPU-6050 (Deck 1, I2C 400 kHz, DLPF 42 Hz, ±1000°/s)"]
        MAD["Madgwick AHRS (Gain Adaptif 3.5 -> 0.6 -> 0.1)"]
        LATCH["Fall Cutoff (>38°) & Hysteresis Re-Stand (<±6°, 0.4 s)"]
        CRUISE["Cruise-Control Velocity Loop (velDamp + Auto-Trim Kt)"]
        PID["PID Controller (Gyro D-Term + Anti-Windup ±90 PWM)"]
        MIX["Differential Mixing + Deadzone pwm_base + L/R Trim"]
        DRV["TB6612FNG Dual MOSFET (PWM 10 kHz)"]
        MOT["2x Motor DC TT 1:48 (Matched Pair ~50 PWM)"]

        IMU --> MAD --> LATCH --> PID
        IMU --> PID
        CRUISE --> PID --> MIX --> DRV --> MOT
        PID --> CRUISE
        FS --> CRUISE
        FS --> MIX
    end
```

### 4.2 Skematik Wiring, Layout PCB & Sasis 3D v2
![Skematik Wiring Lengkap](assets/wiring_diagram.png)

| Layout PCB Perfboard 7×9 cm (Tampak Atas) | Rakitan Sasis 3D Modular v2 (PLA 6 Part) |
| :---: | :---: |
| ![PCB Top View](assets/pcb_top_view.png) | ![Chassis 3D Assembly](assets/chassis_3d_assembly.png) |

### 4.3 Tabel Pinout Lengkap (ESP32 DevKitC 38-Pin)

| Perangkat | Pin Modul | Pin ESP32 DevKitC | Keterangan |
| :--- | :---: | :---: | :--- |
| **GY-521 MPU-6050** *(Deck 1 via `J_IMU`)* | `VCC / GND` | `3V3 / GND` | Daya logika 3,3V |
| **GY-521 MPU-6050** *(Deck 1 via `J_IMU`)* | `SCL / SDA` | `G33 / G32` | I2C Fast-Mode 400 kHz (`0x68`) |
| **TB6612FNG (Kiri — Ch.A)** | `PWMA / AIN2 / AIN1` | `G25 / G26 / G27` | PWM 10 kHz & arah Motor Kiri (`AO1/AO2` via `J_ML`) |
| **TB6612FNG (Kanan — Ch.B)** | `BIN1 / BIN2 / PWMB` | `G14 / G12 / G13` | PWM 10 kHz & arah Motor Kanan (`BO1/BO2` via `J_MR`); `G12` diamankan `R1 10kΩ` pull-down |
| **TB6612FNG (Logic & Power)** | `VCC / STBY / VM` | `3V3 / 3V3 / BAT+` | `STBY` & `VCC` ke `3V3`, `VM` ke `BAT+` (7,4–8,4V via `J_BAT`) |
| **LED Status** | Onboard LED | `G2` | Menyala saat control loop 500 Hz siap, berkedip jika IMU belum terdeteksi |

### 4.4 Skema Power Management (Pemisah Daya Motor & Logika)
- **Jalur Daya Motor (`VM`):** `Baterai 2S (7,4V–8,4V)` → `Saklar Utama` → cabang terminal input LM2596 → konektor **`J_BAT`** di PCB → kapasitor decoupling **`C1 470µF`** → pin `VM` TB6612FNG → keluar ke kedua motor DC via **`J_ML`** & **`J_MR`**.
- **Jalur Daya Logika (`5V` / `3V3`):** `Baterai 2S` (setelah saklar) → **Buck Converter LM2596 + Voltmeter Digital** (ditempel terpisah di bawah Deck 3, diset presisi **`5,00V`**) → konektor **`J_5V`** di PCB → kapasitor **`C2 470µF`** → pin `5V` ESP32 → regulator 3,3V internal ESP32 menyuplai `VCC` & `STBY` TB6612FNG serta `VCC` MPU-6050 (via **`J_IMU`**).
- **Common Ground:** Seluruh `GND` baterai, LM2596, ESP32, TB6612FNG, dan MPU-6050 terhubung pada satu rail ground bersama di PCB untuk mencegah gangguan referensi sinyal I2C dan PWM.

---

## 5. Implementasi Metode (Inti Teknis)

### 5.1 Data Akuisisi & Sensor Fusion IMU
- **Akuisisi I2C Register Langsung (`include/mpu6050_driver.h`):** MPU-6050 dibaca dalam satu transaksi burst 14 byte pada **400 kHz** tanpa konflik library eksternal, dilengkapi *I2C timeout 10 ms* dan mekanisme auto-recovery (`reconfigure()`) jika sensor sempat ter-reset akibat guncangan jatuh.
- **Filtering Hardware & Rentang Luas:** Diaktifkan **DLPF ~42 Hz** (`CONFIG = 0x03`) untuk meredam getaran gearbox plastik motor TT. Rentang diperlebar ke **Gyro `±1000°/s`** (`32,8 LSB/(°/s)`) dan **Accel `±4g`** (`8192 LSB/g`) agar sensor tidak jenuh (*clipping*) saat robot jatuh ke lantai (~600°/s).
- **Kalibrasi & Madgwick AHRS (`include/madgwick.h`):** Dilakukan kalibrasi bias gyroscope otomatis 600 sampel saat startup (~1,2 detik). Data accel dan gyro digabung menggunakan **Madgwick AHRS** berbasis quaternion NWU dengan gain adaptif: `0,9` (konvergensi awal) → `0,1` (operasi stabil), dan otomatis naik ke `3,5 → 0,6 → 0,1` saat jatuh agar orientasi pulih dalam `< 0,5 detik` ketika robot diberdirikan ulang.

### 5.2 Sistem Kontrol Real-Time 500 Hz & Multitasking Dual-Core
- **Pembagian Dual-Core FreeRTOS (`src/main.cpp`):**
  - **Core 1 (`loop()`):** Menjalankan control loop balancing **500 Hz (periode 2 ms deterministik)** menggunakan `micros()` dengan proteksi anti catch-up.
  - **Core 0 (`commTask`):** Menjalankan WiFi SoftAP (`SBR-Kelompok`), HTTP server (`:80`), WebSocket (`:81`), telemetri 10 Hz, dan penyimpanan permanen **NVS Flash** (`"sbr_cfg"`). Data antar-core disinkronkan menggunakan spinlock `portMUX_TYPE`.
- **Algoritma Kendali PID & Cruise-Control:**
  - **D-Term langsung dari Hardware Gyro:** Komponen turunan memakai laju sudut `d.gy` langsung dengan LPF ringan (`D_FILTER_ALPHA = 0,50`) — menghilangkan *phase lag* dan noise turunan numerik yang memicu osilasi.
  - **Anti-Windup Berbasis Satuan PWM:** Integrator mengakumulasi `Ki * error * dt` dan dibatasi langsung pada `±90 PWM` (`INTEGRAL_MAX = 90`), mencegah penguncian roda saat robot diangkat.
  - **Kompensasi Deadzone & Asimetri Motor (`include/tb6612_driver.h`):** Output driver menambahkan `pwmBase + motorTrim` (dengan zona tenang `DEADBAND_OUT = 3,0`) pada PWM **10 kHz**.
  - **Cruise-Control Velocity Loop Terpadu:** Karena pada motor DC `pwm_avg ∝ kecepatan roda`, filter cepat `pwmLp` (`PWM_DAMP_ALPHA = 0,985`, `PWM_DAMP_GAIN = 0,035`) digunakan sebagai *shock absorber* sekaligus pembatas kecepatan:
    $$\text{velDamp} = \text{clamp}\big(-0{,}035 \cdot (\text{pwmLp} - \text{drivePwmTarget}),\;-2{,}8^\circ,\;+2{,}8^\circ\big)$$
    Saat diam (`drivePwmTarget = 0`), sistem mengerem kuat agar diam di satu titik; saat tombol Maju/Mundur ditekan, sistem melaju mulus menembus deadzone sesuai target kelajuan (`20–95 PWM`) tanpa saling melawan.
  - **Auto-Scaling Belok Slalom & Proteksi Jatuh:** Saat Maju/Mundur dan Kiri/Kanan ditekan bersamaan (multi-touch), throttle diskalakan `0,65×` dan steer `0,55×` untuk meredam gaya sentrifugal. Jika kemiringan `> 38°`, motor langsung mati (*latch `FALL`*) dan baru aktif kembali setelah robot ditegakkan `< ±6°` dengan tenang (`|gyro| < 30°/s`) selama `0,4 detik`.
- **Antarmuka Web Remote Landscape (`include/web_ui.h`):** Antarmuka *landscape* 3-kolom dengan tombol multi-touch **MAJU/MUNDUR** (kiri), pengatur **Kelajuan** live + preset `Pelan (40) / Sedang (60) / Cepat (80)` + **STOP** (tengah), dan **KIRI/KANAN** (kanan), ditambah tombol **`⚙ Konfigurasi`** untuk panel tuning 2-kolom (8 parameter) dengan slider, tombol `-`/`+`, input ketik angka langsung, serta simpan ke Flash ESP32.

### 5.3 Proses Tuning & Parameter Final
Proses tuning dilakukan secara bertahap: (1) mencari `PWM Base` tepat di bawah ambang getar (*jitter*), (2) mengatur `Target (°)` hingga robot tidak merayap ke satu arah dan rata-rata PWM di sekitar `0`, (3) menaikkan `Kp` hingga cukup tegas menahan dorongan, (4) menyesuaikan `Ki` dan `Kd` untuk meredam ayunan lambat tanpa bergetar, serta (5) menguji kelajuan & belok S-slalom.

**Nilai Parameter Final (Tersimpan di NVS Flash & Default `include/config.h`):**
| Parameter | Default `config.h` | Nilai Akhir di Flash Robot | Fungsi |
| :--- | :---: | :---: | :--- |
| `Target (°)` | `0,00°` | `[Isi nilai akhir Flash]`° | Offset titik keseimbangan mekanik (CoG) |
| `Kp` | `24,0` | `[Isi]` | Kekakuan penegakan & daya tolak dorongan |
| `Ki` | `65,0` | `[Isi]` | Koreksi error statis & kompensasi back-EMF |
| `Kd` | `0,95` | `[Isi]` | Peredam kecepatan jatuh (berbasis gyro langsung) |
| `PWM Base` | `24` | `[Isi]` | Kompensasi deadzone dinamis 500 Hz (tanpa jitter) |
| `Kt Trim` | `0,0` | `[Isi]` | Auto-trim torsi jangka panjang |
| `L/R Trim` | `0,0` | `[Isi]` | Penyeimbang selisih motor kiri vs kanan |
| `Kelajuan` (`driveSpeed`) | `60` | `[Isi]` | Kecepatan jalan remote (`20–95 PWM`) |

---

## 6. Hasil Pengujian & Data Eksperimen

### 6.1 Grafik Akuisisi Sensor IMU & Verifikasi Kontrol
- **Perbandingan Sudut Raw Accelerometer vs Filtered Madgwick (Hasil Uji Nyata Teleplot 100 Hz via `test/test_imu`):**
  ![Perbandingan Sudut Raw vs Filtered Madgwick](assets/plot_raw_vs_filtered.png)
  *Terlihat lonjakan noise akselerasi linear ekstrem pada data `Raw` (hingga `-55°` s/d `+28°`) berhasil diredam halus oleh filter Madgwick (`Filtered`) dengan stabil di sekitar `0°` saat posisi tegak.*

- **Validasi Digital Twin 3D (500 Hz RK4, `sim/`): Respon Dorongan & Keunggulan Posisi IMU di Deck 1 (8 mm di atas poros):**

| Respon Keseimbangan & Pemulihan Dorongan | Perbandingan Noise IMU Deck 1 (8 mm) vs Deck 2 (100 mm) |
| :---: | :---: |
| ![Standing & Push Benchmark](sim/output/bench_1_standing_and_push.png) | ![IMU Deck 1 vs Deck 2](sim/output/bench_3_imu_deck1_vs_deck2.png) |

- **Grafik Respon Osilasi Sudut Balancing Real-Time (Serial Plotter / Teleplot):**
  *(Sisipkan tangkapan layar Teleplot dari firmware utama `src/` saat robot berdiri stabil di lantai: `![Respon Balancing](assets/plot_balancing.png)`)*

### 6.2 Ringkasan Hasil Uji Sub-Modul Hardware
| Sub-Modul | Metode Pengujian | Hasil Pengamatan | Status |
| :--- | :--- | :--- | :---: |
| **IMU MPU-6050 + Madgwick** | `test/test_imu` via Teleplot 100 Hz | Alamat I2C `0x68` stabil, `Raw` & `Filtered` tegak di `~0°`, lonjakan getaran teredam halus | **Lulus** |
| **Driver TB6612FNG vs L298N** | Sweep PWM bertahap pada baterai 2S (~8V) | L298N baru berputar di `PWM > 100` (voltage drop ~2,2V); TB6612FNG mulai berputar di **`PWM ~50`** | **Lulus** |
| **Motor Matching (7 Cadangan)** | Sweep maju/mundur 2 motor paralel via ESP32 + TB6612FNG | Diperoleh 2 motor kembar dengan start **`PWM ~50`** (menggantikan pasangan awal 70 vs 50) | **Lulus** |
| **Balancing & Re-Stand** | Uji berdiri di lantai keramik + uji jatuh → tegakkan ulang | Berdiri tenang tanpa jitter & tidak meluncur jauh; bangun dari jatuh aman tanpa roda melesat liar | **Lulus** |
| **Web Remote Landscape** | Kontrol tombol Maju/Mundur, Kiri/Kanan, & pengatur Kelajuan di HP | Respon maju/mundur & belok halus sesuai tombol tanpa melawan keseimbangan | **Lulus** |

### 6.3 Tabel Pengujian Performa di Lintasan (Bunker Challenge)

| Percobaan | Kelajuan (`driveSpeed`) | Jarak Tempuh (m) | Waktu Tempuh (detik) | Checkpoint Tercapai | Status (Berhasil/Jatuh) |
| :-: | :-: | :-: | :-: | :--- | :--- |
| 1 | `[60]` | `[60 cm]` | `[08.20]` | `[Start to CP1]` | `[Berhasil]` |
| 2 | `[60]` | `[84,85 cm]` | `[04.21]` | `[CP1 to CP2]` | `[Berhasil]` |
| 3 | `[60]` | `[84,85 cm]` | `[14.05]` | `[CP2 to CP3]` | `[Berhasil]` |
| 4 | `[60]` | `[84,85 cm]` | `[06.46]` | `[CP3 to CP4]` | `[Berhasil]` |
| 5 | `[60]` | `[60 cm]` | `[13.31]` | `[CP4 to CP5]` | `[Berhasil]` |
| 6 | `[60]` | `[120 cm]` | `[15.21]` | `[CP5 to Finish]` | `[Berhasil]` |

| Percobaan | Kelajuan (`driveSpeed`) | Jarak Tempuh (m) | Waktu Tempuh (detik) | Checkpoint Tercapai | Status (Berhasil/Jatuh) |
| :-: | :-: | :-: | :-: | :--- | :--- |
| 1 | `[60]` | `[60 cm]` | `[08.20]` | `[Start to CP1]` | `[Berhasil]` |
| 2 | `[60]` | `[84,85 cm]` | `[04.21]` | `[CP1 to CP2]` | `[Berhasil]` |
| 3 | `[60]` | `[84,85 cm]` | `[14.05]` | `[CP2 to CP3]` | `[Berhasil]` |
| 4 | `[60]` | `[84,85 cm]` | `[06.46]` | `[CP3 to CP4]` | `[Berhasil]` |
| 5 | `[60]` | `[60 cm]` | `[13.31]` | `[CP4 to CP5]` | `[Berhasil]` |
| 6 | `[60]` | `[120 cm]` | `[15.21]` | `[CP5 to Finish]` | `[Berhasil]` |

---

## 7. Analisis Kendala & Evaluasi
Selama proses perancangan, perakitan, hingga pengujian langsung di lantai, tim menghadapi dan menyelesaikan beberapa kendala teknis nyata berikut:

1. **Voltage Drop Tinggi pada L298N & Deadzone Asimetris Motor TT Kuning:**
   - *Kendala:* Pada pengujian awal dengan L298N, seluruh motor baru mulai bergerak pada `PWM > 100` akibat rugi tegangan transistor BJT (~2–2,5V). Selain itu, sepasang motor awal memiliki deadzone berbeda jauh (kiri `70`, kanan `50`) sehingga robot selalu melengkung/memutar.
   - *Solusi:* Migrasi ke driver MOSFET **TB6612FNG** (rugi tegangan ~0,1V), melakukan seleksi (*motor matching*) dari 7 motor cadangan hingga mendapat pasangan kembar **~50/50 PWM**, serta menambahkan parameter **`L/R Trim`** live di Web UI.
2. **Integral Windup & Roda Melesat Liar Setelah Jatuh:**
   - *Kendala:* Awalnya batas `INTEGRAL_MAX` menjepit integral sebelum dikali `Ki` sehingga menyebabkan windup ribuan PWM dan delay lama saat ganti arah. Selain itu, setelah jatuh membentur lantai lalu diberdirikan kembali, roda langsung berputar kencang dan tidak bisa stabil lagi karena motor langsung aktif pada sudut `37,9°` sementara gyro `±250°/s` sempat jenuh saat benturan (~600°/s).
   - *Solusi:* Mengubah anti-windup langsung dalam satuan output PWM (`±90`), menaikkan rentang IMU ke **`±1000°/s` & `±4g`**, menambahkan **hysteresis re-stand** (wajib tegak `< ±6°` dan diam `< 30°/s` selama `0,4 s`), serta menaikkan gain Madgwick adaptif (`3,5 → 0,6 → 0,1`) saat status `FALL`.
3. **Ayunan Depan-Belakang Membesar & Deadlock `Target = -6°`:**
   - *Kendala:* Turunan numerik `(error - prevError)/dt` yang difilter berat menimbulkan *phase lag* sehingga ayunan depan-belakang makin membesar; penumpukan `targetAdd (±3°)` + `velDamp (±3°)` juga sempat mengunci `Target` di `-6°` ketika arah motor baru sempat terbalik.
   - *Solusi:* Menggunakan laju **hardware gyro MPU-6050 langsung** (`d.gy`) sebagai D-term, membatasi gabungan offset `AUTO_OFFSET_MAX_DEG = ±3,0°`, memperkuat `PWM_DAMP_GAIN = 0,035`, serta men-nol-kan default `Kt = 0` untuk menghilangkan efek pegas ayunan lambat.
4. **Perintah Maju Joystick Melawan Keseimbangan (Jitter di Tempat):**
   - *Kendala:* Saat `velDamp` mengerem ke nol (`-0,035 * pwmLp`), dorongan joystick kecil langsung dibatalkan oleh `velDamp` sebelum roda menembus deadzone statis, membuat robot hanya bergetar di tempat.
   - *Solusi:* Mengubah kontrol gerak menjadi **Cruise-Control terpadu** (`velDamp = -0,035 * (pwmLp - drivePwmTarget)`), mengganti analog bulat menjadi tombol **Maju/Mundur + Kiri/Kanan** *landscape* dengan pengatur **Kelajuan** live, serta *auto-scaling* saat maju sambil belok.
5. **Integrasi Mekanik (Sasis v1 → v2) & Keamanan Daya/Strapping Pin:**
   - *Kendala:* Cetak 3D v1 mengalami benturan baut PCB & selip lubang motor TT; pin `G12` pada ESP32 merupakan strapping pin boot; serta potensi *brownout* ESP32 saat motor balik arah mendadak.
   - *Solusi:* Revisi CAD ke **sasis v2** (pocket motor 2 mm, hex nut traps M3, elevasi Deck 2, spacer roda 1,4 mm), pemasangan resistor **R1 10kΩ pull-down** pada `G12`, serta pemisahan daya logika memakai **LM2596 (`5,00V`) + 2× Elko 470µF**.

---

## 8. Kesimpulan & Video Demonstrasi
- **Kesimpulan:**
  1. Prototipe **Self-Balancing Robot Kelompok 10** berhasil dirancang, dirakit dengan sasis 3D modular v2 (`16,58 × 7,80 × 19,57 cm`), dan berfungsi secara stabil baik dalam menjaga keseimbangan mandiri maupun saat dikendalikan maju, mundur, dan berbelok dari smartphone.
  2. Arsitektur **Dual-Core ESP32** (control loop 500 Hz deterministik di Core 1, komunikasi WiFi SoftAP + WebSocket Landscape di Core 0), sensor fusion **Madgwick AHRS (`±1000°/s`)**, **gyro D-term PID**, **Cruise-Control velocity loop**, serta **motor matching TB6612FNG** terbukti mengatasi tantangan utama motor TT kuning (deadzone, backlash, asimetri, dan pemulihan jatuh).
  3. Keberadaan **Digital Twin Simulator 3D (`sim/`)** mempercepat diagnosis bug (windup, latch, false stall, dan kombinasi belok) sebelum diunggah ke perangkat keras asli.
- **Video Demonstrasi:** `[Tempel link YouTube / Google Drive video demo robot berjalan di sini]`

---

## Struktur Direktori & Panduan Cepat (`Makefile` — Git Bash)

```text
FP-Embed-SelfBalancingRobot-Kelompok-10/
├── src/                        # Firmware utama Dual-Core 500 Hz (main.cpp)
├── include/                    # Header modul: config.h, mpu6050_driver.h, madgwick.h, tb6612_driver.h, web_ui.h
├── test/                       # Kode uji terpisah: test_imu/ & test_motor/
├── assets/                     # Skematik wiring, layout PCB, peta CAD v2, & grafik Teleplot
├── cad/                        # Sumber OpenSCAD (chassis.scad) & 6 file STL siap cetak v2
├── sim/                        # Digital Twin 3D WebGL Simulator (500 Hz RK4) & benchmark
├── Makefile                    # Shortcut build, upload, monitor, & simulasi (Git Bash)
├── README.md                   # Laporan resmi proyek (8 bagian wajib Guidebook)
└── TECHNICAL_DOCUMENTATION.md  # Dokumentasi teknis mendalam (arsitektur, fisika, log rekayasa)
```

- **Upload Firmware Utama:** `make upload-main` → sambungkan HP ke WiFi **`SBR-Kelompok`** (pass: `12345678`) → buka **`http://192.168.4.1`** (putar *landscape* atau ketuk **`⛶ Full`**).
- **Uji Sub-Modul:** `make upload-imu` (uji IMU & Teleplot) | `make upload-motor` (uji arah & sweep deadzone) | `make monitor` (Serial 115200 baud).
- **Jalankan Simulator 3D Digital Twin:** `make sim` (buka `http://127.0.0.1:8765`) | `make bench` (ekspor grafik `sim/output/`).
