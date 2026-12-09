# Boss fight: the Grave-Claw Scuttler in the hill-city temple hall (PROPOSED)

**Date:** 2026-12-08/09 · **Author:** Game Director agent · **Status:** PROPOSED. Nothing is built from this document.
**Owner canon used:** the boss's name and look (`Docs/Design/ref/boss_grave_claw_scuttler.jpeg`), the hall dressing direction (throne at the far end, wall torches, teal fungus glow, adds in the fight, back entrance). Every other name is PLACEHOLDER. Story beats are **options**; the Story Director owns them (files 10-14 in this folder).
**Builds on:** `2026-12-01-world1-hill-city-temple-design.md` (APPROVED), `2026-11-28-highland-missions-loot-cave-design.md` (APPROVED: boss loot table, "about 6x elite health, 2x poise"), `2026-11-20-enemy-experience-and-attack-patterns.md` (tell language), and the real tunables in `Combat/NagaraCombatTypes.h`, `NagaraCombatComponent.h` and `NagaraEnemy.h`.

---

## 0. One-paragraph summary

A masked creature works alone in the lit temple hall, bound by a rope to the seat at the far end. When the hero crosses the line of bones, the front doors grind shut and it picks up its chained spiked ball.
- **Phase 1 (100-55%):** it is still roped to the seat. Its reach is long (claws, the ball swung on its chain), but it cannot leave a 10 m circle. The player learns its four tells at a safe distance and finds that standing close is safer than standing at mid range.
- **Transition at 55%: the rope snaps** (Story Director beat 4.3) and the hall changes. Two raiders come in through the side porches.
- **Phase 2 (55-0%):** it is free and *scuttles*. It drops to all fours and charges across the hall in straight lines. If it misses and hits a pillar, it is stunned: the impact knocks down a wall torch, and it stops to stamp the torch out (a character-driven punish window). It also bursts fungus rings.
- **Below 25%:** the mask cracks and it chains its moves into strings.
- **Posture break:** opens an execution that takes a chunk of health, not the whole bar.
- **At zero health:** it kneels before the seat, and the last blow is a finisher prompt (Story Director option D1).
- **On a kill:** the back door unbars and loot drops.
- **On a death:** one "second wind" per visit returns the hero to the temple forecourt.

**Alignment note (2026-12-09):** the Story Director's `12-boss-story-grave-claw.md` arrived while I wrote this. Its recommended origin (A, "the Owing One": a self-bound debtor at the Owing Seat; rope = the chosen binding, chain = the Company's) maps onto the mechanics with no extra cost:
- the rope is the phase 1 tether;
- the rope snapping is the transition;
- the kneel is the final finisher.

I first wrote the transition as "tearing chain anchors" and the story as my option B. Both are revised below to match file 12. The mechanics work under any origin the owner picks.

**Target:** a first-time winner takes about 3-4 minutes and 2-4 attempts. A practised player takes about 90 s. (These are guesses until playtested.)

---

## 1. What exists today vs. what this needs (read from code, 2026-12-08)

| Need | Today | Gap |
|---|---|---|
| Hero health | `MaxHP` 100 (+ gear) | none |
| Dodge | 0.45 s; drive 0.28 s; **i-frames 0.02-0.35 s**; cooldown 0.3 s | none |
| Perfect block | **window 0.22 s**, stagger 1.5 s, +15 Astra | none |
| Post-hit i-frames | 0.35 s | Multi-hit attacks must space their hits more than 0.35 s apart, or the second hit is free |
| Enemy tells | normal 0.36 s, charged 0.56 s; attack tokens (normal 1, charged 2) | The boss needs per-attack tells (data struct, enemy doc §4 step 1) |
| Posture / finisher | `MaxPosture` 100, break 2.5 s, `FinisherHealthShare` 1.0 (**a finisher kills outright**, `NagaraEnemyRules::FinisherDamage`) | The boss needs a share below 1 (proposed 0.15). Without it, the first posture break ends the fight. |
| Lock-on | **Soft lock only** (450 cm radius, 120° cone). No hard lock was found in Combat headers | **Prerequisite**: a hard target lock for bosses (see §8). Without it, a boss that moves 18 m in one charge leaves the frame. |
| Adds | Existing raider and elite; 4 `SOCKET_BossAdd_*` points in the hall | none (no new enemy types, per the approved design) |
| Back door | `ANagaraTempleDoor` with `Open()`; `nagara.OpenBackDoor` placeholder | Wire `Open()` to the boss's death |
| Front doors | Open archway, no door actor | New: a sealing slab (the same door actor class, second instance) |
| Boss health bar | Gold life bar with name (planned in 11-28 design) | Top-of-screen boss bar (HUD) |
| Boss model | None; placeholder model queued (owner, 2026-12-08: Mannequin-compatible rig, low detail, Meshy later) | Model plus about 14 clips (§11) |
| Statuses | Shaken and Marked are built; no general status system | This fight uses **no** new status (cut on purpose, §13) |

---

## 2. Design goals and pillars

