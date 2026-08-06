# Turbo C round-trip reconstruction

This branch uses the historical compiler as a mechanical test:

1. recover readable Turbo C source;
2. compile it with the archived DOS toolchain;
3. compare each OMF public symbol with `MAJIK.EXE`;
4. reject every non-relocation byte mismatch;
5. use verified C as the specification for a later native Rust translation.

The Rust tools do not treat a plausible decompilation as proof. OMF `FIXUPP`
records identify bytes chosen later by the linker, and each such field must
have an explicit expectation in the candidate manifest. The verifier also
models TLINK's one-byte same-segment relaxation from a huge-model far call to
`PUSH CS; CALL rel16`; its external symbol and resolved image target are both
recorded instead of hiding the linked-size change with assembly.

## Whole-program status

The compiler-owned code reconstruction is **finished**. The current manifest
accounts for the entire `0x00000..0x3fe30` code image with 520 ordinary-C
publics that recompile byte-identically, exact modules from the archived
Borland libraries, and 20 bytes of reported linker alignment. There are no
remaining opaque game-code ranges and no assembly rewrites.

The independent whole-program reconstruction is **finished**. A deliberately
separate one-time `recover-layout` step reads the original and emits ordinary
Turbo C initialized-data sources plus explicit MZ relocation and linker-layout
metadata under `recovered/`. `independent-build` has no executable-oracle or
program-manifest input: it recompiles the recovered game sources and data,
verifies compiler-selected code from the resulting OMF objects, applies only
the recovered linker-selected fields, verifies the archived Borland modules,
and constructs the MZ file in Rust. Its 383,563-byte output has SHA-256
`42a786b1062c55fd49af19ddf747184ec650b629a7db85e26b70e33a930818cb`,
identical to the original.

**The author-style plain TLINK build is now byte-identical to the original.**
The `link` command compiles the recovered translation units with Turbo C 2.01
and links them with Turbo Link 2.0 exactly as the original author would have:
game objects plus the archived Borland libraries, no object rewriting, no
symbol normalization, and no reads of the original executable. Its output
matches `MAJIK.EXE` byte for byte — all 383,563 bytes, including the 10,610
MZ relocations in the original table order — with SHA-256
`42a786b1062c55fd49af19ddf747184ec650b629a7db85e26b70e33a930818cb`.

Reaching identity required recovering program structure the census could not
see: the original translation-unit boundaries. TLINK writes each object's
fixups as descending per-LEDATA runs, so the original relocation table's run
rhythm identifies the original object partition. The recovered fragments are
now consolidated into the original translation units — for example the whole
`C041D0` segment is one unit (`gameinit.c`), the cell modules share
`cellrm.c`, the parley/navigation region is one unit (`navall.c`), and the
list-cleanup routine is `menuall.c`'s first function. Data placement inside
each unit follows the original declaration order, including Turbo C's
automatic-array initializer templates, which are emitted at the defining
function's position in the source (sized tentative definitions ahead of use
make forward references compile to the original DS-relative forms).

The physical source tree therefore contains exactly the 19 historical `.c`
translation units. It has no generated `.inc` files and no `.c`-file includes.
Comments such as `Begin inlined source: sight.c` retain the former recovery
fragment name as a searchable section label; `sight.c` code now physically
lives in `source/typeall.c`, its real translation unit.

The old `--normalize-symbols` path and its `ARCH/` object extraction are now
legacy; the raw link needs neither. Reproduce the byte-identical build (the
output path must use DOS 8.3 components; omit `--reuse-objects` so every
translation unit is freshly compiled):

```sh
cargo run -q -p qmajik-recomp -- link \
  --manifest recomp/program.json \
  --toolchain recomp/toolchains/tc201 \
  --output recomp/build/native

cargo run -q -p qmajik-recomp -- exe-diff \
  --original original/game/qmajik/MAJIK.EXE \
  --rebuilt recomp/build/native/MAJIK.EXE
```

The mechanically recovered data chunks preserve exact initialization and are
ordinary C, but they do not pretend that every historical global has already
been assigned a semantic name. The old `rebuild` command remains a useful
provenance-guarded baseline, but unlike `independent-build` it directly copies
the original header and data. The three ordinary-C files in `candidates/`
investigate Borland graphics-library modules that can already be supplied by
the archived library; they are not the game's source tree.

`program.json` defines the whole-executable census. It scans every OMF module
in the identified Turbo C 2.01 huge-model libraries and classifies a candidate
as archived code only when every initialized compiler-selected byte matches
the executable. Current reproducible results are:

| Measure | Current result |
|---|---:|
| Heuristic call-graph entries | 782 |
| Entries in 81 exact archived modules | 252 |
| Entries at or beyond the code/data boundary | 79 |
| Game-source-recovery candidate entries | 451 |
| Unique Ghidra functions covering those entries | 448 |
| Mechanical C draft files exported | 445 / 448 |
| Ghidra decompilation failures | 3 / 448 |
| Game functions normalized into compiling Turbo C | **448 / 448** |
| Game functions recompiled and byte verified | **448 / 448** |
| Byte-verified source publics, including recovered missed entries | **520** |
| Byte-verified ordinary-C code | **229,619 bytes** |
| Exact archived Borland code | **32,041 bytes** |
| Opaque game-code gaps | **0 bytes** |
| Linker-alignment bytes in the code image | **20 bytes** |
| Recovered ordinary-C initialized data | **79,387 / 79,387 bytes** |
| Regenerated MZ relocations | **10,610 / 10,610** |
| Oracle reads during independent build | **0** |
| Independently rebuilt executable | **383,563 bytes, exact SHA-256** |
| Author-style plain TLINK build | **byte-identical, exact SHA-256** |
| Complete game rebuilt from recovered source/artifacts | **yes** |

The 79 excluded entries are addresses in data beginning at image offset
`0x3fe30` that the older call-graph heuristic mistook for functions. The 451
remaining entries are a recovery work list, not a claim that every entry is an
independent function. Ghidra currently folds four entries into containing
functions, yielding 448 unique functions. Function boundaries remain subject
to correction during recompilation.

Reproduce the library/source ownership census:

```sh
cargo run -q -p qmajik-recomp -- census --manifest recomp/program.json
```

Regenerate the decompiled static-data and layout artifacts (the only step that
is allowed to read the original):

```sh
cargo run -q -p qmajik-recomp -- recover-layout \
  --manifest recomp/program.json \
  --output recomp/recovered
```

Then perform the complete oracle-free build. Omit `--reuse-objects` for the
release proof so every game and data source is freshly compiled by Turbo C
2.01; use it only for quick local iterations after the objects exist:

```sh
cargo run -q -p qmajik-recomp -- independent-build \
  --layout recomp/recovered/layout.json \
  --toolchain recomp/toolchains/tc201 \
  --output recomp/build/MAJIK.INDEPENDENT.EXE
```

The independent command intentionally accepts neither `--manifest` nor
`--original`. Compare its finished artifact separately when auditing:

```sh
cargo run -q -p qmajik-recomp -- exe-diff \
  --original original/game/qmajik/MAJIK.EXE \
  --rebuilt recomp/build/MAJIK.INDEPENDENT.EXE
```

The `decompile` command creates a fresh headless Ghidra project, imports and
analyzes `MAJIK.EXE`, exports only entries classified as requiring game-source
recovery, writes `index.tsv` and `summary.json`, and removes its temporary
project. Run it inside the Nix development shell and choose an absent or empty
output directory:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- decompile \
  --manifest recomp/program.json \
  --output recomp/drafts/ghidra
```

The checked-in `drafts/ghidra/` corpus is deliberately headed “MECHANICAL
GHIDRA DRAFT.” It contains Ghidra types such as `undefined2`, synthetic global
names, and inferred signatures. It is neither Turbo C input nor evidence of
semantic accuracy. Its purpose is to make the entire remaining body available
for deterministic normalization instead of recovering functions one at a
time through an interactive UI.

The three mechanical export failures remain recorded in
`drafts/ghidra/index.tsv` at image offsets `0x20357`, `0x32991`, and `0x37499`.
They were recovered manually from the disassembly/control-flow graph as
`sight.c` code in `source/typeall.c`, `linemove.c` code in `source/itemall.c`, and `sound.c` code in `source/display.c`; the mechanical draft
corpus remains 445/448, but the verified source corpus is 448/448.

`sight.c` code in `source/typeall.c` recovers the sight-line traversal and duplicated terrain-cell
refresh logic at `0x20357`. Turbo C 2.01 accepts the ordinary C in huge model
with no warnings or assembly, and its 2,112 compiler-owned bytes verify exactly
after the recorded linker-selected fields are applied.

`splash.c` code in `source/display.c` recovers the five-way splash-screen artwork dispatcher,
including Hercules detection, display-mode-specific image selection, and the
original artwork coordinates. It recompiles byte-identically as ordinary C.

`effapply.c` code in `source/itemall.c` recovers definition-driven actor-effect application,
including amount scaling, effect-chain removal, status-message construction,
display invalidation, and actor-flag repair. It is byte-identical ordinary C.

`actmove.c` code in `source/effacts.c` and `source/menuall.c` recovers directional actor movement, collision handling,
leader-follow behavior, cell-chain dispatch, and movement-cost accounting. It
is byte-identical ordinary C.

`partyall.c` code in `source/worldsys.c` restores the original actor-generation translation-unit
layout around population, definition-driven actor construction, record
attachment, chain inspection, and layered-party creation. The three newly
declared functions at image offsets `0x0e3be`, `0x0e7c6`, and `0x0efaf` are
ordinary C and relocation-aware byte-identical; the full 13-public module
manifest additionally proves the recovered same-unit call layout.

`actdesc.c` code in `source/actorsys.c` recovers the related-owner description builder at image
offset `0x0f4df`, including record-chain naming, actor-state mutation, map-cell
updates, and conditional text randomization. Its 865-byte implementation is
ordinary C and relocation-aware byte-identical.

`relocate.c` code in `source/statall.c` recovers actor relocation at image offset `0x24dfc`,
including the guarded player path, old-cell display repair, randomized distant
placement, map-chain insertion, and view repair. Its 875-byte implementation
is ordinary C and relocation-aware byte-identical.

`efsprd.c` code in `source/typeall.c` recovers definition-scaled map-effect spreading at image
offset `0x20fef`, including clamped perimeter tracing, concentric application,
directional polarity, and processed-cell marking. Its 906-byte implementation
is ordinary C and relocation-aware byte-identical.

`wound.c` code in `source/navall.c` recovers escalating actor-wound handling at image offset
`0x2aa27`, including observer/player messaging, resistance checks, cumulative
damage, record-based protection, and the death path. Its 958-byte
implementation is ordinary C and relocation-aware byte-identical.

`track.c` code in `source/navall.c` recovers actor-tracking status propagation at image offset
`0x28d4f`, including proximity acquisition, nested status-chain scanning,
visibility messaging, relationship repair, and loss-of-track cleanup. Its
975-byte implementation is ordinary C and relocation-aware byte-identical.

`impact.c` code in `source/fightall.c` recovers actor-impact damage and displacement at image
offset `0x2d368`, including mitigation, player/observer messaging, death,
status-record construction, destination selection, and display repair. Its
983-byte implementation is ordinary C and relocation-aware byte-identical.

`newgame.c` code in `source/statview.c` recovers new-game actor setup at image offset `0x39dd8`,
including the prompt loop, actor creation, capacity scaling, randomized
starting inventory, node flags, and player-global initialization. Its
795-byte implementation is ordinary C and relocation-aware byte-identical.

`combatfx.c` code in `source/itemall.c` recovers escalating combat damage at image offset
`0x30ca8`, including resistance, status creation, follow-up effects,
reinforcement spawning and placement, and actor-list insertion. Its 837-byte
implementation is ordinary C and relocation-aware byte-identical.

`attack.c` code in `source/parley.c` recovers actor-to-actor attack resolution at image offset
`0x3506d`, including equipment accuracy, attacker/target modifiers,
visibility messaging, reaction delay, and target-link assignment. Its
1,037-byte implementation is ordinary C and relocation-aware byte-identical.

`applydef.c` code in `source/itemall.c` recovers definition-driven actor-effect application at
image offset `0x2fc35`, including record lookup and merging, actor-map
invalidation, flag mutations, status creation, and player/observer messaging.
Its 1,228-byte implementation is ordinary C and relocation-aware byte-identical.

`coreutil.c` code in `source/cellrm.c` and `source/display.c` and `source/gameinit.c` and `source/itemall.c` and `source/itemcmd.c` and `source/mapall.c` and `source/statall.c` and `source/typeall.c` and `source/worldsys.c` recovers twenty small game-owned functions: two panel clamps,
two map clamps, a far-pointer byte-clear helper, copy/append/length string
helpers plus a string comparator, a bounds predicate, two record initializers/accessors,
a map-cell state setter, a creature-flag clearer, a dice-roll accumulator, a
random text filler, a record-decay helper, a pointer-flag mask, and two
PC-speaker tone sequencers. All twenty are
relocation-aware byte-identical to their executable ranges. Reproduce both the
pure-C compile gate and every declared byte-verification manifest with:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- source-check \
  --manifest recomp/program.json \
  --toolchain recomp/toolchains/tc201
```

