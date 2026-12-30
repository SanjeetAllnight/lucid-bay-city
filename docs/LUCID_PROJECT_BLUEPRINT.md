# LUCID — The Reality Compiler

> **Project specification, architecture blueprint, research plan, and implementation guide**  
> Version: 1.0  
> Status: Ambitious research/engineering project; first CPU reference prototype exists  
> Primary domain: Real-world urban reconstruction, flood simulation, evacuation analysis, and counterfactual experiments  
> Intended audience: A technically ambitious solo engineer or small research/engineering team

---

## Table of contents

1. [Executive summary](#1-executive-summary)
2. [The central idea](#2-the-central-idea)
3. [Product vision and demonstration](#3-product-vision-and-demonstration)
4. [Scope, non-goals, and guiding principles](#4-scope-non-goals-and-guiding-principles)
5. [System architecture](#5-system-architecture)
6. [Technology choices](#6-technology-choices)
7. [The three representations of reality](#7-the-three-representations-of-reality)
8. [Subsystem specifications](#8-subsystem-specifications)
9. [Hydrodynamics: mathematical and numerical design](#9-hydrodynamics-mathematical-and-numerical-design)
10. [Reality reconstruction pipeline](#10-reality-reconstruction-pipeline)
11. [World model and data contracts](#11-world-model-and-data-contracts)
12. [Experiment branching and counterfactuals](#12-experiment-branching-and-counterfactuals)
13. [AI interaction and command safety](#13-ai-interaction-and-command-safety)
14. [Rendering and user experience](#14-rendering-and-user-experience)
15. [Repository structure](#15-repository-structure)
16. [Development environment and setup](#16-development-environment-and-setup)
17. [First implementation: CPU reference flood solver](#17-first-implementation-cpu-reference-flood-solver)
18. [GPU acceleration plan](#18-gpu-acceleration-plan)
19. [Testing, verification, and scientific credibility](#19-testing-verification-and-scientific-credibility)
20. [Performance and scaling strategy](#20-performance-and-scaling-strategy)
21. [Milestones and delivery plan](#21-milestones-and-delivery-plan)
22. [Definition of done](#22-definition-of-done)
23. [Risks and mitigations](#23-risks-and-mitigations)
24. [Security, provenance, and responsible use](#24-security-provenance-and-responsible-use)
25. [Portfolio and demo strategy](#25-portfolio-and-demo-strategy)
26. [Immediate next sprint](#26-immediate-next-sprint)
27. [Contribution and engineering workflow](#27-contribution-and-engineering-workflow)
28. [Glossary](#28-glossary)
29. [Primary references](#29-primary-references)
30. [Appendix A: Example experiment manifest](#appendix-a-example-experiment-manifest)
31. [Appendix B: Example typed intervention commands](#appendix-b-example-typed-intervention-commands)
32. [Appendix C: Release checklist](#appendix-c-release-checklist)

---

# 1. Executive summary

**LUCID is a reality reconstruction and simulation platform.** It converts observations of a physical place into a semantically structured, simulation-ready 3D world, then allows users to run repeatable experiments on that world.

The initial vertical slice is an **urban flood and evacuation laboratory**:

1. Ingest photographs, video, elevation data, and geographic information.
2. Reconstruct a visual 3D environment and estimate its geographic placement.
3. Create simulation representations of terrain, buildings, roads, and drainage features.
4. Run a depth-averaged surface-water simulation under a rainfall event.
5. Visualize water depth, flow velocity, arrival time, and affected infrastructure.
6. Add pedestrian agents and estimate route accessibility under hazard conditions.
7. Create alternative scenario branches, such as adding a drainage channel or closing a road.
8. Compare baseline and intervention outcomes using measured metrics.
9. Allow a natural-language assistant to configure validated experiments and explain computed results.

The defining idea is the **Reality Compiler**: a pipeline that turns observations into an executable, inspectable simulation model.

LUCID is not intended to claim that a photorealistic reconstruction is automatically physically accurate. A beautiful reconstruction is not necessarily a reliable terrain model, a watertight collision mesh, or a calibrated hydraulic domain. Every reconstructed or inferred property must carry provenance, confidence, and a clear distinction between measurement and assumption.

## One-sentence product definition

> LUCID compiles observations of the built environment into a versioned, simulation-ready digital world in which engineers can run, compare, and reproduce physical and operational what-if experiments.

## The initial flagship question

> Given a reconstructed urban area and a defined rainfall event, where does surface water accumulate, which routes become inaccessible, and how do specified infrastructure changes alter the simulated outcomes?

## Primary project outcome

A portfolio-quality demonstration in which a user can inspect a reconstructed real location, launch a flood scenario, view its evolving water field, branch the scenario, apply an intervention, and compare the resulting metrics with the baseline.

---

# 2. The central idea

A conventional 3D application stores geometry and renders it. A conventional numerical model stores physical fields and computes their evolution. A conventional digital twin may connect a visual representation to live data.

LUCID connects these ideas through an explicit compilation pipeline:

```mermaid
flowchart TD
    A[Observations: images, video, GIS, DEM, sensors] --> B[Reconstruction]
    B --> C[Semantic interpretation]
    C --> D[Geometry and coordinate compilation]
    D --> E[Versioned simulation scene]
    E --> F[Physics and agent simulation]
    F --> G[Experiment results]
    G --> H[Counterfactual comparison]
    H --> I[Visualization and engineering report]
    J[Natural-language request] --> K[Typed command and validation]
    K --> F
```

The pipeline should be treated like a compiler with explicit intermediate representations:

| Compiler concept | LUCID equivalent |
|---|---|
| Source files | Images, videos, DEMs, GIS layers, sensor streams |
| Front end | Reconstruction and semantic understanding |
| Intermediate representation | Canonical scene graph and world model |
| Type checking | Coordinate, unit, geometry, and property validation |
| Lowering | Terrain grids, collision meshes, SDFs, navmeshes, hydraulic parameters |
| Runtime | Physics and agent simulation engines |
| Program output | Time-dependent fields, events, metrics, and reports |
| Debug symbols/source map | Entity IDs, provenance, reconstruction confidence, input references |

The system should preserve traceability. A water-depth result should be traceable to the terrain tile, surface roughness, rainfall forcing, boundary conditions, solver revision, and initial state that produced it.

## Why this is technically difficult

The challenge is not any single algorithm. The challenge is maintaining consistent relationships among:

- Camera-derived geometry and geospatial coordinates.
- Visual meshes and simplified physical geometry.
- Raster terrain and scene objects.
- Continuous spatial fields and discrete entities.
- Numerical timesteps and display frame rates.
- Baseline state and alternate experiment branches.
- AI-generated requests and deterministic simulation operations.
- Attractive visualization and scientifically defensible results.

The system is successful when those relationships are explicit, tested, and reproducible.

---

# 3. Product vision and demonstration

## 3.1 Flagship experience: an urban flood laboratory

The first full demonstration should tell a coherent story rather than showcase disconnected features.

### User journey

1. The user opens a project containing a small real-world neighborhood.
2. The viewport shows a navigable reconstruction with buildings, streets, terrain, and visible scene metadata.
3. The user selects a storm preset or defines a rainfall time series.
4. The simulation runs and updates a 2D hydraulic field.
5. The viewport overlays water depth and velocity on the 3D environment.
6. A timeline allows the user to scrub through simulated time.
7. A metrics panel reports flood extent, maximum depth, affected road segments, and other explicitly defined measures.
8. The user creates a branch from the initial world state.
9. The user adds or changes a drainage feature, modifies an intervention parameter, or closes a road.
10. The experiment manager reruns the scenario with the same external forcing and records the intervention.
11. The UI compares baseline and intervention outputs.
12. The AI assistant summarizes the comparison using the actual metrics and identifies assumptions and uncertainty.

## 3.2 Initial supported interventions

Start with a small set of operations that can be implemented and validated:

- Add, remove, or modify a simplified drainage channel.
- Change a road segment's accessibility state for evacuation analysis.
- Modify a surface roughness zone.
- Add a spatial rainfall zone or alter a rainfall hyetograph.
- Modify a simplified infiltration parameter where data supports or explicitly assumes it.
- Change a boundary condition in a controlled test domain.

Do not initially claim to model full structural collapse, building interior flooding, underground pipe networks, or detailed 3D CFD.

## 3.3 Suggested final showcase sequence

1. Start with a real place and show its source imagery.
2. Toggle between imagery, visual reconstruction, terrain, and semantic layers.
3. Select a building and inspect its provenance and confidence.
4. Launch a rainfall event.
5. View water-depth evolution and flood arrival times.
6. Show affected road segments and evacuation paths.
7. Fork the world and add a drainage intervention.
8. Run the same forcing on the new branch.
9. Display side-by-side comparisons and difference maps.
10. Ask the AI to explain the computed result and list the assumptions.
11. Open the experiment manifest and reproduce the run.

---

# 4. Scope, non-goals, and guiding principles

## 4.1 In scope for the first major release

- A small georeferenced study area.
- Image/video ingestion and camera reconstruction.
- Optional Gaussian-splat rendering for visual appearance.
- Terrain ingestion from a DEM/DTM or a controlled synthetic heightfield.
- Semantic classification of a limited number of object types.
- Persistent entity IDs and a canonical world model.
- Simplified physical geometry and rasterization onto a hydraulic grid.
- A validated 2D shallow-water reference solver.
- GPU acceleration of a solver with CPU/GPU comparison tests.
- Rainfall, infiltration, surface roughness, and simple boundary conditions.
- Water-depth and velocity visualization in Unreal Engine.
- Basic pedestrian navigation and accessibility analysis.
- Experiment snapshots, scenario branches, and difference reports.
- Typed AI commands with validation and execution logs.

## 4.2 Explicit non-goals for the first release

- A general-purpose replacement for Unreal Engine, Blender, GIS software, or established hydraulic packages.
- Planet-scale simulation.
- Fully autonomous city planning.
- Certified flood forecasting or emergency-response decision support.
- Full 3D Navier–Stokes simulation over an entire city.
- Building structural engineering or collapse prediction.
- Automatic inference of all hidden physical properties from photographs.
- Real-time simulation of an unlimited geographic area.
- An open-ended AI agent with arbitrary shell, filesystem, or engine access.

## 4.3 Guiding principles

1. **Correctness before spectacle.** A visually impressive but numerically unverified result is a rendering demo, not an engineering result.
2. **Reference implementation before acceleration.** Keep a transparent CPU implementation as a correctness oracle for GPU work.
3. **One authoritative world state.** Rendering is a view of simulation state, not the source of truth.
4. **Separate visual and physical geometry.** The mesh that looks right may be inappropriate for collision or hydrodynamics.
5. **Typed interfaces.** Services exchange explicit schemas, units, coordinate frames, and versions.
6. **Reproducible experiments.** Inputs, parameters, solver revisions, and software versions are recorded.
7. **Uncertainty is first-class.** Estimated properties must not be presented as measurements.
8. **Vertical slices over giant rewrites.** Every milestone should leave an executable, demonstrable system.
9. **No unnecessary microservices.** Begin as a modular monolith with clear process boundaries; split services only when needed.
10. **Measure performance.** Optimize against representative benchmarks, not intuition.

---

# 5. System architecture

## 5.1 Logical architecture

```mermaid
flowchart TB
    CAP[Capture inputs\nImages / Video / DEM / GIS / Sensors]

    subgraph RC[Reality compilation]
      RECON[Reconstruction\nSfM / MVS / Gaussian Splatting]
      SEM[Semantic understanding\nSegmentation / detection / tracking]
      GEO[Geometry compiler\nDEM / mesh / SDF / navmesh]
      SCENE[Canonical scene\nOpenUSD + LUCID metadata]
    end

    subgraph CORE[LUCID core]
      WORLD[World model and entity registry]
      HYD[Hydrology solver]
      AGENT[Agent and navigation simulation]
      CAUSAL[Experiment and event engine]
      OPT[Optimization and sensitivity]
    end

    subgraph APP[Experience layer]
      UE[Unreal visualization]
      API[Application API]
      WEB[Dashboard and analytics]
      AI[AI command gateway]
    end

    STORE[(PostgreSQL / PostGIS)]
    OBJECT[(Object storage / Zarr / Parquet)]

    CAP --> RECON
    CAP --> GEO
    RECON --> SEM
    SEM --> GEO
    GEO --> SCENE
    SCENE --> WORLD
    WORLD --> HYD
    WORLD --> AGENT
    HYD --> CAUSAL
    AGENT --> CAUSAL
    CAUSAL --> OPT
    WORLD <--> API
    HYD --> OBJECT
    AGENT --> OBJECT
    CAUSAL --> STORE
    OPT --> STORE
    API <--> UE
    API <--> WEB
    AI --> API
    STORE <--> API
    OBJECT <--> API
```

## 5.2 Process architecture

Start with four executable processes:

| Process | Responsibility | Initial implementation |
|---|---|---|
| `lucid-api` | Project, scene, experiment, and command API | Python + FastAPI |
| `lucid-worker` | Runs reconstruction or simulation jobs | Python worker process |
| `lucid-sim` | Numerical runtime and field generation | Python/NumPy reference; later Warp/CUDA |
| `Lucid` | Interactive rendering and scene inspection | Unreal Engine C++ project |

The dashboard can be introduced when experiment management becomes cumbersome in the Unreal UI.

## 5.3 Data-flow rules

- The simulation runtime owns authoritative numerical fields.
- Unreal receives read-only field snapshots or streaming tiles for visualization.
- User changes become typed commands sent through the API.
- The experiment manager validates and records the command before a simulation branch executes.
- Reconstruction workers write immutable output artifacts and metadata.
- Large arrays are stored in binary chunked formats, not embedded in JSON.
- PostgreSQL stores metadata, relationships, manifests, and experiment indexes.
- Every result includes a reference to the exact world revision and input dataset hashes.

## 5.4 Communication protocols

| Link | Protocol | Notes |
|---|---|---|
| Unreal ↔ API | HTTP + WebSocket | Commands, status, progress, lightweight state |
| API ↔ worker | Job queue or gRPC | Job submission and execution status |
| Worker ↔ simulation | In-process API initially | Avoid premature service splitting |
| Service contracts | Protocol Buffers or versioned JSON Schema | Explicit types and compatibility |
| Scene exchange | OpenUSD + LUCID sidecar metadata | Composition and scene interchange |
| Dense spatial fields | Zarr, tiled binary, or memory-mapped arrays | Chunked reads and writes |
| Metadata | PostgreSQL | Projects, entities, experiments, provenance |
| Geospatial records | PostGIS | Coordinate-aware queries and vector features |

## 5.5 Clock separation

Keep three clocks independent:

- **Render clock:** the display frame rate, typically targeting 30–60 frames per second.
- **Simulation clock:** the adaptive physical timestep chosen by the numerical solver.
- **Scenario clock:** elapsed simulated world time, which may advance faster or slower than wall-clock time.

Never use the render frame delta as the hydraulic solver's timestep. The solver must calculate its own stable step and publish outputs at a configurable sampling interval.

---

# 6. Technology choices

The stack below is a recommended starting point, not a requirement to use every technology immediately.

| Area | Recommended tool | Why | Introduce when |
|---|---|---|---|
| Interactive renderer | Unreal Engine 5, C++ | High-quality visualization, editor, material and rendering systems | Phase 3 |
| Core prototype | Python + NumPy | Fast iteration and transparent numerical reference | Phase 1 |
| GPU simulation | NVIDIA Warp | Python-authored CPU/GPU kernels and simulation utilities | Phase 2 |
| Lower-level GPU work | CUDA C++ | Maximum control where profiling justifies it | Later, only if needed |
| ML | PyTorch | Segmentation, depth, learned components, model evaluation | Reconstruction phase |
| SfM/MVS | COLMAP | Camera poses and sparse/dense reconstruction pipeline | Reconstruction phase |
| Gaussian splatting | Nerfstudio / gsplat | High-quality view synthesis and scene appearance | Reconstruction phase |
| Scene interchange | OpenUSD | Layered, composable scene descriptions | Geometry compiler |
| Geographic streaming | Cesium 3D Tiles | Large geospatial scene streaming | Larger study areas |
| API | FastAPI | Typed Python service and interactive API | Application integration |
| RPC | gRPC + Protocol Buffers | Explicit service contracts if process boundaries grow | Later |
| Spatial database | PostgreSQL + PostGIS | Geographic features and metadata | Scene management |
| Dense fields | Zarr / NumPy / Parquet | Chunked spatial arrays and analytics | Experiment engine |
| Frontend dashboard | React + TypeScript | Experiment analysis and management | Later |
| Testing | pytest + GoogleTest | Numerical and engine tests | From day one |
| Build | CMake + Unreal Build Tool | Native libraries and Unreal integration | Engine integration |
| Packaging | Docker for services | Repeatable backend environments | API integration |

## 6.1 Important compatibility note

GPU frameworks depend on operating system, GPU architecture, installed driver, runtime, and Python version. Do not blindly pin CUDA, Warp, PyTorch, and driver versions based on a blog post. Before choosing a lockfile:

1. Identify the exact GPU model and VRAM.
2. Identify OS and driver version.
3. Check the current installation instructions for the selected Warp and PyTorch releases.
4. Create a fresh environment.
5. Run a small GPU smoke test.
6. Record the tested combination in `docs/architecture/hardware-matrix.md`.

For a first GPU milestone, Warp is a reasonable choice because it provides GPU-accelerated kernels while retaining a Python workflow. Keep the numerical algorithm independent of the Warp API so a future CUDA implementation remains possible.

## 6.2 Why not write a renderer from scratch?

A custom renderer would be a separate multi-year graphics project. LUCID's differentiator is the relationship between reconstruction, physical simulation, experiment branching, and evidence. Use Unreal for the presentation layer and invest custom engineering effort in the Reality Compiler and simulation infrastructure.

## 6.3 Why not start with microservices?

The early system is being built by a small team or one engineer. A modular monolith offers simpler debugging, fewer deployment concerns, and easier refactoring. Keep package boundaries clean and make heavy jobs separate processes only where they need separate dependencies, memory, or GPU scheduling.

---

# 7. The three representations of reality

Each real-world entity has three connected but distinct representations.

## 7.1 Visual representation

Describes appearance:

- Render mesh or Gaussian-splat asset.
- Materials and textures.
- Lighting-relevant properties.
- Level-of-detail variants.
- Camera/view reconstruction references.

## 7.2 Physical representation

Describes behavior in a particular simulation:

- Collision geometry.
- Terrain elevation or surface mesh.
- Permeability or infiltration model parameters.
- Hydraulic roughness.
- Obstacle or barrier status.
- Structural or material properties only when measured or explicitly assumed.
- Navigation cost and passability.

The physical representation may differ by simulation domain. A building can be a watertight obstacle in a surface-water model and a navigable interior graph in a separate evacuation model.

## 7.3 Semantic representation

Describes identity and meaning:

- Entity class.
- Building, road, bridge, tree, drain, waterbody, or vehicle subtype.
- Attributes such as floor count or road type when available.
- Source and provenance.
- Classification confidence.
- Human review status.

## 7.4 Persistent identity

The three representations share a stable entity ID, but each representation may have its own asset IDs and revision numbers.

Example:

```json
{
  "entity_id": "building_0042",
  "entity_revision": 3,
  "class": "building",
  "transform": {
    "coordinate_frame": "study_area_enu",
    "translation_m": [120.0, 45.0, 8.5],
    "rotation_xyzw": [0.0, 0.0, 0.0, 1.0],
    "scale": [1.0, 1.0, 1.0]
  },
  "visual": {
    "asset_uri": "assets/buildings/building_0042_visual.usd",
    "asset_revision": 2
  },
  "physical": {
    "collision_asset_uri": "assets/buildings/building_0042_collision.usd",
    "hydraulic_role": "impermeable_obstacle",
    "roughness_source": "assumed_default"
  },
  "semantic": {
    "subtype": "residential",
    "floors": {
      "value": 3,
      "source": "manual_annotation",
      "confidence": 0.9
    }
  },
  "provenance": {
    "capture_session_id": "capture_001",
    "source_assets": ["image_0001", "image_0002"],
    "review_status": "needs_review"
  }
}
```

All numerical values above are illustrative. Do not treat them as measurements of a real location.

---

# 8. Subsystem specifications

## 8.1 Capture and ingestion

### Responsibilities

- Import image folders and video clips.
- Read image metadata and timestamps.
- Ingest camera intrinsics if available.
- Ingest DEM/DTM, DSM, orthophotos, vector roads, building footprints, and drainage layers.
- Preserve original files unchanged.
- Generate dataset manifests and cryptographic hashes.
- Record coordinate systems and units.

### Inputs

- JPEG/PNG/TIFF images.
- MP4/MOV video.
- Camera calibration files.
- GeoTIFF elevation rasters.
- GeoPackage/Shapefile/GeoJSON vector features.
- Optional point clouds such as LAS/LAZ.

### Outputs

A capture manifest containing asset IDs, hashes, timestamps, source notes, coordinate metadata, and processing status.

### Validation

- Reject corrupt files with a clear error.
- Verify units and CRS are known or explicitly marked unknown.
- Never silently assume latitude/longitude ordering.
- Flag missing georeferencing.
- Preserve unmodified source data.

## 8.2 Reconstruction engine

### Responsibilities

- Estimate camera intrinsics/extrinsics.
- Estimate camera poses from overlapping images.
- Produce sparse point clouds.
- Optionally produce dense point clouds or meshes.
- Train or import a Gaussian-splat scene for visualization.
- Export reconstruction diagnostics.

### Candidate techniques

- Structure from Motion (SfM).
- Feature detection and matching.
- Bundle adjustment.
- Multi-view stereo (MVS).
- Depth-map fusion.
- Gaussian Splatting.
- Point-cloud registration.

### Recommended staged pipeline

```text
Images/video
  -> frame selection and blur checks
  -> camera metadata and calibration
  -> feature extraction and matching
  -> SfM camera poses and sparse cloud
  -> MVS / depth estimation where appropriate
  -> mesh or point-cloud generation
  -> Gaussian-splat training for appearance
  -> registration to geographic reference
  -> reconstruction QA report
```

### Critical limitation

Gaussian splatting is primarily a view-synthesis representation. It does not by itself produce a reliable terrain model, collision mesh, or hydrologically correct ground surface. Keep it as a visual representation unless an independently validated geometry extraction workflow is available.

### Reconstruction QA metrics

- Camera reprojection error.
- Number and distribution of registered cameras.
- Point-cloud density and coverage.
- Scale consistency.
- Registration error against ground control points, if available.
- Mesh completeness and hole count.
- Human review flags.

## 8.3 Semantic understanding engine

### Responsibilities

Identify object categories and assign semantic labels to reconstructed geometry or map features.

Initial classes:

- Ground/terrain.
- Road.
- Building.
- Vegetation.
- Water body.
- Drainage feature.
- Bridge/overpass.
- Vehicle.
- Other/unknown.

### Candidate algorithms

- Semantic segmentation.
- Instance segmentation.
- Object detection.
- Depth estimation.
- Multi-view feature association.
- Point-cloud classification.
- Human-in-the-loop correction.

### Design rule

A model's confidence score is not necessarily a calibrated probability. Record the model/version and use a calibration or review process before interpreting confidence quantitatively.

Physical properties must not be inferred from appearance alone when doing so would materially affect a simulation. Store values as measured, sourced, assumed, or unknown.

## 8.4 Geometry compiler

### Responsibilities

Convert visual and semantic representations into geometry appropriate for each downstream simulation.

### Outputs

- Raster terrain/heightfield.
- Digital surface model (DSM) and digital terrain model (DTM) where available.
- Building footprint polygons.
- Simplified building obstacle meshes.
- Signed distance fields where appropriate.
- Collision meshes.
- Road centerlines and graph segments.
- Drainage graph.
- Navigation mesh or navigation graph.
- Spatial acceleration structures.

### Candidate algorithms

- Voxelization.
- Mesh decimation.
- Poisson surface reconstruction.
- Marching Cubes.
- Signed distance field generation.
- Polygon clipping and rasterization.
- BVH construction.
- ICP registration.
- Raster resampling with an explicit interpolation policy.

### Required checks

- Coordinate-frame consistency.
- Mesh normals and winding.
- Watertightness where required.
- Degenerate triangle detection.
- Self-intersection checks where relevant.
- Terrain void and outlier detection.
- Height datum validation.
- Resolution and resampling metadata.

## 8.5 Geographic world engine

### Responsibilities

- Manage global geographic references and local simulation coordinate frames.
- Reproject rasters and vectors.
- Define local East-North-Up (ENU) frames or another suitable projected coordinate system.
- Tile terrain and large scenes.
- Handle local-origin rebasing for rendering precision.
- Preserve vertical datum and units.

### Coordinate policy

Never use raw longitude/latitude degrees as Cartesian solver coordinates. For a small study area, choose a suitable projected CRS or local ENU coordinate frame and record the origin, axis directions, units, and vertical datum.

Use double precision for geographic transforms and world registration. Convert to local float coordinates only after subtracting a well-defined local origin. Test axis ordering and handedness across GIS, USD, Unreal, and solver boundaries.

## 8.6 World model and entity registry

### Responsibilities

- Assign stable entity IDs.
- Store entity semantic and physical metadata.
- Maintain asset references and revisions.
- Represent transforms and parent/child relationships.
- Maintain scene revisions.
- Provide spatial lookup and object selection.

### Design

Use a canonical LUCID schema as the authoritative data model. OpenUSD is a scene interchange and composition format, not the only place where application metadata exists. Keep persistent IDs and domain-specific physical properties in a documented schema and map them to USD prim metadata/custom attributes where appropriate.

## 8.7 Hydrology and environmental simulation

### Initial model

A two-dimensional depth-averaged shallow-water model on a raster terrain grid.

### Responsibilities

- Rainfall forcing.
- Surface-water transport.
- Terrain slope source terms.
- Surface friction.
- Infiltration sink.
- Drainage and boundary flows.
- Wetting and drying.
- Time-dependent output fields.
- Numerical diagnostics.

### Later extensions

- Spatially varying rainfall.
- Drainage networks and culverts.
- Inlets and outlets.
- Soil infiltration calibration.
- Multiple surface material classes.
- Higher-order spatial reconstruction.
- Adaptive mesh refinement or tiled multiresolution.
- Coupling with 1D drainage or river models if justified.

Do not add these all at once. Each extension changes equations, data requirements, and validation needs.

## 8.8 Agent and evacuation simulation

### Initial scope

Pedestrian route accessibility on a navigation graph or navmesh. Start with deterministic agents and simple movement costs before adding complex social behavior.

### Agent state

```text
agent_id
position
velocity
destination
current_route
movement_speed
hazard_tolerance
state
last_replan_time
```

### Candidate algorithms

- A* for route planning.
- D* Lite or another incremental planner for dynamic route updates.
- Navigation graphs or navmeshes.
- ORCA or another local collision-avoidance method.
- Density-aware movement costs.
- State machines for evacuation behavior.

### Flood coupling

Convert depth/velocity outputs into accessibility costs using documented thresholds. Those thresholds must be treated as configurable assumptions until supported by domain evidence. Do not invent universal safe-wading or vehicle-passability thresholds.

### Metrics

- Route availability.
- Route length and estimated travel time.
- Number of agents reaching a safe destination.
- Time to evacuation under a specified behavioral model.
- Number of agents with no valid path.
- Exposure duration under a documented hazard metric.

## 8.9 Experiment and event engine

### Responsibilities

- Create immutable baseline snapshots.
- Create branches from a selected snapshot.
- Store typed interventions.
- Record random seeds and forcing data.
- Track experiment status.
- Support deterministic replay where possible.
- Compare outputs.

### Event types

- `RainfallChanged`
- `SurfaceRoughnessChanged`
- `DrainageChannelAdded`
- `RoadClosed`
- `BuildingObstacleChanged`
- `SimulationStarted`
- `SimulationCompleted`
- `SimulationFailed`

Every event includes a timestamp, entity or region reference, schema version, actor/source, and a payload validated against its event type.

## 8.10 Optimizer and inverse-design engine

### Problem definition

Find intervention parameters that minimize an explicit objective while satisfying constraints.

Example objective:

\[
J(\theta)=\alpha D_{\max}+\beta A_{\text{flood}}+\gamma T_{\text{evac}}+\lambda C_{\text{construction}}
\]

where:

- \(\theta\) is a vector of design variables.
- \(D_{\max}\) is maximum or selected percentile flood depth over a defined region/time window.
- \(A_{\text{flood}}\) is an explicitly defined inundated area metric.
- \(T_{\text{evac}}\) is an evacuation metric.
- \(C_{\text{construction}}\) is a cost proxy, not a quote.
- \(\alpha,\beta,\gamma,\lambda\) are documented weights with units or normalization.

### Initial algorithms

- Parameter sweeps.
- Random search.
- CMA-ES.
- Bayesian optimization.
- Sensitivity analysis.

### Later research

- Differentiable simulation.
- Gradient-based design optimization.
- Robust optimization under uncertain inputs.
- Multi-objective Pareto analysis.

Do not optimize until the baseline solver and objective metrics have been tested. An optimizer can efficiently exploit bugs or unrealistic assumptions.

---

# 9. Hydrodynamics: mathematical and numerical design

This section defines the first serious physics problem. It is not a substitute for a specialist hydraulic model review or field calibration.

## 9.1 Governing equations

For a depth-averaged two-dimensional shallow-water model, define:

- \(h(x,y,t)\): water depth in metres.
- \(u(x,y,t)\): depth-averaged velocity in the x direction, m/s.
- \(v(x,y,t)\): depth-averaged velocity in the y direction, m/s.
- \(z_b(x,y)\): bed/terrain elevation, m.
- \(R(x,y,t)\): rainfall rate expressed as a water-depth source, m/s.
- \(I(x,y,t)\): infiltration rate, m/s.
- \(g\): gravitational acceleration, m/s².

Conservation of water mass:

\[
\frac{\partial h}{\partial t}
+\frac{\partial (hu)}{\partial x}
+\frac{\partial (hv)}{\partial y}
= R-I+Q_h
\]

where \(Q_h\) represents other source/sink terms such as explicitly modelled drainage, with units m/s.

Conservative momentum equations, omitting optional wind and rainfall momentum terms for the first model:

\[
\frac{\partial (hu)}{\partial t}
+\frac{\partial}{\partial x}\left(hu^2+\frac{1}{2}gh^2\right)
+\frac{\partial (huv)}{\partial y}
= -gh\frac{\partial z_b}{\partial x} - \tau_x + S_x
\]

\[
\frac{\partial (hv)}{\partial t}
+\frac{\partial (huv)}{\partial x}
+\frac{\partial}{\partial y}\left(hv^2+\frac{1}{2}gh^2\right)
= -gh\frac{\partial z_b}{\partial y} - \tau_y + S_y
\]

The state vector is:

\[
U=\begin{bmatrix}h\\hu\\hv\end{bmatrix}
\]

The system can be written:

\[
\frac{\partial U}{\partial t}
+\frac{\partial F(U)}{\partial x}
+\frac{\partial G(U)}{\partial y}=S(U,z_b)
\]

## 9.2 Finite-volume discretization

Store cell averages of the conserved state. For cell \((i,j)\):

\[
U_{i,j}^{n+1}=U_{i,j}^{n}
-\frac{\Delta t}{\Delta x}(F_{i+1/2,j}-F_{i-1/2,j})
-\frac{\Delta t}{\Delta y}(G_{i,j+1/2}-G_{i,j-1/2})
+\Delta t S_{i,j}
\]

The first implementation can use first-order piecewise-constant reconstruction and a local Lax–Friedrichs/Rusanov numerical flux.

For the x direction:

\[
F_{\mathrm{Rus}}(U_L,U_R)=\frac{1}{2}[F(U_L)+F(U_R)]
-\frac{1}{2}a_{\max}(U_R-U_L)
\]

where \(a_{\max}\) is a bound on the fastest signal speed across the interface. A common shallow-water estimate is the maximum of \(|u|+\sqrt{gh}\) on the left and right states for an x-face. Use the corresponding y-direction speed for y-faces.

## 9.3 Time-step control

The solver must obey a CFL stability restriction. A useful two-dimensional form is based on the sum of directional wave-speed contributions:

\[
\Delta t \le C_{\mathrm{CFL}}
\left[
\frac{|u|+\sqrt{gh}}{\Delta x}
+\frac{|v|+\sqrt{gh}}{\Delta y}
\right]^{-1}
\]

Use the maximum relevant value over the domain and clamp by user-specified maximum timestep and remaining simulation time. The exact stability bound depends on the scheme; treat the expression as a design starting point and verify it with tests.

## 9.4 Bed slope and well-balanced treatment

A naive cell-centred bed-slope source can fail to preserve a lake-at-rest state over variable terrain. A production-quality shallow-water solver should use a well-balanced discretization, such as a hydrostatic reconstruction approach, to balance pressure fluxes and bed-slope source terms.

A critical test is **lake at rest**:

- Choose a non-flat bed.
- Set free-surface elevation \(\eta=h+z_b\) to a constant.
- Set momentum to zero.
- Apply no rainfall, no infiltration, and closed boundaries.
- Verify the solution remains stationary within the expected numerical tolerance.

If the scheme generates spurious flow, do not proceed to realistic terrain scenarios as though the solver were validated.

## 9.5 Wetting and drying

The initial starter uses a thin initial water film as a temporary simplification. This is not the production solution.

A robust wetting/drying scheme must address:

- Non-negative water depth.
- Dry-cell momentum handling.
- Fluxes near dry fronts.
- Positivity preservation.
- Conservation of water mass.
- Stable transitions between wet and dry cells.
- Terrain source balance near shoreline fronts.

Do not solve this only by clipping negative depth after every step. Clipping can hide numerical instability and change mass. Record any correction and quantify its contribution to the mass budget.

## 9.6 Manning friction

For a common depth-averaged formulation, the friction acceleration magnitude is proportional to:

\[
\frac{g n^2 |\mathbf{u}|}{h^{4/3}}
\]

with direction opposite the velocity. In conservative momentum form the corresponding source is often represented with a factor of \(h\), yielding a term proportional to:

\[
-g n^2\frac{|\mathbf{u}|\mathbf{u}}{h^{1/3}}
\]

The exact formulation and treatment close to dry states must be consistent with the chosen model and units. Roughness coefficients are spatially variable in real places and require suitable data or calibration.

## 9.7 Rainfall and infiltration

Rainfall adds water to the surface water balance. Convert units carefully:

\[
R_{m/s}=\frac{R_{mm/hour}}{1000\times3600}
\]

Infiltration is a sink from surface water, but the infiltrated water should be tracked in the mass budget. A simple initial option is a constant or capacity-limited infiltration rate. More advanced options include Horton or Green–Ampt formulations. Select based on data availability and intended use; do not add a complex infiltration model without soil parameters.

## 9.8 Boundary conditions

Implement and test boundary conditions explicitly:

- Closed/reflective wall.
- Prescribed water level or stage.
- Prescribed discharge/normal flux.
- Open or transmissive boundary, where physically appropriate.
- Inlet/outlet or drainage source/sink.

The first starter uses reflective no-flow boundaries. This is useful for a closed synthetic test but is generally not a suitable assumption for every real catchment.

## 9.9 Validation ladder

Build confidence in this order:

1. Constant-depth still-water test on flat terrain.
2. Lake-at-rest test over variable terrain.
3. 1D dam-break or another established analytical/reference test.
4. Uniform rainfall over a flat closed domain with a known volume budget.
5. Flow down a simple planar slope.
6. Flow over a controlled obstacle or embankment.
7. Wetting/drying over a depression.
8. Grid-refinement study.
9. CPU/GPU parity.
10. Comparison with a trusted numerical reference or measured data.
11. Calibration and validation on a real study area.

A test suite should report water mass residual, minimum water depth, maximum speed, timestep count, numerical error against reference where available, and any positivity correction.

---

# 10. Reality reconstruction pipeline

## 10.1 Key distinction: visual reconstruction versus physical survey

Images and video can provide strong visual detail, but they may not reveal:

- Accurate ground elevation under vegetation or vehicles.
- Hidden drains or culverts.
- Subsurface soil properties.
- Building foundation elevations.
- Road crown and gutter geometry at useful resolution.
- Flood boundary conditions.

For the initial flood demonstration, prefer a trustworthy DEM/DTM/DSM and surveyed or authoritative vector layers where available. Use photogrammetry to improve visual appearance and selected geometry, not to silently replace missing survey data.

## 10.2 Proposed pipeline

```mermaid
flowchart TD
    A[Capture images and video] --> B[Frame selection]
    B --> C[Camera calibration and metadata]
    C --> D[Feature extraction and matching]
    D --> E[COLMAP SfM]
    E --> F[Sparse point cloud and camera poses]
    F --> G[MVS / depth / dense geometry]
    F --> H[Gaussian splat training]
    G --> I[Mesh cleanup and registration]
    H --> J[Visual scene asset]
    I --> K[Geometry compiler]
    L[DEM / DTM / GIS] --> K
    K --> M[Simulation-ready world]
    J --> M
```

## 10.3 Registration and coordinate transforms

A capture session may have its own arbitrary reconstruction coordinate frame. To align it with a geographic frame:

1. Obtain ground control points or another trusted reference.
2. Estimate a rigid or similarity transform as appropriate.
3. Quantify registration residuals.
4. Store the transformation and control-point metadata.
5. Apply it consistently to visual and physical assets.
6. Verify the result against independent checkpoints where possible.

Do not confuse camera reconstruction scale with known metric scale. A reconstruction may be geometrically consistent but have unknown scale until anchored.

## 10.4 Scene compiler outputs

The compiler should produce a build manifest with:

- World revision ID.
- Coordinate reference and local origin.
- Terrain tile URIs and resolution.
- Visual scene references.
- Physical geometry references.
- Semantic entity list.
- Per-entity provenance.
- Unknown/assumed property report.
- Validation warnings.
- Compiler version.

The compiler must fail or mark the scene incomplete when required inputs are missing. It should not quietly fill missing engineering information with arbitrary defaults.

---

# 11. World model and data contracts

## 11.1 Core entities

Suggested domain objects:

- `Project`
- `CaptureSession`
- `SourceAsset`
- `WorldRevision`
- `Entity`
- `TerrainTile`
- `FieldTile`
- `SimulationConfig`
- `SimulationRun`
- `ScenarioBranch`
- `Intervention`
- `MetricSeries`
- `ValidationRecord`

## 11.2 Identifier policy

Use stable opaque identifiers, such as UUIDs or ULIDs, rather than display names as primary keys. IDs must survive asset renaming and scene reorganization. Entity IDs should remain stable across revisions when the identity of the real-world object is preserved. If an object is split or merged, record explicit lineage relationships.

## 11.3 Units policy

All APIs must declare units. Recommended base units:

- Length: metres.
- Time: seconds.
- Mass: kilograms where needed.
- Water depth: metres.
- Velocity: metres per second.
- Elevation: metres with a declared vertical datum.
- Rainfall intensity: metres per second internally; mm/hour allowed at the UI boundary.
- Angles: radians internally unless explicitly tagged.

Avoid ambiguous field names such as `height`, `speed`, or `rain`. Prefer `water_depth_m`, `velocity_m_s`, `elevation_m`, `rainfall_mm_hour`.

## 11.4 World state schema sketch

```json
{
  "schema_version": "1.0.0",
  "world_id": "world_01J...",
  "world_revision_id": "revision_01J...",
  "coordinate_frame": {
    "name": "study_area_enu",
    "horizontal_crs": "documented_projected_crs_or_local_enu",
    "vertical_datum": "documented_vertical_datum_or_unknown",
    "origin": [0.0, 0.0, 0.0],
    "axis_convention": "x_east_y_north_z_up",
    "units": "metres"
  },
  "entities": [],
  "terrain_tiles": [],
  "provenance": {
    "source_manifest_hash": "sha256:...",
    "compiler_version": "0.1.0"
  }
}
```

This is a conceptual schema. Implement it as JSON Schema, Pydantic models, Protocol Buffers, or a combination. Keep schema evolution explicit.

## 11.5 Simulation run schema sketch

```json
{
  "run_id": "run_01J...",
  "world_revision_id": "revision_01J...",
  "parent_run_id": null,
  "scenario_branch_id": "branch_baseline",
  "solver": {
    "name": "lucid_shallow_water",
    "version": "0.1.0",
    "scheme": "rusanov_first_order_reference"
  },
  "forcing": {
    "rainfall_series_id": "rain_60mmh_15min"
  },
  "configuration_hash": "sha256:...",
  "input_hashes": [],
  "random_seed": 42,
  "status": "completed",
  "diagnostics": {
    "mass_budget_residual_m3": 0.0,
    "minimum_depth_m": 0.0,
    "time_steps": 0
  },
  "outputs": {
    "depth_store_uri": "zarr://...",
    "velocity_store_uri": "zarr://...",
    "metrics_uri": "parquet://..."
  }
}
```

All values are illustrative. `mass_budget_residual_m3` should not be hard-coded to zero; it must be computed and reported.

## 11.6 Schema versioning

- Use semantic versioning for public schemas.
- Add optional fields in backward-compatible minor releases where possible.
- Introduce breaking changes through a new major schema version or a migration.
- Store the schema version with every persisted artifact.
- Write migration tests.

---

# 12. Experiment branching and counterfactuals

## 12.1 Scenario model

An experiment begins from a versioned world revision and a defined configuration. An intervention creates a new branch; it does not overwrite the baseline.

```mermaid
flowchart TD
    W[World revision W0] --> B[Baseline branch]
    B --> R0[Baseline run]
    W --> I1[Intervention: add drainage]
    I1 --> A[Alternative branch A]
    A --> R1[Alternative run]
    W --> I2[Intervention: close road]
    I2 --> C[Alternative branch B]
    C --> R2[Alternative run]
    R0 --> D[Comparison engine]
    R1 --> D
    R2 --> D
```

## 12.2 Branch metadata

Each branch stores:

- Parent branch or source world revision.
- Ordered intervention list.
- User or process that created it.
- Timestamp.
- Configuration diff.
- World revision reference.
- Random seed policy.
- Branch description.

## 12.3 Determinism and replay

Aim for reproducibility, but document where strict bitwise determinism is not practical. Floating-point reductions, GPU kernel scheduling, and platform differences can cause small numerical variation.

Use two levels of reproducibility:

1. **Configuration reproducibility:** identical inputs, software revisions, and configurations can be reconstructed.
2. **Numerical reproducibility:** outputs match within declared tolerances under a defined platform/runtime matrix.

Store checkpoints and event logs where rerunning from the beginning is too expensive. Never store only a final image; preserve the raw numerical fields and manifest.

## 12.4 Comparison metrics

Potential metrics include:

- Maximum water depth in defined zones.
- Time series of water depth at selected points.
- Inundated area above a stated depth threshold.
- Flood arrival time under a stated threshold definition.
- Peak flow velocity.
- Road-segment accessibility.
- Agent evacuation completion fraction.
- Agent travel-time distribution.
- Volume balance and numerical residual.

Every metric definition must state spatial mask, threshold, time window, units, aggregation method, and missing-data behavior.

## 12.5 Counterfactual caution

A scenario branch answers: “What does this model predict if these inputs and assumptions are changed?” It does not automatically establish what would happen in reality. The output is conditional on the model, parameters, data quality, and boundary conditions.

---

# 13. AI interaction and command safety

## 13.1 Role of the AI

The AI is an interface and analyst, not a physics engine.

It may:

- Translate natural-language requests into typed commands.
- Locate entities by name, class, or spatial selection.
- Ask for missing parameters.
- Explain available simulation settings.
- Launch validated jobs.
- Retrieve metrics and plots.
- Summarize differences between runs.
- Draft experiment reports.

It must not:

- Invent simulation results.
- Rewrite solver code during an ordinary experiment.
- Bypass schema validation.
- Modify the authoritative world without an auditable command.
- Treat uncertain inferred material properties as known facts.
- claim a result is safe or certified.

## 13.2 Command pipeline

```mermaid
flowchart TD
    U[User request] --> N[Intent and parameter extraction]
    N --> R[Resolve entities and regions]
    R --> T[Construct typed command]
    T --> V[Validate schema, units, ranges, permissions]
    V --> C{Valid?}
    C -->|No| E[Return validation error or ask for missing input]
    C -->|Yes| A{Requires approval?}
    A -->|Yes| P[Show preview and request approval]
    A -->|No| X[Execute simulation command]
    P --> X
    X --> O[Retrieve numerical outputs]
    O --> S[Generate grounded summary with provenance]
```

## 13.3 Example command

```json
{
  "command_version": "1.0.0",
  "operation": "run_flood_experiment",
  "world_revision_id": "revision_01J...",
  "scenario_branch_id": "baseline",
  "parameters": {
    "rainfall_intensity_mm_hour": 60.0,
    "duration_s": 900.0,
    "random_seed": 42
  },
  "requested_outputs": [
    "water_depth",
    "velocity",
    "mass_budget",
    "flood_extent"
  ]
}
```

## 13.4 Validation requirements

- Validate all required fields.
- Validate units and numeric ranges.
- Resolve entity IDs to the requested world revision.
- Reject operations on stale revisions unless an explicit rebase is performed.
- Validate geometry intersects the simulation domain.
- Check whether the selected solver supports the requested intervention.
- Require approval for destructive changes or long-running resource-heavy jobs.
- Record the original user request and normalized command.
- Return a structured result ID, not an AI-generated success claim.

## 13.5 Grounded reporting

The AI may only describe outcomes that appear in the run outputs. It should quote metric values with units and link them to the run ID, metric definition, and model assumptions. If uncertainty has not been quantified, it must say so rather than inventing confidence intervals.

---

# 14. Rendering and user experience

## 14.1 Rendering goals

The renderer should make complex data understandable, not merely attractive.

Core views:

- Photorealistic or stylized reconstructed scene.
- Terrain elevation mode.
- Semantic class mode.
- Building/entity selection and metadata inspector.
- Water depth overlay.
- Flow velocity vectors or streamlines.
- Flood arrival-time view.
- Road accessibility view.
- Agent routes and density.
- Baseline/intervention difference view.
- Confidence/provenance visualization.

## 14.2 Visualization pipeline

```mermaid
flowchart LR
    SIM[Simulation fields] --> PUB[Field publisher]
    PUB --> TILE[Spatial tiles / binary buffers]
    TILE --> BRIDGE[Unreal bridge]
    BRIDGE --> TEX[GPU textures / buffers]
    TEX --> MAT[Materials and overlays]
    MAT --> VIEW[Viewport]
    API[Experiment API] --> UI[Timeline and controls]
    UI --> BRIDGE
```

## 14.3 Performance requirements

- Do not send full multi-gigabyte arrays to Unreal on every frame.
- Use chunked/tiled fields.
- Update only visible or changed regions where practical.
- Keep simulation output sampling separate from rendering FPS.
- Use GPU textures for scalar fields and structured buffers for vector fields.
- Include min/max normalization metadata so colors are comparable across runs.
- Provide numeric readouts; color alone is insufficient.
- Provide a legend and units for every scientific overlay.

## 14.4 Coordinate conventions

Create a single documented transform between:

- Geographic CRS.
- Local simulation coordinates.
- OpenUSD coordinates.
- Unreal coordinates.

Test a known set of points and vectors across all transforms. Pay particular attention to axis order, handedness, vertical axis, scale, rotation, and origin offsets.

## 14.5 User interface panels

Suggested layout:

- **Viewport:** 3D scene and overlays.
- **Outliner:** entity hierarchy and filters.
- **Inspector:** selected entity, attributes, provenance, confidence.
- **Simulation panel:** rainfall, timestep/output settings, solver status.
- **Timeline:** scenario clock and saved field frames.
- **Experiment panel:** branches, interventions, comparison selection.
- **Analytics panel:** metrics, plots, maps, validation status.
- **AI command panel:** typed command preview, validation messages, execution history.

---

# 15. Repository structure

Use a monorepo with clear package boundaries. The layout below is the intended long-term structure; do not create every folder on day one.

```text
LUCID/
│
├── README.md
├── LUCID_PROJECT_BLUEPRINT.md
├── LICENSE
├── .gitignore
├── .editorconfig
├── pyproject.toml
├── CMakeLists.txt
│
├── apps/
│   ├── unreal/
│   │   ├── Lucid.uproject
│   │   └── Source/
│   │       ├── LucidCore/
│   │       ├── SimulationBridge/
│   │       ├── TerrainVisualization/
│   │       ├── WaterVisualization/
│   │       ├── AgentVisualization/
│   │       └── ExperimentUI/
│   │
│   └── dashboard/
│       ├── package.json
│       ├── src/
│       └── tests/
│
├── services/
│   ├── api/
│   ├── worker/
│   ├── reconstruction/
│   ├── scene_compiler/
│   ├── simulation/
│   ├── experiment_manager/
│   └── ai_gateway/
│
├── core/
│   ├── world_model/
│   │   ├── entities/
│   │   ├── components/
│   │   ├── transforms/
│   │   └── serialization/
│   │
│   ├── geospatial/
│   │   ├── coordinates/
│   │   ├── raster/
│   │   ├── vector/
│   │   └── tiling/
│   │
│   ├── reconstruction/
│   │   ├── cameras/
│   │   ├── pointclouds/
│   │   ├── gaussian_splats/
│   │   └── registration/
│   │
│   ├── geometry/
│   │   ├── voxelization/
│   │   ├── sdf/
│   │   ├── collision/
│   │   ├── mesh_processing/
│   │   └── navmesh/
│   │
│   ├── physics/
│   │   ├── common/
│   │   ├── hydro/
│   │   ├── infiltration/
│   │   ├── drainage/
│   │   ├── heat/
│   │   └── gpu/
│   │
│   ├── agents/
│   │   ├── pedestrian/
│   │   ├── navigation/
│   │   ├── behavior/
│   │   └── collision_avoidance/
│   │
│   ├── causal/
│   │   ├── snapshots/
│   │   ├── interventions/
│   │   ├── event_log/
│   │   ├── replay/
│   │   └── comparison/
│   │
│   ├── optimizer/
│   ├── uncertainty/
│   └── metrics/
│
├── schemas/
│   ├── jsonschema/
│   ├── protobuf/
│   ├── usd/
│   └── migrations/
│
├── experiments/
│   ├── synthetic/
│   ├── reference_cases/
│   ├── urban_flood/
│   └── evacuation/
│
├── datasets/
│   ├── manifests/
│   ├── raw/                 # normally ignored by Git
│   ├── processed/            # normally ignored by Git
│   └── README.md
│
├── benchmarks/
│   ├── numerical/
│   ├── cpu_gpu/
│   ├── reconstruction/
│   └── performance/
│
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── numerical/
│   ├── regression/
│   └── end_to_end/
│
├── docs/
│   ├── architecture/
│   ├── algorithms/
│   ├── numerical_methods/
│   ├── coordinate_systems/
│   ├── api/
│   ├── datasets/
│   └── experiments/
│
├── infra/
│   ├── docker/
│   ├── build/
│   └── deployment/
│
├── scripts/
└── outputs/                # generated artifacts; normally ignored by Git
```

## 15.1 Initial repository should remain small

The current starter has a deliberately smaller layout:

```text
lucid-starter/
├── README.md
├── pyproject.toml
├── scripts/
│   └── run_demo.py
├── src/lucid/
│   ├── __init__.py
│   ├── cli.py
│   ├── hydro.py
│   └── terrain.py
├── tests/
│   └── test_hydro.py
└── outputs/
```

Expand the repository only when a real module and its tests exist.

---

# 16. Development environment and setup

## 16.1 Hardware discovery

Before optimizing, record:

- CPU model and core/thread count.
- System RAM.
- GPU model.
- GPU VRAM.
- GPU driver version.
- Operating system and version.
- Storage type and free disk space.
- Monitor resolution if rendering performance is important.

A dedicated GPU is useful, but the exact model and VRAM determine which reconstruction models and simulation sizes are practical.

## 16.2 Python environment

The starter requires Python 3.10 or newer and NumPy. It optionally installs Matplotlib for plots and pytest for tests. The exact compatible Python version for future GPU packages should be selected after checking their current support matrices.

### Windows PowerShell

```powershell
cd lucid-starter
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
pip install -e ".[visual,test]"
pytest
```

### Linux/macOS

```bash
cd lucid-starter
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
pip install -e '.[visual,test]'
pytest
```

### Run the demo

```bash
lucid-demo --duration 900 --rain-mm-hour 60
```

Alternative direct invocation:

```bash
PYTHONPATH=src python scripts/run_demo.py --duration 900 --rain-mm-hour 60
```

### Expected outputs

```text
outputs/
├── flood_demo.npz
└── flood_depth.png
```

The NPZ contains terrain, final water depth, momentum/velocity arrays, sampled time history, and diagnostics. The PNG is an optional visualization.

## 16.3 GPU environment

Do not install GPU dependencies until the CPU reference tests pass. Then:

1. Read the current Warp installation guide.
2. Read the current PyTorch installation selector if PyTorch is needed.
3. Confirm that the installed GPU driver supports the selected runtime.
4. Install Warp in an isolated environment.
5. Run Warp's smallest CPU and GPU example.
6. Record package versions and device name.
7. Add an automated GPU smoke test that skips cleanly when no supported device is available.

Useful commands vary by OS and vendor; on an NVIDIA system, `nvidia-smi` is a common starting point for identifying the GPU and driver.

---

# 17. First implementation: CPU reference flood solver

## 17.1 What already exists in the starter

The starter repository implements a small CPU/NumPy reference model. It is intentionally an educational baseline, not a validated urban hydraulic model.

Included:

- Synthetic 128 × 128 terrain generation.
- 5 m cell spacing by default.
- A gentle regional slope, shallow depression, and raised road-like embankment.
- A 5 mm initial water film.
- Rainfall forcing.
- 2D depth-averaged shallow-water state.
- Rusanov numerical fluxes.
- Reflective no-flow outer boundaries.
- Approximate CFL-controlled time stepping.
- Bed-slope momentum source.
- Simplified Manning-like friction sink.
- Non-finite state detection.
- Water-volume budget reporting.
- Sampled depth history.
- Optional depth plot.
- Unit tests for basic invariants.

## 17.2 Important limitations of the starter

Do not overstate what this code demonstrates.

- It is first order in space and uses a simple bed-slope source treatment.
- It is not fully well-balanced for arbitrary lake-at-rest configurations.
- It uses a 5 mm initial water film as a temporary wetting/drying workaround.
- It clips negative depths and clears momentum in dry cells; this is not a production positivity-preserving wetting/drying method.
- It uses a simplified friction source.
- It has no infiltration model.
- It has no drainage network, culverts, or building obstacle geometry.
- It uses a closed reflective boundary.
- It has not been calibrated to a real catchment.
- It is not certified for operational planning or emergency decisions.

The starter is useful because it creates a place to establish software interfaces, test invariants, and compare a future accelerated implementation.

## 17.3 First commands

After downloading and extracting `lucid-starter.zip`:

```bash
python -m venv .venv
```

Activate the environment, then:

```bash
python -m pip install --upgrade pip
pip install -e ".[visual,test]"
pytest
lucid-demo --duration 900 --rain-mm-hour 60
```

If the `lucid-demo` command is not found, run:

```bash
PYTHONPATH=src python scripts/run_demo.py --duration 900 --rain-mm-hour 60
```

## 17.4 First source files

| File | Purpose |
|---|---|
| `src/lucid/terrain.py` | Generates synthetic terrain |
| `src/lucid/hydro.py` | Implements the reference solver |
| `src/lucid/cli.py` | Command-line interface and result output |
| `scripts/run_demo.py` | Direct runner |
| `tests/test_hydro.py` | Basic numerical and API tests |
| `pyproject.toml` | Package metadata and optional dependencies |

## 17.5 Immediate code improvements

Implement these in order:

1. Add a formal `SimulationResult` dataclass or typed model rather than returning a loosely typed dictionary.
2. Add a rainfall time-series object, not only constant rainfall.
3. Add a boundary-condition interface.
4. Add a mass-budget report that accounts for rainfall, infiltration, drainage, boundary flux, and numerical corrections.
5. Add lake-at-rest tests and document the current expected failure before implementing well-balanced flux/source treatment.
6. Add a constant-free-surface test on flat terrain.
7. Add a 1D/reference benchmark case.
8. Add a non-negative depth invariant that fails when corrections exceed a documented tolerance.
9. Separate numerical flux functions from the integrator and source terms.
10. Add explicit solver configuration and manifest serialization.

## 17.6 First implementation acceptance criteria

- The command-line demo runs from a clean virtual environment.
- Unit tests pass.
- The initial and final water volumes are reported.
- Rainfall input is converted with explicit units.
- A run writes a machine-readable manifest.
- The starter's limitations are documented in the output metadata.
- A second run with the same environment and configuration produces matching results within a documented tolerance.

---

# 18. GPU acceleration plan

## 18.1 Why keep a CPU reference?

The CPU implementation is the transparent baseline. GPU acceleration is an implementation change, not permission to change the mathematics silently.

For every benchmark case:

- Generate identical terrain and initial state.
- Use identical physical parameters.
- Use equivalent boundary conditions.
- Compare timestep policies.
- Compare conserved fields at matching times.
- Report maximum absolute error, relative error, and mass-budget residual.
- Record GPU and software information.

## 18.2 Porting strategy

1. Freeze the CPU reference test cases.
2. Separate model equations from NumPy array operations.
3. Define a data layout for `h`, `hu`, `hv`, and terrain.
4. Implement one kernel at a time: primitive variables, face fluxes, conservative update, source terms.
5. Validate each intermediate kernel against CPU outputs.
6. Implement timestep reduction and diagnostics.
7. Keep data resident on the GPU across multiple timesteps.
8. Transfer only sampled output fields to the host.
9. Profile memory bandwidth, kernel launches, and synchronization.
10. Only then test larger grids.

## 18.3 Data layout

Possible layouts include structure-of-arrays:

```text
h[nx, ny]
hu[nx, ny]
hv[nx, ny]
terrain[nx, ny]
```

This often suits stencil-style kernels and makes field transfers straightforward. Benchmark alternatives rather than assuming a layout is optimal.

## 18.4 GPU benchmark matrix

| Grid | Cell count | Purpose |
|---|---:|---|
| 128 × 128 | 16,384 | Small correctness check |
| 256 × 256 | 65,536 | Early performance check |
| 512 × 512 | 262,144 | Medium workload |
| 1024 × 1024 | 1,048,576 | Larger baseline |
| 2048 × 2048 | 4,194,304 | Stress test if VRAM allows |

Report:

- Wall-clock time per simulated second.
- Timesteps per second.
- Kernel launch count.
- Host-to-device and device-to-host time.
- Peak VRAM use.
- Mass-budget residual.
- CPU/GPU numerical discrepancy.

Do not advertise a speedup without publishing hardware, grid size, timestep policy, solver configuration, and whether transfers are included.

---

# 19. Testing, verification, and scientific credibility

## 19.1 Testing layers

### Unit tests

Test individual functions:

- Unit conversions.
- Coordinate transforms.
- Flux functions.
- Boundary-condition operators.
- Rainfall interpolation.
- Geometry validation.
- Manifest hashing.
- Schema validation.

### Numerical tests

Test conservation, equilibrium, convergence, positivity, and reference cases.

### Integration tests

Test the full pipeline across a small synthetic scene:

- Import DEM.
- Build world revision.
- Compile hydraulic grid.
- Run simulation.
- Publish fields.
- Read fields in the viewer.
- Branch and rerun.

### Regression tests

Keep a small set of frozen synthetic scenarios and compare outputs against known references with tolerances. Do not compare only image pixels; compare numerical fields and metrics.

### End-to-end tests

Run the public demonstration from a fresh project manifest and verify every artifact is produced and traceable.

## 19.2 Numerical diagnostics

Every run should report, when relevant:

- Initial water volume.
- Rainfall input volume.
- Infiltration volume.
- Drainage outflow volume.
- Boundary inflow/outflow volume.
- Numerical correction volume.
- Final water volume.
- Mass-budget residual.
- Minimum depth.
- Maximum depth.
- Maximum velocity.
- Minimum timestep.
- Maximum timestep.
- Number of steps.
- Solver warnings.

A generic water budget is:

\[
V_{final}=V_{initial}+V_{rain}-V_{infiltration}-V_{drainage}+V_{boundary,in}-V_{boundary,out}+V_{correction}
\]

Define the sign convention in code and in the report. Keep correction volume separate so clipping does not disappear into a misleading mass residual.

## 19.3 Uncertainty handling

Track uncertainty or quality flags for:

- Elevation.
- Surface roughness.
- Infiltration parameters.
- Rainfall forcing.
- Building footprints and elevations.
- Drainage geometry.
- Boundary conditions.
- Agent movement assumptions.

Possible techniques:

- Parameter sensitivity sweeps.
- Ensemble runs.
- Monte Carlo sampling.
- Spatial uncertainty fields.
- Scenario bounds.

If a confidence interval is reported, document how it was generated. A model's ML confidence score must not be substituted for physical predictive uncertainty.

## 19.4 Validation and calibration

Separate calibration data from validation data where possible. If all observations are used to tune parameters, the same observations cannot provide an independent validation claim.

For real hydrology, seek appropriate measured rainfall, water levels, flood extent, and terrain data. Document timestamps, measurement uncertainty, vertical datum, and spatial resolution.

---

# 20. Performance and scaling strategy

## 20.1 Start with one small study area

A small domain lets the team debug the full pipeline without first solving planetary-scale streaming, distributed simulation, or adaptive mesh complexity.

## 20.2 Scaling path

1. Single CPU process, small raster.
2. GPU acceleration on a single tile.
3. Larger raster and efficient field storage.
4. Tiled visualization.
5. Independent spatial tiles with carefully defined halo/ghost-cell exchange.
6. Multi-GPU or distributed execution only if required by benchmark results.
7. Adaptive mesh refinement only after a clear error/performance case exists.

## 20.3 Memory planning

A float32 scalar field of `nx × ny` cells consumes approximately `4 × nx × ny` bytes. Multiple state fields, terrain, temporary fluxes, history buffers, and output tiles multiply this. Do not store every timestep for large grids. Use configurable output sampling and chunked storage.

## 20.4 Performance rules

- Profile before optimizing.
- Keep GPU data resident across timesteps.
- Minimize unnecessary host/device transfers.
- Avoid Python loops over cells.
- Use vectorized or compiled kernels.
- Use asynchronous job execution for long experiments.
- Make output sampling configurable.
- Keep visualization tiles separate from solver-native arrays.
- Benchmark with representative, repeatable data.

---

# 21. Milestones and delivery plan

The following is an ambitious planning schedule for one capable full-time engineer. It is not a guarantee. Reconstruction, numerical validation, and engine integration can each expand substantially.

## Phase 0 — Engineering foundation

**Indicative duration:** 1 week

### Work

- Confirm OS, GPU, driver, CPU, RAM, and available storage.
- Create Git repository and development conventions.
- Define coordinate, unit, ID, and schema policies.
- Define synthetic benchmark scenes.
- Define initial quality gates.
- Document architecture decisions.

### Deliverables

- Architecture decision records.
- Hardware matrix.
- Project setup instructions.
- First CI test job.

### Exit criteria

A clean checkout installs and runs the starter tests.

## Phase 1 — CPU physics reference

**Indicative duration:** 2–4 weeks

### Work

- Refactor the existing solver interfaces.
- Add proper boundary abstractions.
- Add mass budget accounting.
- Implement and test a well-balanced treatment.
- Implement a defensible wetting/drying method.
- Add reference and grid-refinement tests.

### Deliverables

- Reproducible CPU reference solver.
- Numerical test report.
- Experiment manifest.

### Exit criteria

Core numerical tests pass and limitations are explicit.

## Phase 2 — GPU acceleration

**Indicative duration:** 2–3 weeks

### Work

- Port the core solver to Warp.
- Add CPU/GPU parity tests.
- Keep arrays resident on the GPU.
- Benchmark multiple grid sizes.

### Deliverables

- GPU solver backend.
- Benchmark report.
- Hardware/software compatibility record.

### Exit criteria

GPU implementation matches the reference within declared tolerances and produces valid diagnostics.

## Phase 3 — 3D visualization

**Indicative duration:** 2–4 weeks

### Work

- Create Unreal project and C++ bridge.
- Import terrain tiles.
- Render depth fields as GPU textures.
- Add vector/streamline overlays.
- Add a timeline and numeric inspector.

### Deliverables

- Interactive 3D hydraulic visualization.

### Exit criteria

A user can run a simulation and inspect corresponding time-sampled fields in Unreal.

## Phase 4 — Reality reconstruction

**Indicative duration:** 3–5 weeks

### Work

- Implement image/video ingestion.
- Run COLMAP reconstruction.
- Produce a visual reconstruction with Gaussian splatting.
- Register it to a geographic reference.
- Import a DEM/DTM and vector data.

### Deliverables

- One real-world scene with source and reconstruction diagnostics.

### Exit criteria

Registration residuals and source provenance are reported.

## Phase 5 — Geometry compiler

**Indicative duration:** 3–4 weeks

### Work

- Generate physical terrain grids.
- Extract/ingest building footprints.
- Build simplified obstacles.
- Compile road and drainage graph features.
- Create entity IDs and semantic metadata.
- Validate coordinate transforms.

### Deliverables

- Simulation-ready world revision.

### Exit criteria

Every simulation input maps to a documented source or explicit assumption.

## Phase 6 — More realistic hydrology

**Indicative duration:** 4–6 weeks

### Work

- Spatially varying rainfall.
- Infiltration model.
- Drainage source/sink representation.
- Improved boundary conditions.
- Roughness zones.
- Calibration and validation cases.

### Deliverables

- More complete urban surface-water model.

### Exit criteria

Model behavior is tested against selected reference data and uncertainty is reported.

## Phase 7 — Agents and evacuation

**Indicative duration:** 3–4 weeks

### Work

- Build navigation graph/navmesh.
- Implement A* route planning.
- Add hazard-aware movement costs.
- Add dynamic re-planning.
- Track route and evacuation metrics.

### Deliverables

- Reproducible pedestrian evacuation scenario.

### Exit criteria

Agents obey constraints and route metrics are deterministic within the documented model.

## Phase 8 — Counterfactual engine

**Indicative duration:** 3–4 weeks

### Work

- Snapshot world and simulation configuration.
- Record intervention events.
- Create branches.
- Replay a baseline.
- Compare numerical fields and metrics.

### Deliverables

- Baseline versus intervention experiment workflow.

### Exit criteria

Branches are immutable, traceable, and reproducible.

## Phase 9 — AI and inverse design

**Indicative duration:** 3–5 weeks

### Work

- Define command schemas.
- Build entity/region resolution.
- Add validation and approval gates.
- Add run creation and result retrieval.
- Add report generation from measured metrics.
- Add basic parameter optimization.

### Deliverables

- Natural-language experiment control.
- Optimization demonstration.

### Exit criteria

AI cannot bypass validation and all reported numeric results are traceable to run artifacts.

## Phase 10 — Hardening and release

**Indicative duration:** 4–6 weeks

### Work

- End-to-end tests.
- Performance profiling.
- Failure recovery.
- Documentation and tutorials.
- Demo dataset preparation.
- Reproducibility package.
- Video and technical report.

### Deliverables

- Public portfolio release.
- Reproducible demo.
- Architecture and validation documentation.

### Exit criteria

A reviewer can clone the project, run the synthetic demo, inspect a real study-area project, reproduce a branch, and understand the model's limitations.

---

# 22. Definition of done

A subsystem is not complete merely because it runs once.

| Subsystem | Minimum acceptance criteria |
|---|---|
| Capture | Inputs are hashed, inventoried, and traceable |
| Reconstruction | Camera/registration diagnostics are available |
| Semantic layer | Classes, model version, review status, and confidence metadata exist |
| Geometry compiler | Valid coordinate transform and simulation-ready outputs |
| World model | Stable IDs, schema version, and revisions |
| Hydrology | Numerical tests, mass budget, timestep diagnostics, documented limitations |
| GPU backend | CPU/GPU comparison within declared tolerance |
| Unreal bridge | Correct units, transforms, and time synchronization |
| Agents | Valid routes, explicit behavior assumptions, reproducible metrics |
| Experiment engine | Immutable branches and recorded interventions |
| AI gateway | Typed commands, validation, approvals, execution logs |
| Optimizer | Explicit objective, constraints, and reproducible candidate evaluation |
| Release | Clean setup, tests, demo, docs, and known-issues list |

## Required project-level metrics

- Reconstruction registration error.
- Terrain resolution and vertical-data provenance.
- Hydraulic mass-budget residual.
- Solver numerical error on reference cases.
- CPU/GPU discrepancy.
- Simulation runtime and memory use.
- Agent route validity.
- Experiment replay consistency.
- Percentage of scene properties marked measured, inferred, assumed, or unknown.

---

# 23. Risks and mitigations

| Risk | Why it matters | Mitigation |
|---|---|---|
| Scope explosion | Too many systems prevent a finished vertical slice | Keep one study area and one flagship domain until the full workflow works |
| Inaccurate terrain | Hydraulic results are highly sensitive to elevation and drainage geometry | Use suitable survey/DEM data, record vertical datum, and quantify uncertainty |
| Visual reconstruction mistaken for survey | Photorealism can create false confidence | Separate visual and physical geometry and display provenance |
| Numerically unstable solver | Attractive outputs may be physically wrong | Reference cases, lake-at-rest tests, positivity and mass diagnostics |
| GPU mismatch | Floating-point and kernel differences can alter results | CPU reference, parity tests, tolerances, reproducibility records |
| Coordinate-system bugs | Small transform errors can misalign every system | One transform library, explicit conventions, known-point tests |
| Data volume | Time histories and point clouds can exhaust storage/VRAM | Tiling, chunked storage, selective output sampling, manifests |
| AI hallucination | Generated summaries may invent conclusions | Ground summaries in structured metrics and provenance |
| Overengineering services | Infrastructure consumes time before core functionality | Start modular, split only when justified |
| Weak validation | The project may look finished without trustworthy results | Publish limitations and validate against reference/observed cases |
| Hardware incompatibility | GPU dependencies may not match installed driver | Confirm compatibility before pinning environments |
| Dataset licensing/privacy | Captured scenes may expose people or private property | Use permitted datasets, redact sensitive details, document licenses |

---

# 24. Security, provenance, and responsible use

## 24.1 Data rights

Only use data that you have permission to process and redistribute. Record dataset license, attribution requirements, collection date, source, and restrictions. For public demonstrations, prefer open datasets or locations for which capture and publication are appropriate.

## 24.2 Privacy

If imagery contains identifiable people, vehicle plates, private interiors, or sensitive infrastructure:

- Avoid collecting unnecessary personal data.
- Blur or remove identifiers before public release.
- Restrict raw capture access.
- Document retention and deletion practices.
- Do not expose private coordinates or metadata unintentionally.

## 24.3 Safety and scope of claims

LUCID's early outputs are research and visualization results. Do not present them as certified flood warnings, evacuation instructions, construction designs, or emergency-response recommendations. Any real operational use would require qualified domain review, appropriate data, calibration, validation, and regulatory acceptance.

## 24.4 Model transparency

Every visualization/report should distinguish:

- Measured input.
- Survey-derived input.
- Reconstructed estimate.
- Model assumption.
- Simulated output.
- Human-edited value.

A user should be able to select an object or metric and inspect its provenance.

---

# 25. Portfolio and demo strategy

The portfolio story should emphasize engineering depth and reproducibility, not only visual polish.

## 25.1 Public artifacts

Create:

1. A concise landing page with the project thesis.
2. A 2–4 minute demo video.
3. A technical architecture diagram.
4. A repository with runnable synthetic examples.
5. A numerical validation report.
6. CPU/GPU benchmark results with hardware details.
7. A sample real-world scene with provenance and licensing.
8. A sample baseline/intervention comparison.
9. An experiment manifest that another person can reproduce.
10. A limitations and known-issues document.

## 25.2 Suggested video structure

- 0:00 — Show the reconstructed environment.
- 0:20 — Inspect semantic and physical layers.
- 0:45 — Configure and run a storm.
- 1:15 — Show water depth and flow evolution.
- 1:45 — Inspect affected roads and pedestrian routes.
- 2:10 — Create an intervention branch.
- 2:30 — Compare baseline and intervention.
- 2:50 — Show numerical metrics, provenance, and experiment manifest.

## 25.3 What makes it portfolio-defining

A reviewer should be able to see that the project includes:

- A real computer-vision pipeline.
- A custom simulation implementation.
- GPU compute and benchmarks.
- 3D rendering integration.
- Coordinate-system and geospatial engineering.
- Versioned data models.
- Numerical validation.
- Reproducible experiments.
- A controlled AI interface.
- Honest technical limitations.

---

# 26. Immediate next sprint

Do not begin by implementing the entire architecture. The next sprint should improve the working solver and make it a stable foundation.

## Sprint objective

> Convert the existing educational flood demo into a more rigorously tested, reproducible numerical reference package with explicit configuration and diagnostics.

## Task breakdown

### Task 1 — Inventory the environment

- Record OS, Python version, CPU, RAM, GPU, VRAM, driver, and disk space.
- Save the output in `docs/architecture/hardware-matrix.md`.

### Task 2 — Freeze the current baseline

- Run the existing unit tests.
- Run the default demo.
- Save the configuration and output metadata.
- Tag the starter state as `baseline-0.1.0` in Git.

### Task 3 — Define solver result types

Create a typed result object with:

- Final depth.
- Final momentum fields.
- Velocity fields.
- Sampled history.
- Time-step statistics.
- Water budget terms.
- Numerical warnings.

### Task 4 — Separate solver components

Refactor the solver into independently testable functions:

- Primitive-variable conversion.
- Physical flux calculation.
- Numerical flux calculation.
- Boundary-condition handling.
- Bed-source treatment.
- Friction source.
- Rainfall source.
- Timestep estimator.
- Conservative update.
- Diagnostics.

### Task 5 — Add reference tests

Implement:

- Flat bed and constant still water.
- Closed-domain rainfall water budget.
- No-rain closed-domain conservation.
- Invalid input rejection.
- Non-finite state rejection.
- Lake-at-rest test (record baseline failure if the current scheme does not pass).

### Task 6 — Add experiment manifests

Each run should write a JSON manifest with:

- Run ID.
- Timestamp.
- Git commit.
- Solver version.
- Grid dimensions and cell sizes.
- Duration and rainfall forcing.
- Initial condition description.
- Boundary condition.
- Random seed if used.
- Diagnostic summary.
- Output file hashes.

### Task 7 — Create the next numerical design note

Write `docs/numerical_methods/wetting-drying-and-well-balanced-scheme.md` explaining the selected method, references, tests, and known limitations before implementing it.

## Sprint exit criteria

- Clean environment setup succeeds.
- Tests pass or known baseline failures are explicitly recorded.
- Same configuration produces consistent results within a documented tolerance.
- Run manifest is generated.
- No solver limitation is hidden by a visualization or by automatic clipping.

---

# 27. Contribution and engineering workflow

## 27.1 Branching

Suggested branches:

- `main`: stable and tested.
- `dev`: integration branch if needed.
- `feature/<name>`: focused feature branch.
- `fix/<name>`: targeted bug fix.

## 27.2 Pull request checklist

Every non-trivial change should answer:

- What behavior changes?
- Which subsystem owns the change?
- Does the schema or API change?
- Are units and coordinate frames explicit?
- What tests were added or updated?
- Does the numerical result change? If so, why?
- Were reference benchmarks rerun?
- Are data provenance and limitations updated?
- Does the change affect reproducibility?

## 27.3 Architecture decision records

Use short ADRs in `docs/architecture/decisions/` for decisions that are costly to reverse:

- Coordinate-frame strategy.
- Scene interchange policy.
- Solver discretization.
- GPU backend.
- Field storage format.
- Experiment branching model.
- Unreal communication bridge.

Each ADR should include context, options, decision, consequences, and date.

## 27.4 Coding standards

- Use type hints in Python.
- Separate numerical kernels from I/O and rendering.
- Keep functions small enough to test.
- Avoid implicit unit conversions.
- Use explicit names with units.
- Add docstrings for public APIs.
- Use structured logging instead of print statements in services.
- Do not silently swallow numerical warnings.
- Keep generated data outside source control unless it is a small, licensed fixture.

---

# 28. Glossary

| Term | Meaning |
|---|---|
| DEM | Digital Elevation Model; a raster representation of elevation, with meaning depending on how it was generated |
| DTM | Digital Terrain Model; bare-earth terrain representation |
| DSM | Digital Surface Model; surface including buildings/vegetation or other objects |
| SfM | Structure from Motion; camera and sparse geometry estimation from overlapping images |
| MVS | Multi-View Stereo; dense geometry/depth estimation from multiple views |
| Gaussian Splatting | Explicit 3D Gaussian representation used for fast novel-view rendering |
| SDF | Signed Distance Field; a spatial field encoding distance to a surface, often with sign |
| ENU | East-North-Up local coordinate frame |
| CRS | Coordinate Reference System |
| Finite volume | Numerical method that evolves conserved quantities through fluxes across cell faces |
| Rusanov flux | Local Lax–Friedrichs approximate Riemann flux |
| CFL | Courant–Friedrichs–Lewy stability restriction on numerical timestep |
| Shallow-water equations | Depth-averaged free-surface flow equations used when horizontal scales dominate vertical scales |
| Well-balanced scheme | A discretization that preserves selected steady states, such as lake-at-rest over variable bed elevation |
| Wetting/drying | Numerical treatment of moving wet/dry boundaries |
| Counterfactual | An alternative simulated scenario based on a changed input or intervention |
| Provenance | Record of where data came from and how it was transformed |
| OpenUSD | Open Universal Scene Description, a framework and file format for describing and composing 3D scenes |
| 3D Tiles | Specification for streaming large 3D geospatial datasets |

---

# 29. Primary references

These are starting points for implementation and further reading. Verify current versions, APIs, and compatibility before pinning dependencies.

## GPU and simulation

- [NVIDIA Warp documentation](https://nvidia.github.io/warp/) — GPU-accelerated simulation, geometry processing, and kernels.
- [NVIDIA Warp GitHub repository](https://github.com/NVIDIA/warp) — source, examples, releases, and issue tracking.

## Reconstruction and computer vision

- [COLMAP documentation](https://colmap.github.io/) — structure-from-motion and multi-view stereo.
- [Nerfstudio documentation](https://docs.nerf.studio/) — neural rendering and scene reconstruction workflows.
- [Nerfstudio Splatfacto documentation](https://docs.nerf.studio/nerfology/methods/splat.html) — Gaussian-splat method and workflow.

## Scene and geospatial infrastructure

- [OpenUSD documentation](https://openusd.org/release/intro.html) — scene description, composition, and interchange.
- [Cesium 3D Tiles documentation](https://cesium.com/learn/3d-tiles/) — streaming massive heterogeneous 3D geospatial content.
- [PostGIS documentation](https://postgis.net/documentation/) — spatial data types, indexing, and queries.

## Rendering and application

- [Unreal Engine C++ documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/programming-with-cplusplus-in-unreal-engine)
- [Unreal Engine graphics programming overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/graphics-programming-overview-for-unreal-engine)
- [FastAPI documentation](https://fastapi.tiangolo.com/)
- [Protocol Buffers documentation](https://protobuf.dev/)

## Numerical methods and hydraulic context

- [Clawpack documentation](https://www.clawpack.org/) — finite-volume methods and conservation-law solvers.
- [HEC-RAS documentation](https://www.hec.usace.army.mil/software/hec-ras/documentation.aspx) — established hydraulic modelling references and manuals.
- [The shallow-water equations overview](https://en.wikipedia.org/wiki/Shallow_water_equations) — introductory reference only; use textbooks and specialist references for numerical method design.

---

# Appendix A: Example experiment manifest

```json
{
  "manifest_schema_version": "1.0.0",
  "project_id": "lucid_demo_project",
  "run_id": "run_baseline_001",
  "created_utc": "2026-01-01T00:00:00Z",
  "source": {
    "git_commit": "<commit-hash>",
    "application_version": "0.1.0",
    "solver_version": "0.1.0"
  },
  "world": {
    "world_revision_id": "synthetic_world_v001",
    "coordinate_frame": "local_cartesian_m",
    "terrain_asset": "terrain.npy",
    "terrain_sha256": "<sha256>"
  },
  "solver": {
    "model": "2d_depth_averaged_shallow_water",
    "spatial_scheme": "rusanov_first_order",
    "time_integrator": "documented_integrator_name",
    "boundary_condition": "reflective_closed",
    "grid": {
      "nx": 128,
      "ny": 128,
      "dx_m": 5.0,
      "dy_m": 5.0
    },
    "duration_s": 900.0,
    "rainfall_mm_hour": 60.0,
    "initial_depth_m": 0.005,
    "random_seed": 42
  },
  "diagnostics": {
    "steps": null,
    "minimum_depth_m": null,
    "maximum_depth_m": null,
    "mass_budget_residual_m3": null,
    "warnings": []
  },
  "outputs": {
    "depth_npz": "outputs/flood_demo.npz",
    "depth_png": "outputs/flood_depth.png"
  },
  "limitations": [
    "educational reference prototype",
    "temporary initial wetting film",
    "no infiltration or drainage network",
    "not calibrated to measured flood data"
  ]
}
```

The date above is an example value. A real manifest must use the actual run timestamp and computed diagnostics.

---

# Appendix B: Example typed intervention commands

## Add a simplified drainage channel

```json
{
  "command_version": "1.0.0",
  "operation": "add_drainage_channel",
  "target_world_revision": "revision_001",
  "target_branch": "drainage_option_a",
  "geometry": {
    "coordinate_frame": "study_area_enu",
    "centerline_entity_id": "drain_alignment_001"
  },
  "parameters": {
    "width_m": 2.0,
    "bed_depth_m": 1.0,
    "roughness_n": 0.025
  },
  "metadata": {
    "values_are_assumptions": true,
    "requires_hydraulic_review": true
  }
}
```

## Close a road segment for evacuation analysis

```json
{
  "command_version": "1.0.0",
  "operation": "set_road_accessibility",
  "target_world_revision": "revision_001",
  "target_branch": "road_closure_option_b",
  "entity_id": "road_segment_0042",
  "parameters": {
    "accessible": false,
    "reason": "scenario_intervention"
  }
}
```

## Run a baseline rainfall event

```json
{
  "command_version": "1.0.0",
  "operation": "run_flood_experiment",
  "target_world_revision": "revision_001",
  "target_branch": "baseline",
  "forcing": {
    "type": "uniform_rainfall",
    "intensity_mm_hour": 60.0,
    "duration_s": 900.0
  },
  "solver_config_id": "shallow_water_reference_v1",
  "random_seed": 42
}
```

All dimensions and parameter values are examples. The command validator must check physical and numerical constraints before execution.

---

# Appendix C: Release checklist

## Engineering

- [ ] Clean clone installs from documented instructions.
- [ ] Unit tests pass.
- [ ] Numerical reference tests pass or known failures are documented.
- [ ] GPU smoke test passes on the documented hardware matrix.
- [ ] CPU/GPU comparison report exists.
- [ ] Coordinate transform tests pass.
- [ ] Schema migrations are tested.
- [ ] Experiment manifest is created for every run.
- [ ] Known issues are documented.

## Data

- [ ] Dataset license and attribution are documented.
- [ ] Input hashes are stored.
- [ ] Coordinate reference and vertical datum are documented.
- [ ] Measured, inferred, assumed, and unknown attributes are distinguishable.
- [ ] Sensitive imagery has been reviewed and redacted as required.

## Simulation

- [ ] Water budget terms are reported.
- [ ] Numerical diagnostics are visible.
- [ ] Wetting/drying limitations are disclosed.
- [ ] Validation cases and results are published.
- [ ] Model assumptions are listed.
- [ ] Output metrics have formal definitions and units.

## Experience

- [ ] The 3D scene loads reliably.
- [ ] Terrain and water overlays use the correct coordinate transform.
- [ ] Legends and units are visible.
- [ ] Timeline matches simulation time.
- [ ] Scenario branches can be compared.
- [ ] AI commands are previewed and validated.
- [ ] AI summaries reference actual run metrics.

## Portfolio

- [ ] Demo video is recorded.
- [ ] Architecture diagram is published.
- [ ] Technical report is published.
- [ ] Benchmark hardware is stated.
- [ ] Reproduction instructions are tested by someone other than the author if possible.
- [ ] Limitations and future work are clearly stated.

---

## Final direction

Build LUCID as a sequence of increasingly complete vertical slices. The first milestone is not a planet-sized digital twin or an autonomous city. It is a carefully tested numerical flood kernel. The second is a 3D viewport that displays its fields. The third is a real-world scene whose geometry and physical assumptions can be inspected. The fourth is a baseline-versus-intervention experiment that another engineer can reproduce.

If those four pieces work together, LUCID will already be a substantial engineering achievement. Reconstruction, agents, inverse design, and AI then extend a sound foundation rather than disguising an unfinished one.
