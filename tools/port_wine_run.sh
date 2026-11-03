#!/bin/bash
# Runs the Windows build of the port under Wine on the Mac (x86_64 through Rosetta 2;
# OpenGL through Wine's macOS driver) with a scripted controller and no sound.
#
#   tools/port_wine_run.sh NAME SCRIPT [SECONDS] [--saves]
#   tools/port_wine_run.sh menu tools/port_scripts/to_menu.txt 150
#
# The build: $PON_CROSS/out/windows-x64 (tools/build_port_cross.py). Wine: $PON_WINE, or
# Gcenx's macOS build unpacked in $PON_CROSS/wine (Homebrew's wine-stable cask is
# disabled); the prefix is $PON_CROSS/wineprefix (made on the first run, ~330 MB):
#   (the tarball, SHA-256 9909b486657e10ab66c7279371ae1f990345b596b3b1b3a0cf21f28af24fa0ce, is kept in
#   $PON_CROSS/dl; the unpacked app (850 MB) and the prefix were deleted after the 2026-11-03 tests)
#   curl -L -o $PON_CROSS/dl/wine-devel-11.21-osx64.tar.xz \
#       https://github.com/Gcenx/macOS_Wine_builds/releases/download/11.21/wine-devel-11.21-osx64.tar.xz
#   mkdir -p $PON_CROSS/wine && tar xJf $PON_CROSS/dl/wine-devel-11.21-osx64.tar.xz -C $PON_CROSS/wine
# Results in $PON_CROSS/vm-share/runs/NAME: data/pon.log (the log), data/ (settings, saves),
# the script's screenshots. --saves copies the owner's saves into data/U first (read only
# from ~/Library/Application Support/PathOfNeo/U). Opens a window. Exit code: 124 = time limit.
set -euo pipefail
NAME=$1 SCRIPT=$2 SECONDS_MAX=${3:-300}
CROSS=${PON_CROSS:-$HOME/tools/pon-port/cross}
WINE=${PON_WINE:-$CROSS/wine/Wine Devel.app/Contents/Resources/wine/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$CROSS/wineprefix} WINEDLLOVERRIDES="mscoree,mshtml=" WINEDEBUG=-all
RUN=$CROSS/vm-share/runs/$NAME
mkdir -p "$RUN/data"
cp "$SCRIPT" "$RUN/script.txt"
if [ "${4:-}" = "--saves" ]; then
    rm -rf "$RUN/data/U"
    cp -R "$HOME/Library/Application Support/PathOfNeo/U" "$RUN/data/U"
fi
winpath() { echo "Z:${1//\//\\}"; }
export PON_ISO=$(winpath "${PON_ISO_MAC:-$HOME/tools/pon-xbox/pon.iso}") PON_DATA=$(winpath "$RUN/data") \
    PON_INPUT_SCRIPT=$(winpath "$RUN/script.txt") SDL_AUDIO_DRIVER=dummy
cd "$RUN"
set +e
perl -e 'alarm shift; exec @ARGV' "$SECONDS_MAX" "$WINE" "$CROSS/out/windows-x64/PathOfNeo.exe" > stdout.log 2>&1
rc=$?
"$(dirname "$WINE")/wineserver" -k 2>/dev/null
grep -E 'script|saved to|trap|FATAL' data/pon.log | tail -20
echo "exit $rc"
exit $rc
