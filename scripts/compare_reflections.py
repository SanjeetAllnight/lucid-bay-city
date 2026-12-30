"""Package the 1280x720 LUCID_REFLECT_CAPTURE passes without changing exposure."""
from pathlib import Path
import argparse
import subprocess

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "unreal/Saved/ReflectionReview"
OUT = ROOT / "docs/reflections"


def frame(i, source=SOURCE):
    data = (source / f"{i:04}.bgra").read_bytes()
    if len(data) != 1280 * 720 * 4:
        raise ValueError("Capture at 1280 x 720 with the default reflection settings")
    return Image.frombytes("RGB", (1280, 720), data, "raw", "BGRX")


def panel(images, labels, crop=None):
    if crop:
        images = [im.crop(crop) for im in images]
    w, h = images[0].size
    sheet = Image.new("RGB", ((w+4)*len(images)-4, h+60), "#0d1620")
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.truetype("DejaVuSans-Bold.ttf", 23)
    for i, (im, text) in enumerate(zip(images, labels, strict=True)):
        x = i*(w+4)
        sheet.paste(im, (x, 60))
        draw.text((x+20, 30), text, font=font, anchor="lm",
                  fill="#70e4d0" if i == 1 else "#e4eaf2")
    return sheet


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--previous", type=Path, help="Frozen pre-fix raw frame directory")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    for start, name in [(0, 'intersection'), (4, 'street'), (8, 'road')]:
        images = [frame(start+i) for i in range(4)]
        ref = np.asarray(images[0], dtype=float)
        diffs = [np.abs(np.asarray(im)-ref).mean() for im in images[1:]]
        print(name, 'repeat, 0.35 and 0.65 mean absolute difference', *[round(x, 5) for x in diffs])
        if diffs[0] >= .5:
            raise RuntimeError("Repeated baseline diverged")
        panel([images[0], images[2]], ["OFF   /   Screen-space only", "ON   /   Fallback 0.35"]).save(OUT/f"{name}.png")
        if start == 0:
            crop = (270, 190, 1010, 560)
            panel([images[0], *images[2:]], ["OFF", "0.35   /   Selected", "0.65"], crop).save(OUT/"strength.png")
            if args.previous:
                panel([frame(3, args.previous), images[2]],
                      ["BEFORE   /   Original 0.65", "AFTER   /   Corrected 0.35"], crop).save(OUT/"before-after.png")
                panel([frame(3, args.previous), images[3]],
                      ["BEFORE   /   0.65", "AFTER   /   0.65"], crop).save(OUT/"equal-strength.png")

    movie(SOURCE, 12, "OFF   /   Screen-space only", "ON   /   Fallback 0.35", "intersection")
    if args.previous:
        movie(args.previous, 132, "BEFORE   /   Original 0.35", "AFTER   /   Corrected 0.35", "same-strength")


def movie(source, start, left, right, filename):
    cmd = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'rawvideo', '-pixel_format', 'rgb24',
           '-video_size', '2564x780', '-framerate', '30', '-i', '-', '-c:v', 'libx264',
           '-threads', '3', '-preset', 'fast', '-crf', '14', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(OUT/f'{filename}.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        with encoder.stdin as stream:
            for step in range(120):
                pair = panel([frame(start+step, source), frame(132+step)], [left, right])
                stream.write(pair.tobytes())
    if encoder.returncode:
        raise RuntimeError("Video encoding failed")


if __name__ == "__main__":
    main()
