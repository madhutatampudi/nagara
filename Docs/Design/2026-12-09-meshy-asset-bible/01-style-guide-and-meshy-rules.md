# 01. Style guide and Meshy rules

**Date:** 2026-12-09 · **Author:** Game Designer / art lead agent · **Status:** PROPOSED. Design only: nothing is generated, built or wired. Invented names are PLACEHOLDER.
**Use:** the main session uses this bible after the owner's Meshy subscription starts (about 2026-12-16). Read this file first, then 08 for the order.

**Sources read:** `Docs/Characters/MeshyPrompts_Enemies.md`, `ArtistBrief_EternalWarrior.md`, `Docs/Design/2026-12-01-enemy-factions-and-roster-PROPOSED.md`, `2026-12-01-items-and-loot-PROPOSED.md` (§0-6, partly), `2026-12-08-design-round/12-boss-story-grave-claw.md`, `11-side-quests-story.md` and `10-story-development.md` (by search), `Docs/Decisions.md` (2026-12-09 section), and the boss reference `Docs/Design/ref/boss_grave_claw_scuttler.jpeg`.
**Not read (turn budget). Reconcile before generating:** `ArtDirection.md` (the hex values below are PROPOSED and must be matched to it), `CharacterBlueprint.md`, the hero sheet PNG, boss file 05 §11, and the rest of items doc §6 (the relic table).

---

## 1. Style words (paste into every prompt)

**Core style line:** `dark mythic fantasy, grounded and hand-made, weathered realistic PBR, ancient South Asian-inspired craft (carved wood, cast bronze, woven cord, lime plaster), muted colours, game-ready`

