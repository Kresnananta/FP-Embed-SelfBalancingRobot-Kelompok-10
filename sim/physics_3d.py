"""
3D Nonlinear Differential-Drive Inverted Pendulum Physics Engine (500 Hz RK4)
===========================================================================
Simulates the full coupled 3D dynamics of the two-wheeled self-balancing robot:
  - State: [x, y, psi (yaw), theta (pitch), v (forward), omega_psi, theta_dot, phi_L, phi_R]
  - Exact Euler-Lagrange coupling between forward acceleration, pitch, and turning centrifugal load
  - Realistic Yellow TT 1:48 DC motors + TB6612FNG MOSFETs (back-EMF, stiction deadzone,
    plastic gearbox backlash, L/R motor mismatch, electrical lag)
  - Virtual GY-521 MPU-6050 at exact Deck 1 height (h_imu = 8 mm) with 42 Hz DLPF + PWM vibration
  - Floor roll-guard contact stop at +-76 deg
"""

import math
import numpy as np
from robot_params import RobotParams


class GearboxBacklash:
    """Models plastic TT gearbox free-play (deadband angle +/- backlash_rad)."""

    def __init__(self, half_width_deg: float):
        self.half_width = math.radians(max(0.0, half_width_deg))
        self.play = 0.0

    def set_half_width_deg(self, deg: float):
        self.half_width = math.radians(max(0.0, deg))
        self.play = float(np.clip(self.play, -self.half_width, self.half_width))

    def reset(self):
        self.play = 0.0

    def transmit(self, motor_torque: float, dt: float) -> float:
        """Attenuates transmitted torque while gear teeth traverse the slack gap on reversals."""
        if self.half_width < 1e-5:
            return motor_torque

        if abs(motor_torque) > 1e-4:
            tooth_vel = math.copysign(min(38.0, 260.0 * abs(motor_torque)), motor_torque)
            self.play += tooth_vel * dt

        if self.play >= self.half_width:
            self.play = self.half_width
            return motor_torque if motor_torque > 0.0 else 0.05 * motor_torque
        elif self.play <= -self.half_width:
            self.play = -self.half_width
            return motor_torque if motor_torque < 0.0 else 0.05 * motor_torque
        return 0.04 * motor_torque


