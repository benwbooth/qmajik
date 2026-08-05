Shared definition ownership
===========================

The recovered source is assembled from C include-fragments into nineteen
Turbo C translation units.  A fragment is not automatically an independent
owner: standalone fallback declarations may exist under a selector, but the
authoritative build must expose one record definition, one external storage
owner, and one shared constant definition.

Canonical owners
----------------

| Domain | Owner |
|---|---|
| Actors, statistics, bestiary templates | `source/actors.h` |
| Items, kinds, and variants | `source/items.h`, `source/itemgen.h` |
| Intrusive links, effects, holders, pool records | `source/records.h` |
| Map and display cells | `source/maptypes.h` |
| Shared DGROUP game state | `source/gstate.h` |
| Events | `source/events.h` |
| Display records and globals | `source/display.h` |
| Menus and menu globals | `source/menus.h` |
| Status display data | `source/statusui.h` |
| Deities | `source/deities.h` |
| Pool allocator globals | `source/poolmem.h` |
| Shared numeric domains and bit masks | `source/qconst.h` |

Source fragments use these definitions directly.  Alternate signed or raw
views use casts or the accessors in `records.h`; they do not redeclare a
prefix structure.  In particular, C fragments may not reproduce the
intrusive `next`/`previous` header or any full or partial actor, item, effect,
map-cell, or game-state layout.

`gstate.h` also owns `game_initialization_data`, `gameinit_data_prefix`, and
the sole `QMAJIK_GAME_DATA_ADDRESS(offset)` definition.  Every fragment uses
that accessor directly.  The former
`QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT` branches and their standalone
fallback globals have been removed.

Intentional same-size types
---------------------------

Equal size is not sufficient evidence that two records are the same domain.
The audit permits five reviewed groups whose members have different roles:

- A one-far-pointer serialized slot or reference wrapper:
  `cell_list_data_layout`, `interaction_record`, `object_slot`,
  `counted_record`, `record_slot`, and `reference_source_slot`.
- `name_entry` and `id_kind`: a name entry and a table identifier entry.
- `viewport_type` and `sequence_kind`: a graphics viewport and a five-word
  sequence descriptor.
- `timed_event`, `ai_result`, and `filter_result`: independent pointer-plus-
  status return records.
- `handslot_route`, `direction_link`, and `reaction_requirement`: independent
  two-word route, direction, and requirement pairs.

These types do not share storage, field meaning, or an interface.  Any new
equal-layout group fails the audit until its ownership is proved or its
semantic distinction is documented here.

Globals and fragment selectors
------------------------------

Every unconditional external storage name has one physical owner.  Other
fragments include its owning header and use `extern`.  A few fallback data
definitions remain inside mutually exclusive preprocessor branches so an
include-fragment can still be parsed alone; they are not compiled alongside
the authoritative owner.

Repeated macros are limited to include guards and fragment selectors such as
`QMAJIK_PART`, `QMAJIK_SEGMENT`, `QMAJIK_OMIT_*`, and generated-data type
guards.  They select code and data ownership; they are not duplicated numeric
constants.  Shared numeric constants have one domain-header definition.

Verification
------------

Run the source ownership audit with:

```
tools/audit_shared_definitions.py
```

It rejects opaque address-derived filenames, duplicate structure tags,
partial canonical layouts in C fragments, unreviewed equal-layout structures,
cross-file shared constant macros, and duplicate unconditional external
storage names.  It requires one `gstate.h` owner for the shared game-data
accessor and rejects the legacy conditional layout flag.  It also rejects
hexadecimal literals in human-authored C statements: bit masks must have
names, while address notation belongs in comments and generated serialized
payloads retain their documented exemption.

Then run the independent C89 parser and authoritative compiler/linker gates:

```
tools/verify_source_syntax.sh
nix develop path:. -c tools/verify_exact.sh \
  gameinit mapall cellrm worldsys actorsys menuall commands itemcmd \
  typeall statall effacts navall fightall itemall poolmem parley \
  display statview deitysys
```

The full TLINK step is the compiled external-symbol uniqueness check: two
active public storage owners cannot link.  `verify_exact.sh` additionally
requires the rebuilt executable to remain byte-identical to the original.
