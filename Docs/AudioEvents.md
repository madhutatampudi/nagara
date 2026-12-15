# NAGARA audio events: what to fetch

Format: 44.1 or 48 kHz WAV, mono for one-shots (they are placed in 3D), stereo for music and ambience. Drop files in one folder, set `NAGARA_AUDIO_SRC` to it and run `Nagara/Tools/Python/import_audio.py`. File name prefix = event (see "Name prefix"); `_01`, `_02`... are the variations. Missing events stay silent (logged once).
Plan: Fab sound packs, CC0 or Fab standard licence. Tells matter most.

| Event | Name prefix | Variations | Length | Notes |
|---|---|---|---|---|
| Hero swing, light | HeroSwingLight | 4 | 0.2-0.4 s | whoosh, short |
| Hero swing, heavy | HeroSwingHeavy | 3 | 0.4-0.7 s | deeper whoosh |
| Hit on flesh | HitFlesh | 5 | 0.2-0.4 s | thud + cut |
| Hit on armour or shield | HitArmour | 4 | 0.3-0.5 s | metal clank |
| Block | Block | 3 | 0.3-0.5 s | steel on steel |
| Perfect block | PerfectBlock | 3 | 0.5-0.9 s | bright ring, longer tail |
| Guard break | GuardBreak | 2 | 0.6-1.0 s | crack/shatter |
| Hero hurt | HeroHurt | 4 | 0.3-0.6 s | grunt, no words |
| Hero death | HeroDeath | 2 | 1.0-2.5 s | |
| Dodge | Dodge | 3 | 0.2-0.4 s | cloth/roll swish |
| Out of Breath | OutOfBreath | 2 | 0.4-0.8 s | gasp |
| Footstep (NOT wired: no hook exists yet) | Footstep | 6 | 0.15-0.3 s | skip for now |
| Enemy tell, normal | EnemyTell | 4 | 0.3-0.5 s | clear, must cut through the mix, hearable from behind |
| Enemy tell, heavy (red) | EnemyTellHeavy | 3 | 0.5-0.8 s | lower and louder than the normal tell, distinct |
| Enemy swing | EnemySwing | 4 | 0.2-0.5 s | |
| Enemy death | EnemyDeath | 4 | 0.5-1.2 s | |
| Finisher | Finisher | 3 | 0.6-1.2 s | heavy impact |
| Boss charge | BossCharge | 2 | 1.0-2.0 s | |
| Boss spore | BossSpore | 2 | 0.8-1.5 s | |
| Boss rope snap | BossRopeSnap | 2 | 0.5-1.0 s | |
| Boss stun | BossStun | 2 | 1.0-2.0 s | |
| Loot drop / legendary / pickup | (already present) | 0 | | existing S_Loot_* assets |
| UI click / hover | UiClick, UiHover | 2 + 2 | 0.05-0.2 s | |
| Music: menu | MusicMenu | 1 | 2-4 min loop | stereo |
| Music: explore | MusicExplore | 1-2 | 2-4 min loop | calm, sparse |
| Music: combat | MusicCombat | 1-2 | 1.5-3 min loop | drums, same tempo as explore if possible |
| Music: boss | MusicBoss | 1 | 2-4 min loop | |
| Music: victory | MusicVictory | 1 | 10-30 s | one-shot, no loop |
| Music: death | MusicDeath | 1 | 10-30 s | one-shot, no loop |
| Ambience: forest bed | AmbForest | 1 | 1-3 min loop | wind, leaves, distant water; stereo |

Total: about 56 one-shot files (without footsteps), 7 long files. Music and ambience are streamed; one-shots are loaded at level start.
