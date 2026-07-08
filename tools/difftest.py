#!/usr/bin/env python3
"""Differential fuzz harness: run each ported function AND the original (in
Unicorn) on identical random inputs and diff return value + side effects.

This is the accuracy oracle for the port campaign. Unlike the older per-function
oracle scripts (which run the original and let a human mirror the result), this
runs the REAL Rust port via the `portrun` binary and compares automatically.

Run under the unicorn nix-shell:
    nix develop -c cargo build --no-default-features --release
    nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' \
        --run 'python3 tools/difftest.py'

Each DESCRIPTOR names an original function and how to: generate a random input,
seed the emulator, call the original, read its outputs — plus the port fn name
and how to build the port's arg vector. The port's result columns must match the
original's read columns exactly.
"""
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle  # noqa: E402
from unicorn.x86_const import (  # noqa: E402
    UC_X86_REG_AX,
    UC_X86_REG_BX,
    UC_X86_REG_DX,
    UC_X86_REG_ES,
    UC_X86_REG_SP,
    UC_X86_REG_SS,
)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT_BIN = os.path.join(ROOT, "target/release/qmajik")
SEED_FLAT = 0x53400  # the RNG seed [5340:0000]

# A small deterministic PRNG for INPUT generation (independent of the game RNG).
class LCG:
    def __init__(self, s):
        self.s = s & 0xFFFFFFFF

    def next(self):
        self.s = (self.s * 1103515245 + 12345) & 0xFFFFFFFF
        return self.s

    def range(self, lo, hi):
        return lo + self.next() % (hi - lo + 1)


def r32(orc, flat):
    return struct.unpack("<I", orc.rbytes(flat, 4))[0]


# ------------------------------------------------------------------ descriptors
# Each descriptor: {
#   name, port_fn,
#   gen(lcg)          -> input dict,
#   port_args(inp)    -> [u64...] passed to the port,
#   run_original(orc, inp) -> [ints...] the original's result columns.
# }
# The port's stdout columns must equal run_original's columns.

def rand_step_gen(lcg):
    return {"seed": lcg.next()}


def rand_step_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x3F00E, [], cs=0x3EFF)
    return [ax & 0xFFFF, r32(orc, SEED_FLAT)]


def one_to_gen(lcg):
    return {"seed": lcg.next(), "limit": lcg.range(1, 0x200)}


def one_to_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x7A53, [inp["limit"]], cs=0x074E)
    return [ax & 0xFFFF, r32(orc, SEED_FLAT)]


# --- attack-speed divisor (34f9:04ea / 0x3547A) ---
# effect_score (2bd6:2296) is stubbed to return the fuzzed combat/phys scores
# (by reading the `code` arg off the stack), isolating the divisor's own
# arithmetic. Actor at 0x62000; loadout block/item at 0x63000/0x63100.
ACT, LB, ITEM = 0x62000, 0x63000, 0x63100
BODY = 0x62800


def divisor_gen(lcg):
    return {
        "combat": lcg.range(1, 50),
        "phys": lcg.range(1, 20),
        "has_item": lcg.range(0, 1),
        "item_weight": lcg.range(0, 40),
    }


def divisor_original(orc, inp):
    orc.reset()
    orc.zero(ACT, 0x40)
    # actor+0x14 = body far ptr (base reads; stubbed effect_score ignores it).
    orc.w16(ACT + 0x14, BODY & 0xF)
    orc.w16(ACT + 0x16, BODY >> 4)
    orc.w16(BODY + 0x8, 0x7777)
    # loadout at actor+0x1c.
    if inp["has_item"]:
        orc.zero(LB, 0x10)
        orc.zero(ITEM, 0x20)
        orc.w16(ACT + 0x1C, LB & 0xF)
        orc.w16(ACT + 0x1E, LB >> 4)
        orc.w16(LB + 0x0, ITEM & 0xF)
        orc.w16(LB + 0x2, ITEM >> 4)
        orc.w8(ITEM + 0xC, inp["item_weight"])
    else:
        orc.w16(ACT + 0x1C, 0)
        orc.w16(ACT + 0x1E, 0)

    def effect_score_stub(o):
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        code = o.r16(ss * 16 + sp + 8)
        val = inp["combat"] if code == 0x41E else inp["phys"]
        from unicorn.x86_const import UC_X86_REG_AX

        o.uc.reg_write(UC_X86_REG_AX, val & 0xFFFF)

    orc.stub_far(0x2BD6, 0x2296, effect_score_stub)
    ax, _dx = orc.call_far(0x3547A, [ACT & 0xF, ACT >> 4], cs=0x34F9)
    return [ax & 0xFFFF]


