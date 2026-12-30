# LUCID — Floodline
## Phase 1: Signal Lost | Gameplay design and implementation brief

**Project:** LUCID — Floodline / Bay City  
**Engine:** Unreal Engine 5.9.0 (existing C++ project, Linux/Vulkan SM6)  
**Status:** Approved creative direction; implementation pending  
**Target:** First complete playable mission, approximately 5–10 minutes on a first playthrough  
**Performance target:** 60 FPS desirable on the development laptop; sustained 30 FPS minimum  
**Document purpose:** Give Codex one self-contained, actionable brief to continue development after the previous handover.

> **Instruction to Codex:** Implement Phase 1, not just a design mockup. Work incrementally in the existing Unreal project. Read `HANDOVER.md`, `README.md`, `BACKLOG.md` and the source files before changing anything. Preserve the existing working survey, city visuals, traffic, metro, weather and performance. Use the older Godot game only as a reference. Do not restart the game in another engine, replace the city or build Phase 2 prematurely. This brief proposes gameplay; the existing code and measured results are the source of truth about what is already implemented.

---

# 1. Product direction

LUCID is transitioning from an atmospheric flood-survey simulation to a first-person urban mystery thriller. Bay City is the primary character: a wet, detailed, believable city with active traffic and a running elevated metro. The gameplay should give the player a reason to explore, notice environmental clues and care about what happens next.

## Design pillars

1. **Atmosphere first.** Environmental storytelling through rain, fog, wet streets, lighting and unsettling radio transmissions. Preserve the realistic architectural treatment rather than adding arcade-style visuals.
2. **Purposeful exploration.** Every visit to a district has a tangible task or discovery. Avoid simply sending players to repetitive floating markers.
3. **Physical, understandable interactions.** Collect a fuse, inspect a gauge, repair a relay, inspect a log, and send a dispatch recommendation. Each task must have visible feedback and alter mission state.
4. **A complete small experience.** Clear beginning, middle, climax, ending and replay. A polished 5–10 minute mission is better than a large unfinished feature list.
5. **Performance is a feature.** Retain the existing default rendering profile, budget new lights and effects, and test on the RTX 2050 before enabling costly features.
6. **Build for the next phase without implementing it.** Keep mission, inventory, interaction and dialogue state separate enough to support future missions; do not build a generalized open-world framework now.

### Intended feel

Slow-burn urban suspense rather than constant horror or action. The world should initially feel like a normal city during a severe storm; a subtle irregularity emerges as the player completes an ordinary assignment. No combat, monsters, scripted jumpscares or major cinematic sequences are required.

---

# 2. Existing technical foundation

The following information comes from the 25 December 2026 handover and README. Recheck it against the actual working tree before implementing.

| Component | Existing or documented state | Phase 1 treatment |
|---|---|---|
| Engine and map | UE5.9; `/Game/BayCity_04/EastMarket` | Keep active map unless a safe, versioned map change is necessary |
| Game mode | `/Script/LUCID.SurveyMode` | Extend carefully; preserve survey behavior and tests |
| World | Approx. 640 m square; 636 meshes, 2.2M unique triangles | Reuse existing streets, no new district |
| Player | Manual walker movement, collision boxes, sprint/jump, first-person camera | Reuse and validate collision |
| Survey | E hold (0.7 s, 4.5 m) at 3 gauges; mask 1/2/4 | Retain all gauges and integrate into mission |
| Storm | Playback of synthetic 15-minute flood; P and T controls | Preserve; mission progression must not depend on debug weather/time |
| Flood data | Raised and level road histories in binary; UE world currently raised | Read both through explicit layout queries if needed; live world switching is deferred |
| Traffic | 72 parked, 120 moving; 12 lanes; 36 s traffic-signal cycle | Preserve behavior; do not add vehicle driving |
| Metro | Five coaches, 55 s loop; spatial sound | Preserve loop and sound; relay repair does not require actual railway switching |
| Shops | Recesses, displays, parallax interiors; inaccessible | Put mission props on accessible exterior/covered areas |
| Lighting | 338 shop downlights, wet reflections, rain shelter | Preserve; use only a few nearby, budgeted effects |
| UE drone/scanner | Pending | Optional follow-up, not a mission dependency |
| Godot version | Earlier working drone, scanner and layout comparison | Reference only; no regression or migration required |
| NPCs | Not yet implemented | No animated NPC requirement for this phase |

### Development environment

- Project root documented as `/home/sanjeet/Documents/ChatGPT/archnoir`.
- Arch Linux, Niri/Wayland; Intel i5-11400H; approximately 23 GiB usable system RAM; NVIDIA RTX 2050 laptop GPU, 4 GiB VRAM.
- Installed UE editor documented at `.tools/ue5/Engine/Binaries/Linux/UnrealEditor`; launch via existing scripts.
- Default graphics profile uses adaptive resolution, TAA and screen-space reflections, with Lumen off. Do not silently enable Lumen or switch to an expensive profile for the main performance benchmark.
- The active map, map pointer and config should be checked before making edits: `unreal/Saved/BayCityMap.txt`, `unreal/Config/DefaultEngine.ini`, and the actual `.umap`.

### Recorded baseline (before this phase)

From `build/ue/survey-20261224-113743.log` as cited in `HANDOVER.md`. Visible 1920×1080 test with audio, rain and traffic, 1,290 post-warmup frames. This is a short run at the existing graphics profile, **not** a guarantee of native-resolution or sustained performance.

| Segment | FPS | p95 frame time |
|---|---:|---:|
| East Market | 68.96 | 15.80 ms |
| West Station | 71.22 | 15.00 ms |
| Harbor Exchange | 74.40 | 15.25 ms |
| Full route | 72.00 | 15.37 ms |

Previous screenshot also showed about 99% GPU load, approximately 1.3/4 GiB VRAM allocated in btop, 16% aggregate CPU load and warm CPU/GPU temperatures. Treat these as one snapshot, not a diagnosis of thermal throttling. Benchmark without recording, and compare like-for-like settings, including render scale.

---

# 3. Scope and delivery milestones

## P0 — Required for a complete playable release

