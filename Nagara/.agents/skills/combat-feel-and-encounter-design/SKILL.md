---
name: combat-feel-and-encounter-design
description: Use when designing or tuning real-time combat and enemies for an action game or roguelike - hitstop, screen shake, hit reactions, impact feedback, attack telegraphs and readability, i-frames and dodge rolls, fairness, enemy AI architecture (simplest-first FSMs, behaviour trees, attack tokens, move scoring for grid/turn-based enemies, Dijkstra-map fleeing), limiting how many enemies attack at once, encounter pacing and room composition, and difficulty scaling through AI rather than raw stats.
---

# Combat feel and encounter design

Movement feel (coyote time, buffering, acceleration) lives in `game-feel-and-player-movement`. This skill is about hitting things, being hit, and the enemies doing the hitting. Turn-based intent UI lives in `game-ui-design`.

## 1. Impact: make hits feel heavy

Layer these, cheapest first, and tune each in isolation:
1. **Hitstop (hit-pause):** freeze attacker and target for a few frames on contact. Dead Cells: "critical hits freeze the game for 1 frame, followed by a slow down of a few tenths of a second, a nice blood spray and a specific impact sound feedback" (Sébastien Bénard, [80.lv](https://80.lv/articles/interview-with-the-developers-of-dead-cells); same quote in [Game Developer](https://www.gamedeveloper.com/design/designing-each-of-the-50-weapons-in-i-dead-cells-i-to-feel-distinctive)). Their references were fighting games (Street Fighter 4, BlazBlue, Mark of the Wolves).
   - Scale hitstop with damage (light hits 0-2 frames is our starting rule), but cap it. Masahiro Sakurai's Famitsu column on Smash: projectiles get less hitstop, electric attacks more, and "the hitstop period will never exceed this limit" however big the hit. During the freeze both attacker and target vibrate, and only the model moves: hurtboxes stay still so hits don't miss ([Source Gaming translation](https://sourcegaming.info/2015/11/11/thoughts-on-hitstop-sakurais-famitsu-column-vol-490-1/)).
   - Freeze gameplay time, not input: buffer the player's next press during hitstop.
2. **Sound:** a distinct impact sound per weapon class and per surface. See `game-audio-and-adaptive-music`.
3. **Hit reaction:** target flashes white for 1-2 frames, gets knocked back, plays a flinch. Heavy enemies flinch less (poise/super armour) so the player learns which ones they can interrupt.
4. **Camera:** shake on big hits only. A simple model from Squirrel Eiserloh's GDC talk, as implemented in Bevy's official example: hits add "trauma" (0 to 1) that decays over time, shake strength is trauma raised to a power (squared by default), offsets come from smooth noise up to a max angle and distance, and the shake moves only the rendered camera, never game logic ([Bevy example](https://bevy.org/examples/camera/2d-screen-shake/); [GDC Vault](https://gdcvault.com/play/1023146/Math-for-Game-Programmers-Juicing)). Respect a Reduce Motion setting (XAG 117, see `game-accessibility`).
5. **Particles and decals:** sparks, blood, debris, scaled with damage.
6. **Damage numbers:** optional; useful in build-heavy roguelikes, noise elsewhere.

Vlambeer's "The Art of Screenshake" demo (linked in `game-feel-and-player-movement`) shows these layers stacking.

## 2. Fairness and readability

- Dead Cells' rule for a permadeath game: when you die "you should always feel, okay, this is my fault" and "at no point you could blame the control for your own death" (Motion Twin, [Ars Technica War Stories transcript](https://cdn.arstechnica.net/wp-content/uploads/2019/07/dead_cells_tscript.txt)).
- **Telegraph every attack** with at least two channels: animation wind-up (anticipation pose), plus a sound or a flash/ground marker. Unblockable or high-damage attacks get a unique, louder tell.
- Enemy wind-ups are longer than the player's. Jonathan Cooper (Game Anim): enemy anticipation "is desirably longer, as it informs the player that they must block or dodge", and bigger hits get longer anticipation as a risk-reward trade ([Game Anim](https://www.gameanim.com/2019/05/15/the-12-principles-of-animation-in-video-games/)). To raise difficulty, add enemy combinations rather than shortening tells.
- **Off-screen threats** need an indicator or audio cue (God of War 2018 used edge arrows coloured by threat type; see `game-ui-design`).
- **Bullet readability:** enemy projectiles need a colour and shape language distinct from player shots and VFX. In Returnal, glowing tentacle highlights "telegraph oncoming attacks" and projectiles "inherit this vibrant 'energy signature' from our enemies", so a bullet's colour tells you its source (Housemarque, [PlayStation Blog](https://blog.playstation.com/2021/04/14/creating-returnals-otherworldly-enemies-vfx-driven-tentacle-tech-and-deep-sea-inspirations/)). Enter the Gungeon's stated goal was "making it fun but fair" ([Game Developer Q&A](https://www.gamedeveloper.com/design/q-a-the-guns-and-dungeons-of-i-enter-the-gungeon-i-)).

## 3. Dodge, i-frames and recovery

- A dodge with invulnerability frames (i-frames) is the player's main defensive verb in most action roguelikes. Make the i-frame window visible in debug builds (tint the character) so you can tune it.
- Enter the Gungeon: "During the first half of the dodge roll, the player is invulnerable"; once they land they can be hit again, timing modelled on Bloodborne and Dark Souls (Dave Crooks, [PlayStation Blog](https://blog.playstation.com/archive/2016/04/05/the-gungeoneers-guide)). Add a cooldown or stamina cost only if spam is a problem.
- Leave no gap between i-frames ending and control returning. Hades patch notes: "Added one more frame of invulnerability to the Dash (you now are fully invulnerable until you can move)" ([Steam, 10 Mar 2020](https://store.steampowered.com/news/app/1145360/view/2579938650942085981)). Decide whether cancelling a dodge into an attack ends the i-frames, and test it.
- After the player is hit, grant brief post-hit invulnerability so two overlapping hits can't chain-kill.
- Input buffering applies to combat too: a dodge pressed during an attack's recovery should fire on the first legal frame.
- Animation cancel windows define feel: which attacks can be cancelled into a dodge, and when. Write them in a table per weapon.

## 4. Enemy AI architecture

- **Start with the simplest AI.** Kyzrati (Cogmind): "Any game that can should try to get away with the simplest AI possible and work up from there as necessary, just beyond whatever point at which the AI is apparently behaving stupidly." Players invent intent for simple behaviour; most Cogmind robots have only a few states ([Grid Sage Games](https://www.gridsagegames.com/blog/2014/10/player-always-right-existential-approach-game-ai/)).
- **FSM or hierarchical FSM** for most roguelike enemies: idle, alert, approach, wind-up, attack, recover, stagger. Hierarchical FSMs group states to keep transitions manageable ([AI and Games on DOOM 2016](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-)). Hollow Knight's enemies were built as visual FSMs in PlayMaker so a designer could make them without the programmer ([Team Cherry](https://www.teamcherry.com.au/blog/inside-the-mind-of-a-bug-unity-and-playmaker)).
- **Behaviour trees** only when enemies need many conditional or shared behaviours; overkill for a slime. Reference: Damián Isla on Halo 2 ([Game Developer](https://www.gamedeveloper.com/programming/gdc-2005-proceeding-handling-complexity-in-the-i-halo-2-i-ai)).
- **Grid and turn-based enemies: score moves.** Into the Breach (Matthew Davis's public doc): list every move and target, score it ("5 pts, 5 pts, and -2 pts" per mech, building and friendly unit hit), then pick randomly among the best; harder settings pick the top option more often. Enemies don't coordinate or plan ahead ([Google Doc](https://docs.google.com/document/d/1OPRNzAVQNgPtP35HzhV2ZzEqE1eCdXbWA7lEZXDdMHQ/edit)).
- **Fleeing on a grid:** Brogue's Dijkstra maps. Take the distance map from the player, multiply it by about -1.2 and rescan; monsters rolling downhill "flee for the nearest door", and if cornered "try to sprint past the player" ([RogueBasin](https://www.roguebasin.com/index.php/The_Incredible_Power_of_Dijkstra_Maps)).
- **Don't cheat.** The Last of Us team restricted Ellie's AI "from cheating or doing things that would seem inhuman" (Max Dyckhoff, [Game AI Pro 2 ch. 35](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter35_Ellie_Buddy_AI_in_The_Last_of_Us.pdf)). Enemies should only react to what they could plausibly see or hear.
- **Recovery is part of the attack.** Every attack ends with a punish window. This is what makes enemies learnable.

### Limit how many enemies attack at once
- **Attack tokens (DOOM 2016):** "each type of attack - be it melee, ranged, charged or otherwise - has a limited number of tokens"; a demon requests a token, attacks, then releases it, and each difficulty has different token counts ([AI and Games](https://www.gamedeveloper.com/design/cyber-demons-the-ai-of-doom-2016-); id's GDC talk: [Embracing Push Forward Combat in DOOM](https://gdcvault.com/play/1024940/Embracing-Push-Forward-Combat-in)).
- **Belgian AI / attack grid:** a grid around the player has a "grid capacity" (how many creatures can attack at once) and "attack capacity" (how many and what kinds of attacks); each creature and attack has a weight (Michael Dawe, [Game AI Pro ch. 28, free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter28_Beyond_the_Kung-Fu_Circle_A_Flexible_System_for_Managing_NPC_Attacks.pdf)). Difficulty becomes a capacity setting, not a damage multiplier.
- Enemies without a token circle, reposition, or taunt; they must look busy, not frozen.

## 5. Encounter and room composition

- Build encounters from roles: **rusher** (pressure), **ranged** (forces movement), **tank** (soaks), **controller** (area denial), **support** (buffs or summons). Two roles that combine badly for the player make a hard room; three is a spike.
- Give each enemy one simple, readable personality and let complexity come from combinations. Derek Yu wanted Spelunky's pieces to have "a very very simple and easy to understand personality" ([Game Developer](https://www.gamedeveloper.com/design/how-i-spelunky-i-s-designer-set-out-to-create-complexity-with-simplicity)).
- Introduce each enemy alone first, then in pairs with known enemies.
- Room size is a difficulty dial. Hades' Tartarus used walled, medium-sized chambers to stay "forgiving for players learning", with "smaller chambers ... early on in biomes, and larger chambers ... later" to match escalating fights (Ed Gorinstein via [Kotaku](https://kotaku.com/hades-level-design-is-less-random-than-it-seems-1845254545)).
- Pace waves with rest. Left 4 Dead's director tracks "Survivor Intensity": build up, sustain the peak for 3-5 seconds, then fade to a relax period before the next build ([Mike Booth, AIIDE 2009](https://valvearchive.com/Presentations/AIIDE%202009/ai_systems_of_l4d_mike_booth.pdf)).
- Spawn telegraphs: enemies appear with a 0.5-1 s visual cue (our rule of thumb) and never spawn on top of the player.
- Budget rooms by threat points (sum of enemy costs) per biome depth; let the proc-gen system (see `procedural-map-generation`) pick compositions within budget and a hand-authored list of banned combos.
- Spawn count is the main balance lever in tight tactics games. Davis on Into the Breach: how many and which units spawn "was the most important part of Into the Breach balancing" (Google Doc above).
- Track deaths by enemy and room in telemetry (see `roguelike-loop-design`): one enemy causing a third of early deaths is usually a readability bug, not a balance one.

## Checklist

- [ ] Each attack has: wind-up length, active frames, recovery, tell channels, damage, hitstop frames, knockback.
- [ ] Hitstop scales with damage, has a cap, input buffered through it; hurtboxes don't shake.
- [ ] Two-channel telegraph on every enemy attack; unique tell for unblockables.
- [ ] i-frames visible in debug, no gap before control returns; post-hit invulnerability on.
- [ ] Attack tokens or grid capacity cap simultaneous attackers; tokens per difficulty.
- [ ] Reduce Motion turns off shake and flashes without removing information.
- [ ] Death telemetry by enemy, attack and room.

## Prompt starters

- "Add a data-driven hitstop system: per-attack freeze frames, target shake during freeze, input buffered, and a global multiplier in settings."
- "Implement DOOM-style attack tokens for our enemies: token pools per attack type, per-difficulty counts, and an idle 'circle and taunt' behaviour for enemies without a token."
- "Write an attack data table (CSV) for these 6 enemies with wind-up, active, recovery, tell channels and damage; flag any attack with a wind-up under 300 ms for review."
