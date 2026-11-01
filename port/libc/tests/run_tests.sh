#!/bin/sh
# Builds port/libc natively with its test harness and checks it against the
# original LIBCMT's results (msvc_vectors.inc; regenerate with msvc_oracle.py).
#   port/libc/tests/run_tests.sh
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
LIBC=$(dirname "$HERE")
OUT=${TMPDIR:-/tmp}/pon_libc_tests
mkdir -p "$OUT"
FLAGS="-O1 -g -DPON_LIBC_TEST -ffreestanding -fno-builtin -std=c11 -Wall -Wno-unused-function -I$LIBC"
OBJS=""
for f in ctype string stdlib float printf cxx; do
    clang $FLAGS -c "$LIBC/$f.c" -o "$OUT/$f.o"
    OBJS="$OBJS $OUT/$f.o"
done
clang -O0 -g -std=gnu11 -w -DPON_LIBC_TEST_MAIN -I"$HERE" -c "$HERE/test_libc.c" -o "$OUT/test_libc.o"
clang -o "$OUT/test_libc" "$OUT/test_libc.o" $OBJS -lm
"$OUT/test_libc"
# zlib: streams from the host's zlib at levels 0, 3, 6, 9 (a text and binary mix).
python3 - "$OUT" <<'PYEOF'
import os, random, sys, zlib
out = sys.argv[1]
rng = random.Random(1)
words = [b"Neo", b"Trinity", b"Morpheus", b"Agent", b"Smith", b"\\common\\Louie\\", b".tga", b" ", b"\n"]
data = b"".join(rng.choice(words) for _ in range(20000)) + bytes(rng.getrandbits(8) for _ in range(30000))
open(os.path.join(out, "plain.bin"), "wb").write(data)
for level in (0, 3, 6, 9):
    open(os.path.join(out, "z%d.bin" % level), "wb").write(zlib.compress(data, level))
PYEOF
# (Apple's clang predefines TARGET_OS_MAC, which makes zconf.h of 1.1.4 skip `Byte`.)
ZOBJS=""
for f in "$LIBC"/zlib/*.c; do
    o="$OUT/zlib_$(basename "$f" .c).o"
    clang -O1 -g -w -UTARGET_OS_MAC -c "$f" -o "$o"
    ZOBJS="$ZOBJS $o"
done
clang -O0 -g -std=gnu11 -w -UTARGET_OS_MAC -DPON_LIBC_TEST_MAIN -c "$HERE/test_zlib.c" -o "$OUT/test_zlib.o"
clang -o "$OUT/test_zlib" "$OUT/test_zlib.o" $ZOBJS
"$OUT/test_zlib" "$OUT"
