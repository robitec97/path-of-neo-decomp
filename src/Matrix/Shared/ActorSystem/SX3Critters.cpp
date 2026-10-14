// SX3Critters.cpp - Z:\M3\Code\Matrix\Shared\ActorSystem\SX3Critters.cpp
// (__FILE__ of the allocations in 0x000BBCA6, 0x000BF3B3, 0x000BF7FE, 0x000BF8B8).
// Functions 0x000BB4A0-0x000BC1D0. See SX3Critters.h and docs/findings/SX3Critters.md.
//
// Bounds: the file starts after the actor-attachment code (0x000BB380, whose
// static array 0x00307130 it uses) with the header helpers it emitted first
// (0x000BB4A0 is called by this file, SX3HeightMap.cpp and 0x00110024 only);
// its .rdata starts with "Levels\%s%s" (0x00289474) right after
// SX2AnimPlayerCallback.cpp's strings (no FLT_EPSILON/FLT_MAX/pi triple of its
// own), its .data at 0x002D4C50 after the attachment tables (0x002D4B40-0x002D4C4F).
// SX3HeightMap.cpp starts at 0x000C01D1 (its constructor).
#include "SX3Critters.h"

#include <pon/crt.h>

#include "SX3HeightMap.h"

// ---- externals ---------------------------------------------------------------------------------

#define SX3CRITTERS_FILE "Z:\\M3\\Code\\Matrix\\Shared\\ActorSystem\\SX3Critters.cpp"
#define SU_COMMONFUNCTIONS_FILE "z:\\m3\\code\\su\\sumath\\..\\SU_CommonFunctions.h"

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                               // 0x0004697B (SXAlloc.cpp)

extern "C" {
double sin(double x);   // 0x001FA0A4
double cos(double x);   // 0x001F9FF4
int sprintf(char* buffer, const char* format, ...);
int abs(int x);         // 0x001F9907
void qsort(void* base, unsigned int count, unsigned int size, int (*compare)(const void*, const void*));
int memcmp(const void* a, const void* b, unsigned int size);
}

void RimTrace(const char* format, ...);   // 0x00117227
PON_REF(0x00117227, &RimTrace);

PON_REF(0x0016A70A, &SU_SafeDelete_Critters_0016A70A);
PON_REF(0x000A8F5E, &SUPointerArray_Ctor_000A8F5E);

void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);

PON_REF(0x00047C56, &CritterRandom::Range);
PON_REF(0x00047C7D, &CritterRandom::FloatRange);

// Out-of-line vector helpers of other files.
x87 __thiscall Critter_Vec3Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Critter_Vec3Length_00019E36);
x87 __thiscall Critter_Vec3HeadingZ_000680C7(const Vec3* v);
PON_REF(0x000680C7, &Critter_Vec3HeadingZ_000680C7);
bool __thiscall Critter_Vec3IsNear_0008328E(const Vec3* a, const Vec3* b);
PON_REF(0x0008328E, &Critter_Vec3IsNear_0008328E);
x87 __thiscall Critter_Vec3Distance_00011030(const Vec3* a, const Vec3* b);
PON_REF(0x00011030, &Critter_Vec3Distance_00011030);

// Matrix with the out-of-line "transform a point" copy of another file.
struct CritterMat4 : Mat4 {
    CritterMat4(const Mat4& m) : Mat4(m) {}                          // 0x0011012B
    Vec3* Transform_00038AF6(Vec3* result, const Vec3* v) const;     // TransformPoint by value
};
PON_REF(0x00038AF6, &CritterMat4::Transform_00038AF6);

extern const Vec3 g_critterVec3Zero_0030BFC0;   // (0, 0, 0), after the identity matrix
PON_REF(0x0030BFC0, &g_critterVec3Zero_0030BFC0);
extern const Vec3 g_critterAxisX_002D6FBC;      // (1, 0, 0)
extern const Vec3 g_critterAxisY_002D6FC8;      // (0, 1, 0)
extern const Vec3 g_critterAxisZ_002D6FD4;      // (0, 0, 1)
PON_REF(0x002D6FBC, &g_critterAxisX_002D6FBC);
PON_REF(0x002D6FC8, &g_critterAxisY_002D6FC8);
PON_REF(0x002D6FD4, &g_critterAxisZ_002D6FD4);

