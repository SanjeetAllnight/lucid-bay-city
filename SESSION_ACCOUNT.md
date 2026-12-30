# LUCID — Floodline (Bay City) | Complete Session Account & Handover

**Generated:** 26 December 2026 (04:13 IST)  
**Project root:** `/home/sanjeet/Documents/ChatGPT/archnoir`  
**Purpose:** Complete, factual account of everything inspected, changed, built, tested, measured, and still pending in this conversation, ready to hand directly to another coding tool.

> **Stop point:** **E1 (road reflection fallback) is NOT approved yet.** Do **NOT** start E2. Complete the user's E1 remediation checklist (Section 6) first, report back, and wait for explicit OK.

---

## 1. Environment, Target & Hard Constraints

- **Engine:** **Unreal Engine 5.9.0 ONLY** (NOT Godot; Godot build remains untouched as historical reference).
- **Editor binary:** `.tools/ue5/Engine/Binaries/Linux/UnrealEditor` (overrides: `UE_ROOT`, `UE_EDITOR`).
- **Active map:** `/Game/BayCity_04/EastMarket` (`unreal/Content/BayCity_04/EastMarket.umap`), game mode `/Script/LUCID.SurveyMode`, launcher `./unreal.sh`.
- **Host hardware:** Arch Linux, Niri/Wayland, Intel i5-11400H (11th gen), **RTX 2050 (4 GiB VRAM)**, 24 GiB DDR4 (~23 GiB usable), Vulkan SM6.
- **Hardware safety rules:** Keep **Lumen OFF**, build C++ with **3 parallel jobs** (`./scripts/build_unreal.sh`, `-MaxParallelActions=3`), avoid unnecessary full map rebuilds, monitor VRAM and GPU temperatures.
- **Idle GPU check at 04:11 IST (`nvidia-smi`):** `19 MiB / 4096 MiB`, `51°C`, `0%` util (`10W / 70W`). Processes on GPU: `/usr/lib/Xorg` (4 MiB), `niri` (2 MiB).
- **Local tools verified:** Blender 4.3.2 and `ffmpeg` n9.1 are installed locally.

### Traps — Do NOT Do These
- **Do NOT** rerun one-off `resume.sh` or `resume.py` against the finished `_04` map.
- **Do NOT** touch or overwrite `build/ue/before-gameplay/` or any `build/ue/backup-*` snapshot.
- **Do NOT** commit or push without checking `.git/index.lock` first (see Section 2).
- **Do NOT** start E2 before E1 is fixed/resolved and explicitly approved.
- **Do NOT** assume GPU temperature explains VRAM differences (see Section 5.4).

---

## 2. Git & `.gitignore` State (Action Needed Before Committing)

- **Branch / commits:** `master` has **no commits yet** (`fatal: your current branch 'master' does not have any commits yet`). All project files are untracked.
- **Stale lock file:** A canceled `git add -A && git commit` attempt at `04:11 IST` left behind a **0-byte `.git/index.lock`** (`-rw-r--r-- 1 sanjeet sanjeet 0 Dec 26 04:11 .git/index.lock`). It was **not** deleted when stopping; remove it before running git commands.
- **Current `.gitignore` (21 lines, verified):**
  ```gitignore
  __pycache__/
  *.py[cod]
  *.egg-info/
  .venv/
  .pytest_cache/
  outputs/*
  !outputs/.gitkeep
  node_modules/
  build/
  dist/
  .tools/
  game/.godot/
  archive/
  unreal/Binaries/
  unreal/DerivedDataCache/
  unreal/Intermediate/
  unreal/Saved/
  ```
  Verified: **zero** untracked cache, `.env`, secret, `.log`, `.tmp`, `.bgra`, `.so`, `.o`, or `.pyc` files appear in `git status --short -uall`.
- **Trackable footprint:** **2,822 files, 469.7 MiB total**:
  - `unreal`: 301.7 MiB (`BayCity_04`: 76.8 MiB, `BayCity`: 74.7 MiB, `BayCity_03`: 69.4 MiB, `BayCity_02`: 66.9 MiB, `Survey`: 4.2 MiB)
  - `docs`: 138.0 MiB
  - `game`: 18.0 MiB
  - `artwork`: 5.3 MiB
  - `(root)`: 5.0 MiB
  - `src`: 1.7 MiB
  - `scripts`, `tests`: 0.0 MiB
