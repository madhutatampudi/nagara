# NAGARA: shared memory for Claude and Codex

Both agents read this at the start of every session and write to it. Newest first inside each section. One fact per line, with a date and who wrote it.
Keep out: keys, passwords, tokens, e-mail addresses. What changed in the game goes in `CHANGELOG.md`, owed checks in `Docs/OpenChecks.md`, where to resume in the newest `Docs/RESUME-*.md`.

**More memory (Claude's, about this game):** `C:\Users\madhu\.claude\projects\D--AI-Game\memory\MEMORY.md` is the index, one line per note; open the notes that match the task. The owner gave Codex leave to read that folder (2026-12-17). Codex writes here, not there.

## Owner's standing decisions
- 2026-12-17: **Astras keep Codex's painted look** (`Docs/Design/ref/astras-codex`), moving without a jump and with the same particles as the pictures. Codex's 3D water, armour and beast stay behind `nagara.AstraVolumes 1`, off by default. Don't replace the paintings with volumes again.
- 2026-12-17: for any animation work (hero movement, combat, villagers, enemies) **use NVIDIA Kimodo, run on the GridShare server**. See "Animation" below.
- 2026-12-16: the water elephant in Vajra Storm stays. The Bastion coat wraps the hero as a guard.
- 2026-12-16: GridShare: use it when it makes a job faster, one rental at a time, download the results, keep almost nothing in their cloud, stop it when idle.

## Animation: how to make a clip
Source: https://developer.nvidia.com/blog/whats-new-for-game-developers-ai-animation-and-rtx-tools-2/ (owner's link, read 2026-12-17).
- **Kimodo** makes human motion from text, key poses, paths on the ground and hand or foot targets. Code https://github.com/nv-tlabs/kimodo (Apache-2.0), docs https://research.nvidia.com/labs/sil/projects/kimodo/docs
- **Use the SOMA models** (`Kimodo-SOMA-RP-v1.2`; NVIDIA Open Model licence). Don't ship anything from `Kimodo-SMPLX-RP-v1`: its licence is for research.
- **Server:** Linux, Python 3.10, `pip install git+https://github.com/nv-tlabs/kimodo.git`, then `kimodo_gen ... --bvh` (add `--bvh_standard_tpose` for a T-pose rest). Needs about 17 GB of video memory, or under 3 GB with `TEXT_ENCODER_DEVICE=cpu`. `D:\AI\GridShare\gs.py` rents and stops machines.
- **Needs the owner once:** the text part uses `meta-llama/Meta-Llama-3-8B-Instruct`, which is gated. The owner accepts its terms on Hugging Face and puts their own token on the server. Never write the token into the project.
- **Into the game (not tried yet):** BVH (SOMA, 77 joints, 30 fps, cm) -> Blender -> FBX -> IK Retargeter -> the Eternal Warrior skeleton, then hand fixes. Rules: `Nagara/.claude/skills/nagara-hero-animation/SKILL.md`; a clip is done only when seen in the running game.
- **Other way:** UE 5.9 already ships an experimental Kimodo plugin (`Engine/Plugins/Experimental/Animation/Kimodo`, editor only, makes clips in Sequencer). It is off. Turning it on is a plugin change and downloads Python packages, so ask the owner first; this PC has 4 GB of video memory.
- The other tools in that post (DLSS 5, RTXDI, RTX GI, path tracing, Nsight, in-game inferencing) are for rendering and speech, not animation.

## How we work on this PC
- 2026-12-17: run scripted checks with `-RenderOffscreen`. With a window, the owner's own mouse and keys reach the game and the combat check fails in a different place each time (70, 77 and 83 of 83 on the same build).
- 2026-12-17: C: is nearly full. Put films and other large output on D: (`Nagara/Saved/Film`).
- One Unreal at a time, both agents together. Look at `git status` first; never stash, reset or overwrite the other agent's uncommitted work.
- Painted Astra layers: cut by `Nagara/Tools/UIArt/src/paint_art.py`, made to bend by `paint_morph.py` (preview: `Saved/Review/fx_morph.png`), meshes by `Tools/Blender/build_paint_morph.py`, import by `Tools/Python/astra_fx_import.py`.
