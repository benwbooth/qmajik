import sys, json
sys.path.insert(0, 'tools')
from emu_boot import load_snapshot
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS

S='/tmp/ben/claude-1000/-home-ben-src-qmajik/fd34cb85-0820-4100-8dcc-eab2b7c8cb44/scratchpad'
g = load_snapshot(f'{S}/boot_1234.snap')
events = []
state = {'pos': (None, None), 'key': 0}

CELL_W, CELL_H = 20, 23
DS = 0x40570

def cell_of(px, py):
    ox = g.r16(DS + 0x114); oy = g.r16(DS + 0x116)
    if px is None or px % CELL_W or py % CELL_H:
        return None
    cx = px // CELL_W - 1 + ox
    cy = py // CELL_H - 1 + oy
    return (cx, cy)

def stack_words(uc, n, skip=2):
    sp = uc.reg_read(UC_X86_REG_SP); ss = uc.reg_read(UC_X86_REG_SS)
    return [g.r16(ss*16+sp+skip*2+2*k) for k in range(n)]

def hook(uc, addr, size, user):
    if addr == 0x11C6:
        a = stack_words(uc, 2)
        state['pos'] = (a[0], a[1])
    elif addr == 0x36F9C:  # glyph/text draw (color, ptr off, ptr seg)
        a = stack_words(uc, 3)
        glyph = g.r8(a[2]*16 + a[1])
        cell = cell_of(*state['pos'])
        events.append({'key': state['key'], 'kind': 'glyph',
                       'pos': state['pos'], 'cell': cell,
                       'glyph': glyph, 'color': a[0]})
    elif addr == 0x370A5:  # second text entry (color, px, py, ptr off, seg)
        a = stack_words(uc, 5)
        glyph = g.r8(a[4]*16 + a[3])
        cell = cell_of(a[1], a[2])
        events.append({'key': state['key'], 'kind': 'glyph',
                       'pos': (a[1], a[2]), 'cell': cell,
                       'glyph': glyph, 'color': a[0]})
    elif addr == 0x385C1:
        a = stack_words(uc, 6)
        events.append({'key': state['key'], 'kind': 'sprite',
                       'pos': state['pos'], 'args': a})

for a in (0x11C6, 0x36F9C, 0x370A5, 0x385C1):
    g.uc.hook_add(UC_HOOK_CODE, hook, begin=a, end=a+1)

# snapshot state is at the in-game input wait; feed one key at a time
KEYS = ['pgdn','pgdn','pgdn','pgdn','left','left','up','up']
for k, key in enumerate(KEYS, 1):
    state['key'] = k
    g.keys = [key]
    g.run(400_000_000)

json.dump(events, open('/tmp/orig_draw_events.json','w'), indent=1)
print('events:', len(events))
for e in events:
    print(e)
