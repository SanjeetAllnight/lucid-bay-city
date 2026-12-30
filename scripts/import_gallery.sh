#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue/services
log=build/ue/services/gallery-import.log
"${UE_ROOT:-$PWD/.tools/ue5}/Engine/Binaries/Linux/UnrealEditor" "$PWD/unreal/LUCID.uproject" \
    -NoSound -nullrhi -unattended -stdout -FullStdOutLogOutput \
    "-ExecutePythonScript=$PWD/unreal/Tools/gallery_print.py" > "$log" 2>&1
grep -F 'LUCID Gallery paper installed' "$log"
