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

## The help-screen fault, narrowed by bisection

`culprit.rs` halves the port set and keeps whichever half still shows the fault,
using "how many pixels are lit at the end" as the signal -- the help screen lights
about 52,500 where the map lights about 53,800, so a bright run is one where help
was never drawn. It first narrowed 167 ports to `draw_buffer` -- **and that answer was wrong**,
because the test itself was broken. It judged a run faulty when many pixels were
lit. A partly ported game renders its opening menu blank, the scripted keys land
on whatever that leaves selected, one of them quits, and the run then ends with
*few* pixels lit -- which the test read as "help was drawn". So any subset that
broke the game looked innocent and the search walked away from the fault. The tool
now narrows by **removing** ports instead, which cannot break a run because what
is removed falls back to the original.

Consistent with the answer having been wrong: removing `draw_buffer` does not fix
anything. Trivial ports do not
(`long_multiply`, `roll_die`, `compare_bytes` each alone leave help drawn), so it
is not the hook mechanism as such.

Testing the drawing ports one at a time is more revealing than the bisection was:

| port alone | pixels | |
|---|---|---|
| `draw_buffer` | 53761 | help not drawn |
| `draw_image_run` | 53136 | help not drawn |
| `draw_glyph_layers` | 3785 | near-blank |
| `draw_map_square` | 2236 | near-blank |
| `draw_window_border` | 2236 | near-blank |
| `set_draw_colour` | 52511 | correct |

Two things fall out. Several drawing ports produce a near-blank screen *alone*
while working in the full set -- the same 2502-pixel signature seen when
`draw_string_and_advance` is removed, so that coupling is not special to it. And
`draw_buffer` is the busiest wrapper in the program at 1,312 calls and **not one of
them has ever been compared**, because it draws and the screen cannot be rewound
between the two runs. Its registers and memory are unchecked by construction; the
only evidence it ever had was that the screen looked right with everything else
installed.

That is the real gap: the ports that draw are the ports that matter most for
accuracy and the ones the shadow comparison cannot touch. `culprit.rs` is the
first tool here that can judge them, because it judges by what ends up on screen.

### What the drawing-port failure is not

Measured with `culprit`, each ruled out:

- **not the `0x175F` coupling** -- `draw_map_square,draw_string_and_advance`
  together still give 2236, as does `draw_window_border,draw_string_and_advance`
- **not callees being emulated** -- `draw_map_square` with all seven of the
  functions it calls also ported still gives 2236
- **not near/far confusion** -- every BGI target it calls (`0x1F02`, `0x133E`,
  `0x16BC`, `0x21EC`, `0x1216`, `0x120B`, `0x13B1`, `0x12FD`, `0x1133`, `0x20D0`,
  `0x175F`) is a far function, so `call_with`'s far call is right
- **not `call_with` in general** -- `blast_around`, `total_effects`,
  `creature_in_view` and `make_record` all use it and each is correct alone
- **not the hook mechanism** -- `long_multiply`, `roll_die` and `compare_bytes`
  are each correct alone

What is left: `draw_map_square` alone makes the program *exit cleanly* (`bisect`
reports "program exited with code 0"), and the full port set somehow prevents
that. A clean exit is a decision the game makes, not a crash, so something is
reaching an error or quit path. **Find what prints before the exit.** The screen
at that point holds 2236 lit pixels, which is very likely a message; reading it
would probably name the fault outright, and no more hypotheses should be tried
before that is done.

### What is on screen when it exits: an empty frame

`cargo run -p dos --release --example culprit draw_map_square show` renders the
final screen as one character per 8x8 cell. It is **an empty window border and
nothing else**, and the machine reports `program exited with code 0`.

No message, so nothing to read -- but the shape says a great deal. A frame with
nothing in it is a menu whose contents were never drawn, and a clean exit means
the game chose to quit. So with this port alone the opening menu renders blank,
the scripted keys land on whatever item that leaves selected, and one of them is
Quit. The port is not crashing the game; it is making the game unreadable and the
script then walks it into quitting.

That also means the earlier readings of 2236 and 3316 pixels are **not measures of
this port's drawing at all** -- they are the height of a menu frame at the moment
the game gave up, reached before any map was ever drawn. Comparing them to 52511
was comparing two unrelated states.

Which raises the question that should have come first: **is a single-port run a
fair test?** Each port ought to be independently equivalent to the original, so in
principle yes. But every one of these ports was written, and checked, with the
whole set installed. If they are only correct together, that is worth knowing
plainly, and it is the difference between a port that is finished and a port that
merely passes.
