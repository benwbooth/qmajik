#!/usr/bin/env python3
"""Whole-program boot harness for MAJIK.EXE under Unicorn.

Runs the ORIGINAL from its MZ entry point (0000:0000 in the relocated-at-0
load image) with a minimal DOS/BIOS underneath:
  - INT 21h: file I/O against the real resource dir, memory alloc, console
    writes (captured), get/set vector, time/date (deterministic).
  - INT 10h/11h/12h/16h/1Ah: video stubs (calls recorded), equipment,
    memory size, scripted keyboard queue, deterministic timer.
  - Port I/O recorded (PC-speaker 0x42/0x43/0x61 stream = the audio oracle).

The point: let the game initialize ITS OWN runtime segments (record pools,
descriptor tables, 4057 globals), so mapgen/turn state can be captured as
ground truth instead of synthesizing environments per function. This is the
foundation of the lockstep differ (original vs Rust Game, per-turn state
vector diff).

Usage:
  nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' --run \\
    'python3 tools/emu_boot.py [--keys s,h,j,k] [--max N] [--trace-int]'
"""
import os
import struct
import sys

from unicorn import (
    Uc,
    UC_ARCH_X86,
    UC_MODE_16,
    UC_HOOK_INTR,
    UC_HOOK_INSN,
    UC_HOOK_MEM_READ,
    UC_HOOK_MEM_WRITE,
)
from unicorn.unicorn_const import UC_HOOK_CODE
from unicorn.x86_const import (
    UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX,
    UC_X86_REG_SI, UC_X86_REG_DI, UC_X86_REG_BP, UC_X86_REG_SP,
    UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS,
    UC_X86_REG_IP, UC_X86_REG_EFLAGS,
    UC_X86_INS_IN, UC_X86_INS_OUT,
)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMAGE = os.path.join(ROOT, "analysis/disasm/majik/raw/majik_load.bin")
GAME_DIR = os.path.join(ROOT, "original/game/qmajik")

MEM_SIZE = 0x110000
PSP_SEG = 0x6000
ENV_SEG = 0x7000
ALLOC_BASE_SEG = 0x6200      # DOS AH=48 bump allocator
VEC_SEG = 0xF100             # synthetic IVT targets (one iret per vector)
CF = 0x0001
ZF = 0x0040

# BIOS scancode+ascii words for the keys the game reads (INT 16h AH=0).
KEY_WORDS = {
    "s": 0x1F73, "e": 0x1265, "h": 0x2368, "j": 0x246A, "k": 0x256B,
    "l": 0x266C, "y": 0x1579, "u": 0x1675, "b": 0x3062, "n": 0x316E,
    "esc": 0x011B, "enter": 0x1C0D, "space": 0x3920,
    "up": 0x4800, "down": 0x5000, "left": 0x4B00, "right": 0x4D00,
    "home": 0x4700, "pgup": 0x4900, "end": 0x4F00, "pgdn": 0x5100,
    "1": 0x0231, "2": 0x0332, "3": 0x0433, "4": 0x0534, "5": 0x0635,
    "6": 0x0736, "7": 0x0837, "8": 0x0938, "9": 0x0A39, "0": 0x0B30,
}


class IdleAtKeyboard(Exception):
    """The game is blocked reading the keyboard and the script queue is empty."""


class DosExit(Exception):
    def __init__(self, code):
        self.code = code


