# What is actually blocking the remaining ports

Measured 2026-07-29 on `hybrid-port`, at 159 of 322 reached ported.

154 reached functions are still unported. Only four sit on the frontier (all
callees ported), which made the frontier look like the whole story. It is not:
the rest are blocked behind a small number of shared callees. Ranked by how many
unported functions each one blocks:

| callee | blocks | instrs | note |
|---|---|---|---|
| `0x077EB` | 14 | 178 | |
| `0x3F4E3` | 11 | 23 | `vsprintf` — see below |
| `0x3C5BD` | 7 | 105 | |
| `0x0E7C6` | 7 | 597 | |
| `0x3EC82` | 6 | 44 | |
| `0x017EC` | 5 | 180 | |
| `0x337FB` | 5 | 61 | |
| `0x1CFF3` | 5 | 43 | |
| `0x0CD9D` | 5 | 114 | |

Work this list, not the frontier. `0x3F4E3` is 23 instructions and unblocks 11
functions; `0x3EC82` is 44 and unblocks 6. Those are the cheapest moves
available and neither is on the frontier, so `tools/nextports.py` will not
suggest them.

## Two harness gaps `0x3F4E3` exposes

It is `vsprintf`: it clears the destination, then hands a formatter the varargs
list, the format string, the destination, and a per-character writer as `cs:6`.

1. **The callee pops.** There is no `add sp` after the call — the formatter at
   `0x3DFC1` removes all eight words itself. `Machine::call_with` pushes *and*
   removes, so using it would move SP sixteen bytes too far. A variant that
   leaves the arguments to the callee is needed.

2. **It takes the address of its own argument slots.** `lea ax, [bp + 6]` and
   `lea ax, [bp + 0xe]` pass pointers *into the caller's frame* — the
   destination pointer is passed by reference so the formatter can advance it,
   and the varargs list is just where the remaining arguments already sit. A
   port needs to name the address of argument *n*, which nothing on the trait
   currently offers. `write_arg16` proves the harness knows where they are.

Both are small. Neither was validated here — recorded rather than guessed at,
because a wrong `vsprintf` would corrupt every string the game prints and the
shadow comparison cannot see a heap destination (see the `realign_buffer` note
in `crates/dos/src/shims/turbo_c.rs`).

## `0x3EC82` is `delay()`, and it is not like the others

44 instructions, unblocks 6, and it cannot be ported the way everything else
has been. It is a **calibrated busy-wait**: on first use it times a BIOS tick at
`0040:006C`, works out how many iterations make a millisecond, stores that in
its own code segment at image `0x3EC80`, and thereafter spins that many times
per millisecond asked for. The spinning is the function. Its only product is
elapsed time.

Every port so far has been a value or an effect, and the harness gives a ported
call a fixed `instruction_cost` to charge the virtual clock. That is wrong for
this one: `delay(500)` and `delay(5)` must charge different amounts, and nothing
on the trait lets a port say how much time it consumed.

Two consequences:

- **Before this can be ported**, a port needs a way to advance the clock by an
  amount it computes. Otherwise every delay in the game becomes the same length
  and the animations, sound effects and blinking tile all drift.
- **For step 2** (removing the interpreter): this is where the game's timing
  actually comes from. Right now it works because the interpreter executes the
  spin at a known instructions-per-tick. With no interpreter there is nothing to
  spin, and `delay()` has to become a real sleep against a real clock. That is a
  deliberate change of mechanism, not a translation, and it should be decided
  before the interpreter is removed rather than discovered afterwards.

Its calibration helper at `0x3ECDD` is a separate entry and also unported, which
is why `0x3EC82` never appeared on the frontier.

## Open: the help screen is not drawn by the ported build

Found 2026-07-29 by widening the golden script to press the game's own commands.

Pressing `?` makes the two runs disagree: **emulated 52511 pixels, ported 53761**.
Removing `?` alone makes them identical at 53761 either way, so it is that key and
nothing else.

The direction is the useful part. 53761 is what the map alone lights, and it is
the *ported* run that stays there — so the emulated run replaces the map with the
help screen and the ported run **never draws it**. This is not a rendering
difference in the help screen; the help screen is absent.

Ruled out by removing each and re-measuring, with no change:

- `draw_window_border` — the obvious suspect, since a bordered window is what a
  help screen would use and this port had never been reached before
