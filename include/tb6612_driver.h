#pragma once
#include <Arduino.h>
#include "config.h"

// ============================================================================
// Driver Motor Dual-Channel TB6612FNG (MOSFET) untuk ESP32 (Core 2.x & 3.x)
// Catatan: Pin STBY pada modul TB6612FNG disambung langsung ke 3V3 di PCB.
// ============================================================================
class Tb6612Driver {
private:
    static void writePwm(int pin, uint8_t ch, uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        (void)ch;
        ledcWrite(pin, duty);
#else
        (void)pin;
        ledcWrite(ch, duty);
#endif
    }

    static void driveOne(int pinIn1, int pinIn2, int pinPwm, uint8_t ch,
                         int16_t pwmSigned, bool invert) {
        if (invert) pwmSigned = -pwmSigned;

        if (pwmSigned > 0) {
            uint8_t duty = (pwmSigned > 255) ? 255 : (uint8_t)pwmSigned;
            digitalWrite(pinIn1, HIGH);
            digitalWrite(pinIn2, LOW);
            writePwm(pinPwm, ch, duty);
        } else if (pwmSigned < 0) {
            int16_t mag = -pwmSigned;
            uint8_t duty = (mag > 255) ? 255 : (uint8_t)mag;
            digitalWrite(pinIn1, LOW);
            digitalWrite(pinIn2, HIGH);
            writePwm(pinPwm, ch, duty);
        } else {
            // Stop / Coast (IN1=LOW, IN2=LOW, PWM=0)
            digitalWrite(pinIn1, LOW);
            digitalWrite(pinIn2, LOW);
            writePwm(pinPwm, ch, 0);
        }
    }

public:
    void begin() {
        pinMode(PIN_L_AIN1, OUTPUT);
        pinMode(PIN_L_AIN2, OUTPUT);
        pinMode(PIN_R_BIN1, OUTPUT);
        pinMode(PIN_R_BIN2, OUTPUT);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcAttach(PIN_L_PWMA, PWM_FREQ_HZ, PWM_RES_BITS);
        ledcAttach(PIN_R_PWMB, PWM_FREQ_HZ, PWM_RES_BITS);
#else
        ledcSetup(PWM_CH_LEFT, PWM_FREQ_HZ, PWM_RES_BITS);
        ledcAttachPin(PIN_L_PWMA, PWM_CH_LEFT);
        ledcSetup(PWM_CH_RIGHT, PWM_FREQ_HZ, PWM_RES_BITS);
        ledcAttachPin(PIN_R_PWMB, PWM_CH_RIGHT);
#endif
        stop();
    }

    // Set kecepatan langsung -255..+255 (tanpa penambahan pwm_base)
    void setRaw(int16_t leftPwm, int16_t rightPwm) {
        driveOne(PIN_L_AIN1, PIN_L_AIN2, PIN_L_PWMA, PWM_CH_LEFT,  leftPwm,  INVERT_LEFT_MOTOR);
        driveOne(PIN_R_BIN1, PIN_R_BIN2, PIN_R_PWMB, PWM_CH_RIGHT, rightPwm, INVERT_RIGHT_MOTOR);
    }

    // Set kecepatan dengan kompensasi deadzone (pwm_base) + L/R motorTrim (live dari HP!)
    // motorTrim > 0 -> tambah kompensasi deadzone motor KIRI; < 0 -> tambah motor KANAN
    void setBalanced(float leftCmd, float rightCmd, float pwmBase,
                     float motorTrim = DEFAULT_MOTOR_TRIM, float deadband = DEADBAND_OUT) {
        float leftOff  = (motorTrim > 0.0f) ?  motorTrim : 0.0f;
        float rightOff = (motorTrim < 0.0f) ? -motorTrim : 0.0f;

        auto applyComp = [pwmBase, deadband](float cmd, float chOff) -> int16_t {
            if (fabsf(cmd) < deadband) return 0;
            float mag = pwmBase + chOff + fabsf(cmd);
            if (mag > 255.0f) mag = 255.0f;
            return (cmd > 0.0f) ? (int16_t)mag : -(int16_t)mag;
        };

        setRaw(applyComp(leftCmd, leftOff), applyComp(rightCmd, rightOff));
    }

    void stop() {
        setRaw(0, 0);
    }
};
