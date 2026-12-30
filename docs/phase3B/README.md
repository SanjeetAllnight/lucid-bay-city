# Foundry East · Phase 3B

Press **M → 3** in free roam. The western entry frames the red gantry at Freight Yard 09. Walk east between the stacks. Turn north at the white lines just before the crane rails to reach Bay Tool Works across the street. Follow the lane between its two halls under the pipe bridge. The six loading bays face the eastern service road.

## Sites and construction

- [Foundry.inl](../../unreal/Source/LUCID/Foundry.inl) uses the existing CourtKit mesh, grade, light, shelter and obstacle helpers. It generates both sites once from [Districts.cpp](../../unreal/Source/LUCID/Districts.cpp), retaining the road and sidewalk slabs. All new geometry is procedural and uses project materials and engine text.
- Freight Yard 09 occupies (0, 9). The rail gantry has a braced span, trolley, cab, suspended container and clearance beneath the beam. The cargo stacks use 6.06 × 2.44 m footprints with ribbed sides and locking bars. Trees and concrete barriers mark the perimeter.
- Bay Tool Works occupies (1, 9). The halls have high windows, roof monitors, ribbed cladding and a utility bridge. Covered dock approaches have painted guides, bumpers, bollards and lights. A smaller service jib stands beside the north hall.
- Surrounding blocks use lower workshop roofs toward the market and district boundaries. Deeper in the district, rooflights, vents, stacks and factory windows vary with the block. Existing street-grid collision still applies outside the two reserved lots.
- The cranes and cargo are static. Loading doors stay closed. The cross-street path uses the existing roads. Freight vehicle routing, workers and road changes remain separate phases.

## Verification

Run GPU checks one at a time from the project root.

```bash
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/city_plan.cpp -o build/ue/test-plan
build/ue/test-plan
.venv/bin/python -m pytest -q tests
LUCID_FIXED_100=1 LUCID_FULL=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_AUDIO=1 LUCID_WINDOW=1 ./scripts/test_survey.sh
./scripts/test_districts.sh
./scripts/capture_foundry.sh
```

The survey checks the centre and both sides of the depot link at 20 cm intervals, both east–west aisles, collision at the hoist, beam, leg, pipe bridge and stacks, vertical landing clearance and dock shelter. The original Foundry East street benchmark remains at its previous coordinates. The new Freight Yard pair measures a 27 m walk beneath the gantry approach and a 134.25 m pass at 54 m altitude. See [measurements](measurements.md) for fixed and adaptive runs.

Pre-edit backup and verified SHA-256 manifest are in `build/ue/pre-3B-1798314930/`. Check with `sha256sum -c SHA256SUMS` there and extract project.tar into an empty directory for recovery.

## Local verification record

The full Signal Lost run and input, walking, collision and traffic checks passed in `build/ue/survey-20261227-012956.log`. All 17 Python tests and the offline layout, mesh and material checks passed. Both benchmark profiles passed in `build/ue/city-20261227-013041/`. Nine final captures are in `build/ue/foundry-20261227-013303/`.
