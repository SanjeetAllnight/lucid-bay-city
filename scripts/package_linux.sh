#!/usr/bin/env bash
# Local, system-matched native build using the engine installed in .tools.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD/.tools/arch/usr"
dest="$PWD/dist/Floodline"
mkdir -p "$dest/lib" "$dest/licenses"
./play.sh --headless --import
./play.sh --headless --script "$PWD/scripts/pack_game.gd" -- "$dest/LUCID.pck"
cp "$root/bin/godot" "$dest/LUCID"
patchelf --set-rpath '$ORIGIN/lib' "$dest/LUCID"
cp -L "$root"/lib/{libembree4.so.4,libminiupnpc.so.21,libopenxr_loader.so.1} "$dest/lib"
cp game/*LICENSE LICENSE "$dest/licenses/"
cp "$root/share/licenses/godot/LICENSE" "$dest/licenses/Godot"
cp "$root/share/licenses/miniupnpc/LICENSE" "$dest/licenses/MiniUPnP"
cp "$root/share/doc/embree4/LICENSE.txt" "$dest/licenses/Embree"
cp "$root/share/doc/openxr/LICENSE" "$dest/licenses/OpenXR"
cp game/icon.svg "$dest/"
echo "Native build at $dest/LUCID"
