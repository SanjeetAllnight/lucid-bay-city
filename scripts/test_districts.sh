#!/usr/bin/env bash
# Run from a visible desktop session, without other demanding GPU work.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/ue/city-$(date +%Y%m%d-%H%M%S)
mkdir -p "$out"
echo "District measurements in $out"
export LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_CITY_BASELINE=1
unset LUCID_BENCHMARK LUCID_DISTRICT_TOUR
for mode in fixed adaptive; do
    export LUCID_FIXED_100=0
    if [[ $mode == fixed ]]; then export LUCID_FIXED_100=1; fi
    log="$out/$mode.log"
    nvidia-smi --query-gpu=memory.used,temperature.gpu,utilization.gpu --format=csv,noheader,nounits -lms 250 >"$out/$mode.csv" &
    sampler=$!
    trap 'kill "$sampler" 2>/dev/null || true' EXIT
    sleep 2
    timeout 240 ./unreal.sh >"$log" 2>&1 || { tail -25 "$log"; exit 1; }
    kill "$sampler" || true
    wait "$sampler" || true
    trap - EXIT
    grep -E 'LUCID (GEOMETRY|BASELINE)' "$log"
    if grep -Eq 'Fatal error|Error:|Failed to compile Material|Ensure condition failed' "$log"; then exit 1; fi
    grep -q 'Audio device .* render mode: Realtime' "$log"
    grep -q 'LUCID TRAFFIC PASS' "$log"
    sleep 2
done
python scripts/district_report.py "$out"
