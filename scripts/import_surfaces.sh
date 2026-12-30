#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue/realism
.venv/bin/python unreal/Tools/block_prints.py
log=build/ue/realism/surfaces.log
"${UE_ROOT:-$PWD/.tools/ue5}/Engine/Binaries/Linux/UnrealEditor" "$PWD/unreal/LUCID.uproject" -NoSound -nullrhi -unattended -stdout -FullStdOutLogOutput -RefreshSurfaces -RefreshBlockPrints "-ExecutePythonScript=$PWD/unreal/Tools/build_level.py" >"$log" 2>&1
grep -F 'LUCID surface graph installed' "$log"
grep -F 'LUCID street and fixture materials installed' "$log"
