#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
ue="${UE_ROOT:-$PWD/.tools/ue5}/Engine"
project="$PWD/unreal/LUCID.uproject"
if [[ ${1:-} == --cook ]]; then
    exec "$ue/Binaries/Linux/UnrealEditor" "$project" -run=Cook -TargetPlatform=Linux -Map=/Game/BayCity_04/EastMarket -unattended -nop4 -stdout -NoSound -NoAssetRegistryCache -unversioned
fi
args=(-cook)
if [[ ${1:-} == --reuse-cook ]]; then args=(-skipcook); fi
"$ue/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$project" -noP4 -unattended -platform=Linux -clientconfig=Development -build "${args[@]}" -map=/Game/BayCity_04/EastMarket -stage -pak -archive -archivedirectory="$PWD/dist/BayCity"
dest="$PWD/dist/BayCity/Linux"
test -f "$dest/LUCID.sh"
install -m755 scripts/BayCity.sh "$dest/"
install -m644 scripts/laptop.sh "$dest/"
install -Dm644 unreal/Content/Splash/Icon.bmp "$dest/LUCID/Content/Splash/Icon.bmp"
install -m644 unreal/Tools/Surfaces/README.md "$dest/BuildingMaterials.md"
install -m644 unreal/Tools/Skies/README.md "$dest/SkySources.md"
install -m644 unreal/Tools/Player/README.md "$dest/PlayerSources.md"
chmod +x "$dest/LUCID.sh" "$dest/LUCID/Binaries/Linux/LUCID"
echo "Launch $dest/BayCity.sh"
