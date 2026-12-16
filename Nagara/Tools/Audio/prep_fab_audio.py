"""Picks, trims, levels and renames Fab sounds for the game (names: Docs/AudioEvents.md).
  python prep_fab_audio.py [source] [output]
Source packs come from the owner's Fab library; they are git-ignored. Then import the output with Tools/Python/import_audio.py."""
import glob, os, subprocess, sys
SRC = sys.argv[1] if len(sys.argv) > 1 else 'D:/AI/Game/Downloads/Fab/Audio'
OUT = sys.argv[2] if len(sys.argv) > 2 else 'D:/AI/Game/Downloads/Fab/Audio_prepared'
SW = 'sword_modern_monkey/Free Realistic Sword Sound Effects Pack/'
RP = 'rpg_fantasy_100/RPG Fantacy 100 Assets/'
WH = 'general_whoosh/general_whoosh_48khz_16bit/'
VK = 'viking_war_horns/Viking War Horns/VWH/'
ML = 'free_music_15_loops/wav/'
FO = 'forest_ambient_mp3/Enchanted Forest Music '
def n(p, *k): return [p % i for i in k]
# event: (files, longest seconds, peak dB[, start here: seconds])
ONE = {
 'HeroSwingLight': (n(SW + 'Sword Swoosh/Swoosh %d.wav', 1, 2, 3, 5), .5, -9),
 'HeroSwingHeavy': (n(WH + 'Layered/GW_Whoosh_Combo_Heavy_%d.wav', 1, 2, 3), .9, -6),
 'HitFlesh':       (n(SW + 'Sword Attack/Sword Attack %d.wav', 1, 2, 3, 4, 5), .7, -4),
 'HitArmour':      (n(RP + 'Axes, maces and heavy weapons/11 (%d).wav', 1, 2, 3, 4), .8, -4),
 'Block':          (n(RP + 'Shields, armor and blocking/10 (%d).wav', 1, 2, 3), .7, -4),
 'PerfectBlock':   (n(RP + 'Sword impacts and clashes/12 (%d).wav', 1, 2, 3), 1., -2),
 'GuardBreak':     (n(RP + 'Combat impacts and environmental destruction/5 (%d).wav', 1, 2), 1., -2),
 'Dodge':          (n(WH + 'Update/Swooshes_Whoosh_Airy_Short_Mid_%d.wav', 1, 2), .5, -12),
 'EnemyTell':      (n(SW + 'Sword Unsheathe/Sword Unsheathe %d.wav', 1, 2, 3, 4), .6, -3),
 'EnemyTellHeavy': (n(RP + 'Orcs, Goblins & Humanoid Monsters/1 (%d).wav', 1, 2, 3), .9, -1),
 'EnemySwing':     (n(WH + 'Update/Swooshes_Swish_Sword_Swing_Heavy_%d.wav', 1, 2, 3, 4), .6, -8),
 'EnemyDeath':     (n(RP + 'Creature Attacks, Movement & Reactions/1 (%d).wav', 1, 2, 3, 4), 1., -5),
 'Finisher':       (n(SW + 'Sword Attack/Sword Attack %d.wav', 10, 11, 12), 1.2, -1),
 'BossCharge':     (n(VK + 'SW_Simple_%d.wav', 1, 2), 2., -3),
 'BossSpore':      (n(RP + 'Dark Magic, Curses & Summoning/1 (%d).wav', 1, 2), 1., -4),
 'BossRopeSnap':   (n(RP + 'Combat impacts and environmental destruction/5 (%d).wav', 3, 4), 1., -2),
 'BossStun':       (n(RP + 'Undead, Skeletons & Ghosts/1 (%d).wav', 1, 2), 1., -3),
 # 2026-12-16, chosen by measurement (length, attack, brightness), not by ear: the owner judges
 'HeroHurt':       (n(SW + 'Sword Attack/Sword Attack %d.wav', 6, 7, 8), .5, -6),
 'UiClick':        (n(RP + 'Enchantment, Runes & Magical Objects/1 (%d).wav', 2), .45, -16),
 'UiHover':        (n(WH + 'Update/Swooshes_Swish_Airy_Stick_Quick_%d.wav', 1, 3), .16, -26),
 'AstraGather':    (n(WH + 'Update/Swooshes_Whoosh_Low_%d.wav', 1, 2), 1.2, -8),
 'AstraBreaker':   (n(RP + 'Elemental Magic Effects/2 (%d).wav', 1, 3), 1., -2),
 'AstraSerpent':   (n(RP + 'Dragons & Large Reptilian Creatures/1 (%d).wav', 1, 2), 1., -4),
 'AstraBastion':   (n(RP + 'Enchantment, Runes & Magical Objects/1 (%d).wav', 3, 4), 1., -10),
 'AstraStorm':     ([WH + 'Update/Swooshes_Whoosh_Heavy_Hard_Fast_Impact.wav'], 2.2, -1, 1.25),
 'AstraBolt':      (n(RP + 'Elemental Magic Effects/2 (%d).wav', 2, 4), .9, -6),
}
# music: (file, seconds or None for the whole loop, loudness in LUFS)
LONG = {
 'MusicMenu':    (FO + '001.mp3', None, -20),
 'MusicExplore': (FO + '004.mp3', None, -24),
 'MusicCombat':  (ML + 'fantasy-rpg-music-pack/clash_of_steel_loop.wav', None, -18),
 'MusicBoss':    (ML + 'horror-music-pack/chase_loop.wav', None, -17),
 'MusicVictory': (VK + 'SW_WelcomeToValhalla_1.wav', 15, -17),
 'MusicDeath':   (VK + 'SW_Falling_3.wav', 12, -19),
}
def ff(*a): return subprocess.run(['ffmpeg', '-hide_banner', '-y', *a], capture_output=True, text=True)
def peak(f, flt):
    r = ff('-i', f, '-af', flt + ',volumedetect', '-f', 'null', '-')
    return float(r.stderr.split('max_volume:')[1].split('dB')[0])
os.makedirs(OUT, exist_ok=True)
bad = []
for ev, (files, cap, db, *at) in ONE.items():
    for i, f in enumerate(files, 1):
        f = os.path.join(SRC, f)
        if not os.path.exists(f): bad.append(f); continue
        # cut leading silence so the sound lands on the blow, stop at the cap with a short fade
        flt = (f'atrim=start={at[0]},asetpts=PTS-STARTPTS,' if at else '') + f'aformat=channel_layouts=mono,silenceremove=start_periods=1:start_threshold=-45dB,atrim=0:{cap},afade=t=out:st={cap*.8:.3f}:d={cap*.2:.3f}'
        out = f'{OUT}/{ev}_{i:02d}.wav'
        r = ff('-i', f, '-af', f'{flt},volume={db - peak(f, flt):.2f}dB', '-ar', '48000', '-c:a', 'pcm_s16le', out)
        if r.returncode: bad.append(out)
for ev, (f, cap, lufs) in LONG.items():
    f = os.path.join(SRC, f)
    if not os.path.exists(f): bad.append(f); continue
    flt = (f'atrim=0:{cap},afade=t=out:st={cap-2}:d=2,' if cap else '') + f'loudnorm=I={lufs}:TP=-2:LRA=11'
    r = ff('-i', f, '-af', flt, '-ac', '2', '-ar', '48000', '-c:a', 'pcm_s16le', f'{OUT}/{ev}_01.wav')
    if r.returncode: bad.append(ev)
print(len(glob.glob(OUT + '/*.wav')), 'files in', OUT); print('PROBLEMS:', bad or 'none')
