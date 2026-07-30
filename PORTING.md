# Porting a function — the recipe

The hybrid runs the real MAJIK.EXE under an 8086 interpreter; a hook table
keyed by load-image offset replaces original functions with Rust as they are
ported. The game must stay playable and *measurably identical* after every
port. "It looks right" has broken this game four times; only the gates below
count.

## Workflow

1. **Read the original.** `python3 tools/disasm.py 0x<image_offset>` prints
   the annotated listing (needs the nix env, or `source <scratchpad>/env.sh`).
   The header names callers and whether it's a leaf. A `<jump table>` marker
   changes the rules — see trap 3.
2. **Check it isn't already ported** under another name: grep the offset in
   `crates/dos/src/shims/table.rs` first.
3. **Write the port** in the matching module under `crates/dos/src/shims/`
   (map.rs FOV/grid, records.rs records/effects/items, strings.rs text,
   bgi.rs drawing, driver.rs BGI driver, turbo_c.rs runtime, panel.rs status
   panel, rules.rs/mapgen.rs game rules). Copy the idiom of the neighbours:
   doc comment starting `/// Original: MAJIK+0x<offset> (<seg:off>), entered
   by <far/near> call, N instructions.`, named consts with a source citation
   for every address and magic number, no raw literals in code.
4. **Add the table entry** in table.rs (keep address order):
   `PortedFunction { name, image_offset, far, instruction_cost, run, returns, pops }`.
   - `returns`: declare EVERYTHING the callers read — under-declaring makes a
     wrong port pass clean (`Returns::Word` AX, `::Long` DX:AX, `::Carry`,
     `::Zero`, `::Ordering`, `::Regs(&[...])`).
   - `instruction_cost`: the exact instruction count for a single-path
     function; for multi-path functions any constant is WRONG — call
     `m.set_cost(n)` with the exact price of the path taken (see below).
5. **Gate it.** All three, in this order (each ~1–4 min):
   ```
   source <scratchpad>/env.sh   # or nix develop -c
   cargo build --release -q -p dos
   PROBE=<name> cargo run -q --release -p dos --example lockstep   # zero drift
   cargo run -q --release -p dos --example shadow 2>&1 | tail -20  # per-call
   cargo run -q --release -p dos --example drift  2>&1 | tail -5   # whole session
   ```
   `lockstep` must say "zero drift"; `shadow` must end "no divergences";
   `drift` must end "the ported run tracks the emulated one".
6. If a gate fails and the cause isn't found within a reasonable effort:
   **withdraw honestly** — remove the table entry, keep the code with a
   `/// WITHDRAWN --` doc comment recording exactly what was measured. A
   withdrawn port is progress; a lying port is poison.

## Exact instruction cost

The machine's clock is the instruction counter. A ported call retires no
instructions, so it is charged its cost — and if the charge is wrong the
clock drifts, a timer read crosses a tick boundary, and the game seeds a
different dungeon (this happened; it cost a day to find).

- Count instructions from the listing, per path: entry to first branch, each
  path's own instructions, the shared exit. Loops: count per iteration and
  multiply by the iteration count the port knows.
- Count each `lcall`/`call` the port replaces with `call_with` (+1 each, and
  any argument `push`/`pop cx` around it) — but NOT the callee's body: the
  machine retires those for real when `call_with` runs.
- Single fixed path → put the total in `instruction_cost`. Multiple paths or
  data-dependent loops → compute and `m.set_cost(total)` before returning.
- The lockstep gate verifies the count to the instruction. If it reports
  constant drift-per-call, your count is off by that amount.

## The traps (each of these shipped a clean-looking broken port)

1. **Exit registers.** Assembly callers (BGI/runtime internals) read ES, BX,
   CX, DX and flags after the call. If the original leaves anything
   meaningful there (`les bx` results, popped args, last arithmetic's flags),
   replicate it: `set_buffer` (ES:BX), `set_reg`, `set_flag`.
2. **Caller-visible argument slots.** Turbo C sometimes keeps a cursor in its
   own stack argument and callers reread it: `write_arg16(i, v)` back.
3. **Jump tables under rebased CS.** Calling an EMULATED callee that contains
   a jump table (disasm marks it) via `ref_at` sends the switch into the
   weeds. Use `m.ref_within(block, offset)` with the callee's true seg:off
   split from the listing header. Data refs are fine with `ref_at`.
4. **Blocking input.** A port that waits (`take_key` → None) is re-run whole
   on the next key: it must touch NOTHING before the key arrives. Take the
   key first, fold it as 0x72E4 does (ascii, or 0x100+scan when ascii==0),
   side effects after.
5. **Audio pacing.** Tone SEQUENCES inside one machine step are inaudible
   (the host samples the speaker once). Functions that sequence tones stay
   emulated; do not port them.
6. **16-bit offset wrap.** The original's `mul`+`add bx` feeds only the low
   16 bits into an offset. Use `u16 wrapping_mul/wrapping_add` + `ref_plus`,
   never u32 arithmetic on offsets.
7. **Tail-merged callees.** A function that falls off its end into another
   (`jmp` or straight fall-through near the end of the listing) must be
   ported together with it as one unit, or `call_with` recurses through the
   hook until the host stack dies.
8. **Near-identical siblings.** Functions that look like variants differ in
   one load-bearing detail (signedness, argument order, a dead-looking
   guard). Port each from its own listing; never consolidate on sight.

## Reference: the Machine trait (crates/dos/src/shims/machine.rs)

`arg16(i)`/`arg32(i)` stack args; `write_arg16` write-back; `reg`/`set_reg`;
`flag`/`set_flag`; `image(off)` linear address of an image offset;
`read16/write16/read8/write8`; `read_ref/write_ref` far pointers kept as the
original spelled them; `bytes_of(ref)` linear address; `ref_at` (data only),
`ref_within(block, off)` true split (code), `ref_plus(ref, off)` 16-bit
offset add; `null_ref`; `set_ref_result` DX:AX; `set_buffer` ES:BX;
`call_with(target, &args)` far call, `call_near_with` near; `take_key`;
`set_cost`. Ports see flat addresses only — no segment arithmetic in ports.

## Interactive ports: functions that wait, and functions that spin

The input-pump family (player turn 0x5E06, phase turn loop 0x4747, target
picker 0x1C04E) acts, waits for keys, and acts again — sometimes many keys
per call, with drawing between them. Three primitives make these portable:

- **`m.state()`** — words this hook keeps between waiting re-entries, empty
  on a call's first entry. Write what you have already done before waiting;
  read it back when the next key re-enters you; clear it when the call's
  work completes. Re-entry then *resumes* instead of repeating — no side
  effect runs twice, no die re-rolls.
- **Waiting with charge** — `m.set_cost(n)` before returning from a waiting
  entry charges the wait itself (a blink drawn, a poll made), keeping the
  clock moving the way the original's idle spin did. A wait with no
  `set_cost` stays free, as every existing blocking port assumes.
- **Boot-time delay calibration** — `delay` is ported and its loop rate is
  fixed at boot, so spin arithmetic is deterministic everywhere.

The verification standard for these: the original's own between-key spin
count depends on real-time key arrival — it varies run to run on real
hardware and with harness budget boundaries here, so instruction-exact
lockstep is category-inapplicable *while waiting*. What must still hold
exactly: the state trajectory at key-consumption boundaries (drift's
standard, plus the lockstep counters), and zero drift across every stretch
that does not span a wait. Tone-sequence functions (warble/sweep/trill,
jukebox) stay emulated regardless: their tone changes must land on separate
machine steps for the host to hear them, and a port is one step.
