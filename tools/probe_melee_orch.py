import sys, os
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_CS, UC_X86_REG_IP
ATK, DEF, BA, BD = 0x62000, 0x62400, 0x62800, 0x62c00
SEED=0x53400
def probe(seed, atk_dmg, phys, hp, prot):
    o=Oracle()
    # stub the noisy sub-calls (print/sound/anim), leave effect_score/one_to/hit/damage live
    for seg,off in [(0x074e,0x030b),(0x074e,0x061e),(0x3625,0x1249),(0x1bbc,0x1498),
                    (0x1bbc,0x14ca),(0x3fde,0x000f),(0x3874,0x000a),(0x21b3,0x00f9)]:
        o.stub_far(seg,off,lambda x:None)
    for a,b in ((ATK,BA),(DEF,BD)):
        o.zero(a,0x100); o.zero(b,0x80)
        o.w16(a+0x14,b&0xF); o.w16(a+0x16,b>>4)
    o.w8(BA+0xd,atk_dmg); o.w8(BA+0x6,phys)        # attacker damage/phys
    o.w16(BD+0x10,hp); o.w8(BD+0x1b,prot)          # defender hp/prot
    o.w16(0x40570+0x143,ATK&0xF); o.w16(0x40570+0x145,ATK>>4)  # current actor = attacker
    o.w16(SEED,seed&0xFFFF); o.w16(SEED+2,seed>>16)
    try:
        o.call_far(0x2ADE5,[ATK&0xF,ATK>>4,DEF&0xF,DEF>>4])
        return o.r16(BD+0x10)
    except Exception:
        cs=o.uc.reg_read(UC_X86_REG_CS); ip=o.uc.reg_read(UC_X86_REG_IP)
        return f"exc@{cs*16+ip:#x}"
for seed in (1,77,0x1234):
    print(f"seed={seed}: defender hp {300} -> {probe(seed,30,24,300,20)}")
