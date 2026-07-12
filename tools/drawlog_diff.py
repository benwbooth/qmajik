#!/usr/bin/env python3
"""Draw-event differ: the port's QMAJIK_DRAWLOG stream vs the booted
original's per-key glyph draws.

Original side (needs unicorn python):
    hooks moveto 0x11C6 + the glyph/text draw 0x36F9C over a snapshot,
    one key per run segment; cells from pixel/(20,23)-1+origin
    ([4057:0x114/0x116] at draw time).
Port side:
    QMAJIK_DRAWLOG=1 cargo run --no-default-features -- lockstep-state \
        analysis/oracle/lockstep_state_1234.txt <keys>

Excluded original draws (not glyph placements):
  - HUD/status text (pixels outside the viewport rect)
  - the idle-loop player-cell blink (consecutive duplicate draws)
The move draws (place 0xb478 / vacate 0xbfcb), the FOV reveal draws
(ray walker 0x20357 via the explicit-coords text entry 0x370a5), and the
scroll repaint flood (0x570a margin scroll -> 0x59e6 stored-glyph diff)
are ALL modeled and compared.
"""
import json
import subprocess
import sys

SNAP = sys.argv[1] if len(sys.argv) > 1 else None
KEYS = sys.argv[2] if len(sys.argv) > 2 else 'nnnn'
ORIG_JSON = '/tmp/orig_draw_events.json'

# --- original side: load the capture (produced by draw_events_orig.py) ---
events = json.load(open(ORIG_JSON))
orig = {}
for k in sorted({e['key'] for e in events}):
    evs = [e for e in events if e['key'] == k and e['kind'] == 'glyph']
    seq = []
    for e in evs:
        if e['cell'] is None:
            continue  # HUD text: off-grid pixels
        cx, cy = e['cell']
        if not (0 <= cx < 100 and 0 <= cy < 50):
            continue
        item = (cx, cy, e['glyph'])
        if seq and seq[-1] == item:
            continue  # idle blink duplicates
        seq.append(item)
    # drop leading re-draws of the previous player cell (blink boundary)
    orig[k] = seq

# --- port side ---
import os
env = dict(os.environ, QMAJIK_DRAWLOG='1', CARGO_TERM_COLOR='never')
out = subprocess.run(
    ['cargo', 'run', '--no-default-features', '--quiet', '--',
     'lockstep-state', 'analysis/oracle/lockstep_state_1234.txt', KEYS],
    env=env, capture_output=True, text=True, cwd='.')
port = {}
player_pos = {}
for line in out.stdout.splitlines():
    if line.startswith('draw '):
        _, key, kind, cell, glyph = line.split()
        x, y = cell.split(',')
        port.setdefault(int(key), []).append((int(x), int(y), int(glyph, 16)))
    elif line.startswith('{'):
        st = json.loads(line)
        player_pos[st['turn']] = (st['px'], st['py'])

fails = 0
prev_player_draw = None
for k in sorted(orig):
    o, p = orig[k], port.get(k, [])
    # The input-wait idle loop re-draws the player's cell continuously;
    # boundary blinks attribute to the wrong key. Strip: leading original
    # entries equal to the PREVIOUS key's player draw, and trailing ones
    # equal to THIS key's player draw (keeping its first real occurrence).
    o_trim = list(o)
    while o_trim and prev_player_draw and o_trim[0] == prev_player_draw:
        o_trim.pop(0)
    this_player_draw = next(
        (ev for ev in p if (ev[0], ev[1]) == player_pos.get(k)), None)
    while (o_trim and this_player_draw and o_trim[-1] == this_player_draw
           and o_trim.count(this_player_draw) > 1):
        o_trim.pop()
    # A key with no port draws (blocked move) keeps the previous player
    # draw as the blink signature; the trailing blink is then the ONLY
    # occurrence, so strip it too.
    if this_player_draw is None:
        while o_trim and o_trim[-1] == prev_player_draw:
            o_trim.pop()
    else:
        prev_player_draw = this_player_draw
    matched = min(len(o_trim), len(p))
    prefix_ok = o_trim[:matched] == p[:matched]
    status = 'OK' if (prefix_ok and len(o_trim) == len(p)) else 'MISMATCH'
    if status == 'MISMATCH':
        fails += 1
    print(f'key {k}: orig {len(o_trim)} port {len(p)} -> {status}')
    if status == 'MISMATCH':
        for i in range(max(len(o_trim), len(p))):
            a = o_trim[i] if i < len(o_trim) else None
            b = p[i] if i < len(p) else None
            mark = ' ' if a == b else '!'
            print(f'  {mark} orig={a} port={b}')

print('FAILED' if fails else 'PASS (draw-event stream exact)')
sys.exit(1 if fails else 0)
