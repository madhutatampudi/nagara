# What would make NAGARA more interesting to play (PROPOSED)

**Date:** 2026-12-15 · **Status:** PROPOSED. Nothing here is built or approved. All names are PLACEHOLDER. Nothing here is story canon.
**Basis:** the design docs and a read of `Nagara/Source/Nagara`. The game was not run for this document.

**Build first:** 1. a boon at the start of every run, 2. fights you can hear, 3. the same valley in a different state each visit.

**Left out because others are building them:** boss phase 2 and its adds, Breath, the four side missions, the boss and shield models, rigging, the raider swing fix, and the world 1 land and foliage.

---

## 1. What the code says today

These facts decided the ranking. Some contradict the design docs.

| Fact | Where | What it means |
|---|---|---|
| World 1 is the same on every visit: land, trails, mission sites and camps. Only loot changes. | `TrailSeed` in `World/NagaraWorlds.h`, the seed code in `NagaraMapGenerator.cpp` (about line 505) | The second run is the first run with different drops. This is the biggest gap. |
| Twelve boons with three ranks are all wired into combat, with a pick-one-of-three screen. They are offered only in Story Mode's first mission. | `NagaraBoonRules` in `World/NagaraStoryTypes.h`, `UI/NagaraBoonScreen.cpp` | Open-world runs have no boon choice until the shrine trial lands. |
| The only sound files in this checkout's `Content` are three loot sounds. The Astra sound slot exists, but nothing in the code fills it. | `Content/Audio`, `NagaraLootDrop.cpp`, `NagaraCombatComponent.cpp` (about line 2820) | I found nothing that plays a sound for swings, hits, enemy attacks, footsteps, music or the forest. |
| Gold is a number in the save that nothing adds to. I found no code for the echo of the fallen. | `Combat/NagaraProfileSave.h` | File 03 lists both as built. Ideas that need gold are not cheap yet. |
| Apart from the boss, every open-world enemy is the raider, normal or elite. Raider swings can hit only the player. | `SpawnSpec` in `NagaraMapGenerator.cpp`, `DoAttackTrace` in `NagaraEnemy.cpp` | Enemy factions fighting each other is a large job. |
| Traps hurt raiders as well as the hero, but world 1 no longer has any. | `World/NagaraTraps.cpp` | Using the ground against enemies is partly built. |

**One fix first.** A death in the open world loads a *different* world (`PickOther` in `NagaraRunSubsystem::EndRun`), and reaching the goal loads the next one. Worlds 2-5 are mostly bare terrain. This goes against the 2026-12-09 decisions (fixed world order, world 1 only). Until a death returns the player to world 1, no idea about "another run" can be tested. It is a small change.

**Memory.** Recent map checks peaked at about 2.4-2.5 GB of video memory, and today's playable preview tracked 2.98 GB at startup. The usable budget was about 3.0 GB in the 2026-12-07 checks. There is little room for new models, so most ideas below need none.

**Sizes** are guesses in AI-helper sessions: small is 1, medium is 2-4, large is 5 or more.

---

## 2. The best eight, ranked

### 1. A boon at the start of every run · BUILD FIRST

- **What the player sees and does:** Beside the stash at the start, the hero picks one of three boons before the first fight. One run begins with a perfect block that shocks nearby enemies, the next with a dodge that cuts back. The first elite of the visit offers a second pick that leans toward the first.
- **Why it makes this game better:** Every run starts with a choice about how to fight, within two minutes. On a map that never changes, the hero has to be what changes.
- **Reuses:** the 12 boons and `RollDraft` in `NagaraStoryTypes.h` (it already favours the branch you own), `NagaraBoonScreen.cpp`, and the `OfferBoon` kind in `NagaraInteractable.cpp`. The draft must use the run seed: today it is seeded from the object's name or position, so it would offer the same three every time.
- **New models:** none. A shrine piece already in the project can mark the spot.
- **Size:** small.
- **Main risk:** some boons may be too weak to notice. "Reduces cooldowns" is a poor first pick. Limit the opening draft to boons that visibly change a move: Warden's Counter, Bastion Pulse, Mirage Edge, Quarry Breaker.
- **Cheapest fun test:** Play the first camp three times, each with a different opening boon. If the owner can't say how the three fights differed, fix the boons before adding more picks.