- **Large files (≥ 3.0 MiB) that would be committed:**
  - `docs/floodline.mp4` — **37.33 MiB**
  - `docs/bay-city-traffic.mp4` — **27.85 MiB**
  - `index.html` — 4.86 MiB
  - `docs/architecture/{crossing-before,doors-before,crossing,doors,sidewalk,sidewalk-before,windows-before,windows}.png` — 3.65–4.20 MiB each
  - `unreal/Content/Survey/depths.bin` — 3.88 MiB
  - `game/city.bin` — 3.88 MiB
  - `docs/fleet/{taxi,taxi-rear,sedan,crossover,fastback}.png` — 3.67–3.84 MiB each
  - `unreal/Tools/Concrete.png` — 3.78 MiB
  - `docs/east-market-street.png` (3.64 MiB), `docs/east-market-interiors.png` (3.45 MiB)
  - `unreal/Content/BayCity_{02,03,04}/Textures/{Interiors,Concrete,Frontage}.uasset` — 3.09–3.22 MiB each (duplicated across map iterations)
  - Other notable files 2.77–2.87 MiB: `artwork/BayCityFleet.blend`, `unreal/Tools/{Frontage,Interiors}.png`, `docs/east-market-crossing{,-before}.png`, `docs/east-market-report.png`, `unreal/Content/BayCity*/Textures/grain.uasset`.

---

## 3. Complete Summary of Completed Work (Phases A–D)

All Phases A–D were implemented in UE 5.9.0 on `/Game/BayCity_04/EastMarket` (no map rebuild; `M_road.uasset` refreshed via `-RefreshRoadPair` in Phase D). Documentation (`BACKLOG.md`, `HANDOVER.md`, `README.md`) was updated through **Phase D** and has **not** yet been updated for E1.

### Phase A — Backup & Baseline (Item 1)
- Snapshot created at `build/ue/backup-phase1-20261226-013103/` (16 files: `DefaultEngine.ini`, `EastMarket.umap`, `BayCityMap.txt`, `CityMotion.*`, `LUCID.*`, `Survey.*`, `Traffic.h`, `build_level.py`, `check.py`, `material_spec.py`, `road.hlsl`, `survey_data.py`).
- `build/ue/before-gameplay/` left untouched.
- Baseline log `build/ue/survey-20261226-013119.log`: `WALK TEST PASS mask=7`, `TRAFFIC PASS cars=120 coaches=5 lights=14/14 loops=1`, `INPUT PASS advance=100.2 jump=65.6 yaw=11.50 tab=1`, **71.36 FPS**, p95 **15.46 ms**, max **16.13 ms**, **0/1290 > 33.33 ms**.

### Phase B — *Signal Lost* P0 Mission (Items 2–11)
- **New files:**
  - `unreal/Source/LUCID/SignalLost.h` — pure C++17 mission state, stage transitions, `R01–R11` radio subtitle table, anomaly log constants, authoritative `GaugeMask`, `0b1101` circuit mask (`A/C/D ON, B OFF`).
  - `tests/signal_lost.cpp` — standalone unit test covering both endings, all 16 circuit masks, out-of-order gauges, prerequisites, and reset.
- **Updated:** `unreal/Source/LUCID/Survey.h`, `Survey.cpp`, `unreal.sh` (`LUCID_PROP_CAPTURE=1`, `LUCID_MISSION_CAPTURE=1`).
  - Press-vs-hold `E` interaction (0.7 s / 4.5 m on gauges, press / 2.8 m + facing + LOS + release-lock on props).
  - 3 sidewalk-validated mission props: `SpareFusePos(-2045, 2191, 0)` (`MAINT / FUSE`), `WestRelayPos(3545, -2191, 0)` (`RELAY 04`), `HarborTermPos(13955, 2191, 0)` (`HARBOR TERM`).
  - Thick wrap-around `EM-01` / `WS-02` / `HE-03` plaques on gauges.
  - `Relay`, `HarborLog`, `Dispatch`, and completion modals (`1–4` circuits, `1/2` priority, `Enter` confirm/verify, `Esc` close before quitting).
  - Fixed-15:00 endpoint `DepthAt()` (`107.09 / 13.46 / 116.63 mm` raised at East Market / West Station / Harbor Exchange).
  - Upgraded `Tab` Field Notes, `Home` retention, `R` full `ResetMission()`, `PropCapture`, and `MissionCapture`.
- **Verification log** `build/ue/survey-20261226-020822.log`: `WALK TEST PASS mask=7`, `TRAFFIC PASS`, `INPUT PASS (yaw=115.46 — desktop mouse moved)`, **71.16 FPS**, p95 **15.52 ms**, max **16.34 ms**, **0/1290 > 33.33 ms**. Captures: `Prop0–7.png`, `Mission0–5.png`.

