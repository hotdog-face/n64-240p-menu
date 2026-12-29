#!/usr/bin/env python3
"""Apply a BPS patch (beat format) and verify all three CRC32s it carries.
Usage: bps_apply.py <source rom> <patch.bps> <output>
The source must be big-endian .z64 (most N64 patches expect that); refuses on any CRC mismatch."""
import sys, zlib

def apply(src, patch):
    if patch[:4] != b'BPS1': raise ValueError('not a BPS patch')
    if zlib.crc32(patch[:-4]) != int.from_bytes(patch[-4:], 'little'): raise ValueError('patch CRC mismatch (corrupt download)')
    if zlib.crc32(src) != int.from_bytes(patch[-12:-8], 'little'): raise ValueError('source CRC mismatch (wrong base ROM)')
    p = 4; end = len(patch) - 12
    def num():
        nonlocal p
        data, shift = 0, 1
        while True:
            x = patch[p]; p += 1
            data += (x & 0x7f) * shift
            if x & 0x80: return data
            shift <<= 7; data += shift
    ssize, tsize, msize = num(), num(), num()
    if ssize != len(src): raise ValueError('source size mismatch')
    p += msize
    out = bytearray(tsize); o = 0; srel = trel = 0
    while p < end:
        d = num(); cmd, ln = d & 3, (d >> 2) + 1
        if cmd == 0:   out[o:o + ln] = src[o:o + ln]; o += ln
        elif cmd == 1: out[o:o + ln] = patch[p:p + ln]; p += ln; o += ln
        else:
            off = num(); off = -(off >> 1) if off & 1 else off >> 1
            if cmd == 2:
                srel += off; out[o:o + ln] = src[srel:srel + ln]; srel += ln; o += ln
            else:
                trel += off
                for _ in range(ln): out[o] = out[trel]; o += 1; trel += 1   # may overlap: byte by byte
    if o != tsize: raise ValueError('output size mismatch')
    if zlib.crc32(out) != int.from_bytes(patch[-8:-4], 'little'): raise ValueError('target CRC mismatch')
    return bytes(out)

if __name__ == '__main__':
    src = open(sys.argv[1], 'rb').read()
    if src[:4] == bytes.fromhex('37804012'): src = bytes(b for i in range(0, len(src), 2) for b in (src[i + 1], src[i]))   # v64 -> z64
    out = apply(src, open(sys.argv[2], 'rb').read())
    open(sys.argv[3], 'wb').write(out)
    print('ok', len(out), sys.argv[3])
