# SG_ShaderRegistration.cpp (`0x00175846`, file name unknown)

Source: `src/unknown/SG_ShaderRegistration.cpp`; 1 function, VALIDATED. Config:
`config/{names.manual,callee_types}.d/SG_ShaderRegistration.tsv`.

## Bounds

- **observed** SG\Shaders\SG_Shader_Reflection.cpp (`__FILE__` in the mgReflectionScene constructor
  `0x0017573A`) ends at `0x00175845`: its last function is mgReflectionScene's deleting destructor
  `0x00175822` (slot 0 of its vftable `0x002AF26C`, stores the vftable, clears `0x00367D0C`). That
  function lies in the range assigned to me but belongs to the previous file.
- **observed** `0x00175846` is the only function before the screen shaders (`0x001761C8`). The
  .data between SG_Shader_Refraction's program (`0x002E22B0`, never registered, no code) and the
  screen shaders' (`0x002E22FC`) holds one translation unit's header-defined static string only
  (`0x002E22E0`, destroyed by `0x0021B978`; every SG\Shaders and XB translation unit has one,
  constant-initialised, with an atexit destructor `0x0021B95A...`, in link order).
- **hypothesis** This function is that data-less translation unit (or the end of
  SG_Shader_Refraction.cpp).

## Behaviour

- **observed** `sgRegisterShaders()` is called last by the sgShaderManager constructor
  (`0x00172938`). It calls `sgShaderManager::RegisterShader` (`0x001729A3`, thiscall on
  `[0x0036788C]`, reloaded per call) 64 times with (class name, vertex shader name, &id, pixel
  shader name, &group), then the stand-alone registration `0x00172674(&id, name, true)` 9 times.
  The names and ids are globals of the shader files' .data (list in `SG_ShaderPrograms.h`).
- **observed** Not registered: Reflection, Refraction, NeovisionScreenCopy, TechnicolorScreenCopy,
  PossessionTextureBlender, ScreenNoTexture, the LitMapped skinned shaders.
