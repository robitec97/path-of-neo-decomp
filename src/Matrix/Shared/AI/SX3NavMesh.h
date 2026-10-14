// SX3NavMesh.h - the AI navigation meshes: Matrix\Shared\AI\SX3NavLoad.cpp
// (0x0009F523-0x0009FCEB, building meshes from the level data) and
// SX3NavMesh.cpp (0x0009FCEC-0x000A507D, polygons, links, path tables, the
// mesh manager). Names come from strings where they exist ("AI_NavMesh",
// "NavMeshPoly: SetRadiusOuter", "NavMesh::FormPoly!", "AI_PathTable",
// "AI_MeshPathFormer"); the others are descriptive.
#pragma once
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

struct SX3NavMesh;
struct SX3NavMeshManager;
struct NavRoute;

extern "C" {
double sqrt(double x);   // CRT 0x001F91A8; result in ST0
}

// Out-of-line header helper (another file): |a - b|² on the x87 stack, unrounded.
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);

// AIHeader.cpp: the side of b relative to a in the XZ plane, 1 or -1.
f32 Vec3_CrossSignXZ(const Vec3* a, const Vec3* b);
PON_REF(0x000832F9, &Vec3_CrossSignXZ);

// Out-of-line header helper (another file): all three components zero.
bool __thiscall Vec3_IsZero_00059611(const Vec3* v);
PON_REF(0x00059611, &Vec3_IsZero_00059611);

// MSVC converts an x87 value to an integer by calling __ftol2 (0x001F9A34):
// ST0 truncated to 64 bits in EDX:EAX (see src/unknown/Perlin.cpp).
static __forceinline s64 Nav_Ftol2(x87 v) {
    s64 r;
    __asm__("call __ftol2" : "=A"(r) : "t"(v) : "st", "ecx", "cc");
    return r;
}

// ---- level data the loader reads (GamePointers::m_13C) ---------------------------------------

// A trigger of a zone (0x88 bytes; gameRimExeAI.h: RimTrigger).
struct NavTrigger {
    u8 m_00[0x30];
    u32 flags;                  // 0x30: 0x10000000, 0x8000, 0x200 keep it from being a nav link;
                                //       0x200 also closes a portal
    u8 m_34[0x38 - 0x34];
    Vec3 pos;                   // 0x38
    u8 m_44[0x54 - 0x44];
    f32 radius;                 // 0x54
    u8 m_58[0x68 - 0x58];
    NavTrigger* link;           // 0x68: the trigger it links to (a nav link needs it)
    NavTrigger* backLink;       // 0x6C: the trigger linking to it (a nav link needs it NULL)
    u32 variation;              // 0x70: path-table variation bits; bit 9 set when linked
    s16 cost;                   // 0x74: percentage applied to the step through the link
    u8 m_76[0x88 - 0x76];
};
PON_SIZE(NavTrigger, 0x88);
PON_OFFSET(NavTrigger, variation, 0x70);

// A placed object of a zone (0x90 bytes): its matrix places a nav mesh.
struct NavObject {
    Mat4 matrix;                // 0x00
    u8 m_40[0x54 - 0x40];
    s32 id;                     // 0x54: matched with the nav source's object id
    u8 m_58[0x64 - 0x58];
    void* keyframe;             // 0x64: an attached keyframe object (warned about)
    u8 m_68[0x90 - 0x68];
};
PON_SIZE(NavObject, 0x90);

// A zone of the level (0xF0 bytes; gameRimExeAI.h: RimZone).
struct NavZone {
    u8 flags;                   // 0x00: bit 4: meshes in it get no zone number
    u8 m_01[3];
    s32 number;                 // 0x04
    u8 m_08[0x30 - 0x08];
    s32 numObjects;             // 0x30
    s32 numTriggers;            // 0x34
    u8 m_38[0x68 - 0x38];
    NavObject* objects;         // 0x68
    NavTrigger* triggers;       // 0x6C
    u8 m_70[0xF0 - 0x70];
};
PON_SIZE(NavZone, 0xF0);
PON_OFFSET(NavZone, objects, 0x68);

