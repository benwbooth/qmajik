Verified offset catalog from the lockstep shims
===============================================

Extracted from crates/dos/src/shims/*.rs and crates/port/src — every
named offset/address constant with its doc-comment meaning. These names
were verified by running the shims in lockstep against the real binary,
so they are the strongest evidence available for the rename campaign.
Address conventions: 0x4_0AD2-style values are flat load-image offsets
(MAJIK+n); small values are struct field offsets.

## 1. Generic pool record header

- +0x00 RECORD_NEXT / SPARE_NEXT — next pointer first, "which is why walking the list is a plain dereference"; far pointer.
- +0x04 RECORD_PREVIOUS / SPARE_PREVIOUS — the backward link.
- +0x08 RECORD_KIND — the record's kind word. (On creatures/holders this same offset is HOLDER_EFFECTS/HOLDER_LIST/CREATURE_CONTENTS — where the holder's own list hangs; eligibility bit STATUS_ELIGIBLE 0x8000.)
- +0x0A RECORD_HANDLER — handler number, index into the handler table at 0x4_E121.
- +0x0C RECORD_FLAGS / EVENT_KIND — "a word of flags callers set as they attach a record"; the event pump dispatches on it.
- +0x0E RECORD_TAG — "a second identifier, searched by its own function".
- +0x10 RECORD_STRENGTH / RECORD_QUALITIES / ITEM_FLAGS — the field prepare_record fills; QUALITY_UNSEEN 0x10.
- +0x12 RECORD_MAGNITUDE / RECORD_GLYPH — magnitude word; also read as the record's glyph and as the kind indexing the name slots.
- +0x13 RECORD_CLASS / ITEM_CLASS / OBJECT_TABLE — which class/descriptor table.
- +0x14 RECORD_CONTENTS / ITEM_EFFECTS / BLOCKER_OWNER — "where a record keeps the list hanging beneath it"; for a blocker, the thing it stands on.
- +0x2D RECORD_STATE — "a byte of state bits, three of which are mutually exclusive"; STATE_BITS modes 1/2/4 -> bits 0b001/0b010/0b100.
- FLAG_FREE 0x80 — record marked free. SKIPPED_IN_SCAN 1; NEVER_ENTERED 0x80.
- PREPARED_FIELDS: prepare_record writes arg2->+0x08, arg3->+0x10, arg4->+0x12, arg5->+0x0E, arg6->+0x0A, then clears both links.
- SPARE_BYTES 0x14 — a plain pool record is twenty bytes, all ten words cleared.

## 2. Record pools, free lists, reclaim sweeps

- 0x5_13B0 POOL_SEGMENT — the pool's own segment base (exhaustion messages inside: +0x1DE POOL_EXHAUSTED, +0x1E9 CREATURE_POOL_EXHAUSTED, +0x1F2 STATS_POOL_EXHAUSTED, +0x1FB OWNER_POOL_EXHAUSTED).
- 0x5_13CE FREE_COUNT; 0x5_13D0 RECORDS_EVER_MADE; 0x5_1564 OWNER_RECORDS_EVER_MADE; 0x5_1568 CREATURE_RECORDS_EVER_MADE.
- 0x5_156E SPARE_RECORDS; 0x5_1572 SPARE_OWNERS; 0x5_1578 FREE_LIST (a second, separate free list); 0x5_1580 SPARE_CREATURES.
- 0x5_1588 SPARE_RECORD_COUNT; 0x5_158A SPARE_OWNER_COUNT; 0x5_158C SPARE_CREATURE_COUNT.
- 0x4_06A1 HOLDERS — "the list whose records may point at one being reclaimed" (same address as EVENT_QUEUE).
- The three reclaim sweeps (same hundred instructions, five numbers changed): free 0x5_1578->0x5_156E counts 0x5_13CE/0x5_1588 held_by +0x0E; creatures 0x5_1584->0x5_1580 counts 0x5_1566/0x5_158C held_by +0x16; owners 0x5_157C->0x5_1572 counts 0x5_1562/0x5_158A held_by +0x12.
- SIMPLE_RELEASE: flag +0x0C, onto 0x5_1578, count 0x5_13CE. OWNER_RELEASE: flag +0x10, onto 0x5_157C, count 0x5_1562, nested sub-list at +0x14 cleared once released.
- 0x3_37FB TAKE_RECORD — "the allocator every record comes from"; 0x3_3F57 FREE_RECORD. Refill block 0x3_37F0 (segment 3B8F): +0xA43 refill, +0x7EB second, +0x917 third, +0x0B6F RECLAIM_EVERYTHING, +0x342 LIST_ALLOCATOR, +0x00D1 MAKE_SHELL, +0x0424 MAKE_SLOTS.
- 0x1_BBC0+0x1433 TAKE_BYTES; 0x0_74E0+0x61E give-up.

## 3. Creature (actor) record — forty-nine bytes (CREATURE_BYTES 0x31)

- +0x08 CREATURE_CONTENTS — the creature's effect list.
- +0x10 CREATURE_QUARRY — far pointer to what it has fixed on; empty = has not noticed anything yet.
- +0x14 CREATURE_STATS / HOLDER_KIND / CREATURE_KIND — far pointer to its twenty-eight-byte stats/kind block.
- +0x18 pack — the carried-inventory chain (objsel.c/actionq.c read it) [src].
- +0x1C HOLDER_SLOTS — far pointer to sixteen slot pointers (equipment; SLOT_COUNT 16, 4 bytes each), null where empty.
- +0x24 STORED_MOVES — "the turn credit a banked creature accumulates instead of acting".
- +0x26 CREATURE_VARIANT — which variant template it was made from.
- +0x27 CREATURE_KIND_INDEX — its creature-kind index (never touched by the pool's clear).
- +0x28 CREATURE_LEVEL / CREATURE_SENSE — level; "whose half-plus-ten is its hearing radius".
- +0x29 CREATURE_ARMOUR; +0x2A CREATURE_SHIELD (never cleared on reuse; jump.c reads it as a weight class, thresholds 20/50/100/175/250).
- +0x2B CREATURE_ROW / RECORD_ROW; +0x2C CREATURE_COLUMN / RECORD_COLUMN — the square it stands on, bytes.
- +0x2D CREATURE_FLAGS / RECORD_STATE — bits: 0x01 MODE_HUNTING (awake and hunting), 0x02 ASLEEP / MOVES_BANKED, 0x08 SEES_THROUGH_WALLS, 0x10 FLAG_CONFUSED, 0x20 CAN_BE_SEEN / FLAG_HIDDEN, 0x40 SEES_THE_UNSEEABLE, 0x80 NO_LONGER_THERE.
- +0x2E CREATURE_GLYPH / CREATURE_CONCEALED_GLYPH.
- +0x2F CREATURE_RANK / TEMPERAMENT — the chase ladder switches on it (TIMID 0, FICKLE 2, EMBOLDENED_UNDER 3, PROVOKED_PAST 5, WARY 6, ALWAYS_HUNTS [7,8,4,5]).
- +0x30 CREATURE_MODES2 — second flags byte: 0x01 NEVER_NOTICES, 0x10 FLYING (flight.c sets/clears it; the noise code reads it as steps-make-no-sound), 0x80 CANNOT_SEE.
- Pool clear on reuse: words [0x02,0x00,0x06,0x04,0x0A,0x08,0x24,0x0E,0x0C,0x12,0x10,0x1A,0x18,0x1E,0x1C,0x22,0x20], bytes [0x26,0x28,0x29,0x2E,0x2B,0x2C,0x2D,0x2F,0x30]; the stats pointer at 0x14/0x16 survives, 0x27/0x2A never touched.

## 4. Creature stats / kind block — twenty-eight bytes at creature+0x14 (STATS_BYTES 0x1C)

- +0x00..+0x05 KIND_STAT_COPY — the six working stats copied down from +0x06..+0x0B.
- +0x06 KIND_STAT_BASE / KIND_STATS — the six base stats, in order: strength(+0x06, code 0x406), dexterity(+0x07, 0x41e), constitution(+0x08, 0x461), intelligence(+0x09, 0x41b), wisdom(+0x0a, 0x460), charisma(+0x0b, 0x462) — proven by status.c's stat-name table [src].
- +0x0C KIND_STAT_SEVENTH; +0x0D KIND_STAT_EIGHTH; +0x1B KIND_STAT_NINTH.
- +0x0E KIND_HITS / MEASURED_MAXIMUM — hit points (maximum of the pair).
- +0x10 KIND_HITS_MOST / MEASURED_CURRENT — the second of the hit-point pair (the panel's hits line).
- +0x12 KIND_MORALE; +0x13 KIND_MORALE_MOST / KIND_MANA (the panel's "Mana" line).
- +0x14 KIND_EXPERIENCE.
- +0x18 KIND_PACE_NOW; +0x19 KIND_PACE; +0x1A KIND_STEALTH; +0x1B KIND_ARMOUR_BASE (the panel's armour line).
- Effect kinds modifying traits: EFFECT_PACE 0x418, EFFECT_STEALTH 0x410, EFFECT_ARMOUR 0x40A.

## 5. Creature factory: bestiary, templates, grants

- 0x4_5D50 BESTIARY_BLOCK — the creature factory's data block (segment 4DE5).
- +0x3144 KIND_POINTERS — twelve-byte entries, one per creature kind, each opening with a far pointer to the kind's variant templates; stride 0x0C; templates are fifty bytes (TEMPLATE_STRIDE 0x32).
- GRANT_TABLES [0x3252,0x32B2,0x3312,0x3372,0x33D2,0x3432,0x3492,0x34F2] — eight tables, sixteen six-byte entries each, one table per flag word of a template.
- Template fields: +0x04 TPL_NUMBERS, +0x08 TPL_HIT_COUNT, +0x0A TPL_HIT_FACES, +0x0C TPL_HIT_BASE, +0x0E TPL_EXPERIENCE, +0x12 TPL_GLYPH, +0x13 TPL_ARMOUR, +0x14 TPL_SHIELD, +0x15 TPL_LEVEL, +0x16 TPL_PACE, +0x17..+0x1F TPL_STAT_FIRST..NINTH (odd order: 17,19,1B,18,1A,1C,1D,1E,1F), +0x20 TPL_STEALTH_BASE, +0x21 TPL_MODES, +0x22 TPL_GRANTS, +0x2E TPL_TRAITS, +0x30 TPL_FLAGS.
- TRAIT_LEVELLED 1 (scales stats with level), TRAIT_EQUIPPED 4 (grants equipment); FLAG_EXTRAS_MASK 0xC00 shift 10 (extra copies spawning together); FLAG_RANK_MASK 0xF000 shift 12.
- 0x4_0690 PLAYER_LEVEL (same word as DUNGEON_LEVEL). 0x4_0A36 MARKED_LEVEL — set by the map builder; caps stocking at twenty instead of thirty.

## 6. Item record fields

- +0x08 ITEM_LEVEL — the clamped level the factory fills.
- +0x0A ITEM_QUALITY (0 = plain default); +0x0B ITEM_APPEARANCE — read by actionp.c/itemhit.c as bulk/size (pickup limit, damage scale, breakage) [src]; +0x0C ITEM_GRADE — copied from the descriptor.
- +0x0D ITEM_ROW / THING_ROW; +0x0E ITEM_COLUMN / THING_COLUMN — the square it lies on.
- +0x0F ITEM_VARIANT — variant within the kind's thirty-three-byte table.
- +0x10 ITEM_FLAGS — bits: 0x10 ITEM_IN_PILE, 8 ITEM_FLAG_EIGHT, 0x100 ITEM_BLESSED, 0x200 ITEM_CURSED.
- +0x12 ITEM_KIND — kind within the class table (eleven bytes each); +0x13 ITEM_CLASS — which class table.
- +0x14 ITEM_EFFECTS — where its effects chain hangs.
- DOOR_CLASS 9, DOOR_KIND 4.

## 7. Item descriptor / definition tables

- 0x4_4C67 CLASS_TABLES / OBJECT_TABLES — table of per-class tables, four bytes an entry; 0x4187 into the factory's data segment.
- Kind entry = 11 bytes: +0x05 KIND_VARIANTS (far ptr to the kind's variant table), +0x09 KIND_RANK_FLAGS.
- Variant descriptor = 33 bytes: +0x04 DESCRIPTOR_ARMOUR_COUNT, +0x06 DESCRIPTOR_ARMOUR_FACES, +0x08 DESCRIPTOR_ARMOUR_BASE (dice), +0x12 ENTRY_RANK, +0x13 DESCRIPTOR_GRADE, +0x14 DESCRIPTOR_APPEARANCE, +0x15 DESCRIPTOR_ENCHANTMENTS (far ptr, or null), +0x19 DESCRIPTOR_PROPERTIES (far ptr; zero word ends them), +0x1D DESCRIPTOR_CATEGORIES (0x400 MAY_BE_BLESSED, 0x8000 ANCHORS_A_PILE), +0x1F DESCRIPTOR_FLAGS (0x200 HAS_ARMOUR_DICE, 0x800 HAS_QUANTITY_DICE, 0x400 WITHHOLDS_FLAG_EIGHT, 0x4000 LISTED_WHEN_CONTAINED, 0x8000 EFFECTS_STOP_HERE).
- 0x4_0AE0 FACTORY_DATA — the item factory's data segment. +0x0A ENCHANTMENTS_START — sixteen-byte entries: +0x00 magnitude, +0x08 count, +0x0A faces, +0x0C base. +0x676 PROPERTIES_START (image 0x4_1156) — ten-byte entries: +0x00 kind word (top bit 0x8000 = magnitude is the item's level, low bits name a master-table variant), +0x02 PROPERTY_INTO_HANDLER, +0x04 PROPERTY_INTO_TAG, +0x06 PROPERTY_MAGNITUDE / DESCRIPTOR_RANK, +0x08 PROPERTY_CHAIN.
- 0x4_8E94 KIND_TABLES — one twelve-byte descriptor per creature kind: +0x00 entries ptr, +0x04 count; entries 0x32 bytes with rank at +0x15.
- 0x4_5D50 SHORT_DESCRIPTORS — five bytes each, rank last.
- 0x4_CA50 RING_VARIANTS / EXPIRY_VARIANTS — master variant table indexed by a record's kind word, 33 bytes: +0x04 RING_GLYPH, +0x09 EXPIRY_FLAGS, +0x0B MASTER_STRENGTH, +0x0D VARIANT_HANDLER, +0x0F RING_ON_LYING, +0x11 RING_ON_CREATURE, +0x13 RING_ALWAYS, +0x17 EXPIRY_CLEAR_MASK, +0x1B EXPIRY_GONE_TEXT. Flags: 0x4000 CLEARS_2D, 0x8000 CLEARS_30, 0x200 REDRAWS_CREATURES, 0x400 EXTRA_HERO_WORK.
- 0x4_4BAC GROUND_GLYPHS — one eleven-byte entry per kind.
- 0x4_4D1A KIND_NAME_SLOTS (48BE:423A) — forty-byte name blocks for kinds 9..0x28, indexed by the kind at record+0x12.
- 0x4_A140 CAPTION_BLOCK / NAMES_BLOCK: +0x72 SLOT_CAPTIONS, +0xB2 NAMES_TABLE (player-given names, 64 bytes an entry), +0xDF2 NAME_TEMPLATES, +0xEC2 NAMES_OTHER, +0xEC4 NAMES_USED, +0x13D9 NAME_DEFAULT, +0x13DB NAME_SEPARATOR, +0x1898 CONTAINED_CAPTION.
- Effect template = three words: +0x00 TEMPLATE_KIND, +0x02 TEMPLATE_HANDLER, +0x04 TEMPLATE_TAG; top bit of the kind word (0x8000) means the low fifteen bits index the master variant table.
- 0x4_9314 COLLECTED — the collected list, six bytes a slot (reference + mark word at +0x04), MOST_COLLECTED 20.

## 8. Effects, handlers, events

- 0x4_E121 HANDLERS — the handler table (54B5:16D1), four bytes a slot, indexed by record+0x0A.
- Factory-attached kinds/tags: EFFECT_ARMOUR/TAG_ARMOUR 0x40A, EFFECT_ENCHANTMENT 4, EFFECT_QUANTITY 0xA, EFFECT_POWER 0x9B, EFFECT_TO_HIT 0x99 with TAG_TO_HIT 0x408, EFFECT_DAMAGE 0x9A with TAG_DAMAGE 0x409, KIND_INVERSION_MARK 0x80.
- GUARD_KIND 0x55 / GUARD_TAG 0x413 (magnitudes 0xFA common, 0xDB rare); HERO_EFFECT 0x49 (timed hero effect); NUMBERED_EFFECT 0x1C; LIGHT_KIND 0x25; KIND_CONCEALS/SEE_THROUGH 0x55; KIND_MUFFLING 0x98; LEAVING_TAG 0x3EE (counterpart of the 0x3F0 an arrival runs).
- Event queue: head 0x4_06A1, kind word at record+0x0C; 0x4_068E GAME_CLOCK; 0x4_0690 CURRENT_LEVEL sets the periods. Callees: 0x0_6979 NEW_EVENT, 0x0_6923 ENQUEUE_EVENT, 0x0_68AE SCHEDULE_EVENT, 0x0_7AB3 INIT_EFFECT, 0x0_7321 ANY_EFFECT_HANDLES, 0x0_6BB4 EXTRA_HERO_HELPER, 0x1_287B REMEMBER_NAME.

## 9. Owner / position (grid entry) records

- OWNER_BYTES 0x18 — an owner record is twenty-four bytes, every one cleared.
- Grid entry = eight bytes per position: +0x00 ENTRY_OWNER_LIST / CELL_FLOOR (indexes 0x4_0ACA), +0x02 ENTRY_CREATURE / ENTRY_RESERVED / CELL_CREATURE (indexes 0x4_0ACE; the word that reserves a position), +0x04 ENTRY_LIST / CELL_BLOCKER / SQUARE_ROOM (indexes 0x4_0AD2; mapgen reads it as the square's room slot), +0x06 ENTRY_STATE / ENTRY_KIND / CELL_TERRAIN — the position's kind word.
- List tables (four bytes = one far pointer per slot): 0x4_0ACA OWNER_LISTS / FLOOR_TABLE (0x12C slots), 0x4_0ACE CREATURE_LISTS / CREATURE_TABLE (0x41 slots), 0x4_0AD2 RECORD_LISTS / BLOCKER_TABLE / ROOM_SLOTS (0x3E8 slots; probed 1..0x3E7, attach gives up one below — "its last two slots are unreachable by design").
- 0x4_0A12 NO_MORE_ATTACH_SLOTS — "noMa", the table-full message. 0x4_0AC0+0x24 NOT_THE_OCCUPANT — "lmmx", square's creature slot does not hold the creature being lifted.

## 10. Map / grid geometry and terrain

- 0x4_0678 GRID_POINTER — the grid base pointer; GRID_BYTES 0x9C40 = 100 rows x 50 eight-byte entries, ROW_STRIDE 400.
- Rows 100, columns 50; LAST_MAP_ROW 0x63, LAST_MAP_COLUMN 0x31; playable MAP_WIDTH 98, MAP_HEIGHT 48 (one-based, zero rejected).
- 0x4_06AB SCREEN_POINTER / TERRAIN_TABLE — the character/terrain grid the game draws into: two bytes a cell (glyph + attribute), row stride 100 (0x64), total 0x2710; SEEN_BIT 2, CHANGED_BIT 1 in the second byte.
- Square kinds: 2 KIND_MARKED/OCCUPIED, 3 KIND_DOORWAY/WALLED/UNCARVED, 6 KIND_PLAIN, 8 KIND_WALL/CARVED; OPEN_KINDS/KINDS_BLOCKING_PLACEMENT [3,8].
- Sight terrain words: OPEN_TERRAIN 3, DOORWAY_TERRAIN 8, SOLID_TERRAIN 2, OPEN_FLOOR 2 (only terrain a thing may be dropped on), STOPS_SIGHT / KIND_BLOCKS_PLACEMENT 0x45C, SEE_THROUGH 0x55.
- Direction tables: 0x4_0580 COLUMN_STEPS, 0x4_0594 ROW_STEPS (one word per direction), 0x4_09F0 CORRIDOR_DIRECTIONS.
- Sight shape bits: DIAGONAL 1, VERTICAL 2, HORIZONTAL 4, MOSTLY_VERTICAL 8, MOSTLY_HORIZONTAL 0x10; SIGHT_LIMIT 12, CENTRE_ROWS 12, CENTRE_COLUMNS 8, SCROLL_STEP 3.
- View: 0x4_0684 VIEW_TOP, 0x4_0686 VIEW_LEFT (the corner of the map the view shows), 0x4_057C VIEW_WIDTH, 0x4_057E VIEW_HEIGHT, 0x4_0699 SHOWN_TOP, 0x4_069B SHOWN_LEFT (last-drawn corner), 0x4_B006 VIEW_BUFFER (forty bytes a row, two a square), VIEW_ROWS 0x18, OFF_MAP 0x20, 0x4_05DC MAP_SHOWING (zero until the dungeon view is on screen).
- Placement search: FIRST_REACH 2, WIDER_BY 2, REACH_CAP 0x41, TRIES_PER_REACH 0x20; 0x4_5D50+0x41E2 GIVING_UP_TEXT ("fnc1", a leftover debug marker).

## 11. Game-state block at DS 4057 / flat 0x4_0570

- 0x4_0570 block base (message/glyph strings inside: +0x17F CANNOT_HEAR_YOUR_FEET, +0x198 FOOTSTEPS_AWOKE, +0x1B9 THE_WORD, +0x1BE SEES_YOU, +0x465 NO_LONGER "you are no longer as "; +0x60 GLYPH_OFFSET — the one-character string a glyph is drawn through, same byte the key echo parks its character in).
- 0x4_057A CHOSEN_GLYPH_WORD / CHOSEN_RUBBLE — the chosen glyph as a word (FIRST_INDEXED 0xF2, INDEXED_KINDS 3).
- 0x4_057C VIEW_WIDTH; 0x4_057E VIEW_HEIGHT.
- 0x4_0580 COLUMN_STEPS; 0x4_0594 ROW_STEPS.
- 0x4_05DC MAP_SHOWING.
- 0x4_0670 RUN_IMAGE / WIPE_TILE (far ptr); 0x4_0674 REGION_BUFFER; 0x4_0678 GRID_POINTER; 0x4_0680 WIPE_IMAGE.
- 0x4_0684 VIEW_TOP; 0x4_0686 VIEW_LEFT.
- 0x4_068E GAME_CLOCK / GAME_TIME — the game clock a delay counts from (the turn counter).
- 0x4_0690 DUNGEON_LEVEL / CURRENT_LEVEL / PLAYER_LEVEL — "DunLev %d" on the panel.
- 0x4_0699 SHOWN_TOP; 0x4_069B SHOWN_LEFT.
- 0x4_06A1 EVENT_QUEUE / HOLDERS.
- 0x4_06A9 MESSAGE_LINE — which message line is next.
- 0x4_06AB SCREEN_POINTER / TERRAIN_TABLE.
- 0x4_06A5 ACTING_CREATURE — far pointer to the creature whose turn is being taken (DGROUP+0x135; distinct from the hero pointer) [src itemall].
- 0x4_06AF CREATURES_ALIVE — walked as the head of the creature chain in applydef/effapply/combatfx [src], so it is a list head, not a count.
- 0x4_06B3 HERO / PLAYER — the hero, "a pointer the game keeps in one place" (far pointer; low word 0x4_06B3, high 0x4_06B5).
- 0x4_09F0 MORE_PROMPT_BLOCK (+0x97 MORE_PROMPT; same address as CORRIDOR_DIRECTIONS).
- 0x4_0A04 LAST_WIDTH — how wide the last printed line came out.
- 0x4_00ED PEN_ACROSS, 0x4_00EF PEN_DOWN, HOLD_PEN [0x4_012A, 0x4_0126] — pen position between text pieces (graphics-state words as flat addresses).

## 12. Presentation / display state

Setup block at 0x5_1940 (mov ax, 0x59A4 at MAJIK+0x36264):
- 0x5_194C LINE_LIMIT (chars per text line); 0x5_194E PANEL_GAP (CGA path); 0x5_1956 SCROLL_EARLY; 0x5_195C MACHINE_PACE / EFFECT_TICK (machine-speed class from timer calibration); 0x5_195E LAYER_COLOURS (three colour words, CGA); 0x5_1964 KIND_REMAP — the glyph table's per-kind remap (256 bytes).
- 0x5_1A68/6A/6C/6E VIEW_LEFT/TOP/RIGHT/BOTTOM — the box the map view is drawn in.
- 0x5_1A70 LOADED_PICTURE; 0x5_1A74 NAME_PREFIX (tile-set name buffer, 59A4:0134).
- 0x5_1A79 LAYER_TABLE — three layers per kind, ten bytes each (per layer: +0x02 width, +0x04 height, +0x06 bits); SHAPE_KINDS 0x46.
- Strings: 0x5_2351 NAME_FORMAT "%s", 0x5_2674 NAME_SUFFIX "pic", 0x5_2678 UNAVAILABLE, 0x5_2688 NO_MEMORY "no memory - see p. 37 of Guide."; setup strings at GAME_DATA+0x9AF.."" (driver path "..", error formats, "A" width sample, cga/cgah/ega/vga tile names, "terr" suffix).

Presentation context at 0x5_22Bx:
- 0x5_22B1 VIDEO_CLASS — 0 CGA mono, 1 EGA/VGA, 2 CGA colour; read elsewhere as DETAIL (draw layers past the first), BORDER_STYLE, DOUBLED_STYLE (style 2 doubles width), VIEW_STYLE (style 2 skips building a view).
- 0x5_22B3 TILE_IMAGES — six far pointers to tile images from the tile file.
- 0x5_22C7 BOX_IMAGE (BOX_GLYPH 0xDB); 0x5_22CB STEP_ACROSS (square's pixel step across); 0x5_22CD REGION_SQUARES; 0x5_22D3 MESSAGE_X; 0x5_22D5 CHAR_WIDTH (measured from "A", widened by one); 0x5_22D9 RING_COLOUR; 0x5_22DB INNER_COLOUR; 0x5_22DD TEXT_COLOUR / MESSAGE_COLOUR / OUTER_COLOUR; 0x5_22E1 SECOND_COLOUR; 0x5_22E3 STEP_DOWN; 0x5_22E9 CHAR_HEIGHT; 0x5_22EB RUN_LIMIT; 0x5_22ED THIRD_COLOUR.
- 0x5_26A0 FORMATS_BLOCK — panel formats: +0x16C ROYAL_CITY, +0x177 CITY_SEWERS, +0x183 DUNGEON_FORMAT, +0x18D HITS_FORMAT, +0x194 EXPERIENCE_FORMAT, +0x19C LEVEL_FORMAT, +0x1A3 ARMOUR_FORMAT, +0x1A9 MANA_FORMAT, +0x1B1 TIME_FORMAT.
- CREATURE_LINES [0x3_8883, 0x3_8924, 0x3_89CC, 0x3_8A6E, 0x3_8B28] — the five creature panel lines in refresh order (hits, experience, level, armour, mana).
- 0x4_F0F0 SCRATCH_TEXT_BLOCK (+6 SCRATCH_TEXT / shared scratch string buffer).
- 0x4_4BC2 DEFERRED_GLYPH / CHOSEN_GLYPH; RUBBLE_GLYPHS [0xFA,0xF2,0xF3,0xF4,0xF5]; CONFUSED_FACES 0x3A / CONFUSED_BASE 0x40; WALL_CHAR 0xDB.
- Message area: FULL_AT_LINE 5 / EARLY_AT_LINE 4; WRAP_BYTES 0x5A; SPACEBAR 0x20 dismisses the more-prompt.

## 13. BGI driver internals (offsets in the driver's data block; code at 0x2450, segment 0A55)

- +0x6F INSTALL_MODE; +0x70 CHAINED_DRIVER (device driver every vector chains through); +0x74 MODE_DESCRIPTOR; +0x78 DRIVER_BUFFER; +0x7C DISPLAY_KIND (non-zero = text device); +0x7D SCREEN_RIGHT, +0x7F SCREEN_BOTTOM; +0x81 DEVICE_HORIZONTAL_SCALE; +0x83 CLIP_STATE; +0x84/+0x86 VIEWPORT_LEFT/TOP; +0x88..+0x8E CLIP_LEFT/TOP/RIGHT/BOTTOM; +0x92 CLIPPING_OFF (VIEWPORT_UNCLIPPED 0x8000 asks for it); +0x90 FILL_SETTING; +0x95 HORIZONTAL_SCALE; +0x97 POLYGON_VERTICAL_SCALE; +0x99 STROKED_FONT; +0x9A DRAW_COLOUR; +0x9E/9F/A1 LINE_STYLE/THICKNESS/PATTERN; +0x300/302 CURRENT_POSITION_X/Y; +0x4AE.. polygon state; +0x1150.. aspect and shape state; +0x1380.. text settings; +0x1470 TEXT_SIZE_TABLE (clamped to size 10); +0x1560.. stroked-font state.
- Driver-file header: DRIVER_MAGIC 0x6B70 "pk" at +0x80, font FONT_MAGIC 0x4B50. Errors: 0xFFFC NOT_A_DRIVER, 0xFFEE WRONG_VERSION, 0xFFF5 NO_SLOT/BAD_STYLE, 0xFFF3 INVALID_FONT, 0xFFF4 READ_FAILED, 0xFFFD CANNOT_OPEN, 0xFFFE NOT_DETECTED.

## 14. Turbo C BGI front-end state (GRAPHC) — offsets within PROGRAM_DATA = image 0x3_FE30 (DS 0x47F3)

- +0x7B PROGRAM_BLOCK_SEGMENT; +0x87 HEAP_BOTTOM; +0x8B BREAK_LEVEL; +0x8F HEAP_CEILING.
- +0x98 ALREADY_SET_UP (mark 0xA5); +0x9A FONT_NAME; +0xA3 DRIVER_NAME; +0xB0 FONT_PATH.
- +0x101 GRAPHICS_BUFFER_SIZE; +0x103 FONT_COUNT; +0x105 FONT_ENTRIES (15 bytes each); +0x134 MODE_NAME.
- +0x231 SAVED_DRIVER_IMAGE / DISPATCH; +0x235 DETECTED_DRIVER_IMAGE; +0x239 DRIVER_STATE_STORAGE (19 bytes); +0x24C DRIVER_WORKSPACE.
- +0x291 GRAPH_ACTIVE; +0x292 ACTIVE_DRIVER / LIMITS_POINTER (+2 max X, +4 max Y, +14 X aspect); +0x296 CURRENT_DRIVER; +0x298 CURRENT_MODE; +0x29A ACTIVE_DRIVER_IMAGE; +0x29E DRIVER_ALLOCATION; +0x2A4 GRAPHICS_BUFFER.
- +0x2A8/2AA X/Y_ASPECT; +0x2AC MAXIMUM_MODE; +0x2AE GRAPHICS_ERROR ("a word the runtime hands back to whoever asks next, then forgets").
- +0x2B0 ACTIVE_FONT; +0x2B4 FONT_POINTER; +0x2B8 CURRENT_COLOUR; +0x2BA CURRENT_BACKGROUND_COLOUR; +0x2BD/2BF CURRENT_X/CURRENT_Y; +0x2C1 REGISTRY_MODE / PALETTE_ENABLED (STATE_READY 3); +0x2C5 LOADED_FONT.
- +0x2C7..+0x2CD VIEWPORT_LEFT/TOP/RIGHT/BOTTOM (ORIGIN_X/Y drawing offset) and +0x2CF WINDOW_FLAG.
- +0x2D1/2D3/2D5 line style/pattern/thickness; +0x2D7/2D9 fill pattern/colour; +0x2DB USER_PATTERN (8 bytes; USER_STYLE 0x0C); +0x2E3 CURRENT_PALETTE (length byte + 16 entries; LEAVE_ALONE 0xFF); +0x2F4 CURRENT_TEXT_SETTINGS; +0x2FA/2FC TEXT_SETTING_FIRST/SECOND.
- +0x2FE DRIVER_COUNT; +0x300 DRIVER_ENTRIES (26 bytes each: name 8, +9 file name, +0xD loaded address, +18 detect, +22 allocation).
- +0x405 ERROR_NUMBER_BUFFER; +0x40B GRAPHICS_FILE_HANDLE; +0x40D GRAPH_ERROR_MESSAGE; +0x471 DEFAULT_FILL_PATTERN; +0x479 PUBLIC_MODE_NAME; +0x4E3 DEFAULT_DRIVER_IMAGE; +0x687 NOT_IN_GRAPHICS_MODE; +0x6AE GRAPHICS_NOT_INITIALIZED.
- +0x6F6 INTERNAL_DRIVER; +0x6F7 GRAPH_MODE; +0x6F8 GRAPH_DRIVER / ADAPTER_KIND (3 intermediate, 4 default, 5 monochrome, 9 best); +0x6F9 MAXIMUM_MODE; +0x6FB WORKSPACE_POINTER (flood fill workspace); +0x6FF SAVED_MODE; +0x700 SAVED_EQUIPMENT (0xFF = nothing saved).

## 15. Turbo C runtime data

- 0x3_FE30 PROGRAM_DATA (DS 0x47F3 at load); 0x3_FEA1 ENVIRONMENT (stride 4); 0x3_FEB3 ELAPSED_BASE.
- 0x4_C590 BLOCK_ARENA (+0 next, +4 left; 0x1000 bytes asked at a time).
- 0x5_3070 HEAP_DATA (DS 0x5B17): +0x0E first block, +0x12 top block, +0x16 first free. Heap block: +0 length (lowest bit = in use), +4 behind, +0xC next free, header 8 bytes.
- 0x5_3080 BREAK_DATA (+0x0A HEAP_KILOBYTE_STEPS).
- 0x5_3310 HANDLE_FLAGS_SEGMENT (+0x0E per-handle flag words; BINARY_MODE 0x8000, SEEN_CTRL_Z 0x0200).
- 0x5_33E0 TEXT_WINDOW (left/top/right/bottom bytes); 0x5_33F1 DRIVER_SAVED_BP; 0x5_33FC MIDNIGHT_SEEN.
- 0x5_3400 RANDOM_SEED (LCG multiplier 0x015A_4E35, increment 1); 0x3_EFF6 srand entry.
- 0x5_3410 MONTH_STARTS (leap-year cumulative days).
- 0x3_EC80 DELAY_LOOPS — delay's calibrated loops-per-millisecond in the first word of its own code segment (46D8:0000); DELAY_MS_PER_TICK 0x37.

## 16. BIOS / hardware

- 0x410 EQUIPMENT byte; 0x46C BDA_TICK_COUNT; 0xC_0039 ROM_SIGNATURE; 0xB_8000 colour-text probe cell.
- Speaker: timer channel 2 port 0x42, command 0x43, square wave 0xB6, clock 0x0012_34DD, port B 0x61, gate bits 0b11.
- Keyboard: bioskey read 0 / peek 1; extended-key base 0x100; BDA ring 0x1E/0x3E; arrows 0x147..0x151; escape not echoed.

## 17. Function entry points (image offsets; names from the shims)

Blocks: 0x0_0000 LIBRARY/GRAPHICS (0810), 0x0_41D0 MAIN/DICE/KEY (0C2D), 0x0_74E0 GIVE_UP (0F5E), 0x0_AF50 POSITION (1305), 0x0_D010 FACTORY/MAKER (1511), 0x0_F480 DECIDE/GRANT/OUTFIT (1758), 0x1_BBC0 STRING (23CC), 0x1_DE80 VISITOR, 0x2_1B30 MAKE_RECORD (29C3), 0x2450 DRIVER_CODE (0A55), 0x3_37F0 POOL/REFILL (3B8F), 0x3_6250 display setup, 0x3_DF80 FORMATTER (jump tables — true split entry only), 0x4_5D50 BESTIARY.
- Game logic: 0x0_4747 phase turn loop, 0x0_5E06 player turn (input pump), 0x1_C04E target picker, 0x0_55F9 creature turn.
- Map/sight/view: 0x0_5071 CREATURE_IN_VIEW, 0x0_52F8 CAN_SEE, 0x0_56B0/0x0_56DD CLAMP_COLUMN/ROW, 0x0_59E6 REDRAW_VIEW, 0x0_5BB1 WITHIN_VIEW, 0x0_5C03 SQUARE_WITHIN_VIEW, 0x0_9854 IN_BOUNDS, 0x0_B27C LINK_INTO_SQUARE, 0x0_B0EE ATTACH_TO_SQUARE, 0x0_AF54 REMOVE_FROM_SQUARE, 0x0_B980 MARK_SQUARE, 0x0_B9B3 DRAW_SQUARE, 0x0_BA4E SET_POSITION_KIND, 0x0_C382 CLEAR_POSITION_RECORDS, 0x0_C5B3 CELL_NEAR_STEP, 0x0_CABA SQUARE_TAKES, 0x0_CC06 BLOCKS_SIGHT, 0x0_CD9D PLACE_ON_MAP, 0x0_DEFF GLYPH_AT, 0x0_AF50+0x0528 STAND_ONTO_SQUARE, +0x1592 RELEASE_BLOCKER, +0x14FF TAKE_DOWN_CREATURE, +0x019E ATTACH.
- Records/effects: 0x0_6818 FIND_BY_KIND, 0x0_66F1 LINK_EFFECT, 0x0_68AE/0x0_6923/0x0_6979 SCHEDULE/ENQUEUE/NEW_EVENT, 0x0_7321 ANY_EFFECT_HANDLES, 0x0_73F3/0x0_74BE RUN_TAG_ITEMS/HOLDER, 0x0_7A53 ROLL_DIE, 0x0_7AB3 INIT_EFFECT, 0x0_5923 ROLL_DICE_POOL, 0x2_1C29 MAKE_RECORD, 0x2_1CFB INSERT_RECORD_AFTER, 0x2_3760 NOTICING_ROLL, 0x2_DF97 PACE_AFTER_EFFECTS, 0x2_DFF6 TOTAL_EFFECTS, 0x3_3709 SET_STATE, 0x3_37FB TAKE_RECORD, 0x3_3F57 FREE_RECORD, 0x3_4F95 STEALTH, 0x0_E7C6 MANUFACTURE_ITEM, 0x0_E2AB COUNT_TABLE_ENTRIES; factory block 0x0_D010: +0x117A attach_item_effect, +0x121D count_entries_within_rank, +0x1249 count_paired_entries, +0x129B count_table_entries, +0x12D3 count_groups_within_rank, +0x134D position_of_group, +0x1E0B append_record, +0x000D place_entrance, +0x17B6 maker, +0x172C drop_hoard, +0x05C1 clear_bytes.
- Display/text: 0x0_11C6 MOVE_PEN, 0x0_16BC DRAW_IMAGE/PUT_REGION, 0x0_17AB PLACE_TEXT, 0x0_19B0 DRAW_RECTANGLE, 0x0_20D0 DRAW_STRING_AT, 0x0_217D DRAW_STRING/MEASURE_STRING, 0x0_21EC PUT_PIXEL, 0x0_220C CAPTURE_IMAGE, 0x0_757E SCROLL_MESSAGES, 0x0_774E ICON_RUN, 0x0_77EB SHOW_MESSAGE, 0x1_D058/0x1_D08A/0x1_D0CA COPY_TO/APPEND_TO/MEASURE_STRING, 0x3_6F9C DRAW_ONE_GLYPH, 0x3_70A5 DRAW_AT, 0x3_719D DRAW_BORDER, 0x3_85C1 DRAW_GLYPH_LAYERS, 0x3_874A REFRESH_PANEL, 0x3_8799 PANEL_PLACE, 0x3_EB56/0x3_EB6F FREE/GET_GRAPHICS_MEMORY, 0x3_F00E RANDOM, 0x3_F4E3 FORMAT_INTO_STRING, 0x4_52E4 AWAIT_KEY, 0x0_72E4 READ_KEY.
- main: 0x0_41D0+0x026B MAIN_RESUME (MAJIK+0x0443B), +0x0546 OUT_OF_MEMORY (MAJIK+0x04716); allocator 0x3_C390+0x022D.
- crates/dos/src/shims/table.rs PORTED array (line ~127) maps every ported function name to its image offset — the best single source for function naming.

## 18. Rules / generation magic numbers

Creature stocking: STOCK_BASE 8, STOCK_MOST 0x1E (0x14 on a marked level), KINDS_ROLLED 0x16, refused kinds 1 and 0x11, WAKE_ROLL_FACES 0x14 / WAKES_UNDER 0xB (followers 7), BANDS_PAST 0x1E, BAND_MOST 0xA. Levels/pace/morale: LEVEL_MOST 0x1E, LEVEL_PER_PLAYER 3, EXPERIENCE_PER_LEVEL 0xFA, PACE_BAND_COPIED 0x14 / MIDDLE 0x32 / HIGH 0x46, MORALE_BASE 4 + d4. Item spawning: ITEM_SPAWNS_PER_LEVEL 8 + base 10 cap 0x28, class split rises at 5/0xF/0x1E/0x32 depth bands, RARE_OVER 0x4B, item level d8 + level*3/5 - 4, PILE_FACES 4, factory level clamp 1..0x1E, GRADE_PER_QUALITY 10. mapgen: blasts d5+4, sparks d9 (5 = no direction), veins d18 direction / length d10+10, door split DEEP 0x28 / SHALLOW 6, noticing WAKE_FACES 0x28 / CLOSE_ENOUGH_TO_HEAR 0x64 / CHASE d20 from 5. Display pacing: PACE_STEPS [(0x14,0x14),(0x10,0x11),(0xC,5),(7,3),(3,2)], DELAY_SPINS 0xC350.
