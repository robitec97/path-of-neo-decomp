// SX3NavStream.cpp - the streamed nav-mesh data loader (0x0014FF4C-0x00150485).
//
// File name and directory are hypotheses: no __FILE__ string. Bounds: the code
// follows SX3ResourceManager.cpp (whose .rdata ends with "RESMAN: [RELOAD]\n");
// this file's .rdata holds the nav messages ("SIZE DONT MATCH IN NAV TABLE\n...",
// ... "ERROR LOADING NAVMESH - COULD NOT FIND MASTER OBJECT"), its .data the
// chunk handler tables (0x002D878C: 'REFS____' relocations, 'NAVMAN__' this
// file's nav loader, 'NAVMESH_' a platform handler 0x0016AA57), its BSS
// 0x0030FE00-0x0030FF57. MeshMender.cpp (CanSmooth*Checker, 0x00150486..) follows.
//
// A streamed block is a sequence of chunks {tag1, tag2, size, a3, data...}; each
// chunk goes to the handler registered for its tags, which returns the bytes it
// used (unknown chunks are skipped by their size). The nav manager's data
// (NavData) is compared with the generated one (g_navMeshes, 0x00300830) after
// loading; the messages are debug output only.
#include <pon/pon.h>

#include "unknown/RimTrace.h"

// ---- data ---------------------------------------------------------------------------------------

// A chunk handler: called with the chunk's data, its size and its fourth word;
// returns the bytes consumed (-1 aborts).
typedef u32 (*NavChunkFn)(u8* data, u32 size, u32 a3);
struct NavChunkHandler {
    u32 m_tag1;                  // 0x00: 0 ends the table
    u32 m_tag2;                  // 0x04
    NavChunkFn m_handler;        // 0x08
    u32 m_0C;
};
PON_SIZE(NavChunkHandler, 0x10);

struct NavChunk {
    u32 m_tag1;
    u32 m_tag2;
    u32 m_size;                  // 0x08: bytes after the header
    u32 m_0C;
    u8 m_data[1];                // 0x10
};

// A table of a nav mesh: m_count^2 / 2 (rounded up) bytes.
struct NavTable {
    u8* m_data;                  // 0x00
    u32 m_count;                 // 0x04
};

struct NavPoly {                 // 0x24 bytes
    u8 m_00[0x0C];
    u8 m_0C;
    u8 m_0D;
    u16 m_flags;                 // 0x0E
    u8 m_10[0x24 - 0x10];
};
PON_SIZE(NavPoly, 0x24);

struct NavMesh {
    u32 m_polyCount;             // 0x00
    NavPoly* m_polys;            // 0x04
    u32 m_pointCount;            // 0x08
    u32 m_0C;
    NavTable* m_tables[0x10];    // 0x10
    u8 m_50[0x74 - 0x50];
    u32 m_zone;                  // 0x74: zone id, then the zone's +4
    u8 m_78[0x88 - 0x78];
    u32 m_group;                 // 0x88: geometry group id, then the group
};
PON_OFFSET(NavMesh, m_zone, 0x74);
PON_OFFSET(NavMesh, m_group, 0x88);

// The nav manager's data (0x32C4 bytes): up to 48 meshes and their connections.
struct NavData {
    void Setup_000A4B30();                       // 0x000A4B30 (SX3NavMesh code)
    NavMesh* m_meshes[0x30];                     // 0x0000
    u32 m_portalConnections[0x30][0x30];         // 0x00C0
    u8 m_meshConnections[0x30][0x30];            // 0x24C0
    u8 m_portals[0x80][4];                       // 0x2DC0
    u32 m_triggers[0xC0];                        // 0x2FC0: handles, then trigger pointers
    u32 m_meshCount;                             // 0x32C0
};
PON_OFFSET(NavData, m_portalConnections, 0xC0);
PON_OFFSET(NavData, m_meshConnections, 0x24C0);
PON_OFFSET(NavData, m_portals, 0x2DC0);
PON_OFFSET(NavData, m_triggers, 0x2FC0);
PON_OFFSET(NavData, m_meshCount, 0x32C0);
PON_REF(0x000A4B30, &NavData::Setup_000A4B30);