// The nav mesh data of the level (0xC0 bytes each).
struct NavSource {
    u32 flags;                  // 0x00: byte 0 bit 5: load it; bit 24: no auto-pull
    char name[0x24];            // 0x04
    u32 numVerts;               // 0x28
    u8 m_2C[0x40 - 0x2C];
    s32 objectId;               // 0x40: the placed object it belongs to
    u8 m_44[0x88 - 0x44];
    Vec3* verts;                // 0x88: in the object's space
    u8 m_8C[0x94 - 0x8C];
    s32 numPolys;               // 0x94
    u16 (*polys)[3];            // 0x98: vertex indices
    u8 m_9C[0xA8 - 0x9C];
    u32* attributes;            // 0xA8: per polygon (may be NULL): flags in bits 0-23, byte 3
    u8 m_AC[0xC0 - 0xAC];
};
PON_SIZE(NavSource, 0xC0);
PON_OFFSET(NavSource, numPolys, 0x94);
PON_OFFSET(NavSource, attributes, 0xA8);

// One streamed path table record: a 0x20-byte header followed by `size` bytes,
// aligned to 16 from the level data.
struct NavTable;
struct NavTableRecord {
    s32 mesh;                   // 0x00: mesh index
    s32 size;                   // 0x04
    u8 m_08[8];
    u8 table[0x10];             // 0x10: a NavTable whose data are the bytes after the header
};
PON_SIZE(NavTableRecord, 0x20);

struct NavLevel {
    u8 m_00[0x4C];
    s32 numZones;               // 0x4C
    u8 m_50[0x58 - 0x50];
    s32 numSources;             // 0x58
    u8 m_5C[0x9C - 0x5C];
    NavZone* zones;             // 0x9C
    u8 m_A0[0xA4 - 0xA0];
    NavSource* sources;         // 0xA4
    u8 m_A8[0xE4 - 0xA8];
    s32 numTables;              // 0xE4: path tables streamed with the level
};
PON_OFFSET(NavLevel, numZones, 0x4C);
PON_OFFSET(NavLevel, numSources, 0x58);
PON_OFFSET(NavLevel, zones, 0x9C);
PON_OFFSET(NavLevel, sources, 0xA4);
PON_OFFSET(NavLevel, numTables, 0xE4);

inline NavLevel* Nav_Level(GamePointers* gp) {
    return (NavLevel*)gp->m_13C;
}

// ---- the mesh --------------------------------------------------------------------------------

// "NavMeshPoly" (0x24 bytes): a triangle of the mesh.
struct NavPoly {
    Vec3 center;                // 0x00
    u8 attr;                    // 0x0C: byte 3 of the source attribute
    u8 m_0D;
    u16 flags;                  // 0x0E: source attribute bits 0-15; 0x20 nav link, 0x40 portal
    u16 v[3];                   // 0x10: vertex indices
    u16 m_16;
    u8 m_18[4];                 // 0x18
    u16 radius;                 // 0x1C: (outer radius >> 6) + 1
    u8 m_1E;
    u8 link;                    // 0x1F: index of its nav link (SX3NavLoad)
    Vec3* verts;                // 0x20: the mesh's vertices

    Vec3* GetVertex(s32 i);                     // 0x0009FCEC: vertex i (mod 3, from -3)
    bool InRadius(const Vec3* p);               // 0x0009FD10: XZ distance² below radius * 64
    s32 GetNeighbor(s32 edge);                  // 0x0009FD4E
    s32 EdgeOf(s32 neighbor);                   // 0x0009FD69: 0-3, 6 if none
    void SetRadiusOuter(s32 radiusSq);          // 0x000A01AA
    void ComputeRadius();                       // 0x000A01E4
    void ComputeCenter();                       // 0x000A0270
    Vec3 GetNormal();                           // 0x000A02EC: unit normal
    bool Contains(const Vec3* p);               // 0x000A03B0
};
PON_SIZE(NavPoly, 0x24);
PON_OFFSET(NavPoly, flags, 0x0E);
PON_OFFSET(NavPoly, radius, 0x1C);
PON_OFFSET(NavPoly, verts, 0x20);

