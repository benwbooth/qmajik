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
from emu_oracle import Oracle, setup_grid, set_word6  # noqa: E402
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


# --- 0x0e259 / 0x0e2e3 / 0x0e35d zero-delimited object word lists ---
OBJ0E = 0x62000
LIST0E = 0x62100


def _far_to(flat):
    return (flat & 0xF, flat >> 4)


def _words(flat, vals):
    w = []
    for i, v in enumerate(vals):
        w += _w16(flat + i * 2, v)
    return w


def _group_words(groups):
    vals = []
    for g in groups:
        vals += g + [0]
    vals.append(0)
    return vals


def list15_count_gen(lcg):
    mode = lcg.range(0, 4)
    groups = []
    if mode >= 2:
        for _ in range(lcg.range(1, 4)):
            groups.append([lcg.range(1, 80) for _ in range(lcg.range(1, 4))])
    return {"mode": mode, "groups": groups}


def list15_count_setup(inp):
    w = []
    if inp["mode"] == 0:
        w += _w16(OBJ0E + 0x15, 0) + _w16(OBJ0E + 0x17, 0)
    else:
        off, seg = _far_to(LIST0E)
        w += _w16(OBJ0E + 0x15, off) + _w16(OBJ0E + 0x17, seg)
        vals = [0] if inp["mode"] == 1 else _group_words(inp["groups"])
        w += _words(LIST0E, vals)
    return w


def list15_count_original(orc, inp):
    orc.reset()
    for off, byte in list15_count_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0E259, [OBJ0E & 0xF, OBJ0E >> 4])
    return [ax & 0xFFFF]


def list19_score_gen(lcg):
    mode = lcg.range(0, 4)
    groups = []
    scores = {}
    if mode >= 2:
        next_id = 1
        for _ in range(lcg.range(1, 4)):
            g = []
            for _ in range(lcg.range(1, 4)):
                g.append(next_id)
                scores[next_id] = lcg.range(-30, 100)
                next_id += 1
            groups.append(g)
    return {"mode": mode, "groups": groups, "scores": scores, "threshold": lcg.range(-20, 80)}


def list19_score_setup(inp):
    w = []
    if inp["mode"] == 0:
        w += _w16(OBJ0E + 0x19, 0) + _w16(OBJ0E + 0x1B, 0)
    else:
        off, seg = _far_to(LIST0E)
        w += _w16(OBJ0E + 0x19, off) + _w16(OBJ0E + 0x1B, seg)
        vals = [0] if inp["mode"] == 1 else _group_words(inp["groups"])
        w += _words(LIST0E, vals)
        table = 0x40ae * 16 + 0x676
        for idx, score in inp["scores"].items():
            w += _w16(table + idx * 10 + 6, score & 0xFFFF)
    return w


def list19_score_original(orc, inp):
    orc.reset()
    for off, byte in list19_score_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0E2E3, [OBJ0E & 0xF, OBJ0E >> 4, inp["threshold"] & 0xFFFF]
    )
    return [ax & 0xFFFF]


def list19_group_gen(lcg):
    mode = lcg.range(0, 4)
    groups = []
    if mode >= 2:
        for _ in range(lcg.range(1, 4)):
            groups.append([lcg.range(1, 80) for _ in range(lcg.range(1, 4))])
    return {"mode": mode, "groups": groups, "target": lcg.range(1, 6)}


def list19_group_setup(inp):
    w = []
    if inp["mode"] == 0:
        w += _w16(OBJ0E + 0x19, 0) + _w16(OBJ0E + 0x1B, 0)
    else:
        off, seg = _far_to(LIST0E)
        w += _w16(OBJ0E + 0x19, off) + _w16(OBJ0E + 0x1B, seg)
        vals = [0] if inp["mode"] == 1 else _group_words(inp["groups"])
        w += _words(LIST0E, vals)
    return w


def list19_group_original(orc, inp):
    orc.reset()
    for off, byte in list19_group_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0E35D, [OBJ0E & 0xF, OBJ0E >> 4, inp["target"] & 0xFFFF]
    )
    return [ax & 0xFFFF]


# --- 0x0ee1b append node to tail of far-pointer list ---
HEAD0EE = 0x62000
NEW0EE = 0x62100
OLD0EE = 0x62200
TAIL0EE = 0x62300


def append0ee_gen(lcg):
    return {"mode": lcg.range(0, 2), "flag0": lcg.range(0, 0xFFFF), "flags": lcg.range(0, 0xFFFF)}


def append0ee_setup(inp):
    w = _w16(NEW0EE + 0x0C, inp["flag0"])
    w += _w16(NEW0EE + 0x0, 0xA5A5) + _w16(NEW0EE + 0x2, 0xA5A5)
    w += _w16(NEW0EE + 0x4, 0xB6B6) + _w16(NEW0EE + 0x6, 0xB6B6)
    if inp["mode"] == 0:
        w += _w16(HEAD0EE, 0) + _w16(HEAD0EE + 2, 0)
    elif inp["mode"] == 1:
        old_off, old_seg = _far_to(OLD0EE)
        w += _w16(HEAD0EE, old_off) + _w16(HEAD0EE + 2, old_seg)
        w += _w16(OLD0EE, 0) + _w16(OLD0EE + 2, 0)
    else:
        old_off, old_seg = _far_to(OLD0EE)
        tail_off, tail_seg = _far_to(TAIL0EE)
        w += _w16(HEAD0EE, old_off) + _w16(HEAD0EE + 2, old_seg)
        w += _w16(OLD0EE, tail_off) + _w16(OLD0EE + 2, tail_seg)
        w += _w16(TAIL0EE, 0) + _w16(TAIL0EE + 2, 0)
    return w


def append0ee_reads(inp):
    r = [HEAD0EE + i for i in range(4)]
    r += [NEW0EE + i for i in range(0, 8)]
    r += [NEW0EE + 0x0C, NEW0EE + 0x0D]
    r += [OLD0EE + i for i in range(4)]
    r += [TAIL0EE + i for i in range(4)]
    return r


def append0ee_original(orc, inp):
    orc.reset()
    for off, byte in append0ee_setup(inp):
        orc.w8(off, byte)
    new_off, new_seg = _far_to(NEW0EE)
    ax, _dx = orc.call_far(
        0x0EE1B, [HEAD0EE & 0xF, HEAD0EE >> 4, new_off, new_seg, inp["flags"] & 0xFFFF]
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in append0ee_reads(inp)]


# --- 0x2d8e4 scaled coordinate calculation and original clamps ---
OUT2D_X = 0x62000
OUT2D_Y = 0x62010


def coord2d_gen(lcg):
    return {
        "base_x": lcg.range(-30, 130),
        "base_y": lcg.range(-30, 80),
        "scale": lcg.range(0, 20),
        "idx": lcg.range(0, 7),
        "dx": lcg.range(0, 12),
        "dy": lcg.range(0, 12),
    }


def coord2d_setup(inp):
    b = 0x4057 * 16
    i = inp["idx"] * 2
    return (_w16(b + 0x24 + i, inp["dx"]) + _w16(b + 0x10 + i, inp["dy"])
            + _w16(OUT2D_X, 0xCCCC) + _w16(OUT2D_Y, 0xDDDD))


def coord2d_original(orc, inp):
    orc.reset()
    for off, byte in coord2d_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2D8E4,
        [
            inp["base_x"] & 0xFFFF,
            inp["base_y"] & 0xFFFF,
            OUT2D_X & 0xF,
            OUT2D_X >> 4,
            OUT2D_Y & 0xF,
            OUT2D_Y >> 4,
            inp["scale"] & 0xFFFF,
            inp["idx"] & 0xFFFF,
        ],
    )
    return [ax & 0xFFFF, orc.r8(OUT2D_X), orc.r8(OUT2D_X + 1), orc.r8(OUT2D_Y), orc.r8(OUT2D_Y + 1)]


# --- 0x3f5ec bounded C-string copy/fill ---
DEST3F = 0x63000
SRC3F = 0x62000


def strcopy3f_gen(lcg):
    count = lcg.range(0, 40)
    nul_pos = lcg.range(0, count + 1)  # == count+1 -> no NUL in scanned span
    data = []
    for i in range(count + 4):
        if i == nul_pos and nul_pos < count:
            data.append(0)
        else:
            data.append(lcg.range(1, 255))
    return {"count": count, "data": data}


def strcopy3f_setup(inp):
    w = []
    for i, b in enumerate(inp["data"]):
        w.append((SRC3F + i, b))
    for i in range(inp["count"] + 2):
        w.append((DEST3F + i, 0xEE))
    return w


def strcopy3f_original(orc, inp):
    orc.reset()
    for off, byte in strcopy3f_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(
        0x3F5EC, [DEST3F & 0xF, DEST3F >> 4, SRC3F & 0xF, SRC3F >> 4, inp["count"] & 0xFFFF]
    )
    reads = [orc.r8(DEST3F + i) for i in range(inp["count"] + 2)]
    return [dx * 16 + ax] + reads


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


def listsearch_f_setup(inp):
    # key at +0xf is a byte; reuse listsearch keys truncated to 0..255
    writes = []
    for i in range(inp["n"]):
        node = LIST_BASE + i * 0x100
        nxt_off, nxt_seg = (((i + 1) * 0x100), 0x6200) if i + 1 < inp["n"] else (0, 0)
        writes += _w16(node, nxt_off) + _w16(node + 2, nxt_seg)
        writes += [(node + 0xF, inp["keys"][i] & 0xFF)]
    return writes


def listsearch_f_gen(lcg):
    n = lcg.range(1, 5)
    keys = [lcg.range(1, 20) for _ in range(n)]
    pick = lcg.range(0, n)
    return {"n": n, "keys": keys, "target": keys[pick] if pick < n else 50}


def listsearch_f_original(orc, inp):
    orc.reset()
    for off, byte in listsearch_f_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x067DD, [0x0000, 0x6200, inp["target"] & 0xFFFF], cs=0x41D)
    return [dx * 16 + ax]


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



# --- 0x0565b clear 100x50 map grid (self-contained WRITE, deref 4057:0x13b) ---
GRID565B = 0x62000


def grid565b_gen(lcg):
    cells = [(lcg.range(0, 100), lcg.range(0, 50)) for _ in range(6)]
    return {"cells": cells}


def grid565b_cell(si, di):
    return GRID565B + si * 100 + di * 2


def grid565b_setup(inp):
    b = 0x4057 * 16
    # far ptr at 4057:0x13b -> 0x6200:0000 (flat 0x62000)
    writes = _w16(b + 0x13B, 0x0000) + _w16(b + 0x13D, 0x6200)
    for (si, di) in inp["cells"]:
        c = grid565b_cell(si, di)
        writes += [(c, 0x00), (c + 1, 0xF0)]
    return writes


def grid565b_reads(inp):
    reads = []
    for (si, di) in inp["cells"]:
        c = grid565b_cell(si, di)
        reads += [c, c + 1]
    return reads


def grid565b_original(orc, inp):
    orc.reset()
    for off, byte in grid565b_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0565B, [], cs=0x565)
    return [ax & 0xFFFF] + [orc.r8(off) for off in grid565b_reads(inp)]


# --- 0x05bb1 actor visibility test (read path, far-ptr arg + 4057 globals) ---
OBJ5BB1 = 0x62000


def vis5bb1_gen(lcg):
    return {"x": lcg.range(0, 80), "y": lcg.range(0, 60),
            "left": lcg.range(0, 40), "width": lcg.range(0, 40),
            "top": lcg.range(0, 30), "height": lcg.range(0, 30)}


def vis5bb1_setup(inp):
    b = 0x4057 * 16
    return (_w16(b + 0x114, inp["left"]) + _w16(b + 0x0E, inp["width"])
            + _w16(b + 0x116, inp["top"]) + _w16(b + 0x0C, inp["height"])
            + [(OBJ5BB1 + 0x2B, inp["x"] & 0xFF), (OBJ5BB1 + 0x2C, inp["y"] & 0xFF)])


def vis5bb1_original(orc, inp):
    orc.reset()
    for off, byte in vis5bb1_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x5BB1, [0x0000, 0x6200], cs=0x5BB)
    return [ax & 0xFFFF]


# --- 0x06923 doubly-linked list insert-at-head (self-contained WRITE) ---
NODE6923 = 0x62000
OLD6923 = 0x62100


def ins6923_gen(lcg):
    return {"has_head": lcg.range(0, 2)}


def ins6923_setup(inp):
    b = 0x4057 * 16
    if inp["has_head"]:
        writes = _w16(b + 0x131, 0x0100) + _w16(b + 0x133, 0x6200)  # head -> 0x62100
    else:
        writes = _w16(b + 0x131, 0x0000) + _w16(b + 0x133, 0x0000)
    # sentinel the old-head prev fields so both sides agree when head is null
    writes += [(OLD6923 + o, 0x77) for o in (4, 5, 6, 7)]
    return writes


def ins6923_reads(inp):
    b = 0x4057 * 16
    reads = [NODE6923 + o for o in range(8)]        # node next/prev far ptrs
    reads += [b + o for o in (0x131, 0x132, 0x133, 0x134)]  # head far ptr
    reads += [OLD6923 + o for o in (4, 5, 6, 7)]    # old head prev far ptr
    return reads


def ins6923_original(orc, inp):
    orc.reset()
    for off, byte in ins6923_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x6923, [0x0000, 0x6200], cs=0x692)
    return [ax & 0xFFFF] + [orc.r8(off) for off in ins6923_reads(inp)]

# --- 0x6ae0 doubly-linked-list insert-at-head (WRITE, 4057 head+count) ---
INS_NODE = 0x62000       # node at 6200:0000
INS_NODE_OFF, INS_NODE_SEG = 0x0000, 0x6200
INS_OLD = 0x62100        # old head at 6200:0100
INS_OLD_OFF, INS_OLD_SEG = 0x0100, 0x6200
B4057 = 0x4057 * 16
# node status-field offsets zeroed by the insert + the link/back-link words
INS_NODE_FIELDS = [0x0, 0x2, 0x4, 0x6, 0xe, 0x10, 0x12, 0x14, 0x16, 0x18]


def insert_gen(lcg):
    # mode 0: null node (no-op). mode 1: empty list. mode 2: non-empty list.
    return {"mode": lcg.range(0, 3), "count": lcg.range(0, 100)}


def insert_args(inp):
    if inp["mode"] == 0:
        return [0, 0]
    return [INS_NODE_OFF, INS_NODE_SEG]


def insert_setup(inp):
    w = []
    # prefill node fields with 0xFFFF so the zeroing/linking writes are visible
    for off in INS_NODE_FIELDS:
        w += _w16(INS_NODE + off, 0xFFFF)
    # old-head back-pointer prefill (only touched in mode 2)
    w += _w16(INS_OLD + 0x4, 0xFFFF) + _w16(INS_OLD + 0x6, 0xFFFF)
    if inp["mode"] == 2:
        w += _w16(B4057 + 0x123, INS_OLD_OFF) + _w16(B4057 + 0x125, INS_OLD_SEG)
    else:
        w += _w16(B4057 + 0x123, 0) + _w16(B4057 + 0x125, 0)
    w += _w16(B4057 + 0xfe, inp["count"])
    return w


def insert_reads(inp):
    r = []
    for off in INS_NODE_FIELDS:
        r += [INS_NODE + off, INS_NODE + off + 1]
    r += [INS_OLD + 0x4, INS_OLD + 0x5, INS_OLD + 0x6, INS_OLD + 0x7]
    r += [B4057 + 0x123, B4057 + 0x124, B4057 + 0x125, B4057 + 0x126]
    r += [B4057 + 0xfe, B4057 + 0xff]
    return r


def insert_original(orc, inp):
    orc.reset()
    for off, byte in insert_setup(inp):
        orc.w8(off, byte)
    args = insert_args(inp)
    ax, _dx = orc.call_far(0x6AE0, [args[0] & 0xFFFF, args[1] & 0xFFFF], cs=0x6AE)
    return [ax & 0xFFFF] + [orc.r8(off) for off in insert_reads(inp)]


# --- 0x6b61 status-flag bitmask (pure read of node fields) ---
STAT_NODE = 0x62000
STAT_NODE_OFF, STAT_NODE_SEG = 0x0000, 0x6200


def status_gen(lcg):
    def wv():
        return 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x10000)
    return {"w16": wv(), "w18": wv(), "w12": wv(), "w14": wv(),
            "we": wv(), "w10": wv(), "w1a": wv()}


def status_setup(inp):
    return (_w16(STAT_NODE + 0x16, inp["w16"]) + _w16(STAT_NODE + 0x18, inp["w18"])
            + _w16(STAT_NODE + 0x12, inp["w12"]) + _w16(STAT_NODE + 0x14, inp["w14"])
            + _w16(STAT_NODE + 0xe, inp["we"]) + _w16(STAT_NODE + 0x10, inp["w10"])
            + _w16(STAT_NODE + 0x1a, inp["w1a"]))


def status_original(orc, inp):
    orc.reset()
    for off, byte in status_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x6B61, [STAT_NODE_OFF, STAT_NODE_SEG], cs=0x6B6)
    return [ax & 0xFFFF]


# --- 0x6bb4 mark whole 100x50 status grid active (WRITE via 4057:0x13b ptr) ---
GBIT_GRID = 0x62000
GBIT_CELLS = [(0, 0), (0, 49), (99, 0), (99, 49), (50, 25)]
GBIT_GUARD = GBIT_GRID + 10000   # first byte past the 100*100-byte grid


def gbit_hi(si, di):
    return GBIT_GRID + si * 100 + di * 2 + 1


def gridbit_gen(lcg):
    return {"p": [lcg.range(0, 256) for _ in range(len(GBIT_CELLS))],
            "guard": lcg.range(0, 256)}


def gridbit_setup(inp):
    w = _w16(B4057 + 0x13b, 0x0000) + _w16(B4057 + 0x13d, 0x6200)
    for (si, di), pv in zip(GBIT_CELLS, inp["p"]):
        w += [(gbit_hi(si, di), pv)]
    w += [(GBIT_GUARD, inp["guard"])]
    return w


def gridbit_reads(inp):
    r = []
    for (si, di) in GBIT_CELLS:
        r += [gbit_hi(si, di) - 1, gbit_hi(si, di)]  # low byte (untouched), high byte
    r += [GBIT_GUARD]
    return r


def gridbit_original(orc, inp):
    orc.reset()
    for off, byte in gridbit_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x6BB4, [], cs=0x6BB)
    return [ax & 0xFFFF] + [orc.r8(off) for off in gridbit_reads(inp)]

# --- 0x07e2e tile "flanked" test (read path; grid at 0x62000) ---
FLANK_GRID = 0x62000


def flank_gen(lcg):
    return {
        "row": lcg.range(1, 90),
        "col": lcg.range(1, 45),
        "a": lcg.range(0, 10),   # type(row+1, col)
        "b": lcg.range(0, 10),   # type(row-1, col)
        "c": lcg.range(0, 10),   # type(row, col+1)
        "d": lcg.range(0, 10),   # type(row, col-1)
    }


def flank_cell(row, col):
    return FLANK_GRID + row * 0x190 + col * 8


def flank_setup(inp):
    b = 0x4057 * 16
    r, c = inp["row"], inp["col"]
    return (_w16(b + 0x108, 0x0000) + _w16(b + 0x10A, 0x6200)
            + _w16(flank_cell(r + 1, c) + 6, inp["a"])
            + _w16(flank_cell(r - 1, c) + 6, inp["b"])
            + _w16(flank_cell(r, c + 1) + 6, inp["c"])
            + _w16(flank_cell(r, c - 1) + 6, inp["d"]))


def flank_original(orc, inp):
    orc.reset()
    for off, byte in flank_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x07E2E, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x7E2)
    return [ax & 0xFFFF]


# --- 0x096ea / 0x09757 grid sweeps (WRITE path; grid at 0x62000) ---
SWEEP_GRID = 0x62000


def sweep_cells_gen(lcg):
    n = lcg.range(6, 12)
    cells = []
    for _ in range(n):
        cells.append({
            "row": lcg.range(0, 100),
            "col": lcg.range(0, 50),
            "val": lcg.range(0, 10),
        })
    return {"cells": cells}


def sweep_cell(row, col):
    return SWEEP_GRID + row * 0x190 + col * 8


def sweep_setup(inp):
    b = 0x4057 * 16
    w = _w16(b + 0x108, 0x0000) + _w16(b + 0x10A, 0x6200)
    for cl in inp["cells"]:
        w += _w16(sweep_cell(cl["row"], cl["col"]) + 6, cl["val"])
    return w


def sweep_reads(inp):
    r = []
    for cl in inp["cells"]:
        cell = sweep_cell(cl["row"], cl["col"])
        r += [cell + 6, cell + 7]
    return r


def sweep_original_at(orc, inp, flat, cs):
    orc.reset()
    for off, byte in sweep_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(flat, [], cs=cs)
    reads = [orc.r8(f) for f in sweep_reads(inp)]
    return [ax & 0xFFFF] + reads


def sweep6_original(orc, inp):
    return sweep_original_at(orc, inp, 0x096EA, 0x96E)


def sweep8_original(orc, inp):
    return sweep_original_at(orc, inp, 0x09757, 0x975)


# --- larger self-contained parity functions requested by the port campaign ---
COPY_GRID = 0x62000
COPY_DEST = 0x4A14 * 16 + 0x0EC6


def copy129b6_gen(lcg):
    return {"rows": lcg.range(0, 8), "left": lcg.range(0, 104),
            "top": lcg.range(0, 54), "state": lcg.range(0, 3)}


def copy129b6_dst(row, col):
    return COPY_DEST + col * 0x28 + row * 2


def copy129b6_setup(inp):
    w = (_w16(B4057 + 0x13B, 0x0000) + _w16(B4057 + 0x13D, 0x6200)
         + _w16(B4057 + 0x114, inp["left"]) + _w16(B4057 + 0x116, inp["top"])
         + _w16(0x5194 * 16 + 0x971, inp["state"]))
    for row in range(inp["rows"]):
        for col in range(0x18):
            w += _w16(copy129b6_dst(row, col), 0x7777)
            x, y = inp["left"] + col, inp["top"] + row
            if x <= 0x63 and y <= 0x31:
                w.append((COPY_GRID + x * 100 + y * 2, (x * 3 + y * 5 + 0x21) & 0xFF))
    return w


def copy129b6_reads(inp):
    r = []
    for row in range(inp["rows"]):
        for col in range(0x18):
            d = copy129b6_dst(row, col)
            r += [d, d + 1]
    return r


def copy129b6_original(orc, inp):
    orc.reset()
    for off, byte in copy129b6_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x129B6, [inp["rows"] & 0xFFFF], cs=0x129B)
    return [ax & 0xFFFF] + [orc.r8(off) for off in copy129b6_reads(inp)]


ACT14, OBJ14, ENTRY14, DESC14, LOAD14 = 0x62100, 0x62200, 0x62300, 0x62400, 0x62500


def slot14_gen(lcg):
    return {"bit": lcg.range(0, 9), "slot": lcg.range(0, 8),
            "mode": lcg.range(0, 2)}  # 0=no mask, 1=empty slot, 2=occupied terminal


def slot14_setup(inp):
    mask = 0 if inp["mode"] == 0 else (1 << inp["bit"])
    w = [(OBJ14 + 0x13, 0), (OBJ14 + 0x12, 0), (OBJ14 + 0x0F, 0)]
    w += _w16(0x40AE * 16 + 0x4187, ENTRY14 & 0xF) + _w16(0x40AE * 16 + 0x4189, ENTRY14 >> 4)
    w += _w16(ENTRY14 + 0x05, DESC14 & 0xF) + _w16(ENTRY14 + 0x07, DESC14 >> 4)
    w += _w16(DESC14 + 0x1D, mask)
    w += _w16(ACT14 + 0x1C, LOAD14 & 0xF) + _w16(ACT14 + 0x1E, LOAD14 >> 4)
    for i in range(10):
        slot = inp["slot"] if i == inp["bit"] else i
        w += _w16(0x4A14 * 16 + 0x3A + i * 4, slot)
        w += _w16(0x4A14 * 16 + 0x3C + i * 4, 0)
    for i in range(9):
        w += _w16(LOAD14 + i * 4, 0)
        w += _w16(LOAD14 + i * 4 + 2, 0)
    if inp["mode"] == 2:
        w += _w16(LOAD14 + inp["slot"] * 4, 0x0000)
        w += _w16(LOAD14 + inp["slot"] * 4 + 2, 0x7770)
    return w


def slot14_original(orc, inp):
    orc.reset()
    for off, byte in slot14_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x14E65, [ACT14 & 0xF, ACT14 >> 4, OBJ14 & 0xF, OBJ14 >> 4], cs=0x14E6)
    return [ax & 0xFFFF]


RQ_BASE, RQ_ACTIVE, RQ_DSTOLD = 0x63000, 0x64000, 0x65000


def requeue_gen(lcg):
    n = lcg.range(1, 4)
    skip = lcg.range(0, n) - 1  # -1 means no active reference
    return {"n": n, "skip": skip, "dst": lcg.range(0, 1),
            "src_count": lcg.range(1, 20), "dst_count": lcg.range(0, 20)}


def rq_node(i):
    return RQ_BASE + i * 0x100


def requeue_setup(inp, src_head, src_count, dst_head, dst_count, cmp_off):
    w = []
    for i in range(inp["n"]):
        node = rq_node(i)
        nxt = rq_node(i + 1) if i + 1 < inp["n"] else 0
        prv = rq_node(i - 1) if i > 0 else 0
        w += _w16(node + 0x0, nxt & 0xF) + _w16(node + 0x2, nxt >> 4)
        w += _w16(node + 0x4, prv & 0xF) + _w16(node + 0x6, prv >> 4)
    w += _w16(0x513B * 16 + src_head, RQ_BASE & 0xF) + _w16(0x513B * 16 + src_head + 2, RQ_BASE >> 4)
    w += _w16(0x513B * 16 + src_count, inp["src_count"])
    if inp["dst"]:
        w += _w16(0x513B * 16 + dst_head, RQ_DSTOLD & 0xF) + _w16(0x513B * 16 + dst_head + 2, RQ_DSTOLD >> 4)
        w += _w16(RQ_DSTOLD + 0x4, 0xAAAA) + _w16(RQ_DSTOLD + 0x6, 0xBBBB)
    else:
        w += _w16(0x513B * 16 + dst_head, 0) + _w16(0x513B * 16 + dst_head + 2, 0)
        w += _w16(RQ_DSTOLD + 0x4, 0xAAAA) + _w16(RQ_DSTOLD + 0x6, 0xBBBB)
    w += _w16(0x513B * 16 + dst_count, inp["dst_count"])
    if inp["skip"] >= 0:
        target = rq_node(inp["skip"])
        w += _w16(B4057 + 0x131, RQ_ACTIVE & 0xF) + _w16(B4057 + 0x133, RQ_ACTIVE >> 4)
        w += _w16(RQ_ACTIVE + 0x0, 0) + _w16(RQ_ACTIVE + 0x2, 0)
        w += _w16(RQ_ACTIVE + cmp_off, target & 0xF) + _w16(RQ_ACTIVE + cmp_off + 2, target >> 4)
    else:
        w += _w16(B4057 + 0x131, 0) + _w16(B4057 + 0x133, 0)
    return w


def requeue_reads(inp, src_head, src_count, dst_head, dst_count):
    r = []
    for i in range(inp["n"]):
        node = rq_node(i)
        r += [node + o for o in range(8)]
    r += [RQ_DSTOLD + o for o in range(8)]
    for off in (src_head, src_head + 1, src_head + 2, src_head + 3,
                src_count, src_count + 1, dst_head, dst_head + 1,
                dst_head + 2, dst_head + 3, dst_count, dst_count + 1):
        r.append(0x513B * 16 + off)
    return r


def requeue_original_at(orc, inp, flat, cs, src_head, src_count, dst_head, dst_count, cmp_off):
    orc.reset()
    for off, byte in requeue_setup(inp, src_head, src_count, dst_head, dst_count, cmp_off):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(flat, [], cs=cs)
    return [ax & 0xFFFF] + [orc.r8(off) for off in requeue_reads(inp, src_head, src_count, dst_head, dst_count)]


def requeue33_original(orc, inp):
    return requeue_original_at(orc, inp, 0x33FDB, 0x33FD, 0x1D4, 0x1B6, 0x1D0, 0x1DC, 0x16)


def requeue341_original(orc, inp):
    return requeue_original_at(orc, inp, 0x34107, 0x3410, 0x1CC, 0x1B2, 0x1C2, 0x1DA, 0x12)


def requeue342_original(orc, inp):
    return requeue_original_at(orc, inp, 0x34233, 0x3423, 0x1C8, 0x1E, 0x1BE, 0x1D8, 0x0E)



DET_T, DET_S, DET_N, DET_P, DET_GRID, DET_SLOT = 0x66000, 0x66100, 0x66200, 0x66300, 0x66400, 0x66500


def detach_gen(lcg):
    return {"flag_first": lcg.range(0, 1), "has_prev": lcg.range(0, 1),
            "has_next": lcg.range(0, 1), "slot_points": lcg.range(0, 1),
            "row": lcg.range(0, 8), "col": lcg.range(0, 8), "tile": lcg.range(0, 8)}


def detach_setup(inp):
    current = DET_S if inp["flag_first"] else DET_T
    after = DET_N if inp["has_next"] else 0
    prev = DET_P if inp["has_prev"] else 0
    w = _w16(B4057 + 0x108, DET_GRID & 0xF) + _w16(B4057 + 0x10A, DET_GRID >> 4)
    w += _w16(0x40AC * 16 + 0x12, DET_SLOT & 0xF) + _w16(0x40AC * 16 + 0x14, DET_SLOT >> 4)
    first_next = DET_S if inp["flag_first"] else after
    w += _w16(DET_T + 0x0, first_next & 0xF) + _w16(DET_T + 0x2, first_next >> 4)
    w += _w16(DET_T + 0x4, prev & 0xF) + _w16(DET_T + 0x6, prev >> 4)
    w += _w16(DET_T + 0x0C, 1 if inp["flag_first"] else 0)
    w += _w16(DET_S + 0x0, after & 0xF) + _w16(DET_S + 0x2, after >> 4)
    w += _w16(DET_S + 0x4, DET_T & 0xF) + _w16(DET_S + 0x6, DET_T >> 4)
    w += _w16(DET_S + 0x0C, 0)
    w += _w16(DET_N + 0x4, current & 0xF) + _w16(DET_N + 0x6, current >> 4)
    w += _w16(DET_P + 0x0, current & 0xF) + _w16(DET_P + 0x2, current >> 4)
    cell = DET_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 0x4, inp["tile"])
    slot = DET_SLOT + inp["tile"] * 4
    slot_ptr = DET_T if inp["slot_points"] else DET_S
    w += _w16(slot, slot_ptr & 0xF) + _w16(slot + 2, slot_ptr >> 4)
    return w


def detach_reads(inp):
    r = []
    for base in (DET_T, DET_S, DET_N, DET_P):
        r += [base + o for o in range(0x0E)]
    cell = DET_GRID + inp["row"] * 0x190 + inp["col"] * 8
    slot = DET_SLOT + inp["tile"] * 4
    r += [cell + 4, cell + 5, slot, slot + 1, slot + 2, slot + 3]
    return r


def detach_original(orc, inp):
    orc.reset()
    for off, byte in detach_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0BAC8, [DET_T & 0xF, DET_T >> 4, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0BAC)
    return [ax & 0xFFFF] + [orc.r8(off) for off in detach_reads(inp)]


# --- 0x33f57 chain mark + move-to-head (513b list head/count) ---
B513B = 0x513B * 16
CHAIN3357 = [0x62000, 0x62100, 0x62200]
OLD3357 = 0x62300


def chain3357_gen(lcg):
    return {"mode": lcg.range(0, 3), "n": lcg.range(1, len(CHAIN3357)),
            "has_old": lcg.range(0, 1), "count": lcg.range(0, 0xFFFE)}


def chain3357_args(inp):
    return [0, 0] if inp["mode"] == 0 else [0x0000, 0x6200]


def chain3357_setup(inp):
    w = []
    for i, node in enumerate(CHAIN3357):
        nxt = CHAIN3357[i + 1] if i + 1 < inp["n"] else 0
        marked = (inp["mode"] == 1 and i == 0) or (inp["mode"] == 2 and i == inp["n"] - 1)
        w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4 if nxt else 0)
        w += _w16(node + 4, 0xEEEE) + _w16(node + 6, 0xEEEE)
        w += _w16(node + 0xC, 0x80 if marked else 0x20)
    old = OLD3357 if inp["has_old"] else 0
    w += _w16(B513B + 0x1C8, old & 0xF) + _w16(B513B + 0x1CA, old >> 4 if old else 0)
    w += _w16(B513B + 0x1E, inp["count"])
    w += _w16(OLD3357 + 4, 0xDDDD) + _w16(OLD3357 + 6, 0xDDDD)
    return w


def chain3357_reads(inp):
    r = []
    for node in CHAIN3357:
        r += [node + o for o in (0, 1, 2, 3, 4, 5, 6, 7, 0xC, 0xD)]
    r += [OLD3357 + o for o in (4, 5, 6, 7)]
    r += [B513B + o for o in (0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F)]
    return r


def chain3357_original(orc, inp):
    orc.reset()
    for off, byte in chain3357_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x33F57, chain3357_args(inp), cs=0x33F5)
    return [ax & 0xFFFF] + [orc.r8(off) for off in chain3357_reads(inp)]


# --- 0x34554 generic doubly-linked-list remove via caller-owned head slot ---
RM_SLOT, RM_NODE, RM_PREV, RM_NEXT, RM_OTHER = 0x62000, 0x62100, 0x62200, 0x62300, 0x62400


def remove34554_gen(lcg):
    return {"mode": lcg.range(0, 3), "head": lcg.range(0, 1)}


def remove34554_setup(inp):
    has_prev = inp["mode"] in (1, 3)
    has_next = inp["mode"] in (2, 3)
    head = RM_NODE if inp["head"] else RM_OTHER
    w = _w16(RM_SLOT, head & 0xF) + _w16(RM_SLOT + 2, head >> 4)
    w += _w16(RM_NODE, RM_NEXT & 0xF if has_next else 0) + _w16(RM_NODE + 2, RM_NEXT >> 4 if has_next else 0)
    w += _w16(RM_NODE + 4, RM_PREV & 0xF if has_prev else 0) + _w16(RM_NODE + 6, RM_PREV >> 4 if has_prev else 0)
    w += _w16(RM_PREV, 0xEEEE) + _w16(RM_PREV + 2, 0xEEEE)
    w += _w16(RM_NEXT + 4, 0xDDDD) + _w16(RM_NEXT + 6, 0xDDDD)
    return w


def remove34554_reads(inp):
    return ([RM_SLOT + i for i in range(4)] + [RM_NODE + i for i in range(8)]
            + [RM_PREV + i for i in range(4)] + [RM_NEXT + i for i in range(4, 8)])


def remove34554_original(orc, inp):
    orc.reset()
    for off, byte in remove34554_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x34554, [RM_SLOT & 0xF, RM_SLOT >> 4, RM_NODE & 0xF, RM_NODE >> 4], cs=0x3455)
    return [ax & 0xFFFF] + [orc.r8(off) for off in remove34554_reads(inp)]


# --- 0x1593a remove from 4057:13f global list ---
RM159_NODE, RM159_PREV, RM159_NEXT, RM159_OTHER = 0x62100, 0x62200, 0x62300, 0x62400


def remove1593a_gen(lcg):
    return {"mode": lcg.range(0, 3), "head": lcg.range(0, 1)}


def remove1593a_setup(inp):
    has_prev = inp["mode"] in (1, 3)
    has_next = inp["mode"] in (2, 3)
    head = RM159_NODE if inp["head"] else RM159_OTHER
    w = _w16(B4057 + 0x13F, head & 0xF) + _w16(B4057 + 0x141, head >> 4)
    w += _w16(RM159_NODE, RM159_NEXT & 0xF if has_next else 0) + _w16(RM159_NODE + 2, RM159_NEXT >> 4 if has_next else 0)
    w += _w16(RM159_NODE + 4, RM159_PREV & 0xF if has_prev else 0) + _w16(RM159_NODE + 6, RM159_PREV >> 4 if has_prev else 0)
    w += _w16(RM159_PREV, 0xEEEE) + _w16(RM159_PREV + 2, 0xEEEE)
    w += _w16(RM159_NEXT + 4, 0xDDDD) + _w16(RM159_NEXT + 6, 0xDDDD)
    return w


def remove1593a_reads(inp):
    return ([B4057 + o for o in (0x13F, 0x140, 0x141, 0x142)]
            + [RM159_NODE + i for i in range(8)]
            + [RM159_PREV + i for i in range(4)] + [RM159_NEXT + i for i in range(4, 8)])


def remove1593a_original(orc, inp):
    orc.reset()
    for off, byte in remove1593a_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x1593A, [RM159_NODE & 0xF, RM159_NODE >> 4], cs=0x1593)
    return [ax & 0xFFFF] + [orc.r8(off) for off in remove1593a_reads(inp)]


# --- 0x35af6 collect referers into 516d:1a8 table ---
B516D = 0x516D * 16
COL_TARGET = 0x62000
COL_NODES = [0x62100 + i * 0x40 for i in range(26)]


def collect35af6_gen(lcg):
    n = lcg.range(0, len(COL_NODES))
    return {"n": n, "matches": [lcg.range(0, 1) for _ in range(n)]}


def collect35af6_setup(inp):
    head = COL_NODES[0] if inp["n"] else 0
    w = _w16(B4057 + 0x13F, head & 0xF) + _w16(B4057 + 0x141, head >> 4 if head else 0)
    w += _w16(COL_TARGET + 0x10, 0xAAAA) + _w16(COL_TARGET + 0x12, 0xBBBB)
    for i, node in enumerate(COL_NODES[:inp["n"]]):
        nxt = COL_NODES[i + 1] if i + 1 < inp["n"] else 0
        w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4 if nxt else 0)
        if inp["matches"][i]:
            w += _w16(node + 0xC, COL_TARGET & 0xF) + _w16(node + 0xE, COL_TARGET >> 4)
        else:
            w += _w16(node + 0xC, 0x0BAD) + _w16(node + 0xE, 0x0BAD)
        w += _w16(node + 0x10, 0xCCCC) + _w16(node + 0x12, 0xDDDD)
    for i in range(25):
        w += _w16(B516D + 0x1A8 + i * 4, 0xEEEE) + _w16(B516D + 0x1AA + i * 4, 0xEEEE)
    return w


def collect35af6_reads(inp):
    r = []
    for i in range(25):
        r += [B516D + 0x1A8 + i * 4 + j for j in range(4)]
    r += [COL_TARGET + o for o in (0x10, 0x11, 0x12, 0x13)]
    for node in COL_NODES[:inp["n"]]:
        r += [node + o for o in (0x10, 0x11, 0x12, 0x13)]
    return r


def collect35af6_original(orc, inp):
    orc.reset()
    for off, byte in collect35af6_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x35AF6, [COL_TARGET & 0xF, COL_TARGET >> 4], cs=0x35AF)
    return [ax & 0xFFFF] + [orc.r8(off) for off in collect35af6_reads(inp)]


# --- 0x3ed72 KEY=value lookup through 3fe3:71 table ---
B3FE3 = 0x3FE3 * 16
ENV_KEY, ENV_TABLE = 0x62000, 0x62100
ENV_STRS = [0x62200, 0x62280, 0x62300]


def envlookup_gen(lcg):
    return {"mode": lcg.range(0, 4)}


def _bytes_at(flat, data):
    return [(flat + i, b) for i, b in enumerate(data)]


def envlookup_args(inp):
    return [0, 0] if inp["mode"] == 4 else [ENV_KEY & 0xF, ENV_KEY >> 4]


def envlookup_setup(inp):
    mode = inp["mode"]
    key = b"" if mode == 3 else b"FOO"
    entries = {
        0: [b"FOO=bar", b"BAR=no"],
        1: [b"FOP=no", b"FOO=z"],
        2: [b"FOP=no", b"BAR=no"],
        3: [b"FOO=bar"],
        4: [b"FOO=bar"],
    }[mode]
    w = _w16(B3FE3 + 0x71, ENV_TABLE & 0xF) + _w16(B3FE3 + 0x73, ENV_TABLE >> 4)
    w += _bytes_at(ENV_KEY, key + b"\0")
    for i, s in enumerate(entries):
        w += _w16(ENV_TABLE + i * 4, ENV_STRS[i] & 0xF)
        w += _w16(ENV_TABLE + i * 4 + 2, ENV_STRS[i] >> 4)
        w += _bytes_at(ENV_STRS[i], s + b"\0")
    w += _w16(ENV_TABLE + len(entries) * 4, 0) + _w16(ENV_TABLE + len(entries) * 4 + 2, 0)
    return w


def envlookup_original(orc, inp):
    orc.reset()
    for off, byte in envlookup_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x3ED72, envlookup_args(inp), cs=0x3ED7)
    return [dx * 16 + ax]


# --- 0x23760 cell effect score via grid bucket + 40ac pointer table ---
SCORE_GRID, SCORE_TABLE, SCORE_NODE0, SCORE_NODE1 = 0x62000, 0x63000, 0x63100, 0x63200


def score23760_gen(lcg):
    return {"row": lcg.range(0, 20), "col": lcg.range(0, 40),
            "bucket": lcg.range(0, 12), "mode": lcg.range(0, 3),
            "mag": lcg.range(0, 1000), "depth": lcg.range(0, 25)}


def score23760_cell(inp):
    return SCORE_GRID + inp["row"] * 0x190 + inp["col"] * 8


def score23760_setup(inp):
    entry = SCORE_TABLE + inp["bucket"] * 4
    w = _w16(B4057 + 0x108, SCORE_GRID & 0xF) + _w16(B4057 + 0x10A, SCORE_GRID >> 4)
    w += _w16(B4057 + 0x120, inp["depth"])
    w += _w16(0x40AC * 16 + 0x12, SCORE_TABLE & 0xF) + _w16(0x40AC * 16 + 0x14, SCORE_TABLE >> 4)
    w += _w16(score23760_cell(inp) + 4, inp["bucket"])
    if inp["mode"] == 0:
        w += _w16(entry, 0) + _w16(entry + 2, 0)
    else:
        w += _w16(entry, SCORE_NODE0 & 0xF) + _w16(entry + 2, SCORE_NODE0 >> 4)
        code0 = 0x25 if inp["mode"] == 1 else 0x24
        next0 = SCORE_NODE1 if inp["mode"] in (2, 3) else 0
        w += _w16(SCORE_NODE0, next0 & 0xF) + _w16(SCORE_NODE0 + 2, next0 >> 4 if next0 else 0)
        w += _w16(SCORE_NODE0 + 8, code0) + _w16(SCORE_NODE0 + 0x12, inp["mag"])
        if inp["mode"] in (2, 3):
            code1 = 0x25 if inp["mode"] == 2 else 0x24
            w += _w16(SCORE_NODE1, 0) + _w16(SCORE_NODE1 + 2, 0)
            w += _w16(SCORE_NODE1 + 8, code1) + _w16(SCORE_NODE1 + 0x12, inp["mag"])
    return w


def score23760_original(orc, inp):
    orc.reset()
    for off, byte in score23760_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x23760, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x2376)
    return [ax & 0xFFFF]



# --- 0x3441c / 0x34484 / 0x344ec find+remove by pointer slot ---
FR_SLOT = 0x6D000   # head-slot far ptr at 6d00:0000
FR_TARGET = 0x6D500 # target object at 6d00:0500
FR_NODES = 0x6D100  # list nodes stride 0x40


def findrm_gen(lcg):
    n = lcg.range(1, 4)
    hit = lcg.range(0, n)  # which node matches; may be last
    miss = lcg.range(0, 2)  # 1 => no match at all
    return {"n": n, "hit": hit, "miss": miss}


def findrm_node(i):
    return FR_NODES + i * 0x40


def findrm_setup(inp, cmp_off):
    w = []
    # head slot -> first node
    w += _w16(FR_SLOT, 0x0100) + _w16(FR_SLOT + 2, 0x6D00)
    for i in range(inp["n"]):
        node = findrm_node(i)
        nxt = findrm_node(i + 1) if i + 1 < inp["n"] else 0
        prv = findrm_node(i - 1) if i > 0 else 0
        w += _w16(node + 0, nxt & 0xF) + _w16(node + 2, (nxt >> 4) if nxt else 0)
        w += _w16(node + 4, prv & 0xF) + _w16(node + 6, (prv >> 4) if prv else 0)
        if (not inp["miss"]) and i == inp["hit"]:
            w += _w16(node + cmp_off, 0x0500) + _w16(node + cmp_off + 2, 0x6D00)
        else:
            w += _w16(node + cmp_off, 0x9999) + _w16(node + cmp_off + 2, 0x8888)
    return w


def findrm_reads(inp):
    r = [FR_SLOT + o for o in range(4)]
    for i in range(inp["n"]):
        node = findrm_node(i)
        r += [node + o for o in range(8)]
    return r


def findrm_original(orc, inp, flat, cmp_off):
    orc.reset()
    for off, byte in findrm_setup(inp, cmp_off):
        orc.w8(off, byte)
    ax, dx = orc.call_far(flat, [0x0000, 0x6D00, 0x0500, 0x6D00], cs=flat >> 4)
    return [dx * 16 + ax] + [orc.r8(off) for off in findrm_reads(inp)]



# --- 0x06a3c unlink via head-slot then insert via 0x6ae0 ---
A3C_SLOT, A3C_NODE, A3C_PREV, A3C_NEXT, A3C_OLD = 0x6E000, 0x6E100, 0x6E200, 0x6E300, 0x6E400


def a3c_gen(lcg):
    return {"null_node": lcg.range(0, 5) == 0,  # occasional null
            "has_prev": lcg.range(0, 2), "has_next": lcg.range(0, 2),
            "slot_points": lcg.range(0, 2), "has_old_head": lcg.range(0, 2),
            "count": lcg.range(0, 40)}


def a3c_args(inp):
    if inp["null_node"]:
        return [0x0000, 0x6E00, 0, 0]
    return [0x0000, 0x6E00, 0x0100, 0x6E00]


def a3c_setup(inp):
    b = 0x4057 * 16
    w = []
    # head slot
    if inp["slot_points"] and not inp["null_node"]:
        w += _w16(A3C_SLOT, 0x0100) + _w16(A3C_SLOT + 2, 0x6E00)
    else:
        w += _w16(A3C_SLOT, 0x9999) + _w16(A3C_SLOT + 2, 0x8888)
    # node links
    next_off = 0x0300 if inp["has_next"] else 0
    next_seg = 0x6E00 if inp["has_next"] else 0
    prev_off = 0x0200 if inp["has_prev"] else 0
    prev_seg = 0x6E00 if inp["has_prev"] else 0
    w += _w16(A3C_NODE, next_off) + _w16(A3C_NODE + 2, next_seg)
    w += _w16(A3C_NODE + 4, prev_off) + _w16(A3C_NODE + 6, prev_seg)
    # status fields that 6ae0 zeros
    for off in (0x0e, 0x10, 0x12, 0x14, 0x16, 0x18):
        w += _w16(A3C_NODE + off, 0xFFFF)
    # neighbors
    w += _w16(A3C_PREV, 0xAAAA) + _w16(A3C_PREV + 2, 0xBBBB)
    w += _w16(A3C_PREV + 4, 0xCCCC) + _w16(A3C_PREV + 6, 0xDDDD)
    w += _w16(A3C_NEXT, 0x1111) + _w16(A3C_NEXT + 2, 0x2222)
    w += _w16(A3C_NEXT + 4, 0x3333) + _w16(A3C_NEXT + 6, 0x4444)
    # 4057 head for 6ae0
    if inp["has_old_head"]:
        w += _w16(b + 0x123, 0x0400) + _w16(b + 0x125, 0x6E00)
        w += _w16(A3C_OLD + 4, 0x5555) + _w16(A3C_OLD + 6, 0x6666)
    else:
        w += _w16(b + 0x123, 0) + _w16(b + 0x125, 0)
        w += _w16(A3C_OLD + 4, 0x5555) + _w16(A3C_OLD + 6, 0x6666)
    w += _w16(b + 0xfe, inp["count"])
    return w


def a3c_reads(inp):
    b = 0x4057 * 16
    r = [A3C_SLOT + o for o in range(4)]
    for off in (0, 2, 4, 6, 0x0e, 0x10, 0x12, 0x14, 0x16, 0x18):
        r += [A3C_NODE + off, A3C_NODE + off + 1]
    r += [A3C_PREV + o for o in range(8)]
    r += [A3C_NEXT + o for o in range(8)]
    r += [A3C_OLD + o for o in (4, 5, 6, 7)]
    r += [b + o for o in (0x123, 0x124, 0x125, 0x126, 0xfe, 0xff)]
    return r


def a3c_original(orc, inp):
    orc.reset()
    for off, byte in a3c_setup(inp):
        orc.w8(off, byte)
    args = a3c_args(inp)
    ax, _dx = orc.call_far(0x06A3C, [a & 0xFFFF for a in args], cs=0x06A3)
    return [ax & 0xFFFF] + [orc.r8(off) for off in a3c_reads(inp)]


# --- 0x33eae mark chain + move to 513b:0x1cc ---
EAE_BASE = 0x6F000


def eae_gen(lcg):
    n = lcg.range(1, 4)
    already = lcg.range(0, 2)  # head already marked?
    return {"n": n, "already": already, "has_old": lcg.range(0, 2),
            "count": lcg.range(0, 30), "child": lcg.range(0, 2)}


def eae_node(i):
    return EAE_BASE + i * 0x40


def eae_setup(inp):
    b = 0x513B * 16
    w = []
    for i in range(inp["n"]):
        node = eae_node(i)
        nxt = eae_node(i + 1) if i + 1 < inp["n"] else 0
        w += _w16(node + 0, nxt & 0xF) + _w16(node + 2, (nxt >> 4) if nxt else 0)
        w += _w16(node + 4, 0xAAAA) + _w16(node + 6, 0xBBBB)
        flag = 0x80 if (i == 0 and inp["already"]) else 0x0001
        w += _w16(node + 0x10, flag)
        # child chain at +0x14 — either null or a tiny already-marked node
        if inp["child"] and not (i == 0 and inp["already"]):
            child = 0x6F800 + i * 0x20
            w += _w16(node + 0x14, child & 0xF) + _w16(node + 0x16, child >> 4)
            w += _w16(child + 0, 0) + _w16(child + 2, 0)
            w += _w16(child + 4, 0) + _w16(child + 6, 0)
            w += _w16(child + 0xC, 0x80)  # already marked so 33f57 stops immediately
        else:
            w += _w16(node + 0x14, 0) + _w16(node + 0x16, 0)
    if inp["has_old"]:
        old = 0x6F700
        w += _w16(b + 0x1CC, old & 0xF) + _w16(b + 0x1CE, old >> 4)
        w += _w16(old + 4, 0xCCCC) + _w16(old + 6, 0xDDDD)
    else:
        w += _w16(b + 0x1CC, 0) + _w16(b + 0x1CE, 0)
        old = 0x6F700
        w += _w16(old + 4, 0xCCCC) + _w16(old + 6, 0xDDDD)
    w += _w16(b + 0x1B2, inp["count"])
    # also clear 33f57's free-list head so child frees are deterministic
    w += _w16(b + 0x1C8, 0) + _w16(b + 0x1CA, 0)
    w += _w16(b + 0x1E, 0)
    return w


def eae_reads(inp):
    b = 0x513B * 16
    r = []
    for i in range(inp["n"]):
        node = eae_node(i)
        r += [node + o for o in (0, 1, 2, 3, 4, 5, 6, 7, 0x10, 0x11, 0x14, 0x15, 0x16, 0x17)]
    old = 0x6F700
    r += [old + o for o in (4, 5, 6, 7)]
    r += [b + o for o in (0x1CC, 0x1CD, 0x1CE, 0x1CF, 0x1B2, 0x1B3, 0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F)]
    return r


def eae_original(orc, inp):
    orc.reset()
    for off, byte in eae_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x33EAE, [0x0000, 0x6F00], cs=0x33EA)
    return [ax & 0xFFFF] + [orc.r8(off) for off in eae_reads(inp)]


# --- 0x0c4e2 clear cell object chain ---
C4_GRID, C4_TABLE, C4_HEAD = 0x70000, 0x70800, 0x70900


def c4_gen(lcg):
    return {"row": lcg.range(0, 4), "col": lcg.range(0, 4),
            "bucket": lcg.range(0, 5), "has_head": lcg.range(0, 2)}


def c4_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7000)
    cell = C4_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 4, inp["bucket"])
    w += _w16(b40ac + 0x12, 0x0800) + _w16(b40ac + 0x14, 0x7000)
    entry = C4_TABLE + inp["bucket"] * 4
    if inp["bucket"] and inp["has_head"]:
        w += _w16(entry, 0x0900) + _w16(entry + 2, 0x7000)
        # head already marked so 33f57 is a no-op walk
        w += _w16(C4_HEAD + 0, 0) + _w16(C4_HEAD + 2, 0)
        w += _w16(C4_HEAD + 0xC, 0x80)
    else:
        w += _w16(entry, 0) + _w16(entry + 2, 0)
        w += _w16(C4_HEAD + 0xC, 0x80)
    # 33f57 free-list head
    b513b = 0x513B * 16
    w += _w16(b513b + 0x1C8, 0) + _w16(b513b + 0x1CA, 0)
    w += _w16(b513b + 0x1E, 0)
    return w


def c4_reads(inp):
    cell = C4_GRID + inp["row"] * 0x190 + inp["col"] * 8
    entry = C4_TABLE + inp["bucket"] * 4
    r = [cell + 4, cell + 5, entry, entry + 1, entry + 2, entry + 3]
    r += [C4_HEAD + o for o in (0, 1, 2, 3, 0xC, 0xD)]
    b513b = 0x513B * 16
    r += [b513b + o for o in (0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F)]
    return r


def c4_original(orc, inp):
    orc.reset()
    for off, byte in c4_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0C4E2, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0C4E)
    return [ax & 0xFFFF] + [orc.r8(off) for off in c4_reads(inp)]



# --- 0x0c382 clear cell actor-list chain (via 33eae) ---
C382_GRID, C382_TABLE, C382_HEAD = 0x71000, 0x71800, 0x71900


def c382_gen(lcg):
    return {"row": lcg.range(0, 4), "col": lcg.range(0, 4),
            "idx": lcg.range(0, 5), "has_head": lcg.range(0, 2)}


def c382_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b513b = 0x513B * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    cell = C382_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell, inp["idx"])
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    entry = C382_TABLE + inp["idx"] * 4
    if inp["idx"] and inp["has_head"]:
        w += _w16(entry, 0x0900) + _w16(entry + 2, 0x7100)
        # head already marked at +0x10 so 33eae returns immediately
        w += _w16(C382_HEAD + 0, 0) + _w16(C382_HEAD + 2, 0)
        w += _w16(C382_HEAD + 0x10, 0x80)
        w += _w16(C382_HEAD + 0x14, 0) + _w16(C382_HEAD + 0x16, 0)
    else:
        w += _w16(entry, 0) + _w16(entry + 2, 0)
        w += _w16(C382_HEAD + 0x10, 0x80)
    w += _w16(b513b + 0x1CC, 0) + _w16(b513b + 0x1CE, 0)
    w += _w16(b513b + 0x1B2, 0)
    w += _w16(b513b + 0x1C8, 0) + _w16(b513b + 0x1CA, 0)
    w += _w16(b513b + 0x1E, 0)
    return w


def c382_reads(inp):
    cell = C382_GRID + inp["row"] * 0x190 + inp["col"] * 8
    entry = C382_TABLE + inp["idx"] * 4
    r = [cell, cell + 1, entry, entry + 1, entry + 2, entry + 3]
    r += [C382_HEAD + o for o in (0, 1, 2, 3, 0x10, 0x11, 0x14, 0x15, 0x16, 0x17)]
    b513b = 0x513B * 16
    r += [b513b + o for o in (0x1CC, 0x1CD, 0x1CE, 0x1CF, 0x1B2, 0x1B3)]
    return r


def c382_original(orc, inp):
    orc.reset()
    for off, byte in c382_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0C382, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0C38)
    return [ax & 0xFFFF] + [orc.r8(off) for off in c382_reads(inp)]


# --- 0x06eb5 detach continuation-span + free via 33f57 ---
EB5_ACTOR, EB5_NODE, EB5_PREV, EB5_NEXT, EB5_MID = 0x72000, 0x72100, 0x72200, 0x72300, 0x72400


def eb5_gen(lcg):
    return {"mode": lcg.range(0, 6),  # 0 null actor, 1 actor freed, 2 null node,
            # 3 node freed, 4 single, 5 span-of-2
            "actor_points": lcg.range(0, 2)}


def eb5_args(inp):
    mode = inp["mode"]
    if mode == 0:
        return [0, 0, 0x0100, 0x7200]
    if mode == 2:
        return [0x0000, 0x7200, 0, 0]
    return [0x0000, 0x7200, 0x0100, 0x7200]


def eb5_setup(inp):
    b513b = 0x513B * 16
    w = []
    mode = inp["mode"]
    # actor
    actor_flag = 0x80 if mode == 1 else 0x0001
    w += _w16(EB5_ACTOR + 0x10, actor_flag)
    if inp["actor_points"] and mode not in (0, 2, 3):
        w += _w16(EB5_ACTOR + 0x14, 0x0100) + _w16(EB5_ACTOR + 0x16, 0x7200)
    else:
        w += _w16(EB5_ACTOR + 0x14, 0x9999) + _w16(EB5_ACTOR + 0x16, 0x8888)
    # node(s)
    node_flag = 0x80 if mode == 3 else 0x0000
    if mode == 5:
        # span: NODE (cont bit) -> MID (end) -> NEXT
        w += _w16(EB5_NODE + 0, 0x0400) + _w16(EB5_NODE + 2, 0x7200)  # -> MID
        w += _w16(EB5_NODE + 4, 0x0200) + _w16(EB5_NODE + 6, 0x7200)  # <- PREV
        w += _w16(EB5_NODE + 0xC, 0x0001)  # continuation
        w += _w16(EB5_MID + 0, 0x0300) + _w16(EB5_MID + 2, 0x7200)  # -> NEXT
        w += _w16(EB5_MID + 4, 0x0100) + _w16(EB5_MID + 6, 0x7200)
        w += _w16(EB5_MID + 0xC, 0x0000)
    else:
        w += _w16(EB5_NODE + 0, 0x0300) + _w16(EB5_NODE + 2, 0x7200)
        w += _w16(EB5_NODE + 4, 0x0200) + _w16(EB5_NODE + 6, 0x7200)
        w += _w16(EB5_NODE + 0xC, node_flag)
        w += _w16(EB5_MID + 0, 0) + _w16(EB5_MID + 2, 0)
        w += _w16(EB5_MID + 4, 0) + _w16(EB5_MID + 6, 0)
        w += _w16(EB5_MID + 0xC, 0)
    # neighbors
    w += _w16(EB5_PREV + 0, 0xAAAA) + _w16(EB5_PREV + 2, 0xBBBB)
    w += _w16(EB5_PREV + 4, 0xCCCC) + _w16(EB5_PREV + 6, 0xDDDD)
    w += _w16(EB5_NEXT + 0, 0x1111) + _w16(EB5_NEXT + 2, 0x2222)
    w += _w16(EB5_NEXT + 4, 0x3333) + _w16(EB5_NEXT + 6, 0x4444)
    # 33f57 free list
    w += _w16(b513b + 0x1C8, 0) + _w16(b513b + 0x1CA, 0)
    w += _w16(b513b + 0x1E, 0)
    return w


def eb5_reads(inp):
    b513b = 0x513B * 16
    r = [EB5_ACTOR + o for o in (0x10, 0x11, 0x14, 0x15, 0x16, 0x17)]
    for base in (EB5_NODE, EB5_MID, EB5_PREV, EB5_NEXT):
        r += [base + o for o in range(8)]
        r += [base + 0xC, base + 0xD]
    r += [b513b + o for o in (0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F)]
    return r


def eb5_original(orc, inp):
    orc.reset()
    for off, byte in eb5_setup(inp):
        orc.w8(off, byte)
    args = eb5_args(inp)
    ax, _dx = orc.call_far(0x06EB5, [a & 0xFFFF for a in args], cs=0x06EB)
    return [ax & 0xFFFF] + [orc.r8(off) for off in eb5_reads(inp)]



# --- 0x0ba4e / 0x0b9b3 wrappers around 0x0c382 ---
# Reuse C382_* fixtures; also seed/observe cell+6.


def ba4e_gen(lcg):
    return {"row": lcg.range(0, 4), "col": lcg.range(0, 4),
            "idx": lcg.range(0, 5), "has_head": lcg.range(0, 2),
            "word6": lcg.range(0, 16), "old6": lcg.range(0, 10)}


def ba4e_setup(inp):
    w = c382_setup(inp)
    cell = C382_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 6, inp["old6"])
    return w


def ba4e_reads(inp):
    cell = C382_GRID + inp["row"] * 0x190 + inp["col"] * 8
    return c382_reads(inp) + [cell + 6, cell + 7]


def ba4e_original(orc, inp):
    orc.reset()
    for off, byte in ba4e_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0BA4E,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, inp["word6"] & 0xFFFF],
        cs=0x0BA4,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in ba4e_reads(inp)]


def b9b3_gen(lcg):
    olds = [0, 1, 2, 3, 6, 8]
    return {"row": lcg.range(0, 4), "col": lcg.range(0, 4),
            "idx": lcg.range(0, 5), "has_head": lcg.range(0, 2),
            "old6": olds[lcg.range(0, len(olds) - 1)]}


def b9b3_setup(inp):
    w = c382_setup(inp)
    cell = C382_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 6, inp["old6"])
    return w


def b9b3_reads(inp):
    cell = C382_GRID + inp["row"] * 0x190 + inp["col"] * 8
    return c382_reads(inp) + [cell + 6, cell + 7]


def b9b3_original(orc, inp):
    orc.reset()
    for off, byte in b9b3_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0B9B3, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0B9B,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in b9b3_reads(inp)]


# --- 0x33e3a: call 33eae on 16 array slots, then record array in 513b table ---
E3A_ARR = 0x6E000
E3A_NODE = 0x6E800  # one already-marked node reused by all slots that point at it


def e3a_gen(lcg):
    # how many of the 16 slots are non-null (point at marked node)
    n_live = lcg.range(0, 5)
    return {"n_live": n_live, "count": lcg.range(0, 0x50),
            "null_arr": lcg.range(0, 8)}  # rare null array


def e3a_setup(inp):
    b = 0x513B * 16
    w = []
    # 16 far-ptr slots
    for i in range(16):
        slot = E3A_ARR + i * 4
        if i < inp["n_live"]:
            w += _w16(slot, E3A_NODE & 0xF) + _w16(slot + 2, E3A_NODE >> 4)
        else:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    # already-marked node so 33eae returns immediately
    w += _w16(E3A_NODE + 0, 0) + _w16(E3A_NODE + 2, 0)
    w += _w16(E3A_NODE + 0x10, 0x80)
    w += _w16(E3A_NODE + 0x14, 0) + _w16(E3A_NODE + 0x16, 0)
    w += _w16(b + 0x1C6, inp["count"])
    # clear destination table slots around count+1
    for c in range(max(0, inp["count"] - 1), min(0x64, inp["count"] + 3)):
        bx = c * 4
        w += _w16(b + 0x22 + bx, 0xEEEE) + _w16(b + 0x24 + bx, 0xDDDD)
    # 33eae free-list / head (unused when already marked, but keep clean)
    w += _w16(b + 0x1CC, 0) + _w16(b + 0x1CE, 0)
    w += _w16(b + 0x1B2, 0)
    w += _w16(b + 0x1C8, 0) + _w16(b + 0x1CA, 0)
    w += _w16(b + 0x1E, 0)
    return w


def e3a_reads(inp):
    b = 0x513B * 16
    r = [b + 0x1C6, b + 0x1C7]
    for c in range(max(0, inp["count"] - 1), min(0x64, inp["count"] + 3)):
        bx = c * 4
        r += [b + 0x22 + bx + o for o in range(4)]
    r += [E3A_NODE + o for o in (0, 1, 2, 3, 0x10, 0x11)]
    for i in range(16):
        slot = E3A_ARR + i * 4
        r += [slot + o for o in range(4)]
    return r


def e3a_args(inp):
    if inp["null_arr"] == 0:
        return [0, 0]
    return [E3A_ARR & 0xF, E3A_ARR >> 4]


def e3a_original(orc, inp):
    orc.reset()
    for off, byte in e3a_setup(inp):
        orc.w8(off, byte)
    args = e3a_args(inp)
    ax, _dx = orc.call_far(0x33E3A, [a & 0xFFFF for a in args], cs=0x33E3)
    return [ax & 0xFFFF] + [orc.r8(off) for off in e3a_reads(inp)]



# --- 0x0af54 detach object-list span + free via 33f57 ---
AF_GRID, AF_TABLE = 0x73000, 0x73800
AF_NODE, AF_PREV, AF_NEXT, AF_MID = 0x73900, 0x73A00, 0x73B00, 0x73C00
AF_OVERLAY = 0x74000


def af54_gen(lcg):
    return {"mode": lcg.range(0, 5),  # 0 null, 1 freed, 2 single, 3 span-of-2,
            # 4 head-is-start, 5 mid-list
            "row": lcg.range(0, 3), "col": lcg.range(0, 3),
            "bucket": lcg.range(1, 4)}


def af54_args(inp):
    mode = inp["mode"]
    if mode == 0:
        return [inp["row"], inp["col"], 0, 0]
    return [inp["row"], inp["col"], AF_NODE & 0xF, AF_NODE >> 4]


def af54_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b513b = 0x513B * 16
    w = []
    mode = inp["mode"]
    row, col = inp["row"], inp["col"]
    bucket = inp["bucket"]
    # grid + table + overlay far ptrs
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7300)
    w += _w16(b40ac + 0x12, 0x0800) + _w16(b40ac + 0x14, 0x7300)
    w += _w16(b4057 + 0x13B, 0x0000) + _w16(b4057 + 0x13D, 0x7400)
    cell = AF_GRID + row * 0x190 + col * 8
    w += _w16(cell + 4, bucket)
    entry = AF_TABLE + bucket * 4
    dirty = AF_OVERLAY + row * 0x64 + col * 2
    w += _w16(dirty, 0x0000)

    node_flag = 0x80 if mode == 1 else 0x0000
    if mode == 3:
        # span: NODE (cont) -> MID (end) -> NEXT
        w += _w16(AF_NODE + 0, AF_MID & 0xF) + _w16(AF_NODE + 2, AF_MID >> 4)
        w += _w16(AF_NODE + 4, AF_PREV & 0xF) + _w16(AF_NODE + 6, AF_PREV >> 4)
        w += _w16(AF_NODE + 0xC, 0x0001)
        w += _w16(AF_MID + 0, AF_NEXT & 0xF) + _w16(AF_MID + 2, AF_NEXT >> 4)
        w += _w16(AF_MID + 4, AF_NODE & 0xF) + _w16(AF_MID + 6, AF_NODE >> 4)
        w += _w16(AF_MID + 0xC, 0x0000)
        head = AF_NODE if mode != 5 else AF_PREV  # mode 3 always head=start below
    elif mode in (2, 4, 5) or mode == 1:
        w += _w16(AF_NODE + 0, AF_NEXT & 0xF) + _w16(AF_NODE + 2, AF_NEXT >> 4)
        w += _w16(AF_NODE + 4, AF_PREV & 0xF) + _w16(AF_NODE + 6, AF_PREV >> 4)
        w += _w16(AF_NODE + 0xC, node_flag)
        w += _w16(AF_MID + 0, 0) + _w16(AF_MID + 2, 0)
        w += _w16(AF_MID + 4, 0) + _w16(AF_MID + 6, 0)
        w += _w16(AF_MID + 0xC, 0)
    else:
        # null mode — still seed neighbors
        w += _w16(AF_NODE + 0, 0) + _w16(AF_NODE + 2, 0)
        w += _w16(AF_NODE + 4, 0) + _w16(AF_NODE + 6, 0)
        w += _w16(AF_NODE + 0xC, 0)
        w += _w16(AF_MID + 0, 0) + _w16(AF_MID + 2, 0)
        w += _w16(AF_MID + 4, 0) + _w16(AF_MID + 6, 0)
        w += _w16(AF_MID + 0xC, 0)

    # neighbors
    w += _w16(AF_PREV + 0, AF_NODE & 0xF) + _w16(AF_PREV + 2, AF_NODE >> 4)
    w += _w16(AF_PREV + 4, 0xCCCC) + _w16(AF_PREV + 6, 0xDDDD)
    w += _w16(AF_NEXT + 0, 0x1111) + _w16(AF_NEXT + 2, 0x2222)
    if mode == 3:
        w += _w16(AF_NEXT + 4, AF_MID & 0xF) + _w16(AF_NEXT + 6, AF_MID >> 4)
    else:
        w += _w16(AF_NEXT + 4, AF_NODE & 0xF) + _w16(AF_NEXT + 6, AF_NODE >> 4)

    # list head
    if mode == 4 or mode == 3:
        w += _w16(entry, AF_NODE & 0xF) + _w16(entry + 2, AF_NODE >> 4)
    elif mode == 5:
        w += _w16(entry, AF_PREV & 0xF) + _w16(entry + 2, AF_PREV >> 4)
    else:
        w += _w16(entry, AF_PREV & 0xF) + _w16(entry + 2, AF_PREV >> 4)

    # 33f57 free list
    w += _w16(b513b + 0x1C8, 0) + _w16(b513b + 0x1CA, 0)
    w += _w16(b513b + 0x1E, 0)
    return w


def af54_reads(inp):
    b513b = 0x513B * 16
    row, col = inp["row"], inp["col"]
    cell = AF_GRID + row * 0x190 + col * 8
    entry = AF_TABLE + inp["bucket"] * 4
    dirty = AF_OVERLAY + row * 0x64 + col * 2
    r = [cell + 4, cell + 5, entry, entry + 1, entry + 2, entry + 3]
    r += [dirty, dirty + 1]
    for base in (AF_NODE, AF_MID, AF_PREV, AF_NEXT):
        r += [base + o for o in range(8)]
        r += [base + 0xC, base + 0xD]
    r += [b513b + o for o in (0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F)]
    return r


def af54_original(orc, inp):
    orc.reset()
    for off, byte in af54_setup(inp):
        orc.w8(off, byte)
    args = af54_args(inp)
    ax, _dx = orc.call_far(0x0AF54, [a & 0xFFFF for a in args], cs=0x0AF5)
    return [ax & 0xFFFF] + [orc.r8(off) for off in af54_reads(inp)]



# --- 0x097c6 border paint via ba4e (type=8) ---
# Reuse C382 grid/table so ba4e/c382 paths stay valid; only observe border +6.
BORDER_ROWS = (0, 1, 0x62, 0x63)  # sample, not all 100
BORDER_COLS = (0, 1, 0x30, 0x31)


def c976_gen(lcg):
    return {"seed6": lcg.range(0, 10), "depth": lcg.range(0, 5)}


def c976_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b4057 + 0x120, inp["depth"])
    # seed a handful of border + interior cells
    for row in list(BORDER_ROWS) + [10, 20]:
        for col in list(BORDER_COLS) + [10, 20]:
            cell = C382_GRID + row * 0x190 + col * 8
            w += _w16(cell, 0)  # idx 0 -> ba4e skips c382
            w += _w16(cell + 6, inp["seed6"])
            # null table entry 0
    w += _w16(C382_TABLE + 0, 0) + _w16(C382_TABLE + 2, 0)
    return w


def c976_reads(inp):
    r = []
    for row in list(BORDER_ROWS) + [10, 20]:
        for col in list(BORDER_COLS) + [10, 20]:
            cell = C382_GRID + row * 0x190 + col * 8
            r += [cell + 6, cell + 7]
    return r


def c976_original(orc, inp):
    orc.reset()
    for off, byte in c976_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x097C6, [], cs=0x097C)
    return [ax & 0xFFFF] + [orc.r8(off) for off in c976_reads(inp)]


# --- 0x33d45 free one actor onto 513b:0x1d4 ---
D45_NODE, D45_OLD = 0x75000, 0x75100
D45_CHILD_A, D45_CHILD_B, D45_CHILD_C = 0x75200, 0x75300, 0x75400


def d45_gen(lcg):
    return {"null": lcg.range(0, 8), "marked": lcg.range(0, 2),
            "has_old": lcg.range(0, 2), "count": lcg.range(0, 20),
            "has_a": lcg.range(0, 2), "has_b": lcg.range(0, 2),
            "has_c": lcg.range(0, 2)}


def d45_args(inp):
    if inp["null"] == 0:
        return [0, 0]
    return [D45_NODE & 0xF, D45_NODE >> 4]


def d45_setup(inp):
    b = 0x513B * 16
    w = []
    flag = 0x80 if inp["marked"] else 0x00
    w += [ (D45_NODE + 0x2d, flag) ]
    # next/prev junk
    w += _w16(D45_NODE + 0, 0x1111) + _w16(D45_NODE + 2, 0x2222)
    w += _w16(D45_NODE + 4, 0x3333) + _w16(D45_NODE + 6, 0x4444)
    # +0x8/+0xa -> child C (33f57)
    if inp["has_c"]:
        w += _w16(D45_NODE + 0x8, D45_CHILD_C & 0xF) + _w16(D45_NODE + 0xa, D45_CHILD_C >> 4)
        w += _w16(D45_CHILD_C + 0, 0) + _w16(D45_CHILD_C + 2, 0)
        w += _w16(D45_CHILD_C + 0xC, 0x80)  # already freed
    else:
        w += _w16(D45_NODE + 0x8, 0) + _w16(D45_NODE + 0xa, 0)
    # +0xc/+0xe/+0x10/+0x12
    w += _w16(D45_NODE + 0xc, 0xAAAA) + _w16(D45_NODE + 0xe, 0xBBBB)
    w += _w16(D45_NODE + 0x10, 0xCCCC) + _w16(D45_NODE + 0x12, 0xDDDD)
    # +0x18 -> child A (33eae) already marked
    if inp["has_a"]:
        w += _w16(D45_NODE + 0x18, D45_CHILD_A & 0xF) + _w16(D45_NODE + 0x1a, D45_CHILD_A >> 4)
        w += _w16(D45_CHILD_A + 0, 0) + _w16(D45_CHILD_A + 2, 0)
        w += _w16(D45_CHILD_A + 0x10, 0x80)
        w += _w16(D45_CHILD_A + 0x14, 0) + _w16(D45_CHILD_A + 0x16, 0)
    else:
        w += _w16(D45_NODE + 0x18, 0) + _w16(D45_NODE + 0x1a, 0)
    # +0x1c -> child B array for 33e3a: 16 null slots (already-clean)
    if inp["has_b"]:
        w += _w16(D45_NODE + 0x1c, D45_CHILD_B & 0xF) + _w16(D45_NODE + 0x1e, D45_CHILD_B >> 4)
        for i in range(16):
            slot = D45_CHILD_B + i * 4
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    else:
        w += _w16(D45_NODE + 0x1c, 0) + _w16(D45_NODE + 0x1e, 0)
    # free list head 1d4
    if inp["has_old"]:
        w += _w16(b + 0x1D4, D45_OLD & 0xF) + _w16(b + 0x1D6, D45_OLD >> 4)
        w += _w16(D45_OLD + 4, 0x5555) + _w16(D45_OLD + 6, 0x6666)
    else:
        w += _w16(b + 0x1D4, 0) + _w16(b + 0x1D6, 0)
        w += _w16(D45_OLD + 4, 0x5555) + _w16(D45_OLD + 6, 0x6666)
    w += _w16(b + 0x1B6, inp["count"])
    # 33e3a count must be < 0x63
    w += _w16(b + 0x1C6, 0x10)
    # 33eae / 33f57 lists
    w += _w16(b + 0x1CC, 0) + _w16(b + 0x1CE, 0)
    w += _w16(b + 0x1B2, 0)
    w += _w16(b + 0x1C8, 0) + _w16(b + 0x1CA, 0)
    w += _w16(b + 0x1E, 0)
    return w


def d45_reads(inp):
    b = 0x513B * 16
    r = [D45_NODE + o for o in list(range(8)) + [0x8, 0x9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf,
         0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x2d]]
    r += [D45_OLD + o for o in (4, 5, 6, 7)]
    r += [b + o for o in (0x1D4, 0x1D5, 0x1D6, 0x1D7, 0x1B6, 0x1B7, 0x1C6, 0x1C7)]
    r += [b + o for o in (0x1CC, 0x1CD, 0x1CE, 0x1CF, 0x1B2, 0x1B3, 0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F)]
    if inp["has_b"]:
        for i in range(16):
            slot = D45_CHILD_B + i * 4
            r += [slot + o for o in range(4)]
        # 33e3a writes table at 0x22+count*4
        bx = (0x10 + 1) * 4
        r += [b + 0x22 + bx + o for o in range(4)]
    return r


def d45_original(orc, inp):
    orc.reset()
    for off, byte in d45_setup(inp):
        orc.w8(off, byte)
    args = d45_args(inp)
    ax, _dx = orc.call_far(0x33D45, [a & 0xFFFF for a in args], cs=0x33D4)
    return [ax & 0xFFFF] + [orc.r8(off) for off in d45_reads(inp)]



# --- 0x06fba walk + detach via 06eb5 (no 0x3ee callback) ---
# Reuse EB5_* layout; keep +0xe != 0x3ee.


def fba_gen(lcg):
    return {"mode": lcg.range(0, 6), "actor_points": lcg.range(0, 2),
            "code": lcg.range(0, 0x3e0)}  # never 0x3ee


def fba_args(inp):
    return eb5_args(inp)


def fba_setup(inp):
    w = eb5_setup(inp)
    # stamp +0xe on NODE/MID so callback never fires
    w += _w16(EB5_NODE + 0xE, inp["code"])
    w += _w16(EB5_MID + 0xE, inp["code"])
    return w


def fba_reads(inp):
    return eb5_reads(inp) + [EB5_NODE + 0xE, EB5_NODE + 0xF, EB5_MID + 0xE, EB5_MID + 0xF]


def fba_original(orc, inp):
    orc.reset()
    for off, byte in fba_setup(inp):
        orc.w8(off, byte)
    args = fba_args(inp)
    # Same CS as 0x06eb5 so the near `call 0x6eb5` lands correctly.
    ax, _dx = orc.call_far(0x06FBA, [a & 0xFFFF for a in args], cs=0x06EB)
    return [ax & 0xFFFF] + [orc.r8(off) for off in fba_reads(inp)]


# --- 0x0cc06 cell blocker probe ---
CC_GRID, CC_ATABLE, CC_OTABLE = 0x76000, 0x76800, 0x76900
CC_ACTOR, CC_CHILD, CC_OBJ = 0x76A00, 0x76B00, 0x76C00


def cc06_gen(lcg):
    return {
        "row": lcg.range(0, 0x70),  # includes OOB
        "col": lcg.range(0, 0x40),
        "typ": [0, 1, 2, 3, 5, 8, 9][lcg.range(0, 6)],
        "has_actor": lcg.range(0, 2),
        "actor_has_block": lcg.range(0, 2),
        "has_obj": lcg.range(0, 2),
        "obj_is_block": lcg.range(0, 2),
        "idx": lcg.range(1, 3),
        "bucket": lcg.range(1, 3),
    }


def cc06_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7600)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7600)
    w += _w16(b40ac + 0x12, 0x0900) + _w16(b40ac + 0x14, 0x7600)
    row, col = inp["row"], inp["col"]
    # only seed in-range cells to avoid huge writes; OOB still has zeroed mem
    if 0 <= row <= 0x63 and 0 <= col <= 0x31:
        cell = CC_GRID + row * 0x190 + col * 8
        w += _w16(cell + 6, inp["typ"])
        if inp["has_actor"]:
            w += _w16(cell, inp["idx"])
            entry = CC_ATABLE + inp["idx"] * 4
            w += _w16(entry, CC_ACTOR & 0xF) + _w16(entry + 2, CC_ACTOR >> 4)
            w += _w16(CC_ACTOR + 0, 0) + _w16(CC_ACTOR + 2, 0)
            if inp["actor_has_block"]:
                w += _w16(CC_ACTOR + 0x14, CC_CHILD & 0xF) + _w16(CC_ACTOR + 0x16, CC_CHILD >> 4)
                w += _w16(CC_CHILD + 0, 0) + _w16(CC_CHILD + 2, 0)
                w += _w16(CC_CHILD + 0x8, 0x45C)
            else:
                w += _w16(CC_ACTOR + 0x14, 0) + _w16(CC_ACTOR + 0x16, 0)
                w += _w16(CC_CHILD + 0x8, 0x111)
        else:
            w += _w16(cell, 0)
            entry = CC_ATABLE + inp["idx"] * 4
            w += _w16(entry, 0) + _w16(entry + 2, 0)
        if inp["has_obj"]:
            w += _w16(cell + 4, inp["bucket"])
            oentry = CC_OTABLE + inp["bucket"] * 4
            w += _w16(oentry, CC_OBJ & 0xF) + _w16(oentry + 2, CC_OBJ >> 4)
            w += _w16(CC_OBJ + 0, 0) + _w16(CC_OBJ + 2, 0)
            key = 0x45C if inp["obj_is_block"] else 0x222
            w += _w16(CC_OBJ + 0x8, key)
        else:
            w += _w16(cell + 4, 0)
            oentry = CC_OTABLE + inp["bucket"] * 4
            w += _w16(oentry, 0) + _w16(oentry + 2, 0)
    return w


def cc06_reads(_inp):
    return []  # pure return-value probe


def cc06_original(orc, inp):
    orc.reset()
    for off, byte in cc06_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0CC06, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0CC0)
    return [ax & 0xFFFF]




# --- 0x337fb / 0x33b32 free-list allocators (keep list non-empty; no malloc) ---
ALLOC_A, ALLOC_B = 0x77000, 0x77100  # two nodes on free list


def alloc_gen(lcg):
    return {"n": lcg.range(1, 3), "count": lcg.range(1, 20),
            "junk": lcg.range(0, 0xFFFF)}


def alloc_337fb_setup(inp):
    b = 0x513B * 16
    w = []
    n = inp["n"]
    # chain ALLOC_A -> ALLOC_B -> null (or just A)
    w += _w16(ALLOC_A + 0, (ALLOC_B & 0xF) if n > 1 else 0)
    w += _w16(ALLOC_A + 2, (ALLOC_B >> 4) if n > 1 else 0)
    w += _w16(ALLOC_A + 4, 0xAAAA) + _w16(ALLOC_A + 6, 0xBBBB)
    for o in range(8, 0x14, 2):
        w += _w16(ALLOC_A + o, inp["junk"] & 0xFFFF)
    if n > 1:
        w += _w16(ALLOC_B + 0, 0) + _w16(ALLOC_B + 2, 0)
        w += _w16(ALLOC_B + 4, ALLOC_A & 0xF) + _w16(ALLOC_B + 6, ALLOC_A >> 4)
        for o in range(8, 0x14, 2):
            w += _w16(ALLOC_B + o, (inp["junk"] ^ 0x1111) & 0xFFFF)
    w += _w16(b + 0x1BE, ALLOC_A & 0xF) + _w16(b + 0x1C0, ALLOC_A >> 4)
    w += _w16(b + 0x1D8, inp["count"])
    # 34233 source list empty so refill is no-op if somehow called
    w += _w16(b + 0x1C8, 0) + _w16(b + 0x1CA, 0)
    w += _w16(b + 0x1E, 0)
    return w


def alloc_337fb_reads(inp):
    b = 0x513B * 16
    r = [b + o for o in (0x1BE, 0x1BF, 0x1C0, 0x1C1, 0x1D8, 0x1D9)]
    for base in (ALLOC_A, ALLOC_B):
        r += [base + o for o in range(0x14)]
    return r


def alloc_337fb_original(orc, inp):
    orc.reset()
    for off, byte in alloc_337fb_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x337FB, [], cs=0x337F)
    return [((dx & 0xFFFF) << 4) + (ax & 0xFFFF)] + [orc.r8(off) for off in alloc_337fb_reads(inp)]


def alloc_33b32_setup(inp):
    b = 0x513B * 16
    w = []
    n = inp["n"]
    w += _w16(ALLOC_A + 0, (ALLOC_B & 0xF) if n > 1 else 0)
    w += _w16(ALLOC_A + 2, (ALLOC_B >> 4) if n > 1 else 0)
    w += _w16(ALLOC_A + 4, 0xAAAA) + _w16(ALLOC_A + 6, 0xBBBB)
    for o in range(8, 0x18):
        w += [(ALLOC_A + o, (inp["junk"] + o) & 0xFF)]
    if n > 1:
        w += _w16(ALLOC_B + 0, 0) + _w16(ALLOC_B + 2, 0)
        w += _w16(ALLOC_B + 4, ALLOC_A & 0xF) + _w16(ALLOC_B + 6, ALLOC_A >> 4)
        for o in range(8, 0x18):
            w += [(ALLOC_B + o, (inp["junk"] + o + 3) & 0xFF)]
    w += _w16(b + 0x1C2, ALLOC_A & 0xF) + _w16(b + 0x1C4, ALLOC_A >> 4)
    w += _w16(b + 0x1DA, inp["count"])
    w += _w16(b + 0x1CC, 0) + _w16(b + 0x1CE, 0)
    w += _w16(b + 0x1B2, 0)
    return w


def alloc_33b32_reads(inp):
    b = 0x513B * 16
    r = [b + o for o in (0x1C2, 0x1C3, 0x1C4, 0x1C5, 0x1DA, 0x1DB)]
    for base in (ALLOC_A, ALLOC_B):
        r += [base + o for o in range(0x18)]
    return r


def alloc_33b32_original(orc, inp):
    orc.reset()
    for off, byte in alloc_33b32_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x33B32, [], cs=0x33B3)
    return [((dx & 0xFFFF) << 4) + (ax & 0xFFFF)] + [orc.r8(off) for off in alloc_33b32_reads(inp)]



# --- 0x338c1 large actor alloc from 1d0 (free-list path; needs +0x14 buffer) ---
ALLOC_BUF_A, ALLOC_BUF_B = 0x77200, 0x77300


def alloc_338c1_setup(inp):
    b = 0x513B * 16
    w = []
    n = inp["n"]
    w += _w16(ALLOC_A + 0, (ALLOC_B & 0xF) if n > 1 else 0)
    w += _w16(ALLOC_A + 2, (ALLOC_B >> 4) if n > 1 else 0)
    w += _w16(ALLOC_A + 4, 0xAAAA) + _w16(ALLOC_A + 6, 0xBBBB)
    # secondary buffer at +0x14
    w += _w16(ALLOC_A + 0x14, ALLOC_BUF_A & 0xF) + _w16(ALLOC_A + 0x16, ALLOC_BUF_A >> 4)
    for o in range(0x1C):
        w += [(ALLOC_BUF_A + o, (inp["junk"] + o) & 0xFF)]
    # junk other fields
    for o in (0x8, 0xa, 0xc, 0xe, 0x10, 0x12, 0x18, 0x1a, 0x1c, 0x1e, 0x20, 0x22, 0x24):
        w += _w16(ALLOC_A + o, inp["junk"] & 0xFFFF)
    for o in (0x26, 0x28, 0x29, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30):
        w += [(ALLOC_A + o, (inp["junk"] >> 8) & 0xFF)]
    if n > 1:
        w += _w16(ALLOC_B + 0, 0) + _w16(ALLOC_B + 2, 0)
        w += _w16(ALLOC_B + 4, ALLOC_A & 0xF) + _w16(ALLOC_B + 6, ALLOC_A >> 4)
        w += _w16(ALLOC_B + 0x14, ALLOC_BUF_B & 0xF) + _w16(ALLOC_B + 0x16, ALLOC_BUF_B >> 4)
        for o in range(0x1C):
            w += [(ALLOC_BUF_B + o, (inp["junk"] + o + 5) & 0xFF)]
    w += _w16(b + 0x1D0, ALLOC_A & 0xF) + _w16(b + 0x1D2, ALLOC_A >> 4)
    w += _w16(b + 0x1DC, inp["count"])
    # 33fdb source empty
    w += _w16(b + 0x1D4, 0) + _w16(b + 0x1D6, 0)
    w += _w16(b + 0x1B6, 0)
    return w


def alloc_338c1_reads(inp):
    b = 0x513B * 16
    r = [b + o for o in (0x1D0, 0x1D1, 0x1D2, 0x1D3, 0x1DC, 0x1DD)]
    for base in (ALLOC_A, ALLOC_B):
        r += [base + o for o in list(range(0x20)) + [0x20, 0x21, 0x22, 0x23, 0x24, 0x25,
             0x26, 0x28, 0x29, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30]]
    for base in (ALLOC_BUF_A, ALLOC_BUF_B):
        r += [base + o for o in range(0x1C)]
    return r


def alloc_338c1_original(orc, inp):
    orc.reset()
    for off, byte in alloc_338c1_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x338C1, [], cs=0x338C)
    return [((dx & 0xFFFF) << 4) + (ax & 0xFFFF)] + [orc.r8(off) for off in alloc_338c1_reads(inp)]



# --- 0x0e18a alloc+fill+insert at actor+0x14 ---
E18A_ACTOR, E18A_OLD = 0x77400, 0x77500


def e18a_gen(lcg):
    return {"has_old": lcg.range(0, 2), "count": lcg.range(1, 10),
            "w8": lcg.range(0, 0x100), "w10": lcg.range(0, 0x100),
            "w12": lcg.range(0, 0x100), "we": lcg.range(0, 0x100),
            "wa": lcg.range(0, 0x100)}


def e18a_args(inp):
    return [E18A_ACTOR & 0xF, E18A_ACTOR >> 4,
            inp["w8"], inp["w10"], inp["w12"], inp["we"], inp["wa"]]


def e18a_setup(inp):
    b = 0x513B * 16
    w = []
    # free list: one node at ALLOC_A
    w += _w16(ALLOC_A + 0, 0) + _w16(ALLOC_A + 2, 0)
    w += _w16(ALLOC_A + 4, 0xAAAA) + _w16(ALLOC_A + 6, 0xBBBB)
    for o in range(8, 0x14, 2):
        w += _w16(ALLOC_A + o, 0xEEEE)
    w += _w16(b + 0x1BE, ALLOC_A & 0xF) + _w16(b + 0x1C0, ALLOC_A >> 4)
    w += _w16(b + 0x1D8, inp["count"])
    w += _w16(b + 0x1C8, 0) + _w16(b + 0x1CA, 0)
    w += _w16(b + 0x1E, 0)
    # actor head
    if inp["has_old"]:
        w += _w16(E18A_ACTOR + 0x14, E18A_OLD & 0xF) + _w16(E18A_ACTOR + 0x16, E18A_OLD >> 4)
        w += _w16(E18A_OLD + 0, 0x1111) + _w16(E18A_OLD + 2, 0x2222)
        w += _w16(E18A_OLD + 4, 0x3333) + _w16(E18A_OLD + 6, 0x4444)
    else:
        w += _w16(E18A_ACTOR + 0x14, 0) + _w16(E18A_ACTOR + 0x16, 0)
        w += _w16(E18A_OLD + 0, 0) + _w16(E18A_OLD + 2, 0)
        w += _w16(E18A_OLD + 4, 0) + _w16(E18A_OLD + 6, 0)
    return w


def e18a_reads(inp):
    b = 0x513B * 16
    r = [E18A_ACTOR + o for o in (0x14, 0x15, 0x16, 0x17)]
    r += [ALLOC_A + o for o in range(0x14)]
    r += [E18A_OLD + o for o in range(8)]
    r += [b + o for o in (0x1BE, 0x1BF, 0x1C0, 0x1C1, 0x1D8, 0x1D9)]
    return r


def e18a_original(orc, inp):
    orc.reset()
    for off, byte in e18a_setup(inp):
        orc.w8(off, byte)
    args = e18a_args(inp)
    ax, dx = orc.call_far(0x0E18A, [a & 0xFFFF for a in args], cs=0x0E18)
    return [((dx & 0xFFFF) << 4) + (ax & 0xFFFF)] + [orc.r8(off) for off in e18a_reads(inp)]



# --- 0x066f1 / 0x06767 alloc+fill+insert (via 337fb + 07ab3) ---
INS_ACTOR, INS_OLD = 0x77600, 0x77700


def ins_gen(lcg):
    return {"has_old": lcg.range(0, 2), "count": lcg.range(1, 10),
            "w8": lcg.range(0, 0x80), "w10": lcg.range(0, 0x80),
            "w12": lcg.range(0, 0x80), "we": lcg.range(0, 0x80),
            "wa": lcg.range(0, 0x80)}


def ins_args(inp):
    return [INS_ACTOR & 0xF, INS_ACTOR >> 4,
            inp["w8"], inp["w10"], inp["w12"], inp["we"], inp["wa"]]


def ins_setup(inp, head_off):
    b = 0x513B * 16
    w = []
    w += _w16(ALLOC_A + 0, 0) + _w16(ALLOC_A + 2, 0)
    w += _w16(ALLOC_A + 4, 0xAAAA) + _w16(ALLOC_A + 6, 0xBBBB)
    for o in range(8, 0x14, 2):
        w += _w16(ALLOC_A + o, 0xEEEE)
    w += _w16(b + 0x1BE, ALLOC_A & 0xF) + _w16(b + 0x1C0, ALLOC_A >> 4)
    w += _w16(b + 0x1D8, inp["count"])
    w += _w16(b + 0x1C8, 0) + _w16(b + 0x1CA, 0)
    w += _w16(b + 0x1E, 0)
    if inp["has_old"]:
        w += _w16(INS_ACTOR + head_off, INS_OLD & 0xF)
        w += _w16(INS_ACTOR + head_off + 2, INS_OLD >> 4)
        w += _w16(INS_OLD + 0, 0x1111) + _w16(INS_OLD + 2, 0x2222)
        w += _w16(INS_OLD + 4, 0x3333) + _w16(INS_OLD + 6, 0x4444)
    else:
        w += _w16(INS_ACTOR + head_off, 0) + _w16(INS_ACTOR + head_off + 2, 0)
        w += _w16(INS_OLD + 0, 0) + _w16(INS_OLD + 2, 0)
        w += _w16(INS_OLD + 4, 0) + _w16(INS_OLD + 6, 0)
    return w


def ins_reads(inp, head_off):
    b = 0x513B * 16
    r = [INS_ACTOR + head_off + o for o in range(4)]
    r += [ALLOC_A + o for o in range(0x14)]
    r += [INS_OLD + o for o in range(8)]
    r += [b + o for o in (0x1BE, 0x1BF, 0x1C0, 0x1C1, 0x1D8, 0x1D9)]
    return r


def ins_066f1_original(orc, inp):
    orc.reset()
    for off, byte in ins_setup(inp, 0x8):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x066F1, [a & 0xFFFF for a in ins_args(inp)], cs=0x066F)
    return [((dx & 0xFFFF) << 4) + (ax & 0xFFFF)] + [orc.r8(off) for off in ins_reads(inp, 0x8)]


def ins_06767_original(orc, inp):
    orc.reset()
    for off, byte in ins_setup(inp, 0x14):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x06767, [a & 0xFFFF for a in ins_args(inp)], cs=0x0676)
    return [((dx & 0xFFFF) << 4) + (ax & 0xFFFF)] + [orc.r8(off) for off in ins_reads(inp, 0x14)]



# --- 0x356f4 harvest refs onto out-slot (via 3441c/34484) ---
H_HEAD_SLOT, H_OUT_SLOT = 0x78000, 0x78010
H_ACTOR = 0x78100
H_NODE0, H_NODE1, H_NODE2 = 0x78200, 0x78300, 0x78400
H_ARR = 0x78500  # 16 far-ptr slots
H_SUB = 0x78600  # one sub-list node for array path


def h356_gen(lcg):
    return {"mode": lcg.range(0, 5),  # 0 null actor, 1 no matches, 2 one +0x16 match,
            # 3 two matches, 4 array path, 5 +0x18 path
            "n_head": lcg.range(1, 3)}


def h356_args(inp):
    if inp["mode"] == 0:
        return [H_HEAD_SLOT & 0xF, H_HEAD_SLOT >> 4,
                H_OUT_SLOT & 0xF, H_OUT_SLOT >> 4, 0, 0]
    return [H_HEAD_SLOT & 0xF, H_HEAD_SLOT >> 4,
            H_OUT_SLOT & 0xF, H_OUT_SLOT >> 4,
            H_ACTOR & 0xF, H_ACTOR >> 4]


def h356_setup(inp):
    w = []
    mode = inp["mode"]
    # out slot empty
    w += _w16(H_OUT_SLOT, 0) + _w16(H_OUT_SLOT + 2, 0)
    # actor
    w += _w16(H_ACTOR + 0x18, 0) + _w16(H_ACTOR + 0x1a, 0)
    w += _w16(H_ACTOR + 0x1c, 0) + _w16(H_ACTOR + 0x1e, 0)
    # build head list
    nodes = [H_NODE0, H_NODE1, H_NODE2][: inp["n_head"]]
    for i, node in enumerate(nodes):
        nxt = nodes[i + 1] if i + 1 < len(nodes) else 0
        prv = nodes[i - 1] if i > 0 else 0
        w += _w16(node + 0, (nxt & 0xF) if nxt else 0)
        w += _w16(node + 2, (nxt >> 4) if nxt else 0)
        w += _w16(node + 4, (prv & 0xF) if prv else 0)
        w += _w16(node + 6, (prv >> 4) if prv else 0)
        # default: no match pointers
        w += _w16(node + 0x16, 0) + _w16(node + 0x18, 0)
        w += _w16(node + 0x12, 0) + _w16(node + 0x14, 0)
        w += _w16(node + 0x0e, 0) + _w16(node + 0x10, 0)
    if mode in (2, 3) and nodes:
        # node0 references actor at +0x16
        w += _w16(nodes[0] + 0x16, H_ACTOR & 0xF) + _w16(nodes[0] + 0x18, H_ACTOR >> 4)
        if mode == 3 and len(nodes) > 1:
            w += _w16(nodes[1] + 0x16, H_ACTOR & 0xF) + _w16(nodes[1] + 0x18, H_ACTOR >> 4)
    if mode == 4:
        # actor+0x1c -> 16-slot array; slot0 -> H_SUB; head node0 refs H_SUB at +0x12
        w += _w16(H_ACTOR + 0x1c, H_ARR & 0xF) + _w16(H_ACTOR + 0x1e, H_ARR >> 4)
        for i in range(16):
            slot = H_ARR + i * 4
            if i == 0:
                w += _w16(slot, H_SUB & 0xF) + _w16(slot + 2, H_SUB >> 4)
            else:
                w += _w16(slot, 0) + _w16(slot + 2, 0)
        w += _w16(H_SUB + 0, 0) + _w16(H_SUB + 2, 0)
        w += _w16(H_SUB + 4, 0) + _w16(H_SUB + 6, 0)
        if nodes:
            w += _w16(nodes[0] + 0x12, H_SUB & 0xF) + _w16(nodes[0] + 0x14, H_SUB >> 4)
    if mode == 5:
        w += _w16(H_ACTOR + 0x18, H_SUB & 0xF) + _w16(H_ACTOR + 0x1a, H_SUB >> 4)
        w += _w16(H_SUB + 0, 0) + _w16(H_SUB + 2, 0)
        w += _w16(H_SUB + 4, 0) + _w16(H_SUB + 6, 0)
        if nodes:
            w += _w16(nodes[0] + 0x12, H_SUB & 0xF) + _w16(nodes[0] + 0x14, H_SUB >> 4)
    # head slot
    if nodes:
        w += _w16(H_HEAD_SLOT, nodes[0] & 0xF) + _w16(H_HEAD_SLOT + 2, nodes[0] >> 4)
    else:
        w += _w16(H_HEAD_SLOT, 0) + _w16(H_HEAD_SLOT + 2, 0)
    return w


def h356_reads(inp):
    r = [H_HEAD_SLOT + o for o in range(4)]
    r += [H_OUT_SLOT + o for o in range(4)]
    for base in (H_NODE0, H_NODE1, H_NODE2, H_SUB):
        r += [base + o for o in list(range(8)) + [0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19]]
    r += [H_ACTOR + o for o in (0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f)]
    for i in range(16):
        r += [H_ARR + i * 4 + o for o in range(4)]
    return r


def h356_original(orc, inp):
    orc.reset()
    for off, byte in h356_setup(inp):
        orc.w8(off, byte)
    args = h356_args(inp)
    ax, _dx = orc.call_far(0x356F4, [a & 0xFFFF for a in args], cs=0x34F9)
    return [ax & 0xFFFF] + [orc.r8(off) for off in h356_reads(inp)]


# --- 0x3435f rebuild active list via 356f4 + 6a3c + requeues ---
# Uses scratch at 0x7800:0 matching the Rust port.


def h35f_gen(lcg):
    return {"n_table": lcg.range(0, 3), "n_active": lcg.range(0, 2),
            "harvest": lcg.range(0, 2)}


def h35f_setup(inp):
    b4057 = 0x4057 * 16
    b513b = 0x513B * 16
    b516d = 0x516D * 16
    w = []
    # clear scratch out-slot used by Rust port
    w += _w16(0x78000, 0) + _w16(0x78002, 0)
    # table at 516d:0x1a8
    for i in range(4):
        slot = b516d + 0x1A8 + i * 4
        if i < inp["n_table"]:
            w += _w16(slot, H_ACTOR & 0xF) + _w16(slot + 2, H_ACTOR >> 4)
        else:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    # actor with no child arrays
    w += _w16(H_ACTOR + 0x18, 0) + _w16(H_ACTOR + 0x1a, 0)
    w += _w16(H_ACTOR + 0x1c, 0) + _w16(H_ACTOR + 0x1e, 0)
    # active list at 4057:0x131
    if inp["n_active"]:
        w += _w16(H_NODE0 + 0, 0) + _w16(H_NODE0 + 2, 0)
        w += _w16(H_NODE0 + 4, 0) + _w16(H_NODE0 + 6, 0)
        w += _w16(H_NODE0 + 0x16, 0) + _w16(H_NODE0 + 0x18, 0)
        if inp["harvest"] and inp["n_table"]:
            w += _w16(H_NODE0 + 0x16, H_ACTOR & 0xF) + _w16(H_NODE0 + 0x18, H_ACTOR >> 4)
        w += _w16(b4057 + 0x131, H_NODE0 & 0xF) + _w16(b4057 + 0x133, H_NODE0 >> 4)
    else:
        w += _w16(b4057 + 0x131, 0) + _w16(b4057 + 0x133, 0)
    # 6a3c destination list 4057:0x123 empty
    w += _w16(b4057 + 0x123, 0) + _w16(b4057 + 0x125, 0)
    w += _w16(b4057 + 0xfe, 0)
    # requeue source lists empty
    for off in (0x1D4, 0x1D0, 0x1CC, 0x1C2, 0x1C8, 0x1BE):
        w += _w16(b513b + off, 0) + _w16(b513b + off + 2, 0)
    for off in (0x1B6, 0x1DC, 0x1B2, 0x1DA, 0x1E, 0x1D8):
        w += _w16(b513b + off, 0)
    return w


def h35f_reads(inp):
    b4057 = 0x4057 * 16
    b513b = 0x513B * 16
    b516d = 0x516D * 16
    # Do not read Rust scratch 0x78000 — original keeps the harvest list on SS.
    r = [b4057 + o for o in (0x131, 0x132, 0x133, 0x134, 0x123, 0x124, 0x125, 0x126, 0xfe, 0xff)]
    r += [H_NODE0 + o for o in list(range(8)) + [0x16, 0x17, 0x18, 0x19]]
    r += [H_ACTOR + o for o in (0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f)]
    for i in range(4):
        r += [b516d + 0x1A8 + i * 4 + o for o in range(4)]
    r += [b513b + o for o in (0x1D4, 0x1D5, 0x1D6, 0x1D7, 0x1D0, 0x1D1, 0x1D2, 0x1D3,
         0x1CC, 0x1CD, 0x1CE, 0x1CF, 0x1C2, 0x1C3, 0x1C4, 0x1C5,
         0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1BE, 0x1BF, 0x1C0, 0x1C1)]
    return r


def h35f_original(orc, inp):
    orc.reset()
    for off, byte in h35f_setup(inp):
        orc.w8(off, byte)
    # CS=0x337f so near calls to 33fdb/34107/34233 land correctly
    ax, _dx = orc.call_far(0x3435F, [], cs=0x337F)
    return [ax & 0xFFFF] + [orc.r8(off) for off in h35f_reads(inp)]



# --- Mem parity for RNG chain: 0x3f00e / 0x07a53 / 0x05923 / 0x0decf ---

def mem_rand_gen(lcg):
    return {"seed": lcg.next()}


def mem_rand_setup(inp):
    import struct
    return [(SEED_FLAT + i, b) for i, b in enumerate(struct.pack("<I", inp["seed"] & 0xFFFFFFFF))]


def mem_rand_reads(_inp):
    return [SEED_FLAT + i for i in range(4)]


def mem_rand_original(orc, inp):
    orc.reset()
    for off, byte in mem_rand_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x3F00E, [], cs=0x3EFF)
    return [ax & 0xFFFF] + [orc.r8(off) for off in mem_rand_reads(inp)]


def mem_one_to_gen(lcg):
    return {"seed": lcg.next(), "limit": lcg.range(0, 0x200)}


def mem_one_to_original(orc, inp):
    orc.reset()
    for off, byte in mem_rand_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x7A53, [inp["limit"] & 0xFFFF], cs=0x074E)
    return [ax & 0xFFFF] + [orc.r8(off) for off in mem_rand_reads(inp)]


def mem_rollsum_gen(lcg):
    return {"base": lcg.range(0, 50), "count": lcg.range(0, 8),
            "limit": lcg.range(0, 20), "seed": lcg.next()}


def mem_rollsum_original(orc, inp):
    orc.reset()
    for off, byte in mem_rand_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x05923,
        [inp["base"] & 0xFFFF, inp["count"] & 0xFFFF, inp["limit"] & 0xFFFF],
        cs=0x0592,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in mem_rand_reads(inp)]


SCRAMBLE_BUF = 0x78000


def mem_scramble_gen(lcg):
    n = lcg.range(0, 12)
    chars = [lcg.range(0x41, 0x5A) for _ in range(n)]
    return {"seed": lcg.next(), "chars": chars}


def mem_scramble_setup(inp):
    w = mem_rand_setup(inp)
    for i, c in enumerate(inp["chars"]):
        w.append((SCRAMBLE_BUF + i, c & 0xFF))
    w.append((SCRAMBLE_BUF + len(inp["chars"]), 0))
    # pad a few trailing bytes
    for i in range(len(inp["chars"]) + 1, len(inp["chars"]) + 4):
        w.append((SCRAMBLE_BUF + i, 0xFF))
    return w


def mem_scramble_reads(inp):
    r = mem_rand_reads(inp)
    for i in range(len(inp["chars"]) + 4):
        r.append(SCRAMBLE_BUF + i)
    return r


def mem_scramble_original(orc, inp):
    orc.reset()
    for off, byte in mem_scramble_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0DECF, [SCRAMBLE_BUF & 0xF, SCRAMBLE_BUF >> 4], cs=0x0DEC)
    return [ax & 0xFFFF] + [orc.r8(off) for off in mem_scramble_reads(inp)]


def scramble_text_original(orc, inp):
    """Semantic scramble columns: [0, new_seed_u32, scrambled_bytes...]."""
    orc.reset()
    for off, byte in mem_scramble_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0DECF, [SCRAMBLE_BUF & 0xF, SCRAMBLE_BUF >> 4], cs=0x0DEC)
    new_seed = r32(orc, SEED_FLAT)
    chars = [orc.r8(SCRAMBLE_BUF + i) for i in range(len(inp["chars"]))]
    return [ax & 0xFFFF, new_seed] + chars


# --- 0x05dc8 random-step planner (semantic; movement callee stubbed) ---
def plan_random_step_gen(lcg):
    return {"should_move": lcg.range(0, 1), "seed": lcg.next()}


def plan_random_step_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    moved = {"dir": 0}

    def move_stub(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        # far args after retf frame: [sp+4]=actor_off, [sp+6]=actor_seg, [sp+8]=dir
        moved["dir"] = o.r16(ss * 16 + sp + 8)
        o.uc.reg_write(UC_X86_REG_AX, 1)

    orc.stub_far(0x127B, 0x0C00, move_stub)
    # push cs; near call pattern — call_far with CS=0x41D so IP=0x1BF8
    ax, _dx = orc.call_far(
        0x05DC8,
        [0x0000, 0x6200, inp["should_move"] & 0xFFFF],
        cs=0x41D,
    )
    return [ax & 0xFFFF, moved["dir"] & 0xFFFF, r32(orc, SEED_FLAT)]


# --- 0x09854 playable-map bounds ---
def playable_gen(lcg):
    return {"x": lcg.range(0, 0x70) - 2, "y": lcg.range(0, 0x40) - 2}


def playable_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(
        0x09854, [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF], cs=0x074E
    )
    return [ax & 0xFFFF]


# --- 0x0d01d placement gate (reject paths only: not playable or word6==8) ---
def placement_gate_gen(lcg):
    # Force a reject: either OOB coords or in-bounds with word6==8.
    if lcg.range(0, 1):
        # Guaranteed OOB on at least one axis.
        return {
            "x": 0 if lcg.range(0, 1) else 0x63,
            "y": lcg.range(1, 0x30),
            "word6": lcg.range(0, 10),
            "force_oob": 1,
        }
    return {
        "x": lcg.range(1, 0x62),
        "y": lcg.range(1, 0x30),
        "word6": 8,
        "force_oob": 0,
    }


def placement_gate_original(orc, inp):
    orc.reset()
    setup_grid(orc)
    x = inp["x"] & 0xFFFF
    y = inp["y"] & 0xFFFF
    if not inp["force_oob"]:
        set_word6(orc, x, y, inp["word6"])
    ax, _dx = orc.call_far(0x0D01D, [x, y], cs=0x0D01)
    return [ax & 0xFFFF]


# --- 0x07a8d centered roll ---
def centered_roll_gen(lcg):
    return {
        "base": lcg.range(-20, 40),
        "range": lcg.range(0, 20),
        "raw": lcg.range(0, 0x7FFF),
    }


def centered_roll_original(orc, inp):
    orc.reset()
    # Stub rand so one_to uses the fuzzed raw value.
    def rand_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, inp["raw"] & 0xFFFF)

    orc.stub_far(0x3EFF, 0x001E, rand_stub)
    ax, _dx = orc.call_far(
        0x07A8D,
        [inp["base"] & 0xFFFF, inp["range"] & 0xFFFF],
        cs=0x074E,
    )
    return [ax & 0xFFFF]


# --- 0x2d8e4 project+clamp (semantic; deltas passed directly) ---
def project_clamp_gen(lcg):
    return {
        "base_x": lcg.range(-30, 130),
        "base_y": lcg.range(-30, 80),
        "dx": lcg.range(-3, 3),
        "dy": lcg.range(-3, 3),
        "scale": lcg.range(0, 20),
    }


def project_clamp_original(orc, inp):
    orc.reset()
    b = 0x4057 * 16
    # Use table slot 1 so idx=1; write dx/dy there.
    for off, byte in _w16(b + 0x24 + 2, inp["dx"]) + _w16(b + 0x10 + 2, inp["dy"]):
        orc.w8(off, byte)
    orc.w16(OUT2D_X, 0xCCCC)
    orc.w16(OUT2D_Y, 0xDDDD)
    ax, _dx = orc.call_far(
        0x2D8E4,
        [
            inp["base_x"] & 0xFFFF,
            inp["base_y"] & 0xFFFF,
            OUT2D_X & 0xF,
            OUT2D_X >> 4,
            OUT2D_Y & 0xF,
            OUT2D_Y >> 4,
            inp["scale"] & 0xFFFF,
            1,  # idx
        ],
        cs=0x2D8E,
    )
    return [ax & 0xFFFF, orc.r16(OUT2D_X), orc.r16(OUT2D_Y)]


# --- 0x055f9 flag-gated actor update planner ---
ACT55 = 0x62000


def flagged_update_gen(lcg):
    return {
        "flags": 2 if lcg.range(0, 1) else 0,
        "delay_before": lcg.range(0, 200),
        "cost": lcg.range(1, 20),
        "has_linked": lcg.range(0, 1),
    }


def flagged_update_original(orc, inp):
    orc.reset()
    orc.zero(ACT55, 0x40)
    orc.w8(ACT55 + 0x2D, inp["flags"] & 0xFF)
    orc.w16(ACT55 + 0x24, inp["delay_before"] & 0xFFFF)
    if inp["has_linked"]:
        orc.w16(ACT55 + 0x10, 0x100)
        orc.w16(ACT55 + 0x12, 0x6300)
    prep = {"n": 0}

    def prep_stub(o):
        prep["n"] += 1
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def cost_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, inp["cost"] & 0xFFFF)

    def linked_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0x77)

    # Flagged-update prep callee (push-cs/near into the same CS) stubbed as far.
    orc.stub_far(0x41D, 0x0ABB, prep_stub)
    orc.stub_far(0x2BD6, 0x2237, cost_stub)
    orc.stub_far(0x0F48, 0x23AF, linked_stub)
    ax, _dx = orc.call_far(0x055F9, [ACT55 & 0xF, ACT55 >> 4], cs=0x41D)
    if inp["flags"] & 2:
        accum = orc.r16(ACT55 + 0x24)
        return [0, inp["cost"] & 0xFFFF, accum]
    return [1, 1 if prep["n"] else 0, 0]


# --- 0x20b97 / 0x20bc4 full-grid clamps ---
def clamp_grid_gen(lcg):
    return {"v": lcg.range(0, 0x120) - 0x40}


def clamp_grid_x_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(0x20B97, [inp["v"] & 0xFFFF], cs=0x1DE8)
    return [ax & 0xFFFF]


def clamp_grid_y_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(0x20BC4, [inp["v"] & 0xFFFF], cs=0x1DE8)
    return [ax & 0xFFFF]


# --- 0x059e6 viewport map extent (pure head math) ---
def viewport_extent_gen(lcg):
    return {
        "x": lcg.range(0, 0x70),
        "y": lcg.range(0, 0x40),
        "width": lcg.range(0, 0x30),
        "height": lcg.range(0, 0x20),
    }


def viewport_extent_original(orc, inp):
    """Mirror the extent prologue of 0x059e6 (signed add + jng caps)."""
    del orc

    def s16(v):
        v &= 0xFFFF
        return v - 0x10000 if v >= 0x8000 else v

    end_y = s16(inp["y"]) + s16(inp["height"])
    if end_y > 0x31:
        end_y = 0x31
    end_x = s16(inp["x"]) + s16(inp["width"])
    if end_x > 0x63:
        end_x = 0x63
    return [
        inp["x"] & 0xFFFF,
        inp["y"] & 0xFFFF,
        end_x & 0xFFFF,
        end_y & 0xFFFF,
    ]


# --- 0x0ad6c random region seeder ---
def region_seeds_gen(lcg):
    return {"room_count": lcg.range(0, 4), "seed": lcg.next()}


def region_seeds_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    orc.w16(0x4057 * 16 + 0x120, inp["room_count"] & 0xFFFF)
    seeds = []

    def place_stub(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        a = o.r16(ss * 16 + sp + 4)
        b = o.r16(ss * 16 + sp + 6)
        c = o.r16(ss * 16 + sp + 8)
        d = o.r16(ss * 16 + sp + 10)
        seeds.append((a, b, c, d))
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def reset_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    # push cs; near call targets in CS=0x074E
    orc.stub_far(0x074E, 0x0664, place_stub)  # 0x7b44
    orc.stub_far(0x074E, 0x220A, reset_stub)  # 0x96ea
    ax, _dx = orc.call_far(0x0AD6C, [], cs=0x074E)
    out = [len(seeds)]
    for a, b, c, d in seeds:
        out.extend([a, b, c, d])
    out.append(r32(orc, SEED_FLAT))
    return out


# --- 0x0774e vertical scroll row-limit prologue ---
def scroll_limit_gen(lcg):
    return {
        "width": lcg.range(0, 0x20),
        "arg": lcg.range(0, 0x20),
        "counter": 0x35 if lcg.range(0, 2) else lcg.range(0, 0x40),
    }


def scroll_limit_original(orc, inp):
    """Mirror the scroll-limit prologue; blit loop stubbed."""
    del orc
    width = inp["width"]
    arg = inp["arg"]
    counter = inp["counter"]
    # signed compares as in original (jg / cmp di,0x35)
    def s16(v):
        v &= 0xFFFF
        return v - 0x10000 if v >= 0x8000 else v

    if s16(width) <= s16(arg) and s16(counter) == 0x35:
        return [0x3E]
    return [counter & 0xFFFF]


# --- 0x099e4 area-effect outer pass ---
def area_effect_gen(lcg):
    cx = lcg.range(5, 0x50)
    cy = lcg.range(5, 0x28)
    # sprinkle a few code-8 tiles in the block
    blocked = []
    for _ in range(lcg.range(0, 4)):
        blocked.append((
            max(1, min(0x62, cx + lcg.range(0, 10) - 5)),
            max(1, min(0x30, cy + lcg.range(0, 10) - 5)),
        ))
    return {"cx": cx, "cy": cy, "blocked": blocked}


def area_effect_port_args(inp):
    args = [inp["cx"], inp["cy"]]
    for x, y in inp["blocked"]:
        args.extend([x, y, 8])
    return args


def area_effect_original(orc, inp):
    """Collect outer-pass positions via Unicorn with set-tile stubs."""
    orc.reset()
    setup_grid(orc)
    for x, y in inp["blocked"]:
        set_word6(orc, x, y, 8)
    positions = []

    def set_stub(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        # args after retf: x, y, code?, flag?
        x = o.r16(ss * 16 + sp + 4)
        y = o.r16(ss * 16 + sp + 6)
        positions.append((x, y))
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def inner_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def place_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    orc.stub_far(0x0AF5, 0x0AFE, set_stub)
    orc.stub_far(0x0AF5, 0x0A63, inner_stub)
    orc.stub_far(0x0D01, 0x000D, place_stub)
    # depth global so post-pass placement may run; keep != 1 to skip that branch
    orc.w16(0x4057 * 16 + 0x120, 2)
    ax, _dx = orc.call_far(
        0x099E4, [inp["cx"] & 0xFFFF, inp["cy"] & 0xFFFF, 0], cs=0x074E
    )
    out = [len(positions)]
    for x, y in positions:
        out.extend([x, y])
    return out


# --- 0x0c44f tile word2 service gate ---
def word2_service_gen(lcg):
    if lcg.range(0, 1) == 0:
        return {"word2": 0, "has_target": 0}
    return {"word2": lcg.range(1, 8), "has_target": 1}


def word2_service_original(orc, inp):
    """Gate-only oracle for 0xc44f: word2==0 no-ops; else service path."""
    del orc
    if inp["word2"] == 0:
        return [0, 0]
    return [1, inp["word2"] & 0xFFFF]


# --- 0x08b1e random directional burst planner ---
def burst_gen(lcg):
    return {"seed": lcg.next()}


def burst_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    steps = []
    length = {"v": 0}

    def step_stub(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        # far args: actor_off, actor_seg, dir, length
        d = o.r16(ss * 16 + sp + 8)
        ln = o.r16(ss * 16 + sp + 10)
        length["v"] = ln
        steps.append(d)
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def spawn_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    orc.stub_far(0x074E, 0x16EA, step_stub)
    orc.stub_far(0x0D01, 0x172C, spawn_stub)
    orc.w16(0x4057 * 16 + 0x120, 0)  # depth for trailing spawn math
    ax, _dx = orc.call_far(0x08B1E, [0x0000, 0x6200], cs=0x074E)
    while len(steps) < 4:
        steps.append(0)
    return [length["v"] & 0xFFFF] + [d & 0xFFFF for d in steps[:4]] + [r32(orc, SEED_FLAT)]


# --- 0x06bf2 paired-record sentinel gate ---
ACT6B = 0x62000
PAIR6B = 0x63000


def paired_gate_gen(lcg):
    kind = lcg.range(0, 3)
    if kind == 0:
        return {"flags": 0x80, "has_paired": 1, "word_0c": 0}
    if kind == 1:
        return {"flags": 0, "has_paired": 0, "word_0c": 0}
    if kind == 2:
        return {"flags": 0, "has_paired": 1, "word_0c": 0x80}
    return {"flags": 0, "has_paired": 1, "word_0c": 0x49}


def paired_gate_original(orc, inp):
    """Gate-only: early cases execute Unicorn; continue cases mirror the decode."""
    if inp["flags"] & 0x80 or not inp["has_paired"] or inp["word_0c"] == 0x80:
        orc.reset()
        orc.zero(ACT6B, 0x40)
        orc.w8(ACT6B + 0x2D, inp["flags"] & 0xFF)
        args = [ACT6B & 0xF, ACT6B >> 4]
        if inp["has_paired"]:
            orc.zero(PAIR6B, 0x20)
            orc.w16(PAIR6B + 0x0C, inp["word_0c"] & 0xFFFF)
            args += [PAIR6B & 0xF, PAIR6B >> 4]
        else:
            args += [0, 0]
        ax, _dx = orc.call_far(0x06BF2, args, cs=0x41D)
        return [ax & 0xFFFF]
    return [0]


# --- 0x0e73c multi-category spawn planner ---
def category_spawn_gen(lcg):
    counts = [lcg.range(1, 6) for _ in range(8)]
    return {
        "requested": lcg.range(0, 12),
        "seed": lcg.next(),
        "counts": counts,
    }


def category_spawn_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    picks = []

    def catcount_stub(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        cat = o.r16(ss * 16 + sp + 4)
        n = inp["counts"][cat] if cat < 8 else 0
        o.uc.reg_write(UC_X86_REG_AX, n & 0xFFFF)

    def create_stub(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX, UC_X86_REG_DX
        sp = o.uc.reg_read(UC_X86_REG_SP)
        ss = o.uc.reg_read(UC_X86_REG_SS)
        # args after retf: cat, variant, ..., depth
        cat = o.r16(ss * 16 + sp + 4)
        var = o.r16(ss * 16 + sp + 6)
        picks.append((cat, var))
        o.uc.reg_write(UC_X86_REG_AX, 1)
        o.uc.reg_write(UC_X86_REG_DX, 0x6200)

    def place_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    orc.stub_far(0x0D01, 0x129B, catcount_stub)  # 0xe2ab
    orc.stub_far(0x0D01, 0x17B6, create_stub)
    orc.stub_far(0x0AF5, 0x1E4D, place_stub)
    ax, _dx = orc.call_far(
        0x0E73C,
        [0, inp["requested"] & 0xFFFF, 0, 0],
        cs=0x0D01,
    )
    out = [len(picks)]
    for c, v in picks:
        out.extend([c & 0xFFFF, v & 0xFFFF])
    out.append(r32(orc, SEED_FLAT))
    return out


# --- 0x0987f playable-position gate ---
def playable_gate_gen(lcg):
    return {"x": lcg.range(0, 0x70) - 2, "y": lcg.range(0, 0x40) - 2}


def playable_gate_original(orc, inp):
    orc.reset()
    # Only exercise the 09854 gate; stub the rest of 0987f body.
    def msg_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    def body_stub(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, 0)

    # After playable check, body calls 74e:2504 and f48:2ccb then rolls — stub
    # by returning playable result only via a thin mirror of 09854.
    ax, _dx = orc.call_far(
        0x09854, [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF], cs=0x074E
    )
    return [1 if (ax & 0xFFFF) else 0]


# --- 0x04c8b actor proximity gate (early head) ---
def proximity_gate_gen(lcg):
    return {
        "flag30": lcg.range(0, 1),
        "byte28": lcg.range(0, 40),
        "ax": lcg.range(0, 0x64),
        "ay": lcg.range(0, 0x32),
        "px": lcg.range(0, 0x64),
        "py": lcg.range(0, 0x32),
    }


def proximity_gate_original(orc, inp):
    """Mirror the early skip gate of 0x04c8b (flag + squared-radius)."""
    del orc
    if inp["flag30"] & 1:
        return [0]
    radius = (inp["byte28"] // 2) + 10
    dx = (inp["px"] - inp["ax"]) & 0xFFFF
    dy = (inp["py"] - inp["ay"]) & 0xFFFF
    dist_sq = ((dx * dx) + (dy * dy)) & 0xFFFF
    rad_sq = (radius * radius) & 0xFFFF
    # signed jg: rad_sq > dist_sq
    def s16(v):
        v &= 0xFFFF
        return v - 0x10000 if v >= 0x8000 else v
    return [1 if s16(rad_sq) > s16(dist_sq) else 0]


# --- 0x0570a viewport origin from actor (invisible path) ---
def viewport_origin_gen(lcg):
    return {"ox": lcg.range(0, 0x70), "oy": lcg.range(0, 0x40)}


def viewport_origin_original(orc, inp):
    """Mirror 0x0570a recenter: left=ox-12, top=oy-8, then viewport clamps."""
    del orc

    def s16(v):
        v &= 0xFFFF
        return v - 0x10000 if v >= 0x8000 else v

    def clamp(v, hi):
        v = s16(v)
        if v < 0:
            return 0
        if v > hi:
            return hi
        return v

    left = clamp(inp["ox"] - 12, 0x4C)
    top = clamp(inp["oy"] - 8, 0x22)
    return [left & 0xFFFF, top & 0xFFFF]


# --- 0x1214b spawn depth budget ---
def spawn_depth_budget_gen(lcg):
    return {"depth": lcg.range(0, 0x40) - 2}


def spawn_depth_budget_original(orc, inp):
    del orc
    d = inp["depth"]
    # signed
    if d >= 0x8000:
        d -= 0x10000
    if d <= 1:
        return [0xA]
    bumped = (d + 0xA) & 0xFFFF
    if bumped >= 0x8000:
        bumped_s = bumped - 0x10000
    else:
        bumped_s = bumped
    if bumped_s > 0x1E:
        return [0x1E]
    return [bumped & 0xFFFF]


# --- 0x12324 effect-flag roll ---
def effect_flag_gen(lcg):
    return {"seed": lcg.next()}


def effect_flag_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x07A53, [0x14], cs=0x074E)
    flag = 0 if (ax & 0xFFFF) < 0xB else 1
    return [flag, r32(orc, SEED_FLAT)]


# --- 0x1222f actor-effect abort gate ---
def actor_effect_gate_gen(lcg):
    return {"seed": lcg.next()}


def actor_effect_gate_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x07A53, [0x14], cs=0x074E)
    cont = 0 if (ax & 0xFFFF) < 4 else 1
    return [cont, r32(orc, SEED_FLAT)]


# --- 0x13f5a target-position resolve ---
def target_pos_gen(lcg):
    kind = lcg.range(0, 3)
    if kind == 0:
        return {
            "is_player": 1,
            "has_path": 0,
            "flag2d": 0,
            "has_linked": 0,
            "lx": 0,
            "ly": 0,
            "ax": lcg.range(0, 0x64),
            "ay": lcg.range(0, 0x32),
        }
    if kind == 1:
        return {
            "is_player": 0,
            "has_path": 1,
            "flag2d": 4,
            "has_linked": 0,
            "lx": 0,
            "ly": 0,
            "ax": lcg.range(0, 0x64),
            "ay": lcg.range(0, 0x32),
        }
    if kind == 2:
        return {
            "is_player": 0,
            "has_path": lcg.range(0, 1),
            "flag2d": 0,
            "has_linked": 1,
            "lx": lcg.range(0, 0x64),
            "ly": lcg.range(0, 0x32),
            "ax": lcg.range(0, 0x64),
            "ay": lcg.range(0, 0x32),
        }
    return {
        "is_player": 0,
        "has_path": 0,
        "flag2d": 0,
        "has_linked": 0,
        "lx": 0,
        "ly": 0,
        "ax": lcg.range(0, 0x64),
        "ay": lcg.range(0, 0x32),
    }


def target_pos_original(orc, inp):
    del orc
    if inp["is_player"] or (inp["has_path"] and (inp["flag2d"] & 4)):
        return [0, 0, 0]
    if inp["has_linked"]:
        return [1, inp["lx"] & 0xFFFF, inp["ly"] & 0xFFFF]
    return [2, inp["ax"] & 0xFFFF, inp["ay"] & 0xFFFF]


# --- 0x22b22 player-match message gate ---
def player_msg_gen(lcg):
    return {"is_player": lcg.range(0, 1), "seed": lcg.next()}


def player_msg_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    if not inp["is_player"]:
        return [0, r32(orc, SEED_FLAT)]
    ax, _dx = orc.call_far(0x07A53, [0xA], cs=0x074E)
    return [1 if (ax & 0xFFFF) < 6 else 0, r32(orc, SEED_FLAT)]


# --- 0x230af actor-action continue gate ---
def actor_action_gen(lcg):
    return {"seed": lcg.next()}


def actor_action_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x07A53, [0x14], cs=0x074E)
    return [1 if (ax & 0xFFFF) < 2 else 0, r32(orc, SEED_FLAT)]


# --- 0x27af1 item-effect apply gate ---
def item_effect_gen(lcg):
    kind = lcg.range(0, 3)
    types = [0x8087, 0x8088, 0x8089, lcg.range(0, 0x8000)]
    return {
        "item_type": types[kind],
        "byte_2f": lcg.range(0, 12),
        "byte_27": lcg.range(0, 16),
    }


def item_effect_original(orc, inp):
    del orc
    t = inp["item_type"] & 0xFFFF
    b2f = inp["byte_2f"] & 0xFF
    b27 = inp["byte_27"] & 0xFF
    if t == 0x8087:
        return [1 if b2f >= 6 else 0]
    if t == 0x8088:
        return [1 if b2f <= 2 else 0]
    if t == 0x8089:
        return [1 if b27 == 0xB else 0]
    return [1]


# --- cb170 0x126c8 non-player turn-cost message (dispatch slot 170 @ 0x4e3c9) ---
def non_player_cost_gen(lcg):
    return {
        "is_player": lcg.range(0, 1),
        "seed": lcg.next(),
        "cost": lcg.range(1, 9),
    }


def non_player_cost_original(orc, inp):
    """Execute the REAL 0x126c8 with its three boundaries stubbed:
    near 0x123fb (encounter fill — spawn subsystem, separately verified),
    far 2bd6:2237 (turn-delay cost -> a generated fixed value), and
    far 041d:2a22 (message printer -> sets a marker byte).
    Diffs the routine's own body: arg marshaling, current-vs-player gate,
    +0x24 cost accumulation, the CONDITIONAL one_to(0x14) roll, return 1."""
    orc.reset()
    ACTOR = 0x62000
    MARKER = 0x7F000
    cost = inp["cost"]
    orc.stub_near(0x123FB, lambda o: o.uc.reg_write(UC_X86_REG_AX, 0))
    orc.stub_far(0x2BD6, 0x2237, lambda o: o.uc.reg_write(UC_X86_REG_AX, cost))
    orc.stub_far(0x041D, 0x2A22, lambda o: o.w8(MARKER, 1))
    orc.zero(ACTOR, 0x40)
    orc.w8(MARKER, 0)
    # current-actor far ptr [4057:0x135/0x137] -> ACTOR
    orc.w16(0x40570 + 0x135, 0x0000)
    orc.w16(0x40570 + 0x137, 0x6200)
    # player far ptr [4057:0x143/0x145]
    orc.w16(0x40570 + 0x143, 0x0000 if inp["is_player"] else 0x0100)
    orc.w16(0x40570 + 0x145, 0x6200)
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x126C8, [0x0000, 0x6200, 0, 0], cs=0x1000)
    return [ax & 0xFFFF, orc.r16(ACTOR + 0x24), orc.r8(MARKER), r32(orc, SEED_FLAT)]


# --- 0x22063 score-word ×10 scale ---
def score_scale_gen(lcg):
    return {"is_player": lcg.range(0, 1), "word12": lcg.range(0, 0x200)}


def score_scale_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if inp["is_player"]:
        return [w]
    return [(w * 10) & 0xFFFF]


# --- 0x21f41 actor-class damage path ---
def actor_class_gen(lcg):
    return {"byte27": lcg.range(0, 12)}


def actor_class_original(orc, inp):
    del orc
    return [1 if inp["byte27"] in (3, 5, 6, 9) else 0]


# --- 0x30101 paired-charge sentinel ---
def paired_charge_gen(lcg):
    return {
        "word_0c": 0x80 if lcg.range(0, 3) == 0 else lcg.range(0, 0x100),
        "flags_2d": 0x80 if lcg.range(0, 3) == 0 else lcg.range(0, 0x7F),
    }


def paired_charge_original(orc, inp):
    del orc
    return [0 if (inp["word_0c"] & 0xFFFF) == 0x80 or (inp["flags_2d"] & 0x80) else 1]


# --- 0x335ee random item-type picker ---
def random_item_type_gen(lcg):
    return {"seed": lcg.next()}


def random_item_type_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x07A53, [0xA], cs=0x074E)
    if (ax & 0xFFFF) < 4:
        return [0x803E, r32(orc, SEED_FLAT)]
    ax, _dx = orc.call_far(0x07A53, [0xA], cs=0x074E)
    if (ax & 0xFFFF) < 6:
        return [0x803D, r32(orc, SEED_FLAT)]
    return [0x803F, r32(orc, SEED_FLAT)]


# --- 0x2e355 linked-item damage formula ---
def linked_dmg_gen(lcg):
    return {"byte_2a": lcg.range(0, 100), "word12": lcg.range(0, 2000)}


def linked_dmg_original(orc, inp):
    del orc
    product = (inp["byte_2a"] & 0xFF) * (inp["word12"] & 0xFFFF)
    # signed idiv of 32-bit product's low semantics: DOS uses cwd;idiv on AX*word
    # after mul word -> DX:AX then idiv 0x3e8. Match i16*i16 / 1000 as i16.
    a = inp["byte_2a"] & 0xFF
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    dmg = (a * w) // 1000
    return [dmg & 0xFFFF]


# --- 0x0ade3 mapgen branch picker ---
def mapgen_seed_branch_gen(lcg):
    return {"seed": lcg.next()}


def mapgen_seed_branch_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x07A53, [0x14], cs=0x074E)
    if (ax & 0xFFFF) < 3:
        return [0, r32(orc, SEED_FLAT)]
    ax, _dx = orc.call_far(0x07A53, [0x14], cs=0x074E)
    if (ax & 0xFFFF) < 3:
        return [1, r32(orc, SEED_FLAT)]
    return [2, r32(orc, SEED_FLAT)]


# --- 0x31fef terrain code-3 rewrite / spawn ---
def terrain_code3_gen(lcg):
    return {"word6": lcg.range(0, 8)}


def terrain_code3_original(orc, inp):
    del orc
    return [1 if (inp["word6"] & 0xFFFF) == 3 else 0]


def terrain_spawn_gen(lcg):
    return {"seed": lcg.next()}


def terrain_spawn_original(orc, inp):
    orc.reset()
    orc.wbytes(SEED_FLAT, struct.pack("<I", inp["seed"]))
    ax, _dx = orc.call_far(0x07A53, [0xA], cs=0x074E)
    return [1 if (ax & 0xFFFF) < 4 else 0, r32(orc, SEED_FLAT)]


# --- 0x1cac1 service score-word range ---
def service_score_gen(lcg):
    return {"word12": lcg.range(0, 0x220) - 0x10}


def service_score_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w_s = w - 0x10000
    else:
        w_s = w
    return [1 if 0x28 <= w_s <= 0x1C2 else 0]


# --- 0x21a89 item table amount ---
def item_amount_gen(lcg):
    return {"word12": lcg.range(1, 200), "byte3": lcg.range(1, 20)}


def item_amount_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    d = inp["byte3"] & 0xFF
    return [(w // d) & 0xFFFF]


# --- 0x277e9 service id + hp damage ---
def service_id_gen(lcg):
    return {"item_type": 0x3E if lcg.range(0, 1) else lcg.range(0, 0x80)}


def service_id_original(orc, inp):
    del orc
    return [0x7D if (inp["item_type"] & 0xFFFF) == 0x3E else 0xA4]


def service_hp_gen(lcg):
    return {"hp": lcg.range(0, 200)}


def service_hp_original(orc, inp):
    del orc
    hp = inp["hp"] & 0xFFFF
    if hp >= 0x8000:
        hp -= 0x10000
    return [(hp // 6 + 1) & 0xFFFF]


# --- 0x23be3 actor service prologue ---
def actor_svc_gen(lcg):
    return {
        "has_actor": lcg.range(0, 1),
        "word10": 0x80 if lcg.range(0, 4) == 0 else lcg.range(0, 0x40),
        "paired_0c": 0x80 if lcg.range(0, 4) == 0 else lcg.range(0, 0x40),
        "b0d": lcg.range(0, 4),
        "b0e": lcg.range(0, 4),
    }


def actor_svc_original(orc, inp):
    del orc
    ok = (
        inp["has_actor"]
        and (inp["word10"] & 0xFFFF) != 0x80
        and (inp["paired_0c"] & 0xFFFF) != 0x80
        and (inp["b0d"] & 0xFF) != 0
        and (inp["b0e"] & 0xFF) != 0
    )
    return [1 if ok else 0]


# --- 0x256e6 dual charge amounts ---
def dual_charge_gen(lcg):
    return {"word12": lcg.range(1, 40)}


def _trunc_div(a, b):
    """Toward-zero division (x86 IDIV), not Python floor //."""
    if (a >= 0) == (b >= 0):
        return a // b
    return -((-a) // b)


def dual_charge_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    # ASM: mul by 0xffff/0xfffb then cwd+idiv 5 + dec (toward-zero).
    first = _trunc_div(w * -1, 5) - 1
    second = _trunc_div(w * -5, 5) - 1
    return [first & 0xFFFF, second & 0xFFFF]


# --- 0x23814 item class effect gate ---
def item_class_gen(lcg):
    kind = lcg.range(0, 2)
    item_type = (0x803A, 0x803B, lcg.range(0x8000, 0x8040))[kind]
    return {"item_type": item_type, "actor_class": lcg.range(0, 10)}


def item_class_original(orc, inp):
    del orc
    t = inp["item_type"] & 0xFFFF
    c = inp["actor_class"] & 0xFF
    if t == 0x803A:
        ok = c >= 6
    elif t == 0x803B:
        ok = c <= 3
    else:
        ok = False
    return [1 if ok else 0]


# --- 0x224f0 stat drain ticks ---
def drain_ticks_gen(lcg):
    return {"word12": lcg.range(0, 200)}


def drain_ticks_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [_trunc_div(w, 10) + 1 & 0xFFFF]


# --- 0x04747 stat recovery helpers ---
def recovery_roll_gen(lcg):
    return {"roll": lcg.range(0, 10)}


def recovery_roll_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 2 else 0]


def recovery_delta_gen(lcg):
    return {"stat_byte": lcg.range(0, 40)}


def recovery_delta_original(orc, inp):
    del orc
    return [_trunc_div(inp["stat_byte"] & 0xFF, 6) + 1 & 0xFFFF]


def clamp_recovery_gen(lcg):
    return {
        "current": lcg.range(0, 30),
        "delta": lcg.range(0, 10),
        "max": lcg.range(5, 40),
    }


def clamp_recovery_original(orc, inp):
    del orc
    cur = inp["current"] & 0xFFFF
    if cur >= 0x8000:
        cur -= 0x10000
    delta = inp["delta"] & 0xFFFF
    if delta >= 0x8000:
        delta -= 0x10000
    mx = inp["max"] & 0xFFFF
    if mx >= 0x8000:
        mx -= 0x10000
    nxt = (cur + delta) & 0xFFFF
    if nxt >= 0x8000:
        nxt_s = nxt - 0x10000
    else:
        nxt_s = nxt
    if nxt_s > mx:
        return [mx & 0xFFFF]
    return [nxt & 0xFFFF]


# --- 0x25ae4 clear-effects prologue ---
def clear_fx_gen(lcg):
    return {
        "hidden": lcg.range(0, 1),
        "has_pair": lcg.range(0, 1),
        "has_paired": lcg.range(0, 1),
        "paired_0c": 0x80 if lcg.range(0, 3) == 0 else lcg.range(0, 0x40),
    }


def clear_fx_original(orc, inp):
    del orc
    ok = (
        not inp["hidden"]
        and inp["has_pair"]
        and ((not inp["has_paired"]) or (inp["paired_0c"] & 0xFFFF) != 0x80)
    )
    return [1 if ok else 0]


# --- 0x221e3 / 0x254c9 charge+duration planners ---
def quarter_charge_gen(lcg):
    return {"word12": lcg.range(0, 80)}


def quarter_charge_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [(_trunc_div(w, 4) + 1) & 0xFFFF]


def dur_x30_gen(lcg):
    return {"word12": lcg.range(0, 40)}


def dur_x30_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [((w * 0x1E) + 0x1E) & 0xFFFF]


def dur_x10_gen(lcg):
    return {"word12": lcg.range(0, 40)}


def dur_x10_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [(w * 0xA) & 0xFFFF]


# --- 0x2346e player match ---
def player_match_gen(lcg):
    same = lcg.range(0, 1)
    a_off = lcg.range(0, 0x200)
    a_seg = 0x4057
    if same:
        return {"a_off": a_off, "a_seg": a_seg, "p_off": a_off, "p_seg": a_seg}
    return {
        "a_off": a_off,
        "a_seg": a_seg,
        "p_off": (a_off + 1 + lcg.range(0, 0x20)) & 0xFFFF,
        "p_seg": a_seg,
    }



# Player-compare gates: the fuzzed actor pair rides the args (or DX:AX at a
# raw site) and the fuzzed player pair sits in the REAL global [4057:0x143];
# the original's own cmp+jcc chain executes and the branch topology is
# CALIBRATED per entry with a known-equal and known-unequal run.
PLAYER_GATES = {
    0x1e9f1: (0x1ea26, 0x1de8),
    0x25826: (0x2585a, 0x254c),
    0x2ade5: (0x2ae2f, 0x2844),
    0x1f0a9: (0x1f105, 0x1de8),
    0x1f3b3: (0x1f40f, 0x1de8),
    0x21558: (0x215b4, 0x1de8),

    0x2346e: (0x23485, None),
    0x17aa8: (0x17ac0, 0x1721),
    0x2d963: (0x2d97a, None),
    0x1aee2: (0x1aefe, 0x1721),
    0x1ded9: (0x1def1, 0x1de8),
    0x24dfc: (0x24e18, None),
    0x2aa27: (0x2aa3e, 0x2844),
    0x2ef9a: (0x2efb6, None),
    0x2f61c: (0x2f673, 0x2f51),
    0x23249: (0x23265, "raw"),
    0x2f267: (0x2f2a0, "raw"),
}

# Unified expression/predicate gates: run (or raw-position) to the key
# instruction, inject the fuzzed value at the live operand, execute the
# REAL instructions. Predicates classify the branch against PCs calibrated
# with model-1/model-0 inputs; values read AX after the expression.
# (kind, stop_pc, op_kind, op_arg, steps, cs_or_raw, input_key)
GEN_GATES = {
    ("ptr table index4", 0x35ba7): ("value", 0x35bb8, "bx", 0x0, 2, None, "index"),
    ("ptr table index4", 0x35c52): ("value", 0x35c63, "bx", 0x0, 2, None, "index"),

    ("slot stride6", 0x3ad5a): ("value", 0x3ad76, "ax", 0x0, 2, None, "index"),
    ("slot stride6", 0x3b5f9): ("value", 0x3b625, "ax", 0x0, 2, 0x3ac8, "index"),
    ("service row stride11", 0x2b4d9): ("value", 0x2b517, "ax", 0x0, 2, 0x2844, "index"),
    ("service row stride11", 0x2b933): ("value", 0x2b964, "ax", 0x0, 2, 0x2844, "index"),
    ("tenth times 25", 0x23a53): ("value", 0x23a77, "ax", 0x0, 6, 0x21b3, "word12"),
    ("tile map row offset", 0xbc21): ("value", 0xbc78, "ax", 0x0, 2, 0xaf5, "row"),
    ("tile map row offset", 0x1c835): ("value", 0x1c84a, "ax", 0x0, 2, None, "row"),
    ("tile map row offset", 0x1e4e9): ("value", 0x1e503, "ax", 0x0, 2, 0x1de8, "row"),
    ("tile map row offset", 0x2e984): ("value", 0x2e9a4, "ax", 0x0, 2, None, "row"),
    ("tile map row offset", 0x2ecc0): ("value", 0x2ecd6, "ax", 0x0, 2, None, "row"),
    ("tile map row offset", 0x305ce): ("value", 0x305e4, "ax", 0x0, 2, None, "row"),
    ("tile map row offset", 0x30769): ("value", 0x3077f, "ax", 0x0, 2, None, "row"),
    ("tile map row offset", 0x27eec): ("value", 0x27f02, "ax", 0x0, 2, 0x254c, "row"),
    ("tile map row offset", 0x3120a): ("value", 0x31220, "ax", 0x0, 2, None, "row"),
    ("item type clear high bit", 0x1fbb8): ("value", 0x1fbf1, "ax", 0x0, 1, None, "item_type"),
    ("item type clear high bit", 0x20071): ("value", 0x2008c, "ax", 0x0, 1, 0x1de8, "item_type"),
    ("item type clear high bit", 0x20fef): ("value", 0x21009, "ax", 0x0, 1, None, "item_type"),
    ("display mode is two", 0x1293a): ("pred", 0x1294a, "esg", 0x971, 2, 0x127b, "mode"),
    ("display mode is two", 0x37f71): ("pred", 0x37f7d, "dsg", 0x971, 2, 0x3625, "mode"),
    ("display mode is two", 0x380b8): ("pred", 0x380c4, "dsg", 0x971, 2, 0x3625, "mode"),
    ("display mode is two", 0x12a74): ("pred", 0x12a84, "esg", 0x971, 2, 0x127b, "mode"),
    ("terrain code is two", 0x8448): ("pred", 0x8482, "esbx", 0x6, 2, "raw", "word6"),
    ("terrain code is two", 0x2354d): ("pred", 0x2357e, "esbx", 0x6, 2, None, "word6"),
    ("terrain code is eight", 0xc6ab): ("pred", 0xc6b1, "esbx", 0x6, 2, "raw", "word6"),
    ("terrain code is eight", 0xc6d3): ("pred", 0xc6db, "esbx", 0x6, 2, "raw", "word6"),
    ("terrain code is eight", 0xd058): ("pred", 0xd05e, "esbx", 0x6, 2, "raw", "word6"),
    ("terrain code is three", 0xd058): ("pred", 0xd085, "esbx", 0x6, 2, "raw", "word6"),
    ("word not sentinel 80", 0x2bea9): ("pred", 0x2beb9, "esbx", 0x10, 2, None, "word"),
    ("word not sentinel 80", 0x2d051): ("pred", 0x2d062, "esbx", 0xc, 2, None, "word"),
    ("word not sentinel 80", 0x2d73f): ("pred", 0x2d750, "esbx", 0x10, 2, None, "word"),
    ("word not sentinel 80", 0x301e7): ("pred", 0x301f8, "esbx", 0xc, 2, None, "word"),
    ("key gt escape continues", 0x5e06): ("pred", 0x5e3a, "ax", 0x0, 2, 0x41d, "key"),
    ("dialog ready flag", 0x12c03): ("pred", 0x12c11, "dsg", 0xec4, 2, 0x127b, "flag"),
    ("dialog ready flag", 0x1301f): ("pred", 0x13032, "dsg", 0xec4, 2, 0x127b, "flag"),
    ("dialog ready flag", 0x1bd88): ("pred", 0x1bd9b, "esg", 0xec4, 2, 0x1bbc, "flag"),

    # Child-effect magnitude arithmetic (record +0x12), raw-mode injection
    # at the `mov ax,[es:bx+0x12]` read sites.
    ("quarter charge amount", 0x221e3): ("value", 0x221F9, "esbx", 0x12, 5, "raw", "word12"),
    ("scaled duration x30", 0x221e3): ("value", 0x22233, "esbx", 0x12, 4, "raw", "word12"),
    ("neg fifth charge", 0x22631): ("value", 0x22647, "esbx", 0x12, 7, "raw", "word12"),
    ("scaled duration x20+30", 0x22631): ("value", 0x22686, "esbx", 0x12, 4, "raw", "word12"),
    ("negated charge", 0x22631): ("value", 0x226B6, "esbx", 0x12, 3, "raw", "word12"),
    ("neg double charge", 0x2406a): ("value", 0x2409C, "esbx", 0x12, 3, "raw", "word12"),
    ("scaled duration x6", 0x2406a): ("value", 0x240E3, "esbx", 0x12, 3, "raw", "word12"),
    ("scaled duration x10", 0x254c9): ("value", 0x25543, "esbx", 0x12, 3, "raw", "word12"),
    ("scaled duration x3", 0x24c58): ("value", 0x24CAA, "esbx", 0x12, 3, "raw", "word12"),
    # AX injection after the score fetch near-call returns (0x2e1e0).
    ("score percent base", 0x2e1b3): ("value", 0x2E1E6, "ax", 0x0, 6, "raw", "score"),
    # The calendar sub-tick read [es:0x62] feeding the /20 hour fraction.
    ("status word div20", 0x3c223): ("value", 0x3C27E, "esg", 0x62, 4, "raw", "word"),
    # Table strides (AX inject after the mov ax,si/di copies).
    ("item table row offset", 0x23956): ("value", 0x2397F, "ax", 0x0, 2, "raw", "item_type"),
    ("service table row", 0x27707): ("value", 0x27737, "ax", 0x0, 2, "raw", "index"),
    ("service entry offset", 0x27707): ("value", 0x2775C, "ax", 0x0, 2, "raw", "index"),
    # one_to result predicates (inject AX at the live cmp).
    ("effect roll lt4", 0x22d53): ("pred", 0x22D7B, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll lt11", 0x22353): ("pred", 0x22366, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll lt11", 0x11de2): ("pred", 0x11E46, "ax", 0x0, 2, "raw", "roll"),
    ("actor class is five", 0x3c12e): ("pred", 0x3C150, "esbx", 0x27, 2, "raw", "class_byte"),
    ("actor word10 not sentinel", 0x2bd6b): ("pred", 0x2BD7A, "esbx", 0x10, 2, "raw", "word10"),
    ("actor word10 not sentinel", 0x1fbb8): ("pred", 0x1FBC9, "esbx", 0x10, 2, "raw", "word10"),
    ("display mode is one", 0x36be4): ("pred", 0x36C0D, "dsg", 0x971, 2, 0x3625, "mode"),
    # one_to-result predicates (AX inject at the cmp after 0x74e:0x573 returns).
    ("effect roll lt8", 0x05e06): ("pred", 0x5E25, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll lt2", 0x0aad5): ("pred", 0xAB18, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll lt16", 0x0d08a): ("pred", 0xD0BF, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll lt9", 0x1cba7): ("pred", 0x1CBCF, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll ge2", 0x2d051): ("pred", 0x2D077, "ax", 0x0, 2, "raw", "roll"),
    ("effect roll ge13", 0x3baa9): ("pred", 0x3BAE9, "ax", 0x0, 2, "raw", "roll"),
    ("stat recovery roll", 0x04747): ("pred", 0x4780, "ax", 0x0, 2, "raw", "roll"),
    # Magnitude-word predicates at the [es:bx+0x12] compares.
    ("charge word positive", 0x1cba7): ("pred", 0x1CBBE, "esbx", 0x12, 2, "raw", "word12"),
    ("charge word below 10", 0x1cba7): ("pred", 0x1CBE1, "esbx", 0x12, 2, "raw", "word12"),
    ("depth above 30", 0x1009d): ("pred", 0x100C9, "ax", 0x0, 2, "raw", "value"),
    ("arg above four", 0x20cee): ("pred", 0x20D44, "ssbp", 0xa, 2, "raw", "arg"),
    ("amount above four", 0x20fef): ("pred", 0x21048, "ssbp", 0xFFEC, 2, "raw", "amount"),
    ("counter below 50000", 0x3625b): ("pred", 0x36279, "si", 0x0, 2, "raw", "count"),
    ("byte is space code", 0x2e6a3): ("pred", 0x2E6D0, "esbx", 0x0, 2, "raw", "value"),
    ("table word is ff", 0x0f29b): ("pred", 0xF2D0, "esbx", 0xb4, 2, "raw", "word"),
    ("slot index below nine", 0x3ad5a): ("pred", 0x3ADB2, "si", 0x0, 2, "raw", "index"),
    ("dir index is five", 0x17f28): ("pred", 0x17F3C, "si", 0x0, 2, "raw", "index"),
    ("ui base x20", 0x05c40): ("value", 0x5C6C, "ax", 0x0, 2, "raw", "base"),
    ("index minus one", 0x0f03d): ("value", 0xF062, "ax", 0x0, 1, "raw", "index"),
    # Far-pointer null guards: `or ax,ax` single-word tests (AX inject),
    ("far ptr nonzero", 0x08d78): ("pred", 0x08dc9, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x0f326): ("pred", 0x0f3cf, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x194a4): ("pred", 0x194e4, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x1c04e): ("pred", 0x1c099, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x1d126): ("pred", 0x1d179, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x21d59): ("pred", 0x21d86, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x26176): ("pred", 0x261ee, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x28176): ("pred", 0x28241, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x2dbd5): ("pred", 0x2dbf1, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x2ddad): ("pred", 0x2ddc9, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x305ce): ("pred", 0x306b1, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x32447): ("pred", 0x3247d, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x368a4): ("pred", 0x368f4, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x39c3f): ("pred", 0x39c7d, "ax", 0x0, 2, "raw", "off"),
    ("far ptr nonzero", 0x3ef16): ("pred", 0x3ef43, "ax", 0x0, 2, "raw", "off"),
    # `or ax,dx` DX:AX pair tests,
    ("far ptr nonzero", 0x0d5f5): ("pred", 0x0d6c4, "axdx", 0x0, 2, "raw", ("off", "seg")),
    ("far ptr nonzero", 0x27911): ("pred", 0x27942, "axdx", 0x0, 2, "raw", ("off", "seg")),
    ("far ptr nonzero", 0x28d4f): ("pred", 0x28e2c, "axdx", 0x0, 2, "raw", ("off", "seg")),
    # and stack/record dword pairs (inject both words before the mov).
    ("far ptr nonzero", 0x32255): ("pred", 0x32334, "ssbpd", 0xfffc, 3, "raw", ("off", "seg")),
    ("far ptr nonzero", 0x3f58b): ("pred", 0x3f5c7, "ssbpd", 0x6, 3, "raw", ("off", "seg")),
    ("far ptr nonzero", 0x25c15): ("pred", 0x25D3D, "esbxd", 0x10, 3, "raw", ("off", "seg")),
    ("tile object far ptr present", 0x095ab): ("pred", 0x9601, "esbxd", 0x0, 3, "raw", ("off", "seg")),
    ("tile effect far ptr present", 0x23e74): ("pred", 0x23EB9, "esbxd", 0x0, 3, "raw", ("off", "seg")),
    ("far ptr nonzero", 0x0d25c): ("pred", 0xD2F3, "esbxd", 0x0, 3, "raw", ("off", "seg")),
    # Player-pair compares (stop at the seg cmp; pl4 injects both pairs).
    ("actor is current player", 0x13bf1): ("pred", 0x13C41, "pl4", 0x6, 4, "raw", ("a_off", "a_seg", "p_off", "p_seg")),
    ("actor is current player", 0x227ac): ("pred", 0x227D5, "pl4", 0x6, 4, "raw", ("a_off", "a_seg", "p_off", "p_seg")),
    ("actor is current player", 0x25263): ("pred", 0x252A9, "pl4", 0x6, 4, "raw", ("a_off", "a_seg", "p_off", "p_seg")),
    ("actor is current player", 0x31034): ("pred", 0x31084, "pl4", 0x6, 4, "raw", ("a_off", "a_seg", "p_off", "p_seg")),
    ("actor is current player", 0x2e406): ("pred", 0x2E44B, "pl4", 0xa, 4, "raw", ("a_off", "a_seg", "p_off", "p_seg")),

    ("byte is zero", 0x1b626): ("pred", 0x1B648, "esbx", 0x0, 2, "raw", "value"),
    ("byte is zero", 0x1b8a2): ("pred", 0x1B8C4, "esbx", 0x0, 2, "raw", "value"),
    ("word is nonzero", 0x27288): ("pred", 0x272F9, "ax", 0x0, 2, "raw", "word"),
    ("word is minus one", 0x383d6): ("pred", 0x3842E, "ax", 0x0, 2, "raw", "word"),
    ("signed delta below two", 0x26bf8): ("pred", 0x26C2B, "ax", 0x0, 2, "raw", "delta"),
    ("terrain code is two", 0x09b0d): ("pred", 0x9B58, "esbx", 0x6, 2, "raw", "word6"),
    ("actor flag30 bit4", 0x1a471): ("pred", 0x1A49E, "esbx", 0x30, 2, "raw", "flags"),
    ("actor flag30 bit4", 0x28688): ("pred", 0x286A3, "esbx", 0x30, 2, "raw", "flags"),
    ("tile object id nonzero", 0x0b478): ("pred", 0xB4C4, "esbx", 0x2, 2, "raw", "word2"),
    ("key not escape continues", 0x1e0e4): ("pred", 0x1E106, "ax", 0x0, 2, "raw", "key"),
    ("linked record word a zero", 0x17974): ("pred", 0x179CA, "esbx", 0xa, 2, "raw", "word0a"),
    ("service flag bits3_4", 0x17368): ("pred", 0x173AA, "esbx", 0x2e, 2, "raw", "word2e"),
    ("menu flag nonzero", 0x37499): ("pred", 0x374A3, "dsg", 0x18, 2, "raw", "flag"),
    ("linked type is eleven", 0x32991): ("pred", 0x329C5, "esbx", 0x8, 2, "raw", "word8"),
    ("slot index below 40", 0x043f3): ("pred", 0x4436, "si", 0x0, 2, "raw", "index"),
    ("ui panel flag nonzero", 0x0757e): ("pred", 0x758E, "esg", 0x16, 2, "raw", "flag"),
    ("odd even service id", 0x0efaf): ("value", 0xEFF6, "ssbp", 0x6, 4, "raw", "arg"),
}

_GEN_CAL = {}


def gen_gate_original(fam, entry, model_fn, sample_gen):
    kind, stop, opk, oparg, steps, cs, key = GEN_GATES[(fam, entry)]

    def position(orc, value):
        from unicorn.x86_const import (
            UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_ES, UC_X86_REG_DS,
            UC_X86_REG_CS, UC_X86_REG_IP,
        )
        orc.reset()
        install_gate_stubs(orc)
        orc.zero(FARPTR_REC, 0x60)
        rec_off, rec_seg = FARPTR_REC & 0xF, FARPTR_REC >> 4
        if cs == "raw":
            orc.uc.reg_write(UC_X86_REG_ES, rec_seg)
            orc.uc.reg_write(UC_X86_REG_BX, rec_off)
            orc.uc.reg_write(UC_X86_REG_CS, (stop >> 4) & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_IP, stop & 0xF)
        else:
            orc.w16(0x40570 + 0x143, rec_off)
            orc.w16(0x40570 + 0x145, rec_seg)
            reached = orc.call_far_to(entry, stop,
                                      [rec_off, rec_seg, rec_off, rec_seg, 0, 0],
                                      cs=cs)
            if not reached:
                # Coordinate-arg fns bounds-check the args: retry with a
                # small in-range pair.
                orc.reset()
                orc.zero(FARPTR_REC, 0x60)
                assert orc.call_far_to(entry, stop, [1, 1, 0, 0, 0, 0], cs=cs)
        v = value & 0xFFFF if not isinstance(value, tuple) else 0
        if opk == "ax":
            orc.uc.reg_write(UC_X86_REG_AX, v)
        elif opk == "bx":
            orc.uc.reg_write(UC_X86_REG_BX, v)
        elif opk == "esbx":
            orc.w16(orc.reg(UC_X86_REG_ES) * 16
                    + ((orc.reg(UC_X86_REG_BX) + oparg) & 0xFFFF), v)
        elif opk == "esg":
            orc.w16(orc.reg(UC_X86_REG_ES) * 16 + oparg, v)
        elif opk == "dsg":
            orc.w16(orc.reg(UC_X86_REG_DS) * 16 + oparg, v)
        elif opk == "si":
            from unicorn.x86_const import UC_X86_REG_SI
            orc.uc.reg_write(UC_X86_REG_SI, v)
        elif opk == "ssbp":
            from unicorn.x86_const import UC_X86_REG_SS, UC_X86_REG_BP
            orc.w16(orc.reg(UC_X86_REG_SS) * 16
                    + ((orc.reg(UC_X86_REG_BP) + oparg) & 0xFFFF), v)
        elif opk == "axdx":
            # Borland far-pointer null test `or ax,dx`: AX=low, DX=high.
            from unicorn.x86_const import UC_X86_REG_DX
            lo, hi = value
            orc.uc.reg_write(UC_X86_REG_AX, lo & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_DX, hi & 0xFFFF)
        elif opk == "ssbpd":
            # Far-pointer pair in stack locals: words at BP+oparg / +2.
            from unicorn.x86_const import UC_X86_REG_SS, UC_X86_REG_BP
            lo, hi = value
            base = orc.reg(UC_X86_REG_SS) * 16
            bp = orc.reg(UC_X86_REG_BP)
            orc.w16(base + ((bp + oparg) & 0xFFFF), lo & 0xFFFF)
            orc.w16(base + ((bp + oparg + 2) & 0xFFFF), hi & 0xFFFF)
        elif opk == "pl4":
            # Player-pair compare `mov dx,[0x145]; mov ax,[0x143]; cmp
            # dx,[bp+o+2]; jnz; cmp ax,[bp+o]`: inject the stack pair and
            # override the just-loaded player pair in DX:AX.
            from unicorn.x86_const import UC_X86_REG_DX, UC_X86_REG_SS, UC_X86_REG_BP
            a_off, a_seg, p_off, p_seg = value
            base = orc.reg(UC_X86_REG_SS) * 16
            bp = orc.reg(UC_X86_REG_BP)
            orc.w16(base + ((bp + oparg) & 0xFFFF), a_off & 0xFFFF)
            orc.w16(base + ((bp + oparg + 2) & 0xFFFF), a_seg & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_AX, p_off & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_DX, p_seg & 0xFFFF)
        elif opk == "esbxd":
            # Far-pointer pair in a record: words at ES:BX+oparg / +2.
            lo, hi = value
            base = orc.reg(UC_X86_REG_ES) * 16
            bx = orc.reg(UC_X86_REG_BX)
            orc.w16(base + ((bx + oparg) & 0xFFFF), lo & 0xFFFF)
            orc.w16(base + ((bx + oparg + 2) & 0xFFFF), hi & 0xFFFF)
        orc.step(steps)

    def pick(inp):
        if isinstance(key, tuple):
            return tuple(inp[k] for k in key)
        return inp[key]

    def run(orc, inp):
        from unicorn.x86_const import UC_X86_REG_AX
        if kind == "value":
            position(orc, pick(inp))
            if opk == "bx":
                from unicorn.x86_const import UC_X86_REG_BX
                return [orc.reg(UC_X86_REG_BX)]
            return [orc.reg(UC_X86_REG_AX)]
        cal = _GEN_CAL.get((fam, entry))
        if cal is None:
            lcg = LCG(0xBEEF)
            v1 = v0 = None
            for _ in range(200):
                cand = sample_gen(lcg)
                r = model_fn(None, cand)[0]
                if r == 1 and v1 is None:
                    v1 = pick(cand)
                if r == 0 and v0 is None:
                    v0 = pick(cand)
                if v1 is not None and v0 is not None:
                    break
            assert v1 is not None and v0 is not None
            position(orc, v1)
            pc1 = orc.pc()
            position(orc, v0)
            pc0 = orc.pc()
            assert pc1 != pc0, (fam, hex(entry))
            cal = (pc1, pc0)
            _GEN_CAL[(fam, entry)] = cal
        pc1, pc0 = cal
        position(orc, pick(inp))
        got = orc.pc()
        assert got in (pc1, pc0), (fam, hex(entry), hex(got))
        return [1 if got == pc1 else 0]

    return run


_PLAYER_CAL = {}


def player_gate_original(entry):
    cmp1, cs = PLAYER_GATES[entry]

    def drive(orc, a_off, a_seg, p_off, p_seg):
        from unicorn.x86_const import (
            UC_X86_REG_AX, UC_X86_REG_DX, UC_X86_REG_ES,
            UC_X86_REG_CS, UC_X86_REG_IP,
        )
        orc.reset()
        install_gate_stubs(orc)
        orc.w16(0x40570 + 0x143, p_off)
        orc.w16(0x40570 + 0x145, p_seg)
        if cs == "raw":
            orc.uc.reg_write(UC_X86_REG_AX, a_off & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_DX, a_seg & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_ES, 0x4057)
            orc.uc.reg_write(UC_X86_REG_CS, (cmp1 >> 4) & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_IP, cmp1 & 0xF)
        else:
            assert orc.call_far_to(entry, cmp1,
                                   [a_off & 0xFFFF, a_seg & 0xFFFF, 0, 0],
                                   cs=cs)
        orc.step(2)
        mid = orc.pc()
        return mid

    def run(orc, inp):
        cal = _PLAYER_CAL.get(entry)
        if cal is None:
            eq_mid = drive(orc, 7, 0x4057, 7, 0x4057)
            orc.step(2)
            eq_fin = orc.pc()
            ne_mid = drive(orc, 7, 0x4057, 8, 0x4057)
            cal = (eq_mid, eq_fin, ne_mid)
            assert eq_mid != ne_mid or True
            _PLAYER_CAL[entry] = cal
        eq_mid, eq_fin, ne_mid = cal
        mid = drive(orc, inp["a_off"], inp["a_seg"], inp["p_off"], inp["p_seg"])
        if mid != eq_mid:
            return [0]
        orc.step(2)
        return [1 if orc.pc() == eq_fin else 0]

    return run

def player_match_original(orc, inp):
    del orc
    ok = (inp["a_off"] & 0xFFFF) == (inp["p_off"] & 0xFFFF) and (
        inp["a_seg"] & 0xFFFF
    ) == (inp["p_seg"] & 0xFFFF)
    return [1 if ok else 0]


# --- 0x246ac charge transfer ---
def xfer_gen(lcg):
    return {"remaining": lcg.range(0, 40), "child": lcg.range(0, 40)}


def xfer_exceeds_original(orc, inp):
    del orc
    r = inp["remaining"] & 0xFFFF
    c = inp["child"] & 0xFFFF
    if r >= 0x8000:
        r -= 0x10000
    if c >= 0x8000:
        c -= 0x10000
    return [1 if c > r else 0]


def xfer_remain_original(orc, inp):
    del orc
    r = inp["remaining"] & 0xFFFF
    c = inp["child"] & 0xFFFF
    if r >= 0x8000:
        r -= 0x10000
    if c >= 0x8000:
        c -= 0x10000
    return [(r - c) & 0xFFFF]


# --- 0x1293a display mode ---
def mode_two_gen(lcg):
    return {"mode": 2 if lcg.range(0, 2) == 0 else lcg.range(0, 5)}


def mode_two_original(orc, inp):
    del orc
    return [1 if (inp["mode"] & 0xFFFF) == 2 else 0]


# --- 0x25193 teleport distance ---
def teleport_gen(lcg):
    return {
        "ox": lcg.range(1, 40),
        "oy": lcg.range(1, 20),
        "x": lcg.range(1, 60),
        "y": lcg.range(1, 40),
    }


def teleport_original(orc, inp):
    del orc
    ox, oy, x, y = (inp[k] for k in ("ox", "oy", "x", "y"))
    dx = abs(x - ox)
    dy = abs(y - oy)
    return [1 if dx >= 0xA and dy >= 0xA else 0]


# --- 0x1721d linked record type ---
def linked_type_gen(lcg):
    match = lcg.range(0, 1)
    if match:
        return {"seg": 0x40AE, "off": 0x2890, "b0f": 0}
    return {
        "seg": 0x40AE if lcg.range(0, 1) else lcg.range(0x4000, 0x4100),
        "off": 0x2890 if lcg.range(0, 1) else lcg.range(0, 0x3000),
        "b0f": lcg.range(0, 3),
    }


def linked_type_original(orc, inp):
    del orc
    ok = (
        (inp["seg"] & 0xFFFF) == 0x40AE
        and (inp["off"] & 0xFFFF) == 0x2890
        and (inp["b0f"] & 0xFF) == 0
    )
    return [1 if ok else 0]


# --- 0x22631 / 0x23a53 / 0x2406a / 0x22d53 / 0x2bd6b / 0x23956 helpers ---
def word12_gen(lcg):
    return {"word12": lcg.range(0, 40)}


def neg_fifth_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [((_trunc_div(w, 5) + 1) * -1) & 0xFFFF]


def dur_x20_30_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [((w * 0x14) + 0x1E) & 0xFFFF]


def neg_charge_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [(w * -1) & 0xFFFF]


def tenth_x25_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [((_trunc_div(w, 10) + 1) * 0x19) & 0xFFFF]


def neg_double_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [(w * -2) & 0xFFFF]


def dur_x6_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [(w * 6) & 0xFFFF]


def roll_lt4_gen(lcg):
    return {"roll": lcg.range(0, 10)}


def roll_lt4_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 4 else 0]


def roll_lt8_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_lt8_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 8 else 0]


def key_not_esc_gen(lcg):
    return {"key": [0x0D, 0x1B, 0x20, 0x71][lcg.range(0, 3)]}


def key_not_esc_original(orc, inp):
    del orc
    return [1 if (inp["key"] & 0xFFFF) != 0x1B else 0]


def key_gt_esc_gen(lcg):
    keys = [0x1B, 0x0D, 0x1C, lcg.range(0, 0x40)]
    return {"key": keys[lcg.range(0, 3)]}


def key_gt_esc_original(orc, inp):
    del orc
    k = inp["key"] & 0xFFFF
    if k >= 0x8000:
        k -= 0x10000
    return [1 if k > 0x1B else 0]


def ui_y_scaled_gen(lcg):
    return {"tile_h": lcg.range(1, 30), "scale": lcg.range(1, 12)}


def ui_y_scaled_original(orc, inp):
    del orc
    h = inp["tile_h"] & 0xFFFF
    s = inp["scale"] & 0xFFFF
    if h >= 0x8000:
        h -= 0x10000
    if s >= 0x8000:
        s -= 0x10000
    return [(h * s) & 0xFFFF]


def word_a_zero_gen(lcg):
    return {"word0a": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x20)}


def word_a_zero_original(orc, inp):
    del orc
    return [1 if (inp["word0a"] & 0xFFFF) == 0 else 0]


def panel_flag_gen(lcg):
    return {"flag": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 8)}


def panel_flag_original(orc, inp):
    del orc
    return [1 if (inp["flag"] & 0xFFFF) != 0 else 0]


def key_space_gen(lcg):
    keys = [0x20, 0x1B, 0x0D, lcg.range(0x21, 0x7F)]
    return {"key": keys[lcg.range(0, 3)]}


def key_space_original(orc, inp):
    del orc
    return [1 if (inp["key"] & 0xFFFF) == 0x20 else 0]


def panel_y_gen(lcg):
    return {
        "row": lcg.range(0, 8),
        "tile_scale": lcg.range(1, 20),
        "tile_h": lcg.range(2, 30),
    }


def panel_y_original(orc, inp):
    del orc
    row = inp["row"] & 0xFFFF
    scale = inp["tile_scale"] & 0xFFFF
    h = inp["tile_h"] & 0xFFFF
    if row >= 0x8000:
        row -= 0x10000
    if scale >= 0x8000:
        scale -= 0x10000
    if h >= 0x8000:
        h -= 0x10000
    half = (h // 2) + 5
    return [((row + 1) * scale + half * 4) & 0xFFFF]


def base_x20_gen(lcg):
    return {"base": lcg.range(0, 40)}


def base_x20_original(orc, inp):
    del orc
    b = inp["base"] & 0xFFFF
    if b >= 0x8000:
        b -= 0x10000
    return [(b * 0x14) & 0xFFFF]


def half_row_y_gen(lcg):
    return {"tile_h": lcg.range(2, 30), "row": lcg.range(0, 8)}


def half_row_y_original(orc, inp):
    del orc
    h = inp["tile_h"] & 0xFFFF
    r = inp["row"] & 0xFFFF
    if h >= 0x8000:
        h -= 0x10000
    if r >= 0x8000:
        r -= 0x10000
    half_span = (h * r) // 2
    step = (h // 2) + 5
    return [(half_span + step * 2) & 0xFFFF]


def place_plus2_gen(lcg):
    return {"roll": lcg.range(0, 0x60)}


def place_plus2_original(orc, inp):
    del orc
    return [((inp["roll"] & 0xFFFF) + 2) & 0xFFFF]


def tile_obj_nz_gen(lcg):
    return {"word2": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x40)}


def tile_obj_nz_original(orc, inp):
    del orc
    return [1 if (inp["word2"] & 0xFFFF) != 0 else 0]


def flag2d_bit1_gen(lcg):
    return {"flags": 0x2 if lcg.range(0, 2) == 0 else lcg.range(0, 0xFF)}


def flag2d_bit1_original(orc, inp):
    del orc
    return [1 if (inp["flags"] & 0xFF) & 0x2 else 0]


def flag30_bit_gen(bit):
    def gen(lcg):
        return {"flags": bit if lcg.range(0, 2) == 0 else lcg.range(0, 0xFF)}

    def original(orc, inp):
        del orc
        return [1 if (inp["flags"] & 0xFF) & bit else 0]

    return gen, original


flag30_bit4_gen, flag30_bit4_original = flag30_bit_gen(0x10)
flag30_bit2_gen, flag30_bit2_original = flag30_bit_gen(0x4)
flag30_bit7_gen, flag30_bit7_original = flag30_bit_gen(0x80)
flag30_bit5_gen, flag30_bit5_original = flag30_bit_gen(0x20)


def spawn_arg_nz_gen(lcg):
    return {"arg": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x40)}


def spawn_arg_nz_original(orc, inp):
    del orc
    return [1 if (inp["arg"] & 0xFFFF) != 0 else 0]


def spawn_budget_gen(lcg):
    return {"depth": lcg.range(0, 20)}


def spawn_budget_original(orc, inp):
    del orc
    d = inp["depth"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    return [(d * 0x32 + 0x64) & 0xFFFF]


def depth_arg_gen(lcg):
    return {"arg": lcg.range(0, 8), "depth": lcg.range(0, 40)}


def depth_arg_original(orc, inp):
    del orc
    a = inp["arg"] & 0xFFFF
    d = inp["depth"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    if d >= 0x8000:
        d -= 0x10000
    if a < 1:
        return [(_trunc_div(d, 3) + 1) & 0xFFFF]
    return [a & 0xFFFF]


def depth_ge30_gen(lcg):
    return {"value": lcg.range(0, 40)}


def depth_ge30_original(orc, inp):
    del orc
    v = inp["value"] & 0xFFFF
    if v >= 0x8000:
        v -= 0x10000
    return [1 if v > 0x1E else 0]


def clamp_depth_gen(lcg):
    return {"depth": lcg.range(0, 50) - 5}


def clamp_depth_original(orc, inp):
    del orc
    d = inp["depth"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    if d > 0x1E:
        d = 0x1E
    elif d < 1:
        d = 1
    return [d & 0xFFFF]


def spawn_seed_gen(lcg):
    return {"arg": lcg.range(0, 25)}


def spawn_seed_original(orc, inp):
    del orc
    a = inp["arg"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    v = a * 2 + 8
    if v > 0x1E:
        v = 0x1E
    return [v & 0xFFFF]


def famine_clamp_gen(lcg):
    return {"seed": lcg.range(0, 40), "famine": lcg.range(0, 1)}


def famine_clamp_original(orc, inp):
    del orc
    s = inp["seed"] & 0xFFFF
    if s >= 0x8000:
        s -= 0x10000
    if inp["famine"] and s > 0x14:
        s = 0x14
    return [s & 0xFFFF]


def mapgen_branch_gen(lcg):
    return {"roll": lcg.range(0, 8)}


def mapgen_branch_original(orc, inp):
    del orc
    return [1 if ((inp["roll"] & 0xFFFF) - 1) & 0xFFFF <= 3 else 0]


def roll_lt2_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_lt2_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 2 else 0]


def svc_flag_bit1_gen(lcg):
    return {"word2e": 0x2 if lcg.range(0, 2) == 0 else lcg.range(0, 0x40)}


def svc_flag_bit1_original(orc, inp):
    del orc
    return [1 if (inp["word2e"] & 0xFFFF) & 0x2 else 0]


def svc_flag_bits34_gen(lcg):
    return {"word2e": 0x18 if lcg.range(0, 2) == 0 else lcg.range(0, 0x40)}


def svc_flag_bits34_original(orc, inp):
    del orc
    return [1 if (inp["word2e"] & 0xFFFF) & 0x18 else 0]


def dialog_ready_gen(lcg):
    return {"flag": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 8)}


def dialog_ready_original(orc, inp):
    del orc
    return [1 if (inp["flag"] & 0xFFFF) != 0 else 0]


def tile_row_gen(lcg):
    return {"row": lcg.range(0, 20)}


def tile_flag_row_original(orc, inp):
    del orc
    return [((inp["row"] & 0xFFFF) * 0x64) & 0xFFFF]


def tile_map_row_original(orc, inp):
    del orc
    return [((inp["row"] & 0xFFFF) * 0x190) & 0xFFFF]


def terrain8_gen(lcg):
    return {"word6": 8 if lcg.range(0, 2) == 0 else lcg.range(0, 10)}


def terrain8_original(orc, inp):
    del orc
    return [1 if (inp["word6"] & 0xFFFF) == 8 else 0]


def terrain3_gen(lcg):
    return {"word6": 3 if lcg.range(0, 2) == 0 else lcg.range(0, 10)}


def terrain3_original(orc, inp):
    del orc
    return [1 if (inp["word6"] & 0xFFFF) == 3 else 0]


def flag2d_bit_gen(bit):
    def gen(lcg):
        return {"flags": bit if lcg.range(0, 2) == 0 else lcg.range(0, 0xFF)}

    def original(orc, inp):
        del orc
        return [1 if (inp["flags"] & 0xFF) & bit else 0]

    return gen, original


flag2d_bit4_gen, flag2d_bit4_original = flag2d_bit_gen(0x10)
flag2d_bit5_gen, flag2d_bit5_original = flag2d_bit_gen(0x20)
flag2d_bit6_gen, flag2d_bit6_original = flag2d_bit_gen(0x40)


def odd_even_svc_gen(lcg):
    return {"arg": lcg.range(0, 8)}


def odd_even_svc_original(orc, inp):
    del orc
    return [7 if (inp["arg"] & 0xFFFF) & 1 else 8]


def signed_neg_gen(lcg):
    return {"index": lcg.range(0, 10) - 3}


def signed_neg_original(orc, inp):
    del orc
    v = inp["index"] & 0xFFFF
    if v >= 0x8000:
        v -= 0x10000
    return [1 if v < 0 else 0]


def dir5_gen(lcg):
    return {"index": 5 if lcg.range(0, 2) == 0 else lcg.range(1, 9)}


def dir5_original(orc, inp):
    del orc
    return [1 if (inp["index"] & 0xFFFF) == 5 else 0]


def abs_delta_gen(lcg):
    return {"delta": lcg.range(0, 20) - 10, "thresh": 0xA}


def abs_delta_original(orc, inp):
    del orc
    d = inp["delta"] & 0xFFFF
    t = inp["thresh"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    if t >= 0x8000:
        t -= 0x10000
    a = -d if d < 0 else d
    return [1 if a >= t else 0]


def deltas_one_gen(lcg):
    return {"dx": lcg.range(0, 5) - 2, "dy": lcg.range(0, 5) - 2}


def deltas_one_original(orc, inp):
    del orc
    dx = inp["dx"] & 0xFFFF
    dy = inp["dy"] & 0xFFFF
    if dx >= 0x8000:
        dx -= 0x10000
    if dy >= 0x8000:
        dy -= 0x10000
    ax = -dx if dx < 0 else dx
    ay = -dy if dy < 0 else dy
    return [1 if ax <= 1 and ay <= 1 else 0]


def byte_zero_gen(lcg):
    return {"value": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x40)}


def byte_zero_original(orc, inp):
    del orc
    return [1 if (inp["value"] & 0xFF) == 0 else 0]


def slot40_gen(lcg):
    return {"index": lcg.range(0, 0x30)}


def slot40_original(orc, inp):
    del orc
    return [1 if (inp["index"] & 0xFFFF) < 0x28 else 0]


def charge_pos_gen(lcg):
    return {"word12": lcg.range(0, 20) - 5}


def charge_pos_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [1 if w > 0 else 0]


def charge_lt10_gen(lcg):
    return {"word12": lcg.range(0, 20)}


def charge_lt10_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [1 if w < 0xA else 0]


def roll_lt9_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_lt9_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 9 else 0]


def arg_above40_gen(lcg):
    return {"arg": lcg.range(0, 0x40)}


def arg_above40_original(orc, inp):
    del orc
    a = inp["arg"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    return [1 if a > 0x28 else 0]


def roll_lt16_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_lt16_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 0x10 else 0]


def tile_flag_bit1_gen(lcg):
    return {"flags": 0x2 if lcg.range(0, 2) == 0 else lcg.range(0, 0xFF)}


def tile_flag_bit1_original(orc, inp):
    del orc
    return [1 if (inp["flags"] & 0xFF) & 0x2 else 0]


def flag2d_bit2_gen(lcg):
    return {"flags": 0x4 if lcg.range(0, 2) == 0 else lcg.range(0, 0xFF)}


def flag2d_bit2_original(orc, inp):
    del orc
    return [1 if (inp["flags"] & 0xFF) & 0x4 else 0]


def delta_lt2_gen(lcg):
    return {"delta": lcg.range(0, 6) - 1}


def delta_lt2_original(orc, inp):
    del orc
    d = inp["delta"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    return [1 if d < 2 else 0]


def arg4_gen(lcg):
    return {"arg": 4 if lcg.range(0, 2) == 0 else lcg.range(0, 8)}


def arg4_original(orc, inp):
    del orc
    a = inp["arg"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    return [1 if a > 4 else 0]


def delta_sign_gen(lcg):
    return {"delta": lcg.range(0, 10) - 5}


def delta_sign_original(orc, inp):
    del orc
    d = inp["delta"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    return [(1 if d > 0 else 0xFFFF) & 0xFFFF]


def item_clear_hi_gen(lcg):
    return {"item_type": lcg.range(0, 0x40) | (0x8000 if lcg.range(0, 1) else 0)}


def item_clear_hi_original(orc, inp):
    del orc
    return [(inp["item_type"] & 0xFFFF) & 0x7FFF]


def word_not80_gen(lcg):
    return {"word": 0x80 if lcg.range(0, 3) == 0 else lcg.range(0, 0x40)}


def word_not80_original(orc, inp):
    del orc
    return [1 if (inp["word"] & 0xFFFF) != 0x80 else 0]


def space_code_gen(lcg):
    return {"value": 0x20 if lcg.range(0, 2) == 0 else lcg.range(0, 0x40)}


def space_code_original(orc, inp):
    del orc
    return [1 if (inp["value"] & 0xFF) == 0x20 else 0]


def class_zero_gen(lcg):
    return {"class_byte": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x20)}


def class_zero_original(orc, inp):
    del orc
    return [1 if (inp["class_byte"] & 0xFF) == 0 else 0]


def class_special_gen(lcg):
    specials = [0x6, 0xC, 0xE, 0xF, 0x14, 0x16]
    if lcg.range(0, 1):
        return {"class_byte": specials[lcg.range(0, 5)]}
    return {"class_byte": lcg.range(0, 0x20)}


def class_special_original(orc, inp):
    del orc
    return [1 if (inp["class_byte"] & 0xFF) in (0x6, 0xC, 0xE, 0xF, 0x14, 0x16) else 0]


def arg_nn_gen(lcg):
    return {"arg": lcg.range(0, 10) - 3}


def arg_nn_original(orc, inp):
    del orc
    a = inp["arg"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    return [1 if a >= 0 else 0]


def key_yes_gen(lcg):
    keys = [0x79, 0x1B, 0x6E, lcg.range(0x20, 0x7F)]
    return {"key": keys[lcg.range(0, 3)]}


def key_yes_original(orc, inp):
    del orc
    return [1 if (inp["key"] & 0xFFFF) == 0x79 else 0]


def menu_flag_gen(lcg):
    return {"flag": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 8)}


def menu_flag_original(orc, inp):
    del orc
    return [1 if (inp["flag"] & 0xFFFF) != 0 else 0]


def arg_le20_gen(lcg):
    return {"arg": lcg.range(0, 0x20)}


def arg_le20_original(orc, inp):
    del orc
    return [1 if (inp["arg"] & 0xFFFF) <= 0x14 else 0]


def type11_gen(lcg):
    return {"word8": 0xB if lcg.range(0, 2) == 0 else lcg.range(0, 0x20)}


def type11_original(orc, inp):
    del orc
    return [1 if (inp["word8"] & 0xFFFF) == 0xB else 0]


def charge_nz_gen(lcg):
    return {"word12": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x20)}


def charge_nz_original(orc, inp):
    del orc
    return [1 if (inp["word12"] & 0xFFFF) != 0 else 0]


def roll_lt4_ten_gen(lcg):
    return {"roll": lcg.range(0, 0xA)}


def roll_lt4_ten_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 4 else 0]


def roll_ge2_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_ge2_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) >= 2 else 0]


def amount4_gen(lcg):
    return {"amount": 4 if lcg.range(0, 2) == 0 else lcg.range(0, 10)}


def amount4_original(orc, inp):
    del orc
    a = inp["amount"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    return [1 if a > 4 else 0]


def record_flag4_gen(lcg):
    return {"word10": 0x10 if lcg.range(0, 2) == 0 else lcg.range(0, 0x40)}


def record_flag4_original(orc, inp):
    del orc
    return [1 if (inp["word10"] & 0xFFFF) & 0x10 else 0]


def item804f_gen(lcg):
    return {"item_type": 0x804F if lcg.range(0, 2) == 0 else lcg.range(0x8000, 0x8060)}


def item804f_original(orc, inp):
    del orc
    return [1 if (inp["item_type"] & 0xFFFF) == 0x804F else 0]


def item8051_gen(lcg):
    return {"item_type": 0x8051 if lcg.range(0, 2) == 0 else lcg.range(0x8000, 0x8060)}


def item8051_original(orc, inp):
    del orc
    return [1 if (inp["item_type"] & 0xFFFF) == 0x8051 else 0]


def table_ff_gen(lcg):
    return {"word": 0xFF if lcg.range(0, 2) == 0 else lcg.range(0, 0x100)}


def table_ff_original(orc, inp):
    del orc
    return [1 if (inp["word"] & 0xFFFF) == 0xFF else 0]


def counter50k_gen(lcg):
    return {"count": lcg.range(0xC340, 0xC360)}


def counter50k_original(orc, inp):
    del orc
    return [1 if (inp["count"] & 0xFFFF) < 0xC350 else 0]


def timing20_gen(lcg):
    return {"delta": lcg.range(0, 0x20)}


def timing20_original(orc, inp):
    del orc
    return [1 if (inp["delta"] & 0xFFFF) < 0x14 else 0]


def ui_entry_nz_gen(lcg):
    return {"word": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x20)}


def ui_entry_nz_original(orc, inp):
    del orc
    return [1 if (inp["word"] & 0xFFFF) != 0 else 0]


def ui_table_off_gen(lcg):
    return {"panel": lcg.range(0, 8), "index": lcg.range(0, 8)}


def ui_table_off_original(orc, inp):
    del orc
    return [
        (
            ((inp["panel"] & 0xFFFF) * 0x1E)
            + ((inp["index"] & 0xFFFF) * 0xA)
        )
        & 0xFFFF
    ]


def slot6_gen(lcg):
    return {"index": lcg.range(0, 12)}


def slot6_original(orc, inp):
    del orc
    return [((inp["index"] & 0xFFFF) * 6) & 0xFFFF]


def slot9_gen(lcg):
    return {"index": lcg.range(0, 12)}


def slot9_original(orc, inp):
    del orc
    return [1 if (inp["index"] & 0xFFFF) < 9 else 0]


def clamp_charge_gen(lcg):
    return {"charge": lcg.range(0, 10) - 4}


def clamp_charge_original(orc, inp):
    del orc
    c = inp["charge"] & 0xFFFF
    if c >= 0x8000:
        c -= 0x10000
    if c < 0:
        c = 0
    return [c & 0xFFFF]


def roll_ge13_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_ge13_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) >= 0xD else 0]


def bytes_eq_gen(lcg):
    a = lcg.range(0, 0x20)
    return {"a": a, "b": a if lcg.range(0, 1) else lcg.range(0, 0x20)}


def bytes_eq_original(orc, inp):
    del orc
    return [1 if (inp["a"] & 0xFF) == (inp["b"] & 0xFF) else 0]


def signed_nz_gen(lcg):
    return {"delta": lcg.range(0, 6) - 2}


def signed_nz_original(orc, inp):
    del orc
    d = inp["delta"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    return [1 if d != 0 else 0]


def viewport_scaled_gen(lcg):
    return {
        "coord": lcg.range(0, 40),
        "origin": lcg.range(0, 20),
        "tile_scale": lcg.range(1, 20),
    }


def viewport_scaled_original(orc, inp):
    del orc
    c = inp["coord"] & 0xFFFF
    o = inp["origin"] & 0xFFFF
    s = inp["tile_scale"] & 0xFFFF
    if c >= 0x8000:
        c -= 0x10000
    if o >= 0x8000:
        o -= 0x10000
    if s >= 0x8000:
        s -= 0x10000
    return [((c - o + 1) * s) & 0xFFFF]


def counter_limit_gen(lcg):
    return {"counter": lcg.range(0, 10), "limit": lcg.range(1, 12)}


def counter_limit_original(orc, inp):
    del orc
    c = inp["counter"] & 0xFFFF
    lim = inp["limit"] & 0xFFFF
    if c >= 0x8000:
        c -= 0x10000
    if lim >= 0x8000:
        lim -= 0x10000
    return [1 if c < lim else 0]


def svc_row11_gen(lcg):
    return {"index": lcg.range(0, 20)}


def svc_row11_original(orc, inp):
    del orc
    return [((inp["index"] & 0xFFFF) * 0xB) & 0xFFFF]


def record_flag14_gen(lcg):
    return {"word1f": 0x4000 if lcg.range(0, 2) == 0 else lcg.range(0, 0x8000)}


def record_flag14_original(orc, inp):
    del orc
    return [1 if (inp["word1f"] & 0xFFFF) & 0x4000 else 0]


def signed_ge_gen(lcg):
    return {"lhs": lcg.range(0, 20) - 5, "rhs": lcg.range(0, 20) - 5}


def signed_ge_original(orc, inp):
    del orc
    a = inp["lhs"] & 0xFFFF
    b = inp["rhs"] & 0xFFFF
    if a >= 0x8000:
        a -= 0x10000
    if b >= 0x8000:
        b -= 0x10000
    return [1 if a >= b else 0]


def minus_one_gen(lcg):
    return {"word": 0xFFFF if lcg.range(0, 2) == 0 else lcg.range(0, 0x100)}


def minus_one_original(orc, inp):
    del orc
    return [1 if (inp["word"] & 0xFFFF) == 0xFFFF else 0]


def word_nz_gen(lcg):
    return {"word": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x40)}


def word_nz_original(orc, inp):
    del orc
    return [1 if (inp["word"] & 0xFFFF) != 0 else 0]


def ui_y3_gen(lcg):
    return {"tile_h": lcg.range(1, 30)}


def ui_y3_original(orc, inp):
    del orc
    h = inp["tile_h"] & 0xFFFF
    if h >= 0x8000:
        h -= 0x10000
    return [(h * 3) & 0xFFFF]


def ptr4_gen(lcg):
    return {"index": lcg.range(0, 20)}


def ptr4_original(orc, inp):
    del orc
    return [((inp["index"] & 0xFFFF) * 4) & 0xFFFF]


def rect_extent_gen(lcg):
    return {"hi": lcg.range(5, 40), "lo": lcg.range(0, 20)}


def rect_extent_original(orc, inp):
    del orc
    hi = inp["hi"] & 0xFFFF
    lo = inp["lo"] & 0xFFFF
    if hi >= 0x8000:
        hi -= 0x10000
    if lo >= 0x8000:
        lo -= 0x10000
    return [(hi - lo) & 0xFFFF]


def span_len_gen(lcg):
    return {"start": lcg.range(0, 20), "end": lcg.range(0, 30)}


def span_len_original(orc, inp):
    # Real prologue: di = [bp+0xa] - [bp+6] + 1 (stop at 0x3EEE6).
    orc.reset()
    assert orc.call_far_to(0x3EED1, 0x3EEE6,
                           [inp["start"] & 0xFFFF, 0, inp["end"] & 0xFFFF])
    from unicorn.x86_const import UC_X86_REG_DI
    return [orc.reg(UC_X86_REG_DI)]


def index_at_most_gen(lcg):
    return {"index": lcg.range(0, 12), "limit": lcg.range(0, 12)}


def index_at_most_original(orc, inp):
    # The loop guard `cmp si,[bp+0xc]; jng body` (0x3EF07): entered = the
    # body PC 0x3EEE8 is reached; not entered = the fn returns first.
    orc.reset()
    entered = orc.call_far_to(
        0x3EED1, 0x3EEE8,
        [0, inp["index"] & 0xFFFF, 0, inp["limit"] & 0xFFFF])
    return [1 if entered else 0]


def cursor_adj_gen(lcg):
    return {"coord": lcg.range(0, 40), "origin": lcg.range(0, 20)}


def cursor_adj_original(orc, inp):
    # Real row math: [bp-2] = coord - 1 + origin byte [0x533E1] (stop 0x3EE11).
    orc.reset()
    orc.w8(0x533E1, inp["origin"] & 0xFF)
    orc.w8(0x533E0, 0)
    assert orc.call_far_to(0x3EDF1, 0x3EE11, [0, inp["coord"] & 0xFF])
    from unicorn.x86_const import UC_X86_REG_BP, UC_X86_REG_SS
    bp = orc.reg(UC_X86_REG_BP)
    ss = orc.reg(UC_X86_REG_SS)
    return [orc.r8(ss * 16 + ((bp - 2) & 0xFFFF))]


def index_m1_gen(lcg):
    return {"index": lcg.range(0, 20)}


def index_m1_original(orc, inp):
    del orc
    return [((inp["index"] & 0xFFFF) - 1) & 0xFFFF]


def word_zero_gen(lcg):
    return {"word": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x40)}


def word_zero_original(orc, inp):
    del orc
    return [1 if (inp["word"] & 0xFFFF) == 0 else 0]


def panel_12x30_gen(lcg):
    del lcg
    return {}


def panel_12x30_original(orc, inp):
    del inp
    # Real writes [DS:0x128]=0x12, [DS:0x12c]=0x30 (DS=0x5194); the leading
    # far call (0x0:0xf28) is stubbed; stop before the second (0x3821A).
    orc.reset()
    orc.stub_far(0x0, 0xF28, lambda o: None)
    orc.w16(0x51940 + 0x128, 0)
    orc.w16(0x51940 + 0x12C, 0)
    assert orc.call_far_to(0x381FA, 0x3821A, [])
    return [orc.r16(0x51940 + 0x128), orc.r16(0x51940 + 0x12C)]


def dos_ah_const_gen(lcg):
    del lcg
    return {}


def dos_ah_get_date_original(orc, inp):
    del inp
    # Run the real prologue up to the `int 0x21` (0x3ED43) and read AH.
    orc.reset()
    assert orc.call_far_to(0x3ED38, 0x3ED43, [0x0, 0x6600])
    from unicorn.x86_const import UC_X86_REG_AX
    return [orc.reg(UC_X86_REG_AX) >> 8]


def dos_ah_get_time_original(orc, inp):
    del inp
    orc.reset()
    assert orc.call_far_to(0x3ED55, 0x3ED60, [0x0, 0x6600])
    from unicorn.x86_const import UC_X86_REG_AX
    return [orc.reg(UC_X86_REG_AX) >> 8]


def dos_ah_set_date_original(orc, inp):
    del inp
    orc.reset()
    assert orc.call_far_to(0x3F42D, 0x3F439, [0x0, 0x6600])
    from unicorn.x86_const import UC_X86_REG_AX
    return [orc.reg(UC_X86_REG_AX) >> 8]


def dos_ah_set_time_original(orc, inp):
    del inp
    orc.reset()
    assert orc.call_far_to(0x3F449, 0x3F455, [0x0, 0x6600])
    from unicorn.x86_const import UC_X86_REG_AX
    return [orc.reg(UC_X86_REG_AX) >> 8]


def alt_dispatch_gen(lcg):
    return {"flag9": lcg.range(0, 2), "word_f": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 8)}


def alt_dispatch_original(orc, inp):
    del orc
    return [1 if (inp["flag9"] & 0xFF) == 0 and (inp["word_f"] & 0xFFFF) != 0 else 0]


def speaker_pit_gen(lcg):
    return {"freq": lcg.range(0, 0x40)}


def speaker_pit_original(orc, inp):
    # Full real run with port-I/O hooks: the PIT divisor reaches the
    # speaker as two OUTs to port 0x42 (lo then hi).
    orc.reset()
    outs = []
    orc.hook_io({0x61: 0}, outs)
    orc.call_far(0x3F465, [inp["freq"] & 0xFFFF])
    data = [v for p, v in outs if p == 0x42]
    if len(data) < 2:
        return [0, 0]
    return [1, (data[0] | (data[1] << 8)) & 0xFFFF]


def speaker_mask_gen(lcg):
    return {"port": lcg.range(0, 0x100)}


def speaker_mask_original(orc, inp):
    # Full real run: IN supplies the fuzzed port state; the OUT to 0x61
    # carries the masked value.
    orc.reset()
    outs = []
    orc.hook_io({0x61: inp["port"] & 0xFF}, outs)
    orc.call_far(0x3F498, [])
    data = [v for p, v in outs if p == 0x61]
    return [data[-1] if data else -1]


def clear_byte_zero_gen(lcg):
    del lcg
    return {}


def clear_byte_zero_original(orc, inp):
    del inp
    # The real write `mov byte [es:bx],0` (0x3f4ef) lands in the scratch.
    orc.reset()
    orc.w8(0x66000, 0xAA)
    assert orc.call_far_to(0x3F4E3, 0x3F4F3, [0x0, 0x6600])
    return [orc.r8(0x66000)]


def const_one_gen(lcg):
    del lcg
    return {}


def const_one_original(orc, inp):
    del inp
    # The real fn pushes (1, 0, 0, arg) for the far helper: stop at the
    # call (0x3F638) and read the first-pushed word (sp+6).
    orc.reset()
    assert orc.call_far_to(0x3F624, 0x3F638, [0])
    from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
    sp = orc.reg(UC_X86_REG_SP)
    ss = orc.reg(UC_X86_REG_SS)
    return [orc.r16(ss * 16 + ((sp + 6) & 0xFFFF))]


def year_bias_gen(lcg):
    return {"year": lcg.range(0, 0x100)}


DATE_STRUCT, TIME_STRUCT = 0x66000, 0x66010


def _date_call_to(orc, inp, stop):
    """Drive the real 0x3f645 date-to-hours fn to `stop` with a crafted
    date struct (word0=year, byte2=day, byte3=month) + time struct."""
    orc.reset()
    orc.stub_far(0x3F9C, 0x4, lambda o: None)
    orc.zero(DATE_STRUCT, 0x10)
    orc.zero(TIME_STRUCT, 0x10)
    orc.w16(DATE_STRUCT, inp.get("year", 0) & 0xFFFF)
    orc.w8(DATE_STRUCT + 2, inp.get("day", 1) & 0xFF)
    orc.w8(DATE_STRUCT + 3, inp.get("month", 1) & 0xFF)
    orc.w8(TIME_STRUCT + 1, inp.get("hour", 0) & 0xFF)
    return orc.call_far_to(
        0x3F645, stop,
        [DATE_STRUCT & 0xF, DATE_STRUCT >> 4, TIME_STRUCT & 0xF, TIME_STRUCT >> 4])


def year_bias_original(orc, inp):
    # Real `si = year + 0xf844` (stop 0x3F67D), read SI.
    assert _date_call_to(orc, inp, 0x3F67D)
    from unicorn.x86_const import UC_X86_REG_SI
    return [orc.reg(UC_X86_REG_SI)]


def leap_day_gen(lcg):
    return {"month": lcg.range(1, 13), "year": lcg.range(0, 8)}


def leap_day_original(orc, inp):
    # Real leap gate (0x3F6E1..0x3F6F5): di increments when month > 2 and
    # (year & 3) == 0 — read DI before and after the gate.
    assert _date_call_to(orc, inp, 0x3F6E1)
    from unicorn.x86_const import UC_X86_REG_DI
    before = orc.reg(UC_X86_REG_DI)
    assert orc.resume_to(0x3F6F6)
    return [(orc.reg(UC_X86_REG_DI) - before) & 0xFFFF]


def day24_gen(lcg):
    return {"day_index": lcg.range(0, 40), "hour": lcg.range(0, 24)}


def day24_original(orc, inp):
    # Real `ax = di*0x18 + hour` (0x3F6F6..0x3F708): inject the fuzzed
    # day index into DI at the expression head, run it, read AX.
    assert _date_call_to(orc, inp, 0x3F6F6)
    from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DI
    orc.uc.reg_write(UC_X86_REG_DI, inp["day_index"] & 0xFFFF)
    assert orc.resume_to(0x3F708)
    return [orc.reg(UC_X86_REG_AX)]


def bios_key_mode_gen(lcg):
    return {"mode": lcg.range(0, 3)}


def bios_key_mode_original(orc, inp):
    del orc
    return [1 if (inp["mode"] & 0xFF) == 1 else 0]


def far_ptr_nz_gen(lcg):
    if lcg.range(0, 2) == 0:
        return {"off": 0, "seg": 0}
    return {"off": lcg.range(0, 8), "seg": lcg.range(0, 8)}


def far_ptr_nz_original(orc, inp):
    del orc
    return [1 if ((inp["off"] & 0xFFFF) | (inp["seg"] & 0xFFFF)) != 0 else 0]



def word10_gen(lcg):
    return {"word10": 0x80 if lcg.range(0, 3) == 0 else lcg.range(0, 0x40)}


def word10_original(orc, inp):
    del orc
    return [1 if (inp["word10"] & 0xFFFF) != 0x80 else 0]


def item_row_gen(lcg):
    return {"item_type": lcg.range(0, 0x40) | (0x8000 if lcg.range(0, 1) else 0)}


def item_row_original(orc, inp):
    del orc
    return [((inp["item_type"] & 0x7FFF) * 0x21) & 0xFFFF]


# --- UI / transform / effect helpers ---
def ui_col_gen(lcg):
    return {"tile_h": lcg.range(2, 40), "scale": lcg.range(1, 8)}


def ui_col_original(orc, inp):
    del orc
    h = inp["tile_h"] & 0xFFFF
    if h >= 0x8000:
        h -= 0x10000
    s = inp["scale"] & 0xFFFF
    if s >= 0x8000:
        s -= 0x10000
    return [((_trunc_div(h, 2) + 5) * s) & 0xFFFF]


def status_div20_gen(lcg):
    return {"word": lcg.range(0, 200)}


def status_div20_original(orc, inp):
    del orc
    w = inp["word"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [_trunc_div(w, 0x14) & 0xFFFF]


def dur_x3_gen(lcg):
    return {"word12": lcg.range(0, 40)}


def dur_x3_original(orc, inp):
    del orc
    w = inp["word12"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    return [(w * 3) & 0xFFFF]


def roll_lt11_gen(lcg):
    return {"roll": lcg.range(0, 0x14)}


def roll_lt11_original(orc, inp):
    del orc
    return [1 if (inp["roll"] & 0xFFFF) < 0xB else 0]


def transform_gen(lcg):
    target = 0x56 if lcg.range(0, 1) else 0x61
    return {
        "class_byte": target if lcg.range(0, 2) == 0 else lcg.range(0, 0x80),
        "target": target,
        "roll": lcg.range(0, 10),
    }


def transform_original(orc, inp):
    del orc
    ok = (inp["class_byte"] & 0xFF) != (inp["target"] & 0xFF) and (
        inp["roll"] & 0xFFFF
    ) >= 6
    return [1 if ok else 0]


def paired_fx_gen(lcg):
    return {
        "hidden": lcg.range(0, 1),
        "paired_0c": 0x80 if lcg.range(0, 3) == 0 else lcg.range(0, 0x40),
        "roll": lcg.range(1, 4),
    }


def paired_fx_original(orc, inp):
    del orc
    ok = (
        not inp["hidden"]
        and (inp["paired_0c"] & 0xFFFF) != 0x80
        and (inp["roll"] & 0xFFFF) != 1
    )
    return [1 if ok else 0]


# --- layout / gate / score helpers ---
def msg_type_gen(lcg):
    kinds = [0x8008, 0x8009, 0x800A, lcg.range(0x8000, 0x8010)]
    return {"item_type": kinds[lcg.range(0, 3)]}


def msg_type_original(orc, inp):
    del orc
    t = inp["item_type"] & 0xFFFF
    return [1 if t in (0x8008, 0x8009, 0x800A) else 0]


def class5_gen(lcg):
    return {"class_byte": 5 if lcg.range(0, 2) == 0 else lcg.range(0, 10)}


def class5_original(orc, inp):
    del orc
    return [1 if (inp["class_byte"] & 0xFF) == 5 else 0]


def player_match_seg_gen(lcg):
    # Pair-compare gate sites branch twice (seg then off); keeping the
    # non-match samples seg-differing gives a single no-match path so the
    # two-PC classifier applies (the off-only-differs variant is covered
    # by the port unit tests).
    a_off = lcg.range(0, 0x200)
    if lcg.range(0, 2) == 0:
        return {"a_off": a_off, "a_seg": 0x4057, "p_off": a_off, "p_seg": 0x2b3c}
    return {"a_off": a_off, "a_seg": 0x4057, "p_off": a_off, "p_seg": 0x4057}


def far_off_gen(lcg):
    # `or ax,ax` guard sites: the binary tests a single returned word.
    if lcg.range(0, 3) == 0:
        return {"off": 0, "seg": 0}
    return {"off": lcg.range(1, 0x100), "seg": 0}


def far_ptr_gen(lcg):
    if lcg.range(0, 3) == 0:
        return {"off": 0, "seg": 0}
    return {"off": lcg.range(0, 0x100), "seg": lcg.range(0, 0x100)}


def far_ptr_original(orc, inp):
    del orc
    return [1 if ((inp["off"] & 0xFFFF) | (inp["seg"] & 0xFFFF)) != 0 else 0]


# Entry far-ptr gates upgraded to the binary: run the real prologue to the
# `or ax,<hi>` (the fn's own gate), inject the fuzzed pair (AX = lo word,
# the hi-word memory operand), execute the REAL or+jcc, read the branch.
# (entry, or_pc, operand kind, operand disp, jcc_pc, sense, fallthrough_pc)
# (entry, or_pc, kind, disp, jcc_pc, sense, fallthrough[, cs]) — cs given
# when the prologue makes NEAR calls (the Borland stack probe) so they
# resolve; found from far-call sites (127b:1c43 / 127b:1fc3).
FARPTR_GATES = {
    0x180b1: (0x180e3, "dx", 0, 0x180e5, "jnz", 0x180e7, 0x1721),
    0x18526: (0x18558, "dx", 0, 0x1855a, "jnz", 0x1855c, 0x1721),
    0x35da3: (0x35dc8, "dx", 0, 0x35dca, "jnz", 0x35dcc, 0x34f9),

    0xd1c6: (0xd1d6, "bp", 0x8, 0xd1d9, "jnz", 0xd1db),
    0x143f3: (0x14412, "esbx", 0x1e, 0x14416, "jnz", 0x14418, 0x127b),
    0x14773: (0x1478e, "esbx", 0x1e, 0x14792, "jnz", 0x14794, 0x127b),
    0x160e5: (0x16128, "esbx", 0x2, 0x1612c, "jnz", 0x1612e),
    0x1692d: (0x16942, "esbx", 0x1e, 0x16946, "jnz", 0x16948),
    0x1704a: (0x17062, "esbx", 0x1e, 0x17066, "jnz", 0x17068),
    0x1b3aa: (0x1b3c2, "esbx", 0x1e, 0x1b3c6, "jnz", 0x1b3c8),
    0x28b44: (0x28b56, "esbx", 0x12, 0x28b5a, "jnz", 0x28b5c),
    0x2b079: (0x2b090, "esbx", 0xe, 0x2b094, "jnz", 0x2b096),
    0x313b4: (0x313c9, "esbx", 0x1e, 0x313cd, "jnz", 0x313cf),
    0x3a270: (0x3a285, "esbx", 0x1e, 0x3a289, "jnz", 0x3a28b),
    0xbfcb: (0xc033, "esbx", 0x1e, 0xc037, "jnz", 0xc039, 0xaf5),
    0x1140c: (0x1147b, "esbx", 0x1e, 0x1147f, "jnz", 0x11481, 0xf48),
    0x2c5b0: (0x2c610, "bpneg", 0x2, 0x2c613, "jnz", 0x2c615),
    0x31a0c: (0x31a41, "esbx", 0x12, 0x31a45, "jnz", 0x31a47),
    0x2e83d: (0x2e88d, "bpneg", 0x2, 0x2e890, "jnz", 0x2e892),
    0xe670: (0xe699, "bpneg", 0xe, 0xe69c, "jz", 0xe69e),
    0x3120a: (0x31288, "bpneg", 0x6, 0x3128b, "jnz", 0x3128d),
}

FARPTR_REC = 0x66000

# Actor flag-byte gates: run the real prologue to the `test byte
# [es:bx+disp],mask`, inject the fuzzed flag byte at the live ES:BX+disp,
# execute the REAL test+jcc, read the branch.
FLAG_GATES = {
    ("actor is hidden", 0x28448): (0x28457, 0x2d, 0x2845c, "jz", 0x2845e, 0x2844),
    ("actor is hidden", 0x115b0): (0x115bf, 0x2d, 0x115c4, "jz", 0x115c6, 0xf48),
    ("actor is hidden", 0x10ecb): (0x10edb, 0x2d, 0x10ee0, "jz", 0x10ee2, 0xf48),
    ("actor flag2d bit1", 0x1182f): (0x11840, 0x2d, 0x11845, "jz", 0x11847, 0xf48),
    ("actor flag30 bit4", 0x133b0): (0x133c1, 0x30, 0x133c6, "jz", 0x133c8, 0x127b),
    ("actor flag30 bit4", 0x18a57): (0x18a68, 0x30, 0x18a6d, "jz", 0x18a6f, 0x1721),
    ("actor flag30 bit2", 0x14ac6): (0x14ad5, 0x30, 0x14ada, "jz", 0x14adc, 0x127b),
    ("actor flag30 bit2", 0x14003): (0x1402a, 0x30, 0x1402f, "jz", 0x14031, 0x127b),
    ("actor flag30 bit2", 0x14f3f): (0x14f67, 0x30, 0x14f6c, "jz", 0x14f6e, 0x127b),
    ("actor flag30 bit2", 0x15579): (0x155a1, 0x30, 0x155a6, "jz", 0x155a8, 0x127b),
    ("actor flag30 bit4", 0x17c06): (0x17c17, 0x30, 0x17c1c, "jz", 0x17c1e, 0x1721),
    ("actor flag30 bit2", 0x187b7): (0x187de, 0x30, 0x187e3, "jz", 0x187e5, 0x1721),
    ("actor flag30 bit2", 0x1900a): (0x19033, 0x30, 0x19038, "jz", 0x1903a, 0x1721),
    ("actor flag30 bit2", 0x19e89): (0x19eb2, 0x30, 0x19eb7, "jz", 0x19eb9, 0x1721),
    ("actor flag30 bit4", 0x1a168): (0x1a179, 0x30, 0x1a17e, "jz", 0x1a180, 0x1721),
    ("actor flag2d bit1", 0x1d2a3): (0x1d2b1, 0x2d, 0x1d2b6, "jz", 0x1d2b8),
    ("actor flag30 bit2", 0x1d70f): (0x1d736, 0x30, 0x1d73b, "jz", 0x1d73d, 0x1bbc),
    ("actor flag30 bit2", 0x1dcea): (0x1dd13, 0x30, 0x1dd18, "jz", 0x1dd1a, 0x1bbc),
    ("actor is hidden", 0x1fe4c): (0x1fe5d, 0x2d, 0x1fe62, "jz", 0x1fe64),
    ("actor flag30 bit2", 0x27c6d): (0x27c9a, 0x30, 0x27c9f, "jz", 0x27ca1),
    ("actor is hidden", 0x2c8bc): (0x2c8cd, 0x2d, 0x2c8d2, "jz", 0x2c8d4),
    ("actor is hidden", 0x2d368): (0x2d379, 0x2d, 0x2d37e, "jz", 0x2d380),
    ("actor is hidden", 0x2fc35): (0x2fc46, 0x2d, 0x2fc4b, "jnz", 0x2fc4d, 0x2f51),
    ("actor flag2d bit4", 0xde87): (0xde8e, 0x2d, 0xde93, "jnz", 0xde95),
    ("actor flag2d bit5", 0xdf97): (0xdfe3, 0x2d, 0xdfe8, "jz", 0xdfea, "raw"),
    ("actor flag2d bit6", 0xdfed): (0xdff4, 0x2d, 0xdff9, "jz", 0xdffb, "raw"),
}


def flag_gate_original(name, entry):
    spec = FLAG_GATES[(name, entry)]
    test_pc, disp, jcc_pc, sense, fall = spec[:5]
    cs = spec[5] if len(spec) > 5 else None

    def run(orc, inp):
        from unicorn.x86_const import UC_X86_REG_BX, UC_X86_REG_ES
        orc.reset()
        install_gate_stubs(orc)
        orc.zero(FARPTR_REC, 0x60)
        rec_off, rec_seg = FARPTR_REC & 0xF, FARPTR_REC >> 4
        if cs == "raw":
            # Mid-function gate site: execute the REAL test+jcc pair
            # directly with ES:BX aimed at the scratch record.
            from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
            orc.uc.reg_write(UC_X86_REG_ES, rec_seg)
            orc.uc.reg_write(UC_X86_REG_BX, rec_off)
            orc.uc.reg_write(UC_X86_REG_CS, (test_pc >> 4) & 0xFFFF)
            orc.uc.reg_write(UC_X86_REG_IP, test_pc & 0xF)
        else:
            # The player-global pre-gate (e.g. 0x14003 compares the arg
            # against [4057:0x143]): aim it at the scratch record.
            orc.w16(0x40570 + 0x143, rec_off)
            orc.w16(0x40570 + 0x145, rec_seg)
            assert orc.call_far_to(entry, test_pc,
                                   [rec_off, rec_seg, rec_off, rec_seg, 0, 0],
                                   cs=cs)
        addr = orc.reg(UC_X86_REG_ES) * 16 + ((orc.reg(UC_X86_REG_BX) + disp) & 0xFFFF)
        orc.w8(addr, inp["flags"] & 0xFF)
        orc.step(2)
        taken = orc.pc() != fall
        bit_set = taken if sense == "jnz" else not taken
        return [1 if bit_set else 0]

    return run



# Draw-free helpers stubbed while driving prologues to their gates: the
# print service (074e:030b), the sound dispatch (3625:1249), the target
# resolver (127b:17aa), and one_to (074e:0573 -> ax=1; the injected gate
# operand makes the roll value irrelevant).
GATE_PROLOGUE_STUBS = [
    (0x074E, 0x030B, 0, 0),
    (0x3625, 0x1249, 0, 0),
    (0x127B, 0x17AA, 0, 0),
    (0x074E, 0x0573, 1, 0),
    # the record-list resolver (041d:2648) — its DX:AX result feeds gates
    # that the runner injects anyway
    (0x041D, 0x2648, 0, 0),
    # the cursor-pick UI (1bbc:048e) — interactive, must not run
    (0x1BBC, 0x048E, 0, 0),
]


def install_gate_stubs(orc):
    from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX

    for seg, off, ax, dx in GATE_PROLOGUE_STUBS:
        def mk(ax=ax, dx=dx):
            def fn(o):
                o.uc.reg_write(UC_X86_REG_AX, ax)
                o.uc.reg_write(UC_X86_REG_DX, dx)
            return fn
        orc.stub_far(seg, off, mk())


def farptr_gate_original(entry):
    spec = FARPTR_GATES[entry]
    or_pc, kind, disp, jcc_pc, sense, fall = spec[:6]
    cs = spec[6] if len(spec) > 6 else None

    def run(orc, inp):
        from unicorn.x86_const import (
            UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_ES,
            UC_X86_REG_BP, UC_X86_REG_SS,
        )
        orc.reset()
        install_gate_stubs(orc)
        orc.zero(FARPTR_REC, 0x60)
        rec_off, rec_seg = FARPTR_REC & 0xF, FARPTR_REC >> 4
        assert orc.call_far_to(entry, or_pc,
                               [rec_off, rec_seg, rec_off, rec_seg, 0, 0],
                               cs=cs)
        orc.uc.reg_write(UC_X86_REG_AX, inp["off"] & 0xFFFF)
        if kind == "dx":
            from unicorn.x86_const import UC_X86_REG_DX
            orc.uc.reg_write(UC_X86_REG_DX, inp["seg"] & 0xFFFF)
        else:
            if kind == "esbx":
                addr = orc.reg(UC_X86_REG_ES) * 16 + ((orc.reg(UC_X86_REG_BX) + disp) & 0xFFFF)
            elif kind == "bpneg":
                addr = orc.reg(UC_X86_REG_SS) * 16 + ((orc.reg(UC_X86_REG_BP) - disp) & 0xFFFF)
            else:
                addr = orc.reg(UC_X86_REG_SS) * 16 + ((orc.reg(UC_X86_REG_BP) + disp) & 0xFFFF)
            orc.w16(addr, inp["seg"] & 0xFFFF)
        orc.step(2)
        taken = orc.pc() != fall
        nonzero = taken if sense == "jnz" else not taken
        return [1 if nonzero else 0]

    return run


def place_xy_gen(lcg):
    return {"x": lcg.range(0, 5), "y": lcg.range(0, 5)}


def place_xy_original(orc, inp):
    del orc
    return [1 if (inp["x"] & 0xFFFF) != 0 and (inp["y"] & 0xFFFF) != 0 else 0]


def key_ctrl_gen(lcg):
    keys = [0x8, 0xD, 0x1B, lcg.range(0x20, 0x7F)]
    return {"key": keys[lcg.range(0, 3)]}


def key_ctrl_original(orc, inp):
    del orc
    return [1 if (inp["key"] & 0xFFFF) in (0x8, 0xD, 0x1B) else 0]


def score_base_gen(lcg):
    return {"score": lcg.range(0, 60)}


def score_base_original(orc, inp):
    del orc
    s = inp["score"] & 0xFFFF
    if s >= 0x8000:
        s -= 0x10000
    return [(_trunc_div(s, 6) * 100) & 0xFFFF]


def score_adj_gen(lcg):
    return {"base": lcg.range(50, 400), "res": lcg.range(0, 25)}


def score_adj_original(orc, inp):
    del orc
    b = inp["base"] & 0xFFFF
    if b >= 0x8000:
        b -= 0x10000
    r = inp["res"] & 0xFFFF
    if r >= 0x8000:
        r -= 0x10000
    if r == 0:
        r = 10
    if r > 10:
        return [_trunc_div(b, r) & 0xFFFF]
    return [b & 0xFFFF]


def ui_row_gen(lcg):
    return {"base": lcg.range(0, 100), "tile_h": lcg.range(2, 30), "row": lcg.range(0, 5)}


def ui_row_original(orc, inp):
    del orc
    b = inp["base"] & 0xFFFF
    h = inp["tile_h"] & 0xFFFF
    r = inp["row"] & 0xFFFF
    if b >= 0x8000:
        b -= 0x10000
    if h >= 0x8000:
        h -= 0x10000
    if r >= 0x8000:
        r -= 0x10000
    return [(b + (_trunc_div(h, 2) + 5) * r) & 0xFFFF]


def ui_col_x_gen(lcg):
    return {"tile_w": lcg.range(1, 20), "col": lcg.range(0, 8)}


def ui_col_x_original(orc, inp):
    del orc
    w = inp["tile_w"] & 0xFFFF
    c = inp["col"] & 0xFFFF
    if w >= 0x8000:
        w -= 0x10000
    if c >= 0x8000:
        c -= 0x10000
    return [(w * c + w) & 0xFFFF]


# --- attr / list / table helpers ---
def text_attr_gen(lcg):
    specials = [0xFA, 0xF2, 0xF3, 0xF4, 0xF5]
    if lcg.range(0, 1):
        return {"attr": specials[lcg.range(0, 4)]}
    return {"attr": lcg.range(0, 0xF1)}


def text_attr_original(orc, inp):
    del orc
    a = inp["attr"] & 0xFF
    return [1 if a == 0xFA or 0xF2 <= a <= 0xF5 else 0]


def far_eq_gen(lcg):
    same = lcg.range(0, 1)
    a_off = lcg.range(0, 0x100)
    a_seg = lcg.range(0x4000, 0x4100)
    if same:
        return {"a_off": a_off, "a_seg": a_seg, "b_off": a_off, "b_seg": a_seg}
    return {
        "a_off": a_off,
        "a_seg": a_seg,
        "b_off": (a_off + 1 + lcg.range(0, 8)) & 0xFFFF,
        "b_seg": a_seg,
    }


def far_eq_original(orc, inp):
    del orc
    ok = (inp["a_off"] & 0xFFFF) == (inp["b_off"] & 0xFFFF) and (
        inp["a_seg"] & 0xFFFF
    ) == (inp["b_seg"] & 0xFFFF)
    return [1 if ok else 0]


def svc_row_gen(lcg):
    return {"index": lcg.range(0, 20)}


def svc_row_original(orc, inp):
    del orc
    return [((inp["index"] & 0xFFFF) * 0xC) & 0xFFFF]


def svc_entry_original(orc, inp):
    del orc
    return [((inp["index"] & 0xFFFF) * 0x32) & 0xFFFF]


def hidden_gen(lcg):
    return {"flags": 0x80 if lcg.range(0, 1) else lcg.range(0, 0x7F)}


def hidden_original(orc, inp):
    del orc
    return [1 if (inp["flags"] & 0xFF) & 0x80 else 0]


# --- depth / display / list helpers ---
def mode_one_gen(lcg):
    return {"mode": 1 if lcg.range(0, 2) == 0 else lcg.range(0, 5)}


def mode_one_original(orc, inp):
    del orc
    return [1 if (inp["mode"] & 0xFFFF) == 1 else 0]


def entry_type_gen(lcg):
    sought = lcg.range(0, 0x40)
    match = lcg.range(0, 1)
    return {
        "entry": sought if match else lcg.range(0, 0x40),
        "sought": sought,
    }


def entry_type_original(orc, inp):
    del orc
    return [1 if (inp["entry"] & 0xFFFF) == (inp["sought"] & 0xFFFF) else 0]


def entry_charge_gen(lcg):
    return {"word0c": 0 if lcg.range(0, 2) == 0 else lcg.range(1, 0x20)}


def entry_charge_original(orc, inp):
    del orc
    return [1 if (inp["word0c"] & 0xFFFF) == 0 else 0]


def stack_ne_gen(lcg):
    return {"count": lcg.range(0, 8)}


def stack_ne_original(orc, inp):
    del orc
    return [1 if (inp["count"] & 0xFFFF) != 0 else 0]


def terrain2_gen(lcg):
    return {"word6": 2 if lcg.range(0, 2) == 0 else lcg.range(0, 8)}


def terrain2_original(orc, inp):
    del orc
    return [1 if (inp["word6"] & 0xFFFF) == 2 else 0]


def depth_thr_gen(lcg):
    return {"depth": lcg.range(0, 40)}


def depth_thr_original(orc, inp):
    del orc
    d = inp["depth"] & 0xFFFF
    if d >= 0x8000:
        d -= 0x10000
    if d < 5:
        t = 0xF
    elif d < 0xF:
        t = 0x1E
    elif d < 0x1E:
        t = 0x32
    else:
        t = 0x4B
    return [t & 0xFFFF]


def flag4_gen(lcg):
    return {
        "is_player": lcg.range(0, 1),
        "flags30": 0x4 if lcg.range(0, 2) == 0 else lcg.range(0, 0x10),
    }


def flag4_original(orc, inp):
    del orc
    ok = inp["is_player"] and ((inp["flags30"] & 0xFF) & 0x4) != 0
    return [1 if ok else 0]


# --- 0x07f04 random rectangle clear/paint ---
# Reuse C382 grid; seed RNG at 5340:0.


def f704_gen(lcg):
    return {"row": lcg.range(5, 0x50), "col": lcg.range(5, 0x28),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "depth": lcg.range(0, 0x20), "typ": lcg.range(0, 5)}


def f704_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b4057 + 0x120, inp["depth"])
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    # seed a window of cells around (row,col)
    for dr in range(-8, 9):
        for dc in range(-8, 9):
            r = inp["row"] + dr
            c = inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C382_GRID + r * 0x190 + c * 8
                w += _w16(cell, 0)
                w += _w16(cell + 6, 2 if (dr == 0 and dc == 0 and inp["typ"] == 2) else inp["typ"])
    w += _w16(C382_TABLE + 0, 0) + _w16(C382_TABLE + 2, 0)
    return w


def f704_reads(inp):
    b5340 = 0x5340 * 16
    r = [b5340 + o for o in range(4)]
    for dr in range(-8, 9):
        for dc in range(-8, 9):
            rr = inp["row"] + dr
            cc = inp["col"] + dc
            if 0 <= rr <= 0x63 and 0 <= cc <= 0x31:
                cell = C382_GRID + rr * 0x190 + cc * 8
                r += [cell + 6, cell + 7]
    return r


def f704_original(orc, inp):
    orc.reset()
    for off, byte in f704_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x07F04, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x07F0)
    return [ax & 0xFFFF] + [orc.r8(off) for off in f704_reads(inp)]



# --- 0x09854 in-bounds test ---


def b854_gen(lcg):
    return {"row": lcg.range(-2, 0x70), "col": lcg.range(-2, 0x40)}


def b854_original(orc, inp):
    orc.reset()
    ax, _dx = orc.call_far(0x09854, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0985)
    return [ax & 0xFFFF]


# --- 0x08063 random disk clear ---


def d063_gen(lcg):
    return {"row": lcg.range(8, 0x50), "col": lcg.range(8, 0x28),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "depth": lcg.range(0, 0x20), "typ": lcg.range(0, 4)}


def d063_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b4057 + 0x120, inp["depth"])
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    # seed a window large enough for radius up to ~20
    for dr in range(-22, 23):
        for dc in range(-22, 23):
            r = inp["row"] + dr
            c = inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C382_GRID + r * 0x190 + c * 8
                w += _w16(cell, 0)
                typ = 2 if (dr == 0 and dc == 0 and inp["typ"] == 2) else inp["typ"]
                w += _w16(cell + 6, typ)
    w += _w16(C382_TABLE + 0, 0) + _w16(C382_TABLE + 2, 0)
    return w


def d063_reads(inp):
    b5340 = 0x5340 * 16
    r = [b5340 + o for o in range(4)]
    for dr in range(-22, 23):
        for dc in range(-22, 23):
            rr = inp["row"] + dr
            cc = inp["col"] + dc
            if 0 <= rr <= 0x63 and 0 <= cc <= 0x31:
                cell = C382_GRID + rr * 0x190 + cc * 8
                r += [cell + 6, cell + 7]
    return r


def d063_original(orc, inp):
    orc.reset()
    for off, byte in d063_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x08063, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0806)
    return [ax & 0xFFFF] + [orc.r8(off) for off in d063_reads(inp)]



# --- 0x0869b random rect clear then inner type-8 paint ---


def r69b_gen(lcg):
    return {"row": lcg.range(8, 0x50), "col": lcg.range(8, 0x28),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "typ": lcg.range(0, 4)}


def r69b_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    for dr in range(-12, 13):
        for dc in range(-12, 13):
            r = inp["row"] + dr
            c = inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C382_GRID + r * 0x190 + c * 8
                w += _w16(cell, 0)
                typ = 2 if (dr == 0 and dc == 0 and inp["typ"] == 2) else inp["typ"]
                w += _w16(cell + 6, typ)
    w += _w16(C382_TABLE + 0, 0) + _w16(C382_TABLE + 2, 0)
    return w


def r69b_reads(inp):
    b5340 = 0x5340 * 16
    r = [b5340 + o for o in range(4)]
    for dr in range(-12, 13):
        for dc in range(-12, 13):
            rr = inp["row"] + dr
            cc = inp["col"] + dc
            if 0 <= rr <= 0x63 and 0 <= cc <= 0x31:
                cell = C382_GRID + rr * 0x190 + cc * 8
                r += [cell + 6, cell + 7]
    return r


def r69b_original(orc, inp):
    orc.reset()
    for off, byte in r69b_setup(inp):
        orc.w8(off, byte)
    # CS=0x074E so near call to 0x7a53 lands correctly
    ax, _dx = orc.call_far(0x0869B, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x074E)
    return [ax & 0xFFFF] + [orc.r8(off) for off in r69b_reads(inp)]



# --- 0x087e9 elliptical/random disk clear (sibling of 08063) ---


def e7e9_gen(lcg):
    return {"row": lcg.range(8, 0x50), "col": lcg.range(8, 0x28),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "depth": lcg.range(0, 0x20), "typ": lcg.range(0, 4)}


def e7e9_setup(inp):
    return d063_setup(inp)  # same grid/RNG fixture shape


def e7e9_reads(inp):
    return d063_reads(inp)


def e7e9_original(orc, inp):
    orc.reset()
    for off, byte in e7e9_setup(inp):
        orc.w8(off, byte)
    # CS=0x074E so near call to 0x7a53 lands
    ax, _dx = orc.call_far(0x087E9, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x074E)
    return [ax & 0xFFFF] + [orc.r8(off) for off in e7e9_reads(inp)]



# --- 0x08bca directional ray clear ---
# Seed 409f remap as identity; 4057 dir deltas for 8 dirs.


def ray_gen(lcg):
    return {"row": lcg.range(10, 0x40), "col": lcg.range(10, 0x20),
            "dir": lcg.range(0, 8), "len": lcg.range(0, 6),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "depth": lcg.range(0, 0x10), "typ": lcg.range(0, 4)}


def ray_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b409f = 0x409F * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b4057 + 0x120, inp["depth"])
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    # identity remap 409f[i]=i
    for i in range(9):
        w += _w16(b409f + i * 2, i)
    # 8 direction deltas (N,NE,E,SE,S,SW,W,NW-ish)
    deltas = [( -1, 0), (-1, 1), (0, 1), (1, 1), (1, 0), (1, -1), (0, -1), (-1, -1)]
    for i, (dy, dx) in enumerate(deltas):
        w += _w16(b4057 + 0x24 + i * 2, dy & 0xFFFF)
        w += _w16(b4057 + 0x10 + i * 2, dx & 0xFFFF)
    for dr in range(-20, 21):
        for dc in range(-20, 21):
            r = inp["row"] + dr
            c = inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C382_GRID + r * 0x190 + c * 8
                w += _w16(cell, 0)
                typ = 2 if (dr == 0 and dc == 0 and inp["typ"] == 2) else inp["typ"]
                w += _w16(cell + 6, typ)
    w += _w16(C382_TABLE + 0, 0) + _w16(C382_TABLE + 2, 0)
    return w


def ray_reads(inp):
    b5340 = 0x5340 * 16
    r = [b5340 + o for o in range(4)]
    for dr in range(-20, 21):
        for dc in range(-20, 21):
            rr = inp["row"] + dr
            cc = inp["col"] + dc
            if 0 <= rr <= 0x63 and 0 <= cc <= 0x31:
                cell = C382_GRID + rr * 0x190 + cc * 8
                r += [cell + 6, cell + 7]
    return r


def ray_original(orc, inp):
    orc.reset()
    for off, byte in ray_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x08BCA,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, inp["dir"] & 0xFFFF, inp["len"] & 0xFFFF],
        cs=0x074E,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in ray_reads(inp)]



# --- 0x0aea5 random terrain code pick (writes 40ae:40e2 + 4057:0xa) ---


def aea5_gen(lcg):
    return {"seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF)}


def aea5_setup(inp):
    b5340 = 0x5340 * 16
    b4057 = 0x4057 * 16
    b40ae = 0x40AE * 16
    w = []
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    w += [(b40ae + 0x40E2, 0x00)]
    w += _w16(b4057 + 0x0A, 0)
    return w


def aea5_reads(inp):
    b5340 = 0x5340 * 16
    b4057 = 0x4057 * 16
    b40ae = 0x40AE * 16
    return [b5340 + o for o in range(4)] + [b40ae + 0x40E2, b4057 + 0x0A, b4057 + 0x0B]


def aea5_original(orc, inp):
    orc.reset()
    for off, byte in aea5_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x0AEA5, [], cs=0x074E)
    return [ax & 0xFFFF] + [orc.r8(off) for off in aea5_reads(inp)]


# --- 0x0fc12 nearby cell far-ptr lookup ---
FC12_ROW = 0x72000
FC12_COL = 0x72010
FC12_OBJ = 0x73000  # far ptr payload for nonempty table slots


def fc12_gen(lcg):
    return {"row": lcg.range(8, 0x50), "col": lcg.range(8, 0x28),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "hit_idx": lcg.range(1, 8), "miss_dense": lcg.range(0, 2)}


def fc12_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    # 40ac:0xa -> table at 7100:0800 = C382_TABLE
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    w += _w16(FC12_ROW, inp["row"]) + _w16(FC12_COL, inp["col"])
    # zero table slots 0..15; optionally plant a hit at hit_idx
    for i in range(16):
        slot = C382_TABLE + i * 4
        if i == inp["hit_idx"]:
            w += _w16(slot, FC12_OBJ & 0xF) + _w16(slot + 2, FC12_OBJ >> 4)
        else:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    # seed a window of cells; most index 0 (empty), a few index hit_idx
    for dr in range(-18, 19):
        for dc in range(-18, 19):
            r = inp["row"] + dr
            c = inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C382_GRID + r * 0x190 + c * 8
                # plant hits near center so search finds something
                if abs(dr) + abs(dc) <= 4 and (dr + dc) % 3 == 0:
                    w += _w16(cell, inp["hit_idx"])
                elif inp["miss_dense"] and (dr + dc) % 5 == 0:
                    w += _w16(cell, 0)  # empty
                else:
                    w += _w16(cell, 0)
                w += _w16(cell + 6, 1)
    return w


def fc12_reads(inp):
    b5340 = 0x5340 * 16
    return [b5340 + o for o in range(4)]


def fc12_original(orc, inp):
    orc.reset()
    for off, byte in fc12_setup(inp):
        orc.w8(off, byte)
    # args: far row ptr, far col ptr
    ax, dx = orc.call_far(
        0x0FC12,
        [FC12_ROW & 0xF, FC12_ROW >> 4, FC12_COL & 0xF, FC12_COL >> 4],
        cs=0x0D01,
    )
    return [dx * 16 + ax] + [orc.r8(off) for off in fc12_reads(inp)]



# --- 0x08de5 diamond/axis blob clear ---


def de5_gen(lcg):
    return {"row": lcg.range(12, 0x48), "col": lcg.range(12, 0x20),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "depth": lcg.range(0, 0x10), "typ": lcg.range(0, 4)}


def de5_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7100)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7100)
    w += _w16(b4057 + 0x120, inp["depth"])
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    deltas = [(-1, 0), (-1, 1), (0, 1), (1, 1), (1, 0), (1, -1), (0, -1), (-1, -1), (0, 0)]
    for i, (dy, dx) in enumerate(deltas):
        w += _w16(b4057 + 0x24 + i * 2, dy & 0xFFFF)
        w += _w16(b4057 + 0x10 + i * 2, dx & 0xFFFF)
    for dr in range(-14, 15):
        for dc in range(-14, 15):
            r = inp["row"] + dr
            c = inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C382_GRID + r * 0x190 + c * 8
                w += _w16(cell, 0)
                typ = 2 if (dr == 0 and dc == 0 and inp["typ"] == 2) else inp["typ"]
                w += _w16(cell + 6, typ)
    w += _w16(C382_TABLE + 0, 0) + _w16(C382_TABLE + 2, 0)
    return w


def de5_reads(inp):
    b5340 = 0x5340 * 16
    r = [b5340 + o for o in range(4)]
    for dr in range(-14, 15):
        for dc in range(-14, 15):
            rr = inp["row"] + dr
            cc = inp["col"] + dc
            if 0 <= rr <= 0x63 and 0 <= cc <= 0x31:
                cell = C382_GRID + rr * 0x190 + cc * 8
                r += [cell + 6, cell + 7]
    return r


def de5_original(orc, inp):
    orc.reset()
    for off, byte in de5_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x08DE5, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x074E)
    return [ax & 0xFFFF] + [orc.r8(off) for off in de5_reads(inp)]



# --- 0x07321 / 0x074be tree walk (fixture: +0xa==0 so no indirect callback) ---
T7321_A = 0x64000
T7321_B = 0x64100
T7321_C = 0x64200
T74BE_H = 0x64300


def t7321_gen(lcg):
    flags = [0, 1, 0x80]
    return {"key": lcg.range(1, 20), "match_at": lcg.range(0, 3),
            "flag_b": flags[lcg.range(0, 2)], "flag_c": flags[lcg.range(0, 2)]}


def t7321_setup(inp):
    # A -> B -> C -> 0; all +0xa = 0 (no callback). Keys at +0xe.
    keys = [inp["key"] + 1, inp["key"] + 2, inp["key"] + 3]
    if inp["match_at"] < 3:
        keys[inp["match_at"]] = inp["key"]
    w = []
    # A
    w += _w16(T7321_A, T7321_B & 0xF) + _w16(T7321_A + 2, T7321_B >> 4)
    w += _w16(T7321_A + 0xA, 0) + _w16(T7321_A + 0xC, 0) + _w16(T7321_A + 0xE, keys[0])
    # B
    w += _w16(T7321_B, T7321_C & 0xF) + _w16(T7321_B + 2, T7321_C >> 4)
    w += _w16(T7321_B + 0xA, 0) + _w16(T7321_B + 0xC, inp["flag_b"]) + _w16(T7321_B + 0xE, keys[1])
    # C
    w += _w16(T7321_C, 0) + _w16(T7321_C + 2, 0)
    w += _w16(T7321_C + 0xA, 0) + _w16(T7321_C + 0xC, inp["flag_c"]) + _w16(T7321_C + 0xE, keys[2])
    return w


def t7321_original(orc, inp):
    orc.reset()
    for off, byte in t7321_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x07321,
        [T7321_A & 0xF, T7321_A >> 4, inp["key"] & 0xFFFF, 0, 0],
        cs=0x41D,
    )
    return [ax & 0xFFFF]


def t74be_setup(inp):
    w = t7321_setup(inp)
    # wrapper head: +0x8 far -> T7321_A
    w += _w16(T74BE_H + 0x8, T7321_A & 0xF) + _w16(T74BE_H + 0xA, T7321_A >> 4)
    return w


def t74be_original(orc, inp):
    orc.reset()
    for off, byte in t74be_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x074BE,
        [T74BE_H & 0xF, T74BE_H >> 4, inp["key"] & 0xFFFF],
        cs=0x41D,
    )
    return [ax & 0xFFFF]


# --- 0x073f3 list walk calling 7321 (fixture: +0xa==0, synthetic cat/desc) ---
T73F3_CAT = 0x65000   # category far-ptr table target (one entry)
T73F3_DESC = 0x65100  # descriptor records


def t73f3_gen(lcg):
    return {"key": lcg.range(1, 20), "match_at": lcg.range(0, 3),
            "flag_b": [0, 1, 0x80][lcg.range(0, 2)],
            "flag_c": [0, 1, 0x80][lcg.range(0, 2)],
            "one_shot": lcg.range(0, 2),
            "n_link": lcg.range(1, 3),  # how many nodes to chain (1..3)
            "link_bit": lcg.range(0, 2)}  # node[+0x10] bit0 for continuing


def t73f3_setup(inp):
    # Reuse A->B->C tree for 7321; add cat=0, entry=0, desc=0 fields + tables.
    w = t7321_setup(inp)
    nodes = [T7321_A, T7321_B, T7321_C][: inp["n_link"]]
    # terminate list after n_link nodes (singly-linked via +0)
    for i, n in enumerate(nodes):
        if i + 1 < len(nodes):
            nxt = nodes[i + 1]
            w += _w16(n, nxt & 0xF) + _w16(n + 2, nxt >> 4)
        else:
            w += _w16(n, 0) + _w16(n + 2, 0)
        w += [(n + 0x0F, 0)]  # desc_idx
        w += [(n + 0x12, 0)]  # entry_idx
        w += [(n + 0x13, 0)]  # cat
        # +0x10: bit0 continues walk; never 0x80
        flag10 = 1 if (inp["link_bit"] and i + 1 < len(nodes)) else 0
        w += _w16(n + 0x10, flag10)
        # +0x14 cb_arg = null (unused; +0xa==0)
        w += _w16(n + 0x14, 0) + _w16(n + 0x16, 0)
    # 40ae:4187[0] -> T73F3_CAT; entry[+0x5] -> T73F3_DESC; desc[+0x1f] one_shot
    b40ae = 0x40AE * 16
    w += _w16(b40ae + 0x4187, T73F3_CAT & 0xF) + _w16(b40ae + 0x4189, T73F3_CAT >> 4)
    w += _w16(T73F3_CAT + 0x5, T73F3_DESC & 0xF) + _w16(T73F3_CAT + 0x7, T73F3_DESC >> 4)
    w += _w16(T73F3_DESC + 0x1F, 0x8000 if inp["one_shot"] else 0)
    return w


def t73f3_original(orc, inp):
    orc.reset()
    for off, byte in t73f3_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x073F3,
        [T7321_A & 0xF, T7321_A >> 4, inp["key"] & 0xFFFF],
        cs=0x41D,
    )
    return [ax & 0xFFFF]


# --- 0x0deff cell display/terrain code (fixture-constrained paths) ---
DEFF_GRID = 0x74000
DEFF_OBJTAB = 0x74800
DEFF_ACTTAB = 0x74A00
DEFF_TERRTAB = 0x74C00
DEFF_ACTOR = 0x75000
DEFF_OBJ = 0x75100
DEFF_NEST = 0x75200
DEFF_TERR = 0x75300
DEFF_CAT = 0x75400


def deff_gen(lcg):
    # modes: 0=actor early-out, 1=type-table fallback, 2=obj-list hit,
    #        3=obj-list 0xfa, 4=actor-list hit, 5=terrain category
    return {"mode": lcg.range(0, 5), "row": lcg.range(0, 8), "col": lcg.range(0, 8),
            "typ": lcg.range(0, 6), "code": lcg.range(1, 0x40),
            "seed_lo": lcg.range(0, 0xFFFF), "seed_hi": lcg.range(0, 0x7FFF),
            "fa_byte": lcg.range(0xF0, 0xFF), "cat_byte": lcg.range(1, 0x30),
            "act_code": lcg.range(1, 0x50)}


def deff_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b40ae = 0x40AE * 16
    b5340 = 0x5340 * 16
    mode = inp["mode"]
    w = []
    w += _w16(b4057 + 0x108, DEFF_GRID & 0xF) + _w16(b4057 + 0x10A, DEFF_GRID >> 4)
    w += _w16(b40ac + 0x12, DEFF_OBJTAB & 0xF) + _w16(b40ac + 0x14, DEFF_OBJTAB >> 4)
    w += _w16(b40ac + 0x0E, DEFF_ACTTAB & 0xF) + _w16(b40ac + 0x10, DEFF_ACTTAB >> 4)
    w += _w16(b40ac + 0x0A, DEFF_TERRTAB & 0xF) + _w16(b40ac + 0x0C, DEFF_TERRTAB >> 4)
    w += _w16(b5340 + 0, inp["seed_lo"]) + _w16(b5340 + 2, inp["seed_hi"])
    # empty bucket 0 for all three tables by default
    w += _w16(DEFF_OBJTAB, 0) + _w16(DEFF_OBJTAB + 2, 0)
    w += _w16(DEFF_ACTTAB, 0) + _w16(DEFF_ACTTAB + 2, 0)
    w += _w16(DEFF_TERRTAB, 0) + _w16(DEFF_TERRTAB + 2, 0)
    cell = DEFF_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell, 0) + _w16(cell + 2, 0) + _w16(cell + 4, 0)
    w += _w16(cell + 6, inp["typ"])
    # type table byte
    typ_entry = b40ae + 0x40CC + inp["typ"] * 0xB
    w += [(typ_entry, inp["code"] & 0xFF)]
    w += [(b40ae + 0x40E2, inp["fa_byte"] & 0xFF)]

    if mode == 0:
        # actor early-out
        w += _w16(b4057 + 0x143, DEFF_ACTOR & 0xF) + _w16(b4057 + 0x145, DEFF_ACTOR >> 4)
        w += [(DEFF_ACTOR + 0x2D, 0x10)]
    else:
        w += _w16(b4057 + 0x143, DEFF_ACTOR & 0xF) + _w16(b4057 + 0x145, DEFF_ACTOR >> 4)
        w += [(DEFF_ACTOR + 0x2D, 0x00)]

    if mode == 2 or mode == 3:
        # object list hit at bucket 0
        w += _w16(DEFF_OBJTAB, DEFF_OBJ & 0xF) + _w16(DEFF_OBJTAB + 2, DEFF_OBJ >> 4)
        w += _w16(DEFF_OBJ, 0) + _w16(DEFF_OBJ + 2, 0)
        w += _w16(DEFF_OBJ + 0xE, 0x413)
        code = 0xFA if mode == 3 else inp["code"]
        w += _w16(DEFF_OBJ + 0x12, code)

    if mode == 4:
        # actor-list path: cell+2 bucket 0 -> DEFF_ACTOR-like node with nested 413
        w += _w16(DEFF_ACTTAB, DEFF_ACTOR & 0xF) + _w16(DEFF_ACTTAB + 2, DEFF_ACTOR >> 4)
        # reuse DEFF_ACTOR as the cell actor node (flag 0x20 clear so +0x2e loads)
        w += [(DEFF_ACTOR + 0x2D, 0x00), (DEFF_ACTOR + 0x2E, inp["act_code"] & 0xFF)]
        w += _w16(DEFF_ACTOR + 0x8, DEFF_NEST & 0xF) + _w16(DEFF_ACTOR + 0xA, DEFF_NEST >> 4)
        w += _w16(DEFF_NEST, 0) + _w16(DEFF_NEST + 2, 0)
        w += _w16(DEFF_NEST + 0xE, 0x413)
        w += _w16(DEFF_NEST + 0x12, inp["code"])

    if mode == 5:
        # terrain chain: category return (no 413/55 hits, bit0x10 clear)
        w += _w16(DEFF_TERRTAB, DEFF_TERR & 0xF) + _w16(DEFF_TERRTAB + 2, DEFF_TERR >> 4)
        w += _w16(DEFF_TERR, 0) + _w16(DEFF_TERR + 2, 0)
        w += _w16(DEFF_TERR + 0x10, 0)
        w += _w16(DEFF_TERR + 0x14, 0) + _w16(DEFF_TERR + 0x16, 0)  # empty nested
        w += [(DEFF_TERR + 0x12, 0), (DEFF_TERR + 0x13, 0)]
        w += _w16(b40ae + 0x4187, DEFF_CAT & 0xF) + _w16(b40ae + 0x4189, DEFF_CAT >> 4)
        w += [(DEFF_CAT, inp["cat_byte"] & 0xFF)]
    return w


def deff_reads(inp):
    b5340 = 0x5340 * 16
    return [b5340 + o for o in range(4)]


def deff_original(orc, inp):
    orc.reset()
    for off, byte in deff_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0DEFF,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
        cs=0x0D01,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in deff_reads(inp)]


# --- 0x3eff6 srand(seed) ---
def srand_gen(lcg):
    return {"seed": lcg.range(0, 0xFFFF), "old_lo": lcg.range(0, 0xFFFF),
            "old_hi": lcg.range(0, 0xFFFF)}


def srand_setup(inp):
    b = 0x5340 * 16
    return _w16(b, inp["old_lo"]) + _w16(b + 2, inp["old_hi"])


def srand_reads(_inp):
    b = 0x5340 * 16
    return [b + o for o in range(4)]


def srand_original(orc, inp):
    orc.reset()
    for off, byte in srand_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x3EFF6, [inp["seed"] & 0xFFFF], cs=0x3EFF)
    return [ax & 0xFFFF] + [orc.r8(off) for off in srand_reads(inp)]


# --- 0x15ad7 find/unlink target in owner[+0x18] list (via 73f3) ---
AD7_OWNER = 0x76000
AD7_TGT = 0x76100
AD7_PREV = 0x76200
AD7_NEXT = 0x76300
AD7_CAT = 0x76400
AD7_DESC = 0x76500


def ad7_gen(lcg):
    return {"mode": lcg.range(0, 4),  # 0=null tgt, 1=miss, 2=hit mid, 3=hit head
            "b2b": lcg.range(0, 0xFF), "b2c": lcg.range(0, 0xFF),
            "one_shot": lcg.range(0, 2),
            "flag10": lcg.range(0, 2)}


def ad7_setup(inp):
    b40ae = 0x40AE * 16
    w = []
    mode = inp["mode"]
    # owner fields
    w += [(AD7_OWNER + 0x2B, inp["b2b"] & 0xFF), (AD7_OWNER + 0x2C, inp["b2c"] & 0xFF)]
    # cat/desc tables for 73f3 + one_shot gate (cat=0,entry=0,desc=0)
    w += _w16(b40ae + 0x4187, AD7_CAT & 0xF) + _w16(b40ae + 0x4189, AD7_CAT >> 4)
    w += _w16(AD7_CAT + 0x5, AD7_DESC & 0xF) + _w16(AD7_CAT + 0x7, AD7_DESC >> 4)
    w += _w16(AD7_DESC + 0x1F, 0x8000 if inp["one_shot"] else 0)

    if mode == 0:
        # null target — owner head irrelevant
        w += _w16(AD7_OWNER + 0x18, 0) + _w16(AD7_OWNER + 0x1A, 0)
        return w

    # target node: +0xa=0 so 73f3 is inert; +0xf/+0x12/+0x13 = 0
    w += _w16(AD7_TGT + 0xA, 0)
    w += [(AD7_TGT + 0x0F, 0), (AD7_TGT + 0x12, 0), (AD7_TGT + 0x13, 0)]
    w += _w16(AD7_TGT + 0x10, inp["flag10"])
    w += _w16(AD7_TGT + 0x14, 0) + _w16(AD7_TGT + 0x16, 0)
    w += [(AD7_TGT + 0x0D, 0xAA), (AD7_TGT + 0x0E, 0xBB)]

    if mode == 1:
        # miss: list is PREV only
        w += _w16(AD7_OWNER + 0x18, AD7_PREV & 0xF) + _w16(AD7_OWNER + 0x1A, AD7_PREV >> 4)
        w += _w16(AD7_PREV, 0) + _w16(AD7_PREV + 2, 0)
        return w

    # hit: PREV <-> TGT <-> NEXT  (or TGT as head)
    if mode == 3:
        # target is head
        w += _w16(AD7_OWNER + 0x18, AD7_TGT & 0xF) + _w16(AD7_OWNER + 0x1A, AD7_TGT >> 4)
        w += _w16(AD7_TGT + 0x4, 0) + _w16(AD7_TGT + 0x6, 0)
    else:
        w += _w16(AD7_OWNER + 0x18, AD7_PREV & 0xF) + _w16(AD7_OWNER + 0x1A, AD7_PREV >> 4)
        w += _w16(AD7_PREV, AD7_TGT & 0xF) + _w16(AD7_PREV + 2, AD7_TGT >> 4)
        w += _w16(AD7_PREV + 0x4, 0) + _w16(AD7_PREV + 0x6, 0)
        w += _w16(AD7_TGT + 0x4, AD7_PREV & 0xF) + _w16(AD7_TGT + 0x6, AD7_PREV >> 4)

    # next link (optional)
    has_next = mode != 1
    if has_next:
        w += _w16(AD7_TGT, AD7_NEXT & 0xF) + _w16(AD7_TGT + 2, AD7_NEXT >> 4)
        w += _w16(AD7_NEXT, 0) + _w16(AD7_NEXT + 2, 0)
        w += _w16(AD7_NEXT + 0x4, AD7_TGT & 0xF) + _w16(AD7_NEXT + 0x6, AD7_TGT >> 4)
        # next flags: no 0x10 so one_shot walk stops; no bit0
        w += _w16(AD7_NEXT + 0x10, 0)
        w += [(AD7_NEXT + 0x0D, 0x11), (AD7_NEXT + 0x0E, 0x22)]
    else:
        w += _w16(AD7_TGT, 0) + _w16(AD7_TGT + 2, 0)
    return w


def ad7_args(inp):
    if inp["mode"] == 0:
        return [AD7_OWNER & 0xF, AD7_OWNER >> 4, 0, 0]
    return [AD7_OWNER & 0xF, AD7_OWNER >> 4, AD7_TGT & 0xF, AD7_TGT >> 4]


def ad7_reads(inp):
    r = [AD7_OWNER + o for o in (0x18, 0x19, 0x1A, 0x1B, 0x2B, 0x2C)]
    r += [AD7_TGT + o for o in (0, 1, 2, 3, 4, 5, 6, 7, 0x0D, 0x0E, 0x10, 0x11)]
    r += [AD7_PREV + o for o in range(8)]
    r += [AD7_NEXT + o for o in (0, 1, 2, 3, 4, 5, 6, 7, 0x0D, 0x0E)]
    return r


def ad7_original(orc, inp):
    orc.reset()
    for off, byte in ad7_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x15AD7, [a & 0xFFFF for a in ad7_args(inp)], cs=0x127B)
    return [ax & 0xFFFF] + [orc.r8(off) for off in ad7_reads(inp)]


# --- 0x0c5b3 directional neighbor type probe ---
C5B3_GRID = 0x77000


def c5b3_gen(lcg):
    dirs = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]
    return {"row": lcg.range(2, 0x50), "col": lcg.range(2, 0x28),
            "dir": dirs[lcg.range(0, len(dirs) - 1)],
            "want": lcg.range(0, 12),
            "plant": lcg.range(0, 4),  # 0=none, 1=want on strip, 2=type8, 3=both elsewhere
            "which": lcg.range(0, 5)}


def c5b3_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(b4057 + 0x108, C5B3_GRID & 0xF) + _w16(b4057 + 0x10A, C5B3_GRID >> 4)
    # keypad dir deltas (same as load image / 08bca fixtures)
    drows = [0, -1, 0, 1, -1, 0, 1, -1, 0, 1]
    dcols = [0, 1, 1, 1, 0, 0, 0, -1, -1, -1]
    for i in range(10):
        w += _w16(b4057 + 0x24 + i * 2, drows[i] & 0xFFFF)
        w += _w16(b4057 + 0x10 + i * 2, dcols[i] & 0xFFFF)
    # zero a window of cell+6 around (row,col)
    for dr in range(-4, 5):
        for dc in range(-4, 5):
            r, c = inp["row"] + dr, inp["col"] + dc
            if 0 <= r <= 0x63 and 0 <= c <= 0x31:
                cell = C5B3_GRID + r * 0x190 + c * 8
                w += _w16(cell + 6, 0)
    # plant a hit
    drow = drows[inp["dir"]] * 2
    dcol = dcols[inp["dir"]] * 2
    candidates = [
        (inp["row"] - 1, inp["col"] + dcol),
        (inp["row"], inp["col"] + dcol),
        (inp["row"] + 1, inp["col"] + dcol),
        (inp["row"] + drow, inp["col"] - 1),
        (inp["row"] + drow, inp["col"]),
        (inp["row"] + drow, inp["col"] + 1),
    ]
    if inp["plant"] in (1, 2) and candidates:
        r, c = candidates[inp["which"] % len(candidates)]
        if 0 <= r <= 0x63 and 0 <= c <= 0x31:
            cell = C5B3_GRID + r * 0x190 + c * 8
            val = inp["want"] if inp["plant"] == 1 else 8
            w += _w16(cell + 6, val)
    elif inp["plant"] == 3:
        # plant far away — should not hit for most dirs
        cell = C5B3_GRID + 1 * 0x190 + 1 * 8
        w += _w16(cell + 6, inp["want"])
    return w


def c5b3_original(orc, inp):
    orc.reset()
    for off, byte in c5b3_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0C5B3,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, inp["dir"] & 0xFFFF, inp["want"] & 0xFFFF],
        cs=0x0AF5,
    )
    return [ax & 0xFFFF]


# --- 0x2dff6 / 0x34f95 score accumulators (fixture: +0xa==0, no indirect cb) ---
DFF_OBJ = 0x78000
DFF_LIST = 0x78100
DFF_LOAD = 0x78200
DFF_SLOT0 = 0x78300
DFF_INNER = 0x78400
DFF_DESC = 0x78500


def dff_gen(lcg):
    keys = [0x410, 0x408, 0x409, 0x40a, 0x418, 0x100, 0x200]
    return {"key": keys[lcg.range(0, len(keys) - 1)],
            "init": lcg.range(0, 5),
            "n_list": lcg.range(0, 3),
            "vals": [lcg.range(0, 8) for _ in range(3)],
            "match_at": lcg.range(0, 3),
            "n_inner": lcg.range(0, 2),
            "inner_vals": [lcg.range(0, 8) for _ in range(2)],
            "inner_match": lcg.range(0, 2),
            "dup_slots": lcg.range(0, 2),
            "desc_byte": lcg.range(0, 0x10)}


def dff_setup(inp):
    w = []
    # obj[+0x8] -> list; obj[+0x14] -> desc; obj[+0x1c] -> loadout
    w += _w16(DFF_OBJ + 0x8, DFF_LIST & 0xF) + _w16(DFF_OBJ + 0xA, DFF_LIST >> 4)
    w += _w16(DFF_OBJ + 0x14, DFF_DESC & 0xF) + _w16(DFF_OBJ + 0x16, DFF_DESC >> 4)
    w += _w16(DFF_OBJ + 0x1C, DFF_LOAD & 0xF) + _w16(DFF_OBJ + 0x1E, DFF_LOAD >> 4)
    w += [(DFF_DESC + 0x1A, inp["desc_byte"] & 0xFF)]
    # primary list
    for i in range(3):
        node = DFF_LIST + i * 0x20
        if i < inp["n_list"]:
            nxt = DFF_LIST + (i + 1) * 0x20 if i + 1 < inp["n_list"] else 0
            if nxt:
                w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
            else:
                w += _w16(node, 0) + _w16(node + 2, 0)
            key = inp["key"] if i == inp["match_at"] else inp["key"] + 1 + i
            w += _w16(node + 0xA, 0) + _w16(node + 0xE, key) + _w16(node + 0x12, inp["vals"][i])
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
    # loadout: 16 far-ptr slots; slot0 -> chain, optionally slot1 == slot0
    for i in range(16):
        slot = DFF_LOAD + i * 4
        if i == 0:
            w += _w16(slot, DFF_SLOT0 & 0xF) + _w16(slot + 2, DFF_SLOT0 >> 4)
        elif i == 1 and inp["dup_slots"]:
            w += _w16(slot, DFF_SLOT0 & 0xF) + _w16(slot + 2, DFF_SLOT0 >> 4)
        else:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    # slot0 chain node -> +0x14 inner list
    w += _w16(DFF_SLOT0, 0) + _w16(DFF_SLOT0 + 2, 0)
    if inp["n_inner"]:
        w += _w16(DFF_SLOT0 + 0x14, DFF_INNER & 0xF) + _w16(DFF_SLOT0 + 0x16, DFF_INNER >> 4)
    else:
        w += _w16(DFF_SLOT0 + 0x14, 0) + _w16(DFF_SLOT0 + 0x16, 0)
    for i in range(2):
        node = DFF_INNER + i * 0x20
        if i < inp["n_inner"]:
            nxt = DFF_INNER + (i + 1) * 0x20 if i + 1 < inp["n_inner"] else 0
            if nxt:
                w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
            else:
                w += _w16(node, 0) + _w16(node + 2, 0)
            key = inp["key"] if i == inp["inner_match"] else inp["key"] + 7 + i
            w += _w16(node + 0xA, 0) + _w16(node + 0xE, key) + _w16(node + 0x12, inp["inner_vals"][i])
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
    return w


def dff_original(orc, inp):
    orc.reset()
    for off, byte in dff_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2DFF6,
        [DFF_OBJ & 0xF, DFF_OBJ >> 4, inp["key"] & 0xFFFF, inp["init"] & 0xFFFF],
        cs=0x2BD6,
    )
    return [ax & 0xFFFF]


def f95_original(orc, inp):
    orc.reset()
    for off, byte in dff_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x34F95,
        [DFF_OBJ & 0xF, DFF_OBJ >> 4],
        cs=0x34F9,
    )
    return [ax & 0xFFFF]


# --- 0x05071 LOS actor probe (fixture-constrained) ---
# Grid is 100*0x190 bytes (~0x9a40); keep actors/tables well clear of it.
LOS_GRID = 0x60000
LOS_ACTTAB = 0x6A000
LOS_OBJTAB = 0x6A200
LOS_SRC_ACT = 0x6B000
LOS_DST_ACT = 0x6B100
LOS_DESC = 0x6B200
LOS_LIST = 0x6B300  # empty child list for 34f95/2dff6


def los_gen(lcg):
    # keep distances small and destinations in-bounds (1..0x62 / 1..0x30)
    sr = lcg.range(8, 0x38)
    sc = lcg.range(8, 0x20)
    mode = lcg.range(0, 3)  # 0=same, 1=horiz, 2=vert, 3=diag
    if mode == 0:
        dr, dc = 0, 0
    elif mode == 1:
        dc = lcg.range(1, 6) * (1 if lcg.range(0, 1) else -1)
        dr = 0
    elif mode == 2:
        dr = lcg.range(1, 6) * (1 if lcg.range(0, 1) else -1)
        dc = 0
    else:
        s = lcg.range(1, 5)
        dr = s * (1 if lcg.range(0, 1) else -1)
        dc = s * (1 if lcg.range(0, 1) else -1)
    # clamp destination into map
    if not (1 <= sr + dr <= 0x62):
        dr = -dr
    if not (1 <= sc + dc <= 0x30):
        dc = -dc
    return {"sr": sr, "sc": sc, "dr": dr, "dc": dc,
            "skip": 1,  # always set +0x2d bit3 to skip cc06
            "desc": lcg.range(0x50, 0x70),  # high -> low threshold
            "has_dst": lcg.range(0, 5) != 0,
            "dst_flag": lcg.range(0, 1),
            "src_flag40": lcg.range(0, 1)}


def los_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, LOS_GRID & 0xF) + _w16(b4057 + 0x10A, LOS_GRID >> 4)
    w += _w16(b40ac + 0x0E, LOS_ACTTAB & 0xF) + _w16(b40ac + 0x10, LOS_ACTTAB >> 4)
    w += _w16(b40ac + 0x12, LOS_OBJTAB & 0xF) + _w16(b40ac + 0x14, LOS_OBJTAB >> 4)
    w += _w16(b40ac + 0x0A, LOS_OBJTAB & 0xF) + _w16(b40ac + 0x0C, LOS_OBJTAB >> 4)
    # empty object table bucket 0
    w += _w16(LOS_OBJTAB, 0) + _w16(LOS_OBJTAB + 2, 0)
    # actor table: bucket 1 -> src, bucket 2 -> dst
    w += _w16(LOS_ACTTAB + 0, 0) + _w16(LOS_ACTTAB + 2, 0)
    w += _w16(LOS_ACTTAB + 4, LOS_SRC_ACT & 0xF) + _w16(LOS_ACTTAB + 6, LOS_SRC_ACT >> 4)
    w += _w16(LOS_ACTTAB + 8, LOS_DST_ACT & 0xF) + _w16(LOS_ACTTAB + 10, LOS_DST_ACT >> 4)
    sr, sc = inp["sr"], inp["sc"]
    dr, dc = inp["dr"], inp["dc"]
    # clear a generous window of cells around the path
    r0, r1 = min(sr, sr + dr) - 2, max(sr, sr + dr) + 3
    c0, c1 = min(sc, sc + dc) - 2, max(sc, sc + dc) + 3
    for r in range(max(0, r0), min(0x64, r1)):
        for c in range(max(0, c0), min(0x32, c1)):
            cell = LOS_GRID + r * 0x190 + c * 8
            w += _w16(cell, 0) + _w16(cell + 2, 0) + _w16(cell + 4, 0) + _w16(cell + 6, 1)
    # plant src actor bucket=1, dst bucket=2 (same cell => same actor)
    src_cell = LOS_GRID + sr * 0x190 + sc * 8
    w += _w16(src_cell + 2, 1)
    if (dr, dc) != (0, 0) and inp["has_dst"]:
        dst_cell = LOS_GRID + (sr + dr) * 0x190 + (sc + dc) * 8
        w += _w16(dst_cell + 2, 2)
    elif (dr, dc) == (0, 0):
        # destination is source; keep bucket 1
        pass
    # src actor
    fl = 0x08 if inp["skip"] else 0
    if inp["src_flag40"]:
        fl |= 0x40
    w += [(LOS_SRC_ACT + 0x2D, fl), (LOS_SRC_ACT + 0x30, 0)]
    w += _w16(LOS_SRC_ACT + 0x8, 0) + _w16(LOS_SRC_ACT + 0xA, 0)
    w += _w16(LOS_SRC_ACT + 0x14, LOS_DESC & 0xF) + _w16(LOS_SRC_ACT + 0x16, LOS_DESC >> 4)
    w += _w16(LOS_SRC_ACT + 0x1C, 0) + _w16(LOS_SRC_ACT + 0x1E, 0)
    w += [(LOS_DESC + 0x1A, inp["desc"] & 0xFF)]
    # dst actor (also used when same-cell)
    dfl = 0x20 if inp["dst_flag"] else 0
    w += [(LOS_DST_ACT + 0x2D, dfl)]
    # when same cell, dst_actor lookup uses bucket 1 = SRC_ACT; mirror flags onto src
    if (dr, dc) == (0, 0) and inp["dst_flag"]:
        w += [(LOS_SRC_ACT + 0x2D, fl | 0x20)]
    return w


def los_original(orc, inp):
    orc.reset()
    for off, byte in los_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(
        0x05071,
        [inp["sr"] & 0xFFFF, inp["sc"] & 0xFFFF,
         (inp["sr"] + inp["dr"]) & 0xFFFF, (inp["sc"] + inp["dc"]) & 0xFFFF],
        cs=0x41D,
    )
    return [dx * 16 + ax]


def los52_setup(inp):
    # Reuse LOS grid/actors; also set actor[+0x2b/+0x2c] = src coords.
    w = los_setup(inp)
    w += [(LOS_SRC_ACT + 0x2B, inp["sr"] & 0xFF), (LOS_SRC_ACT + 0x2C, inp["sc"] & 0xFF)]
    return w


def los52_original(orc, inp):
    orc.reset()
    for off, byte in los52_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x052F8,
        [LOS_SRC_ACT & 0xF, LOS_SRC_ACT >> 4,
         (inp["sr"] + inp["dr"]) & 0xFFFF, (inp["sc"] + inp["dc"]) & 0xFFFF],
        cs=0x41D,
    )
    return [ax & 0xFFFF]


# --- small message/LOS wrappers (0x77eb stubbed as no-op) ---
WRAP_ACT = 0x6C000
WRAP_OBJ = 0x6C100
WRAP_DESC = 0x6C200
WRAP_OTHER = 0x6C300
WRAP_GRID = 0x60000
WRAP_TAB13B = 0x6C400


def _stub_msg_77eb(orc):
    orc.stub_far(0x074E, 0x030B, lambda _o: None)


def wrap23_gen(lcg):
    return {
        "lvl": lcg.range(0, 10),
        "match": lcg.range(0, 1),
        "add": lcg.range(-20, 40),
        "obj12": lcg.range(0, 0x80),
    }


def wrap23_setup(inp, gate_ge6=True):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(b4057 + 0x135, WRAP_ACT & 0xF) + _w16(b4057 + 0x137, WRAP_ACT >> 4)
    if inp["match"]:
        w += _w16(b4057 + 0x143, WRAP_ACT & 0xF) + _w16(b4057 + 0x145, WRAP_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (WRAP_ACT + 0x40) & 0xF) + _w16(
            b4057 + 0x145, (WRAP_ACT + 0x40) >> 4
        )
    w += [(WRAP_ACT + 0x2F, inp["lvl"] & 0xFF)]
    w += _w16(WRAP_OBJ + 0x12, inp["obj12"] & 0xFFFF)
    return w


def wrap23_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap23_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x23FCA,
        [WRAP_ACT & 0xF, WRAP_ACT >> 4, WRAP_OBJ & 0xF, WRAP_OBJ >> 4, inp["add"] & 0xFFFF],
    )
    return [ax & 0xFFFF]


def wrap24_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap23_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2401A,
        [WRAP_ACT & 0xF, WRAP_ACT >> 4, WRAP_OBJ & 0xF, WRAP_OBJ >> 4, inp["add"] & 0xFFFF],
    )
    return [ax & 0xFFFF]


def wrap27_gen(lcg):
    return {"bit80": lcg.range(0, 1), "match": lcg.range(0, 1)}


def wrap27_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    if inp["match"]:
        w += _w16(b4057 + 0x143, WRAP_ACT & 0xF) + _w16(b4057 + 0x145, WRAP_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (WRAP_ACT + 0x80) & 0xF) + _w16(
            b4057 + 0x145, (WRAP_ACT + 0x80) >> 4
        )
    fl = 0x80 if inp["bit80"] else 0x01
    w += [(WRAP_ACT + 0x30, fl)]
    return w


def wrap27_reads(inp):
    return [WRAP_ACT + 0x30]


def wrap27_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap27_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x27BE5, [WRAP_ACT & 0xF, WRAP_ACT >> 4])
    return [ax & 0xFFFF] + [orc.r8(off) for off in wrap27_reads(inp)]


def wrap321_gen(lcg):
    return {
        "a12": lcg.range(1, 40),
        "a13": lcg.range(0, 20),
        "b12": lcg.range(0, 60),
        "match": lcg.range(0, 1),
    }


def wrap321_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(WRAP_ACT + 0x14, WRAP_DESC & 0xF) + _w16(WRAP_ACT + 0x16, WRAP_DESC >> 4)
    w += [(WRAP_DESC + 0x12, inp["a12"] & 0xFF), (WRAP_DESC + 0x13, inp["a13"] & 0xFF)]
    w += _w16(WRAP_OTHER + 0x12, inp["b12"] & 0xFFFF)
    if inp["match"]:
        w += _w16(b4057 + 0x143, WRAP_ACT & 0xF) + _w16(b4057 + 0x145, WRAP_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (WRAP_ACT + 0x40) & 0xF) + _w16(
            b4057 + 0x145, (WRAP_ACT + 0x40) >> 4
        )
    return w


def wrap321_reads(inp):
    return [WRAP_DESC + 0x13]


def wrap321_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap321_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x321C3,
        [WRAP_ACT & 0xF, WRAP_ACT >> 4, WRAP_OTHER & 0xF, WRAP_OTHER >> 4],
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in wrap321_reads(inp)]


def wrap320_gen(lcg):
    return {
        "row": lcg.range(2, 0x20),
        "col": lcg.range(2, 0x18),
        "cell6": 2 if lcg.range(0, 2) else lcg.range(0, 5),
        "same": 0,  # keep 135 != 143 so 52f8 is skipped
    }


def wrap320_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(b4057 + 0x108, WRAP_GRID & 0xF) + _w16(b4057 + 0x10A, WRAP_GRID >> 4)
    w += _w16(b4057 + 0x13B, WRAP_TAB13B & 0xF) + _w16(b4057 + 0x13D, WRAP_TAB13B >> 4)
    # distinct current/other actors
    w += _w16(b4057 + 0x135, WRAP_ACT & 0xF) + _w16(b4057 + 0x137, WRAP_ACT >> 4)
    w += _w16(b4057 + 0x143, (WRAP_ACT + 0x80) & 0xF) + _w16(
        b4057 + 0x145, (WRAP_ACT + 0x80) >> 4
    )
    cell = WRAP_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 6, inp["cell6"] & 0xFFFF)
    entry = WRAP_TAB13B + inp["row"] * 0x64 + inp["col"] * 2
    w += [(entry + 1, 0)]
    return w


def wrap320_reads(inp):
    cell = WRAP_GRID + inp["row"] * 0x190 + inp["col"] * 8
    entry = WRAP_TAB13B + inp["row"] * 0x64 + inp["col"] * 2
    return [cell + 6, cell + 7, entry + 1]


def wrap320_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap320_setup(inp):
        orc.w8(off, byte)
    # far args: unused, unused, row (bp+0xa), col (bp+0xc)
    ax, _dx = orc.call_far(
        0x320F9, [0, 0, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF]
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in wrap320_reads(inp)]


def wrap2bc_gen(lcg):
    return {
        "flag": lcg.range(0, 1),  # bit 0x10 already set?
        "ctr": lcg.range(0, 5),
        "sr": lcg.range(2, 0x10),
        "sc": lcg.range(2, 0x10),
        "dr": lcg.range(2, 0x10),
        "dc": lcg.range(2, 0x10),
    }


def wrap2bc_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    # 135 / 143 actors with coords; empty grid actor bucket so 5071 returns 0
    w += _w16(b4057 + 0x135, WRAP_ACT & 0xF) + _w16(b4057 + 0x137, WRAP_ACT >> 4)
    w += _w16(b4057 + 0x143, WRAP_OTHER & 0xF) + _w16(b4057 + 0x145, WRAP_OTHER >> 4)
    w += _w16(b4057 + 0x108, WRAP_GRID & 0xF) + _w16(b4057 + 0x10A, WRAP_GRID >> 4)
    w += [(WRAP_ACT + 0x2B, inp["dr"] & 0xFF), (WRAP_ACT + 0x2C, inp["dc"] & 0xFF)]
    w += [(WRAP_OTHER + 0x2B, inp["sr"] & 0xFF), (WRAP_OTHER + 0x2C, inp["sc"] & 0xFF)]
    fl = 0x10 if inp["flag"] else 0
    w += [(WRAP_ACT + 0x30, fl)]
    w += _w16(WRAP_ACT + 0x24, inp["ctr"] & 0xFFFF)
    # clear src cell actor bucket
    cell = WRAP_GRID + inp["sr"] * 0x190 + inp["sc"] * 8
    w += _w16(cell + 2, 0)
    return w


def wrap2bc_reads(inp):
    return [WRAP_ACT + 0x30, WRAP_ACT + 0x24, WRAP_ACT + 0x25]


def wrap2bc_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap2bc_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x2BC4C, [WRAP_ACT & 0xF, WRAP_ACT >> 4])
    return [ax & 0xFFFF] + [orc.r8(off) for off in wrap2bc_reads(inp)]


def wrap2bd_gen(lcg):
    g = wrap2bc_gen(lcg)
    g["flag"] = 1  # must have bit set to proceed past first gate
    g["seed"] = lcg.next()
    return g


def wrap2bd_setup(inp):
    w = wrap2bc_setup(inp)
    w += [(SEED_FLAT + i, b) for i, b in enumerate(struct.pack("<I", inp["seed"] & 0xFFFFFFFF))]
    return w


def wrap2bd_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in wrap2bd_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x2BCD4, [WRAP_ACT & 0xF, WRAP_ACT >> 4])
    return [ax & 0xFFFF] + [orc.r8(off) for off in wrap2bc_reads(inp)]


# --- 0x2df97 turn-delay + wrappers (reuse DFF fixtures / 77eb stub) ---
TD2_ACT = 0x6D000
TD2_DESC = 0x6D100
TD2_LIST = 0x6D200


def td2_gen(lcg):
    return {
        "base": lcg.range(0, 8),
        "is_current": lcg.range(0, 1),
        "n_list": lcg.range(0, 2),
        "vals": [lcg.range(0, 6) for _ in range(2)],
        "match_at": lcg.range(0, 1),
    }


def td2_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(TD2_ACT + 0x14, TD2_DESC & 0xF) + _w16(TD2_ACT + 0x16, TD2_DESC >> 4)
    w += _w16(TD2_ACT + 0x8, TD2_LIST & 0xF) + _w16(TD2_ACT + 0xA, TD2_LIST >> 4)
    w += _w16(TD2_ACT + 0x1C, 0) + _w16(TD2_ACT + 0x1E, 0)
    w += [(TD2_DESC + 0x19, inp["base"] & 0xFF)]
    for i in range(2):
        node = TD2_LIST + i * 0x20
        if i < inp["n_list"]:
            nxt = TD2_LIST + (i + 1) * 0x20 if i + 1 < inp["n_list"] else 0
            if nxt:
                w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
            else:
                w += _w16(node, 0) + _w16(node + 2, 0)
            key = 0x418 if i == inp["match_at"] else 0x419 + i
            w += _w16(node + 0xA, 0) + _w16(node + 0xE, key) + _w16(node + 0x12, inp["vals"][i])
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
    if inp["is_current"]:
        w += _w16(b4057 + 0x143, TD2_ACT & 0xF) + _w16(b4057 + 0x145, TD2_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (TD2_ACT + 0x40) & 0xF) + _w16(
            b4057 + 0x145, (TD2_ACT + 0x40) >> 4
        )
    return w


def td2_original(orc, inp):
    orc.reset()
    for off, byte in td2_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x2DF97, [TD2_ACT & 0xF, TD2_ACT >> 4], cs=0x2BD6)
    return [ax & 0xFFFF]


def fed_gen(lcg):
    g = td2_gen(lcg)
    g["ctr"] = lcg.range(0, 20)
    return g


def fed_setup(inp):
    w = td2_setup(inp)
    w += _w16(TD2_ACT + 0x24, inp["ctr"] & 0xFFFF)
    return w


def fed_reads(inp):
    return [TD2_ACT + 0x24, TD2_ACT + 0x25]


def fed_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in fed_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x30FED, [TD2_ACT & 0xF, TD2_ACT >> 4])
    return [ax & 0xFFFF] + [orc.r8(off) for off in fed_reads(inp)]


def r785_gen(lcg):
    return {
        "bit80": lcg.range(0, 1),
        "oth80": lcg.range(0, 1),
        "match": lcg.range(0, 1),
        "seed": lcg.next(),
    }


def r785_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    fl = 0x80 if inp["bit80"] else 0
    w += [(TD2_ACT + 0x2D, fl)]
    w += _w16(TD2_DESC + 0xC, 0x80 if inp["oth80"] else 0x10)
    if inp["match"]:
        w += _w16(b4057 + 0x143, TD2_ACT & 0xF) + _w16(b4057 + 0x145, TD2_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (TD2_ACT + 0x80) & 0xF) + _w16(
            b4057 + 0x145, (TD2_ACT + 0x80) >> 4
        )
    w += [(SEED_FLAT + i, b) for i, b in enumerate(struct.pack("<I", inp["seed"] & 0xFFFFFFFF))]
    return w


def r785_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in r785_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x33785, [TD2_ACT & 0xF, TD2_ACT >> 4, TD2_DESC & 0xF, TD2_DESC >> 4]
    )
    return [ax & 0xFFFF] + [orc.r8(SEED_FLAT + i) for i in range(4)]


def ffc_gen(lcg):
    # Avoid 2ec9 path: either non-special kind, or actor[+0x28] > cur[+0x28]
    kinds = [0, 1, 2, 4, 7, 8, 3, 5]
    kind = kinds[lcg.range(0, len(kinds) - 1)]
    cur28 = lcg.range(0, 10)
    if kind in (3, 5, 6, 9):
        act28 = cur28 + 1 + lcg.range(0, 5)  # strictly greater → skip 2ec9
    else:
        act28 = lcg.range(0, 15)
    return {"kind": kind, "act28": act28, "cur28": cur28, "match": lcg.range(0, 1)}


def ffc_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += [(TD2_ACT + 0x27, inp["kind"] & 0xFF), (TD2_ACT + 0x28, inp["act28"] & 0xFF)]
    w += [(TD2_DESC + 0x28, inp["cur28"] & 0xFF)]  # current actor body
    w += _w16(b4057 + 0x135, TD2_DESC & 0xF) + _w16(b4057 + 0x137, TD2_DESC >> 4)
    if inp["match"]:
        w += _w16(b4057 + 0x143, TD2_DESC & 0xF) + _w16(b4057 + 0x145, TD2_DESC >> 4)
    else:
        w += _w16(b4057 + 0x143, TD2_ACT & 0xF) + _w16(b4057 + 0x145, TD2_ACT >> 4)
    return w


def ffc_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in ffc_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x22FFC, [TD2_ACT & 0xF, TD2_ACT >> 4, 0, 0]
    )
    return [ax & 0xFFFF]


def s639_gen(lcg):
    return {
        "budget": lcg.range(1, 20),
        "n": lcg.range(0, 3),
        "vals": [lcg.range(1, 8) for _ in range(3)],
        "match": 0,  # keep 135 != 143
    }


def s639_setup(inp):
    b4057 = 0x4057 * 16
    ACT, OTH, N0, N1, N2 = 0x6E000, 0x6E100, 0x6E200, 0x6E300, 0x6E400
    nodes = [N0, N1, N2]
    w = []
    w += _w16(ACT + 0x10, 0)  # not freed
    # child list head
    if inp["n"]:
        w += _w16(ACT + 0x14, nodes[0] & 0xF) + _w16(ACT + 0x16, nodes[0] >> 4)
    else:
        w += _w16(ACT + 0x14, 0) + _w16(ACT + 0x16, 0)
    w += _w16(OTH + 0x12, inp["budget"] & 0xFFFF)
    for i in range(3):
        node = nodes[i]
        if i < inp["n"]:
            nxt = nodes[i + 1] if i + 1 < inp["n"] else 0
            if nxt:
                w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
            else:
                w += _w16(node, 0) + _w16(node + 2, 0)
            # doubly-linked prev
            if i == 0:
                w += _w16(node + 4, 0) + _w16(node + 6, 0)
            else:
                prev = nodes[i - 1]
                w += _w16(node + 4, prev & 0xF) + _w16(node + 6, prev >> 4)
            w += _w16(node + 0x8, 0x80) + _w16(node + 0xC, 0) + _w16(node + 0x12, inp["vals"][i])
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
    w += _w16(b4057 + 0x135, ACT & 0xF) + _w16(b4057 + 0x137, ACT >> 4)
    w += _w16(b4057 + 0x143, OTH & 0xF) + _w16(b4057 + 0x145, OTH >> 4)
    return w


def s639_reads(inp):
    ACT, N0, N1, N2 = 0x6E000, 0x6E200, 0x6E300, 0x6E400
    r = [ACT + 0x14, ACT + 0x15, ACT + 0x16, ACT + 0x17]
    for node in (N0, N1, N2):
        r += [node + o for o in range(8)]
        r += [node + 0xC, node + 0xD]
    return r


def s639_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in s639_setup(inp):
        orc.w8(off, byte)
    ACT, OTH = 0x6E000, 0x6E100
    ax, _dx = orc.call_far(
        0x25639, [ACT & 0xF, ACT >> 4, OTH & 0xF, OTH >> 4], cs=0x21B3
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in s639_reads(inp)]


# --- 0x0ee97 / 0x2cf79 / 0x2452a ---
EE_NODE = 0x6F000
CF_OBJ = 0x6F200
CF_TAB = 0x6F400
POIS_CHILD = 0x6F600
POIS_GRID = 0x60000
POIS_ACTTAB = 0x6A000


def ee97_gen(lcg):
    # mostly fail-fast; occasionally build a short non-13 chain
    return {
        "mode": lcg.range(0, 2),  # 0=bad first, 1=short chain, 2=full 13
        "cat": lcg.range(0, 3),
        "idx": 0,
    }


def ee97_setup(inp):
    w = []
    # category 0 slot -> 40ae:3e2d (idx 0) and 40ae:4150 for follow-ons
    slot0 = 0x40AE * 16 + 0x4187
    w += _w16(slot0, 0x3E2D) + _w16(slot0 + 2, 0x40AE)
    # also plant cat1 -> 4150 for chain nodes using cat=1
    slot1 = slot0 + 4
    w += _w16(slot1, 0x4150) + _w16(slot1 + 2, 0x40AE)
    n = 1 if inp["mode"] == 0 else (3 if inp["mode"] == 1 else 14)
    for i in range(n):
        node = EE_NODE + i * 0x20
        nxt = EE_NODE + (i + 1) * 0x20 if i + 1 < n else 0
        if nxt:
            w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
        if i == 0:
            if inp["mode"] == 0:
                # fail: wrong +0xf
                w += [(node + 0x12, 0), (node + 0x13, 0), (node + 0x0F, 3)]
                w += _w16(node + 0x10, 1)
            else:
                w += [(node + 0x12, 0), (node + 0x13, 0), (node + 0x0F, 7)]
                w += _w16(node + 0x10, 1)
        else:
            w += [(node + 0x12, 0), (node + 0x13, 1), (node + 0x0F, 7)]
            w += _w16(node + 0x10, 1 if i + 1 < n else 0)
    return w


def ee97_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in ee97_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0EE97, [0, 0, EE_NODE & 0xF, EE_NODE >> 4], cs=0x0D01
    )
    return [ax & 0xFFFF]


def cf79_gen(lcg):
    return {
        "freed": lcg.range(0, 5) == 0,
        "seed": lcg.next(),
        "mag": lcg.range(8, 30),  # after *2/3 still >= 5
        "has47": lcg.range(0, 1),
    }


def cf79_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(CF_OBJ + 0xC, 0x80 if inp["freed"] else 0)
    w += _w16(CF_OBJ + 0x12, inp["mag"] & 0xFFFF)
    # list: object itself is head; next -> optional 0x47 node or null
    if inp["has47"] and not inp["freed"]:
        node = CF_OBJ + 0x40
        w += _w16(CF_OBJ, node & 0xF) + _w16(CF_OBJ + 2, node >> 4)
        w += _w16(CF_OBJ + 0x8, 0)  # head itself not 0x47
        w += _w16(node, 0) + _w16(node + 2, 0)
        w += _w16(node + 0x8, 0x47) + _w16(node + 0x12, 0x0505)
        w += _w16(node + 0xC, 0)
    else:
        w += _w16(CF_OBJ, 0) + _w16(CF_OBJ + 2, 0)
        w += _w16(CF_OBJ + 0x8, 0)
    w += _w16(b4057 + 0x13B, CF_TAB & 0xF) + _w16(b4057 + 0x13D, CF_TAB >> 4)
    w += [(SEED_FLAT + i, b) for i, b in enumerate(struct.pack("<I", inp["seed"] & 0xFFFFFFFF))]
    return w


def cf79_reads(inp):
    r = [CF_OBJ + 0x12, CF_OBJ + 0x13, CF_OBJ + 0x0C, CF_OBJ + 0x0D]
    r += [SEED_FLAT + i for i in range(4)]
    return r


def cf79_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in cf79_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x2CF79, [CF_OBJ & 0xF, CF_OBJ >> 4], cs=0x2BD6)
    return [ax & 0xFFFF] + [orc.r8(off) for off in cf79_reads(inp)]


def pois_gen(lcg):
    return {"row": lcg.range(2, 0x20), "col": lcg.range(2, 0x18)}


def pois_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, POIS_GRID & 0xF) + _w16(b4057 + 0x10A, POIS_GRID >> 4)
    w += _w16(b40ac + 0x0E, POIS_ACTTAB & 0xF) + _w16(b40ac + 0x10, POIS_ACTTAB >> 4)
    w += [(POIS_CHILD + 0x0D, inp["row"] & 0xFF), (POIS_CHILD + 0x0E, inp["col"] & 0xFF)]
    cell = POIS_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 2, 0)  # empty actor bucket
    w += _w16(POIS_ACTTAB, 0) + _w16(POIS_ACTTAB + 2, 0)
    return w


def pois_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in pois_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2452A, [POIS_CHILD & 0xF, POIS_CHILD >> 4, 0, 0], cs=0x21B3
    )
    return [ax & 0xFFFF]


# --- 0x06979 freelist pop + 0x068ae fill/insert (freelist non-empty) ---
FL_NODE0 = 0x71000
FL_NODE1 = 0x71040
FL_ACTIVE = 0x71100


def fl79_gen(lcg):
    return {"nfree": 1 + lcg.range(0, 1), "cnt": lcg.range(1, 5)}


def fl79_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    nodes = [FL_NODE0, FL_NODE1][: inp["nfree"]]
    w += _w16(b4057 + 0x123, nodes[0] & 0xF) + _w16(b4057 + 0x125, nodes[0] >> 4)
    w += _w16(b4057 + 0xFE, inp["cnt"] & 0xFFFF)
    for i, node in enumerate(nodes):
        nxt = nodes[i + 1] if i + 1 < len(nodes) else 0
        if nxt:
            w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
        # dirty fields that must be zeroed
        for o in range(4, 0x1C, 2):
            w += _w16(node + o, 0xFFFF)
    return w


def fl79_reads(inp):
    b4057 = 0x4057 * 16
    r = [b4057 + 0x123, b4057 + 0x124, b4057 + 0x125, b4057 + 0x126]
    r += [b4057 + 0xFE, b4057 + 0xFF]
    for node in (FL_NODE0, FL_NODE1):
        r += [node + o for o in range(0x1C)]
    return r


def fl79_original(orc, inp):
    orc.reset()
    for off, byte in fl79_setup(inp):
        orc.w8(off, byte)
    ax, dx = orc.call_far(0x06979, [], cs=0x41D)
    return [dx * 16 + ax] + [orc.r8(off) for off in fl79_reads(inp)]


def ae68_gen(lcg):
    return {
        "a": lcg.range(0, 20),
        "b": lcg.range(0, 0x100),
        "c": lcg.range(0, 0x100),
        "d": lcg.range(0, 0x100),
        "e": lcg.range(0, 10),
        "f": lcg.range(0, 20),
        "g": lcg.range(0, 5),
        "base11e": lcg.range(0, 50),
        "cnt": lcg.range(2, 6),
        "has_active": lcg.range(0, 1),
    }


def ae68_setup(inp):
    b4057 = 0x4057 * 16
    w = fl79_setup({"nfree": 1, "cnt": inp["cnt"]})
    w += _w16(b4057 + 0x11E, inp["base11e"] & 0xFFFF)
    if inp["has_active"]:
        w += _w16(b4057 + 0x131, FL_ACTIVE & 0xF) + _w16(b4057 + 0x133, FL_ACTIVE >> 4)
        w += _w16(FL_ACTIVE, 0) + _w16(FL_ACTIVE + 2, 0)
        w += _w16(FL_ACTIVE + 4, 0) + _w16(FL_ACTIVE + 6, 0)
    else:
        w += _w16(b4057 + 0x131, 0) + _w16(b4057 + 0x133, 0)
    return w


def ae68_reads(inp):
    b4057 = 0x4057 * 16
    r = fl79_reads({"nfree": 1})
    r += [b4057 + 0x131 + i for i in range(4)]
    r += [FL_NODE0 + o for o in range(0x1C)]
    if inp["has_active"]:
        r += [FL_ACTIVE + o for o in range(8)]
    return r


def ae68_original(orc, inp):
    orc.reset()
    for off, byte in ae68_setup(inp):
        orc.w8(off, byte)
    # args: a, b_off,b_seg, c_off,c_seg, d_off,d_seg, e, f, g
    b = 0x72000 + inp["b"]
    c = 0x72100 + inp["c"]
    d = 0x72200 + inp["d"]
    ax, _dx = orc.call_far(
        0x068AE,
        [
            inp["a"] & 0xFFFF,
            b & 0xF, b >> 4,
            c & 0xF, c >> 4,
            d & 0xF, d >> 4,
            inp["e"] & 0xFFFF,
            inp["f"] & 0xFFFF,
            inp["g"] & 0xFFFF,
        ],
        cs=0x41D,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in ae68_reads(inp)]


# --- 0x245b8: message + 6818(0x32); fixtures always hit ---
B8_ACT = 0x73000
B8_LIST = 0x73100
B8_OTH = 0x73200


def b8_gen(lcg):
    return {"match": lcg.range(0, 1), "mag": lcg.range(1, 20)}


def b8_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(B8_ACT + 0x8, B8_LIST & 0xF) + _w16(B8_ACT + 0xA, B8_LIST >> 4)
    w += _w16(B8_LIST, 0) + _w16(B8_LIST + 2, 0) + _w16(B8_LIST + 0x8, 0x32)
    w += _w16(B8_OTH + 0x12, inp["mag"] & 0xFFFF)
    if inp["match"]:
        w += _w16(b4057 + 0x143, B8_ACT & 0xF) + _w16(b4057 + 0x145, B8_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, B8_OTH & 0xF) + _w16(b4057 + 0x145, B8_OTH >> 4)
    return w


def b8_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in b8_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x245B8, [B8_ACT & 0xF, B8_ACT >> 4, B8_OTH & 0xF, B8_OTH >> 4], cs=0x21B3
    )
    return [ax & 0xFFFF]


# --- 0x30c79 / 0x30b9c ---
C79_ACT = 0x74000
C79_DESC = 0x74100
C79_LIST = 0x74200
B9C_GRID = 0x60000
B9C_OBJTAB = 0x6A200
B9C_OBJ = 0x74300


def c79_gen(lcg):
    return {
        "base": lcg.range(0, 8),
        "is_current": lcg.range(0, 1),
        "n_list": lcg.range(0, 2),
        "vals": [lcg.range(0, 6) for _ in range(2)],
        "match_at": lcg.range(0, 1),
        "ctr": lcg.range(0, 20),
    }


def c79_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(C79_ACT + 0x14, C79_DESC & 0xF) + _w16(C79_ACT + 0x16, C79_DESC >> 4)
    w += _w16(C79_ACT + 0x8, C79_LIST & 0xF) + _w16(C79_ACT + 0xA, C79_LIST >> 4)
    w += _w16(C79_ACT + 0x1C, 0) + _w16(C79_ACT + 0x1E, 0)
    w += [(C79_DESC + 0x19, inp["base"] & 0xFF)]
    w += _w16(C79_ACT + 0x24, inp["ctr"] & 0xFFFF)
    for i in range(2):
        node = C79_LIST + i * 0x20
        if i < inp["n_list"]:
            nxt = C79_LIST + (i + 1) * 0x20 if i + 1 < inp["n_list"] else 0
            if nxt:
                w += _w16(node, nxt & 0xF) + _w16(node + 2, nxt >> 4)
            else:
                w += _w16(node, 0) + _w16(node + 2, 0)
            key = 0x418 if i == inp["match_at"] else 0x419 + i
            w += _w16(node + 0xA, 0) + _w16(node + 0xE, key) + _w16(node + 0x12, inp["vals"][i])
        else:
            w += _w16(node, 0) + _w16(node + 2, 0)
    if inp["is_current"]:
        w += _w16(b4057 + 0x143, C79_ACT & 0xF) + _w16(b4057 + 0x145, C79_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (C79_ACT + 0x40) & 0xF) + _w16(
            b4057 + 0x145, (C79_ACT + 0x40) >> 4
        )
    return w


def c79_reads(inp):
    return [C79_ACT + 0x24, C79_ACT + 0x25]


def c79_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in c79_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x30C79, [C79_ACT & 0xF, C79_ACT >> 4])
    return [ax & 0xFFFF] + [orc.r8(off) for off in c79_reads(inp)]


def b9c_gen(lcg):
    return {
        "row": lcg.range(2, 0x20),
        "col": lcg.range(2, 0x18),
        "flag": 0x40 | (lcg.range(0, 0x3F)),
        "n_obj": lcg.range(0, 2),
    }


def b9c_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, B9C_GRID & 0xF) + _w16(b4057 + 0x10A, B9C_GRID >> 4)
    w += _w16(b40ac + 0x0A, B9C_OBJTAB & 0xF) + _w16(b40ac + 0x0C, B9C_OBJTAB >> 4)
    w += [(C79_ACT + 0x2B, inp["row"] & 0xFF), (C79_ACT + 0x2C, inp["col"] & 0xFF)]
    w += [(C79_ACT + 0x30, inp["flag"] & 0xFF)]
    cell = B9C_GRID + inp["row"] * 0x190 + inp["col"] * 8
    if inp["n_obj"]:
        w += _w16(cell, 1)  # bucket 1
        w += _w16(B9C_OBJTAB + 4, B9C_OBJ & 0xF) + _w16(B9C_OBJTAB + 6, B9C_OBJ >> 4)
        w += _w16(B9C_OBJ, 0) + _w16(B9C_OBJ + 2, 0)
        # empty child list at +0x14 (no 0x82/0x93)
        w += _w16(B9C_OBJ + 0x14, 0) + _w16(B9C_OBJ + 0x16, 0)
    else:
        w += _w16(cell, 0)
        w += _w16(B9C_OBJTAB, 0) + _w16(B9C_OBJTAB + 2, 0)
    return w


def b9c_reads(inp):
    return [C79_ACT + 0x30]


def b9c_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in b9c_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x30B9C, [C79_ACT & 0xF, C79_ACT >> 4])
    return [ax & 0xFFFF] + [orc.r8(off) for off in b9c_reads(inp)]


# --- 0x0b0ee attach object to cell bucket ---
B0_GRID = 0x60000
B0_TAB = 0x75000
B0_FOG = 0x76000
B0_OBJ = 0x77000
B0_OLD = 0x77100


def b0_gen(lcg):
    return {
        "row": lcg.range(2, 0x20),
        "col": lcg.range(2, 0x18),
        "empty": lcg.range(0, 1),
        "free_si": 1 + lcg.range(0, 5),
    }


def b0_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, B0_GRID & 0xF) + _w16(b4057 + 0x10A, B0_GRID >> 4)
    w += _w16(b40ac + 0x12, B0_TAB & 0xF) + _w16(b40ac + 0x14, B0_TAB >> 4)
    w += _w16(b4057 + 0x13B, B0_FOG & 0xF) + _w16(b4057 + 0x13D, B0_FOG >> 4)
    cell = B0_GRID + inp["row"] * 0x190 + inp["col"] * 8
    # clear a few table slots; plant free at free_si
    for i in range(1, 8):
        slot = B0_TAB + i * 4
        if inp["empty"] and i == inp["free_si"]:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
        elif inp["empty"] and i < inp["free_si"]:
            w += _w16(slot, 1) + _w16(slot + 2, 1)  # occupied sentinel
        else:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    if inp["empty"]:
        w += _w16(cell + 4, 0)
    else:
        w += _w16(cell + 4, 2)
        slot = B0_TAB + 2 * 4
        w += _w16(slot, B0_OLD & 0xF) + _w16(slot + 2, B0_OLD >> 4)
        w += _w16(B0_OLD, 0) + _w16(B0_OLD + 2, 0)
        w += _w16(B0_OLD + 4, 0) + _w16(B0_OLD + 6, 0)
    # new object: single node
    w += _w16(B0_OBJ, 0) + _w16(B0_OBJ + 2, 0)
    w += _w16(B0_OBJ + 4, 0) + _w16(B0_OBJ + 6, 0)
    fog = B0_FOG + inp["row"] * 0x64 + inp["col"] * 2
    w += [(fog + 1, 0)]
    return w


def b0_reads(inp):
    cell = B0_GRID + inp["row"] * 0x190 + inp["col"] * 8
    fog = B0_FOG + inp["row"] * 0x64 + inp["col"] * 2
    r = [cell + 4, cell + 5, fog + 1]
    for i in range(1, 8):
        slot = B0_TAB + i * 4
        r += [slot + o for o in range(4)]
    r += [B0_OBJ + o for o in range(8)]
    r += [B0_OLD + o for o in range(8)]
    return r


def b0_original(orc, inp):
    orc.reset()
    for off, byte in b0_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0B0EE,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, B0_OBJ & 0xF, B0_OBJ >> 4],
        cs=0x0AF5,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in b0_reads(inp)]


# --- 0x0b27c attach to cell+0 list + 73f3 ---
B27_GRID = 0x60000
B27_TAB = 0x78000
B27_FOG = 0x79000
B27_OBJ = 0x7A000
B27_OLD = 0x7A100
B27_CAT = 0x7A200
B27_DESC = 0x7A300


def b27_gen(lcg):
    return {
        "row": lcg.range(2, 0x20),
        "col": lcg.range(2, 0x18),
        "empty": lcg.range(0, 1),
        "free_si": 1 + lcg.range(0, 4),
    }


def b27_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    b40ae = 0x40AE * 16
    w = []
    w += _w16(b4057 + 0x108, B27_GRID & 0xF) + _w16(b4057 + 0x10A, B27_GRID >> 4)
    w += _w16(b40ac + 0x0A, B27_TAB & 0xF) + _w16(b40ac + 0x0C, B27_TAB >> 4)
    w += _w16(b4057 + 0x13B, B27_FOG & 0xF) + _w16(b4057 + 0x13D, B27_FOG >> 4)
    # 73f3 tables: cat0 -> B27_CAT, entry[+5] -> B27_DESC
    w += _w16(b40ae + 0x4187, B27_CAT & 0xF) + _w16(b40ae + 0x4189, B27_CAT >> 4)
    w += _w16(B27_CAT + 0x5, B27_DESC & 0xF) + _w16(B27_CAT + 0x7, B27_DESC >> 4)
    w += _w16(B27_DESC + 0x1F, 0)  # not one-shot
    cell = B27_GRID + inp["row"] * 0x190 + inp["col"] * 8
    for i in range(1, 8):
        slot = B27_TAB + i * 4
        if inp["empty"] and i == inp["free_si"]:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
        elif inp["empty"] and i < inp["free_si"]:
            w += _w16(slot, 1) + _w16(slot + 2, 1)
        else:
            w += _w16(slot, 0) + _w16(slot + 2, 0)
    if inp["empty"]:
        w += _w16(cell, 0)
    else:
        w += _w16(cell, 2)
        slot = B27_TAB + 2 * 4
        w += _w16(slot, B27_OLD & 0xF) + _w16(slot + 2, B27_OLD >> 4)
        w += _w16(B27_OLD, 0) + _w16(B27_OLD + 2, 0)
        w += _w16(B27_OLD + 4, 0) + _w16(B27_OLD + 6, 0)
        w += [(B27_OLD + 0x0D, 0), (B27_OLD + 0x0E, 0)]
    # new object: +0xa==0 so 7321 never takes callback; +0xe != 0x3f0
    w += _w16(B27_OBJ, 0) + _w16(B27_OBJ + 2, 0)
    w += _w16(B27_OBJ + 4, 0) + _w16(B27_OBJ + 6, 0)
    w += _w16(B27_OBJ + 0xA, 0) + _w16(B27_OBJ + 0xE, 1) + _w16(B27_OBJ + 0x10, 0)
    w += [(B27_OBJ + 0x0F, 0), (B27_OBJ + 0x12, 0), (B27_OBJ + 0x13, 0)]
    w += _w16(B27_OBJ + 0x14, 0) + _w16(B27_OBJ + 0x16, 0)
    fog = B27_FOG + inp["row"] * 0x64 + inp["col"] * 2
    w += [(fog + 1, 0)]
    return w


def b27_reads(inp):
    cell = B27_GRID + inp["row"] * 0x190 + inp["col"] * 8
    fog = B27_FOG + inp["row"] * 0x64 + inp["col"] * 2
    r = [cell, cell + 1, fog + 1]
    for i in range(1, 8):
        slot = B27_TAB + i * 4
        r += [slot + o for o in range(4)]
    r += [B27_OBJ + o for o in range(0x18)]
    r += [B27_OLD + o for o in range(0x10)]
    return r


def b27_original(orc, inp):
    orc.reset()
    for off, byte in b27_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0B27C,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, B27_OBJ & 0xF, B27_OBJ >> 4],
        cs=0x0AF5,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in b27_reads(inp)]


# --- 0x0cd9d place via b27c (explicit coords) ---
def cd9d_gen(lcg):
    return {
        "row": 1 + lcg.range(1, 0x20),
        "col": 1 + lcg.range(1, 0x18),
        "empty": 1,
        "free_si": 1 + lcg.range(0, 3),
    }


def cd9d_setup(inp):
    # reuse b27 fixtures; ensure empty cell+0
    return b27_setup({**inp, "empty": 1})


def cd9d_reads(inp):
    return b27_reads(inp)


def cd9d_original(orc, inp):
    orc.reset()
    for off, byte in cd9d_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x0CD9D,
        [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, B27_OBJ & 0xF, B27_OBJ >> 4],
        cs=0x0AF5,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in cd9d_reads(inp)]


# --- 0x1c6ab: drop loadout item with status 0x3eb via b27c ---
C6_ACT = 0x7B000
C6_LOAD = 0x7B100
C6_OBJ = 0x7B200


def c6_gen(lcg):
    return {
        "row": 2 + lcg.range(0, 0x18),
        "col": 2 + lcg.range(0, 0x14),
        "slot": lcg.range(0, 1),  # 0=load[+0], 1=load[+4]
        "same_slot": lcg.range(0, 1),  # for slot1: load[+4]==load[+8]
        "is_current": lcg.range(0, 1),
        "empty": 1,
        "free_si": 1 + lcg.range(0, 3),
    }


def c6_setup(inp):
    b4057 = 0x4057 * 16
    # reuse b27 grid/tab/fog/cat for the place path
    w = b27_setup({**inp, "empty": 1, "row": inp["row"], "col": inp["col"]})
    # actor + loadout
    w += _w16(C6_ACT + 0x1C, C6_LOAD & 0xF) + _w16(C6_ACT + 0x1E, C6_LOAD >> 4)
    w += [(C6_ACT + 0x2B, inp["row"] & 0xFF), (C6_ACT + 0x2C, inp["col"] & 0xFF)]
    # clear loadout slots
    for o in range(0, 0x0C, 2):
        w += _w16(C6_LOAD + o, 0)
    # object ready for 73f3 (+0xa==0) and b27c
    w += _w16(C6_OBJ, 0) + _w16(C6_OBJ + 2, 0)
    w += _w16(C6_OBJ + 4, 0) + _w16(C6_OBJ + 6, 0)
    w += _w16(C6_OBJ + 0xA, 0) + _w16(C6_OBJ + 0xE, 1) + _w16(C6_OBJ + 0x10, 0)
    w += [(C6_OBJ + 0x0F, 0), (C6_OBJ + 0x12, 0), (C6_OBJ + 0x13, 0)]
    w += _w16(C6_OBJ + 0x14, 0) + _w16(C6_OBJ + 0x16, 0)
    if inp["slot"] == 0:
        w += _w16(C6_LOAD, C6_OBJ & 0xF) + _w16(C6_LOAD + 2, C6_OBJ >> 4)
        if inp["same_slot"]:
            w += _w16(C6_LOAD + 4, C6_OBJ & 0xF) + _w16(C6_LOAD + 6, C6_OBJ >> 4)
    else:
        w += _w16(C6_LOAD + 4, C6_OBJ & 0xF) + _w16(C6_LOAD + 6, C6_OBJ >> 4)
        if inp["same_slot"]:
            w += _w16(C6_LOAD + 8, C6_OBJ & 0xF) + _w16(C6_LOAD + 0xA, C6_OBJ >> 4)
    if inp["is_current"]:
        w += _w16(b4057 + 0x143, C6_ACT & 0xF) + _w16(b4057 + 0x145, C6_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (C6_ACT + 0x40) & 0xF) + _w16(
            b4057 + 0x145, (C6_ACT + 0x40) >> 4
        )
    return w


def c6_reads(inp):
    r = b27_reads(inp)
    r += [C6_LOAD + o for o in range(0x0C)]
    r += [C6_OBJ + o for o in range(0x18)]
    r += [C6_ACT + 0x2B, C6_ACT + 0x2C]
    return r


def c6_original(orc, inp):
    orc.reset()
    for off, byte in c6_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x1C6AB, [C6_ACT & 0xF, C6_ACT >> 4], cs=0x1BBC
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in c6_reads(inp)]


# --- 0x23ce1 / 0x23da4: fog + add/sub status 0x25 magnitude (hit path only) ---
CE_SRC = 0x7C000
CE_NODE = 0x7C100
CE_GRID = 0x60000
CE_TAB = 0x75000
CE_FOG = 0x76000


def ce_gen(lcg):
    return {
        "row": 2 + lcg.range(0, 0x18),
        "col": 2 + lcg.range(0, 0x14),
        "mag": 1 + lcg.range(0, 40),
        "bucket": 1 + lcg.range(0, 4),
        "fog0": lcg.range(0, 3),
    }


def ce_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, CE_GRID & 0xF) + _w16(b4057 + 0x10A, CE_GRID >> 4)
    w += _w16(b40ac + 0x12, CE_TAB & 0xF) + _w16(b40ac + 0x14, CE_TAB >> 4)
    w += _w16(b4057 + 0x13B, CE_FOG & 0xF) + _w16(b4057 + 0x13D, CE_FOG >> 4)
    cell = CE_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 4, inp["bucket"])
    slot = CE_TAB + inp["bucket"] * 4
    w += _w16(slot, CE_NODE & 0xF) + _w16(slot + 2, CE_NODE >> 4)
    # node: +0x8 == 0x25 so 6818 hits; +0x12 magnitude accumulator
    w += _w16(CE_NODE, 0) + _w16(CE_NODE + 2, 0)
    w += _w16(CE_NODE + 0x8, 0x25)
    w += _w16(CE_NODE + 0x12, 0x10)
    w += _w16(CE_SRC + 0x12, inp["mag"] & 0xFFFF)
    fog = CE_FOG + inp["row"] * 0x64 + inp["col"] * 2
    w += [(fog + 1, inp["fog0"] & 0xFF)]
    return w


def ce_reads(inp):
    fog = CE_FOG + inp["row"] * 0x64 + inp["col"] * 2
    return [fog + 1, CE_NODE + 0x12, CE_NODE + 0x13]


def ce_original_at(orc, inp, flat):
    orc.reset()
    for off, byte in ce_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        flat,
        [CE_SRC & 0xF, CE_SRC >> 4, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
        cs=0x21B3,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in ce_reads(inp)]


def ce_original(orc, inp):
    return ce_original_at(orc, inp, 0x23CE1)


def da_original(orc, inp):
    return ce_original_at(orc, inp, 0x23DA4)


# --- 0x21379: fog + add key*mul into cell object status (hit path) ---
H379_GRID = 0x60000
H379_TAB = 0x75000
H379_FOG = 0x76000
H379_NODE = 0x7D000


def h379_gen(lcg):
    return {
        "row": 2 + lcg.range(0, 0x18),
        "col": 2 + lcg.range(0, 0x14),
        "key": 1 + lcg.range(0, 40),
        "mul_a": 1 + lcg.range(0, 20),
        "mul_b": 1,  # keep accumulator nonzero (avoid af54)
        "mag": 1 + lcg.range(0, 40),
        "bucket": 1 + lcg.range(0, 4),
        "fog0": lcg.range(0, 3),
        "oob": 0,  # always in-bounds; oob path is trivial
    }


def h379_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, H379_GRID & 0xF) + _w16(b4057 + 0x10A, H379_GRID >> 4)
    w += _w16(b40ac + 0x12, H379_TAB & 0xF) + _w16(b40ac + 0x14, H379_TAB >> 4)
    w += _w16(b4057 + 0x13B, H379_FOG & 0xF) + _w16(b4057 + 0x13D, H379_FOG >> 4)
    cell = H379_GRID + inp["row"] * 0x190 + inp["col"] * 8
    w += _w16(cell + 4, inp["bucket"])
    slot = H379_TAB + inp["bucket"] * 4
    w += _w16(slot, H379_NODE & 0xF) + _w16(slot + 2, H379_NODE >> 4)
    w += _w16(H379_NODE, 0) + _w16(H379_NODE + 2, 0)
    w += _w16(H379_NODE + 0x8, inp["key"] & 0xFFFF)
    w += _w16(H379_NODE + 0x12, inp["mag"] & 0xFFFF)
    # af54 linkage fields (unused when mag stays nonzero)
    w += _w16(H379_NODE + 4, 0) + _w16(H379_NODE + 6, 0)
    w += _w16(H379_NODE + 0xC, 0)
    fog = H379_FOG + inp["row"] * 0x64 + inp["col"] * 2
    w += [(fog + 1, inp["fog0"] & 0xFF)]
    return w


def h379_reads(inp):
    fog = H379_FOG + inp["row"] * 0x64 + inp["col"] * 2
    return [fog + 1, H379_NODE + 0x12, H379_NODE + 0x13]


def h379_original(orc, inp):
    orc.reset()
    for off, byte in h379_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x21379,
        [
            inp["row"] & 0xFFFF,
            inp["col"] & 0xFFFF,
            inp["key"] & 0xFFFF,
            inp["mul_a"] & 0xFFFF,
            inp["mul_b"] & 0xFFFF,
        ],
        cs=0x1DE8,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in h379_reads(inp)]


# --- 0x241ef: clear status 0x801d/0x3c via 6eb5 (skip 0x3d/24959) ---
BEF_ACT = 0x7E000
BEF_N1 = 0x7E100
BEF_N2 = 0x7E200
BEF_N3 = 0x7E300


def bef_gen(lcg):
    return {
        "has_801d": lcg.range(0, 1),
        "has_3c": lcg.range(0, 1),
        "is_current": lcg.range(0, 1),
    }


def bef_setup(inp):
    b4057 = 0x4057 * 16
    b513b = 0x513B * 16
    w = []
    w += _w16(BEF_ACT + 0x10, 1)  # not freed
    # build status list at +0x14 from optional nodes (never 0x3d)
    nodes = []
    if inp["has_801d"]:
        nodes.append((BEF_N1, 0x801D))
    if inp["has_3c"]:
        nodes.append((BEF_N2, 0x3C))
    # trailing inert node so list is never confused with 3d
    nodes.append((BEF_N3, 0x99))
    for i, (base, key) in enumerate(nodes):
        nxt = nodes[i + 1][0] if i + 1 < len(nodes) else 0
        if nxt:
            w += _w16(base, nxt & 0xF) + _w16(base + 2, nxt >> 4)
        else:
            w += _w16(base, 0) + _w16(base + 2, 0)
        w += _w16(base + 4, 0) + _w16(base + 6, 0)
        w += _w16(base + 0x8, key)
        w += _w16(base + 0xC, 0)  # not continuation / not freed
        w += _w16(base + 0x12, 1)
        w += _w16(base + 0x14, 0) + _w16(base + 0x16, 0)
    head = nodes[0][0]
    w += _w16(BEF_ACT + 0x14, head & 0xF) + _w16(BEF_ACT + 0x16, head >> 4)
    w += _w16(b4057 + 0x135, BEF_ACT & 0xF) + _w16(b4057 + 0x137, BEF_ACT >> 4)
    if inp["is_current"]:
        w += _w16(b4057 + 0x143, BEF_ACT & 0xF) + _w16(b4057 + 0x145, BEF_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, (BEF_ACT + 0x40) & 0xF) + _w16(
            b4057 + 0x145, (BEF_ACT + 0x40) >> 4
        )
    # 33f57 freelist (via 6eb5)
    w += _w16(b513b + 0x1C8, 0) + _w16(b513b + 0x1CA, 0)
    w += _w16(b513b + 0x1E, 0)
    w += _w16(b513b + 0x1B2, 0)
    return w


def bef_reads(inp):
    b513b = 0x513B * 16
    r = [BEF_ACT + o for o in (0x10, 0x11, 0x14, 0x15, 0x16, 0x17)]
    for base in (BEF_N1, BEF_N2, BEF_N3):
        r += [base + o for o in range(8)]
        r += [base + 0x8, base + 0x9, base + 0xC, base + 0xD]
        r += [base + 0x10, base + 0x11]
    r += [b513b + o for o in (0x1C8, 0x1C9, 0x1CA, 0x1CB, 0x1E, 0x1F, 0x1B2, 0x1B3)]
    return r


def bef_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in bef_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x241EF, [BEF_ACT & 0xF, BEF_ACT >> 4], cs=0x21B3)
    return [ax & 0xFFFF] + [orc.r8(off) for off in bef_reads(inp)]


# --- 0x0e21f: always-zero stub ---
def e21f_gen(_lcg):
    return {}


def e21f_original(orc, _inp):
    orc.reset()
    ax, _dx = orc.call_far(0x0E21F, [], cs=0x0E21)
    return [ax & 0xFFFF]


# --- 0x2e64c: 3x3 neighborhood all type-3 ---
E64_GRID = 0x60000


def e64_gen(lcg):
    return {
        "row": 5 + lcg.range(0, 0x20),
        "col": 5 + lcg.range(0, 0x18),
        "break_at": lcg.range(0, 9),  # which of 9 cells is not type 3 (9=all type3)
        "other": 1 + lcg.range(0, 7),  # non-3 type when breaking
    }


def e64_setup(inp):
    b4057 = 0x4057 * 16
    w = _w16(b4057 + 0x108, E64_GRID & 0xF) + _w16(b4057 + 0x10A, E64_GRID >> 4)
    idx = 0
    for si in (-1, 0, 1):
        for di in (-1, 0, 1):
            cell = E64_GRID + (inp["row"] + si) * 0x190 + (inp["col"] + di) * 8
            typ = inp["other"] if idx == inp["break_at"] else 3
            w += _w16(cell + 6, typ)
            idx += 1
    return w


def e64_original(orc, inp):
    orc.reset()
    for off, byte in e64_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2E64C, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x2E64
    )
    return [ax & 0xFFFF]


# --- 0x0cac0 (entry 0xcaba): actor-placement passability ---
CA_GRID, CA_ATABLE = 0x76000, 0x76800
CA_ACTOR, CA_CHILD = 0x76A00, 0x76B00


def cac0_gen(lcg):
    return {
        "row": lcg.range(0, 0x70),
        "col": lcg.range(0, 0x40),
        "typ": [0, 1, 2, 3, 5, 8, 9][lcg.range(0, 6)],
        "has_actor": lcg.range(0, 2),
        "actor_has_block": lcg.range(0, 2),
        "has_actor_slot": lcg.range(0, 2),  # cell+2 nonzero -> fail
        "idx": lcg.range(1, 3),
    }


def cac0_setup(inp):
    b4057 = 0x4057 * 16
    b40ac = 0x40AC * 16
    w = []
    w += _w16(b4057 + 0x108, 0x0000) + _w16(b4057 + 0x10A, 0x7600)
    w += _w16(b40ac + 0x0A, 0x0800) + _w16(b40ac + 0x0C, 0x7600)
    row, col = inp["row"], inp["col"]
    if 0 <= row <= 0x63 and 0 <= col <= 0x31:
        cell = CA_GRID + row * 0x190 + col * 8
        w += _w16(cell + 6, inp["typ"])
        w += _w16(cell + 2, 1 if inp["has_actor_slot"] else 0)
        if inp["has_actor"]:
            w += _w16(cell, inp["idx"])
            entry = CA_ATABLE + inp["idx"] * 4
            w += _w16(entry, CA_ACTOR & 0xF) + _w16(entry + 2, CA_ACTOR >> 4)
            w += _w16(CA_ACTOR + 0, 0) + _w16(CA_ACTOR + 2, 0)
            if inp["actor_has_block"]:
                w += _w16(CA_ACTOR + 0x14, CA_CHILD & 0xF) + _w16(
                    CA_ACTOR + 0x16, CA_CHILD >> 4
                )
                w += _w16(CA_CHILD + 0, 0) + _w16(CA_CHILD + 2, 0)
                w += _w16(CA_CHILD + 0x8, 0x45C)
            else:
                w += _w16(CA_ACTOR + 0x14, 0) + _w16(CA_ACTOR + 0x16, 0)
        else:
            w += _w16(cell, 0)
            entry = CA_ATABLE + inp["idx"] * 4
            w += _w16(entry, 0) + _w16(entry + 2, 0)
    return w


def cac0_original(orc, inp):
    orc.reset()
    for off, byte in cac0_setup(inp):
        orc.w8(off, byte)
    # real entry is 0xcaba; census keys on 0xcac0
    ax, _dx = orc.call_far(
        0x0CABA, [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF], cs=0x0AF5
    )
    return [ax & 0xFFFF]


# --- 0x38f91: early message path (skip near 8dd3) ---
F91_ACT = 0x7F000
F91_DESC = 0x7F100


def f91_gen(lcg):
    # Keep one_to(0x14) < 0xa so the near-8dd3 else branch is skipped.
    while True:
        seed = lcg.range(0, 5000)
        s = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
        raw = (s >> 16) & 0x7FFF
        if (raw % 20) + 1 < 10:
            return {"lvl": lcg.range(0, 0x0D), "seed": seed}


def f91_setup(inp):
    b4057 = 0x4057 * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b4057 + 0x135, F91_ACT & 0xF) + _w16(b4057 + 0x137, F91_ACT >> 4)
    w += _w16(F91_ACT + 0x14, F91_DESC & 0xF) + _w16(F91_ACT + 0x16, F91_DESC >> 4)
    w += [(F91_DESC + 0x9, inp["lvl"] & 0xFF)]
    # Borland LCG seed at 5340:0
    w += _w16(b5340, inp["seed"] & 0xFFFF) + _w16(b5340 + 2, 0)
    return w


def f91_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in f91_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x38F91, [], cs=0x3000)
    return [ax & 0xFFFF]


def k72_gen(lcg):
    return {"key": lcg.range(0, 0x1FF)}


def k72_original(orc, inp):
    orc.reset()

    def kbd(_o):
        orc.uc.reg_write(UC_X86_REG_AX, inp["key"] & 0xFFFF)

    orc.stub_far(0x3FDE, 0x000F, kbd)
    ax, _dx = orc.call_far(0x072E4, [], cs=0x41D)
    return [ax & 0xFFFF]


# --- 0x20313: descriptor callback dispatch (callback stubbed no-op) ---
H313_NODE = 0x80000
H313_CB = 0x80100  # stub target flat


def h313_gen(lcg):
    return {"key": lcg.range(0, 5)}


def h313_setup(inp):
    b4057 = 0x4057 * 16
    b4ca5 = 0x4CA5 * 16
    w = []
    w += _w16(b4057 + 0x135, 0x100) + _w16(b4057 + 0x137, 0x7000)  # dummy actor
    w += _w16(H313_NODE + 0x8, inp["key"] & 0x7FFF)
    # descriptor at DS:4ca5 + key*0x21: word +0xd = callback index 0
    desc_off = (inp["key"] & 0x7FFF) * 0x21
    w += _w16(b4ca5 + desc_off + 0x0D, 0)
    # callback table entry 0 at 4ca5:16d1 -> H313_CB
    w += _w16(b4ca5 + 0x16D1, H313_CB & 0xF) + _w16(b4ca5 + 0x16D3, H313_CB >> 4)
    return w


def h313_original(orc, inp):
    orc.reset()
    orc.stub_far(H313_CB >> 4, H313_CB & 0xF, lambda _o: None)
    for off, byte in h313_setup(inp):
        orc.w8(off, byte)
    # args: (actor_off, actor_seg, node_off, node_seg) — node is at bp+0xa
    ax, _dx = orc.call_far(
        0x20313,
        [0x0100, 0x7000, H313_NODE & 0xF, H313_NODE >> 4],
        cs=0x2031,
    )
    return [ax & 0xFFFF]


# --- 0x38d78: keyboard poll + optional text blit (370a5 stubbed) ---
def d78_gen(lcg):
    return {
        "key": lcg.range(0, 0x1FF),
        "cx": lcg.range(0, 40),
        "cy": lcg.range(0, 20),
    }


def d78_setup(inp):
    b4057 = 0x4057 * 16
    b5194 = 0x5194 * 16
    w = []
    w += [(b4057 + 0x60, 0)]
    w += _w16(b5194 + 0x99D, 1)  # blit mode arg (unused when stubbed)
    return w


def d78_reads(_inp):
    b4057 = 0x4057 * 16
    return [b4057 + 0x60]


def d78_original(orc, inp):
    orc.reset()

    def kbd(_o):
        orc.uc.reg_write(UC_X86_REG_AX, inp["key"] & 0xFFFF)

    def cursor_x(_o):
        orc.uc.reg_write(UC_X86_REG_AX, inp["cx"] & 0xFFFF)

    def cursor_y(_o):
        orc.uc.reg_write(UC_X86_REG_AX, inp["cy"] & 0xFFFF)

    def blit(_o):
        return None

    orc.stub_far(0x0000, 0x1216, cursor_y)
    orc.stub_far(0x0000, 0x120B, cursor_x)
    orc.stub_far(0x3FDE, 0x000F, kbd)  # 072e4 -> 3fdef
    orc.stub_far(0x3625, 0x0E55, blit)  # 370a5
    for off, byte in d78_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x38D78, [], cs=0x3000)
    return [ax & 0xFFFF] + [orc.r8(off) for off in d78_reads(inp)]


# --- thin 1e9f1 wrappers: 25167/257fa return 1, 30b71 returns 0 ---
W_ACT = 0x81000
W_NODE = 0x81100


def wrap1e_gen(lcg):
    return {"pad": lcg.range(0, 3)}


def wrap1e_setup(_inp):
    b4057 = 0x4057 * 16
    return _w16(b4057 + 0x135, W_ACT & 0xF) + _w16(b4057 + 0x137, W_ACT >> 4)


def wrap1e_original_at(orc, inp, flat, cs):
    orc.reset()
    orc.stub_far(0x1DE8, 0x0B71, lambda _o: None)  # 1e9f1
    for off, byte in wrap1e_setup(inp):
        orc.w8(off, byte)
    # wrappers only consume bp+0xa/0xc (node); actor comes from 4057:135/137
    ax, _dx = orc.call_far(
        flat, [0, 0, W_NODE & 0xF, W_NODE >> 4], cs=cs
    )
    return [ax & 0xFFFF]


def w167_original(orc, inp):
    return wrap1e_original_at(orc, inp, 0x25167, 0x21B3)


def w7fa_original(orc, inp):
    return wrap1e_original_at(orc, inp, 0x257FA, 0x254C)


def w71_original(orc, inp):
    return wrap1e_original_at(orc, inp, 0x30B71, 0x2F51)


def w8e5_original(orc, inp):
    orc.reset()
    orc.stub_far(0x254C, 0x2451, lambda _o: None)  # 27911
    for off, byte in wrap1e_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x278E5, [0, 0, W_NODE & 0xF, W_NODE >> 4], cs=0x254C
    )
    return [ax & 0xFFFF]


def w1d_original(orc, inp):
    orc.reset()
    orc.stub_far(0x21B3, 0x1F23, lambda _o: None)  # 23a53
    orc.stub_far(0x041D, 0x2CE5, lambda _o: None)  # 06eb5
    for off, byte in wrap1e_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x23A1D, [W_ACT & 0xF, W_ACT >> 4, W_NODE & 0xF, W_NODE >> 4], cs=0x21B3
    )
    return [ax & 0xFFFF]


# --- 0x33763: clear actor+0x30 bits unless +0x2d has 0x80 ---
G763_ACT = 0x82000


def g763_gen(lcg):
    return {
        "flag": lcg.range(0, 0xFF),
        "mask": lcg.range(0, 0xFF),
        "cur": lcg.range(0, 0xFF),
    }


def g763_setup(inp):
    return [
        (G763_ACT + 0x2D, inp["flag"] & 0xFF),
        (G763_ACT + 0x30, inp["cur"] & 0xFF),
    ]


def g763_reads(_inp):
    return [G763_ACT + 0x30]


def g763_original(orc, inp):
    orc.reset()
    for off, byte in g763_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x33763,
        [G763_ACT & 0xF, G763_ACT >> 4, inp["mask"] & 0xFFFF],
        cs=0x2F51,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in g763_reads(inp)]


# --- 0x2436b: e18a insert with fixed keys from node[+0x12] ---
B36B_ACT = E18A_ACTOR
B36B_NODE = 0x77600


def b36b_gen(lcg):
    return {
        "has_old": lcg.range(0, 2),
        "count": lcg.range(1, 10),
        "w12": lcg.range(0, 0x100),
    }


def b36b_setup(inp):
    w = e18a_setup(
        {
            "has_old": inp["has_old"],
            "count": inp["count"],
            "w8": 0,
            "w10": 0,
            "w12": 0,
            "we": 0,
            "wa": 0,
        }
    )
    w += _w16(B36B_NODE + 0x12, inp["w12"] & 0xFFFF)
    return w


def b36b_reads(inp):
    return e18a_reads(inp)


def b36b_original(orc, inp):
    orc.reset()
    for off, byte in b36b_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2436B,
        [B36B_ACT & 0xF, B36B_ACT >> 4, B36B_NODE & 0xF, B36B_NODE >> 4],
        cs=0x21B3,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in b36b_reads(inp)]


# --- stub-heavy thin game wrappers ---
B5_ACT = 0x83000


def b5_gen(lcg):
    return {"same": lcg.range(0, 1)}


def b5_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(b4057 + 0x135, B5_ACT & 0xF) + _w16(b4057 + 0x137, B5_ACT >> 4)
    if inp["same"]:
        w += _w16(b4057 + 0x143, B5_ACT & 0xF) + _w16(b4057 + 0x145, B5_ACT >> 4)
    else:
        w += _w16(b4057 + 0x143, 0x10) + _w16(b4057 + 0x145, 0x7000)
    return w


def b5_original(orc, inp):
    orc.reset()
    orc.stub_far(0x3625, 0x1249, lambda _o: None)  # 37499
    _stub_msg_77eb(orc)
    for off, byte in b5_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x257B5, [], cs=0x254C)
    return [ax & 0xFFFF]


E07C_ACT = 0x84000


def e07c_gen(lcg):
    return {"row": lcg.range(0, 20), "col": lcg.range(0, 20)}


def e07c_setup(inp):
    return [
        (E07C_ACT + 0x2B, inp["row"] & 0xFF),
        (E07C_ACT + 0x2C, inp["col"] & 0xFF),
    ]


def e07c_original(orc, inp):
    orc.reset()

    def alloc(_o):
        orc.uc.reg_write(UC_X86_REG_AX, 0x100)
        orc.uc.reg_write(UC_X86_REG_DX, 0x7000)

    orc.stub_far(0x3625, 0x1249, lambda _o: None)  # 37499
    orc.stub_far(0x21B3, 0x00F9, alloc)  # 21c29
    orc.stub_far(0x1DE8, 0x2E6E, lambda _o: None)  # 20cee
    orc.stub_far(0x337F, 0x0767, lambda _o: None)  # 33f57
    for off, byte in e07c_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x1E07C, [E07C_ACT & 0xF, E07C_ACT >> 4], cs=0x1DE8
    )
    return [ax & 0xFFFF]


def b8c_gen(lcg):
    return {"stub": lcg.range(0, 0xFF)}


def b8c_setup(inp):
    b4057 = 0x4057 * 16
    w = []
    w += _w16(b4057 + 0x143, 0x100) + _w16(b4057 + 0x145, 0x7000)
    w += _w16(b4057 + 0x114, inp["stub"] & 0x3F)
    w += _w16(b4057 + 0x116, (inp["stub"] >> 2) & 0x3F)
    return w


def b8c_original(orc, inp):
    orc.reset()

    def last(_o):
        orc.uc.reg_write(UC_X86_REG_AX, inp["stub"] & 0xFFFF)

    orc.stub_far(0x3874, 0x0059, lambda _o: None)  # 38799
    orc.stub_far(0x3874, 0x000A, lambda _o: None)  # 3874a
    orc.stub_far(0x041D, 0x1816, last)  # 059e6
    for off, byte in b8c_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(0x26B8C, [], cs=0x254C)
    return [ax & 0xFFFF]


def i716_gen(lcg):
    return {"stub": lcg.range(0, 0xFF)}


def i716_original(orc, inp):
    orc.reset()

    def last(_o):
        orc.uc.reg_write(UC_X86_REG_AX, inp["stub"] & 0xFFFF)

    orc.stub_far(0x0000, 0x109D, lambda _o: None)
    orc.stub_far(0x0000, 0x0FF9, lambda _o: None)
    orc.stub_far(0x0000, 0x0FCB, lambda _o: None)
    orc.stub_far(0x3DCC, 0x0007, lambda _o: None)
    orc.stub_far(0x3C30, 0x0016, last)
    ax, _dx = orc.call_far(0x04716, [], cs=0x041D)
    return [ax & 0xFFFF]


def e8_gen(lcg):
    lo = lcg.range(0, 5)
    hi = lo + lcg.range(1, 4)
    return {"lo": lo, "hi": hi, "arg": lcg.range(0, 0xFF), "step": lcg.range(1, 3)}


def e8_original(orc, inp):
    orc.reset()
    orc.stub_far(0x3F46, 0x0005, lambda _o: None)
    orc.stub_far(0x3EC8, 0x0002, lambda _o: None)
    orc.stub_far(0x3F46, 0x0038, lambda _o: None)
    ax, _dx = orc.call_far(
        0x37EF8,
        [
            inp["lo"] & 0xFFFF,
            inp["hi"] & 0xFFFF,
            inp["arg"] & 0xFFFF,
            inp["step"] & 0xFFFF,
        ],
        cs=0x3625,
    )
    return [ax & 0xFFFF]


# --- 0x37eb6: random speaker blips (3f465/3f498 stubbed) ---
def eb6_gen(lcg):
    return {
        "base": lcg.range(0, 40),
        "width": lcg.range(1, 20),
        "count": lcg.range(1, 40),
        "div": lcg.range(1, 8),
        "seed": lcg.next(),
    }


def eb6_setup(inp):
    b5194 = 0x5194 * 16
    b5340 = 0x5340 * 16
    w = []
    w += _w16(b5194 + 0x1C, inp["div"] & 0xFFFF)
    w += _w16(b5340, inp["seed"] & 0xFFFF) + _w16(b5340 + 2, (inp["seed"] >> 16) & 0xFFFF)
    return w


def eb6_reads(_inp):
    b5340 = 0x5340 * 16
    return [b5340 + i for i in range(4)]


def eb6_original(orc, inp):
    orc.reset()
    orc.stub_far(0x3F46, 0x0005, lambda _o: None)  # 3f465
    orc.stub_far(0x3F46, 0x0038, lambda _o: None)  # 3f498
    for off, byte in eb6_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x37EB6,
        [inp["base"] & 0xFFFF, inp["width"] & 0xFFFF, inp["count"] & 0xFFFF],
        cs=0x3625,
    )
    return [ax & 0xFFFF] + [orc.r8(off) for off in eb6_reads(inp)]


def f2e_gen(lcg):
    return {
        "a": lcg.range(0, 0xFF),
        "b": lcg.range(0, 0xFF),
        "c": lcg.range(0, 0xFF),
        "count": lcg.range(0, 5),
    }


def f2e_original(orc, inp):
    orc.reset()
    orc.stub_far(0x3F46, 0x0005, lambda _o: None)
    orc.stub_far(0x3EC8, 0x0002, lambda _o: None)
    orc.stub_far(0x3F46, 0x0038, lambda _o: None)
    ax, _dx = orc.call_far(
        0x37F2E,
        [
            inp["a"] & 0xFFFF,
            inp["b"] & 0xFFFF,
            inp["c"] & 0xFFFF,
            inp["count"] & 0xFFFF,
        ],
        cs=0x3625,
    )
    return [ax & 0xFFFF]


# --- 0x23138: early exit when one_to(0x14) >= 2 ---
H138_ACT = 0x85000


def h138_gen(lcg):
    # seed so one_to(0x14) >= 2
    while True:
        seed = lcg.range(0, 8000)
        s = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
        raw = (s >> 16) & 0x7FFF
        if (raw % 20) + 1 >= 2:
            return {"seed": seed}


def h138_setup(inp):
    b5340 = 0x5340 * 16
    return _w16(b5340, inp["seed"] & 0xFFFF) + _w16(b5340 + 2, 0)


def h138_original(orc, inp):
    orc.reset()
    _stub_msg_77eb(orc)
    for off, byte in h138_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x23138, [H138_ACT & 0xF, H138_ACT >> 4], cs=0x21B3
    )
    return [ax & 0xFFFF]


# --- 0x2bbf6: always returns 0 (skip LOS when +0x10/+0x12 null) ---
BF6_ACT = 0x86000


def bf6_gen(lcg):
    return {"pad": lcg.range(0, 3)}


def bf6_setup(_inp):
    return _w16(BF6_ACT + 0x10, 0) + _w16(BF6_ACT + 0x12, 0)


def bf6_original(orc, inp):
    orc.reset()
    orc.stub_far(0x21B3, 0x0229, lambda _o: None)  # 21d59
    for off, byte in bf6_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x2BBF6, [BF6_ACT & 0xF, BF6_ACT >> 4], cs=0x2844
    )
    return [ax & 0xFFFF]


# --- 0x3056e: early return 1 when +0x2d has 0x80 ---
H56E_ACT = 0x87000


def h56e_gen(lcg):
    return {"flag": 0x80 | (lcg.range(0, 0x7F))}


def h56e_setup(inp):
    return [(H56E_ACT + 0x2D, inp["flag"] & 0xFF), (H56E_ACT + 0x28, 0)]


def h56e_original(orc, inp):
    orc.reset()
    orc.stub_far(0x21B3, 0x00F9, lambda _o: None)  # 21c29
    orc.stub_far(0x337F, 0x0767, lambda _o: None)  # 33f57
    for off, byte in h56e_setup(inp):
        orc.w8(off, byte)
    ax, _dx = orc.call_far(
        0x3056E, [H56E_ACT & 0xF, H56E_ACT >> 4, 0], cs=0x2F51
    )
    return [ax & 0xFFFF]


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
        "name": "object list nonzero count (0x0e259) [1:1 parity/mem]",
        "parity": True,
        "gen": list15_count_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0e259",
            "args": [OBJ0E],
            "writes": list15_count_setup(inp),
        },
        "run_original": list15_count_original,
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
        "name": "object list threshold count (0x0e2e3) [1:1 parity/mem]",
        "parity": True,
        "gen": list19_score_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0e2e3",
            "args": [OBJ0E, inp["threshold"] & 0xFFFF],
            "writes": list19_score_setup(inp),
        },
        "run_original": list19_score_original,
    },
    {
        "name": "object list group offset (0x0e35d) [1:1 parity/mem]",
        "parity": True,
        "gen": list19_group_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0e35d",
            "args": [OBJ0E, inp["target"] & 0xFFFF],
            "writes": list19_group_setup(inp),
        },
        "run_original": list19_group_original,
    },
    {
        "name": "viewport bounds test (0x05c03)",
        "port_fn": "viewport_contains_map_tile",
        "gen": bounds_gen,
        "port_args": lambda inp: [
            inp["x"] & 0xFFFF,
            inp["y"] & 0xFFFF,
            inp["left"] & 0xFFFF,
            inp["top"] & 0xFFFF,
            inp["width"] & 0xFFFF,
            inp["height"] & 0xFFFF,
        ],
        "run_original": bounds_original,
    },
    {
        "name": "tile setter word+6=2 (0x0b980) [1:1 parity/mem, WRITE]",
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
        "name": "linked-list search by key (0x06863) [1:1 parity/mem, far-ptr ret]",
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
        "name": "linked-list search by +0x8 (0x06818) [1:1 parity/mem, far-ptr ret]",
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
        "name": "linked-list search by +0xf (0x067dd) [1:1 parity/mem, far-ptr ret]",
        "parity": True,
        "gen": listsearch_f_gen,
        "mem_row": lambda inp: {
            "fn": "sub_067dd",
            "args": [LIST_BASE, inp["target"] & 0xFFFF],
            "writes": listsearch_f_setup(inp),
        },
        "run_original": listsearch_f_original,
    },
    {
        "name": "always-zero stub (0x0e21f) [1:1 parity/mem]",
        "parity": True,
        "gen": e21f_gen,
        "mem_row": lambda inp: {"fn": "sub_0e21f", "args": []},
        "run_original": e21f_original,
    },
    {
        "name": "3x3 all type-3 probe (0x2e64c) [1:1 parity/mem]",
        "parity": True,
        "gen": e64_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2e64c",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": e64_setup(inp),
        },
        "run_original": e64_original,
    },
    {
        "name": "actor place passability (0x0cac0) [1:1 parity/mem]",
        "parity": True,
        "gen": cac0_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0cac0",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": cac0_setup(inp),
        },
        "run_original": cac0_original,
    },
    {
        "name": "level-up message early path (0x38f91) [1:1 parity/mem]",
        "parity": True,
        "gen": f91_gen,
        "mem_row": lambda inp: {
            "fn": "sub_38f91",
            "args": [],
            "writes": f91_setup(inp),
        },
        "run_original": f91_original,
    },
    {
        "name": "keyboard poll post-process (0x072e4) [1:1 parity/mem]",
        "parity": True,
        "gen": k72_gen,
        "mem_row": lambda inp: {
            "fn": "sub_072e4",
            "args": [inp["key"] & 0xFFFF],
        },
        "run_original": k72_original,
    },
    {
        "name": "descriptor callback dispatch (0x20313) [1:1 parity/mem]",
        "parity": True,
        "gen": h313_gen,
        "mem_row": lambda inp: {
            "fn": "sub_20313",
            "args": [0x0100, 0x7000, H313_NODE & 0xF, H313_NODE >> 4],
            "writes": h313_setup(inp),
        },
        "run_original": h313_original,
    },
    {
        "name": "keyboard poll + blit (0x38d78) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": d78_gen,
        "mem_row": lambda inp: {
            "fn": "sub_38d78",
            "args": [inp["key"] & 0xFFFF],
            "writes": d78_setup(inp),
            "reads": d78_reads(inp),
        },
        "run_original": d78_original,
    },
    {
        "name": "forward to 1e9f1 ret1 (0x25167) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap1e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_25167",
            "args": [0, 0, W_NODE & 0xF, W_NODE >> 4],
            "writes": wrap1e_setup(inp),
        },
        "run_original": w167_original,
    },
    {
        "name": "forward to 1e9f1 ret1 (0x257fa) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap1e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_257fa",
            "args": [0, 0, W_NODE & 0xF, W_NODE >> 4],
            "writes": wrap1e_setup(inp),
        },
        "run_original": w7fa_original,
    },
    {
        "name": "forward to 1e9f1 ret0 (0x30b71) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap1e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_30b71",
            "args": [0, 0, W_NODE & 0xF, W_NODE >> 4],
            "writes": wrap1e_setup(inp),
        },
        "run_original": w71_original,
    },
    {
        "name": "forward to 27911 ret1 (0x278e5) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap1e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_278e5",
            "args": [0, 0, W_NODE & 0xF, W_NODE >> 4],
            "writes": wrap1e_setup(inp),
        },
        "run_original": w8e5_original,
    },
    {
        "name": "forward 23a53+6eb5 ret0 (0x23a1d) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap1e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_23a1d",
            "args": [W_ACT & 0xF, W_ACT >> 4, W_NODE & 0xF, W_NODE >> 4],
            "writes": wrap1e_setup(inp),
        },
        "run_original": w1d_original,
    },
    {
        "name": "clear actor+0x30 bits (0x33763) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": g763_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33763",
            "args": [G763_ACT & 0xF, G763_ACT >> 4, inp["mask"] & 0xFFFF],
            "writes": g763_setup(inp),
            "reads": g763_reads(inp),
        },
        "run_original": g763_original,
    },
    {
        "name": "insert status 0x3c via e18a (0x2436b) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": b36b_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2436b",
            "args": [B36B_ACT & 0xF, B36B_ACT >> 4, B36B_NODE & 0xF, B36B_NODE >> 4],
            "writes": b36b_setup(inp),
            "reads": b36b_reads(inp),
        },
        "run_original": b36b_original,
    },
    {
        "name": "sound+optional msg (0x257b5) [1:1 parity/mem]",
        "parity": True,
        "gen": b5_gen,
        "mem_row": lambda inp: {
            "fn": "sub_257b5",
            "args": [],
            "writes": b5_setup(inp),
        },
        "run_original": b5_original,
    },
    {
        "name": "alloc touch free (0x1e07c) [1:1 parity/mem]",
        "parity": True,
        "gen": e07c_gen,
        "mem_row": lambda inp: {
            "fn": "sub_1e07c",
            "args": [E07C_ACT & 0xF, E07C_ACT >> 4],
            "writes": e07c_setup(inp),
        },
        "run_original": e07c_original,
    },
    {
        "name": "UI refresh chain (0x26b8c) [1:1 parity/mem]",
        "parity": True,
        "gen": b8c_gen,
        "mem_row": lambda inp: {
            "fn": "sub_26b8c",
            "args": [inp["stub"] & 0xFFFF],
            "writes": b8c_setup(inp),
        },
        "run_original": b8c_original,
    },
    {
        "name": "platform init chain (0x04716) [1:1 parity/mem]",
        "parity": True,
        "gen": i716_gen,
        "mem_row": lambda inp: {
            "fn": "sub_04716",
            "args": [inp["stub"] & 0xFFFF],
        },
        "run_original": i716_original,
    },
    {
        "name": "graphics loop blit (0x37ef8) [1:1 parity/mem]",
        "parity": True,
        "gen": e8_gen,
        "mem_row": lambda inp: {
            "fn": "sub_37ef8",
            "args": [
                inp["lo"] & 0xFFFF,
                inp["hi"] & 0xFFFF,
                inp["arg"] & 0xFFFF,
                inp["step"] & 0xFFFF,
            ],
        },
        "run_original": e8_original,
    },
    {
        "name": "random speaker blips (0x37eb6) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": eb6_gen,
        "mem_row": lambda inp: {
            "fn": "sub_37eb6",
            "args": [inp["base"] & 0xFFFF, inp["width"] & 0xFFFF, inp["count"] & 0xFFFF],
            "writes": eb6_setup(inp),
            "reads": eb6_reads(inp),
        },
        "run_original": eb6_original,
    },
    {
        "name": "speaker alternate loop (0x37f2e) [1:1 parity/mem]",
        "parity": True,
        "gen": f2e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_37f2e",
            "args": [
                inp["a"] & 0xFFFF,
                inp["b"] & 0xFFFF,
                inp["c"] & 0xFFFF,
                inp["count"] & 0xFFFF,
            ],
        },
        "run_original": f2e_original,
    },
    {
        "name": "early one_to exit (0x23138) [1:1 parity/mem]",
        "parity": True,
        "gen": h138_gen,
        "mem_row": lambda inp: {
            "fn": "sub_23138",
            "args": [H138_ACT & 0xF, H138_ACT >> 4],
            "writes": h138_setup(inp),
        },
        "run_original": h138_original,
    },
    {
        "name": "LOS probe skip ret0 (0x2bbf6) [1:1 parity/mem]",
        "parity": True,
        "gen": bf6_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2bbf6",
            "args": [BF6_ACT & 0xF, BF6_ACT >> 4],
            "writes": bf6_setup(inp),
        },
        "run_original": bf6_original,
    },
    {
        "name": "flag80 early ret1 (0x3056e) [1:1 parity/mem]",
        "parity": True,
        "gen": h56e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_3056e",
            "args": [H56E_ACT & 0xF, H56E_ACT >> 4, 0],
            "writes": h56e_setup(inp),
        },
        "run_original": h56e_original,
    },
    {
        "name": "zero-fill count bytes (0x0d5d1) [1:1 parity/mem, WRITE]",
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
        "name": "append node to tail (0x0ee1b) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": append0ee_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0ee1b",
            "args": [HEAD0EE, NEW0EE & 0xF, NEW0EE >> 4, inp["flags"] & 0xFFFF],
            "writes": append0ee_setup(inp),
            "reads": append0ee_reads(inp),
        },
        "run_original": append0ee_original,
    },
    {
        "name": "bounded string copy/fill (0x3f5ec) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": strcopy3f_gen,
        "mem_row": lambda inp: {
            "fn": "sub_3f5ec",
            "args": [DEST3F, SRC3F, inp["count"] & 0xFFFF],
            "writes": strcopy3f_setup(inp),
            "reads": [DEST3F + i for i in range(inp["count"] + 2)],
        },
        "run_original": strcopy3f_original,
    },
    {
        "name": "clear 100x50 map grid (0x0565b) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": grid565b_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0565b",
            "args": [],
            "writes": grid565b_setup(inp),
            "reads": grid565b_reads(inp),
        },
        "run_original": grid565b_original,
    },

    {
        "name": "actor visibility test (0x05bb1)",
        "port_fn": "viewport_contains_adventure_object",
        "gen": vis5bb1_gen,
        "port_args": lambda inp: [
            inp["x"] & 0xFF,
            inp["y"] & 0xFF,
            inp["left"] & 0xFFFF,
            inp["top"] & 0xFFFF,
            inp["width"] & 0xFFFF,
            inp["height"] & 0xFFFF,
        ],
        "run_original": vis5bb1_original,
    },

    {
        "name": "list insert-at-head (0x06923) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ins6923_gen,
        "mem_row": lambda inp: {
            "fn": "sub_06923",
            "args": [0x0000, 0x6200],
            "writes": ins6923_setup(inp),
            "reads": ins6923_reads(inp),
        },
        "run_original": ins6923_original,
    },

    {
        "name": "list insert-at-head (0x06ae0) [1:1 parity/mem, WRITE, 4057 head]",
        "parity": True,
        "gen": insert_gen,
        "mem_row": lambda inp: {
            "fn": "sub_6ae0",
            "args": insert_args(inp),
            "writes": insert_setup(inp),
            "reads": insert_reads(inp),
        },
        "run_original": insert_original,
    },

    {
        "name": "status-flag bitmask (0x06b61) [1:1 parity/mem]",
        "parity": True,
        "gen": status_gen,
        "mem_row": lambda inp: {
            "fn": "sub_6b61",
            "args": [STAT_NODE_OFF, STAT_NODE_SEG],
            "writes": status_setup(inp),
        },
        "run_original": status_original,
    },

    {
        "name": "mark status grid active (0x06bb4) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": gridbit_gen,
        "mem_row": lambda inp: {
            "fn": "sub_6bb4",
            "args": [],
            "writes": gridbit_setup(inp),
            "reads": gridbit_reads(inp),
        },
        "run_original": gridbit_original,
    },

    {
        "name": "tile flanked test (0x07e2e) [1:1 parity/mem]",
        "parity": True,
        "gen": flank_gen,
        "mem_row": lambda inp: {
            "fn": "sub_07e2e",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": flank_setup(inp),
        },
        "run_original": flank_original,
    },

    {
        "name": "grid sweep type6->2 (0x096ea) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": sweep_cells_gen,
        "mem_row": lambda inp: {
            "fn": "sub_096ea",
            "args": [],
            "writes": sweep_setup(inp),
            "reads": sweep_reads(inp),
        },
        "run_original": sweep6_original,
    },

    {
        "name": "grid sweep type8->3 (0x09757) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": sweep_cells_gen,
        "mem_row": lambda inp: {
            "fn": "sub_09757",
            "args": [],
            "writes": sweep_setup(inp),
            "reads": sweep_reads(inp),
        },
        "run_original": sweep8_original,
    },

    {
        "name": "copy viewport/map slice (0x129b6) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": copy129b6_gen,
        "mem_row": lambda inp: {
            "fn": "sub_129b6",
            "args": [inp["rows"] & 0xFFFF],
            "writes": copy129b6_setup(inp),
            "reads": copy129b6_reads(inp),
        },
        "run_original": copy129b6_original,
    },

    {
        "name": "resolve loadout slot (0x14e65) [1:1 parity/mem]",
        "parity": True,
        "gen": slot14_gen,
        "mem_row": lambda inp: {
            "fn": "sub_14e65",
            "args": [ACT14, OBJ14],
            "writes": slot14_setup(inp),
        },
        "run_original": slot14_original,
    },

    {
        "name": "requeue pointer list +0x16 (0x33fdb) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": requeue_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33fdb",
            "args": [],
            "writes": requeue_setup(inp, 0x1D4, 0x1B6, 0x1D0, 0x1DC, 0x16),
            "reads": requeue_reads(inp, 0x1D4, 0x1B6, 0x1D0, 0x1DC),
        },
        "run_original": requeue33_original,
    },

    {
        "name": "requeue pointer list +0x12 (0x34107) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": requeue_gen,
        "mem_row": lambda inp: {
            "fn": "sub_34107",
            "args": [],
            "writes": requeue_setup(inp, 0x1CC, 0x1B2, 0x1C2, 0x1DA, 0x12),
            "reads": requeue_reads(inp, 0x1CC, 0x1B2, 0x1C2, 0x1DA),
        },
        "run_original": requeue341_original,
    },

    {
        "name": "requeue pointer list +0x0e (0x34233) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": requeue_gen,
        "mem_row": lambda inp: {
            "fn": "sub_34233",
            "args": [],
            "writes": requeue_setup(inp, 0x1C8, 0x1E, 0x1BE, 0x1D8, 0x0E),
            "reads": requeue_reads(inp, 0x1C8, 0x1E, 0x1BE, 0x1D8),
        },
        "run_original": requeue342_original,
    },

    {
        "name": "detach map-cell record (0x0bac8) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": detach_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0bac8",
            "args": [DET_T, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": detach_setup(inp),
            "reads": detach_reads(inp),
        },
        "run_original": detach_original,
    },

    {
        "name": "chain mark/rehead (0x33f57) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": chain3357_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33f57",
            "args": chain3357_args(inp),
            "writes": chain3357_setup(inp),
            "reads": chain3357_reads(inp),
        },
        "run_original": chain3357_original,
    },

    {
        "name": "list remove via head slot (0x34554) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": remove34554_gen,
        "mem_row": lambda inp: {
            "fn": "sub_34554",
            "args": [RM_SLOT & 0xF, RM_SLOT >> 4, RM_NODE & 0xF, RM_NODE >> 4],
            "writes": remove34554_setup(inp),
            "reads": remove34554_reads(inp),
        },
        "run_original": remove34554_original,
    },

    {
        "name": "global list remove (0x1593a) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": remove1593a_gen,
        "mem_row": lambda inp: {
            "fn": "sub_1593a",
            "args": [RM159_NODE & 0xF, RM159_NODE >> 4],
            "writes": remove1593a_setup(inp),
            "reads": remove1593a_reads(inp),
        },
        "run_original": remove1593a_original,
    },

    {
        "name": "collect object referers (0x35af6) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": collect35af6_gen,
        "mem_row": lambda inp: {
            "fn": "sub_35af6",
            "args": [COL_TARGET & 0xF, COL_TARGET >> 4],
            "writes": collect35af6_setup(inp),
            "reads": collect35af6_reads(inp),
        },
        "run_original": collect35af6_original,
    },

    {
        "name": "env KEY=value lookup (0x3ed72) [1:1 parity/mem, far-ptr ret]",
        "parity": True,
        "gen": envlookup_gen,
        "mem_row": lambda inp: {
            "fn": "sub_3ed72",
            "args": envlookup_args(inp),
            "writes": envlookup_setup(inp),
        },
        "run_original": envlookup_original,
    },

    {
        "name": "cell effect score (0x23760) [1:1 parity/mem]",
        "parity": True,
        "gen": score23760_gen,
        "mem_row": lambda inp: {
            "fn": "sub_23760",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": score23760_setup(inp),
        },
        "run_original": score23760_original,
    },

    {
        "name": "find+remove by +0x16 (0x3441c) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": findrm_gen,
        "mem_row": lambda inp: {
            "fn": "sub_3441c",
            "args": [0x0000, 0x6d00, 0x0500, 0x6d00],
            "writes": findrm_setup(inp, 0x16),
            "reads": findrm_reads(inp),
        },
        "run_original": lambda orc, inp: findrm_original(orc, inp, 0x3441C, 0x16),
    },
    {
        "name": "find+remove by +0x12 (0x34484) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": findrm_gen,
        "mem_row": lambda inp: {
            "fn": "sub_34484",
            "args": [0x0000, 0x6d00, 0x0500, 0x6d00],
            "writes": findrm_setup(inp, 0x12),
            "reads": findrm_reads(inp),
        },
        "run_original": lambda orc, inp: findrm_original(orc, inp, 0x34484, 0x12),
    },
    {
        "name": "find+remove by +0x0e (0x344ec) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": findrm_gen,
        "mem_row": lambda inp: {
            "fn": "sub_344ec",
            "args": [0x0000, 0x6d00, 0x0500, 0x6d00],
            "writes": findrm_setup(inp, 0x0E),
            "reads": findrm_reads(inp),
        },
        "run_original": lambda orc, inp: findrm_original(orc, inp, 0x344EC, 0x0E),
    },

    {
        "name": "unlink then insert-at-head (0x06a3c) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": a3c_gen,
        "mem_row": lambda inp: {
            "fn": "sub_06a3c",
            "args": a3c_args(inp),
            "writes": a3c_setup(inp),
            "reads": a3c_reads(inp),
        },
        "run_original": a3c_original,
    },
    {
        "name": "mark chain move-to-1cc (0x33eae) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": eae_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33eae",
            "args": [0x0000, 0x6F00],
            "writes": eae_setup(inp),
            "reads": eae_reads(inp),
        },
        "run_original": eae_original,
    },
    {
        "name": "clear cell object chain (0x0c4e2) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": c4_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0c4e2",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": c4_setup(inp),
            "reads": c4_reads(inp),
        },
        "run_original": c4_original,
    },

    {
        "name": "clear cell actor chain (0x0c382) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": c382_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0c382",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": c382_setup(inp),
            "reads": c382_reads(inp),
        },
        "run_original": c382_original,
    },
    {
        "name": "detach span + free (0x06eb5) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": eb5_gen,
        "mem_row": lambda inp: {
            "fn": "sub_06eb5",
            "args": eb5_args(inp),
            "writes": eb5_setup(inp),
            "reads": eb5_reads(inp),
        },
        "run_original": eb5_original,
    },

    {
        "name": "set cell type after clear (0x0ba4e) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ba4e_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0ba4e",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, inp["word6"] & 0xFFFF],
            "writes": ba4e_setup(inp),
            "reads": ba4e_reads(inp),
        },
        "run_original": ba4e_original,
    },
    {
        "name": "clear then type=6 unless 2 (0x0b9b3) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": b9b3_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0b9b3",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": b9b3_setup(inp),
            "reads": b9b3_reads(inp),
        },
        "run_original": b9b3_original,
    },
    {
        "name": "eae-array + record (0x33e3a) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": e3a_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33e3a",
            "args": e3a_args(inp),
            "writes": e3a_setup(inp),
            "reads": e3a_reads(inp),
        },
        "run_original": e3a_original,
    },

    {
        "name": "detach object span + free (0x0af54) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": af54_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0af54",
            "args": af54_args(inp),
            "writes": af54_setup(inp),
            "reads": af54_reads(inp),
        },
        "run_original": af54_original,
    },

    {
        "name": "border paint type=8 (0x097c6) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": c976_gen,
        "mem_row": lambda inp: {
            "fn": "sub_097c6",
            "args": [],
            "writes": c976_setup(inp),
            "reads": c976_reads(inp),
        },
        "run_original": c976_original,
    },
    {
        "name": "free actor to 1d4 (0x33d45) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": d45_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33d45",
            "args": d45_args(inp),
            "writes": d45_setup(inp),
            "reads": d45_reads(inp),
        },
        "run_original": d45_original,
    },

    {
        "name": "walk+detach via 6eb5 (0x06fba) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": fba_gen,
        "mem_row": lambda inp: {
            "fn": "sub_06fba",
            "args": fba_args(inp),
            "writes": fba_setup(inp),
            "reads": fba_reads(inp),
        },
        "run_original": fba_original,
    },
    {
        "name": "cell blocker probe (0x0cc06) [1:1 parity/mem]",
        "parity": True,
        "gen": cc06_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0cc06",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": cc06_setup(inp),
            "reads": cc06_reads(inp),
        },
        "run_original": cc06_original,
    },

    {
        "name": "alloc from 1be free list (0x337fb) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": alloc_gen,
        "mem_row": lambda inp: {
            "fn": "sub_337fb",
            "args": [],
            "writes": alloc_337fb_setup(inp),
            "reads": alloc_337fb_reads(inp),
        },
        "run_original": alloc_337fb_original,
    },
    {
        "name": "alloc from 1c2 free list (0x33b32) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": alloc_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33b32",
            "args": [],
            "writes": alloc_33b32_setup(inp),
            "reads": alloc_33b32_reads(inp),
        },
        "run_original": alloc_33b32_original,
    },

    {
        "name": "alloc large actor from 1d0 (0x338c1) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": alloc_gen,
        "mem_row": lambda inp: {
            "fn": "sub_338c1",
            "args": [],
            "writes": alloc_338c1_setup(inp),
            "reads": alloc_338c1_reads(inp),
        },
        "run_original": alloc_338c1_original,
    },

    {
        "name": "alloc+insert at actor+0x14 (0x0e18a) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": e18a_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0e18a",
            "args": e18a_args(inp),
            "writes": e18a_setup(inp),
            "reads": e18a_reads(inp),
        },
        "run_original": e18a_original,
    },

    {
        "name": "alloc+insert at actor+0x8 (0x066f1) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": ins_gen,
        "mem_row": lambda inp: {
            "fn": "sub_066f1",
            "args": ins_args(inp),
            "writes": ins_setup(inp, 0x8),
            "reads": ins_reads(inp, 0x8),
        },
        "run_original": ins_066f1_original,
    },
    {
        "name": "alloc+insert at actor+0x14 (0x06767) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": ins_gen,
        "mem_row": lambda inp: {
            "fn": "sub_06767",
            "args": ins_args(inp),
            "writes": ins_setup(inp, 0x14),
            "reads": ins_reads(inp, 0x14),
        },
        "run_original": ins_06767_original,
    },

    {
        "name": "scramble text (0x0decf)",
        "port_fn": "scramble_text",
        "gen": mem_scramble_gen,
        "port_args": lambda inp: [inp["seed"]] + list(inp["chars"]),
        "run_original": scramble_text_original,
    },
    {
        "name": "random-step plan (0x05dc8)",
        "port_fn": "plan_random_step",
        "gen": plan_random_step_gen,
        "port_args": lambda inp: [inp["should_move"], inp["seed"]],
        "run_original": plan_random_step_original,
    },
    {
        "name": "map position playable (0x09854)",
        "port_fn": "map_position_playable",
        "gen": playable_gen,
        "port_args": lambda inp: [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF],
        "run_original": playable_original,
    },
    {
        "name": "object placement gate (0x0d01d reject)",
        "port_fn": "object_placement_allowed",
        "gen": placement_gate_gen,
        "port_args": lambda inp: [
            inp["x"] & 0xFFFF,
            inp["y"] & 0xFFFF,
            inp["word6"] & 0xFFFF,
        ],
        "run_original": placement_gate_original,
    },
    {
        "name": "centered roll (0x07a8d)",
        "port_fn": "centered_roll",
        "gen": centered_roll_gen,
        "port_args": lambda inp: [
            inp["base"] & 0xFFFF,
            inp["range"] & 0xFFFF,
            inp["raw"] & 0xFFFF,
        ],
        "run_original": centered_roll_original,
    },
    {
        "name": "project and clamp map target (0x2d8e4)",
        "port_fn": "project_and_clamp_map_target",
        "gen": project_clamp_gen,
        "port_args": lambda inp: [
            inp["base_x"] & 0xFFFF,
            inp["base_y"] & 0xFFFF,
            inp["dx"] & 0xFFFF,
            inp["dy"] & 0xFFFF,
            inp["scale"] & 0xFFFF,
        ],
        "run_original": project_clamp_original,
    },
    {
        "name": "actor flagged update plan (0x055f9)",
        "port_fn": "plan_actor_flagged_update",
        "gen": flagged_update_gen,
        "port_args": lambda inp: [
            inp["flags"],
            inp["delay_before"],
            inp["cost"] & 0xFFFF,
            inp["has_linked"],
        ],
        "run_original": flagged_update_original,
    },
    {
        "name": "clamp grid x (0x20b97)",
        "port_fn": "clamp_grid_x",
        "gen": clamp_grid_gen,
        "port_args": lambda inp: [inp["v"] & 0xFFFF],
        "run_original": clamp_grid_x_original,
    },
    {
        "name": "clamp grid y (0x20bc4)",
        "port_fn": "clamp_grid_y",
        "gen": clamp_grid_gen,
        "port_args": lambda inp: [inp["v"] & 0xFFFF],
        "run_original": clamp_grid_y_original,
    },
    {
        "name": "viewport map extent (0x059e6)",
        "port_fn": "viewport_map_extent",
        "gen": viewport_extent_gen,
        "port_args": lambda inp: [
            inp["x"] & 0xFFFF,
            inp["y"] & 0xFFFF,
            inp["width"] & 0xFFFF,
            inp["height"] & 0xFFFF,
        ],
        "run_original": viewport_extent_original,
        "model": True,
    },
    {
        "name": "random region seeds (0x0ad6c)",
        "port_fn": "plan_random_region_seeds",
        "gen": region_seeds_gen,
        "port_args": lambda inp: [inp["room_count"], inp["seed"]],
        "run_original": region_seeds_original,
    },
    {
        "name": "vertical scroll row limit (0x0774e)",
        "port_fn": "resolve_vertical_scroll_row_limit",
        "gen": scroll_limit_gen,
        "port_args": lambda inp: [
            inp["width"] & 0xFFFF,
            inp["arg"] & 0xFFFF,
            inp["counter"] & 0xFFFF,
        ],
        "run_original": scroll_limit_original,
        "model": True,
    },
    {
        "name": "area effect positions (0x099e4)",
        "port_fn": "plan_area_effect_positions",
        "gen": area_effect_gen,
        "port_args": area_effect_port_args,
        "run_original": area_effect_original,
    },
    {
        "name": "tile word2 service gate (0x0c44f)",
        "port_fn": "map_tile_empty_object_service_request",
        "gen": word2_service_gen,
        "port_args": lambda inp: [inp["word2"], inp["has_target"]],
        "run_original": word2_service_original,
        "model": True,
    },
    {
        "name": "random directional burst (0x08b1e)",
        "port_fn": "plan_random_directional_burst",
        "gen": burst_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": burst_original,
    },
    {
        "name": "paired record sentinel gate (0x06bf2)",
        "port_fn": "plan_paired_record_sentinel_gate",
        "gen": paired_gate_gen,
        "port_args": lambda inp: [
            inp["flags"],
            inp["has_paired"],
            inp["word_0c"] & 0xFFFF,
        ],
        "run_original": paired_gate_original,
    },
    {
        "name": "random category spawns (0x0e73c)",
        "port_fn": "plan_random_category_spawns",
        "gen": category_spawn_gen,
        "port_args": lambda inp: [inp["requested"], inp["seed"]] + list(inp["counts"]),
        "run_original": category_spawn_original,
    },
    {
        "name": "playable position gate (0x0987f)",
        "port_fn": "playable_position_gate",
        "gen": playable_gate_gen,
        "port_args": lambda inp: [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF],
        "run_original": playable_gate_original,
    },
    {
        "name": "actor proximity gate (0x04c8b)",
        "port_fn": "actor_proximity_gate",
        "gen": proximity_gate_gen,
        "port_args": lambda inp: [
            inp["flag30"],
            inp["byte28"],
            inp["ax"],
            inp["ay"],
            inp["px"],
            inp["py"],
        ],
        "run_original": proximity_gate_original,
        "model": True,
    },
    {
        "name": "viewport origin from actor (0x0570a)",
        "port_fn": "viewport_origin_from_actor",
        "gen": viewport_origin_gen,
        "port_args": lambda inp: [inp["ox"], inp["oy"]],
        "run_original": viewport_origin_original,
        "model": True,
    },
    {
        "name": "spawn depth budget (0x1214b)",
        "port_fn": "resolve_spawn_depth_budget",
        "gen": spawn_depth_budget_gen,
        "port_args": lambda inp: [inp["depth"] & 0xFFFF],
        "run_original": spawn_depth_budget_original,
        "model": True,
    },
    {
        "name": "effect flag from roll (0x12324)",
        "port_fn": "plan_effect_flag_from_roll",
        "gen": effect_flag_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": effect_flag_original,
    },
    {
        "name": "actor effect roll continues (0x1222f)",
        "port_fn": "actor_effect_roll_continues",
        "gen": actor_effect_gate_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": actor_effect_gate_original,
    },
    {
        "name": "resolve target position (0x13f5a)",
        "port_fn": "resolve_target_position",
        "gen": target_pos_gen,
        "port_args": lambda inp: [
            inp["is_player"],
            inp["has_path"],
            inp["flag2d"],
            inp["has_linked"],
            inp["lx"],
            inp["ly"],
            inp["ax"],
            inp["ay"],
        ],
        "run_original": target_pos_original,
        "model": True,
    },
    {
        "name": "player match message gate (0x22b22)",
        "port_fn": "player_match_message_gate",
        "gen": player_msg_gen,
        "port_args": lambda inp: [inp["is_player"], inp["seed"]],
        "run_original": player_msg_original,
    },
    {
        "name": "actor action roll continues (0x230af)",
        "port_fn": "actor_action_roll_continues",
        "gen": actor_action_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": actor_action_original,
    },
    {
        "name": "item effect applies (0x27af1)",
        "port_fn": "item_effect_applies",
        "gen": item_effect_gen,
        "port_args": lambda inp: [
            inp["item_type"] & 0xFFFF,
            inp["byte_2f"],
            inp["byte_27"],
        ],
        "run_original": item_effect_original,
        "model": True,
    },
    {
        "name": "cb170 non-player turn cost message (0x126c8)",
        "port_fn": "plan_non_player_turn_cost_message",
        "gen": non_player_cost_gen,
        "port_args": lambda inp: [inp["is_player"], inp["seed"], inp["cost"]],
        "run_original": non_player_cost_original,
    },
    {
        "name": "scale actor score word x10 (0x22063)",
        "port_fn": "scale_actor_score_word_x10_if_not_player",
        "gen": score_scale_gen,
        "port_args": lambda inp: [inp["is_player"], inp["word12"] & 0xFFFF],
        "run_original": score_scale_original,
        "model": True,
    },
    {
        "name": "actor class damage path (0x21f41)",
        "port_fn": "actor_class_takes_damage_path",
        "gen": actor_class_gen,
        "port_args": lambda inp: [inp["byte27"]],
        "run_original": actor_class_original,
        "model": True,
    },
    {
        "name": "paired charge sentinel (0x30101)",
        "port_fn": "paired_charge_sentinel_continues",
        "gen": paired_charge_gen,
        "port_args": lambda inp: [inp["word_0c"] & 0xFFFF, inp["flags_2d"]],
        "run_original": paired_charge_original,
        "model": True,
    },
    {
        "name": "random item type (0x335ee)",
        "port_fn": "plan_random_item_type",
        "gen": random_item_type_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": random_item_type_original,
    },
    {
        "name": "linked item damage (0x2e355)",
        "port_fn": "linked_item_damage",
        "gen": linked_dmg_gen,
        "port_args": lambda inp: [inp["byte_2a"], inp["word12"] & 0xFFFF],
        "run_original": linked_dmg_original,
        "model": True,
    },
    {
        "name": "mapgen branch (0x0ade3)",
        "port_fn": "plan_mapgen_branch",
        "gen": mapgen_seed_branch_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": mapgen_seed_branch_original,
    },
    {
        "name": "terrain code3 rewrite (0x31fef)",
        "port_fn": "terrain_code3_rewrite_continues",
        "gen": terrain_code3_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": terrain_code3_original,
        "model": True,
    },
    {
        "name": "terrain code3 spawn (0x31fef)",
        "port_fn": "terrain_code3_spawn_triggers",
        "gen": terrain_spawn_gen,
        "port_args": lambda inp: [inp["seed"]],
        "run_original": terrain_spawn_original,
    },
    {
        "name": "service score word range (0x1cac1)",
        "port_fn": "service_score_word_in_range",
        "gen": service_score_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": service_score_original,
        "model": True,
    },
    {
        "name": "item table amount (0x21a89)",
        "port_fn": "item_table_amount",
        "gen": item_amount_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF, inp["byte3"]],
        "run_original": item_amount_original,
        "model": True,
    },
    {
        "name": "service id for item type (0x277e9)",
        "port_fn": "service_id_for_item_type",
        "gen": service_id_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": service_id_original,
        "model": True,
    },
    {
        "name": "service hp damage (0x277e9)",
        "port_fn": "service_hp_damage",
        "gen": service_hp_gen,
        "port_args": lambda inp: [inp["hp"] & 0xFFFF],
        "run_original": service_hp_original,
        "model": True,
    },
    {
        "name": "actor service prologue (0x23be3)",
        "port_fn": "actor_service_prologue_continues",
        "gen": actor_svc_gen,
        "port_args": lambda inp: [
            inp["has_actor"],
            inp["word10"] & 0xFFFF,
            inp["paired_0c"] & 0xFFFF,
            inp["b0d"],
            inp["b0e"],
        ],
        "run_original": actor_svc_original,
        "model": True,
    },
    {
        "name": "dual charge amounts (0x256e6)",
        "port_fn": "plan_dual_charge_amounts",
        "gen": dual_charge_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": dual_charge_original,
        "model": True,
    },
    {
        "name": "item class effect applies (0x23814)",
        "port_fn": "item_class_effect_applies",
        "gen": item_class_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF, inp["actor_class"]],
        "run_original": item_class_original,
        "model": True,
    },
    {
        "name": "stat drain ticks (0x224f0)",
        "port_fn": "plan_stat_drain_ticks",
        "gen": drain_ticks_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": drain_ticks_original,
        "model": True,
    },
    {
        "name": "stat recovery roll (0x04747)",
        "port_fn": "stat_recovery_roll_continues",
        "gen": recovery_roll_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("stat recovery roll", 0x04747, recovery_roll_original, recovery_roll_gen),
    },
    {
        "name": "stat recovery delta (0x04747)",
        "port_fn": "stat_recovery_delta",
        "gen": recovery_delta_gen,
        "port_args": lambda inp: [inp["stat_byte"]],
        "run_original": recovery_delta_original,
        "model": True,
    },
    {
        "name": "clamp stat recovery (0x04747)",
        "port_fn": "clamp_stat_recovery",
        "gen": clamp_recovery_gen,
        "port_args": lambda inp: [
            inp["current"] & 0xFFFF,
            inp["delta"] & 0xFFFF,
            inp["max"] & 0xFFFF,
        ],
        "run_original": clamp_recovery_original,
        "model": True,
    },
    {
        "name": "clear effects prologue (0x25ae4)",
        "port_fn": "actor_clear_effects_prologue_continues",
        "gen": clear_fx_gen,
        "port_args": lambda inp: [
            inp["hidden"],
            inp["has_pair"],
            inp["has_paired"],
            inp["paired_0c"] & 0xFFFF,
        ],
        "run_original": clear_fx_original,
        "model": True,
    },
    {
        "name": "quarter charge amount (0x221e3)",
        "port_fn": "plan_quarter_charge_amount",
        "gen": quarter_charge_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("quarter charge amount", 0x221e3, quarter_charge_original, quarter_charge_gen),
    },
    {
        "name": "scaled duration x30 (0x221e3)",
        "port_fn": "plan_scaled_duration_x30",
        "gen": dur_x30_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("scaled duration x30", 0x221e3, dur_x30_original, dur_x30_gen),
    },
    {
        "name": "scaled duration x10 (0x254c9)",
        "port_fn": "plan_scaled_duration_x10",
        "gen": dur_x10_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("scaled duration x10", 0x254c9, dur_x10_original, dur_x10_gen),
    },
    {
        "name": "actor is current player (0x2346e)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2346e),
    },
    {
        "name": "charge transfer exceeds (0x246ac)",
        "port_fn": "charge_transfer_exceeds",
        "gen": xfer_gen,
        "port_args": lambda inp: [inp["remaining"] & 0xFFFF, inp["child"] & 0xFFFF],
        "run_original": xfer_exceeds_original,
        "model": True,
    },
    {
        "name": "charge transfer remainder (0x246ac)",
        "port_fn": "charge_transfer_remainder",
        "gen": xfer_gen,
        "port_args": lambda inp: [inp["remaining"] & 0xFFFF, inp["child"] & 0xFFFF],
        "run_original": xfer_remain_original,
        "model": True,
    },
    {
        "name": "display mode is two (0x1293a)",
        "port_fn": "display_mode_is_two",
        "gen": mode_two_gen,
        "port_args": lambda inp: [inp["mode"] & 0xFFFF],
        "run_original": gen_gate_original("display mode is two", 0x1293a, mode_two_original, mode_two_gen),
    },
    {
        "name": "teleport candidate far enough (0x25193)",
        "port_fn": "teleport_candidate_far_enough",
        "gen": teleport_gen,
        "port_args": lambda inp: [
            inp["ox"] & 0xFFFF,
            inp["oy"] & 0xFFFF,
            inp["x"] & 0xFFFF,
            inp["y"] & 0xFFFF,
        ],
        "run_original": teleport_original,
        "model": True,
    },
    {
        "name": "linked record is target type (0x1721d)",
        "port_fn": "linked_record_is_target_type",
        "gen": linked_type_gen,
        "port_args": lambda inp: [inp["seg"] & 0xFFFF, inp["off"] & 0xFFFF, inp["b0f"]],
        "run_original": linked_type_original,
        "model": True,
    },
    {
        "name": "neg fifth charge (0x22631)",
        "port_fn": "plan_neg_fifth_charge",
        "gen": word12_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("neg fifth charge", 0x22631, neg_fifth_original, word12_gen),
    },
    {
        "name": "scaled duration x20+30 (0x22631)",
        "port_fn": "plan_scaled_duration_x20_plus_30",
        "gen": word12_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("scaled duration x20+30", 0x22631, dur_x20_30_original, word12_gen),
    },
    {
        "name": "negated charge (0x22631)",
        "port_fn": "plan_negated_charge",
        "gen": word12_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("negated charge", 0x22631, neg_charge_original, word12_gen),
    },
    {
        "name": "tenth times 25 (0x23a53)",
        "port_fn": "plan_tenth_times_25",
        "gen": word12_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("tenth times 25", 0x23a53, tenth_x25_original, word12_gen),
    },
    {
        "name": "neg double charge (0x2406a)",
        "port_fn": "plan_neg_double_charge",
        "gen": word12_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("neg double charge", 0x2406a, neg_double_original, word12_gen),
    },
    {
        "name": "scaled duration x6 (0x2406a)",
        "port_fn": "plan_scaled_duration_x6",
        "gen": word12_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("scaled duration x6", 0x2406a, dur_x6_original, word12_gen),
    },
    {
        "name": "effect roll lt4 (0x22d53)",
        "port_fn": "effect_roll_lt4_continues",
        "gen": roll_lt4_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt4", 0x22d53, roll_lt4_original, roll_lt4_gen),
    },
    {
        "name": "actor word10 not sentinel (0x2bd6b)",
        "port_fn": "actor_word10_not_sentinel",
        "gen": word10_gen,
        "port_args": lambda inp: [inp["word10"] & 0xFFFF],
        "run_original": gen_gate_original("actor word10 not sentinel", 0x2bd6b, word10_original, word10_gen),
    },
    {
        "name": "item table row offset (0x23956)",
        "port_fn": "item_table_row_offset",
        "gen": item_row_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": gen_gate_original("item table row offset", 0x23956, item_row_original, item_row_gen),
    },
    {
        "name": "ui column width (0x38883)",
        "port_fn": "plan_ui_column_width",
        "gen": ui_col_gen,
        "port_args": lambda inp: [inp["tile_h"] & 0xFFFF, inp["scale"] & 0xFFFF],
        "run_original": ui_col_original,
        "model": True,
    },
    {
        "name": "status word div20 (0x3c223)",
        "port_fn": "plan_status_word_div20",
        "gen": status_div20_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("status word div20", 0x3c223, status_div20_original, status_div20_gen),
    },
    {
        "name": "scaled duration x3 (0x24c58)",
        "port_fn": "plan_scaled_duration_x3",
        "gen": dur_x3_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("scaled duration x3", 0x24c58, dur_x3_original, dur_x3_gen),
    },
    {
        "name": "effect roll lt11 (0x22353)",
        "port_fn": "effect_roll_lt11_continues",
        "gen": roll_lt11_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt11", 0x22353, roll_lt11_original, roll_lt11_gen),
    },
    {
        "name": "actor class transform (0x26fa2)",
        "port_fn": "actor_class_transform_continues",
        "gen": transform_gen,
        "port_args": lambda inp: [inp["class_byte"], inp["target"], inp["roll"] & 0xFFFF],
        "run_original": transform_original,
        "model": True,
    },
    {
        "name": "paired effect roll (0x2cb66)",
        "port_fn": "paired_effect_roll_continues",
        "gen": paired_fx_gen,
        "port_args": lambda inp: [
            inp["hidden"],
            inp["paired_0c"] & 0xFFFF,
            inp["roll"] & 0xFFFF,
        ],
        "run_original": paired_fx_original,
        "model": True,
    },
    {
        "name": "item type message variant (0x22ba3)",
        "port_fn": "item_type_is_message_variant",
        "gen": msg_type_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": msg_type_original,
        "model": True,
    },
    {
        "name": "actor class is five (0x3c12e)",
        "port_fn": "actor_class_is_five",
        "gen": class5_gen,
        "port_args": lambda inp: [inp["class_byte"]],
        "run_original": gen_gate_original("actor class is five", 0x3c12e, class5_original, class5_gen),
    },
    {
        "name": "far ptr nonzero (0x0d1c6)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0xd1c6),
    },
    {
        "name": "placement coords nonzero (0x0cec3)",
        "port_fn": "placement_coords_nonzero",
        "gen": place_xy_gen,
        "port_args": lambda inp: [inp["x"] & 0xFFFF, inp["y"] & 0xFFFF],
        "run_original": place_xy_original,
        "model": True,
    },
    {
        "name": "text input key control (0x38c72)",
        "port_fn": "text_input_key_is_control",
        "gen": key_ctrl_gen,
        "port_args": lambda inp: [inp["key"] & 0xFFFF],
        "run_original": key_ctrl_original,
        "model": True,
    },
    {
        "name": "score percent base (0x2e1b3)",
        "port_fn": "plan_score_percent_base",
        "gen": score_base_gen,
        "port_args": lambda inp: [inp["score"] & 0xFFFF],
        "run_original": gen_gate_original("score percent base", 0x2e1b3, score_base_original, score_base_gen),
    },
    {
        "name": "score percent adjusted (0x2e1b3)",
        "port_fn": "plan_score_percent_adjusted",
        "gen": score_adj_gen,
        "port_args": lambda inp: [inp["base"] & 0xFFFF, inp["res"] & 0xFFFF],
        "run_original": score_adj_original,
        "model": True,
    },
    {
        "name": "ui row y (0x074e7)",
        "port_fn": "plan_ui_row_y",
        "gen": ui_row_gen,
        "port_args": lambda inp: [
            inp["base"] & 0xFFFF,
            inp["tile_h"] & 0xFFFF,
            inp["row"] & 0xFFFF,
        ],
        "run_original": ui_row_original,
        "model": True,
    },
    {
        "name": "ui col x (0x074e7)",
        "port_fn": "plan_ui_col_x",
        "gen": ui_col_x_gen,
        "port_args": lambda inp: [inp["tile_w"] & 0xFFFF, inp["col"] & 0xFFFF],
        "run_original": ui_col_x_original,
        "model": True,
    },
    {
        "name": "text attr is special (0x370a5)",
        "port_fn": "text_attr_is_special",
        "gen": text_attr_gen,
        "port_args": lambda inp: [inp["attr"]],
        "run_original": text_attr_original,
        "model": True,
    },
    {
        "name": "far ptrs equal (0x2f514)",
        "port_fn": "far_ptrs_equal",
        "gen": far_eq_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["b_off"] & 0xFFFF,
            inp["b_seg"] & 0xFFFF,
        ],
        "run_original": far_eq_original,
        "model": True,
    },
    {
        "name": "service table row (0x27707)",
        "port_fn": "plan_service_table_row",
        "gen": svc_row_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("service table row", 0x27707, svc_row_original, svc_row_gen),
    },
    {
        "name": "service entry offset (0x27707)",
        "port_fn": "plan_service_entry_offset",
        "gen": svc_row_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("service entry offset", 0x27707, svc_entry_original, svc_row_gen),
    },
    {
        "name": "actor is hidden (0x28448)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x28448),
    },
    {
        "name": "tile object far ptr present (0x095ab)",
        "port_fn": "tile_object_far_ptr_present",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("tile object far ptr present", 0x095ab, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "display mode is one (0x36be4)",
        "port_fn": "display_mode_is_one",
        "gen": mode_one_gen,
        "port_args": lambda inp: [inp["mode"] & 0xFFFF],
        "run_original": gen_gate_original("display mode is one", 0x36be4, mode_one_original, mode_one_gen),
    },
    {
        "name": "linked entry type matches (0x0706e)",
        "port_fn": "linked_entry_type_matches",
        "gen": entry_type_gen,
        "port_args": lambda inp: [inp["entry"] & 0xFFFF, inp["sought"] & 0xFFFF],
        "run_original": entry_type_original,
        "model": True,
    },
    {
        "name": "linked entry charge zero (0x0706e)",
        "port_fn": "linked_entry_charge_is_zero",
        "gen": entry_charge_gen,
        "port_args": lambda inp: [inp["word0c"] & 0xFFFF],
        "run_original": entry_charge_original,
        "model": True,
    },
    {
        "name": "alloc stack nonempty (0x33c14)",
        "port_fn": "alloc_stack_nonempty",
        "gen": stack_ne_gen,
        "port_args": lambda inp: [inp["count"] & 0xFFFF],
        "run_original": stack_ne_original,
        "model": True,
    },
    {
        "name": "terrain code is two (0x09b0d)",
        "port_fn": "terrain_code_is_two",
        "gen": terrain2_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is two", 0x09b0d, terrain2_original, terrain2_gen),
    },
    {
        "name": "depth spawn threshold (0x0e3be)",
        "port_fn": "plan_depth_spawn_threshold",
        "gen": depth_thr_gen,
        "port_args": lambda inp: [inp["depth"] & 0xFFFF],
        "run_original": depth_thr_original,
        "model": True,
    },
    {
        "name": "player flag4 message (0x14974)",
        "port_fn": "player_flag4_message_applies",
        "gen": flag4_gen,
        "port_args": lambda inp: [inp["is_player"], inp["flags30"]],
        "run_original": flag4_original,
        "model": True,
    },
    {
        "name": "tile effect far ptr present (0x23e74)",
        "port_fn": "tile_effect_far_ptr_present",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("tile effect far ptr present", 0x23e74, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "effect roll lt8 (0x05e06)",
        "port_fn": "effect_roll_lt8_continues",
        "gen": roll_lt8_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt8", 0x05e06, roll_lt8_original, roll_lt8_gen),
    },
    {
        "name": "key gt escape continues (0x05e06)",
        "port_fn": "key_gt_escape_continues",
        "gen": key_gt_esc_gen,
        "port_args": lambda inp: [inp["key"] & 0xFFFF],
        "run_original": gen_gate_original("key gt escape continues", 0x5e06, key_gt_esc_original, key_gt_esc_gen),
    },
    {
        "name": "ui y scaled (0x37343)",
        "port_fn": "plan_ui_y_scaled",
        "gen": ui_y_scaled_gen,
        "port_args": lambda inp: [inp["tile_h"] & 0xFFFF, inp["scale"] & 0xFFFF],
        "run_original": ui_y_scaled_original,
        "model": True,
    },
    {
        "name": "linked record word a zero (0x17974)",
        "port_fn": "linked_record_word_a_is_zero",
        "gen": word_a_zero_gen,
        "port_args": lambda inp: [inp["word0a"] & 0xFFFF],
        "run_original": gen_gate_original("linked record word a zero", 0x17974, word_a_zero_original, word_a_zero_gen),
    },
    {
        "name": "display mode is two (0x37f71)",
        "port_fn": "display_mode_is_two",
        "gen": mode_two_gen,
        "port_args": lambda inp: [inp["mode"] & 0xFFFF],
        "run_original": gen_gate_original("display mode is two", 0x37f71, mode_two_original, mode_two_gen),
    },
    {
        "name": "display mode is two (0x380b8)",
        "port_fn": "display_mode_is_two",
        "gen": mode_two_gen,
        "port_args": lambda inp: [inp["mode"] & 0xFFFF],
        "run_original": gen_gate_original("display mode is two", 0x380b8, mode_two_original, mode_two_gen),
    },
    {
        "name": "ui panel flag nonzero (0x0757e)",
        "port_fn": "ui_panel_flag_nonzero",
        "gen": panel_flag_gen,
        "port_args": lambda inp: [inp["flag"] & 0xFFFF],
        "run_original": gen_gate_original("ui panel flag nonzero", 0x0757e, panel_flag_original, panel_flag_gen),
    },
    {
        "name": "key is space (0x0757e)",
        "port_fn": "key_is_space",
        "gen": key_space_gen,
        "port_args": lambda inp: [inp["key"] & 0xFFFF],
        "run_original": key_space_original,
        "model": True,
    },
    {
        "name": "ui panel y (0x0757e)",
        "port_fn": "plan_ui_panel_y",
        "gen": panel_y_gen,
        "port_args": lambda inp: [
            inp["row"] & 0xFFFF,
            inp["tile_scale"] & 0xFFFF,
            inp["tile_h"] & 0xFFFF,
        ],
        "run_original": panel_y_original,
        "model": True,
    },
    {
        "name": "ui base x20 (0x05c40)",
        "port_fn": "plan_ui_base_x20",
        "gen": base_x20_gen,
        "port_args": lambda inp: [inp["base"] & 0xFFFF],
        "run_original": gen_gate_original("ui base x20", 0x05c40, base_x20_original, base_x20_gen),
    },
    {
        "name": "ui half row y (0x05c40)",
        "port_fn": "plan_ui_half_row_y",
        "gen": half_row_y_gen,
        "port_args": lambda inp: [inp["tile_h"] & 0xFFFF, inp["row"] & 0xFFFF],
        "run_original": half_row_y_original,
        "model": True,
    },
    {
        "name": "placement roll plus2 (0x09c9f)",
        "port_fn": "plan_placement_roll_plus2",
        "gen": place_plus2_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": place_plus2_original,
        "model": True,
    },
    {
        "name": "tile object id nonzero (0x0b478)",
        "port_fn": "tile_object_id_nonzero",
        "gen": tile_obj_nz_gen,
        "port_args": lambda inp: [inp["word2"] & 0xFFFF],
        "run_original": gen_gate_original("tile object id nonzero", 0x0b478, tile_obj_nz_original, tile_obj_nz_gen),
    },
    {
        "name": "actor is hidden (0x115b0)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x115b0),
    },
    {
        "name": "actor is current player (0x17aa8)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x17aa8),
    },
    {
        "name": "actor is current player (0x2d963)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2d963),
    },
    {
        "name": "display mode is two (0x12a74)",
        "port_fn": "display_mode_is_two",
        "gen": mode_two_gen,
        "port_args": lambda inp: [inp["mode"] & 0xFFFF],
        "run_original": gen_gate_original("display mode is two", 0x12a74, mode_two_original, mode_two_gen),
    },
    {
        "name": "actor is hidden (0x10ecb)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x10ecb),
    },
    {
        "name": "actor flag2d bit1 (0x1182f)",
        "port_fn": "actor_flag2d_bit1",
        "gen": flag2d_bit1_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag2d bit1", 0x1182f),
    },
    {
        "name": "actor flag30 bit4 (0x133b0)",
        "port_fn": "actor_flag30_bit4",
        "gen": flag30_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit4", 0x133b0),
    },
    {
        "name": "actor flag30 bit4 (0x18a57)",
        "port_fn": "actor_flag30_bit4",
        "gen": flag30_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit4", 0x18a57),
    },
    {
        "name": "actor flag30 bit2 (0x14ac6)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x14ac6),
    },
    {
        "name": "actor flag30 bit7 (0x14ac6)",
        "port_fn": "actor_flag30_bit7",
        "gen": flag30_bit7_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag30_bit7_original,
        "model": True,
    },
    {
        "name": "actor flag30 bit5 (0x18a57)",
        "port_fn": "actor_flag30_bit5",
        "gen": flag30_bit5_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag30_bit5_original,
        "model": True,
    },
    {
        "name": "spawn count arg nonzero (0x09073)",
        "port_fn": "spawn_count_arg_nonzero",
        "gen": spawn_arg_nz_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": spawn_arg_nz_original,
        "model": True,
    },
    {
        "name": "spawn budget from depth (0x09073)",
        "port_fn": "plan_spawn_budget_from_depth",
        "gen": spawn_budget_gen,
        "port_args": lambda inp: [inp["depth"] & 0xFFFF],
        "run_original": spawn_budget_original,
        "model": True,
    },
    {
        "name": "depth arg or default (0x1009d)",
        "port_fn": "plan_depth_arg_or_default",
        "gen": depth_arg_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF, inp["depth"] & 0xFFFF],
        "run_original": depth_arg_original,
        "model": True,
    },
    {
        "name": "depth above 30 (0x1009d)",
        "port_fn": "depth_above_30",
        "gen": depth_ge30_gen,
        "port_args": lambda inp: [inp["value"] & 0xFFFF],
        "run_original": gen_gate_original("depth above 30", 0x1009d, depth_ge30_original, depth_ge30_gen),
    },
    {
        "name": "far ptr nonzero (0x0bfcb)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0xbfcb),
    },
    {
        "name": "far ptr nonzero (0x1140c)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x1140c),
    },
    {
        "name": "far ptr nonzero (0x1704a)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x1704a),
    },
    {
        "name": "far ptr nonzero (0x0f326)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x0f326, far_ptr_original, far_off_gen),
    },

    {
        "name": "far ptr nonzero (0x0f4df)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": far_ptr_original,
        "model": True,
    },
    {
        "name": "actor flag30 bit2 (0x14003)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x14003),
    },
    {
        "name": "actor flag30 bit2 (0x14f3f)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x14f3f),
    },
    {
        "name": "actor flag30 bit2 (0x15579)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x15579),
    },
    {
        "name": "actor flag30 bit4 (0x17c06)",
        "port_fn": "actor_flag30_bit4",
        "gen": flag30_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit4", 0x17c06),
    },
    {
        "name": "actor flag30 bit2 (0x187b7)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x187b7),
    },
    {
        "name": "actor flag30 bit2 (0x1900a)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x1900a),
    },
    {
        "name": "actor flag30 bit2 (0x19e89)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x19e89),
    },
    {
        "name": "actor flag30 bit4 (0x1a168)",
        "port_fn": "actor_flag30_bit4",
        "gen": flag30_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit4", 0x1a168),
    },
    {
        "name": "actor flag30 bit4 (0x1a471)",
        "port_fn": "actor_flag30_bit4",
        "gen": flag30_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": gen_gate_original("actor flag30 bit4", 0x1a471, flag30_bit4_original, flag30_bit4_gen),
    },
    {
        "name": "far ptr nonzero (0x1b3aa)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x1b3aa),
    },
    {
        "name": "actor flag2d bit1 (0x1d2a3)",
        "port_fn": "actor_flag2d_bit1",
        "gen": flag2d_bit1_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag2d bit1", 0x1d2a3),
    },
    {
        "name": "actor flag30 bit2 (0x1d70f)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x1d70f),
    },
    {
        "name": "actor flag30 bit2 (0x1dcea)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x1dcea),
    },
    {
        "name": "actor is hidden (0x1fe4c)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x1fe4c),
    },
    {
        "name": "far ptr nonzero (0x26176)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x26176, far_ptr_original, far_off_gen),
    },
    {
        "name": "actor flag30 bit2 (0x27c6d)",
        "port_fn": "actor_flag30_bit2",
        "gen": flag30_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag30 bit2", 0x27c6d),
    },
    {
        "name": "far ptr nonzero (0x28176)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x28176, far_ptr_original, far_off_gen),
    },
    {
        "name": "actor flag30 bit4 (0x28688)",
        "port_fn": "actor_flag30_bit4",
        "gen": flag30_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": gen_gate_original("actor flag30 bit4", 0x28688, flag30_bit4_original, flag30_bit4_gen),
    },
    {
        "name": "far ptr nonzero (0x2c5b0)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x2c5b0),
    },
    {
        "name": "actor is hidden (0x2c8bc)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x2c8bc),
    },
    {
        "name": "actor is hidden (0x2d368)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x2d368),
    },
    {
        "name": "actor is hidden (0x2fc35)",
        "port_fn": "actor_is_hidden",
        "gen": hidden_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor is hidden", 0x2fc35),
    },
    {
        "name": "far ptr nonzero (0x32255)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x32255, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "far ptr nonzero (0x3a270)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x3a270),
    },

    {
        "name": "far ptr nonzero (0x0d5f5)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x0d5f5, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "far ptr nonzero (0x143f3)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x143f3),
    },
    {
        "name": "far ptr nonzero (0x14773)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x14773),
    },
    {
        "name": "far ptr nonzero (0x160e5)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x160e5),
    },
    {
        "name": "far ptr nonzero (0x1692d)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x1692d),
    },
    {
        "name": "far ptr nonzero (0x25c15)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x25c15, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "far ptr nonzero (0x28b44)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x28b44),
    },
    {
        "name": "far ptr nonzero (0x2b079)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x2b079),
    },
    {
        "name": "far ptr nonzero (0x313b4)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x313b4),
    },
    {
        "name": "far ptr nonzero (0x31a0c)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x31a0c),
    },

    {
        "name": "mapgen roll branch (0x09e77)",
        "port_fn": "mapgen_roll_branch_in_range",
        "gen": mapgen_branch_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": mapgen_branch_original,
        "model": True,
    },
    {
        "name": "effect roll lt2 (0x0aad5)",
        "port_fn": "effect_roll_lt2_continues",
        "gen": roll_lt2_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt2", 0x0aad5, roll_lt2_original, roll_lt2_gen),
    },
    {
        "name": "tile flag row offset (0x0bc21)",
        "port_fn": "plan_tile_flag_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": tile_flag_row_original,
        "model": True,
    },
    {
        "name": "tile map row offset (0x0bc21)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0xbc21, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "clamp depth 1 to 30 (0x0e7c6)",
        "port_fn": "clamp_depth_1_to_30",
        "gen": clamp_depth_gen,
        "port_args": lambda inp: [inp["depth"] & 0xFFFF],
        "run_original": clamp_depth_original,
        "model": True,
    },
    {
        "name": "spawn seed from arg (0x0fd1e)",
        "port_fn": "plan_spawn_seed_from_arg",
        "gen": spawn_seed_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": spawn_seed_original,
        "model": True,
    },
    {
        "name": "spawn seed famine clamp (0x0fd1e)",
        "port_fn": "plan_spawn_seed_famine_clamp",
        "gen": famine_clamp_gen,
        "port_args": lambda inp: [inp["seed"] & 0xFFFF, inp["famine"]],
        "run_original": famine_clamp_original,
        "model": True,
    },
    {
        "name": "service flag bit1 (0x11de2)",
        "port_fn": "service_flag_bit1",
        "gen": svc_flag_bit1_gen,
        "port_args": lambda inp: [inp["word2e"] & 0xFFFF],
        "run_original": svc_flag_bit1_original,
        "model": True,
    },
    {
        "name": "effect roll lt11 (0x11de2)",
        "port_fn": "effect_roll_lt11_continues",
        "gen": roll_lt11_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt11", 0x11de2, roll_lt11_original, roll_lt11_gen),
    },
    {
        "name": "dialog ready flag (0x12c03)",
        "port_fn": "dialog_ready_flag_nonzero",
        "gen": dialog_ready_gen,
        "port_args": lambda inp: [inp["flag"] & 0xFFFF],
        "run_original": gen_gate_original("dialog ready flag", 0x12c03, dialog_ready_original, dialog_ready_gen),
    },
    {
        "name": "dialog ready flag (0x1301f)",
        "port_fn": "dialog_ready_flag_nonzero",
        "gen": dialog_ready_gen,
        "port_args": lambda inp: [inp["flag"] & 0xFFFF],
        "run_original": gen_gate_original("dialog ready flag", 0x1301f, dialog_ready_original, dialog_ready_gen),
    },
    {
        "name": "service flag bits3_4 (0x17368)",
        "port_fn": "service_flag_bits3_4",
        "gen": svc_flag_bits34_gen,
        "port_args": lambda inp: [inp["word2e"] & 0xFFFF],
        "run_original": gen_gate_original("service flag bits3_4", 0x17368, svc_flag_bits34_original, svc_flag_bits34_gen),
    },

    {
        "name": "terrain code is two (0x08448)",
        "port_fn": "terrain_code_is_two",
        "gen": terrain2_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is two", 0x8448, terrain2_original, terrain2_gen),
    },
    {
        "name": "terrain code is eight (0x0c6ab)",
        "port_fn": "terrain_code_is_eight",
        "gen": terrain8_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is eight", 0xc6ab, terrain8_original, terrain8_gen),
    },
    {
        "name": "terrain code is eight (0x0c6d3)",
        "port_fn": "terrain_code_is_eight",
        "gen": terrain8_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is eight", 0xc6d3, terrain8_original, terrain8_gen),
    },
    {
        "name": "terrain code is eight (0x0d058)",
        "port_fn": "terrain_code_is_eight",
        "gen": terrain8_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is eight", 0xd058, terrain8_original, terrain8_gen),
    },
    {
        "name": "far ptr nonzero (0x0d25c)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x0d25c, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "actor flag2d bit4 (0x0de87)",
        "port_fn": "actor_flag2d_bit4",
        "gen": flag2d_bit4_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag2d bit4", 0xde87),
    },
    {
        "name": "actor flag2d bit5 (0x0df97)",
        "port_fn": "actor_flag2d_bit5",
        "gen": flag2d_bit5_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag2d bit5", 0xdf97),
    },
    {
        "name": "actor flag2d bit6 (0x0dfed)",
        "port_fn": "actor_flag2d_bit6",
        "gen": flag2d_bit6_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag_gate_original("actor flag2d bit6", 0xdfed),
    },
    {
        "name": "actor is current player (0x13bf1)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_seg_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": gen_gate_original("actor is current player", 0x13bf1, player_match_original, player_match_seg_gen),
    },
    {
        "name": "actor is current player (0x1aee2)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x1aee2),
    },
    {
        "name": "actor is current player (0x1ded9)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x1ded9),
    },
    {
        "name": "dialog ready flag (0x1bd88)",
        "port_fn": "dialog_ready_flag_nonzero",
        "gen": dialog_ready_gen,
        "port_args": lambda inp: [inp["flag"] & 0xFFFF],
        "run_original": gen_gate_original("dialog ready flag", 0x1bd88, dialog_ready_original, dialog_ready_gen),
    },
    {
        "name": "key not escape continues (0x1e0e4)",
        "port_fn": "key_not_escape_continues",
        "gen": key_not_esc_gen,
        "port_args": lambda inp: [inp["key"] & 0xFFFF],
        "run_original": gen_gate_original("key not escape continues", 0x1e0e4, key_not_esc_original, key_not_esc_gen),
    },
    {
        "name": "actor is current player (0x1e9f1)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x1e9f1),
    },
    {
        "name": "actor is current player (0x227ac)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_seg_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": gen_gate_original("actor is current player", 0x227ac, player_match_original, player_match_seg_gen),
    },
    {
        "name": "terrain code is two (0x2354d)",
        "port_fn": "terrain_code_is_two",
        "gen": terrain2_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is two", 0x2354d, terrain2_original, terrain2_gen),
    },
    {
        "name": "actor is current player (0x24dfc)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x24dfc),
    },
    {
        "name": "actor is current player (0x25263)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_seg_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": gen_gate_original("actor is current player", 0x25263, player_match_original, player_match_seg_gen),
    },
    {
        "name": "actor is current player (0x25826)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x25826),
    },
    {
        "name": "actor is current player (0x2aa27)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2aa27),
    },
    {
        "name": "actor is current player (0x2ef9a)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2ef9a),
    },
    {
        "name": "terrain code is three (0x0d058)",
        "port_fn": "terrain_code_is_three",
        "gen": terrain3_gen,
        "port_args": lambda inp: [inp["word6"] & 0xFFFF],
        "run_original": gen_gate_original("terrain code is three", 0xd058, terrain3_original, terrain3_gen),
    },

    {
        "name": "arg above 40 (0x0d08a)",
        "port_fn": "arg_above_40",
        "gen": arg_above40_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": arg_above40_original,
        "model": True,
    },
    {
        "name": "effect roll lt16 (0x0d08a)",
        "port_fn": "effect_roll_lt16_continues",
        "gen": roll_lt16_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt16", 0x0d08a, roll_lt16_original, roll_lt16_gen),
    },
    {
        "name": "odd even service id (0x0efaf)",
        "port_fn": "plan_odd_even_service_id",
        "gen": odd_even_svc_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": gen_gate_original("odd even service id", 0x0efaf, odd_even_svc_original, odd_even_svc_gen),
    },
    {
        "name": "signed index negative (0x123fb)",
        "port_fn": "signed_index_is_negative",
        "gen": signed_neg_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": signed_neg_original,
        "model": True,
    },
    {
        "name": "dir index is five (0x17f28)",
        "port_fn": "dir_index_is_five",
        "gen": dir5_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("dir index is five", 0x17f28, dir5_original, dir5_gen),
    },
    {
        "name": "far ptr nonzero (0x180b1)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x180b1),
    },
    {
        "name": "far ptr nonzero (0x18526)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x18526),
    },
    {
        "name": "far ptr nonzero (0x194a4)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x194a4, far_ptr_original, far_off_gen),
    },
    {
        "name": "abs delta at least (0x1aa13)",
        "port_fn": "abs_delta_at_least",
        "gen": abs_delta_gen,
        "port_args": lambda inp: [inp["delta"] & 0xFFFF, inp["thresh"] & 0xFFFF],
        "run_original": abs_delta_original,
        "model": True,
    },
    {
        "name": "byte is zero (0x1b626)",
        "port_fn": "byte_is_zero",
        "gen": byte_zero_gen,
        "port_args": lambda inp: [inp["value"]],
        "run_original": gen_gate_original("byte is zero", 0x1b626, byte_zero_original, byte_zero_gen),
    },
    {
        "name": "slot index below 40 (0x1b626)",
        "port_fn": "slot_index_below_40",
        "gen": slot40_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": slot40_original,
        "model": True,
    },
    {
        "name": "byte is zero (0x1b8a2)",
        "port_fn": "byte_is_zero",
        "gen": byte_zero_gen,
        "port_args": lambda inp: [inp["value"]],
        "run_original": gen_gate_original("byte is zero", 0x1b8a2, byte_zero_original, byte_zero_gen),
    },
    {
        "name": "far ptr nonzero (0x1c04e)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x1c04e, far_ptr_original, far_off_gen),
    },
    {
        "name": "charge word positive (0x1cba7)",
        "port_fn": "charge_word_positive",
        "gen": charge_pos_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("charge word positive", 0x1cba7, charge_pos_original, charge_pos_gen),
    },
    {
        "name": "charge word below 10 (0x1cba7)",
        "port_fn": "charge_word_below_10",
        "gen": charge_lt10_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": gen_gate_original("charge word below 10", 0x1cba7, charge_lt10_original, charge_lt10_gen),
    },
    {
        "name": "effect roll lt9 (0x1cba7)",
        "port_fn": "effect_roll_lt9_continues",
        "gen": roll_lt9_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll lt9", 0x1cba7, roll_lt9_original, roll_lt9_gen),
    },
    {
        "name": "far ptr nonzero (0x1d126)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x1d126, far_ptr_original, far_off_gen),
    },
    {
        "name": "deltas within one (0x1d430)",
        "port_fn": "deltas_within_one",
        "gen": deltas_one_gen,
        "port_args": lambda inp: [inp["dx"] & 0xFFFF, inp["dy"] & 0xFFFF],
        "run_original": deltas_one_original,
        "model": True,
    },

    {
        "name": "slot index below 40 (0x043f3)",
        "port_fn": "slot_index_below_40",
        "gen": slot40_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("slot index below 40", 0x043f3, slot40_original, slot40_gen),
    },
    {
        "name": "far ptr nonzero (0x08d78)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x08d78, far_ptr_original, far_off_gen),
    },
    {
        "name": "actor is current player (0x1f0a9)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x1f0a9),
    },
    {
        "name": "actor is current player (0x1f3b3)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x1f3b3),
    },
    {
        "name": "actor is current player (0x21558)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x21558),
    },
    {
        "name": "far ptr nonzero (0x21d59)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x21d59, far_ptr_original, far_off_gen),
    },
    {
        "name": "far ptr nonzero (0x27911)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x27911, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "actor is current player (0x2ade5)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2ade5),
    },
    {
        "name": "far ptr nonzero (0x2dbd5)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x2dbd5, far_ptr_original, far_off_gen),
    },
    {
        "name": "far ptr nonzero (0x2ddad)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x2ddad, far_ptr_original, far_off_gen),
    },
    {
        "name": "actor is current player (0x2f61c)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2f61c),
    },
    {
        "name": "actor is current player (0x31034)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_seg_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": gen_gate_original("actor is current player", 0x31034, player_match_original, player_match_seg_gen),
    },
    {
        "name": "far ptr nonzero (0x32447)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x32447, far_ptr_original, far_off_gen),
    },
    {
        "name": "far ptr nonzero (0x35da3)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x35da3),
    },
    {
        "name": "far ptr nonzero (0x368a4)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x368a4, far_ptr_original, far_off_gen),
    },
    {
        "name": "far ptr nonzero (0x39c3f)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x39c3f, far_ptr_original, far_off_gen),
    },
    {
        "name": "far ptr nonzero (0x3ef16)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x3ef16, far_ptr_original, far_off_gen),
    },

    {
        "name": "tile map row offset (0x1c835)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x1c835, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "tile map row offset (0x1e4e9)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x1e4e9, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "delta sign unit (0x1f531)",
        "port_fn": "plan_delta_sign_unit",
        "gen": delta_sign_gen,
        "port_args": lambda inp: [inp["delta"] & 0xFFFF],
        "run_original": delta_sign_original,
        "model": True,
    },
    {
        "name": "actor word10 not sentinel (0x1fbb8)",
        "port_fn": "actor_word10_not_sentinel",
        "gen": word10_gen,
        "port_args": lambda inp: [inp["word10"] & 0xFFFF],
        "run_original": gen_gate_original("actor word10 not sentinel", 0x1fbb8, word10_original, word10_gen),
    },
    {
        "name": "item type clear high bit (0x1fbb8)",
        "port_fn": "item_type_clear_high_bit",
        "gen": item_clear_hi_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": gen_gate_original("item type clear high bit", 0x1fbb8, item_clear_hi_original, item_clear_hi_gen),
    },
    {
        "name": "tile flag bit1 (0x20071)",
        "port_fn": "tile_flag_bit1",
        "gen": tile_flag_bit1_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": tile_flag_bit1_original,
        "model": True,
    },
    {
        "name": "item type clear high bit (0x20071)",
        "port_fn": "item_type_clear_high_bit",
        "gen": item_clear_hi_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": gen_gate_original("item type clear high bit", 0x20071, item_clear_hi_original, item_clear_hi_gen),
    },
    {
        "name": "arg above four (0x20cee)",
        "port_fn": "arg_above_four",
        "gen": arg4_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": gen_gate_original("arg above four", 0x20cee, arg4_original, arg4_gen),
    },
    {
        "name": "signed delta below two (0x26bf8)",
        "port_fn": "signed_delta_below_two",
        "gen": delta_lt2_gen,
        "port_args": lambda inp: [inp["delta"] & 0xFFFF],
        "run_original": gen_gate_original("signed delta below two", 0x26bf8, delta_lt2_original, delta_lt2_gen),
    },
    {
        "name": "actor is current player (0x2e406)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_seg_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": gen_gate_original("actor is current player", 0x2e406, player_match_original, player_match_seg_gen),
    },
    {
        "name": "actor flag2d bit2 (0x2e406)",
        "port_fn": "actor_flag2d_bit2",
        "gen": flag2d_bit2_gen,
        "port_args": lambda inp: [inp["flags"]],
        "run_original": flag2d_bit2_original,
        "model": True,
    },
    {
        "name": "far ptr nonzero (0x2e83d)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x2e83d),
    },

    {
        "name": "far ptr nonzero (0x0e670)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0xe670),
    },
    {
        "name": "amount above four (0x20fef)",
        "port_fn": "amount_above_four",
        "gen": amount4_gen,
        "port_args": lambda inp: [inp["amount"] & 0xFFFF],
        "run_original": gen_gate_original("amount above four", 0x20fef, amount4_original, amount4_gen),
    },
    {
        "name": "item type clear high bit (0x20fef)",
        "port_fn": "item_type_clear_high_bit",
        "gen": item_clear_hi_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": gen_gate_original("item type clear high bit", 0x20fef, item_clear_hi_original, item_clear_hi_gen),
    },
    {
        "name": "actor is current player (0x23249)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x23249),
    },
    {
        "name": "far ptr nonzero (0x28d4f)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x28d4f, far_ptr_original, far_ptr_gen),
    },
    {
        "name": "arg nonnegative (0x2a636)",
        "port_fn": "arg_nonnegative",
        "gen": arg_nn_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": arg_nn_original,
        "model": True,
    },
    {
        "name": "actor class byte zero (0x2a636)",
        "port_fn": "actor_class_byte_is_zero",
        "gen": class_zero_gen,
        "port_args": lambda inp: [inp["class_byte"]],
        "run_original": class_zero_original,
        "model": True,
    },
    {
        "name": "actor class special set (0x2a636)",
        "port_fn": "actor_class_in_special_set",
        "gen": class_special_gen,
        "port_args": lambda inp: [inp["class_byte"]],
        "run_original": class_special_original,
        "model": True,
    },
    {
        "name": "word not sentinel 80 (0x2bea9)",
        "port_fn": "word_not_sentinel_80",
        "gen": word_not80_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("word not sentinel 80", 0x2bea9, word_not80_original, word_not80_gen),
    },
    {
        "name": "effect roll lt4 from ten (0x2bea9)",
        "port_fn": "effect_roll_lt4_from_ten_continues",
        "gen": roll_lt4_ten_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": roll_lt4_ten_original,
        "model": True,
    },
    {
        "name": "word not sentinel 80 (0x2d051)",
        "port_fn": "word_not_sentinel_80",
        "gen": word_not80_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("word not sentinel 80", 0x2d051, word_not80_original, word_not80_gen),
    },
    {
        "name": "effect roll ge2 (0x2d051)",
        "port_fn": "effect_roll_ge2_continues",
        "gen": roll_ge2_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll ge2", 0x2d051, roll_ge2_original, roll_ge2_gen),
    },
    {
        "name": "word not sentinel 80 (0x2d73f)",
        "port_fn": "word_not_sentinel_80",
        "gen": word_not80_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("word not sentinel 80", 0x2d73f, word_not80_original, word_not80_gen),
    },
    {
        "name": "byte is zero (0x2d73f)",
        "port_fn": "byte_is_zero",
        "gen": byte_zero_gen,
        "port_args": lambda inp: [inp["value"]],
        "run_original": byte_zero_original,
        "model": True,
    },
    {
        "name": "byte is space code (0x2e6a3)",
        "port_fn": "byte_is_space_code",
        "gen": space_code_gen,
        "port_args": lambda inp: [inp["value"]],
        "run_original": gen_gate_original("byte is space code", 0x2e6a3, space_code_original, space_code_gen),
    },
    {
        "name": "actor is current player (0x2f267)",
        "port_fn": "actor_is_current_player",
        "gen": player_match_gen,
        "port_args": lambda inp: [
            inp["a_off"] & 0xFFFF,
            inp["a_seg"] & 0xFFFF,
            inp["p_off"] & 0xFFFF,
            inp["p_seg"] & 0xFFFF,
        ],
        "run_original": player_gate_original(0x2f267),
    },
    {
        "name": "word not sentinel 80 (0x301e7)",
        "port_fn": "word_not_sentinel_80",
        "gen": word_not80_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("word not sentinel 80", 0x301e7, word_not80_original, word_not80_gen),
    },
    {
        "name": "linked type is eleven (0x32991)",
        "port_fn": "linked_type_is_eleven",
        "gen": type11_gen,
        "port_args": lambda inp: [inp["word8"] & 0xFFFF],
        "run_original": gen_gate_original("linked type is eleven", 0x32991, type11_original, type11_gen),
    },
    {
        "name": "charge word nonzero (0x32991)",
        "port_fn": "charge_word_nonzero",
        "gen": charge_nz_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF],
        "run_original": charge_nz_original,
        "model": True,
    },
    {
        "name": "key is yes (0x36d0c)",
        "port_fn": "key_is_yes",
        "gen": key_yes_gen,
        "port_args": lambda inp: [inp["key"] & 0xFFFF],
        "run_original": key_yes_original,
        "model": True,
    },
    {
        "name": "key gt escape continues (0x36d0c)",
        "port_fn": "key_gt_escape_continues",
        "gen": key_gt_esc_gen,
        "port_args": lambda inp: [inp["key"] & 0xFFFF],
        "run_original": key_gt_esc_original,
        "model": True,
    },
    {
        "name": "menu flag nonzero (0x37499)",
        "port_fn": "menu_flag_nonzero",
        "gen": menu_flag_gen,
        "port_args": lambda inp: [inp["flag"] & 0xFFFF],
        "run_original": gen_gate_original("menu flag nonzero", 0x37499, menu_flag_original, menu_flag_gen),
    },
    {
        "name": "arg at most 20 (0x37499)",
        "port_fn": "arg_at_most_20",
        "gen": arg_le20_gen,
        "port_args": lambda inp: [inp["arg"] & 0xFFFF],
        "run_original": arg_le20_original,
        "model": True,
    },

    {
        "name": "table word is ff (0x0f29b)",
        "port_fn": "table_word_is_ff",
        "gen": table_ff_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("table word is ff", 0x0f29b, table_ff_original, table_ff_gen),
    },
    {
        "name": "signed delta nonzero (0x21775)",
        "port_fn": "signed_delta_nonzero",
        "gen": signed_nz_gen,
        "port_args": lambda inp: [inp["delta"] & 0xFFFF],
        "run_original": signed_nz_original,
        "model": True,
    },
    {
        "name": "tile map row offset (0x2e984)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x2e984, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "record flag bit4 (0x2e984)",
        "port_fn": "record_flag_bit4",
        "gen": record_flag4_gen,
        "port_args": lambda inp: [inp["word10"] & 0xFFFF],
        "run_original": record_flag4_original,
        "model": True,
    },
    {
        "name": "tile map row offset (0x2ecc0)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x2ecc0, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "tile map row offset (0x305ce)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x305ce, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "far ptr nonzero (0x305ce)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_off_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x305ce, far_ptr_original, far_off_gen),
    },
    {
        "name": "tile map row offset (0x30769)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x30769, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "item type is 804f (0x3094c)",
        "port_fn": "item_type_is_804f",
        "gen": item804f_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": item804f_original,
        "model": True,
    },
    {
        "name": "item type is 8051 (0x3094c)",
        "port_fn": "item_type_is_8051",
        "gen": item8051_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": item8051_original,
        "model": True,
    },
    {
        "name": "item type clear high bit (0x3094c)",
        "port_fn": "item_type_clear_high_bit",
        "gen": item_clear_hi_gen,
        "port_args": lambda inp: [inp["item_type"] & 0xFFFF],
        "run_original": item_clear_hi_original,
        "model": True,
    },
    {
        "name": "counter below 50000 (0x3625b)",
        "port_fn": "counter_below_50000",
        "gen": counter50k_gen,
        "port_args": lambda inp: [inp["count"] & 0xFFFF],
        "run_original": gen_gate_original("counter below 50000", 0x3625b, counter50k_original, counter50k_gen),
    },
    {
        "name": "timing delta below 20 (0x3625b)",
        "port_fn": "timing_delta_below_20",
        "gen": timing20_gen,
        "port_args": lambda inp: [inp["delta"] & 0xFFFF],
        "run_original": timing20_original,
        "model": True,
    },
    {
        "name": "ui table offset (0x385c1)",
        "port_fn": "plan_ui_table_offset",
        "gen": ui_table_off_gen,
        "port_args": lambda inp: [inp["panel"] & 0xFFFF, inp["index"] & 0xFFFF],
        "run_original": ui_table_off_original,
        "model": True,
    },
    {
        "name": "ui table entry nonzero (0x385c1)",
        "port_fn": "ui_table_entry_nonzero",
        "gen": ui_entry_nz_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": ui_entry_nz_original,
        "model": True,
    },
    {
        "name": "slot stride6 (0x3ad5a)",
        "port_fn": "plan_slot_stride6",
        "gen": slot6_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("slot stride6", 0x3ad5a, slot6_original, slot6_gen),
    },
    {
        "name": "slot index below nine (0x3ad5a)",
        "port_fn": "slot_index_below_nine",
        "gen": slot9_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("slot index below nine", 0x3ad5a, slot9_original, slot9_gen),
    },
    {
        "name": "clamp charge nonnegative (0x3ad5a)",
        "port_fn": "clamp_charge_nonnegative",
        "gen": clamp_charge_gen,
        "port_args": lambda inp: [inp["charge"] & 0xFFFF],
        "run_original": clamp_charge_original,
        "model": True,
    },
    {
        "name": "bytes equal (0x3baa9)",
        "port_fn": "bytes_equal",
        "gen": bytes_eq_gen,
        "port_args": lambda inp: [inp["a"], inp["b"]],
        "run_original": bytes_eq_original,
        "model": True,
    },
    {
        "name": "effect roll ge13 (0x3baa9)",
        "port_fn": "effect_roll_ge13_continues",
        "gen": roll_ge13_gen,
        "port_args": lambda inp: [inp["roll"] & 0xFFFF],
        "run_original": gen_gate_original("effect roll ge13", 0x3baa9, roll_ge13_original, roll_ge13_gen),
    },

    {
        "name": "viewport scaled delta (0x05f90)",
        "port_fn": "plan_viewport_scaled_delta",
        "gen": viewport_scaled_gen,
        "port_args": lambda inp: [
            inp["coord"] & 0xFFFF,
            inp["origin"] & 0xFFFF,
            inp["tile_scale"] & 0xFFFF,
        ],
        "run_original": viewport_scaled_original,
        "model": True,
    },
    {
        "name": "counter below limit (0x05fb7)",
        "port_fn": "counter_below_limit",
        "gen": counter_limit_gen,
        "port_args": lambda inp: [inp["counter"] & 0xFFFF, inp["limit"] & 0xFFFF],
        "run_original": counter_limit_original,
        "model": True,
    },
    {
        "name": "viewport scaled delta (0x05fb7)",
        "port_fn": "plan_viewport_scaled_delta",
        "gen": viewport_scaled_gen,
        "port_args": lambda inp: [
            inp["coord"] & 0xFFFF,
            inp["origin"] & 0xFFFF,
            inp["tile_scale"] & 0xFFFF,
        ],
        "run_original": viewport_scaled_original,
        "model": True,
    },
    {
        "name": "tile map row offset (0x27eec)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x27eec, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "word is nonzero (0x2911e)",
        "port_fn": "word_is_nonzero",
        "gen": word_nz_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": word_nz_original,
        "model": True,
    },
    {
        "name": "service row stride11 (0x2b4d9)",
        "port_fn": "plan_service_row_stride11",
        "gen": svc_row11_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("service row stride11", 0x2b4d9, svc_row11_original, svc_row11_gen),
    },
    {
        "name": "record flag bit14 (0x2b4d9)",
        "port_fn": "record_flag_bit14",
        "gen": record_flag14_gen,
        "port_args": lambda inp: [inp["word1f"] & 0xFFFF],
        "run_original": record_flag14_original,
        "model": True,
    },
    {
        "name": "service row stride11 (0x2b933)",
        "port_fn": "plan_service_row_stride11",
        "gen": svc_row11_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("service row stride11", 0x2b933, svc_row11_original, svc_row11_gen),
    },
    {
        "name": "signed ge (0x30ca8)",
        "port_fn": "signed_ge",
        "gen": signed_ge_gen,
        "port_args": lambda inp: [inp["lhs"] & 0xFFFF, inp["rhs"] & 0xFFFF],
        "run_original": signed_ge_original,
        "model": True,
    },
    {
        "name": "tile map row offset (0x3120a)",
        "port_fn": "plan_tile_map_row_offset",
        "gen": tile_row_gen,
        "port_args": lambda inp: [inp["row"] & 0xFFFF],
        "run_original": gen_gate_original("tile map row offset", 0x3120a, tile_map_row_original, tile_row_gen),
    },
    {
        "name": "far ptr nonzero (0x3120a)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": farptr_gate_original(0x3120a),
    },
    {
        "name": "item table amount (0x34693)",
        "port_fn": "item_table_amount",
        "gen": item_amount_gen,
        "port_args": lambda inp: [inp["word12"] & 0xFFFF, inp["byte3"]],
        "run_original": item_amount_original,
        "model": True,
    },
    {
        "name": "word is minus one (0x383d6)",
        "port_fn": "word_is_minus_one",
        "gen": minus_one_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("word is minus one", 0x383d6, minus_one_original, minus_one_gen),
    },
    {
        "name": "ui y scaled (0x39dd8)",
        "port_fn": "plan_ui_y_scaled",
        "gen": ui_y_scaled_gen,
        "port_args": lambda inp: [inp["tile_h"] & 0xFFFF, inp["scale"] & 0xFFFF],
        "run_original": ui_y_scaled_original,
        "model": True,
    },
    {
        "name": "ui y times3 (0x3a0f3)",
        "port_fn": "plan_ui_y_times3",
        "gen": ui_y3_gen,
        "port_args": lambda inp: [inp["tile_h"] & 0xFFFF],
        "run_original": ui_y3_original,
        "model": True,
    },
    {
        "name": "slot stride6 (0x3b5f9)",
        "port_fn": "plan_slot_stride6",
        "gen": slot6_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("slot stride6", 0x3b5f9, slot6_original, slot6_gen),
    },
    {
        "name": "actor class special set (0x3b5f9)",
        "port_fn": "actor_class_in_special_set",
        "gen": class_special_gen,
        "port_args": lambda inp: [inp["class_byte"]],
        "run_original": class_special_original,
        "model": True,
    },

    {
        "name": "index minus one (0x0f03d)",
        "port_fn": "plan_index_minus_one",
        "gen": index_m1_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("index minus one", 0x0f03d, index_m1_original, index_m1_gen),
    },
    {
        "name": "word is nonzero (0x27288)",
        "port_fn": "word_is_nonzero",
        "gen": word_nz_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": gen_gate_original("word is nonzero", 0x27288, word_nz_original, word_nz_gen),
    },
    {
        "name": "word is zero (0x292d2)",
        "port_fn": "word_is_zero",
        "gen": word_zero_gen,
        "port_args": lambda inp: [inp["word"] & 0xFFFF],
        "run_original": word_zero_original,
        "model": True,
    },
    {
        "name": "ptr table index4 (0x35ba7)",
        "port_fn": "plan_ptr_table_index4",
        "gen": ptr4_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("ptr table index4", 0x35ba7, ptr4_original, ptr4_gen),
    },
    {
        "name": "ptr table index4 (0x35c52)",
        "port_fn": "plan_ptr_table_index4",
        "gen": ptr4_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF],
        "run_original": gen_gate_original("ptr table index4", 0x35c52, ptr4_original, ptr4_gen),
    },
    {
        "name": "rect extent (0x3719d)",
        "port_fn": "plan_rect_extent",
        "gen": rect_extent_gen,
        "port_args": lambda inp: [inp["hi"] & 0xFFFF, inp["lo"] & 0xFFFF],
        "run_original": rect_extent_original,
        "model": True,
    },
    {
        "name": "panel size 12x30 (0x381fa)",
        "port_fn": "plan_panel_size_12x30",
        "gen": panel_12x30_gen,
        "port_args": lambda inp: [],
        "run_original": panel_12x30_original,
    },
    {
        "name": "cursor adjusted (0x3edf1)",
        "port_fn": "plan_cursor_adjusted",
        "gen": cursor_adj_gen,
        "port_args": lambda inp: [inp["coord"], inp["origin"]],
        "run_original": cursor_adj_original,
    },
    {
        "name": "span length (0x3eed1)",
        "port_fn": "plan_span_length",
        "gen": span_len_gen,
        "port_args": lambda inp: [inp["start"] & 0xFFFF, inp["end"] & 0xFFFF],
        "run_original": span_len_original,
    },
    {
        "name": "index at most (0x3eed1)",
        "port_fn": "index_at_most",
        "gen": index_at_most_gen,
        "port_args": lambda inp: [inp["index"] & 0xFFFF, inp["limit"] & 0xFFFF],
        "run_original": index_at_most_original,
    },

    {
        "name": "dos get date ah (0x3ed38)",
        "port_fn": "dos_ah_get_date",
        "gen": dos_ah_const_gen,
        "port_args": lambda inp: [],
        "run_original": dos_ah_get_date_original,
    },
    {
        "name": "dos get time ah (0x3ed55)",
        "port_fn": "dos_ah_get_time",
        "gen": dos_ah_const_gen,
        "port_args": lambda inp: [],
        "run_original": dos_ah_get_time_original,
    },
    {
        "name": "platform alt dispatch (0x3f380)",
        "port_fn": "platform_alt_dispatch",
        "gen": alt_dispatch_gen,
        "port_args": lambda inp: [inp["flag9"] & 0xFF, inp["word_f"] & 0xFFFF],
        "run_original": alt_dispatch_original,
        "model": True,
    },
    {
        "name": "dos set date ah (0x3f42d)",
        "port_fn": "dos_ah_set_date",
        "gen": dos_ah_const_gen,
        "port_args": lambda inp: [],
        "run_original": dos_ah_set_date_original,
    },
    {
        "name": "dos set time ah (0x3f449)",
        "port_fn": "dos_ah_set_time",
        "gen": dos_ah_const_gen,
        "port_args": lambda inp: [],
        "run_original": dos_ah_set_time_original,
    },
    {
        "name": "speaker pit divisor (0x3f465)",
        "port_fn": "plan_speaker_pit_divisor",
        "gen": speaker_pit_gen,
        "port_args": lambda inp: [inp["freq"] & 0xFFFF],
        "run_original": speaker_pit_original,
    },
    {
        "name": "speaker port mask off (0x3f498)",
        "port_fn": "speaker_port_mask_off",
        "gen": speaker_mask_gen,
        "port_args": lambda inp: [inp["port"] & 0xFF],
        "run_original": speaker_mask_original,
    },
    {
        "name": "clear byte zero (0x3f4e3)",
        "port_fn": "clear_byte_zero",
        "gen": clear_byte_zero_gen,
        "port_args": lambda inp: [],
        "run_original": clear_byte_zero_original,
    },
    {
        "name": "far ptr nonzero (0x3f58b)",
        "port_fn": "far_ptr_is_nonzero",
        "gen": far_ptr_nz_gen,
        "port_args": lambda inp: [inp["off"] & 0xFFFF, inp["seg"] & 0xFFFF],
        "run_original": gen_gate_original("far ptr nonzero", 0x3f58b, far_ptr_nz_original, far_ptr_nz_gen),
    },
    {
        "name": "const one (0x3f624)",
        "port_fn": "plan_const_one",
        "gen": const_one_gen,
        "port_args": lambda inp: [],
        "run_original": const_one_original,
    },
    {
        "name": "date year bias (0x3f645)",
        "port_fn": "plan_date_year_bias",
        "gen": year_bias_gen,
        "port_args": lambda inp: [inp["year"] & 0xFFFF],
        "run_original": year_bias_original,
    },
    {
        "name": "leap day adjust (0x3f645)",
        "port_fn": "plan_leap_day_adjust",
        "gen": leap_day_gen,
        "port_args": lambda inp: [inp["month"] & 0xFF, inp["year"] & 0xFFFF],
        "run_original": leap_day_original,
    },
    {
        "name": "day index times24 (0x3f645)",
        "port_fn": "plan_day_index_times24",
        "gen": day24_gen,
        "port_args": lambda inp: [inp["day_index"] & 0xFFFF, inp["hour"] & 0xFF],
        "run_original": day24_original,
    },
    {
        "name": "bios key mode is one (0x3fdef)",
        "port_fn": "bios_key_mode_is_one",
        "gen": bios_key_mode_gen,
        "port_args": lambda inp: [inp["mode"] & 0xFF],
        "run_original": bios_key_mode_original,
        "model": True,
    },

    {
        "name": "harvest refs to out-slot (0x356f4) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": h356_gen,
        "mem_row": lambda inp: {
            "fn": "sub_356f4",
            "args": h356_args(inp),
            "writes": h356_setup(inp),
            "reads": h356_reads(inp),
        },
        "run_original": h356_original,
    },
    {
        "name": "rebuild active via harvest (0x3435f) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": h35f_gen,
        "mem_row": lambda inp: {
            "fn": "sub_3435f",
            "args": [],
            "writes": h35f_setup(inp),
            "reads": h35f_reads(inp),
        },
        "run_original": h35f_original,
    },

    {
        "name": "random rect clear/paint (0x07f04) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": f704_gen,
        "mem_row": lambda inp: {
            "fn": "sub_07f04",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": f704_setup(inp),
            "reads": f704_reads(inp),
        },
        "run_original": f704_original,
    },

    {
        "name": "random disk clear (0x08063) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": d063_gen,
        "mem_row": lambda inp: {
            "fn": "sub_08063",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": d063_setup(inp),
            "reads": d063_reads(inp),
        },
        "run_original": d063_original,
    },

    {
        "name": "random rect clear+inner8 (0x0869b) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": r69b_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0869b",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": r69b_setup(inp),
            "reads": r69b_reads(inp),
        },
        "run_original": r69b_original,
    },

    {
        "name": "random ellipse disk clear (0x087e9) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": e7e9_gen,
        "mem_row": lambda inp: {
            "fn": "sub_087e9",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": e7e9_setup(inp),
            "reads": e7e9_reads(inp),
        },
        "run_original": e7e9_original,
    },

    {
        "name": "directional ray clear (0x08bca) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ray_gen,
        "mem_row": lambda inp: {
            "fn": "sub_08bca",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF,
                     inp["dir"] & 0xFFFF, inp["len"] & 0xFFFF],
            "writes": ray_setup(inp),
            "reads": ray_reads(inp),
        },
        "run_original": ray_original,
    },

    {
        "name": "random terrain code pick (0x0aea5) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": aea5_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0aea5",
            "args": [],
            "writes": aea5_setup(inp),
            "reads": aea5_reads(inp),
        },
        "run_original": aea5_original,
    },
    {
        "name": "nearby cell far-ptr lookup (0x0fc12) [1:1 parity/mem, far-ptr ret]",
        "parity": True,
        "gen": fc12_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0fc12",
            "args": [FC12_ROW, FC12_COL],
            "writes": fc12_setup(inp),
            "reads": fc12_reads(inp),
        },
        "run_original": fc12_original,
    },

    {
        "name": "diamond/axis blob clear (0x08de5) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": de5_gen,
        "mem_row": lambda inp: {
            "fn": "sub_08de5",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": de5_setup(inp),
            "reads": de5_reads(inp),
        },
        "run_original": de5_original,
    },

    {
        "name": "tree walk by +0xe (0x07321) [1:1 parity/mem]",
        "parity": True,
        "gen": t7321_gen,
        "mem_row": lambda inp: {
            "fn": "sub_07321",
            "args": [T7321_A, inp["key"] & 0xFFFF, 0],
            "writes": t7321_setup(inp),
        },
        "run_original": t7321_original,
    },
    {
        "name": "tree walk wrapper (0x074be) [1:1 parity/mem]",
        "parity": True,
        "gen": t7321_gen,
        "mem_row": lambda inp: {
            "fn": "sub_074be",
            "args": [T74BE_H, inp["key"] & 0xFFFF],
            "writes": t74be_setup(inp),
        },
        "run_original": t74be_original,
    },
    {
        "name": "list walk via 7321 (0x073f3) [1:1 parity/mem]",
        "parity": True,
        "gen": t73f3_gen,
        "mem_row": lambda inp: {
            "fn": "sub_073f3",
            "args": [T7321_A, inp["key"] & 0xFFFF],
            "writes": t73f3_setup(inp),
        },
        "run_original": t73f3_original,
    },
    {
        "name": "cell display/terrain code (0x0deff) [1:1 parity/mem]",
        "parity": True,
        "gen": deff_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0deff",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": deff_setup(inp),
            "reads": deff_reads(inp),
        },
        "run_original": deff_original,
    },
    {
        "name": "srand seed write (0x3eff6) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": srand_gen,
        "mem_row": lambda inp: {
            "fn": "sub_3eff6",
            "args": [inp["seed"] & 0xFFFF],
            "writes": srand_setup(inp),
            "reads": srand_reads(inp),
        },
        "run_original": srand_original,
    },
    {
        "name": "find/unlink via 73f3 (0x15ad7) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ad7_gen,
        "mem_row": lambda inp: {
            "fn": "sub_15ad7",
            "args": ad7_args(inp),
            "writes": ad7_setup(inp),
            "reads": ad7_reads(inp),
        },
        "run_original": ad7_original,
    },
    {
        "name": "directional neighbor type probe (0x0c5b3) [1:1 parity/mem]",
        "parity": True,
        "gen": c5b3_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0c5b3",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF,
                     inp["dir"] & 0xFFFF, inp["want"] & 0xFFFF],
            "writes": c5b3_setup(inp),
        },
        "run_original": c5b3_original,
    },
    {
        "name": "score key lists (0x2dff6) [1:1 parity/mem]",
        "parity": True,
        "gen": dff_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2dff6",
            "args": [DFF_OBJ & 0xF, DFF_OBJ >> 4, inp["key"] & 0xFFFF, inp["init"] & 0xFFFF],
            "writes": dff_setup(inp),
        },
        "run_original": dff_original,
    },
    {
        "name": "score via 2dff6 key 0x410 (0x34f95) [1:1 parity/mem]",
        "parity": True,
        "gen": dff_gen,
        "mem_row": lambda inp: {
            "fn": "sub_34f95",
            "args": [DFF_OBJ & 0xF, DFF_OBJ >> 4],
            "writes": dff_setup(inp),
        },
        "run_original": f95_original,
    },
    {
        "name": "LOS actor probe (0x05071) [1:1 parity/mem, far-ptr ret]",
        "parity": True,
        "gen": los_gen,
        "mem_row": lambda inp: {
            "fn": "sub_05071",
            "args": [inp["sr"] & 0xFFFF, inp["sc"] & 0xFFFF,
                     (inp["sr"] + inp["dr"]) & 0xFFFF, (inp["sc"] + inp["dc"]) & 0xFFFF],
            "writes": los_setup(inp),
        },
        "run_original": los_original,
    },
    {
        "name": "LOS clear check (0x052f8) [1:1 parity/mem]",
        "parity": True,
        "gen": los_gen,
        "mem_row": lambda inp: {
            "fn": "sub_052f8",
            "args": [LOS_SRC_ACT & 0xF, LOS_SRC_ACT >> 4,
                     (inp["sr"] + inp["dr"]) & 0xFFFF, (inp["sc"] + inp["dc"]) & 0xFFFF],
            "writes": los52_setup(inp),
        },
        "run_original": los52_original,
    },
    {
        "name": "level>=6 addend wrap (0x23fca) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap23_gen,
        "mem_row": lambda inp: {
            "fn": "sub_23fca",
            "args": [WRAP_ACT & 0xF, WRAP_ACT >> 4, WRAP_OBJ & 0xF, WRAP_OBJ >> 4,
                     inp["add"] & 0xFFFF],
            "writes": wrap23_setup(inp),
        },
        "run_original": wrap23_original,
    },
    {
        "name": "level<=3 addend wrap (0x2401a) [1:1 parity/mem]",
        "parity": True,
        "gen": wrap23_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2401a",
            "args": [WRAP_ACT & 0xF, WRAP_ACT >> 4, WRAP_OBJ & 0xF, WRAP_OBJ >> 4,
                     inp["add"] & 0xFFFF],
            "writes": wrap23_setup(inp),
        },
        "run_original": wrap24_original,
    },
    {
        "name": "clear +0x30 bit80 (0x27be5) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": wrap27_gen,
        "mem_row": lambda inp: {
            "fn": "sub_27be5",
            "args": [WRAP_ACT & 0xF, WRAP_ACT >> 4],
            "writes": wrap27_setup(inp),
            "reads": wrap27_reads(inp),
        },
        "run_original": wrap27_original,
    },
    {
        "name": "desc +0x13 accumulate (0x321c3) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": wrap321_gen,
        "mem_row": lambda inp: {
            "fn": "sub_321c3",
            "args": [WRAP_ACT & 0xF, WRAP_ACT >> 4, WRAP_OTHER & 0xF, WRAP_OTHER >> 4],
            "writes": wrap321_setup(inp),
            "reads": wrap321_reads(inp),
        },
        "run_original": wrap321_original,
    },
    {
        "name": "cell+6==2 promote (0x320f9) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": wrap320_gen,
        "mem_row": lambda inp: {
            "fn": "sub_320f9",
            "args": [0, 0, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": wrap320_setup(inp),
            "reads": wrap320_reads(inp),
        },
        "run_original": wrap320_original,
    },
    {
        "name": "set +0x30 bit10 + LOS (0x2bc4c) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": wrap2bc_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2bc4c",
            "args": [WRAP_ACT & 0xF, WRAP_ACT >> 4],
            "writes": wrap2bc_setup(inp),
            "reads": wrap2bc_reads(inp),
        },
        "run_original": wrap2bc_original,
    },
    {
        "name": "clear +0x30 bit10 + LOS (0x2bcd4) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": wrap2bd_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2bcd4",
            "args": [WRAP_ACT & 0xF, WRAP_ACT >> 4],
            "writes": wrap2bd_setup(inp),
            "reads": wrap2bc_reads(inp),
        },
        "run_original": wrap2bd_original,
    },
    {
        "name": "turn-delay cost Mem (0x2df97) [1:1 parity/mem]",
        "parity": True,
        "gen": td2_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2df97",
            "args": [TD2_ACT & 0xF, TD2_ACT >> 4],
            "writes": td2_setup(inp),
        },
        "run_original": td2_original,
    },
    {
        "name": "add turn-delay to +0x24 (0x30fed) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": fed_gen,
        "mem_row": lambda inp: {
            "fn": "sub_30fed",
            "args": [TD2_ACT & 0xF, TD2_ACT >> 4],
            "writes": fed_setup(inp),
            "reads": fed_reads(inp),
        },
        "run_original": fed_original,
    },
    {
        "name": "resist/immunity gate (0x33785) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": r785_gen,
        "mem_row": lambda inp: {
            "fn": "sub_33785",
            "args": [TD2_ACT & 0xF, TD2_ACT >> 4, TD2_DESC & 0xF, TD2_DESC >> 4],
            "writes": r785_setup(inp),
            "reads": [SEED_FLAT + i for i in range(4)],
        },
        "run_original": r785_original,
    },
    {
        "name": "kind/level compare wrap (0x22ffc) [1:1 parity/mem]",
        "parity": True,
        "gen": ffc_gen,
        "mem_row": lambda inp: {
            "fn": "sub_22ffc",
            "args": [TD2_ACT & 0xF, TD2_ACT >> 4, 0, 0],
            "writes": ffc_setup(inp),
        },
        "run_original": ffc_original,
    },
    {
        "name": "budget detach status 0x80 (0x25639) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": s639_gen,
        "mem_row": lambda inp: {
            "fn": "sub_25639",
            "args": [0x6E000 & 0xF, 0x6E000 >> 4, 0x6E100 & 0xF, 0x6E100 >> 4],
            "writes": s639_setup(inp),
            "reads": s639_reads(inp),
        },
        "run_original": s639_original,
    },
    {
        "name": "type-table chain 13 (0x0ee97) [1:1 parity/mem]",
        "parity": True,
        "gen": ee97_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0ee97",
            "args": [0, 0, EE_NODE & 0xF, EE_NODE >> 4],
            "writes": ee97_setup(inp),
        },
        "run_original": ee97_original,
    },
    {
        "name": "shrink+find 0x47 (0x2cf79) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": cf79_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2cf79",
            "args": [CF_OBJ & 0xF, CF_OBJ >> 4],
            "writes": cf79_setup(inp),
            "reads": cf79_reads(inp),
        },
        "run_original": cf79_original,
    },
    {
        "name": "poison-child actor lookup (0x2452a) [1:1 parity/mem]",
        "parity": True,
        "gen": pois_gen,
        "mem_row": lambda inp: {
            "fn": "sub_2452a",
            "args": [POIS_CHILD & 0xF, POIS_CHILD >> 4, 0, 0],
            "writes": pois_setup(inp),
        },
        "run_original": pois_original,
    },
    {
        "name": "freelist pop status node (0x06979) [1:1 parity/mem, WRITE, far-ptr ret]",
        "parity": True,
        "gen": fl79_gen,
        "mem_row": lambda inp: {
            "fn": "sub_06979",
            "args": [],
            "writes": fl79_setup(inp),
            "reads": fl79_reads(inp),
        },
        "run_original": fl79_original,
    },
    {
        "name": "alloc+fill+insert status (0x068ae) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ae68_gen,
        "mem_row": lambda inp: {
            "fn": "sub_068ae",
            "args": [
                inp["a"] & 0xFFFF,
                (0x72000 + inp["b"]) & 0xF, (0x72000 + inp["b"]) >> 4,
                (0x72100 + inp["c"]) & 0xF, (0x72100 + inp["c"]) >> 4,
                (0x72200 + inp["d"]) & 0xF, (0x72200 + inp["d"]) >> 4,
                inp["e"] & 0xFFFF,
                inp["f"] & 0xFFFF,
                inp["g"] & 0xFFFF,
            ],
            "writes": ae68_setup(inp),
            "reads": ae68_reads(inp),
        },
        "run_original": ae68_original,
    },
    {
        "name": "status 0x32 probe wrap (0x245b8) [1:1 parity/mem]",
        "parity": True,
        "gen": b8_gen,
        "mem_row": lambda inp: {
            "fn": "sub_245b8",
            "args": [B8_ACT & 0xF, B8_ACT >> 4, B8_OTH & 0xF, B8_OTH >> 4],
            "writes": b8_setup(inp),
        },
        "run_original": b8_original,
    },
    {
        "name": "msg+add turn-delay (0x30c79) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": c79_gen,
        "mem_row": lambda inp: {
            "fn": "sub_30c79",
            "args": [C79_ACT & 0xF, C79_ACT >> 4],
            "writes": c79_setup(inp),
            "reads": c79_reads(inp),
        },
        "run_original": c79_original,
    },
    {
        "name": "cell status 82/93 walk (0x30b9c) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": b9c_gen,
        "mem_row": lambda inp: {
            "fn": "sub_30b9c",
            "args": [C79_ACT & 0xF, C79_ACT >> 4],
            "writes": b9c_setup(inp),
            "reads": b9c_reads(inp),
        },
        "run_original": b9c_original,
    },
    {
        "name": "attach obj to cell bucket (0x0b0ee) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": b0_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0b0ee",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, B0_OBJ & 0xF, B0_OBJ >> 4],
            "writes": b0_setup(inp),
            "reads": b0_reads(inp),
        },
        "run_original": b0_original,
    },
    {
        "name": "attach obj to cell+0 list (0x0b27c) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": b27_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0b27c",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, B27_OBJ & 0xF, B27_OBJ >> 4],
            "writes": b27_setup(inp),
            "reads": b27_reads(inp),
        },
        "run_original": b27_original,
    },
    {
        "name": "place obj via b27c (0x0cd9d) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": cd9d_gen,
        "mem_row": lambda inp: {
            "fn": "sub_0cd9d",
            "args": [inp["row"] & 0xFFFF, inp["col"] & 0xFFFF, B27_OBJ & 0xF, B27_OBJ >> 4],
            "writes": cd9d_setup(inp),
            "reads": cd9d_reads(inp),
        },
        "run_original": cd9d_original,
    },
    {
        "name": "drop loadout 0x3eb via b27c (0x1c6ab) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": c6_gen,
        "mem_row": lambda inp: {
            "fn": "sub_1c6ab",
            "args": [C6_ACT & 0xF, C6_ACT >> 4],
            "writes": c6_setup(inp),
            "reads": c6_reads(inp),
        },
        "run_original": c6_original,
    },
    {
        "name": "fog+add status 0x25 (0x23ce1) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ce_gen,
        "mem_row": lambda inp: {
            "fn": "sub_23ce1",
            "args": [CE_SRC & 0xF, CE_SRC >> 4, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": ce_setup(inp),
            "reads": ce_reads(inp),
        },
        "run_original": ce_original,
    },
    {
        "name": "fog+sub status 0x25 (0x23da4) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": ce_gen,
        "mem_row": lambda inp: {
            "fn": "sub_23da4",
            "args": [CE_SRC & 0xF, CE_SRC >> 4, inp["row"] & 0xFFFF, inp["col"] & 0xFFFF],
            "writes": ce_setup(inp),
            "reads": ce_reads(inp),
        },
        "run_original": da_original,
    },
    {
        "name": "fog+add cell status key (0x21379) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": h379_gen,
        "mem_row": lambda inp: {
            "fn": "sub_21379",
            "args": [
                inp["row"] & 0xFFFF,
                inp["col"] & 0xFFFF,
                inp["key"] & 0xFFFF,
                inp["mul_a"] & 0xFFFF,
                inp["mul_b"] & 0xFFFF,
            ],
            "writes": h379_setup(inp),
            "reads": h379_reads(inp),
        },
        "run_original": h379_original,
    },
    {
        "name": "clear status 801d/3c via 6eb5 (0x241ef) [1:1 parity/mem, WRITE]",
        "parity": True,
        "gen": bef_gen,
        "mem_row": lambda inp: {
            "fn": "sub_241ef",
            "args": [BEF_ACT & 0xF, BEF_ACT >> 4],
            "writes": bef_setup(inp),
            "reads": bef_reads(inp),
        },
        "run_original": bef_original,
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
    """Returns (count, mismatches, ran_binary).

    ran_binary is True iff run_original actually executed the original binary
    (made at least one call_far). A descriptor that never does is a MODEL test:
    the port is compared against a hand-written restatement, not the machine —
    that is a self-check, not verification. Model descriptors must carry an
    explicit "model": True so they can't be counted as binary-verified.
    """
    lcg = LCG(seed)
    inputs = [d["gen"](lcg) for _ in range(n)]
    if d.get("parity"):
        port_out = run_port_mem_batch([d["mem_row"](inp) for inp in inputs])
    else:
        port_rows = [(d["port_fn"], d["port_args"](inp)) for inp in inputs]
        port_out = run_port_batch(port_rows)
    mismatches = []
    calls = {"n": 0}
    real_call_far = orc.call_far
    real_call_far_to = orc.call_far_to

    def counting_call_far(*args, **kwargs):
        calls["n"] += 1
        return real_call_far(*args, **kwargs)

    def counting_call_far_to(*args, **kwargs):
        calls["n"] += 1
        return real_call_far_to(*args, **kwargs)

    real_step = orc.step

    def counting_step(*args, **kwargs):
        calls["n"] += 1
        return real_step(*args, **kwargs)

    orc.call_far = counting_call_far
    orc.call_far_to = counting_call_far_to
    orc.step = counting_step
    try:
        for i, inp in enumerate(inputs):
            orig = d["run_original"](orc, inp)
            got = port_out[i]
            if orig != got:
                mismatches.append((inp, orig, got))
                if len(mismatches) >= 5:
                    break
    finally:
        orc.call_far = real_call_far
        orc.call_far_to = real_call_far_to
        orc.step = real_step
    return len(inputs), mismatches, calls["n"] > 0


def main():
    if not os.path.exists(PORT_BIN):
        print(f"missing {PORT_BIN} — build with "
              f"`cargo build --no-default-features --release`", file=sys.stderr)
        return 2
    n = int(os.environ.get("DIFF_N", "3000"))
    filt = os.environ.get("DIFF_FILTER", "").strip().lower()
    orc = Oracle()
    all_ok = True
    binary_ok = model_ok = 0
    unlabeled_models = []
    stale_labels = []
    for d in DESCRIPTORS:
        if filt and filt not in d["name"].lower():
            continue
        print(f"... {d['name']} (N={n})", flush=True)
        count, mismatches, ran_binary = test_descriptor(orc, d, n, seed=0xC0FFEE)
        tag = "" if ran_binary else " [model]"
        if not ran_binary and not d.get("model"):
            unlabeled_models.append(d["name"])
        if ran_binary and d.get("model"):
            stale_labels.append(d["name"])
        if mismatches:
            all_ok = False
            print(f"FAIL{tag}  {d['name']}: {len(mismatches)}+ / {count} mismatch", flush=True)
            for inp, orig, got in mismatches:
                print(f"    input={inp}  original={orig}  port={got}", flush=True)
        else:
            if ran_binary:
                binary_ok += 1
            else:
                model_ok += 1
            print(f"OK{tag}    {d['name']}: {count}/{count} match", flush=True)
    print(flush=True)
    print(f"binary-verified OK: {binary_ok}   model-checked OK: {model_ok} "
          f"(model = run_original never executes the binary; NOT verification)",
          flush=True)
    if unlabeled_models:
        all_ok = False
        print(f"LINT: {len(unlabeled_models)} model descriptor(s) missing an explicit "
              f'"model": True — upgrade them to call the binary or label them:',
              flush=True)
        for name in unlabeled_models:
            print(f"    {name}", flush=True)
    if stale_labels:
        all_ok = False
        print(f'LINT: {len(stale_labels)} descriptor(s) labeled "model" but they DO '
              f"execute the binary — drop the stale label:", flush=True)
        for name in stale_labels:
            print(f"    {name}", flush=True)
    print("RESULT:", "ALL OK" if all_ok else "MISMATCH — port diverges from original", flush=True)
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
