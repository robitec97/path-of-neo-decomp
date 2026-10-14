// SX3NavMesh.cpp - Z:\M3\Code\Matrix\Shared\AI\SX3NavMesh.cpp (__FILE__ of the
// allocations at 0x000A2945 and 0x000A49D9). Functions 0x0009FCEC-0x000A507D:
// nav mesh polygons, the mesh, path tables and the mesh manager
// (g_navMeshes, 0x00300830). Types in SX3NavMesh.h.
//
// Bounds: starts after SX3NavLoad.cpp's last function (the polygon helpers
// are the first functions without a loader string; see
// docs/findings/SX3NavMesh.md); ends with the manager's Reset (0x000A5002),
// before SX3Scheduler.cpp's first function.
#include "SX3NavMesh.h"

#include <pon/crt.h>

extern "C" int sprintf(char* buf, const char* format, ...);

// The empty debug hook that names an allocation (0x00023ECD).
void NavMesh_DebugName_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &NavMesh_DebugName_00023ECD);

// `new T[n]` of a type with an out-of-line default constructor: MSVC's
// `vector constructor iterator` with the (folded, empty) constructor 0x000FA33B.
void __stdcall VectorConstructorIterator_NavMesh_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_NavMesh_00011087);
void NavPathNode_Ctor_000FA33B();
PON_REF(0x000FA33B, &NavPathNode_Ctor_000FA33B);

#define SX3NAVMESH_FILE "Z:\\M3\\Code\\Matrix\\Shared\\AI\\SX3NavMesh.cpp"

// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// clang tests the result before the constructor, as MSVC 7.1 does.
void* operator new(unsigned int size, const char* file, int line) throw();

// ---- polygon helpers -------------------------------------------------------------------------
// "poly": a polygon at 0x4F000100 whose vertices are at 0x40800000
// (indices 0-3 poked, vertices from the lazily filled memory).
// PON_FIXTURE poly: poke=0x4F000120:0x40800000 poke=0x4F000110:{0|1|2|0x10000} poke=0x4F000114:{2|3|0x10001}

// PON_TEST: conv=thiscall args={0|1|2|-1|-2|-3|3|4|5} ret=ptr use=poly
PON_FUNC(0x0009FCEC) Vec3* NavPoly::GetVertex(s32 i) {
    if (i < 0)
        i += 3;
    if (i >= 3)
        i -= 3;
    return &verts[v[i]];
}

// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128
// PON_TEST: poke=0x4F00011C:{0|1|0x10|0xFFFF|0x4000} poke=0x4F000100:{0|0x41200000|0x7FC00000}
// PON_TEST: poke=0x40000100:{0|0x41200000|0xC1200000} poke=0x40000108:{0|0x42C80000|0x7F800000}
PON_FUNC(0x0009FD10) bool NavPoly::InRadius(const Vec3* p) {
    f32 dx = p->x - center.x;
    f32 dz = p->z - center.z;
    return (f32)(s32)((u32)radius << 6) > dz * dz + dx * dx;
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3} ret=int poke=0x4F000118:{0x80FF0102|0x01020304}
PON_FUNC(0x0009FD4E) s32 NavPoly::GetNeighbor(s32 edge) {
    if (edge == -1)
        edge = 2;
    if (edge == 3)
        edge = 0;
    return m_18[edge];
}

// PON_TEST: conv=thiscall args={0|1|2|3|4|0xFF|0x104} ret=int poke=0x4F000118:{0x03020100|0x04040404|0x00000004|0xFF010203}
PON_FUNC(0x0009FD69) s32 NavPoly::EdgeOf(s32 neighbor) {
    if (m_18[0] == neighbor)
        return 0;
    if (m_18[1] == neighbor)
        return 1;
    if (m_18[2] == neighbor)
        return 2;
    return m_18[3] == neighbor ? 3 : 6;
}

// PON_TEST: conv=thiscall args={0|1|2|3|7|8|-1},{0|1|2|3|5|-1},int ret=void seeds=128
// PON_TEST: poke=0x4F000100:0x40000100 poke=0x4F000104:{0|1|4|7|8}
PON_FUNC(0x0009FDA6) void NavTable::Set(u32 x, u32 y, u8 value) {
    if (y >= size || x >= size)
        return;
    s32 index = size * y + x;
    if ((index & 1) != 0) {
        u8* p = &data[index / 2];
        *p = (*p & 0xF0) | (value & 0xF);
    } else {
        u8* p = &data[index / 2];
        *p = (u8)(value << 4) + (*p & 0xF);
    }
}

// ---- path-table variations -------------------------------------------------------------------
// PON_FIXTURE vars: poke=0x40000150:{0|1|2|3|16} poke=0x40000154:{0x18|0x8|0xEA18}
// PON_FIXTURE vars: poke=0x40000156:{0x8|0x10|0x2000} poke=0x40000158:{0|0x18}

// PON_TEST: args=0x40000100,{0|8|0x10|0x18|0x2008|0xEA18|0x15E7|0xFFFF} ret=bool seeds=128 use=vars
PON_FUNC(0x0009FDF3) bool NavMesh_HasVariation(SX3NavMesh* mesh, u32 variation) {
    variation &= 0xEA18;
    for (s32 i = 0; i < mesh->numVariations; i++)
        if (variation == mesh->variations[i])
            return true;
    return false;
}

// PON_TEST: args=0x40000100,{0|8|0x10|0x18|0x2008|0xEA18|0x15E7|0xFFFF} ret=bool seeds=128 use=vars
PON_FUNC(0x0009FE24) bool NavMesh_AddVariation(SX3NavMesh* mesh, u32 variation) {
    u32 mask = variation & 0xEA18;
    if (mask == 0)
        return false;
    s32 count = mesh->numVariations;
    s32 i;
    for (i = 0; i < mesh->numVariations; i++)
        if (mask == mesh->variations[i])
            return false;
    if (i != count || i >= 0x10)
        return false;
    mesh->variations[count] = (u16)mask;
    mesh->numVariations++;
    return true;
}

// ---- routes ----------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args={-1|0|5|0x1FF} ret=void
PON_FUNC(0x0009FE6D) void NavRoute::Reset(s32 mesh) {
    memset(this, 0, sizeof(NavRoute));
    if (mesh != -1)
        this->mesh = (s8)mesh;
    m_2B = 0x25;
}

// PON_TEST: conv=thiscall args={-1|0|5|0x2F|0x1FF},int ret=void seeds=64 poke=0x4F00011C:{0|3|0x2F|0x81}
PON_FUNC(0x0009FE91) void NavRoute::Init(s32 mesh, u16 poly) {
    if (mesh != -1)
        this->mesh = (s8)mesh;
    else
        this->mesh = 0;
    table = NULL;
    m_16 = 0;
    m_18 = 0;
    m_1A = 0;
    this->poly = poly;
    nextMesh = g_navMeshes.next[this->mesh][goalMesh];
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0009FED7) void NavRoute::ClearState() {
    m_2B = 0x25;
    portal = 0;
}

// ---- the manager -----------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr this=0x00300830
PON_FUNC(0x0009FEE0) SX3NavMeshManager::SX3NavMeshManager() {
    numMeshes = 0;
    memset(route, -1, sizeof(route));
    memset(next, 0, sizeof(next));
    memset(portals, 0, sizeof(portals));
    memset(links, 0, 4);
    minY = 2.73e37f;
    numLinks = 0;
    numPortals = 0;
    numMeshes = 0;
    g_navFactors_003007D8[0] = 1.0f;
    g_navFactors_003007D8[1] = 0.3f;
    g_navFactors_003007D8[2] = 0.4f;
    g_navFactors_003007D8[3] = 0.5f;
    g_navFactors_003007D8[4] = 0.6f;
    g_navFactors_003007D8[5] = 0.7f;
    g_navFactors_003007D8[6] = 0.8f;
    g_navFactors_003007D8[7] = 0.9f;
    g_navFactors_003007D8[8] = 1.1f;
    g_navFactors_003007D8[9] = 1.2f;
    g_navFactors_003007D8[10] = 1.3f;
    g_navFactors_003007D8[11] = 1.4f;
    g_navFactors_003007D8[12] = 1.5f;
    g_navFactors_003007D8[13] = 1.6f;
    g_navFactors_003007D8[14] = 1.7f;
    g_navFactors_003007D8[15] = 1.8f;
    g_navFactors_003007D8[16] = 1.9f;
    g_navFactors_003007D8[17] = 2.0f;
    g_navFactors_003007D8[18] = 4.0f;
}

// Adds a mesh in `slot` (-1: the first free one) unless the manager is full,
// lowering the manager's minimum height to the mesh's lowest vertex.
// PON_TEST: conv=thiscall this=0x00300830 args=0x40000100,{-1|-1|0|5|0x30} ret=void seeds=128
// PON_TEST: poke=0x00300830:{0|0x40|0x40} poke=0x00300834:{0|0x40} poke=0x00300838:{0|0x40}
// PON_TEST: poke=0x40000108:{0|1|2|3} poke=0x4000010C:0x40100000 poke=0x00303B00:{0x42C80000|0x7DA44E4F|0xC2C80000}
// PON_TEST: poke=0x40100004:{0x41200000|0xC1200000|0x7FC00000} poke=0x40100010:{0x40A00000|0x43000000}
PON_FUNC(0x000A008C) void SX3NavMeshManager::Add(SX3NavMesh* mesh, s32 slot) {
    if (slot == -1)
        for (slot = 0; slot < 0x30; slot++)
            if (meshes[slot] == NULL)
                break;
    if (slot == 0x30)
        return;
    f32 lowest = 2.73e37f;
    if (mesh->numVerts > 0) {
        Vec3* v = mesh->verts;
        s32 left = mesh->numVerts;
        do {
            if (lowest > v->y)
                lowest = v->y;
            v++;
        } while (--left != 0);
    }
    if (minY > lowest)
        minY = lowest;
    meshes[slot] = mesh;
    mesh->slot = slot;
    numMeshes++;
}

// Which side of the line b->a (XZ) the points c and d (and e) lie on:
// 0 when c is left and d not, 1 when d is left (and c or e is), 2 otherwise.
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=int seeds=256
// PON_TEST: poke=0x40000100:{0|0x41200000|0xC1200000} poke=0x40000108:{0|0x41200000}
// PON_TEST: poke=0x40100100:{0|0x3F800000} poke=0x40100108:{0|0x3F800000|0xBF800000}
// PON_TEST: poke=0x40200100:{0x41200000|0xC1200000|0} poke=0x40200108:{0x40A00000|0xC0A00000}
// PON_TEST: poke=0x40300100:{0x41200000|0xC1200000|0} poke=0x40300108:{0x40A00000|0xC0A00000}
// PON_TEST: poke=0x40400100:{0x41200000|0xC1200000|0x7FC00000} poke=0x40400108:{0x40A00000|0xC0A00000}
PON_FUNC(0x000A00F8) s32 Nav_Side(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d, const Vec3* e) {
    f32 dx = a->x - b->x;
    f32 dz = a->z - b->z;
    bool cLeft = dx * (c->z - b->z) - dz * (c->x - b->x) > 0.0f;
    if ((d->z - b->z) * dx - (d->x - b->x) * dz > 0.0f) {
        if (!cLeft && (e->z - b->z) * dx - (e->x - b->x) * dz > 0.0f)
            return 2;
        return 1;
    }
    return cLeft ? 0 : 2;
}

// ---- polygon geometry ------------------------------------------------------------------------
// The value (radius² >> 6) + 1 must fit 16 bits; too big a radius is reported
// (and the once-flag 0x002D0D70 cleared) but stored truncated anyway.
extern u8 g_navRadiusWarn_002D0D70;
PON_REF(0x002D0D70, &g_navRadiusWarn_002D0D70);

// PON_TEST: conv=thiscall args={0|0x3F|0x40|0x3FFFBF|0x3FFFC0|0x7FFFFFFF|-64|-1} ret=void poke=0x002D0D70:{0|1}
PON_FUNC(0x000A01AA) void NavPoly::SetRadiusOuter(s32 radiusSq) {
    s32 value = radiusSq >> 6;
    if (value + 1 >= 0x10000) {
        if (g_navRadiusWarn_002D0D70 != 0)
            g_navRadiusWarn_002D0D70 = 0;
        RimTrace("NavMeshPoly: SetRadiusOuter... value of Radius too big to store!\n");
    }
    radius = (u16)(value + 1);
}

// PON_TEST: conv=thiscall ret=void seeds=128 use=poly stub=0x00017DC0:f{0|1.5|100.25|1e7|-1|nan|4096.7}
PON_FUNC(0x000A01E4) void NavPoly::ComputeRadius() {
    f32 maxDistSq = 0.0f;
    u16* index = v;
    s32 left = 3;
    do {
        f32 d = (f32)Vec3_DistanceSq_00017DC0(&center, &verts[*index]);
        if (d > maxDistSq)
            maxDistSq = d;
        index++;
    } while (--left != 0);
    m_1E = (u8)((s32)Nav_Ftol2(sqrt(maxDistSq)) >> 3) + 1;
    SetRadiusOuter((s32)(maxDistSq + 1.0f));
}

// PON_TEST: conv=thiscall ret=void seeds=64 use=poly
PON_FUNC(0x000A0270) void NavPoly::ComputeCenter() {
    Vec3* a = &verts[v[0]];
    Vec3* b = &verts[v[1]];
    Vec3* c = &verts[v[2]];
    center.x = (a->x + b->x + c->x) * 0.33333334f;
    center.y = (a->y + b->y + c->y) * 0.33333334f;
    center.z = (a->z + b->z + c->z) * 0.33333334f;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=64 use=poly
PON_FUNC(0x000A02EC) Vec3 NavPoly::GetNormal() {
    Vec3* a = &verts[v[0]];
    Vec3* b = &verts[v[1]];
    Vec3* c = &verts[v[2]];
    f32 e2x = c->x - b->x, e2y = c->y - b->y, e2z = c->z - b->z;
    f32 e1x = b->x - a->x, e1y = b->y - a->y, e1z = b->z - a->z;
    Vec3 n;
    n.x = e1y * e2z - e1z * e2y;
    n.y = e1z * e2x - e2z * e1x;
    n.z = e1x * e2y - e1y * e2x;
    n.Normalize_00023E46();
    Vec3 out;
    out.x = n.x;
    out.y = n.y;
    out.z = n.z;
    return out;
}

#define NAV_MIN(a, b) ((a) > (b) ? (b) : (a))
#define NAV_MAX(a, b) ((a) > (b) ? (a) : (b))

// Whether p lies on the polygon: within its radius, (flag 4) between 10 below
// its lowest and 200 above its highest corner, and inside its XZ triangle.
// PON_FIXTURE tri: poke=0x40800000:{0|0x41200000} poke=0x40800004:{0|0x42C80000|0x7FC00000} poke=0x40800008:{0|0xC1200000}
// PON_FIXTURE tri: poke=0x4080000C:{0x43480000|0x42C80000} poke=0x40800010:{0x41200000|0|0x43160000} poke=0x40800014:{0|0x41200000}
// PON_FIXTURE tri: poke=0x40800018:{0|0x42480000} poke=0x4080001C:{0x42C80000|0x41F00000} poke=0x40800020:{0x43480000|0x42C80000}
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=256 use=poly,tri stub=0x0009FD10:{1|1|1|0}
// PON_TEST: poke=0x4F000110:{0x10000|0x00020001} poke=0x4F000114:{2|0x10000} poke=0x4F00010C:{0|0x40000|0x4000000}
// PON_TEST: poke=0x40000100:{0x41A00000|0x42480000|0xC1200000|0x41200000} poke=0x40000104:{0|0x42C80000|0x43960000|0xC2200000|0x7FC00000|0xC1280000|0x43964000|0x43AF4000}
// PON_TEST: poke=0x40000108:{0x41A00000|0x42C80000|0xC1200000|0x7FC00000}
PON_FUNC(0x000A03B0) bool NavPoly::Contains(const Vec3* p) {
    if (!InRadius(p))
        return false;
    Vec3* a = &verts[v[0]];
    Vec3* b = &verts[v[1]];
    Vec3* c = &verts[v[2]];
    if ((((u8*)&flags)[0] & 4) != 0) {
        if (NAV_MIN(NAV_MIN(c->y, b->y), a->y) - 10.0f > p->y)
            return false;
        if (p->y > NAV_MAX(a->y, NAV_MAX(b->y, c->y)) + 200.0f)
            return false;
    }
    if (0.0f > (p->x - a->x) * (b->z - a->z) - (p->z - a->z) * (b->x - a->x))
        return false;
    if (0.0f > (c->z - b->z) * (p->x - b->x) - (p->z - b->z) * (c->x - b->x))
        return false;
    if (0.0f > (a->z - c->z) * (p->x - c->x) - (p->z - c->z) * (a->x - c->x))
        return false;
    return true;
}

// ---- the mesh --------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A0536) SX3NavMesh::SX3NavMesh() {
    memset((void*)this, 0, sizeof(SX3NavMesh));
    zone = -1;
    m_80 = 0;
    numTables = 0;
    m_84 = 0;
    numVariations = 1;
    polys = NULL;
    verts = NULL;
    for (s32 i = 0; i < 16; i++) {
        tables[i] = NULL;
        variations[i] = 0;
    }
}

