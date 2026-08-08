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

printf 'recovered and modern C semantic-access audit passed\n'
