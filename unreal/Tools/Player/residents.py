"""Build compact crowd head and hand templates from the local CC0 cache.

./blender.sh -b --factory-startup --python-exit-code 2 -P unreal/Tools/Player/residents.py
UE uses these only for the two nearest crowd tiers. All measurements are cm.
"""
from pathlib import Path
import struct

import bpy
import numpy as np

here = Path(__file__).resolve().parent
target = here.parents[1] / 'Content/Survey/Residents.bin'
data = np.load(here / 'anatomy.npz')


def reduce(part, points, faces, ratio):
    mesh = bpy.data.meshes.new(part)
    mesh.from_pydata(points.tolist(), [], faces.tolist())
    mesh.update()
    obj = bpy.data.objects.new(part, mesh)
    bpy.context.collection.objects.link(obj)
    mod = obj.modifiers.new('Contour reduction', 'DECIMATE')
    mod.ratio = ratio
    mod.use_collapse_triangulate = True
    dg = bpy.context.evaluated_depsgraph_get()
    baked = obj.evaluated_get(dg)
    out = baked.to_mesh()
    out.calc_loop_triangles()
    vertices = np.array([tuple(v.co) for v in out.vertices])
    triangles = np.array([tuple(t.vertices) for t in out.loop_triangles])
    assert np.max(np.abs(vertices)) < 32 and len(vertices) < 65536
    assert triangles.max() < len(vertices)
    # Local rest positions are stored at 0.01 mm resolution. Skinning and
    # transformed norms are determined at runtime for each resident's build.
    print(part, len(vertices), 'vertices', len(triangles), 'triangles')
    packed = np.rint(vertices * 1000).astype('<i2')
    baked.to_mesh_clear()
    bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.meshes.remove(mesh)
    return (struct.pack('<II', len(packed), len(triangles)) + packed.tobytes() +
            triangles.astype('<u2').tobytes())


blob = bytearray(b'LCFACE01')
for level, (head, hand) in enumerate(((.77, .55), (.20, .15))):
    blob += reduce(f'Head {level}', data['head'], data['skull'], head)
    blob += reduce(f'Hand {level}', data['hand'], data['fingers'], hand)
target.write_bytes(blob)
print('Saved', target, len(blob), 'bytes')
