"""
ue_level_audit.py - run INSIDE the Unreal Editor (Python Editor Script Plugin enabled).
    Output Log (Python mode):  py "C:/Users/madhu/.claude/skills/game-map-asset-fixer/scripts/ue_level_audit.py"

Scans the open level's static mesh actors and writes:
    <Project>/Saved/LevelAudit/actors.csv   - one row per mesh component
    <Project>/Saved/LevelAudit/summary.txt  - flagged problems, worst first (read THIS, not the CSV)
Flags: SCALE, STRETCH, DEFMAT, FLOAT, ZFIGHT, HEAVY, NOMESH
"""
import csv
import os
from collections import Counter, defaultdict

import unreal

HEAVY_VERTS = 30000          # mobile: flag meshes above this
DEFAULT_MATS = ("WorldGridMaterial", "DefaultMaterial", "None")
FLOOR_Z = -200.0             # cm; anything below is likely sunk / fell through

try:
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
except Exception:
    actors = unreal.EditorLevelLibrary.get_all_level_actors()

try:
    sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
except Exception:
    sm_sub = None


def verts(mesh):
    try:
        return sm_sub.get_number_verts(mesh, 0) if sm_sub else -1
    except Exception:
        return -1


rows, flags = [], []
pos_index = defaultdict(list)
mesh_use = Counter()

for a in actors:
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        label = a.get_actor_label()
        mesh = c.static_mesh
        loc = c.get_world_location()
        sc = c.get_world_scale()
        s = [abs(sc.x), abs(sc.y), abs(sc.z)]
        mats = [m.get_name() if m else "None" for m in c.get_materials()]
        mname = mesh.get_name() if mesh else "NONE"
        v = verts(mesh) if mesh else 0
        mesh_use[mname] += 1
        rows.append([label, mname, round(loc.x), round(loc.y), round(loc.z),
                     round(sc.x, 2), round(sc.y, 2), round(sc.z, 2), v, "|".join(mats)])

        if not mesh:
            flags.append((3, "NOMESH", label, "component has no mesh"))
            continue
        if min(s) > 0 and max(s) / min(s) > 3:
            flags.append((2, "STRETCH", label, f"non-uniform scale {s} on {mname}"))
        if max(s) > 20 or min(s) < 0.05:
            flags.append((2, "SCALE", label, f"extreme scale {s} on {mname}"))
        if any(m.startswith(DEFAULT_MATS) for m in mats):
            flags.append((3, "DEFMAT", label, f"default/missing material on {mname}: {mats}"))
        if loc.z < FLOOR_Z:
            flags.append((2, "FLOAT", label, f"far below floor z={loc.z:.0f}"))
        if v > HEAVY_VERTS:
            flags.append((1, "HEAVY", label, f"{v} verts ({mname})"))
        key = (mname, round(loc.x), round(loc.y), round(loc.z))
        pos_index[key].append(label)

for (mname, x, y, z), labels in pos_index.items():
    if len(labels) > 1:
        flags.append((3, "ZFIGHT", ", ".join(labels[:4]), f"{len(labels)} copies of {mname} at same spot"))

out = os.path.join(unreal.Paths.project_saved_dir(), "LevelAudit")
os.makedirs(out, exist_ok=True)
with open(os.path.join(out, "actors.csv"), "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["actor", "mesh", "x", "y", "z", "sx", "sy", "sz", "verts", "materials"])
    w.writerows(rows)

flags.sort(key=lambda t: -t[0])
by_code = Counter(code for _, code, _, _ in flags)
with open(os.path.join(out, "summary.txt"), "w", encoding="utf-8") as f:
    level = unreal.EditorLevelLibrary.get_editor_world().get_name()
    f.write(f"Level: {level}\nMesh components: {len(rows)}  Unique meshes: {len(mesh_use)}\n")
    f.write("Flags by code: " + ", ".join(f"{k}={v}" for k, v in by_code.most_common()) + "\n\n")
    f.write("Most used meshes: " + ", ".join(f"{m} x{n}" for m, n in mesh_use.most_common(10)) + "\n\n")
    for sev, code, label, msg in flags[:60]:
        f.write(f"[{code}] sev{sev} {label}: {msg}\n")
    if len(flags) > 60:
        f.write(f"... {len(flags) - 60} more in actors.csv\n")

unreal.log(f"[LevelAudit] {len(flags)} flags -> {out}")
print(f"[LevelAudit] summary: {os.path.join(out, 'summary.txt')}")
