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

// Frames per update of the game clock (hypothesis), SX2Game.cpp's globals.
extern f32 g_critterFrameRate_002EECA4;
PON_REF(0x002EECA4, &g_critterFrameRate_002EECA4);

// The attachment code before this file: hardpoint groups (0x002D4B40 tables).
s32 Attach_GroupSize_000BB2B0(s32 group);
s32 Attach_GroupBRP_000BB300(s32 group, s32 index);
PON_REF(0x000BB2B0, &Attach_GroupSize_000BB2B0);
PON_REF(0x000BB300, &Attach_GroupBRP_000BB300);

// NoisePilot3 (CNP3, the audio engine; NoisePilot3 range).
struct CritterSoundEngine {
    s32 Play_000CB7B3(s32 sound, s32 a2, s32 a3, s32 a4, s32 a5, s32* handle);   // 1 = playing
    void SetPosition_000CAF7C(s32 handle, s32 a2, f32 x, f32 y, f32 z);
};
PON_REF(0x000CB7B3, &CritterSoundEngine::Play_000CB7B3);
PON_REF(0x000CAF7C, &CritterSoundEngine::SetPosition_000CAF7C);
extern CritterSoundEngine* g_critterSoundEngine_002EA6D8;
PON_REF(0x002EA6D8, &g_critterSoundEngine_002EA6D8);
void Critter_NP3Create_00022E10();   // CSingleton<CNP3>::create
PON_REF(0x00022E10, &Critter_NP3Create_00022E10);
s32 NP3_RandomRange_000F07DB(s32 lo, s32 hi);
PON_REF(0x000F07DB, &NP3_RandomRange_000F07DB);

// SX3FastInstanceDraw.cpp: `new SX3FastInstanceDraw` (0x178 bytes).
SX3CritterAnimSink* SX3FastInstanceDraw_Create_000A884D();
PON_REF(0x000A884D, &SX3FastInstanceDraw_Create_000A884D);

// SX3Collide.cpp: a sweep (13 argument words pushed here; the collider's +0xBC bit 0: hit).
struct CritterCollide {
    u8 m_00[0xBC];
    u8 m_flags;                    // 0xBC
};
CritterCollide* Critter_Sweep_00047263(Vec3* start, Vec3* end, f32 radius, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8,
                                       s32 a9, s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00047263, &Critter_Sweep_00047263);

// The actor system.
CritterActor* Actor_SpawnMarker_000B1ACD(CritterMarker* marker, s32 a2);
CritterActor* Actor_Create_000B1110(s32 type, void* headers, Mat4* matrix, u8 a4, u8 a5, s32 a6, void* a7, u8 a8);
void AI_CreateHeader_00089B8B(CritterActor* actor, s32 a2);
void AI_GroupCall_000857BB(void* brain, s32 call, s32 a3);
void Actor_SetActionStart_000AC56D(CritterActor* actor, s32 action, u8 a3);
PON_REF(0x000B1ACD, &Actor_SpawnMarker_000B1ACD);
PON_REF(0x000B1110, &Actor_Create_000B1110);
PON_REF(0x00089B8B, &AI_CreateHeader_00089B8B);
PON_REF(0x000857BB, &AI_GroupCall_000857BB);
PON_REF(0x000AC56D, &Actor_SetActionStart_000AC56D);

// SX2Game.cpp's timing globals (names hypotheses).
extern f32 g_critterFrameDelta_002EED2C;    // seconds of the last frame
extern f32 g_critterTimeScale_002EECB0;
PON_REF(0x002EED2C, &g_critterFrameDelta_002EED2C);
PON_REF(0x002EECB0, &g_critterTimeScale_002EECB0);

// Game state flags (bit 0: paused; bit 3, 0x20 used elsewhere).
extern u8 g_critterPauseFlags_002EED30;
PON_REF(0x002EED30, &g_critterPauseFlags_002EED30);

// suSafeDelete<suDataSetRecord> (SU_DataSet.cpp): deletes *p through slot 0 and clears it.
void Critter_SafeDelete_00114D44(SX3CritterFlock** p);
PON_REF(0x00114D44, &Critter_SafeDelete_00114D44);

extern const Vec3 g_critterVec3Zero_0030BFC0;   // (0, 0, 0), after the identity matrix
PON_REF(0x0030BFC0, &g_critterVec3Zero_0030BFC0);
extern const Vec3 g_critterAxisX_002D6FBC;      // (1, 0, 0)
extern const Vec3 g_critterAxisY_002D6FC8;      // (0, 1, 0)
extern const Vec3 g_critterAxisZ_002D6FD4;      // (0, 0, 1)
PON_REF(0x002D6FBC, &g_critterAxisX_002D6FBC);
PON_REF(0x002D6FC8, &g_critterAxisY_002D6FC8);
PON_REF(0x002D6FD4, &g_critterAxisZ_002D6FD4);

// Keeps clang from dropping the NULL test after `new` when the result is used
// right away (as KEEP_NULL_CHECK in SU_DataSet.cpp).
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// ---- the actor and game globals as this file uses them -----------------------------------------
struct CritterAIHeader {           // the "aiheader" (AIHeader.h)
    u8 m_00[0x5C];
    void* m_brain;                 // 0x5C
};
struct CritterAnimInst {           // SkAnimInst (AnimEd)
    u8 m_00[0x54];
    f32 m_time;                    // 0x54: current frame
    void CommitRootMotion_00070E37(s32 a);
};
PON_REF(0x00070E37, &CritterAnimInst::CommitRootMotion_00070E37);
struct CritterActorAI {            // SX2ActorAI (0x880 bytes)
    u8 m_000[0x5D5];
    u8 m_flags5D5;                 // 0x5D5: bit 0 slow motion (hypothesis)
    u8 m_5D6[0x6D4 - 0x5D6];
    CritterAnimInst* m_animInst;   // 0x6D4
};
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

// A RIM trigger as GetRandomPointInTrigger reads it (gameRimExeTrigger.h).
struct CritterTrigger {
    u8 m_00[0x30];
    u32 m_flags;                   // 0x30: 1 sphere, 2 box
    u8 m_34[4];
    Vec3 m_pos;                    // 0x38
    u8 m_44[0x54 - 0x44];
    f32 m_size;                    // 0x54: radius / half size
};

// A RIM marker (spawn point) as TryActivateRealActor fills it.
struct CritterMarker {
    Vec3 m_pos;                    // 0x00
    Mat4 m_matrix;                 // 0x0C
    u8 m_4C[4];
    u16 m_zone;                    // 0x50: the player's zone number (zone +4)
};
struct CritterLevel {              // gamepointers +0x13C
    u8 m_00[0x64];
    void* m_actorHeaders;          // 0x64
};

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
PON_DATA(0x002D4C5C) f32 g_critterFrameTime = 0.03336670249700546f;     // seconds per update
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
PON_DATA(0x002D4CE4) f32 g_critterSeekRange = 600.0f;         // circles the target within 1.5 times this
PON_DATA(0x002D4CE8) f32 g_critterMaxPitch = 30.0f;           // degrees
PON_DATA(0x002D4CEC) f32 g_critterPitchRate = 30.0f;          // degrees per second
PON_DATA(0x002D4CF0) f32 g_critterTurnThreshold = 1.0f;       // heading change (degrees) that leans
PON_DATA(0x002D4CF4) s32 g_critterNeighbourMode = 1;          // 1: x/z list walk, 0: x list + nearest in z
// (0x002D4CF8: SX3Critter's type descriptor)
PON_DATA(0x002D4D14) f32 g_critterStopRange = 500.0f;         // mode 3: stop within this of the target
PON_DATA(0x002D4D18) f32 g_critterDamping = 0.7f;             // velocity damping (times the flock's)
PON_DATA(0x002D4D1C) f32 g_smithCircleSpeed = 200.0f;         // Smiths circling the player
PON_DATA(0x002D4D20) f32 g_smithTurnDot = -0.3f;
PON_DATA(0x002D4D24) f32 g_smithOuterRing = 1.25f;            // times the flee range
PON_DATA(0x002D4D28) f32 g_smithInnerRing = 0.75f;
PON_DATA(0x002D4D2C) f32 g_critterBrakeScale = 1.5f;          // braking ring of actor targets (times 2 * radius)
PON_DATA(0x002D4D30) f32 g_critterScatterLift = 6.0f;         // scatter: random lift 0.45..1 times this
PON_DATA(0x002D4D34) u32 g_critterUpdateMask = 0xFFFFFFFF;    // gamepointers +4 bits that move critters
PON_DATA(0x002D4D38) f32 g_crowClimbSpeed = 0.3f;             // crows flap faster climbing, slower diving
// (0x002D4D3C-0x002D4DBF: type descriptors of the subclasses and the flock)
PON_DATA(0x002D4DC0) f32 g_critterBRPRadius = 300.0f;         // radius of hardpoint targets
// (0x002D4DC4: SX3Critter_Crow's type descriptor)
PON_DATA(0x002D4DE4) f32 g_smithFaceMax = -0.4f;              // Smiths face the player for dot in [min, max]
PON_DATA(0x002D4DE8) f32 g_smithFaceMin = -0.4f;
PON_DATA(0x002D4DEC) f32 g_smithActivateDrop = -100.0f;       // the promoted actor's height below the critter
PON_DATA(0x002D4DF0) f32 g_critterRetargetDelay0 = 5.0f;      // mode 0 retargeting
PON_DATA(0x002D4DF4) f32 g_critterRetargetSpread0 = 0.1f;
PON_DATA(0x002D4DF8) f32 g_critterRetargetDelay1 = 5.0f;      // mode 1 retargeting
PON_DATA(0x002D4DFC) f32 g_critterRetargetSpread1 = 0.1f;

// .bss
PON_DATA(0x00307BB0) SX3Critter* g_critterByX[1024];           // active critters sorted by x
PON_DATA(0x00308BB0) SX3CritterFlock* g_critterFlocks[256];
PON_DATA(0x00308FB8) SX3Critter* g_critterByZ[1024];           // active critters sorted by z
PON_DATA(0x00309FB8) SX3CritterAnimSink* g_critterDraws[16];    // instance drawers, shared by flocks with equal animation sets
// The critter sound table, "CritterSoundsV2.bin" (0x30-byte records, loaded by SX2Game.cpp).
struct CritterSound {
    s32 m_id;                      // 0x00: the animation set's sound id (0x47: Smiths)
    s32 m_sound0, m_sound1, m_sound2;      // 0x04: by flock age
    s32 m_smith0, m_smith1, m_smith2;      // 0x10: the same for Smithling flocks
    s32 m_minDelay, m_maxDelay;            // 0x1C
    u32 m_count;                   // 0x24: sounds per play
    u32 m_age1, m_age2;            // 0x28: flock ages (seconds) for sounds 1 and 2
};
PON_DATA(0x00309FF8) CritterSound* g_critterSounds = NULL;
PON_DATA(0x00309FFC) u32 g_critterSoundsCount = 0;
PON_DATA(0x0030A000) s32 g_critterDrawCount = 0;
PON_DATA(0x0030A004) s32 g_critterUpdateStep = 0;               // updates per manager frame (written only)
PON_DATA(0x0030A008) s32 g_critterUpdateStart = 0;
PON_DATA(0x0030A00C) s32 g_critterUpdateEnd = 0;
PON_DATA(0x0030A010) s32 g_critterUpdates = 0;                 // critter updates since the last manager update
PON_DATA(0x0030A014) SX3HeightMap* g_critterHeightMap = NULL;
PON_DATA(0x0030A018) s32 g_critterFlockUpdateIndex = 0;        // (written only)
PON_DATA(0x0030A01C) f32 g_critterLastDistSq = 0.0f;           // the last updated critter's squared distance to the player
PON_DATA(0x0030A020) SX3Critter* g_critterClosest = NULL;      // nearest critter to the player (TryActivateRealActor)
PON_DATA(0x0030A024) s32 g_critterManager_0030A024 = 0;         // cleared by the manager update (no reader here)
PON_DATA(0x0030A028) s32 g_critterFlockCount = 0;
PON_DATA(0x0030A02C) s32 g_critterCount = 0;                   // entries of the sorted lists
PON_DATA(0x0030A030) s32 g_critterPass = 0;                    // neighbour search pass counter
PON_DATA(0x0030A034) f32 g_critterSortZ = 0.0f;               // z of the critter whose neighbours are sorted
PON_DATA(0x0030A038) f32 g_critterNeighbourRange = 0.0f;      // the last search range (written only)
PON_DATA(0x0030A040) SX3CritterAnimSet g_critterAnimSets[8];   // per critter kind
PON_DATA(0x0030AA80) SX3Critter* g_critterCandidates[60];      // neighbour candidates (mode 0)
PON_DATA(0x0030AB70) Vec3 g_critterGravity;                     // Move's static (0, -980, 0)
PON_DATA(0x0030AB7C) u32 g_critterGravityInit = 0;              // its initialisation guard
PON_DATA(0x0030AB80) f32 g_critterRetargetTime0 = 0.0f;
PON_DATA(0x0030AB84) f32 g_critterRetargetTime1 = 0.0f;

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

