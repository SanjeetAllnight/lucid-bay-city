import numpy as np

from lucid.hydro import HydroConfig, simulate_flood
from lucid.terrain import make_demo_terrain


def test_flat_bed_rainfall_budget_is_conserved():
    nx, ny = 24, 20
    dx = dy = 4.0
    rain = 2.0e-4
    duration = 10.0
    terrain = np.zeros((ny, nx), dtype=np.float64)
    result = simulate_flood(
        terrain,
        HydroConfig(dx=dx, dy=dy, duration_s=duration, rainfall_m_s=rain, manning_n=0.0),
        save_interval_s=2.0,
    )
    expected = rain * duration * nx * ny * dx * dy
    assert abs(result["final_volume_m3"] - expected) < 1.0e-8
    assert np.min(result["depth_m"]) >= 0.0


def test_sloped_demo_remains_finite_and_nonnegative():
    _, _, terrain = make_demo_terrain(nx=32, ny=32, dx=5.0, dy=5.0)
    result = simulate_flood(
        terrain,
        HydroConfig(dx=5.0, dy=5.0, duration_s=30.0, rainfall_m_s=1.0e-5),
        initial_depth_m=np.full_like(terrain, 0.005),
        save_interval_s=10.0,
    )
    assert np.all(np.isfinite(result["depth_m"]))
    assert np.all(np.isfinite(result["velocity_x_m_s"]))
    assert np.min(result["depth_m"]) >= 0.0
    assert result["steps"] > 0


def test_zero_duration_preserves_initial_water():
    terrain = np.zeros((8, 8), dtype=np.float64)
    initial = np.full((8, 8), 0.12, dtype=np.float64)
    result = simulate_flood(
        terrain,
        HydroConfig(dx=1.0, dy=1.0, duration_s=0.0, rainfall_m_s=0.1),
        initial_depth_m=initial,
    )
    assert np.allclose(result["depth_m"], initial)
    assert result["steps"] == 0


import pytest


@pytest.mark.parametrize("level", [0.6, 1.2])
def test_lake_at_rest(level):
    bed = np.linspace(0, 1, 100).reshape(10, 10)
    water = np.maximum(0, level - bed)
    result = simulate_flood(bed, HydroConfig(1, 1, 1, 0), initial_depth_m=water)
    for key in ("momentum_x", "momentum_y"):
        np.testing.assert_allclose(result[key], 0, atol=1e-13)
    np.testing.assert_allclose(result["depth_m"], water, atol=1e-13, rtol=0)


def test_dam_break_and_sampling():
    bed = np.zeros((12, 32))
    water = bed.copy()
    water[:, :12] = 1
    cfg = HydroConfig(2, 3, 5, 0)
    result = simulate_flood(bed, cfg, initial_depth_m=water, save_interval_s=1.25)
    assert result["depth_m"][:, 12:].sum() > 0
    assert abs(result["mass_budget_error_m3"]) < 1e-9
    assert result["repaired_volume_m3"] == 0
    assert result["minimum_depth_m"] >= 0
    np.testing.assert_allclose(result["time_history_s"], np.arange(5)*1.25)
    repeat = simulate_flood(bed, cfg, initial_depth_m=water, save_interval_s=1.25)
    np.testing.assert_array_equal(result["depth_m"], repeat["depth_m"])


@pytest.mark.parametrize("rain", [-1, np.nan, np.inf])
def test_invalid_rain(rain):
    with pytest.raises(ValueError):
        simulate_flood(np.zeros((4, 4)), HydroConfig(1, 1, 1, rain))


def test_bad_state():
    with pytest.raises(ValueError):
        simulate_flood(np.zeros((4, 4)), HydroConfig(1, 1, 1, 0),
                       initial_depth_m=np.full((4, 4), np.nan))