### Phase C — P1 Polish (Items 12–14)
- Camera-following field flashlight (`L`, non-shadow `USpotLightComponent`, **38 lumens**, 19 m reach, `15°/36°` cones, `SpecularScale = 0.16`, warm LED `(1.0, 0.95, 0.88)`, **off by default**).
- Distinct gauge housings + top live beacon dots (`GaugeDotMats[3]`).
- `RELAY 04` live 4-circuit door LEDs (`RelayLedMats[4]`, ordered `A–D` left-to-right matching modal), brass bay trim / door seam, pulsing cabinet glow cues (`FuseGlow`, `RelayGlow`, `HarborGlow`).
- Subtle procedural `USoundWaveProcedural` audio cues (`CueAudio`, non-spatial, muted in automated benchmark/capture modes; **still needs manual playtest volume check by ear**).
- **Verification log** `build/ue/survey-20261226-021656.log`: `WALK TEST PASS mask=7`, `TRAFFIC PASS`, `INPUT PASS (yaw=170.09)`, **71.50 FPS**, p95 **15.52 ms**, max **17.27 ms**, **0/1290 > 33.33 ms**.

### Phase D — P2 Survey & Exploration Tools (Items 15–19)
- **Backup:** `build/ue/backup-phaseD-20261226-022401/` (10 files incl. `M_road.uasset`).
- Generated `build/ue/BayCity/StormPair.png` (1024×512, `R`=raised, `G`=level, `TC_VECTOR_DISPLACEMENTMAP`, no sRGB, no mips) via `unreal/Tools/survey_data.py`, validated in `unreal/Tools/check.py`, imported `/Game/BayCity_04/Textures/StormPair.uasset` and refreshed `M_road.uasset` headless via `-RefreshRoadPair`.
- `Q`: live raised/level Canal Avenue height switch (parked cars in `ParkedCars` and moving cars in `CityMotion.cpp` drop/re-level from saved baseline; double-toggle exactness tested).
- `Wheel` / `[` `]`: manual storm time seek (`±0.5` frame / `±15 s`, pauses replay, clamps `0–30`).
- Hold `RMB`: zoom + ray-marched remote street depth scanner (raised vs level mm).
- `F`: drone flight (`Space`/`C` alt, `Shift` boost, building & West Station rail-deck bounds, safe landing check, rain recentering, aerial visibility boost, traffic ignores airborne camera).
- `G`: fixed-15:00 counterfactual minimax comparison panel (`78.96 mm` check favoring level; West Station alone favors raised by `23.91 mm`).
- `PhaseDCapture` (`LUCID_PHASED_CAPTURE=1` in `unreal.sh`).
- **Verification log** `build/ue/survey-20261226-023030.log`: `WALK TEST PASS mask=7`, `TRAFFIC PASS`, `INPUT PASS (yaw=120.87)`, **71.78 FPS**, p95 **15.38 ms**, max **16.05 ms**, **0/1290 > 33.33 ms**. Captures: `PhaseD0–4.png`.

### Key Bug Fixes Already Applied During Phases B–D (Do Not Regress)
- `SignalLost.h`: added `#include <cstddef>` for `std::size_t` under `-Wall -Wextra -Wpedantic -Werror`.
- `Survey.cpp`: removed duplicate `PropCapture` branch from `CalcCamera`, set `PropCapture` eye height to `174`.
- `Survey.cpp`: captured `FinalMask` before `Mission.Reset()` in `Verify()`.
- `Survey.cpp`: made `StatusHint` display independent of `Focus != None` (stacked, not `else if`).
- `Survey.cpp`: fixed wrap-around gauge plaques (no bleed-through/pole clipping), shrunk `HarborLabel` `WorldSize` `10.5f → 7.2f`, renamed shadowed `CardW → CellW`.
- `Survey.cpp`: dialed flashlight down from `195 lm` (blew out cabinet) to `38 lm`, flipped `RELAY 04` door LED order to `A–D` left-to-right.
- `CityMotion.h`: removed stale `Bay::Ground(FVector)` forward declaration after adding `int Layout=0` default param in `Survey.cpp`.
- `Survey.cpp`: moved `PhaseDCapture` shot 3 away from rooftop cornice to `(-6800, 0, 2800)` above Canal Ave.

