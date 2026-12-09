# 08. Generation order, credit budget, per-asset checklist and tracking

**Status:** PROPOSED plan.

**Credit numbers are estimates and must be checked on day 1** (01 §5). Meshy's costs per action, plan allowances and limits could not be checked: this was an offline task, with no online services. Every cost below is written as **attempts × unit cost**, so the owner can recompute once the real numbers are known.

## 1. Credit model (VERIFY every unit on day 1)

| Unit | Symbol | Assumed | What it is |
|---|---|---|---|
| A generation attempt (preview geometry, untextured) | G | 20 | text-to-3D preview or image-to-3D attempt |
| Texture the chosen attempt | X | 10 | PBR texturing / refine |
| Remesh | R | 5 | to the target polycount |
| Retexture an existing mesh (variant) | RT | 10 | elite, damaged and colour variants |
| Auto-rig (humanoids) | RG | 5 | free on some plans |

- **Per asset:** `attempts × G + X + R` (+ RG for rigged characters).
- **Saving rule:** make **untextured previews** until the shape is right; texture **only the winner**. Never texture a rejected shape.

### Estimated totals by group (using the assumed units)

| Group (priority) | Meshy attempts (est.) | Textured winners | Credits (est.) |
|---|---|---|---|
| Hero base + greatsword (P1) | 6.5 | 2 | ~160 |
| Boss body + Meshy pieces (P1) | 15 | 6 | ~390 |
| Boss hall props (P1) | 14 | 7 | ~385 |
| World 1 enemies + weapons (P1) | 24.5 | 12 (+1 RT) | ~680 |
| Pell (P1) | 4.5 | 2 | ~120 |
| Items, relics, chests, pickups (P1) | 26 | 16 | ~760 |
| World props (P1) | 32 | 19 | ~925 |
| **P1 total** | **~123** | **~64** | **~3,400** |
| P2 (about 85 Meshy assets × about 2 attempts) | ~170 | ~85 | ~4,700 |
| P3 (about 9 Meshy assets) | ~20 | ~9 | ~600 |
| **Everything** | | | **~8,700** |

**Owner decision M1: budget.** If the plan gives about 1,000 credits a month (VERIFY), P1 alone takes 3-4 months of credits. Options:
- **(a)** a bigger plan for one month for the P1 push;
- **(b)** P1 boss, hall and enemies only in month 1 (about 1,600), the rest in month 2;
- **(c)** fewer Meshy props: keep the Blender stand-ins for low-visibility props (barrels, banners, pickups) and save about 900.

**Recommendation: (b) plus (c).** The boss fight is the slice's peak; spend there first.

### Expected retries
- Hero and boss: **3-6** attempts. Faithfulness to an approved look is hard.
- Named enemies and NPCs: **2-4**.
- Weapons and story props: **1-3**.
- Simple props and pickups: **1-2**.
- Add **20%** contingency for rig failures that force a regeneration (long limbs, cloth touching legs).

---

## 2. Generation order (P1 first)

