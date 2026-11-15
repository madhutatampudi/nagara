# NAGARA nature world research (2026-11-15)

Purpose: make the procedural world feel rich, alive and varied on an RTX 3050 Ti (4 GB), at 60 FPS 1080p High.

How to read this report. Every claim carries a source link. Three tags are used:

- **[sourced]** a page I fetched or a search result I read says this.
- **[secondary]** it came from a blog, forum or news summary, not the original talk. Treat as a lead.
- **[general practice]** common graphics-programming knowledge that I could not tie to a fetched page. Verify before relying on it.

**Honest limit up front.** Most GDC talks sit behind the members-only GDC Vault, so I could read only their abstracts. Several of the requested games (Red Dead Redemption 2, Zelda Tears of the Kingdom, Valheim, Sons of the Forest, Enshrouded, Black Myth) have **no public technical breakdown of vegetation that I could find**. I say so under each game rather than invent detail. Ghost of Tsushima and Horizon are the well-documented ones.

---

## 1. How the best nature games build their worlds

### Ghost of Tsushima (best documented)

- **Grass is generated per blade on the GPU.** Each blade gets its own look and animation; the talk covers fitting huge fields into memory and frame budget, and varying thousands of blades so a field looks natural. [sourced, abstract only] [GDC Vault: Procedural Grass in Ghost of Tsushima](https://gdcvault.com/play/1027214/Advanced-Graphics-Summit-Procedural-Grass). A summary adds that distant grass is swapped for an artist-made texture [secondary] ([search summary of the talk](https://gdcvault.com/play/1027214/contactUs)).
- **Wind is one shared signal.** Grass and pampas use a big scrolling gust noise plus a smaller scrolling detail texture. The *same coarse gusts* move trees and bushes, so everything sways together. Trees have rigged joints that react to local wind; trunks and branches are separate, with noise for leaf ripple. Grass bends when the player or horse passes and springs back with a damped wave. [sourced] [PlayStation Blog: stunning visual effects](https://blog.playstation.com/?p=345372)
- **Wind simulation trades accuracy for volume.** Invisible "vorticles" (position, radius, direction) are summed by every particle. A height map of the terrain pushes particles up over hills instead of simulating airflow. [sourced] [Game Developer: vorticles](https://gamedeveloper.com/design/using-vorticles-to-simulate-wind-in-i-ghost-of-tsushima-i-)
- **Ambient life is particle driven.** Particles can spawn fully rigged animated meshes (frogs, birds, fish, crabs, bugs) that snap to terrain. A low-strength wind sphere around the player makes them scatter. Birds, crabs, seagulls, herons and cranes are placed by growth rules tied to a real-time biome lookup, so they follow biome changes automatically. One camera-following ambience system replaced hundreds of hand-placed emitters. Falling leaves rotate when they hit the ground and float on water. [sourced] [Game Developer: vorticles](https://gamedeveloper.com/design/using-vorticles-to-simulate-wind-in-i-ghost-of-tsushima-i-), [PlayStation Blog](https://blog.playstation.com/?p=345372)
- **Few plant types, pushed colour.** The team limited foliage types, pushed colour values, raised translucency and reduced texture noise. Each biome uses a limited set of foliage so it stays distinct (pampas with white flowers and drifting particles is the example). Procedural tools place the grass and trees, so density and type can be changed later without hand placement. [sourced] [PlayStation Blog: Crafting the world of Tsushima](https://blog.playstation.com/?p=333111)
- **Landmarks and paths.** Design rule: "if you can see it, you can reach it". Lines of torii gates lead to hidden shrines. The Guiding Wind blows toward the objective instead of a map marker. [sourced] [same post](https://blog.playstation.com/?p=333111)

### Horizon Zero Dawn / Forbidden West (Decima engine)

- **World is placed at run time on the GPU around the player.** Artists author a rule graph; GPU algorithms fill a dense world (vegetation, sounds, effects, wildlife, gameplay elements) as the player moves. Big edits (paint a tree line, move a road, turn desert into swamp) are cheap because nothing is baked. [sourced, abstract only] [GDC Vault: GPU-Based Run-Time Procedural Placement](https://www.gdcvault.com/play/1024120/GPU-Based-Run-Time-Procedural). The 80.lv write-up confirms only the topics, not numbers. [sourced] [80.lv](https://80.lv/articles/real-time-procedural-placement-in-horizon-zero-dawn/)
- **Forbidden West** moved foliage and alpha-tested geometry to a "loosely tiled deferred texturing" scheme to cut overdraw cost. [sourced, abstract only] [GDC Vault: Adventures with Deferred Texturing](https://gdcvault.com/play/1028035/Adventures-with-Deferred-Texturing-in)
- Digital Foundry-based coverage: draw distance, foliage density and geometry density are the visible gap between PS5 and PS4 versions. [secondary] [GamesRadar](https://gamesradar.com/horizon-forbidden-west-tech-breakdown-reveals-a-big-ps5-upgrade-on-zero-dawn-but-a-scaled-back-ps4-version). I could not read the original Digital Foundry article, so no density numbers.
- **Takeaway for NAGARA:** rule-based, distance-gated placement driven by biome and slope data is exactly what Horizon does, and it is also what we must do from a seed.

### Hellblade II (Ninja Theory, UE5)

- Over 370 photogrammetry pieces (the first game had one). Real Icelandic rock was kept in the studio as reference. The art director says scans give "a level of realism that you can't get by doing it by hand". Vistas stretch to the horizon. No map or HUD; audio and visual cues guide the player. [sourced] [Xbox Wire: The Wanderers](https://news.xbox.com/en-us/2024/05/20/hellblade-2-environmental-design-inspired-by-iceland/)
- Reviews credit Nanite, Virtual Shadow Maps and Lumen. [secondary] [search summary](https://www.creativebloq.com/3d/video-game-design/the-making-of-senua-s-saga-hellblade-2)
- Not found: layering, palette or foliage specifics. Relevance to us: this is a hand-built, scan-heavy approach, not procedural. Lesson is *scanned rock and ground quality*, which fits our 4K scanned ground.

### Black Myth: Wukong (UE5)

- Moved from UE4 to UE5 mid-project. Technical director says Nanite and Lumen were first priority, and Nanite eased scene optimisation. [sourced via search summary of the Epic interview; page itself returned 403] [Epic developer interview](https://www.unrealengine.com/developer-interviews/black-myth-wukong-wows-with-ue5-early-access-visuals)
- Not found: any public foliage or scanning pipeline. Do not cite it for technique.

### Red Dead Redemption 2, Zelda TotK, Valheim, Sons of the Forest, Enshrouded

- **RDR2:** Rockstar has not publicly confirmed its vegetation tooling; I found no GDC talk or Digital Foundry foliage deep-dive. A "8 to 12 entities per square metre" figure circulates on a fan site but I could not verify it, so I discard it. [secondary, unreliable] [rockstar-files page](https://rockstar-files.pages.dev/reports/02_development/0190_Vegetation_Density.html)
- **Zelda TotK:** the GDC 2024 talks covered physics, sound and development process, not grass. Nintendo's partner NERD built terrain tools for caves and sky islands. Nothing public on vegetation placement. [secondary] [search summary](https://www.nerd.nintendo.com/2024/06/24/TOTK1.html)
- **Valheim:** Unity, deliberately low-poly with PS1-era influence; art director Robin Eyre wanted a style "as simple as possible but as inviting as possible", scoped so one person could make the assets. Heavy fog and lighting do the atmosphere work. Biome list was known in advance. No public instancing or grass breakdown found. [secondary] [Iron Gate FAQ](https://www.valheimgame.com/faq), [Pocket Tactics interview](https://www.pockettactics.com/valheim/interview), [Sportskeeda interview](https://widgets.sportskeeda.com/esports/news-the-story-deathsquitoes-rule-cool-valheim-s-journey-robin-eyre-art-director-creative-lead-sportskeeda-exclusive). **Lesson:** a restrained asset set plus strong fog, colour and light reads as beautiful. Valheim's biomes are separated by colour grade, fog and a small plant set.
- **Sons of the Forest:** Unity plus a Houdini terrain pipeline; roughly 4x the size of the first game; the team says it has "drastically more" plant, bush, tree and flower types. Press criticised map density, and the developers gave no technical answer. [secondary] [GamesRadar](https://www.gamesradar.com/how-endnight-games-levelled-up-sons-of-the-forests-island), [Dread Central](https://www.dreadcentral.com/interviews/473018/sons-of-the-forests-endnight-games-looking-forward-to-1-0). **Lesson:** more plant *types* in each area, plus density, is what the team itself says matters.
- **Enshrouded:** proprietary voxel engine ("Holistic"), fully terraformable; reviewers note effort to hide the blocky look. No public vegetation breakdown. [secondary] [PC Games Hardware test](https://www.pcgameshardware.de/Enshrouded-Spiel-74267/Specials/1-0-Technik-Test-Benchmarks-Release-1556566/). Not directly useful to us.

### No Man's Sky (procedural, praised for palette)

- Art director Grant Duncan's GDC talk was about building one *holistic palette* system for every planet, which was labour-intensive up front. Climate drives flora and fauna types; each biome has several subtypes/templates. [secondary] [Kill Screen](https://killscreen.com/how-no-mans-sky-paints-18-quintillion-worlds-algorithmic-brush), [dev.to summary](https://dev.to/dubeykartikay/how-no-mans-sky-creates-18-quintillion-planets-with-just-math-3fgf)
- A Stardock piece quotes the team as not generating 3D models procedurally: variety comes from placement, parameters and colour on hand-made parts. [secondary] [Stardock](https://www.stardock.com/games/article/490830/)
- **Lesson:** do not try to generate meshes procedurally. Generate *placement, tint and mix* from the seed, from a hand-curated palette per biome.

### Minecraft shader community

I did not research this successfully (no sourced fetch). From [general practice]: wind sway on leaves and grass, volumetric fog and god rays, and tinted water are the three things that transform plain blocks; all three are cheap shader work and are covered in the checklist below as general practice, not as a sourced claim.

---

## 2. Visual rules that make nature read as "rich"

Only the Ghost of Tsushima, Horizon, Hellblade, No Man's Sky and Valheim points above are sourced. The rest is [general practice] and should be validated by screenshots.

**Checklist to build against**

1. **Three vertical layers everywhere:** canopy (trees), mid-layer (shrubs, ferns, saplings), ground cover (grass, flowers, litter). Empty mid-layer is the most common reason a forest looks sparse. [general practice]
2. **Cluster, do not scatter uniformly.** Use noise masks to make groves, meadow patches, flower drifts and bare patches. Uniform scatter reads as a screensaver. Tsushima's pampas patches and Horizon's rule-graph placement are cluster-based. [sourced for rule-based placement; clustering principle is general practice]
3. **Few plant types per biome, strong identity, pushed colour.** Tsushima limits foliage types per biome and pushes colour values. [sourced] Target: 5 to 8 tree variants, 3 to 5 shrub, 4 to 6 flower, 2 to 3 grass per biome.
4. **Per-instance variation:** random yaw, scale 0.8 to 1.25, tint shift, slight lean. Cheap, kills repetition. [general practice]
5. **Ground blends into everything.** Rocks and trunks need a contact darkening or a decal/colour tint where they meet soil; paths need worn edges and different ground colour, with grass thinning toward them. [general practice]
6. **Detail near the camera, simplification far away.** Dense grass and flowers within about 40 to 60 m; shrubs to 150 to 200 m; trees far, with billboard or low-detail swap. Tsushima swaps distant grass for a texture. [secondary; distances are general practice and also match StraySpark's example of grass 60 m, bushes 200 m, trees 800 m, a vendor article](https://www.strayspark.studio/blog/nanite-foliage-procedural-placement-performance-guide-ue57)
7. **One wind signal for everything**, with a big slow gust layer and a small fast flutter layer. [sourced: Tsushima]
8. **Light and fog sell depth.** Per-biome fog colour and density, layered haze in valleys, light shafts through canopy, warm key light with cool shadows. Valheim leans on fog and lighting for its look. [secondary]
9. **Life from motion and particles:** falling leaves, pollen, fireflies, butterflies, birds crossing the sky, animals that flee when approached. Tsushima's biome-aware ambient particles are the model. [sourced]
10. **Landmarks and silhouettes:** visible shrines, big old trees, cliffs and waterfalls that you can navigate by. Tsushima: "if you can see it, you can reach it". [sourced]
11. **Water integrates with land:** shoreline reeds, wet dark soil band, lily pads, mist in wetlands. [general practice]
12. **Biome identity from the same machine:** same placement system, different palette (tree set, ground colour, fog, particles, sounds). No Man's Sky chains climate to flora/fauna to a palette. [secondary]
13. **Palette discipline:** one dominant hue, one accent hue, one neutral per biome. [general practice]

---

## 3. Unreal Engine 5 techniques, from a seed, at run time

**Important finding for us:** our terrain is a **dynamic mesh built at load, not a Landscape actor**. Many UE vegetation tools assume Landscape. That is the biggest risk in this section. The engine in this project is 5.8, and UE 5.8 added a new experimental **Mesh Terrain** system (not heightfield, supports caves and overhangs). Forum reports say Water plugins do not work with it and a 16K terrain takes about a minute to load. [secondary] [UE 5.8 released thread](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274). We use our own dynamic mesh, not Mesh Terrain; I did not evaluate Mesh Terrain adoption.

| Technique | Works on our runtime mesh? | Cost on 4 GB | Notes |
|---|---|---|---|
| **PCG runtime generation** | Partly | Moderate | See below |
| **Hierarchical Instanced Static Mesh (HISM/ISM)** | **Yes** | Low to moderate | Safest path |
| **Landscape Grass Output (grass from ground material)** | **No** (Landscape only) | n/a | Do not plan on it |
| **Runtime Virtual Texture (RVT) blending** | Probably no for our mesh | Moderate | See below |
| **Nanite foliage (5.7 voxel)** | Yes (instances) | Risky on 4 GB | Experimental |
| **Niagara** | **Yes** | Low | Good fit |
| **Simple animal AI** | **Yes** | Low | Use own code |

### PCG framework at runtime

- Runtime generation creates and cleans up content near generation sources (player, streaming source), prioritised by distance and view direction; it works in standalone builds. Default frame time budget is 16.67 ms (`pcg.FrameTime`), up to 16 components generating at once. Use hierarchical generation: big grids for big meshes, small grids for grass and stones, and keep radii shrinking with grid size. Requires partitioned components. [sourced] [Epic: PCG generation modes](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine) (note: the fetched page is labelled UE 5.9, so details can differ from 5.8).
- GPU PCG is **Beta**: "use caution when shipping". GPU-spawned instances live only in GPU memory, so **no collision, navigation, ray tracing or distance field**. Only a short list of nodes runs on GPU (Static Mesh Spawner, Copy Points, Transform Points, Custom HLSL and a few others). [sourced] [Epic: PCG with GPU processing](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine)
- 5.6 added lazy readbacks, multithreaded graph execution by default, and GPU hierarchical generation. [secondary] [search summary](https://forums.unrealengine.com/t/unreal-engine-5-6-released)
- **Runtime-mesh problem, reported:** in 5.7.3 a user with no Landscape and a terrain built in C++ each session got **zero points** from World Ray Hit Query plus Surface Sampler, even though normal line traces hit the mesh. No fix in the thread. [sourced] [UE forum](https://forums.unrealengine.com/t/pcg-surface-sampler-generates-0-points-on-runtime-created-geometry-5-7-3/2754135). Another 5.8 thread (GPU PCG grass on Mesh Terrain via an HLSL point generator and raycast) reports some foliage hovering metres above the ground and has no answer. [sourced] [UE forum](https://forums.unrealengine.com/t/how-do-i-recreate-gpu-pcg-grass-with-ue-5-8-mesh-terrain/2729930)
- **Implication:** this is exactly our situation. **Do not bet on PCG surface sampling over our mesh without a quick prototype.** A safer pattern: we already know the height field, so compute points ourselves in C++ (from the seed, height, slope, biome and noise masks), then hand them to PCG as points or straight to ISM. Epic's PCG 5.8 notes also list default Point Generator seed changes, so seed reproducibility needs a test. [sourced] [UE 5.8 released thread](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274)

### Hierarchical Instanced Static Meshes (our recommended base)

- Works on any geometry because we supply transforms. CPU culling cost is real: a vendor test cut CPU culling about 30% by raising cluster size from 64 to 128 and lowering max instances per component to 32,768. Per-type cull distances were called the single highest-impact change. [secondary, vendor, one test scene on an RTX 4070] [StraySpark](https://www.strayspark.studio/blog/nanite-foliage-procedural-placement-performance-guide-ue57)
- Same source: about 64 bytes per instance transform; ~100,000 visible instances across 30 mesh types estimated at 320 to 740 MB total with Nanite. On a 4 GB card shared with 4K ground textures, that is a **large share**. [secondary]
- [general practice] build one component per (mesh type, chunk), stream with our existing chunk system, and cull by distance.

### Nanite foliage (5.4 through 5.8)

- 5.7: dedicated Nanite Foliage (voxel representation, Nanite Assemblies) arrived as **Experimental**. [secondary] [80.lv](https://80.lv/articles/get-a-glimpse-of-nanite-foliage-with-voxel-representation-in-ue5-7)
- Reported problems in 5.7: noise/artifacts with voxel plus WPO on static meshes at mid range (staff said no timeline; recommended skeletal animation), VSM performance issues with Voxelize, thin branches disappearing at distance. [secondary, forums] [forum](https://forums.unrealengine.com/t/ue-5-7-2-vsm-performance-with-nanite-voxelize-and-r-shadow-nanitelodbias/2706943), [forum](https://forums.unrealengine.com/t/5-7nanite-foliage-voxel-staticmesh-wpo/2690512)
- 5.8: Procedural Vegetation Editor makes Nanite-ready wind-reactive plants (Experimental). Patch notes show fixes to voxel foliage not rendering on some platforms and assembly build assertions. **No hard performance numbers from Epic.** [secondary] [UE 5.8 released thread](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274)
- A demo ran 200 trillion polygons at 30 FPS on an RTX 4090; not relevant to a 3050 Ti. [secondary] [80.lv](https://80.lv/articles/get-a-glimpse-of-nanite-foliage-with-voxel-representation-in-ue5-7)
- **Verdict for 4 GB:** use ordinary Nanite static meshes for rocks and cliffs and moderately dense trees, but keep each tree to 20,000 to 40,000 source triangles (vendor guidance: 100,000 triangles costs about 3x the Nanite memory). Treat Nanite Foliage voxels as an experiment to test later, not the base. Mobile later: Nanite is not available on Android/iOS in a comparable form [general practice, verify], so plan lower-detail fallbacks.
- 5.8 also made **Lumen Lite** (up to 2x faster than Lumen High, aimed at 60 FPS on lower-end PCs) and MegaLights production-ready. [secondary] [UE 5.8 released thread](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274). Worth testing on the laptop.

### Grass from the ground material

- Landscape Grass Output is Landscape-only [general practice; matches the forum discussions that compare PCG to "landscape grass"]. On our mesh you scatter grass yourself: either ISM clusters near the camera, or GPU PCG (Beta, no collision, Surface Sampler issues above).
- **Best fit:** a camera-centred ring of grass instances from C++ with a ground-colour-matched tint, plus a cheap shader-only far-grass look (tinted ground texture). [general practice]

### Runtime virtual textures and blending

- Epic's RVT documentation says RVT works best with Landscape, but non-Landscape actors can write to an RVT volume and be sampled by the landscape (old 4.26 and 4.27 docs). Mesh-to-mesh blending is reported to be limited and has mip issues under World Partition. [secondary] [UE docs](https://dev.epicgames.com/documentation/unreal-engine/runtimevirtual-texturing-quick-start-in-unreal-engine), [forum](https://forums.unrealengine.com/t/rvt-mesh-blending-is-not-working-properly-why-are-we-having-mipmapping-issues-with-our-rvt/663182)
- **For us:** skip RVT. Use **vertex colours or a splat texture generated from our height/slope/biome data** to blend rock, soil, grass, path and mud in the ground material, and **tint the base of rocks with a soft ground-colour material** or a simple decal. [general practice]

### Wind

- Copy the Tsushima model: one global scrolling gust noise sampled in the vertex shader by every plant, with a smaller flutter layer, via a Material Parameter Collection. [sourced pattern] [PlayStation Blog](https://blog.playstation.com/?p=345372). Cost is vertex shader only. WPO with Nanite breaks VSM caching and, in some cases, shadows in 5.6 [secondary] ([forum](https://forums.unrealengine.com/t/unreal-engine-5-6-nanite-trees-painted-with-foliage-tool-dont-cast-shadows-when-wpo-is-enabled/2596402/15)), so **keep wind on non-Nanite foliage meshes** or accept the cost.

### Niagara for life

- Niagara GPU boid and flocking setups for birds, fish and insects are common, and Epic's own Matrix Awakens used simple meshes with texture-based animation. One poster claims 20k birds without big loss; no hardware given. [secondary] [search summary](https://beforesandafters.com/2022/04/04/how-to-sim-birds/). Butterflies, fireflies, pollen and falling leaves are small particle counts. [general practice] **Low cost, works on any world.** Profile with Unreal Insights. Make particles biome-aware as in Tsushima. [sourced]

### Simple animal AI

- Epic's Mass Entity is available in 5.8 but I found no performance data for animals [no source]. For deer and foxes, a plain **Pawn or Character with a small state machine** (graze, wander, alert, flee, rest) using a few navmesh queries is cheap at tens of animals within 100 m. We already build navmeshes per map. Use a simple flee when the player is within a radius (Tsushima's animals scatter when a low-strength wind sphere around the player touches them). [sourced for the scatter idea; the AI design is general practice]
- Skeletal animals: use LOD and **animation update-rate optimisation**; beyond ~60 m stop animating or despawn. [general practice]

---

## 4. Free assets with commercial-friendly licences

I could not download or open any asset (instructed not to), so sizes and poly counts are what pages show; "not stated" means the page did not say.

### Animals

| Pack | URL | Licence | Content | Style | Fits realistic? |
|---|---|---|---|---|---|
| **Quaternius Ultimate Animated Animal Pack** | https://quaternius.com/packs/ultimateanimatedanimals.html | CC0 | 12 animals, 12+ animations each (walk, gallop, attack, death, jump). Names not listed on the page; I believe the set includes a stag, wolf and fox but **I could not confirm it**. Formats FBX/OBJ/Blend/glTF | Low-poly (poly count not stated) | **No. Stylised.** Good only if we accept a stylised animal layer |
| Quaternius LowPoly Animated Animals | https://quaternius.itch.io/lowpoly-animated-animals | CC0 | 6 farm animals (cow, horse, llama, pig, pug); commenters say only some had walk/run | Low-poly | No, and wrong species |
| OpenGameArt CC0 3D animals collection | https://opengameart.org/content/cc0-3d-animals-creatures | CC0 per collection title; **must check each model** | Lists Deer Female, Old Deer Male, Rabbit (animation not confirmed). Page itself returned 403 to me; this came from search snippets | Unknown | Unknown |
| OpenGameArt rabbit (CDmir) | https://opengameart.org/content/rabbit-0 | CC0 (search snippet) | Rigged, animated, .blend | Low-poly | No |
| Poly Pizza | https://poly.pizza/search/deer | Mixed; each page shows its licence | Lists "Stag" and "Deer" by Quaternius, plus Poly by Google deer, fox, rabbit, squirrel, mallard (static) | Low-poly | No |
| Sketchfab "WildPoly3D" | https://sketchfab.com/WildPoly3D | **Not confirmed** | Animated low-poly fox, boar, rabbit | Low-poly | No |

**Plain finding: I found no CC0, realistic, animated deer or fox with walk and run clips.** Realistic animated animals found were paid (e.g. a $9.99 forest animals kit with boar, deer, fox, rabbit on CGTrader), which is not free and not CC0. [secondary] [search results](https://www.cgtrader.com/3d-models/animal/mammal/low-poly-and-realistic-wildlife-animated). Options: (a) use Quaternius animals and give them a realistic-ish material and scale, accepting a stylised silhouette; (b) buy one realistic pack; (c) check Fab (which now may include free animal assets, requires an Epic account) [not verified]; (d) animate a retopologised model ourselves in Blender (owner has Blender and ForgeGUI available).

### Trees, plants, rocks

| Asset | URL | Licence | Content and size | Poly/texture level | Realistic? |
|---|---|---|---|---|---|
| **Poly Haven models** (nature category) | https://polyhaven.com/models/nature (API list: https://api.polyhaven.com/assets?type=models&category=nature) | **CC0**, commercial OK, no credit needed | 91 nature assets at fetch: 17 trees, 23 plants, 8 flowers, 3 grass, 40 rocks. Examples: Fir Tree 01, Pine Tree 01, Pine Sapling Small/Medium, Dead Tree Trunk, Fern 02, Moss 01, Celandine 01, Dandelion 01, Grass Medium 01/02, Boulder 01, Namaqualand boulders and cliffs, Rock Face 01/02, Rock Moss Set 01/02 | Scanned. The page numbers are file sizes in bytes (e.g. Pine Tree 01 about 17 MB, Fir Tree 01 about 7.9 MB, Fern 02 about 6 KB, Rock 07 about 28 KB). **Poly counts were not shown.** Some trees are very heavy | **Yes, realistic.** Pine and fir fit Highland Forest; ferns/moss fit Deepwood and Wetlands. Few broadleaf or birch trees |
| Poly Haven licence | https://polyhaven.com/license | CC0 | Website text and example renders are not CC0 | n/a | n/a |
| Poly Haven collections: Pine Forest, A Verdant Trail, Namaqualand | https://polyhaven.com/collections | CC0 | Pine Forest has stumps, saplings, ferns, mossy rocks and forest ground | Scanned | Yes |
| **Quaternius Stylized Nature MegaKit** | https://quaternius.com/packs/stylizednaturemegakit.html | CC0 | 116 models: 40 trees, 35 plants and flowers, 27 rocks, plus grass, bushes. Leaves switch among 7 varieties; source version has wind shader | Stylised (Ghibli-like) | **No.** Would clash with 4K scanned ground |
| Quaternius Ultimate Nature Pack | https://quaternius.com/packs/ultimatenature.html | CC0 | 150 models, FBX/OBJ/Blend, untextured, not animated | Low-poly | No |
| Quaternius other nature packs (Simple Nature, Ultimate Stylized Nature, Stylized Tree) | https://quaternius.com/packs.html (page listing returned the pack names) | CC0 per site | not fetched | Low-poly/stylised | No |
| **Kenney Nature Kit** | https://kenney.nl/assets/nature-kit | CC0 | 330 files; asset count and size not stated | Low-poly, stylised | No |
| **ambientCG** | https://docs.ambientcg.com/ (licensing page redirected; I could not read it) | CC0 (well known, **not verified here**) | PBR materials (ground, rock, bark, mud, moss) | Photo-scanned, up to 8K | **Yes, for the ground** |
| **Fab / Quixel Megascans** | https://www.fab.com | News on 5-6 Nov 2026: the **full Megascans library (~23,000 assets) is going free, permanent**; listings update to Nov 12 so check each one. Fab terms are tied to your **Epic Games account, so a Fab account is required** | Includes scanned rocks, cliffs, plants, ground, and **Megaplants** (5 tree species in the first release: Black Alder, Norway Maple, Common Hazel, European Aspen, European Beech; for the Procedural Vegetation Editor, Experimental) | Scanned, high; Nanite meshes are heavy | **Yes**, but heavy for 4 GB; license text must be read at download time [sourced] [80.lv, 6 Nov 2026](https://80.lv/articles/entire-quixel-megascans-library-now-available-for-free/), [80.lv Megaplants](https://80.lv/articles/create-lush-nanite-foliage-ready-forests-with-this-free-quixel-asset-pack), [CG Channel](https://www.cgchannel.com/?p=179945). Reports conflict on whether Megascans were free before this, so confirm on Fab |

**Gaps I could not fill with a source:** CC0 birch, broadleaf, swamp/dead-tree packs beyond Poly Haven; lily pads and reeds; butterfly and bird meshes. Poly Haven has no reeds or lily pads in what I read. Quaternius's low-poly packs may contain some but would be stylised. Next step: search Fab (after account) for "reeds", "lily pad", "birch", "swamp tree" and confirm licence per listing.

**Distinction for the owner:** CC0 is safest (no attribution, can edit). Fab and Megascans have their own licence tied to your account; it allows use in any engine per a 2025 forum post [secondary] but I did not read the licence itself.

---

## 5. Recommendation (what gives the biggest jump for the effort, in order)

1. **Atmosphere first (fog, light, colour grade per biome).** Cheapest and biggest visual change; Valheim and Tsushima both depend on it. Per-biome fog colour/density, sun colour, a haze layer. [sourced: Valheim and Tsushima articles; effort is general practice]
2. **Ground that is not flat-coloured.** Splat-blend soil, grass, rock, moss, path mud from slope/height/biome with 4K tiling PBR materials from ambientCG or Poly Haven, with detail normal near the camera. You already have this direction; push contrast and macro-variation.
3. **Dense grass and ground cover via your own C++ ISM ring around the camera** (do not wait on PCG over a runtime mesh). Cluster with noise, per-instance tint and scale. Tight near radius (about 40 to 60 m).
4. **Add the mid-layer and clusters:** ferns, shrubs, flowers in drifts, fallen logs, moss rocks. Take assets from Poly Haven (Pine Forest collection: ferns, saplings, mossy rocks).
5. **One global wind** for foliage and a few leaf/pollen particles.
6. **Rocks and cliffs from scanned assets** with a soft contact tint at the base; place along slopes and water edges. Waterfalls: a simple scrolling-material mesh strip plus mist Niagara at the base; place at river drops.
7. **Life:** Niagara butterflies, fireflies and falling leaves per biome first (cheap), then birds, then deer and foxes with a simple wander/flee state machine.
8. **Paths:** generate from the seed between landmarks with A* on slope cost; paint as a splat layer with thinned grass and worn edges. [general practice]
9. **Prototype, then decide on PCG GPU and Nanite Foliage.** Time-box a test of PCG with our own points; a test of Nanite voxel foliage on the 3050 Ti. Do not commit until frame time and VRAM are measured.
10. **Budget check on the real laptop at each step** (VRAM with 4K ground textures is the likely limit; the vendor estimate of 320 to 740 MB for a dense Nanite forest is a large slice of 4 GB). Use `stat gpu`, `stat nanite` and Unreal Insights.

Biggest unresolved risk: no confirmed, sourced realistic CC0 animated animals, and PCG surface sampling over a runtime-built mesh is reported broken.

---

## Source quality notes

- Strong: PlayStation Blog posts and Game Developer article on Tsushima; Epic's own PCG pages; Poly Haven licence and API list; Xbox Wire on Hellblade II.
- Weak: GDC Vault pages (abstract only), forum threads, and the StraySpark article (vendor with a product to sell; one test scene).
- The Epic PCG pages I fetched are labelled UE 5.9, so check them against the 5.8 docs in `Docs/EngineReference/unreal/`.
- Search tool summaries were my main route for several items; each is marked [secondary].
