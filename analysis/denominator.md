# What "all functions" counts

Measured 2026-07-29 on `hybrid-port`.

`analysis/callgraph.json` holds 782 entries. **87 of them begin inside the entry
before**, by a crude test: the gap to the next start is smaller than the
instruction count of the one before. They are alternate entry points and jump
targets in shared code, not separate functions — the graph extraction cannot
tell the difference and neither can that test.

The test is a **lower bound and imprecise**. It only catches an overlap when
every intervening instruction would have to be a single byte, so it misses real
overlaps: `0x025A3` (9 instructions, 9 bytes before the already-ported
`0x025AC`) is certainly one and is not in the 87. Do not quote 87 as the answer.

## It does not undermine the 322

Of the **322 reached** functions — the denominator progress is reported against
— only 5 are flagged, and 4 of those are already ported. So the reached set is
essentially free of double-counting and the progress fraction is honest. The
double-counting sits in the 460 never reached, which nothing is measured
against.

## What it does mean

Three reached entries cannot be hooked at an entry point at all, because they
are entered by jumping into the middle of shared code:

- `0x025A3` — falls into the ported `0x025AC` and jumps backwards to `0x025A0`
- `0x01A0B` — `push es; push bx; retf`, an indirect tail jump: control must
  *transfer*, not be called and returned from, or the target sees its arguments
  four bytes out
- `0x02625` — three instructions ending in a jump backwards out of itself

The first hypothesis to try was that porting their enclosing functions subsumes
them. **That is wrong for these three**: they are not inside another *reached*
entry that is missing, and `0x01A0B` needs something the hook table cannot
express — a tail transfer rather than a call. Whatever is done about them is a
decision about mechanism, not a matter of porting more functions first.
