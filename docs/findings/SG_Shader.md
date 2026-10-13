# SG\Shaders\SG_Shader.cpp (`0x00171943`–`0x00172A68`)

Source: `src/SG/Shaders/SG_Shader.cpp`, `SG_Shader.h`; 44 PON_FUNCs + 2 compiler-generated deleting
destructors, all VALIDATED. Not reconstructed: `0x00171D47` (`vector<T>::_Xlen`) and `0x00172338`
(the catch block of map `_Buynode`). Config: `config/{names.manual,callee_types,generated_functions,
symbols}.d/SG_Shader.tsv`. Written by an earlier agent, validated and fixed (one test) by the
agent of range `0x00171960`–`0x00175845`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\Shaders\SG_Shader.cpp" in `0x00171960`, `0x00172674`,
  `0x001729A3`. The file starts at `0x00171943` (sgShader's constructor, before the assigned range
  start `0x00171960`): sgWeatherSystem code (RTTI) ends at `0x00171942`. The previous range owns
  everything before `0x00171943`.
- **observed** It ends at `0x00172A68`; `0x00172A69` (`char_traits<char>::find`) starts the Xbox
  manager's translation unit (own header-defined static string `0x002E1D4C`).
- **observed** .data: group word `0x002E1CC4` (1; stand-alone, motion vector and lit/unlit records),
  static string `0x002E1CC8`, type descriptors of sgPixelShaderOverride / sgShaderManager; .bss
  `0x0036788C` (the manager).

## Behaviour

- **observed** `sgShaderManager` (vftable `0x002AEB84`, base suNonCopyable, 0x20 bytes) keeps a
  `vector<sgShaderRecord*>` (index = shader id) and a case-insensitive `map<string, record*>` by class
  name (comparator `suDataSetNameLess` `0x00114857`). Records are 0x68 bytes (id, group pointer,
  class / vertex / pixel shader names, Xbox shader handles, stand-alone flag).
- **observed** `RegisterShader` / `RegisterStandalone` trace "sgShaderManager::RegisterShader() - %s
  has shader ID: %d"; `GetShader` creates the data set by class name and stores the id in it
  (+8); `GetShaderByID(0xFFEEFFEE)` means sgShader_Unlit.
- **observed** The container members without EH frames are shared (identical-code folding) with
  SU_DataSet.cpp's instances; the ones with EH frames exist twice. Mirrored with exact Dinkumware
  layouts (`ShaderRecordVector`, `ShaderMap`).
- **observed** sgPixelShaderOverride (4 bytes): constructor binds a record's pixel shader and switches
  the device's screen shader off (`0x00160E6C(0)`), destructor switches it on and rebinds the screen,
  filter and screen vertex shaders.

## Validation notes

- The pixel shader override's constructor test used the manager as `this`: its vptr store replaced
  the manager's vftable and the original then called through garbage (hang). The manager now lives
  at `0x4E000000`.
- Red-black tree code is tested on a 13-node tree fixture with colours per seed (`tree`).

## Update (coordinator, 2026-10-13)

- `0x00171D47` `vector<T>::_Xlen` is now reconstructed and VALIDATED (noreturn callees end the run;
  the SEH head `fs:[0]` is ignored at such a stop; the thrown object's vftable is compared).
