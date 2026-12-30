"""LUCID's editable streetscape. Run with Blender 4.3 in background mode."""
from pathlib import Path
from math import pi, sin, cos, radians
import bpy
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.edit.use_global_undo=False
def mat(name,rgb,metal=.1,rough=.4,emit=0):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    c=[((v/255+.055)/1.055)**2.4 for v in bytes.fromhex(rgb)]+[1.]
    m.diffuse_color=c
    base=m.node_tree.nodes.get('Principled BSDF').inputs
    base['Base Color'].default_value=c
    base['Metallic'].default_value=metal
    base['Roughness'].default_value=rough
    if emit:
        base['Emission Color'].default_value=c
        base['Emission Strength'].default_value=emit
    return m

black=mat('Vulcan rubber','151922',.05,.74)
rim=mat('Turned alloy','b9c0c3',.84,.22)
steel=mat('Galvanized metal','606d76',.68,.38)
charcoal=mat('Coated steel','242e39',.54,.26)
glass=mat('Blue tinted safety glass','243645',.65,.085)
red=mat('Ruby tail light','f4140a',.17,.16,1.8)
white=mat('LED','f5f3d6',.1,.18,4)
amber=mat('Amber','ff9c1e',.02,.26,2.6)
orange=mat('Vermilion enamel','bc2910',.36,.32)
blue=mat('Bus stop blue','0d6bc6',.25,.35,.28)
paper=mat('Enamel white','f5eddc')
wood=mat('Seat timber','915034')
def start(label):
    global objects
    objects=[]
    bpy.ops.object.select_all(action='DESELECT')
def obj(m,bevel=0,shade=False):
    o=bpy.context.object
    o.data.materials.append(m)
    if bevel:
        mod=o.modifiers.new('Machined bevels','BEVEL')
        mod.width=bevel
        mod.segments=3
        mod.harden_normals=True
    if shade:
        for f in o.data.polygons: f.use_smooth=True
    objects.append(o)
    return o
def box(p,size,m,b=.008,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cube_add(size=1,location=p)
    o=bpy.context.object
    for v in o.data.vertices:
        for i in range(3): v.co[i]*=size[i]
    o.rotation_euler=rot
    return obj(m,b)
def cyl(p,r,l,m,axis=2,b=.006,n=20):
    rot=[(0,pi/2,0),(pi/2,0,0),(0,0,0)][axis]
    bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=l,location=p,rotation=rot)
    return obj(m,b)
def mesh(points,faces,m,b=.01):
    data=bpy.data.meshes.new('Body')
    data.from_pydata(points,[],faces)
    data.update()
    o=bpy.data.objects.new('Body',data)
    bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active=o
    return obj(m,b)
def beam(a,b,r,m):
    a,b=Vector(a),Vector(b)
    return box((a+b)/2,(r,r,(b-a).length),m,.005,(b-a).to_track_quat('Z','Y').to_euler())
def finish(name,loc):
    # Merge static geometry by material before exporting the module.
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects:o.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.object.convert(target='MESH')
    bpy.ops.object.join()
    o=bpy.context.object
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    o.name=name
    bpy.ops.export_scene.gltf(filepath=str(root/'game/props'/f'{name}.glb'),use_selection=True,export_yup=True,export_format='GLB',export_cameras=False,export_lights=False)
    o.location=loc

def body(rows,m,b):
    pts=[]
    faces=[]
    for y,w,z,h,t in rows:
        pts.extend([(-w,y,z),(w,y,z),(t,y,h),(-t,y,h)])
    for k in range(0,len(pts)-4,4):
        for j in range(4):
            a=k+j
            c=k+(j+1)%4
            faces.append((a,a+4,c+4,c))
    faces.extend([(0,1,2,3),tuple(range(len(pts)-1,len(pts)-5,-1))])
    return mesh(pts,faces,m,b)

