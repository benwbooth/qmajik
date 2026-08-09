#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
source_root="$repo_root/recomp/source"
log_root=$(mktemp -d /tmp/qmajik-source-syntax.XXXXXX)
trap 'rm -rf "$log_root"' EXIT

checked=0
failed=0

while IFS= read -r -d '' source_file; do
    checked=$((checked + 1))
    log_file="$log_root/$(basename "$source_file").log"
    # Recovered printf-family formats live in static game-data objects rather
    # than literals; keep the exact call forms while checking their C syntax.
    if ! clang -Qunused-arguments -x c -fsyntax-only -ferror-limit=0 \
        -std=c89 -Wno-unknown-pragmas \
        -Wno-format-security \
        -Wno-int-conversion -Wno-incompatible-library-redeclaration \
        -Dfar= -Dnear= -Dhuge= -Dinterrupt= -Dpascal= -Dcdecl= \
        -DQMAJIK_MODERN=1 -DQMAJIK_MODERN64=1 \
        -include "$repo_root/recomp/modern/qmajik_dos_abi.h" \
        -I"$source_root" \
        -I"$repo_root/recomp/modern" \
        -I"$repo_root/recomp/candidates" \
        -I"$repo_root/recomp/toolchains/tc201/TC/INCLUDE" \
        "$source_file" >"$log_file" 2>&1; then
        failed=$((failed + 1))
        printf 'FAIL %s\n' "${source_file#"$repo_root/"}"
        rg -m1 'error:' "$log_file" || true
    fi
done < <(find "$source_root" -maxdepth 1 -type f \
    \( -name '*.c' -o -name '*.C' \) -print0 | sort -z)

if ((failed != 0)); then
    printf 'source syntax: %d/%d failed\n' "$failed" "$checked" >&2
    exit 1
fi

printf 'source syntax: all %d files passed\n' "$checked"