1. **Readable before hard.** Every attack has a shape cue as well as a colour cue. Every attack can be beaten by at least two of the three answers (block, perfect block, dodge), except two that are marked dodge-only.
2. **The arena tells the story of the fight.** The chained phase pins the boss to the throne; the free phase uses the whole hall, and its pillars are a tool for the player.
3. **Souls-like feel (owner):** hit timing, punish windows, posture break into an execution, and heavy reactions.
4. **Memorable moment:** the chain break. The boss rips its anchors out of the floor, the torches gutter, and the fight changes shape. One clear set piece is better than five small ones.
5. **Cheap enough to build:** 6 core attacks plus 1 transition and 1 desperation behaviour. About 14 animation clips. Effects come from the shared VFX library.

MDA target aesthetics: **Challenge** (primary), **Sensation** (hits, the chain break), and **Fantasy/Narrative** (a bound, pitiable thing, story options in §10).

---

## 3. The arena (existing boss hall)

```
                         N (far end)
     +-------------------[ sanctum passage ]-------------------+
     |  pillar     [BACK DOOR]   THRONE on dais   torch  pillar |
     |  torch            chain anchors A1..A4 (ring r = 2.5 m)  |
     |                        ( tether circle r = 10 m )        |
  W  |  BossAdd_1                                   BossAdd_2   |  E
side |  pillar                                          pillar  | side
porch|                    HALL CENTRE (25 x 25 m clear)         | porch
     |  pillar                                          pillar  |
     |  BossAdd_3          bones, fungus patches        BossAdd_4|
     |  torch                                            torch  |
     +----------------[ FRONT DOORS (seal slab) ]---------------+
                         S (entrance, from the stair)
```

- **Positions are relative to `SOCKET_HallCentre`. Exact values must be measured** from `SM_POI_GrandTemple_sockets.json` (git-ignored; rebuilt with `build_poi_temple.py`). The values here are design targets:
  - throne dais: centre on the N axis, 9.5 m north of hall centre, 4 x 3 m, 0.5 m high (two 25 cm steps);
  - back door: per the approved design it is "at the back of the hall". **Proposed:** it stays where `SOCKET_BackDoor` is. If that socket is on the N wall, the throne is offset 3 m to the opposite side so the door stays visible behind it. The story read is "the way out is behind the thing on the seat";
  - chain anchors: 4 iron rings in the floor around the throne, 2.5 m from its centre;
  - tether circle: 10 m radius centred on the throne. Its south edge lies 0.5 m south of hall centre, so the southern half of the hall is the safe zone in phase 1;
  - pillars: only at the edge (approved design), at least 8 m of headroom.
- **Front doors seal** when the hero crosses a trigger plane 3 m inside the doorway (my call, against the alternative below). They reopen on the boss's death or the hero's death.
  - *Alternative rejected:* doors open so the player can flee. It is cheaper (no actor), but the boss would need leash/reset logic, and fleeing to heal at the forecourt breaks the fight's tension. Souls games seal (the fog wall) for this reason.
- **Lighting:**
  - 8 wall torches, shadowless, dim (owner: "torches dimmer"); one shadowed key light over the throne;
  - teal fungus is the cold accent;
  - floor readability: the existing fill light (70,000) stays until playtest. **Rule:** red tells must read against the floor at 1280x720; this needs a check shot.
- **VRAM:** the City stage is already the world 1 peak (about 2.35-2.45 GB after round 9b). The fight may add at most **+60 MB** (guess-level budget) and stays under the 30 FPS cap:
  - boss model at most 40k tris, 2K textures;
  - effects within the abilities doc budget (at most 2,000 live GPU particles, at most 3 extra lights, shadowless).
- **Bones and broken floor** are dressing with no collision, so nothing snags the dodge (a scree/rubble lesson from the map work).

---

## 4. Numbers (starting values; every one is a tuning knob)

| Stat | Value | Why |
|---|---|---|
| Boss HP | **6 x elite MaxHP** (approved 11-28 design). If the elite reads 150 when measured, that is **900** | The approved rule; exact base must be measured |
| Hits to kill (no gear) | ~60-75 light-hit equivalents | Target 3-4 min for a first win with ~35-40% uptime (guess) |
| Boss MaxPosture | **300** (3x the 100 default) | The approved "2x poise" is too low with perfect-block posture; 300 needs ~2 perfect blocks + a heavy string. Tuning knob |
| Posture drain | 8/s after 3.0 s with no posture damage | Slower than the default 12/s after 2 s: rewards pressure without making a break trivial |
| Posture break window | 3.0 s (default 2.5) | The finisher walk-in on a big body needs the extra 0.5 s |
| Finisher damage | **15% of max HP** (`FinisherHealthShare` 0.15) | A break gives a chunk, not a kill. 2-3 breaks in a good fight is about 30-45% of the bar |
| Phase thresholds | P2 at **55%**, desperation at **25%** | 55% keeps phase 1 short (the learning phase); the 25% desperation window lasts about 40 s |
| Phase clamp | Damage that would cross 55% stops at 55% and starts the transition | No skipping the set piece with a big Astra |
| Damage to hero | 12-35 per hit (table in §5) | Hero 100 HP: a naive player dies in 4-6 hits, a careful one survives 2 mistakes per phase |
| Astra damage to boss | 60% of normal | Stops "Vajra Storm deletes the boss", while Astras still break posture at full value |
| Shaken (Vajra Breaker) | Works, at half duration (1.5 s) | A built status keeps its use |
| Attack cadence | 1.4-2.4 s between attacks in P1, 1.0-1.8 s in P2, 0.8-1.4 s in desperation | Down from the raider's 1.6-3.2 s; the boss is the pressure |

