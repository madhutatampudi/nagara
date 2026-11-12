# Graph Report - Game  (2026-11-12)

## Corpus Check
- 148 files · ~51,563 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 793 file(s) not represented in the graph (top: .uasset 776, .umap 6, .ini 5)

## Summary
- 2273 nodes · 3787 edges · 141 communities (96 shown, 45 thin omitted)
- Extraction: 90% EXTRACTED · 10% INFERRED · 0% AMBIGUOUS · INFERRED: 374 edges (avg confidence: 0.84)
- Token cost: 708,921 input · 0 output

## Community Hubs (Navigation)
- Player Combat Component API
- Template Combat Character State
- Boulder Spawner and Soft Platforms
- Template Damageable Props
- Python Editor Setup Scripts
- Eternal Warrior Character Sheet
- Montage Attack Notifies
- Template Enemy Spawner
- Template Combat Enemy State
- Nagara Hero Character Properties
- Enemy StateTree Tasks
- Forest Raider Enemy State
- StateTree Instance Data
- Combat Check Runner State
- Hit Application and Facing
- Physics Props and Boulders
- Platforming Character State
- Template Combat Controller
- SideScrolling Character State
- Pressure Plate Puzzle
- Ragdoll Dummy
- Template Enemy Damage Path
- SideScrolling StateTree Utility
- Physics Object Budget Component
- SideScrolling Player Controller
- Platforming Player Controller
- Breakable Wall Destruction
- AI Controllers
- Hinged Physics Door
- Astra Screenshot Evidence
- Gate Activation
- Physics Benchmark State
- Lava Floor and Actors
- Combo Data Asset
- Character Compendium Sheet 3
- Astra Burst Effect
- Attack Step and Combo Rules
- Prototype HUD and Changelog
- Enemy AI Lock and Hits
- Danger EQS Context
- Character Roster Sheet 1
- Nagara Player Controller
- Wind Zone
- Character Compendium Sheet 2
- Finisher Screenshot Evidence
- Physics Budget Rules
- SideScrolling Game Mode
- SideScrolling Camera Manager
- Combat Activation Volume
- Physics Budget Subsystem
- Defence Rules Block Dodge
- Combat StateTree Utility Impl
- SideScrolling NPC
- SideScrolling Moving Platform
- Template Game Modes
- Combat Automation Tests
- PC-First Decision Log
- Combat Check Stage Enum
- Hit Results and Outcomes
- Finalized Core Decisions
- Combat Checkpoint Volume
- Game Vision and Core Loop
- Physics Automation Tests
- Physics Stats Struct
- Pushable Block
- Movement Automation Tests
- SideScrolling Jump Pad
- Hero Components
- Hit Data Struct
- Movement Tuning and Sprint
- Benchmark Stage Stats
- SideScrolling Pickup
- VFX and Collectibles Art
- Player EQS Context
- Platforming Character Components
- Phase 2 Physics Arena Docs
- Life Bar Widgets
- Combat Target Interface
- Build Targets
- Project Brief and Phase Gates
- Benchmark Check Rows
- Ragdoll and Debris Tracking
- Hero Astra Art Concepts
- Forest Biome and Enemies Art
- Physics Console Commands
- StateTree Conditions
- Combat Component Dependencies
- Combat State Enum
- Template Combat Game Mode
- Astra and Combat Design Docs
- SideScrolling Interactables
- Template Combat Character Components
- Level Biomes Art
- Asset Showcase Overview
- Template Enemy Header
- Art Direction and Roster
- Weapons Art
- Defence State Struct
- Phase 3 Tuning Notes
- Physics Policy and Poise
- NPC Characters Art
- Get Player StateTree Task
- Combat Check Result Rows
- Default Sword Combo
- Template Character Lifecycle
- SideScrolling Character Header
- Phase 3 Changelog
- Combat Check Header
- Attack Input Enum

## God Nodes (most connected - your core abstractions)
1. `UNagaraCombatComponent` - 160 edges
2. `ACombatCharacter` - 98 edges
3. `ANagaraCharacter` - 88 edges
4. `ANagaraEnemy` - 65 edges
5. `ACombatEnemy` - 64 edges
6. `APlatformingCharacter` - 53 edges
7. `ANagaraCombatCheck` - 47 edges
8. `ASideScrollingCharacter` - 47 edges
9. `ANagaraPhysicsBenchmark` - 36 edges
10. `UNagaraPhysicsSubsystem` - 35 edges

## Surprising Connections (you probably didn't know these)
- `Three Simulation Levels (full / simplified / static)` --semantically_similar_to--> `UNagaraPhysicsSubsystem`  [INFERRED] [semantically similar]
  NAGARA_Claude_Code_Project_Brief.md → Nagara/Source/Nagara/Physics/NagaraPhysicsSubsystem.h
- `UNagaraCombatComponent` --implements--> `Combo Chaining / Input Buffer`  [INFERRED]
  Nagara/Source/Nagara/Combat/NagaraCombatComponent.h → CHANGELOG.md
- `UNagaraPhysicsSubsystem` --implements--> `Physics Performance Controls (budget, activation, caps)`  [INFERRED]
  Nagara/Source/Nagara/Physics/NagaraPhysicsSubsystem.h → NAGARA_Claude_Code_Project_Brief.md
- `UNagaraCombatComponent` --implements--> `Dodge with I-frames (0.28 s burst)`  [EXTRACTED]
  Nagara/Source/Nagara/Combat/NagaraCombatComponent.h → CHANGELOG.md
