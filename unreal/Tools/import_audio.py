"""Import mono loops for the runtime traffic components."""
from pathlib import Path
import unreal as ue

project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
for path in [project/'Tools/Audio/Tires.wav',project.parent/'game/train.wav']:
    task=ue.AssetImportTask()
    task.filename=str(path)
    task.destination_path='/Game/Survey'
    task.automated=True
    task.replace_existing=True
    task.save=True
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave,=task.get_objects()
    wave.set_editor_property('looping',True)
    assert ue.EditorAssetLibrary.save_loaded_asset(wave,False)
    ue.log('LUCID sound '+wave.get_path_name())
