"""
Real-Time 500 Hz Physics + 1:1 Firmware Twin WebGL Server (Pure Stdlib)
=======================================================================
Serves:
  - GET  /                    -> sim/viewer_3d.html (60 FPS Three.js STL Digital Twin)
  - GET  /stl/<name>.stl      -> Actual binary .stl v2 meshes from cad/stl/
  - GET  /api/track           -> Bunker Challenge course geometry + PID presets
  - GET  /api/state           -> Live 60 Hz JSON telemetry, trail, and oscilloscope ring buffer
  - POST /api/control         -> Remote throttle/steer/autopilot/pause/sim_speed
  - POST /api/params          -> Live tuning of Kp, Ki, Kd, Kt, pwm_base, backlash, V_bat, IMU height
  - POST /api/push            -> Inject impulse push disturbance torque
  - POST /api/reset           -> Reset robot to Start (0,0) with initial tilt
"""

import argparse
import collections
import json
import math
import os
import threading
import time
import webbrowser
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

from robot_params import RobotParams, ControllerParams
from physics_3d import RobotPhysics3D
from controller import BalanceController
from track_bunker import BunkerTrack

SIM_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(SIM_DIR)
STL_DIR = os.path.join(ROOT_DIR, "cad", "stl")
HTML_PATH = os.path.join(SIM_DIR, "viewer_3d.html")

ALLOWED_STLS = {
    "side_frame_switch.stl",
    "side_frame_plain.stl",
    "deck1_imu.stl",
    "deck2_pcb.stl",
    "deck3_battery.stl",
    "wheel_spacer_ring_x2.stl",
}

PRESETS = {
    "config_h": {
        "kp": 16.0, "ki": 85.0, "kd": 0.80, "kt": 12.0,
        "pwm_base": 30.0, "target_angle": 0.0, "vmax": 185.0,
    },
    "recommended": {
        "kp": 20.0, "ki": 110.0, "kd": 0.70, "kt": 12.0,
        "pwm_base": 28.0, "target_angle": 0.0, "vmax": 185.0,
    },
}


