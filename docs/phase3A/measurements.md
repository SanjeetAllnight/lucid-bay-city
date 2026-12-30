# District and courtyard benchmark

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 19 MiB and peaked at 1139 MiB. Peak temperature was 73.7 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 69.52 | 15.16 | 15.88 | 0 | 4220 |
| East Market | air | 100.0 | 79.10 | 13.17 | 13.41 | 0 | 4223 |
| North Heights | walk | 100.0 | 96.91 | 11.02 | 11.76 | 0 | 4227 |
| North Heights | air | 100.0 | 91.76 | 11.34 | 11.64 | 0 | 4229 |
| Foundry East | walk | 100.0 | 115.89 | 9.14 | 10.64 | 0 | 4229 |
| Foundry East | air | 100.0 | 91.49 | 11.43 | 24.01 | 0 | 4229 |
| Southbank | walk | 100.0 | 114.72 | 9.09 | 9.83 | 0 | 4229 |
| Southbank | air | 100.0 | 95.78 | 10.85 | 11.80 | 0 | 4229 |
| West End | walk | 100.0 | 116.10 | 9.06 | 9.35 | 0 | 4229 |
| West End | air | 100.0 | 93.80 | 11.11 | 11.49 | 0 | 4229 |
| Alder Court | walk | 100.0 | 87.22 | 12.14 | 12.58 | 0 | 4228 |
| Alder Court | air | 100.0 | 83.96 | 12.20 | 12.55 | 0 | 4228 |
| Exchange Square | walk | 100.0 | 86.30 | 12.13 | 12.49 | 0 | 4224 |
| Exchange Square | air | 100.0 | 81.67 | 12.67 | 15.60 | 0 | 4225 |

## Adaptive

GPU memory started at 19 MiB and peaked at 1058 MiB. Peak temperature was 78.5 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 70.32 | 14.97 | 15.99 | 0 | 4175 |
| East Market | air | 100.0 | 79.37 | 13.06 | 13.97 | 0 | 4185 |
| North Heights | walk | 100.0 | 97.27 | 10.94 | 11.42 | 0 | 4185 |
| North Heights | air | 100.0 | 91.86 | 11.23 | 11.47 | 0 | 4194 |
| Foundry East | walk | 100.0 | 115.63 | 9.16 | 9.50 | 0 | 4189 |
| Foundry East | air | 100.0 | 90.70 | 11.61 | 23.42 | 0 | 4189 |
| Southbank | walk | 100.0 | 113.97 | 9.10 | 9.40 | 0 | 4194 |
| Southbank | air | 100.0 | 95.35 | 10.92 | 11.20 | 0 | 4194 |
| West End | walk | 100.0 | 115.88 | 9.11 | 9.45 | 0 | 4194 |
| West End | air | 100.0 | 93.34 | 11.18 | 11.69 | 0 | 4194 |
| Alder Court | walk | 100.0 | 86.94 | 12.10 | 13.52 | 0 | 4192 |
| Alder Court | air | 100.0 | 83.71 | 12.23 | 12.59 | 0 | 4192 |
| Exchange Square | walk | 100.0 | 86.42 | 12.13 | 12.46 | 0 | 4191 |
| Exchange Square | air | 100.0 | 81.65 | 12.67 | 12.89 | 0 | 4191 |

