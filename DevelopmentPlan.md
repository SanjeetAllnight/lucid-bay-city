# LUCID — Living City development plan

This is the current roadmap for the native UE 5.9 Bay City project. The player starts in free roam. Signal Lost remains optional. The older Floodline gameplay phases describe the previous mission work. Phase 7 includes the deferred E2 audio work.

**Current checkpoint — Phases 7–10 implemented. Linux package verified.** See [integration notes](docs/living-city/README.md) for scope and verification. [Backlog](BACKLOG.md) · [Handover](HANDOVER.md)

## Review rules

1. Define the scope, success criteria and test route.
2. Back up the last working state and verify recovery.
3. Implement just the agreed scope.
4. Test features and regressions in free roam and Signal Lost.
5. Prioritise development. Use focused checks and investigate performance issues when observed. Avoid repeat benchmarks unless requested.
6. Inspect the change and save technical evidence locally. Keep user-facing completion notes brief and omit comparison reports unless requested.
7. Update this tracker, the backlog and handover with limitations and reproducible checks.
8. Stop for review. Record approval before opening the next item.

Target 1920 × 1080 on the RTX 2050 with 4 GiB VRAM. Prefer 60+ FPS and less than 2.5 GiB total GPU memory use. Guardrails are 30 FPS minimum and 3.2 GiB maximum. Record frame times, slow frames and peak memory. Use existing fixed and adaptive measurements when available. Include walking, flight, dense junctions, rain and eventually night. 

## Sequence

| Order | Work | Status |
| --- | --- | --- |
| 1 | Technical foundation and city planning | Approved |
| 2 | Architecture and urban realism | Approved |
| 3A | [North Heights](docs/phase3A/README.md) | Approved |
| 3B | [Foundry East](docs/phase3B/README.md) | Approved |
| 3C | [West End](docs/phase3C/README.md) | Approved |
| 3D | [Southbank](docs/phase3D/README.md) | Approved |
| 3E | [East Market](docs/phase3E/README.md) | Complete |
| 4 | [Road network and transportation infrastructure](docs/phase4/README.md) | Complete |
| 5A | [Vehicle assets](docs/phase5A/README.md) | Complete |
| 5B | [Traffic simulation](docs/phase5B/README.md) | Complete |
| 6A | [Pedestrian models and animation](docs/phase6A/README.md) | Complete |
| 6B | [Pedestrian navigation and routines](docs/phase6B/README.md) | Complete |
| 7 | [Environmental activity and immersion](docs/living-city/README.md) | Complete |
| 8A–8B | [Dynamic day and night](docs/living-city/README.md) | Complete |
| 9 | [Living city routines](docs/living-city/README.md) | Complete |
| 10 | [Integration and optimisation](docs/living-city/README.md) | Linux package built and checked. Extended thermal run outstanding. |

### 1. Technical foundation and city planning

Audit the active project, procedural generation, memory, streaming, culling and LOD needs. Benchmark all five districts. Define the city boundaries, transitions, road hierarchy, junctions and pedestrian routes. Reserve landmarks, parks, waterfront and infrastructure. Establish reusable district and asset conventions, a baseline and a verified recovery point.

**Review** the [master plan and technical audit](docs/phase1/README.md), [district map](docs/phase1/master-plan.svg), [benchmark report](docs/phase1/measurements.md) and recovery instructions. Approved by the user.

### 2. Architecture and urban realism

Build a reusable kit with realistic proportions, varied footprints, setbacks, entrances, windows, balconies, rooftop equipment and grounded foundations. Develop physically based materials, weathering, sidewalks, curbs, roads, street furniture, utilities and vegetation.

**Review** the [Alder Court kit](docs/phase2/README.md) and internal checks. Approved to proceed to North Heights.

### 3. District transformation

Review each district separately in this order. Each needs a recognisable landmark, a coherent building and material palette, street furniture, vegetation, appropriate streets, signs of habitation and a natural transition into its neighbours. 

