# Phase 5B · Connected traffic

Open **M** in free roam. Choose a district with **↑ / ↓** and switch between bus, taxi and parking or freight with **← / →**. Blue arrows track the selected bus or taxi. Press **Enter** to pin walking directions. **Tab** switches to the opposite terminal. **Space** visits the waiting area and **E** starts a [passenger trip](../../README.md#rides-and-local-deliveries).

## Runtime

- [Traffic.h](../../unreal/Source/LUCID/Traffic.h) simulates 320 vehicles. The first 15 follow district circuits, comprising five buses, five taxis and five parking or delivery vehicles. The remaining 305 pick successive destinations. Streets are directed and the waterfront uses the road graph for detours. Quay service crosses Tide Bridge.
- Each approach has a queue. A junction admits one conflicting movement at a time in waiting order, checks the exit space and releases when the rear clears. The 52-second light cycle preserves the all-red walking interval. Drivers use right-turn pockets and pull into service bays. Departures yield to through traffic.
- [Lane selection](../../unreal/Source/LUCID/LanePlanning.inl) uses the two through lanes on 430 directed links. Drivers can keep right across straight junctions and rejoin the inner lane before a turn or a narrow street. Both ends of a change match the lane direction. During a merge, drivers keep their place in the queue. Only parallel through paths can run alongside one another. The junction reservation still applies.
- [CityMotion.cpp](../../unreal/Source/LUCID/CityMotion.cpp) passes the oriented footprints of garage vehicles to the simulation. After a vehicle has been stationary for 1.35 seconds, drivers with room may signal, pass and rejoin. They check the swept corners against other vehicles, people, the yellow line and the gutter. They continue checking as the player moves. They wait when space runs out. Moving vehicles, pedestrian crossings and red-light queues are ineligible for this manoeuvre.
- Body heading, wheel steering, indicators and lamp mounts follow the path. Six close-up effects slots remain. Rain and sampled flood depth lower target speeds. Pedestrian positions and protected crossing IDs remain available for every motion substep. The last walker releases the crossing.
- The vehicle material uses Indicator and HalfBody. Use the FleetFinish invocation in scripts/import_district_fleet.sh after changes to the shader. The pre-5B archive at build/ue/pre-5B/code.tar contains the prior source and fleet material.

## Focused checks

[Lane tests](../../tests/lanes.cpp) cover all four directions, occupied lanes, stationary and moving vehicles, pedestrians, narrow streets and a connector between two blocks. The packaged `-LaneReview` puts a stationary taxi in Foundry East and checks the passing model, signals, clearances and merge. [Transit tests](../../tests/transit.cpp) follow all ten services in both directions. The records below describe the earlier Phase 5B build.

The six-minute deterministic run in [tests/traffic.cpp](../../tests/traffic.cpp) sampled oriented vehicle footprints every 0.1 seconds. It recorded 1,482 turns, 374 arrivals including 27 return visits to service bays and no sampled overlaps. A separate loaded crossing stayed protected through a 130-second closure with two people departing in sequence. The queue resumed after both left. See build/ue/phase5B-routes.log.

Unreal built and loaded all 14 meshes and 320 vehicles. The five stop checks passed and the access sweep reported zero static obstructions in build/ue/phase5B.log. The simulation check does not measure rendered FPS or exhaustively verify collisions against scenery. No frame-rate benchmark was run.