`random.c` code in `source/mapall.c` recovers the adjacent bounded and centered random helpers as
one module. Keeping them together reproduces Turbo C's original near
intra-module call; both functions are byte exact, including the far raw-random
and signed-long-remainder fixups.

`input.c` code in `source/gameinit.c` recovers the blocking BIOS key reader at `0x072e4`; its
ASCII/scan-code conversion and Turbo C BIOS-call fixup are byte exact.

`mapleaf.c` code in `source/fightall.c` and `source/gameinit.c` and `source/mapall.c` recovers six map-wide transforms and predicates. Its exact
objects establish that this source module used Turbo C's standard-frame option
(`-k`), which is recorded as a per-unit compiler setting. `listleaf.c` code in `source/gameinit.c`
recovers two far linked-list searches. `gameutil.c` code in `source/fightall.c` and `source/gameinit.c` and `source/itemall.c`, `tabcount.c` code in `source/actorsys.c` and `source/typeall.c`, and
`links.c` code in `source/gameinit.c` recover viewport tests, packed-table counters, direction
clamping, mode flags, and intrusive-list operations. All twenty routines
across these five small modules are byte exact.

`linkmore.c` code in `source/menuall.c` and `source/parley.c` and `source/poolmem.c` and `source/statall.c`, `recops.c` code in `source/effacts.c` and `source/fightall.c` and `source/itemall.c` and `source/navall.c` and `source/parley.c` and `source/statall.c`, `direct.c` code in `source/gameinit.c`, and
`recutil.c` code in `source/actorsys.c` and `source/navall.c` add list operations, far-call wrappers, direction decoding,
record construction, packed-sequence traversals, mark clearing, filtered-node
collection, and node-chain recycling. Their twenty-three recovered functions
are byte exact.

`gamewrap.c` code in `source/effacts.c` and `source/gameinit.c` and `source/itemall.c` and `source/statall.c` contributes five more exact ordinary-C routines that reset
runtime state, select UI modes, forward current-record actions, compose two
record operations, and accumulate a calculated record value. Its standard-frame
setting (`-k`) and every external-call or data-offset fixup are recorded in the
manifest rather than hidden by assembly rewrites.

`gridcalc.c` code in `source/statall.c` and `source/typeall.c` adds exact C for the eight-neighbour kind counter, the
four-transition predicate, and the cell value calculation. Typed 50-cell grid rows reproduce the original
400-byte row arithmetic, while typed direction and item-list tables preserve
the executable's four-byte direction links and far-data references.

`viewport.c` code in `source/menuall.c` reconstructs the visible-terrain copy loop, including its
24-row clipping behavior and blank-cell fill, as exact ordinary C.

`dispatch.c` code in `source/parley.c` and `source/typeall.c` reconstructs a typed indirect action dispatch through the
33-byte kind table and far-function-pointer table; the generated indirect call
is exact without inline assembly.

`spawn.c` code in `source/deitysys.c` recovers the level-scaled effect creation guard and both
effect records as exact C, including the list scan and the level-50 threshold.

`listgrid.c` code in `source/cellrm.c` adds the exact cell-list unlink path, including its skipped
flagged chain, bidirectional-link repair, cell-head replacement, and empty-list
grid update.

`actwalk.c` code in `source/gameinit.c` reconstructs three adjacent action-list visitors. Recovering
all three in one translation unit also reproduces Turbo C's original
same-module far-call sequence naturally, with no assembly padding or patching.

`gridinit.c` code in `source/mapall.c` and `noise.c` code in `source/display.c` add three exact ordinary-C routines for
whole-grid clearing, border construction, and randomized PC-speaker noise.
Their manifests account for every far call and global data reference, and the
grid initializer records the original module's standard-frame (`-k`) setting.

`actutil.c` code in `source/commands.c` and `source/effacts.c` and `source/itemall.c` and `source/navall.c` and `source/statall.c` adds six exact mode, selection, record-value, and randomized
action routines. `keylist.c` code in `source/poolmem.c` adds two exact keyed intrusive-list removals
whose typed far pointers naturally reproduce the original paired-word key
comparisons and far-pointer return values.

`partycol.c` code in `source/parley.c` recovers the bounded related-node collector. Its four-byte
state clear is expressed as the original long assignment, avoiding redundant
pointer reloads. `sweeps.c` code in `source/poolmem.c` recovers three exact 300-byte list sweepers
that reclaim nodes no longer referenced through three owner-record fields,
plus the exact table-driven reference-list rebuild that invokes all three.

`pool.c` code in `source/itemcmd.c` recovers the even-aligned 4 KiB pool allocator, while
`auraops.c` code in `source/itemall.c` and `position.c` code in `source/menuall.c` recover scaled effect updates,
eligible-effect consumption, and ordinary/linked/special position selection.

`screenui.c` code in `source/menuall.c` and `source/statview.c` adds exact table clearing, screen-row initialization, and
the five-stage processing dispatcher. `cleanup.c` code in `source/menuall.c` recovers the typed
intrusive unlink-and-recycle path. `effsweep.c` code in `source/actorsys.c` recovers both random
related-record selection and the all-kind related-record application loop.
All six routines are ordinary Turbo C with no assembly rewrites.

`listnew.c` code in `source/gameinit.c` reconstructs three typed record allocators/inserters, while
`eventnew.c` code in `source/gameinit.c` adds exact event construction and allocation. These five
routines are also ordinary C with no assembly rewrites.

`mapcell.c` code in `source/cellrm.c` adds four exact cell-object and cell-link removal/update
paths using typed 50-cell rows and pointer-slot tables. `release.c` code in `source/poolmem.c`
recovers exact allocation and release for 16-pointer bundles plus pooled node
chains. All seven routines remain assembly-free.

`nalloc.c` code in `source/poolmem.c` reconstructs the common 20-byte node allocator, including
free-list replenishment, heap fallback, failure handling, and field clearing.
`itempool.c` code in `source/poolmem.c` does the same for the mixed byte/word item-record pool.
`bigalloc.c` code in `source/poolmem.c` reconstructs paired primary/detail allocation for the
large-record pool, and `lrelease.c` code in `source/poolmem.c` recovers its full teardown and
recycling path. Both are ordinary C with no assembly rewrites.

`pathmark.c` code in `source/typeall.c` reconstructs the switch-driven integer line walker that
marks traversed map cells and stops on blocking terrain. Its arithmetic,
embedded jump table, and both far grid references recompile byte exactly.

`celladd.c` code in `source/cellrm.c` recovers both indexed cell-node and cell-object group
allocators, chain insertion, coordinate stamping, bidirectional link repair,
and map invalidation. Both functions recompile byte exactly. The apparent
secondary entry inside the node routine was removed from the declared-source
count because it begins in the middle of an instruction stream.

`itemaura.c` code in `source/fightall.c`, `nodepick.c` code in `source/commands.c`, `flinch.c` code in `source/statall.c`,
`leveluse.c` code in `source/itemall.c`, `charm.c` code in `source/statall.c`, and `wander.c` code in `source/itemcmd.c` and `source/statall.c` add exact C for an
action-kind gate, flagged-node selection, focused lingering-status reporting,
level-gated item activation, random charm escape, and random movement from a
stationary destination. Typed far pointers recover the original paired-word
comparisons and assignments, while the recovered message data preserves the
original text and relative offsets. All six compile without assembly rewrites.

`statusui.c` code in `source/statview.c` reconstructs twelve adjacent status-panel and rumor helpers:
hit points, energy, level, armor, mana and time rendering; editable and
single-key input; rumor-file selection; decimal/hex number parsing; rumor
decoding and display. Its initialized 123-byte rumor buffer and following text
block preserve the original relative data layout, while the Turbo C `getc`
operation is expressed directly from the archived `FILE` structure. The whole
unit is byte exact and contains no assembly rewrites.

`hazard.c` code in `source/fightall.c`, `clock.c` code in `source/deitysys.c`, and `listtext.c` code in `source/menuall.c` recover the
position-effect damage update, focused-actor time/date report, and text-list
entry builder. All three functions recompile byte exactly from ordinary C.
The independent fixup verifier proves each function's code bytes; it does not
yet claim a complete linked-program data layout for the text-list module.

`cellmark.c` code in `source/itemall.c` recovers the wall-appearance cell transition, display-grid
flag update, focused-actor map redraw, and original message. It recompiles byte
exactly from typed ordinary C.

`fear.c` code in `source/statall.c`, `uncurse.c` code in `source/effacts.c`, `bookfind.c` code in `source/commands.c`, `foodfx.c` code in `source/itemcmd.c`,
`sensitiv.c` code in `source/statall.c`, and `unlink.c` code in `source/gameinit.c` and `source/menuall.c` recover fear and curse reduction,
special linked-item selection, food-effect cleanup, sensitivity creation, and
the core flagged-chain removal routine. All six recompile byte exactly from
ordinary C; no assembly escape hatches are used.

