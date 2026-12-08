# Self-Balancing Robot — Final Project Praktikum Sistem Tertanam

## 1. Judul & Identitas Kelompok
- **Judul Proyek:** Self-Balancing Robot Berbasis ESP32 dengan Sensor Fusion Madgwick AHRS dan Kendali PID Dual-Core
- **Kelompok:** Kelompok `[Nomor Kelompok]`
- **Anggota:**
  1. `[Nama Lengkap 1]` — `[NRP 1]`
  2. `[Nama Lengkap 2]` — `[NRP 2]`
  3. `[Nama Lengkap 3]` — `[NRP 3]`

---

## 2. Latar Belakang & Tujuan
Self-Balancing Robot bekerja berdasarkan prinsip *inverted pendulum* (bandul terbalik), yaitu sistem yang secara alami tidak stabil dan membutuhkan koreksi gaya dorong roda secara kontinu untuk mempertahankan posisi tegak.

**Target Performa:**
- Mampu berdiri tegak secara mandiri di titik start tanpa penyangga eksternal (Target Skor 80).
- Mampu dikendalikan jarak jauh menggunakan smartphone (WiFi SoftAP + WebSocket Joystick) untuk melaju lurus ke Checkpoint 1 (Skor 85) dan bermanuver halus melewati tikungan S menuju Checkpoint 2 & 3 (Skor 90–100).
- Memenuhi batas dimensi maksimal Guidebook (Lebar ≤ 20 cm, Tinggi ≤ 30 cm).

---

## 3. Spesifikasi Hardware & Bill of Materials (BOM)

| No | Komponen | Spesifikasi Aktual | Jumlah | Estimasi / Biaya Riil (Rp) |
| :-: | :--- | :--- | :-: | ---: |
| 1 | Mikrokontroler | ESP32 DevKitC 38-Pin USB-C (Dual-Core 240 MHz, WiFi) | 1 | `[Isi biaya]` |
| 2 | Sensor IMU | GY-521 MPU-6050 (6-axis Accel + Gyro, I2C `0x68`, dipasang di Deck 1 poros roda) | 1 | `[Isi biaya]` |
| 3 | Motor Driver | TB6612FNG Dual MOSFET H-Bridge (dipasang di PCB 7×9 cm) | 1 | `[Isi biaya]` |
| 4 | Motor DC | Motor DC Gearbox Kuning TT (3–6V, 1:48) | 2 | `[Isi biaya]` |
| 5 | Roda | Roda Karet TT (diameter ~67.4 mm) + 2× Spacer Ring 1.4 mm | 2 | `[Isi biaya]` |
| 6 | Sumber Daya | Baterai 2× 18650 Seri (7.4V–8.4V) + Holder + Saklar | 1 set | `[Isi biaya]` |
| 7 | Regulator Daya | Buck Converter LM2596 + Voltmeter Digital (`5.00V`, terpisah di bawah Deck 3) + 2× Kapasitor 470µF | 1 set | `[Isi biaya]` |
| 8 | Sasis / Body | 3D Print PLA v2 (6 Part Modular 0-Support, Hex Nut Traps) + 18× M3×15mm & 4× M3×30mm | 1 set | `[Isi biaya]` |
| 9 | Kabel & Konektor | Kabel AWG 22/24, 5× Konektor JST-XH 2.54 mm, Perfboard 7×9 cm & Female Header | 1 set | `[Isi biaya]` |
| | **Total Biaya Riil** | | | **`Rp [Total]`** |

---

## 4. Arsitektur Sistem & Wiring Diagram

### 4.1 Blok Diagram Sistem (Dual-Core ESP32)
```mermaid
flowchart LR
    subgraph CORE0["ESP32 Core 0 (Komunikasi)"]
        AP["WiFi SoftAP + WebSocket"]
        UI["HP Browser Joystick + Live Tuning"]
        FS["Failsafe Watchdog (450 ms)"]
        UI <--> AP --> FS
    end
    subgraph CORE1["ESP32 Core 1 (Real-Time Control 500 Hz)"]
        IMU["GY-521 MPU-6050 (Deck 1 Poros Roda, I2C 400 kHz)"]
        MAD["Madgwick AHRS Filter"]
        PID["PID Controller + Auto-Trim Kt"]
        MIX["Differential Mixing + Deadzone pwm_base"]
        DRV["TB6612FNG Dual MOSFET (10 kHz, di PCB)"]
        MOT["2x Motor DC Gear Kuning"]
        IMU --> MAD --> PID --> MIX --> DRV --> MOT
        FS --> PID
        FS --> MIX
    end
```
*(Gambar skematik koneksi lengkap & layout PCB sudah tersedia di `assets/`)*

