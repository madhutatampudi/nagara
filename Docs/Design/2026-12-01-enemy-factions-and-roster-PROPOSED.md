# Enemy factions and roster (PROPOSED)

**Date:** 2026-12-01 · **Status:** everything below is PROPOSED except the one line marked APPROVED. Every faction, enemy and person name is PLACEHOLDER (English working names; the Sanskrit-root naming pass comes after the owner picks what stays). No code, map or asset is changed by this document.

**APPROVED (owner, 2026-12-01, option C):** hostile things in the forest are human factions with their own motives, who also fight one another, and guardians the forest grew to protect itself, which can no longer tell friend from foe. (`Docs/Decisions.md`, Story Bible §2A.6.)

**Kept OPEN on purpose:** the cause of the fall; why the guardians lost their judgement; whether any enemy recognises the hero; why relics carry Astra; whether the forest is a source of Astra; who the neighbours are. Nothing below answers these. Where an enemy's look would answer one, it is listed as an owner decision in section 6.

**Numbers:** the game has one generic melee enemy today. Its stats are the baseline here:
- hero: 100 HP;
- grunt: 90 HP (+15 per difficulty), swing 12, charged swing 20, poise 30, engages at 6.5 m;
- elite: 220 HP, swing 18, charged 28;
- keep raider: 85 HP, swing 11, charged 18.

Everything else is a proposal measured against these. None of the five roster enemies is built in code yet.

---

## 1. The four sides

The forest is not "the hero against monsters". It is four sides that want different things from the same ruins, and they hurt each other as often as they hurt him.

| Side | What they want | Where they are strongest | Who they fight |
|---|---|---|---|
| **The Salt Company** (outsider salvagers) | Metal, timber and specialists' tools to carry out and sell | World 1 Highland Valley (Raiders' Keep), World 5 Highland Pass (their road out), World 3 River Steps (barges) | Everyone who slows the haul |
| **The Ash Vow** (a hard-line remnant of the kingdom's own people) | To "restore" the kingdom with only the counted, and to burn every road outsiders came in by | World 4 Deepwood Gorge (canopy ruins), World 2 Wetland Pools (their spore beds) | The Salt Company first, newcomers second, the hero once he starts bringing the uncounted home |
| **The Rootborn** (forest-grown guardians) | Nothing a person would call a want: to keep things out | Every world; densest where the old specialists' works stand | Anything that moves in their ground, including each other's targets |
| **The Tollkeepers** (some uncounted newcomers who turned hard) | To be left alone, and paid | Crossings: bridges, fords, the one pass | Only whoever refuses the toll |

**Why this shape (my reasoning):**
- **The Ash Vow mirrors the hero.** They also want to restore the kingdom, but they mean a smaller, purer one. That makes the hero's goal (APPROVED: bring the scattered survivors back and renew the covenant) a moral choice rather than a quest marker. The approved "divided last generation" is where they come from.
- **The Salt Company gives the open world its pressure without making the neighbours invaders.** They are crews who came after the fall to strip what was left. Who sent them, if anyone, stays OPEN.
- **The Tollkeepers keep the approved injustice (uncounted newcomers) human.** Most newcomers are survivors the hero can bring home. A few, abandoned twice, now charge for passage. They are the one side you can often talk past (section 4).
- **The Rootborn are the "wild" threat and the mystery.** They protect the specialists' old works, they do not care who you are, and nobody knows why they stopped telling people apart.

**Infighting is a gameplay feature, not just flavour.** The four sides meet in the open world. An Ash Vow knife squad hunting a Salt Company haul team is a fight the hero can join, wait out, or turn: let them wear each other down, then clean up. A Rootborn guardian woken by the noise attacks whoever is closest. The generator already places camps. A "third-party" encounter tag would let two sides spawn together, hostile to each other.

---

## 2. The five roster enemies, re-read for option C

The concept sheets in `Docs/Characters/CharacterBlueprint.md` were drawn before option C. Each is kept as close to its sheet as possible. The "why it looks like that" line is what makes the sheet fit. Changes to the sheet itself are owner decisions (section 6).

### 2.1 Husk Archer (was "Undead Archer, The Forsaken") · Rootborn · ranged

**Looks (sheet):** 6'2" skeletal figure, torn hood, rusted straps, glowing eyes, a bow that glows, glowing arrows.

**Why it looks like that:** it is not a dead man walking. A levy archer fell at a watch post, and the forest grew a guardian *through* what was left. Roots run inside the old armour and the bones like a frame inside a kite. The hood and straps are the archer's own; the bow is half wood, half root that has grown along the stave. The forest learned the shape of an archer from the body it grew in, so the guardian stands and draws like one. It does not know that it does. Its eyes and arrows glow with the Rootborn light (colour: owner decision 6.1).

**Personality:** patient, unhurried, without malice. It never taunts and never hurries. It holds a post. When it loses sight of the hero it returns to the exact spot it was grown at, and stands the way a sentry stands.

**Backstory hook (environmental, no text):** every Husk Archer stands at a real old watch post: a notched post, a fallen signal horn. Players who notice will start reading archers as "a watch post was here".

**Attributes (PROPOSED):**

| HP | Damage | Poise | Speed | Range | Weak to |
|---|---|---|---|---|---|
| 60 (+10/difficulty) | arrow 10, volley 3×7 | 15 | slow walk; does not run | holds 10-16 m; sees 30 m | anyone who closes in; one heavy hit staggers it |

**Patterns:** single shot (aim line, long wind-up; perfect block reflects a stagger), three-arrow volley (aim line splits; dodge through the gap), step back when the hero is inside 5 m. Only one archer per group fires at a time.

**What the player learns:** open ground near old posts is watched. Close the distance under cover.

### 2.2 Hush Knife (was "Shadow Warrior, The Silent Blade") · Ash Vow · flanker

**Looks (sheet):** lean, hood and face mask, glowing violet eyes, layered dark leather and purple cloth, two curved daggers, throwing knives, smoke bombs.

**Why it looks like that:** they are scouts' tradecraft turned to killing. The violet "eyes" are not eyes. They wear a paste of **lamp-moss**, a glowing fungus the Ash Vow farm in the Wetland Pools, on the edge of the mask, so they can see each other in the canopy dark without lighting a fire. The same moss stains their cloth purple. Curved knives are forest-worker's hook blades, made for cutting vine and rope, sharpened on both edges. The smoke is burnt moss spores.

**Personality:** disciplined, proud, certain. They do not shout because the old scouts did not shout. They believe they are the last people doing the work the specialists abandoned.

**Backstory (PROPOSED; owner decision 6.2):** many are former kingdom scouts, or their children, who survived the fall and followed the Ash Vow's teaching that the kingdom died because it let the uncounted in. Some knew Ysa (the camp's scout). One squad leader in World 4 can be Ysa's old route partner. If he is spared after the fight, she has to decide what to say to him.

