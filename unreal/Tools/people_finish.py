"""Author a feathered ground-contact material for the procedural cast."""
import unreal as ue
name = '/Game/Pedestrians/M_Contact'
lib = ue.EditorAssetLibrary
mat = (lib.load_asset(name) if lib.does_asset_exist(name) else
       ue.AssetToolsHelpers.get_asset_tools().create_asset(
           'M_Contact','/Game/Pedestrians',ue.Material,ue.MaterialFactoryNew()))
edit = ue.MaterialEditingLibrary
edit.delete_all_material_expressions(mat)
mat.set_editor_property('blend_mode',ue.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',ue.MaterialShadingModel.MSM_UNLIT)
uv = edit.create_material_expression(mat,ue.MaterialExpressionTextureCoordinate,-730,0)
weight = edit.create_material_expression(mat,ue.MaterialExpressionVertexColor,-730,175)
opacity = edit.create_material_expression(mat,ue.MaterialExpressionCustom,-420,0)
pins = []
for tag in ('Coord','Tint'):
    pin=ue.CustomInput()
    pin.set_editor_property('input_name',tag)
    pins.append(pin)
opacity.set_editor_property('inputs',pins)
opacity.set_editor_property('output_type',ue.CustomMaterialOutputType.CMOT_FLOAT1)
opacity.set_editor_property('code','float2 d=Coord*2-1; return Tint.r*pow(saturate(1-dot(d,d)),2.3);')
assert edit.connect_material_expressions(uv,'',opacity,'Coord')
assert edit.connect_material_expressions(weight,'',opacity,'Tint')
assert edit.connect_material_property(opacity,'',ue.MaterialProperty.MP_OPACITY)
assert lib.save_loaded_asset(mat,False)
ue.log('Crowd contact material saved')
