import sys, os
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX, UC_X86_REG_DX
ACT, REC = 0x72000, 0x72400
DESC_IDX = 0x66   # courage descriptor
o = Oracle()
o.zero(ACT,0x40); o.zero(REC,0x40)
o.w16(ACT+0x8,0); o.w16(ACT+0xa,0)      # empty child chain
o.w16(REC+0x8, DESC_IDX)                 # record+0x8 = descriptor index
o.w16(REC+0xc, 0)                        # != 0x80
o.w16(REC+0x12, 5)                       # triggering magnitude
cap={}
def cap_attach(name):
    def f(oo):
        sp=oo.uc.reg_read(UC_X86_REG_SP); ss=oo.uc.reg_read(UC_X86_REG_SS)
        cap.setdefault(name,[]).append([oo.r16(ss*16+sp+4+2*i) for i in range(8)])
        oo.uc.reg_write(UC_X86_REG_AX, 0x2000); oo.uc.reg_write(UC_X86_REG_DX, 0x7)
    return f
def noop(oo):
    oo.uc.reg_write(UC_X86_REG_AX,0); oo.uc.reg_write(UC_X86_REG_DX,0)
o.stub_far(0x41d,0x2521, cap_attach("attach_2521"))
o.stub_far(0x21b3,0x00f9, cap_attach("factory_f9"))
for seg,off in ((0x41d,0x2648),(0x41d,0x26de),(0x74e,0x30b),(0x41d,0xea1),
                (0xf48,0x5f),(0x41d,0x2a22),(0x21b3,0x1cb),(0x1bbc,0x14ca),(0x1bbc,0x1498)):
    o.stub_far(seg,off,noop)
try:
    o.call_far(0x2fc35, [ACT&0xF, ACT>>4, REC&0xF, REC>>4], cs=0x2f51)
    print("cb36 ran. captured:")
    for k,v in cap.items():
        for w in v: print(f"  {k}:", [hex(x) for x in w])
    if not cap: print("  (no attach/factory calls captured)")
except Exception as e:
    print("cb36 error:", e, "| captured so far:", {k:[[hex(x) for x in w] for w in v] for k,v in cap.items()})