# --- effect_score child-chain core (2bd6:2296 / 0x2DFF6) ---
# Actor at 0x64000; up to 3 static children (no dynamic callback, null loadout).
ES_ACT = 0x64000
ES_CH = [0x64100, 0x64180, 0x64200]
ES_CODES = [0x41E, 0x406, 0x408, 0x100, 0x200]


def effscore_gen(lcg):
    n = lcg.range(0, 3)
    children = []
    for _ in range(n):
        children.append(
            (ES_CODES[lcg.range(0, len(ES_CODES) - 1)], lcg.range(0, 60) - 20)
        )
    return {
        "base": lcg.range(0, 60) - 20,
        "code": ES_CODES[lcg.range(0, len(ES_CODES) - 1)],
        "children": children,
    }


def effscore_original(orc, inp):
    orc.reset()
    orc.zero(ES_ACT, 0x40)
    orc.w16(ES_ACT + 0x1C, 0)  # null loadout -> skip equipment scan
    orc.w16(ES_ACT + 0x1E, 0)
    children = inp["children"]
    if children:
        # actor+0x8 -> first child; each child +0 = next far ptr.
        orc.w16(ES_ACT + 0x8, ES_CH[0] & 0xF)
        orc.w16(ES_ACT + 0xA, ES_CH[0] >> 4)
        for i, (code, mag) in enumerate(children):
            ch = ES_CH[i]
            orc.zero(ch, 0x20)
            orc.w16(ch + 0xE, code)  # +0xe = code
            orc.w16(ch + 0xA, 0)  # +0xa = 0 -> static magnitude path
            orc.w16(ch + 0x12, mag & 0xFFFF)  # +0x12 = magnitude
            if i + 1 < len(children):
                orc.w16(ch + 0x0, ES_CH[i + 1] & 0xF)
                orc.w16(ch + 0x2, ES_CH[i + 1] >> 4)
            else:
                orc.w16(ch + 0x0, 0)  # chain terminator
                orc.w16(ch + 0x2, 0)
    else:
        orc.w16(ES_ACT + 0x8, 0)
        orc.w16(ES_ACT + 0xA, 0)
    ax, _dx = orc.call_far(
        0x2DFF6,
        [ES_ACT & 0xF, ES_ACT >> 4, inp["code"], inp["base"] & 0xFFFF],
        cs=0x2BD6,
    )
    return [ax & 0xFFFF]


# --- melee hit-attempt threshold (34f9:00dd / 0x3506D) ---
# Returns hit(1)/miss(0) given a roll; the threshold T is recovered by binary
# search on the roll (hit iff roll < T). effect_score/find_child/item-walker/
# visibility/head-pair/one_to all stubbed (see docs/port-campaign.md).
HC_ATK, HC_DEF = 0x66000, 0x66800
HC_ABODY, HC_DBODY, HC_SCRATCH = 0x67000, 0x67800, 0x68000


def hit_run(orc, inp, roll):
    orc.reset()
    for a in (HC_ATK, HC_DEF, HC_ABODY, HC_DBODY, HC_SCRATCH):
        orc.zero(a, 0x40)
    orc.w16(HC_ATK + 0x14, HC_ABODY & 0xF)
    orc.w16(HC_ATK + 0x16, HC_ABODY >> 4)
    orc.w16(HC_DEF + 0x14, HC_DBODY & 0xF)
    orc.w16(HC_DEF + 0x16, HC_DBODY >> 4)

    def eff(o):
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        off = o.r16(ss * 16 + sp + 4)
        seg = o.r16(ss * 16 + sp + 6)
        code = o.r16(ss * 16 + sp + 8)
        actor = seg * 16 + off
        if code == 0x408:
            v = inp["to_hit"]
        elif code == 0x41E:
            v = inp["atk"] if actor == HC_ATK else inp["def"]
        elif code == 0x411:
            v = inp["status"]
        else:
            v = 0
        o.uc.reg_write(UC_X86_REG_AX, v & 0xFFFF)

    def nullptr(o):
        o.uc.reg_write(UC_X86_REG_AX, 0)
        o.uc.reg_write(UC_X86_REG_DX, 0)

    def zero_ax(o):
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def visible(o):
        o.uc.reg_write(UC_X86_REG_AX, 1)

    def headpair(o):
        o.uc.reg_write(UC_X86_REG_ES, HC_SCRATCH >> 4)
        o.uc.reg_write(UC_X86_REG_BX, HC_SCRATCH & 0xF)

    def one_to(o):
        o.uc.reg_write(UC_X86_REG_AX, roll)

    orc.stub_far(0x2BD6, 0x2296, eff)
    orc.stub_far(0x41D, 0x2648, nullptr)
    orc.stub_far(0x41D, 0x1753, zero_ax)
    orc.stub_far(0x41D, 0x0EA1, visible)
    orc.stub_far(0x3625, 0x1249, headpair)
    orc.stub_far(0x074E, 0x0573, one_to)
    ax, _dx = orc.call_far(
        0x3506D, [HC_ATK & 0xF, HC_ATK >> 4, HC_DEF & 0xF, HC_DEF >> 4], cs=0x34F9
    )
    return ax & 0xFFFF


