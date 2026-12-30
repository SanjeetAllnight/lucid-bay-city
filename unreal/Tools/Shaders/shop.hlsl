// Blue stores the wall direction in steps of 64. The low bits select
// exposed glass (0), glass under a canopy (8) or a recessed door (16).
float packedFace=round(Tint.b*255.);
float face=round(packedFace/64.);
float flags=packedFace-64.*face;
float covered=step(4.,flags);
float door=step(12.,flags);
float2 axis=face==0 ? float2(0,1) : face==1 ? float2(1,0) : face==2 ? float2(0,-1) : float2(-1,0);
float cosine=saturate(abs(dot(float2(-axis.y,axis.x),ViewDir.xy)));
float2 ray=float2(-dot(axis,ViewDir.xy),ViewDir.z)/max(.26,cosine);
// Keep the rear wall behind the same row of display windows as the eye
// moves past the jamb. Less virtual depth is needed on the inset panel.
float2 pane=(UV-.5)*.82+.5+ray*float2(.047,.098)*(1.-.34*door);
float reveal=smoothstep(0,.08,min(pane.x,1-pane.x));
float index=min(7.,floor(Tint.r*8));
float2 tile=float2(fmod(index,2),floor(index*.5));
float2 coords=(tile+clamp(pane,.025,.975))*float2(.5,.25);
float3 room=Texture2DSample(MapTex,MapTexSampler,coords).rgb;
// Subtle differences in polish and tilt break up the reflected skyline.
// Use the existing atlas and a stable per-lite value, never a time seed.
float lite=floor(UV.x*2.)+door*3.;
float finish=frac(Tint.g*37.+lite*.38197+index*.27);
float2 opposite=frac(float2(UV.x*.62-ray.x*.41,UV.y*.26+ray.y*.42+.68)+finish*float2(.009,.004));
float3 street=ElevationTex.SampleLevel(ElevationTexSampler,.5*(opposite*.98+.01+float2(1,0)),1.45+finish*.9).rgb;
float edge=pow(1-cosine,3);
float margin=min(UV.x,1.-UV.x);
float seal=smoothstep(0.,.024,margin)*smoothstep(0.,.045,1.-UV.y);
float dirt=1.-smoothstep(.0,.16,1.-UV.y);
float soffit=covered*(1.-smoothstep(.0,.39,UV.y));
float shade=(1.-.48*soffit)*(1.-.20*door)*(.69+.31*seal);
float3 glow=room*(.61+1.08*Tint.g)*(.18+.82*reveal)*(1.-.95*edge);
glow+=float3(.021,.044,.073)*edge+street*(.074+.51*edge)*(1.-.37*door);
glow*=shade;
float3 base=float3(.013,.021,.031)*shade;
float rough=.165+.094*finish+.034*edge+.085*dirt+.048*door+.055*(1.-seal);
float metal=.055;
float spec=.19-.06*dirt;
