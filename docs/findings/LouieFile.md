# Louie\LouieFile.cpp (`0x001383B3`–`0x0013C2B1`)

Source: `src/Louie/LouieFile.cpp`, `LouieFile.h` (path from `__FILE__`, used by the loader `0x0013BBCA`). All 176
functions plus the compiler-generated scalar deleting destructor `0x0013C296` VALIDATED (first 25 by the previous
agent, `0x00138B20`–`0x0013C296` in this pass).

## Bounds

- **observed** particleMain.cpp's `.rdata` ends with "PURGE: Particle Engine\n" (`0x002A7A24`); this TU's follows:
  "EFJSGIKCTPD" and the language names (referenced only by its `.data` table `0x002D7F18`, read by `0x00138460`),
  the ScheduleLoadLevel messages, "common\Louie\" (a static string, `.data` `0x002D7F60` length 15 / `0x002D7F64`
  text), the LouieFile strings, the LouieFile vftable (`0x002A8070`) and "Louie" (`0x002A8310`), then integer tables.
  No FLT_EPSILON / FLT_MAX / pi triplet in any Louie TU but LouieManager.cpp (`0x002A9290`).
- **observed** So ScheduleLoadLevel (`0x001383B3`) is this file's first function. It ends with LouieFile's scalar
  deleting destructor (`0x0013C296`–`0x0013C2B1`): the next functions (font page destructor / operator=,
  MapNewButtonIcon `0x0013C32E`) only serve the font code and their .rdata (the button icon tables `0x002A8318`,
  `0x002A8380`, the MapNewButtonIcon messages) follows "Louie", so LouieFont.cpp starts at `0x0013C2B2`; then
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

## The rest of the file (`0x00138B20`–`0x0013C2B1`)

- **observed** Layout of LouieFile (0x2C0, now complete in `LouieFile.h`): messages SUList +0xD4 ("Message Data":
  name, id; "input..." names fill the button map), fonts / texts / materials trees +0x11C / +0x13C / +0x15C
  (resource list elements keyed by position), int / string / float variable SULists +0x17C / +0x19C / +0x1BC
  ("VariableObjID", "Name"; one folded Serialise `0x00138B97`), header version +0x1DC, "Background Color" +0x1E0
  (default 0x7F3F14), current group +0x1EC, texture library +0x1F0, "input messages changed the map" +0x204,
  file id / sub id +0x208 / +0x20C, actor/material map +0x21C ("ActorIDToLMT Map", 100 pairs), load index +0x228,
  symbols tree +0x22C ("Symbol Data", layer groups keyed by their id +0x68, type 1), "LastSymbolSuffix" +0x24C,
  "Document Width/Height" +0x250 / +0x254 (640x480), all four directions +0x258, "File State Flags" +0x25C,
  "MinX/MinY/MaxX/MaxY Safe" +0x260..+0x26C, name +0x270, scenes SU_LinkList +0x274 (layer groups, type 2).
- **observed** LouieLayerGroup (0xD0, LouieKeyframe.cpp): +8 set when the file was read, +0x20 an "active" state
  cleared for every symbol per update, +0x24 type (1 symbol, 2 scene), +0x28 owning file, +0x68 id.
- **observed** Shared tables: load count `0x0030F8E8`, viewport `0x0030F8F0` (created by the first load:
  `new(0xB0) LouieViewport(500, 1000)`, at (1, 1) size, deleted by any ~LouieFile), hooks SUList `0x0030F8F4`
  (Hooks.hok_28, loaded once by `0x0013B266`), text source `0x0030F914` and font source `0x0030F93C` (both cleared
  by `0x0013C154` when a file is destroyed after loads), overlay names `0x0030F960` ("louie_available_overlays").
- **observed** A file's first font / text is localised: "common\Louie\Text\<language>\B<beat>_<part>\
  OverlayText<ext>" from LouieManager_GetSubtitleFile (`0x00138D07`; test levels get beat 15 part 2). Fonts and
  texts already in the shared tables are matched by position, not by name (`0x0013A379`, `0x0013AA66`).
- **observed** Template instances: SUList (SU/SUList.h layout) for messages, int / float / string variables and
  hooks; this file's copies allocate node arrays with `new[]` + count cookie through the eh vector constructor
  iterator at "z:\m3\code\soglo\..\SU\sulist.h" line 111 (blocks line 0x25A), free them through
  compiler-generated vector deleting destructors, and initialise blocks through an out-of-line function
  (AllocNodes, free list, can-grow = !fixed, optional append loop) that SUList.h's bodies inline; appending uses
  an iterator at the tail's next. The hook list's AddBlock inlines it (as SUList.h). SUTree (Louie/LouieTree.h)
  for the resource lists, symbols, the shared fonts, and LouieTextSource's two trees (their Clears and node
  destructors are emitted here); SU_LinkList ("z:/m3/code/SU/su_linklist.h") for scenes and overlay names.
- **observed** Folding: the int and float variable lists share AllocNodes `0x001395A1`, the node constructor
  `0x00138CA5` and vector deleting destructor `0x001392F4`; font and text list nodes share `0x0013A04F`;
  ReleaseAll `0x00138B45` is shared with SX3Player's goal list; tree GetTotalCount / Insert / Find and SUList
  GetAt are other files' folded copies (`0x000A8DC3`, `0x0014769E`, `0x000F7E2F`, `0x000F9233`).

## Quirks (observed)

- LouieActorMaterialMap::Serialise resets the map before writing it, so a written map is empty pairs.
- The overlay and hook loaders do not free their read buffers; a non-zero second argument loops forever.
- Load returns 0 without deleting a serialiser it created when the header is too new or the layer group fails.
- Read files get int variables 0 before reading but float variables 0.0 after reading.
- ~LouieFile deletes the texture library only for sub id 0 (the default -1 leaks it) and frees the shared font /
  text tables whenever files were loaded, even if other files still use them.
- SerialiseSymbols switches back to the default heap (-1) even when it did not switch to heap 0.

## Tests

- `use=` fixtures build trees for the executed iterator (Begin `0x0013C5D0`, Next `0x0013FFAC`,
  SUTreeNode::Next `0x00117848`); recursion into the function under test (tree Clear / Grow, list AddBlock /
  destructors) is bounded by poking the next block's fields; GetFreeNode loops get a free node from the stubbed
  AddBlock / Grow with `out=...:ecx@0x14` / `ecx@0x10`; the loader's header version comes from
  `out=0x001186F6:ecx@0x34`.
- A virtual call through a vptr read from unpoked memory (an empty tree's NULL node) goes to an unknown target
  whose stub cannot pop the callee-cleaned arguments; the reconstruction (ESP-relative locals) then loops while
  the original (EBP frame) returns. The resource serialiser tests keep the trees non-empty and poke vftables.
- Helper bodies must be `__forceinline`: a plain `inline` template body was not inlined and the reconstruction
  then called it as an external function (timeout).
