# West End · Phase 3C

Use **M → 5** in free roam. Walk west into the bandstand, then turn south and cross the raised zebra crossing. Walk through the pergola and turn east toward Willow School. Hearth Row, Willow Books and Hearth Bakery are across the street north of the school.

## Layout

| Lot | Place | Features |
| --- | --- | --- |
| (0, −10) | Willow Green | Copper roof and lantern, illuminated timber bandstand, lawns, hedges and seating |
| (−1, −10) | Willow Gardens | Twelve raised beds, trees, pergola and paths |
| (−1, −9) | Willow School | Three-storey brick school, covered entry, two small pitches and a tree-lined forecourt |
| (0, −9) | Hearth Row | Seven three-storey townhouses with numbered doors, gardens, a neighbourhood bookshop and a bakery |

[WestEnd.inl](../../unreal/Source/LUCID/WestEnd.inl) uses CourtKit helpers, existing Unreal materials and procedural geometry. The northern and southern parks retain the through street. Their crossing rises 15 cm with 1.8 m ramps along the road. [Survey.cpp](../../unreal/Source/LUCID/Survey.cpp) matches the walking surface to these ramps. The crossing is local to this street. [Districts.cpp](../../unreal/Source/LUCID/Districts.cpp) steps apartment blocks down toward the green and adds balconies, parapets and rooftop structures.

The four custom lots have local walk, shelter and drone volumes. The surrounding apartment blocks keep the district grid collision. The pergola has open slats. The bandstand provides shelter. Doors stay closed and the pitches are scenery. Residents and vehicle routines remain in later phases.

## Verification

Run the GPU checks separately from other GPU workloads.

```bash
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/city_plan.cpp -o build/ue/test-plan
build/ue/test-plan
.venv/bin/python -m pytest -q tests
LUCID_FIXED_100=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_AUDIO=1 LUCID_WINDOW=1 ./scripts/test_survey.sh
./scripts/test_districts.sh
./scripts/capture_westend.sh
```

The survey checks the stop, crossing height, park paths, school approach, roof clearance, terrace footprint, shelter and vertical landing. The original West End benchmark remains on the street. The additional Willow Green pair measures a 27 m approach to the bandstand and a 134.25 m flight at 38 m over both park blocks. See [district measurements](measurements.md).

The verified pre-edit snapshot is in `build/ue/pre-3C-1798315459/`. Run `sha256sum -c SHA256SUMS` there and extract project.tar into an empty directory for recovery.

## Local checks

All 17 Python tests and the offline geometry, layout and shader checks passed. The full survey, traffic, input and Signal Lost checks passed in `build/ue/survey-20261227-013734.log`. Both 1080p profiles passed in `build/ue/city-20261227-013819/`. Nine review views are in `build/ue/westend-20261227-014056/`.
