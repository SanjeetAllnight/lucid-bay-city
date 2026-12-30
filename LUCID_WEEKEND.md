# LUCID — The Other Side

**Weekend product brief · A one-minute interactive flood experiment**

> A storm drops the same amount of water on two versions of a landscape. In one, a raised road cuts across the slope. In the other, it was never built. Which side would you want to stand on?

LUCID lets you change one thing about a place and see what else changes with it. For this edition, the whole world fits on a tabletop. You can replay fifteen minutes of rain, remove a road from the landscape’s history, and see the water get shallower on one side **and deeper on the other**.

The finished product is a single, self-contained page you can open locally and hand to someone. It should feel like a small interactive exhibit in a design museum. The landscape is the interface.

## The moment worth building

The storm is over. A long blue pool hugs the uphill edge of a pale road. Two small depth markers sit opposite each other. You press **Remove road**.

The road disappears. The long pool breaks up. The uphill marker falls from **72 mm to 15 mm**. Across the road, the other marker rises from **4 mm to 15 mm**. The clock still reads **15:00**. The amount of water hasn't changed.

Now you have a reason to rewind.

## What you see when it opens

One carefully framed, three-quarter view of a square terrain model on a warm paper background. The cut edges of the land are visible. Fine contours run down the slope into a shallow basin. A narrow raised road crosses the right third of the model, dipping at a low crossing near the middle. Its uphill side holds a ribbon of deep blue water. The two measuring pins straddle the road, clear of the crossing.

The page opens paused at the last frame, with the road present. The first screen is also the best screenshot. No cover page, setup form, or introductory tour.

~~~text
 LUCID    /    THE OTHER SIDE                       About this model

 What if the road had never been built?              60 mm/h  ·  15 min

                                                     RAISED ROAD
                  ╱╲                                 [ Remove road ]
                ╱    ╲
              ╱    │   ╲                             Area ≥ 30 mm deep
            ╱  •   │ •   ╲                           44,875 m²
            ╲  4   │ 72  ╱                           11,700 m² less
              ╲    │   ╱                             without the road
                ╲    ╱
                  ╲╱                                 Water depth · mm
                                                     0   15   30   75   170

 [Replay]  00:00 ────────────────────────────────────────● 15:00
 Synthetic terrain   /   640 × 640 m                6,144 m³ of water
~~~

The diagram shows placement. The actual scene occupies about three quarters of the width. The controls sit directly on the background. On a phone, put the scene first, then the road switch and scrubber within thumb reach. Keep both pins legible and move their values into a paired line under the model if space is tight.

## The whole interaction

| What you do | What happens |
| --- | --- |
| **Remove road** | Switch to the same instant of the storm on uninterrupted ground. The camera and pins stay fixed. The label becomes **Road absent** and the button becomes **Restore road**. A faint dashed trace shows where the road used to be. |
| **Restore road** | Return to the raised-road version at the current time. You can switch as often as you like, including during playback. |
| **Replay** | Start dry at 00:00 in the selected landscape. The full storm takes about 20 seconds to watch. Water first gathers in low ground, then the contrast along the road becomes visible. Playback stops at 15:00. |
| **Pause or scrub** | Stop on any of the 31 observations, spaced 30 simulated seconds apart. Dragging pauses playback. The map, measurements, volume and clock always describe the same instant. |
| **About this model** | Open a short explanation of the experiment, the depth scale and its limits. Closing it returns you to the same view and time. |

**The road switch changes history.** Both storms start on dry ground. Removing the road at 10:00 shows how the first ten minutes would have unfolded without it. It does not demolish a road in flowing water. Use a direct visual cut between matched views so nobody mistakes the switch for water draining away.

The two pins are always visible. Label them **Downhill** and **Uphill**, with depth in millimetres. They measure the same places even when the road is gone. The headline area readout answers a different question about the entire landscape. Under it, use a short comparison such as “11,700 m² less without the road.” When the areas match, say “Same area in both versions.” At the dry start, say “No water yet.”

## Art direction

**An architectural model after rain.** The land should look tangible enough to pick up. Use a fixed orthographic view, shallow relief, a crisp cut edge and one broad, soft shadow. Exaggerate the terrain vertically just enough to read the ridge. Keep downhill to the left and uphill to the right. The low crossing must remain visible.

| Element | Treatment |
| --- | --- |
| Ground | Warm chalk `#F3EFE5`, ivory terrain and fine sandstone contours. Let dry land retain its texture. |
| Water | A translucent pale wash in the shallows, then turquoise `#38B9C5` through cobalt `#1854B6` to ink blue `#102D62`. Use the same scale throughout. Make 30 mm a distinct tick on the legend. |
| Road | A slim graphite strip with a broken ivory centreline. Water can visibly cross the low spot. |
| Controls | Near-black type `#182522`. One vermilion accent `#BC4022` for the road action and timeline handle. No floating control panels. |
| Lettering | A large, quiet sans-serif question. Small monospaced measurements with stable digit widths. Use thin leaders to connect the labels to the ground. |
| Motion | Let the changing water carry the scene. Keep the camera still. No looping camera tour, rain particles, artificial waves or auto-play. |

Use readable numbers and explicit state labels alongside colour. The road button, playback, timeline and explanation work by keyboard and touch. With reduced motion enabled, changes between observations are immediate.

## The story in the numbers

These figures come from the two existing LUCID runs. They give the exhibit a specific story and a way to check that the finished visuals tell it faithfully.

| At 15:00 | Raised road | Road absent |
| --- | ---: | ---: |
| Water on the landscape | 6,144 m³ | 6,144 m³ |
| Area under at least 30 mm of water | 44,875 m² | 33,175 m² |
| Uphill pin | 72 mm | 15 mm |
| Downhill pin | 4 mm | 15 mm |
| Deepest point anywhere | 169 mm | 169 mm |

The shared maximum rounds to the same value in both worlds. It hides what happened beside the road. **That is why the exhibit leads with two local measurements and the area covered.**

The pins sit on a line 102.5 m north of the model centre. The downhill pin is 62.5 m east of centre and the uphill pin is 107.5 m east. Readouts round to whole millimetres. The area uses unrounded depths. The observations are from [the raised-road run](outputs/flood_demo.npz) and [the run without the road](outputs/without-road/flood_demo.npz).

### Copy for “About this model”

> We gave two versions of the same 640 m square landscape 15 minutes of rain at 60 mm per hour. That's 15 mm of rain in total. The only change is a raised road with a low crossing.
>
> Each square of ground measures 5 m across. Water can move between squares, but it can't leave the outer edges, soak into the soil or enter drains. Water can therefore pile up along the edges. The terrain height is exaggerated for visibility. The colours show simulated water depth.
>
> We chose 30 mm to make the two footprints easy to compare. It has no safety meaning. This is an invented landscape and an illustrative experiment. It cannot predict flooding at a real address.

## What fits in the weekend

**One place. One storm. One decision.** The two recorded simulations are the entire experience. Everything works offline. A visitor can understand the effect without reading the explanation, and a curious visitor can replay it at their own pace.

The fixed viewpoint is deliberate. It keeps the exact same patch of ground under your eye when the road changes. There is no free camera, city browser, terrain editor, live weather, custom rainfall, AI assistant, evacuation model, account system or installation step for the viewer.

If time gets tight, simplify the relief into a beautifully shaded oblique map. Keep the matched views, paired pins, replay and live area comparison. Those four things tell the story.

**The finish line** is a stranger opening the page, switching the road off and back on, rewinding the storm and explaining in their own words why less water uphill can mean more water downhill. They should be able to do that in under a minute.
