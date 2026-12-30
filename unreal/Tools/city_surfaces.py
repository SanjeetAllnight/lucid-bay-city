"""Rebuild the facade graph after city_light.py using the checked-in CC0 maps."""
from pathlib import Path
import sys
import unreal as ue

base = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / 'Tools'
sys.path.insert(0,str(base))
from material_spec import surface_code
assets=ue.EditorAssetLibrary
edit=ue.MaterialEditingLibrary
root='/Game/BayCity_04'
texroot=root+'/Textures'
mat=assets.load_asset(root+'/Materials/M_facade')

def props(obj, **fields):
    for key,value in fields.items():
        obj.set_editor_property(key,value)
    return obj

def texture(file,normal=False,packed=False):
    src=base/'Surfaces'/file
    path=texroot+'/'+src.stem
    if not assets.does_asset_exist(path):
        task=props(ue.AssetImportTask(),filename=str(src),destination_path=texroot,
                   automated=True,save=True)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset=assets.load_asset(path)
    if not asset: raise RuntimeError('Missing surface '+str(path))
    mode=ue.TextureCompressionSettings
    props(asset,compression_settings=mode.TC_NORMALMAP if normal else mode.TC_MASKS if packed else mode.TC_DEFAULT,
          srgb=not (packed or normal),flip_green_channel=False)
    assert assets.save_loaded_asset(asset,False)
    return asset

sampler=ue.MaterialSamplerType
textures={'MapTex':(assets.load_asset(texroot+'/Frontage'),sampler.SAMPLERTYPE_COLOR)}
for key,name in [('Stone','concrete'),('Brick','brick_wall_09')]:
    textures[key]=(texture(name+'_diff_2k.jpg'),sampler.SAMPLERTYPE_COLOR)
    textures[key+'N']=(texture(name+'_nor_dx_1k.jpg',normal=True),sampler.SAMPLERTYPE_NORMAL)
    textures[key+'ARM']=(texture(name+'_arm_1k.jpg',packed=True),sampler.SAMPLERTYPE_MASKS)
edit.delete_all_material_expressions(mat)
def expr(cls,x,y,**fields):
    return props(edit.create_material_expression(mat,cls,x,y),**fields)
nodes={'UV':expr(ue.MaterialExpressionTextureCoordinate,-1260,-540),
       'Tint':expr(ue.MaterialExpressionVertexColor,-1260,-380)}
camera=expr(ue.MaterialExpressionCameraVectorWS,-1690,-100)
tangent=expr(ue.MaterialExpressionTransform,-1260,-100,
    transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
    transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
assert edit.connect_material_expressions(camera,'',tangent,'')
nodes['EyeLocal']=tangent
for i,(name,(asset,kind)) in enumerate(textures.items()):
    nodes[name]=expr(ue.MaterialExpressionTextureObject,-1260,i*300+120,texture=asset,sampler_type=kind)
for i,name in enumerate(('CityGlow','HomeLight','WorkLight')):
    nodes[name]=expr(ue.MaterialExpressionScalarParameter,-1260,i*185+2600,parameter_name=name,
                     default_value=1. if i==0 else .5)
types=ue.CustomMaterialOutputType
out={'Rough':('ROUGHNESS',types.CMOT_FLOAT1),'Metallic':('METALLIC',types.CMOT_FLOAT1),
     'Relief':('NORMAL',types.CMOT_FLOAT3),'Radiance':('EMISSIVE_COLOR',types.CMOT_FLOAT3)}
custom=expr(ue.MaterialExpressionCustom,-565,0,description='Shops and housing above street level',
            inputs=[props(ue.CustomInput(),input_name=name) for name in [*nodes,'Pitch']],
            additional_outputs=[props(ue.CustomOutput(),output_name=name,output_type=t) for name,(_,t) in out.items()],
            code=surface_code('envelope'),output_type=types.CMOT_FLOAT3)
for name,node in nodes.items():
    if not edit.connect_material_expressions(node,'',custom,name): raise RuntimeError(name)
assert edit.connect_material_expressions(nodes['Tint'],'A',custom,'Pitch')
assert edit.connect_material_property(custom,'',ue.MaterialProperty.MP_BASE_COLOR)
for name,(field,_) in out.items():
    if not edit.connect_material_property(custom,name,getattr(ue.MaterialProperty,'MP_'+field)): raise RuntimeError(name)
assert assets.save_loaded_asset(mat,False)
ue.log('LUCID surface graph installed')