`cursefx.c` code in `source/effacts.c`, `decay.c` code in `source/fightall.c`, and `effecttm.c` code in `source/itemall.c` recover the
three-record curse-effect constructor, probabilistic position-record decay,
and timed-effect countdown/message/removal path. All three recompile byte
exactly from ordinary C with their linker-selected fields verified.

`dlevel.c` code in `source/statview.c` recovers the dungeon-level heading renderer, including its
Royal City, City Sewers, and numbered lower-level branches. It recompiles byte
exactly from ordinary C using the original standard stack-frame convention.

`burnfx.c` code in `source/effacts.c` recovers the three-way conditional damage handler, including
its eligibility checks, combat disengagement, actor-specific messages, damage,
and death dispatch. It recompiles byte exactly from an ordinary C `switch`.

`resist.c` code in `source/statall.c` recovers the two-list resistance accumulation and randomized
target check. Its ordinary C linked-list loops recompile byte exactly.

`dispatch.c` code in `source/parley.c` and `source/typeall.c` recovers the linked effect walk and indexed far-handler
dispatch. The handler table is expressed as an ordinary typed C function-pointer
array, and the complete routine recompiles byte exactly.

`relocate.c` code in `source/statall.c` recovers long-distance random position selection, display
cell invalidation, record detachment, validation, and final placement. It
recompiles byte exactly from ordinary C.

`itemdrop.c` code in `source/itemall.c` recovers inventory-head maintenance, doubly linked-list
unlinking, item-definition lookup, status formatting, and record release. It
recompiles byte exactly from typed ordinary C.

`countamt.c` code in `source/fightall.c` recovers capped effect-amount accumulation across both the
actor chain and all sixteen equipment chains. Its nested ordinary C list walks
recompile byte exactly.

`effwalk.c` code in `source/itemall.c` recovers a mutation-safe nested effect walk, including its
flagged-node skipping, typed handler-table calls, continuation selection, and
owner-chain termination. It recompiles byte exactly from ordinary C.

`levelsup.c` code in `source/mapall.c`, `freeact.c` code in `source/effacts.c`, `receq.c` code in `source/menuall.c`, and
`healhurt.c` code in `source/statall.c` recover the four-record origin spawn, bound-actor release
and residual cleanup, record/effect-chain comparison, and actor healing/pain
paths. All four recompile byte exactly from typed ordinary C.

`sleeps.c` code in `source/deitysys.c` recovers the paired global wake and sleep passes, including
actor filtering, visibility checks, formatted names, link updates, and their
adjacent original strings. Both functions recompile byte exactly.

`lightdrp.c` code in `source/statall.c` recovers two adjacent scaled-effect wrappers that create and
place a temporary record, scale the source amount outside the focused context,
dispatch the shared effect processor, and restore the amount. Both recompile
byte exactly.

`poswrap.c` code in `source/typeall.c` recovers four adjacent coordinate/effect wrappers, while
`actmin.c` code in `source/fightall.c` recovers the heavily reused actor-value floor calculation
and `actprep.c` code in `source/gameinit.c` recovers the actor-state preparation branch. These six
functions are ordinary C and reproduce the linked executable bytes exactly.
Their manifests explicitly verify the same-segment far-call relaxations used
by the two original source modules; no inline assembly or generated-assembly
rewrite is involved.

`actatt.c` code in `source/itemall.c`, `spawnpos.c` code in `source/typeall.c`, `focusup.c` code in `source/actorsys.c`, and
`randrec.c` code in `source/worldsys.c` recover actor attachment creation, positioned temporary
record creation, focus-dependent actor updates, and bounded random record
placement. All four are typed ordinary C and reproduce the linked executable
bytes, including two independently verified same-segment call relaxations.

`waitui.c` code in `source/display.c`, `actlink.c` code in `source/itemcmd.c` and `source/navall.c`, `poison.c` code in `source/statall.c`, and
`effhalve.c` code in `source/fightall.c` recover a modal input loop, conditional actor-link creation,
item poisoning, and conditional record halving. The halving source deliberately
retains the executable's unsigned comparison against zero and its unreachable
negative branch. All four recompile exactly from ordinary C; the wait module's
original standard-frame option is explicit.

`poschain.c` code in `source/typeall.c`, `poisonfx.c` code in `source/statall.c`, and `cellobj.c` code in `source/cellrm.c` recover
positioned record-chain application; poison-effect construction, application,
resistance, curing, periodic damage, and item-effect finalization; and indexed
cell-object updating. The poison unit also recovers its position-to-object
action bridge and all adjacent message data. All eight functions recompile
exactly from typed ordinary C. Their manifests account for the original
linker's same-segment call relaxation where present, without source-level
assembly or generated-code rewriting.

`fear.c` code in `source/statall.c` now contains the complete adjacent fear reduction, resistance,
and application sequence. It creates and schedules fear records, constructs
the original messages, checks visibility and accumulated resistance, and
dispatches the fleeing path. All three functions and their strings recompile
byte exactly from ordinary C.

`maprect.c` code in `source/mapall.c`, `mapsetup.c` code in `source/mapall.c`, and `mapcode.c` code in `source/mapall.c` recover the
adjacent random-path driver, top-level map-generation selector, and random
map-code switch. Their loops, shared finalization labels, chained byte/word
assignments, switch table, and linker relaxations reproduce all 488 original
bytes exactly from ordinary C.

`msgutil.c` code in `source/mapall.c` recovers the adjacent message-area clearing, scrolling,
repeated-cell drawing, wrapped-line output, four fatal-message helpers, the
random helpers, record-word initialization, and fatal cell-group reporting.
All twelve functions recompile byte exactly from ordinary C using the module's
standard-stack-frame option and typed views of its two far data blocks.

`fogwarn.c` code in `source/itemall.c` recovers the fog-status warning predicate, including its
actor/condition guards, original random-test formulation, current-actor check,
and both original messages. It recompiles byte exactly without assembly.

`blind.c` code in `source/effacts.c` recovers both branches of the blindness-status helper, its
current-actor-specific messages, flag clearing, and return values. It also
recompiles byte exactly from ordinary C.

`flight.c` code in `source/navall.c` recovers the paired takeoff and probabilistic landing
transitions, including position-sensitive messages and transition counters.
Both functions recompile byte exactly from ordinary C.

`corpse.c` code in `source/actorsys.c` recovers the table-driven corpse-name formatter plus both
linked-entry constructors. These cover the far-pointer table traversal, stack
buffer, copy/append sequence, descriptor/default field setup, and list repair.
All three recompile byte exactly from ordinary C.

`findspot.c` code in `source/actorsys.c` recovers the expanding random open-position search,
including its bounded retry ring, output-coordinate writes, failure clearing,
and diagnostic. It recompiles byte exactly from ordinary C.

`spirit.c` code in `source/statall.c` recovers the spirit lookup/removal action and both result
messages. Its assignment-in-condition formulation preserves Turbo C's original
far-pointer register use and recompiles byte exactly.

`cellpath.c` code in `source/cellrm.c` recovers the adjacent cell-occupancy predicate, sight-line
transmission predicate, and random payload-placement routine. Explicit C
labels preserve the original shared rejection paths, while typed far-pointer
tables reproduce the object and floor-record traversals. All three functions
recompile byte exactly without assembly rewrites.

`mapshape.c` code in `source/mapall.c` recovers the adjacent square, large, and small rectangular
map-feature builders. Their nested perimeter walks, randomized glyph placement,
fallback openings, and small-room fill call all recompile byte exactly from
ordinary C.

`mapscat.c` code in `source/mapall.c` recovers the four-by-nine randomized feature-scatter pass,
including paired large features, optional small neighbors, square fallbacks,
and the final map normalization. The unit uses the original `-k` standard-frame
option, and the verifier models TLINK's shortening of Turbo C's five-byte
inverse-condition form after same-segment call relaxation. It recompiles byte
exactly from ordinary C with no assembly rewrites.

`efftotal.c` code in `source/fightall.c` recovers the shared actor-effect accumulator across direct
effects and sixteen carried-item slots, including duplicate-slot suppression
and typed indirect handler dispatch. It recompiles byte exactly from ordinary
C.

`drawbox.c` code in `source/display.c` recovers the layered viewport-border renderer, preserving
the original viewport-relative rectangles, display-mode gate, line style,
fill style, and color changes. It recompiles byte exactly from ordinary C.

`actorout.c` code in `source/fightall.c` recovers actor detachment, optional visible removal
messaging, linked effect cleanup, table-driven follow-up actions, and final
record release. It recompiles byte exactly from ordinary C.

`gemwin.c` code in `source/worldsys.c` recovers the typed thirteen-link chain validator and its
completion-message path. Typed eleven-byte variants and explicit C labels
preserve the original far-pointer comparisons and shared rejection block; the
function recompiles byte exactly without assembly.

`findobj.c` code in `source/actorsys.c` recovers the expanding randomized nearby-object search,
including bounded retries, radius growth, map validation, and typed object-table
lookup. It recompiles byte exactly from ordinary C.

`ranklink.c` code in `source/statall.c` recovers the rank-gated focus-link action, including the
current-actor message, variant-name formatting, visibility test, map glyph, and
fallback actor link. It recompiles byte exactly from ordinary C.

`restore.c` code in `source/statall.c` recovers the three-stage actor resource restoration loop,
including prior-effect removal, bounded byte-field updates, and focused-actor
messages. It recompiles byte exactly from ordinary C.

`spawnone.c` code in `source/itemall.c` recovers the randomized single-record map spawner, including
variant selection, level and divisor scaling, open-cell search, placement, and
temporary-record release. It recompiles byte exactly from ordinary C.

`scareact.c` code in `source/statall.c` recovers directional fear creation, including randomized
fallback direction selection, effect creation, observer visibility, and both
message paths. It recompiles byte exactly from ordinary C.

`cloneobj.c` code in `source/menuall.c` recovers complete object-record cloning, including all
scalar fields and reconstruction of the attached doubly linked detail chain.
It recompiles byte exactly from ordinary C.

`actordmg.c` code in `source/fightall.c` recovers the probabilistic actor-resource damage handler,
including immunity gates, resistance scaling, focused-actor messages, and the
defeat transition. It recompiles byte exactly from ordinary C.

`nearpos.c` code in `source/parley.c` recovers the expanding-perimeter placement search around an
actor, including both axes, the eight-cell radius bound, and its zero-position
fallback. It recompiles byte exactly from ordinary C.

`maparea.c` code in `source/mapall.c` recovers the two-pass rectangular map transformation and its
room-boundary placement, preserving both bounds checks and occupied-cell
exclusions. It recompiles byte exactly from ordinary C.

`actlink.c` code in `source/itemcmd.c` and `source/navall.c` recovers current-actor linked-target selection, detachment,
property gates, coordinate transfer, and map placement. It recompiles byte
exactly from ordinary C.

`linktier.c` code in `source/parley.c` recovers actor tier selection from rank thresholds and up
to two linked targets, including default target weights and bounded ratio
adjustments. It recompiles byte exactly from ordinary C.

