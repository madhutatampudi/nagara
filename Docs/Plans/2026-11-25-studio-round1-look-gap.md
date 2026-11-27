# Studio round 1: look gap analysis (design only, AWAITING OWNER REVIEW)

Date: 2026-11-25. Author: art-director. Nothing was built or edited. No images were opened in this pass.

**Honest framing.** The 2026-11-16 concept picture is AI-made and is not on disk. The target is its written description in `Docs/Design/2026-11-16-dark-forest-look-design.md`. It is a target, not a guarantee. A real-time game on an RTX 3050 Ti at a 30 FPS cap will not match every pixel of an AI image, and the owner's "exactly like the picture" should be read as "same mood, same shapes, same palette". Emerald stays reserved for Astra and the player. Gold is the only bright accent.

## What exists already (so we do not redo it)
- Per-biome mood is built in `Source/Nagara/World/NagaraBiome.cpp` and applied by `ApplyAtmosphere` in `NagaraMapGenerator.cpp`: teal fog colour, density, height falloff, volumetric fog extinction, sun shafts, low sun, sky haze, sky-light intensity, saturation 0.60 to 0.72, exposure bias -1.1 to -1.5.
- Ground master material with forest-floor set, vertex-colour trail layer (design only so far).
- Evidence of the result (`CHANGELOG.md`, 2026-11-17 entries; `Docs/OpenChecks.md` C18, C43, C44): L4 (Deepwood) is close to target; L3 reads close; **L1 Highland and parts of L3 still read as bright dry daylight** (tan ground, few trees, crisp shadows); no worn trail is readable; stand-in pines are drawn thin broadleaf trees; sword is a flat white bar; L4 ground marker glows cyan-white.
- Not built at all (grep of the generator finds no matches): pockets, obsidian material, waterfalls, trails, tall trees. Build steps 2 to 5 of the dark-forest design are all still open.

So the biggest finding: the "mood" step is done as numbers but is **uneven** and the **content that makes the picture** (density, trail, ruins, water) is missing. Fog cannot hide empty plains.

## Gap table
Cost: S under half a day, M 1 to 3 days, L over 3 days or needs downloads. Gain 1 to 5. FPS risk: Low / Med / High on the 4 GB card at 30 FPS cap (28 FPS check floor).

| # | Area | Gap | Evidence | Fix | Cost | Gain | FPS risk |
|---|---|---|---|---|---|---|---|
| 1 | Lighting and fog | Mood is uneven: L1 Highland still reads tan and sunny; fog density 0.03 with falloff 0.06 is thin at eye height over wide plains. Fog also does not close the view distance. | CHANGELOG 2026-11-17 (C42, "mood strengthened"); `NagaraBiome.cpp` Highland values | Raise ground-level fog density and add a fog start/far-distance so the horizon fades to teal by about 150 to 250 m; make Highland match Deepwood's darkness; tint the sun warm gold, lower; keep sky-light low. Tune only the profile numbers. | S | 4 | Low |
| 2 | Post-process grading | Only saturation and exposure are set. No teal shadow / gold highlight split, no vignette, no bloom control. | `ApplyAtmosphere` sets ColorSaturation and AutoExposureBias only | Add to the same volume: shadow tint teal, highlight tint gold, gain/gamma, vignette about 0.4, bloom threshold set so gold trim blooms and grass does not, fixed (not auto) exposure range so dark scenes stay dark. | S | 4 | Low |
| 3 | Skybox | Sky is hazy grey-teal but still a visible sky dome on open ground. The picture mostly shows canopy, little sky. | CHANGELOG 2026-11-17 (pale grey-teal) | Lower sky blue further and raise haze; cap the horizon with the fog fix; later the canopy hides it. No new asset needed. | S | 3 | Low |
| 4 | Canopy density | Trees are scattered on open plains. The picture has tall dense trunks close around the player and a canopy overhead. | Owner quote "wide sunny plains"; design doc section 2; C18 | Step A (cheap): raise tree density and bring trunks closer along the route, trunks taller and narrower (PLACEHOLDER). Step B: pocket rings (25 to 40 m bands, about 3x density) with 2 to 3 openings, per design step 2. Step C: add a canopy-shadow layer (dark leaf cards or a dappled light-function) so light shafts look like they pass through a canopy. | A: S, B: L, C: M | 5 | A Low, B Med to High, C Low |
| 5 | Tall tree assets | Only scanned broadleaf trees plus stand-ins; no straight conifer or tall hardwood. | OpenChecks C18; design section 5 | Owner-approved CC0 download list (conifers/tall hardwoods, 4K per the four-biome memory, with LODs). Needs owner approval for any download. | L | 4 | Med (use LODs, instancing, shorter draw distance for band trees) |
| 6 | Ground and trail | No worn dirt trail readable; ground tints are olive but plains-flat. | C44; ground master material doc | Paint a 2 to 4 m trail through the vertex-colour G earth layer along the route; add ferns, roots, leaf litter as instanced clutter along its edges; darker wet-looking ground near the trail. | M (trail line with the closed-world path work) | 4 | Low |
| 7 | Ruins | Ruins are grey stone; no obsidian or gold. Camera clipped inside a wall in one shot; blocks look stretched. | Design section 3; C44 | New obsidian material (near-black, glossy, gold vein) and gold trim; apply to existing `RuinArchMeshes`; arch over a trail opening; fix UV stretch and camera clamp. | M | 4 | Low |
| 8 | Water | No waterfalls or pool; rock ledges absent. | Design section 4 (step 4 of build order not done) | Tarn plus thin waterfall piece from stacked scanned rock slabs; reuse the piece system. | L | 3 | Med (water material, particles) |
| 9 | Astra glow | Emerald exists on the hero and Astra, but the world has stray glows: L4 marker is cyan-white. No dedicated Astra spot that reads as the only emerald in the scene. | C44; design section 3 | Check the marker emissive and make it gold unless it is an Astra cue; give each Astra spot a low emerald point light plus fog-lit volume so the single emerald glow stands out against the muted world. | S | 3 | Low |
| 10 | Props and clutter | Sparse near the hero; few ferns, roots, fallen trunks, rocks with moss. | C43, CHANGELOG 2026-11-17 (ferns/moss present but sparse near hero) | Density pass on ferns, roots, fallen logs, moss rocks in a 30 m ring around the route; cull by distance. | M | 3 | Med (instance count; keep cull distance short) |
| 11 | Character to world | Hero is lit by the same dim exposure; black armour with gold can sink into dark scenes; sword is a white bar. | C44; Art Direction palette | Add a subtle rim/fill light attached to the hero (gold-warm, low) and a darker exposure floor so the hero keeps readability; fix sword socket (C44). Check that enemy red telegraphs stay readable (design risk). | S to M | 3 | Low |

