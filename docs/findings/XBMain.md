# XBMain.cpp (hypothesis), `0x001563F8`–`0x0015672C` (+ main `0x0015672D`)

Source: `src/unknown/XBMain.{h,cpp}` (file name unknown; probably `Matrix\xbox\Code\General`).
All 5 functions VALIDATED (`Initialize`, `XB_PrintMemoryStatus`, `XB_DebugPrintf`,
`XB_InitDiskMan`, `main`).

## Bounds

- **observed** `.rdata` `0x002AC314`–`0x002AC5E3` holds Initialize's and main's messages and the
  2^-20 float; the next unit's SSE constant block starts at `0x002AC5E4`. `.data`: header string
  `0x002D89B8` (5th atexit thunk after MeshMender), heap sizes `0x002D89D8`/`0x002D89DC` (and an
  unreferenced float table `0x002D89E0`–`0x002D8A44`). Its dynamic initializers construct the
  resource bundle `0x00310308` (constructor `0x00156D4B`, XBResource.cpp) and the fonts
  `0x00310330`/`0x003102DC` (XBFont.cpp).
- **inferred** The std::map instance at `0x00156585`–`0x00156699` lies between `XB_DebugPrintf` and
  `XB_InitDiskMan` but only the next unit (and SG code at `0x0016Dxxx`) uses it; it is
  reconstructed in XBUtil.cpp (template code placed among this unit's functions).

## Contents

- **observed** `main` (`0x0015672D`, the CRT's main-thread routine calls it): records the main
  thread, memory report, ADMAN heap (0x674000) and disk manager, Platform_Init(1), heaps 2 (video,
  0x79F800, 0x100 blocks) and 1 (stream data, 0x23C3460), Initialize (data sets, graphics device,
  "D:\Resources.xpr" with 6 resources, two fonts, the async loader thread), memory card, pads, wad
  file, XBRender_Init(2), a magenta clear colour, then an endless loop of XBInput_Update +
  SX2Game_Frame. It stores Platform_Init, XBInput_Init, Render_Init and XBRender_Init in the
  platform interface.
- **observed** `XB_DebugPrintf` formats into a stack buffer and drops it (output compiled out); the
  memory report has a twin in XBFile.cpp (`0x001575B6`).

## Harness notes

- `main` never returns: `config/noreturn.d/XBMain.tsv` lists `SX2Game_Frame` (only called there)
  so the run ends at the first frame. This is a test device, not a claim about SX2Game_Frame.
- **limitation** Mutating the third/fourth argument of `SXAlloc_InitHeap` in `main` is not
  detected: the push counter gives that call two words (its cleanup is merged into a later
  `add esp, 0x18` together with RimTrace's), although the callee reads four.