// Hands the frame list to the instance drawer: one entry per frame, grouped by
// animation (the set's sound id goes with the frame count).
// PON_FIXTURE sink: poke=0x40000100:0x002AD3E8 execute=0x000BB631
// PON_FIXTURE sink: poke=0x4F000104:{0|1|2|3} poke=0x4F00010C:{0|1|2} poke=0x4F00012C:{0|1|3} poke=0x4F00014C:{0|2}
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=128 use=sink
PON_FUNC(0x000BB646) void SX3CritterAnimSet::Register(SX3CritterAnimSink* sink) {
    s32 count = m_count;
    sink->Begin(TotalFrames(), m_soundId);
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
PON_FUNC(0x000BB71B) Vec3* SX3CritterTarget::GetPos(Vec3* result) {
    if (m_brp >= 0) {
        CritterMat4 m(g_mat4Identity);
        m_actor->GetHardpointMatrix(m_brp, &m, 0);
        Vec3 p;
        m.TransformPoint(&g_critterVec3Zero_0030BFC0, &p);
        m_pos.x = p.x;
        m_pos.y = p.y;
        m_pos.z = p.z;
    } else if (m_actor != NULL) {
        *result = m_actor->m_pos;
        return result;
    }
    *result = m_pos;
    return result;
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
PON_FUNC(0x000BB7E8) Vec3* SX3Critter::RandomDirection(Vec3* result) {
    CritterRandom* random = &m_flock->m_random;
    Vec3 d;
    d.x = (f32)random->FloatRange(-1.0f, 1.0f);
    d.y = (f32)random->FloatRange(-1.0f, 1.0f);
    d.z = (f32)random->FloatRange(-1.0f, 1.0f);
    d.Normalize_00023E46();
    *result = d;
    return result;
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
// The original leaves GetParams' result in EAX (its callers read the result
// from their local), so the test does not compare EAX.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=64 use=av deref=0x00023E46:ecx:12
PON_FUNC(0x000BB879) Vec3* SX3Critter::Cohesion(Vec3* out) {
    SX3CritterFlock* flock = m_flock;
    if (flock->m_mode == 0) {
        *out = g_critterVec3Zero_0030BFC0;
        return out;
    }
    Vec3 d;
    d.x = flock->m_centre.x - m_pos.x;
    d.y = flock->m_centre.y - m_pos.y;
    d.z = flock->m_centre.z - m_pos.z;
    f32 range2 = g_critterAvoidRange * g_critterAvoidRange;
    out->x = d.x;
    out->y = d.y;
    out->z = d.z;
    out->Normalize_00023E46();
    f32 cohesion = m_flock->m_cohesionWeight;
    const SX3CritterParams* params = GetParams();
    f32 dist2 = d.z * d.z + d.y * d.y + d.x * d.x;
    f32 s = params->m_0C * cohesion * (1.0f - (range2 - dist2) / range2);
    out->x = out->x * s;
    out->y = s * out->y;
    out->z = out->z * s;
    return out;
}

// Where the critter heads: its target's position, in mode 3 spread around it
// by the wander vector (mirrored when the spread point is off the height map).
// PON_FIXTURE tp: poke=0x4F000168:{0|0x4D000000|0x4D000000} poke=0x4F00018C:0x4E000000 poke=0x4E000074:{3|3|1}
// PON_FIXTURE tp: poke=0x4D000014:float poke=0x4F000210:float poke=0x4F000214:float poke=0x4F000218:float
// PON_FIXTURE tp: poke=0x4F00014C:float poke=0x4F000150:float poke=0x4F000154:float
// PON_FIXTURE tp: poke=0x0030A014:{0|0x4C000000|0x4C000000} stub=0x000C0243:{0|1}
// PON_FIXTURE tp: stub=0x000BB71B:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=96 use=tp deref=0x000C0243:0:12
PON_FUNC(0x000BB9A4) Vec3* SX3Critter::GetTargetPos(Vec3* result) {
    if (m_target != NULL) {
        Vec3 tmp;
        Vec3* g = m_target->GetPos(&tmp);
        m_goal.x = g->x;
        m_goal.y = g->y;
        m_goal.z = g->z;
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
    result->x = p.x;
    result->y = p.y;
    result->z = p.z;
    return result;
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
    Vec3 p;
    GetPos(&p);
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
PON_FUNC(0x000BBC42) Vec3* SX3Critter_Rat::GetPos(Vec3* result) {
    result->x = m_pos.x;
    result->y = m_ground + g_ratDrawHeight;
    result->z = m_pos.z;
    return result;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBC71) const SX3CritterParams* SX3Critter_Smith::GetParams() {
    return &g_smithParams;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000220:float
PON_FUNC(0x000BBC77) Vec3* SX3Critter_Smith::GetPos(Vec3* result) {
    result->x = m_pos.x;
    result->y = m_ground + g_smithDrawHeight;
    result->z = m_pos.z;
    return result;
}

// ---- the manager (1/3) ------------------------------------------------------------------------------
// Loads "Levels\<level>.hmap" once (RIM command 0x78).
// A NULL from `new` is called through (the test maps a vftable at address 0).
// PON_TEST: ret=void poke=0x0030A014:{0|0x4C000000} stub=0x00046D5B:{0|0x4D000000} poke=0x00000000:0x002897C0
// PON_TEST: poke=0x002EEC54:0x40700000 poke=0x4070013C:0x40800000 poke=0x40800004:0x4C5F3142 poke=0x40800008:0x7962626F poke=0x4080000C:0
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

// The out-of-line copy of the inline constructor (its address is passed to
// the vector constructor iterator by SUArray<SX3CritterTarget>).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000BBE1F) SX3CritterTarget* __thiscall SX3CritterTarget_Ctor(SX3CritterTarget* self) {
    self->Clear();
    return self;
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
// PON_FIXTURE at: stub=0x000BB9A4:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_TEST: conv=thiscall ret=bool seeds=128 use=at
PON_FUNC(0x000BBFA3) bool SX3Critter::AtTarget() {
    if (m_target == NULL)
        return false;
    Vec3 tmp;
    Vec3* t = GetTargetPos(&tmp);
    f32 dx = m_pos.x - t->x;
    f32 dy = m_pos.y - t->y;
    f32 dz = m_pos.z - t->z;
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

// Steering away from the neighbours closer than the kind's maximum speed
// (coincident ones push in a random direction).
// PON_FIXTURE sep: use=crow poke=0x4F00018C:0x4E000000 poke=0x4E000064:float poke=0x4F000198:0x4D000000 poke=0x4F0001A0:{0|1|2|3}
// PON_FIXTURE sep: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000
// PON_FIXTURE sep: poke=0x4F000110:{0|0x41200000} poke=0x4F000114:0 poke=0x4F000118:{0|0x42C80000|0xC3480000}
// PON_FIXTURE sep: poke=0x4C000010:{0|0x41200000|0x42C80000} poke=0x4C000014:{0|0x3A000000} poke=0x4C000018:{0|0x43160000|0x7FC00000}
// PON_FIXTURE sep: poke=0x4C100010:{0|0x43960000} poke=0x4C100014:0 poke=0x4C100018:{0|0xC3480000}
// PON_FIXTURE sep: poke=0x4C200010:{0x3A800000|0x44000000} poke=0x4C200014:0 poke=0x4C200018:0
// PON_FIXTURE sep: stub=0x000BB7E8:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// EAX is GetParams' result at the end (as in Cohesion).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 use=sep deref=0x00023E46:ecx:12
PON_FUNC(0x000BC03C) Vec3* SX3Critter::Separation(Vec3* out) {
    s32 count = m_neighbours.m_count;
    const SX3CritterParams* params = GetParams();
    f32 range2 = params->m_maxSpeed * params->m_maxSpeed;
    *out = g_critterVec3Zero_0030BFC0;
    for (s32 i = 0; i < count; i++) {
        SX3Critter* other = m_neighbours.m_data[i];
        Vec3 d;
        d.y = m_pos.y - other->m_pos.y;
        d.z = m_pos.z - other->m_pos.z;
        d.x = m_pos.x - other->m_pos.x;
        f32 dist2 = d.z * d.z + d.y * d.y + d.x * d.x;
        if (dist2 >= range2)
            continue;
        f32 weight = 1.0f - (range2 - dist2) / range2;
        if (0.001f > dist2) {
            Vec3 tmp;
            Vec3* r = RandomDirection(&tmp);
            d.x = r->x;
            d.y = r->y;
            d.z = r->z;
        }
        d.Normalize_00023E46();
        out->x = out->x + d.x * weight;
        out->y = out->y + d.y * weight;
        out->z = out->z + d.z * weight;
    }
    out->Normalize_00023E46();
    f32 k = m_flock->m_separationWeight;
    f32 s = GetParams()->m_turnRate * k;
    out->x = out->x * s;
    out->y = out->y * s;
    out->z = out->z * s;
    return out;
}

// Steering towards the target; in mode 2 a critter within 1.5 * 600 circles it
// (the direction turned by 90 degrees about y).
// PON_FIXTURE seek: use=crow poke=0x4F00018C:0x4E000000 poke=0x4E000074:{2|2|3} poke=0x002D4CE4:{0x44160000|0x3F800000}
// PON_FIXTURE seek: stub=0x000BB9A4:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_FIXTURE seek: stub=0x00019E36:f{0|500|1000|899.99999} deref=0x00019E36:ecx:12 deref=0x00023E46:ecx:12
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=96 use=seek
PON_FUNC(0x000BC1FE) Vec3* SX3Critter::Seek(Vec3* out) {
    if (m_flock->m_mode == 2) {
        f32 range = (f32)((x87)g_critterSeekRange * (x87)1.5f);
        Vec3 tmp;
        Vec3* t = GetTargetPos(&tmp);
        Vec3 d;
        d.x = t->x - m_pos.x;
        d.y = t->y - m_pos.y;
        d.z = t->z - m_pos.z;
        if ((x87)range > Critter_Vec3Length_00019E36(&d)) {
            d.Normalize_00023E46();
            Vec3 side;
            side.x = d.z - d.y * 0.0f;
            side.y = d.x * 0.0f - d.z * 0.0f;
            side.z = d.y * 0.0f - d.x;
            f32 k = GetParams()->m_04;
            out->x = k * side.x;
            out->y = k * side.y;
            out->z = k * side.z;
            return out;
        }
    }
    Vec3 tmp;
    Vec3* t = GetTargetPos(&tmp);
    Vec3 d;
    d.x = t->x - m_pos.x;
    d.y = t->y - m_pos.y;
    d.z = t->z - m_pos.z;
    d.Normalize_00023E46();
    f32 k = GetParams()->m_04;
    out->x = k * d.x;
    out->y = k * d.y;
    out->z = k * d.z;
    return out;
}

// Starts an animation, through the set's transition from the current one when
// there is one (the animation itself then follows it).
// PON_FIXTURE play: poke=0x4F00018C:0x4E000000 poke=0x4E0000A4:{0|1|2} poke=0x4F0001E4:{1|2}
// PON_FIXTURE play: poke=0x4E0000A8:{1|2} poke=0x4E0000B8:{1|2|3} poke=0x4E0000BC:{1|2|3}
// PON_FIXTURE play: poke=0x4E0000C8:{2|3} poke=0x4E0000D8:{1|2|3} poke=0x4E0000DC:{1|2|3}
// PON_TEST: conv=thiscall args={1|2|3} ret=void seeds=96 use=play execute=0x000BBEB7,0x000BBE88
PON_FUNC(0x000BC356) void SX3Critter::PlayAnim(s32 anim) {
    SX3CritterAnimSet* set = &m_flock->m_anims;
    SX3CritterAnim* a = set->FindTransition(m_anim.m_anim, anim);
    if (a != NULL) {
        m_after = set->Find(a->m_to);
    } else {
        m_after = NULL;
        a = set->Find(anim);
    }
    m_anim = *a;
    m_frame = 0;
}

// Advances the frame at 30 per second (scaled); at the end plays the queued
// animation, the one after a transition, or loops.
// PON_FIXTURE anim: poke=0x002D4C60:{0x3F800000|0x40000000|0x3F000000} poke=0x4F00020C:{0|0x3D000000|0x3D100000|0x7FC00000}
// PON_FIXTURE anim: poke=0x4F000208:{-1|0|2|3} poke=0x4F0001E8:{1|3|4} poke=0x4F00021C:{0|0x4D000000} poke=0x4F000204:{-1|0|5}
// PON_FIXTURE anim: poke=0x4D000000:int poke=0x4F0001E4:int
// PON_TEST: conv=thiscall ret=void seeds=128 use=anim
PON_FUNC(0x000BC3B8) void SX3Critter::Animate() {
    m_frameTime = g_critterAnimScale * g_critterFrameTime + m_frameTime;
    if (m_frameTime > 0.03336670249700546f) {
        m_frame++;
        if (m_frame >= m_anim.m_frames)
            m_frame = -1;
        m_frameTime = m_frameTime - 0.03336670249700546f;
    }
    if (m_frame < 0) {
        if (m_after != NULL) {
            PlayAnim(m_after->m_anim);
            m_after = NULL;
        } else if (m_nextAnim >= 0) {
            PlayAnim(m_nextAnim);
            m_nextAnim = -1;
        } else {
            PlayAnim(m_anim.m_anim);
        }
    }
}

// Heading from the velocity; the pitch leans into turns (by 30 per second up
// to 30 degrees, back to 0 otherwise) and the matrix is rebuilt from both.
// Original quirk: it leans down for every heading change below +1 degree, so
// it only levels out when the change is exactly 1 (or NaN).
// PON_FIXTURE ori: poke=0x4F000128:float poke=0x4F00012C:float poke=0x4F000130:float
// PON_FIXTURE ori: poke=0x4F00017C:{0|0x41F00000|0xC1F00000|0x3F000000|0xBF000000|0x42000000|0x7FC00000} poke=0x4F000180:{0|0x42340000|0x7FC00000}
// PON_FIXTURE ori: stub=0x000680C7:f{0|1|46|44.5|45|-30|1e30} deref=0x000680C7:ecx:12 deref=0x000BBABB:0:48
// PON_FIXTURE ori: execute=0x0011012B,0x00112C3D,0x0011283D,0x001129D7,0x00112885,0x001FA0A4,0x001F9FF4
// PON_TEST: conv=thiscall ret=void seeds=192 use=ori
PON_FUNC(0x000BC454) void SX3Critter::UpdateOrientation() {
    Vec3 v = m_velocity;
    f32 heading = (f32)Critter_Vec3HeadingZ_000680C7(&v);
    f32 delta = heading - m_heading;
    f32 step = g_critterFrameTime * g_critterPitchRate;
    if (delta > g_critterTurnThreshold) {
        m_pitch = m_pitch + step;
    } else if (g_critterTurnThreshold > delta) {
        m_pitch = m_pitch - step;
    } else if (m_pitch > 0.0f) {
        f32 p = m_pitch - step;
        if (0.0f > p)
            p = 0.0f;
        m_pitch = p;
    } else if (0.0f > m_pitch) {
        f32 p = m_pitch + step;
        if (p > 0.0f)
            p = 0.0f;
        m_pitch = p;
    }
    f32 limit = g_critterMaxPitch;
    f32 pitch = 0.0f - limit;
    if (!(pitch > m_pitch))
        pitch = m_pitch;
    if (pitch > limit)
        pitch = limit;
    m_pitch = pitch;
    Quat yaw(&g_critterAxisY_002D6FC8, heading * -0.01745329238474369f);
    Quat roll(&g_critterAxisX_002D6FBC, 0.0f);
    Quat pitchQ(&g_critterAxisZ_002D6FD4, pitch * -0.01745329238474369f);
    Quat q = pitchQ;
    q.Multiply(&yaw);
    q.Multiply(&roll);
    CritterMat4 m(g_mat4Identity);
    q.ToMatrix(&m);
    SetMatrix(&m, 1);
    m_heading = heading;
}

// ---- the flock (1/3) --------------------------------------------------------------------------------
// A random point in a trigger: in a box (flag 2, x and z within +-size) or in
// a circle (flag 1; radius fraction at least 1 - margin, clamped to 0..0.99).
// PON_FIXTURE trig: poke=0x40100130:{0|1|2|3|4} poke=0x40100138:float poke=0x4010013C:float poke=0x40100140:float poke=0x40100154:float
// PON_FIXTURE trig: stub=0x00047C7D:f{0|0.5|-1|1|-0.25} stub=0x00022716:f{1|0.5}
// PON_TEST: conv=thiscall args=ptr,0x40100100,{0|0x3F000000|0xC0000000|0x3F800000|0x3C23D70A|0x7FC00000} ret=ptr seeds=128 use=trig
PON_FUNC(0x000BC618) Vec3* SX3CritterFlock::GetRandomPointInTrigger(Vec3* result, CritterTrigger* trigger, f32 margin) {
    Vec3 p = trigger->m_pos;
    u32 flags = trigger->m_flags;
    if (flags & 2) {
        p.x = (f32)m_random.FloatRange(trigger->m_pos.x - trigger->m_size, trigger->m_size + trigger->m_pos.x);
        p.z = (f32)m_random.FloatRange(trigger->m_pos.z - trigger->m_size, trigger->m_size + trigger->m_pos.z);
    } else if (flags & 1) {
        f32 a = (f32)m_random.FloatRange(-1.0f, 1.0f);
        f32 b = (f32)m_random.FloatRange(-1.0f, 1.0f);
        Vec2 dir;
        dir.x = b;
        dir.y = a;
        dir.Normalize_00022716();
        f32 lo = 1.0f - margin;
        if (0.0f > lo)
            lo = 0.0f;
        else if (lo > 0.99f)
            lo = 0.99f;
        f32 t = (f32)m_random.FloatRange(lo, 1.0f);
        f32 s = trigger->m_size * t;
        p.z = s * dir.y + trigger->m_pos.z;
        p.x = s * dir.x + trigger->m_pos.x;
        p.y = trigger->m_pos.y;
    } else {
        RimTrace("SX3CritterFlock::GetRandomPointInTrigger() - Trigger shape not supported\n");
    }
    result->y = p.y;
    result->x = p.x;
    result->z = p.z;
    return result;
}

// A random point target that differs from *current (scanning on from a random
// start), else *current.
// PON_FIXTURE pick: poke=0x4F00019C:{0|1|2|3} poke=0x4F000194:0x4D000000 poke=0x40100100:float poke=0x40100104:float poke=0x40100108:float
// PON_FIXTURE pick: poke=0x4D000018:{0|1} poke=0x4D000038:{1|2} poke=0x4D000058:1 poke=0x4D000024:{0|0x3F800000} poke=0x4D000044:float
// PON_FIXTURE pick: stub=0x00047C56:{0|1|2|5}
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=ptr seeds=128 use=pick execute=0x000BB4E0
PON_FUNC(0x000BC79E) Vec3* SX3CritterFlock::PickTargetPoint(Vec3* result, const Vec3* current) {
    s32 count = m_targets.m_count;
    s32 start = m_random.Range(0, count);
    for (s32 i = 0; i < count; i++) {
        SX3CritterTarget* t = &m_targets.m_data[(start + i) % count];
        if (t->m_type == 1 && Critter_Vec3NotEqual(&t->m_pos, current)) {
            *result = t->m_pos;
            return result;
        }
    }
    *result = *current;
    return result;
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000190:{0|1|2|3} poke=0x4F000188:0x4D000000
// PON_TEST: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000
PON_FUNC(0x000BC824) void SX3CritterFlock::SetGoals(const Vec3* goal) {
    s32 count = m_critters.m_count;
    for (s32 i = 0; i < count; i++)
        m_critters.m_data[i]->m_goal = *goal;
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000190:{0|1|2|3} poke=0x4F000188:0x4D000000
// PON_TEST: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000
// PON_TEST: poke=0x4C000000:0x002896B8 poke=0x4C100000:0x002895DC poke=0x4C200000:0x00289608
PON_FUNC(0x000BC85E) void SX3CritterFlock::SetCritterStates(s32 state) {
    s32 count = m_critters.m_count;
    for (s32 i = 0; i < count; i++)
        m_critters.m_data[i]->SetState(state);
}

// Sets the speed and spreads the active critters' speed factors over 1 +- speed/100.
// PON_TEST: conv=thiscall args={0|0x3F800000|0x42C80000|0x38000000|0x7FC00000|0xC2C80000} ret=void
// PON_TEST: poke=0x4F000150:{0|1|2|3} poke=0x4F000188:0x4D000000
// PON_TEST: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000
PON_FUNC(0x000BC88C) void SX3CritterFlock::SetSpeed(f32 speed) {
    m_speed = speed;
    f32 s = speed * 0.01f;
    if (0.0001f >= s)
        return;
    s32 count = m_active;
    for (s32 i = 0; i < count; i++) {
        f32 hi = s + 1.0f;
        f32 lo = 1.0f - s;
        m_critters.m_data[i]->m_70 = (f32)m_random.FloatRange(lo, hi);
    }
}

// Activates more critters at m_spawnRate per second until all are active.
// PON_FIXTURE spawn: poke=0x002EED30:{0|1|2} poke=0x4F000190:{0|3|10} poke=0x4F000150:{0|2|3}
// PON_FIXTURE spawn: poke=0x4F000148:{0|0x3F000000|0x40000000|0x7FC00000} poke=0x4F00014C:{0x41F00000|0x41200000|0x3F800000|0x42C80000}
// PON_TEST: conv=thiscall ret=void seeds=128 use=spawn execute=0x000BB4A0
PON_FUNC(0x000BC90C) void SX3CritterFlock::UpdateSpawning() {
    if (g_critterPauseFlags_002EED30 & 1)
        return;
    s32 total = m_critters.m_count;
    s32 active = m_active;
    if (active >= total)
        return;
    f32 t = m_spawnTime + g_critterFrameTime;
    f32 n = m_spawnRate * t;
    m_spawnTime = t;
    if (!(n > 1.0f))
        return;
    s32 k = (s32)n + active;
    if (k >= total)
        k = total;
    m_active = k;
    m_spawnTime = (f32)(m_spawnTime - SU_Truncate(n) / m_spawnRate);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F0002E8:{0|0x4C800000} poke=0x4F000150:{0|1|2|3} poke=0x4F000188:0x4D000000
// PON_TEST: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000
// PON_TEST: poke=0x4C000000:0x002896B8 poke=0x4C100000:0x002895DC poke=0x4C200000:0x00289608
PON_FUNC(0x000BC979) void SX3CritterFlock::Draw() {
    if (m_draw == NULL)
        return;
    s32 count = m_active;
    for (s32 i = 0; i < count; i++)
        m_critters.m_data[i]->Draw();
}

// ---- the manager (2/3) ------------------------------------------------------------------------------
// PON_TEST: args={0|5|255} ret=void poke=0x00308BB0:{0|0x4E000000} poke=0x00308BC4:{0|0x4E000000} poke=0x00308FAC:{0|0x4E000000}
// PON_TEST: poke=0x0030A028:int
PON_FUNC(0x000BC9A6) void SX3CritterFlockManager::DeleteFlock(s32 id) {
    SX3CritterFlock** slot = &g_critterFlocks[id];
    if (*slot != NULL) {
        Critter_SafeDelete_00114D44(slot);
        g_critterFlockCount--;
    } else {
        RimTrace("SX3CritterFlockManager::DeleteFlock() - Flock with flock ID %d does not exist\n", id);
    }
}

// Script setters of a flock's parameters (silently ignored for a missing flock
// only by the first one).
// PON_FIXTURE set1: poke=0x00308BB0:{0|0x4E000000} poke=0x00308BC4:{0|0x4E000000}
// PON_TEST: args={0|5},{0|1|0x100} ret=void use=set1
PON_FUNC(0x000BC9D2) void SX3CritterFlockManager_SetHidden(s32 id, u8 hidden) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, false);
    if (flock != NULL)
        flock->m_hidden = hidden;
}

// PON_TEST: args={0|5},{0|1|0x100} ret=void use=set1
PON_FUNC(0x000BC9EE) void SX3CritterFlockManager_SetOnGround(s32 id, u8 onGround) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_onGround = onGround;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCA07) void SX3CritterFlockManager_Set54(s32 id, f32 value) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_54 = value;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCA24) void SX3CritterFlockManager_SetSpeed(s32 id, f32 speed) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetSpeed(speed);
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCA45) void SX3CritterFlockManager_SetSeparation(s32 id, f32 value) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_separationWeight = value;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCA62) void SX3CritterFlockManager_SetCohesion(s32 id, f32 value) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_cohesionWeight = value;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCA7F) void SX3CritterFlockManager_SetFleeRange(s32 id, f32 metres) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_fleeRange = metres * 100.0f;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCAA4) void SX3CritterFlockManager_Set38(s32 id, f32 value) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_38 = value;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCAC1) void SX3CritterFlockManager_SetDamping(s32 id, f32 value) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_damping = value;
}

