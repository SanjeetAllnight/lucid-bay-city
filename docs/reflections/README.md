# E1 | Wet road reflections

[Before and after](before-after.png) · [Same strength still](equal-strength.png) · [Same strength pan](same-strength.mp4) · [Fallback off and on](intersection.mp4)

The original shader requested mip 5.4 from a facade atlas with just one level. That left full-resolution window frames in the wet road. Isolating the emissive term reproduced the rectangle. Replacing its texture color with a constant removed it. [Diagnostic crops](diagnostic.png) show the same section of the road at 4× emissive gain for diagnosis only.

The importer now generates averaged mips for Frontage, including previously imported assets. The game reported 12 resident levels at 2048 × 2048 after warmup. The shader maps the reflected ray into east/south survey coordinates, samples a filtered region inside each facade quadrant, uses a more neutral tint and suppresses the fallback under vehicles. Frontage is shared with the facade, vehicle and shop materials, so they can also use filtered mips. No new texture or capture bake was added.

The extra light approximates nearby facades. It cannot see Unreal's screen-space reflection hit mask. [Strength 0.35](strength.png) preserves darker pavement than 0.65 while still filling the gaps. A strength of zero disables the extra light. Compare the [intersection](intersection.png), [street](street.png) and [downward view with storefronts out of frame](road.png).

## Reproduce

Run from the project root after building the C++ module. The saved M_road and Frontage assets already include the changes.

```sh
LUCID_REFLECT_CAPTURE=1 ./unreal.sh
.venv/bin/python scripts/compare_reflections.py
```

The comparison script uses Pillow, NumPy, DejaVu Sans and FFmpeg. The optional argument `--previous build/ue/e1-review/original` includes the local pre-fix capture. For diagnostic frames alone use `LUCID_REFLECT_DIAGNOSTIC=1 LUCID_REFLECT_CAPTURE=1 ./unreal.sh`. Outputs 4 and 5 in unreal/Saved/ReflectionDiagnostic isolate textured and constant contributions.

Frames 0–11 in unreal/Saved/ReflectionReview contain three groups of OFF, repeat OFF, 0.35 and 0.65. The camera waits 240 ticks for the first view and 96 for subsequent changes. Traffic is held after one update, rain and ripple time are fixed at eight seconds, the storm is at minute 12 and exposure is locked. The two 120-frame passes follow the same camera trajectory at 30 simulated frames per second. The 1280 × 720 views use fixed 100% rendering. All panels except the diagnostic use the original rendered pixels.

The average absolute difference between repeated OFF frames was 0.00032, 0.11951 and 0.00516 RGB levels out of 255 respectively. At strength 0.65, compare the mean absolute fallback contribution on rows [310,330) in columns [558,582) and [588,640). The original pair measured 2.73 and 19.46 levels. The corrected pair measured 12.68 and 13.17. The sharp boundary disappears even with strength held constant.

## RTX 2050 results

Both visible 1920 × 1080 audio-enabled full routes started at 19 MiB total GPU memory usage and 0% utilization. Each measured 1,290 frames after warmup with no frame above 33.33 ms. These are short route tests. Performance during sustained play or screen recording can vary.

| Mode | Average FPS | p95 ms | Max ms | Peak MiB | Peak °C |
| --- | ---: | ---: | ---: | ---: | ---: |
| Fixed 100% | 75.59 | 14.61 | 16.26 | 1060 | 75.34 |
| Adaptive | 75.55 | 14.61 | 15.79 | 1011 | 77.44 |

Local logs are in `build/ue/survey-20261226-042251.log` and `build/ue/survey-20261226-042331.log`. GPU samples are in `build/ue/e1-review/{fixed,adaptive}.csv` at 250 ms intervals. The prior 1323 MiB observation started with an already busy GPU, so it cannot establish a memory saving. The C++ build, walking, traffic and input checks passed, along with 17 Python tests, 35 shader outputs, scene validation and standalone mission and traffic tests.

Changes cover the atlas import in `unreal/Tools/build_level.py`, shader and parameters in `unreal/Tools/Shaders/road.hlsl` and `unreal/Tools/material_spec.py`, the saved `BayCity_04` assets `Textures/Frontage.uasset` and `Materials/M_road.uasset`, capture and benchmark controls in `unreal/Source/LUCID/Survey.cpp` and `unreal.sh`, and packaging in `scripts/compare_reflections.py`.