---

## 5. Attacks (player-side walkthrough)

Timing is at 30 fps (frames in brackets). **Tell** = first readable cue. **Active** = the frames that hurt. **Punish** = recovery the player can hit. Every attack obeys:
- **tell ≥ 0.45 s**: the raider's 0.36 s is too short for a first boss with a big silhouette, and reaction time plus dodge start-up is about 0.3 s (guess based on common action-game practice);
- **no two hits closer than 0.4 s**, so post-hit i-frames never eat a combo hit unfairly.

Gold = blockable, red = dodge or perfect block only, red ring = leave the area, red line = leave the line.

### Phase 1: chained (100-55%)

**A1 Claw Rake: two-hit, gold tell.** The bread-and-butter attack.
- Tell (0-13, 0.45 s): it rears back, both claws rise, rust scrapes, a gold glint on the claw tips. Hit 1 at f14-17 (right claw, 3.2 m arc in front, 90°): **12 dmg**. Hit 2 at f30-33 (left claw, 0.53 s later): **12 dmg**. Recovery f34-60 (0.9 s).
- Counter: block both (chip and guard drain); perfect-block the 2nd hit for a stagger (1.5 s); or dodge through to its side.
- Punish: 0.9 s, which is 2 light hits.
- Player read: "it swings twice, the second is the one to parry". This teaches the rhythm everything else uses. **Keep.**

**A2 Mace Drop: overhead, red tell.** The big punish.
- Tell (0-20, 0.7 s): it rises tall, the spiked mace goes high, a red glow runs along the chain, a low groan. Active f27-30 (wind-up continues to 0.9 s): **26 dmg, guard break**, 1.5 m impact radius.
- Recovery f31-78 (**1.6 s**): the mace is stuck in the floor and it tugs it free. A dust burst and a floor crack decal.
- Counter: dodge sideways (i-frames cover f27-30 if the dodge starts in the last 0.33 s), or perfect block (risky, rewarded with posture +40). A normal block is broken.
- Punish: 1.6 s, the best window in phase 1: a heavy plus lights, or a heavy charged by the player.
- Player read: clear and slow. A first-timer who learns only this attack can win phase 1. **Keep.**

**A3 Chain Lash: mid-range sweep, gold tell, phase 1 only.** Teaches "close is safe".
- Tell (0-17, 0.6 s): it hurls the mace out on its chain and spins at the hip. The chain rattles left to right, and a gold glint runs along the chain.
- Active f18-30: a 270° sweep from 2.5 m to **6.5 m** radius: **16 dmg**, knockback 3 m. **Inside 2.5 m is safe** (the chain passes overhead).
- Recovery f31-55 (0.8 s).
- Counter: step in under it (the lesson), dodge through it, or block (pushback, no guard break).
- Used only when the hero is 3-7 m away, which is where a timid player stands after A2.
- Player read: punishes hanging at mid range and rewards the brave. This is the attack that makes phase 1 a puzzle, not a damage race. **Keep.**

**A4 Grave Grab: lunge grab, red tell + sound.** The memorable one.
- Tell (0-17, 0.6 s): it drops low, the mask tilts and the claws spread wide. A distinct **mask-crack click** plays: a unique sound, so players learn it by ear.
- Active f18-24: a 5 m lunge (it stops at the tether edge in phase 1), hit box 1.5 m wide.
- Caught: **unblockable**, a pin animation 1.8 s, **35 dmg** (3 claw stabs, 10+10+15), and the camera pulls in. Mashing has no effect (it is fixed, never a mash prompt).
- Missed: it slides face down. Recovery **2.0 s**.
- Counter: dodge sideways or back. Block does nothing (unblockable is shown by the red tell).
- Punish: 2.0 s, plus a **back hit bonus** (+50% posture) if the hero is behind it.
- Player read: high risk, big reward. A sound tell gives a second channel. Fair because the grab never tracks after f17. **Keep.**

### Transition at 55%: the rope snaps (set piece, about 4 s, the hero is invulnerable)

- The vow-rope that ties its waist to the seat (an anchor ring on the dais) goes taut as it lunges. It snaps with a crack, and the creature staggers, then turns to look at the frayed end for one long beat. It is silent: no scream (it has no voice in file 12).
- The 8 torches gutter to 40% for 1.5 s, then recover. The fungus on its back flares bright teal. The hummed work-song under the music (file 12, 4.3) stops.
- The chains stay on its limbs and drag on the floor (chain audio becomes its movement sound in phase 2, which helps the player track it off-screen).
- **Behaviour change (story = mechanic):** phase 1's "tidy" idle (it straightens a hanging between attacks, 1.2 s, a free punish window the player learns) is gone in phase 2.
- The two **side-porch adds** come in (§6).
- The camera pulls back to show the whole hall: the arena just doubled.
- **Skippable?** Not skippable, but only 4 s. Damage during it is ignored, so there are no wasted Astras: Astras cast during it are refunded.