// PON_TEST: args={0|5},ptr ret=void use=set1
PON_FUNC(0x000BCADE) void SX3CritterFlockManager_SetMarker(s32 id, CritterMarker* marker) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_marker = marker;
}

// PON_TEST: args={0|3|7},int,int,int,float ret=void
PON_FUNC(0x000BCAFA) void SX3CritterFlockManager_AddAnim(s32 kind, s32 mode, s32 anim, s32 frames, f32 weight) {
    g_critterAnimSets[kind].Add(mode, anim, frames, weight);
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCB23) void SX3CritterFlockManager_SetFastSpeed(s32 id, f32 metres) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_fastSpeed = metres * 100.0f;
}

// PON_TEST: args={0|5},float ret=void use=set1
PON_FUNC(0x000BCB48) void SX3CritterFlockManager_SetSlowSpeed(s32 id, f32 metres) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->m_slowSpeed = metres * 100.0f;
}

// qsort order of neighbour candidates: by z distance from the searching
// critter (0x0030A034); |d| as d >= 0 ? d : 0 - d.
// PON_FIXTURE cmpz: poke=0x0030A034:{0|0x41200000|0x7FC00000} use=cmp
// PON_TEST: args=0x40000100,0x40100100 ret=int seeds=96 use=cmpz
PON_FUNC(0x000BCB6D) int SX3CritterFlockManager_CompareDistZ(const void* a, const void* b) {
    const SX3Critter* ca = *(SX3Critter* const*)a;
    const SX3Critter* cb = *(SX3Critter* const*)b;
    f32 z = g_critterSortZ;
    f32 da = z - ca->m_pos.z;
    f32 absA = da >= 0.0f ? da : 0.0f - da;
    f32 db = z - cb->m_pos.z;
    f32 absB = db >= 0.0f ? db : 0.0f - db;
    if (absB > absA)
        return -1;
    return absA > absB;
}

// Collects the active critters of every flock into the x- and z-sorted lists
// and stores each critter's place in them (no bound check on the 1024 slots).
// PON_FIXTURE sort: poke=0x00308BB0:{0|0x4E000000} poke=0x00308BB4:{0|0x4E100000} poke=0x00308FAC:{0|0x4E000000}
// PON_FIXTURE sort: poke=0x4E000050:{0|1|2} poke=0x4E000088:0x4D000000 poke=0x4E100050:{0|1} poke=0x4E100088:0x4D000008
// PON_FIXTURE sort: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000
// PON_FIXTURE sort: poke=0x4C000010:float poke=0x4C000018:float poke=0x4C100010:float poke=0x4C100018:float poke=0x4C200010:float poke=0x4C200018:float
// PON_TEST: ret=void seeds=128 use=sort execute=0x001FADC0,0x000BBD67,0x000BBD8F
PON_FUNC(0x000BCBC2) void SX3CritterFlockManager_SortCritters() {
    s32 n = 0;
    g_critterCount = 0;
    for (SX3CritterFlock** f = g_critterFlocks; f < g_critterFlocks + 256; f++) {
        SX3CritterFlock* flock = *f;
        if (flock == NULL)
            continue;
        s32 active = flock->m_active;
        for (s32 i = 0; i < active; i++) {
            SX3Critter* c = flock->m_critters.m_data[i];
            g_critterByX[n] = c;
            g_critterByZ[n] = c;
            n++;
        }
    }
    g_critterCount = n;
    qsort(g_critterByX, n, 4, SX3CritterFlockManager_CompareX);
    qsort(g_critterByZ, g_critterCount, 4, SX3CritterFlockManager_CompareZ);
    s32 count = g_critterCount;
    for (s32 i = 0; i < count; i++) {
        g_critterByX[i]->m_xIndex = i;
        g_critterByZ[i]->m_zIndex = i;
    }
}

// ---- neighbours -------------------------------------------------------------------------------------
// Collects up to g_critterMaxNeighbours neighbours. Mode 1 (default) walks out
// from the critter's place in the x list marking critters within `range`
// (integer distances), then in the z list taking the marked ones within range;
// mode 0 takes the critters of the whole x list within `range` in z and keeps
// the nearest in z.
// (64 list entries: the unpoked ones are NULL critters read through page 0, which
// reaches the 60-candidate limit.)
// PON_FIXTURE nb: poke=0x002D4CF4:{0|0|1|1} poke=0x002D4C54:{0|2|2|3|10} poke=0x0030A02C:{0|1|3|4|4|4|64|64} poke=0x0030A030:int
// PON_FIXTURE nb: poke=0x4F000108:{0|1|2|3} poke=0x4F00010C:{0|1|2|3} poke=0x4F000198:0x4D800000 poke=0x4F0001A0:0
// PON_FIXTURE nb: poke=0x00307BB0:0x4C000000 poke=0x00307BB4:0x4F000100 poke=0x00307BB8:0x4C100000 poke=0x00307BBC:0x4C200000
// PON_FIXTURE nb: poke=0x00308FB8:0x4C100000 poke=0x00308FBC:0x4C000000 poke=0x00308FC0:0x4F000100 poke=0x00308FC4:0x4C200000
// PON_FIXTURE nb: poke=0x4F000110:{0|0x41200000} poke=0x4F000118:{0|0x41200000}
// PON_FIXTURE nb: poke=0x4C000010:{0|0x42C80000|0x461C4000} poke=0x4C000018:{0|0|0x42C80000|0x7FC00000}
// PON_FIXTURE nb: poke=0x4C100010:{0|0x42480000|0x461C4000} poke=0x4C100018:{0|0|0xC2C80000|0x461C4000}
// PON_FIXTURE nb: poke=0x4C200010:{0|0x43160000} poke=0x4C200018:{0|0|0x41200000|0xC6000000}
// PON_FIXTURE nb: poke=0x4C000004:{0|-1} poke=0x4C100004:{0|-1} poke=0x4C200004:{0|-1}
// PON_TEST: conv=thiscall args={0x43160000|0x43160000|0x42C80000|0x41200000|0x7FC00000} ret=void seeds=512 use=nb execute=0x001F9907,0x001FADC0,0x000BCB6D
PON_FUNC(0x000BCC62) void SX3Critter::GatherNeighbours(f32 range) {
    s32 xi = m_xIndex;
    s32 zi = m_zIndex;
    g_critterNeighbourRange = range;
    m_neighbours.m_count = 0;
    s32 found = 0;
    if (g_critterNeighbourMode != 0) {
        g_critterPass++;
        s32 lo = xi - 1;
        s32 hi = xi + 1;
        s32 marked = 0;
        s32 done = 0;
        while (marked < g_critterMaxNeighbours && done == 0) {
            done = 1;
            if (lo >= 0 && abs((s32)(g_critterByX[lo]->m_pos.x - m_pos.x)) < (s32)range) {
                SX3Critter* c = g_critterByX[lo];
                done = 0;
                lo--;
                marked++;
                c->m_pass = g_critterPass;
            }
            if (hi < g_critterCount && abs((s32)(g_critterByX[hi]->m_pos.x - m_pos.x)) < (s32)range &&
                hi < g_critterCount) {
                SX3Critter* c = g_critterByX[hi];
                hi++;
                done = 0;
                marked++;
                c->m_pass = g_critterPass;
            }
        }
        done = 0;
        lo = zi - 1;
        hi = zi + 1;
        while (found < g_critterMaxNeighbours && done == 0) {
            done = 1;
            if (lo >= 0 && abs((s32)(g_critterByZ[lo]->m_pos.z - m_pos.z)) < (s32)range) {
                SX3Critter* c = g_critterByZ[lo];
                if (c->m_pass == g_critterPass) {
                    m_neighbours.m_data[m_neighbours.m_count++] = c;
                    found++;
                    lo--;
                    done = 0;
                }
            }
            if (hi < g_critterCount && abs((s32)(g_critterByZ[hi]->m_pos.z - m_pos.z)) < (s32)range &&
                hi < g_critterCount) {
                SX3Critter* c = g_critterByZ[hi];
                if (c->m_pass == g_critterPass) {
                    m_neighbours.m_data[m_neighbours.m_count++] = c;
                    found++;
                    hi++;
                    done = 0;
                }
            }
        }
        return;
    }
    f32 z = m_pos.z;
    f32 zlo = z - range;
    f32 zhi = z + range;
    s32 n = 0;
    for (s32 i = xi - 1; i >= 0 && n < 60; i--) {
        SX3Critter* c = g_critterByX[i];
        if (this == c)
            continue;
        f32 cz = c->m_pos.z;
        if (zlo > cz || cz > zhi)
            continue;
        g_critterCandidates[n++] = c;
    }
    s32 count = g_critterCount;
    for (s32 i = xi + 1; i < count && n < 60; i++) {
        SX3Critter* c = g_critterByX[i];
        if (this == c)
            continue;
        f32 cz = c->m_pos.z;
        if (zlo > cz || cz > zhi)
            continue;
        g_critterCandidates[n++] = c;
    }
    if (n > g_critterMaxNeighbours) {
        g_critterSortZ = z;
        qsort(g_critterCandidates, n, 4, SX3CritterFlockManager_CompareDistZ);
        s32 max = g_critterMaxNeighbours;
        for (s32 i = 0; i < max; i++)
            m_neighbours.m_data[m_neighbours.m_count++] = g_critterCandidates[i];
    } else {
        for (s32 i = 0; i < n; i++)
            m_neighbours.m_data[m_neighbours.m_count++] = g_critterCandidates[i];
    }
}

// ---- SUArray<SX3CritterTarget> (SU_CommonFunctions.h) -------------------------------------------------
void SX3CritterTarget_Ctor_000BBE1F();   // the constructor's address for the iterator
PON_REF(0x000BBE1F, &SX3CritterTarget_Ctor_000BBE1F);

// PON_TEST: conv=thiscall args={0|1|42} ret=ptr stub=0x00046D5B:{0|0x4D000000|0x4D000000}
template <> PON_FUNC(0x000BCF4E) SUArray<SX3CritterTarget>::SUArray(s32 capacity) {
    m_count = 0;
    m_capacity = capacity;
    void* block = operator new(capacity * sizeof(SX3CritterTarget), SU_COMMONFUNCTIONS_FILE, 0x152);
    SX3CritterTarget* data = NULL;
    if (block != NULL) {
        VectorConstructorIterator_00011087(block, sizeof(SX3CritterTarget), capacity,
                                           (void*)&SX3CritterTarget_Ctor_000BBE1F);
        data = (SX3CritterTarget*)block;
    }
    m_data = data;
}

// PON_TEST: conv=thiscall args=int,int,int,int,int,int,int,int ret=void poke=0x4F000100:0x4D000000 poke=0x4F000108:{0|1|5}
// PON_TEST: deref=0x000BBDE8:0:32
template <> PON_FUNC(0x000BCFB3) void SUArray<SX3CritterTarget>::Add(SX3CritterTarget value) {
    m_data[m_count++] = value;
}

// ---- animation sets (3/3) ---------------------------------------------------------------------------
// Adds a transition animation (mode 3) from one animation to another and
// flags the animation it starts from.
// PON_TEST: conv=thiscall args={1|2},{2|3},int,int ret=void use=find execute=0x000BBE4A,0x000BB631,0x000BBE88
PON_FUNC(0x000BCFD0) void SX3CritterAnimSet::AddTransition(s32 from, s32 to, s32 anim, s32 frames) {
    Add(3, anim, frames, 1.0f);
    SX3CritterAnim* a = &m_anims[m_count - 1];
    a->m_from = from;
    a->m_to = to;
    Find(from)->m_hasTransition = 1;
}

