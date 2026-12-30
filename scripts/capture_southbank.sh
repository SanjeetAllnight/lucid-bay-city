#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir="build/ue/southbank-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$dir"
echo "$dir"
touch "$dir/start"
LUCID_FIXED_100=1 LUCID_SOUTHBANK_REVIEW=1 LUCID_WIDTH=1280 LUCID_HEIGHT=720 ./unreal.sh >"$dir/editor.log" 2>&1
for n in {0..8}; do
    f="unreal/Saved/Screenshots/LinuxEditor/Southbank$n.png"
    [[ -s "$f" && "$f" -nt "$dir/start" ]] || { echo "Missing new capture $f" >&2; exit 1; }
    cp "$f" "$dir/"
done
if grep -Eq 'Fatal error|Error:|Failed to compile Material|Ensure condition failed' "$dir/editor.log"; then exit 1; fi
