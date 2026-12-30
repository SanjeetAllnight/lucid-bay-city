# LUCID · Bay City for Unreal Engine 5

The native Unreal 5.9.0 project combines the [East Market level](Content/BayCity_04/EastMarket.umap) with [district architecture generated during play](../realismDevelopment.md). On this workstation launch **LUCID — Bay City** or run `./dist/BayCity/Release/BayCity.sh`. The title, free roam, activity guide, settings and pass are described in the [player guide](../release/PLAY.txt). Use `./unreal.sh --editor` to edit the level, or `./unreal.sh --light` for lower settings. The old survey game is still available as **LUCID — Floodline**.

![North Heights office buildings](../docs/realism/north-heights.jpg)

## City time and standalone play

**K** pauses city time, **Y** changes speed and **,** / **.** step an hour backward or forward. One day takes an hour at normal speed. **T** changes weather. **P** still controls the separate flood recording.

[District activity, daily schedules and build notes](../docs/living-city/README.md)

## Explore Bay City

The [current fleet](../realismDevelopment.md#vehicle-realism) has seven passenger models, a delivery van, a box truck and five route variants of the city bus. Buses, taxis and deliveries follow [district circuits](../docs/phase5B/README.md).

Choose **Enter the city** to start in third-person free roam. **Continue** restores a safe spot on foot. See [controls and circuits](../README.md#free-roam-and-driving). Hold **Tab** for the current controls. The garage and district map support mouse selection, scroll and keyboard input. Use **V** to change the on-foot camera, **E** near a parked car, **B** to call a garage vehicle and **G** while driving to enter a time trial. On foot, **M** opens the district map, **1–5** travels to the selected stop, **J** toggles Signal Lost and **F** toggles the drone. Use **Ctrl + wheel** to move the third-person camera closer or farther away. **Ctrl + middle click** resets its distance.

[Districts.cpp](Source/LUCID/Districts.cpp) creates the city during play. Static district surfaces use [packed geometry](Source/LUCID/CitySurfaceComponent.cpp) and shared buffers for the detail levels. Animated and displaced surfaces still use the Procedural Mesh Component plugin. [Architecture.cpp](Source/LUCID/Architecture.cpp) builds a rolling cache of nearby street details. Play to see the extension in the editor. See the [street detail notes](../HANDOVER.md#street-detail-and-mesh-storage) for asset rebuilds and checks.

Use `LUCID_FIXED_100=1 LUCID_DISTRICT_TOUR=1 ./unreal.sh` to capture the map, four stops and central skyline into Saved/Screenshots/LinuxEditor. The walking route checks the stop locations and outer boundary. Performance on the central route does not establish performance in every district.

[Pedestrians](../docs/phase6B/README.md) walk in all five districts. Pin a bus stop with **M** to find passengers and benches. Press **T** to see how walkers respond to rain.

For walking directions open **M**, use **↑ / ↓** for the district and **← / →** for bus stop, taxi rank or parking. Foundry East has a freight loading bay in place of parking. Press **Enter** to pin the destination. Follow the green street route and the junction directions in the upper right. Reopen **M** and press **Backspace** to clear the pin. Number keys still travel instantly to district landmarks. Blue arrows track the selected bus or taxi. Press **Tab** to swap stops and **Space** to visit a curb. Use **E** at the stop to ride. See [rides and local deliveries](../README.md#rides-and-local-deliveries) for controls, routes and progress. **M then G** opens the route to the East Market gallery.

In free roam, press **M → 1** for [East Market](../docs/phase3E/README.md). Walk through Lantern Arcade toward the metro or turn around for Palace Lane. **Home** and the Signal Lost map retain the Canal Avenue starting point.

Press **M → 4** for [Southbank](../docs/phase3D/README.md). Walk north off the pier and follow Lantern Quay to either arch bridge.

Press **M → 5** for [West End](../docs/phase3C/README.md). Walk south from the bandstand to the gardens or east to Hearth Row.

Press **M → 3** for [Foundry East](../docs/phase3B/README.md). Follow the white path north from the freight yard to Bay Tool Works.

**North Heights** opens at stop 2 facing Exchange Square. See [Phase 3A](../docs/phase3A/README.md) for the tower, plaza and review routes.

**Alder Court** occupies lot (8, −1) near stop 2. The [architecture kit](../docs/phase2/README.md) documents the generator, local collision and test commands.

## Survey Canal Avenue

Press **J** on foot to enter Signal Lost. Head to the first lights, turn right and follow the marker. Hold **E** to [log the gauge](../docs/east-market-interiors.png) within 4.5 metres. Return along Canal Avenue for West Station and Harbor Exchange. Use **Tab** for field notes and **G** to compare layouts. Use **WASD** and the mouse, **Shift** to sprint and **Space** to jump. **Home** returns to spawn, **R** resets the mission, **H** toggles the HUD and **Esc** exits.

The C++ pawn follows the road crown and curb height in centimetres. It checks the street grid, prop bounds and fixed post footprints in short substeps. This is player movement collision for the current city layout. It does not add general rigid body physics to the meshes. The report compares both simulated histories at the displayed time. Q switches the road layout. Moving vehicles also have collision. Walk around stopped queues or use the sidewalk. Hold the right mouse button to scan the surveyed streets.

## Storm controls

**T** cycles automatic weather, downpour, break and drizzle. Gusts move a local volume of up to 960 rain streaks. Rain changes the mist, asphalt sheen and impact ripples.

**P** plays a 15-minute storm in two real minutes and holds the final frame. Press it again to restore 12:00. Logged gauges stay unlocked and show the selected time. The street surface, wading speed and depth display follow the same recorded flood. The visual rain control leaves the recorded rainfall scenario unchanged.

The road samples 31 snapshots at 30-second intervals. A linear texture stores depth in 0.6 mm steps. Nearby vertices move relative to the original 12-minute mesh. The HUD reads the original floating-point data. The road remains raised throughout.

## Architecture and lighting

Compare the same camera positions in Unreal at 1920 × 1080.

| View | Before | After |
| --- | --- | --- |
| East Market crossing | [Previous](../docs/architecture/crossing-before.png) | [Updated](../docs/architecture/crossing.png) |
| Upper floors | [Previous](../docs/architecture/windows-before.png) | [Updated](../docs/architecture/windows.png) |
| Shop entrances | [Previous](../docs/architecture/doors-before.png) | [Updated](../docs/architecture/doors.png) |
| Sidewalk lighting | [Previous](../docs/architecture/sidewalk-before.png) | [Updated](../docs/architecture/sidewalk.png) |

Walk up to Moss Coffee near the first crossing. The display bays project beyond the double doors. Look along the sidewalk to see the valances, braces and recessed lights. Hotels and cinemas have deeper marquees. Cool banking and pharmacy lights contrast with warmer café entrances. The busiest streets have 338 downlights in total. Each downlight fades with distance to limit the number of lights shading the street.

Window spacing follows nine bays per elevation and 3.45 m per storey. The facade material varies room illumination, blinds and interior views independently. Nearby buildings have modeled sills, cornices, mullions and selected balconies. Storefront reflections blend the existing screen-space pass with a facing facade texture. The reflected building is an approximation.

Rain stops under awnings and the elevated railway. The geometry export writes each canopy's footprint and height into `Content/Survey/shelters.bin`. The runtime adds procedural shelters to that index. `RainRibbons.inl` checks the final camera, the windward roof intersection and the landing site. Its single mesh batches falling streaks, impact jets and wheel spray. The rain material uses responsive anti-aliasing before depth of field so small streaks keep their contrast and respect scene depth. A 256 × 256 single-channel texture covers a 64 m square around the lens and controls the nearby street and pavement finishes.

`StreetWater.h` integrates wetness and pooling in gameplay seconds, even with the city clock paused. The road shader uses the flood atlas only for surveyed depth and displacement. Rain and drying do not change gauges. Rebuild changed materials with `./scripts/import_weather.sh` then cook using `./scripts/package_bay.sh`. Use `-WeatherReview -RenderOffscreen -UseFixedTimeStep -fps=30` for three road states, a sheltered view and the long follow camera.

To repeat the architectural comparison, run `LUCID_ARCH_CAPTURE=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 ./unreal.sh`. Seven fixed cameras save Street0.png through Street6.png in `unreal/Saved/Screenshots/LinuxEditor`. This mode hides the HUD and pauses traffic for comparison.

## Street materials

Compare the [earlier crossing](../docs/east-market-crossing-before.png) and [new crossing](../docs/east-market-crossing.png). Both are game captures from the same step of the walking test.

The Unreal export replaces placeholder merchandise with door hardware, braced awnings and one continuous parallax view across each shop. The three original AI-generated textures under `Tools` provide eight shop interiors, four architectural elevations and weathered concrete. They are surface textures. The shop rooms cannot be entered and the window patterns repeat. The Unreal-specific geometry changes are gated by `export_unreal`, which is off for normal Godot play.

The road uses a metre grid with extra vertices at the 5 m flood sample centres. The contact texture stores soft shadows below the stationary cars. Six nearby moving cars cast separate contact shadows that follow the wheels. At balanced detail the shadow pass skips small trim. High detail adds a second shadow cascade, contact shadows and shadows from the trim geometry.

## Traffic and metro

Watch the [22-second silent preview](../docs/bay-city-traffic.mp4). In play, listen for wet tires and the five-car train passing West Station. The metro crosses every 55 seconds.

The simulation runs 320 vehicles across all five districts. Drivers queue, signal, use turn lanes, yield at crossings and slow in rain and floodwater. The signal cycle lasts 52 seconds.

The six nearest cars within 45 metres share a pool of headlights, brake lights, contact shadows, tire spray and positional sound. The audio assets live under `Content/Survey`. To reimport the loops, run `Tools/import_audio.py` in the Unreal editor. The wet tire loop uses a Sound recording. The metro uses the original game's train recording.

Run `./scripts/capture_traffic.sh` from the repository root to replace the preview. It uses a fixed 30 FPS time step and FFmpeg, and needs about 2.5 GB of temporary space. For a five-minute simulation check without the editor, run the following commands.

```bash
mkdir -p build/ue
g++ -std=c++17 -O2 tests/traffic.cpp -o build/ue/traffic-test
build/ue/traffic-test
```

## Parked vehicles

The original 72 parked vehicles retain their placements and switch to DistrictFleet models at runtime. Another 79 are parked on district streets. Moving traffic and parked cars use the same body shapes, lamps, [vehicle finish](Tools/Shaders/vehicle.hlsl) and individual registration numbers. The buildings and vehicle upgrades are visible in Play mode. Cabins are simulated behind opaque glass.

See [vehicle research, in-game views and build instructions](../realismDevelopment.md#vehicle-realism). The current [editable Blender copy](../artwork/DistrictFleet.blend) uses simplified materials. The earlier BayCityFleet.blend and its survey screenshots show the original baked vehicles.

## Rebuild or set up on another workstation

1. Obtain a licensed [Linux editor ZIP from Epic](https://www.unrealengine.com/en-US/linux). See [Epic's Linux setup instructions](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-quickstart-for-unreal-engine). Install into the project under `.tools/ue5/` so the executable is `.tools/ue5/Engine/Binaries/Linux/UnrealEditor`. Alternatively set `UE_ROOT` to the installation root or `UE_EDITOR` to the executable.
2. From the repository root run `./unreal.sh --prepare` after any change to the source geometry or flood recordings. The workstation already has the prepared files. The launcher builds the C++ module when missing or stale. Run `./scripts/build_unreal.sh` for an explicit compile. A fresh checkout also needs the Godot runtime, `./setup.sh`, glslc and spirv-val.
3. Run `./unreal.sh --build`. The script checks input data, launches a separate editor process with Python and Geometry Script, and changes both startup maps only after the editor saves East Market. For failures see `unreal/Saved/Import.log`. Rebuilds go to a numbered folder so previous manual edits survive.
4. Use `./unreal.sh --editor` to edit the map or `./unreal.sh` to play. Run `./scripts/install_unreal_menu.sh` to register the local desktop shortcuts.

## Build the Linux player archive

Use the installed Linux UE 5.9 toolchain. From the repository root, run `./scripts/package_release.sh`. This builds the editor module, cooks the map and runtime assets and packages the Shipping game. It then uses Bubblewrap to build the same Shipping target with generic source and engine paths, without editing the executable. Bubblewrap, Bash, GNU coreutils, GNU tar, gzip and Python 3 are build tools. Players only need the extracted runtime and ordinary desktop utilities.

- The output is `dist/LUCID-Bay-City-1.0.0-Linux-x86_64.tar.gz`, with a separate SHA-256 file. `dist/BayCity/Release` points at the unpacked local copy. Give players the archive intact. [Usage terms](../release/TERMS.txt) and component notices travel with it.
- `./scripts/build_release.sh` creates a fresh Unreal staging area. `./scripts/build_portable_game.sh` rebuilds its binary from the current source. After **both** succeed, `./scripts/package_release.sh --from-stage` can update the launcher, player guide, notices and archive without another cook. Use `--reuse-cook` only after C++ changes with compatible cooked content and configuration.
- `./scripts/check_release.py dist/BayCity/Release` checks the curated player files, local paths and original cooked file manifest. From inside the extracted release use `sha256sum -c SHA256SUMS` to check individual files. From `dist/` use `sha256sum -c LUCID-Bay-City-1.0.0-Linux-x86_64.tar.gz.sha256` to check the download.
- The startup artwork lives in `artwork/BayCity*.svg`. Run `./scripts/build_brand.sh` with librsvg and ImageMagick if editing it. Launch images also live in `Content/Splash`. The seven City guide images in `Content/Survey/Guide` are captures of the game. Keep Survey in the UFS staging list.
- `./scripts/package_bay.sh` still builds **Development** with debug files in `dist/BayCity/Linux`. Use that build internally. The source for the shareable launcher is `release/BayCity.sh`. Engine paths, development flags and console commands are unnecessary for play.
- Run `LUCID_FRONT_REVIEW=1 ./unreal.sh --preview` for a 522-frame offscreen interaction check. Look for `LUCID FRONT PASS`. It uses an isolated profile in `Saved/CityReview`. `LUCID_WILLOW_REVIEW=1 ./unreal.sh --preview` covers the courtyard. `./scripts/test_street_detail.sh` runs the small C++ checks without loading Unreal.

## Graphics and performance

The Shipping title applies [player settings](Source/LUCID/CitySettings.cpp) without developer console commands. Adaptive uses temporal upsampling and screen-space reflections. It starts at roughly 1440 × 810 on a 1920 × 1080 desktop and leaves the interface at display resolution. [StreetResolution.h](Source/LUCID/StreetResolution.h) evaluates groups of twenty frames after warm-up to balance scene resolution, shadows and reflections. The 30 FPS target is a tuning goal. The display cap defaults to 60 FPS. **Light** cuts shadows and shortens light range. **Quality** uses native resolution, stronger reflections and shadows.

The Linux SM6 renderer retains component pipeline precaching. `r.PSOPrecache.GlobalShaders=0` skips the expensive startup sweep through global shaders and `r.pso.PrecompileThreadPoolSizeMax=3` leaves CPU time for play. A first encounter with a pipeline can still hitch on a cold driver cache. Historical figures below predate the release build.

The RTX 2050 completed the three-gauge route in a visible 1920 × 1080 window with maximum rain, moving traffic, the metro, vehicle collision and the real-time audio mixer enabled. After 330 extra warmup frames, the entire measured route ran at 100% internal resolution on high detail. All movement, input and gauge checks passed. The slowest of 1,290 frames took 16.63 ms, within the 33.33 ms budget for 30 FPS. This short run excludes startup and screen recording. Thermal throttling affected earlier runs and can reduce performance in longer sessions.

| Route | Mean FPS | 95th percentile frame time |
| --- | ---: | ---: |
| East Market | 68.96 | 15.80 ms |
| West Station | 71.22 | 15.00 ms |
| Harbor Exchange | 74.40 | 15.25 ms |
| Entire survey | 72.00 | 15.37 ms |

For a complete run, set `LUCID_FULL=1`. The player turns back to Canal Avenue after East Market, approaches West Station, passes under the elevated railway and logs Harbor Exchange. The full route includes 1,290 measured frames. The test fails if a gauge is missed.

Run these from the repository root. Logs go to `build/ue`. Screenshots go to `unreal/Saved/Screenshots/LinuxEditor`.

```bash
LUCID_WINDOW=1 ./scripts/test_survey.sh
LUCID_CAPTURE=1 ./scripts/test_survey.sh
LUCID_WINDOW=1 LUCID_AUDIO=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 ./scripts/test_survey.sh
LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 ./scripts/test_survey.sh
```

## Source and validation

- `Tools/extract.gd` reads Bay City's seeded scene and Blender asset placements without modifying the Godot game.
- `Tools/prepare.py` changes the coordinate system, packs hard-normal and texture seams, samples the water depth and writes indexed geometry in `build/ue/BayCity`. Each mesh contains little-endian float32 position, normal, UV and RGBA, then int32 triangle indices. The manifest stores centimetre origins and instance transforms.
- `Tools/build_level.py` runs inside the editor. It creates materials from `Tools/Shaders` and builds static meshes from Geometry Script buffers. The editor writes native assets under `Content`. No external mesh loader or Python interpreter is required by the resulting map at runtime.
- `./unreal.sh --check` validates mesh indices, face orientation, normals, edge counts, model references, the spawn and the East Market flood reading. It compiles the HLSL outputs in a standalone Vulkan test harness. Unreal material graph binding, engine shader compilation, lighting and runtime performance require the editor.