// The built-in animation sets: kinds 4 and 5 (Smiths), 7, 0 (crows), 2 (rats) and 6.
// PON_TEST: ret=void execute=0x000BBE4A,0x000BB631,0x000BCFD0,0x000BBE88
PON_FUNC(0x000BD010) void SX3CritterFlockManager_InitAnimSets() {
    for (SX3CritterAnimSet* set = g_critterAnimSets; set < g_critterAnimSets + 8; set++) {
        set->m_count = 0;
        set->m_soundId = 0x47;
    }
    SX3CritterAnimSet* set = &g_critterAnimSets[4];
    set->m_soundId = 0x47;
    set->Add(0, 0x370E, 0x11, 1.0f);
    set->Add(2, 0x3611, 0x3C, 1.0f);
    set->Add(4, 0x3F7D, 0x14, 1.0f);
    set->AddTransition(0x370E, 0x3611, 0x3767, 10);
    set->AddTransition(0x3611, 0x370E, 0x3768, 10);
    set = &g_critterAnimSets[5];
    set->m_soundId = 0x47;
    set->Add(0, 0x370E, 0x11, 1.0f);
    set->Add(4, 0x3F7D, 0x14, 1.0f);
    set = &g_critterAnimSets[7];
    set->Add(2, 0x3A8C, 0, 1.0f);
    set->Add(2, 0x3A0E, 0, 1.0f);
    set = &g_critterAnimSets[0];
    set->m_soundId = 3;
    set->Add(0, 0x3370, 10, 1.0f);
    set = &g_critterAnimSets[2];
    set->m_soundId = 0xE1;
    set->Add(2, 0x3AB6, 0x28, 0.9f);
    set->Add(2, 0x3AB7, 0x2C, 0.1f);
    set->Add(0, 0x3AB8, 10, 1.0f);
    set = &g_critterAnimSets[6];
    set->Add(2, 0x3AB6, 0, 1.0f);
    set->Add(2, 0x3AB7, 0, 1.0f);
    set->Add(0, 0x3AB8, 0, 1.0f);
}

// ---- the critter (3/4) ----------------------------------------------------------------------------
// PON_FIXTURE ctor: poke=0x002D4C54:{0|10} execute=0x000BB555 stub=0x000BB7E8:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_TEST: conv=thiscall args={0|2|4},ptr,ptr ret=ptr use=ctor
PON_FUNC(0x000BD1C2) SX3Critter::SX3Critter(s32 kind, SX3CritterFlock* flock, const Vec3* pos)
    : m_neighbours(g_critterMaxNeighbours) {
    m_pass = 0;
    m_xIndex = 0;
    m_zIndex = 0;
    m_home = *pos;
    m_velocity = g_critterVec3Zero_0030BFC0;
    m_accel = g_critterVec3Zero_0030BFC0;
    m_goal = *pos;
    m_58 = g_critterVec3Zero_0030BFC0;
    m_64 = 0;
    m_target = NULL;
    m_70 = 1.0f;
    m_74 = 1.0f;
    m_flock = flock;
    m_targetDistance = 1000000.0f;
    m_forward = 1;
    m_pitch = 0.0f;
    m_heading = 0.0f;
    m_state = 1;
    m_kind = kind;
    m_nextAnim = -1;
    m_frame = -1;
    m_frameTime = 0.0f;
    m_wander = g_critterVec3Zero_0030BFC0;
    Vec3 tmp;
    Vec3* d = RandomDirection(&tmp);
    m_pos.x = d->x + pos->x;
    m_pos.y = d->y + pos->y;
    m_pos.z = d->z + pos->z;
}

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000BD37C) SX3Critter::~SX3Critter() {
    ;
}

// Starts the flock's first animation.
// PON_TEST: conv=thiscall ret=void poke=0x4F00018C:0x4E000000 poke=0x4E0000A8:int stub=0x000BC356:{0}
PON_FUNC(0x000BD390) void SX3Critter::StartAnim() {
    m_anim = m_flock->m_anims.m_anims[0];
    PlayAnim(m_anim.m_anim);
}

// The first target from `index` on (or back) whose type is not 0.
// PON_FIXTURE ft: poke=0x4F00018C:0x4E000000 poke=0x4E00009C:{0|1|2|3} poke=0x4E000094:0x4D000000
// PON_FIXTURE ft: poke=0x4D000018:{0|1} poke=0x4D000038:{0|2} poke=0x4D000058:{0|4}
// PON_TEST: conv=thiscall args={-1|0|1|2|3},{0|1|0x100} ret=ptr seeds=128 use=ft
PON_FUNC(0x000BD3B9) SX3CritterTarget* SX3Critter::FindTarget(s32 index, bool forward) {
    SX3CritterFlock* flock = m_flock;
    s32 count = flock->m_targets.m_count;
    for (s32 i = index; i >= 0 && i < count;) {
        SX3CritterTarget* t = &flock->m_targets.m_data[i];
        if (t->m_type != 0)
            return t;
        if (forward)
            i++;
        else
            i--;
    }
    return NULL;
}

// PON_TEST: conv=thiscall ret=void use=crow stub=0x000BCC62:{0} execute=0x000BBC24
PON_FUNC(0x000BD404) void SX3Critter::FindNeighbours() {
    GatherNeighbours(GetParams()->m_maxSpeed);
}

// Moves the critter one update: falling (state 4) under gravity; scattering
// away from the player (mode 10, within the scatter range: then state 4);
// walking straight to the target on the ground; or flocking (separation +
// cohesion + seek, normalised), braking near an actor target, Smiths circling
// the player inside 1.25 * the flee range (placed on its ring inside 0.75 *),
// damped and stopped in mode 11 and near mode-3 targets.
// PON_FIXTURE mv: use=crow poke=0x4F00018C:0x4E000000 poke=0x4F000190:{4|1|1|1} poke=0x4E000074:{10|3|3|11|2|0}
// PON_FIXTURE mv: poke=0x0030AB7C:{0|1} poke=0x0030AB74:float poke=0x4F000140:float poke=0x4F000144:float poke=0x4F000148:float
// PON_FIXTURE mv: poke=0x4F000128:float poke=0x4F00012C:float poke=0x4F000130:float poke=0x4F000110:float poke=0x4F000114:float poke=0x4F000118:float
// PON_FIXTURE mv: poke=0x002EEC54:0x40700000 poke=0x40700144:0x40800000 poke=0x408000CC:float poke=0x408000D0:float poke=0x408000D4:float
// PON_FIXTURE mv: poke=0x4E000060:{0|0x447A0000|0x7F000000} poke=0x4E00005C:float poke=0x4E00006C:{0|0|1} poke=0x4E000058:{0|0x44FA0000|0x7F000000}
// PON_FIXTURE mv: poke=0x4E000044:float poke=0x4F000168:{0|0x4D000000|0x4D000000} poke=0x4D000018:{2|2|1} poke=0x4D000014:{0x41200000|0x44FA0000}
// PON_FIXTURE mv: poke=0x4F000178:{0x41200000|0x447A0000|0x44FA0000|0x41C80000} poke=0x4F000194:{0|4|4|4} poke=0x4F0001FC:{0|2}
// PON_FIXTURE mv: stub=0x00019E36:f{0|100|1000|10000} stub=0x000BBB1A:f{0|1.5|0.25} stub=0x00047C7D:f{3|4.5}
// PON_FIXTURE mv: stub=0x0015790E:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_FIXTURE mv: stub=0x000BB9A4:{0x4C900000} poke=0x4C900000:float poke=0x4C900004:float poke=0x4C900008:float
// PON_FIXTURE mv: out=0x000BB9A4:0@0:float out=0x000BB9A4:0@4:float out=0x000BB9A4:0@8:float
// PON_FIXTURE mv: out=0x000BB71B:0@0:float out=0x000BB71B:0@4:float out=0x000BB71B:0@8:float
// PON_FIXTURE mv: out=0x000BC03C:0@0:float out=0x000BC03C:0@4:float out=0x000BC03C:0@8:float
// PON_FIXTURE mv: out=0x000BB879:0@0:float out=0x000BB879:0@4:float out=0x000BB879:0@8:float
// PON_FIXTURE mv: out=0x000BC1FE:0@0:float out=0x000BC1FE:0@4:float out=0x000BC1FE:0@8:float
// PON_FIXTURE mv: deref=0x00023E46:ecx:12 deref=0x00019E36:ecx:12 execute=0x000BBC24 poke=0x002D4D20:{0xBE99999A|0x7F000000}
// PON_TEST: conv=thiscall ret=void seeds=1536 use=mv
PON_FUNC(0x000BD41C) void SX3Critter::Move() {
    if (m_state == 4) {
        if (!(g_critterGravityInit & 1)) {
            g_critterGravityInit |= 1;
            g_critterGravity.x = 0.0f;
            g_critterGravity.y = -980.0f;
            g_critterGravity.z = 0.0f;
        }
        m_accel = g_critterGravity;
        f32 ft = g_critterFrameTime;
        m_velocity.z = m_accel.z * ft + m_velocity.z;
        m_velocity.y = m_accel.y * ft + m_velocity.y;
        f32 vx = m_accel.x * ft + m_velocity.x;
        m_velocity.x = vx;
        ft = g_critterFrameTime;
        f32 dy = m_velocity.y * ft;
        f32 px = vx * ft + m_pos.x;
        f32 dz = m_velocity.z * ft;
        f32 py = m_pos.y + dy;
        f32 pz = m_pos.z + dz;
        m_pos.x = px;
        m_pos.y = py;
        m_pos.z = pz;
        return;
    }
    if (m_flock->m_mode == 10) {
        CritterActor* player = g_critterGamePointers_002EEC54->m_player;
        Vec3 tmp;
        Vec3* p = GetPos(&tmp);
        Vec3 d;
        d.z = p->z - player->m_pos.z;
        d.x = p->x - player->m_pos.x;
        d.y = p->y - player->m_pos.y;
        f32 r = m_flock->m_scatterRange;
        f32 dist2 = d.x * d.x + d.z * d.z + d.y * d.y;
        f32 range2 = r * r;
        if (range2 > dist2) {
            d.Normalize_00023E46();
            x87 random = m_flock->m_random.FloatRange(g_critterScatterLift * 0.45f, g_critterScatterLift);
            d.y = (f32)(((x87)d.y + 0.35f) * random);
            d.Normalize_00023E46();
            f32 k = (1.0f - dist2 / range2) * m_flock->m_scatter;
            f32 ax = d.x * k;
            m_accel.x = ax;
            m_accel.z = d.z * k;
            m_accel.y = k * d.y;
            m_velocity.x = m_velocity.x + ax;
            m_velocity.y = m_accel.y + m_velocity.y;
            m_velocity.z = m_accel.z + m_velocity.z;
            f32 ft = g_critterFrameTime;
            f32 px = m_pos.x + ft * m_velocity.x;
            f32 py = m_pos.y + m_velocity.y * ft;
            f32 pz = m_pos.z + m_velocity.z * ft;
            m_pos.x = px;
            m_pos.y = py;
            m_pos.z = pz;
            SetState(4);
            return;
        }
    }
    UpdateTarget();
    if (m_flock->m_onGround && m_target != NULL) {
        Vec3 t;
        m_target->GetPos(&t);
        Vec3 p = m_pos;
        Vec3 d;
        d.x = t.x - p.x;
        d.y = t.y - p.y;
        d.z = t.z - p.z;
        Vec3 dir = d;
        dir.Normalize_00023E46();
        f32 len = (f32)Critter_Vec3Length_00019E36(&d);
        f32 step = g_critterFrameTime * GetParams()->m_18;
        f32 s = len;
        if (!(step > len))
            s = step;
        f32 vx = dir.x * s;
        m_velocity.x = vx;
        f32 vy = dir.y * s;
        m_velocity.y = vy;
        f32 vz = dir.z * s;
        m_velocity.z = vz;
        m_pos.x = vx + p.x;
        m_pos.y = vy + p.y;
        m_pos.z = vz + p.z;
        return;
    }
    FindNeighbours();
    Vec3 acc = g_critterVec3Zero_0030BFC0;
    Vec3 v;
    Separation(&v);
    acc.x = v.x + acc.x;
    acc.y = v.y + acc.y;
    acc.z = v.z + acc.z;
    Cohesion(&v);
    acc.x = v.x + acc.x;
    acc.y = v.y + acc.y;
    acc.z = v.z + acc.z;
    Seek(&v);
    acc.x = v.x + acc.x;
    acc.y = v.y + acc.y;
    acc.z = v.z + acc.z;
    acc.Normalize_00023E46();
    m_accel = acc;
    if (m_target != NULL && m_target->m_type == 2) {
        Vec3 tmp;
        Vec3* t = GetTargetPos(&tmp);
        Vec3 d;
        d.x = t->x - m_pos.x;
        d.y = t->y - m_pos.y;
        d.z = t->z - m_pos.z;
        d.Normalize_00023E46();
        f32 r = m_target->m_radius * 2.0f;
        f32 r2 = r * g_critterBrakeScale;
        if (r > m_targetDistance) {
            f32 vx = m_velocity.x - d.x;
            f32 vy = m_velocity.y - d.y;
            f32 vz = m_velocity.z - d.z;
            m_velocity.x = vx;
            m_velocity.y = vy;
            m_velocity.z = vz;
        } else if (r2 > m_targetDistance) {
            f32 dot = m_velocity.z * d.z + m_velocity.y * d.y + d.x * m_velocity.x;
            if (0.0f > dot)
                dot = 0.0f;
            f32 k = (1.0f - (m_targetDistance - r) / (r2 - r)) * dot;
            f32 bx = d.x * k;
            f32 by = d.y * k;
            f32 bz = d.z * k;
            f32 vy = m_velocity.y - by;
            f32 vx = m_velocity.x - bx;
            f32 vz = m_velocity.z - bz;
            m_velocity.x = vx;
            m_velocity.y = vy;
            m_velocity.z = vz;
        }
    }
    Vec3* vel = &m_velocity;
    if (m_kind == 4) {
        CritterActor* player = g_critterGamePointers_002EEC54->m_player;
        Vec3 tmp;
        Vec3* p = GetPos(&tmp);
        Vec3 d;
        d.y = p->y - player->m_pos.y;
        d.z = p->z - player->m_pos.z;
        d.x = p->x - player->m_pos.x;
        f32 inner = m_flock->m_fleeRange * g_smithInnerRing;
        f32 outer = m_flock->m_fleeRange * g_smithOuterRing;
        f32 dist2 = d.z * d.z + d.y * d.y + d.x * d.x;
        if (outer * outer > dist2) {
            f32 len = (f32)Critter_Vec3Length_00019E36(&d);
            *vel = d;
            vel->Normalize_00023E46();
            if ((x87)inner > (x87)len) {
                d.Normalize_00023E46();
                CritterActor* pl = g_critterGamePointers_002EEC54->m_player;
                f32 oy = d.y * inner;
                f32 ox = d.x * inner;
                f32 oz = d.z * inner;
                m_pos.x = ox + pl->m_pos.x;
                m_pos.y = pl->m_pos.y + oy;
                m_pos.z = pl->m_pos.z + oz;
            } else {
                d.Normalize_00023E46();
                Vec3 side;
                side.x = d.y * 0.0f - d.z;
                side.y = d.z * 0.0f - d.x * 0.0f;
                side.z = d.x - d.y * 0.0f;
                side.Normalize_00023E46();
                f32 sx, sy, sz;
                if (m_flock->m_mode == 3) {
                    Vec3 t;
                    GetTargetPos(&t);
                    d.x = t.x - m_pos.x;
                    d.y = t.y - m_pos.y;
                    d.z = t.z - m_pos.z;
                    d.Normalize_00023E46();
                    sz = side.z;
                    sy = side.y;
                    sx = side.x;
                    f32 dot = d.z * sz + d.y * sy + d.x * sx;
                    if (0.0f > dot) {
                        f32 dv = vel->z * sz + vel->y * sy + sx * vel->x;
                        if (g_smithTurnDot > dv) {
                            sx = sx * -1.0f;
                            sy = sy * -1.0f;
                            sz = sz * -1.0f;
                        }
                    }
                } else {
                    sz = side.z;
                    sy = side.y;
                    sx = side.x;
                }
                f32 k = g_smithCircleSpeed * g_critterFrameTime;
                f32 vz = sz * k + vel->z;
                f32 vy = sy * k + vel->y;
                f32 vx = vel->x + sx * k;
                vel->x = vx;
                vel->y = vy;
                vel->z = vz;
                vel->Normalize_00023E46();
                f32 speed = (f32)AnimSpeed();
                f32 s = 0.0f;
                if (m_anim.m_mode != 2)
                    s = speed;
                f32 ft = g_critterFrameTime;
                f32 px = vel->x * s * ft + m_pos.x;
                f32 py = m_pos.y + vel->y * s * ft;
                f32 pz = m_pos.z + vel->z * s * ft;
                m_pos.x = px;
                m_pos.y = py;
                m_pos.z = pz;
            }
            m_direction = *vel;
            return;
        }
    }
    f32 damping = m_flock->m_damping * g_critterDamping;
    vel->x = damping * vel->x;
    vel->y = vel->y * damping;
    vel->z = vel->z * damping;
    f32 ft = g_critterFrameTime;
    f32 vy = m_accel.y * ft + vel->y;
    f32 vz = m_accel.z * ft + vel->z;
    f32 vx = vel->x + m_accel.x * ft;
    vel->x = vx;
    vel->y = vy;
    vel->z = vz;
    vel->Normalize_00023E46();
    s32 mode = m_flock->m_mode;
    if (mode == 11) {
        *vel = g_critterVec3Zero_0030BFC0;
    } else if (mode == 3) {
        f32 stop2 = g_critterStopRange * g_critterStopRange;
        Vec3 tmp;
        Vec3* t = GetTargetPos(&tmp);
        f32 dz = m_pos.z - t->z;
        f32 dy = m_pos.y - t->y;
        f32 dx = m_pos.x - t->x;
        if (stop2 > dz * dz + dy * dy + dx * dx)
            *vel = g_critterVec3Zero_0030BFC0;
    }
    Vec3 dir = *vel;
    f32 s = (f32)(AnimSpeed() * g_critterFrameTime);
    f32 my = dir.y * s;
    f32 mx = s * dir.x;
    f32 mz = dir.z * s;
    if (m_anim.m_mode != 2) {
        f32 px = m_pos.x + mx;
        f32 py = m_pos.y + my;
        f32 pz = m_pos.z + mz;
        m_pos.x = px;
        m_pos.y = py;
        m_pos.z = pz;
    }
    m_direction = *vel;
}