- `UNagaraCombatComponent` --implements--> `Hit-stop (0.06 s to 0.04 s)`  [EXTRACTED]
  Nagara/Source/Nagara/Combat/NagaraCombatComponent.h → CHANGELOG.md

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Phase 3 combat system classes working together** — nagara_source_nagara_combat_nagaracombatcomponent_unagaracombatcomponent, nagara_source_nagara_combat_nagaracombodata_unagaracombodata, nagara_source_nagara_combat_nagaracombattypes_nagaracombattypes, nagara_source_nagara_combat_nagaracombattarget_inagaracombattarget, nagara_source_nagara_combat_nagaraenemy_anagaraenemy, nagara_source_nagara_nagaracharacter_anagaracharacter [EXTRACTED 1.00]
- **PC-first, port-aware platform strategy** — docs_decisions_pc_first_mobile_later, docs_decisions_lumen_nanite_port_aware, docs_decisions_port_aware_rules, docs_artdirection_production_rules, changelog_direction_change_pc_first [EXTRACTED 1.00]
- **Prototype enemy roster and candidate concept designs** — nagara_claude_code_project_brief_forest_raider, nagara_claude_code_project_brief_temple_guardian, nagara_claude_code_project_brief_spirit_hunter, nagara_claude_code_project_brief_ancient_guardian, docs_artdirection_guardian, docs_artdirection_shadow_warrior, docs_artdirection_forest_beast [INFERRED 0.85]
- **Astra Power System (blade, shard, energy, transformation)** — docs_concept_nagara_asset_showcase_astra_blade, docs_concept_nagara_asset_showcase_astra_shard, docs_concept_nagara_asset_showcase_vfx_astra_energy, docs_concept_nagara_asset_showcase_divine_transformation [INFERRED 0.75]
- **Hero Character Sheet** — docs_concept_nagara_asset_showcase_protagonist, docs_concept_nagara_asset_showcase_character_turnaround, docs_concept_nagara_asset_showcase_protagonist_portrait, docs_concept_nagara_asset_showcase_divine_transformation [EXTRACTED 1.00]
- **Level Building Kit** — docs_concept_nagara_asset_showcase_modular_assets, docs_concept_nagara_asset_showcase_nature_world_props, docs_concept_nagara_asset_showcase_materials_textures, docs_concept_nagara_asset_showcase_procedural_environments [INFERRED 0.75]
- **Staff-wielding casters** — docs_concept_nagara_character_compendium_2_sage, docs_concept_nagara_character_compendium_2_priestess, docs_concept_nagara_character_compendium_2_sorcerer [EXTRACTED 1.00]
- **Fire-aligned foes** — docs_concept_nagara_character_compendium_2_demon_knight, docs_concept_nagara_character_compendium_2_dragon_lord, docs_concept_nagara_character_compendium_2_fire_element [INFERRED 0.85]
- **Town NPC cast** — docs_concept_nagara_character_compendium_2_sage, docs_concept_nagara_character_compendium_2_priestess, docs_concept_nagara_character_compendium_2_merchant, docs_concept_nagara_character_compendium_2_villager [INFERRED 0.75]
- **Town / support NPC cast** — docs_concept_nagara_character_compendium_3_sage, docs_concept_nagara_character_compendium_3_priestess, docs_concept_nagara_character_compendium_3_merchant, docs_concept_nagara_character_compendium_3_villager, docs_concept_nagara_character_compendium_3_guardian [INFERRED 0.75]
- **Hostile enemy roster leading to final boss** — docs_concept_nagara_character_compendium_3_demon_knight, docs_concept_nagara_character_compendium_3_forest_beast, docs_concept_nagara_character_compendium_3_undead_archer, docs_concept_nagara_character_compendium_3_sorcerer, docs_concept_nagara_character_compendium_3_dragon_lord [INFERRED 0.75]
- **Staff-wielding casters** — docs_concept_nagara_character_compendium_3_sage, docs_concept_nagara_character_compendium_3_priestess, docs_concept_nagara_character_compendium_3_sorcerer, docs_concept_nagara_character_compendium_3_staff_weapon [INFERRED 0.85]
- **Friendly / hub NPC cast supporting the hero** — docs_concept_nagara_character_roster_1_eternal_warrior, docs_concept_nagara_character_roster_1_sage, docs_concept_nagara_character_roster_1_priestess, docs_concept_nagara_character_roster_1_merchant, docs_concept_nagara_character_roster_1_villager, docs_concept_nagara_character_roster_1_ally_npc_cast [INFERRED 0.75]
- **Hostile enemy archetypes (stealth, heavy, beast, ranged, caster, boss)** — docs_concept_nagara_character_roster_1_shadow_warrior, docs_concept_nagara_character_roster_1_demon_knight, docs_concept_nagara_character_roster_1_forest_beast, docs_concept_nagara_character_roster_1_undead_archer, docs_concept_nagara_character_roster_1_sorcerer, docs_concept_nagara_character_roster_1_dragon_lord, docs_concept_nagara_character_roster_1_enemy_cast [INFERRED 0.75]
- **Protagonist Animation State Set** — docs_concept_nagara_eternal_warrior_character_sheet_anim_idle, docs_concept_nagara_eternal_warrior_character_sheet_anim_run, docs_concept_nagara_eternal_warrior_character_sheet_anim_attack, docs_concept_nagara_eternal_warrior_character_sheet_anim_jump, docs_concept_nagara_eternal_warrior_character_sheet_anim_dodge, docs_concept_nagara_eternal_warrior_character_sheet_anim_block [EXTRACTED 1.00]
- **PBR Material Map Set** — docs_concept_nagara_eternal_warrior_character_sheet_map_albedo, docs_concept_nagara_eternal_warrior_character_sheet_map_normal, docs_concept_nagara_eternal_warrior_character_sheet_map_roughness, docs_concept_nagara_eternal_warrior_character_sheet_map_metallic, docs_concept_nagara_eternal_warrior_character_sheet_map_ao [EXTRACTED 1.00]
- **Divine Transformation Visual Elements** — docs_concept_nagara_eternal_warrior_character_sheet_divine_transformation, docs_concept_nagara_eternal_warrior_character_sheet_emerald_energy_aura, docs_concept_nagara_eternal_warrior_character_sheet_ritual_circle, docs_concept_nagara_eternal_warrior_character_sheet_horned_crown [INFERRED 0.85]
- **Combat HUD Layout** — docs_phase3_nagaracombat_astra_hud_health_bar, docs_phase3_nagaracombat_astra_combat_state_text, docs_phase3_nagaracombat_astra_cooldown_text, docs_phase3_nagaracombat_astra_controls_line, docs_phase3_nagaracombat_astra_enemy_health_bar [EXTRACTED 1.00]
- **Astra Cast Against Forest Raider** — docs_phase3_nagaracombat_astra_player, docs_phase3_nagaracombat_astra_fire_ring, docs_phase3_nagaracombat_astra_forest_raider, docs_phase3_nagaracombat_astra_aoe_damage [INFERRED 0.85]
- **Arena Interactive Props** — docs_phase3_nagaracombat_astra_crates, docs_phase3_nagaracombat_astra_breakable_wall, docs_phase3_nagaracombat_astra_ragdoll_dummy, docs_phase3_nagaracombat_astra_charged_heavy_sign, docs_phase3_nagaracombat_astra_training_sign [EXTRACTED 1.00]
- **Combat HUD Layout** — docs_phase3_nagaracombat_finisher_controls_line, docs_phase3_nagaracombat_finisher_combat_state_text, docs_phase3_nagaracombat_finisher_hud_health_bar, docs_phase3_nagaracombat_finisher_astra_status, docs_phase3_nagaracombat_finisher_forest_raiders_banner [EXTRACTED 1.00]
- **Finisher Strike Exchange** — docs_phase3_nagaracombat_finisher_player_character, docs_phase3_nagaracombat_finisher_placeholder_sword, docs_phase3_nagaracombat_finisher_enemy_raider, docs_phase3_nagaracombat_finisher_llhf_combo [INFERRED 0.85]
- **Enemy AI Debug Overlay** — docs_phase3_nagaracombat_finisher_enemy_debug_label_attacking, docs_phase3_nagaracombat_finisher_enemy_debug_label_flanking, docs_phase3_nagaracombat_finisher_enemy_health_bar, docs_phase3_nagaracombat_finisher_enemy_ai_states [INFERRED 0.75]

