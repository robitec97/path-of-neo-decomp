// hkPenetration.cpp - Havok library (hkcollide): the penetration depth of two
// overlapping convex shapes (0x001A42E0-0x001A607F; timer "TtPenetration"
// 0x002B19F8). Called only by the GJK solver (0x001A25B0, hkGsk.cpp) when the
// shapes overlap: the solver's simplex (A's and B's points, their differences)
// is grown to a tetrahedron around the origin, then expanded as a convex
// polytope of the Minkowski difference A - B (faces with three half edges,
// in-place arrays of 100 faces and 55 vertices) until the closest face's
// support point lies on it (within 0.001). The output (A's space): the normal
// (the closest face's, negated), the point on A (barycentric weights of the
// face), the distance (minus the face's distance, so negative).
//
// Names are descriptive (hypotheses): the string is the timer's only. The
// polytope's array of 0x50-byte faces has an out-of-line destructor reached
// only from exception unwinding (0x001A4AC0; not reconstructed).
//
// Float code: vectors SSE (the original's association order); the scalar
// comparisons x87 on stored floats; the segment weight and the random
// direction x87 (53-bit precision), rounded where the original stores.
#include "havok/hkcollide/hkCollideMathUtil.h"
#include "havok/hkcollide/hkShapes.h"

extern const char g_hkTimerPenetration_002B19F8[];   // "TtPenetration"
PON_REF(0x002B19F8, &g_hkTimerPenetration_002B19F8);
// The tetrahedron's half edges: per face, per edge (vertex offset, twin
// face offset, twin edge offset) (.rdata 0x002B1A20, 36 ints).
extern const s32 g_hkPolytopeTetrahedron_002B1A20[36];
PON_REF(0x002B1A20, &g_hkPolytopeTetrahedron_002B1A20);
// (0.001, 0.001, 0.001, 0.001): the convergence tolerance (.data 0x002E4790).
extern hkVector4 g_hkPenetrationTolerance_002E4790;
PON_REF(0x002E4790, &g_hkPenetrationTolerance_002E4790);
// Constants (.rdata): 1e-6, 0.001, 1e-5, -1e-4, 0.9, FLT_EPSILON, 2^-31.
extern const f32 g_hkPenetrationEps6_0029F0A8;
PON_REF(0x0029F0A8, &g_hkPenetrationEps6_0029F0A8);
extern const f32 g_hkPenetrationEps3_0027F138;
PON_REF(0x0027F138, &g_hkPenetrationEps3_0027F138);
extern const f32 g_hkPolytopeClassifyEps_002B1A10;
PON_REF(0x002B1A10, &g_hkPolytopeClassifyEps_002B1A10);
extern const f32 g_hkPolytopeEdgeEps_00283BC4;
PON_REF(0x00283BC4, &g_hkPolytopeEdgeEps_00283BC4);
extern const f32 g_hkPolytopeDescendFactor_002828EC;
PON_REF(0x002828EC, &g_hkPolytopeDescendFactor_002828EC);
extern const f32 g_hkPenetrationSegmentEps_002B19EC;
PON_REF(0x002B19EC, &g_hkPenetrationSegmentEps_002B19EC);
extern const f32 g_hkRandomScale_002A7744;
PON_REF(0x002A7744, &g_hkRandomScale_002A7744);

// ---- the polytope ------------------------------------------------------------------------------
struct hkPolytopeFace;
struct hkPolytopeEdge;
// A vertex (0x20 bytes): its position and, while the horizon is built, the
// horizon edge starting at it.
struct __attribute__((aligned(16))) hkPolytopeVertex {
    hkVector4 m_position;         // 0x00
    hkPolytopeEdge* m_horizon;    // 0x10
    u8 m_14[0x0C];
};
PON_SIZE(hkPolytopeVertex, 0x20);
// A half edge (0x10 bytes) of a face.
struct hkPolytopeEdge {
    hkPolytopeVertex* m_vertex;   // 0x00: its start
    hkPolytopeEdge* m_next;       // 0x04: the face's next edge
    hkPolytopeEdge* m_twin;       // 0x08: the neighbour's edge
    hkPolytopeFace* m_face;       // 0x0C
};
PON_SIZE(hkPolytopeEdge, 0x10);
// A face (0x50 bytes): the plane, three edges, a state (0 not visited, 1 seen
// from the new point, 2 not seen (on the horizon), 4 inconsistent; 3 visited
// by descend).
struct __attribute__((aligned(16))) hkPolytopeFace {
    hkVector4 m_normal;           // 0x00
    f32 m_distance;               // 0x10
    hkPolytopeEdge m_edges[3];    // 0x14
    u8 m_state;                   // 0x44
    u8 m_45[0x0B];

    int classify(const hkVector4& point, f32& lo, f32& hi);   // 0x001A58D0
    void computePlane();                                      // 0x001A5B30
};
PON_OFFSET(hkPolytopeFace, m_edges, 0x14);
PON_OFFSET(hkPolytopeFace, m_state, 0x44);
PON_SIZE(hkPolytopeFace, 0x50);

// The polytope (0x27F0 bytes, a local of the solver): the classification
// window, the free faces, the faces and the vertices (in-place arrays).
struct __attribute__((aligned(16))) hkPolytope {
    hkPolytope(const hkVector4& a, const hkVector4& b, const hkVector4& c, const hkVector4& d);   // 0x001A4BB0
    ~hkPolytope();                                                                             // 0x001A4AF0
    hkPolytopeFace* findClosestFace();                                                         // 0x001A42E0
    void resetStates();                                                                        // 0x001A5970
    int floodVisible(int* numHorizon, hkPolytopeEdge** horizon, hkPolytopeFace* face,
                     const hkVector4* point);                                                  // 0x001A59E0
    void allocFaces(hkArray<hkPolytopeFace*>* faces, int n);                                   // 0x001A5AB0
    hkPolytopeFace* descend(hkPolytopeFace* face);                                             // 0x001A5C20
    int beginHorizon(int* numHorizon, hkPolytopeEdge** horizon, hkPolytopeFace* face,
                     const hkVector4* point);                                                  // 0x001A5D40
    int buildCone(hkArray<hkPolytopeFace*>* faces, int n, hkPolytopeEdge* horizon,
                  hkPolytopeVertex** vertex);                                                  // 0x001A5DB0
    void initTetrahedron();                                                                    // 0x001A5E80
    int addVertex(int numHorizon, hkPolytopeEdge* horizon, const hkVector4* point);            // 0x001A5FD0

    f32 m_lo;                                    // 0x00
    f32 m_hi;                                    // 0x04
    hkArray<hkPolytopeFace*> m_freeFaces;        // 0x08
    hkPolytopeFace* m_freeFacesStorage[100];     // 0x14
    u8 m_1A4[0x0C];
    hkArray<hkPolytopeFace> m_faces;             // 0x1B0
    u8 m_1BC[4];
    hkPolytopeFace m_facesStorage[100];          // 0x1C0
    hkArray<hkPolytopeVertex> m_vertices;        // 0x2100
    u8 m_210C[4];
    hkPolytopeVertex m_verticesStorage[55];      // 0x2110
};
PON_OFFSET(hkPolytope, m_faces, 0x1B0);
PON_OFFSET(hkPolytope, m_vertices, 0x2100);
PON_SIZE(hkPolytope, 0x27F0);

// ---- the solver -------------------------------------------------------------------------------
// The GJK simplex (the caller's): A's points, B's points (in B's space), the count.
struct __attribute__((aligned(16))) hkPenetrationSimplex {
    hkVector4 m_pointsA[4];   // 0x00
    hkVector4 m_pointsB[4];   // 0x40
    s32 m_numVertices;        // 0x80
};
// A support point: on A, on B (B's space), B's in A's space; a distance.
struct __attribute__((aligned(16))) hkPenetrationSupport {
    hkVector4 m_pointA;       // 0x00
    hkVector4 m_pointB;       // 0x10
    hkVector4 m_pointBinA;    // 0x20
    f32 m_distance;           // 0x30
};
PON_SIZE(hkPenetrationSupport, 0x40);
// The result (the GJK solver's output, A's space).
struct __attribute__((aligned(16))) hkPenetrationOutput {
    hkVector4 m_normal;       // 0x00
    hkVector4 m_pointA;       // 0x10
    f32 m_distance;           // 0x20
    f32 m_weight;             // 0x24
};
// The solver (0x0060 bytes, a local of 0x001A5810).
struct __attribute__((aligned(16))) hkPenetrationSolver {
    void addVertex(const hkPenetrationSupport& s);                                     // 0x001A43C0
    void randomVector(int seed, f32 lo, f32 hi, f32* out);                             // 0x001A4430
    void getSupport(const hkVector4& direction, hkPenetrationSupport& out);            // 0x001A44C0
    void getSupportBothWays(const hkVector4& direction, const hkVector4& reference,
                            hkPenetrationSupport& out);                                // 0x001A45A0
    hkBool* start(hkBool* result, hkPenetrationOutput& out);                           // 0x001A4690
    void growToSegment();                                                              // 0x001A47D0
    void growToTriangle();                                                             // 0x001A48C0
    int solve(hkPenetrationOutput& out);                                               // 0x001A4CB0

    hkTransform m_aTb;                    // 0x00: B in A's space
    const hkShape* m_shapeA;              // 0x40
    const hkShape* m_shapeB;              // 0x44
    hkPenetrationSimplex* m_simplex;      // 0x48
    s32 m_retries;                        // 0x4C
    hkVector4* m_points;                  // 0x50: the simplex's A - B
};
PON_OFFSET(hkPenetrationSolver, m_shapeA, 0x40);
PON_OFFSET(hkPenetrationSolver, m_points, 0x50);

int hkPenetration_calcPenetration(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb,
                                  hkPenetrationSimplex* simplex, hkVector4* points, hkPenetrationOutput& out);

