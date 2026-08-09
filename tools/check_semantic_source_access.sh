#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
source_roots=(
    "$repo_root/recomp/source"
    "$repo_root/recomp/modern"
)

forbidden_names='QMAJIK_(BYTE|WORD|DWORD)_AT|QMAJIK_GAME_DATA_(BASE|ADDRESS)|serialized_bytes_[0-9]'
if rg -n --glob '*.[ch]' "$forbidden_names" "${source_roots[@]}"; then
    echo 'recovered C still contains a raw data-address accessor' >&2
    exit 1
fi

byte_view='\(\s*(unsigned\s+)?char\s+((far|near)\s+)?\*\s*\)\s*&'
if rg -n --pcre2 --glob '*.[ch]' "$byte_view" "${source_roots[@]}"; then
    echo 'recovered C still casts a semantic object to a byte view' >&2
    exit 1
fi

cast_offset='\(\s*[^()\n;]+\*\s*\)\s*[^;\n]*(\+|-)\s*(0x[0-9A-Fa-f]+|[0-9]+|[A-Z][A-Z0-9_]*(OFFSET|ADDRESS))'
if rg -n --pcre2 --glob '*.[ch]' "$cast_offset" "${source_roots[@]}"; then
    echo 'recovered C still performs pointer-cast offset arithmetic' >&2
    exit 1
fi

address_offset='(?<!&)&(?!&)\s*[A-Za-z_][A-Za-z0-9_.]*(\s*\[[^]]+\])?\s*(\+|-)\s*(0x[0-9A-Fa-f]+|[0-9]+|[A-Z][A-Z0-9_]*(OFFSET|ADDRESS))'
if rg -n --pcre2 --glob '*.[ch]' "$address_offset" "${source_roots[@]}"; then
    echo 'recovered C still reaches data through an address plus a byte offset' >&2
    exit 1
fi

indexed_storage_member='\.(bytes|words|raw|serialized_[A-Za-z0-9_]*)\s*\[\s*(0x[0-9A-Fa-f]+|[0-9]+)\s*\]'
if rg -n --pcre2 --glob '*.[ch]' "$indexed_storage_member" "${source_roots[@]}"; then
    echo 'recovered C still indexes a semantic record through raw storage' >&2
    exit 1
fi

if rg -n --glob '*.[ch]' 'definition_parameters|serialized_bytes_' \
        "$repo_root/recomp/source"; then
    echo 'recovered C still exposes a record as anonymous byte fields' >&2
    exit 1
fi

if rg -n --glob '*.[ch]' '^#define [a-z][a-z0-9_]*([[:space:](]|$)' \
        "$repo_root/recomp/source"; then
    echo 'recovered C still hides semantic names behind local aliases' >&2
    exit 1
fi

printf 'recovered and modern C semantic-access audit passed\n'