- **3A North Heights** — Financial towers, corporate plazas, office lobbies and hotel entrances.
- **3B Foundry East** — Warehouses, freight yards, loading docks, cranes and industrial infrastructure.
- **3C West End** — Residential blocks, townhouses, gardens, local businesses and a park.
- **3D Southbank** — Waterfront, bridges, promenade, piers and riverfront development.
- **3E East Market** — Dense commercial streets, transit, neon, alleys and entertainment. Preserve the mission and tie all districts together.

### 4. Road network and transportation infrastructure

Connect avenues, side streets and local roads. Implement junctions, turning lanes, signals, crossings, signs and markings. Provide parking access, taxi ranks, bus stops and routing data. Correct collision and grade discontinuities.

**Complete.** [Phase 4 notes](docs/phase4/README.md) cover the street graph, turn paths, signals, curb ramps, taxi ranks, parking and loading infrastructure and walking guidance. The Unreal check in `build/ue/phase4-final.log` found zero static access failures and all five stops passed. Phase 5B connects the traffic simulation to this graph.

### 5. Vehicle and traffic simulation

- **5A** Expand sedans, hatchbacks, SUVs, vans, trucks, taxis and buses. Improve materials, lighting, LODs and district distribution. Review assets first. [Fleet notes](docs/phase5A/README.md) cover the 14 mesh assets, four detail levels, district mix and heavy-vehicle restrictions.
- **5B** Add destinations, turning, lane changes, acceleration, braking, queues, indicators, parking, weather response and yielding. Prepare multi-person crossing protection before any NPC enters a lane. [Phase 5B notes](docs/phase5B/README.md) cover the live fleet, crossing protection and remaining limits.

**Review** traffic continuity, intersection clearance, collision tests and prolonged congestion. Treat 300–500 simulated cars, 40–60 detailed cars, 80–150 simplified cars and 6–10 expensive lighting slots as provisional budgets subject to measurement.

### 6. Pedestrian simulation

- **6A** Create optimised models, varied clothing and appearances, walk/idle transitions, umbrellas, bags and animation LODs. Test a small crowd first. [Preview notes](docs/phase6A/README.md) cover the eight-person cast, weather and animation detail levels.
- **6B** Add sidewalk navigation, destinations, crossing clearance, vehicle interaction, groups, waiting, seating, transit passengers, shelter and district density. Begin near 24 animated pedestrians and profile before increasing.

**Review** foot placement, crossing safety for slow walkers, shelter behaviour and performance in rain. No NPC crossings before vehicles yield reliably.

### 7. Environmental life and immersion

Animate vegetation, wind-driven objects, vents, industrial machinery, construction, advertisements, shutters, birds and waterfront details. Improve rain response. Integrate the deferred spatial street ambience, varied wet footsteps and smooth shelter muffling.

**Review** activity in each district, seamless audio loops, weather transitions and performance.

### 8. Dynamic day-night cycle

- **8A** Introduce a separate adjustable and pausable city clock, initially 60 real minutes per day. Drive sun, shadows, atmosphere, sky colours, dawn, dusk, moon, stars and weather. Preserve independent flood replay and mission scoring.
- **8B** Coordinate streetlights, apartment and office windows, neon, vehicle lights, interior lighting, exposure and wet reflections.

**Review** complete transitions and matched captures at multiple hours in clear weather and storms, including night benchmarks.

### 9. Living city routines

Connect the city clock to commuting, rush hours, business schedules, nightlife, factory shifts, deliveries, transit, weather responses and traffic congestion. Only use flood detours where flood data exists.

**Review** a full simulated day with visible changes in activity and no accumulating queues or stranded agents.

### 10. Final optimisation and integration

Profile CPU, GPU and VRAM. Tune streaming, draw calls, LODs, shaders and presets. Test collision, navigation, gameplay and sustained thermal performance. Produce a standalone Linux build, updated documentation and recovery handover.

**Review** the packaged game, full regression results, long-run measurements and remaining known issues.

## Beyond Phase 10

Player driving, enterable buildings, property ownership, smartphone, passenger travel, economy and careers, emergency services, new optional missions, dynamic city events and possible expansion to 4 × 4 km remain future work.