### 2. Fights you can hear · BUILD FIRST

- **What the player sees and does:** Steel rings on a block, thuds on a body and cracks when a guard breaks. Each raider attack has its own wind-up sound, so the player can parry one from behind. The forest has a quiet bed of wind and water, and a drum layer comes in when a camp wakes and stops when the last raider falls.
- **Why it makes this game better:** A raider's normal wind-up lasts 0.36 s, about 11 frames at 30 FPS, and is shown only by a light and a pose. An attack from off screen gives no warning at all. Sound fixes that fairness problem, and it makes every fight already built feel heavier at almost no graphics cost.
- **Reuses:** the five sound classes and the volume settings, the `Sound` slot in `NagaraAstraTypes.h`, hit results in `NagaraCombatComponent.cpp`, tell starts in `NagaraEnemy.cpp`, camp wake and clear in `NagaraMapGenerator.cpp`, and `Tools/Audio/gen_loot_sounds.py`, which already makes placeholder sounds without a download. The main project at `D:/AI/Game` also holds nature and water loops (`AMB_Nature`, `AMB_Water`, in the spatial audio tools pack) that could be the forest bed, if their licence allows it.
- **New models:** none.
- **Size:** medium. The plan puts audio in M5, near release. I would move this first layer forward, because timing and fairness are being tuned now without it.
- **Main risk:** script-made sounds can be thin or annoying. Better ones mean a free sound pack, and that download needs the owner's OK. Vary the pitch and keep 3-5 versions of each hit.
- **Cheapest fun test:** Make eight sounds only: swing, body hit, block, perfect block, guard break, normal tell, heavy tell, death. Fight the same arena group with sound off, then on. Then have a raider attack from behind ten times each way and count the blocks.

### 3. The same valley, a different day · BUILD FIRST

- **What the player sees and does:** Each visit puts the valley in one of three states, named in a line at the start and visible from the first hill.
  - **Gathered:** fewer camps, but each is bigger, has an elite and drops better loot.
  - **Scattered:** the camps are thin, and awake pairs of raiders stand along the main trail.
  - **Low fog:** raiders notice the hero much later, and the hero sees them much later too.
- **Why it makes this game better:** It keeps the owner's fixed map and changes what the player does on it. Knowing the land becomes useful ("they're gathered, so I'll take the river side") instead of making the second visit stale.
- **Reuses:** camp building and `SpawnSpec` in `NagaraMapGenerator.cpp`, its `WakeDistance` (13 m), the fog controls in `ApplyAtmosphere`, the run seed in `NagaraRunSubsystem.cpp`, and the banner in `NagaraRouteSubsystem.h`.
- **New models:** none.
- **Size:** medium.
- **Main risk:** it partly reopens the 2026-12-12 decision that every visit is the same map. Land, trails and places stay fixed, but who is there and how far you can see would change, so the owner must agree (question 2). The states may also feel like small number changes. Each must alter the first five minutes, or it should go. Denser fog must also be measured at 30 FPS. Side missions keep their places and their own enemies in every state.
- **Cheapest fun test:** Build Gathered and Scattered behind a launch switch. The owner plays ten minutes of each without being told which is which, then describes the difference.
- **Not the same as Vows** (file 03 §6, after release). Vows are opt-in difficulty. This changes the situation, not the difficulty level.

### 4. Use the ground as a weapon

