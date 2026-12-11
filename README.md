# Self-Balancing Robot Kelompok 10 (Praktikum Sistem Tertanam)

<p align="center">
  <img src="assets/Chungpa.jpg" alt="Chungpa Potrait" width="300">
</p>

## 1. Judul & Identitas Kelompok

**Judul proyek:** Self-Balancing Robot Berbasis ESP32 dengan Sensor Fusion Madgwick AHRS dan Kendali PID Dual-Core

**Kelompok:** 10

| No | Nama | NRP |
| :-: | :--- | :-: |
| 1 | Anak Agung Ngurah Agung Kresna Ananta | 5024241085 |
| 2 | Yoga Andreas Hutajulu | 5024241021 |
| 3 | Valian Tsaqif Hidayat | 5024241070 |

---

## 2. Latar Belakang & Tujuan

Self-balancing robot adalah robot beroda dua yang cara kerjanya sama seperti bandul terbalik (*inverted pendulum*). Sistem seperti ini tidak linear dan pada dasarnya tidak stabil: kalau dibiarkan, robot pasti jatuh. Agar tetap tegak, dan bisa bergerak dengan terkendali, robot harus terus mengoreksi torsi rodanya berdasarkan kemiringan yang terbaca sensor, dalam loop tertutup yang berjalan secara real-time.

Di proyek ini kami menggabungkan semua materi praktikum Sistem Tertanam dari Modul 1 sampai 5, yaitu konfigurasi periferal mikrokontroler, kendali motor DC dengan PWM, komunikasi I2C dan debugging lewat serial, multitasking dual-core dengan penjadwalan yang tetap serta failsafe watchdog, hingga sensor fusion dan kendali umpan balik PID.

**Target di lintasan Bunker Challenge**

- Skor 80: robot bisa berdiri sendiri di titik start tanpa penyangga.
- Skor 85: robot bisa berjalan lurus dengan stabil sampai Checkpoint 1, dikendalikan dari smartphone melalui WiFi SoftAP + WebSocket.
- Skor 90–100: robot bisa bermanuver dengan halus melewati tikungan S-slalom sampai Checkpoint 2 dan Checkpoint 3.
- Ukuran robot harus sesuai Guidebook (lebar ≤ 20 cm, tinggi ≤ 30 cm). Robot kami berukuran 16,58 cm (L) × 7,80 cm (P) × 19,57 cm (T) dengan massa total sekitar 420 gram.

---

## 3. Spesifikasi Hardware & Bill of Materials (BOM)

| No | Komponen | Spesifikasi | Jumlah | Biaya (Rp) |
| :-: | :--- | :--- | :-: | ---: |
| 1 | Mikrokontroler | ESP32 DevKitC 38-pin USB-C (dual-core Xtensa LX6 240 MHz, WiFi) | 1 | 90.000 |
| 2 | Sensor IMU | GY-521 MPU-6050, 6-axis (accel ±4g, gyro ±1000°/s), I2C alamat 0x68, dipasang di Deck 1 dekat poros roda | 1 | 45.000 |
| 3 | Motor driver | TB6612FNG dual MOSFET H-bridge (modul merah), dipasang di PCB perfboard 7×9 cm | 1 | 13.000 |
| 4 | Motor DC | Motor gearbox kuning TT 1:48 (3–6 V), sepasang hasil *motor matching* dengan start PWM ~50 | 2 | 20.000 |
| 5 | Roda | Roda karet TT ICHIBOT Ø67,4 mm + 2 spacer ring PLA 1,4 mm | 2 | 14.000 |
| 6 | Sumber daya | 2 baterai Li-Ion EVE 18650 seri 2S (7,4–8,4 V) + holder + saklar rocker | 1 set | 64.000 (48.000 + 12.000 + 4.000) |
| 7 | Regulator & proteksi daya | Buck converter LM2596 + voltmeter digital (output 5,00 V, dipasang di bawah Deck 3) + 2 elko 470 µF + resistor R1 10 kΩ | 1 set | 32.350 (30.000 + 2.000 + 350) |
| 8 | Sasis | Cetak 3D PLA, 6 part modular tanpa support (~101,4 g) dengan hex nut trap + 18 baut M3×15 mm dan 4 baut M3×30 mm | 1 set | 48.000 (40.000 + 8.000) |
| 9 | Kabel & konektor | Perfboard double-sided 7×9 cm, female header, 5 konektor JST-XH 2,54 mm, kabel AWG 22/24 | 1 set | 26.500 (15.000 + 1.500 + 6.000 + 4.000) |
| | **Total** | | | **352.850** |

