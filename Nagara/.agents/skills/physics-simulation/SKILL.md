---
name: physics-simulation
description: Use when choosing, integrating, tuning or debugging game physics - PhysX 5 (incl. Flow/Blast), NVIDIA Warp, Jolt, Bullet, Box2D v3, Rapier, MuJoCo, Unreal Chaos, Godot Jolt, Unity PhysX. Covers solvers, broadphase, CCD/tunnelling, substepping, fixed timestep + interpolation, determinism (lockstep, rollback), networked physics, ragdolls, vehicles, destruction and performance traps.
---

# Physics simulation for games

Game physics is a **believability engine, not a science engine**. A senior physics programmer's first questions are "what must be stable, what must be deterministic, and what is the frame budget?", not "which engine is most accurate?".

## Ask first (max 5)
1. Engine and target platforms (PC only? consoles? mobile/WASM? mixed CPU archs like x64 + ARM)?
2. Multiplayer? If yes: server-authoritative snapshots, client prediction, lockstep, or rollback?
3. What physics is *gameplay* (affects outcomes) vs *cosmetic* (debris, cloth, ragdoll after death)?
4. Body counts at peak (10? 1,000? 50,000 debris?) and the physics ms budget per frame.
5. 2D or 3D, and any special needs: vehicles, ragdolls, destruction, fluids/smoke, robotics/RL.