- **What the player sees and does:** Some camps sit below a stack of tied logs or beside a loose boulder. One heavy hit frees it, and it rolls through the camp. Raiders can also be knocked into a swinging log the Company hung to guard its loot.
- **Why it makes this game better:** With one enemy type, the place has to make fights differ. It also gives heavies and Vajra Breaker a use beyond damage, and it rewards looking before charging in.
- **Reuses:** `ANagaraSwingTrap` in `NagaraTraps.cpp` (already hurts raiders), `ANagaraBoulder` in `NagaraPhysicsProp.cpp`, `NagaraBreakableActor.cpp`, the physics limits in `NagaraPhysicsSubsystem.cpp`, and the `dead_tree_trunk_02` model. Boulders don't damage raiders yet, so that link is new.
- **New models:** one log stack with rope, made in Blender from the trunk already in the project.
- **Size:** medium.
- **Main risk:** rolling objects get stuck or miss on uneven ground. Use one heavy body on a fixed, tested slope, and place 3-4 by hand. Keep them away from the shrine sites, where the old traps were removed on purpose.
- **Cheapest fun test:** Put one boulder above four raiders in a test arena. Give the owner five tries. If they set it up on purpose by the third, it works.

### 5. Break their nerve

- **What the player sees and does:** Execute an elite in front of his crew and the others react: one drops his guard, one backs away, one runs and leaves his loot. Leave the elite for last and the crew fights to the end.
- **Why it makes this game better:** It makes "who first?" a real question in every group fight, and raiders read as people. It also rewards the execution, the best-looking move in the game.
- **Reuses:** the finisher code and `ForceStagger` in `NagaraEnemy.cpp`, the enemy list in `NagaraEnemyCoordinatorSubsystem.cpp`, and the loot drop code. Running away is new behaviour.
- **New models:** none. One frightened back-step clip would help, and a current clip can stand in.
- **Size:** small for the flinch and dropped guard, medium with running away.
- **Main risk:** fights could end too easily, and chasing runners is dull. At most one raider runs, and he drops his loot as he starts.
- **Cheapest fun test:** Build only a 1.5 s stagger on every raider within 8 m of an executed elite. Watch whether the owner starts going for the elite first.

### 6. The one who got you

- **What the player sees and does:** The raider who killed you is waiting near that spot on the next visit, now an elite, wearing a piece of your lost gear as his trophy. Beat him to take the piece back. If he beats you again, he keeps it and gets one new move, up to a limit.
- **Why it makes this game better:** It gives a personal reason to start another run straight after a death, and it uses the fixed map well, because the player knows where to go.
- **Reuses:** killer and death details from `GetDeathTelemetry`, the death and gear screens, `ApplyEliteTuning`, and `NagaraLootDrop.cpp`. The save needs a new field and version number.
- **New models:** none. A colour change and the gear piece's loot beam above him are enough at first.
- **Size:** medium.
- **Main risk:** it softens the approved rule that you keep one piece and lose the rest, so the owner must agree. A struggling player could also feed him, so cap his growth. From memory, Warner Bros. holds a US patent on the enemy system in *Shadow of Mordor*. I have not checked what it covers; someone should before release.
- **Cheapest fun test:** Skip the save. Within one session, respawn the killer as an elite with one lost piece. After three deaths, see whether the owner goes for him or ignores him.

### 7. An archer whose arrows hit anyone

- **What the player sees and does:** An archer holds a high spot and draws slowly, with a visible aim line. The arrow hits whoever is in the way, so the player can step behind a raider and let him take it. A perfect block sends it back.
- **Why it makes this game better:** Every current fight is solved by standing still and timing blocks. One ranged enemy makes the player move, and the crossfire makes them think about where everyone stands.
- **Reuses:** the Husk Archer design (2026-12-01 roster §2.1) and its planned model. New here are arrows that hit raiders. The attack data and tells in `NagaraEnemy.h` and the ranged flag in the token system already exist. Arrows should be line traces, not physics objects.
- **New models:** archer, bow and arrow, already in the first Meshy batch.
- **Size:** large. The stand-in version is medium.
- **Main risk:** being shot from off screen feels unfair, so idea 2 must come first. A new character also costs video memory.
- **Cheapest fun test:** Give a standing raider body an aim line and a trace shot, then add two normal raiders. If the owner uses a raider as cover without being told, order the model.

### 8. Read the valley by its smoke

