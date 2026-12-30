float3 panel=Texture2DSample(MapTex,MapTexSampler,UV).rgb;
float3 glow=panel*(UV.y<.5 ? 5 : 2.35);
float3 base=panel*.23;
float rough=.23;