**Attributes (PROPOSED):**

| HP | Damage | Poise | Speed | Range | Weak to |
|---|---|---|---|---|---|
| 70 (+12/difficulty) | slash 9 ×2, thrown knife 6 | 12 | fast; dash 6 m | melee; knife 12 m | a perfect block or Astra hit ends the flurry |

**Patterns:** flank dash and two-hit (violet shimmer, cloak flutter), feint (only after the hero has dodged it a few times), thrown knife from a canopy perch, smoke escape once when badly hurt (repositions, no heal). They are never fully invisible.

**What the player learns:** watch the edges of the screen and the canopy, and dodge late.

### 2.3 Salt Breaker (was "Demon Knight, The Fallen") · Salt Company · heavy elite

**Looks (sheet):** 7', black metal with crimson trim, spiked shoulders, horned helmet, demonic facial features, red eyes, oversized greatsword, chains and trophies.

**Why it looks like that:** a Breaker is a man, a big one, picked by the Company to break doors, gates and anyone who stands in one. The "demonic face" is a **helm-mask hammered from a Rootborn beast's skull plate**, horns and all: the Company hunts the guardians and wears what it takes. The red "eyes" are two slits of red trade glass in that mask. His metal is outsider steel blacked with oil against the forest damp, which is why it is black where everything the kingdom made is gold and wood. The chains carry what he has salvaged: tool heads, bell clappers, a door ring. The greatsword is two salvaged blades forge-welded, which is why it is too big.

**Personality:** a working man who likes his work too much. He talks during the fight (short barks: "Hold still." "That's mine."). Unlike the Ash Vow, he has no cause. He is paid by weight hauled.

