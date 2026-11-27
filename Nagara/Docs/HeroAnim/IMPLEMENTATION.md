# Nagara — Subagent 1 hero animation: implementation runbook

Date: 2026-11-18. Status: user approved ALL of Subagent 1's Fixes 1–5 on
2026-11-18 10:16 IST. This package turns the approved fixes into work the
user runs on their PC. **Nothing in the game is fixed yet.** No fix in this
runbook is done until it has been seen in the running game and in a screenshot.

## Hard limits — read this first

- Muse cannot run Unreal Editor from here, cannot open `.uasset` binaries,
  and cannot write to the PC. Every step below is either a script the user
  runs on the PC or manual editor work the user does. Do not claim a fix
  works until the verification step for that fix has passed on the PC.
- Scope: only `D:\AI\Game\Nagara`. The file server serves only `D:\AI`.
- Engine: Unreal Engine 5.8, at `D:\UE\UE_5.8`. Project:
  `D:\AI\Game\Nagara\Nagara.uproject`. Run scripts from PowerShell, not Git
  Bash (it rewrites `/Game/...` paths). Close the editor or game before
  building. Headless script command (from `Game/CLAUDE.md`):
  `UnrealEditor-Cmd.exe Nagara.uproject -run=pythonscript -script="<abs path>" -unattended -nullrhi`
  or the shortcut `Nagara/Tools/run_game.ps1 -Script <name>.py`.
- **UNVERIFIED — Epic docs could not be opened from here.**
  `dev.epicgames.com` is blocked by policy for direct fetch in this
  environment (confirmed again 2026-11-18; the audit hit the same block).
  Every UE 5.8 menu path, setting name, and Python API call in this runbook
  that is not taken from the project's own scripts is marked UNVERIFIED and
  must be checked against the installed engine at `D:\UE\UE_5.8` before use.
  Paths and APIs taken from the project's existing `Tools/Python/hero_*.py`
  scripts are marked VERIFIED-BY-USE (they already ran on this project).
- **Ordering warning.** The approved order is Fix 5, Fix 1, Fix 2, Fix 3,
  Fix 4. There is one trap in that order: Fix 3 re-retargets the base
  `EW_*` clips. The new hand-keyed clips (`EW_MM_Sword_*`, `EW_MM_Astra_*`,
  `EW_MM_Block_*`) are new assets, so a re-retarget does not delete them —
  but they were built on the old retarget, so after Fix 3 re-check each one
  against the new base (hands, feet, root travel) and re-bake any that
  drifted. If the Fix 5 watch pass shows heavy hand clipping, do Fix 3's
  pose/chain check (Fix 3 steps 1–3) *before* baking the Light 1 pilot, so
  the pilot starts from the corrected base.

## What was verified from the code (not from memory)

These facts were read from `Source/Nagara/Combat/` on 2026-11-18 and change
how the fixes are wired. If the code on the PC differs, the code wins.

- Combo: 13 steps in `NagaraComboData.cpp` `MakeDefaultSwordCombo` —
  Light1, Light2, Light3, Heavy, Finisher, ChargedHeavy, RisingSlash,
  Skyfall, Cleave, Earthshaker, DashStrike, EvasiveSlash, Riposte.
  Sections: `Melee01`/`Melee02`/`Melee03` live in `EW_AM_ComboAttack`,
  `Attack` lives in `EW_AM_ChargedAttack`. Every step's `Montage` is
  assigned by `hero_player_swap.py` / `update_sword_combo.py`.
- Cancels: there is **no per-step cancel-window field** in
  `FNagaraAttackStep`. Chaining works by input buffering: any press during
  a swing is stored (`BufferedInput`) and `TryChain` runs it at the
  combo-check notify / montage blend-out. Dodge can be started from Idle,
  Attacking, or Blocking; block (`BlockStart`) cancels the current swing.
  So the cancel-windows table (`cancel-windows.csv`) is a design spec in
  fractions of montage length — the animator places the combo-check notify
  at the window start in each montage. Per-section cancel windows need a
  montage notify, not a data field.
- Hitstop already exists: `HitStopDuration = 0.04 s`,
  `HitStopDilation = 0.05`, a single global value on
  `UNagaraCombatComponent`, applied when a hit lands. There is no per-attack
  hitstop field. Scaling hitstop by damage needs a C++ change (see Fix 4
  step 4). The Astra `ImpactFeel`/`HitFeel` hitstops already exist per
  Astra (Breaker 0.08 s, Reach 0.04 s, Bastion 0.05 s, Storm 0.10 s global).
- Astras: the four Astras play `FNagaraAstraSpec.Anim` (per Astra, played
  by `CastAstra` as a dynamic montage with the spec's `BlendIn`/`BlendOut`/
  `PlayRate`/`AnimStartTime`). The code defaults set **no Anim for any of
  the four**, so the four Astras currently play no cast animation at all.
  The legacy `AstraAnim = EW_MM_Attack_03` is used only by
  `LegacyAgniAstra()`, which runs only when `bUseLegacyAgniAstra` is true.
- Hit reactions: the component has only `LightHitReacts` (array, random
  pick), `HeavyHitReact`, and `DeathAnim`. There is no medium, back, left,
  or right property and no direction selection. Wiring the Med/Back clips
  properly needs a C++ change (see Fix 1 step 9).
