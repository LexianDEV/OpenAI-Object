#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
"""Convert a PNG to the 32x32 8-bit-palette Windows BMP that Fusion expects.

Fusion's New Object window loads EXO_ICON as a BITMAP resource. The SDK ships
32x32x8 (256-colour palette) BMPs, so we match that exactly rather than hoping
the editor tolerates 24/32-bit or a different size.

Pure stdlib: zlib for the IDAT stream, manual unfilter, box-filter downscale,
median-cut-free fixed palette build (the source art is near-monochrome, so an
exact-colour palette with a grey ramp fallback is plenty).
"""
import struct
import sys
import zlib


def read_png(path):
    data = open(path, 'rb').read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit('not a PNG')
    idat = b''
    width = height = depth = color = None
    offset = 8
    while offset < len(data):
        length, = struct.unpack('>I', data[offset:offset + 4])
        kind = data[offset + 4:offset + 8]
        body = data[offset + 8:offset + 8 + length]
        if kind == b'IHDR':
            width, height, depth, color, _, _, interlace = struct.unpack('>IIBBBBB', body)
            if depth != 8 or color not in (2, 6) or interlace:
                raise SystemExit('need non-interlaced 8-bit RGB/RGBA PNG')
        elif kind == b'IDAT':
            idat += body
        elif kind == b'IEND':
            break
        offset += 12 + length
    channels = 4 if color == 6 else 3
    raw = zlib.decompress(idat)
    return width, height, channels, unfilter(raw, width, height, channels)


def unfilter(raw, width, height, channels):
    stride = width * channels
    out = bytearray(stride * height)
    pos = 0
    for y in range(height):
        ftype = raw[pos]
        pos += 1
        line = bytearray(raw[pos:pos + stride])
        pos += stride
        base = y * stride
        prior = out[base - stride:base] if y else bytearray(stride)
        for x in range(stride):
            a = line[x - channels] if x >= channels else 0
            b = prior[x]
            if ftype == 1:
                line[x] = (line[x] + a) & 0xFF
            elif ftype == 2:
                line[x] = (line[x] + b) & 0xFF
            elif ftype == 3:
                line[x] = (line[x] + ((a + b) >> 1)) & 0xFF
            elif ftype == 4:
                c = prior[x - channels] if x >= channels else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pred) & 0xFF
        out[base:base + stride] = line
    return out


def resize_box(pixels, width, height, channels, size):
    """Box-filter downscale, compositing alpha over white."""
    out = []
    for ty in range(size):
        y0, y1 = ty * height // size, max(ty * height // size + 1, (ty + 1) * height // size)
        row = []
        for tx in range(size):
            x0, x1 = tx * width // size, max(tx * width // size + 1, (tx + 1) * width // size)
            r = g = b = n = 0
            for y in range(y0, y1):
                base = y * width * channels
                for x in range(x0, x1):
                    off = base + x * channels
                    alpha = pixels[off + 3] / 255.0 if channels == 4 else 1.0
                    r += pixels[off] * alpha + 255 * (1 - alpha)
                    g += pixels[off + 1] * alpha + 255 * (1 - alpha)
                    b += pixels[off + 2] * alpha + 255 * (1 - alpha)
                    n += 1
            row.append((round(r / n), round(g / n), round(b / n)))
        out.append(row)
    return out


def build_palette(rows):
    seen = []
    index = {}
    for row in rows:
        for px in row:
            if px not in index and len(seen) < 256:
                index[px] = len(seen)
                seen.append(px)
    while len(seen) < 256:
        seen.append((0, 0, 0))
    return seen, index


def nearest(pal, px):
    best, bestd = 0, None
    for i, c in enumerate(pal):
        d = (c[0] - px[0]) ** 2 + (c[1] - px[1]) ** 2 + (c[2] - px[2]) ** 2
        if bestd is None or d < bestd:
            best, bestd = i, d
    return best


def write_bmp(path, rows, size):
    palette, index = build_palette(rows)
    stride = (size + 3) & ~3  # BMP rows are 4-byte aligned
    pixels = bytearray()
    for y in range(size - 1, -1, -1):  # BMP is bottom-up
        line = bytearray(stride)
        for x in range(size):
            px = rows[y][x]
            line[x] = index.get(px) if px in index else nearest(palette, px)
        pixels += line
    pal = b''.join(struct.pack('<BBBB', c[2], c[1], c[0], 0) for c in palette)
    header = struct.pack('<IiiHHIIiiII', 40, size, size, 1, 8, 0, len(pixels), 2835, 2835, 256, 0)
    offset = 14 + len(header) + len(pal)
    fileheader = struct.pack('<2sIHHI', b'BM', offset + len(pixels), 0, 0, offset)
    open(path, 'wb').write(fileheader + header + pal + bytes(pixels))


def main():
    src, dst = sys.argv[1], sys.argv[2]
    size = int(sys.argv[3]) if len(sys.argv) > 3 else 32
    width, height, channels, pixels = read_png(src)
    rows = resize_box(pixels, width, height, channels, size)
    write_bmp(dst, rows, size)
    print(f'wrote {dst} ({size}x{size}x8 from {width}x{height})')


if __name__ == '__main__':
    main()
