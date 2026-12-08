#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "config.h"

// ============================================================================
// Driver MPU6050 Ringan Berbasis Register I2C (Zero External Library Conflict)
// - DLPF ~42 Hz untuk meredam getaran gearbox motor TT kuning
// - Gyro ±1000 deg/s (32.8 LSB/deg/s, anti-jenuh saat jatuh!), Accel ±4g (8192 LSB/g)
// - Dilengkapi I2C timeout & auto-reconfigure jika MPU sempat ter-reset saat benturan
// ============================================================================

struct ImuData {
    float ax, ay, az; // dalam satuan g
    float gx, gy, gz; // dalam satuan deg/s (sudah dikurangi bias gyro)
};

class Mpu6050Driver {
private:
    uint8_t _addr;
    float _gxOff = 0.0f, _gyOff = 0.0f, _gzOff = 0.0f;

    bool writeReg(uint8_t reg, uint8_t val) {
        Wire.beginTransmission(_addr);
        Wire.write(reg);
        Wire.write(val);
        return Wire.endTransmission() == 0;
    }

public:
    explicit Mpu6050Driver(uint8_t addr = MPU6050_ADDR) : _addr(addr) {}

    bool begin() {
        Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
        Wire.setClock(400000); // Fast-mode I2C 400 kHz
        Wire.setTimeOut(10);   // Timeout 10 ms anti-hang
        return reconfigure();
    }

    // Bangunkan MPU6050 & atur ulang register (mempertahankan offset kalibrasi gyro!)
    bool reconfigure() {
        // Wake up MPU6050 & pilih clock PLL Gyro X (lebih stabil daripada internal RC)
        if (!writeReg(0x6B, 0x01)) return false;
        delay(20);

        // CONFIG (0x1A): DLPF_CFG = 3 -> Accel BW 44 Hz, Gyro BW 42 Hz
        if (!writeReg(0x1A, 0x03)) return false;

        // GYRO_CONFIG (0x1B): FS_SEL = 2 -> ±1000 deg/s (32.8 LSB/deg/s)
        // Rentang luas mencegah gyro jenuh saat robot jatuh ke lantai (~600 deg/s)!
        if (!writeReg(0x1B, 0x10)) return false;

        // ACCEL_CONFIG (0x1C): AFS_SEL = 1 -> ±4g (8192.0 LSB/g)
        if (!writeReg(0x1C, 0x08)) return false;

        return true;
    }

    // Membaca 14 byte sekaligus (Accel XYZ, Temp, Gyro XYZ) dalam 1 transaksi I2C
    bool readRaw(int16_t &ax, int16_t &ay, int16_t &az,
                 int16_t &gx, int16_t &gy, int16_t &gz) {
        Wire.beginTransmission(_addr);
        Wire.write(0x3B);
        if (Wire.endTransmission(false) != 0) return false;

        size_t count = Wire.requestFrom(_addr, (size_t)14, true);
        if (count < 14) return false;

        ax = (int16_t)((Wire.read() << 8) | Wire.read());
        ay = (int16_t)((Wire.read() << 8) | Wire.read());
        az = (int16_t)((Wire.read() << 8) | Wire.read());
        Wire.read(); Wire.read(); // Skip temperature
        gx = (int16_t)((Wire.read() << 8) | Wire.read());
        gy = (int16_t)((Wire.read() << 8) | Wire.read());
        gz = (int16_t)((Wire.read() << 8) | Wire.read());
        return true;
    }

    // Kalibrasi offset gyro saat robot diam (perbaikan dari bug uninitialized repo lama)
    void calibrateGyro(int samples = 500) {
        int32_t sumX = 0, sumY = 0, sumZ = 0;
        int valid = 0;
        int16_t ax, ay, az, gx, gy, gz;

        for (int i = 0; i < samples; i++) {
            if (readRaw(ax, ay, az, gx, gy, gz)) {
                sumX += gx;
                sumY += gy;
                sumZ += gz;
                valid++;
            }
            delay(2);
        }

        if (valid > 0) {
            _gxOff = (float)sumX / (float)valid;
            _gyOff = (float)sumY / (float)valid;
            _gzOff = (float)sumZ / (float)valid;
        }
    }

    bool readScaled(ImuData &out) {
        int16_t ax, ay, az, gx, gy, gz;
        if (!readRaw(ax, ay, az, gx, gy, gz)) return false;

        out.ax = (float)ax / 8192.0f;
        out.ay = (float)ay / 8192.0f;
        out.az = (float)az / 8192.0f;

        out.gx = ((float)gx - _gxOff) / 32.8f;
        out.gy = ((float)gy - _gyOff) / 32.8f;
        out.gz = ((float)gz - _gzOff) / 32.8f;
        return true;
    }

    float getGyroOffsetX() const { return _gxOff; }
    float getGyroOffsetY() const { return _gyOff; }
    float getGyroOffsetZ() const { return _gzOff; }
};