## Communities (141 total, 45 thin omitted)

### Community 0 - "Player Combat Component API"
Cohesion: 0.02
Nodes (74): UNagaraCombatComponent, AstraAnim, AstraBurstDelay, AstraBurstTime, AstraCastTime, AstraCooldown, AstraDamage, AstraFXClass (+66 more)

### Community 1 - "Template Combat Character State"
Cohesion: 0.04
Nodes (43): ACombatCharacter, AttackInputCacheTimeTolerance, bHasLoopedChargedAttack, bHasReleasedChargedAttack, bIsAttacking, bIsChargingAttack, CachedAttackInputTime, CameraBoom (+35 more)

### Community 2 - "Boulder Spawner and Soft Platforms"
Cohesion: 0.05
Nodes (22): ANagaraBoulder, ANagaraBoulderSpawner, Alive, BoulderClass, BurstInterval, BurstTimer, CurrentLimit, Lifetime (+14 more)

### Community 3 - "Template Damageable Props"
Cohesion: 0.06
Nodes (13): ACombatDamageableBox, CurrentHP, DeathDelayTime, DeathTimer, Mesh, ACombatDummy, BasePlate, Dummy (+5 more)

### Community 4 - "Python Editor Setup Scripts"
Cohesion: 0.08
Nodes (32): Lvl_CombatArena map, Tests/NagaraMovementTests.cpp (7 tests), Phase 1 Step 2: Movement, Camera, Input, IA_Sprint / IA_Zoom input actions, Player Movement States, tick(), world(), get_or_create_action() (+24 more)

### Community 5 - "Eternal Warrior Character Sheet"
Cohesion: 0.07
Nodes (50): Attack Animation State, Block Animation State, Dodge Animation State, Idle Animation State, Jump Animation State, Run Animation State, Animation States, Belt Detail (Emerald Buckle) (+42 more)

### Community 6 - "Montage Attack Notifies"
Cohesion: 0.05
Nodes (5): UAnimNotify_CheckChargedAttack, UAnimNotify_CheckCombo, UAnimNotify_DoAttackTrace, ICombatAttacker, UAnimNotify_EndDash

### Community 7 - "Template Enemy Spawner"
Cohesion: 0.07
Nodes (16): ACombatEnemy, ACombatEnemySpawner, ActivationDelay, ActorsToActivateWhenDepleted, bHasBeenActivated, bShouldSpawnEnemiesImmediately, EnemyClass, InitialSpawnDelay (+8 more)

### Community 8 - "Template Combat Enemy State"
Cohesion: 0.05
Nodes (31): ACombatEnemy, bIsAttacking, ChargeAttackSection, ChargedAttackMontage, ChargeLoopSection, ComboAttackMontage, ComboSectionNames, CurrentChargeLoop (+23 more)

### Community 9 - "Nagara Hero Character Properties"
Cohesion: 0.05
Nodes (33): ANagaraCharacter, AstraAction, bAutoSprintFromStick, bInvertLookY, bIsSprinting, BlockAction, bSprintHeld, CameraBoom (+25 more)

### Community 10 - "Enemy StateTree Tasks"
Cohesion: 0.10
Nodes (7): FStateTreeChargedAttackTask, FStateTreeComboAttackTask, FStateTreeFaceActorTask, FStateTreeFaceLocationTask, FStateTreeGetPlayerInfoTask, FStateTreeSetCharacterSpeedTask, FStateTreeWaitForLandingTask

