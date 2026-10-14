// SX3NavLoad.cpp - Z:\M3\Code\Matrix\Shared\AI\SX3NavLoad.cpp (__FILE__ of the
// allocations in NavLoad_LoadMesh 0x0009F707). Functions 0x0009F523-0x0009FCEB:
// building the AI nav meshes from the level data, their special link
// triggers and the streamed path tables. Types in SX3NavMesh.h.
//
// Bounds: the file's .rdata starts with "Nav Trigger Link: ..." (0x00288038,
// after SX3AIOverlord.cpp's SX3AISquad vftable and its float 49.0); its last
// string is the "Streamed data for NavTables ..." message (0x00288350). The
// code after NavLoad_LoadNavTables (0x0009FCEC-) works on polygons and the
// mesh manager and is taken as SX3NavMesh.cpp (no string marks the change;
// see docs/findings/SX3NavMesh.md).
#include "SX3NavMesh.h"

#include <pon/crt.h>

#define SX3NAVLOAD_FILE "Z:\\M3\\Code\\Matrix\\Shared\\AI\\SX3NavLoad.cpp"

// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// clang tests the result before the constructor, as MSVC 7.1 does.
void* operator new(unsigned int size, const char* file, int line) throw();

// The empty debug hook that names an allocation (0x00023ECD).
void NavLoad_DebugName_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &NavLoad_DebugName_00023ECD);

// `new T[n]` of a type with an out-of-line default constructor: MSVC's
// `vector constructor iterator` with the (folded, empty) constructor 0x000FA33B.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void NavVertex_Ctor_000FA33B();
PON_REF(0x000FA33B, &NavVertex_Ctor_000FA33B);

// ---- nav links -------------------------------------------------------------------------------

// Makes trigger `trigger` a nav link of the mesh if it qualifies (it links,
// nothing links to it, none of flags 0x10000000 / 0x8000 / 0x200) and lies on a
// polygon: the polygon gets link number `index` and flag 0x20, the trigger
// bit 9 of its variation, and the manager's link slot goes to *out. Returns 0
// (no link), 1 (linked to the polygon of the last trigger of its chain), 2 (the
// destination is off the mesh but the polygon is a portal: linked later) or 3.
// PON_FIXTURE trig: poke=0x40100168:{0|0x40700000|1} poke=0x4010016C:{0|0|0|1}
// PON_FIXTURE trig: poke=0x40100130:{0|0|0|0x10000000|0x8000|0x200|0x80}
// PON_FIXTURE trig: poke=0x40100170:{0x18|0xEA18|0x10000|0}
// PON_FIXTURE mesh: poke=0x40000104:0x40800000 poke=0x4000017C:{0|3|7}
// PON_FIXTURE mesh: poke=0x40800032:{0|0x40|0x60|0xFF} poke=0x40800056:{0|0x40|0x60} poke=0x4080007A:{0x40|0}
// PON_TEST: args=0x40000100,0x40100100,{0|1|7|0x105},ptr ret=int seeds=128 use=trig,mesh
// PON_TEST: stub=0x000A0921:{1|2|0|-1|1|1|3} stub=0x000A39A7:{0x40100100|0x40200000}
// PON_TEST: stub=0x0009FDF3:{0|1|0|0x100}
PON_FUNC(0x0009F523) s32 NavLoad_LinkTrigger(SX3NavMesh* mesh, NavTrigger* trigger, s32 index, s32* out) {
    if (trigger->link == NULL)
        return 0;
    u32 flags = trigger->flags;
    if ((flags & 0x10000000) != 0 || (flags & 0x8000) != 0 || (flags & 0x200) != 0 || trigger->backLink != NULL)
        return 0;
    s32 poly = mesh->FindPoly(trigger->pos, -1, 0);
    if (poly < 1)
        return 0;
    ((u8*)&trigger->variation)[1] |= 2;
    *out = g_navMeshes.AddLink(trigger, mesh->slot, poly);
    mesh->polys[poly].link = (u8)index;
    ((u8*)&mesh->polys[poly].flags)[0] |= 0x20;
    NavTrigger* dest = NavTrigger_LastLinked(trigger, NULL);
    s32 destPoly = mesh->FindPoly(dest->pos, -1, 0);
    if (destPoly < 1) {
        if ((((u8*)&mesh->polys[poly].flags)[0] >> 6 & 1) == 0)
            return 3;
        RimTrace("Nav Trigger Link: linked destination not in mesh... it SHOULD belong to a portal, will link later \n");
        return 2;
    }
    mesh->Connect(poly, 3, destPoly, 3, 1);
    if (!NavMesh_HasVariation(mesh, trigger->variation))
        NavMesh_AddVariation(mesh, trigger->variation);
    return 1;
}

