// The original red (north/south) and green (east/west) lenses are batched
// into the lamp tiles. Slide only those lenses behind their own visors.
bool ns=distance(Tint,float3(255,43,23)/255.)<.018;
bool ew=distance(Tint,float3(73,255,190)/255.)<.018;
float phase=ns?NorthLight:EastLight;
float3 offset=float3(0,0,ns?-48.*phase:ew?48.*(2.-phase):0.);
float3 base=pow(saturate(Tint),2.2);
if(ns||ew) base=phase<.5 ? float3(1,.018,.006) :
    phase<1.5 ? float3(1,.4,.012) : float3(.023,1,.45);
if(distance(Tint,float3(255,99,50)/255.)<.018 && WalkLight>.5)
    base=float3(.56,1,.82);
float3 glow=base*18;
float rough=.18;
