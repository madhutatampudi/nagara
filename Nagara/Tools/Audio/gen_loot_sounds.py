"""NAGARA - PLACEHOLDER loot sounds, synthesised (loot core task 3 leftover, 2026-11-30). Original tones, no samples, no downloads.

Writes 16-bit mono 44.1 kHz WAVs next to this file:
  S_Loot_Drop.wav       a small bell glint; the game pitches and scales it per tier (common low and quiet, legendary high and full)
  S_Loot_Legendary.wav  a rising shimmer swell with a sparkle run, played on top for legendary and set drops
  S_Loot_Pickup.wav     a quick bright double blip when a piece goes in the bag
Import them with Tools/Python/loot_sounds_import.py. Replace with designed audio when the audio pass comes.
Run: python gen_loot_sounds.py   (standard library only)
"""
import math
import os
import struct
import wave

RATE = 44100
HERE = os.path.dirname(os.path.abspath(__file__))


def bell(t, f, decay):
    """A struck-bell partial set: fundamental plus two inharmonic partials, each with its own decay"""
    out = 0.0
    for mult, amp, dk in ((1.0, 1.0, 1.0), (2.76, 0.42, 1.8), (5.40, 0.18, 3.2)):
        out += amp * math.sin(2 * math.pi * f * mult * t) * math.exp(-t * decay * dk)
    return out


def attack(t, a):
    return min(1.0, t / a) if a > 0 else 1.0


def write(name, samples):
    peak = max(1e-9, max(abs(s) for s in samples))
    gain = 0.708 / peak   # -3 dBFS
    path = os.path.join(HERE, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s * gain)) * 32767)) for s in samples))
    print("wrote", path, "%.2f s" % (len(samples) / RATE))


def drop():
    n = int(RATE * 1.1)
    s = []
    for i in range(n):
        t = i / RATE
        v = bell(t, 880.0, 4.0) + 0.55 * bell(max(0.0, t - 0.045), 1318.5, 4.5) * (t >= 0.045)
        s.append(v * attack(t, 0.004))
    return s


def legendary():
    n = int(RATE * 2.6)
    chord = (220.0, 329.63, 440.0, 554.37, 659.25)
    sparkle = (1760.0, 2217.46, 2637.0, 3520.0)
    s = []
    for i in range(n):
        t = i / RATE
        swell = min(1.0, t / 0.55) ** 2 * math.exp(-max(0.0, t - 0.55) * 1.6)
        trem = 1.0 + 0.18 * math.sin(2 * math.pi * 6.0 * t)
        v = sum(math.sin(2 * math.pi * f * t + k) for k, f in enumerate(chord)) / len(chord) * swell * trem
        for k, f in enumerate(sparkle):   # a rising run of tiny bells as the swell peaks
            start = 0.35 + 0.09 * k
            if t >= start:
                v += 0.35 * bell(t - start, f, 7.0)
        s.append(v)
    return s


def pickup():
    n = int(RATE * 0.32)
    s = []
    for i in range(n):
        t = i / RATE
        v = math.sin(2 * math.pi * 1318.5 * t) * math.exp(-t * 28.0) * attack(t, 0.003)
        if t >= 0.07:
            u = t - 0.07
            v += math.sin(2 * math.pi * 1760.0 * u) * math.exp(-u * 18.0) * attack(u, 0.003)
        s.append(v)
    return s


if __name__ == "__main__":
    write("S_Loot_Drop.wav", drop())
    write("S_Loot_Legendary.wav", legendary())
    write("S_Loot_Pickup.wav", pickup())
