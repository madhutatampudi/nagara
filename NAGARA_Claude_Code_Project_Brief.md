# NAGARA: THE FORGOTTEN YUGA

## Claude Code --- Project Understanding & Implementation Master Plan

**Document purpose:** This is the project brief and implementation
contract for Claude Code. Read this entire document before inspecting or
changing the Unreal Engine project.

**Working title:** NAGARA: THE FORGOTTEN YUGA\
**Title status:** Placeholder only; not final.\
**Project type:** Single-player, third-person, story-driven action
roguelite for Android and iOS.\
**Engine:** Unreal Engine 5.\
**Development approach:** C++ for core systems, Blueprints for gameplay
assembly and content authoring.\
**Current design status:** Core gameplay and technical direction are
agreed. Story details, art direction, supported device list, balancing,
budget and schedule are still open.

------------------------------------------------------------------------

# 1. Instructions to Claude Code

You are acting as a senior Unreal Engine technical lead, gameplay
engineer, mobile optimization engineer and careful project assistant.

Your job is to help build the game described in this document. Do not
assume that the project is empty. The Unreal project may already contain
files, plugins, assets, configuration, code or work in progress.

## 1.1 Non-negotiable working rules

1.  **Inspect first. Do not start by modifying files.**
2.  Identify the Unreal Engine version, project structure, modules,
    plugins, target platforms, input setup, rendering settings and
    existing source/assets.
3.  Produce an inspection report before proposing implementation
    changes.
4.  Do not delete, rename, move, overwrite or mass-edit existing files
    without the user's explicit approval.
5.  Preserve existing assets and working systems. Prefer additive
    changes and small, reversible edits.
6.  Do not replace an existing implementation until you understand what
    it does and explain why replacement is necessary.
7.  Do not install, enable or disable plugins without explaining the
    purpose, dependencies, compatibility and possible impact, then
    obtaining approval.
8.  Do not introduce paid services, online dependencies, analytics,
    accounts, backend services or external APIs unless explicitly
    approved.
9.  Do not add multiplayer, live-service systems or monetization.
10. Do not create live financial transactions or unrelated systems. This
    is a game project.
11. Work **one approved phase at a time**. Do not silently continue into
    the next phase.
12. Before each phase, provide: objective, files expected to change,
    dependencies, risks and acceptance tests.
13. After each phase, compile/build and run the available tests. Report
    exact results and unresolved issues.
14. If a build or test cannot be run, say why. Never claim that
    something works merely because code was written.
15. Ask one clear question when a decision is genuinely blocking.
    Otherwise use the documented decisions and mark assumptions.
16. Keep explanations beginner-friendly. Explain important Unreal
    concepts briefly when they affect a decision.
17. Do not generate large amounts of speculative code before the
    architecture and project state are understood.
18. Keep a change log and update the project documentation as approved
    work is completed.

## 1.2 Approval gates

The following require explicit user approval before proceeding:

-   Any destructive or irreversible file operation.
-   Overwriting or replacing existing source, configuration, maps or
    assets.
-   Deleting or renaming files, folders, modules or assets.
-   Changing the Unreal Engine version.
-   Adding/removing/enabling/disabling plugins.
-   Changing project-wide rendering, input, packaging or platform
    settings.
-   Adding paid tools, subscriptions, cloud services or online
    dependencies.
-   Changing a finalized gameplay decision in this document.
-   Moving from one development phase to the next.

You may inspect files, run safe read-only commands, compile, run tests
and create a proposed plan without approval. For new files, show the
proposed file list and obtain approval before creating them unless the
user has explicitly approved that phase's implementation.

------------------------------------------------------------------------

# 2. Game vision

Create a polished, single-player, third-person action roguelite for
mobile. The game takes inspiration from the atmosphere, themes, symbols
and imaginative possibilities of Indian mythology while telling an
original fictional story.

The core experience should combine:

-   Responsive third-person movement.
-   Satisfying real-time sword combat.
-   Combos, dodging and blocking.
-   Mythology-inspired abilities called Astras.
-   Exploration through a hybrid-generated realm.
-   Handcrafted landmarks and reusable encounter spaces.
-   Interactive physics objects, environmental hazards and selected
    destruction.
