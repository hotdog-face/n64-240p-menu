#!/usr/bin/env python3
"""Theme fonts for the N64 menu, all free (SIL Open Font License; licences in src/assets/fonts/themes/):
Bebas Neue (titles), Barlow Condensed (headings, text), M PLUS 1p (the two-letter Japanese band).
Usage: theme_fonts.py <work dir>   writes src/filesystem/Th*.font64"""
import os, subprocess, sys
from fontTools import subset
from fontTools.ttLib import TTFont
R = os.environ.get('MENU_SRC') or os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
os.makedirs(os.path.join(R, 'filesystem'), exist_ok=True)
F = R + '/assets/fonts/themes/'; W = sys.argv[1]; os.makedirs(W, exist_ok=True); N = os.environ.get('N64_INST') or R + '/../n64inst'
LAT = list(range(0x20, 0x7F)); UP = list(range(0x20, 0x61)) + [0xC9]; LAT1 = LAT + list(range(0xA1, 0x100))
#        name       file                             size up    down  characters
FONTS = [('ThDisp', 'BebasNeue-Regular.ttf',         37, .72, .10, UP),
         ('ThDispM', 'BarlowCondensed-Bold.ttf',     22, .78, .18, LAT + [0xC9]),
         ('ThHead', 'BarlowCondensed-Black.ttf',     15, .78, .16, UP),
         ('ThList', 'BarlowCondensed-SemiBold.ttf',  15, .72, .16, LAT1),
         ('ThKana', 'MPLUS1p-Black.ttf',             36, .88, .12, [ord(c) for c in '.ロクヨン'])]
for name, path, size, up, down, chars in FONTS:
    f = TTFont(F + path)
    o = subset.Options(); o.layout_features = ['kern']; o.hinting = False; o.notdef_outline = True; o.drop_tables += ['meta']
    s = subset.Subsetter(o); s.populate(unicodes=chars); s.subset(f)
    em = f['head'].unitsPerEm; h = f['hhea']; h.ascent, h.descent, h.lineGap = int(em * up), -int(em * down), 0
    p = os.path.join(W, name + '.ttf'); f.save(p)
    cs = os.path.join(W, name + '.txt'); open(cs, 'w').write(''.join(chr(c) for c in chars if c in f.getBestCmap()))
    subprocess.run([N + '/bin/mkfont', '--display', '640x240', '--size', str(size), '--charset', cs, '-c', '1', '-o', R + '/filesystem', p],
                   check=True, env=dict(os.environ, N64_INST=N))
    print(name, os.path.getsize(f'{R}/filesystem/{name}.font64'))
