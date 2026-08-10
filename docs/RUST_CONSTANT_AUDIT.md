# Rust constant and enum audit

This audit covers every Rust source file in the workspace. It distinguishes
values that are identities from values that are genuinely numeric or
combinable. The goal is readable game logic, not eliminating `const`: an enum
is correct for one value chosen from a closed set, while a constant remains
correct for a magnitude, formula parameter, bit mask, sentinel, resource, or
immutable table.

The inventory command is:

```sh
rg -n '^\s*(pub(\([^)]*\))?\s+)?const\s+[A-Za-z_][A-Za-z0-9_]*\s*:' --glob '*.rs'
```

The audit began with 2,110 declarations in 36 files. After replacing closed
identity domains and deleting duplicated count/index constants, 1,346
declarations remain in the same 36 files. The other 21 Rust files contain no
constant declarations.

## Decision rules

Convert a value to an enum when all of these are true:

- it selects one member of a closed semantic domain;
- different members are not meaningfully combined with bitwise operators;
- arbitrary or future numeric values are not valid at that boundary; and
- ordinal arithmetic is not the purpose of the value.

Keep a constant when it is one of the following:

- a probability, threshold, divisor, scale, duration, frequency, coordinate,
  capacity, byte count, or other real magnitude;
- a combinable flag. These use typed flag wrappers where the gameplay domain
  is known, and hexadecimal remains appropriate for bit layout;
- a sentinel in an otherwise open numeric protocol;
- an immutable slice, lookup/permutation table, palette, string table, font,
  embedded binary resource, or typed catalog definition;
- a binary format signature, byte offset, mask, schema version, or compiler
  layout fact in the reconstruction tooling; or
- a terrain/catalog code whose domain is intentionally open. For example,
  `TerrainKind` must represent transient generation codes and all catalog
  indexes, not only the four especially common named values.

## Closed domains now represented by types

The audit introduced or expanded semantic enums for:

- action definitions, effect kinds, effect tags, and dispatch handlers;
- keyboard keys, machine pace classes, DOS palette colours, terrain-resource
  tiles, and map glyph identities;
- actor attributes, species, temperaments, every human template, playable and
  advancement classes, equipment slots, and the global were adjective;
- item classes and the used general, restricted-magic, weapon, treasure, gem,
  coin, trap, spellbook, and terrain/fixture kind or variant domains;
- material-valued enchantments and divine/arcane spell-library selection;
- status-panel rows, numeric-input radix, seasons, and reaction messages; and
- sparse context-specific selectors such as generated-field property groups
  and spell-library title slots.

Typed immutable tables replace arithmetic identity ranges where order is
meaningful. Examples include the special-object action choices, coin
denominations, character-class policy lists, species vulnerability lists,
equipment-slot traversal, and rubble-glyph choices.

Combinable domains remain typed bitsets rather than enums:

- `EffectFlags`, `ItemFlags`, `ActorStateFlags`, and `ActorModes`;
- `ItemKindCapabilities`, `ItemCategoryFlags`, and `ItemDescriptorFlags`;
- `ActionDefinitionFlags`; and
- `SpellTraditions`.

## File-by-file disposition

The count is the number of declarations deliberately remaining after this
audit, not a count of unexplained identities.

