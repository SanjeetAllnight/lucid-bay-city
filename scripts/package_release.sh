#!/usr/bin/env bash
# Produce the Linux player download. Never archive a played installation.
set -euo pipefail
cd "$(dirname "$0")/.."
umask 022
export LC_ALL=C
base="$PWD/build/ue/release"
ue="${UE_ROOT:-$PWD/.tools/ue5}/Engine"
version=$(sed -n 's/^ProjectVersion=//p' unreal/Config/DefaultGame.ini)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
name="LUCID-Bay-City-$version-Linux-x86_64"
case "${1:-}" in
    ''|--reuse-cook)
        ./scripts/build_release.sh "$@"
        ./scripts/build_portable_game.sh ;;
    --from-stage) ;; # Already built both targets with the commands above
    *) echo "Usage: $0 [--reuse-cook|--from-stage]" >&2; exit 2 ;;
esac
stage=$(cat "$base/last-stage")
[[ -s $stage/Manifest_NonUFSFiles_Linux.txt && -s $stage/NOTICES.txt ]]
mkdir -p dist/BayCity
temp=$(mktemp -d "$base/assembled.XXXXXXXX")
out="$temp/$name"
mkdir -p "$out/Notices"
# An explicit allow list excludes debug, editor, crash, screenshot and personal
# files. Fail on a runtime dependency change until its purpose is reviewed.
while IFS=$'\t' read -r path _; do
    case "$path" in
        LUCID.sh|NOTICES.txt|LUCID/Content/Splash/*) continue ;;
        LUCID/Binaries/Linux/LUCID-Linux-Shipping) mode=755 ;;
        Engine/Binaries/ThirdParty/MsQuic/v220/linux/libmsquic.so|\
        Engine/Binaries/ThirdParty/MsQuic/v220/linux/libmsquic.so.2|\
        Engine/Binaries/ThirdParty/Vulkan/Linux/libvulkan.so|\
        Engine/Plugins/NNE/NNERuntimeORT/Binaries/ThirdParty/Onnxruntime/Linux/libonnxruntime.so|\
        Engine/Plugins/NNE/NNERuntimeORT/Binaries/ThirdParty/Onnxruntime/Linux/libonnxruntime.so.1.24|\
        Engine/Config/StagedBuild_LUCID.ini|Engine/Content/Renderer/TessellationTable.bin) mode=644 ;;
        *) echo "Check the new runtime dependency: $path" >&2; exit 1 ;;
    esac
    install -D -m "$mode" "$stage/$path" "$out/$path"
done < "$stage/Manifest_NonUFSFiles_Linux.txt"
test -x "$out/LUCID/Binaries/Linux/LUCID-Linux-Shipping"
for file in LUCID-Linux.{pak,ucas,utoc} global.{ucas,utoc}; do
    test -s "$stage/LUCID/Content/Paks/$file"
    install -Dm644 "$stage/LUCID/Content/Paks/$file" "$out/LUCID/Content/Paks/$file"
done
for file in Splash.bmp Icon.bmp; do
    install -Dm644 "unreal/Content/Splash/$file" "$out/LUCID/Content/Splash/$file"
done
install -m755 release/{BayCity,InstallShortcut}.sh "$out/"
install -m644 release/{PLAY,TERMS}.txt artwork/BayCity.svg "$out/"
install -m644 release/Credits.md "$stage/NOTICES.txt" "$out/Notices/"
install -m644 LICENSE "$out/Notices/LUCID-LICENSE.txt"
# Reproducible archive dates. Default to the 1.0 release day in UTC.
tar_opts=(--sort=name --owner=0 --group=0 --numeric-owner --mtime="@${SOURCE_DATE_EPOCH:-1798588800}")
tar "${tar_opts[@]}" --exclude='*.tps' -C "$ue/Source/ThirdParty" -cf - Licenses |
    gzip -n -6 >"$out/Notices/UnrealThirdParty.tar.gz"
python3 scripts/check_release.py "$out"
(
    cd "$out"
    find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum >SHA256SUMS
    sha256sum -c --quiet SHA256SUMS
)
(
    cd "$temp"
    tar "${tar_opts[@]}" -cf - "$name" | gzip -n -6 >"$name.tar.gz"
    sha256sum "$name.tar.gz" >"$name.tar.gz.sha256"
    gzip -t "$name.tar.gz"
)
if [[ -e dist/BayCity/Release && ! -L dist/BayCity/Release ]]; then
    echo 'Keep dist/BayCity/Release available for the current-release shortcut.' >&2
    exit 1
fi
# Keep any previous playable copy intact, including any local settings.
for suffix in '' .tar.gz .tar.gz.sha256; do
    item="$name$suffix"
    if [[ -e dist/$item ]]; then
        mkdir -p "$temp/previous"
        mv -- "dist/$item" "$temp/previous/"
    fi
    mv -- "$temp/$item" dist/
done
ln -sfn "../$name" dist/BayCity/Release
(cd dist && sha256sum -c "$name.tar.gz.sha256" && du -h "$name.tar.gz")
printf 'Play %s/dist/%s/BayCity.sh\n' "$PWD" "$name"