def hit_threshold_original(orc, inp):
    # hit iff roll < T; binary-search the smallest roll that MISSES == T.
    lo, hi = 1, 100
    while lo < hi:
        mid = (lo + hi) // 2
        if hit_run(orc, inp, mid) == 1:  # hit -> mid < T
            lo = mid + 1
        else:  # miss -> mid >= T
            hi = mid
    return [lo]


def hit_gen(lcg):
    return {
        "to_hit": lcg.range(0, 40),
        "atk": lcg.range(0, 40),
        "def": lcg.range(0, 40),
        "status": lcg.range(0, 20) - 10,
    }


# --- poison tick damage (21b3:2c82 / 0x247b2) ---
# actor at 0x69000 (body 0x69800, hp at body+0x10), poison child at 0x69400
# (magnitude at +0x12). Resistance stubbed via 2bd6:14fc; 41d:1753 pass-through
# (returns mag/5+1); one_to->100 so the percentile gate always takes damage;
# all other sub-calls no-op. Damage = hp_before - hp_after.
PT_ACT, PT_BODY, PT_CHILD = 0x69000, 0x69800, 0x69400


def poison_gen(lcg):
    return {"mag": lcg.range(1, 80), "resistance": lcg.range(0, 60)}


def poison_original(orc, inp):
    orc.reset()
    for base_a in (PT_ACT, PT_BODY, PT_CHILD):
        orc.zero(base_a, 0x40)
    orc.w16(PT_ACT + 0x14, PT_BODY & 0xF)  # actor+0x14 = body far ptr
    orc.w16(PT_ACT + 0x16, PT_BODY >> 4)
    orc.w16(PT_BODY + 0x10, 5000)  # hp (survives)
    orc.w16(PT_CHILD + 0x12, inp["mag"])  # child magnitude

    def resist(o):  # 2bd6:14fc -> resistance
        o.uc.reg_write(UC_X86_REG_AX, inp["resistance"] & 0xFFFF)

    def passthru(o):  # 41d:1753(1, mag/5+1, 3) -> mag/5+1 (2nd arg at sp+6)
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        o.uc.reg_write(UC_X86_REG_AX, o.r16(ss * 16 + sp + 6))

    def take_damage(o):  # one_to(100) -> 100 (roll >= resistance -> damage)
        o.uc.reg_write(UC_X86_REG_AX, 100)

    def noop(o):
        o.uc.reg_write(UC_X86_REG_AX, 0)
        o.uc.reg_write(UC_X86_REG_DX, 0)

    orc.stub_far(0x2BD6, 0x14FC, resist)
    orc.stub_far(0x41D, 0x1753, passthru)
    orc.stub_far(0x074E, 0x0573, take_damage)
    for seg, off in ((0x74E, 0x30B), (0x3625, 0x1249), (0x41D, 0xEA1),
                     (0xF48, 0x1A4B), (0x41D, 0x2648), (0xD01, 0x117A)):
        orc.stub_far(seg, off, noop)
    # Two far-pointer args: actor (bp+6:bp+8), poison child (bp+0xa:bp+0xc).
    orc.call_far(
        0x247B2,
        [PT_ACT & 0xF, PT_ACT >> 4, PT_CHILD & 0xF, PT_CHILD >> 4],
        cs=0x21B3,
    )
    import struct as _s

    hp_after = _s.unpack("<h", orc.rbytes(PT_BODY + 0x10, 2))[0]
    return [5000 - hp_after]


# --- frost tick damage (2bd6:0592 / 0x2C2F2 = cb45) ---
# actor 0x6a000 (body 0x6a800, hp at body+0x10), frost child 0x6a400 (mag +0x12,
# +0xc != 0x80). Resistance via 2bd6:14fc(0x41); one_to->10 passes the >=6 gate
# and the message gate; other sub-calls no-op. Damage = hp_before - hp_after.
FT_ACT, FT_BODY, FT_CHILD = 0x6A000, 0x6A800, 0x6A400


def frost_gen(lcg):
    return {"mag": lcg.range(4, 90), "resistance": lcg.range(0, 40)}


