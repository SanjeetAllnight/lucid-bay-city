#!/usr/bin/env bash
# Reimport the current play-time fleet without rebuilding the city or level.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_EDITOR:-${UE_ROOT:-.tools/ue5}/Engine/Binaries/Linux/UnrealEditor}"
mkdir -p build/ue
import_fleet_part() {
    local mode=$1 logfile=$2 stamp=$3
    "$engine" "$PWD/unreal/LUCID.uproject" -NoSound -NoSplash -NoSourceControl -NoLiveCoding -NoStartupMovies -nullrhi -unattended -stdout -FullStdOutLogOutput "-$mode" "-ExecutePythonScript=$PWD/unreal/Tools/build_level.py" >"$logfile" 2>&1
    grep -F "$stamp" "$logfile"
}
if [[ ${1:-} != --materials ]]; then
    .venv/bin/python unreal/Tools/district_fleet.py
    .venv/bin/python unreal/Tools/check_fleet.py
    .venv/bin/python unreal/Tools/access.py
fi
import_fleet_part FleetFinish build/ue/fleet-finish.log 'District finish saved'
import_fleet_part RefreshRoadPair build/ue/fleet-road.log 'Road pair material saved'
if [[ ${1:-} != --materials ]]; then
    import_fleet_part AccessMeshes build/ue/access.log 'Access ready'
    test "$(grep -cF 'Access ready /Game/DistrictFleet/' build/ue/access.log)" -eq 27
    import_fleet_part DistrictFleet build/ue/district-fleet.log 'Fleet ready'
    test "$(grep -cF 'Fleet ready /Game/DistrictFleet/' build/ue/district-fleet.log)" -eq 14
fi
