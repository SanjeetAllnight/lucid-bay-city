// UV is the original survey grid in metres (p.x=East, p.y=-North).
// StormPair encodes raised (R) and level (G) histories in 0-153 mm linear steps.
float2 p = UV;
// Outer blocks are outside the flood atlas. Integer frames need one read.
float surveyed=step(.5,Tint.g);
float level=0.;
[branch] if(surveyed>.5){
    float2 grid=clamp(p/5+63.5,0.,126.99999)+.5;
    float2 frame=floor(StormFrame)+float2(0,1);
    float2 uv0=(grid+128*float2(fmod(frame.x,8.),floor(frame.x/8.)))/float2(1024,512);
    float2 history=StormTex.SampleLevel(StormTexSampler,uv0,0).rg;
    [branch] if(frac(StormFrame)>0.){
        float2 uv1=(grid+128*float2(fmod(frame.y,8.),floor(frame.y/8.)))/float2(1024,512);
        history=lerp(history,StormTex.SampleLevel(StormTexSampler,uv1,0).rg,frac(StormFrame));
    }
    level=lerp(history.r,history.g,LayoutMode)*.153;
}
float crownFactor=1.-smoothstep(3.,9.,abs(p.x));
float3 offset=float3(0,0,100*(max(0.,level-.012)-max(0.,Tint.r*.12-.012))-32.*crownFactor*LayoutMode*surveyed);
// Surface
#include "weathering.hlsl"
float roadTime=ReflectionTest>0.5?8.:Clock;

