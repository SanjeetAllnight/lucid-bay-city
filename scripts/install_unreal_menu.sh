#!/usr/bin/env bash
# Per-user shortcut to the engine installed in this workspace.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="$PWD/.tools/ue5/Engine"
bin="$engine/Binaries/Linux/UnrealEditor"
test -x "$bin"
apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$apps"
entry="$apps/lucid-unreal-editor-5.9.desktop"
cat > "$entry" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Unreal Editor 5.9
Comment=Open the Unreal Engine project browser
Icon=$engine/Source/Runtime/Launch/Resources/Linux/UnrealEngine.png
Exec="$bin" -vulkan %f
Terminal=false
Categories=Development;
StartupWMClass=UnrealEditor
DESKTOP
if command -v desktop-file-validate >/dev/null; then desktop-file-validate "$entry"; fi
preview="$apps/lucid-east-market.desktop"
play="\"$PWD/unreal.sh\" --preview"
light="\"$PWD/unreal.sh\" --light"
icon="$PWD/artwork/BayCity.svg"
if [[ -x $PWD/dist/BayCity/Release/BayCity.sh ]]; then
    play="\"$PWD/dist/BayCity/Release/BayCity.sh\""
    light="$play --light"
fi
cat > "$preview" <<DESKTOP
[Desktop Entry]
Type=Application
Name=LUCID — Bay City
Comment=Explore five districts on foot, by car or on public transport
Exec=$play
Path=$PWD
Icon=$icon
Terminal=false
Categories=Game;Simulation;
Actions=Light;Preview;Lumen;Editor;

[Desktop Action Light]
Name=Play with lighter graphics
Exec=$light

[Desktop Action Preview]
Name=Preview the development build
Exec="$PWD/unreal.sh" --preview

[Desktop Action Lumen]
Name=Lumen lighting (slower)
Exec="$PWD/unreal.sh" --lumen

[Desktop Action Editor]
Name=Edit Bay City in Unreal Engine
Exec="$PWD/unreal.sh" --editor
DESKTOP
if command -v desktop-file-validate >/dev/null; then desktop-file-validate "$preview"; fi
