# Subagent 1 Report — Eternal Warrior Hero Animation Audit

- **Date:** 2026-11-18
- **Scope:** Audit only. No Nagara file was edited, uploaded, or changed. No fix was applied.
- **Engine / project:** Unreal Engine 5.8, C++, "NAGARA: The Forgotten Yuga", single-player third-person action roguelite, PC first. Project at `D:\AI\Game\Nagara` on suraj-pc.
- **Connection:** Serve-AI verified working on 2026-11-18 — `http://suraj-pc:8000/` returned HTTP 200 with the `D:\AI` root listing, and `Content/Characters/EternalWarrior/` returned HTTP 200. All file evidence below comes from directory listings and text files read through that proxy. `.uasset` files are binary, so their contents could NOT be opened here; only names, paths, and the text scripts/docs around them were read.

## 0. Corrections to the task brief (important)

Three statements in the brief were true when OpenChecks C46 was written (2026-11-17) but are no longer true on the evidence dated 2026-11-18. The audit reports the newer state:

1. **The player character DOES now use the Eternal Warrior.** `CHANGELOG.md` 2026-11-18 says the Eternal Warrior is the player character with the sword in hand, build clean, unit tests 70/70, Blueprints 0 errors. `Tools/Python/hero_player_swap.py` sets `BP_ThirdPersonCharacter` mesh to `EW_Hero_Body` and anim class to `EW_ABP_Unarmed`.
2. **A new Anim Blueprint DOES exist.** `EW_ABP_Unarmed` is in `Anims/`, and `gb_hero_humanize.py` reparents it to `NagaraHeroAnimInstance`, whose proxy adds an eased procedural gait layer after the graph evaluates. `gb_hero_locomotion.py` says the AnimBP actually uses `EW_BS_Idle_Walk_Run1`.
3. **Hit reactions ARE now retargeted.** Eight `EW_MM_HitReact_*` files exist in `Anims/`, and `hero_player_swap.py` wires light (Front Lgt 01–04), heavy (Front Hvy 01), and death (Front 01) into `NagaraCombatComponent`. What is still missing is Back/Left/Right coverage and the Med/Back variants (see the table).

What is still true from the brief: no block animation, no Astra cast animations, no clip ever watched in game lighting, and the owner reports stiff animation and the hand clipping into the body.

## 1. Inventory — what exists

### 1.1 Eternal Warrior folder

`Game/Nagara/Content/Characters/EternalWarrior/`:

- `EW_Hero_Body.uasset`, `EW_Hero_Body_Skeleton.uasset`, `EW_Sword.uasset`, `M_EW_Body.uasset`, `M_EW_Sword.uasset`
- `Rig/`: `IK_EW_Hero.uasset`, `IK_Mannequin_Src.uasset`, `RTG_Mannequin_to_EW.uasset`
- `Textures/`: body and sword basecolour / metallic / normal / roughness (8 files)
- `Anims/`: **45 unique assets** (see 1.2)

### 1.2 Anim assets — 45 total, 40 of them AnimSequences

| Group | Count | Assets |
|---|---|---|
| Anim Blueprint | 1 | `EW_ABP_Unarmed` |
| Montages | 2 | `EW_AM_ComboAttack`, `EW_AM_ChargedAttack` |
| Blend Spaces | 2 | `EW_BS_Idle_Walk_Run`, `EW_BS_Idle_Walk_Run1` (see finding F7 — likely duplicate) |
| Locomotion sequences (MF) | 16 | Walk and Jog, each in 8 directions (Fwd, Fwd-Left, Fwd-Right, Bwd, Bwd-Left, Bwd-Right, Left, Right), all `Unarmed` |
| Attack / action sequences (MM) | 24 | `EW_MM_Attack_01`, `Attack_02`, `Attack_03`, `ChargedAttack`, `Dash`, `Death_Back_01`, `Death_Front_01/02/03`, `Death_Left_01`, `Death_Right_01`, `Fall_Loop`, `HitReact_Back_Med_01`, `HitReact_Front_Hvy_01`, `HitReact_Front_Lgt_01/02/03/04`, `HitReact_Front_Med_01/02`, `Idle`, `Jump`, `Land`, `WallJump` |