// PON_FIXTURE tables: poke=0x4F000110:{0|0x40100000} poke=0x4F000114:{0|0x40200000} poke=0x4F000118:{0x40300000|0}
// PON_FIXTURE tables: poke=0x4F000140:{0|0x40400000} poke=0x4F00014C:{0x40500000|0} poke=0x4F000184:{0|0x2000|0xE000}
// PON_FIXTURE tables: poke=0x40100008:{0|0xA18|0x2A18|0x8} poke=0x40200008:{0xA18|0x2000|0|0xE018}
// PON_FIXTURE tables: poke=0x40300008:{0|0x18|0x2018|0xA18} poke=0x40400008:{0xE000|0xA18|0x10}
// PON_FIXTURE tables: poke=0x40500008:{0|0x2008|0xFFFF}

// PON_TEST: conv=thiscall args=0x40000100,{0|1|0x100} ret=int seeds=64 use=tables poke=0x4F00014C:{0|1|1}
// PON_TEST: poke=0x4F000110:{1|0} poke=0x4F000114:1 poke=0x4F000118:1 poke=0x4F00011C:1 poke=0x4F000120:1 poke=0x4F000124:1 poke=0x4F000128:1 poke=0x4F00012C:1 poke=0x4F000130:1 poke=0x4F000134:1 poke=0x4F000138:1 poke=0x4F00013C:1 poke=0x4F000140:1 poke=0x4F000144:1 poke=0x4F000148:1
PON_FUNC(0x000A058B) s32 SX3NavMesh::AddTable(NavTable* table, bool count) {
    for (s32 i = 0; i < 16; i++) {
        if (tables[i] == NULL) {
            tables[i] = table;
            if (count)
                numTables++;
            return i;
        }
    }
    return -1;
}

// The table for no extra variation: one whose variation is exactly 0xA18,
// else the last with variation 0, else the first (only tables of the
// blocked variation m_84 & 0xE000 when bits are blocked).
// PON_TEST: conv=thiscall ret=ptr seeds=128 use=tables
PON_FUNC(0x000A05BC) NavTable* SX3NavMesh::GetDefaultTable() {
    NavTable* result = NULL;
    for (s32 i = 0; i < 16; i++) {
        NavTable* table = tables[i];
        if (table == NULL)
            continue;
        if (m_84 != 0 && (u16)((u16)table->variation & 0xE000) != m_84)
            continue;
        if (table->variation == 0xA18)
            return tables[i];
        if (table->variation == 0)
            result = table;
        if (result == NULL)
            result = table;
    }
    return result;
}

// The table for the blocked bits plus `extra`: an exact match, else the best
// fitting one (most 0xA18 bits); reports when none or a mismatch is found.
// PON_TEST: conv=thiscall args={0|0x8|0x10|0x18|0xA18|0x2000|0xE018} ret=ptr seeds=128 use=tables
PON_FUNC(0x000A0610) NavTable* SX3NavMesh::GetTable(u16 extra) {
    NavTable* best = NULL;
    u16 want = m_84 | extra;
    s32 i;
    for (i = 0; i < 16; i++) {
        if (tables[i] == NULL)
            continue;
        u32 cur = m_84;
        u32 variation = tables[i]->variation;
        if ((variation & cur) != cur)
            continue;
        if (variation == want)
            return tables[i];
        if (best != NULL && (variation & 0xA18) <= (best->variation & 0xA18))
            continue;
        u32 tv = tables[i]->variation;
        if ((tv & want) == tv)
            best = tables[i];
        if (best == NULL || (variation & best->variation) != best->variation) {
            AI_ReportCurrent_0009D13E(-1);
            RimTrace("NavMesh Assert!(Outputting warning, not stopping:\n >>>   %s", 0);
        }
    }
    if (i == 16 && best == NULL) {
        AI_ReportCurrent_0009D13E(-1);
        return NULL;
    }
    return best;
}

// PON_FIXTURE open: poke=0x4F000100:{0|1|2|3|5} poke=0x4F000104:0x40800000 poke=0x4F000184:{0|0x10|0x1000}
// PON_FIXTURE open: poke=0x40800032:{0|0x10|0x80|0x1000|0xA18|0x0808} poke=0x40800056:{0|0x18|0x0200}
// PON_TEST: conv=thiscall args={-1|0|1|2|3|4} ret=bool seeds=128 use=open
PON_FUNC(0x000A06E9) bool SX3NavMesh::IsPolyOpen(s32 poly) {
    if (poly < 1 || poly >= numPolys)
        return false;
    u16 f = polys[poly].flags;
    if ((f & m_84) != 0 || (f & 0x1080) != 0)
        return false;
    return true;
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|4},{0|8|0x18|0xA18|0x10000} ret=bool seeds=128 use=open
PON_FUNC(0x000A071B) bool SX3NavMesh::IsPolyOpenFor(s32 poly, u16 mask) {
    if (poly < 1 || poly >= numPolys)
        return false;
    u32 f = polys[poly].flags;
    if ((f & m_84) != 0 || (f & 0x1080) != 0)
        return false;
    f &= 0xA18;
    return (mask & f) == f;
}

// The brains on this mesh drop their path table when its blocked bits change.
// PON_FIXTURE brains: stub=0x0009D177:{0x40100000|0x40200000|0x40300000|0} poke=0x40100244:0x4F000100
// PON_FIXTURE brains: poke=0x40200244:{0x4F000100|0} poke=0x40200254:{0|0x40} poke=0x40300244:0x4F000100

// PON_TEST: conv=thiscall args={0|8|0x2000|0x2008} ret=void seeds=64 use=brains,vars
// PON_TEST: poke=0x4F000184:{0|8|0x2000} stub=0x0009FDF3:{0|1}
PON_FUNC(0x000A075C) void SX3NavMesh::Block(u16 bits) {
    m_84 |= bits;
    u16 cur = m_84;
    if (!NavMesh_HasVariation(this, cur))
        m_84 = ~bits & cur;
    for (NavBrain* brain = g_navOverlord_002FBEA8.Next(NULL); brain != NULL; brain = g_navOverlord_002FBEA8.Next(brain))
        if (brain->mesh == this && brain->route.table != NULL)
            brain->route.table = NULL;
}

// PON_TEST: conv=thiscall args={0|8|0x2000|0x2008} ret=void seeds=64 use=brains poke=0x4F000184:{0|8|0x2000|0xFFFF}
PON_FUNC(0x000A07BE) void SX3NavMesh::Unblock(u16 bits) {
    m_84 &= ~bits;
    for (NavBrain* brain = g_navOverlord_002FBEA8.Next(NULL); brain != NULL; brain = g_navOverlord_002FBEA8.Next(brain))
        if (brain->mesh == this && brain->route.table != NULL)
            brain->route.table = NULL;
}

// ---- points and polygons ---------------------------------------------------------------------
// "mesh": polygons at 0x40800000 (numPolys poked), vertices at 0x40900000.
// PON_FIXTURE mesh: poke=0x4F000104:0x40800000 poke=0x4F00010C:0x40900000

// p moved along the polygon's normal onto its plane.
// PON_TEST: conv=thiscall args=ptr,ptr,{1|2|3} ret=ptr seeds=64 use=mesh
// PON_TEST: poke=0x40800044:0x40900000 poke=0x40800068:0x40900000 poke=0x4080008C:0x40900000
PON_FUNC(0x000A07FF) Vec3 SX3NavMesh::ProjectOntoPoly(const Vec3* p, s32 poly) {
    NavPoly* q = &polys[poly];
    Vec3 n = q->GetNormal();
    Vec3* b = &q->verts[q->v[1]];
    f32 d = (p->y * n.y + p->z * n.z + p->x * n.x) - (b->y * n.y + b->z * n.z + b->x * n.x);
    f32 t = 0.0f - d;
    Vec3 out;
    out.x = p->x + n.x * t;
    out.y = p->y + n.y * t;
    out.z = p->z + n.z * t;
    return out;
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|2|3} ret=ptr seeds=32 use=mesh
PON_FUNC(0x000A08D7) Vec3 SX3NavMesh::ClampToPoly(const Vec3* p, s32 poly) {
    NavPoly* q = &polys[poly];
    Vec3 out;
    Vec3_ClampToTriangle(&out, p, &q->verts[q->v[0]], &q->verts[q->v[1]], &q->verts[q->v[2]]);
    return out;
}

// The polygon holding pos: first the hint (if above 1), its neighbours and
// theirs, then (unless nearHintOnly) every polygon. 0 if none or the mesh is
// not ready (m_80 == 0). Original quirk: polygon 1 is never used as a hint.
// PON_FIXTURE find: poke=0x4F000180:{1|1|1|0} poke=0x4F000100:{5|5|3|0x100}
// PON_FIXTURE find: poke=0x40800054:{0x00000302|0x00000400|0x00010000} poke=0x40800078:{0x00040401|0x00000002}
// PON_FIXTURE find: poke=0x4080009C:{0x00020401|0x00000003} poke=0x408000C0:{0x00030201|0x01020304}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,{-1|0|1|2|3|4|5},{0|1|0x100} ret=int seeds=256 use=mesh,find
// PON_TEST: stub=0x000A03B0:{0|0|0|0|0|0|0|0|0|1}
PON_FUNC(0x000A0921) s32 SX3NavMesh::FindPoly(Vec3 pos, s32 hint, bool nearHintOnly) {
    if (m_80 == 0)
        return 0;
    if (hint >= numPolys) {
        hint = 0;
        nearHintOnly = false;
    }
    if (hint > 1) {
        NavPoly* polys = this->polys;
        NavPoly* h = &polys[hint];
        if (h->Contains(&pos))
            return hint;
        u8* n1 = h->m_18;
        for (s32 i = 0; i < 3; i++, n1++) {
            s32 a = *n1;
            if (a == 0)
                continue;
            NavPoly* pa = &polys[a];
            if (pa->Contains(&pos))
                return a;
            u8* n2 = pa->m_18;
            for (s32 j = 0; j < 3; j++, n2++) {
                s32 b = *n2;
                if (b == 0 || b == hint)
                    continue;
                NavPoly* pb = &polys[b];
                if (pb->Contains(&pos))
                    return b;
                u8* n3 = pb->m_18;
                for (s32 k = 0; k < 3; k++, n3++) {
                    s32 c = *n3;
                    if (c == 0 || c == hint || c == *n1)
                        continue;
                    if (polys[c].Contains(&pos))
                        return c;
                }
            }
        }
        if (nearHintOnly)
            return 0;
    }
    s32 count = numPolys;
    NavPoly* q = &polys[1];
    for (s32 i = 1; i < count; i++, q++)
        if (q->Contains(&pos))
            return i;
    return 0;
}

#define NAV_LOWER(q, a, b) ((q)->verts[b].y > (q)->verts[a].y ? (a) : (b))

// The polygon with an open edge (no neighbour) nearest to pos: only polygons
// whose lowest corner is at most 20 above pos (flag 4) and (useRadius) whose
// circle (m_1E * 8 + 90) holds pos. 0 if none.
// PON_FIXTURE near: poke=0x4F000100:{1|2|3|4} poke=0x4080002E:{0x40000|0|0x4000000}
// PON_FIXTURE near: poke=0x40800034:{0x01000000|0|0x01010101} poke=0x40800052:{0x40000|0x0}
// PON_FIXTURE near: poke=0x40800058:{0|0x00010000|0x10100} poke=0x40800042:{0x30000|0}
// PON_FIXTURE near: poke=0x40800010:{0x00010000|0x00020001} poke=0x40800014:{2|0}
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,{0|1|0x100} ret=int seeds=256 use=mesh,near
// PON_TEST: poke=0x40800044:0x40900000 poke=0x40800068:0x40900000 poke=0x4080008C:0x40900000
// PON_TEST: stub=0x00113376:f{0|1e5|1e9|nan|50|8200|8000} stub=0x00017DC0:f{0|1e5|1e38|nan|50.5|3e37}
PON_FUNC(0x000A0A75) s32 SX3NavMesh::FindNearestEdgePoly(Vec3 pos, bool useRadius) {
    s32 best = 0;
    f32 bestDist = 2.73e37f;
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        if ((((u8*)&q->flags)[0] >> 2 & 1) != 0) {
            u16 lowest = NAV_LOWER(q, NAV_LOWER(q, q->v[0], q->v[1]), q->v[2]);
            if (q->verts[lowest].y > pos.y + 20.0f)
                continue;
        }
        if (useRadius) {
            f32 d = (f32)Vec3_DistanceSqXZ(&pos, &q->center);
            f32 r = (f32)(s32)(polys[i].m_1E << 3) + 90.0f;
            if (d > r * r)
                continue;
        }
        for (s32 e = 0; e < 3; e++) {
            if (polys[i].m_18[e] != 0)
                continue;
            NavPoly* p = &polys[i];
            s32 e2 = e != 2 ? e + 1 : 0;
            Vec3 closest;
            Vec3_ClosestOnSegment(&closest, &pos, &p->verts[p->v[e]], &p->verts[p->v[e2]]);
            x87 d = Vec3_DistanceSq_00017DC0(&pos, &closest);
            f32 df = (f32)d;
            if (bestDist > d) {
                bestDist = df;
                best = i;
            }
        }
    }
    return best;
}

// PON_TEST: conv=thiscall args={1|2},{0|1|2|3},{0|1|0x102},{0|2|3},{0|1|0x100} ret=void use=mesh
PON_FUNC(0x000A0C43) void SX3NavMesh::Connect(s32 poly, s32 edge, s32 other, s32 otherEdge, bool oneWay) {
    polys[poly].m_18[edge] = (u8)other;
    if (!oneWay)
        polys[other].m_18[otherEdge] = (u8)poly;
}

// Flags (0x800) the polygons whose normal points down (y below -0.45).
// GetNormal returns its result through the hidden pointer (EAX): executed.
// PON_TEST: conv=thiscall ret=void seeds=64 use=mesh poke=0x4F000100:{0|1|2|3|4} execute=0x000A02EC
// PON_TEST: poke=0x40800044:0x40900000 poke=0x40800068:0x40900000 poke=0x4080008C:0x40900000
PON_FUNC(0x000A0C7A) void SX3NavMesh::MarkDownFacing() {
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        if (-0.45f > q->GetNormal().y)
            ((u8*)&q->flags)[1] |= 8;
    }
}

// "Sec:<zone> MeshID:<slot> Poly <n>. <source name>" and the polygon's
// corners in 3DSMAX coordinates (x, -z, y).
// PON_TEST: conv=thiscall args=ptr,{1|2} ret=ptr seeds=32 use=mesh poke=0x4F000188:0x40100000
PON_FUNC(0x000A0CC4) char* SX3NavMesh::DescribePoly(char* buf, s32 poly) {
    sprintf(buf, "Sec:%i  MeshID:%i  Poly %i. %s \n Absolute 3DSMAX (z = height) coordinates:\n ", zone, slot, poly,
            source->name);
    u16* index = polys[poly].v;
    for (s32 left = 3; left != 0; left--, index++) {
        Vec3* v = &verts[*index];
        sprintf(buf, "%s ***Vertex: (%i, %i, %i)\n", buf, (s32)v->x, -(s32)v->z, (s32)v->y);
    }
    return buf;
}

// PON_TEST: conv=thiscall args={1|2} ret=void
PON_FUNC(0x000A0D44) void SX3NavMesh::PrintPoly(s32 poly) {
    char buf[0x200];
    DescribePoly(buf, poly);
    RimTrace("%s", buf);
}

// Original quirk: the description goes into a 0x80-byte buffer.
// PON_TEST: conv=thiscall args=str:oops,{1|2},{0|1|0x100} ret=void
PON_FUNC(0x000A0D73) void SX3NavMesh::WarnPoly(const char* message, s32 poly, bool danger) {
    char line[0x200];
    char desc[0x80];
    DescribePoly(desc, poly);
    sprintf(line, "%s %s", message, desc);
    if (danger) {
        RimTrace("!!!**** DANGER!!! ***** DANGER ******\n");
        RimTrace(line);
    }
}

