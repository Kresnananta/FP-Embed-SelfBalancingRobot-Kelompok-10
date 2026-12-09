"""
Physical & Electrical Parameters of Self-Balancing Robot Chassis v2 (Opsi A)
All dimensions and masses match cad/chassis.scad v2 and verified real BOM:
  - Chassis v2 PLA (6 parts): ~101.4 g
  - 2x EVE 18650 + Holder + LM2596 + PCB + ESP32 + TB6612 + GY-521 + 2x TT Motors + 2x Wheels: ~319 g
  - Total mass: ~420 g, Wheel Ø67.4 mm, Track width 139.3 mm, CoG ~95 mm above axle
"""

from dataclasses import dataclass


@dataclass
class RobotParams:
    # --- Rigid-Body Geometry & Mass (SI units: kg, m, kg*m^2) ---
    m_body: float = 0.350        # Body mass (chassis + battery + PCB + motors) [kg]
    m_wheels: float = 0.070      # Combined mass of 2x Ø67.4 mm TT rubber wheels [kg]
    wheel_r: float = 0.0337      # Wheel radius (Ø67.4 mm / 2) [m]
    track_w: float = 0.1393      # Wheel center-to-center distance (2 * 69.65 mm) [m]
    cog_l: float = 0.095         # Center of gravity height above wheel axle [m]
    i_body: float = 0.00145      # Body pitch inertia about CoG [kg*m^2]
    i_wheels: float = 0.000055   # Combined wheel + reflected rotor inertia [kg*m^2]
    i_yaw: float = 0.00110       # Robot yaw inertia about vertical Z axis [kg*m^2]
    gravity: float = 9.81        # [m/s^2]

    # --- Viscous Friction & Ground Roll-Guard Limit ---
    b_linear: float = 0.035      # Rolling viscous drag [N*s/m]
    b_pitch: float = 0.0012      # Internal axle damping [N*m*s/rad]
    b_yaw: float = 0.0028        # Tire scrub yaw damping [N*m*s/rad]
    fall_angle_deg: float = 76.0 # Roll-guard touches floor at ~76 deg

    # --- 2S Battery + TB6612FNG MOSFET + Yellow TT 1:48 DC Motor ---
    v_bat: float = 7.8           # 2S Li-Ion nominal voltage (7.0..8.4 V) [V]
    tb_ron: float = 0.5          # TB6612FNG MOSFET H-bridge series resistance [Ohm]
    motor_ra: float = 4.2        # Yellow TT DC motor armature resistance [Ohm]
    motor_kt: float = 0.068      # Effective output-shaft torque constant (incl. 1:48 & ~68% gear eff) [N*m/A]
    motor_ke: float = 0.255      # Output-shaft back-EMF constant (~22 rad/s @ 6V no-load) [V*s/rad]
    motor_tau_e: float = 0.004   # Electrical + mechanical response lag time constant [s]
    pwm_deadzone: float = 26.0   # Physical stiction threshold (PWM 0..255)
    backlash_deg: float = 1.5    # Plastic TT gearbox backlash half-width [deg]
    motor_asymmetry: float = 0.03  # 3% realistic L/R TT motor speed mismatch

    # --- Virtual GY-521 MPU-6050 Sensor (Mounted on Deck 1, 8 mm above axle!) ---
    imu_height_m: float = 0.008  # Deck 1 standoff top (22 mm) - axle (14 mm) = 8 mm!
    accel_noise_g: float = 0.025 # Baseline accel noise RMS [g]
    accel_vib_g: float = 0.060   # Extra vibration accel noise at full PWM [g]
    gyro_noise_dps: float = 0.35 # Gyro noise RMS [deg/s]
    gyro_bias_dps: float = 0.08  # Residual uncalibrated gyro bias [deg/s]
    dlpf_cutoff_hz: float = 42.0 # MPU-6050 DLPF_CFG = 3 (~42 Hz)
    mech_trim_deg: float = 0.6   # Small realistic mechanical CoG offset [deg]


@dataclass
class ControllerParams:
    """Mirrors include/config.h defaults 1-to-1."""
    loop_hz: float = 500.0
    startup_settle_loops: int = 500
    stop_angle_deg: float = 38.0
    recover_angle_deg: float = 6.0
    recover_hold_loops: int = 200

    target_angle: float = 0.0
    kp: float = 24.0
    ki: float = 65.0
    kd: float = 0.95
    pwm_base: float = 24.0
    vmax: float = 220.0
    kt: float = 0.0
    motor_trim: float = 0.0

    pwm_damp_alpha: float = 0.985
    pwm_damp_gain: float = 0.035
    pwm_damp_max_deg: float = 2.8
    target_add_max_deg: float = 1.5
    auto_offset_max_deg: float = 3.0

    integral_max: float = 90.0
    deadband_out: float = 3.0
    d_filter_alpha: float = 0.50

    drive_target_pwm: float = 60.0
    drive_pwm_ramp: float = 0.25
    max_steer_pwm: float = 24.0
    steer_pwm_ramp: float = 0.15
    loop_torq_interval: int = 20
    madgwick_gain: float = 0.10
    invert_left: bool = False
    invert_right: bool = False
    angle_sign: float = 1.0
