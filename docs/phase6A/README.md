# Phase 6A · Pedestrian preview

Use **M → 1** to enter Lantern Arcade in East Market. Four people walk along the two covered passages. **M → 4** opens on Lantern Quay with another four on the promenade. Press **T** to change the weather. Three outdoor walkers carry umbrellas.

## Models and motion

[Pedestrians.cpp](../../unreal/Source/LUCID/Pedestrians.cpp) builds original figures in centimetres using Unreal procedural meshes. Each outfit is a Look in Wardrobe. Stage coordinates set the starting point, heading, route length, pace, initial distance and rain gear. Coordinates follow the same north/east convention as the road network.

The body uses local joint transforms with tapered garment sections. Knees are solved from the ankle and hip positions. Stride phase follows distance travelled, and arm swing and head movement blend down as the walker stops. Umbrella opening follows rain intensity. The material is M_prop with linear vertex colours and roughness/metalness in UV1 and a small indirect fill term in UV2. The secondary translucent mesh section uses [M_Contact](../../unreal/Content/Pedestrians/M_Contact.uasset) to soften the shadow at each foot. [people_finish.py](../../unreal/Tools/people_finish.py) builds this material in the UE Python editor.

The close model uses detailed footwear, faces, garment trim and umbrella stays. The reduced model starts at 12 m on approach and 13 m on departure to avoid switching repeatedly at the boundary. Pose update targets are 60, 20 and 9 Hz, with the last band starting at 35 m. Beyond 60 m each preview walker is hidden and suspended.

## Scope

The short routes are confined to the two preview sites. Do not treat these markers as pedestrian navigation data. Before enabling street crossings in 6B, use the group crossing API described in [Phase 5B](../phase5B/README.md). Keep collision, route choice, traffic coordination and passengers in 6B.

Use `LUCID_CROWD_REVIEW=1 ./unreal.sh --preview` for a short offscreen review. Images go to unreal/Saved/Screenshots/LinuxEditor/Cast0.png through Cast3.png. The pre-edit source archive is build/ue/pre-6A/code.tar.

The 28 December Unreal build and review loaded eight walkers. Four views were inspected at the arcade and quay. No frame-rate benchmark was run. These are simplified procedural figures with rigid joint bindings, fixed walking strips and a player proximity pause. They have no physical blocking volumes or general crowd avoidance yet.
