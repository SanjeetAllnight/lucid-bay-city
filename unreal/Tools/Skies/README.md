# Bay City sky sources

The city uses three 4096 × 2048 Radiance HDR panoramas from [Poly Haven](https://polyhaven.com/license), released under CC0.

- [Kloofendal 48d Partly Cloudy (Pure Sky)](https://polyhaven.com/a/kloofendal_48d_partly_cloudy_puresky) for daylight
- [Kloppenheim 06 (Pure Sky)](https://polyhaven.com/a/kloppenheim_06_puresky) for sunrise and sunset
- [Overcast Soil (Pure Sky)](https://polyhaven.com/a/overcast_soil_puresky) for storms and cloud cover

The original files are in `unreal/Tools/Skies`. Run `sha256sum -c unreal/Tools/Skies/SHA256SUMS` from the project root to verify them. Run `./scripts/import_sky.sh` to create the cubemaps if missing and rebuild the sky material from `unreal/Tools/Shaders/sky.hlsl`. If replacing a panorama, reimport its cube and recalibrate the source azimuth, elevation and linear exposure in the shader.

The game uses 1024-pixel cubemap faces with BC6H compression. CityLife updates sun direction, daylight, solar elevation and rain using the city lighting timer. Night uses darkened cloud detail behind the game's existing stars and moon. The sky follows camera direction from the street, car and drone. Run `LUCID_SKY_REVIEW=1 ./unreal.sh --preview` for four skyline and two street views.
