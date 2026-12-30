// Coordinates begin at the base of each tower wall, in metres.
float side=round(Tint.b*4);
float style=floor(Tint.r*6);
float tile=style<2 ? 2 : style==2 ? 0 : style==4 ? 3 : 1;
float2 bay=UV/float2(26.75/9,3.45);
float2 id=floor(bay);
float2 local=frac(bay);
float2 tileId=float2(fmod(tile,2.),floor(tile*.5));
float elevation=floor(Tint.g*127.)+side*23.;
float3 hash=frac(float3(id.x,id.y,elevation)*float3(.1031,.103,.0973));
hash+=dot(hash,hash.yzx+33.33);
float3 random=frac((hash.xxy+hash.yzz)*hash.zyx);
// Keep the brickwork continuous. Swap only the inset glass between
// matching rooms of the same architectural style.
float2 facadeUV=frac(bay/3.);
float2 gradX=ddx(bay)*.164;
float2 gradY=-ddy(bay)*.164;
float2 t=abs(local-.5);
float office=step(style,1.5);
float2 opening=lerp(float2(.203,.273),float2(.418,.375),office);
float2 pane=1-smoothstep(opening-.018,opening+.019,t);
float glazing=pane.x*pane.y;
float2 axis=side==0 ? float2(0,1) : side==1 ? float2(1,0) : side==2 ? float2(0,-1) : float2(-1,0);
float facing=saturate(abs(dot(float2(-axis.y,axis.x),ViewDir.xy)));
float2 ray=float2(-dot(axis,ViewDir.xy),-ViewDir.z)/max(.32,facing);
float2 room=(floor(random.xy*3.)+local+ray*.029)/3.;
float2 tc=.5*(tileId+float2(facadeUV.x,1-facadeUV.y)*.982+.009);
float2 rc=.5*(tileId+float2(room.x,1-room.y)*.982+.009);
float3 photo=MapTex.SampleGrad(MapTexSampler,tc,gradX,gradY).rgb;
float3 behind=MapTex.SampleGrad(MapTexSampler,rc,gradX,gradY).rgb;
float occupied=smoothstep(.46,.54,random.z);
float3 bulb=lerp(float3(.57,.77,1.),float3(1.,.66,.37),step(.34,random.y));
float blinds=step(.77,random.x)*smoothstep(.35+.45*random.y,.365+.45*random.y,local.y);
float shade=lerp(1.,.39,blinds);
float3 indoor=behind*(.18+.82*occupied)*shade;
float3 masonry=photo*lerp(.78,1.19,Tint.g);
// Projected cornices occlude a narrow strip below the sills.
float below=1-smoothstep(.0,.11,frac(.12-local.y));
float belt=1-smoothstep(0.,.06,frac(-bay.y/3.));
masonry*=1-.35*below*(1-smoothstep(.28,.34,t.x))-.34*belt;
float3 base=lerp(masonry,indoor*.36,glazing);
float rough=lerp(.58,.13+.08*random.y,glazing);
float metal=.18*glazing;
float fresnel=pow(1-facing,4);
// Across the street, an opposing facade moves in the glass while the
// sash and room stay anchored. Suppress subpixel rails at distance.
float2 across=frac((float2(UV.x,-UV.y)+ray*float2(-11.,9.))/float2(11.,12.));
float2 reflectedUV=.5*(float2(0,1)+.01+.98*across);
float3 reflected=MapTex.SampleLevel(MapTexSampler,reflectedUV,2.3).rgb;
float3 sky=lerp(reflected*float3(.24,.34,.44),float3(.062,.093,.136),
                smoothstep(.72,1.9,ray.y))*(.42+.63*fresnel)*(.96-.58*occupied);
float sashEdge=max(fwidth(bay.y),.003);
float sash=1-smoothstep(.007,.008+sashEdge,abs(local.y-.513));
sash*=1-smoothstep(.008,.04,sashEdge);
float3 light=indoor*(.27+1.63*occupied)*bulb+bulb*(.007+.075*occupied)*shade;
float3 glow=lerp(masonry*float3(.084,.091,.105),(light*(1-.7*fresnel)+sky)*(1-.75*sash),glazing);
base*=1-.61*glazing*sash;
if(side>3.5){base=.04;glow=0;rough=.66;}
