# Boot test: the reconstruction running as the game

The per-function harness proves each function in isolation, with its callees
stubbed. The boot test links all reconstructed code into the original XBE and
runs the game in [xemu](https://xemu.app), which exercises the functions
together, with real callees, real data and real timing.

## What is built

`tools/link_xbe.py` produces `build/default.xbe`, a **hybrid** executable:

| Part | Source |
|---|---|
| Game code (Shiny, `0x00011000`-`0x0017BBAC`) | **rebuilt**: every object in `build/obj`, linked into a new section `PONCODE` at `0x004AB000` (~1.9 MB) |
| Libraries (XAPI, CRT, Havok, D3D8, XGRAPHICS, DSOUND, XPP) | original bytes |
| Data (`.data`, `.rdata`, vtables, tables) | original bytes (`PON_DATA` / `PON_REF` symbols resolve to their original addresses) |
| Compiler-generated helpers (`config/generated_functions`, 247) | original bytes |

Each reconstructed function's original entry gets a `jmp` to its rebuilt body,
so vtables, callbacks and every other pointer in the original data reach the
new code. Not patched: functions shorter than a `jmp` (36, their original body
runs) and the 30 functions with a /GL register convention (their rebuilt body
uses a normal convention, and only rebuilt code calls it). `build/default.xbe.map`
lists every function: original address, rebuilt address, status, symbol, object.
The section digests are recomputed; the header's RSA signature is not (the
Complex 4627 BIOS does not check it).

`--keep-original SPEC` (address, range or source file) leaves functions
unpatched and binds rebuilt callers to the original, to bisect a fault.

## Running it

All runtime files live outside the iCloud-synced Desktop, in `~/tools/pon-xbox`:
`pon.iso` (compact XISO, built once by `tools/xiso.py build --7z ...`, which
streams the redump image out of the .7z and checks its SHA-1), `sys/` (MCPX
boot ROM, Complex 4627 BIOS, HDD image and a read-only pristine copy).
xemu (Homebrew cask) reads its settings from
`~/Library/Application Support/xemu/xemu/xemu.toml`.

```sh
PY=~/tools/venv-pon/bin/python
$PY -I tools/link_xbe.py                          # build/default.xbe (+ .map)
$PY -I tools/audit_stack_objects.py               # stack locals library code writes past
python3 -I tools/xemu_run.py rebuilt -- -S        # boot (frozen), HDD reset from the pristine copy
$PY -I tools/xemu_gdb.py ~/tools/pon-xbox/mon.sock --from-entry   # stop at the first CPU fault
python3 -I tools/xemu_key.py a start              # controller input (keyboard mapping)
python3 -I tools/xemu_shot.py ~/tools/pon-xbox/mon.sock shot.png  # frame-buffer screenshot
python3 -I tools/xemu_run.py original             # the unmodified game, for comparison
python3 -I tools/xemu_smoke.py --prefix run        # boot -> notice -> title -> menu -> new game -> intro, screenshots
$PY -I tools/xemu_dstrace.py OUT.jsonl --seconds 170   # DirectSound call trace (VM started with -S)
```

`xemu_gdb.py` breaks on the kernel's divide-error, invalid-opcode,
general-protection and page-fault handlers and prints the faulting EIP (named
through the link map as `rebuilt 0xORIGINAL+offset symbol`), the registers and
the code addresses on the stack. `--now` reports a fault the VM is already
stopped at.

Pitfalls (xemu 0.8.138, macOS):
- `pmemsave` while the GPU emulation renders can deadlock xemu: `xemu_shot.py`
  pauses the VM around the dump.
- QEMU stops the VM when a debugger connects; monitor `stop`/`cont` are
  reported to the debugger too (handled by `xemu_gdb.py`).
- Cmd+P in xemu is **Pause**, not screenshot.
- Never enable QEMU's `log exec` without a narrow range: an 11 GB log filled
  the disk and macOS evicted ~1,500 project files to iCloud
  (restore: read them, e.g. `find . -flags +dataless -type f -print0 | xargs -0 -P 32 -n 4 cat >/dev/null`).

## Results

| Date | Build | Reached | Fault |
|---|---|---|---|
| 2026-10-20 | original | autosave notice, title, main menu, new game, in-engine intro | - |
| 2026-10-20 | rebuilt | "Loading" screen | `SX2Physics::SX2Physics` returned to `0x3F7FBE77` (fixed, below) |
| 2026-10-20 | rebuilt | autosave notice, title (attract video), main menu, new game, level load | page fault in `Cs_PlayerUpdate` (fixed, below) |
| 2026-10-20 | rebuilt | everything above, the opening (in-engine scenes, FMV, "The Matrix has you" text) up to where the player takes control (confirmed by the user watching) | none; the user finds the **audio "a bit weird"** (open, see below) |

## Open: audio

The user, listening during the rebuilt run, said the audio sounds "a bit
weird" (not yet described: crackle, pitch, volume, missing sounds?). Not yet
known whether it is the reconstruction or xemu/the tooling: every
`xemu_shot.py` screenshot pauses the VM (audible gaps) and `xemu_key.py`
switches window focus.

- `wavcapture` (QEMU monitor, audiodev `#default`) records **silence**: xemu's
  APU does not output through the QEMU audio layer. `tools/xemu_record.py` and
  `tools/audio_compare.py` work but need another capture path (a loopback
  device such as BlackHole would need the user's consent to install).
- Next step: `tools/xemu_dstrace.py` traces every DirectSound entry point the
  game calls (original library code, same addresses in both builds) with its
  arguments, dereferenced mix-bin volumes and hashes of audio data;
  `--compare A B` shows per function the values seen in only one build.
  Run it on `original` and `rebuilt` with the same `xemu_smoke.py` steps
  (no screenshots needed). A first partial trace of the original (61 s, cut
  short by the key-helper bug below, now fixed) had 12,053 calls, mostly
  `GetCurrentPosition`, `SetMixBinVolumes`, `CommitDeferredSettings`,
  listener `SetPosition`/`SetOrientation`.
- Also ask the user to compare by ear: `xemu_run.py original` then `rebuilt`,
  same screens.

Tooling notes from this session: `Application('xemu').activate()` (an
AppleEvent) times out while a debugger keeps stopping the VM; `xemu_key.py`
now activates through `NSRunningApplication` (bundle id `xemu.app.0`).
zsh does not split `$VAR` into words: use the Python drivers
(`xemu_smoke.py`), not shell variables holding commands.

## Bugs the harness could not see

Both passed per-function validation because the callee that does the damage
is stubbed there.

- **Library struct declared smaller than the library's layout.**
  `hkWorldCinfo` was declared 0x50 bytes (the fields the game touches); Havok's
  constructor (`0x001AF730`) writes 0x90. In `SX2Physics`'s frame the extra
  0x40 bytes covered the saved registers and the return address (`+0x74` =
  `0.999f` = `0x3F7FBE77`). Fix: full layout, `PON_SIZE(hkWorldCinfo, 0x90)`.
  `tools/audit_stack_objects.py` now checks every stack local passed to
  library code (no other overrun reaches a return address).
- **The original compiler's argument-slot reuse taken literally.**
  `Cs_PlayerUpdate` passed `&actor` as `Actor_FindPickup`'s float distance
  output: the original passes the address of the `actor` argument slot
  (`lea eax, [ebp+0xC]`) because MSVC keeps `actor` in ESI and reuses the dead
  slot. Rebuilt, the callee overwrote `actor` with `100000000.0f` and the next
  `actor->rightWeapon` faulted. Fix: a local `f32 dist`. A scan of every
  `&parameter` call argument found no other case that changes behaviour.
