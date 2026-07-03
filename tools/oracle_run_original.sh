#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
work_dir="$repo_root/analysis/oracle/run"
conf="$repo_root/analysis/oracle/dosbox-qmajik.conf"
capture_dir="$repo_root/analysis/oracle/capture"
dry_run=0
x11_capture=0
capture_delay=18

usage() {
  cat <<EOF
usage: tools/oracle_run_original.sh [options]

Options:
  --dry-run                Write the DOSBox config and print its path.
  --capture-dir DIR        Save DOSBox screenshots/audio/video under DIR.
                           Defaults to analysis/oracle/capture.
  --capture-delay SECONDS  Wait this long before automated screenshots.
                           Defaults to 18, after the game reaches graphics mode
                           on the pinned 3000-cycle oracle run.
  --x11-capture            Launch DOSBox, send screenshot hotkeys with xdotool,
                           then terminate the run. Requires DISPLAY and xdotool.
  -h, --help               Show this help.
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --dry-run)
      dry_run=1
      shift
      ;;
    --capture-dir)
      capture_dir="${2:?--capture-dir requires a directory}"
      shift 2
      ;;
    --capture-delay)
      capture_delay="${2:?--capture-delay requires seconds}"
      shift 2
      ;;
    --x11-capture)
      x11_capture=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

capture_dir="$(realpath -m "$capture_dir")"

rm -rf "$work_dir"
mkdir -p "$work_dir/eXoDOS" "$capture_dir" "$(dirname "$conf")"
cp -a "$repo_root/original/game/qmajik" "$work_dir/eXoDOS/qmajik"

cat > "$conf" <<EOF
[sdl]
fullscreen=false
windowresolution=1280x960
output=opengl
mapperfile=

[dosbox]
machine=svga_s3
memsize=64

[render]
aspect=true

[cpu]
core=auto
cputype=auto
cpu_cycles=3000

[capture]
capture_dir=$capture_dir
default_image_capture_formats=raw rendered

[autoexec]
mount c "$work_dir/eXoDOS"
c:
cd qmajik
majik
exit
EOF

if [[ "$dry_run" -eq 1 ]]; then
  echo "$conf"
  echo "capture_dir=$capture_dir"
  exit 0
fi

if ! command -v dosbox >/dev/null 2>&1; then
  echo "dosbox is required. Enter the dev shell with: nix develop" >&2
  exit 127
fi

if [[ "$x11_capture" -eq 0 ]]; then
  dosbox --noprimaryconf --nolocalconf --conf "$conf"
  exit 0
fi

if [[ -z "${DISPLAY:-}" ]]; then
  echo "--x11-capture requires DISPLAY to point at an X11 or Xwayland display" >&2
  exit 2
fi

if ! command -v xdotool >/dev/null 2>&1; then
  echo "xdotool is required for --x11-capture. Enter the dev shell with: nix develop" >&2
  exit 127
fi

SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}" \
  dosbox --noprimaryconf --nolocalconf --conf "$conf" &
dosbox_pid=$!

cleanup() {
  kill "$dosbox_pid" 2>/dev/null || true
  wait "$dosbox_pid" 2>/dev/null || true
}
trap cleanup EXIT

window_id=""
for _ in $(seq 1 80); do
  window_id="$(xdotool search --onlyvisible --pid "$dosbox_pid" 2>/dev/null | tail -1 || true)"
  if [[ -n "$window_id" ]]; then
    break
  fi

  window_id="$(xdotool search --onlyvisible --name DOSBox 2>/dev/null | tail -1 || true)"
  if [[ -n "$window_id" ]]; then
    break
  fi

  sleep 0.25
done

if [[ -z "$window_id" ]]; then
  echo "could not find a DOSBox X11 window for automated capture" >&2
  exit 2
fi

xdotool windowactivate --sync "$window_id" 2>/dev/null || true
xdotool windowfocus --sync "$window_id" 2>/dev/null || true
sleep "$capture_delay"
xdotool windowactivate --sync "$window_id" 2>/dev/null || true
xdotool windowfocus --sync "$window_id" 2>/dev/null || true
xdotool key --clearmodifiers alt+F5
sleep 0.5
xdotool key --clearmodifiers ctrl+F5
sleep 1

echo "capture_dir=$capture_dir"
mapfile -t captured_files < <(find "$capture_dir" -maxdepth 1 -type f -name '*.png' -printf '%f\n' | sort)
if [[ "${#captured_files[@]}" -eq 0 ]]; then
  echo "no screenshot PNGs were captured; check focus/hotkeys or use manual Alt+F5/Ctrl+F5" >&2
  exit 3
fi

printf '%s\n' "${captured_files[@]}"
