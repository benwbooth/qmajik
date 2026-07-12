#!/usr/bin/env python3
"""VGA planar frame capture — the pixel oracle's original side.

The BGI EGAVGA driver draws mode 0x12 (640x480x16) through write mode 2
with the bit mask and CPU-read latches (empirically: GFX reg 5 = 2 for
every draw; reg 8 = per-pixel masks; word OUTs carry index|data<<8).
Unicorn maps VRAM as plain RAM, which loses planar state — this models
the four planes in python:

  - OUT 0x3C4/0x3CE (byte or word) tracks map mask / bit mask / mode /
    read map select.
  - A read of A000:o loads the latches from planes[*][o] and pre-writes
    the RAM byte with planes[read_map][o] so the CPU sees plane data.
  - A write of A000:o in mode 2 sets, per map-mask plane, masked bits
    from the color's plane bit and keeps latch bits elsewhere; mode 0
    (set/reset disabled, rotate 0) writes the CPU byte through the mask.

Usage: <unicorn python> tools/vga_frame.py <snapshot> <out.png> [keys...]
Feeds the keys, then forces the full-window repaint 0x41d:0x1816
(new origin, force=1) and composes the planes into a PNG.
"""
import sys
sys.path.insert(0, 'tools')
from emu_boot import load_snapshot
from unicorn import UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ

SNAP = sys.argv[1]
OUT = sys.argv[2]
KEYS = sys.argv[3:] if len(sys.argv) > 3 else []

WIDTH, HEIGHT = 640, 480
STRIDE = WIDTH // 8
PLANE_BYTES = STRIDE * HEIGHT

g = load_snapshot(SNAP)
planes = [bytearray(PLANE_BYTES) for _ in range(4)]
latch = [0, 0, 0, 0]
vga = {'seq_idx': 0, 'gfx_idx': 0, 'map_mask': 0xF, 'bit_mask': 0xFF,
       'mode': 0, 'read_map': 0, 'setreset': 0, 'enable_sr': 0}


def out_port(port, value, size):
    if size == 2:
        # word OUT: low byte = index, high byte = data
        out_port(port, value & 0xFF, 1)
        out_port(port + 1, (value >> 8) & 0xFF, 1)
        return
    v = value & 0xFF
    if port == 0x3C4:
        vga['seq_idx'] = v
    elif port == 0x3C5:
        if vga['seq_idx'] == 2:
            vga['map_mask'] = v & 0xF
    elif port == 0x3CE:
        vga['gfx_idx'] = v
    elif port == 0x3CF:
        i = vga['gfx_idx']
        if i == 0:
            vga['setreset'] = v & 0xF
        elif i == 1:
            vga['enable_sr'] = v & 0xF
        elif i == 4:
            vga['read_map'] = v & 3
        elif i == 5:
            vga['mode'] = v & 3
        elif i == 8:
            vga['bit_mask'] = v


# route emu_boot's existing port hook into the model
orig_on_out = g._on_out
def on_out(uc, port, size, value, user_data=None):
    if 0x3C4 <= port <= 0x3CF:
        out_port(port, value, size)
    return orig_on_out(uc, port, size, value) if user_data is None else None
# emu_boot's _on_out signature: (self-bound) (uc, port, size, value)
def hook_out(uc, port, size, value):
    if 0x3C4 <= port <= 0x3CF:
        out_port(port, value, size)
    return orig_on_out(uc, port, size, value)
g._on_out = hook_out
# rebind the instruction hook: emu_boot registered the bound method already;
# monkey-patching the attribute is not enough, so add our own hook too.
from unicorn import UC_HOOK_INSN
from unicorn.x86_const import UC_X86_INS_OUT
def insn_out(uc, port, size, value, user=None):
    if 0x3C4 <= port <= 0x3CF:
        out_port(port, value, size)
g.uc.hook_add(UC_HOOK_INSN, insn_out, None, 1, 0, UC_X86_INS_OUT)


def hook_read(uc, access, addr, size, value, user):
    o = addr - 0xA0000
    if 0 <= o < PLANE_BYTES:
        for p in range(4):
            latch[p] = planes[p][o]
        uc.mem_write(addr, bytes([planes[vga['read_map']][o]]))


def hook_write(uc, access, addr, size, value, user):
    for k in range(size):
        o = addr - 0xA0000 + k
        if not (0 <= o < PLANE_BYTES):
            continue
        byte = (value >> (8 * k)) & 0xFF
        bm = vga['bit_mask']
        for p in range(4):
            if not (vga['map_mask'] >> p) & 1:
                continue
            if vga['mode'] == 2:
                data = 0xFF if (byte >> p) & 1 else 0x00
            else:  # mode 0 (set/reset off, rotate 0)
                if (vga['enable_sr'] >> p) & 1:
                    data = 0xFF if (vga['setreset'] >> p) & 1 else 0x00
                else:
                    data = byte
            planes[p][o] = (data & bm) | (latch[p] & ~bm)


g.uc.hook_add(UC_HOOK_MEM_READ, hook_read, begin=0xA0000, end=0xA0000 + PLANE_BYTES - 1)
g.uc.hook_add(UC_HOOK_MEM_WRITE, hook_write, begin=0xA0000, end=0xA0000 + PLANE_BYTES - 1)

for key in KEYS:
    g.keys = [key]
    g.idle_polls = 0
    g.run(400_000_000)

# force the full-window repaint from the display grid: 0x41d:0x1816(ox, oy, 1)
ox = g.r16(0x40570 + 0x114)
oy = g.r16(0x40570 + 0x116)
g.call_far(0x59E6, [ox, oy, 1], cs=0x41D, max_insns=300_000_000)

# force the OSD right panel: the location line (0x38799) + the five-field
# walker (0x3874A) on the player record (task #7 whole-screen oracle).
p_off = g.r16(0x40570 + 0x143)
p_seg = g.r16(0x40570 + 0x145)
g.call_far(0x38799, [p_off, p_seg], cs=0x3874, max_insns=100_000_000)
g.call_far(0x3874A, [p_off, p_seg], cs=0x3874, max_insns=100_000_000)

# compose: EGA 16-color palette (mode 0x12 default)
PAL = [(0,0,0),(0,0,170),(0,170,0),(0,170,170),(170,0,0),(170,0,170),
       (170,85,0),(170,170,170),(85,85,85),(85,85,255),(85,255,85),
       (85,255,255),(255,85,85),(255,85,255),(255,255,85),(255,255,255)]
rows = []
for y in range(HEIGHT):
    row = bytearray()
    for xb in range(STRIDE):
        o = y * STRIDE + xb
        b0, b1, b2, b3 = (planes[p][o] for p in range(4))
        for bit in range(7, -1, -1):
            c = (((b0 >> bit) & 1) | (((b1 >> bit) & 1) << 1)
                 | (((b2 >> bit) & 1) << 2) | (((b3 >> bit) & 1) << 3))
            row += bytes(PAL[c])
    rows.append(bytes(row))

# minimal PNG writer (no deps)
import struct, zlib
def png(path, w, h, rows):
    raw = b''.join(b'\x00' + r for r in rows)
    def chunk(tag, data):
        c = struct.pack('>I', len(data)) + tag + data
        return c + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    hdr = struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)
    open(path, 'wb').write(
        b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', hdr)
        + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))

png(OUT, WIDTH, HEIGHT, rows)
nonzero = sum(1 for p in planes for b in p if b)
print(f'frame written to {OUT}; nonzero plane bytes: {nonzero}')
