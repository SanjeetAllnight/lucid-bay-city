# Phase 1 · Bay City master plan and technical baseline

**Historical snapshot.** Phase 1 was approved. The [Phase 2 demonstration block](../phase2/README.md) now occupies the proposed test lot.

**Review scope.** This phase establishes what exists, where future work fits and how to tell if it breaks the city. The layout reservations are proposals. They have no effect on the visible buildings, road geometry or water simulation. Phase 2 construction requires a separate review decision.

[Roadmap](../../DevelopmentPlan.md) · [Measurements](measurements.md) · [Existing street views](../districts/streets.jpg) · [Current travel map](../districts/map.png)

![Bay City district boundaries, roads, travel stops and reservation sites](master-plan.svg)

## Read the map

The map uses the same coordinates as the game. North is up. The five numbers correspond to M then 1–5. The roads exist on the current grid. Their functional classifications and the coloured lots are proposals. The square outlined in gold is the only area with recorded flood data. The operating limit is 1,000 m in each direction from the origin. A perimeter of additional scenery extends beyond this limit.

### Location decisions

All coordinates below are in metres, north first and east second. The proposals preserve all imported buildings and current travel stops. The 23 reservations are stored in [CityPlan.h](../../unreal/Source/LUCID/CityPlan.h) as block indices. They remain occupied by ordinary buildings until their turn in Phase 3.

| District | Land and access | Transition |
| --- | --- | --- |
| East Market | Retain the three gauges, cabinet, relay, terminal and West Station rail corridor. Use existing station and market signs as landmarks. Reserve the station approaches for pedestrians and transit. | Keep the original survey and skyline intact. Repair the outer shell's missing street detail before adding more central towers. |
| North Heights | Tower on (9,0) centred at (727.5,40). Plaza on (8,0) faces the arrival stop. Keep the northbound avenue clear. | Step up from medium office blocks to a slim tower. Leave a view through the plaza. |
| Foundry East | Freight yard on (0,9), depot on (1,9). Put loading access on the eastern service edge at east 800 m. | Transition via workshops and wholesale businesses. Keep freight gates off the main pedestrian crossing. |
| West End | Park on (−1,−10) and (0,−10). School on (−1,−9). Use the shared local street for a raised crossing. | Step down towards two landscaped blocks. Keep the through street between them until circulation is revalidated. |
| Southbank | Reserve eight quay blocks at i=−10 and eight inlet blocks at i=−11, from east −320 to +320 m. Keep crossings at east ±160 m as proposed bridges. | Step buildings back from the quay. Add a continuous walking route, accessible ramps and water barriers before opening the bank. |

The Southbank proposal is an urban inlet with a southern bank. Sixteen lots will change. Phase 3D must explicitly reroute the intersecting streets and update collision, landing, visibility and edge protection together. The walkable grid currently assumes uninterrupted streets. The inlet has no hydrological link to the downtown dataset.

### Transport and pedestrian structure

- **Arterials.** Carry cross-city routes every eighth street. The north–south spines are at east −640, 0 and +640 m. The east–west spines are at north −672.5, −32.5 and +607.5 m. Keep major through movements, buses and signalised crossings here. The inlet proposal diverts the southern end of the central spine to its bridges.
- **Collectors.** Use the other multiples of four streets as district feeders, with loading and transit bays set back from junctions. Place transit stops on the far side of crossings and preserve room for queues.
- **Local access.** Use other streets for front doors, parking and slower local trips. Prioritise continuous sidewalks. Avoid parking or advertising in the first 10 m of a corner. This is a proposed design rule for new blocks.
- **Walking routes.** Connect each numbered stop to the nearest reserved site via the sidewalk, then link the plaza to the station, the school to the park, and the quay to both bridge approaches. Plan a 2 m clear strip at offsets 9.5–11.5 m from the street centre. Check against actual posts, doors and curb cuts before generating paths. Keep waiting areas separate from through movement.
- **Junctions.** Future routing should use directed lane links, curb nodes and explicit crosswalk occupancy. Today's 36 s cycle has only 4 s of walk indication. Crossing 18 m at 1.2 m/s takes 15 s before any safety margin. Separate permission to enter from time to clear. Confirm the last pedestrian has exited before releasing conflicting vehicles. Coordinate Traffic.h, CityMotion.cpp, the lamps shader and tests. Do not spawn crossing NPCs until drivers can yield to multiple occupants.
- **Traffic scope.** The existing 120 vehicles run on 12 straight lanes with 800 m wraparound. Simulating more cars on those same lanes would leave most outer roads empty. Replace visible wraparound with connected routes in Phases 4–5. Keep current traffic and the five-coach metro as regression cases.

## Technical audit