- One complete mission, **Signal Lost**.
- Explicit mission state and objective tracking.
- Robust reusable nearby-object interaction system; retain existing gauge hold behavior.
- One physical fuse collectible and a relay cabinet with a small logical puzzle.
- Three flood gauge readings from the existing district.
- One discoverable anomaly at Harbor Exchange, with a short evidence entry.
- Dispatcher messages using an unobtrusive radio/subtitle HUD. Text-only is acceptable and preferred for initial iteration.
- Two final dispatch recommendations, with distinct written outcomes based on the player's choice.
- Mission completion summary; allow exploration and restart without duplicate rewards or repeated ending triggers.
- Contextual prompts, objective/location indicator, sensible recovery/reset behavior.
- Automated coverage where possible plus an actual complete visible Unreal playthrough with test logs.

## P1 — Add after P0 is stable

- Toggleable flashlight with conservative lighting budget.
- Minimal field notebook / items display; a visual fuse pickup and distinct gauge housings.
- Surface-aware footstep audio (only if practical with available assets), radio static and interaction feedback.
- Subtle environmental feedback after the relay is repaired (indicator lights, short electrical hum, terminal status).
- Minor prompt and UI polish, accessibility adjustments, additional route testing, optional simple chapter summary.

## P2 — Optional subsequent tasks, not Phase 1 release blockers

- Drone flight, remote scanner, live road-height preview and time seeking from the original Godot implementation. These are substantial technical features; follow the handover's road, flight and collision guidance if tackling them later.
- A small number of ambient pedestrians as a separate performance-tested update.
- Broader city audio, station passengers, additional recordings or clues.

## Explicitly out of scope

Combat, weapons, monsters, chase AI, cutscenes, animated dialogue characters, shops/interior levels, driveable vehicles, new city districts, complex inventory, crafting, multiplayer, procedural missions, hunger/thirst, detailed survival stats, fully simulated floods, real disaster forecasting, and Phase 2 campaign content.

If a feature threatens the P0 sequence or baseline performance, simplify or defer it. Progress should not depend on an unfinished P2 feature.

---

# 4. Mission: Signal Lost

## 4.1 Premise and player role

The player is a municipal field technician working an unusually severe nighttime storm. Three local monitoring points have gone partially offline, and a field communications relay serving the district is failing. The dispatcher sends the technician to restore contact, check the readings and send a triage recommendation to the emergency operations desk.

During the repair, a log appears that has no matching origin in the known municipal network. At Harbor Exchange, the same unexplained transmission is found again. The assignment ends with the essential work completed, but the origin of the message remains unresolved.

The player is not a police officer or a soldier. Their tools are a field flashlight, field notebook and a replacement fuse; the initial stakes are understanding and restoring infrastructure.

## 4.2 Mission pacing

Times below are target durations, not mandatory timers. A player can pause to explore or take longer without losing the mission. Keep the existing storm clock distinct from mission progression.

| Beat | Location | Target duration | Player activity |
|---|---|---:|---|
| Arrival | Existing spawn/intersection | 30–60 s | Receive assignment, learn controls, follow first marker |
| Inspection | East Market | 1–2 min | Read gauge, examine maintenance cabinet, collect fuse |
| Repair | West Station | 2–3 min | Install fuse, solve relay puzzle, verify station gauge |
| Investigation | Harbor Exchange | 1–2 min | Read gauge, inspect anomalous transmission |
| Decision | Harbor Exchange field terminal | 30–90 s | Review evidence, choose dispatch priority, receive ending |

No scripted action should force a player to stand still on a road, sprint through a red light or enter blocked geometry. All mission-critical objects must be accessible on foot from legal, stable sidewalk or sheltered street-level ground.

## 4.3 Beat 1 — Arrival

**Spawn:** Reuse the existing starting point. Do not move initial spawn until its collision and visibility have been verified.

**Opening:** Normal gameplay begins immediately; show a brief location/title treatment if desired (do not lock the camera for a long intro). Play the first radio text once. Show an uncluttered objective marker for East Market.

Suggested display:

```
SIGNAL LOST
Bay City • Night shift

OBJECTIVE
Investigate the East Market monitoring station.
```

**Onboarding:** Show first-time prompts only when applicable: WASD/mouse for travel; E when an interactable is targeted; Tab for field notes. Do not cover the scene with a full instruction screen.

## 4.4 Beat 2 — East Market

**Main objective:** Inspect the field gauge and recover a replacement relay fuse.

1. Travel to the existing East Market gauge. Keep the existing 0.7-second E hold and gauge detection (within 4.5 m).
2. Gauge recording grants the existing East Market survey bit (1), once only. Show the reading and a concise radio response.
3. A nearby accessible maintenance cabinet is identified. Interacting with it reveals a spare fuse, visually recognizable and highlighted only when close or aimed at.
4. Interact to pick up the fuse. Add exactly one `RelayFuse` to the mission inventory. Remove or visibly empty the collectible source.
5. Update mission objective to West Station. The player may revisit East Market, but cannot collect unlimited fuses or duplicate the reading.

**Placement:** Reuse an acceptable asset if available. A simple industrial cabinet and fuse are sufficient. Prefer a doorway recess, sheltered pavement or utility wall beside the gauge, not an inaccessible shop interior. Derive placement from actual collision tests, not the gauge XYZ alone.

**Out-of-order handling:** The player can physically reach other sites before East Market. Existing survey readings may be recorded at any point. Tasks that require the fuse must explain the missing prerequisite rather than silently failing or teleporting the player. Record valid survey data once, and avoid requiring the player to re-record a pre-collected gauge.

## 4.5 Beat 3 — West Station

**Main objective:** Bring the communications relay back online and confirm station data.

1. Find a clearly distinct repairable relay cabinet near the West Station gauge, placed on accessible pavement under or near the elevated railway where practical.
2. Interacting with the relay without the fuse produces a clear hint: `Replacement fuse required.`
3. If the fuse is held, E installs it. Consume it once, change cabinet state to `FuseInstalled`, and illuminate only a small status indicator. Installation is persistent for the current run, even if the player backs out.
4. Open the circuit panel. Show circuits A, B, C and D and the maintenance note:

   `Isolate circuit B. Restore all remaining circuits.`

