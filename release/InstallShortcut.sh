#!/usr/bin/env bash
# Optional, per-player application-menu entry. No system files are touched.
set -euo pipefail
cd -- "$(dirname -- "$(readlink -f -- "$0")")"
apps=${XDG_DATA_HOME:-"$HOME/.local/share"}/applications
dest="$apps/lucid-bay-city.desktop"
if [[ ${1:-} == --remove ]]; then
    if [[ -f $dest ]] && grep -Fxq 'X-Lucid-BayCity=true' "$dest"; then
        rm -- "$dest"
        printf '%s\n' 'Removed the Bay City shortcut. Your game and saves are unchanged.'
    fi
    exit 0
fi
if (($#)); then echo 'Usage: ./InstallShortcut.sh [--remove]' >&2; exit 2; fi
[[ -f BayCity.sh && -f BayCity.svg ]] || { echo 'Keep this script beside BayCity.sh and BayCity.svg.' >&2; exit 1; }
if [[ -e $dest ]] && ! grep -Fxq 'X-Lucid-BayCity=true' "$dest"; then
    echo "There is already a different shortcut at $dest." >&2
    exit 1
fi
if [[ $PWD == *$'\n'* || $PWD == *$'\r'* || $PWD == *$'\t'* ]]; then
    echo "Move the game to a path without tabs or line breaks and try again." >&2
    exit 1
fi
[[ -x BayCity.sh ]] || chmod u+x BayCity.sh
mkdir -p "$apps"
temp=$(mktemp "$apps/.lucid-XXXXXXXX")
trap 'rm -f -- "$temp"' EXIT
# Exec is quoted twice by the desktop entry format. Icon is a plain path.
exe=$(printf '%s/BayCity.sh' "$PWD" | sed 's/\\/\\\\\\\\/g;s/["$`]/\\\\&/g;s/%/%%/g')
icon=$(printf '%s/BayCity.svg' "$PWD" | sed 's/\\/\\\\/g')
cat > "$temp" <<DESKTOP
[Desktop Entry]
Type=Application
Name=LUCID — Bay City
Comment=Explore the streets of Bay City
Icon=$icon
Exec="$exe"
Terminal=false
Categories=Game;Simulation;
Actions=Light;Window;
X-Lucid-BayCity=true

[Desktop Action Light]
Name=Play with lighter graphics
Exec="$exe" --light

[Desktop Action Window]
Name=Play in a window
Exec="$exe" --windowed
DESKTOP
chmod 644 "$temp"
mv -- "$temp" "$dest"
echo "Installed LUCID — Bay City in the application menu."
echo "Run this script again if you move the game folder."
