# Bay City | Architecture and vehicle realism

[Graphics and gameplay priorities](docs/future-scope/README.md) · [Architecture](#architectural-realism) · [Cars, taxis and commercial vehicles](#vehicle-realism) · [Current rendering notes and checks](HANDOVER.md#street-detail-and-mesh-storage)

## Architectural realism

28 December 2026 · Unreal Engine 5.9 · Linux · RTX 2050 with 4 GB VRAM

**Design goal.** From a normal walking position, a player should be able to tell a street in North Heights from one in West End without seeing the skyline landmark or the map. Looking up should reveal how the building was constructed. Moving along the pavement should reveal how individual addresses differ.

The active map is `/Game/BayCity_04/EastMarket`. Launch the packaged build with `./dist/BayCity/Linux/BayCity.sh`. The same architecture is generated in play through `./unreal.sh`. The added geometry appears when the city starts, so the unplayed editor viewport alone does not show the finished city.

The latest street pass assigns local businesses and street numbers to ordinary plots. Signs on flat canopies face the pavement so they stay legible from underneath. The same plot and wall always produce the same design. Nearby details include office fins, striped dock guards, house numbers, lamps, flower boxes and printed posters. These are exterior details. The shop interiors still use the eight furnished views.

The current implementation shares packed geometry between building detail levels. On foot the camera chooses the character's mesh using projected height. The fleet keeps full shading on the driven vehicle and reduces small surface effects on distant traffic. See the [implementation and measurements](HANDOVER.md#street-detail-and-mesh-storage) for changes since the earlier build reviews below.

## What made the city look repetitive

The [original grid](unreal/Source/LUCID/CityPlan.h) places blocks on an 80 m pitch. Most outer buildings had a single square street wall about 54.5 m wide. The imported centre placed four similarly sized towers on each block. Roof equipment and changes of colour left long edges, repeated corner profiles and regular spacing visible from several intersections away. At eye height, a bright strip of shop windows made the whole block read as one building.

Three distances need different solutions. On the skyline, remove or offset building volume so the outline changes. Across the street, let the frame, windows, bays and balconies describe the construction. At arm's length, give the entrance, glass, metal, masonry and awning their own detail and weathering. These distances describe how the city is seen, not three separate quality presets.

## Research translated into design decisions

| Question | Finding and decision for Bay City |
| --- | --- |
| How can the same generator produce different buildings? | [Müller et al., *Procedural Modeling of Buildings*, SIGGRAPH 2006, sections 3–4](https://www.peterwonka.net/Publications/pdfs/2006.SG.Mueller.ProceduralModelingOfBuildings.final.pdf) describes building volumes, subdivision and spatial tests. Choose a district-specific outline first. Fit bays onto the resulting faces. Limit projecting details to exposed edges so they do not fill narrow gaps between wings. |
| How much should repeat? | [Esri’s building grammar tutorial](https://content.esri.com/resources/cityengine/tutorial_6_basic_shape_grammar.pdf) separates ground floors, upper floors and side faces. Keep a consistent storey height and a coherent finish around a corner. Change the frontage width, corner treatment, roof type and number of storeys between neighbouring properties. Local regularity makes the differences between buildings legible. |
| What will a pedestrian actually notice? | [NYC Department of Health, *Active Design — Shaping the Sidewalk Experience*, pp. 62 and 94](https://www.nyc.gov/assets/doh/downloads/pdf/environmental/sidewalks-experience.pdf#page=62) discusses the street wall and the experience of moving past it. Give long stretches of pavement more depth changes, material joints and recognizable entrances. Test this by looking down a block from eye height, where flat texture detail rapidly disappears at an angle. |
| How should shops fit together? | [NYC Small Business Services’ storefront guide](https://www.nyc.gov/assets/sbs/downloads/pdf/neighborhoods/storefront-guide.pdf#page=4) illustrates how a display, entrance, transom, sign, awning and cornice share one opening. Keep the sign and canopy within the bay. Fit frames, door pulls and thresholds to its width. Let industrial shutters, office entrances and retail streets follow different rules. |
| What is worth adopting from a larger Unreal city? | [Epic’s City Sample](https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration?lang=en-US) describes turning building volumes into assemblies of repeatable modules. Bay City already has a seeded street grid, a native mesh builder and a simulation. Its own C++ code can make the volumes and detailed edges while preserving the traffic graph, drainage data and district coordinates. No City Sample assets or Houdini dependency were added. |
| Why did wet glass, trim and brick read as a single surface? | [Epic’s physically based material guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/physically-based-materials-in-unreal-engine) explains the separate effects of base color, metallic, roughness and normal. Use spatially varying roughness and normals on masonry, isolate the smoother glazing, and keep the lit room separate from the surface highlight. |
| Where should the geometry budget go? | Epic’s [rendering guidelines](https://dev.epicgames.com/documentation/unreal-engine/guidelines-for-optimizing-rendering-for-realtime-in-unreal-engine) and [visibility reference](https://dev.epicgames.com/documentation/unreal-engine/visibility-and-occlusion-culling-reference-in-unreal-engine) explain the cost of mesh sections and the effect of object bounds. Keep structural outlines in existing groups. Generate small fittings only around the viewer. For future repeated, identical modules such as a cast-iron escape, [instanced static meshes](https://dev.epicgames.com/documentation/unreal-engine/instanced-static-mesh-component-in-unreal-engine) are worth evaluating. Current bays have variable widths and use procedural mesh sections. |

## What is in the game

The 28 × 28 generated grid includes scenery at the outer edge of the 2 × 2 km playable area. **681 ordinary plots have new buildings and 78 central plots retain their original towers with additions.** The remaining 25 plots keep their special layouts, including the inlet, piers, major public spaces, demonstration court and landmark sites. These counts refer to plots. Several properties can share a plot.

| Travel | District | New plots | Retained and detailed | What to look for away from the landmark |
| --- | --- | ---: | ---: | --- |
| M → 1 | East Market | 66 | 78 | Different heights across adjoining properties, angled projecting windows, stone bands, vertical fins and stepped or pitched roof additions over the existing centre. |
| M → 2 | North Heights | 149 | 0 | Paired office shafts at different heights, rounded curtain walls, clipped corners, narrower roof storeys and screened mechanical equipment. |
| M → 3 | Foundry East | 158 | 0 | Long production halls with two to four sawtooth roof sections, industrial glazing, shuttered loading bays, rooftop offices and groups of striped stacks. |
| M → 4 | Southbank | 152 | 0 | Upper terraces set back from the street, balconies, planted rails, patinated caps and occasional rows of stone arches. |
| M → 5 | West End | 156 | 0 | Narrower four- and six-part blocks, gables, hipped roofs, glazed dormers on selected gables, chimneys and varied shopfronts. |

The street pattern is deterministic. Changing the weather or returning to the same address keeps the same building. Use **F** to see roofs from the drone, **K** to pause the clock and **,** or **.** to step by one hour. Try the office district in daylight and the residential district in the evening.

### Construction and street detail

- [Architecture.cpp](unreal/Source/LUCID/Architecture.cpp) turns a lot coordinate into a district, a stable seed and a choice of building layouts. Upper volumes can be rectangular, chamfered or curved. Whole window bays fit each wall segment, including the short returns. The 3.45 m floor spacing stays aligned across adjoining walls.
- [Districts.cpp](unreal/Source/LUCID/Districts.cpp) batches the new geometry with the district meshes. [Architecture.h](unreal/Source/LUCID/Architecture.h) identifies 66 outer imported lots whose original shells are hidden at runtime. The retained 312 towers use [measured floor counts and styles](unreal/Source/LUCID/OriginalRoofs.inl) to align additions with existing roofs. The rail corridor, covered markets and central shop façades keep their original assets.
- The new street walls divide into five to seven industrial openings or six to nine other bays. Panels use the existing wayfinding atlas. The new signed shops use the appropriate display category, with no repeated business name on a single generated frontage. Stone arch surrounds, shutter slats, thresholds, transoms and handles add relief up close.
- Canopies provide rain cover and flight clearance. [Survey.cpp](unreal/Source/LUCID/Survey.cpp) indexes shelter footprints in local cells for rainfall and pedestrian queries. The street grade, water playback, traffic rules and district travel points retain their existing coordinate system.

### Surfaces and windows

The active [façade shader](unreal/Tools/Shaders/envelope.hlsl) uses real-scale [Brick Wall 09](https://polyhaven.com/a/brick_wall_09) by Rob Tuytel and Matterfield and [Concrete](https://polyhaven.com/a/concrete) by Rob Tuytel. Both are [CC0 from Poly Haven](https://docs.polyhaven.com/en/faq). The six original maps, [credits and scale](unreal/Tools/Surfaces/README.md) are local. The source downloads were checked against the file hashes from the provider. No network access is needed to play.

- Each set uses 2K diffuse, 1K DirectX normal and 1K packed masks. The shader uses the ambient occlusion and roughness channels. The nominal tiles are 2.01 m for brick and 4 m for concrete. A vertex channel carries the actual window spacing, so fitting the last pane to a corner does not also stretch the wall texture.
- One finish follows the building around corners. Pane layout, sash and mullion widths, material response, shadows at the glass edge and runoff under sills vary independently. A narrow office frame leaves a larger area of glass than a masonry opening.
- Ground-floor shops retain the furnished display atlas. During the visual review, that atlas made upstairs rooms resemble shop displays. The final upper floors instead sample the office and apartment portions of the existing Frontage atlas. Viewing angle shifts the room behind a stationary frame. Shade position, light colour and occupancy vary by room. Existing work and home schedules drive the lights.
- Reflections outside the visible scene use an approximate opposing elevation. Rooms behind these windows are image-based. They remain scenery and do not provide playable interiors.

### Performance decisions

The main district geometry is grouped in 4 × 4 plots with up to six shared material sections. Structural features remain present as fine detail is removed. The normal district cull distance is 580 m before engine scaling. Fine relief is added within 138 m of a lot's reference point and recycled beyond 156 m, so a player near the boundary does not constantly rebuild it. The nearest missing lot is built first, at most one per frame. Fine fittings do not cast dynamic shadows or generate triangle collision. A teleport can briefly expose the simpler version of a façade.

The laptop preset retains the existing adaptive rendering resolution, 512 MiB texture streaming pool and low-cost shadow and reflection settings. The actual scene sample is recorded below.

## Packaged game observations

These are in-engine frames from the Linux build with the HUD hidden. Each link opens the full 1920 × 1080 view. The daytime and evening viewpoints come from [ElevationReview.inl](unreal/Source/LUCID/ElevationReview.inl).

| Street | View from another angle |
| --- | --- |
| [![West End shop arches and projecting bays](docs/realism/west-street.jpg)](docs/realism/west-street.jpg) | [![West End gables, dormers and chimneys](docs/realism/west-roofs.jpg)](docs/realism/west-roofs.jpg) |
| West End at walking height | West End from above |
| [![North Heights rounded curtain wall](docs/realism/north-heights.jpg)](docs/realism/north-heights.jpg) | [![North Heights after closing time](docs/realism/office-night.jpg)](docs/realism/office-night.jpg) |
| North Heights in the morning | North Heights in evening rain |

Other viewpoints show [East Market’s original shops and upper floors](docs/realism/east-market.jpg), [Foundry East's industrial roofs](docs/realism/foundry.jpg) and [the stepped terraces of Southbank](docs/realism/southbank.jpg).

### Laptop check for the architecture checkpoint

One offscreen pass of the standalone Linux Development build used the RTX 2050, Vulkan, 1920 × 1080 output and the default adaptive preset. Each view had 41 warm-up frames followed by 259 measured frames, including a screenshot. The first view ramped up from a lower internal resolution. The log reported 100% scale by the end of that view and stayed there. No fixed frame rate was requested for this sample.

| Sample | Observation |
| --- | --- |
| 12 view averages across clear and storm conditions | 65.0–110.5 FPS |
| Slowest view average | 65.0 FPS in the noon storm on Canal Avenue |
| Highest 95th percentile frame time among views | 15.70 ms |
| Frames taking longer than 33.33 ms | 12 of 3,108, one in each view |
| Peak GPU memory for the whole device | 1,380 MiB of 4,096 MiB |
| Peak sampled GPU temperature | 71.5 °C |
| District mesh generation | 49 groups, 283 sections, 1,051,830 triangles, about 322 MiB of section data and 2.95 s during this startup |

The mesh count covers the district batches and excludes the pre-existing static meshes, pooled detail and live traffic. Section bytes describe the procedural arrays, not total GPU allocation. The walking, court and traffic checks passed. The material cook reported zero warnings and zero errors. These are fixed viewpoints from a short run. Sustained performance during travel, long heat soak and simultaneous screen recording are unverified. The 30 FPS goal is met on the measured scene averages. Individual frames can still run over budget.

### Rebuilding or extending this work

1. The saved material and textures in `unreal/Content/BayCity_04` are ready to use. For C++ changes run `./scripts/build_unreal.sh`. Play the saved map. Avoid regenerating the level just to refresh a façade.
2. After editing [envelope.hlsl](unreal/Tools/Shaders/envelope.hlsl), run `./scripts/import_surfaces.sh`. It executes [city_surfaces.py](unreal/Tools/city_surfaces.py) in the editor and saves the shared material graph. If replacing a source texture already present in the Content Browser, reimport that texture asset first. The script imports missing files and reuses existing assets. When rebuilding the original materials, apply `city_light.py` first and the surface script last. Both target BayCity_04.
3. [core_roofline.py](unreal/Tools/core_roofline.py) needs the original `build/ue/BayCity/scene.json` and binary meshes only if the central source towers change. Run it with the project's Python environment before the C++ build. The generated table ships with the source.
4. Repackage with `./scripts/package_bay.sh`. The separate `--cook` then `--reuse-cook` workflow is available when the cooked content is current. The installer copies the surface credits beside the launcher. For optional stills, use `LUCID_ELEVATIONS=1 ./unreal.sh --preview`. That capture mode uses a fixed simulation step and should not be used to estimate play speed.
5. The local `build/ue/realism/` directory holds the package log, the performance log and GPU samples, the original PNGs under `pack-shots/`, a source snapshot and the previous Linux package. The pre-change source archive remains at `build/ue/bay-city-source.tar`.

## Where realism is still limited

**Street layout.** The grid is still rectilinear. Most newly generated plots retain a continuous square base for ground-level collision. Gaps between upper wings are light wells, not walkable alleys. The biggest remaining change would be to break selected ground floors into actual passages, forecourts and recessed entrances. Each opening needs matching walking and flight clearance, pedestrian links, shelter footprints and a check against drainage and crossings.

**Close-up variety.** Two scanned surface families, a finite sign set and a small room atlas still repeat. A useful next addition would be a small set of distinctive entrances per district, with address numbers, thresholds, mailboxes, intercoms and utility panels. Custom weathering around downpipes and exposed parapets would help on long walls. The current daylight profile also leaves some flat or dark shaded façades.

**Connection to play.** Reserve a few of those addresses for real destinations. A lobby, a workshop and a small late-night shop would give a future controllable character recognizable places to enter. This pass changes the architecture and its interaction with weather. Character work, enterable rooms and new activities remain separate work.

## Vehicle realism

**Goal.** A player standing by a crossing should be able to recognize the difference between a hatchback, a taxi and an estate by the outline alone. As the vehicle approaches, the reflection should travel across its bonnet and front wings. It should turn on its tyres, sit firmly on the road, then leave with a recognizable rear light pattern.

The original city had two separate sets of cars. The central map used the four vehicle meshes made for the survey. District traffic used a separate set in which the hatchback, estate and high-roof taxi were variations of the older models. The wheel shader inferred axle position from tyre radius. All bodies showed water droplets in clear weather. A repeated plate and the same front grille made even different colours look like copies.

### Research and decisions

| Observation | Application in this build |
| --- | --- |
| [Toyota's dimensions table, page 4](https://media.toyota.co.uk/wp-content/uploads/sites/5/pdf/211214M-Corolla-Tech-Spec.pdf#page=4) gives the hatchback and estate different wheelbases and overhangs within one vehicle family. | Use physical dimensions to check scale. Give each original Bay City design its own wheelbase, roof endpoints, track, tyre radius, shoulder height and bonnet profile. Keep the existing lane and stopping allowances. No manufacturer mesh, badge or vehicle skin was imported. |
| [Epic's automotive materials guide](https://dev.epicgames.com/documentation/unreal-engine/automotive-materials-pack-in-unreal-engine?lang=en-US) separates the uses of body paint, glass, rubber and light covers. [Unreal’s Clear Coat shading model](https://dev.epicgames.com/documentation/unreal-engine/shading-models-in-unreal-engine?lang=en-US) supports independent highlights from a surface layer and its substrate. | The active vehicle material uses UE's Clear Coat model. One shared shader outputs base colour, metal, roughness, emission, clear coat and coat roughness. It limits the finer variations to the near field. The body uses an explicit paint colour so a dark red donor mesh can also render as silver. |
| [HELLA's LED headlamp overview](https://www.hella.com/techworld/en/technical/automotive-lighting/led-headlamps-in-asian-vehicles/) breaks down the reflector, projector and different signaling elements. | Give the reflector, projector, daytime strip and amber marker separate geometry. Bend the recess and rings around the bumper. Distinguish a lit brake lens from a running light and keep the amber signal on the turning side. |
| [MathWorks' Ackermann model](https://www.mathworks.com/help/robotics/ref/ackermannkinematicmodel.html) relates wheelbase, steering angle and path curvature. | Estimate curvature from nearby lane tangents, then multiply by wheelbase. Adjust the steering angle at each front tyre for its lateral offset from the centreline. The inner wheel turns farther. The existing traffic logic controls speed and position. This is a steering animation, with no new vehicle physics. |
| [Sébastien Lagarde's study of dynamic rain](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/) describes the visibility and cost of individual fine droplets. | The city sends daylight and rain to moving and parked finishes. Water beads stay in vehicle coordinates, fade as their projected size shrinks and disappear when dry. Tyres change sheen and the lower panels carry road dust. The existing spray starts behind the actual rear axle. |
| [Epic's static mesh LOD guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/static-mesh-automatic-lod-generation-in-unreal-engine) explains the relationship between simplification and screen size. | Reserve the most detailed model for close passes. Keep four levels per mesh with reduction targets of 100%, 32%, 9.9% and 3.1% at screen sizes 1.0, 0.30, 0.148 and 0.06. These are import targets. UE may retain additional triangles along seams. |

### Fleet and appearance

| Passenger model | Wheelbase | Distinguishing features |
| --- | ---: | --- |
| Saloon | 2.91 m | Formal roof, longer boot, ten-spoke wheels and triple circular tail lamps |
| Pearl crossover | 2.82 m | Tall shoulder, roof rails, broad arches, split spokes and vertical rear light returns |
| Taxi | 2.91 m | Yellow sedan body, illuminated roof board, checked belt and deep grille |
| Garnet fastback | 2.88 m | Lowest roof, raked windscreen, dark roof panel, five split spokes, red calipers and wide rear light bar |
| Hatchback | 2.64 m | Short rear overhang, dark roof and spoiler, compact nose and paired round lamps |
| Estate | 2.92 m | Long roof, raised rails, rear quarter glass, upright tailgate and linked lamps |
| City cab | 2.96 m | High passenger roof, tall rear glazing, taxi board and a shorter bonnet |

The delivery van, box truck and five route versions of the bus share the new wheel construction, individual registrations, mirrors, windscreen detailing and lamp treatment. There are **14 mesh assets**. The five buses use the same body with different route boards. The editable [DistrictFleet.blend](artwork/DistrictFleet.blend) contains the generated meshes in a spaced layout and approximate materials. The earlier BayCityFleet.blend is the historical survey set.

- **Bodywork.** [coachwork.py](unreal/Tools/coachwork.py) builds continuous cross-sections with curved bonnets, rolled shoulders, wheel arch returns, rocker panels, tapered lamp openings, door joints and shaped pillars. [district_fleet.py](unreal/Tools/district_fleet.py) generates the commercials and exports all models. The final close-up meshes have about 45–47 thousand triangles per passenger car and 21–23 thousand per commercial vehicle.
- **Occupancy and identity.** [vehicle.hlsl](unreal/Tools/Shaders/vehicle.hlsl) approximates headrests, a driver silhouette for active traffic and the dashboard behind tinted windows. A single stable four-digit number is printed at both ends of each vehicle. Individual IDs occupy separate ranges for active traffic, central parking and outer parking before the number is derived. Trim, glass, lamp and tyre colours stay independent of paint.
- **Motion.** [Fleet.h](unreal/Source/LUCID/Fleet.h) stores model-specific dimensions. [CityMotion.cpp](unreal/Source/LUCID/CityMotion.cpp) places the cars on the road grade, samples lane curvature and supplies travel distance. [wheels.hlsl](unreal/Tools/Shaders/wheels.hlsl) moves the tyre, rim and hub together within 48 m. The caliper follows steering without rotating with the spokes. UV2.x stores −1 for rotating parts, −2 for calipers and −3 for plates. The remaining positive values drive emission.
- **Ground contact.** The [street material](unreal/Tools/Shaders/road.hlsl) turns the contact shadow into vehicle coordinates for the nearest six moving and four parked vehicles within 45 m. The darker areas beneath each tyre use the model's axle spacing and an approximate lateral distance. Wet road highlights are suppressed where the body blocks reflected light. The original parking mask remains for more distant vehicles.
- **Scope.** These changes apply in the live city during play. The original central actors keep their placements and receive the new meshes at startup. Driver and upholstery shapes are shader approximations behind opaque glass. There are no articulated occupants, enterable cabins, player driving or suspension physics. The simplified meshes can lose thin trim at distance.

### Rebuilding the fleet

The checked-in Unreal content is playable as supplied. Run commands below from the project root only when editing those assets.

1. Change the passenger designs in `unreal/Tools/coachwork.py` or the commercial bodies in `unreal/Tools/district_fleet.py`. Keep `Fleet.h` aligned. Recompile changed C++ with `./scripts/build_unreal.sh`.
2. Run `./scripts/import_district_fleet.sh` to export and check the meshes, save the vehicle and road graphs, refresh existing static mesh geometry in place and generate all four LODs. The old importer skipped geometry when an asset already existed. For shader edits only, use `./scripts/import_district_fleet.sh --materials`.
3. To refresh the editable Blender copy after export, use `./blender.sh -b -P scripts/fleet_blender.py -- --district`. Save hand edits separately. This command writes DistrictFleet.blend from the generated files.
4. Repackage with `./scripts/package_bay.sh`. Use `LUCID_MOTORS=1 ./unreal.sh --preview` for the optional vehicle camera route. [MotorReview.inl](unreal/Source/LUCID/MotorReview.inl) samples two parked cars on Canal Avenue and tracks nearby live traffic. Other cars can pass in front of the camera. The capture uses a fixed simulation step. Its timings are excluded from performance results.

### Vehicle build review

The standalone Linux build loaded four detail levels for all 14 mesh assets, with 320 simulated vehicles, 72 central parked cars and 79 district parked vehicles. The court, walking and traffic checks passed. The Unreal cook reported zero errors and zero warnings. The geometry check confirmed wheel contact, axle spacing, normal length, registration surfaces and separate wheel animation groups across the complete fleet.

**RTX 2050 sample.** One offscreen run at 1920 × 1080 output with the adaptive laptop preset covered 12 views across all five districts. The view averages were 64.8–110.2 FPS. The slowest 95th percentile frame time was 15.62 ms. Of 3,108 timed frames, 13 exceeded the 33.33 ms budget. Peak total GPU usage was 1,355 MiB and the highest sampled temperature was 69.8 °C. The first view includes the resolution ramp. Screenshots are included in the timings. This sample does not establish a sustained frame rate while recording, during long drives or at all possible camera positions.

The local recovery directory is `build/ue/cars/`. It contains the previous playable package, performance data, screenshots and the updated source archive. The prior architecture-only snapshot stays in `build/ue/realism/`.
### In-game vehicle views

The captures below come from the packaged game. They use a narrower 57° camera for the vehicle detail route, with the HUD hidden.

| Body and trim | Lighting and stance |
| --- | --- |
| [![Garnet’s front wheel and grille](docs/realism/vehicles/fastback.jpg)](docs/realism/vehicles/fastback.jpg) | [![Garnet’s lights in rain](docs/realism/vehicles/night.jpg)](docs/realism/vehicles/night.jpg) |
| Garnet fastback in the afternoon | Rear light bar at night |
| [![Hatchback and rear lamps](docs/realism/vehicles/hatch.jpg)](docs/realism/vehicles/hatch.jpg) | [![City cab beside a crossing](docs/realism/vehicles/city-cab.jpg)](docs/realism/vehicles/city-cab.jpg) |
| Compact hatchback | High-roof city cab |

More street views include the [saloon](docs/realism/vehicles/saloon.jpg), [estate](docs/realism/vehicles/estate.jpg), [crossover](docs/realism/vehicles/crossover.jpg), [parked taxi](docs/realism/vehicles/taxi.jpg), [projector detail](docs/realism/vehicles/headlights.jpg), [delivery van](docs/realism/vehicles/delivery.jpg) and [M1 bus](docs/realism/vehicles/bus.jpg).

The close-ups show where further refinement would help. The commercial bodies remain relatively flat, the windscreen wipers are fixed and small highlights can still appear inside a wheel arch at some angles. For the next visual pass, model the door and bumper seams on the van and bus, add a more detailed dashboard and animate the wipers in rain.
