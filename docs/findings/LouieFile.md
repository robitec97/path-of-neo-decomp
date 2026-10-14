# Louie\LouieFile.cpp (from `0x001383B3`; done up to `0x00138B1F`)

Source: `src/Louie/LouieFile.cpp`, `LouieFile.h` (path from `__FILE__`, used by the loader `0x0013BBCA`). 25
functions VALIDATED (`0x001383B3`–`0x00138ABB`); the rest of the file (`0x00138B20`–about `0x0013C3E2`) is not
reconstructed yet.

## Bounds

- **observed** particleMain.cpp's `.rdata` ends with "PURGE: Particle Engine\n" (`0x002A7A24`); this TU's follows:
  "EFJSGIKCTPD" and the language names (referenced only by its `.data` table `0x002D7F18`, read by `0x00138460`),
  the ScheduleLoadLevel messages, "common\Louie\" (a static string, `.data` `0x002D7F60` length 15 / `0x002D7F64`
  text), the LouieFile strings, the LouieFile vftable (`0x002A8070`) and "Louie" (`0x002A8310`), then integer tables.
  No FLT_EPSILON / FLT_MAX / pi triplet in any Louie TU but LouieManager.cpp (`0x002A9290`).
- **observed** So ScheduleLoadLevel (`0x001383B3`) is this file's first function. The file runs past the loader
  `0x0013BBCA` and the destructors `0x0013C168` / `0x0013C296` to about `0x0013C3E2`; MapNewButtonIcon
  (`0x0013C32E`) and the font code that follows ("FontMapArray", "louie_font_file") are probably LouieFont.cpp, then
  LouieHooks.cpp ("Bad hook ID %d sent to LouieHooksGetWeaponStatus", `0x0013E572`), LouieKeyframe.cpp (keyframe
  command code from about `0x0013F076`, `.rdata` from `0x002A8618`; exact starts not determined), alphabetical order
  (hypothesis). LouieManager.cpp (another agent) starts at
  `0x001446C0`.

## Classes

- **observed** LouieFile (0x2C0 bytes): vptr, LouieLayerGroup base at +4 (0xD0 bytes, constructor `0x001434F6`,
  destructor `0x001435C9` in LouieKeyframe.cpp), an SUList at +0xD4 (labels), movie frame slots +0xF4 / +0x108
  (5 each: this frame / last frame), SUTrees at +0x11C / +0x13C / +0x15C / +0x22C (0x20 bytes: pool, capacity, root,
  count, free, overflow tree +0x14, can-grow +0x18, grow-by 10 +0x1C), SULists of int / string / float variables at
  +0x17C / +0x19C / +0x1BC, current group +0x1EC, texture library +0x1F0, file id / sub id +0x208 / +0x20C (-1),
  linked file +0x214, pair array +0x21C (`SU_CommonFunctions.h`), load index +0x228, flags +0x25C, name SUString
  +0x270, a 0x10-byte list at +0x274 (inferred SU_LinkList: the constructor's store order +8, +0xC, +4, +0 and an
  out-of-line Clear `0x0013A1FA`), pending / current layer group +0x284 / +0x288, controller remap table +0x28C
  (25 s16). Constructor `0x0013B110` ends with the reset `0x00138DCA`.
- **observed** CLouieResourceElement (0x18 bytes; slot 0 pure = `_purecall` `0x001FA474`): id -1, path SUString +8
  (made a localised text path once, flag +0xC), CRC +0x10, platform +0x14 (-1). Font / Text / Material list elements
  only add Serialise (Text: +0x18 = -1).
- **observed** The SUTree template (instances of "z:/m3/code/SU/SUTree.h"): Clear deletes the node array (vector
  deleting destructor, nodes 0x30 bytes for the +0x11C tree: header, key +0x10, a resource element +0x14), recurses
  into the overflow tree, then resets with can-grow 1; AllocNodes (line 950) links nodes through right / parent;
  InitBlock sets can-grow 0; AddBlock (line 678) chains a new overflow tree; GetFreeNode clears parent, right, left.
  `0x00138B36` / `0x00138B3B` are out-of-line tree destructors that jump to Clear.
- **observed** `0x00138B45` is an SUList "release all" instance (called by SX3Player `0x00048681` and `0x0013B266`):
  the SX3Player findings' "frees only the tail node".

## Behaviour and quirks

- **observed** ScheduleLoadLevel ignores a request while one is pending (`0x002EED4C` != -1); when the memory card
  is busy the queued message prints the old (unset) level / loadpoint, not the requested ones.
- **observed** StopOldMovies compares last frame's and this frame's movie frames by slot, not by frame.
- **observed** OnFinished clears flag 0x100 after restarting / deactivating; SetActive(0) also clears +0x210.
- **observed** Text paths: "<root>Text\<name>_28" (28: the text format version, cf. `*.txt_28`).

## Tests

- Mutants that fail: dropping AddMovie's "added" flag, the "\Text\" skip length, the header version bound (26),
  one remap store, the bool conversion of the load flag.