---

## 4. Arsitektur Sistem & Wiring

### 4.1 Diagram Blok (FreeRTOS Dual-Core ESP32)

```mermaid
flowchart LR
    subgraph CORE0["ESP32 Core 0 — Komunikasi & UI"]
        UI["Browser smartphone (D-pad landscape, kelajuan, live tuning)"]
        AP["WiFi SoftAP + HTTP :80 + WebSocket :81"]
        NVS["NVS Flash (8 parameter)"]
        FS["Failsafe watchdog (450 ms)"]
        UI <--> AP
        AP <--> NVS
        AP --> FS
    end
    subgraph CORE1["ESP32 Core 1 — Control loop 500 Hz (2 ms)"]
        IMU["MPU-6050 di Deck 1 (I2C 400 kHz, DLPF 42 Hz, ±1000°/s)"]
        MAD["Madgwick AHRS (gain adaptif 3.5 → 0.6 → 0.1)"]
        LATCH["Cutoff jatuh (>38°) & hysteresis berdiri ulang (<±6°, 0.4 s)"]
        CRUISE["Cruise control (velDamp + auto-trim Kt)"]
        PID["PID (D-term dari gyro, anti-windup ±90 PWM)"]
        MIX["Differential mixing + deadzone pwm_base + trim L/R"]
        DRV["TB6612FNG (PWM 10 kHz)"]
        MOT["2 motor DC TT 1:48 (pasangan ~50 PWM)"]

        IMU --> MAD --> LATCH --> PID
        IMU --> PID
        CRUISE --> PID --> MIX --> DRV --> MOT
        PID --> CRUISE
        FS --> CRUISE
        FS --> MIX
    end
```

### 4.2 Skematik Wiring & Sasis 3D

#### 4.2.1 Skematik Wiring
![Skematik wiring lengkap](assets/wiring_diagram.png)

#### 4.2.2 Sasis 3D Modular (6 Part PLA)
![Rakitan sasis 3D](assets/chassis_3d_assembly.png)

### 4.3 Pinout (ESP32 DevKitC 38-Pin)

| Perangkat | Pin modul | Pin ESP32 | Keterangan |
| :--- | :-: | :-: | :--- |
| MPU-6050 (Deck 1, lewat J_IMU) | VCC / GND | 3V3 / GND | Daya logika 3,3 V |
| MPU-6050 (Deck 1, lewat J_IMU) | SCL / SDA | G33 / G32 | I2C fast mode 400 kHz, alamat 0x68 |
| TB6612FNG kanal A (motor kiri) | PWMA / AIN2 / AIN1 | G25 / G26 / G27 | PWM 10 kHz dan arah motor kiri, output AO1/AO2 ke J_ML |
| TB6612FNG kanal B (motor kanan) | BIN1 / BIN2 / PWMB | G14 / G12 / G13 | PWM 10 kHz dan arah motor kanan, output BO1/BO2 ke J_MR; G12 diberi pull-down R1 10 kΩ |
| TB6612FNG (logika & daya) | VCC / STBY / VM | 3V3 / 3V3 / BAT+ | VCC dan STBY ke 3V3, VM ke BAT+ (7,4–8,4 V lewat J_BAT) |
| LED status | LED onboard | G2 | Menyala jika control loop 500 Hz sudah siap, berkedip jika IMU belum terdeteksi |

### 4.4 Pembagian Daya Motor dan Logika

Daya motor dan daya logika kami pisahkan jalurnya.