`reactld.c` code in `source/display.c` recovers reaction-message construction and the guarded
open, size, allocate, read, consume, close, and release lifecycle for its data
resource. It recompiles byte exactly from ordinary C.

`invtotal.c` code in `source/menuall.c` recovers actor inventory-value accumulation across sixteen
slot chains and the loose-item chain, including duplicate-slot guards and
descriptor-based quantity scaling. It recompiles byte exactly from ordinary C.

`actdrain.c` code in `source/fightall.c` recovers the actor-resource drain handler, including
immunity and chance gates, effect exhaustion, resistance scaling, focused
messages, and defeat handling. It recompiles byte exactly from ordinary C.

`linkfx.c` code in `source/statall.c` recovers the four-record linked-effect sequence, including
record transformation, effect application, and focus-sensitive completion
messages. It recompiles byte exactly from ordinary C.

`tileupd.c` code in `source/fightall.c` recovers map display-cell synchronization, including terrain
glyph lookup, viewport-relative cursor placement, immediate drawing, and dirty
cell marking. It recompiles byte exactly from ordinary C.

`poprec.c` code in `source/mapall.c` recovers the 25-iteration random linked-record population
pass, including open-cell selection, three-record construction and linking,
placement, and the high-level feature chance. It recompiles byte exactly from
ordinary C.

`actboost.c` code in `source/itemall.c` recovers the actor boost and linked-effect update, including
message assembly, random gain, effect depletion, reset conditions, and the
optional reset message. It recompiles byte exactly from ordinary C.

`sixpanel.c` code in `source/statview.c` recovers the six-line panel drawing sequence, including its
cursor spacing, text colors, input pause, and graphics-state lifecycle. Its
required Turbo C standard-frame option is recorded, and it recompiles byte
exactly from ordinary C.

`focusg.c` code in `source/effacts.c` recovers the three parallel focus-actor glyph transitions,
including visibility-sensitive messages, dirty-cell marking, and accumulated
value updates. All three recompile byte exactly from ordinary C with the
module's standard-frame option.

`mapcarve.c` code in `source/mapall.c` recovers the randomized rectangular map carve, including
bounded extents, open-cell detection, clearing, and optional inner marks. It
recompiles byte exactly from ordinary C.

`silence.c` code in `source/statall.c` recovers cell-applied silence, including duplicate-effect
suppression, effect creation and placement, current-actor detection, and the
spell-interruption messages and mode transition. It recompiles byte exactly
from ordinary C.

`actmove.c` code in `source/effacts.c` and `source/menuall.c` recovers the actor movement/action update, including status
override dispatch, linked-actor range handling, stale-target clearing, packed
destination following, and accumulated-action accounting. It recompiles byte
exactly from ordinary C.

`dirtry.c` code in `source/navall.c` recovers the actor direction attempt and alternating
right/left fallback search through the shared direction-neighbor table,
including the final actor-state update when every attempt fails. It recompiles
byte exactly from ordinary C.

`clock.c` code in `source/deitysys.c` recovers the nested tick, hour, lunar-day, seasonal, and year
clock cascade, including night/day actor transitions, moon-phase processing,
and all eight calendar messages. It recompiles byte exactly from ordinary C.

`navigate.c` code in `source/navall.c` recovers actor navigation selection toward a linked actor
or the current actor, including the nine-direction passability search and the
alternating fallback handoff. It recompiles byte exactly from ordinary C.

`title.c` code in `source/display.c` recovers the title information screen, including all eight
text lines, their scaled cursor positions, the input-service loop, and final
screen transition. It recompiles byte exactly from ordinary C.

`revive.c` code in `source/fightall.c` recovers the actor stun/revival update, including resistance
checks, visible messages, effect removal, flagged-actor processing, redraw,
and accumulated-action accounting. It recompiles byte exactly from ordinary C.

`dirwalk.c` code in `source/typeall.c` recovers directed actor walking, including keyboard cancel,
confusion-driven direction selection, movement and cell marking, redraw, and
direction correction. It recompiles byte exactly from ordinary C.

`flee.c` code in `source/statall.c` recovers the fleeing actor update, including movement fallback,
random recovery, observer-aware messages, effect removal, current-actor cell
marking, and redraw. It recompiles byte exactly from ordinary C.

`smoke.c` code in `source/fightall.c` recovers smoke exposure, including event timing,
observer-aware cough messages, damage normalization, health reduction, and
death handling. It recompiles byte exactly from ordinary C.

`purgefx.c` code in `source/actorsys.c` recovers the actor-wide purge of effect kind `0x95`,
including the actor, all sixteen carried-record groups, loose records, and
their indexed scratch buffers. It recompiles byte exactly from ordinary C.

`touch.c` code in `source/typeall.c` recovers actor touch setup, position resolution, effective
touch strength, trace dispatch, cancellation, and action accounting. It
recompiles all 382 bytes exactly from ordinary C with all 14 linker-selected
fields accounted for.

`touchfx.c` code in `source/effacts.c` recovers construction of the primary touch effect, its four
linked parameter records, delayed event, and cell animation. It recompiles
byte exactly from ordinary C.

`source/cellrm.c` recovers flagged-chain removal from a map cell, including
bidirectional-link repair, indexed cell-head replacement, record release, and
map invalidation. It recompiles byte exactly from ordinary C.

`clearea.c` code in `source/mapall.c` recovers randomized rectangular map clearing, kind-two
detection, independently trimmed inner bounds, and interior refill. It
recompiles byte exactly from ordinary C.

`wander.c` code in `source/itemcmd.c` and `source/statall.c` recovers actor wandering, including direction repair,
movement and action accounting, route cleanup, flagged-actor delegation, and
the randomized adjacent-floor fallback. It recompiles byte exactly from
ordinary C.

`rest.c` code in `source/navall.c` recovers actor rest and recovery, including health and energy
regeneration, fatigue-effect removal, status refreshes, and accumulated-action
accounting. It recompiles byte exactly from ordinary C.

`redraw.c` code in `source/menuall.c` recovers the screen-grid redraw, including graphics-mode
setup, map refreshes, blank-cell clearing, and colored glyph output.
`reaction.c` code in `source/worldsys.c` recovers material-reaction matching, feedback, and the
probabilistic follow-up record. `invdraw.c` code in `source/menuall.c` recovers all sixteen actor
inventory slots and their nested display records. `gas.c` code in `source/fightall.c` recovers
noxious-gas messages, visibility gating, damage, and death. `glyph.c` code in `source/display.c`
recovers the three-plane packed-glyph decoder. `gather.c` code in `source/parley.c` recovers the
three intrusive-list collection passes over an owner and its inventory. All
six recompile byte exactly from ordinary C.

`roomloot.c` code in `source/mapall.c` recovers validation, initialization, creation, and randomized
placement of seven map records. `intox.c` code in `source/statall.c` recovers the randomized
intoxication status changes, messages, attribute changes, and redraw path.
`blessing.c` code in `source/statall.c` recovers the linked blessing-effect construction,
delayed event, position marker, and actor-aware feedback. All three recompile
byte exactly from ordinary C.

`reactrnd.c` code in `source/typeall.c` recovers visible-actor reaction selection and all thirteen
original reaction fragments. `protect.c` code in `source/statall.c`, `lightfx.c` code in `source/statall.c`, and
`curseapp.c` code in `source/statall.c` recover definition-driven protection, light, and curse
effect chains plus their actor-aware messages. `cellmake.c` code in `source/itemall.c` recovers
empty-cell item creation, placement, and occupant notification. All five
recompile byte exactly from ordinary C.

`splitrec.c` code in `source/itemall.c` recovers definition-scaled record splitting and placement.
`spawnact.c` code in `source/actorsys.c` and `source/effacts.c` recovers random actor arrival, placement, initialization,
and actor-list insertion. `terrfill.c` code in `source/worldsys.c` recovers terrain conversion and
conditional cell population. `regen.c` code in `source/statall.c` recovers focus-actor resource
regeneration and uses the original standard-frame option. `spellfx.c` code in `source/statall.c`
recovers spoken-command handling and the definition-driven spell-effect path.
`paralyze.c` code in `source/statall.c` recovers continuing paralyzation, resistance, field
application, refresh, and action accounting. `deity.c` code in `source/deitysys.c` recovers actor
prayer messages, class-scaled favor changes, clamping, and action accounting.
`resmsg.c` code in `source/statall.c` recovers audible-effect ignoring, continuation, and spell
resistance feedback. `blink.c` code in `source/statall.c` recovers the three-cycle visible map-cell
blink and restoration path. `flingfx.c` code in `source/fightall.c` recovers definition-scaled
`0x406` effect construction and bounded position perturbation.
`fieldgen.c` code in `source/fightall.c` recovers the chained map-field, position, and event records.
`hazclear.c` code in `source/itemall.c` recovers hazard discovery, neutralization, glyph refresh,
and redraw. `mapfield.c` code in `source/fightall.c` recovers the alternate `0x429` field chain and
its optional definition record. `webtrap.c` code in `source/itemall.c` recovers actor escape and
capture by web fields. `transfrm.c` code in `source/deitysys.c` recovers probabilistic actor
transformation, status effects, attribute changes, and controller reassignment.
`hazrevl.c` code in `source/itemall.c` recovers hidden-hazard discovery and its visibility-aware
map refresh. `collide.c` code in `source/fightall.c` recovers defense-scaled collision effects,
position-marker construction, and actor reattachment. All seventeen recompile
byte exactly from ordinary C.

`mapchar.c` code in `source/fightall.c` recovers empty-cell glyph reconstruction, including special
wall handling and visibility-aware redraw. `dropitem.c` code in `source/itemall.c` recovers hand
selection, item removal, drop eligibility, and destruction feedback. Both
recompile byte exactly from ordinary C.

`unlink.c` code in `source/gameinit.c` and `source/menuall.c` recovers bundled intrusive-list range removal and coordinate
propagation. `viewdraw.c` code in `source/gameinit.c` recovers scrolling viewport comparison,
selective cell clearing, glyph redraw, and previous-origin tracking. Both
recompile byte exactly from ordinary C.

`wandfx.c` code in `source/itemall.c` recovers charge growth, probabilistic wand explosion,
inventory removal, and map placement. `graphbuf.c` code in `source/display.c` recovers graphics
metrics, captured backing images, and large bitmap allocation; the latter uses
the original standard-frame compiler option. Both recompile byte exactly from
ordinary C.

`mapwalk.c` code in `source/mapall.c` recovers the alternating random-walk map generator,
including its initialized direction table, boundary turns, and level-scaled
feature scattering. It recompiles byte exactly from ordinary C.

`drift.c` code in `source/fightall.c` recovers decaying-record strength, removal, probabilistic
movement, map relinking, display invalidation, and packed-position repair. It
recompiles byte exactly from ordinary C.

`actexec.c` code in `source/typeall.c` recovers target selection, action-strength calculation,
line tracing, definition-scaled item application, destination tracking, and
non-focus actor progress accounting. It recompiles byte exactly from ordinary
C, including TLINK's same-segment relaxation of the item-application call.

