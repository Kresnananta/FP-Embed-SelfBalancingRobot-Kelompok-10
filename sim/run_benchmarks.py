"""
Automated Physics Benchmarks, Gain Sweep & Presentation Plot Generator
======================================================================
Runs 4 quantitative tests on the 3D Digital Twin (500 Hz RK4 + 1:1 firmware port):
  1. Standing stability check with current include/config.h defaults
  2. Multi-parameter gain sweep (Kp, Ki, Kd, Kt, pwm_base) under +6 deg start + push impulse
  3. Full autonomous Bunker Challenge run (Start -> CP1 -> CP2 -> CP3 slalom)
  4. IMU mounting height comparison: Deck 1 (8 mm at axle) vs Deck 2 (100 mm)
Exports 3 high-res (200 DPI) engineering plots to sim/output/.
"""

import os
import math
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.gridspec import GridSpec

from robot_params import RobotParams, ControllerParams
from physics_3d import RobotPhysics3D
from controller import BalanceController
from track_bunker import BunkerTrack

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "output")
os.makedirs(OUT_DIR, exist_ok=True)


def run_episode(
    r_params: RobotParams,
    c_params: ControllerParams,
    duration_s: float = 6.0,
    init_theta_deg: float = 6.0,
    push_time_s: float | None = 2.5,
    push_torque_nm: float = 0.055,
    use_autopilot: bool = False,
    seed: int = 42,
):
    dt = 1.0 / c_params.loop_hz
    steps = int(round(duration_s / dt))
    phys = RobotPhysics3D(r_params, seed=seed)
    phys.reset(x=0.0, y=0.0, psi=0.0, theta_deg=init_theta_deg)
    ctrl = BalanceController(c_params)
    ctrl.reset(init_pitch_deg=init_theta_deg, skip_settle=True)
    track = BunkerTrack()

    log_t = np.zeros(steps)
    log_x = np.zeros(steps)
    log_y = np.zeros(steps)
    log_psi = np.zeros(steps)
    log_theta = np.zeros(steps)
    log_raw = np.zeros(steps)
    log_ang = np.zeros(steps)
    log_ref = np.zeros(steps)
    log_v = np.zeros(steps)
    log_pwmL = np.zeros(steps)
    log_pwmR = np.zeros(steps)

    pushed = False
    fallen = False
    fall_time = None

    for i in range(steps):
        t = i * dt
        if push_time_s is not None and (not pushed) and t >= push_time_s:
            phys.apply_push(push_torque_nm, duration_s=0.08)
            pushed = True

        imu = phys.read_imu()
        if use_autopilot:
            th_cmd, st_cmd = track.compute_autopilot(phys.state[0], phys.state[1], phys.state[2], phys.state[4])
        else:
            th_cmd, st_cmd = 0.0, 0.0

        pwmL, pwmR = ctrl.step(imu, cmd_throttle=th_cmd, cmd_steer=st_cmd)
        phys.step(pwmL, pwmR, dt=dt)
        track.update(phys.state[0], phys.state[1], ctrl.standing, phys.sim_time, dt=dt)

        if not ctrl.standing and not fallen:
            fallen = True
            fall_time = t

        log_t[i] = t
        log_x[i] = phys.state[0]
        log_y[i] = phys.state[1]
        log_psi[i] = math.degrees(phys.state[2])
        log_theta[i] = phys.pitch_deg
        log_raw[i] = ctrl.last_raw_angle
        log_ang[i] = ctrl.last_angle
        log_ref[i] = ctrl.last_target_ref
        log_v[i] = phys.state[4]
        log_pwmL[i] = pwmL
        log_pwmR[i] = pwmR

    # Quantitative metrics
    steady_mask = (log_t >= 1.5) & (log_t < 2.4)
    post_push_mask = (log_t >= 3.8)
    rms_steady = float(np.sqrt(np.mean(log_theta[steady_mask] ** 2))) if np.any(steady_mask) else 99.0
    rms_post = float(np.sqrt(np.mean(log_theta[post_push_mask] ** 2))) if np.any(post_push_mask) else 99.0
    max_theta = float(np.max(np.abs(log_theta)))
    drift_pos = float(np.max(np.abs(log_x)))
    pwm_chatter = float(np.mean(np.abs(np.diff(log_pwmL))))
    imu_err_rms = float(np.sqrt(np.mean((log_raw - log_theta) ** 2)))
    madgwick_err_rms = float(np.sqrt(np.mean((log_ang - log_theta) ** 2)))

    return {
        "fallen": fallen,
        "fall_time": fall_time,
        "rms_steady": rms_steady,
        "rms_post": rms_post,
        "max_theta": max_theta,
        "drift_pos": drift_pos,
        "pwm_chatter": pwm_chatter,
        "imu_err_rms": imu_err_rms,
        "madgwick_err_rms": madgwick_err_rms,
        "track": track,
        "t": log_t, "x": log_x, "y": log_y, "psi": log_psi,
        "theta": log_theta, "raw": log_raw, "ang": log_ang, "ref": log_ref,
        "v": log_v, "pwmL": log_pwmL, "pwmR": log_pwmR,
    }


