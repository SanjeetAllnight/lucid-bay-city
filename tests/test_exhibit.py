"""Exercise the actual offline data packing without depending on ignored outputs."""
import base64
import json
import re

import numpy as np
import pytest

from lucid.exhibit import STATIONS, build, scenario
from lucid.terrain import make_demo_terrain


def write_run(folder, raised):
    folder.mkdir(exist_ok=True)
    # Preserve the exact budget but introduce an area above the threshold.
    h = np.broadcast_to(np.linspace(0, .015, 31)[:, None, None], (31, 128, 128)).astype("f4")
    if raised:
        h[:, 84, 85] *= 4
        h[:, 84, 86:89] = 0
    np.savez_compressed(
        folder / "flood_demo.npz", depth_history_m=h,
        terrain_m=make_demo_terrain(road=raised)[2], time_history_s=np.arange(0, 901, 30)
    )
    return h


def test_offline_exhibit(tmp_path):
    data = [write_run(tmp_path, True), write_run(tmp_path / "without-road", False)]
    destination = tmp_path / "index.html"
    build(tmp_path, destination)
    doc = destination.read_text()
    assert not re.search(r'(?:src|href)="https?://', doc)
    assert "/*OBSERVATIONS*/" not in doc
    payload = doc.split('id="observations">')[1].split("</script>")[0]
    states = json.loads(payload)
    assert len(states) == 2
    for state, raw in zip(states, data):
        assert len(state["frames"]) == 31
        assert len(base64.b64decode(state["bed"])) == 128**2
        assert state["frames"][-1]["volume"] == 6144
        packed = np.frombuffer(base64.b64decode(state["depth"]), "<u2").reshape(raw.shape)
        # Point inspector and pins agree, even at near-half-millimetre samples.
        np.testing.assert_array_equal((packed + 50) // 100, np.floor(raw.astype("f8")*1000 + .5))
        for i, frame in enumerate(state["frames"]):
            assert frame["pins"] == [int(packed[i][point] + 50) // 100 for point in STATIONS]
            assert frame["area"] == 25 * np.count_nonzero(raw[i] >= .03)


def test_reject_swapped_runs(tmp_path):
    write_run(tmp_path, False)
    with pytest.raises(ValueError, match="terrain"):
        scenario(tmp_path, "raised")


def test_reject_wrong_water_volume(tmp_path):
    h = write_run(tmp_path, True)
    h[-1] += .005
    np.savez_compressed(
        tmp_path / "flood_demo.npz", depth_history_m=h,
        terrain_m=make_demo_terrain()[2], time_history_s=np.arange(0, 901, 30)
    )
    with pytest.raises(ValueError, match="budget"):
        scenario(tmp_path, "raised")