// ---- test fixtures ----------------------------------------------------------------------------
// "tet": a tetrahedral polytope at 0x4F000100 (the table's links; faces at
// 0x4F0002C0, vertices at 0x4F002210: (1, 0.25, -0.5), (-0.75, 0.5, -0.5),
// (0, -1, -0.25), (0.125, 0, 1); outward unit normals, positive distances).
// PON_FIXTURE tet: poke=0x4F002210:0x3F800000 poke=0x4F002214:0x3E800000 poke=0x4F002218:0xBF000000 poke=0x4F00221C:0x00000000 poke=0x4F002220:0x00000000 poke=0x4F002230:0xBF400000 poke=0x4F002234:0x3F000000 poke=0x4F002238:0xBF000000
// PON_FIXTURE tet: poke=0x4F00223C:0x00000000 poke=0x4F002240:0x00000000 poke=0x4F002250:0x00000000 poke=0x4F002254:0xBF800000 poke=0x4F002258:0xBE800000 poke=0x4F00225C:0x00000000 poke=0x4F002260:0x00000000 poke=0x4F002270:0x3E000000
// PON_FIXTURE tet: poke=0x4F002274:0x00000000 poke=0x4F002278:0x3F800000 poke=0x4F00227C:0x00000000 poke=0x4F002280:0x00000000 poke=0x4F0002D4:0x4F002210 poke=0x4F0002D8:0x4F0002E4 poke=0x4F0002DC:0x4F000394 poke=0x4F0002E0:0x4F0002C0
// PON_FIXTURE tet: poke=0x4F0002E4:0x4F002250 poke=0x4F0002E8:0x4F0002F4 poke=0x4F0002EC:0x4F0003C4 poke=0x4F0002F0:0x4F0002C0 poke=0x4F0002F4:0x4F002230 poke=0x4F0002F8:0x4F0002D4 poke=0x4F0002FC:0x4F000324 poke=0x4F000300:0x4F0002C0
// PON_FIXTURE tet: poke=0x4F0002C0:0xBCCEAE7E poke=0x4F0002C4:0xBE34D8AF poke=0x4F0002C8:0xBF7BE4AA poke=0x4F0002CC:0x00000000 poke=0x4F0002D0:0x3ED85EAC poke=0x4F000304:0x00000000 poke=0x4F000324:0x4F002210 poke=0x4F000328:0x4F000334
// PON_FIXTURE tet: poke=0x4F00032C:0x4F0002F4 poke=0x4F000330:0x4F000310 poke=0x4F000334:0x4F002230 poke=0x4F000338:0x4F000344 poke=0x4F00033C:0x4F0003E4 poke=0x4F000340:0x4F000310 poke=0x4F000344:0x4F002270 poke=0x4F000348:0x4F000324
// PON_FIXTURE tet: poke=0x4F00034C:0x4F000374 poke=0x4F000350:0x4F000310 poke=0x4F000310:0x3E0C9309 poke=0x4F000314:0x3F760150 poke=0x4F000318:0x3E760150 poke=0x4F00031C:0x00000000 poke=0x4F000320:0x3E83C9D8 poke=0x4F000354:0x00000000
// PON_FIXTURE tet: poke=0x4F000374:0x4F002210 poke=0x4F000378:0x4F000384 poke=0x4F00037C:0x4F000344 poke=0x4F000380:0x4F000360 poke=0x4F000384:0x4F002270 poke=0x4F000388:0x4F000394 poke=0x4F00038C:0x4F0003D4 poke=0x4F000390:0x4F000360
// PON_FIXTURE tet: poke=0x4F000394:0x4F002250 poke=0x4F000398:0x4F000374 poke=0x4F00039C:0x4F0002D4 poke=0x4F0003A0:0x4F000360 poke=0x4F000360:0x3F4366FA poke=0x4F000364:0xBF0A2112 poke=0x4F000368:0x3EB5ED1E poke=0x4F00036C:0x00000000
// PON_FIXTURE tet: poke=0x4F000370:0x3EE6C6DC poke=0x4F0003A4:0x00000000 poke=0x4F0003C4:0x4F002230 poke=0x4F0003C8:0x4F0003D4 poke=0x4F0003CC:0x4F0002E4 poke=0x4F0003D0:0x4F0003B0 poke=0x4F0003D4:0x4F002250 poke=0x4F0003D8:0x4F0003E4
// PON_FIXTURE tet: poke=0x4F0003DC:0x4F000384 poke=0x4F0003E0:0x4F0003B0 poke=0x4F0003E4:0x4F002270 poke=0x4F0003E8:0x4F0003C4 poke=0x4F0003EC:0x4F000334 poke=0x4F0003F0:0x4F0003B0 poke=0x4F0003B0:0xBF5A328C poke=0x4F0003B4:0xBEBA1C0E
// PON_FIXTURE tet: poke=0x4F0003B8:0x3EC086F4 poke=0x4F0003BC:0x00000000 poke=0x4F0003C0:0x3E89FA51 poke=0x4F0003F4:0x00000000 poke=0x4F0002B0:0x4F0002C0 poke=0x4F0002B4:0x00000004 poke=0x4F0002B8:0x80000064 poke=0x4F002200:0x4F002210
// PON_FIXTURE tet: poke=0x4F002204:0x00000004 poke=0x4F002208:0x80000037 poke=0x4F000108:0x4F000114 poke=0x4F00010C:0x00000000 poke=0x4F000110:0x80000064
// "pen": the solver at 0x4F000100: B in A's space (a rotation about z, translations), box
// or sphere shapes (0x4A000000 / 0x4A100000; the box's vftable 0x002B1610, the
// sphere's 0x002B14C8), the simplex (0x4D000000) and its points (0x4D100000).
// PON_FIXTURE pen: poke=0x4F000100:{0x3F800000|0x3F5DB3D7} poke=0x4F000104:{0|0x3F000000} poke=0x4F000108:0 poke=0x4F00010C:0
// PON_FIXTURE pen: poke=0x4F000110:{0|0xBF000000} poke=0x4F000114:{0x3F800000|0x3F5DB3D7} poke=0x4F000118:0 poke=0x4F00011C:0
// PON_FIXTURE pen: poke=0x4F000120:0 poke=0x4F000124:0 poke=0x4F000128:0x3F800000 poke=0x4F00012C:0
// PON_FIXTURE pen: poke=0x4F000130:{0x3E99999A|0|0x3FC00000|0xBF000000} poke=0x4F000134:{0x3E4CCCCD|0|0x3F000000|0x3D4CCCCD} poke=0x4F000138:{0x3DCCCCCD|0|0xBE4CCCCD|0x3F800000} poke=0x4F00013C:0
// PON_FIXTURE pen: poke=0x4F000140:0x4A000000 poke=0x4F000144:0x4A100000 poke=0x4F000148:0x4D000000 poke=0x4F00014C:0 poke=0x4F000150:0x4D100000
// PON_FIXTURE pen: poke=0x4A000000:{0x002B1610|0x002B1610|0x002B14C8} poke=0x4A00000C:0x3D4CCCCD poke=0x4A000010:{0x3F800000|0x3F000000|0x3F99999A} poke=0x4A000014:{0x3F800000|0x3F400000|0x3E99999A} poke=0x4A000018:{0x3F000000|0x3F800000|0x3F333333} poke=0x4A00001C:0x3E99999A
// PON_FIXTURE pen: poke=0x4A100000:{0x002B1610|0x002B1610|0x002B14C8} poke=0x4A10000C:0x3D4CCCCD poke=0x4A100010:{0x3F000000|0x3F333333|0x3F800000} poke=0x4A100014:{0x3F000000|0x3E99999A|0x3F400000} poke=0x4A100018:{0x3F000000|0x3F800000|0x3DCCCCCD} poke=0x4A10001C:0x3DCCCCCD
// "pts": the simplex's points (A - B) and A's / B's points.
// PON_FIXTURE pts: poke=0x4D100000:{0xBF800000|0x3F000000|0|0x3A83126F} poke=0x4D100004:{0x3E800000|0|0xBF000000} poke=0x4D100008:{0xBF000000|0x3F800000|0}
// PON_FIXTURE pts: poke=0x4D100010:{0x3F800000|0xBF000000|0x3A83126F} poke=0x4D100014:{0x3F000000|0|0x3E800000} poke=0x4D100018:{0xBF000000|0x3F000000|0}
// PON_FIXTURE pts: poke=0x4D100020:{0|0x3F400000|0x3F800000} poke=0x4D100024:{0xBF800000|0x3F800000|0} poke=0x4D100028:{0xBE800000|0|0x3F000000}
// PON_FIXTURE pts: poke=0x4D100030:{0x3E000000|0|0xBF000000} poke=0x4D100034:{0|0x3E000000|0x3F000000} poke=0x4D100038:{0x3F800000|0xBF800000|0x3F000000}
// PON_FIXTURE pts: poke=0x4D10000C:0 poke=0x4D10001C:0 poke=0x4D10002C:0 poke=0x4D10003C:0
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "shapes" (solve): A a box, a segment (box (1, 0, 0)), a flat box (1, 1, 0), a
// point (box (0, 0, 0)), a 96-point sphere ("sphere") or a random shape (a fake
// vftable whose slot 12 stub writes random vertices); B a box, a point, a
// segment or the random shape. (Point against point loops between one and two
// points for ever, in the original too: those seeds time out in both builds.)
// PON_FIXTURE shapes: poke=0x4F000140:{0x4A000000|0x4A000000|0x4A300000|0x4A400000|0x4A500000|0x4A600000|0x4A700000|0x4A700000} poke=0x4F000144:{0x4A100000|0x4A100000|0x4A600000|0x4A500000|0x4A300000|0x4A500000}
// PON_FIXTURE shapes: poke=0x4A300000:0x002B1610 poke=0x4A300010:0x3F800000 poke=0x4A300014:0 poke=0x4A300018:0 poke=0x4A30001C:0
// PON_FIXTURE shapes: poke=0x4A400000:0x002B1610 poke=0x4A400010:0x3F800000 poke=0x4A400014:0x3F400000 poke=0x4A400018:0 poke=0x4A40001C:0
// PON_FIXTURE shapes: poke=0x4A600000:0x002B1610 poke=0x4A600010:0 poke=0x4A600014:0 poke=0x4A600018:0 poke=0x4A60001C:0
// PON_FIXTURE shapes: poke=0x4A500000:0x5C000000 poke=0x5C000030:0x5C001000
// "exact" (solve, `this` 0x4F100100): the triangle (1, 0, 0), 0, (0, -1, 0) of a box of
// half height 0.001 against a point in its plane: the fourth support lies exactly
// 0.001 from the triangle (not touching, but a flat tetrahedron: result 2).
// PON_FIXTURE exact: poke=0x4F100100:0x3F800000 poke=0x4F100114:0x3F800000 poke=0x4F100128:0x3F800000 poke=0x4F100130:0x3E800000 poke=0x4F100134:0x3F000000
// PON_FIXTURE exact: poke=0x4F100140:0x4A900000 poke=0x4F100144:0x4A600000 poke=0x4F100148:0x4D300000 poke=0x4F10014C:0 poke=0x4F100150:0x4D400000
// PON_FIXTURE exact: poke=0x4A900000:0x002B1610 poke=0x4A900010:0x3F000000 poke=0x4A900014:0x3F000000 poke=0x4A900018:0x3A83126F poke=0x4A90001C:0x3A83126F
// PON_FIXTURE exact: poke=0x4D300080:3 poke=0x4D400000:0x3F800000 poke=0x4D400024:0xBF800000
// PON_FIXTURE exact: poke=0x4F100104:0 poke=0x4F100108:0 poke=0x4F10010C:0 poke=0x4F100110:0 poke=0x4F100118:0 poke=0x4F10011C:0 poke=0x4F100120:0 poke=0x4F100124:0 poke=0x4F10012C:0 poke=0x4F100138:0 poke=0x4F10013C:0
// PON_FIXTURE exact: poke=0x4D400004:0 poke=0x4D400008:0 poke=0x4D40000C:0 poke=0x4D400010:0 poke=0x4D400014:0 poke=0x4D400018:0 poke=0x4D40001C:0 poke=0x4D400020:0 poke=0x4D400028:0 poke=0x4D40002C:0
// "sphere": a convex vertices shape of 96 points on the unit sphere (0x4A700000; vftable
// 0x002B1658, blocks of four at 0x4B000000).
// PON_FIXTURE sphere: poke=0x4A700000:0x002B1658 poke=0x4A700030:0x4B000000 poke=0x4A700034:24 poke=0x4A700038:0x80000018 poke=0x4A7000D0:96 poke=0x4B000000:0x3E136A90 poke=0x4B000010:0x3F7D5555 poke=0x4B000020:0x00000000 poke=0x4B000004:0xBE3B4930 poke=0x4B000014:0x3F780000
// PON_FIXTURE sphere: poke=0x4B000024:0x3E2B91B8 poke=0x4B000008:0x3CE41EC6 poke=0x4B000018:0x3F72AAAB poke=0x4B000028:0xBEA274FE poke=0x4B00000C:0x3E698CE5 poke=0x4B00001C:0x3F6D5555 poke=0x4B00002C:0x3E985003 poke=0x4B000030:0xBED522A4 poke=0x4B000040:0x3F680000 poke=0x4B000050:0xBD96CD74
// PON_FIXTURE sphere: poke=0x4B000034:0x3EC8CB48 poke=0x4B000044:0x3F62AAAB poke=0x4B000054:0xBE7F751E poke=0x4B000038:0xBE059446 poke=0x4B000048:0x3F5D5555 poke=0x4B000058:0x3EF87437 poke=0x4B00003C:0xBE7D52A4 poke=0x4B00004C:0x3F580000 poke=0x4B00005C:0xBEF3E0FB poke=0x4B000060:0x3F089FB2
// PON_FIXTURE sphere: poke=0x4B000070:0x3F52AAAB poke=0x4B000080:0x3E479445 poke=0x4B000064:0xBF0D51DD poke=0x4B000074:0x3F4D5555 poke=0x4B000084:0x3E6956C9 poke=0x4B000068:0x3E877609 poke=0x4B000078:0x3F480000 poke=0x4B000088:0xBF10BC79 poke=0x4B00006C:0x3E4707C5 poke=0x4B00007C:0x3F42AAAB
// PON_FIXTURE sphere: poke=0x4B00008C:0x3F1EA291 poke=0x4B000090:0xBF151475 poke=0x4B0000A0:0x3F3D5555 poke=0x4B0000B0:0xBEACCA2A poke=0x4B000094:0x3F2DD65A poke=0x4B0000A4:0x3F380000 poke=0x4B0000B4:0xBE18DEDF poke=0x4B000098:0xBED2E3FB poke=0x4B0000A8:0x3F32AAAB poke=0x4B0000B8:0x3F15FC2C
// PON_FIXTURE sphere: poke=0x4B00009C:0xBDC1AEE1 poke=0x4B0000AC:0x3F2D5555 poke=0x4B0000BC:0xBF3AD475 poke=0x4B0000C0:0x3F13B3B7 poke=0x4B0000D0:0x3F280000 poke=0x4B0000E0:0x3EF8F781 poke=0x4B0000C4:0xBF4581AF poke=0x4B0000D4:0x3F22AAAB poke=0x4B0000E4:0x3D02AE26 poke=0x4B0000C8:0x3F0F2534
// PON_FIXTURE sphere: poke=0x4B0000D8:0x3F1D5555 poke=0x4B0000E8:0xBF0E72DF poke=0x4B0000CC:0xBD183D66 poke=0x4B0000DC:0x3F180000 poke=0x4B0000EC:0x3F4DC53A poke=0x4B0000F0:0xBF066F2E poke=0x4B000100:0x3F12AAAB poke=0x4B000110:0xBF2118E3 poke=0x4B0000F4:0x3F538B32 poke=0x4B000104:0x3F0D5555
// PON_FIXTURE sphere: poke=0x4B000114:0x3DE3B40A poke=0x4B0000F8:0xBF320897 poke=0x4B000108:0x3F080000 poke=0x4B000118:0x3EF7BE02 poke=0x4B0000FC:0x3E414489 poke=0x4B00010C:0x3F02AAAB poke=0x4B00011C:0xBF56C60A poke=0x4B000120:0x3EDDF659 poke=0x4B000130:0x3EFAAAAB poke=0x4B000140:0x3F41AD49
// PON_FIXTURE sphere: poke=0x4B000124:0xBF576F5C poke=0x4B000134:0x3EF00000 poke=0x4B000144:0xBE897593 poke=0x4B000128:0x3F4FC739 poke=0x4B000138:0x3EE55555 poke=0x4B000148:0xBEBFFF63 poke=0x4B00012C:0xBEB2BAC4 poke=0x4B00013C:0x3EDAAAAB poke=0x4B00014C:0x3F558857 poke=0x4B000150:0xBE9E57F5
// PON_FIXTURE sphere: poke=0x4B000160:0x3ED00000 poke=0x4B000170:0xBF5C1E25 poke=0x4B000154:0x3F5119F0 poke=0x4B000164:0x3EC55555 poke=0x4B000174:0x3EDBCBAC poke=0x4B000158:0xBF66818C poke=0x4B000168:0x3EBAAAAB poke=0x4B000178:0x3E730AE8 poke=0x4B00015C:0x3F020468 poke=0x4B00016C:0x3EB00000
// PON_FIXTURE sphere: poke=0x4B00017C:0xBF4A34E6 poke=0x4B000180:0x3E242646 poke=0x4B000190:0x3EA55555 poke=0x4B0001A0:0x3F6EC8E5 poke=0x4B000184:0xBF40F199 poke=0x4B000194:0x3E9AAAAB poke=0x4B0001A4:0xBF156D2D poke=0x4B000188:0x3F74D3E1 poke=0x4B000198:0x3E900000 poke=0x4B0001A8:0xBDA2448C
// PON_FIXTURE sphere: poke=0x4B00018C:0xBF27D896 poke=0x4B00019C:0x3E855555 poke=0x4B0001AC:0x3F356FC9 poke=0x4B0001B0:0x3B9B3223 poke=0x4B0001C0:0x3E755555 poke=0x4B0001D0:0xBF788A8F poke=0x4B0001B4:0x3F27D63D poke=0x4B0001C4:0x3E600000 poke=0x4B0001D4:0x3F390401 poke=0x4B0001B8:0xBF79DD7E
// PON_FIXTURE sphere: poke=0x4B0001C8:0x3E4AAAAB poke=0x4B0001D8:0xBDB94276 poke=0x4B0001BC:0x3F48B24B poke=0x4B0001CC:0x3E355555 poke=0x4B0001DC:0xBF18524B poke=0x4B0001E0:0xBE350730 poke=0x4B0001F0:0x3E200000 poke=0x4B000200:0x3F78C5C9 poke=0x4B0001E4:0xBF071753 poke=0x4B0001F4:0x3E0AAAAB
// PON_FIXTURE sphere: poke=0x4B000204:0xBF56AC5C poke=0x4B0001E8:0x3F754510 poke=0x4B0001F8:0x3DEAAAAB poke=0x4B000208:0x3E866FC2 poke=0x4B0001EC:0xBF62C1B0 poke=0x4B0001FC:0x3DC00000 poke=0x4B00020C:0x3EE8BC48 poke=0x4B000210:0x3EB1818C poke=0x4B000220:0x3D955555 poke=0x4B000230:0xBF6F6562
// PON_FIXTURE sphere: poke=0x4B000214:0x3EC0C8A9 poke=0x4B000224:0x3D555555 poke=0x4B000234:0x3F6CC8CA poke=0x4B000218:0xBF673911 poke=0x4B000228:0x3D000000 poke=0x4B000238:0xBEDB2966 poke=0x4B00021C:0x3F749FA4 poke=0x4B00022C:0x3C2AAAAB poke=0x4B00023C:0xBE96D713 poke=0x4B000240:0xBF016EAB
// PON_FIXTURE sphere: poke=0x4B000250:0xBC2AAAAB poke=0x4B000260:0x3F5CDA70 poke=0x4B000244:0xBE56E2E0 poke=0x4B000254:0xBD000000 poke=0x4B000264:0xBF7A2C04 poke=0x4B000248:0x3F506B84 poke=0x4B000258:0xBD555555 poke=0x4B000268:0x3F140D42 poke=0x4B00024C:0xBF7D5BC8 poke=0x4B00025C:0xBD955555
// PON_FIXTURE sphere: poke=0x4B00026C:0x3DFC9ACC poke=0x4B000270:0x3F25335A poke=0x4B000280:0xBDC00000 poke=0x4B000290:0xBF42159D poke=0x4B000274:0x3D1449CD poke=0x4B000284:0xBDEAAAAB poke=0x4B000294:0x3F7E251C poke=0x4B000278:0xBF3208E4 poke=0x4B000288:0xBE0AAAAB poke=0x4B000298:0xBF34A8D5
// PON_FIXTURE sphere: poke=0x4B00027C:0x3F7C869C poke=0x4B00028C:0xBE200000 poke=0x4B00029C:0x3D4E96CB poke=0x4B0002A0:0xBF423B42 poke=0x4B0002B0:0xBE355555 poke=0x4B0002C0:0x3F207BD5 poke=0x4B0002A4:0x3E0AB28E poke=0x4B0002B4:0xBE4AAAAB poke=0x4B0002C4:0xBF788761 poke=0x4B0002A8:0x3F0DAAAD
// PON_FIXTURE sphere: poke=0x4B0002B8:0xBE600000 poke=0x4B0002C8:0x3F4DBE6F poke=0x4B0002AC:0xBF723702 poke=0x4B0002BC:0xBE755555 poke=0x4B0002CC:0xBE5EEEAC poke=0x4B0002D0:0x3F570CF8 poke=0x4B0002E0:0xBE855555 poke=0x4B0002F0:0xBEF3ADA0 poke=0x4B0002D4:0xBE979D6D poke=0x4B0002E4:0xBE900000
// PON_FIXTURE sphere: poke=0x4B0002F4:0x3F69AD78 poke=0x4B0002D8:0xBECA8C45 poke=0x4B0002E8:0xBE9AAAAB poke=0x4B0002F8:0xBF5E08BB poke=0x4B0002DC:0x3F5F0AF8 poke=0x4B0002EC:0xBEA55555 poke=0x4B0002FC:0x3EBD4098 poke=0x4B000300:0xBF629B3A poke=0x4B000310:0xBEB00000 poke=0x4B000320:0x3EA084C6
// PON_FIXTURE sphere: poke=0x4B000304:0x3EDFDBF8 poke=0x4B000314:0xBEBAAAAB poke=0x4B000324:0xBF5277BA poke=0x4B000308:0x3E6C61FC poke=0x4B000318:0xBEC55555 poke=0x4B000328:0x3F64B5F1 poke=0x4B00030C:0xBF4423B5 poke=0x4B00031C:0xBED00000 poke=0x4B00032C:0xBEFEF20E poke=0x4B000330:0x3F645287
// PON_FIXTURE sphere: poke=0x4B000340:0xBEDAAAAB poke=0x4B000350:0xBE185FCB poke=0x4B000334:0xBF0D06EC poke=0x4B000344:0xBEE55555 poke=0x4B000354:0x3F34464C poke=0x4B000338:0xBD8C918E poke=0x4B000348:0xBEF00000 poke=0x4B000358:0xBF6172F3 poke=0x4B00033C:0x3F231DFF poke=0x4B00034C:0xBEFAAAAB
// PON_FIXTURE sphere: poke=0x4B00035C:0x3F1861D9 poke=0x4B000360:0xBF5C2182 poke=0x4B000370:0xBF02AAAB poke=0x4B000380:0xBC09757C poke=0x4B000364:0x3F2158F8 poke=0x4B000374:0xBF080000 poke=0x4B000384:0xBF10F016 poke=0x4B000368:0xBDA5E099 poke=0x4B000378:0xBF0D5555 poke=0x4B000388:0x3F5470C4
// PON_FIXTURE sphere: poke=0x4B00036C:0xBEFC10B6 poke=0x4B00037C:0xBF12AAAB poke=0x4B00038C:0xBF27C075 poke=0x4B000390:0x3F4A7B51 poke=0x4B0003A0:0xBF180000 poke=0x4B0003B0:0x3E176DAA poke=0x4B000394:0xBF2B7146 poke=0x4B0003A4:0xBF1D5555 poke=0x4B0003B4:0x3ED571F1 poke=0x4B000398:0x3E54B5AE
// PON_FIXTURE sphere: poke=0x4B0003A8:0xBF22AAAB poke=0x4B0003B8:0xBF3E636A poke=0x4B00039C:0x3EAEB503 poke=0x4B0003AC:0xBF280000 poke=0x4B0003BC:0x3F2C4865 poke=0x4B0003C0:0xBF30525B poke=0x4B0003D0:0xBF2D5555 poke=0x4B0003E0:0xBE84B2C7 poke=0x4B0003C4:0x3F2A2549 poke=0x4B0003D4:0xBF32AAAB
// PON_FIXTURE sphere: poke=0x4B0003E4:0xBE8898D2 poke=0x4B0003C8:0xBE9A04A5 poke=0x4B0003D8:0xBF380000 poke=0x4B0003E8:0x3F207782 poke=0x4B0003CC:0xBE47D898 poke=0x4B0003DC:0xBF3D5555 poke=0x4B0003EC:0xBF24E6F7 poke=0x4B0003F0:0x3F0F06A5 poke=0x4B000400:0xBF42AAAB poke=0x4B000410:0x3EA985BF
// PON_FIXTURE sphere: poke=0x4B0003F4:0xBF1C6667 poke=0x4B000404:0xBF480000 poke=0x4B000414:0x3E0326B3 poke=0x4B0003F8:0x3EB24A7B poke=0x4B000408:0xBF4D5555 poke=0x4B000418:0xBEF869D6 poke=0x4B0003FC:0x3D8A44DC poke=0x4B00040C:0xBF52AAAB poke=0x4B00041C:0x3F106B40 poke=0x4B000420:0xBED06503
// PON_FIXTURE sphere: poke=0x4B000430:0xBF580000 poke=0x4B000440:0xBEB3243D poke=0x4B000424:0x3F0092BD poke=0x4B000434:0xBF5D5555 poke=0x4B000444:0xBC81F1FF poke=0x4B000428:0xBEAA5088 poke=0x4B000438:0xBF62AAAB poke=0x4B000448:0x3EA635D0 poke=0x4B00042C:0x3CC1B5AC poke=0x4B00043C:0xBF680000
// PON_FIXTURE sphere: poke=0x4B00044C:0xBED81AE9 poke=0x4B000450:0x3E730CE0 poke=0x4B000460:0xBF6D5555 poke=0x4B000470:0x3E948CE1 poke=0x4B000454:0xBEA167B9 poke=0x4B000464:0xBF72AAAB poke=0x4B000474:0xBD3A9401 poke=0x4B000458:0x3E51E59D poke=0x4B000468:0xBF780000 poke=0x4B000478:0xBE0F059F
// PON_FIXTURE sphere: poke=0x4B00045C:0xBD0706EF poke=0x4B00046C:0xBF7D5555 poke=0x4B00047C:0x3E0F7FCF
// PON_FIXTURE shapes: out=0x5C001000:1@0:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0x3E800000|0|0x40000000|0xC0000000}
// PON_FIXTURE shapes: out=0x5C001000:1@4:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0x3E800000|0|0x3F400000}
// PON_FIXTURE shapes: out=0x5C001000:1@8:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0x3E800000|0x3DCCCCCD}
// PON_FIXTURE shapes: out=0x5C001000:1@12:{0x3F000001|0x3F000002|0x3F000003|0x3F000004|0x3F000005}
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}

