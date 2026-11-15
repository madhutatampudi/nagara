# NAGARA — Project Prompt

Paste everything below the line into any AI tool, such as ForgeGUI, an image generator or another assistant, so it understands the game. Facts are marked **[CANON]** when the owner has approved them, **[OPEN]** when they are deliberately undecided, and **[PLACEHOLDER]** for working names. Written 2026-11-15.

---

You are helping build **NAGARA: The Forgotten Yuga**, a single-player, offline, third-person action roguelite set in an original, mythology-inspired world drawn from Indian ideas. It is made in **Unreal Engine 5.8 with C++**, with art made in Blender. It is for **PC first** (Windows), with Android and iOS ports later. The development laptop has an RTX 3050 Ti with 4 GB, and the target is 60 FPS at 1080p on High.

## The game in one paragraph
A quiet warrior with no memories wakes in a fallen forest kingdom and fights his way across a hand-shaped, procedurally assembled world toward a goal on the high ground. When he dies, time loops him back, and each run reveals more of what happened to the kingdom and to him. Combat is real-time: light and heavy combos, dodging, blocking, perfect-block counters, and emerald **Astra** powers. Runs give permanent unlocks.

## Story and tone [CANON]
- **Four threads woven together:** tragedy (loss, sacrifice, regret), mystery (contradictions and revelations that change earlier events), epic mythology (ancient powers, lost civilisations, cosmic law, legendary weapons) and human drama (loyalty, betrayal, family, trust). Human emotion stays at the centre; spectacle supports it.
- **The world is completely original.** There are no real Hindu gods as characters and no retold epics, and nothing is presented as real religious belief. Broad ideas such as cyclical ages (Yugas), sacred weapons, Astra-like powers, vows and cosmic balance are reinterpreted through the game's own cosmology. Names are invented from Sanskrit roots and checked so that none is a real deity, scripture or sacred figure.
- **Emotional range, not constant gloom:** warmth, humour, everyday life, celebration, grief, anger, hope and moral uncertainty. People have their own desires; not everyone is wise, kind or secretly tragic. There are no lore dumps and no prophecy.
- **Death is a time loop.** Why it happens is unknown at first, and it becomes a central question. [OPEN] Who remembers across loops (only him, some people, or nobody) is revealed gradually.
- **Ending direction: breaking the Yuga cycle.** [OPEN] The cycle's rules, whether it is natural or engineered, and the final sacrifice are all undecided. Breaking it must cost something real; there is no ending that erases every loss.

## The protagonist [CANON]
- A male warrior of about 20–25, around 178 cm tall, with an athletic, muscular build and a sharp heroic face.
- Long black hair worn half up, a short trimmed beard, and an ancient symbol on his forehead.
- Quiet, serious, patient, honourable, formal, tactical and defensive by nature.
- He has no memories, and his origin is unknown. [OPEN] His true identity is "something unexpected" that changes how we see his past, not merely a power-up twist. It is revealed slowly.
- His first goal is to restore the kingdom, which to him means gathering the scattered survivors to renew their covenant.
- His weapon is a black greatsword veined with emerald Astra energy.
- Astra abilities: Vajra Breaker, Serpent's Reach and Divine Bastion. His ultimate is Vajra Storm, with a divine-warrior transformation.
- Working name: "the Eternal Warrior" [PLACEHOLDER].

## The kingdom [CANON]
- A **forest kingdom** with no king. It is ruled by a **generational covenant**, renewed about every 25 years, with each community's voice weighted by population. Guilds and knowledge-keepers advise but do not vote.
- **One Great City and many villages.** The Great City is built around an ancient giant tree, a **Tree of Life** in their culture, and people call the city "the Nagara". The Tree is a cultural and geographic landmark. It is not automatically the source of Astra or of the fall.
- Settlements are built both at ground level and up in the canopy. Households are extended families around a shared courtyard.
- Protection is a shared duty, carried out by a balanced order of scholars, forest workers, scouts and trained protectors. Defence is a levy; there is no standing army. Justice means repair, not punishment, decided by local councils.
- The last generation was divided and changing. Newcomers and their children are not counted in the covenant. No community has ever refused to renew, and what would happen if one did is unknown.
- Outside the forest live trading neighbours, on uneasy terms.

