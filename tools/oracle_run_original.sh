#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work_dir="$repo_root/analysis/oracle/run"
conf="$repo_root/analysis/oracle/dosbox-qmajik.conf"

rm -rf "$work_dir"
mkdir -p "$work_dir/eXoDOS"
cp -a "$repo_root/original/game/qmajik" "$work_dir/eXoDOS/qmajik"

cat > "$conf" <<EOF
[sdl]
fullscreen=false
windowresolution=1280x960
output=opengl

[dosbox]
machine=svga_s3
memsize=64

[render]
aspect=true

[cpu]
core=auto
cputype=auto
cpu_cycles=3000

[autoexec]
mount c "$work_dir/eXoDOS"
c:
cd qmajik
majik
exit
EOF

if [[ "${1:-}" == "--dry-run" ]]; then
  echo "$conf"
  exit 0
fi

if ! command -v dosbox >/dev/null 2>&1; then
  echo "dosbox is required. Enter the dev shell with: nix develop" >&2
  exit 127
fi

dosbox --noprimaryconf --nolocalconf --conf "$conf"