## Pick the engine (opinionated)
| Need | Default pick | Why / source |
|---|---|---|
| Unreal project | **Chaos** (built in) | Integrated with networking modes, vehicles, destruction ([Epic: Physics](https://dev.epicgames.com/documentation/en-us/unreal-engine/physics-in-unreal-engine)). Don't fight the engine by bolting on another one unless you have a measured reason. |
| Custom C++ 3D engine, consoles, big streaming worlds | **Jolt** | Guerrilla moved Horizon Forbidden West from a commercial engine to Jolt and "saved memory, executable size and were able to double our simulation frequency while using less CPU time" ([Guerrilla talk page](https://www.guerrilla-games.com/read/architecting-jolt-physics-for-horizon-forbidden-west)). Built for multithreaded game-object updates and streaming ([repo](https://github.com/jrouwe/JoltPhysics), [docs](https://jrouwe.github.io/JoltPhysics/)). |
| Godot 3D | **Jolt** module (Godot 4.4+) | Officially documented alternative to Godot Physics; check the doc's list of behavioural differences before switching ([Godot docs](https://docs.godotengine.org/en/stable/tutorials/physics/using_jolt_physics.html)). |
| 2D, any engine/custom | **Box2D v3** | v3 rewrote the solver ("Soft Step"), continuous collision, multithreading and SIMD; Catto reports v3 "more than twice as fast as v2.4" ([release post](https://box2d.org/posts/2024/08/releasing-box2d-3.0/), [repo](https://github.com/erincatto/box2d)). |
| Rust / Bevy / WASM, need cross-platform determinism | **Rapier** | `enhanced-determinism` feature gives cross-platform determinism on IEEE-754 targets incl. WASM ([Rapier determinism](https://rapier.rs/docs/user_guides/rust/determinism/), [repo](https://github.com/dimforge/rapier)). |
| Unity | Built-in **PhysX** (3D) / Box2D (2D) | Turn on Rigidbody interpolation for anything the camera follows ([Unity docs](https://docs.unity3d.com/Manual/rigidbody-interpolation.html)). |
| GPU particles, smoke/fire, destruction tooling, robotics/digital twins | **PhysX 5 SDK** (open source, repo also ships `flow` and `blast`) | Flow = GPU sparse-grid fluid (smoke/fire), Blast = destruction/fracture ([NVIDIA-Omniverse/PhysX](https://github.com/NVIDIA-Omniverse/PhysX), [PhysX 5 docs](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/index.html)). |
| Research, ML-trained controllers, differentiable sim | **MuJoCo** or **NVIDIA Warp** | MuJoCo targets robotics/biomechanics accuracy ([overview](https://mujoco.readthedocs.io/en/stable/overview.html), [repo](https://github.com/google-deepmind/mujoco)); Warp is a Python framework for GPU simulation kernels ([repo](https://github.com/NVIDIA/warp)). Use them to *train* locomotion offline, not as your shipping gameplay physics. |
| Legacy / existing codebase | **Bullet** | Mature, widely embedded ([repo](https://github.com/bulletphysics/bullet3)); for new projects prefer Jolt (3D) or Box2D v3 (2D). |

## Core concepts a senior dev checks first

### 1. Fixed timestep + interpolation (non-negotiable)
- Step physics at a fixed `dt` (e.g. 1/60 s; 1/120 for fast vehicles) using an **accumulator**; render by **interpolating** between the previous and current physics states with `alpha = accumulator / dt` ([Gaffer On Games: Fix Your Timestep](https://gafferongames.com/post/fix_your_timestep/)).
- Clamp frame time going into the accumulator (e.g. max 0.25 s) to avoid the **spiral of death** where slow frames cause more steps, causing slower frames (same article).
- Gameplay code that reads physics state must run in the fixed step (Unity `FixedUpdate`, Godot `_physics_process`). Camera follow reads the **interpolated** transform, or you get jitter at 144 Hz.
- **Agent rule:** never multiply forces by a variable render `deltaTime` inside a fixed step. That's the most common AI-generated physics bug.

### 2. Solver, iterations, substepping
- Iterative solvers run a fixed number of iterations; "in game physics there are typically 4 to 8" ([Catto, Solver2D](https://box2d.org/posts/2024/02/solver2d/)). More iterations is the *expensive* fix for wobbly stacks and stretchy joints.
- **Substepping** (smaller internal steps with soft constraints) usually beats more iterations for stiff stacks, chains and high mass ratios. That's why Box2D v3 moved to its Soft Step solver ([release post](https://box2d.org/posts/2024/08/releasing-box2d-3.0/)). Unreal exposes physics substepping in Project Settings ([Epic: substepping](https://dev.epicgames.com/documentation/en-us/unreal-engine/physics-substepping-in-unreal-engine)).
- Mass ratios above about 10:1 between touching bodies cause jitter in every engine. Fix it in the content (heavier props, lighter players) before adding iterations.

### 3. Broadphase and sleeping
- The broadphase (BVH or sweep-and-prune) is cheap until you **teleport** or **spawn** thousands of bodies in one frame. Batch adds, and pre-place streamed bodies before activation. Guerrilla's talk names streaming-in data as the bottleneck that pushed them to Jolt ([Guerrilla](https://www.guerrilla-games.com/read/architecting-jolt-physics-for-horizon-forbidden-west)).
- **Sleeping** is your biggest performance win. Things that keep everything awake: tiny constant forces, animated kinematic platforms touching piles, and scripts that set velocity every frame.

### 4. CCD / tunnelling
- Fast, thin things (bullets, swords, small physics props, fast vehicles against thin walls) tunnel. Options, cheapest first: thicker colliders; raycasts or shape-casts for projectiles (don't simulate bullets as rigid bodies); speculative CCD; sweep or raycast CCD on specific bodies only ([PhysX: Advanced Collision Detection](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/AdvancedCollisionDetection.html); [Catto GDC 2013, Continuous Collision PDF](https://box2d.org/files/ErinCatto_ContinuousCollision_GDC2013.pdf), [GDC Vault](https://www.gdcvault.com/play/1017644/Physics-for-Game-Programmers-Continuous)).
- Box2D v3's hybrid speculative/time-of-impact CCD "seems to prevent almost all dynamic versus static tunneling", while dynamic-vs-dynamic "bullets" are "not as robust" ([release post](https://box2d.org/posts/2024/08/releasing-box2d-3.0/)). Even a good engine needs a design workaround for fast-vs-fast.
- Turning CCD on for *everything* is a performance trap. Enable it per body.

### 5. Determinism: decide early, test in CI
- **Local determinism** (same build, same machine, same inputs, same insertion order) is the default in Rapier and achievable elsewhere ([Rapier](https://rapier.rs/docs/user_guides/rust/determinism/)). **Cross-platform determinism** needs explicit work:
  - Jolt: `CROSS_PLATFORM_DETERMINISTIC` CMake option, "approximately 8% slower". Contact callbacks and active-body lists arrive in non-deterministic order, so sort them if your logic depends on order ([Jolt docs](https://jrouwe.github.io/JoltPhysics/)).
  - Box2D v3: cross-platform deterministic on x64 and ARM across MSVC, GCC and Clang. It requires disabling FMA contraction (`-ffp-contract=off`) and controlling trig functions. Catto says fixed-point is no longer necessary for this ([Box2D determinism](https://box2d.org/posts/2024/08/determinism/)).
  - Rapier: `enhanced-determinism` feature; incompatible with `simd8`; IEEE-754-2008 targets only ([Rapier](https://rapier.rs/docs/user_guides/rust/determinism/)).
- "Determinism is a brittle feature... Code changes can break it. Compiler versions can break it." Catto runs a hash-of-transforms test in CI on every PR ([Box2D determinism](https://box2d.org/posts/2024/08/determinism/)). **Copy this:** a scripted scene plus a hash of final state, run per platform in CI.
- Background on float determinism pitfalls: [Gaffer: Floating Point Determinism](https://gafferongames.com/post/floating_point_determinism/).

### 6. Networked physics
- Three models ([Gaffer: Networked Physics intro](https://gafferongames.com/post/introduction_to_networked_physics/)):
  - **deterministic lockstep:** send only inputs; needs determinism; latency equals the slowest peer;
  - **snapshot interpolation:** server sends state; robust; bandwidth-heavy;
  - **state sync with prediction:** a mix of the two.
- Unreal Chaos ships three modes ([Epic: Networked Physics Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networked-physics-overview)):
  - **Default:** velocity correction; "does not handle interactions gracefully".
  - **Predictive Interpolation:** for server-authoritative Actors the client can push.
  - **Resimulation:** client forward-predicts about half an RTT ahead, rewinds and resimulates on mismatch, then smooths the visual snap. Use it for physics Pawns.
- Senior rule: keep **cosmetic physics client-only** (debris, ragdolls after death, cloth). Replicating them wastes bandwidth and creates desync arguments nobody wins.

### 7. Ragdolls and vehicles
- **Ragdolls:** use few bodies (about 10-15), capsule colliders, conservative joint limits, and no self-collision between adjacent bones. Blend from animation by matching velocities on activation. Put ragdolls to sleep aggressively and despawn or freeze them after N seconds. Powered or active ragdolls (motors driving toward animation poses) cost far more tuning time than you think. Prototype them first.
- **Vehicles:** use a raycast or shape-cast wheel model (not wheel rigid bodies), run at a higher fixed rate or with substeps, and tune tyre friction curves and the centre of mass (lower it) before anything else. Unreal's Chaos Vehicles plugin documents the setup ([Epic: Chaos Vehicles](https://dev.epicgames.com/documentation/en-us/unreal-engine/chaos-vehicles-in-unreal-engine)). Arcade feel is usually authored forces layered on top of physics, not "more realism".

## Performance traps checklist
- [ ] Physics budget written down (e.g. 2-3 ms of a 16.6 ms frame) and profiled on min-spec hardware.
- [ ] Mesh colliders only on static geometry; dynamic bodies use primitives or convex hulls.
- [ ] Collision layers/filters set so debris doesn't test against debris.
- [ ] Projectiles are casts, not rigid bodies.
- [ ] Sleeping works: count awake bodies in a debug overlay.
- [ ] No per-frame `SetTransform` or teleports on simulated bodies (this breaks contacts and wakes islands). Use kinematic bodies for animated movers.
- [ ] Spawns are batched or staggered across frames; streamed cells pre-create bodies before activation.
- [ ] CCD is enabled per body, not globally.
- [ ] Determinism test in CI if multiplayer uses lockstep or rollback.
- [ ] Interpolation is on for camera-followed bodies.

## Common AI-agent mistakes to block
- Variable `deltaTime` inside fixed-step physics code; forces applied in `Update` instead of `FixedUpdate`.
- "Fixing" jitter by raising solver iterations to 50 instead of fixing mass ratios or using substeps.
- Claiming float math is "deterministic" across machines without engine flags and a CI hash test.
- Suggesting PhysX GPU or Flow for a game whose players may not have NVIDIA GPUs, without a CPU fallback.
- Using MuJoCo or Warp as runtime game physics for a consumer game.

## Example prompts
- "Our Godot 4 roguelike's knockback feels floaty and enemies tunnel through thin walls at high speed. Audit our physics process, recommend CCD vs shape-cast fixes, and give exact settings."
- "We want 4-player online co-op with physics props. Compare Unreal Chaos Predictive Interpolation vs Resimulation for our case and list which props should be client-only cosmetic."
- "Write a fixed-timestep loop with accumulator, clamp and interpolation for our custom C++ engine, plus a determinism hash test we can run in CI."
- "Profile plan: our 3,000-debris explosion drops to 30 fps. List what to measure and the order of fixes."
