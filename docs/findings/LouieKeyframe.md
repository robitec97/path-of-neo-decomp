# Louie\LouieKeyframe.cpp (`0x0013EF94`–`0x001446BF`)

Source: `src/Louie/LouieKeyframe.cpp`, `LouieKeyframe.h` (path from `__FILE__`, used from `0x00140161` to
`0x0014420D`, lines 93 – 0xFB7). All 233 functions VALIDATED.

## Bounds

- **observed** LouieHooks.cpp's `.rdata` is one message (`0x002A85E0`); this file's starts with the Quad and
  Line render object vftables (`0x002A8618`, `0x002A8624`, constructed here at `0x0013EFDC` / `0x0013EFF5`), the
  command serialiser labels, the command vftables, "z:\m3\code\su\SUList.h", `__FILE__` (`0x002A8EB4`), and ends
  with "Begin Keyframe" (`0x002A9280`, used by the last function `0x0014448A`). LouieManager.cpp's `.rdata`
  (FLT_EPSILON … `0x002A9294`) and code (`0x001446C0`) follow. One translation unit: the render object helpers
  at the start (`GetPosition` / `GetSize`, Quad / Line constructors, the level-0x13 test) sit before the first
  `.rdata` user and are only used by this file's code and its callers.

## Classes (layouts from constructors and serialiser labels)

- **observed** LouieLayerGroupContext (RTTI base of LouieLayerGroup, 0x24): time in ms (-1: restart), "MaxNumKeyframes"
  (100), the current keyframe (+8, 1; LouieFile.h's `m_loaded`), "KeyframesPerSecond" (30), stopped flag +0x18
  (Stop / Continue commands), pending jump +0x1C (-1), "updated this frame" +0x20. Objects that embed a symbol's
  timeline keep a copy (+0x28); the copy assignment is folded with `SkMat3_Copy` (`0x000676F4`, 9 dwords).
- **observed** LouieLayerGroup (0xD0) after the context: type +0x24, owning file +0x28, bounds +0x2C (min 1000 / max
  0 when empty; `LouieBounds`, same struct as LouieViewport.h's), layer tree +0x3C (layers by position, out-of-line
  tree constructor `0x001431F6`), first layer +0x5C, "NextLayerID" +0x60, "Name" +0x64, "ID" +0x68 (a running
  count `0x0030F978`), the group's own render object +0x6C, the objects embedding it +0x70 (SUList of pointers),
  "Tab Order" +0x90, "Key Map" +0x94 (4 bytes: next tab per direction), current tab +0x98, tab tree +0x9C
  (embedded timelines with a tab order, keyed by it), frame labels +0xBC (SU_LinkList, "LouieFrameLabel"),
  link count +0xCC (s16).
- **observed** LouieLayer (0x38): keyframe tree (pointer payloads) +0, "ID" +0x20 (= position), group +0x24, "Name",
  "TreeDepth", "TimelineGridRow", "LayerFlags" +0x34 (1 visible; 4 sets blit flag 1 when written).
- **observed** LouieKeyframe (0x78, `new` at line 0x896): "Idx" +0, layer +4, command list +8, "Tween" +0x28, object
  tree +0x2C (by id; out-of-line tree constructor `0x00141943`), message handlers +0x4C (SUList of {"MessageID",
  command list}), byte +0x6C, "Sound ID" +0x70 (version > 18), "FrameLabel" +0x74 (version > 19).
- **observed** LouieKeyframeObject (0x4C): "ID", render object +4 (types 1 quad (0x84 bytes), 2 blit, 3 text, 4 line),
  "BoundsX/Y/Z", "MaterialListsIdx", group +0x1C, embedded timeline +0x20 (found once by "Embedded Timeline ID"
  +0x24 through `LouieFile::FindSymbol`), context +0x28.
- **observed** 28 command classes (RTTI; vftable slots Execute(keyframe, file, group, list, flag) / Serialise /
  deleting destructor). Factory ids (`0x00143777`, `new` lines 0x16F–0x25B in source order 6, 8, 4, 5, 0, 2, 1, 9,
  10, 11, 7, 3, 12–24): 0 Load Font, 1 Load Text, 2 Load Material, 3 Stop, 4 Goto, 5 Int Conditional, 6 Call Hook,
  7 Set Variable Object Int, 8 Continue, 9 Quit, 10 Remove Object, 11 Set Text, 12 Change Material, 13 Set
  Variable Object String, 14 / 15 Set X / Y Position, 16 Set Position, 17 Call Message, 18 Random Number, 19 Set
  Alpha, 20 Play Sound, 21 Set Variable Object Float, 22 SetObjectSize, 23 Set Text Formatting, 24 LinkFile.
  The base constructor sets the type to -1; small commands have inline constructors and copies, the others
  out-of-line ones (`0x00140282`–`0x00140398`, `0x0014327D`).

## Behaviour

- **observed** Timing: each update adds 33 ms; a keyframe lasts 33.333 ms (`0x002A8F40`, i.e. 30 per second
  whatever "KeyframesPerSecond" says; that value only times tweens). A restart or jump computes the time from
  the keyframe. At the last keyframe the pass ends (`0x00141A5F`): a playing file (+0x1E4 = 2) restarts the
  timeline, otherwise the file state becomes 1.
- **observed** Commands run only while the file plays (+0x1E4 == 2); flag 1 (message handlers) skips Stop /
  Continue / Quit / Goto / position / material commands. Goto types: 1 frame label (looked up once), 2 int
  variable, 3 next, 4 previous, else the index; a group id other than -1 becomes the file's pending group.
  Int Conditional types 0–4 compare an int variable with a value (<, <=, ==, >, >=), 5–9 with the current
  keyframe; files up to version 5 used 3, 4, 5, 6 for 4, 3, 8, 7. Change Material: 1 path from a string
  variable, 2 id from an int variable, else the stored id; it goes into the CRC field when set, else the index.
  Random Number draws 1..5 from a shuffled deck without repeats (`0x002D8050`), else `rand() % range + start`
  (an empty range counts 100).
- **observed** Call Hook (`0x00140B07`) maps the hook's id (the hook list `0x0030F8F4`) to 64 functions (ids 43–48 do
  nothing): pause menu restart, save manager hooks, LouieHooks.cpp hooks, the reticle (with the file's bounds
  size), weapon selector icons, viewport +0x4C0, player controller lock / unlock (`0x0015602C`
  "siLockPlayerController_Xbox", `0x001560CE`), the language option, two hooks of this file (save slot state,
  manager byte +0x25).