- **Runtime.** UE 5.9.0 on Linux, Vulkan SM6, native C++ module. The launcher selects /Game/BayCity_04/EastMarket. Free roam and optional Signal Lost use the same pawn. Imported assets and live procedural meshes coexist. No level or material rebuild was needed.
- **Ownership.** The active imported mesh set has 636 meshes with 2,195,847 triangles in staging. The 28 × 28 generation grid covers 784 lots including the scenery margin. Road decks skip the imported 640 m square. Sidewalks skip 72 imported blocks. Buildings skip a larger ring of 144 imported facades. This leaves 720 procedural road tiles, 712 slabs and 640 building lots. The imported road mesh count differs from the 64 skipped road tiles because the importer partitions around offset intersections.
- **Geometry cost.** The generator creates 48 resident components in groups of up to 4 × 4 blocks, 216 nonempty material sections, 421,600 vertices and 210,800 triangles. Section vertex and index payload is 66,612,800 bytes (63.5 MiB). This estimate excludes allocator slack, temporary batch arrays, render proxies and GPU copies. Sections are not measured draw calls. The initial instrumented runs spent 63–67 ms in the synchronous build call at startup.
- **Visibility.** A group is roughly 320 m across and the component cull distance is 580 m. Imported road components use 255 m on foot and 360 m in flight. Some street details drop sooner. Groups remain allocated after culling. Check street ends and aerial cuts for abrupt changes. The launcher disables texture streaming and keeps Lumen off by default.
- **Movement constraints.** Collision uses mathematical streets and obstacle boxes. A walker is confined to 12.5 m from the nearest street axis. Flight uses a 12 m corridor below a conservative 180 m obstruction height over blocks. These proxies can block open spaces and low rooftops. Plaza, park and waterfront work must introduce walkable polygons and height-aware obstacles before opening those areas. The road crown tapers near the boundary in movement code. Inspect the visual seam in both layouts when touching road geometry.
- **Time and weather.** Preserve the independent 15-minute survey clock, rain control and two recorded histories. Keep the outer road vertex green channel at zero to suppress flood displacement and contact masks. The future city clock should drive light direction, sky and occupancy independently. It must leave mission scoring unchanged.
- **Memory decision.** Retain the present grouping for the demonstration block. The current unpopulated outer neighbourhoods meet the short-run budget. No evidence yet warrants a full World Partition rebuild. As surface detail grows, separate distant shells from local fittings, instance repeated props and use simpler distant geometry. Re-evaluate streaming if memory approaches 2.5 GiB, fast travel hitches or invisible groups dominate memory. Consider a bounded active neighbourhood before a larger migration.

## Reusable asset contract

[Districts.cpp](../../unreal/Source/LUCID/Districts.cpp) uses the shared district profile for floor range, facade style and industrial frontage. [CityPlan.h](../../unreal/Source/LUCID/CityPlan.h) also owns the stop coordinates, grid dimensions, imported exclusions and future land-use queries. Use the following conventions in the next phase.

1. Key assets by district, family, variation and detail level. Keep editable source under artwork and generated outputs separate. Record source, licence, metric size, pivot, material slots, collision and LOD distances with each reusable family.
2. Use cm in Unreal. Block centre is (8000i + 750, 8000j + 4000). Match the existing ground grade of 0.00055 X + 0.002 Y. Existing slabs are 62 m square, podiums 54.5 m and tower footprints 53.5 m. A typical storey is 3.45 m. Place facade modules from the ground corner with an outward normal. Keep roof, frontage and street fittings independently replaceable.
3. Preserve deterministic block seeds. Give extra decoration its own random stream so one new prop cannot reshuffle a district. Respect reserved sites and imported exclusions. Do not replace existing shop, facade, trim, road or lamp channel conventions without updating the importer and shader checks.
4. Use a detailed near version, a simplified mid-distance version and a skyline silhouette. Trial transitions at 60 and 180 m, then tune against the same walking and flight views. Keep small fixtures out of expensive shadow passes where visually acceptable.
5. Suggested Phase 2 demonstration site is a standard lot at (8,−1), beside the proposed North Heights plaza. Compare at the same camera poses, storm frame and quality. Check corner visibility, door access, rain shelter, setbacks and aerial roof detail. This site is suggested only.

## Reproduction and recovery

Run from the project root in a visible desktop session. The two district runs open and close game windows automatically. They use a 30 Hz simulation step and measure elapsed game-thread wall time. The measurements include live traffic, rain and audio. They exclude loading, warmup, teleports and screenshot encoding. The scripted aerial camera uses the normal drone visibility settings. It does not test collision during manual flight.

```sh
mkdir -p build/ue
g++ -std=c++17 -O2 -Wall -Wextra -Werror tests/city_plan.cpp -o build/ue/check-plan
build/ue/check-plan >build/ue/plan.csv
python scripts/city_plan_map.py <build/ue/plan.csv >build/ue/master-plan.svg
./scripts/build_unreal.sh
./scripts/test_districts.sh
LUCID_FIXED_100=1 LUCID_WINDOW=1 LUCID_AUDIO=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_FULL=1 ./scripts/test_survey.sh
./unreal.sh --check
.venv/bin/python -m pytest -q tests
```

**Local recovery point** — build/ue/living-phase1-20261226-044231/project.tar contains the planning document as first saved and the pre-implementation project, including the selected map pointer. There were no Git commits. The archive contains 2,840 entries, was compared to the live tree before code edits and has a SHA-256 manifest. It excludes engine installation, environments, most Saved data, caches and build products. It is local to this disk. Keep an independent copy for disk failure protection.

To inspect the old project safely, extract it into a new directory. The existing engine can be selected with UE_ROOT when building the recovered project. Do not overwrite the working directory.

```sh
backup="$PWD/build/ue/living-phase1-20261226-044231"
(cd "$backup" && sha256sum -c SHA256SUMS) || exit 1
recovered=$(mktemp -d) || exit 1
tar -xf "$backup/project.tar" -C "$recovered"
printf '%s\n' "$recovered"
```
