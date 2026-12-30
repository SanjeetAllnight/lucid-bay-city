#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="${UE_ROOT:-$PWD/.tools/ue5}"
exec "$root/Engine/Build/BatchFiles/Linux/Build.sh" LUCIDEditor Linux Development -Project="$PWD/unreal/LUCID.uproject" -MaxParallelActions=3 -NoHotReloadFromIDE