// Links every qualifying trigger of every zone to the mesh (numbering them in
// order); the mesh remembers the manager slot of its first link.
// PON_FIXTURE level: poke=0x4010023C:0x40400000 poke=0x4040004C:{0|1|2|3}
// PON_FIXTURE level: poke=0x4040009C:0x40500000 poke=0x40500034:{0|1|3} poke=0x4050006C:0x40600000
// PON_FIXTURE level: poke=0x40500124:{2|0|1} poke=0x4050015C:0x40610000 poke=0x40500214:{1|4}
// PON_FIXTURE level: poke=0x4050024C:0x40620000
// PON_TEST: args=0x40000100,0x40100100 ret=int seeds=128 use=level
// PON_TEST: stub=0x0009F523:{0|1|2|3|1|0|2} out=0x0009F523:3:{0|5|0x20}
PON_FUNC(0x0009F636) s32 NavLoad_LinkSpecialTriggers(SX3NavMesh* mesh, GamePointers* gp) {
    bool first = true;
    s32 count = 0;
    s32 slot = 0;
    s32 outside = 0;
    NavZone* zone = Nav_Level(gp)->zones;
    for (s32 z = 0; z < Nav_Level(gp)->numZones; z++, zone++) {
        NavTrigger* trigger = zone->triggers;
        for (s32 i = 0; i < zone->numTriggers; i++, trigger++) {
            s32 result = NavLoad_LinkTrigger(mesh, trigger, count, &slot);
            if (result != 0) {
                if (first) {
                    mesh->links = &g_navMeshes.links[slot];
                    first = false;
                }
                count++;
                if (result == 2)
                    outside++;
            }
        }
    }
    RimTrace("%i special link triggers were found in mesh.\n", count);
    if (outside > 0)
        RimTrace("%i of thes links go outside the mesh\n", outside);
    return count;
}

// ---- loading ---------------------------------------------------------------------------------