for i,(color,taxi) in enumerate([('ffac12',True),('506574',False),('eeeae3',False),('742322',False)]):
    start('car')
    paint=mat('Lacquer '+color,color,.36,.19)
    body([(-2.32,.812,.30,.79,.815),(-2.16,.952,.22,.93,.90),(-1.51,.968,.21,1.01,.941),
          (-.43,.96,.202,.958,.916),(1.32,.948,.22,.89,.91),(2.07,.929,.25,.852,.86),(2.30,.82,.30,.69,.81)],paint,.062)
    body([(-1.58,.881,.972,.991,.88),(-.88,.908,.95,1.397,.75),(-.55,.90,.93,1.466,.727),
          (.36,.897,.915,1.45,.71),(1.29,.855,.876,.895,.84)],glass,.02)
    box((0,-.124,1.453),(1.464,1.31,.091),paint,.041,(radians(-1),0,0))
    box((0,2.259,.505),(1.57,.102,.27),black,.052)
    box((0,-2.32,.522),(1.43,.042,.1),charcoal)
    for z in [.41,.46,.51,.56,.61]: box((0,2.316,z),(.93,.019,.011),steel)
    for s in (-1,1):
        beam((s*.87,-1.58,.98),(s*.71,-.66,1.46),.092,paint)
        beam((s*.723,.45,1.47),(s*.891,1.286,.886),.056,paint)
        beam((s*.91,-.23,.947),(s*.73,-.22,1.46),.074,black)
        beam((s*.919,-1.45,1.006),(s*.91,1.25,.896),.022,rim)
        box((s*.965,-.03,.28),(.032,2.13,.074),charcoal)
        box((s*.967,-.03,.37),(.026,2.115,.028),rim)
        for y in [-1.51,1.51]:
            for k in range(11):
                a=k*pi/10.
                box((s*.974,y+.392*cos(a),.341+.392*sin(a)),(.046,.135,.037),charcoal,.007,(a-pi/2,0,0))
        box((s*.991,.788,.991),(.233,.24,.114),paint,.043)
        box((s*.996,.694,.993),(.161,.045,.075),rim,.018)
        for y in (-.995,-.09,.821):
            box((s*.962,y,.606),(.008,.013,.56),charcoal)
        for y in (-.83,.13):
            box((s*.966,y,.808),(.036,.19,.035),rim)
        for y in [-1.51,1.51]:
            cyl((s*.904,y,.349),.353,.236,black,0,.043,32)
            cyl((s*1.023,y,.349),.236,.032,rim,0,.012,32)
            cyl((s*1.041,y,.349),.212,.008,charcoal,0,.002,32)
            for j in range(10):
                a=pi*j/5
                box((s*1.05,y+.136*sin(a),.349+.136*cos(a)),(.025,.043,.179),rim,.005,(-a,0,0))
            cyl((s*1.062,y,.349),.064,.025,steel,0)
        box((s*.618,2.234,.729),(.402,.14,.107),white,.032)
        box((s*.62,-2.28,.732),(.438,.112,.175),charcoal,.032)
        for row in (0,1):
            box((s*.62,-2.343,.712+row*.063),(.385,.03,.037),red,.013)
        box((s*.89,-1.67,.762),(.085,.86,.044),rim)
        box((s*.87,-1.956,.59),(.053,.42,.041),rim)
        box((s*.69,-2.06,.203),(.17,.32,.086),black,.022)
        box((s*.30,1.305,.951),(.018,1.147,.022),steel,.008,(-.077,0,0))
        box((s*.60,-2.305,.4),(.24,.05,.032),red)
        if taxi:
            box((s*.969,-.126,.642),(.01,2.07,.093),black,0)
            for j in range(22):
                box((s*.975,-1.072+j*.091,.618+.044*(j%2)),(.014,.046,.04),paper,0)
            cyl((s*.967,.393,.571),.155,.032,charcoal,0)
    for s in (-1,1):
        box((0,s*2.332,.618),(.48,.027,.135),paper,.01)
        for j in range(7): box((j*.046-.145,s*2.349,.618),(.023,.01,.084),black,.001)
    if taxi:
        box((0,-.1,1.524),(.76,.36,.051),charcoal)
        box((0,-.1,1.64),(.58,.24,.185),amber,.042)
        for s in (-1,1):
            bpy.ops.object.text_add(location=(0,s*.223,1.594),rotation=(pi/2,0,pi if s>0 else 0))
            t=bpy.context.object
            t.data.body='T A X I'
            t.data.align_x='CENTER'
            t.data.size=.13
            t.data.extrude=.002
            obj(black)
    finish(['taxi','saloon','pearl','garnet'][i],(i*3,0,0))

