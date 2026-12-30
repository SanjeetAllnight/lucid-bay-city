"""Create the opaque district surface and per-instance fixture paint."""
from pathlib import Path
import sys
import unreal as ue

base = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / 'Tools'
sys.path.insert(0, str(base))
from material_spec import surface_code

assets = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
root = '/Game/BayCity_04'

def props(obj, **fields):
    for key, value in fields.items():
        obj.set_editor_property(key, value)
    return obj

def material(name):
    folder = root + '/Materials'
    path = folder + '/' + name
    mat = (assets.load_asset(path) if assets.does_asset_exist(path) else
           ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    edit.delete_all_material_expressions(mat)
    return mat

def build_street():
    # Reuse the hand-authored atlas layout and import it on fresh checkouts.
    labels = root + '/Textures/BlockPrints'
    if not assets.does_asset_exist(labels) or ue.SystemLibrary.parse_param(
            ue.SystemLibrary.get_command_line(), 'RefreshBlockPrints'):
        task = props(ue.AssetImportTask(), filename=str(base/'BlockPrints.png'),
                     destination_path=root+'/Textures', automated=True, replace_existing=True, save=True)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mat = material('M_StreetBatch')
    def expr(cls, x, y, **fields):
        return props(edit.create_material_expression(mat, cls, x, y), **fields)
    nodes = {'UV': expr(ue.MaterialExpressionTextureCoordinate, -1240, -510),
             'Tint': expr(ue.MaterialExpressionVertexColor, -1240, -300),
             'ViewDir': expr(ue.MaterialExpressionCameraVectorWS, -1240, -80)}
    maps = dict(MapTex='Concrete', ShopTex='Interiors', ElevationTex='Frontage',
                SignTex='Wayfinding', PrintTex='BlockPrints')
    for i, (name, texture) in enumerate(maps.items()):
        asset = assets.load_asset(root + '/Textures/' + texture)
        if not asset:
            raise RuntimeError('Missing street texture ' + texture)
        nodes[name] = expr(ue.MaterialExpressionTextureObject, -1240, 100 + i*300,
                           texture=asset, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
    for i, name in enumerate(('CityGlow', 'ShopGlow', 'SignGlow')):
        nodes[name] = expr(ue.MaterialExpressionScalarParameter, -1240, 1350 + i*190,
                           parameter_name=name, default_value=1.)
    nodes['WorldPoint']=expr(ue.MaterialExpressionWorldPosition,-1650,100)
    nodes['CoverTex']=expr(ue.MaterialExpressionTextureObjectParameter,-1650,300,
        parameter_name='CoverTex', texture=assets.load_asset(root+'/Textures/StormPair'),
        sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    for i,(name,values) in enumerate([('SurfaceState',(.83,.56,1.,0.)),('CoverOrigin',(0.,0.,0.,0.))]):
        nodes[name]=expr(ue.MaterialExpressionVectorParameter,-1650,600+i*240,
                         parameter_name=name,default_value=ue.LinearColor(*values))
    code = surface_code('street_batch')
    for kind, sampler in [('trim', 'MapTex'), ('shop', 'ShopTex'), ('signs', 'SignTex')]:
        code = code.replace(f'#include "{kind}.hlsl"', surface_code(kind).replace('MapTex', sampler))
    types = ue.CustomMaterialOutputType
    out = {'Rough': ('ROUGHNESS', types.CMOT_FLOAT1), 'Metallic': ('METALLIC', types.CMOT_FLOAT1),
           'Relief': ('NORMAL', types.CMOT_FLOAT3), 'Radiance': ('EMISSIVE_COLOR', types.CMOT_FLOAT3),
           'SpecularOut': ('SPECULAR', types.CMOT_FLOAT1)}
    custom = expr(ue.MaterialExpressionCustom, -570, 0, description='Street finishes by face',
                  inputs=[props(ue.CustomInput(), input_name=n) for n in [*nodes, 'Kind']],
                  additional_outputs=[props(ue.CustomOutput(), output_name=n, output_type=t)
                                      for n, (_, t) in out.items()],
                  code=code, output_type=types.CMOT_FLOAT3)
    for name, node in nodes.items():
        assert edit.connect_material_expressions(node, '', custom, name), name
    assert edit.connect_material_expressions(nodes['Tint'], 'A', custom, 'Kind')
    assert edit.connect_material_property(custom, '', ue.MaterialProperty.MP_BASE_COLOR)
    for name, (field, _) in out.items():
        assert edit.connect_material_property(custom, name, getattr(ue.MaterialProperty, 'MP_' + field)), name
    assert assets.save_loaded_asset(mat, False)

def build_fixture():
    mat = material('M_Fixture')
    color = edit.create_material_expression(mat, ue.MaterialExpressionPerInstanceCustomData3Vector, -680, 0)
    paint = edit.create_material_expression(mat, ue.MaterialExpressionVertexInterpolator, -360, 0)
    assert edit.connect_material_expressions(color, '', paint, '')
    assert edit.connect_material_property(paint, '', ue.MaterialProperty.MP_BASE_COLOR)
    edit.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    assert assets.save_loaded_asset(mat, False)

build_street()
build_fixture()
ue.log('LUCID street and fixture materials installed')