// "AI_NavMesh" (0x98 bytes).
struct SX3NavMesh {
    s32 numPolys;               // 0x00: polygons + 1 (polygon 0 is unused)
    NavPoly* polys;             // 0x04
    s32 numVerts;               // 0x08
    Vec3* verts;                // 0x0C
    NavTable* tables[16];       // 0x10
    s32 numVariations;          // 0x50
    u16 variations[16];         // 0x54: path-table variation masks
    s32 zone;                   // 0x74: zone number, -1 none
    s32 index;                  // 0x78: index of its source
    s32 slot;                   // 0x7C: slot in the manager
    s32 m_80;
    u16 m_84;
    u16 numTables;              // 0x86
    NavSource* source;          // 0x88
    NavObject* object;          // 0x8C
    NavZone* zoneData;          // 0x90
    NavTrigger** links;         // 0x94: its first nav link in the manager

    SX3NavMesh();                                               // 0x000A0536
    ~SX3NavMesh();                                              // 0x000A4F47
    s32 FindPoly(Vec3 pos, s32 hint, bool nearHintOnly);        // 0x000A0921: 0 if none
    void Connect(s32 poly, s32 edge, s32 other, s32 otherEdge, bool oneWay);  // 0x000A0C43
    NavPoly* FormPoly(s32 index, u32 v0, u32 v1, u32 v2);       // 0x000A2EEC
    void ConnectPolys();                                        // 0x000A2F69
    void MarkDownFacing();                                      // 0x000A0C7A
    void AutoPull(f32 distance);                                // 0x000A0DC5
    void CheckObtuse();                                         // 0x000A30BE
    void CreatePaths();                                         // 0x000A49D9
    s32 AddTable(NavTable* table, bool count);                  // 0x000A058B
    bool FreeTable(NavTable* table);                            // 0x000A3B99
    void FreeTables();                                          // 0x000A4F24
    NavTable* GetDefaultTable();                                // 0x000A05BC
    NavTable* GetTable(u16 extra);                              // 0x000A0610
    bool IsPolyOpen(s32 poly);                                  // 0x000A06E9
    bool IsPolyOpenFor(s32 poly, u16 mask);                     // 0x000A071B
    void Block(u16 bits);                                       // 0x000A075C
    void Unblock(u16 bits);                                     // 0x000A07BE
    Vec3 ProjectOntoPoly(const Vec3* p, s32 poly);              // 0x000A07FF: onto its plane
    Vec3 ClampToPoly(const Vec3* p, s32 poly);                  // 0x000A08D7
    s32 FindNearestEdgePoly(Vec3 pos, bool useRadius);          // 0x000A0A75
    char* DescribePoly(char* buf, s32 poly);                    // 0x000A0CC4
    void PrintPoly(s32 poly);                                   // 0x000A0D44
    void WarnPoly(const char* message, s32 poly, bool danger);  // 0x000A0D73
    void DrawFlipped(s32 color, bool blocked);                  // 0x000A114B
    void DrawVariations(s32 color);                             // 0x000A13B9
    void DrawLinks(s32 color);                                  // 0x000A1579
    void DrawEdges(s32 color);                                  // 0x000A1712
    void DrawOpenEdges(s32 color);                              // 0x000A1849
    s32 Steer(Vec3 pos, Vec3 goal, NavRoute* route);            // 0x000A3C10
    s32 FurthestVisible(s32 start, const Vec3* pos, s32 goal, const Vec3* goalPos, NavRoute* route);  // 0x000A1942
    s32 Walk(const Vec3* from, const Vec3* to, s32 fromHint, s32 toHint);                             // 0x000A1DDB
    // Inline in a header (out-of-line copy 0x00083459, AIHeader.cpp's range):
    // the nav link trigger of a polygon flagged 0x20, else NULL.
    NavTrigger* GetLink(s32 poly);
};
PON_SIZE(SX3NavMesh, 0x98);
PON_OFFSET(SX3NavMesh, numVariations, 0x50);
PON_OFFSET(SX3NavMesh, zone, 0x74);
PON_OFFSET(SX3NavMesh, numTables, 0x86);
PON_OFFSET(SX3NavMesh, links, 0x94);

