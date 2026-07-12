#!/usr/bin/env python3
"""Audio event-stream differ: the port's per-selector sound models vs the
REAL sound dispatch (`0x3625:0x1249` = flat 0x37499) called selector by
selector in the booted original under the audio stubs.

Original side (unicorn python — scratchpad audio_selectors.py):
    for sel in 0..=20: load boot snapshot, call_far(0x37499, [sel]),
    record the stub stream -> /tmp/orig_audio_selectors.json with events
    ('sound', hz) / ('nosound', 0) / ('delay', ms) /
    ('noise', center, span, iterations) / ('alt', fa, fb, delay_ms, count).
Port side:
    cargo run --no-default-features -- sound-events
    lines: `sel N <event>` in the same language plus the abstractions
    tone(f,d) = sound+delay+..., tone-run (random freqs, bounded),
    tone-run-scaled (no per-tone delay run), noise-rand-center.

Canonicalization:
  - original ('alt', a, b, d, n) expands to n x [tone a d, tone b d]
    (the two-tone alternator 0x37F2E drives sound/delay pairs).
  - original sound+delay pairs collapse to tone(f, d); bare sound runs
    stay tones with delay None.
  - port `tone-run base span count d`: matches count original tones,
    each freq in [base, base+span], each delay == d.
  - port `tone-run-scaled base span units d`: as above, `units` tones,
    delay d (or none when d == -1).
  - port `noise-rand-center dur span base mod`: matches one original
    ('noise', c, span, dur) with c in [base, base+mod).
  - port `stop-if-input` is invisible to the stubs -> skipped.
"""
import json
import os
import subprocess
import sys

orig_all = json.load(open('/tmp/orig_audio_selectors.json'))

env = dict(os.environ, CARGO_TERM_COLOR='never')
out = subprocess.run(
    ['cargo', 'run', '--no-default-features', '--quiet', '--', 'sound-events'],
    env=env, capture_output=True, text=True, cwd='.')
port_all = {}
for line in out.stdout.splitlines():
    parts = line.split()
    if parts[0] != 'sel':
        continue
    port_all.setdefault(int(parts[1]), []).append(parts[2:])


def canon_orig(events):
    """-> list of ('tone',f,d) / ('noise',c,s,n) / ('delay',d) / ('nosound',)"""
    seq = []
    i = 0
    while i < len(events):
        e = events[i]
        if e[0] == 'sound':
            if i + 1 < len(events) and events[i + 1][0] == 'delay':
                seq.append(('tone', e[1], events[i + 1][1]))
                i += 2
            else:
                seq.append(('tone', e[1], None))
                i += 1
        elif e[0] == 'alt':
            _, a, b, d, n = e
            for _ in range(n):
                seq.append(('tone', a, d))
                seq.append(('tone', b, d))
            i += 1
        elif e[0] == 'noise':
            seq.append(('noise', e[1], e[2], e[3]))
            i += 1
        elif e[0] == 'delay':
            seq.append(('delay', e[1]))
            i += 1
        elif e[0] == 'nosound':
            seq.append(('nosound',))
            i += 1
        else:
            seq.append(tuple(e))
            i += 1
    return seq


def match_selector(orig, port):
    """Consume the canonical original stream against the port model.
    Returns (ok, detail)."""
    o = canon_orig(orig)
    oi = 0
    for p in port:
        kind = p[0]
        if kind == 'stop-if-input':
            continue
        if kind == 'nosound':
            if oi >= len(o) or o[oi] != ('nosound',):
                return False, f'port nosound vs orig {o[oi] if oi < len(o) else "END"} at {oi}'
            oi += 1
        elif kind == 'delay':
            want = ('delay', int(p[1]))
            if oi >= len(o) or o[oi] != want:
                return False, f'port {want} vs orig {o[oi] if oi < len(o) else "END"} at {oi}'
            oi += 1
        elif kind == 'tone':
            f, d = int(p[1]), int(p[2])
            if oi >= len(o) or o[oi][0] != 'tone' or o[oi][1] != f or o[oi][2] != d:
                return False, f'port tone {f},{d} vs orig {o[oi] if oi < len(o) else "END"} at {oi}'
            oi += 1
        elif kind == 'noise':
            want = ('noise', int(p[1]), int(p[2]), int(p[3]))
            if oi >= len(o) or o[oi] != want:
                return False, f'port {want} vs orig {o[oi] if oi < len(o) else "END"} at {oi}'
            oi += 1
        elif kind == 'noise-rand-center':
            dur, span, base, mod = (int(v) for v in p[1:5])
            if oi >= len(o) or o[oi][0] != 'noise':
                return False, f'port noise-rand vs orig {o[oi] if oi < len(o) else "END"} at {oi}'
            _, c, s, n = o[oi]
            if not (base <= c < base + mod and s == span and n == dur):
                return False, f'port noise-rand base {base}+{mod} span {span} dur {dur} vs orig noise {c},{s},{n} at {oi}'
            oi += 1
        elif kind in ('tone-run', 'tone-run-scaled'):
            base, span, count = int(p[1]), int(p[2]), int(p[3])
            d = int(p[4])
            for k in range(count):
                if oi >= len(o) or o[oi][0] != 'tone':
                    return False, f'{kind} tone {k}/{count}: orig {o[oi] if oi < len(o) else "END"} at {oi}'
                _, f, od = o[oi]
                want_d = None if d == -1 else d
                if not (base <= f <= base + span) or od != want_d:
                    return False, f'{kind} tone {k}/{count}: f {f} not in [{base},{base + span}] or delay {od} != {want_d} at {oi}'
                oi += 1
        else:
            return False, f'unknown port event {p}'
    if oi != len(o):
        return False, f'original has {len(o) - oi} unconsumed events from {oi}: {o[oi:oi + 4]}'
    return True, ''


fails = 0
for sel in range(21):
    orig = [tuple(e) for e in orig_all[str(sel)]['events']]
    port = port_all.get(sel, [])
    ok, detail = match_selector(orig, port)
    print(f'sel {sel:2}: {"OK" if ok else "MISMATCH  " + detail}')
    fails += 0 if ok else 1

print('FAILED' if fails else 'PASS (all 21 sound selectors event-exact)')
sys.exit(1 if fails else 0)
