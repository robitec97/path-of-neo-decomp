#!/bin/sh
# Builds the shader test tool (port/host/d3d/shaders/tests/shadertest.c), which is
# not part of PathOfNeo. Needs a port build (for game.h, which runtime.h/iso.c use):
#   PON_PORT_BUILD=~/tools/pon-port/agents/d3d-shaders sh port/host/d3d/shaders/tests/build.sh
#   $PON_PORT_BUILD/shadertest            # all checks (about 20 s)
#   $PON_PORT_BUILD/shadertest --dump SG_Shader_4BoneLit.xvu   # disassembly + GLSL
set -e
ROOT=$(cd "$(dirname "$0")/../../../../.." && pwd)
BUILD=${PON_PORT_BUILD:-$HOME/tools/pon-port/build}
OUT=${1:-$BUILD/shadertest}
SH="$ROOT/port/host/d3d/shaders"
clang -O1 -g -std=gnu11 -Wall -Wno-unused-parameter -DPON_SHADERS_TEST \
    -I/opt/homebrew/include -I/opt/homebrew/opt/wabt/share/wabt/wasm2c \
    -I"$ROOT/port/host" -I"$BUILD/c" \
    "$SH/tests/shadertest.c" "$SH/vsh.c" "$SH/psh.c" "$SH/shaders_gl.c" "$ROOT/port/host/iso.c" \
    $(pkg-config --libs sdl3) -framework OpenGL -o "$OUT"
echo "$OUT"
