"""Execution-verify the calendar tick (0x3BC82) against the Rust constants."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570  # seg 4057 flat
def make(log):
    orc = Oracle()
    # capture printed string offsets + effect dispatches
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp = o.uc.reg_read(UC_X86_REG_SP); ss = o.uc.reg_read(UC_X86_REG_SS)
        off = o.r16(ss * 16 + sp + 4)  # arg past the far return
        log.append(("print", off))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x3ac8, 0x13a5, lambda o: log.append(("night_fx",)))
    orc.stub_far(0x3ac8, 0x1191, lambda o: log.append(("moon_fx",)))
    return orc

def run(sub, hour, day, month, year, log=None):
    orc = make(log if log is not None else [])
    for off, val in ((0x62,sub),(0x64,hour),(0x66,day),(0x68,month),(0x6a,year)):
        orc.w16(G+off, val)
    orc.call_far(0x3BC82, [], cs=0x3ac8)
    return tuple(orc.r16(G+off) for off in (0x62,0x64,0x66,0x68,0x6a))

cases = [
    # (start state) -> expected after one tick
    ((0,0,0,0,0),      (1,0,0,0,0)),        # plain sub-tick
    ((0x4b0,0,0,0,0),  (0,1,0,0,0)),        # hour rollover at >0x4b0
    ((0x4b0,0x12,0,0,0),(0,0x13,0,0,0)),    # hour 19 = night
    ((0x4b0,0x18,0,0,0),(0,0,1,0,0)),       # day rollover at hour >24
    ((0x4b0,0x18,0xe,0,0),(0,0,0xf,0,0)),   # day 15 = full moon
    ((0x4b0,0x18,0x1e,0,0),(0,0,0,1,0)),    # month rollover at day >30
    ((0x4b0,0x18,0x1e,0xb,0),(0,0,0,0xc,0)), # month 12 exists (13-month year)
    ((0x4b0,0x18,0x1e,0xc,0),(0,0,0,0,1)),   # year rollover at month >12
]
fails = 0
for start, want in cases:
    got = run(*start)
    ok = got == want
    fails += not ok
    print(f"{start} -> {got} {'OK' if ok else f'WANT {want} MISMATCH'}")
# The message/effect dispatch: which strings print at the boundaries.
events = [
    ((0x4b0,0x12,0,0,0), [("print",0x2bb),("night_fx",)], "night at hour 19"),
    ((0x4b0,0x06,0,0,0), [("print",0x2c7)],               "morning at hour 7"),
    ((0x4b0,0x18,0xe,0,0), [("print",0x2e5),("moon_fx",)], "full moon day 15"),
    # day 31 announces the new moon THEN the month rolls into spring
    ((0x4b0,0x18,0x1e,2,0), [("print",0x2d4),("print",0x313)], "new moon + spring"),
]
for start, want, name in events:
    log = []
    run(*start, log=log)
    ok = log == want
    fails += not ok
    print(f"{name}: {log} {'OK' if ok else f'WANT {want} MISMATCH'}")
print("CALENDAR TICK:", "ALL MATCH" if fails == 0 else f"{fails} MISMATCH(ES)")