// ---- auto-pull -------------------------------------------------------------------------------
// Pulls the vertices of open edges (no neighbour; not on portal polygons)
// inwards by `distance`: each edge pushes its two vertices along the edge
// direction turned -90 degrees about the polygon normal; a vertex pushed by
// several edges gets the components of the others removed and moves
// sqrt(2) * distance. Centres and radii are then recomputed. Room for 400
// vertices. Original bug: the "pushed more than once" test of the second
// pass reads the mark of the last vertex touched, not of each vertex.
// PON_FIXTURE pull: stub=0x00046AC8:{0x40A00000|0x40A00000|0x40A00000|0} out=0x00046AC8:*0x40A00000:{0|0x3F800000}
// PON_TEST: conv=thiscall args=float ret=void seeds=128 use=mesh,pull execute=0x000A02EC
// PON_TEST: poke=0x4F000100:{0|1|2|3} poke=0x40800010:{0x00010000|0x00020001} poke=0x40800014:{2|0x10000}
// PON_TEST: poke=0x40800034:{0x00010000|0x00030001|0x00010003} poke=0x40800038:{0x00030000|0x00010002}
// PON_TEST: poke=0x4080003C:{0|0x01000000|0x00010100} poke=0x4080002E:{0|0x40} poke=0x40800044:0x40900000
// PON_TEST: poke=0x40800058:{0x00030000|0x00020003} poke=0x4080005C:{3|0x10000} poke=0x40800060:{0|0x01000000}
// PON_TEST: poke=0x40800068:0x40900000 stub=0x00059611:{0|1|1|1|0}
PON_FUNC(0x000A0DC5) void SX3NavMesh::AutoPull(f32 distance) {
    Vec3* pull = (Vec3*)SXAlloc_Alloc(400 * sizeof(Vec3), "AI_NavMeshEdgePullVertecies", 0, 0, 0);
    u8* marks = (u8*)SXAlloc_Alloc(400, "AI_NavMeshEdgePull_ByteMarkers", 0, 0, 0);
    if (pull == NULL)
        return;
    memset(pull, 0, 400 * sizeof(Vec3));
    memset(marks, 0, 400);
    u32 vertex = 0;
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        if ((((u8*)&q->flags)[0] >> 6 & 1) != 0)
            continue;
        u8* neighbor = &q->m_18[2];
        u16* index = &q->v[2];
        s32 k = 3;
        for (s32 left = 3; left != 0; left--, index -= 1, neighbor--, k--) {
            if (*neighbor != 0)
                continue;
            Vec3 normal = q->GetNormal();
            Vec3* a = &q->verts[*index];
            u16* other = &q->v[k % 3];
            Vec3* b = &q->verts[*other];
            Vec3 edge;
            edge.x = b->x - a->x;
            edge.y = b->y - a->y;
            edge.z = b->z - a->z;
            edge.Normalize_00023E46();
            edge.RotateAboutAxis(&normal, -90.0f);
            for (s32 j = 0; j <= 1; j++) {
                vertex = j == 0 ? *index : *other;
                Vec3* p = &pull[vertex];
                if (Vec3_IsZero_00059611(p)) {
                    p->x = edge.x;
                    p->y = edge.y;
                    p->z = edge.z;
                } else {
                    marks[vertex]++;
                    f32 dot = p->z * edge.z + p->x * edge.x + edge.y * p->y;
                    f32 sx = p->x * dot;
                    f32 sy = p->y * dot;
                    f32 sz = p->z * dot;
                    p->y = (edge.y - sy) + p->y;
                    p->x = p->x + (edge.x - sx);
                    p->z = p->z + (edge.z - sz);
                }
            }
        }
    }
    Vec3* p = pull;
    for (s32 left = 400; left != 0; left--, p++) {
        if (Vec3_IsZero_00059611(p))
            continue;
        if (marks[vertex] == 0) {
            p->x = p->x * distance;
            p->y = p->y * distance;
            p->z = p->z * distance;
        } else {
            p->Normalize_00023E46();
            f32 scale = distance * 1.4142135f;
            p->x = p->x * scale;
            p->y = p->y * scale;
            p->z = p->z * scale;
        }
        Vec3* v = &verts[p - pull];
        v->x = p->x + v->x;
        v->y = p->y + v->y;
        v->z = p->z + v->z;
    }
    for (s32 i = 1; i < numPolys; i++) {
        polys[i].ComputeCenter();
        polys[i].ComputeRadius();
    }
    SXAlloc_Free(pull, 0);
    SXAlloc_Free(marks, 0);
}

// ---- debug drawing ---------------------------------------------------------------------------
// The line / triangle drawing of the debug build is the empty function
// 0x00023ECD here: (colour, a, b, c or NULL, width). The calls stay.
void NavMesh_DebugDraw_00023ECD(s32 color, const Vec3* a, const Vec3* b, const Vec3* c, f32 width);
PON_REF(0x00023ECD, &NavMesh_DebugDraw_00023ECD);

// "draw": four polygons at 0x40800024.., vertices 0-3 at 0x40900000.
// PON_FIXTURE draw: use=mesh poke=0x4F000100:{1|2|3|5} poke=0x40800044:0x40900000 poke=0x40800068:0x40900000
// PON_FIXTURE draw: poke=0x4080008C:0x40900000 poke=0x408000B0:0x40900000
// PON_FIXTURE draw: poke=0x40800034:{0x00010000|0x00020001} poke=0x40800038:{2|3} poke=0x40800058:{0x00030002|0x00010000}
// PON_FIXTURE draw: poke=0x4080005C:{1|3} poke=0x4080007C:{0x00020000|0x00030001} poke=0x40800080:{3|0}
// PON_FIXTURE draw: poke=0x408000A0:{0x00010003|0x00020000} poke=0x408000A4:{0|1}
// PON_FIXTURE draw: poke=0x40800030:{0|0x08000000|0x40000000|0x20000000} poke=0x40800054:{0x00200000|0x00600000|0x04000000|0xE0000000}
// PON_FIXTURE draw: poke=0x40800078:{0x0C000000|0x00200000|0x20000000} poke=0x4080009C:{0x00400000|0x80000000|0x08200000}
// PON_FIXTURE draw: poke=0x4080003C:{0|0x02000000|0x00020100} poke=0x40800060:{0|0x01000000|0x00000300}
// PON_FIXTURE draw: poke=0x40800084:{0x03000000|0|0x01010101} poke=0x408000A8:{0x02000000|0}
// PON_FIXTURE draw: deref=0x00023ECD:1:12 deref=0x00023ECD:2:12

// Triangles whose facing disagrees with their "down" flag 0x800 (and, with
// `blocked`, those of variation bit 0x400), with posts 30 up or down.
// PON_TEST: conv=thiscall args=int,{0|1|0x100} ret=void seeds=128 use=draw execute=0x000A02EC
PON_FUNC(0x000A114B) void SX3NavMesh::DrawFlipped(s32 color, bool blocked) {
    f32 offset = 30.0f;
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        bool draw = false;
        f32 ny = q->GetNormal().y;
        u16 f = q->flags;
        u8 down = (u8)(f >> 11) & 1;
        if ((down && ny > 0.0f) || (!down && 0.0f > ny)) {
            draw = true;
            offset = 0.0f > ny ? 30.0f : -30.0f;
        }
        if (blocked && (f >> 10 & 1) != 0) {
            draw = true;
            offset = 30.0f;
        }
        if (!draw)
            continue;
        Vec3 a = q->verts[q->v[0]];
        Vec3 b = q->verts[q->v[1]];
        Vec3 c = q->verts[q->v[2]];
        NavMesh_DebugDraw_00023ECD(color, &a, &b, &c, 5.0f);
        Vec3 t;
        t.x = a.x;
        t.z = a.z;
        t.y = a.y + offset;
        NavMesh_DebugDraw_00023ECD(color, &a, &t, NULL, 5.0f);
        a.y = a.y + offset;
        t.x = b.x;
        t.z = b.z;
        t.y = b.y + offset;
        NavMesh_DebugDraw_00023ECD(color, &b, &t, NULL, 5.0f);
        b.y = b.y + offset;
        t.x = c.x;
        t.z = c.z;
        t.y = c.y + offset;
        NavMesh_DebugDraw_00023ECD(color, &c, &t, NULL, 5.0f);
        c.y = c.y + offset;
        NavMesh_DebugDraw_00023ECD(color, &a, &b, &c, 5.0f);
    }
}

// Triangles with variation bits (0xE000), 16 up (down for "down" ones); the
// blocked ones with lines to their centre.
// PON_TEST: conv=thiscall args=int ret=void seeds=128 use=draw poke=0x4F000184:{0|0x2000|0xE000|0x8000}
PON_FUNC(0x000A13B9) void SX3NavMesh::DrawVariations(s32 color) {
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        u32 f = q->flags;
        if ((((u8*)&q->flags)[1] & 0xE0) == 0)
            continue;
        f32 offset = (f >> 11 & 1) != 0 ? -16.0f : 16.0f;
        Vec3 a = q->verts[q->v[0]];
        Vec3 b = q->verts[q->v[1]];
        a.y = a.y + offset;
        b.y = b.y + offset;
        Vec3 c = q->verts[q->v[2]];
        c.y = c.y + offset;
        NavMesh_DebugDraw_00023ECD(color, &a, &b, &c, 2.5f);
        if ((q->flags & m_84) != 0) {
            Vec3 t;
            t.x = q->center.x;
            t.z = q->center.z;
            t.y = offset * 5.0f + q->center.y;
            NavMesh_DebugDraw_00023ECD(color, &a, &t, NULL, 5.0f);
            NavMesh_DebugDraw_00023ECD(color, &b, &t, NULL, 5.0f);
            NavMesh_DebugDraw_00023ECD(color, &c, &t, NULL, 5.0f);
        }
    }
}

// Nav-link triangles (flag 0x20, not portals) 16 up, with a line to the
// polygon they link to (m_18[3]). Starts at polygon 0.
// PON_TEST: conv=thiscall args=int ret=void seeds=128 use=draw poke=0x40800004:0x40900000 poke=0x40800020:0x40900000
// PON_TEST: poke=0x4080000C:{0x00200000|0} poke=0x40800018:0x02000000
PON_FUNC(0x000A1579) void SX3NavMesh::DrawLinks(s32 color) {
    for (s32 i = 0; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        u8 f = (u8)q->flags;
        if ((f >> 5 & 1) == 0 || (f >> 6 & 1) != 0)
            continue;
        Vec3 a = q->verts[q->v[0]];
        Vec3 b = q->verts[q->v[1]];
        Vec3 c = q->verts[q->v[2]];
        a.y = a.y + 16.0f;
        b.y = b.y + 16.0f;
        c.y = c.y + 16.0f;
        NavMesh_DebugDraw_00023ECD(color, &a, &b, &c, 5.0f);
        if (q->m_18[3] != 0) {
            a = q->center;
            NavPoly* other = &polys[q->m_18[3]];
            b = other->center;
            a.y = a.y + 16.0f;
            b.y = b.y + 16.0f;
            NavMesh_DebugDraw_00023ECD(color, &a, &b, NULL, 5.0f);
        }
    }
}

// Every edge once (open edges and those to a later polygon), 10 up, and the
// nav links from centre to centre.
// PON_TEST: conv=thiscall args=int ret=void seeds=128 use=draw
PON_FUNC(0x000A1712) void SX3NavMesh::DrawEdges(s32 color) {
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        for (s32 e = 2; e >= 0; e--) {
            s32 n = q->m_18[e];
            if (n < i && n != 0)
                continue;
            Vec3 a = q->verts[q->v[e]];
            Vec3 b = q->verts[q->v[e != 2 ? e + 1 : 0]];
            a.y = a.y + 10.0f;
            b.y = b.y + 10.0f;
            NavMesh_DebugDraw_00023ECD(color, &a, &b, NULL, 1.8f);
        }
        if ((((u8*)&q->flags)[0] >> 5 & 1) != 0 && q->m_18[3] != 0)
            NavMesh_DebugDraw_00023ECD(color, &q->center, &polys[q->m_18[3]].center, NULL, 5.0f);
    }
}

// The open edges (no neighbour), 10 up.
// PON_TEST: conv=thiscall args=int ret=void seeds=128 use=draw
PON_FUNC(0x000A1849) void SX3NavMesh::DrawOpenEdges(s32 color) {
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        for (s32 e = 2; e >= 0; e--) {
            if (q->m_18[e] != 0)
                continue;
            Vec3 a = q->verts[q->v[e]];
            Vec3 b = q->verts[q->v[e != 2 ? e + 1 : 0]];
            a.y = a.y + 10.0f;
            b.y = b.y + 10.0f;
            NavMesh_DebugDraw_00023ECD(color, &a, &b, NULL, 3.0f);
        }
    }
}

// ---- straight lines over the mesh ------------------------------------------------------------

// The furthest polygon along the route from `start` (at pos) towards `goal`
// that can be reached in a straight line: follows the path table's edges
// while the target (the next polygon's centre, or goalPos) stays inside the
// funnel of the closed edges seen so far. At most 61 steps.
// PON_FIXTURE fv: use=mesh poke=0x4F000100:6 poke=0x40100000:{0|0x40200000} poke=0x4010000C:{0x40300000|0x40300000|0} poke=0x40100012:{0|8}
// PON_FIXTURE fv: poke=0x40800034:{0x00010000|0x00030002} poke=0x40800038:{2|0x10000} poke=0x4080003C:{0x02|0x0203|0x000302}
// PON_FIXTURE fv: poke=0x40800058:{0x00030002|0x00010000} poke=0x4080005C:{1|3} poke=0x40800060:{0x0301|0x0103|0x040100}
// PON_FIXTURE fv: poke=0x4080007C:{0x00020000|0x00030001} poke=0x40800080:{3|0} poke=0x40800084:{0x0402|0x020400}
// PON_FIXTURE fv: poke=0x408000A0:{0x00010003|0x00020000} poke=0x408000A4:{0|1} poke=0x408000A8:{0x0503|0x000503}
// PON_FIXTURE fv: poke=0x40800044:0x40900000 poke=0x40800068:0x40900000 poke=0x4080008C:0x40900000 poke=0x408000B0:0x40900000
// PON_FIXTURE fv: poke=0x408000D4:0x40900000
// PON_TEST: conv=thiscall args={1|2|3},ptr,{2|3|4|5},ptr,0x40100000 ret=int seeds=256 use=fv
// PON_TEST: stub=0x0008341B:{0|1|2|3|6|7|0|1} stub=0x000A00F8:{0|1|2|0|1} stub=0x000A071B:{1|0|1}
// PON_TEST: stub=0x000832F9:f{-1|1|-1|-1|1} stub=0x000A05BC:{0x40300000|0}
PON_FUNC(0x000A1942) s32 SX3NavMesh::FurthestVisible(s32 start, const Vec3* pos, s32 goal, const Vec3* goalPos,
                                                     NavRoute* route) {
    NavTable* table = route->table;
    if (table == NULL) {
        table = GetDefaultTable();
        if (table == NULL)
            return start;
    }
    NavPoly* sp = &polys[start];
    s32 current = start;
    s32 e = table->Get(start, goal);
    if (e == 6 || e == 7)
        return start;
    NavPoly* q = &polys[start];
    s32 next = q->m_18[e];
    Vec3* va = &q->verts[q->v[e]];
    Vec3 left;
    left.x = va->x - pos->x;
    left.y = va->y - pos->y;
    left.z = va->z - pos->z;
    Vec3* vb = &sp->verts[sp->v[(e + 1) % 3]];
    Vec3 right;
    right.x = vb->x - pos->x;
    right.y = vb->y - pos->y;
    right.z = vb->z - pos->z;
    left.Normalize_00023E46();
    right.Normalize_00023E46();
    s32 tries = 61;
    do {
        NavPoly* np = &polys[next];
        const Vec3* tp = next != goal ? &np->center : goalPos;
        Vec3 t;
        t.x = tp->x;
        t.y = tp->y;
        t.z = tp->z;
        s32 side = Nav_Side(pos, &t, &np->verts[np->v[0]], &np->verts[np->v[1]], &np->verts[np->v[2]]);
        if (np->m_18[side] == 0)
            return current;
        s32 side2 = Nav_Side(&t, pos, &sp->verts[sp->v[0]], &sp->verts[sp->v[1]], &sp->verts[sp->v[2]]);
        if (polys[start].m_18[side2] == 0)
            return current;
        Vec3 d;
        d.x = t.x - pos->x;
        d.y = t.y - pos->y;
        d.z = t.z - pos->z;
        if (Vec3_CrossSignXZ(&left, &d) > 0.0f)
            return current;
        if (Vec3_CrossSignXZ(&d, &right) > 0.0f)
            return current;
        current = next;
        if (next == goal)
            return goal;
        e = table->Get(next, goal);
        if (e == 6 || e == 7 || e == 3)
            return next;
        next = np->m_18[e];
        u16 mask = route->mask;
        NavPoly* cp = &polys[current];
        Vec3 w;
        if (!IsPolyOpenFor(cp->GetNeighbor(side + 1), mask)) {
            // v[side + 1]: for side 2 this reads the word after v[] (m_16).
            Vec3* g = &cp->verts[cp->v[side + 1]];
            w.x = g->x - pos->x;
            w.y = g->y - pos->y;
            w.z = g->z - pos->z;
            if (Vec3_CrossSignXZ(&w, &left) > 0.0f)
                left = w;
            g = cp->GetVertex(side + 2);
            w.x = g->x - pos->x;
            w.y = g->y - pos->y;
            w.z = g->z - pos->z;
            if (Vec3_CrossSignXZ(&w, &left) > 0.0f)
                left = w;
        }
        if (!IsPolyOpenFor(cp->GetNeighbor(side - 1), mask)) {
            Vec3* g = cp->GetVertex(side - 1);
            w.x = g->x - pos->x;
            w.y = g->y - pos->y;
            w.z = g->z - pos->z;
            if (0.0f > Vec3_CrossSignXZ(&w, &right))
                right = w;
            g = cp->GetVertex(side);
            w.x = g->x - pos->x;
            w.y = g->y - pos->y;
            w.z = g->z - pos->z;
            if (0.0f > Vec3_CrossSignXZ(&w, &right))
                right = w;
        }
    } while (--tries > 0);
    return current;
}

