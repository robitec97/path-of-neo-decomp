## SG\SG_SXBackgroundObject.cpp (`0x0016D3EB`–`0x0016E2D9`, `src/SG/SG_SXBackgroundObject.cpp`, `.h`)

- **observed** Bounds: the file path string (`0x002AE320`) and the sgBackgroundObject vftable
  (`0x002AE31C`) follow the sgObjectHeader strings ("Vertex Data End".."sgObjectHeader") and vftable
  (`0x002AE2EC`); the sgObjectHeader code (`0x0016D3EB`..) is assigned to this file (hypothesis: it
  could be SG_SXBackground.cpp's tail). BSS `0x003415A8` (20000 strip indices). SG_SXChar_Export.cpp
  starts at `0x0016E2DA` (also a hypothesis).
- **observed** sgObjectHeader (0x9C bytes): vftable, the object's colour vertex buffer (+4, reference
  counted), "SectionAndObjectID" (+8) and a 0x90-byte light set (three positions, three colours,
  ambient) cleared by the constructor. sgBackgroundObject (0x20 bytes): a vector of sgMesh elements,
  a lod array, "Lod Count", "MasterID".
- **observed** Two ways to make them: from a cluster file (SG_LoadClusterBackground, "SG Geometry":
  instance headers and master objects placed in the resource block with the out-of-line placement new
  `0x0016AA57`, meshes with their vertex / index buffers from the file), or from the level geometry
  (sgProcessMasterObject: one vertex buffer of format 0x10045 from the group's positions, normals and
  texture coordinates, packed where the buffer wants them, and one sgMesh per element whose strips are
  joined into one strip with degenerate triangles).
- **original bug** sgProcessMasterObject gets its index buffers from `0x000187A3`, the folded `return 0`
  function, and then calls Lock through it: an element with strips dereferences NULL in this build (the
  index buffer creation of the platform was apparently stubbed out; the path must be unused).
- **original quirk** `_stricmp(name, "B10_BB_StairR_")` is called and ignored (a debugging leftover);
  "Master Count" is always written as 0; the loaders 0x0016D588 / 0x0016DA05 / 0x0016E162 are
  unoptimised code (they rewrite the counts inside their loops).
- **reconstruction** clang drops MSVC's NULL test of a constructed object when the result is
  dereferenced right after (sgBackgroundObject::Serialise stores the material id): an empty asm on
  the pointer keeps it. config/stub_stack_bytes.d: the serialiser's Seek / Tell thunks (`0x000A8DB3`
  pops 8, `0x000A8DBB` 0); the two deleting destructors are generated functions.
- **harness** sgProcessMasterObject's recursive call (lods) runs for real, so the test's lod is a group
  without vertices.
- **complete** 21 PON_FUNCs and 2 generated functions VALIDATED.
