"""Synthetic terrain utilities used by the first LUCID experiment."""
from __future__ import annotations

import numpy as np


def make_demo_terrain(
    nx: int = 128,
    ny: int = 128,
    dx: float = 5.0,
    dy: float = 5.0,
    *, road: bool = True,
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Return cell-centre x/y coordinates and a synthetic terrain heightfield.

    The terrain has a gentle regional slope, a shallow depression, and a raised
    north/south road embankment with a low crossing near the centre.
    Heights are in metres; x/y are local Cartesian metres.
    """
    if nx < 8 or ny < 8:
        raise ValueError("nx and ny must both be at least 8")
    if dx <= 0 or dy <= 0:
        raise ValueError("dx and dy must be positive")

    x1 = (np.arange(nx, dtype=np.float64) + 0.5 - nx / 2.0) * dx
    y1 = (np.arange(ny, dtype=np.float64) + 0.5 - ny / 2.0) * dy
    x, y = np.meshgrid(x1, y1)

    regional_slope = 0.0025 * x + 0.0012 * y
    depression = -0.30 * np.exp(-(((x + 110.0) / 75.0) ** 2 + ((y + 75.0) / 90.0) ** 2))

    # A raised road embankment runs north/south. A low crossing remains near y=0.
    road_ridge = 0.55 * np.exp(-((x - 85.0) / 9.0) ** 2) * (
        1.0 - np.exp(-((y / 24.0) ** 2))
    )

    z = 12.0 + regional_slope + depression + (road_ridge if road else 0)
    return x, y, z.astype(np.float64, copy=False)
