#!/usr/bin/env python3
"""Original menu music, synthesized from a written score (no samples, no borrowed tunes).
Three seamless loops, mono 32 kHz:
  shop.wav   - Japan Box / iQue: unhurried jazz, electric piano, upright-ish bass, brushes, vibraphone
  studio.wav - Paint / Pikachu: bright and bouncy, plucked square lead, marimba, claps
  night.wav  - Classic / Grape / 64DD: slow pads, soft bells, sub bass
Writes music/<name>.wav (preview on the Mac) and music/<name>.wav64 (vadpcm, loops) for the card.
Usage: make_music.py <out dir>"""
import os, subprocess, sys
import numpy as np

SR = 32000
OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)
AC = os.path.join(os.environ['N64_INST'], 'bin', 'audioconv64')
rng = np.random.default_rng(64)

def mtof(m): return 440.0 * 2 ** ((m - 69) / 12)

NOTE = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
def n(s):
    """'F#4' -> midi"""
    k = NOTE[s[0]]; i = 1
    while i < len(s) and s[i] in '#b': k += 1 if s[i] == '#' else -1; i += 1
    return k + 12 * (int(s[i:]) + 1)

def env(t, a, d, s, r, dur):
    e = np.where(t < a, t / max(a, 1e-4), s + (1 - s) * np.exp(-(t - a) / max(d, 1e-4)))
    rel = np.clip((t - dur) / max(r, 1e-4), 0, 1)
    return e * (1 - rel)

# ---------- instruments: f(freq, dur_s, vel) -> np.array ----------
def epiano(f, dur, v):
    L = dur + 1.2; t = np.arange(int(L * SR)) / SR
    trem = 1 + 0.08 * np.sin(2 * np.pi * 4.2 * t)
    mod = 1.6 * np.exp(-t * 6)                       # bright tine attack that mellows
    x = np.sin(2 * np.pi * f * t + mod * np.sin(2 * np.pi * f * t))
    x += 0.25 * np.sin(2 * np.pi * 2 * f * t) * np.exp(-t * 3)
    return v * 0.32 * x * trem * env(t, 0.004, 0.9, 0.35, 0.35, dur)

def bass(f, dur, v):
    L = dur + 0.3; t = np.arange(int(L * SR)) / SR
    x = np.sin(2 * np.pi * f * t) + 0.3 * np.sin(2 * np.pi * 2 * f * t) + 0.12 * np.sin(2 * np.pi * 3 * f * t)
    x = np.tanh(1.4 * x)
    return v * 0.42 * x * env(t, 0.006, 0.35, 0.55, 0.08, dur)

def vibes(f, dur, v):
    L = dur + 1.6; t = np.arange(int(L * SR)) / SR
    x = np.sin(2 * np.pi * f * t) + 0.18 * np.sin(2 * np.pi * 4 * f * t) * np.exp(-t * 8)
    x *= 1 + 0.25 * np.sin(2 * np.pi * 5.5 * t)
    return v * 0.30 * x * env(t, 0.002, 1.1, 0.0, 0.3, dur)

def pluck(f, dur, v):          # soft square, quick decay, a little vibrato
    L = dur + 0.25; t = np.arange(int(L * SR)) / SR
    ph = 2 * np.pi * f * t + 0.004 * f * np.sin(2 * np.pi * 5.8 * t) * np.clip(t * 3, 0, 1)
    x = np.sign(np.sin(ph)) * 0.6 + 0.4 * np.sin(ph)
    k = np.exp(-t * 5)                                   # brightness falls with time
    x = x * k + np.sin(ph) * (1 - k)
    return v * 0.16 * x * env(t, 0.003, 0.25, 0.45, 0.08, dur)

def marimba(f, dur, v):
    L = 0.9; t = np.arange(int(L * SR)) / SR
    x = np.sin(2 * np.pi * f * t) + 0.35 * np.sin(2 * np.pi * 4 * f * t) * np.exp(-t * 30)
    return v * 0.32 * x * np.exp(-t * 7) * np.clip(t / 0.002, 0, 1)

