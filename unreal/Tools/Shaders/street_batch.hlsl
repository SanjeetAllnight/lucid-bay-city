// Vertex alpha is constant across each face. Keep expensive samples local
// to the matching surface. Traffic lenses with vertex motion stay separate.
Metallic=0.;
Relief=float3(0,0,1);
SpecularOut=.5;
Radiance=0.;
[branch] if (Kind < .16667)
{
    #include "trim.hlsl"
    Rough=rough;
    Metallic=metal;
    Relief=bump;
    return base;
}
[branch] if (Kind < .5)
{
    float3 bulb=pow(saturate(Tint),2.2);
    Rough=.18;
    Radiance=bulb*18.*CityGlow;
    return bulb;
}
[branch] if (Kind < .75)
{
    #include "shop.hlsl"
    Rough=rough;
    Metallic=metal;
    SpecularOut=spec;
    Radiance=glow*ShopGlow;
    return base;
}
[branch] if (Kind < .92)
{
    // Printed paper, enamel plates and shop light boxes share an atlas.
    // R is backlight intensity and G is the amount of protective lacquer.
    float3 ink=Texture2DSample(PrintTex,PrintTexSampler,UV).rgb;
    Rough=lerp(.71,.29,Tint.g);
    SpecularOut=.32;
    Radiance=ink*(.024+Tint.r*2.15*ShopGlow);
    return ink*(.81-.44*Tint.r);
}
{
    #include "signs.hlsl"
    Rough=rough;
    Radiance=glow*SignGlow;
    return base;
}
