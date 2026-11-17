"""Point the editor viewport at the hero in Lvl_HeroShowcase (run in the editor with -ExecCmds=py ...)."""
import unreal
unreal.EditorLevelLibrary.set_level_viewport_camera_info(unreal.Vector(0, 300, 125), unreal.Rotator(0, 0, -90))
unreal.log("NAGARA: viewport set")
