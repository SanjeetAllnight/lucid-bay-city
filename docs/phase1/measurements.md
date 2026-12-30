# Five-district baseline

After 360 startup ticks, each result covers 180 measured frames at 1920 × 1080 after a 90-tick settle. Slow frames exceed 1/30 second. Scale is sampled at the end of each leg. RSS is the Unreal process resident memory at that point. GPU memory includes other applications.

## Fixed

GPU memory started at 112 MiB and peaked at 1184 MiB. Peak temperature was 81.3 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 68.68 | 15.49 | 15.79 | 0 | 3980 |
| East Market | air | 100.0 | 77.56 | 13.65 | 13.98 | 0 | 3987 |
| North Heights | walk | 100.0 | 106.34 | 10.14 | 10.84 | 0 | 3998 |
| North Heights | air | 100.0 | 93.39 | 11.55 | 11.99 | 0 | 4005 |
| Foundry East | walk | 100.0 | 113.83 | 9.41 | 10.02 | 0 | 4007 |
| Foundry East | air | 100.0 | 89.90 | 11.90 | 27.85 | 0 | 4008 |
| Southbank | walk | 100.0 | 112.00 | 9.61 | 10.52 | 0 | 4008 |
| Southbank | air | 100.0 | 93.87 | 11.43 | 12.37 | 0 | 4009 |
| West End | walk | 100.0 | 113.01 | 9.59 | 10.27 | 0 | 4008 |
| West End | air | 100.0 | 91.99 | 11.64 | 12.02 | 0 | 4008 |

## Adaptive

GPU memory started at 112 MiB and peaked at 1126 MiB. Peak temperature was 82.9 °C.

| District | View | Scale % | FPS | p95 ms | Max ms | Slow frames | RSS MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| East Market | walk | 100.0 | 68.83 | 15.46 | 16.04 | 0 | 3970 |
| East Market | air | 100.0 | 77.90 | 13.73 | 14.42 | 0 | 3980 |
| North Heights | walk | 100.0 | 105.19 | 10.52 | 11.87 | 0 | 3988 |
| North Heights | air | 100.0 | 93.14 | 11.76 | 12.12 | 0 | 4000 |
| Foundry East | walk | 100.0 | 113.15 | 9.56 | 9.92 | 0 | 4008 |
| Foundry East | air | 100.0 | 88.88 | 12.35 | 31.61 | 0 | 4009 |
| Southbank | walk | 100.0 | 111.55 | 9.73 | 10.27 | 0 | 4009 |
| Southbank | air | 100.0 | 93.59 | 11.51 | 12.40 | 0 | 4009 |
| West End | walk | 100.0 | 112.48 | 9.80 | 10.50 | 0 | 4010 |
| West End | air | 100.0 | 91.64 | 11.61 | 12.17 | 0 | 4010 |

## Evidence and limits

The final run is in `build/ue/city-20261226-044644/` with original UE logs and 250 ms GPU samples. Hardware was the RTX 2050 laptop on Vulkan SM6. All routes start at the corresponding map stop. The walker moves 27 m using game collision. The scripted drone moves 134.25 m at roughly 120 m altitude. Camera yaw varies during each route. Both modes use the same storm frame, full rain and a live traffic simulation concentrated downtown. The normal adaptive profile reached native resolution before the first measured leg. An earlier run without the extra 360 startup ticks exaggerated the adaptive result and is excluded.

No frame exceeded 33.33 ms across 3,600 measured samples. The new outer districts have fewer active objects than downtown. The short runs do not establish sustained thermal performance, fast travel latency or performance with future crowds, populated outer roads and night lighting.

The separate 1080p fixed Signal Lost regression averaged 76.47 FPS, p95 14.53 ms, max 18.26 ms over 1,290 frames. All gauges, input and traffic passed. See `build/ue/survey-20261226-044551.log`. The regression preceded the last benchmark-only warmup adjustment. The project also passed its 17 Python tests, 35 offline shader output checks, scene validation, the mission circuit tests, a 300-second standalone traffic simulation and the layout test.
