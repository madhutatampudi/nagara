# World 1 integration notes

Local work on `codex/world1-visual-combat-pass`. The original Claude worktrees remain separate. The local player shortcut is [Play World 1 Story](../../Tools/Play%20World%201%20Story.bat). Use the ordinary World 1 shortcut to omit the proposed dialogue. This shortcut targets the compiled UE 5.9 editor game, not the old packaged build.

## Narrative review

**Quick route for review**  In the preview, press the console key (~) and enter `nagara.Mission rescue start` to jump to the worker. Use the interaction prompt to free them. Use `nagara.GoBoss` to reach the hall entrance. For a bridge start, add `-NagaraPreviewBridge` to the preview arguments. No developer commands are needed for a normal run.

**Warrior** wants to know who tends the fire. He needs to listen before asking anyone to rebuild. He knows how the crossing is made and cannot say why. Use direct verbs, measured breaths, an occasional practical question. He should sound surprised by his own hands. Never declaim a prophecy.

**Bridge worker** wants enough space to stand up. They need a say in what happens to their work. The unsaid question is whether this stranger will treat them as hired hands. Under threat, short commands. Once safe, precise craft words and one very dry joke. Cast for timing. The idle mannequin is a blocking aid.

**Surveyor** wants a clean bearing. They need another pair of hands and dislike admitting it. Count in short groups. Give the player time to hear the instrument. This role is for the proposed waterfall scene only.

**Table read**  Record the quiet and alarm versions into the same follow-up. Leave 250 ms between subtitle cues. Keep the onset of each word clear of the last hit. Allow extra space for translation. Use separate speaker labels and stable IDs. The durations in the sheet are reading targets until performances are recorded. Do not record new lines until the owner approves the proposal.

**Continuity test**  In a fresh World 1 visit, cross before the rescue for BR01 or rescue before crossing for BR02. Free the worker without waking anyone for RE01 or raise the alarm for RE02. Each path should play RE03 then RE04 once. Clear the hall without a rescue for HA01 or after a rescue for HA02. Cross back and verify silence. Turn off subtitles and make sure the objective and mission results still appear. Load another world and verify the proposal stays off.

## Audio provenance

The preparation script names the six local source packs and their edits. The [Fab listing for 100 RPG Fantasy SFX Pack](https://www.fab.com/listings/f5d46546-03be-4b15-886d-d5c847b935c5) identifies Erwin's Studio. The attribution designation comes from Claude's handoff. The public listing did not display the exact licence grant. Confirm each acquired licence, version and required links before distribution. Raw packs stay local. No purchases, generated performances or cloud jobs.

## Baseline

Claude's fixed build 5bc6f9f compiled in Game_claude. The first 96 of 169 discovered tests passed. The run was stopped during World.Biome.EndsSound to free the machine for integrated checks. The partial log is Saved/Logs/ClaudeBaseTests.log. Do not count the other tests as passes.

## Integrated results

**Arena repeat, 16 December.** The full arena returned 73/79 then 75/79. Both runs failed AstraSerpent (zero damage and push), AstraStorm (only shockwave damage and two props moved) and Hit_Heavy (one frame and zero sweeps). ChargedGuardBrk, GuardBrkOpens and CrowdFinisher failed only in the first run. CrowdResumes failed in the repeat after a successful execution. Review the staged ability and hit timing checks before changing gameplay. Compare `Saved/Review/Story_20261215_234844/Combat-1/game.log` and `Saved/Review/Story_20261215_235930/Combat-1/game.log`.

Build UE 5.9 succeeded. The first combined attempt encountered stale header errors during an edit. Rebuilding with the completed headers resolved them. The 45 focused automation tests passed before the river-start timing fix. The build and live checks below include that fix. Source logs are local to this workstation under `Saved/Logs/World1CombinedTests.log`, `Saved/Logs/World1AudioImport.log` and `Saved/Review/Story_20261215_234844/`.

| Test | Observed |
|---|---|
| Source and writing | The book builder checked 12 cue IDs, speaker labels, durations and text against C++. The 11 additional lines are proposals. |
| Bridge | First run crossed dry but the opening line delayed BR01 until after exit. Direct river starts now skip WA01. Retest crossed dry and BR01 fired exactly once. |
| Side missions | 19/19. Seed 7 triggered WA01, BO01, SH01, RE01, RE03, RE04 and CA01. The check reads the event queue and log. Visual readability, subtitles off, RE02, BR02 and HA02 still need review. |
| Audio | 58/58 imported, 59 loaded including AMB_Nature. Logs show exploration, combat, boss, victory and death states. No listening sign-off. Missing hero hurt, death vocal, exertion, UI click and hover. Footsteps still need hooks. |
| Boss | 24/24 in the dedicated arena. Map 42 showed seal, hit, kneel, final blow, both doors open and HA01. Timeout, second-wind potion refill and the final animation need separate inspection. |
| Map 42 | 31/33. Opening pick, carry and reset passed. Navigation 10/10. Build 5069 ms plus 65 ms initial warmup, zero outstanding requests then. Peak sampled local GPU memory 2490 MB with zero reported overage. 1080p output with 67% internal scale. Start, middle and goal all rounded to 60 FPS, while the strict performance row failed. 28.3% of rays exceeded 100 m and longest was 600 m. |
| Remaining risks | Initial bridge run logged a 1429 ms startup frame. Seed 42 city tour logged raiders 25 and 26 hundreds of metres below the player during scripted travel. Reproduce without teleportation and inspect floor collision and actor lifetime before changing navigation. Keep C112–C115 open for remaining checks. |

The local source packs include [Modern Monkey Studios' effects](https://www.fab.com/listings/041c5773-f40e-4ae6-bb8b-8a3f36b20c27) and the [music sampler](https://www.fab.com/listings/0e3b555e-75c4-4945-ad90-d81d929ef077). The sampler README states Fab Standard. Keep the acquired licence records with the release checklist.