5. Player toggles circuits with 1, 2, 3 and 4 or clickable controls if an existing UI approach supports them safely. Enter verifies the configuration. Esc closes the panel, not the game.
6. Correct state is **A ON, B OFF, C ON, D ON**. Incorrect combinations show concise feedback and allow unlimited retry. No electrical damage, arbitrary countdown or consumable penalty.
7. Correct confirmation changes relay to `Online`; a status light or small audio cue confirms success. Reopening an online panel must not consume another fuse or re-trigger mission events.
8. Obtain the West Station gauge reading (bit 2) if not already logged. Reveal the suspicious communication and update objective to Harbor Exchange.

### Panel example

```
WEST STATION — RELAY 04                      OFFLINE

Circuit   A         B         C         D
          OFF       OFF       OFF       OFF
Keys      [1]       [2]       [3]       [4]

Maintenance note: Isolate circuit B. Restore all remaining circuits.
[Enter] Verify configuration       [Esc] Close panel
```

This is an approachable first puzzle. The player acts on information rather than merely pressing E at another marker. Optionally place the note on the inside of the cabinet or adjacent weatherproof label, provided it remains easy to read and does not require a new inventory UI. Do not overengineer a wiring simulation.

**Modal UI and input:** Pause walker movement and look while the relay panel owns input. Suppress world E/Q/P/T interactions while the panel is open. Restore ordinary input on close. The player may leave and return with their fuse installation and switch configuration intact. Avoid accidentally triggering sprint, WASD movement, or game exit from panel controls.

**Story clue:** After repair, the relay receives a buffered log from an unrecognized sender. It includes a local address at Harbor Exchange. This is evidence, not a new waypoint teleport or a separate puzzle.

## 4.6 Beat 4 — Harbor Exchange

**Main objective:** Verify the last reading and investigate the signal.

1. Walk to the existing Harbor gauge; record the reading (bit 4) if necessary.
2. Inspect a nearby weatherproof terminal or small service panel. Reuse the relay visual language, but distinguish it with a label, silhouette or colored status indicator.
3. The terminal is searchable before the relay repair, but its anomaly log is unavailable until communications are restored. Explain the prerequisite if encountered early.
4. Interact with the terminal to open the buffered message. Add `UnidentifiedTransmission` to field notes once.
5. Reveal a small, unsettling inconsistency that will remain unresolved in Phase 1:

```
NETWORK EVENT — 23:47
ORIGIN: NOT REGISTERED
DESTINATION: HARBOR EXCHANGE
PAYLOAD: HOLD POSITION. DO NOT RESET THE CLOCK.
STATUS: RECEIVED BEFORE RELAY RECOVERY
```

The 23:47 value is a fictional wall-clock timestamp in a log, independent of the flood simulation's minute counter. Do not synchronize them or represent the anomaly as a real-world calculation error.

6. After inspecting the message and completing all required readings, the terminal enables a dispatch recommendation.

**Suspense:** Use existing ambiance and a brief pause/static or indicator flicker if practical. Do not spawn a monster, introduce an enemy AI or explain the entire conspiracy. The player's discovery is the story climax for this small build.

## 4.7 Beat 5 — Dispatch decision and ending

The dispatcher reports that only one additional field crew is immediately available. The technician has restored communications; now they choose which area receives the next inspection/assistance team. This is a fictional narrative decision, not public safety advice.

Present a compact report at the Harbor terminal showing the three final recorded-model depths at the **fixed simulated 15:00 endpoint**, clearly labeled as the forecast/model endpoint. This avoids making decisions depend on the visit order or debug time. Preserve separate on-visit readings in the notebook.

| Area | Raised-road model at 15:00 | Narrative relevance |
|---|---:|---|
| East Market | 107.09 mm | Higher modeled pooling at street gauge |
| West Station | 13.46 mm | Lower modeled pooling; important transit link |
| Harbor Exchange | 116.63 mm | Highest modeled pooling; unusual communication |

Numbers should be loaded/computed from the existing data, not hardcoded UI constants. These values are reference expectations at gauge center; interaction-position samples can differ. Show appropriate rounding (e.g. 107 mm) to keep the report readable.

**Decision A — District patrol:** Dispatch to the affected market/harbor streets, starting with the highest modeled reading. Prioritizes checking broader street disruption and the unusual terminal. The station keeps its restored relay but receives no extra inspection before the mission ends.

**Decision B — Station patrol:** Dispatch to the West Station transit access area for an extra infrastructure inspection, protecting continuity of a critical connection. The market and harbor await further checks.

Both choices are legitimate narrative priorities. Do not claim that 10 cm of simulated water makes a street lethally unsafe or that the model predicts real flood hazards. Do not claim an evacuation, train stoppage or casualties unless implemented in a later phase. A distinct radio response and summary are sufficient consequences for P0. P1 may persist a visible dispatch status on the corresponding terminal/field notebook.

Choosing a radio option is reversible until explicit confirmation. Confirm once with Enter; Tab/Esc closes the report and returns to exploration before confirmation. Guard against rapid repeat input. On confirmation, record the branch and show the completion result exactly once.

### Completion summary

```
SIGNAL LOST — COMPLETE
Communications relay: ONLINE
Monitoring stations: 3/3
Unidentified transmission: RECOVERED
Dispatch priority: [DISTRICT / STATION]

Dispatcher: "Good work. Keep the log. We'll look at it when you get back."

[Continue exploring]   [Replay mission]
```

End with the recovered message as the hook for Phase 2; avoid a forced cliffhanger cutscene. If the player continues exploring, the city continues functioning, repaired status remains visible, and the ending cannot trigger again. Replay resets mission-owned state, collectibles, gauges, panel and dialogue flags.

**Important scope decision:** The earlier handover proposes comparing raised and level road designs and switching the actual road. This brief keeps the live avenue switch, drone and remote scanner outside the required mission. If a comparison report is low-cost to reuse from the existing survey, keep it available as optional engineering context, explicitly label it as a counterfactual planning comparison, and never present the player as physically rebuilding a road on command. Do not tie the final dispatch to a pending shader or terrain rewrite.

---

# 5. Original radio script and writing guidance

Deliver as editable data (small C++ table, existing data structure, or simple local JSON/CSV if that is already practical); no voice actors, music, downloads or new dependencies necessary. Text-only transmission works for P0. Do not add a soundtrack without an explicit request. Use existing ambient sounds, and optional original short static/tones for feedback.

