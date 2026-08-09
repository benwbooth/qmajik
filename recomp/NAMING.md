Semantic naming dictionary for the recovered MAJIK.EXE source
==============================================================

This file is the single authority for the placeholder-rename campaign.
Every rename in `recomp/source` must (a) come from this dictionary or be
derived from in-file usage evidence, and (b) leave the rebuilt MAJIK.EXE
byte-identical (`nix develop path:. -c tools/verify_exact.sh <TUs>`).

Evidence tags: [shims] = lockstep-verified Rust re-implementation preserved
at Git tag `all-oracles-rust-port-complete`; [RE] = cited reverse-engineering
notes from that campaign; [src] = usage evidence inside the recovered C
itself.


Hard rules for every edit
-------------------------

1. **CRLF only.** Turbo C 2.01 silently truncates its input at the first
   LF-only line. After editing any file, run
   `python3 tools/crlfize.py recomp/source/<file> ...` (idempotent).
2. **Keep public names and linker manifests synchronized.** A public or
   extern symbol may be renamed only when every declaration, caller,
   `recomp/manifests/*.json` entry, and `recomp/program.json` reference is
   updated in the same exact-build batch.
3. **Grep before renaming.** Fragments are `#include`d into umbrella TUs,
   so identifiers can be shared across files. Before renaming anything,
   `grep -rn '\b<name>\b' recomp/source` — rename only if every
   occurrence is inside files you own; otherwise leave it and report.
4. **Preserve representation and ordering.** Field sizes, offsets,
   initializer values, declaration order, include order, and guard
   structure are load-bearing. C89 typedefs may alias recovered record
   types, and named constants may replace literals, but neither may alter
   storage, signedness, calling convention, or emitted data.
5. Comments state what the code demonstrably does; do not speculate.
   Keep the existing top-of-file "recovered from MAJIK.EXE" style.
6. Prefer typed C89 enums for closed domains and integral rules. Keep
   hexadecimal `#define`s for bit masks and use decimal enum values for
   non-bitwise IDs, sizes, limits, probabilities, and units. Generated
   table payloads are documented as tables rather than assigning invented
   semantic names to every byte.
7. After every coherent batch, rebuild every affected umbrella with
   `tools/verify_exact.sh`; periodically run the complete nineteen-unit
   gate. Run `tools/verify_source_syntax.sh` to parse every recovered C
   fragment independently with the editor's C89 compatibility settings, and
   `tools/audit_call_arity.py` to reject unexpected disagreement
   between direct calls and recovered definitions.
   A batch is accepted only when both checks pass and the rebuilt executable
   remains byte-identical to the original.
8. **Source filenames are semantic and DOS 8.3-compatible.** Keep the
   basename at eight characters or fewer because the Turbo C round-trip
   rejects longer source names. Preserve recovered segment addresses in
   comments and manifests, not as opaque primary filenames.


Shared-definition ownership
---------------------------

Proven shared layouts and declarations have one guarded header as their
owner.  Do not copy a complete shared structure into another fragment merely
to give its fields local names.  Use these canonical headers instead:

| header | owned definitions |
|--------|-------------------|
| `records.h` | intrusive links, 20-byte effects/actions, 24-byte owner records, far-pointer word view |
| `items.h` | item records, kind entries, and variant descriptors |
| `itemgen.h` | item-factory templates, definitions, and generated effect views |
| `actors.h` | actor records, actor stats, bestiary kinds/templates, and grants |
| `maptypes.h` | signed and unsigned dungeon cells plus display cells |
| `gstate.h` | direction turns and the shared DGROUP game-state record |
| `effects.h` | 33-byte master effect/action definitions |
| `events.h` | timed event records |
| `menus.h` | menu entries and menu-selection storage |
| `display.h` | display configuration/runtime records |
| `statusui.h` | status-condition flag/descriptor pairs |
| `deities.h` | deity definitions |
| `poolmem.h` | allocator/free-list global declarations |
| `invoke.h` | shared invocation handler declarations |

A shared global has exactly one storage definition in a `.c` fragment and an
`extern` declaration in its owning header.  Shared constants live in the
closest domain header (normally `qconst.h`); a file-local enum is appropriate
only when the closed domain truly belongs to one implementation.

A narrow private overlay is still allowed when it expresses a genuinely
different family, preserves signedness needed for exact code generation,
splits a far pointer into its original word operations, or represents an
unproved interpretation.  State the reason in a comment.  Such an overlay is
not an excuse to repeat a fully proved actor, item, effect, map, definition, or
game-state layout.

`recomp/SHARED-DEFINITIONS.md` records the ownership model and the small set
of reviewed same-size semantic types.  Run
`tools/audit_shared_definitions.py` after ownership, header, macro, global, or
filename changes; an unreviewed duplicate or partial canonical layout is a
build-stopping error.

Use a domain numeric typedef only when the type prevents interchange of
distinct concepts at interfaces (for example, an encoded far address kept in
an `unsigned long`).  Do not introduce aliases such as `u16` or `uint`; they
hide the historical C representation without adding meaning.


