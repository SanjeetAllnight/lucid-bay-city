"""Make the unlit photographic paper used by the East Market light boxes."""
import unreal as ue

folder = '/Game/BayCity_04/Materials'
name = 'M_GalleryPrint'
assets = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
mat = (assets.load_asset(folder + '/' + name) if assets.does_asset_exist(folder + '/' + name)
       else ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material,
                                                               ue.MaterialFactoryNew()))
edit.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)


def expression(cls, x, y, **settings):
    node = edit.create_material_expression(mat, cls, x, y)
    for key, value in settings.items():
        node.set_editor_property(key, value)
    return node


# The panel appears only once a print has decoded.
image = expression(ue.MaterialExpressionTextureSampleParameter2D, -750, 0,
                   parameter_name='Artwork', texture=assets.load_asset('/Engine/EngineResources/WhiteSquareTexture'),
                   sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
power = expression(ue.MaterialExpressionScalarParameter, -730, 380,
                   parameter_name='Exposure', default_value=1.2)
mul = expression(ue.MaterialExpressionMultiply, -285, 30)
assert edit.connect_material_expressions(image, 'RGB', mul, 'A')
assert edit.connect_material_expressions(power, '', mul, 'B')
assert edit.connect_material_property(mul, '', ue.MaterialProperty.MP_EMISSIVE_COLOR)
# The Linux cook compiles this graph with the rest of the project.
assert assets.save_loaded_asset(mat, False)
ue.log('LUCID Gallery paper installed')