def frost_original(orc, inp):
    orc.reset()
    for base_a in (FT_ACT, FT_BODY, FT_CHILD):
        orc.zero(base_a, 0x40)
    orc.w16(FT_ACT + 0x14, FT_BODY & 0xF)
    orc.w16(FT_ACT + 0x16, FT_BODY >> 4)
    orc.w16(FT_BODY + 0x10, 5000)
    orc.w16(FT_CHILD + 0x12, inp["mag"])  # frost magnitude m
    orc.w16(FT_CHILD + 0xC, 0)  # not the scheduled marker (0x80)

    def resist(o):
        o.uc.reg_write(UC_X86_REG_AX, inp["resistance"] & 0xFFFF)

    def pass_gate(o):  # one_to(10) -> 10 (>=6 gate passes; <4 message skipped)
        o.uc.reg_write(UC_X86_REG_AX, 10)

    def noop(o):
        o.uc.reg_write(UC_X86_REG_AX, 0)
        o.uc.reg_write(UC_X86_REG_DX, 0)

    orc.stub_far(0x2BD6, 0x14FC, resist)
    orc.stub_far(0x074E, 0x0573, pass_gate)
    for seg, off in ((0x74E, 0x30B), (0x41D, 0x2A22), (0x3625, 0x1249),
                     (0x41D, 0xEA1), (0xF48, 0x1A4B), (0x41D, 0x2648)):
        orc.stub_far(seg, off, noop)
    orc.call_far(
        0x2C2F2,
        [FT_ACT & 0xF, FT_ACT >> 4, FT_CHILD & 0xF, FT_CHILD >> 4],
        cs=0x2BD6,
    )
    import struct as _s

    hp_after = _s.unpack("<h", orc.rbytes(FT_BODY + 0x10, 2))[0]
    return [5000 - hp_after]


# --- fire tick damage (2bd6:0458 / 0x2C1B8 = cb104) ---
FIRE_ACT, FIRE_BODY, FIRE_CHILD = 0x6B000, 0x6B800, 0x6B400


def fire_gen(lcg):
    return {"mag": lcg.range(1, 90), "resistance": lcg.range(0, 40)}


def fire_original(orc, inp):
    orc.reset()
    for base_a in (FIRE_ACT, FIRE_BODY, FIRE_CHILD):
        orc.zero(base_a, 0x40)
    orc.w16(FIRE_ACT + 0x14, FIRE_BODY & 0xF)
    orc.w16(FIRE_ACT + 0x16, FIRE_BODY >> 4)
    orc.w16(FIRE_BODY + 0x10, 5000)
    orc.w16(FIRE_CHILD + 0x12, inp["mag"])
    orc.w16(FIRE_CHILD + 0xC, 0)

    def resist(o):
        o.uc.reg_write(UC_X86_REG_AX, inp["resistance"] & 0xFFFF)

    def pass_gate(o):  # one_to(2)/one_to(10) -> 2 (coin + gates)
        o.uc.reg_write(UC_X86_REG_AX, 2)

    def noop(o):
        o.uc.reg_write(UC_X86_REG_AX, 0)
        o.uc.reg_write(UC_X86_REG_DX, 0)

    orc.stub_far(0x2BD6, 0x14FC, resist)
    orc.stub_far(0x074E, 0x0573, pass_gate)
    for seg, off in ((0x74E, 0x30B), (0x41D, 0x2A22), (0x3625, 0x1249),
                     (0x41D, 0xEA1), (0xF48, 0x1A4B), (0x41D, 0x2648)):
        orc.stub_far(seg, off, noop)
    orc.call_far(
        0x2C1B8,
        [FIRE_ACT & 0xF, FIRE_ACT >> 4, FIRE_CHILD & 0xF, FIRE_CHILD >> 4],
        cs=0x2BD6,
    )
    import struct as _s

    hp_after = _s.unpack("<h", orc.rbytes(FIRE_BODY + 0x10, 2))[0]
    return [5000 - hp_after]


# --- smoke tick (2bd6:06e5 / 0x2C445 = cb18), base m/4 ---
SM_ACT, SM_BODY, SM_CHILD = 0x6C000, 0x6C800, 0x6C400


def smoke_gen(lcg):
    return {"mag": lcg.range(1, 90), "resistance": lcg.range(0, 40)}


def smoke_original(orc, inp):
    orc.reset()
    for base_a in (SM_ACT, SM_BODY, SM_CHILD):
        orc.zero(base_a, 0x40)
    orc.w16(SM_ACT + 0x14, SM_BODY & 0xF)
    orc.w16(SM_ACT + 0x16, SM_BODY >> 4)
    orc.w16(SM_BODY + 0x10, 5000)
    orc.w16(SM_CHILD + 0x12, inp["mag"])
    orc.w16(SM_CHILD + 0xC, 0)

    def resist(o):
        o.uc.reg_write(UC_X86_REG_AX, inp["resistance"] & 0xFFFF)

    def pass_gate(o):
        o.uc.reg_write(UC_X86_REG_AX, 10)

    def noop(o):
        o.uc.reg_write(UC_X86_REG_AX, 0)
        o.uc.reg_write(UC_X86_REG_DX, 0)

    orc.stub_far(0x2BD6, 0x14FC, resist)
    orc.stub_far(0x074E, 0x0573, pass_gate)
    for seg, off in ((0x74E, 0x30B), (0x41D, 0x2A22), (0x3625, 0x1249),
                     (0x41D, 0xEA1), (0xF48, 0x1A4B), (0x41D, 0x2648)):
        orc.stub_far(seg, off, noop)
    orc.call_far(0x2C445, [SM_ACT & 0xF, SM_ACT >> 4, SM_CHILD & 0xF, SM_CHILD >> 4], cs=0x2BD6)
    import struct as _s
    hp_after = _s.unpack("<h", orc.rbytes(SM_BODY + 0x10, 2))[0]
    return [5000 - hp_after]