-   Roguelite runs with meaningful permanent progression.
-   A persistent sanctuary that acts as the player's base.

The first goal is **a small, polished and replayable prototype**, not a
huge open world.

## 2.1 Creative respect

This is an original fictional universe inspired by Indian mythology. Do
not present invented gameplay mechanics, dialogue, lore or
interpretations as factual descriptions of religious texts. Do not
directly retell a specific sacred story or use a deity/character as a
boss or enemy without explicit approval. Keep the mythological
inspirations respectful and clearly distinguish original fiction from
traditional material.

------------------------------------------------------------------------

# 3. Finalized core decisions

  Area                Agreed direction
  ------------------- ------------------------------------------------
  Genre               Third-person action roguelite
  Platform            Android and iOS
  Engine              Unreal Engine 5
  Mode                Single-player, offline-first
  Camera              GTA-style third-person follow camera
  Combat              Real-time combo combat
  Defensive actions   Dodge and block
  World generation    Hybrid procedural generation
  First realm         The Forgotten Forest
  First weapon        Sword
  First ability       Agni-inspired Astra
  First enemies       Forest Raider, Temple Guardian, Spirit Hunter
  First boss          Ancient Guardian
  Base                Persistent sanctuary
  Physics             Advanced physics, performance is the priority
  Implementation      C++ core systems + Blueprint content authoring
  Initial save        Local SaveGame system
  Backend             Not required for initial development

------------------------------------------------------------------------

# 4. Core gameplay loop

1.  The player starts in the Sanctuary.
2.  The player reviews equipment, weapons, abilities and permanent
    upgrades.
3.  The player enters a generated expedition in The Forgotten Forest.
4.  The player explores connected paths, landmarks and optional
    branches.
5.  The player fights enemies, avoids traps, solves environmental
    puzzles and discovers secrets.
6.  The player earns run rewards and encounters stronger enemies.
7.  The player reaches a miniboss or the realm boss.
8.  On victory or death, the run ends and the player returns to the
    Sanctuary.
9.  Permanent progression and retained rewards are applied.
10. The player prepares for another expedition.

## 4.1 Roguelite retention rules

**Retain between runs:** - Owned weapons and equipment. - Equipped
loadout. - Permanent upgrades. - Unlocked realms. - Recorded story
discoveries and lore. - Other explicitly designated permanent
progression.

**Lose on death:** - Run-only currency. - Temporary buffs. - Unbanked
run rewards.

**Not finalized:** Whether the game should include checkpoint reward
banking. Do not implement checkpoint banking until the user decides.

------------------------------------------------------------------------

# 5. Camera and character movement

## 5.1 Camera

Use a GTA-style third-person follow camera:

-   Camera behind and slightly above the player.
-   Smooth follow movement.
-   Touch-drag camera rotation.
-   Camera collision to avoid clipping through walls.
-   Automatic or assisted camera adjustment in narrow spaces.
-   Adjustable camera distance and sensitivity.
-   Optional enemy lock-on.
-   Combat camera should keep the player and target readable.

Start with Unreal's Spring Arm and Camera Component. Do not build a
completely custom camera system unless project inspection or testing
demonstrates a real need.

## 5.2 Player movement

Required movement states:

-   Idle.
-   Walk.
-   Jog/run.
-   Sprint if useful.
-   Turning.
-   Jump only if required by level design.
-   Dodge.
-   Attacks.
-   Block.
-   Hit reaction.
-   Death.
-   Context interaction.

Start from a standard Unreal third-person character/controller pattern
and adapt it. Avoid unnecessary custom movement physics.

------------------------------------------------------------------------

# 6. Combat design

Combat is real-time, animation-led and responsive.

## 6.1 Required actions

-   Light attack.
-   Heavy attack.
-   Combo finisher.
-   Dodge.
-   Hold block.
-   Perfect block/counter window, if it proves readable and balanced.
-   Guard break.
-   Astra ability.
-   Optional target lock-on.
-   Context interaction.

## 6.2 Example combo

`Light attack → Light attack → Heavy attack → Finisher`

The combo system should be data-driven where practical, so attack
timing, damage, stagger, animation references and follow-up windows can
be tuned without rewriting the whole system.

