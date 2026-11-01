#!/bin/sh
# Builds and runs the DirectSound mixer test outside the game.
#   port/host/dsound/tests/run.sh [OUTDIR]
# Needs $PON_PORT_BUILD/c/game.h (tools/build_port.py --until c). Writes WAV files to
# OUTDIR (default $PON_PORT_BUILD/av_tests) and, when ffmpeg is installed, compares
# the ADPCM decoder with ffmpeg's (adpcm_ima_wav on WAVE_FORMAT 0x69).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../../.." && pwd)
BUILD=${PON_PORT_BUILD:-$HOME/tools/pon-port/build}
OUT=${1:-$BUILD/av_tests}
mkdir -p "$OUT"
clang -O2 -g -std=gnu11 -Wall -Wno-unused-parameter -DPON_AV_TEST \
    -I"$ROOT/port/host" -I"$BUILD/c" -I/opt/homebrew/include \
    "$HERE/test_dsound.c" "$ROOT/port/host/dsound/dsound.c" "$ROOT/port/host/dsound/dsound_mixer.c" \
    -o "$OUT/test_dsound" -lm
"$OUT/test_dsound" "$OUT"
if command -v ffmpeg >/dev/null 2>&1; then
    ffmpeg -v error -y -i "$OUT/xbox_adpcm_0x69.wav" -f s16le -ac 1 "$OUT/ffmpeg.raw" &&
    ffmpeg -v error -y -i "$OUT/xbox_adpcm_decoded.wav" -f s16le -ac 1 "$OUT/ours.raw" &&
    python3 - "$OUT/ffmpeg.raw" "$OUT/ours.raw" <<'PY'
import struct, sys
a = open(sys.argv[1], 'rb').read(); b = open(sys.argv[2], 'rb').read()
fa = struct.unpack('<%dh' % (len(a) // 2), a); fb = struct.unpack('<%dh' % (len(b) // 2), b)
# ffmpeg's adpcm_ima_xbox also gives 64 samples per block, the header's first; its
# nibble expansion rounds differently ((2n+1) * step / 8) from the reference IMA shifts
n = min(len(fa), len(fb))
diff = max(abs(fa[i] - fb[i]) for i in range(n))
mean = sum(abs(fa[i] - fb[i]) for i in range(n)) / n
print(f"ffmpeg cross-check (adpcm_ima_xbox): {len(fa)} vs {len(fb)} samples, "
      f"max difference {diff}, mean {mean:.2f} (of 32768)")
PY
fi