**What the game looks like (for the person writing the prompt):**
- **Real materials, worn by use.** Gold is old gold leaf and cast bronze rubbed bright at the edges, not shiny chrome. Wood is oiled and cracked. Cloth is hand-woven, with visible weave, frayed hems and mud at the bottom 15 cm.
- **Readable from 8-12 m.** A third-person camera sees characters at about 300-500 px tall. Every character needs **one silhouette hook** (the hook is named for each asset). Fine ornament goes in the normal map, not in the geometry.
- **Dark forest light.** Misty teal ambient, warm torch and lamp pools, cold fog. Albedo must stay **mid-dark** (no pure white above about #E0E0E0, no pure black below #101010), so fog and light can work on it.
- **No baked light.** No painted highlights, no baked glow in the albedo, no baked ambient occlusion in the base colour beyond small cavity dirt.
- **Glow comes from masks, never from the mesh.** Emissive areas (hero gems, boss fungus, Ash Vow lamp-moss) are painted as a separate mask after Meshy (section 5, step 6), so the game can drive them.

## 2. Palette (PROPOSED: reconcile with ArtDirection.md)

| Use | Name | Hex | Rule |
|---|---|---|---|
| World ambient | Mist teal | `#3E6B6A` | fog, wet stone tint |
| World shadow | Deep teal | `#1C3334` | |
| Fog highlight | Grey-teal | `#8FA9A6` | |
| Ruins | Obsidian | `#15171A` | black stone, sheen `#2A2F35` |
| Ruins | Royal gold (worn) | `#A9803A` | kingdom inlay; rubbed edges `#D2A957` |
| Ruins | Lime plaster | `#B9B2A0` | temples, hill city |
| Wood | Old teak | `#4A3220` | oiled; dry grey wood `#6E665A` |
| **Hero only** | Emerald cloth | `#145C3A` | **emerald is reserved:** hero, Astra, Astra Weave ring |
| **Hero only** | Emerald gem / Astra glow | `#1FAF63` / emissive `#3CFF8F` | |
| Danger | Telegraph red | `#C0281E` | VFX only; never large areas on a mesh |
| Rarity | Common / Magic / Rare / Legendary / Set | `#8A8A8A` / `#4A7FD0` / `#D4A637` / `#F2E2B0` (white core) / `#BFEDE6` | approved 2026-11-30, used on beams and inlay masks |

**Hue rule:** the boss's and Rootborn's cyan-teal (hue about 174°) must never drift to emerald (about 150°). Check with a colour picker in UE, not by eye at night.

## 3. Faction colour language

| Faction | Base materials | Colours (hex) | Silhouette language | Glow |
|---|---|---|---|---|
| **Hero (Eternal Warrior)** | black plate, royal-gold engraving, emerald cloth | `#15171A`, `#A9803A`, `#145C3A`, gems `#1FAF63` | broad shoulders, tabard and rear cloak panels, long greatsword | emerald (masked) |
| **Salt Company** (outsider salvagers) | oil-blacked riveted steel, raw hemp, leather aprons, salvaged kingdom gold worn wrong | steel `#1C1C1F`, rust `#7A3E1E`, hemp `#9C8A66`, chalk `#E6E1D3`, red trade glass `#9E1B14` | bulky, top-heavy, loads on the back, chains and hooks, crude rivet lines | none (red glass is not emissive, only glossy) |
| **Ash Vow** (hard-line remnant) | ash-smeared grey wrap, waxed cloth, hook-blades | ash `#7D7A76`, soot `#3A3835`, lamp-moss violet `#6E4A96` | lean, wrapped, hooded, clean lines | violet lamp-moss paste `#A070E0` (masked, low) |
| **Rootborn** (forest-grown guardians) | bark, heartwood, thorn, moss grown through old kingdom kit or animals | bark `#3B2E22`, heartwood `#6B4A2B`, moss `#4E5B32` | the shape of what it grew through, broken by roots and branches | **owner decision 6.1 still open.** PROPOSED: the same cyan-teal as the boss fungus, `#3FE0D0` |
| **Tollkeepers** | mixed cloth, painted household signs, many repairs | ochre `#C08A2E`, indigo `#2E3F6E`, madder `#8E3B2E`, undyed `#CBB994` | patched layers, wide hats, ledgers | none |
| **Boss: the Owing One** | blue-grey skin, bone-white mask, rusted iron tools, hemp rope, black chain | skin `#4A5868`, mask `#D9D6CC`, rust `#6E3A22`, rope `#8A7A5A`, chain `#26262A`, fungus `#2BA89C` / glow `#3FE0D0` | gaunt, long arms, low crouch, blank oval face | fungus only (masked) |
| **Camp survivors** | home-spun cotton, wool shawls, wooden beads | undyed `#CBB994`, indigo `#2E3F6E`, turmeric `#B88A2A`, faded madder `#8E5A4E` | ordinary people's proportions, tools, bundles | none |

## 4. Cultural guard (applies to every prompt)

An "Indian-inspired temple" or "Indian warrior" prompt pulls real religious imagery into the model. This game is an **original universe** (CLAUDE.md).
- Never: deity idols, multi-armed figures, a third eye, halos, Om, swastika, trident, lingam, real tilak or tripundra shapes, real temple gods, sacred animals as idols.
- Shrines and pedestals stay **empty** (the sanctum's lotus pedestal is approved empty). Lamps are plain clay oil lamps, with no ritual framing.
- The hero's forehead mark is his own approved symbol (from his sheet). Copy it from the sheet; do not let Meshy invent one.
- The Ash Vow count-mark is **one horizontal grey ash line**, not three lines.
- Ornament vocabulary that is safe: leaves, roots, vines, knots, waves, lotus **buds** (not seats), geometric bands, cords, lattice screens.

## 5. The Meshy workflow

**Verify on day 1 (these facts could not be checked here):** current credit costs per action; whether 4K textures are offered on the owner's plan; whether multi-image (front, side, back) input is available; the auto-rigger's limits on long-limbed or crouched bodies; whether the text-to-3D form still has a negative-prompt field; how many texture sets a model gets (usually one set, so emissive masks need the post step below). **Whether the quad remesh target counts quad faces or triangles.** Every polycount in this bible is in **triangles**. If Meshy's quad target counts quad faces, set it to **half** the number listed, or every character lands at about twice its budget in UE.

### 5.1 Which mode to use

| Mode | Use it for | Why |
|---|---|---|
| **Image-to-3D, multi-view** (front, side, back of one figure) | the hero, the boss, every named character, every enemy | the most control over silhouette and back details; Meshy otherwise invents the back |
| **Image-to-3D, single image** | props with one strong face (shields, masks, signs, chests) | quick and accurate |
| **Text-to-3D** (preview, then refine) | simple props, rocks, crates, bones, variants of an approved prop | cheap and fast; fine when the shape is generic |
| **Texture (retexture) on an existing mesh** | colour, damage and elite variants | keeps the geometry and rig; one pass per variant |

**Reference images come first for characters.** Make the concept image (each asset has an image prompt) in a free tool or by hand, approve it, **crop it into separate clean views** (one figure per image, grey background, no labels, no insets, no floor props, no fog), then feed the views to Meshy. Feeding a whole turnaround sheet as one image produces fused, multi-figure models.

### 5.2 Steps per asset

1. **Concept image:** use the asset's image prompt. Check it against this bible (colours, hook, no banned symbols). For the hero and boss, the reference already exists.
2. **Generate:** image-to-3D or text-to-3D with the settings listed for the asset. Make 4 previews where the mode allows it; pick the cleanest silhouette, not the prettiest texture.
3. **Remesh:** Meshy remesh to the target polycount. Use **quad** topology for skinned characters (cleaner deformation) and **triangle** for props. Characters stay **symmetric** unless the asset says otherwise (the boss is not fully symmetric).
4. **Texture:** PBR (base colour, normal, roughness, metallic). Add the texture prompt with the hex colours. Highest resolution the plan allows: 4K for the hero and boss, 2K for enemies, 1-2K for props.
5. **Rig (humanoids):** try Meshy auto-rig; accept it only if the fingers, armpits and cloth are clean. Otherwise export unrigged and retarget to the UE5 Mannequin in UE (IK Retargeter). Non-humanoids (Thornback, Reed Lurker) need a custom rig made in Blender.
6. **Blender pass** (`blender-to-ue5-pipeline` skill):
   - set the real height in cm, feet at Z=0, facing the axis the pipeline expects, and apply the scale;
   - split separate pieces (mask, vow-rope, capes) into their own objects;
   - name the materials `M_<Asset>_<Part>`;
   - paint an **emissive mask** where the asset says so;
   - check the UVs for heavy fragmentation.
7. **UE import:**
   - skeletal mesh to `Content/Characters/<Name>/`, static meshes to `Content/World/...` or `Content/Items/...`;
   - make LODs with UE's auto-LOD (LOD1 50%, LOD2 25%, LOD3 12% for characters);
   - add sockets and set up the material instance from the project's master material (`M_Gear_Master` for gear).
8. **Check in game** (08's checklist): scale next to the hero, the rig on idle, run and attack, the texture under world 1's fog and torch light, and the frame rate at 30 FPS.

### 5.3 Prompt template

```
[ASSET NOUN], [height/size], [pose: A-pose, arms 45 degrees from body, hands open and empty / single object],
[silhouette hook], [3-5 concrete material + colour details], [wear and story details],
dark mythic fantasy, ancient South Asian-inspired craft, weathered realistic PBR, game-ready,
[symmetry note], no weapon in hands, single object, no base, no background
```
- Keep it **under 600 characters**: concrete nouns first, adjectives last.
- Put colours as words in the 3D prompt and as hex values in the texture prompt.
- **One subject per prompt.**

### 5.4 Shared negative prompt (paste for every asset; add the asset's extras)

```
cartoon, chibi, anime, toy, plastic, modern clothing, text, letters, watermark, logo, base, pedestal, ground plane, background, multiple figures, extra limbs, extra fingers, fused fingers, weapon in hand, floating parts, smoke, particles, glowing aura, baked lighting, deity idol, multiple arms, third eye, halo, om symbol, swastika, trident, religious icon, low detail
```
For every asset **except** the hero and Astra items, add: `emerald green, bright green glow`.

### 5.5 Concept-image prompts (for any image generator, then Meshy image-to-3D)

The owner wants an image prompt for every asset, ready to paste into any image generator. **No images are made now.** Each image prompt has these parts:
- **Subject:** build, proportions, face or mask, hair, every costume layer, materials and wear, hex colours, and story details.
- **Pose and views.**
- **Composition.**
- **Style.**
- **Technical.**
- **Negative.**

For characters, the asset files write out the **subject** in full. The fixed parts are the blocks below: paste them after the subject. Each asset says which block to use and what goes in its callouts.

**CHAR-SHEET block (paste after a character's subject):**
```
Character turnaround concept sheet, one character only: front view, left side view and back view in A-pose (arms 45 degrees out from the body, hands open and empty with fingers apart, feet shoulder-width apart and flat), plus one 3/4 front hero view, plus close-up callouts of [CALLOUTS]. Full body in frame with head and feet fully visible, all views at the same scale side by side, orthographic-style views, a plain 180 cm human silhouette in flat grey at the edge for scale. Plain neutral grey background #808080, even soft studio lighting from the front, no hard shadows, no rim light, no fog. Dark mythic fantasy, grounded semi-realistic rendering with a light painterly finish, high material detail (weave, scratches, rust, leather grain), concept art sheet, clean linework, game asset reference. Aspect 16:9, 3840x2160.
```

**PROP-SHEET block (paste after a prop's subject):**
```
Prop concept sheet, one object only: front view, side view, 3/4 view and top view, object centred in each view, same scale, orthographic-style, a plain 180 cm human silhouette in flat grey for scale. Plain neutral grey background #808080, even soft studio lighting, no cast shadows, no ground, no props around it. Dark mythic fantasy, grounded semi-realistic rendering, high material detail, concept art sheet, clean linework, game asset reference. Aspect 16:9, 3840x2160.
```

**QUAD-SHEET block (paste after a four-legged creature's subject: Thornback, Old Thornback):**
```
Creature turnaround concept sheet, one creature only: front view, left side view, back view and top view in a neutral standing pose on all four legs, legs straight and slightly apart, weight even, head level, mouth closed, tail held straight back clear of the legs, plus one 3/4 front hero view, plus close-up callouts of [CALLOUTS]. Whole body in frame including tail tip and paws, all views at the same scale side by side, orthographic-style views, a plain 180 cm human silhouette in flat grey at the edge for scale. Plain neutral grey background #808080, even soft studio lighting from the front, no hard shadows, no rim light, no fog. Dark mythic fantasy, grounded semi-realistic rendering with a light painterly finish, high material detail (fur, bark, scars), concept art sheet, clean linework, game asset reference. Aspect 16:9, 3840x2160.
```
For quadrupeds, add to IMAGE-NEGATIVE: `running, pouncing, open mouth, curled tail, sitting, lying down`.

**IMAGE-NEGATIVE (paste for every image; add the asset's extras):**
```
extra limbs, extra fingers, fused fingers, merged weapon, weapon in hand, holding objects, two characters, duplicated figure, background scenery, floor clutter, bones on floor, fog, smoke, particles, text, labels, captions, letters, numbers, watermark, signature, logo, cropped feet, cropped head, cut-off limbs, dramatic lighting, rim light, coloured lighting, depth of field, motion blur, fisheye, perspective distortion, asymmetric face error, crossed eyes, cartoon, anime, chibi, 3D toy render, deity, idol, multiple arms, third eye, halo, om, swastika, trident, religious symbols
```
Add `emerald green` for every asset except the hero and Astra items.

**How to write and adjust image prompts for Meshy image-to-3D:**
1. **Silhouette first.** Write the silhouette hook in the first sentence. If the generated image's black-filled outline does not read as the asset, regenerate before modelling.
2. **No overlapping parts.**
   - Arms clear of the torso, hands clear of the hips, legs apart.
   - Capes and cloth panels end above the knee or hang straight behind, never wrapping round the legs.
   - Hair stays off the shoulders where possible.
   - Overlaps become fused geometry.
3. **A-pose, same height in every view**, with no foreshortening. If the generator gives a dynamic pose, add "static neutral A-pose, technical reference" to the start.
4. **Crop before Meshy:**
   - cut each view into its own image (front, side, back), one figure each, with grey padding of about 10%;
   - drop the 3/4 view and the callouts, which are for the human eye and for texturing reference;
   - delete the scale silhouette.
5. **Flat light.** If the image has strong shadows or glow, Meshy bakes them into the albedo: regenerate with "flat even lighting, albedo reference" added.
6. **Glow off for modelling.** Draw emissive parts (gems, fungus, moss paste) lit in the hero view only. In the front, side and back views, say "unlit gems" so the texture stays clean, and mask the glow later.
7. **Weapons and loose parts are separate sheets.** Never draw a character holding its weapon in the views fed to Meshy.
8. **Iterate on one variable at a time** (proportions, then costume, then colour). Keep the seed when the generator allows it, so variants (elite, damaged) stay on-model.
9. **Variant prompts** re-use the base subject and change one paragraph (colour, damage, elite additions). Feed the variant image to Meshy's **retexture** on the base mesh, not to a new generation, unless the silhouette changes.

## 6. Common Meshy failure modes and fixes

| Failure | Looks like | Avoid / fix |
|---|---|---|
| Fused hands and props | the weapon melts into the palm | always generate characters with **empty open hands**; weapons are separate models (project rule) |
| Chains and ropes become blobs | a lumpy tube | bake **static** wraps into the body texture and normal map; make **moving** chains from a modular link mesh and a UE cable or spline (03) |
| Thin parts vanish | claws, cords, bowstrings, twigs lost or stubby | generate thin parts as separate props at a larger scale, then scale down; bowstrings are a UE cable or a simple strip |
| The back is invented | a generic cloak; missing fungus or detail | multi-view input with a **back view** |
| A sheet becomes many figures | twin bodies, labels turned into geometry | crop one clean view per image (5.1) |
| Arms touching the body | broken armpits, rig failure | A-pose with the arms 45° out and the hands clear of the hips, said in the prompt and shown in the image |
| Baked light and glow | a highlight painted on the albedo; green glow painted on | negative "baked lighting, glowing aura"; texture prompt "flat albedo, no lighting"; emissive is a separate mask (5.2 step 6) |
| Garbled text | fake letters on signs and masks | no text from Meshy, ever: names, chalk, tallies and records are **decals** made in an image editor |
| Symmetry artefacts | mirrored damage, the same tear on both sides | symmetry on for the base body, then asymmetric damage in the texture pass or the Blender pass |
| Mushy faces | a smeared face at close range | generate the head separately at a higher polycount where a face matters (hero, named NPCs) and merge in Blender; masked enemies avoid the problem |
| Wrong scale and pivot | huge or tiny on import | always fix the scale in Blender (height in cm per asset); pivot at the feet (characters) or the bottom centre (props) |
| Too many triangles | a 300k raw mesh | always remesh to the target before texturing |
| Real religious imagery | an idol on a shrine; a trident motif | the cultural-guard negatives (section 4); review every concept image |

## 7. Naming and IDs

- `SK_` skinned (rigged) meshes, `SM_` static meshes. Material instances are `MI_<ID>_<Variant>`.
- Variants get a suffix: `_Elite`, `_Dmg` (damaged), `_ColA/_ColB` (colour), `_Cracked`.
- The main session keeps Meshy task IDs and source images in `D:\AI\Blender\Meshy\<ID>\` (the existing folder).

## ID | priority (this file)
No assets. Rules only.