`eventdsp.c` code in `source/gameinit.c` recovers deferred-event traversal, callback-signature
classification, all ten callback argument layouts, repeat scheduling, and
event unlinking. Its sparse switch and callback calls recompile byte exactly
from ordinary C.

`viewpan.c` code in `source/gameinit.c` recovers definition-centered viewport placement and all
four direction-sensitive scroll thresholds, clamps, and redraw decisions. It
recompiles byte exactly from ordinary C.

`wedge.c` code in `source/mapall.c` recovers randomized direction selection, tapered map-wedge
scanning, boundary termination, special-cell detection, and map painting. It
recompiles byte exactly from ordinary C.

`trapgen.c` code in `source/mapall.c` recovers level-scaled trap-cluster selection, valid floor
search, record reuse or allocation, placement, and strength adjustment. It
recompiles byte exactly from ordinary C.

`shield.c` code in `source/commands.c` recovers shield-effect eligibility, block and deflection
rolls, durability loss, actor-aware messaging, breakage reporting, and the
replacement effect record. It recompiles byte exactly from ordinary C.

`itemexec.c` code in `source/typeall.c` recovers an item's visibility-aware glyph update and its
actor, cell-record, and position callback dispatch. It recompiles byte exactly
from ordinary C.

`picload.c` code in `source/display.c` recovers packed picture-file naming, opening, three-word
record headers, far-memory allocation, payload reads, early termination, and
the original fatal-error cleanup path. It recompiles byte exactly from
ordinary C.

`actorcol.c` code in `source/fightall.c` recovers actor-collision status effects, focus-actor
messages, spell interruption, controller/link eligibility, reciprocal damage,
defeat checks, and display refresh. It recompiles byte exactly from ordinary
C.

`potion.c` code in `source/itemall.c` recovers definition flags that scale or invert potion
strength, effect-specific caps, actor-aware status messaging, and the final
effect adjustment. It recompiles byte exactly from ordinary C.

`fieldnew.c` code in `source/statall.c` recovers field-cell eligibility, probabilistic fire
replacement, visibility feedback, the three-record field chain, placement,
and terrain attachment. It recompiles byte exactly from ordinary C.

`teleport.c` code in `source/effacts.c` recovers teleport eligibility, old-cell redraw and
invalidation, target-coordinate adjustment, actor replacement, viewport
recentering, and completion handling. It recompiles byte exactly from ordinary
C.

`tame.c` code in `source/effacts.c` recovers monster-taming eligibility and feedback, bounded
standoff input, the paired behavior records, rank-scaled scheduling, actor
interruption, and display invalidation. It recompiles byte exactly from
ordinary C.

`mixpot.c` code in `source/effacts.c` recovers two-potion eligibility, incantation feedback,
rank-versus-effect success tests, failed-mixture damage and defeat, successful
ingredient removal, and replacement-potion creation. It recompiles byte
exactly from ordinary C.

`creafx.c` code in `source/actorsys.c` recovers creature-definition equipment rolls, generated
primary and secondary items, and the two definition-gated innate effects. It
recompiles byte exactly from ordinary C.

`hitflash.c` code in `source/fightall.c` recovers effect-scaled endurance damage, visibility
checks, the original on-map impact flash and busy-wait timing, cell-image
restoration, and exhausted-record destruction. It recompiles byte exactly
from ordinary C.

`phase.c` code in `source/statall.c` recovers focus-actor display restoration, the phase-away
message, bounded random destination search, actor relocation, and viewport
repair. It recompiles byte exactly from ordinary C.

`remchain.c` code in `source/gameinit.c` recovers chained actor-effect removal, definition-driven
flag cleanup and feedback, display invalidation, intrusive-list repair, record
release, and focus-actor refresh. It recompiles byte exactly from ordinary C.

`mapglyph.c` code in `source/worldsys.c` recovers hallucinated, field, actor, object, and terrain
glyph precedence, including concealment flags and display-effect overrides. It
recompiles byte exactly from ordinary C.

`steal.c` code in `source/navall.c` recovers theft detection feedback, item transfer, focus-aware
success and disappearance messages, non-player thief removal, and progress
accounting. It recompiles byte exactly from ordinary C.

`actorsee.c` code in `source/gameinit.c` recovers actor-to-actor line-of-sight selection, including
the twelve-cell range limit, concealment roll, obstacle-sensitive integer line
walk, hidden-actor eligibility, and typed map and actor-list lookup. Its sparse
direction switch and arithmetic recompile byte exactly from ordinary C.

`objmove.c` code in `source/fightall.c` recovers object selection and movement, including linked-
actor targeting, interactive position resolution, nearby-object lookup,
map-cell object lookup, removal and reattachment, and action accounting. It
recompiles byte exactly from ordinary C.

`specialo.c` code in `source/effacts.c` recovers special map-object activation, including typed
variant identification, quantity gating, seven randomized effect outcomes,
display invalidation, disappearance feedback, and cleanup. It recompiles byte
exactly from ordinary C.

`posexec.c` code in `source/typeall.c` recovers both positioned-record and coordinate-cell callback
execution across actor, object, and coordinate handlers, including
visibility-aware glyph drawing, pending-display flag consumption, and typed
map-table lookup. Both functions recompile byte exactly from ordinary C.

`linkmove.c` code in `source/itemcmd.c` recovers linked-actor movement, including adjacency
completion, probabilistic effect removal, randomized right/left fallback
ordering, second-order direction attempts, and wandering fallback creation. It
recompiles byte exactly from ordinary C.

`linewalk.c` code in `source/typeall.c` recovers the bounded integer coordinate-line walker,
including its sparse direction switch, visibility-aware glyph updates,
blocking-terrain termination, distance budget, and focus-view refresh. It
recompiles byte exactly from ordinary C.

`feed.c` code in `source/itemcmd.c` recovers food consumption and hunger updates, including typed
food-effect lookup, choking and death outcomes, overfeeding effects, and all
focus-sensitive messages. It recompiles byte exactly from ordinary C.

`cellscat.c` code in `source/mapall.c` recovers randomized terrain-cell scattering around a map
position, including diagonal or axial marking, kind-two detection, bounded
neighbor selection, and level-sensitive cell updates. It recompiles byte
exactly from ordinary C.

`closeobj.c` code in `source/commands.c` recovers the close-object action, including ownership-record
replacement, the special three-variant effect chain, display invalidation,
focus-aware feedback, and progress accounting. It recompiles byte exactly from
ordinary C.

`menupick.c` code in `source/itemcmd.c` recovers the paginated keyed-object menu, including
fourteen-entry page navigation, display-line construction, range prompts,
keyboard selection, and the selected far-pointer lookup. It recompiles byte
exactly from ordinary C.

`spawnact.c` code in `source/actorsys.c` and `source/effacts.c` recovers bounded actor population, including automatic
capacity selection, focus-relative placement, terrain inheritance, optional
related effects, scheduling, intrusive-list insertion, and map placement. It
recompiles byte exactly from ordinary C.

`maptrgt.c` code in `source/effacts.c` recovers the player map-targeting action, including
selection validation, actor removal, display-buffer repair, visible-cell
redrawing, target application, and action accounting. It recompiles byte
exactly from ordinary C.

`weapon.c` code in `source/fightall.c` recovers weapon-impact resolution, including focus-aware
feedback, probabilistic equipment damage and breakage, remote hit messages,
resistance scaling, stat damage, and lethal cleanup. It recompiles byte exactly
from ordinary C.

`agefx.c` code in `source/fightall.c` recovers damage and age-scaled displacement, including
resistance, actor recovery and death, five age bands, effect construction,
directional relocation, position-record linking, and focus feedback. It
recompiles byte exactly from ordinary C.

`pathchk.c` code in `source/gameinit.c` recovers the obstacle-aware actor-to-coordinate path check,
including range and concealment gates, integer line walking, terrain and object
record blockers, obstacle-ignoring actors, and target-cell acceptance. It
recompiles byte exactly from ordinary C.

`actapply.c` code in `source/typeall.c` recovers definition-dispatched actor action application,
including destination selection, power scaling, travel validation, typed map
group lookup, actor/object/position handlers, and action accounting. It
recompiles byte exactly from ordinary C.

`follow.c` code in `source/navall.c` recovers actor following and target-link repair, including
terrain gates, focus-aware movement feedback, actor reinitialization,
line-of-sight messaging, target inheritance, and active-actor scheduling. It
recompiles byte exactly from ordinary C.

`pathgen.c` code in `source/mapall.c` recovers randomized terrain-path generation, including
validity gates, level-scaled branching, corridor detection, cell marking,
neighbor decoration, and integer target stepping. It recompiles byte exactly
from ordinary C.

`objglyph.c` code in `source/fightall.c` recovers object-driven map-glyph refresh, including four
excluded variants, high-bit record selection, display invalidation, visibility
gating, and scaled screen drawing. It recompiles byte exactly from ordinary C.

`areafx.c` code in `source/typeall.c` recovers bounded radial action application, including clipped
border preparation, definition-sensitive radius limiting, concentric display
scans, pending-cell dispatch, and flag consumption. It recompiles byte exactly
from ordinary C.

`invadd.c` code in `source/menuall.c` recovers inventory-chain insertion and merging, including
stackable-record accumulation, overflow handling, flagged-item traversal,
bidirectional chain repair, map-cell removal, and pending-record processing. It
recompiles byte exactly from ordinary C.

`radial.c` code in `source/mapall.c` recovers the two-pass radial terrain update, including
quadrant-symmetric clearing, kind-two detection, randomized inner-radius
selection, bounds checks, and inner-region marking. It recompiles byte exactly
from ordinary C.

`interact.c` code in `source/fightall.c` recovers targeted actor interaction and follow-up,
including constrained fallback movement, visibility-aware paired messages,
record cleanup, delayed follow-up application, and action-progress scaling. It
recompiles byte exactly from ordinary C.

`levelup.c` code in `source/actorsys.c` recovers actor advancement and randomized stat growth,
including the 32-bit threshold curve, level cap, class-sensitive primary
growth, probabilistic attribute pairs, capacity growth, and post-level refresh.
It recompiles byte exactly from ordinary C.

`ellipse.c` code in `source/mapall.c` recovers elliptical terrain clearing and sparse marking,
including randomized radii and aspect ratios, quadrant-symmetric clearing,
kind-two detection, bounds checks, and probability-gated edge marking. It
recompiles byte exactly from ordinary C.

`objcell.c` code in `source/fightall.c` recovers object-cell glyph selection and redraw, including
flagged-chain traversal, excluded definitions, record-gated probability,
display-grid updates, visibility handling, and scaled glyph rendering. It
recompiles byte exactly from ordinary C.

`mapwalk.c` code in `source/mapall.c` recovers the random directional terrain walk, including
three direction modes, blocked-step recovery, randomized reseeding, empty-cell
selection, level-sensitive feature creation, and bounded completion. It
recompiles byte exactly from ordinary C.

`circle.c` code in `source/mapall.c` recovers variable-radius terrain clearing and sparse marking,
including weighted radius selection, quadrant-symmetric clearing, kind-two
detection, level-gated sparse marking, and bounds checks. It recompiles byte
exactly from ordinary C.

