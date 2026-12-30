# LUCID — Bay City

## Bay City in Unreal Engine 5

Windows handoff for 1.0.1

- [x] Add Windows storage, a game icon, DirectX 12 and 11 targets, build automation and a private [build kit](WINDOWS.md).
- [ ] Compile on a Windows PC, check both launch modes, save and resume, then share only the verified player ZIP.

**Linux 1.0** is the final playable release for this development cycle. [Play or share it](README.md#play-bay-city-10-for-linux). The original Godot game is preserved separately. Unchecked items below are ideas or longer reviews for a future return.

- [x] Build a live title screen, pause and automatic focus-loss pause, mouse and keyboard navigation, settings, controls pages, activity guide and credit screen.
- [x] Ship Willow Five with a physical ball and net, reactive crowd, moving evening targets and separate scores.
- [x] Save a safe position, field notes, weather, settings, routes and records. Confirm destructive in-game actions. Protect unknown save formats.
- [x] Connect seven activities through an exportable city pass and unlock Bay Mint for the garage.
- [x] Prepare the Linux Shipping executable, launch artwork, application icon, portable launcher, player guide, notices and archive checks. Cap simultaneous Vulkan precache jobs and request global shaders as needed.

**Goal** — Make Bay City look photorealistic and feel inhabited from street level and from the drone.

- [x] Import the Bay City streets, Blender assets and 12-minute flood surface into Unreal Engine 5.9. Add emissive storefronts, Lumen and dynamic height fog.
- [x] Ground the player, block buildings and vehicles, log all three gauges and compare the two recorded depths at minute 12.
- [x] Add animated rain, gusts, changing haze and playback of the 15-minute flood. Use T for weather and P for replay.
- [x] Add wet patches, storm-driven ripples, glass with layered shop interiors and distant geometry limits.
- [x] Replace placeholder shop displays and plain tower walls with eight furnished views, four facade materials and weathered concrete. Add contact shading under parked vehicles.
- [x] Rebuild the [four parked vehicle models](unreal/README.md#parked-vehicles) with curved panels, wet paint, reflective windows, detailed wheels and paired beams.
- [x] Vary illuminated windows and blinds by room. Add recessed double doors, projecting displays, balconies, moldings and awnings to the [street elevations](unreal/README.md#architecture-and-lighting).
- [x] Implement Phase 1 *Signal Lost* (P0): mission state (`SignalLost.h`), East Market gauge + spare fuse cabinet, West Station `RELAY 04` circuit puzzle (`A/C/D ON, B OFF`), Harbor Exchange `23:47` anomaly log, fixed-15:00 Dispatch decision & both endings, Field Notes (`Tab`), radio subtitle queue (`R01–R11`), `Home` retention, and `R` full reset.
- [x] Optional P1 polish (Phase C): toggleable flashlight (`L`, non-shadow 38-lumen spotlight, off by default), distinct `EM-01`/`WS-02`/`HE-03` gauge housings + live status beacons, `RELAY 04` live 4-circuit door LEDs (`A–D`), pulsing cabinet glow cues, and subtle procedural mission audio cues (`USoundWaveProcedural`, zero new disk assets).
- [x] Improve the gauge housings and make the three instruments easier to distinguish.
- [x] Bring over drone flight (`F`), remote water scanner (`RMB`), live avenue height switch (`Q` + `StormPair` dual-history atlas), manual storm time seeking (`Wheel` / `[` `]`), and counterfactual minimax comparison (`G`) — **Phase D complete**.
- [x] Give the storefronts warm and cool light pools, soften window glare, improve shadows and add rain cover under awnings and the railway.
- [ ] Review [E1 road reflection comparisons](docs/reflections/README.md). The filtered facade fallback is in the playable map at 0.35. Visual sign-off is pending.
- [x] Add [moving traffic](docs/bay-city-traffic.mp4) on 12 straight lanes. Cars queue at signals, yield to the player and slow in water. Nearby cars have beams, brake lights, contact shadows, tire spray and spatial audio.
- [x] Run the five-car metro through West Station with a moving sound source.
- [x] Turn at junctions, use turn pockets, pull into service bays and yield to crossing pedestrians.
- [x] Add [through-lane changes](docs/phase5B/README.md) and checked bypasses around stopped player vehicles. Drivers wait if they lack a clear lane or enough room to merge.
- [x] Add pedestrians with varied appearances, walking animations, umbrellas, protected crossings and shelter.
- [x] Add street ambience, shop activity and passengers at bus stops.

## Living city direction

**Checkpoint** — [Phase 1](docs/phase1/README.md) through Phase 3D approved. Phase 3E complete. Phase 4 complete. Phase 5A complete. Phase 5B complete. Phase 6A complete. Phases 6B through 10 implemented. Linux package verified. Follow [DevelopmentPlan.md](DevelopmentPlan.md) one item at a time.

- [x] [Alder Court](docs/phase2/README.md) demonstration block, reusable building kit, sheltered pedestrian routes and local flight clearance.
- [x] [3A North Heights](docs/phase3A/README.md) with Meridian Tower, Exchange Square, hotel frontage and office district transitions.
- [x] [3B Foundry East](docs/phase3B/README.md) with two cranes, Freight Yard 09, Bay Tool Works and east-facing docks.
- [x] [3C West End](docs/phase3C/README.md) with Willow Green, community gardens, school, townhouses and neighbourhood shops.
- [x] [3D Southbank](docs/phase3D/README.md) with Lantern Quay, five piers, two bridges and a protected inlet.
- [x] [3E East Market](docs/phase3E/README.md) with Lantern Arcade, Palace Lane, new market station scenery, wayfinding and outer shopfronts.
- [x] Phase 4 street network for five districts, bridge restrictions, map previews, walking pins, bus stops, curb bays, taxi ranks and signal integration.
- [x] [Phase 4](docs/phase4/README.md) route checks, turn connectors, parking access, curb heights, both covered passages, Southbank bridge approaches and Market Station lane clearance. Retain routes around the inlet and keep vehicles off piers.
- [x] [5A vehicle assets](docs/phase5A/README.md) with district parking, two cab types, buses, box trucks, delivery vans, hatchbacks and estates.
- [x] [Phase 5B connected traffic](docs/phase5B/README.md) with service loops, junctions, curb access, live map tracking, weather and group yielding.
- [x] [Phase 6A](docs/phase6A/README.md) eight original walkers with coats, hats, bags, umbrellas, walking and idle poses and distance-based animation detail.
- [x] [Phase 6B](docs/phase6B/README.md) district crowds, sidewalk navigation, groups, shelter, benches, protected crossings and bus passengers.

- [x] Technical planning, shared district profiles, layout reservations, two-profile measurements for all five districts and a verified recovery archive.

- [x] Expand to a 2 × 2 km playable grid, add a district map and travel, start in free roam and keep Signal Lost optional.
- [x] Give ordinary buildings [district-specific forms, rooflines, street detail and scanned masonry](realismDevelopment.md) across 759 plots.
- [x] [Rebuild the street fleet](realismDevelopment.md#vehicle-realism) with individual body profiles, wheel steering, layered paint, lighting and weather response for parked and moving vehicles.
- [x] Add the covered Print Gallery to East Market, with entrances at both ends, rain cover, drone clearance, collision and a pedestrian route.
- [ ] Expand walkable courtyards and indoor spaces to more districts.
- [x] Add an animated player with third-person movement, an optional first-person view and five [district circuits](README.md#free-roam-and-driving) with saved times.
- [x] Add driving, roadside parking, a garage with color selection, rechargeable boost and clean passes.
- [x] Add the optional [CHROMA photo walk](README.md#chroma-photo-walk) on foot at four East Market addresses.
- [x] Refine the four shop entrances, window lighting and pavement contact using [the research priorities](docs/future-scope/README.md).
- [x] Draw wind-driven rain around the active camera, shelter pavement under awnings and rail decks, and let puddles and damp surfaces dry independently of recorded flooding.
- [x] Give the [playable surveyor](unreal/Tools/Player/README.md) a dedicated skinned model, fabric detail, longer close-up range, adjusted gait and independent boot heights.
- [x] Add [planted turns and reversible vehicle entry and exit](unreal/Tools/Player/README.md#turning-and-boarding) to the playable character.
- [ ] Check hand and boot contact on both sides of the full fleet, especially the taller cabs and steep curbs. Review all courses in traffic, including delivery trucks in tight turns.
- [ ] Continue street furniture and transition work at the edge of the original survey. Review the busiest new routes.
- [x] [Phases 7–9](docs/living-city/README.md) environmental movement, spatial sound, independent daylight, weather, scheduled traffic, transit and pedestrian activity.
- [x] [Phase 10 Linux build and measurements](docs/living-city/README.md#linux-package-review) with laptop, light and quality presets.
- [x] Rendering optimisation, frustum and occlusion culling, and draw call batching for the city and street fixtures.
- [x] [4 · Level of detail](HANDOVER.md#street-detail-and-mesh-storage) for the playable character, pedestrians, parked and moving vehicles and generated buildings.
- [x] Give all 24 pedestrian slots and twelve shopkeepers [close-up faces, hands and clothing](unreal/Tools/Player/README.md#residents) while keeping the two distant tiers lightweight.
- [x] 5 · Quantize static city surfaces and retain full precision for collision, traffic and flood simulation.
- [x] 6 · Generate district shopfronts, addresses and nearby fittings in a bounded neighbourhood around the camera.
- [x] Account for steady 30 Hz pacing when adapting resolution and preserve the current scale if GPU timings are missing at that cadence.
- [ ] Extended thermal run, audio listening review and further frame pacing work.
- [x] Add [two-way passenger travel](README.md#rides-and-local-deliveries) on five bus and five taxi routes with early exits.
- [x] Add twelve optional shop deliveries, return requests, hours, a night drop, conversation and saved progress.
- [x] Run [Night Edition](README.md#chroma-photo-walk) at the East Market Print Gallery every evening, with visitors and a poster made from the player's four photographs.
- [ ] Extend scheduled events to other districts and add optional jobs outside the shop exchanges.

The deferred E2 street and footstep audio is integrated into Phase 7.