### Community 11 - "Forest Raider Enemy State"
Cohesion: 0.06
Nodes (27): ANagaraEnemy, bAILocked, bGuarding, bPassive, bPendingAttackComplete, bStaggered, ChargedSwingDamage, GuardBreakDamageMultiplier (+19 more)

### Community 13 - "StateTree Instance Data"
Cohesion: 0.08
Nodes (28): AAIController, ACharacter, ACombatEnemy, FStateTreeAttackInstanceData, Character, FStateTreeCharacterGroundedConditionInstanceData, bMustBeOnAir, Character (+20 more)

### Community 14 - "Combat Check Runner State"
Cohesion: 0.06
Nodes (24): ANagaraCombatCheck, AstraProps, bActive, bLaunchedFromCommandLine, bQuitWhenDone, bRunInPlay, Enemy, EnemyClass (+16 more)

### Community 17 - "Physics Props and Boulders"
Cohesion: 0.10
Nodes (12): ANagaraBoulder, LastReportedTarget, LastReportTime, MinImpactSpeed, ANagaraDebrisPiece, Mesh, ANagaraPhysicsProp, MassKg (+4 more)

### Community 18 - "Platforming Character State"
Cohesion: 0.07
Nodes (23): APlatformingCharacter, bHasDashed, bHasDoubleJumped, bHasWallJumped, bIsDashing, CameraBoom, class, DashAction (+15 more)

### Community 19 - "Template Combat Controller"
Cohesion: 0.10
Nodes (9): ACombatCharacter, ACombatPlayerController, bForceTouchControls, CharacterClass, MobileControlsWidget, MobileControlsWidgetClass, MobileExcludedMappingContexts, RespawnTransform (+1 more)

### Community 20 - "SideScrolling Character State"
Cohesion: 0.08
Nodes (22): ASideScrollingCharacter, ActionValueY, bHasDoubleJumped, bHasWallJumped, bMovingHorizontally, Camera, DelayBetweenWallJumps, DropAction (+14 more)

### Community 21 - "Pressure Plate Puzzle"
Cohesion: 0.08
Nodes (16): ANagaraPressurePlate, bActive, bLatch, CharacterMassKg, EvaluateTimer, MassOnPlate, OnPlateChanged, Plate (+8 more)

### Community 22 - "Ragdoll Dummy"
Cohesion: 0.10
Nodes (10): ANagaraRagdollDummy, ANagaraRagdollDummy::ANagaraRagdollDummy(), AutoResetDelay, BodyMassKg, bRagdolling, InitialActorTransform, InitialMeshProfile, InitialMeshRelative (+2 more)

### Community 24 - "SideScrolling StateTree Utility"
Cohesion: 0.09
Nodes (8): AAIController, FStateTreeGetPlayerInstanceData, bValidTarget, Controller, NPC, RangeMax, TargetPlayer, FStateTreeGetPlayerTask

### Community 25 - "Physics Object Budget Component"
Cohesion: 0.11
Nodes (7): UNagaraPhysicsObjectComponent, bAlwaysActive, bBudgetActive, FreezeSpeedThreshold, ManagedBody, Priority, UPrimitiveComponent

### Community 26 - "SideScrolling Player Controller"
Cohesion: 0.11
Nodes (8): ASideScrollingCharacter, ASideScrollingPlayerController, bForceTouchControls, CharacterClass, MobileControlsWidget, MobileControlsWidgetClass, MobileExcludedMappingContexts, UInputMappingContext

### Community 27 - "Platforming Player Controller"
Cohesion: 0.11
Nodes (8): APlatformingCharacter, APlatformingPlayerController, bForceTouchControls, CharacterClass, MobileControlsWidget, MobileControlsWidgetClass, MobileExcludedMappingContexts, UInputMappingContext

### Community 29 - "Breakable Wall Destruction"
Cohesion: 0.11
Nodes (9): ANagaraBreakableActor, bBroken, BreakImpulseThreshold, Intact, MaxPieces, OnBroken, PieceBurstSpeed, TargetPieceSize (+1 more)

### Community 30 - "AI Controllers"
Cohesion: 0.11
Nodes (7): ACombatAIController, StateTreeAI, UStateTreeAIComponent, ACombatEnemy::ACombatEnemy(), ASideScrollingAIController, StateTreeAI, UStateTreeAIComponent

### Community 31 - "Hinged Physics Door"
Cohesion: 0.12
Nodes (10): ANagaraPhysicsDoor, FloorClearance, Hinge, HingeClearance, Leaf, MassKg, PhysicsObject, UNagaraPhysicsObjectComponent (+2 more)

### Community 33 - "Astra Screenshot Evidence"
Cohesion: 0.11
Nodes (20): Agni-inspired Astra Ability, Enemy AI State Labels (Attacking / Flanking), Astra Area-of-Effect Damage on Enemies, Automated Phase 3 Astra Verification Capture, Breakable Red Wall, Charged Heavy Attack, Sign: CHARGED HEAVY BREAKS THIS, NAGARA Combat Test Arena (UE5 grid floor) (+12 more)

### Community 34 - "Gate Activation"
Cohesion: 0.12
Nodes (8): ANagaraGate, bOpen, ClosedLocation, Door, OpenOffset, Root, Speed, UStaticMeshComponent

### Community 35 - "Physics Benchmark State"
Cohesion: 0.10
Nodes (15): ANagaraPhysicsBenchmark, bDummyHitByBoulder, bFinished, bLaunchedFromCommandLine, bQuitWhenDone, bRunInPlay, bScriptedImpactsStarted, Checks (+7 more)

