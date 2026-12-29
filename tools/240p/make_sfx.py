#!/usr/bin/env python3
"""Original menu sounds, one little set per theme: move, choose, back, change. Plus the launch sound that follows the box animation.
Usage: make_sfx.py <work dir>  -> src/filesystem/t<theme><m|o|b|s>.wav64 and la.wav64"""
import os, subprocess, sys, wave
import numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); FS = os.path.abspath(R + '/../filesystem'); AC = os.path.join(os.environ['N64_INST'], 'bin', 'audioconv64'); W = sys.argv[1]; os.makedirs(W, exist_ok=True); os.makedirs(FS, exist_ok=True)
SR = 22050; rng = np.random.default_rng(7)
def T(d): return np.arange(int(d * SR)) / SR
def tone(f, d, k, fm=0, ra=2, sweep=0): t = T(d); ph = 2 * np.pi * (f * t + sweep * t * t / 2); return np.sin(ph + fm * np.exp(-t * k) * np.sin(ra * ph)) * np.exp(-t * k) * np.clip(t / .002, 0, 1)
def sq(f, d, k): t = T(d); return (.6 * np.sign(np.sin(2 * np.pi * f * t)) + .4 * np.sin(2 * np.pi * f * t)) * np.exp(-t * k) * np.clip(t / .001, 0, 1)
def ns(d, k, lp=1): t = T(d); x = rng.standard_normal(len(t)); x = np.convolve(x, np.ones(lp) / lp, 'same') * lp ** .5; return x * np.exp(-t * k) * np.clip(t / .001, 0, 1)
def mix(*p):
    n = max(int(o * SR) + len(x) for o, _, x in p); y = np.zeros(n)
    for o, v, x in p: i = int(o * SR); y[i:i + len(x)] += v * x
    return y
def out(name, y, peak):
    y = y / np.abs(y).max() * peak; f = int(.006 * SR); y[-f:] *= np.linspace(1, 0, f)
    with wave.open(f'{W}/{name}.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y * 32767).astype('<i2').tobytes())
    subprocess.run([AC, '--wav-compress', '1', '-o', FS, f'{W}/{name}.wav'], check=True, stdout=subprocess.DEVNULL)
S = {
 0: (sq(880, .05, 60), mix((0, 1, sq(660, .08, 30)), (.06, 1, sq(990, .14, 22))), mix((0, 1, sq(660, .07, 30)), (.05, 1, sq(440, .12, 24))), mix((0, 1, ns(.05, 60)), (.04, .6, sq(1320, .06, 50)))),       # Paint: stamp and blip
 1: (tone(1200, .06, 45, 1.5, 3), mix((0, 1, tone(900, .1, 16, 2, 2, 5200)), (.07, .4, ns(.12, 30))), tone(1100, .12, 18, 1, 2, -4200), mix(*[(k * .025, .8, tone(1400 + 260 * k, .05, 50, 2, 3)) for k in range(3)])),   # Pikachu: little sparks
 2: (tone(1050, .06, 55, .8, 4), mix((0, 1, tone(784, .3, 12, .6, 4)), (.08, 1, tone(1175, .4, 10, .6, 4))), mix((0, 1, tone(1175, .2, 16, .6, 4)), (.07, 1, tone(784, .25, 14, .6, 4))), tone(1568, .18, 20, .6, 4)),    # Japan: glockenspiel
 3: (tone(330, .08, 38, .5), mix((0, 1, tone(262, .4, 9, 1)), (0, .7, tone(392, .4, 9, 1)), (.05, .5, tone(523, .4, 8, 1))), tone(247, .22, 14, .8), tone(494, .16, 18, .5)),                                      # Classic: soft and low
 4: (tone(1319, .05, 50, .4), mix((0, 1, tone(1047, .12, 20, .4)), (.05, 1, tone(1319, .12, 20, .4)), (.1, 1, tone(1568, .25, 13, .4))), mix((0, 1, tone(1319, .1, 22, .4)), (.05, 1, tone(1047, .2, 15, .4))), tone(1760, .12, 25, .4)),   # iQue: bright clicks
 5: (tone(300, .1, 26, .3, 1, 2600), mix((0, 1, tone(260, .16, 14, .4, 1, 2600)), (.09, .9, tone(420, .2, 12, .4, 1, 3000))), tone(520, .16, 15, .4, 1, -2300), mix((0, 1, tone(500, .08, 28, .2, 1, 5200)), (.05, .8, tone(700, .1, 26, .2, 1, 5200)))),   # Grape: bubbles
 6: (mix((0, 1, ns(.04, 90, 2)), (0, .6, tone(180, .07, 45))), mix((0, 1, tone(147, .4, 9, 2.5)), (0, .6, tone(220, .4, 9, 2.5)), (0, .5, ns(.1, 40))), mix((0, 1, tone(196, .2, 16, 2)), (.0, .4, ns(.06, 50))), mix((0, 1, tone(294, .18, 16, 2)), (0, .4, ns(.05, 60)))),  # Showcase: punchy
 8: (tone(2093, .12, 32, .5, 2.76), mix(*[(k * .045, 1, tone(f, .4, 10, .5, 2.76)) for k, f in enumerate((1319, 1661, 1976))]), mix(*[(k * .05, 1, tone(f, .3, 13, .5, 2.76)) for k, f in enumerate((1661, 1319))]), tone(2637, .22, 18, .5, 2.76)),    # Ice Blue: glass
 9: (mix((0, 1, sq(1480, .02, 80)), (.025, .8, sq(2217, .02, 80))), mix(*[(k * .03, 1, sq(f, .035, 40)) for k, f in enumerate((740, 1109, 1480, 2217))]), mix(*[(k * .03, 1, sq(f, .035, 40)) for k, f in enumerate((1480, 1109, 740))]), mix((0, 1, sq(1109, .03, 50)), (.04, 1, sq(1865, .05, 40)))),   # Atomic: data
 10: (mix((0, 1, ns(.09, 26, 2)), (0, .5, tone(90, .06, 40))), mix((0, 1, tone(120, .06, 50, 2)), (.03, .7, ns(.07, 40)), (.08, .8, tone(1175, .3, 11, .5))), mix((0, 1, tone(110, .06, 50, 2)), (.02, .6, ns(.12, 25, 3))), mix((0, 1, ns(.03, 90)), (.01, .8, tone(240, .05, 60, 1)))),   # Kiosk: channel knob, snow
}
tot = 0
for t, s in S.items():
    for k, y, p in zip('mobs', s, (.38, .6, .5, .5)): out(f't{t}{k}', y, p); tot += os.path.getsize(f'{FS}/t{t}{k}.wav64')
sw = T(.4); swish = np.convolve(rng.standard_normal(len(sw)), np.ones(5) / 5, 'same') * np.sin(np.pi * sw / .4) ** 2
out('la', mix((0, .5, swish), (.24, .9, ns(.1, 38, 3)), (.27, .5, ns(.08, 50, 6)), (.42, .55, swish * np.linspace(.4, 1, len(sw))), (.82, .6, swish[::-1]), (1.29, 1.6, tone(95, .16, 28, 2)), (1.29, 1.1, ns(.05, 80, 2)),
      (1.34, .5, tone(523, .5, 6, .8)), (1.34, .4, tone(784, .5, 6, .8)), (1.40, .5, tone(1047, .6, 5, .8))), .75)
print('sounds', tot + os.path.getsize(FS + '/la.wav64'), 'bytes')
