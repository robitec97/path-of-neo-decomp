# SG\Shaders\SG_Shader_MotionVector.cpp (`0x00174345`–`0x00174426`, file name hypothesis)

Source: `src/SG/Shaders/SG_Shader_MotionVector.cpp`; 5 functions, VALIDATED. Config:
`config/names.manual.d/SG_Shader_MotionVector.tsv`.

- **observed** sgShader_MotionVector (RTTI): .data `0x002E2088`–`0x002E20A3` (MotionSampler pixel
  shader, MotionVector program, a changed flag `0x002E209C` that no code reads, scale 0.0625),
  static string `0x002E20A4`, type descriptor. .bss block `0x003679A0` (14 vertex registers: two
  transforms set by index `0x001743C5`, the object matrix set by `0x001743E6`, (0.0625, 0.0625, 1, 1),
  (0, 0, 0, 1)); `0x001743FF` is the implicit constructor of its two-matrix part (static initialiser
  `0x0021A298`).
- **observed** Slot 2 does not use `this`: it completes and uploads the block (inline D3D call, 14
  registers from c0).
- **observed** After it, `0x002E20E4`–`0x002E20EF` (the three normal map pixel shader names used by
  the registration) end with a static string (`0x002E20F0`) of a data-only translation unit (no
  code between `0x00174426` and `0x00174427`).