// ---- helpers -------------------------------------------------------------------------------------
static inline hkQuadReal hkPen_unit(hkQuadReal v) {
    return hkQuadSplat(hkInvSqrtNewtonM(hkLengthSq3M(v))) * v;
}
static inline void hkPen_freeList(hkArray<hkVector4>& a) {
    if (a.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a.m_data, (a.m_capacityAndFlags & 0x7FFFFFFF) << 4, HK_MEMCLASS_ARRAY);
}
// Lanes (minI, other, third) of a vector's smallest |x|, |y|, |z| (ties to the
// lower lane) and the vector (third, -other) turned into those: a direction
// perpendicular to e.
static inline void hkPen_perpendicular(const hkVector4& e, f32* out) {
    f32 ax = __builtin_fabsf(e.m_quad[0]);
    f32 ay = __builtin_fabsf(e.m_quad[1]);
    f32 az = __builtin_fabsf(e.m_quad[2]);
    int minI = 0, other = 1, third = 2;
    f32 m = ax;
    if (ay < ax) {
        other = 0;
        m = ay;
        minI = 1;
    }
    if (az < m) {
        third = minI;
        minI = 2;
    }
    out[minI] = 0.0f;
    out[other] = e.m_quad[third];
    out[third] = -e.m_quad[other];
}

