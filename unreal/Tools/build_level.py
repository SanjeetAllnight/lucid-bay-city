"""Run in a fresh UE5 editor process via -ExecutePythonScript. No Python at play time."""
import json
from pathlib import Path
import struct
from math import atan2, atan, cos, degrees, radians, sin
import sys

import unreal as ue

PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(PROJECT/'Tools'))
from material_spec import MATERIALS, PINS, shader, SCALARS, VECTORS

ROOT = PROJECT.parent
DATA = ROOT / 'build/ue/BayCity'
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MAT = ue.MaterialEditingLibrary
ACTORS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
LEVELS = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
EDITOR = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
DEST = '/Game/BayCity'
HERE = (0, 0, 0)


def set_props(obj, **kwargs):
    for key, val in kwargs.items():
        obj.set_editor_property(key, val)
    return obj


def save(asset):
    if not ASSETS.save_loaded_asset(asset, False):
        raise RuntimeError('Failed to save ' + asset.get_path_name())


def texture(path):
    task = set_props(ue.AssetImportTask(), filename=str(path),
                     destination_path=DEST+'/Textures', automated=True, save=True)
    TOOLS.import_asset_tasks([task])
    objects = task.get_objects()
    if len(objects) != 1 or not isinstance(objects[0], ue.Texture2D):
        raise RuntimeError('Texture import failed: '+str(path))
    return objects[0]