### Community 36 - "Lava Floor and Actors"
Cohesion: 0.12
Nodes (5): ACombatLavaFloor, Damage, Mesh, UPrimitiveComponent, UStaticMeshComponent

### Community 37 - "Combo Data Asset"
Cohesion: 0.11
Nodes (11): DA_SwordCombo data asset, UAnimMontage, UNagaraComboData, ChargeAttackSection, ChargedStep, ChargeLoopSection, ChargeMontage, HeavyStart (+3 more)

### Community 38 - "Character Compendium Sheet 3"
Cohesion: 0.21
Nodes (19): Nagara Character Compendium 3, Demon Knight, Dragon Lord, Enemy Roster, Final Boss, Fire Element, Forest Beast, Friendly NPCs / Allies (+11 more)

### Community 39 - "Astra Burst Effect"
Cohesion: 0.13
Nodes (10): ANagaraAstraBurst, Duration, Elapsed, Flash, FlashIntensity, Ring, RingHeightScale, TargetRadius (+2 more)

### Community 40 - "Attack Step and Combo Rules"
Cohesion: 0.11
Nodes (16): FNagaraAttackStep, bGuardBreak, Damage, ImpactImpulse, Knockback, Launch, Montage, Name (+8 more)

### Community 41 - "Prototype HUD and Changelog"
Cohesion: 0.12
Nodes (6): Art Direction Recorded (proposed), NAGARA Change Log, Phase 1 Step 1: Project Creation (UE 5.8 C++ Third Person template), ANagaraHUD, ANagaraGameMode, ANagaraGameMode::ANagaraGameMode()

### Community 44 - "Character Roster Sheet 1"
Cohesion: 0.20
Nodes (18): Ally / Hub NPC Cast, Demon Knight - The Fallen, Dragon Lord - The Ancient One, Emissive Aura Colour Coding, Enemy Cast, Main Protagonist - The Eternal Warrior, Forest Beast - The Wild Guardian, Guardian - The Protector (+10 more)

### Community 45 - "Nagara Player Controller"
Cohesion: 0.12
Nodes (10): ANagaraPlayerController, bForceTouchControls, CameraPitchMax, CameraPitchMin, MobileControlsWidget, MobileControlsWidgetClass, MobileExcludedMappingContexts, UInputMappingContext (+2 more)

### Community 46 - "Wind Zone"
Cohesion: 0.14
Nodes (9): ANagaraWindZone, BodyAcceleration, CharacterAcceleration, Direction, GustAmount, GustFrequency, Volume, UArrowComponent (+1 more)

### Community 48 - "Character Compendium Sheet 2"
Cohesion: 0.24
Nodes (17): Dark Fantasy Enemy Roster, Dark / Shadow Magic, Demon Knight - The Fallen One, Dragon Lord - The Eternal Dragon, Fire / Hell Element, Forest Beast - The Wild Guardian, Guardian - The Protector, Merchant - The Trade Master (+9 more)

### Community 49 - "Finisher Screenshot Evidence"
Cohesion: 0.16
Nodes (17): Agni-inspired Astra Ability, Astra Status: AGNI ASTRA READY [E], Automated Phase 3 Combat Verification Capture, Combat State Text: ATTACKING Finisher, Combat Test Arena (grid floor, walled), Controls Hint Line (LMB light, F heavy hold=charge, RMB block, Ctrl dodge, E Astra, Shift sprint, Space jump), Enemy AI State Machine (Attacking / Flanking), Enemy Debug Label: Attacking (+9 more)

### Community 50 - "Physics Budget Rules"
Cohesion: 0.18
Nodes (10): ComputeBreakGrid(), FNagaraBodyCandidate, bAlwaysActive, bCurrentlyActive, DistanceSq, Priority, GetHardCap(), NumRagdollsToFreeze() (+2 more)

### Community 51 - "SideScrolling Game Mode"
Cohesion: 0.15
Nodes (6): ASideScrollingGameMode, CurrentPlayerStartAssignment, NumberOfLocalPlayers, PickupsCollected, UserInterface, USideScrollingUI

### Community 52 - "SideScrolling Camera Manager"
Cohesion: 0.13
Nodes (7): ASideScrollingCameraManager, bSetup, CameraXMaxBounds, CameraXMinBounds, CameraZOffset, CurrentZ, CurrentZoom

### Community 53 - "Combat Activation Volume"
Cohesion: 0.14
Nodes (4): ACombatActivationVolume, ActorsToActivate, Box, UBoxComponent

### Community 54 - "Physics Budget Subsystem"
Cohesion: 0.13
Nodes (6): UNagaraPhysicsSubsystem, ActivationAccumulator, ActiveRagdolls, DebrisList, Objects, Stats

### Community 55 - "Defence Rules Block Dodge"
Cohesion: 0.17
Nodes (12): FNagaraDefenseTuning, BlockConeDegrees, BlockDamageMultiplier, bPerfectBlockEnabled, DodgeIFrameEnd, DodgeIFrameStart, GuardBreakDamageMultiplier, PerfectBlockWindow (+4 more)

### Community 56 - "Combat StateTree Utility Impl"
Cohesion: 0.46
Nodes (9): FStateTreeCharacterGroundedCondition::GetDescription(), FStateTreeChargedAttackTask::GetDescription(), FStateTreeComboAttackTask::GetDescription(), FStateTreeFaceActorTask::GetDescription(), FStateTreeFaceLocationTask::GetDescription(), FStateTreeGetPlayerInfoTask::GetDescription(), FStateTreeIsInDangerCondition::GetDescription(), FStateTreeSetCharacterSpeedTask::GetDescription() (+1 more)

