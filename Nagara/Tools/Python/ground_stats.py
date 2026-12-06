"""NAGARA round 6: print the pixel instruction counts of the ground master and the stone master. Needs a full editor (shaders compile only there):
UnrealEditor.exe Nagara.uproject "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/ground_stats.py" -unattended -nosplash "-abslog=<file>"; the script quits the editor."""
import unreal

mel = unreal.MaterialEditingLibrary
for path in ("/Game/World/Materials/M_NagaraGroundV2", "/Game/World/POI/Materials/M_POIStone"):
    m = unreal.load_asset(path)
    mel.recompile_material(m)
    st = mel.get_statistics(m)
    unreal.log(f"NAGARA: GROUND_STATS {m.get_name()} ps={st.num_pixel_shader_instructions} vs={st.num_vertex_shader_instructions} "
               f"samplers={st.num_samplers} ps_texture_samples={st.num_pixel_texture_samples}")
unreal.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
