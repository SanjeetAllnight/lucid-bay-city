"""Offline checks. This deliberately makes no claim about Unreal's shader compiler."""
from collections import Counter
from pathlib import Path
import json
import subprocess
import tempfile
import numpy as np
from prepare import OUT, GAME
from fleet import MODELS
from material_spec import MATERIALS, shader, SCALARS, VECTORS


def check_shaders():
    # The Unreal renderer supplies the texture macro and the corresponding sampler.
    declarations = {'CoverTex':'', 'WorldPoint':'float3 WorldPoint=float3(uv,0.);', 'Tint': 'float3 Tint=float3(uv,0.4);', 'UV': 'float2 UV=uv;',
                    'ElevationTex':'', 'StormFrame':'float StormFrame=24;', 'StormTex':'', 'ContactTex':'', 'Rain': 'float Rain=.8;', 'Clock': 'float Clock=uv.x;', 'ViewDir': 'float3 ViewDir=normalize(float3(uv,1));',
                    'LocalEye': 'float3 LocalEye=float3(0,1,0);','LocalXY':'float2 LocalXY=uv;', 'SurfaceNormal': 'float3 SurfaceNormal=float3(0,0,1);', 'Power': 'float2 Power=uv;', 'MapTex': ''}
    declarations.update({k:f'float {k}=uv.x;' for k in SCALARS})
    declarations.update({k:f'float3 {k}=float3(uv,1);' for k in VECTORS})
    with tempfile.TemporaryDirectory() as td:
        for kind, (inputs, outputs) in MATERIALS.items():
            header = """Texture2D MapTex;
SamplerState MapTexSampler;
Texture2D ElevationTex;
SamplerState ElevationTexSampler;
Texture2D ContactTex;
SamplerState ContactTexSampler;
Texture2D StormTex;
SamplerState StormTexSampler;
Texture2D CoverTex;
SamplerState CoverTexSampler;
#define Texture2DSample(t,s,u) t.Sample(s,u)
"""
            for output in outputs.split():
                result = 'float' if output in ['rough', 'metal', 'spec', 'coat', 'finishRough'] else 'float3'
                text = header + result + ' main(float2 uv:TEXCOORD0) : SV_Target0 {\n'
                text += '\n'.join(declarations[s] for s in inputs.split()) + '\n'
                text += shader(kind, output) + '}'
                spv = str(Path(td)/(kind+'_'+output+'.spv'))
                subprocess.run(['glslc','-x','hlsl','-fshader-stage=fragment','-o',spv,'-'],
                               input=text, text=True, check=True)
                subprocess.run(['spirv-val',spv], check=True)
    count = sum(len(outputs.split()) for _, outputs in MATERIALS.values())
    print(count, 'material outputs compiled with glslc and passed spirv-val.')