| ID | Trigger (one time per run) | Speaker | Line |
|---|---|---|---|
| R01 | Mission start | Dispatch | "Field unit, you're on Canal Avenue. We've lost contact with the local monitors. Start at East Market." |
| R02 | East reading logged | Dispatch | "Reading received. The West Station relay is still dropping packets. There should be a spare fuse in the maintenance cabinet near you." |
| R03 | Fuse collected | Dispatch | "That's the one. Take it to West Station and get the communications relay online." |
| R04 | Relay reached without fuse | Player/status | "The relay fuse is missing. I need the replacement from East Market." |
| R05 | Fuse installed | Dispatch | "Power is back at the cabinet. Check the maintenance note before you reconnect the circuits." |
| R06 | Relay solved | Dispatch | "Relay is online. Wait. That message wasn't in the queue a minute ago." |
| R07 | West task completed | Dispatch | "I'm forwarding the destination. Check Harbor Exchange and see if the local terminal recorded it too." |
| R08 | Harbor anomaly inspected | Dispatch | "That's not one of our registered senders. Save the log. Don't clear it." |
| R09 | Report ready | Dispatch | "We've got one extra crew available. Review the readings and tell me where you'd send them first." |
| R10A | District choice confirmed | Dispatch | "Understood. I'll request a patrol of the market and harbor streets, starting at the harbor." |
| R10B | Station choice confirmed | Dispatch | "Understood. I'll request an extra inspection of the station approach." |
| R11 | Mission completed | Dispatch | "Good work. Keep the log. We'll look at it when you get back." |

Keep messages concise. Use text wrap, enough display time (roughly 3–6 seconds depending on length), a small radio queue so important lines are not overwritten, and a skip/advance mechanism if necessary. If optional sound is present, cap its loudness relative to the spatial train and tire audio. Avoid constant chatter; let the city atmosphere breathe.

Generic invalid interaction messages can be shown once per deliberate attempt, without adding repeated radio spam. For pre-collected gauges, trigger the appropriate task dialogue when the mission actually reaches that beat, or reword dynamically so the state stays accurate.

---

# 6. Mission state and mechanics

## 6.1 Recommended data model

Use names and data types adapted to existing code conventions. The following is a design contract, not a requirement to impose a new class hierarchy.

```cpp
// Illustrative: adapt to actual UE project conventions.
enum class ESignalLostStage : uint8 {
    Arrival,
    EastMarket,
    WestStation,
    HarborExchange,
    DispatchDecision,
    Complete
};

enum class ERelayState : uint8 { Offline, FuseInstalled, Online };
enum class EDispatchPriority : uint8 { None, DistrictPatrol, StationPatrol };

struct FSignalLostProgress {
    ESignalLostStage Stage = ESignalLostStage::Arrival;
    ERelayState RelayState = ERelayState::Offline;
    uint8 GaugeMask = 0;               // Existing 1/2/4 bits; share a single authoritative value.
    uint8 CircuitMask = 0;             // A=bit 0, B=bit 1, C=bit 2, D=bit 3.
    bool bFuseInInventory = false;
    bool bFuseEverCollected = false;
    bool bAnomalyInspected = false;
    EDispatchPriority Decision = EDispatchPriority::None;
    bool bEndingShown = false;
    // One-shot dialogue IDs, visit readings, timestamps as required.
};
```

Correct circuit mask = `0b1101` (13). Survey completion mask = `0b111` (7).

Do not duplicate the existing gauge mask in two unsynchronized systems. Either expose the current authoritative survey result or wrap it; ensure mission, HUD and old tests all see the same readings.

## 6.2 Stage advancement rules

| Current stage | Advance when | Result |
|---|---|---|
| Arrival | Mission initial state established | Queue R01, target East Market |
| East Market | East gauge logged AND fuse collected | Set West objective |
| West Station | Relay online AND West gauge logged | Set Harbor objective, enable anomaly log |
| Harbor Exchange | Anomaly inspected AND all three gauges logged | Enable dispatch and report |
| Dispatch Decision | Valid priority explicitly confirmed | Freeze chosen branch, show completion |
| Complete | Replay requested | Reset all mission progress and relevant existing survey data |

Stage transitions should be recomputed from durable facts after each successful event; they should not require a fragile exact interaction order. Allow existing gauge recording before the expected stage. The intended critical path is linear, but the city is still open to exploration. If a later requirement is fulfilled early, retain it and advance once its prerequisite stage is satisfied. Do not jump past required physical tasks. Fuse pickup requires East inspection in the guided path; if visited early, show the current prerequisite or allow pickup consistently and ensure no softlock. Choose one behavior and test it (recommended: allow pickup after East gauge is logged).

### Event semantics

- `RecordGauge(id)`: validate ground/position, hold duration and not previously logged; award bit once.
- `CollectFuse()`: ensure East gauge recorded and collectible available; set inventory and recovered flag once.
- `InstallFuse()`: require fuse held and relay offline; consume once; persist cabinet state.
- `ToggleCircuit(index)`: valid only in active panel with fuse installed and not online; constrain index 0–3.
- `ConfirmCircuit()`: validate mask; transitions to online only on success, and only once.
- `InspectAnomaly()`: require relay online and West task completed; log evidence once.
- `ConfirmDispatch(priority)`: require stage ready, 3/3 readings, repaired relay and evidence; accept a valid choice once.
- `ResetMission()`: close dialogs, clear mission-owned data and props, restore baseline survey weather/time defaults using existing behavior, reset player to valid spawn.

Use a deliberately small in-memory implementation for P0. Disk save/load is not required. Home recovery retains progression; restarting the app may reset the mission. If a durable checkpoint is implemented later, version it and avoid corrupting existing Saved data.

## 6.3 Interactable targeting

Extend the current walker/HUD design rather than creating a second contradictory movement/input system.