float2 street = abs(frac((p-float2(0,32.5))/80+.5)-.5)*80;
float d = min(street.x,street.y), a = max(street.x,street.y);
float along = street.x < street.y ? p.y : p.x;
float3 noise = sqrt(saturate(Texture2DSample(MapTex,MapTexSampler,p*.143).rgb));
float3 grit = sqrt(saturate(Texture2DSample(MapTex,MapTexSampler,p*.887).rgb));
float patchiness = sqrt(saturate(Texture2DSample(MapTex,MapTexSampler,p*.029).r));
// Use the survey grid, not repeating lane UVs. Rotate the second octave to
// keep the edges of depressions from following the square street blocks.
BAY_FIELD(basin,p*.37+19.2)
float2 skew=float2(.8*p.x-.6*p.y,.6*p.x+.8*p.y);
BAY_FIELD(pores,skew*2.14+basin.x*.42)
BAY_FIELD(chips,p*31.6+8.7)
#undef BAY_FIELD
float lowSpot=.63*basin.x+.29*pores.x+.08*chips.x;
patchiness=saturate(patchiness+.29*lowSpot);
float tracks = abs(frac(d/3.47)-.5)*3.47;
float tire = (1-smoothstep(.085,.21,abs(tracks-.77)))*smoothstep(11,15,a);
float2 pavementXY=float2(-p.y,p.x);
#include "cover.hlsl"
// A film wets even high aggregate before hollows fill. Tire tracks
// shed standing water, while gutters and pores retain it longest.
float channel=smoothstep(6.55,8.65,d);
float relief=.51*patchiness+.29*noise.r+.16*channel+.058*pores.x-.105*tire;
float pool=smoothstep(.625,.71,relief+.255*standing)*smoothstep(.015,.25,standing);
float wet=saturate(damp*(.69+.46*patchiness+.12*noise.r)+.16*pool);
float flood = smoothstep(.0084,.054,level);
float yellow = (1-smoothstep(.058,.078,abs(d-.135)))*smoothstep(13,13.15,a);
float dash = (1-smoothstep(.067,.09,abs(d-3.48)))*step(.5,frac(along/6))*step(14,a);
float curb = (1-smoothstep(.062,.09,abs(d-6.8)))*step(13,a);
float crossing = step(9.05,a)*step(a,12.36)*step(d,8.2)*step(.385,frac(d*.94));
float stopBar = step(abs(a-13.4),.19)*step(d,6.9);
float paint = max(max(yellow,dash),max(curb,max(crossing,stopBar)));
float wear = smoothstep(.22,.57,noise.g*.45+grit.b*.44+.18*grit.r);
float3 base = float3(.041,.046,.053)*(.43+noise.r*.5+.55*grit.b)*(1-.29*tire);
base*=1.+.105*basin.x+.13*pores.x+.38*chips.x;
base = lerp(base,lerp(float3(.63,.64,.62),float3(.83,.37,.032),yellow),paint*wear*.89);
float2 cover=(frac((p-float2(2.15,6))/40+.5)-.5)*40;
float radius=length(cover);
float iron=1-smoothstep(.41,.425,radius);
float tread=step(.59,frac(dot(cover,float2(13,10))))*step(.45,frac(dot(cover,float2(-10,13))));
base=lerp(base,(.055+.048*tread)*(1-.72*step(abs(radius-.38),.012)),iron);
base=lerp(base*(1-.39*wet),float3(.008,.018,.022),flood*.95);
float rough=lerp(lerp(.57,.125,wet)+.065*(grit.g-.5),.074,flood);
float exposed=(1.-flood)*(1.-iron)*(1.-.78*paint)*(1.-.84*wet);
rough=clamp(rough+exposed*(.077*chips.x+.058*pores.x),.075,.85);
rough=lerp(rough,.065+.043*Rain,pool*(1-flood));
float occlusion=surveyed*sqrt(saturate(Texture2DSample(ContactTex,ContactTexSampler,p/640+.5).r));
// Six moving and four curbside contacts in road metres. Each forward vector
// turns continuously with the body. Keep the standing flood water reflective.
float3 cars[10]={Foot0,Foot1,Foot2,Foot3,Foot4,Foot5,Foot6,Foot7,Foot8,Foot9};
float3 shape[10]={Shape0,Shape1,Shape2,Shape3,Shape4,Shape5,Shape6,Shape7,Shape8,Shape9};
float rubber=0.;
[unroll] for(int k=0;k<10;k++){
    float2 v=p-cars[k].xy;
    // Conservative radius includes the bus overhang and contact falloff.
    float reach=shape[k].z+2.7;
    [branch] if(cars[k].z<=0. || dot(v,v)>reach*reach) continue;
    float2 u=shape[k].xy;
    float2 q=abs(float2(dot(v,u),dot(v,float2(-u.y,u.x))));
    float axle=shape[k].z;
    float bus=step(2.2,axle);
    float width=lerp(.83,1.09,bus);
    float2 edge=max(q-float2(axle+.32+bus,width-.12),0.);
    float shade=saturate(1.-dot(edge,edge)*2.24);
    float2 foot=(q-float2(axle,width))*float2(2.9,4.4);
    float touch=saturate(1.-dot(foot,foot));
    rubber=max(rubber,touch*cars[k].z);
    occlusion=max(occlusion,shade*cars[k].z);
}
occlusion=saturate(occlusion)*(1.-.38*flood);
base*=(1.-.87*occlusion)*(1.-.85*rubber);
rough=lerp(rough,.68,occlusion);
float spec=.5*(1.-.68*occlusion)*(1.-.92*rubber*(1.-flood));
float metal=iron*.55*(1-flood);
float2 ripple=0;
// Suppress unresolved rings before they alias at grazing angles.
float2 footprintM=fwidth(p);
float rings=Rain*(1.-shadowRain)*saturate(.3*wet+max(pool,flood))*(1.-smoothstep(.012,.053,max(footprintM.x,footprintM.y)));
[branch] if(rings>.001){
    [unroll] for (int i=0;i<2;i++){
        float2 st=p*(1.42+.97*i)+float(i)*9.31;
        float2 h=frac(sin(float2(dot(floor(st),float2(37.2,94.1)),dot(floor(st),float2(9.1,53.7))))*731.43);
        float2 offset=frac(st)-.5+(h-.5)*.32;
        float rr=length(offset);
        float t=frac(roadTime*(1.32+.37*i)+h.x*11);
        float band=rr-.32*t;
        ripple+=offset/max(.001,rr)*sin(band*151)*exp(-abs(band)*39)*(1-t);
    }
}
float2 wave=Texture2DSample(MapTex,MapTexSampler,p*.058+roadTime*float2(.003,-.002)).rg;
wave+=Texture2DSample(MapTex,MapTexSampler,p*.123-roadTime*float2(.002,.003)).gr;
float2 slope=(grit.gb-.5)*lerp(.27,.035,wet)*(1-.86*pool)*(1-flood)+(wave-.52)*(.012*wet+.046*flood)+ripple*rings*(.022+.085*max(flood,pool));
slope-=chips.yz*.046*exposed*(1.-pool);
float3 bump=normalize(float3(slope,1));
// Soft canyon reflection fallback for wet grazing rays when buildings leave the
// screen. This base pass has no access to the SSR hit mask. FallbackStrength=0 disables this completely (exact baseline).
float3 glow=float3(0,0,0);
if (FallbackStrength>0.001){
    float wetMask=saturate(max(wet,max(pool,flood)));
    float3 nws=normalize(float3(slope.y*.5,slope.x*.5,1.));
    float fresnel=pow(1.-saturate(dot(nws,ViewDir)),2.0);
    float3 refl=reflect(-ViewDir,nws);
    // Cover low canyon and mid-elevation rays where upper facades exit the top edge.
    float canyonMask=(1.-smoothstep(.20,.86,refl.z))*smoothstep(-.08,.04,refl.z);
    // Rotate world XY into east/south survey coordinates. Filter entire
    // window bays, keeping both trilinear footprints inside each quadrant.
    float2 proj=p+float2(refl.y,-refl.x)/(abs(refl.z)+.24)*1.35;
    float2 tile=1.-abs(frac(proj*float2(.024,.031))*2.-1.);
    float2 atlasUV=.05+.40*tile;
    float lod=6.4+.6*saturate(rough*3.);
    float3 brick=ElevationTex.SampleLevel(ElevationTexSampler,atlasUV,lod).rgb;
    float3 stone=ElevationTex.SampleLevel(ElevationTexSampler,atlasUV+float2(.5,0),lod).rgb;
    float3 office=ElevationTex.SampleLevel(ElevationTexSampler,atlasUV+float2(0,.5),lod).rgb;
    float sel=.5+.5*sin(proj.x*.17+proj.y*.11);
    float3 canyon=lerp(lerp(brick,stone,.45),office,.32*sel);
    // Soften contrast so SSR hits stay crisp on top without sharp double windows.
    if (ReflectionTest>2.5) canyon=float3(.10,.10,.10);
    glow=canyon*float3(.36,.39,.43)*(FallbackStrength*wetMask*fresnel*canyonMask*(1.-occlusion));
}
// Debug captures isolate the emissive contribution on a black metal surface.
if (ReflectionTest>1.5) { base=0.; metal=1.; rough=1.; glow*=4.; }