// A path table ("AI_PathTable", 0x10 bytes): a size x size grid of 4-bit
// cells (two per byte, the odd index in the low nibble) holding the edge to
// take from polygon x towards polygon y (6 none, 7 not computed).
struct NavTable {
    u8* data;                   // 0x00
    u32 size;                   // 0x04: polygons (NumEntries)
    u32 variation;              // 0x08: the variation bits it was built for
    u8 m_0C[4];

    NavTable(u32 size);                         // 0x000A2945
    ~NavTable();                                // 0x000A2972
    void Set(u32 x, u32 y, u8 value);           // 0x0009FDA6
    u8 Get(u32 x, u32 y);                       // 0x0008341B (AIHeader.cpp's range): 7 outside
};
PON_SIZE(NavTable, 0x10);
PON_REF(0x0008341B, &NavTable::Get);

// Where an actor is and where it goes on the meshes (0x30 bytes; an AI
// brain holds one at +0x248).
struct NavRoute {
    Vec3 target;                // 0x00: the point to steer for (SX3NavMesh::Steer)
    NavTable* table;            // 0x0C: the path table in use
    u8 delay;                   // 0x10: Steer skips this many calls
    s8 mesh;                    // 0x11: the mesh it is on
    u16 mask;                   // 0x12: variation bits the route may use
    u16 poly;                   // 0x14: the polygon it is on
    u16 m_16;                   // 0x16: the next polygon towards m_1A
    u16 m_18;                   // 0x18: the furthest polygon seen in a straight line
    u16 m_1A;                   // 0x1A: the polygon to reach on this mesh (goal or portal)
    s8 goalMesh;                // 0x1C
    u8 goalPoly;                // 0x1D
    u8 nextMesh;                // 0x1E: the manager's next[mesh][goalMesh]
    u8 lastGoal[12];            // 0x1F: a Vec3 (unaligned): the goal Steer last saw move
    u8 m_2B;                    // 0x2B: Steer's state (0-9; 0x25 after a reset)
    u8 portal;                  // 0x2C: the portal being crossed

    void Reset(s32 mesh);                       // 0x0009FE6D
    void Init(s32 mesh, u16 poly);              // 0x0009FE91
    void ClearState();                          // 0x0009FED7
};
PON_SIZE(NavRoute, 0x30);


s32 Nav_Side(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d, const Vec3* e);  // 0x000A00F8

// ---- AI objects (SX3AIOverlord.cpp) ----------------------------------------------------------

// An AI brain as the nav code sees it (AIHeader.h: AIBrain).
struct NavBrain {
    u8 m_000[0x244];
    SX3NavMesh* mesh;           // 0x244: the mesh the actor is on
    NavRoute route;             // 0x248: its table (+0x254) is dropped when the mesh's blocked bits change
};
PON_OFFSET(NavBrain, route, 0x248);

// The overlord (0x002FBEA8; AIHeader.h: the group at 0x002FBEA8).
struct NavOverlord {
    NavBrain* Next(NavBrain* after);            // 0x0009D177: the brains in turn (NULL: first)
};
extern NavOverlord g_navOverlord_002FBEA8;
PON_REF(0x002FBEA8, &g_navOverlord_002FBEA8);
PON_REF(0x0009D177, &NavOverlord::Next);

// Level 14, load point 1 (MainScript.cpp's range; hypothesis: the AI tutorial).
bool Level_IsTutorial_0002BC39();
PON_REF(0x0002BC39, &Level_IsTutorial_0002BC39);

// Prints what is known about the AI being updated (SX3AIOverlord.cpp).
void AI_ReportCurrent_0009D13E(s32 id);
PON_REF(0x0009D13E, &AI_ReportCurrent_0009D13E);

bool NavMesh_HasVariation(SX3NavMesh* mesh, u32 variation);     // 0x0009FDF3
bool NavMesh_AddVariation(SX3NavMesh* mesh, u32 variation);     // 0x0009FE24
NavTrigger* NavTrigger_LastLinked(NavTrigger* trigger, NavTrigger* from);  // 0x000A39A7
NavTrigger* NavTrigger_Other(NavTrigger* trigger, NavTrigger* from);       // 0x000A2980
s32 Nav_EdgeBetween(s32 a, s32 b);                                        // 0x000A299D
bool Nav_BlockSource(NavSource* source, s32 kind, bool unblock);          // 0x000A3750

