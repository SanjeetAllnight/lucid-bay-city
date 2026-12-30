"""A small, first-order 2D shallow-water reference solver.

This is a research/learning baseline, not a certified hydraulic model.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import TypedDict

import numpy as np

GRAVITY = 9.81



@dataclass(frozen=True)
class HydroConfig:
    dx: float
    dy: float
    duration_s: float
    rainfall_m_s: float
    manning_n: float = 0.035
    cfl: float = 0.35
    max_dt_s: float = 0.5
    dry_depth_m: float = 1.0e-5

    def validate(self) -> None:
        if not all(np.isfinite(value) for value in vars(self).values()):
            raise ValueError("configuration values must be finite")
        if self.dx <= 0 or self.dy <= 0:
            raise ValueError("dx and dy must be positive")
        if self.duration_s < 0:
            raise ValueError("duration_s cannot be negative")
        if self.rainfall_m_s < 0:
            raise ValueError("rainfall_m_s cannot be negative")
        if self.manning_n < 0:
            raise ValueError("manning_n cannot be negative")
        if not 0 < self.cfl <= 0.5:
            raise ValueError("cfl must be in (0, 0.5]")
        if self.max_dt_s <= 0:
            raise ValueError("max_dt_s must be positive")
        if self.dry_depth_m <= 0:
            raise ValueError("dry_depth_m must be positive")


class FloodResult(TypedDict):
    depth_m: np.ndarray
    momentum_x: np.ndarray
    momentum_y: np.ndarray
    velocity_x_m_s: np.ndarray
    velocity_y_m_s: np.ndarray
    time_history_s: np.ndarray
    depth_history_m: np.ndarray
    steps: int
    simulated_time_s: float
    initial_volume_m3: float
    final_volume_m3: float
    expected_volume_m3: float
    mass_budget_error_m3: float
    minimum_depth_m: float
    min_dt_s: float
    max_dt_s: float
    rainfall_volume_m3: float
    repaired_volume_m3: float
    warnings: list[str]


def _primitive(h, hu, hv, threshold):
    safe = np.maximum(h, threshold)
    return (np.where(h >= threshold, hu / safe, 0),
            np.where(h >= threshold, hv / safe, 0),
            np.sqrt(GRAVITY * h))


def _physical(h, normal, tangent):
    q = h * normal
    return np.stack((q, q * normal + 0.5 * GRAVITY * h**2, q * tangent))


def _reflect(z, h, normal, tangent):
    fields = np.pad(np.stack((z, h, normal, tangent)),
                    ((0, 0), (0, 0), (1, 1)), mode="edge")
    fields[2, :, [0, -1]] *= -1
    return fields


def _divergence(z, h, normal, tangent, spacing):
    """Face differences along columns. Transpose inputs for the y sweep."""
    fields = _reflect(z, h, normal, tangent)
    zl, hl, ul, vl = fields[:, :, :-1]
    zr, hr, ur, vr = fields[:, :, 1:]
    left = np.maximum(0, hl - np.maximum(zr - zl, 0))
    right = np.maximum(0, hr - np.maximum(zl - zr, 0))
    speed = np.maximum(abs(ul) + np.sqrt(GRAVITY * left),
                       abs(ur) + np.sqrt(GRAVITY * right))
    jump = np.stack((right - left, right * ur - left * ul, right * vr - left * vl))
    flux = 0.5 * (_physical(left, ul, vl) + _physical(right, ur, vr) - speed * jump)
    diff = np.diff(flux, axis=2)
    # Cell pressure cancels between its two faces in the bed correction.
    diff[1] += 0.5 * GRAVITY * (right[:, :-1]**2 - left[:, 1:]**2)
    return diff / spacing


def _advance(z, h, hu, hv, u, v, dt, cfg):
    mass_x, xx, xy = _divergence(z, h, u, v, cfg.dx)
    mass_y, yy, yx = _divergence(z.T, h.T, v.T, u.T, cfg.dy)
    return (h - dt * (mass_x + mass_y.T) + dt * cfg.rainfall_m_s,
            hu - dt * (xx + yx.T), hv - dt * (xy + yy.T))


def _friction(h, hu, hv, dt, cfg):
    safe = np.maximum(h, cfg.dry_depth_m)
    drag = GRAVITY * cfg.manning_n**2 * np.hypot(hu, hv) / safe**(7/3)
    factor = np.where(h >= cfg.dry_depth_m, 1 / (1 + dt * drag), 0)
    return hu * factor, hv * factor


def _timestep(u, v, c, cfg, remaining):
    rate = np.max(abs(u) + c) / cfg.dx + np.max(abs(v) + c) / cfg.dy
    return min(remaining, cfg.max_dt_s, cfg.cfl / rate if rate else np.inf)


def simulate_flood(
    terrain_m: np.ndarray,
    config: HydroConfig,
    *,
    initial_depth_m: np.ndarray | None = None,
    save_interval_s: float = 60.0,
) -> FloodResult:
    """Simulate rainfall-driven flow over a heightfield.

    Returns final depth/momenta, sampled depth history, and diagnostics.
    The domain is closed by reflective boundaries.
    """
    config.validate()
    z = np.asarray(terrain_m, dtype=np.float64)
    if z.ndim != 2 or min(z.shape) < 3:
        raise ValueError("terrain_m must be a 2D array at least 3x3")
    if not np.all(np.isfinite(z)):
        raise ValueError("terrain_m contains non-finite values")

    h = np.zeros_like(z) if initial_depth_m is None else np.asarray(initial_depth_m, dtype=np.float64).copy()
    if h.shape != z.shape:
        raise ValueError("initial_depth_m must have the same shape as terrain_m")
    if np.any(h < 0) or not np.all(np.isfinite(h)):
        raise ValueError("initial_depth_m must contain finite non-negative values")

    hu = np.zeros_like(h)
    hv = np.zeros_like(h)
    if not np.isfinite(save_interval_s) or save_interval_s < 0:
        raise ValueError("save interval must be finite and nonnegative")
    repaired = 0.0
    min_dt, max_dt = np.inf, 0.0

    cell_area = config.dx * config.dy
    initial_volume = float(np.sum(h) * cell_area)
    sampled_times = [0.0]
    depth_history = [h.astype(np.float32, copy=True)]
    next_save = max(save_interval_s, 0.0)
    time_s = 0.0
    steps = 0
    min_depth_seen = float(np.min(h))

    while time_s < config.duration_s:
        u, v, c = _primitive(h, hu, hv, config.dry_depth_m)
        target = min(config.duration_s, next_save) if save_interval_s else config.duration_s
        dt = float(_timestep(u, v, c, config, target - time_s))
        if not np.isfinite(dt) or time_s + dt <= time_s:
            raise RuntimeError("time step cannot advance clock")
        min_dt, max_dt = min(min_dt, dt), max(max_dt, dt)
        h, hu, hv = _advance(z, h, hu, hv, u, v, dt, config)
        if np.min(h) < -1e-12:
            raise FloatingPointError("negative depth beyond roundoff")
        repaired -= float(np.sum(h[h < 0])) * cell_area
        np.maximum(h, 0, out=h)
        hu, hv = _friction(h, hu, hv, dt, config)
        if not all(np.isfinite(field).all() for field in (h, hu, hv)):
            raise FloatingPointError("non-finite flood state")
        time_s = target if dt == target - time_s else time_s + dt
        steps += 1
        min_depth_seen = min(min_depth_seen, float(np.min(h)))

        if save_interval_s > 0 and (time_s >= next_save or time_s >= config.duration_s):
            sampled_times.append(time_s)
            depth_history.append(h.astype(np.float32, copy=True))
            next_save += save_interval_s

        if steps > 10_000_000:
            raise RuntimeError("step limit exceeded")

    final_volume = float(np.sum(h) * cell_area)
    expected_volume = initial_volume + config.rainfall_m_s * config.duration_s * z.size * cell_area
    mass_error = final_volume - expected_volume

    u, v, _ = _primitive(h, hu, hv, config.dry_depth_m)
    return {
        "depth_m": h,
        "momentum_x": hu,
        "momentum_y": hv,
        "velocity_x_m_s": u,
        "velocity_y_m_s": v,
        "time_history_s": np.asarray(sampled_times, dtype=np.float64),
        "depth_history_m": np.stack(depth_history),
        "steps": steps,
        "min_dt_s": min_dt if steps else 0.0,
        "max_dt_s": max_dt,
        "rainfall_volume_m3": expected_volume - initial_volume,
        "repaired_volume_m3": repaired,
        "warnings": ["Roundoff depth repair applied"] if repaired else [],
        "simulated_time_s": time_s,
        "initial_volume_m3": initial_volume,
        "final_volume_m3": final_volume,
        "expected_volume_m3": expected_volume,
        "mass_budget_error_m3": mass_error,
        "minimum_depth_m": min_depth_seen,
    }