# --- actor movement turn-delay cost (2bd6:2237 / 0x2DF97) ---
# effect_score (2bd6:2296) stubbed to the fuzzed score; is_current set via the
# current-actor far ptr at [4057:0x143]. Returns max(floor, score), floor=2/1.
TD_ACT, TD_DESC = 0x62000, 0x62800


def turndelay_gen(lcg):
    return {"score": lcg.range(0, 40) - 10, "is_current": lcg.range(0, 1)}


def turndelay_original(orc, inp):
    orc.reset()
    orc.zero(TD_ACT, 0x40)
    orc.zero(TD_DESC, 0x40)
    orc.w16(TD_ACT + 0x14, TD_DESC & 0xF)
    orc.w16(TD_ACT + 0x16, TD_DESC >> 4)
    if inp["is_current"]:
        orc.w16(0x40570 + 0x143, TD_ACT & 0xF)
        orc.w16(0x40570 + 0x145, TD_ACT >> 4)
    else:
        orc.w16(0x40570 + 0x143, 0)
        orc.w16(0x40570 + 0x145, 0)

    def score_stub(o):
        o.uc.reg_write(UC_X86_REG_AX, inp["score"] & 0xFFFF)

    orc.stub_far(0x2BD6, 0x2296, score_stub)
    ax, _dx = orc.call_far(0x2DF97, [TD_ACT & 0xF, TD_ACT >> 4], cs=0x2BD6)
    return [ax & 0xFFFF]


# --- direction/delta -> keypad (41d:097d / 0x04B4D) ---
def dir_gen(lcg):
    return {"dx": lcg.range(-3, 3), "dy": lcg.range(-3, 3)}


def dir_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(
        0x04B4D, [inp["dx"] & 0xFFFF, inp["dy"] & 0xFFFF], cs=0x41D
    )
    return [ax & 0xFFFF]


# --- dice/sum helper (41d:1753 / 0x05923) ---
# base + sum(count rolls of one_to(limit)); seeds both RNGs identically.
def rollsum_gen(lcg):
    return {"base": lcg.range(0, 50), "count": lcg.range(-2, 8),
            "limit": lcg.range(0, 20), "seed": lcg.next()}


def rollsum_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(
        0x05923, [inp["base"], inp["count"] & 0xFFFF, inp["limit"]], cs=0x41D
    )
    return [ax & 0xFFFF]


# --- viewport clamps (0x056dd -> 0..0x4c left, 0x056b0 -> 0..0x22 top) ---
# (signed value) -> clamped; spans below-0, in-range, and above-hi.
def clamp_gen(lcg):
    return {"v": lcg.range(0, 0x120) - 0x40}  # -64 .. 0xE0


def clampL_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(0x056DD, [inp["v"] & 0xFFFF], cs=0x41D)
    return [ax & 0xFFFF]


def clampT_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(0x056B0, [inp["v"] & 0xFFFF], cs=0x41D)
    return [ax & 0xFFFF]


# --- 0x0e22d descriptor-run length: (record far-ptr, threshold, bound) -> count ---
# record = descriptor table 4ca5:idx*0x21; reads byte +0x12, counts while <= thr.
def descrun_gen(lcg):
    return {"idx": lcg.range(0, 60), "threshold": lcg.range(0, 0x90), "bound": lcg.range(0, 24)}


def descrun_original(orc, inp):
    orc.reset()
    off = inp["idx"] * 0x21
    ax, _dx = orc.call_far(
        0x0E22D, [off, 0x4CA5, inp["threshold"] & 0xFFFF, inp["bound"] & 0xFFFF], cs=0xD01
    )
    return [ax & 0xFFFF]


# --- 0x0e2ab category entry-count (RUNTIME-STATE, exercises the mem harness) ---
CAT_SUB = 0x62000  # subtable placed in a mapped emulator region (seg 0x6200)


def catcount_gen(lcg):
    return {"cat": lcg.range(0, 10), "n": lcg.range(0, 8)}