### Community 57 - "SideScrolling NPC"
Cohesion: 0.14
Nodes (6): ASideScrollingNPC, bDeactivated, DeactivationTime, DeactivationTimer, LaunchImpulse, LaunchVerticalImpulse

### Community 58 - "SideScrolling Moving Platform"
Cohesion: 0.15
Nodes (5): ASideScrollingMovingPlatform, bMoving, bOneShot, MoveDuration, PlatformTarget

### Community 61 - "Template Game Modes"
Cohesion: 0.15
Nodes (3): APlatformingGameMode, CurrentPlayerStartAssignment, NumberOfLocalPlayers

### Community 62 - "Combat Automation Tests"
Cohesion: 0.21
Nodes (7): Find(), FNagaraBlockRulesTest::RunTest(), FNagaraCombatAssetsTest::RunTest(), FNagaraComboFlowTest::RunTest(), FNagaraDodgeRulesTest::RunTest(), FNagaraInputBufferTest::RunTest(), FNagaraPoiseTest::RunTest()

### Community 63 - "PC-First Decision Log"
Cohesion: 0.23
Nodes (8): Direction Change: PC First, Mobile Port Later, Physics Arena Benchmark (~110 FPS High, GPU-bound by Lumen), Chaos Cloth Cape with Bone Fallback, Hero Budget (80-120k tris PC, 30-50k mobile LOD, ORM packing), NAGARA Decision Log, PC Performance Targets (60 FPS 1080p High on mid-range laptop), Mobile Performance Targets (30/60 FPS Android), Brief Phase 8: Mobile Optimization

### Community 64 - "Combat Check Stage Enum"
Cohesion: 0.14
Nodes (14): EStage, AIFight, Astra, Block, Charged, Death, Dodge, Done (+6 more)

### Community 65 - "Hit Results and Outcomes"
Cohesion: 0.14
Nodes (12): ENagaraHitResult, Blocked, Dodged, GuardBroken, Hit, Ignored, PerfectBlocked, FNagaraHitOutcome (+4 more)

### Community 66 - "Finalized Core Decisions"
Cohesion: 0.17
Nodes (13): GTA-style Camera (350 cm arm, lag, zoom 200-550 cm), Placeholder Animations (unarmed template montages), Ornate Emerald-veined Greatsword, Forest Beast (candidate Ancient Guardian), Guardian (candidate Temple Guardian), Shadow Warrior (candidate Spirit Hunter), Ancient Guardian (three-phase boss), GTA-style Third-person Follow Camera (+5 more)

### Community 68 - "Game Vision and Core Loop"
Cohesion: 0.15
Nodes (11): Forgotten Forest Look (Ancient Temple + Mystic Forest), Core Gameplay Loop (Sanctuary to expedition and back), The Forgotten Forest (first realm), Game Vision (third-person action roguelite), Proposed Generation Systems (RunSeedManager, PathGenerator, ...), Mandatory Generation Validation (deterministic seeds), Hybrid Procedural Generation, Roguelite Retention Rules (+3 more)

### Community 69 - "Physics Automation Tests"
Cohesion: 0.29
Nodes (10): Body(), FNagaraArenaAssetsTest::RunTest(), FNagaraBreakGridTest::RunTest(), FNagaraBudgetCapTest::RunTest(), FNagaraBudgetHysteresisTest::RunTest(), FNagaraBudgetPriorityTest::RunTest(), FNagaraDebrisTest::RunTest(), FNagaraHardCapTest::RunTest() (+2 more)

### Community 70 - "Physics Stats Struct"
Cohesion: 0.15
Nodes (8): FNagaraPhysicsStats, ActiveRagdolls, AwakeBodies, Debris, MaxActiveBodies, RegisteredBodies, SimulatingBodies, UNagaraPhysicsObjectComponent

### Community 71 - "Pushable Block"
Cohesion: 0.19
Nodes (6): ANagaraPushableBlock, MassKg, Mesh, PhysicsObject, UNagaraPhysicsObjectComponent, UStaticMeshComponent

### Community 72 - "Movement Automation Tests"
Cohesion: 0.26
Nodes (8): FNagaraCameraDefaultsTest::RunTest(), FNagaraInputWiringTest::RunTest(), FNagaraSpeedCapTest::RunTest(), FNagaraSprintAutoTest::RunTest(), FNagaraSprintHeldTest::RunTest(), FNagaraSprintKeyboardNoAutoTest::RunTest(), FNagaraZoomClampTest::RunTest(), RunFrames()

### Community 73 - "SideScrolling Jump Pad"
Cohesion: 0.20
Nodes (4): ASideScrollingJumpPad, Box, ZStrength, UBoxComponent

### Community 74 - "Hero Components"
Cohesion: 0.17
Nodes (6): FInputActionValue, UCameraComponent, UInputAction, UNagaraCombatComponent, USpringArmComponent, UStaticMeshComponent

### Community 75 - "Hit Data Struct"
Cohesion: 0.17
Nodes (9): FNagaraHit, bGuardBreak, Damage, ImpactPoint, Instigator, Knockback, Launch, Origin (+1 more)

### Community 76 - "Movement Tuning and Sprint"
Cohesion: 0.20
Nodes (10): FNagaraMovementTuning, AutoSprintHoldTime, AutoSprintStopTiltThreshold, AutoSprintTiltThreshold, JogSpeed, MinAnalogSpeed, MovingTiltThreshold, SprintSpeed (+2 more)

### Community 77 - "Benchmark Stage Stats"
Cohesion: 0.17
Nodes (11): FStageStats, FrameMsMax, FrameMsSum, Frames, GameMsSum, GpuMsSum, PeakAwake, PeakDebris (+3 more)

### Community 79 - "SideScrolling Pickup"
Cohesion: 0.21
Nodes (3): ASideScrollingPickup, Sphere, USphereComponent