### Documented Controls (Shipped Through Phase D)
`WASD`/mouse/`Shift`/`Space` move · `E` hold (0.7 s, 4.5 m) gauges / press (2.8 m + facing + LOS) props · `L` flashlight · `Q` live raised/level Canal Ave · `Wheel` or `[`/`]` storm seek · hold `RMB` zoom + scanner · `F` drone (`Space`/`C` alt, `Shift` boost) · `G` 15:00 minimax panel · `1–4` relay circuits · `1`/`2` (or `A`/`B`/arrows) dispatch priority · `Enter` verify/confirm · `Tab` Field Notes · `Esc` close modal before quitting · `H` hide HUD · `T` weather · `P` flood replay · `Home` respawn/land keeping progress · `R` full mission restart.

---

## 4. User-Approved Phase E Plan (Rules & Decisions)

Milestone order: **strictly ONE at a time**, back up before each, keep existing tests passing, report, and **wait for OK**.

### Decisions
1. **E1 — Reflections:** `road.hlsl` `Frontage` fallback ONLY (no capture bake or new map for now). Strength parameter (`0` = current look), scaled by wetness & Fresnel. Show A/B shots with storefronts on-screen and off-screen + moving intersection clip. If double reflections can't be tuned out, stop and tell the user.
2. **E2 — Audio:** Reuse `game/rain.wav`, `game/wind.wav`, `game/step0.wav`, `game/step1.wav`. Loops must not click, shelter muffling must fade smoothly, vary footstep pitch slightly.
3. **E3 — Pedestrian kit & bus-stop passengers:** Blender/Python low-poly figures + `M_ped` vertex shader. Max **24 walkers** and **10 bus-stop passengers**. No limb ghosting with temporal upscaling (check WPO motion vectors), no wrong culling, stride driven by distance walked. Must never block player or mission objects or stay stuck forever.
4. **E4 — East Market pedestrians + multi-pedestrian yielding (E5a moved here):** **No NPC goes on a road before cars can yield to it.** Before changing `Walk()`, list every caller (mission, lamps, audio, tests) and show a **timing table**. Pedestrians walk parallel to green traffic and start only if they can finish at the slowest walk speed before cross traffic gets green (propose a new cycle if green is too short).
5. **E5 — Turns:** **No lane changes.** Check which side traffic drives on first. Implement **only the near-side turn** (not crossing oncoming traffic), even if that is a left turn. Turning cars must yield on the exit crosswalk. Total car count stays constant and no lane exceeds capacity. Test turns and pedestrians together in a **10-minute soak**.
6. **E6 — Final verification & 5-minute thermal soak.**

### Every-Milestone Performance Gate
- Compare at **fixed 100% resolution scale, adaptive resolution OFF** (`LUCID_FIXED_100=1`).
- Pass: **avg ≥ 60 FPS, p95 ≤ 16.7 ms, 0 frames > 33.33 ms, VRAM < 2.0 GiB**.
- Also run the normal adaptive setting once as a sanity check.

---

## 5. E1 Current State (Implemented, NOT Approved Yet)

### 5.1 Backup
- `build/ue/backup-E1-20261226-031243/`: contains pre-E1 `unreal.sh`, `Survey.h`, `Survey.cpp`, `build_level.py`, `check.py`, `material_spec.py`, `road.hlsl`, `M_road.uasset`.

### 5.2 Exact Changes Made in E1 (Diffs Verified Against Backup)
1. **`unreal/Tools/Shaders/road.hlsl` (lines 72–94 appended):**
   ```hlsl
   float3 glow=float3(0,0,0);
   if (FallbackStrength>0.001){
       float wetMask=saturate(max(wet,max(pool*saturate(StormFrame*.22),flood)));
       float3 nws=normalize(float3(slope.y*.5,slope.x*.5,1.));
       float fresnel=pow(1.-saturate(dot(nws,ViewDir)),2.0);
       float3 refl=reflect(-ViewDir,nws);
       float canyonMask=smoothstep(.86,.20,refl.z)*smoothstep(-.08,.04,refl.z);
       float2 proj=p+refl.xy/max(.22,abs(refl.z)+.24)*1.35;
       float2 raw=proj*float2(.048,.062);
       float2 tile=1.-abs(frac(raw*.5)*2.-1.);
       float3 brick=ElevationTex.SampleLevel(ElevationTexSampler,.5*(tile*.92+.04),5.4).rgb;
       float3 stone=ElevationTex.SampleLevel(ElevationTexSampler,.5*(tile*.92+.04+float2(1.,0.)),5.4).rgb;
       float3 office=ElevationTex.SampleLevel(ElevationTexSampler,.5*(tile*.92+.04+float2(0.,1.)),5.4).rgb;
       float sel=.5+.5*sin(proj.x*.17+proj.y*.11);
       float3 canyon=lerp(lerp(brick,stone,.45),office,.32*sel);
       glow=canyon*float3(.36,.42,.54)*(FallbackStrength*wetMask*fresnel*canyonMask);
   }
   ```
