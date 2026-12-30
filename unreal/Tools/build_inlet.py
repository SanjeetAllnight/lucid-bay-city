"""Run inside Unreal Editor. Generate just the shared Southbank water material."""
import unreal as ue

lib = ue.MaterialEditingLibrary
folder = '/Game/Southbank'
path = folder + '/M_Inlet'
if ue.EditorAssetLibrary.does_asset_exist(path):
    mat = ue.load_asset(path)
    lib.delete_all_material_expressions(mat)
else:
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_Inlet', folder, ue.Material, ue.MaterialFactoryNew())

def constant(prop, value):
    node = lib.create_material_expression(mat, ue.MaterialExpressionConstant, -290, 200 * len(nodes))
    nodes.append(node)
    node.set_editor_property('r', value)
    if not lib.connect_material_property(node, '', prop):
        raise ValueError(prop)

nodes = []
uv = lib.create_material_expression(mat, ue.MaterialExpressionTextureCoordinate, -930, 0)
clock = lib.create_material_expression(mat, ue.MaterialExpressionTime, -930, 220)
normal = lib.create_material_expression(mat, ue.MaterialExpressionCustom, -560, 120)
pins = []
for name in ['WaterUV', 'Seconds']:
    pin = ue.CustomInput()
    pin.set_editor_property('input_name', name)
    pins.append(pin)
normal.set_editor_property('inputs', pins)
normal.set_editor_property('output_type', ue.CustomMaterialOutputType.CMOT_FLOAT3)
normal.set_editor_property('code', """
float2 p=WaterUV;
float t=Seconds;
float2 slope=float2(0,0);
float weight=0.075;
float2 dir=float2(0.92,0.392);
float speed=1.57;
for(int k=0;k<7;k++){
    float a=dot(p,dir)+speed*t+0.75*sin(dot(p,float2(-dir.y,dir.x))*0.58-t*0.63);
    slope+=weight*dir*cos(a);
    dir=mul(float2x2(0.67,-0.742,0.742,0.67),dir);
    weight*=0.82;
    speed*=-1.21;
    p*=1.88;
}
return normalize(float3(slope,1.0));
""")
for name, source in [('WaterUV',uv), ('Seconds',clock)]:
    if not lib.connect_material_expressions(source,'',normal,name):
        raise ValueError(name)
if not lib.connect_material_property(normal,'',ue.MaterialProperty.MP_NORMAL):
    raise ValueError('normal')
base = lib.create_material_expression(mat,ue.MaterialExpressionConstant3Vector,-310,-190)
base.set_editor_property('constant',ue.LinearColor(0.016,0.064,0.076,1.))
if not lib.connect_material_property(base,'',ue.MaterialProperty.MP_BASE_COLOR):
    raise ValueError('base')
constant(ue.MaterialProperty.MP_ROUGHNESS,0.13)
constant(ue.MaterialProperty.MP_SPECULAR,0.36)
if not ue.EditorAssetLibrary.save_loaded_asset(mat,False):
    raise RuntimeError('Material save failed')
ue.log('Southbank material saved')
