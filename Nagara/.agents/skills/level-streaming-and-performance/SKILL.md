---
name: level-streaming-and-performance
description: Use for level/map loading, open-world streaming, World Partition, HLOD, Data Layers, async loading, loading hitches or stutter, shader/PSO stutter, frame-time and memory budgets, texture streaming, draw calls/batching, cache-friendly data (ECS/DOD), and profiling with Unreal Insights, RenderDoc, Unity Profiler or Godot's profiler.
---

# Level streaming and performance

## Senior stance
1. **Budgets first, features second.** Write the frame budget (16.6 ms at 60 fps, 33.3 ms at 30; split CPU game/render threads and GPU) and a memory budget per platform before content production. TimeShift found the PS3 build "severely out of memory... loading times were unacceptable" near ship. One engineer cut load times from 4 minutes to 25 seconds in under a week, which shows how much was left on the table by deferring it ([TimeShift postmortem](https://www.gamedeveloper.com/design/postmortem-saber-interactive-s-i-timeshift-i-)).
2. **Measure spikes, not averages.** A 60 fps average with a 200 ms hitch every 10 s is a broken game. Track p99 frame time and the hitch count.
3. **Profile on target hardware with shipping-like builds.** Editor and PIE numbers lie. TimeShift's team worked for months at "sub-optimal framerates" because optimisation lagged the content.
4. **Data-driven fixes only.** Capture, find the bottleneck, change one thing, re-capture.

## Streaming: how the pros chunk worlds
- **Insomniac, Marvel's Spider-Man:** Manhattan split into a grid of 128 m tiles.
  - PlayStation Blog interview (Mike Fitzgerald): "approximately 800 square tiles ... each 128 meters square", "several times larger" than Sunset Overdrive, and at top speed "loading about one new tile every second" ([PlayStation Blog](https://blog.playstation.com/archive/2018/09/06/insomniac-interview-the-tech-behind-marvels-spider-man)).
  - Elan Ruskin's GDC talk ([GDC Vault](https://www.gdcvault.com/play/1026496); quotes below are from the YouTube English auto-generated captions, not an official transcript, [YouTube](https://www.youtube.com/watch?v=KDhKyIZd3O8)): "typically about nine tiles loaded the one you're standing on the eight that are adjacent if you're close to a border it's more like 12" (16:40-16:45); "the budget we came up with was 20 megabytes per tile" (18:33); "20 Meg's up front and then 20 Meg's of detail that we load when you're not going at a breakneck pace" (20:00-20:09). Interiors are separate instanced spaces behind hidden transitions (about 21:41).
  - Tile count differs by source: the talk says "we've got 700 tiles in the city that's not even counting the interiors in the raft" (23:56-24:00) versus the blog's approximately 800. Both are reported as given; don't merge them.
  - [80.lv](https://80.lv/articles/the-gdc-talk-on-building-marvel-spider-man-s-world) only lists the topics. Sunset Overdrive's streaming has its own talk: [GDC Vault](https://gdcvault.com/play/1022269/Streaming-in-Sunset-Overdrive-s).
  - **Lesson:** stream by grid, give each tile a budget, and tie streaming radius and detail to player speed.
- **Indie lesson:** build and test chunk load/unload with grey boxes *before* fancy terrain. Prefetch along the velocity vector, prioritise urgent chunks, and cancel stale requests ([Cinevva](https://app.cinevva.com/blog/2026-02-25-open-world-browser-part-04-streaming-before-fancy)). Keep persistent game state out of streamed levels ([Xodius devlog](https://forgottenmemoriesxs.blogspot.com/2023/04/xodisu-studios-blog-9-joys-of-level.html)).

### Unreal 5: World Partition
- One persistent level split into grid cells, loaded and unloaded around **streaming sources** (player controllers, plus `WorldPartitionStreamingSource` components). Pre-load a teleport destination by enabling a source there first, then disabling it after the move ([Epic: World Partition](https://dev.epicgames.com/documentation/unreal-engine/world-partition-in-unreal-engine)).
- Per-grid **Loading Range** and **Block on Slow Streaming**. Blocking stops the player entering unloaded cells but trades that for a visible stall, so fix the root cause rather than relying on it.
- Related systems: One File Per Actor, **Data Layers** (load sets of actors by game state, such as village peaceful or attacked), Level Instancing, and **HLOD** for distant proxies, built from the Build menu or a commandlet (same doc).
- Common mistakes: huge actors spanning many cells; too many Runtime Data Layers active at once; HLODs never rebuilt after edits; testing only in PIE, where loading ranges can be scaled.
- **Async loading:** use soft references (`TSoftObjectPtr`) and `FStreamableManager::RequestAsyncLoad`. Never call `LoadSynchronous` during gameplay; it is a hitch by design ([Epic: async asset loading](https://dev.epicgames.com/documentation/unreal-engine/asynchronous-asset-loading-in-unreal-engine?lang=en-US)). Hard references in Blueprints silently pull whole asset chains into memory, so audit them with the Reference Viewer and Size Map.
- **Shader/PSO stutter** is the commonest PC hitch. UE 5.2+ PSO precaching compiles likely PSOs asynchronously as assets load. Validate misses, and consider a bundled PSO cache ([Epic: PSO precaching](https://dev.epicgames.com/documentation/en-us/unreal-engine/pso-precaching-for-unreal-engine), [Epic tech blog](https://www.unrealengine.com/en-US/tech-blog/game-engines-and-shader-stuttering-unreal-engines-solution-to-the-problem), [Tom Looman guide](https://tomlooman.com/unreal-engine-psocaching/)). TimeShift's lesson from 2007 still holds: no shader pre-compilation meant unplayable framerates, then 5-minute loads ([TimeShift](https://www.gamedeveloper.com/design/postmortem-saber-interactive-s-i-timeshift-i-)).

### Godot / Unity
- Godot: `ResourceLoader.load_threaded_request()` plus polling for background loads. Instance big scenes over several frames, and keep autoloads light.
- Unity: Addressables or async scene loading (`LoadSceneAsync` with `allowSceneActivation`). Activation itself can spike, so spread `Awake` and `Start` work out.
- (These are engine API pointers; check them against the docs for the user's engine version.)

## Memory and bandwidth
- **Texture streaming:** in Unreal, `stat streaming` shows the pool and *Over Budget*. Over budget means blurry mips and churn. Find offenders with `ListStreamingTextures` and `ListTextures` ([Epic: texture streaming metrics](https://dev.epicgames.com/documentation/unreal-engine/texture-streaming-metrics-in-unreal-engine?lang=en-US), [stat commands](https://dev.epicgames.com/documentation/en-us/unreal-engine/stat-commands-in-unreal-engine)). Fix the textures (resolution, compression, mip bias per group) before raising the pool.
- **Cache-friendly data:** Mike Acton's CppCon 2014 talk shows how object-per-entity layouts waste cache lines, and argues for contiguous arrays of what the hot loop actually reads ([video](https://www.youtube.com/watch?v=rX0ItVEVjHc), [slides repo](https://github.com/CppCon/CppCon2014)).
- **Real example: Factorio's belt rewrite.** It merged belts into transport lines and stored item gaps instead of positions, so moving items touches two numbers ([FFF #176](https://factorio.com/blog/post/fff-176)). Software prefetching of linked entities gave about 9-13% ([FFF #148](https://www.factorio.com/blog/post/fff-148)). **Lesson:** change the data representation before micro-optimising code.
- ECS (Unity DOTS, Bevy, flecs, Mass in UE) pays off for thousands of similar entities. For 50 unique actors it's overhead. Ask how many entities there are first.

## Draw calls and batching
- Unity: SRP Batcher cuts CPU setup per draw (not the draw count); GPU instancing suits many identical mesh+material pairs; the two interact, so pick per case ([Unity blog](https://unity.com/blog/engine-platform/srp-batcher-speed-up-your-rendering), [Unity docs](https://docs.unity.com/en-us/engine/7000.0/manual/analysis/graphics-performance-profiling/reduce-draw-calls/optimizing-draw-calls-choose-method)).
- Unreal: HLOD merges distant meshes; use instanced static meshes for repeats; keep material count per mesh low.

## Profiling playbook
| Engine | Tool | First thing to look at |
|---|---|---|
| Unreal | Unreal Insights ([doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-in-unreal-engine)) | Frame timeline; Game vs Render vs GPU; long `LoadPackage` or `Flush` events at hitches |
| Unreal | `stat unit`, `stat hitches`, `stat streaming` | Which thread is over budget |
| Godot | Debugger > Profiler, Visual Profiler, Monitors ([doc](https://docs.godotengine.org/en/stable/tutorials/scripting/debug/the_profiler.html)) | Physics vs process vs script time; draw calls in Monitors |
| Any GPU | RenderDoc ([capture a frame](https://renderdoc.org/docs/how/how_capture_frame.html)) | Overdraw, redundant passes, oversized render targets. Launch the game exe, not the editor |

## Checklist
- [ ] Frame and memory budgets written per platform in `docs/budgets.md`
- [ ] Perf capture on target hardware in a shipping/test config, with p50/p95/p99 frame times
- [ ] No synchronous loads in gameplay code (grep `LoadSynchronous`, `load(` in `_process`, `Resources.Load` in `Update`)
- [ ] Streaming tested with grey boxes at max player speed, plus teleports
- [ ] Shader/PSO cache strategy decided and tested on a cold cache
- [ ] Texture pool within budget; largest 20 textures justified
- [ ] Every perf change backed by before and after captures

## Example prompts
- "Use level-streaming-and-performance. Here's an Unreal Insights summary: 180 ms hitches when crossing district borders. Rank likely causes and give one experiment per cause."
- "Design World Partition settings for a 4x4 km open world on PS5 and Steam Deck. Give budgets, grid sizes and HLOD layers, and say what you'd measure first."
- "Our Godot city builder slows at 5,000 agents. Propose a data-oriented rewrite of the agent update and estimate the cache impact."
