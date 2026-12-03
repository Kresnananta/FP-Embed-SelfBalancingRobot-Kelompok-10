#pragma once
#include <math.h>

/*
 * Madgwick AHRS minimal (Gyro + Accel, NWU convention)
 * Diadaptasi dari archlab-sciencetokyo/robbit_project (robbit-esp.ino)
 * yang berasal dari xioTechnologies/Fusion (FusionAhrs.c) oleh Seb Madgwick.
 *
 * MIT License — Copyright (c) 2021 x-io Technologies / 2025 Archlab Science Tokyo
 */
class MadgwickAHRS {
private:
    float q0, q1, q2, q3;
    float invSampleFreq;
    float gain;
    float rampedGain;
    float rampedGainStep;
    bool  startup;

    static void normalizeVec3(float &a, float &b, float &c) {
        float norm = sqrtf(a * a + b * b + c * c);
        if (norm == 0.0f) return;
        float inv = 1.0f / norm;
        a *= inv; b *= inv; c *= inv;
    }

    static void normalizeQuat(float &a, float &b, float &c, float &d) {
        float norm = sqrtf(a * a + b * b + c * c + d * d);
        if (norm == 0.0f) return;
        float inv = 1.0f / norm;
        a *= inv; b *= inv; c *= inv; d *= inv;
    }

public:
    static constexpr float PI_F = 3.14159265358979f;
    static constexpr float RAD2DEG = 180.0f / PI_F;

    MadgwickAHRS()
        : q0(1.0f), q1(0.0f), q2(0.0f), q3(0.0f),
          invSampleFreq(1.0f / 500.0f),
          gain(0.5f), rampedGain(10.0f),
          rampedGainStep((10.0f - 0.5f) / 3.0f),
          startup(true) {}

    void begin(float sampleFrequency) {
        if (sampleFrequency > 0.0f) {
            invSampleFreq = 1.0f / sampleFrequency;
        }
    }

    void setGain(float g) {
        gain = g;
        rampedGain = g;
        startup = false;
    }

    // gx, gy, gz dalam deg/s; ax, ay, az dalam g
    void updateIMU(float gx, float gy, float gz, float ax, float ay, float az) {
        if (startup) {
            rampedGain -= rampedGainStep * invSampleFreq;
            if (rampedGain < gain) {
                rampedGain = gain;
                startup = false;
            }
        }

        // Perkiraan arah gravitasi dari quaternion saat ini (skala 0.5)
        float halfGravX = q1 * q3 - q0 * q2;
        float halfGravY = q2 * q3 + q0 * q1;
        float halfGravZ = q0 * q0 - 0.5f + q3 * q3;

        float halfFbX = 0.0f, halfFbY = 0.0f, halfFbZ = 0.0f;
        if (!(ax == 0.0f && ay == 0.0f && az == 0.0f)) {
            normalizeVec3(ax, ay, az);
            // Cross product arah gravitasi terukur vs referensi
            halfFbX = ay * halfGravZ - az * halfGravY;
            halfFbY = az * halfGravX - ax * halfGravZ;
            halfFbZ = ax * halfGravY - ay * halfGravX;

            if ((ax * halfGravX + ay * halfGravY + az * halfGravZ) < 0.0f) {
                normalizeVec3(halfFbX, halfFbY, halfFbZ);
            }
        }

        // Konversi gyro deg/s -> rad/s * 0.5 lalu tambahkan koreksi feedback accel
        float halfGyroX = gx * (PI_F / 360.0f) + rampedGain * halfFbX;
        float halfGyroY = gy * (PI_F / 360.0f) + rampedGain * halfFbY;
        float halfGyroZ = gz * (PI_F / 360.0f) + rampedGain * halfFbZ;

        // Integrasi laju perubahan quaternion
        float qDot0 = (-q1 * halfGyroX - q2 * halfGyroY - q3 * halfGyroZ) * invSampleFreq;
        float qDot1 = ( q0 * halfGyroX + q2 * halfGyroZ - q3 * halfGyroY) * invSampleFreq;
        float qDot2 = ( q0 * halfGyroY - q1 * halfGyroZ + q3 * halfGyroX) * invSampleFreq;
        float qDot3 = ( q0 * halfGyroZ + q1 * halfGyroY - q2 * halfGyroX) * invSampleFreq;

        q0 += qDot0;
        q1 += qDot1;
        q2 += qDot2;
        q3 += qDot3;

        normalizeQuat(q0, q1, q2, q3);
    }

    float getRoll() const {
        return atan2f(q2 * q3 + q0 * q1, q0 * q0 + q3 * q3 - 0.5f) * RAD2DEG;
    }

    float getPitch() const {
        float sinp = 2.0f * (q0 * q2 - q3 * q1);
        if (sinp >= 1.0f)  return  90.0f;
        if (sinp <= -1.0f) return -90.0f;
        return asinf(sinp) * RAD2DEG;
    }
};