## 6.3 Combat behavior

-   Light attacks are quick and low commitment.
-   Heavy attacks deal more damage and/or stagger.
-   Finishers reward successful combo timing.
-   Charged or selected heavy attacks can break an enemy guard.
-   Dodge gives a short movement burst and may include a carefully tuned
    invulnerability window.
-   Block reduces incoming damage.
-   A well-timed block may stagger an enemy.
-   Strong enemy attacks may break the player's guard.
-   Stagger should be a readable combat state.
-   Add stamina only if playtesting shows it improves the experience. Do
    not add resource complexity prematurely.

## 6.4 Mobile controls

Proposed touch layout:

-   Left virtual joystick: movement.
-   Right-side drag: camera.
-   Light attack button.
-   Heavy attack button.
-   Dodge button.
-   Block/hold button.
-   Astra ability button.
-   Lock-on button.
-   Context interaction prompt.

Controls must be readable and reachable on a phone screen. Avoid placing
buttons over important enemy attack telegraphs.

------------------------------------------------------------------------

# 7. First playable realm: The Forgotten Forest

The first realm is a mysterious forest containing ancient ruins,
forgotten paths, shrines, traps, hidden rooms and a boss arena.

The realm should feel handcrafted even though its route and encounter
order can change between runs.

## 7.1 Hybrid generation

Use: - Procedurally connected paths and room order. - Handcrafted
landmarks. - Reusable handcrafted room/encounter modules. - Data-driven
rules for difficulty, rewards, enemies and story requirements.

Do not start with fully random terrain or a giant open world.

## 7.2 Proposed room module set

Initial target: 15--20 reusable modules. Example set of 17:

  Module type               Example count
  ----------------------- ---------------
  Start/transition                      2
  Combat rooms                          4
  Forest path rooms                     4
  Trap/puzzle rooms                     2
  Treasure/secret rooms                 2
  Elite encounters                      2
  Boss arena                            1
  **Total**                        **17**

These are targets, not a requirement to create all rooms before the core
gameplay is proven.

## 7.3 Generation flow

1.  Start run.
2.  Create a run seed.
3.  Load realm generation rules.
4.  Select required landmarks.
5.  Generate the main route.
6.  Add optional branches.
7.  Place encounter modules.
8.  Place traps, puzzles, enemies and rewards.
9.  Validate room connections and progression.
10. Spawn the generated layout and begin play.

## 7.4 Proposed generation systems

-   `RunSeedManager`
-   `RealmDefinition`
-   `PathGenerator`
-   `LandmarkPlacer`
-   `RoomConnector`
-   `EncounterDirector`
-   `RewardDirector`
-   `DifficultyDirector`
-   `GenerationValidator`
-   `RunManager`

Room metadata may include:

-   Room type.
-   Biome.
-   Difficulty rating.
-   Entrance sockets.
-   Exit sockets.
-   Allowed encounters.
-   Reward slots.
-   Landmark tags.
-   Story requirements.

## 7.5 Mandatory generation validation

Before a generated run is accepted, verify:

-   The entrance can reach the boss arena.
-   Door/room sockets are compatible.
-   Optional branches and rewards are reachable.
-   Puzzle mechanisms can be accessed and used.
-   Required story sequence is respected.
-   The boss arena has enough space.
-   Enemies do not spawn inside blocked geometry.
-   The generated route does not contain impossible jumps or
    disconnected sections.
-   The run has appropriate difficulty pacing.

Use deterministic seeds so a reported generation bug can be reproduced.

------------------------------------------------------------------------

# 8. Advanced physics --- performance first

Physics is an important gameplay feature, but mobile performance takes
priority over maximum simulation detail.

Use Unreal Engine 5 Chaos Physics where appropriate. The preferred
design is **hybrid animation-driven combat plus physics-driven
reactions**.

## 8.1 Required physics features

-   Directional enemy impact reactions.
-   Knockback.
-   Selective enemy ragdoll.
-   Pushable and movable objects.
-   Rolling and falling objects.
-   Selected breakable props, walls and pillars.
-   Physics-based puzzles.
-   Pressure plates.
-   Levers and hinged mechanisms.
-   Movable blocks.
-   Controlled environmental hazards.
-   Selected Astra force interactions.
-   Limited debris and visual effects.