**Jalur motor (VM).** Baterai 2S (7,4–8,4 V) masuk ke saklar utama, lalu bercabang: satu ke input LM2596, satu lagi ke konektor J_BAT di PCB. Dari J_BAT arus melewati kapasitor decoupling C1 470 µF menuju pin VM TB6612FNG, kemudian ke kedua motor lewat J_ML dan J_MR.

**Jalur logika (5 V / 3,3 V).** Dari baterai (setelah saklar), tegangan diturunkan oleh LM2596 yang dilengkapi voltmeter digital. Modul ini ditempel terpisah di bawah Deck 3 dan disetel tepat 5,00 V. Output-nya masuk ke konektor J_5V di PCB, melewati kapasitor C2 470 µF, lalu ke pin 5V ESP32. Regulator 3,3 V internal ESP32 kemudian menyuplai VCC dan STBY TB6612FNG serta VCC MPU-6050 (lewat J_IMU).

**Ground bersama.** Semua GND (baterai, LM2596, ESP32, TB6612FNG, dan MPU-6050) disatukan di satu rail ground di PCB, supaya referensi sinyal I2C dan PWM tidak terganggu.

---

## 5. Implementasi

### 5.1 Akuisisi Data & Sensor Fusion IMU

**Pembacaan sensor.** MPU-6050 kami baca langsung lewat register (`include/mpu6050_driver.h`) tanpa library eksternal, sehingga tidak ada konflik library. Seluruh 14 byte data diambil dalam satu transaksi burst pada I2C 400 kHz. Kami juga memasang timeout I2C 10 ms dan fungsi `reconfigure()` yang otomatis mengatur ulang sensor kalau sensor sempat ter-reset akibat guncangan saat jatuh.

**Filter dan rentang pengukuran.** DLPF internal sensor diaktifkan di sekitar 42 Hz (`CONFIG = 0x03`) untuk meredam getaran dari gearbox plastik motor TT. Rentang gyro kami perlebar ke ±1000°/s (32,8 LSB/(°/s)) dan accel ke ±4g (8192 LSB/g), karena saat robot jatuh ke lantai laju sudutnya bisa mencapai sekitar 600°/s dan sensor tidak boleh sampai jenuh (*clipping*).

**Kalibrasi dan Madgwick AHRS.** Setiap kali dinyalakan, robot mengambil 600 sampel (sekitar 1,2 detik) untuk mengkalibrasi bias gyro secara otomatis. Data accel dan gyro lalu digabungkan dengan filter Madgwick AHRS berbasis quaternion dengan kerangka NWU (`include/madgwick.h`). Gain filter dibuat adaptif: 0,9 di awal agar cepat konvergen, lalu 0,1 saat operasi normal. Ketika robot jatuh, gain dinaikkan lagi secara bertahap 3,5 → 0,6 → 0,1 sehingga orientasi sudah pulih dalam waktu kurang dari 0,5 detik begitu robot diberdirikan kembali.

### 5.2 Kendali Real-Time 500 Hz & Pembagian Tugas Dual-Core

**Pembagian core** (`src/main.cpp`):

- Core 1 (`loop()`) khusus menjalankan control loop balancing 500 Hz dengan periode tetap 2 ms. Waktunya diatur dengan `micros()` dan dilengkapi proteksi anti catch-up.
- Core 0 (`commTask`) menangani WiFi SoftAP (`Chungpa-10`), HTTP server di port 80, WebSocket di port 81, telemetri 10 Hz, dan penyimpanan parameter ke NVS Flash (namespace `"sbr_cfg"`). Data yang dipakai bersama oleh kedua core disinkronkan dengan spinlock `portMUX_TYPE`.

**Komponen D dari gyro.** Komponen turunan tidak dihitung dari selisih error, tetapi langsung memakai laju sudut dari gyro (`d.gy`) yang diberi LPF ringan (`D_FILTER_ALPHA = 0,50`). Dengan cara ini tidak ada *phase lag* dan noise dari turunan numerik yang sebelumnya memicu osilasi.

