# hkGeometryUtility / convex hull builder (0x001B7100-0x001BD83F): analysis only

Status: **not reconstructed** (work stopped at the coordinator's wrap-up order
before any source was written). No source, config or header was created for this
range. These notes are for whoever continues; all names are hypotheses unless stated.

## Inventory (47 retained functions, none done)

0x1B7100 0x1B7290 0x1B73B0 0x1B7640 0x1B76D0 0x1B77F0 0x1B7990 0x1B7AA0 0x1B7BA0
0x1B7D80 0x1B7E90 0x1B8430 0x1B8640 0x1B8860 0x1B8B90 0x1B8BE0 0x1B8D70 0x1B8F90
0x1B90B0 0x1B93A0 0x1B9C10 0x1BA4B0 0x1BA550 0x1BA680 0x1BA710 0x1BA7B0 0x1BA870
0x1BA920 0x1BAA60 0x1BAE10 0x1BB1C0 0x1BB350 0x1BB6C0 0x1BB7E0 0x1BB940 0x1BC3F0
0x1BC850 0x1BC990 0x1BCAE0 0x1BCB40 0x1BCBF0 0x1BCFE0 0x1BD060 0x1BD130 0x1BD340
0x1BD440 0x1BD610.

Ghidra-missed entries (referenced only as immediates: comparators passed to the
sorts; need `config/function_overrides.d` rows and must exist in the port):
- 0x1B75D0-0x1B7635: x,y,z lexicographic `<` on floats (x87, NaN -> false); passed
  to 0x1B76D0 at 0x1BA471 and 0x1BC8B0.
- 0x1B7670-0x1B7692: float at +4 `<`; passed to 0x1B7990 at 0x1BB118 / 0x1BB79C.
- 0x1B76A0-0x1B76C2: float at +0x10 `<`; passed to 0x1B77F0 at 0x1BC18C.
All three: cdecl `hkBool* cmp(hkBool* result, const T* a, const T* b)`, write 1/0.
- 0x1B7260: hkArray (8-byte elements) destructor at +4, called only from unwind
  funclets 0x218796 / 0x2188E6 / 0x2188F1 (skip, reason: EH only).
No function crosses 0x1BD840 (0x1BD610 ends at 0x1BD831).

## Call graph (internal)

0x1B7290 (game: createConvexGeometry, SX2Physics.cpp:384) -> 0x1BCFE0 (hull ctor),
0x1B7100, 0x1BA7B0, 0x1BA870. 0x1B7100 -> 0x1BC990 -> 0x1BC850 / 0x1BD610 (up to 4
retries with relaxed parameters). 0x1BC850 -> 0x1B76D0(+0x1B75D0), 0x1B7BA0, 0x1B8BE0,
0x1BC3F0, 0x1BA920, 0x1B8F90, 0x1B93A0, 0x1B7D80. 0x1BD610 -> 0x1B7BA0, 0x1B9C10,
0x1BD440 | 0x1BD340, 0x1B7D80. 0x1BA870 -> 0x1B9C10. 0x1B9C10 -> 0x1B73B0 (x7),
0x1B8B90, 0x1B8D70, 0x1B8BE0, 0x1B76D0. 0x1BB940 -> 0x1B7E90, 0x1B8640, 0x1BB6C0,
0x1B77F0(+0x1B76A0), 0x1BB7E0, 0x1B90B0, 0x1BAA60. 0x1BCB40: plane helper (8 callers).

## Data structures (observed)

- Hull object (0x410 bytes, local of 0x1B7290): +0 u32 (0); +4 hkInplaceArray of
  8-byte edges, inline storage at +0x10, capacity 0x80000080. Edge: u16 vertex +0,
  u16 twin +2, u16 next +4. 0x1BCFE0 ctor has an unreachable reserve block
  0x1BD023-0x1BD038 (`and eax,0x7fffffff; jge` always taken) -> `dead=`.
- 0x1B7290 parameter block: u8 flag=1, then f32 2e-5, 4e-6, 1e-6, 1e-5, 0.05, 1e-6,
  1e-6, 1e-8, 1e-6, 1e-4, 1e-5, 2e-5 (bits in the asm at 0x1B72FD-0x1B735A).
- hkGeometry is used as the output vertex array (m_vertices at +0), triangles
  (12 bytes) at +0xC.

## Functions analysed (asm read; semantics)

- 0x1B7100(verts, hull, geometry): stride 16 and 16-aligned -> 0x1BC990 directly;
  else copy x,y,z (dwords, w untouched) into a local hkArray<hkVector4> (setSize
  growth max(2cap, n+1)), call 0x1BC990, free (cap<<4, class 0x12) if owned.
- 0x1B73B0(result, edges, a2..a5): s(a,b)= a!=b && a.v==b.v && E[a.twin].v==E[b.twin].v;
  o(a,b)= E[a.twin].v==b.v && E[b.twin].v==a.v && &E[a.twin]!=b. result =
  s(a2,a3)&&s(a4,a5) && (((s(a2,a5)||!s(a4,a5))&&o(a2,a5))||!o(a4,a5)) &&
  (((s(a2,a3)||!s(a4,a3))&&o(a2,a3))||!o(a4,a3)).
- 0x1B7640: /GL custom convention EAX=out, ECX=b, [esp+4]=a: out=a-b (4 lanes, x87).
- 0x1B76D0 / 0x1B77F0 / 0x1B7990: Hoare quicksort (16 / 20 / 8-byte elements,
  pivot copy, tail loop on the right part), comparator called cdecl with a stack
  hkBool, result read through the returned pointer.
- 0x1B7AA0 AABB of a vertex array; 0x1B7BA0 normalise into the unit box (x87 sums,
  1/extent where extent > FLT_EPSILON 0x2B3570, via hkMatrix3::mul 0x1B6F10);
  0x1B7D80 the inverse. 0x1BA7B0 hull edges -> triangles; 0x1BA870 wrapper of 0x1B9C10.
