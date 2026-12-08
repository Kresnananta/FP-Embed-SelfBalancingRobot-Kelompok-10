"""
1-to-1 Firmware Control Twin of ESP32 Self-Balancing Robot
==========================================================
Exact Python port of:
  - include/madgwick.h     (MadgwickAHRS NWU quaternion filter)
  - include/tb6612_driver.h (Tb6612Driver::setBalanced deadzone + deadband)
  - src/main.cpp           (500 Hz PID + Derivative LPF + Anti-Windup + Auto-Trim Kt
                            + Drive Ramping + Differential Mixing + Safety Cutoff)
"""

import math
from robot_params import ControllerParams


class MadgwickAHRS:
    PI = math.pi
    RAD2DEG = 180.0 / math.pi

    def __init__(self, sample_freq: float = 500.0):
        self.q0 = 1.0
        self.q1 = 0.0
        self.q2 = 0.0
        self.q3 = 0.0
        self.inv_sample_freq = 1.0 / sample_freq
        self.gain = 0.5
        self.ramped_gain = 10.0
        self.ramped_gain_step = (10.0 - 0.5) / 3.0
        self.startup = True

    def reset(self, sample_freq: float = 500.0, init_pitch_deg: float = 0.0):
        half = math.radians(init_pitch_deg) * 0.5
        self.q0 = math.cos(half)
        self.q1 = 0.0
        self.q2 = math.sin(half)
        self.q3 = 0.0
        self.inv_sample_freq = 1.0 / sample_freq
        self.gain = 0.1
        self.ramped_gain = 0.1
        self.startup = False

    def set_gain(self, g: float):
        self.gain = g
        self.ramped_gain = g
        self.startup = False

    def update_imu(self, gx: float, gy: float, gz: float, ax: float, ay: float, az: float):
        if self.startup:
            self.ramped_gain -= self.ramped_gain_step * self.inv_sample_freq
            if self.ramped_gain < self.gain:
                self.ramped_gain = self.gain
                self.startup = False

        q0, q1, q2, q3 = self.q0, self.q1, self.q2, self.q3
        half_gx = q1 * q3 - q0 * q2
        half_gy = q2 * q3 + q0 * q1
        half_gz = q0 * q0 - 0.5 + q3 * q3

        half_fbx = half_fby = half_fbz = 0.0
        anorm = math.sqrt(ax * ax + ay * ay + az * az)
        if anorm > 0.0:
            inv_a = 1.0 / anorm
            ax *= inv_a
            ay *= inv_a
            az *= inv_a
            half_fbx = ay * half_gz - az * half_gy
            half_fby = az * half_gx - ax * half_gz
            half_fbz = ax * half_gy - ay * half_gx
            if (ax * half_gx + ay * half_gy + az * half_gz) < 0.0:
                fn = math.sqrt(half_fbx * half_fbx + half_fby * half_fby + half_fbz * half_fbz)
                if fn > 0.0:
                    half_fbx /= fn
                    half_fby /= fn
                    half_fbz /= fn

        scale = self.PI / 360.0
        hgx = gx * scale + self.ramped_gain * half_fbx
        hgy = gy * scale + self.ramped_gain * half_fby
        hgz = gz * scale + self.ramped_gain * half_fbz

        dt = self.inv_sample_freq
        q0 += (-q1 * hgx - q2 * hgy - q3 * hgz) * dt
        q1 += ( q0 * hgx + q2 * hgz - q3 * hgy) * dt
        q2 += ( q0 * hgy - q1 * hgz + q3 * hgx) * dt
        q3 += ( q0 * hgz + q1 * hgy - q2 * hgx) * dt

        qn = math.sqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3)
        if qn > 0.0:
            inv_q = 1.0 / qn
            self.q0 = q0 * inv_q
            self.q1 = q1 * inv_q
            self.q2 = q2 * inv_q
            self.q3 = q3 * inv_q

    def get_pitch(self) -> float:
        sinp = 2.0 * (self.q0 * self.q2 - self.q3 * self.q1)
        if sinp >= 1.0:
            return 90.0
        if sinp <= -1.0:
            return -90.0
        return math.asin(sinp) * self.RAD2DEG