// ---- polytope -----------------------------------------------------------------------------------
// The face with the smallest distance (the first of equal ones).
// PON_TEST: conv=thiscall this=0x4F000100 ret=ptr use=tet poke=0x4F0002B4:{1|2|3|4|0|5|6|9|12} seeds=200
// PON_TEST: poke=0x4F0002D0:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000} poke=0x4F000320:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000} poke=0x4F000370:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000} poke=0x4F0003C0:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000}
PON_FUNC(0x001A42E0) hkPolytopeFace* hkPolytope::findClosestFace() {
    hkPolytopeFace* faces = m_faces.m_data;
    hkPolytopeFace* best = faces;
    f32 d = faces[0].m_distance;
    for (int i = 1; i < m_faces.m_size; i++) {
        if (faces[i].m_distance < d) {
            best = &faces[i];
            d = faces[i].m_distance;
        }
    }
    return best;
}

// The face's distance d of the point: beyond lo (strictly) it is seen (1; hi
// shrinks to d), else not (2; lo grows to d + 1e-5); 4 if the window closed.
// PON_TEST: conv=thiscall this=0x4F0002C0 args=0x40000100,0x40100100,0x40200100 ret=int use=tet seeds=300
// PON_TEST: poke=0x4F0002C0:{0xBCCEAF00|0} poke=0x4F0002C4:{0xBE34D8E1|0} poke=0x4F0002C8:{0xBF7BE4E1|0}
// PON_TEST: poke=0x40000100:{0|0x3DCCCCCD|0xBF000000|0x7FC00000|0x3F800000} poke=0x40000104:{0|0x3E000000|0xBE800000|0|0x3E800000} poke=0x40000108:{0xC0000000|0|0xBED85C80|0xBEE00000|0xBF000000}
// PON_TEST: poke=0x40100100:{0x3727C5AC|0x3E800000|0xBF800000|0x7FC00000|0x3F800000|0} poke=0x40200100:{0x7F7FFFFF|0x3F000000|0x3ED85C80|0x3727C5AC|0x7FC00000}
PON_FUNC(0x001A58D0) int hkPolytopeFace::classify(const hkVector4& point, f32& lo, f32& hi) {
    f32 d = hkDot3M(m_normal.m_quad, point.m_quad - m_edges[0].m_vertex->m_position.m_quad);
    int r;
    if (d > lo) {
        if (d < hi)
            hi = d;
        r = 1;
    } else {
        x87 t = (x87)d + g_hkPolytopeClassifyEps_002B1A10;
        if (t > (x87)lo)
            lo = (f32)t;
        r = 2;
    }
    if (lo >= hi)
        return 4;
    return r;
}