- Stable interaction IDs: `GaugeEast`, `GaugeWest`, `GaugeHarbor`, `SpareFuse`, `WestRelay`, `HarborTerminal` (names are examples).
- New items use explicit proximity and facing tests; aim for roughly 2–3 m of physical reach. Keep the gauge's current 4.5 m and hold behavior unless testing shows a change is necessary.
- Single best eligible target per frame, deterministic tie-breaker (distance/aim), visible target prompt, range validation again when activation is committed.
- Project-specific batched meshes may lack collision. Do not depend on a generic line trace alone: use existing manual blocking geometry or validated explicit occlusion where needed. Prevent interaction through walls or from the wrong side of an inaccessible façade.
- For gauges, preserve 0.7 s continuous hold; release E, leaving range, loss of target, a modal change or Home/restart cancels partial progress without awarding data.
- For fuse, relay and terminal, use deliberate E press edge (or an equivalent short, clearly labeled interaction); do not fire every tick while held. If a player holds E to log a gauge, releasing must be required before an adjacent pickup can activate.
- Interactions fail clearly and safely when prerequisites are missing. Completed objects remain inspectable but never duplicate items, stage changes, scores or dialogue.
- Marker and current objective should update from actual stage, not independent scripted timers.

## 6.4 Inventory and evidence

P0 inventory is a few flags, not a grid, item database or drag-and-drop system.

| Entry | State |
|---|---|
| Relay fuse | Not found → Held → Installed |
| Survey readings | Three independently recorded entries, visit time and gauge/model depth |
| Unidentified transmission | Missing → Recovered |
| Dispatch | Unsent → District or Station |

Use `Tab` to display a single field notebook/readings panel; retain existing survey data and controls. Show current task, items and evidence together or through simple tabs if already supported. Do not add a separate inventory key just to open a mostly empty screen.

## 6.5 Flashlight and contextual polish (P1)

- Use `L` as a proposed flashlight toggle to avoid reserving `F` (drone in the handover).
- Camera-following, narrow beam, sensible reach, intensity consistent with scene exposure. Start with inexpensive lighting; shadows optional on the lowest profile. Keep it off by default if that suits the opening.
- No battery drain system, no mandatory darkness puzzle until tested. All P0 objects remain locatable without a flashlight.
- Gauge silhouettes: use recognizable housings and labels `EM-01`, `WS-02`, `HE-03`; distinct but believable physical instruments.
- Use existing UI/HUD draw path before adding a heavy UI system. Keep world effects local near player; do not add hundreds of dynamic or shadow-casting lights.

---

# 7. Controls and HUD

## 7.1 Proposed control map

| Input | Behavior |
|---|---|
| WASD / Mouse | Existing move/look |
| Shift / Space | Existing sprint/jump |
| E | Hold for gauges; deliberate press for pickup/relay/terminal |
| Tab | Field notebook, current objective, gauge readings and evidence |
| H | Hide/show HUD for recording or immersion; do not alter mission state |
| P | Existing flood replay / restore time (debug/survey behavior) |
| T | Existing weather cycle (debug/survey behavior) |
| Home | Recover at starting point; keep valid mission progress |
| R | Restart current mission (outside modals); clear all mission-owned progress |
| Esc | Close active modal first; otherwise honor existing game exit behavior |
| 1–4 / Enter | Toggle circuits and verify in relay modal only; explicit confirmation in dispatch modal |
| L | Flashlight (P1) |
| Q / F / RMB / brackets | Do not repurpose; reserved for deferred layout/drone/scanner/time mechanics |

Keep controls consistent with the current `Tick` key polling code or consolidate into a safe edge-triggered input layer. Ensure there is one owner of each interaction when a modal is active. Debounce rapid key repeats; do not unintentionally close the game when dismissing a panel.

## 7.2 HUD principles

- Restrained, readable type and color; no large permanent tutorial card or unnecessary decorative badges.
- Current objective in top-left or other unobtrusive area, small destination label/marker with distance when appropriate, one center interaction prompt, small crosshair, radio subtitles lower center.
- Actual mission panel/report should be comprehensible at 1080p and lower resolutions. Test longer texts at the actual font size with no overlaps.
- Use explicit state feedback: locked requirement, holding progress, collected, installed, online, recovered, confirmed. Do not use color alone to encode puzzle or mission state.
- H affects HUD rendering, not interaction rules or mission state; ensure no hidden modal captures input when a player expects recording mode.
- No new expensive animated overlays or intrusive minimap for P0. Preserve the existing gold markers/guide and build on them where practical.

Example minimal HUD:

```
SIGNAL LOST
Restore communications at West Station (180 m)

                             +
                    [E] Install spare fuse

DISPATCH: "Take it to West Station and get the relay online."
```

The screenshot aesthetics, existing muted dark noir lighting and scene palette should guide final colors. Do not make the game look like a generic arcade UI.

---

# 8. Integration plan for the existing project

## 8.1 Inspect first

1. Read project `AGENTS.md` if present and all three handover documents.
2. Inspect working-tree status and available disk space; verify the active project, map and module.
3. Read `unreal/Source/LUCID/Survey.cpp` and `Survey.h` (look for `ASurveyWalker`, `ASurveyHUD`, `BeginPlay`, `Tick`, `Target`, `Sample`, `Verify`, `RunRoute`, `DrawHUD`, `ResetWalk`, `Blocked`, `Step` and `CalcCamera`).
4. Inspect `CityMotion.cpp` / related header and `Traffic.h` to avoid disturbing traffic, train and ground contact. Review how interaction, map data and input are currently verified.
5. Inspect the active tools/scripts, existing assets and their collision setup. Confirm how props can be placed without rebuilding the entire map. Prefer small additive C++ actors/props or a minimal safe, versioned map modification using the project's actual workflow.
6. Run baseline checks and a visible normal launch before edits if possible; record result and render profile. Do not declare existing baseline tests passed without running them.

## 8.2 Suggested source responsibilities

| Area | Implementation guidance |
|---|---|
| `Survey.h` / `Survey.cpp` | Integrate mission state with walker, input, targeting, existing readings, reset and HUD. Keep movement logic intact unless a concrete bug needs a focused fix. |
| New `SignalLost.h/.cpp` (if appropriate) | Separate mission transitions, dialogue payloads, puzzle checks, inventory flags and ending selection from rendering/input. Match project's style; prefer pure/testable logic. |
| Mission world props | Small component/actor definitions or runtime placement in the existing active level; simple physical labels and status visuals. Validate actual ground coordinates and occlusion. |
| `CityMotion.cpp`, `Traffic.h` | No changes required for P0 unless integration reveals a real regression; retain behavior, do not fake a separate traffic simulation. |
| `unreal/Tools/build_level.py`, materials | Only change if essential to additive assets. Avoid large rebuild or shader work as a prerequisite. If geometry/assets need import, follow handover's preparation, backup and versioned-map procedure. |
| Existing `tests/` and `scripts/test_survey.sh` | Preserve old tests; extend with mission-specific pure logic and integrated route verification. Add a distinct mission route/test flag if necessary, document actual commands. |
| `README.md`, `BACKLOG.md`, `HANDOVER.md` | Update after real implementation with shipped controls, test results and actual next task, not aspirations described as shipped. |

