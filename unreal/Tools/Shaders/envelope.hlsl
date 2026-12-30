// Bay City. One pixel evaluation shared by base, normal, roughness and radiance.
// UV is measured along the elevation and up in metres, including on return faces.
float style=min(5.,floor(Tint.r*6.));
float office=1.-step(1.5,style);
float brick=(style==3. || style==5.) ? 1. : 0.;
float seed=floor(Tint.g*255.+.5);
float2 grid=UV/float2(26.75/9.,3.45);
float2 id=floor(grid), p=frac(grid)-.5, t=abs(p);
float3 h=frac(float3(id.x,id.y,seed+round(Tint.b*255.)*23.)*float3(.1031,.103,.0973));
h+=dot(h,h.yzx+33.33);
float3 rnd=frac((h.xxy+h.yzz)*h.zyx);
float2 aa=clamp(fwidth(grid)*.57,.001,.1);
float2 opening=office>.5 ? float2(style==0.? .461:.391,.382) :
    float2(style==5.? .296:style==2.? .246:.206,style==4.? .323:.282);
float2 inside=1.-smoothstep(opening-aa,opening+aa,t);
float pane=inside.x*inside.y;
float2 outer=1.-smoothstep(opening+.035-aa,opening+.035+aa,t);
float frame=saturate(outer.x*outer.y-pane);
float2 inset=opening-t;
float trim=1.-smoothstep(.009-aa.x,.009+aa.x,t.x);
float rail=1.-smoothstep(.008-aa.y,.008+aa.y,abs(p.y-(office>.5?.186:.045)));
float divider=saturate(trim*step(.25,opening.x)+rail);
float glass=pane*(1.-divider);
float edge=(1.-smoothstep(.0,.047,min(inset.x,inset.y)))*glass;
float sill=(1.-smoothstep(.018,.018+aa.y,abs(p.y+opening.y+.038)))*outer.x;
float drip=(1.-smoothstep(.0,.16,-p.y-opening.y-.03))*outer.x*step(p.y,-opening.y-.03);
// Bay widths are fitted to the wall. Recover real metres for masonry so a
// curve with narrow panes doesn't shrink the brick courses. Legacy alpha = 1.
float stretch=(Pitch>.001 && Pitch<.999) ? (Pitch*5.)/(26.75/9.) : 1.;
float2 tex=UV*float2(stretch,-1.)+frac(seed*float2(.116,.251))*4.;
// Each elevation uses one substrate. Keep gradients outside divergent
// branches so mixed material edges retain the correct mip levels.
float2 surfaceUV=tex*lerp(.25,1./2.01,brick);
float2 sx=ddx(surfaceUV), sy=ddy(surfaceUV);
float3 substrate,orm;
float2 slopes=0.;
[branch] if(brick>.5){
    substrate=Brick.SampleGrad(BrickSampler,surfaceUV,sx,sy).rgb;
    orm=BrickARM.SampleGrad(BrickARMSampler,surfaceUV,sx,sy).rgb;
    slopes=BrickN.SampleGrad(BrickNSampler,surfaceUV,sx,sy).rg*2.-1.;
}else{
    substrate=Stone.SampleGrad(StoneSampler,surfaceUV,sx,sy).rgb;
    orm=StoneARM.SampleGrad(StoneARMSampler,surfaceUV,sx,sy).rgb;
    [branch] if(office<.5)
        slopes=StoneN.SampleGrad(StoneNSampler,surfaceUV,sx,sy).rg*2.-1.;
}
float3 pigment=lerp(float3(.68,.54,.44),float3(1.27,1.15,.94),frac(seed*.316));
if(style==4.) pigment*=float3(1.61,1.62,1.73);
if(style==5.) pigment*=float3(.78,.66,.63);
float3 wall=substrate*pigment;
float3 metal=lerp(float3(.038,.045,.047),float3(.17,.192,.196),frac(seed*.41));
wall=lerp(wall,metal*(.65+substrate.g*1.34),office);
// Water bleeds below sills and down vertical seams. Anchor to real metres
// and the building seed, independent of interior parallax and light states.
#include "weathering.hlsl"
float2 faceM=tex+float2(seed*3.738,seed*.679);
BAY_FIELD(age,faceM*float2(.19,.127))
BAY_FIELD(seep,faceM*float2(4.35,.56)+age.x*.46)
BAY_FIELD(trail,faceM*float2(19.4,1.73)+seep.x*.26)
#undef BAY_FIELD
float course=1.-smoothstep(.014,.014+aa.y,.5-t.y);
float runoff=smoothstep(-.48,.64,.67*seep.x+.33*trail.x);
float bleed=(1.-smoothstep(.02,.33,-p.y-opening.y))*outer.x*step(p.y,-opening.y);
float dirt=(.08+.24*bleed+.24*drip+.11*course)*runoff;
float absorb=1.-.61*office;
float stain=1.-.15*course-.12*drip;
wall*=stain*lerp(.67,1.,orm.r)*(1.+age.x*.24*absorb);
wall*=1.-float3(.87,.95,1.)*dirt*absorb;
float3 casing=lerp(metal*.47,float3(.45,.405,.31),step(.55,frac(seed*.718))*(1.-office));
wall=lerp(wall,casing,frame);
wall=lerp(wall,lerp(float3(.335,.312,.271),metal,office),sill);
wall=lerp(wall,metal*.45,divider*pane);
// Parallax is local to a window. Clamp the room lookup inside the atlas
// so neither oblique views nor blinds sample the next room.
float facing=saturate(abs(EyeLocal.z));
float2 ray=-EyeLocal.xy/max(.29,facing);
// Frontage's lower half contains a glazed office and sash apartments,
// each three bays by three floors. Crop to the interior of each opening.
float2 room=clamp((p+ray*float2(.072,.081))/opening,-1.,1.);
float2 span=lerp(float2(.16,.218),float2(.394,.347),office);
float2 sub=floor(rnd.xy*3.)+.5+room*span;
float2 sampleUV=(float2(1.-office,1.)+float2(sub.x,3.-sub.y)/3.)*.5;
float3 interior=MapTex.SampleGrad(MapTexSampler,sampleUV,ddx(grid)*float2(.159,-.159),ddy(grid)*float2(.159,-.159)).rgb;
float lit=smoothstep(.96,1.04,rnd.z+lerp(HomeLight,WorkLight,office));
float shade=smoothstep(.16-aa.y,.16+aa.y,p.y+.32*rnd.x)*step(.69,rnd.y);
float3 bulb=lerp(float3(.99,.59,.29),float3(.58,.79,1.),step(.75-.49*office,rnd.y));
float slat=cos(p.y*139.)*(1.-smoothstep(.006,.028,aa.y));
float3 back=lerp(interior,float3(.132,.128,.115)*(1.+.16*slat),shade);
float fresnel=pow(1.-facing,4.);
float2 across=frac((float2(UV.x,-UV.y)+ray*float2(-11.,9.))/float2(11.,12.));
float3 env=MapTex.SampleLevel(MapTexSampler,.5*(float2(0,1)+.01+.98*across),2.3).rgb;
float3 sky=lerp(env*float3(.21,.31,.43),float3(.073,.12,.195),smoothstep(.64,1.8,ray.y));
float3 interiorLight=(back*lerp(2.4,1.23,office)+.045)*bulb*lit*(1.-.68*fresnel);
float3 reflected=sky*(.55+.63*fresnel)*(1.-.51*lit);
Radiance=glass*(interiorLight+reflected)*(1.-.68*edge)*CityGlow;
float mask=saturate(frame+pane+sill);
Rough=lerp(lerp(clamp(orm.g,.43,.93),.34,office),.32,mask);
Rough=clamp(Rough+(.08*age.x-.18*dirt)*(1.-mask)*absorb,.24,.96);
Rough=lerp(Rough,.105+.065*rnd.y,glass);
Metallic=lerp(.54*office,.26,mask)*(1.-glass);
Relief=normalize(float3(slopes*float2(.59,-.59)*(1.-mask)*(1.-office),1.));
float3 diffuse=lerp(wall,back*.078+.012,glass)*(1.-.6*edge);
if(Tint.b>.96){diffuse=.05;Radiance=0.;Rough=.74;Metallic=.12;Relief=float3(0,0,1);}
return diffuse;
