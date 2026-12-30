#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue/weather
log=build/ue/weather/import.log
"${UE_ROOT:-$PWD/.tools/ue5}/Engine/Binaries/Linux/UnrealEditor" "$PWD/unreal/LUCID.uproject" -NoSound -nullrhi -unattended -stdout -FullStdOutLogOutput -StreetRain "-ExecutePythonScript=$PWD/unreal/Tools/build_level.py" >"$log" 2>&1
grep -F 'LUCID street weather saved' "$log"
