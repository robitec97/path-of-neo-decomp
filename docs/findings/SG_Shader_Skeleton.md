# SG\Shaders\SG_Shader_Skeleton.cpp (`0x001766DE`–`0x00177A31`, file name hypothesis)

Source: `src/SG/Shaders/SG_Shader_Skeleton.cpp`; 38 functions, all VALIDATED; the catch block
`0x00176BDF` is not reconstructed. Config: `config/{names.manual,symbols,callee_types,
custom_conventions,function_overrides}.d/SG_Shader_Skeleton.tsv`. Shared header changed:
`SU_DataSet_Registration.h` (three non-virtual sgShader_Skeleton methods declared; additive;
SU_DataSet.cpp's 133 functions re-validated).

## Bounds and data

- **observed** .data `0x002E24B4`–`0x002E274B` (programs, constants; `0x002E272C`–`0x002E2748`
  unreferenced tweakables), .bss `0x00367D70`–`0x00368A8B`; static initialisers `0x0021A3BF`,
  `0x0021A3D2`, `0x0021A403` (skin colour = (1,1,1,1), a vector, object matrix = identity).
- **inferred** The file starts with out-of-line copies of inline functions (`0x001766DE` view
  vector, `0x001766F6` actor) and of two implicit constructors (`0x0017670E`, `0x00176772`,
  unoptimised code): all are only used by SetupLighting (`0x0017692E`), which MSVC compiled without
  optimisation (memory loop counters, an inline D3D call testing its constant count at run time).

## Behaviour

- **observed** `Setup(id)` (`0x001770B1`): cull off; part = skin set `0x00374EA8` part
  [render list skin info +0x20] (none: return); bones: if the part's bone is in the skeleton
  instance's mask, that bone's (start, count) range plus the part's extra bones, else all bones
  (count from the skin data, 1 without) and only then SetVertexShader(id); bone constants from
  register -50; vertex 0x41-0x42 = skin colour, (0.6/width, -0.6/height) of texture 0 (x87).
  `LoadBones` (`0x00176FFD`, /GL: EAX start, ECX count) stores 3 transposed rows per bone and
  raises the register count. A NULL skeleton instance with a valid bone faults (as the original).
- **observed** SetupLighting: ambient min((c + 1) * 0.5/255, 1); three lights: colour bytes * 1/255
  (* 1.32 * (1 - min(max(d - near, 0)/(far - near), 1)) with flag 0x100), clamped; direction from
  flag 0x10 (light +0xF8) or 0x0C (normalised light - actor position); view position/vector;
  specular. Its try/catch around the light vector (`catch (...) { continue; }`) is omitted (built
  without exceptions; nothing throws there); the count 1/4 branches are `dead=`.
- **observed** The 2/4-bone classes mostly reuse the 1-bone slot 2 (and program); LitMapped/Lit/Unlit
  2/4-bone overrides are a jmp to the 1-bone one (one body each for 2 and 4). sgShader_2Bone_DepthOnly
  derives from sgShader_1Bone_DOF (RTTI).

## Harness limitations met

- The harness records ECX for calls to `0x00176FFD` (Ghidra takes it for thiscall) although ECX is
  its /GL register argument (already compared as a leading argument): `Setup` puts `count` in ECX
  with an empty asm constraint (behaviour unchanged). A harness fix: skip ECX/EDX for callees
  listed in custom_conventions.
- Nested calls inside `execute=` callees run for real: `rdtsc`-like or custom-convention callees
  must not be executed.