### Phase 2: free (55-0%)

Phase 2 keeps A1, A2 and A4. A4's lunge becomes 7 m with no tether. A3 is removed: no anchor means no spin. Two new attacks come in.

**A5 Scuttle Charge: straight-line charge, red line.** It is the boss's name and the signature move.
- Tell (0-23, 0.8 s): it drops onto all fours (claws and feet) and the chains rattle hard. A **red line decal** is drawn on the floor from the boss to the hero's position at the start of the tell, 1.6 m wide. The line does not track after the tell ends.
- Active: it charges along the line at 9 m/s for up to 18 m (2.0 s max): **20 dmg, knockdown**.
- End:
  - (a) If it reaches the end of the line, it turns and stands: recovery 1.0 s.
  - (b) **If its line crosses a pillar or a wall**, it slams in and is **stunned 2.5 s** (posture +80), and stone dust falls. Pillars are only at the edge, so the player sets this up by standing with a pillar or wall behind them and dodging at the last moment.
  - **If the pillar or wall holds a torch** (8 do), the torch falls. The creature spends its stun **stamping the flame out** before it reaches a hanging. This is file 12's beat 4.2/4.3 merged with the stun, so it is one clip, not two features. The player reads it as character ("the hall matters more than its life"), and it is the same punish window.
- Counter: leave the line (strafe or dodge sideways). Blocking takes the damage and a knockdown.
- Used at 6 m or more. At most 2 in a row, then a different attack.
- Player read: the first time, "dodge the line". Mastered, "bait it into the pillar". That is skill expression without hidden rules.
- Camera: it stays inside the hard lock's frame because it moves along the camera's forward line toward the hero. **Keep.**

**A6 Spore Burst: area attack, red ring.** It keeps the player moving and uses the fungus.
- Tell (0-29, 1.0 s): the fungus on its back pulses bright **three times** (a light pulse, not only colour), and a **red ring 5 m radius** grows on the floor around it.
- Active f30-33: a burst, **18 dmg** in the ring, no guard break; blocking halves it.
- Also leaves **3 fungus patches** (each 2 m) at random points 3-8 m from the boss. They last 6 s and do 5 dmg/s while stood in.
  - Shape cue: raised fungus caps and rising spore motes. Teal, pushed toward blue-white so it never reads as emerald.
- Recovery f34-55 (0.7 s).
- Counter: leave the ring. Do not fight inside the patches.
- Used when the hero has been within 3 m for more than 4 s (anti-hugging), at most once every 12 s.
- Player read: "you have hugged it too long, step out". The patches are a **cuttable** layer: if playtests show clutter, keep the ring and drop the patches.

### Desperation (below 25%): "the mask cracks"

- **No new clip.** The mask decal cracks further (a material parameter), and its attack speed is x1.15 (tells stay at least 0.42 s).
- It chains **A1 → A1 → A2** (rake, rake, mace drop: 4 hits in total). The last mace drop has the full 1.6 s punish.
- Scuttle Charge may chain twice. It never adds a new mechanic.
- Fungus dims as its posture fills. **This is the posture-read cue** (see §7).
- Player read: same moves, faster, longer strings. That tests what was learned and does not add a new exam at the end. This is the Sekiro and Hollow Knight approach; the alternative, a surprise new move at 10%, reads as unfair on a first boss.

### Attack selection rules (pure rule function, unit-tested)

- Distance bands: under 3 m → A1 (50%), A2 (30%), A6 (20%, P2 only, gated by the hug rule); 3-7 m → A3 (P1, 50%), A4 (30%), A2 (20%); 7 m and over → A5 (P2, 70%), A4 (30%).
- No attack three times in a row. A4 at most once every 8 s.
- Adds hold their attack tokens while the boss shows a **red** tell (coordinator rule: the hero never faces a red tell and an add swing at once).

---

## 6. Adds

| When | Who | From | Rule |
|---|---|---|---|
| Transition at 55% | 2 raiders | BossAdd_1 and BossAdd_2 (side porches; they walk in from the porch door) | Normal raiders. 30% potion drop as usual: **adds are a resource**, healing the player can earn |
| 30% (once) | 1 elite (shield raider if it exists by then, else the current elite) | BossAdd_3 or BossAdd_4, whichever is farther from the hero | A pressure spike just before the desperation phase |
| Cap | at most 3 adds alive | | |

- **Token budget:** total 3. The boss's red attacks cost 2, gold ones cost 1, and adds cost 1 each. So at most one add swing overlaps a boss gold attack, and none overlaps a red one.
- **Why only 3 adds in total:** the owner wants adds. Ganks with many adds are the most disliked boss fights in the genre (several Dark Souls II bosses). Adds that drop potions and Astra make them a choice: kill them first for resources, or ignore them and focus the boss.
- **Kill-the-boss cleanup:** remaining adds flee out the side porches (no clean-up chore after the climax).

