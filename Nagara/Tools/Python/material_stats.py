"""Log shader instruction counts and expression counts of materials (editor Python, needs a rendering editor: -nullrhi gives 0).
Env MAT_STATS=/Game/a/M_X,/Game/b/M_Y (default: the POI stone master). Run (editor closed):
  UnrealEditor.exe Nagara.uproject "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/material_stats.py" -unattended -nosplash"""
import os
import unreal

mel = unreal.MaterialEditingLibrary
for path in os.environ.get("MAT_STATS", "/Game/World/POI/Materials/M_POIStone").split(","):
    m = unreal.load_asset(path)
    try:
        mel.recompile_material(m)          # compile now so the statistics are not read from a half-built map
        st = mel.get_statistics(m)
        unreal.log(f"NAGARA: POI_STATS {path} ps={st.num_pixel_shader_instructions} vs={st.num_vertex_shader_instructions} "
                   f"samplers={st.num_samplers} expressions={mel.get_num_material_expressions(m)}")
    except Exception as err:
        unreal.log(f"NAGARA: POI_STATS {path} unavailable ({err})")
unreal.SystemLibrary.execute_console_command(None, "quit")
