/*
 * TEST 1: Kalibrasi Offset MPU6050 & Grafik Serial Plotter (Raw vs Filtered)
 * =========================================================================
 * Cara pakai di PlatformIO:
 * 1. Buka platformio.ini -> aktifkan `src_dir = test/test_imu`
 * 2. Upload ke ESP32 & buka Serial Monitor (115200 baud)
 * 3. Letakkan robot DIAM saat 2 detik pertama untuk kalibrasi gyro
 * 4. Miringkan robot ke depan & belakang:
 *    - Pastikan sudut POSITIF saat condong ke DEPAN (sesuaikan USE_PITCH_AXIS & ANGLE_SIGN di config.h)
 *    - Format output kompatibel dengan Serial Plotter / Teleplot untuk screenshot laporan `assets/`!
 */

#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "mpu6050_driver.h"
#include "madgwick.h"

Mpu6050Driver imu(MPU6050_ADDR);
MadgwickAHRS filter;
uint32_t lastLoopUs = 0;
uint32_t loopCount = 0;

void scanI2C() {
    Serial.println("\n[I2C] Scanning bus...");
    int found = 0;
    for (uint8_t addr = 1; addr < 127; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            Serial.printf("[I2C] Perangkat ditemukan di alamat: 0x%02X\n", addr);
            found++;
        }
    }
    if (found == 0) {
        Serial.printf("[I2C] ERROR: Tidak ada perangkat! Cek kabel SDA(%d), SCL(%d), VCC(3V3), GND.\n",
                      PIN_I2C_SDA, PIN_I2C_SCL);
    }
}

void setup() {
    Serial.begin(115200);
    delay(800);
    Serial.println("\n=== TEST IMU MPU6050 & MADGWICK FILTER ===");

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    scanI2C();

    if (!imu.begin()) {
        Serial.println("[IMU] GAGAL inisialisasi MPU6050! Program berhenti.");
        while (true) delay(1000);
    }

    Serial.println("[IMU] Kalibrasi Gyro (jangan gerakkan robot selama 2 detik)...");
    imu.calibrateGyro(600);
    Serial.printf("[IMU] Gyro Offset -> X: %.2f, Y: %.2f, Z: %.2f (LSB)\n",
                  imu.getGyroOffsetX(), imu.getGyroOffsetY(), imu.getGyroOffsetZ());

    filter.begin(LOOP_HZ);
    filter.setGain(0.9f);
    ImuData d;
    for (int i = 0; i < 400; i++) {
        if (imu.readScaled(d)) {
            filter.updateIMU(d.gx, d.gy, d.gz, d.ax, d.ay, d.az);
        }
        delayMicroseconds(LOOP_PERIOD_US);
    }
    filter.setGain(0.1f);

    Serial.println("[IMU] Siap! Format Plotter: RawAngle,FilteredAngle");
    lastLoopUs = micros();
}

void loop() {
    uint32_t now = micros();
    if ((now - lastLoopUs) < LOOP_PERIOD_US) return;
    lastLoopUs += LOOP_PERIOD_US;
    loopCount++;

    ImuData d;
    if (!imu.readScaled(d)) return;

    filter.updateIMU(d.gx, d.gy, d.gz, d.ax, d.ay, d.az);

    // Hitung sudut RAW hanya dari Accelerometer (rentan noise getaran)
    float rawAngle = USE_PITCH_AXIS
        ? atan2f(-d.ax, sqrtf(d.ay * d.ay + d.az * d.az)) * MadgwickAHRS::RAD2DEG
        : atan2f(d.ay, d.az) * MadgwickAHRS::RAD2DEG;

    // Sudut hasil sensor fusion Madgwick AHRS (halus & minim drift)
    float filteredAngle = USE_PITCH_AXIS ? filter.getPitch() : filter.getRoll();

    rawAngle      *= ANGLE_SIGN;
    filteredAngle *= ANGLE_SIGN;

    // Cetak pada 50 Hz (setiap 10 iterasi) agar Serial Plotter lancar
    if (loopCount % 10 == 0) {
        Serial.print("Raw:");
        Serial.print(rawAngle, 2);
        Serial.print(",Filtered:");
        Serial.println(filteredAngle, 2);
    }
}