![Skematik Wiring Lengkap](assets/wiring_diagram.png)

### 4.2 Tabel Pinout Lengkap (ESP32 DevKit V1)

| Perangkat | Pin Modul | Pin ESP32 DevKit | Keterangan |
| :--- | :---: | :---: | :--- |
| **GY-521 MPU-6050** *(Deck 1 via JST 4P)* | `VCC / GND` | `3V3 / GND` | Daya logika 3.3V |
| **GY-521 MPU-6050** *(Deck 1 via JST 4P)* | `SCL / SDA` | `G32 / G33` | I2C 400 kHz (`0x68`) |
| **TB6612FNG (Kiri — Ch.A)** | `PWMA / AIN2 / AIN1` | `G25 / G26 / G27` | PWM 10 kHz & arah Motor Kiri (`AO1/AO2`) |
| **TB6612FNG (Kanan — Ch.B)** | `BIN1 / BIN2 / PWMB` | `G14 / G12 / G13` | PWM 10 kHz & arah Motor Kanan (`BO1/BO2`); `G12` + `R1 10k` pull-down |
| **TB6612FNG (Enable & Logic)** | `VCC / STBY / VM` | `3V3 / 3V3 / BAT+` | `STBY` & `VCC` ke `3V3`, `VM` ke `BAT+` (7.4–8.4V) |

### 4.3 Skema Power Management & 5 Konektor JST-XH 2.54 mm
- **Jalur Daya Motor:** `Baterai 2S (7.4V–8.4V)` → `Saklar Utama` → cabang dari terminal skrup `VIN+/VIN-` LM2596 → **`J_BAT` (JST 2-Pin)** di PCB → `Kapasitor C1 470µF` → Pin `VM` TB6612FNG → keluar ke kedua motor DC TT via **`J_ML` (JST 2-Pin)** & **`J_MR` (JST 2-Pin)**.
- **Jalur Daya Logika:** `Baterai 2S` (setelah saklar) → **`Buck Converter LM2596 + Voltmeter` (terpisah, ditempel di bawah Deck 3, set tepat `5.00V`)** → **`J_5V` (JST 2-Pin)** di PCB → `Kapasitor C2 470µF` → Pin `V5` ESP32 → Pin `3V3` ESP32 ke `VCC` & `STBY` TB6612FNG serta `VCC` GY-521 MPU-6050 (via **`J_IMU` JST 4-Pin**).
- **Common Ground:** Seluruh jalur `GND` (Baterai, LM2596, ESP32, TB6612FNG, dan GY-521 MPU-6050) disatukan di rail ground utama PCB.

---

## 5. Implementasi Metode (Inti Teknis)

### 5.1 Data Akuisisi & Filtering
- MPU6050 diakses langsung melalui register I2C pada 400 kHz dengan **Digital Low-Pass Filter (DLPF ~42 Hz)** untuk meredam getaran mekanis gearbox motor kuning.
- Sebelum beroperasi, dilakukan kalibrasi bias gyroscope (`calibrateGyro`) sebanyak 600 sampel saat diam.
- Penggabungan data accelerometer dan gyroscope menggunakan **Madgwick AHRS** (adaptasi dari `archlab-sciencetokyo/robbit_project` / `xioTechnologies/Fusion`, MIT License) dengan *fast startup gain* (`0.9` → `0.1`) untuk menghasilkan estimasi sudut yang halus tanpa drift.

### 5.2 Sistem Kontrol & Multitasking
- **Control Loop 500 Hz (2 ms)** berjalan deterministik di **Core 1** menggunakan `micros()`, sementara **WiFi SoftAP + WebSocket Joystick & Live Tuning** berjalan di **Core 0** (sinkronisasi thread-safe dengan `portMUX_TYPE` spinlock).
- **Algoritma PID** dilengkapi:
  - *Anti-windup* pada komponen Integral (`INTEGRAL_MAX`).
  - *Low-pass filter* pada komponen Derivative (`D_FILTER_ALPHA`) untuk meredam jitter pada motor TT.
  - Kompensasi *deadzone* motor (`pwm_base`) untuk mengatasi gesekan awal gearbox TT kuning dan efisiensi driver MOSFET TB6612FNG (PWM 10 kHz).
  - *Auto-trim torque feedback* (`Kt`) & *PWM velocity damping* (`PWM_DAMP_GAIN`) untuk mencegah robot meluncur perlahan saat diam tanpa encoder.
  - *Ramping* target kemiringan (`DRIVE_RAMP_PER_LOOP`) & *differential steering* agar belok di tikungan S tetap stabil.
  - *Safety cutoff* (`|sudut| > 38°`) dan *failsafe watchdog* remote (`450 ms`).