**Backstory hook:** the World 1 Raiders' Keep is a Company depot, so its boss is a Breaker (section 3.1).

**Attributes (PROPOSED):**

| HP | Damage | Poise | Speed | Range | Weak to |
|---|---|---|---|---|---|
| 260 (+25/difficulty) | slash 18, overhead 30 (guard break), slam 22 in a 4 m ring | 80 | slow; one heavy charge | melee 3.5 m | patience; Astra and heavy hits to break poise; his back |

**Patterns:** horizontal slash (gold flash; block costs a lot of guard), overhead guard break (red glow; dodge sideways), ground slam (red ring; leave it), three-hit chain below half health (roar first), guard stance (needs a heavy or Astra to break).

**What the player learns:** a duel has a rhythm. Blocking is not always right.

### 2.4 Moss Reciter (was "Sorcerer, The Arcane Master") · Ash Vow · caster

**Looks (sheet):** 6', slim, hooded, violet robes with gold embroidery, violet eyes, forehead markings, a staff with a stone, floating fragments, rings, scrolls.

**Why it looks like that:** there is no sorcery in it. A Reciter is an Ash Vow member trained in the old knowledge keepers' craft: plants, fungus and fire. The "spells" are **lamp-moss spore-craft**:
- the violet circle on the ground is a spore sack thrown and lit, which bursts after a fuse;
- the "floating fragments" are glowing spore husks drifting off a censer at the top of the staff (the stone is the censer);
- the "teleport" is a smoke burst and a hide dug beforehand.

The gold embroidery is a knowledge keeper's robe, taken from the dead or kept from before. The forehead marking is the Ash Vow's own: a line of moss ash, the count-mark of the "counted".

**Personality:** calm, articulate, contemptuous. The Reciter is the one Ash Vow member who speaks to the hero, in a reasonable voice, saying unreasonable things ("You carry them back to a covenant that never wanted them. We are only finishing what it started.").

**Backstory (PROPOSED; owner decision 6.3):** the Reciters are the Ash Vow's teachers. Most were advisory voices in the old Assembly (APPROVED: knowledge-keeper voices were advisory), and nobody listened. Now people listen. This is the same wound as Old Haddu's, which went the other way.

**Attributes (PROPOSED):**

| HP | Damage | Poise | Speed | Range | Weak to |
|---|---|---|---|---|---|
| 80 (+12/difficulty) | spore burst 16 (1.5 s fuse), drifting husk 8 | 20 | normal; keeps 12-20 m | ranged | being reached; the cast pause after the smoke hide |

**Patterns:** ground mark (violet circle, 1.5 s fuse), drifting husk (slow; block or outrun), smoke hide once when cornered (reappears far away; short pause to punish), and, new, **wind-up "ignite"**: lights every unburst sack at once, so the hero has to leave a zone instead of a circle.

**What the player learns:** a fight is a space, not a target. Kill the support first.

### 2.5 Thornback (was "Forest Beast, The Wild Guardian") · Rootborn · quadruped

**Looks (sheet):** 4 ft at the shoulder, dark fur, bark-like armour plates, thorns, glowing growths, glowing eyes, heavy claws, a scarred muzzle.

**Why it looks like that:** this one was an animal first, a large forest cat, and the forest is still growing over it. The bark plates and thorns are Rootborn growth spreading over a living body, and the growths glow where it is thickest (colour: owner decision 6.1). Younger Thornbacks are mostly cat; old ones are mostly wood. The scarred muzzle is from the Salt Company's hunters, who want its plates for Breaker helms (2.3). The two sides already have a history before the hero arrives.

**Personality:** territorial, never cruel. It warns before it attacks (growl, crouch). If the hero leaves its ground it stops following. It is the one enemy that can be *avoided* by reading it.

**Attributes (PROPOSED):**

| HP | Damage | Poise | Speed | Range | Weak to |
|---|---|---|---|---|---|
| 140 (+18/difficulty) | pounce 20, bite 12, claw 10 | 45 | fastest enemy; pounce from 10 m | melee | a sideways dodge on the pounce; it lands in recovery |

**Patterns:** pounce (crouch, growl, glow; dodge sideways), bite (head draws back; blockable), claw pair, circle between attacks, and **warn-and-wait** (stops at its boundary; walking away ends the fight). It needs a four-legged model and rig (unchanged from the roster).

