#pragma once
#include <Arduino.h>

// ============================================================================
// 1. PINOUT ESP32 DEVKIT V1 (Aman untuk 30-pin maupun 38-pin)
// ============================================================================

// --- MPU6050 (I2C Default ESP32) ---
constexpr int PIN_I2C_SDA = 21;
constexpr int PIN_I2C_SCL = 22;
constexpr uint8_t MPU6050_ADDR = 0x68; // Default GY-521 (AD0 = GND)

// --- L298N Motor Driver (6 pin berurutan di sisi kiri ESP32 DevKit!) ---
// PENTING: Cabut jumper hitam ENA dan ENB pada modul L298N!
// Motor Kiri (Channel A)
constexpr int PIN_L_ENA = 25; // PWM kecepatan motor kiri
constexpr int PIN_L_IN1 = 26; // Arah 1 motor kiri
constexpr int PIN_L_IN2 = 27; // Arah 2 motor kiri

// Motor Kanan (Channel B)
constexpr int PIN_R_ENB = 32; // PWM kecepatan motor kanan
constexpr int PIN_R_IN3 = 33; // Arah 1 motor kanan
constexpr int PIN_R_IN4 = 14; // Arah 2 motor kanan

// LED indikator bawaan ESP32 DevKit (GPIO 2)
constexpr int PIN_LED_STATUS = 2;

// ============================================================================
// 2. KONFIGURASI MOTOR & PWM L298N
// ============================================================================
// L298N adalah H-Bridge BJT; frekuensi 1 kHz ideal untuk torsi rendah motor TT kuning
constexpr uint32_t PWM_FREQ_HZ = 1000;
constexpr uint8_t  PWM_RES_BITS = 8; // 0..255
constexpr uint8_t  PWM_CH_LEFT  = 0;
constexpr uint8_t  PWM_CH_RIGHT = 1;

// Balik nilai true/false jika arah putar motor terbalik saat test_motor
constexpr bool INVERT_LEFT_MOTOR  = false;
constexpr bool INVERT_RIGHT_MOTOR = false;

// ============================================================================
// 3. ORIENTASI SENSOR IMU (MPU6050)
// ============================================================================
// Set true jika kemiringan depan-belakang robot berada pada sumbu PITCH MPU6050,
// set false jika berada pada sumbu ROLL MPU6050.
constexpr bool USE_PITCH_AXIS = true;
// Set -1.0f jika tanda sudut terbalik (harus POSITIF saat robot condong ke DEPAN)
constexpr float ANGLE_SIGN = 1.0f;

// ============================================================================
// 4. PARAMETER CONTROL LOOP & DEFAULT PID (Awal untuk Motor TT Kuning + L298N)
// ============================================================================
constexpr float    LOOP_HZ          = 500.0f;           // 500 Hz (adaptasi robbit-esp)
constexpr uint32_t LOOP_PERIOD_US   = 2000;             // 1.000.000 / 500 Hz
constexpr uint32_t STARTUP_SETTLE_LOOPS = 500;          // 1 detik diam saat awal nyala
constexpr float    STOP_ANGLE_DEG   = 38.0f;            // Matikan motor jika jatuh > 38 deg

// Default parameter tuning (bisa diubah live via Web HP & disimpan ke Flash)
constexpr float DEFAULT_TARGET_ANGLE = 0.0f;   // Offset sudut tegak mekanik (derajat)
constexpr float DEFAULT_KP           = 18.0f;  // Proportional gain
constexpr float DEFAULT_KI           = 90.0f;  // Integral gain
constexpr float DEFAULT_KD           = 0.85f;  // Derivative gain
constexpr float DEFAULT_PWM_BASE     = 55.0f;  // Kompensasi deadzone L298N + motor TT (cari via test_motor!)
constexpr float DEFAULT_VMAX         = 190.0f; // Batas tambahan PWM di atas pwm_base (total <= 255)
constexpr float DEFAULT_KT           = 25.0f;  // Auto-trim torque feedback (adaptasi robbit-esp)

constexpr float INTEGRAL_MAX         = 120.0f; // Anti-windup batas komponen I
constexpr float DEADBAND_OUT         = 3.0f;   // Deadband output PID kecil agar motor tidak mendengung
constexpr float D_FILTER_ALPHA       = 0.70f;  // Low-pass filter derivative (0..1, makin besar makin halus)

// ============================================================================
// 5. KONFIGURASI REMOTE CONTROL WIFI SOFTAP (Core 0)
// ============================================================================
constexpr const char* WIFI_AP_SSID   = "SBR-Kelompok";
constexpr const char* WIFI_AP_PASS   = "12345678"; // Min 8 karakter

constexpr float MAX_DRIVE_ANGLE_DEG  = 3.2f;   // Maks sudut condong saat joystick penuh (maju/mundur)
constexpr float DRIVE_RAMP_PER_LOOP  = 0.015f; // Perubahan sudut halus per 2ms (anti-jungkir)
constexpr float MAX_STEER_PWM        = 55.0f;  // Maks perbedaan PWM kiri-kanan untuk belok halus slalom S
constexpr uint32_t REMOTE_TIMEOUT_MS = 450;    // Failsafe: jika HP putus > 450ms -> stop gerak, tetap berdiri
