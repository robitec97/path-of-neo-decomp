## MeshMender (`0x00150486`–`0x00154D06`, `src/unknown/MeshMender.cpp`, `MeshMender.h`)

### Bounds and name

- **observed** One translation unit. Its `.rdata` is the three checker vftables
  (`0x002ABB84` CanSmoothTangentsChecker, `0x002ABB8C` CanSmoothBinormalsChecker,
  `0x002ABB94` CanSmoothNormalsChecker) and one message (`0x002ABB98`, "found zero
  length normal when calculating tangent basis!, ..."), between the nav stream
  strings (`src/unknown/SX3NavStream.cpp`, code ends at `0x00150485`) and
  `SF_File_SXSystem.cpp`'s vftable (`0x002ABC70`; its code starts at `0x00154D07`,
  right after `Mend`'s `ret 0x28`). No FLT_EPSILON / FLT_MAX / pi triple, no
  `__FILE__` string, no `.data`/BSS of its own.
- **observed** RTTI names the class: `MeshMender` with the nested abstract
  `MeshMender::CanSmoothChecker` (one virtual, no locator) and the three checkers.
- **inferred** The code matches the design of NVIDIA's public MeshMender (crease
  cosines, area weighting, "respect existing splits", cylindrical wrapping fix,
  a new-to-old vertex mapping). Method and member names follow that library and
  are hypotheses; everything was reconstructed from the binary. The file name is
  the class name; the directory is unknown.
- **observed** The only caller is the SG mesh code (`0x001645D1`): constructor
  `0x00153C46`, `Mend` `0x00154BC8`, destructor `0x00153AAA`, and three vector
  instances of this file (`0x00150A26`, `0x00150A39`, `0x00150A65`, `0x00152FB4`,
  `0x00153034`).

### Data

- **observed** Vertex (0x38): position, normal, s, t, tangent, binormal. Triangle
  (0x3C): three vertex indices, face normal / tangent / binormal, `handled`
  (byte `+0x30`), smoothing group `+0x34` (0xFFFFFFFF = none), own index `+0x38`.
  MeshMender (0x34): three crease cosines (`+0x00` normals, default 0.3; tangents,
  binormals 0), the area weight (`+0x0C`, 0), respect-splits (`+0x10`),
  `vector<Triangle>` (`+0x14`), `map<Vec3, vector<u32>>` position → triangles
  (`+0x24`), original vertex count (`+0x30`).
- **observed** Mend(verts, indices, mapping, three crease cosines, area weight,
  computeNormals, respectSplits, fixCylindricalWrapping): optional seam fix,
  SetUpData (identity mapping, triangles with face vectors, the position map),
  then for every position the normal (if computeNormals == 1), tangent and
  binormal passes, the final indices, and a per-vertex orthogonalization of the
  tangent basis. Always returns true.
- **observed** A pass groups the triangles at a position (recursive flood fill
  over edge neighbours; a triangle joins a neighbour's group when the checker
  allows it: normalized dot >= crease cosine, or both vectors near zero),
  averages each group's face vectors, and assigns them to the vertices at the
  position; a vertex already given a vector by an earlier group is duplicated
  (appended, mapped to its original, the group's triangles re-indexed).
- **observed** Edge sharing compares vertex indices when splits are respected,
  else positions within 0.0001 per axis (`Vec3_IsNear` `0x0008328E`).

### Original quirks

- **observed** The checkers normalize both vectors before the "both zero" test,
  and `Vec3::Normalize` (`0x00023E46`) turns a zero vector into (0, 0, 1), so the
  test only passes for vectors whose length overflows (normalized to zero).
- **observed** SetUpData pushes each triangle with `handled` / `group` (and the
  padding) uninitialised from the stack; every pass resets them first.
- **observed** FindNeighbors keeps only the first two neighbours found; a
  triangle's second qualifying neighbour overrides the first's group.
- **observed** The degenerate-basis rebuild compares the binormal length with
  the double 0.5 and the tangent length with the float 0.5f (same value); its
  axis choice uses dot products MSVC simplified to `(nz + ny) * 0 + nx`.
- **observed** The seam fix shares one set of split corners between the s and
  t tests of a triangle, so a corner split for s is only shifted for t.

### Library instances (VC7.1 Dinkumware)

- **observed** vector<Triangle>, vector<Vertex>, vector<Vec3>, vector<u32>
  (shares size / capacity / `_Tidy` / `_Ufill` / copies with SU_DataSet.cpp and
  SG code through identical-code folding; also used for a vector of triangle
  pointers), vector<vector<u32>>, set<u32>, map<Vec3, vector<u32>>. One
  `vector<T>::_Xlen` body (`0x00151D9F`) for all of them. The 4-byte copies are
  memmoves (`0x00161A29`, other file), copies from a vector's const_iterators an
  element loop (`0x0015124C`).
- **observed** Folded bodies: vertex copy constructor and assignment are one
  function (`0x001504E3`); the triangle's differ (block copy of the index array
  vs element loop). `vector<Triangle>`'s and `vector<Vec3>`'s `_Tidy` are the
  pointer vector's `0x0011608C` (no destroy loop), while `_Insert_n` keeps an
  empty destroy loop.
