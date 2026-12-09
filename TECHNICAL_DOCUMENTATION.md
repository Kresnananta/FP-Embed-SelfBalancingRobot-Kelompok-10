# Dokumentasi Teknis Lengkap — Self-Balancing Robot (Kelompok 10)

> Dokumen referensi rekayasa lengkap proyek **Self-Balancing Robot — Praktikum Sistem Tertanam (Lab B401, FTEIC — ITS)**.  
> Mencakup pemodelan fisika, desain mekanik CAD v2, elektronika & PCB perfboard 7×9 cm, bedah firmware Dual-Core 500 Hz, protokol WebSocket & Web UI Landscape, metodologi *motor matching*, Digital Twin Simulator 3D, serta log rekayasa lengkap dari prototipe awal hingga sistem stabil.

---

## Daftar Isi
1. [Ringkasan Spesifikasi Sistem](#1-ringkasan-spesifikasi-sistem)
2. [Pemodelan Matematika & Fisika Sistem](#2-pemodelan-matematika--fisika-sistem)
3. [Desain Mekanik & CAD 3D Modular v2](#3-desain-mekanik--cad-3d-modular-v2)
4. [Desain Elektronika, PCB 7×9 cm & Power Management](#4-desain-elektronika-pcb-79-cm--power-management)
5. [Arsitektur Firmware Dual-Core ESP32](#5-arsitektur-firmware-dual-core-esp32)
6. [Protokol Komunikasi WebSocket, NVS Flash & Web UI Landscape](#6-protokol-komunikasi-websocket-nvs-flash--web-ui-landscape)
7. [Prosedur Uji Sub-Modul, Motor Matching & Panduan Tuning PID](#7-prosedur-uji-sub-modul-motor-matching--panduan-tuning-pid)
8. [Digital Twin Simulator 3D WebGL & Verifikasi Kuantitatif](#8-digital-twin-simulator-3d-webgl--verifikasi-kuantitatif)
9. [Log Rekayasa (*Engineering Changelog*): Masalah Nyata & Solusi](#9-log-rekayasa-engineering-changelog-masalah-nyata--solusi)

---

## 1. Ringkasan Spesifikasi Sistem

| Kategori | Parameter | Spesifikasi Aktual |
| :--- | :--- | :--- |
| **Dimensi & Massa** | Dimensi Eksternal (L × P × T) | `165,8 × 78,0 × 195,7 mm` *(batas Guidebook: ≤ 200 × 300 mm)* |
| | Jarak Antar Roda (*Track Width*) | `139,3 mm` (`2 × 69,65 mm`) |
| | Diameter Roda & Spacer | Roda ICHIBOT `Ø67,4 mm` (`r = 33,7 mm`) + 2× Spacer Ring `1,4 mm` |
| | Massa Total & CoG | `~420 g` (Sasis PLA `~101,4 g` + Elektronika/Baterai `~319 g`); tinggi CoG `~95 mm` di atas poros |
| **Komputasi** | Mikrokontroler | ESP32 DevKitC 38-Pin USB-C (Dual-Core 240 MHz, FreeRTOS, WiFi 2,4 GHz) |
| | Frekuensi Control Loop | **500 Hz** deterministik (`T_s = 2000 µs` pada Core 1 via `micros()`) |
| | Komunikasi & Penyimpanan | Core 0: WiFi SoftAP `SBR-Kelompok`, HTTP `:80`, WebSocket `:81`, NVS Flash `"sbr_cfg"` |
| **Sensorik** | IMU 6-Axis | GY-521 MPU-6050 di Deck 1 (`h_imu = 8 mm` di atas poros), I2C 400 kHz (`SCL=G33, SDA=G32`, `0x68`) |
| | Konfigurasi Hardware IMU | DLPF `42 Hz`, Gyro `±1000°/s` (`32,8 LSB/(°/s)`), Accel `±4g` (`8192 LSB/g`) |
| | Sensor Fusion | Madgwick AHRS quaternion NWU, gain adaptif (`0,9 → 0,1` startup; `3,5 → 0,6 → 0,1` re-stand) |
| **Aktuator & Daya** | Driver Motor | TB6612FNG Dual MOSFET H-Bridge (`R_on ≈ 0,5 Ω`, PWM `10 kHz` 8-bit `0..255`) |
| | Motor DC | 2× Yellow TT Gearbox 1:48 (3–6V), *matched pair* start `PWM ~50` pada TB6612FNG |
| | Baterai & Regulator | 2× EVE 18650 Seri 2S (`7,4–8,4V`) + LM2596 Voltmeter eksternal (`5,00V`) + 2× Elko `470µF` |
| **Kendali & UI** | Algoritma Utama | PID (Hardware Gyro D-Term + Anti-Windup `±90 PWM`) + Cruise-Control Velocity Loop + Fall Latch |
| | Antarmuka Remote | Web Landscape Multi-Touch D-Pad (Maju/Mundur + Kiri/Kanan) + Pengatur Kelajuan Live + Panel Tuning 2-Kolom |

---

## 2. Pemodelan Matematika & Fisika Sistem

### 2.1 Dinamika Bandul Terbalik 3D Terkopel (*Euler-Lagrange*)
Keadaan dinamik robot beroda dua dimodelkan dalam 9 variabel keadaan (`sim/physics_3d.py`):
$$\mathbf{s} = [x,\; y,\; \psi,\; \theta,\; v,\; \omega_\psi,\; \dot{\theta},\; \phi_L,\; \phi_R]^T$$
dengan $(x,y)$ posisi planar, $\psi$ sudut *yaw*, $\theta$ sudut kemiringan *pitch* (positif saat condong ke depan), $v$ kecepatan maju, $\omega_\psi$ laju belok, dan $\phi_L, \phi_R$ sudut putar roda kiri/kanan.

Persamaan gerak terkopel translasi-pitch dan yaw:
$$\begin{bmatrix} M_{\text{eff}} & m_b l \cos\theta \\ m_b l \cos\theta & J_{\text{eff}} \end{bmatrix} \begin{bmatrix} \dot{v} \\ \ddot{\theta} \end{bmatrix} = \begin{bmatrix} \frac{\tau_L + \tau_R}{r} + m_b l \dot{\theta}^2 \sin\theta - b_v v \\ m_b g l \sin\theta + m_b l^2 \omega_\psi^2 \sin\theta \cos\theta - (\tau_L + \tau_R) - b_\theta \dot{\theta} + \tau_{\text{dist}} \end{bmatrix}$$

$$I_{z,\text{eff}} \dot{\omega}_\psi = \frac{W}{2r}(\tau_R - \tau_L) - b_\psi \omega_\psi$$

di mana:
- $M_{\text{eff}} = m_b + m_w + \frac{I_w}{r^2}$ (`m_b = 0,350 kg`, `m_w = 0,070 kg`, `r = 0,0337 m`, `I_w = 5,5×10⁻⁵ kg·m²`)
- $J_{\text{eff}} = I_b + m_b l^2$ (`I_b = 0,00145 kg·m²`, `l = 0,095 m`)
- Suku $+m_b l^2 \omega_\psi^2 \sin\theta \cos\theta$ adalah **torsi sentrifugal saat maju sambil berbelok** — inilah alasan fisis mengapa firmware menerapkan *auto-scaling* (`throttle × 0,65`, `steer × 0,55`) ketika tombol Maju/Mundur dan Kiri/Kanan ditekan bersamaan.

### 2.2 Model Motor DC Brushed & Prinsip Virtual Velocity Sensor (`pwm_avg ∝ v`)
Untuk motor DC TT 1:48 dengan resistansi jangkar $R_a \approx 4{,}2\,\Omega$, resistansi MOSFET TB6612 $R_{\text{on}} \approx 0{,}5\,\Omega$, konstanta torsi efektif $K_t \approx 0{,}068\,\text{N·m/A}$, dan konstanta *back-EMF* $K_e \approx 0{,}255\,\text{V·s/rad}$:
$$I = \frac{V_{\text{cmd}} - K_e \omega_w}{R_a + R_{\text{on}}}, \qquad \tau = K_t I$$

Saat robot berdiri seimbang ($\theta \approx 0$), torsi netto roda rata-rata mendekati nol ($\tau \approx 0$), sehingga $V_{\text{cmd}} \approx K_e \omega_w = \frac{K_e}{r} v$. Artinya, **tanpa sensor encoder roda**, sinyal *low-pass filter* dari output PID (`pwmLp`) berbanding lurus langsung dengan kecepatan linear roda ($v_{\text{est}} \propto \text{pwmLp}$, rasio empiris simulasi $\approx 245\,\text{PWM per m/s}$). Properti inilah yang dimanfaatkan sebagai basis **Cruise-Control Velocity Loop** (`velDamp`).

### 2.3 Analisis Penempatan IMU di Deck 1 (`h_imu = 8 mm`)
Akselerometer yang dipasang setinggi $h_{\text{imu}}$ di atas poros roda merasakan percepatan gravitasi sekaligus percepatan linear dan tangensial bodi:
$$a_x = -\sin\theta + \frac{\dot{v}\cos\theta + h_{\text{imu}}\ddot{\theta}}{g}, \qquad a_z = \cos\theta + \frac{\dot{v}\sin\theta - h_{\text{imu}}\dot{\theta}^2}{g}$$
Dengan menempatkan GY-521 MPU-6050 di **Deck 1** (`h_imu = 8 mm` tepat di atas poros roda) alih-alih di Deck 2 (`100 mm`), gangguan akselerasi tangensial $h_{\text{imu}}\ddot{\theta}$ mengecil hingga **>12×**, sebagaimana terbukti pada `sim/output/bench_3_imu_deck1_vs_deck2.png`.

### 2.4 Kecepatan Jatuh & Kebutuhan Rentang Gyro `±1000°/s`
Dari konservasi energi saat robot jatuh dari tegak ($0^\circ$) ke lantai ($76^\circ$):
$$\omega_{\text{imp}} \approx \sqrt{\frac{2 m_b g l (1 - \cos 76^\circ)}{J_{\text{eff}}}} \approx 10{,}4\,\text{rad/s} \approx \mathbf{594^\circ/\text{s}}$$
Pada konfigurasi standar MPU-6050 (`±250°/s`), gyro pasti jenuh (*clipped*) setiap kali robot jatuh ke lantai sehingga quaternion Madgwick melenceng puluhan derajat. Dengan menaikkan skala penuh ke **`±1000°/s`** (`FS_SEL = 2`, resolusi masih `0,03°/s` — 10× lebih halus dari RMS noise sensor `0,35°/s`), saturasi gyro saat jatuh tereliminasi total.

---

## 3. Desain Mekanik & CAD 3D Modular v2

Sumber desain parametrik berada di `cad/chassis.scad` dengan 6 file STL siap cetak (*watertight 2-manifold*, 0-support) di `cad/stl/`.

### 3.1 Rincian 6 Part STL v2

| File STL | Fungsi & Fitur Utama | Estimasi Massa PLA |
| :--- | :--- | :---: |
| `cad/stl/side_frame_switch.stl` | Dinding samping kanan dengan slot saklar rocker, *motor pocket* masuk 2,0 mm, jendela strap motor terbuka, lubang poros `Ø9,5 mm` | ~22,5 g |
| `cad/stl/side_frame_plain.stl` | Dinding samping kiri simetris dengan *motor pocket* 2,0 mm + celah *roll-guard* atas | ~23,0 g |
| `cad/stl/deck1_imu.stl` | Deck bawah dekat poros (`h_imu = 8 mm`), pola baut GY-521 (`15,0 mm` pitch), *M3 hex nut traps*, takikan motor 29 mm | ~17,5 g |
| `cad/stl/deck2_pcb.stl` | Deck tengah PCB `84×64 mm`, platform terangkat (`Z = 14,5 mm`) agar bebas kepala baut M3×15mm + *M3 hex nut traps* | ~21,2 g |
| `cad/stl/deck3_battery.stl` | Deck atas holder 2×18650 (menaikkan inersia $J_{\text{eff}}$ agar ayunan lebih lambat & mudah dikontrol) + ruang bawah untuk LM2596 Voltmeter | ~15,8 g |
| `cad/stl/wheel_spacer_ring_x2.stl` | Sepasang ring spacer poros `1,4 mm` agar ban ICHIBOT tidak bergesekan dengan dinding PLA | ~1,4 g |
| **Total Sasis PLA v2** | **6 Part Modular (0 Support)** | **~101,4 g** |

### 3.2 Evolusi Revisi CAD (v1 → v2) & Peta Perakitan
Revisi v2 (Opsi A) dilakukan setelah *fit-check* cetak 3D v1:
- Penambahan *recessed motor pocket* 2,0 mm dan jendela samping terbuka untuk badan motor & strap putih agar motor TT duduk pas tanpa miring.
- Penambahan *M3 hex nut traps* di Deck 1 & Deck 2 serta elevasi dudukan PCB di Deck 2 agar tidak berbenturan dengan kepala baut flensa `M3×15mm`.
- Pembukaan sudut Deck 3 di sekitar baut `Y = ±18 mm` agar obeng mudah masuk saat perakitan.
- Kebutuhan baut total: **18× `M3×15mm`** (dinding ke 3 deck & PCB) dan **4× `M3×30mm`** (pengikat 2 motor TT).

| Peta Komponen Sasis v2 | Peta Baut M3 Sasis v2 | Pelat Cetak 6 Part STL |
| :---: | :---: | :---: |
| ![Chassis Component Map](assets/chassis_component_map.png) | ![Chassis Bolt Map](assets/chassis_bolt_map.png) | ![Chassis Parts Plate](assets/chassis_parts_plate.png) |

---

## 4. Desain Elektronika, PCB 7×9 cm & Power Management

### 4.1 Perbandingan Empiris Driver Motor: TB6612FNG vs L298N
Hasil pengukuran langsung pada 7 motor TT kuning cadangan dengan sumber baterai 2S (`~8V`):

| Aspek | L298N (BJT Lama) | TB6612FNG (MOSFET — Dipakai) | Dampak pada Robot |
| :--- | :---: | :---: | :--- |
| **Drop Tegangan Internal** | `~2,0 – 2,5 V` | `~0,1 V` (`R_on ≈ 0,5 Ω`) | Motor mendapat ~30% tegangan lebih tinggi pada baterai sama |
| **Start PWM Terukur (No-Load)** | `> 100 – 120` | **`~50`** | Resolusi kendali efektif jauh lebih lebar & responsif |
| **Frekuensi PWM** | ~1 kHz (dengung kasar) | **10 kHz** (halus & senyap) | Mengurangi getaran akustik/mekanis ke sensor IMU |
| **Ukuran & Panas** | Besar + heatsink berat | Kompak di PCB 7×9 cm, dingin | Bobot lebih ringan & tata letak ringkas |

### 4.2 Peta Pinout & Konvensi 5 Konektor JST-XH 2,54 mm
Seluruh pin kontrol ESP32 dipilih di sisi 3V3 secara berurutan agar jalur PCB **0 *trace crossing*** (hanya 1 jumper kecil atas `J1: M10→M14` di bawah TB6612FNG):

| Konektor / Modul | Pin | Tujuan di ESP32 / Power | Catatan Proteksi |
| :--- | :--- | :--- | :--- |
| **`J_IMU` (JST 4P)** | `VCC, GND, SCL, SDA` *(urut 1:1 ke GY-521)* | `3V3, GND, G33, G32` | Bus I2C 400 kHz, alamat `0x68` |
| **`J_BAT` (JST 2P)** | `VM+, GND` | Terminal input `VIN+/VIN-` LM2596 (dari saklar baterai 2S) | Dipasang Elko **`C1 470µF`** dekat `VM` |
| **`J_5V` (JST 2P)** | `5V, GND` | Output `VOUT+/VOUT-` LM2596 (**set `5,00V`**) → pin `5V` ESP32 | Dipasang Elko **`C2 470µF`** anti-brownout |
| **`J_ML` (JST 2P)** | `AO1, AO2` | Motor DC Kiri (Channel A: `PWMA=G25, AIN2=G26, AIN1=G27`) | `INVERT_LEFT_MOTOR = true` di `config.h` |
| **`J_MR` (JST 2P)** | `BO1, BO2` | Motor DC Kanan (Channel B: `BIN1=G14, BIN2=G12, PWMB=G13`) | `INVERT_RIGHT_MOTOR = true`; **`G12` + `R1 10kΩ` pull-down ke GND** agar aman saat boot/flash! |
| **TB6612 Logic** | `VCC, STBY` | Rail `3V3` ESP32 | `STBY` wajib HIGH (`3V3`) agar H-Bridge aktif |

| PCB Tampak Atas | PCB Tampak Bawah (Solder Side) | PCB X-Ray (Verifikasi 0 Crossing) |
| :---: | :---: | :---: |
| ![PCB Top](assets/pcb_top_view.png) | ![PCB Bottom](assets/pcb_bottom_view.png) | ![PCB X-Ray](assets/pcb_xray_view.png) |

---

## 5. Arsitektur Firmware Dual-Core ESP32

### 5.1 Struktur Modular Kode (`src/` & `include/`)

| File | Peran & Tanggung Jawab Teknis |
| :--- | :--- |
| `include/config.h` | Pusat seluruh konstanta pinout, konfigurasi PWM 10 kHz, polaritas motor/IMU, parameter PID default, batas safety/hysteresis, `PWM_DAMP_*`, serta konfigurasi WiFi SoftAP & Cruise-Control |
| `include/mpu6050_driver.h` | Driver I2C register langsung (400 kHz, timeout 10 ms): `begin()`, `reconfigure()` (bangunkan ulang tanpa menghapus offset gyro), `calibrateGyro(600)`, `readRaw()` (burst 14 byte `0x3B`), `readScaled()` (`±4g / 8192`, `±1000°/s / 32,8`) |
| `include/madgwick.h` | Implementasi Madgwick AHRS minimal berbasis quaternion NWU (adaptasi `FusionAhrs` / `robbit-esp`), `updateIMU()`, `setGain()`, `getPitch()`, `getRoll()` |
| `include/tb6612_driver.h` | Driver MOSFET dual-channel kompatibel otomatis ESP32 Arduino Core 2.x (`ledcSetup`) & 3.x (`ledcAttach`), `setRaw()` dan `setBalanced()` dengan kompensasi `pwmBase`, `motorTrim`, dan `deadband` |
| `include/web_ui.h` | Antarmuka HTML/CSS/JS lengkap dalam `PROGMEM` (zero CDN/offline-ready): Landscape 3-kolom Multi-Touch D-Pad + Speed Control + Panel Konfigurasi 2-Kolom |
| `src/main.cpp` | Orkestrasi Dual-Core FreeRTOS: Core 0 (`commTask`: WiFi SoftAP, HTTP, WebSocket, NVS Flash, telemetri 10 Hz) dan Core 1 (`loop()`: 500 Hz deterministik, PID, Cruise-Control, Fall Latch, Teleplot 50 Hz) |

### 5.2 Alur Eksekusi Control Loop 500 Hz (`src/main.cpp` — Core 1)
Setiap tepat **`2000 µs` (500 Hz)**, Core 1 menjalankan 10 tahap deterministik berikut:
1. **Penjadwalan Deterministik:** `if ((uint32_t)(nowUs - lastLoopUs) < LOOP_PERIOD_US) return;`, disertai proteksi anti catch-up bila jeda `> 8 ms`.
2. **Akuisisi IMU + Proteksi Glitch I2C/MPU:** Membaca `ImuData d`. Jika I2C gagal `≥ 10` kali berturut-turut atau seluruh akselerometer terbaca `(0,0,0)` `≥ 25` kali (indikasi MPU ter-reset ke mode `SLEEP` akibat benturan), sistem langsung memanggil `motors.stop()`, mengunci `fallenLatch = true`, dan memanggil `imu.reconfigure()`.
3. **Sensor Fusion Madgwick AHRS:** Memperbarui quaternion, menghitung sudut `angle` dan laju sudut hardware `gyroRate = (USE_PITCH_AXIS ? d.gy : d.gx) * ANGLE_SIGN`.
4. **Snapshot Thread-Safe & Failsafe Watchdog:** Mengambil `gParams` dan `gRemote` di bawah `portENTER_CRITICAL(&sharedMux)`. Jika tidak ada paket remote `> 450 ms`, `rawThrottle` & `rawSteer` otomatis menjadi `0` (robot berhenti di tempat dan tetap menyeimbangkan diri).
5. **Shaping, Auto-Scaling Belok & Ramping:**
   - Kurva halus `0,7·raw + 0,3·raw³`.
   - Jika maju/mundur dan kiri/kanan ditekan bersamaan: `cmdThrottle *= 0,65f`, `cmdSteer *= 0,55f`.
   - `drivePwmTarget` di-ramp menuju `cmdThrottle * p.driveSpeed` (`±0,25 PWM/loop`), `steerRamp` di-ramp menuju `cmdSteer * MAX_STEER_PWM` (`±0,15 PWM/loop`).
6. **Safety Cutoff (`> 38°`), Hysteresis Re-Stand & Gain Adaptif Madgwick:**
   - Jika `|angle - targetAngle| > 38°` → `fallenLatch = true`.
   - Saat `fallenLatch == true`: motor mati total, gain Madgwick dinaikkan ke **`3,5`** (konvergensi cepat $\tau \approx 0{,}29\,\text{s}$). Ketika robot ditegakkan **`< ±6°`** dan ditahan tenang **`|gyroRate| < 30°/s`**, `recoverHold` menghitung hingga `200` loop (`0,4 s`; di separuh akhir gain diturunkan ke `0,6`), lalu `fallenLatch = false`, gain kembali ke **`0,1`**, dan seluruh state PID di-nol-kan bersih (zero *derivative kick*).
7. **Cruise-Control Velocity Loop Terpadu:**
   $$\text{velDamp} = \text{clamp}\big(-0{,}035 \cdot (\text{pwmLp} - \text{drivePwmTarget}),\;-2{,}8^\circ,\;+2{,}8^\circ\big)$$
   $$\text{autoOffset} = \text{clamp}(\text{targetAdd} + \text{velDamp},\;-3{,}0^\circ,\;+3{,}0^\circ), \qquad \text{targetRef} = \text{targetAngle} + \text{autoOffset}$$
8. **Perhitungan PID (Hardware Gyro D-Term + Anti-Windup PWM):**
   $$I_k = \text{clamp}\big(I_{k-1} + K_i \cdot (\text{angle} - \text{targetRef}) \cdot \Delta t,\;-90,\;+90\big)$$
   $$D_k = 0{,}50\,D_{k-1} + 0{,}50\,\text{gyroRate}$$
   $$u_k = \text{clamp}\big(K_p(\text{angle} - \text{targetRef}) + I_k + K_d D_k,\;-220,\;+220\big)$$
   Dilanjutkan pembaruan `pwmLp = 0,985·pwmLp + 0,015·u_k` dan opsional auto-trim `Kt` saat diam.
9. **Differential Mixing & Kompensasi TB6612FNG:** `leftCmd = u_k + steerRamp`, `rightCmd = u_k - steerRamp` → `motors.setBalanced(...)` menambahkan `pwmBase` + `motorTrim` (dengan zona tenang `±3,0`).
10. **Telemetri:** Snapshot ke Core 0 pada `20 Hz` (dikirim WebSocket `10 Hz`) dan Serial Teleplot `50 Hz` (`>Raw`, `>Angle`, `>Target`, `>Out`).

### 5.3 Peta Register MPU-6050 (`include/mpu6050_driver.h`)

| Register | Alamat | Nilai Hex | Konfigurasi Aktual | Alasan Rekayasa |
| :--- | :---: | :---: | :--- | :--- |
| `PWR_MGMT_1` | `0x6B` | `0x01` | Wake up + PLL Gyro X | Clock jauh lebih stabil dari osilator RC internal |
| `CONFIG` | `0x1A` | `0x03` | DLPF_CFG = 3 (~42 Hz) | Memotong noise getaran frekuensi tinggi gearbox TT |
| `GYRO_CONFIG` | `0x1B` | `0x10` | FS_SEL = 2 (`±1000°/s`, `32,8 LSB`) | Mencegah saturasi gyro saat benturan jatuh (~600°/s) |
| `ACCEL_CONFIG` | `0x1C` | `0x08` | AFS_SEL = 1 (`±4g`, `8192 LSB`) | Mencegah saturasi akselerometer saat pengereman/benturan |

---

## 6. Protokol Komunikasi WebSocket, NVS Flash & Web UI Landscape

### 6.1 Protokol Teks WebSocket (`ws://192.168.4.1:81/`)

| Arah | Prefix | Format Pesan | Fungsi |
| :---: | :---: | :--- | :--- |
| HP → ESP32 | `J` | `J,<throttle>,<steer>` | Perintah arah (`-1..+1`) setiap tekan/lepas tombol + keepalive `120 ms` |
| HP → ESP32 | `V` | `V,<driveSpeed>` | Ubah kelajuan live (`20..95 PWM`) langsung dari layar kontrol |
| HP → ESP32 | `P` | `P,<t>,<kp>,<ki>,<kd>,<pbase>,<kt>,<mtrim>,<dspd>` | Kirim seluruh 8 parameter tuning live ke RAM ESP32 |
| HP → ESP32 | `S` | `S` | Simpan seluruh 8 parameter permanen ke NVS Flash (`"sbr_cfg"`) |
| HP → ESP32 | `R` | `R` | Reset seluruh parameter ke default `include/config.h` & simpan ke Flash |
| HP → ESP32 | `G` | `G` | Minta ESP32 mengirim snapshot parameter aktif |
| ESP32 → HP | `C` | `C,<t>,<kp>,<ki>,<kd>,<pbase>,<kt>,<mtrim>,<dspd>` | Sinkronisasi slider & kotak angka HP saat koneksi baru / Reset |
| ESP32 → HP | `T` | `T,<angle>,<targetRef>,<leftCmd>,<rightCmd>,<standing>` | Telemetri live `10 Hz` (status `1` = `BALANCE`, `0` = `FALL (<6°)`) |

### 6.2 Peta Penyimpanan Permanen NVS Flash (Namespace `"sbr_cfg"`)
Menyimpan parameter menggunakan `Preferences` ESP32 (partisi NVS terpisah dari flash program, sehingga **upload firmware baru tidak menghapus hasil tuning** kecuali tombol **Reset** ditekan):

| Kunci NVS | Variabel `TuningParams` | Default `config.h` | Rentang Aman |
| :---: | :--- | :---: | :---: |
| `"target"` | `targetAngle` | `0,00°` | `-15,0 .. +15,0°` |
| `"kp"` | `kp` | `24,0` | `0 .. 80` |
| `"ki"` | `ki` | `65,0` | `0 .. 400` |
| `"kd"` | `kd` | `0,95` | `0 .. 5,0` |
| `"pbase"` | `pwmBase` | `24` | `0 .. 150` |
| `"kt"` | `kt` | `0,0` | `0 .. 80` |
| `"mtrim"` | `motorTrim` | `0,0` | `-40 .. +40` |
| `"dspd"` | `driveSpeed` | `60` | `20 .. 95` |

### 6.3 Fitur Utama Antarmuka Web Landscape (`include/web_ui.h`)
- **Multi-Touch Pointer Tracking (`Map<pointerId, dir>`):** Memungkinkan jempol kiri menahan **MAJU** sementara jempol kanan menekan/melepas **KIRI/KANAN** secara independen tanpa saling memutus sinyal.
- **Preset Kelajuan & Slider Live:** `Pelan (40)` (~0,22 m/s), `Sedang (60)` (~0,31 m/s), `Cepat (80)` (~0,40 m/s), plus tombol `STOP GERAK` dan auto-stop saat tab ditutup/kehilangan fokus (`blur`/`visibilitychange`).
- **Akses Konfigurasi 1-Ketuk (`⚙ Konfigurasi`):** Beralih ke grid 2-kolom *landscape* berisi seluruh 8 parameter dengan slider, tombol `-`/`+`, dan `<input type="number" inputmode="decimal">` (*selectable* di mobile dengan `user-select: text`).
- **Mode Fullscreen Landscape (`⛶ Full`):** Memanggil `requestFullscreen()` + `screen.orientation.lock('landscape')` di Chrome Android, dengan fallback responsif otomatis jika dibuka dalam mode *portrait*.

---

## 7. Prosedur Uji Sub-Modul, Motor Matching & Panduan Tuning PID

### 7.1 Daftar Perintah `Makefile` (Git Bash di Windows)
`Makefile` menggunakan `python -m platformio` untuk melewati kebijakan Windows App Control yang memblokir `pio.exe`:

| Perintah | Fungsi |
| :--- | :--- |
| `make upload-imu` | Beralih `src_dir = test/test_imu` & upload (cek alamat I2C `0x68`, kalibrasi gyro, plot `Raw` vs `Filtered`) |
| `make upload-motor` | Beralih `src_dir = test/test_motor` & upload (uji arah `f/b/l/r`, sweep deadzone `d`, PWM manual) |
| `make upload-main` | Beralih `src_dir = src` & upload firmware utama Dual-Core 500 Hz + Web Remote Landscape |
| `make monitor` / `make um` | Buka Serial Monitor `115200 baud` (atau upload + monitor langsung) |
| `make sim` / `make bench` | Jalankan Simulator 3D WebGL (`http://127.0.0.1:8765`) / ekspor grafik benchmark ke `sim/output/` |

### 7.2 Metodologi *Motor Matching* (Seleksi 2 Motor Kembar)
Untuk menyeleksi 2 motor terbaik dari 7 motor DC TT kuning cadangan, digunakan setup uji bangku **ESP32 DevKit + TB6612FNG** pada baterai 2S penuh (~8V) dengan PWM `10 kHz`:
1. Beri label nomor tiap motor dan pasang penanda selotip di poros.
2. Jalankan *sweep* maju (`15 → 110`, step `+5`) dan mundur (`-15 → -110`, step `-5`) pada 2 motor sekaligus.
3. Pilih pasangan yang memenuhi 4 kriteria: (a) deadzone maju ≈ mundur, (b) deadzone kiri ≈ kanan (diperoleh pasangan **`~50 / ~50 PWM`**), (c) *backlash* roda gigi plastik paling kecil saat digoyang tangan, dan (d) kecepatan putar visual identik saat uji tukar channel A↔B.

### 7.3 Matriks Troubleshooting & Tuning PID Langsung dari HP

| Gejala pada Robot | Penyebab Fisik / Kontrol | Aksi Penyesuaian di Web HP |
| :--- | :--- | :--- |
| Bergetar halus/cepat (*jitter*) saat diam | `PWM Base` melewati gesekan dinamis atau `Kd` terlalu besar | Turunkan **`PWM Base`** (`-2`), atau turunkan **`Kd`** (`-0,10`) |
| Lembek saat didorong & kalah mengejar jatuh | `Kp` terlalu rendah atau `PWM Base` terlalu jauh di bawah deadzone | Naikkan **`Kp`** (`+2`), jaga `PWM Base` tepat di bawah ambang jitter (`~24–26`) |
| Berdiri tenang tapi terus merayap pelan ke **1 arah** | Offset titik berat mekanik (CoG) belum nol | Jika `PWM` positif → **turunkan `Target (°)`** (`-0,2°`); jika `PWM` negatif → **naikkan `Target (°)`** (`+0,2°`) sampai rata-rata `PWM ≈ 0` |
| Mengayun pelan depan-belakang makin besar | `Kt` terlalu besar (efek pegas) atau `Kd` kurang | Turunkan **`Kt`** ke **`0` – `2`**, naikkan **`Kd`** (`+0,10`) |
| Jalan lurus agak melengkung ke kiri / kanan | Sisa asimetri motor kiri vs kanan | Melengkung ke kiri → **`L/R Trim` `+`**; melengkung ke kanan → **`L/R Trim` `-`** |
| Terlalu cepat / pelan saat tombol arah ditekan | `driveSpeed` belum sesuai arena | Geser **`Kelajuan`** langsung di layar kontrol (`Pelan 40 / Sedang 60 / Cepat 80`) |
| Setelah jatuh tidak mau aktif lagi | Proteksi hysteresis re-stand aktif (`FALL (<6°)`) | Tegakkan robot `< ±6°` dan **tahan diam ~0,5 detik** sampai status kembali `BALANCE` |

---

## 8. Digital Twin Simulator 3D WebGL & Verifikasi Kuantitatif

Untuk mempercepat validasi perubahan algoritma sebelum diuji di perangkat keras asli, dibangun simulator 3D Digital Twin berbasis Python (`numpy`, `matplotlib`, `ThreadingHTTPServer`) + Three.js WebGL yang memuat langsung 6 mesh `.stl` v2 dari `cad/stl/` pada arena Bunker Challenge:
- `sim/robot_params.py`: Parameter fisik riil v2 (massa, inersia, CoG, TT motor, backlash, DLPF 42 Hz, noise getaran).
- `sim/physics_3d.py`: Integrator **RK4 500 Hz** untuk dinamika 3D Euler-Lagrange + backlash gearbox + roll-guard lantai `±76°`.
- `sim/controller.py`: Port **1-ke-1** dari `madgwick.h`, `tb6612_driver.h`, dan `src/main.cpp`.
- `sim/track_bunker.py`, `sim/server_3d.py`, `sim/viewer_3d.html`: Cockpit 3D real-time 60 FPS dengan osiloskop live, injeksi dorongan (*push*), dan autopilot slalom.

### Hasil Verifikasi Kuantitatif Firmware Final (Di Simulator 1:1)

| Skenario Pengujian | Parameter Uji | Hasil Terukur | Status |
| :--- | :--- | :--- | :---: |
| **Berdiri 20 s + Dorongan Sedang (`0,22 N·m`)** | `Kp=24, Ki=65, Kd=0.95, Base=24, Vmax=220` | `idle RMS = 0,69°` → `late RMS = 0,64°`, jarak luncur `0,59 m` | **Lulus** |
| **Berdiri 20 s + Dorongan Keras (`0,30 N·m`)** | Sama seperti di atas | Tetap berdiri, `late RMS = 0,65°`, jarak luncur `1,02 m` | **Lulus** |
| **Jatuh + Korupsi Sudut `35°` → Angkat → Tahan 0,4 s** | Simulasi benturan lantai ekstrem | `premature_spin = False`, error pulih `35° → 0,54°`, berdiri stabil `RMS = 0,65°` | **Lulus** |
| **Kompensasi Asimetri (`L=70 / R=50`) via `L/R Trim`** | `motorTrim = 0` vs `motorTrim = +20` | Tanpa trim melenceng `-164,6°`; dengan trim `+20` lurus **`0,00°` yaw drift** | **Lulus** |
| **12 Manuver Tombol D-Pad (`Pelan 40 / Sedang 60 / Cepat 80`)** | `MAJU`, `MUNDUR`, `MAJU+KANAN`, `PUTAR` | **12/12 lulus tanpa jatuh** (`0,22 / 0,31 / 0,40 m/s`), berhenti mulus (`stop_v ≈ 0,00 m/s`) | **Lulus** |

![Benchmark Slalom Bunker Challenge](sim/output/bench_2_bunker_slalom.png)

---

## 9. Log Rekayasa (*Engineering Changelog*): Masalah Nyata & Solusi

Tabel berikut merangkum seluruh iterasi *debugging* nyata sepanjang proyek sebagai bahan evaluasi laporan dan tanya-jawab presentasi:

| No | Masalah Nyata yang Ditemui | Akar Masalah (*Root Cause*) | Solusi Rekayasa yang Diterapkan |
| :-: | :--- | :--- | :--- |
| 1 | Cetak 3D sasis v1 mengalami benturan kepala baut di PCB & lubang motor TT kurang pas | Belum ada *motor pocket*, nut trap heksagonal, dan elevasi Deck 2 | Revisi menyeluruh CAD menjadi **v2 (6 STL 0-support)** + spacer roda `1,4 mm` |
| 2 | Motor baru bergerak pada `PWM > 100` saat dites memakai L298N | Voltage drop BJT L298N mencapai `~2,0–2,5V` pada baterai 2S | Migrasi ke **TB6612FNG Dual MOSFET** (drop `~0,1V`), deadzone turun ke `~50` |
| 3 | Roda terkunci satu arah >3 detik saat dimiringkan balik di udara | `INTEGRAL_MAX` membatasi integral sebelum dikali `Ki` (windup hingga ±10.200 PWM) | Akumulasi langsung `Ki·error·dt` dalam satuan PWM dengan batas `±90 PWM` |
| 4 | Input angka di Web HP Android tidak bisa diketik | CSS `*{user-select:none}` memblokir fokus keyboard pada `<input type="number">` | Memindahkan `user-select:none` ke `body`, memberi `user-select:text`, `inputmode="decimal"`, dan tombol `-`/`+` |
| 5 | Robot berputar / berjalan bengkok saat balancing maupun kontrol manual | Motor kiri lama memiliki deadzone `70`, sedangkan kanan `50` | Menambahkan **`L/R Trim`** live + melakukan **motor matching** 7 cadangan → dapat pasangan kembar `50/50` |
| 6 | Setelah jatuh lalu diberdirikan ulang, roda berputar kencang & gagal stabil | (a) Tidak ada hysteresis re-stand (langsung aktif di `37,9°`); (b) gyro `±250°/s` jenuh saat benturan (~600°/s) & Madgwick `gain=0,1` butuh >10 s pulih | Hysteresis latch `< ±6°` & `|gyro| < 30°/s` selama `0,4 s` + naikkan IMU ke **`±1000°/s` & `±4g`** + gain Madgwick adaptif **`3,5 → 0,6 → 0,1`** + `imu.reconfigure()` |
| 7 | Ayunan depan-belakang makin lama makin besar | *Phase lag* turunan numerik `(e - e_prev)/dt` + pegas `Kt` terlalu kuat + `stallCount` sempat memotong rem di tengah luncuran | D-term langsung dari **hardware gyro `d.gy`**, hapus `stallCount`, set `Kt` default `0`, kuatkan `PWM_DAMP_GAIN = 0,035` |
| 8 | `Target` di Web HP sempat terkunci di `-6,00°` & roda ngebut ke arah salah | Penumpukan `targetAdd (-3°)` + `velDamp (-3°)` = `-6°` diperparah polaritas motor baru yang terbalik | Batas gabungan `AUTO_OFFSET_MAX_DEG = ±3,0°` + membalik `INVERT_LEFT/RIGHT_MOTOR = true` |
| 9 | Robot lembek saat didorong & terus mengejar arah jatuh | `DEFAULT_VMAX` sempat dipotong ke `145` (hanya 66% daya motor) sehingga kalah cepat menyalip titik berat | Mengembalikan **`DEFAULT_VMAX = 220`** penuh (pembatasan kecepatan jalan dipisah ke `driveSpeed`) |
| 10 | Dorongan maju joystick hanya bikin *jitter* di tempat & tidak maju; belok saat maju rentan jatuh | `velDamp` mengerem ke `0` sehingga melawan `driveTilt`; tombol maju+belok bersamaan menambah torsi sentrifugal | **Cruise-Control terpadu** `velDamp = -0,035·(pwmLp - drivePwmTarget)` + **Web Remote Landscape D-Pad** dengan pengatur **Kelajuan (`20–95`)** + auto-scaling belok (`0,65× / 0,55×`) |