// ---- the actor and game globals as this file uses them -----------------------------------------
struct CritterActorHeader {
    u32 m_00;
    char m_name[0x40];             // 0x04
};
struct CritterActor {             // SX2Actor (SX2Actor.h)
    u8 m_000[0x70];
    Vec3 m_worldPos;               // 0x70: translation of the world matrix
    u8 m_07C[0xCC - 0x7C];
    Vec3 m_pos;                    // 0xCC
    u8 m_0D8[0x144 - 0xD8];
    CritterActorHeader* m_header;  // 0x144
    u8 m_148[0x16C - 0x148];
    struct CritterAIHeader* m_aiHeader;   // 0x16C
    u8 m_170[0x178 - 0x170];
    struct CritterActorAI* m_ai;   // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    struct CritterZone* m_zone;    // 0x1A0

    void* FindHardpoint(s32 id);                            // 0x000AF112
    u8 GetHardpointMatrix(s32 id, Mat4* out, s32 flags);   // 0x000AF14C
};
PON_REF(0x000AF112, &CritterActor::FindHardpoint);
PON_REF(0x000AF14C, &CritterActor::GetHardpointMatrix);

struct CritterGamePointers {
    u32 m_000;
    u32 m_frameFlags;              // 0x004: tested against the update mask 0x002D4D34
    u8 m_008[0x120 - 0x8];
    s32 m_level;                   // 0x120
    s32 m_loadpoint;               // 0x124
    u8 m_128[0x13C - 0x128];
    struct CritterLevel* m_level13C;   // 0x13C: +4 the level name, +0x64 actor header set
    u8 m_140[0x144 - 0x140];
    CritterActor* m_player;        // 0x144
};
extern CritterGamePointers* g_critterGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_critterGamePointers_002EEC54);

struct CritterViewport {
    u8 m_000[0x154];
    f32 m_cullPlane[4];            // 0x154: a frustum plane (n, d)
    u8 m_164[0x2B0 - 0x164];
    f32 m_2B0;
};
extern CritterViewport* g_critterViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_critterViewport_002EEC5C);

// ---- this file's data ----------------------------------------------------------------------------
// .data (initialised; tunables in the order the functions first use them).
PON_DATA(0x002D4C50) s32 g_critterUpdateSpread = 1;           // 0x000C008A: divisor of the update count
PON_DATA(0x002D4C54) s32 g_critterMaxNeighbours = 10;         // neighbour array size and search limit
PON_DATA(0x002D4C58) s32 g_critter_002D4C58 = 1;              // (no reference)
PON_DATA(0x002D4C5C) f32 g_critterFrameTime = 0.0333667f;     // seconds per update
PON_DATA(0x002D4C60) f32 g_critterAnimScale = 1.0f;           // set by the updates (crows: 0.5 / 2.0)
PON_DATA(0x002D4C64) f32 g_critterClosestDistSq = 100000000.0f;   // nearest critter to the player this frame
PON_DATA(0x002D4C68) f32 g_critter_002D4C68 = 100000000.0f;   // (no reference)
PON_DATA(0x002D4C6C) f32 g_critter_002D4C6C = 100.0f;         // (no reference)
PON_DATA(0x002D4C70) s32 g_critter_002D4C70 = 3000;           // (no reference)
PON_DATA(0x002D4C74) f32 g_critter_002D4C74 = 1000.0f;        // (no reference)
PON_DATA(0x002D4C78) SX3CritterParams g_crowParams = {10, 0.06f, 300.0f, 2.0f, 100.0f, 0.015f, 500.0f};
PON_DATA(0x002D4C94) SX3CritterParams g_ratParams = {10, 0.06f, 100.0f, 0.02f, 120.0f, 0.04f, 200.0f};
PON_DATA(0x002D4CB0) SX3CritterParams g_smithParams = {10, 0.06f, 200.0f, 0.02f, 320.0f, 0.005f, 140.0f};
PON_DATA(0x002D4CCC) f32 g_critterAvoidRange = 2000.0f;
PON_DATA(0x002D4CD0) u8 g_critterCull = 1;                    // draw only critters in front of the cull plane
PON_DATA(0x002D4CD4) f32 g_critterDrawOffsetY = -100.0f;
PON_DATA(0x002D4CD8) f32 g_ratDrawHeight = 127.0f;
PON_DATA(0x002D4CDC) f32 g_smithDrawHeight = 100.0f;
PON_DATA(0x002D4CE0) f32 g_critterLandRange = 10.0f;

// .bss
PON_DATA(0x0030A014) SX3HeightMap* g_critterHeightMap = NULL;
PON_DATA(0x0030A040) SX3CritterAnimSet g_critterAnimSets[8];   // per critter kind
PON_DATA(0x00308BB0) SX3CritterFlock* g_critterFlocks[256];

