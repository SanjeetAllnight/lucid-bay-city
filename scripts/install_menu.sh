#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
dest="$PWD/dist/Floodline"
test -x "$dest/LUCID"
entry="${XDG_DATA_HOME:-$HOME/.local/share}/applications/lucid-floodline.desktop"
mkdir -p "$(dirname "$entry")"
cat > "$entry" <<EOF
[Desktop Entry]
Version=1.0
Type=Application
Name=LUCID — Floodline
GenericName=3D flood survey game
Comment=Survey flooded city streets and compare two elevations of Canal Avenue
Exec="$dest/LUCID"
Path=$dest
Icon=$dest/icon.svg
Terminal=false
Categories=Game;Simulation;
Keywords=Flood;City;Survey;LUCID;
EOF
if command -v desktop-file-validate >/dev/null; then desktop-file-validate "$entry"; fi
