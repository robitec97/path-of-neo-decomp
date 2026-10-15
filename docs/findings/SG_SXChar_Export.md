## SG\SG_SXChar_Export.cpp (`0x0016E2DA`–`0x0016F100`, `src/SG/SG_SXChar_Export.cpp`)

- **observed** Bounds: the start is a hypothesis (0x0016E2DA deletes the model of an actor's data;
  the functions after it use this file's BSS `0x0034B1E8`–`0x0034B2FC`); .rdata from the
  sgActorElement / sgRenderObject vftables (`0x002AE4E0`, `0x002AE4FC`) and the serialiser labels to
  the file path (`0x002AE5A8`). SG_SXPrim's code (SX3Primitive's vftable reset) follows at `0x0016F101`.
- **observed** An actor model is an sgRenderObject (vftable: deleting destructor, Serialise, Draw,
  DrawSkinned, AddElement; a vector of sgActorElements and one of vertex buffers; allocated as 0x68
  bytes, reserved as 0xD0 in a resource block) of sgActorElements (sgMesh + patch index, bones per
  vertex, a float m_28 = 1). SG_ProcessCharacter builds it from the exported patches: one skinned
  vertex buffer per patch (positions with w = the first bone's matrix register (bone / 4) * 3 - 50,
  normals, uv, two float4 weight streams of {register, weight}) and one element per material group of
  the patch's strip stream (strips joined with degenerate triangles; materials with layer flag 0x100
  go through sgMesh's tangent frame builder). The vertex data of a model read from a file is
  registered as the object's physical platform object.
- **original bug** The final loop of SG_ProcessCharacter means to keep m_28 for the eye, teeth,
  tongue and mouth materials, but requires a name to equal all four (`== 0 &&` chains), so every
  element's m_28 is cleared; it also indexes the elements by patch.
- **original bug** SG_DrawActorPatch's debug pass draws through a NULL lod-2 patch when the actor has
  none but is loaded. Index buffers again come from the folded `return 0` function (`0x000187A3`).
- **observed** /GL conventions (config/custom_conventions.d): SG_DrawActorPatch takes the actor in EDI,
  SG_WeightUnits its count in EAX (and its caller keeps ECX / EDX across the call).
- **reconstruction** SG_BuildActorVertices calls SG_WeightUnits through a `regparm(1)` declaration
  with the count both in EAX and on the stack, so that the callee can run for real (`execute=`, its
  caller depends on ECX / EDX surviving) and the harness compares the stacked copy with the original's
  EAX. Float copies that the original makes with fld / fstp go through x87 (a signalling NaN is
  quieted alike). sgBoneMatrixIndex returns an unrounded x87 value (fild).
- **harness** Calls through a garbage vftable (a NULL object read from page 0) break the
  reconstruction's stack while the original's ebp frame survives: SG_ProcessCharacter's test puts
  sgRenderObject's vftable at address 0, other tests avoid NULL objects there. The strcmp chain after
  the first equal compare is dead (`dead=`: one name cannot equal "eye" and "teeth").
- **complete** 23 PON_FUNCs and 2 generated functions VALIDATED; the catch block `0x0016EA7B` is
  listed in config/not_functions.d.
