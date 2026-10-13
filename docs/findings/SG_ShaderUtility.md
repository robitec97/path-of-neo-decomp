# SG\Shaders\SG_ShaderUtility.cpp (`0x001732E8`–`0x001733F7`)

Source: `src/SG/Shaders/SG_ShaderUtility.cpp`, `SG_ShaderUtility.h`; 3 PON_FUNCs + the deleting
destructor `0x001733DB`, all VALIDATED. Config: `config/{names.manual,generated_functions}.d/
SG_ShaderUtility.tsv`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\Shaders\SG_ShaderUtility.cpp" in `0x001733B2` (allocation
  of the 0x9C-byte object, line 0x1C). `0x001732E8` stores the sgShaderUtility vftable (RTTI); it
  directly follows the Xbox manager's last function.
- **inferred** It ends at `0x001733F7`: `0x001733F8`–`0x0017346E` are out-of-line copies of inline
  vector members / implicit constructors used only by the background shaders (assigned to
  SG_Shader_Background.cpp, as the skeleton file starts the same way). .data: type descriptor
  `0x002E1D68`, static string `0x002E1D88`; .bss `0x00367894` (the instance).
- **observed** Three floats at `0x002E1DA4` (500, 10, 2000) follow the static string and are never
  referenced; they belong to this file or to the background file.

## Behaviour

- **observed** `sgShaderUtility` (vftable `0x002AED00`: deleting destructor only): (1, 0, 0) and
  (0, 0, 0) at +4 / +0x10 after construction; `Update` (`0x0017333F`, called by `0x00157BCA`)
  copies the viewport camera matrix (viewport +0x238) to +0x1C and its inverse to +0x5C, the
  inverse's rotation of (0, 0, 1) (the camera's z axis) to +4 and the camera position (+0x27C) to
  +0x10. The background and skeleton shaders read the position.
- **observed** Created by `0x00160548` (graphics device code).
- Constant vectors used here and elsewhere: `0x002D6FBC` (1,0,0), `0x002D6FC8` (0,1,0), `0x002D6FD4`
  (0,0,1), `0x002D6FE4` (0,0,0,1), `0x0030BFC0` (0,0,0) (declared in `SG_ShaderUtility.h`).
