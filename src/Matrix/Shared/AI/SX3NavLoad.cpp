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

// Makes trigger `trigger` a nav link of the mesh if it qualifies (m_68 set,
// m_6C clear, none of flags 0x10000000 / 0x8000 / 0x200) and lies on a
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
    if (trigger->m_68 == NULL)
        return 0;
    u32 flags = trigger->flags;
    if ((flags & 0x10000000) != 0 || (flags & 0x8000) != 0 || (flags & 0x200) != 0 || trigger->m_6C != 0)
        return 0;
    s32 poly = mesh->FindPoly(trigger->pos, -1, 0);
    if (poly < 1)
        return 0;
    ((u8*)&trigger->variation)[1] |= 2;
    *out = g_navMeshes.AddLink(trigger, mesh->slot, poly);
    mesh->polys[poly].link = (u8)index;
    ((u8*)&mesh->polys[poly].flags)[0] |= 0x20;
    NavTrigger* dest = NavTrigger_LastLinked(trigger, 0);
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
