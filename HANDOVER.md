# LUCID — Floodline | Bay City handover

Updated 30 December 2026. Project root `/home/sanjeet/Documents/ChatGPT/archnoir`.

## Start here

**Windows handoff** — The [1.0.1 build kit](WINDOWS.md) includes the Windows platform changes and the optional wait at closed pickup counters. The shared Linux editor build and 540-frame interaction review passed, as did the PowerShell archive fixture. A native Win64 build and launch still require a Windows host. The archive in the Linux section is unchanged. For Windows, use `BuildWindows.cmd` or the optional `-Review` invocation in the handoff. Recreate the private kit with `python3 scripts/windows_kit.py`.

**Bay City 1.0 for Linux x86-64** opens at a live Canal Avenue title screen. Launch **LUCID — Bay City** from the application menu or run `./dist/BayCity/Release/BayCity.sh`. Send players [the full archive](https://github.com/SanjeetAllnight/lucid-bay-city/releases/download/v1.0.0/LUCID-Bay-City-1.0.0-Linux-x86_64.zip). It includes [instructions](release/PLAY.txt), usage terms and notices. The old `dist/BayCity/Linux` path is the Development build. The Godot version remains independent.

The active source snapshot is `build/ue/release/source.tar`. Verify with `sha256sum -c build/ue/release/source.tar.sha256` from the project root. The prior game binary is under `build/ue/release/previous-linux` and the earlier city-services snapshot is `build/ue/services/source.tar`. The weather snapshot is `build/ue/weather/source.tar` and its standalone is in `build/ue/services/previous-linux`. The movement source snapshot is `build/ue/movement/source.tar` and its standalone is in `build/ue/weather/previous-linux`. The storefront snapshot is `build/ue/arc/source.tar` with its standalone in `build/ue/movement/previous-linux`. The surveyor snapshot is `build/ue/avatar/source.tar` with its standalone in `build/ue/arc/previous-linux`. The photo walk source is `build/ue/chroma/source.tar` with its standalone in `build/ue/avatar/previous-linux`. The preceding snapshot is `build/ue/detail/source.tar` with its standalone in `build/ue/chroma/previous-linux`. The batching snapshot is `build/ue/batching/source.tar` with its standalone in `build/ue/detail/previous-linux`. The culling snapshot is `build/ue/visibility/source.tar` and its standalone is in `build/ue/batching/previous-linux`. The preceding renderer snapshot is `build/ue/render/source.tar` and its Linux build is in `build/ue/visibility/previous-linux`. The previous sky build is in `build/ue/render/previous-linux` and its source is `build/ue/skies/source.tar`. The preceding HUD snapshot is `build/ue/interface/source.tar`, with its standalone in `build/ue/skies/previous-build`. The previous gameplay pass is in `build/ue/play/source.tar` and its standalone build is in `build/ue/interface/previous-build`. The earlier RTX 2050 results in the realism notes predate the player and vehicle controls.

### Linux 1.0

- [FrontEnd.cpp](unreal/Source/LUCID/FrontEnd.cpp) hosts the live title camera, pause, controls, credits, guide, activity launches, pass, settings and confirmations. Esc backs out one level, F10 pauses, and an application focus change pauses active play. Mouse hit targets are created beside the controls in the HUD includes. Travel via the guide starts on foot. The five district courses and all bus and taxi choices share the street systems.
- [CitySave.cpp](unreal/Source/LUCID/CitySave.cpp) validates the personal record, settings and [Signal Lost field notes](unreal/Source/LUCID/CityBook.h). `PlayerFiles.cpp` writes to a sibling temporary file, then replaces the previous record by rename on Linux. Unknown record versions stay untouched. A review run gets its own profile. Normal play shares `~/.local/share/LUCID/` across builds. `~/Pictures/LUCID/` holds private prints, posters and exported passes. Preserve both when moving machines. Current position is saved on foot at checkpoints and on pausing. Live activities are never resumed halfway through.
- [City pass](unreal/Source/LUCID/PassHUD.inl) uses seven bits for the four-photo set, first delivery, full ride, scored Willow round, finished circuit, dispatch and Night Edition export. Seven unlocks the garage’s seventh paint. P during play is still the flood replay.
- [Player archive and build instructions](unreal/README.md#build-the-linux-player-archive) cover staging, the local diagnostic build, source-path isolation and SHA-256 verification. The release excludes the editor, debugging symbols, logs, saves and personal media. `build/ue/release/` holds local check logs. Restore a source snapshot into an empty directory to avoid overwriting work. The installed engine, Blender and build caches are separate.
- On this laptop broad Vulkan global pipeline precaching kept nine workers occupied even after Quit. The player configuration limits the pool to three workers and keeps component precaching. Repeat any cold-start investigation with a disposable home. Avoid long benchmarks unless the question needs one. Remaining ideas are listed in [BACKLOG.md](BACKLOG.md).

### Willow Five

- The courtyard at Willow School in West End is reachable from the guide or M then W. [WillowFive.h](unreal/Source/LUCID/WillowFive.h) integrates the shot, target movement, post and bar contact, rebounds and wet bounce. [WillowMatch.cpp](unreal/Source/LUCID/WillowMatch.cpp) controls placement, camera, input, best scores and the five-kick loop. The net, ball and HUD are separate includes.
- A goal earns one point, a ring hit earns three, with separate records for ordinary and floodlit play from 17:00 to 22:00. `tests/willow.cpp` checks shot outcomes across simulation rates. The in-game review in `build/ue/willow/final-review.log` completed five shots and exercised the crowd response.

### City services, residents and Night Edition

- [Rides and local deliveries](README.md#rides-and-local-deliveries) cover all five districts. Stop IDs 0–4 identify the original platforms and 5–9 the opposite end on each line. The vehicle keeps its ID. `Street::Ride` pairs it with a specific terminal visit. `Transit.cpp` checks the pavement before boarding or leaving. The window camera sits outside the opaque body. Space advances the real traffic simulation in short steps. A blocked early exit stays pending until a safe curb or the destination. Home remains available.
- [Lane planning](unreal/Source/LUCID/LanePlanning.inl) runs on 430 directed links. When a garage vehicle stops, drivers need room to indicate, move around its complete oriented footprint and return or continue on a legal parallel lane. A driver already nose-to-tail may have to wait. `RoadNetwork.h` excludes turn-only approaches, narrow streets, the original parking grid, berths and inlet crossings. The same signal and crossing reservations still govern both lanes. [Traffic notes](docs/phase5B/README.md) describe the checks.
- [Errands.h](unreal/Source/LUCID/Errands.h) defines six two-way exchanges at twelve numbered shopfronts. `ShopRounds.cpp` checks each approach and manages conversations, hours, stamps, stops and the one active parcel. Store keys encode plot, face and bay. Preserve the version header of `~/.local/share/LUCID/rounds.txt`. Unknown data disables writing. Mission resets leave this file alone. Night drops count as deliveries without introducing absent shopkeepers.
- [Resident sources](unreal/Tools/Player/README.md#residents) describe the close-range heads, hands and shop clothing. `Residents.bin` must be staged from Content/Survey. The crowd and shopkeepers share the pose and distance code. Slots 7–9 stay available even in heavy rain at the evening show. Physical visitors use the same entrance and wall checks as the player.
- [Print Gallery](unreal/Source/LUCID/Gallery.cpp) crosses plot (0,5). `PrintArcade.h` is the common reference for its openings, covered walking area, wall mounts and 18:00–22:00 hours. `PrintArcade.inl` builds its geometry. The original PNGs stay in `~/Pictures/LUCID/`. Preview decoding is asynchronous, capped at 768 × 480 and uploaded one per tick. Leaving the area releases the wall sections and textures. Rebuild the print material with `./scripts/import_gallery.sh` and recook after material changes. `EditionHUD.inl` draws both the proof and a clean on-demand PNG.
- Logs are in `build/ue/services/`. The standalone checks use `-RenderOffscreen -UseFixedTimeStep -fps=30 -unattended -stdout -FullStdOutLogOutput -NoSound`. The isolated `-TransitReview` ran M1 and the taxi pull-over (taxi-review.log). `-ShopReview -ResidentReview` checked the twelve counters, night drop, return and save reload (residents-review.log). `-ChromaReview -GalleryReview` checked all photos, visitors, both entrances, shelter, proof, PNG and empty-frame navigation (lanes-review.log). `-LaneReview` checked a rendered pass and merge (pass-review.log). Previously, four short uncapped offscreen views with `-RainCheck -ServiceCheck` at 1920 × 1080 averaged 79–129 FPS on the RTX 2050 (rain-review.log). Those samples precede the rain visitor floor and new through lanes. They do not establish sustained performance or audio quality.

### Playable surveyor

- The player now uses a single GPU-skinned mesh with 14 driven joints. The packaged Linux game loaded 41,356 / 10,337 / 5,169 triangles. The full mesh stays active through normal follow-camera distances. The local pedestrian pool retains its four independent levels.
- [Asset notes and rebuild instructions](unreal/Tools/Player/README.md) cover the model, source credits, import and packaging. Preserve all three UV channels, one material slot and the names and rest pivots of the joints. `artwork/Surveyor.blend` is the editable source generated by `model.py`.
- `PlayerRig.inl` applies the gait and rain response. `Pedestrians.cpp` uses the same root and joint transforms for the rig and ground contact patches. Hiding the contact component also hides its attached skinned body. The procedural fallback is still available if the skeletal assets are absent.
- The 29 December packaged `-PlayerReview` captures are in `build/ue/avatar/final` and the log is `build/ue/avatar/review.log`. This check covers the three detail levels, close views, walk, sprint and rain. No sustained frame rate claim. Planted turns and vehicle transitions now run in the movement build. See [turning and boarding](unreal/Tools/Player/README.md#turning-and-boarding). E reverses a transition. Garage recall still starts seated.

### CHROMA and the next streets

- Press **C** on foot for the camera or **M then C** to travel to the starting pavement. Click or Enter takes a HUD-free PNG anywhere. G shows the four newest matching prints, one per shop. Esc closes the sheet, then stows the camera. See [controls](README.md#chroma-photo-walk) and [research conclusions](docs/future-scope/README.md).
- The four signs are at the main bays of plot (0,5). `StreetPattern.h` supplies geometry to `Architecture.cpp`, the photo targets and the inventory. Keep the block print atlas, the static assertions in `Chroma.h` and the walk in sync. `MarketShop.inl` adds four distinct entrances to the existing nearby lot mesh. No recook is needed for C++ changes alone.
- `Chroma.cpp` owns the lens, save path, framing and background preview decoding. `PhotoSightline` uses building, street and vehicle bounds. It checks the centre of the sign and the lens checks all four corners. This is a geometry test, so a passing pedestrian or a partial obstruction can still appear in an accepted shot. The PNGs in `~/Pictures/LUCID` are the album. Moving or deleting them changes the displayed set on next camera entry.
- `ChromaHUD.inl` draws the guides and contact sheet. Use `-ChromaReview -RenderOffscreen -UseFixedTimeStep -fps=30 -unattended -NoSound -stdout -FullStdOutLogOutput` on the standalone launcher for a targeted input check. Look for `LUCID CHROMA PASS`. This mode writes to its own `Saved/ChromaReview` folder.
- Add `-DoorReview` to that command for four oblique entrance views. The normal street generator now cuts a 202 cm opening in each ground-floor wall. `StreetFront::Portal` fills it with jambs, soffit, sill, fanlight and door glass. Shop counters stay outside closed doors. The separate Print Gallery entrance cuts through two adjacent storefront bays and opens the walking footprint. The custom courts and imported elevations retain their own geometry.
- `shop.hlsl` uses the low bits of vertex blue for canopy cover (8) or recessed doors (16). Keep the four wall directions at multiples of 64. Rebuild both M_shop and M_StreetBatch using `scripts/import_surfaces.sh` and recook after shader edits. Four unshadowed spots in `Districts.cpp` follow the normal shop schedule in `CityLife.cpp`.
- The weather pass uses the final lens in all camera modes. The [door inventory](docs/future-scope/doorways.csv) is a shortlist for optional activities. Check actual collision before using any new travel point.

### Street detail and mesh storage

- On foot in third person, **Ctrl + wheel** adjusts the follow camera from 1.57 to 16.2 m. **Ctrl + middle click** returns to 3.21 m. The arm still shortens near obstacles. Scrolling without Ctrl keeps the storm controls.
- `StreetLOD.h` uses projected height from the camera field of view and the display width. Adaptive scene resolution can change without flickering between models. Pedestrians have four geometry levels at 420, 156 and 64 projected pixels with a 9% switching margin. The player uses separate thresholds at 248 and 152 pixels with an 8% switching margin. `Pedestrians.cpp` reuses each outfit and umbrella template and poses the selected mesh. Moving, seated and far pedestrians use the same joints.
- The fleet retains its four cooked geometry levels. `CityMotion.cpp` also selects the cheaper distant shading in `vehicle.hlsl` below 49 pixels and returns to full shading above 61. The driven car always uses full shading. Wheel updates slow down with distance. Signals, braking, traffic logic and collisions stay active. Run `scripts/import_district_fleet.sh --materials` for vehicle shader edits.
- `CitySurfaceComponent.cpp` keeps a single vertex buffer and orders each section's triangles from the silhouette to the smallest details. Unreal draws a prefix of the index buffer based on the projected cell size. `Batch::Through` in `DistrictBatch.h` marks non-overlapping ranges for hardware, trim and relief. Untagged triangles remain in the shell. The per-cell radius and camera projection affect the nominal transitions at 56, 137 and 258 m. Existing large landmarks still use their independent culling bounds.
- `StreetPacking.h` defines a common position grid of 1/16 cm. Each position has at most 0.3125 mm rounding error per axis. A 16-byte CPU vertex stores three 16-bit page offsets, a shared page and tangent frame index, half-precision UVs and four exact colour bytes. Pages span 40.96 m. Up to 65,536 vertices use 16-bit indices, larger sections use 32-bit indices. Positions expand once per render proxy for Unreal's local vertex factory. The memory estimate in `LUCID SURFACES` concerns CPU geometry only. It compares the retained arrays against the equivalent FProcMeshVertex array plus 32-bit indices. Keep roads, water, moving lenses, collision, survey data and the walking grade on their existing paths.
- `StreetPattern.h` derives businesses and addresses from plot coordinates and street side. The room and sign order follows `Tools/block_prints.py` and `Interiors.png`. `StreetFront.inl` builds five district styles using 40 shop designs, eight posters, 16 notices and a digit strip on one 2048² atlas. Original landmark parcels remain reserved. `scripts/import_surfaces.sh` regenerates the artwork from the project fonts, imports BlockPrints and refreshes M_StreetBatch. Rebuild the editor before importing and cook before packaging changed assets.
- `Architecture.cpp` schedules at most two workers using coordinates only. Each new lot takes one game-thread installation, capped at one per frame. The nearest missing lots get priority. Detail appears within 138 m of a lot centre and stays active out to 156 m. The 22-slot cache reuses hidden lots and discards stale work after travel. The base city and gameplay collision remain available while details load.
- Run `./scripts/test_street_detail.sh` for the native checks including wetting, drying, two-way transit and errands. The optional packaged flag `-DetailReview` captures 12 images covering the follow camera, the five districts and a return trip. See `LUCID LOD`, `LUCID STREET` and `LUCID SURFACES` in the log. Use `-RainCheck` once for the two evening views if performance needs checking.

#### Packaged checks on 28 December

The Linux package loaded all 14 fleet LOD chains. The camera sweep selected 12,448, 7,562 and 2,286 triangles for the player. Distant pedestrians also used the fourth level. The five-district trip filled 22 cache slots and reused six lots on the return leg. See `build/ue/detail/review.log` and the captures in `build/ue/detail/final`.

At startup the 1,047 converted cells held 83,900,164 bytes of CPU geometry. The equivalent previous vertex and index layout would need an estimated 606,170,712 bytes. All 1,819 sections fit 16-bit indices. With 22 additional cached lots the retained arrays used 94,918,064 bytes. These figures exclude dynamic geometry, imported meshes, textures and GPU allocations.

The short offscreen evening rain run on the RTX 2050 averaged 127.08 FPS at Willow Green and 79.77 FPS in East Market. The output was 1920 × 1080 and the adaptive profile reached 100% scene scale at both sample endpoints. Each view sampled 130 frames. See `build/ue/detail/rain.log`. GPU memory clocks reached 7,001 MHz during this run, compared with 810 MHz observed in earlier tests. The difference prevents attribution of the FPS change to these edits alone. The Vulkan transient heap warning on shutdown also appears in the earlier renderer and batching logs.

### Draw call batching

- `DistrictVisibility.cpp` combines opaque trim, decorative lamps, shop glazing and signs inside each existing culling cell. The five alpha codes in `M_StreetBatch` are 0 for trim, 85 for bulbs, 170 for glass, 213 for the district print atlas and 255 for the original signs. Keep facade alpha, moving signal lenses, roads and water independent. `CityLife.cpp` drives the three lighting schedules through one shared material instance.
- Regenerate `M_StreetBatch` and `M_Fixture` via `scripts/import_surfaces.sh` after editing the relevant shaders. Cook before packaging. The fixture material takes RGB from three instance floats. Only fixed parts of cabinets and gauges are instanced. Lights and the removable fuse keep their own state.
- `Pedestrians.cpp` gathers nearby NPC ground contacts into one translucent mesh. Body poses and visibility remain individual. The player keeps a separate contact section for jumping and hiding.
- The `LUCID BATCH` log counts nonempty mesh sections for procedural lots and ground. Landmark subdivisions and imported tiles are outside that count. Per-frame draws depend on the view and render passes. The packaged run reported 1,614 sections from 3,539 with 807 cells and 1,051,830 triangles unchanged. The 33 fixed fixture parts use six groups. With the default adaptive profile, the evening rain check averaged 31.66 FPS in Willow Green and 31.61 in East Market. The Vulkan CSV reported zero base pass draws in both builds, so use section counts for the batching result.

### Frustum and occlusion culling

- Unreal decides what to draw for every camera and shadow view. In Districts.cpp each occupied lot gets independent bounds. A 4 × 4 group now shares only its low-cost ground geometry. Signals and shelters use 2 × 2 intersection groups in Transport.inl. Keep the navigation, crossing, collision and shelter data independent of render visibility.
- DistrictVisibility.cpp registers immutable cells and divides the dense authored landmark kits into up to 4 × 4 cells with a separate group for long faces. Groups use their real vertex bounds. Each kit face has four vertices and variable triangle count. Shared-index geometry falls back to the unsplit mesh. Architectural geometry is already split by lot and bypasses this face-based path.
- StreetVisibility.h uses UE’s last on-screen time to skip distant pose and wheel updates after 200 ms out of sight. The simulation and transforms continue. Periodic refreshes keep shadows current. Near subjects and the controlled character retain their normal update rate.
- To inspect in the standalone game, add `-VisibilityCheck` to the rain check below. The captures include Unreal’s InitViews counters. The log counts recently visible city cells only. That fraction also includes distance rejection and should never be read as the occlusion rate.

### Rendering on the RTX 2050

- The editor game and packaged launcher share `scripts/laptop.sh`. StreetScale remains a per-axis percentage at 720p. The default 112.5 gives 75% at 1080p. Light starts at 60% at 1080p. The floor at that output size is 50%. Quality and Lumen bypass the controller.
- `StreetResolution.h` uses 20-frame windows with delayed GPU timing from RHI. The controller ignores pauses, waits for GPU headroom before promoting detail and falls back to wall time if GPU timestamps are missing. At a steady 30 Hz, it holds the scale without timestamps and uses measured GPU cost when available. Test with `g++ -std=c++20 tests/street_resolution.cpp -o /tmp/lucid-scale && /tmp/lucid-scale`.
- The laptop profiles use 32-bit floating-point HDR, temporal upsampling and unlit translucency. Check the volume lighting and vertex deformation flags if adding lit translucent materials or previous-frame vertex animation. Moving cars retain transform motion vectors. The main sun owns the forward light slot. Surface and HDRI rebuild commands are below.
- For a focused visual and timing check, use `LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_RAIN_CHECK=1 ./unreal.sh --preview`. Optional `LUCID_RAIN_SCALE=75` locks the scene percentage for profiling. The packaged game accepts `-RainCheck -RenderOffscreen -UseFixedTimeStep -fps=30 -unattended -stdout`. Both views include the player, traffic and rain at 18:00. Frame times use wall time after warmup and omit screenshot capture. Logs are in `build/ue/render`. The old and new builds both showed 810 MHz memory under heavy load at the time of testing. Check GPU clocks before comparing to previous sessions.

### HDRI sky and procedural weathering

- `StreetWater.h` tracks film, puddles, car paint and clothing independently of the measured flood. Drying follows elapsed play time and accelerates in daylight. The local roof mask and rain streaks are generated in `RainRibbons.inl`. The existing `-RainCheck` remains a timing tool. Use `-WeatherReview` for an appearance check. See the [Unreal notes](unreal/README.md) for material rebuilding.

- CityLife.cpp uses a view-direction sky shell, excludes it from height fog and updates daylight, solar elevation, azimuth and rain on the existing lighting timer. The city now turns through 360 degrees in 24 hours. The moon rises opposite the sun. Keep the Skies and BasicShapes cook directories in DefaultGame.ini. See [sky sources and rebuild](unreal/Tools/Skies/README.md).
- Run `./scripts/import_surfaces.sh` to update M_road, M_trim and M_facade in BayCity_04. The road and trim use shared pixel outputs in build_level.py. The facade graph comes from city_surfaces.py. material_spec.py inlines weathering.hlsl for the three pixel shaders. Keep the road offset above the Surface marker so it remains independent of pixel derivatives. Road elevation, depth readings and vehicle contact inputs still use the original survey and fleet data.
- Run `./scripts/package_bay.sh --cook` followed by `./scripts/package_bay.sh --reuse-cook` after asset edits with an up-to-date editor module. The optional `-SkyReview` capture exits after six shots. This is a visual check, and no new FPS results were recorded.

### HUD and menus

Hold Tab in free roam for contextual controls. In Signal Lost, Tab still opens the notebook. The map, garage, relay, terminal and dispatch actions accept pointer input. The number to the left of a district travels immediately when on foot. The rest of the row previews the route. During a circuit the course replaces route selection.

In `unreal/Source/LUCID`, HudKit.inl holds canvas primitives, Roboto measurement at native size, colors and pointer regions. Keep SlateCore in LUCID.Build.cs. The rounded corners share one transient 64 px alpha mask. GarageHUD.inl and CircuitHUD.inl are included from SandboxHUD.inl. StreetMap.inl uses Roads::Link and the existing route planner. Its district names reserve space around live markers. Survey.cpp restores game input after menus close and routes clicks through the same key actions. When adding a button, register its design rectangle with Hit and handle its EMenuPick value in Tick. The keyboard shortcuts should work without a mouse.

### Gameplay implementation

- Survey.cpp dispatches the player input, camera, map and mode changes. Sandbox.cpp handles the character, driving, garage and circuits. SandboxHUD.inl draws the speed, boost, course and garage panels. StreetMap.inl also draws the active route. City map fast travel, drone launch and switching to Signal Lost require leaving the driver's seat.
- Pedestrians.cpp reserves an extra procedural mesh separate from the crowd slots. Only the on-foot third-person camera draws it. Walking uses actual displacement, with separate run and jump poses. The scanner, drone and mission keep their own viewpoints.
- CityMotion.cpp replaces static collision for parked vehicles with oriented bounds. A garage recall uses one existing car per model. The same component keeps its paint, pose and collision after parking until another recall or a reload. Driver lights, engine pulse audio, tyre spray, wheel rotation and steering run in addition to nearby traffic effects. Flow checks the driver's occupied space and cars left in the street. Avoid reintroducing fixed collision at the original parking locations.
- Movement uses a bicycle steering model, substeps, road limits and obstacle checks. There are no simulated impact forces or moving traffic takeovers. The city centre's baked road shading remains in place. Lap records and CHROMA photographs persist between launches. Lap files are named StreetCircuit0.txt through StreetCircuit4.txt in the active game's Saved directory. Revisit the record names if courses change.
- The optional `LUCID_SANDBOX_CHECK=1 ./unreal.sh --preview` plays a short scripted control sequence and quits. The standalone equivalent accepts `-SandboxCheck -UseFixedTimeStep -fps=30 -RenderOffscreen -unattended`. It covers the starting taxi, a checkpoint, exiting, the camera switch, map travel and garage. It does not complete all circuits or measure FPS.

### Previous graphics and city notes

Keep DistrictFleet assets, M_road, Fleet.h, CityMotion.cpp, coachwork.py and the vehicle and wheel shaders together. See the [rebuild notes](realismDevelopment.md#rebuilding-the-fleet). Existing central cars receive DistrictFleet assets during play. DistrictFleet.blend is the current editable fleet. Preserve hand edits separately if regenerating it. The road material now uses ten oriented contact slots. For buildings keep Architecture.cpp, OriginalRoofs.inl and the saved BayCity_04 materials together. Use `./scripts/import_surfaces.sh` after changing envelope.hlsl.

The [living city notes](docs/living-city/README.md) and [DevelopmentPlan.md](DevelopmentPlan.md) cover the existing systems. Keep pedestrian updates ahead of traffic in Survey.cpp. CityClock.h controls daily schedules independently of flood replay and safety timers. The user prefers development over repeated benchmarking. The entries below describe earlier work.

Phase 4 recovery archive and checksum are in `build/ue/pre-4-1798355384/`. In `unreal/Source/LUCID`, RoadNetwork.h contains the 80 m grid, bridge restrictions, lane offsets and routes. Transport.inl uses the kit in CourtKit.cpp for shelters, signage, curb bays and signals. Keep the pavement grade in Survey.cpp and street obstacle cells in sync. Traffic.h and CityMotion.cpp share signal timing with the live lamp material. StreetMap.inl draws the map and pinned walking directions. In free roam use M, Up or Down for district, Left or Right for service, then Enter. M and Backspace clears a pin. Number keys retain fast travel. Routes indicate streets, not obstacle avoidance. Buses and taxis now circulate. NPCs board buses. Player boarding remains pending.

[Phase 4 notes](docs/phase4/README.md). RoadNetwork.h supplies connector curves and berth paths for future traffic integration. The existing traffic lanes now use the same offset as the routing graph for railway clearance. The walk line runs 10.1 m from the centre behind the shelter. Keep it open when adding furniture. StaticBlocked tests permanent geometry. Blocked also checks live traffic, which must remain active in gameplay. The optional stop review uses static geometry for through lanes so that cars passing during the check do not count as permanent obstructions. Standalone checks are in tests/roads.cpp and tests/traffic.cpp.

The active map is BayCity_04. Free roam M → 1 now faces Lantern Arcade at (0, 4). Mission M → 1 and Home retain the Canal Avenue spawn. EastMarket.inl also builds Palace Lane (−1, 4). Keep the two replacement roof meshes in Content/EastMarket. See the market notes for rebuilding them. M → 4 opens on Lantern Quay. Southbank.inl and CityPlan.h define the inlet. Preserve the cut road tiles in Districts.cpp and the water exclusions in Survey.cpp. Only the bridges at ±160 m cross the water. The inlet uses /Game/Southbank/M_Inlet. M → 5 faces Willow Green. WestEnd.inl builds the two parks at (0, −10) and (−1, −10), Willow School and Hearth Row immediately east. Keep the raised crossing in sync with Bay::Ground in Survey.cpp. M → 3 opens at Freight Yard 09 (0, 9), south of Bay Tool Works (1, 9). Foundry.inl shares CourtKit.cpp helpers. The original Foundry benchmark stays at the old street stop. M → 2 faces Exchange Square (8, 0). Meridian Tower occupies (9, 0) and Alder Court remains at (8, −1). Districts.cpp selects the sites and builds the surrounding office district. DistrictBatch.h contains shared mesh functions. Keep CourtKit.h lot bounds, CourtKit.cpp geometry, obstacle volumes and rain shelter in sync. General street-grid collision applies outside those lots. Survey.cpp has eleven walk and flight route pairs. Update scripts/district_report.py with any route changes. Run scripts/test_districts.sh separately from other GPU tests. See [Phase 1](docs/phase1/README.md) for the master plan.

The user redirected LUCID toward a living city simulator. E2 audio is included in Phase 7. The game starts in free roam. See [the current controls](README.md), [district views](docs/districts/streets.jpg) and [backlog](BACKLOG.md). The previous mission notes below describe the optional mode entered with J.

The active map is unchanged. Districts.cpp adds 48 runtime mesh groups around the centre. The 2 × 2 km play boundary is enforced by Survey.cpp. The new street vertices carry green zero to disable sampled flooding and contact masks outside the centre. Keep the ProceduralMeshComponent plugin and the matching M_road asset. The district map uses M and number keys 1–5. See build/ue/pre-living for partial local backups. The new district tour places the camera directly at stops. It does not simulate pressing travel keys. Next, focus on distinctive streets, outer traffic and performance away from the core. The outer districts have no simulated population yet.

## Previous mission notes

**Phase 1 (*Signal Lost* P0), Phase C (P1 polish), and Phase D (P2 survey/exploration tools) are implemented and verified in Unreal Engine 5.9.0.** Active map remains `/Game/BayCity_04/EastMarket` (no map rebuild; `StormPair.uasset` imported and `M_road.uasset` refreshed headless via `-RefreshRoadPair`). Backups live in `build/ue/backup-phaseD-20261226-022401/` and `build/ue/backup-phase1-20261226-013103/` (plus untouched `build/ue/before-gameplay/`).

**Changed files:**
- New: `unreal/Source/LUCID/SignalLost.h` (pure C++17 mission state, stage transitions, `R01–R11` radio table, anomaly log constants) and `tests/signal_lost.cpp` (standalone unit test suite covering both endings, all 16 circuit masks, out-of-order gauges, prerequisites, and reset).
- Updated: `unreal/Source/LUCID/Survey.h`, `unreal/Source/LUCID/Survey.cpp`, `unreal/Source/LUCID/CityMotion.h`, `unreal/Source/LUCID/CityMotion.cpp` (active `LayoutMode` queries, parked/moving car crown contact, `Q` live switch, `Wheel`/`[` `]` storm seeking, `RMB` zoom + ray-marched scanner, `F` drone flight with railway deck bounds/safe landing/rain recentering/visibility boost, `G` minimax 15:00 comparison modal, plus Phases B & C), `unreal/Tools/survey_data.py`, `material_spec.py`, `Shaders/road.hlsl`, `build_level.py` (`-RefreshRoadPair`), `check.py`, `unreal.sh` (`LUCID_PROP_CAPTURE=1`, `LUCID_MISSION_CAPTURE=1`, `LUCID_PHASED_CAPTURE=1`), `BACKLOG.md`, `README.md`, and this handover.

**Shipped controls:** `WASD`/mouse/`Shift`/`Space` move, `E` hold (`0.7 s`, 4.5 m) on gauges / press (`2.8 m` + facing + LOS) on props, `L` field flashlight, `Q` switch raised/level Canal Avenue live, `Wheel` or `[` `]` seek storm (`±15 s`, pauses replay), hold `RMB` zoom & remote street scanner, `F` drone launch/land (`Space`/`C` alt, `Shift` boost), `G` 15:00 minimax comparison panel, `1–4` toggle relay circuits, `1`/`2` (or `A`/`B`/arrows) pick dispatch priority, `Enter` verify/confirm/continue, `Tab` Field Notes, `Esc` close modal before quitting, `H` hide HUD, `T` visual weather, `P` flood replay, `Home` respawn/land keeping progress, `R` full mission restart.

**Verification logs (26 Dec 2026):**
- `.venv/bin/python -m pytest -q tests` → **17 passed** (0.33 s)
- `./unreal.sh --check` → **34 shaders OK**, 636 meshes, 2,195,847 triangles, East Market 83.3 mm
- `g++ -std=c++17/-std=c++20 -Wall -Wextra -Wpedantic -Werror -O2 tests/signal_lost.cpp` → **PASS**
- `g++ -std=c++17 -Wall -Wextra -O2 tests/traffic.cpp` → **PASS** (300 s, no overlaps)
- `./scripts/build_unreal.sh` (`-MaxParallelActions=3`) → **Succeeded** (6.29 s)
- Visible 1080p full survey + audio baseline before edits (`build/ue/survey-20261226-013119.log`): **71.36 FPS**, p95 **15.46 ms**, max **16.13 ms**, 0/1290 > 33.33 ms.
- Visible 1080p full survey + audio after Phase 1 (`build/ue/survey-20261226-020822.log`): **71.16 FPS**, p95 **15.52 ms**, max **16.34 ms**, 0/1290 > 33.33 ms (`WALK TEST PASS mask=7` covering all Items 6–10 checks, `TRAFFIC PASS`, `INPUT PASS`, high detail at 100% scale; post-run GPU **70.62°C**, **19 / 4096 MiB** VRAM).
- Visible 1080p full survey + audio after Phase C (`build/ue/survey-20261226-021656.log`): **71.50 FPS**, p95 **15.52 ms**, max **17.27 ms**, 0/1290 > 33.33 ms (`WALK TEST PASS mask=7` incl. flashlight & Phase C component checks, `TRAFFIC PASS`, `INPUT PASS`, high detail at 100% scale; post-run GPU **69.25°C**, **19 / 4096 MiB** VRAM).
- Visible 1080p full survey + audio after Phase D (`build/ue/survey-20261226-023030.log`): **71.78 FPS**, p95 **15.38 ms**, max **16.05 ms**, 0/1290 > 33.33 ms (`WALK TEST PASS mask=7` incl. `Q` double-toggle exactness, storm seek clamps, scanner hit/sky tests, drone railway deck/landing checks, minimax `78.96 mm` check; post-run GPU **68.91°C**, **19 / 4096 MiB** VRAM).
- Visual captures inspected in `unreal/Saved/Screenshots/LinuxEditor/`: `Prop0–7.png`, `Mission0–5.png`, `Walk249/270/286/798/929/1335.png`, and `PhaseD0–4.png` (Raised vs Level crown switch, `RMB` zoomed scanner `120.9 / 35.5 mm`, aerial Canal Avenue drone view, `G` minimax comparison).

**Known limitations / deferred:**
- Still runs via the UE 5.9 editor installation (`./unreal.sh`); not yet packaged.
- Procedural audio cues are silent during automated capture/benchmark flags and should be volume-checked by ear during a manual playtest.
- Phase E backlog items (road reflection continuity, East Market pedestrians, traffic turns/lane changes/pedestrian yielding, street ambience/bus-stop passengers) remain unimplemented.
- **Historical task:** Optional manual playtest of `./unreal.sh`, then begin Phase E (road reflection continuity or East Market pedestrians).

---

## Previous handover notes (reference)

The goal is an immersive, realistic city that rewards exploration and sustains at least **30 FPS** on the user's laptop. Preserve wet lighting and visible detail. The user previously reported falling below the street and found purely cosmetic improvements hard to see. Verify camera and collision in play and capture comparable views when changing visuals.

## Run the working version

From the project root, use the following commands individually.

| Command | Purpose |
| --- | --- |
| `./unreal.sh` | Play East Market via UnrealEditor -game. Also available as LUCID — East Market (UE5) on the desktop. |
| `./unreal.sh --editor` | Open the project in the editor. |
| `./unreal.sh --light` or `./unreal.sh --lumen` | Compare rendering profiles. Keep the normal launch as the performance reference. |
| `./scripts/build_unreal.sh` | Build the Linux Development editor module with three parallel jobs. The launcher also rebuilds stale C++ automatically. |
| `./unreal.sh --check` | Offline scene and shader checks, including glslc and spirv-val. Still compile and run Unreal. |
| `./play.sh` | Run the earlier Godot version for gameplay reference. |

- The installed editor is `.tools/ue5/Engine/Binaries/Linux/UnrealEditor`. Overrides are `UE_ROOT` and `UE_EDITOR`. Project [LUCID.uproject](unreal/LUCID.uproject) uses the LUCID C++ module, Geometry Scripting and editor scripting plugins. The UE launch currently depends on the editor installation.
- Active map `/Game/BayCity_04/EastMarket` lives in `unreal/Content/BayCity_04/EastMarket.umap`. Confirm `unreal/Saved/BayCityMap.txt` and both map entries in [DefaultEngine.ini](unreal/Config/DefaultEngine.ini). The launcher falls back to config. Game mode is `/Script/LUCID.SurveyMode`. Preserve earlier BayCity maps.
- Linux host runs Arch, Niri/Wayland, i5-11400H, about 23 GiB usable RAM, RTX 2050 with 4 GiB VRAM, Vulkan SM6. No new installation needed for this work. Check free space before large imports. The user is managing disk space and can assist if sudo is necessary.
- **Protect local work.** At inspection master had no commits and the project was untracked. Avoid Git cleanup or destructive resets. Ignored directories include the engine, virtual environment, build outputs and Saved. The local backup has flat copies of Survey and CityMotion headers and sources, build_level.py, material_spec.py, check.py, survey_data.py, road.hlsl and M_road.uasset. It excludes the map, textures, Traffic.h and config. Back up any additional files before editing assets in place.
- [README.md](README.md) and [Unreal notes](unreal/README.md) describe the playable builds. The original downloaded blueprint was explicitly discarded. The weekend concept, web page and separate City Sim idea are historical. Keep development in Unreal.

## What players can do today

Walk from the intersection to East Market, West Station and Harbor Exchange. Hold E near an unlogged gauge. The HUD tracks three readings and compares recorded depths. The current exercise ends with information. The proposed mission adds a decision with consequences the player can inspect.

| Input | Current behavior |
| --- | --- |
| WASD, mouse, Shift, Space | Walk, look, sprint, jump |
| E | Hold 0.7 seconds within 4.5 m of an unlogged gauge |
| Tab, H | Guide and readings, hide HUD |
| P | Replay 15 simulated minutes in two real minutes and hold at the end. Press again to restore minute 12. |
| T | Cycle Auto, Downpour, Break and Drizzle. Visual weather is separate from recorded water levels. |
| Home, R, Esc | Recover at spawn with readings intact, restart survey, quit |

The street scene has 636 meshes, about 2.2 million unique triangles, nine materials and seven level textures. Shops use parallax interiors and cannot be entered. Facades have varied windows, balconies, recessed doors and awnings. There are 338 shop downlights and 1,729 shelter entries including the railway. Default rendering uses adaptive resolution, TAA and screen-space reflections with Lumen off.

There are 72 parked vehicles across four models, 120 moving vehicles on 12 straight lanes, a 36-second signal cycle and a five-coach metro on a 55-second loop. Nearby traffic gets richer lighting, spray and audio. Cars queue, yield to the walker and slow in water. Train and tire sounds are spatial. See [fleet generator](unreal/Tools/fleet.py), `artwork/BayCityFleet.blend`, [taxi](docs/fleet/taxi.png), [sidewalk](docs/architecture/sidewalk.png) and the [older silent traffic clip](docs/bay-city-traffic.mp4).

## Gameplay plan and acceptance criteria

**Mission concept.** Scout flooded streets, collect three field readings on foot, then recommend a road layout. Make the tradeoff visible before the player commits. A level avenue reduces the worst flooding across the three gauges, but raising the avenue protects West Station. Use the recorded data to explain both outcomes.

1. **Compare the avenue with Q.** Keep location, heading, storm time and logged readings. Switch the crown geometry and water together. Update walking height, wading, depth displays, parked and moving vehicle contact, pitch, lights and traffic speed. Cancel partial interactions on a mode change. Test both directions while standing, jumping, driving traffic through the transition and replaying rain. Switching twice must return to the original surface without accumulating offsets.
2. **Inspect water with right mouse.** Zoom and sample the point under the reticle from the actual camera on foot or in flight. Show raised and level depths in mm, current time and the difference. March along the ray, bracket the road or water crossing and refine it. Many batched meshes lack collision. Explicitly reject obstructed rays, walls, sky, sidewalks and off-map hits. Clear stale readings. Remote inspection must never award an E interaction.
3. **Scout by drone with F.** Launch from a clear spot. Use WASD, Space to climb, C to descend and Shift to boost. Use a smooth camera without head bob or ground snapping. Check building bounds, awnings, rail deck, map edges and altitude. Refuse unsafe landings on cars, poles, roofs or tracks and offer a nearby safe street or Home recovery. Keep traffic from yielding to an airborne camera. Recenter rain around the camera and check visibility from above. Current distances around 255 m for roads, 125 m for road displacement, 115 m for props and 238 m for trim need flight testing.
4. **Seek through time.** Wheel or brackets step through frames 0–30, pause replay and clamp at the ends. Keep the clock, water, scanner and both layouts synchronized. Preserve P and T behavior. Label weather separately so the player understands why changing rain does not recompute the flood.
5. **Make a recommendation.** At mask 7 show both layouts at a clearly labeled fixed time of 15:00. Suggested objective is to minimize the largest depth among the three gauges. Q previews, Enter confirms, Tab returns to exploration. Show the worst location, improvement in mm and the cost at West Station. Offer retry and an alternate station-protection objective. Compute results from the data regardless of replay time or visit order. Handle ties and repeated input. Home keeps progress, R clears it.
6. **Close the loop.** Teach the next relevant control in context, keep H usable for recording, give the three gauges distinct physical silhouettes and identifiers, and ensure prompts work at lower resolution. Update controls, automated checks and the backlog with actual shipped behavior.

### Code and data guide

- [Survey.cpp](unreal/Source/LUCID/Survey.cpp) contains Bay helpers, ASurveyWalker and ASurveyHUD. Search for BeginPlay, ResetWalk, Blocked, Step, CalcCamera, Depth, Target, Sample, SetDetail, UpdateScale, Weather, Tick, Verify, RunRoute and DrawHUD. Tick polls EKeys directly. Verify currently runs before Motion is created. Test integrated traffic separately.
- [CityMotion.cpp](unreal/Source/LUCID/CityMotion.cpp) handles vehicle and train presentation. [Traffic.h](unreal/Source/LUCID/Traffic.h) contains standalone traffic logic. Audit every Bay::Ground and Depth call. Depth currently defaults to layout 0. Keep independent explicit layout queries for comparisons alongside active-world queries.
- Unreal uses cm with X north, Y east, Z up. Spawn is X −6100, Y 195. Eye height 174 cm, FOV 92°. Walking uses manual boxes and 16 cm substeps with absolute X and Y at most 31300 and Bay::Edge at most 1250. Ground includes slope `0.002Y + 0.00055X`, crown `32 * (1 - smoothstep(300,900,abs(Y)))` and curb `15 * smoothstep(867,912,Edge)`. Remove only the crown for level mode. Flight needs separate vertical obstacle handling.
- `game/city.bin` and `unreal/Content/Survey/depths.bin` contain the same little-endian float32 depths in metres, shaped `[2,31,128,128]`. Layout 0 is raised, 1 is level. Grid spans 640 m at 5 m spacing. Sample bilinearly at `u = Y/500 + 63.5` and `v = -X/500 + 63.5` and interpolate time. Frame 24 is 12:00, frame 30 is 15:00. This is a synthetic closed-boundary model for gameplay, unsuitable for real hazard predictions.

| Gauge | Bit | UE X, Y in cm | 12:00 raised / level mm | 15:00 raised / level mm |
| --- | --- | --- | --- | --- |
| East Market | 1 | −3250, 2250 | 83.26 / 30.03 | 107.09 / 37.67 |
| West Station | 2 | 4750, −2250 | 12.25 / 29.54 | 13.46 / 37.37 |
| Harbor Exchange | 4 | 12750, 1750 | 93.06 / 29.33 | 116.63 / 36.88 |

At 15:00 the proposed minimax objective favors level by about 78.96 mm. West Station alone favors raised by 23.91 mm. Use these as regression examples. Sampling at the walker's interaction position can differ from sampling the gauge center.

### Road shader dependency

The CPU has both histories. [survey_data.py](unreal/Tools/survey_data.py) currently exports only the raised history to Storm.png. [build_level.py](unreal/Tools/build_level.py) reuses an existing Storm asset, so replacing a PNG alone can silently retain old data.

- Suggested solution is a new StormPair atlas with R raised and G level. Keep 1024×512, four columns by eight rows of 128² tiles, 31 frames plus the last duplicated. Linear encoding at 0.0006 m per code covers both observed peaks below 0.142 m. Disable sRGB and mips, use TC_VECTOR_DISPLACEMENTMAP and verify both channels after import.
- Wire the texture and layout scalar through [material_spec.py](unreal/Tools/material_spec.py), the importer and dynamic material updates. In [road.hlsl](unreal/Tools/Shaders/road.hlsl) use the same channel for surface shading and vertex displacement. The mesh already includes the raised minute-12 water surface. Suggested vertical delta in cm is `100 * (max(0, newDepthM - .012) - max(0, Tint.r * .12 - .012))` plus `-32 * crownFactor` in level mode. Check distant displacement cutoff and adjoining curb seams. Preserve the original binary data.
- Extend [check.py](unreal/Tools/check.py) to decode both histories and test frame boundaries. Compare visual waterlines to CPU samples and check for channel swaps, filtering across atlas tiles and stale materials.
- Godot references are [city.gd](game/city.gd) for toggle_drone, switch_world, change_time and sample_gauge, [scenery.gd](game/scenery.gd) for flight_open and flight_floor, [land.gd](game/land.gd) for probe and surface_gap, and [hud.gd](game/hud.gd) for scope_panel. Godot uses metres east/up/south. Its 15 m launch, 23/54 m/s speeds and 230 m ceiling are starting values to test against UE visibility.

## Build and import traps

C++ changes need only a module rebuild. Shader source edits require refreshing imported materials. Close the editor and save copies of affected assets before in-place refreshes. The following flags belong to the Unreal editor Python invocation, not the launcher. Inspect `build/ue/motion.sh` for the local example and confirm paths first.

- `-RefreshMotion` updates road, vehicle and lamp materials. `-RefreshWeather` covers road, shop, facade, trim and signs. Other paths include `-RefreshGlass` and `-RefreshFleet` with `-RebuildCars`. For a new atlas ensure the refresh actually imports and binds the new texture. Inspect save messages and launch normally on Vulkan after a headless refresh.
- For geometry changes run `./unreal.sh --prepare` before `./unreal.sh --build`. Preparation extracts the seeded Godot layout through `unreal/Tools/extract.gd` and prepare.py into `build/ue/BayCity/scene.json` and related assets. Build can reuse stale staged output. It creates a versioned map through build_level.py. Check both map pointers after saving.
- The previous import stopped at mesh 566 of 636 with exit 143 and was recovered successfully. `build/ue/resume.log` records the completed _04 save, 72 aligned cars and 338 downlights. `unreal/Saved/Import.log` is incomplete. **Do not rerun the one-off resume.sh or resume.py against the finished map.**

## Regression and performance checklist

Run from the root. Use a visible session with audio for the representative route.

```bash
.venv/bin/python -m pytest -q tests
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/traffic.cpp -o build/ue/traffic-check
build/ue/traffic-check
./scripts/build_unreal.sh
LUCID_WINDOW=1 LUCID_AUDIO=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_FULL=1 ./scripts/test_survey.sh
```

**Recorded baseline** from `build/ue/survey-20261224-113743.log` on 24 December, before gameplay changes. WALK TEST, INPUT and TRAFFIC passed. The visible 1080p run with audio, rain and traffic measured 1,290 frames after warmup.

| Segment | Mask | FPS | p95 ms |
| --- | --- | --- | --- |
| East Market | 1 | 68.96 | 15.80 |
| West Station | 3 | 71.22 | 15.00 |
| Harbor Exchange | 7 | 74.40 | 15.25 |
| Full | 7 | 72.00 | 15.37 |

Maximum 16.63 ms, zero measured frames above 33.33 ms. This short run excludes startup, recording, sustained heat and future aerial views. Fixed simulation steps differ from measured wall time. Benchmark mode can mute audio. Check a longer rain-heavy session on the laptop before claiming sustained performance.

- Verify masks 1 → 3 → 7 and all three PASS lines. Test reverse order, interrupted hold, repeated interaction, Home and R. Check sprinting into corners, jumping at the curb, parked vehicles, rail supports and recovering from an invalid position.
- Add an aerial route and scanner tests. Include low flight under rail, roof clearance, no-hit rays, landing beside traffic, mode changes during replay, both endpoints, and scoring with different clocks. Watch for drone-induced vehicle stops and sudden detail loss.
- Capture separately with `LUCID_CAPTURE=1 LUCID_FULL=1 ./scripts/test_survey.sh`. Look in `unreal/Saved/Screenshots/LinuxEditor`. Architecture and fleet capture switches are `LUCID_ARCH_CAPTURE=1` and `LUCID_FLEET_CAPTURE=1`. `scripts/capture_traffic.sh` is the FFmpeg traffic capture helper. Keep capture overhead out of baseline measurements.

## Remaining city backlog

The current task list lives in [BACKLOG.md](BACKLOG.md). Old mission notes above predate the free-roam build.

- [ ] Handle prolonged road blockages and general lane changes outside service bays.
- [ ] Improve road reflections when buildings leave the screen. Shop glass already uses a facade fallback. Measure cost on the 4 GiB GPU.
- [ ] Review ambient, shop, engine and survey cue levels by ear in an ordinary play session.

When handing off again, record the active map, changed assets, implemented controls, test log and remaining issues. Update the resume line in BACKLOG.md to reflect the next actual task.
