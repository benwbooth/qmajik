#!/usr/bin/env python3
"""Differential oracle for the kill routine's XP award (`0f48:1a4b` =
0x10ECB): the victim's body experience longword (+0x14/+0x16) adds to the
PLAYER's body longword."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

VIC = 0x62000; VIC_BODY = 0x62800
PLAYER = 0x64000; PLAYER_BODY = 0x64800
STUBS = [
    (0x3625, 0x1249), (0x1bbc, 0x1498), (0x1bbc, 0x14ca),
    (0x074e, 0x030b), (0x074e, 0x061e), (0x3fde, 0x000f), (0x3874, 0x000a),
    (0x3874, 0x01e4), (0x3874, 0x19b3),
    (0x0af5, 0x032c), (0x041d, 0x3114),
    (0x337f, 0x0767), (0x041d, 0x2a22), (0x041d, 0x32ee), (0x041d, 0x3223),
    (0x0d01, 0x05e5), (0x0d01, 0x0eef),
    (0x0d01, 0x000d), (0x0d01, 0x1e0b),
    (0x127b, 0x0076), (0x127b, 0x00cb),
    (0x21b3, 0x00f9), (0x21b3, 0x01cb), (0x21b3, 0x0229),
    (0x2844, 0x0008), (0x0af5, 0x107b), (0x0af5, 0x0a30),
    (0x3874, 0x028c), (0x074e, 0x026e),
]

def run(award, start_xp, victim_flags=0, mastered=False):
    orc = Oracle()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    for b in (VIC, VIC_BODY, PLAYER, PLAYER_BODY):
        orc.zero(b, 0x80)
    orc.w16(VIC + 0x14, VIC_BODY & 0xF); orc.w16(VIC + 0x16, VIC_BODY >> 4)
    orc.w16(PLAYER + 0x14, PLAYER_BODY & 0xF); orc.w16(PLAYER + 0x16, PLAYER_BODY >> 4)
    orc.w16(VIC_BODY + 0x14, award & 0xFFFF); orc.w16(VIC_BODY + 0x16, award >> 16)
    orc.w16(PLAYER_BODY + 0x14, start_xp & 0xFFFF); orc.w16(PLAYER_BODY + 0x16, start_xp >> 16)
    orc.w8(VIC + 0x30, victim_flags)
    if mastered:
        orc.w16(VIC + 0xc, PLAYER & 0xF); orc.w16(VIC + 0xe, PLAYER >> 4)
    orc.w16(0x40570 + 0x135, PLAYER & 0xF); orc.w16(0x40570 + 0x137, PLAYER >> 4)
    orc.w16(0x40570 + 0x143, PLAYER & 0xF); orc.w16(0x40570 + 0x145, PLAYER >> 4)
    orc.w16(0x40570 + 0x13f, 0); orc.w16(0x40570 + 0x141, 0)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    try:
        orc.call_far(0x10ECB, [VIC & 0xF, VIC >> 4], cs=0x0f48)
    except Exception:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        cs = orc.uc.reg_read(UC_X86_REG_CS); ip = orc.uc.reg_read(UC_X86_REG_IP)
        print(f"  exception at flat {cs*16+ip:#x}")
        raise
    return orc.r16(PLAYER_BODY + 0x14) | (orc.r16(PLAYER_BODY + 0x16) << 16)

def main():
    failures = 0
    for award, start in ((100, 0), (1000, 500), (0x12345, 0x10000)):
        got = run(award, start)
        want = (start + award) & 0xFFFFFFFF
        ok = got == want
        print(f"xp award={award} start={start}: player xp={got} want={want} {'OK' if ok else 'MISMATCH'}")
        if not ok: failures += 1
    # a MASTERED victim (its +0xc/+0xe master pointer = the player):
    # `some way to treat your pets!` — the award is forfeited.
    got = run(100, 0, mastered=True)
    ok = got == 0
    print(f"mastered victim: player xp={got} (expect 0 — pet-kill forfeits) {'OK' if ok else 'MISMATCH'}")
    if not ok: failures += 1
    print(f"kill XP award (0f48:1a4b): {'OK' if failures == 0 else f'{failures} MISMATCHES'}")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