**Wave 0: calibration, day 1 (about 120 credits).** Generate three cheap assets to learn the real costs, texture quality, multi-view support and the UE pipeline before spending on the boss:
1. SM_Item_HealthPotion (text-to-3D);
2. SM_Boss_Mask (image-to-3D from the crop of the owner's inset);
3. SK_Enemy_Looter (image-to-3D multi-view + auto-rig + retarget to Manny: **the rig test**).

Record the real unit costs in section 1, then re-run the totals.

**Wave 1: the boss (the slice's peak).**
1. SK_Boss_GraveClawScuttler;
2. SM_Boss_Claw_R;
3. SM_Boss_SpikedBall;
4. SM_Boss_FungusCluster_A/B/C;
5. Blender: Mask_Cracked, VowRope, ChainLink, Twigs.

Rig the body and test it in the hall **before** wave 2.

**Wave 2: the boss hall.**
1. SM_Hall_OwingSeat, MaskRelief (+ _Empty), ChainAnchor, Bones_A-C, HearingTable, HearingRecord, BackDoorBar;
2. the decals ×5 (image editor).

**Wave 3: the world 1 enemies.**
1. SK_Enemy_Raider (+ Elite RT, Pauldron, Cleaver);
2. SK_Enemy_ShieldRaider (if E1) + CartDoorShield + ShortAxe;
3. SM_Wpn_PryBar;
4. SK_Enemy_HuskArcher + RootBow + RootArrow;
5. SK_Enemy_Thornback (if E4; custom rig in Blender).

**Wave 4: the camp (S1 = yes, 2026-12-09).** The hero is kept for the slice (H1), so this wave is the camp instead.
1. SK_NPC_Haddu, SK_NPC_Nesh, SK_NPC_OldTamo, SK_NPC_Torvan, SK_NPC_Maren, SK_NPC_Ysa (each image-to-3D + head close-up, auto-rig, retarget to Manny);
2. SM_Camp_Forge, SM_Camp_CookPot, SM_Camp_Tent, SM_Camp_GardenBed.

**Wave 5: the hill city discoveries and the loop items.**
1. SK_NPC_Pell;
2. SM_City_Memorial_Capped (A/B/C) → Bare;
3. BronzeCaps, BalanceScale, WeightBox, TallyStick, LootSack;
4. SM_Shrine_ForecourtLamp, RelicStand, StoneLamp_Small;
5. SM_Relic_SurveyCord, SM_Relic_RootHook;
6. the 4 consumables, Chest_Common, Chest_Boss, Crate_Company, the 7 pickups.

**Wave 6: the world 1 dressing.**
1. Company Cart (+ Load), Barrel, SalvagePile A/B, Tent, Banner, Sign;
2. SurveyRod, WatchPost, SignalHorn.

**Then P2, in this order:**
1. the world 1 P2 enemies (Hook Hauler, Pot Thrower, Salt Breaker, Factor, Old Thornback);
2. the hero sets A and B, then SM_Wpn_Hero_Greatsword and SK_Hero_EternalWarrior only if the kept hero fails the in-game look check (H1);
3. the camp extras (Pell_Camp, Tamo's pack and staff, Torvan's hammer, Haddu's notebook, fish basket);
4. ~~the world 2 roster~~ DEFERRED 2026-12-09 (owner: world 1 only for now): Ash Sworn, Hush Knife, Moss Reciter, Moss Warden, Reed Lurker and the world 2 boss (E3) wait until world 1 is finished;
5. the maker armours and helms;
6. the legendaries, set jewellery and maker jewellery;
7. the hall P2 props and the ruin one-offs.

**P3 after release.**

---

## 3. Per-asset checklist (copy for each asset)

```
[ ] Concept image matches the bible (silhouette hook, hex colours, no banned symbols, no emerald unless hero or Astra)
[ ] Views cropped: one figure per image, grey background, no labels or insets (01 §5.5)
[ ] Meshy: previews untextured until the shape is right; winner textured; remeshed to target tris
[ ] Blender: real height in cm, feet/bottom at Z=0, forward axis per pipeline, scale applied
[ ] Blender: separate pieces split (mask, rope, lids, cloth); materials named M_<Asset>_<Part>; emissive mask painted where listed
[ ] UE import: correct folder; LODs generated; sockets added and named as in the bible
[ ] Scale check: stand next to the hero (178 cm) in the map; screenshot
[ ] Rig check (characters): idle, run, attack, hit react, death; no clipping at armpits, hands or cloth; weapon in socket
[ ] Texture check in the real map: world 1 fog and torch light, at gameplay distance (8-12 m) and close up; albedo not too bright or dark; no baked light; emissive only where masked
[ ] Hue check: emerald only on hero/Astra/Astra Weave; Rootborn/boss cyan-teal not drifting to emerald (colour picker)
[ ] Performance: map at 30 FPS on the target PC with the asset placed (stat unit); note tris and texture memory
[ ] Logged: tracking table row updated (status, Meshy task ID, credits used); CHANGELOG entry when wired into the game
```

---

## 4. Tracking table

**Mode codes:**
- I3 = image-to-3D, multi-view;
- I1 = image-to-3D, single image;
- T = text-to-3D;
- RT = retexture;
- B = made in Blender (no Meshy);
- D = decal or texture (image editor).

"Att." = expected attempts. "Status": todo / concept / preview / textured / in UE / checked.

| ID | Pri | File | Mode | Att. | Status | Meshy task ID | Credits |
|---|---|---|---|---|---|---|---|
| SK_Hero_EternalWarrior | P2 (H1: kept for slice) | 02 | I3 | 3-5 | todo | | |
| SM_Wpn_Hero_Greatsword | P2 (H1: kept for slice) | 02 | I1 | 2-3 | todo | | |
| SK_Boss_GraveClawScuttler | P1 | 03 | I3 | 4-6 | todo | | |
| SM_Boss_Mask | P1 | 03 | I1 | 1-2 | todo | | |
| SM_Boss_Mask_Cracked | P1 | 03 | B | 0 | todo | | |
| SM_Boss_Claw_R / _L | P1 | 03 | I1 | 2-3 | todo | | |
| SM_Boss_FungusCluster_A/B/C | P1 | 03 | T | 3-5 | todo | | |
| SK_Boss_VowRope + SnapEnds | P1 | 03 | B | 0 | todo | | |
| SM_Boss_SpikedBall | P1 | 03 | T | 1-2 | todo | | |
| SM_Boss_ChainLink | P1 | 03 | B/T | 0-1 | todo | | |
| SM_Boss_Twigs | P1 | 03 | B | 0 | todo | | |
| SM_Hall_OwingSeat | P1 | 03 | I1 | 2-3 | todo | | |
| SM_Hall_HearingTable | P1 | 03 | T | 1-2 | todo | | |
| SM_Hall_HearingRecord | P1 | 03 | T | 1-2 | todo | | |
| SM_Hall_MaskRelief (+ _Empty) | P1 | 03 | I1 | 2-3 | todo | | |
| SM_Hall_ChainAnchor | P1 | 03 | T | 1-2 | todo | | |
| SM_Hall_Bones_A/B/C | P1 | 03 | T | 3-4 | todo | | |
| SM_Hall_BackDoorBar | P1 | 03 | T | 1 | todo | | |
| Decals ×5 (03 §4.13) | P1 | 03 | D | 0 | todo | | |
| SK_Enemy_Raider | P1 | 04 | I3 | 2-4 | todo | | |
| SM_Wpn_Raider_Cleaver | P1 | 04 | T | 1-2 | todo | | |
| SK_Enemy_Raider_Elite | P1 | 04 | RT | 1 | todo | | |
| SM_Raider_Elite_Pauldron | P1 | 04 | T | 1-2 | todo | | |
| SK_Enemy_ShieldRaider | P1 (E1) | 04 | I3 | 2-4 | todo | | |
| SM_Wpn_CartDoorShield | P1 | 04 | T | 1-2 | todo | | |
| SM_Wpn_ShortAxe | P1 | 04 | T | 1 | todo | | |
| SK_Enemy_Looter | P1 | 04 | I3 | 2 | todo | | |
| SM_Wpn_PryBar | P1 | 04 | T | 1 | todo | | |
| SK_Enemy_HuskArcher | P1 | 04 | I3 | 2-4 | todo | | |
| SM_Wpn_RootBow | P1 | 04 | T | 2 | todo | | |
| SM_Wpn_RootArrow | P1 | 04 | T | 1 | todo | | |
| SK_Enemy_Thornback | P1 (E4) | 04 | I3 | 3-5 | todo | | |
| SK_NPC_Pell | P1 | 05 | I3 + head I1 | 3-5 | todo | | |
| SM_Relic_SurveyCord | P1 | 06 | I1 | 2-3 | todo | | |
| SM_Relic_RootHook | P1 | 06 | I1 | 2 | todo | | |
| SM_Item_HealthPotion | P1 | 06 | T | 1-2 | todo | | |
| SM_Item_AstraElixir | P1 | 06 | T | 1-2 | todo | | |
| SM_Item_HerbPouch | P1 | 06 | T | 1-2 | todo | | |
| SM_Item_Ration | P1 | 06 | T | 1-2 | todo | | |
| SM_Chest_Common | P1 | 06 | T | 1-2 | todo | | |
| SM_Chest_Boss | P1 | 06 | I1 | 1-2 | todo | | |
| SM_Crate_Company | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_Health | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_AstraCharge | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_Might | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_Swiftness | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_Ward | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_GoldPile | P1 | 06 | T | 1-2 | todo | | |
| SM_Pickup_GoldCoin | P1 | 06 | T | 1 | todo | | |
| SM_City_Memorial_Capped A/B/C | P1 | 07 | I1 | 3-4 | todo | | |
| SM_City_Memorial_Bare | P1 | 07 | B | 0 | todo | | |
| SM_Prop_BronzeCaps | P1 | 07 | T | 1-2 | todo | | |
| SM_Prop_BalanceScale | P1 | 07 | I1 | 2 | todo | | |
| SM_Prop_WeightBox | P1 | 07 | T | 1 | todo | | |
| SM_Prop_TallyStick | P1 | 07 | T | 1 | todo | | |
| SM_Prop_LootSack | P1 | 07 | T | 1 | todo | | |
| DM_City_LooterMarks | P1 | 07 | D | 0 | todo | | |
| SM_Shrine_ForecourtLamp | P1 | 07 | I1 | 2 | todo | | |
| SM_Prop_RelicStand | P1 | 07 | T | 1-2 | todo | | |
| SM_Prop_StoneLamp_Small | P1 | 07 | T | 1 | todo | | |
| SM_Company_Cart | P1 | 07 | I1 | 2-3 | todo | | |
| SM_Company_CartLoad | P1 | 07 | T | 1-2 | todo | | |
| SM_Company_Barrel | P1 | 07 | T | 1 | todo | | |
| SM_Company_SalvagePile_A/B | P1 | 07 | T | 2-3 | todo | | |
| SM_Company_Tent | P1 | 07 | T | 1-2 | todo | | |
| SM_Company_Banner | P1 | 07 | B/D | 0-1 | todo | | |
| SM_Sign_CompanyBoard | P1 | 07 | T | 1 | todo | | |
| SM_Prop_SurveyRod | P1 | 07 | T | 1 | todo | | |
| SM_Prop_WatchPost | P1 | 07 | T | 1-2 | todo | | |
| SM_Prop_SignalHorn | P1 | 07 | T | 1 | todo | | |
| SK_Armour_WatchCoat | P2 | 02 | I3 | 2-4 | todo | | |
| SM_Helm_WatchBand | P2 | 02 | T | 1-2 | todo | | |
| SK_Armour_LampCoat | P2 | 02 | I3 | 2-4 | todo | | |
| SM_Helm_ReadingCirclet | P2 | 02 | T | 1-2 | todo | | |
| SK_Armour_LevyCoat | P2 | 02 | I3 | 2-3 | todo | | |
| SK_Armour_HaulJack | P2 | 02 | I3 | 2-3 | todo | | |
| SK_Armour_HushWrap | P2 | 02 | I3 | 2-3 | todo | | |
| SK_Armour_BarkMantle | P2 | 02 | I3 | 2-3 | todo | | |
| SM_Helm_BreakerMask | P2 | 02 | I1 | 1-2 | todo | | |
| SM_Helm_MossHood | P2 | 02 | T | 1-2 | todo | | |
| SM_Helm_CrownOfTwigs | P2 | 02 | T | 2-3 | todo | | |
| SM_Wpn_Hero_Scabbard | P2 | 02 | T | 1-2 | todo | | |
| SM_Fit_CourtyardHilt | P2 (9.1) | 02 | T | 1-2 | todo | | |
| SM_Fit_TallyGuard | P2 (9.1) | 02 | T | 1-2 | todo | | |
| SM_Fit_HookPommel | P2 (9.1) | 02 | T | 1-2 | todo | | |
| SM_Fit_ThornheartGrip | P2 (9.1) | 02 | T | 1-2 | todo | | |
| SM_FX_AstraBlade | P2 | 02 | B | 0 | todo | | |
| SM_FX_RuneRing | P2 | 02 | D | 0 | todo | | |
| SM_Hall_ChainHang | P2 | 03 | B/T | 1 | todo | | |
| SM_Hall_BannerTorn | P2 | 03 | B/D | 0-1 | todo | | |
| SM_Hall_StickBasket | P2 | 03 | T | 1 | todo | | |
| SM_Hall_TorchWall | P2 | 03 | T | 1-2 | todo | | |
| SM_Hall_BrazierTall | P2 | 03 | T | 1-2 | todo | | |
| SM_Sanctum_ToolRoll | P2 | 03 | T | 1-2 | todo | | |
| SK_Enemy_HookHauler | P2 | 04 | I3 | 2-3 | todo | | |
| SM_Wpn_CargoHook | P2 | 04 | T | 1 | todo | | |
| SK_Enemy_PotThrower | P2 | 04 | I3 | 2-3 | todo | | |
| SM_Wpn_FirePot | P2 | 04 | T | 1 | todo | | |
| SK_Enemy_SaltBreaker | P2 | 04 | I3 | 3-4 | todo | | |
| SM_Wpn_BreakerGreatsword | P2 | 04 | T | 1-2 | todo | | |
| SK_Enemy_Factor | P2 | 04 | RT | 1 | todo | | |
| SM_Factor_FamilyTokens | P2 | 04 | T | 1 | todo | | |
| SM_Factor_TallyBoard | P2 | 04 | T | 1 | todo | | |
| SK_Enemy_OldThornback | P2 | 04 | I3 | 3-5 | todo | | |
| SK_Enemy_ReedLurker | W2 (later) | 04 | I3 | 3-4 | todo | | |
| SK_Enemy_AshSworn | W2 (later) | 04 | I3 | 2-3 | todo | | |
| SM_Wpn_WoodAxe | W2 (later) | 04 | T | 1 | todo | | |
| SM_Wpn_Torch | W2 (later) | 04 | T | 1 | todo | | |
| SK_Enemy_HushKnife | W2 (later) | 04 | I3 | 2-4 | todo | | |
| SM_Wpn_HookBlade | W2 (later) | 04 | T | 1-2 | todo | | |
| SM_Wpn_ThrowKnife | W2 (later) | 04 | T | 1 | todo | | |
| SK_Enemy_MossReciter | W2 (later) | 04 | I3 | 2-4 | todo | | |
| SM_Wpn_CenserStaff | W2 (later) | 04 | T | 1-2 | todo | | |
| SK_Enemy_MossWarden | W2 (later) | 04 | I3 | 2-3 | todo | | |
| SM_Wpn_CenserFlail | W2 (later) | 04 | T | 1 | todo | | |
| SK_NPC_Pell_Camp | P2 | 05 | RT | 1 | todo | | |
| SK_NPC_Haddu | P1 (S1: camp in slice) | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_Nesh | P1 (S1: camp in slice) | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_OldTamo | P1 (S1: camp in slice) | 05 | I3 + head | 3-4 | todo | | |
| SM_NPC_TamoPack | P2 | 05 | T | 1-2 | todo | | |
| SM_NPC_TamoStaff | P2 | 05 | T | 1 | todo | | |
| SK_NPC_Torvan | P1 (S1: camp in slice) | 05 | I3 + head | 3-4 | todo | | |
| SM_NPC_TorvanHammer | P2 | 05 | T | 1 | todo | | |
| SK_NPC_Maren | P1 (S1: camp in slice) | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_Ysa | P1 (S1: camp in slice) | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_Teju | P2 | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_Survivor_Man | P2 | 05 | I3 | 2 | todo | | |
| SK_NPC_Survivor_Woman | P2 | 05 | I3 | 2 | todo | | |
| SK_NPC_Survivor_Elder | P2 | 05 | I3 | 2 | todo | | |
| SK_NPC_Survivor_Child | P2 | 05 | I3 | 2 | todo | | |
| SK_NPC_Bhim | P2 | 05 | I3 | 2-3 | todo | | |
| SM_Relic_SLOT3 | P2 (VERIFY) | 06 | I1 | 2 | todo | | |
| SM_Relic_SLOT4 | P2 (VERIFY) | 06 | I1 | 2 | todo | | |
| SM_Leg_ExecutionersOath | P2 | 06 | T | 1-2 | todo | | |
| SM_Leg_BreakersWeight | P2 (9.1) | 06 | T | 1-2 | todo | | |
| SM_Leg_AstraWeave | P2 | 06 | T | 1-2 | todo | | |
| SM_Set_LanternToken | P2 | 06 | T | 1 | todo | | |
| SM_Set_PostRing | P2 | 06 | T | 1 | todo | | |
| SM_Set_LampPendant | P2 | 06 | T | 1 | todo | | |
| SM_Set_WickRing | P2 | 06 | T | 1 | todo | | |
| SM_Amulet_RenewalToken | P2 | 06 | T | 1 | todo | | |
| SM_Amulet_TallyChit | P2 | 06 | T | 1 | todo | | |
| SM_Amulet_AshVial | P2 | 06 | T | 1 | todo | | |
| SM_Amulet_SeedLocket | P2 | 06 | T | 1 | todo | | |
| SM_Ring_RouteKnot | P2 | 06 | T | 1 | todo | | |
| SM_Ring_SignetOfWeight | P2 | 06 | T | 1 | todo | | |
| SM_Ring_CountRing | P2 | 06 | T | 1 | todo | | |
| SM_Ring_RootRing | P2 | 06 | T | 1 | todo | | |
| SM_Item_GheeLamp | P2 (VERIFY) | 06 | T | 1 | todo | | |
| SM_Item_WeaponOil | P2 (VERIFY) | 06 | T | 1 | todo | | |
| SM_StashChest | P2 | 06 | T | 1-2 | todo | | |
| SM_Item_Medallion | P2 (VERIFY) | 06 | T | 1 | todo | | |
| SM_City_LatticeScreen | P2 | 07 | I1 | 2 | todo | | |
| SM_City_WaterJar | P2 | 07 | T | 1 | todo | | |
| SM_City_RopeRepair_Set | P2 | 07 | T | 1-2 | todo | | |
| SM_Prop_SurveyStand | P2 | 07 | T | 1 | todo | | |
| SM_Prop_HangingLamp | P2 | 07 | T | 1 | todo | | |
| SM_Company_TallyBoard | P2 | 07 | T | 1 | todo | | |
| SM_Company_PlateRack | P2 | 07 | T | 1-2 | todo | | |
| SM_Sign_KingdomWaymark | P2 | 07 | T | 1 | todo | | |
| SM_Camp_Forge | P1 (S1: camp in slice) | 07 | I1 | 2 | todo | | |
| SM_Camp_CookPot | P1 (S1: camp in slice) | 07 | T | 1 | todo | | |
| SM_Camp_Tent | P1 (S1: camp in slice) | 07 | T | 1 | todo | | |
| SM_Camp_GardenBed | P1 (S1: camp in slice) | 07 | T | 1 | todo | | |
| SM_Prop_HadduNotebook | P2 | 07 | T | 1 | todo | | |
| SM_Prop_FishBasket | P2 | 07 | T | 1 | todo | | |
| SM_Ruin_InlayStele | P2 | 07 | I1 | 2 | todo | | |
| SM_Ruin_BrokenPillar | P2 | 07 | T | 1-2 | todo | | |
| SM_Ruin_FallenCapital | P2 | 07 | T | 1 | todo | | |
| SK_Armour_PatchCoat | P3 | 02 | I3 | 2-3 | todo | | |
| SM_Helm_FerrymanHat | P3 | 02 | T | 1 | todo | | |
| SM_Fit_LedgerWrap | P3 | 02 | T | 1 | todo | | |
| SK_Hero_EternalWarrior_Ultimate | P3 (H2) | 02 | I3 | 3-5 | todo | | |
| SK_Enemy_TollGuard | P3 | 04 | I3 | 2-3 | todo | | |
| SK_NPC_GrandmotherOru | P3 | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_Tav | P3 | 05 | I3 + head | 3-4 | todo | | |
| SK_NPC_Assessor | P3 | 05 | I3 + head | 3-4 | todo | | |
| SM_Amulet_TollToken | P3 | 06 | T | 1 | todo | | |
| SM_Ring_KinRing | P3 | 06 | T | 1 | todo | | |
| SM_Camp_RollBoard | P3 | 07 | T | 1 | todo | | |

**Row counts (the same as each file's ID list):**

| | P1 | P2 | W2 (later) | P3 | Total |
|---|---|---|---|---|---|
| 02 | 0 | 20 | 0 | 4 | 24 |
| 03 | 17 | 6 | 0 | 0 | 23 |
| 04 | 13 | 10 | 11 | 1 | 35 |
| 05 | 7 | 10 | 0 | 3 | 20 |
| 06 | 16 | 21 | 0 | 2 | 39 |
| 07 | 25 | 13 | 0 | 1 | 39 |
| **All** | **78** | **80** | **11** | **11** | **180** |

W2 (later) = the world 2 enemies and their weapons, deferred 2026-12-09 (owner: "lets just build the world 1, lets worry about the rest of the worlds later"). The world 2 boss (E3) has no rows yet; its design pass waits too.

About 15 of these rows are Blender, decal or retexture work, not new Meshy generations.

## 5. Owner decisions collected from all files

**Owner answer, 2026-12-09:** "keep current hero, camp yes, choose best for the rest". So H1 = keep (hero and greatsword moved to P2), S1 = yes (6 camp NPCs and 4 camp props moved to P1), and every other row below takes its recommendation. Recorded in `Docs/Decisions.md` (2026-12-09, Meshy asset bible). Counts after the move: P1 78, P2 91, P3 11.

**P1 credits after the answers (estimate, VERIFY on day 1):** about 3,400 - 160 (hero) + 700 (camp) = **about 3,950**. With M1 (c) (Blender stand-ins kept for low-visibility props, about -900): **about 3,050**. Month 1: wave 0 calibration, then boss, hall and world 1 enemies (about 1,700). Month 2: camp NPCs and props, items, relics, the rest of the world props.

| # | Decision | Recommendation |
|---|---|---|
| H1 | Regenerate the hero in Meshy Pro now, or keep the current model for the slice | keep it for the slice; regenerate in P2 unless the in-game look fails the checklist |
| H2 | Ultimate form (adds a helm) | after release |
| 9.1 | Weapon loot = sword fittings (existing open decision) | approve; it keeps the canon blade |
| B1 | The Salt Company stamp design | a balance scale over one tally stroke |
| B2 | Boss height, 225 cm upright | approve, then check against the hall doors |
| B3 | The boss source: crop the owner's picture (A) or a new clean sheet (B) | A first |
| E1 | Shield Raider (NEW) | add it: it teaches the guard break before the Breaker |
| E2 | Hush Knife moved to world 2 | yes (release scope) |
| E3 | The world 2 boss | DEFERRED 2026-12-09 with all of world 2 |
| E4 | Thornback in the world 1 slice | yes, if the slice has the "first Rootborn" beat |
| 6.1 | Rootborn glow colour (existing) | cyan-teal `#3FE0D0`, matching the boss fungus |
| S1 | Is the camp in the world 1 slice | if yes, 6 camp NPCs + 4 props move to P1 (about +700 credits) |
| S2 | Approve the NPC looks after checking the characters doc | |
| I1-I4 | Which 3 legendaries; relics R3-R4; ghee lamp, oil and medallion uses; the Root-Hook as the boss reward | the built three; match the items doc §6; check the code; yes |
| M1 | Credit budget | spread P1 over 2 months and keep the Blender stand-ins for low-visibility props |
