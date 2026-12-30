#!/usr/bin/env bash
# The executable and content folders must travel together with this launcher.
set -euo pipefail
cd "$(dirname "$0")"
if [[ -f /usr/share/vulkan/icd.d/nvidia_icd.json ]] && command -v nvidia-smi >/dev/null && nvidia-smi -L >/dev/null 2>&1; then
    export VK_DRIVER_FILES=/usr/share/vulkan/icd.d/nvidia_icd.json
fi
source ./laptop.sh
profile=("-StreetScale=$street_budget" -AdaptiveDetail)
case "${1:-}" in
    --light) shift; profile=("-StreetScale=$light_budget" -BayLight); settings+=",r.ShadowQuality 0,r.SSR.Quality 1";;
    --quality) shift; profile=(-FixedHighDetail); settings+=",r.ScreenPercentage 100";;
esac
if [[ ${profile[0]} != -FixedHighDetail ]]; then settings+=",$street_settings"; fi
exec ./LUCID.sh -vulkan -NoSplash -windowed -ResX="${LUCID_WIDTH:-1920}" -ResY="${LUCID_HEIGHT:-1080}" "-ExecCmds=$settings" "${profile[@]}" "$@"
