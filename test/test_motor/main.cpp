/*
 * TEST 2: Pengujian Arah Putar Motor TB6612FNG & Pencarian Deadzone (pwm_base)
 * ============================================================================
 * Cara pakai di PlatformIO:
 * 1. Pastikan pin STBY & VCC pada TB6612FNG sudah tersambung ke 3V3 di PCB!
 * 2. Angkat roda robot agar tidak menyentuh lantai.
 * 3. Aktifkan `src_dir = test/test_motor` di platformio.ini lalu upload.
 * 4. Buka Serial Monitor (115200 baud) dan kirim perintah:
 *    - 'f' : Maju (PWM 110) -> cek kedua roda berputar ke DEPAN
 *    - 'b' : Mundur (PWM -110) -> cek kedua roda berputar ke BELAKANG
 *    - 'l' : Hanya motor KIRI maju (PWM 110)
 *    - 'r' : Hanya motor KANAN maju (PWM 110)
 *    - 'd' : Sweep PWM perlahan 10..90 untuk mencari DEADZONE (nilai awal pwm_base)
 *    - 's' : Stop kedua motor
 *    - angka (misal "40" atau "-40"): Uji PWM tertentu pada kedua motor
 */

#include <Arduino.h>
#include "config.h"
#include "tb6612_driver.h"

Tb6612Driver motors;

void printMenu() {
    Serial.println("\n=== TEST MOTOR TB6612FNG & DEADZONE FINDER ===");
    Serial.println("Perintah Serial Monitor:");
    Serial.println("  f      : Kedua motor MAJU (PWM +110)");
    Serial.println("  b      : Kedua motor MUNDUR (PWM -110)");
    Serial.println("  l      : Hanya motor KIRI maju (+110)");
    Serial.println("  r      : Hanya motor KANAN maju (+110)");
    Serial.println("  d      : Sweep PWM 10 -> 90 (cari nilai pwm_base saat roda mulai berputar)");
    Serial.println("  s      : STOP");
    Serial.println("  <num>  : Uji PWM manual (-255..255), contoh: 40");
    Serial.println("Catatan: Jika salah satu roda terbalik, ubah INVERT_LEFT_MOTOR / INVERT_RIGHT_MOTOR di include/config.h\n");
}

void runDeadzoneSweep() {
    Serial.println("[SWEEP] Mulai sweep PWM 10 -> 90. Catat angka PWM saat KEDUA roda mulai berputar mulus!");
    for (int pwm = 10; pwm <= 90; pwm += 5) {
        Serial.printf("  Testing PWM = %d\n", pwm);
        motors.setRaw(pwm, pwm);
        delay(600);
        if (Serial.available()) {
            motors.stop();
            Serial.println("[SWEEP] Dihentikan pengguna.");
            return;
        }
    }
    motors.stop();
    Serial.println("[SWEEP] Selesai. Masukkan nilai (PWM_mulai_putar - 5) sebagai DEFAULT_PWM_BASE di config.h.");
}

void setup() {
    Serial.begin(115200);
    delay(600);
    motors.begin();
    printMenu();
}

void loop() {
    if (!Serial.available()) return;

    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd == "f") {
        Serial.println("[CMD] MAJU (+120, +120)");
        motors.setRaw(120, 120);
    } else if (cmd == "b") {
        Serial.println("[CMD] MUNDUR (-120, -120)");
        motors.setRaw(-120, -120);
    } else if (cmd == "l") {
        Serial.println("[CMD] KIRI SAJA (+120, 0)");
        motors.setRaw(120, 0);
    } else if (cmd == "r") {
        Serial.println("[CMD] KANAN SAJA (0, +120)");
        motors.setRaw(0, 120);
    } else if (cmd == "s") {
        Serial.println("[CMD] STOP (0, 0)");
        motors.stop();
    } else if (cmd == "d") {
        runDeadzoneSweep();
    } else {
        int val = cmd.toInt();
        val = constrain(val, -255, 255);
        Serial.printf("[CMD] PWM Manual = %d\n", val);
        motors.setRaw(val, val);
    }
}