class BootedGame:
    def __init__(self, game_dir=GAME_DIR, keys=(), trace_int=False):
        self.game_dir = game_dir
        self.keys = list(keys)
        self.trace_int = trace_int
        self.files = {}
        self.created = {}
        self.next_handle = 5
        self.alloc_seg = ALLOC_BASE_SEG
        self.console = bytearray()
        self.int10_calls = []
        self.port_log = []
        self.vectors = {}
        self.idle_polls = 0
        self.insn_count = 0
        self.ticks = 0
        self.tick_reads = 0

        with open(IMAGE, "rb") as f:
            self.image = f.read()
        uc = self.uc = Uc(UC_ARCH_X86, UC_MODE_16)
        uc.mem_map(0, MEM_SIZE)
        uc.mem_write(0, self.image)
        self._setup_ivt()
        self._setup_psp_env()
        self._setup_bda()
        uc.hook_add(UC_HOOK_INTR, self._on_intr)
        # QMAJIK_COVERAGE=<file>: record executed basic-block starts
        # (flat addresses), appended at exit — axis F's raw signal.
        cov_path = os.environ.get("QMAJIK_COVERAGE")
        if cov_path:
            from unicorn import UC_HOOK_BLOCK
            self._coverage = set()
            uc.hook_add(UC_HOOK_BLOCK,
                        lambda _uc, addr, _sz, _u: self._coverage.add(addr))
            import atexit

            def _dump(path=cov_path, cov=self._coverage):
                with open(path, "a") as f:
                    for a in sorted(cov):
                        f.write(f"{a:#x}\n")
            atexit.register(_dump)
        uc.hook_add(UC_HOOK_INSN, self._on_in, None, 1, 0, UC_X86_INS_IN)
        uc.hook_add(UC_HOOK_INSN, self._on_out, None, 1, 0, UC_X86_INS_OUT)
        # Borland delay()/clock() poll the BIOS tick dword at 0040:006C in a
        # tight loop. Advance it on every read so time flows deterministically
        # with execution instead of never.
        uc.hook_add(UC_HOOK_MEM_READ, self._on_tick_read, None, 0x46C, 0x46F)
        # Skip the Borland timing/speaker bodies wholesale — emulating their
        # spin loops costs hundreds of millions of instructions. Their ARGS
        # are the audio/timing oracle stream, so record them.
        self.audio_log = []
        self.tick_frac = 0.0
        self._far_stub(0x3EC82, self._stub_delay)
        self._far_stub(0x3F465, lambda g: g.audio_log.append(("sound", g._stack_arg(0))))
        self._far_stub(0x3F498, lambda g: g.audio_log.append(("nosound", 0)))
        # The game's speaker noise/sweep helpers loop internally over port
        # writes AND call rand() per iteration — hundreds of millions of
        # emulated instructions in the intro alone. Stubbed for boot/mapgen
        # capture (the seed is re-injected at the menu and recorded at 0x9e77
        # entry, so their RNG draws don't matter here). REVISIT for per-turn
        # lockstep: in-game calls consume game RNG the port must mirror.
        self._far_stub(0x37EB6, lambda g: g.audio_log.append(
            ("noise", g._stack_arg(0), g._stack_arg(1), g._stack_arg(2))))
        self._far_stub(0x37F2E, lambda g: g.audio_log.append(
            ("alt", g._stack_arg(0), g._stack_arg(1), g._stack_arg(2),
             g._stack_arg(3))))
        # Some loops poll the BIOS keyboard buffer words (0040:001A head /
        # 0040:001C tail) directly instead of INT 16. Mirror the scripted
        # queue into the BDA on reads; consuming by advancing the head
        # pointer pops the queue.
        uc.hook_add(UC_HOOK_MEM_READ, self._on_kbd_buf_read, None, 0x41A, 0x41D)
        uc.hook_add(UC_HOOK_MEM_WRITE, self._on_kbd_buf_write, None, 0x41A, 0x41B)
        # Record the RNG seed dword at map-generator entry (0x9e77): the
        # port-side comparison must seed its Rng with EXACTLY this value —
        # whatever the game rolled between menu and mapgen no longer matters.
        self.seed_at_mapgen = None
        self.trace_draws = False
        self.draw_log = []
        uc.hook_add(UC_HOOK_CODE, self._on_mapgen_entry, None, 0x9E77, 0x9E77)
        uc.hook_add(UC_HOOK_CODE, self._on_one_to_entry, None, 0x7A53, 0x7A53)
        # entry state (MZ header: entry 0000:0000, stack 5345:00e6)
        uc.reg_write(UC_X86_REG_CS, 0x0000)
        uc.reg_write(UC_X86_REG_IP, 0x0000)
        uc.reg_write(UC_X86_REG_SS, 0x5345)
        uc.reg_write(UC_X86_REG_SP, 0x00E6)
        uc.reg_write(UC_X86_REG_DS, PSP_SEG)
        uc.reg_write(UC_X86_REG_ES, PSP_SEG)
        uc.reg_write(UC_X86_REG_AX, 0)

    # -- memory helpers (flat) --
    def r8(self, flat):
        return self.uc.mem_read(flat, 1)[0]

    def r16(self, flat):
        return struct.unpack("<H", self.uc.mem_read(flat, 2))[0]

    def w8(self, flat, v):
        self.uc.mem_write(flat, bytes([v & 0xFF]))

    def w16(self, flat, v):
        self.uc.mem_write(flat, struct.pack("<H", v & 0xFFFF))

    def rbytes(self, flat, n):
        return bytes(self.uc.mem_read(flat, n))

    def _reg(self, r):
        return self.uc.reg_read(r)

    def _set(self, r, v):
        self.uc.reg_write(r, v)

    def _set_cf(self, on):
        fl = self._reg(UC_X86_REG_EFLAGS)
        self._set(UC_X86_REG_EFLAGS, (fl | CF) if on else (fl & ~CF))

    def _set_zf(self, on):
        fl = self._reg(UC_X86_REG_EFLAGS)
        self._set(UC_X86_REG_EFLAGS, (fl | ZF) if on else (fl & ~ZF))

    # -- environment --
    def _setup_ivt(self):
        # NO IVT at 0: the relocated-at-0 load image OCCUPIES flat 0 (the MZ
        # entry is 0000:0000), so the interrupt vector table cannot live there.
        # Software interrupts are handled entirely by the UC_HOOK_INTR hook.
        # Programs that getvect+chain call the returned pointer directly, so
        # AH=0x35 hands out VEC_SEG:n*4 where an `iret` sits (safe page).
        for n in range(256):
            self.uc.mem_write(VEC_SEG * 16 + n * 4, b"\xcf")  # iret

    def _setup_psp_env(self):
        psp = PSP_SEG * 16
        self.uc.mem_write(psp, b"\xcd\x20")            # int 20h
        self.w16(psp + 0x02, 0xA000)                   # top of memory
        self.w16(psp + 0x2C, ENV_SEG)                  # environment segment
        self.uc.mem_write(psp + 0x80, b"\x00\x0d")     # empty command tail
        env = ENV_SEG * 16
        block = b"PATH=C:\\\x00" + b"\x00" + b"\x01\x00" + b"C:\\MAJIK.EXE\x00"
        self.uc.mem_write(env, block)

    def _setup_bda(self):
        # BIOS data area basics: equipment word, memory size, video mode 3,
        # 80 columns, keyboard buffer empty at 0x1E.
        self.w16(0x410, 0x0021)
        self.w16(0x413, 640)
        self.w8(0x449, 0x03)
        self.w16(0x44A, 80)
        self.w16(0x41A, 0x1E)
        self.w16(0x41C, 0x1E)

    # -- keyboard scripting --
    def push_keys(self, names):
        self.keys.extend(names)

    def _pop_key(self):
        name = self.keys.pop(0)
        return KEY_WORDS[name] if isinstance(name, str) else name

    # -- interrupt dispatch --
    def _on_intr(self, uc, intno, _user):
        ax = self._reg(UC_X86_REG_AX)
        ah, al = (ax >> 8) & 0xFF, ax & 0xFF
        if self.trace_int:
            ip = self._reg(UC_X86_REG_IP)
            cs = self._reg(UC_X86_REG_CS)
            print(f"int {intno:02x} ah={ah:02x} al={al:02x} @ {cs:04x}:{ip:04x}")
        handler = getattr(self, f"_int_{intno:02x}", None)
        if handler is None:
            self._set_cf(True)
            return
        handler(ah, al)

    def _int_20(self, ah, al):
        raise DosExit(0)

    def _int_21(self, ah, al):
        ax = ((ah & 0xFF) << 8) | (al & 0xFF)
        if ah == 0x30:                       # DOS version
            self._set(UC_X86_REG_AX, 0x0005)
            self._set(UC_X86_REG_BX, 0)
            self._set(UC_X86_REG_CX, 0)
        elif ah == 0x4A:                     # resize memory block
            self._set_cf(False)
        elif ah == 0x48:                     # allocate BX paragraphs
            bx = self._reg(UC_X86_REG_BX)
            seg = self.alloc_seg
            if (seg + bx) * 16 >= 0x9F000:
                self._set_cf(True)
                self._set(UC_X86_REG_AX, 8)  # insufficient memory
                self._set(UC_X86_REG_BX, max(0, (0x9F00 - seg)))
            else:
                self.alloc_seg = seg + bx
                self._set(UC_X86_REG_AX, seg)
                self._set_cf(False)
        elif ah == 0x49:                     # free
            self._set_cf(False)
        elif ah == 0x35:                     # get vector
            n = al
            seg, off = self.vectors.get(n, (VEC_SEG, n * 4))
            self._set(UC_X86_REG_ES, seg)
            self._set(UC_X86_REG_BX, off)
        elif ah == 0x25:                     # set vector
            ds = self._reg(UC_X86_REG_DS)
            dx = self._reg(UC_X86_REG_DX)
            self.vectors[al] = (ds, dx)
        elif ah == 0x3D:                     # open file
            self._file_open()
        elif ah == 0x3C:                     # create file (in-memory)
            self._file_create()
        elif ah == 0x43:                     # file attributes
            if al == 0:
                ds = self._reg(UC_X86_REG_DS)
                dx = self._reg(UC_X86_REG_DX)
                path = self._asciiz(ds * 16 + dx)
                if self._resolve(path) or path.replace("\\", "/").split("/")[-1].lower() in self.created:
                    self._set(UC_X86_REG_CX, 0x20)
                    self._set_cf(False)
                else:
                    self._set(UC_X86_REG_AX, 2)
                    self._set_cf(True)
            else:
                self._set_cf(False)
        elif ah == 0x41:                     # unlink
            ds = self._reg(UC_X86_REG_DS)
            dx = self._reg(UC_X86_REG_DX)
            path = self._asciiz(ds * 16 + dx)
            self.created.pop(path.replace("\\", "/").split("/")[-1].lower(), None)
            self._set_cf(False)
        elif ah == 0x3F:                     # read
            self._file_read()
        elif ah == 0x40:                     # write
            self._file_write()
        elif ah == 0x42:                     # lseek
            self._file_seek(al)
        elif ah == 0x3E:                     # close
            bx = self._reg(UC_X86_REG_BX)
            self.files.pop(bx, None)
            self._set_cf(False)
        elif ah == 0x44:                     # ioctl
            if al == 0:
                bx = self._reg(UC_X86_REG_BX)
                self._set(UC_X86_REG_DX, 0x80D3 if bx < 3 else 0x0002)
                self._set_cf(False)
            else:
                self._set(UC_X86_REG_AX, 0)
                self._set_cf(False)
        elif ah == 0x19:                     # current drive
            self._set(UC_X86_REG_AX, (ax & 0xFF00) | 2)
        elif ah == 0x0E:                     # set drive
            self._set(UC_X86_REG_AX, (ax & 0xFF00) | 26)
        elif ah == 0x47:                     # getcwd -> root
            ds = self._reg(UC_X86_REG_DS)
            si = self._reg(UC_X86_REG_SI)
            self.w8(ds * 16 + si, 0)
            self._set_cf(False)
        elif ah == 0x2C:                     # get time (deterministic)
            self._set(UC_X86_REG_CX, 0x0C00)  # 12:00
            self._set(UC_X86_REG_DX, 0x0000)  # 00.00s
        elif ah == 0x2A:                     # get date (deterministic)
            self._set(UC_X86_REG_CX, 1991)
            self._set(UC_X86_REG_DX, 0x0101)
            self._set(UC_X86_REG_AX, (ax & 0xFF00) | 2)
        elif ah == 0x09:                     # print $-terminated
            ds = self._reg(UC_X86_REG_DS)
            dx = self._reg(UC_X86_REG_DX)
            s = bytearray()
            p = ds * 16 + dx
            while len(s) < 4096:
                c = self.r8(p + len(s))
                if c == ord("$"):
                    break
                s.append(c)
            self.console += s
        elif ah == 0x4C:                     # exit
            raise DosExit(al)
        else:
            if self.trace_int:
                print(f"  (unhandled 21/{ah:02x})")
            self._set_cf(True)
            self._set(UC_X86_REG_AX, 1)

    # -- INT 21h file services --
    def _asciiz(self, flat):
        out = bytearray()
        while len(out) < 128:
            c = self.r8(flat + len(out))
            if c == 0:
                break
            out.append(c)
        return out.decode("ascii", "replace")

    def _resolve(self, dos_path):
        name = dos_path.replace("\\", "/").split("/")[-1].lower()
        for f in os.listdir(self.game_dir):
            if f.lower() == name:
                return os.path.join(self.game_dir, f)
        return None

    def _file_open(self):
        ds = self._reg(UC_X86_REG_DS)
        dx = self._reg(UC_X86_REG_DX)
        path = self._asciiz(ds * 16 + dx)
        name = path.replace("\\", "/").split("/")[-1].lower()
        real = self._resolve(path)
        if self.trace_int:
            print(f"  open {path!r} -> {real}")
        if real is None and name not in self.created:
            self._set_cf(True)
            self._set(UC_X86_REG_AX, 2)  # file not found
            return
        h = self.next_handle
        self.next_handle += 1
        data = self.created[name] if real is None else open(real, "rb").read()
        self.files[h] = [bytearray(data), 0, name]
        self._set(UC_X86_REG_AX, h)
        self._set_cf(False)

    def _file_create(self):
        ds = self._reg(UC_X86_REG_DS)
        dx = self._reg(UC_X86_REG_DX)
        path = self._asciiz(ds * 16 + dx)
        name = path.replace("\\", "/").split("/")[-1].lower()
        if self.trace_int:
            print(f"  create {path!r}")
        self.created[name] = bytearray()
        h = self.next_handle
        self.next_handle += 1
        self.files[h] = [self.created[name], 0, name]
        self._set(UC_X86_REG_AX, h)
        self._set_cf(False)

    def _file_read(self):
        bx = self._reg(UC_X86_REG_BX)
        cx = self._reg(UC_X86_REG_CX)
        ds = self._reg(UC_X86_REG_DS)
        dx = self._reg(UC_X86_REG_DX)
        if bx not in self.files:
            self._set_cf(True)
            self._set(UC_X86_REG_AX, 6)
            return
        data, pos = self.files[bx][0], self.files[bx][1]
        chunk = data[pos:pos + cx]
        self.uc.mem_write(ds * 16 + dx, bytes(chunk))
        self.files[bx][1] = pos + len(chunk)
        self._set(UC_X86_REG_AX, len(chunk))
        self._set_cf(False)

    def _file_write(self):
        bx = self._reg(UC_X86_REG_BX)
        cx = self._reg(UC_X86_REG_CX)
        ds = self._reg(UC_X86_REG_DS)
        dx = self._reg(UC_X86_REG_DX)
        if bx in (1, 2):
            self.console += self.rbytes(ds * 16 + dx, cx)
        elif bx in self.files:
            entry = self.files[bx]
            data, pos = entry[0], entry[1]
            chunk = self.rbytes(ds * 16 + dx, cx)
            if pos > len(data):
                data.extend(b"\x00" * (pos - len(data)))
            data[pos:pos + cx] = chunk
            entry[1] = pos + cx
            # keep the created-file backing store in sync
            if len(entry) > 2 and entry[2] in self.created:
                self.created[entry[2]] = data
        self._set(UC_X86_REG_AX, cx)
        self._set_cf(False)

    def _file_seek(self, whence):
        bx = self._reg(UC_X86_REG_BX)
        cx = self._reg(UC_X86_REG_CX)
        dx = self._reg(UC_X86_REG_DX)
        if bx not in self.files:
            self._set_cf(True)
            self._set(UC_X86_REG_AX, 6)
            return
        data, pos = self.files[bx][0], self.files[bx][1]
        offset = (cx << 16) | dx
        if whence == 1:
            offset += pos
        elif whence == 2:
            offset += len(data)
        self.files[bx][1] = offset
        self._set(UC_X86_REG_AX, offset & 0xFFFF)
        self._set(UC_X86_REG_DX, (offset >> 16) & 0xFFFF)
        self._set_cf(False)

    # -- BIOS --
    def _int_10(self, ah, al):
        self.int10_calls.append((ah, al))
        if ah == 0x0F:                       # get mode
            self._set(UC_X86_REG_AX, 0x5003)
            self._set(UC_X86_REG_BX, 0)
        elif ah == 0x1A:                     # display combination -> VGA color
            self._set(UC_X86_REG_AX, 0x1A1A)
            self._set(UC_X86_REG_BX, 0x0808)
        elif ah == 0x12:                     # EGA alternate select
            self._set(UC_X86_REG_BX, 0x0003)
            self._set(UC_X86_REG_CX, 0x0009)

    def _int_11(self, ah, al):
        self._set(UC_X86_REG_AX, 0x0021)

    def _int_12(self, ah, al):
        self._set(UC_X86_REG_AX, 640)

    def _go_idle(self, rewind_int=False):
        """Stop the emulator cleanly at an input wait. The INTR hook fires
        with IP already PAST the `int` instruction (verified: int16 at
        3fde:0031 reports 0033), so a blocking read must REWIND 2 bytes —
        resume then re-executes the int with the newly queued key. Raising a
        Python exception here instead corrupts the resume (the read is
        skipped and the game continues with garbage AX)."""
        if rewind_int:
            ip = self._reg(UC_X86_REG_IP)
            self._set(UC_X86_REG_IP, (ip - 2) & 0xFFFF)
        self.idle = True
        self.uc.emu_stop()

    def _int_16(self, ah, al):
        if ah in (0x00, 0x10):               # blocking read
            if not self.keys:
                self._go_idle(rewind_int=True)
                return
            self.idle_polls = 0
            self._set(UC_X86_REG_AX, self._pop_key())
        elif ah in (0x01, 0x11):             # status
            if self.keys:
                key = self.keys[0]
                word = KEY_WORDS[key] if isinstance(key, str) else key
                self._set(UC_X86_REG_AX, word)
                self._set_zf(False)
            else:
                self.idle_polls += 1
                if self.idle_polls > 50_000:
                    self._go_idle()
                self._set_zf(True)
        elif ah == 0x02:                     # shift flags
            self._set(UC_X86_REG_AX, ax_keep_ah(ah, 0))

    def _int_1a(self, ah, al):
        if ah == 0:
            self.ticks += 1
            self._set(UC_X86_REG_CX, (self.ticks >> 16) & 0xFFFF)
            self._set(UC_X86_REG_DX, self.ticks & 0xFFFF)
            self._set(UC_X86_REG_AX, 0)

    def _int_33(self, ah, al):
        self._set(UC_X86_REG_AX, 0)          # no mouse

    def _stub_delay(self, g):
        # Skipping delay(ms) must still ADVANCE TIME: attract/animation loops
        # run `while (clock() < deadline)`, so a no-op delay would make the
        # intro effectively endless. 18.2 BIOS ticks per second.
        ms = self._stack_arg(0)
        self.audio_log.append(("delay", ms))
        self.tick_frac += ms * 18.2 / 1000.0
        whole = int(self.tick_frac)
        if whole:
            self.tick_frac -= whole
            self.ticks += whole
            self.uc.mem_write(0x46C, struct.pack("<I", self.ticks))

    def _stack_arg(self, n):
        """Word arg n of the far call currently stubbed (ss:sp+4+2n)."""
        ss = self._reg(UC_X86_REG_SS)
        sp = self._reg(UC_X86_REG_SP)
        return self.r16(ss * 16 + sp + 4 + 2 * n)

    def _far_stub(self, flat, fn):
        """Replace the far function at `flat`: run fn(self), then retf."""

        def hook(uc, _address, _size, _user):
            fn(self)
            ss = self._reg(UC_X86_REG_SS)
            sp = self._reg(UC_X86_REG_SP)
            ip = self.r16(ss * 16 + sp)
            cs = self.r16(ss * 16 + sp + 2)
            self._set(UC_X86_REG_SP, (sp + 4) & 0xFFFF)
            self._set(UC_X86_REG_CS, cs)
            self._set(UC_X86_REG_IP, ip)

        self.uc.hook_add(UC_HOOK_CODE, hook, None, flat, flat)

    def _on_mapgen_entry(self, uc, _address, _size, _user):
        self.seed_at_mapgen = self.r16(0x53402) << 16 | self.r16(0x53400)
        self.trace_draws = True

    def _on_one_to_entry(self, uc, _address, _size, _user):
        # one_to(limit) at 074e:0573 (flat 0x7a53): record (limit, pre-seed)
        # once mapgen has started — the draw trace that pinpoints the first
        # divergent RNG consumption between original and port.
        if not self.trace_draws:
            return
        ss = self._reg(UC_X86_REG_SS)
        sp = self._reg(UC_X86_REG_SP)
        limit = self.r16(ss * 16 + sp + 4)
        seed = self.r16(0x53402) << 16 | self.r16(0x53400)
        # caller: far return addr on the stack -> flat call site; plus the
        # BP-chain walk for two more frames (push bp/mov bp,sp prologues:
        # [bp]=old bp, [bp+2]=ret ip, [bp+4]=ret cs for far callers).
        ret_ip = self.r16(ss * 16 + sp)
        ret_cs = self.r16(ss * 16 + sp + 2)
        chain = []
        bp = self._reg(UC_X86_REG_BP)
        for _ in range(2):
            if not (0 < bp < 0xFFF0):
                break
            frame = ss * 16 + bp
            r_ip = self.r16(frame + 2)
            r_cs = self.r16(frame + 4)
            chain.append(r_cs * 16 + r_ip)
            bp = self.r16(frame)
        current_actor = self.r16(0x40570 + 0x135) + self.r16(0x40570 + 0x137) * 16
        self.draw_log.append((limit, seed, ret_cs * 16 + ret_ip, chain, current_actor))

    def _on_kbd_buf_read(self, uc, _access, _addr, _size, _value, _user):
        if self.keys:
            key = self.keys[0]
            word = KEY_WORDS[key] if isinstance(key, str) else key
            uc.mem_write(0x41E, struct.pack("<H", word))
            uc.mem_write(0x41A, struct.pack("<H", 0x1E))
            uc.mem_write(0x41C, struct.pack("<H", 0x20))
            self.idle_polls = 0
        else:
            uc.mem_write(0x41A, struct.pack("<H", 0x1E))
            uc.mem_write(0x41C, struct.pack("<H", 0x1E))
            self.idle_polls += 1
            if self.idle_polls > 200_000:
                self._go_idle()

    def _on_kbd_buf_write(self, uc, _access, _addr, _size, value, _user):
        # The game consumed the buffered key by advancing the head pointer.
        if self.keys and value != 0x1E:
            self.keys.pop(0)
            self.idle_polls = 0

    def _on_tick_read(self, uc, _access, _addr, _size, _value, _user):
        # Advance the tick every 64th read: Borland delay() CALIBRATES by
        # counting polls between tick changes — a change on every read yields
        # a calibration constant of 0 ("uncalibrated"), so delay() would
        # recalibrate forever. 64 polls/tick calibrates to ~1 loop/ms.
        self.tick_reads += 1
        if self.tick_reads % 64 == 0:
            self.ticks += 1
            uc.mem_write(0x46C, struct.pack("<I", self.ticks))

    # -- port I/O --
    def _on_in(self, uc, port, size, _user):
        self.port_log.append(("in", port, None))
        if port == 0x61:
            return 0x30
        if port == 0x60:
            return 0
        return 0xFF

    def _on_out(self, uc, port, size, value, _user):
        self.port_log.append(("out", port, value))


    def call_far(self, flat, args=(), cs=None, max_insns=5_000_000):
        """Call a far function in the CURRENT booted state (regs saved and
        restored). Args are C-style words pushed right-to-left; returns AX.
        A sentinel far-return at F200:0 stops execution."""
        regs = [UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX,
                UC_X86_REG_SI, UC_X86_REG_DI, UC_X86_REG_BP, UC_X86_REG_SP,
                UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS,
                UC_X86_REG_IP]
        saved = [self._reg(r) for r in regs]
        SENT_CS, SENT_IP = 0xF200, 0x0000
        self.uc.mem_write(SENT_CS * 16 + SENT_IP, b"\xf4")  # hlt
        ss = self._reg(UC_X86_REG_SS)
        sp = self._reg(UC_X86_REG_SP) - 0x100  # scratch below current stack
        for a in reversed(args):
            sp -= 2
            self.w16(ss * 16 + sp, a & 0xFFFF)
        sp -= 2
        self.w16(ss * 16 + sp, SENT_CS)
        sp -= 2
        self.w16(ss * 16 + sp, SENT_IP)
        # (far return: ip pushed last)
        self._set(UC_X86_REG_SP, sp)
        use_cs = cs if cs is not None else flat >> 4
        self._set(UC_X86_REG_CS, use_cs)
        self._set(UC_X86_REG_IP, flat - use_cs * 16)
        try:
            self.uc.emu_start(flat, MEM_SIZE, count=max_insns)
        except Exception:
            pass
        ax = self._reg(UC_X86_REG_AX)
        dx = self._reg(UC_X86_REG_DX)
        for r, v in zip(regs, saved):
            self._set(r, v)
        return ax, dx

    # -- run --
    def enable_trace(self, depth=32):
        from collections import deque
        self.trail = deque(maxlen=depth)

        def hook(uc, address, size, _user):
            self.trail.append((address, bytes(uc.mem_read(address, min(size, 8)))))

        self.uc.hook_add(UC_HOOK_CODE, hook)

    def run(self, max_insns=500_000_000):
        start = self._reg(UC_X86_REG_CS) * 16 + self._reg(UC_X86_REG_IP)
        self.idle = False
        try:
            self.uc.emu_start(start, MEM_SIZE, count=max_insns)
            return "idle-at-keyboard" if self.idle else "count-limit"
        except DosExit as e:
            return f"dos-exit({e.code})"
        except Exception as e:
            if getattr(self, "trail", None):
                for addr, raw in self.trail:
                    print(f"  trail {addr:#07x}: {raw.hex()}")
            return f"fault({e}) at {self.where()}"

    def resume(self, max_insns=500_000_000):
        return self.run(max_insns)

    def where(self):
        cs = self._reg(UC_X86_REG_CS)
        ip = self._reg(UC_X86_REG_IP)
        return f"{cs:04x}:{ip:04x} (flat {cs * 16 + ip:#x})"


