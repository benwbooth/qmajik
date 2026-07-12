import sys, json
sys.path.insert(0, 'tools')
from emu_boot import BootedGame
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS

g = BootedGame(keys=[])
blits = []
state = {'pos': (None, None)}
def stack_words(uc, n, skip=2):
    sp = uc.reg_read(UC_X86_REG_SP); ss = uc.reg_read(UC_X86_REG_SS)
    return [g.r16(ss*16+sp+skip*2+2*k) for k in range(n)]
def hook(uc, addr, size, user):
    if addr == 0x11C6:  # graphics-lib moveto(x, y) — far call
        a = stack_words(uc, 2)
        state['pos'] = (a[0], a[1])
    elif addr == 0x36F9C:  # tile primitive (attr, glyph far ptr)
        a = stack_words(uc, 3)
        glyph = g.r8(a[2]*16 + a[1])
        blits.append(('tile', state['pos'][0], state['pos'][1], glyph, a[0]))
    elif addr == 0x385C1:  # sprite masked blit
        a = stack_words(uc, 6)
        blits.append(('sprite', state['pos'][0], state['pos'][1], a))
for a in (0x11C6, 0x36F9C, 0x385C1):
    g.uc.hook_add(UC_HOOK_CODE, hook, begin=a, end=a+1)
for stage in range(40):
    outcome = g.run(400_000_000)
    if g.r16(0x40570+0x120) != 0 and g.r16(0x40570+0x145) != 0:
        break
    if outcome == "idle-at-keyboard":
        g.w16(0x53400, 0x1234); g.w16(0x53402, 0)
        g.keys = ['s']
# run a little more to reach the input wait (the frame paints before the key read)
g.keys = []
g.run(600_000_000)
json.dump(blits, open('/tmp/orig_blits.json','w'))
print('captured', len(blits), 'blits; tiles:', sum(1 for b in blits if b[0]=='tile'), 'sprites:', sum(1 for b in blits if b[0]=='sprite'))
print('sample:', blits[-12:] if blits else 'NONE')