---

## 7. Posture and finisher rules (boss version)

- **Fills from:** perfect block 40; hits on a blocked-then-punished boss 1.5x (existing `BlockedPostureScale`); heavy hits; Vajra Breaker (35, full value); the pillar stun 80; a back hit after a missed grab +50%.
- **Readability:** the boss posture bar sits under the boss health bar (gold). **Also on the body:** the fungus on its back dims as posture fills, and is dark at 90%+. This is a world cue for players who watch the boss and not the HUD.
- **Break:** it drops to one knee, mask down, for 3.0 s. A finisher prompt shows within 2.8 m (`FinisherRange` 280), using the existing execution flow (hit-stop 0.14, impact frame, i-frames).
- **Finisher:** 15% max HP, plus 25% Astra (and Executioner's Oath if worn). Posture resets to 0, and posture fills 30% slower for 6 s after (no break-lock).
- **Phase clamp:** a finisher cannot cross 55%. Damage stops at the threshold and the transition plays after the finisher.
- **Final kill (aligned with file 12, D1):** at 0 HP the boss does not fall. It drops the ball, kneels before the seat and holds out its bound wrists. A finisher prompt opens and **does not time out**; the boss is harmless now. The hero's finisher ends it.
  - Cost: reuse the posture-break kneel clip plus a held pose.
  - The other option, D2 (a verdict prompt), is the owner's call. Mechanically it is a second prompt on the same pose.

---

## 8. Camera and control

- **Hard target lock (prerequisite, new):** toggle on middle mouse or R3. It keeps the boss's chest in frame at 35-45% screen height. The camera is pulled to 5.5-6.5 m in the hall, and the 8 m+ headroom fits.
  - Without hard lock the fight is **not** shippable. A5 moves 18 m in 2 s, and the 450 cm soft lock cannot follow.
  - Alternative: a "boss camera" that frames hero and boss automatically with no lock button. It is cheaper for a first pass and good for a first test, but players expect a lock toggle in a souls-like. **Recommend:** a lock toggle, with the auto-frame as its default while in the hall.
- **Camera beats:** intro (the boss on the throne, 3 s, skippable after the first time), chain break (pull back), grab (pull in 1.5 m), death (slow-mo 0.3 x for 1 s, then a hold).
- **Reduced Motion setting:** shakes scale to 30%, no slow-mo.

---

## 9. Audio and VFX cues (one cue per gameplay meaning)

| Moment | Audio | VFX | Budget |
|---|---|---|---|
| Idle on the throne | slow breathing through the mask, chain creak | fungus pulsing slowly (period 4 s) | material only |
| Gold tell (A1, A3) | rust scrape, short grunt | gold glint on claw tips or chain | 1 sprite per tell |
| Red tell (A2, A4) | low groan (A2); **mask-crack click** (A4) | red glow on mace/chain (A2); red rim on claws (A4) | emissive only |
| Red line (A5) | chain rattle rising in pitch | floor decal line, 1.6 m wide | 1 decal |
| Red ring (A6) | three wet pulses | ring decal plus fungus light pulse | 1 decal, 1 light |
| Hit on boss | dull thud plus porcelain tick on head hits | existing hit sparks (`NagaraHitSparks`), **no red blood**: grey-teal dust (look decision) | existing |
| Pillar stun | stone crack, dust fall | `NS_Lib_Dust_Burst`, stone chips | under 300 particles |
| Rope snap (transition) | rope creak under strain, one sharp snap, torch gutter whoosh, the work-song hum stops | rope fibres burst, torch dim, fungus flare | under 500 particles, 4 s |
| Torch stamp | a falling torch clatters, then muffled stamps | the flame card shrinks out, embers | under 200 particles |
| Posture break | mask clatter | fungus goes dark | material only |
| Death | the breathing stops; chains go slack; a long exhale | fungus fades, the mask slides off (the face is **not shown**: hidden by angle or shadow) | |
| Music | silence on entry (breathing only); the theme starts on wake; layer 2 at the chain break; strings drop out under 25% | | |

- **Colour rule:** fungus is **teal pushed to blue-white**, never emerald (emerald = the hero and Astra). Fungus never cues an attack on its own: A6 adds the red ring and the triple light pulse.
- **Blood:** the hero's blood on hit is built (`bBloodOnHit`). For the boss: grey-teal dust/spores, which keeps the creature strange and does not settle whether it is alive (a story option, §10).

---

## 10. Story beats (OPTIONS ONLY: owner decides; Story Director owns the text)

**Canon limits checked:**
- Enemies are human factions or forest-grown guardians that cannot tell friend from foe (§2A.6, APPROVED).
- Whether any enemy recognises the hero is OPEN: no beat here may imply recognition.
- No real deity; the sanctum pedestal stays empty.
- **Conflict found:** Phase A says the kingdom had **no palace, throne room or royal bloodline**. The owner wants a throne. The throne must therefore be explained as *not* a kingdom ruler's seat (options below). Flagged in 06.

**Who it is:** the Story Director's file 12 owns this. It offers:
- **A, "the Owing One"** (recommended there): a self-bound debtor at the Owing Seat;
- **B, "the Company's dog"**;
- **C, "the one who stayed"**.

My first draft recommended a version of B, because it explained the throne. File 12's option A explains the throne better, as the **Owing Seat**, a piece of repair justice and the opposite of a throne. It also uses every detail of the owner's picture: rope vs chain, bare feet, the blank mask, the tool-claws. **I now back A**, with one mechanical note: B and C also work with this fight unchanged. Only the rope-as-tether reading is A-specific, and under B the same tether is the Company's chain to the seat.

**What the mechanics need from the story (any option):**
- a binding to the seat in phase 1 that breaks at 55%;
- a reason it stops to protect the hall (the torch stamp);
- a kneel at 0 HP.

**Intro (about 3 s; file 12, 4.2):**
- The torches are lit and the creature is working at the far end. It does not look round.
- Crossing the line of bones turns it: one long breath. No recognition is implied (OPEN); file 12 allows only this held beat.
- It drags the ball across the floor and the front doors seal.
- **No dialogue.** PLACEHOLDER name bar: "GRAVE-CLAW SCUTTLER" (the raiders' name, per file 12).

**Death:** file 12 D1 (the kneel, recommended) or D2 (the verdict prompt). Mechanics in §7.
- After it: the mask falls. The face is never shown, and file 12's seven names are inside the mask.
- The hero lifts the bar on the back door: "it kept things out", not a magic seal. This changes `ANagaraTempleDoor`'s open animation from "slab rises" to "bar lifted, door swings". A small art change; note it for the boss-hall kit.

**Mask as a record item:** a codex entry, if the owner picks A. Its text is file 12's.

---

## 11. Assets and animation (placeholder first, Meshy later)

**Model (placeholder, owner order 2026-12-08):**
- gaunt, long-limbed humanoid on a Mannequin-compatible rig (the humanoid-character-builder skill), about 2.6 m standing (1.45x hero), 1.5 m tall on all fours;
- separate meshes: mask (its own material with a `Crack` parameter), chains (static meshes on sockets; the anchor chain in phase 1 is a cable or spline from wrist socket to floor anchor), fungus clusters (emissive material with `Pulse` and `Dim` parameters), mace (hand_r socket), twigs;
- **40k tris** maximum, **2K** textures;
- the throne, bones, fungus props, chain anchors and mask relief are in the boss-hall kit already being made (owner's list).

**Clips (about 14, 30 fps, root motion where marked):**

| # | Clip | Frames | Root motion |
|---|---|---|---|
| 1 | Throne idle (slumped) | loop 120 | no |
| 2 | Wake (rise from throne) | 75 | yes |
| 3 | Combat idle / stalk (upright, chains swaying) | loop 60 | no |
| 4 | Walk/stalk forward + strafe (blend space, 2 directions) | loops | yes |
| 5 | A1 Claw Rake | 60 | small step |
| 6 | A2 Mace Drop + stuck recovery | 78 | small step |
| 7 | A3 Chain Lash | 55 | no |
| 8 | A4 Grave Grab: lunge, miss slide and recovery | 84 | yes |
| 9 | A4 grab pin (paired with a hero "pinned" clip) | 54 | no |
| 10 | A5 Scuttle: drop, run loop, stand | 24 + loop 16 + 30 | yes |
| 11 | A5 pillar impact (into 13c when a torch falls, else a 2.5 s daze loop) | 30 + loop 30 | no |
| 12 | A6 Spore Burst | 55 | no |
| 13 | Rope-snap transition (stagger, look at the frayed rope) | 120 | no |
| 13b | Tidy idle (phase 1 only: straightens a hanging) | 36 | no |
| 13c | Torch stamp (the pillar stun: replaces a plain stun clip) | 75 | no |
| 14 | Posture break kneel + finisher receive (paired with the hero's existing finisher) | 90 + per finisher | no |
| 15 | Death | 150 | no |
| (16) | Hit reactions light/heavy | 2 x 20 | no |

- **Hero side:** one new clip, "pinned by grab" (paired). Everything else is built.
- **Notifies:** `HitWindow`, `TrailWindow`, plus new `TellStart` (tell effects and the AI's token lock), `IFrames`, `VfxCue`.
- **Risk:** the hand-keyed clip quality for a non-human gait (the scuttle). Fallback: the scuttle is the upright run with a low-crouch additive and a fast play rate. Readable, less scary.

---

## 12. Fail, retry and rewards

**The problem:** under the approved five-worlds rule, **dying sends the player to a different layout**. A player who dies to the Scuttler cannot simply try again, and loses everything worn except one piece. For a first boss that is a 20-40 minute penalty for a lesson. That is the fastest way to make players quit (pre-mortem item 1).

**Options:**
- **(a) Accept the roguelite loss.** Death works as today: a different world, gear lost except one.
  - Pure, cheapest. But the boss becomes a run-ender players meet rarely, so they never learn it. Bad for a fight meant to be learned.
- **(b) Boss deaths return to the same world.** The hero respawns at the city's market gate; the climb (about 30 s) is the runback. Gear rules apply as normal.
  - Souls-like. Keeps learning, but gear loss on every attempt still hurts. It also changes the five-worlds death rule for one place.
- **(c) A "second wind" lamp, once per visit (recommended).**
  - Reaching the temple forecourt lights a PLACEHOLDER lamp. The first death in the boss fight on this visit returns the hero to the lamp with full HP, potions refilled to the run's start count, and nothing lost. The boss resets to full.
  - The second death is a normal death (keep-one, echo of the fallen holds the gold, different world).
  - Ties to the approved "temple lamps as meta-progression" idea. Similar to Hades' Death Defiance: one guaranteed retry, real stakes after.
- **Recommendation: (c).** One cheap retry for learning, stakes stay. Code cost: a forecourt checkpoint plus a boss reset (small).

**Rewards on kill:**
- the approved **boss table**: 3 pieces, 0 / 30 / 50 / 15 / 5 (Common / Magic / Rare / Legendary / Set), at least one Rare+;
- **first kill per profile:** one guaranteed Legendary (protects the "boss is worth it" feeling; tuning knob);
- a **boon pick 1 of 3** (the built boon system; the approved "relic pick 1 of 3 from bosses" once relics exist);
- gold x5 elite;
- the back door opens and the path down the far side leads to the world 1 goal (§13 of the plan in 02);
- the **send-one-to-stash** at the throne (like the shrine trial), so the hard win is banked;
- optional record item: the cracked mask (story, if chosen).

**Difficulty by world level:** HP +20% and damage +10% per world level above 1; tells never shorten (fairness rule). Later worlds add more adds, not shorter tells.

---

## 13. Tuning knobs (all in one data struct on the boss class)

| Knob | Start | Range | Kind |
|---|---|---|---|
| `BossHPMultiplier` (vs elite) | 6.0 | 4-9 | curve |
| `MaxPosture` | 300 | 200-450 | curve |
| `PostureDrainDelay / Rate` | 3.0 s / 8 | 2-4 / 5-12 | feel |
| `PostureBreakTime` | 3.0 s | 2.5-3.5 | feel |
| `FinisherHealthShare` | 0.15 | 0.10-0.25 | curve |
| `Phase2At / DesperationAt` | 0.55 / 0.25 | 0.5-0.6 / 0.2-0.3 | gate |
| Per attack: tell, active, recovery, damage, range | §5 | tell never under 0.42 s | feel |
| `TetherRadius` | 10 m | 8-12 | feel |
| `ScuttleSpeed / MaxDistance` | 9 m/s / 18 m | 7-11 / 12-22 | feel |
| `PillarStunTime` | 2.5 s | 1.5-3.5 | feel |
| `SporePatchCount / Duration / DPS` | 3 / 6 s / 5 | 0-4 / 3-8 / 3-8 | feel (0 = cut) |
| `AstraDamageScale` | 0.6 | 0.4-1.0 | curve |
| `AddWaves` | 2 raiders at 55%, 1 elite at 30% | 0-4 | gate |
| `TokenBudget` | 3 | 2-4 | feel |
| `DesperationSpeed` | 1.15 | 1.0-1.25 | feel |
| `SecondWindPerVisit` | 1 | 0-2 | gate |

---

## 14. Test checklist

**Unit tests (pure rules, `Nagara.Boss.*`):**
- attack choice by distance band and phase; no attack three times in a row; A4 cooldown;
- phase clamp (a 2,000-damage hit at 60% stops at 55%);
- finisher share (15%; never kills above 15% HP unless the HP is that low);
- the token budget never allows an add swing during a red tell;
- the second-wind rule (first death resets to the lamp, second is a normal death);
- loot (boss table at 10,000 rolls, at least one Rare+, first-kill Legendary once per profile).

**Scripted check `-NagaraBossCheck` (a new map-check stage `BossFight`, modelled on `CityFight`), run at least 5 times:**
1. Teleport to the hall door; doors seal on entry.
2. For each attack: force it 3 times; prove (a) it lands on an idle hero for the listed damage, (b) **block** works where allowed, (c) **perfect block** works where allowed, (d) **dodge** avoids it, (e) the tell starts at least 0.42 s before the first active frame (measured from the notify, not the data).
3. Tether: in phase 1 the boss never leaves the 10 m circle (sampled each frame).
4. A5 into a pillar: stun happens.
5. Force HP to 56%, deal 10%: stops at 55%, transition plays, 2 adds spawn at the sockets.
6. Posture break → finisher → HP down 15%.
7. Kill: the back door opens (`CityBackDoor` sweep passes), loot drops with at least one Rare+.
8. Death in the fight: the hero returns to the lamp once; the second death is a normal death.
9. FPS at the 30 cap holds through the chain break; VRAM within +60 MB of the City stage.

**Look checks:** shots of each tell at 1280x720 against the floor (red must read), the chain break, and the boss in the hall from the door. Compare to the owner's reference by eye (owner rule: shot_score is secondary).

**Owner playtest (the real gate):** 3 attempts blind. Note where they die and why; a death they call unfair is a bug.

---

## 15. Critical review

**What is weak or risky in the current setup**
1. **There is no boss anywhere in the game, and four candidate "first bosses" exist on paper**:
   - the cave warden (11-28, APPROVED design);
   - the Factor of the Keep (PROPOSED);
   - the Forest Guardian / Old Thornback (story mission 4);
   - and now the Scuttler.
   - Each needs a model, clips, AI and a check. A solo pipeline can ship one well before release. **My call:** the Scuttler is *the* first boss and the template. The cave warden reuses its framework later, or is cut (06).
2. **The hall was built before the fight was designed.** The 25 x 25 m clear floor is good. But I could not confirm where the back door socket sits relative to where the throne is going, and that decides the fight's sight lines. **Measure before placing the throne.**
3. **Soft lock only.** A souls-like boss on a soft lock fails in the first minute. This is the biggest hidden prerequisite.
4. **`FinisherHealthShare` = 1** would make the first posture break a kill. It is easy to miss, and it would make the fight a joke.
5. **The death rule makes bosses unlearnable** (§12). It was decided for the open world before any boss existed; it needs revisiting for boss rooms.
6. **The Phase A "no throne room" canon** clashes with the owner's throne. Only a story answer fixes it.
7. **Teal fungus sits next to emerald** on the colour wheel. On the 4 GB laptop's tone curve (round 9 made world 1 teal-misty), teal fungus may read as hero emerald. Must be checked in a shot.

**Alternatives weighed for the fight's core idea**

| Option | Fun | Scope | 30 FPS | Replay | Verdict |
|---|---|---|---|---|---|
| **1. Chained then free (chosen)** | A clear arc: learn, then the arena opens; a set piece at the break | Tether rule + 1 transition clip | cheap | strong: the pillar bait rewards mastery | **Chosen** |
| 2. Hide-and-seek in the dark (torches go out, it scuttles on walls and ceiling) | Scary, fits "Scuttler" | Wall and ceiling locomotion, navmesh off the floor, camera in the dark: very large | lights off is cheap, but readability is poor | low once known | Rejected: too big, and fights the camera |
| 3. Classic 3-phase duel with new moves each phase | Familiar | 9-10 attacks, about 22 clips | cheap | medium | Rejected: double the animation cost for less identity |
| 4. Puzzle boss (break the 4 anchors with Vajra Breaker to free or weaken it) | Novel | Medium | cheap | low: solved once | Partly kept: the anchors are in the fight, but as story, not a chore |

**Real games: what I take, what I avoid**
- **Sekiro (posture):** keep the posture bar and deflect reward. Avoid Sekiro's demand for near-perfect deflects on a first boss: blocking still works here.
- **Hollow Knight (False Knight, Hornet):** a small move set, learnable, faster under pressure. Taken: the desperation phase speeds up and adds no new moves.
- **Dark Souls (Gaping Dragon, Taurus Demon):** an arena feature that helps the player. Taken: the pillars stop the charge.
- **Hades (Megaera):** an add phase where the adds give resources; Death Defiance as one retry. Taken: adds drop potions, and the second wind.
- **Avoid:** Dark Souls II gank bosses (many adds, camera chaos); Elden Ring's delayed-swing tells: no tell here is a fake-out on a first boss; "mash to escape" grabs (unfair on keyboard).

**Pre-mortem: it is March, players hate the fight. Why?**

| Failure | Prevention |
|---|---|
| "I died and lost everything, never saw it again" | Second wind (§12) |
| "The camera lost it during the charge" | Hard lock as a prerequisite; A5 moves along the camera's forward line |
| "I couldn't see the red ring on the dark floor" | Tell shots at 1280x720 in the test list; red ring at emissive 4+ with a shape (ring plus pulsing light) |
| "Adds hit me while I dodged the boss" | Token budget: no add swing during a red tell |
| "The grab felt random" | Unique sound, no tracking after the tell, 2.0 s punish after a miss |
| "Boring: I just stood behind it" | A6 anti-hug ring; it turns at 180°/s (tunable) |
| "Too easy: Vajra Storm melted it" | Astra damage x0.6 and the phase clamp |
| "Too big to build" | 6 attacks, about 14 clips; the patches and the cracked-mask item are the first cuts |
| "Looks like a reskinned raider" | The scuttle gait and the chained throne phase are both shape, not numbers. If the scuttle clip fails, the fallback still keeps the line charge and the pillar stun |

**Filler cut from my first draft:**
- a torch-knockdown *hazard* that burns the player. It added nothing the pillars do not. The falling torch survives only as the trigger for the boss's own stamp-out beat (file 12), merged into the existing pillar stun;
- a spore "Spore-sick" status (needs the unbuilt status system);
- a fourth phase;
- a ceiling-drop attack (camera, and not readable);
- a mash-out grab.

**Unknowns (guesses marked):**
- elite base HP (so the boss HP) is not measured;
- the reaction-time margin (0.45 s tell) is a genre-practice guess;
- the 3-4 minute target and 2-4 attempts are guesses;
- the +60 MB VRAM budget is a planning number;
- whether the placeholder rig can do a convincing scuttle.