- `AttackSpeedScale = 1.2` on the combat component: every attack montage
  plays 20% faster than authored. Once attacks are hand-keyed with their
  own timing, set this to `1.0` (Fix 4 step 3) or the authored timing is
  wrong by 20%.
- Astra timing to match (from `MakeDefaultSpecs`): Breaker CastTime 0.95 s
  @ PlayRate 0.9, ImpactDelay 0.36 s; Reach 0.62 s @ 1.15, 0.22 s; Bastion
  0.5 s @ 0.8, 0.14 s; Storm 1.45 s @ 0.75, 0.68 s. A cast clip's length
  divided by its PlayRate should equal its CastTime; ImpactDelay is the
  press-to-impact time and should land on the cast's hit frame.

## Package contents

- `IMPLEMENTATION.md` — this runbook.
- `scripts/hero_backup.py` — backup before any change (run first).
- `scripts/hero_showcase_fix.py` — rebuild `Lvl_HeroShowcase` (Fix 5).
- `scripts/hero_qa_shots.py` — screenshot every clip (Fix 5).
- `scripts/hero_rewire_hitreacts.py` — report / interim-wire Med hit reacts.
- `scripts/hero_astra_unwire.py` — clear legacy Astra placeholder, wire cast clips.
- `scripts/hero_rootmotion_per_action.py` — root-motion flags per action (Fix 4).
- `scripts/hero_blendspace_check.py` — confirm the live Blend Space (F7).
- `scripts/hero_retarget_rerun.py` — re-run the retarget pipeline (Fix 3).
- `cancel-windows.csv` — cancel windows + hitstop per attack.
- `qa-checklist.md` — the Fix 5 watch-pass checklist (every clip).

## Step 0 — Back up (do this before anything else)