def ax_keep_ah(ah, al):
    return ((ah & 0xFF) << 8) | (al & 0xFF)


X86_REGS = [UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX,
            UC_X86_REG_SI, UC_X86_REG_DI, UC_X86_REG_BP, UC_X86_REG_SP,
            UC_X86_REG_IP, UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_ES,
            UC_X86_REG_SS, UC_X86_REG_EFLAGS]


def save_snapshot(g, path):
    """Persist a booted game: full 1.1MB memory + registers + harness
    counters. Restoring skips the multi-minute DOS boot for every capture."""
    import pickle
    state = {
        "mem": bytes(g.uc.mem_read(0, MEM_SIZE)),
        "regs": [g.uc.reg_read(r) for r in X86_REGS],
        "py": {k: getattr(g, k) for k in
               ("idle_polls", "insn_count", "ticks", "tick_reads",
                "tick_frac", "keys", "in_game", "mapgen_seed")
               if hasattr(g, k)},
    }
    with open(path, "wb") as f:
        pickle.dump(state, f, protocol=4)


def load_snapshot(path):
    import pickle
    with open(path, "rb") as f:
        state = pickle.load(f)
    g = BootedGame()
    g.uc.mem_write(0, state["mem"])
    for r, v in zip(X86_REGS, state["regs"]):
        g.uc.reg_write(r, v)
    for k, v in state["py"].items():
        setattr(g, k, v)
    return g