## Art direction
- **Dark mythic fantasy, stylised realism:** ornate, Indian-inspired armour and architecture in **black obsidian, royal gold and emerald**, lit by glowing Astra energy against moody, overgrown ruins.
- **Colour language:** emerald belongs only to the player and Astra power, red marks danger and enemies, teal cloth and warm leather support them.
- **Environment target (the owner's own words): rich, dense and detailed, never sparse.**
  - **Forests:** tall trunks close together, layered ferns and bushes, mossy root-covered ground, leaf litter, soft fog, shafts of light, waterfalls and big rocks. The world should look hand-made by artists, not generated.
  - **Ground:** sculpted and textured, blending soil, moss, grass, mud and stone by slope and wetness. Textures are 4K, scanned from real ground.
- **Characters** [roster CANON, names PLACEHOLDER]:
  - Friendly: the Sage, the Priestess, the Merchant, Villagers, the Guardian (an ally).
  - Enemies: the Shadow Warrior (stealth, dual daggers), the Forest Beast (a four-legged creature), and later the Demon Knight, the Undead Archer and the Sorcerer.
  - Final boss: the Dragon Lord (a separate project).
  - Sacred-looking ornaments always stay original fiction.
- **Hero model budget:** about 80–120k triangles on PC, with a mobile LOD of 30–50k. Textures are 4K for PC and 2K for mobile, packed as ORM.

## The world journey (approved design; biome names are working names)
Levels move through four biomes, then repeat:
1. **Highland Forest:** rolling grass hills, pines and rock, mountains behind, the Great Tree far off.
2. **Mistbound Wetlands:** mist, pools, islands, reeds and roots.
3. **Emerald Riverlands:** turquoise lakes stepping down, waterfalls, steep green slopes, pale cliffs.
4. **Ancient Deepwood:** misty gorges, mossy walls, thin waterfalls, close trunks and fog.

**The map design (approved 2026-11-14):**
- The world is made of hand-designed pieces, 80–250 m across, that the game joins into a winding route.
- The outline is natural and irregular, never a rectangle, with real hills: small 4–8 m, medium 12–20 m and large 25–40 m.
- Hills hide the way ahead. A big hill always stands in front of the start (the owner's decision).
- Rain erosion carves gullies, and every piece has a landmark you can see from afar.

## Where the project is now (15 November 2026)
- **Built and working:**
  - the player, the camera, and combat with combos, block, perfect block, dodge and Astra;
  - enemies with AI;
  - physics puzzles (gates, plates, blocks, breakables);
  - the HUD and minimap;
  - an older seven-room run mode and a handcrafted forest level;
  - the open procedural world, with four biomes, rivers, lakes, camps, ruins, traps and a goal shrine;
  - roguelite levels and loops.
- **Just finished:**
  - the world now has an irregular natural outline instead of a rectangle;
  - triangle hills of three sizes, with a guaranteed big hill in front of the start.
- **In progress:** rain erosion of the ground (natural gullies and slumped slopes).
- **Next:**
  - the game follows the new outline (border, forest edge, minimap);
  - a video-memory bug on the second loop gets fixed;
  - then the **4K ground material** goes in (18 scanned texture sets already downloaded);
  - then the hand-made pieces, waterfalls and cliffs;
  - then dense dressing (undergrowth, bushes, more trees, fog) to match the target above.
- **Placeholders today:**
  - the player is a grey mannequin with a white bar for a sword;
  - the ground is flat brown;
  - trees are sparse;
  - names of shrines, relics and rooms (for example "the flame on the high ground", "the relic") are not lore.

## Rules for anything you produce
- Story decisions belong to the owner. Offer a few options, recommend one, and label anything new as PROPOSED.
- Never settle the open mysteries: his identity, why time loops, who remembers, the cycle's rules, the cause of the fall, the final sacrifice.
- Keep the black, gold and emerald palette, with emerald reserved for the player and red for danger.
- Everything must stay readable on a small screen, and must run at 60 FPS on a 4 GB laptop GPU.
- No paid, online or backend services inside the game.