2. **`unreal/Tools/material_spec.py`:**
   - Added `ViewDir ElevationTex FallbackStrength` inputs and `glow` output to `MATERIALS['road']`.
   - Added `FallbackStrength=0.65` to `SCALARS`.
3. **`unreal/Tools/build_level.py` (lines 134–135):**
   - Restricted `road` `offset` (WPO) Custom node pins to `('UV','Tint','StormTex','StormFrame','LayoutMode')` so `CameraVectorWS` (`ViewDir`) never feeds the vertex shader (fixed initial UE5.9 compile error: `External code identifier 'CameraVector' is not available in the EMaterialShaderFrequency::Vertex shader`).
   - Note: `streetscape_maps()` imports `Frontage.png` (1254×1254 RGB) with `power_of_two_mode=STRETCH_TO_POWER_OF_TWO` **without** explicitly setting `mip_gen_settings`, and reuses existing `/Game/BayCity_04/Textures/Frontage.uasset` if present. Real mip count of `Frontage.uasset` has **NOT** been inspected yet!
4. **`unreal/Source/LUCID/Survey.h` & `Survey.cpp`:**
   - Added `-FixedHighDetail` flag (`FixedHigh` keeps `SM_trim_*` shadow casting on when `BaseScale==0` and calls `SetDetail(true)`).
   - Added `ReflectCapture` (`-ReflectCapture`), `ReflectStrength` (`-ReflectStrength=`), and `WriteReflectFrame()` (saves `unreal/Saved/Reflect/%04d.bgra` for `Idx = Frame - 1` in `0..123`).
   - `ReflectCapture` branch (`Survey.cpp:1282–1322`): sets `HideUI=true`, `StormFrame=24.f`, calls `Weather(Dt)` every tick (does **not** freeze `StormTime`/`Rain`/`Clock`, does **not** freeze exposure, does **not** ignore mouse input!), warms up 210 frames, shoots 4 static stills (`Shot 0..3`, 8 settle frames each, alternating `0.0` / `0.65`), then 120 moving intersection frames (`Shot 4..123`, `60` OFF / `60` ON, calling `Motion->Tick(Dt, Rain)`).
   - **Note:** `OnScreenshotCaptured` intercepts `RequestScreenshot(Name)`, so `WriteReflectFrame()` writes raw `.bgra` files and PNGs were exported manually via `ffmpeg`.
5. **`unreal.sh`:**
   - Added `LUCID_FIXED_100=1` (`scale=0`, `r.ScreenPercentage 100,r.ShadowQuality 4,r.Shadow.MaxCSMResolution 2048,r.Shadow.CSM.MaxCascades 2,r.Shadow.DistanceScale 0.54,r.MaxAnisotropy 8,r.SSR.Quality 3,r.SSR.HalfResSceneColor 0,r.AmbientOcclusionLevels 2`, `-FixedHighDetail`).
   - Added `LUCID_REFLECT_CAPTURE=1` (`-RenderOffscreen -ReflectCapture -benchmark -fps=30 -NoSound -unattended -NoScreenMessages -stdout -FullStdOutLogOutput`).
6. **`M_road.uasset`:** Re-saved via `-nullrhi -RefreshRoadPair` (`build/ue/road-e1.log`, timestamp `03:28:53`, after `road.hlsl` `03:28:37`, before `Refl_*.png` `03:29:21`).

### 5.3 E1 Verification & Benchmark Results (Prior to Rejection)
- `./unreal.sh --check`: 35 material outputs compiled with `glslc` and passed `spirv-val` (636 meshes, 2,195,847 tris).
- `.venv/bin/python -m pytest -q tests`: **17 passed**.
- `tests/signal_lost.cpp`: **PASS**.
- `tests/traffic.cpp`: **PASS** (300 s, 829 releases, 803 yielding frames, no overlaps).
- `build/ue/reflect-capture.log`: **0** `Failed to compile Material` warnings.
- **1080p full-route benchmarks (1,290 frames):**

