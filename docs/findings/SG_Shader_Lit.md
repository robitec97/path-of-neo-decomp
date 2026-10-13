# SG\Shaders\SG_Shader_Lit.cpp (`0x00174321`–`0x00174344`, file name hypothesis)

Source: `src/SG/Shaders/SG_Shader_Lit.cpp`; 2 constructors, VALIDATED. Config:
`config/{names.manual,symbols}.d/SG_Shader_Lit.tsv`.

- **observed** sgShader_Lit / sgShader_Unlit (RTTI) constructors; both classes keep the empty slot 2
  `0x00023ECD`. The translation unit's .data `0x002E2014`–`0x002E202F` ("SG_Shader_Lighting" pixel
  shader name, never registered; the Unlit and Lit programs) precedes its static string `0x002E2030`
  and the two type descriptors.
- **hypothesis** File name: SG_Shader_Lit.cpp or SG_Shader_Lighting.cpp (both sort between the
  background shaders and SG_Shader_MotionVector.cpp).
- **observed** Registered by `0x00175846` with SG_Shader.cpp's group word `0x002E1CC4`;
  `sgShaderManager::GetShaderByID(0xFFEEFFEE)` reads the Unlit id `0x002E2018`.