// ---- the critter (4/4): updates ------------------------------------------------------------------
// Moves (when the frame's flags pass the update mask) and animates the
// critter, and tracks the critter nearest to the player this frame. Mode 9
// makes every critter fall.
// PON_FIXTURE upd: use=crow poke=0x4F00018C:0x4E000000 poke=0x4E000074:{9|1|3} poke=0x4F000190:{3|1|4}
// PON_FIXTURE upd: poke=0x002EEC54:0x40700000 poke=0x40700004:{0|1} poke=0x002D4D34:{0|1|0xFFFFFFFF} poke=0x40700144:0x40800000
// PON_FIXTURE upd: poke=0x408000CC:float poke=0x408000D0:float poke=0x408000D4:float poke=0x002D4C64:{0|0x4CBEBC20|0x7F000000}
// PON_FIXTURE upd: stub=0x0015790E:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_TEST: conv=thiscall ret=void seeds=128 use=upd
PON_FUNC(0x000BDEEA) void SX3Critter::Update() {
    g_critterAnimScale = 1.0f;
    if (m_flock->m_mode == 9)
        SetState(4);
    if (m_state == 3)
        return;
    if (g_critterGamePointers_002EEC54->m_frameFlags & g_critterUpdateMask)
        Move();
    g_critterUpdates++;
    Animate();
    CritterActor* player = g_critterGamePointers_002EEC54->m_player;
    Vec3 tmp;
    Vec3* p = GetPos(&tmp);
    f32 dx = p->x - player->m_pos.x;
    f32 dy = p->y - player->m_pos.y;
    f32 dz = p->z - player->m_pos.z;
    f32 dist2 = dz * dz + dx * dx + dy * dy;
    g_critterLastDistSq = dist2;
    if (g_critterClosestDistSq > dist2) {
        g_critterClosestDistSq = dist2;
        g_critterClosest = this;
    }
}

// Crows flap at double speed climbing faster than 0.3, at half speed diving.
// PON_TEST: conv=thiscall ret=void seeds=64 use=crow stub=0x000BDEEA:{0} poke=0x4F00012C:{0|0x3F000000|0xBF000000|0x3E99999A|0xBE99999A|0x7FC00000}
PON_FUNC(0x000BDFC1) void SX3Critter_Crow::Update() {
    SX3Critter::Update();
    f32 vy = m_velocity.y;
    f32 scale;
    if (vy > g_crowClimbSpeed)
        scale = 2.0f;
    else if (0.0f - g_crowClimbSpeed > vy)
        scale = 0.5f;
    else
        scale = 1.0f;
    g_critterAnimScale = scale;
    UpdateMatrix();
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr stub=0x000BD1C2:this
PON_FUNC(0x000BE014) SX3Critter_Rat::SX3Critter_Rat(SX3CritterFlock* flock, const Vec3* pos)
    : SX3Critter(2, flock, pos) {
    m_state = 0;
    m_ground = pos->y;
}

// (The original copies m_pos onto itself after the update; no effect.)
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002895DC stub=0x000BDEEA:{0}
PON_FUNC(0x000BE059) void SX3Critter_Rat::Update() {
    SX3Critter::Update();
    UpdateMatrix();
}

// PON_TEST: conv=thiscall args=ptr,ptr,{4|5} ret=ptr stub=0x000BD1C2:this
PON_FUNC(0x000BE07B) SX3Critter_Smith::SX3Critter_Smith(SX3CritterFlock* flock, const Vec3* pos, s32 kind)
    : SX3Critter(kind, flock, pos) {
    m_state = 0;
    m_ground = pos->y;
}

// Falling Smiths (state 4, or flock mode 10) drop until the height map's
// ground stops them; others stay on the map (x/z clamped, at its height when
// inside) or keep their height on the ground. Then the animation follows the
// speed: mode 0 fast, mode 1 slow, else a weighted moving one.
// PON_FIXTURE smu: poke=0x4F000100:0x00289608 stub=0x000BDEEA:{0} poke=0x4F00018C:0x4E000000 poke=0x4F000190:{4|0|0}
// PON_FIXTURE smu: poke=0x4E000074:{10|3|1} poke=0x4E00006C:{0|0|1} poke=0x0030A014:{0|0x4C000000|0x4C000000}
// PON_FIXTURE smu: poke=0x4C000104:{0|0x447A0000} poke=0x4C00010C:{0|0xC47A0000} poke=0x4C000110:{0x44FA0000|0x45FA0000} poke=0x4C000118:{0x44FA0000|0x7FC00000}
// PON_FIXTURE smu: poke=0x4F000110:{0|0|0|0x44960000|0xC4960000} poke=0x4F000118:{0|0|0|0x44960000|0xC4960000} poke=0x4F000220:float
// PON_FIXTURE smu: poke=0x4F000128:float poke=0x4F00012C:float poke=0x4F000130:float poke=0x4E00003C:float poke=0x4E000040:float
// PON_FIXTURE smu: stub=0x000C04C6:f{0|-100|250.5|1e9} execute=0x000C0243
// PON_TEST: conv=thiscall ret=void seeds=256 use=smu deref=0x000C04C6:0:12 deref=0x000C0243:0:12
PON_FUNC(0x000BE0C1) void SX3Critter_Smith::Update() {
    SX3Critter::Update();
    if (m_state == 4 || m_flock->m_mode == 10) {
        m_ground = m_velocity.y * g_critterFrameTime + m_ground;
        if (g_critterHeightMap != NULL) {
            Vec3 p = m_pos;
            f32 h = (f32)g_critterHeightMap->GetHeight(&p, false);
            if ((x87)h >= (x87)m_ground) {
                m_ground = h;
                SetState(0);
                m_velocity = g_critterVec3Zero_0030BFC0;
                m_accel = g_critterVec3Zero_0030BFC0;
            }
        }
    } else {
        SX3HeightMap* map = g_critterHeightMap;
        if (map == NULL) {
            if (m_flock->m_onGround)
                m_ground = m_pos.y;
        } else if (m_flock->m_onGround) {
            m_ground = m_pos.y;
        } else {
            Vec3 p = m_pos;
            if (map->Contains(&p))
                m_ground = (f32)g_critterHeightMap->GetHeight(&p, false);
            map = g_critterHeightMap;
            f32 hx = map->m_range.x * 0.5f;
            f32 xhi = hx + map->m_pos.x;
            f32 xlo = map->m_pos.x - hx;
            f32 x = p.x;
            if (xlo > x)
                x = xlo;
            if (x > xhi)
                x = xhi;
            f32 ground = m_ground;
            f32 hz = map->m_range.z * 0.5f;
            f32 zhi = hz + map->m_pos.z;
            f32 zlo = map->m_pos.z - hz;
            f32 z = zlo;
            if (!(zlo > p.z))
                z = p.z;
            if (z > zhi)
                z = zhi;
            m_pos.x = x;
            m_pos.y = ground;
            m_pos.z = z;
        }
    }
    UpdateMatrix();
    f32 v2 = m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y + m_velocity.z * m_velocity.z;
    SX3CritterFlock* flock = m_flock;
    f32 fast = flock->m_fastSpeed;
    f32 slow = flock->m_slowSpeed;
    SX3CritterAnim* a;
    if (v2 > fast * fast)
        a = flock->m_anims.FindMode(0);
    else if (v2 > slow * slow)
        a = flock->m_anims.FindMode(1);
    else
        a = m_flock->m_anims.PickWeighted((f32)flock->m_random.FloatRange(0.0f, 1.0f));
    if (a != NULL)
        m_nextAnim = a->m_anim;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr stub=0x000BE07B:this
PON_FUNC(0x000BE353) SX3Critter_Smithling::SX3Critter_Smithling(SX3CritterFlock* flock, const Vec3* pos)
    : SX3Critter_Smith(flock, pos, 5) {
    m_brp = -1;
    m_actor = NULL;
    m_attach = *pos;
    m_state = 0;
}

// A Smithling sitting on a hardpoint follows it; one moving there (m_moveTime)
// slides its offset towards the goal; one that arrived records its offset in
// the hardpoint's frame.
// Critter_HardpointToWorld returns the point through its ESI result pointer
// (/GL custom convention): out=...:esi writes it (docs/findings/SX3Critters.md).
// PON_FIXTURE sl: poke=0x4F000100:0x00289634 stub=0x000BDEEA:{0} poke=0x4F00018C:0x4E000000 poke=0x4F000224:{-1|0|3}
// PON_FIXTURE sl: out=0x000BDEEA:ecx@0x124:{-1|0|3}
// PON_FIXTURE sl: out=0x000BB581:esi@0:float out=0x000BB581:esi@4:float out=0x000BB581:esi@8:float
// PON_FIXTURE sl: poke=0x4F00022C:{0|0x40400000} poke=0x4F000168:0x4D000000 poke=0x4D000000:0x40500000
// PON_FIXTURE sl: poke=0x4F000228:{0|0x3F800000|0x41200000|0xBF800000} poke=0x4F000230:float poke=0x4F000234:float poke=0x4F000238:float
// PON_FIXTURE sl: poke=0x4F00023C:float poke=0x4F000240:float poke=0x4F000244:float
// PON_FIXTURE sl: poke=0x002EEC5C:0x4C800000 poke=0x4C8002B0:{0x3F800000|0x41200000|0x3E800000|0x7FC00000} poke=0x002EECA4:{0x3F800000|0x40000000}
// PON_FIXTURE sl: poke=0x4E00003C:float poke=0x4E000040:float poke=0x4F000128:float poke=0x4F00012C:float poke=0x4F000130:float
// PON_FIXTURE sl: stub=0x000BB5D5:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float
// PON_FIXTURE sl: stub=0x00011030:f{0|10|25.5} deref=0x00023E46:ecx:12
// PON_TEST: conv=thiscall ret=void seeds=256 use=sl
PON_FUNC(0x000BE3B3) void SX3Critter_Smithling::Update() {
    if (m_brp >= 0) {
        CritterActor* actor = m_actor;
        if (actor == NULL)
            actor = m_target->m_actor;
        Vec3 p;
        Critter_HardpointToWorld(&p, actor, m_brp, &m_attach);
        m_pos.x = p.x;
        m_pos.y = p.y;
        m_pos.z = p.z;
    }
    SX3Critter::Update();
    UpdateMatrix();
    f32 v2 = m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y + m_velocity.z * m_velocity.z;
    SX3CritterFlock* flock = m_flock;
    f32 fast = flock->m_fastSpeed;
    f32 slow = flock->m_slowSpeed;
    SX3CritterAnim* a;
    if (v2 > fast * fast)
        a = flock->m_anims.FindMode(0);
    else if (v2 > slow * slow)
        a = flock->m_anims.FindMode(1);
    else
        a = m_flock->m_anims.PickWeighted((f32)flock->m_random.FloatRange(0.0f, 1.0f));
    if (a != NULL)
        m_nextAnim = a->m_anim;
    if (m_brp < 0)
        return;
    CritterActor* actor = m_actor;
    if (actor == NULL)
        actor = m_target->m_actor;
    if (m_moveTime > 0.0f) {
        f32 dist = (f32)Critter_Vec3Distance_00011030(&m_attach, &m_attachGoal);
        Vec3 d;
        d.x = m_attachGoal.x - m_attach.x;
        d.y = m_attachGoal.y - m_attach.y;
        d.z = m_attachGoal.z - m_attach.z;
        d.Normalize_00023E46();
        f32 step = dist / m_moveTime;
        m_attach.x = d.x * step + m_attach.x;
        m_attach.y = m_attach.y + d.y * step;
        m_attach.z = m_attach.z + d.z * step;
        f32 frames = g_critterViewport_002EEC5C->m_2B0 / g_critterFrameRate_002EECA4;
        f32 c = 0.5f;
        if (!(0.5f > frames)) {
            c = frames;
            if (frames > 2.0f)
                c = 2.0f;
        }
        m_moveTime = m_moveTime - c;
    } else {
        Vec3 p;
        Vec3* r = Critter_WorldToHardpoint(&p, actor, m_brp, &m_pos);
        m_attach.x = r->x;
        m_attach.y = r->y;
        m_attach.z = r->z;
    }
}

// ---- the flock (2/3) --------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr stub=0x000A8F5E:this stub=0x000BCF4E:this stub=0x000BBE27:this
PON_FUNC(0x000BE5F2) SX3CritterFlock::SX3CritterFlock(const Vec3* pos)
    : m_critters(0x3EA), m_targets(0x2A) {
    m_centre = g_critterVec3Zero_0030BFC0;
    m_pos = *pos;
    m_home = *pos;
    m_slowSpeed = 0.25f;
    m_38 = 90.0f;
    m_spawnRate = 1000000.0f;
    m_spread = 0.0f;
    m_30 = 0.0f;
    m_fastSpeed = 1.0f;
    m_damping = 1.0f;
    m_spawnTime = 0.0f;
    m_active = 0;
    m_54 = 1.0f;
    m_fleeRange = 600.0f;
    m_scatter = 0.0f;
    m_scatterRange = 0.0f;
    m_separationWeight = 1.0f;
    m_cohesionWeight = 1.0f;
    m_onGround = 0;
    m_6D = 0;
    m_random.m_seed = 0x5287;
    m_mode = 5;
    m_prevMode = 5;
    m_7C = 0;
    m_marker = NULL;
    m_draw = NULL;
    m_hidden = 0;
    m_time = 0.0f;
    m_soundTime = 0.0f;
}

// Deletes the critters (through their virtual destructors) and the arrays.
// PON_TEST: conv=thiscall ret=void poke=0x4F000190:{0|1|2|3} poke=0x4F000188:0x4D000000
// PON_TEST: poke=0x4D000000:{0|0x4C000000} poke=0x4D000004:0x4C100000 poke=0x4D000008:{0|0x4C200000}
// PON_TEST: poke=0x4C000000:0x002896B8 poke=0x4C100000:0x002895DC poke=0x4C200000:0x00289608
PON_FUNC(0x000BE74B) SX3CritterFlock::~SX3CritterFlock() {
    s32 count = m_critters.m_count;
    for (s32 i = 0; i < count; i++) {
        SX3Critter* c = m_critters.m_data[i];
        if (c != NULL)
            delete c;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F00019C:{0|3} deref=0x000BCFB3:0:32 execute=0x000BBDE8
PON_FUNC(0x000BE7B8) void SX3CritterFlock::AddTarget(SX3CritterTarget& target) {
    target.m_index = m_targets.m_count;
    m_targets.Add(target);
}

// Switches the point target at `pos` on or off, adding it (up to 40 targets).
// PON_FIXTURE stp: poke=0x4F00019C:{0|1|2|39|40} poke=0x4F000194:0x4D000000 stub=0x0008328E:{0|0|1}
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100},float ret=void seeds=64 use=stp execute=0x000BB7AD deref=0x000BE7B8:0:32
PON_FUNC(0x000BE7E2) void SX3CritterFlock::SetTargetPoint(const Vec3* pos, bool on, f32 radius) {
    s32 count = m_targets.m_count;
    for (s32 i = 0; i < count; i++) {
        if (Critter_Vec3IsNear_0008328E(pos, &m_targets.m_data[i].m_pos)) {
            m_targets.m_data[i].m_type = on;
            return;
        }
    }
    if (count >= 40)
        return;
    SX3CritterTarget t;
    t.m_pos = *pos;
    t.m_type = on;
    t.m_radius = radius;
    AddTarget(t);
}

// PON_FIXTURE sta: poke=0x4F00019C:{0|1|2|39|40} poke=0x4F000194:0x4D000000 poke=0x4D000000:{0x40100100|0} poke=0x4D000020:{0x40100100|1}
// PON_TEST: conv=thiscall args=0x40100100,float,{0|1|0x100} ret=void seeds=64 use=sta execute=0x000BB7AD deref=0x000BE7B8:0:32
PON_FUNC(0x000BE88E) void SX3CritterFlock::SetTargetActor(CritterActor* actor, f32 radius, bool on) {
    s32 count = m_targets.m_count;
    for (s32 i = 0; i < count; i++) {
        if (m_targets.m_data[i].m_actor == actor) {
            if (on) {
                m_targets.m_data[i].m_radius = radius;
                m_targets.m_data[i].m_type = 2;
            } else {
                m_targets.m_data[i].m_type = 0;
            }
            return;
        }
    }
    if (count >= 40)
        return;
    SX3CritterTarget t;
    t.m_actor = actor;
    t.m_radius = radius;
    t.m_type = on ? 2 : 0;
    AddTarget(t);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00019C:{0|1|2|3} poke=0x4F000194:0x4D000000 poke=0x4D000018:{0|2} poke=0x4D000038:{1|2} poke=0x4D000058:2
PON_FUNC(0x000BE926) SX3CritterTarget* SX3CritterFlock::FindActorTarget() {
    for (s32 i = 0; i < m_targets.m_count; i++) {
        if (m_targets.m_data[i].m_type == 2)
            return &m_targets.m_data[i];
    }
    return NULL;
}

// Switches the target on one of an actor's hardpoints on or off. Original
// quirk: the radius argument is ignored (the global 300 is used).
// PON_FIXTURE sbrp: poke=0x4F00019C:{0|1|2|39|40} poke=0x4F000194:0x4D000000 poke=0x4D000000:{0x40100100|0} poke=0x4D000010:{3|5}
// PON_FIXTURE sbrp: poke=0x4D000020:{0x40100100|1} poke=0x4D000030:{3|7} stub=0x000AF112:{0|1|1} poke=0x40100244:0x40400000
// PON_TEST: conv=thiscall args=0x40100100,{3|5},float,{0|1|0x100} ret=void seeds=96 use=sbrp execute=0x000BB7AD deref=0x000BE7B8:0:32
PON_FUNC(0x000BE94B) void SX3CritterFlock::SetTargetBRP(CritterActor* actor, s32 brp, f32, bool on) {
    if (actor->FindHardpoint(brp) == NULL) {
        RimTrace("SX3CritterFlock::SetTargetBRP() - actor %s is missing brp ID: %d\n", actor->m_header->m_name, brp);
        return;
    }
    s32 count = m_targets.m_count;
    for (s32 i = 0; i < count; i = i + 1, count = m_targets.m_count) {
        SX3CritterTarget* t = &m_targets.m_data[i];
        if (actor == t->m_actor && brp == t->m_brp) {
            if (on) {
                m_targets.m_data[i].m_brp = brp;
                m_targets.m_data[i].m_type = 4;
                m_targets.m_data[i].m_radius = g_critterBRPRadius;
            } else {
                t->m_type = 0;
            }
            return;
        }
    }
    if (count >= 40)
        return;
    SX3CritterTarget t;
    t.m_actor = actor;
    t.m_brp = brp;
    t.m_radius = g_critterBRPRadius;
    t.m_type = on ? 4 : 0;
    AddTarget(t);
}

// Every hardpoint of a group (the attachment code's tables).
// PON_TEST: conv=thiscall args=ptr,int,float,{0|1} ret=void stub=0x000BB2B0:{0|1|3}
PON_FUNC(0x000BEA30) void SX3CritterFlock::SetTargetBRPGroup(CritterActor* actor, s32 group, f32 radius, bool on) {
    s32 count = Attach_GroupSize_000BB2B0(group);
    for (s32 i = 0; i < count; i++)
        SetTargetBRP(actor, Attach_GroupBRP_000BB300(group, i), radius, on);
}

// Mode 3 activates every critter with a fresh wander direction. Modes 9 and
// 10 (temporary) are not remembered as the previous mode.
// PON_TEST: conv=thiscall args={0|3|9|10} ret=void poke=0x4F000174:{1|9|10} poke=0x4F000190:{0|1|2} poke=0x4F000188:0x4D000000
PON_FUNC(0x000BEA75) void SX3CritterFlock::SetMode(s32 mode) {
    if (m_mode != 9 && m_mode != 10)
        m_prevMode = m_mode;
    if (mode == 3) {
        s32 count = m_critters.m_count;
        m_active = count;
        for (s32 i = 0; i < count; i++)
            m_critters.m_data[i]->PickWanderDirection();
    }
    m_mode = mode;
}

// PON_TEST: conv=thiscall args=float,float ret=void stub=0x000BEA75:{0}
PON_FUNC(0x000BEAC0) void SX3CritterFlock::Scatter(f32 strength, f32 range) {
    m_scatter = strength;
    m_scatterRange = range;
    SetMode(10);
}

// PON_TEST: conv=thiscall args=int,float ret=void stub=0x000BBE88:{0x4D000000}
PON_FUNC(0x000BEAE0) void SX3CritterFlock::SetAnimWeight(s32 anim, f32 weight) {
    m_anims.Find(anim)->m_weight = weight;
}

// ---- the manager (3/3) ------------------------------------------------------------------------------
// Resets the animation sets and deletes every instance drawer, flock and the height map.
// PON_FIXTURE sd: poke=0x0030A000:{0|1|2} poke=0x00309FB8:{0|0x4C000000} poke=0x00309FBC:0x4C100000
// PON_FIXTURE sd: poke=0x4C000000:0x002AD3E8 poke=0x4C100000:0x002AD3E8 poke=0x0030A014:{0|0x4C200000} poke=0x4C200000:0x002897C0
// PON_FIXTURE sd: poke=0x00308BB0:{0|0x4E000000} poke=0x00308FAC:{0|0x4E000000}
// PON_TEST: ret=void use=sd stub=0x000BD010:{0}
PON_FUNC(0x000BEAFD) void SX3CritterFlockManager_Shutdown() {
    SX3CritterFlockManager_InitAnimSets();
    for (s32 i = 0; i < g_critterDrawCount; i++) {
        SX3CritterAnimSink* draw = g_critterDraws[i];
        if (draw != NULL)
            delete draw;
        g_critterDraws[i] = NULL;
    }
    g_critterDrawCount = 0;
    for (SX3CritterFlock** f = g_critterFlocks; f < g_critterFlocks + 256; f++) {
        if (*f != NULL)
            Critter_SafeDelete_00114D44(f);
        *f = NULL;
    }
    SX3HeightMap* map = g_critterHeightMap;
    g_critterFlockCount = 0;
    if (map != NULL)
        delete map;
    g_critterHeightMap = NULL;
}

// Script entry points (cdecl) on a flock by id.
// PON_FIXTURE fl: poke=0x00308BB0:{0|0x4E000000} poke=0x00308BC4:{0|0x4E000000}
// PON_TEST: args={0|5},ptr,{0|1|0x100},float ret=void use=fl
PON_FUNC(0x000BEB72) void SX3CritterFlockManager_SetTargetPoint(s32 id, const Vec3* pos, bool on, f32 radius) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetTargetPoint(pos, on, radius);
}

// PON_TEST: args={0|5},ptr,float ret=void use=fl
PON_FUNC(0x000BEB9B) void SX3CritterFlockManager_SetTargetActor(s32 id, CritterActor* actor, f32 radius) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetTargetActor(actor, radius, true);
}

// PON_TEST: args={0|5},ptr,int,float,{0|1|0x100} ret=void use=fl
PON_FUNC(0x000BEBC2) void SX3CritterFlockManager_SetTargetBRP(s32 id, CritterActor* actor, s32 brp, f32 radius, bool on) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetTargetBRP(actor, brp, radius, on);
}

// PON_TEST: args={0|5},ptr,int,float,{0|1|0x100} ret=void use=fl
PON_FUNC(0x000BEBEE) void SX3CritterFlockManager_SetTargetBRPGroup(s32 id, CritterActor* actor, s32 group, f32 radius, bool on) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetTargetBRPGroup(actor, group, radius, on);
}