| Mode | Stage | Log | Avg FPS | p95 ms | Max ms | > 33.33 ms | Peak VRAM | Peak Temp | VRAM CSV |
|---|---|---|---|---|---|---|---|---|---|
| Fixed 100% | Before E1 | `survey-20261226-031426.log` | 71.53 | 15.48 | 20.77 | 0/1290 | **1323 MiB** | 78.28 °C | `vram-e1-base-fixed.csv` (40 samples) |
| Fixed 100% | After E1 | `survey-20261226-032923.log` | 73.28 | 15.01 | 15.79 | 0/1290 | **1059 MiB** | 73.09 °C | `vram-e1-after-fixed.csv` (36 samples) |
| Adaptive | Before E1 | `survey-20261226-031506.log` | 71.37 | 15.46 | 17.00 | 0/1290 | **1011 MiB** | 77.44 °C | `vram-e1-base-adapt.csv` (35 samples) |
| Adaptive | After E1 | `survey-20261226-032959.log` | 73.28 | 15.06 | 17.15 | 0/1290 | **1011 MiB** | 76.50 °C | `vram-e1-after-adapt.csv` (35 samples) |

All 4 runs logged `WALK TEST PASS mask=7`, `TRAFFIC PASS cars=120 coaches=5 lights=14/14 loops=1`, `INPUT PASS` (desktop mouse moved during `LUCID_WINDOW=1` adaptive runs: `yaw=121.90` / `110.40`).

- **E1 visual artifacts currently on disk:**
  - `unreal/Saved/Screenshots/LinuxEditor/Refl_OnScreen_{Off,On}.png` (crosswalk intersection shot; road mean RGB Δ `+4.32`, sky/bldg Δ `+0.55`).
  - `unreal/Saved/Screenshots/LinuxEditor/Refl_OffScreen_{Off,On}.png` (straight corridor toward `EM-01`; road mean RGB Δ `+4.29`, lum `15.94 → 20.23`, p95 Δ `+12.67`, sky/bldg Δ `+2.88`).
  - `unreal/Saved/Screenshots/LinuxEditor/Refl_Move_{Off,On}.png` (mid-pan intersection; road mean RGB Δ `+3.20`, sky/bldg Δ `+2.40`).
  - `build/ue/e1-reflect-intersection.mp4` (4.9 MiB, 120 frames, 30 fps, first 2 s OFF / last 2 s ON, **no text overlay**).

### 5.4 Known E1 Defects & Open Questions (Why User Rejected E1)
1. **Sharp bluish rectangular patch persisted in `Refl_OffScreen_On.png` even at `mip 5.4`:**
   - Verified via pixel diff (`ON - OFF`) on row `y=310..330`:
     - `x=558..582` (vertical low-delta strip): OFF `[22.9, 32.6, 41.4]`, ON `[24.7, 34.0, 43.1]`, **Δ `[+1.8, +1.4, +1.7]`**.
     - `x=588..640` (immediately adjacent): OFF `[24.2, 34.4, 44.6]`, ON `[35.7, 51.2, 74.0]`, **Δ `[+11.5, +16.8, +29.4]`** (matches `glow` tint ratios `float3(.36,.42,.54)`!).
     - Row `y=320` 8-px binned deltas `x=540..780`: `[14.4, 16.7, 2.5, -0.3, 0.3, 2.0, 9.3, 18.5, 19.1, 20.1, 19.8, 20.8, 20.3, 16.9, 8.3, 6.8, 10.0, 9.4, 13.5, 23.1, 21.1, 18.1, 18.9, 20.5, 18.3, 21.1, 19.9, 16.6, 17.4, 13.6]`.
     - Another vertical low-delta dip appears at `x=440..460` (`y=320..360`: `1..2`).
   - Root cause is **not yet proven**. Earlier `Frontage` mullion guess was disproved by `mip 5.4` (unless `Frontage.uasset` lacks mips or shader math/normals/UVs create the edge — **test required**!).
   - For reference, `unreal/Tools/Frontage.png` (1254×1254) quadrant means: brick `(0,0)` `[68.9, 60.3, 64.8]`, stone `(1,0)` `[93.2, 94.4, 100.5]`, office `(0,1)` `[55.2, 63.4, 74.7]`, brown `(1,1)` `[90.2, 82.6, 83.4]`.
