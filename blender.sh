#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
engine="$PWD/.tools/blender/blender-4.3.2-linux-x64/blender"
if [ ! -x "$engine" ]; then engine=blender; fi
if [ "$#" = 0 ]; then set -- "$PWD/artwork/city_kit.blend"; fi
exec "$engine" "$@"