**Parameter Final Hasil Tuning:**
- Setpoint sudut keseimbangan (`targetAngle`): `[Isi nilai akhir]`°
- `Kp`: `[Isi]` | `Ki`: `[Isi]` | `Kd`: `[Isi]`
- `pwm_base`: `[Isi]` | `Kt`: `[Isi]`

---

## 6. Hasil Pengujian & Data Eksperimen

### 6.1 Grafik Serial Plotter
- **Perbandingan Sudut Raw vs Filtered (Madgwick):**
  *(Sisipkan `![Raw vs Filtered](assets/plot_raw_vs_filtered.png)`)*
- **Respon Osilasi Sudut Saat Menjaga Keseimbangan:**
  *(Sisipkan `![Respon Balancing](assets/plot_balancing.png)`)*

### 6.2 Tabel Pengujian Performa di Lintasan

| Percobaan | Jarak Tempuh (m) | Waktu Tempuh (detik) | Checkpoint Tercapai | Status (Berhasil/Jatuh) |
| :-: | :-: | :-: | :--- | :--- |
| 1 | `[Isi]` | `[Isi]` | `[Start / CP1 / CP2 / CP3]` | `[Isi]` |
| 2 | `[Isi]` | `[Isi]` | `[Isi]` | `[Isi]` |
| 3 | `[Isi]` | `[Isi]` | `[Isi]` | `[Isi]` |

---

## 7. Analisis Kendala & Evaluasi
*(Isi dengan kendala riil yang tim alami beserta solusinya, contoh:)*
1. **Deadzone Gearbox Motor TT Kuning:** Motor TT kuning tidak langsung berputar pada PWM rendah karena gesekan statis gearbox plastik. *Solusi:* Penggunaan driver MOSFET TB6612FNG (drop tegangan jauh lebih kecil daripada L298N), pengukuran deadzone via `test/test_motor`, dan kompensasi melalui parameter `pwm_base`.
2. **Backlash Gearbox Plastik & Getaran pada IMU:** Getaran motor membuat pembacaan accelerometer berisik. *Solusi:* Aktivasi DLPF 42 Hz pada MPU6050, pemasangan IMU kaku dekat poros roda, serta filter Madgwick + LPF pada komponen Derivative PID.
3. **Brownout ESP32 saat Motor Reverse:** Lonjakan arus motor saat balik arah membuat ESP32 reset. *Solusi:* Pemisahan daya logika memakai Buck Converter 5V tersendiri + kapasitor decoupling 470µF.
4. **Center of Gravity (CoG):** Posisi baterai memengaruhi kecepatan jatuh robot. *Solusi:* Penempatan baterai di deck atas agar momen inersia lebih besar dan PID lebih mudah menstabilkan.

---

## 8. Kesimpulan & Video Demonstrasi
- **Kesimpulan:** `[Ringkas pencapaian performa robot pada uji lintasan dan pembelajaran utama tim]`
- **Video Demonstrasi:** `[Tempel link YouTube / Google Drive video demo robot di sini]`

---

## Panduan Cepat Build, Upload & Simulasi 3D (Git Bash / `Makefile`)
1. **Simulasi 3D Digital Twin (`sim/`):**
   - Jalankan `make sim` (buka `http://127.0.0.1:8765`) untuk menguji keseimbangan, *backlash*, dorongan (*push*), dan latihan slalom lintasan Bunker Challenge secara virtual, atau `make bench` untuk mengekspor grafik analisis ke `sim/output/`.
2. **Tahap 1 — Uji IMU (`test/test_imu`):**
   - Jalankan `make upload-imu` lalu `make monitor` (115200 baud). Pastikan sudut bernilai **positif saat robot condong ke depan** (jika terbalik, ubah `USE_PITCH_AXIS` / `ANGLE_SIGN` di `include/config.h`).
3. **Tahap 2 — Uji Motor & Deadzone (`test/test_motor`):**
   - Pastikan `STBY` TB6612FNG terhubung ke `3V3` (dan `J_ML`/`J_MR` terpasang), jalankan `make upload-motor` lalu `make monitor`. Kirim `f` untuk cek arah maju dan `d` untuk mencari nilai `pwm_base`.
4. **Tahap 3 — Balancing & Remote HP (`src`):**
   - Jalankan `make upload-main`. Hubungkan HP ke WiFi **`SBR-Kelompok`** (password: `12345678`), buka browser ke **`http://192.168.4.1`** untuk mengontrol joystick dan melakukan *live tuning* PID (klik **Save Flash** untuk menyimpan permanen).
