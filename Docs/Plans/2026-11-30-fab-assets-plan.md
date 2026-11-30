# Plan: using the Fab packs and plugins the owner added (2026-11-30, PROPOSED)

**Owner, 2026-11-30:** "I have added so many plugins, tools and assets, VFX and everything; use those and improve the game … first study everything and make a proper plan for how you will use each item."

**How this was studied:** every item in the project was read from disk. The plugins' `.uplugin` files and docs were read, and each content pack was inventoried in Unreal (`Tools/Python/fab_inventory.py`; report in `Nagara/Saved/FabInventory/inventory.txt`). The build compiles with all 7 new plugins (2026-11-30).

**Rules for all of it:**
- **Colours:** the game's palette wins. Emerald is for the hero and the Astras, red for enemies, gold for loot and reward. Effects get tinted to fit (many packs are blue or purple).
- **Frame rate:** the game is capped at 30 fps on a 4 GB laptop GPU, so each effect is checked for cost before it stays.
- **Reversible:** each use comes with a setting to switch it off where that makes sense.
- **Story:** no real deities, and pack demo characters are not used.

## 1. Combat feel (first: biggest gain, low risk)

| # | Item (in the project) | What it has | How it will be used |
|---|---|---|---|
| 1 | **Knife_light** (slash particles) | `NE_attack01-05`, `SM_slash` | A slash arc on each sword swing, picked per combo step: light, heavy, finisher. Spawned along the blade path at the hit window we already compute. Tinted steel or gold, emerald on Astra-charged blows |
| 2 | **Modular Weapon Trails Lite** (plugin) | `ANS_WeaponTrailLite`, trail material | A blade trail during attack montages, found automatically from the sword. Faint for light attacks, strong for heavy and executions. Replaces or joins the HUD/trails "step 2" that was waiting for approval |
| 3 | **Vefects** impact frames | `NS_Impact_Frame_*` (anime-style hit flashes), lightning | One-frame impact flashes on executions, perfect blocks and heavy staggers only (rare means special). Off under Settings > reduced flashes |
| 4 | **JTW Root Motion Source Plus** (plugin) | dash, knockback, attack warping toward a target | Attack magnetism: within reach, a swing lunges to striking distance and turns to face the target on the impact frame. Enemy knockback curves. Later the dodge. Checked with CombatCheck |

## 2. Astras (each cast gets its own effect)

| # | Astra | Items | Use |
|---|---|---|---|
| 5 | **Divine Bastion** | **StylizedBarrierShader** `BP_Barrier` | Its dome shader on our barrier (emerald) |
| 6 | **Vajra Storm** | **_SplineVFX** `NS_Spline_ElectricLightning`, Vefects lightning, GoodSky lightning flash | Bolts from sky to targets along splines; a sky flash while the storm runs |
| 7 | **Serpent's Reach** | **ArrowTrail** `NS_ArrowTrail_Magic`/`Holy`, **Free_Magic** slash | A trail on the crescent and a magic slash at release |
| 8 | **Vajra Breaker** | **Free_Magic** `Area`/`Hit`, Vefects impact frame | A ground burst at impact |
| 9 | All casts | **Free_Magic** `Circle1/2`, `Aura` | A casting circle under the feet during the wind-up (emerald) |

## 3. Loot (the "Diablo moment")

| # | Item | Use |
|---|---|---|
| 10 | **Imortal_Loot_Drop_VFX** `NS_Loot_Drop`, `_2`, `_3`, `NS_Imortal_Loot_Drop` | Drop bursts per tier, the "Immortal" one for legendaries, on top of our tier beams |
| 11 | **DrapEffet** `NE_drop_effects01-07` and **armour models** (helmet, boots, cuirass, leg armour) | Pickup and land effects. The armour meshes become the dropped gear models (a helmet drop looks like a helmet) |
| 12 | **Niagara UI Renderer** (plugin) | Sparkles on legendary and set rows in the gear screen and on the "A LEGENDARY FELL" banner |

## 4. World look: textures, sky, light (the owner's first point)

| # | Item | Use |
|---|---|---|
| 13 | **Texture to PBR** (plugin) | Generates roughness, normal and AO for POI and prop textures that only have colour (temple, keep, props). Checked in shots |
| 14 | **GoodSkyV3** | Try it as world 1's sky (sun, moon, stars, storm), compared with today's light, with a switch like `-NagaraOldLight`. Keep it only if it looks better and holds 30 fps |
| 15 | **FogArea** | Local fog volumes: temple interior haze, forest hollows, the keep at dusk |
| 16 | **Advanced_Auto_Material** (1.2 GB) | Compare with our ground material. Its grass, rock and flower meshes (`SM_rock_moss_set`, `SM_flower_heliophila`) may join the scatter where they fit the style |
| 17 | **UltimateBridgeCreator** (materials only) | Plank, rope and metal materials for bridges over rivers and ravines |
| 18 | **GroundFire01** (2.5 GB, animated volume fire) | Test once on a temple brazier. **Likely too heavy** for a 4 GB GPU; dropped if it costs frames |

## 5. Animation and tools

| # | Item | Use |
|---|---|---|
| 19 | **Free_Interaction_Animation** (Manny: doors, levers) | Retarget to the hero for shrine levers and temple doors |
| 20 | **Blender Live Link** (plugin) | Faster Blender-to-Unreal round trips for the hero's rig and the POI models |
| 21 | **AnimGen Example** (plugin content; AnimGen itself is in the engine) | Study after the mocap work (owner: "later") |
| 22 | **MotionLLM Assistant** (plugin) | **Blocked; the owner decides.** Its default backend is a cloud service with an account and paid generation credits (against the project's no-paid-or-online-services rule). The local backend needs the Kimodo model and about 8 GB of GPU memory (this laptop has 4 GB) |
| — | Markerless mocap (Fab, not installed yet) | Waiting for the owner's install. The free, local way to get real human motion for walk, block and casts |

## Not used (and why)

- **FogOfWar:** a top-down fog-of-war system with pistol animations, which doesn't fit a third-person action game.
- **SliderX:** UI sliders; maybe later for the settings screen.
- **UnpackBlueprints:** an editor helper, not needed.
- **Vefects "Vexa" character animations:** a different skeleton.
- **Free_Magic and FogOfWar Mannequin clips:** copies of clips we already have.

## Owner decisions needed

1. **Git:** the packs add about 6.8 GB. Proposal: commit only the assets we use (moved or referenced), and keep unused packs and demo maps out of git (`.gitignore`), or delete them after use.
2. **MotionLLM Assistant:** sign up for the cloud credits (an exception to the rule), or leave it unused.
3. **Order:** proposed 1 → 2 → 3 → 4 → 5, one row at a time. Each row gets one check (the relevant clip or check stage, once) plus a shot or video for the owner. Full test suites run only at milestones (owner, 2026-11-30).
