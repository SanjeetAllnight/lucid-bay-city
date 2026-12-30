#!/usr/bin/env bash
# Build a native UE map once, then open the saved map without Godot or Blender.
set -euo pipefail
cd "$(dirname "$0")"
project="$PWD/unreal/LUCID.uproject"
tools="$PWD/unreal/Tools"
mapfile_path="$PWD/unreal/Saved/BayCityMap.txt"
export PYTHONNOUSERSITE=1

prepare() {
    mkdir -p build/ue
    ./play.sh --headless --script "$tools/extract.gd" -- "$PWD/build/ue"
    .venv/bin/python "$tools/prepare.py"
    .venv/bin/python "$tools/survey_data.py"
    .venv/bin/python "$tools/check.py"
}

case "${1:-}" in
    --prepare) prepare; exit ;;
    --check) .venv/bin/python "$tools/check.py"; exit ;;
    --build|--editor|--preview|--light|--lumen|'') ;;
    *) echo 'Use ./unreal.sh [--prepare|--check|--build|--editor|--preview|--light|--lumen]' >&2; exit 2 ;;
esac

engine="${UE_EDITOR:-}"
if [[ -z "$engine" ]]; then
    for candidate in "${UE_ROOT:-.tools/ue5}"/Engine/Binaries/Linux/UnrealEditor \
            .tools/*/Engine/Binaries/Linux/UnrealEditor \
            "$HOME"/{UE*,Unreal*,Linux_Unreal*}/Engine/Binaries/Linux/UnrealEditor \
            /opt/*/Engine/Binaries/Linux/UnrealEditor "$(command -v UnrealEditor || true)"; do
        if [[ -x "$candidate" && -f "$candidate" ]]; then engine="$candidate"; break; fi
    done
fi
if [[ ! -x "$engine" || ! -f "$engine" ]]; then
    echo 'UE5 editor missing. Set UE_ROOT to the directory containing Engine/ or unpack the official Linux editor ZIP into .tools/ue5/.' >&2
    exit 3
fi
engine="$(realpath "$engine")"
module="$PWD/unreal/Binaries/Linux/libUnrealEditor-LUCID.so"
if [[ ! -f "$module" || -n $(find unreal/Source -type f -newer "$module" -print -quit) ]]; then
    UE_ROOT="$(dirname "$engine")/../../.." ./scripts/build_unreal.sh
fi
common=("$project" -NoSplash -NoSound -NoSourceControl -NoLiveCoding -NoStartupMovies)
if [[ -f /usr/share/vulkan/icd.d/nvidia_icd.json ]] && command -v nvidia-smi >/dev/null && nvidia-smi -L >/dev/null 2>&1; then
    export VK_DRIVER_FILES=/usr/share/vulkan/icd.d/nvidia_icd.json
fi

