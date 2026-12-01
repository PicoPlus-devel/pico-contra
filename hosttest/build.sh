#!/usr/bin/env bash
# Build the host harnesses:
#   hosttest/ct_host     - the Contra core (CPUs, sound board, video, ROM loader)
#
# The core in contra/ has no Pico dependencies; this compiles it for Linux
# with ASan. Drop -fsanitize=address (and use -O2) for timing measurements:
#   OPT="-O2" hosttest/build.sh
# With SDL2 installed (libsdl2-dev), ct_host also gets live mode (--live,
# hosttest/host_sdl.c): a window, sound and the keyboard.
set -euo pipefail
cd "$(dirname "$0")/.."

SDL=()
if pkg-config --exists sdl2 2>/dev/null; then
  SDL=(-DHOST_SDL=1 $(pkg-config --cflags sdl2))
  SDL_LIBS=$(pkg-config --libs sdl2)
  echo "SDL2 $(pkg-config --modversion sdl2) found: ct_host with live mode (--live)"
else
  SDL_LIBS=
  echo "SDL2 not found: ct_host without live mode (install libsdl2-dev for --live)"
fi

OPT=${OPT:--O1 -g -fsanitize=address -fno-omit-frame-pointer}
COMMON=(
  $OPT -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
  -D_DEFAULT_SOURCE ${DEFS:-}
  -I contra -I contra/cpu -I third_party/miniz -I pico_shared
  -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_DEFLATE_APIS
  -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES
)
CFLAGS=("${COMMON[@]}" -std=c11)
CXXFLAGS=("${COMMON[@]}" -std=c++17 -fno-exceptions -fno-rtti -Wno-unused-label -Wno-implicit-fallthrough)

C_SRC=(
  contra/ct_sets.c
  contra/ct_load.c
  contra/ct_video.c
  contra/ct_input.c
  contra/ym2151.c
  contra/romload.c
  contra/ct_flash.c
  pico_shared/flashstore_core.c
  third_party/miniz/miniz.c
)
CXX_SRC=(
  contra/ct.cpp
  contra/ct_sound.cpp
  contra/cpu/m6809.cpp
)

mkdir -p hosttest/obj
OBJS=()
for f in "${C_SRC[@]}"; do
  o="hosttest/obj/$(basename "$f" .c).o"
  gcc "${CFLAGS[@]}" -c "$f" -o "$o"
  OBJS+=("$o")
done
for f in "${CXX_SRC[@]}"; do
  o="hosttest/obj/$(basename "$f" .cpp).o"
  g++ "${CXXFLAGS[@]}" -c "$f" -o "$o"
  OBJS+=("$o")
done
gcc "${CFLAGS[@]}" "${SDL[@]}" -c hosttest/ct_host.c -o hosttest/obj/ct_host.o
HOSTOBJ=(hosttest/obj/ct_host.o)
if [ ${#SDL[@]} -gt 0 ]; then
  gcc "${CFLAGS[@]}" "${SDL[@]}" -c hosttest/host_sdl.c -o hosttest/obj/host_sdl.o
  HOSTOBJ+=(hosttest/obj/host_sdl.o)
fi
g++ "${CXXFLAGS[@]}" "${HOSTOBJ[@]}" "${OBJS[@]}" $SDL_LIBS -lm -o hosttest/ct_host
echo "built hosttest/ct_host"
