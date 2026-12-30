#!/usr/bin/env bash
# Reproducible GPU + movement smoke test. Optional LUCID_WINDOW=1 uses a real window.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue
log="$PWD/build/ue/survey-$(date +%Y%m%d-%H%M%S).log"
echo "Writing $log"
LUCID_BENCHMARK=1 ./unreal.sh "${1:---preview}" >"$log" 2>&1 || { tail -25 "$log"; exit 1; }
grep -E 'LUCID (COURT PASS|COURT FAIL|TRAFFIC|WALK|INPUT|viewport|detail|ROUTE|WEST|HARBOR|FULL)' "$log"
grep -q 'LUCID COURT PASS' "$log"
grep -q 'LUCID WALK TEST PASS mask=7' "$log"
grep -q 'LUCID TRAFFIC PASS' "$log"
if [[ "${LUCID_AUDIO:-}" == 1 ]]; then grep -q 'Audio device .* render mode: Realtime' "$log"; fi
grep -q 'LUCID INPUT PASS' "$log"
grep -q 'LUCID ROUTE .*mask=1, east=1875 north=-3250' "$log"
if [[ "${LUCID_FULL:-}" == 1 ]]; then
    grep -q 'LUCID WEST .*mask=3, east=-1905 north=4750' "$log"
    grep -q 'LUCID FULL .*mask=7, east=1395 north=12750' "$log"
fi
if grep -Eq 'Fatal error|Error:|Failed to compile Material' "$log"; then
    echo "Inspect engine errors in $log" >&2
    exit 1
fi
