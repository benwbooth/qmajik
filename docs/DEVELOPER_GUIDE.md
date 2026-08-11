# Quik Majik source guide

This guide explains how the checksum-exact DOS reconstruction, modern C host,
and native Rust translation fit together. It is the map to the code; module,
type, field, function, and non-obvious algorithm documentation remains beside
the implementation where an editor and generated API documentation can show
it.

## The three maintained implementations

The repository intentionally preserves three related but different products:

| Product | Gameplay source | Platform boundary | Required property |
|---|---|---|---|
| 16-bit DOS | `recomp/source/*.c` | Turbo C library, BIOS, BGI, DOS files, PC speaker | `MAJIK.EXE` must remain byte-for-byte identical to the shipped game. |
| Modern C | the same `recomp/source/*.c` | `recomp/modern/`, SDL3, native filesystem and clock | Preserve the DOS decisions while replacing segmented storage and I/O. |
| Native Rust | `crates/qmajik/src/*.rs` | typed services plus wgpu/SDL2 host | Module-for-module semantic translation plus explicit full-campaign rules in `campaign.rs`. |

The C files are real translation units. Their boundaries and link order affect
the 16-bit object layout, relocation records, code generation, and final
executable bytes. Modern hosts therefore compile the same units instead of
combining them into one large file. Rust keeps the nineteen gameplay module
names so that a recovered C function has an obvious native counterpart.

## Where to start reading

For a vertical tour through one player turn, read these files in order:

1. `main.rs` accepts an optional resource-override directory and enters the
   native host. Normal runs use the original VGA resources embedded with
   `include_bytes!`.
2. `host.rs` owns the SDL event loop, fixed-2x UI plus map-only camera
   compositor, keyboard mapping, monotonic waiting, and audio callback.
3. `runtime.rs` composes persistent game state with the service traits and
   dispatches recovered action/effect identifiers to semantic Rust functions.
4. `gameinit.rs` loads resources, presents the title sequence, initializes a
   new game, and drives the main command/scheduler loop.
5. `commands.rs` decodes one BIOS-compatible command key and delegates the
   selected verb.
6. A command-specific module changes `GameState`; `cellrm.rs` and `display.rs`
   expose the result to the renderer.

The most useful shared files are:

| File | Purpose |
|---|---|
| `model.rs` | Typed identities and all persistent semantic records. |
| `campaign.rs` | Deliberate Rust-edition start, quest, capacity, and progression policy kept outside recovered DOS logic. |
| `savegame.rs` | Versioned binary full-world and visited-floor snapshots, immutable-catalog restoration, atomic single-slot writes, and XDG path policy. |
| `platform.rs` | Narrow host-independent input, message, randomness, and sound contracts. |
| `catalogs.rs` | Readable item, actor, action, string, and grant definitions recovered from the DOS data. |
| `backend.rs` | Indexed framebuffer, drawing primitives, resource decoding, and queued keyboard/pointer host events. |
| `host.rs` | SDL2 window/input/audio ownership, wgpu presentation requests, wheel/pinch input, and exact reverse mapping from window coordinates to transformed source-framebuffer mouse pixels. |
| `gpu.rs` | Small wgpu swapchain compositor that uploads a completed RGBA frame and copies the map, status, and message rectangles with nearest-neighbour sampling. |
| `source_units.rs` | Authoritative mapping of the nineteen C units to Rust modules. |
| `embedded_resources.rs` | Six immutable DOS graphics, terrain, logo, and rumor resources compiled into the native executable. |
| `rumors.rs` | All 135 tavern rumors decoded from `RUMORS.H` into readable static Rust data. |

## Gameplay module map