// The polygon reached last when walking straight from `from` to `to`
// (through open polygons, at most 40 edges): 0 when the walk reaches the
// polygon holding `to` (stored in g_navMeshes.foundPoly), -1 when `from` is
// off the mesh or the steps run out, else the polygon before a closed edge.
// The step count is always 0 after the loop, so 0x000A2051-0x000A2058 (the
// success exit for a count that is not 0) cannot run.

// PON_TEST: conv=thiscall args=ptr,ptr,{0|-1|2|5},{0|1|2|3|5} ret=int seeds=512 use=fv dead=0x000A2051-0x000A2058
// PON_TEST: stub=0x000A0921:{0|2|3|-1|2|3} stub=0x000A03B0:{0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|1} stub=0x000A00F8:{0|1|2|0|1}
// PON_TEST: stub=0x000A071B:{1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|0}
PON_FUNC(0x000A1DDB) s32 SX3NavMesh::Walk(const Vec3* from, const Vec3* to, s32 fromHint, s32 toHint) {
    g_navMeshes.foundPoly = 0;
    s32 goalPoly = 0;
    if (fromHint == 0)
        fromHint = -1;
    if (toHint == 0)
        toHint = -1;
    s32 poly = FindPoly(*from, fromHint, 0);
    if (toHint > 1 && polys[toHint].Contains(to))
        goalPoly = toHint;
    if (poly < 0 || poly == 0)
        return -1;
    if ((goalPoly != 0 && poly == goalPoly) || polys[poly].Contains(to)) {
        g_navMeshes.foundPoly = poly;
        return 0;
    }
    Vec3 dir;
    dir.x = to->x - from->x;
    dir.y = to->y - from->y;
    dir.z = to->z - from->z;
    dir.Normalize_00023E46();
    Vec3 cur = *from;
    s32 left = 40;
    s32 next;
    do {
        s32 prev = poly;
        NavPoly* q = &polys[prev];
        s32 side = Nav_Side(to, &cur, &q->verts[q->v[0]], &q->verts[q->v[1]], &q->verts[q->v[2]]);
        next = q->m_18[side];
        if (!IsPolyOpenFor(next, 0))
            return prev;
        if (goalPoly != 0 && next == goalPoly) {
            g_navMeshes.foundPoly = next;
            return 0;
        }
        if (polys[next].Contains(to)) {
            g_navMeshes.foundPoly = next;
            return 0;
        }
        NavPoly* pq = &polys[prev];
        u16* ev = &pq->v[side];
        Vec3* va = &pq->verts[pq->v[(side + 1) % 3]];
        Vec3* vb = &pq->verts[*ev];
        Vec3 c = cur;
        Vec2 hit;
        Vec2_LineIntersection(&hit, vb->XZ(), va->XZ(), c.XZ(), to->XZ());
        cur.x = dir.x + hit.x;
        cur.y = dir.y + pq->verts[*ev].y;
        cur.z = dir.z + hit.y;
        poly = next;
    } while (--left > 0);
    if (left == 0)
        return -1;
    g_navMeshes.foundPoly = next;
    return 0;
}

// ---- the path former -------------------------------------------------------------------------
// "pf": a path former at 0x4F000100 for the mesh at 0x40000100 (polygons at 0x40800000).
// PON_FIXTURE pf: poke=0x4F000104:0x40000100 poke=0x40000104:0x40800000 poke=0x40000100:{4|6}

// Whether the step from polygon `from` to `to` is allowed: `to` must not be
// closed (0x1080) and its variation bits (plus those of a nav link from
// `from`) must be within the former's mask. Polygon 0 never steps.
// PON_TEST: conv=thiscall args={0|1|2|3},{1|2|3} ret=bool seeds=256 use=pf stub=0x00083459:{0x40200000|0}
// PON_TEST: poke=0x40800032:{0x20|0|0x18|0x1000} poke=0x4080003F:{2|3|0} poke=0x40800056:{0x0820|0x20|0x80}
// PON_TEST: poke=0x40800063:{3|1} poke=0x4080007A:{0x2008|0|0x0880|0x20} poke=0x40800087:{1|2} poke=0x4F000108:{0x18|0x2000000|0xEA180000}
// PON_TEST: poke=0x40200070:{0|0x2000|0x8}
PON_FUNC(0x000A2074) bool NavPathFormer::CanStep(s32 from, s32 to) {
    if (from == 0)
        return false;
    NavPoly* polys = mesh->polys;
    u32 want = polys[to].flags & 0xEA18;
    if ((((u8*)&polys[from].flags)[0] >> 5 & 1) != 0 && mesh->polys[from].m_18[3] == to) {
        NavTrigger* link = mesh->GetLink(from);
        if (link == NULL)
            return true;
        want = (u16)(want | (u16)link->variation);
    }
    if ((u16)(mask & want) != (u16)want)
        return false;
    if ((mesh->polys[to].flags & 0x1080) != 0)
        return false;
    return true;
}

// PON_TEST: conv=thiscall args={1|2|3},{1|2|3} ret=double use=pf
PON_FUNC(0x000A2119) x87 NavPathFormer::DistSq(s32 a, s32 b) {
    NavPoly* polys = mesh->polys;
    return Vec3_DistanceSq_00017DC0(&polys[a].center, &polys[b].center);
}

// The distance between two polygon centres, cached in dist[a][b].
// PON_TEST: conv=thiscall args={1|2|3},{1|2|3} ret=float seeds=128 use=pf
// PON_TEST: poke=0x4F01050C:{0|0x41200000|0x80000000|0x7FC00000} poke=0x4F010510:{0|0x3F800000}
// PON_TEST: poke=0x4F010910:{0|0x40000000} stub=0x00017DC0:f{0|2.25|100|1e9}
PON_FUNC(0x000A213F) f32 NavPathFormer::Dist(s32 a, s32 b) {
    f32* d = &dist[a][b];
    if (*d == 0.0f) {
        NavPoly* polys = mesh->polys;
        *d = (f32)sqrt(Vec3_DistanceSq_00017DC0(&polys[a].center, &polys[b].center));
    } else {
        g_navDistCacheHits_00300828++;
    }
    return *d;
}

// PON_TEST: conv=thiscall args={1|2|3},{1|2|3} ret=double use=pf stub=0x000A213F:f{0|1.5|100.1|3e38}
// PON_TEST: poke=0x4F051B10:{0x3F800000|0x3FC00000|0x7F7FFFFF|0x3F8CCCCD}
PON_FUNC(0x000A219C) x87 NavPathFormer::Cost(s32 a, s32 b) {
    return (x87)Dist(a, b) * factor;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A21B6) void NavPathFormer::ClearMarks() {
    memset(open, 0, sizeof(open));
    memset(closed, 0, sizeof(closed));
}

// The cost of stepping from `from` to `to`: the distance times the factor of
// the destination's attribute, times the nav link's cost percentage.
// PON_TEST: conv=thiscall args={1|2|3},{1|2|3} ret=float seeds=128 use=pf stub=0x000A213F:f{0|1.5|100.1|3e38}
// PON_TEST: poke=0x40800030:{0|5|0x12} poke=0x40800054:{0|3|1} poke=0x40800078:{2|0x10}
// PON_TEST: poke=0x4080003F:{2|3|0} poke=0x40800063:{3|1} poke=0x40800087:{1|2}
// PON_TEST: stub=0x00083459:{0x40200000} poke=0x40200074:{0|100|0xFFF6|50}
PON_FUNC(0x000A21E3) f32 NavPathFormer::StepCost(s32 from, s32 to) {
    f32 factor = g_navFactors_003007D8[mesh->polys[to].attr];
    f32 cost = (f32)((x87)Dist(from, to) * factor);
    if (mesh->polys[from].m_18[3] == to)
        cost = (f32)mesh->GetLink(from)->cost * 0.01f * cost;
    return cost;
}

// The open polygon with the lowest cost (the last one of equal costs
// scanning down), -1 if none.
// PON_TEST: conv=thiscall ret=int seeds=128 use=pf
// PON_TEST: poke=0x4F05190D:{0|1|0x01000101} poke=0x4F05191C:{0x41200000|0x40000000|0x7FC00000}
// PON_TEST: poke=0x4F051934:{0x40000000|0x41200000} poke=0x4F05194C:{0x41200000|0x40000000}
PON_FUNC(0x000A2254) s32 NavPathFormer::BestOpen() {
    f32 best = 2.73e37f;
    s32 result = -1;
    for (s32 n = mesh->numPolys - 1; n >= 1; n--) {
        if (open[n] != 0 && best > nodes[n].cost) {
            best = nodes[n].cost;
            result = n;
        }
    }
    return result;
}

// PON_TEST: conv=thiscall args={-1|0|1|2|5} ret=int use=pf poke=0x4F051C14:{0|0x01000000|0x00010000|0x01}
PON_FUNC(0x000A2295) s32 NavPathFormer::NextInB(s32 after) {
    s32 count = mesh->numPolys;
    for (s32 i = after + 1; i < count; i++)
        if (setB[i] != 0)
            return i;
    return -1;
}

// PON_TEST: conv=thiscall args={-1|0|1|2|5} ret=int use=pf poke=0x4F051D14:{0|0x01000000|0x00010000|0x01}
PON_FUNC(0x000A22B5) s32 NavPathFormer::NextInC(s32 after) {
    s32 count = mesh->numPolys;
    for (s32 i = after + 1; i < count; i++)
        if (setC[i] != 0)
            return i;
    return -1;
}

// edge[a][b] for every pair of neighbours (the edge of a leading to b).
// PON_TEST: conv=thiscall ret=void seeds=64 use=pf poke=0x4080003C:{0x00030002|0x020001} poke=0x40800060:{0x0301|0x010003}
// PON_TEST: poke=0x40800084:{0x0102|0x02} stub=0x0009FD69:{0|1|2|6}
PON_FUNC(0x000A22D5) void NavPathFormer::BuildEdges() {
    for (s32 i = 1; i < mesh->numPolys; i++) {
        for (s32 e = 0; e < 3; e++) {
            u8* n = &mesh->polys[i].m_18[e];
            if (*n == 0)
                continue;
            edge[i][*n] = (u8)e;
            s32 other = *n;
            edge[other][i] = (u8)mesh->polys[other].EdgeOf(i);
        }
    }
}

// PON_TEST: conv=thiscall ret=int use=pf poke=0x4F051D14:{0|0x01010100|0x00010100|0x0101} poke=0x4F051D18:{0x0101|0}
PON_FUNC(0x000A235E) s32 NavPathFormer::FirstNotInC() {
    s32 count = mesh->numPolys;
    for (s32 i = 1; i < count; i++)
        if (setC[i] == 0)
            return i;
    return -1;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A237D) void NavPathFormer::SwapAB() {
    memcpy(setD, setA, sizeof(setA));
    memcpy(setA, setB, sizeof(setA));
    memcpy(setB, setD, sizeof(setA));
}

// ---- the manager: blocking, portals, drawing -------------------------------------------------
// "mgr": the manager at 0x4F000100 with meshes 0 and 1 (polygons at 0x40800000).
// PON_FIXTURE mgr: poke=0x4F000100:{0x40000100|0} poke=0x4F000104:0x40000100 poke=0x40000104:0x40800000

// Variation kinds 1-3 are the blocked bits 0x2000, 0x4000, 0x8000.
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2|3|4} ret=void use=mgr
PON_FUNC(0x000A23BA) void SX3NavMeshManager::BlockMesh(s32 mesh, s32 kind) {
    u16 bits;
    if (kind == 1)
        bits = 0x2000;
    else if (kind == 2)
        bits = 0x4000;
    else if (kind == 3)
        bits = 0x8000;
    else
        return;
    if (meshes[mesh] != NULL)
        meshes[mesh]->Block(bits);
}

// PON_TEST: conv=thiscall args={0|1|2},{0|1|2|3|4} ret=void use=mgr
PON_FUNC(0x000A23F6) void SX3NavMeshManager::UnblockMesh(s32 mesh, s32 kind) {
    u16 bits;
    if (kind == 1)
        bits = 0x2000;
    else if (kind == 2)
        bits = 0x4000;
    else if (kind == 3)
        bits = 0x8000;
    else
        return;
    if (meshes[mesh] != NULL)
        meshes[mesh]->Unblock(bits);
}

// "portals": up to three portals between meshes 0 and 1 (polygons 1-3).
// PON_FIXTURE portals: use=mgr poke=0x4F0033C4:{0|1|2|3} poke=0x4F002EC0:{0x00010100|0x00020001|0x01000101}
// PON_FIXTURE portals: poke=0x4F002EC4:{0x00030102|0x00010002|0x02010001} poke=0x4F002EC8:{0x01010003|0x00000100}
// PON_FIXTURE portals: poke=0x40800044:0x40900000 poke=0x40800068:0x40900000 poke=0x4080008C:0x40900000
// PON_FIXTURE portals: poke=0x40800034:{0x00010000|0x00020001} poke=0x40800038:{2|3} poke=0x40800058:{0x00030002|0x00010000}
// PON_FIXTURE portals: poke=0x4080005C:{1|3} poke=0x4080007C:{0x00020000|0x00030001} poke=0x40800080:{3|0}
// PON_FIXTURE portals: poke=0x40800032:{0x20|0|0x60} poke=0x40800056:{0|0x20} poke=0x4080007A:{0x20|0x40}
// PON_FIXTURE portals: deref=0x00023ECD:1:12 deref=0x00023ECD:2:12

// The portal triangles 16 up and lines between linked portals (once).
// PON_TEST: conv=thiscall args=int ret=void seeds=128 use=portals
PON_FUNC(0x000A2432) void SX3NavMeshManager::DrawPortals(s32 color) {
    NavPortal* p = portals;
    for (s32 i = 0; i < numPortals; i++, p++) {
        NavPoly* q = &meshes[p->mesh]->polys[p->poly];
        Vec3 a = q->verts[q->v[0]];
        Vec3 b = q->verts[q->v[1]];
        Vec3 c = q->verts[q->v[2]];
        a.y = a.y + 16.0f;
        b.y = b.y + 16.0f;
        c.y = c.y + 16.0f;
        NavMesh_DebugDraw_00023ECD(color, &a, &b, &c, 5.0f);
        if (p->mesh <= p->otherMesh) {
            a = q->center;
            NavPoly* other = &meshes[p->otherMesh]->polys[p->otherPoly];
            b = other->center;
            NavMesh_DebugDraw_00023ECD(color, &a, &b, NULL, 5.0f);
        }
    }
}