// PON_TEST: args={0|5},int ret=void use=fl
PON_FUNC(0x000BEC1A) void SX3CritterFlockManager_SetMode(s32 id, s32 mode) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetMode(mode);
}

// PON_TEST: args={0|5},int,float ret=void use=fl
PON_FUNC(0x000BEC37) void SX3CritterFlockManager_SetAnimWeight(s32 id, s32 anim, f32 weight) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->SetAnimWeight(anim, weight);
}

// PON_TEST: args={0|5},float,float ret=void use=fl
PON_FUNC(0x000BEC5C) void SX3CritterFlockManager_Scatter(s32 id, f32 strength, f32 range) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, true);
    if (flock != NULL)
        flock->Scatter(strength, range);
}

// PON_TEST: args={0|3|7},int,int,int,int ret=void
PON_FUNC(0x000BEC86) void SX3CritterFlockManager_AddTransition(s32 kind, s32 from, s32 to, s32 anim, s32 frames) {
    g_critterAnimSets[kind].AddTransition(from, to, anim, frames);
}

// ---- constructors, destructors, target walking ---------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr stub=0x000BD1C2:this
PON_FUNC(0x000BECAB) SX3Critter_Crow::SX3Critter_Crow(SX3CritterFlock* flock, const Vec3* pos)
    : SX3Critter(0, flock, pos) {
}

// Slot 0 of the SX3Critter vftable (compiler-generated; written out).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x000BECC9) void* __thiscall SX3Critter_ScalarDeletingDtor(SX3Critter* self, u32 flags) {
    self->SX3Critter::~SX3Critter();
    if (flags & 1)
        operator delete(self);
    return self;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00018C:0x4E000000 poke=0x4E00009C:{0|1|3} stub=0x000BD3B9:{0|0x4D000000}
PON_FUNC(0x000BECE5) SX3CritterTarget* SX3Critter::LastTarget() {
    return FindTarget(m_flock->m_targets.m_count - 1, false);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000168:{0|0x4D000000} poke=0x4D00001C:int stub=0x000BD3B9:{0|0x4D000000}
PON_FUNC(0x000BECFB) SX3CritterTarget* SX3Critter::NextTarget() {
    if (m_target == NULL)
        return NULL;
    return FindTarget(m_target->m_index + 1, true);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000168:{0|0x4D000000} poke=0x4D00001C:int stub=0x000BD3B9:{0|0x4D000000}
PON_FUNC(0x000BED10) SX3CritterTarget* SX3Critter::PrevTarget() {
    if (m_target == NULL)
        return NULL;
    return FindTarget(m_target->m_index - 1, false);
}

// Picks the next target when the current one is reached, by flock mode:
// 4/8 forwards then stay on the last, 5 forwards then wrap, 6 forwards then
// jump home and wrap, 7 back and forth; modes 2 and 3 always target the
// first. Then measures the distance to it.
// PON_FIXTURE ut: poke=0x4F00018C:0x4E000000 poke=0x4E000074:{2|3|4|5|6|7|8|1} poke=0x4F000168:{0|0x4D000000|0x4D000000}
// PON_FIXTURE ut: poke=0x4F00016C:{0|1} stub=0x000BD3B9:{0|0x4D000020|0x4D000040} stub=0x000BBFA3:{0|1|1}
// PON_FIXTURE ut: stub=0x000BECFB:{0|0x4D000040} stub=0x000BED10:{0|0x4D000060} stub=0x000BECE5:{0|0x4D000080}
// PON_FIXTURE ut: poke=0x4E00001C:float poke=0x4E000020:float poke=0x4E000024:float stub=0x00019E36:f{0|12.5}
// PON_FIXTURE ut: stub=0x000BB9A4:{0x4C800000} poke=0x4C800000:float poke=0x4C800004:float poke=0x4C800008:float deref=0x00019E36:ecx:12
// PON_TEST: conv=thiscall ret=void seeds=256 use=ut
PON_FUNC(0x000BED25) void SX3Critter::UpdateTarget() {
    s32 mode = m_flock->m_mode;
    if (mode == 5 || mode == 7 || mode == 4 || mode == 8 || mode == 6) {
        if (m_target == NULL) {
            m_target = FindTarget(0, true);
            if (m_target == NULL)
                goto measure;
        }
        if (AtTarget()) {
            switch (mode) {
            case 4:
            case 8:
                m_target = NextTarget();
                if (m_target == NULL)
                    m_target = LastTarget();
                break;
            case 5:
                m_target = NextTarget();
                if (m_target == NULL)
                    m_target = FindTarget(0, true);
                break;
            case 6:
                m_target = NextTarget();
                if (m_target == NULL) {
                    m_pos = m_flock->m_home;
                    m_target = FindTarget(0, true);
                }
                break;
            case 7: {
                u8 forward = m_forward;
                m_target = forward ? NextTarget() : PrevTarget();
                if (m_target == NULL && FindTarget(0, true) != NULL) {
                    m_forward = forward == 0;
                    if (m_forward)
                        m_target = FindTarget(0, true);
                    else
                        m_target = LastTarget();
                }
                break;
            }
            }
        }
    } else if (mode == 2 || mode == 3) {
        m_target = FindTarget(0, true);
    }
measure:
    Vec3 tmp;
    Vec3* t = GetTargetPos(&tmp);
    Vec3 d;
    d.x = t->x - m_pos.x;
    d.y = t->y - m_pos.y;
    d.z = t->z - m_pos.z;
    m_targetDistance = (f32)Critter_Vec3Length_00019E36(&d);
}

// Slot 0 of the four subclasses' vftables (one folded body).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x000BEEAB) void* __thiscall SX3Critter_Rat_ScalarDeletingDtor(SX3Critter_Rat* self, u32 flags) {
    self->SX3Critter_Rat::~SX3Critter_Rat();
    if (flags & 1)
        operator delete(self);
    return self;
}

// The subclasses' destructors (one folded body: the base destructor).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000BF26E) SX3Critter_Rat::~SX3Critter_Rat() {
}

// Slot 0 of the SX3CritterFlock vftable (compiler-generated; written out).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x000BF397) void* __thiscall SX3CritterFlock_ScalarDeletingDtor(SX3CritterFlock* self, u32 flags) {
    self->SX3CritterFlock::~SX3CritterFlock();
    if (flags & 1)
        operator delete(self);
    return self;
}

