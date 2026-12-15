# RESUME (branch claude/swarm-models)
Done: boss body script (Nagara/Tools/Blender/build_scuttler.py, uses swarm_lib.py): 3 improvement passes, FBX + previews built.
In progress: props script build_swarm_props.py (shield, sack, hood, hook blade) written, NOT yet run/debugged.
Next: run props, view previews, improve twice; write Nagara/Tools/Python/scuttler_import.py (UE import, modelled on hero_ets_import.py; do not run); final report.
Commands (one Blender at a time, ABSOLUTE out path, a relative path lands on C:\):
 "D:/AI/Blender/blender.exe" -b --factory-startup -P Nagara/Tools/Blender/build_scuttler.py -- D:/AI/Game_wt/models/Downloads/Blender/Swarm/boss
 "D:/AI/Blender/blender.exe" -b --factory-startup -P Nagara/Tools/Blender/build_swarm_props.py -- D:/AI/Game_wt/models/Downloads/Blender/Swarm/props
Outputs (git-ignored): Downloads/Blender/Swarm/boss/SK_Boss_GraveClawScuttler.fbx, boss/preview/*.png; props/*.fbx, props/preview/*.png
Note: stray C:\Downloads\Blender\Swarm (my first run's renders) could not be deleted by me; owner may delete.