- **observed** The set's `_Buynode` has no exception frame; the map's has one.
  `erase(where)` destroys the map value inline, `_Erase` calls the node's
  destroy (`0x00151AFA`) out of line. MSVC inlined `size()` of the groups vector
  and of the neighbour list in some functions (written inline in the mirror).
- **observed** Out-of-line destructors only the unwind tables use: `~pair`
  (`0x00151A2B`), `~vector<u32>` (`0x00151C33`), `~set<u32>` (`0x001531FA`),
  `~vector<vector<u32>>` (`0x001532DB`), each a `jmp` to the `_Tidy`.
- Catch funclets and their parents: `config/not_functions.d/MeshMender.tsv`;
  Ghidra put the rest of four bodies behind a catch block into the "funclet"
  (`config/function_overrides.d/MeshMender.tsv`).

### Reconstruction notes

- The containers are templates (`MMVector<T>`, `MMTree<V>`) whose members are
  bound per address by explicit specializations (declared before use); shared
  bodies are forced-inline helpers (`MMTreeImpl`, `MMVectorImpl`). The checkers'
  and MeshMender's names are RTTI names so their vftables resolve to the
  original ones.
- The pass functions are one template (`MMProcessVectors`) with member pointers
  for the face / vertex vector and the sum operand order MSVC used per kind
  (`sum + face` for the tangent / binormal x sum, `face + sum` otherwise; only
  visible with two NaNs).
- Float code: the gradients' `|det| <= 0.0001` test divides on NaN (x87 `jae`);
  the dot products keep MSVC's association orders ((z + y) + x in the checkers,
  (x + z) + y in the orthogonalization).

### Harness notes

- **harness** `execute=` runs a callee's whole call tree for real, including the
  game's allocator (`operator new` `0x00046D72` → SXAlloc), whatever `stub=` says
  for it; such a run ends inside the allocator in both builds (passes, low
  coverage). Allocating callees are therefore stubbed (with `out=` writing the
  container fields they would set) or run with `shallow=`.
- **harness** A spec may expand at most 8 `use=` fixtures; `use=a,b` is a list, so
  a fixture cannot be followed by a comma inside `args=`.
- **harness** `vector<T>::_Xlen` (`0x00151D9F`) is declared never-returning in
  `config/noreturn.d/MeshMender.tsv`: callers reuse EAX after the call (e.g.
  `_Buy` passes the stub's return value on as the count), and a stub that returns
  lets `_Insert_n` run on with a count near 4G (timeouts).
- **dead code** The `cap = 0` branch of every `_Insert_n` (growth by half would
  exceed `max_size()`) cannot run for a real vector: `capacity()` is a signed
  pointer difference divided by the element size, so one allocation (below 64 MB
  on the Xbox) gives at most 2^26 / sizeof(T), far below the 2/3 * max_size()
  the branch needs (excluded with `dead=`, proof in the source).
- **harness** Vector tests need consistent pokes (`where` inside [first, last],
  a non-null buffer): independent pokes made `_Insert_n` copy from address 0 up
  to the buffer (tens of millions of elements per seed), which looks like a hang.
- The NaN branch of the gradients' `fabs` test and the overflow cases of the
  orthogonalization's axis choice can only be reached with NaN / infinite
  inputs, which the executed CRT `fabs` / `sqrt` would send into their error
  path; the orthogonalization test stubs the lengths and normalizations instead.
