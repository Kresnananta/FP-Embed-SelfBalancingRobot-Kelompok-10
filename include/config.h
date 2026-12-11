#pragma once
#include <Arduino.h>

// ============================================================================
// 1. PINOUT ESP32 DEVKITC 38-PIN (Semua di sisi 3V3 / breadboard)
// ============================================================================

// --- GY-521 MPU-6050 (Dipasang di Deck 1 Chassis, terhubung ke PCB via JST 4-Pin) ---
constexpr int PIN_I2C_SCL = 33; // G33 -> SCL
constexpr int PIN_I2C_SDA = 32; // G32 -> SDA
constexpr uint8_t MPU6050_ADDR = 0x68; // Default (AD0 = GND)

// --- TB6612FNG Dual MOSFET Motor Driver (Dipasang di PCB, STBY -> 3V3) ---
// Urutan pin disesuaikan 1-ke-1 dengan sisi kontrol TB6612FNG agar 0 trace crossing!
// Catatan G12: Strapping pin boot — sudah diamankan dengan resistor R1 10k pull-down ke GND
// Motor Kiri (Channel A: AO1 / AO2)
constexpr int PIN_L_PWMA = 25; // G25 -> PWMA
constexpr int PIN_L_AIN2 = 26; // G26 -> AIN2
constexpr int PIN_L_AIN1 = 27; // G27 -> AIN1

// Motor Kanan (Channel B: BO1 / BO2)
constexpr int PIN_R_BIN1 = 14; // G14 -> BIN1
constexpr int PIN_R_BIN2 = 12; // G12 -> BIN2 (+ R1 10k pull-down ke GND)
constexpr int PIN_R_PWMB = 13; // G13 -> PWMB

// LED indikator bawaan ESP32 DevKit (GPIO 2)
constexpr int PIN_LED_STATUS = 2;

// ============================================================================
// 2. KONFIGURASI MOTOR & PWM TB6612FNG (MOSFET High-Efficiency)
// ============================================================================
// TB6612FNG mendukung PWM hingga 100 kHz; 10 kHz halus & minim suara dengung
constexpr uint32_t PWM_FREQ_HZ  = 10000;
constexpr uint8_t  PWM_RES_BITS = 8; // 0..255
constexpr uint8_t  PWM_CH_LEFT  = 0;
constexpr uint8_t  PWM_CH_RIGHT = 1;

// Balik nilai true/false jika arah putar motor terbalik saat test_motor
constexpr bool INVERT_LEFT_MOTOR  = true;
constexpr bool INVERT_RIGHT_MOTOR = true;

// ============================================================================
// 3. ORIENTASI SENSOR IMU (GY-521 MPU-6050 di Deck 1 Chassis)
// ============================================================================
// Set true jika kemiringan depan-belakang robot berada pada sumbu PITCH MPU,
// set false jika berada pada sumbu ROLL MPU.
constexpr bool USE_PITCH_AXIS = true;
// Set -1.0f jika tanda sudut terbalik (harus POSITIF saat robot condong ke DEPAN)
constexpr float ANGLE_SIGN = 1.0f;

// ============================================================================
// 4. PARAMETER CONTROL LOOP & DEFAULT PID (Motor TT Kuning + TB6612FNG + 2S)
// ============================================================================
constexpr float    LOOP_HZ              = 500.0f;  // 500 Hz (adaptasi robbit-esp)
constexpr uint32_t LOOP_PERIOD_US       = 2000;    // 1.000.000 / 500 Hz
constexpr uint32_t STARTUP_SETTLE_LOOPS = 500;     // 1 detik diam saat awal nyala
constexpr float    STOP_ANGLE_DEG       = 38.0f;   // Matikan motor jika jatuh > 38 deg
constexpr float    RECOVER_ANGLE_DEG    = 6.0f;    // Setelah jatuh, baru aktif lagi jika ditegakkan < ±6 deg
constexpr uint16_t RECOVER_HOLD_LOOPS   = 200;     // Tahan tegak 0.4 detik (200 loop) sebelum motor aktif mulus

