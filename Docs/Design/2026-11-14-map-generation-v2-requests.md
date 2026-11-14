# Map generation v2: owner requests (backlog)

**Date:** 2026-11-14 · **Status:** REQUESTED by the owner, not designed yet · **Phase:** 5 (procedural generation), third pass

The owner played the open level and asked for this work. It is queued for the next working session. Points 4 and 5 change the approved design in `2026-11-13-open-chunk-map-design.md`, and point 2 reverses its "No swimming" rule. The owner asked for these changes, so the old rules give way, but the new design needs the owner's approval before any building starts.

## Bugs observed by the owner
1. **Chunks clip into each other.** Geometry from one chunk pokes into its neighbours. The owner calls this "always" happening.
2. **The map is hard to walk.** The way is "always blocked". Barriers (about 35% of edges), cliffs, deep water and dense trees together make it feel closed. The goal is that walking works most of the time.
3. **Water looks blocky.** Water fills whole chunk squares beside plain land, which looks crude.
4. **Trees clip into buildings.** Tree placement does not keep clear of hall, marketplace, watchtower, temple or ruin footprints.

## Feature requests
1. **Swimming.** The hero can swim in deep water. Movement and animation are needed. Open: what happens to enemies, combat and stamina in water.
2. **Chunks about 10 times bigger.** Today a chunk is 30 m × 30 m.
3. **Chunks that are not squares.** Regions should have random, organic shapes, not a standard grid of blocks.

## Questions for the owner before design
- Does "10x" mean the chunk's width (30 m becomes 300 m, so 100 times the area) or its area (30 m becomes about 95 m)?
- Does the whole level grow too, or does it stay 600 m × 960 m with fewer, larger regions? The frame rate and streaming budget depend on this.
- Swimming: can the hero fight while swimming, is there a stamina or drowning limit, and do enemies follow into the water?

## Starting points (PROPOSED, not decided)
- Organic regions: Voronoi or flood-fill regions over a fine grid, with a noise heightfield in place of the three flat tiers. This also fixes blocky water, because rivers and lakes follow the noise and smooth spline banks.
- Traversability: fewer hard barriers, and a check that runs over 1,000+ seeds measuring the share of the map you can walk and the route lengths.
- Clipping: one shared footprint or occupancy map that buildings, trees, props and region edges all reserve space in before placing.
- Swimming: the Character Movement Component's swimming mode with water volumes, then animation.
