# SG\SG_MeshDatabase.cpp (`0x00162EAC`–`0x0016529B`)

Source: `src/SG/SG_MeshDatabase.{h,cpp}` (and `src/unknown/SG_RenderElement.h` for the base class);
70 functions incl. the generated deleting destructors `0x00162FE8` (sgMesh) and `0x001640D0`
(sgMeshDatabase), all VALIDATED. Config: `config/{names.manual,generated_functions,callee_types,
function_overrides,not_functions,noreturn}.d/SG_MeshDatabase.tsv`. Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_MeshDatabase.cpp" (`0x002ADADC`) in the tangent builder
  `0x001645D1` (lines 0x58A, 0x649), the last function before SG_MoviePlayer.cpp (`0x0016529C`,
  CRIMovie's constructor).
- **observed** sgMesh's functions (`0x00162EAC`–`0x001634DC`) are interleaved with the vector<u16>
  helpers `0x00162F88`–`0x0016301E`, which only this file's stripper uses (through push_back
  `0x00163779`): sgMesh and sgMeshDatabase are one translation unit (a separate SG_Mesh.cpp would
  have its own copies or none). sgRenderElement's inline slots 2/3 (`0x00162EFA`, `0x00162EFE`) were
  emitted with sgMesh's vftable here.
- **observed** .rdata `0x002ADA00`–`0x002ADAFF` (sgMesh and sgMeshDatabase vftables, the three
  sgStripifyMesh messages, the `__FILE__`), .data `0x002E15D4`–`0x002E15E3` (debug line switches,
  1/1/20.0/1), .bss `0x0032C5BC`–`0x0032C5C7`.

## sgMesh (0x1C bytes, sgRenderElement : suNonCopyable)

- **observed** `+4` material (sgRenderElement, a reference), `+8` vertex map (u32 per vertex, set by
  the tangent builder), `+0xC` vertex buffer, `+0x10` a second shared object (always NULL here),
  `+0x14` index buffer, `+0x18` cleared. The constructor takes references on all of them (the
  vertex buffer without a NULL test); the destructor only stores the vftable and tail-calls
  ~sgRenderElement (which releases the material): the buffers are never released (**inferred**: a
  leak, or released elsewhere).
- **observed** Slot 1 (`Draw`): optional debug lines (`DrawNormals`, switch `0x0032C5BC`: from each
  vertex along the packed normal / tangent / binormal, ×20, red/green/blue, only for packed tangent
  frames), then DrawIndexedPrimitive or a strip DrawPrimitive unless `0x0032C5C0` is set. Slots 4/5
  are inherited folded bodies (`0x00023ECD`, `0x00018760`).

## sgMeshDatabase (0x24 bytes)

- **observed** vector<sgMeshEdge> (`+4`; edge = {u16 v0 < v1, faces[2], face count}) and
  vector<sgMeshFace> (`+0x14`; face = {u16 v[3], edges[3]}). Slots: `AddMesh` (by the index buffer's
  primitive type 0 fan, 1 list, 2 strip; the vertex count argument is passed but never read),
  the three adders, `AddTriangle` (rejects degenerate triangles; adds/finds the three edges, records
  the face on each, orders the corners by the first two edges), face/edge counts and accessors,
  `FindOrAddEdge`. The strip adder alternates the winding and restarts it after a rejected triangle.
- **observed** The edge and face vectors' `size`/`capacity` are calls (the edge ones the folded
  MeshMender instances `0x00150A26`/`0x00150A65`), the u16 vector's are inline; only the edge/face
  `_Insert_n` have catch blocks (the u16 copies cannot throw). The face vector's `_Xlen` is the edge
  vector's (`0x00163CE9`, folded).

## sgStripifyMesh and the tangent builder

- **observed** `sgStripifyMesh(mesh)`: the database's index list into Striper (all four options:
  16-bit, one-sided, least connected first, connect all strips); the strips are joined with
  degenerate triangles into a new index buffer from `0x000187A3` — the folded `return 0` stub: in
  this build the factory returns NULL and the following Lock would fault (**inferred**: stripping is
  unused on Xbox). Each strip copies the run array from its start (the run pointer is never
  advanced; harmless with one connected strip).
- **observed** `sgMesh_BuildTangentFrames(mesh, stripify, packed)` (only caller `0x0016ED0B`):
  triangles through the database, vertices (position, uv, normal) through `MeshMender::Mend`
  (crease cosines 0.5, or 0.1 with "respect splits" when `0x0032C5C4` is set; area weighting 0,
  no normal computation, no cylindrical fix); a new vertex buffer (`0x00170AC5`) with format
  `| 0x7000` (three float3 frame vectors) or `& ~4 | 0x60008` (packed normal + two packed frame
  vectors); colours, float4s and both weight sets copied from each mended vertex's original vertex;
  the binormal is negated unless tangent × binormal equals the tangent within 0.001 (as coded: the
  comparison is with the tangent, **hypothesis**: meant the normal). The edge vectors of each
  triangle are normalized and not used. The index list again comes from `0x000187A3` (NULL in this
  build). The old mesh is deleted; the new one keeps the vertex map.

## Reconstruction notes

- The `_Xlen` functions are noreturn (`config/noreturn.d`): `_Insert_n` reuses EAX (the capacity)
  after the call, so a returning stub made the original take garbage paths.
- Tests of the vector members use consistent vectors where pointer subtraction must be exact
  (clang divides pointer differences exactly, MSVC with `idiv`/`sar`); the u16 `_Insert_n`
  stubs its copy helpers (inconsistent poked vectors would copy gigabytes) and needs a "negative"
  vector (first `0x90000000`) to reach the capacity overflow, which no valid vector reaches.
- `sgVec3_NearlyEquals` computes each difference in double precision (x87 `fld`/`fsub` before
  `fabs`), written `fabs((double)a - (double)b)`.
