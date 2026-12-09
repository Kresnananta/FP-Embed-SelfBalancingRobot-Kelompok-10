/*
 * Self-Balancing Robot — Firmware Utama (Dual-Core ESP32)
 * ============================================================================
 * Arsitektur:
 * - Diadaptasi dari archlab-sciencetokyo/robbit_project (Madgwick AHRS + 500 Hz
 *   PID + kompensasi deadzone `pwm_base` + auto-trim torque feedback `Kt`)
 * - Diupgrade untuk 2 Motor DC Differential (TB6612FNG) & Remote Joystick HP via
 *   WiFi SoftAP + WebSocket + penyimpanan NVS Flash.
 *
 * Pembagian Dual-Core FreeRTOS (Modul 4):
 * - Core 1 (loop): Real-time balancing control 500 Hz (2 ms deterministik)
 * - Core 0 (commTask): WiFi SoftAP, HTTP Web UI, WebSocket Joystick & Live Tuning
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <Preferences.h>

#include "config.h"
#include "mpu6050_driver.h"
#include "madgwick.h"
#include "tb6612_driver.h"
#include "web_ui.h"

// ============================================================================
// Objek Global & Struktur Data Bersama (Dilindungi Spinlock Antar-Core)
// ============================================================================
Mpu6050Driver imu(MPU6050_ADDR);
MadgwickAHRS  ahrs;
Tb6612Driver  motors;
WebServer     httpServer(80);
WebSocketsServer wsServer(81);
Preferences   prefs;

portMUX_TYPE sharedMux = portMUX_INITIALIZER_UNLOCKED;

struct TuningParams {
    float targetAngle = DEFAULT_TARGET_ANGLE;
    float kp          = DEFAULT_KP;
    float ki          = DEFAULT_KI;
    float kd          = DEFAULT_KD;
    float pwmBase     = DEFAULT_PWM_BASE;
    float kt          = DEFAULT_KT;
    float motorTrim   = DEFAULT_MOTOR_TRIM;
    float driveSpeed  = DEFAULT_DRIVE_SPEED;
};

struct RemoteState {
    float    throttle      = 0.0f; // -1.0 (mundur) .. +1.0 (maju)
    float    steer         = 0.0f; // -1.0 (kiri)   .. +1.0 (kanan)
    uint32_t lastCommandMs = 0;
};

struct TelemetrySnapshot {
    float angle     = 0.0f;
    float targetRef = 0.0f;
    float leftCmd   = 0.0f;
    float rightCmd  = 0.0f;
    bool  standing  = false;
};

TuningParams      gParams;
RemoteState       gRemote;
TelemetrySnapshot gTelemetry;

// Flag permintaan simpan/reset Flash dari Core 0 -> diproses aman
volatile bool gReqSaveFlash  = false;
volatile bool gReqResetFlash = false;

// ============================================================================
// Variabel Internal Control Loop (Eksklusif Core 1)
// ============================================================================
uint32_t lastLoopUs  = 0;
uint32_t loopCounter = 0;

float integralTerm   = 0.0f;
float filteredDeriv  = 0.0f;
float targetAdd      = 0.0f;  // Auto-trim offset dari torque feedback Kt
float pwmLp          = 0.0f;  // Estimasi kecepatan roda (LPF cepat 133 ms pada pidOut)
float drivePwmTarget = 0.0f;  // Target kecepatan cruise-control joystick (hasil ramping)
float steerRamp      = 0.0f;  // Target belok diferensial (hasil ramping halus)
int32_t pwmSum       = 0;
int     torqCounter  = 0;
bool    fallenLatch  = false; // Terkunci saat jatuh > 38° hingga ditegakkan < ±6° selama 0.4 s
uint16_t recoverHold = 0;
bool    wasStanding  = false;
uint8_t imuFailCount = 0;
uint8_t imuZeroCount = 0;
constexpr int LOOP_TORQ_INTERVAL = 20; // Update auto-trim setiap 20 loop (40 ms)

// ============================================================================
// Penyimpanan Parameter ke NVS Flash ESP32
// ============================================================================
void loadParamsFromFlash() {
    prefs.begin("sbr_cfg", true);
    portENTER_CRITICAL(&sharedMux);
    gParams.targetAngle = prefs.getFloat("target", DEFAULT_TARGET_ANGLE);
    gParams.kp          = prefs.getFloat("kp",     DEFAULT_KP);
    gParams.ki          = prefs.getFloat("ki",     DEFAULT_KI);
    gParams.kd          = prefs.getFloat("kd",     DEFAULT_KD);
    gParams.pwmBase     = prefs.getFloat("pbase",  DEFAULT_PWM_BASE);
    gParams.kt          = prefs.getFloat("kt",     DEFAULT_KT);
    gParams.motorTrim   = prefs.getFloat("mtrim",  DEFAULT_MOTOR_TRIM);
    gParams.driveSpeed  = prefs.getFloat("dspd",   DEFAULT_DRIVE_SPEED);
    portEXIT_CRITICAL(&sharedMux);
    prefs.end();
}

void saveParamsToFlash() {
    TuningParams p;
    portENTER_CRITICAL(&sharedMux);
    p = gParams;
    portEXIT_CRITICAL(&sharedMux);

    prefs.begin("sbr_cfg", false);
    prefs.putFloat("target", p.targetAngle);
    prefs.putFloat("kp",     p.kp);
    prefs.putFloat("ki",     p.ki);
    prefs.putFloat("kd",     p.kd);
    prefs.putFloat("pbase",  p.pwmBase);
    prefs.putFloat("kt",     p.kt);
    prefs.putFloat("mtrim",  p.motorTrim);
    prefs.putFloat("dspd",   p.driveSpeed);
    prefs.end();
    Serial.println("[FLASH] Parameter PID tersimpan ke NVS!");
}

void resetParamsToDefault() {
    portENTER_CRITICAL(&sharedMux);
    gParams = TuningParams{};
    portEXIT_CRITICAL(&sharedMux);
    saveParamsToFlash();
}

// ============================================================================
// Komunikasi WebSocket & HTTP Server (Berjalan di Core 0)
// ============================================================================
void sendParamsToClient(uint8_t clientNum) {
    TuningParams p;
    portENTER_CRITICAL(&sharedMux);
    p = gParams;
    portEXIT_CRITICAL(&sharedMux);

    char msg[128];
    snprintf(msg, sizeof(msg), "C,%.2f,%.2f,%.1f,%.3f,%.0f,%.1f,%.1f,%.0f",
             p.targetAngle, p.kp, p.ki, p.kd, p.pwmBase, p.kt, p.motorTrim, p.driveSpeed);
    wsServer.sendTXT(clientNum, msg);
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
    if (type == WStype_CONNECTED) {
        sendParamsToClient(num);
        return;
    }
    if (type == WStype_DISCONNECTED) {
        portENTER_CRITICAL(&sharedMux);
        gRemote.throttle = 0.0f;
        gRemote.steer    = 0.0f;
        portEXIT_CRITICAL(&sharedMux);
        return;
    }
    if (type != WStype_TEXT || length == 0) return;

    char cmd = (char)payload[0];
    if (cmd == 'J') {
        // Format: J,<throttle>,<steer>
        float th = 0.0f, st = 0.0f;
        if (sscanf((const char*)payload, "J,%f,%f", &th, &st) == 2) {
            th = constrain(th, -1.0f, 1.0f);
            st = constrain(st, -1.0f, 1.0f);
            portENTER_CRITICAL(&sharedMux);
            gRemote.throttle      = th;
            gRemote.steer         = st;
            gRemote.lastCommandMs = millis();
            portEXIT_CRITICAL(&sharedMux);
        }
    } else if (cmd == 'P') {
        // Format: P,<target>,<kp>,<ki>,<kd>,<pwmBase>,<kt>[,<motorTrim>[,<driveSpeed>]]
        TuningParams p;
        portENTER_CRITICAL(&sharedMux);
        p = gParams;
        portEXIT_CRITICAL(&sharedMux);
        int n = sscanf((const char*)payload, "P,%f,%f,%f,%f,%f,%f,%f,%f",
                       &p.targetAngle, &p.kp, &p.ki, &p.kd, &p.pwmBase, &p.kt, &p.motorTrim, &p.driveSpeed);
        if (n >= 6) {
            p.pwmBase    = constrain(p.pwmBase, 0.0f, 150.0f);
            p.motorTrim  = constrain(p.motorTrim, -40.0f, 40.0f);
            p.driveSpeed = constrain(p.driveSpeed, 20.0f, 95.0f);
            portENTER_CRITICAL(&sharedMux);
            gParams = p;
            portEXIT_CRITICAL(&sharedMux);
        }
    } else if (cmd == 'V') {
        // Format cepat ubah kecepatan jalan dari panel kontrol: V,<driveSpeed>
        float spd = DEFAULT_DRIVE_SPEED;
        if (sscanf((const char*)payload, "V,%f", &spd) == 1) {
            spd = constrain(spd, 20.0f, 95.0f);
            portENTER_CRITICAL(&sharedMux);
            gParams.driveSpeed = spd;
            portEXIT_CRITICAL(&sharedMux);
        }
    } else if (cmd == 'S') {
        gReqSaveFlash = true;
    } else if (cmd == 'R') {
        gReqResetFlash = true;
    } else if (cmd == 'G') {
        sendParamsToClient(num);
    }
}

void commTask(void *pvParameters) {
    (void)pvParameters;

    // Mode Access Point Mandiri: zero dependency router/hotspot di ruang Bunker
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
    Serial.printf("[WIFI] SoftAP aktif! SSID: %s | Pass: %s | IP: %s\n",
                  WIFI_AP_SSID, WIFI_AP_PASS, WiFi.softAPIP().toString().c_str());

    httpServer.on("/", []() {
        httpServer.send_P(200, "text/html", WEB_UI_HTML);
    });
    httpServer.begin();

    wsServer.begin();
    wsServer.onEvent(onWebSocketEvent);

    uint32_t lastTelemMs = 0;

    while (true) {
        httpServer.handleClient();
        wsServer.loop();

        if (gReqSaveFlash) {
            gReqSaveFlash = false;
            saveParamsToFlash();
        }
        if (gReqResetFlash) {
            gReqResetFlash = false;
            resetParamsToDefault();
            for (uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; i++) {
                if (wsServer.clientIsConnected(i)) sendParamsToClient(i);
            }
        }

        // Kirim telemetri ke HP setiap 100 ms (10 Hz)
        uint32_t nowMs = millis();
        if (nowMs - lastTelemMs >= 100) {
            lastTelemMs = nowMs;
            if (wsServer.connectedClients() > 0) {
                TelemetrySnapshot snap;
                portENTER_CRITICAL(&sharedMux);
                snap = gTelemetry;
                portEXIT_CRITICAL(&sharedMux);

                char msg[80];
                snprintf(msg, sizeof(msg), "T,%.2f,%.2f,%.0f,%.0f,%d",
                         snap.angle, snap.targetRef, snap.leftCmd, snap.rightCmd,
                         snap.standing ? 1 : 0);
                wsServer.broadcastTXT(msg);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

// ============================================================================
// Setup Awal (Berjalan di Core 1)
// ============================================================================
bool gImuReady = false;

void setup() {
    Serial.begin(115200);
    pinMode(PIN_LED_STATUS, OUTPUT);
    digitalWrite(PIN_LED_STATUS, LOW);

    motors.begin();
    loadParamsFromFlash();

    // Jalankan task WiFi + WebSocket di Core 0 terlebih dahulu agar Web Remote
    // tetap bisa diuji meskipun MPU6050 belum tersambung
    xTaskCreatePinnedToCore(
        commTask,
        "CommTask",
        6144,
        nullptr,
        1,
        nullptr,
        0 // Pin ke Core 0
    );

    if (!imu.begin()) {
        gImuReady = false;
        Serial.println("[WARN] MPU6050 belum terdeteksi di I2C (0x68).");
        Serial.println("[WARN] WiFi SoftAP & Web Remote tetap aktif, namun motor dimatikan.");
        return;
    }

    gImuReady = true;
    Serial.println("[INIT] Kalibrasi Gyro — tahan robot DIAM selama 1.5 detik...");
    imu.calibrateGyro(600);

    // Konvergensi cepat quaternion Madgwick saat startup (pola robbit-esp)
    ahrs.begin(LOOP_HZ);
    ahrs.setGain(0.9f);
    ImuData d;
    for (int i = 0; i < 400; i++) {
        if (imu.readScaled(d)) {
            ahrs.updateIMU(d.gx, d.gy, d.gz, d.ax, d.ay, d.az);
        }
        delayMicroseconds(LOOP_PERIOD_US);
    }
    ahrs.setGain(0.1f); // Gain normal untuk kestabilan tinggi saat beroperasi

    digitalWrite(PIN_LED_STATUS, HIGH);
    Serial.println("[READY] Control loop 500 Hz aktif di Core 1!");
    lastLoopUs = micros();
}

// ============================================================================
// Control Loop Real-Time 500 Hz / 2 ms (Eksklusif Core 1)
// ============================================================================
void loop() {
    if (!gImuReady) {
        motors.stop();
        digitalWrite(PIN_LED_STATUS, !digitalRead(PIN_LED_STATUS));
        delay(300);
        return;
    }
    // 1. Penjadwalan Periodik Deterministik (2000 us = 500 Hz)
    uint32_t nowUs = micros();
    if ((uint32_t)(nowUs - lastLoopUs) < LOOP_PERIOD_US) return;
    lastLoopUs += LOOP_PERIOD_US;
    // Lindungi dari catch-up beruntun jika pernah terjadi keterlambatan besar
    if ((uint32_t)(nowUs - lastLoopUs) > LOOP_PERIOD_US * 4) {
        lastLoopUs = nowUs;
    }
    loopCounter++;

    // 2. Akuisisi & Sensor Fusion IMU (Madgwick AHRS) + Auto-Recovery jika I2C/MPU terganggu benturan
    ImuData d;
    if (!imu.readScaled(d)) {
        if (++imuFailCount >= 10) {
            motors.stop();
            fallenLatch = true;
            recoverHold = 0;
            imu.reconfigure();
            imuFailCount = 0;
        }
        return;
    }
    imuFailCount = 0;

    // Jika MPU sempat reset ke mode SLEEP akibat guncangan jatuh, accel terbaca (0,0,0) -> bangunkan ulang!
    if (d.ax == 0.0f && d.ay == 0.0f && d.az == 0.0f) {
        if (++imuZeroCount >= 25) {
            motors.stop();
            fallenLatch = true;
            recoverHold = 0;
            imu.reconfigure();
            imuZeroCount = 0;
        }
        return;
    }
    imuZeroCount = 0;

    ahrs.updateIMU(d.gx, d.gy, d.gz, d.ax, d.ay, d.az);
    float rawAngle = USE_PITCH_AXIS
        ? atan2f(-d.ax, sqrtf(d.ay * d.ay + d.az * d.az)) * MadgwickAHRS::RAD2DEG
        : atan2f(d.ay, d.az) * MadgwickAHRS::RAD2DEG;
    float angle = (USE_PITCH_AXIS ? ahrs.getPitch() : ahrs.getRoll()) * ANGLE_SIGN;
    rawAngle *= ANGLE_SIGN;
    float gyroRate = (USE_PITCH_AXIS ? d.gy : d.gx) * ANGLE_SIGN;

    // 3. Ambil snapshot parameter & perintah remote secara thread-safe
    TuningParams p;
    RemoteState  r;
    portENTER_CRITICAL(&sharedMux);
    p = gParams;
    r = gRemote;
    portEXIT_CRITICAL(&sharedMux);

    // Failsafe Watchdog Remote: jika koneksi HP putus > REMOTE_TIMEOUT_MS, hentikan gerak
    bool remoteActive = (millis() - r.lastCommandMs) <= REMOTE_TIMEOUT_MS;
    float rawThrottle = remoteActive ? r.throttle : 0.0f;
    float rawSteer    = remoteActive ? r.steer    : 0.0f;
    // Kurva responsif & halus (70% linear + 30% kubik) + skala aman saat Maju/Mundur + Belok ditekan bersamaan!
    float cmdThrottle = 0.7f * rawThrottle + 0.3f * rawThrottle * rawThrottle * rawThrottle;
    float cmdSteer    = 0.7f * rawSteer    + 0.3f * rawSteer    * rawSteer    * rawSteer;
    if (fabsf(rawThrottle) > 0.1f && fabsf(rawSteer) > 0.1f) {
        cmdThrottle *= 0.65f;
        cmdSteer    *= 0.55f;
    }

    // 4. Ramping Target Kecepatan (Cruise-Control) & Belok Halus (Anti-Jungkir)
    float desiredDrivePwm = cmdThrottle * p.driveSpeed;
    if (drivePwmTarget < desiredDrivePwm) {
        drivePwmTarget = min(drivePwmTarget + DRIVE_PWM_RAMP, desiredDrivePwm);
    } else if (drivePwmTarget > desiredDrivePwm) {
        drivePwmTarget = max(drivePwmTarget - DRIVE_PWM_RAMP, desiredDrivePwm);
    }

    float desiredSteer = cmdSteer * MAX_STEER_PWM;
    if (steerRamp < desiredSteer) {
        steerRamp = min(steerRamp + STEER_PWM_RAMP, desiredSteer);
    } else if (steerRamp > desiredSteer) {
        steerRamp = max(steerRamp - STEER_PWM_RAMP, desiredSteer);
    }

    // 5. Safety Cutoff + Hysteresis Re-Stand + Fast Madgwick Re-Align Saat Jatuh
    float tiltFromZero = fabsf(angle - p.targetAngle);
    if (tiltFromZero > STOP_ANGLE_DEG) {
        fallenLatch = true;
        recoverHold = 0;
    } else if (fallenLatch) {
        if (tiltFromZero < RECOVER_ANGLE_DEG && fabsf(gyroRate) < 30.0f) {
            if (++recoverHold >= RECOVER_HOLD_LOOPS) {
                fallenLatch = false;
                recoverHold = 0;
            }
        } else {
            recoverHold = 0;
        }
    }

    // Saat jatuh (motor mati), naikkan gain Madgwick (3.5) agar sudut langsung pulih cepat
    // walau sempat terbentur keras; haluskan ke 0.6 menjelang aktif, lalu 0.1 saat berdiri!
    if (fallenLatch) {
        ahrs.setGain((recoverHold >= 100) ? 0.6f : 3.5f);
    } else {
        ahrs.setGain(0.1f);
    }

    bool standing = (loopCounter >= STARTUP_SETTLE_LOOPS) && !fallenLatch;
    bool isDriving = (fabsf(rawThrottle) > 0.08f) || (fabsf(drivePwmTarget) > 3.0f);

    // 6. Cruise-Control Velocity Loop Terpadu:
    //    - Saat diam (drivePwmTarget=0): velDamp mengerem penuh agar diam di 1 titik
    //    - Saat maju/mundur: velDamp mengikuti (pwmLp - drivePwmTarget), TIDAK melawan perintah joystick!
    float velDamp    = constrain(-PWM_DAMP_GAIN * (pwmLp - drivePwmTarget), -PWM_DAMP_MAX_DEG, PWM_DAMP_MAX_DEG);
    float autoOffset = constrain(targetAdd + velDamp, -AUTO_OFFSET_MAX_DEG, AUTO_OFFSET_MAX_DEG);
    float targetRef  = p.targetAngle + autoOffset;

    float leftCmd  = 0.0f;
    float rightCmd = 0.0f;

    if (!standing) {
        motors.stop();
        integralTerm   = 0.0f;
        filteredDeriv  = 0.0f;
        targetAdd      = 0.0f;
        pwmLp          = 0.0f;
        drivePwmTarget = 0.0f;
        steerRamp      = 0.0f;
        pwmSum         = 0;
        torqCounter    = 0;
        wasStanding    = false;
    } else {
        // Saat baru bangun dari FALL/startup, pastikan seluruh state bersih (zero derivative kick!)
        if (!wasStanding) {
            integralTerm   = 0.0f;
            filteredDeriv  = 0.0f;
            targetAdd      = 0.0f;
            pwmLp          = 0.0f;
            drivePwmTarget = 0.0f;
            steerRamp      = 0.0f;
            pwmSum         = 0;
            torqCounter    = 0;
            wasStanding    = true;
        }

        // 7. Perhitungan PID murni (D-term langsung dari hardware gyro -> zero lag, tanpa interupsi pengereman!)
        constexpr float dt = 1.0f / LOOP_HZ;
        float error = angle - targetRef;

        filteredDeriv = D_FILTER_ALPHA * filteredDeriv + (1.0f - D_FILTER_ALPHA) * gyroRate;

        if (p.ki <= 0.0f) {
            integralTerm = 0.0f;
        } else {
            integralTerm += p.ki * error * dt;
            integralTerm = constrain(integralTerm, -INTEGRAL_MAX, INTEGRAL_MAX);
        }

        float pidOut = p.kp * error + integralTerm + p.kd * filteredDeriv;
        pidOut = constrain(pidOut, -DEFAULT_VMAX, DEFAULT_VMAX);

        // Auto-Trim Torque Feedback Kt (opsional; default 0 agar tidak memompa ayunan lambat)
        if (!isDriving && tiltFromZero < 10.0f && p.kt > 0.0f) {
            pwmSum += (int32_t)pidOut;
            torqCounter++;
            if (torqCounter >= LOOP_TORQ_INTERVAL) {
                float candidate = targetAdd - p.kt * (float)pwmSum * 0.000001f;
                targetAdd = constrain(candidate, -TARGET_ADD_MAX_DEG, TARGET_ADD_MAX_DEG);
                pwmSum = 0;
                torqCounter = 0;
            }
        } else {
            pwmSum = 0;
            torqCounter = 0;
        }

        // Update redaman kecepatan virtual (shock absorber pengereman kontinu)
        pwmLp = PWM_DAMP_ALPHA * pwmLp + (1.0f - PWM_DAMP_ALPHA) * pidOut;

        // 8. Differential Mixing (Maju/Mundur + Belok Kiri/Kanan halus untuk Slalom S)
        leftCmd  = pidOut + steerRamp;
        rightCmd = pidOut - steerRamp;

        motors.setBalanced(leftCmd, rightCmd, p.pwmBase, p.motorTrim, DEADBAND_OUT);
    }

    // 9. Update Snapshot Telemetri untuk Core 0
    if (loopCounter % 25 == 0) {
        portENTER_CRITICAL(&sharedMux);
        gTelemetry.angle     = angle;
        gTelemetry.targetRef = targetRef;
        gTelemetry.leftCmd   = leftCmd;
        gTelemetry.rightCmd  = rightCmd;
        gTelemetry.standing  = standing;
        portEXIT_CRITICAL(&sharedMux);
    }

    // 10. Output Teleplot 50 Hz (untuk grafik laporan `assets/`)
    if (loopCounter % 10 == 0) {
        Serial.printf(">Raw:%.2f\n>Angle:%.2f\n>Target:%.2f\n>Out:%.1f\n",
                      rawAngle, angle, targetRef, (leftCmd + rightCmd) * 0.5f);
    }
}