// Every mesh's nav links and (unless noPortals) the portals that are links.
// PON_TEST: conv=thiscall args=int,{0|1|0x100} ret=void seeds=128 use=portals
PON_FUNC(0x000A25E0) void SX3NavMeshManager::DrawLinks(s32 color, bool noPortals) {
    for (s32 i = 0; i < 0x30; i++)
        if (meshes[i] != NULL)
            meshes[i]->DrawLinks(color);
    if (noPortals)
        return;
    NavPortal* p = portals;
    for (s32 i = 0; i < numPortals; i++, p++) {
        NavPoly* q = &meshes[p->mesh]->polys[p->poly];
        if ((((u8*)&q->flags)[0] >> 5 & 1) == 0)
            continue;
        Vec3 a = q->verts[q->v[0]];
        Vec3 b = q->verts[q->v[1]];
        Vec3 c = q->verts[q->v[2]];
        a.y = a.y + 16.0f;
        b.y = b.y + 16.0f;
        c.y = c.y + 16.0f;
        NavMesh_DebugDraw_00023ECD(color, &a, &b, &c, 5.0f);
        if (p->mesh <= p->otherMesh) {
            a = q->center;
            NavPoly* other = &meshes[p->otherMesh]->polys[p->otherPoly];
            b = other->center;
            NavMesh_DebugDraw_00023ECD(color, &a, &b, NULL, 5.0f);
            a.y = a.y + 16.0f;
            b.y = b.y + 16.0f;
        }
    }
}

// Adds a nav link trigger; returns its slot (the last slot when full).
// PON_TEST: conv=thiscall args=ptr,int,int ret=int poke=0x4F0033C8:{0|1|0xBE|0xBF|0xC0|0x50}
PON_FUNC(0x000A27BD) s32 SX3NavMeshManager::AddLink(NavTrigger* trigger, s32 mesh, s32 poly) {
    s32 count = numLinks;
    if (count + 1 >= 0xC0)
        return count - 1;
    links[count] = trigger;
    numLinks++;
    return numLinks - 1;
}

// Portals a and b point at each other.
// PON_TEST: conv=thiscall args={0|1|2|0x7F},{0|1|3} ret=void seeds=32
PON_FUNC(0x000A27EE) void SX3NavMeshManager::LinkPortals(s32 a, s32 b) {
    NavPortal* pa = &portals[a];
    NavPortal* pb = &portals[b];
    u8 aMesh = pa->mesh;
    u8 bMesh = pb->mesh;
    pb->otherMesh = aMesh;
    pb->otherPoly = pa->poly;
    pa->otherMesh = bMesh;
    pa->otherPoly = pb->poly;
}

// PON_TEST: conv=thiscall args={0x4F002EC0|0x4F002EC4|0x4F002EC8|0x4F002EC5|0} ret=int poke=0x4F0033C4:{0|1|2|3|-1}
PON_FUNC(0x000A2835) s32 SX3NavMeshManager::PortalIndex(NavPortal* portal) {
    for (s32 i = 0; i < numPortals; i++)
        if (&portals[i] == portal)
            return i;
    return 0;
}

// The portal from `mesh` to `otherMesh` nearest to pos (closed nav links
// excluded), -1 if none.
// PON_TEST: conv=thiscall args={0|1},{0|1|2},ptr ret=int seeds=128 use=portals stub=0x00083459:{0x40200000}
// PON_TEST: poke=0x40200030:{0|0x200|0x2000000} stub=0x00017DC0:f{0|1e5|1e38|nan|50.5|3e37}
PON_FUNC(0x000A285A) s32 SX3NavMeshManager::NearestPortal(s32 mesh, s32 otherMesh, const Vec3* pos) {
    s32 best = -1;
    f32 bestDist = 2.73e37f;
    if (numPortals <= 0)
        return -1;
    NavPortal* p = portals;
    for (s32 i = 0; i < numPortals; i++, p++) {
        if (p->mesh != mesh || p->otherMesh != otherMesh)
            continue;
        SX3NavMesh* m = meshes[mesh];
        NavPoly* q = &m->polys[p->poly];
        if ((((u8*)&q->flags)[0] >> 5 & 1) != 0 && (((u8*)&m->GetLink(p->poly)->flags)[1] & 2) != 0)
            continue;
        x87 d = Vec3_DistanceSq_00017DC0(pos, &q->center);
        f32 df = (f32)d;
        if (bestDist > d) {
            bestDist = df;
            best = i;
        }
    }
    if (best == -1)
        return -1;
    return best;
}

// PON_TEST: conv=thiscall args={0|1|2},{0|1|2} ret=bool use=portals
PON_FUNC(0x000A2911) bool SX3NavMeshManager::HasPortal(s32 mesh, s32 otherMesh) {
    for (s32 i = numPortals - 1; i >= 0; i--)
        if (portals[i].mesh == mesh && portals[i].otherMesh == otherMesh)
            return true;
    return false;
}

// ---- finding the mesh of a point -------------------------------------------------------------

// The mesh (and in foundPoly the polygon) holding pos: the meshes of zone
// `zone` (or of every zone, -1) first - two of them are searched together,
// a single one only when anyZone is set - then (anyZone) the other zones'
// meshes, then the nearest open edge or polygon circle of the meshes seen.
// Warns (unless `quiet` or the tutorial level runs) when pos is off every
// mesh. Without zone meshes, unless anyZone, it returns NULL when the level
// has no skydome section (gamepointers +0x6B0 low word 0xFFFF).
// PON_FIXTURE fm: poke=0x4F0033C0:{0|1|2|3} poke=0x4F000100:{0x40000100|0|0x40100100}
// PON_FIXTURE fm: poke=0x4F000104:{0x40100100|0x40000100|0} poke=0x4F000108:{0|0x40100100|0x40000100}
// PON_FIXTURE fm: poke=0x40000174:{3|-1|5} poke=0x40100174:{3|5|-1} poke=0x40000100:{1|3|4} poke=0x40100100:{2|4}
// PON_FIXTURE fm: poke=0x40000104:0x40800000 poke=0x40100104:0x40800000 poke=0x40800044:0x40900000
// PON_FIXTURE fm: poke=0x40800068:0x40900000 poke=0x4080008C:0x40900000
// PON_FIXTURE fm: poke=0x40800032:{0|4|0x0400} poke=0x40800056:{4|0} poke=0x4080007A:{0|4}
// PON_FIXTURE fm: poke=0x40800034:{0x00010000|0x00020001} poke=0x40800038:{2|3} poke=0x40800058:{0x00030002|0x00010000}
// PON_FIXTURE fm: poke=0x4080005C:{1|3} poke=0x4080007C:{0x00020000|0x00030001} poke=0x40800080:{3|0}
// PON_FIXTURE fm: poke=0x4080003C:{0|0x01000000|0x00010100} poke=0x40800060:{0|0x01000000|0x00000300}
// PON_FIXTURE fm: poke=0x40800084:{0x03000000|0|0x01010101} poke=0x40800040:{0|0x50000|0x10000}
// PON_FIXTURE fm: poke=0x002EEC54:0x40400000 poke=0x40400120:{14|14|3} poke=0x40400124:{1|0}
// PON_FIXTURE fm: poke=0x404006B0:{0xFFFF|0x1FFFF|5}
// PON_TEST: conv=thiscall args={3|5|-1},ptr,ptr,ptr,{0|1|0x100},{0|1|0x100} ret=ptr seeds=512 use=fm
// PON_TEST: poke=0x40000100:{0|0x41200000|0xC2C80000} poke=0x40000104:{0|0x41A00000|0xC1200000|0x7FC00000}
// PON_TEST: poke=0x40000108:{0x41A00000|0xC2C80000}
// PON_TEST: stub=0x000A03B0:{0|0|0|0|0|0|0|0|0|1} stub=0x00113376:f{0|1e5|1e9|nan|50|8200|1e38|12000|480}
// PON_TEST: stub=0x00017DC0:f{0|1e5|1e38|nan|50.5|3e37}
PON_FUNC(0x000A29C1) SX3NavMesh* SX3NavMeshManager::FindMesh(s32 zone, Vec3 pos, bool anyZone, bool quiet) {
    foundPoly = 0;
    s32 count = 0;
    SX3NavMesh* result = NULL;
    u8 none = 1;
    if (numMeshes == 0)
        return NULL;
    s32 seen[0x30];
    for (s32 i = 0; i < 0x30; i++) {
        SX3NavMesh* m = meshes[i];
        if (m == NULL || (m->zone != zone && m->zone != -1)) {
            seen[i] = 0;
            continue;
        }
        count++;
        seen[i] = 1;
        none = 0;
        if (result == NULL) {
            result = m;
            continue;
        }
        for (s32 p = 1; p < result->numPolys; p++) {
            if (result->polys[p].Contains(&pos)) {
                foundPoly = p;
                return result;
            }
        }
        for (s32 p = 1; p < m->numPolys; p++) {
            if (m->polys[p].Contains(&pos)) {
                foundPoly = p;
                return m;
            }
        }
        result = NULL;
    }
    if (count == 0 && !anyZone && (*(u32*)g_gamePointers->m_6B0 & 0xFFFF) == 0xFFFF) {
        RimTrace("WARNING!!! No Nav Mesh found for this section and no skydome section mesh exists\n");
        return NULL;
    }
    if (result != NULL) {
        if (count == 1 && !anyZone)
            return result;
        for (s32 p = 1; p < result->numPolys; p++) {
            if (result->polys[p].Contains(&pos)) {
                foundPoly = p;
                return result;
            }
        }
    }
    if (anyZone) {
        for (s32 i = 0; i < 0x30; i++) {
            SX3NavMesh* m = meshes[i];
            if (m == NULL || m->zone == zone || m->zone == -1)
                continue;
            for (s32 p = m->numPolys - 1; p >= 1; p--) {
                if (m->polys[p].Contains(&pos)) {
                    foundPoly = p;
                    return m;
                }
            }
            seen[i] = 1;
        }
    }
    f32 best = 2.73e37f;
    s32 bestPoly = 0;
    u8 far = 1;
    SX3NavMesh** mp = meshes;
    for (s32 left = 0x30; left != 0; left--, mp++) {
        SX3NavMesh* m = *mp;
        if (seen[mp - meshes] == 0)
            continue;
        for (s32 p = m->numPolys - 1; p >= 1; p--) {
            NavPoly* q = &m->polys[p];
            if ((((u8*)&q->flags)[0] >> 2 & 1) != 0) {
                u16 lowest = NAV_LOWER(q, NAV_LOWER(q, q->v[0], q->v[1]), q->v[2]);
                if (q->verts[lowest].y > pos.y + 20.0f)
                    continue;
            }
            f32 d = (f32)Vec3_DistanceSqXZ(&pos, &q->center);
            f32 r = (f32)(s32)(m->polys[p].m_1E << 3) * 2.7f;
            if (d > r * r) {
                if (far && best > d) {
                    best = d;
                    result = *mp;
                    bestPoly = p;
                }
                continue;
            }
            s32 e2 = 1;
            for (s32 e = 0; e < 3; e++, e2++) {
                if (m->polys[p].m_18[e] != 0)
                    continue;
                if (e2 == 3)
                    e2 = 0;
                NavPoly* r2 = &m->polys[p];
                Vec3 closest;
                Vec3_ClosestOnSegment(&closest, &pos, &r2->verts[r2->v[e]], &r2->verts[r2->v[e2]]);
                x87 dd = Vec3_DistanceSq_00017DC0(&pos, &closest);
                f32 ddf = (f32)dd;
                if (best > dd) {
                    best = ddf;
                    result = *mp;
                    bestPoly = p;
                    far = 0;
                }
            }
        }
    }
    foundPoly = bestPoly;
    if (far && !quiet && !Level_IsTutorial_0002BC39()) {
        if (none == 0 || anyZone) {
            RimTrace("Warning! Likely Error. Point too far off any mesh ( %i, %i, %i )\n", (s32)pos.x, (s32)pos.y,
                     -(s32)pos.z);
        } else {
            RimTrace("No Navmesh found in section %i. Point ( %i, %i, %i )\n", zone, (s32)pos.x, (s32)pos.y,
                     (s32)(0.0f - pos.z));
        }
        AI_ReportCurrent_0009D13E(-1);
        RimTrace("NavMesh Assert!(Outputting warning, not stopping:\n >>>   %s", 0);
    }
    return result;
}

// ---- path tables, links, polygon forming -----------------------------------------------------

// A size x size grid of 4-bit cells ("AI_PathTable" data).
// PON_TEST: conv=thiscall args={0|1|2|7|0x100} ret=ptr stub=0x00046D5B:{0x40500000|0}
PON_FUNC(0x000A2945) NavTable::NavTable(u32 size) {
    this->size = size;
    data = (u8*)operator new((size * size + 1) >> 1, SX3NAVMESH_FILE, 0x12A3);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40500000}
PON_FUNC(0x000A2972) NavTable::~NavTable() {
    if (data != NULL)
        operator delete(data);
}

// The other end of a two-way trigger link: `link` when coming over
// `backLink`, `backLink` when coming over `link`, else NULL.
// PON_TEST: args=0x40100100,{0|0x40200000|0x40300000|0x40400000} ret=ptr
// PON_TEST: poke=0x40100168:{0|0x40200000|0x40300000} poke=0x4010016C:{0|0x40300000|0x40200000}
PON_FUNC(0x000A2980) NavTrigger* NavTrigger_Other(NavTrigger* trigger, NavTrigger* from) {
    NavTrigger* back = trigger->backLink;
    if (back == from)
        return trigger->link;
    return trigger->link == from ? back : NULL;
}

// The edge between two corners: (0, 1) -> 0, (1, 2) -> 1, (0, 2) -> 2.
// PON_TEST: args={0|1|2|3|-1},{0|1|2|3|-1} ret=int
PON_FUNC(0x000A299D) s32 Nav_EdgeBetween(s32 a, s32 b) {
    if (a == 0) {
        if (b == 2)
            return 2;
    } else if (a == 2) {
        if (b == 0)
            return 2;
    }
    return a < b ? a : b;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,{-1|3|5} ret=ptr
PON_FUNC(0x000A2EB7) SX3NavMesh* SX3NavMeshManager::FindMeshAnyZone(Vec3 pos, s32 zone) {
    return FindMesh(zone, pos, true, false);
}

// Sets up polygon `index` from three vertex indices (warning on duplicates).
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2},{0|1|2|3},{1|2|3} ret=ptr seeds=128 use=mesh
// PON_TEST: execute=0x000A0270 poke=0x002D0D6C:{0|1}
PON_FUNC(0x000A2EEC) NavPoly* SX3NavMesh::FormPoly(s32 index, u32 v0, u32 v1, u32 v2) {
    if (index == 0)
        g_navPolyZeroFormed_002D0D6C = 1;
    NavPoly* q = &polys[index];
    q->v[0] = (u16)v0;
    q->v[1] = (u16)v1;
    q->v[2] = (u16)v2;
    q->verts = verts;
    q->ComputeCenter();
    q->ComputeRadius();
    q->flags = 0;
    if (v0 == v1 || v0 == v2 || v1 == v2)
        WarnPoly("NavMesh::FormPoly! Vertex duplication, check:", index, false);
    return q;
}

// Finds the neighbours: every pair of polygons sharing two corners is
// connected over the edges between them; the mesh is then ready (m_80).
// PON_TEST: conv=thiscall ret=void seeds=128 use=mesh poke=0x4F000100:{1|2|3|4|5}
// PON_TEST: poke=0x40800034:{0x00010000|0x00020001|0x00010001} poke=0x40800038:{2|0x10002|3}
// PON_TEST: poke=0x40800058:{0x00020001|0x00010000|0x00030002} poke=0x4080005C:{3|0x10002|0}
// PON_TEST: poke=0x4080007C:{0x00030002|0x00000002|0x00010003} poke=0x40800080:{0|1|2}
// PON_TEST: poke=0x408000A0:{0x00030000|0x00020001} poke=0x408000A4:{1|2}
// PON_TEST: execute=0x000A299D
PON_FUNC(0x000A2F69) void SX3NavMesh::ConnectPolys() {
    s32 edgeA = -1;
    m_80 = 1;
    for (s32 i = 1; i < numPolys; i++) {
        s32 shared = 0;
        for (s32 j = i + 1; j < numPolys; j++) {
            for (s32 a = 0; a < 2; a++) {
                u16 va = polys[i].v[a];
                NavPoly* pj = &polys[j];
                if (va == pj->v[0])
                    edgeA = 0;
                else if (va == pj->v[1])
                    edgeA = 1;
                else if (va == pj->v[2])
                    edgeA = 2;
                else if (edgeA == -1)
                    continue;
                s32 b = a + 1;
                s32 edgeB;
                for (; b < 3; b++) {
                    u16 vb = polys[i].v[b];
                    if (vb == pj->v[0]) {
                        edgeB = 0;
                        break;
                    }
                    if (vb == pj->v[1]) {
                        edgeB = 1;
                        break;
                    }
                    if (vb == pj->v[2]) {
                        edgeB = 2;
                        break;
                    }
                }
                if (b >= 3) {
                    edgeA = -1;
                    break;
                }
                Connect(i, Nav_EdgeBetween(a, b), j, Nav_EdgeBetween(edgeA, edgeB), false);
                edgeA = -1;
                if (++shared > 2)
                    break;
            }
        }
    }
}