`linemove.c` code in `source/itemall.c` recovers grid-line actor movement and collision dispatch,
including the dense direction table, integer line interpolation, cell actor
and object lookup, blocked-position handling, map relinking, view recentering,
and completion processing. It recompiles all 1,000 bytes exactly from ordinary
C with every linker-selected field accounted for.

`phasetur.c` code in `source/gameinit.c` recovers phase-based actor turns and effect dispatch,
including stat regeneration, chained effect handlers, player and creature
turn selection, focus-actor refresh, list-restart behavior, and phase
accounting. It recompiles all 1,030 bytes exactly from ordinary C with every
linker-selected field accounted for.

`menulist.c` code in `source/menuall.c` recovers the paged record-selection interface, including
prompt construction, fourteen-entry page navigation, description truncation,
key dispatch, and selected-record lookup. It recompiles all 1,052 bytes exactly
from ordinary C with every linker-selected field accounted for.

`fungus.c` code in `source/itemcmd.c` recovers yellow-fungus status progression, including staged
timers, actor and owner messages, map-cell marking, record application and
creation, and actor removal. It recompiles all 1,100 bytes exactly from
ordinary C with every linker-selected field accounted for.

`openlock.c` code in `source/commands.c` recovers locked-object opening, including concealed and
closed markers, held-key and picklock selection, thief-line restrictions,
agility checks, player messaging, and map-cell invalidation. It recompiles all
1,141 bytes exactly from ordinary C with every linker-selected field accounted
for.

`adjacent.c` code in `source/cellrm.c` recovers the directional adjacent-cell predicate, including
diagonal and axial neighborhood selection and alternate-kind acceptance. It
recompiles all 1,170 bytes exactly from ordinary C with every linker-selected
field accounted for.

`itemxfer.c` code in `source/itemall.c` recovers menu-driven item transfer, including source and
target validation, flagged-item preparation, depth traversal, intrusive
unlinking, and sorted reinsertion. Distinct diagnostics preserve the original
basic-block layout, and the signed item-kind comparison preserves the original
ordered insertion branch. It recompiles all 1,059 bytes exactly from ordinary
C with all 53 linker-selected fields accounted for.

`itemcrft.c` code in `source/itemall.c` recovers menu-driven item crafting and attachment,
including equipped-tool discovery, nested owner and item selection, retry and
tool-destruction paths, definition-driven attachment construction, intrusive
insertion, and result messaging. It recompiles all 1,331 bytes exactly from
ordinary C with all 84 linker-selected fields accounted for.

`jump.c` code in `source/navall.c` recovers the actor jump action, including rest-state handling,
direction and landing-cell selection, visible jump messages, resistance-scaled
distance, destination records, and action-cost accounting. It recompiles all
1,145 bytes exactly from ordinary C with all 65 linker-selected fields
accounted for.

`celllook.c` code in `source/worldsys.c` recovers current-cell object inspection, including grouped
intrusive-chain traversal, hidden-object handling, stumble/pile and hover/stand
messages, object descriptions, and throne activation. It recompiles all 1,035
bytes exactly from ordinary C with all 60 linker-selected fields accounted for.

`actoradd.c` code in `source/cellrm.c` recovers map-cell actor insertion, including actor-group
allocation, attachment-coordinate repair, visible-cell glyph drawing, display
cache updates, and object/field notifications. It recompiles all 1,288 bytes
exactly from ordinary C with all 84 linker-selected fields accounted for.

`dirpath.c` code in `source/typeall.c` recovers directional terrain-path selection, including
occupied-cell rejection, object-record gating, alternate direction-tree
traversal, terrain-class comparison, and position validation. It recompiles
all 1,288 bytes exactly from ordinary C with all 94 linker-selected fields
accounted for.

`itemnote.c` code in `source/menuall.c` recovers definition-filtered item notification across two
equipped slots and the loose-item chain, including mask selection, duplicate
equipment suppression, hidden-item filtering, grouped-chain traversal, and
the final message result. It recompiles all 896 bytes exactly from ordinary C
with all 27 linker-selected fields accounted for.

`source/gameinit.c` recovers whole-game storage and subsystem initialization,
including five fixed-size arenas, 31 auxiliary buffers, state reset, runtime
option setup, initial-world construction, and the main update loop. It
recompiles all 1,156 bytes exactly from ordinary C with all 131 linker-selected
fields accounted for.

`actdeath.c` code in `source/actorsys.c` recovers actor death and removal, including player-death
handling, experience transfer, visible death messages, attached-object and
slot cleanup, remains and replacement generation, active-record repair, and
final map detachment. It recompiles all 1,345 bytes exactly from ordinary C
with all 83 linker-selected fields accounted for.

`throwitm.c` code in `source/commands.c` recovers actor item throwing, including range validation,
hand and loose-inventory selection, unsplittable-item handling, stack splitting,
visible messaging, target-coordinate placement, and action-cost accounting. It
recompiles all 1,231 bytes exactly from ordinary C with all 44 linker-selected
fields accounted for.

`itemhit.c` code in `source/commands.c` recovers thrown-item impact resolution, including target
repair, visible hit messages, item-definition damage rolls, actor resistance,
interrupt and wake handling, lethal damage, shattering, and item wear. It
recompiles all 1,151 bytes exactly from ordinary C with all 84 linker-selected
fields accounted for.

`strikdmg.c` code in `source/itemall.c` recovers definition-driven strike damage, including visible
hit and resistance messages, target acquisition, resistance-scaled damage,
inventory burn and burst effects, lethal damage, wake handling, and effect
record cleanup. It recompiles all 1,561 bytes exactly from ordinary C with all
of its 136 linker-selected fields accounted for.

`actcast.c` code in `source/itemall.c` recovers actor-to-actor effect casting, including target
validation, confused redirection, visible attempt and hit messages, wake and
interruption handling, two-stage resistance-scaled damage, action-cost
accounting, and lethal cleanup. It recompiles all 1,164 bytes exactly from
ordinary C with all 89 linker-selected fields accounted for.

`levdrain.c` code in `source/effacts.c` recovers experience-level draining, including the visible
attack, experience transfer, repeated threshold-based level loss, class-driven
mana and attribute degradation, derived-stat recalculation, player refresh,
and lethal cleanup. It recompiles all 1,151 bytes exactly from ordinary C with
all 59 linker-selected fields accounted for.

`tracefx.c` code in `source/typeall.c` recovers grid-line effect tracing, including directional
line stepping, viewport drawing, actor, object, and direct definition
callbacks, terrain stops, and range exhaustion. It also preserves the original
behavior in which invalid or unseen cells skip drawing but still dispatch
callbacks. It recompiles all 1,070 bytes exactly from ordinary C with all 62
linker-selected fields accounted for.

`inploop.c` code in `source/gameinit.c` recovers the player's keyboard input loop and sparse command
dispatcher, including cursor animation, item actions, directional movement,
viewport panning, and the shared post-action paths. It recompiles all 2,283
bytes exactly from ordinary C with all 213 linker-selected fields accounted
for.

`mapgen.c` code in `source/mapall.c` recovers large-dungeon layout generation, including the two
compiler jump tables, macro-grid feature placement, fallback and nearest-room
connections, terrain normalization, and the depth-gated floor-scatter path.
It recompiles all 2,089 bytes exactly from ordinary C with all 54
linker-selected fields accounted for.

`itemname.c` code in `source/worldsys.c` recovers complete item display-name composition, including
material dispatch, identification mutations, linked adjective, bonus, spell,
enchantment and charge records, pluralization, unpaid marking, and
hallucination scrambling. It recompiles all 2,266 bytes exactly from ordinary
C with all 172 linker-selected fields accounted for.

`targpick.c` code in `source/itemcmd.c` recovers the interactive map-target cursor, including its
animated save/draw/restore cycle, glyph highlighting, Turbo C switch table,
eight-direction cursor movement, viewport scrolling, coordinate clamping, and
selection/cancellation paths. It recompiles all 1,629 bytes exactly from
ordinary C with all 181 linker-selected fields accounted for.

`objai.c` code in `source/actorsys.c` recovers monster per-turn AI, including stale-target repair,
ground-item pickup, distance and stat-band strategies, line-of-sight action
masks, randomized non-repeating candidate dispatch, fallback turn cost, and
regeneration. It recompiles all 1,290 bytes exactly from ordinary C with all
50 linker-selected fields accounted for.

`projfly.c` code in `source/itemall.c` recovers projectile flight and impact resolution, including
the octant DDA switch, collision priority, animated glyph save/restore,
viewport and line-of-sight gates, range exhaustion, landing, and retirement.
It recompiles all 1,354 bytes exactly from ordinary C with all 100
linker-selected fields accounted for.

`step.c` code in `source/menuall.c` recovers one-cell object movement, including weight collapse,
wall-crawler neighbor handling, occupied-cell attacks and interruption,
terrain and digging-tool dispatch, map relocation, and turn-cost accounting.
It recompiles all 2,113 bytes exactly from ordinary C with all 138 OMF fixups
and 350 linker-selected bytes accounted for.

`melee.c` code in `source/poolmem.c` recovers melee-hit damage aftermath, including strength and
weapon rolls, the original corrosion and crumble behavior, off-hand gating,
on-hit dispatch, armour wear and reduction, health messaging, wake and
interruption reactions, and death cleanup. It recompiles all 2,306 bytes
exactly from ordinary C with all 138 OMF fixups and 374 linker-selected bytes
accounted for.

Once all compiler-owned bytes match, the guarded Rust `bless` command records
the executable-selected OMF fixups and reruns verification. It refuses to
modify a manifest containing any compiler-byte mismatch:

```sh
cargo run -q -p qmajik-recomp -- bless \
  --manifest recomp/manifests/msgutil.json \
  --toolchain recomp/toolchains/tc201
```

Many function manifests now share one consolidated object. After `link` or
`source-check` has compiled that object, a manifest can be checked again
without recompiling its entire translation unit:

```sh
cargo run -q -p qmajik-recomp -- verify \
  --manifest recomp/manifests/msgutil.json \
  --reuse-object
```

## Fetch the toolchains

The compiler and assembler archives, URLs, sizes, and hashes are recorded in
`toolchain-sources.json`. The bootstrap command downloads, verifies, extracts,
and installs Turbo C plus Turbo Assembler 1.0 under ignored
`recomp/toolchains/`:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- \
  bootstrap --version 2.00
nix develop path:. -c cargo run -q -p qmajik-recomp -- \
  bootstrap --version 2.01
