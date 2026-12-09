# Owner decisions from the Game Director (design round 2026-12-08)

**Status:** every item is an open question for the owner. A recommendation is not a decision. Story items are also in the Story Director's list (file 14 when written); where both of us cover one, the note says so.
Order: the most blocking first. "Changes approved X" marks items that would reverse or amend an approved decision.

---

### Plan and scope

**1. Build order: keep the agreed order, or pull the boss forward as a world 1 vertical slice?** (02 §2 M2)
- A. Agreed order: packaged build → shell → all of Phase 6 → boss and story.
- **B. Slice-first (recommended):** packaged build → shell gaps → world 1 slice (hard lock, boss, minimum side missions, Breath) → trimmed Phase 6 → story → release.
  - Why: loot, gear caps and the death rules cannot be tuned without a fight at the end.
  - The owner gets a whole loop to play months sooner.
- C. Content-wide first (all worlds' places). Not recommended.

**2. Cut list for release** (02 §4). Sign off each line, or keep it:
- worlds 3-5 at release (layouts stay in code);
- the cave dungeon level and its own boss;
- the 9 new abilities;
- 5 of 8 story legendaries;
- the 4 crafting materials;
- the general status system beyond Shaken and Marked.
- **Recommended: cut all six until after release.** Changes approved: the cave (11-28) and five worlds at release (11-27).

**3. Freeze world-look rounds during the slice?**
- **Recommended: yes.** Exception: boss-hall readability. The 10 rounds of texture work have stalled on their own metrics.
- Alternative: keep one look round per week alongside.

**4. Packaged 5.9 build now, and the `ue59` merge.**
- **Recommended: yes, first task.** Merge `ue59` into the main line after the packaged smoke test passes.

### Structure and death rules

**5. Which boss is "the first boss"?** Four candidates exist on paper:
- the Grave-Claw Scuttler (temple);
- the cave warden (11-28);
- the Factor (PROPOSED Keep boss);
- the Forest Guardian / Old Thornback (story mission 4).
- **Recommended:**
  - the Scuttler is the first boss and the template;
  - the Factor stays a bounty *elite*;
  - the Forest Guardian is built later on the Scuttler's framework;
  - the cave warden is cut with the cave (2).

**6. Death in a boss fight** (05 §12).
- a. Keep today's rule: a different world, gear lost except one.
- b. Respawn at the city's market gate in the same world (gear rules apply).
- **c. Recommended: a "second wind" once per visit.** The first boss death returns the hero to a forecourt lamp, nothing lost; the second death is normal.
- Changes approved: the five-worlds death rule (only for this case).

**7. World order** (01 §2).
- A. Unordered five (approved; death → a different world).
- **B. Recommended: a fixed order (1 → 2 → ...),** unlocked by each world's boss. After a death outside a boss fight, the next visit starts at the current world again. Learning carries, as in Dead Cells.
- Changes approved: 2026-11-27 five worlds.

### Combat and systems

**8. Hard target lock** (05 §8).
- **Recommended: build it** (toggle) before the boss; auto-framing in the hall by default.
- Alternative: boss-camera auto-framing only (cheaper, less control).

**9. Finisher damage by enemy class** (03 §2.2).
- **Recommended:** normal 100% (kill), elite 50%, boss 15% of max HP.
- Today a finisher always kills (`FinisherHealthShare` 1.0).

**10. Astra damage against bosses** (05 §4).
- **Recommended: 60% damage, full posture.** Astras break posture; the sword does the damage.
- Alternative: full damage (risk: Vajra Storm ends the fight).

**11. Breath numbers** (03 §2.1; Breath itself was decided 2026-11-30).
- **Recommended starting values:** 100 Breath, dodge 25, sprint 12/s, regen 35/s after 0.6 s, empty = no dodge for 1.0 s.

**12. Gold gets a sink at shrines** (03 §5).
- **Recommended: yes, as the approved run-only currency:**
  - relic charge 30;
  - potion 40;
  - boon reroll 60;
  - stash send 120;
  - re-temper 100-300 with Torvan.
- Gold buys nothing today.

**13. Temple lamps lit by milestones, not bought** (03 §3.2).
- **Recommended: milestones** (first boss kill, a set complete, each survivor reunited, 3 shrine trials). This keeps the 2026-11-16 rejection of a carried-home currency.
- Alternative: a lamp currency (reverses that rejection).

**14. Relics at first release** (03 §3.1).
- **Recommended: ship 4** (Survey Cord, Call-Reed, Root Lever, Record Stylus); carry at most 2 per run.
- The items doc proposes 10.

**15. Next enemies.**
- **Recommended order:** shield raider (decided) → archer → boss → flanker.
- Alternative: flanker before archer (the 11-20 doc's first pick).

### Boss fight

**16. Fight shape** (05 §15).
- **Recommended: "roped, then free":**
  - phase 1 tethered to the seat;
  - the rope snaps at 55%;
  - the scuttle charge and pillar stun;
  - a faster desperation below 25% with no new moves.
- Rejected alternatives: a wall/ceiling hide-and-seek boss; a 3-phase duel with new moves each phase.

**17. Front doors seal during the fight?**
- **Recommended: yes**; they reopen on death or win.
- Alternative: open doors and the boss resets if you leave.

**18. Adds.**
- **Recommended:** 2 raiders at 55% and 1 elite at 30%. Adds drop potions. No add swings during a red boss tell.
- Alternative: no adds. The owner asked for adds, so not recommended.

**19. First-kill reward.**
- **Recommended:** the approved boss table, plus one guaranteed Legendary on the first kill per profile, a boon pick 1 of 3, and a stash send at the seat.

**20. Fungus glow colour** (05 §9; Story Director has the same question, file 12 #5).
- **Recommended: the owner's teal pushed toward cyan / blue-white,** never emerald (the hero's colour), and never the only cue for an attack. Check in a shot on the laptop.

**21. Boss origin and the throne** (story: the Story Director owns it; file 12).
- A "the Owing One" (the seat is the Owing Seat, a piece of repair justice);
- B "the Company's dog";
- C "the one who stayed".
- **Both directors recommend A.** It squares the owner's throne with Phase A canon ("no palace, throne room or royal bloodline").
- If the owner wants a real throne, that is a canon change, and neither of us recommends it.

**22. Boss death beat** (file 12 #4).
- **D1, the kneel and a final finisher with no prompt (recommended by both);**
- D2, a verdict prompt.

**23. Back door is barred from inside** (fits origin A).
- **Recommended:** change the door's open animation from "slab rises" to "bar lifted, door swings". A small kit change.

### Side quests and map

**24. Where is the bounty?**
- The 11-28 amendment says the Watchtower; the 11-30 delegation says the Keep.
- **Recommended: the Keep** (portcullis arena). The Watchtower becomes a viewpoint with an archer nest (04, W3).

**25. Replace the cave dungeon mission** (if 2 cuts the cave).
- **Recommended:**
  - a new "Sealed place" kind (Vajra Breaker opens a root curtain) at the Moss Cave;
  - an ambush at the Waterfall Cave mouth (04, W4 and W6).

**26. One twist per quest kind** (04 §2).
- **Recommended: yes:**
  - the shrinking shrine ring;
  - a quiet-rescue bonus;
  - sight-line cache clues.

**27. Map planner changes** (01 §3). These amend the approved trails design.
- **Recommended:** a, b, c and e.
  - (a) at least 1 per-visit quest end per lobe, with W7 forced into the SE lobe;
  - (b) 1-2 trail cross-links per lobe (loops instead of dead ends);
  - (c) at least 3 site silhouettes visible from the trunk;
  - (d) cluster the small hills into groups (a guess at the "copy-pasted" read: look at a fresh top-down first);
  - (e) move world 1's goal to just outside the city's back gate.
- **(d) only after the owner looks** at a fresh top-down render.

**28. Viewpoints reveal "?" sites within 300 m** (watchtower, circle hill, wall towers).
- **Recommended: yes**: cheap, and rewards climbing.

---

## Critical review (of this list)

- **28 decisions is too many to answer at once.** Only 5 block the next work (the list below). The rest can wait for the milestone they belong to; the default is the recommendation, marked PROPOSED until answered.
- **Past decisions this list proposes to amend** (with evidence):
  - five unordered worlds with "death → a different world" (11-27): makes bosses unlearnable (05 §12);
  - the cave dungeon (11-28): the most expensive and least tested item (04 §6);
  - the Watchtower bounty (11-28 amendment): already contradicted by the 11-30 delegation.
  The 11-30 delegation decisions (Breath, echo, lamps, shield raider) all stand. They are good; they are just not built.
- **Where I may be wrong:**
  - The slice-first order (1) assumes the owner values playing a full loop over seeing systems finished. If the owner's priority is a demo of breadth, A is right.
  - The cut of worlds 3-5 assumes release soon. If the owner is happy with a long road, five worlds are fine.
  - The hill-clustering guess (27d) rests on a pre-city image.

**Top 5 to answer first:** 1 (build order), 6 (boss death rule), 5 (which boss is first), 2 (cut list), 21 (boss origin, with the Story Director).
