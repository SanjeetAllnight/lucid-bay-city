# District and courtyard benchmark

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 19 MiB and peaked at 1162 MiB. Peak temperature was 80.7 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.81 | 15.34 | 16.18 | 0 | 4271 |
| East Market | air | 100.0 | 78.94 | 13.39 | 16.99 | 0 | 4271 |
| North Heights | walk | 100.0 | 96.34 | 11.51 | 12.73 | 0 | 4291 |
| North Heights | air | 100.0 | 91.04 | 11.89 | 12.49 | 0 | 4289 |
| Foundry East | walk | 100.0 | 104.42 | 10.61 | 14.51 | 0 | 4288 |
| Foundry East | air | 100.0 | 76.88 | 14.19 | 26.03 | 0 | 4290 |
| Southbank | walk | 100.0 | 112.83 | 9.85 | 13.34 | 0 | 4290 |
| Southbank | air | 100.0 | 93.95 | 11.85 | 13.79 | 0 | 4290 |
| West End | walk | 100.0 | 114.14 | 9.95 | 11.93 | 0 | 4290 |
| West End | air | 100.0 | 92.36 | 11.76 | 12.60 | 0 | 4290 |
| Alder Court | walk | 100.0 | 86.47 | 12.49 | 13.72 | 0 | 4290 |
| Alder Court | air | 100.0 | 83.04 | 12.92 | 14.52 | 0 | 4290 |
| Exchange Square | walk | 100.0 | 85.79 | 12.52 | 13.30 | 0 | 4282 |
| Exchange Square | air | 100.0 | 80.79 | 13.23 | 13.92 | 0 | 4282 |
| Freight Yard | walk | 100.0 | 96.73 | 11.19 | 11.88 | 0 | 4282 |
| Freight Yard | air | 100.0 | 71.22 | 15.46 | 21.27 | 0 | 4282 |

## Adaptive

GPU memory started at 19 MiB and peaked at 1096 MiB. Peak temperature was 82.4 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.45 | 15.88 | 16.52 | 0 | 4304 |
| East Market | air | 100.0 | 78.40 | 13.70 | 14.51 | 0 | 4311 |
| North Heights | walk | 100.0 | 95.44 | 11.51 | 12.60 | 0 | 4342 |
| North Heights | air | 100.0 | 90.81 | 11.94 | 13.21 | 0 | 4345 |
| Foundry East | walk | 100.0 | 103.28 | 10.60 | 11.30 | 0 | 4353 |
| Foundry East | air | 100.0 | 77.11 | 14.05 | 26.95 | 0 | 4350 |
| Southbank | walk | 100.0 | 111.82 | 10.06 | 11.54 | 0 | 4351 |
| Southbank | air | 100.0 | 93.96 | 11.61 | 12.88 | 0 | 4351 |
| West End | walk | 100.0 | 113.79 | 9.65 | 10.75 | 0 | 4358 |
| West End | air | 100.0 | 92.77 | 11.97 | 13.08 | 0 | 4358 |
| Alder Court | walk | 100.0 | 85.84 | 13.14 | 15.54 | 0 | 4358 |
| Alder Court | air | 100.0 | 82.46 | 13.79 | 16.15 | 0 | 4358 |
| Exchange Square | walk | 100.0 | 85.17 | 13.00 | 14.77 | 0 | 4358 |
| Exchange Square | air | 100.0 | 81.16 | 13.36 | 17.01 | 0 | 4358 |
| Freight Yard | walk | 100.0 | 96.97 | 11.01 | 12.99 | 0 | 4358 |
| Freight Yard | air | 100.0 | 72.06 | 14.49 | 16.36 | 0 | 4356 |

