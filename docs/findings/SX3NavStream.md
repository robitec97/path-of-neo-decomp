## Streamed nav data loader (`0x0014FF4C`–`0x00150485`, `src/unknown/SX3NavStream.cpp`)

- **observed** Bounds: follows SX3ResourceManager.cpp (its .rdata ends with
  "RESMAN: [RELOAD]\n"); this file's .rdata holds the nav messages from "SIZE DONT
  MATCH IN NAV TABLE\n..." (`0x002AB9AC`) to "ERROR LOADING NAVMESH - COULD NOT
  FIND MASTER OBJECT" (`0x002ABB48`), right before MeshMender's CanSmooth*Checker
  vftables (`0x002ABB84`); .data `0x002D878C`.. (chunk handler tables), BSS
  `0x0030FE00`–`0x0030FF57`. MeshMender.cpp starts at `0x00150486` (a Vec3 "less"
  used by its std::map). File name and directory are hypotheses.
- **observed** Streamed blocks are chunk sequences {tag1, tag2, size, word,
  data}; handlers are looked up by the two tags in 16-byte tables
  ('REFS____': pointer relocation against the block base `0x0030FF34`;
  'NAVMAN__': Nav_Load; 'NAVMESH_' → `0x0016AA57`, platform code); a handler
  returns the bytes used, -1 aborts.
- **observed** NavData (0x32C4 bytes): 48 mesh pointers, a 48x48 portal
  connection table (dwords), a 48x48 mesh connection table (bytes), 128 portal
  entries, 192 trigger handles (made pointers by Nav_Load) and the mesh count.
  Meshes refer to a zone (id → the zone's +4) and a geometry group (id →
  pointer). Nav_Validate compares everything with the generated data
  (g_navMeshes `0x00300830`, SX3NavMesh code) and only prints.
- **original quirk** NavGeometry_FindTrigger searches the first zone's triggers
  once per zone (the zone pointer never advances), so triggers of other zones
  are never found.
- **complete** 10 functions VALIDATED.