- **observed** Focus between embedded timelines (`0x0014231D`): the file's direction messages (button map entries
  16–19) pick the next tab from the focused group's key map bytes (2, 3, 0, 1), wrapping; the old focus goes to
  keyframe 1, the new to keyframe 2.
- **observed** Rendering (`0x00141D69`): objects of visible layers are copied into a local blit / text object, tweened
  towards the object with the same id on the next keyframe (by keyframe while the file state is 0, else by
  time), then added to the viewport, or drawn through their embedded timeline placed inside the copy.

## Quirks (observed)

- Rendering an object that is neither blit nor text reuses the previous object's copy (uninitialised for the
  first object); embedded timelines are placed with the drawing group's own object and bounds, not theirs.
- `LouieKeyframeObject::DeleteObject` deletes blit / text / line objects only: quads leak.
- Remove Object does not check that the id exists (a missing id dereferences NULL).
- A layer group serialises its layers only when reading; `LouieLayer::Serialise` in write mode writes no
  keyframes and returns FALSE. `LouieKeyframe::Serialise` returns FALSE before "End Keyframe" on a failing part.
- `LouieKeyframeObject::Serialise` calls `IsReading` and ignores the result; files before version 7 embed a whole
  layer group per object, read into a local group and dropped.
- `0x0014145D` walks a keyframe's objects without doing anything (its body is empty in this build), and the
  layer group's "Stop" (`0x0014241A`) only calls it.
- A Goto with an empty label warns and jumps to keyframe 1.

## Folding

- `0x00140377` copy assignment of Random Number / Set Text / SetObjectSize; `0x0013F8DF` deleting destructor of
  every command without members to destroy, `0x0014042C` their destructor; `0x0009C255` (`ret 0x14`) Execute of
  the three Load commands; `0x00146173` (`return TRUE`) Serialise of Quit / Stop; `0x0013FFC9` AllocNodes of the
  pointer trees (keyframes, tabs, LouieViewport.cpp's render objects); `0x0014008B` AllocNodes of both pointer
  lists; the int-keyed tree code of other files (`0x0014769E` Insert, `0x000F7E2F` Find, `0x000A8DC3`
  GetTotalCount, `0x00148366` AddBlock, `0x001483A3` ReleaseAll).

## Headers changed (additive)

- `LouieFile.h`: LouieLayerGroupContext / LouieLayerGroup fields (replacing padding; `m_loaded`, `m_20`, `m_type`,
  `m_owner`, `m_id` keep their names and offsets), LouieBounds, LouieLayerTree, new LouieLayerGroup members,
  `LouieViewport::AddObject` (`0x00148589`), the `LouieTree<LouieLayer>::Clear` specialization declaration.
- `LouieRenderObject.h`: LouieRenderObjectQuad constructor; LouieRenderObjectLine constructor, CopyLine and its four
  fields (size 0x54). `LouieTree.h`: `LouieTextIter::Last` (`0x0013FF94`) and `Remove` (`0x001406E7`).

## Tests

- A virtual call that reaches the function under test through its own vftable (Quit's recursion) runs the
  original but a stub in the reconstruction: the test gives `this` the Stop vftable instead.
- /GL callees that keep ECX / EDX run for real: `0x0013F4F4` (SetX / SetY constructors), `0x0013FC5D` (object
  constructor), `0x0013FBEE` (keyframe serialiser), `0x00145EEF`.
- Loops that only advance through a callee (`LouieTextIter::Remove`) need it executed; IsReading / IsWriting run
  on a poked stream flag where both are read (`0x00143D7A`), so uninitialised locals stay unused.