// =================================================================================================
// Header helpers emitted here first
// =================================================================================================

// x truncated towards zero, computed on the x87 stack (x - (x - (int)x)).
// Name hypothesis (an SU math inline).
// PON_TEST: args={0|0x3FC00000|0xBFC00000|0x4F2A0000|0xCF2A0000|0x7FC00000|0x80000000|0x3F7FFFFF|0xC1234567|0x40490FDB} ret=double
PON_FUNC(0x000BB4A0) x87 SU_Truncate(f32 x) {
    if (x >= 0.0f)
        return (x87)x - ((x87)x - (x87)(s32)x);
    f32 y = 0.0f - x;
    return -((x87)y - ((x87)y - (x87)(s32)y));
}

// Vec3 inequality (NaN components compare unequal).
// PON_FIXTURE ne: poke=0x4F000100:{0|0x3F800000|0x7FC00000} poke=0x4F000104:{0|0x3F800000} poke=0x4F000108:{0|0x80000000}
// PON_FIXTURE ne: poke=0x40000100:{0|0x3F800000} poke=0x40000104:{0|0x3F800000} poke=0x40000108:{0|0x3F800000}
// PON_TEST: conv=thiscall args=0x40000100 ret=bool seeds=128 use=ne
PON_FUNC(0x000BB4E0) bool __thiscall Critter_Vec3NotEqual(const Vec3* a, const Vec3* b) {
    if (a->x == b->x && a->y == b->y && a->z == b->z)
        return false;
    return true;
}

// A copy of the Vec3 length call (jmp 0x00019E36; also called by SG_Shader_Skeleton).
// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x000BB519) x87 __thiscall Critter_Vec3Length(const Vec3* v) {
    return Critter_Vec3Length_00019E36(v);
}

// PON_TEST: args=float,{0|0x40100100},{0|0x40200100} ret=void stub=0x001FA0A4:f{0|0.5|-1|0.333333333333} stub=0x001F9FF4:f{1|-0.25|0.7071067811865476}
PON_FUNC(0x000BB51E) void Critter_SinCos(f32 angle, f32* s, f32* c) {
    if (s != NULL)
        *s = (f32)sin(angle);
    if (c != NULL)
        *c = (f32)cos(angle);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BB555) SX3CritterAnim::SX3CritterAnim() {
    m_to = -1;
    m_from = -1;
    m_anim = 0;
    m_frames = 0;
    m_start = 0;
    m_weight = 1.0f;
    m_mode = 2;
    m_hasTransition = 0;
}

// A point given in an actor's hardpoint frame, in world space. /GL passes the
// result pointer in ESI (config/custom_conventions.d).
// PON_FIXTURE hp: execute=0x0011012B deref=0x000AF14C:1:64 deref=0x00038AF6:1:12
// PON_FIXTURE hp: out=0x00038AF6:0@0:float out=0x00038AF6:0@4:float out=0x00038AF6:0@8:float
// PON_TEST: args=ptr,ptr,{-1|0|7},ptr ret=ptr use=hp
PON_FUNC(0x000BB581) Vec3* Critter_HardpointToWorld(Vec3* out, CritterActor* actor, s32 brp, const Vec3* local) {
    CritterMat4 m(g_mat4Identity);
    actor->GetHardpointMatrix(brp, &m, 0);
    Vec3 p;
    m.Transform_00038AF6(&p, local);
    out->x = p.x;
    out->y = p.y;
    out->z = p.z;
    return out;
}

// The inverse: a world point in the hardpoint's frame (ESI = result).
// PON_TEST: args=ptr,ptr,{-1|0|7},ptr ret=ptr use=hp deref=0x00110941:ecx:64
PON_FUNC(0x000BB5D5) Vec3* Critter_WorldToHardpoint(Vec3* out, CritterActor* actor, s32 brp, const Vec3* world) {
    CritterMat4 m(g_mat4Identity);
    actor->GetHardpointMatrix(brp, &m, 0);
    m.Invert();
    Vec3 p;
    m.Transform_00038AF6(&p, world);
    out->x = p.x;
    out->y = p.y;
    out->z = p.z;
    return out;
}

// ---- animation sets (1/2) --------------------------------------------------------------------------
// PON_FIXTURE set: poke=0x4F000104:{0|1|2|3} poke=0x4F00010C:int poke=0x4F00012C:int poke=0x4F00014C:int
// PON_TEST: conv=thiscall ret=int use=set
PON_FUNC(0x000BB631) s32 SX3CritterAnimSet::TotalFrames() {
    s32 total = 0;
    for (s32 i = 0; i < m_count; i++)
        total += m_anims[i].m_frames;
    return total;
}