**Anti-windup dalam satuan PWM.** Integrator menjumlahkan `Ki * error * dt`, dan hasilnya langsung dibatasi pada ±90 PWM (`INTEGRAL_MAX = 90`). Batas ini mencegah roda terkunci berputar ke satu arah ketika robot diangkat.

**Kompensasi deadzone dan perbedaan motor** (`include/tb6612_driver.h`). Output ke driver ditambah `pwmBase + motorTrim`, dengan zona tenang `DEADBAND_OUT = 3,0`, dan dikirim pada PWM 10 kHz.

**Cruise control.** Pada motor DC, rata-rata PWM sebanding dengan kecepatan roda. Karena itu kami memakai PWM yang sudah difilter cepat (`pwmLp`, dengan `PWM_DAMP_ALPHA = 0,985` dan `PWM_DAMP_GAIN = 0,035`) sebagai peredam kejut sekaligus pembatas kecepatan:

$$\text{velDamp} = \text{clamp}\big(-0{,}035 \cdot (\text{pwmLp} - \text{drivePwmTarget}),\;-2{,}8^\circ,\;+2{,}8^\circ\big)$$

Ketika robot diam (`drivePwmTarget = 0`), rumus ini mengerem dengan kuat sehingga robot bertahan di satu titik. Ketika tombol Maju/Mundur ditekan, target berubah sesuai kelajuan yang dipilih (20–95 PWM), sehingga robot bisa melaju mulus melewati deadzone tanpa dilawan oleh pengeremnya sendiri.

**Belok saat melaju dan proteksi jatuh.** Kalau tombol Maju/Mundur dan Kiri/Kanan ditekan bersamaan (multi-touch), throttle dikalikan 0,65 dan steer dikalikan 0,55 untuk meredam gaya sentrifugal di tikungan. Kalau kemiringan melebihi 38°, motor langsung dimatikan (status `FALL`) dan baru aktif lagi setelah robot ditegakkan di bawah ±6° dan cukup tenang (|gyro| < 30°/s) selama 0,4 detik.

**Antarmuka web** (`include/web_ui.h`). Tampilan remote dibuat landscape dengan tiga kolom. Kolom kiri berisi tombol MAJU/MUNDUR, kolom tengah berisi pengatur kelajuan (bisa digeser langsung atau memilih preset Pelan 40, Sedang 60, Cepat 80) dan tombol STOP, sedangkan kolom kanan berisi tombol KIRI/KANAN. Semua tombol mendukung multi-touch. Tombol Konfigurasi membuka panel tuning dua kolom untuk 8 parameter; setiap parameter bisa diubah dengan slider, tombol −/+, atau diketik langsung, lalu disimpan ke flash ESP32.

### 5.3 Proses Tuning & Parameter Akhir

Tuning kami lakukan bertahap:

1. Mencari nilai PWM Base tepat di bawah batas munculnya getaran (*jitter*).
2. Mengatur Target (°) sampai robot tidak merayap ke satu arah dan rata-rata PWM berada di sekitar 0.
3. Menaikkan Kp sampai robot cukup tegas menahan dorongan.
4. Menyesuaikan Ki dan Kd untuk meredam ayunan lambat tanpa membuat robot bergetar.
5. Menguji kelajuan dan belokan S-slalom.

Nilai akhir disimpan di NVS Flash; nilai default ada di `include/config.h`.

| Parameter | Default (`config.h`) | Nilai akhir di robot | Fungsi |
| :--- | :-: | :-: | :--- |
| Target (°) | 0,00 | −0,20 | Offset titik keseimbangan mekanik (pusat massa) |
| Kp | 24,0 | 18,50 | Kekakuan saat menegakkan diri dan menahan dorongan |
| Ki | 65,0 | 55,0 | Koreksi error statis dan kompensasi back-EMF |
| Kd | 0,95 | 0,380 | Meredam kecepatan jatuh (langsung dari gyro) |
| PWM Base | 24 | 18 | Kompensasi deadzone pada loop 500 Hz tanpa jitter |
| Kt Trim | 0,0 | 6,0 | Auto-trim torsi jangka panjang |
| L/R Trim | 0,0 | 14,0 | Menyeimbangkan selisih motor kiri dan kanan |
| Kelajuan (`driveSpeed`) | 60 | 75 | Kecepatan jalan saat dikendalikan (20–95 PWM) |

