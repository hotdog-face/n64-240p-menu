#!/usr/bin/env python3
"""Game facts -> sd:/menu/info/games.bin (players, kind, length, accessories, controls, tips).
Usage: make_info.py <favorites.ini> <out file> <gameinfo dir>. Accessory flags come from the menu's own ROM database
(rom_info.c) when it knows the cartridge; hacks and homebrew keep the researched ones."""
import glob, json, os, re, struct, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'src', 'menu')
fav, out, gi = sys.argv[1:4]
GEN = ["Any", "Racing", "Platform", "Adventure", "Action", "Shooter", "Fighting", "Sports", "Puzzle", "Party", "RPG", "Strategy", "Sim", "Tool"]
# named specials: tokens -> art code, in the menu's own order
src = open(R + '/game_special.c').read()
sp = [([t.lower() for t in re.findall(r'"([^"]*)"', a)], c) for a, c in re.findall(r'\.tokens\s*=\s*\{([^}]*)\}.*?\.art_code\s*=\s*"(\w{4})"', src, re.S)]
db = {}
for i, f in re.findall(r'MATCH_ID(?:_REGION(?:_VERSION)?)?\("(\w{3,4})".*?,\s*(FEAT_[A-Z_0-9| ]+?)\)', open(R + '/rom_info.c').read()): db.setdefault(i, f)
ini = dict(l.strip().split(' = ', 1) for l in open(fav) if ' = ' in l)
g = {}
for f in sorted(glob.glob(gi + '/part-a?.json')):
    for x in json.load(open(f)): g[x['file'].strip()] = x
rec, seen, miss, chg = [], set(), [], []
for k in range(400):
    p = ini.get(f'{k}_primary_path')
    if not p: continue
    b = os.path.basename(p); stem = os.path.splitext(b)[0]; code = ini.get(f'{k}_game_code', '')
    s = next((c for t, c in sp if t and all(q in b.lower() for q in t)), None)
    x = g.get(stem) or g.get(stem.strip())
    key = s or code
    if not x or len(key) != 4: miss.append((b, key)); continue
    if key in seen: miss.append((b, key + ' DUPLICATE')); continue
    seen.add(key)
    fl = (1 if x['rumble'] else 0) | {'none': 0, 'better': 2, 'required': 4}[x['expansion']] | (8 if x['cpak'] else 0)
    d = db.get(code) or db.get(code[:3])
    if d and not s:
        n = ('RPAK' in d) * 1 | (4 if 'PAK_REQUIRED' in d else 2 if 'RECOMMENDED' in d or 'ENHANCED' in d and 'EXP_PAK_ENH' in d else 0) | ('CPAK' in d) * 8
        if not n & 6 and 'expansion' not in x['unsure']: n |= fl & 2      # the database misses some high-resolution modes
        if n != fl: chg.append((stem[:34], fl, n)); fl = n
    txt = ('\n'.join(x['controls']) + '\f' + '\n'.join(x['tips'])).encode('ascii')
    assert len(txt) < 2300 and all(len(t) < 158 for t in x['tips'])
    rec.append((key, min(4, max(1, x['players'])), GEN.index(x['genre']), {'quick': 1, 'medium': 2, 'long': 3}[x['time']], fl, txt))
off = 8 + 16 * len(rec); head = struct.pack('>II', 0x4E474931, len(rec)); body = b''
for c, pl, ge, ti, fl, t in rec:
    head += struct.pack('>4s4BIHH', c.encode(), pl, ge, ti, fl, off + len(body), len(t), 0); body += t
os.makedirs(os.path.dirname(out), exist_ok=True); open(out, 'wb').write(head + body)
print(len(rec), 'games', len(head + body), 'bytes'); print('no facts:', miss); print('flags from the ROM database:', len(chg)); [print('  ', *c) for c in chg]