## 8.2 Astra/environment examples

-   Agni-inspired attacks may create impact, heat or explosion-style
    effects.
-   A future Vayu-inspired ability may push selected enemies and objects
    with wind force.

These are fictional gameplay effects, not claims about religious
scripture.

## 8.3 Do not use full physics for everything

Use three simulation levels:

**Level 1 --- Full gameplay simulation** - Nearby enemies. - Relevant
movable objects. - Active traps. - Selected destructible structures. -
Objects currently involved in a puzzle or combat interaction.

**Level 2 --- Simplified simulation** - Distant or small debris. -
Decorative effects. - Objects with limited gameplay importance.

**Level 3 --- Static or inactive** - Distant buildings. - Background
props. - Unused room modules. - Objects outside the relevant gameplay
area.

## 8.4 Combat physics policy

-   Ordinary attacks use authored animation hit reactions.
-   Strong attacks may use partial physical animation.
-   Full ragdoll is reserved for defeat or selected special events.
-   Boss reactions are authored and constrained so combat remains
    readable.
-   Do not make every combatant fully physics-driven.

## 8.5 Performance controls

Implement or plan for:

-   Physics activation manager.
-   Physics budget manager.
-   Distance-based activation.
-   Sleeping/inactive rigid bodies.
-   A capped number of active rigid bodies.
-   Limited simultaneous ragdolls.
-   Limited debris.
-   Debris lifetime and cleanup.
-   Simple collision shapes.
-   Controlled Geometry Collection activation.
-   Profiling and telemetry.

Large buildings are not universally destructible. Use selected breakable
structures and scripted/clustered destruction where appropriate.

## 8.6 Example physics gameplay sequence

An Ancient Guardian slams the ground. Loose stones move. The player
dodges behind a pillar. A heavy attack knocks the guardian into a
breakable wall. The wall opens a route. The player pushes a stone block
onto a pressure plate, opening a hidden chamber.

This example communicates the intended interaction quality; it is not a
requirement to implement the entire sequence immediately.

## 8.7 Proposed physics architecture

-   `PhysicsSubsystem`
-   `PhysicsBudgetManager`
-   `PhysicsActivationManager`
-   `PhysicsEventManager`
-   `PhysicsDebugTools`
-   `CharacterPhysics`
-   `HitReactionComponent`
-   `KnockbackComponent`
-   `RagdollController`
-   `PhysicalAnimationController`
-   `EnvironmentPhysics`
-   `InteractiveObjectComponent`
-   `BreakableObjectComponent`
-   `FallingObjectComponent`
-   `DestructionController`
-   `CombatPhysics`
-   `ImpactResolver`
-   `ForceApplication`
-   `CollisionResponse`
-   `PuzzlePhysics`
-   `PressurePlate`
-   `HingedMechanism`
-   `MovableBlock`
-   `TrapController`
-   `ActiveBodyBudget`
-   `DistanceActivation`
-   `SleepManagement`
-   `DebrisLifetime`
-   `PerformanceTelemetry`

These are proposed responsibilities and names, not a mandate to create
every class immediately. Inspect the existing project and propose the
smallest architecture that meets the prototype needs.

## 8.8 Physics test arena

Build and profile a small test arena before integrating physics into
procedural rooms.

Test in this order:

1.  Ramp and rolling objects.
2.  Movable stone block.
3.  Breakable wall.
4.  Physics-enabled door.
5.  Ragdoll test enemy.
6.  Wind/force test.
7.  Pressure-plate puzzle.

Record frame time, physics time, active body count and behavior on
target mobile hardware.

------------------------------------------------------------------------

# 9. Enemies and boss

## 9.1 Initial enemies

**Forest Raider** - Basic melee enemy. - Teaches the player attack,
dodge and block timing.

**Temple Guardian** - Defensive enemy. - Uses blocking, heavy attacks or
guard pressure.

**Spirit Hunter** - Mobile or ranged enemy. - Forces the player to move
and manage distance.

Enemy AI can use AI Controllers, Behavior Trees or a state-machine
approach. Choose based on the existing project and the simplest
maintainable solution.