- `draw_map_square` and `draw_map_square_at`

So something upstream of the drawing is swallowing the key or failing a test that
decides whether help is shown. `drift` calls it within tolerance and reports the
run as tracking, which it should not for a whole screen — the 2.4% threshold is
too loose to catch a missing screen and that is worth tightening.

Note this is a port that *is* wrong and that per-call shadow comparison reports
as clean, like the three withdrawn ones. The difference is that this one is still
installed, because it has not been identified.

### A stronger clue: `draw_string_and_advance` cannot be removed

Removing that port and falling back to the original makes the screen far *worse*
— 2502 pixels against the emulated 52511, near-blank, and `drift` calls it a real
divergence. Falling back to the original should always be more correct, never
less. So the ported `0x175F` and the original `0x175F` are **not equivalent**, and
something else in the port set is relying on the ported behaviour.

The likely relationship: `draw_map_square` (`0x36F9C`) calls `0x175F` for its text
path. If that call passes something the ported version tolerates and the original
does not, the pair only works together — which would also explain why `bisect`
reports `draw_map_square` as SHORT when it is the only port installed.

This also revisits a claim made earlier and committed: that `0x175F`'s odd stack
handling — one argument pushed, two popped — "does not survive porting". That was
asserted because the port compared clean. It is now in doubt, and the asymmetry
is the first thing to re-examine.

Order to work this in: `0x175F`'s stack behaviour first, then how `0x36F9C` calls
it, then the missing help screen — which may be the same fault seen from the
other end.

### The dependency is not `0x175F`'s own correctness

`move_to` takes two coordinates and the port was passing one; that is fixed. It
changed no pixels, because the stale word already sitting where the callee looked
happened to hold the right value — which is exactly why the fault survived so
long.

But removing the port still collapses the screen to 2502 pixels after the fix, so
the dependency is not about this function being right. Measured three ways:

| ports installed | `0x175F` | pixels |
|---|---|---|
| none | emulated | 52511 (correct) |
| all 159 | ported | 53761 |
| all 158 others | emulated | **2502** |

The last row is the strange one: the *original* function, running among ported
callers, is what breaks. So a caller is invoking it in a way the original cannot
serve and the port happens to tolerate. `draw_map_square` (`0x36F9C`) is the
candidate — it calls `0x175F` through `call_with` with the two words of a far
pointer, which is what the original's own caller at `0x37088` pushes, so the
argument list is not obviously wrong and the difference must be in how the call
itself is made.

This is the thread to pull, and it is more interesting than it looks: whatever it
is affects every port that calls another through `call_with`, which is most of the
recent ones.

### The mechanism: `call_far` detects return by watching the stack pointer

`Machine::call_far` (crates/dos/src/machine.rs) pushes a four-byte return address
that can never be reached, then single-steps until `SP` climbs back to where it
started. That works only for a callee whose net effect on the stack is exactly
zero.

It is not a safe assumption in this program. Turbo C leaves arguments for the
caller to remove, so most functions balance — but the ones that matter here do
not:

- a callee that removes its caller's arguments (`vsprintf`'s formatter does) ends
  with `SP` *above* `settled`, which never equals it
- two calls sharing an argument (`0x175F` does this with `move_to`) pass through
  `settled` mid-flight, so the loop can return while the callee is still running

Either way it silently runs up to 2,000,000 instructions of whatever follows and
then returns as if nothing happened. That is a plausible cause of the 2502-pixel
collapse and of `bisect` reporting `draw_map_square` SHORT, and it would also
explain why the `vsprintf` port wrecked the stack: not the argument list, the
return detection.

**This is a harness fault, not a port fault**, and it undermines every port using
`call_with`. It is now fixed: `call_far` watches for `CS:IP` arriving at the
sentinel and leaves the stack pointer wherever the callee left it.

**The fix did not retire any of the open bugs.** Removing
`draw_string_and_advance` still collapses the screen to 2502 pixels, exactly as
before, so the prediction above was wrong. The fix is kept because the old
behaviour is demonstrably incorrect for a callee that removes its own arguments --
it would run two million instructions rather than return -- and because
`vsprintf` cannot be ported without it. But it explains none of what is still
open, and the guesses in this file should be read with that in mind.

### Instrumenting found the actual symptom: a palette call goes missing

