#!/bin/sh
# Builds and runs the movie (CRI Sofdec on pl_mpeg) test outside the game.
#   port/host/movie/tests/run.sh [OUTDIR]
# Needs $PON_PORT_BUILD/c/game.h and the disc image ($PON_ISO or
# ~/tools/pon-xbox/pon.iso). Writes PNG frames to OUTDIR (default
# $PON_PORT_BUILD/av_tests/movies).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../.." && pwd)
BUILD=${PON_PORT_BUILD:-$HOME/tools/pon-port/build}
ISO=${PON_ISO:-$HOME/tools/pon-xbox/pon.iso}
OUT=${1:-$BUILD/av_tests/movies}
mkdir -p "$OUT"
clang -O2 -g -std=gnu11 -Wall -Wno-unused-parameter -DPON_AV_TEST \
    -I"$ROOT/port/host" -I"$ROOT/port/third_party" -I"$BUILD/c" -I/opt/homebrew/include \
    -I/opt/homebrew/opt/wabt/share/wabt/wasm2c \
    "$HERE/test_movie.c" "$ROOT/port/host/movie/cri_movie.c" "$ROOT/port/host/iso.c" \
    -o "$OUT/test_movie" -lm
# name, buffer size (the game's: 512x256 full screen, 256x128 in a texture),
# frames in the stream and its frame rate (pl_mpeg, checked against ffprobe)
"$OUT/test_movie" "$OUT" "$ISO" \
    Atari.sfd 512x256 74 24 \
    wb_logo.sfd 512x256 199 30 \
    start_screen_512.sfd 512x256 299 29.97 \
    serpahfight_256.sfd 256x128 1062 24 \
    PowerBubble.sfd 256x128 197 29.97