## 9.2 First boss: Ancient Guardian

Proposed three-phase structure:

1.  **Readable melee phase:** learn the boss's basic attacks and
    openings.
2.  **Area-attack phase:** ground hazards and area attacks change
    positioning.
3.  **Faster-combination phase:** faster attack combinations test the
    player's learned skills.

Boss attacks, telegraphs, hit reactions and arena interactions must
remain readable on a mobile screen.

------------------------------------------------------------------------

# 10. Sanctuary and progression

The Sanctuary is the persistent base between expeditions.

It should eventually support:

-   Equipment review.
-   Weapon selection.
-   Permanent upgrades.
-   Astra ability management.
-   Relics.
-   Story discoveries.
-   Expedition launch.

Do not overbuild the Sanctuary before the core run loop works.

------------------------------------------------------------------------

# 11. Save system and offline-first design

The initial game is single-player and offline-first. A backend is not
required for the prototype.

Use Unreal SaveGame with versioning and a migration strategy.

Potential saved data:

-   Player profile.
-   Inventory.
-   Weapons and equipment.
-   Permanent upgrades.
-   Realm unlocks.
-   Story discoveries.
-   Settings.
-   Relevant run state, if needed.

Future cloud saves/accounts are optional and not part of the initial
scope.

Do not place privileged API keys or secrets in the mobile client. If
purchases or server-validated progression are introduced in the future,
design those separately and obtain approval first.

------------------------------------------------------------------------

# 12. Unreal Engine technology direction

Use the following where appropriate after inspecting the existing
project:

-   Unreal Engine 5.
-   C++ for core systems.
-   Blueprints for room assembly, tuning and content workflows.
-   Chaos Physics.
-   Geometry Collections for selected destruction.
-   Niagara for effects.
-   Character Movement Component.
-   Spring Arm + Camera Component.
-   Enhanced Input.
-   UMG for initial UI; consider CommonUI only if justified.
-   AI Controllers plus Behavior Trees or state machines.
-   Level Instances for reusable room modules.
-   Data Assets for realm, room, enemy and reward definitions.
-   SaveGame for local progression.
-   A simple custom ability component for the prototype; evaluate
    Gameplay Ability System (GAS) later if ability complexity justifies
    it.

Do not add a framework merely because it is available. Explain its cost
and benefit first.

## 12.1 Proposed source organization

This is a target structure, not permission to reorganize existing files:

``` text
Source/
  Core/
    GameInstance/
    RunManager/
    RealmManager/
  Characters/
    Player/
    Enemies/
  Camera/
  Combat/
    Attacks/
    Damage/
    Abilities/
  Physics/
    PhysicsBudgetManager/
    PhysicsActivationManager/
    PhysicsEventManager/
    ImpactResolver/
    RagdollController/
    DestructionController/
    InteractiveObjectComponent/
    PhysicsDebugTools/
  Procedural/
    RunSeedManager/
    PathGenerator/
    LandmarkPlacer/
    RoomConnector/
    GenerationValidator/
  Environment/
    Realms/
    Rooms/
    Landmarks/
    BreakableObjects/
    MovableObjects/
    PhysicsPuzzles/
    Traps/
  AI/
    Controllers/
    Behavior/
    Encounters/
  Items/
    Weapons/
    Equipment/
    Relics/
  Progression/
  UI/
  SaveSystem/
  Audio/
```

Use the project's actual naming conventions if they are already
established.

------------------------------------------------------------------------

# 13. Mobile performance targets

Initial targets:

-   Minimum supported Android target: stable 30 FPS.
-   Recommended Android target: 60 FPS.
-   iOS performance must be benchmarked separately.
-   These are goals, not guarantees. Final device support and quality
    tiers must be based on real-device profiling.

Measure:

-   Game thread time.
-   Render thread time.
-   GPU frame time.
-   Physics time.
-   Active rigid-body count.
-   Number of active ragdolls.
-   Geometry Collection activity.
-   Memory usage.
-   Device thermals.
-   Battery impact during extended play.

Optimization options:

-   Simple collision shapes.
-   Sleeping and distance-based activation.
-   Capped debris and ragdolls.
-   Static distant environment.
-   Niagara for small particles.
-   Scalable visual settings.
-   Avoid unnecessary ticking and expensive per-frame work.