// Builds (create) or revisits mesh `index` from nav source `source`: the
// vertices are placed by the zone object whose id is `objectId`, the
// polygons take their flags from the source attributes. Then (link) the nav
// links and every combination of path-table variations are added, the mesh
// is auto-pulled (unless the source's bit 24 is set) and checked; (makePaths)
// the path tables are built; a new mesh goes into the manager.
// Original quirks: a NULL object array returns false without freeing the new
// mesh; the polygon count runs on over every zone that holds the object.
// PON_FIXTURE src: poke=0x40100100:{0|0x1000000} poke=0x40100128:{0|1|2} poke=0x40100140:{5|5|6}
// PON_FIXTURE src: poke=0x40100188:0x40180000 poke=0x40100194:{0|1|2}
// PON_FIXTURE src: poke=0x40100198:0x40190000 poke=0x401001A8:{0|0x401A0000|0x401A0000}
// PON_FIXTURE src: poke=0x401A0000:{0x123456|0x0300EA18|0|0x10} poke=0x401A0004:{0x42000008|0}
// PON_FIXTURE lvl: poke=0x4000023C:0x40400000 poke=0x4040004C:{1|2|0|1} poke=0x4040009C:0x40500000
// PON_FIXTURE lvl: poke=0x40500000:{0|0x10|0} poke=0x40500004:{3|7}
// PON_FIXTURE lvl: poke=0x40500030:{1|2|0|1} poke=0x40500068:{0x40600000|0x40600000|0x40600000|0}
// PON_FIXTURE lvl: poke=0x40600054:{5|4|6} poke=0x406000E4:{5|6|4}
// PON_FIXTURE lvl: poke=0x40600064:{0|1|0} poke=0x405000F0:{0x10|0}
// PON_FIXTURE lvl: poke=0x40500120:{0|1|2} poke=0x40500158:{0x40610000|0}
// PON_FIXTURE lvl: poke=0x40610054:{5|6|6} poke=0x406100E4:{5|5|6}
// PON_FIXTURE mesh: poke=0x00300830:{0|0x40700000} poke=0x00300834:{0x40700000|0}
// PON_FIXTURE mesh: poke=0x40700088:{0|0x40100100|0x40100100} poke=0x40700050:{0|1|2|4}
// PON_FIXTURE mesh: poke=0x40700054:{0x18|0xEA18|0x200} poke=0x40700056:{0x800|0x18}
// PON_FIXTURE mesh: poke=0x40700058:{0|0x2000|0x8000} poke=0x40710050:{1|3} poke=0x40720050:{0|2}
// PON_TEST: args=0x40000100,0x40100100,5,{0|1},{0|1|1},{0|1|1},{0|1|1} ret=bool seeds=256 use=src,lvl,mesh
// PON_TEST: stub=0x00046D5B:{0x40700000|0x40710000|0x40720000|0}
// PON_TEST: stub=0x0009FDF3:{0|1|0}
PON_FUNC(0x0009F707) bool NavLoad_LoadMesh(GamePointers* gp, NavSource* source, s32 objectId, s32 index,
                                           bool create, bool link, bool makePaths) {
    s32 numPolys = 1;
    SX3NavMesh* mesh;
    if (create) {
        mesh = new (SX3NAVLOAD_FILE, 0xB0) SX3NavMesh;
        NavLoad_DebugName_00023ECD(mesh, "AI_NavMesh");
        mesh->source = source;
    } else {
        mesh = g_navMeshes.meshes[index];
        if (mesh == NULL)
            return false;
    }
    u8 autoPull;
    if (mesh->source == NULL)
        autoPull = 0;
    else
        autoPull = ~(u8)(mesh->source->flags >> 24) & 1;
    if (create) {
        mesh->polys = (NavPoly*)operator new((source->numPolys + 1) * sizeof(NavPoly), SX3NAVLOAD_FILE, 0xD3);
        u32 numVerts = source->numVerts;
        Vec3* verts = (Vec3*)operator new(numVerts * sizeof(Vec3), SX3NAVLOAD_FILE, 0xD4);
        if (verts != NULL)
            VectorConstructorIterator_00011087(verts, sizeof(Vec3), numVerts, (void*)&NavVertex_Ctor_000FA33B);
        else
            verts = NULL;
        mesh->verts = verts;
        mesh->numVerts = source->numVerts;
        memset(mesh->polys, 0, (source->numPolys + 1) * sizeof(NavPoly));
        NavLevel* level = Nav_Level(gp);
        NavZone* zone = level->zones;
        s32 zonesLeft = level->numZones;
        bool found = false;
        if (zonesLeft > 0) {
            do {
                u8 noZone = zone->flags >> 4 & 1;
                s32 numObjects = zone->numObjects;
                NavObject* object = zone->objects;
                s32 i = 0;
                for (; i < numObjects; i++, object++) {
                    if (object == NULL)
                        return false;
                    if (object->id == objectId)
                        break;
                }
                if (i != numObjects) {
                    found = true;
                    mesh->zone = zone->number;
                    if (noZone)
                        mesh->zone = -1;
                    mesh->object = object;
                    mesh->zoneData = zone;
                    if (object != NULL && object->keyframe != NULL)
                        RimTrace("WARNING! NavMesh %s (ID %i)has an attached keyframe object!\n", source->name, index);
                    Vec3* in = source->verts;
                    u16(*p)[3] = source->polys;
                    u32* attr = source->attributes;
                    for (u32 v = 0; v < source->numVerts; v++) {
                        Vec3 out;
                        object->matrix.TransformPoint(in, &out);
                        Vec3* dst = &mesh->verts[v];
                        in++;
                        dst->x = out.x;
                        dst->y = out.y;
                        dst->z = out.z;
                    }
                    if (source->numPolys > 0) {
                        s32 left = source->numPolys;
                        do {
                            mesh->FormPoly(numPolys, (*p)[0], (*p)[1], (*p)[2]);
                            p++;
                            if (attr != NULL) {
                                u32 bits = *attr & 0xFFFFFF;
                                u8 attrByte = ((u8*)attr)[3];
                                mesh->polys[numPolys].flags = (u16)bits;
                                u32 variation = bits & 0xEA18;
                                mesh->polys[numPolys].attr = attrByte;
                                if (variation != 0 && !NavMesh_HasVariation(mesh, variation))
                                    NavMesh_AddVariation(mesh, variation);
                                attr++;
                            }
                            numPolys++;
                        } while (--left != 0);
                    }
                }
                zone++;
            } while (--zonesLeft > 0);
            if (found) {
                mesh->numPolys = numPolys;
                mesh->index = index;
                mesh->ConnectPolys();
                mesh->MarkDownFacing();
                goto linked;
            }
        }
        // `delete mesh` without a NULL test (the destructor is not virtual).
        mesh->~SX3NavMesh();
        operator delete(mesh);
        return false;
    }
linked:
    if (link) {
        NavLoad_LinkSpecialTriggers(mesh, gp);
        s32 combinations = 1 << mesh->numVariations;
        for (s32 c = 0; c < combinations; c++) {
            u32 mask = 0;
            u16* variation = mesh->variations;
            for (s32 bit = 1; bit < combinations; bit <<= 1, variation++)
                if ((c & bit) != 0)
                    mask |= *variation;
            if (!NavMesh_HasVariation(mesh, mask))
                NavMesh_AddVariation(mesh, mask);
        }
        if (autoPull) {
            RimTrace("Auto-pulling NavMesh\n");
            mesh->AutoPull(42.6f);
        } else {
            RimTrace("SKIPPING autopull\n");
        }
        mesh->CheckObtuse();
    }
    if (makePaths) {
        RimTrace("Creating Path data..");
        mesh->CreatePaths();
        RimTrace("..Complete. %i table variations created\n", mesh->numVariations);
    }
    if (create)
        g_navMeshes.Add(mesh, -1);
    return true;
}