def check_meshes():
    scene = json.loads((OUT/'scene.json').read_text())
    names = {m['name'] for m in scene['meshes']}
    assert len(names) == len(scene['meshes'])
    assert all(name in names for name, _, _ in scene['instances'])
    np.testing.assert_allclose(scene['spawn'], [-6100,195,207.035], atol=.01)
    shelters=np.fromfile(GAME.parent/'unreal/Content/Survey/shelters.bin','<f4').reshape(-1,5)
    assert len(shelters)==len(scene['canopies'])+1 and np.isfinite(shelters).all()
    assert np.all(shelters[:,2:4]>shelters[:,:2])
    assert set(rec[-1] for rec in scene['canopies'])==set(range(12))
    assert len(scene['instances']) == 137 and len(scene['lights']) > 0
    counts = Counter()
    east = []
    rooms = set()
    fleet = set()
    for mesh in scene['meshes']:
        mat = mesh['material']
        counts[mat] += mesh['triangles']
        with (OUT/(mesh['name']+'.bin')).open('rb') as source:
            v = np.fromfile(source, '<f4', 12*mesh['vertices']).reshape(-1,12)
            t = np.fromfile(source, '<i4').reshape(-1,3)
        assert len(t)==mesh['triangles'] and t.min()>=0 and t.max()<len(v)
        assert np.isfinite(v).all()
        np.testing.assert_allclose(np.linalg.norm(v[:,3:6],axis=1),1,atol=.001)
        edges = np.stack([t, np.roll(t,1,1)],axis=2).reshape(-1,2)
        edges.sort(axis=1)
        _, uses = np.unique(edges.view('<i8'),return_counts=True)
        assert uses.max()<=2, mesh['name']
        a,b,c = v[t,:3].transpose(1,0,2)
        n = np.cross(c-a,b-a)
        assert (np.linalg.norm(n,axis=1)>0).all(), mesh['name']
        assert ((n*v[t[:,0],3:6]).sum(1)>=0).all(), mesh['name']
        if mat=='vehicle':
            fleet.add(mesh['name'].removeprefix('SM_prop_'))
            assert mesh['origin']==[0,0,0] and len(t)<36000
            # Each wheel touches the ground in model space. Check the lights
            # are facing the same way as the scene's existing practical lights.
            for end in (-1,1):
                for side in (-1,1):
                    footprint=(v[:,0]*end>100)&(v[:,1]*side>65)
                    assert abs(v[footprint,2].min())<.01
                    lights=v[footprint&(v[:,11]>.2)]
                    assert len(lights)>0
                    if end==1:
                        assert lights[:,10].max()>.8
                    else:
                        assert lights[:,8].max()>.9
            assert np.ptp(v[:,1])<245 and np.ptp(v[:,0])<520
        if mat=='facade':
            walls=v[v[:,10]<.99]
            np.testing.assert_allclose(walls[:,6],np.where(walls[:,6]<13,0,26.75),atol=.001)
            floors=walls[:,7]/3.45
            np.testing.assert_allclose(floors,np.rint(floors),atol=.001)
        if mat=='shop':
            panes=v[v[:,8]<.97]
            assert ((panes[:,6:8]>=0)&(panes[:,6:8]<=1)).all()
            rooms.update(np.floor(panes[:,8]*8).astype(int))
        if mat=='road':
            east.extend(v[(v[:,6]==22.5)&(v[:,7]==32.5),8]*120)
    assert set(counts)==set(MATERIALS) and east
    data = np.fromfile(GAME/'city.bin','<f4').reshape(2,31,128,128)
    from PIL import Image
    assert fleet==set(MODELS)
    assert rooms==set(range(8))
    mask=np.asarray(Image.open(OUT/'Contact.png'))[:,:,0]
    assert mask.shape==(2048,2048) and mask.max()==255
    atlas=np.asarray(Image.open(OUT/'Storm.png'))[:,:,0]
    decoded=atlas.reshape(4,128,8,128).transpose(0,2,1,3).reshape(32,128,128)
    np.testing.assert_allclose(decoded[:31]*.0006,data[0],atol=.000301)
    np.testing.assert_array_equal(decoded[31],decoded[30])
    pair=np.asarray(Image.open(OUT/'StormPair.png'))
    assert pair.shape==(512,1024,3)
    for ch in (0,1):
        dec=pair[:,:,ch].reshape(4,128,8,128).transpose(0,2,1,3).reshape(32,128,128)
        np.testing.assert_allclose(dec[:31]*.0006,data[ch],atol=.000301)
        np.testing.assert_array_equal(dec[31],dec[30])
    runtime=np.fromfile(GAME.parent/'unreal/Content/Survey/depths.bin','<f4')
    np.testing.assert_array_equal(runtime,data.ravel())
    np.testing.assert_allclose(east, data[0,24,70,68]*1000, atol=.001)
    print(len(names), 'static meshes checked,', sum(counts.values()), 'triangles, East Market', round(float(east[0]),1),'mm')


if __name__ == '__main__':
    check_shaders()
    check_meshes()
