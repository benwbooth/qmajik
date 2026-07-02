#!/usr/bin/env bash
set -euo pipefail

exe="${1:-original/game/qmajik/MAJIK.EXE}"
out_dir="${2:-analysis/disasm/majik}"

if ! command -v rabin2 >/dev/null 2>&1 || ! command -v r2 >/dev/null 2>&1; then
  echo "rabin2 and r2 are required. Enter the dev shell with: nix develop" >&2
  exit 127
fi

mkdir -p "$out_dir/meta" "$out_dir/r2"

rabin2 -I "$exe" > "$out_dir/meta/rabin-info.txt" 2> "$out_dir/meta/rabin-info.stderr"
rabin2 -H "$exe" > "$out_dir/meta/rabin-header.txt" 2> "$out_dir/meta/rabin-header.stderr"
rabin2 -S "$exe" > "$out_dir/meta/rabin-sections.txt" 2> "$out_dir/meta/rabin-sections.stderr"
rabin2 -R "$exe" > "$out_dir/meta/rabin-relocs.txt" 2> "$out_dir/meta/rabin-relocs.stderr"

r2_common=(
  -q
  -e asm.bits=16
  -e bin.cache=true
  -e bin.relocs.apply=true
  -e scr.color=false
)

r2 "${r2_common[@]}" \
  -c 's entry0' \
  -c 'pd 128' \
  -c q \
  "$exe" > "$out_dir/r2/entry.asm" 2> "$out_dir/r2/entry.stderr"

r2 "${r2_common[@]}" -A \
  -c 'aflt' \
  -c q \
  "$exe" > "$out_dir/r2/functions.tsv" 2> "$out_dir/r2/functions.stderr"

r2 "${r2_common[@]}" -A \
  -c 'aflj' \
  -c q \
  "$exe" > "$out_dir/r2/functions.json" 2> "$out_dir/r2/functions-json.stderr"

echo "$out_dir"