// The level geometry (gamepointers +0x13C; SX3ResourceManager.cpp's view).
struct NavTrigger {              // 0x88 bytes
    u8 m_00[0x34];
    u32 m_handle;                // 0x34
    u8 m_38[0x88 - 0x38];
};
PON_SIZE(NavTrigger, 0x88);
struct NavZone {                 // 0xF0 bytes
    u8 m_00[0x04];
    u32 m_04;                    // 0x04
    u8 m_08[0x0C - 0x08];
    u32 m_id;                    // 0x0C
    u8 m_10[0x34 - 0x10];
    u32 m_triggerCount;          // 0x34
    u8 m_38[0x6C - 0x38];
    NavTrigger* m_triggers;      // 0x6C
    u8 m_70[0xF0 - 0x70];
};
PON_SIZE(NavZone, 0xF0);
struct NavGroup {                // 0xC0 bytes
    u8 m_00[0x44];
    u32 m_id;                    // 0x44
    u8 m_48[0xC0 - 0x48];
};
PON_SIZE(NavGroup, 0xC0);
struct NavGeometry {
    u8 m_00[0x4C];
    u32 m_zoneCount;             // 0x4C
    u8 m_50[0x58 - 0x50];
    u32 m_groupCount;            // 0x58
    u8 m_5C[0x9C - 0x5C];
    NavZone* m_zones;            // 0x9C
    u8 m_A0[4];
    NavGroup* m_groups;          // 0xA4
};
PON_OFFSET(NavGeometry, m_groups, 0xA4);

// The generated nav data (SX3NavMesh code).
extern NavData g_navMeshes;
PON_REF(0x00300830, &g_navMeshes);
// The handler table for nav blocks ('REFS____', ...).
extern NavChunkHandler g_navChunkHandlers_002D878C[];
PON_REF(0x002D878C, &g_navChunkHandlers_002D878C);

PON_DATA(0x0030FE00) u32 g_navChunkOffset;      // bytes of the block processed so far
PON_DATA(0x0030FF34) u8* g_navChunkBase;        // the block being loaded (relocation base)
PON_DATA(0x0030FF4C) NavData* g_navData;        // the streamed nav data
PON_DATA(0x0030FF54) NavGeometry* g_navGeometry;   // the level geometry the nav data refers to

// ---- chunks --------------------------------------------------------------------------------------

// The index of the handler for (tag1, tag2), -1 when none.
// PON_TEST: args=0x40100000,{1|3|5|0},{2|4|9} ret=int poke=0x40100000:{0|1} poke=0x40100004:{2|0|3}
// PON_TEST: poke=0x40100010:3 poke=0x40100014:4 poke=0x40100020:{5|0} poke=0x40100024:9 poke=0x40100030:0
PON_FUNC(0x0014FF4C) s32 NavChunk_FindHandler(NavChunkHandler* table, u32 tag1, u32 tag2) {
    s32 index = 0;
    if (table->m_tag1 == 0)
        return -1;
    NavChunkHandler* entry = table;
    for (;;) {
        u32 second = entry->m_tag2;
        if (second == 0)
            return -1;
        if (entry->m_tag1 == tag1 && second == tag2)
            return index;
        entry++;
        index++;
        if (entry->m_tag1 == 0)
            return -1;
    }
}

// 'REFS____': {count, ?, offsets[count]}: each offset names a pointer of the
// block (relative to its start) that is made absolute.
// PON_TEST: args=0x40100000,int ret=int poke=0x40100000:{0|1|3} poke=0x40100008:0x10 poke=0x4010000C:0x20
// PON_TEST: poke=0x40100010:0x30 poke=0x0030FF34:0x40200000 poke=0x40200010:5 poke=0x40200020:6 poke=0x40200030:7
PON_FUNC(0x0014FF7E) u32 NavChunk_Relocate(u32* data, u32 size) {
    u32 count = data[0];
    u32* offset = data + 2;
    if (count != 0) {
        do {
            u32* field = (u32*)(*offset + (u32)g_navChunkBase);
            *field += (u32)g_navChunkBase;
            offset++;
        } while (--count);
    }
    return size;
}