---

## 6. Hasil Pengujian

### 6.1 Grafik Sensor IMU & Verifikasi Kendali

**Sudut accelerometer mentah vs hasil filter Madgwick** (uji langsung dengan Teleplot 100 Hz, `test/test_imu`):

![Sudut raw vs filtered Madgwick](assets/plot_raw_vs_filtered.png)

Pada data mentah, sudut dari accelerometer melonjak dari −55° sampai +28° akibat percepatan linear. Setelah melewati filter Madgwick, sudutnya halus dan stabil di sekitar 0° saat robot tegak.

**Respon osilasi saat balancing, dan alasan IMU dipasang di Deck 1 (8 mm di atas poros roda):**

| Respon osilasi sudut & pemulihan dari dorongan | Noise IMU di Deck 1 (8 mm) vs Deck 2 (100 mm) |
| :-: | :-: |
| ![Uji berdiri dan dorongan](sim/output/bench_1_standing_and_push.png) | ![IMU Deck 1 vs Deck 2](sim/output/bench_3_imu_deck1_vs_deck2.png) |

### 6.2 Pengujian Tiap Sub-Modul

| Sub-modul | Cara pengujian | Hasil | Status |
| :--- | :--- | :--- | :-: |
| IMU MPU-6050 + Madgwick | `test/test_imu` dengan Teleplot 100 Hz | Alamat I2C 0x68 terbaca stabil, sudut raw dan filtered sama-sama sekitar 0° saat tegak, lonjakan getaran teredam | Lulus |
| Driver TB6612FNG vs L298N | Sweep PWM bertahap dengan baterai 2S (~8 V) | L298N baru memutar motor di atas PWM 100 (tegangan turun ~2,2 V), TB6612FNG sudah berputar di PWM ~50 | Lulus |
| Motor matching (7 motor cadangan) | Sweep maju/mundur dua motor sekaligus lewat ESP32 + TB6612FNG | Didapat dua motor kembar yang sama-sama mulai berputar di PWM ~50 (sebelumnya pasangan 70 vs 50) | Lulus |
| Balancing & berdiri ulang | Uji berdiri di lantai keramik, lalu dijatuhkan dan ditegakkan lagi | Berdiri tenang tanpa jitter dan tidak meluncur jauh; setelah jatuh bisa bangun lagi tanpa roda berputar liar | Lulus |
| Remote web landscape | Mencoba tombol Maju/Mundur, Kiri/Kanan, dan pengatur kelajuan di HP | Maju, mundur, dan belok halus sesuai tombol tanpa mengganggu keseimbangan | Lulus |

### 6.3 Pengujian di Lintasan (Bunker Challenge)

**Kelajuan 60**

| Percobaan | Segmen | Jarak (cm) | Waktu (detik) | Status |
| :-: | :--- | :-: | :-: | :--- |
| 1 | Start → CP1 | 60 | 8,20 | Berhasil |
| 2 | CP1 → CP2 | 84,85 | 4,21 | Berhasil |
| 3 | CP2 → CP3 | 84,85 | 14,05 | Berhasil |
| 4 | CP3 → CP4 | 84,85 | 6,46 | Berhasil |
| 5 | CP4 → CP5 | 120 | 13,31 | Berhasil |
| 6 | CP5 → Finish | 120 | 15,21 | Berhasil |

**Kelajuan 80**

| Percobaan | Segmen | Jarak (cm) | Waktu (detik) | Status |
| :-: | :--- | :-: | :-: | :--- |
| 1 | Start → CP1 | 60 | 4,23 | Berhasil |
| 2 | CP1 → CP2 | 84,85 | 2,83 | Berhasil |
| 3 | CP2 → CP3 | 84,85 | 5,88 | Berhasil |
| 4 | CP3 → CP4 | 84,85 | 5,04 | Berhasil |
| 5 | CP4 → CP5 | 120 | 8,14 | Berhasil |
| 6 | CP5 → Finish | 120 | 10,08 | Berhasil |

