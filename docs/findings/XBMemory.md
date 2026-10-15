# XBMemory.cpp (hypothesis), `0x00156585`–`0x00156699`, `0x00156841`–`0x00156D4A`

Source: `src/unknown/XBMemory.{h,cpp}`. All 22 functions VALIDATED.

## Bounds and name

- **observed** The unit's header std::string is `0x002D8A48` (atexit thunk `0x0021B68F`, after
  XBMain.cpp's `0x002D89B8`); its dynamic initializers construct the global `0x0031031C`
  (constructor `0x00156B69`, destructor `0x00156B7F`) and come before suTimer `0x003126BC`. Its
  `.rdata` starts with SSE constants (`0x002AC5E4`–`0x002AC70F`: pi, pi/2, ±1, 0.5, 1.5, sign/abs
  masks, FLT_MIN, inf, polynomial coefficients; `.data` pointers to them at `0x002D8A70`.. are not
  referenced by code), then the SetXboxGameRegion messages; XBResource.cpp's strings follow.
- **inferred** The SG code at `0x0016D2D3` allocates "XBStaticMemory" with the file name
  "../Code/General/XBMemory.h", constructs it with `0x00156C6E` and keeps it in the global's map:
  the block pool / static memory classes and the global belong to XBMemory.h/.cpp
  (**hypothesis** for the file name; directory `Matrix\xbox\Code\General` like XBResource.cpp).
  SetXboxGameRegion / SetXboxLanguage and `XB_HasDebugSettings` share the unit (their strings sit
  in its `.rdata` run).
- **inferred** The std::map<u32, u32> instance (`0x00156585`–`0x00156699`) lies among XBMain.cpp's
  functions, but only this unit and the SG code use it (template code emitted with XBMain.cpp's
  functions); reconstructed here.

## Contents

- **observed** `XBMap`: VC7.1 `_Tree` with 0x18-byte nodes (key and value words, colour `+0x14`,
  isnil `+0x15`); `0x00156841` is `_Init` (the tree constructor's body, inline in the global's
  constructor; it does not return `this`). erase(where) throws out_of_range on end().
- **observed** `XBBlockPool` (0x20 bytes; XBBufferAllocator.cpp's two pools): fixed-size blocks in
  a reserved range, a free list, pages committed on demand (`MEM_COMMIT | MEM_NOZERO`). Quirk:
  `Reset` decommits only `m_blockSize` bytes from the base.
- **observed** `XBStaticMemory` (0x20 bytes: a pointer vector, reserved base, size): reserves the
  range in the constructor, decommits it in `Reset`, releases it in the destructor.
- **observed** SetXboxGameRegion: region 1 → 1 (North America), 2 → 7 (Japan), 4 → 4 (Europe) in
  `0x002EEC58`. SetXboxLanguage: only in region 4 the console language is used (English 0,
  French 1, Spanish 3, German 4, Italian 5; others 0), stored in `0x002EF59C` and `0x002EF5A0`.

## Harness notes

- An executed callee with an `__EH_prolog` frame (erase(where) run under `execute=` from the range
  erase) stops at an int3 in the emulator (both builds alike); the range erase's test stubs it.
  (2026-10-15, harness agent: the int3 was the kernel import RtlInitializeCriticalSection reached
  through `operator delete` / SXAlloc_Free; a kernel import named in the spec's `stub=` (e.g.
  `stub=0x80000123:0 stub=0x80000115:0 stub=0x80000126:0` for the critical sections) is now
  stubbed inside executed callees. With random heap memory the executed allocator still calls
  through garbage pointers; `shallow=0x00156866` runs erase(where)'s own body and validates.)