// Runs the handlers over a block's chunks; false when a handler fails (-1).
// "chunks": two chunks at 0x40100000 (sizes 0x10 / 0x20).
// PON_FIXTURE chunks: poke=0x40100000:1 poke=0x40100004:2 poke=0x40100008:0x10 poke=0x4010000C:7
// PON_FIXTURE chunks: poke=0x40100010:3 poke=0x40100014:4 poke=0x40100018:0x20 poke=0x4010001C:8
// PON_FIXTURE chunks: poke=0x40200000:1 poke=0x40200004:2 poke=0x40200008:0x7C100000 poke=0x40200010:0
// PON_TEST: args=0x40100000,{0|0x10|0x30|0x40},0x40200000 ret=int use=chunks stub=0x0014FF4C:{0|-1|0}
// PON_TEST: stub=0x7C100000:{0x20|-1|0x10|0xFFFFFFE0}
PON_FUNC(0x0014FFA6) BOOL NavChunks_Process(u8* data, u32 size, NavChunkHandler* table) {
    u32 offset = 0;
    g_navChunkOffset = 0;
    if (size == 0)
        return TRUE;
    do {
        NavChunk* chunk = (NavChunk*)(data + offset);
        s32 index = NavChunk_FindHandler(table, chunk->m_tag1, chunk->m_tag2);
        if (index == -1) {
            offset += chunk->m_size;
            g_navChunkOffset = offset;
        } else {
            u32 used = table[index].m_handler(chunk->m_data, chunk->m_size, chunk->m_0C);
            offset = g_navChunkOffset + used;
            g_navChunkOffset = offset;
            if (offset == (u32)-1)
                return FALSE;
        }
    } while (offset < size);
    return TRUE;
}

// Loads a streamed nav block (its chunks relative to `data`).
// PON_TEST: args=ptr,int ret=int stub=0x0014FFA6:{0|1|2}
PON_FUNC(0x00150016) BOOL Nav_LoadBlock(u8* data, u32 size) {
    g_navChunkBase = data;
    return NavChunks_Process(data, size, g_navChunkHandlers_002D878C) != 0;
}

// ---- validation and fix-up -----------------------------------------------------------------------

// Bytes that differ between two nav tables (a size mismatch is reported).
// PON_TEST: args={0|0x40100000},{0|0x40200000} ret=int poke=0x40100004:{3|0|2} poke=0x40200004:{3|2}
// PON_TEST: poke=0x40100000:0x40300000 poke=0x40200000:0x40400000 poke=0x40300000:0x04030201 poke=0x40400000:{0x04030201|0x04FF02FF}
PON_FUNC(0x00150038) u32 NavTable_CountErrors(NavTable* a, NavTable* b) {
    u32 errors = 0;
    if (a != NULL && b != NULL) {
        if (a->m_count != b->m_count)
            RimTrace("SIZE DONT MATCH IN NAV TABLE\n...");
        u32 bytes = (a->m_count * a->m_count + 1) >> 1;
        for (u32 i = 0; i < bytes; i++) {
            if (a->m_data[i] != b->m_data[i])
                errors++;
        }
    }
    return errors;
}

// The geometry group with this id, or NULL.
// PON_TEST: args=0x40100000,{5|6|7} ret=ptr poke=0x40100058:{0|1|2} poke=0x401000A4:0x40200000
// PON_TEST: poke=0x40200044:5 poke=0x40200104:6
PON_FUNC(0x00150086) NavGroup* NavGeometry_FindGroup(NavGeometry* geometry, u32 id) {
    NavGroup* groups = geometry->m_groups;
    for (u32 i = 0; i < geometry->m_groupCount; i++) {
        if (groups[i].m_id == id)
            return &groups[i];
    }
    return NULL;
}

// The zone with this id, or NULL.
// PON_TEST: args=0x40100000,{5|6|7} ret=ptr poke=0x4010004C:{0|1|2} poke=0x4010009C:0x40200000
// PON_TEST: poke=0x4020000C:5 poke=0x402000FC:6
PON_FUNC(0x001500C0) NavZone* NavGeometry_FindZone(NavGeometry* geometry, u32 id) {
    NavZone* zones = geometry->m_zones;
    for (u32 i = 0; i < geometry->m_zoneCount; i++) {
        if (zones[i].m_id == id)
            return &zones[i];
    }
    return NULL;
}

