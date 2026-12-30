"""Bake the two geometry states for the standalone exhibit."""
import argparse
import base64
import json
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image
import numpy as np

ROOT = Path(__file__).resolve().parents[2]


def render(directory, road, size, samples):
    out = ROOT / "src" / "lucid" / "exhibit" / "art"
    out.mkdir(exist_ok=True)
    name = "raised" if road else "natural"
    prefix = directory / name
    subprocess.run([str(directory / "bake"), str(directory / "ground.f32"),
                    str(int(road)), str(size), str(samples), str(prefix)], check=True)
    pixels = np.fromfile(prefix.with_suffix(".raw"), dtype=np.uint8).reshape(size*5//8, size, 6)
    pins = np.loadtxt(prefix.with_suffix(".txt"), max_rows=2)
    basis = np.loadtxt(prefix.with_suffix(".txt"), skiprows=2)
    # Bake premultiplied edges into a transparent background for all screen sizes.
    alpha = np.where(pixels[:,:,3] == 0, pixels[:,:,5], 255).astype(np.uint8)
    # Let the penumbra fade all the way out before the image boundary.
    w = alpha.shape[1]
    for dim in [alpha, alpha.T]:
        ramp = np.linspace(0, 1, w//17, dtype="f4")
        ramp = (ramp**2 * (3 - 2*ramp))[:, None]
        dim[:len(ramp)] = dim[:len(ramp)] * ramp
        dim[-len(ramp):] = dim[-len(ramp):] * ramp[::-1]
    rgba = np.dstack((pixels[:,:,:3], alpha))
    model = Image.fromarray(rgba).resize((size//2, size*5//16), Image.Resampling.LANCZOS)
    model.save(out / f"{name}.webp", quality=94, method=5)
    fields = pixels[:,:,3:].copy()
    fields[fields[:,:,1] == 0] = 0
    uv = Image.fromarray(fields).resize(model.size, Image.Resampling.BOX)
    uv.save(out / f"{name}-map.webp", lossless=True, method=5)
    elevation = base64.b64encode(prefix.with_suffix(".elevation").read_bytes()).decode()
    (out / f"{name}.json").write_text(json.dumps(dict(
        pins=pins.tolist(), camera=basis.tolist(), width=size, height=size*5//8, bed=elevation)))


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("--size", type=int, default=4096)
    args.add_argument("--samples", type=int, default=56)
    opts = args.parse_args()
    if opts.size < 512 or opts.size % 16 or opts.samples < 1:
        args.error("Size must be a multiple of 16 at least 512, samples must be positive")
    with TemporaryDirectory() as temp:
        directory = Path(temp)
        with np.load(ROOT / "outputs" / "without-road" / "flood_demo.npz") as data:
            terrain = data["terrain_m"]
        from lucid.terrain import make_demo_terrain

        if terrain.shape != (128, 128) or not np.allclose(
            terrain, make_demo_terrain(road=False)[2], rtol=0, atol=1e-8
        ):
            args.error("Recreate the default paired runs before rendering the relief")
        terrain.astype("f4").tofile(directory / "ground.f32")
        subprocess.run(["g++", "-std=c++17", "-O3", "-march=native", "-fopenmp",
                        str(Path(__file__).with_name("bake.cpp")), "-o", str(directory / "bake")], check=True)
        for state in (True, False):
            render(directory, state, opts.size, opts.samples)