class RobotPhysics3D:
    def __init__(self, params: RobotParams | None = None, seed: int = 42):
        self.p = params if params is not None else RobotParams()
        self.rng = np.random.default_rng(seed)

        # State: [x, y, psi, theta, v, omega_psi, theta_dot, phi_L, phi_R]
        self.state = np.zeros(9, dtype=np.float64)
        self.tau_L_filt = 0.0
        self.tau_R_filt = 0.0
        self.bl_L = GearboxBacklash(self.p.backlash_deg)
        self.bl_R = GearboxBacklash(self.p.backlash_deg)

        # Virtual IMU DLPF state (42 Hz first-order low-pass)
        self.imu_ax = 0.0
        self.imu_ay = 0.0
        self.imu_az = 1.0
        self.imu_gx = 0.0
        self.imu_gy = 0.0
        self.imu_gz = 0.0

        self.dist_torque = 0.0
        self.dist_timer = 0.0
        self.last_vdot = 0.0
        self.last_thetaddot = 0.0
        self.sim_time = 0.0

    def reset(self, x=0.0, y=0.0, psi=0.0, theta_deg=0.0, v=0.0, theta_dot_dps=0.0):
        self.state[:] = [
            x, y, psi, math.radians(theta_deg),
            v, 0.0, math.radians(theta_dot_dps),
            0.0, 0.0,
        ]
        self.tau_L_filt = 0.0
        self.tau_R_filt = 0.0
        self.bl_L.set_half_width_deg(self.p.backlash_deg)
        self.bl_R.set_half_width_deg(self.p.backlash_deg)
        self.bl_L.reset()
        self.bl_R.reset()
        self.dist_torque = 0.0
        self.dist_timer = 0.0
        self.last_vdot = 0.0
        self.last_thetaddot = 0.0
        self.sim_time = 0.0

        th = self.state[3] + math.radians(self.p.mech_trim_deg)
        self.imu_ax = -math.sin(th)
        self.imu_ay = 0.0
        self.imu_az = math.cos(th)
        self.imu_gx = 0.0
        self.imu_gy = theta_dot_dps
        self.imu_gz = 0.0

    def apply_push(self, torque_nm: float, duration_s: float = 0.08):
        """Apply a brief external push disturbance torque on the body pitch axis."""
        self.dist_torque = float(torque_nm)
        self.dist_timer = float(duration_s)

    def _motor_torque_raw(self, pwm_signed: float, wheel_omega: float, gain_scale: float) -> float:
        p = self.p
        pwm_abs = min(255.0, abs(pwm_signed))
        if pwm_abs <= p.pwm_deadzone:
            return -0.0008 * wheel_omega

        eff_duty = (pwm_abs - p.pwm_deadzone) / (255.0 - p.pwm_deadzone)
        v_cmd = math.copysign(eff_duty * p.v_bat, pwm_signed)
        r_tot = p.motor_ra + p.tb_ron
        current = (v_cmd - p.motor_ke * wheel_omega) / r_tot
        current = float(np.clip(current, -1.6, 1.6))
        return gain_scale * p.motor_kt * current

    def _deriv(self, s: np.ndarray, tau_L: float, tau_R: float, tau_dist: float) -> np.ndarray:
        p = self.p
        _, _, psi, th, v, w_psi, th_dot, _, _ = s

        th_eff = th + math.radians(p.mech_trim_deg)
        sin_t = math.sin(th_eff)
        cos_t = math.cos(th_eff)

        m_eff = p.m_body + p.m_wheels + p.i_wheels / (p.wheel_r ** 2)
        j_eff = p.i_body + p.m_body * (p.cog_l ** 2)
        c_ml = p.m_body * p.cog_l

        tau_sum = tau_L + tau_R
        tau_diff = tau_R - tau_L  # >0 turns CCW (+psi, left); <0 turns CW (-psi, right)

        a11 = m_eff
        a12 = c_ml * cos_t
        a21 = a12
        a22 = j_eff

        rhs1 = (tau_sum / p.wheel_r) + c_ml * (th_dot ** 2) * sin_t - p.b_linear * v
        rhs2 = (
            c_ml * p.gravity * sin_t
            + p.m_body * (p.cog_l ** 2) * (w_psi ** 2) * sin_t * cos_t
            - tau_sum
            - p.b_pitch * th_dot
            + tau_dist
        )

        det = a11 * a22 - a12 * a21
        v_dot = (a22 * rhs1 - a12 * rhs2) / det
        th_ddot = (-a21 * rhs1 + a11 * rhs2) / det

        iz_eff = p.i_yaw + p.m_body * (p.cog_l * sin_t) ** 2
        w_psi_dot = ((p.track_w / (2.0 * p.wheel_r)) * tau_diff - p.b_yaw * w_psi) / iz_eff

        x_dot = v * math.cos(psi)
        y_dot = v * math.sin(psi)
        w_L = (v - 0.5 * p.track_w * w_psi) / p.wheel_r
        w_R = (v + 0.5 * p.track_w * w_psi) / p.wheel_r

        return np.array([x_dot, y_dot, w_psi, th_dot, v_dot, w_psi_dot, th_ddot, w_L, w_R], dtype=np.float64)

    def step(self, pwm_L: float, pwm_R: float, dt: float = 0.002):
        """Advance physics by dt (default 2 ms = 500 Hz) using RK4."""
        p = self.p
        self.bl_L.set_half_width_deg(p.backlash_deg)
        self.bl_R.set_half_width_deg(p.backlash_deg)

        v = self.state[4]
        w_psi = self.state[5]
        w_L = (v - 0.5 * p.track_w * w_psi) / p.wheel_r
        w_R = (v + 0.5 * p.track_w * w_psi) / p.wheel_r

        raw_L = self._motor_torque_raw(pwm_L, w_L, 1.0 + 0.5 * p.motor_asymmetry)
        raw_R = self._motor_torque_raw(pwm_R, w_R, 1.0 - 0.5 * p.motor_asymmetry)

        alpha_m = dt / (p.motor_tau_e + dt)
        self.tau_L_filt += alpha_m * (raw_L - self.tau_L_filt)
        self.tau_R_filt += alpha_m * (raw_R - self.tau_R_filt)

        tau_L = self.bl_L.transmit(self.tau_L_filt, dt)
        tau_R = self.bl_R.transmit(self.tau_R_filt, dt)

        tau_dist = 0.0
        if self.dist_timer > 0.0:
            tau_dist = self.dist_torque
            self.dist_timer = max(0.0, self.dist_timer - dt)

        s0 = self.state
        k1 = self._deriv(s0, tau_L, tau_R, tau_dist)
        k2 = self._deriv(s0 + 0.5 * dt * k1, tau_L, tau_R, tau_dist)
        k3 = self._deriv(s0 + 0.5 * dt * k2, tau_L, tau_R, tau_dist)
        k4 = self._deriv(s0 + dt * k3, tau_L, tau_R, tau_dist)
        self.state = s0 + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4)

        self.last_vdot = float(k1[4])
        self.last_thetaddot = float(k1[6])

        fall_rad = math.radians(p.fall_angle_deg)
        if self.state[3] > fall_rad:
            self.state[3] = fall_rad
            if self.state[6] > 0.0:
                self.state[6] = -0.15 * self.state[6]
            self.state[4] *= 0.96
            self.state[5] *= 0.94
        elif self.state[3] < -fall_rad:
            self.state[3] = -fall_rad
            if self.state[6] < 0.0:
                self.state[6] = -0.15 * self.state[6]
            self.state[4] *= 0.96
            self.state[5] *= 0.94

        if self.state[2] > math.pi:
            self.state[2] -= 2.0 * math.pi
        elif self.state[2] < -math.pi:
            self.state[2] += 2.0 * math.pi

        self.sim_time += dt
        self._update_virtual_imu(pwm_L, pwm_R, dt)

    def _update_virtual_imu(self, pwm_L: float, pwm_R: float, dt: float):
        p = self.p
        th = self.state[3] + math.radians(p.mech_trim_deg)
        v = self.state[4]
        w_psi = self.state[5]
        th_dot = self.state[6]

        sin_t = math.sin(th)
        cos_t = math.cos(th)
        pwm_frac = 0.5 * (abs(pwm_L) + abs(pwm_R)) / 255.0
        a_std = p.accel_noise_g + p.accel_vib_g * pwm_frac

        ax_true = -sin_t + (self.last_vdot * cos_t + p.imu_height_m * self.last_thetaddot) / p.gravity
        ay_true = (v * w_psi) / p.gravity
        az_true = cos_t + (self.last_vdot * sin_t - p.imu_height_m * (th_dot ** 2)) / p.gravity

        ax_raw = ax_true + float(self.rng.normal(0.0, a_std))
        ay_raw = ay_true + float(self.rng.normal(0.0, a_std))
        az_raw = az_true + float(self.rng.normal(0.0, a_std))

        gx_raw = float(self.rng.normal(0.0, p.gyro_noise_dps))
        gy_raw = math.degrees(th_dot) + p.gyro_bias_dps + float(self.rng.normal(0.0, p.gyro_noise_dps))
        gz_raw = math.degrees(w_psi) + float(self.rng.normal(0.0, p.gyro_noise_dps))

        rc = 1.0 / (2.0 * math.pi * p.dlpf_cutoff_hz)
        alpha = dt / (rc + dt)
        self.imu_ax += alpha * (ax_raw - self.imu_ax)
        self.imu_ay += alpha * (ay_raw - self.imu_ay)
        self.imu_az += alpha * (az_raw - self.imu_az)
        self.imu_gx += alpha * (gx_raw - self.imu_gx)
        self.imu_gy += alpha * (gy_raw - self.imu_gy)
        self.imu_gz += alpha * (gz_raw - self.imu_gz)

    def read_imu(self):
        """Returns (gx, gy, gz [deg/s], ax, ay, az [g]) matching Mpu6050Driver::readScaled."""
        return (self.imu_gx, self.imu_gy, self.imu_gz, self.imu_ax, self.imu_ay, self.imu_az)

    @property
    def pitch_deg(self) -> float:
        return math.degrees(self.state[3])

    @property
    def yaw_deg(self) -> float:
        return math.degrees(self.state[2])
