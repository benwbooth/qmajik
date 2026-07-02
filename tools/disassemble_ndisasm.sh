#!/usr/bin/env bash
set -euo pipefail

exe="${1:-original/game/qmajik/MAJIK.EXE}"
out_dir="${2:-analysis/disasm/majik}"

python3 tools/mz_extract.py "$exe" --out-dir "$out_dir" >/dev/null

stem="$(basename "$exe")"
stem="${stem%.*}"
stem="$(printf '%s' "$stem" | tr '[:upper:]' '[:lower:]')"
load_image="$out_dir/raw/${stem}_load.bin"
out_file="$out_dir/raw/${stem}.ndisasm.asm"

if ! command -v ndisasm >/dev/null 2>&1; then
  echo "ndisasm is required. Enter the dev shell with: nix develop" >&2
  exit 127
fi

ndisasm -b 16 -a "$load_image" > "$out_file"
echo "$out_file"