// Clears the faces' states and the vertices' horizon edges.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=tet poke=0x4F0002B4:{0|1|4} poke=0x4F002214:{0|1|5}
// PON_TEST: poke=0x4F000304:0x01020304 poke=0x4F000354:0x02 poke=0x4F002220:0x4F000324 poke=0x4F002240:0x4F000324
PON_FUNC(0x001A5970) void hkPolytope::resetStates() {
    for (int i = 0; i < m_faces.m_size; i++)
        m_faces.m_data[i].m_state = 0;
    for (int i = 0; i < m_vertices.m_size; i++)
        m_vertices.m_data[i].m_horizon = 0;
}

// From a face seen from the point: classifies its unvisited neighbours,
// recurses into the seen ones, records the edges towards unseen ones (the
// horizon: count, last edge, the edge in its vertex); the face is freed. 2 if
// a classification failed.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40000200,{0x4F0002C0|0x4F000310|0x4F000360|0x4F0003B0},0x40100100 ret=int use=tet seeds=300
// PON_TEST: execute=0x001A58D0 stub=0x001A59E0:{0|0|2} poke=0x40000100:{0|2}
// PON_TEST: poke=0x4F000100:{0x3727C5AC|0|0x3F000000} poke=0x4F000104:{0x7F7FFFFF|0x3F000000|0x3E800000} poke=0x4F00010C:{0|3}
// PON_TEST: poke=0x4F000304:{0|0|1|2|3} poke=0x4F000354:{0|2|0|1} poke=0x4F0003A4:{0|0|2} poke=0x4F0003F4:{0|4|0|2|0|1}
// PON_TEST: poke=0x40100100:{0|0x40000000|0xC0400000|0x3E800000} poke=0x40100104:{0|0x40000000|0x40400000|0x3E800000} poke=0x40100108:{0xC0400000|0x40000000|0|0x3E800000}
PON_FUNC(0x001A59E0) int hkPolytope::floodVisible(int* numHorizon, hkPolytopeEdge** horizon, hkPolytopeFace* face,
                                                  const hkVector4* point) {
    int r = 0;
    for (int k = 0; k < 3; k++) {
        hkPolytopeEdge* twin = face->m_edges[k].m_twin;
        hkPolytopeFace* neighbour = twin->m_face;
        if (neighbour->m_state == 0) {
            u8 c = (u8)neighbour->classify(*point, m_lo, m_hi);
            neighbour->m_state = c;
            if (c == 1) {
                r = floodVisible(numHorizon, horizon, neighbour, point);
                if (r == 2)
                    break;
            } else if (c == 4) {
                r = 2;
                break;
            }
        }
        if (neighbour->m_state == 2) {
            twin->m_vertex->m_horizon = twin;
            (*numHorizon)++;
            *horizon = twin;
        }
    }
    face->m_distance = 3.40282346638528859812e+38f;
    m_freeFaces.m_data[m_freeFaces.m_size] = face;
    m_freeFaces.m_size++;
    return r;
}

// n faces into the list: freed ones first (from the end), then new ones.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40400100,{0|1|3|5} ret=void use=tet
// PON_TEST: poke=0x40400100:0x40500100 poke=0x40400104:{0|1} poke=0x4F00010C:{0|1|2|4} poke=0x4F000114:0x4F0002C0 poke=0x4F000118:0x4F000360 poke=0x4F00011C:0x4F000310 poke=0x4F000120:0x4F0003B0
PON_FUNC(0x001A5AB0) void hkPolytope::allocFaces(hkArray<hkPolytopeFace*>* faces, int n) {
    int k = m_freeFaces.m_size - 1;
    if (n == 0)
        return;
    while (k >= 0) {
        faces->m_data[faces->m_size] = m_freeFaces.m_data[k];
        faces->m_size++;
        m_freeFaces.m_size--;
        n--;
        k--;
        if (n == 0)
            break;
    }
    for (; n > 0; n--) {
        int i = m_faces.m_size;
        m_faces.m_size = i + 1;
        faces->m_data[faces->m_size] = &m_faces.m_data[i];
        faces->m_size++;
    }
}

// The plane through the edges' vertices: (v0 - v1) x (v1 - v2), unit; the
// distance of v0 along it.
// PON_TEST: conv=thiscall this=0x4F0002C0 ret=void use=tet
// PON_TEST: poke=0x4F002210:{0x3F800000|0x40000000|0|0x3F800000} poke=0x4F002234:{0x3F000000|0x3F000000|0xBF800000} poke=0x4F002258:{0xBE800000|0x3F800000|0xBE800000}
PON_FUNC(0x001A5B30) void hkPolytopeFace::computePlane() {
    hkQuadReal v1 = m_edges[1].m_vertex->m_position.m_quad;
    const hkVector4& v0 = m_edges[0].m_vertex->m_position;
    hkQuadReal v2 = m_edges[2].m_vertex->m_position.m_quad;
    hkQuadReal n = hkCrossM(v0.m_quad - v1, v1 - v2);
    m_normal.m_quad = hkPen_unit(n);
    m_distance = hkDot3M(m_normal.m_quad, v0.m_quad);
}

// From a face, walks over edges the origin lies outside of (by more than
// 1e-4) to a neighbour not much closer (0.9 of the start's distance, or any
// for a start on or behind the origin), until an edge-less face or a face
// visited twice.
// PON_TEST: conv=thiscall this=0x4F000100 args={0x4F0002C0|0x4F000310|0x4F000360|0x4F0003B0} ret=ptr use=tet execute=0x001A5970 seeds=300
// PON_TEST: poke=0x4F0002C0:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F0002C4:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F0002C8:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000310:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000314:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000318:{0x3F800000|0|0xBF800000|0x3F3504F3}
// PON_TEST: poke=0x4F000360:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000364:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000368:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F0003B0:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F0003B4:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F0003B8:{0x3F800000|0|0xBF800000|0x3F3504F3}
// PON_TEST: poke=0x4F0002D0:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000} poke=0x4F000320:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000} poke=0x4F000370:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000} poke=0x4F0003C0:{0x3ED85C80|0x3E83C9D7|0x3EE6C7A9|0|0xBE800000|0x7FC00000}
PON_FUNC(0x001A5C20) hkPolytopeFace* hkPolytope::descend(hkPolytopeFace* start) {
    resetStates();
    hkPolytopeFace* face = start;
    hkPolytopeEdge* skip = 0;
    u8 done = 0;
    for (;;) {
        if (done)
            return face;
        face->m_state = 3;
        int k;
        for (k = 0; k < 3; k++) {
            hkPolytopeEdge* e = &face->m_edges[k];
            if (e == skip)
                continue;
            hkQuadReal v = e->m_vertex->m_position.m_quad;
            hkQuadReal d = e->m_next->m_vertex->m_position.m_quad - v;
            f32 s = hkDot3M(hkCrossM(d, face->m_normal.m_quad), v);
            if (!(s < g_hkPolytopeEdgeEps_00283BC4))
                continue;
            hkPolytopeFace* neighbour = e->m_twin->m_face;
            if (!(start->m_distance > 0.0f) ||
                !((x87)start->m_distance * g_hkPolytopeDescendFactor_002828EC > (x87)neighbour->m_distance)) {
                skip = face->m_edges[k].m_twin;
                done = neighbour->m_state == 3;
                face = neighbour;
                break;
            }
        }
        if (k == 3)
            return face;
    }
}

// The horizon of the point as seen from the face: 2 if the face does not
// see it (or a classification failed), else floodVisible's result.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40000200,{0x4F0002C0|0x4F000310|0x4F000360|0x4F0003B0},0x40100100 ret=int use=tet
// PON_TEST: execute=0x001A58D0 stub=0x001A59E0:{0|2}
// PON_TEST: poke=0x40100100:{0|0x40000000|0xC0400000|0x3E800000} poke=0x40100104:{0|0x40000000|0x40400000|0x3E800000} poke=0x40100108:{0xC0400000|0x40000000|0|0x3E800000}
PON_FUNC(0x001A5D40) int hkPolytope::beginHorizon(int* numHorizon, hkPolytopeEdge** horizon, hkPolytopeFace* face,
                                                  const hkVector4* point) {
    *horizon = 0;
    *numHorizon = 0;
    m_hi = 3.40282346638528859812e+38f;
    m_lo = 9.99999974737875163555e-06f;
    u8 c = (u8)face->classify(*point, m_lo, m_hi);
    face->m_state = c;
    if (c == 1)
        return floodVisible(numHorizon, horizon, face, point);
    return 2;
}