class SimulationEngine:
    def __init__(self):
        self.lock = threading.Lock()
        self.r_params = RobotParams()
        self.c_params = ControllerParams(**PRESETS["recommended"])
        self.phys = RobotPhysics3D(self.r_params, seed=42)
        self.ctrl = BalanceController(self.c_params)
        self.track = BunkerTrack()

        self.paused = False
        self.autopilot = False
        self.sim_speed = 1.0
        self.cmd_throttle = 0.0
        self.cmd_steer = 0.0
        self.tick_count = 0

        self.history = collections.deque(maxlen=250)  # ~5 s @ 50 Hz
        self.trail = collections.deque(maxlen=400)    # 3D floor path points [x, y]
        self._last_trail_xy = (0.0, 0.0)

        self.reset(theta_deg=4.5)

    def reset(self, theta_deg: float = 4.5):
        with self.lock:
            self.phys.reset(x=0.0, y=0.0, psi=0.0, theta_deg=theta_deg)
            self.ctrl.reset(init_pitch_deg=theta_deg, skip_settle=True)
            self.track.reset()
            self.autopilot = False
            self.cmd_throttle = 0.0
            self.cmd_steer = 0.0
            self.tick_count = 0
            self.history.clear()
            self.trail.clear()
            self.trail.append([0.0, 0.0])
            self._last_trail_xy = (0.0, 0.0)

    def step_many(self, n_ticks: int):
        dt = 1.0 / self.c_params.loop_hz
        with self.lock:
            if self.paused:
                return
            for _ in range(n_ticks):
                imu = self.phys.read_imu()
                if self.autopilot:
                    th, st = self.track.compute_autopilot(
                        self.phys.state[0], self.phys.state[1], self.phys.state[2], self.phys.state[4], dt=dt
                    )
                else:
                    th, st = self.cmd_throttle, self.cmd_steer

                pwmL, pwmR = self.ctrl.step(imu, cmd_throttle=th, cmd_steer=st)
                self.phys.step(pwmL, pwmR, dt=dt)
                self.track.update(
                    self.phys.state[0], self.phys.state[1],
                    self.ctrl.standing, self.phys.sim_time, dt=dt
                )
                self.tick_count += 1

                # Record 50 Hz oscilloscope sample (every 10 ticks @ 500 Hz)
                if self.tick_count % 10 == 0:
                    self.history.append([
                        round(self.phys.sim_time, 3),
                        round(self.ctrl.last_raw_angle, 2),
                        round(self.ctrl.last_angle, 2),
                        round(self.ctrl.last_target_ref, 2),
                        int(pwmL),
                        int(pwmR),
                    ])
                    x, y = float(self.phys.state[0]), float(self.phys.state[1])
                    if math.hypot(x - self._last_trail_xy[0], y - self._last_trail_xy[1]) >= 0.035:
                        self.trail.append([round(x, 3), round(y, 3)])
                        self._last_trail_xy = (x, y)

    def get_state_dict(self):
        with self.lock:
            s = self.phys.state
            return {
                "t": round(self.phys.sim_time, 3),
                "x": round(float(s[0]), 4),
                "y": round(float(s[1]), 4),
                "psi": round(float(s[2]), 5),
                "theta": round(float(s[3]), 5),
                "theta_deg": round(math.degrees(float(s[3])), 2),
                "v": round(float(s[4]), 3),
                "omega_psi_dps": round(math.degrees(float(s[5])), 1),
                "phi_L": round(float(s[7]), 4),
                "phi_R": round(float(s[8]), 4),
                "raw_deg": round(self.ctrl.last_raw_angle, 2),
                "angle_deg": round(self.ctrl.last_angle, 2),
                "target_deg": round(self.ctrl.last_target_ref, 2),
                "pwm_L": int(self.ctrl.last_pwm_L),
                "pwm_R": int(self.ctrl.last_pwm_R),
                "standing": bool(self.ctrl.standing),
                "fallen": bool(not self.ctrl.standing),
                "paused": self.paused,
                "autopilot": self.autopilot,
                "sim_speed": self.sim_speed,
                "track": self.track.status_dict(self.phys.sim_time),
                "trail": list(self.trail),
                "history": list(self.history),
                "params": {
                    "kp": self.c_params.kp,
                    "ki": self.c_params.ki,
                    "kd": self.c_params.kd,
                    "kt": self.c_params.kt,
                    "pwm_base": self.c_params.pwm_base,
                    "target_angle": self.c_params.target_angle,
                    "vmax": self.c_params.vmax,
                    "backlash_deg": self.r_params.backlash_deg,
                    "v_bat": self.r_params.v_bat,
                    "accel_noise_g": self.r_params.accel_noise_g,
                    "imu_height_m": self.r_params.imu_height_m,
                },
            }


def run_physics_thread(engine: SimulationEngine, stop_evt: threading.Event):
    step_dt = 0.002
    next_t = time.perf_counter()
    while not stop_evt.is_set():
        now = time.perf_counter()
        speed = engine.sim_speed
        eff_dt = step_dt / max(0.25, min(2.0, speed))
        if now >= next_t:
            ticks = min(10, int((now - next_t) / eff_dt) + 1)
            engine.step_many(ticks)
            next_t += ticks * eff_dt
            if now - next_t > 0.05:
                next_t = now
        else:
            time.sleep(min(0.004, next_t - now))


