#!/usr/bin/env bash
# Rasterize the original vector artwork into Unreal's Linux startup formats.
set -euo pipefail
cd "$(dirname "$0")/.."
out=unreal/Content/Splash
mkdir -p "$out"
rsvg-convert -w 128 -h 128 artwork/BayCity.svg | magick png:- -depth 8 -type TrueColorAlpha "BMP:$out/Icon.bmp"
rsvg-convert artwork/BayCityLoading.svg | magick png:- -alpha off -depth 8 -type TrueColor "BMP3:$out/Splash.bmp"