| Module | Responsibility |
|---|---|
| `gameinit` | Startup, difficulty/save selection, new-game construction, and the main loop. |
| `mapall` | Dungeon generation, rooms, corridors, terrain, map messages, and display origin. |
| `cellrm` | Per-cell actor/item/field ownership and safe movement between cells. |
| `worldsys` | Item manufacture, stock, treasure, doors, item naming, and generated properties. |
| `actorsys` | Actor manufacture, class scaling, AI, followers, death, XP, and advancement. |
| `menuall` | Keyed menus and inventory/equipment traversal. |
| `commands` | Top-level player command selection, casting, help, options, and quitting. |
| `itemcmd` | Eating, drinking, reading, invoking, throwing, targeting, and item selection. |
| `typeall` | Directions, lines, action-definition interpretation, reactions, and targeted actions. |
| `statall` | Persistent conditions, hunger, poison, fear, healing, and effect lifecycle. |
| `effacts` | Teleportation, followers, level drain, polymorph, detection, and area effects. |
| `navall` | Walking, running, searching, doors, jumping, kicking, bashing, and disarming. |
| `fightall` | Hit resolution, damage, armour/shields, missiles, elemental reactions, and death. |
| `itemall` | Traps, fields, item-triggered handlers, restraints, light, and status effects. |
| `poolmem` | Native typed arenas replacing DOS record pools and far-pointer free lists. |
| `parley` | Conversation, temperament, appraisal, trade, gifts, shops, and recruitment. |
| `display` | Original graphics algorithms, VGA resources, title art, cursor, and speaker sequences. |
| `statview` | Status panels, hero construction, naming, rumors, equipment display, and victory check. |
| `deitysys` | Calendar, deities, favour, prayer, sacrifice, moons, and timed world changes. |

## The semantic data model

### Typed identities instead of host pointers

DOS used 16-bit near pointers and 16:16 far pointers into several allocated
record pools. A native pointer is neither the same size nor a stable serialized
identity. Rust therefore stores `Id<T>`: a non-zero typed arena slot. `Id<Item>`
cannot be accidentally passed where `Id<Actor>` is required, but it remains
cheap to copy. `Arena<T>` owns each record and detects stale or wrong identities
during development.

Optional links use `Option<Id<T>>`. Intrusive `next` and `previous` fields are
kept when their ordering is part of gameplay, but no native code computes a
member address or casts a byte offset into another type. This is the 16-to-64
bit pointer conversion strategy: preserve relationships, not pointer bit
patterns.

### Records and ownership

- `GameState` is the world aggregate: catalogs, arenas, map, hero/focus IDs,
  scheduler records, display state, calendar, and deity state.
- `Actor` owns statistics, equipment, inventory, effects, position, AI state,
  target/leader links, and its scheduled action.
- `Item` represents both ordinary objects and several definition-driven map
  fixtures. Chained items retain the original compound-object ordering.
- `EffectRecord` is the common payload for enchantments, timed conditions,
  status modifiers, item properties, and action parameters.
- `EventRecord` is one scheduler entry. It names a semantic callback enum and
  links to the actor, item, or effect involved.
- `MapState` owns terrain plus separate cell heads for floor objects, actors,
  and fields. A cell may therefore contain several logical layers.

The arenas are the owners. Cross-record fields are identities, not borrowed
references, because game operations routinely mutate several pools and may
unlink or destroy records while traversing a chain.

### Base and working values

Actor attributes, pace, hit points, mana, armour, and similar quantities have
different persistence rules. `base_stats` and `pace` are the durable values;
`working_stats` and `working_pace` include active effects. Code that applies or
expires an effect must update the working value without silently changing the
base value. Level-up is different: it deliberately changes both base and
working attributes.

### Catalogs are definitions, not memory images

`catalogs.rs` is generated, but its output is normal typed Rust. Each row names
the recovered concept and initializes semantic fields. It is not a byte-for-byte
image of a DOS data segment. The checked-in player-reference generator consumes
these same catalogs, which keeps source, tables, and manual synchronized.

Immutable definitions use `&'static str` and `&'static [T]`, so the generated
source reads as literal data and startup does not allocate thousands of tiny
vectors and strings. Item classes, species, actions, properties, and routing
tables are all borrowed static definitions. `ItemCatalog::name_slots` remains
`Vec<String>` because naming commands really mutate it, while
`TypeCatalog::positioned_effect_origin` and `GameState::chosen_rubble_glyph`
are explicit runtime scratch/override values. The fixture definitions are not
duplicated merely to hold the current rubble glyph.

