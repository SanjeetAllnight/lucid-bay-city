# District and courtyard benchmark

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 19 MiB and peaked at 1227 MiB. Peak temperature was 80.5 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.05 | 15.60 | 17.12 | 0 | 4437 |
| East Market | air | 100.0 | 78.24 | 13.73 | 18.69 | 0 | 4449 |
| North Heights | walk | 100.0 | 96.24 | 11.14 | 12.63 | 0 | 4459 |
| North Heights | air | 100.0 | 91.14 | 11.60 | 16.86 | 0 | 4454 |
| Foundry East | walk | 100.0 | 104.29 | 10.38 | 14.18 | 0 | 4455 |
| Foundry East | air | 100.0 | 76.85 | 14.32 | 29.64 | 0 | 4459 |
| Southbank | walk | 100.0 | 113.38 | 9.56 | 13.14 | 0 | 4459 |
| Southbank | air | 100.0 | 94.06 | 11.83 | 12.25 | 0 | 4459 |
| West End | walk | 100.0 | 106.23 | 10.10 | 11.51 | 0 | 4459 |
| West End | air | 100.0 | 83.54 | 12.87 | 13.41 | 0 | 4459 |
| Alder Court | walk | 100.0 | 85.76 | 12.88 | 15.79 | 0 | 4460 |
| Alder Court | air | 100.0 | 81.99 | 13.52 | 18.90 | 0 | 4460 |
| Exchange Square | walk | 100.0 | 84.70 | 12.82 | 14.87 | 0 | 4460 |
| Exchange Square | air | 100.0 | 79.38 | 14.55 | 17.92 | 0 | 4460 |
| Freight Yard | walk | 100.0 | 95.41 | 11.78 | 14.91 | 0 | 4460 |
| Freight Yard | air | 100.0 | 71.03 | 14.97 | 16.35 | 0 | 4460 |
| Willow Green | walk | 100.0 | 93.85 | 11.76 | 12.62 | 0 | 4462 |
| Willow Green | air | 100.0 | 74.29 | 14.88 | 16.11 | 0 | 4462 |

## Adaptive

GPU memory started at 19 MiB and peaked at 1138 MiB. Peak temperature was 82.8 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.80 | 15.22 | 17.26 | 0 | 4442 |
| East Market | air | 100.0 | 78.58 | 13.72 | 14.73 | 0 | 4451 |
| North Heights | walk | 100.0 | 96.37 | 11.29 | 12.75 | 0 | 4487 |
| North Heights | air | 100.0 | 91.28 | 11.78 | 12.36 | 0 | 4489 |
| Foundry East | walk | 100.0 | 104.48 | 10.54 | 11.37 | 0 | 4480 |
| Foundry East | air | 100.0 | 77.34 | 14.34 | 25.96 | 0 | 4481 |
| Southbank | walk | 100.0 | 113.77 | 9.82 | 10.58 | 0 | 4481 |
| Southbank | air | 100.0 | 94.93 | 11.59 | 12.07 | 0 | 4481 |
| West End | walk | 100.0 | 106.25 | 10.53 | 14.13 | 0 | 4481 |
| West End | air | 100.0 | 83.87 | 13.00 | 13.75 | 0 | 4481 |
| Alder Court | walk | 100.0 | 85.75 | 12.78 | 14.43 | 0 | 4478 |
| Alder Court | air | 100.0 | 82.71 | 13.30 | 15.77 | 0 | 4478 |
| Exchange Square | walk | 100.0 | 85.04 | 12.96 | 13.93 | 0 | 4477 |
| Exchange Square | air | 100.0 | 80.57 | 13.53 | 15.19 | 0 | 4477 |
| Freight Yard | walk | 100.0 | 96.70 | 11.22 | 11.95 | 0 | 4477 |
| Freight Yard | air | 100.0 | 71.56 | 15.65 | 23.68 | 0 | 4478 |
| Willow Green | walk | 100.0 | 95.66 | 11.40 | 12.24 | 0 | 4478 |
| Willow Green | air | 100.0 | 75.78 | 14.32 | 15.89 | 0 | 4478 |