// Flags (0x400) and reports pairs of neighbours whose centres lie across
// another edge than the shared one (obtuse triangles).
// PON_TEST: conv=thiscall ret=void seeds=128 use=mesh poke=0x4F000100:{1|2|3|4}
// PON_TEST: poke=0x4080003C:{0x00030002|0x020001|0} poke=0x40800060:{0x0301|0x010003} poke=0x40800084:{0x0102|0x02}
// PON_TEST: stub=0x000A00F8:{0|1|2|0|1|2|0}
PON_FUNC(0x000A30BE) void SX3NavMesh::CheckObtuse() {
    s32 pairs = 0;
    for (s32 i = 1; i < numPolys; i++) {
        NavPoly* q = &polys[i];
        for (s32 e = 0; e < 3; e++) {
            s32 n = q->m_18[e];
            if (n == 0)
                continue;
            if (Nav_Side(&polys[n].center, &q->center, &q->verts[q->v[0]], &q->verts[q->v[1]], &q->verts[q->v[2]]) ==
                e)
                continue;
            if (i >= n)
                continue;
            ((u8*)&q->flags)[1] |= 4;
            pairs++;
            ((u8*)&polys[n].flags)[1] |= 4;
            RimTrace("\nObtuse triangle pair found at:\n");
            PrintPoly(i);
            PrintPoly(n);
        }
    }
    if (pairs > 0)
        RimTrace("---**** %i pairs of obtuse triangles found.\n\n ***---", pairs);
}

// ---- building the path tables ----------------------------------------------------------------

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A31AE) void NavPathFormer::Init() {
    memset(dist, 0, sizeof(dist));
    memset(setA, 0, sizeof(setA));
    memset(setB, 0, sizeof(setB));
    memset(setC, 0, sizeof(setC));
    memset(edge, 7, sizeof(edge));
    mesh = NULL;
    variation = 0;
    solved = 0;
    ClearMarks();
    factor = 0.96f;
}

// A* from polygon `start` to `goal` over the steps CanStep allows (g: the
// step costs, h: Cost to the goal). On success the path is recorded in the
// nodes' `next` links and the edge table gets the first edge for every pair
// of polygons along it (both ways when every step can be walked back).
// Original bug (unreachable from Solve, which never searches for a neighbour):
// when the goal is a neighbour of `start`, the walk back over the parents
// runs past `start` through node 0 and never ends. The tests use a chain of
// polygons 1-2-3-4-5 (2 also next to 4, 3 linked to 5) with the goal two
// steps away or more.
// PON_FIXTURE astar: use=pf poke=0x40000100:6 poke=0x4080003C:{0x00000002|0x00000200}
// PON_FIXTURE astar: poke=0x40800060:{0x00040301|0x00030001} poke=0x40800084:{0x05000402|0x00040002}
// PON_FIXTURE astar: poke=0x408000A8:{0x00020503|0x00050003} poke=0x408000CC:{0x00000004|0x00000400}
// PON_FIXTURE astar: poke=0x4080007A:{0|0x20} poke=0x4F051D15:{0|0x01000100|0x00010001} poke=0x4F051D19:{0|1}
// PON_TEST: conv=thiscall args={1|2},5 ret=bool seeds=256 use=astar execute=0x000A2254,0x000A21B6
// PON_TEST: stub=0x000A2074:{1|1|1|0} stub=0x000A21E3:f{1|2.5|10|0.1} stub=0x000A219C:f{0|1.5|100.1|3e38|7.25|nan}
// PON_TEST: stub=0x0009FD69:{0|1|2|6|0|1}
PON_FUNC(0x000A322C) bool NavPathFormer::FindPath(s32 start, s32 goal) {
    ClearMarks();
    NavPathNode* sn = &nodes[start];
    sn->g = 0.0f;
    x87 h = Cost(start, goal);
    sn->h = (f32)h;
    sn->parent = 0;
    sn->cost = (f32)(h + sn->g);
    open[start] = (setC[start] != 0) + 1;
    for (;;) {
        s32 cur = BestOpen();
        if (cur == -1)
            return false;
        s32 bestNext = -1;
        f32 bestCost = 2.73e37f;
        for (s32 e = (((u8*)&mesh->polys[cur].flags)[0] & 0x20) != 0 ? 3 : 2; e >= 0; e--) {
            s32 n = mesh->polys[cur].m_18[e];
            if (n == 0)
                continue;
            NavPathNode* cn = &nodes[cur];
            if (n == cn->parent)
                continue;
            if (!CanStep(cur, n))
                continue;
            if (n == goal) {
                nodes[cur].next = goal;
                nodes[goal].parent = cur;
                s32 p = nodes[cur].parent;
                bool twoWay = true;
                s32 child = cur;
                if (mesh->polys[goal].EdgeOf(cur) == 6)
                    twoWay = false;
                do {
                    if (mesh->polys[child].EdgeOf(p) == 6)
                        twoWay = false;
                    nodes[p].next = child;
                    s32 q = p;
                    p = nodes[q].parent;
                    child = q;
                } while (child != start);
                s32* np = &nodes[start].next;
                u8* cell = &edge[start][goal];
                *cell = (u8)mesh->polys[start].EdgeOf(*np);
                if (twoWay)
                    edge[goal][start] = (u8)mesh->polys[goal].EdgeOf(cur);
                if (edge[goal][start] == 6 || *cell == 6) {
                    RimTrace("\n\n***************\n");
                    mesh->PrintPoly(start);
                }
                if (*np == goal)
                    return true;
                s32 s = start;
                do {
                    if (s != goal) {
                        s32 t = goal;
                        do {
                            edge[s][t] = (u8)mesh->polys[s].EdgeOf(*np);
                            if (twoWay)
                                edge[t][s] = (u8)mesh->polys[t].EdgeOf(nodes[t].parent);
                            t = nodes[t].parent;
                        } while (setC[t] == 0 && s != t);
                    }
                    s = *np;
                    np = &nodes[s].next;
                } while (*np != goal);
                return true;
            }
            f32 g = (f32)((x87)StepCost(cur, n) + cn->g);
            x87 hn = Cost(n, goal);
            f32 hf = (f32)hn;
            f32 total = (f32)(hn + g);
            if ((open[n] == 0 && closed[n] == 0) || !(total >= nodes[n].cost)) {
                open[n] = (setC[n] != 0) + 1;
                closed[n] = 0;
                NavPathNode* nn = &nodes[n];
                nn->g = g;
                nn->h = hf;
                nn->cost = total;
                nn->parent = cur;
                if (bestCost > total) {
                    bestCost = total;
                    bestNext = n;
                }
            }
        }
        nodes[cur].next = bestNext;
        open[cur] = 0;
        closed[cur] = 1;
    }
}

// Debug hooks of the table builder (.data): a polygon pair to watch and a
// switch that disables the shortcut through solved polygons.
extern s32 g_navWatchA_002D0D78;
extern s32 g_navWatchB_002D0D74;
extern u8 g_navNoShortcut_002D0D71;
extern s32 g_navSolveCalls_00303BA4;
extern s32 g_navSearches_00303BA0;
PON_REF(0x002D0D78, &g_navWatchA_002D0D78);
PON_REF(0x002D0D74, &g_navWatchB_002D0D74);
PON_REF(0x002D0D71, &g_navNoShortcut_002D0D71);
PON_REF(0x00303BA4, &g_navSolveCalls_00303BA4);
PON_REF(0x00303BA0, &g_navSearches_00303BA0);

// The edge to take from `from` towards `to` (unless known): straight to a
// neighbour, through a solved neighbour nearest to `to`, or by A*; 6 if none.
// PON_FIXTURE solve: use=pf poke=0x4F00010C:{0x07070707|0x06000107|0x07020707} poke=0x4F00020C:{0x07070707|0x00070707}
// PON_FIXTURE solve: poke=0x4F00030C:{0x07070707|0x02000107} poke=0x4F00040C:{0x01070707|0x07070707}
// PON_FIXTURE solve: poke=0x4080003C:{0x00000302|0x00030002|0x00000400} poke=0x40800060:{0x00000401|0x00040001}
// PON_FIXTURE solve: poke=0x40800032:{0|0x20} poke=0x4F051D16:{0|0x0100|0x01} poke=0x002D0D71:{0|0|1}
// PON_FIXTURE solve: poke=0x002D0D78:{0x35|1|2} poke=0x002D0D74:{7|2|3}
// PON_TEST: conv=thiscall args={1|2|3|7|0x36},{1|2|3|4|7|0x36} ret=void seeds=256 use=solve
// PON_TEST: stub=0x000A2074:{1|1|0} stub=0x000A2119:f{0|1.5|100.1|2.73e37|7.25} stub=0x000A322C:{0|1}
PON_FUNC(0x000A35A4) void NavPathFormer::Solve(s32 from, s32 to) {
    g_navSolveCalls_00303BA4++;
    s32 watchA = g_navWatchA_002D0D78;
    s32 watchB = g_navWatchB_002D0D74;
    if ((from == watchA && to == watchB) || (from == watchB && to == watchA))
        g_navPolyZeroFormed_002D0D6C = 0x669;
    if ((from == 0x36 && to == 7) || (from == 7 && to == 0x36))
        g_navPolyZeroFormed_002D0D6C = 0x666;
    u8* cell = &edge[from][to];
    if (*cell != 7) {
        if (edge[to][from] != 7)
            return;
        g_navPolyZeroFormed_002D0D6C = 0x5B3E9;
    }
    s32 bestN = -1;
    s32 bestE = 0;
    f32 best = 2.73e37f;
    s32 e = (((u8*)&mesh->polys[from].flags)[0] & 0x20) != 0 ? 3 : 2;
    if (e < 0) {
        *cell = 6;
        return;
    }
    u8* np = &mesh->polys[from].m_18[e];
    do {
        if (CanStep(from, *np)) {
            x87 d = DistSq(*np, to);
            f32 df = (f32)d;
            if (best > d) {
                bestN = *np;
                best = df;
                bestE = e;
            }
        }
        e--;
        np--;
    } while (e >= 0);
    if (best == 2.73e37f) {
        *cell = 6;
        return;
    }
    if (to == bestN) {
        *cell = (u8)bestE;
        edge[to][from] = (u8)mesh->polys[to].EdgeOf(from);
        return;
    }
    if (setC[bestN] != 0 && g_navNoShortcut_002D0D71 == 0) {
        *cell = (u8)bestE;
        edge[to][from] = edge[to][bestN];
        return;
    }
    g_navSearches_00303BA0++;
    if (!FindPath(from, to)) {
        *cell = 6;
        edge[to][from] = 6;
    }
}

// Blocks or unblocks variation kind `kind` on the mesh built from `source`.
// PON_TEST: args={0x40100100|0x40200100|0},{1|2|3},{0|1|0x100} ret=bool poke=0x00300830:{0|0x40000100}
// PON_TEST: poke=0x00300834:{0x40000100|0} poke=0x00300838:{0|0x40300100} poke=0x40000188:{0x40100100|0x40200100}
// PON_TEST: poke=0x40300188:{0x40200100|0}
PON_FUNC(0x000A3750) bool Nav_BlockSource(NavSource* source, s32 kind, bool unblock) {
    s32 index = -1;
    for (s32 i = 0; i < 0x30; i++) {
        SX3NavMesh* m = g_navMeshes.meshes[i];
        if (m != NULL && m->source == source) {
            index = i;
            break;
        }
    }
    if (index == -1)
        return false;
    if (unblock)
        g_navMeshes.UnblockMesh(index, kind);
    else
        g_navMeshes.BlockMesh(index, kind);
    return true;
}

// The mesh to go through from mesh `from` to reach `to` (depth-first over
// meshes joined by portals, memoised in route[][]), -1 if none.
// PON_FIXTURE route: use=mgr poke=0x4F0033C0:{0|2|3|4} poke=0x4F0001C0:{-1|1|0} poke=0x4F0001C4:{0|-1|2}
// PON_FIXTURE route: poke=0x4F0001C8:{-1|3|1} poke=0x4F000280:{1|-1} poke=0x4F000284:{-1|0} poke=0x4F000288:{2|-1}
// PON_FIXTURE route: poke=0x40500000:{0|0x0100|0x010000} poke=0x40500004:{0|1}
// PON_TEST: conv=thiscall args={0|1},{1|2|3},{0|1},0x40500000 ret=int seeds=256 use=route
// PON_TEST: stub=0x000A2911:{1|0|1|1} stub=0x000A3799:{-1|0|1|2|-2}
PON_FUNC(0x000A3799) s32 SX3NavMeshManager::FindRoute(s32 from, s32 to, s32 depth, u8* visited) {
    for (s32 i = 0; i < numMeshes; i++) {
        if (visited[i] != 0)
            continue;
        if (route[from][i] < 0)
            continue;
        if (i == to)
            return route[from][i];
        if (!HasPortal(from, i))
            continue;
        visited[i] = 1;
        s32 r = FindRoute(i, to, depth + 1, visited);
        if (r == -1) {
            visited[i] = 0xFF;
            continue;
        }
        if (r > -1) {
            s32* c = &route[i][to];
            if (*c == -1)
                *c = r;
            return i;
        }
    }
    return -1;
}

// The last trigger of a chain of two-way links (starting away from `from`).
// /GL: the caller keeps EDX across NavTrigger_Other, which is executed.
// PON_TEST: args=0x40100100,{0|0x40200100|0x40300100} ret=ptr seeds=128 execute=0x000A2980
// PON_TEST: poke=0x40100168:{0|0x40200100|0x40300100} poke=0x4010016C:{0|0x40300100|0x40200100}
// PON_TEST: poke=0x40200168:{0x40300100|0} poke=0x4020016C:{0x40100100|0} poke=0x40300168:0 poke=0x4030016C:{0x40200100|0}
PON_FUNC(0x000A39A7) NavTrigger* NavTrigger_LastLinked(NavTrigger* trigger, NavTrigger* from) {
    NavTrigger* cur = NavTrigger_Other(trigger, from);
    if (cur == NULL)
        return trigger;
    NavTrigger* prev = trigger;
    NavTrigger* next;
    while ((next = NavTrigger_Other(cur, prev)) != NULL) {
        prev = cur;
        cur = next;
    }
    return cur;
}

// PON_TEST: conv=thiscall ret=ptr execute=0x000A31AE
PON_FUNC(0x000A48D0) NavPathFormer::NavPathFormer() {
    VectorConstructorIterator_NavMesh_00011087(nodes, sizeof(NavPathNode), 256, (void*)&NavPathNode_Ctor_000FA33B);
    Init();
}

// Routes between every pair of polygons, grown outwards from polygon 1
// (rings in setB / setA, done in setC); off when g_navNoTables_00300824 is set.
extern u8 g_navNoTables_00300824;
PON_REF(0x00300824, &g_navNoTables_00300824);

// PON_FIXTURE build: use=pf poke=0x4080003C:{0x00000302|0x00030002|0x00000300} poke=0x40800060:{0x00000401|0x00040001}
// PON_FIXTURE build: poke=0x40800084:{0x00000102|0x00010002} poke=0x408000A8:{0x00000203|0x00000002}
// PON_FIXTURE build: poke=0x40800032:{0|0x20} poke=0x00300824:{0|0|0|1}
// PON_TEST: conv=thiscall ret=void seeds=256 use=build execute=0x000A2295,0x000A22B5,0x000A235E,0x000A237D
PON_FUNC(0x000A48F6) void NavPathFormer::Build() {
    if (g_navNoTables_00300824 != 0)
        return;
    BuildEdges();
    setB[1] = 1;
    s32 cur = NextInB(-1);
    for (;;) {
        NavPoly* q = &mesh->polys[cur];
        for (s32 e = (((u8*)&q->flags)[0] & 0x20) != 0 ? 3 : 2; e >= 0; e--) {
            s32 n = q->m_18[e];
            if (setC[n] == 0 && setB[n] == 0 && setA[n] == 0 && n != 0)
                setA[n] = 1;
        }
        s32 t;
        for (t = NextInC(-1); t != -1; t = NextInC(t))
            Solve(cur, t);
        setB[cur] = 0;
        setC[cur] = 1;
        solved++;
        cur = NextInB(cur);
        if (cur != -1)
            continue;
        SwapAB();
        cur = NextInB(-1);
        if (cur != -1)
            continue;
        cur = FirstNotInC();
        if (cur == -1)
            return;
        setB[cur] = 1;
    }
}

