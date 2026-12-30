// The three Radiance panoramas retain linear radiance through BC6H and
// real-time sky capture. The equirectangular source is +X east of -Y.
float3 ray = normalize(-Eye);
float h = max(0.0001, ray.z);
float along = dot(ray.xy, SunXY.xy);
float across = dot(ray.xy, float2(-SunXY.y, SunXY.x));
float2 horizontal = float2(along, across);
float rain = saturate(Storm);
float day = saturate(Daylight);
float midday = smoothstep(5., 34., Elevation);
float twilight = 1.-smoothstep(4., 25., abs(Elevation));
float2 skyAxis = normalize(horizontal + float2(.000001,0));
// Warp latitude only, keeping the photographed horizon flat. Both
// photographic light sources track the game light during the crossfade.
float z = clamp(SunXY.z,.028,.99);
float rise = sqrt(max(.001,1.-z*z))/z;
float3 hi = float3(dot(horizontal,float2(.56196,.82716)),
                   dot(horizontal,float2(-.82716,.56196)), h*clamp(1.107*rise,.58,9.));
float3 lo = float3(dot(horizontal,float2(.64618,.76318)),
                   dot(horizontal,float2(-.76318,.64618)), h*clamp(.0815*rise,.10,2.9));
float3 cloud = float3(dot(horizontal,float2(-.2086,.9780)),
                      dot(horizontal,float2(-.9780,-.2086)),h);
// Uniform branches across a view keep cubemap derivatives valid. Night
// needs clear + grey, full daylight storms need only the overcast map.
float stormMix=smoothstep(.07,1.,rain);
float3 clear=0.,evening=0.,grey=0.;
[branch] if(day<1. || (midday>0. && stormMix<1.))
    clear = min(24.,TextureCubeSample(HighSky,HighSkySampler,hi).rgb)*1.18;
[branch] if(day>0. && midday<1. && stormMix<1.)
    evening = min(12.,TextureCubeSample(LowSky,LowSkySampler,lo).rgb)*float3(.76,.61,.52);
[branch] if(stormMix>0. || day<1.)
    grey = TextureCubeSample(RainSky,RainSkySampler,cloud).rgb;
float3 overcast = grey*lerp(float3(.205,.246,.306),float3(.32,.36,.41),midday);
float3 sunlight = lerp(evening,clear,midday);
// Clouds retain a warm rim near the horizon in rain, without a second sun.
float3 lit = lerp(sunlight,overcast,stormMix);
lit += twilight * float3(.34,.115,.037) * pow(saturate(skyAxis.x),6.) * exp(-h*6.);
float3 night = float3(.004,.010,.024) * (1.+min(2.,clear.b)*.32);
night = lerp(night, grey * float3(.011,.015,.024),.22+.65*rain);
night += float3(.046,.029,.021)*exp(-h*5.)*(1.+rain);
float3 sky = lerp(night,lit,day);
float3 boundary = lerp(float3(.021,.038,.085),float3(.29,.4,.58),day);
boundary=lerp(boundary,float3(.62,.34,.21),.52*4.*day*(1.-day)*(1.-rain));
return lerp(boundary,sky,smoothstep(-.012,.077+.08*rain,ray.z));