start('shelter')
for x in [-2.3,-1.35,1.35,2.3]:
    box((x,.643,1.45),(.113,.14,2.9),charcoal)
    box((x,.643,.09),(.27,.31,.18),steel)
for x in [-2.3,2.3]:
    box((x,-.66,1.42),(.12,.135,2.84),charcoal)
    box((x,0,2.78),(.13,1.64,.16),charcoal)
for x in [-1.21,1.21]:
    box((x,0,.235),(.15,.54,.47),steel)
for j in range(6):box((0,-.33+j*.112,.5),(3.11,.098,.056),wood)
for z in [.66,.815,.98]:box((0,.315,z),(3.1,.045,.126),wood)
box((0,.64,1.73),(4.6,.09,.146),steel)
box((0,0,2.93),(5.13,2.03,.22),charcoal,.042)
box((0,0,3.076),(4.99,1.92,.08),steel)
box((0,-1.02,2.93),(5.01,.036,.129),blue)
box((0,-.72,2.8),(4.34,.14,.062),white)
box((-2.3,0,1.56),(.132,1.38,2.34),black)
box((-2.3,0,1.56),(.156,1.22,2.15),blue)
for j in range(4):
    box((-2.3,.37-j*.162,2.3),(.16,.103,.362),white)
for j in range(9):
    box((-2.3,0,1.91-j*.135),(.17,1.05,.042),paper)
finish('shelter',(0,7,0))
start('hydrant')
cyl((0,0,.49),.139,.99,orange,2,.015)
for z in [.07,.19,.865,.92]:cyl((0,0,z),.18,.045,orange,2)
cyl((0,0,.634),.093,.521,orange,0)
for s in [-1,1]:cyl((s*.26,0,.634),.112,.068,steel,0)
bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=.16,location=(0,0,.929))
obj(orange)
cyl((0,0,1.09),.061,.076,steel,2,.012,6)
finish('hydrant',(4,7,0))
start('litter')
cyl((0,0,.47),.34,.92,charcoal)
for i in range(16):
    a=pi*i/8
    box((.34*sin(a),.34*cos(a),.465),(.026,.029,.86),steel,.003)
cyl((0,0,.92),.368,.068,steel)
cyl((0,0,.96),.272,.03,black)
finish('bin',(6,7,0))
start("metro")
# A 17 m elevated rail car. Side windows and the ribbed body are individual
# parts, with a separate sill, recessed doors, roof equipment and bogies.
body([(-8.36,1.28,.65,3.56,1.31),(-8.1,1.5,.61,3.85,1.41),
      (8.1,1.5,.61,3.85,1.41),(8.36,1.28,.65,3.56,1.31)],steel,.092)
box((0,0,3.85),(2.58,15.9,.19),rim,.08)
for s in (-1,1):
    box((0,5.2*s,4.02),(1.8,3.5,.26),charcoal)
    box((0,5.2*s,.51),(2.01,3.21,.61),black)
    box((0,s*8.41,2.17),(1.48,.26,2.32),black)
    box((s*1.48,0,2.63),(.077,16.16,1.29),charcoal,.017)
    box((s*1.501,0,1.74),(.062,16.14,.32),blue)
    box((s*1.51,0,1.9),(.078,16.15,.071),amber)
    for j in range(5):
        box((s*1.51,0,.9+j*.134),(.024,16.11,.038),rim)
    for y in [-7.18,-4,-2.37,2.37,4,7.18]:
        box((s*1.536,y,2.666),(.052,1.407,.88),white,.019)
        box((s*1.572,y,2.952),(.032,1.42,.042),charcoal)
        box((s*1.576,y,2.28),(.04,1.42,.17),glass)
    for y in [-5.6,0,5.6]:
        for k in [-1,1]:
            box((s*1.561,y+k*.39,1.97),(.087,.75,2.56),rim)
            box((s*1.612,y+k*.39,2.6),(.036,.485,1.07),glass)
    for y in [-6.16,-4.28,4.28,6.16]:
        cyl((s*.98,y,.395),.39,.22,black,0)
        cyl((s*1.1,y,.395),.245,.13,steel,0)
finish('metro',(-7,2,0))

bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'artwork/city_kit.blend'),compress=True)
