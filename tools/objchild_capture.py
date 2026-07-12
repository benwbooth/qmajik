import sys
sys.path.insert(0, 'tools')
from emu_boot import load_snapshot

S='/tmp/ben/claude-1000/-home-ben-src-qmajik/fd34cb85-0820-4100-8dcc-eab2b7c8cb44/scratchpad'
SIDE='analysis/oracle/lockstep_state_1234.txt'
g = load_snapshot(f'{S}/boot_1234.snap')

text = open(SIDE).read()
if '\nobjchild ' in text:
    print('objchild lines already present; skipping')
    sys.exit(0)

# Walk EVERY cell-reachable registry slot (the actor grid's word0 — the
# same universe as tools/fullstate_capture.py) and emit each +0x14 chain
# child, with the canonical validation (cb <= 0x200, code <= 0x1000,
# blank nodes skipped).
def far(flat):
    return g.r16(flat) + g.r16(flat + 2) * 16

tab = far(0x40AC0 + 0xA)
grid = far(0x40570 + 0x108)
cell_slots = set()
for x in range(100):
    for y in range(50):
        slot = g.r16(grid + x * 0x190 + y * 8)
        if slot:
            cell_slots.add(slot)
lines = []
count = 0
for slot in sorted(cell_slots):
    rec = far(tab + slot * 4)
    if rec == 0:
        continue
    node = far(rec + 0x14)
    hops = 0
    while 0 < node < 0x100000 - 0x20 and hops < 32:
        hops += 1
        kind = g.r16(node + 0x8)
        cb = g.r16(node + 0xA)
        code = g.r16(node + 0xE)
        if cb > 0x200 or code > 0x1000:
            break
        param = g.r16(node + 0x10)
        mag = g.r16(node + 0x12)
        if kind != 0 or cb != 0 or code != 0:
            lines.append(f'objchild {slot},{kind},{cb},{code},{param},{mag}')
            count += 1
        node = far(node)

with open(SIDE, 'a') as f:
    f.write('\n'.join(lines) + '\n')
print(f'appended {count} objchild lines')
for l in lines[:10]:
    print(' ', l)