// ---- the path former ("AI_MeshPathFormer") ---------------------------------------------------

struct NavPathNode {            // 0x18 bytes (A* node of a polygon)
    s32 parent;                 // 0x00
    s32 next;                   // 0x04: the next polygon on the path found
    u8 m_08[4];
    f32 cost;                   // 0x0C: g + h
    f32 g;                      // 0x10: cost from the start
    f32 h;                      // 0x14: estimate to the goal
    // Its empty out-of-line constructor is the folded 0x000FA33B (NavPathFormer's
    // constructor runs it through the vector constructor iterator).
};
PON_SIZE(NavPathNode, 0x18);

struct NavPathFormer {
    s32 solved;                 // 0x00000: polygons whose routes are done
    SX3NavMesh* mesh;           // 0x00004
    u16 variation;              // 0x00008: the variation the table is built for
    u16 mask;                   // 0x0000A: variation ^ 0xE000: bits the routes may use
    u8 edge[256][256];          // 0x0000C: edge of polygon a leading to polygon b
    f32 dist[256][256];         // 0x1000C: centre distances, 0 until computed
    NavPathNode nodes[256];     // 0x5000C
    u8 open[256];               // 0x5180C
    u8 closed[256];             // 0x5190C
    u8 m_51A0C[4];
    f32 factor;                 // 0x51A10: cost per unit of distance
    u8 setA[256];               // 0x51A14
    u8 setB[256];               // 0x51B14
    u8 setC[256];               // 0x51C14
    u8 setD[256];               // 0x51D14

    bool CanStep(s32 from, s32 to);             // 0x000A2074
    x87 DistSq(s32 a, s32 b);                   // 0x000A2119
    f32 Dist(s32 a, s32 b);                     // 0x000A213F
    x87 Cost(s32 a, s32 b);                     // 0x000A219C
    void ClearMarks();                          // 0x000A21B6
    f32 StepCost(s32 from, s32 to);             // 0x000A21E3
    s32 BestOpen();                             // 0x000A2254
    s32 NextInB(s32 after);                     // 0x000A2295
    s32 NextInC(s32 after);                     // 0x000A22B5
    void BuildEdges();                          // 0x000A22D5
    s32 FirstNotInC();                          // 0x000A235E
    void SwapAB();                              // 0x000A237D
    void Init();                                // 0x000A31AE
    bool FindPath(s32 start, s32 goal);         // 0x000A322C (A*)
    void Solve(s32 from, s32 to);               // 0x000A35A4
    NavPathFormer();                            // 0x000A48D0
    void Build();                               // 0x000A48F6
};
PON_OFFSET(NavPathFormer, dist, 0x1000C);
PON_OFFSET(NavPathFormer, nodes, 0x5000C);
PON_OFFSET(NavPathFormer, factor, 0x51A10);
PON_OFFSET(NavPathFormer, setD, 0x51D14);

// Counts the distances found in the cache (0x00300828).
extern s32 g_navDistCacheHits_00300828;
PON_REF(0x00300828, &g_navDistCacheHits_00300828);

// ---- the manager (0x00300830) ----------------------------------------------------------------

// A polygon of one mesh that touches another mesh.
struct NavPortal {
    u8 mesh;                    // 0
    u8 poly;                    // 1
    u8 otherMesh;               // 2: the portal it is linked to
    u8 otherPoly;               // 3
};
PON_SIZE(NavPortal, 4);

struct SX3NavMeshManager {
    SX3NavMesh* meshes[0x30];   // 0x0000
    s32 route[0x30][0x30];      // 0x00C0: mesh to go through towards another mesh, -1 unknown
    u8 next[0x30][0x30];        // 0x24C0: next mesh on the way from one mesh to another (hypothesis)
    NavPortal portals[0x80];    // 0x2DC0
    NavTrigger* links[0xC0];    // 0x2FC0: nav link triggers
    s32 numMeshes;              // 0x32C0
    s32 numPortals;             // 0x32C4
    s32 numLinks;               // 0x32C8
    s32 foundPoly;              // 0x32CC: the polygon FindMesh found
    f32 minY;                   // 0x32D0: lowest vertex of all meshes

