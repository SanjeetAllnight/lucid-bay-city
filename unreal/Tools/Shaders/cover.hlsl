// A local roof mask shared by asphalt and sidewalk finishes. Fade only
// its outer four metres. Coordinates are absolute north/east metres.
float2 maskPos=(pavementXY-CoverOrigin.xy)*CoverOrigin.z;
float outside=1.-smoothstep(.42,.499,max(abs(maskPos.x),abs(maskPos.y)));
float shadowRain=0.;
[branch] if(outside>0. && CoverOrigin.z>0.)
    shadowRain=CoverTex.SampleLevel(CoverTexSampler,.5+maskPos,0).r*outside;
float damp=SurfaceState.x*(1.-.91*shadowRain);
float standing=SurfaceState.y*(1.-shadowRain);