// Builds a path table for every variation the mesh has.
// Original quirk: a mesh with 16 tables already writes through tables[-1].
// PON_TEST: conv=thiscall ret=void seeds=128 use=mesh poke=0x4F000100:{0|1|2|3} poke=0x4F000150:{0|1|2}
// PON_TEST: poke=0x4F000154:{0x0018|0x2000} poke=0x4F000156:{0x0800|0} stub=0x00046D5B:{0x40500000|0x40600000|0}
// PON_TEST: stub=0x000A058B:{0|1|2} poke=0x4F000110:0x40700000 poke=0x4F000114:0x40710000 poke=0x4F000118:0x40720000
// PON_TEST: stub=0x000A48D0:this stub=0x000A2945:this
PON_FUNC(0x000A49D9) void SX3NavMesh::CreatePaths() {
    NavPathFormer* former = new (SX3NAVMESH_FILE, 0xFE3) NavPathFormer;
    NavMesh_DebugName_00023ECD(former, "AI_MeshPathFormer");
    for (s32 v = 0; v < numVariations; v++) {
        if (v > 0)
            former->Init();
        former->mesh = this;
        u16 variation = variations[v];
        former->variation = variation;
        former->mask = variation ^ 0xE000;
        former->Build();
        NavTable* table = new (SX3NAVMESH_FILE, 0xFF7) NavTable(numPolys);
        NavMesh_DebugName_00023ECD(table, "AI_PathTable");
        NavTable** slot = &tables[AddTable(table, false)];
        (*slot)->variation = former->variation;
        for (u32 i = 0; i < (u32)numPolys; i++)
            for (u32 j = 0; j < (u32)numPolys; j++)
                (*slot)->Set(j, i, former->edge[i][j]);
    }
    operator delete(former);
}

// ---- routes on the meshes --------------------------------------------------------------------

// Frees a path table of the mesh (only built ones are deleted: none was
// streamed, numTables 0) and makes the brains using it drop it.
// PON_TEST: conv=thiscall args={0x40100000|0x40200000|0x40300000} ret=bool seeds=64 use=tables,brains
// PON_TEST: poke=0x4F000186:{0|1} poke=0x40100254:{0x40100000|0} poke=0x40200254:{0x40200000|0x40300000}
PON_FUNC(0x000A3B99) bool SX3NavMesh::FreeTable(NavTable* table) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (tables[i] == table) {
            if (numTables == 0) {
                NavTable* t = tables[i];
                if (t != NULL) {
                    t->~NavTable();
                    operator delete(t);
                }
            }
            tables[i] = NULL;
            break;
        }
    }
    if (i == 16)
        return false;
    for (NavBrain* brain = g_navOverlord_002FBEA8.Next(NULL); brain != NULL; brain = g_navOverlord_002FBEA8.Next(brain))
        if (brain->route.table == table)
            brain->route.table = NULL;
    return true;
}

// Locates the route's goal position: on the goal polygon still, else on the
// mesh found for it (polygon by FindPoly, else the nearest open edge).
// Returns the goal mesh, 0 without meshes, -1 if the point is off the meshes.
// PON_FIXTURE goal: poke=0x4F0033C0:{0|1|2} poke=0x4F000100:0x40100100 poke=0x4F000104:0x40200100
// PON_FIXTURE goal: poke=0x40100104:0x40800000 poke=0x40200104:0x40800000 poke=0x4010017C:{0|1} poke=0x4020017C:{1|0}
// PON_FIXTURE goal: poke=0x40500011:{0|0x01|0xFF} poke=0x4050001C:{0|0x0101|0x00FF|0x0300|0x0200}
// PON_FIXTURE goal: poke=0x4F0033CC:{0|0|2}
// PON_TEST: conv=thiscall args=0x40500000,ptr,ptr,ptr ret=int seeds=256 use=goal
// PON_TEST: stub=0x000A03B0:{0|1} stub=0x000A2EB7:{0x40100100|0x40200100|0} stub=0x000A0921:{0|1|2}
// PON_TEST: stub=0x000A0A75:{0|1|3}
PON_FUNC(0x000A3839) s32 SX3NavMeshManager::SetGoal(NavRoute* route, Vec3 pos) {
    if (numMeshes == 0)
        return 0;
    s32 m = route->goalMesh;
    if (m >= numMeshes || m < 0)
        m = route->mesh > 0 ? route->mesh : 0;
    SX3NavMesh* mesh = meshes[m];
    if (route->goalPoly != 0 && mesh->polys[route->goalPoly].Contains(&pos)) {
        route->nextMesh = next[route->mesh][m];
        return route->goalMesh;
    }
    mesh = FindMeshAnyZone(pos, mesh->zone);
    if (mesh == NULL)
        goto fail;
    route->goalMesh = (s8)mesh->slot;
    route->nextMesh = next[route->mesh][route->goalMesh];
    if (foundPoly == 0) {
        s32 p = mesh->FindPoly(pos, route->goalPoly, false);
        foundPoly = p;
        if (p < 1) {
            p = mesh->FindNearestEdgePoly(pos, false);
            if (p < 1) {
                route->goalPoly = 0;
                return -1;
            }
            route->goalPoly = (u8)p;
            return route->goalMesh;
        }
    }
    route->goalPoly = (u8)foundPoly;
    return route->goalMesh;
fail:
    Level_IsTutorial_0002BC39();
    return -1;
}

// Places the route at pos: on its mesh (and a new polygon there), else on the
// mesh found for zone `zone` (route reset there). NULL if none.
// PON_FIXTURE place: poke=0x4F000100:{0x40100100|0} poke=0x4F000104:{0x40200100|0x40100100|0}
// PON_FIXTURE place: poke=0x40100174:{-1|3|5} poke=0x40200174:{3|-1} poke=0x4010017C:{0|1} poke=0x4020017C:1
// PON_FIXTURE place: poke=0x40500011:{0|1|0x0100} poke=0x40500014:{0|2|0xFFFF} poke=0x4F0033CC:{0|0|3}
// PON_TEST: conv=thiscall args={3|5},ptr,0x40500000 ret=ptr seeds=256 use=place poke=0x00300830:{0|0x40100100}
// PON_TEST: stub=0x000A29C1:{0x40100100|0x40200100|0} stub=0x000A0921:{0|1|0x10000|2} stub=0x000A0A75:{0|1|3}
// PON_TEST: stub=0x0009FE91:{0} out=0x0009FE91:ecx@0x14:{0|2} out=0x000A29C1:ecx@0x32CC:{0|0|4}
PON_FUNC(0x000A39D1) SX3NavMesh* SX3NavMeshManager::SetPosition(s32 zone, const Vec3* pos, NavRoute* route) {
    foundPoly = 0;
    SX3NavMesh* cur = meshes[route->mesh];
    if (cur == NULL) {
        cur = g_navMeshes.meshes[0];   // the global manager's, not this one's
        if (cur == NULL)
            return NULL;
    }
    if (cur->zone != -1 && cur->zone != zone) {
        SX3NavMesh* m = FindMesh(zone, *pos, false, false);
        if (m == NULL)
            return NULL;
        route->Init(m->slot, (u16)foundPoly);
        if (route->poly == 0) {
            route->poly = (u16)m->FindPoly(*pos, -1, false);
            if (route->poly == 0)
                route->poly = (u16)m->FindNearestEdgePoly(*pos, false);
        }
        return m;
    }
    s32 p = cur->FindPoly(*pos, (s16)route->poly, false);
    if (p != 0) {
        if ((s16)route->poly != p)
            route->poly = (u16)p;
        return cur;
    }
    SX3NavMesh* m = FindMesh(zone, *pos, false, false);
    if (m == NULL)
        return NULL;
    if (m == cur) {
        if (foundPoly != 0)
            route->poly = (u16)foundPoly;
        else
            route->poly = (u16)cur->FindNearestEdgePoly(*pos, false);
        return cur;
    }
    s32 q = foundPoly;
    if (q == 0)
        q = m->FindNearestEdgePoly(*pos, false);
    route->Init(m->slot, (u16)q);
    return m;
}

// ---- tear-down -------------------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=void use=tables
PON_FUNC(0x000A4F24) void SX3NavMesh::FreeTables() {
    for (s32 i = 0; i < 16; i++)
        if (tables[i] != NULL)
            FreeTable(tables[i]);
}

// PON_TEST: conv=thiscall ret=void use=tables poke=0x4F000104:{0|0x40500000} poke=0x4F00010C:{0x40600000|0}
PON_FUNC(0x000A4F47) SX3NavMesh::~SX3NavMesh() {
    for (s32 i = 0; i < 16; i++)
        if (tables[i] != NULL)
            FreeTable(tables[i]);
    if (polys != NULL)
        operator delete(polys);
    if (verts != NULL)
        operator delete(verts);
    polys = NULL;
    verts = NULL;
}

// Takes a mesh out of the manager: the brains on it lose it and their table,
// its tables are freed and it is deleted.
// PON_TEST: conv=thiscall this=0x00300830 args={0x40100100|0x40200100|0} ret=void seeds=64
// PON_TEST: poke=0x00300830:{0x40100100|0} poke=0x00300834:{0x40200100|0x40100100} poke=0x003038F0:{1|2}
// PON_TEST: stub=0x0009D177:{0x40400000|0x40500000|0} poke=0x40400244:{0x40100100|0x40200100}
// PON_TEST: poke=0x40400254:{0|0x40600000} poke=0x40500244:0x40100100
PON_FUNC(0x000A4F8E) void SX3NavMeshManager::Remove(SX3NavMesh* mesh) {
    s32 i;
    for (i = 0; i < 0x30; i++)
        if (meshes[i] == mesh)
            break;
    if (i == 0x30)
        return;
    meshes[i] = NULL;
    for (NavBrain* brain = g_navOverlord_002FBEA8.Next(NULL); brain != NULL; brain = g_navOverlord_002FBEA8.Next(brain)) {
        if (brain->mesh == mesh) {
            if (brain->route.table != NULL)
                brain->route.table = NULL;
            brain->mesh = NULL;
        }
    }
    mesh->FreeTables();
    numMeshes--;
    __asm__("" : "+r"(mesh));   // the original tests mesh after calling a method on it
    delete mesh;
}

// PON_TEST: conv=thiscall ret=void seeds=32 poke=0x4F000100:{0|0x40100100} poke=0x4F000104:{0x40200100|0}
PON_FUNC(0x000A5002) void SX3NavMeshManager::Reset() {
    for (s32 i = 0; i < 0x30; i++)
        if (meshes[i] != NULL)
            Remove(meshes[i]);
    memset(route, 0, sizeof(route));
    memset(next, 0, sizeof(next));
    memset(portals, 0, sizeof(portals));
    memset(links, 0, 4);
    numLinks = 0;
    numPortals = 0;
    numMeshes = 0;
}

// ---- connecting the meshes -------------------------------------------------------------------

// Collects every mesh's portal polygons (flag 0x40), links each to the
// portal of another mesh that shares its nav link chain (else the nearest
// one), then fills the route table (mesh to go through; finally the portal
// polygon to head for) and next[][] (the next mesh).
// The manager is the global one (its .bss is clear): meshes 0-2 poked.
// PON_FIXTURE conn: this=0x00300830 poke=0x00303AF0:{0|1|2|3} poke=0x00300830:0x40100100 poke=0x00300834:{0x40200100|0}
// PON_FIXTURE conn: poke=0x00300838:0x40100100 poke=0x40100100:{1|3|4} poke=0x40200100:{2|4}
// PON_FIXTURE conn: poke=0x40100104:0x40800000 poke=0x40200104:0x40800000
// PON_FIXTURE conn: poke=0x40800032:{0x40|0|0x60} poke=0x40800056:{0x40|0x40|0} poke=0x4080007A:{0x40|0}
// PON_TEST: conv=thiscall ret=void seeds=256 use=conn stub=0x00083459:{0|0|0x40300000|0x40400000}
// PON_TEST: stub=0x000A39A7:{0x40400000|0x40500000} stub=0x00017DC0:f{0|1e5|1e7|nan|50.5|3e37|5e5}
// PON_TEST: stub=0x000A3799:{-1|0|1|2}
// PON_TEST: deref=0x000A3799:3:2
PON_FUNC(0x000A4B30) void SX3NavMeshManager::ConnectPortals() {
    numPortals = 0;
    memset(route, -1, sizeof(route));
    s32 count = 0;
    for (s32 m = 0; m < 0x30; m++) {
        SX3NavMesh* mesh = meshes[m];
        if (mesh == NULL)
            continue;
        NavPortal* p = &portals[count];
        for (s32 i = 1; i < mesh->numPolys; i++) {
            if ((((u8*)&mesh->polys[i].flags)[0] >> 6 & 1) != 0) {
                p->mesh = (u8)m;
                p->poly = (u8)i;
                p->otherMesh = 0;
                p->otherPoly = 0;
                count++;
                p++;
            }
        }
    }
    numPortals = count;
    RimTrace("\nFound %i portal triangles\n", count);
    s32 best = -1;
    s32 linked = 0;
    u8 warned = 0;
    NavPortal* p = portals;
    for (s32 i = 0; i < numPortals; i++, p++) {
        if (p->otherPoly != 0)
            continue;
        SX3NavMesh* mesh = meshes[p->mesh];
        s32 poly = p->poly;
        NavTrigger* link = mesh->GetLink(poly);
        NavTrigger* last = link != NULL ? NavTrigger_LastLinked(link, NULL) : NULL;
        f32 bestDist = 2.73e37f;
        Vec3 c = mesh->polys[poly].center;
        s32 j = i + 1;
        if (j < numPortals) {
            NavPortal* q = &portals[j];
            for (; j < numPortals; j++, q++) {
                if (q->otherPoly != 0 || p->mesh == q->mesh)
                    continue;
                SX3NavMesh* other = meshes[q->mesh];
                NavTrigger* otherLink = other->GetLink(q->poly);
                if (otherLink == NULL) {
                    x87 d = Vec3_DistanceSq_00017DC0(&c, &other->polys[q->poly].center);
                    f32 df = (f32)d;
                    if (bestDist > d) {
                        best = j;
                        bestDist = df;
                    }
                } else if (last == otherLink) {
                    best = j;
                    bestDist = 37.0f;
                    break;
                }
            }
            if (bestDist != 2.73e37f) {
                if (bestDist > 1e6f) {
                    RimTrace("Likely portal error! Portal distance is huge! ( > 10 meters)\n");
                    meshes[p->mesh]->PrintPoly(p->poly);
                    if (!warned)
                        warned = 1;
                }
                LinkPortals(i, best);
                linked++;
                continue;
            }
        }
        RimTrace("DANGER! No matching portal found!\n");
        meshes[p->mesh]->PrintPoly(p->poly);
    }
    RimTrace("Created %i links\n Building Nav Connection table...\n", linked);
    for (s32 i = 0; i < numPortals; i++)
        route[portals[i].mesh][portals[i].otherMesh] = portals[i].otherMesh;
    for (s32 a = 0; a < numMeshes; a++) {
        s32* r = route[a];
        for (s32 b = 0; b < numMeshes; b++, r++) {
            if (a == b) {
                *r = -1;
                continue;
            }
            if (*r != -1)
                continue;
            u8 visited[0x30];
            if (numMeshes > 0)
                memset(visited, 0, numMeshes);
            visited[a] = 0xFF;
            *r = FindRoute(a, b, 0, visited);
        }
    }
    for (s32 a = 0; a < numMeshes; a++) {
        s32* r = route[a];
        for (s32 b = 0; b < numMeshes; b++, r++) {
            if (a == b) {
                *r = 0;
                next[a][b] = (u8)a;
                continue;
            }
            next[a][b] = (u8)*r;
            if (*r == -1)
                continue;
            for (s32 k = 0; k < numPortals; k++) {
                if (portals[k].mesh == a && portals[k].otherMesh == *r) {
                    *r = portals[k].poly;
                    break;
                }
            }
        }
    }
    RimTrace("Nav Connection table complete\n", linked);
}

#define NAV_PAD16 "................"
#define NAV_STRING_PAD                                                                                 \
    NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 \
        NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16 NAV_PAD16

// ---- steering --------------------------------------------------------------------------------

// Whether a point is within a trigger (another file).
bool Trigger_Contains_000C2918(const Vec3* pos, NavTrigger* trigger, f32 margin);
PON_REF(0x000C2918, &Trigger_Contains_000C2918);