def catcount_setup(inp):
    """(writes) placing a far ptr at the 0x40ae stride-4 table entry -> a subtable
    of `n` non-zero stride-0xb records then a zero terminator."""
    table = 0x40ae * 16 + 0x4187 + inp["cat"] * 4
    writes = [(table, 0x00), (table + 1, 0x00), (table + 2, 0x00), (table + 3, 0x62)]
    for i in range(inp["n"]):
        writes.append((CAT_SUB + i * 0xB, 0x99))
    writes.append((CAT_SUB + inp["n"] * 0xB, 0x00))
    return writes


def catcount_original(orc, inp):
    orc.reset()
    for off, byte in catcount_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0E2AB, [inp["cat"] & 0xFFFF], cs=0xD01)
    return [ax & 0xFFFF]


def _w16(off, val):
    return [(off, val & 0xFF), (off + 1, (val >> 8) & 0xFF)]


# --- 0x5c03 viewport bounds test (read path, 4057 globals) ---
def bounds_gen(lcg):
    return {"x": lcg.range(0, 80) - 10, "y": lcg.range(0, 60) - 10,
            "left": lcg.range(0, 40), "width": lcg.range(0, 40),
            "top": lcg.range(0, 30), "height": lcg.range(0, 30)}


def bounds_setup(inp):
    b = 0x4057 * 16
    return (_w16(b + 0x114, inp["left"]) + _w16(b + 0x0E, inp["width"])
            + _w16(b + 0x116, inp["top"]) + _w16(b + 0x0C, inp["height"]))


def bounds_original(orc, inp):
    orc.reset()
    for off, byte in bounds_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x5C03, [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF], cs=0x41D)
    return [ax & 0xFFFF]


# --- 0xb980 tile setter (WRITE path: verifies cell address + write) ---
TILE_GRID = 0x62000


def tileset_gen(lcg):
    return {"row": lcg.range(0, 20), "col": lcg.range(0, 40)}


def tileset_cell(inp):
    return TILE_GRID + inp["row"] * 0x190 + inp["col"] * 8


def tileset_setup(inp):
    b = 0x4057 * 16
    return _w16(b + 0x108, 0x0000) + _w16(b + 0x10A, 0x6200) + _w16(tileset_cell(inp) + 6, 0)


def tileset_original(orc, inp):
    orc.reset()
    for off, byte in tileset_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0xB980, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0xB01)
    cell = tileset_cell(inp)
    return [ax & 0xFFFF, orc.r8(cell + 6), orc.r8(cell + 7)]


# --- 0x6863 linked-list search by key (self-contained, far-ptr return) ---
LIST_BASE = 0x62000


def listsearch_gen(lcg):
    n = lcg.range(1, 5)
    keys = [lcg.range(1, 20) for _ in range(n)]
    pick = lcg.range(0, n)  # == n -> a miss
    return {"n": n, "keys": keys, "target": keys[pick] if pick < n else 50}


def listsearch_setup(inp, key_off=0xE):
    writes = []
    for i in range(inp["n"]):
        node = LIST_BASE + i * 0x100
        nxt_off, nxt_seg = (((i + 1) * 0x100), 0x6200) if i + 1 < inp["n"] else (0, 0)
        writes += _w16(node, nxt_off) + _w16(node + 2, nxt_seg) + _w16(node + key_off, inp["keys"][i])
    return writes


def listsearch_original_at(orc, inp, flat, key_off):
    orc.reset()
    for off, byte in listsearch_setup(inp, key_off):
        orc.w8(off, byte)
    ax, dx = orc.call_far(flat, [0x0000, 0x6200, inp["target"] & 0xFFFF], cs=0x41D)
    return [dx * 16 + ax]


def listsearch_original(orc, inp):
    return listsearch_original_at(orc, inp, 0x6863, 0xE)


def listsearch8_original(orc, inp):
    return listsearch_original_at(orc, inp, 0x6818, 0x8)


# --- 0xd5d1 zero-fill count bytes (self-contained WRITE) ---
FILL_BASE = 0x62000


def fill_gen(lcg):
    return {"count": lcg.range(0, 40)}


def fill_setup(inp):
    # pre-set count+2 bytes to 0xff so we can confirm exactly `count` are zeroed.
    return [(FILL_BASE + i, 0xFF) for i in range(inp["count"] + 2)]


def fill_original(orc, inp):
    orc.reset()
    for off, byte in fill_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0xD5D1, [0x0000, 0x6200, inp["count"] & 0xFFFF], cs=0xD01)
    reads = [orc.r8(FILL_BASE + i) for i in range(inp["count"] + 2)]
    return [ax & 0xFFFF] + reads