---

## 7. Kendala & Evaluasi

Selama merancang, merakit, dan menguji robot di lantai, kami menemui beberapa masalah berikut.

**1. Tegangan turun besar di L298N dan deadzone motor TT yang tidak sama**

Waktu awal memakai L298N, motor baru mulai bergerak di atas PWM 100 karena transistor BJT di driver itu memakan tegangan sekitar 2–2,5 V. Selain itu, pasangan motor pertama punya deadzone yang jauh berbeda (kiri 70, kanan 50), jadi robot selalu melenceng dan berputar.

Kami lalu pindah ke driver MOSFET TB6612FNG yang hanya memakan sekitar 0,1 V, memilih dua motor yang paling mirip dari 7 motor cadangan (sama-sama ~50 PWM), dan menambahkan parameter L/R Trim yang bisa diatur langsung dari web UI.

**2. Integral windup dan roda berputar liar setelah jatuh**

Batas `INTEGRAL_MAX` awalnya diterapkan sebelum dikalikan Ki, sehingga windup bisa mencapai ribuan PWM dan robot lambat merespons saat harus berganti arah. Masalah lain muncul setelah robot jatuh lalu diberdirikan lagi: roda langsung berputar kencang dan robot tidak bisa stabil. Penyebabnya, motor sudah aktif lagi di sudut 37,9°, sementara gyro yang saat itu masih di rentang ±250°/s sempat jenuh ketika membentur lantai (~600°/s).

Solusinya, anti-windup kami ubah sehingga dibatasi langsung dalam satuan PWM (±90), rentang IMU dinaikkan ke ±1000°/s dan ±4g, ditambahkan hysteresis untuk berdiri ulang (harus tegak di bawah ±6° dan diam di bawah 30°/s selama 0,4 detik), dan gain Madgwick dinaikkan secara adaptif (3,5 → 0,6 → 0,1) selama status `FALL`.

**3. Ayunan maju-mundur makin besar dan Target terkunci di −6°**

Turunan numerik `(error - prevError)/dt` yang difilter terlalu berat menimbulkan *phase lag*, sehingga ayunan maju-mundur robot makin lama makin besar. Selain itu, `targetAdd` (±3°) dan `velDamp` (±3°) yang saling menumpuk sempat mengunci Target di −6° ketika arah motor yang baru terpasang ternyata terbalik.

Kami beralih memakai laju sudut langsung dari gyro MPU-6050 (`d.gy`) sebagai D-term, membatasi total offset dengan `AUTO_OFFSET_MAX_DEG = ±3,0°`, memperbesar `PWM_DAMP_GAIN` menjadi 0,035, dan mengubah default Kt menjadi 0 untuk menghilangkan efek pegas pada ayunan lambat.

**4. Perintah maju dari joystick malah dilawan sistem keseimbangan**

Karena `velDamp` selalu mengerem ke arah nol (`-0,035 * pwmLp`), dorongan kecil dari joystick langsung dibatalkan sebelum roda sempat melewati deadzone. Akibatnya robot hanya bergetar di tempat.

Kendali gerak kami ubah menjadi cruise control (`velDamp = -0,035 * (pwmLp - drivePwmTarget)`). Joystick bulat juga kami ganti dengan tombol Maju/Mundur dan Kiri/Kanan dalam tampilan landscape, ditambah pengatur kelajuan yang bisa diubah langsung dan penskalaan otomatis ketika robot maju sambil berbelok.

**5. Masalah mekanik sasis v1, strapping pin, dan daya**

Sasis cetakan pertama bermasalah: baut PCB saling bertabrakan dan lubang motor TT longgar sehingga motor selip. Di sisi elektronik, pin G12 ternyata merupakan strapping pin saat boot ESP32, dan ESP32 berisiko mengalami *brownout* ketika motor tiba-tiba berbalik arah.

