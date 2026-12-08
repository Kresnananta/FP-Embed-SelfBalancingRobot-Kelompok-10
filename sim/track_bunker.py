"""
Bunker Challenge 3D Arena & Auto-Pilot Pure-Pursuit Controller
=============================================================
Matches the Guidebook Final Project track layout:
  Start (0,0) -> Straight -> CP1 (1.40, 0) [85] -> S-Curve 1 -> CP2 (3.35, 0) [90]
  -> S-Curve 2 -> CP3 / Finish (5.20, 0) [100]
"""

import math


def _wrap_angle(a: float) -> float:
    while a > math.pi:
        a -= 2.0 * math.pi
    while a < -math.pi:
        a += 2.0 * math.pi
    return a


class BunkerTrack:
    START_POS = (0.0, 0.0)
    START_RADIUS = 0.20

    GATES = [
        {"id": "CP1", "x": 1.40, "y": 0.00, "half_w": 0.42, "score": 85, "color": "#1d6fe2"},
        {"id": "CP2", "x": 3.35, "y": 0.00, "half_w": 0.42, "score": 90, "color": "#c88a12"},
        {"id": "CP3", "x": 5.20, "y": 0.00, "half_w": 0.45, "score": 100, "color": "#e04819"},
    ]

    # Orange-white slalom pylons shaping two S-curves between CP1->CP2 and CP2->CP3
    PYLONS = [
        # S-Curve 1 (CP1 -> CP2)
        {"x": 2.05, "y": -0.10, "r": 0.045},
        {"x": 2.05, "y":  0.55, "r": 0.045},
        {"x": 2.75, "y":  0.10, "r": 0.045},
        {"x": 2.75, "y": -0.55, "r": 0.045},
        # S-Curve 2 (CP2 -> CP3)
        {"x": 4.00, "y": -0.08, "r": 0.045},
        {"x": 4.00, "y":  0.58, "r": 0.045},
        {"x": 4.65, "y":  0.08, "r": 0.045},
        {"x": 4.65, "y": -0.56, "r": 0.045},
    ]

    # Smooth reference centerline (waypoints in meters)
    CENTERLINE = [
        (0.00,  0.00),
        (0.70,  0.00),
        (1.40,  0.00),   # CP1
        (2.05,  0.22),
        (2.40,  0.00),
        (2.75, -0.22),
        (3.35,  0.00),   # CP2
        (4.00,  0.24),
        (4.32,  0.00),
        (4.65, -0.20),
        (5.20,  0.00),   # CP3 Finish
    ]

    ROBOT_RADIUS = 0.085  # Half-width of robot chassis+wheels

    def __init__(self):
        self.reset()

    def reset(self):
        self.standing_time = 0.0
        self.score = 0
        self.cp_reached = "START"
        self.passed_gates = set()
        self.hit_pylons = set()
        self.done = False
        self.finish_time = None
        self.wp_idx = 0
        self.speed_int = 0.0

    def update(self, x: float, y: float, standing: bool, sim_time: float, dt: float = 0.002):
        if standing:
            self.standing_time += dt

        # Standing upright >= 2.5 s -> qualifies for Start score 80
        if self.score < 80 and self.standing_time >= 2.5:
            self.score = 80
            self.cp_reached = "STAND (80)"

        # Check sequential checkpoint crossings
        for g in self.GATES:
            gid = g["id"]
            if gid in self.passed_gates:
                continue
            if abs(x - g["x"]) <= 0.14 and abs(y - g["y"]) <= g["half_w"]:
                self.passed_gates.add(gid)
                if g["score"] > self.score:
                    self.score = g["score"]
                    self.cp_reached = gid
                if gid == "CP3" and not self.done:
                    self.done = True
                    self.finish_time = sim_time

        # Check pylon touches
        for idx, py in enumerate(self.PYLONS):
            dist = math.hypot(x - py["x"], y - py["y"])
            if dist < (py["r"] + self.ROBOT_RADIUS):
                self.hit_pylons.add(idx)

    def compute_autopilot(self, x: float, y: float, psi: float, v: float, dt: float = 0.002):
        """
        Pure-pursuit controller with integral velocity trim returning (throttle, steer) in [-1, 1].
        Simulates a human operator holding/modulating the HP joystick through Start->CP1->CP2->CP3.
        """
        if self.done:
            throttle = max(-0.45, min(0.45, -1.2 * v))
            return throttle, 0.0

        while self.wp_idx < len(self.CENTERLINE) - 1:
            wx, wy = self.CENTERLINE[self.wp_idx]
            if math.hypot(wx - x, wy - y) < 0.22 or x > wx + 0.05:
                self.wp_idx += 1
            else:
                break

        look_idx = min(len(self.CENTERLINE) - 1, self.wp_idx)
        tx, ty = self.CENTERLINE[look_idx]

        dx = tx - x
        dy = ty - y
        dist = math.hypot(dx, dy)
        desired_psi = math.atan2(dy, dx)
        heading_err = _wrap_angle(desired_psi - psi)

        # steer > 0 turns RIGHT (-psi), heading_err > 0 means target is LEFT (+psi)
        steer = max(-0.90, min(0.90, -1.55 * heading_err))

        is_curve = x > 1.30
        target_speed = 0.28 if is_curve else 0.40
        if dist < 0.30 and look_idx == len(self.CENTERLINE) - 1:
            target_speed = 0.24
        if abs(heading_err) > 0.38:
            target_speed *= 0.68

        speed_err = target_speed - v
        self.speed_int = max(-0.6, min(0.6, self.speed_int + speed_err * dt))
        throttle = max(-0.65, min(0.90, 0.30 + 1.40 * speed_err + 0.85 * self.speed_int))
        return throttle, steer

    def status_dict(self, sim_time: float):
        return {
            "score": self.score,
            "cp": self.cp_reached,
            "elapsed": round(self.finish_time if self.done and self.finish_time is not None else sim_time, 2),
            "hits": len(self.hit_pylons),
            "done": self.done,
            "standing_time": round(self.standing_time, 2),
        }

    def to_dict(self):
        return {
            "start": {"x": self.START_POS[0], "y": self.START_POS[1], "r": self.START_RADIUS},
            "gates": self.GATES,
            "pylons": self.PYLONS,
            "centerline": self.CENTERLINE,
            "arena_bounds": {"x_min": -0.6, "x_max": 5.8, "y_min": -0.95, "y_max": 0.95},
        }