// Hands the frame list to the instance drawer: one entry per frame, grouped by animation.
// PON_FIXTURE sink: poke=0x40000100:0x002AD3E8 execute=0x000BB631
// PON_FIXTURE sink: poke=0x4F000104:{0|1|2|3} poke=0x4F00010C:{0|1|2} poke=0x4F00012C:{0|1|3} poke=0x4F00014C:{0|2}
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=128 use=sink
PON_FUNC(0x000BB646) void SX3CritterAnimSet::Register(SX3CritterAnimSink* sink) {
    s32 count = m_count;
    sink->Begin(TotalFrames());
    s32 frame = 0;
    for (s32 i = 0; i < count; i++) {
        SX3CritterAnim* anim = &m_anims[i];
        s32 frames = anim->m_frames;
        sink->BeginAnim(anim->m_anim);
        for (s32 j = 0; j < frames; j++) {
            sink->NextFrame();
            sink->AddFrame(frame);
            frame++;
        }
    }
    sink->End();
}

// The flock mode of a script value (RIM command 0x6D): 0..10 -> 4, 5, 7, 11, 0,
// 1, 2, 6, 9, 8, 3; anything else 11.
// PON_TEST: args={-1|0|1|2|3|4|5|6|7|8|9|10|11|0x7FFFFFFF} ret=int
PON_FUNC(0x000BB6B5) s32 SX3CritterFlockManager_ScriptMode(s32 mode) {
    switch (mode) {
    case 0: return 4;
    case 1: return 5;
    case 2: return 7;
    case 4: return 0;
    case 5: return 1;
    case 6: return 2;
    case 7: return 6;
    case 8: return 9;
    case 9: return 8;
    case 10: return 3;
    }
    return 11;
}

// ---- targets (1/2) ------------------------------------------------------------------------------
// The target's position: a hardpoint's origin (cached in m_pos), the actor's
// position, or the point.
// PON_FIXTURE tgt: poke=0x4F000100:{0|0x40100000} poke=0x4F000110:{-1|0|3} poke=0x4F000104:float poke=0x4F000108:float poke=0x4F00010C:float
// PON_FIXTURE tgt: poke=0x401000CC:float poke=0x401000D0:float poke=0x401000D4:float
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=64 use=tgt execute=0x0011012B deref=0x000AF14C:1:64
// PON_TEST: out=0x00110BEC:1@0:float out=0x00110BEC:1@4:float out=0x00110BEC:1@8:float
PON_FUNC(0x000BB71B) Vec3 SX3CritterTarget::GetPos() {
    if (m_brp >= 0) {
        CritterMat4 m(g_mat4Identity);
        m_actor->GetHardpointMatrix(m_brp, &m, 0);
        Vec3 p;
        m.TransformPoint(&g_critterVec3Zero_0030BFC0, &p);
        m_pos.x = p.x;
        m_pos.y = p.y;
        m_pos.z = p.z;
    } else if (m_actor != NULL) {
        return m_actor->m_pos;
    }
    return m_pos;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000BB7AD) void SX3CritterTarget::Clear() {
    m_actor = NULL;
    m_pos.x = g_critterVec3Zero_0030BFC0.x;
    m_pos.y = g_critterVec3Zero_0030BFC0.y;
    m_pos.z = g_critterVec3Zero_0030BFC0.z;
    m_brp = -1;
    m_type = 0;
    m_radius = 0.0f;
}

// ---- the critter (1/4) ----------------------------------------------------------------------------
// A random unit vector from the flock's generator.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F00018C:0x4E000000 stub=0x00047C7D:f{0|0.5|-1|0.25|1} deref=0x00023E46:ecx:12
PON_FUNC(0x000BB7E8) Vec3 SX3Critter::RandomDirection() {
    CritterRandom* random = &m_flock->m_random;
    Vec3 d;
    d.x = (f32)random->FloatRange(-1.0f, 1.0f);
    d.y = (f32)random->FloatRange(-1.0f, 1.0f);
    d.z = (f32)random->FloatRange(-1.0f, 1.0f);
    d.Normalize_00023E46();
    return d;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x000BB86C) void SX3Critter::SetState(s32 state) {
    m_state = state;
}

