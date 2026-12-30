# Bay City surveyor

The playable walker has a dedicated skeletal mesh in `/Game/Pedestrians`. The Blender scene and the FBX use centimetres. Every joint is parented to a common root so the existing game can drive component-space poses. The near mesh keeps the cap ribs, glasses, backpack webbing, boot laces and raised stitching. The two lower levels use Unreal's skeletal reduction.

## Source and credit

The head and hand topology starts with the MakeHuman hm08 base and three adult male shape targets, released under [CC0 by MakeHuman](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/LICENSE.md). The original asset headers credit Data Collection AB, Joel Palmius and Jonas Hauquier. The targets also credit Manuel Bastioni. [Base mesh](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/makehuman/data/3dobjs/base.obj) · [Shape targets](https://github.com/makehumancommunity/makehuman/tree/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/makehuman/data/targets/macrodetails).

The project includes the extracted head and hand in `anatomy.npz`. The clothing, hair, glasses, gear, colour treatment, materials, rig and animation are authored for LUCID. The Blender generator bakes short-range occlusion into the dye data. UV0 holds the weave coordinates, UV1 the red and green channels, and UV2 the blue channel and surface identifier. All three are required.

## Rebuild

Run from the project root with the Unreal editor closed.

- `./blender.sh artwork/Surveyor.blend` opens the editable model. Save hand edits as a separate file before running the generator.
- `./scripts/import_player.sh` runs the Blender generator, replaces the generated Blender scene and intermediate FBX, then saves the Unreal material, skeleton and three mesh levels. The cached anatomy makes this step offline.
- `./scripts/import_player.sh --fbx` imports an existing `build/ue/avatar/SK_Surveyor.fbx`. Keep the root, joint names, rest pivots and one material slot.
- `./scripts/import_player.sh --material` rebuilds just the shader. `./scripts/package_bay.sh` cooks changed assets and updates the Linux game.
- To regenerate the anatomy cache only, run `.venv/bin/python unreal/Tools/Player/anatomy.py`. It fetches any missing source files from the linked revision.

## Runtime

`PlayerRig.inl` applies the pose to a single skinned component. `Pedestrians.cpp` solves the gait and offsets each boot and its soft contact to the local road height. `StreetLOD.h` selects the mesh from projected height with an 8% switching margin at 248 and 152 pixels. The material follows rain intensity. The original procedural body is retained as a fallback for an incomplete asset installation. Pedestrians keep their own four-level policy.

The optional `-PlayerReview` launch flag visits eight views and exits. The log reports the model, triangle counts and active level. Screenshots use the Surveyor prefix. This is an appearance check. Use ordinary unstaged play to assess sustained performance.

## Residents

The 24 street slots and twelve shopkeepers share the CC0 head and hand source described above. The two close tiers use 6,702 / 1,740 head triangles and 1,840 / 500 triangles per hand. The other two tiers retain simplified shapes. Shopkeepers wear individual uniforms. The playable surveyor keeps the separate skeletal asset.

Run `./blender.sh -b --factory-startup --python-exit-code 2 -P unreal/Tools/Player/residents.py` from the project root to rebuild `unreal/Content/Survey/Residents.bin` offline. Stage the Survey folder with the game. The compact file holds the face and one hand per tier in local coordinates. The wardrobe cache mirrors the hand, poses the fingers, varies the features and computes smooth normals when each look is first used. Close walkers blink and shopkeepers acknowledge a conversation. A missing or damaged file falls back to the procedural shapes.

## Turning and boarding

- `PlayerMovement.h` defines step timing and the shared door arc. The movement tick turns the pawn's visual heading in place and leaves the camera under mouse control. `Pedestrians.cpp` holds the supporting boot in world space during turns and the contact portion of a stride.
- `SeatMotion.inl` handles approach, clearance checks, camera and handoff. `BoardingPose.inl` drives the same 14 joints from the car transform. The hand, step, seat and hinge share a reversible phase. No root motion or animation blueprint is required.
- `Tools/access.py` splits the two front doors from each drivable fleet mesh, builds the cabin and emits `AccessDimensions.inl`. Run `./scripts/import_district_fleet.sh` from the project root after body geometry changes, then rebuild the module and cook. The generated meshes live in `/Game/DistrictFleet/Access`. The ordinary mesh and its driver silhouette return after the door closes. No extra components are added to traffic.
