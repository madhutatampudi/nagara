---
name: aaa-studio-mindset-and-workflow
description: Use when planning or running a game project like a professional studio - pre-production, prototypes vs vertical slice, greybox/blockout, milestones (first playable, alpha, beta, gold), content pipelines and DCC tools, technical/performance budgets, the art-tech handshake, playtesting cadence, scope cuts, crunch avoidance, version control (Perforce, Git LFS), and how solo or small teams should adapt AAA practice.
---

# AAA studio mindset and workflow (adapted for small teams)

Big studios don't succeed because they have more people. When they succeed, it's because they **find the game before they mass-produce content**, and they stop production problems from compounding. When they fail, the postmortems tell the same story: production started before the game was found.

## Ask first (max 5)
1. Team size and roles (solo? 3-person? artists?). Timeline and funding runway?
2. Where is the project: idea, prototype, vertical slice, production, or post-launch?
3. Engine, DCC tools (Blender, Maya, Houdini, Substance) and current version control?
4. Target platforms and the performance target (fps, resolution, min-spec)?
5. What's the one-sentence core experience (the "pillar") everyone can repeat?

## The phases, and what "done" means for each
| Phase | Goal | Exit criterion (be strict) |
|---|---|---|
| **Concept / prototypes** | Find the fun cheaply | A throwaway build where strangers want "one more go" at the core loop. Code quality is irrelevant. |
| **Pre-production** | Prove the game *and* the pipeline | A **vertical slice** (one level or one run at shippable quality: art, audio, UI, performance on target hardware), plus a working asset pipeline and budgets. |
| **Production** | Mass-produce known-good content | Content follows proven templates. No new core mechanics without a formal cut-or-slip decision. |
| **Alpha** | Feature complete | Every feature in, playable end to end; placeholder content allowed. |
| **Beta** | Content complete | Only bug fixing, tuning and polish. |
| **Release / gold** | Ship | Cert/submission passed; day-one patch planned. |
Phase vocabulary (pre-production, first playable, alpha, beta, gold master) follows common industry usage ([Wikipedia: Video game development](https://en.wikipedia.org/wiki/Video_game_development)).

## Postmortem evidence: what goes wrong
- **Pre-production that never finds the game.**
  - Anthem was "in development for nearly seven years but didn't enter production until the final 18 months". It was "mostly built over the course of its final year, which led to lengthy crunch hours". Staff described a belief in "BioWare magic": "with enough hard work—and enough difficult crunch—it'll all come together" ([Kotaku: How BioWare's Anthem Went Wrong](https://kotaku.com/how-biowares-anthem-went-wrong-1833731964)).
  - Lesson: a pretty E3-style demo is not a vertical slice. It must prove the *loop*, not the trailer.
- **Prototyping systems instead of the experience.**
  - Klei's Mark of the Ninja built elaborate fire propagation and reactive AI for months, "but the problem was that none of it was any fun". When they changed direction, "we ended up wasting large amounts of art and animation".
  - Late mechanics (air-dash, time-stop) were cut after heavy investment, and the shipped teleport arrived "two or three months before we went into certification".
  - Their only complaint about playtesting: "we didn't start our playtests early enough" ([Klei postmortem](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-)).
- **Budgets deferred until the end.** TimeShift hit severe memory and load-time problems late, worked for months at "sub-optimal framerates", and underestimated the testing scope for multiplayer ([TimeShift postmortem](https://www.gamedeveloper.com/design/postmortem-saber-interactive-s-i-timeshift-i-)).
- **Untested launch.**
  - Binding of Isaac shipped with save bugs and progression-blocking bugs: "it was the day-one buyers that ended up fully testing Isaac for us". With 100 items, 70% of them stacking, there were too many combinations to test by hand.
  - The engine choice (Flash AS2) capped performance and controller support ([Isaac postmortem](https://www.gamedeveloper.com/business/postmortem-mcmillen-and-himsl-s-i-the-binding-of-isaac-i-)).
- **The last 10%.** Derek Yu: "Remember that the last 10% is the last 90%. You're never as close to being finished as you think you are" ([Spelunky book excerpt](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)).

## What works
### Greybox / blockout first
- "You can't playtest a design document or a layout sketch, but you can playtest a blockout" ([The Level Design Book: Blockout](https://book.leveldesignbook.com/process/blockout)). Lock **metrics** first: player height, jump distance, door width, cover height. Then block out, playtest, and only then do art passes.
- Art never touches a space until its blockout has passed a playtest with someone who didn't build it.

### Milestone cadence
- Supergiant moved Hades to a **monthly milestone cadence**: major code changes early in the month, then code lock, then data-driven content (narrative events, VO) continues, then testing, bug fixing, polish and a playtest. Their earlier three-year projects used milestones of "two-and-a-half or three months" that were "somewhat more nebulous" ([Game Developer: Supergiant's Hades dev process](https://www.gamedeveloper.com/design/supergiant-s-fourth-outing-i-hades-i-introduces-a-more-mature-organized-dev-process)).
- Small-team version: 2-4 week milestones, each ending in a **playable build someone else plays**, with a written "what we learned / what we cut" note.
- Supergiant also limited platforms during Early Access because patching many platforms at once "is not a skillset that we possess as a small team" (same source). Scope platforms like you scope features.

### Budgets: the art-tech handshake
Agree these in pre-production and write them in the repo (e.g. `docs/budgets.md`):
- [ ] Frame budget per system: game thread, render thread, GPU, physics, AI, audio.
- [ ] Memory budget per platform: textures, meshes, audio, streaming pool.
- [ ] Per-asset limits: triangle counts per LOD, texture sizes per class (hero, prop, background), materials per mesh, bones per character.
- [ ] Naming conventions, pivot/scale/units, export presets. One canonical Blender/Maya-to-engine export path, ideally automated (see `character-mapping-blender-unreal`).
- [ ] An **automated validator** that rejects assets breaking the budget on import or commit. Budgets nobody enforces aren't budgets.
- [ ] Performance captures on target hardware every milestone (see `level-streaming-and-performance`).

### Playtesting cadence
- Klei ran playtests **twice a week** with strangers recruited from Craigslist, and still wished they'd started earlier ([Klei](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-)).
- Default: weekly internal playtests from the first prototype; external playtests with fresh players from the vertical slice onwards; telemetry from the first external test (see `roguelike-loop-design` for metrics).

### Scope cuts (how seniors cut)
- Cut **breadth before depth**: fewer biomes, enemies or weapons at full quality beats more at half quality.
- Decide cuts at milestone reviews, not in a panic at alpha. Keep a visible "cut list" so nobody reopens it silently.
- Any new mechanic after pre-production needs answers to three questions: what does it replace, what does it cost across art, audio, UI, QA and localisation, and what slips?

### Crunch
- The IGDA's 2004 white paper documented that "long hours are endemic" ([IGDA Quality of Life 2004](https://www.igda.org/resources-archive/quality-of-life-in-the-game-industry-challenges-and-best-practices-2004/)). Klei, after crunching on Shank, chose to slip Mark of the Ninja by about 3-4 months for polish rather than crunch ([Klei](https://www.gamedeveloper.com/design/classic-postmortem-klei-entertainment-s-i-mark-of-the-ninja-i-)). LocalThunk describes being "in super crunch mode" before Balatro's launch, with health consequences ([Balatro timeline](https://localthunk.com/blog/balatro-timeline-3aarh)).
- Senior take: crunch is a **scheduling bug report**. It means pre-production ended without the game being found, or scope wasn't cut at milestones.

### Version control
- **Perforce (Helix Core):** the AAA default for large binaries, exclusive checkout (file locking) on unmergeable assets, and Unreal's built-in integration ([Epic: Perforce with Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-perforce-as-source-control-for-unreal-engine), [P4 user guide](https://www.perforce.com/manuals/p4guide/Content/P4Guide/Home-p4guide.html)).
- **Git + Git LFS:** fine for small teams. Track binaries (`.uasset`, `.fbx`, `.png`, `.wav`) with LFS, use LFS file locking for unmergeable assets, and watch hosted storage and bandwidth quotas ([Git LFS](https://git-lfs.com/), [GitHub: About Git LFS](https://docs.github.com/en/repositories/working-with-files/managing-large-files/about-git-large-file-storage)).
- Either way: CI builds every commit, a "known good build" tag every day, and never let an AI agent commit binary assets or mass-reformat files without review.

## Small-team adaptation (what to keep, what to skip)
- **Keep:** vertical slice before content production; written budgets; blockouts; a milestone build cadence; playtesting with strangers; a cut list; automated asset validation; CI builds.
- **Skip:** heavyweight GDDs (keep a one-page pillar doc plus living tuning sheets); multi-layer approval chains; large up-front content plans.
- **Lean on data-driven content** so designers and writers keep working after code lock (the Supergiant pattern).

## Agent rules
- Before writing code, ask which phase the project is in. Prototype code can be hacky; production code needs tests and budgets.
- Refuse to generate a large content batch (50 enemies, 30 levels) before the vertical slice is signed off. Propose 3 at full quality instead.
- Every task closes with: what changed, the perf impact measured on target, and what to playtest next.

## Example prompts
- "We're a 3-person team, 14 months of runway, a roguelike in Godot. Draft our phase plan with strict exit criteria, 3-week milestones and a cut list template."
- "Write docs/budgets.md for a stylised 3D PC game at 60 fps on a GTX 1660-class GPU, plus an import validator script for Blender exports."
- "Review our vertical slice plan against the Anthem and Mark of the Ninja postmortem lessons; list what's missing."
- "Set up Git LFS with locking for our Unreal project, and explain when we'd outgrow it and need Perforce."