### Community 80 - "VFX and Collectibles Art"
Cohesion: 0.18
Nodes (11): Health Potion, Items & Collectibles, Key, Mana Potion, Treasure Chest, Astra Energy VFX, VFX & Effects, Heal VFX (+3 more)

### Community 82 - "Platforming Character Components"
Cohesion: 0.20
Nodes (5): FInputActionValue, UAnimMontage, UCameraComponent, UInputAction, USpringArmComponent

### Community 83 - "Phase 2 Physics Arena Docs"
Cohesion: 0.20
Nodes (8): GeometryCollectionPlugin + Fracture plugins, Lvl_PhysicsArena map, NagaraDebris collision profile, Tests/NagaraPhysicsTests.cpp (9 tests), Phase 2: Physics Test Arena, Brief Phase 2: Physics Test Arena gate, Physics Test Arena (ordered tests), INagaraActivatable

### Community 86 - "Combat Target Interface"
Cohesion: 0.20
Nodes (3): INagaraCombatTarget, UAnimSequenceBase, UStaticMeshComponent

### Community 87 - "Build Targets"
Cohesion: 0.24
Nodes (3): Nagara, NagaraTarget, NagaraEditorTarget

### Community 88 - "Project Brief and Phase Gates"
Cohesion: 0.24
Nodes (7): Decisions Still Open (17), Brief Phase 3: Combat gate, Development Order and Phase Gates (Phase 0-8), NAGARA: The Forgotten Yuga Project Brief, Required Reporting Format, Proposed Source Organization, Unreal Engine Technology Direction

### Community 89 - "Benchmark Check Rows"
Cohesion: 0.20
Nodes (8): FCheck, bPass, Detail, Name, FStage, Duration, Name, OnEnter

### Community 90 - "Ragdoll and Debris Tracking"
Cohesion: 0.20
Nodes (7): FDebrisEntry, Actor, SpawnTime, FRagdollEntry, Mesh, StartTime, USkeletalMeshComponent

### Community 92 - "Hero Astra Art Concepts"
Cohesion: 0.33
Nodes (9): Astra Blade (Ability), Astra Shard, Character Turnaround (Front/Side/Back Views), Divine Transformation (Astra Activation), Emerald-and-Gold Visual Motif, Indian Mythology Motifs, Protagonist Hero (Emerald-Gold Armored Warrior), Protagonist Close-up Portrait (+1 more)

### Community 93 - "Forest Biome and Enemies Art"
Cohesion: 0.22
Nodes (9): Forest Biome, Dragon Lord (Boss), Dragon Ruins, Enemies & Bosses, Forest Beast, Mystic Forest, Shadow Warrior, Sorcerer (+1 more)

### Community 94 - "Physics Console Commands"
Cohesion: 0.33
Nodes (5): BreakAll(), RagdollAll(), ResetArena(), Stress(), UWorld

### Community 96 - "Combat Component Dependencies"
Cohesion: 0.22
Nodes (7): ACharacter, ANagaraAstraBurst, UAnimInstance, UAnimMontage, UAnimSequenceBase, UNagaraComboData, UPrimitiveComponent

### Community 97 - "Combat State Enum"
Cohesion: 0.22
Nodes (8): ENagaraCombatState, Attacking, Blocking, CastingAstra, Dead, Dodging, Idle, Staggered

### Community 98 - "Template Combat Game Mode"
Cohesion: 0.22
Nodes (3): ACombatGameMode, CurrentPlayerStartAssignment, NumberOfLocalPlayers

### Community 99 - "Astra and Combat Design Docs"
Cohesion: 0.25
Nodes (7): Agni-inspired Astra Prototype (6.5 m fire burst, 8 s cooldown), Astra Activation: Divine Transformation VFX Overlay, Palette (black base, gold accent, emerald signature, crimson enemy), Agni-inspired Astra, Combat Design (real-time, animation-led), Example Combo: Light, Light, Heavy, Finisher (data-driven), Mobile Touch Controls Layout

### Community 101 - "Template Combat Character Components"
Cohesion: 0.25
Nodes (5): FInputActionValue, UCameraComponent, UCombatLifeBar, UInputAction, UWidgetComponent

### Community 102 - "Level Biomes Art"
Cohesion: 0.25
Nodes (8): Ancient Temple, Desert Biome, Lava Biome, Snow Biome, Temple Biome, Demon Knight, Level Biomes & Themes, Underworld Realm

### Community 103 - "Asset Showcase Overview"
Cohesion: 0.36
Nodes (8): Dark Fantasy Painterly Style, Floating Islands, Materials & Textures, Modular Assets, NAGARA: The Forgotten Yuga (Visual Library), Nature & World Props, Environments - Procedurally Generated Worlds, Sacred Citadel

### Community 106 - "Template Enemy Header"
Cohesion: 0.29
Nodes (3): UAnimMontage, UCombatLifeBar, UWidgetComponent

### Community 107 - "Art Direction and Roster"
Cohesion: 0.38
Nodes (7): NAGARA Art Direction, Character Roster (twelve types), Concept Art Sheets (Docs/Concept), Dark Mythic Fantasy Style (black, gold, emerald), The Eternal Warrior (protagonist), Parked Content (Dragon Lord, Demon Knight, extra biomes), Explicitly Postponed Scope

### Community 108 - "Weapons Art"
Cohesion: 0.29
Nodes (7): Divine Bow, Greatsword (Primary Weapon), Relic, Shield, Spellbook, Sword Slash VFX, Weapons & Equipment

### Community 109 - "Defence State Struct"
Cohesion: 0.29
Nodes (7): FNagaraDefenseState, bBlocking, bDead, bDodging, BlockHeldTime, DodgeElapsed, FacingDot

