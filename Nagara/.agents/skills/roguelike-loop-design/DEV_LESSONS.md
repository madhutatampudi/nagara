# Roguelike developer lessons: what shipped wrong, how they found out, how they fixed it

Companion to [SKILL.md](SKILL.md). It's organised **by lesson**, not by game. Each entry gives the failure mode (shipped, or nearly shipped), how the team found it, how they fixed it, and what they'd do differently.

**Quote policy:**
- Text in quotation marks is copied from the linked page, which was fetched and checked on 17 Nov 2026.
- Text marked *(paraphrase)* is a summary, either because the source is a video, a third-party summary or a longer passage.
- Where a page is a journalist's summary rather than the developer's words, it says so.
- "What they'd do differently" is only attributed to developers when they said it. Otherwise it's labelled *(our inference)*.

Games covered: Dead Cells, Hades, Spelunky, Slay the Spire, The Binding of Isaac, Risk of Rain (2), FTL, Balatro, Returnal.

---

## Lesson 1: Find the fun in the loop before building the game around it

**Dead Cells (Motion Twin)**
- *Failure:* the project began as a different game, a planned follow-up to their browser zombie game Die2Nite. Bénard: "We tried it and tested it and we found it wasn't fun" ([Game Developer: Tuning Dead Cells](https://www.gamedeveloper.com/business/tuning-i-dead-cells-i-to-appeal-to-players-both-fast-and-slow)). Bénard's own blog post says Dead Cells "was at first thought as a Tower Defense" ([Dead Cells hybrid level design](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)).
- *How found:* internal testing and friends' feedback. A friend enjoyed a single-player version, which became the accepted direction *(paraphrase of the Tuning article)*.
- *Fix:* pivoted to a single-player action roguelite and kept only the "AI Director" pacing philosophy from the old design (hybrid article).
- *Do differently:* *(our inference)* treat the first version as a prototype to throw away, which is what saved them.

**Balatro (LocalThunk)**
- *Failure (pre-release):* the first design was "a very weird prototype. There were no Jokers, there were no blinds to select, the upgrade system consisted of randomly choosing a card from the deck and slapping a weird 'enhancement' on it" ([The Balatro Timeline](https://localthunk.com/blog/balatro-timeline-3aarh)).
- *How found:* continuous iteration on his own play. Jokers and boss blinds were added later; he also "create[d] (and quickly scrap[ped])" systems such as a separate reroll currency (same page). In an interview he says of the card-upgrade core that "none of that exists anymore" and the result is "unrecognizable" (YouTube English auto-generated captions 3:03-3:19, not an official transcript; [Dear Dwyery interview](https://www.youtube.com/watch?v=hIlL7QomlOk)). The written timeline stays the primary source.
- *Fix:* the Jokers-plus-blinds structure; CHIP x MULT scoring was there from the start.
- *Do differently:* he deliberately stopped working when he lost the drive, to avoid burnout, and came back later (timeline, March entry, *paraphrase*).

**Spelunky (Derek Yu)**
- *Lesson:* finishing is a separate skill. "Remember that the last 10% is the last 90%. You're never as close to being finished as you think you are." Restarting doesn't help: "Inevitably, you will hit that same wasteland again no matter how many times you start over" ([Spelunky book excerpt](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)).
- *What he did:* built the HD version on the finished Spelunky Classic: "it would have been so much harder if I had tried to rebuild Spelunky Classic over and over again until it came out as the remake" (same).

---

## Lesson 2: Players will find the safest dominant strategy. Watch them, then change the rules

**Dead Cells: ranged cheese**
- *Failure shipped:* unlimited ammo for bows and grenades. Players hung back and fired until fights ended, not the intended shoot-then-dash-in pattern *(paraphrase)*. Bénard: "It shouldn't be just pressing a button and it kills the enemy" ([Game Developer: Dead Cells "incorrectly"](https://www.gamedeveloper.com/design/how-watching-people-play-i-dead-cells-i-incorrectly-influenced-its-designers), quoting Rock Paper Shotgun).
- *How found:* post-launch observation of loadouts; many players equipped one or two ranged weapons.
- *Fix:* an ammo system that returns ammo on kill. That made bows too weak against bosses, so they added a second tweak; dual-bow builds became "viable but still difficult" *(article's words, not a dev quote)*.
- *Do differently:* *(our inference)* track equipped-weapon share from the start; a 2:1 ranged skew is an early warning.

**Dead Cells: the Forge locked players into comfort weapons**
- *Failure shipped (Early Access):* the Forge boosted specific weapons' stats, so players stuck with a few powerful weapons. Only a "small part of the community" objected, but the team felt "something was really off" ([Game Developer: Dead Cells criticism](https://www.gamedeveloper.com/design/how-player-criticism-helped-make-i-dead-cells-i-the-game-it-is-today)).
- *How found:* forum criticism. Bénard: "Most important feedback is negative" (same).
- *Fix:* the Forge now raises the chance of finding better weapons across the board.
- *Do differently:* take a minority complaint seriously when it points at a variety-killing incentive.

**Slay the Spire: a buff that created an infinite**
- *Failure shipped (Early Access):* Dual Wield had a low pick rate, so it was buffed to copy any card in hand. "It was totally broken... You could copy skills and go infinite... Going infinite is the number one thing we try to make really rare." Then: "So it was a change we thought was benign, found out quickly how degenerate it was and then gave it a slight nerf" ([Game Developer: Slay the Spire data](https://www.gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder)).
- *How found:* the metrics server showed players riding Dual Wield to victory.
- *Fix:* restricted copying to Skill cards.
- *Do differently:* they say they'd use the metrics approach again: "Any other game I make going forward I'd do something similar" (same).

---

## Lesson 3: You can't balance a combinatorial game by intuition. Instrument it

**Slay the Spire**
- *Problem:* "There's no way we can intuitively do it all correctly... we don't have a team of people to do this... [so] we took a data-driven approach" (Giovannetti, [Game Developer](https://www.gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder)).
- *How:*
  - they built a metrics server at the prototype stage;
  - "The first time we made our metrics, we had three graphs; now we have at least 90" (Yano, same);
  - the key metrics are pick rate when offered, and presence in winning decks.
- *Example fix:* players with many Power cards struggled against The Awakened One, so they reduced its strength gain and compensated with more damage. Without data "we'd just get people with anecdotal evidence" (Yano, same).
- *Caveat they state:* "The numbers are really useful but they're not telling us how things feel" (same).
- Talk: [GDC Vault: Metrics Driven Design and Balance](https://www.gdcvault.com/play/1025731/) / [YouTube](https://www.youtube.com/watch?v=7rqfbvnO_H0).

**The Binding of Isaac (2011)**
- *Failure shipped:* "we had save bugs, game-breaking bugs that wouldn't let you complete the game, bugs that would not reward unlocks and achievements". There were 100 items, 70% of which stack, so "all the testing in the world couldn't have prepared us for launch" ([Isaac postmortem](https://www.gamedeveloper.com/business/postmortem-mcmillen-and-himsl-s-i-the-binding-of-isaac-i-)).
- *How found:* players. "It was the day-one buyers that ended up fully testing Isaac for us, and I felt really shitty about that." Some bugs "took 100,000+ people four weeks to find" (same).
- *Fix:* daily patches for two weeks at launch, then a free mini-expansion, which "was filled with bugs" too (same).
- *Do differently:* McMillen admits releasing it untested: "I was just so worried it would suck that I wanted to get it out and over with" (same). *(Our inference)* use automated item-combination sims and a closed beta.

---

## Lesson 4: Death has to feel like a beginning, not a penalty

**Hades (Supergiant)**
- *Risk designed against:* rage-quitting at death in a game built on dying. Kasavin: "It was an explicit goal of our early development, to take the pain out of dying and having to restart... we had to make sure the moment of death isn't about rage-quitting" ([Game Developer: Hades narrative rewards](https://www.gamedeveloper.com/design/how-supergiant-weaves-narrative-rewards-into-i-hades-i-cycle-of-perpetual-death), quoting RPS).
- *How:* reactive events matched against run state. "Reactivity has always been a goal of our narrative design, to have those moments where you feel the game is paying attention" (same). The hub had to feel "less like losing and more like coming home" *(PC Gamer's words)*. Kasavin: "It was very exciting for us to see the house turn into a place you liked returning to" ([PC Gamer](https://www.pcgamer.com/a-journey-through-early-access-helped-make-hades-a-masterpiece/)).
- *Accessibility problem and fix:* God Mode, added in a December 2019 Early Access update. Kasavin: "If you could just blow through it, what's interesting about the game goes away... What if we just make you a little bit tougher?" It starts at 20% damage resistance, +2% per death, capped at 80%. He cautions: "I don't know that God Mode is transferable to other games because it's designed so specifically around the structure of Hades" ([Inverse](https://www.inverse.com/gaming/hades-god-mode-interview)).

**Dead Cells**
- *Design rule:* "Dying should be like 'woo yeah, I died, so I can do something new!'". It was built with a "very short game over to new game loop" (GDC 2019 talk as summarised by [Game Developer](https://www.gamedeveloper.com/design/the-secrets-of-dead-cells-smart-constraints-unlocking-the-vault-3); the second phrase is the article's wording).
- *Hidden help:* small player-favouring "cheats" (jump correction and orientation). The article reports that "most players will just think they did everything correctly", and that this let the team make the core harder (same; article's summary).

---

## Lesson 5: Fairness must be visible. Players accept death they can explain

**Spelunky**
- A 2009 analysis (not by Yu) notes that "it is always clear why the player died" and that "the player will never be killed by something they cannot see", because almost all off-screen action is paused ([Flow and Spelunky](https://www.gamedeveloper.com/design/flow-and-spelunky)).
- Yu on systemic danger: combine simple behaviours so attacks "feel coordinated", e.g. the snail's rising acid bubbles make gaps dangerous ([Spelunky excerpt](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)).

**Dead Cells**
- The "two-second combat" rule (normal enemies die fast) came from balancing a difficulty spike early in runs. The article's summary of the principle: "If a player is going to fail at something, even in a roguelike, they need to know why" ([Tuning Dead Cells](https://www.gamedeveloper.com/business/tuning-i-dead-cells-i-to-appeal-to-players-both-fast-and-slow); journalist's wording).

**Risk of Rain 2 (Hopoo)**
- *Problem named by the interviewer:* success can depend "more [on] what you find than how you play". Hopoo: "That is something that we as players have noticed in some games and are actively trying to design around". They made character skill central so players "can extend their run by playing smart... to help them bridge that gap" ([Game Developer: RoR2](https://www.gamedeveloper.com/design/how-moving-from-2d-to-3d-shaped-the-design-of-i-risk-of-rain-2-i-)).
- *Time as difficulty:* "The player never really feels safe, or like they can take a deep breath... There is always a balancing act to take time gathering more items to power up or racing against the timer" (same).

---

## Lesson 6: Variety from volume runs out. Make common content compelling

**FTL (Subset Games)**
- *Failure shipped:* the original plan was a deck of event cards, adding text whenever more variety was needed. "How hard could that be?" They reached "nearly 20,000 words", yet "One of the most common issues reviewers and players have with FTL is repetition of events" ([Game Developer mini-postmortems](https://www.gamedeveloper.com/business/a-mini-postmortem-roundup)).
- *How found:* reviews and player feedback after launch.
- *Do differently (their words):* "Perhaps our time would have been better spent finding ways to make common events more compelling rather than adding tons of unique events that lose their impact after the first encounter" (same).

**Spelunky**
- Yu warns: "It's easy to add more and more things to a randomized game and rely on what I think of as the 'free value' that randomization offers" ([excerpt](https://www.gamedeveloper.com/design/how-i-spelunky-i-got-its-procedural-hook-actually-got-finished)). His answer was systems that interact (the "shopstorm" story) rather than more random content.

**Dead Cells / Risk of Rain 2: procedural content vs coherent space**
- Dead Cells' first fully procedural levels were "illogical, chaotic and left you with no feeling of consistency or immersion in the world". They switched to a hybrid of hand-made frame, graph and authored rooms ([Bénard](https://www.gamedeveloper.com/design/building-the-level-design-of-a-procedurally-generated-metroidvania-a-hybrid-approach-)).
- Hopoo tried procedural 3D maps and stopped: "the level of difficulty needed to make interesting / memorable procedural maps in 3D was too much for our team size" ([RoR2](https://www.gamedeveloper.com/design/how-moving-from-2d-to-3d-shaped-the-design-of-i-risk-of-rain-2-i-)).
- See `procedural-map-generation`.

---

## Lesson 7: Respect real-life sessions

**Returnal (Housemarque)**
- *Failure shipped:* runs of "at least 45 minutes" with no mid-run save. A console shutdown lost all progress *(Game Developer's wording)*.
- *How found:* it was one of the most-requested features and a common criticism after launch ([Game Developer](https://www.gamedeveloper.com/design/housemarque-adds-suspend-cycles-to-i-returnal-i-so-players-can-take-a-breather); [PlayStation Blog](https://blog.playstation.com/2021/10/26/returnal-2-0-update-brings-suspend-cycle-and-photo-mode/)).
- *Fix (update 2.0):* a single-use Suspend Cycle, deleted on resume and unavailable during bosses, cinematics, first-person sequences and intense combat. Krueger: some moments "are best experienced unfragmented to preserve the intended challenge and flow", and the aim was to "keep the roguelike spirit and 'high stakes' commitment to your run intact" (PlayStation Blog).
- *Caveat:* players soon found that cloud-save juggling could turn a suspend into a reusable save *(paraphrase)* ([VGC](https://www.videogameschronicle.com/news/returnals-new-suspend-feature-can-be-turned-into-a-full-save-players-find/)). Assume any suspend system will be save-scummed by some players, and decide whether you care.
- *Do differently:* *(reported)* Housemarque's next game Saros loops players back to a camp regularly so they can take breaks ([Game Developer: Saros narrative process](https://www.gamedeveloper.com/design/inside-housemarque-s-improved-narrative-process-for-saros)).

---

## Lesson 8: Choose tech and platform scope you can actually ship and patch

**The Binding of Isaac:** "If I had known that anyone would have cared about Isaac, I wouldn't have made it in Flash at all." Flash AS2 brought performance problems, no controller support, and builds that crashed once the .FLA passed 300MB ([Isaac postmortem](https://www.gamedeveloper.com/business/postmortem-mcmillen-and-himsl-s-i-the-binding-of-isaac-i-)). The fix was a full remake, *Rebirth*, with Nicalis (same).

**FTL:** "attempting a simultaneous, three-platform release for your very first game project is not a great plan." Four days before launch the Linux build failed on many distros, and each patch meant testing four builds with two people ([mini-postmortems](https://www.gamedeveloper.com/business/a-mini-postmortem-roundup)).

**Hades:** Supergiant deliberately did Early Access on one store and platform. Patching many platforms at once "is not a skillset that we possess as a small team". They also moved to monthly milestones with code lock and data-driven content ([Game Developer: Supergiant](https://www.gamedeveloper.com/design/supergiant-s-fourth-outing-i-hades-i-introduces-a-more-mature-organized-dev-process)).

**Balatro:** "I didn't plan on having this game translated when it was a hobby so I had to do this all after the fact." Porting later became "a very large portion of my work time" ([timeline](https://localthunk.com/blog/balatro-timeline-3aarh)). *Lesson:* externalise strings from day one.

---

## Lesson 9: Feedback is data, but loudness isn't priority

- **Hades:** "sometimes the thing that players are the most vocal about might not even be the thing we need to look at most urgently". Frequent, low-upvote requests for more gem sources led to changes. Also: "As soon as there's no more feedback on a thing, it's hands off" (Kasavin, [PC Gamer](https://www.pcgamer.com/a-journey-through-early-access-helped-make-hades-a-masterpiece/)).
- **Slay the Spire:** "a single well-reasoned post is a lot more useful than lots of players saying 'nerf this'" (Giovannetti, [Game Developer](https://www.gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder)).
- **Dead Cells:** an estimated "40-50 percent of all changes during Early Access" came from player feedback, and community-sourced changes were flagged in patch notes ([Game Developer](https://www.gamedeveloper.com/design/how-player-criticism-helped-make-i-dead-cells-i-the-game-it-is-today)).

---

## Lesson 10: Demos, publicity and launch are real work, and the developer is a resource to protect

**Balatro**
- *Mistake:* a demo capped at 50 rounds. "This demo strategy wasn't the best idea". It was taken down and replaced so that "the demo content limited instead of round limited" *(sic)* ([timeline](https://localthunk.com/blog/balatro-timeline-3aarh)).
- *Personal cost:* "This is when my sleep and heart started having issues... This was entirely because of the stress around dealing with the public, players, and the pressure to get everything done before February 2024" (same). [GamesRadar](https://www.gamesradar.com/games/roguelike/i-was-in-super-crunch-mode-balatro-creator-opens-up-on-the-toll-the-stress-of-indie-development-took-on-his-physical-and-mental-health/) reports his later anxiety attack and that he "was in super crunch mode" at launch.

**FTL:** the Kickstarter brought PR, community, company and legal work: "We set out to make a game and didn't realize we had to learn how to make a business, too" ([mini-postmortems](https://www.gamedeveloper.com/business/a-mini-postmortem-roundup)).

**Isaac:** releasing untested to get it "over with" (Lesson 3) also counts as a scheduling and stress failure.

---

## Gaps and verification notes
- **Risk of Rain (2013) original postmortem:** we didn't find a fetchable developer postmortem. The RoR lessons here come from the RoR2 Game Developer interview. The "time = difficulty" framing is widely attributed to Hopoo, but our wording comes from that interview, not a 2013 source.
- **Slay the Spire GDC talk:** "every card should have its place" and "warping effect" checked against YouTube auto-captions (17 Nov, with timestamps). Dual Wield, the 90 graphs and "not telling us how things feel" stay on Game Developer's article; they weren't found in the captions.
- **Balatro interview video:** quoted from YouTube auto-captions with timestamps; not an official transcript.
- **Journalist summaries** (Game Developer, PC Gamer, Inverse) are marked where the words aren't the developer's.