// Pull towards the flock centre, weaker the closer the critter is (zero
// outside "mode 0").
// PON_FIXTURE crow: poke=0x4F000100:0x002896B8 execute=0x000BBC24
// PON_FIXTURE av: use=crow poke=0x4F00018C:0x4E000000 poke=0x4E000074:{0|1|3} poke=0x4E000068:float
// PON_FIXTURE av: poke=0x4E000004:float poke=0x4E000008:float poke=0x4E00000C:float
// PON_FIXTURE av: poke=0x4F000110:float poke=0x4F000114:float poke=0x4F000118:float
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=64 use=av deref=0x00023E46:ecx:12
PON_FUNC(0x000BB879) Vec3 SX3Critter::Avoid() {
    SX3CritterFlock* flock = m_flock;
    if (flock->m_mode == 0)
        return g_critterVec3Zero_0030BFC0;
    Vec3 d;
    d.x = flock->m_centre.x - m_pos.x;
    d.y = flock->m_centre.y - m_pos.y;
    d.z = flock->m_centre.z - m_pos.z;
    f32 range2 = g_critterAvoidRange * g_critterAvoidRange;
    Vec3 out = d;
    out.Normalize_00023E46();
    f32 avoid = m_flock->m_avoid;
    const SX3CritterParams* params = GetParams();
    f32 dist2 = d.z * d.z + d.y * d.y + d.x * d.x;
    f32 s = params->m_0C * avoid * (1.0f - (range2 - dist2) / range2);
    out.x = out.x * s;
    out.y = s * out.y;
    out.z = out.z * s;
    return out;
}

// Where the critter heads: its target's position, in mode 3 spread around it
// by the wander vector (mirrored when the spread point is off the height map).
// PON_FIXTURE tp: poke=0x4F000168:{0|0x4D000000|0x4D000000} poke=0x4F00018C:0x4E000000 poke=0x4E000074:{3|3|1}
// PON_FIXTURE tp: poke=0x4D000014:float poke=0x4F000210:float poke=0x4F000214:float poke=0x4F000218:float
// PON_FIXTURE tp: poke=0x4F00014C:float poke=0x4F000150:float poke=0x4F000154:float
// PON_FIXTURE tp: poke=0x0030A014:{0|0x4C000000|0x4C000000} stub=0x000C0243:{0|1}
// PON_FIXTURE tp: out=0x000BB71B:0@0:float out=0x000BB71B:0@4:float out=0x000BB71B:0@8:float
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=96 use=tp deref=0x000C0243:0:12
PON_FUNC(0x000BB9A4) Vec3 SX3Critter::GetTargetPos() {
    if (m_target != NULL) {
        Vec3 g = m_target->GetPos();
        m_goal.x = g.x;
        m_goal.y = g.y;
        m_goal.z = g.z;
    }
    Vec3 p = m_goal;
    if (m_target != NULL && m_flock->m_mode == 3) {
        f32 r = m_target->m_radius;
        Vec3 off;
        off.x = m_wander.x * r;
        off.y = m_wander.y;
        off.z = m_wander.z * r;
        p.x = p.x + off.x;
        p.y = off.y + p.y;
        p.z = p.z + off.z;
        if (g_critterHeightMap != NULL && !g_critterHeightMap->Contains(&p)) {
            p.x = m_goal.x - off.x;
            p.y = m_goal.y - off.y;
            p.z = m_goal.z - off.z;
        }
    }
    return p;
}

// Copies the rotation rows (0-2) of a matrix; the second argument is unused.
// PON_TEST: conv=thiscall args=ptr,int ret=void
PON_FUNC(0x000BBABB) void SX3Critter::SetMatrix(const Mat4* m, s32) {
    for (s32 i = 0; i < 12; i++)
        ((u32*)m_matrix.m)[i] = ((const u32*)m->m)[i];
}

// Frame rate factor: flock m_54 * m_70 * the kind's m_18, unrounded.
// PON_TEST: conv=thiscall ret=double use=crow poke=0x4F00018C:0x4E000000 poke=0x4E000054:float poke=0x4F000170:float
PON_FUNC(0x000BBB1A) x87 SX3Critter::AnimSpeed() {
    const SX3CritterParams* params = GetParams();
    return (x87)m_flock->m_54 * m_70 * params->m_18;
}