// The id of the object whose nav mesh is being loaded (-1 initially).
extern s32 g_navLoadObject_002D0D68;
PON_REF(0x002D0D68, &g_navLoadObject_002D0D68);

// Loads every nav source of the level flagged 0x20 (numbered in order; a
// failed one gives its number to the next), then connects the meshes'
// portals when asked and there are two meshes or more. False if no mesh.
// PON_FIXTURE all: poke=0x4000023C:0x40400000 poke=0x40400058:{0|1|2|3} poke=0x404000A4:0x40500000
// PON_FIXTURE all: poke=0x40500000:{0x20|0|0x20} poke=0x405000C0:{0x20|0x20|0} poke=0x40500180:{0|0x20}
// PON_TEST: args=0x40000100,{0|1},{0|1},{0|1},{0|1|1} ret=bool seeds=128 use=all stub=0x0009F707:{1|0|1|1}
PON_FUNC(0x0009FB0B) bool NavLoad_LoadMeshes(GamePointers* gp, bool create, bool link, bool makePaths,
                                             bool connect) {
    s32 count = 0;
    NavSource* source = Nav_Level(gp)->sources;
    s32 left = Nav_Level(gp)->numSources;
    if (left > 0) {
        do {
            if ((((u8*)&source->flags)[0] & 0x20) != 0) {
                s32 objectId = source->objectId;
                g_navLoadObject_002D0D68 = objectId;
                RimTrace("\nLoading Nav Mesh # %i, %s\n", count, source->name);
                if (!NavLoad_LoadMesh(gp, source, objectId, count++, create, link, makePaths)) {
                    RimTrace("Warning! load failure on NavMesh %s\n", source->name);
                    count--;
                }
            }
            source++;
        } while (--left != 0);
    }
    RimTrace("\nCreated %i nav meshes\n", count);
    if (count == 0)
        return false;
    if (connect) {
        const char* message;
        if (count > 1) {
            RimTrace("Connecting Mesh Portals...\n ");
            g_navMeshes.ConnectPortals();
            message = "\nMesh Portals connection complete\n\n ";
        } else {
            message = "Only 1 Mesh. No Nav-Portals to create...\n ";
        }
        RimTrace(message);
    }
    return true;
}

