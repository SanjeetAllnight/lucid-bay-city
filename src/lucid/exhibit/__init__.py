"""Package the LUCID exhibit with its measurements, art and local fonts."""
import base64
import json
from pathlib import Path

import numpy as np

SOURCE = Path(__file__).resolve().parent
STATIONS = [(84, 76), (84, 85)]  # Downhill, uphill. Row north, column east.


def encode(blob):
    return base64.b64encode(blob).decode("ascii")


def scenario(path, name):
    """Check the observations before associating them with the fixed model."""
    from lucid.terrain import make_demo_terrain

    with np.load(path / "flood_demo.npz") as data:
        depths = data["depth_history_m"]
        expected = make_demo_terrain(road=name == "raised")[2]
        if depths.shape != (31, 128, 128) or data["terrain_m"].shape != expected.shape:
            raise ValueError("Exhibit requires 31 measurements on a 128 by 128 grid")
        if not np.allclose(data["terrain_m"], expected, rtol=0, atol=1e-8):
            raise ValueError(f"Unexpected terrain for {name}")
        if not np.array_equal(data["time_history_s"], np.arange(0, 901, 30)):
            raise ValueError("Exhibit expects 30 second observations over 15 minutes")
        if not np.isfinite(depths).all() or depths.min() < 0 or depths.max() > 0.17:
            raise ValueError("Depths outside the exhibit scale")
        volumes = depths.sum(axis=(1, 2), dtype=np.float64) * 25
        if not np.allclose(volumes, np.linspace(0, 6144, 31), atol=.001, rtol=0):
            raise ValueError("Inconsistent closed storm water budget")
    art = SOURCE / "art"
    state = json.loads((art / f"{name}.json").read_text())
    state["frames"] = [
        dict(volume=round(volume), area=int(np.count_nonzero(h >= .030)) * 25,
             pins=[int(float(h[pt])*1000 + 0.5) for pt in STATIONS])
        for volume, h in zip(volumes, depths)
    ]
    # Full precision for reported statistics above. For display only, pack
    # each cell in hundredths of a millimetre. Truncation (not rounding)
    # preserves the half-millimetre threshold for the inspector's Math.round.
    # Double precision avoids shifting a float32 sample over that threshold.
    state["depth"] = encode((depths.astype("f8") * 100000).astype("<u2").tobytes())
    state["model"] = encode((art / f"{name}.webp").read_bytes())
    state["field"] = encode((art / f"{name}-map.webp").read_bytes())
    return state


def build(folder, destination):
    states = [scenario(folder, "raised"), scenario(folder / "without-road", "natural")]
    html = (SOURCE / "page.html").read_text()
    html = html.replace("/*STYLES*/", (SOURCE / "style.css").read_text())
    html = html.replace("/*SCRIPT*/", (SOURCE / "viewer.js").read_text())
    for face, license in (("inter", "Inter"), ("plex", "Plex")):
        fonts = SOURCE / "fonts"
        html = html.replace(f"@{face}@", encode((fonts / f"{face}.woff2").read_bytes()))
        html = html.replace(f"@{face}-license@", (fonts / f"{license}-LICENSE").read_text())
    html = html.replace("/*OBSERVATIONS*/", json.dumps(states, separators=(",", ":")))
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(html, encoding="utf-8")
    print(f"Exhibit ready at {destination} ({destination.stat().st_size / 1e6:.1f} MB)")
