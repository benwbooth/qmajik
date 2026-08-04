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

All game objects (creatures, items, effects, events, map features) are
records from the pool allocator at 0x337FB (free list head in the
D513B0 group) and share an intrusive doubly-linked header. Different
families reuse the same offsets for different meanings — name fields by
the family the surrounding code actually handles.

### Generic pool record header [shims records.rs, src listnew.c]

| offset | name        | type      | meaning |
|--------|-------------|-----------|---------|
| +0x00  | next        | far ptr   | next record in chain (walking is a plain deref) |
| +0x04  | previous    | far ptr   | previous record in chain |
| +0x08  | kind        | word      | primary key: effect kind / record type (find_first_by_primary_word walks on this) |
| +0x0a  | handler     | word      | callback selector (descriptor +0x0d) |
| +0x0c  | selector    | word      | event dispatch selector (event pump reads +0xc) |
| +0x0e  | code        | word      | effect-score code (0x464, 0x3f0 light aura, 0x414 command, ...) |
| +0x10  | flags       | word      | family flags (item: 0x2 = identified); one constructor fills it as strength [shims RECORD_STRENGTH] |
| +0x12  | magnitude   | word      | magnitude / level / amount [shims RECORD_MAGNITUDE] |
| +0x14  | contents    | far ptr   | chain of records hanging beneath this one [shims RECORD_CONTENTS] |

A bare "spare" record is 20 bytes, all ten words cleared on allocation
[shims]. An "owner" record (lies on a grid position, owns the chain
beneath the position) is 24 bytes [shims].

### Creature (actor) record — 49 bytes (0x31) [shims records.rs, RE]

Header as above, then:

| offset | name          | type    | meaning |
|--------|---------------|---------|---------|
| +0x08  | effects       | far ptr | child-effect chain head (status/spell children prepend here) |
| +0x12  | magnitude     | word    | descriptor index / clamped level in status children |
| +0x14  | stats         | far ptr | 28-byte (0x1C) stats block, see below |
| +0x24  | accumulated_value | word | running counter used by several passes [src x8] |
| +0x28  | power         | byte    | encounter power level (spawn grant writes it) [RE] |
| +0x2b  | row           | byte    | tile row [src x22] |
| +0x2c  | column        | byte    | tile column [src x22] |
| +0x2d  | state_flags   | byte    | 0x4 = spellcasting, 0x80 = guard/dead gate; status masks OR in here [RE] |
| +0x2e  | display_code  | byte    | ASCII display code, mapped via the 256-byte table at flat 0x51964 to a sprite [RE] |
| +0x30  | status_mask   | word    | status bit mask (blinded 0x80, ...); high nibble = alignment in definitions [RE] |

### Creature stats block — 28 bytes (0x1C) at creature+0x14 [shims, RE]

| offset | name              | meaning |
|--------|-------------------|---------|
| +0x06  | physique          | strength; melee bonus = max(0,(physique-18)/2) [RE 0x34693] |
| +0x07  | combat_power      | attacker CP − defender CP enters the to-hit threshold [RE 0x3506D] |
| +0x0c  | to_hit            | base to-hit |
| +0x0d  | damage            | base damage |
| +0x0e  | maximum_hit_points| max HP |
| +0x10  | hit_points        | current HP |
| +0x13  | mana              | current magic energy (cast cost byte subtracts here) [RE] |
| +0x14  | energy_points     | [src] |
| +0x19  | pace              | movement pace [shims] |
| +0x1a  | stealth           | stealth / line-of-sight trait [shims; RE calls it LOS] |
| +0x1b  | armor_base        | absorption / protection base [RE damage formula] |

### Item record [shims records.rs]

Header as above, then:

| offset | name     | type    | meaning |
|--------|----------|---------|---------|
| +0x0f  | variant  | byte    | variant within the kind's own 33-byte table [shims ITEM_VARIANT] |
| +0x10  | flags    | word    | 0x2 = identified, 0x20 = woven [RE] |
| +0x12  | kind     | byte    | kind within the class table (11-byte entries) [shims ITEM_KIND] |
| +0x13  | class    | byte    | which class table [shims ITEM_CLASS] |
| +0x14  | effects  | far ptr | item child-effect chain (charges, poison, enchants) [shims ITEM_EFFECTS] |
| +0x1c  | slots    | far ptr | holder slots: 16 four-byte slot pointers [shims HOLDER_SLOTS] |

