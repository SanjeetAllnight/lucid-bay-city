# Bay City · Phases 7–10

The standalone Linux Development build starts with `./dist/BayCity/Linux/BayCity.sh`. Keep the whole Linux directory together. The launcher selects Vulkan and the adaptive laptop profile at 1920 × 1080. Use `--light` to disable dynamic shadows or `--quality` to request full resolution. The editor workflow remains available through `./unreal.sh`. The Lumen option applies to the editor workflow.

## Exploring

Use **K** to freeze or resume city time, **Y** to cycle through 1×, 6× and 30× speed, and **,** or **.** to step back or ahead one hour. A day takes 60 real minutes at 1×. The city starts at 17:30. **T** cycles automatic weather, storm, clear and drizzle. **P** controls the independent recorded flood. City time does not advance the mission counter. Pausing the clock leaves movement, signal safety timers and ongoing passenger trips running.

| Map shortcut | What to look for |
| --- | --- |
| M → 1 | Walk south from Lantern Arcade toward the Palace cinema. Watch the marquee above the entrance and compare storefronts before and after closing. |
| M → 2 | Wind moves the pennants on the Exchange Square portals. Office windows brighten during working hours. |
| M → 3 | The suspended container travels inside the gantry. Visit the tool works to see roof construction, vent fans and rolling doors. Shift changes affect demand. |
| M → 4 | Watch the marked buoys on the inlet, the gulls above the water and reflected light from the quay. |
| M → 5 | Wind moves foliage around Willow Green. Residential lights pick up in the morning and evening. |

## Implementation and scope

- **7** — StreetLife.inl groups nearby moving detail into two mesh sections updated at up to 24 Hz. StreetSound.inl produces continuous filtered ambient sound, spatial district sources and stride-based footfalls. The player’s shelter blend affects rain, traffic and train sound. Wind, tire spray, road sheen, shelter use and umbrellas respond to rain.
- **8** — CityClock.h has no engine dependency. Survey.cpp handles the controls and exposure. CityLife.cpp coordinates sun direction, atmosphere, sky capture, moon and stars, light pools, shader parameters and automatic weather. The four edited materials already live in BayCity_04. Tools/city_light.py expects the active map folder and is only needed after regenerating those materials.
- **9** — Daily demand adjusts pedestrian budgets, destinations, shop visits and transit dwell times. The traffic model keeps 320 cars, weights new trips toward job centres, housing, deliveries and nightlife, and considers downstream queues before choosing a lane. Ordinary vehicles can divert once per trip when a sampled road midpoint exceeds 58 mm and a surveyed alternative is below 28 mm. Negative depth means unknown. Service routes stay fixed. Crowds use a local pool of up to 24 people. These are aggregate schedules without persistent resident identities.
- **10** — The packaged adaptive profile streams textures with a 512 MiB pool, limits shadow distance and reflection cost, shares material instances and uses the existing distance tiers for cars, pedestrian animation and street geometry. The 1080p output can use a lower internal rendering resolution. The application menu retains the source-based launch path.

## Verification and recovery

From the project root, build with `./scripts/build_unreal.sh` and package with `./scripts/package_bay.sh`. Only use `--reuse-cook` with current cooked assets. The packaging script includes runtime-loaded content, the flood atlas and shelter data. Run `./scripts/review_bay.sh` for the optional offscreen Linux review. Logs go to build/ue. The old scripts/package_linux.sh produces the archived Godot project.

The native C++ checks in tests/city_plan.cpp, roads.cpp, signal_lost.cpp, traffic.cpp and day.cpp compile individually with g++ -std=c++17 -O3. The full scheduled simulation covered 108,000 steps with synthetic depth samples. All 320 cars moved at least one metre per in-game hour and each completed at least eight trips. The run logged 4,564 arrivals. This isolated simulation excludes live players and pedestrian traffic. Separate checks cover slow crossing protection, all five destinations and both mission endings.

The source and original active materials from before this work are in build/ue/pre-7/source.tar. Extract to a separate folder for comparison. Keep the new source, material assets and packaging settings together when restoring.

## Linux package review

On the RTX 2050, the standalone Development binary ran 12 offscreen 1920 × 1080 views with realtime audio. Each view discarded the initial 41 frames, then timed 259 frames including a screenshot. Scene averages ranged from 51.1 to 76.7 FPS. 19 of 3108 measured frames took longer than 33.33 ms. Peak total GPU memory was 1253 MiB and peak sampled GPU temperature was 73 °C. This roughly one-minute run gives a short performance sample. Sustained thermal behaviour, audible mix quality and long-session frame pacing remain unverified. On exit the game window closed promptly and the process took another 15 seconds to finish.

| View | Hour | Storm | FPS | p95 ms | Game ms | Render ms | Over 33.33 ms |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| Canal Avenue | 06:15 | No | 76.7 | 18.62 | 5.23 | 10.13 | 3 |
| Canal Avenue | 12:00 | No | 55.7 | 24.22 | 6.48 | 13.24 | 1 |
| Canal Avenue | 22:00 | No | 51.1 | 26.80 | 9.16 | 16.35 | 2 |
| Canal Avenue | 06:15 | Yes | 53.2 | 25.88 | 7.59 | 14.45 | 3 |
| Canal Avenue | 12:00 | Yes | 57.1 | 23.18 | 7.26 | 13.18 | 1 |
| Canal Avenue | 22:00 | Yes | 57.8 | 25.03 | 7.37 | 13.69 | 1 |
| Lantern Arcade | 08:00 | No | 62.3 | 24.13 | 6.75 | 12.21 | 2 |
| North Heights | 09:00 | No | 68.3 | 18.71 | 6.30 | 11.09 | 1 |
| Freight Yard | 14:00 | No | 70.6 | 18.38 | 6.45 | 11.12 | 1 |
| Lantern Quay | 18:00 | No | 67.8 | 21.17 | 6.14 | 11.89 | 1 |
| Willow Green | 20:00 | No | 63.0 | 24.04 | 8.15 | 13.72 | 2 |
| Canal Avenue | 23:00 | Yes | 53.9 | 25.37 | 8.57 | 15.36 | 1 |

The packaged walkthrough passed the 1,140-obstacle court check, the three-gauge walk with flight and layout checks, and the fleet, signal and audio asset checks. Archive logs are build/ue/pack.log, bay-runtime.log and bay-gpu.csv. The first asset cook was superseded by cook-laptop.log after fixing a missing material input.
