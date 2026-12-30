// The weave follows the bind pose. Suppress subpixel fibres before temporal
// upsampling. Small panels share this one material and a single mesh section.
float3 dye = pow(saturate(float3(RG,BK.x)),2.2);
int surface = (int)round(BK.y*10.);
float2 cm = Panel*10.;
float2 offset = cm*float2(1.04,1.37);
float2 cell = floor(offset);
float2 f = smoothstep(0.,1.,frac(offset));
float4 seed = dot(cell,float2(113,41))+float4(0,113,41,154);
float4 h = frac(seed*.1031);
h *= h + 33.33;
h = frac(h*(h+h));
float variation = lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y)-.5;
float px = max(length(ddx(cm)),length(ddy(cm)));
float thread = 1.-smoothstep(.06,.37,px);
float seam = 1.-smoothstep(.25,1.4,px);
float2 weave = sin(cm*float2(18.,22.))*thread;
float roughness = .63;
float metalness = 0.;
float2 relief = 0.;
float fill = .085;
float sheen = 0.;
if(surface<=2)
{
    // Shell, wool and the heavier backpack canvas.
    float rib = cos(cm.x*9.3+sin(cm.y*.53))*(1.-smoothstep(.16,.61,px));
    float grid = pow(abs(cos(cm.x*4.2)*cos(cm.y*4.2)),5.)*seam;
    float knit = surface==1?rib:0.;
    float wet = surface==0?Wetness:.36*Wetness;
    float grain = variation*seam;
    dye *= (1.+.16*grain+.08*weave.x*weave.y+.105*knit+.075*grid)*(1.-.14*wet);
    roughness = (surface==0?.56:surface==1?.88:.73)-wet*.19+.12*grain;
    relief = weave*.055+float2(knit*.15,grain*.11);
    sheen = surface==1?.034:.011;
}
else if(surface==3) { roughness=.41; dye*=1.+.2*variation*seam; }
else if(surface==4)
{
    fill=.128;
    roughness=.53+.06*variation*seam;
    dye*=1.+variation*seam*.055;
    relief=.018*weave;
}
else if(surface==5) { metalness=.72; roughness=.29; fill=.12; }
else if(surface==6) { metalness=.44; roughness=.13; dye*=.46; }
else if(surface==7) { roughness=.69; }
else if(surface==8) { roughness=.81; dye*=1.+.32*variation*seam; }
else { roughness=.33; metalness=.25; fill=.22; }
Rough=roughness;
Metal=metalness;
Relief=normalize(float3(relief,1.));
Indirect=dye*fill+sqrt(dye)*sheen;
return dye;