// The cone of new faces from the horizon edges (followed through the
// vertices' horizon links) to the new vertex: links, twins, planes. 2 if the
// horizon was not closed (or ran out).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40400100,3,{0x4F000324|0x4F000324|0x4F0003C4|0},0x40600100 ret=int use=tet
// PON_TEST: execute=0x001A5B30 execute=0x001A5970 poke=0x4F002220:0x4F000324 poke=0x4F002240:0x4F0003C4 poke=0x4F002260:0x4F000394
// PON_TEST: poke=0x40400100:0x40500100 poke=0x40400104:{3|3|2|0|1} poke=0x40500100:0x4F000400 poke=0x40500104:0x4F000450 poke=0x40500108:0x4F0004A0
// PON_TEST: poke=0x40600100:0x4F002290 poke=0x4F002290:0 poke=0x4F002294:0 poke=0x4F002298:{0xC0000000|0xBF800000} poke=0x4F002214:{5|5|4}
PON_FUNC(0x001A5DB0) int hkPolytope::buildCone(hkArray<hkPolytopeFace*>* faces, int, hkPolytopeEdge* horizon,
                                               hkPolytopeVertex** vertex) {
    int r = 0;
    hkPolytopeEdge* e = horizon;
    for (int i = 0; i < faces->m_size;) {
        if (!e) {
            r = 2;
            break;
        }
        hkPolytopeFace** data = faces->m_data;
        hkPolytopeFace* face = data[i];
        hkPolytopeFace* next = i + 1 < faces->m_size ? data[i + 1] : data[0];
        i++;
        face->m_edges[0].m_face = face;
        face->m_edges[1].m_face = face;
        face->m_edges[2].m_face = face;
        face->m_edges[1].m_next = &face->m_edges[2];
        face->m_edges[2].m_next = &face->m_edges[0];
        face->m_edges[0].m_next = &face->m_edges[1];
        face->m_edges[0].m_vertex = e->m_next->m_vertex;
        face->m_edges[1].m_vertex = e->m_vertex;
        face->m_edges[2].m_vertex = *vertex;
        e->m_twin = &face->m_edges[0];
        face->m_edges[0].m_twin = e;
        next->m_edges[1].m_twin = &face->m_edges[2];
        face->m_edges[2].m_twin = &next->m_edges[1];
        face->computePlane();
        hkPolytopeVertex* v = e->m_next->m_vertex;
        e = v->m_horizon;
        v->m_horizon = 0;
    }
    resetStates();
    if (horizon == e)
        return r;
    return 2;
}

// The tetrahedron of the four vertices (the table's links); faces turned
// outwards when vertex 0 lies above face 3 (vertices 0 and 1 swapped).
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=tet execute=0x001A5B30
// PON_TEST: poke=0x4F002230:{0xBF400000|0x40000000} poke=0x4F002234:{0x3F000000|0x3F800000} poke=0x4F002270:{0x3E000000|0xBF800000}
PON_FUNC(0x001A5E80) void hkPolytope::initTetrahedron() {
    m_faces.m_size = 4;
    const s32* t = g_hkPolytopeTetrahedron_002B1A20;
    for (hkPolytopeFace* f = m_faces.m_data; f != m_faces.m_data + m_faces.m_size; f++) {
        f->m_edges[0].m_next = &f->m_edges[1];
        f->m_edges[1].m_next = &f->m_edges[2];
        f->m_state = 0;
        f->m_edges[2].m_next = &f->m_edges[0];
        for (hkPolytopeEdge* e = f->m_edges; e < (hkPolytopeEdge*)&f->m_state; e++, t += 3) {
            e->m_face = f;
            e->m_vertex = (hkPolytopeVertex*)((u8*)m_vertices.m_data + t[0]);
            e->m_twin = (hkPolytopeEdge*)((u8*)m_faces.m_data + t[1] + t[2] + 0x14);
        }
    }
    m_faces.m_data[3].computePlane();
    hkPolytopeVertex* v = m_vertices.m_data;
    hkPolytopeFace* faces = m_faces.m_data;
    if (hkDot3M(v[0].m_position.m_quad - v[1].m_position.m_quad, faces[3].m_normal.m_quad) > 0.0f) {
        faces[2].m_edges[0].m_vertex = &v[1];
        faces[1].m_edges[0].m_vertex = &v[1];
        faces[0].m_edges[0].m_vertex = &v[1];
        hkPolytopeVertex* v0 = m_vertices.m_data;
        faces[3].m_edges[0].m_vertex = v0;
        faces[1].m_edges[1].m_vertex = v0;
        faces[0].m_edges[2].m_vertex = v0;
    }
    hkPolytopeFace* f = m_faces.m_data;
    for (int i = 4; i != 0; i--, f++)
        f->computePlane();
}

// The four vertices (no horizon links), then the tetrahedron.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40100100,0x40200100,0x40300100 ret=ptr execute=0x001A5E80
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF800000} poke=0x40000104:0x3E800000 poke=0x40000108:0xBF000000 poke=0x4000010C:0
// PON_TEST: poke=0x40100100:{0xBF400000|0x3F400000} poke=0x40100104:0x3F000000 poke=0x40100108:0xBF000000 poke=0x4010010C:0
// PON_TEST: poke=0x40200100:0 poke=0x40200104:0xBF800000 poke=0x40200108:0xBE800000 poke=0x4020010C:0
// PON_TEST: poke=0x40300100:0x3E000000 poke=0x40300104:0 poke=0x40300108:0x3F800000 poke=0x4030010C:0
PON_FUNC(0x001A4BB0) hkPolytope::hkPolytope(const hkVector4& a, const hkVector4& b, const hkVector4& c,
                                            const hkVector4& d) {
    m_freeFaces.m_data = m_freeFacesStorage;
    m_freeFaces.m_size = 0;
    m_freeFaces.m_capacityAndFlags = (s32)0x80000064;
    m_faces.m_data = m_facesStorage;
    m_faces.m_size = 0;
    m_faces.m_capacityAndFlags = (s32)0x80000064;
    m_vertices.m_data = m_verticesStorage;
    m_vertices.m_size = 0;
    m_vertices.m_capacityAndFlags = (s32)0x80000037;
    m_vertices.m_size = 4;
    m_vertices.m_data[0].m_position = a;
    m_vertices.m_data[0].m_horizon = 0;
    m_vertices.m_data[1].m_position = b;
    m_vertices.m_data[1].m_horizon = 0;
    m_vertices.m_data[2].m_position = c;
    m_vertices.m_data[2].m_horizon = 0;
    m_vertices.m_data[3].m_position = d;
    m_vertices.m_data[3].m_horizon = 0;
    initTetrahedron();
}

// Frees the arrays' storage if owned (never: the arrays stay in place).
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=mem
// PON_TEST: poke=0x4F000108:0x4D000000 poke=0x4F000110:{4|0x80000004|0} poke=0x4F0002B0:0x4D100000 poke=0x4F0002B8:{2|0x80000003|5}
// PON_TEST: poke=0x4F002200:0x4D200000 poke=0x4F002208:{0x80000037|7|1}
PON_FUNC(0x001A4AF0) hkPolytope::~hkPolytope() {
    if (m_vertices.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_vertices.m_data, (m_vertices.m_capacityAndFlags & 0x7FFFFFFF) << 5,
                                             HK_MEMCLASS_ARRAY);
    if (m_faces.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_faces.m_data, (m_faces.m_capacityAndFlags & 0x7FFFFFFF) * 0x50,
                                             HK_MEMCLASS_ARRAY);
    if (m_freeFaces.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_freeFaces.m_data, (m_freeFaces.m_capacityAndFlags & 0x7FFFFFFF) << 2,
                                             HK_MEMCLASS_ARRAY);
}

// A new vertex at the point and the cone of numHorizon new faces from the
// horizon to it (the faces' list in place, 100). Dead (0x001A604F-0x001A6067):
// freeing the list's storage: its capacity keeps the not-owned bit set here
// (allocFaces and buildCone never change it).
// PON_TEST: conv=thiscall this=0x4F000100 args={3|3|2},{0x4F000324|0x4F000324|0x4F0003C4},0x40100100 ret=int use=tet
// PON_TEST: dead=0x001A604F-0x001A6067 execute=0x001A5AB0 execute=0x001A5DB0 poke=0x4F002220:0x4F000324 poke=0x4F002240:0x4F0003C4 poke=0x4F002260:0x4F000394 poke=0x4F00010C:{1|0} poke=0x4F000114:0x4F0002C0
// PON_TEST: poke=0x40100100:{0|0x3E800000} poke=0x40100104:0 poke=0x40100108:{0xC0000000|0xBF800000} poke=0x4010010C:0
PON_FUNC(0x001A5FD0) int hkPolytope::addVertex(int numHorizon, hkPolytopeEdge* horizon, const hkVector4* point) {
    int i = m_vertices.m_size;
    m_vertices.m_size = i + 1;
    hkPolytopeVertex* v = &m_vertices.m_data[i];
    v->m_horizon = 0;
    v->m_position = *point;
    struct {
        hkArray<hkPolytopeFace*> m_array;
        hkPolytopeFace* m_storage[100];
    } faces;
    faces.m_array.m_size = 0;
    faces.m_array.m_data = faces.m_storage;
    faces.m_array.m_capacityAndFlags = (s32)0x80000064;
    allocFaces(&faces.m_array, numHorizon);
    int r = buildCone(&faces.m_array, numHorizon, horizon, &v);
    if (faces.m_array.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(faces.m_array.m_data, (faces.m_array.m_capacityAndFlags & 0x7FFFFFFF) << 2,
                                             HK_MEMCLASS_ARRAY);
    return r;
}

// ---- the solver ------------------------------------------------------------------------------------
// Appends a support point to the simplex (and its difference to the points).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100 ret=void use=pen poke=0x4D000080:{0|1|3}
PON_FUNC(0x001A43C0) void hkPenetrationSolver::addVertex(const hkPenetrationSupport& s) {
    m_points[m_simplex->m_numVertices].m_quad = s.m_pointA.m_quad - s.m_pointBinA.m_quad;
    m_simplex->m_pointsA[m_simplex->m_numVertices] = s.m_pointA;
    m_simplex->m_pointsB[m_simplex->m_numVertices] = s.m_pointB;
    m_simplex->m_numVertices++;
}

// x, y, z of out: (seed's next three linear congruential numbers / 2^31 + lo)
// * (hi - lo) (x87; `this` is not used).
// PON_TEST: conv=thiscall args={0|1|2|5|19|-7},{0xB8D1B717|0|0xBF800000},{0x38D1B717|0x3F800000|0x3E800000},0x40000100 ret=void
PON_FUNC(0x001A4430) void hkPenetrationSolver::randomVector(int seed, f32 lo, f32 hi, f32* out) {
    x87 range = (x87)hi - lo;
    u32 r1 = (0x3039u - (u32)seed * 0x3E39B193u) & 0x7FFFFFFF;
    u32 r2 = (0x3039u - r1 * 0x3E39B193u) & 0x7FFFFFFF;
    out[0] = (f32)(((x87)(s32)r1 * g_hkRandomScale_002A7744 + lo) * range);
    u32 r3 = (0x3039u - r2 * 0x3E39B193u) & 0x7FFFFFFF;
    out[1] = (f32)(((x87)(s32)r2 * g_hkRandomScale_002A7744 + lo) * range);
    out[2] = (f32)(((x87)(s32)r3 * g_hkRandomScale_002A7744 + lo) * range);
}

// A's vertex along the direction, B's against it (B's space) and in A's space.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40100100 ret=void use=pen execute=0x0019AE50 execute=0x0019AA00
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF000000|0|0x80000000} poke=0x40000104:{0|0x3F800000|0xBE800000} poke=0x40000108:{0xBF800000|0|0x3F000000} poke=0x4000010C:{0|0x3F800000}
PON_FUNC(0x001A44C0) void hkPenetrationSolver::getSupport(const hkVector4& direction, hkPenetrationSupport& out) {
    hkConvexVt(m_shapeA)->getSupportingVertex(direction, out.m_pointA);
    hkQuadReal negative = hkQuadNeg(direction.m_quad);
    hkQuadReal rx, ry, rz;
    hkTranspose3(m_aTb.m_rotation[0].m_quad, m_aTb.m_rotation[1].m_quad, m_aTb.m_rotation[2].m_quad, rx, ry, rz);
    hkVector4 dirB;
    dirB.m_quad = hkRotateInverseDir(rx, ry, rz, negative);
    hkConvexVt(m_shapeB)->getSupportingVertex(dirB, out.m_pointB);
    out.m_pointBinA.m_quad = hkTransformPosM(m_aTb, out.m_pointB.m_quad);
}

