# UI postmortems and case studies

Each entry: what they did, why, and the lesson. Quotes were checked against the linked page on 17 Nov 2026; anything not checked is marked "paraphrased".

## Dead Space (Visceral, 2008-2013): diegetic by implementation
- UI appears in the world: the suit's spine shows health, the inventory is a hologram, and "Anything that didn't belong to him, we elegantly placed behind him" (Dino Ignacio, GDC 2013, [Polygon](https://www.polygon.com/2013/3/31/4166250/dead-space-user-interface-gdc-2013/); talk on [GDC Vault](https://www.gdcvault.com/play/1017723/Crafting-Destruction-The-Evolution-of)).
- Isaac was locked to a predictable screen position so the UI had somewhere reliable to live.
- Colour language: blue/white interactive, red locked, orange/amber ambient.
- The holographic 3D map looked great but "was very hard to use"; the floor locator line was a last-minute fix that let level designers hide treasure in side paths ([Inventing Interactive](http://inventinginteractive.com/2013/07/10/interview-dino-ignacio-dead-space/)).
- **Lesson:** diegetic UI needs camera control and still has to pass readability, localisation and colour-blind checks. Kill a beautiful system that players can't use.

## Destiny (Bungie, 2014): free cursor on console
- Speaker: David Candland, Bungie UI design lead. Talk quotes are from the YouTube English auto-generated captions of the [talk video](https://www.youtube.com/watch?v=zp4NZ8i80QI), not an official transcript ([GDC Vault](https://www.gdcvault.com/play/1023460/Tenacious-Design-and-The-Interface)).
- Free cursor because D-pad travel was "not a very efficient or you know pleasant experience"; the cursor was about "saving you time and a lot of tedious effort" (3:53-4:09; Polygon quotes the same phrase: [Polygon, GDC 2016](https://www.polygon.com/2016/3/17/11253908/destiny-interface-bungie-jason-jones-gdc-2016/)).
- Late change: Jason Jones wanted the Director map to "offer a sense of place" and show "your past and your future"; it was "the 11th hour ... just a few months before we shipped" (47:10-47:58). Polygon summarised the earlier working UI, in Polygon's words, as "more or less a lifeless bore".
- Localisation release valves, in order: scale-to-fit, truncation when the full text is available elsewhere, and scrolling text "when all else fails" (38:14-42:16). Details in `game-localization`.
- Implementation detail from a former Bungie UI designer: cursor about 50-100% of the average hit target, lower content density for gamepad, counter-scrolling parallax layers ([Madeleine Shopoff](https://www.madeleineshopoff.com/free-cursor)).
- **Lesson:** usable is not enough; budget time for motion and visual life. A free cursor needs size, low density and parallax to feel right.

## Into the Breach (Subset Games, 2018): clarity as a design constraint
- "As a game design principle, we would sacrifice cool ideas for the sake of clarity every time." Weapons whose effect couldn't be shown clearly were cut. Testers read three sentences of tooltip and still said "What", so tooltips became short animations ([Game Developer](https://www.gamedeveloper.com/design/-i-into-the-breach-i-dev-on-ui-design-sacrifice-cool-ideas-for-the-sake-of-clarity-every-time-)).
- **Lesson:** if the UI can't show it, the mechanic doesn't ship. Developers can't judge clarity; hand it to a new tester.

## Slay the Spire (Mega Crit, 2017-2019): intents
- Early testers had abilities but didn't know when to use them; the team added enemy "intents", which "required serious iteration to get right" ([Ars Technica War Stories](https://arstechnica.com/gaming/2019/05/video-slay-the-spire-is-a-friendly-game-of-death-but-it-was-hard-to-get-it-right/); [video](https://www.youtube.com/watch?v=r_BPJzNPF6M)).
- Later they added a +20% text option, accepting that "the larger text won't always fit in the UI" ([Steam news](https://store.steampowered.com/news/app/646570/view/2504491307408586149)).
- **Lesson:** in a roguelike, show what the enemy will do next turn so every card choice is a decision, not a guess. Legibility beats layout.

## God of War (Santa Monica, 2018) and Horizon Zero Dawn (Guerrilla, 2017): optional HUD
- Full HUD by default, Immersive mode with "just the minimal absolute necessary HUD elements", per-element toggles, and touchpad show-briefly modelled on Horizon Zero Dawn ([Polygon](https://www.polygon.com/2018/4/10/17219226/god-of-war-options-interface-hud/)). In Immersive mode Atreus' callouts and audio carry the information ([Polygon video article](https://www.polygon.com/2018/4/19/17255784/god-of-war-gameplay-video-immersive-hud-mode/)).
- **Lesson:** build audio and world cues good enough that the HUD becomes optional, then let players choose.

## Persona 5 (Atlus, 2016): style as identity
- One main colour (red) with no sub-colours except HP/MP; central lines, angle and contrast guide the eye; a custom tool rendered posed 3D models into menus; battle UI checked frame by frame with programmers ([Siliconera, CEDEC+KYUSHU 2017](https://www.siliconera.com/atlus-reveals-design-secrets-behind-persona-5s-distinctive-ui/)).
- **Lesson:** a strong style needs a narrow palette, a hierarchy rule, and tooling. It's expensive; don't copy the look without the tooling.

## Celeste (Maddy Thorson / Extremely OK Games, 2018): Assist Mode
- Players can change game speed, stamina, air dashes and invincibility. Thorson wanted players to move between difficulty levels "without judgement or implication that they aren't playing the game 'as intended.'" ([VICE](https://www.vice.com/en/article/celeste-difficulty-assist-mode/); [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/celeste-assist-mode/); later wording change: [VICE](https://www.vice.com/en/article/celeste-assist-mode-change-and-accessibility/)).
- **Lesson:** accessibility options belong in the menu design from day one, worded without shame.

## Not included (couldn't verify a primary source on 17 Nov)
- Hades UI: only third-party analyses found; the UI artist's own blog (Josh Barnett) has no concrete UI rules. No Supergiant source on UI decisions.
- Hollow Knight map/Cornifer UI: the Game Informer making-of didn't cover it; left out rather than guessed.
