# District and courtyard benchmark

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 20 MiB and peaked at 1300 MiB. Peak temperature was 85.5 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.26 | 15.53 | 18.96 | 0 | 4693 |
| East Market | air | 100.0 | 78.34 | 13.51 | 14.35 | 0 | 4696 |
| North Heights | walk | 100.0 | 96.13 | 11.69 | 15.38 | 0 | 4705 |
| North Heights | air | 100.0 | 91.09 | 11.66 | 12.33 | 0 | 4708 |
| Foundry East | walk | 100.0 | 102.68 | 10.60 | 18.68 | 0 | 4730 |
| Foundry East | air | 100.0 | 77.64 | 13.77 | 26.72 | 0 | 4734 |
| Southbank | walk | 100.0 | 104.88 | 10.24 | 10.83 | 0 | 4734 |
| Southbank | air | 100.0 | 86.43 | 12.46 | 13.08 | 0 | 4734 |
| West End | walk | 100.0 | 106.47 | 10.17 | 10.94 | 0 | 4734 |
| West End | air | 100.0 | 83.70 | 12.92 | 14.58 | 0 | 4734 |
| Alder Court | walk | 100.0 | 85.86 | 12.59 | 13.05 | 0 | 4734 |
| Alder Court | air | 100.0 | 82.71 | 12.83 | 13.16 | 0 | 4733 |
| Exchange Square | walk | 100.0 | 85.40 | 12.66 | 13.56 | 0 | 4732 |
| Exchange Square | air | 100.0 | 80.81 | 13.19 | 14.21 | 0 | 4732 |
| Freight Yard | walk | 100.0 | 95.85 | 11.26 | 11.92 | 0 | 4732 |
| Freight Yard | air | 100.0 | 71.42 | 14.79 | 15.78 | 0 | 4734 |
| Willow Green | walk | 100.0 | 94.77 | 11.58 | 12.21 | 0 | 4734 |
| Willow Green | air | 100.0 | 75.01 | 14.51 | 14.74 | 0 | 4735 |
| Lantern Quay | walk | 100.0 | 98.11 | 11.29 | 34.46 | 1 | 4734 |
| Lantern Quay | air | 100.0 | 85.08 | 12.59 | 13.94 | 0 | 4735 |
| Lantern Arcade | walk | 100.0 | 84.44 | 12.74 | 13.06 | 0 | 4735 |
| Lantern Arcade | air | 100.0 | 96.61 | 11.41 | 11.96 | 0 | 4735 |

## Adaptive

GPU memory started at 20 MiB and peaked at 1235 MiB. Peak temperature was 86.5 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.32 | 15.52 | 17.04 | 0 | 4709 |
| East Market | air | 100.0 | 78.79 | 13.36 | 13.85 | 0 | 4707 |
| North Heights | walk | 100.0 | 96.07 | 11.20 | 12.16 | 0 | 4735 |
| North Heights | air | 100.0 | 90.21 | 12.02 | 15.28 | 0 | 4743 |
| Foundry East | walk | 100.0 | 102.98 | 10.59 | 11.66 | 0 | 4743 |
| Foundry East | air | 100.0 | 76.52 | 13.97 | 29.75 | 0 | 4744 |
| Southbank | walk | 100.0 | 103.12 | 10.39 | 14.97 | 0 | 4744 |
| Southbank | air | 100.0 | 85.87 | 12.32 | 13.77 | 0 | 4744 |
| West End | walk | 100.0 | 106.61 | 10.02 | 14.93 | 0 | 4744 |
| West End | air | 100.0 | 83.49 | 12.86 | 13.24 | 0 | 4744 |
| Alder Court | walk | 100.0 | 86.29 | 12.27 | 12.65 | 0 | 4744 |
| Alder Court | air | 100.0 | 83.02 | 12.52 | 12.93 | 0 | 4744 |
| Exchange Square | walk | 100.0 | 85.68 | 12.27 | 12.80 | 0 | 4743 |
| Exchange Square | air | 100.0 | 80.83 | 13.04 | 13.70 | 0 | 4742 |
| Freight Yard | walk | 100.0 | 96.48 | 11.10 | 11.59 | 0 | 4742 |
| Freight Yard | air | 100.0 | 71.40 | 14.68 | 15.07 | 0 | 4743 |
| Willow Green | walk | 100.0 | 92.26 | 13.82 | 22.43 | 0 | 4743 |
| Willow Green | air | 100.0 | 75.31 | 14.21 | 14.71 | 0 | 4743 |
| Lantern Quay | walk | 100.0 | 99.59 | 10.74 | 24.46 | 0 | 4743 |
| Lantern Quay | air | 100.0 | 85.11 | 12.33 | 12.67 | 0 | 4743 |
| Lantern Arcade | walk | 100.0 | 84.72 | 12.42 | 13.12 | 0 | 4743 |
| Lantern Arcade | air | 100.0 | 96.90 | 11.30 | 11.80 | 0 | 4743 |

Guardrail misses include fixed Lantern Quay walk.
