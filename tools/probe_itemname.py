import sys, os
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_CS, UC_X86_REG_IP
ITEM=0x62000
NAMEBUF=0x40ae*16+0x42ea   # 0x44dca - the returned name buffer
def name_of(desc_field, quantity=1, children=None):
    o=Oracle()
    # stub noisy helpers; leave string builder + find_child live
    for seg,off in [(0x3625,0x1249),(0x074e,0x030b),(0x074e,0x061e)]:
        o.stub_far(seg,off,lambda x:None)
    o.zero(ITEM,0x40)
    o.w16(ITEM+0x12, desc_field)
    o.w16(ITEM+0x14, 0); o.w16(ITEM+0x16, 0)   # no child effects
    try:
        o.call_far(0xD5F5,[ITEM&0xF, ITEM>>4], cs=0xd01)
        raw=o.rbytes(NAMEBUF, 40)
        return raw.split(b'\x00',1)[0].decode('latin1','replace')
    except Exception:
        cs=o.uc.reg_read(UC_X86_REG_CS); ip=o.uc.reg_read(UC_X86_REG_IP)
        return f"exc@{cs*16+ip:#x}"
for d in (0, 1, 5, 10, 20, 40):
    print(f"item +0x12={d}: name={name_of(d)!r}")

print("\n=== scanning for real item names ===")
seen=set()
for d in range(0,120):
    nm=name_of(d)
    if nm and nm.strip() and all(32<=ord(c)<127 for c in nm) and nm.strip() not in seen:
        seen.add(nm.strip()); print(f"  +0x12={d}: {nm!r}")