Kami merevisi desain menjadi sasis v2 (pocket motor 2 mm, hex nut trap M3, Deck 2 ditinggikan, spacer roda 1,4 mm), memasang resistor pull-down R1 10 kΩ di G12, dan memisahkan daya logika memakai LM2596 (5,00 V) dengan dua elko 470 µF.

---

## 8. Kesimpulan & Video Demonstrasi

**Kesimpulan**

1. Self-balancing robot Kelompok 10 berhasil dirancang dan dirakit dengan sasis 3D modular berukuran 16,58 × 7,80 × 19,57 cm. Robot dapat menjaga keseimbangan sendiri dengan stabil, dan tetap stabil ketika dikendalikan maju, mundur, dan berbelok dari smartphone.
2. Kombinasi pembagian tugas dual-core ESP32 (control loop 500 Hz di Core 1, WiFi SoftAP + WebSocket di Core 0), sensor fusion Madgwick AHRS dengan rentang ±1000°/s, PID dengan D-term dari gyro, cruise control, serta TB6612FNG dengan motor yang sudah dicocokkan berhasil mengatasi masalah utama motor TT kuning, yaitu deadzone, backlash, perbedaan karakter kiri-kanan, dan pemulihan setelah jatuh.
3. Simulator 3D digital twin (`sim/`) membantu kami menemukan bug lebih cepat, seperti windup, latch, false stall, dan masalah kombinasi belok, sebelum kode diunggah ke robot sungguhan.

**Video demonstrasi:** [Tonton di YouTube](https://youtu.be/YZMBeLl2a2U)

[![Video demonstrasi](assets/Demo.jpg)](https://youtu.be/YZMBeLl2a2U)

---

## 9. Referensi & Lisensi

1. **Archlab Science Tokyo — `robbit_project` (`robbit-esp`):** [github.com/archlab-sciencetokyo/robbit_project](https://github.com/archlab-sciencetokyo/robbit_project) *(MIT License)* — Referensi arsitektur control loop 500 Hz, kompensasi deadzone motor, dan auto-trim torsi (`Kt`).
2. **x-io Technologies — `Fusion` (`FusionAhrs` / Madgwick AHRS):** [github.com/xioTechnologies/Fusion](https://github.com/xioTechnologies/Fusion) *(MIT License)* — Algoritma sensor fusion quaternion IMU (S. O. H. Madgwick).

### Lisensi
Proyek ini dirilis di bawah **MIT License** (lihat file `LICENSE`). Bagian algoritma Madgwick AHRS mengikutsertakan hak cipta asli dari `x-io Technologies` dan `Archlab Science Tokyo` sesuai ketentuan lisensi MIT.

## Struktur Direktori & Panduan Singkat (`Makefile`, Git Bash)

```text
FP-Embed-SelfBalancingRobot-Kelompok-10/
├── src/          # Firmware utama dual-core 500 Hz (main.cpp)
├── include/      # Header modul: config.h, mpu6050_driver.h, madgwick.h, tb6612_driver.h, web_ui.h
├── test/         # Kode uji terpisah: test_imu/ dan test_motor/
├── assets/       # Skematik wiring, layout PCB, gambar CAD, dan grafik Teleplot
├── cad/          # Sumber OpenSCAD (chassis.scad) dan 6 file STL siap cetak
├── sim/          # Simulator 3D digital twin berbasis WebGL (500 Hz, RK4) dan benchmark
├── Makefile      # Perintah singkat untuk build, upload, monitor, dan simulasi (Git Bash)
└── README.md     # Laporan proyek
```

- **Upload firmware utama:** jalankan `make upload-main`, sambungkan HP ke WiFi `Chungpa-10` (password `12345678`), lalu buka `http://192.168.4.1`. Putar HP ke landscape atau ketuk tombol ⛶ Full.
- **Uji sub-modul:** `make upload-imu` untuk uji IMU dengan Teleplot, `make upload-motor` untuk uji arah motor dan sweep deadzone, dan `make monitor` untuk membuka serial monitor 115200 baud.
- **Simulator 3D:** `make sim` lalu buka `http://127.0.0.1:8765`, atau `make bench` untuk mengekspor grafik ke `sim/output/`.
