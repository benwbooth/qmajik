# Function API ownership

Every recovered game function has one semantic declaration in a subsystem API
header.  `qapi.h` includes those headers for Clang and VS Code, and every
recovered C fragment includes `qapi.h`.  As a result, editor symbol navigation
sees one declaration and can associate it with the implementation in another
fragment.

The headers follow the nineteen exact Turbo C translation units:

| Header | Owned subsystem |
| --- | --- |
| `initapi.h` | game initialization |
| `mapapi.h` | map generation |
| `cellapi.h` | cells and spatial lists |
| `wrldapi.h` | world and item definitions |
| `actapi.h` | actors and actor behavior |
| `menuapi.h` | menus, inventory, and equipment |
| `cmdapi.h` | player commands |
| `itcapi.h` | item commands and invocation |
| `typeapi.h` | master type dispatch |
| `effapi.h` | status-effect records |
| `efxapi.h` | effect actions |
| `navapi.h` | navigation and interaction |
| `cmbtapi.h` | combat and collision |
| `itemapi.h` | item effects and hazards |
| `poolapi.h` | pool allocation and intrusive lists |
| `parlapi.h` | parley and exchange |
| `dspapi.h` | graphics and text display |
| `statapi.h` | character status display |
| `godapi.h` | deities, events, and time |

All physical header names fit DOS 8.3 because Turbo C 2.01 opens includes
through DOS.

## Turbo C call headers

The original translation units did not share modern prototypes.  Recovered
interfaces now use typed C89 prototypes wherever the source-level parameters
can express the exact 16-bit calling sequence.  This includes far pointers
that were previously written as separate offset and segment arguments, and
named context parameters that a callee does not inspect.

Turbo C therefore receives one compact generated call header for each of the
nineteen linked translation units (`gicall.h`, `mapcall.h`, and so on).  Each
umbrella source selects its header with `QMAJIK_TURBO_CALL_HEADER`; Clang and
VS Code continue to receive the semantic subsystem headers.  No function
prototype remains in a C fragment.

Interfaces whose original default promotions remain load-bearing use
`QMAJIK_CALL_PARAMS`, which expands to the full parameter list for Clang and
to an unspecified C89 parameter list for Turbo C.  The small set of proven
caller-specific return and promotion rules lives in
`TURBO_UNIT_PROTOTYPE_OVERRIDES` in `tools/generate_function_api.py`.
`function-api-abi.json` records the recovered declarations used to generate
the interface.  For example, `mark_square` names its unused level parameter,
and `add_text_list_entry` now receives a typed null far pointer from callers
that formerly wrote that pointer as two zero words.

One direct call remains intentionally irregular: the original `fightall`
call to `take_holder_of_record` pushes one far pointer although the `poolmem`
callee reads two.  Supplying the apparently missing list-head pointer changes
the executable, so the exact call is documented in `effhalf.c`, remains
unprototyped for Turbo C, and is the sole allowlisted exception in the arity
audit.

`attach_item_effect` and `apply_record_delta` have analysis-only return types
that reflect how callers consume their results.  Their Turbo C definitions
retain the original return form, preserving the emitted bytes.

## Regeneration and verification

Regenerate the API headers after adding or renaming functions:

```sh
python3 tools/generate_function_api.py --write
python3 tools/crlfize.py --all
```

Audit ownership and visibility with:

```sh
tools/audit_function_api.py
tools/audit_call_arity.py
```

The audit requires one API owner for every game function, rejects every
C-local function declaration, verifies all nineteen Turbo call-header
selectors, checks that every participating fragment includes `qapi.h`, and
enforces DOS 8.3 header names.  The arity audit parses every physical source
with Clang, rejects unexpected direct-call/definition disagreement, and keeps
the single exact-ABI exception visible.  Turbo C/TLINK exactness remains the
authoritative behavior gate.