    SX3NavMeshManager();                                        // 0x0009FEE0
    void Add(SX3NavMesh* mesh, s32 slot);                       // 0x000A008C
    s32 AddLink(NavTrigger* trigger, s32 mesh, s32 poly);       // 0x000A27BD
    void ConnectPortals();                                      // 0x000A4B30
    void BlockMesh(s32 mesh, s32 kind);                         // 0x000A23BA
    void UnblockMesh(s32 mesh, s32 kind);                       // 0x000A23F6
    void DrawPortals(s32 color);                                // 0x000A2432
    void DrawLinks(s32 color, bool noPortals);                  // 0x000A25E0
    void LinkPortals(s32 a, s32 b);                             // 0x000A27EE
    s32 PortalIndex(NavPortal* portal);                         // 0x000A2835
    s32 NearestPortal(s32 mesh, s32 otherMesh, const Vec3* pos);  // 0x000A285A
    bool HasPortal(s32 mesh, s32 otherMesh);                    // 0x000A2911
    SX3NavMesh* FindMesh(s32 zone, Vec3 pos, bool anyZone, bool quiet);  // 0x000A29C1
    SX3NavMesh* FindMeshAnyZone(Vec3 pos, s32 zone);            // 0x000A2EB7
    s32 FindRoute(s32 from, s32 to, s32 depth, u8* visited);    // 0x000A3799
    s32 SetGoal(NavRoute* route, Vec3 pos);                     // 0x000A3839
    SX3NavMesh* SetPosition(s32 zone, const Vec3* pos, NavRoute* route);  // 0x000A39D1
    void Remove(SX3NavMesh* mesh);                              // 0x000A4F8E
    void Reset();                                               // 0x000A5002
};
PON_OFFSET(SX3NavMeshManager, portals, 0x2DC0);
PON_OFFSET(SX3NavMeshManager, links, 0x2FC0);
PON_OFFSET(SX3NavMeshManager, numMeshes, 0x32C0);
PON_OFFSET(SX3NavMeshManager, minY, 0x32D0);

// Set when polygon 0 is formed (initially 1).
extern s32 g_navPolyZeroFormed_002D0D6C;
PON_REF(0x002D0D6C, &g_navPolyZeroFormed_002D0D6C);

extern SX3NavMeshManager g_navMeshes;
// 19 factors the manager's constructor sets (1.0, 0.3-0.9, 1.1-2.0, 4.0).
extern f32 g_navFactors_003007D8[19];
PON_REF(0x003007D8, &g_navFactors_003007D8);
PON_REF(0x00300830, &g_navMeshes);

PON_REF(0x000A0921, &SX3NavMesh::FindPoly);
PON_REF(0x000A0C43, &SX3NavMesh::Connect);
PON_REF(0x000A2EEC, &SX3NavMesh::FormPoly);
PON_REF(0x000A2F69, &SX3NavMesh::ConnectPolys);
PON_REF(0x000A0C7A, &SX3NavMesh::MarkDownFacing);
PON_REF(0x000A0DC5, &SX3NavMesh::AutoPull);
PON_REF(0x000A30BE, &SX3NavMesh::CheckObtuse);
PON_REF(0x000A49D9, &SX3NavMesh::CreatePaths);
PON_REF(0x000A058B, &SX3NavMesh::AddTable);
PON_REF(0x00083459, &SX3NavMesh::GetLink);
PON_REF(0x0009FDF3, &NavMesh_HasVariation);
PON_REF(0x0009FE24, &NavMesh_AddVariation);
PON_REF(0x000A39A7, &NavTrigger_LastLinked);
PON_REF(0x000A008C, &SX3NavMeshManager::Add);
PON_REF(0x000A27BD, &SX3NavMeshManager::AddLink);
PON_REF(0x000A4B30, &SX3NavMeshManager::ConnectPortals);
