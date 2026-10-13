# SG\Shaders\SG_Shader_Screen.cpp (`0x001761C8`–`0x001766DD`, file name hypothesis)

Source: `src/SG/Shaders/SG_Shader_Screen.cpp`, shared with the skeleton file:
`SG_ShaderPrograms.h` (program globals as X-macro lists), `SG_ShaderDevice.h` (device, D3D).
16 functions, all VALIDATED. Config: `config/{names.manual,symbols}.d/SG_Shader_Screen.tsv`.

## Bounds and data

- **observed** Classes: sgShader_Screen and its derived classes (RTTI); .data `0x002E22FC`–
  `0x002E243B` (group word, program ids/names, filter/colour constants, the type descriptors of
  NeovisionScreenCopy and TechnicolorScreenCopy), .bss `0x00367D50`/`0x00367D60`. The vftables of
  most classes are in SU_DataSet.cpp's .rdata (emitted with the creators).
- **inferred** File name from the class family and its data set name "SG_Shader_Screen".
- **observed** Program globals: id (0xFFFFB000 until registered), class name pointer, then
  vertex/pixel shader name pointers in a per-class order; PossessionTextureBlender's class name
  pointer is "sgShader_ScreenColorSaturation" (original slip).

## Behaviour

- **observed** Slot 2 (`vf02`) sets the device up: Screen: cull off, vertex constants 0-1 =
  (1,0,0,0), (viewport right, bottom, 0, 0) (the results of `0x00160323` are unused). Derived ones
  call it first, then: ColorConvert pixel 0 = (1,1,1,1); ColorSaturation pixel 0 = (0.299, 0.587,
  0.114, saturation); DOF vertex 2-3 = (viewport size, 1, 1), (stage 1 texture size, 1, 1);
  SXColorControl pixel 0-2 = max(A - B/2, 0), -min(A - B/2, 0), (B + 1)/4; Filter vertex 2-5 =
  tap offsets, pixel 0-3 = tap weights. DepthMap, Screen_NormalMap_Pass2 and
  TechnicolorScreenCopy share one body (`0x00176463`: jmp Screen's).
- **observed** `0x00176337` builds a 4-register constant block with the eh vector constructor
  iterator (4 x Vec4, empty constructor `0x000FA33B`): hypothesis an implicit constructor.

## Validation notes

- The device fixture uses the real sgGraphicsDevice_Xbox vftable; the viewport/texture getters and
  the D3D constant setters (`0x00160E3F`, `0x0021F2F0`, `0x0021F3F0`, `0x0021D570` ...) run for
  real with poked push-buffer pointers, so the constants are compared where they land (vertex
  shadow table `0x0022ADA0`, push buffer, D3D device). Pixel constants are packed to 8 bits by
  D3D: mutants that only change the sign of a zero there are not observable.
- Spec pitfall: `use=a,b` expands only `a`; write `use=a use=b`.
