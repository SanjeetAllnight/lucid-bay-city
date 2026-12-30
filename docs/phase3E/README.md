# East Market · Phase 3E

In free roam, **M → 1** places you at the south entrance to Lantern Arcade. Walk north through the covered shops toward the elevated platform. The food stalls line the east–west lane. Turn around at the arrival point to see the Palace cinema across the road. The district directories show compass directions to the four neighbouring districts.

**Home** still returns you to the original Canal Avenue starting point. During Signal Lost, **M → 1** returns to that same mission start. The three gauges, cabinet, relay, terminal, flood data and existing West Station corridor remain in place.

## Layout

- [EastMarket.inl](../../unreal/Source/LUCID/EastMarket.inl) creates Lantern Arcade at (0, 4) and Palace Lane at (−1, 4). The upper buildings retain the imported facades and roof trim. New ground floors have two crossing passages per block, stalls, illuminated storefronts, signboards, lanterns and shelter.
- [Districts.cpp](../../unreal/Source/LUCID/Districts.cpp) adds batched shopfronts and projecting neon strips to the other East Market towers with missing street-level shops. The original inner blocks keep their authored storefronts.
- Market Station has a lit platform, support bays and signs. The existing elevated train passes through. West Station has matching identification on its girders. The rail deck blocks drone descent along its full length. Car collision applies beneath the platform. Boarding, timetable simulation, transactions and entering the cinema or shops remain outside this phase.
- [Survey.cpp](../../unreal/Source/LUCID/Survey.cpp) selects the appropriate travel point for free roam or the mission. The new benchmark adds a walk into the arcade and a drone pass along the cinema street. The original East Market walk and flight still start on Canal Avenue.

## Assets

The two [market trim assets](../../unreal/Content/EastMarket/) are derived from the project's original mesh buffers. The importer removes ten base triangles from each, remaps the remaining indices and keeps the vertex data and actor origins. The original assets remain available. At runtime only the two matching static mesh components use replacements.

The generated files are included. If either is missing, restore the matching BayCity mesh buffers in `build/ue/BayCity` with `./unreal.sh --prepare` and run the following with the editor closed. Existing variants are skipped.

```bash
.tools/ue5/Engine/Binaries/Linux/UnrealEditor "$PWD/unreal/LUCID.uproject" -MarketRoofs -NoSplash -NoSound -NoSourceControl -NoLiveCoding -nullrhi -unattended -stdout -FullStdOutLogOutput "-ExecutePythonScript=$PWD/unreal/Tools/build_level.py"
```

## Checks

Run the GPU checks individually.

```bash
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/city_plan.cpp -o build/ue/test-plan
build/ue/test-plan
.venv/bin/python -m pytest -q tests
LUCID_FIXED_100=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_AUDIO=1 LUCID_WINDOW=1 ./scripts/test_survey.sh
./scripts/test_districts.sh
./scripts/capture_market.sh
```

The survey checks passage widths at 25 cm intervals, shelter, stall collision, the arrival and launch point, overhead clearance, station access and the full Signal Lost route. [Measurements](measurements.md) cover all eleven walk and flight pairs.

The verified pre-edit archive is in `build/ue/pre-3E-1798316478/`. Check with `sha256sum -c SHA256SUMS` there and extract project.tar into an empty directory for recovery.

The full survey passed in `build/ue/survey-20261227-020300.log`. The corrected 27 m market walk and both flight profiles completed in `build/ue/city-20261227-020337/`. One frame on the fixed Lantern Quay walk took 34.46 ms. The market routes met budget. The experimental incremental collection option is off by default pending separate evaluation.
