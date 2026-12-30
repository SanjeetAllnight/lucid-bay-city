"""Apply after building the level. Keep traffic lenses independent from street lighting."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
for kind in ['facade','shop','lamps','signs']:
    mat=lib.load_asset('/Game/BayCity_04/Materials/M_'+kind)
    node=edit.get_material_property_input_node(mat,u.MaterialProperty.MP_EMISSIVE_COLOR)
    src=node.get_editor_property('code')
    if 'CityGlow' in src: continue
    inputs=list(node.get_editor_property('inputs'))
    for name in (['CityGlow','HomeLight','WorkLight'] if kind=='facade' else ['CityGlow']):
        inputs=list(node.get_editor_property("inputs"))
        pin=u.CustomInput()
        pin.set_editor_property('input_name',name)
        inputs.append(pin)
        node.set_editor_property('inputs',inputs)
        scalar=edit.create_material_expression(mat,u.MaterialExpressionScalarParameter,-970,1300+len(inputs)*160)
        scalar.set_editor_property('parameter_name',name)
        scalar.set_editor_property('default_value',1. if name=='CityGlow' else .5)
        assert edit.connect_material_expressions(scalar,'',node,name)
    if kind=='facade':
        assert 'float occupied=smoothstep(.46,.54,random.z);' in src
        src=src.replace('float occupied=smoothstep(.46,.54,random.z);','float occupied=smoothstep(.96,1.04,random.z+lerp(HomeLight,WorkLight,office));')
    scale='((ns || ew || distance(Tint,float3(255,99,50)/255.)<.018) ? 1. : CityGlow)' if kind=='lamps' else 'CityGlow'
    assert 'return glow;' in src
    node.set_editor_property('code',src.replace('return glow;','return glow*'+scale+';'))
    assert lib.save_loaded_asset(mat,False)
    u.log('CITY patched '+kind)
path='/Game/Survey/M_Celestial'
mat=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Celestial','/Game/Survey',u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
color=edit.create_material_expression(mat,u.MaterialExpressionVertexColor,-500,0)
assert edit.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert lib.save_loaded_asset(mat,False)
u.log('CITY sky ready')
