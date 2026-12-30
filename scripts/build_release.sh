#!/usr/bin/env bash
# Assemble just the shipping targets and their runtime data in a clean folder.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$PWD/.tools/ue5}/Engine"
project="$PWD/unreal/LUCID.uproject"
folder="$PWD/build/ue/release"
mkdir -p "$folder"
case "${1:-}" in
    '') ./scripts/build_unreal.sh; cook=(-cook) ;;
    --reuse-cook) cook=(-skipcook) ;;
    *) echo "Usage: $0 [--reuse-cook]" >&2; exit 2 ;;
esac
destination=$(mktemp -d "$folder/shipping.XXXXXXXX")
"$engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$project" \
    -noP4 -unattended -platform=Linux -clientconfig=Shipping -build "${cook[@]}" \
    -map=/Game/BayCity_04/EastMarket -stage -pak -compressed -archive -nodebuginfo \
    -archivedirectory="$destination"
root="$destination/Linux"
bin="$root/LUCID/Binaries/Linux/LUCID-Linux-Shipping"
test -s "$bin"
test -s "$root/LUCID/Content/Paks/LUCID-Linux.pak"
chmod 755 "$bin"
printf '%s\n' "$root" > "$folder/last-stage"
echo "Shipping build created in $root"