Suggested names are not guaranteed to exist. Do not create redundant components if equivalent systems are already in the project. Avoid broad refactors. If the active map or build differs from this brief, adapt to the working source and document the difference.

### Coordinates and survey data

Existing UE coordinates use cm, X north, Y east, Z up. These are gauge centers, not approved prop locations:

| Gauge | Bit | X, Y (cm) | Raised / level at 12:00 (mm) | Raised / level at 15:00 (mm) |
|---|---:|---|---:|---:|
| East Market | 1 | -3250, 2250 | 83.26 / 30.03 | 107.09 / 37.67 |
| West Station | 2 | 4750, -2250 | 12.25 / 29.54 | 13.46 / 37.37 |
| Harbor Exchange | 4 | 12750, 1750 | 93.06 / 29.33 | 116.63 / 36.88 |

Spawn documented at X -6100, Y 195. Walker eye height 174 cm; FOV 92°. Confirm these against implementation. Use the existing ground functions and actual walkable boundaries to place mission objects. Do not assume an arbitrary 3 m offset will be clear.

`game/city.bin` and `unreal/Content/Survey/depths.bin` are documented as equivalent little-endian float32 depth arrays `[2,31,128,128]` (meters). Layout 0 raised and 1 level. Frame 24 corresponds to 12:00; frame 30 to 15:00. Existing bilinear sampling uses `u = Y/500 + 63.5`, `v = -X/500 + 63.5`. Keep originals intact. If adding a fixed endpoint report, use the existing sampling interpolation or a validated independent explicit time/layout query. The dataset is synthetic, with closed boundaries and no sewers/infiltration; not suitable for real safety predictions.

## 8.3 Protect the project

- The handover reports a previously untracked working tree and no commits on master. Do not assume Git can restore local work. Do not run destructive cleanup/reset, overwrite art source, or delete engine/import assets.
- Existing `build/ue/before-gameplay/` backup is incomplete. Before editing, create a new targeted timestamped backup of every additional source, config, active map and asset that will be edited in place. Keep original backups intact.
- C++ edits generally require only module rebuild. If modifying imported materials or geometry, close the editor first and follow tested refresh/build scripts. Make sure asset saves and map pointers are correct.
- Do not rerun one-off recovery `resume.sh` / `resume.py` against the finished map; the handover explicitly warns against this.
- Do not install another engine, generate massive assets, or consume disk unnecessarily. Prefer current assets and tiny additive props. Ask before operations requiring sudo or broad destructive changes.

---
# 9. Incremental implementation sequence

Follow this order. At the end of each milestone, compile, run relevant tests, document the changes and leave the project runnable. Avoid a single large speculative rewrite.

## Milestone 0 — Protect and establish baseline

- Verify repository and project status; save targeted backups.
- Verify current map and normal launch profile, run existing survey/traffic checks.
- Record paths and any existing failures. Establish before/after FPS route under the same settings, if possible.
- If the project cannot build before edits, investigate that blocker separately; do not conceal it by replacing the project or marking checks passed.

**Exit gate:** Known working baseline or clearly documented pre-existing blocker; no destructive changes.

## Milestone 1 — Mission scaffold and interaction

- Add a small durable mission state model and stage transitions.
- Preserve legacy gauge behavior and allow all three readings in any order, including early collection.
- Add nearby interactable detection, range/occlusion checks, press versus hold, modal input ownership and contextual prompts.
- Add a minimal objective and radio text system.
- Add reset/recovery logic with one authoritative set of gauge readings.

**Exit gate:** Walk to every gauge, gather readings, recover with Home, replay with R, verify no duplicate awards; no new visual or traffic regressions.

## Milestone 2 — Mission world objects and repair gameplay

- Place East Market cabinet and spare fuse, West Station relay and Harbor terminal.
- Implement pickup and inventory transitions with actual in-world feedback.
- Implement relay installation and circuit panel; preserve partial repair state across panel closes.
- Add correct/incorrect confirmation and visual online feedback.
- Verify object accessibility from street level and route marker behavior.

**Exit gate:** Player can pick up a real mission object, use it on a distinct relay and solve the panel. Wrong input, early visits and repeated interactions do not break progression. At least one tested visible playthrough reaches the repaired relay.

## Milestone 3 — Complete the story loop

- Add the Harbor anomaly and evidence entry; make recovery contingent on completed repair and West reading.
- Build fixed-endpoint dispatch report from real project data.
- Implement both recommendations, explicit confirmation and one-time branch responses.
- Implement mission summary and continued free exploration or reset.
- Integrate notebook and all written dialogue. Avoid duplicate radio cues with pre-collected gauges.

**Exit gate:** Starting from a fresh normal UE launch, a player can complete the mission without manual state edits. Both ending choices are tested; restarting restores the original mission.

## Milestone 4 — Polish and performance validation

- Improve object recognition, concise prompts, subtitles and status feedback. Add conservative P1 flashlight or sounds only after P0 is stable and the hardware allows it.
- Run lower-resolution HUD checks, H recording behavior, rain-heavy route, collision, traffic and metro regression tests.
- Benchmark default profile before/after, including a longer session, measure FPS, p95/p99 if available, frame spikes, peak VRAM and temperatures.
- Capture representative before/after screenshots separately from the benchmark.
- Update README, backlog and handover with exact shipped behavior, active map, known limitations, command/log paths and next real development task.

**Exit gate:** All P0 behavior works, regression results are recorded, performance is within the target or deviations are honestly documented. The player does not need to edit a config, enable developer tools or know how the old survey worked to finish the mission.

## Stop and report if resources run out

