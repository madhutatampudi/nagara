---
paths:
  - "Nagara/Source/Nagara/Combat/**/*.{h,cpp}"
  - "Nagara/Source/Nagara/World/**/*.{h,cpp}"
  - "Nagara/Source/Nagara/Physics/**/*.{h,cpp}"
  - "Nagara/Source/Nagara/Nagara*.{h,cpp}"
---

# NAGARA gameplay code rules

Adapted from Claude Code Game Studios `gameplay-code.md` and `engine-code.md` (MIT) for this project.

- **Tunable values are properties, not literals.** Damage, timings, distances and chances are `UPROPERTY(EditAnywhere)` on the component, actor or data asset (`UNagaraComboData`), with a comment saying what the number means and its unit. A bare number in logic needs a reason.
- **Rules are pure functions.** Anything that decides an outcome (combo transitions, block and dodge resolution, poise, trap timing, run layout) lives in a namespace of free functions with no actor access (`NagaraCombat`, `NagaraWorld`, `NagaraRun`), so it can be unit tested without a world.
- **Frame-rate independence.** Every time-dependent calculation uses delta time or world time.
- **Gameplay does not reach into UI.** State is exposed through getters and delegates; `ANagaraHUD` reads it. Gameplay code never draws or includes HUD headers.
- **Systems talk through small interfaces** (`INagaraCombatTarget`, `INagaraActivatable`, `INagaraImpactReceiver`), not concrete classes, when the caller does not need the concrete type.
- **Unreal object rules:** `TObjectPtr` and `UPROPERTY()` for every UObject reference that must stay alive, `TWeakObjectPtr` for references that may die, `NewObject`/`CreateDefaultSubobject` only, engine containers only.
- **Physics stays cheap.** Animation-driven combat with physics reactions; ragdolls and debris go through `UNagaraPhysicsSubsystem` budgets; no per-frame allocation in `Tick`.
- **Template code is left alone.** Files under `Variant_*` are the engine template; extend them from `Nagara*` classes rather than editing them.
- **Every behaviour change is checked in the running game**, not only compiled: a unit test for the rule, and a scripted check stage (`-NagaraCombatCheck`, `-NagaraRouteCheck`, `-NagaraRunCheck`) for the behaviour. A check must look at the real effect (the door has risen), not the flag that requested it.
- **Placeholders are labelled.** Names invented for a prototype level or pickup are marked as placeholders in a comment; they are never story canon.
