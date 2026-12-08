#pragma once
#include <Arduino.h>

// ============================================================================
// 1. PINOUT ESP32 DEVKITC 38-PIN (Semua di sisi 3V3 / breadboard)
// ============================================================================

// --- GY-521 MPU-6050 (Dipasang di Deck 1 Chassis, terhubung ke PCB via JST 4-Pin) ---
constexpr int PIN_I2C_SCL = 32; // G32 -> SCL
constexpr int PIN_I2C_SDA = 33; // G33 -> SDA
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
constexpr bool INVERT_LEFT_MOTOR  = false;
constexpr bool INVERT_RIGHT_MOTOR = false;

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

// Default parameter tuning (bisa diubah live via Web HP & disimpan ke Flash)
constexpr float DEFAULT_TARGET_ANGLE = 0.0f;   // Offset sudut tegak mekanik (derajat)
constexpr float DEFAULT_KP           = 16.0f;  // Proportional gain
constexpr float DEFAULT_KI           = 85.0f;  // Integral gain
constexpr float DEFAULT_KD           = 0.80f;  // Derivative gain
constexpr float DEFAULT_PWM_BASE     = 30.0f;  // Deadzone TB6612FNG jauh lebih kecil dr L298N (cek via test_motor!)
constexpr float DEFAULT_VMAX         = 185.0f; // Batas tambahan PWM agar motor 6V aman di baterai 2S (~8V)
constexpr float DEFAULT_KT           = 12.0f;  // Auto-trim torque feedback (halus agar tidak mengayun lambat)
constexpr float PWM_DAMP_ALPHA       = 0.995f; // Low-pass filter rata-rata PWM (tau ~0.4s @ 500 Hz)
constexpr float PWM_DAMP_GAIN        = 0.020f; // Peredam kecepatan proporsional (deg/PWM) agar diam di tempat
constexpr float PWM_DAMP_MAX_DEG     = 2.5f;   // Batas aman koreksi peredam kecepatan (derajat)

constexpr float INTEGRAL_MAX         = 120.0f; // Anti-windup batas komponen I
constexpr float DEADBAND_OUT         = 2.5f;   // Deadband output PID kecil
constexpr float D_FILTER_ALPHA       = 0.70f;  // Low-pass filter derivative (0..1)

// ============================================================================
// 5. KONFIGURASI REMOTE CONTROL WIFI SOFTAP (Core 0)
// ============================================================================
constexpr const char* WIFI_AP_SSID   = "SBR-Kelompok";
constexpr const char* WIFI_AP_PASS   = "12345678"; // Min 8 karakter

constexpr float MAX_DRIVE_ANGLE_DEG  = 3.2f;   // Maks sudut condong saat joystick penuh (maju/mundur)
constexpr float DRIVE_RAMP_PER_LOOP  = 0.015f; // Perubahan sudut halus per 2ms (anti-jungkir)
constexpr float MAX_STEER_PWM        = 50.0f;  // Maks perbedaan PWM kiri-kanan untuk belok halus slalom S
constexpr uint32_t REMOTE_TIMEOUT_MS = 450;    // Failsafe: jika HP putus > 450ms -> stop gerak, tetap berdiri