// DEBUG_CALCULATENAVTABLESONGAMESIDE (hypothesis: a debug option byte).
extern u8 g_navCalcTablesOnGameSide_003007D5;
PON_REF(0x003007D5, &g_navCalcTablesOnGameSide_003007D5);

// Loads the nav meshes with the path tables streamed with the level (records
// at `data`, each aligned to 16 bytes from the level data), or builds the
// tables on the game side when there are none or the debug option says so.
// Returns the end of the table data (`data` when there is none).
// PON_FIXTURE tab: poke=0x4000023C:0x40400000 poke=0x404000E4:{0|1|2|3}
// PON_FIXTURE tab: poke=0x40500010:{0|3} poke=0x40500014:{0x40|0x24|0x10}
// PON_FIXTURE tab: poke=0x40500070:{1|0} poke=0x40500074:{0x14|0x30}
// PON_FIXTURE tab: poke=0x00300830:0x40600000 poke=0x00300834:0x40610000 poke=0x0030083C:0x40630000
// PON_TEST: args=0x40000100,{0x40500000|0x40500004|0x4050000F} ret=ptr seeds=128 use=tab
// PON_TEST: poke=0x003007D5:{0|0|1} poke=0x40400000:{0|4|0xC}
PON_FUNC(0x0009FBE1) void* NavLoad_LoadNavTables(GamePointers* gp, void* data) {
    s32 numTables = Nav_Level(gp)->numTables;
    if (g_navCalcTablesOnGameSide_003007D5 != 0 && numTables != 0)
        RimTrace("Streamed data for NavTables exists, but DEBUG_CALCULATENAVTABLESONGAMESIDE is overriding. NavMesh data will be build game side\n");
    if (numTables == 0) {
        RimTrace("\n\nNo Nav Tables coming in from Edward data, building all mesh data on game side\n");
        NavLoad_LoadMeshes(gp, 1, 1, 1, 1);
        return data;
    }
    if (g_navCalcTablesOnGameSide_003007D5 != 0)
        NavLoad_LoadMeshes(gp, 1, 1, 1, 1);
    else
        NavLoad_LoadMeshes(gp, 1, 1, 0, 0);
    u8* p = (u8*)data;
    u32 misalign = (u32)(p - (u8*)gp->m_13C) & 0xF;
    if (misalign != 0)
        p += 0x10 - misalign;
    if (numTables > 0) {
        s32 left = numTables;
        do {
            NavTableRecord* record = (NavTableRecord*)p;
            NavTable* table = (NavTable*)record->table;
            table->data = (u8*)(record + 1);
            p = (u8*)(record + 1) + record->size;
            if (g_navCalcTablesOnGameSide_003007D5 == 0) {
                RimTrace("Loading Table for mesh %i, size %i, NumEntries %i, TableVariation %x\n", record->mesh,
                         record->size, table->size, table->variation);
                g_navMeshes.meshes[record->mesh]->AddTable(table, 1);
            }
            misalign = (u32)(p - (u8*)gp->m_13C) & 0xF;
            if (misalign != 0)
                p += 0x10 - misalign;
        } while (--left != 0);
    }
    NavLoad_LoadMeshes(gp, 0, 0, 0, 1);
    return p;
}
