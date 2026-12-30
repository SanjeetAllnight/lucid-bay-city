# Phase 5A · District fleet

**Historical checkpoint.** The current [vehicle models, material and rebuild steps](../../realismDevelopment.md#vehicle-realism) supersede this import procedure. The current importer updates existing mesh geometry in place.

The 120 moving vehicles share eight models. The 94 additional curbside vehicles include a route-specific bus beside each shelter, a taxi at each rank and a vehicle at each parking or loading bay. The five bus variants share one body. The 14 mesh packages include the original four designs with new detail levels.

| District | Route | Landmark vehicle | Local mix |
| --- | --- | --- | --- |
| East Market | M1 | Panel van | Cabs, deliveries and compacts |
| North Heights | N2 | Garnet fastback | Saloons and premium crossovers |
| Foundry East | F3 | Ribbed box truck | Commercial vehicles |
| Southbank | Q4 | Long-roof estate | Estates, compacts and taxis |
| West End | W5 | Hatchback | Small cars and family vehicles |

## Assets and runtime

[DistrictFleet.blend](../../artwork/DistrictFleet.blend) is an editable geometry copy. [district_fleet.py](../../unreal/Tools/district_fleet.py) and [fleet.py](../../unreal/Tools/fleet.py) generate the meshes. The UE assets live in [DistrictFleet](../../unreal/Content/DistrictFleet). The script `./scripts/import_district_fleet.sh` imports missing meshes, sets four native LODs and updates the separate vehicle material. Existing meshes retain their geometry on reimport. Use an empty destination on a working copy for a clean geometry rebuild. Run `./blender.sh -b -P scripts/fleet_blender.py -- --district` to refresh the editable copy from the generated geometry. Blender materials approximate the in-engine finish.

[Fleet.h](../../unreal/Source/LUCID/Fleet.h) stores dimensions, lamp mounts, wheel radii and model mixes. [CityMotion.cpp](../../unreal/Source/LUCID/CityMotion.cpp) positions the fleet, uses six pooled lighting and sound slots and registers parked vehicles in the street collision grid. The original baked district vehicles remain in the level. The walking, launch and landing paths share the new parked bounds.

The original circuits still govern the moving vehicles. Buses and freight trucks remain stationary until Phase 5B supports long bodies. Reserve turning clearance and adjust front and rear stopping offsets before enabling them. Keep the curb occupancy and service stops in sync with [RoadNetwork.h](../../unreal/Source/LUCID/RoadNetwork.h). The current parked placements are deterministic. No simulated passenger service is running.

## Focused review

The optional `LUCID_DISTRICT_FLEET=1 ./unreal.sh --preview` captures six in-game views in `unreal/Saved/Screenshots/LinuxEditor/DistrictFleet*.png`. The traffic logic check is `tests/traffic.cpp`. Recovery sources are in `build/ue/pre-5A/code.tar`. The old city map and its original vehicle assets are unchanged. No performance benchmark was run.