Complete the smallest stable milestone before adding more systems. Preserve compilable work. If Codex context or usage is limited, keep an up-to-date `HANDOVER.md` describing what was actually completed, exact files changed, test status and the next concrete task. Do not leave documentation claiming the mission exists if only the scaffold is working.

---

# 10. Testing and acceptance criteria

## 10.1 Existing baseline checks

Run from project root using the documented local environment. Inspect actual tool paths and scripts before execution.

```bash
.venv/bin/python -m pytest -q tests
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -O2 tests/traffic.cpp -o build/ue/traffic-check
build/ue/traffic-check
./scripts/build_unreal.sh
LUCID_WINDOW=1 LUCID_AUDIO=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_FULL=1 ./scripts/test_survey.sh
```

The last command is the existing pre-gameplay gauge-route check. Verify whether additional mission route support must be added; do not pretend an environment variable or mission test already exists. Add new flags/tests only as needed, and document the exact new commands. The earlier `Verify` ran before `Motion` creation; assess actual integrated traffic after motion initialization as well.

Normal play:

```bash
./unreal.sh
```

Use `./unreal.sh --editor` for editor work, `./unreal.sh --light`/`--lumen` only for optional separate comparison. Use the same graphics profile as the prior recorded 72 FPS baseline when comparing performance. `./unreal.sh --check` is not a substitute for building and running the actual Unreal scene.

## 10.2 Mission functional test matrix

| Test ID | Scenario | Expected result |
|---|---|---|
| M01 | Fresh normal launch | Valid spawn; opening objective and R01 appear once; all mission state clear |
| M02 | Walk standard gauge route | Correct readings logged, mask 1 → 3 → 7; original route still works |
| M03 | Visit gauges in reverse/mixed order | All bits retained; completing earlier prerequisites does not demand already-recorded readings again |
| M04 | Release E early while sampling | No bit awarded; progress resets |
| M05 | Leave target while holding E | Interaction cancels; no stale prompt or reward |
| M06 | Collect prerequisite fuse | Exactly one fuse held, item source visibly changes, objective advances when ready |
| M07 | Repeated E on picked-up cabinet | No duplicate fuse, no duplicate one-shot dialogue |
| M08 | Visit West relay before collecting fuse | Clear missing-fuse message, no panel progression, player free to leave |
| M09 | Install fuse then dismiss panel | Fuse remains installed; reopen without collecting again |
| M10 | Test all 16 circuit masks | Only `0b1101` succeeds; other masks remain retryable |
| M11 | Rapid Enter / repeated verify after success | One relay transition and one success event; state remains online |
| M12 | Walk/look while panel open | World movement suppressed; panel controls operate; Esc closes modal without quitting |
| M13 | Visit Harbor terminal before repair | Clear prerequisite message; cannot collect inaccessible anomaly early; no softlock |
| M14 | Complete relay and anomaly inspection | Persistent evidence entry, correct objective progression and unique dialogue |
| M15 | Open report with missing gauge(s) | Cannot confirm decision; prompt identifies remaining task |
| M16 | Generate report at several storm times | Fixed endpoint model numbers match reference within appropriate data/rounding tolerance; choice not dependent on debug time |
| M17 | Confirm District Patrol | Correct distinct radio line and branch saved once; ending visible |
| M18 | Confirm Station Patrol in fresh run | Correct alternate line and branch saved once; ending visible |
| M19 | Cancel unconfirmed dispatch | Returns to exploration; no decision or ending recorded |
| M20 | Revisit terminal after completion | Ending cannot repeatedly trigger; summary and choice can be inspected |
| M21 | Home during partial interactions and between beats | Valid respawn, cancel transient interaction; retain logged gauges, fuse/relay, evidence and decision |
| M22 | R after partial repair / after completed mission | Clear gauges, collectible flags, relay, panel, notes, decision, radio one-shots and current objective; no duplicate actors |
| M23 | Repeated restart / rapid key press | No actor accumulation, memory growth from repeated UI creation, or repeated story triggers |
| M24 | H/Tab, modal or HUD transitions | No stuck input, hidden blocking modal or stuck hold progress; HUD readable and notebook consistent |
| M25 | Interact at object edge, behind obstacle or wrong floor | Correct range/facing/occlusion behavior; no through-wall or inaccessible pickup |
| M26 | Traffic, rain and time replay during mission | Existing traffic/metro cycles, audio, grounding and collision continue; mission facts do not reset or get fabricated |
| M27 | Walk/sprint/jump along curbs and prop routes | No sinking below streets, falling through new assets, teleport or collision trap; Home remains usable |
| M28 | Narrower/lower-resolution window | All objectives, prompts, long subtitle lines, panel controls and outcome report visible without clipping |
| M29 | Two consecutive full mission playthroughs | Both choices exercised without requiring editor intervention or hidden debug controls |

Automate state transition tests (including all circuit masks, idempotency and out-of-order facts) where feasible. Test physical targeting, collision, frame stability and input in visible UE, not only in isolated logic tests. If a test is manual, explicitly label it manual and state the observed result.

### Example expected logical progression (standard path)

```text
Start -> EastMarket, mask=0, fuse=NotFound, relay=Offline
East gauge -> mask=1
Collect fuse -> WestStation, fuse=Held
Install fuse -> fuse=Installed, relay=FuseInstalled
Toggle A/C/D -> circuitMask=13
Confirm panel -> relay=Online
West gauge -> mask=3, stage=HarborExchange
Harbor gauge -> mask=7
Inspect terminal -> evidence=Recovered, stage=DispatchDecision
Confirm District OR Station -> Complete, decision set, ending once
Continue -> Complete (no extra rewards)
R / Replay -> Initial mission state
```

This is a regression expectation, not a restriction on the order the player records accessible gauges.

## 10.3 Performance acceptance criteria