2. **Non-repeatable captures:** `ReflectCapture` did not freeze `Clock`/`StormTime`/`Rain`/exposure/traffic and did not ignore mouse input. Even on a building sign crop (`x=100..250, y=250..350`) in `OffScreen`, `abs(ON - OFF)` averaged `4.64 / 255`.
3. **Not a true off-screen shot:** `Refl_OffScreen_*.png` still had ground-floor storefronts (`MERIDIAN`, `BAY CITY`, `METRO`, `NIGHT OWL`, `CORNER`) visible along both sides of the frame.
4. **Clip lacks side-by-side layout and labels:** `e1-reflect-intersection.mp4` plays OFF then ON sequentially without text labels.
5. **Additive base-pass limitation:** `M_road` cannot read UE5's SSR hit mask, so `glow` mildly lifts dark wet asphalt blacks even where SSR already hit (though no sharp double windows appeared in `OnScreen` or `Move`).
6. **Unexplained VRAM gap:** Fixed-100% baseline hit **1323 MiB** peak VRAM while fixed-100% after-E1 hit **1059 MiB** (264 MiB gap, not explained by temperature!). Notice `vram-e1-base-fixed.csv` line 1 already started at `989 MiB, 77.75, 99 %` (GPU was already warm/busy from prior run, whereas `base-adapt`, `after-fixed`, and `after-adapt` started at `19 MiB, 0%`). Must close other GPU apps, log idle VRAM first, and re-measure.

---

## 6. Next Task — Exact User Request for E1 Remediation (Option 1)

**Do NOT start E2.** Execute the following in order:

1. **SAFETY:**
   - Remove stale 0-byte `.git/index.lock` (left by canceled commit).
   - Check `.gitignore` (excludes build outputs, `Saved`, `Intermediate`, caches, `Binaries`), report large files (listed in Section 2), and create a **first baseline git commit** of the current state.
2. **MAKE CAPTURES REPEATABLE:**
   - In capture mode, freeze **clock**, **rain**, **StormFrame**, **traffic**, and **exposure**, let **TAA settle**, and **ignore mouse input** (also ignore mouse input in benchmarks so desktop cursor movement cannot skew `INPUT PASS` / camera yaw).
   - **Prove it with OFF vs OFF shots:** mean difference must be **< 0.5 / 255**. If not, diagnose why before comparing OFF vs ON.
3. **FIND THE PATCH CAUSE:**
   - Render **`glow` alone** (diagnostic mode / shader override).
   - Then replace the `ElevationTex` texture sample with a **constant color**.
     - Edge remains ⇒ shader math or normals.
     - Edge disappears ⇒ texture, UVs, or mips.
   - Check the **real mip count** of `/Game/BayCity_04/Textures/Frontage.uasset`.
   - Fix the **root cause** (do not just raise the mip or lower the strength).
4. **BETTER EVIDENCE:**
   - Add a **real off-screen shot**: camera pitched down at wet road with storefronts **fully out of frame**.
   - Clip: run the **full camera path twice**, **OFF and ON side by side, labelled**.
   - Compare strength **`0.35` and `0.65`**. Prefer **`0.35`** unless `0.65` is clearly better without washing out the dark wet road.
5. **TIME LIMIT:**
   - **Maximum 2 fix attempts.** If the patch is still visible after 2 attempts, set default `FallbackStrength` to **`0.0`**, keep the code, record the problem in `BACKLOG.md`, and report.
6. **PERFORMANCE:**
   - Log **idle VRAM** first (ensure no other GPU apps running).
   - Rerun **fixed-100%** (`LUCID_FIXED_100=1`) and **adaptive** once on the final shader with **mouse input off**.
   - Report files changed, diagnostics/root cause, OFF-vs-OFF diff, `0.35` vs `0.65` comparison, side-by-side labelled clip, real off-screen shots, FPS/p95/VRAM (including idle VRAM), and wait for user's OK.

---

## 7. Verified Facts Ready for Later Milestones (E2–E6)

Do **not** start these until E1 is approved.

- **E2 (Street ambience & wet footsteps) — existing audio assets:**
  - `game/rain.wav` (576,044 B), `game/wind.wav` (576,044 B), `game/step0.wav` (18,044 B), `game/step1.wav` (18,044 B)
  - Already used: `game/train.wav` (288,044 B), `unreal/Tools/Audio/Tires.wav` (160,878 B) imported via `unreal/Tools/import_audio.py`.
  - Requirements: seamless click-free loops, smooth-faded `NearbyShelters` muffling, subtle wind rising with `bDroneMode`, footsteps driven by `Travel` stride with slight pitch variation & wetter feel when `Depth(P) > 10 mm`.
- **E3 (Pedestrian mesh/shader kit + bus-stop passengers, max 10):**
  - `build/ue/BayCity/scene.json` verified counts: **137 instances** (`hydrant: 24, bin: 24, pearl: 21, garnet: 19, taxi: 18, saloon: 14, shelter: 12, metro: 5`), **134 lights**.
  - 12 `SM_prop_shelter` coordinates `(X, Y cm)` along Canal Ave: `(-22850, ±1092)`, `(-14850, ±1092)`, `(-6850, ±1092)`, `(1150, ±1092)`, `(9150, ±1092)`, `(17150, ±1092)`. Nearest 4 to spawn/route: `(-6850, ±1092)` and `(1150, ±1092)`.
  - Build 2–3 low-poly (~600–1,000 tris) figures + umbrella in Blender 4.3.2/Python + GPU vertex shader `M_ped` (check WPO motion vectors / no ghosting with TAA, bounds/culling, distance-driven stride).