// Draws a polygon 10 above the mesh in the steering debug view.
static inline void Nav_DrawPolyRaised(NavPoly* q) {
    Vec3 a = q->verts[q->v[0]];
    a.y = a.y + 10.0f;
    Vec3 b = q->verts[q->v[1]];
    b.y = b.y + 10.0f;
    Vec3 c = q->verts[q->v[2]];
    c.y = c.y + 10.0f;
    NavMesh_DebugDraw_00023ECD(0x10, &a, &b, &c, 5.0f);
}

// One steering step of an actor at pos towards goal: sets route->target and
// returns (and stores in route->m_2B) a state: 0 follow the path table (or
// the straight line), 1 on the polygon to reach, 2 back onto the mesh, 3/4
// near the goal (off the goal polygon / off the mesh), 5 no way (stay), 6 no
// route, 7 heading for a portal, 8 crossed to the next mesh, 9 into a nav link.
// "steer": the mesh at 0x4F000100 (polygons 1-5 at 0x40800024..), the route
// at 0x40500000, a trigger at 0x40600000 linked to itself.
// PON_FIXTURE steer: use=mesh poke=0x4F000100:6 poke=0x4F000180:{1|1|1|1|0} poke=0x4F00017C:{0|0|1}
// PON_FIXTURE steer: poke=0x4F000184:{0|0x2000} poke=0x40800044:0x40900000 poke=0x40800068:0x40900000
// PON_FIXTURE steer: poke=0x4080008C:0x40900000 poke=0x408000B0:0x40900000 poke=0x408000D4:0x40900000
// PON_FIXTURE steer: poke=0x40800032:{0|0x20|0x2000} poke=0x40800056:{0x20|0|0x2000} poke=0x4080007A:{0|0x2000}
// PON_FIXTURE steer: poke=0x4080003C:{0x00000302|0x00030002} poke=0x40800060:{0x00040301|0x00000001}
// PON_FIXTURE steer: poke=0x40800084:{0x00000402|0x02040000} poke=0x408000A8:{0x00000503|0}
// PON_FIXTURE steer: poke=0x40500010:{0|0|0|2} poke=0x4050000C:{0x40700000|0x40700000|0}
// PON_FIXTURE steer: poke=0x40500011:{0x0100|0x0001|0x01000000} poke=0x40500014:{0x00000001|0x00030002|0x00020003|0|0x00010004|0x00000002|0x00030001}
// PON_FIXTURE steer: poke=0x40500018:{0x00020000|0x00040003|0x00010002|0} poke=0x4050001C:{0x0300|0x0201|0x01FF|0x0000|0x0502}
// PON_FIXTURE steer: poke=0x40500028:{0x07000000|0x00000000|0x01070000} poke=0x4050002C:{0|1|2}
// PON_FIXTURE steer: poke=0x00303AF4:{0|3} poke=0x003035F0:{0x00010001|0x01020000} poke=0x003035F4:{0x00030201|0x02000100}
// PON_FIXTURE steer: poke=0x003035F8:{0x00010002|0x00020301} poke=0x00300830:{0x4F000100|0x40400100} poke=0x00300834:0x4F000100
// PON_FIXTURE steer: poke=0x40400104:0x40800000 poke=0x002D2F00:0 poke=0x002EF594:0x40A00000 poke=0x40A00188:{0|0|1}
// PON_FIXTURE steer: poke=0x00300824:{0|0|0|0|0|1} poke=0x40600054:{0x41200000|0x7FC00000|0}
// PON_FIXTURE steer: stub=0x00083459:{0x40600000|0x40600000|0} stub=0x000A39A7:{0x40600000}
// PON_FIXTURE steer: deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 poke=0x00302CF0:{0x00000100|0x00000101|0x000000FF}
// PON_FIXTURE steer: poke=0x00302D20:{0x00000001|0x00000100} poke=0x4080003C:{0x00000302|0x00030002|0x00030002}
// PON_TEST: conv=thiscall args=float,float,float,float,float,float,0x40500000 ret=int seeds=8192 use=steer
// PON_TEST: stub=0x000A0610:{0x40700000|0} stub=0x00017DC0:f{0|1|100|nan|2.78|5} stub=0x000A03B0:{0|1}
// PON_TEST: stub=0x000A3839:{0} out=0x000A3839:0@0x1C:{0|0x0100|0x0201|0x00FF|0x0300} stub=0x0002BC39:{0|1}
// PON_TEST: stub=0x0008341B:{0|1|2|3|6|7|0x0E|1} stub=0x000A0A75:{1|2|3} stub=0x000A1942:{1|2|3|4}
// PON_TEST: stub=0x000A285A:{-1|0|1|2} stub=0x00113376:f{0|1|100|50} stub=0x000C2918:{1|1|0}
// PON_TEST: stub=0x000A2835:{0|2}
PON_FUNC(0x000A3C10) s32 SX3NavMesh::Steer(Vec3 pos, Vec3 goal, NavRoute* route) {
    Vec3 g = goal;
    if (g_navNoTables_00300824 != 0) {
        route->target = goal;
        route->m_2B = 0;
        return 0;
    }
    if (route->delay != 0) {
        route->delay--;
        return 0;
    }
    u8 foreign;
    u8 offPoly;
    u8 goalOff;
    s32 gm;
    u8 nm;
    s32 pi;
    s32 cur;
    s32 e;
    s32 v;
    Vec3* tp;
    Vec3 w;
    if (route->table == NULL) {
        route->table = GetTable(route->mask);
        if (route->table == NULL) {
            AI_ReportCurrent_0009D13E(-1);
            goto stay;
        }
    }
    foreign = 0;
    if (!(2.78f > Vec3_DistanceSq_00017DC0((Vec3*)route->lastGoal, &g))) {
        Vec3* last = (Vec3*)route->lastGoal;
        last->x = goal.x;
        last->y = goal.y;
        last->z = goal.z;
    }
    offPoly = 0;
    if (*(s32*)&g_debugSettings->m_184[4] != 0) {
        if (route->poly != 0)
            Nav_DrawPolyRaised(&polys[(s16)route->poly]);
        if (route->m_18 != 0) {
            Nav_DrawPolyRaised(&polys[(s16)route->m_18]);
            Vec3 a;
            a.x = pos.x;
            a.z = pos.z;
            a.y = pos.y + 22.0f;
            NavPoly* q = &polys[(s16)route->m_18];
            Vec3 b;
            b.x = q->center.x;
            b.y = q->center.y;
            b.z = q->center.z;
            b.y = b.y + 10.0f;
            NavMesh_DebugDraw_00023ECD(0x10, &a, &b, NULL, 5.0f);
        }
        if (route->m_1A != 0)
            Nav_DrawPolyRaised(&polys[(s16)route->m_1A]);
    }
    if (m_80 == 0 || numPolys == 0) {
        route->target.x = goal.x;
        route->target.y = goal.y;
        route->m_2B = 4;
        route->target.z = goal.z;
        return 4;
    }
    if (route->poly == 0 || !polys[(s16)route->poly].Contains(&pos))
        offPoly = 1;
    {
        u32 oldGoalPoly = route->goalPoly;
        s32 oldGoalMesh = route->goalMesh;
        g_navMeshes.SetGoal(route, goal);
        if (oldGoalMesh != route->goalMesh || oldGoalPoly != route->goalPoly)
            Level_IsTutorial_0002BC39();
    }
    gm = route->goalMesh;
    goalOff = 0;
    if (gm == slot) {
        route->m_1A = route->goalPoly;
        if (route->goalPoly == 0 || !polys[(s16)(u16)route->goalPoly].Contains(&g)) {
            goalOff = 1;
            if ((s16)(u16)route->goalPoly < 1) {
                AI_ReportCurrent_0009D13E(-1);
                if (Level_IsTutorial_0002BC39())
                    RimTrace("Goal (%i,%i,%i) too far from poly. Not asserting, but movement is cancled\n", (s32)goal.x,
                             (s32)goal.y, (s32)(0.0f - goal.z));
                route->target.x = goal.x;
                route->target.y = goal.y;
                route->m_1A = 1;
                route->m_2B = 6;
                route->target.z = goal.z;
                return 6;
            }
        }
    } else {
        foreign = 1;
    }
    if (route->goalMesh == -1) {
        AI_ReportCurrent_0009D13E(-1);
        RimTrace("NavMesh Assert!(Outputting warning, not stopping:\n >>>   %s",
                 "Nav mesh oddities, Foreign mesh is -1. Canceling move\n");
        goto stay;
    }
    if (foreign) {
        route->nextMesh = g_navMeshes.next[route->mesh][gm];
    } else if (route->m_2B != 7) {
        goto follow;
    }
    nm = g_navMeshes.next[route->mesh][gm];
    route->nextMesh = nm;
    if (route->m_2B == 7) {
        NavPortal* pp = &g_navMeshes.portals[route->portal];
        u8 om = pp->otherMesh;
        NavPoly* op = &g_navMeshes.meshes[om]->polys[pp->otherPoly];
        g = op->center;
        if (offPoly) {
            bool in = op->Contains(&pos);
            route->target = g;
            if (!in) {
                route->m_2B = 7;
                return 7;
            }
            route->mesh = om;
            route->m_2B = 8;
            return 8;
        }
    }
    if ((s8)nm < 0)
        goto noRoute;
    if (slot == (s8)nm)
        goto crossed;
    pi = g_navMeshes.NearestPortal(slot, (s8)nm, &pos);
    if (pi == -1)
        goto noRoute;
    route->portal = (u8)pi;
    {
        u16 pp = g_navMeshes.portals[(u8)pi].poly;
        route->m_1A = pp;
        if ((s16)pp < 1)
            goto noRoute;
        if (pp == route->poly) {
            NavPortal* portal = &g_navMeshes.portals[(u8)pi];
            if (portal == NULL)
                goto toPortal;
            u8 om = portal->otherMesh;
            NavPoly* op = &g_navMeshes.meshes[om]->polys[portal->otherPoly];
            g = op->center;
            if ((((u8*)&polys[(s16)route->poly].flags)[0] >> 5 & 1) != 0) {
                if (offPoly) {
                    route->target.x = pos.x;
                    route->target.y = pos.y;
                    route->m_2B = 2;
                    route->target.z = pos.z;
                    return 2;
                }
                NavTrigger* t = GetLink((s16)route->poly);
                if (t == NULL) {
                    AI_ReportCurrent_0009D13E(-1);
                    goto toPortal;
                }
                bool inside = Trigger_Contains_000C2918(&pos, t, 0.0f);
                route->target = t->pos;
                if (inside)
                    goto toLink;
                goto follow0;
            }
            if (op->Contains(&pos)) {
                route->mesh = om;
                goto crossed;
            }
            route->portal = (u8)g_navMeshes.PortalIndex(portal);
            goto toPortal;
        }
        g = polys[(s16)pp].center;
    }
follow:
    if (goalOff) {
        if (offPoly) {
            if ((s16)route->poly < 1) {
                AI_ReportCurrent_0009D13E(-1);
                RimTrace("AI unexpected knocked onto another mesh, or never had a good mesh to begin with. MeshiD: %i Section %i\n",
                         slot, zone);
                route->target.x = g.x;
                route->poly = 0;
                route->target.y = g.y;
                route->m_2B = 4;
                route->target.z = g.z;
                return 4;
            }
            if (route->m_1A == route->poly)
                route->target = g;
            else
                route->target = polys[(s16)route->poly].center;
            route->m_2B = 4;
            return 4;
        }
        if (route->m_1A == 0 || route->m_1A == route->poly) {
            route->target = g;
            route->m_2B = 3;
            return 3;
        }
    } else if (offPoly) {
        s16 p = (s16)FindNearestEdgePoly(pos, false);
        route->poly = p;
        route->target = polys[p].center;
        route->m_2B = 2;
        return 2;
    }
    if (route->poly == route->m_1A) {
        route->target = g;
        route->m_2B = 1;
        return 1;
    }
    cur = (s16)route->poly;
    e = route->table->Get(cur, (s16)route->m_1A);
    if ((e & 7) == 7)
        goto stay;
    if ((e & 7) == 6) {
        NavPoly* q = &polys[cur];
        u32 blocked = m_84;
        if ((u16)(q->flags & blocked) == 0)
            goto noRoute;
        u8* n = q->m_18;
        for (s32 k = 0; k < 3; k++, n++) {
            s32 other = *n;
            if (other != 0 && (u16)(polys[other].flags & blocked) == 0) {
                AI_ReportCurrent_0009D13E(-1);
                RimTrace("NavMesh Assert!(Outputting warning, not stopping:\n >>>   %s",
                         "AI was trapped on a destroyed poly, trying to get him out\n");
                route->target = polys[other].center;
                route->m_2B = 5;
                return 5;
            }
        }
        goto noRoute;
    }
    route->m_16 = polys[cur].m_18[(u8)e];
    if ((e & 7) == 3) {
        NavTrigger* t = GetLink(cur);
        if (t == NULL)
            goto stay;
        f32 r = t->radius;
        if ((x87)r * r > Vec3_DistanceSq_00017DC0(&pos, &t->pos)) {
            NavTrigger* last = NavTrigger_LastLinked(t, NULL);
            route->target.x = last->pos.x;
            route->target.y = last->pos.y;
            route->target.z = last->pos.z;
            goto toLink;
        }
        route->target.x = t->pos.x;
        route->target.y = t->pos.y;
        route->target.z = t->pos.z;
        goto follow0;
    }
    if (goalOff) {
        Vec3 gp = polys[(s16)route->m_1A].center;
        v = FurthestVisible(cur, &pos, (s16)route->m_1A, &gp, route);
        route->m_18 = (u16)v;
        if (v == (s16)route->m_1A) {
            route->target.x = gp.x;
            route->target.y = gp.y;
            route->m_2B = 3;
            route->target.z = gp.z;
            return 3;
        }
        route->target = polys[(s16)v].center;
        route->m_2B = 3;
        return 3;
    }
    if (route->m_16 == route->m_1A) {
        v = FurthestVisible(cur, &pos, (s16)route->m_1A, &g, route);
        if (v == (s16)route->m_1A)
            goto atGoal;
        tp = &polys[(s16)route->m_1A].center;
        goto setTarget;
    }
    if (route->m_16 == 0)
        goto stay;
    v = FurthestVisible(cur, &pos, (s16)route->m_1A, &g, route);
    if (v == (s16)route->poly) {
        NavPoly* np = &polys[(s16)route->m_16];
        NavPoly* cp = &polys[(s16)route->poly];
        u16* ev = (u16*)((u8*)np + 0x10 + (u8)e * 2);   // v[e]; e = 3 reads m_16
        s32 e1 = (u8)e + 1;
        f32 d1 = (f32)Vec3_DistanceSqXZ(&cp->center, &np->verts[*ev]);
        x87 d2 = Vec3_DistanceSqXZ(&cp->center, polys[(s16)route->m_16].GetVertex(e1));
        if (d2 > d1)
            tp = &polys[(s16)route->m_16].verts[*(u16*)((u8*)&polys[(s16)route->m_16] + 0x10 + (u8)e * 2)];
        else
            tp = polys[(s16)route->m_16].GetVertex(e1);
        goto setTarget;
    }
    route->m_18 = (u16)v;
    if (v == (s16)route->m_1A)
        goto atGoal;
    tp = &polys[(s16)v].center;
setTarget:
    route->target.x = tp->x;
    route->target.y = tp->y;
    route->target.z = tp->z;
follow0:
    route->m_2B = 0;
    return 0;
atGoal:
    route->target.x = g.x;
    route->target.y = g.y;
    route->m_2B = 0;
    route->target.z = g.z;
    return 0;
toLink:
    route->m_2B = 9;
    return 9;
crossed:
    route->target.x = g.x;
    route->target.y = g.y;
    route->m_2B = 8;
    route->target.z = g.z;
    return 8;
toPortal:
    route->target.x = g.x;
    route->target.y = g.y;
    route->m_2B = 7;
    route->target.z = g.z;
    return 7;
noRoute:
    route->target.x = pos.x;
    route->target.y = pos.y;
    route->m_2B = 6;
    route->target.z = pos.z;
    return 6;
stay:
    route->target.x = pos.x;
    route->target.y = pos.y;
    route->m_2B = 5;
    route->target.z = pos.z;
    // Harness workaround (no behaviour): a 256-byte literal emitted after this
    // function's strings, so that the harness can read each of them in full
    // (it reads 256 bytes to compare a string argument with the original's).
    __asm__ volatile("" ::"r"(NAV_STRING_PAD));
    return 5;
}
