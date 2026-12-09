# Fab and UE animation tools: shortlist for the owner (research only, 2026-11-30)

**Owner, 2026-11-30:** "for animation there [is] LLM animation of Fab, the UE animation, use that, or any animation helper tools from Fab".

**Status:** research only. Nothing was downloaded, bought or installed. Per the project rules, every download needs the owner's OK, and online or paid services are excluded.

**Method:** web search and page fetches by a research helper.
- Epic's blog returned 403, and the official Game Animation Sample listing on Fab was not opened.
- Rows marked **unverified** come from search snippets only.
- Check each listing's price, licence and supported UE version before downloading.

**Fit with NAGARA:** the hero's rig is already retargeted from the UE5 Mannequin with the IK Retargeter (`Tools/Python/hero_retarget*.py`). Mannequin-compatible packs drop into that pipeline.

## What "LLM animation of Fab" most likely means

There are two possibilities:

- **A text-to-motion plugin on Fab built on the Kimodo motion model**, for example "MIA MotionForge: Text to Animation" or "MotionSmith Pro V2". Per their forum posts these run locally with no cloud and no credits, but they need:
  - about 16 GB of model weights;
  - an NVIDIA GPU with 8 GB or more of VRAM. This laptop's RTX 3050 Ti has 4 GB, so likely too little;
  - a Hugging Face account with Llama 3 access.

  Price and licence are unverified.
- **Epic's free Game Animation Sample Project (GASP)**: motion matching with 500+ Mannequin animations, reportedly updated for UE 5.8.

Epic's own tools do not generate animation from text.

## Candidates

| Name | Link | Price | UE version (evidence) | Skeleton | Online / paid service |
|---|---|---|---|---|---|
| Epic Game Animation Sample (GASP) | unrealengine.com tech blog "now updated for UE 5.8" (blog 403; search snippet) | Free | 5.8 (snippet) | UE5 Mannequin, motion matching | No |
| Kingboars "Game Animation Sample Animations Retargeted to UE5 Mannequin, Animations only" | fab.com/listings/259f8545-f820-47b3-8fc1-e8ec5458214d | Free (listing) | "any version of UE5" for FBX; curves version 5.8 | UE5 Manny, FBX | No |
| MIA MotionForge: Text to Animation | forums.unrealengine.com/t/pr3vail-game-co-mia-motionforge-text-to-animation/2842724 | unverified | 5.8, Win64, editor-only | Manny/Quinn, Mixamo, CC, MetaHuman | Local; ~16 GB model from Hugging Face |
| MotionSmith Pro V2 | Fab (search only) | unverified | 5.8 | unverified | Local Kimodo; 8 GB VRAM; Llama 3 access |
| Kettunen Easy Procedural Hit Reactions | forums.unrealengine.com/t/kettunen-easy-procedural-hit-reactions/2741781 | unverified | 5.8 only (C++ plugin) | Control Rig over existing animation | Local |
| ProcHitReact | Fab (search only) | described as free, unverified | unverified | unverified | unverified |
| AIN Root Motion Baker | forums.unrealengine.com/t/ain-studio-ain-root-motion-baker/2745187 | unverified | 5.4-5.8 (snippet) | any (foot-contact root motion) | No |
| GameDevHero Great Sword Animation V1 | forums.unrealengine.com/t/gamedevhero-great-sword-animation-v1/2695722 | paid; time-limited free 108-animation sample via Discord | unverified | UE5 Mannequin (snippet) | No |
| MotionLLM Assistant | Fab (search only) | credits | unverified | unverified | **Cloud: excluded by project rules** |
| Animotive Kimodo cloud tier | (search only) | cloud | unverified | unverified | **Cloud tier excluded**; self-hosted needs a big GPU |

## Recommendation (PROPOSED: the owner decides)

1. **Locomotion: Epic GASP (free), or the Kingboars animations-only repack (smaller).**
   - These fit the existing Mannequin-to-EW_Rig retarget.
   - The hero currently uses retargeted Mannequin clips (C46).
   - Confirm the official listing's 5.8 support before downloading.
2. **Hit reactions: build them from the existing `EW_MM_HitReact_*` clips first.** This needs no download; see the combat brainstorm.
   - If more is wanted, Kettunen Easy Procedural Hit Reactions (5.8, local) is the candidate, once its price is confirmed.
3. **Souls-like sword attacks: no free UE5 Mannequin sword pack was confirmed on Fab.**
   - Options: GameDevHero's free sample (licence and size to check), or more hand-made attacks in Blender for the hero rig.
4. **Text-to-animation (Kimodo plugins): not recommended on this laptop.**
   - They need 8 GB+ of VRAM against 4 GB here, a 16 GB model, and a Hugging Face account with Llama 3 access.
   - Revisit on a bigger GPU, or if the owner wants to try it anyway.

**Owner decisions owed:**
- whether to download GASP or the Kingboars pack (name, link and size to confirm first);
- whether to try any paid or text-to-motion tool.
