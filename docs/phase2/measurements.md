# District and courtyard benchmark

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 19 MiB and peaked at 1107 MiB. Peak temperature was 79.2 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.52 | 15.19 | 15.71 | 0 | 4043 |
| East Market | air | 100.0 | 78.89 | 13.35 | 13.70 | 0 | 4046 |
| North Heights | walk | 100.0 | 107.56 | 9.92 | 10.29 | 0 | 4084 |
| North Heights | air | 100.0 | 94.51 | 11.33 | 11.74 | 0 | 4086 |
| Foundry East | walk | 100.0 | 115.13 | 9.28 | 9.66 | 0 | 4090 |
| Foundry East | air | 100.0 | 90.67 | 11.80 | 26.88 | 0 | 4092 |
| Southbank | walk | 100.0 | 112.88 | 9.53 | 9.77 | 0 | 4087 |
| Southbank | air | 100.0 | 94.72 | 11.21 | 11.60 | 0 | 4088 |
| West End | walk | 100.0 | 114.00 | 9.23 | 9.78 | 0 | 4088 |
| West End | air | 100.0 | 92.91 | 11.40 | 12.96 | 0 | 4090 |
| Alder Court | walk | 100.0 | 88.02 | 12.03 | 12.70 | 0 | 4091 |
| Alder Court | air | 100.0 | 95.66 | 11.02 | 11.28 | 0 | 4091 |

## Adaptive

GPU memory started at 19 MiB and peaked at 1043 MiB. Peak temperature was 79.7 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.71 | 15.28 | 15.96 | 0 | 4022 |
| East Market | air | 100.0 | 78.92 | 13.29 | 14.07 | 0 | 4028 |
| North Heights | walk | 100.0 | 106.71 | 9.93 | 10.47 | 0 | 4042 |
| North Heights | air | 100.0 | 93.78 | 11.36 | 11.68 | 0 | 4043 |
| Foundry East | walk | 100.0 | 114.19 | 9.39 | 9.78 | 0 | 4047 |
| Foundry East | air | 100.0 | 89.97 | 11.82 | 24.84 | 0 | 4050 |
| Southbank | walk | 100.0 | 112.45 | 9.48 | 10.35 | 0 | 4050 |
| Southbank | air | 100.0 | 94.16 | 11.22 | 11.84 | 0 | 4050 |
| West End | walk | 100.0 | 114.36 | 9.38 | 10.38 | 0 | 4050 |
| West End | air | 100.0 | 92.40 | 11.40 | 11.83 | 0 | 4050 |
| Alder Court | walk | 100.0 | 88.34 | 12.02 | 12.73 | 0 | 4050 |
| Alder Court | air | 100.0 | 95.22 | 11.11 | 11.52 | 0 | 4051 |

## Test record

The two 1080p runs are in build/ue/city-20261226-050025. The court test runs last in each profile. No frame exceeded 33.33 ms across 4,320 samples. These are short scripted runs with current city activity.

The additional mission regression in build/ue/survey-20261226-045946.log passed courtyard movement, shelter, drone clearance, mission, traffic and input checks. The layout, 17 Python tests, offline shader checks, standalone traffic simulation and both dispatch endings passed. The nine local inspection poses are in build/ue/court-20261226-045755. The follow-up canopy bounds correction touched only collision and shelter coordinates.
