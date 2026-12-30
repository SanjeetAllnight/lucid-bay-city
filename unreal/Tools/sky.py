"""Import full-range lat-long skies into Unreal's native cubemap format."""
from pathlib import Path
import unreal as u

base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'
root='/Game/Skies'
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()

def props(obj,**pairs):
    for k,v in pairs.items():
        obj.set_editor_property(k,v)
    return obj

def load_cube(name):
    src=base/'Skies'/(name+'.hdr')
    dest=root+'/'+name
    if not lib.does_asset_exist(dest):
        task=props(u.AssetImportTask(),filename=str(src),destination_path=root,automated=True,save=True)
        tools.import_asset_tasks([task])
    cube=lib.load_asset(dest)
    if not isinstance(cube,u.TextureCube):
        raise RuntimeError('Expected TextureCube at '+dest)
    props(cube,compression_settings=u.TextureCompressionSettings.TC_HDR_COMPRESSED,
          srgb=False,max_texture_size=1024,never_stream=True)
    assert lib.save_loaded_asset(cube,False)
    return cube

sources={'HighSky':'kloofendal_48d_partly_cloudy_puresky','LowSky':'kloppenheim_06_puresky',
         'RainSky':'overcast_soil_puresky'}
cubes={k:load_cube(name) for k,name in sources.items()}
dest=root+'/M_BaySky'
mat=lib.load_asset(dest) if lib.does_asset_exist(dest) else tools.create_asset('M_BaySky',root,u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat)
props(mat,two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT,is_sky=True)
def expr(cls,y,**pairs):
    return props(edit.create_material_expression(mat,cls,-1050,y),**pairs)
nodes={k:expr(u.MaterialExpressionTextureObject,i*300,texture=cube,
       sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR) for i,(k,cube) in enumerate(cubes.items())}
nodes['Eye']=expr(u.MaterialExpressionCameraVectorWS,920)
nodes['SunXY']=expr(u.MaterialExpressionVectorParameter,1080,parameter_name='SunXY',
                    default_value=u.LinearColor(1.,0.,.75,0.))
for k,v in [('Daylight',1.),('Elevation',48.),('Storm',0.)]:
    nodes[k]=expr(u.MaterialExpressionScalarParameter,200*len(nodes)+450,parameter_name=k,default_value=v)
node=props(edit.create_material_expression(mat,u.MaterialExpressionCustom,-480,120),
           description='Bay City HDR sky',code=(base/'Shaders/sky.hlsl').read_text(),
           inputs=[props(u.CustomInput(),input_name=k) for k in nodes],
           output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
for k,v in nodes.items():
    assert edit.connect_material_expressions(v,'',node,k), k
assert edit.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert lib.save_loaded_asset(mat,False)
u.log('LUCID sky material installed')