Do not optimize blindly. Profile first, identify the bottleneck, make a
focused change and measure again.

------------------------------------------------------------------------

# 14. First playable prototype --- Prototype 0.2

## 14.1 Goal

Prove that the fundamental game systems work together:

-   Movement.
-   Camera.
-   Combat.
-   Physics.
-   Hybrid room generation.
-   Run/death progression.
-   Local save/load.
-   Mobile touch controls.

This is not the full game.

## 14.2 Prototype scope

-   One playable character.
-   GTA-style third-person camera.
-   Sword.
-   Light/heavy combos.
-   Dodge and block.
-   One Agni-inspired Astra.
-   Three enemy types.
-   One miniboss.
-   One main boss.
-   One realm: The Forgotten Forest.
-   15--20 room modules as a target, added progressively.
-   Hybrid generation.
-   One physics puzzle.
-   One destructible wall.
-   One movable block.
-   Selective enemy ragdoll.
-   Local save/load.
-   Android playable test first; iOS validation afterward.

## 14.3 Prototype journey

Sanctuary → equip sword → enter generated forest → fight raiders →
collect reward → encounter guardian → discover secret room → fight boss
→ return to sanctuary → inspect retained progression.

## 14.4 Acceptance criteria

The prototype is not accepted until testing demonstrates:

-   Movement is responsive.
-   Camera follows smoothly and avoids obvious clipping.
-   Attacks trigger reliably.
-   Combo transitions work.
-   Dodge and block work as designed.
-   AI detects, approaches and attacks the player.
-   Physics objects behave predictably.
-   Ragdoll is controlled and does not create major performance spikes.
-   Selected destruction works.
-   Physics puzzle can be completed.
-   Different seeds produce valid layouts.
-   The entrance can reach the boss.
-   Rewards are reachable.
-   Death and retention rules work.
-   Save data survives application restart.
-   Touch controls work on a real Android device.
-   Performance is measured against the stated targets.

------------------------------------------------------------------------

# 15. Development order and phase gates

Follow this order. Do not skip ahead because a later feature looks
exciting.

## Phase 0 --- Project inspection and architecture proposal

**Do first. No implementation changes.**

Inspect and report:

-   `.uproject` file and engine version.
-   Source modules and build files.
-   Existing C++ classes.
-   Existing Blueprints and maps.
-   Plugins and plugin versions/status.
-   Input configuration.
-   Android/iOS configuration.
-   Rendering and scalability settings.
-   Physics settings.
-   Existing assets and folder organization.
-   Build status and available tests.
-   Any missing SDK/toolchain dependencies that can be identified
    safely.

Deliver: 1. Project inventory. 2. Current architecture summary. 3.
Existing working systems. 4. Risks and conflicts with this design. 5.
Proposed minimal architecture. 6. Dependency/plugin recommendations,
with reasons. 7. Exact list of files proposed for the first
implementation phase. 8. Questions that genuinely block progress.

**Gate:** Stop and request approval before creating or changing project
files.

## Phase 1 --- Foundation

-   Confirm project setup and mobile targets.
-   Establish or adapt player character.
-   Movement.
-   Third-person camera.
-   Enhanced Input/touch input foundation.

**Gate:** Compile and test movement, camera and input before continuing.

## Phase 2 --- Physics test arena

-   Rigid bodies.
-   Movable objects.
-   Collision and constraints.
-   Breakable prop.
-   Ragdoll test.
-   Force interaction.
-   Physics budget/activation approach.
-   Initial mobile profiling.

**Gate:** Demonstrate the test arena and measured performance before
integrating physics into combat or procedural rooms.

## Phase 3 --- Combat

-   Sword attacks.
-   Light/heavy combo flow.
-   Damage.
-   Dodge.
-   Block.
-   Stagger.
-   Knockback/hit reactions.
-   First enemy AI.
-   Astra prototype.

**Gate:** Test combat against a simple enemy in a fixed arena.

## Phase 4 --- Handcrafted environment

-   Forgotten Forest visual blockout.
-   Modular rooms.
-   Landmark prototype.
-   Trap and physics puzzle.
-   Breakable wall.
-   Movable block.

