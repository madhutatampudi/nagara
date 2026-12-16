# Before/after rewrites

All examples are our own, written for this pack (not quoted from any game). Each shows the banned pattern, then a rewrite.

## 1. Testament / significance inflation
- **Before:** "This sword is a testament to the enduring legacy of our village's smiths."
- **After:** "My grandfather made that. Took him all winter. Don't drop it."

## 2. Named emotion
- **Before:** "I feel so betrayed that you sided with the Guild."
- **After:** "The Guild. Right." *(turns back to the forge)* "Prices went up this morning."

## 3. Tricolon
- **Before:** "The Warden is cruel, cunning, and relentless."
- **After:** "The Warden counts the prisoners twice a day. He's never lost one."

## 4. Over-explaining a scene the player just saw
- **Before:** "As you saw, the bridge collapsed, which means we can no longer cross the river, so we must find another way."
- **After:** "Well. Swimming, then."

## 5. Negative parallelism
- **Before:** "This isn't just a job. It's a calling."
- **After:** "I'd do it for free. Don't tell the captain."

## 6. Two characters who sound the same
- **Before:**
  - Merchant: "Greetings, traveller. How may I assist you today?"
  - Guard: "Greetings, traveller. State your business."
- **After:**
  - Merchant: "Ah! You've got the look of someone with money and bad luck. Sit."
  - Guard: "Name. Business. Hurry up, it's cold."

## 7. Roguelike repeat-safe bark set (returning after dying to a boss)
Facts used: `last_death=boss_mire`, `deaths_to_boss_mire` count, relationship level.

| Criteria | Priority | Line |
|---|---|---|
| deaths_to_boss_mire == 1 | story, once | "So you met her. Everyone smells like the swamp after." |
| deaths_to_boss_mire == 3 | reaction, once | "Third time. She's starting to recognise you, you know." |
| deaths_to_boss_mire >= 5, relationship high | reaction, once | "Sit down. Eat something. Then tell me what she does before the big swing." |
| last_death=boss_mire | reaction, cooldown 3 runs | "Mud on your boots again." |
| any death | generic, cooldown 2 runs | "Back already?" |

Each line is short, names no emotion, and gets more specific as facts pile up. The most specific matching line wins, as in Valve's rule system.

## 8. Item flavour text
- **Before:** "A powerful amulet imbued with ancient magic that grants its wearer incredible strength."
- **After:** "The clasp is newer than the stone. Someone wanted it back badly enough to fix it."
- Stats go in the tooltip line ("+2 Strength"); the flavour line hints at a story instead of repeating them.

## 9. Narrator: echo the moment, don't tell the player how to feel
- **Before:** "You feel a deep sense of dread as you enter the crypt."
- **After:** "The torches here were lit recently. Nobody passed you on the way in."

## 10. Talent script rows (what the actor sees)
| ID | Feeding line | Line | Note |
|---|---|---|---|
| MIRE_RET_03 | (none) | "Third time. She's starting to recognise you, you know." | dry, half-amused, not looking up from work |
| GUARD_ALERT_01 | (crate falls off-screen) | "Who's there?" | quiet, nervous, about 10 m away |
| GUARD_EFFORT_04 | (none) | (hit grunt, 3 takes) | short; record with other efforts at session end |

## Read-aloud test
Say each line at speaking pace. If you need a breath in the middle, split it. If the line sounds right in any character's mouth, it isn't in anyone's voice yet.
