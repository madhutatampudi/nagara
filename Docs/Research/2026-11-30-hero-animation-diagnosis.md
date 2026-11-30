# Hero animation diagnosis (research only, 2026-11-30)

**Why:** owner goal 2026-11-30 asked for animation work. The `nagara-hero-animation` skill says: research first, report, and get the owner's approval before changing any animation file. Nothing was changed. Downloads (Fab packs, GASP) and engine plugin changes also need the owner (`Docs/Research/2026-11-30-fab-animation-shortlist.md`).

**How it was measured:** the project's own clip tools, in world 1 (`Lvl_ForestWorldV2`, seed 1234, game lighting), with numbers rather than eyeballing:

| Tool | What it logs |
|---|---|
| `Tools/hero_qa.ps1` | Body numbers while running and attacking |
| `-NagaraIdleShot -NagaraCam=front\|side` | Hand distance from the torso line; screenshots `Saved/Screenshots/Hero/idle_*.png` |
| `-NagaraSwordClip -NagaraCam=front` | Grip angle and gap, every 0.1 s |
| `-NagaraGaitClip -NagaraCam=side` | Foot plants: how far a planted foot slides (checklist limit 2 cm) |

## Results

| Clip / action | What is wrong | Likely cause | Proposed fix (needs the owner's OK) | How to verify |
|---|---|---|---|---|
| **Walk** (`EW_BS_Idle_Walk_Run`, `EW_MF_Unarmed_Walk_*`, at 200 cm/s) | **Every planted foot slides 7-8 cm.** 14 of 14 plants exceed 2 cm (average 7.0, worst 8.0). | The clip's stride speed does not match the capsule speed, and nothing corrects for it (no playback-rate matching, stride warping or foot lock). | Either (a) set each blend-space sample at the clip's real root speed and scale the play rate to the actual speed (no plugin), or (b) stride warping from the engine's Animation Warping plugin (a plugin change). Add a foot lock with IK if either leaves residue. | `-NagaraGaitClip`: `NAGARA_FOOT` worst drift <= 2 cm at walk |
| **Run / sprint** (`EW_MF_Unarmed_Jog_*`, 450-700 cm/s) | No planted foot was detected at all: the feet never stand still on the ground. | Same mismatch, larger at speed (skating). | As for walk. | Plants are detected at run and sprint, worst drift <= 2 cm |
| **Standing attacks** (`EW_MM_Sword_Light01-03`, `Heavy`, `Charged`) | Mostly planted (average 0.8 cm), but a few plants slide up to **4.5 cm**. | In-place attack clips with foot motion and no root motion or foot lock. | Root motion for committed attacks (the skill's rule: locomotion in place, committed actions with root motion), or a foot lock during the swing. | `-NagaraSwordClip`: worst drift <= 2 cm |
| **Idle** (`EW_MM_Idle` + the humanize layer) | **No hand clipping:** hands are 43.2 / 40.7 cm (front) and 43.5 / 40.5 cm (side) from the torso line, against a 22 cm clearance radius. The guard never needed to swing (0 degrees). | - | None needed for clipping. Stiffness was not judged: the start clearing is too dark for a close look. | A close-up in brighter light |
| **Sword grip** (all attack steps) | The sword stays in the hand: grip gap at most 3.7 cm in every step. The blade-to-forearm angle runs 10-75 degrees in the light attacks and about 100 degrees in heavy and charged. | Likely the overhead wind-up (blade back over the shoulder). | Look at a heavy and charged close-up before changing anything. | Grip gap <= 4 cm; owner look at the wind-up |
| **Block and the 4 Astra casts** | No distinct animation (OpenChecks C46 item 2). | No clips. | Clips from GASP or a Fab pack (download: owner), or hand-keyed in Control Rig. | A clip per action, seen in game |
| **Hit reactions on the hero** | `EW_MM_HitReact_*` (front light/medium/heavy, back medium) exist. Whether the hero plays them was not measured here. | - | Measure in the next pass. | A CombatCheck stage for hero hit reactions |
| **Lighting at the world 1 start** | The hero reads mostly as gold outlines in the dark start clearing (idle shots). | The canopy over the start; see the light pass (C83). | Owner look with C83. | Idle shots in a lit clearing |

## Recommendation (for the owner)

1. Fix the foot sliding first. It is measurable, needs no download, and is the biggest "stiff, generic" tell in motion. Start with option (a), play-rate matching (no plugin).
2. Then root motion or a foot lock for the attacks.
3. Block and Astra casts wait for the animation source decision (GASP or Fab: needs the owner).

## Fix 1 applied: play-rate matching (2026-11-30, owner OK)

`Tools/Python/hero_gait_fix.py` placed the walk row at 257 cm/s and the jog row at 481 cm/s, the speeds the clips' planted feet imply (`hero_gait_speeds.py`; the rows were at 300 and 600). Same gait run before and after (world 1, seed 1234):

| Measure | Before | After |
|---|---|---|
| Walk 202 cm/s: slide per plant (`NAGARA_FOOT`) | 7.2 cm average, worst 8.0 | 4.0 cm average, worst 5.3 (10 of 12 still over 2 cm) |
| Walk: slowest foot speed while down (`NAGARA_SLIP`) | about 20-30 cm/s, always forward | about 5-18 cm/s |
| Jog 450 cm/s: slowest foot speed while down | about 13-131 cm/s, mostly forward | about 13-90 cm/s (one 186), both ways |
| Jog and sprint: planted feet detected | none | none |

**What is left (likely cause):** inside the retargeted jog clip the planted foot itself moves unevenly: 404 to 591 cm/s within one step (10th to 90th percentile), around its 481 cm/s average. Walk is 202 to 315 cm/s. No single playback speed holds such a foot still. The spread counts every frame within 3 cm of the foot's lowest point, so heel strike and toe-off inflate it; the humanize layer's leg IK and cycle variation were not ruled out as an extra source in game.

**Next options (need the owner):**
1. A foot lock: while a foot is down, IK pins it where it landed and releases it smoothly as it lifts. This would go in the existing humanize layer, which already has two-bone leg IK.
2. Cleaner source clips: GASP's locomotion (download approved 2026-11-30, waiting on the owner's Fab sign-in).

## Fix 2 applied: foot lock (2026-11-30, owner OK)

`Source/Nagara/NagaraFootLock` (pure rules, 5 unit tests) in the hero anim layer's leg IK. Measured with the animation's own foot position (the socket read in the actor's Tick was one frame of movement off while the hero sped up). Same clip with `-NagaraNoFootLock` and without:

| Measure | Lock off | Lock on |
|---|---|---|
| Walk 202 cm/s: slide per plant | 3.97 cm average, worst 5.09 (10 of 12 over 2 cm) | 0.20 cm average, worst 1.83 (0 of 12 over 2 cm) |
| First step from standing | (not comparable) | 0.00 cm |
| Jog 450 cm/s: slowest foot speed while down | 13-90 cm/s | 0-4 cm/s in 8 of 10 windows (2 windows 71-77: the right foot did not lock) |
| Attacks (sword clip): slide per plant | 0.93 cm average, worst 4.51 (2 over 2 cm) | 0.00 cm average, worst 0.09 |

Not measured reliably: sprint and the stop after it (the gait clip's sprint includes a jump and its timing varies between runs), strafing, walking backwards. Videos: `Nagara/Saved/Review/video/footlock_compare.mp4` (lock off left, on right).