Reading the whole `drift` report rather than the pixel line answers it much
better than six hypotheses did:

```
                         emulated       ported       gap
pixels lit                  52511         2502     95.2%
palette calls                   5            4     20.0%
```

**One palette call is missing.** The screen is not misdrawn -- it is drawn and
then displayed through a palette that was never fully set, which is why it is
near-black rather than wrong. The pixel count was a symptom two steps removed
from the cause, and staring at it was the mistake.

The direction is the useful part again: *removing* the port loses the palette
call, so the original `0x175F` takes a path its ported replacement does not when
called from `draw_map_square` (`0x36F9C`). Something in how that call is made
suits the port and not the original.

Tried and ruled out: making `call_with` restore the stack pointer instead of
adding to it. No change -- still 2502 pixels and four palette calls. It was also
reverted on principle even though it is arguably more robust: restoring the stack
pointer *masks* a callee that does not balance, where `add sp, N` reproduces what
the original does and would expose one. Faithfulness is worth more here than
robustness.

Seven hypotheses have now been tried and all seven were wrong, including two that
were consequences of deliberate changes rather than guesses about unread code.
Stop hypothesising.

Next, and only this: log every entry to `0x175F` and to whatever makes the fifth
palette call, with arguments and the surrounding stack, in both configurations,
and diff the two logs. The missing palette call is one specific call at one
specific moment; find which one it is before theorising about why.

### The palette was never wrong; the check was

Printing the palette calls rather than counting them looked like it had found a
long-hidden divergence: call 1 read `(4098, 3939)` emulated against `(4098, 3685)`
ported. It had not. `4098` is `AX = 0x1002` -- INT 10h AH=10h AL=02, "set all
palette registers", whose input is a seventeen-byte table at `ES:DX`. **`BX` is not
an input to that call.** The recorder was storing `BX` for every palette call and
so, for that one, comparing a scratch register.

The recorder now stores what identifies each call: `BX` where `BX` is the input,
and a rolling checksum of the seventeen-byte table where the table is. The two
runs then agree exactly, and `drift` verifies palette *contents* for the first
time -- something it never did when it was counting calls.

So this is a harness fault fixed and a real gap closed, but no game bug found. The
claim that a palette entry had been wrong all day was mine and it was wrong.

### The instrumentation found a divergence that was always there

Printing the palette calls instead of counting them, in the healthy
configuration:

```
  0  emulated (4096, 0)       ported (4096, 0)
  1  emulated (4098, 3939)    ported (4098, 3685)   <--
  2  emulated (4096, 0)       ported (4096, 0)
  3  emulated (4096, 14592)   ported (4096, 14592)
  4  emulated (4096, 0)       ported (4096, 0)
```

Superseded -- see the section above. Call 1's difference was `BX`, which that call
does not read.

The missing fifth call in the broken configuration is a separate matter: that run
simply ends before the final palette reset.

## Correction: the comparison does not miss heap writes

Four ports were withdrawn on 2026-07-29 for breaking the game while comparing
clean, and all four were explained by the shadow snapshot only covering the load
image. **That explanation is false.** `shadow_call` journals writes rather than
snapshotting a range: `Memory::store` is the single point RAM changes and records
every write with its address, so the journal covers the whole megabyte.

The claim was repeated many times before `memory.rs` was read. Whatever the four
have in common, it is not unseen heap writes, and no replacement explanation
should be adopted without measuring. A concrete starting point: `realign_buffer`
was compared on exactly one call, matched along all thirty instructions, and the
session still died -- so the fault was not in that call's writes.

## RESOLVED: there was never a help-screen fault

The whole of the investigation that used to be recorded here chased a phantom, and
it is deleted rather than left to mislead. What was actually wrong was `drift`.

The game is turn based: it draws the consequences of a key, then waits for the
next. `drift` sampled the screen after a fixed number of instructions, which
catches it mid-turn -- and because a ported call is charged a *declared* cost
rather than the one it really takes, the two runs sit at slightly different points
when sampled. The help screen being dismissed then landed on opposite sides of the
final frame: the emulated run still showed help, the ported run had moved on. That
read as 2.4% of the screen differing while both runs were entirely correct.

