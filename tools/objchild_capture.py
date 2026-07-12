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

# objslot lines carry the slot + record hex; walk each record's +0x14
# child chain in the snapshot and emit the five decoded fields per child.
lines = []
count = 0
for line in text.splitlines():
    if not line.startswith('objslot '):
        continue
    slot = int(line[8:].split(',', 1)[0])
    # slot -> record ptr via the [40ac:0xa] table
    tab = g.r16(0x40AC0 + 0xA) + g.r16(0x40AC0 + 0xC) * 16
    rec = g.r16(tab + slot * 4) + g.r16(tab + slot * 4 + 2) * 16
    if rec == 0:
        continue
    node = g.r16(rec + 0x14) + g.r16(rec + 0x16) * 16
    hops = 0
    while 0 < node < 0x100000 - 0x20 and hops < 32:
        hops += 1
        kind = g.r16(node + 0x8)
        cb = g.r16(node + 0xA)
        code = g.r16(node + 0xE)
        param = g.r16(node + 0x10)
        mag = g.r16(node + 0x12)
        lines.append(f'objchild {slot},{kind},{cb},{code},{param},{mag}')
        count += 1
        node = g.r16(node) + g.r16(node + 2) * 16

with open(SIDE, 'a') as f:
    f.write('\n'.join(lines) + '\n')
print(f'appended {count} objchild lines')
for l in lines[:10]:
    print(' ', l)
