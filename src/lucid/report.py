"""Export numerical results and a self-contained scenario viewer."""
import base64
import json
import subprocess
from dataclasses import asdict
from datetime import datetime, timezone
from hashlib import sha256
from pathlib import Path
from uuid import uuid4

import numpy as np

from lucid import __version__


def save_run(folder, config, terrain, result, road, interval, plot):
    folder.mkdir(parents=True, exist_ok=True)
    files = [folder / "flood_demo.npz"]
    np.savez_compressed(files[0], terrain_m=terrain,
                        **{k: v for k, v in result.items() if k != "warnings"})
    if plot:
        from matplotlib.figure import Figure
        fig = Figure(figsize=(7, 6), layout="constrained")
        ax = fig.subplots()
        im = ax.imshow(result["depth_m"] * 1000, origin="lower", cmap="ocean", vmin=0)
        ax.contour(terrain, 15, colors="white", linewidths=0.35, alpha=0.4)
        ax.set(title="LUCID  /  " + ("Raised road" if road else "Road removed"),
               xlabel="Column", ylabel="Row")
        fig.colorbar(im, ax=ax, label="Final water depth (mm)")
        files.append(folder / "flood_depth.png")
        fig.savefig(files[-1], dpi=150)
    try:
        commit = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True,
                                         cwd=Path(__file__).parent, stderr=subprocess.DEVNULL).strip()
    except (OSError, subprocess.CalledProcessError):
        commit = None
    manifest = dict(run_id=uuid4().hex, timestamp=datetime.now(timezone.utc).isoformat(),
                    version=__version__, commit=commit, numpy=np.__version__,
                    config=asdict(config), shape=terrain.shape, road=road,
                    initial="dry", boundary="reflective", save_interval_s=interval,
                    diagnostics={k: v for k, v in result.items() if not isinstance(v, np.ndarray)},
                    peak_final_depth_m=float(result["depth_m"].max()),
                    sha256={p.name: sha256(p.read_bytes()).hexdigest() for p in files})
    (folder / "manifest.json").write_text(json.dumps(manifest, indent=2, allow_nan=False))
    print(f"{folder} | maximum final depth {result['depth_m'].max()*1000:.2f} mm"
          f" | volume {result['final_volume_m3']:.2f} m³"
          f" | residual {result['mass_budget_error_m3']:.3g} m³", result["warnings"] or "")


def compare(folder, config, beds, runs):
    from matplotlib.figure import Figure
    from matplotlib.colors import LinearSegmentedColormap, PowerNorm
    from io import BytesIO

    colors = ["#101f28", "#115276", "#11a8bd", "#89efcd", "#ffe186"]
    cmap = LinearSegmentedColormap.from_list("depth", colors)
    limit = max(float(r["depth_history_m"].max()) * 1000 for r in runs) or 1
    data = []
    for bed, run in zip(beds, runs):
        fig = Figure(figsize=(5, 5), dpi=110)
        ax = fig.add_axes((0, 0, 1, 1))
        ax.set_axis_off()
        im = ax.imshow(bed, origin="lower", cmap=cmap, norm=PowerNorm(0.5, vmin=0, vmax=limit),
                       interpolation="bilinear", aspect="auto")
        ax.contour(bed, levels=np.arange(bed.min(), bed.max(), 0.08),
                   colors="white", linewidths=0.45, alpha=0.22)
        frames = []
        for depth in run["depth_history_m"]:
            im.set_data(depth * 1000)
            buf = BytesIO()
            fig.savefig(buf, format="png")
            frames.append([base64.b64encode(buf.getvalue()).decode(),
                           round(float(depth.max())*1000, 1),
                           int((depth >= 0.03).sum()) * config.dx * config.dy])
        data.append(frames)
    template = Path(__file__).with_name("viewer.html").read_text()
    payload = dict(frames=data, times=runs[0]["time_history_s"].tolist(),
                   limit=limit, rain=config.rainfall_m_s*3600000,
                   width=beds[0].shape[1]*config.dx, height=beds[0].shape[0]*config.dy)
    (folder / "compare.html").write_text(template.replace("DATA_HERE", json.dumps(payload)))
