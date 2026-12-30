# Phase 4 · Streets and transport

Open **M** in free roam. Use **↑ / ↓** to select a district, **← / →** for the service and **Enter** to pin it. **M → Backspace** clears the pin. **1–5** retain instant travel. The five districts each have a bus stop and taxi rank. Foundry East offers loading where the others offer parking.

The map draws street connections. Follow the indicated crossings and allow for moving cars. Guidance does not detect temporary obstacles. The current traffic uses its existing circuits and the shared signal clock. The shelters and ranks do not dispatch vehicles.

## Implementation

- [RoadNetwork.h](../../unreal/Source/LUCID/RoadNetwork.h) defines legal links, lane coordinates, curved junction connectors, bay access and reverse route searches. The pier entrances exclude vehicles. Copper and Tide bridges carry through routes.
- [Transport.inl](../../unreal/Source/LUCID/Transport.inl) builds signals, stop furniture, paint, curb ramps and quay gates with the district mesh kit. Keep ramp geometry and CurbRise aligned. Survey.cpp checks furniture during walking and drone movement.
- [StreetMap.inl](../../unreal/Source/LUCID/StreetMap.inl) draws the walking preview and direction hint. The last block uses the pavement behind the stop.

## Focused checks

The C++17 route check in tests/roads.cpp covers all five destinations for both travel modes and samples 6,756 junction movements, curb heights and bay connectors. It checks route centres. Vehicle body clearance and queue behaviour with the larger fleet belong in Phase 5.

The optional `LUCID_STOP_REVIEW=1 ./unreal.sh --preview` samples approaches to all 15 destinations, seating collision, both covered market passages, station lanes and the two bridge walks. Search the log for `LUCID ACCESS` and `LUCID STOP`. This is a traversal check, with no frame-rate benchmark.
