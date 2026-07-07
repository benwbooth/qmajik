"""Probe the melee hit resolver (34f9:00dd = 0x3506D)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ATK, DEF, BA, BD = 0x62000, 0x62400, 0x62800, 0x62c00
def run(roll, atk_power=10, def_power=5):
    orc = Oracle()
    prints=[]
    orc.stub_far(0x074e, 0x030b, lambda o: prints.append("p"))
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append("c"))
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    def one_to_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX as AXR, UC_X86_REG_DX
        o.uc.reg_write(AXR, roll); o.uc.reg_write(UC_X86_REG_DX, 0)
    orc.stub_far(0x074e, 0x0573, one_to_stub)
    for a, b in ((ATK, BA), (DEF, BD)):
        orc.zero(a, 0x100); orc.zero(b, 0x80)
        orc.w16(a+0x14, b & 0xF); orc.w16(a+0x16, b >> 4)
        orc.w16(b+0x10, 30)
    if atk_power:
        CHA = 0x63400
        orc.zero(CHA, 0x40)
        orc.w16(ATK+0x8, CHA & 0xF); orc.w16(ATK+0xa, CHA >> 4)
        orc.w16(CHA+0x8, 0x57); orc.w16(CHA+0xe, 0x408); orc.w16(CHA+0x12, atk_power)
    if def_power:
        CHD = 0x63800
        orc.zero(CHD, 0x40)
        orc.w16(DEF+0x8, CHD & 0xF); orc.w16(DEF+0xa, CHD >> 4)
        orc.w16(CHD+0x8, 0x57); orc.w16(CHD+0xe, 0x41e); orc.w16(CHD+0x12, def_power)
    try:
        orc.call_far(0x3506D, [ATK & 0xF, ATK >> 4, DEF & 0xF, DEF >> 4], cs=0x34f9)
        ax = orc.uc.reg_read(UC_X86_REG_AX)
        return ax, orc.r16(BD+0x10), prints
    except Exception as e:
        return f"crash:{type(e).__name__}", orc.r16(BD+0x10), prints

def threshold(atk, dfn):
    lo, hi = 1, 21
    while lo < hi:
        mid = (lo+hi)//2
        r = run(mid, atk, dfn)
        if isinstance(r[0], int) and r[0] == 1:
            lo = mid+1
        else:
            hi = mid
    return lo  # first missing roll = threshold
# the damage slice (337f:0ea3 = 0x34693): 0x409 damage in, 0x1d protection out
def dmg_run(dmg_score, prot):
    orc = Oracle()
    orc.stub_far(0x074e, 0x030b, lambda o: None)
    orc.stub_far(0x074e, 0x061e, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    for a, b in ((ATK, BA), (DEF, BD)):
        orc.zero(a, 0x100); orc.zero(b, 0x80)
        orc.w16(a+0x14, b & 0xF); orc.w16(a+0x16, b >> 4)
        orc.w16(b+0x10, 100)
    if dmg_score:
        CHA = 0x63400
        orc.zero(CHA, 0x40)
        orc.w16(ATK+0x8, CHA & 0xF); orc.w16(ATK+0xa, CHA >> 4)
        orc.w16(CHA+0x8, 0x57); orc.w16(CHA+0xe, 0x409); orc.w16(CHA+0x12, dmg_score)
    if prot:
        CHD = 0x63800
        orc.zero(CHD, 0x40)
        orc.w16(DEF+0x8, CHD & 0xF); orc.w16(DEF+0xa, CHD >> 4)
        orc.w16(CHD+0x8, 0x1d); orc.w16(CHD+0xe, 0x1d); orc.w16(CHD+0x12, prot)
    try:
        orc.call_far(0x34693, [ATK & 0xF, ATK >> 4, DEF & 0xF, DEF >> 4], cs=0x337f)
        if getattr(dmg_armed, 'poison', 0):
            created = orc.r16(0x67000+0x8)
            return f"dmg {100 - orc.r16(BD+0x10)}, victim-child kind {created:#x}"
        return 100 - orc.r16(BD+0x10)
    except Exception as e:
        return f"crash:{type(e).__name__}"
# the EQUIPPED damage path: an armed attacker through 337f:0ea3
def dmg_armed(dmg_score, prot):
    orc = Oracle()
    orc.stub_far(0x074e, 0x030b, lambda o: None)
    orc.stub_far(0x074e, 0x061e, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.stub_far(0x074e, 0x0573, lambda o: None)
    for a, b in ((ATK, BA), (DEF, BD)):
        orc.zero(a, 0x100); orc.zero(b, 0x80)
        orc.w16(a+0x14, b & 0xF); orc.w16(a+0x16, b >> 4)
        orc.w16(b+0x8, 0x7777)
        orc.w16(b+0x10, 100)
    CHA = 0x63400
    orc.zero(CHA, 0x40)
    orc.w16(ATK+0x8, CHA & 0xF); orc.w16(ATK+0xa, CHA >> 4)
    orc.w16(CHA+0x8, 0x57); orc.w16(CHA+0xe, 0x409); orc.w16(CHA+0x12, dmg_score)
    if prot:
        CHD = 0x63800
        orc.zero(CHD, 0x40)
        orc.w16(DEF+0x8, CHD & 0xF); orc.w16(DEF+0xa, CHD >> 4)
        orc.w16(CHD+0x8, 0x1d); orc.w16(CHD+0xe, 0x1d); orc.w16(CHD+0x12, prot)
    # the equipment block: a weapon in slot 0
    BLOCK, WPN = 0x6a000, 0x6b000
    orc.zero(BLOCK, 0x40); orc.zero(WPN, 0x40)
    orc.w16(ATK+0x1c, BLOCK & 0xF); orc.w16(ATK+0x1e, BLOCK >> 4)
    orc.w16(BLOCK+0, WPN & 0xF); orc.w16(BLOCK+2, WPN >> 4)
    orc.w16(WPN+0x8, 0x30)
    orc.w8(WPN+0x13, 0); orc.w8(WPN+0x12, 0)
    if getattr(dmg_armed, 'wpn_bonus', 0):
        WCH = 0x6b800
        orc.zero(WCH, 0x40)
        orc.w16(WPN+0x14, WCH & 0xF); orc.w16(WPN+0x16, WCH >> 4)
        orc.w16(WCH+0x8, 0x57); orc.w16(WCH+0xe, 0x409)
        orc.w16(WCH+0x12, dmg_armed.wpn_bonus)
    if getattr(dmg_armed, 'poison', 0):
        PCH = 0x6bc00
        orc.zero(PCH, 0x40)
        orc.w16(WPN+0x14, PCH & 0xF); orc.w16(WPN+0x16, PCH >> 4)
        orc.w16(PCH+0x8, 0x4c); orc.w16(PCH+0x12, dmg_armed.poison)
        FREE = 0x67000
        orc.zero(FREE, 0x200)
        for i in range(4):
            rec = FREE + i*0x40
            nxt = FREE + (i+1)*0x40 if i < 3 else 0
            orc.w16(rec+0, nxt % 16 if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
        orc.w16(0x513B0+0x1be, FREE % 16); orc.w16(0x513B0+0x1c0, FREE >> 4)
        dmg_armed.free = FREE
        dmg_armed.orc = orc
    try:
        orc.call_far(0x34693, [ATK & 0xF, ATK >> 4, DEF & 0xF, DEF >> 4], cs=0x337f)
        if getattr(dmg_armed, 'poison', 0):
            kind = orc.r16(0x67000+0x8)
            code = orc.r16(0x67000+0xe)
            mag = orc.r16(0x67000+0x12)
            return f"dmg {100 - orc.r16(BD+0x10)}; victim child kind={kind:#x} code={code:#x} mag={mag}"
        return 100 - orc.r16(BD+0x10)
    except Exception as e:
        return f"crash:{type(e).__name__}"
for ds, pr, wb in ((20, 0, 0), (20, 0, 10)):
    dmg_armed.wpn_bonus = wb
    print(f"armed dmg {ds} prot {pr} weapon +{wb}: {dmg_armed(ds, pr)}")

# the POISONED weapon (kind 0x4c on the +0x14 chain): the victim gains
# the poison child (cb57's semantics)
def dmg_poisoned():
    dmg_armed.wpn_bonus = 0
    dmg_armed.poison = 15
    r = dmg_armed(20, 0)
    dmg_armed.poison = 0
    return r
print(f"poisoned hit: {dmg_poisoned()}")

# extended differential: mixed to-hit/dodge points
for atk, dfn in ((15, 5), (25, 10), (5, 15)):
    t = threshold(atk, dfn)
    model = min(21, max(0, atk if atk else 3) - max(3, dfn if dfn else 3) + 6)
    print(f"atk={atk} def={dfn}: measured {t}, model {model}")

# the adjustment helper 1721:419a = 0x1B3AA: (defender, si) -> adjusted si
def adj(si):
    orc = Oracle()
    orc.stub_far(0x074e, 0x030b, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.zero(DEF, 0x100); orc.zero(BD, 0x80)
    orc.w16(DEF+0x14, BD & 0xF); orc.w16(DEF+0x16, BD >> 4)
    from unicorn.x86_const import UC_X86_REG_AX as AXR
    orc.call_far(0x1B3AA, [DEF & 0xF, DEF >> 4, si], cs=0x1721)
    return orc.uc.reg_read(AXR)
# pin di: prot (0x1d) and absorb (0x40a) children independently
def dmg2(dmg_score, prot, absorb):
    orc = Oracle()
    orc.stub_far(0x074e, 0x030b, lambda o: None)
    orc.stub_far(0x074e, 0x061e, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    for a, b in ((ATK, BA), (DEF, BD)):
        orc.zero(a, 0x100); orc.zero(b, 0x80)
        orc.w16(a+0x14, b & 0xF); orc.w16(a+0x16, b >> 4)
        orc.w16(b+0x10, 100)
    CHA = 0x63400
    orc.zero(CHA, 0x40)
    orc.w16(ATK+0x8, CHA & 0xF); orc.w16(ATK+0xa, CHA >> 4)
    orc.w16(CHA+0x8, 0x57); orc.w16(CHA+0xe, 0x409); orc.w16(CHA+0x12, dmg_score)
    nxt = 0
    if absorb:
        CHB = 0x63c00
        orc.zero(CHB, 0x40)
        orc.w16(CHB+0x8, 0x57); orc.w16(CHB+0xe, 0x40a); orc.w16(CHB+0x12, absorb)
        nxt = CHB
    if prot:
        CHD = 0x63800
        orc.zero(CHD, 0x40)
        orc.w16(CHD+0x8, 0x1d); orc.w16(CHD+0xe, 0x1d); orc.w16(CHD+0x12, prot)
        if nxt:
            orc.w16(CHD+0, nxt & 0xF); orc.w16(CHD+2, nxt >> 4)
        orc.w16(DEF+0x8, CHD & 0xF); orc.w16(DEF+0xa, CHD >> 4)
    elif nxt:
        orc.w16(DEF+0x8, nxt & 0xF); orc.w16(DEF+0xa, nxt >> 4)
    try:
        orc.call_far(0x34693, [ATK & 0xF, ATK >> 4, DEF & 0xF, DEF >> 4], cs=0x337f)
        return 100 - orc.r16(BD+0x10)
    except Exception as e:
        return f"crash:{type(e).__name__}"
for ds, pr, ab in ((20,0,0),(20,10,0),(20,0,10),(20,30,0),(20,0,30),(20,30,30)):
    print(f"dmg {ds} prot {pr} absorb {ab}: damage {dmg2(ds,pr,ab)}")
