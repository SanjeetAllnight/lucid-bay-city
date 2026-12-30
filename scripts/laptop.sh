# Shared RTX 2050 profile for the editor and packaged game.
settings="r.Streaming.PoolSize 512,r.Streaming.LimitPoolSizeToVRAM 1,r.VolumetricFog 0,r.MaxAnisotropy 4,r.LightMaxDrawDistanceScale 0.68,r.Tonemapper.Sharpen 0.78,r.TemporalAA.CurrentFrameWeight 0.08,r.AntiAliasingMethod 2,r.TemporalAA.Quality 1,r.ViewDistanceScale 0.67,r.Shadow.RadiusThreshold 0.045,r.ShadowQuality 1,r.Shadow.MaxCSMResolution 512,r.Shadow.CSM.MaxCascades 1,r.Shadow.MaxResolution 128,r.Shadow.DistanceScale 0.29,r.BloomQuality 2,r.SSR.Quality 1,r.AmbientOcclusionLevels 0,r.SSR.HalfResSceneColor 1,r.DepthOfFieldQuality 0,r.LensFlareQuality 0,r.SkyLight.RealTimeReflectionCapture 1,r.SkyLight.RealTimeReflectionCapture.TimeSlice 1"

# Both rain and contact patches are unlit. Keep HDR in a packed float buffer.
# Moving bodies retain transform velocity. The survey floor, traffic lenses
# and tyre rotation have no independent previous-frame offset parameters.
street_budget=112.5
light_budget=90
street_settings="r.SceneColorFormat 2,r.TranslucencyLightingVolume 0,r.Velocity.EnableVertexDeformation 0,r.TemporalAA.Upsampling 1,r.Tonemapper.Quality 2"
