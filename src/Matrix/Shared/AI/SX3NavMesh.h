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
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

struct SX3NavMesh;
struct SX3NavMeshManager;

// ---- level data the loader reads (GamePointers::m_13C) ---------------------------------------

// A trigger of a zone (0x88 bytes; gameRimExeAI.h: RimTrigger).
struct NavTrigger {
    u8 m_00[0x30];
    u32 flags;                  // 0x30: 0x10000000, 0x8000, 0x200 keep it from being a nav link
    u8 m_34[0x38 - 0x34];
    Vec3 pos;                   // 0x38
    u8 m_44[0x68 - 0x44];
    void* m_68;                 // 0x68: a nav link needs it set (hypothesis: the linked trigger)
    s32 m_6C;                   // 0x6C: a nav link needs it 0
    u32 variation;              // 0x70: path-table variation bits; bit 9 set when linked
    u8 m_74[0x88 - 0x74];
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
struct NavTable {
    void* data;                 // 0x00: set to the bytes after the record header
    s32 numEntries;             // 0x04
    u32 variation;              // 0x08
    u8 m_0C[4];
};
struct NavTableRecord {
    s32 mesh;                   // 0x00: mesh index
    s32 size;                   // 0x04
    u8 m_08[8];
    NavTable table;             // 0x10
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
    s32 FindPoly(Vec3 pos, s32 a2, s32 a3);                     // 0x000A0921
    void Connect(s32 poly, s32 edge, s32 other, s32 otherEdge, s32 a5);  // 0x000A0C43
    void FormPoly(s32 index, u32 v0, u32 v1, u32 v2);           // 0x000A2EEC
    void FinishPolys();                                         // 0x000A2F69 (hypothesis)
    void MarkPortals();                                         // 0x000A0C7A (hypothesis)
    void AutoPull(f32 distance);                                // 0x000A0DC5
    void CheckObtuse();                                         // 0x000A30BE
    void CreatePaths();                                         // 0x000A49D9
    s32 AddTable(NavTable* table, bool count);                  // 0x000A058B
};
PON_SIZE(SX3NavMesh, 0x98);
PON_OFFSET(SX3NavMesh, numVariations, 0x50);
PON_OFFSET(SX3NavMesh, zone, 0x74);
PON_OFFSET(SX3NavMesh, numTables, 0x86);
PON_OFFSET(SX3NavMesh, links, 0x94);

bool NavMesh_HasVariation(SX3NavMesh* mesh, u32 variation);     // 0x0009FDF3
bool NavMesh_AddVariation(SX3NavMesh* mesh, u32 variation);     // 0x0009FE24
NavTrigger* NavTrigger_LastLinked(NavTrigger* trigger, s32 a2); // 0x000A39A7

// ---- the manager (0x00300830) ----------------------------------------------------------------

struct NavPortal {
    u8 m_0[4];
};

struct SX3NavMeshManager {
    SX3NavMesh* meshes[0x30];   // 0x0000
    s32 m_00C0[0x30][0x30];     // 0x00C0: -1 after construction
    u8 m_24C0[0x30][0x30];      // 0x24C0
    NavPortal portals[0x80];    // 0x2DC0
    NavTrigger* links[0xC0];    // 0x2FC0: nav link triggers
    s32 numMeshes;              // 0x32C0
    s32 numPortals;             // 0x32C4
    s32 numLinks;               // 0x32C8
    u8 m_32CC[4];
    f32 minY;                   // 0x32D0: lowest vertex of all meshes

    SX3NavMeshManager();                                        // 0x0009FEE0
    void Add(SX3NavMesh* mesh, s32 slot);                       // 0x000A008C
    s32 AddLink(NavTrigger* trigger, s32 mesh, s32 poly);       // 0x000A27BD
    void ConnectPortals();                                      // 0x000A4B30
};
PON_OFFSET(SX3NavMeshManager, portals, 0x2DC0);
PON_OFFSET(SX3NavMeshManager, links, 0x2FC0);
PON_OFFSET(SX3NavMeshManager, numMeshes, 0x32C0);
PON_OFFSET(SX3NavMeshManager, minY, 0x32D0);

extern SX3NavMeshManager g_navMeshes;
PON_REF(0x00300830, &g_navMeshes);

PON_REF(0x000A0921, &SX3NavMesh::FindPoly);
PON_REF(0x000A0C43, &SX3NavMesh::Connect);
PON_REF(0x000A2EEC, &SX3NavMesh::FormPoly);
PON_REF(0x000A2F69, &SX3NavMesh::FinishPolys);
PON_REF(0x000A0C7A, &SX3NavMesh::MarkPortals);
PON_REF(0x000A0DC5, &SX3NavMesh::AutoPull);
PON_REF(0x000A30BE, &SX3NavMesh::CheckObtuse);
PON_REF(0x000A49D9, &SX3NavMesh::CreatePaths);
PON_REF(0x000A058B, &SX3NavMesh::AddTable);
PON_REF(0x0009FDF3, &NavMesh_HasVariation);
PON_REF(0x0009FE24, &NavMesh_AddVariation);
PON_REF(0x000A39A7, &NavTrigger_LastLinked);
PON_REF(0x000A008C, &SX3NavMeshManager::Add);
PON_REF(0x000A27BD, &SX3NavMeshManager::AddLink);
PON_REF(0x000A4B30, &SX3NavMeshManager::ConnectPortals);
