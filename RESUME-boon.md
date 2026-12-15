# Opening boon: resume notes (branch claude/swarm-boon)

- Done (never compiled, never run): pure rules `World/NagaraBoonDraft.h`; offers `World/NagaraBoonOffer.*`; run flags + FCarry.Boons; shrine marker (`bRunShrine` on the interactable); elite pick hook at "WARDEN DEFEATED"; carry restore/capture; map-check rows BoonOffered / BoonCarried / BoonReset; unit test `Nagara.Story.BoonDraft` in `Tests/NagaraBoonDraftTests.cpp`.
- Next: lead builds, runs `Nagara.Story`, then the map check on Lvl_ForestWorldV2.
- Known problems: elite pick fires when the elite camp is cleared, not on the warden's own death; marker is the small fungi shrine prop (scale 1.4 unverified by eye); Bastion Pulse is poise-only with no cooldown (spammable); the elite draft uses the whole pool.
- HUD: no new display; owned boons already list in the pause screen.