// ---- SX3Critter_Smith / SX3Critter_Smithling (2/2) ------------------------------------------------
// Smiths turn towards an actor target (or the player in mode 3 while idle and
// side-on: the dot test against -0.4 / -0.4 only passes at exactly -0.4, an
// original quirk) at the flock's turn rate, else along their velocity; a
// fast Smith turning by more than 100 degrees plays the take-off animation.
// PON_FIXTURE so: poke=0x4F000100:0x00289608 poke=0x4F00018C:0x4E000000 poke=0x4E000074:{3|11|1|3} poke=0x4F000168:{0|0x4D000000}
// PON_FIXTURE so: poke=0x4D000018:{2|1} poke=0x4F0001FC:{0|0|2} poke=0x4E000038:float poke=0x4E000040:float
// PON_FIXTURE so: poke=0x4F000128:float poke=0x4F00012C:float poke=0x4F000130:float poke=0x4F000180:{0|0x42340000|0xC3340000|0x43340000}
// PON_FIXTURE so: poke=0x002EEC54:0x40700000 poke=0x40700144:0x40800000 stub=0x000BE926:{0|0x4D000000}
// PON_FIXTURE so: stub=0x000680C7:f{0|90|-90|179|-120|45} stub=0x0015790E:{0x4C800000} stub=0x000BB9A4:{0x4C900000} stub=0x000BB71B:{0x4C900000}
// PON_FIXTURE so: stub=0x000BBEE8:{0|0x4D800000} deref=0x000680C7:ecx:12 deref=0x000BBABB:0:48
// PON_FIXTURE so: execute=0x0011012B,0x00112C3D,0x0011283D,0x00112885,0x001FA0A4,0x001F9FF4
// PON_TEST: conv=thiscall ret=void seeds=256 use=so
PON_FUNC(0x000BEEC7) void SX3Critter_Smith::UpdateOrientation() {
    Vec3 v = m_velocity;
    f32 heading = (f32)Critter_Vec3HeadingZ_000680C7(&v);
    s32 mode = m_flock->m_mode;
    u8 face = 0;
    if (m_target != NULL && m_target->m_type == 2) {
        face = 1;
    } else if (mode == 11) {
        SX3CritterTarget* t = m_flock->FindActorTarget();
        if (t == NULL)
            goto pick;
        m_target = t;
        face = 1;
    }
    if (mode == 3 && m_anim.m_mode == 0) {
        Vec3 tmp;
        Vec3* p = GetPos(&tmp);
        CritterActor* player = g_critterGamePointers_002EEC54->m_player;
        Vec3 d;
        d.x = player->m_pos.x - p->x;
        d.y = player->m_pos.y - p->y;
        d.z = player->m_pos.z - p->z;
        d.Normalize_00023E46();
        Vec3 vel = m_velocity;
        vel.Normalize_00023E46();
        f32 dot = vel.z * d.z + vel.y * d.y + vel.x * d.x;
        if (g_smithFaceMin > dot || dot > g_smithFaceMax)
            face = 0;
    }
pick:
    Vec3 pos = m_pos;
    f32 h2;
    if (face) {
        SX3CritterTarget* t = m_flock->FindActorTarget();
        Vec3 tmp;
        Vec3* tp;
        if (t != NULL && mode == 3)
            tp = t->GetPos(&tmp);
        else
            tp = GetTargetPos(&tmp);
        Vec3 d;
        d.x = tp->x - pos.x;
        d.y = tp->y - pos.y;
        d.z = tp->z - pos.z;
        d.Normalize_00023E46();
        Vec3 c = d;
        h2 = (f32)Critter_Vec3HeadingZ_000680C7(&c);
        f32 diff = heading - h2;
        f32 adiff = diff >= 0.0f ? diff : 0.0f - diff;
        if (adiff > 100.0f) {
            f32 sp2 = m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y + m_velocity.z * m_velocity.z;
            SX3CritterFlock* flock = m_flock;
            f32 slow = flock->m_slowSpeed;
            if (sp2 > slow * slow) {
                SX3CritterAnim* a = flock->m_anims.FindMode(4);
                if (a != NULL)
                    m_nextAnim = a->m_anim;
            }
        }
    } else {
        Vec3 vel = m_velocity;
        vel.Normalize_00023E46();
        Vec3 c = vel;
        h2 = (f32)Critter_Vec3HeadingZ_000680C7(&c);
    }
    f32 cur = m_heading;
    f32 rate = m_flock->m_38;
    f32 delta = h2 - cur;
    bool decrease;
    if (delta >= 0.0f)
        decrease = !(180.0f > delta);
    else
        decrease = 180.0f > 0.0f - delta;
    f32 h;
    if (decrease) {
        f32 c = cur - rate * g_critterFrameTime;
        h = c > h2 ? c : h2;
    } else {
        f32 c = rate * g_critterFrameTime + cur;
        h = h2 > c ? c : h2;
    }
    m_heading = h;
    Quat q(&g_critterAxisY_002D6FC8, h * -0.01745329238474369f);
    Quat r = q;
    CritterMat4 m(g_mat4Identity);
    r.ToMatrix(&m);
    SetMatrix(&m, 1);
}

// A Smithling switching targets: between two hardpoint targets it re-expresses
// its offset (free: its position) in the new hardpoint's frame; leaving a
// hardpoint for another kind of target it drops off at its world position.
// Original quirk: switching hardpoints transforms the old offset with the
// world-to-hardpoint matrix of the old hardpoint before placing it on the new one.
// PON_FIXTURE su: poke=0x4F000100:0x00289634 poke=0x4F00022C:{0|0|0x40500000} poke=0x4F000224:{-1|0|3}
// PON_FIXTURE su: poke=0x4F000168:{0|0x4D000000|0x4D000020} stub=0x000BED25:{0} out=0x000BED25:ecx@0x68:{0|0x4D000000|0x4D000020|0x4D000040}
// The hardpoint transforms return their point through the ESI result pointer
// (/GL custom convention): out=...:esi writes it, deref=...:3 compares the point
// passed in (a local copy, or the first transform's result).
// PON_FIXTURE su: poke=0x4D000018:4 poke=0x4D000038:{4|4|1} poke=0x4D000058:{4|2} poke=0x4D000010:{3|5} poke=0x4D000030:7 poke=0x4D000050:9
// PON_FIXTURE su: poke=0x00000018:4 stub=0x000BB5D5:{0x4C800000} stub=0x000BB581:{0x4C900000} poke=0x4C900000:float poke=0x4C900008:float
// PON_FIXTURE su: out=0x000BB581:esi@0:float out=0x000BB581:esi@4:float out=0x000BB581:esi@8:float
// PON_FIXTURE su: out=0x000BB5D5:esi@0:float out=0x000BB5D5:esi@4:float out=0x000BB5D5:esi@8:float
// PON_FIXTURE su: deref=0x000BB581:3:12 deref=0x000BB5D5:3:12
// PON_TEST: conv=thiscall ret=void seeds=256 use=su
PON_FUNC(0x000BF273) void SX3Critter_Smithling::UpdateTarget() {
    if (m_actor != NULL)
        return;
    SX3CritterTarget* old = m_target;
    SX3Critter::UpdateTarget();
    bool attached = m_brp >= 0;
    SX3CritterTarget* cur = m_target;
    if (old == cur)
        return;
    Vec3* r;
    Vec3 tmp;
    if (!attached) {
        if (old == NULL || old->m_type != 4 || cur == NULL || cur->m_type != 4)
            return;
        Vec3 p = m_pos;
        r = Critter_WorldToHardpoint(&tmp, cur->m_actor, cur->m_brp, &p);
    } else if (old != NULL && cur->m_type != 4) {
        Vec3 p;
        Critter_HardpointToWorld(&p, old->m_actor, old->m_brp, &m_attach);
        m_pos.x = p.x;
        m_pos.y = p.y;
        m_pos.z = p.z;
        m_brp = -1;
        return;
    } else {
        Vec3 w;
        Critter_WorldToHardpoint(&w, old->m_actor, old->m_brp, &m_attach);
        r = Critter_HardpointToWorld(&tmp, cur->m_actor, cur->m_brp, &w);
    }
    m_attach.x = r->x;
    m_attach.y = r->y;
    m_attach.z = r->z;
    m_brp = cur->m_brp;
}

// ---- the flock (3/3) --------------------------------------------------------------------------------
// Spawns `count` critters of a kind at `pos` (or random points in a trigger),
// starting each on a random frame of the first animation; sets the spawn rate
// (rate below 0.01: all at once) and shares or creates the instance drawer.
// Returns false for unknown kinds, a failed allocation, a flock that already
// had a drawer or one without critters.
// PON_FIXTURE spw: poke=0x4F000190:{0|1|2} poke=0x4F000188:0x4D000000 poke=0x4F0002E8:{0|0|0x4C000000}
// PON_FIXTURE spw: stub=0x00046D5B:{0|0x4C800000|0x4C800000|0x4C800000} stub=0x000BC618:{0x4CA00000}
// PON_FIXTURE spw: stub=0x000BECAB:this stub=0x000BE014:this stub=0x000BE07B:this stub=0x000BE353:this
// PON_FIXTURE spw: poke=0x4C8001E8:{0|1|5} poke=0x0030A000:{0|1|2} poke=0x00309FB8:0x4C400000 poke=0x00309FBC:0x4C500000
// PON_FIXTURE spw: poke=0x4D000000:0x4C600000 poke=0x4C60018C:0x4E000000 stub=0x001FB050:{0|1|1} stub=0x000A884D:{0x4C700000}
// PON_TEST: conv=thiscall args={-1|0|1|2|3|4|5|6},{0|1|2},float,float,float,{0|0x3C23D70A|0x3F800000|0x40000000},{0|0x40100100},float
// PON_TEST: ret=bool seeds=256 use=spw
PON_FUNC(0x000BF3B3) bool SX3CritterFlock::Spawn(s32 kind, s32 count, Vec3 pos, f32 rate, CritterTrigger* trigger, f32 margin) {
    for (s32 spawned = 0; spawned < count; spawned++) {
        if (trigger != NULL) {
            Vec3 tmp;
            Vec3* p = GetRandomPointInTrigger(&tmp, trigger, margin);
            pos.x = p->x;
            pos.y = p->y;
            pos.z = p->z;
        }
        if (kind < 0)
            return false;
        SX3Critter* c;
        if (kind <= 1 || kind == 3)
            c = new (SX3CRITTERS_FILE, 0x97F) SX3Critter_Crow(this, &pos);
        else if (kind == 2)
            c = new (SX3CRITTERS_FILE, 0x977) SX3Critter_Rat(this, &pos);
        else if (kind == 4)
            c = new (SX3CRITTERS_FILE, 0x985) SX3Critter_Smith(this, &pos, 4);
        else if (kind == 5)
            c = new (SX3CRITTERS_FILE, 0x98B) SX3Critter_Smithling(this, &pos);
        else
            return false;
        if (c == NULL)
            return false;
        c->StartAnim();
        s32 frames = c->m_anim.m_frames;
        c->m_frame = frames != 0 ? (s32)m_random.Range(0, frames - 1) : 0;
        m_critters.m_data[m_critters.m_count++] = c;
    }
    if (0.01f > rate) {
        m_active = m_critters.m_count;
        m_spawnRate = 10000000.0f;
    } else {
        m_spawnRate = (f32)count / rate;
    }
    m_spawnTime = 0.0f;
    if (m_draw != NULL || m_critters.m_count <= 0)
        return false;
    for (s32 i = 0; i < g_critterDrawCount; i++) {
        if (memcmp(&g_critterDraws[i]->m_anims, &m_critters.m_data[0]->m_flock->m_anims, sizeof(SX3CritterAnimSet)) == 0) {
            m_draw = g_critterDraws[i];
            break;
        }
    }
    if (m_draw == NULL) {
        m_draw = SX3FastInstanceDraw_Create_000A884D();
        m_draw->m_anims = m_critters.m_data[0]->m_flock->m_anims;
        g_critterDraws[g_critterDrawCount++] = m_draw;
        m_critters.m_data[0]->m_flock->m_anims.Register(m_draw);
    }
    return true;
}

// Spawns Smithlings (or other kinds) on an actor: each slides from the
// hardpoint to a random offset within `spread` of `offset` over 140 updates.
// PON_FIXTURE soa: stub=0x000BF3B3:{0|1|1} poke=0x4F000188:0x4D000000 poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000
// Critter_HardpointToWorld returns the hardpoint's position through its ESI
// result pointer (/GL custom convention): out=...:esi writes it.
// PON_FIXTURE soa: stub=0x00047C7D:f{0|-3.5|7.25} deref=0x000BB581:3:12
// PON_FIXTURE soa: out=0x000BB581:esi@0:float out=0x000BB581:esi@4:float out=0x000BB581:esi@8:float
// PON_TEST: conv=thiscall args={5|4},{0|-1|1|2|2},ptr,{3|-1},float,float,float,float ret=bool seeds=96 use=soa
PON_FUNC(0x000BF672) bool SX3CritterFlock::SpawnOnActor(s32 kind, s32 count, CritterActor* actor, s32 brp, f32 spread, Vec3 offset) {
    if (!Spawn(kind, count, g_critterVec3Zero_0030BFC0, 0.0f, NULL, 1.0f))
        return false;
    if (count <= 0)
        return true;
    f32 lo = 0.0f - spread;
    for (s32 i = 0; i < count; i++) {
        f32 ox = (f32)(m_random.FloatRange(lo, spread) + offset.x);
        f32 oy = (f32)(m_random.FloatRange(lo, spread) + offset.y);
        f32 oz = (f32)(m_random.FloatRange(lo, spread) + offset.z);
        Vec3 zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        Vec3 p;
        Critter_HardpointToWorld(&p, actor, brp, &zero);
        SX3Critter_Smithling* c = (SX3Critter_Smithling*)m_critters.m_data[i];
        c->m_pos.x = p.x;
        c->m_pos.y = p.y;
        c->m_pos.z = p.z;
        c = (SX3Critter_Smithling*)m_critters.m_data[i];
        c->m_attachGoal.x = ox;
        c->m_attachGoal.y = oy;
        c->m_attachGoal.z = oz;
        c->m_attach.x = 0.0f;
        c->m_attach.y = 0.0f;
        c->m_attach.z = 0.0f;
        c->m_actor = actor;
        c->m_moveTime = 140.0f;
        c->m_brp = brp;
    }
    return true;
}

// Creates flock `id` with the kind's animation set when it does not exist and spawns into it.
// PON_FIXTURE cf: poke=0x00308BB0:{0|0x4E000000} poke=0x00308BC4:{0|0x4E000000} stub=0x00046D5B:{0|0x4C000000} stub=0x000BE5F2:this
// PON_TEST: args={0|5},ptr,{0|2|7},int,float,ptr,float ret=void use=cf stub=0x000BF3B3:{0|1}
PON_FUNC(0x000BF7FE) void SX3CritterFlockManager_CreateFlock(s32 id, const Vec3* pos, s32 kind, s32 count, f32 rate,
                                                             CritterTrigger* trigger, f32 margin) {
    SX3CritterFlock** slot = &g_critterFlocks[id];
    if (*slot == NULL) {
        SX3CritterFlock* flock = new (SX3CRITTERS_FILE, 0xD1B) SX3CritterFlock(pos);
        KEEP_NULL_CHECK();
        g_critterFlockCount++;
        *slot = flock;
        flock->m_anims = g_critterAnimSets[kind];
    }
    (*slot)->Spawn(kind, count, *pos, rate, trigger, margin);
}

// A Smithling flock (kind 5) on an actor's hardpoint; the second argument is unused.
// PON_TEST: args={0|5},int,int,ptr,int,float,float,float,float ret=bool use=cf stub=0x000BF672:{0|1|0x100}
PON_FUNC(0x000BF8B8) bool SX3CritterFlockManager_CreateSmithlings(s32 id, s32, s32 count, CritterActor* actor, s32 brp,
                                                                  f32 spread, Vec3 offset) {
    SX3CritterFlock** slot = &g_critterFlocks[id];
    if (*slot == NULL) {
        SX3CritterFlock* flock = new (SX3CRITTERS_FILE, 0xD39) SX3CritterFlock(&g_critterVec3Zero_0030BFC0);
        KEEP_NULL_CHECK();
        g_critterFlockCount++;
        *slot = flock;
        flock->m_anims = g_critterAnimSets[5];
    }
    return (*slot)->SpawnOnActor(5, count, actor, brp, spread, offset) != 0;
}

