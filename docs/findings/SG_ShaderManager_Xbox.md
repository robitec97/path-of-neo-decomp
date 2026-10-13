# SG\Shaders\SG_ShaderManager_Xbox.cpp (`0x00172A69`–`0x001732E7`, file name hypothesis)

Source: `src/SG/Shaders/SG_ShaderManager_Xbox.cpp` (class in `SG_Shader.h`); 21 PON_FUNCs + the
deleting destructor `0x00172C63`, all VALIDATED. Config: `config/{names.manual,custom_conventions,
generated_functions,symbols}.d/SG_ShaderManager_Xbox.tsv`. Shared header changed by the earlier
agent: `src/SU/DkString.h` (declarations of the std::string members instantiated here; additive).

## Bounds

- **observed** A translation unit of its own: header-defined static string `0x002E1D4C` between
  SG_Shader.cpp's (`0x002E1CC8`) and SG_ShaderUtility.cpp's (`0x002E1D88`). No `__FILE__`.
- **inferred** SG\Shaders files are linked in name order (SG_Shader, ?, SG_ShaderUtility,
  SG_Shader_*); the class sgShaderManager_Xbox (RTTI) suggests SG_ShaderManager_Xbox.cpp (hypothesis).
- **observed** It ends at `0x001732E7`; `0x001732E8` is sgShaderUtility's constructor.

## Behaviour

- **observed** `sgShaderManager_Xbox` (vftable `0x002AEBE0`) loads every record's vertex shader
  ("Shaders\<name>.xvu", microcode kept in the record) and pixel shader ("Shaders\<name>.xpu",
  `D3DDevice_CreatePixelShader` from +4 of the file); with `0x00367890` set it loads the .vsh / .psh
  sources and assembles them with `XGAssembleShader` (flags 0x800 when ".vsh" is found at a position
  other than 0, else 0x400), includes resolved by `sgSASM_ResolverCallbackFunction`.
- **observed** `sgParseVertexDeclaration` (`0x00172B05`) fills 16 register elements from D3DVSD tokens;
  `sgGetVertexDataTypeSize` (`0x00172A82`) takes its argument in EAX (/GL).
- **observed** Original slips: the resolver's "failed to load %s" trace passes the std::string by
  value; the declaration parser checks neither the stream (0–15, written into a 4-entry local array:
  beyond 3 it overwrites the caller's frame) nor the register (0–31 into 16 elements).

## Validation notes (fixes made when resuming)

- `operator+` returns into the caller's object, which is never default-constructed: the loaders use
  raw storage (`DkStringStorage`) and explicit destruction, and `LoadVertexShader` assigns from the
  pointer `operator+` returns (EAX), as the original does.
- `~sgShaderManager_Xbox` needed `{ ; }` to keep the vptr store; `find` runs its memchr helper for
  real; `append`'s too-long case uses size 0xFFFFFFF8 and count 8 so the copy after the (stubbed,
  throwing) `_Xlen` stays small; the parser's test keeps streams in 0–3.
