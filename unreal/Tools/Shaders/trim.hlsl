// Darkened expansion joints and run-off streaks on the exposed concrete.
float3 aggregate=Texture2DSample(MapTex,MapTexSampler,UV*.31).rgb;
float stains=Texture2DSample(MapTex,MapTexSampler,UV*float2(.102,.042)).r;
float2 joint=abs(frac(UV/float2(2.,1.5)+.5)-.5);
float seam=1-smoothstep(.002,.011,min(joint.x,joint.y));
float metal=step(Tint.r,Tint.b-.018)*.48;
float patina=clamp(.17+3.25*aggregate.r+1.35*stains,.23,1.85);
float3 base=pow(saturate(Tint),2.2)*patina*(1-.58*seam);
float rough=clamp(.27+aggregate.g*.88+.23*seam-metal*.16,.18,.72);
float3 bump=normalize(float3((aggregate.gb-.145)*.36,1));
// The sidewalk slabs and granite curbs have their own mineral colours.
// Vary the sheen at the slab scale so highlights break up across seams.
float slab=1-smoothstep(.015,.032,distance(Tint,float3(132,129,124)/255.));
float curb=1-smoothstep(.015,.032,distance(Tint,float3(170,171,164)/255.));
float walk=max(slab,curb);
// Porous pavement darkens at damp edges. Leave painted trim and railings
// unaffected. The material also runs on non-pavement district geometry.
#include "weathering.hlsl"
BAY_FIELD(mineral,UV*1.33+47.13)
BAY_FIELD(sand,UV*24.7)
#undef BAY_FIELD
float wick=1.-smoothstep(.012,.11+.063*mineral.x,min(joint.x,joint.y));
float film=smoothstep(.065,.23,stains*.68+aggregate.r*.32);
film=saturate(film+.29*mineral.x+.25*wick);
// Stone under an awning dries first. Recessed joints retain a thin
// sheen after the individual slab faces have dried.
float slabWet=0., puddle=0.;
[branch] if(walk>.001){
    float2 pavementXY=WorldPoint.xy*.01;
    #include "cover.hlsl"
    puddle=standing*smoothstep(.42,.91,film);
    slabWet=saturate(damp*(.78+.42*film+.23*wick));
}
base*=1.-walk*slabWet*(.13+.29*film);
base*=1.+walk*(.18*sand.x-.19*wick+.072*mineral.x);
rough=lerp(rough,lerp(.69,.38-.14*film,slabWet)-.11*puddle+.09*seam+.05*curb,walk);
rough+=walk*.064*sand.x*(1.-film);
bump=normalize(lerp(bump,float3((aggregate.gb-.15)*.22-.029*sand.yz*(1.-film),1),walk));