class BalanceController:
    """1-to-1 mirror of loop() in src/main.cpp + Tb6612Driver::setBalanced()."""

    def __init__(self, params: ControllerParams | None = None):
        self.p = params if params is not None else ControllerParams()
        self.ahrs = MadgwickAHRS(self.p.loop_hz)
        self.reset()

    def reset(self, init_pitch_deg: float = 0.0, skip_settle: bool = True):
        self.ahrs.reset(self.p.loop_hz, init_pitch_deg=init_pitch_deg)
        self.ahrs.set_gain(self.p.madgwick_gain)
        self.loop_counter = self.p.startup_settle_loops if skip_settle else 0
        self.integral_term = 0.0
        self.prev_error = 0.0
        self.filtered_deriv = 0.0
        self.target_add = 0.0
        self.pwm_lp = 0.0
        self.drive_tilt = 0.0
        self.pwm_sum = 0
        self.torq_counter = 0

        self.last_raw_angle = init_pitch_deg
        self.last_angle = init_pitch_deg
        self.last_target_ref = self.p.target_angle
        self.last_pid_out = 0.0
        self.last_pwm_L = 0
        self.last_pwm_R = 0
        self.standing = True

    @staticmethod
    def _tb6612_comp(cmd: float, pwm_base: float, deadband: float) -> int:
        if abs(cmd) < deadband:
            return 0
        mag = min(255.0, pwm_base + abs(cmd))
        return int(mag) if cmd > 0.0 else -int(mag)

    def step(self, imu_tuple, cmd_throttle: float = 0.0, cmd_steer: float = 0.0):
        """
        Execute one 500 Hz control tick (2 ms).
        Returns (pwm_L, pwm_R) in [-255, +255] exactly as sent to TB6612FNG.
        """
        p = self.p
        self.loop_counter += 1
        gx, gy, gz, ax, ay, az = imu_tuple

        self.ahrs.set_gain(p.madgwick_gain)
        self.ahrs.update_imu(gx, gy, gz, ax, ay, az)
        raw_angle = math.atan2(-ax, math.sqrt(ay * ay + az * az)) * MadgwickAHRS.RAD2DEG * p.angle_sign
        angle = self.ahrs.get_pitch() * p.angle_sign

        cmd_throttle = max(-1.0, min(1.0, cmd_throttle))
        cmd_steer = max(-1.0, min(1.0, cmd_steer))

        desired_tilt = cmd_throttle * p.max_drive_angle_deg
        if self.drive_tilt < desired_tilt:
            self.drive_tilt = min(self.drive_tilt + p.drive_ramp_per_loop, desired_tilt)
        elif self.drive_tilt > desired_tilt:
            self.drive_tilt = max(self.drive_tilt - p.drive_ramp_per_loop, desired_tilt)

        is_driving = abs(cmd_throttle) > 0.08
        if not is_driving:
            self.torq_counter += 1
            if self.torq_counter >= p.loop_torq_interval:
                candidate = self.target_add - p.kt * float(self.pwm_sum) * 1e-6
                self.target_add = max(-6.0, min(6.0, candidate))
                self.pwm_sum = 0
                self.torq_counter = 0
        else:
            self.pwm_sum = 0
            self.torq_counter = 0

        vel_damp = max(-p.pwm_damp_max_deg, min(p.pwm_damp_max_deg, -p.pwm_damp_gain * self.pwm_lp))
        target_ref = p.target_angle + self.target_add + vel_damp + self.drive_tilt

        is_fallen = abs(angle - p.target_angle) > p.stop_angle_deg
        standing = (self.loop_counter >= p.startup_settle_loops) and (not is_fallen)

        if not standing:
            self.integral_term = 0.0
            self.prev_error = 0.0
            self.filtered_deriv = 0.0
            self.target_add = 0.0
            self.pwm_lp = 0.0
            self.drive_tilt = 0.0
            self.pwm_sum = 0
            self.torq_counter = 0
            pwm_L = 0
            pwm_R = 0
            pid_out = 0.0
        else:
            dt = 1.0 / p.loop_hz
            error = angle - target_ref

            self.integral_term += error * dt
            self.integral_term = max(-p.integral_max, min(p.integral_max, self.integral_term))

            raw_deriv = (error - self.prev_error) / dt
            self.filtered_deriv = p.d_filter_alpha * self.filtered_deriv + (1.0 - p.d_filter_alpha) * raw_deriv
            self.prev_error = error

            pid_out = p.kp * error + p.ki * self.integral_term + p.kd * self.filtered_deriv
            pid_out = max(-p.vmax, min(p.vmax, pid_out))

            self.pwm_sum += int(pid_out)
            self.pwm_lp = p.pwm_damp_alpha * self.pwm_lp + (1.0 - p.pwm_damp_alpha) * pid_out

            steer_out = cmd_steer * p.max_steer_pwm
            left_cmd = pid_out + steer_out
            right_cmd = pid_out - steer_out

            pwm_L = self._tb6612_comp(left_cmd, p.pwm_base, p.deadband_out)
            pwm_R = self._tb6612_comp(right_cmd, p.pwm_base, p.deadband_out)

            if p.invert_left:
                pwm_L = -pwm_L
            if p.invert_right:
                pwm_R = -pwm_R

        self.last_raw_angle = raw_angle
        self.last_angle = angle
        self.last_target_ref = target_ref
        self.last_pid_out = pid_out
        self.last_pwm_L = pwm_L
        self.last_pwm_R = pwm_R
        self.standing = standing
        return pwm_L, pwm_R
