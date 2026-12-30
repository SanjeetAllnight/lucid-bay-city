#!/usr/bin/env bash
# Local recovery copy only. It has project sources and editable art, not the
# player download. Keep previous snapshots if development resumes.
set -euo pipefail
cd "$(dirname "$0")/.."
d=build/ue/release
mkdir -p "$d"
snapshot="$d/source.tar"
if [[ -e $snapshot || -e $snapshot.sha256 ]]; then
    snapshot="$d/source-$(date -u +%Y%m%dT%H%M%S)-$$.tar"
fi
temp=$(mktemp "$d/backup.XXXXXXXX")
trap 'rm -f -- "$temp"' EXIT
tar --sort=name --owner=0 --group=0 --numeric-owner \
    --exclude='__pycache__' --exclude='*.pyc' --exclude='node_modules' \
    --exclude='.godot' --exclude='.pytest_cache' --exclude='*.egg-info' \
    --exclude='unreal/Content/Developers' --exclude='*.blend1' \
    -cf "$temp" \
    unreal/{LUCID.uproject,Build/Windows/Application.ico,Config,Content,Source,Tools,README.md} \
    release scripts artwork docs src tests game \
    BuildWindows.cmd .gitignore *.md *.sh LICENSE index.html pyproject.toml requirements.txt
tar -tf "$temp" >/dev/null
mv "$temp" "$snapshot"
sha256sum "$snapshot" >"$snapshot.sha256"
sha256sum -c "$snapshot.sha256"
echo "To inspect or restore this copy, extract into an empty directory."
