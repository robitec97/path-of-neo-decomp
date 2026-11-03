#!/bin/bash
# Runs a Linux build of the port in the Lima VM (tools/port_linux_vm.yaml) with a
# scripted controller, under Xvfb (Mesa llvmpipe) and SDL's dummy audio device.
#
#   tools/port_vm_run.sh TARGET NAME SCRIPT [SECONDS] [--saves]
#   tools/port_vm_run.sh linux-arm64 menu tools/port_scripts/to_menu.txt 150
#
# TARGET linux-arm64 or linux-x64 (Rosetta) from $PON_CROSS/out (tools/build_port_cross.py).
# Results in $PON_CROSS/vm-share/runs/NAME: stdout.log, data/ (pon.log, settings, saves),
# the script's screenshots. --saves copies the owner's saves into data/U first (read only
# from ~/Library/Application Support/PathOfNeo/U). PON_VM_ENV="NAME=VALUE ..." adds
# environment (e.g. PON_RENDER_SCALE=1: llvmpipe is slow). Exit code: the game's (124:
# time limit). Script waits tuned for the Mac may need to be longer here.
set -euo pipefail
TARGET=$1 NAME=$2 SCRIPT=$3 SECONDS_MAX=${4:-300}
CROSS=${PON_CROSS:-$HOME/tools/pon-port/cross}
export LIMA_HOME=${LIMA_HOME:-$CROSS/lima}
RUN=$CROSS/vm-share/runs/$NAME
mkdir -p "$CROSS/vm-share/out/$TARGET" "$RUN/data"
cp "$CROSS/out/$TARGET/PathOfNeo" "$CROSS/out/$TARGET/names.tsv" "$CROSS/vm-share/out/$TARGET/"
cp "$SCRIPT" "$RUN/script.txt"
if [ "${5:-}" = "--saves" ]; then
    rm -rf "$RUN/data/U"
    cp -R "$HOME/Library/Application Support/PathOfNeo/U" "$RUN/data/U"
fi
limactl shell pon-linux -- bash -c "
cd /mnt/pon-runs/$NAME
Xvfb :99 -screen 0 1280x1024x24 +extension GLX >/tmp/xvfb-$NAME.log 2>&1 &
XVFB=\$!
sleep 2
export DISPLAY=:99 PON_ISO=/mnt/pon-xbox/pon.iso PON_DATA=/mnt/pon-runs/$NAME/data \
    PON_INPUT_SCRIPT=/mnt/pon-runs/$NAME/script.txt SDL_AUDIO_DRIVER=dummy ${PON_VM_ENV:-}
set +e
timeout $SECONDS_MAX /mnt/pon-out/$TARGET/PathOfNeo > stdout.log 2>&1
rc=\$?
kill \$XVFB
grep -E 'script|saved to|trap|FATAL' stdout.log | tail -20
echo \"exit \$rc\"
exit \$rc"
