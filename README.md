# LUCID — Bay City

[Living City development plan](DevelopmentPlan.md) · [Graphics and gameplay priorities](docs/future-scope/README.md) · [Phase 1 technical review](docs/phase1/README.md)

## Play Bay City 1.0 for Linux

Choose **LUCID — Bay City** in the application menu, or run `./dist/BayCity/Release/BayCity.sh` here. To give someone a copy, send [the Linux x86-64 archive](https://github.com/SanjeetAllnight/lucid-bay-city/releases/download/v1.0.0/LUCID-Bay-City-1.0.0-Linux-x86_64.zip). Extract it into its own folder and run `bash BayCity.sh`. The game works offline with a Vulkan SM6 graphics driver, a keyboard and a mouse. Read [PLAY.txt](release/PLAY.txt) for troubleshooting and [TERMS.txt](release/TERMS.txt) for usage terms.

**Enter the city** starts on Canal Avenue. After your first outing, **Continue** returns to a safe spot on foot. **Esc** backs out of the active screen or pauses on the street. **F10** pauses during an activity. Settings include graphics, display size, frame limit, vertical sync, volume, sensitivity, inverted look and reduced camera motion. Use **Home** if you get stuck.

### City guide and city pass

Choose an activity from the title or pause screen while on foot. Each earns one stamp. Take all [four photos](#chroma-photo-walk), deliver a [parcel](#rides-and-local-deliveries), complete a bus or taxi trip, score in [Willow Five](#willow-five), finish a [district circuit](#free-roam-and-driving), send your decision in [Signal Lost](#optional-mission) and save your Night Edition poster. Getting all seven unlocks **Bay Mint** paint in the garage. You can do these in any order except that the exhibition requires the four photos.

Press **P** on the title, pause or guide screen for the pass. **Enter** saves a PNG to `~/Pictures/LUCID/`. Progress and preferences live in `~/.local/share/LUCID/`. The game remembers your last safe position, time and weather, view, garage choice, deliveries, stops, mission progress, best scores and stamps. Active rides, drives, kicks and timed runs end on quit. To move to another PC, copy both folders.

## Windows build kit

The [Windows handoff](WINDOWS.md) covers the 1.0.1 source, tools, and packaging steps. Extract the [private build kit](https://github.com/SanjeetAllnight/lucid-bay-city/releases/download/v1.0.1/LUCID-Bay-City-1.0.1-Windows-BuildKit.zip) on a Windows build PC and run `BuildWindows.cmd`. The resulting player ZIP needs a Windows play check before sharing. The Linux archive below remains the verified release.

## Restore the project

Clone this repository or download the [1.0.1 source ZIP](https://github.com/SanjeetAllnight/lucid-bay-city/archive/refs/tags/v1.0.1.zip). The source includes the Unreal maps, original artwork, project scripts and development notes. The [1.0.0 tag](https://github.com/SanjeetAllnight/lucid-bay-city/tree/v1.0.0) matches the Linux game. Both tags come from local snapshots. The import commits record the upload batches.

The [Floodline archive](https://github.com/SanjeetAllnight/lucid-bay-city/releases/download/v1.0.0/LUCID-Floodline-Legacy.zip) includes the older prototypes. Engine installations, generated caches and personal saves are separate. Review [the handover](HANDOVER.md) before rebuilding. Paths under `build/` and `dist/` in old development notes refer to local output folders.

## East Market · Unreal Engine 5.9

Use `./unreal.sh --preview` for an editor preview or `./unreal.sh --editor` to work on the map. The default is tuned for the RTX 2050. Use `./unreal.sh --light` for more speed or `./unreal.sh --lumen` for higher-end lighting.

At 1080p the default profile starts at 1440 × 810 internally. It keeps the HUD at full resolution and adjusts scene resolution with GPU load. In demanding scenes it can shorten the range of local lights and switch off dynamic shadows. The packaged launcher also accepts `--quality` for fixed native rendering.

![East Market at street level](docs/realism/east-market.jpg)

[Vehicle realism](realismDevelopment.md#vehicle-realism) · [Architecture in all five districts](realismDevelopment.md) · [Earlier architecture and lighting work](unreal/README.md#architecture-and-lighting)

## City time and standalone play

**K** pauses city time, **Y** changes speed and **,** / **.** step an hour backward or forward. One day takes an hour at normal speed. **T** changes weather. **P** still controls the separate flood recording.

[HDRI skies](unreal/Tools/Skies/README.md) follow the sun, blend into overcast as rain builds and reveal stars and moonlight after dusk. For a sunset over the water, set the clock near 18:00 and cycle **T** to clear skies.

Press **T** to cycle through automatic weather, heavy rain, clear skies and drizzle. Water gathers first in low spots and gutters. When rain stops the puddles shrink, tyre spray fades and damp asphalt dries more slowly. Sunlight speeds up drying. Awnings and the elevated railway shelter the pavement. Recorded floodwater follows the separate **P** replay, so a clear sky can still leave parts of Canal Avenue flooded.

Explore side streets for district shop signs, numbered entrances, event posters and loading bays. The same addresses and businesses appear each time you return. Camera distance controls detail on the player, pedestrians, vehicles and buildings.

[District activity, daily schedules and build notes](docs/living-city/README.md)

## Rides and local deliveries

In free roam, press **M** to choose a bus or taxi. Use **← / →** to change service, **↑ / ↓** to change district and **Tab** to swap stops. **Enter** pins walking directions. **Space** takes you to the waiting area on foot. Press **E** at the stop to wait and board. The same bus or taxi you see on the map carries you to the other stop.

| Line | District | Stops |
|---|---|---|
| M1 | East Market | Market & Palace ↔ Milk Glass |
| N2 | North Heights | Exchange Square ↔ Summit East |
| F3 | Foundry East | Freight Yard 09 ↔ East Docks |
| Q4 | Southbank | Tide Bridge ↔ Quay End |
| W5 | West End | Willow Green ↔ Hearth East |

During a ride, **V** switches between a follow view and a camera just outside the passenger window. Look around with the mouse, middle-click to recentre and use **Space** to speed through the wait or ride. **E** or **Esc** cancels a wait or asks to get out at the next safe curb. **Home** returns to Canal Avenue.

On wider streets drivers can keep right across consecutive blocks. If you stop in a lane, watch for turn signals. Drivers with room to pass will pull around you and merge back. They queue on narrow streets or when the other lane is occupied.

Press **M then D** for the twelve shops. Choose with the arrow keys, then **Space** to visit or **Enter** to pin a door. At the shop, **E** starts a conversation and **Enter** accepts a parcel. Follow the gold arrow to the other numbered door. Use **E** and **Enter** to hand it over or leave it in the night drop. The reverse trip is a separate request. Each direction earns one stamp and can be repeated.

Carry one parcel at a time with no timer. Keep exploring, change vehicles or use the map. **M then D** shows the current delivery. **Backspace** in the directory asks before returning it to the sender. Shopkeepers, stops, stamps and the active parcel are saved in `~/.local/share/LUCID/rounds.txt` independently of Signal Lost.

## CHROMA photo walk

Press **M** then **C** in free roam to start across from the photo lab in East Market. Walk around the block in either direction. Photograph the signs for **CHROMA**, **Sparrow**, **Barley & Rye** and **Milk Glass**. Stand across the street and keep the whole sign in view. A green frame means the shot counts. The small map points north. Filled dots are finished prints.

Press **C** on foot anywhere to use the camera. **Click** or press **Enter** to shoot, scroll to zoom and middle-click to reset the lens. **H** hides the guides. **G** opens the four-print contact sheet. **Esc** backs out and **C** puts the camera away. Time and weather controls work while shooting.

Every photo saves without the HUD to `~/Pictures/LUCID/` as a PNG. The contact sheet uses the latest shot of each of the four signs. Retakes keep the old files. The editor and standalone game share the same folder.

**M then G** takes you to the Print Gallery. The covered passage connects the CHROMA and Barley & Rye sides of the block. Your latest matching shots hang on the walls. Press **E** near an empty frame to visit that photo location, or beside a completed print to open the contact sheet.

**Night Edition** runs daily from **18:00 to 22:00** in city time. Visitors stop to look at the work. With all four prints on display, press **E** beside one to see your exhibition poster. **Enter** or a click saves a copy to `~/Pictures/LUCID/Night-Edition-*.png`. **G** shows the contact sheet and **Esc** leaves the poster. Use **,** and **.** on the street to change the hour.

## Willow Five

In the City guide choose **Willow Five** to play immediately. On foot you can also press **M** then **W** and use **E** at the ball in Willow School’s courtyard in West End.

Aim with the mouse, WASD or arrow keys. Hold **Shift** for fine keyboard adjustments and middle-click to centre the target. Hold **Space** or the left mouse button, then release in the green band. A goal scores one point and hitting the gold ring scores three. The maximum is 15 in five kicks. Targets move under the floodlights between 17:00 and 22:00. Your day and evening records are saved separately.

Use **V** for a closer view, hold **Tab** for tips and press **R** for a fresh round. **Enter** at the results starts a rematch. **Esc** returns you to the court.

## Free roam and driving

The [playable surveyor](unreal/Tools/Player/README.md) has a dedicated rig, weather-responsive clothing and three levels of detail. Hold **Ctrl** and scroll up for a closer look. **Ctrl + middle click** resets the camera.

Hold **Tab** in free roam to see controls for walking, flying or driving. Release it to return to the street. **H** hides or restores the HUD. In Signal Lost, **Tab** still opens field notes.

You start on Canal Avenue in third person. Look for the parked yellow taxi by the curb. Walk up to it and press **E**, or press **B** on foot to pick a garage vehicle. The garage recalls one parked vehicle per model. Click a model and paint swatch, then click **Drive**. For keyboard controls use **↑ / ↓** for the model, **← / →** for paint and **Enter** to start driving on a nearby clear road. Close it with **B** or **Esc**.

| On foot | Action |
|---|---|
| WASD, mouse | Walk and look around |
| Shift, Space | Sprint and jump |
| V | Switch between third and first person |
| C | Open the camera. Use M then C to visit the CHROMA photo walk. |
| Ctrl + mouse wheel | Adjust third-person camera distance on foot. Ctrl + middle click restores the default. |
| E | Use a nearby shop, print, bus stop or taxi rank. Beside a parked car, enter it or reverse the transition. |
| B | Choose a vehicle and paint |
| M, F, J | Map, drone or optional Signal Lost mission |

| Driving | Action |
|---|---|
| W, S | Accelerate or brake, then reverse |
| A, D | Steer |
| Space | Handbrake |
| Shift with W | Boost while moving |
| Mouse, C | Orbit the car or look behind |
| G | Start or cancel the local circuit |
| M, E | Open the map or get out once stopped |
| R or Home | Leave the vehicle and reset to Canal Avenue |

On foot, a sharp change of direction starts a short planted turn. You can still orbit the camera freely. Approach a clear front door and press **E** to get in. The camera follows the handle, step and seat movement, then returns to the chase view. The garage **Drive** action starts you in the seat immediately.

Every district has an optional timed course. The distances follow street centerlines.

| District | Circuit | Length | Checkpoints |
|---|---|---:|---:|
| East Market | Market Run | 640 m | 5 |
| North Heights | Meridian Mile | 960 m | 7 |
| Foundry East | Night Freight | 1,280 m | 6 |
| Southbank | Twin Bridges | 1,120 m | 5 |
| West End | Willow Loop | 960 m | 7 |

Drive through the marked junction to start the clock. The gold dot on the inset marks the next checkpoint. Return through the start after the last turn to set a time. Leaving your car cancels the run. The city pass tracks all five personal bests in `~/.local/share/LUCID/city-book.txt`.

Boost refills over time when you release Shift. Passing close to moving traffic at over 36 km/h adds 22% and starts a six-second chain. Checkpoints also restore boost. The road surface, vehicle type and speed affect how soon you need to brake for a turn. Cars remain where you leave them during the session unless recalled through the garage.

## Explore the city

[District map](docs/districts/map.png) · [Street views](docs/districts/streets.jpg)

Walk, drive or fly across a 2 × 2 km area. On foot, press **M** for the district map and **1–5** to travel to East Market, North Heights, Foundry East, Southbank or West End. The gold arrow tracks your position and direction. **M** or **Esc** closes the map. **Home** returns you to East Market.

[Pedestrians](docs/phase6B/README.md) walk in all five districts. Pin a bus stop with **M** to find passengers and benches. Press **T** to see how walkers respond to rain.

For walking directions open **M**. Click a service, select a district on the map or list and click **Pin route**. The number beside a district travels there immediately on foot. With the keyboard, use **↑ / ↓** for the district and **← / →** for bus stop, taxi rank or parking. Foundry East has a freight loading bay in place of parking. Press **Enter** to pin the destination. Follow the green street route and the junction directions in the upper right. Reopen **M** and press **Backspace** or click **Clear pin**. The circuit map takes priority during a time trial. Number keys still travel instantly to district landmarks. Blue arrows track the selected bus or taxi. Press **Tab** to swap stops and **Space** to visit a curb. Use **E** at the stop to ride.

In free roam, press **M → 1** for [East Market](docs/phase3E/README.md). Walk through Lantern Arcade toward the metro or turn around for Palace Lane. **Home** and the Signal Lost map retain the Canal Avenue starting point.

Press **M → 4** for [Southbank](docs/phase3D/README.md). Walk north off the pier and follow Lantern Quay to either arch bridge.

Press **M → 5** for [West End](docs/phase3C/README.md). Walk south from the bandstand to the gardens or east to Hearth Row.

Press **M → 3** for [Foundry East](docs/phase3B/README.md). Follow the white path north from the freight yard to Bay Tool Works.

Press **M → 2** for [North Heights](docs/phase3A/README.md). Walk southeast into Exchange Square or head southwest to the shopping passages of [Alder Court](docs/phase2/README.md).

All five districts share the road network and live traffic. The metro, flood data and Signal Lost mission remain in the original centre. A scanner outside the survey area has no readings.

## Optional mission

The relay, transmission log and dispatch dialogs accept clicks and keyboard input. You can choose a dispatch option before confirming it.

Press **J** to enter Signal Lost or return to free roam. Your field notes and dispatch progress are saved between sessions. Walk to the traffic lights and turn right. Follow the gold marker to East Market (`EM-01`). **Signal Lost** (Phase 1 P0) is playable on foot: hold **E** within 4.5 metres to log each gauge, press **E** at the East Market maintenance cabinet to grab the spare fuse, repair West Station **RELAY 04** (`A/C/D ON, B OFF`), inspect the **Harbor Exchange** service terminal (`23:47` transmission), and send a District or Station dispatch recommendation based on the fixed 15:00 model readings.

| Controls | Action |
| --- | --- |
| WASD and mouse | Walk and look |
| Shift and Space | Sprint and jump |
| E | Hold to log a gauge; press at cabinets/relay/terminal |
| L | Toggle the field flashlight |
| Q | Switch Canal Avenue live between raised and level road |
| Wheel or [ / ] | Seek storm clock (±15 s, pauses replay) |
| Hold right mouse | Zoom and scan street depth (raised vs. level) |
| F | Launch or land the drone (`Space`/`C` alt, `Shift` boost) |
| G | Toggle counterfactual 15:00 minimax comparison panel |
| 1–4 / 1–2 / Enter | Toggle relay circuits / pick dispatch / verify or confirm |
| Tab | Toggle Field Notes (objective, readings, items, evidence) |
| T | Cycle automatic rain, downpour, break and drizzle |
| P | Replay the 15-minute flood in two minutes or restore minute 12 |
| H | Show or hide the HUD |
| Home | Return to the starting point with collected progress |
| R | Restart the mission. Confirm before clearing progress. |
| Esc | Close the panel or pause on the street |

Watch the [22-second traffic and metro preview](docs/bay-city-traffic.mp4). See the [parked cars in Unreal](unreal/README.md#parked-vehicles) and [RTX 2050 benchmark](unreal/README.md#graphics-and-performance). The [earlier Lumen capture](docs/east-market-ue5.png) is available for comparison.

## Original Godot game

Use this version for drone flight, the scanner and switching the actual road elevation.

![Canal Avenue at East Market](docs/floodline.jpg)

Open **LUCID — Floodline** from the application launcher or run `./dist/Floodline/LUCID`. Keep its adjacent PCK file and lib folder together. This native Linux build uses the Arch runtime and drivers on this workstation. No web server or browser is involved.

The game opens twelve minutes into a fifteen-minute storm. Walk north to the first traffic light, turn right and follow the amber beacon to East Market. Within 4.5 m, hold **E** until the gauge registers. Get all three to unlock a comparison of the final readings. The clock reaching 15:00 leaves the city open for surveying. **R** restarts the rain without clearing your progress.

| Controls | Action |
| --- | --- |
| WASD, mouse | Walk and look |
| Shift, Space | Sprint and jump |
| Hold E | Log a nearby gauge on foot |
| Q | Lower or raise Canal Avenue while keeping the storm time |
| Hold right mouse | Zoom and compare the two depths under your crosshair |
| F | Launch or land the drone |
| Space, C in drone mode | Ascend and descend |
| Wheel, or hold [ and ] | Seek through the storm |
| T, R | Pause or resume time, restart the storm |
| Home, H | Return to the crossing, hide or show the HUD |
| Esc | Release mouse, pause, view controls, reset or quit |
| Tab | Reopen the survey report after completion |
| M, F11 | Toggle sound and fullscreen |

[Watch a short scripted in-engine demonstration](docs/floodline.mp4)

## World and measurements

Blender 4.3.2 supplies the cars, elevated train and street furniture. Godot 4.7.2 assembles the district, animates the train and renders the weather, lighting and street reflections. The buildings are exterior sets and the cars are parked.

The 640 m square district includes raised blocks and sidewalks on a 5 m grid. Two shallow-water simulations each deliver 60 mm/h for 15 minutes, with a 32 cm crown on Canal Avenue in one run. The game interpolates between recorded states every 30 simulated seconds and plays the storm at four times real time. **Q** compares two histories at the same time. It does not simulate a sudden change in the road.

The scanner and gauges use the original depths in millimetres. The visible water height is exaggerated so you can see the difference on foot. Aim at open pavement as the scanner can read through props. The synthetic model has closed boundaries, no sewers or infiltration, and no flow obstruction from street furniture or cars. It cannot predict real flood hazards. See the [numerical notes](docs/numerical_methods/wetting-drying-and-well-balanced-scheme.md).

## Edit, build and test

See [Linux release instructions](unreal/README.md#build-the-linux-player-archive) for the Unreal game. The following tools work with the original Godot project and its source assets.

- Open [game/project.godot](game/project.godot) in Godot 4.7.2 or run `./play.sh` for the editable project. The launcher checks the local runtime in `.tools/arch/usr`, then `GODOT` or `godot` on PATH. All assets are included.
- Run `./blender.sh` to open [the editable model collection](artwork/city_kit.blend). Export edited objects to their matching files in `game/props`. Running `./blender.sh -b --factory-startup --python-exit-code 1 --python scripts/urban_kit.py` **overwrites both the blend file and GLBs** with the generated originals.
- Run `./setup.sh` to prepare Python. Use `.venv/bin/python scripts/city_storm.py` to recreate `game/city.bin`. The generators for shop signs, textures and effects, and train sound are `scripts/city_signs.py`, `scripts/game_data.py` and `scripts/rail_sound.py`. Use the same Python interpreter for each. Reimport changed assets with `./play.sh --headless --import`.
- Run `.venv/bin/python -m pytest -q` for the numerical and data tests. Run `./play.sh -- --verify` for the GPU check of both avenue layouts, drone, scanner, gauge routes, report and reset. Captures go to `/tmp/lucid-*.png`. Use `./play.sh -- --tour` for a scripted tour.
- `./scripts/package_linux.sh` rebuilds the workstation executable using the local Arch Godot engine. Run `./scripts/install_menu.sh` after moving this project. For another platform use the Godot editor with the appropriate export templates and include `city.bin` as a non-resource file.
- The previous hillside game is preserved locally under `archive/hillside/Floodline/LUCID`. The [earlier tabletop exhibit](docs/tabletop.md) remains available separately in `index.html`.
