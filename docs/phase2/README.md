# Alder Court · Phase 2 architecture kit

In free roam, open **M** and select **2**. Turn right from the Exchange Square arrival view toward Alder Court. Cross the intersection diagonally to the southwest and enter from either side. The passages meet at a bronze inlay. The centre is open for drone launch and landing. The shops have parallax interiors and non-interactive doors.

## Asset record

The demonstration replaces the single generated building at grid (8, −1). Its centre is 647.5 m north, 40 m west. The 62 m slab and road tile remain part of the original generator. All four buildings are built from original procedural geometry in [CourtKit.cpp](../../unreal/Source/LUCID/CourtKit.cpp). It uses the project's existing Unreal materials M_trim, M_facade, M_lamps and M_shop and engine text. No external asset packages or new texture dependencies were added. The source is editable project C++ and follows the project licence.

| Family | Dimensions and materials | Assembly |
| --- | --- | --- |
| Alder 08 | Six by six bays, five brick floors plus two recessed floors over retail | Bronze accents and balconies |
| North Exchange | Seven by six bays, eleven office floors plus five recessed floors over retail | Vertical zinc fins and cool light |
| Linden Cafe | Six by six bays, four floors over retail | Limestone piers, muted green canopy |
| The Bindery | Six by seven bays, six masonry floors plus one recessed floor over retail | Dark metal trim and balconies |
| Shopfront | Approximately 2.97 m per bay, a 2.01 m canopy projection | Recessed entrance, transom, door pulls, window groups and illuminated fascia |
| Streetscape | Four 2.57 m paths, curb stones, drainage and corner pads | Slatted seats, waste bins, bollards and lamp posts |
| Landscape | Twelve planted trees with deterministic branches and foliage | Trunk and planter at ground level, separate crown volume above |

The bottom centre of a building is relative to the lot centre, in centimetres. The local facade frame runs horizontally across each wall, out from the building and vertically upwards. Blocks follow the established X/Y grade. Storeys use the 3.45 m grid. The trim material uses aggregate, run-off, joints and wetness-dependent roughness. Shared shop UVs now orient the interiors upright on the procedural street grid.

## Reuse and limits

[DistrictBatch.h](../../unreal/Source/LUCID/DistrictBatch.h) contains shared mesh assembly and [CourtKit.h](../../unreal/Source/LUCID/CourtKit.h) defines this location and occupancy queries. The kit keeps structural silhouettes, intermediate forms and nearby fittings in three separate components with nominal cull distances of 580, 210 and 105 m. Labels have a 95 m cutoff and local spotlights fade near 85 m. The visible distances depend on engine scalability. The smallest fittings and pools of light do not cast dynamic shadows.

The three layers add seven nonempty mesh sections and respectively 4,286, 74,452 and 32,280 triangles. The existing district batch now reports 210,460 triangles excluding those layers. Distance culling does not release the geometry. Before instantiating more blocks, move repeated plants and furniture to instances and profile memory, lights and primitive counts. Do not multiply the complete kit across every lot. More than one court also needs a spatial lookup in place of the single-lot movement override.

Ground and flight use 107 conservative obstacle volumes. Roof and canopy bounds prevent landing through overhead structures. Rain shelter follows the 16 shopfront awnings. Small fittings are decorative. These are gameplay bounds, not general rigid-body collision. Flight outside this demonstration block retains the previous district rules.

## Validation

- Run `./scripts/capture_court.sh` for nine local inspection poses in build/ue. No image files need to be committed. The visual check covers both entrances, the crossing, a rooftop view, close shop glass and the street approach.
- Run `LUCID_FIXED_100=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_WINDOW=1 LUCID_AUDIO=1 ./scripts/test_survey.sh` for collision, shelter, drone launch and landing, traffic and mission tests. It requires COURT PASS. The test samples both pedestrian axes at 20 cm intervals and checks overhead obstructions separately.
- Run `./scripts/test_districts.sh` for the [performance checks](measurements.md). The five original district stops are unchanged. The extra route walks through the court from the west, then flies east over the block. These are short tests with the current population.
- The verified pre-edit archive and SHA-256 manifest are in `build/ue/pre-phase2-20261226-045204/`. Use the [Phase 1 extraction method](../phase1/README.md#reproduction-and-recovery) with that directory. Keep the existing UE installation. The active map and saved material assets were not replaced.