Canonical record layouts
------------------------

The full verified catalog lives in `recomp/NAMING-catalog.md` (extracted from
the lockstep shims preserved at `all-oracles-rust-port-complete`; read the
sections for your files before naming anything). The load-bearing core:

All game objects (creatures, items, effects, events, map features) are
records from the pool allocator at image 0x337FB and share an intrusive
doubly-linked header. Families reuse the same offsets for different
meanings — name fields by the family the surrounding code handles.

### Generic pool record header [shims; src listnew.c]

| offset | name        | type      | meaning |
|--------|-------------|-----------|---------|
| +0x00  | next        | far ptr   | next record in chain (walking is a plain deref) |
| +0x04  | previous    | far ptr   | previous record in chain |
| +0x08  | kind        | word      | primary key: record/effect kind (find-by-kind walks on it) |
| +0x0a  | handler     | word      | handler number, index into the handler table at 0x4E121 |
| +0x0c  | flags       | word      | flags callers set as they attach; the event pump dispatches on it |
| +0x0e  | tag         | word      | second identifier, searched by its own function |
| +0x10  | strength    | word      | the field prepare_record fills (item family: flags) |
| +0x12  | magnitude   | word      | magnitude / level / glyph, per family |
| +0x14  | contents    | far ptr   | chain of records hanging beneath this one |

