"""Regression checks for the storm recordings shipped with the native game."""
from pathlib import Path

import numpy as np


def recordings():
    path = Path(__file__).resolve().parents[1] / "game" / "city.bin"
    return np.fromfile(path, dtype="<f4").reshape(2, 31, 128, 128)


def test_both_city_layouts_conserve_rainfall():
    depths = recordings()
    assert np.isfinite(depths).all()
    assert depths.min() >= 0
    volume = depths.sum(axis=(2, 3), dtype=np.float64) * 5**2
    expected = 640**2 * 0.060 * np.arange(31) * 30 / 3600
    for layout in volume:
        np.testing.assert_allclose(layout, expected, atol=0.002, rtol=0)


def test_city_gauge_readings_in_survey_order():
    # Godot uses +Z south, with cell centers starting at (-317.5, -317.5).
    points = np.array([[22.5, 32.5], [-22.5, -47.5], [17.5, -127.5]])
    x, z = ((points + 317.5) / 5).astype(int).T
    final_mm = recordings()[:, -1, z, x] * 1000
    np.testing.assert_array_equal(np.rint(final_mm), [[107, 13, 117], [38, 37, 37]])


def test_unreal_survey_uses_minute_twelve_from_both_recordings():
    root = Path(__file__).resolve().parents[1]
    path = root / "unreal" / "Content" / "Survey" / "depths.bin"
    history = np.fromfile(path, dtype="<f4").reshape(2, 31, 128, 128)
    np.testing.assert_array_equal(history, recordings())
    snapshot = history[:, 24]
    np.testing.assert_array_equal(np.rint(snapshot[:, 70, 68] * 1000), [83, 30])


def test_rain_shelter_at_moss_coffee_and_west_station():
    path = Path(__file__).resolve().parents[1] / "unreal/Content/Survey/shelters.bin"
    bounds = np.fromfile(path, dtype="<f4").reshape(-1, 5)

    def sheltered(x, y, height):
        return np.any((bounds[:, 0] <= x) & (x <= bounds[:, 2]) &
                      (bounds[:, 1] <= y) & (y <= bounds[:, 3]) & (height < bounds[:, 4]))

    assert sheltered(-4997, 1180, 175)
    assert not sheltered(-4997, 1000, 175)
    assert not sheltered(-4997, 1180, 415)
    assert sheltered(5100, 0, 570)
    assert not sheltered(4640, 0, 175)