if [[ ! -s "$mapfile_path" ]]; then
    included="$(sed -n 's/^GameDefaultMap=//p' unreal/Config/DefaultEngine.ini)"
    if [[ "$included" == /Game/* && -s "unreal/Content/${included#/Game/}.umap" ]]; then
        mkdir -p unreal/Saved
        printf '%s' "$included" > "$mapfile_path"
    fi
fi
if [[ "${1:-}" == --build || ! -s "$mapfile_path" ]]; then
    if [[ ! -f build/ue/BayCity/scene.json || ! -f build/ue/BayCity/Contact.png ]]; then prepare; else .venv/bin/python "$tools/check.py"; fi
    mkdir -p unreal/Saved
    old_map="$(cat "$mapfile_path" 2>/dev/null || true)"
    # Full editor is required for spawning actors and saving the level. NullRHI
    # keeps the importer off the GPU while it creates the asset packages.
    "$engine" "${common[@]}" -nullrhi -unattended -stdout -FullStdOutLogOutput \
        "-ExecutePythonScript=$tools/build_level.py" > unreal/Saved/Import.log 2>&1
    next_map="$(cat "$mapfile_path" 2>/dev/null || true)"
    if [[ -z "$next_map" || "$next_map" == "$old_map" || ! -s "unreal/Content/${next_map#/Game/}.umap" ]]; then
        echo 'UE did not save a new map. Inspect unreal/Saved/Import.log.' >&2
        exit 4
    fi
    sed -i -E "s#^(EditorStartupMap|GameDefaultMap)=.*#\\1=$next_map#" unreal/Config/DefaultEngine.ini
    if [[ "${1:-}" == --build ]]; then exit; fi
fi

map="$(cat "$mapfile_path")"
if [[ ! -s "unreal/Content/${map#/Game/}.umap" ]]; then
    echo 'Generated map is missing. Run ./unreal.sh --build' >&2
    exit 5
fi
if [[ "${1:-}" == --editor ]]; then
    exec "$engine" "$project" "$map" -vulkan -NoSplash
fi
# Keep the streetscape material atlases at full mip detail
# during the survey and wait for materials before displaying the level.
view=(-game -windowed -ResX="${LUCID_WIDTH:-1280}" -ResY="${LUCID_HEIGHT:-720}" -NoTextureStreaming
      '-ini:Engine:[DevOptions.Shaders]:bAllowAsynchronousShaderCompiling=False')
if [[ "${1:-}" == --lumen ]]; then
    view+=('-ini:Engine:[/Script/Engine.RendererSettings]:r.GenerateMeshDistanceFields=True,[/Script/Engine.RendererSettings]:r.DynamicGlobalIlluminationMethod=1,[/Script/Engine.RendererSettings]:r.ReflectionMethod=1')
fi
if [[ "${1:-}" != --lumen ]]; then
    view+=('-ini:Engine:[/Script/Engine.RendererSettings]:r.GenerateMeshDistanceFields=False,[/Script/Engine.RendererSettings]:r.DynamicGlobalIlluminationMethod=0,[/Script/Engine.RendererSettings]:r.ReflectionMethod=2,[SystemSettings]:r.DistanceFields=0,[SystemSettings]:r.DistanceFields.MaxPerMeshResolution=32,[SystemSettings]:r.DistanceFields.DefaultVoxelDensity=0.03')
    source scripts/laptop.sh
    scale=$street_budget
    if [[ "${1:-}" == --light ]]; then
        scale=$light_budget
        view+=(-BayLight)
        settings+=",r.ShadowQuality 0"
    elif [[ "${LUCID_FIXED_100:-}" == 1 || "${LUCID_REFLECT_CAPTURE:-}" == 1 ]]; then
        scale=0
        settings+=",r.ScreenPercentage 100,r.ShadowQuality 4,r.Shadow.MaxCSMResolution 2048,r.Shadow.CSM.MaxCascades 2,r.Shadow.DistanceScale 0.54,r.MaxAnisotropy 8,r.SSR.Quality 3,r.SSR.HalfResSceneColor 0,r.AmbientOcclusionLevels 2"
        view+=(-FixedHighDetail)
    else
        view+=(-AdaptiveDetail)
    fi
    # Spread the 61.1 s reachability pass over several frames in the laptop
    # game profile. Keep the standard GC cadence and the editor defaults.
    if [[ "${LUCID_INCREMENTAL_GC:-0}" == 1 ]]; then
        settings+=",gc.AllowIncrementalReachability 1,gc.IncrementalReachabilityTimeLimit 0.002,gc.AllowIncrementalGather 1"
    fi
    if [[ "$scale" != 0 ]]; then settings+=",$street_settings"; fi
    if [[ "${LUCID_RAIN_CHECK:-}" == 1 ]]; then
        view+=(-RenderOffscreen -RainCheck -UseFixedTimeStep -fps=30 -NoSound -unattended -stdout -FullStdOutLogOutput -csvGpuStats -csvCaptureFrames=400)
        if [[ -n "${LUCID_RAIN_SCALE:-}" ]]; then
            scale=0
            settings+=",r.ScreenPercentage $LUCID_RAIN_SCALE"
        fi
    fi
    if [[ "$scale" != 0 ]]; then view+=("-StreetScale=$scale"); fi
fi
if [[ "${LUCID_BENCHMARK:-}" == 1 ]]; then
    if [[ "${LUCID_WINDOW:-}" != 1 ]]; then view+=(-RenderOffscreen); fi
    # Allow 11 extra simulated seconds (330 frames) for adaptive rendering.
    seconds=22
    if [[ "${LUCID_FULL:-}" == 1 ]]; then
        seconds=56
        view+=(-FullSurvey)
    fi
    # Unreal disables the mixer in benchmark mode. Keep the same time
    # step when measuring with spatial audio enabled.
    if [[ "${LUCID_AUDIO:-}" == 1 ]]; then
        view+=(-UseFixedTimeStep)
    else
        view+=(-NoSound -benchmark)
    fi
    view+=(-unattended -NoScreenMessages
           -fps=30 -benchmarkseconds="$seconds" -seconds="$seconds" -stdout -FullStdOutLogOutput
           -SurveyTest -SurveyRoute)
    if [[ "${LUCID_CAPTURE:-}" == 1 ]]; then view+=(-SurveyCapture); fi
fi
if [[ "${LUCID_ARCH_CAPTURE:-}" == 1 ]]; then
    view+=(-RenderOffscreen -ArchitectureCapture -benchmark -fps=30 -seconds=26 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_TRAFFIC_CAPTURE:-}" == 1 ]]; then
    mkdir -p unreal/Saved/Traffic
    view+=(-RenderOffscreen -TrafficCapture -benchmark -fps=30 -seconds=36 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_FLEET_CAPTURE:-}" == 1 ]]; then
    view+=(-RenderOffscreen -FleetCapture -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_PROP_CAPTURE:-}" == 1 ]]; then
    view+=(-RenderOffscreen -PropCapture -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_MISSION_CAPTURE:-}" == 1 ]]; then
    view+=(-RenderOffscreen -MissionCapture -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_PHASED_CAPTURE:-}" == 1 ]]; then
    view+=(-RenderOffscreen -PhaseDCapture -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_REFLECT_CAPTURE:-}" == 1 ]]; then
    mkdir -p unreal/Saved/ReflectionReview
    settings+=",r.EyeAdaptationQuality 0"
    if [[ "${LUCID_REFLECT_DIAGNOSTIC:-}" == 1 ]]; then view+=(-ReflectDiagnostic); fi
    view+=(-RenderOffscreen -ReflectCapture -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_CITY_BASELINE:-}" == 1 ]]; then
    view+=(-CityBaseline -UseFixedTimeStep -fps=30 -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_COURT_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -CourtReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_HEIGHTS_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -HeightsReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_FOUNDRY_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -FoundryReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_WESTEND_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -WestEndReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_SOUTHBANK_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -SouthbankReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_MARKET_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -MarketReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_CROWD_REVIEW:-}" == 1 ]]; then view+=(-RenderOffscreen -CrowdReview -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_ELEVATIONS:-}" == 1 ]]; then view+=(-RenderOffscreen -ElevationReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_SANDBOX_CHECK:-}" == 1 ]]; then view+=(-RenderOffscreen -SandboxCheck -UseFixedTimeStep -fps=30 -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_MOTORS:-}" == 1 ]]; then view+=(-RenderOffscreen -MotorReview -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_SKY_REVIEW:-}" == 1 ]]; then view+=(-RenderOffscreen -SkyReview -UseFixedTimeStep -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_DISTRICT_FLEET:-}" == 1 ]]; then view+=(-RenderOffscreen -DistrictFleetReview -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_STOP_REVIEW:-}" == 1 ]]; then view+=(-RenderOffscreen -StopReview -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ "${LUCID_DISTRICT_TOUR:-}" == 1 ]]; then view+=(-RenderOffscreen -DistrictTour -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput); fi
if [[ -n "${settings:-}" ]]; then view+=("-ExecCmds=$settings"); fi
if [[ "${LUCID_FRONT_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -UseFixedTimeStep -fps=30 -FrontReview -NoScreenMessages -NoSound -unattended -stdout -FullStdOutLogOutput)
fi
if [[ "${LUCID_WILLOW_REVIEW:-}" == 1 ]]; then
    view+=(-RenderOffscreen -UseFixedTimeStep -fps=30 -WillowReview -NoScreenMessages -NoSound -unattended -stdout -FullStdOutLogOutput)
fi
exec "$engine" "$project" "$map" -vulkan -NoSplash "${view[@]}"