A bare "spare" record is 20 bytes (ten words, all cleared on
allocation); an "owner" record (owns a grid position's chain) is 24
bytes; a creature record is 49 bytes.

### Creature (actor) record — 49 bytes [shims]

| offset | name          | type    | meaning |
|--------|---------------|---------|---------|
| +0x08  | effects       | far ptr | the creature's own effect chain (children prepend here) |
| +0x10  | quarry        | far ptr | what it has fixed on; null until it notices something |
| +0x14  | stats         | far ptr | 28-byte stats/kind block (below) |
| +0x1c  | slots         | far ptr | sixteen equipment-slot pointers, null where empty |
| +0x24  | stored_moves  | word    | turn credit a banked creature accumulates instead of acting |
| +0x26  | variant       | byte    | which variant template it was made from |
| +0x27  | kind_index    | byte    | creature-kind index (never touched by the pool clear) |
| +0x28  | level         | byte    | level; half-plus-ten is its hearing radius |
| +0x29  | armour        | byte    | armour byte |
| +0x2a  | shield        | byte    | shield byte (never cleared on reuse) |
| +0x2b  | row           | byte    | the square it stands on |
| +0x2c  | column        | byte    | the square it stands on |
| +0x2d  | state_flags   | byte    | 0x1 hunting, 0x2 asleep/banked, 0x8 sees through walls, 0x10 confused, 0x20 hidden, 0x40 sees hidden, 0x80 no longer there |
| +0x2e  | glyph         | byte    | display code, remapped via the 256-byte table at 0x51964 |
| +0x2f  | temperament   | byte    | rank the chase ladder switches on (0 timid ... 6 wary) |
| +0x30  | modes         | byte    | 0x1 never notices, 0x10 treads softly, 0x80 cannot see |

### Creature stats block — 28 bytes at creature+0x14 [shims]

| offset | name              | meaning |
|--------|-------------------|---------|
| +0x00  | stat_copy[6]      | working copies of the six base stats |
| +0x06  | stats_base[6]     | the six base stats |
| +0x0c  | seventh_stat      | (to-hit in the combat formulas) |
| +0x0d  | eighth_stat       | (damage in the combat formulas) |
| +0x0e  | maximum_hit_points| max of the hit-point pair |
| +0x10  | hit_points        | current hit points (the panel's hits line) |
| +0x12  | morale            | morale pair, low word |
| +0x13  | mana              | the panel's "Mana" line |
| +0x14  | experience        | experience (dword) |
| +0x18  | pace_now          | working pace |
| +0x19  | pace              | pace trait byte |
| +0x1a  | stealth           | stealth trait byte |
| +0x1b  | armour_base       | the panel's armour line |

### Item record [shims]

| offset | name       | type    | meaning |
|--------|------------|---------|---------|
| +0x08  | level      | word    | the clamped level the factory fills |
| +0x0a  | quality    | byte    | quality (0 = plain default) |
| +0x0b  | appearance | byte    | copied from the descriptor |
| +0x0c  | grade      | byte    | copied from the descriptor |
| +0x0d  | row        | byte    | the square it lies on |
| +0x0e  | column     | byte    | the square it lies on |
| +0x0f  | variant    | byte    | variant within the kind's 33-byte table |
| +0x10  | flags      | word    | 0x8 flag-eight, 0x10 in-pile, 0x100 blessed, 0x200 cursed, 0x2 identified [RE] |
| +0x12  | kind       | byte    | kind within the class table (11-byte entries) |
| +0x13  | class      | byte    | which class table |
| +0x14  | effects    | far ptr | the item's effect chain |

### Grid entry — 8 bytes per map square [shims]

| offset | name       | meaning |
|--------|------------|---------|
| +0x00  | floor_list | indexes the owner/floor list table at 0x40ACA |
| +0x02  | creature   | indexes the creature list table at 0x40ACE; reserves the position |
| +0x04  | record_list| indexes the record list table at 0x40AD2; mapgen reads it as the room slot |
| +0x06  | terrain    | the position's kind word (2 solid, 3 doorway/uncarved, 6 plain, 8 wall/carved) |

### Game-state block (DGROUP, segment 4057, flat 0x40570)

Offsets from `QMAJIK_GAME_DATA_BASE` (gstate.h); see catalog section 11:
+0x0c view width, +0x0e view height, +0x10 column steps, +0x24 row
steps, +0x6c map showing, +0x100 run image, +0x104 region buffer,
+0x108 grid pointer, +0x110 wipe image, +0x114 view top, +0x116 view
left, +0x11e game clock (turn counter), +0x120 dungeon level (fixed 75),
+0x129 shown top, +0x12b shown left, +0x131 event queue / holders,
+0x139 message line, +0x13b screen/terrain grid pointer, +0x13f
creatures alive, +0x143 hero far pointer (low word; high at +0x145).

(The RE notes' "[4057:0x143/145] = player position" was a misreading:
those words are the two halves of the hero pointer.)

### Definition tables (inside the serialized data images) [shims, RE]

See catalog sections 5, 7, 8: item class tables at 0x44C67 (11-byte
kind entries, 33-byte variant descriptors via +0x05), bestiary kind
pointers at `bestiary_data+0x3144` (12-byte entries, 50-byte templates), master
variant/descriptor table at 0x4CA50 (stride 33), handler table at
0x4E121, glyph remap at 0x51964.

### Serialized data anchors (generated files)

Active generated filenames and public anchors are semantic:

| source | public anchor | contents |
|--------|---------------|----------|
| `INITDATA.C` | `movement_and_startup_data` | DGROUP head, direction tables, startup state |
| `INITTEXT.C` | `startup_message_data` | startup and initialization text |
| `CELLDATA.C` | `cell_list_data` | floor, creature, and record list-table anchors |
| `ITEMDEFS.C` | `item_definition_data` | enchantments, properties, class tables, glyphs, and name slots |
| `BESTDATA.C` | `bestiary_data` | creature definitions, messages, kind pointers, and grant tables |
| `MENUDATA.C` | `menu_display_data` | menus, captions, names, and display messages |
| `CMDDATA.C` | `command_message_data` | command strings and prompts |
| `ITCMDATA.C` | `item_command_data` | item-command menus and messages |
| `ITMTEXT.C` | `item_name_data` | item-name and descriptor-data tail |
| `MAPRDATA.C` | `map_runtime_data` | map runtime pointers, grids, and temporary state |
| `MAPTEXT.C` | `map_message_data` | map-generation and navigation messages |

These files serialize recovered byte images. Payload bytes remain hexadecimal
and pointer slots use stable `serialized_bytes_NNNN` and
`relocated_pointer_NNNN` ordinals when their narrower purpose is not proved.
Those ordinals are evidence labels, not placeholders in executable code; do
not invent per-byte enum meanings merely to remove numeric data values.

### Function declarations and editor navigation

Game functions have one analysis-visible declaration in the subsystem headers
included by `qapi.h`; see `FUNCTION-API.md`.  Do not add a function declaration
to a C fragment.  Turbo-specific calling sequences belong in the generated
per-translation-unit call headers and their documented override table, while
Clang and VS Code use the semantic subsystem headers.  This separation is
checked by `tools/audit_function_api.py`; direct call shapes are checked by
`tools/audit_call_arity.py`.

Placeholder policy
------------------

- **Every name must be contextual.** Offset-flavored names
  (`header_04`, `unused_0c`, `pad_18`) are still placeholders — do not
  introduce them. Split every gap field into the real named fields of
  the family the code handles (sizes must sum identically so the layout
  cannot move). Resolve unknowns from callers, the shims preserved at
  `all-oracles-rust-port-complete`, and this dictionary before settling on a
  name; if a byte's purpose is genuinely undetermined after that, give
  it the most specific honest role name the evidence supports (e.g.
  `detail`, `spare_word`) and note the uncertainty in a comment — never
  a bare offset.
- `value_N` in `record_words`-style views: N counts words — value_4 is
  the word at +0x08 (kind), value_5 at +0x0a (handler), value_7 at
  +0x0e (code), value_8 at +0x10 (flags), value_9 at +0x12 (magnitude).
- DS-offset globals (`display_value_09ad`, `gameinit_value_0131`, ...)
  and `message_NNNN` publics are renamed in the manifest-synced public
  pass, not per-fragment. Local `#define` aliases of them may be kept
  but should agree with this dictionary.