Two measurements settle it. With `?` as the last key and nothing after it, both
runs draw help *identically* -- 11056 pixels, 0.0%. And letting each run continue
until it is waiting for input before sampling gives 0.0% on everything, screens
included, at 53761 pixels each.

`drift` now settles to a turn boundary before looking. The lesson is worth more
than the bug was: compare the same moment in the *game*, not the same moment on
the clock.

Also retired by this: the "coupling" around `0x175F`, the near-blank screens from
single-port runs, and `culprit.rs`'s hunt for a guilty port. Those were all
measurements of a partly ported game quitting out of a blank menu, which is a
consequence of installing a subset and not a defect in any port.

## `0x077EB`: the wrapping message printer, 154 callers

The busiest unported function in the program and the top of the leverage list.
Partly decoded 2026-07-29; recorded so it is not started from nothing.

It takes a string as a far pointer at `[bp+6]`/`[bp+8]` and a 0x5A-byte local
buffer at `[bp-0x5A]`.

1. Measures the string with `0x1D0CA` (`23CC:150A`) and compares the width against
   a limit held at `0x59A4:0x0C`.
2. If it is too wide, walks *backwards* from that limit looking for a space
   (`0x20`). On finding one it copies the tail into the local buffer via
   `0x1D058` (`23CC:1498`), then writes a `0` over the space -- so the string is cut
   in place at the last space that fits and the remainder is kept for the next
   line. That is the wrap.
3. Consults `0x59A4:0x16` and then `0x4867:0x139`, comparing against 4 in one case
   and 5 in the other, and calls `0x757E` (`cs:0x9E`) when they match. Two similar
   states with different thresholds -- worth reading carefully rather than
   assuming they are the same test.
4. Then computes a position from `0x4867:0x0C`, `0x59A4:0x9A3` and `0x59A4:0x9A9`
   and carries on past instruction 70.

Callees, all reached through the machine so their port status does not matter:
`0x1D0CA`, `0x1D058`, `0x757E`.

Note the buffer is a local of 0x5A bytes and its address is passed to `0x1D058`,
so a port needs [`Machine::scratch`] rather than [`Machine::argument_address`] --
this one is the function's own workspace, not one of its arguments.

## A category that cannot be ported yet: anything that blocks on input

`0x38D78` (38 instructions, 8 callers) waits for a keystroke and echoes it. The
port is correct as far as it goes and still breaks the game: the script got through
two keys instead of forty-nine.

The reason is structural. The port reaches the blocking read through `call_with`,
which goes through `call_far`, which single-steps until the callee returns. A
blocking read never returns -- it asks the machine to *stop*, so the driver can
deliver a key and resume. `call_far` sees the stop, gives up, and returns whatever
happened to be in AX.

**`call_with` runs to completion and cannot suspend.** Every function that waits
on input is therefore unportable until it can, and several remain. Settle that
before attempting them, rather than discovering it once per function.

Note this failure was invisible to the per-call comparison -- the function blocks,
so it is never compared -- and obvious in `drift`, which reported 2 keys against
49. Now that `drift` settles to a turn boundary its numbers can be trusted, and it
is the right check for anything input-shaped.

## The four pieces of machinery the rest of the port needs

Established by attempting ports and measuring, not by reading ahead. Each is small;
together they gate most of what is left, and each was discovered the expensive way.

1. ~~**A near call from a port.**~~ **Done.** `Machine::call_near` stacks two bytes
   of sentinel and watches IP; `Machine::call_near_with` is the port-facing form.
   `0x25A3` is ported on top of it. Any port reaching a driver internal now can.

2. **A tail transfer.** `0x1A0B` is `push es; push bx; retf` -- continue somewhere
   and do not come back. Still missing. `0x25A3` had the same shape and was ported
   by *calling* the jump target and then returning, which reaches the same registers
   and memory by another route; that is sound only while the target ignores the
   stack it was entered on. It holds there, on the evidence of the screen matching
   exactly with 7,369 calls going through it. `0x1A0B` jumps through a pointer the
   caller supplies rather than to a fixed place, so the same trick is a weaker bet
   and the faithful version is still worth having.

3. **A suspendable call.** A port that calls a blocking read cannot work: blocking
   asks the machine to stop so the driver can deliver a key and resume, and
   `call_far` sees the stop and returns garbage. Cost the `0x38D78` port, and
   several input-handling functions remain.