def boot_to_game(seed=None, max_stages=40, stage_insns=400_000_000):
    """Boot to the in-game state: feed 's' at every input wait; when `seed` is
    given, (re)write the RNG dword at each pre-game wait so level generation
    draws from it (the last write before mapgen wins — the menu keypress wait
    sits between the intro's RNG consumption and the level generator).
    Returns the BootedGame idling in-game at the keyboard."""
    g = BootedGame(keys=[])
    for stage in range(max_stages):
        outcome = g.run(stage_insns)
        in_game = g.r16(0x40570 + 0x120) != 0 and g.r16(0x40570 + 0x145) != 0
        print(f"  boot stage {stage}: {outcome} at {g.where()} "
              f"in_game={in_game} mapgen_seed={g.seed_at_mapgen}", flush=True)
        if in_game:
            # The level exists the moment depth + player go live; the play
            # loop redraws between keyboard polls, so waiting for a "clean"
            # input idle costs billions of instructions for nothing.
            return g
        if outcome == "idle-at-keyboard":
            if seed is not None:
                g.w16(0x53400, seed & 0xFFFF)
                g.w16(0x53402, (seed >> 16) & 0xFFFF)
            g.push_keys(["s"])
            g.idle_polls = 0
        elif outcome != "count-limit":
            raise RuntimeError(f"boot failed: {outcome} at {g.where()}")
    raise RuntimeError(f"never reached in-game state; last at {g.where()}")