The generated module begins with a schema guide. `ActionId`, `EffectKindId`,
`EffectTagId`, `ItemEnchantment`, `ItemProperty`, and `DefinitionHandler` are
enums because each names one member of a closed recovered set. Property recipes
and actor grants are embedded directly rather than selected by opaque table
numbers or masks. Class thresholds, species, temperament descriptions, and
equipment routes are key/value definitions, so their meaning does not depend on
declaration order. Glyphs and true numeric magnitudes retain inline
interpretations. `tools/generate_native_catalogs.py` is the source of those
explanations, so regeneration cannot silently discard them.

Catalog effect identities use `CatalogEffect::Kind(key)` for a direct record
kind and `CatalogEffect::Action(key)` for an action-definition reference. The
source catalog therefore never exposes the DOS convention that packed an action ID
into the low fifteen bits of a kind word with the high bit set. Packing occurs
only when immutable catalog data is materialized as a live `EffectRecord`.

The live record's `tag` word has two meanings. Most effects store a trigger,
stacking, or lookup family, represented by
`CatalogRecordTag::Family(EffectTagId::...)`. Item adjective and suffix records
instead store an action key so item naming can fetch that action's text; those
rows use `CatalogRecordTag::ActionName(ActionId::...)`. Zero is the explicit
`CatalogRecordTag::None`. This distinction removes the misleading collection of
numeric anonymous tag aliases that previously represented item-name keys.

## Constants, enums, flags, and numeric types

The source follows these rules:

- A closed set with mutually exclusive values is an enum, such as `Direction`,
  `SoundEffect`, `EventCallback`, or `ActionApplicability`.
- A combinable bit field stays a small newtype with named bit constants, such
  as `ActorStateFlags` and `ActorModes`. A C-style enum would falsely suggest
  that only one bit can be present.
- Immutable slices and compound lookup tables stay `const` or `static`; an enum
  can name a table identity but cannot replace the table's stored rows.
- A numeric value with a domain meaning uses a semantic alias such as
  `HitPoints`, `Experience`, `EffectKind`, `EffectTag`, `StoredMoves`, or
  `ItemQuantity`. These aliases document interchange boundaries while retaining
  the recovered arithmetic.
- Hexadecimal is reserved for masks, packed color/keyboard values, and other
  bit-level representations. Counts, thresholds, offsets expressed as logical
  indexes, and ordinary quantities use decimal.
- Non-trivial literals belong to a named constant near the algorithm that uses
  them. Constants shared by genuine consumers live in a shared module; a local
  implementation detail remains local.

The exhaustive per-file review and the reason each remaining category is not
an enum are recorded in [RUST_CONSTANT_AUDIT.md](RUST_CONSTANT_AUDIT.md).

The DOS C build follows C89. It can use `enum` and `typedef`, but not C99 fixed
width types from `<stdint.h>`. Its semantic typedefs therefore live in shared
headers and are chosen so Turbo C retains the original widths. The Rust model
uses explicit `u8`, `u16`, `u32`, and `i16` storage where wrapping width is part
of recovered behavior.

## Service boundaries

Gameplay modules do not call SDL, sleep, poll the keyboard, or write files
directly. Each declares the smallest service trait needed by its recovered
functions. `Runtime` implements those traits by delegating to the backend and
other gameplay modules.

This makes three important checks possible:

1. unit tests provide deterministic random numbers, keys, and message capture;
2. the modern C and Rust games can execute identical scripted command streams;
3. the host can wait on SDL events and audio deadlines without a DOS-style busy
   loop changing gameplay scheduling.

The apparent duplication among service traits is deliberate interface
segregation. It records the actual dependency boundary of each old translation
unit and keeps a combat helper from gaining arbitrary access to the window or
filesystem.

### Native save boundary

The DOS build still has no save format. Native Rust serializes semantic state,
not addresses or framebuffer pixels. A `.qms` file starts with the eight-byte
`QMAJIKSV` signature and a little-endian format version, followed by a
fixed-width Serde/bincode payload limited to 64 MiB. This makes corrupt,
foreign, trailing, and unsupported-version data fail validation before it can
replace the live world. `savegame.rs` captures `GameState`, including the
active map and every inactive `DungeonLevelState`, both entry-unit state
owners, every mutable translated-unit state, allocator/free
lists, the deterministic random-generator state, assigned catalog names, and
positioned-effect scratch coordinates. `serde` support for `Rc<RefCell<_>>`
lets pool handles serialize their contents; after deserialization the runtime
explicitly reconnects every translated unit to one canonical allocator handle.

