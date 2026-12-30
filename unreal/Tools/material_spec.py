"""Inputs and outputs shared by UE's Custom nodes and offline shader tests."""
from pathlib import Path

SHADERS = Path(__file__).resolve().parent / 'Shaders'
MATERIALS = {
    'road': ('UV Tint MapTex Clock Rain SurfaceState CoverOrigin CoverTex ContactTex StormTex StormFrame LayoutMode ViewDir ElevationTex FallbackStrength ReflectionTest Foot0 Foot1 Foot2 Foot3 Foot4 Foot5 Foot6 Foot7 Foot8 Foot9 Shape0 Shape1 Shape2 Shape3 Shape4 Shape5 Shape6 Shape7 Shape8 Shape9', 'base rough metal bump offset glow spec'),
    'facade': ('UV Tint MapTex ViewDir', 'base rough metal glow'),
    'trim': ('UV Tint MapTex SurfaceState CoverOrigin CoverTex WorldPoint', 'base rough metal bump'),
    'signs': ('UV MapTex', 'base rough glow'),
    'lamps': ('Tint NorthLight EastLight WalkLight', 'base rough glow offset'),
    'vehicle': ('UV Tint Power SurfaceNormal ViewDir MapTex LocalXY LocalEye Radius Heading WheelAngle Brake BodyTint RunningLights Indicator HalfBody Rain Daylight PlateID Occupied Axle Track Steer CabinHeight Distant', 'base rough metal glow coat finishRough offset'),
    'prop': ('UV Tint Power', 'base rough metal glow'),
    'shop': ('UV Tint MapTex ViewDir ElevationTex', 'base rough metal spec glow'),
}
PINS = {'coat':'CUSTOM_DATA0', 'finishRough':'CUSTOM_DATA1', 'spec':'SPECULAR', 'offset':'WORLD_POSITION_OFFSET', 'base': 'BASE_COLOR', 'rough': 'ROUGHNESS', 'metal': 'METALLIC',
        'glow': 'EMISSIVE_COLOR', 'bump': 'NORMAL'}


def surface_code(kind):
    # Inline project-local includes for both UE Custom nodes and offline GLSL tests.
    body = (SHADERS / (kind + '.hlsl')).read_text()
    include = '#include "weathering.hlsl"'
    if include in body:
        body = body.replace(include, (SHADERS / 'weathering.hlsl').read_text())
    return body.replace('#include "cover.hlsl"', (SHADERS/'cover.hlsl').read_text())


def shader(kind, output):
    if kind=='vehicle' and output=='offset':
        return (SHADERS/'wheels.hlsl').read_text()
    if kind=='road' and output=='offset':
        return (SHADERS/'road.hlsl').read_text().split('// Surface')[0] + '\nreturn offset;'
    return surface_code(kind) + '\nreturn ' + output + ';\n'


# Per-component controls. Pixel-only inputs cannot feed vertex displacement.
SCALARS = dict(Distant=0., NorthLight=0., EastLight=2., WalkLight=0., LayoutMode=0., ReflectionTest=0., FallbackStrength=0.35, Radius=0., Heading=0., WheelAngle=0., Brake=0., RunningLights=1., Indicator=0., HalfBody=2.45, Daylight=1., PlateID=1459., Occupied=0., Axle=1.455, Track=.821, Steer=0., CabinHeight=1.46)
VECTORS = dict(SurfaceState=(.83,.56,1.,0.),CoverOrigin=(0.,0.,0.,0.),BodyTint=(1.,1.,1.,1.))
VECTORS.update({f"Foot{i}":(0.,0.,0.,0.) for i in range(10)})
VECTORS.update({f"Shape{i}":(0.,1.,0.,0.) for i in range(10)})