4. **A port that consumes its own time.** `Machine::spend_milliseconds` exists and
   nothing uses it. `delay()` at `0x3EC82` needs it plus a way to reproduce its
   self-calibration, which writes into its own code segment.

Everything else on the leverage list is ordinary work. These four are not, and doing
them first would turn several currently-unportable functions into ordinary ones.

## State as of 2026-07-29, end of the Fable session

178 of 322 reached ported; no divergences; drift 0.0% on keys, speaker, pixels
and palette contents. This session added 18 net ports and retired two harness
faults that had been mislabelled as port faults.

Done from the old lists: the near call (`call_near_with`), `vsprintf`
(`format_into_string`, verified on 73 calls -- its two failures were the old
`call_far` and the jump-table/CS trap respectively), `creature_can_see` (fixed:
the original tests arrival *before* stepping), the status panel (seven lines
plus the refresher), the message-area printer decoded in full.

### The one live landmine: 0x757E + 0x77EB are one unit

The message scroller at 0x757E ends by falling off its last instruction into
0x77EB, re-running the printer as a tail-merge. A ported printer that reaches
the scroller through call_with recurses through its own hook until the host
stack overflows -- found from a core dump, reproduced, both withdrawn. Port them
as one unit: a Rust scroll that ends by doing what the fall-through does. The
golden script never fills the message area, so nothing verifies that path yet;
widening the script to force five messages in one turn should come first.

### Known-wrong constant in withdrawn code

The withdrawn read_key_and_echo (bgi.rs) has AWAIT_KEY = 0x4_52E4; the original
lcall is 0xC2D:0x3114 = image 0x72E4. Fix when the blocking-call machinery
exists and that port returns.

### Still-blocked categories, unchanged

Blocking-input calls (0x38D78 etc.) need a suspendable call_with; delay()
(0x3EC82) needs its self-calibration story; 0x1A0B/0x2625/0x3E36 need tail
transfer or register-shaped entry. The big ordinary targets are 0x20357 (783
instructions, the largest reached function) and 0x0E7C6 (597, blocks 8).

## Plan for the scroller/printer pair (written 2026-07-29, end of session)

The pair 0x757E+0x77EB is the biggest unlock left (154 call sites) and its
scroll path is the proven landmine. Verify it WITHOUT hunting for a five-
message turn: write a harness example (like shadow.rs) that boots the golden
session to in-game, then calls 0x77EB directly through call_far at its true
split with a test string, six times -- first against the original (hook
filtered off), journal the writes and pixels; roll back; then with the ported
pair installed; compare. That exercises print, wrap, and the scroll exactly,
deterministically, with no key bindings needed.

Port shape: scroll_messages_abi(0x757E) does the pixel scroll and dec, then
ENDS by running the printer body on the arguments of the OUTER printer frame
(the original falls off its end into 0x77EB); show_message_abi calls the shared
Rust scroll function directly rather than through call_with, which removes the
recursion mechanism entirely. Both hooks installed together.

Also remaining: suspendable call_with for 0x38D78-class functions; delay();
the two tail fragments 0x1A0B/0x2625 and the register-shaped 0x3E36 (C startup
argv scanner, 2 calls at boot, low value); then the ~150 behind the blockers.

## Frontier state at the end of the Fable window (2026-07-29)

189 of the reached set ported; 135 remain; accuracy exact on every measure and
the printer harness green. Top blockers, freshly computed:

| function | blocks | instrs | callers | note |
|---|---|---|---|---|
| 0x0E7C6 | 8 | 597 | 16 | undecoded |
| 0x3C5BD | 7 | 105 | 8 | malloc; take_from_block's callee |
| 0x017EC | 6 | 180 | 7 | BGI font/driver file loader |
| 0x3EC82 | 6 | 44 | 6 | delay() — needs the clock story |
| 0x06BF2 | 6 | 240 | 34 | effect-expiry walker; head decoded: hero-only 0x49 records clear variant flag bits (table 0x4CA50 +9/+0x17); NEXT TARGET |
| 0x1CFF3 | 5 | 43 | 5 | take_from_block — interaction fault, bisect first |
| 0x37499 | 5 | 1038 | 60 | the biggest remaining; likely overshoot-inflated like the visitor was |

