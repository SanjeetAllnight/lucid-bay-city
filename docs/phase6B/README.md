# Phase 6B — Pedestrian navigation and routines

Open **M** and pin a bus stop to see passengers, bench use and walkers. Use **T** to change weather. In heavy rain some walkers look for nearby cover, while others open umbrellas.

## Simulation

- Footpaths.inl builds a local sidewalk graph around the current junction. It checks paths against player collision and identifies cover using the shelter volumes. Shopfronts, arcades, parks and the quay give walkers destinations. Crossings are omitted at the quay and rail supports.
- Pedestrians.cpp reuses 24 animated slots. Local targets are East Market 24, North Heights 20, Foundry East 14, Southbank 19 and West End 18. Uncontrolled side streets away from hubs subtract five. Visible counts vary with distance, travel and boarding. People outside the active area are recycled. There is no persistent citywide population.
- Walkers steer around one another and the player. Two pairs share destinations. Close contact is still possible at crowded curbs. Walkers keep right on crossings and adjust pace behind others.
- Survey.cpp updates walkers before traffic. CityMotion.h passes crossing positions and junction IDs to Traffic.h. Entry depends on the signal or a safe gap, vehicle occupancy and reservations. The junction remains protected until the last walker exits.
- At district stops the bus waits for NPCs using the doors. Passengers disappear during the local service loop and reappear on return. There are no visible onboard riders or player boarding.

## Focused checks

The five-hub Unreal preview logged nine completed crossings, seven seating events, two shelter arrivals, one boarding and one exit in aggregate. The standalone traffic check held a junction across green for a slow walker and verified queue release. The final spacing adjustment compiled and linked after the preview. No new FPS benchmark. Profile before raising the cap.

Local records are in build/ue/phase6b.log, build/ue/traffic-6b.log and build/ue/phase6b-final.log. Use `LUCID_CROWD_REVIEW=1 ./unreal.sh --preview` for the accelerated review. The pre-change source archive is build/ue/pre-6B/code.tar.
