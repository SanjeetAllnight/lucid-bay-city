#!/usr/bin/env bash
# Optional packaged game review. Capture over-budget frames, GPU memory and thermals.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/ue
log="$PWD/build/ue/bay-runtime.log"
if command -v nvidia-smi >/dev/null; then
    nvidia-smi --query-gpu=timestamp,memory.used,utilization.gpu,temperature.gpu,power.draw --format=csv,noheader,nounits -lms 500 >build/ue/bay-gpu.csv &
    monitor=$!
    trap 'kill "$monitor" 2>/dev/null || true' EXIT
fi
dist/BayCity/Linux/BayCity.sh -RenderOffscreen -unattended -NoScreenMessages -stdout -FullStdOutLogOutput -SurveyTest -DayReview >"$log" 2>&1
grep -E 'LUCID (CITY |DAY |FRAMES |WALK TEST|COURT PASS|TRAFFIC PASS)' "$log"
grep -q 'LUCID WALK TEST PASS' "$log"
grep -q 'LUCID TRAFFIC PASS' "$log"
grep -q 'LUCID DAY shot=11' "$log"
if grep -Eq 'Fatal error|Error:|Failed to compile Material' "$log"; then exit 1; fi
