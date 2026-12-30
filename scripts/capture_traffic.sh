#!/usr/bin/env bash
# Record the same street tour without the HUD or audio, using Unreal's fixed time step.
set -euo pipefail
cd "$(dirname "$0")/.."
frames=unreal/Saved/Traffic
mkdir -p "$frames" build/ue
if [[ "${1:-}" != --encode ]]; then
    LUCID_TRAFFIC_CAPTURE=1 LUCID_WIDTH=1280 LUCID_HEIGHT=720 ./unreal.sh >build/ue/traffic-reel.log 2>&1
fi
tmp=$(mktemp --suffix=.mp4 build/ue/traffic.XXXXXXXX)
trap 'rm -f "$tmp"' EXIT
for i in {0001..0660}; do
    file="$frames/$i.bgra"
    [[ $(stat -c %s "$file") == 3686400 ]]
    cat "$file"
done | ffmpeg -hide_banner -loglevel error -y -f rawvideo -pixel_format bgra -video_size 1280x720 -framerate 30 -i - \
    -an -c:v libx264 -threads 5 -crf 16 -pix_fmt yuv420p -movflags +faststart "$tmp"
[[ $(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$tmp") == 660 ]]
mv "$tmp" docs/bay-city-traffic.mp4
rm -- "$frames"/{0001..0660}.bgra
