# Leftovers pass (2026-10-14)

Small unassigned pieces next to finished files ("Coordinator open items" in
`docs/FINDINGS.md`). Kinds as in `docs/FINDINGS.md`. Per-file details are in the
findings of each file (new files: `DiskManRequestFront.md`, `Goo.md`; additions
marked as such in `WadFile.md`, `SUString.md`, `SX2CharacterController.md`).

## 0x000F57EF–0x000F5A22 (11 functions)

- **inferred** Two translation units. `0x000F57EF`–`0x000F5966` (7 functions) are
  CDiskManRequestFront's own file (vftable `0x0029DEA4` and its two messages are
  its whole `.rdata`; no `.data`/BSS): new `src/NoisePilot3/unknown/DiskManRequestFront.cpp`.
  The folded `sgVertexBuffer_Xbox` slot 2 (`0x000F584B`) is that class's
  getFilename (placed inside its code). `0x000F5967`–`0x000F5A22` (4 functions)
  open WadFile.cpp: `0x000F5967` reads `.data 0x002D5CF0`, which lies just before
  WadFile's name array `0x002D5D18` (nothing else references
  `0x002D5CF0`–`0x002D5D14`); the others use only WadFile's BSS. Added at the top
  of `src/unknown/WadFile.cpp`.
- **complete** All 11 VALIDATED.

## 0x000F9BBC–0x000FA109 and 0x000FA10A/0x000FA134/0x000FA16F

- **observed** `0x000FA10A`, `0x000FA134`, `0x000FA16F` were already VALIDATED in
  `src/Matrix/Shared/havok/SX2ActorBody.cpp` (stale open item).
- **complete** The "gooptrs" file (decals on collision points, pool at
  GamePointers `+0x174`) is new `src/unknown/Goo.cpp`: 7 VALIDATED.

## PARTIAL functions

- **observed** `CFollowCamera2::Update` `0x00055471` was already VALIDATED (100%,
  `src/AnimEd/Camera.cpp`) in `build/validation_results.json` (stale open item).
- **complete** `SX2CharacterController::Move` `0x000FE9E3`: VALIDATED by a new
  test fixture (Step and the collector's addCdPoint run with `shallow=`, a
  float-stubbed SetupCapsule); details in `SX2CharacterController.md`, "Addition".

## Small open functions

- **complete** `0x0011772B` SUString::CompareNoCase(a, b): VALIDATED in
  `src/SU/SUString.cpp` with `shallow=` on the constructor, Alloc and MakeLower.
- **observed** `0x00176BDF` (6 bytes, `mov eax, 0x176B5E; ret`) is the catch
  funclet of sgShader_Skeleton::SetupLighting; it is already listed in
  `config/not_functions.tsv` (eh_catch); nothing to reconstruct.

## Non-function entries (not touched)

- **observed** All six entries the coordinator named (`0x0011AEF1` jump table,
  `0x00115D88`, `0x0011636E`, `0x0011679F`, `0x001169FA`, `0x00172338` catch
  funclets) and `0x00176BDF` are in `config/not_functions.tsv` with evidence;
  `tools/workqueue.py --gaps` no longer lists them (as of the end of this pass).