Immutable catalogs are skipped by `GameState` serialization. Loading first
validates the format version, reconstructs catalogs from the embedded native
definitions, restores their two mutable components, and only then replaces the
live world. An in-turn load returns a distinct scheduler outcome so the main
loop restarts at the loaded clock instead of dispatching stale actors or
advancing the discarded turn. `tools/test_native_rust_runtime.sh` exercises
save/load both in one process and from the title menu in a fresh process.
Inactive floors retain their map cells and intrusive actor, object, effect,
and event roots in the same typed arenas. Stair travel swaps those roots after
detaching the party, then shifts parked scheduler deadlines by the time spent
away so off-level creatures and hazards remain frozen rather than taking
invisible turns. Version-two binary saves decode through their historical
world layout and migrate in memory to version three with an initially empty
inactive-floor cache.

## World generation and floor lifetime

The complete player-facing algorithm, including layout probabilities, carving
shapes, connectivity repair, depth modifiers, stocking, and persistence, is in
[How a dungeon floor is generated](PLAYER_GUIDE.md#how-a-dungeon-floor-is-generated).
The implementation is split by recovered ownership rather than hidden behind a
monolithic native generator:

```text
gameinit::initialize_level_at_fixture
  -> restore_parked_dungeon_level, when this depth was visited
  -> MapGameServices::generate_level_map, on the first visit only
       -> mapall::generate_level_map
            -> settlement, corridor-web, or varied-layout carving
            -> worldsys::populate_generated_items
            -> actorsys::populate_level_actors
            -> mapall::spawn_level_supplies
            -> mapall::spawn_campaign_sapphire
  -> replant_party on the required staircase
  -> rebuild sight and presentation state
```

`mapall.rs` owns grid construction and deliberately preserves the generator's
temporary terrain vocabulary. `WALLED` is uncarved material, `PLAIN` is newly
carved floor, `OCCUPIED` marks connected floor (and shares the finalized
`FLOOR` value), and `WALL` is an explicit wall or pillar marker. Closing passes
normalize these states before gameplay. Object manufacture and placement stay
in `worldsys.rs`; creature creation and difficulty population rules stay in
`actorsys.rs`. This division keeps catalog lookup, intrusive-list ownership,
and arena allocation on their ordinary semantic paths during generation.

The random API is intentionally one-based: `random_below(n)` returns `1..=n`.
Never simplify a recovered comparison as if it returned `0..n`; for example,
`random_below(20) < 3` is a two-in-twenty result. Draw order is also observable
state. Apparently unused recovered rolls remain when removing one would change
every later room, object, or creature selected from the same RNG stream.

There is no per-depth seed. `GameState::dungeon_levels` is therefore the
authority for a visited floor, not a regeneration recipe. Stair travel detaches
the party, parks the complete active floor, and swaps in the destination's
roots. An inactive floor retains typed arena identities; its actor and event
deadlines are shifted on restoration so elapsed global time does not grant it
hidden turns. Save format version three serializes the active floor, all parked
floors, and RNG state together.

## Rendering and timing

Gameplay renders into an indexed logical framebuffer using the original
16-color palette and recovered BGI/VGA algorithms. Every dungeon cell occupies
one permanent location in a 100-by-50 world atlas; panning never shifts or
repaints those pixels when the camera crosses a cell boundary. Text, status,
and message pixels always use a fixed 2x presentation scale. Window growth adds
map area, while trackpad pinch continuously magnifies only the dungeon between
1x and 4x. Zoom recomputes the crop around the cursor's world-atlas pixel, and
a narrow stateless magnetic band makes the preferred 2x scale easy to recover
without trapping continued gestures at that scale.

Because the atlas covers the complete floor while the recovered DOS framebuffer
covers only its cropped viewport, a sight update may change an off-camera
`ScreenCell::glyph` without drawing that atlas location. Whenever pan, zoom, or
resize changes the semantic crop, the native compositor repaints the new crop
from those remembered glyphs before presenting it. The hover outline only
decorates already synchronized pixels; moving the pointer cannot become the
first operation that reveals a stale atlas cell.

The native status strip also owns a 100-by-50 indexed minimap below the
recovered statistics. It is rebuilt once per completed semantic sight/movement
update, not once per cell callback, and draws only remembered `ScreenCell`
terrain plus the hero and current camera crop. Host pointer coordinates for
that fixed strip map directly back to one dungeon square. A primary click
recenters the camera, while holding and moving retains the offset from the
grabbed cyan camera edge so dragging does not snap to its center. Neither path
bypasses visibility, movement, or A* rules.

The translated border hook remains in the call graph but is a native no-op on
title, modal, and gameplay pages. That single policy prevents decorative white
lines from resembling walls or flashing between differently composed screens.

Camera input updates only three small wgpu blit rectangles and reuses the
resident texture. The map uses one uniform scale on both axes; once the finite
world prevents a crop from growing further, unused window space is cleared to
black rather than stretching the image. Actual gameplay drawing tracks a
bounding damage rectangle, palette-expands only those pixels, and performs a
strided partial texture upload. A cursor blink or one changed glyph therefore
does not reconvert the complete atlas. Map, status, and message regions are
drawn atomically in one cleared swapchain pass with nearest-neighbour sampling.
Mailbox presentation is preferred when supported, with synchronized FIFO as
the portable fallback.

This compositor is intentionally a presentation boundary rather than a game
renderer: recovered 2D drawing remains authoritative on the CPU. A future 3D
perspective renderer can consume semantic map/actor/item state and replace the
map blit without moving input, audio, timing, menus, or dungeon rules into the
graphics backend.

The main loop waits in four-millisecond host slices while idle. Cursor blinking
advances from monotonic elapsed time without sleeping inside the input loop,
so camera events are never held behind DOS-era blink pacing. PC-speaker patterns are
semantic tone/noise sequences; the SDL callback produces samples continuously
without asking the gameplay thread to busy-wait.

## Documentation conventions

- Every public module, type, field, enum variant, constant, function, and trait
  method must have Rustdoc. The crate enables the `missing_docs` lint so this is
  checked, not aspirational.
- A translated function documents its purpose and retains `C:` plus
  `@c-function` provenance. The tag is consumed by the C/Rust coverage gate.
- Comments explain recovered intent, representation invariants, exact quirks,
  and non-obvious control flow. They do not narrate a clear assignment or loop.
- A surprising behavior that is required for parity is labelled as recovered;
  tests should pin it when practical.
- Generated catalog rows may be numerous, but their fields and surrounding
  groups are documented once and their instances remain readable typed data.

Generate local API documentation with warnings promoted to errors:

```sh
nix develop path:. -c cargo rustdoc -p qmajik --lib -- -D missing_docs
```

## Regenerating the illustrated player references

The reference generator reads the semantic catalogs and decodes the original
`VGAPIC` and `VGATERR` assets. It emits lossless SVG symbols and Markdown tables:

```sh
nix develop path:. -c cargo run -p qmajik --example generate_player_reference
```

The manual PDF is a presentation of those Markdown sources, not a second rules
database:

```sh
uv run --with reportlab --with svglib --with pypdf --with pdfplumber \
  tools/build_player_manual_pdf.py
```

## Acceptance gates

Changes to translated logic are not complete at “it compiles.” Run the gates
appropriate to the affected layer:

```sh
cargo test --workspace
cargo clippy --workspace --all-targets -- -D warnings
nix develop path:.#modern64-c -c tools/verify_modern_shim.sh
tools/check_native_rust_port.py --require-complete
tools/test_native_rust_runtime.sh
nix develop path:. -c tools/verify_exact.sh
```

`tools/test_native_rust_frame_parity.sh` is retained as a historical
translation diagnostic. It is expected to diverge after new-game setup because
the Rust edition intentionally changes starting depth and level, generation
balance, stairs, quest placement, and the ending. Use the
`all-oracles-rust-port-complete` tag when exact post-start C/Rust frames are the
property under test.

The last gate rebuilds the nineteen Turbo C units, links them in the recovered
order, and compares the produced DOS executable to the shipped `MAJIK.EXE`.
Exact equality is the non-negotiable guard against documentation or portability
work accidentally disturbing the original build.
