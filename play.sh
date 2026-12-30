#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
export XDG_CONFIG_HOME="$PWD/.tools/config"
mkdir -p "$XDG_CONFIG_HOME"
local_root="$PWD/.tools/arch/usr"
if [ -x "$local_root/bin/godot" ]; then
  export LD_LIBRARY_PATH="$local_root/lib:${LD_LIBRARY_PATH:-}"
  engine="$local_root/bin/godot"
else
  engine="${GODOT:-godot}"
fi
if [ ! -d game/.godot/imported ] || [ ! -f game/bold.ttf.import ]; then
  "$engine" --headless --path game --import
fi
exec "$engine" --path game "$@"