// Updates and draws the critter unless it is behind the cull plane.
// PON_FIXTURE vis: poke=0x002EEC5C:0x4C000000 poke=0x4C000154:float poke=0x4C000158:float poke=0x4C00015C:float poke=0x4C000160:float
// PON_FIXTURE vis: poke=0x4F000110:float poke=0x4F000114:float poke=0x4F000118:float poke=0x002D4CD0:{0|1|1|0x100}
// PON_TEST: conv=thiscall ret=void seeds=64 use=crow use=vis
PON_FUNC(0x000BBB37) void SX3Critter::DrawIfVisible() {
    if (g_critterCull) {
        CritterViewport* v = g_critterViewport_002EEC5C;
        f32 d = v->m_cullPlane[2] * m_pos.z + v->m_cullPlane[1] * m_pos.y + v->m_cullPlane[0] * m_pos.x + v->m_cullPlane[3];
        if (0.0f > d)
            return;
    }
    Update();
    Draw();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00018C:0x4E000000 poke=0x4E0001E8:0x4C000000 poke=0x4C000000:0x002AD3E8
PON_FUNC(0x000BBB9F) void SX3Critter::Draw() {
    m_flock->m_draw->Draw(m_frame + m_anim.m_start, &m_matrix);
}

// Places the matrix at the draw position (lowered by 100) and orients it.
// PON_TEST: conv=thiscall ret=void use=crow poke=0x4F000110:float poke=0x4F000114:float poke=0x4F000118:float execute=0x0015790E
PON_FUNC(0x000BBBC9) void SX3Critter::UpdateMatrix() {
    Vec3 p = GetPos();
    f32 y = g_critterDrawOffsetY + p.y;
    m_matrix.m[13] = y;
    m_matrix.m[14] = p.z;
    m_matrix.m[12] = p.x;
    m_matrix.m[15] = 1.0f;
    UpdateOrientation();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBC24) const SX3CritterParams* SX3Critter_Crow::GetParams() {
    return &g_crowParams;
}

// Crows have no state 0.
// PON_TEST: conv=thiscall args={0|1|2|4|-1} ret=void
PON_FUNC(0x000BBC2A) void SX3Critter_Crow::SetState(s32 state) {
    if (state == 0)
        state = 1;
    m_state = state;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBC3C) const SX3CritterParams* SX3Critter_Rat::GetParams() {
    return &g_ratParams;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000220:float
PON_FUNC(0x000BBC42) Vec3 SX3Critter_Rat::GetPos() {
    Vec3 p;
    p.x = m_pos.x;
    p.y = m_ground + g_ratDrawHeight;
    p.z = m_pos.z;
    return p;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBC71) const SX3CritterParams* SX3Critter_Smith::GetParams() {
    return &g_smithParams;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000220:float
PON_FUNC(0x000BBC77) Vec3 SX3Critter_Smith::GetPos() {
    Vec3 p;
    p.x = m_pos.x;
    p.y = m_ground + g_smithDrawHeight;
    p.z = m_pos.z;
    return p;
}

// ---- the manager (1/3) ------------------------------------------------------------------------------
// Loads "Levels\<level>.hmap" once (RIM command 0x78).
// PON_TEST: ret=void poke=0x0030A014:{0|0x4C000000} stub=0x00046D5B:{0|0x4D000000|0x4D000000}
// PON_TEST: poke=0x002EEC54:0x40700000 poke=0x4070013C:0x40800000 poke=0x40800004:str:B1_Lobby
// PON_TEST: poke=0x4D000000:0x002897C0 deref=0x001FA2C8:0:32 deref=0x000C02A3:0:32
PON_FUNC(0x000BBCA6) void SX3CritterFlockManager_LoadHeightMap() {
    if (g_critterHeightMap != NULL)
        return;
    g_critterHeightMap = new (SX3CRITTERS_FILE, 0xD06) SX3HeightMap();
    char path[0x400];
    sprintf(path, "Levels\\%s%s", (char*)g_critterGamePointers_002EEC54->m_level13C + 4, ".hmap");
    g_critterHeightMap->Load(path);
}

// PON_TEST: args={0|3|7},int ret=void
PON_FUNC(0x000BBD38) void SX3CritterFlockManager_SetAnimSound(s32 kind, s32 sound) {
    g_critterAnimSets[kind].m_soundId = sound;
}

// PON_TEST: args={0|3|7} ret=void
PON_FUNC(0x000BBD4D) void SX3CritterFlockManager_ClearAnims(s32 kind) {
    g_critterAnimSets[kind].m_count = 0;
    g_critterAnimSets[kind].m_soundId = 0x47;
}

// qsort orders of the critter lists (by x, by z).
// PON_FIXTURE cmp: poke=0x40000100:0x4C000000 poke=0x40100100:0x4D000000
// PON_FIXTURE cmp: poke=0x4C000010:{0|0x3F800000|0x7FC00000} poke=0x4D000010:{0|0x3F800000|0xBF800000}
// PON_FIXTURE cmp: poke=0x4C000018:{0|0x3F800000|0x7FC00000} poke=0x4D000018:{0|0x3F800000|0xBF800000}
// PON_TEST: args=0x40000100,0x40100100 ret=int seeds=64 use=cmp
PON_FUNC(0x000BBD67) int SX3CritterFlockManager_CompareX(const void* a, const void* b) {
    const SX3Critter* ca = *(SX3Critter* const*)a;
    const SX3Critter* cb = *(SX3Critter* const*)b;
    if (ca->m_pos.x < cb->m_pos.x)
        return -1;
    return ca->m_pos.x > cb->m_pos.x;
}

// PON_TEST: args=0x40000100,0x40100100 ret=int seeds=64 use=cmp
PON_FUNC(0x000BBD8F) int SX3CritterFlockManager_CompareZ(const void* a, const void* b) {
    const SX3Critter* ca = *(SX3Critter* const*)a;
    const SX3Critter* cb = *(SX3Critter* const*)b;
    if (ca->m_pos.z < cb->m_pos.z)
        return -1;
    return ca->m_pos.z > cb->m_pos.z;
}

// PON_TEST: args={-1|0|5|255|256},{0|1|0x100} ret=ptr poke=0x00308BC4:{0|0x4E000000} poke=0x00308BB0:{0|0x4E000000}
// PON_TEST: poke=0x00308FAC:{0|0x4E000000}
PON_FUNC(0x000BBDB7) SX3CritterFlock* SX3CritterFlockManager::GetFlock(s32 id, bool warn) {
    if (id >= 0 && id < 256) {
        SX3CritterFlock* flock = g_critterFlocks[id];
        if (flock != NULL)
            return flock;
        if (warn)
            RimTrace("SX3CritterFlockManager::GetFlock() flock %d does not exist", id);
    }
    return NULL;
}

// ---- targets (2/2) ----------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000BBDE8) SX3CritterTarget& SX3CritterTarget::operator=(const SX3CritterTarget& other) {
    m_actor = other.m_actor;
    *(u32*)&m_pos.x = *(const u32*)&other.m_pos.x;
    *(u32*)&m_pos.y = *(const u32*)&other.m_pos.y;
    *(u32*)&m_pos.z = *(const u32*)&other.m_pos.z;
    m_brp = other.m_brp;
    *(u32*)&m_radius = *(const u32*)&other.m_radius;
    m_type = other.m_type;
    m_index = other.m_index;
    return *this;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBE1F) SX3CritterTarget::SX3CritterTarget() {
    Clear();
}

// ---- animation sets (2/2) ---------------------------------------------------------------------------
void SX3CritterAnim_Ctor_000BB555();   // the constructor's address for the iterator
PON_REF(0x000BB555, &SX3CritterAnim_Ctor_000BB555);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBE27) SX3CritterAnimSet::SX3CritterAnimSet() {
    VectorConstructorIterator_00011087(m_anims, sizeof(SX3CritterAnim), 10, (void*)&SX3CritterAnim_Ctor_000BB555);
    m_count = 0;
    m_soundId = 0x47;
}

// Appends an animation after the frames of the others (no bound check).
// PON_TEST: conv=thiscall args=int,int,int,float ret=void use=set execute=0x000BB631
PON_FUNC(0x000BBE4A) void SX3CritterAnimSet::Add(s32 mode, s32 anim, s32 frames, f32 weight) {
    s32 start = TotalFrames();
    SX3CritterAnim* a = &m_anims[m_count++];
    a->m_start = start;
    a->m_anim = anim;
    a->m_frames = frames;
    a->m_weight = weight;
    a->m_mode = mode;
}

// PON_FIXTURE find: poke=0x4F000104:{0|1|2|3} poke=0x4F000108:{1|2} poke=0x4F000128:{2|3} poke=0x4F000148:{1|2}
// PON_FIXTURE find: poke=0x4F00011C:{1|2} poke=0x4F00013C:{1|2} poke=0x4F00015C:{2|4}
// PON_FIXTURE find: poke=0x4F000118:{5|6} poke=0x4F00011C:{1|2} poke=0x4F000138:{5|6} poke=0x4F00013C:{1|2}
// PON_TEST: conv=thiscall args={1|2|3} ret=ptr seeds=64 use=find
PON_FUNC(0x000BBE88) SX3CritterAnim* SX3CritterAnimSet::Find(s32 anim) {
    for (s32 i = 0; i < m_count; i++) {
        if (anim == m_anims[i].m_anim)
            return &m_anims[i];
    }
    return &m_anims[0];
}

// PON_TEST: conv=thiscall args={1|2},{5|6} ret=ptr seeds=64 use=find
PON_FUNC(0x000BBEB7) SX3CritterAnim* SX3CritterAnimSet::FindTransition(s32 from, s32 to) {
    for (s32 i = 0; i < m_count; i++) {
        if (from == m_anims[i].m_from && to == m_anims[i].m_to)
            return &m_anims[i];
    }
    return NULL;
}

// PON_FIXTURE mode: poke=0x4F000104:{0|1|2|3} poke=0x4F000120:{0|2|4} poke=0x4F000140:{2|3} poke=0x4F000160:{2|4}
// PON_FIXTURE mode: poke=0x4F000114:{0x3F000000|0x3E800000|0x7FC00000} poke=0x4F000134:{0x3F000000|0x3F800000} poke=0x4F000154:0x3F000000
// PON_TEST: conv=thiscall args={2|3|4} ret=ptr seeds=64 use=mode
PON_FUNC(0x000BBEE8) SX3CritterAnim* SX3CritterAnimSet::FindMode(s32 mode) {
    for (s32 i = 0; i < m_count; i++) {
        if (mode == m_anims[i].m_mode)
            return &m_anims[i];
    }
    return NULL;
}

// Picks a moving (mode 2) animation by weight; r beyond the total weight gives the last one.
// PON_TEST: conv=thiscall args={0|0x3F000000|0x3F400000|0x3FC00000|0x40000000|0x7FC00000} ret=ptr seeds=96 use=mode
PON_FUNC(0x000BBF0C) SX3CritterAnim* SX3CritterAnimSet::PickWeighted(f32 r) {
    f32 sum = 0.0f;
    SX3CritterAnim* last = NULL;
    for (s32 i = 0; i < m_count; i++) {
        SX3CritterAnim* a = &m_anims[i];
        if (a->m_mode == 2) {
            sum += a->m_weight;
            if (sum >= r)
                return a;
            last = a;
        }
    }
    return last;
}

// ---- the critter (2/4) ----------------------------------------------------------------------------
// A random direction in the XZ plane (y: the critter's height, as in the original).
// PON_TEST: conv=thiscall ret=void poke=0x4F00018C:0x4E000000 poke=0x4F000114:float stub=0x00047C7D:f{0|1.5707963267948966|3.3|6.2} execute=0x000BB51E
// PON_TEST: stub=0x001FA0A4:f{0|1|0.5} stub=0x001F9FF4:f{1|0|-0.866025}
PON_FUNC(0x000BBF42) void SX3Critter::PickWanderDirection() {
    f32 s, c;
    Critter_SinCos((f32)m_flock->m_random.FloatRange(0.0f, 6.2831855f), &s, &c);
    m_wander.x = s;
    *(u32*)&m_wander.y = *(u32*)&m_pos.y;
    m_wander.z = c;
}

// Whether the critter is within its target's radius (10 on the ground). Type
// 0 targets are always reached, unknown types never.
// PON_FIXTURE at: poke=0x4F000168:{0|0x4D000000|0x4D000000|0x4D000000} poke=0x4D000018:{0|1|2|3|4|-1|5}
// PON_FIXTURE at: poke=0x4D000014:float poke=0x4F00018C:0x4E000000 poke=0x4E00006C:{0|1}
// PON_FIXTURE at: poke=0x4F000110:float poke=0x4F000114:float poke=0x4F000118:float
// PON_FIXTURE at: out=0x000BB9A4:0@0:float out=0x000BB9A4:0@4:float out=0x000BB9A4:0@8:float
// PON_TEST: conv=thiscall ret=bool seeds=128 use=at
PON_FUNC(0x000BBFA3) bool SX3Critter::AtTarget() {
    if (m_target == NULL)
        return false;
    Vec3 t = GetTargetPos();
    f32 dx = m_pos.x - t.x;
    f32 dy = m_pos.y - t.y;
    f32 dz = m_pos.z - t.z;
    s32 type = m_target->m_type;
    f32 dist2 = dz * dz + dy * dy + dx * dx;
    if (type == 0)
        return true;
    if (type < 0)
        return false;
    if (type <= 2 || type == 4) {
        f32 r;
        if (m_flock->m_onGround)
            r = g_critterLandRange;
        else
            r = m_target->m_radius;
        return r * r > dist2;
    }
    return false;
}