```

The bootstrap also verifies the extracted `TCC.EXE` and `TASM.EXE` hashes. A
fresh 2.01 bootstrap followed by recompilation is part of the validation for
this branch.

## Toolchain identification

`MAJIK.EXE` contains the runtime banner:

```text
Turbo-C - Copyright (c) 1988 Borland Intl.
```

Its MZ header has a TLINK 2.0 signature. Those literals do not distinguish
Turbo C 2.00 from 2.01, but linked library bytes do.

Sixteen-byte OMF `LEDATA` windows unique to the two huge-model libraries give:

| `CH.LIB` candidate | Unique windows found in MAJIK |
|---|---:|
| Turbo C 2.00 | 12 |
| Turbo C 2.01 | 1,675 |

Comparing all 2.01 memory-model libraries identifies the model independently:

| Model | Unique windows found in MAJIK |
|---|---:|
| small | 0 |
| medium | 1 |
| compact | 4 |
| large | 0 |
| huge | 2,019 |

The conclusion is **Turbo C 2.01 libraries, huge model**. The 2.00 and 2.01
front ends generate identical bytes for the current probes and verified
functions, so patch-level front-end identity is not yet independently proven.
Using 2.01 is nevertheless the evidence-backed default because its linked
runtime and graphics libraries are present in the executable.

Reproduce the decisive fingerprints:

```sh
cargo run -q -p qmajik-recomp -- fingerprint \
  --candidate 2.00=recomp/toolchains/tc20/disk6/CH.LIB \
  --candidate 2.01=recomp/toolchains/tc201/TC/LIB/CH.LIB

cargo run -q -p qmajik-recomp -- fingerprint \
  --candidate small=recomp/toolchains/tc201/TC/LIB/CS.LIB \
  --candidate medium=recomp/toolchains/tc201/TC/LIB/CM.LIB \
  --candidate compact=recomp/toolchains/tc201/TC/LIB/CC.LIB \
  --candidate large=recomp/toolchains/tc201/TC/LIB/CL.LIB \
  --candidate huge=recomp/toolchains/tc201/TC/LIB/CH.LIB
```

## Archived object-module map

Turbo C 2.01's `GRAPHICS.LIB` still contains the `GRAPHC` OMF object module
that TLINK incorporated into `MAJIK.EXE`. Its `_moveto` public is at object
offset `0x1002` and image offset `0x11C6`, fixing the code-segment image base
at `0x01C4`. This one anchor predicts every other public address in the
module.

Verify every initialized code public without writing an extracted object:

```sh
cargo run -q -p qmajik-recomp -- library-verify \
  --library recomp/toolchains/tc201/TC/LIB/GRAPHICS.LIB \
  --module GRAPHC \
  --segment-base 0x01c4
```

Inspect the full parsed OMF object, including private bytes and fixups:

```sh
cargo run -q -p qmajik-recomp -- library-object \
  --library recomp/toolchains/tc201/TC/LIB/GRAPHICS.LIB \
  --module GRAPHC
```

Current result:

| Measure | Result |
|---|---:|
| Code publics verified | 57 / 57 |
| Public bytes covered | 5,839 |
| Compiler-selected bytes exact | 4,685 |
| OMF linker-selected bytes isolated | 1,154 |
| Private code before first public | 376 |

This is also an exact symbol and boundary map. It resolves formerly anonymous
addresses including `0x01261` as `getmodename`, `0x012DF` as
`getlinesettings`, `0x012FD` as `setlinestyle`, `0x0133E` as `rectangle`,
`0x01394` as `getfillsettings`, and `0x013B1` as `setfillstyle`.

This archive match does not itself constitute source recovery. It supplies a
strong structural oracle for recovering and recompiling the C functions below.

## Next linked module: `GRAPH`

`GRAPHC` ends at image offset `0x1A0B`. The `GRAPH` object from the same
archived `GRAPHICS.LIB` starts at that exact byte and contributes another
2,587 code bytes. All 49 initialized publics match the executable after OMF
fixups are isolated:

```sh
cargo run -q -p qmajik-recomp -- library-verify \
  --library recomp/toolchains/tc201/TC/LIB/GRAPHICS.LIB \
  --module GRAPH \
  --segment-base 0x1a0b
```

`candidates/graph.c` recovers all 49 public routines as ordinary Turbo C. It
includes the graphics-mode autodetector, viewport and mode control, drawing
primitives, palette and text operations, image-size arithmetic, and image
transfer setup. It compiles without warnings under both Turbo C 2.00 and 2.01
with the same public symbol set as the archived object.

The original module invokes BGI drivers through Borland's private register
protocol. The recovered C exposes that protocol as two typed functions,
`_bgi_driver_call` and `_bgi_mode_call`, instead of repeating register-level
code in every public routine. This is a semantic port boundary, not a
byte-identical implementation of that private ABI. The per-function evidence
is recorded in `candidates/graph-map.json`:

| Measure | Result |
|---|---:|
| Archived publics found in `MAJIK.EXE` | 49 / 49 |
| Publics recovered as semantic C | 49 / 49 |
| Source compilers accepted | Turbo C 2.00 and 2.01 |
| Inline assembly statements | 0 |
| Compiler-byte-exact recovered publics | 0 / 49 |
| Native Rust public entry points | 49 / 49 |
| Original-executable runtime oracle | partial: 29 generated cases over 27 / 49 direct entries |

The runtime oracle uses synthetic far driver and mode-callback recorders, so it
checks the private register protocol, preserved state, pointer and structure
results, and return control flow without requiring a display. It caught four
important errors in the first C pass: `imagesize` follows a callback offset in
the returned mode descriptor rather than reading a stored stride; `floodfill`
switches to a driver-owned alternate stack before command 44; an explicit
driver preserves its requested mode; and a negative driver returns before
writing the `current` result.

All 49 public entries now have native Rust hooks. The flood-fill case compares
the callback's alternate `SS:SP` and all eight abandoned frame bytes, including
the original far return address. Autodetection compares the deterministic VGA
BIOS path, an explicit positive driver, an explicit negative driver, and the
instruction cost of each path.

This is not a whole-module equivalence claim. Only 27 direct public entries
currently have generated cases, and the EGA monochrome, Hercules, PC3270,
colour-memory fallback, and failed-detection paths have not executed. The
Turbo C flood-fill source also still expresses its stack transfer through the
typed driver boundary, while the native Rust entry models it explicitly.
`graph-map.json` keeps both limitations visible.

The next linked object is also identified: after ten alignment bytes,
`BGIOVR` begins at image offset `0x2430`. Its single 6,512-byte public
`__GRP_ovr` is byte-for-byte identical to the archived module. That object
contains the private driver implementation needed to replace the two typed
boundaries above; it is the next source-recovery target.

The public blob begins with a 32-byte header and a private gateway whose
46 command slots collapse to 23 distinct handler addresses. Reproduce that
map directly from the archived OMF and verify the whole blob against the
executable:

```sh
cargo run -q -p qmajik-recomp -- bgiovr-map \
  --library recomp/toolchains/tc201/TC/LIB/GRAPHICS.LIB \
  --segment-base 0x2430
```

`candidates/ovr.c` is the ordinary-C semantic recovery of those private
handlers. It contains 42 named state, math, drawing, installation, polygon,
and text-style helpers. The pure-C dispatcher now represents all 46 commands
and all 23 distinct handler targets; no missing target is replaced by a no-op
or assembly escape hatch.

The last four targets recovered were command 0 installation/query, command 2
mode initialization, command 14's stateful polygon controller, and command 36
text-style/font setup. Their C paths include the device far-call patch,
returned mode descriptor and screen scaling, polygon/error-buffer import,
bounded contour buffering, direct and outlined fills, bulk point ingestion,
overflow reporting, local default and stroked-font loading, size lookup, and
independent user scaling. Command 38 also retains its complete empty,
default-font, negative-start, device-owned, stroked-outline, and
filled-stroked routes.

The source compiles under Turbo C 2.00 and 2.01 without warnings or
machine-code escape hatches. With `-O -Z -ml`, 2.01 emits 11,906 bytes
(`a61c3377c44eb176a72a7f78722147c7ef57627a3c3a840fe51535c5e1fb00c6`)
and 2.00 emits 11,909 bytes
(`3c58f4dbca3e6f70704a1265408e9b1a8d6396ed7377299cfb4e5d1385fbf59c`).
The `-B` external-assembly route is no longer accepted as evidence: for this
larger source Turbo C emits malformed assembly with unresolved and duplicate
local labels, while its direct object backend succeeds without rewriting any
generated code.
`candidates/bgiovr-map.json` keeps source, target address, semantic, byte,
dispatcher, and runtime status explicit.

Current `BGIOVR` recovery status:

| Measure | Result |
|---|---:|
| Archived module bytes exact in `MAJIK.EXE` | 6,512 / 6,512 |
| Dispatch commands mapped | 46 / 46 |
| Distinct dispatch targets identified | 23 |
| Private semantic helpers recovered as C | 42 |
| Recovered helpers compiler-byte exact | 1 / 42 |
| Dispatcher semantically connected | 46 / 46 commands, 23 / 23 targets |
| Original-executable helper oracle | partial: generated cases for 42 / 42 helpers |
| Direct handler-composition oracle | partial: 23 / 23 targets |

The generated-input suites exercise every recovered helper and every direct
handler target against the linked DOS routines. They compare declared and
preserved registers, private and callback
memory writes, near return versus dispatcher-frame exit, and exact retired
instruction counts where callback composition does not obscure the boundary.
It has caught observable errors rather than merely confirming the port,
including wrong current-point results, viewport return state, stroke command
grammar, the stroked-font offset-table word width, and byte-carry timing.

`clip_line` no longer calls its original cutting loop. Its native Rust
counterpart is compared directly with the linked DOS routine on 12 generated
paths covering fast acceptance, clipping disabled, endpoint swaps, all four
edges, shared-outcode rejection, and both signed-word-overflow exits. The
oracle agrees on carry, all endpoint and preserved registers, private memory
writes, return control flow, and each path's retired-instruction count.
`clip_rectangle` has the same evidence on six more generated paths, including
the original's unusual rejected-endpoint retry and its SI/DI outputs. The
longer scripted gameplay regression also passes, although neither helper is
reached as an isolated hook in that golden session.

Forty-four generated handler cases directly exercise all 23 distinct target
entry points. That includes both bare-return targets, the reserved target that
leaves through the dispatcher's far frame, every coordinate-transform vector,
the drawing/text controllers, installation, mode initialization, polygon, and
all local style setters. Device-facing paths call a synthetic far routine that
records SI and the coordinate registers, avoiding display writes and manual
visual comparison. Twenty-three callback-free paths also match the original's
retired-instruction count.

These are still bounded path proofs, not exhaustive whole-overlay equivalence.
The C dispatcher switch itself is a semantic model rather than code executed
inside the DOS oracle, and callback instruction composition remains pending.
All 42 recovered helpers now have at least one standalone generated case;
`draw_clipped_line` has five covering thin acceptance/rejection, both thick
orientations, and independent flank clipping. Those cases compare registers,
memory, callback count/arguments, and control flow, but exclude aggregate
instruction cost because the native nested hooks report helper-local cost.
`candidates/bgiovr-map.json` keeps those limits separate from the complete
semantic command/target connection.

Verify the byte-exact no-op handler without any generated-assembly rewrite:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- verify \
  --manifest recomp/candidates/ovr.json \
  --toolchain recomp/toolchains/tc201
```

## Pure-C recompilation

`candidates/bgi.c` is now a zero-inline-assembly reconstruction. The source
contains no `asm`, `__emit__`, or interrupt-emission intrinsic, and the
manifest performs no generated-assembly rewrites. A Rust test enforces those
constraints.

