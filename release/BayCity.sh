#!/usr/bin/env bash
# LUCID — Bay City · Linux x86_64
set -euo pipefail
cd -- "$(dirname -- "$(readlink -f -- "$0")")"
binary=./LUCID/Binaries/Linux/LUCID-Linux-Shipping
fail() {
    printf '%s\n' "Bay City: $*" >&2
    if [[ ! -t 2 ]]; then
        if command -v kdialog >/dev/null; then kdialog --title 'LUCID — Bay City' --error "$*" || :
        elif command -v zenity >/dev/null; then zenity --error --title='LUCID — Bay City' --text="$*" || :
        fi
    fi
    exit 1
}
flags=()
system_gpu=false
while (($#)); do
    case "$1" in
        --light) flags+=(-BayLight) ;;
        --quality) flags+=(-FixedHighDetail) ;;
        --windowed) flags+=(-windowed -ResX=1280 -ResY=720) ;;
        --quick) flags+=(-QuickStart) ;;
        --mute) flags+=(-NoSound) ;;
        --no-splash) flags+=(-NoSplash) ;;
        --system-gpu) system_gpu=true ;;
        --safe) flags+=(-BayLight -NoSplash -windowed -ResX=1280 -ResY=720 -NoSound) ;;
        -h|--help)
            cat <<'HELP'
LUCID — Bay City 1.0.1        Linux · x86_64

  ./BayCity.sh                  Enter the city from the title screen
  ./BayCity.sh --light          Reduce shadows and distant lighting
  ./BayCity.sh --quality        Use full resolution and stronger reflections
  ./BayCity.sh --windowed       Start in a 1280 × 720 window
  ./BayCity.sh --mute           Start without sound
  ./BayCity.sh --quick          Skip the title screen
  ./BayCity.sh --no-splash      Skip the loading artwork
  ./BayCity.sh --system-gpu     Let your Vulkan setup select the GPU
  ./BayCity.sh --safe           Light, windowed, silent, no loading artwork

Combine options as needed. See PLAY.txt for controls, saves and support.
HELP
            exit 0 ;;
        --) shift; flags+=("$@"); break ;;
        *) printf 'Unknown option %s. Run ./BayCity.sh --help\n' "$1" >&2; exit 2 ;;
    esac
    shift
done
[[ $(uname -sm) == "Linux x86_64" ]] || fail "This edition runs on Linux x86_64."
[[ -n ${DISPLAY:-} || -n ${WAYLAND_DISPLAY:-} ]] || fail "Launch Bay City from your graphical desktop."
[[ -s $binary && -s Engine/Binaries/ThirdParty/Vulkan/Linux/libvulkan.so ]] ||
    fail "Extract the entire archive before playing. Keep the LUCID and Engine folders beside BayCity.sh."
for data in LUCID-Linux.{pak,utoc,ucas} global.{utoc,ucas}; do
    [[ -s LUCID/Content/Paks/$data ]] || fail "Missing game data ($data). Extract the whole archive again."
done
if [[ ! -x $binary ]]; then
    chmod u+x "$binary" && [[ -x $binary ]] || fail "Extract the game to a Linux folder that permits running programs."
fi
# Prefer the discrete NVIDIA device on hybrid laptops. Respect explicit driver choices.
if [[ $system_gpu == false && -z ${VK_DRIVER_FILES:-} && -z ${VK_ICD_FILENAMES:-} &&
       -z ${DRI_PRIME:-} && -f /usr/share/vulkan/icd.d/nvidia_icd.json ]] &&
   command -v nvidia-smi >/dev/null && nvidia-smi -L >/dev/null 2>&1; then
    export VK_DRIVER_FILES=/usr/share/vulkan/icd.d/nvidia_icd.json
fi
# Two copies of the game must not race to update the same player book.
if [[ -n ${XDG_RUNTIME_DIR:-} && -w $XDG_RUNTIME_DIR ]] && command -v flock >/dev/null; then
    exec 9>>"$XDG_RUNTIME_DIR/lucid-bay-city.lock"
    flock -n 9 || fail "Bay City is already running. Switch to the open window to keep playing."
fi
exec "$binary" LUCID -vulkan "${flags[@]}"
