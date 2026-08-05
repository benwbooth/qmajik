# Function API ownership

Every recovered game function has one analysis-visible declaration in a
subsystem API header.  `qapi.h` includes those headers for Clang and VS Code,
and every recovered C fragment includes `qapi.h`.  As a result, editor symbol
navigation sees one declaration and can associate it with the implementation
in another fragment.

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

## Why Turbo declarations still appear in C fragments

The original translation units did not share modern prototypes.  Some calls
intentionally pass a far pointer as two 16-bit words, pass ignored arguments,
or rely on default argument promotion.  Making those calls see an ANSI
prototype changes Turbo C's generated instructions and breaks executable
identity.

Those historical declarations are therefore retained behind
`#ifndef __clang__`.  Turbo C sees the recovered ABI exactly as before; Clang
and VS Code do not see those declarations and instead use the canonical API
headers.  `function-api-abi.json` records which canonical declarations must
remain C89-unprototyped for the same reason.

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
```

The audit requires one API owner for every game function, rejects any
Clang-visible C-local function declaration, verifies every participating
fragment includes `qapi.h`, and enforces DOS 8.3 header names.  Turbo C/TLINK
exactness remains the authoritative behavior gate.
