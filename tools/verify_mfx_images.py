#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Verify the built MFX exposes BOTH editor bitmaps Fusion needs.

EXO_ICON  (400) -> icon in the New Object / object-selection window
EXO_IMAGE (401) -> image drawn for an object INSTANCE in the frame editor

If EXO_IMAGE is missing, a placed object renders as an empty rectangle even
though the New Object icon looks fine.
"""
import struct
import sys

RT_BITMAP = 2
NEEDED = {400: 'EXO_ICON', 401: 'EXO_IMAGE'}


def main(path):
    d = open(path, 'rb').read()
    pe = struct.unpack('<I', d[0x3c:0x40])[0]
    nsec = struct.unpack('<H', d[pe + 6:pe + 8])[0]
    optsize = struct.unpack('<H', d[pe + 20:pe + 22])[0]
    rva, _ = struct.unpack('<II', d[pe + 24 + 112:pe + 24 + 120])
    secs = pe + 24 + optsize
    def to_off(r):
        for i in range(nsec):
            s = secs + 40 * i
            vs, va, _, praw = struct.unpack('<IIII', d[s + 8:s + 24])
            if va <= r < va + vs:
                return r - va + praw
        raise SystemExit('rva %#x not mapped' % r)
    base = to_off(rva)
    def entries(off):
        nn, ni = struct.unpack('<HH', d[off + 12:off + 16])
        out = []
        for j in range(nn + ni):
            e = off + 16 + 8 * j
            out.append(struct.unpack('<II', d[e:e + 8]))
        return out
    found = set()
    for nid, offs in entries(base):
        if not (offs & 0x80000000) or nid != RT_BITMAP:
            continue
        for name, noff in entries(base + (offs & 0x7FFFFFFF)):
            if name in NEEDED:
                found.add(name)
    missing = [v for k, v in NEEDED.items() if k not in found]
    for k, v in NEEDED.items():
        print('  %-4s %-10s %s' % (k, v, 'OK' if k in found else 'MISSING'))
    if missing:
        raise SystemExit('FAIL: missing bitmap resources: %s' % ', '.join(missing))
    print('PASS: EXO_ICON and EXO_IMAGE bitmaps present')


if __name__ == '__main__':
    main(sys.argv[1])