Small frontier items also open: 0x1A64/0x1CFF/0x1F97 (driver wrappers with
register conventions, one caller each), 0x3DFF6, 0x2450/0x262F/0x26B9.
Jump-entry category: 0x5AB (written, uninstalled), 0x1A0B, 0x2625, 0x3E36.

## 0x37499 is the sound jukebox, and delay() needs no new machinery

The 1038-instruction, 60-caller blocker is a 21-case switch on the effect
number (0..0x14), gated on the sound flag at 0x59A4:[0x18]; each case is a tone
sequence. Real extent runs to the retf at 0x37EB5.

The delay() question dissolves: a port calling the ORIGINAL delay through the
machine works today -- call_far single-steps the spin, each step advances the
instruction clock, so time passes at exactly the emulated rate, and a 100ms
delay is ~190k instructions, inside the 2M budget. The spend_milliseconds
primitive is only needed on the day the interpreter goes.

So the jukebox ports mechanically: 21 sequences of start_sound/stop_sound/
delay through the machine, verified case by case against the speaker-write
stream (drift counts speaker writes; the golden session plays effects). Cached
listing: scratchpad/big.lst; regenerate with tools/disasm.py 0x37499.

### Jukebox porting notes

Every case is straight-line sequences of three primitives:
- `lcall 0x3E35:0x1C66` = 0x37EB6 = play_warble(start, end, step) -- PORTED
- `lcall 0x46D8:2` = 0x3EC82 = delay(ms) -- run the original via call_at
- `lcall 0x470F:0x1E` = 0x3F00E = the raw random word (used as rand%N+M)
plus small si-loops in a few cases. The listing is regular enough that a tiny
parser over the disasm output can транscribe the 21 cases into Rust calls
mechanically -- safer than hand-copying a thousand frequency/duration numbers.
Verification: drift's speaker-write count covers the golden session's effects
(start_sound 177 / stop_sound ~6.4k in a 25s game run); case-by-case, a
harness like printer.rs can call effect N directly and compare port-write
streams.

### Jukebox case map (parser survey)

Cases 0 and 10 are pure warble/delay straight lines. The rest need eyes: most
carry si-loops around warble calls; cases 7/13 call 0x3E35:0x1CDE (image
0x37F2E) and case 8 calls 0x3E35:0x1CA8 (0x37EF8) -- two sibling tone
functions next to play_warble, likely rising/falling single sweeps, decode
before porting; cases 5/16/17 push a computed register (read the lines);
18/20 start `xor dx,dx` (a long value for something). A transcription parser
is in tools/jukebox_parse.py -- extend it per pattern rather than hand-copying
the thousand numbers.

## Tag-chain ledger (2026-07-30, all measured)

FIXED: run_tag_through_items dropped its walk cursor -- the original stores
every advance (and the terminating null) in the caller's argument slot. Found
by seed-sweeping verify sessions (seeds 5555/6666/7777 reproduced it; all
clean after the fix). Exact per-path costs added at the same time.

STILL FAILING LOCKSTEP, pre-existing, measured tonight:
- any_effect_handles: counters identical, pure cost drift ~14/call over 377
  calls -- constant cost on a data-dependent walk; needs per-path set_cost.
- run_tag_through_holder: same class.
- run_tag_through_items: state diverges at keys 42-43 (RNG first, then game
  clock) with zero drift, unchanged by exact costs. Hypothesis with evidence:
  a dispatched handler BLOCKS on a keystroke inside the port's call_with, the
  port is abandoned and re-run whole on the next key, re-drawing randoms the
  emulated original (which resumes mid-handler) draws once. Trap 4 at one
  remove: a port is only re-runnable if nothing beneath it can block. If
  confirmed, items/holder must stay emulated until ports can suspend, like
  the input pump. Shadow and drift pass either way -- shadow leaves blocked
  calls uncompared, which is exactly the hole.

## OLD NOTE (superseded by the ledger above): run_tag_through_items chain misses a handler write (2026-07-30)