// Default parameter tuning (untuk pasangan motor kembar ~50/50, PWM Base=24 tanpa jitter!)
constexpr float DEFAULT_TARGET_ANGLE = 0.0f;   // Offset sudut tegak mekanik (derajat)
constexpr float DEFAULT_KP           = 24.0f;  // Proportional gain tegas agar langsung menyalip & menolak dorongan!
constexpr float DEFAULT_KI           = 65.0f;  // Integral gain seimbang (tidak memompa ayunan lambat)
constexpr float DEFAULT_KD           = 0.95f;  // Derivative gain (hardware gyro langsung -> zero lag, meredam ayunan!)
constexpr float DEFAULT_PWM_BASE     = 24.0f;  // Deadzone dinamis optimal tanpa jitter (hasil uji lantai: 24 halus)
constexpr float DEFAULT_VMAX         = 220.0f; // Tenaga penyelamatan PENUH agar sanggup menyalip jatuh/dorongan!
constexpr float DEFAULT_KT           = 0.0f;   // 0 agar tidak memompa ayunan 6-detik (bisa dinaikkan 1-2 dari HP jika perlu)
constexpr float DEFAULT_MOTOR_TRIM   = 0.0f;   // 0 karena motor kiri & kanan sudah kembar (~50/50)

// Redaman kecepatan virtual kuat (shock absorber): langsung mengerem luncuran sebelum sempat membesar!
constexpr float PWM_DAMP_ALPHA       = 0.985f; // LPF 133 ms (responsif mengerem luncuran)
constexpr float PWM_DAMP_GAIN        = 0.035f; // Pengereman kuat agar tidak kabur jauh saat idle/didorong
constexpr float PWM_DAMP_MAX_DEG     = 2.8f;   // Batas aman sudut pengereman (derajat)
constexpr float TARGET_ADD_MAX_DEG   = 1.5f;   // Batas maksimum auto-trim Kt (derajat)
constexpr float AUTO_OFFSET_MAX_DEG  = 3.0f;   // Batas GABUNGAN (targetAdd + velDamp) agar Target tidak pernah melonjak ke ±6°!

constexpr float INTEGRAL_MAX         = 90.0f;  // Anti-windup batas OUTPUT komponen I (dalam satuan PWM!)
constexpr float DEADBAND_OUT         = 3.0f;   // Zona tenang kecil agar tidak menyentak melewati backlash saat tegak
constexpr float D_FILTER_ALPHA       = 0.50f;  // Filter ringan pada hardware gyro (~3.8 ms lag, cepat meredam ayunan!)

// ============================================================================
// 5. KONFIGURASI REMOTE CONTROL WIFI SOFTAP (Core 0)
// ============================================================================
constexpr const char* WIFI_AP_SSID   = "Chungpa-10"; // Nama SSID WiFi robot (SoftAP mode)
constexpr const char* WIFI_AP_PASS   = "12345678"; // Min 8 karakter

// Kontrol Remote berbasis Cruise-Control (velDamp mengikuti pwmTarget, TIDAK saling melawan!):
// Saat diam (pwmTarget=0) -> rem penuh di 1 titik; saat maju -> langsung mulus menembus deadzone & top speed terkontrol!
constexpr float DEFAULT_DRIVE_SPEED  = 60.0f;  // Target PWM jalan default (~0.31 m/s), bisa diubah live 20..95 dari Web HP!
constexpr float DRIVE_PWM_RAMP       = 0.25f;  // Ramping halus PWM target per loop 2ms (~0.5 s dari 0 ke penuh)
constexpr float MAX_STEER_PWM        = 24.0f;  // Belok halus & stabil untuk slalom S (tidak mengganggu keseimbangan)
constexpr float STEER_PWM_RAMP       = 0.15f;  // Ramping halus belok per loop 2ms
constexpr uint32_t REMOTE_TIMEOUT_MS = 450;    // Failsafe: jika HP putus > 450ms -> stop gerak, tetap berdiri
