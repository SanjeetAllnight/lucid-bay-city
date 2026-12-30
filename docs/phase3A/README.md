# North Heights · Phase 3A

In free roam use **M → 2**. Walk southeast into Exchange Square. Follow the brass inlay south through the arch to Hotel Vale and Portico, then turn north to frame Meridian Tower. Cross the street to its covered lobby. Alder Court remains southwest of the arrival point.

## District

- [Districts.cpp](../../unreal/Source/LUCID/Districts.cpp) gives North Heights office podiums, grouped lobby glazing, zinc piers and narrower, offset upper floors. Towers step down toward the district edges. The existing street grid, slab dimensions and procedural seeds remain in use.
- [CourtKit.cpp](../../unreal/Source/LUCID/CourtKit.cpp) replaces the reserved lots at (8, 0) and (9, 0). Exchange Square has two buildings, a ribbed bronze arch, tree beds, benches, lamps and recessed path lights. Meridian has 47 upper floors over a lobby, four stepped tiers, a lantern and a spire reaching 190.39 m. Its silhouette has a 1.6 km draw distance. Plaza foliage and sculpture draw to 320 m, tower midrange details to 210 m and fine details to 105 m.
- The two blocks use original procedural geometry with existing trim, facade, lamp and shop materials. Entrances offer weather shelter. Glazing uses simulated interiors and doors stay closed. General office blocks retain conservative district collision. The two bespoke lots use local obstacle volumes for walking, flight and vertical descent.
- The north–south route through the arch is clear at walking and low flight heights. Fly around the ribs from the other sides. Land away from the arch, canopies and trees. The flight ceiling is 220 m.

## Checks

Run from the project root on the RTX 2050 laptop with a desktop session. Run GPU checks individually.

```bash
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/city_plan.cpp -o build/ue/test-plan
build/ue/test-plan
.venv/bin/python -m pytest -q tests
./scripts/capture_heights.sh
LUCID_FIXED_100=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_AUDIO=1 LUCID_WINDOW=1 ./scripts/test_survey.sh
./scripts/test_districts.sh
```

The nine review cameras cover arrival, both main facades, the arch and aerial views. The survey tests the promenade at 20 cm intervals, portal collision and landing, hotel footprint, lobby shelter, spire clearance and the Signal Lost route. [District measurements](measurements.md) include the original North Heights street route and two new legs at Exchange Square. The 27 m walk looks up toward Meridian. The 134.25 m drone track passes above the spire at 206 m. Measurements apply to these routes.

Local recovery point before this change is `build/ue/pre-3A-1798314420/project.tar`. Check with `sha256sum -c SHA256SUMS` inside the archive directory and extract into an empty directory for recovery.
