#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue/skies
log=build/ue/skies/import.log
"${UE_ROOT:-$PWD/.tools/ue5}/Engine/Binaries/Linux/UnrealEditor" "$PWD/unreal/LUCID.uproject" -NoSound -nullrhi -unattended -stdout -FullStdOutLogOutput "-ExecutePythonScript=$PWD/unreal/Tools/sky.py" >"$log" 2>&1
grep -F 'LUCID sky material installed' "$log"
