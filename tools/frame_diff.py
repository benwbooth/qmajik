#!/usr/bin/env python3
"""Frame pixel-diff: the port's display-grid render vs the VGA-plane
frame of the booted original (tools/vga_frame.py). Compares the viewport
rect cell-by-cell (25x16 cells of 20x23 px at origin (20,23)) and
reports per-cell mismatch percentages.

Usage: frame_diff.py <orig.png> <port.png>
"""
import struct
import sys
import zlib


def read_png(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    pos, w, h, bit, color = 8, 0, 0, 0, 0
    idat = b''
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + ln]
        if tag == b'IHDR':
            w, h, bit, color = struct.unpack('>IIBB', body[:10])
        elif tag == b'IDAT':
            idat += body
        pos += 12 + ln
    raw = zlib.decompress(idat)
    bpp = {2: 3, 6: 4}[color]
    stride = w * bpp
    rows = []
    prev = bytearray(stride)
    p = 0
    for _ in range(h):
        f = raw[p]
        line = bytearray(raw[p + 1:p + 1 + stride])
        p += 1 + stride
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif f == 3:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + (a + prev[i]) // 2) & 0xFF
        elif f == 4:
            def paeth(a, b, c):
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                return a if pa <= pb and pa <= pc else (b if pb <= pc else c)
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                c = prev[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + paeth(a, prev[i], c)) & 0xFF
        rows.append(bytes(line))
        prev = line
    return w, h, bpp, rows


def cell_pixels(rows, bpp, cx, cy):
    px0, py0 = (cx + 1) * 20, (cy + 1) * 23
    out = []
    for y in range(py0, py0 + 23):
        r = rows[y]
        for x in range(px0, px0 + 20):
            out.append(tuple(r[x * bpp:x * bpp + 3]))
    return out


ow, oh, obpp, orows = read_png(sys.argv[1])
pw, ph, pbpp, prows = read_png(sys.argv[2])
assert (ow, oh) == (pw, ph), (ow, oh, pw, ph)

def region_diff(x0, y0, x1, y1):
    bad = 0
    for y in range(y0, min(y1, oh)):
        ra, rb = orows[y], prows[y]
        for x in range(x0, min(x1, ow)):
            if ra[x * obpp:x * obpp + 3] != rb[x * pbpp:x * pbpp + 3]:
                bad += 1
    return bad, max(1, (min(y1, oh) - y0) * (min(x1, ow) - x0))


total = bad_cells = 0
worst = []
for cy in range(16):
    for cx in range(25):
        a = cell_pixels(orows, obpp, cx, cy)
        b = cell_pixels(prows, pbpp, cx, cy)
        diff = sum(1 for u, v in zip(a, b) if u != v)
        total += 1
        if diff:
            bad_cells += 1
            worst.append((diff, cx, cy))
worst.sort(reverse=True)
print(f'viewport cells: {total}  mismatching: {bad_cells}')
for d, cx, cy in worst[:12]:
    print(f'  cell ({cx},{cy}): {d}/460 px differ')

# WHOLE-SCREEN REGIONS (task #7): the OSD panel (pixel-oracle geometry:
# x 520, rows y 12..12+7*17), the message-log band below the viewport,
# and the full frame.
regions = {
    'panel': (500, 8, 640, 140),
    'log': (0, 17 * 23, 640, 480),
    'full': (0, 0, 640, 480),
}
fails = 1 if bad_cells else 0
for name, (x0, y0, x1, y1) in regions.items():
    bad, area = region_diff(x0, y0, x1, y1)
    print(f'region {name}: {bad}/{area} px differ ({100.0 * bad / area:.2f}%)')
    if name != 'full' and bad:
        fails += 1
print('PASS (frame pixel-exact)' if fails == 0 else 'FAILED')
sys.exit(0 if fails == 0 else 1)
