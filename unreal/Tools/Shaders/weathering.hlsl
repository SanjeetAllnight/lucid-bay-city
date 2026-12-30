// Signed C1 value noise and analytical XY slopes. Integer lattice coordinates
// keep negative street blocks continuous and avoid a repeating tile. Filter
// out subpixel cells at oblique angles before they can sparkle in reflections.
#define BAY_FIELD(Result, Position) \
float3 Result=0.; \
{ \
    float2 coord = (Position); \
    float2 footprint = fwidth(coord); \
    float visibility = 1.-smoothstep(.32,.91,max(footprint.x,footprint.y)); \
    [branch] if(visibility>0.) { \
        uint2 cell = asuint(int2(floor(coord))); \
        uint4 hash4 = cell.x*0x9e3779b1u + cell.y*0x85ebca77u + uint4(0u,0x9e3779b1u,0x85ebca77u,0x24234428u); \
        hash4 ^= hash4 >> 16u; \
        hash4 *= 0x7feb352du; \
        hash4 ^= hash4 >> 15u; \
        hash4 *= 0x846ca68bu; \
        float4 values = float4(hash4 >> 8u)*(2./16777216.)-1.; \
        float2 f = frac(coord); \
        float2 w = f*f*(3.-2.*f); \
        float2 row = lerp(values.xz,values.yw,w.x); \
        float2 slopeXY = float2(lerp(values.y-values.x,values.w-values.z,w.y),row.y-row.x)*6.*f*(1.-f); \
        Result = float3(lerp(row.x,row.y,w.y),slopeXY)*visibility; \
    } \
}
