## Matrix\Scripts\MainScript.cpp, `0x0002359A`–`0x00027564`

- **observed** `__FILE__` "Z:\M3\Code\Matrix\Scripts\MainScript.cpp"
  (`0x0027F200`) is passed by `0x00026F80` (the main script). The TU's .rdata
  opens with the per-TU FLT_EPSILON / FLT_MAX / pi triple at `0x0027F1A8`
  ("atmanWeaponInfo", "camTrackList", the `__FILE__` string, constants up to
  `0x0027F240`). **A second triple at `0x0027F248` opens another TU**, so the
  file ends at `0x00027564` (after its small inline helpers `0x00027528` /
  `0x00027543` / `0x00027554`); `0x00027565`–`0x0002D386` is a separate file
  (ScriptSetup.cpp, see there).
- **observed** Contents: power-up scripts (ActorLocalVar 0x10 / 0x14 bytes;
  player object `+0x74` flags 0x25 / 0x26 / 0x28 for 60 or 300 units of
  GamePointers `+0x6B0`), the "atmanWeaponInfo" creator `0x0002359A`,
  CLiftNearEdgeTweaker (ctor `0x00023EEE`, dtor `0x00023F12`, Apply
  `0x000244DC`, `0x00023F76`; scalar deleting destructor `0x00023F5A`
  compiler-generated), the camera tweak `0x00024347`, flag wrappers
  `0x000244F7`–`0x000245A1`, the lock-mode state machine `0x00025708`
  (CSX3Player `+0x1A8`), the player restore from the level save `0x00026AC2`
  (`0x002EED60`; the B weapon only when it is the same record as A).
- **observed** Dispatchers: `0x000245C3` (actor script getter: 128 sites on
  GamePointers `+0x120` / `+0x124` plus the AITutorial script called
  directly) and `0x00025BDB` (level init, 128 sites). Both were written from a
  table extracted from the disassembly and validated with 8000 seeds.
- **reconstruction** `src/Matrix/Scripts/MainScript.{h,cpp}`, 40 functions,
  all VALIDATED. MainScript.h also declares ScriptSetup.cpp's camera track
  list (ScriptCamTrackList, 0x28 bytes at `0x002EB6AC`), the trigger node and
  the level list records (LsLevelEntry 0x34, LsLevelList 12 bytes) the main
  script uses. Config: `callee_types.d/MainScript.tsv` (atan2 `0x001F9FCC`
  and `0x0002C067` return double), `symbols.d`,
  `generated_functions.d` (`??_GCLiftNearEdgeTweaker@@UAEPAXI@Z`),
  `names.manual.d`.
