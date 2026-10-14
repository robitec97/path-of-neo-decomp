# SG\SG_GraphicsDevice.cpp (`0x00160213`–`0x00160880`)

Source: `src/SG/SG_GraphicsDevice.cpp`, classes in `src/SG/SG_GraphicsDevice.h` (shared with
SG_GraphicsDevice_Xbox.cpp); 28 functions incl. the generated deleting destructor `0x0016052C`,
all VALIDATED. Config: `config/{names.manual,generated_functions}.d/SG_GraphicsDevice.tsv`.
Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_GraphicsDevice.cpp" (`0x002AD604`) only in
  `sgGraphicsDevice::Create` (`0x00160548`, `new` of 0x2CC bytes at line 0xBF). The file's .rdata
  is `0x002AD458`–`0x002AD733`: four exported constants (0x61, 7, 6, 0x18; read by
  MG_Display.cpp and the Xbox file, so `extern const`), "GPU: Unknown", the TraceDiagnostics
  texts, the `__FILE__`, 16777215.0 and the sgGraphicsDevice vftable `0x002AD634`. .bss
  `0x003282C0`–`0x003282DB`, .data `0x002E1420` (region sizes) before the type descriptor.
- **inferred** The file ends with `sgGraphicsDevice::SetDepthRange` (`0x00160861`): the next
  functions use the Xbox file's .bss (`0x0032C548`–`0x0032C564`, between `0x0032C544` and
  `0x0032C568` of SG_GraphicsDevice_Xbox.cpp).

## Behaviour

- **observed** sgGraphicsDevice (0x80 bytes, base suNonCopyable): five depth ranges at +4
  (near, far, allocation, clip near, clip far; constructed through MSVC's `eh vector
  constructor iterator` with `0x00160213`), the current range +0x68, depth scale +0x6C
  (16777215 = 24-bit depth), current near/far +0x70/+0x74 (0.1 / 1000 initially), in-scene
  byte +0x78, +0x79 = 1, +0x7C = 0 (passed as DrawQuad's DrawPrimitiveUP stride argument,
  which the Xbox device ignores). `s_instance` `0x003282D8` is the global device.
- **observed** `Create` makes the shader manager, the Xbox device, depth ranges 0 (0–0.01,
  1%) and 1 (0.01–10000, 99%), selects range 0 then 1 (slot 53) and makes sgShaderUtility.
  `GetDepthRangeTransform` maps a range into its slice: scale = (allocation / total) ×
  (depth scale / far), offset = (allocations before it) × depth scale − scale × near.
- **observed** `DrawQuad(a, b, colour, u0, v0, u1, v1)` draws a 4-vertex strip (z 0.1, stride
  0x18) in depth range 0; when a ≤ 0.001 and b ≥ 0.999 it draws one triangle twice the size
  instead (`0x001605FD`, a static helper using `s_instance`).
- **observed** GPU memory bookkeeping (free functions): a label + line for the next video
  allocation (`0x00160231`; Init passes a stack buffer, so the label points into a dead frame
  until `sgGpu_ResetLabel`), a region "category" (1 frame, 2 back, 3 depth buffer) and the
  video heap (`0x003282CC`/`D0`); `sgGpu_TakeRegionAddress` = heap + sum of the sizes before
  the region (table `0x002E1420`: 0, 4 × 0x168000, 2 × 0x80000, 0x20000, 0x60000, 0x18000)
  and clears the category.
- **observed** `0x001604AE` is `jmp 0x00023ECD` (the folded empty function): one body for
  several files' forwarders; SwapBackBuffer calls it with (1, "SwapBackBuffer") (profiling
  marker, hypothesis). SG_Material.cpp and SX3Player.cpp call it under other names.
- **observed** Original quirk: TraceDiagnostics prints "Total depth range allocation" as a
  constant 0.0 (nothing is summed).

## Slot names (hypotheses)

Only TraceDiagnostics (RIMTRACE) and SetPixelBlendMode (Xbox warning) are named by strings;
the header lists all 64 slots with what the Xbox implementation does. Slots 14–22 return
constants in the base (0, 0xF, 0, 2, 0.0, 2, false, false, 1.0): read as getters of blend
mode, colour write mask, cull mode, fill mode, depth bias, z function, z write, z enable and
line width (only the fill mode is overridden). Slots 44–46 (empty, 1, 0.0) are taken as
texture getters. The base's pure slots are declared non-pure (never defined): clang makes
the deleting destructor of an abstract class a trap.

## Validation notes

- The vector constructor iterator is called explicitly with the address of the free
  `__thiscall` constructor `sgDepthRange_Construct`.
- `Create`'s null check after `new` is kept by a compiler barrier before `s_instance` is read
  again; the test gives address 0 a vftable so the null case runs alike in both builds.
- Harness limitation: the "Device Range" double of TraceDiagnostics' second RIMTRACE is
  stored with `fstp [esp]` into the area left by `add esp, 0x18`; the harness counts one
  argument word for that call, so the value is not compared (a wrong value passes). It is
  written as the original computes it (x87, 53-bit).