1. Copy this package's `scripts/` folder into
   `D:\AI\Game\Nagara\Tools\Python\` (the scripts are written to live there,
   alongside the existing `hero_*.py` files).
2. Run `run_game.ps1 -Script hero_backup.py` — it is a dry run by default
   and only prints what it would copy. Read the output, then set
   `DRY_RUN = False` in the file and run it again. It copies
   `Content/Characters/EternalWarrior` and `Tools/Python` into
   `D:\AI\Game\Nagara\_backup_heroanim_YYYYMMDD_HHMM\`.
3. Expected result: the backup folder exists with both folders inside.
   Verify: count the files in the backup against the originals.
4. Rollback for every later step: copy the backup folder's contents back
   over the project folder, then re-run `hero_player_swap.py` to restore
   the wiring. No step below deletes the old punch clips — they stay on
   disk until the new sword clips are proven in the game.

## Fix 5 — Visual QA pass first (gating)

Goal: fix the showcase camera, watch every clip in game lighting, and log a
verdict per clip before tuning anything blind.

### 5.1 Rebuild the showcase map

1. Run `run_game.ps1 -Script hero_showcase_fix.py`. It rebuilds
   `/Game/Maps/Test/Lvl_HeroShowcase` (hero on a floor in studio lights,
   playing `EW_MM_Idle`, fixed exposure) with two labelled cameras:
   `ShowcaseCam_FullBody` and `ShowcaseCam_CloseUp`, and the PlayerStart
   far away. VERIFIED-BY-USE pattern (same calls as `hero_showcase.py`).
2. Manual step (UNVERIFIED Python API, so the script does not do it):
   in the editor, open the map's World Settings and set Game Mode Override
   to a GameMode whose Default Pawn Class is None, so no pawn camera can
   override the showcase camera. If the engine offers no such setting in
   5.8, leave it and use the editor-viewport shots in 5.2 instead.
3. Verify: press Play in `Lvl_HeroShowcase` and confirm the view is the
   showcase camera (full body, hero centred, lights bright), not the
   third-person Spring Arm camera. If the pawn camera still wins, note it
   in the QA checklist and use viewport shots only.
4. Rollback: re-run the original `hero_showcase.py`, or restore the map
   from the Step 0 backup.

### 5.2 Screenshot every clip

1. Run the editor with the map open and execute `hero_qa_shots.py`:
   `UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_HeroShowcase "-ExecCmds=py D:/AI/Game/Nagara/Tools/Python/hero_qa_shots.py"`
   It cycles the 45-asset watch list (locomotion, jumps, dash, attacks,
   hit reacts, deaths), 3 views each (front / close / back), saving
   `Saved/Screenshots/WindowsEditor/heroqa_<clip>_<view>.png`.
   To shoot one clip only: set env `HERO_QA_CLIPS=EW_MM_Attack_01` before
   launching the editor. Missing clips are logged and skipped, never fatal.
2. Also shoot the sword in hand (C44): close-up of the right hand on
   `weapon_r`, and the sword on `weapon_back` from behind. Confirm the
   `weapon_back` socket exists in the editor (TO-CHECK — the swap script
   only sets `weapon_r`).
3. Verify: the screenshot folder holds one file per clip per view, and the
   hero is lit and centred in them (not dark, not overridden by the game
   camera — the audit's earlier shots failed both ways).

### 5.3 Fill in the verdicts

1. Open `qa-checklist.md` and fill one row per clip: GOOD / FIX / MISSING,
   plus a note on what is wrong. Pay special attention to: hand clipping
   (which hand, which frame/pose, which body part it enters), twisted
   wrists/knees, foot slide, the sword reading as a flat white bar, and
   whether sprint reads as a run or a fast jog.
2. Expected result: a complete verdict table. Do not start Fix 1 for a clip
   whose row is blank.
3. Sign-off line at the bottom of the checklist: clips watched ___ / 45,
   clips marked FIX ___, hand clipping confirmed in ___.
4. Rollback: none needed — this fix changes no gameplay asset, only the
   test map and screenshots.

## Fix 1 — Replace the punch attacks with hand-keyed greatsword attacks

Goal: Light 1, Light 2, Heavy, Finisher, Charged, plus the 9 other combo
steps, as real greatsword swings. New clip names (do not reuse the punch
names, so the old clips stay as rollback):

| New clip | Replaces | Combo step | Section | Montage |
|---|---|---|---|---|
| EW_MM_Sword_Light01 | EW_MM_Attack_01 | Light1 | Melee01 | EW_AM_ComboAttack |
| EW_MM_Sword_Light02 | EW_MM_Attack_02 | Light2 | Melee02 | EW_AM_ComboAttack |
| EW_MM_Sword_Light03 | (third swing; was Attack_03 in the combo) | Light3 | Melee03 | EW_AM_ComboAttack |
| EW_MM_Sword_Heavy | EW_MM_Attack_03 (heavy use) | Heavy | Attack | EW_AM_ChargedAttack |
| EW_MM_Sword_Finisher | — | Finisher | Melee03 | EW_AM_ComboAttack |
| EW_MM_Sword_Charged | EW_MM_ChargedAttack | ChargedHeavy | Attack | EW_AM_ChargedAttack |
| EW_MM_Sword_RisingSlash | — | RisingSlash | Melee02 | EW_AM_ComboAttack |
| EW_MM_Sword_Skyfall | — | Skyfall | Melee03 | EW_AM_ComboAttack |
| EW_MM_Sword_Cleave | — | Cleave | Attack | EW_AM_ChargedAttack |
| EW_MM_Sword_Earthshaker | — | Earthshaker | Attack | EW_AM_ChargedAttack |
| EW_MM_Sword_DashStrike | — | DashStrike | Melee01 | EW_AM_ComboAttack |
| EW_MM_Sword_EvasiveSlash | — | EvasiveSlash | Melee02 | EW_AM_ComboAttack |
| EW_MM_Sword_Riposte | — | Riposte | Melee03 | EW_AM_ComboAttack |

Note: the audit's "Attack_03 becomes the heavy/finisher" is refined here by
the code: Light3, Heavy, and Finisher are three different steps with
different sections and damage (14 / 18 / 26), so they need three different
clips, not one. Attack_03's two jobs (third light swing and Astra
placeholder) are split: Light3 takes the swing, the Astra casts take the
placeholder (Fix 2).

### 1.0 Pilot first: Light 1 only

Do all of 1.1–1.8 for `EW_MM_Sword_Light01` first. Watch it in the combat
arena (`Lvl_CombatArena`). Only when Light 1 reads as a real greatsword
swing in the arena screenshot do the other 12 clips.

### 1.1 Set up a Control Rig for the hero (UNVERIFIED — check in the editor)

1. The hero skeleton `EW_Hero_Body_Skeleton` has no Control Rig asset in
   the files read. Create one for it (UNVERIFIED menu path — in UE 5.8
   this is normally Content Browser right-click > Animation > Control Rig,
   or via the skeleton asset; confirm in the installed engine).
2. **Backwards Solve is required** for Bake to Control Rig to offer your
   rig: a custom rig without a Backwards Solve graph does not appear in
   the Bake to Control Rig menu — only the built-in Manny/Quinn rigs do
   (Unreal forums, 5.6+). If your rig does not appear, either add the
   Backwards Solve event to the rig, or use the built-in FK Control Rig:
   in Sequencer, right-click the character track > Edit with FK Control
   Rig, which works on any skeleton out of the box.
3. Verify: the rig appears in the Bake to Control Rig list for the hero
   skeleton. If it does not, stop and fix the rig before keying anything.

### 1.2 Bake the base clip to Control Rig (UNVERIFIED menu names)

1. Open the source punch clip (`EW_MM_Attack_01` for Light 1) in the
   Animation Editor, or add it to a Level Sequence on the hero.
2. Bake to Control Rig (UNVERIFIED — normally right-click the animation
   track > Bake to Control Rig, tolerance 0.1; confirm in the editor).
   This gives keyed FK controls for every bone on every frame.
3. Save the result as a new Animation Sequence named
   `EW_MM_Sword_Light01` in `/Game/Characters/EternalWarrior/Anims/`.
   Do not overwrite `EW_MM_Attack_01`.
4. Verify: the new clip plays identically to the punch clip before any
   hand-keying (same timing, same root).

### 1.3 Hand-key the greatsword swing

Key poses, in order, on the Control Rig (this is the handmade part — do not
ship the baked punch):

1. **Grip first.** Right hand: defined grip on `weapon_r`, fingers curled
   around the grip, blade along +X (the sword asset's blade axis; the swap
   script turns it -90° yaw on the socket). Left hand: target on the
   blade/grip for the two-handed swing — pin it with IK so it stays on the
   weapon through the swing (Unreal forums: two-handed hold needs the off
   hand IK-pinned to the weapon, or it drifts).
2. **Anticipation.** Wind the sword back and to the side, weight over the
   back foot, head tracking the target. Player anticipation must be short
   (the player needs to feel in control), so keep the wind-up tight and
   put the weight in the follow-through.
3. **Hit.** Fast swing across the body, hips and shoulders driving it,
   sword tip leading. The hit frame is where the damage trace fires — the
   montage notify must land on this frame (see 1.5).
4. **Follow-through and settle.** Sword carries through, body recovers,
   feet re-plant. The player regains control before the animation ends
   (cancel window opens at the hit frame — see `cancel-windows.csv`).
5. **Hand clipping check.** At every key pose, check both hands against
   the torso in the viewport. If a hand enters the body, fix the wrist /
   elbow / shoulder chain on the rig, not the mesh. If clipping survives
   the hand-keying, the cause is upstream — go to Fix 3.
6. Bake the Control Rig back to an Animation Sequence (UNVERIFIED —
   normally right-click the character track > Bake Animation Sequence;
   confirm in the editor). Save as the new clip name from the table.
7. Verify: play the new clip on the hero in `Lvl_HeroShowcase`, front and
   close-up. It must read as a greatsword swing, not a punch with a sword
   attached. Screenshot `heroqa_EW_MM_Sword_Light01_close`.

### 1.4 Repeat for the other 12 steps — with distinct silhouettes

Each step needs a different arc so the chain reads at combat distance:
Light 1 horizontal right-to-left, Light 2 horizontal left-to-right,
Light 3 diagonal down, Heavy overhead, Finisher wide 360° sweep, Charged
long wind-up then fast release, RisingSlash low-to-high launcher,
Skyfall overhead slam, Cleave wide horizontal, Earthshaker ground slam,
DashStrike lunging thrust, EvasiveSlash quick slash out of the dodge,
Riposte fast punish thrust after a perfect block. Keep each clip's length
close to the punch clip it replaces at first (the combo data's PlayRate
per step — Finisher 0.85, Charged 1.0, Rising 0.9, Skyfall 1.1, Cleave
1.15, Earthshaker 0.8, DashStrike 1.2, EvasiveSlash 1.3, Riposte 0.9 —
already encodes the intended weight; do not re-time the data until the
clips are proven).

### 1.5 Rebuild the montages and re-time the notifies

1. Open `EW_AM_ComboAttack`. Its sections are `Melee01`, `Melee02`,
   `Melee03`. Replace each section's sequence with the matching new
   sword clip (Light1/DashStrike → Melee01, Light2/RisingSlash/
   EvasiveSlash → Melee02, Light3/Finisher/Skyfall/Riposte → Melee03).
   Open `EW_AM_ChargedAttack`. Its sections are `Charge` (loop while
   held) and `Attack`. Replace the `Attack` section's sequence with
   `EW_MM_Sword_Charged`; Heavy, Cleave, and Earthshaker also use the
   `Attack` section of this montage (per `update_sword_combo.py`:
   section `Attack` → charged montage).
2. **Combo-check notify (TO-CHECK in the editor).** Find the notify in
   each montage that triggers `HandleCheckCombo` (the function exists in
   `NagaraCombatComponent.cpp`; which notify calls it was not verifiable
   from the code read — look in the montage's notify track and in the
   AnimBP). Place it at the cancel-window start from
   `cancel-windows.csv` (0.55 of the montage for lights, 0.60 for
   heavies, 0.65 for finishers). Any press before that point is buffered
   by the code and chains at the notify; a press after it chains at
   blend-out.
3. **Hit notifies.** The damage trace fires from a notify in the montage
   (confirm which one in the editor). Move it to the new clip's hit
   frame. If the hit lands a frame before or after the sword visually
   connects, the combat feels wrong — check it in the arena, not in the
   editor preview.
4. **Hitstop.** Do not add hitstop notifies yet — hitstop is a single
   global value in code (see Fix 4 step 4).
5. Verify: play the full combo in `Lvl_CombatArena` (Light → Light →
   Light → Heavy → Finisher, plus a charged heavy). Screenshot each swing
   at its hit frame. The hit must land on the swing frame.

### 1.6 Re-wire the combo data to the new montages

1. In the editor, open `/Game/Combat/Data/DA_SwordCombo` and confirm each
   step's `Montage` is still `EW_AM_ComboAttack` / `EW_AM_ChargedAttack`
   (the montages themselves now hold the new clips, so the data usually
   needs no change). If any step still points at a punch montage, fix it.
2. Or run the existing `update_sword_combo.py` — it rebuilds the steps
   from the code defaults and re-assigns the montages by section
   (`Attack` → charged montage, else combo montage). WARNING: it calls
   `reset_to_default_combo()`, which rebuilds the steps — run it only if
   the step data is known-good in code, and back up first (Step 0).
3. Verify: `NagaraCombatCheck` on `Lvl_CombatArena` passes (command in
   `Game/CLAUDE.md`), and the combo plays the new clips in the arena.

### 1.7 Set AttackSpeedScale back to 1.0

1. On the combat component (BP defaults), set `AttackSpeedScale` from
   `1.2` to `1.0`. The hand-keyed clips are authored at their true speed;
   the 20% speed-up was a bandage for the clunky punches.
2. Verify: the combo still feels responsive in the arena. If Light 1 now
   feels slow, the clip itself is too slow — fix the clip, do not raise
   the global scale again.

### 1.8 Wire the unwired hit reactions (interim)

1. Run `run_game.ps1 -Script hero_rewire_hitreacts.py` (report first —
   it defaults to report-only). It shows the current `LightHitReacts`
   (Front Lgt 01–04), `HeavyHitReact`, and `DeathAnim`.
2. Set `APPLY = True` and re-run to append `EW_MM_HitReact_Front_Med_01`
   and `_02` to `LightHitReacts`. They will play as light reactions —
   an interim step, documented in the script.
3. `EW_MM_HitReact_Back_Med_01` and the missing Back Lgt/Hvy, Left, and
   Right reactions **cannot** be wired from a script: there is no
   property and no direction selection in code. The C++ change needed:
   add `MediumHitReacts` (array) and `BackHitReact` (single, or an array
   by direction) properties to `UNagaraCombatComponent`, and in the hit
   path choose the reaction by damage band (light / medium / heavy) and
   by hit direction (dot product of attacker direction vs facing). This
   is a code change for the owner to approve separately — do not hand-edit
   the component header as part of this animation pass. Until it lands,
   hits from behind or the side play a front reaction.
4. Verify: take medium hits from the front in the arena and confirm a Med
   reaction plays; take a hit from behind and record (honestly) that a
   front reaction plays.

### 1.9 Confirm the live Blend Space (F7)

1. Run `run_game.ps1 -Script hero_blendspace_check.py` (report only). It
   lists both `EW_BS_Idle_Walk_Run` and `EW_BS_Idle_Walk_Run1` with their
   referencers.
2. Open `EW_ABP_Unarmed` in the editor and confirm which Blend Space its
   locomotion node references. Only then set `LIVE_PATH` / `ORPHAN_PATH`
   in the script and set `DELETE_ORPHAN = True` to delete the orphan.
   Never delete on the strength of the name — `Run1` is claimed live by
   `gb_hero_locomotion.py` but was never confirmed in the AnimBP.
3. Verify: locomotion still blends idle/walk/jog in the game after the
   deletion, and `gb_hero_locomotion.py` re-runs cleanly.

### Fix 1 verification (all of it, before moving on)

- Build clean, unit tests pass, Blueprints compile (commands in
  `Game/CLAUDE.md`).
- `-NagaraCombatCheck` on `Lvl_CombatArena` passes, run twice (AI checks
  are run several times per the project rules).
- `-NagaraHeroQA` passes.
- Screenshots: every new sword clip at its hit frame in the arena, plus
  the full combo. Add a `CHANGELOG.md` entry stating what was verified
  and what was not. Update `Docs/OpenChecks.md` C46/C47 (sword attacks
  done, hit-react Med wired, Blend Space confirmed).
- Rollback: re-run `hero_player_swap.py` (re-wires the old punch montages
  and the old hit reacts), or restore the Step 0 backup.

## Fix 2 — Author the missing verbs: block set + 4 Astra casts

### 2.1 Block set (4 clips)

Author in Sequencer / Control Rig exactly like Fix 1 (bake a base clip
— use `EW_MM_Idle` as the base — then hand-key). New names in
`/Game/Characters/EternalWarrior/Anims/`:

| New clip | Purpose | Read |
|---|---|---|
| EW_MM_Block_Raise | Guard rises (0.2 s — matches PerfectBlockWindow) | Sword across the body, edge toward the threat |
| EW_MM_Block_Hold | Loop while blocking | Low guard, sword vertical, weight forward |
| EW_MM_Block_Hit | Blocked hit lands | Small shake, no full stagger, guard holds |
| EW_MM_Block_Perfect | Perfect block | Attacker staggers; hero pose reads as a punish window |
| EW_MM_Block_GuardBreak | Guard broken | Collapse, sword drops, 1.0 s stagger |

Wiring (TO-CHECK in the editor — there is no block-animation property on
the combat component, and block is a state, not a montage): find how
`EW_ABP_Unarmed` knows the character is blocking (likely a bool from the
combat component — confirm the variable name in the AnimBP). Wire the
clips into the AnimBP's blocking state: Raise on entering Blocking,
Hold while Blocking, Block_Hit on a blocked hit, Block_Perfect on a
perfect block, GuardBreak on guard break. If the AnimBP has no blocking
state, that is a bigger AnimBP change — stop, report it, and do not fake
it with a dynamic montage from code. Verify in the arena: block, take a
hit, perfect-block, get guard-broken — screenshot each.

### 2.2 Four Astra casts (4 clips)

Author like Fix 1, one per Astra, distinct silhouette and timing. New names
in `/Game/Characters/EternalWarrior/Anims/`:

| New clip | Astra | Silhouette | Target length (clip = CastTime × PlayRate) |
|---|---|---|---|
| EW_MM_Astra_VajraBreaker | Vajra Breaker | Heavy overhead slam | 0.95 × 0.9 = 0.86 s |
| EW_MM_Astra_SerpentsReach | Serpent's Reach | Forward lash | 0.62 × 1.15 = 0.71 s |
| EW_MM_Astra_DivineBastion | Divine Bastion | Grounded ward raise | 0.5 × 0.8 = 0.40 s |
| EW_MM_Astra_VajraStorm | Vajra Storm | Wide area cast, rise then slam | 1.45 × 0.75 = 1.09 s |

Target lengths are computed from the code defaults — TO-CHECK in the
editor against the actual clip lengths once baked. If a clip is longer or
shorter, adjust the spec's `CastTime` and `ImpactDelay` in the editor to
match (ImpactDelay must land on the cast's hit frame: Breaker 0.36 s,
Reach 0.22 s, Bastion 0.14 s, Storm 0.68 s from press). The spec's
`LungeDistance`/`HoverHeight`/`SlamSpeed` already drive code motion
during the cast (`TickAstraMotion`) — do not also author the same travel
into the clip's root, or the two will fight (see Fix 4 step 2).

### 2.3 Wire the casts and remove the placeholder

1. Run `run_game.ps1 -Script hero_astra_unwire.py` (report first). It
   prints each spec's current `Anim` (expected: None for all four) and
   whether each proposed cast clip exists.
2. After the 4 cast clips exist, set `APPLY = True` and re-run. It clears
   the legacy `AstraAnim` (sets it to None) and sets each spec's `Anim`
   to its cast clip. A spec whose clip does not exist is left alone and
   logged MISSING — the script never wires a clip that is not there.
3. Verify: cast each Astra in `Lvl_AstraArena`, screenshot each at
   anticipation, cast, and impact, and confirm `EW_MM_Attack_03` no longer
   plays for any Astra. Run the Astra check (4/4). Note: Astra *effect*
   visuals are Subagent 2's scope, not this fix.
4. Rollback: re-run `hero_player_swap.py` (restores legacy AstraAnim to
   Attack_03) and clear the four spec Anims in the editor.

## Fix 3 — Fix the retarget, then re-retarget, then per-clip cleanup

Do this in the editor, in this order. Do not hand-edit all 40 sequences —
fix the retarget first, then touch up only the clips that still clip.

### 3.1 Check the retarget pose by eye (UNVERIFIED menu paths)

1. Open `RTG_Mannequin_to_EW` (`/Game/Characters/EternalWarrior/Rig/`).
   Compare the source retarget pose against the target pose, joint by
   joint: shoulders, elbows, wrists, spine, pelvis, knees. The sources
   are A-pose Mannequin clips; a T-pose/A-pose mismatch is the commonest
   cause of twisted arms (verified from the retargeting sources in the
   audit). Fix the pose in the Retargeter (UNVERIFIED — normally the
   Retarget Pose editor with Auto Align; confirm the exact panel in 5.8),
   not by editing clips.
2. Verify: the target pose matches the source pose at rest, arms hanging
   naturally, wrists straight. Screenshot the before/after pose.

### 3.2 Hand-check every IK Rig chain

1. Open `IK_EW_Hero` and `IK_Mannequin_Src`. Both were built with
   `apply_auto_generated_retarget_definition()` only — no manual chain
   fix is recorded anywhere. Check every chain by hand, especially:
   LeftArm and RightArm (shoulder → elbow → wrist → fingers), fingers,
   spine, legs. A wrong finger or wrist chain twists the hand into the
   torso at rest and in swings.
2. Confirm the Retarget Root is the pelvis on both rigs, and the root
   motion bone is `root` (set by `hero_retarget.py` — VERIFIED-BY-USE).
3. Verify: chain start/end bones match the skeleton; no twist bone is
   mapped into a chain; no leaf bone is in a chain. Log the chain list
   (the retarget script already logs it — compare).

### 3.3 Spatially Aware Retargeting — verify before touching it

1. UE 5.7 introduced experimental Spatially Aware Retargeting (Relative
   IK Op plugin, `Body Intersect Goals` op, physics colliders pushing IK
   goals away from the body, sphere/capsule shapes only). Whether it
   ships, is stable, and behaves the same in **5.8 is UNVERIFIED** — the
   5.8 release notes found in research mention only new foot-definition
   options and Retarget Override Sets for the IK Retargeter, not Spatially
   Aware Retargeting by name.
2. Check in the installed engine: Plugins > search "Relative IK" (or
   "Spatially Aware") and confirm the plugin exists and its state in 5.8.
   If it is absent or Experimental in a way the project cannot use, do
   NOT enable it — fall back to the pose/chain fix (3.1–3.2) plus per-clip
   cleanup (3.5). Record the answer (exists/stable/absent) in the
   CHANGELOG entry either way.
3. If it exists and is usable: add the op to the retargeter, set the
   target Physics Asset, and re-retarget one clip first to prove it
   reduces self-intersection before running the batch.

### 3.4 Re-run the retarget pipeline

1. Run `run_game.ps1 -Script hero_retarget_rerun.py` (dry run first — it
   prints the three steps). It runs, in order: `hero_retarget_anims.py`,
   `hero_fix_rootmotion.py`, `hero_rootmotion_check.py` (FIX = True).
2. **Warning — read the script header.** `hero_fix_rootmotion.py` as
   written fixes every clip whose source root travels, including attacks.
   The root-motion clips must keep their root travel (Fix 4). Before
   running step 2, check whether it would strip travel from the
   root-motion clips; if it would, skip step 2 for those clips by hand.
   `hero_lock_root.py` is deliberately NOT run by this script — it would
   delete the root travel the root-motion clips need.
3. `hero_rootmotion_check.py` overwrites root-motion flags from the
   Mannequin sources. Run `hero_rootmotion_per_action.py` with
   `APPLY = True` **after** this script, never before (Fix 4 step 1).
4. Verify: the retarget self-check passes (retargeted jog moves >= 12
   bones — logged by `hero_retarget_anims.py`), `-NagaraHeroQA` passes,
   and the Fix 5 watch pass is repeated on the re-retargeted clips
   (screenshot the worst clippers again). Expect the hand clipping to be
   reduced; if a clip still clips, go to 3.5 — do not re-run the batch
   hoping it fixes itself.

### 3.5 Per-clip cleanup only where clipping remains

1. For each clip that still clips after 3.4, open it in Sequencer, Bake
   to Control Rig (see Fix 1 step 1.2 — same Backwards Solve / FK Rig
   requirement), fix the hand penetration and foot sliding on the rig,
   and bake back to an Animation Sequence.
2. Do not hand-edit all 40 sequences. Fix the worst clips first (the ones
   marked FIX in the QA checklist), and stop when the watch pass is clean.
3. Verify: re-shoot the fixed clips in `Lvl_HeroShowcase` and confirm the
   hands clear the torso at every key pose. Rollback: restore the clip
   from the Step 0 backup.

## Fix 4 — Root motion per action + cancel windows

### 4.1 Set the flags with the script

1. Run `run_game.ps1 -Script hero_rootmotion_per_action.py` (report first).
   It measures root travel per clip and prints the flag each clip would
   get. Table: locomotion, idle, jumps, hit reacts, deaths, and Light 1/2
   stay in-place (`EnableRootMotion` False, `ForceRootLock` True). Root
   motion ON (`EnableRootMotion` True, `ForceRootLock` False): Heavy,
   Finisher, Charged, Dash, and the 4 Astra casts.
2. **The script refuses any root-motion clip whose root travel is under
   5 cm** and logs `NEEDS ROOT TRAVEL`. That is expected for clips whose
   travel was deleted by the old `hero_lock_root.py` run — the animator
   must author root travel into the clip in Control Rig first (Fix 1 /
   Fix 3), then re-run this script. Enabling root motion on a clip with
   no root travel does nothing except break blending.
3. Set `APPLY = True` and re-run to write the flags.
4. Rollback: re-run the script after editing its table, or restore from
   the Step 0 backup.

### 4.2 Set Root Motion Mode (UNVERIFIED — check in the editor)

1. In `BP_ThirdPersonCharacter` (or `EW_ABP_Unarmed` — confirm which one
   owns the setting in the installed engine), set Root Motion Mode to
   `Root Motion from Montages Only`. This is the setting the research
   sources agree on: locomotion stays code-driven, attacks/dodges/casts
   play through montages and drive the capsule. Do not use Root Motion
   from Everything — it would take root motion from locomotion too.
2. Verify: play a Heavy attack in the arena and confirm the capsule
   moves with the swing (no rubber-banding, no mesh running ahead of the
   capsule). If the mesh rubber-bands, the root travel is in the pelvis
   instead of the root — go back to Fix 3 step 4.
3. **Pick one driver per action, not two.** Dash already has code drive
   (`DodgeSpeed` 1100 cm/s for `DodgeDriveTime` 0.28 s). Astra casts
   already have code motion (`LungeDistance`, `HoverHeight`, `SlamSpeed`
   in `TickAstraMotion`). Attacks have `Step.Lunge` (DashStrike 1000 cm/s,
   Riposte 500 cm/s). If root motion is enabled for an action, remove or
   zero the code drive for that same action, or the two will add up and
   the character will overshoot. Decide per action in the editor and
   record the decision in the CHANGELOG entry.

### 4.3 Implement the cancel windows

1. Use `cancel-windows.csv` as the spec. The windows are fractions of
   montage length (clip lengths live inside the binary `.uasset` files
   and could not be read from here — read each clip's length in the
   editor and convert the fraction to a time).
2. Place the combo-check notify at each window's start in the montages
   (Fix 1 step 1.5). Dodge and block already cancel out of attacks in
   code (dodge from Attacking, block cancels the swing), so the montage
   work is: make sure the blend-out from a cancelled montage is short
   (0.1–0.2 s, matching `PlayReact`'s blend times) and that the next
   attack's blend-in does not snap.
3. Verify in the arena: mash Light during Light 1 — the chain must start
   at the window, not at the end of the clip and not instantly. Dodge
   out of a Heavy mid-swing — control must return immediately. Block
   during a swing — the guard must rise at once.

### 4.4 Hitstop — tune what exists, do not rebuild it

1. Hitstop already exists as a single global (`HitStopDuration` 0.04 s,
   `HitStopDilation` 0.05). Tune it first: try `HitStopDuration` 0.06 s
   for the feel pass and check Light vs Heavy in the arena. The proposed
   per-attack values in `cancel-windows.csv` (Light 2 frames, Heavy 4,
   Finisher/Charged 5, at the 30 FPS cap) are targets, not current
   behaviour.
2. Per-attack hitstop scaling needs a C++ change (no per-step field
   exists): add a `HitStopDuration` field to `FNagaraAttackStep`, read it
   in the hit path instead of the global, and cap it (the audit's rule:
   scale with damage, cap it, buffer input through the freeze). This is
   a code change for the owner to approve separately — do not hand-edit
   the combat headers as part of this animation pass.
3. Verify: hits feel weighty without the game freezing. Input pressed
   during hitstop must still fire afterwards (buffered input).

### Fix 4 verification

- Build clean, unit tests pass, Blueprints compile.
- `-NagaraCombatCheck` passes twice; `-NagaraHeroQA` passes.
- Arena screenshots: Heavy and Finisher lunges (capsule travel visible),
  Dash distance, each Astra cast. CHANGELOG entry + OpenChecks update.

## Final verification (whole package)

Run, in order, from `Game/CLAUDE.md` (close the editor/game first where
required):

1. `D:\UE\UE_5.8\Engine\Build\BatchFiles\Build.bat NagaraEditor Win64 Development -Project="D:\AI\Game\Nagara\Nagara.uproject" -WaitMutex`
2. Unit tests: `UnrealEditor-Cmd.exe Nagara.uproject "-ExecCmds=Automation RunTests Nagara" "-TestExit=Automation Test Queue Empty" -nullrhi -unattended`
3. Blueprints: `UnrealEditor-Cmd.exe Nagara.uproject -run=CompileAllBlueprints -unattended -nullrhi`
4. Combat check (twice): `UnrealEditor.exe Nagara.uproject /Game/Maps/Test/Lvl_CombatArena -game -NagaraCombatCheck -windowed`
5. Map check after the hero swap: `UnrealEditor.exe Nagara.uproject /Game/Maps/Lvl_ForestWorld -game -NagaraMapCheck -windowed`
6. Hero QA: the `-NagaraHeroQA` run and `Tools/hero_qa_check.py` on its log.
7. Screenshots: the Fix 5 watch pass repeated on the final clips, in game
   lighting, in `Saved/Screenshots/2026-11-18-heroqa/`.
8. `CHANGELOG.md`: one entry per fix, stating what was verified and what
   was not. `Docs/OpenChecks.md`: move C46/C47/C48 items to Done with
   dates and results, including failures. Do not mark anything done that
   was not seen in the running game.

## What this package does NOT do (explicitly out of scope)

- No Astra *effect* visuals (Niagara, materials) — Subagent 2.
- No cloth physics — Subagent 3. No texture work — Subagent 4. No general
  bug hunt — Subagent 5.
- No C++ changes. Three are identified and specified above (Med/Back hit
  reacts, per-attack hitstop, and possibly the AnimBP blocking state) —
  each needs the owner's approval as a code change before anyone edits a
  header.
- No new animation data is invented here: clip lengths, frame counts, and
  blend times are all marked TO-CHECK in the editor, and every UE 5.8
  menu path not taken from the project's own scripts is marked UNVERIFIED.

## Sources

- Local (read 2026-11-18): `subagent1-hero-animation-report.md`;
  `Game/CLAUDE.md`; `Game/Docs/OpenChecks.md` (C43–C50); `Tools/Python/`
  `hero_retarget.py`, `hero_retarget_anims.py`, `hero_fix_rootmotion.py`,
  `hero_rootmotion_check.py`, `hero_lock_root.py`, `hero_player_swap.py`,
  `gb_hero_humanize.py`, `gb_hero_locomotion.py`, `hero_showcase.py`,
  `hero_shot_editor.py`, `update_sword_combo.py`;
  `Source/Nagara/Combat/NagaraCombatComponent.h/.cpp`,
  `NagaraComboData.h/.cpp`, `NagaraCombatTypes.h`, `NagaraAstraTypes.h/.cpp`.
- Skills: `nagara-hero-animation`, `character-mapping-blender-unreal`,
  `game-feel-and-player-movement`, `combat-feel-and-encounter-design`.
- Web (2026-11-18): UE 5.8 is current (released 2026-06-17); IK Retargeter
  in 5.8 adds Retarget Override Sets and new foot-definition options
  (unrealengine.com 5.8 announcement; digitaldeveloper.io 5.8 changelog);
  Root Motion from Montages Only as the standard pattern
  (mocaponline.com root-motion guide; UE forums root-motion thread);
  Bake to Control Rig needs a Backwards Solve on a custom rig, otherwise
  use the built-in FK Control Rig (Unreal forums, 5.6+); two-handed weapon
  hold needs the off hand IK-pinned to the weapon (Unreal forums);
  retarget pose mismatch as the commonest cause of twisted arms, fixed in
  the IK Rig/Retargeter (UE 5.8 animation skill, github
  officialveron9-dotcom/claude-gamedev-skills).
- **Could not be verified:** `dev.epicgames.com` is blocked by policy for
  direct fetch here, so no Epic documentation page could be opened. All
  UE 5.8 menu paths in this runbook are therefore UNVERIFIED against Epic
  docs and must be checked in the installed engine. Spatially Aware
  Retargeting in 5.8 is unverified (documented for 5.7 as experimental).
  Clip lengths, frame counts, and blend times live inside binary
  `.uasset` files and could not be read here.