- **Minimum goal:** Actual playable route sustains at least 30 FPS on the RTX 2050, with responsive controls and without persistent stuttering. The goal is not based on a single btop snapshot.
- **Preferred goal:** 60 FPS or better on the default profile where practical. Keep the previous 72 FPS short-run baseline in mind. Investigate material regressions, e.g. more than ~10% average FPS loss or persistent increase in p95, before shipping expensive P1 effects.
- Run the same representative 1080p route and settings as baseline, honoring adaptive resolution; record actual render scale if obtainable. Use normal profile, identical weather and audio settings, no recording. Warm up before collecting results.
- Test a longer visible rain-heavy session (~10–15 minutes; repeat the route if needed) including the relay modal, flashlight if enabled and outdoor traversal. Consider sustained temperatures and laptop power state, not just short burst FPS.
- Capture average FPS, p95/p99 frame time or 1% low FPS where available, maximum frame time/spikes, count of frames over 33.33 ms, peak VRAM and RAM, GPU use and temperatures over time. Clearly mark unavailable metrics; do not invent or extrapolate them.
- A 4 GiB GPU must have memory headroom; avoid large new textures, shadow maps, high-resolution renders and thousands of extra actors. Current measured memory use is not a reason to fill VRAM.
- Profile expensive areas with available built-in Unreal stats (`stat unit`, `stat gpu`, `stat fps`, and supported GPU profiling tools). If the game is GPU-bound, prefer targeted optimization of lighting, material/reflective effects, shadow costs or render scale over indiscriminate geometry removal.
- Never modify the default graphics quality just to attain a misleading before/after FPS improvement. Report any visual/performance tradeoff explicitly.
- FPS caps are optional for comfort/power, not optimization proof. Keep the benchmark cap/config consistent and report any cap used. Benchmark and screenshot capture separately.

## 10.4 Visual acceptance criteria

- Nighttime city retains wet road appearance, storefront pools, architecture details and train/traffic presence.
- Mission objects have obvious distinct silhouettes, readable identifiers and plausible placement without floating, clipping, z-fighting or obstructing the sidewalk.
- Relay's installed/online state is clearly visible; no unexplained graphical shift of the entire city.
- No light leaking or excessive new shadow cost from optional flashlight/indicators. H still enables clean capture.
- All mission prompts and panels are readable without obscuring too much of the city; long messages do not overlap controls.
- Provide comparable screenshots: arrival, East pickup, West relay panel, Harbor log, final report. Capture at a matching view for before/after visual regressions when changes are significant.

---

# 11. Definition of done

Phase 1 is complete when the following can be demonstrated in an actual UE game session (not merely a source build or a static mockup):

- [ ] A new player understands what they are doing and why, after the opening message.
- [ ] All three locations are reachable with functioning existing movement and collision.
- [ ] East Market gauge and fuse pickup work, with persistent inventory and clear feedback.
- [ ] West Station repair requires the fuse and a valid circuit configuration; the panel is interactive, retryable and cannot be bypassed by key-repeat bugs.
- [ ] The Harbor anomaly is a real in-game discovery, recorded in the notebook.
- [ ] A meaningful report presents all three readings at a labeled fixed endpoint and the two distinct fictional dispatch priorities.
- [ ] Both conclusions work, are clear and are not endlessly retriggerable.
- [ ] The player can continue exploring and restart the mission; Home retains progress.
- [ ] Normal traffic, metro, weather, survey and existing controls still work.
- [ ] No new known blockers, crash, softlock, duplicated mission item or invalid position on the intended route.
- [ ] Required checks and actual visible playthroughs have run; logs and measured performance are recorded honestly.
- [ ] The project remains launchable with the existing Unreal launch command; README, backlog and handover reflect actual implemented behavior.

Optional P1 polish is welcome after the above, but should not determine whether a small initial mission is playable. No Phase 2 feature is necessary for these criteria.

---

# 12. Delivery and next handover

At the end of implementation, report:

1. **What changed:** mission features completed, actual controls, changed files/assets and active map.
2. **How to play:** launch command, opening route, objective controls, puzzle interaction, restart and endings.
3. **Verification:** exact build/test commands, pass/fail/untested status, actual full mission playthroughs, before/after performance conditions and measurements, representative screenshot paths.
4. **Known limitations:** absent/deferred P1/P2 features, any remaining bugs or measurable regression, whether the game remains dependent on the UE editor installation.
5. **Next action:** one concrete safe task, not a vague list. Update `BACKLOG.md` resume line accordingly. Update `HANDOVER.md` if work pauses or usage is exhausted.

Do not silently claim that a packaged build, voice acting, NPCs, drone flight, new map, live avenue switching, or sustained 60 FPS has been achieved if those features were not implemented and verified.

# 13. Phase 2 boundary (context only)

The eventual direction is a larger single-player urban mystery campaign (roughly 3–5 hours as a future design target), with investigation, NPCs, richer exploration, accessible buildings, a drone, transportation, evolving weather and power infrastructure, interconnected missions and meaningful story choices.

Signal Lost is mission one: it establishes the city, player role, communications anomaly and reusable task/interaction systems. In Phase 1, keep the answer to the mystery unresolved. Later goals should be designed after this initial mission has been tested and the player approves the direction. Do not attempt the campaign while implementing this file.

---

# 14. Short starting prompt for Codex

If this file is supplied as an attachment, copy it into the project root (or refer to its actual path) and use the following instruction:

> Read `LUCID_Phase_1_Gameplay_Plan.md`, `HANDOVER.md`, `README.md` and `BACKLOG.md` completely. Continue my existing Unreal Engine 5.9 LUCID — Floodline project. Implement Phase 1: Signal Lost incrementally, starting with Milestone 0 and the P0 mission. Do not work on Phase 2 or defer gameplay in favor of visual-only improvements. Keep my existing city, traffic, metro, weather, survey and default RTX 2050 performance profile intact. Protect uncommitted work and assets, use existing scripts and source conventions, and adapt the suggested architecture to the actual code. Compile, test and run the game visibly. Verify both endings and reset/recovery, and measure performance under comparable conditions. Prioritize a complete small playable mission over extra systems. Update the handover/backlog and report actual completed features, tests, performance and remaining issues; don't claim untested features work. If your usage limit is approaching, leave a runnable milestone and an accurate handover.

---

**Source and design note:** This plan is based on the supplied `HANDOVER.md` (25 December 2026), `README.md`, `BACKLOG.md`, and the gameplay direction agreed in conversation. Exact source structure, asset availability, command behavior and benchmark results must be reverified in the user's local project. All new narrative, mission mechanics, proposed controls and dispatch outcomes are design specifications, not claims of implementation. No project source files were modified in preparing this brief.
