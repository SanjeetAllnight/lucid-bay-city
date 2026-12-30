"""UE editor script. Import one skinned player with one section and three LODs."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder='/Game/Pedestrians'
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
def props(o,**fields):
    for k,v in fields.items():o.set_editor_property(k,v)
    return o

assets=u.AssetToolsHelpers.get_asset_tools()
dest=folder+'/M_Surveyor'
mat=(lib.load_asset(dest) if lib.does_asset_exist(dest) else
    assets.create_asset('M_Surveyor',folder,u.Material,u.MaterialFactoryNew()))
edit.delete_all_material_expressions(mat)
edit.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
nodes={}
for i,name in enumerate(('Panel','RG','BK')):
    nodes[name]=props(edit.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1100,i*160),
                      coordinate_index=i)
nodes['Wetness']=props(edit.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1100,550),
                       parameter_name='Wetness',default_value=0.)
types=u.CustomMaterialOutputType
out={'Rough':('ROUGHNESS',types.CMOT_FLOAT1),'Metal':('METALLIC',types.CMOT_FLOAT1),
     'Relief':('NORMAL',types.CMOT_FLOAT3),'Indirect':('EMISSIVE_COLOR',types.CMOT_FLOAT3)}
node=props(edit.create_material_expression(mat,u.MaterialExpressionCustom,-540,100),
    inputs=[props(u.CustomInput(),input_name=k) for k in nodes],
    additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=t) for k,(_,t) in out.items()],
    code=(root/'Tools/Player/player.hlsl').read_text(),output_type=types.CMOT_FLOAT3)
for name,source in nodes.items():assert edit.connect_material_expressions(source,'',node,name)
assert edit.connect_material_property(node,'',u.MaterialProperty.MP_BASE_COLOR)
for name,(prop,_) in out.items():
    assert edit.connect_material_property(node,name,getattr(u.MaterialProperty,'MP_'+prop))
assert lib.save_loaded_asset(mat,False)
u.log('SURVEYOR material saved')
if not u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(),'OnlyPlayerMaterial'):
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    opts=props(u.FbxImportUI(),automated_import_should_detect_type=False,import_as_skeletal=True,
               mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_mesh=True,
               import_textures=False,import_materials=False,import_animations=False,create_physics_asset=False)
    props(opts.get_editor_property('skeletal_mesh_import_data'),
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        convert_scene=True,force_front_x_axis=False)
    task=props(u.AssetImportTask(),filename=str(root.parent/'build/ue/avatar/SK_Surveyor.fbx'),
        automated=True,destination_path=folder,options=opts,replace_existing=True,save=True)
    assets.import_asset_tasks([task])
    u.log('SURVEYOR imported '+str(task.get_editor_property('imported_object_paths')))
    mesh=next(obj for obj in task.get_objects() if isinstance(obj,u.SkeletalMesh))
    assert lib.save_loaded_asset(mesh.get_editor_property("skeleton"),False)
    slots=mesh.get_editor_property('materials')
    assert len(slots)==1
    props(slots[0],material_interface=mat)
    mesh.set_editor_property('materials',slots)
    assert lib.save_loaded_asset(mesh,False)
    editor=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    assert editor.regenerate_lod(mesh,3,False,False)
    assert lib.save_loaded_asset(mesh,False)
    u.log('SURVEYOR vertices '+str([editor.get_num_verts(mesh,i) for i in range(3)]))
u.log('SURVEYOR complete')
