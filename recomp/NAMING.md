Semantic naming dictionary for the recovered MAJIK.EXE source
==============================================================

This file is the single authority for the placeholder-rename campaign.
Every rename in `recomp/source` must (a) come from this dictionary or be
derived from in-file usage evidence, and (b) leave the rebuilt MAJIK.EXE
byte-identical (`nix develop path:. -c tools/verify_exact.sh <TUs>`).

Evidence tags: [shims] = lockstep-verified Rust re-implementation in
`crates/dos/src/shims/*.rs`; [RE] = cited reverse-engineering notes from
the port campaign; [src] = usage evidence inside the recovered C itself.


Hard rules for every edit
-------------------------

1. **CRLF only.** Turbo C 2.01 silently truncates its input at the first
   LF-only line. After editing any file, run
   `python3 tools/crlfize.py recomp/source/<file> ...` (idempotent).
2. **Never rename a public or extern symbol** in this pass. If an
   identifier is declared `extern`, or is a file-scope definition without
   `static`, or appears in any `recomp/source/*.json` /
   `recomp/program.json`, leave its name alone (publics are renamed in a
   separate manifest-synced pass). Renaming is free for: struct tags,
   struct fields, locals, parameters, macros, and `static` symbols —
   provided every occurrence is updated.
3. **Grep before renaming.** Fragments are `#include`d into umbrella TUs,
   so identifiers can be shared across files. Before renaming anything,
   `grep -rn '\b<name>\b' recomp/source` — rename only if every
   occurrence is inside files you own; otherwise leave it and report.
4. **Change names and comments only.** Never alter types, array sizes,
   initializer values, numeric literals, string literals, declaration
   order, `#include` order, or `QMAJIK_*` guard structure. Field sizes
   and offsets are load-bearing: the binary must not move by a byte.
5. Comments state what the code demonstrably does; do not speculate.
   Keep the existing top-of-file "recovered from MAJIK.EXE" style.


Canonical record layouts
------------------------

The full verified catalog lives in `recomp/NAMING-catalog.md` (extracted
from the lockstep shims — read the sections for your files before
naming anything). The load-bearing core:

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

### Definition tables (inside the nd blobs) [shims, RE]

See catalog sections 5, 7, 8: item class tables at 0x44C67 (11-byte
kind entries, 33-byte variant descriptors via +0x05), bestiary kind
pointers at nd004+0x3144 (12-byte entries, 50-byte templates), master
variant/descriptor table at 0x4CA50 (stride 33), handler table at
0x4E121, glyph remap at 0x51964.

### nd blob anchors (generated data files — do not hand-rename fields)

| public | flat base | contents |
|--------|-----------|----------|
| nd000  | 0x40570   | DGROUP head: game-state block, direction tables |
| nd002  | 0x40AC0   | list-table region (floor 0x40ACA / creature 0x40ACE / record 0x40AD2) |
| nd003a | 0x40AE0   | item factory data: enchantments, properties (0x41156), class tables (0x44C67), ground glyphs, name slots |
| nd004  | 0x45D50   | bestiary block: message strings, kind pointers (0x48E94), grant tables |
| nd005  | 0x4A140   | caption/names block (menuall group, DS 4A14) |
| nd006  | 0x4BA10   | cast-command strings (c172all group, DS 4BA1) |
| nd007  | 0x4C590   | block arena + misc message strings |
| nd008  | 0x4CA50   | master variant table (stride 33) + handler table (0x4E121) |
| nd009  | 0x4F0F0   | scratch text block (shared buffer at +0x6) |
| nd011  | 0x4FF00   | navall group data (divine/arcane spell lists) |
| nd014  | 0x513B0   | record pool segment (free lists, counts, exhaustion messages) |
| nd016  | 0x51940   | display setup block (glyph remap 0x51964, layer table, view frame) |

The `b####`/`p####` fields inside N0*.C/ND0*.C are generated from the
binary; annotate regions with comments instead of renaming fields.

Placeholder policy
------------------

- **Every name must be contextual.** Offset-flavored names
  (`header_04`, `unused_0c`, `pad_18`) are still placeholders — do not
  introduce them. Split every gap field into the real named fields of
  the family the code handles (sizes must sum identically so the layout
  cannot move). Resolve unknowns from callers, the shims in
  `crates/dos/src/shims/`, and this dictionary before settling on a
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
