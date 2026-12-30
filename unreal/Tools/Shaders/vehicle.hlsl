// One opaque clear-coat material per vehicle. The top film and the
// pigment below it have independent highlights. Position is in metres.
float3 p=float3(LocalXY.x-.37*Power.y,LocalXY.y+.61*Power.y,Power.y);
float3 n=normalize(SurfaceNormal);
float3 eye=normalize(ViewDir);
float3 reflected=reflect(-eye,n);
float facing=saturate(dot(n,eye));
float edge=pow(1.-facing,4.);
float wet=saturate(Rain);
float plateMask=step(Power.x,-2.65);
float paint=(1.-step(.002,abs(UV.x-.185)))*step(.30,UV.y);
float glass=1.-step(.109,UV.x);
float bus=step(4.,HalfBody);
float commercial=step(.095,UV.x)*glass;
float rocker=1.-smoothstep(.115,.64,p.z);
float polished=1.-smoothstep(.185,.34,UV.x);
float seed=frac(PlateID*.07691);
float3 base=lerp(Tint,BodyTint,paint);
float metal=UV.y;
float rough=UV.x;
float coat=0.;
float finishRough=.14;
float3 glow=0.;
// The skyline map supplies a dim reflection when a building has gone
// off screen. Sun/sky highlights and SSR are provided by Unreal.
float2 skyUV=float2(atan2(reflected.y,reflected.x+.00001)*.477465,-reflected.z*.87);
float3 tower=MapTex.SampleLevel(MapTexSampler,float2(.01,.51)+.48*frac(skyUV),1.7+UV.x*6.).rgb;
float3 horizon=lerp(float3(.013,.024,.045),float3(.27,.396,.52),Daylight);
float3 sky=lerp(horizon,horizon*1.69,saturate(reflected.z));
float3 environment=lerp(tower*(.86+.34*Daylight)+horizon*.071,sky,smoothstep(.34,.67,reflected.z));
environment*=smoothstep(-.38,.03,reflected.z);
// One uniform decision for the whole vehicle. Keep the paint, sky,
// running lights, livery and brake/indicator signals at every distance.
// Unresolvable seats, licence digits, beads and tread need no tracing.
[branch] if(Distant>.5){
    if(paint>.5){
        base*=.92+.14*edge;
        metal=lerp(.21,.59,saturate(seed*1.6));
        rough=.295+.068*seed;
        coat=.99;
        finishRough=.104+.047*seed-.044*wet;
        glow=environment*(.071+.42*edge)*(.86+.14*wet);
    }
    else if(glass>.5){
        float3 inside=float3(.035,.054,.078)*(.55+.45*Daylight);
        base=inside*.49;
        glow=(environment*(.14+.36*edge)+inside*.28)*(1.-.38*commercial);
        rough=.124+.024*seed;
        metal=.125;
        coat=.36;
        finishRough=.122;
    }
    else if(plateMask>.5){
        base=float3(.76,.75,.66);
        metal=.036;
        rough=.341;
        glow=base*.068*RunningLights;
    }
    else if(UV.x>.57){
        rough=.691-.21*wet;
        metal=0.;
    }
    else{
        glow=environment*polished*(.093+.24*edge);
        rough+=.049*rocker;
    }
}
else{
    float2 scale=fwidth(LocalXY);
    float pixel=max(scale.x,scale.y);
    float fade=1.-smoothstep(.004,.021,pixel);
    float2 cellXY=LocalXY*float2(63.,59.)+seed;
    float3 h=frac(floor(cellXY).xyx*float3(.1031,.103,.0973));
    h+=dot(h,h.yzx+33.33);
    float3 noise=frac((h.xxy+h.yzz)*h.zyx);
    float2 delta=frac(cellXY)-.5+(noise.xy-.5)*.62;
    float bead=(1.-smoothstep(.081,.195,length(delta)))*step(.37,noise.z)*wet*fade;
    float grime=rocker*(.22+.72*seed)*(1.-.54*wet);
    float2 localWheel=float2(abs(p.x)-Axle,p.z-Radius);
    float wheelDistance=length(localWheel);
    if(paint>.5){
        float arch=1.-smoothstep(.015,.23,abs(wheelDistance-Radius));
        float roadDust=grime*(.44+.56*arch);
        float flake=(noise.y-.5)*.055*fade;
        base=lerp(base*(.92+flake+.14*edge),float3(.105,.09,.069),.26*roadDust);
        metal=lerp(.21,.59,saturate(seed*1.6))*(1.-.52*roadDust);
        rough=.295+.068*seed+flake;
        coat=.99-.29*roadDust;
        finishRough=.104+.047*seed+.13*roadDust-.044*wet+.14*bead;
        glow+=environment*(.071+.42*edge)*(.86+.14*wet);
    }
    else if(glass>.5){
        // Trace the view ray through an inexpensive opaque cabin. The head
        // restraints, driver, rear bench and dash sit at different depths.
        float3 ray=-normalize(LocalEye);
        float level=commercial>.5 ? (bus>.5?1.86:1.58) : CabinHeight-.31;
        float rowX=commercial>.5 ? HalfBody-1.34 : -.165;
        float shade=1.;
        float3 inside=float3(.035,.054,.078)*(.55+.45*Daylight);
        [unroll] for(int i=0;i<4;i++){
            float3 centre=float3(rowX-(i>=2?.862:0.),(i%2==0?.389:-.389),level);
            float3 q=p-centre;
            float3 hit=q+ray*max(0.,dot(-q,ray));
            float head=length(max(abs(hit)-float3(.034,.065,.034),0.))*18.;
            float back=length(max(abs(hit+float3(0,0,.283))-float3(.046,.147,.078),0.))*10.;
            shade*=lerp(.155+.845*smoothstep(.83,1.07,min(head,back)),1.,commercial*step(2.,float(i)));
        }
        float3 headDelta=p-float3(rowX+.207,-.389,level+.065);
        float3 q=headDelta+ray*max(0.,dot(-headDelta,ray));
        float headShape=length(q*float3(8.2,9.,6.8));
        float bodyShape=length((q+float3(.018,0,.295))*float3(6.,4.5,3.9));
        float driver=(1.-smoothstep(.86,1.13,min(headShape,bodyShape)))*Occupied;
        float dash=1.-smoothstep(.87,.965,p.z-(CabinHeight-1.5)*.46);
        float trans=(1.-.81*driver)*shade*(1.-.65*dash);
        float view=smoothstep(-.28,.075,ray.z);
        float top=smoothstep(CabinHeight-.30,CabinHeight-.08,p.z);
        base=inside*(.17+.56*trans);
        float3 behind=MapTex.SampleLevel(MapTexSampler,float2(.51,.01)+.48*frac(skyUV*float2(1.34,1.67)),2.4).rgb;
        glow=(environment*(.09+.34*edge)+behind*(.089+.091*edge))*(1.-.33*top)+inside*(.09+.69*view)*trans;
        glow*=1.-.49*driver;
        if(commercial>.5){
            float front=step(HalfBody-.78,p.x);
            float z0=bus>.5?1.175:HalfBody>3.?1.235:1.055;
            float z1=bus>.5?2.89:HalfBody>3.?2.40:1.92;
            float t=(p.z-z0)/(z1-z0);
            float gasket=1.-smoothstep(.016,.04,min(t,1.-t));
            float post=1.-smoothstep(.008,.021,abs(p.y));
            float blind=max(gasket,post*front*bus);
            if(bus>.5 && front<.5){
                float row=abs(frac((p.x+.036)/.744)-.5);
                float seat=(1.-smoothstep(.10,.175,row))*(1.-smoothstep(1.55,1.86,p.z));
                float rail=1.-smoothstep(.008,.023,abs(row-.31));
                glow=glow*(1.-.56*seat)+float3(.06,.045,.023)*rail;
            }
            glow*=(1.-.955*blind)*.55;
            base*=1.-.72*blind;
        }
        rough=.124+.024*seed;
        metal=.125;
        coat=.36;
        finishRough=.122+.11*bead;
    }
    else if(plateMask>.5){
        // Registration is printed once per car from its stable four-digit ID.
        // UV.y holds this particular plate's centre above the pavement.
        float2 pos=float2(-p.y*sign(p.x),p.z-UV.y);
        float2 grid=float2(pos.x/.066+1.72,.5-(pos.y+.006)/.086);
        float index=floor(grid.x);
        float value=fmod(floor(PlateID/pow(10.,3.-clamp(index,0.,3.))),10.);
        const uint digits[10]={31599u,11415u,29671u,29647u,23497u,31183u,31215u,29257u,31727u,31695u};
        float2 cell=frac(grid)*float2(3.9,5.);
        uint bit=uint(min(14.,floor(cell.y)*3.+floor(cell.x)));
        float printed=float((digits[uint(value)]>>(14u-bit))&1u);
        float ink=printed*step(0.,grid.x)*step(grid.x,4.)*step(0.,grid.y)*step(grid.y,1.)*step(cell.x,3.);
        float blue=1.-step(-.184,pos.x);
        base=lerp(float3(.871,.869,.732),float3(.009,.053,.138),blue);
        base*=1.-.95*ink*(1.-smoothstep(.007,.019,pixel));
        base+=float3(.63,.68,.59)*blue*step(abs(pos.y),.014)*step(abs(pos.x+.212),.013);
        metal=.036;
        rough=.341;
        glow=base*.068*RunningLights;
    }
    else if(UV.x>.57){
        // Shoulder hatching and sidewall ribs are local to the tyre.
        float angular=atan2(localWheel.y,localWheel.x+.00001);
        float ring=abs(wheelDistance/max(.2,Radius)-.885);
        float shoulder=abs(frac(angular*10.186+.41*abs(p.y))-.5);
        float cut=step(Radius*.95,wheelDistance)*(1.-smoothstep(.051,.116,shoulder));
        base*=1.-.62*cut*fade;
        base+=.009*(1.-smoothstep(.005,.016,ring));
        rough=.691-.21*wet;
        metal=0.;
    }
    else{
        glow+=environment*polished*(.093+.24*edge);
        rough+=.049*rocker;
    }
    if(glass+paint>.5) glow+=bead*(.058+.116*noise.x)*float3(.74,.88,1.);
}
// Replaceable service livery stripe belongs only on the bus lower body.
if(paint>.5 && bus>.5 && abs(p.y)>1.14 && p.z<1.12){
    base=lerp(base,float3(.009,.085,.116),smoothstep(.54,.555,p.z)*(1.-smoothstep(.82,.84,p.z)));
    base+=float3(.36,.5,.52)*(1.-smoothstep(.009,.016,abs(p.z-.872)));
}
if(Power.x>.002){
    float active=p.z>1.46 && p.z>CabinHeight-.08?1.:RunningLights;
    if(bus>.5 && p.z>2.38) active=1.;
    bool rear=p.x<0. && Tint.r>.7 && Tint.g<.11;
    if(rear) active=.64*RunningLights+2.17*Brake;
    float amber=1.-step(.002,abs(UV.x-.214));
    if(amber>.5 && p.z<1.38){
        active=.19*RunningLights+step(.45,Indicator*p.y)*5.4;
    }
    glow+=Tint*Power.x*active*(rear?11.2:7.5);
    coat=.68;
    finishRough=.082;
}