- **E4 (Multi-pedestrian yielding + East Market pedestrians, max 24):**
  - `unreal/Source/LUCID/Traffic.h` (verified): 36 s cycle — `east` (`north==false`) green `0..11.5`, amber `11.5..14`; `north` green `16..27.5`, amber `27.5..30`; **`Walk()` is `fmod(Time,36.) >= 32` (only 4.0 s)**.
  - **Before changing `Walk()`**, grep and list every caller (mission, lamps, audio, tests) and show a timing table. Ensure pedestrians start only if they can finish at slowest walk speed before cross traffic turns green.
  - Add multi-pedestrian yielding to `Traffic.h` **before** putting any NPC on a road.
- **E5 (Gap-checked near-side turns, no lane changes):**
  - `Traffic.h`: 12 directional lanes × 10 cars = **120 cars** (1 lane per direction, `Circuit = 80000` cm, `Stop = 1620` cm). Narrow westbound lane along West Station (`!c.North && line==1 && c.Dir==-1`) has `offset = 150` cm; all others `187` cm.
  - Verify driving side from `X()`, `Y()`, `Lane`, `Dir` in `Traffic.h` first; implement **only** the near-side turn, yield on exit crosswalk, preserve total car count and lane capacity, run **10-minute `tests/traffic.cpp` soak** with turns and pedestrians together.
- **E6:** Full Phase E verification + **5-minute thermal soak** + update `BACKLOG.md`, `HANDOVER.md`, `README.md`.

---

## 8. Quick Reference Commands & Key Paths

```bash
# Check .git/index.lock before any git operation
ls -la .git/index.lock

# Offline tests & shader validation
.venv/bin/python -m pytest -q tests
./unreal.sh --check
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 tests/signal_lost.cpp -o build/ue/signal-lost-check && build/ue/signal-lost-check
g++ -std=c++17 -Wall -Wextra -O2 tests/traffic.cpp -o build/ue/traffic-check && build/ue/traffic-check

# Build C++ module (3 parallel jobs for laptop safety)
./scripts/build_unreal.sh

# Headless M_road refresh (after road.hlsl / material_spec.py edits)
.tools/ue5/Engine/Binaries/Linux/UnrealEditor "$PWD/unreal/LUCID.uproject" \
  -nullrhi -NoSound -NoSplash -NoSourceControl -NoLiveCoding -unattended \
  -stdout -FullStdOutLogOutput -RefreshRoadPair \
  -ExecutePythonScript="$PWD/unreal/Tools/build_level.py"

# E1 reflection capture
LUCID_REFLECT_CAPTURE=1 ./unreal.sh

# Performance gates (1080p full route)
nvidia-smi --query-gpu=memory.used,temperature.gpu,utilization.gpu --format=csv,noheader
LUCID_FIXED_100=1 LUCID_WINDOW=1 LUCID_AUDIO=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_FULL=1 ./scripts/test_survey.sh
LUCID_WINDOW=1 LUCID_AUDIO=1 LUCID_WIDTH=1920 LUCID_HEIGHT=1080 LUCID_FULL=1 ./scripts/test_survey.sh
```

**Key source files:** `unreal/Source/LUCID/{Survey.h,Survey.cpp,CityMotion.h,CityMotion.cpp,Traffic.h,SignalLost.h}`, `unreal/Tools/{build_level.py,material_spec.py,check.py,survey_data.py,import_audio.py,Shaders/road.hlsl}`, `unreal.sh`, `tests/{signal_lost.cpp,traffic.cpp}`.  
**Key backups:** `build/ue/before-gameplay/`, `build/ue/backup-phase1-20261226-013103/`, `build/ue/backup-phaseD-20261226-022401/`, `build/ue/backup-E1-20261226-031243/`.  
**Key logs:** `build/ue/survey-20261226-{013119,020822,021656,023030,031426,031506,032923,032959}.log`, `build/ue/road-e1.log`, `build/ue/reflect-capture.log`, `build/ue/vram-e1-{base,after}-{fixed,adapt}.csv`.  
**Docs (updated through Phase D only):** `README.md`, `BACKLOG.md`, `HANDOVER.md`.