// The support points along the direction and against it; the one farther
// from the reference along its direction (that distance in m_distance).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40200100,0x40100100 ret=void use=pen execute=0x001A44C0 seeds=200
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF000000|0|0x80000000} poke=0x40000104:{0|0x3F800000|0xBE800000} poke=0x40000108:{0xBF800000|0|0x3F000000} poke=0x4000010C:0
// PON_TEST: poke=0x40200100:{0|0x3F000000|0xBF800000} poke=0x40200104:{0|0x3E800000} poke=0x40200108:{0|0xBF000000|0x3F800000} poke=0x4020010C:0
PON_FUNC(0x001A45A0) void hkPenetrationSolver::getSupportBothWays(const hkVector4& direction,
                                                                  const hkVector4& reference,
                                                                  hkPenetrationSupport& out) {
    hkVector4 negative;
    negative.m_quad = hkQuadNeg(direction.m_quad);
    hkPenetrationSupport s;
    getSupport(direction, s);
    getSupport(negative, out);
    f32 d1 = hkDot3M((s.m_pointA.m_quad - s.m_pointBinA.m_quad) - reference.m_quad, direction.m_quad);
    f32 d2 = hkDot3M((out.m_pointA.m_quad - out.m_pointBinA.m_quad) - reference.m_quad, negative.m_quad);
    if (!(d1 >= d2)) {
        out.m_distance = d2;
        return;
    }
    out.m_pointA = s.m_pointA;
    out.m_pointB = s.m_pointB;
    out.m_pointBinA = s.m_pointBinA;
    out.m_distance = d1;
}

// The first point: the support from B's centre towards A's (up if they
// coincide); true (the output: touching at it) if it is the origin.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40400100 ret=ptr use=pen execute=0x001A44C0 execute=0x001A43C0 seeds=200
// PON_TEST: poke=0x4D000080:0 poke=0x4F000130:{0x3E99999A|0|0x3FC00000|0|0x3C23D70A} poke=0x4F000134:{0x3E4CCCCD|0|0x3F000000|0|0} poke=0x4F000138:{0x3DCCCCCD|0|0xBE4CCCCD|0|0}
// PON_TEST: poke=0x4A000000:{0x002B1610|0x002B14C8|0x002B14C8} poke=0x4A100000:{0x002B1610|0x002B14C8}
PON_FUNC(0x001A4690) hkBool* hkPenetrationSolver::start(hkBool* result, hkPenetrationOutput& out) {
    hkVector4 dir;
    dir.m_quad = hkQuadNeg(m_aTb.m_translation.m_quad);
    if (hkLengthSq3M(dir.m_quad) <= g_hkPenetrationEps3_0027F138)
        dir.m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
    hkPenetrationSupport s;
    getSupport(dir, s);
    addVertex(s);
    const hkVector4* p = m_points;
    if (hkLengthSq3M(p->m_quad) <= g_hkPenetrationEps6_0029F0A8) {
        out.m_distance = __builtin_ia32_sqrtss((hkQuadReal){hkLengthSq3M(p->m_quad), 0.0f, 0.0f, 0.0f})[0];
        out.m_normal = dir;
        out.m_pointA = s.m_pointA;
        out.m_weight = 0.5f;
        result->m_bool = 1;
        return result;
    }
    result->m_bool = 0;
    return result;
}

// The second point: the support along the first point or against it,
// whichever lies farther from it.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=pen use=pts execute=0x001A44C0 execute=0x001A43C0 seeds=200 poke=0x4D000080:1
PON_FUNC(0x001A47D0) void hkPenetrationSolver::growToSegment() {
    const hkVector4* first = m_points;
    hkPenetrationSupport s1;
    getSupport(*first, s1);
    f32 d1 = hkLengthSq3M((s1.m_pointA.m_quad - s1.m_pointBinA.m_quad) - m_points[0].m_quad);
    hkVector4 negative;
    negative.m_quad = hkQuadNeg(first->m_quad);
    hkPenetrationSupport s2;
    getSupport(negative, s2);
    f32 d2 = hkLengthSq3M((s2.m_pointA.m_quad - s2.m_pointBinA.m_quad) - m_points[0].m_quad);
    if (!(d1 >= d2))
        addVertex(s2);
    else
        addVertex(s1);
}

// The third point: the farther support (both ways) of two unit directions
// perpendicular to the segment, the one farther from the first point.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=pen use=pts execute=0x001A45A0 execute=0x001A43C0 seeds=300 poke=0x4D000080:2
// PON_TEST: poke=0x4D100000:{0xBF800000|0x3F000000|0|0x3F800000|0x3F800000} poke=0x4D100004:{0x3E800000|0|0xBF000000|0x3F800000|0} poke=0x4D100008:{0xBF000000|0x3F800000|0|0x3F800000|0}
// PON_TEST: poke=0x4D100010:{0x3F800000|0xBF000000|0x3E800000|0|0x3F800000} poke=0x4D100014:{0x3F000000|0|0x3E800000|0|0x3F800000} poke=0x4D100018:{0xBF000000|0x3F000000|0x3E800000|0|0x3F800000}
PON_FUNC(0x001A48C0) void hkPenetrationSolver::growToTriangle() {
    hkVector4 e;
    e.m_quad = m_points[0].m_quad - m_points[1].m_quad;
    hkVector4 v;   // (w left as it is)
    hkPen_perpendicular(e, (f32*)&v);
    hkVector4 n;
    n.m_quad = hkCrossM(e.m_quad, v.m_quad);
    v.m_quad = hkPen_unit(v.m_quad);
    n.m_quad = hkPen_unit(n.m_quad);
    hkPenetrationSupport s1, s2;
    getSupportBothWays(v, m_points[0], s1);
    getSupportBothWays(n, m_points[0], s2);
    if (s1.m_distance > s2.m_distance)
        addVertex(s1);
    else
        addVertex(s2);
}