### Community 111 - "Phase 3 Tuning Notes"
Cohesion: 0.33
Nodes (3): Hit-stop (0.06 s to 0.04 s), Phase 3 Tuning After First Play Test, NagaraCombatTypes (combat rules)

### Community 112 - "Physics Policy and Poise"
Cohesion: 0.33
Nodes (3): Advanced Physics, Performance First, Proposed Physics Architecture, Physics Performance Controls (budget, activation, caps)

### Community 113 - "NPC Characters Art"
Cohesion: 0.33
Nodes (6): Guardian, Merchant, NPCs & Characters, Priestess, Sage, Villager

### Community 116 - "Combat Check Result Rows"
Cohesion: 0.40
Nodes (4): FRow, bPass, Detail, Name

### Community 120 - "SideScrolling Character Header"
Cohesion: 0.40
Nodes (3): FInputActionValue, UCameraComponent, UInputAction

### Community 121 - "Phase 3 Changelog"
Cohesion: 0.50
Nodes (3): BP_ForestRaider (moss-green placeholder), Tests/NagaraCombatTests.cpp (6 tests), Phase 3: Combat

### Community 123 - "Attack Input Enum"
Cohesion: 0.50
Nodes (4): ENagaraAttackInput, Heavy, Light, None

## Ambiguous Edges - Review These
- `Protagonist Hero (Emerald-Gold Armored Warrior)` → `Guardian`  [AMBIGUOUS]
  Docs/Concept/Nagara_Asset_Showcase.png · relation: semantically_similar_to
- `Divine Transformation (Astra Activation)` → `Astra Shard`  [AMBIGUOUS]
  Docs/Concept/Nagara_Asset_Showcase.png · relation: conceptually_related_to
- `Shadow Warrior - The Silent Blade` → `Dark Fantasy Enemy Roster`  [AMBIGUOUS]
  Docs/Concept/Nagara_Character_Compendium_2.png · relation: conceptually_related_to
- `Forest Beast - The Wild Guardian` → `Dark Fantasy Enemy Roster`  [AMBIGUOUS]
  Docs/Concept/Nagara_Character_Compendium_2.png · relation: conceptually_related_to
- `Shadow Warrior` → `Enemy Roster`  [AMBIGUOUS]
  Docs/Concept/Nagara_Character_Compendium_3.png · relation: conceptually_related_to
- `Shadow Warrior` → `Sorcerer`  [AMBIGUOUS]
  Docs/Concept/Nagara_Character_Compendium_3.png · relation: semantically_similar_to
- `Guardian - The Protector` → `Ally / Hub NPC Cast`  [AMBIGUOUS]
  Docs/Concept/Nagara_Character_Roster_1.png · relation: conceptually_related_to
- `NAGARA: The Forgotten Yuga` → `Serpent / Naga-Dragon Motif`  [AMBIGUOUS]
  Docs/Concept/Nagara_Eternal_Warrior_Character_Sheet.png · relation: conceptually_related_to
- `Agni Astra Fire Ring Burst` → `Floating Physics Crates`  [AMBIGUOUS]
  Docs/Phase3/NagaraCombat_Astra.png · relation: conceptually_related_to
- `Sign: TRAINING (passive)` → `Ragdoll Training Dummy`  [AMBIGUOUS]
  Docs/Phase3/NagaraCombat_Astra.png · relation: references
- `Enemy Raider (green mannequin)` → `Enemy Debug Label: Flanking`  [AMBIGUOUS]
  Docs/Phase3/NagaraCombat_Finisher.png · relation: references

## Knowledge Gaps
- **651 isolated node(s):** `Ring`, `Flash`, `Duration`, `RingHeightScale`, `FlashIntensity` (+646 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 1160 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **45 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `UNagaraCombatComponent` connect `Player Combat Component API` to `Combat Component Dependencies`, `Hit Results and Outcomes`, `Combat State Enum`, `Combo Data Asset`, `Nagara Hero Character Properties`, `Combo and Charge Flow`, `Hit Application and Facing`, `Phase 3 Tuning Notes`, `Defence Rules Block Dodge`, `Phase 3 Changelog`, `Attack Input Enum`?**
  _High betweenness centrality (0.116) - this node is a cross-community bridge._
- **Are the 3 inferred relationships involving `UNagaraCombatComponent` (e.g. with `Combo Chaining / Input Buffer` and `NagaraCombatTypes (combat rules)`) actually correct?**
  _`UNagaraCombatComponent` has 3 INFERRED edges - model-reasoned connections that need verification._
- **What connects `Ring`, `Flash`, `Duration` to the rest of the system?**
  _651 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Player Combat Component API` be split into smaller, more focused modules?**
  _Cohesion score 0.02104810996563574 - nodes in this community are weakly interconnected._
- **Why does `ANagaraEnemy` connect `Forest Raider Enemy State` to `Enemy Montage End Hook`, `Enemy Hit Reactions`, `Template Combat Enemy State`, `Enemy AI Lock and Hits`, `Physics Policy and Poise`, `Enemy Damage Overrides`, `Combat Target Interface`, `Physics Budget Subsystem`, `Phase 3 Changelog`?**
  _High betweenness centrality (0.076) - this node is a cross-community bridge._

### Low-confidence Hints
_AMBIGUOUS edges — the extractor was unsure. Verify before acting on these._

- **What is the exact relationship between `Protagonist Hero (Emerald-Gold Armored Warrior)` and `Guardian`?**
  _Edge tagged AMBIGUOUS (relation: semantically_similar_to) - confidence is low._
- **What is the exact relationship between `Divine Transformation (Astra Activation)` and `Astra Shard`?**
  _Edge tagged AMBIGUOUS (relation: conceptually_related_to) - confidence is low._