### Map cell / grids [src, shims]

- `cell_lists` — array of far pointers to cell record chains, four bytes
  per element, at flat 0x40AD2 (DS:0x12 of the D40AC0 group)
  [shims RECORD_LISTS].
- list_grid rows: per-cell `{ ..., list_index (word), kind (word) }`;
  grid far ptr lives at gameinit_data_prefix+0xfe [src cellrm.c].
- dirty_grid: per-cell `{ glyph (byte), flags (byte) }`, far ptr at
  gameinit_data_prefix+0x131 [src cellrm.c].
- map_cell views in fragments: +0x00/+0x02/+0x04 are record indices
  (object/actor/floor), +0x06 kind/state word [src].

### Game-state block (DGROUP base, segment 4057, flat 0x40570) [RE]

Offsets relative to `QMAJIK_GAME_DATA_BASE` (gstate.h):

| offset  | meaning |
|---------|---------|
| +0x11e  | turn counter (new game writes 0) |
| +0x120  | depth — fixed 0x4b (75), never incremented; single-level game |
| +0x13b  | far ptr to the main tile grid (byte+1 bit 0x1 = lit/FOV, bit 0x2 = LOS mark) |
| +0x143  | player column (word) |
| +0x145  | player row (word) |

(Extend from the shims catalog as entries are confirmed.)

### Definition tables (in the nd blobs) [RE]

- Item class table: far-ptr table at flat 0x44C67 (= nd003a+0x4187),
  indexed by class 1..8 → arrays of 11-byte kind entries
  `{glyph +0, name far ptr +1, value word +9}`, terminated by glyph 0.
- Variant entries are 33 bytes, reached through the pointer five bytes
  into the kind entry [shims].
- Monster table: flat 0x48E94 (= nd004+0x3144): 22 group records of 12
  bytes → arrays of 50-byte variant defs (238 total). Variant def:
  name far ptr +0, HP dice +8 / die +0xA / base +0xC, glyph +0x12,
  potency +0x14, min depth +0x15, move delay +0x16, physique +0x17,
  combat power +0x19, to-hit +0x1D, damage +0x1E, absorb +0x1F,
  LOS +0x20, flags +0x21, scaled profile +0x2E bit 0, alignment high
  nibble of +0x30.
- Spell/status descriptors: stride 33 starting flat 0x4CA50 (N008):
  +0x00 cast time, +0x01 mana cost, +0x02 level, +0x03 area-radius
  divisor, +0x04 projectile sprite, +0x05/+0x07 name far ptrs,
  +0x09 flags word (0x1000 = no duplicate), +0x0d effect callback,
  +0x0f touch-item callback, +0x11 touch-actor callback, +0x13
  touch-tile callback, +0x15 child kind / resist code, +0x19 removal
  timer scale / bolt die.
- Effect callback table: flat 0x4E121 (selector → far fn) [RE].
- Actor sprite map: 256-byte table at flat 0x51964, direct index by
  display code [RE].

### nd blob anchors (generated data files — do not hand-rename fields)

| public | flat base | contents |
|--------|-----------|----------|
| nd000  | 0x40570   | DGROUP head: game-state block |
| nd002  | 0x40AC0   | cell_lists region (D40AC0 group) |
| nd003a | 0x40AE0   | item name strings + item class/kind tables (0x44C67) |
| nd004  | 0x45D50   | message strings + monster tables (0x48E94) + ability banks (0x48FA2) |
| nd005  | 0x4A140   | menu strings (menuall group, DS 4A14) |
| nd006  | 0x4BA10   | cast-command strings (c172all group, DS 4BA1) |
| nd007  | 0x4C590   | misc message strings |
| nd008  | 0x4CA50   | spell templates (stride 33) + callback table (0x4E121) |
| nd009  | 0x4F0F0   | statall group data (shared_message_buffer at +0x6) |
| nd011  | 0x4FF00   | navall group data (divine/arcane spell lists) |
| nd014  | 0x513B0   | allocator/free-list group (c337all) |
| nd016  | 0x51940   | actor sprite map (0x51964) |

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