def streetscape_maps(maps):
    for kind,name in [('facade','Frontage'),('shop','Interiors'),('trim','Concrete')]:
        path=DEST+'/Textures/'+name
        if ASSETS.does_asset_exist(path):
            maps[kind]=ASSETS.load_asset(path)
        else:
            tex=texture(PROJECT/'Tools'/(name+'.png'))
            set_props(tex, power_of_two_mode=ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
            save(tex)
            maps[kind]=tex
    # Frontage starts as a non-power-of-two PNG. The importer can retain
    # NoMipmaps even after POT stretching. Repair existing atlases as well.
    atlas=maps['facade']
    average=ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE
    if atlas.get_editor_property('mip_gen_settings') != average:
        set_props(atlas, mip_gen_settings=average)
        save(atlas)
    maps["vehicle"]=maps["facade"]
    return maps


def storm_texture():
    path=DEST+'/Textures/StormPair'
    atlas=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else texture(DATA/'StormPair.png')
    set_props(atlas, srgb=False, compression_settings=ue.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
              mip_gen_settings=ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    save(atlas)
    return atlas


def rain_material():
    path=DEST+'/Materials/M_rain'
    m=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        'M_rain',DEST+'/Materials',ue.Material,ue.MaterialFactoryNew())
    MAT.delete_all_material_expressions(m)
    # Thin, fast streaks lose most of their contrast against TAA history.
    # Keep depth testing so walls and the player can occlude them.
    set_props(m, blend_mode=ue.BlendMode.BLEND_TRANSLUCENT, shading_model=ue.MaterialShadingModel.MSM_UNLIT,
              two_sided=True, enable_responsive_aa=True,
              translucency_pass=ue.MaterialTranslucencyPass.MTP_BEFORE_DOF)
    tint=MAT.create_material_expression(m,ue.MaterialExpressionVertexColor,-740,-100)
    uv=MAT.create_material_expression(m,ue.MaterialExpressionTextureCoordinate,-740,180)
    alpha=set_props(MAT.create_material_expression(m,ue.MaterialExpressionCustom,-390,130),
        inputs=[set_props(ue.CustomInput(),input_name=n) for n in ('UV','Strength')],
        description='Soft tapered rain ribbon',output_type=ue.CustomMaterialOutputType.CMOT_FLOAT1,
        code="""float across=abs(2.*UV.x-1.);
float profile=1.-smoothstep(.22,1.,across);
float tip=smoothstep(.0,.14,UV.y)*(1.-smoothstep(.57,1.,UV.y));
return Strength*profile*tip;""")
    assert MAT.connect_material_expressions(tint,'A',alpha,'Strength')
    assert MAT.connect_material_expressions(uv,'',alpha,'UV')
    assert MAT.connect_material_property(tint,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    assert MAT.connect_material_property(alpha,'',ue.MaterialProperty.MP_OPACITY)
    save(m)


def material(kind, maps, existing=None):
    if existing:
        MAT.delete_all_material_expressions(existing)
    m = existing or TOOLS.create_asset('M_'+kind, DEST+'/Materials', ue.Material, ue.MaterialFactoryNew())
    ins, outs = MATERIALS[kind]
    # UE's Custom node supplies MapTexSampler for its TextureObject input.
    sources = {}
    for row, name in enumerate(ins.split()):
        if name in SCALARS or name in VECTORS:
            scalar=name in SCALARS
            expr=ue.MaterialExpressionScalarParameter if scalar else ue.MaterialExpressionVectorParameter
            node=MAT.create_material_expression(m,expr,-1120,row*220)
            set_props(node,parameter_name=name,default_value=SCALARS[name] if scalar else ue.LinearColor(*VECTORS[name]))
            sources[name]=node
            continue
        if name=='CoverTex':
            node=MAT.create_material_expression(m,ue.MaterialExpressionTextureObjectParameter,-1120,row*220)
            sources[name]=set_props(node,parameter_name='CoverTex',texture=ASSETS.load_asset(DEST+'/Textures/StormPair'),
                                   sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            continue
        expr = {'WorldPoint':ue.MaterialExpressionWorldPosition,'UV':ue.MaterialExpressionTextureCoordinate, 'Tint':ue.MaterialExpressionVertexColor,
                'LocalXY':ue.MaterialExpressionTextureCoordinate, 'LocalEye':ue.MaterialExpressionTransform,
                'SurfaceNormal':ue.MaterialExpressionPixelNormalWS,
                'ViewDir':ue.MaterialExpressionCameraVectorWS, 'MapTex':ue.MaterialExpressionTextureObject,
                'ContactTex':ue.MaterialExpressionTextureObject, 'ElevationTex':ue.MaterialExpressionTextureObject,
                'StormTex':ue.MaterialExpressionTextureObject, 'StormFrame':ue.MaterialExpressionScalarParameter,
                'Rain':ue.MaterialExpressionScalarParameter, 'Clock':ue.MaterialExpressionTime, 'Power':ue.MaterialExpressionTextureCoordinate}[name]
        node = MAT.create_material_expression(m, expr, -1120, row*220)
        if name == 'LocalEye':
            set_props(node, transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                      transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
            if not MAT.connect_material_expressions(sources['ViewDir'], '', node, ''):
                raise RuntimeError('Missing local view vector')
        if name == 'ElevationTex':
            set_props(node, texture=maps['facade'])
        if name == 'ContactTex':
            path=DEST+'/Textures/Contact'
            contact=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else texture(DATA/'Contact.png')
            set_props(node,texture=contact)
        if name == 'StormTex':
            set_props(node, texture=storm_texture(), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        if name == 'StormFrame':
            set_props(node, parameter_name='StormFrame', default_value=24.)
        if name == 'Rain':
            set_props(node, parameter_name='Rain', default_value=.75)
        if name == 'MapTex':
            set_props(node, texture=maps.get(kind,maps['grain']))
        if kind in ('prop','vehicle') and name in ('UV','Power'):
            set_props(node, coordinate_index=1 if name=='UV' else 2)
        sources[name] = node
    if kind in ('vehicle','road','trim'):
        # Share pixel noise, normal, reflection and contact calculations across
        # pins. Keep vertex movement independent of pixel-only derivatives.
        if kind=='vehicle':
            set_props(m, shading_model=ue.MaterialShadingModel.MSM_CLEAR_COAT)
        outputs=[k for k in outs.split() if k not in ('base','offset')]
        types=ue.CustomMaterialOutputType
        extra=[set_props(ue.CustomOutput(),output_name=k+'Pin',
                         output_type=types.CMOT_FLOAT3 if k in ('glow','bump') else types.CMOT_FLOAT1)
               for k in outputs]
        pins={k:v for k,v in sources.items() if k not in ('Heading','WheelAngle','Steer')}
        body=shader(kind,'base').replace('return base;', ''.join(k+'Pin='+k+';' for k in outputs)+'return base;')
        node=set_props(MAT.create_material_expression(m,ue.MaterialExpressionCustom,-580,0),
             description='Bay City '+kind+' surfaces',output_type=types.CMOT_FLOAT3,
             inputs=[set_props(ue.CustomInput(),input_name=k) for k in pins],
             additional_outputs=extra,code=body)
        for k,src in pins.items():
            if not MAT.connect_material_expressions(src,'',node,k): raise RuntimeError(k)
        for k in ['base']+outputs:
            pin=getattr(ue.MaterialProperty,'MP_'+PINS[k])
            if not MAT.connect_material_property(node,'' if k=='base' else k+'Pin',pin):
                raise RuntimeError('Missing '+kind+' output '+k)
        outs='offset' if 'offset' in outs.split() else ''
    for row, output in enumerate(outs.split()):
        node = MAT.create_material_expression(m, ue.MaterialExpressionCustom, -550, 2550 if kind=='vehicle' else row*360)
        size = 1 if output in ('rough','metal','spec') else 3
        pins=sources
        if kind=='vehicle' and output=='offset':
            pins={k:sources[k] for k in ('UV','Power','LocalXY','Heading','Radius','WheelAngle','Axle','Track','Steer')}
        elif kind=='road' and output=='offset':
            pins={k:sources[k] for k in ('UV','Tint','StormTex','StormFrame','LayoutMode')}
        inputs = [set_props(ue.CustomInput(), input_name=k) for k in pins]
        set_props(node, description=kind+' '+output,
                  output_type=getattr(ue.CustomMaterialOutputType,'CMOT_FLOAT'+str(size)),
                  code=shader(kind,output), inputs=inputs)
        for name, src in pins.items():
            if not MAT.connect_material_expressions(src, '', node, name):
                raise RuntimeError('Material pin missing: '+kind+' '+name)
        pin = getattr(ue.MaterialProperty, 'MP_'+PINS[output])
        if not MAT.connect_material_property(node, '', pin):
            raise RuntimeError('Material output failed: '+output)
    # With NullRHI the Vulkan preview performs the shader compile on first load.
    save(m)
    return m


def static_mesh(desc, mat, folder=None, update=None):
    name = desc['name']
    data = (DATA / (name+'.bin')).read_bytes()
    cut = 48*desc['vertices']
    if len(data) != cut+12*desc['triangles']:
        raise ValueError('Incomplete mesh: '+name)
    p, n, uv, colors, finish, power = [], [], [], [], [], []
    prop = desc['material'] in ('prop','vehicle')
    for x,y,z,nx,ny,nz,u,v,r,g,b,a in struct.iter_unpack('<12f',data[:cut]):
        p.append(ue.Vector(x,y,z))
        n.append(ue.Vector(nx,ny,nz))
        if prop:
            finish.append(ue.Vector2D(u,v))
            power.append(ue.Vector2D(a,z*.01))
            u,v = (x+.37*z)*.01, (y-.61*z)*.01
        uv.append(ue.Vector2D(u,v))
        colors.append(ue.LinearColor(r,g,b,a))
    tris = [ue.IntVector(*t) for t in struct.iter_unpack('<3i',data[cut:])]
    buffers = ue.GeometryScriptSimpleMeshBuffers(vertices=p,normals=n,uv0=uv,uv1=finish,
                                                 uv2=power,vertex_colors=colors,triangles=tris)
    dm = ue.DynamicMesh()
    ue.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, buffers)
    if dm.get_triangle_count() != len(tris):
        raise RuntimeError('Geometry Script dropped triangles: '+name)
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_recompute_normals=False, enable_recompute_tangents=True,
        enable_nanite=False, enable_collision=False)
    if update:
        asset=update
        copy_options=ue.GeometryScriptCopyMeshToAssetOptions(enable_recompute_normals=False,
            enable_recompute_tangents=True,enable_remove_degenerates=True)
        _,outcome=ue.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            dm,asset,copy_options,ue.GeometryScriptMeshWriteLOD())
    else:
        asset, outcome = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
            dm, (folder or DEST+'/Meshes')+'/'+name, options)
    if outcome != ue.GeometryScriptOutcomePins.SUCCESS or not asset:
        raise RuntimeError('Static mesh build failed: '+name)
    if not asset.get_editor_property('static_materials'):
        set_props(asset, static_materials=[ue.StaticMaterial(material_interface=mat)])
    else:
        asset.set_material(0, mat)
    if asset.get_material(0) != mat:
        raise RuntimeError('Missing material: '+name)
    save(asset)
    return asset


def place(cls, label, position=HERE, rotation=HERE, folder='Lighting'):
    actor = ACTORS.spawn_actor_from_class(cls,ue.Vector(*position),ue.Rotator(*rotation))
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def car_light(radius, energy):
    return (abs(radius-500)<.1 and abs(energy-2.7)<.01 or
            abs(radius-330)<.1 and abs(energy-1.62)<.01)


def park_vehicles(scene, actors):
    """Fit the axles to the local grade and point the beams away from the paint."""
    def ground(x,y):
        t=max(0,min(1,(abs(y)-300)/600))
        return .002*y+.00055*x+32*(1-t*t*(3-2*t))

    names={m['name'] for m in scene['meshes'] if m['material']=='vehicle'}
    cars={(name,round(p[0]),round(p[1])):(p,rot) for name,p,rot in scene['instances'] if name in names}
    count=0
    for actor in actors:
        if not isinstance(actor,ue.StaticMeshActor):
            continue
        mesh=actor.static_mesh_component.static_mesh
        if mesh is None or mesh.get_name() not in names:
            continue
        loc=actor.get_actor_location()
        p,rot=cars[(mesh.get_name(),round(loc.x),round(loc.y))]
        x,y=p[:2]
        yaw=rot[2]
        a,b=cos(radians(yaw)),sin(radians(yaw))
        def grade(u,v):
            return ground(x+a*u-b*v,y+b*u+a*v)
        pitch=degrees(atan((grade(145,0)-grade(-145,0))/290))
        roll=-degrees(atan((grade(0,83)-grade(0,-83))/166))
        z=.5*(grade(0,83)+grade(0,-83))
        actor.set_actor_location_and_rotation(ue.Vector(x,y,z),ue.Rotator(roll,pitch,yaw),False,True)
        count+=1
        if x*x+y*y>11400**2:
            continue
        for front in [True,False]:
            # Two short local beams at each end replace the old centre point lights.
            u=246 if front else -246
            for v in (-60,60):
                pos=(x+a*u-b*v,y+b*u+a*v,grade(u,v)+(73 if front else 80))
                angle=(0,-14 if front else -28,yaw if front else yaw+180)
                lamp=place(ue.SpotLight,'Fleet beam %03d %d %d'%(count,front,v),pos,angle,'Lighting/Fleet')
                light=lamp.get_component_by_class(ue.SpotLightComponent)
                light.set_mobility(ue.ComponentMobility.MOVABLE)
                set_props(light,intensity_units=ue.LightUnits.LUMENS,attenuation_radius=780 if front else 365,
                          source_radius=7,cast_shadows=False,max_draw_distance=4400,max_distance_fade_range=1200,
                          inner_cone_angle=12,outer_cone_angle=31 if front else 52)
                light.set_intensity(370 if front else 175)
                light.set_light_color(ue.LinearColor(.85,.91,1.,1.) if front else ue.LinearColor(1.,.017,.004,1.))
    if count!=len(cars):
        raise RuntimeError('Vehicle mismatch %d / %d'%(count,len(cars)))
    ue.log('LUCID aligned %d vehicles'%count)


def storefront_lights(canopies):
    # One downward practical per nearby entrance. A broad emitter and short
    # radius light the pavement without a shadow map per shop.
    count=0
    for (x,y,z),(nx,ny,_),length,width,style in canopies:
        if x*x+y*y>17200**2:
            continue
        shift=length*.5+19
        origin=(x+shift*nx,y+shift*ny,z+350)
        angle=(0,-74,degrees(atan2(ny,nx)))
        actor=place(ue.SpotLight,'Shop downlight %03d'%count,origin,angle,'Lighting/Entrances')
        light=actor.get_component_by_class(ue.SpotLightComponent)
        light.set_mobility(ue.ComponentMobility.MOVABLE)
        set_props(light,intensity_units=ue.LightUnits.LUMENS,source_radius=22,
                  attenuation_radius=686,cast_shadows=False,max_draw_distance=6900,
                  max_distance_fade_range=1700,inner_cone_angle=23,outer_cone_angle=56)
        cool=style in [3,7,9]
        tint=(.55,.77,1.) if cool else (1.,.55,.26)
        if style in [1,11]: tint=(.82,.36,.69)
        light.set_light_color(ue.LinearColor(*tint,1.))
        light.set_intensity(1620 if style in [0,6] else 1160 if cool else 1390)
        count+=1
    ue.log('LUCID shop downlights %d'%count)


def install_lighting(lights):
    place(ue.SkyAtmosphere, 'Coastal atmosphere')
    sun = place(ue.DirectionalLight, 'Break in the storm', rotation=(0,-14,147))
    key = sun.get_component_by_class(ue.DirectionalLightComponent)
    key.set_mobility(ue.ComponentMobility.MOVABLE)
    set_props(key, atmosphere_sun_light=True, light_source_angle=3.4,
              dynamic_shadow_distance_movable_light=13500)
    key.set_intensity(10.5)
    key.set_light_color(ue.LinearColor(1.,.73,.53,1.))
    sky = place(ue.SkyLight, 'Blue hour sky', (0,0,21000)).get_component_by_class(ue.SkyLightComponent)
    sky.set_mobility(ue.ComponentMobility.MOVABLE)
    sky.set_real_time_capture(True)
    sky.set_intensity(1.42)
    sky.set_light_color(ue.LinearColor(.63,.78,1.,1.))
    mist = place(ue.ExponentialHeightFog, 'Rain haze').get_component_by_class(ue.ExponentialHeightFogComponent)
    set_props(mist, fog_density=.026, fog_height_falloff=.23, enable_volumetric_fog=True,
              fog_inscattering_luminance=ue.LinearColor(.14,.2,.31,1.))
    for i, (p, color, radius, energy) in enumerate(lights):
        if car_light(radius,energy):
            continue
        light = place(ue.PointLight, 'Practical %03d'%i, p, folder='Lighting/Street')
        lamp = light.get_component_by_class(ue.PointLightComponent)
        lamp.set_mobility(ue.ComponentMobility.MOVABLE)
        # Restrict local shadow maps to the two key street lights beside the
        # parked cars. Lumen handles indirect illumination in the wider district.
        hero = radius > 1000 and abs(p[0]+5050)<40 and abs(p[1])<950
        set_props(lamp, intensity_units=ue.LightUnits.LUMENS, attenuation_radius=radius,
                  source_radius=19 if radius>1000 else 7, cast_shadows=hero,
                  max_draw_distance=8400, max_distance_fade_range=1800,
                  volumetric_scattering_intensity=.27)
        lamp.set_intensity(energy*(310 if radius>1000 else 115))
        lamp.set_light_color(ue.LinearColor(*(c**2.2 for c in color),1.))
    volume = place(ue.PostProcessVolume, 'Bay City grade')
    settings = volume.get_editor_property('settings')
    for prop, value in [('bloom_intensity',.31),('vignette_intensity',.19),
                        ('film_slope',.86),('film_toe',.49)]:
        set_props(settings, **{'override_'+prop:True,prop:value})
    set_props(volume, unbound=True, settings=settings)


def build():
    global DEST
    # A rebuild goes into a new folder, preserving any manual level edits.
    i = 1
    while ASSETS.does_directory_exist(DEST):
        i += 1
        DEST = '/Game/BayCity_%02d'%i
    scene = json.loads((DATA/'scene.json').read_text())
    level = DEST+'/EastMarket'
    if not LEVELS.new_level(level):
        raise RuntimeError('Unable to create '+level)
    maps = {'grain':texture(ROOT/'game/grain.png'), 'signs':texture(DATA/'Wayfinding.png')}
    rain_material()
    streetscape_maps(maps)
    mats = {name:material(name,maps) for name in MATERIALS}
    assets = {}
    placements = []
    for i, desc in enumerate(scene['meshes']):
        name = desc['name']
        kind = desc['material']
        assets[name] = static_mesh(desc, mats[kind])
        if kind not in ('prop','vehicle'):
            placements.append((name, desc['origin'], HERE))
        if i%20==0:
            ue.log('LUCID built %d / %d meshes'%(i+1,len(scene['meshes'])))
            ue.SystemLibrary.collect_garbage()
    for name, p, rot in placements+scene['instances']:
        actor = ACTORS.spawn_actor_from_object(assets[name],ue.Vector(*p),ue.Rotator(*rot))
        actor.set_folder_path('Bay City/'+name.split('_')[1])
    park_vehicles(scene,ACTORS.get_all_level_actors())
    install_lighting(scene['lights'])
    storefront_lights(scene['canopies'])
    view = (0,-5.73,0)
    place(ue.PlayerStart,'Canal Avenue',scene['spawn'],view,'Viewpoints')
    EDITOR.set_level_viewport_camera_info(ue.Vector(*scene['spawn']),ue.Rotator(*view))
    ACTORS.select_nothing()
    if not LEVELS.save_current_level():
        raise RuntimeError('Cannot save East Market')
    (PROJECT/'Saved'/'BayCityMap.txt').write_text(level)
    ue.log('LUCID saved '+level)



def market_roofs():
    # Keep the imported rooflines and trim at their original actor origins.
    # Remove only the podium walls and underside replaced by the arcades.
    scene = json.loads((DATA/'scene.json').read_text())
    for tag in ('391', '392'):
        source = next(m for m in scene['meshes'] if m['name'] == 'SM_trim_'+tag)
        name = 'SM_trim_Market_'+tag
        if ASSETS.does_asset_exist('/Game/EastMarket/'+name):
            continue
        raw = (DATA/(source['name']+'.bin')).read_bytes()
        cut = source['vertices']*48
        vertices = list(struct.iter_unpack('<12f', raw[:cut]))
        indices = list(struct.iter_unpack('<3i', raw[cut:]))
        upper = [tri for tri in indices if min(vertices[i][2] for i in tri)+source['origin'][2] > 300]
        if len(indices)-len(upper) != 10:
            raise RuntimeError('Unexpected market pedestal geometry '+tag)
        used = sorted(set(i for tri in upper for i in tri))
        remap = {v:i for i,v in enumerate(used)}
        blob = b''.join(raw[i*48:i*48+48] for i in used)
        blob += b''.join(struct.pack('<3i', *(remap[v] for v in tri)) for tri in upper)
        (DATA/(name+'.bin')).write_bytes(blob)
        current = (PROJECT/'Saved'/'BayCityMap.txt').read_text().strip().rsplit('/',1)[0]
        static_mesh(dict(source, name=name, vertices=len(used), triangles=len(upper)),
                    ASSETS.load_asset(current+'/Materials/M_trim'), '/Game/EastMarket')
    ue.log('Market roofs saved')


def district_fleet():
    mat=ASSETS.load_asset('/Game/DistrictFleet/Materials/M_vehicle')
    if not mat:
        raise RuntimeError('Vehicle material missing')
    editor=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    for desc in json.loads((DATA/'district_fleet.json').read_text()):
        path='/Game/DistrictFleet/'+desc['name']
        current=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None
        mesh=static_mesh(desc,mat,'/Game/DistrictFleet',update=current)
        settings=[ue.StaticMeshReductionSettings(percent_triangles=p,screen_size=size)
                  for p,size in [(1.,1.),(.32,.30),(.099,.148),(.031,.06)]]
        opts=ue.StaticMeshReductionOptions(auto_compute_lod_screen_size=False,reduction_settings=settings)
        if editor.set_lods(mesh,opts)!=4:
            raise RuntimeError('Could not generate fleet LODs for '+path)
        save(mesh)
        ue.log('Fleet ready '+path)

if ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'FleetFinish'):
    root=(PROJECT/'Saved'/'BayCityMap.txt').read_text().strip().rsplit('/',1)[0]
    DEST='/Game/DistrictFleet'
    path=DEST+'/Materials/M_vehicle'
    mat=material('vehicle',dict(vehicle=ASSETS.load_asset(root+'/Textures/Frontage'),
                                grain=ASSETS.load_asset(root+'/Textures/grain')),
                 ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None)
    ue.log('District finish saved')
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'AccessMeshes'):
    mat=ASSETS.load_asset('/Game/DistrictFleet/Materials/M_vehicle')
    folder='/Game/DistrictFleet/Access'
    for desc in json.loads((DATA/'access.json').read_text()):
        path=folder+'/'+desc['name']
        current=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None
        static_mesh(desc,mat,folder,update=current)
        ue.log('Access ready '+path)
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'DistrictFleet'):
    district_fleet()
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'MarketRoofs'):
    market_roofs()
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RefreshGlass'):
    DEST=(PROJECT/'Saved'/'BayCityMap.txt').read_text().strip().rsplit('/',1)[0]
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain')})
    for kind in ('facade','shop'):
        material(kind,maps,ASSETS.load_asset(DEST+'/Materials/M_'+kind))
    ue.log('Glass materials saved')
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'StreetRain'):
    DEST='/Game/BayCity_04'
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain')})
    for kind in ('road','trim'):
        material(kind,maps,ASSETS.load_asset(DEST+'/Materials/M_'+kind))
    rain_material()
    import runpy
    runpy.run_path(str(PROJECT/'Tools/street_batch.py'))
    ue.log('LUCID street weather saved')
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RefreshSurfaces'):
    DEST='/Game/BayCity_04'
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain')})
    for kind in ('road','trim','shop'):
        material(kind,maps,ASSETS.load_asset(DEST+'/Materials/M_'+kind))
    import runpy
    runpy.run_path(str(PROJECT/'Tools/city_surfaces.py'))
    runpy.run_path(str(PROJECT/'Tools/street_batch.py'))
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RefreshRoadPair'):
    DEST=(PROJECT/'Saved'/'BayCityMap.txt').read_text().strip().rsplit('/',1)[0]
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain')})
    material('road',maps,ASSETS.load_asset(DEST+'/Materials/M_road'))
    ue.log('Road pair material saved')
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RefreshMotion'):
    DEST=(PROJECT/'Saved'/'BayCityMap.txt').read_text().strip().rsplit('/',1)[0]
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain')})
    for kind in ('lamps','vehicle','road'):
        material(kind,maps,ASSETS.load_asset(DEST+'/Materials/M_'+kind))
    ue.log('Motion materials saved')
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RefreshFleet'):
    level=(PROJECT/'Saved'/'BayCityMap.txt').read_text().strip()
    DEST=level.rsplit('/',1)[0]
    if not ASSETS.does_asset_exist(DEST+'/Materials/M_vehicle') or not LEVELS.load_level(level):
        raise RuntimeError('Rebuild the vehicle level first')
    scene=json.loads((DATA/'scene.json').read_text())
    old={'Practical %03d'%i for i,(_,_,r,e) in enumerate(scene['lights']) if car_light(r,e)}
    for actor in ACTORS.get_all_level_actors():
        if actor.get_actor_label() in old or actor.get_actor_label().startswith('Fleet beam '):
            ACTORS.destroy_actor(actor)
    if ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RebuildCars'):
        # Keep earlier assets intact. Only switch the placed vehicle components.
        index=1
        while ASSETS.does_directory_exist(DEST+'/Fleet_%02d'%index):
            index+=1
        directory=DEST+'/Fleet_%02d'%index
        finish=ASSETS.load_asset(DEST+'/Materials/M_vehicle')
        vehicles={d['name']:static_mesh(d,finish,directory)
                  for d in scene['meshes'] if d['material']=='vehicle'}
        if len(vehicles)!=4:
            raise RuntimeError('Missing vehicle meshes')
        for actor in ACTORS.get_all_level_actors():
            if isinstance(actor,ue.StaticMeshActor):
                component=actor.static_mesh_component
                mesh=component.static_mesh
                if mesh and mesh.get_name() in vehicles:
                    target=vehicles[mesh.get_name()]
                    component.set_static_mesh(target)
                    if component.static_mesh!=target:
                        raise RuntimeError('Vehicle assignment failed')
    park_vehicles(scene,ACTORS.get_all_level_actors())
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain')})
    material('vehicle',maps,ASSETS.load_asset(DEST+'/Materials/M_vehicle'))
    ACTORS.select_nothing()
    if not LEVELS.save_current_level():
        raise RuntimeError('Unable to save vehicle lights')
    ue.log('Fleet saved')
elif ue.SystemLibrary.parse_param(ue.SystemLibrary.get_command_line(), 'RefreshWeather'):
    DEST = (PROJECT/'Saved'/'BayCityMap.txt').read_text().strip().rsplit('/',1)[0]
    if not ASSETS.does_asset_exist(DEST+'/Materials/M_rain'):
        rain_material()
    maps=streetscape_maps({'grain':ASSETS.load_asset(DEST+'/Textures/grain'),
                           'signs':ASSETS.load_asset(DEST+'/Textures/Wayfinding')})
    for kind in ('road','shop','facade','trim','signs'):
        material(kind, maps,
                 ASSETS.load_asset(DEST+'/Materials/M_'+kind))
    ue.log('Weather materials saved')
else:
    build()
