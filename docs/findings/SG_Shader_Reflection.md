# SG\Shaders\SG_Shader_Reflection.cpp (`0x00174F79`–`0x00175845`)

Source: `src/SG/Shaders/SG_Shader_Reflection.cpp`; 4 PON_FUNCs + the deleting destructor
`0x00175822`, all VALIDATED. Config: `config/{names.manual,symbols,generated_functions}.d/
SG_Shader_Reflection.tsv`.

## Bounds and data

- **observed** `__FILE__` "Z:\M3\Code\SG\Shaders\SG_Shader_Reflection.cpp" in the constructor
  `0x0017573A` (cube texture allocation, line 0xA4); the deleting destructor `0x00175822` (slot 0 of
  vftable `0x002AF26C`) is the last function; `0x00175846` (SG_ShaderRegistration.cpp) follows.
- **inferred** It starts at `0x00174F79`: `0x00174F79` (Blend) and `0x00175100` (Fade) are methods
  of the same object as `0x00175135` (Render).
- **observed** .data `0x002E2250` (the sgShader_Reflection program: never registered, never read),
  static string `0x002E225C`, type descriptor, face scales `0x002E2298`; .bss `0x00367D08` (grey
  flag), `0x00367D09` (disable), `0x00367D0C` (instance). The Refraction program `0x002E22B0`
  belongs to the next (data-only) translation unit.

## Behaviour

- **observed** mgReflectionScene (0x24 bytes, created by SG\MG_Display.cpp `0x0015BAEA`): a 64x64
  texture filled by an mgTextureProcedure_SpecularFalloff (exponent 2) and a 64-texel cube texture
  (4 levels). Render: Fade, then per face clear to (0, 0, 0, 1) and an additive falloff quad of
  size scale (0.65, 0.65, 0.75, 0.55, 0.46, 0.5) in a per-face colour (sky-like warm / cool tints,
  greys with `0x00367D08`). Fade: while time remains, Blend(remaining / 1 s): per face copy of the
  third cube's face, (1 - t) and additive t quads (the second cube's face is fetched but unused).
- **observed** GPU memory labels "GPU: ReflectionScene 1" / "GPU: ReflectionSceneCube" with the
  source lines 0x75 / 0xA2 (`0x00160231`), category 8 (`0x0016025C`).

## Harness limitation

- The colours and quad corners are passed by pointer to the device's quad helper (`0x001606F6`,
  stubbed); the harness compares stub arguments but not the stack data they point to, so those
  values are not verified (running the helper would run the D3D draw path).
