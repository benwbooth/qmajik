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
