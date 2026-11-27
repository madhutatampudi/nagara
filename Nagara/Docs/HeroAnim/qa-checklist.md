# Fix 5 — Visual QA watch pass checklist

Hero: Eternal Warrior, Unreal Engine 5.8, Nagara. Watch every clip in game lighting
(`Lvl_HeroShowcase` and the combat arena `Lvl_CombatArena`), close-up screenshots,
one verdict per clip. Do not start Fixes 1–4 for a clip until its row is filled in.

Screenshot naming: `heroqa_<clip>_<view>.png` where view is `front`, `close`, or `back`.
Save to `Nagara/Saved/Screenshots/2026-11-18-heroqa/`. Use `hero_qa_shots.py` for the
showcase shots, or `HighResShot 1600x900` by hand in the editor.

Verdict codes: GOOD = keep as is. FIX = hand-key / retarget cleanup needed, note what.
MISSING = no clip exists. NOT_WATCHED = leave blank until watched.

## Locomotion (16 clips — walk/jog, 8 directions each)

| Clip | What to watch | Verdict | Screenshot | Notes |
|---|---|---|---|---|
| EW_MM_Idle | Breathing, weight shift, hands, shoulders, sword held low, head life; hand clipping at rest | | heroqa_EW_MM_Idle_front / _close | |
| EW_MF_Unarmed_Walk_Fwd | Feet planted, no slide, arms swing, hand clipping | | heroqa_EW_MF_Unarmed_Walk_Fwd_front | |
| EW_MF_Unarmed_Walk_FwdLeft | Same, diagonal | | heroqa_EW_MF_Unarmed_Walk_FwdLeft_front | |
| EW_MF_Unarmed_Walk_FwdRight | Same, diagonal | | heroqa_EW_MF_Unarmed_Walk_FwdRight_front | |
| EW_MF_Unarmed_Walk_Bwd | Same, backwards | | heroqa_EW_MF_Unarmed_Walk_Bwd_front | |
| EW_MF_Unarmed_Walk_BwdLeft | Same, diagonal | | heroqa_EW_MF_Unarmed_Walk_BwdLeft_front | |
| EW_MF_Unarmed_Walk_BwdRight | Same, diagonal | | heroqa_EW_MF_Unarmed_Walk_BwdRight_front | |
| EW_MF_Unarmed_Walk_Left | Same, strafe | | heroqa_EW_MF_Unarmed_Walk_Left_front | |
| EW_MF_Unarmed_Walk_Right | Same, strafe | | heroqa_EW_MF_Unarmed_Walk_Right_front | |
| EW_MF_Unarmed_Jog_Fwd | Feet planted at 600 cm/s, stride, arm pump | | heroqa_EW_MF_Unarmed_Jog_Fwd_front | |
| EW_MF_Unarmed_Jog_FwdLeft | Same, diagonal | | heroqa_EW_MF_Unarmed_Jog_FwdLeft_front | |
| EW_MF_Unarmed_Jog_FwdRight | Same, diagonal | | heroqa_EW_MF_Unarmed_Jog_FwdRight_front | |
| EW_MF_Unarmed_Jog_Bwd | Same, backwards | | heroqa_EW_MF_Unarmed_Jog_Bwd_front | |
| EW_MF_Unarmed_Jog_BwdLeft | Same, diagonal | | heroqa_EW_MF_Unarmed_Jog_BwdLeft_front | |
| EW_MF_Unarmed_Jog_BwdRight | Same, diagonal | | heroqa_EW_MF_Unarmed_Jog_BwdRight_front | |
| EW_MF_Unarmed_Jog_Left | Same, strafe | | heroqa_EW_MF_Unarmed_Jog_Left_front | |
| EW_MF_Unarmed_Jog_Right | Same, strafe | | heroqa_EW_MF_Unarmed_Jog_Right_front | |
| Sprint at 700 cm/s (jog sped up) | Does it read as a run, or a fast jog? Stride, lean, arm pump | | heroqa_sprint_front | No run clip exists — see Fix 1 notes |

## Jumps, dash, deaths

| Clip | What to watch | Verdict | Screenshot | Notes |
|---|---|---|---|---|
| EW_MM_Jump | Take-off, tucked apex, no float | | heroqa_EW_MM_Jump_front | |
| EW_MM_Land | Squash on landing, feet planted, dust/sound timing | | heroqa_EW_MM_Land_front | |
| EW_MM_Fall_Loop | Falling pose, no T-pose | | heroqa_EW_MM_Fall_Loop_front | |
| EW_MM_WallJump | Wall contact, push-off read | | heroqa_EW_MM_WallJump_front | |
| EW_MM_Dash | Distance covered vs capsule, i-frame read, root-motion vs code drive | | heroqa_EW_MM_Dash_front | |
| EW_MM_Death_Front_01 | Body settles without clipping the floor | | heroqa_EW_MM_Death_Front_01_front | Only death wired |
| EW_MM_Death_Front_02 | Same | | heroqa_EW_MM_Death_Front_02_front | Not wired |
| EW_MM_Death_Front_03 | Same | | heroqa_EW_MM_Death_Front_03_front | Not wired |
| EW_MM_Death_Back_01 | Same | | heroqa_EW_MM_Death_Back_01_front | Not wired |
| EW_MM_Death_Left_01 | Same | | heroqa_EW_MM_Death_Left_01_front | Not wired |
| EW_MM_Death_Right_01 | Same | | heroqa_EW_MM_Death_Right_01_front | Not wired |