// The simplex grown to a tetrahedron enclosing the origin (each degenerate
// step retried at most once from a smaller simplex), then the polytope
// expanded along its closest face until converged. Returns 0 (output set;
// in the polytope phase: converged), 1 (polytope full), 2 (failed / gave
// up after 20 restarts; the restarts move B by a tiny random offset).
// Dead (0x001A524A-0x001A5265, 0x001A527B-0x001A5296, 0x001A5776-0x001A5791,
// 0x001A57A7-0x001A57C2): freeing the point lists' storage: their capacity is
// set to 0x80000037 here and never changes (appends do not check it).
// PON_TEST: conv=thiscall this={0x4F000100|0x4F000100|0x4F000100|0x4F000100|0x4F000100|0x4F000100|0x4F000100|0x4F100100}
// PON_TEST: args=0x40400100 ret=int use=pen use=pts use=shapes use=exact seeds=700 poke=0x4D000080:{0|0|0|1|1|2|3|3|4|4|5}
// PON_TEST: poke=0x4D100008:{0|0|0xBF000000} poke=0x4D100018:{0|0|0x3F000000} poke=0x4D100028:{0|0|0x3F000000} poke=0x4D100038:{0|0|0x3F000000}
// PON_TEST: poke=0x4D100004:{0|0|0x3E800000} poke=0x4D100014:{0|0|0x3F000000} poke=0x4D100024:{0|0|0xBF800000}
// PON_TEST: poke=0x4F00014C:{0|1|1|5|5|19|19|19} use=sphere execute=0x0019B1F0 dead=0x001A524A-0x001A5265 dead=0x001A527B-0x001A5296 dead=0x001A5776-0x001A5791 dead=0x001A57A7-0x001A57C2
// PON_TEST: execute=0x001A4690 execute=0x001A47D0 execute=0x001A48C0 execute=0x001A45A0 execute=0x001A44C0 execute=0x001A43C0
// PON_TEST: execute=0x001A4BB0 execute=0x001A42E0 execute=0x001B6AF0 execute=0x001A5D40 execute=0x001A5FD0 execute=0x001A5C20
// PON_TEST: execute=0x0019D490 execute=0x001A4AF0 execute=0x0019AE50 execute=0x0019AA00
// PON_TEST: out=0x001A4430:3@0:{0x38D1B717|0xB8000000} out=0x001A4430:3@4:{0|0x38000000} out=0x001A4430:3@8:{0xB851B717|0x38800000} out=0x001A4430:3@12:{0}
PON_FUNC(0x001A4CB0) int hkPenetrationSolver::solve(hkPenetrationOutput& out) {
    int last;
    hkVector4 normal;
    hkPenetrationSupport s;
    f32 w[3];
restart:
    last = -1;
    switch (m_simplex->m_numVertices) {
    case 0:
        goto grow0;
    case 1:
        goto grow1;
    case 2:
        goto grow2;
    case 3:
        goto grow3;
    case 4:
        goto check4;
    default:
        goto polytope;
    }
check4: {
    const hkVector4* m = m_points;
    hkQuadReal a = m[0].m_quad - m[1].m_quad;
    hkQuadReal b = m[1].m_quad - m[2].m_quad;
    normal.m_quad = hkCrossM(a, b);
    f32 d = hkDot3M(m[3].m_quad - m[0].m_quad, normal.m_quad);
    if (!(__builtin_fabsf(d) <= g_hkPenetrationEps3_0027F138))
        goto polytope;
    if (last >= 3)
        return 2;
    m_simplex->m_numVertices--;
}
grow3: {
    const hkVector4* m = m_points;
    hkQuadReal a = m[0].m_quad - m[1].m_quad;
    hkQuadReal b = m[1].m_quad - m[2].m_quad;
    normal.m_quad = hkCrossM(a, b);
    if (hkLengthSq3M(normal.m_quad) != 0.0f) {
        last = 3;
        getSupportBothWays(normal, m_points[0], s);
        if (s.m_distance < g_hkPenetrationEps3_0027F138)
            goto touching;
        int i = m_simplex->m_numVertices;
        m_points[i].m_quad = s.m_pointA.m_quad - s.m_pointBinA.m_quad;
        m_simplex->m_pointsA[m_simplex->m_numVertices] = s.m_pointA;
        m_simplex->m_pointsB[m_simplex->m_numVertices] = s.m_pointB;
        m_simplex->m_numVertices++;
        goto check4;
    }
    if (last >= 2)
        goto segment;
    m_simplex->m_numVertices--;
}
grow2:
    if (!(hkLengthSq3M(m_points[0].m_quad - m_points[1].m_quad) <= g_hkPenetrationEps6_0029F0A8)) {
        last = 2;
        growToTriangle();
        goto grow3;
    }
    if (last >= 2)
        return 2;
    m_simplex->m_numVertices--;
grow1:
    if (!(hkLengthSq3M(m_points[0].m_quad) <= g_hkPenetrationEps6_0029F0A8)) {
        last = 1;
        growToSegment();
        goto grow2;
    }
    if (last >= 0)
        return 2;
    m_simplex->m_numVertices--;
grow0: {
    hkBool done;
    if (start(&done, out)->m_bool)
        return 0;
    last = 0;
    goto grow1;
}

touching: {
    // The origin on the triangle: its normal, the barycentric point on A.
    hkQuadReal n = hkPen_unit(normal.m_quad);
    out.m_distance = 0.0f;
    out.m_normal.m_quad = n;
    hkCollideTriangleUtil_calcBarycentricCoordinates(g_hkVectorZero_0037B7C0, m_points[0], m_points[1], m_points[2], w);
    const hkPenetrationSimplex* sx = m_simplex;
    out.m_pointA.m_quad = (hkQuadSplat(w[0]) * sx->m_pointsA[0].m_quad + hkQuadSplat(w[1]) * sx->m_pointsA[1].m_quad) +
                          hkQuadSplat(w[2]) * sx->m_pointsA[2].m_quad;
    out.m_weight = 0.5f;
    return 0;
}

segment: {
    // The origin on the segment: a normal perpendicular to it, the point on A
    // weighted by the first point's 1-norm (the weight's sum doubles it).
    out.m_distance = 0.0f;
    hkVector4 e;
    e.m_quad = m_points[0].m_quad - m_points[1].m_quad;
    hkPen_perpendicular(e, (f32*)&out.m_normal);
    out.m_normal.m_quad = hkPen_unit(out.m_normal.m_quad);
    hkQuadReal am = hkQuadAbs(m_points[0].m_quad);
    f32 s0 = am[2] + (am[1] + am[0]);
    f32 t = (f32)((x87)s0 / (((x87)s0 + s0) + g_hkPenetrationSegmentEps_002B19EC));
    const hkPenetrationSimplex* sx = m_simplex;
    hkQuadReal ts = hkQuadSplat(t);
    out.m_pointA.m_quad = (g_hkQuadOne_002B09F0.m_quad - ts) * sx->m_pointsA[0].m_quad + ts * sx->m_pointsA[1].m_quad;
    out.m_weight = 0.5f;
    return 0;
}

polytope: {
    hkPolytope poly(m_points[0], m_points[1], m_points[2], m_points[3]);
    struct List {
        hkArray<hkVector4> m_array;
        u32 m_0C;
        hkVector4 m_storage[55];
    };
    List listA, listB;
    int flag = 0;
    listA.m_array.m_data = listA.m_storage;
    listA.m_array.m_capacityAndFlags = (s32)0x80000037;
    listA.m_array.m_size = 4;
    listA.m_storage[0] = m_simplex->m_pointsA[0];
    listA.m_storage[1] = m_simplex->m_pointsA[1];
    listA.m_storage[2] = m_simplex->m_pointsA[2];
    listA.m_storage[3] = m_simplex->m_pointsA[3];
    listB.m_array.m_data = listB.m_storage;
    listB.m_array.m_capacityAndFlags = (s32)0x80000037;
    listB.m_array.m_size = 4;
    listB.m_storage[0] = m_simplex->m_pointsB[0];
    listB.m_storage[1] = m_simplex->m_pointsB[1];
    listB.m_storage[2] = m_simplex->m_pointsB[2];
    listB.m_storage[3] = m_simplex->m_pointsB[3];
    hkPolytopeFace* face;
    for (;;) {
        face = poly.findClosestFace();
        getSupport(face->m_normal, s);
        hkVector4 p;
        p.m_quad = s.m_pointA.m_quad - s.m_pointBinA.m_quad;
        hkMatrix3 d;
        d.m_col[0].m_quad = p.m_quad - face->m_edges[0].m_vertex->m_position.m_quad;
        d.m_col[1].m_quad = p.m_quad - face->m_edges[1].m_vertex->m_position.m_quad;
        d.m_col[2].m_quad = p.m_quad - face->m_edges[2].m_vertex->m_position.m_quad;
        hkVector4 heights;
        heights.setRotatedInverseDir(d, face->m_normal);
        if (hkQuadSignMask((hkQuadReal)(heights.m_quad < g_hkPenetrationTolerance_002E4790.m_quad)) & 7)
            break;
        int numHorizon;
        hkPolytopeEdge* horizon;
        int r = poly.beginHorizon(&numHorizon, &horizon, face, &p);
        if (r == 0) {
            if (!(poly.m_vertices.m_size < (poly.m_vertices.m_capacityAndFlags & 0x7FFFFFFF))) {
                flag = 1;
                break;
            }
            if ((poly.m_faces.m_capacityAndFlags & 0x7FFFFFFF) - poly.m_faces.m_size + poly.m_freeFaces.m_size <
                numHorizon) {
                flag = 1;
                break;
            }
            r = poly.addVertex(numHorizon, horizon, &p);
            listA.m_array.m_data[listA.m_array.m_size++] = s.m_pointA;
            listB.m_array.m_data[listB.m_array.m_size++] = s.m_pointB;
            if (r == 0)
                continue;
        }
        // Restart: from one point, then (up to 20 times) from none with B
        // moved by a random offset of up to 1e-4.
        int n = ++m_retries;
        if (n == 1) {
            m_simplex->m_numVertices = n;
        } else {
            if (n >= 20) {
                flag = 2;
                break;
            }
            m_simplex->m_numVertices = 0;
            hkVector4 offset;
            randomVector(m_retries, -9.99999974737875163555e-05f, 9.99999974737875163555e-05f, (f32*)&offset);
            offset.m_quad = offset.m_quad + m_aTb.m_translation.m_quad;
            m_aTb.m_translation = offset;
        }
        hkPen_freeList(listB.m_array);
        hkPen_freeList(listA.m_array);
        goto restart;
    }

    // The face's triangle; while the origin's projection lies outside it,
    // descend to a neighbour (at most ten times).
    for (int iter = 0;;) {
        m_points[0] = face->m_edges[0].m_vertex->m_position;
        m_points[1] = face->m_edges[1].m_vertex->m_position;
        m_points[2] = face->m_edges[2].m_vertex->m_position;
        hkCollideTriangleUtil_calcBarycentricCoordinates(g_hkVectorZero_0037B7C0, m_points[0], m_points[1],
                                                         m_points[2], w);
        if (!(w[0] < 0.0f) && !(w[1] < 0.0f) && !(w[2] < 0.0f))
            break;
        face = poly.descend(face);
        if (++iter >= 10)
            break;
    }
    hkPolytopeVertex* verts = poly.m_vertices.m_data;
    for (int k = 0; k < 3; k++) {
        int i = (s32)((u8*)face->m_edges[k].m_vertex - (u8*)verts) >> 5;
        m_simplex->m_pointsA[k] = listA.m_array.m_data[i];
        m_simplex->m_pointsB[k] = listB.m_array.m_data[i];
    }
    m_simplex->m_numVertices = 3;
    const hkPenetrationSimplex* sx = m_simplex;
    out.m_pointA.m_quad = (hkQuadSplat(w[0]) * sx->m_pointsA[0].m_quad + hkQuadSplat(w[1]) * sx->m_pointsA[1].m_quad) +
                          hkQuadSplat(w[2]) * sx->m_pointsA[2].m_quad;
    out.m_distance = -face->m_distance;
    out.m_normal.m_quad = hkQuadNeg(face->m_normal.m_quad);
    hkPen_freeList(listB.m_array);
    hkPen_freeList(listA.m_array);
    return flag;
}
}

// The penetration of two convex shapes (B in A's space) from the GJK
// solver's simplex (cdecl): the solver on the stack, timed "TtPenetration".
// PON_TEST: args=ptr,ptr,0x40000100,ptr,ptr,ptr ret=int use=timer deref=0x001A4CB0:ecx:0x54
// PON_TEST: poke=0x40000100:0x3F800000 poke=0x40000114:0x3F800000 poke=0x40000128:0x3F800000 poke=0x40000130:{0x3E800000|0} poke=0x40000134:0x3F000000
PON_FUNC(0x001A5810) int hkPenetration_calcPenetration(const hkShape* shapeA, const hkShape* shapeB,
                                                       const hkTransform& aTb, hkPenetrationSimplex* simplex,
                                                       hkVector4* points, hkPenetrationOutput& out) {
    hkMonitorTimer(g_hkTimerPenetration_002B19F8);
    hkPenetrationSolver solver;
    solver.m_aTb = aTb;
    solver.m_shapeA = shapeA;
    solver.m_shapeB = shapeB;
    solver.m_simplex = simplex;
    solver.m_points = points;
    solver.m_retries = 0;
    int r = solver.solve(out);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
    return r;
}