The best-supported compiler options for this archived graphics module remain:

```text
-O -Z -ml -B
```

These enable jump optimization, register optimization, the large memory model,
and the compiler's generated-assembly path. `-B` does not authorize inline
assembly in the source. The exported BGI functions are declared `huge`, which
reproduces their per-module DS setup while allowing private near helpers to
reuse it. This is separate from the earlier finding that `MAJIK.EXE` linked
the huge-model C runtime.

Verify the current source with Turbo C 2.01 and Turbo Assembler 1.0:

```sh
nix develop path:. -c cargo run -q -p qmajik-recomp -- verify \
  --manifest recomp/candidates/bgi.json \
  --toolchain recomp/toolchains/tc201
```

The Rust runner forces SDL's offscreen video backend and dummy audio backend,
so compiler and verifier invocations do not create a DOSBox window.

Current zero-assembly result, identical with the 2.00 and 2.01 front ends:

| Measure | Result |
|---|---:|
| Manifest ranges exact | 38 / 58 |
| Exact bytes in those ranges | 1,702 |
| Inline assembly statements | 0 |
| Generated-assembly rewrites | 0 |
| Native Rust hooks | 58 / 58 mapped routines |
| New direct executable oracle | 93 cases over 38 routines |
| Real-file end-to-end oracles | 2 routines |

The new native entries are `setgraphbufsize`, `getmoderange`, `detectgraph`,
`getmaxx`, `getmaxy`, `getlinesettings`, `getfillsettings`, `getfillpattern`, `getaspectratio`,
`setaspectratio`, `getcolor`, `getbkcolor`, `getpalette`, and
`gettextsettings`, plus `imagesize`, `textheight`, `moverel`, `lineto`,
`linerel`, `arc`, `circle`, `pieslice`, `restorecrtmode`, `getmodename`, and
`setpalette`, plus `FORMAT_GRAPHICS_ERROR_NUMBER`, `grapherrormsg`,
`installuserdriver`, `installuserfont`, and `clearviewport`, followed by
`_GraphNotInstalled`, `graphdefaults`, `setgraphmode`, `closegraph`,
`registerfarbgidriver`, and `registerfarbgifont`, and finally `initgraph` and
`settextstyle`. Twenty-three of those thirty-eight also have
compiler-byte-exact C.
`getfillpattern` is one deliberate counterexample: its ordinary-C loop does
not select the archived `REP MOVSB`, but the Rust implementation is exact
against the linked executable on a generated eight-byte pattern. `detectgraph`
and `getmodename` are two more compiler-range exceptions. The private-prefix
range containing `FORMAT_GRAPHICS_ERROR_NUMBER`, plus `grapherrormsg`,
`installuserdriver`, and `installuserfont`, are also non-exact compiler ranges;
their native behavioral evidence remains separate from that compiler-byte
result.

The 93 new cases cover accepted and rejected buffer resizing, the active
registry path, zero extension of colour bytes, indirect driver limits, two far
aspect-ratio outputs, and complete 4-, 6-, 8-, 10-, and 17-byte structure
copies. The mode-range cases cover ordinary, single-mode, invalid, and
current-driver branches, including the AX/BX/ES scratch values visible at the
private GRAPH boundary. They also exercise the public image-size callback and
the otherwise observable data-segment value that `textheight` leaves in AX
when entering its driver. Public `detectgraph` is exact on the deterministic
VGA path; its
negative-result error translation remains implemented from exact C but does
not yet have a generated failing-probe case. The cases compare the original
routine and Rust hook from identical machine state, including return values,
memory writes, preserved state, driver arguments, and retired instruction
count. The drawing cases additionally prove the callback-visible `POP CX`
effects between line operations, the post-callback target reload in `linerel`,
aspect-ratio scaling, operation selection, and measured costs of
67/100/108 and 466/468/466 instructions. The latest cases cover both
`restorecrtmode` pointer-rotation paths, empty and nonempty mode-name copies,
and all three `setpalette` rejection predicates plus both accepted
background/non-background updates. Their path costs are measured at 44/49,
72+4 per copied character, and 13/18/20/62/63 instructions respectively.
The string and registry cases additionally cover one- and five-digit numeric
formatting, every documented `grapherrormsg` switch result, driver and font
registry new/existing/full paths, in-place trimming and uppercasing, and the
compiler's far-name-to-`DS` font-copy behavior. Both fixed and caller-supplied
fill restoration paths through `clearviewport` are checked through all six or
seven driver callbacks and their 279/327-instruction costs.
`graphdefaults` is checked through its ordered twenty-operation driver trace,
mode callback, complete viewport/palette/fill/line/text/point state, and
1,279-instruction cost. `setgraphmode` covers both early exits, nineteen-byte
overlay state copying, its ordered twenty-two-operation trace, aspect setup,
and both driver-image ownership paths at 1,424/1,429 instructions.
`registerfarbgidriver` and `registerfarbgifont` cover invalid headers and
versions, exhausted searches, successful in-place relocation, header mutation,
registry writes, and returned far pointers. `closegraph` covers inactive and
ordinary active shutdown; its allocated-buffer and allocated-font release
branches are implemented but still need heap-backed generated cases.
`_GraphNotInstalled` has a native termination test for both original messages
and exit code 255; because the original never returns, it cannot use the
ordinary return-and-rewind oracle.

`initgraph` has an ordinary generated case for failed autodetection. Its
successful real-file oracle instead boots two independent machines through the
actual `EGAVGA.BGI` load, then compares complete stable `GRAPHC` state, the
allocated and relocated driver image, the graphics buffer, BIOS video mode,
adapter image, and the exact 3,955-instruction call cost. This two-machine form
is required because a shadow rewind cannot restore a consumed host-side file
handle.

`settextstyle` has direct cases for default, raster, invalid-number,
already-current, already-loaded, and resident-font paths, with exact measured
costs of 75, 76, 80, 84, 96, and 107 instructions. A second independent-machine
oracle loads the real `TRIP.CHR`, compares registry state, allocation size,
allocated bytes, the aligned registered image, and the exact 936-instruction
total. Its missing-file fallback is implemented and measured at 382
instructions, but it is not counted as a maintained two-machine oracle.

All 58 mapped `GRAPHC` routines now have native Rust hooks. This is native
coverage of this object, not a claim that every branch or the whole game has
been behaviorally proved.

The extra manifest range is the 376-byte private prefix before the 57 archived
publics. The 20 non-exact ranges are:

```text
FORMAT_GRAPHICS_ERROR_NUMBER  __move             grapherrormsg
_GraphNotInstalled            graphdefaults      initgraph
setgraphmode                  settextstyle       registerfarbgidriver
registerfarbgifont            detectgraph        installuserdriver
installuserfont               closegraph         getmodename
getfillpattern                setfillpattern     setallpalette
putimage                      outtext
```

This list includes downstream near-call displacement changes caused by longer
private helpers; it is not a claim that all 20 high-level functions have wrong
semantics. `putimage`, for example, still differs at the local-word allocation:
the public compiler emits the three-byte `SUB SP,2`, while the archived object
uses two one-byte `DEC SP` instructions. The old verifier rewrite that hid this
difference has been removed.

The direct pure-C gaps are concentrated in operations for which the archived
object uses 8086 string instructions, segment-register manipulation, or direct
DOS interrupts: `REP MOVSB`, `REPE CMPSB`, `REPNE SCASB`, `INT 21h`, and
explicit `DS`/`ES` changes. Ordinary Turbo C loops preserve semantics but use
different instructions and often different lengths.

`candidates/variants.c` is a batch formulation corpus for these helpers. It
currently exercises multiple pointer, index, value-temporary, and loop forms
for copy, compare, uppercase, string-end, and fixed-length move operations.
The tested compiler-option sets include the base options plus speed generation,
80186 generation, disabled automatic registers, stack frames, and word
alignment. None of the tested ordinary-C forms emits the archived string
instruction bodies. This is bounded evidence about the tested grammar, not a
proof that no possible C token sequence can match.

`candidates/stackvar.c` separately probes the local-word allocation mismatch
in `putimage`. A word, a two-byte array, a two-byte structure, a union, and two
separate byte locals all select `SUB SP,2` under the archival compiler.
Compiler switches for stack frames, stack checking, speed, 80186 generation,
word alignment, automatic registers, and both optimizers also fail to select
the archived `DEC SP; DEC SP`. This is bounded negative evidence over the
tested legal-C forms, not a claim that the two encodings differ semantically.

Compile and score the base corpus:

```sh
cargo run -q -p qmajik-recomp -- compile \
  --toolchain recomp/toolchains/tc201 \
  --source recomp/candidates/variants.c \
  --flag -O --flag -Z --flag -ml --flag -B
cargo run -q -p qmajik-recomp -- formulations \
  --manifest recomp/candidates/variants.json
```

The current best byte edit distances are 26 for far copy, 39 for far compare,
28 for uppercase, 18 for string-end, and 26 for `__move`; zero would be an
exact formulation.

Inspect any generated object directly:

```sh
cargo run -q -p qmajik-recomp -- object \
  --input recomp/candidates/BGI.OBJ
```

## Proof boundary

The current state is:

- compiler family, linked patch version, and memory model identified;
- the archived `GRAPHC` object mapped to 57 exact code publics;
- the immediately following archived `GRAPH` object mapped to 49 exact code
  publics;
- a readable zero-inline-assembly C baseline that compiles under both front
  ends;
- all 49 `GRAPH` publics recovered as semantic C behind a typed private-driver
  boundary, with compiler-byte and runtime status kept explicitly non-exact;
- the complete `BGIOVR` command table semantically connected across all 46
  commands and all 23 targets, with 42 private helpers recovered as ordinary C
  and one compiler-byte-exact helper;
- all 42 recovered BGIOVR helpers covered by generated executable-oracle paths,
  with callback-composition limits kept explicit;
- 38 of 58 manifest ranges relocation-aware exact with no byte rewrite;
- all 58 mapped `GRAPHC` routines installed as native Rust hooks;
- 93 new direct executable-oracle cases over 38 `GRAPHC` routines, plus
  independent real-file end-to-end oracles for `initgraph` and
  `settextstyle`;
- 20 ranges still fail exact recompilation, including private helper bodies
  that use instructions ordinary tested C forms do not select;
- all 451 classified game-source entries covered by 448 ordinary-C functions
  whose compiler-controlled bytes match their executable ranges;
- exact link/data layout, a complete rebuilt DOS executable, and the Rust port
  remain unproved.

Game-owned function-body recovery as byte-identical pure C is therefore
achieved for the classified census. A byte-identical complete executable is
not: the recovered functions have not yet been assembled into the original
module, data, and link layout. The next mechanical work for a DOS rebuild is
recovering those program-level boundaries and linking the verified source with
the exact archived libraries. Separately, the graphics formulation search
remains useful only if replacing archived library objects with C is desired.
Behavioral equivalence and the later native Rust translation remain distinct
proof obligations.

A later Rust translation should consume only verified C slices and must still
pass behavioral differential tests against the original DOS executable.