// The trigger with this handle, or NULL. Original bug: only the first zone's
// triggers are searched (once per zone).
// PON_TEST: args=0x40100000,{5|6|7} ret=ptr poke=0x4010004C:{0|1|3} poke=0x4010009C:0x40200000
// PON_TEST: poke=0x40200034:{0|1|2} poke=0x4020006C:0x40300000 poke=0x40300034:5 poke=0x403000BC:6
PON_FUNC(0x001500FA) NavTrigger* NavGeometry_FindTrigger(NavGeometry* geometry, u32 handle) {
    NavZone* zone = geometry->m_zones;
    u32 zones = geometry->m_zoneCount;
    u32 z = 0;
    if (zones == 0)
        return NULL;
    NavTrigger* triggers = zone->m_triggers;
    u32 count = zone->m_triggerCount;
    do {
        for (u32 i = 0; i < count; i++) {
            if (triggers[i].m_handle == handle)
                return &triggers[i];
        }
        z++;
    } while (z < zones);
    return NULL;
}

// Compares the streamed nav data with the generated one and reports every
// difference (mesh count, portal / mesh connections, portal list, per mesh the
// polygon flags and the nav tables). A mesh count or table size mismatch stops it.
// "nv": streamed data 0x40100000 (one mesh 0x40200000 with two polygons and two tables),
// the generated mesh at 0x40300000; g_navMeshes (image .bss) holds 0s.
// PON_FIXTURE nv: poke=0x0030FF4C:0x40100000 poke=0x401032C0:{1|0|2} poke=0x00303AF0:{1|1|2}
// PON_FIXTURE nv: poke=0x401000C4:{0|5} poke=0x401024C1:{0|1} poke=0x40102DC4:{0|0x100|0x10000|0x1000000|1}
// PON_FIXTURE nv: poke=0x40100000:0x40200000 poke=0x40100004:0x40200000 poke=0x00300830:0x40300000 poke=0x00300834:0x40300000
// PON_FIXTURE nv: poke=0x40200000:{0|2} poke=0x40200004:0x40210000 poke=0x40200008:7
// PON_FIXTURE nv: poke=0x40300000:2 poke=0x40300004:0x40310000
// PON_FIXTURE nv: poke=0x4021000C:{0x00010000|0x00010001} poke=0x40210030:0x00020003 poke=0x4031000C:0x00010000 poke=0x40310030:{0x00020003|0x00030003}
// PON_FIXTURE nv: poke=0x40200010:{0|0x40220000} poke=0x40300010:0x40320000 poke=0x40200014:0x40220100 poke=0x40300014:{0x40320100|0}
// PON_FIXTURE nv: poke=0x40220004:{2|3} poke=0x40320004:2 poke=0x40220000:0x40230000 poke=0x40320000:0x40330000
// PON_FIXTURE nv: poke=0x40230000:{0x01020304|0x01020305} poke=0x40330000:0x01020304
// PON_FIXTURE nv: poke=0x40220104:2 poke=0x40320104:2 poke=0x40220100:0x40240000 poke=0x40320100:0x40340000
// PON_TEST: ret=void use=nv seeds=128 stub=0x00150038:{0|1|0x1E|3}
PON_FUNC(0x00150150) void Nav_Validate() {
    NavData* nav = g_navData;
    if (nav->m_meshCount != g_navMeshes.m_meshCount) {
        RimTrace("NUM NAV MESHES DOES DIFFER STREAMED=%d GENERATED=%d\n", nav->m_meshCount, g_navMeshes.m_meshCount);
        return;
    }
    s32 row = 0;
    for (u32 offset = 0xC0; offset < 0x24C0; row++) {
        for (s32 k = 0x30; k != 0; k--, offset += 4) {
            if (*(u32*)((u8*)nav + offset) != *(u32*)((u8*)&g_navMeshes + offset)) {
                RimTrace("ERROR IN PORTAL CONNECTION TABLE(%d)\n", row);
                nav = g_navData;
            }
        }
    }
    row = 0;
    u8* generated = &g_navMeshes.m_meshConnections[0][0];
    for (u32 offset = 0x24C0; offset < 0x2DC0; offset += 0x30, generated += 0x30, row++) {
        for (u32 i = 0; i < 0x30; i++) {
            if (((u8*)nav + offset)[i] != generated[i]) {
                RimTrace("ERROR IN MESH CONNECTION TABLE(%i)\n", row);
                nav = g_navData;
            }
        }
    }
    s32 index = 0;
    for (u32 offset = 0x2DC0; offset < 0x2FC0; offset += 4, index++) {
        u8* a = (u8*)nav + offset;
        u8* b = (u8*)&g_navMeshes + offset;
        if (a[0] != b[0] || a[1] != b[1] || a[2] != b[2] || a[3] != b[3]) {
            RimTrace("ERROR IN PORTAL LIST(%i)\n", index);
            nav = g_navData;
        }
    }
    for (u32 m = 0; m < nav->m_meshCount; m++) {
        NavMesh* streamed = nav->m_meshes[m];
        NavMesh* mesh = g_navMeshes.m_meshes[m];
        RimTrace("\nVALIDATING MESH %d (NrPoints=%d):\n", m, streamed->m_pointCount);
        for (u32 p = 0; p < streamed->m_polyCount; p++) {
            u16 a = streamed->m_polys[p].m_flags;
            u16 b = mesh->m_polys[p].m_flags;
            if (a != b)
                RimTrace("STREAMED FLAG(%d) != GENERATED (%d) ON POLY %d\n", a, b, p);
            u8 c = streamed->m_polys[p].m_0C;
            u8 d = mesh->m_polys[p].m_0C;
            if (c != d)
                RimTrace("STREAMED FLAG(%d) != GENERATED (%d) ON POLY %d\n", c, d, p);
        }
        for (u32 t = 0; t < 0x10; t++) {
            NavTable* a = streamed->m_tables[t];
            NavTable* b = mesh->m_tables[t];
            if (a == NULL || b == NULL)
                continue;
            RimTrace("\tNAVTABLE %d:\n", t);
            if (a->m_count != b->m_count) {
                RimTrace("MESH %d : POLY COUNT DIFFERS IN TABLE %d\n", m, t);
                return;
            }
            u32 errors = NavTable_CountErrors(a, b);
            if (errors == 0) {
                RimTrace("\tOK!\n");
            } else if (errors < 0x1E) {
                u32 bytes = (a->m_count * a->m_count + 1) >> 1;
                for (u32 k = 0; k < bytes; k++) {
                    if (a->m_data[k] != b->m_data[k])
                        RimTrace("\t\tNUMPOLYS(%d) ERROR AT POS %d\n", a->m_count, k);
                }
            } else {
                RimTrace("\t\t TO MANY ERRORS TO LIST(%d)\n", errors);
            }
        }
        nav = g_navData;
    }
}

