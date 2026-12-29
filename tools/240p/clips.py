#!/usr/bin/env python3
"""Recordings -> silent menu clips: <CODE>.m1v (256 wide, 20 fps, full screen) and <CODE>s.m1v (144 wide, 15 fps, plays inside the themes).
Usage: clips.py <out dir> [CODE...]. The pieces are cut from $CLIPS_RAW/<file>.mkv (your own recordings), in seconds."""
import os, subprocess, sys, tempfile
RAW = os.environ.get('CLIPS_RAW', 'recordings/'); VC = os.path.join(os.environ['N64_INST'], 'bin', 'videoconv64')
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'clips_cuts.py')).read())       # CUTS = {code: (file, [(from, to), ...], (small from, to))}
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
def run(*a): subprocess.run(a, check=True, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL)
for code in sys.argv[2:] or CUTS:
    f, cuts, small = CUTS[code]
    with tempfile.TemporaryDirectory() as t:
        only = os.environ.get('ONLY_SMALL')
        for name, segs, w, fps, q in ((code, cuts, 256, 20, 72), (code + 's', small if isinstance(small, list) else [small], 144, 15, 72)):
            if only and w == 256: continue
            if os.environ.get('ONLY_LARGE') and w != 256: continue
            store = 25 if w == 256 else 30      # MPEG-1 has no 15 or 20 fps. Stored as 25 = the menu plays it at 20 (all the V3 can decode at this size); small ones are stored as 30 and played at 15
            fl = ''.join(f'[0:v]trim={a}:{b},setpts=PTS-STARTPTS,fps={fps},crop=iw*0.955:ih*0.955,scale=640:480:flags=lanczos[v{i}];' for i, (a, b) in enumerate(segs))
            fl += ''.join(f'[v{i}]' for i in range(len(segs))) + f'concat=n={len(segs)}:v=1' + f',settb=1/{store},setpts=N[o]'
            run('ffmpeg', '-v', 'error', '-y', '-i', RAW + f + '.mkv', '-filter_complex', fl, '-map', '[o]', '-an', '-r', str(store), '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '10', '-threads', '3', f'{t}/{name}.mkv')
            run(VC, '-w', str(w), '-r', str(store), '-q', str(q), '--no-audio', '--no-progress', '-o', out, f'{t}/{name}.mkv')
            print(name, sum(b - a for a, b in segs), 's', os.path.getsize(f'{out}/{name}.m1v') // 1024, 'KB', flush=True)
