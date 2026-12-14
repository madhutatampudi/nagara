# Performance: budget and measured numbers

Dev and target machine: laptop, Ryzen 7 6800H, RTX 3050 Ti 4 GB, 16 GB RAM, 1080p-class window. The laptop
throttles after hours of load, so numbers are taken on a fresh machine where possible.

## Budget

| Metric | Budget | Source | Status |
|---|---|---|---|
| Frame rate | **30 FPS, held** (cap; checks pass at 28 or more) | Owner, 2026-11-16 (dark forest look); `ANagaraGameMode::FrameRateCap`, `NagaraWorld::PerfGoalFps` | In force |
| Frame rate, older target | 60 FPS at 1080p on High | `Docs/Decisions.md` (2026-11-12), project prompt | **needs-decision**: superseded by the 30 cap in practice, never formally retired |
| Video memory | Under the engine's GPU budget (3368 MB on this card), 0 MB over; loop 2 within +10% of loop 1 | Map check `VideoMem` stage | In force |
| World build time | Under 5000 ms (open world) | Map check `Layout` stage | In force (level 1 flakes at the limit, see below) |
| Level load time | **PLACEHOLDER: no budget set.** Owner to choose | none | needs-decision |
| System RAM | **PLACEHOLDER: no budget set, not measured** | none | needs-decision |

Because the game is capped at 30, a pass at 30/30/30 shows no headroom. Uncapped numbers (`-NagaraFrameCap=0`) have
not been measured on the current build.

## Measured: latest (2026-12-13, branch `ue59` + snapshot-setup, editor `-game`, world 1, map check)

| Metric | Run 1 | Run 2 |
|---|---|---|
| FPS at start / middle / goal | 30 / 30 / 30 | 30 / 30 / 30 |
| Video memory peak, loop 1 / loop 2 | 2323 / 2032 MB (0 over) | 2330 / 2002 MB (0 over) |
| World build, level 1 / level 2 | 5462 ms (FAIL) / 3114 ms | 4829 ms (PASS) / 2589 ms |
| LoadMap, level 1 / level 2 / after death (includes generation) | 12.7 s / 9.1 s / not read | 8.4 s / 4.7 s / 6.7 s |
| City street walk | 120 m in 31.7 s, worst stall 0.4 s | same |
| Map check | 27/29 (Layout over 5000 ms; Sightlines FAIL, known, see below) | 28/29 (Sightlines only) |

## Measured: packaged build (2026-12-09, M0, Development, `Build/Windows/Nagara.exe`)

- Map check world 1 seed 1234: 24/25 (Layout 5822 ms, the same build-time flake).
- 30 / 30 / 30 FPS; city walk 29 FPS average.
- Video memory peak 2672 MB, 0 over (the November package was 500 MB over).

## Known issues

- **Level 1 world build time** sits right at the 5000 ms limit: 4.8-5.8 s across recent runs, so it fails about
  half the time (it was called a "first build after a code change" flake, but run 2 here was also a first run after
  a rebuild and passed at 4829 ms). Level 2 builds in 2.6-3.1 s. Worth a performance issue.
- **Sightlines** (not performance, but in the same check): 27.5% of view rays run past 100 m (limit 20%), longest
  600 m (limit 400 m). Known since lively land task 4; open landscape work.

Sources: root `CHANGELOG.md`, `Docs/OpenChecks.md` (C100), `Nagara/Saved/Profiling/NagaraMapCheck_*.csv`.