// 'NAVMAN__': the nav manager's data: trigger handles, zone ids and geometry group
// ids become pointers (missing ones are reported), then it is set up and checked.
// PON_TEST: args=0x40100000,int ret=int poke=0x0030FF54:0x40500000 poke=0x401032C0:{0|1|2}
// PON_TEST: poke=0x40102FC0:{0|5} poke=0x40102FC4:6 poke=0x40100000:0x40200000 poke=0x40100004:0x40210000
// PON_TEST: stub=0x001500FA:{0x40600000} stub=0x001500C0:{0|0x40700000} stub=0x00150086:{0x40800000|0}
PON_FUNC(0x001503CE) u32 Nav_Load(NavData* nav, u32 size) {
    NavGeometry* geometry = g_navGeometry;
    g_navData = nav;
    u32* trigger = nav->m_triggers;
    for (s32 i = 0xC0; i != 0; i--, trigger++) {
        if (*trigger != 0)
            *trigger = (u32)NavGeometry_FindTrigger(geometry, *trigger);
    }
    for (u32 m = 0; m < nav->m_meshCount; m++) {
        NavMesh* mesh = nav->m_meshes[m];
        NavZone* zone = NavGeometry_FindZone(g_navGeometry, mesh->m_zone);
        if (zone != NULL)
            mesh->m_zone = zone->m_04;
        else
            RimTrace("ERROR LOADING NAVMESH - COULD NOT FIND MASTER OBJECT");
        NavGroup* group = NavGeometry_FindGroup(g_navGeometry, mesh->m_group);
        if (group != NULL)
            mesh->m_group = (u32)group;
        else
            RimTrace("ERROR LOADING NAVMESH - COULD NOT FIND MASTER OBJECT");
    }
    g_navData->Setup_000A4B30();
    Nav_Validate();
    return size;
}