Source of every clip: retargeted Mannequin / Variant_Combat clips via `RTG_Mannequin_to_EW`. No clip was authored for the Eternal Warrior or for a sword.

### 1.3 Rig and retarget pipeline (from the scripts)

- `hero_retarget.py`: creates both IK Rigs with `apply_auto_generated_retarget_definition()` — **auto-generated chains only, no manual chain fixes recorded**. Sets root-motion bone to `root` on both rigs.
- `hero_retarget_anims.py`: sets source AND target rigs on the retargeter (this was the 2026-11-17 bug fix — a rebuilt retargeter had no TARGET IK rig, so FK chains were silently skipped and only the pelvis animated), `auto_map_chains` EXACT then FUZZY, `auto_align_all_bones` CHAIN_TO_CHAIN then DIRECT, batch-retargets Mannequin Unarmed / Death / Variant_Combat anims with prefix `EW_`. Self-check: a retargeted jog must move >= 12 bones.
- `hero_fix_rootmotion.py` + `hero_lock_root.py`: **move root-bone travel out of the pelvis and hold the root at its first-frame value in every clip whose root travels > 20 cm** — i.e. all locomotion (and any travelling attack) is made in-place; the capsule moves the character. This fixed the rubber-band loop (mesh running ahead of the capsule and snapping back).
- `hero_rootmotion_check.py` (FIX = True): copies `EnableRootMotion`, `RootMotionRootLock`, and `ForceRootLock` flags from each source clip onto the retargeted clip.
- `hero_player_swap.py`: wires the hero into `BP_ThirdPersonCharacter` — mesh, `EW_ABP_Unarmed`, sword static mesh on socket `weapon_r` with relative rotation yaw -90° (blade along +X), `dodge_anim = EW_MM_Dash`, hit reacts, `death_anim = EW_MM_Death_Front_01`, **`astra_anim = EW_MM_Attack_03` (a punch reused as the Astra cast)**, and combo data `DA_SwordCombo` steps to `EW_AM_ComboAttack` / charge to `EW_AM_ChargedAttack`.
- `gb_hero_locomotion.py`: tunes the blend space actually used (`EW_BS_Idle_Walk_Run1`) — Direction smoothing 0.15 s, Speed 0.20 s, exp decay, `Axis To Scale Animation = Speed` (above the top jog sample, authored at 600 cm/s, clips play faster in proportion, so sprinting at 700 cm/s keeps feet planted), target weight interpolation 5.0/s. Walk/jog clips carry L/R foot sync markers so samples blend foot-in-phase.
- `gb_hero_humanize.py`: reparents `EW_ABP_Unarmed` to `NagaraHeroAnimInstance` (procedural gait layer). Graph and variables untouched.
- `hero_showcase.py`: builds test map `Lvl_HeroShowcase` — hero on a floor in studio lights, playing `EW_MM_Idle`, fixed camera. This is the intended visual-QA vehicle, but see finding F5: its screenshots were unusable.

### 1.4 What the checks already proved (numeric only, not visual)

- `-NagaraHeroQA` + `Tools/hero_qa_check.py` (2026-11-17): PASS — running, 3 light attacks, heavy: feet swing 95/85 cm, hands 56/59 cm, pelvis drift <= 8 cm, light and heavy montages play. This proves bones move; it proves nothing about how it looks.
- 2026-11-18: build clean, 70/70 unit tests, Blueprints 0 errors, Astra check 4/4 (damage/knockback numbers only, no effect screenshots).
- Repeatedly NOT verified in `CHANGELOG.md` and C46/C47/C48: how any clip looks (no screenshot review), sword attacks (retargeted punches), sword grip pose, cloth, combat check and map check after the hero swap, Astra cast animations, Astra effect visuals.

