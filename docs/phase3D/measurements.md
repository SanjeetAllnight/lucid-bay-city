# District and courtyard benchmark

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 20 MiB and peaked at 1286 MiB. Peak temperature was 80.3 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.20 | 15.64 | 16.30 | 0 | 4621 |
| East Market | air | 100.0 | 78.99 | 13.54 | 14.14 | 0 | 4646 |
| North Heights | walk | 100.0 | 96.60 | 11.52 | 13.05 | 0 | 4644 |
| North Heights | air | 100.0 | 91.53 | 12.11 | 16.44 | 0 | 4647 |
| Foundry East | walk | 100.0 | 104.44 | 10.64 | 12.38 | 0 | 4649 |
| Foundry East | air | 100.0 | 77.78 | 13.72 | 28.50 | 0 | 4651 |
| Southbank | walk | 100.0 | 105.68 | 10.33 | 11.47 | 0 | 4651 |
| Southbank | air | 100.0 | 86.82 | 12.48 | 14.37 | 0 | 4651 |
| West End | walk | 100.0 | 107.17 | 10.37 | 10.86 | 0 | 4651 |
| West End | air | 100.0 | 83.96 | 13.17 | 22.27 | 0 | 4651 |
| Alder Court | walk | 100.0 | 87.14 | 12.46 | 13.70 | 0 | 4651 |
| Alder Court | air | 100.0 | 83.66 | 12.61 | 13.09 | 0 | 4651 |
| Exchange Square | walk | 100.0 | 85.84 | 12.61 | 18.96 | 0 | 4651 |
| Exchange Square | air | 100.0 | 81.55 | 12.97 | 14.01 | 0 | 4653 |
| Freight Yard | walk | 100.0 | 97.56 | 10.93 | 13.21 | 0 | 4653 |
| Freight Yard | air | 100.0 | 72.10 | 14.59 | 18.34 | 0 | 4653 |
| Willow Green | walk | 100.0 | 96.70 | 10.93 | 12.65 | 0 | 4653 |
| Willow Green | air | 100.0 | 76.11 | 14.12 | 14.94 | 0 | 4653 |
| Lantern Quay | walk | 100.0 | 101.59 | 10.23 | 22.88 | 0 | 4653 |
| Lantern Quay | air | 100.0 | 86.11 | 12.09 | 13.93 | 0 | 4653 |

## Adaptive

GPU memory started at 20 MiB and peaked at 1211 MiB. Peak temperature was 83.7 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.00 | 15.79 | 20.47 | 0 | 4656 |
| East Market | air | 100.0 | 78.01 | 13.64 | 15.14 | 0 | 4666 |
| North Heights | walk | 100.0 | 95.16 | 11.54 | 11.94 | 0 | 4693 |
| North Heights | air | 100.0 | 90.37 | 11.71 | 12.27 | 0 | 4703 |
| Foundry East | walk | 100.0 | 103.53 | 10.47 | 11.16 | 0 | 4709 |
| Foundry East | air | 100.0 | 76.54 | 14.00 | 29.71 | 0 | 4709 |
| Southbank | walk | 100.0 | 103.07 | 10.64 | 12.27 | 0 | 4707 |
| Southbank | air | 100.0 | 84.62 | 12.79 | 14.61 | 0 | 4707 |
| West End | walk | 100.0 | 105.58 | 10.32 | 11.39 | 0 | 4707 |
| West End | air | 100.0 | 82.38 | 13.20 | 21.91 | 0 | 4708 |
| Alder Court | walk | 100.0 | 83.83 | 13.35 | 21.74 | 0 | 4708 |
| Alder Court | air | 100.0 | 82.17 | 13.11 | 15.35 | 0 | 4706 |
| Exchange Square | walk | 100.0 | 84.07 | 13.07 | 14.49 | 0 | 4706 |
| Exchange Square | air | 100.0 | 80.33 | 13.53 | 16.39 | 0 | 4706 |
| Freight Yard | walk | 100.0 | 94.39 | 12.11 | 14.08 | 0 | 4706 |
| Freight Yard | air | 100.0 | 70.47 | 15.57 | 19.38 | 0 | 4706 |
| Willow Green | walk | 100.0 | 94.47 | 11.74 | 13.75 | 0 | 4706 |
| Willow Green | air | 100.0 | 74.98 | 14.39 | 15.02 | 0 | 4708 |
| Lantern Quay | walk | 100.0 | 98.14 | 11.23 | 25.94 | 0 | 4705 |
| Lantern Quay | air | 100.0 | 84.64 | 12.60 | 12.98 | 0 | 4705 |

