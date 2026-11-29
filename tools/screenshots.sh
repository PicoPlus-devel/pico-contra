#!/usr/bin/env bash
# Makes the screenshots of the README (docs/screenshots/*.png) from your own
# ROM set with the host harness:
#
#   hosttest/build.sh
#   tools/screenshots.sh <romroot>      # the folder with CONTRA
#
# The game is played with scripted input (a coin, start, then mostly right,
# shooting and jumping). The upright pictures are the 256x280 canvas of Tate
# mode off, the tate ones the 320x240 canvas; both doubled.
#
# From pico-ddragon's tools/screenshots.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
ROMROOT=${1:?usage: tools/screenshots.sh <romroot>}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
mkdir -p docs/screenshots
run() { # <frames> <dir> [options]
  local frames=$1 dir=$2
  shift 2
  ./hosttest/ct_host "$ROMROOT" contra "$frames" 150 "$OUT/$dir" --coin 700 --start 800 --play 900 "$@" \
    > /dev/null 2>&1
}
shot() { # <dir> <frame> <name>
  local f
  f=$(printf '%s/%s/frame_%05d' "$OUT" "$1" "$2")
  python3 hosttest/ppm2png.py --x2 "$f.ppm" > /dev/null
  mv "$f.png" "docs/screenshots/$3.png"
}
run 3901 up
shot up 600 contra-title
shot up 1650 contra-bridge
shot up 3450 contra-jungle
shot up 3900 contra-base
run 1651 cw --orient 1
shot cw 1650 contra-tate-bottom-left
run 1651 ccw --orient 2
shot ccw 1650 contra-tate-bottom-right
ls -l docs/screenshots