## Attacks — current punch clips (watch before replacing)

| Clip | What to watch | Verdict | Screenshot | Notes |
|---|---|---|---|---|
| EW_MM_Attack_01 | Punch pose, hand on (missing) grip, sword arc — or lack of it | | heroqa_EW_MM_Attack_01_close | To be replaced by EW_MM_Sword_Light01 |
| EW_MM_Attack_02 | Same, second swing | | heroqa_EW_MM_Attack_02_close | To be replaced by EW_MM_Sword_Light02 |
| EW_MM_Attack_03 | Same, third swing; also the Astra placeholder | | heroqa_EW_MM_Attack_03_close | To be replaced by EW_MM_Sword_Heavy |
| EW_MM_ChargedAttack | Punch wind-up, no charge tell | | heroqa_EW_MM_ChargedAttack_close | To be replaced by EW_MM_Sword_Charged |
| EW_AM_ComboAttack (montage) | Sections Melee01/02/03 play in order, hit lands on the swing frame | | heroqa_combo_close | |
| EW_AM_ChargedAttack (montage) | Charge loop, then Attack section | | heroqa_charged_close | |

## Hit reactions

| Clip | What to watch | Verdict | Screenshot | Notes |
|---|---|---|---|---|
| EW_MM_HitReact_Front_Lgt_01 | Readable at combat distance, or a twitch? Hand clipping? | | heroqa_EW_MM_HitReact_Front_Lgt_01_close | Wired |
| EW_MM_HitReact_Front_Lgt_02 | Same | | heroqa_EW_MM_HitReact_Front_Lgt_02_close | Wired |
| EW_MM_HitReact_Front_Lgt_03 | Same | | heroqa_EW_MM_HitReact_Front_Lgt_03_close | Wired |
| EW_MM_HitReact_Front_Lgt_04 | Same | | heroqa_EW_MM_HitReact_Front_Lgt_04_close | Wired |
| EW_MM_HitReact_Front_Med_01 | Same | | heroqa_EW_MM_HitReact_Front_Med_01_close | Exists, NOT wired |
| EW_MM_HitReact_Front_Med_02 | Same | | heroqa_EW_MM_HitReact_Front_Med_02_close | Exists, NOT wired |
| EW_MM_HitReact_Front_Hvy_01 | Stagger/knockback read, or a light flinch? | | heroqa_EW_MM_HitReact_Front_Hvy_01_close | Wired |
| EW_MM_HitReact_Back_Med_01 | Same, from behind | | heroqa_EW_MM_HitReact_Back_Med_01_close | Exists, NOT wired |
| HitReact Back Lgt/Hvy, Left, Right | — | MISSING | — | No clips exist; hits from these directions play a front reaction or nothing |

## Missing verbs (confirm missing, then author in Fix 2)

| Clip | What to watch | Verdict | Screenshot | Notes |
|---|---|---|---|---|
| Block raise / hold | — | MISSING | — | No EW_*Block* asset exists |
| Block hit | — | MISSING | — | |
| Perfect block | — | MISSING | — | |
| Guard break | — | MISSING | — | |
| Astra Vajra Breaker cast | — | MISSING | — | Currently reuses EW_MM_Attack_03 |
| Astra Serpent's Reach cast | — | MISSING | — | Currently reuses EW_MM_Attack_03 |
| Astra Divine Bastion cast | — | MISSING | — | Currently reuses EW_MM_Attack_03 |
| Astra Vajra Storm cast | — | MISSING | — | Currently reuses EW_MM_Attack_03 |

## Sword in hand (C44 — still reported broken 2026-11-18)

| Check | What to watch | Verdict | Screenshot | Notes |
|---|---|---|---|---|
| Sword on weapon_r in hand | Does it read as a sword, or a flat white bar? Grip, blade along +X, yaw -90 | | heroqa_sword_hand_close | |
| Sword on weapon_back (idle) | Hung on the back, no floating, no back-band clash | | heroqa_sword_back_back | weapon_back socket — confirm it exists in editor |

## Hand clipping — the owner-reported fault (F3)

Watch specifically at: idle rest, Light 1–3 swings, Heavy swing, hit reactions, block raise.
For each clip where a hand enters the torso, note: which hand, which frame/pose, which
body part it enters. Do not guess the cause from the screenshot alone — the cause ranking
(retarget pose, then chains, then Spatially Aware Retargeting) is in IMPLEMENTATION.md Fix 3.

## Sign-off

- All 45 existing clips watched: yes / no (count: ___ / 45)
- Hand clipping confirmed in clips: ___
- Clips marked FIX: ___
- Clips marked GOOD: ___
- Date and who watched: ___