## 2. Top 5 findings (ranked by severity)

### F1 — CRITICAL: attacks are retargeted unarmed punches, not sword attacks

`EW_MM_Attack_01/02/03` and `EW_MM_ChargedAttack` are the Variant_Combat unarmed clips retargeted onto the hero. `CHANGELOG.md` states this plainly twice: "sword attacks still use the retargeted Variant_Combat clips (punches), real sword animations not authored" and "the hero punches instead of using the sword". The combo system (`DA_SwordCombo`, Light → Light → Heavy → Finisher per the project brief §6.2, plus Rising Slash, Cleave, Dash Strike, Riposte in the combat data) therefore plays punch timing, punch reach, and punch poses while a greatsword is attached to `weapon_r`. The sword grip pose was never authored. This is visible in every fight and is the single biggest gap between the game and an AAA-looking action game.

### F2 — CRITICAL: block and Astra casts have no animation at all

- **Block:** no `EW_*Block*` asset exists anywhere in `Anims/`. Block currently works in code (RMB block, 140°→160° cone, gold guard disc, perfect block staggers the attacker, guard break) with no pose, no raise, no block-hit, no guard-break animation. The player cannot read their own defensive state from the character.
- **Astra casts:** no cast animation exists for any of the 4 Astras (Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm). `hero_player_swap.py` wires `astra_anim` to `EW_MM_Attack_03` as a placeholder. The Astra check 4/4 proves damage and knockback numbers only; `CHANGELOG.md` 2026-11-18 lists "Astra cast animations (none exist)" and "how the Astra effects look (no effect screenshots)" as NOT verified. (Full Astra VFX design is Subagent 2's job; this finding is the animation half.)

### F3 — HIGH: hand clipping into the body — cause not proven, three likely causes ranked

The hand clip was **not verified by this audit**: `.uasset` files are binary and cannot be opened through the file server, and no screenshot of the clip exists in the files read. The owner reports it, and C46 / `CHANGELOG.md` note twisted wrists/knees are possible because the sources are A-pose Mannequin clips. Ranked likely causes, from the pipeline evidence:

1. **Retarget-pose / proportion mismatch (most likely).** The sources are A-pose Mannequin clips; the Eternal Warrior has different proportions (broader chest, bigger biceps, cape/skirt bulk). Retargeting transfers only bone rotations and relative distances, so a mesh with bigger biceps can have its arms intersect its chest after retargeting — the standard failure mode documented for this system. The retargeter used `auto_align_all_bones` only; no manual retarget-pose correction is recorded in any script.
2. **Auto-generated chains, never hand-checked.** Both IK Rigs were built with auto-generated chains and the retargeter used auto chain mapping (EXACT/FUZZY). Finger chains and the arm chain (shoulder → elbow → wrist → fingers) are the chains auto-mapping gets wrong most often, and no manual chain fix is recorded. A wrong finger or wrist chain twists the hand into the torso at rest and in swings.
3. **No self-collision-aware retargeting.** UE 5.7 introduced experimental Spatially Aware Retargeting (Relative IK Op plugin, `Body Intersect Goals` op, physics colliders pushing IK goals away from the body, sphere/capsule shapes only). Nagara never used it — the pipeline predates it and the scripts contain no such op. Whether it is available and stable in UE 5.8 is **unverified** (see §5).

A fourth contributor: the sword grip was never authored, so the right hand holds nothing in a defined pose and the left hand has no target on the blade — there is no Hand IK / two-hand constraint keeping either hand out of the torso during swings.

### F4 — HIGH: every clip was forced in-place; no root-motion attacks

`hero_fix_rootmotion.py` and `hero_lock_root.py` hold the root in place in every clip whose root travels > 20 cm, and `hero_rootmotion_check.py` copies the source flags. That was the correct fix for locomotion (the capsule must move the character, or the mesh rubber-bands). But it also means **attacks, dash, and Astra casts are in-place montages with no root-motion translation**. The character therefore does not step into a heavy swing or lunge on a finisher; weight and reach have to come from code-driven capsule movement, which the current setup does not add per-attack. Combined with attacks playing 20% faster (`AttackSpeedScale`, added after "attacks felt clunky"), the likely feel is snappy but weightless — the opposite of a greatsword. The senior heuristic from the skills is: locomotion in place for control, root motion for committed actions (attacks, vaults, climbs), decided per action, not per project. Nagara currently applies one rule to all actions.

### F5 — HIGH: no clip has ever been watched in game lighting

Every hero entry in `CHANGELOG.md` and C46/C47/C48 ends with the same NOT-verified line: "the retargeted animations were never watched" / "no screenshot review yet". The numeric HeroQA pass (bone movement) is not a visual pass. The intended vehicle exists — `Lvl_HeroShowcase` (studio lights, plays `EW_MM_Idle`) — but its screenshots were unusable: the game camera overrode the showcase camera, and the first shot had lights far too dark (brightened afterwards, not yet seen). Until a watch pass happens, F1–F4 cannot be confirmed visually, and any fix risks tuning blind. This is the gating finding: do the watch pass first, then fix in priority order.

### Other findings

- **F6 — Hit-react coverage is partial.** 8 hit-react clips exist, but only Front Lgt 01–04, Front Hvy 01, and Death Front 01 are wired. `HitReact_Back_Med_01`, `HitReact_Front_Med_01/02` exist but are not wired in `hero_player_swap.py`. There are no Back Lgt/Hvy, Left, or Right hit reacts at all, so hits from behind or the side play a front reaction or nothing.
- **F7 — Duplicate Blend Space.** Both `EW_BS_Idle_Walk_Run` and `EW_BS_Idle_Walk_Run1` exist; `gb_hero_locomotion.py` tunes and names `...Run1` as the one the AnimBP actually uses. The original is probably an orphan from the rebuild. Confirm in the editor and delete it, or confirm it is the live one and `Run1` is the orphan — do not guess from names.
- **F8 — No run/sprint clip.** The top locomotion sample is Jog at 600 cm/s; sprint at 700 cm/s is faked by playing the jog faster (`Axis To Scale Animation = Speed`). At sprint the hero is a fast jog, not a run — no lean, no longer stride, no arm pump.
- **F9 — Locomotion is the strongest area.** 16-direction walk/jog with foot sync markers, blend-space smoothing, and a procedural gait layer is a solid base. Do not rebuild locomotion; polish it.
- **F10 — Sword visual is still reported broken.** `CHANGELOG.md` 2026-11-18: "sword is still a flat white bar (C44)". The swap script attaches it to `weapon_r` with a -90° yaw, but no screenshot in the files read confirms it reads as a sword in hand. Treat as unverified, not fixed.
- **F11 — Overlaps for other subagents (note only, do not start their work).** Cloth: cape/skirt weights were rewritten in Blender (stride test showed no leg-through-cape) but cloth physics is not in the AnimBP yet — Subagent 3. Textures: 4K re-bake and material colour/emissive done, back band and short pommel still owed — Subagent 4. Bugs: combat check and map check after the hero swap still owed — Subagent 5.

## 3. Per-clip table

Status key: EXISTS = file present in `Anims/`; WIRED = referenced by `hero_player_swap.py` or the AnimBP evidence; MISSING = no file; UNKNOWN = file exists but its look was never watched, so the fault is unconfirmed.

| Clip / action | Status | What is wrong (or unknown) | Likely cause | Proposed fix | How to verify in the running game |
|---|---|---|---|---|---|
| `EW_MM_Idle` | EXISTS, UNKNOWN | Never watched; stiffness reported by owner; may read "dumb" with no secondary motion | Raw retarget, no hand-keyed polish, no breathing/weight shift | Hand-key an idle in Sequencer (Control Rig bake): breathing, weight shift, sword held low, head life; keep as loop | `Lvl_HeroShowcase`, close-up front/side in game lighting; idle 10 s, watch hands, shoulders, cape |
| `EW_MF_Unarmed_Walk_*` (8 dir) | EXISTS, UNKNOWN | Never watched; foot slide risk at blend edges | Retarget proportions; blend-space smoothing only recently tuned | Watch pass first; fix only the directions that slide, with foot IK / stride warping | Walk all 8 directions in `Lvl_ForestRun`, watch feet at ground contact |
| `EW_MF_Unarmed_Jog_*` (8 dir) | EXISTS, UNKNOWN | Never watched; top speed 600 cm/s, sprint faked by speeding it up | No run clip authored | Watch pass; if sprint reads as fast jog, author a run clip (or retarget a run set) and add it as the top blend sample | Sprint 700 cm/s in game, watch stride, lean, arm pump |
| `EW_BS_Idle_Walk_Run` / `...Run1` | EXISTS | Duplicate; unclear which is live | Rebuild left both | Confirm live one in `EW_ABP_Unarmed`, delete the orphan in the editor | Open ABP, check blend-space reference; re-run locomotion after deletion |
| `EW_ABP_Unarmed` | EXISTS, WIRED | Graph/variables untouched by humanize script; procedural gait layer is the only "humanize"; no clip watched through it | ABP is the retargeted template graph plus a gait layer | Do not rebuild; add hand-keyed clips into it, then tune blend times per transition | Play every state in game; watch transitions idle→walk→jog→attack |
| `EW_MM_Jump`, `EW_MM_Land`, `EW_MM_Fall_Loop`, `EW_MM_WallJump` | EXISTS, UNKNOWN | Never watched; no jump-start/apex split; Land may have no squash | Single-clip jump from template | Watch pass; add squash-and-stretch on Land and a tucked apex if the jump reads floaty | Jump in game, watch feet, landing squash, dust/sound timing |
| `EW_MM_Dash` | EXISTS, WIRED (dodge) | Never watched; in-place, so dodge has no root-motion lunge; i-frame window not visible in debug | Root locked by `hero_lock_root.py` | Decide per action: give Dash root motion or a code-driven lunge; tint character during i-frames in debug builds to tune | Dodge in combat arena, watch distance covered vs capsule, check i-frame timing |
| `EW_MM_Attack_01` | EXISTS, WIRED (combo) | **Punch, not a sword swing**; no anticipation, no grip pose | Retargeted Variant_Combat unarmed clip | Replace with a hand-keyed greatsword light attack (see §4 fix 1) | Combat arena, 3-hit light chain, close-up: sword arc, hand on grip, hitstop on contact |
| `EW_MM_Attack_02` | EXISTS, WIRED (combo) | Same as Attack_01; second hit of the chain | Same | Replace with second light attack, different silhouette/arc so the chain reads | Same as above; chain must read as 3 distinct swings |
| `EW_MM_Attack_03` | EXISTS, WIRED (combo + Astra placeholder) | Same as Attack_01; also reused as every Astra cast | Same, plus placeholder reuse | Replace with heavy/finisher attack; remove its Astra wiring when real casts exist | Same as above; then cast each Astra and confirm Attack_03 no longer plays |
| `EW_MM_ChargedAttack` | EXISTS, WIRED | Punch wind-up, not a charged greatsword swing; no readable charge tell | Retargeted unarmed charged clip | Replace with hand-keyed charged swing: long anticipation, visible charge, fast release | Hold heavy in arena, watch wind-up readability, release timing, damage |
| `EW_AM_ComboAttack`, `EW_AM_ChargedAttack` | EXISTS, WIRED | Montages wrap the punch sequences; sections/notifies carry punch timing | Built on the punch clips | Rebuild montages around the new sword sequences; re-time notifies, hitstop, and cancel windows per section | Play full combo in arena; check hit lands on the swing frame, not before/after |
| `EW_MM_HitReact_Front_Lgt_01–04` | EXISTS, WIRED | Never watched; may be too small to read, or may clip the hand | Raw retarget | Watch pass; hand-key the flinch (head, torso, step back) if it reads as a twitch | Take hits from the front in arena, watch readability at combat distance |
| `EW_MM_HitReact_Front_Med_01/02`, `HitReact_Back_Med_01` | EXISTS, NOT WIRED | Exist but never play | Swap script wires only Lgt/Hvy/Death | Wire Med/Back variants into `NagaraCombatComponent` by damage and direction | Take medium hits from front and back, confirm the right reaction plays |
| `EW_MM_HitReact_Front_Hvy_01` | EXISTS, WIRED | Never watched; heavy reaction may lack stagger/knockback read | Raw retarget | Watch pass; add knockback step and longer recovery if it reads as a light flinch | Take heavy hits, watch stagger duration and recovery |
| HitReact Back Lgt/Hvy, Left, Right | MISSING | Hits from behind/side play a front reaction or nothing | Never retargeted (no source in the retarget list) | Retarget or hand-key back/left/right reactions; wire by hit direction | Take hits from all four directions, confirm a matching reaction each time |
| Block (hold, hit, perfect, guard break) | MISSING | No animation at all; block reads only as a gold disc | Never authored | Author a block set (see §4 fix 2) | Block in arena, watch raise, block-hit shake, perfect-block stagger pose |
| Astra casts × 4 (Vajra Breaker, Serpent's Reach, Divine Bastion, Vajra Storm) | MISSING | No animation; all four reuse `EW_MM_Attack_03` | Never authored | Author one cast per Astra with distinct silhouette and timing (see §4 fix 2) | Cast each Astra in `Lvl_AstraArena`, screenshot each cast at anticipation, cast, and impact |
| Run / sprint, crouch, turn-in-place, climb/vault | MISSING | Sprint is a sped-up jog; no crouch or vault | Never authored or retargeted | Sprint clip first (highest value); crouch/vault only if the design needs them | Sprint in game, watch stride and lean; compare with jog |
| `EW_MM_Death_*` (6) | EXISTS, 1 WIRED | Only `Death_Front_01` wired; other 5 never play; never watched | Swap script wires one | Wire death by direction; watch pass for ground clipping | Die from front/back/left/right in arena, watch the body settle without clipping the floor |

## 4. Proposed fixes (in order — approve before any edit)

### Fix 1 — Replace the punch attacks with hand-keyed greatsword attacks (highest value)

Author a new sword set in Sequencer by baking each retargeted clip to Control Rig, then hand-keying the sword poses on top: Light 1, Light 2, Heavy, Finisher, Charged. Give the right hand a defined grip on `weapon_r` and the left hand a target on the blade/grip for two-handed swings. Add anticipation (wind-up that sets the expectation of power), a fast hit, and follow-through that the player can cancel out of — the three-part structure (anticipation, hit frames, cooldown) with cancel windows per section. Rebuild `EW_AM_ComboAttack` / `EW_AM_ChargedAttack` around the new sequences and re-time notifies and hitstop. Do one attack first, watch it in the arena, and only then do the rest.

### Fix 2 — Author the missing verbs: block set + 4 Astra casts

Block: raise/hold, block-hit (small shake, no full stagger), perfect-block (stagger pose that reads as a punish window), guard-break (collapse). Astra casts: one per Astra with a distinct silhouette and timing — Breaker a heavy overhead slam, Serpent's Reach a forward lash, Divine Bastion a grounded ward raise, Vajra Storm a wide area cast. Remove the `astra_anim = EW_MM_Attack_03` placeholder wiring when the real casts land. (VFX per cast is Subagent 2's scope.)

### Fix 3 — Fix the retarget, then re-retarget, then clean up per clip

In the editor, in this order: (a) open `RTG_Mannequin_to_EW`, check the retarget pose by eye against the source (shoulders, elbows, wrists, spine — A-pose vs T-pose mismatch is the commonest cause of twisted arms); (b) hand-check every IK Rig chain, especially arms and fingers, after auto generation; (c) try UE 5.7+ Spatially Aware Retargeting (Relative IK Op plugin, `Body Intersect Goals` op, target Physics Asset) **after verifying it exists and is stable in UE 5.8** — it is experimental and was documented for 5.7, so do not assume it works the same in 5.8; (d) re-run `hero_retarget_anims.py` and the root-motion scripts; (e) clean up only the clips that still clip, in Sequencer via Bake to Control Rig, fixing hand penetration and foot sliding, then bake back to an Animation Sequence. Do not hand-edit all 40 sequences — fix the retarget first, then touch up the worst clips.

### Fix 4 — Root motion per action + cancel windows table

Keep locomotion in-place. Enable root motion (Root Motion from Montages Only) on Heavy, Finisher, Charged, Dash, and the Astra casts, so the character steps/lunges into committed actions. Write a cancel-windows table per attack (which sections can be cancelled into dodge, block, or the next attack, and when) and implement it in the combo data — cancel windows decide responsiveness more than animation length. Add hitstop scaled by damage with a cap, input buffered through the freeze.

### Fix 5 — Visual QA pass first (gating)

Fix the `Lvl_HeroShowcase` camera (the game camera overrode it), then watch every clip in game lighting and take close-up screenshots: idle, walk/jog all directions, jump/land, dash, all 3 attacks + charged, all hit reacts, deaths. Log a per-clip verdict (good / fix / missing) before starting Fixes 1–4, so no work is tuned blind. This pass also confirms or refutes F3 (hand clipping) with evidence instead of inference.

## 5. What I could NOT verify

- **The hand clip itself.** No `.uasset` can be opened through the file server, and no screenshot of the hero in game lighting exists in the files read. The cause ranking in F3 is inference from the pipeline scripts and the documented failure modes, not observation.
- **Any UE 5.8 menu path or setting.** `dev.epicgames.com` is blocked by policy for direct page fetch in this environment, so no Epic documentation page could be opened to confirm UE 5.8 paths. All UE settings in this report are therefore marked unverified against Epic docs for 5.8 and must be checked in the installed engine at `D:\UE\UE_5.8` before use.
- **Spatially Aware Retargeting in UE 5.8.** Documented for UE 5.7 as experimental (Relative IK Op plugin). Whether it ships, is stable, and behaves the same in 5.8 is unverified.
- **Which Blend Space is live.** `gb_hero_locomotion.py` names `EW_BS_Idle_Walk_Run1` as the one the AnimBP uses, but the ABP asset itself could not be opened to confirm.
- **Sword in hand.** The swap script attaches the sword to `weapon_r`, but `CHANGELOG.md` 2026-11-18 still reports it as a flat white bar (C44). No screenshot confirms the current look.
- **Clip lengths, frame counts, and blend times.** These live inside the binary `.uasset` files and could not be read here.
- **The unidentified editor error message** noted in C46 (the log showed only a normal material recompile). Its exact text is still needed.

## 6. Sources

Local (read through Serve-AI, `D:\AI` only):
- `Game/CLAUDE.md`, `Game/Docs/OpenChecks.md` (C43–C49, esp. C46), `Game/GAME_NOTES.md`, `Game/CHANGELOG.md` (2026-11-17/18 hero entries), `Game/NAGARA_Claude_Code_Project_Brief.md` §6.2
- `Game/Nagara/Tools/Python/hero_retarget.py`, `hero_retarget_anims.py`, `hero_fix_rootmotion.py`, `hero_rootmotion_check.py`, `hero_lock_root.py`, `hero_player_swap.py`, `hero_retarget_player.py`, `gb_hero_humanize.py`, `gb_hero_locomotion.py`, `hero_showcase.py`, `update_sword_combo.py`
- Skills: `nagara-hero-animation`, `character-mapping-blender-unreal`, `game-feel-and-player-movement`, `combat-feel-and-encounter-design`, `physics-simulation` (context), `blender-to-ue5-pipeline`, `humanoid-character-builder`

Internet / forums (searched 2026-11-18):
- Retarget pose mismatch as the commonest cause of twisted arms; fix in the IK Retargeter before export; foot sliding, hand contacts, and fingers need cleanup after batch retarget — https://medium.com/@lynxbyte_games/remake-without-the-pain-how-we-move-old-animations-to-a-new-rig-in-ue5-e25a4722ea71
- UE 5.8 animation pitfalls: fix T-pose/twisted limbs in the IK Rig and Retargeter with Auto Retarget Chains and Auto Align; retarget root is the pelvis; chains checked by hand for fingers and spine count — https://github.com/officialveron9-dotcom/claude-gamedev-skills/blob/HEAD/plugins/unreal-engine/skills/ue5-animation-characters/SKILL.md
- Retargeting transfers only bone rotations and relative distances; a mesh with bigger biceps can have its arms intersect its chest; fix by adjusting the Retarget Pose, tuning Retarget IK settings, or using Spatially Aware Retargeting (UE 5.7+, experimental plugin, physics colliders push IK goals away from the body) — https://www.unamedia.com/ue5-mixamo/docs/improve-retargeting-results/
- Spatially Aware Retargeting reduces self-collision between characters of different proportions; new options for Crotch Height and Floor Constraint — https://www.unrealengine.com/news/unreal-engine-5-7-is-now-available and https://www.cgchannel.com/2025/11/unreal-engine-5-7-five-key-features-for-cg-artists/
- Weapon retargeting: hand positions drift from the source; check Translation Mode, use RBF Interpolate or Static Offset on arm chains, and use the Hand IK Retargeting node in the AnimBP — https://forums.unrealengine.com/t/retargeting-ue4-weapon-animations-to-metahumans-accurately/2764682
- Control Rig cleanup: Bake to Control Rig in Sequencer, edit controls (fix foot position or hand penetration), bake back to an Animation Sequence; bake additive layers into one animation — https://yelzkizi.org/retarget-any-animation-in-unreal-engine/
- Two-handed weapon hold: use IK so the off hand stays attached to the weapon; Control Rig works with FK and IK — https://forums.unrealengine.com/t/how-do-i-get-a-character-to-hold-a-two-handed-weapon/2590111 and https://forums.unrealengine.com/t/how-do-i-edit-a-rig-after-it-has-an-animation-in-ue5/755069
- Root motion: by default only Animation Montages accept root motion; Force Root Lock (Enable Root Motion off) locks the mesh in place; root-motion Z must live on the root bone — https://forums.unrealengine.com/t/how-to-use-root-motion-animations-properly-with-player-movable-character/2691722
- Attack structure (anticipation, hit frames, cooldown) and cancelling per section; God of War / DmC / Ninja Gaiden comparison — https://doczz.net/doc/2849888/hack--n-slash-combat-design-how-complexity-is-build-up
- Jonathan Cooper, Game Anim: the 12 principles (anticipation, follow-through and overlapping action, timing, exaggeration) plus the 5 game-animation fundamentals (feel, fluidity, readability, context, elegance); player anticipation must be near-zero, so put the weight in follow-through and let the player regain control before the animation ends — https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games
- Combat feel (hitstop, telegraphs, i-frames, cancel windows) and movement feel (root motion per action, blend times) from the project's own `combat-feel-and-encounter-design` and `game-feel-and-player-movement` skills.

## 7. Recommended next step (for the user to approve)

Approve Fix 5 (visual QA watch pass in `Lvl_HeroShowcase` and in the game) plus Fix 1 (one hand-keyed sword attack, Light 1, as a pilot) first. If Light 1 reads as a real greatsword swing in the arena screenshot, approve the rest of Fix 1, then Fix 2, then Fix 3, then Fix 4. Do not approve all fixes at once — each one changes what the next one has to match.