def grid_flat(g):
    return g.r16(0x40570 + 0x10A) * 16 + g.r16(0x40570 + 0x108)


def dump_grid(g, path):
    base = grid_flat(g)
    with open(path, "w") as f:
        for x in range(100):
            row = [str(g.r16(base + x * 0x190 + y * 8 + 6)) for y in range(50)]
            f.write(",".join(row) + "\n")


def main():
    keys = []
    max_insns = 500_000_000
    trace = False
    args = sys.argv[1:]
    while args:
        a = args.pop(0)
        if a == "--keys":
            keys = args.pop(0).split(",")
        elif a == "--max":
            max_insns = int(args.pop(0))
        elif a == "--trace-int":
            trace = True
        elif a == "--dump-tables":
            # Dump the runtime-built descriptor tables that 17b6 reads:
            # [40ae: group*4 + 0x4187] -> stride-0xb rows; each row's far ptr
            # at +5 -> stride-0x21 variant descriptor rows (chained via
            # +0x15/+0x17 sub-lists). Captured once from the booted game and
            # embedded as an oracle resource for spawn_17b6_draws.
            out = args.pop(0)
            g = boot_to_game(seed=0x1234)
            # The 17b6 allocator's data all lives in the runtime-built 40ae
            # segment (the 0x4187 group tables, variant sub-tables, and the
            # +0x15/+0x19 chain lists) plus the 4ca5 creature-table segment.
            # Capture both segments whole — partial captures kept missing
            # chain targets.
            blob = {
                "segments": [
                    {"flat": 0x40AE0, "bytes": g.rbytes(0x40AE0, 0x10000).hex()},
                    {"flat": 0x4CA50, "bytes": g.rbytes(0x4CA50, 0x8000).hex()},
                ]
            }
            import json
            with open(out, "w") as f:
                json.dump(blob, f)
            print(f"descriptor segments dumped to {out}")
            return
        elif a == "--lockstep":
            # Original-side per-turn stepper: boot to in-game, stub the
            # heavyweight blit (0x0aea5) and print service (074e:030b) so a
            # turn costs millions not billions of instructions, then per move
            # key: feed it, run to the next input wait, emit the state
            # vector as one JSON line (same shape as the Rust
            # `lockstep-state` output — tools/lockstep_turns.py diffs them).
            keys_arg = args.pop(0)
            out = args.pop(0)
            g = boot_to_game(seed=0x1234)
            g._far_stub(0x0AEA5, lambda gg: None)   # main viewport blit
            g._far_stub(0x77EB, lambda gg: None)    # print service 074e:030b
            g._far_stub(0x37899, lambda gg: None)   # sound selector 3625:1249

            def vector():
                player = g.r16(0x40570 + 0x143) + g.r16(0x40570 + 0x145) * 16
                actors = []
                node = g.r16(0x40570 + 0x13F) + g.r16(0x40570 + 0x141) * 16
                hops = 0
                px = py = phdmg = 0
                out_actors = []
                while 0 < node < 0x100000 - 0x40 and hops < 512:
                    hops += 1
                    rec = g.rbytes(node, 0x40)
                    x, y = rec[0x2B], rec[0x2C]
                    hp = int.from_bytes(rec[0x10:0x12], "little", signed=True)
                    due = int.from_bytes(rec[0x24:0x26], "little")
                    out_actors.append([x, y, hp, due, node])
                    if node == player:
                        px, py, phdmg = x, y, hp
                    node = g.r16(node) + g.r16(node + 2) * 16
                rng = g.r16(0x53402) << 16 | g.r16(0x53400)
                return px, py, phdmg, rng, out_actors

            lines = []
            px, py, hp, rng, actors = vector()
            lines.append(
                f'{{"turn":0,"key":"-","px":{px},"py":{py},"hp":{hp},"rng":{rng},"actors":{actors}}}'
            )
            g.trace_draws = True  # per-turn caller-annotated draw log
            key_list = [k for k in keys_arg.split(",") if k]
            for turn, key in enumerate(key_list):
                if key not in KEY_WORDS:
                    continue
                g.draw_log.clear()
                g.push_keys([key])
                g.idle_polls = 0
                outcome = g.run(2_000_000_000)
                draws = os.environ.get("TURN_DRAWLOG")
                if draws:
                    with open(f"{draws}.turn{turn + 1}", "w") as f:
                        for limit, s, caller, chain, actor in g.draw_log:
                            frames = ";".join(f"{c:#07x}" for c in chain)
                            f.write(f"{limit},{s:#010x},{caller:#07x},{frames},{actor:#07x}\n")
                px, py, hp, rng, actors = vector()
                lines.append(
                    f'{{"turn":{turn + 1},"key":"{key}","px":{px},"py":{py},"hp":{hp},"rng":{rng},"actors":{actors}}}'
                )
                print(
                    f"  turn {turn + 1} ({key}): {outcome} at {g.where()} "
                    f"keysleft={len(g.keys)} player ({px},{py}) rng {rng:#010x}",
                    flush=True,
                )
            with open(out, "w") as f:
                f.write("\n".join(lines) + "\n")
            print(f"lockstep vectors written to {out}")
            return
        elif a == "--call":
            # Generic in-state call: boot to in-game, call any far function
            # with word args, print AX/DX. Also dumps a cell's 8 bytes when
            # the target looks like a coordinate probe (--dump-cell x,y).
            spec = args.pop(0).split(",")
            flat, cs = int(spec[0], 0), int(spec[1], 0)
            fargs = [int(v, 0) for v in spec[2:]]
            g = boot_to_game(seed=0x1234)
            ax, dxr = g.call_far(flat, fargs, cs=cs)
            print(f"call {flat:#x} cs={cs:#x} args={fargs} -> ax={ax:#06x} dx={dxr:#06x}")
            return
        elif a == "--snapshot":
            # Boot to in-game once and persist the state; later runs restore
            # in seconds (--lockstep-from) instead of re-booting.
            out = args.pop(0)
            g = boot_to_game(seed=0x1234)
            save_snapshot(g, out)
            print(f"snapshot saved to {out}")
            return
        elif a == "--lockstep-from":
            snap = args.pop(0)
            keys_arg = args.pop(0)
            out = args.pop(0)
            end_snap = args.pop(0) if args else None
            g = load_snapshot(snap)
            g._far_stub(0x0AEA5, lambda gg: None)
            g._far_stub(0x77EB, lambda gg: None)
            g._far_stub(0x37899, lambda gg: None)
            lines = []

            def vector():
                player = g.r16(0x40570 + 0x143) + g.r16(0x40570 + 0x145) * 16
                actors = []
                node = g.r16(0x40570 + 0x13F) + g.r16(0x40570 + 0x141) * 16
                hops = 0
                px = py = phdmg = 0
                out_actors = []
                while 0 < node < 0x100000 - 0x40 and hops < 512:
                    hops += 1
                    rec = g.rbytes(node, 0x40)
                    x, y = rec[0x2B], rec[0x2C]
                    hp = int.from_bytes(rec[0x10:0x12], "little", signed=True)
                    due = int.from_bytes(rec[0x24:0x26], "little")
                    out_actors.append([x, y, hp, due])
                    if node == player:
                        px, py, phdmg = x, y, hp
                    node = g.r16(node) + g.r16(node + 2) * 16
                rng = g.r16(0x53402) << 16 | g.r16(0x53400)
                return px, py, phdmg, rng, out_actors

            px, py, phdmg, rng, actors = vector()
            lines.append(
                f'{{"turn":0,"key":"-","px":{px},"py":{py},"hp":{phdmg},"rng":{rng},"actors":{actors}}}'
            )
            g.trace_draws = True
            for turn, key in enumerate(k for k in keys_arg.split(",") if k in KEY_WORDS):
                g.draw_log.clear()
                g.push_keys([key])
                g.idle_polls = 0
                outcome = g.run(2_000_000_000)
                draws = os.environ.get("TURN_DRAWLOG")
                if draws:
                    with open(f"{draws}.turn{turn + 1}", "w") as f:
                        for limit, s, caller, chain, actor in g.draw_log:
                            frames = ";".join(f"{c:#07x}" for c in chain)
                            f.write(f"{limit},{s:#010x},{caller:#07x},{frames},{actor:#07x}\n")
                px, py, phdmg, rng, actors = vector()
                lines.append(
                    f'{{"turn":{turn + 1},"key":"{key}","px":{px},"py":{py},"hp":{phdmg},"rng":{rng},"actors":{actors}}}'
                )
                print(f"  turn {turn + 1} ({key}): {outcome} player ({px},{py}) rng {rng:#010x}", flush=True)
                # Kill-proof: persist the vectors and a resumable snapshot
                # after EVERY turn (snapshot cost ~1s vs ~40s/turn).
                with open(out, "w") as f:
                    f.write("\n".join(lines) + "\n")
                if end_snap:
                    save_snapshot(g, end_snap)
            with open(out, "w") as f:
                f.write("\n".join(lines) + "\n")
            print(f"lockstep vectors written to {out}")
            if end_snap:
                save_snapshot(g, end_snap)
                print(f"end-state snapshot saved to {end_snap}")
            return
        elif a == "--watch-cell":
            # Catch who mutates a map cell: write-watch the 8-byte cell
            # record at (x,y) across a lockstep run, attributing each
            # write to its PC.
            x, y = (int(v, 0) for v in args.pop(0).split(","))
            keys_arg = args.pop(0)
            g = boot_to_game(seed=0x1234)
            g._far_stub(0x0AEA5, lambda gg: None)
            g._far_stub(0x77EB, lambda gg: None)
            g._far_stub(0x37899, lambda gg: None)
            base = grid_flat(g)
            cell = base + x * 0x190 + y * 8
            writes = []

            def on_write(uc, access, address, size, value, user):
                cs = uc.reg_read(UC_X86_REG_CS)
                ip = uc.reg_read(UC_X86_REG_IP)
                writes.append((address - cell, cs * 16 + ip, value))

            from unicorn.unicorn_const import UC_HOOK_MEM_WRITE
            g.uc.hook_add(UC_HOOK_MEM_WRITE, on_write,
                          begin=cell, end=cell + 7)
            for key in keys_arg.split(","):
                if key not in KEY_WORDS:
                    continue
                g.push_keys([key])
                g.idle_polls = 0
                g.run(2_000_000_000)
                print(f"key {key}: cell={g.rbytes(cell, 8).hex()} writes:")
                for off, pc, val in writes:
                    print(f"  +{off:#04x} @{pc:#07x} <- {val:#x}")
                writes.clear()
            return
        elif a == "--watch-due":
            # Decisive due-protocol probe: hook every memory WRITE to one
            # actor's +0x24 due word across a lockstep turn, attributing
            # each write to its code address (who bumps, by how much, when).
            node_arg = int(args.pop(0), 0)
            keys_arg = args.pop(0)
            g = boot_to_game(seed=0x1234)
            g._far_stub(0x0AEA5, lambda gg: None)
            g._far_stub(0x77EB, lambda gg: None)
            g._far_stub(0x37899, lambda gg: None)
            due_addr = node_arg + 0x24
            writes = []

            def on_write(uc, access, address, size, value, user):
                cs = uc.reg_read(UC_X86_REG_CS)
                ip = uc.reg_read(UC_X86_REG_IP)
                # BP-frame chain: caller attribution for mid-fn writes
                bp = g._reg(UC_X86_REG_BP)
                ss = g._reg(UC_X86_REG_SS)
                chain = []
                for _ in range(3):
                    st = ss * 16 + bp
                    ret = g.r16(st + 2) + g.r16(st + 4) * 16
                    chain.append(ret)
                    nbp = g.r16(st)
                    if not (0 < nbp < 0xFFFE) or nbp <= bp:
                        break
                    bp = nbp
                writes.append((address - node_arg, cs * 16 + ip, value, chain))

            from unicorn.unicorn_const import UC_HOOK_MEM_WRITE
            # watch due (+0x24..0x25) AND coordinates (+0x2b/+0x2c)
            g.uc.hook_add(UC_HOOK_MEM_WRITE, on_write,
                          begin=due_addr, end=due_addr + 1)
            g.uc.hook_add(UC_HOOK_MEM_WRITE, on_write,
                          begin=node_arg + 0x2b, end=node_arg + 0x2c)
            # +0x2d state flags (wake/asleep transitions)
            g.uc.hook_add(UC_HOOK_MEM_WRITE, on_write,
                          begin=node_arg + 0x2d, end=node_arg + 0x2d)
            # +0x30 status flags (pull/off-balance bits)
            g.uc.hook_add(UC_HOOK_MEM_WRITE, on_write,
                          begin=node_arg + 0x30, end=node_arg + 0x30)
            # +0x10/+0x12 target pair (acquire lifecycle)
            g.uc.hook_add(UC_HOOK_MEM_WRITE, on_write,
                          begin=node_arg + 0x10, end=node_arg + 0x13)
            for key in keys_arg.split(","):
                if key not in KEY_WORDS:
                    continue
                g.push_keys([key])
                g.idle_polls = 0
                g.run(2_000_000_000)
                print(f"key {key}: due={g.r16(due_addr)} "
                      f"pos=({g.r8(node_arg+0x2b)},{g.r8(node_arg+0x2c)}) writes:")
                for off, pc, val, chain in writes:
                    frames = ";".join(f"{c:#07x}" for c in chain)
                    print(f"  +{off:#04x} @{pc:#07x} <- {val} frames {frames}")
                writes.clear()
            return
        elif a == "--capture-costs":
            # Ground truth for the scheduler cost protocol: for every actor
            # node, call the REAL turn_delay_cost (0x2df97, far 2bd6:2237)
            # and move-speed divisor (0x3547a, far 34f9:04ea), plus the
            # descriptor speed byte +0x07 — seeds/verifies the port's
            # executor cost math (cost/div + 1, 0x1387e).
            out = args.pop(0)
            g = boot_to_game(seed=0x1234)
            node = g.r16(0x40570 + 0x13F) + g.r16(0x40570 + 0x141) * 16
            rows = []
            hops = 0
            while 0 < node < 0x100000 - 0x40 and hops < 512:
                hops += 1
                off, seg = node & 0xF, node >> 4
                cost, _ = g.call_far(0x2DF97, [off, seg], cs=0x2BD6)
                div, _ = g.call_far(0x3547A, [off, seg], cs=0x34F9)
                dptr = g.r16(node + 0x14) + g.r16(node + 0x16) * 16
                rows.append((node, cost, div, g.r8(dptr + 0x19), g.r8(dptr + 0x07)))
                node = g.r16(node) + g.r16(node + 2) * 16
            with open(out, "w") as f:
                for node, cost, div, c19, s07 in rows:
                    f.write(f"{node:#x},{cost},{div},{c19},{s07}\n")
            print(f"{len(rows)} actor cost rows written to {out}")
            return
        elif a == "--capture-passability":
            # Ground-truth passability layer: call the REAL 0xCABA for every
            # cell in-state; emit a 100x50 0/1 grid. Seeds the port's
            # lockstep ai_step until the word0 object-chain subsystem is
            # ported (the chains carry the 0x45c blocker markers the
            # captured word6 grid can't express).
            out = args.pop(0)
            g = boot_to_game(seed=0x1234)
            with open(out, "w") as f:
                for x in range(100):
                    row = []
                    for y in range(50):
                        ax, _ = g.call_far(0xCABA, [x, y], cs=0xAF5)
                        row.append("1" if ax == 0 else "0")  # nonzero = blocked
                    f.write("".join(row) + "\n")
            print(f"passability grid written to {out}")
            return
        elif a == "--trace-ret":
            # Table a function's behavior: log (args) at entry and AX at
            # its retf — fit rules from data instead of static reads.
            snap = args.pop(0)
            entry = int(args.pop(0), 0)
            retpc = int(args.pop(0), 0)
            keys_arg = args.pop(0)
            g = load_snapshot(snap)
            g._far_stub(0x0AEA5, lambda gg: None)
            g._far_stub(0x77EB, lambda gg: None)
            g._far_stub(0x37899, lambda gg: None)
            calls = []
            pending = []

            lo, hi = 0, 0x100000
            if args and args[0].startswith("--caller="):
                spec = args.pop(0).split("=", 1)[1]
                lo, hi = (int(v, 0) for v in spec.split(","))

            def on_entry(uc, address, size, user):
                sp = g._reg(UC_X86_REG_SP)
                ss = g._reg(UC_X86_REG_SS)
                st = ss * 16 + sp
                ret = g.r16(st) + g.r16(st + 2) * 16
                if not (lo <= ret < hi):
                    pending.append(None)
                    return
                pending.append([ret, g.r16(st + 4), g.r16(st + 6),
                                g.r16(st + 8), g.r16(st + 10)])

            def on_ret(uc, address, size, user):
                ax = g._reg(UC_X86_REG_AX)
                a = pending.pop() if pending else None
                if a is not None:
                    calls.append((a, ax))

            g.uc.hook_add(UC_HOOK_CODE, on_entry, begin=entry, end=entry)
            g.uc.hook_add(UC_HOOK_CODE, on_ret, begin=retpc, end=retpc)
            for key in keys_arg.split(","):
                if key not in KEY_WORDS:
                    continue
                g.push_keys([key])
                g.idle_polls = 0
                g.run(2_000_000_000)
                print(f"key {key}: {len(calls)} calls")
                for a, ax in calls:
                    print(f"  ret {a[0]:#07x} args {a[1:]} -> ax={ax:#06x}")
                calls.clear()
            return
        elif a == "--trace-fn":
            # Log every ENTRY to a flat address during a lockstep run:
            # BP-chain return addrs + (dx,ax)-style first stack args.
            snap = args.pop(0)
            flat = int(args.pop(0), 0)
            keys_arg = args.pop(0)
            g = load_snapshot(snap)
            g._far_stub(0x0AEA5, lambda gg: None)
            g._far_stub(0x77EB, lambda gg: None)
            g._far_stub(0x37899, lambda gg: None)
            hits = []

            def on_code(uc, address, size, user):
                sp = g._reg(UC_X86_REG_SP)
                ss = g._reg(UC_X86_REG_SS)
                st = ss * 16 + sp
                ret = g.r16(st) + g.r16(st + 2) * 16
                a1 = g.r16(st + 4)
                a2 = g.r16(st + 6)
                a3 = g.r16(st + 8)
                a4 = g.r16(st + 10)
                # dump the (a3:a4) far-ptr arg as a record when plausible
                rec = ""
                p = a3 + a4 * 16
                if 0 < p < 0x100000 - 0x40:
                    rec = g.rbytes(p, 0x40).hex()
                hits.append((ret, a1, a2, a3, a4, rec))

            g.uc.hook_add(UC_HOOK_CODE, on_code, begin=flat, end=flat)
            for key in keys_arg.split(","):
                if key not in KEY_WORDS:
                    continue
                g.push_keys([key])
                g.idle_polls = 0
                g.run(2_000_000_000)
                print(f"key {key}: {len(hits)} entries")
                for ret, a1, a2, a3, a4, rec in hits:
                    print(f"  ret {ret:#07x} args {a1:#06x} {a2:#06x} {a3:#06x} {a4:#06x}")
                    if rec:
                        print(f"    arg34-rec {rec}")
                hits.clear()
            return
        elif a == "--capture-objects":
            # Dump every cell's word0 OBJECT CHAIN (traps, items, markers):
            # per node, cell coords + raw 0x20 bytes. Feeds the sidecar's
            # object layer (the trap-teleport/mapgen-0-diff wall).
            snap_or_out = args.pop(0)
            if snap_or_out.endswith(".snap"):
                g = load_snapshot(snap_or_out)
                out = args.pop(0)
            else:
                g = boot_to_game(seed=0x1234)
                out = snap_or_out
            base = grid_flat(g)
            n = 0
            with open(out, "w") as f:
                for x in range(100):
                    for y in range(50):
                        cell = base + x * 0x190 + y * 8
                        node = g.r16(cell) + g.r16(cell + 2) * 16
                        hops = 0
                        while 0 < node < 0x100000 - 0x20 and hops < 32:
                            hops += 1
                            f.write(f"{x},{y},{node:#x},{g.rbytes(node, 0x20).hex()}\n")
                            n += 1
                            node = g.r16(node) + g.r16(node + 2) * 16
            print(f"{n} object nodes written to {out}")
            return
        elif a == "--dump-cell":
            x, y = (int(v, 0) for v in args.pop(0).split(","))
            g = boot_to_game(seed=0x1234)
            base = grid_flat(g)
            cell = base + x * 0x190 + y * 8
            print(f"cell({x},{y}) bytes: {g.rbytes(cell, 8).hex()}")
            return
        elif a == "--call-probe":
            # Surgical single-function lockstep: boot to in-game, call the
            # REAL 0x5071 perception probe with the given (sx,sy,dx,dy) and
            # print AX/DX — compare against the port probe on the seeded
            # Game for the same geometry.
            sx, sy, dx, dy = (int(v, 0) for v in args.pop(0).split(","))
            g = boot_to_game(seed=0x1234)
            ax, dxr = g.call_far(0x5071, [sx, sy, dx, dy], cs=0x41D)
            print(f"0x5071({sx},{sy},{dx},{dy}) -> ax={ax:#06x} dx={dxr:#06x}")
            return
        elif a == "--capture-state":
            # Full post-mapgen state for the per-turn lockstep differ: the
            # terrain grid, every on-map actor record (via each tile cell's
            # +2 actor far ptr — the slot death-cleanup zeroes), the player
            # pointer, RNG seed, and depth. The Rust side seeds a Game from
            # this (lockstep --from-state), so turn diffing does NOT wait on
            # draw-exact mapgen.
            out = args.pop(0)
            g = boot_to_game(seed=0x1234)
            base = grid_flat(g)
            grid = [
                [g.r16(base + x * 0x190 + y * 8 + 6) for y in range(50)]
                for x in range(100)
            ]
            player_off = g.r16(0x40570 + 0x143)
            player_seg = g.r16(0x40570 + 0x145)
            player_flat = player_seg * 16 + player_off
            # Actor enumeration exactly as the scheduler does it: the
            # creature-turns walk (0x04747, loop at 0x4b21) starts at the
            # far pointer [4057:0x13f] and advances via each record's +0
            # next link. These ARE the moving actors (player + creatures).
            actors = []
            seen = set()
            node = g.r16(0x40570 + 0x13F) + g.r16(0x40570 + 0x141) * 16
            hops = 0
            while 0 < node < 0x100000 - 0x40 and node not in seen and hops < 512:
                hops += 1
                seen.add(node)
                rec = g.rbytes(node, 0x40)
                # The actor's child-effect chain (+0x08 far ptr): these
                # records DRIVE the creature AI (per-turn callbacks through
                # [4ca5:0x16d1]) — bare actors act differently. Layout:
                # next +0/+2, kind +8, callback +a, flags +c, code +e,
                # param +0x10, magnitude +0x12.
                def walk_effect_chain(head_offset):
                    chain = []
                    enode = g.r16(node + head_offset) + g.r16(node + head_offset + 2) * 16
                    ehops = 0
                    while 0 < enode < 0x100000 - 0x20 and ehops < 64:
                        ehops += 1
                        e = g.rbytes(enode, 0x14)
                        chain.append(
                            {
                                "kind": int.from_bytes(e[0x8:0xA], "little"),
                                "callback": int.from_bytes(e[0xA:0xC], "little"),
                                "flags": int.from_bytes(e[0xC:0xE], "little"),
                                "code": int.from_bytes(e[0xE:0x10], "little"),
                                "param": int.from_bytes(e[0x10:0x12], "little"),
                                "magnitude": int.from_bytes(
                                    e[0x12:0x14], "little", signed=True
                                ),
                            }
                        )
                        enode = g.r16(enode) + g.r16(enode + 2) * 16
                    return chain

                # TWO lists per actor: +0x08 (properties / AI callbacks) and
                # +0x14 (the chain creature_turns 0x04747 walks — statuses,
                # famine, turn scheduling).
                effects = walk_effect_chain(0x08)
                effects14 = walk_effect_chain(0x14)
                dptr = g.r16(node + 0x14) + g.r16(node + 0x16) * 16
                desc_ok = 0 < dptr < 0x100000 - 0x20
                desc_cost = g.r8(dptr + 0x19) if desc_ok else 0
                actors.append(
                    {
                        "flat": node,
                        "desc_cost": desc_cost,
                        # Tactic classifier `0x1170e` inputs: descriptor words
                        # +0xe (band span) and +0x10 (band level).
                        "desc_max_hp": g.r16(dptr + 0xE) if desc_ok else 0,
                        "desc_current_hp": g.r16(dptr + 0x10) if desc_ok else 0,
                        # Pursuit-range class (desc byte +0x3): tactics gives
                        # up beyond 25/50 tiles for classes <=0xa / <=0xf.
                        "desc_pursuit_class": g.r8(dptr + 0x3) if desc_ok else 0,
                        # Desc byte +0x7: the move-speed stat the executor's
                        # cost divisor (0x3547a) bands into 1..5.
                        "desc_speed": g.r8(dptr + 0x7) if desc_ok else 0,
                        # +0x1c/+0x1e pair (the at-feet pickup gate in 0x1182f).
                        "has_inventory": (g.r16(node + 0x1C) | g.r16(node + 0x1E)) != 0,
                        "is_player": node == player_flat,
                        "x": rec[0x2B],
                        "y": rec[0x2C],
                        "hp": int.from_bytes(rec[0x10:0x12], "little", signed=True),
                        "type": rec[0x26],
                        "sprite": rec[0x2E],
                        "state_2d": rec[0x2D],
                        "status_30": rec[0x30],
                        "effects": effects,
                        "effects14": effects14,
                        "raw": rec.hex(),
                    }
                )
                node = g.r16(node) + g.r16(node + 2) * 16
            state = {
                "mapgen_seed": g.seed_at_mapgen,
                "rng_seed": g.r16(0x53402) << 16 | g.r16(0x53400),
                "depth": g.r16(0x40570 + 0x120),
                "player_flat": player_flat,
                # Bytes the tactics engine reads through a NULL target pair
                # (flat 0:0x2b / 0:0x2c) -- deterministic IVT junk.
                "null_target_x": g.r8(0x2B),
                "null_target_y": g.r8(0x2C),
                "grid": grid,
                "actors": actors,
            }
            import json
            with open(out, "w") as f:
                json.dump(state, f)
            print(
                f"state captured: {len(actors)} actors, player at flat "
                f"{player_flat:#x}, rng {state['rng_seed']:#010x} -> {out}"
            )
            return
        elif a == "--capture-map":
            seed = int(args.pop(0), 0)
            out = args.pop(0) if args else None
            g = boot_to_game(seed=seed)
            base = grid_flat(g)
            from collections import Counter
            c = Counter(
                g.r16(base + x * 0x190 + y * 8 + 6)
                for x in range(100)
                for y in range(50)
            )
            print(f"REAL-INIT map histogram seed={seed:#x}: {dict(sorted(c.items()))}")
            print(f"seed at 0x9e77 mapgen entry: {g.seed_at_mapgen:#010x}"
                  if g.seed_at_mapgen is not None else "mapgen entry never hit")
            print(f"player ptr: {g.r16(0x40570 + 0x145):04x}:{g.r16(0x40570 + 0x143):04x}")
            if out:
                dump_grid(g, out)
                print(f"grid written to {out}")
            draws = os.environ.get("DRAWLOG")
            if draws:
                with open(draws, "w") as f:
                    for limit, s, caller, chain, actor in g.draw_log:
                        frames = ";".join(f"{c:#07x}" for c in chain)
                        f.write(f"{limit},{s:#010x},{caller:#07x},{frames},{actor:#07x}\n")
                print(f"{len(g.draw_log)} one_to draws logged to {draws}")
            return
    game = BootedGame(keys=keys, trace_int=trace)
    if os.environ.get("BOOT_TRAIL"):
        game.enable_trace()
    outcome = game.run(max_insns)
    print(f"outcome: {outcome} at {game.where()}")
    print(f"console: {bytes(game.console)[:400]!r}")
    print(f"int10 calls: {len(game.int10_calls)}  port writes: {len(game.port_log)}")
    print(f"rng seed @0x53400: {game.r16(0x53400):#06x}{game.r16(0x53402):04x}")
    print(f"depth [4057:0x120]: {game.r16(0x40570 + 0x120)}")
    print(f"grid ptr [4057:0x108]: {game.r16(0x40570 + 0x10a):04x}:{game.r16(0x40570 + 0x108):04x}")


if __name__ == "__main__":
    main()
