#!/usr/bin/env bash
# Build the same Shipping target with non-personal source / engine paths.
# UBT includes its path map and UE_SOURCE_LOCATION in the executable. Only
# write into the temporary build directory and keep
# the editor project, development binaries and players' homes untouched.
set -euo pipefail
ulimit -c 0
cd "$(dirname "$0")/.."
engine=$(realpath "${UE_ROOT:-.tools/ue5}")
stage=$(cat build/ue/release/last-stage)
[[ -s $stage/LUCID/Content/Paks/LUCID-Linux.pak ]]
command -v bwrap >/dev/null || { echo 'Install bubblewrap for local, path-independent release builds.' >&2; exit 1; }
work=$(mktemp -d "$PWD/build/ue/release/portable.XXXXXXXX")
mkdir -p "$work/unreal"
cp -a unreal/{Config,Source,LUCID.uproject} "$work/unreal/"
bwrap --die-with-parent --unshare-pid --ro-bind / / --dev /dev --proc /proc \
  --tmpfs /tmp --dir /tmp/builder --bind "$work" /tmp/project \
  --ro-bind "$engine/Engine" /tmp/UE/Engine --tmpfs /tmp/UE/Engine/Saved --chdir /tmp/project \
  --setenv HOME /tmp/builder --setenv TMPDIR /tmp --setenv DOTNET_CLI_HOME /tmp/builder \
  --setenv XDG_CACHE_HOME /tmp/builder/.cache --setenv XDG_CONFIG_HOME /tmp/builder/.config \
  --setenv XDG_DATA_HOME /tmp/builder/.local/share --setenv USER builder --setenv LOGNAME builder \
  --setenv PATH /usr/local/bin:/usr/bin:/bin \
  /tmp/UE/Engine/Build/BatchFiles/Linux/Build.sh LUCID Linux Shipping \
  -Project=/tmp/project/unreal/LUCID.uproject -MaxParallelActions=3 -NoHotReloadFromIDE -NoUBA
binary=LUCID-Linux-Shipping
src="$work/unreal/Binaries/Linux/$binary"
test -s "$src"
install -m755 "$src" "$stage/LUCID/Binaries/Linux/$binary"
echo "Portable target built for $stage"