DESCRIPTORS = [
    {
        "name": "direction->keypad (41d:097d / 0x04B4D)",
        "port_fn": "direction_keypad",
        "gen": dir_gen,
        "port_args": lambda inp: [inp["dx"] & 0xFFFF, inp["dy"] & 0xFFFF],
        "run_original": dir_original,
    },
    {
        "name": "viewport clamp left (0x056dd -> 0..0x4c)",
        "port_fn": "clamp_viewport_left",
        "gen": clamp_gen,
        "port_args": lambda inp: [inp["v"] & 0xFFFF],
        "run_original": clampL_original,
    },
    {
        "name": "viewport clamp top (0x056b0 -> 0..0x22)",
        "port_fn": "clamp_viewport_top",
        "gen": clamp_gen,
        "port_args": lambda inp: [inp["v"] & 0xFFFF],
        "run_original": clampT_original,
    },
    {
        "name": "descriptor-run length (0x0e22d) [1:1 parity/mem]",
        "parity": True,
        "gen": descrun_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0e22d",
            "args": [0x4CA50 + inp["idx"] * 0x21, inp["threshold"] & 0xFFFF, inp["bound"] & 0xFFFF],
        },
        "run_original": descrun_original,
    },
    {
        "name": "category entry-count (0x0e2ab) [1:1 parity/mem, runtime-state]",
        "parity": True,
        "gen": catcount_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0e2ab",
            "args": [inp["cat"] & 0xFFFF],
            "writes": catcount_setup(inp),
        },
        "run_original": catcount_original,
    },
    {
        "name": "viewport bounds test (0x5c03) [1:1 parity/mem]",
        "parity": True,
        "gen": bounds_gen,
        "mem_row": lambda inp: {
            "fn": "sub_5c03",
            "args": [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF],
            "writes": bounds_setup(inp),
        },
        "run_original": bounds_original,
    },
    {
        "name": "tile setter word+6=2 (0xb980) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": tileset_gen,
        "mem_row": lambda inp: {
            "fn": "sub_b980",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": tileset_setup(inp),
            "reads": [tileset_cell(inp) + 6, tileset_cell(inp) + 7],
        },
        "run_original": tileset_original,
    },
    {
        "name": "linked-list search by key (0x6863) [1:1 parity/mem, far-ptr ret]",
        "parity": True,
        "gen": listsearch_gen,
        "mem_row": lambda inp: {
            "fn": "sub_6863",
            "args": [LIST_BASE, inp["target"] & 0xFFFF],
            "writes": listsearch_setup(inp),
        },
        "run_original": listsearch_original,
    },
    {
        "name": "linked-list search by +0x8 (0x6818) [1:1 parity/mem, far-ptr ret]",
        "parity": True,
        "gen": listsearch_gen,
        "mem_row": lambda inp: {
            "fn": "sub_6818",
            "args": [LIST_BASE, inp["target"] & 0xFFFF],
            "writes": listsearch_setup(inp, 0x8),
        },
        "run_original": listsearch8_original,
    },
    {
        "name": "zero-fill count bytes (0xd5d1) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": fill_gen,
        "mem_row": lambda inp: {
            "fn": "sub_d5d1",
            "args": [0x6200, 0x0000, inp["count"] & 0xFFFF],
            "writes": fill_setup(inp),
            "reads": [FILL_BASE + i for i in range(inp["count"] + 2)],
        },
        "run_original": fill_original,
    },
    {
        "name": "dice/sum roll (41d:1753 / 0x05923)",
        "port_fn": "roll_sum",
        "gen": rollsum_gen,
        "port_args": lambda inp: [
            inp["base"], inp["count"] & 0xFFFF, inp["limit"], inp["seed"],
        ],
        "run_original": rollsum_original,
    },
    {
        "name": "turn-delay cost (2bd6:2237 / 0x2DF97)",
        "port_fn": "turn_delay_cost",
        "gen": turndelay_gen,
        "port_args": lambda inp: [inp["score"] & 0xFFFF, inp["is_current"]],
        "run_original": turndelay_original,
    },
    {
        "name": "smoke tick (2bd6:06e5 / 0x2C445 cb18)",
        "port_fn": "div_dmg",
        "gen": smoke_gen,
        "port_args": lambda inp: [inp["mag"], 4],
        "run_original": smoke_original,
    },
    {
        "name": "fire tick damage (2bd6:0458 / 0x2C1B8 cb104)",
        "port_fn": "fire_dmg",
        "gen": fire_gen,
        "port_args": lambda inp: [inp["mag"], inp["resistance"], 0],
        "run_original": fire_original,
    },
    {
        "name": "frost tick damage (2bd6:0592 / 0x2C2F2 cb45)",
        "port_fn": "frost_dmg",
        "gen": frost_gen,
        "port_args": lambda inp: [inp["mag"], inp["resistance"], 0],
        "run_original": frost_original,
    },
    {
        "name": "poison tick damage (21b3:2c82 / 0x247B2)",
        "port_fn": "poison_dmg",
        "gen": poison_gen,
        "port_args": lambda inp: [inp["mag"], inp["resistance"], 0],
        "run_original": poison_original,
    },
    {
        "name": "hit-attempt threshold (34f9:00dd / 0x3506D)",
        "port_fn": "hit_threshold",
        "gen": hit_gen,
        "port_args": lambda inp: [
            inp["to_hit"],
            inp["atk"],
            inp["def"],
            inp["status"] & 0xFFFF,
        ],
        "run_original": hit_threshold_original,
    },
    {
        "name": "effect_score core (2bd6:2296 / 0x2DFF6)",
        "port_fn": "effect_score",
        "gen": effscore_gen,
        "port_args": lambda inp: [inp["base"] & 0xFFFF, inp["code"]]
        + [x for pair in inp["children"] for x in (pair[0], pair[1] & 0xFFFF)],
        "run_original": effscore_original,
    },
    {
        "name": "attack_divisor (34f9:04ea / 0x3547A)",
        "port_fn": "attack_divisor",
        "gen": divisor_gen,
        "port_args": lambda inp: [
            inp["combat"],
            inp["phys"],
            inp["has_item"],
            inp["item_weight"],
        ],
        "run_original": divisor_original,
    },
    {
        "name": "rand_step (Borland rand, 0x3F00E)",
        "port_fn": "rand_step",
        "gen": rand_step_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": rand_step_original,
    },
    {
        "name": "one_to (074e:0573, 0x7A53)",
        "port_fn": "one_to",
        "gen": one_to_gen,
        "port_args": lambda inp: [inp["seed"], inp["limit"]],
        "run_original": one_to_original,
    },
]