- **What the player sees and does:** Each live camp sends up a thin column of smoke, visible over the trees. Clear the camp and the smoke stops for the rest of the visit. Birds lift off the trees just before a camp notices the hero.
- **Why it makes this game better:** The player plans a route by looking at the land instead of the map, and can see from any hill what they have changed. The smoke also shows which state the valley is in (idea 3).
- **Reuses:** `CampState` and the camp fires in `NagaraMapGenerator.cpp`, the `M_ED_MistCard` material (in `Content/ElectricDreams/Materials`) as a starting point, and the bird flocks proposed in the 2026-12-10 ambient-life doc (not built).
- **New models:** none for smoke. The birds come with the ambient-life pass if it is approved.
- **Size:** small for smoke, medium with birds.
- **Main risk:** fog may hide the smoke, and large see-through sheets are slow to draw. Use one narrow card per camp and check it from three hills.
- **Cheapest fun test:** Add smoke to three camps and turn the minimap off. Ask the owner to find a fight, and see whether they look up.

---

## 3. Why these three first

1. **The opening boon** gives the most for the least work. The boons, the screen and the choice rules already exist.
2. **Sound** improves every fight already in the game, and the boss too. Idea 7 depends on it.
3. **A different valley** fixes the weakness the fixed map created. Smoke (8) then makes it readable.

Together they need no new models, and each covers a different gap: how I fight, how the fight feels, and why this visit is not the last one.

The owner also asked for more models. My advice is to spend the model budget on the boss, shield raider and archer already on the list. New silhouettes that change a fight are worth more than new props.

**How to know it worked:** the owner plays three runs in a row after these are in. The local log (`NagaraPlaytestLog.cpp`) already records session, level and death events, and it had no human sessions as of 2026-12-14. The question is whether the owner starts run three without being asked.

---

## 4. Rejected ideas

| Idea | Why not now |
|---|---|
| Factions that fight each other | Needs new targeting, hit rules and at least one more enemy type |
| Ring a bell to draw camps to you (hook in file 15 §3.2) | The best runner-up; the bell isn't built and its look waits on an owner answer |
| Kill sleeping raiders quietly | Overlaps the quiet option in the rescue mission being built |
| Temple lamps that light as you progress | A good idea, but already decided on 2026-11-30; schedule it after the slice |
| Spending gold at shrines | Nothing gives the player gold yet |
| A rival hunter who roams the valley | Idea 6 gives a similar feeling with far less work |
| A timer that makes enemies stronger | Punishes exploring, which the valley is built for |
| Optional difficulty vows | Already set for after release |
| Focus points and sword techniques | New abilities are cut until release, and the boons do a similar job |
| Boons that combine across two branches | Worth doing once players have tried the single ones |
| Climbing and a grappling rope | Would need new animation and a recheck of every wall and boundary |
| Swimming and diving | Already deferred by the owner, and it needs a new animation set |
| Day turning to night during a visit | Costly light changes and a full look pass for little change in play |
| Heavy rain that raises the river | Risks 30 FPS and would undo checked paths |
| Fire that spreads through grass | Too many effects for this graphics card, and hard to keep fair |
| Fully breakable houses | Too many moving pieces; a few breakable walls would do |
| Deer, foxes and other large animals | The ambient-life doc already defers them to the final art |
| A companion who fights beside you | Large AI job, and who it is would be a story decision |
| A replay of your last five seconds on death | Costs memory and time; the death screen already names the killer and gives a tip |
| A narrator who comments on each run | Needs a lot of approved writing and voice work |
| A daily challenge seed | Today the seed changes only loot; look again if ideas 1 and 3 are built |

No cut feature is argued back in. The one schedule change I recommend is moving the first layer of sound ahead of M5.

---

## 5. For the owner

1. Approve ideas 1 and 2 as the next play work, after the fix that returns a death to world 1?
2. For idea 3: may camps and fog change between visits while the map itself stays fixed? I recommend yes. It is the main answer to "why play again?" on a fixed map.
3. For sound: placeholders made by script, or approve a free sound pack? I recommend starting with the eight script-made sounds and choosing a pack once they prove the timing.
4. For idea 6: may a lost gear piece be won back once? I recommend yes, but only after the three-death test.
