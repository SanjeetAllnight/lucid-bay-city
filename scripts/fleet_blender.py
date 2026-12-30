"""Create an editable Blender copy of the exact Unreal vehicle geometry.

Run ./blender.sh -b -P scripts/fleet_blender.py after ./unreal.sh --prepare.
"""
import json
import sys
from pathlib import Path
import bpy
from mathutils import Vector
import numpy as np

root=Path(__file__).resolve().parents[1]
data=root/'build/ue/BayCity'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
materials={}
district='--district' in sys.argv
descriptions=(json.loads((data/'district_fleet.json').read_text()) if district else
              json.loads((data/'scene.json').read_text())['meshes'])
for index,m in enumerate(descriptions):
    if m['material']!='vehicle': continue
    with open(data/(m['name']+'.bin'),'rb') as f:
        v=np.fromfile(f,'<f4',count=12*m['vertices']).reshape(-1,12)
        faces=np.fromfile(f,'<i4').reshape(-1,3)
    name=m['name'][3 if district else 8:]
    mesh=bpy.data.meshes.new(name)
    xyz=v[:,:3]*[.01,-.01,.01]
    mesh.from_pydata(xyz.tolist(),[],faces.tolist())
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(obj)
    slots,ids=np.unique(v[faces[:,0],6:],axis=0,return_inverse=True)
    for vals in slots:
        key=tuple(vals)
        if key not in materials:
            rough,metal,r,g,b,e=vals
            mat=bpy.data.materials.new('Finish %02d'%len(materials))
            mat.use_nodes=True
            col=(r,g,b,1.)
            mat.diffuse_color=col
            params=mat.node_tree.nodes.get('Principled BSDF').inputs
            params['Base Color'].default_value=col
            params['Metallic'].default_value=metal if e!=-3 else .08
            if abs(rough-.185)<.002:
                params['Coat Weight'].default_value=.96
                params['Coat Roughness'].default_value=.108
            params['Roughness'].default_value=rough
            params['Emission Color'].default_value=col
            params['Emission Strength'].default_value=max(0.,e*8)
            materials[key]=mat
        mesh.materials.append(materials[key])
    for poly,slot in zip(mesh.polygons,ids.ravel()):
        poly.use_smooth=True
        poly.material_index=int(slot)
    mesh.normals_split_custom_set_from_vertices((v[:,3:6]*[1,-1,1]).tolist())
    if district:
        obj.location.x=(index//5)*11-11
        obj.location.y=4.2*(index%5-2)
    else:
        obj.location.y=6*['taxi','pearl','saloon','garnet'].index(name)

bpy.ops.mesh.primitive_plane_add(size=150)
ground=bpy.context.object
floor=bpy.data.materials.new('Floor')
floor.diffuse_color=(.09,.11,.14,1)
ground.data.materials.append(floor)
scene.world=bpy.data.worlds.new('Softbox')
scene.world.color=(.6,.65,.72)
for x,y,z,power in [(1,-3,6,800),(-3,4,4,1000)]:
    bpy.ops.object.light_add(type='AREA', location=(x,y,z))
    light=bpy.context.object
    light.rotation_euler=(-light.location).to_track_quat('-Z','Y').to_euler()
    light.data.energy=power
    light.data.shape='RECTANGLE'
    light.data.size=5
    light.data.size_y=1.8
bpy.ops.object.camera_add()
scene.camera=cam=bpy.context.object
scene.render.engine='CYCLES'
scene.cycles.samples=4
scene.cycles.use_denoising=True
scene.render.resolution_x=960
scene.render.resolution_y=540
scene.render.resolution_percentage=100
if district:
    cam.location=(28,-22,29)
    cam.rotation_euler=(Vector((0,0,1))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=31
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'artwork/DistrictFleet.blend'),compress=True)
else:
    for view,x in [('rear',-6.2),('front',6.2)]:
        cam.location=(x,-6,2.45)
        cam.rotation_euler=(Vector((0,0,.75))-cam.location).to_track_quat('-Z','Y').to_euler()
        cam.data.lens=55
        scene.render.filepath=str(data.parent/('taxi-'+view+'.png'))
        bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'artwork/BayCityFleet.blend'),compress=True)
