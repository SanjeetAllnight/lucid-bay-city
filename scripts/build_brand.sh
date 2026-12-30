#!/usr/bin/env bash
# Rasterize the original artwork for both desktop targets.
set -euo pipefail
cd "$(dirname "$0")/.."
out=unreal/Content/Splash
mkdir -p "$out"
mkdir -p unreal/Build/Windows
rsvg-convert -w 256 -h 256 artwork/BayCity.svg | magick png:- -depth 8 -define icon:auto-resize=256,128,64,48,32,24,16 unreal/Build/Windows/Application.ico
rsvg-convert -w 128 -h 128 artwork/BayCity.svg | magick png:- -depth 8 -type TrueColorAlpha "BMP:$out/Icon.bmp"
rsvg-convert artwork/BayCityLoading.svg | magick png:- -alpha off -depth 8 -type TrueColor "BMP3:$out/Splash.bmp"
