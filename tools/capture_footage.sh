#!/usr/bin/env bash
# Takes the pictures tools/mkartwork.py lays out from your own ROM set (the
# set is not part of this project, so neither are pictures of the game):
#
#   tools/capture_footage.sh <romroot> <outdir>
#
# <romroot> holds the folder CONTRA as on the SD card. The host harness plays
# the game with the input of tools/screenshots.sh; each picture is the
# upright canvas, a 256x280 PPM, the game at x 16-239. The frames were chosen
# with contra (US / Asia, set 1); another version may show something else at
# the same frame. To change a part of the artwork, copy another frame over
# its name.
#
# From pico-ddragon's tools/capture_footage.sh.
set -euo pipefail
cd "$(dirname "$0")/.."

[ $# -eq 2 ] || { sed -n 2,13p "$0"; exit 1; }
roms=$1
out=$2
work="$out/frames"
mkdir -p "$work"

[ -x hosttest/ct_host ] || hosttest/build.sh
./hosttest/ct_host "$roms" contra 3451 150 "$work" --coin 700 --start 800 --play 900 > /dev/null 2>&1

grab() { cp "$work/$1" "$out/$2.ppm"; echo "$1 -> $out/$2.ppm"; }
grab frame_00600.ppm title   # theme 0 badge: the title screen
grab frame_01650.ppm left    # theme 1: the bridge blown up
grab frame_02700.ppm middle  # theme 1: the waterfall
grab frame_03450.ppm right   # theme 1: the jungle