// Plays the flocks' ambient sounds: per flock, when its timer runs out, the
// critter sound record of its animation set (Smith flocks use the second
// column) picked by the flock's age, a random delay, and `count` sounds on
// random active critters. Original quirk: once a Smithling flock was seen,
// every later flock of the frame uses the Smith column.
// PON_FIXTURE ua: poke=0x0030A028:{0|1|1} poke=0x00308BB0:{0|0x4E000000} poke=0x00308BB4:{0|0x4E100000}
// PON_FIXTURE ua: poke=0x4E000050:{0|1|3} poke=0x4E0001F0:{0|0x3F800000|0xBF800000} poke=0x4E0000A0:{0x47|3|9}
// PON_FIXTURE ua: poke=0x4E100050:{2|3} poke=0x4E1001F0:0 poke=0x4E1000A0:{0x47|3} poke=0x4E0001EC:{0|0x41200000|0x41200000|0x42C80000} poke=0x4E1001EC:float
// PON_FIXTURE ua: poke=0x4E000088:0x4D000000 poke=0x4E100088:0x4D000000 poke=0x4D000000:0x4C000000 poke=0x4C000094:{5|0}
// PON_FIXTURE ua: poke=0x00309FFC:{0|1|2} poke=0x00309FF8:0x4C800000 poke=0x4C800000:{0x47|7} poke=0x4C800030:3
// PON_FIXTURE ua: poke=0x4C800024:{0|1|2} poke=0x4C800028:{5|0x80000000} poke=0x4C80002C:{50|0xFFFFFFF0} poke=0x4C800054:{0|2}
// PON_FIXTURE ua: poke=0x4C800058:{5|0x80000000} poke=0x4C80005C:{50|0xFFFFFFF0}
// PON_FIXTURE ua: poke=0x002EA6D8:0x4B000000 stub=0x000CB7B3:{0|1|1} stub=0x000F07DB:{0|1|-5}
// PON_TEST: args=float ret=void seeds=768 use=ua execute=0x000BBDB7
PON_FUNC(0x000BF974) void SX3CritterFlockManager::UpdateAudio(f32 dt) {
    Critter_NP3Create_00022E10();
    CritterSoundEngine* np3 = g_critterSoundEngine_002EA6D8;
    s32 handle = -1;
    s32 smith = 0;
    if (g_critterFlockCount == 0)
        return;
    for (s32 id = 0; id < 256; id++) {
        SX3CritterFlock* flock = GetFlock(id, false);
        if (flock == NULL)
            continue;
        u32 active = flock->m_active;
        if (active == 0)
            continue;
        if (flock->m_soundTime > 0.0f) {
            flock->m_soundTime = flock->m_soundTime - dt;
            continue;
        }
        u32 count = g_critterSoundsCount;
        s32 soundId = flock->m_anims.m_soundId;
        u32 i = 0;
        CritterSound* rec = NULL;
        if (count != 0) {
            CritterSound* s = g_critterSounds;
            for (;;) {
                rec = s;
                if (s->m_id == soundId)
                    break;
                i++;
                s++;
                if (i >= count)
                    break;
            }
        }
        if (i >= count) {
            RimTrace("SX3CritterFlockManager::UpdateAudio():  Failed to find critter sound for flock using Actor ID %i!\n",
                     soundId);
            continue;
        }
        if (rec->m_id == 0x47 && flock->m_critters.m_data[0]->m_kind == 5)
            smith = 1;
        s32 sound;
        if ((x87)flock->m_time > (x87)rec->m_age2)
            sound = smith == 1 ? rec->m_smith2 : rec->m_sound2;
        else if ((x87)flock->m_time > (x87)rec->m_age1)
            sound = smith == 1 ? rec->m_smith1 : rec->m_sound1;
        else
            sound = smith == 1 ? rec->m_smith0 : rec->m_sound0;
        u32 delay = (u32)NP3_RandomRange_000F07DB(rec->m_minDelay, rec->m_maxDelay);
        flock->m_soundTime = (f32)(x87)delay;
        if (rec->m_count == 0)
            continue;
        active--;
        for (u32 k = 0; k < rec->m_count; k++) {
            s32 index = NP3_RandomRange_000F07DB(0, active);
            Vec3 p = flock->m_critters.m_data[index]->m_pos;
            if (np3->Play_000CB7B3(sound, 2, 0, 0, 0, &handle) == 1)
                np3->SetPosition_000CAF7C(handle, 2, p.x, p.y, p.z);
        }
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00011C:float stub=0x000BD3B9:{0|0x4D000000}
PON_FUNC(0x000BFB70) void SX3Critter::ResetToHome() {
    m_pos = m_home;
    m_target = FindTarget(0, true);
}

// Turns the critter nearest to the player into a real actor at the spawn
// marker (a Smith without one: a dummy created from the level's actor
// headers), in the B13 Smith level at load point 0 only when the sweep from
// the player to the marker is clear. The critter goes back home.
// PON_FIXTURE ra: poke=0x4F000180:{0|0x4D000000|0x4D000000} poke=0x0030A020:{0|0x4C000000} poke=0x4F000188:0x4C800000 poke=0x4C800000:0x4C000000
// PON_FIXTURE ra: poke=0x4C000000:0x00289608 stub=0x0015790E:{0x4C900000} poke=0x002EEC54:0x40700000 poke=0x4070013C:0x40900000
// PON_FIXTURE ra: poke=0x40700120:{0xD|0xD|1} poke=0x40700124:{0|1} poke=0x40700144:0x40800000 poke=0x408001A0:0x40A00000
// PON_FIXTURE ra: stub=0x00047263:{0x4CA00000} poke=0x4CA000BC:{0|1} stub=0x000B1ACD:{0x4CB00000} stub=0x000B1110:{0x4CB00000}
// PON_FIXTURE ra: poke=0x4CB0016C:{0|0x4CC00000} poke=0x4CC0005C:{0|0x4CD00000} poke=0x4CB00178:{0|0x4CE00000} poke=0x4CE006D4:{0|0x4CF00000}
// PON_FIXTURE ra: poke=0x4C000208:int deref=0x00047263:0:12 deref=0x00047263:1:12 deref=0x000B1110:2:64 execute=0x0011012B
// The marker is reloaded after GetPos: the stub clears it to reach the dummy-Smith path.
// PON_FIXTURE ra: out=0x000BBC77:*0x4F000180:{0|0x4D000000|0x4D000000}
// PON_FIXTURE ra: out=0x000BBC77:0@0:float out=0x000BBC77:0@4:float out=0x000BBC77:0@8:float
// PON_TEST: conv=thiscall ret=bool seeds=256 use=ra
PON_FUNC(0x000BFB93) bool SX3CritterFlock::TryActivateRealActor() {
    if (m_marker == NULL)
        return false;
    SX3Critter* c = g_critterClosest;
    if (c == NULL) {
        c = m_critters.m_data[0];
        g_critterClosest = c;
    }
    Vec3 p;
    c->GetPos(&p);
    CritterMat4 m(c->m_matrix);
    m.m[14] = p.z;
    m.m[12] = p.x;
    m.m[13] = g_smithActivateDrop + p.y;
    void* headers = g_critterGamePointers_002EEC54->m_level13C->m_actorHeaders;
    CritterMarker* marker = m_marker;
    CritterActor* actor;
    if (marker != NULL) {
        marker->m_pos.x = p.x;
        marker->m_pos.y = p.y;
        marker->m_pos.z = p.z;
        marker->m_zone = *(u16*)((u8*)g_critterGamePointers_002EEC54->m_player->m_zone + 4);
        marker->m_matrix = m;
        CritterGamePointers* gp = g_critterGamePointers_002EEC54;
        if (gp->m_level == 0xD && gp->m_loadpoint == 0) {
            Vec3 from;
            from.x = gp->m_player->m_worldPos.x;
            from.y = gp->m_player->m_worldPos.y;
            from.z = gp->m_player->m_worldPos.z;
            Vec3 to;
            to.x = marker->m_matrix.m[12];
            to.z = marker->m_matrix.m[14];
            from.y = from.y + 175.0f;
            to.y = marker->m_matrix.m[13] + 175.0f;
            CritterCollide* hit = Critter_Sweep_00047263(&from, &to, 0.0f, 0, 0, 0, 0, 0x1000, 0x1000, 0, 0, 0, 0);
            if (hit->m_flags & 1) {
                m_marker = NULL;
                return false;
            }
        }
        actor = Actor_SpawnMarker_000B1ACD(marker, 1);
        m_marker = NULL;
    } else {
        RimTrace("SX3CritterFlock::TryActivateRealActor() - Activating actor but spawn marker is NULL (using dummy Smith instead)\n");
        actor = Actor_Create_000B1110(0x34, headers, &m, 0, 0, 0, NULL, 0);
        AI_CreateHeader_00089B8B(actor, 0);
        if (actor->m_aiHeader != NULL && actor->m_aiHeader->m_brain != NULL)
            AI_GroupCall_000857BB(actor->m_aiHeader->m_brain, 3, 0);
    }
    Actor_SetActionStart_000AC56D(actor, 0x38F6, 1);
    if (actor->m_ai != NULL && actor->m_ai->m_animInst != NULL) {
        actor->m_ai->m_animInst->m_time = (f32)c->m_frame;
        actor->m_ai->m_animInst->CommitRootMotion_00070E37(1);
    }
    g_critterClosest->ResetToHome();
    g_critterClosest = NULL;
    return true;
}

// Promotes the flock's critter nearest to the player when it is within `range`.
// PON_TEST: conv=thiscall args={0|0x42C80000|0x461C4000|0x7FC00000},ptr ret=bool seeds=96 stub=0x000BFB93:{0|1}
// PON_TEST: poke=0x0030A020:{0|0x4C000000} poke=0x4C00008C:{0x4F000100|0x4E000000} poke=0x002D4C64:{0|0x461C4000|0x4CBEBC20}
PON_FUNC(0x000BFDDE) bool SX3CritterFlock::PromoteNear(f32 range, CritterMarker* marker) {
    SX3Critter* c = g_critterClosest;
    if (c == NULL || c->m_flock != this)
        return false;
    if (!(range * range >= g_critterClosestDistSq))
        return false;
    m_marker = marker;
    bool done = TryActivateRealActor();
    m_marker = NULL;
    return done;
}

// Slot 1: averages the critter positions, updates (drawing them when asked
// and not hidden), retargets free flocks (modes 0 and 1) every 5 seconds,
// ends the temporary modes 10 and 9 and tries to promote a critter.
// PON_FIXTURE fu: poke=0x002EED30:{0|0|1} poke=0x4F000150:{0|1|2|3} poke=0x4F000188:0x4D000000 poke=0x4F000174:{0|1|10|9|3}
// PON_FIXTURE fu: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C100000 poke=0x4D000008:0x4C200000 poke=0x4F000190:{1|2|3}
// PON_FIXTURE fu: poke=0x4C000000:0x002896B8 poke=0x4C100000:0x002895DC poke=0x4C200000:0x00289608 poke=0x4F0002F4:{0|1}
// PON_FIXTURE fu: poke=0x4C000010:float poke=0x4C000014:float poke=0x4C100010:float poke=0x4C200018:float
// PON_FIXTURE fu: poke=0x0030AB80:{0|0x40A00000|0x41200000} poke=0x0030AB84:{0|0x40A00000|0x41200000} poke=0x002D4DF4:{0|0x80000001}
// PON_FIXTURE fu: poke=0x002D4DFC:{0|0x80000001} stub=0x000BC79E:{0x4C800000} stub=0x000BB9A4:{0x4C800000} stub=0x000BEA75:{0}
// DrawIfVisible and the crow/rat updates end in tail calls, so the harness
// compares Ghidra's three argument words; they read none (stale stack): masked.
// PON_TEST: conv=thiscall args=float,{0|1|0x100} ret=void seeds=256 use=fu
// PON_TEST: argmask=0x000BBB37:0:0 argmask=0x000BBB37:1:0 argmask=0x000BBB37:2:0
// PON_TEST: argmask=0x000BDFC1:0:0 argmask=0x000BDFC1:1:0 argmask=0x000BDFC1:2:0
// PON_TEST: argmask=0x000BE059:0:0 argmask=0x000BE059:1:0 argmask=0x000BE059:2:0
PON_FUNC(0x000BFE1F) void SX3CritterFlock::Update(f32 scale, bool draw) {
    if (g_critterPauseFlags_002EED30 & 1)
        return;
    m_time = m_time + scale;
    s32 count = m_active;
    f32 n = (f32)count;
    f32 inv = 1.0f / n;
    g_critterFlockUpdateIndex = 0;
    m_centre.x = 0.0f;
    m_centre.y = 0.0f;
    m_centre.z = 0.0f;
    for (s32 i = 0; i < count; i++) {
        SX3Critter* c = m_critters.m_data[i];
        f32 y = c->m_pos.y * inv + m_centre.y;
        f32 z = c->m_pos.z * inv + m_centre.z;
        m_centre.x = m_centre.x + inv * c->m_pos.x;
        m_centre.y = y;
        m_centre.z = z;
    }
    if (draw && !m_hidden) {
        for (s32 i = 0; i < count; i++)
            m_critters.m_data[i]->DrawIfVisible();
    } else {
        for (s32 i = 0; i < count; i++)
            m_critters.m_data[i]->Update();
    }
    m_spread = 0.0f / n;
    switch (m_mode) {
    case 0:
        if (m_spread > g_critterRetargetSpread0) {
            if (g_critterRetargetTime0 >= g_critterRetargetDelay0) {
                s32 total = m_critters.m_count;
                for (s32 i = 0; i < total; i++) {
                    SX3Critter* c = m_critters.m_data[i];
                    Vec3 tmp;
                    Vec3* p = PickTargetPoint(&tmp, &m_pos);
                    c->m_goal.x = p->x;
                    c->m_goal.y = p->y;
                    c->m_goal.z = p->z;
                }
                Vec3 tmp;
                Vec3* p = m_critters.m_data[0]->GetTargetPos(&tmp);
                m_pos.x = p->x;
                m_pos.y = p->y;
                m_pos.z = p->z;
                SetCritterStates(0);
                g_critterRetargetTime0 = 0.0f;
            } else {
                g_critterRetargetTime0 = g_critterFrameDelta_002EED2C + g_critterRetargetTime0;
            }
        }
        break;
    case 1:
        if (m_spread > g_critterRetargetSpread1) {
            if (g_critterRetargetTime1 >= g_critterRetargetDelay1) {
                Vec3 tmp;
                Vec3* p = PickTargetPoint(&tmp, &m_pos);
                m_pos.x = p->x;
                m_pos.y = p->y;
                m_pos.z = p->z;
                SetGoals(&m_pos);
                SetCritterStates(0);
                g_critterRetargetTime1 = 0.0f;
            } else {
                g_critterRetargetTime1 = g_critterRetargetTime1 + g_critterFrameDelta_002EED2C;
            }
        }
        break;
    }
    if (m_mode == 10)
        SetMode(9);
    if (m_mode == 9)
        SetMode(m_prevMode);
    TryActivateRealActor();
}

// RIM: promote flock `id`'s nearest critter within `range` at `marker`.
// PON_TEST: args={0|5},float,ptr ret=bool use=fl stub=0x000BFDDE:{0|1|0x100}
PON_FUNC(0x000C0062) bool SX3CritterFlockManager_PromoteNear(s32 id, f32 range, CritterMarker* marker) {
    SX3CritterFlock* flock = SX3CritterFlockManager::GetFlock(id, false);
    if (flock == NULL)
        return false;
    return flock->PromoteNear(range, marker);
}

// The per-frame update: spreads the critter update counter, draws only while
// paused, else spawns, sorts, updates every flock (time scale from the slow
// motion state of the player's AI) and plays the sounds.
// PON_FIXTURE mu: poke=0x0030A010:{0|5|17} poke=0x002D4C50:{0|1|3} poke=0x0030A008:int poke=0x002EED30:{0|1|0}
// PON_FIXTURE mu: poke=0x00308BB0:{0|0x4E000000} poke=0x00308FAC:{0|0x4E100000} poke=0x4E000000:0x00289660 poke=0x4E100000:0x00289660
// PON_FIXTURE mu: poke=0x002EEC54:0x40700000 poke=0x40700144:{0|0x40800000} poke=0x40800178:{0|0x40900000} poke=0x409005D5:{0|1}
// PON_FIXTURE mu: poke=0x002EEC5C:0x4C800000 poke=0x4C8002B0:float poke=0x002EECA4:{0x3F800000|0x40000000} poke=0x002EECB0:float
// PON_FIXTURE mu: stub=0x000BC90C:{0} stub=0x000BCBC2:{0} stub=0x000BF974:{0}
// PON_TEST: ret=void seeds=128 use=mu
PON_FUNC(0x000C008A) void SX3CritterFlockManager_Update() {
    f32 scale = 1.0f;
    s32 updates = g_critterUpdates;
    if (updates > 0) {
        s32 div = 1;
        if (g_critterUpdateSpread > div)
            div = g_critterUpdateSpread;
        s32 q = updates / div;
        s32 r = (g_critterUpdateStart + q) % updates;
        g_critterUpdateStep = q;
        g_critterUpdateStart = r;
        g_critterUpdateEnd = (r + q) % updates;
        g_critterUpdates = 0;
    }
    if (g_critterPauseFlags_002EED30 & 1) {
        for (SX3CritterFlock** f = g_critterFlocks; f < g_critterFlocks + 256; f++) {
            if (*f != NULL)
                (*f)->Draw();
        }
        return;
    }
    g_critterManager_0030A024 = 0;
    for (SX3CritterFlock** f = g_critterFlocks; f < g_critterFlocks + 256; f++) {
        if (*f != NULL)
            (*f)->UpdateSpawning();
    }
    SX3CritterFlockManager_SortCritters();
    g_critterClosest = NULL;
    CritterActor* player = g_critterGamePointers_002EEC54->m_player;
    g_critterClosestDistSq = 100000000.0f;
    f32 s;
    if (player != NULL && player->m_ai != NULL && (player->m_ai->m_flags5D5 & 1))
        s = g_critterViewport_002EEC5C->m_2B0 / g_critterFrameRate_002EECA4;
    else
        s = scale;
    scale = g_critterTimeScale_002EECB0 * 0.5f * s;
    for (SX3CritterFlock** f = g_critterFlocks; f < g_critterFlocks + 256; f++) {
        if (*f != NULL)
            (*f)->Update(scale, true);
    }
    SX3CritterFlockManager::UpdateAudio(scale);
}
