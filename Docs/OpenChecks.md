# Open checks: everything owed, run or skipped

The owner asked for every test, seed run, check and back-test that was skipped or forgotten to be tracked here and done. Read it at the start of each session.
- When a check is run, move it to **Done** with the date and the result, including failures.
- When work skips a check, add it under **Owed** in the same change.

Newest items first within each list.

## Owed

| # | Check | Why it is owed | Command / how |
|---|---|---|---|
| C1 | Map v2 task 7: the v2 map check (layout, reach, walk, tile borders, FPS, nav lag) | Not written yet | `Docs/Plans/2026-11-14-map-v2-part1-ground.md` task 7 |
| C2 | Map v2 task 8: the 100-seed pool and previews | Not written yet | Plan task 8 |
| C3 | v2 level frame rate with all content in | Only bare terrain was measured (99–107 FPS) | Part of C1 |
| C4 | Stutter: render-thread and GPU spikes of 60–120 ms while moving | Open failure; also present with streaming off. Varies from run to run | Re-measure on a quiet machine or in a cooked build; compare with the old level |
| C5 | v2 navigation box lag (time from a box move until navigation settles) | Design risk, not measured | Part of C1 |
| C6 | v2: plants on slopes float or sink a little; a strip of sky shows past the world's edge; sparse, savanna-like forest | Seen in screenshots | Map v2 part 2 |
| C7 | The validator passes all 100 seeds, so the pool will reject nothing | It only checks the ground so far | Overlap and placement checks in part 2 |
| C8 | Marketplace not yet seen in the running level | The screenshot stop landed on a hall | `-NagaraShot` on a seed whose house clearing holds the market |
| C9 | Great Tree (Asset 001): frame rate, and the owner's approval | Still a blockout, about 9 m over its height target, gaps between stem feet | `Test/Lvl_GreatTree` with `-NagaraTreeShot`, plus an FPS reading |
| C10 | Human play test of the open level (v1 and v2) | Only scripted checks so far | The owner, or a long manual session |
| C11 | Hero walking over the v2 bridge or ford crossings | The bridge is not placed yet (part 2) | After part 2 |
| C13 | Intermittent frame-rate dip on the old level: seed 7 once read 34 FPS at the start (72–73 on every other run) | Seen once, 2026-11-14, right after a build. Likely machine load, as with C4 | Keep an eye on it: re-run Perf whenever it fails once |

## Done

| Date | Check | Result |
|---|---|---|
| 2026-11-14 | **C12 fixed**: old level, seed 7, Ramp stage | Cause found by tracing. The start chunk's Sacred Tree terrace (8.6 m across) covered the foot of the start ramp, so the check began 1.3 m up on the terrace. The tree now takes the first corner clear of every ramp keep-out. Seed 7: 15/15 at 72/72/81 FPS (one earlier run read 34 FPS at the start, C13). Seed 1234: 15/15 |
| 2026-11-14 | Old map check, seed 7 (rerun) | 14/15 again; Ramp FAIL repeats (C12) |
| 2026-11-14 | Combat check | 13/13 passed |
| 2026-11-14 | Route check (`Lvl_ForgottenForest`) | 17/17 passed, 98–100 FPS |
| 2026-11-14 | Run check (6 runs) | 31/31 passed, 101–107 FPS |
| 2026-11-14 | Old map check, seed 7 | 14/15: Ramp FAIL (C12). Perf 73/72/83 FPS |
| 2026-11-14 | Old map check, seed 1234, after the v2 generator changes | 15/15, 74/69/84 FPS. The old level is unaffected by v2 |
| 2026-11-14 | Blueprint compile | 0 errors, 0 warnings, 0 failed to load |
| 2026-11-14 | Unit tests after map v2 task 6 | 39/39 passed |
| 2026-11-14 | Terrain check on `Test/Lvl_TerrainTest` | 4 of 5: Spawn, NavPath, Walk and Fps pass; TileBorders fails (see C4) |
| 2026-11-14 | Old map check, seed 1234, after the buildings | 15/15 at 62–75 FPS |
