# SG\Shaders\SG_Shader_Background.cpp (`0x001733F8`–`0x00174320`, file name hypothesis)

Source: `src/SG/Shaders/SG_Shader_Background.cpp`; 24 functions, all VALIDATED. Config:
`config/{names.manual,symbols}.d/SG_Shader_Background.tsv`. Shared headers changed (additive):
`SU_DataSet_Registration.h` (`sgShader_Background_Lit::SetupLighting`), `SG_ShaderDevice.h` (device
slots 9, 10, 37, 38, 42, 47 and 7 named instead of placeholders).

## Bounds and data

- **observed** One translation unit for the whole sgShader_Background family (RTTI), including
  BackgroundCodeVision and Background_ProjectedVertex: one header-defined static string
  (`0x002E1E70`) between the programs (`0x002E1DB0`–`0x002E1E6C`) and the constants / type
  descriptors (`0x002E1E8C`–`0x002E1FD7`). Next code: sgShader_Lit's constructor `0x00174321`.
- **inferred** The file starts with out-of-line copies of inline code used only here (`0x001733F8`
  Vec4 `!=`, `0x00173440` / `0x00173456` / `0x001735F0` implicit constructors of constant blocks).
- **observed** After it, `0x002E1FD8`–`0x002E1FF7` (Multiply4X, Subtract4X, ColorAlpha,
  SX3LayerMaterial pixel shader programs) end with a static string (`0x002E1FF8`) of a data-only
  translation unit (no code between `0x00174320` and `0x00174321`).
- .bss `0x00367898`–`0x0036799F`: the current object (`0x0036789C`, matrix at +0, light link +0x64,
  header +0x7C), the pass-5 object, the codevision values, vertex constants c0–c2 (`0x00367914`),
  function-local statics (guards `0x00367984`, `0x0036799C`), the projected vertex angles.

## Behaviour

- **observed** Slot 2 is "UploadDataSet" (trace "sgShader_Background::UploadDataSet() - No SG object
  header found"): stream 1 = the object's vertex buffer, c1 = (0.6 / texture width, -0.6 / height)
  (x87, unsigned), c0–c2 uploaded, pixel c0 = material texture offset / scale.
- **observed** Lit (`0x00173618`, a non-virtual method called by Lit's and NM_Pass0's slot 2): three
  directional lights at distance 10000 in fixed directions (angles 0.5 and 1.0 rad; cos rounded to
  float, sin unrounded), transformed by the inverse object matrix (the alternative object in render
  pass 5), black colours and white ambient (statics), camera position, specular (c, b - a, a) from
  `sgMaterial_GetSpecular` (zero in pass 5) -> vertex c3–c11; pixel c0–c4.
- **observed** NM_Pass1 / NM_Specular: light position and attenuation (-1/(far-near),
  near/(far-near)+1); NM_Specular does not call the base slot 2, its light colour is bytes *
  min(intensity `0x002EF5E4`, 1) / 765. ShadowReceiver: the shadow manager's matrix, light position
  (w = 50000) and range. CodeVision: two scaled axes and a time (`0x0015E5DD`), stage 0 addressing.
  ProjectedVertex: a static point rotated by two angles that advance 0.06 degrees per call.
- **observed** Original slips: NM_Pass1 leaves c5/c6.xy unset without a light (and c6.w always);
  NM_Specular never sets c3.zw; CodeVision uploads nine registers from a three-register block.
- **observed** Unlit and ShadowCaster share slot 2 `0x001735EB`; Lit and NM_Pass0 share `0x00173B84`;
  DOF uses the empty `0x00023ECD`; DepthOnly the base's.

## Validation notes / harness limitations

- A test run starts with what the previous run left on the stack (the stack is not cleared between
  seeds / functions): the uploads that read unset words are run on a cleared stack (fixture
  `clean`, pokes of zeros below `0x7F0F0000`); CodeVision's unset tail is modelled as an unset part
  of a local struct.
- The shadow map's virtual slot 1 needs a stand-in with the same `ret 4` (an unknown target's stub
  pops nothing). Double rounding of the x87 divisions in slot 2 is not observable with the tested
  sizes (mutants rounding once pass).