def main():
    print("=" * 88)
    print("3D DIGITAL TWIN BENCHMARKS — SELF-BALANCING ROBOT v2")
    print("=" * 88)

    rp = RobotParams()

    # 1. Baseline Test with current include/config.h defaults
    cfg_default = ControllerParams()
    res_base = run_episode(rp, cfg_default, duration_s=6.0, init_theta_deg=6.0, push_time_s=2.5, push_torque_nm=0.055)
    print(f"[TEST 1] Current config.h (Kp={cfg_default.kp}, Ki={cfg_default.ki}, Kd={cfg_default.kd}, pbase={cfg_default.pwm_base}, Kt={cfg_default.kt})")
    print(f"         Fallen={res_base['fallen']} (t={res_base['fall_time']}) | RMS_steady={res_base['rms_steady']:.2f} deg | "
          f"RMS_post={res_base['rms_post']:.2f} deg | Max|theta|={res_base['max_theta']:.2f} deg | Drift={res_base['drift_pos']:.3f} m")

    # 2. Broad Gain Sweep to find optimal starting parameters
    print("\n[TEST 2] Sweeping PID + Deadzone + Auto-Trim gains (start +6 deg + 0.055 N*m push + 1.5 deg backlash)...")
    candidates = []
    for kp in [16.0, 20.0, 24.0, 28.0]:
        for ki in [55.0, 80.0, 105.0, 130.0]:
            for kd in [0.65, 0.90, 1.15, 1.40]:
                for pbase in [25.0, 28.0]:
                    for kt in [20.0, 32.0]:
                        cp = ControllerParams(kp=kp, ki=ki, kd=kd, pwm_base=pbase, kt=kt)
                        res = run_episode(rp, cp, duration_s=5.5, init_theta_deg=6.0, push_time_s=2.5, push_torque_nm=0.055, seed=7)
                        if res["fallen"] or res["max_theta"] > 22.0:
                            continue
                        # Objective: low steady/post RMS + low drift + moderate PWM chatter + good disturbance margin
                        cost = (
                            1.8 * res["rms_steady"]
                            + 2.0 * res["rms_post"]
                            + 0.15 * res["max_theta"]
                            + 1.6 * res["drift_pos"]
                            + 0.025 * res["pwm_chatter"]
                        )
                        candidates.append((cost, cp, res))

    candidates.sort(key=lambda item: item[0])
    print(f"         Surviving stable combinations: {len(candidates)} / 256")
    if not candidates:
        raise RuntimeError("No stable candidates found in PID sweep! Check physics or gain bounds.")

    print("         Top 5 combinations:")
    for rank, (cost, cp, res) in enumerate(candidates[:5], start=1):
        print(f"           #{rank}: cost={cost:.3f} | Kp={cp.kp:.1f} Ki={cp.ki:.0f} Kd={cp.kd:.2f} pbase={cp.pwm_base:.0f} Kt={cp.kt:.0f} "
              f"-> RMS_st={res['rms_steady']:.2f} deg, RMS_post={res['rms_post']:.2f} deg, Drift={res['drift_pos']:.2f} m, Chatter={res['pwm_chatter']:.1f}")

    # Pick #1 best recommended candidate and also verify with seed=42 (clean comparison vs baseline)
    best_cost, best_cp, _ = candidates[0]
    res_rec = run_episode(rp, best_cp, duration_s=6.0, init_theta_deg=6.0, push_time_s=2.5, push_torque_nm=0.055, seed=42)
    print(f"\n[BEST]   Recommended Gains (seed=42): Kp={best_cp.kp}, Ki={best_cp.ki}, Kd={best_cp.kd}, pwm_base={best_cp.pwm_base}, Kt={best_cp.kt}")
    print(f"         Fallen={res_rec['fallen']} | RMS_steady={res_rec['rms_steady']:.2f} deg | "
          f"RMS_post={res_rec['rms_post']:.2f} deg | Max|theta|={res_rec['max_theta']:.2f} deg | Drift={res_rec['drift_pos']:.3f} m")

    # 3. Test 3: Full Autonomous Bunker Challenge Run (Start -> CP1 -> CP2 -> CP3)
    res_track = run_episode(
        rp, best_cp, duration_s=22.0, init_theta_deg=2.0,
        push_time_s=None, use_autopilot=True, seed=42
    )
    tr = res_track["track"].status_dict(res_track["t"][-1])
    print(f"\n[TEST 3] Autonomous Bunker Challenge Run (Recommended Gains):")
    print(f"         Score={tr['score']} | Checkpoint={tr['cp']} | Elapsed={tr['elapsed']} s | "
          f"Pylon Hits={tr['hits']} | Max|theta|={res_track['max_theta']:.2f} deg | Fallen={res_track['fallen']}")

    # 4. Test 4: Deck 1 (8 mm) vs Deck 2 (100 mm) IMU Comparison
    rp_d1 = RobotParams(imu_height_m=0.008)
    rp_d2 = RobotParams(imu_height_m=0.100)
    res_d1 = run_episode(rp_d1, best_cp, duration_s=6.0, init_theta_deg=6.0, push_time_s=2.5, push_torque_nm=0.055, seed=99)
    res_d2 = run_episode(rp_d2, best_cp, duration_s=6.0, init_theta_deg=6.0, push_time_s=2.5, push_torque_nm=0.055, seed=99)
    print(f"\n[TEST 4] IMU Height Comparison (Push Test):")
    print(f"         Deck 1 (h=8 mm, poros):  Raw Accel Err={res_d1['imu_err_rms']:.2f} deg | Madgwick Err={res_d1['madgwick_err_rms']:.2f} deg | RMS_post={res_d1['rms_post']:.2f} deg")
    print(f"         Deck 2 (h=100 mm, atas): Raw Accel Err={res_d2['imu_err_rms']:.2f} deg | Madgwick Err={res_d2['madgwick_err_rms']:.2f} deg | RMS_post={res_d2['rms_post']:.2f} deg")

    # =========================================================================
    # Plot 1: Standing Stability & Push Recovery (Config.h vs Recommended)
    # =========================================================================
    fig = plt.figure(figsize=(13.5, 8.0), dpi=200)
    fig.patch.set_facecolor("#ffffff")
    fig.suptitle(
        "SIMULASI 3D BENCHMARK #1 — STABILITAS BERDIRI (+6 DEG) & PEMULIHAN DORONGAN (t = 2.5 s)\n"
        f"Config.h (Kp={cfg_default.kp:.0f}, Ki={cfg_default.ki:.0f}, Kd={cfg_default.kd:.2f}, pbase={cfg_default.pwm_base:.0f}) "
        f"vs Rekomendasi (Kp={best_cp.kp:.0f}, Ki={best_cp.ki:.0f}, Kd={best_cp.kd:.2f}, pbase={best_cp.pwm_base:.0f}, Kt={best_cp.kt:.0f})",
        fontsize=11.2, fontweight="bold", color="#0f172a", y=0.98
    )
    gs = GridSpec(2, 2, figure=fig, hspace=0.34, wspace=0.22, left=0.07, right=0.97, top=0.87, bottom=0.08)

    ax1 = fig.add_subplot(gs[0, 0])
    ax1.plot(res_base["t"], res_base["theta"], color="#64748b", lw=1.4, label=f"Config.h (RMS={res_base['rms_post']:.2f}°)")
    ax1.plot(res_rec["t"], res_rec["theta"], color="#e04819", lw=1.8, label=f"Rekomendasi (RMS={res_rec['rms_post']:.2f}°)")
    ax1.axvline(2.5, color="#dc2626", ls="--", lw=1.1, label="Impuls Dorongan (0.055 N·m)")
    ax1.axhline(0, color="#0f172a", lw=0.7, ls=":")
    ax1.set_title("A. Respon Sudut Pitch Tubuh (deg)", fontweight="bold", fontsize=10)
    ax1.set_xlabel("Waktu (detik)")
    ax1.set_ylabel("Sudut Pitch (deg)")
    ax1.grid(True, alpha=0.25)
    ax1.legend(fontsize=8, loc="upper right")

    ax2 = fig.add_subplot(gs[0, 1])
    ax2.plot(res_rec["t"], res_rec["raw"], color="#94a3b8", lw=0.9, alpha=0.75, label="Raw Accel GY-521 (42 Hz DLPF + Noise)")
    ax2.plot(res_rec["t"], res_rec["ang"], color="#1d6fe2", lw=1.6, label="Madgwick AHRS Output")
    ax2.plot(res_rec["t"], res_rec["ref"], color="#16a34a", lw=1.3, ls="--", label="Target Auto-Trim Kt")
    ax2.set_title("B. Sensor Fusion: Raw Accel vs Madgwick AHRS", fontweight="bold", fontsize=10)
    ax2.set_xlabel("Waktu (detik)")
    ax2.set_ylabel("Sudut (deg)")
    ax2.grid(True, alpha=0.25)
    ax2.legend(fontsize=8, loc="upper right")

    ax3 = fig.add_subplot(gs[1, 0])
    ax3.plot(res_base["t"], res_base["pwmL"], color="#64748b", lw=1.0, alpha=0.7, label="Config.h PWM Kiri")
    ax3.plot(res_rec["t"], res_rec["pwmL"], color="#e04819", lw=1.2, label="Rekomendasi PWM Kiri")
    ax3.set_title("C. Sinyal Kontrol PWM Driver TB6612FNG", fontweight="bold", fontsize=10)
    ax3.set_xlabel("Waktu (detik)")
    ax3.set_ylabel("PWM (-255..+255)")
    ax3.grid(True, alpha=0.25)
    ax3.legend(fontsize=8, loc="upper right")

    ax4 = fig.add_subplot(gs[1, 1])
    ax4.plot(res_base["t"], res_base["x"], color="#64748b", lw=1.4, label=f"Config.h Drift (max {res_base['drift_pos']:.2f} m)")
    ax4.plot(res_rec["t"], res_rec["x"], color="#1d6fe2", lw=1.8, label=f"Rekomendasi Drift (max {res_rec['drift_pos']:.2f} m)")
    ax4.set_title("D. Posisi Translasi / Drift Lantai (Auto-Trim Kt)", fontweight="bold", fontsize=10)
    ax4.set_xlabel("Waktu (detik)")
    ax4.set_ylabel("Posisi X (meter)")
    ax4.grid(True, alpha=0.25)
    ax4.legend(fontsize=8, loc="best")

    plt.savefig(os.path.join(OUT_DIR, "bench_1_standing_and_push.png"), dpi=200)
    plt.close(fig)

    # =========================================================================
    # Plot 2: Bunker Challenge Autonomous Slalom (Start -> CP1 -> CP2 -> CP3)
    # =========================================================================
    fig = plt.figure(figsize=(13.5, 7.2), dpi=200)
    fig.patch.set_facecolor("#ffffff")
    fig.suptitle(
        f"SIMULASI 3D BENCHMARK #2 — UJI LINTASAN BUNKER CHALLENGE (START -> CP1 -> CP2 -> CP3)\n"
        f"Skor Akhir: {tr['score']} ({tr['cp']})  |  Waktu Tempuh: {tr['elapsed']:.2f} s  |  "
        f"Senggol Pylon: {tr['hits']}  |  Max Pitch: {res_track['max_theta']:.2f} deg",
        fontsize=11.5, fontweight="bold", color="#0f172a", y=0.98
    )
    gs2 = GridSpec(2, 1, figure=fig, height_ratios=[1.25, 1.0], hspace=0.35, left=0.07, right=0.97, top=0.86, bottom=0.09)

    axT = fig.add_subplot(gs2[0, 0])
    cx = [pt[0] for pt in BunkerTrack.CENTERLINE]
    cy = [pt[1] for pt in BunkerTrack.CENTERLINE]
    axT.plot(cx, cy, color="#94a3b8", ls="--", lw=1.3, label="Referensi Lintasan S")
    axT.plot(res_track["x"], res_track["y"], color="#e04819", lw=2.3, label="Lintasan Robot 3D")
    axT.scatter([0], [0], s=140, color="#1d6fe2", zorder=6, label="START (Skor 80)")
    for g in BunkerTrack.GATES:
        axT.plot([g["x"], g["x"]], [-g["half_w"], g["half_w"]], color=g["color"], lw=3.2)
        axT.text(g["x"], g["half_w"] + 0.08, f"{g['id']}\n({g['score']})", ha="center", va="bottom",
                 fontsize=8.2, fontweight="bold", color=g["color"])
    pxs = [py["x"] for py in BunkerTrack.PYLONS]
    pys = [py["y"] for py in BunkerTrack.PYLONS]
    axT.scatter(pxs, pys, s=90, marker="^", color="#ea580c", edgecolors="#0f172a", zorder=7, label="Pylon Slalom")
    axT.set_xlim(-0.35, 5.60)
    axT.set_ylim(-0.78, 0.85)
    axT.set_aspect("equal")
    axT.set_title("A. Trajektori Top-Down Arena Bunker Challenge (meter)", fontweight="bold", fontsize=10)
    axT.set_xlabel("Posisi X (m)")
    axT.set_ylabel("Posisi Y (m)")
    axT.grid(True, alpha=0.25)
    axT.legend(loc="lower left", fontsize=8, ncol=4)

    axK = fig.add_subplot(gs2[1, 0])
    axK.plot(res_track["t"], res_track["theta"], color="#1d6fe2", lw=1.4, label="Pitch Robot (deg)")
    axK.plot(res_track["t"], res_track["ref"], color="#16a34a", lw=1.3, ls="--", label="Target Condong Ramping (deg)")
    axK.plot(res_track["t"], res_track["v"] * 10.0, color="#c88a12", lw=1.2, label="Kecepatan Maju x10 (m/s)")
    axK.set_title("B. Telemetri Pitch, Target Drive Ramp & Kecepatan Selama Slalom S", fontweight="bold", fontsize=10)
    axK.set_xlabel("Waktu (detik)")
    axK.set_ylabel("Derajat / Kecepatan x10")
    axK.grid(True, alpha=0.25)
    axK.legend(loc="upper right", fontsize=8.2, ncol=3)

    plt.savefig(os.path.join(OUT_DIR, "bench_2_bunker_slalom.png"), dpi=200)
    plt.close(fig)

    # =========================================================================
    # Plot 3: IMU Placement Comparison (Deck 1: 8 mm vs Deck 2: 100 mm)
    # =========================================================================
    fig = plt.figure(figsize=(12.5, 5.4), dpi=200)
    fig.patch.set_facecolor("#ffffff")
    fig.suptitle(
        "SIMULASI 3D BENCHMARK #3 — EFEK POSISI GY-521 MPU-6050: DECK 1 (8 mm POROS) vs DECK 2 (100 mm ATAS)\n"
        f"Deck 1 Error Accel: {res_d1['imu_err_rms']:.2f} deg (Madgwick {res_d1['madgwick_err_rms']:.2f} deg)  |  "
        f"Deck 2 Error Accel: {res_d2['imu_err_rms']:.2f} deg (Madgwick {res_d2['madgwick_err_rms']:.2f} deg)",
        fontsize=10.8, fontweight="bold", color="#0f172a", y=0.98
    )
    gs3 = GridSpec(1, 2, figure=fig, wspace=0.22, left=0.07, right=0.97, top=0.82, bottom=0.12)

    axI1 = fig.add_subplot(gs3[0, 0])
    axI1.plot(res_d2["t"], res_d2["raw"] - res_d2["theta"], color="#94a3b8", lw=1.0, label="Deck 2 (h=100 mm): Error Raw Accel")
    axI1.plot(res_d1["t"], res_d1["raw"] - res_d1["theta"], color="#1d6fe2", lw=1.2, label="Deck 1 (h=8 mm): Error Raw Accel")
    axI1.set_title("A. Distorsi Percepatan Linear Saat Balancing", fontweight="bold", fontsize=10)
    axI1.set_xlabel("Waktu (detik)")
    axI1.set_ylabel("Error Pembacaan Raw (deg)")
    axI1.grid(True, alpha=0.25)
    axI1.legend(fontsize=8)

    axI2 = fig.add_subplot(gs3[0, 1])
    axI2.plot(res_d2["t"], res_d2["theta"], color="#94a3b8", lw=1.4, label=f"Deck 2 (RMS_post={res_d2['rms_post']:.2f}°)")
    axI2.plot(res_d1["t"], res_d1["theta"], color="#e04819", lw=1.6, label=f"Deck 1 (RMS_post={res_d1['rms_post']:.2f}°)")
    axI2.axvline(2.5, color="#dc2626", ls="--", lw=1.0)
    axI2.set_title("B. Stabilitas Sudut Setelah Dorongan (t = 2.5 s)", fontweight="bold", fontsize=10)
    axI2.set_xlabel("Waktu (detik)")
    axI2.set_ylabel("Sudut Pitch (deg)")
    axI2.grid(True, alpha=0.25)
    axI2.legend(fontsize=8)

    plt.savefig(os.path.join(OUT_DIR, "bench_3_imu_deck1_vs_deck2.png"), dpi=200)
    plt.close(fig)
    print("\nSaved 3 benchmark plots to:", OUT_DIR)


if __name__ == "__main__":
    main()
