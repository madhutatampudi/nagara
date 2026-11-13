---
paths:
  - "Nagara/Source/Nagara/Combat/NagaraEnemy*.{h,cpp}"
  - "Nagara/Source/Nagara/World/NagaraEncounter*.{h,cpp}"
  - "Nagara/Source/Nagara/Variant_Combat/AI/**/*.{h,cpp}"
---

# NAGARA enemy AI rules

Adapted from Claude Code Game Studios `ai-code.md` (MIT) for this project.

- **Enemies must telegraph.** The player needs time to read an attack and block, dodge or perfect-block it. Do not shorten wind-ups below what the block and dodge windows allow.
- **Enemies must also act.** An awake enemy with the player in reach has to attack within a few seconds. The template StateTree circles outside striking distance; `ANagaraEnemy`'s attack pressure (`EngageDistance`, `AttackReach`, `MinAttackDelay`, `MaxAttackDelay`) exists to guarantee this. Keep it working when changing AI.
- **Measure, do not assume.** "The enemy fights" is verified by a check that requires a hit to land on the player, with the time recorded. Run AI checks several times: template AI timing is random and one pass proves little.
- **Parameters are tunable** from the enemy's `UPROPERTY` fields, per instance or Blueprint, not hard-coded.
- **AI is debuggable.** `LogNagaraEnemy Verbose` prints swing traces and a state line every 2 s. Add to it rather than adding ad-hoc logs.
- **Locking and waking go through `LockAI`/`UnlockAI`/`SetPassive`**, which pause the StateTree as well as stopping movement. Do not set `bIsAttacking` or walk speed directly elsewhere.
- **Budget:** keep per-enemy `Tick` work small; no allocation or world queries per frame beyond what is there.
- **Creative limit:** deities are never enemies, and enemy names used in prototype levels are placeholders.