Found by the strengthened verify gate the night the never_returns category
landed. With furnish_world_tables hooked, the verify session's clock phase
shifts a tick and the game builds a DIFFERENT dungeon; in that dungeon the
shadow comparison catches run_tag_through_items (0x73F3): the original's
chain writes a word 0x0102 to an effect record (5C49C in that run) that the
ported chain leaves alone -- a handler-dispatch path through
run_tag_through_holder (0x7321, `lcall es:[bx+0x16d1]` through the HANDLERS
table) that the golden dungeon never exercises. 100%-verified on the golden
session, wrong on at least one other dungeon. furnish_world_tables' own port
is CLEAN (furnishprobe: full-memory compare of the never-returning stretch,
zero data differences) but is left uninstalled until this is fixed, so the
shadow gate stays meaningful. To reproduce: reinstall furnish's table entry,
run shadow. To fix: dump the divergent call's Comparison.executed offsets,
find the branch the original takes, align the port's walk/dispatch.

## 0x0E7C6 is the item factory (decode started)

Args: (class, kind-or-minus-one, variant?, level clamped 1..0x1E). Class table
0x44C67, kind entries eleven bytes, variants through the pointer at +5. A kind
of -1 rolls one: cs:0x129B (image 0xE2AB, count of kinds in the class?) then
roll_die, minus one. Sixteen callers; heavy RNG ordering, which will make the
shadow comparison decisive. Listing cached at scratchpad/factory.lst.

### Factory chunk 2 (0xE838-0xE94A)

A variant of -1 rolls one: cs:0x121D(variants, level, kind_flags at kind+9) counts
the eligible variants, roll_die, minus one. Then the build loop starting at the
allocator 0x3B8F:0x342 (image 0x33B32): each new record is doubly-linked onto the
item being built (flags |= 1 marks continuation records -- the same bit the walkers
skip), and filled: [8]=level, [0xB]=variant byte+0x14, [0xC]=variant byte+0x13,
[0xF]=variant index, [0x13]=class, [0x12]=kind -- corroborating every field offset
the item walkers use. Loop control at 0xED32; continue from listing line 140.

### Factory chunk 3 (0xE94D-0xEA5A)

Per built record: if variant flags(+0x1F) & 0x200, roll the variant's dice
(0xC2D:0x1753 = image 0x5923, args from variant +4/+6/+8?) and attach an armour
effect: cs:0x117A (image 0xD18A) with (record, 0x40A, 0x40A, roll, 0) --
seven words. A negative arg4 ([bp+0xe]) rolls an enchantment slot: cs:0x1249
(image 0xE259) counts, roll_die, minus one, doubled. Quality byte at record
+0xA: from class/10+2 when class byte set, else 10; plus roll(level). Then the
enchantment table at variant+0x15: entry chosen by [bp+0xe], each entry (idx*16
+ 0xA in DS 0x48BE = image 0x40AE0+...) rolls its own dice and attaches its
effect via cs:0x117A with kind 4. Helpers still to decode: 0xD18A (attach),
0xE259, 0xE22D, 0xE2AB (counters), 0x5923 (dice). Continue from listing line 240.

### Factory chunk 4 (0xEA5A-0xEB62): the magic rolls

Enchantment continues per variant flag word (+0x1F) and its pair (+0x1D):
- 0x800: attach effect kind 0xA with magnitude roll_dice(0, flags&0xFF, 4).
- 0x400 CLEAR: item flags |= 8.
- classes 4..6 jump to 0xED28 (skip the magic block entirely).
- +0x1F & 0x200: d20 < 14 -> item flags |= 0x200, attach effect kind 0x9B
  magnitude (level>=3 ? d(level/4) : 0), tag 0x40A; then d20 >= 11 -> 0xED3D.
- +0x1D & 0x400: d20 < 14 -> flags |= 0x100, magnitude (level>=3 ? d3 : 0)...
  (continues at 0xEB62; read from listing line 340).

The shape so far is uniform: flag test, dice, attach_item_effect (ported).
Remaining reading: lines 340-560 to the retf, then port the whole body.

### Factory chunk 5 (0xEB62-0xEC82): bonuses and the property list

To-hit and damage: effect 0x99 tag 0x408 with magnitude d?(+level/3)*2, effect
0x9A tag 0x409 with (level>=3 ? d(level/3) : 0). Another d20 >= 11 -> 0xED3D.
A negative arg5 ([bp+0x10]) rolls a property slot: cs:0x12D3 (image 0xE2E3)
counts, roll_die, then cs:0x134D (image 0xE35D) maps the roll to a property
index. Properties come from the list at variant+0x19: each index is a ten-byte
entry at image 0x41156 + idx*10 -- word flags (bit 0x8000 = magnitude is the
LEVEL and the entry names a variant in the master table), dice at +2/+4, value
at +6. The application loop runs 0xEC2B-0xED0D per property, then advances at
0xED1C. Remaining: lines 460-560 to the retf.

