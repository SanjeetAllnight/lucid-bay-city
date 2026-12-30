# Southbank · Phase 3D

In free roam press **M → 4** to arrive on a timber pier looking toward Tide Bridge. Walk north to the promenade, then east past the striped beacon. Cross Tide Bridge, follow the opposite bank west and return via Copper Bridge. The piers and both ends of the inlet have guardrails.

## Layout and movement

- [CityPlan.h](../../unreal/Source/LUCID/CityPlan.h) defines the 606 m by 60 m basin centred 872.5 m south. Two bridges cross at 160 m east and west. Five other streets end at piers. The complete waterfront spans eight quay lots and eight inlet lots.
- [Districts.cpp](../../unreal/Source/LUCID/Districts.cpp) cuts through the two rows of road tiles intersecting the offset basin. No road surface remains beneath the water. The old through routes now follow the banks to the two bridge decks. Southbank apartments step back above retail podiums.
- [Southbank.inl](../../unreal/Source/LUCID/Southbank.inl) generates the arch bridges, quays, lighthouse, piers, sailboats, market frontage, trees, seating, lighting and shelters. The 15 cm approaches use 4 m ramps. Ordinary apartment blocks retain street-grid collision. Waterfront structures use obstacle volumes, including the overhead bridge ties and boat masts.
- [Survey.cpp](../../unreal/Source/LUCID/Survey.cpp) matches ground height to the ramp geometry. Walking and landing reject open water even if a barrier is missed. Drones can fly over the inlet and through the arches. The channel has no connection to the downtown flood dataset. The water has animated surface ripples at a fixed level. Boats are moored scenery, doors stay closed and traffic routing remains a later phase.

## Material

The project includes [M_Inlet](../../unreal/Content/Southbank/M_Inlet.uasset). Its level surface is independent of the sloped road mesh. The material uses time and texture coordinates to perturb the normal in seven directions. To rebuild just this asset, run the following from the project root with the editor closed.

```bash
.tools/ue5/Engine/Binaries/Linux/UnrealEditor "$PWD/unreal/LUCID.uproject" -NoSplash -NoSound -NoSourceControl -NoLiveCoding -nullrhi -unattended -stdout -FullStdOutLogOutput "-ExecutePythonScript=$PWD/unreal/Tools/build_inlet.py"
```

## Verification

Run the GPU checks individually on the RTX 2050.

```bash
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/city_plan.cpp -o build/ue/test-plan
build/ue/test-plan
.venv/bin/python -m pytest -q tests
LUCID_FIXED_100=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_AUDIO=1 LUCID_WINDOW=1 ./scripts/test_survey.sh
./scripts/test_districts.sh
./scripts/capture_southbank.sh
```

The offline check samples the channel at 10 cm intervals and checks approach slopes. The in-engine test follows both banks, both bridges and all five pier approaches. It also tests open-water landing rejection, flight above the water, arch clearance, rails and the lighthouse footprint. The old Southbank street benchmark remains at the original coordinates. The new Lantern Quay legs cover 27 m on foot and 134.25 m in flight over the east bridge. See [measurements](measurements.md).

The pre-edit archive is in `build/ue/pre-3D-1798315921/`. Verify it with `sha256sum -c SHA256SUMS` from that directory and extract project.tar into an empty directory for recovery.

## Local verification record

The offline material, mesh and layout checks and all 17 Python tests passed. The in-engine traversal, input, traffic and full Signal Lost checks passed in `build/ue/survey-20261227-014647.log`. Both 1080p benchmark profiles passed in `build/ue/city-20261227-014734/`. Nine final review captures are in `build/ue/southbank-20261227-015024/`.