def pad(f, dur, v):
    L = dur + 2.0; t = np.arange(int(L * SR)) / SR
    x = sum(np.sin(2 * np.pi * f * (1 + d) * t + p) for d, p in ((-0.004, 0), (0.0, 1.3), (0.005, 2.1)))
    x += 0.3 * np.sin(2 * np.pi * 2 * f * t)
    return v * 0.10 * x * env(t, 0.9, 1.0, 0.8, 1.6, dur)

def bell(f, dur, v):
    L = 3.0; t = np.arange(int(L * SR)) / SR
    x = np.sin(2 * np.pi * f * t + 2.2 * np.exp(-t * 2) * np.sin(2 * np.pi * 3.5 * f * t))
    return v * 0.14 * x * np.exp(-t * 1.4) * np.clip(t / 0.003, 0, 1)

def noise_hit(dur, decay, v, hp=True):
    t = np.arange(int(dur * SR)) / SR
    x = rng.standard_normal(len(t))
    if hp: x = np.diff(np.concatenate([[0], x]))
    return v * x * np.exp(-t * decay)

def kick(v):
    t = np.arange(int(0.35 * SR)) / SR
    f = 50 + 70 * np.exp(-t * 30)
    return v * 0.55 * np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 9)

def brush(v): return 0.05 * noise_hit(0.22, 18, v)
def hat(v):   return 0.05 * noise_hit(0.06, 70, v)
def clap(v):
    x = np.zeros(int(0.25 * SR))
    for k in range(3):
        h = noise_hit(0.18, 22, v); o = int(k * 0.011 * SR); x[o:o + len(h)] += h
    return 0.05 * x