### Factory final chunk (0xEC82-0xEE14): properties applied, curses inverted

Each chosen property makes a record -- make_record(index, magnitude, 0,0,0)
where the magnitude is property dice d(+2)+(+4), or variant->[0xB] when flag
0x8000, or the LEVEL -- and hangs it on the item's contents chain at +0x14 via
0x1511:0x1E0B (image 0xEE1B, append_record, PORTED), chained flag = (entry+8
!= 0); a chained entry continues at index entry+8. The walk then advances to
the next word of the variant's property list until a zero ends it. The build
loop resumes at 0xE896 for continuation records.

The tail: a cursed item (flags 0x200) holding property 0x80 negates its 0x9B
magnitude; a blessed one (0x100) holding 0x80 negates 0x99 and 0x9A. Returns
the item in DX:AX. THE DECODE IS COMPLETE -- every helper is ported and
verified; what remains is the transcription of the body into Rust.

### Factory decode corrections (2026-07-30, found during the port — trust these over the chunks above)

The port (`manufacture_item`, gates all green, 1499/1499 blocks) found six
places the chunks above disagree with the listing:
1. **The build loop runs at most once** — the loop pointer [bp-0x2A/-0x2C] is
   zeroed at 0xED28 before the only backward jump is reachable, so the
   continuation-record linking at 0xE8B4 is dead code. (This is the loop the
   discarded first transcription got wrong.)
2. The attach helper cs:0x117A is image **0xE18A** (attach_item_effect), not 0xD18A.
3. **Property records roll no dice**: entry words +2/+4 pass RAW as
   make_record's handler/tag; magnitude is entry+6 or the clamped LEVEL under
   flag 0x8000; strength is master-variant +0xB under 0x8000, else 0.
4. The d20 continuation tests are **d20 < 11 stops** (jumps 0xED3D); >= 11 continues.
5. Quality byte comes from the **descriptor's** +0x13 byte (also copied to
   record+0xC), not the class argument; else 10; then += roll_die(level).
6. Armour attach argument order is (record.far, kind=0x40A, strength=0,
   magnitude=roll, tag=0x40A, handler=0).

### take_record probe results (delayprobe, 2026-07-29)

Driven directly after an emulated session, the port answers IDENTICALLY to the
original -- the same three record addresses 7CD3:07A8/07BC/07D0 -- at 108
instructions a call against the original's 85. The port's logic and its
constants are right. The session-level hang must therefore be an interaction:
with take_record hooked the session either loops in game logic or slows by
orders of magnitude somewhere. An unbounded drift run was started to measure
which but was killed before completing; the question is OPEN. Its callers are
0x66F1/0xE18A/0x21C29 (ported) and 0x6767/0xF8AB/0xF9B9/0x16536 (emulated).
MEASURED (2026-07-29, delayprobe): the port is NOT wedged -- the game itself
loops. The original session makes 852 records ending with the byte arena at
0x7A8; the ported session passed 0x97A within forty seconds and kept
allocating, its per-call answers identical and instant. Since every per-call
effect matches, the remaining difference is TIME: take_record's declared cost
(61) was never measured -- the fresh path really costs ~85 plus its nested
calls -- and the self-rescheduling timed events run on that clock, so a skewed
clock changes when they fire and how much the game spawns. The simple form of the
clock hypothesis is DISPROVEN: declared cost 85 (the original's own list-path
cost, with nested hooks matching naturally) still leaves the session looping.
Whatever diverges is subtler -- possibly a flag or register the callers read
that the comparison does not check (the realign_buffer lesson), since three of
the seven callers are ports but four run emulated and read whatever the
original leaves. Next: diff the FULL exit state (all registers, all flags)
between original and port on one boot-path call. The
probe technique (session under Emulate, flip to Port for direct calls, count
the arena) is in examples/delayprobe.rs.

Also observed at the title screen: the emulated warble drives the hooked
next_random and start_sound at ~26k calls/second -- the intro music is playing
tones through the ports, confirming the tone-sequence withdrawal restored it.