def run_port_batch(rows):
    """rows: list of (fn, [args]). Returns list of [int results]."""
    stdin = "\n".join(f"{fn} " + " ".join(str(x) for x in args) for fn, args in rows)
    p = subprocess.run(
        [PORT_BIN, "portrun"],
        input=stdin,
        capture_output=True,
        text=True,
        check=True,
    )
    out = []
    for line in p.stdout.strip().splitlines():
        out.append([int(x) for x in line.split()] if line.strip() else [])
    return out


def run_port_mem_batch(rows):
    """1:1 PARITY harness. rows: list of dicts {fn, args, writes:[(off,byte)],
    reads:[off]}. Returns list of [ret, read_byte...] from `portrun-mem`."""
    lines = []
    for r in rows:
        parts = [r["fn"], str(len(r["args"]))] + [str(x) for x in r["args"]]
        writes = r.get("writes", [])
        parts += [str(len(writes))] + [f"{off}:{byte}" for off, byte in writes]
        reads = r.get("reads", [])
        parts += [str(len(reads))] + [str(off) for off in reads]
        lines.append(" ".join(parts))
    p = subprocess.run(
        [PORT_BIN, "portrun-mem"], input="\n".join(lines),
        capture_output=True, text=True, check=True,
    )
    out = []
    for line in p.stdout.strip().splitlines():
        out.append([int(x) for x in line.split()] if line.strip() else [])
    return out


def test_descriptor(orc, d, n, seed):
    lcg = LCG(seed)
    inputs = [d["gen"](lcg) for _ in range(n)]
    if d.get("parity"):
        port_out = run_port_mem_batch([d["mem_row"](inp) for inp in inputs])
    else:
        port_rows = [(d["port_fn"], d["port_args"](inp)) for inp in inputs]
        port_out = run_port_batch(port_rows)
    mismatches = []
    for i, inp in enumerate(inputs):
        orig = d["run_original"](orc, inp)
        got = port_out[i]
        if orig != got:
            mismatches.append((inp, orig, got))
            if len(mismatches) >= 5:
                break
    return len(inputs), mismatches


def main():
    if not os.path.exists(PORT_BIN):
        print(f"missing {PORT_BIN} — build with "
              f"`cargo build --no-default-features --release`", file=sys.stderr)
        return 2
    n = int(os.environ.get("DIFF_N", "3000"))
    orc = Oracle()
    all_ok = True
    for d in DESCRIPTORS:
        count, mismatches = test_descriptor(orc, d, n, seed=0xC0FFEE)
        if mismatches:
            all_ok = False
            print(f"FAIL  {d['name']}: {len(mismatches)}+ / {count} mismatch")
            for inp, orig, got in mismatches:
                print(f"    input={inp}  original={orig}  port={got}")
        else:
            print(f"OK    {d['name']}: {count}/{count} match")
    print()
    print("RESULT:", "ALL OK" if all_ok else "MISMATCH — port diverges from original")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