## Ranking by gain per cost
1. Fog distance, density and Highland catch-up (gap 1): gain 4, cost S.
2. Post-process grade split, vignette, bloom (gap 2): gain 4, cost S.
3. Tree density and taller/narrower trunks along the route, step A of gap 4: gain 5, cost S.
4. Sky haze and Astra/marker emissive fixes (gaps 3 and 9): gain 3, cost S.
5. Trail painted plus fern/root edge clutter (gap 6): gain 4, cost M.
6. Obsidian and gold ruin material (gap 7): gain 4, cost M.
7. Clutter density ring (gap 10).
8. Hero rim light and sword socket (gap 11).
9. Canopy shadow layer (4C).
10. Pocket rings (4B), tall tree assets (5), waterfall (8): highest gain but L cost and FPS risk; do after the cheap wins prove the mood.

## First 5 fixes to try, and how to check each
All checks use the existing scripted runs, then screenshots shrunk to 1024 px with `shrink_shots.ps1`, at most 6 images per pass, and the 28 FPS floor from the map check CSV in `Saved/Profiling/`. Compare every pass against the same seed with `-NagaraSeed=N` so differences come from the look, not the map.

1. **Fog distance and density, Highland first** (profile numbers only). Check: `-NagaraMapCheck` (log `NAGARA_ATMOS` lines and FPS); screenshot L1 start, L1 forest, L3 start (3 images).
2. **Grading: teal shadows, gold highlights, vignette, controlled bloom** in the existing post-process volume. Check: same three shots plus L4 (adds 1 image); confirm enemies and red telegraphs still read in one combat shot (`-NagaraCombatCheck`, 1 image).
3. **Tree density and height step A** along the route, in 30 to 40 m of the start. Check: L1 start and L1 forest again (reuse slots); read FPS and `NAGARA_MEM` video memory lines.
4. **Sky haze plus marker/Astra emissive fix**: confirm in one skyward-facing shot and the L4 ground-marker shot.
5. **Trail with edge clutter** (waits for closed-world path work, or a temporary vertex-colour line on the start path). Check: one shot looking along the trail from the start.

Round limit: stop after 6 images per pass. If a pass is below 28 FPS, cut volumetric resolution and distance first (per the design doc), not tree density.

## Risks to watch
- Darkness hurts readability (enemies, red telegraphs, black armour). Grading must be checked in combat shots.
- Volumetric fog is the most expensive item. It is already on; changes in this plan are density and colour, not resolution.
- Dense bands and 4K tree assets cost memory on the 4 GB card. Use LODs and instancing.
- Pockets must keep two walkable openings (validator rule already in the design).
- Emerald must not leak into environment lights; only Astra spots and the player.

## Owner decisions
1. **Where to start.**
   - Option A (Recommended): the cheap mood pass first (fixes 1 to 4, about 1 to 2 days). Low risk, shows quickly if the mood moves toward the picture, no downloads.
   - Option B: go straight to pockets and tall trees. Highest gain but large cost and FPS risk, and fog alone cannot be judged without them.
   - Option C: build the ruins and water first. Good for landmarks, but the plains stay bland.
2. **Tall tree download list.** Approve a CC0 list of conifers or tall hardwoods (4K with LODs), or keep stand-ins for now. Recommended: approve the list after option A, so the density test shows how much the stand-ins can carry.
3. **How exact "exactly like the picture" means.** Recommended: same mood, palette, shapes and density, measured from shots, within 28 FPS. Not a pixel match.
4. **Highland identity.** Keep rocky Highland (design: "stays rocky, only darker") or let it join the forest look. Recommended: keep it rocky but dark, with grey-teal mist.
5. **Darkness floor.** Pick how dark is allowed: Recommended exposure and vignette such that enemies and red telegraphs stay readable in a combat shot; owner judges from screenshots.
