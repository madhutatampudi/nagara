---
type: "query"
date: "2026-12-14T16:10:29.510521+00:00"
question: "What is the current Nagara game state after checking Graphify and the current working tree?"
contributor: "graphify"
outcome: "useful"
source_nodes: ["UNagaraCombatComponent", "ANagaraCharacter", "ANagaraMapGenerator", "UNagaraRunSubsystem", "UNagaraStorySubsystem"]
---

# Q: What is the current Nagara game state after checking Graphify and the current working tree?

## Answer

World 1 is the active slice on UE 5.9. The December 8 graph maps the character, combat, world generation and story. December 13 saved evidence shows 28/29 on World 1 MapCheck, with Sightlines at 27.5% beyond 100 m and 600 m longest; the three phase-1 boss checks passed. Fixed trails and sites and local playtest logging postdate the export. See Docs/NagaraState-2026-12-14.md for source, package and manual QA status.

## Outcome

- Signal: useful

## Source Nodes

- UNagaraCombatComponent
- ANagaraCharacter
- ANagaraMapGenerator
- UNagaraRunSubsystem
- UNagaraStorySubsystem