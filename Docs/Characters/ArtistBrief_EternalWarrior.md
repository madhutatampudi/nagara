# Artist brief: the Eternal Warrior (protagonist)

A hand-off for a 3D character artist. It adds the technical requirements for this project to the look that is already defined.

## References

- Look: `Docs/Concept/Nagara_Eternal_Warrior_Character_Sheet.png` (front, side, back, face, armour details, sword, materials). Cropped views are in `Docs/Characters/Reference/`.
- Character standards and naming: `Docs/Characters/CharacterBlueprint.md`, parts 1, 3, 4 and 6.
- Art direction and palette: `Docs/ArtDirection.md`.

The approved look must not be changed without the owner's approval.

## Who he is (for the artist's feel, not for inventing lore)

A quiet, formal male warrior, about 20 to 25, 178 cm, athletic and broad-shouldered. Sharp face, long black hair worn half up, short trimmed beard, an ancient symbol on the forehead. His history is deliberately unknown.

## What to build

| Part | Notes |
|---|---|
| Body and head | Realistic anatomy with stylised detail. Face must hold up in a close-up. |
| Hair and beard | Hair cards or a low-cost groom alternative; must work on mobile later. |
| Armour | Black metal plates with royal-gold dragon engraving; emerald gems on chest, shoulders and belt that can glow. Layered shoulder, forearm, thigh and shin pieces. |
| Cloth | Emerald tabard and rear cloak panels with gold trim, torn at the hem. |
| Greatsword | Broad, straight, double-edged, two-handed. Black blade, emerald runes, black grip, gold dragon-inspired guard. Separate mesh. |
| Ultimate form (later, optional quote) | Extra gold plates and a helmet that forms from the shoulder and chest armour. |

## Technical requirements

- **Engine:** Unreal Engine 5.8.
- **Skeleton:** must use, or be cleanly retargetable to, the UE5 Mannequin (Manny) skeleton. The game's movement and combat animations run on it. Extra bones for cloth and hair are fine, added as children.
- **Pose:** A-pose matching the UE5 Mannequin.
- **Scale and axes:** centimetres, 178 cm tall, Z up, facing +Y in Blender (so +X forward after UE import).
- **Sockets wanted:** `hand_r` grip for the sword, and a back mount for the sheathed sword (diagonal across the back).
- **Triangle budget:** LOD0 about 60k to 80k for the character and 8k to 12k for the sword; LOD1 half; LOD2 a quarter. PC first, mobile later.
- **Materials:** separate material slots for skin, hair, cloth, leather, black metal, gold, and emerald (emissive). Metal-roughness PBR.
- **Textures:** 4K for body and armour, 2K for the sword. Base Colour, Normal (DirectX), packed Occlusion-Roughness-Metallic, Emissive, Opacity only where needed.
- **Emissive control:** gems, sword runes, eyes and the forehead symbol on separate emissive masks, so the game can brighten them during Astra use.
- **Collision:** not needed; the game uses a capsule and traces.
- **Modular:** head, body, armour sets and sword as separate meshes on the one skeleton where practical.

## Deliverables

- `.blend` source with the structure in the character blueprint (`CHR_EternalWarrior` hierarchy).
- FBX exports: skeletal mesh, sword static mesh, LODs.
- Texture sets as PNG or TGA.
- A turntable render and a screenshot inside Unreal with the default mannequin animations playing.

## Acceptance checklist

The twelve-point checklist in `CharacterBlueprint.md` section 4.3, plus: runs, attacks, blocks and dodges in the game with no visible clipping of armour or cloth through the body.

## Not part of this brief

Animations (sword animations are being sourced separately), story or lore, and the other eleven characters, which follow the production order in the blueprint.
