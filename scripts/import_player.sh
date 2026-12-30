#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue/avatar
flags=()
if [[ ${1:-} == --material ]]; then
    flags+=(-OnlyPlayerMaterial)
elif [[ ${1:-} != --fbx ]]; then
    ./blender.sh -b --factory-startup --python-exit-code 2 -P unreal/Tools/Player/model.py
fi
log=build/ue/avatar/import.log
"${UE_ROOT:-$PWD/.tools/ue5}/Engine/Binaries/Linux/UnrealEditor" "$PWD/unreal/LUCID.uproject" -NoSound -NoSplash -NoSourceControl -NoLiveCoding -nullrhi -unattended -stdout -FullStdOutLogOutput "${flags[@]}" "-ExecutePythonScript=$PWD/unreal/Tools/Player/import_player.py" >"$log" 2>&1
grep -F 'SURVEYOR complete' "$log"