**What the player learns:** not every fight must be fought. The forest has boundaries.

---

## 3. Named elites and bosses (Story Bible §12 profiles)

### 3.1 The Factor of the Keep (World 1 boss; a Salt Breaker) · Salt Company

- **Before:** a debt-bonded quarryman from beyond the forest edge. The Company bought his debt and gave him a mask.
- **Protects or wants:** the keep's tally board. Every crate he sends out pays down what his family owes. He is three crates short.
- **Believes happened:** the forest people killed themselves fighting over who counts. He says it as a joke; he half-believes it.
- **Why he opposes the hero:** the hero is taking things back, and things are crates.
- **Recognises him?** No (OPEN rule respected).
- **Fears:** going home still owing.
- **Dangerous because:** a Breaker's moves, plus he fights at the tally board, where his crew hauls crates into the arena as cover and as missiles.
- **Learnable before the fight:** the tally board, the family tokens nailed above it, two crew members arguing about pay.
- **After the fight:** the crew scatter or surrender (owner choice per run: let them go, or drive them off). The tally board drops a **Company manifest**: the first sign that the Salt Company is shipping *tools* (relics) specifically, and to someone.
- **Changes understanding:** the salvagers are poor men working for someone richer and further away. Who that is stays OPEN.

### 3.2 The Assessor (World 4 elite and chapter antagonist; a Moss Reciter) · Ash Vow

- **Before:** a counting clerk of the old covenant. Her job, every 25 years (APPROVED renewal interval), was to keep the roll of who was counted.
- **Protects or wants:** the last roll, which she still carries. She wants the covenant renewed with only the names on it.
- **Believes happened:** the kingdom fell because it grew faster than its count. Too many uncounted, too much trade, too many roads. She believes this sincerely and can quote numbers.
- **Why she opposes the hero:** he is renewing a covenant with people she would leave out. To her, that is repeating the mistake.
- **Recognises him?** OPEN. (Her roll could later matter to the identity mystery. Section 6.4 lists this as a hook only.)
- **Fears:** that the roll is wrong. That she was counting the wrong thing all along.
- **Dangerous because:** she never fights alone. Hush Knives screen her, and she fights in canopy ruins where she can see the whole floor.
- **Learnable before:** burned toll posts, a newcomer lane with its doors marked in moss ash, a Hush Knife who will not burn one door because his mother lived there.
- **After:** if beaten, she can be spared (PROPOSED choice) and brought to camp as a prisoner, where justice is repair, not punishment (APPROVED). The camp then has to decide what repair she owes. This is a story beat with real tension, not a reward.
- **Changes understanding:** the hero's goal and hers are the same words with different lists.

### 3.3 The Old Thornback (chapter 1 "Forest Guardian" placeholder boss) · Rootborn