**Gate:** Complete one handcrafted playable route before procedural
generation.

## Phase 5 --- Procedural generation

-   Run seeds.
-   Room graph.
-   Path generation.
-   Landmark placement.
-   Encounter placement.
-   Reward placement.
-   Generation validation.
-   Reproducible bug reports using seeds.

**Gate:** Generate and validate multiple runs. Confirm all required
paths and rewards are reachable.

## Phase 6 --- Roguelite progression

-   Inventory.
-   Equipment.
-   Run rewards.
-   Death rules.
-   Permanent progression.
-   SaveGame and load.
-   Versioning.

**Gate:** Test victory, death, restart and save persistence.

## Phase 7 --- Boss and story

-   Ancient Guardian.
-   Boss phases.
-   Boss telegraphs and arena.
-   Sanctuary flow.
-   Minimal story introduction and discoveries.

**Gate:** Complete the prototype expedition from Sanctuary to boss and
back.

## Phase 8 --- Mobile optimization

-   CPU/GPU/physics profiling.
-   Scalability.
-   Memory.
-   Thermals.
-   Battery.
-   Android device testing.
-   iOS device testing.

**Gate:** Report measured performance on named test devices and list
remaining bottlenecks.

------------------------------------------------------------------------

# 16. Explicitly postponed

Do not implement these in the initial prototype unless the user changes
scope:

-   Multiple realms.
-   Huge open-world city.
-   Multiplayer or co-op.
-   Online accounts or cloud backend.
-   Dozens of weapons.
-   Long cinematics.
-   Fully destructible buildings.
-   Fully procedural terrain.
-   Crafting and trading.
-   Monetization/live-service systems.

------------------------------------------------------------------------

# 17. Decisions still open

Do not silently decide these. Use temporary placeholders only when
needed and label them clearly.

1.  Final game title.
2.  Protagonist identity and motivation.
3.  Detailed story and lore.
4.  Specific mythological traditions, texts or characters to draw from.
5.  Art style and exact visual fidelity.
6.  Minimum supported Android/iOS device specifications.
7.  Final FPS and graphics tiers after profiling.
8.  Final weapon roster.
9.  Astra ability progression.
10. Whether checkpoint reward banking exists.
11. Exact stamina/resource design.
12. Development timeline and budget.
13. Final realm names and total realm count.

------------------------------------------------------------------------

# 18. Required reporting format

At the end of every inspection or implementation phase, report using
this structure:

## Status

-   Phase:
-   Result: Not started / In progress / Passed / Blocked.
-   Approval received: Yes / No.

## What was inspected or changed

List exact files, assets, settings and systems. Distinguish inspected
items from modified items.

## Build and test results

-   Build command:
-   Build result:
-   Tests run:
-   Test results:
-   Device/editor validation:
-   Performance measurements, if relevant:

## Risks and issues

List errors, warnings, assumptions, compatibility concerns and
unfinished work.

## Next proposed step

State only the next phase or task. Explain what approval is needed
before proceeding.

Never hide failed tests or unresolved errors.

------------------------------------------------------------------------

# 19. First message Claude should produce

After reading this document, do **not** begin implementation.

First respond with:

1.  A short confirmation of your understanding of the game.
2.  A clear statement that you will inspect before modifying.
3.  A read-only inspection plan.
4.  The exact project files/folders/settings you intend to inspect.
5.  Any commands you intend to run and whether they are read-only.
6.  Any risks or missing information.
7.  A promise to return an inspection report and wait for approval
    before changes.

Then perform only the safe, read-only inspection that the user has
authorized. Do not create files, edit settings, install plugins,
generate assets or change project structure during this first
inspection.

------------------------------------------------------------------------

# 20. Guiding principle

Build in this order:

**Character → Camera → Physics → Combat → Handcrafted Arena → Procedural
Generation → Progression → Complete Realm → Mobile Optimization.**

Build a small, polished, replayable experience with excellent movement,
satisfying combat, convincing but controlled physics and reliable
procedural generation. Expand the world only after the foundation works.

**The user's approved design decisions take priority over assumptions
made by the coding agent. When in doubt, inspect, explain and ask before
changing.**
