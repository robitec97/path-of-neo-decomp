# The Matrix: Path of Neo (Xbox, Europe) — reverse engineering, v2

From-scratch reverse engineering of the original Xbox release, driven by
[REA](https://github.com/morluto/rea) on top of Ghidra. Everything here is
derived from the owner's own disc image; no game data is redistributed.

## Target

| | |
|---|---|
| Disc image | `Matrix, The - Path of Neo (Europe) (En,Fr,De,Es,It).iso` (redump layout, XDVDFS game partition at `0x18300000`) |
| Executable | `/default.xbe`, 3,051,520 bytes, SHA-256 `7237512d0d2b8828d64b043a0ded9a056bae09f3595b46f1b3c68896ffc5a817` |
| Title | `The Matrix: PON`, title ID `0x4947007C`, retail XBE, XDK libraries 1.0.5849 |
| Build path | `Z:\M3\Code\Matrix\xbox\Project\Xbox_Submission_RESTOFWORLD\Default.exe` (from the XBE debug path) |

## Layout

```
tools/xdvdfs.py        read-only XDVDFS lister/extractor (plain XISO and redump images)
tools/xbe.py           XBE header/section/certificate/library/kernel-import parser
tools/xbe2pe.py        wraps the XBE in a PE32 that REA admits (see below)
tools/rtti.py          MSVC RTTI recovery: classes, bases, vftables
tools/build_names.py   merges name sources into config/names.tsv + config/function_seeds.tsv
tools/rea_session.py   runs a batch of REA MCP calls in ONE Ghidra session, applying names first
tools/refresh.py       full REA pass (inventory + decompile all game functions) until discovery converges
tools/find_missed_functions.py   code no function covers -> function seeds
tools/build_function_db.py       analysis/functions/function_db.csv + docs/PROGRESS.md
tools/overview.py      one line per function in a range (callees, strings, globals): find file boundaries
tools/fn.py            one function: metadata, REA pseudocode, annotated disassembly; --pick to choose work
tools/build.py         compiles src/ to i386 MSVC-ABI COFF objects (clang)
tools/validate.py      differential validation of reconstructed functions (tools/emu/)
src/                   reconstructed source (see docs/RECONSTRUCTION.md)
include/               shared headers: pon/ (annotations, CRT), xbox/ (kernel, XAPI)
tests/harness/         proves the harness rejects wrong reconstructions
config/                names.manual.tsv (hand-kept), names.tsv + function_seeds.tsv (generated),
                       xboxkrnl_exports.tsv (kernel ordinal -> name), callee_types.tsv, ...;
                       config/<table>.d/<File>.tsv extend a table per translation unit
                       (parallel work, see docs/RECONSTRUCTION.md)
analysis/disc/         disc_tree.csv: every file on the disc
analysis/binary/       pe_wrapper.json: address map of the PE wrapper
analysis/rea/          REA Evidence and snapshots
extracted/             files carved from the image (default.xbe, the PE wrapper)
docs/                  setup notes and the findings ledger (docs/findings/: per-file notes from parallel work)
logs/                  tool logs
```

## Why a PE wrapper

REA 6.4.0 rejects XBE files ("unsupported binary format"). `tools/xbe2pe.py`
produces `extracted/pe/default.pe.exe`, a low-alignment PE32 where
`file offset = VA - 0xF000`:

- the XBE header and all 14 XBE sections sit at their **original virtual
  addresses with identical bytes** (the tool verifies this), so every address
  REA/Ghidra reports is a real Xbox address;
- the kernel thunk table at `0x0027E600` is used unchanged as the IAT of an
  `xboxkrnl.exe` import descriptor, so the 117 kernel imports get names;
- the only memory not in the original image is a small synthetic `.idata`
  section appended after the last XBE section;
- `.rdata`, `.data`, `DOLBY` and the inserted `$$X*IMAGE` sections are mapped
  as non-executable data (the XBE flags mark nearly everything executable).

## Names

REA's Ghidra renames last only for one session, so names live in files:

- `config/names.manual.tsv` — hand-kept names, each with an evidence comment.
- `config/names.tsv` — generated: manual + XDK library symbols
  (XbSymbolDatabase) + RTTI vftables/descriptors + virtual functions named
  `Class::vfNN` after the class that introduces them.
- `config/function_seeds.tsv` — generated: function starts exported by the PE
  wrapper so Ghidra creates functions it would otherwise miss (code reached
  only through pointers, like the main thread's start routine).

`tools/rea_session.py --names config/names.tsv` applies the names after
`open_binary`. Findings are logged in [`docs/FINDINGS.md`](docs/FINDINGS.md).

## Reproduce

```sh
ISO="Matrix, The - Path of Neo (Europe) (En,Fr,De,Es,It).iso"
python3 -I tools/xdvdfs.py "$ISO" --csv analysis/disc/disc_tree.csv
python3 -I tools/xdvdfs.py "$ISO" --extract /default.xbe --out extracted/disc
python3 -I tools/xbe.py extracted/disc/default.xbe
~/tools/ghidra_12.1.4_PUBLIC/Ghidra/Extensions/ghidra-xbe/os/mac_x86_64/XbSymbolDatabaseCLI \
    extracted/disc/default.xbe > analysis/symbols/xbsymboldb.txt
python3 -I tools/xbe2pe.py extracted/disc/default.xbe extracted/pe/default.pe.exe --manifest analysis/binary/pe_wrapper.json
python3 -I tools/rtti.py extracted/pe/default.pe.exe analysis/binary/pe_wrapper.json --out analysis/structures/rtti.json
python3 -I tools/build_names.py
python3 -I tools/xbe2pe.py extracted/disc/default.xbe extracted/pe/default.pe.exe \
    --manifest analysis/binary/pe_wrapper.json --exports config/function_seeds.tsv

# one Ghidra session for a whole batch of REA calls (see analysis/rea/*.calls.json)
python3 -I tools/rea_session.py analysis/rea/batch3.calls.json --names config/names.tsv --out analysis/rea/batch3.jsonl
```

`tools/rea_session.py` sets `GHIDRA_INSTALL_DIR`, `JAVA_HOME` and a 30-minute
`REA_GHIDRA_STARTUP_TIMEOUT_MS` if they are not already set.

Tool installation is described in [`docs/SETUP.md`](docs/SETUP.md).

## Reconstruct

Goal: behaviourally equivalent C++ for all of Shiny's code (`.text`
`0x00011000`–`0x0017BBAC`), each function proven against the original by
differential emulation. Libraries (XDK, CRT, Havok) stay external.
Process, conventions and harness semantics: [`docs/RECONSTRUCTION.md`](docs/RECONSTRUCTION.md).
Status: [`docs/PROGRESS.md`](docs/PROGRESS.md) (generated).

```sh
PY=~/tools/venv-pon/bin/python            # unicorn, capstone, pytest (tools/requirements.txt)
$PY -I tools/fn.py --pick 20               # smallest functions not reconstructed yet
$PY -I tools/fn.py 0x00046AC8              # pseudocode + annotated disassembly
$PY -I tools/validate.py -v 0x00046AC8     # build src/ and validate against the original
$PY -m pytest tests/harness -q             # harness self-test (mutants must fail)
$PY -I tools/refresh.py                    # re-run REA analysis after seeding/naming changes
```
