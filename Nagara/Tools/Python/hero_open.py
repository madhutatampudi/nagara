"""Open the Eternal Warrior skeletal mesh and one retargeted attack in the editor so the owner can look at them.
Run inside the editor: UnrealEditor.exe Nagara.uproject "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/hero_open.py"
"""
import unreal

BASE = "/Game/Characters/EternalWarrior"
assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
editors = unreal.get_editor_subsystem(unreal.AssetEditorSubsystem)
for path in (BASE + "/Anims/EW_MM_Attack_01", BASE + "/EW_Hero_Body"):
    obj = assets.load_asset(path)
    if obj:
        editors.open_editor_for_assets([obj])
        unreal.log("NAGARA: opened " + path)
    else:
        unreal.log_warning("NAGARA: could not load " + path)