- **Before:** the oldest Thornback, now almost all wood: a walking thicket with an animal's skull inside it.
- **Protects:** a specialists' work it was grown beside (a weir, an archive root-hall or a seed store; which one is an owner choice, and it must not settle the cause of the fall).
- **Believes:** nothing. That is the horror and the sadness of it.
- **Why it opposes him:** he is in its ground.
- **Recognises him?** OPEN. A pause before its first attack, which is never explained, would be allowed by the rules without settling anything.
- **Fears:** fire (the Ash Vow's way of clearing Rootborn).
- **Dangerous because:** arena-wide sweeps, roots that erupt along a line, and a pounce from across the arena.
- **Learnable before:** Salt Company hunters' camps with its plates drying on racks, and a broken Breaker helm.
- **After:** the work it protected opens. The thicket stops moving and starts to flower (a visual beat, not lore).
- **Changes understanding:** the guardians were protecting something on purpose, even if they no longer know why.

---

## 4. New enemy ideas (brainstorm)

Twelve new ideas across the four sides (Salt Company 3, Ash Vow 3, Rootborn 4, Tollkeepers 2; the built Raider is listed for reference), each tied to a world. Stats are PROPOSED. "Build" says what it needs: **reuse** = the current humanoid rig and animations, **new rig** = it needs a model and rig first.

### Salt Company

| Enemy | World | Looks, and why | Personality | Patterns (tell → counter) | HP / dmg / poise | Build |
|---|---|---|---|---|---|---|
| **Raider** (built) | 1, 5 | Mismatched outsider leathers, salvaged kingdom pieces worn wrong (a gold bracer used as a shin guard) | Bored, greedy, brave in groups | Swing, charged swing (existing) | 85 / 11-18 / 30 | built |
| **Hook Hauler** | 1, 3 | Heavy apron, a cargo hook on a chain; crane-workers' hands | Practical, shouts orders | **Hook throw** (chain rattles, 1 s) pulls the hero in → dodge sideways or block to snap the chain; drags crates as cover | 110 / 14 / 40 | reuse |
| **Pot Thrower** | 1, 5 | Satchel of clay fire-pots, scorched sleeves | Nervous, keeps distance | **Lobbed fire-pot** (arcing shadow on the ground) leaves fire for 4 s → leave the shadow; panics and flees when alone | 60 / 15 + burn / 15 | reuse |
| **Barge Pole** | 3 | River crew, long iron-shod pole, rope-scarred forearms | Laughs, enjoys the reach | **Sweep** at 4 m (pole dips) → jump or dodge back; **shove** off river steps (knockback into water) → brace with block | 100 / 12 / 35 | reuse |

### Ash Vow

| Enemy | World | Looks, and why | Personality | Patterns | HP / dmg / poise | Build |
|---|---|---|---|---|---|---|
| **Ash Sworn** (rank and file) | 2, 4 | Grey-ash-smeared skin over kingdom clothes, count-mark on the brow; carries a woodcutter's axe and a torch | Zealous, young, frightened | Axe chop; **torch throw** sets brush alight (spreads 3 s) → move or fight on burnt ground | 90 / 13 / 30 | reuse |
| **Canopy Drop** | 4 | Climber's harness, rope, hook-knife; lamp-moss on the rope so others see the line | Silent, swift | **Drops from above** (a glowing rope line appears 1.2 s before) → dodge off the line; climbs back if missed | 65 / 18 (drop) / 10 | reuse (+ rope prop) |
| **Moss Warden** | 2 | Wades the spore beds in waxed cloth and a sealed mask, a censer flail | Devout gardener | **Spore cloud** (censer swings, cloud rises) slows the hero → step out; flail swing | 150 / 14 + slow / 50 | reuse |

### Rootborn

| Enemy | World | Looks, and why | Personality | Patterns | HP / dmg / poise | Build |
|---|---|---|---|---|---|---|
| **Reed Lurker** | 2 | Grown through a drowned boat and its oars; reeds for hair, a hull plank for a back | Still as the water until touched | **Bursts from the pool** (bubbles, ripple ring 1.5 s) and grabs → dodge out of the ring; grab is escaped by mashing | 120 / 16 / 40 | new rig |
| **Weir Warden** | 3 | An old stone weir that stood up: masonry blocks held by roots, water running through it | Slow, immovable | **Floods a step** (water rises at its feet) pushing the hero downstream; stone fist | 300 / 20 / 120 (elite) | new rig |
| **Cairn Ram** | 5 | A mountain ram grown over with stacked flat stones, like a waymark cairn walking | Stubborn, territorial | **Charge** down a slope (head lowers, hooves scrape) → dodge; it cannot turn mid-charge | 130 / 22 / 60 | new rig |
| **Lantern Husk** | 4 | A canopy-house lantern post that grew legs: a root frame around an old hanging lamp that still glows | Wanders, curious, harmless until hurt | **Calls Rootborn** (lamp pulses) to bring nearby guardians → kill it first or avoid it | 50 / 0 / 10 (support) | new rig |

### Tollkeepers (uncounted newcomers who turned hard)

| Enemy | World | Looks, and why | Personality | Patterns | HP / dmg / poise | Build |
|---|---|---|---|---|---|---|
| **Toll Guard** | 3, 5 | Mixed outsider and forest clothes (two cultures, as their families are); a spear and a plank shield painted with a household sign, not the covenant's | Tired, hard, fair by their own rules | Spear jab, shield push; **calls for the toll first** | 100 / 13 / 45 | reuse |
| **Toll Chief** | 5 | A grandmother with a crossbow and a ledger | Bargains, remembers who paid | Crossbow (aim line), commands guards | 120 / 18 / 40 | reuse |

**Tollkeeper mechanic (PROPOSED):** a crossing has a toll: run currency, a relic, or a favour. Pay, and they let the hero pass and remember it. Refuse, and it is a fight. Bring their kin home to the camp first (a survivor quest) and the toll is waived: they become a survivor household. This is the one enemy side the hero can win over, and it shows the covenant question in play.

---

## 5. How the sides meet in a run (encounter ideas)

1. **Haul under fire (World 1):** a Hook Hauler and two Raiders drag crates along a road; Hush Knives ambush them; the hero arrives mid-fight. Help either side, or wait.
2. **Burn line (World 2):** Ash Sworn set brush alight to drive out a Reed Lurker. Fire spreads toward the hero's path. Rootborn attack the burners.
3. **The ford (World 3):** Tollkeepers hold a ford a Salt barge wants to cross. Pay the toll, and the barge crew turns on the hero instead.
4. **Lantern in the fog (World 4):** a Lantern Husk wanders a canopy ruin. Kill it quietly, or it calls a Husk Archer and a Thornback onto a Hush Knife squad and onto the hero.
5. **The pass (World 5):** a Breaker escorts the Company's last cart out of the forest. The Cairn Rams own the slopes. Starting a fight on the slope wakes them.

---

## 6. Owner decisions (each with my recommendation)

**6.1 The Rootborn glow colour.** The sheets give the archer and the beast emerald, the hero's Astra colour. Keeping it implies the forest is a source of Astra, which is OPEN.
- (a) **Cold blue-white foxfire**, like rotting-wood light. It reads as "the forest", not Astra, and stands out in the teal fog. **Recommended.**
- (b) Keep emerald, and accept that it points the mystery at the forest.
- (c) Pale sap-amber.

**6.2 Are the Hush Knives former kingdom scouts?** The roster said enemies are not assumed to be former specialists.
- (a) **Yes, many are former scouts or their children.** This gives Ysa a personal stake. **Recommended.**
- (b) No: the Ash Vow trained them from scratch after the fall.

**6.3 Are the Reciters' powers real magic?**
- (a) **No: spore-craft and fire, the old knowledge keepers' plant lore turned to war.** It keeps Astra special and the Ash Vow human. **Recommended.**
- (b) They use stolen relics. This touches why relics carry Astra (OPEN).

**6.4 The Assessor's roll.** May it later hold a clue for the identity mystery, for example a name, or a missing name?
- (a) **Keep it as an unused hook; decide when the identity is decided.** **Recommended.**
- (b) No link: it is only a political object.

**6.5 The Dragon Lord** (major boss on the concept sheet). Option C has no dragons.
- (a) **Park it** until the cosmology rounds. **Recommended.**
- (b) Rework it as the oldest Rootborn of all, grown from something enormous.
- (c) Drop it.

**6.6 Changes to the concept sheets** if 6.1-6.3 are approved:
- the Demon Knight's "demonic facial features" become a beast-skull helm-mask over a human face;
- the Undead Archer keeps its bones, with roots visibly running through them;
- the Sorcerer's "floating spell fragments" become drifting spore husks;
- the glow colours change if 6.1(a) or (c) is picked.

**6.7 Names.** After the picks, a Sanskrit-root naming pass (Phase A decision 19), checked against real deities, scriptures and sacred or mythological beings. Until then every name here is PLACEHOLDER.

---

## 7. Build notes (for later; nothing is built from this document)

- Thirteen of the eighteen enemies here are humanoid and reuse the hero's rig family: Raider, Hook Hauler, Pot Thrower, Barge Pole, Ash Sworn, Canopy Drop, Moss Warden, Toll Guard, Toll Chief, Hush Knife, Salt Breaker, Moss Reciter and Husk Archer. Five need new rigs: Thornback, Reed Lurker, Weir Warden, Cairn Ram, Lantern Husk.
- Existing systems that carry most of this: the tell language, attack tokens, poise and guard, the encounter placer in the map generator.
- New systems: a hook pull (Hook Hauler), ground fire (Pot Thrower, Ash Sworn), slow zones (Moss Warden), a third-party camp tag (section 1), and a toll interaction (Tollkeepers).
- Recommended first build after approval: **Hook Hauler and Pot Thrower** in the World 1 Raiders' Keep. That uses the built Raider rig and the built keep, and gives World 1 a second and third enemy type.