def make_handler(engine: SimulationEngine):
    class SimHandler(BaseHTTPRequestHandler):
        def log_message(self, format, *args):
            return  # Keep terminal crisp and clean

        def _send_json(self, payload, status=HTTPStatus.OK):
            data = json.dumps(payload).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)

        def _read_json(self):
            length = int(self.headers.get("Content-Length", "0"))
            if length <= 0 or length > 65536:
                return {}
            raw = self.rfile.read(length)
            return json.loads(raw.decode("utf-8"))

        def do_GET(self):
            parsed = urlparse(self.path)
            path = parsed.path

            if path == "/" or path == "/index.html":
                if not os.path.isfile(HTML_PATH):
                    self.send_error(HTTPStatus.NOT_FOUND, "viewer_3d.html not found")
                    return
                with open(HTML_PATH, "rb") as f:
                    body = f.read()
                self.send_response(HTTPStatus.OK)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return

            if path.startswith("/stl/"):
                fname = os.path.basename(path[5:])
                if fname not in ALLOWED_STLS:
                    self.send_error(HTTPStatus.FORBIDDEN, "STL not whitelisted")
                    return
                fpath = os.path.join(STL_DIR, fname)
                if not os.path.isfile(fpath):
                    self.send_error(HTTPStatus.NOT_FOUND, f"{fname} missing")
                    return
                with open(fpath, "rb") as f:
                    body = f.read()
                self.send_response(HTTPStatus.OK)
                self.send_header("Content-Type", "application/octet-stream")
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "max-age=3600")
                self.end_headers()
                self.wfile.write(body)
                return

            if path == "/api/track":
                self._send_json({
                    "track": engine.track.to_dict(),
                    "presets": PRESETS,
                })
                return

            if path == "/api/state":
                self._send_json(engine.get_state_dict())
                return

            self.send_error(HTTPStatus.NOT_FOUND, "Unknown route")

        def do_POST(self):
            parsed = urlparse(self.path)
            path = parsed.path
            try:
                body = self._read_json()
            except Exception:
                self.send_error(HTTPStatus.BAD_REQUEST, "Invalid JSON")
                return

            if path == "/api/control":
                with engine.lock:
                    if "throttle" in body:
                        engine.cmd_throttle = max(-1.0, min(1.0, float(body["throttle"])))
                    if "steer" in body:
                        engine.cmd_steer = max(-1.0, min(1.0, float(body["steer"])))
                    if "autopilot" in body:
                        engine.autopilot = bool(body["autopilot"])
                    if "paused" in body:
                        engine.paused = bool(body["paused"])
                    if "sim_speed" in body:
                        engine.sim_speed = max(0.25, min(2.0, float(body["sim_speed"])))
                self._send_json({"ok": True})
                return

            if path == "/api/params":
                with engine.lock:
                    cp = engine.c_params
                    rp = engine.r_params
                    for key in ("kp", "ki", "kd", "kt", "pwm_base", "target_angle", "vmax"):
                        if key in body:
                            setattr(cp, key, float(body[key]))
                    cp.pwm_base = max(0.0, min(120.0, cp.pwm_base))
                    if "backlash_deg" in body:
                        rp.backlash_deg = max(0.0, min(5.0, float(body["backlash_deg"])))
                    if "v_bat" in body:
                        rp.v_bat = max(6.4, min(8.6, float(body["v_bat"])))
                    if "accel_noise_g" in body:
                        rp.accel_noise_g = max(0.0, min(0.15, float(body["accel_noise_g"])))
                    if "imu_height_m" in body:
                        rp.imu_height_m = max(0.0, min(0.15, float(body["imu_height_m"])))
                self._send_json({"ok": True})
                return

            if path == "/api/push":
                torque = float(body.get("torque_nm", 0.055))
                dur = float(body.get("duration_s", 0.08))
                with engine.lock:
                    engine.phys.apply_push(torque, duration_s=dur)
                self._send_json({"ok": True})
                return

            if path == "/api/reset":
                theta_deg = float(body.get("theta_deg", 4.5))
                engine.reset(theta_deg=theta_deg)
                self._send_json({"ok": True})
                return

            self.send_error(HTTPStatus.NOT_FOUND, "Unknown route")

    return SimHandler


def main():
    parser = argparse.ArgumentParser(description="3D WebGL Digital Twin Server for Self-Balancing Robot v2")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--no-browser", action="store_true")
    args = parser.parse_args()

    engine = SimulationEngine()
    stop_evt = threading.Event()
    phys_thread = threading.Thread(target=run_physics_thread, args=(engine, stop_evt), daemon=True)
    phys_thread.start()

    server = ThreadingHTTPServer(("127.0.0.1", args.port), make_handler(engine))
    url = f"http://127.0.0.1:{args.port}"
    print("=" * 78)
    print(f"SBR 3D DIGITAL TWIN RUNNING AT: {url}")
    print("Controls: WASD / Arrow Keys | Mouse Drag = Orbit | Ctrl+C to stop")
    print("=" * 78)

    if not args.no_browser:
        threading.Timer(0.6, lambda: webbrowser.open(url)).start()

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        stop_evt.set()
        server.server_close()


if __name__ == "__main__":
    main()
