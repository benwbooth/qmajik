import sys, os, struct
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX, UC_X86_REG_DX
data=open(os.path.join(os.environ["ROOT"],"analysis/disasm/majik/raw/majik_load.bin"),"rb").read()
BASE=0x4CA50; STRIDE=0x21
ACT, REC = 0x72000, 0x72400
match=mism=noattach=0; details=[]
for idx in range(0,80):
    desc=BASE+idx*STRIDE
    desc_kind=struct.unpack('<H',data[desc+0x15:desc+0x17])[0]
    if desc_kind==0 or desc_kind>0x200: continue   # skip empty/implausible slots
    o=Oracle(); o.zero(ACT,0x40); o.zero(REC,0x40)
    o.w16(ACT+0x8,0); o.w16(ACT+0xa,0)
    o.w16(REC+0x8, idx); o.w16(REC+0xc,0); o.w16(REC+0x12, 7)
    cap=[]
    def cap_attach(oo):
        sp=oo.uc.reg_read(UC_X86_REG_SP); ss=oo.uc.reg_read(UC_X86_REG_SS)
        cap.append(oo.r16(ss*16+sp+8))   # 3rd word = child kind field
        oo.uc.reg_write(UC_X86_REG_AX,0x2000); oo.uc.reg_write(UC_X86_REG_DX,0x7)
    def noop(oo):
        oo.uc.reg_write(UC_X86_REG_AX,0); oo.uc.reg_write(UC_X86_REG_DX,0)
    o.stub_far(0x41d,0x2521, cap_attach)
    for seg,off in ((0x21b3,0x00f9),(0x41d,0x2648),(0x41d,0x26de),(0x74e,0x30b),
                    (0x41d,0xea1),(0xf48,0x5f),(0x41d,0x2a22),(0x21b3,0x1cb),
                    (0x1bbc,0x14ca),(0x1bbc,0x1498)):
        o.stub_far(seg,off,noop)
    try:
        o.call_far(0x2fc35, [ACT&0xF, ACT>>4, REC&0xF, REC>>4], cs=0x2f51)
    except Exception:
        continue
    if not cap: noattach+=1; continue
    if cap[0]==desc_kind: match+=1
    else: mism+=1; details.append((idx,hex(desc_kind),hex(cap[0])))
print(f"cb36 attach sweep: {match} match (kind==desc+0x15), {mism} mismatch, {noattach} no-attach")
if details: print("mismatches (idx, desc_kind, attached):", details[:10])