# ---------- mixing ----------
class Song:
    def __init__(self, bpm, bars):
        self.spb = 60.0 / bpm
        self.L = int(bars * 4 * self.spb * SR)
        self.buf = np.zeros(self.L + 4 * SR)
    def at(self, beat): return int(beat * self.spb * SR)
    def add(self, beat, x, swing=0.0):
        b = beat + (swing if (beat * 2) % 2 == 1 else 0)
        i = self.at(b); self.buf[i:i + len(x)] += x[:len(self.buf) - i]
    def note(self, inst, beat, dur, m, v=1.0, swing=0.0):
        self.add(beat, inst(mtof(m), dur * self.spb, v), swing)
    def render(self, name, reverb=0.25):
        y = self.buf.copy()
        # small room: a few feedback-free echoes
        for d, g in ((0.031, 0.5), (0.047, 0.4), (0.071, 0.3), (0.113, 0.22), (0.167, 0.15)):
            k = int(d * SR); y[k:] += reverb * g * self.buf[:-k]
        # loop: fold everything past the end back onto the start
        out = y[:self.L].copy(); tail = y[self.L:]; out[:len(tail)] += tail
        out /= max(1e-6, np.abs(out).max()) / 0.85
        pcm = (out * 32767).astype('<i2')
        wav = os.path.join(OUT, name + '.wav')
        import wave
        with wave.open(wav, 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(pcm.tobytes())
        subprocess.run([AC, '--wav-compress', '1', '--wav-loop', 'true', '-o', OUT, wav], check=True,
                       capture_output=True)
        print(name, f'{len(out) / SR:.1f}s', os.path.getsize(os.path.join(OUT, name + '.wav64')), 'bytes')

def chord(s): return [n(x) for x in s.split()]

# ======================= 1. SHOP (Japan Box) =======================
def shop():
    s = Song(92, 16)
    prog = [('G3 B3 D4 F#4', 'G2'), ('F#3 A3 C#4 E4', 'F#2'), ('E3 G3 B3 D4', 'E2'), ('E3 G3 A3 D4', 'A2'),
            ('G3 B3 D4 F#4', 'G2'), ('F#3 A3 C#4 E4', 'F#2'), ('E3 G3 B3 D4', 'E2'), ('D3 F#3 A3 C#4', 'D2')]
    sw = 0.08
    for rep in range(2):
        for i, (c, r) in enumerate(prog):
            b0 = (rep * 8 + i) * 4
            notes = chord(c); root = n(r)
            for k, m in enumerate(notes):                       # rolled chord, then a soft push on 2&
                s.note(epiano, b0 + k * 0.03, 1.6, m, 0.8)
                s.note(epiano, b0 + 2.5 + k * 0.02, 1.2, m, 0.55, sw)
            for bb, (m, d) in enumerate([(root, 1.4), (root + 7, 0.9), (root + 12, 0.9), (root + 7, 0.9)]):
                s.note(bass, b0 + [0, 1.5, 2, 3][bb], d, m, 0.95 if bb == 0 else 0.7, sw)
            for q in range(4):
                s.add(b0 + q, brush(0.8 if q % 2 else 0.5))
                s.add(b0 + q + 0.5 + sw, brush(0.35))
    # vibraphone melody (D major pentatonic, phrase and answer); beats, length, note
    mel = [(0, 1, 'F#5'), (1, .5, 'A5'), (1.5, 1.5, 'B5'), (3.5, .5, 'A5'), (4, 2, 'F#5'), (6.5, .5, 'E5'), (7, 1, 'D5'),
           (8, 1.5, 'E5'), (9.5, .5, 'F#5'), (10, 2, 'B4'), (12.5, .5, 'D5'), (13, 1, 'E5'), (14, 2, 'A4'),
           (16, 1, 'F#5'), (17, .5, 'A5'), (17.5, 1.5, 'D6'), (19.5, .5, 'B5'), (20, 2, 'A5'), (22.5, .5, 'F#5'), (23, 1, 'E5'),
           (24, 1.5, 'F#5'), (25.5, .5, 'E5'), (26, 1, 'D5'), (27, 1, 'B4'), (28, 3.5, 'D5'),
           (33, .5, 'A5'), (33.5, .5, 'B5'), (34, 2, 'D6'), (36.5, .5, 'B5'), (37, 1, 'A5'), (38, 2, 'F#5'),
           (40, 1, 'E5'), (41, 1, 'F#5'), (42, 2, 'A5'), (44.5, .5, 'G5'), (45, 1, 'F#5'), (46, 2, 'E5'),
           (48, 1.5, 'B5'), (49.5, .5, 'A5'), (50, 1, 'F#5'), (51, 1, 'E5'), (52, 2, 'F#5'), (54.5, .5, 'A5'), (55, 1, 'B5'),
           (56, 1, 'A5'), (57, 1, 'F#5'), (58, 1, 'E5'), (59, 1, 'C#5'), (60, 3.5, 'D5')]
    for b, d, m in mel: s.note(vibes, b, d, n(m), 0.9, sw)
    s.render('shop', 0.3)

# ======================= 2. STUDIO (Paint / Pikachu) =======================
def studio():
    s = Song(124, 16)
    prog = [('C4 E4 G4', 'C2'), ('A3 C4 E4', 'A1'), ('F3 A3 C4', 'F1'), ('G3 B3 D4', 'G1'),
            ('C4 E4 G4', 'C2'), ('A3 C4 E4', 'A1'), ('F3 A3 C4 E4', 'F1'), ('G3 B3 D4 F4', 'G1')]
    for rep in range(2):
        for i, (c, r) in enumerate(prog):
            b0 = (rep * 8 + i) * 4; root = n(r); notes = chord(c)
            for q, m in enumerate([root, root + 12, root + 7, root + 12, root, root + 12, root + 7, root + 10 if i % 4 == 3 else root + 12]):
                s.note(bass, b0 + q * 0.5, 0.4, m, 0.8 if q % 2 == 0 else 0.55)
            for q in (0.5, 1.5, 2.5, 3.5):
                for m in notes: s.note(marimba, b0 + q, 0.4, m + 12, 0.35)
            s.add(b0, kick(0.9)); s.add(b0 + 2, kick(0.8))
            s.add(b0 + 1, clap(0.9)); s.add(b0 + 3, clap(0.9))
            for q in range(8): s.add(b0 + q * 0.5, hat(0.9 if q % 2 else 0.5))
    mel = [(0, .5, 'E5'), (.5, .5, 'G5'), (1, 1, 'C6'), (2, .5, 'B5'), (2.5, .5, 'G5'), (3, 1, 'E5'),
           (4, .5, 'C5'), (4.5, .5, 'E5'), (5, 1, 'A5'), (6, 1, 'G5'), (7, 1, 'E5'),
           (8, .5, 'F5'), (8.5, .5, 'A5'), (9, 1, 'C6'), (10, .5, 'A5'), (10.5, .5, 'F5'), (11, 1, 'A5'),
           (12, 1, 'G5'), (13, .5, 'F5'), (13.5, .5, 'E5'), (14, 1, 'D5'), (15, 1, 'G4'),
           (16, .5, 'E5'), (16.5, .5, 'G5'), (17, 1, 'C6'), (18, .5, 'D6'), (18.5, .5, 'C6'), (19, 1, 'G5'),
           (20, .5, 'A5'), (20.5, .5, 'C6'), (21, 1, 'E6'), (22, 1, 'D6'), (23, 1, 'C6'),
           (24, .5, 'A5'), (24.5, .5, 'C6'), (25, .5, 'A5'), (25.5, .5, 'F5'), (26, 1, 'E5'), (27, 1, 'A5'),
           (28, 1, 'G5'), (29, 1, 'B5'), (30, 1.5, 'D6'), (31.5, .5, 'B5')]
    for b, d, m in mel:
        s.note(pluck, b, d, n(m), 0.9)
        s.note(pluck, b + 32, d, n(m) + (0 if b < 28 else 0), 0.9)
    s.note(pluck, 62, 2, n('C6'), 0.9)
    s.render('studio', 0.2)

# ======================= 3. NIGHT (Classic / Grape / 64DD) =======================
def night():
    s = Song(70, 12)
    prog = [('A3 C4 E4 G4', 'A1'), ('F3 A3 C4 E4', 'F1'), ('D3 F3 A3 C4', 'D2'), ('E3 G#3 B3 D4', 'E1'),
            ('A3 C4 E4 G4', 'A1'), ('F3 A3 C4 E4', 'F1'), ('G3 B3 D4 F4', 'G1'), ('E3 G#3 B3 E4', 'E1')]
    for i in range(12):
        c, r = prog[i % 8] if i < 8 else prog[[0, 1, 6, 3][i - 8]]
        b0 = i * 4
        for m in chord(c): s.note(pad, b0, 4.0, m, 0.8)
        s.note(bass, b0, 3.6, n(r), 0.6)
    bells = ['E5', 'G5', 'A5', 'C6', 'B5', 'G5', 'E5', 'D5', 'E5', 'A5', 'G5', 'E5']
    for i in range(12):
        s.note(bell, i * 4 + 1, 1, n(bells[i]), 0.8)
        if i % 2: s.note(bell, i * 4 + 2.5, 1, n(bells[i]) - 5, 0.5)
    for i in range(48): s.add(i + 0.5, hat(0.25))
    s.render('night', 0.45)


# ---------- v38: one tune per theme. Shared player: chords, bass figure, drums; the melody is what makes each one ----------
def brass(f, dur, v):
    t = np.arange(int((dur + .2) * SR)) / SR; k = 1 + 2.5 * np.clip(t / .05, 0, 1) * np.exp(-t * 2.5)
    return v * .17 * np.sin(2 * np.pi * f * t + k * np.sin(2 * np.pi * f * t)) * env(t, .02, .5, .7, .12, dur)
def glass(f, dur, v):
    t = np.arange(int(2.4 * SR)) / SR
    return v * .13 * (np.sin(2 * np.pi * f * t) + .4 * np.sin(2 * np.pi * 2.76 * f * t) * np.exp(-t * 5) + .2 * np.sin(2 * np.pi * 5.4 * f * t) * np.exp(-t * 11)) * np.exp(-t * 2.1) * np.clip(t / .002, 0, 1)
def acid(f, dur, v):
    t = np.arange(int((dur + .1) * SR)) / SR; x = sum(np.sin(2 * np.pi * f * h * t) / h * np.exp(-t * h * 2.2) for h in range(1, 9))
    return v * .22 * x * env(t, .004, .2, .6, .05, dur)
def snare(v):
    t = np.arange(int(.2 * SR)) / SR
    return .10 * noise_hit(.2, 24, v) + v * .18 * np.sin(2 * np.pi * 185 * t) * np.exp(-t * 26)
def shaker(v): return .035 * noise_hit(.09, 40, v)
def mel(s, inst, txt, v=.9, off=0, tr=0, sw=0):
    """'E5:1 -:.5 G5:.5' : note:beats, '-' rests"""
    b = off
    for w in txt.split():
        k, d = w.split(':'); d = float(d)
        if k != '-': s.note(inst, b, d * .92, n(k) + tr, v, sw)
        b += d
    return b

def sunny():                                                    # Pikachu: marching-band bounce with whistle-like lead
    s = Song(138, 16); P = [('C4 E4 G4', 'C2'), ('F3 A3 C4', 'F1'), ('C4 E4 G4', 'C2'), ('G3 B3 D4', 'G1'), ('A3 C4 E4', 'A1'), ('F3 A3 C4', 'F1'), ('D4 F4 A4', 'D2'), ('G3 B3 D4', 'G1')]
    for i in range(16):
        c, r = P[i % 8]; b = i * 4; r = n(r)
        for q in (0, 2): s.note(bass, b + q, .7, r + (7 if q else 0), .9); s.add(b + q, kick(.7))
        for q in (1, 3):
            for m in chord(c): s.note(brass, b + q, .25, m, .33)
            s.add(b + q, snare(.45))
        for q in range(4): s.add(b + q + .5, shaker(.8))
        if i % 4 == 3:
            for q in range(4): s.add(b + 3 + q * .25, snare(.3 + .1 * q))
    a = 'G5:.5 E5:.5 G5:1 C6:1.5 B5:.5 A5:.5 F5:.5 A5:1 C6:2 G5:.5 E5:.5 G5:1 E6:1.5 D6:.5 D6:1 B5:1 G5:2 '
    m = 'A5:.5 C6:.5 E6:1 D6:.5 C6:.5 A5:1 C6:.5 A5:.5 F5:1 A5:2 F5:.5 A5:.5 D6:1 C6:.5 A5:.5 F5:1 '
    e = mel(s, pluck, a + m + 'G5:1 A5:1 B5:2 ', 1); mel(s, pluck, a + m + 'B5:1 D6:1 C6:2', 1, e); mel(s, marimba, a, .6, e, 12)
    s.render('sunny', .15)

def ique():                                                     # iQue: light pop on a pentatonic scale
    s = Song(104, 16); P = [('G3 B3 D4', 'G2'), ('E3 G3 B3', 'E2'), ('C4 E4 G4', 'C2'), ('D4 F#4 A4', 'D2')]
    for i in range(16):
        c, r = P[i % 4]; b = i * 4; r = n(r); C = chord(c)
        for q in range(8): s.note(glass, b + q * .5, .4, C[[0, 1, 2, 1][q % 4]] + 12, .42)
        for q, d in ((0, 1.4), (1.5, .45), (2, 1.4), (3.5, .45)): s.note(bass, b + q, d, r + (12 if d < 1 else 0), .75)
        for m in C: s.note(pad, b, 4, m, .5)
        s.add(b, kick(.8)); s.add(b + 2.5, kick(.6)); s.add(b + 1, clap(.8)); s.add(b + 3, clap(.8))
        for q in range(8): s.add(b + q * .5, hat(.7 if q % 2 else .35))
    a = 'D5:1 E5:.5 G5:1.5 A5:1 B5:1.5 A5:.5 G5:1 E5:1 G5:1.5 E5:.5 D5:1 B4:1 A4:3 -:1 '; b = 'D5:1 E5:.5 G5:1.5 A5:1 D6:1.5 B5:.5 A5:1 G5:1 E5:1 G5:1 A5:1 B5:1 G5:3 -:1 '
    e = mel(s, vibes, a + b, .95); c = 'B5:1.5 A5:.5 G5:1 A5:1 B5:1 G5:1 E5:2 C6:1.5 B5:.5 G5:1 E5:1 D5:1 E5:1 A5:2 '; mel(s, epiano, c + b, 1, e)
    s.render('ique', .25)

def grape():                                                    # Grape: slow funk, thick bass
    s = Song(96, 16); P = [('E3 G3 B3 D4', 'E1'), ('A3 C#4 E4 G4', 'A1'), ('E3 G3 B3 D4', 'E1'), ('C4 E4 G4 B4', 'C2')]
    for i in range(16):
        c, r = P[i % 4]; b = i * 4; r = n(r)
        for q, m, d in ((0, 0, .7), (.75, 12, .2), (1.5, 0, .3), (2, 10, .4), (2.75, 12, .2), (3.25, 7, .5)): s.note(acid, b + q, d, r + 12 + m, .8)
        for q in (1.5, 3.75):
            for m in chord(c): s.note(epiano, b + q, .3, m, .55)
        for m in chord(c): s.note(epiano, b, 1.1, m, .5)
        for q in (0, 1.75, 2.5): s.add(b + q, kick(.9))
        s.add(b + 1, snare(.8)); s.add(b + 3, snare(.8))
        for q in range(16): s.add(b + q * .25, hat((.5, .2, .8, .3)[q % 4]))
    a = '-:1 B5:.5 D6:.5 E6:1 D6:.5 B5:.5 A5:1.5 G5:.5 A5:2 -:1 B5:.5 D6:.5 E6:1 G6:.5 E6:.5 D6:1.5 B5:.5 G5:2 '
    e = mel(s, vibes, a, .8); e = mel(s, brass, '-:2 E5:.5 G5:.5 A5:1 B5:2 A5:1 G5:1 E5:3 -:1 G5:1 A5:.5 B5:1.5 D5:1 ', .6, e); e = mel(s, vibes, a, .8, e); mel(s, brass, 'E5:1 G5:1 B5:2 C#6:1 B5:.5 A5:.5 E5:2 G5:1 A5:1 B5:2 E6:3 -:1', .6, e)
    s.render('grape', .3)

def arcade():                                                   # Showcase: big and driving
    s = Song(128, 16); P = [('D4 F4 A4', 'D2'), ('A#3 D4 F4', 'A#1'), ('F3 A3 C4', 'F1'), ('C4 E4 G4', 'C2')]
    for i in range(16):
        c, r = P[(i // 1) % 4]; b = i * 4; r = n(r); C = chord(c)
        for q in range(8): s.note(acid, b + q * .5, .35, r + (12 if q % 2 else 0), .7)
        for q in range(16): s.note(pluck, b + q * .25, .2, C[q % 3] + 12, .26)
        for m in C: s.note(pad, b, 4, m, .7)
        for q in range(4): s.add(b + q, kick(.95)); s.add(b + q + .5, hat(.9))
        s.add(b + 1, clap(1)); s.add(b + 3, clap(1))
    a = 'D5:1.5 F5:.5 A5:2 A#5:1.5 A5:.5 F5:2 C6:1.5 A5:.5 F5:1 A5:1 G5:3 E5:1 '; b = 'D5:1.5 F5:.5 A5:1 D6:1 F6:1.5 E6:.5 D6:2 C6:1.5 D6:.5 C6:1 A5:1 G5:1 A5:1 C6:2 '
    e = mel(s, brass, a, 1); e = mel(s, brass, b, 1, e); e = mel(s, bell, a, .8, e, 12); mel(s, brass, b, 1, e)
    s.render('arcade', .25)

def ice():                                                      # Ice Blue: glassy, unhurried, in seven-note sparkles
    s = Song(84, 12); P = [('E3 G#3 B3 F#4', 'E2'), ('C#3 E3 G#3 D#4', 'C#2'), ('A3 C#4 E4 G#4', 'A1'), ('B3 D#4 F#4 C#5', 'B1')]
    for i in range(12):
        c, r = P[i % 4]; b = i * 4; C = chord(c)
        for m in C: s.note(pad, b, 4, m, .75)
        s.note(bass, b, 3.4, n(r), .55)
        for q in range(8): s.note(glass, b + q * .5, .4, (C + [C[1] + 12, C[2] + 12])[(q * 5 + i) % 6] + 12, .5 if q % 3 == 0 else .3)
        s.add(b + 2, brush(.8)); s.add(b + 3.5, shaker(.6))
    a = 'B5:2 G#5:1 F#5:1 E5:3 -:1 C#6:2 B5:1 G#5:1 F#5:3 -:1 '; e = mel(s, bell, a, .95); e = mel(s, bell, 'G#5:2 B5:1 D#6:1 C#6:3 -:1 E6:2 C#6:1 B5:1 F#5:4 ', .95, e); mel(s, bell, 'E6:3 D#6:1 B5:4 C#6:2 G#5:2 F#5:2 B5:2', .9, e)
    s.render('ice', .45)

def atomic():                                                   # Atomic Purple: little machine, clicks and arpeggios
    s = Song(116, 16); P = [('F#3 A3 C#4 E4', 'F#1'), ('D3 F#3 A3 C#4', 'D2'), ('B3 D4 F#4 A4', 'B1'), ('C#4 E4 G#4 B4', 'C#2')]
    for i in range(16):
        c, r = P[(i // 2) % 4]; b = i * 4; r = n(r); C = chord(c)
        for q in range(16): s.note(acid, b + q * .25, .18, r + 12 + (0, 0, 12, 0, 7, 0, 12, 10)[q % 8], .55 if q % 4 else .8)
        for q in range(8): s.note(marimba, b + q * .5 + .25, .3, C[(q * 3 + i) % 4] + 12, .4)
        s.add(b, kick(.9)); s.add(b + 1.5, kick(.6)); s.add(b + 2, kick(.9)); s.add(b + 1, snare(.5)); s.add(b + 3, snare(.5))
        for q in range(16): s.add(b + q * .25, hat((.25, .6)[q % 2]))
        for m in C: s.note(pad, b, 4, m, .35)
    a = '-:2 C#6:.5 E6:.5 F#6:1 E6:1.5 C#6:.5 A5:2 -:2 A5:.5 C#6:.5 D6:1 C#6:1.5 A5:.5 F#5:2 '; b = '-:2 D6:.5 F#6:.5 A6:1 G#6:1.5 F#6:.5 E6:2 -:1 G#5:1 B5:1 C#6:1 E6:2 C#6:2 '
    e = mel(s, glass, a, 1); e = mel(s, glass, b, 1, e); e = mel(s, pluck, a, .7, e, -12); mel(s, glass, b, 1, e)
    s.render('atomic', .2)

def kiosk():                                                    # Kiosk: shopping-centre swing, a little cheesy on purpose
    s = Song(116, 16); P = [('F3 A3 C4 E4', 'F2'), ('D3 F3 A3 C4', 'D2'), ('G3 A#3 D4 F4', 'G2'), ('C4 E4 G4 A#4', 'C2')]; sw = .14
    for i in range(16):
        c, r = P[i % 4]; b = i * 4; r = n(r)
        for q, m in enumerate((0, 4 if i % 4 in (0, 3) else 3, 7, 9 if i % 4 != 2 else 10)): s.note(bass, b + q, .85, r + m, .8)
        for q in (.5, 2.5):
            for m in chord(c): s.note(epiano, b + q, .35, m, .5, sw)
        for q in range(4): s.add(b + q, brush(.9 if q % 2 else .5)); s.add(b + q + .5 + sw, hat(.6))
        s.add(b, kick(.5)); s.add(b + 2, kick(.45))
    a = 'A5:1 C6:.5 A5:.5 F5:1 E5:1 F5:1.5 D5:.5 A4:2 A#4:1 D5:.5 F5:.5 G5:1 A5:1 G5:2 E5:2 '; b = 'A5:1 C6:.5 D6:.5 C6:1 A5:1 F5:1 A5:.5 G5:.5 F5:2 D5:1 F5:.5 G5:.5 A#5:1 G5:1 E5:1 G5:1 C6:2 '
    e = mel(s, vibes, a, .95, 0, 0, sw); e = mel(s, vibes, b, .95, e, 0, sw); e = mel(s, brass, a, .7, e, 0, sw); mel(s, brass, b.replace('G5:1 E5:1 G5:1 C6:2', 'E5:1 G5:1 F5:3'), .7, e, 0, sw)
    s.render('kiosk', .25)

ALL = [shop, studio, night, sunny, ique, grape, arcade, ice, atomic, kiosk]
for f in ALL:
    if not sys.argv[2:] or f.__name__ in sys.argv[2:]: f()
