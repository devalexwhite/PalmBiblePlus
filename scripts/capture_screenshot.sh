#!/usr/bin/env bash
# Capture a PNG screenshot of Palm Bible+ running headlessly in PumpkinOS.
# Uses PumpkinOS's built-in logscr surface capture under Xvfb so no desktop
# window is disturbed and the output PNG matches the exact 320x320 Palm screen.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEFAULT_PUMPKIN_DIR="$ROOT_DIR/tools/PumpkinOS"
if [[ ! -x "$DEFAULT_PUMPKIN_DIR/pumpkin" && -x "/home/aaw/Projects/Balatro/tools/PumpkinOS/pumpkin" ]]; then
  DEFAULT_PUMPKIN_DIR="/home/aaw/Projects/Balatro/tools/PumpkinOS"
fi
PUMPKIN_DIR="${PUMPKIN_DIR:-$DEFAULT_PUMPKIN_DIR}"

OUT_PNG="${1:-$ROOT_DIR/screenshots/running.png}"
shift $(( $# > 0 ? 1 : 0 ))
RUN_SECS="${PALM_BIBLE_CAPTURE_SECS:-5}"

SCR_FILE="$PUMPKIN_DIR/50424C50.scr"
cleanup() {
  rm -f "$SCR_FILE"
}
trap cleanup EXIT
rm -f "$SCR_FILE"

# Fresh isolated VFS ensures a clean boot into Genesis 1:1
rm -rf "$ROOT_DIR/build/pumpkin_vfs"

PALM_BIBLE_LOGSCR="PBLP" \
PALM_BIBLE_SIM_SCALE="1" \
PUMPKIN_DIR="$PUMPKIN_DIR" \
  timeout "$RUN_SECS" \
  xvfb-run -a -s "-screen 0 640x640x24" \
  env -u WAYLAND_DISPLAY SDL_VIDEODRIVER=x11 \
  "$ROOT_DIR/scripts/run_sim.sh" "$@" || true

if [[ ! -s "$SCR_FILE" ]]; then
  echo "Error: PumpkinOS did not produce $SCR_FILE; see $ROOT_DIR/build/pumpkin.log" >&2
  exit 1
fi

if grep -qE 'CRASH:|SysFatalAlert:' "$ROOT_DIR/build/pumpkin.log"; then
  echo "Error: PumpkinOS reported a fatal alert/crash; see $ROOT_DIR/build/pumpkin.log" >&2
  grep -E 'CRASH:|SysFatalAlert:|panic:' "$ROOT_DIR/build/pumpkin.log" >&2
  exit 1
fi

mkdir -p "$(dirname "$OUT_PNG")"
python3 - "$SCR_FILE" "$OUT_PNG" <<'PY'
import struct
import sys

scr_path, out_path = sys.argv[1], sys.argv[2]
data = open(scr_path, "rb").read()
if len(data) < 8:
    raise SystemExit(f"Invalid .scr file: {len(data)} bytes")

creator, w, h = struct.unpack_from("<4sHH", data, 0)
off = 8
frames = []
while off + 12 <= len(data):
    x0, y0, x1, y1, length = struct.unpack_from("<HHHHI", data, off)
    off += 12
    if off + length > len(data):
        break
    frames.append(data[off : off + length])
    off += length
    if length % 4:
        off += 4 - (length % 4)

if not frames:
    raise SystemExit("No frames found in .scr capture")

png = frames[-1]
if not png.startswith(b"\x89PNG\r\n\x1a\n"):
    raise SystemExit("Captured frame is not a valid PNG")

with open(out_path, "wb") as f:
    f.write(png)
print(f"Captured {out_path} ({w}x{h}, {len(png)} bytes, frame {len(frames)}/{len(frames)})")
PY