| File | Count | Why the remaining constants are not enums |
|---|---:|---|
| `crates/qmajik/build.rs` | 0 | No constants. |
| `crates/qmajik/examples/generate_player_reference.rs` | 8 | Bitmap geometry, packed-resource plane layouts, and the EGA palette. Item classes and terrain tiles now use enums. |
| `crates/qmajik/src/actorsys.rs` | 110 | Creature-generation rolls, scaling, thresholds, messages, AI situation bit masks, and typed class-policy tables. Human roles, reveal glyphs, and species are enums. |
| `crates/qmajik/src/backend.rs` | 24 | Window/font geometry, BGI plane layout, BIOS masks, host timing/audio coefficients, and the EGA palette. |
| `crates/qmajik/src/catalog_symbols.rs` | 0 | All catalog identities are generated enums. |
| `crates/qmajik/src/catalogs.rs` | 26 | The item classes, action table, and 23 per-species template slices are typed immutable catalog data, not scalar IDs. |
| `crates/qmajik/src/cellrm.rs` | 9 | Map bounds and the size/base of the confusion-glyph range. |
| `crates/qmajik/src/commands.rs` | 40 | Command odds, limits, distances, capacities, and damage formulas. Lock-picking human templates and terrain glyphs now use enums. |
| `crates/qmajik/src/deitysys.rs` | 61 | Favour bands, probabilities, event/calendar durations, transformation magnitudes, and mood text. Deities and season starts are enums. |
| `crates/qmajik/src/display.rs` | 165 | Display geometry, packed-bitmap layout, title coordinates, calibration thresholds, immutable character mapping, and exact PC-speaker sound recipes. Adapter, mode, pace, colour, splash, and terrain-tile identities are enums. |
| `crates/qmajik/src/effacts.rs` | 58 | Effect formulas, ranges, delays, probability thresholds, and typed class/action choice tables. The former numeric action range is enum-keyed. |
| `crates/qmajik/src/embedded_resources.rs` | 6 | `include_bytes!` resources and the immutable resource-name lookup table. |
| `crates/qmajik/src/fightall.rs` | 108 | Combat formulas, odds, decay/upkeep timing, geometry, sound/message tables, and bit-operation shifts/masks. Auxiliary-field state is a named effect flag. |
| `crates/qmajik/src/gameinit.rs` | 44 | Map/view dimensions, perception and regeneration formulas, scheduler timing, combinable serialized argument-mask bits, and help text. Keys and colours are enums. |
| `crates/qmajik/src/host.rs` | 1 | Speaker output amplitude. |
| `crates/qmajik/src/itemall.rs` | 63 | Damage/status formulas, thresholds, ranges, and typed action lists. Trap variant and sparse property-group selectors are enums. |
| `crates/qmajik/src/itemcmd.rs` | 6 | Menu capacity, map/view bounds, and allocator block size. |
| `crates/qmajik/src/lib.rs` | 0 | No constants. |
| `crates/qmajik/src/main.rs` | 0 | No constants. |
| `crates/qmajik/src/mapall.rs` | 160 | Procedural-generation parameters, map dimensions, lookup/permutation tables, and immutable building dimensions. Directions and terrain/rubble identities are typed. |
| `crates/qmajik/src/menuall.rs` | 4 | Menu capacity, pagination, and text-width limits. Equipment traversal uses `EquipmentSlot`. |
| `crates/qmajik/src/model.rs` | 108 | Typed flag members, enum `ALL` arrays, and named members of deliberately open newtypes such as `TerrainKind`. These are associated semantic constants, not free numeric identities. |
| `crates/qmajik/src/navall.rs` | 81 | Movement/parley formulas, odds, distances, duration bands, text menus, and the mutable numeric disposition continuum. Guard and shopkeeper identities use `HumanVariant`. |
| `crates/qmajik/src/parley.rs` | 40 | Combat/economy formulas, allocation limits, messages, and an enum-keyed coin denomination table. Attack speed is an arithmetic tier used in later calculations, so it remains numeric. |
| `crates/qmajik/src/platform.rs` | 0 | Keyboard and sound identities are enums. |
| `crates/qmajik/src/poolmem.rs` | 12 | Allocator/health/combat limits, health text, and a typed dual-wield class table. |
| `crates/qmajik/src/rom_font.rs` | 2 | Glyph byte geometry and immutable ROM font data. |
| `crates/qmajik/src/rumors.rs` | 1 | Immutable decoded rumor text. |
| `crates/qmajik/src/runtime.rs` | 3 | Test-only renderer run limits and a column scale. |
| `crates/qmajik/src/runtime/dispatch.rs` | 6 | Handler table length, no-result/no-key sentinels, the enum's immutable `ALL` table, and out-of-range test boundaries. |
| `crates/qmajik/src/source_units.rs` | 1 | Immutable C-to-Rust source-unit mapping table. |
| `crates/qmajik/src/statall.rs` | 70 | Status effect formulas, durations, odds, field upkeep values, and typed vulnerable-species lists. Bless/curse marker IDs use `ActionId`. |
| `crates/qmajik/src/statview.rs` | 25 | Rumor/UI geometry, full-campaign starting inventory, menu text, and typed statistic/condition/class/item tables. Input base and reveal glyphs are enums. |
| `crates/qmajik/src/typeall.rs` | 24 | Bounds, effect formulas, distances, and reaction/order tables. Reaction identity and terrain glyphs are enums. |
| `crates/qmajik/src/worldsys.rs` | 66 | Item-generation/economy probabilities, quality formulas, pile counts, spellbook sizes, and typed material-reaction data. Item, gem, title, material, and glyph identities are enums. |
| `crates/recomp/src/bgiovr.rs` | 6 | Exact object-module names, gateway bytes, header size, and code-relative table offsets. Hexadecimal is retained for binary layout. |
| `crates/recomp/src/bootstrap.rs` | 0 | No constants. |
| `crates/recomp/src/census.rs` | 2 | Scan minimum and maximum anchor count. |
| `crates/recomp/src/compiler.rs` | 0 | No constants. |
| `crates/recomp/src/decompile.rs` | 1 | Bounded diagnostic byte limit. |
| `crates/recomp/src/executable.rs` | 1 | Exact DOS executable fixed-header byte size. |
| `crates/recomp/src/formulations.rs` | 0 | No constants. |
| `crates/recomp/src/independent.rs` | 2 | Open schema version and data-chunk byte size. |
| `crates/recomp/src/lib.rs` | 2 | Turbo C runtime signature and immutable OMF record-kind byte set. |
| `crates/recomp/src/library.rs` | 0 | No constants. |
| `crates/recomp/src/link.rs` | 0 | No constants. |
| `crates/recomp/src/main.rs` | 0 | No constants. |
| `crates/recomp/src/object.rs` | 0 | No constants. |
| `crates/recomp/src/omf_link.rs` | 0 | No constants. |
| `crates/recomp/src/rebuild.rs` | 0 | No constants. |
| `crates/recomp/src/source.rs` | 0 | No constants. |
| `crates/recomp/src/verify.rs` | 0 | No constants. |

## Generated-catalog rule

`catalogs.rs` and `catalog_symbols.rs` are generated. Semantic changes belong
in `tools/generate_native_catalogs.py`; hand-editing generated rows would be
lost on the next regeneration. The generator now emits enum variants for all
known action/effect/tag/handler identities and for glyph-valued catalog data.
Every selector used by the current catalogs now has an evidence-backed enum
name. The generator fails when a newly recovered effect, tag, handler,
enchantment, item/actor name, or flag bit lacks a semantic explanation rather
than silently emitting either a bare integer or an anonymous placeholder.

## Checksum boundary

These changes are in the native Rust representation and its generator. The
original DOS C reconstruction remains a separate build input. Its exact-byte
verification is still required after every refactor, alongside Rust tests and
the modern C/Rust frame-parity checks.
