// SX3AIOverlord.cpp - Z:\M3\Code\Matrix\Shared\AI\SX3AIOverlord.cpp (__FILE__ of the
// "AI_Squad" allocation in 0x0009D393). Functions 0x00097864-0x0009F522.
// See SX3AIOverlord.h and docs/findings/SX3AIOverlord.md.
//
// Bounds: the file starts with the SX3AIEntity destructor 0x00097864; its .rdata
// begins with its own FLT_EPSILON / FLT_MAX / pi at 0x002879AC followed by the
// SX3AIEntity vftable, its .data with the SX3AIEntity type descriptor 0x002D08BC.
// SX3NavLoad.cpp starts at 0x0009F523.
#include "SX3AIOverlord.h"

#include <pon/crt.h>

// ---- externals ---------------------------------------------------------------------------------

#define SX3AIOVERLORD_FILE "Z:\\M3\\Code\\Matrix\\Shared\\AI\\SX3AIOverlord.cpp"

void operator delete(void* p);  // 0x0004697B (SXAlloc.cpp)

extern const void* const SX3AIEntity_vftable_002879BC[];
PON_REF(0x002879BC, &SX3AIEntity_vftable_002879BC);

void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();      // the folded empty constructor (returns this)
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

extern SX3TaskList g_aiTaskList_00303BA8;
PON_REF(0x00303BA8, &g_aiTaskList_00303BA8);

// AIHeader.cpp
PON_REF(0x00083751, &OvlHeader::IsRecent);
PON_REF(0x00083AD0, &OvlHeader::IsDead);
void AI_LeavePath_00085D77(void* info, OvlActor* actor);
PON_REF(0x00085D77, &AI_LeavePath_00085D77);
bool AI_Bark_0008309E(OvlActor* actor, s32 event, OvlActor* target, s32 a4, BOOL noWait);
PON_REF(0x0008309E, &AI_Bark_0008309E);

// WeaponStats.cpp
bool Weapon_IsGrenade_000496D5(s32 type);
PON_REF(0x000496D5, &Weapon_IsGrenade_000496D5);
x87 Grenade_GetStat14_00049A37(s32 type);
PON_REF(0x00049A37, &Grenade_GetStat14_00049A37);

// SX3Scheduler.cpp
bool Scheduler_HasEvent(u32 kind, SchedActor* actor);
void Scheduler_AddEvent(SchedActor* actor, u32 kind, s32 delay, s32 m_04, s32 m_08, const Vec3* pos, u32 flags);

// SXCamera.cpp
s32 Random_Range_0004BDF5(s32 lo, s32 hi);
PON_REF(0x0004BDF5, &Random_Range_0004BDF5);

// Header helpers emitted in other files.
PON_REF(0x000629AD, &SX3AIBrain::SetFlags_000629AD);
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);     // declared in SX3NavMesh.h

// ==== SX3AIEntity (1/2) =======================================================================

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00097864) SX3AIEntity::~SX3AIEntity() {
    ;
}

// Slot 0 of the SX3AIEntity vftable: the scalar deleting destructor with the
// destructor inlined (compiler-generated; written out).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x0009786B) void* __thiscall SX3AIEntity_ScalarDeletingDtor_0009786B(SX3AIEntity* self, u32 flags) {
    *(const void* const**)self = SX3AIEntity_vftable_002879BC;
    if (flags & 1)
        operator delete(self);
    return self;
}

// ==== SX3AIBrain (1/4) ========================================================================

// PON_FIXTURE gp: poke=0x002EEC54:0x40700000 poke=0x40700004:int poke=0x40700008:{0x41200000|0x3F000000|0xC1200000|0x4B000000}
// PON_FIXTURE gp: poke=0x407006B0:int
// PON_TEST: conv=thiscall args=int,{-1|0|5|-2} ret=void use=gp
PON_FUNC(0x00097888) void SX3AIBrain::SetSearch(s32 step, s32 time) {
    searchTime = Ovl_LevelTime();
    prevSearch = search;
    search = step;
    searchChanged = 1;
    if (time != -1)
        searchWait = time;
}

// PON_TEST: conv=thiscall args=int,{-1|0|5|-2} ret=void use=gp
PON_FUNC(0x000978C6) void SX3AIBrain::SetState(s32 s, s32 time) {
    stateTime = Ovl_LevelTime();
    state = s;
    if (time != -1)
        stateWait = time;
}

// PON_TEST: conv=thiscall args=int,{-1|0|5|-2} ret=void use=gp
PON_FUNC(0x000978F3) void SX3AIBrain::SetMode(s32 m, s32 time) {
    modeTime = Ovl_LevelTime();
    mode = m;
    if (time != -1)
        modeWait = time;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00037C:{0|0x40100000} poke=0x4F00019C:{0x40200000|0|0x40200000}
// PON_TEST: stub=0x0009DF3A:{0|1} stub=0x0009C699:{0|1}
PON_FUNC(0x00097920) void SX3AIBrain::LeaveGroups() {
    if (squad != NULL)
        squad->RemoveBrain(this);
    if (group != NULL)
        group->RemoveBrain(this);
}

// Stops moving: clears the move state and the header's goals, leaves the
// corridor unless `keepPath` (or flag 0x20), drops the busy bits 0x700 when
// 0x400 is set, and unless `keepQueue` marks queued 0x12 actions done (0xFE).
// PON_FIXTURE owner: poke=0x4F000380:0x40100000 poke=0x401002C8:{0x40200000|0|0x40200000} poke=0x40100060:0x40300000
// PON_TEST: conv=thiscall args={0|1|0x100},{0|1|0x100},{0|1|0x100} ret=void seeds=128 use=owner
// PON_TEST: poke=0x4F000108:{0|0x20|0x400|0x421|0xFFFFFFFF} poke=0x4F000188:{0|0x100000|0xFFFFFFFF}
// PON_TEST: poke=0x4F000440:{0x12|0|0x12} poke=0x4F000458:{0x12|0x13} poke=0x4F000578:{0x12|0xFE}
PON_FUNC(0x00097945) void SX3AIBrain::StopMove(bool keepPath, bool keepQueue, bool keepLock) {
    ((u8*)&pad)[1] &= 0x7F;
    flags &= ~1u;
    moving = 0;
    owner->m_315 = 1;
    owner->m_314 = 1;
    owner->m_30C = NULL;
    m_33D = 0;
    if (!keepLock && (lockRelease & 0x100000))
        ReleaseLocks(0x100000);
    if (!keepPath && !(flags & 0x20)) {
        OvlPath* path = owner->path;
        if (path != NULL)
            AI_LeavePath_00085D77(path->info, owner->actor);
    }
    if (flags & 0x400)
        flags &= ~0x700u;
    if (!keepQueue) {
        SX3AIAction* a = queue;
        for (s32 i = 14; i != 0; i--, a++) {
            if (a->kind == 0x12)
                a->kind = 0xFE;
        }
    }
}

// Sets the route's goal to the polygon `actor` stands on (and updates the
// actor's own polygon); false when it has no mesh or is on none.
// PON_FIXTURE other: poke=0x4000016C:{0x40100000|0|0x40100000|0x40100000} poke=0x4010005C:0x40200000
// PON_FIXTURE other: poke=0x40200244:{0x40300000|0x40300000|0} poke=0x4020025C:{0|5|0xFFFF|7}
// PON_TEST: conv=thiscall args={0x40000000|0x40000000|0} ret=bool seeds=96 use=other stub=0x000A0921:{0|5|7|0x105}
PON_FUNC(0x000979FC) bool SX3AIBrain::GoalOnActor(OvlActor* actor) {
    if (actor == NULL || actor->header == NULL)
        return false;
    SX3AIBrain* b = actor->header->brain;
    if (b->navMesh == NULL)
        return false;
    s32 poly = b->navMesh->FindPoly(actor->pos, (s16)b->route.poly, true);
    if (poly == 0)
        return false;
    route.goalMesh = (s8)b->navMesh->slot;
    route.goalPoly = (u8)poly;
    if ((s16)b->route.poly != poly)
        b->route.poly = (u16)poly;
    return true;
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000380:0x40100000 poke=0x40100060:0x40200000
// PON_TEST: poke=0x40200178:0x40300000 poke=0x40300864:0x40400000
PON_FUNC(0x00097A83) void SX3AIBrain::LockFightOptions(u32 bits) {
    owner->actor->ai->fightAI->lockedOptions |= bits;
}

// The route's variation mask from the options (0x400: 8, 0x800: 0x10, 0x1000:
// 1), flag 0x1000 (0x100) and 0x200 unless the actor was hurt recently; a
// changed mask selects the mesh's path table for it.
// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x4F000380:0x40100000
// PON_TEST: poke=0x4F000430:{0|0x400|0x800|0x1000|0x10000000|0x1C00|0xFFFFFFFF} poke=0x4F000108:{0|0x1000}
// PON_TEST: poke=0x4F00035A:{0|0x219|0x200|8} poke=0x4F000344:{0x40200000|0} stub=0x00083751:{0|1}
PON_FUNC(0x00097AA5) void SX3AIBrain::UpdateNavMask() {
    u32 o = options;
    u16 mask = 0;
    if ((o >> 10) & 1)
        mask = 8;
    if ((o >> 11) & 1)
        mask |= 0x10;
    if ((o >> 12) & 1)
        mask |= 1;
    if (flags & 0x1000)
        mask |= 0x100;
    if (((o >> 28) & 1) || !owner->IsRecent(1))
        mask |= 0x200;
    if (route.mask != mask) {
        route.mask = mask;
        if (navMesh != NULL)
            route.table = navMesh->GetTable(mask);
    }
}

// Variation bit 0x200 off while `melee` (unless option 0x10000000), on otherwise.
// PON_TEST: conv=thiscall args={0|1|0x100},{0|1} ret=void seeds=96
// PON_TEST: poke=0x4F000430:{0|0x10000000} poke=0x4F00035A:{0|0x200|0x219} poke=0x4F000344:{0x40200000|0}
// PON_TEST: poke=0x002EF594:0x40300000 poke=0x4030021C:{0|1}
PON_FUNC(0x00097B2A) void SX3AIBrain::SetMeleeNav(bool melee, bool warn) {
    u16 old = route.mask;
    u16 mask;
    if (!melee || ((options >> 28) & 1))
        mask = old | 0x200;
    else
        mask = old & 0xFDFF;
    if (old != mask) {
        if (warn && Ovl_Debug(0x21C) != 0)
            RimTrace("Navigation Changed due to melee entry/exit but was not updated\n");
        route.mask = mask;
        if (navMesh != NULL)
            route.table = navMesh->GetTable(mask);
    }
}

// PON_FIXTURE queue: poke=0x4F000590:{0|1|5|13|3} poke=0x4F000594:{0|1|13|12|3}
// PON_FIXTURE queue: poke=0x4F000440:{3|0x15|0x30} poke=0x4F000458:{0x30|5|0x15} poke=0x4F000470:{0x15|4|0x30}
// PON_FIXTURE queue: poke=0x4F000578:{0x30|8|9} poke=0x4F000560:{3|0x30}
// PON_TEST: conv=thiscall args={0x30|3|0x15|0x130|0} ret=bool seeds=96 use=queue
PON_FUNC(0x00097BA6) bool SX3AIBrain::HasQueued(u32 kind) {
    s32 i = queueHead;
    if (queueTail == i)
        return false;
    do {
        if (queue[i].kind == kind)
            return true;
        if (++i == 14)
            i = 0;
    } while (i != queueTail);
    return false;
}

// PON_TEST: conv=thiscall ret=void seeds=96 use=queue
// PON_TEST: poke=0x4F000441:{3|7|0} poke=0x4F000459:{3|1} poke=0x4F000471:{3|0xFF} poke=0x4F000579:{3|2}
// PON_TEST: poke=0x4F000188:{0|0x800000|0xFFFFFFFF}
PON_FUNC(0x00097BE4) void SX3AIBrain::ClearQueue() {
    s32 i = queueHead;
    if (i == queueTail)
        return;
    do {
        SX3AIAction* a = &queue[i];
        if (a->kind == 0x15)
            g_aiTaskList_00303BA8.RemoveId(a->arg);
        if ((a->flags & 3) == 3 && a->kind >= 4 && a->kind <= 8)
            RimTrace("WARNING!!! Script cleared the action Queue of AI %i with unprocessed script given movement "
                     "commands still in it!\n",
                     id);
        if (++i == 14)
            i = 0;
    } while (i != queueTail);
    queueHead = queueTail;
    if (lockRelease & 0x800000)
        ReleaseLocks(0x800000);
}

// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x4F00043C:{0|1} poke=0x4F000108:{0|0x400|0xFFFFFFFF}
// PON_TEST: poke=0x4F000599:{3|2|0xFF}
PON_FUNC(0x00097C7D) void SX3AIBrain::CancelMove() {
    if (moving && (flags & 0x400) && (current.flags & 3) == 3)
        RimTrace("WARNING!!! Script cancelled the movement of AI %i with movement command was still processing!\n",
                 id);
    StopMove(false, false, false);
    flags &= 0xFFFFF0FF;
    m_4B0 = 0;
}

// PON_TEST: conv=thiscall ret=bool seeds=64 poke=0x4F000380:0x40100000 poke=0x401001B4:{0x40200000|0}
// PON_TEST: poke=0x4F000184:{0|0x800|0x8000000|1} poke=0x4F00018C:{0|0x800|2} stub=0x0009C34F:{0|1}
PON_FUNC(0x00097CC6) bool SX3AIBrain::TargetKnown() {
    if ((blocks | lockBits) & 0x8000800)
        return false;
    OvlActor* t = owner->target;
    if (t != NULL && Knows(t->header, 9, 0x14))
        return true;
    return false;
}

// PON_TEST: conv=thiscall args={0|5|-5|0x7FFFFFF0} ret=void use=gp poke=0x4F000418:{0|10|0x7FFFFFFF|-10}
PON_FUNC(0x00097D02) void SX3AIBrain::Wait(s32 seconds) {
    waiting = 1;
    s32 t = (s32)Ovl_Seconds() + seconds;
    if (t > waitUntil)
        waitUntil = t;
}

// PON_TEST: conv=thiscall args=ptr,{0|2|0x102} ret=void use=gp poke=0x4F0007C8:{0|14|15|16}
PON_FUNC(0x00097D26) void SX3AIBrain::RecordHistory(SX3AIAction* action, u8 source) {
    if (++historyIndex == 16)
        historyIndex = 0;
    SX3AIHistory* h = &history[historyIndex];
    h->time = Ovl_Clock();
    h->source = source;
    memcpy(h, action, sizeof(SX3AIAction));
}

// A grenade lands near the actor: unless it threw it, a bark (event 0xD)
// within 1.41 x the blast radius + 320 warns every brain it does not hate
// (scheduled event 0x30 after 28-60 updates). Then, unless option
// 0x20000000, the actor starts avoiding it (flag 0x200000, header +0x310).
// PON_FIXTURE gren: poke=0x40000144:0x40100000 poke=0x4010002C:{0x10|0xB1|0x10|0x20}
// PON_FIXTURE gren: poke=0x4F000380:0x40200000 poke=0x40200060:0x40300000 poke=0x400003F8:{0|0x40300000|0|0}
// PON_FIXTURE gren: stub=0x000496D5:{1|1|0|1} stub=0x00049A37:f{100|0.5|1e3|nan}
// PON_FIXTURE gren: stub=0x00017DC0:f{1e4|1e9|0|nan|176400} stub=0x0008309E:{1|0|1}
// PON_FIXTURE gren: stub=0x0009D177:{0x4F000100|0x40500000|0x40600000|0|0x40700000|0} stub=0x0009C2D5:{0|1|0}
// PON_FIXTURE gren: stub=0x000A51E5:{0|1|0|0} stub=0x00097BA6:{0|0|1} poke=0x4F000430:{0|0x20000000}
// PON_FIXTURE gren: poke=0x40500084:{0|2|0} poke=0x4050008C:{0|0|2} poke=0x40500108:{0|0x200000}
// PON_FIXTURE gren: poke=0x40500380:0x40800000 poke=0x40600380:0x40800000 poke=0x40700380:0x40800000
// PON_TEST: conv=thiscall args={0x40000000|0x40000000|0} ret=bool seeds=256 use=gren
PON_FUNC(0x00097D67) bool SX3AIBrain::OnGrenade(OvlActor* grenade) {
    if (grenade == NULL)
        return false;
    if (!Weapon_IsGrenade_000496D5(grenade->type->cls))
        return false;
    s32 cls = grenade->type->cls;
    if (cls == 0xB1)
        return false;
    if (grenade->thrower != owner->actor) {
        f32 r = (f32)(Grenade_GetStat14_00049A37(cls) * (x87)1.41f + (x87)320.0f);
        OvlActor* me = owner->actor;
        x87 d = Vec3_DistanceSq_00017DC0(&me->pos, &grenade->pos);
        if (!(d > (x87)r * r) && AI_Bark_0008309E(me, 0xD, grenade, 0, 0)) {
            for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
                if (b == this)
                    continue;
                if (((u8)(b->blocks >> 1) | (u8)(b->lockBits >> 1)) & 1)
                    continue;
                if (Hates(b))
                    continue;
                if (Scheduler_HasEvent(0x30, (SchedActor*)b->owner->actor))
                    continue;
                if (b->HasQueued(0x30))
                    continue;
                if (b->flags & 0x200000)
                    continue;
                s32 delay = Random_Range_0004BDF5(0x1C, 0x3C);
                Scheduler_AddEvent((SchedActor*)b->owner->actor, 0x30, delay, grenade->m_14C, 0, &grenade->pos, 0);
            }
        }
    }
    if ((options >> 29) & 1)
        return false;
    SetFlags_000629AD(0x200000);
    owner->grenade = grenade;
    return true;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000380:0x40100000 poke=0x40100315:{0xD|0|0x10D}
PON_FUNC(0x00097EE0) bool SX3AIBrain::GrenadeDone() {
    flags &= ~0x200000u;
    owner->grenade = NULL;
    if (owner->m_315 == 0xD)
        StopMove(false, false, false);
    return true;
}

// Whether `pos` lies on an open polygon of the actor's mesh (finding the mesh
// first); true without nav meshes.
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128 poke=0x4F000378:{0|0|1|0}
// PON_TEST: poke=0x00303AF0:{1|0|1|1|5} poke=0x4F000344:{0|0x40200000|0} poke=0x4F000380:0x40100000
// PON_TEST: poke=0x40100060:0x40300000 poke=0x403001A0:0x40400000
// PON_TEST: stub=0x000A29C1:{0x40200000|0|0x40200000} stub=0x000A0921:{0|1|-1|7} stub=0x000A071B:{1|0|1}
PON_FUNC(0x00097F0C) bool SX3AIBrain::IsReachable(Vec3* pos) {
    if (noNav || g_navMeshes.numMeshes == 0)
        return true;
    if (navMesh == NULL) {
        OvlActor* a = owner->actor;
        navMesh = g_navMeshes.FindMesh(owner->actor->team->id, a->pos, false, false);
        if (navMesh == NULL)
            return false;
    }
    s32 poly = navMesh->FindPoly(*pos, (s16)route.poly, false);
    if (poly >= 1 && navMesh->IsPolyOpenFor(poly, route.mask))
        return poly != 0;
    return false;
}

// Clears the brain's own part and sets its guards and defaults.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00097FDF) void SX3AIBrain::Init() {
    memset(&guard0, 0, 0x4A4);
    guard0 = 0x37373737;
    opinions.owner = this;
    m_2E0 = 30.0f;
    guard1 = 0x37373737;
    m_2BC = 60;
}

// ==== SX3AIBrain (2/4): steering ================================================================

// Tunables (.data 0x002D08D8-0x002D0900, between the RTTI descriptors).
PON_DATA(0x002D08D8) f32 g_aiSepBlend = 0.54f;      // Separate: lerp towards the push
PON_DATA(0x002D08DC) f32 g_aiSepScale = 2.0f;
PON_DATA(0x002D08E0) f32 g_aiSepAngle = 40.0f;      // only brains within this yaw
PON_DATA(0x002D08E4) f32 g_aiSepRange = 240.0f;
PON_DATA(0x002D08E8) f32 g_aiAvoidScale = 1.1f;     // AvoidTeam
PON_DATA(0x002D08EC) f32 g_aiAvoidSmooth = 0.92f;
PON_DATA(0x002D08F0) f32 g_aiAvoidBlend = 0.51f;
PON_DATA(0x002D08F4) f32 g_aiAvoidPush = 3.2f;
PON_DATA(0x002D08F8) f32 g_aiAvoidNear = 180.0f;
PON_DATA(0x002D08FC) f32 g_aiAvoidRange = 510.0f;
PON_DATA(0x002D0900) f32 g_aiAvoidAhead = 100.0f;
// Set once AvoidTeam has a smoothed avoidance to blend with.
PON_DATA(0x002FBE8C) u8 g_aiAvoidActive = 0;

// VectorMath.cpp (results through the hidden pointer, read back from EAX).
Vec3* Vec3_Lerp_0011302D(Vec3* out, f32 t, const Vec3* a, const Vec3* b);
PON_REF(0x0011302D, &Vec3_Lerp_0011302D);
bool Vec3_WithinDistance_00114096(Vec3 a, Vec3 b, f32 distance);
PON_REF(0x00114096, &Vec3_WithinDistance_00114096);
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);     // header helper (another file)
PON_REF(0x00019E36, &Vec3_Length_00019E36);
// AIHeader.cpp: the next team position after *cursor (zero at the end).
Vec3* AI_NextTeamPosition_00089227(Vec3* out, OvlHeader* h, void** cursor);
PON_REF(0x00089227, &AI_NextTeamPosition_00089227);
// Whether a point lies in a volume (hypothesis; outside the AI files).
bool Volume_Contains_000C2918(Vec3* p, void* volume, f32 margin);
PON_REF(0x000C2918, &Volume_Contains_000C2918);
PON_REF(0x00083595, &OvlHeader::WeaponCheck);
PON_REF(0x00083A70, &OvlHeader::Backward);
PON_REF(0x00083AA0, &OvlHeader::Left);
PON_REF(0x0008444F, &OvlHeader::GetPosition);
PON_REF(0x0008446F, &OvlHeader::GetPosition2);
PON_REF(0x0002E030, &OvlHeader::YawTo_0002E030);
PON_REF(0x000AF083, &OvlActor::IsPlayer_000AF083);

// Steers away from the other brains within g_aiSepRange and g_aiSepAngle of
// yaw: each adds its weighted direction to the sum and the opposite to its own
// `crowd`. Without any the direction is kept; else it is blended with the
// normalized sum. Returns out.
// PON_FIXTURE hdr: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000
// PON_FIXTURE hdr: poke=0x401100CC:{0|0x42C80000|0xC2480000} poke=0x401100D0:{0|0x41200000} poke=0x401100D4:{0|0x43480000|0xC3960000}
// PON_FIXTURE others: stub=0x0009D177:{0x40500000|0x4F000100|0x40600000|0|0x40500000|0}
// PON_FIXTURE others: poke=0x40500380:0x40510000 poke=0x40510060:0x40520000 poke=0x405200CC:{0x42480000|0|0x43960000|0xC2C80000}
// PON_FIXTURE others: poke=0x405200D0:{0|0x40A00000} poke=0x405200D4:{0x42C80000|0|0xC3480000|0x42480000}
// PON_FIXTURE others: poke=0x40600380:0x40610000 poke=0x40610060:0x40620000 poke=0x406200CC:{0x41200000|0xC3480000|0x447A0000}
// PON_FIXTURE others: poke=0x406200D0:{0x40400000|0} poke=0x406200D4:{0xC1A00000|0x41F00000|0}
// PON_TEST: conv=thiscall args=ptr,float,float,float ret=ptr seeds=256 use=hdr use=others execute=0x0008444F
// PON_TEST: stub=0x0002E030:f{0|10|-39|50|-100|nan} execute=0x00017DC0
PON_FUNC(0x00098029) Vec3* SX3AIBrain::Separate(Vec3* out, Vec3 dir) {
    Vec3 myPos;
    owner->GetPosition(&myPos);
    s32 count = 0;
    f32 rangeSq = g_aiSepRange * g_aiSepRange;
    Vec3 sum;
    sum.x = 0.0f;
    sum.y = 0.0f;
    sum.z = 0.0f;
    for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
        if (b == this)
            continue;
        Vec3 tmp;
        Vec3* q = b->owner->GetPosition(&tmp);
        Vec3 other;
        other.x = q->x;
        other.y = q->y;
        other.z = q->z;
        f32 d = (f32)Vec3_DistanceSq_00017DC0(&myPos, &other);
        x87 yaw = owner->YawTo_0002E030(&other);
        if (!(rangeSq > d))
            continue;
        if (!((double)g_aiSepAngle > fabs((double)yaw)))
            continue;
        f32 dist = (f32)sqrt((double)d);
        count++;
        f32 dz = myPos.z - other.z;
        f32 dx = myPos.x - other.x;
        f32 dy = myPos.y - other.y;
        f32 w = g_aiSepRange - dist;
        f32 inv = 1.0f / dist;
        f32 w2 = w * w / rangeSq;
        f32 nz = inv * dz;
        f32 nx = inv * dx;
        f32 ny = inv * dy;
        f32 f = g_aiSepScale * w2;
        sum.z = nz * f + sum.z;
        sum.x = nx * f + sum.x;
        sum.y = ny * f + sum.y;
        b->crowd.x += (0.0f - nx) * f;
        b->crowd.y += (0.0f - ny) * f;
        b->crowd.z += (0.0f - nz) * f;
    }
    if (count == 0) {
        separation.x = 0.0f;
        separation.y = 0.0f;
        separation.z = 0.0f;
        out->x = dir.x;
        out->y = dir.y;
        out->z = dir.z;
        return out;
    }
    sum.Normalize_00023E46();
    Vec3 tmp;
    Vec3* l = Vec3_Lerp_0011302D(&tmp, g_aiSepBlend, &dir, &sum);
    Vec3 r;
    r.x = l->x;
    r.y = l->y;
    r.z = l->z;
    r.Normalize_00023E46();
    separation.x = sum.x;
    separation.y = sum.y;
    separation.z = sum.z;
    out->x = r.x;
    out->y = r.y;
    out->z = r.z;
    return out;
}

// A point 160 behind and 320 to the side of brain `b` (`right` != 1 and
// `ahead` != 1 each flip the side).
// PON_TEST: conv=thiscall args=ptr,0x40000000,{0|1|2},{0|1|0x101} ret=ptr seeds=96 poke=0x40000380:0x40100000
// PON_TEST: poke=0x40100060:0x40110000 execute=0x0008444F,0x00083A70,0x00083AA0
PON_FUNC(0x000982F6) Vec3* SX3AIBrain::FlankPoint(Vec3* out, SX3AIBrain* b, u8 right, u8 ahead) {
    Vec3 left, back, pos;
    b->owner->Left(&left);
    b->owner->Backward(&back);
    b->owner->GetPosition(&pos);
    f32 bx = (0.0f - back.x) * 160.0f + pos.x;
    f32 by = pos.y + (0.0f - back.y) * 160.0f;
    f32 bz = pos.z + (0.0f - back.z) * 160.0f;
    f32 sx = left.x * 320.0f;
    f32 sy = left.y * 320.0f;
    f32 sz = left.z * 320.0f;
    if (right != 1) {
        sx = 0.0f - sx;
        sy = 0.0f - sy;
        sz = 0.0f - sz;
    }
    if (ahead != 1) {
        sx = 0.0f - sx;
        sy = 0.0f - sy;
        sz = 0.0f - sz;
    }
    out->x = bx + sx;
    out->y = sy + by;
    out->z = sz + bz;
    return out;
}

// Whether another living brain stands within 80 of the point 42 ahead in the
// direction the actor is moving (actor +0xA4). Without a move bit the
// direction is left unset (an original quirk; only harmless when no brain is
// tested).
// PON_FIXTURE crowd: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000
// PON_FIXTURE crowd: stub=0x0009D177:{0x40500000|0x4F000100|0x40600000|0|0x40500000|0} stub=0x00083AD0:{0|0|1|0}
// PON_FIXTURE crowd: poke=0x40500380:0x40510000 poke=0x40510060:0x40520000 poke=0x405200CC:{0x42480000|0|0x43960000|0xC2C80000}
// PON_FIXTURE crowd: poke=0x405200D4:{0x42C80000|0|0xC1A00000|0x42480000} poke=0x40600380:0x40610000 poke=0x40610060:0x40620000
// PON_FIXTURE crowd: poke=0x406200CC:{0x41200000|0xC1A00000|0x447A0000} poke=0x406200D4:{0xC1A00000|0x41F00000|0}
// PON_FIXTURE crowd: poke=0x405200D0:0 poke=0x406200D0:0 poke=0x401100D0:0 poke=0x401100D4:{0|0x42200000}
// PON_FIXTURE crowd: execute=0x0008444F,0x00083A70,0x00083AA0
// PON_TEST: conv=thiscall ret=bool seeds=256 use=crowd poke=0x401100A4:{1|2|4|8|3|0x10} poke=0x401100CC:{0|0x41200000|0xC1F00000}
PON_FUNC(0x00098431) bool SX3AIBrain::CrowdedAhead() {
    u32 bits = owner->actor->moveBits;
    Vec3 tmp;
    Vec3 dir;
    if (bits & 2) {
        Vec3* v = owner->Backward(&tmp);
        dir.x = 0.0f - v->x;
        dir.y = 0.0f - v->y;
        dir.z = 0.0f - v->z;
    } else if (bits & 8) {
        Vec3* v = owner->Left(&tmp);
        dir.x = 0.0f - v->x;
        dir.y = 0.0f - v->y;
        dir.z = 0.0f - v->z;
    } else if (bits & 4) {
        Vec3* v = owner->Left(&tmp);
        dir.x = v->x;
        dir.y = v->y;
        dir.z = v->z;
    } else if (bits & 1) {
        Vec3* v = owner->Backward(&tmp);
        dir.x = v->x;
        dir.y = v->y;
        dir.z = v->z;
    }
    Vec3 pos;
    owner->GetPosition(&pos);
    for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
        if (b->owner->IsDead() || b == this)
            continue;
        Vec3 other;
        b->owner->GetPosition(&other);
        Vec3 d;
        d.x = other.x - (dir.x * 42.0f + pos.x);
        d.y = other.y - (pos.y + dir.y * 42.0f);
        d.z = other.z - (pos.z + dir.z * 42.0f);
        if (80.0f > Vec3_Length_00019E36(&d))
            return true;
    }
    return false;
}

// The same test for a point `pos` instead of the actor's position.
// PON_TEST: conv=thiscall args=float,float,float ret=bool seeds=256 use=crowd
// PON_TEST: poke=0x401100A4:{1|2|4|8|3|0x10}
PON_FUNC(0x000985AB) bool SX3AIBrain::CrowdedAt(Vec3 pos) {
    u32 bits = owner->actor->moveBits;
    Vec3 tmp;
    Vec3 dir;
    if (bits & 2) {
        Vec3* v = owner->Backward(&tmp);
        dir.x = 0.0f - v->x;
        dir.y = 0.0f - v->y;
        dir.z = 0.0f - v->z;
    } else if (bits & 8) {
        Vec3* v = owner->Left(&tmp);
        dir.x = 0.0f - v->x;
        dir.y = 0.0f - v->y;
        dir.z = 0.0f - v->z;
    } else if (bits & 4) {
        Vec3* v = owner->Left(&tmp);
        dir.x = v->x;
        dir.y = v->y;
        dir.z = v->z;
    } else if (bits & 1) {
        Vec3* v = owner->Backward(&tmp);
        dir.x = v->x;
        dir.y = v->y;
        dir.z = v->z;
    }
    for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
        if (b->owner->IsDead() || b == this)
            continue;
        Vec3 other;
        b->owner->GetPosition(&other);
        Vec3 d;
        d.x = other.x - (dir.x * 42.0f + pos.x);
        d.y = other.y - (dir.y * 42.0f + pos.y);
        d.z = other.z - (dir.z * 42.0f + pos.z);
        if (80.0f > Vec3_Length_00019E36(&d))
            return true;
    }
    return false;
}

// The falloff of the team avoidance: (2 - d / near)^3 up to g_aiAvoidNear,
// then (1 - (d - near) / (range - near))^2 (in double).
static inline f32 AvoidFalloff(f32 d) {
    if (d > g_aiAvoidNear) {
        double t = 1.0 - ((double)d - g_aiAvoidNear) / ((double)g_aiAvoidRange - g_aiAvoidNear);
        return (f32)(t * t);
    }
    f32 s = 2.0f - d / g_aiAvoidNear;
    return s * s * s;
}

// Steers away from the team's positions near the point g_aiAvoidAhead behind
// the actor: the weighted sum is smoothed into `avoid` and blended with `dir`.
// Without positions in range `avoid` decays. Returns out.
// PON_FIXTURE avoid: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 execute=0x0008444F,0x00083A70
// PON_FIXTURE avoid: poke=0x401100CC:{0|0|0x42C80000} poke=0x401100D4:{0|0|0xC3960000} poke=0x002FBE8C:{0|1}
// PON_FIXTURE avoid: shallow=0x00089227 stub=0x0008518D:{0x40500000|0x40600000|0x40700000|0|0x40600000|0}
// PON_FIXTURE avoid: poke=0x40500004:{0x42480000|0|0x43960000|0x437A0000} poke=0x4050000C:{0x42C80000|0|0x42480000}
// PON_FIXTURE avoid: poke=0x40600004:{0x41200000|0xC3480000|0x44160000} poke=0x4060000C:{0xC1A00000|0x41F00000|0|0x432A0000}
// PON_FIXTURE avoid: poke=0x40700004:{0xC3160000|0x40A00000|0x43C80000} poke=0x4070000C:{0|0x42C80000}
// PON_FIXTURE avoid: poke=0x40500008:0 poke=0x40600008:0 poke=0x40700008:0 poke=0x401100D0:0
// PON_FIXTURE avoid: poke=0x40110060:{0|0|0x3F800000} poke=0x40110064:0 poke=0x40110068:{0|0x3F800000}
// PON_TEST: conv=thiscall args=ptr,float,float,float ret=ptr seeds=256 use=avoid execute=0x00017DC0
PON_FUNC(0x0009870A) Vec3* SX3AIBrain::AvoidTeam(Vec3* out, Vec3 dir) {
    Vec3 tmp;
    Vec3* b = owner->Backward(&tmp);
    Vec3 off;
    off.x = b->x * g_aiAvoidAhead;
    off.y = b->y * g_aiAvoidAhead;
    off.z = b->z * g_aiAvoidAhead;
    Vec3* p = owner->GetPosition(&tmp);
    Vec3 ahead;
    ahead.x = p->x + off.x;
    ahead.y = p->y + off.y;
    ahead.z = p->z + off.z;
    f32 rangeSq = g_aiAvoidRange * g_aiAvoidRange;
    Vec3 sum;
    sum.x = 0.0f;
    sum.y = 0.0f;
    sum.z = 0.0f;
    f32 nearest = 2.73e37f;
    s32 count = 0;
    void* cursor = NULL;
    Vec3 tp;
    AI_NextTeamPosition_00089227(&tp, owner, &cursor);
    Vec3 r;
    if (cursor != NULL) {
        do {
            x87 dsq = Vec3_DistanceSq_00017DC0(&ahead, &tp);
            if ((x87)rangeSq > dsq) {
                f32 dist = (f32)sqrt((double)dsq);
                f32 dx = ahead.x - tp.x;
                f32 dy = ahead.y - tp.y;
                f32 dz = ahead.z - tp.z;
                f32 w = g_aiAvoidRange - dist;
                f32 w2 = w * w / rangeSq;
                f32 inv = 1.0f / dist;
                f32 nx = inv * dx;
                f32 ny = inv * dy;
                f32 nz = inv * dz;
                if (nearest > dist)
                    nearest = dist;
                f32 k = AvoidFalloff(dist);
                f32 f = g_aiAvoidPush * w2 * k;
                sum.x = nx * f + sum.x;
                sum.y = ny * f + sum.y;
                sum.z = nz * f + sum.z;
                count++;
            }
            Vec3* q = AI_NextTeamPosition_00089227(&tmp, owner, &cursor);
            tp.x = q->x;
            tp.y = q->y;
            tp.z = q->z;
        } while (cursor != NULL);
        if (count != 0) {
            f32 k = AvoidFalloff(nearest);
            sum.Normalize_00023E46();
            Vec3 v;
            v.x = sum.x * k * g_aiAvoidScale;
            v.y = sum.y * k * g_aiAvoidScale;
            v.z = sum.z * k * g_aiAvoidScale;
            if (g_aiAvoidActive) {
                Vec3* l = Vec3_Lerp_0011302D(&tmp, g_aiAvoidSmooth, &v, &avoid);
                avoid = *l;
            } else {
                avoid.x = v.x;
                avoid.y = v.y;
                avoid.z = v.z;
            }
            g_aiAvoidActive = 1;
            Vec3* l = Vec3_Lerp_0011302D(&tmp, g_aiAvoidBlend, &avoid, &dir);
            r.x = l->x;
            r.y = l->y;
            r.z = l->z;
            r.Normalize_00023E46();
            g_aiAvoidActive = 1;
            out->x = r.x;
            out->y = r.y;
            out->z = r.z;
            return out;
        }
    }
    f32 s = g_aiAvoidSmooth;
    avoid.x = avoid.x * s;
    avoid.y = avoid.y * s;
    avoid.z = avoid.z * s;
    Vec3* l = Vec3_Lerp_0011302D(&tmp, g_aiAvoidBlend, &avoid, &dir);
    r.x = l->x;
    r.y = l->y;
    r.z = l->z;
    r.Normalize_00023E46();
    g_aiAvoidActive = 0;
    out->x = r.x;
    out->y = r.y;
    out->z = r.z;
    return out;
}

// Adds to `push` (normalized when longer than about 1); the last two
// arguments are not used.
// PON_TEST: conv=thiscall args=float,float,float,int,int ret=void seeds=128
// PON_TEST: poke=0x4F0003E4:{0|0x3F000000|0xBF400000} poke=0x4F0003E8:{0|0x3E800000} poke=0x4F0003EC:{0x3F000000|0}
PON_FUNC(0x00098B5A) void SX3AIBrain::AddPush(Vec3 v, s32 a4, s32 a5) {
    events |= 0x200;
    push.x = push.x + v.x;
    push.y = v.y + push.y;
    push.z = v.z + push.z;
    if (push.z * push.z + push.y * push.y + push.x * push.x > 1.01f)
        push.Normalize_00023E46();
}

// 1 when the brain ignores `a`: blocked (bit 0), the player while debug
// +0xF4 is set, debug +0xB8, flags 0xC00000, else the actor's flag 4 (+0x88).
// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=128 poke=0x002EF594:0x40300000
// PON_TEST: poke=0x4F000184:{0|1|0x100} poke=0x4F00018C:{0|1} poke=0x403000F4:{0|1} poke=0x403000B8:{0|0|1}
// PON_TEST: poke=0x4F000108:{0|0x400000|0x800000} poke=0x40000088:{0|4|0xFB|0xFF} stub=0x000AF083:{0|1}
PON_FUNC(0x00098BC5) u8 SX3AIBrain::Ignores(OvlActor* a) {
    if (((u8)blocks | (u8)lockBits) & 1)
        return 1;
    if (Ovl_Debug(0xF4) != 0 && a->IsPlayer_000AF083())
        return 1;
    if (Ovl_Debug(0xB8) != 0)
        return 1;
    if (flags & 0xC00000)
        return 1;
    return ((u8)a->m_88 >> 2) & 1;
}

// Where the brain believes `h`'s actor is: allies are seen (true), others
// come from the opinions (true) or are taken as seen (false).
// PON_TEST: conv=thiscall args={0x40000000|0x40000000|0},ptr ret=bool seeds=96 stub=0x0009C298:{0|1}
// PON_TEST: stub=0x0009C0DC:{0x40500000|0} poke=0x40500004:float poke=0x40500008:int poke=0x4050000C:int
PON_FUNC(0x00098C1E) bool SX3AIBrain::TargetVector(OvlHeader* h, Vec3* out) {
    if (h == NULL)
        return false;
    u8 r;
    if (IsAlly(h->brain)) {
        r = 1;
    } else {
        SX3AIOpinion* o = opinions.Find(h);
        if (o != NULL) {
            *out = o->pos;
            return true;
        }
        r = 0;
    }
    h->GetPosition2(out);
    return r;
}

// Whether `pos` lies within the brain's tether: kind 1 within the actor's
// radius (+ margin), kind 2 inside the volume. Mode 5 within 45 updates of
// being hurt widens the margin to 480; mode 2 also accepts the actor's own
// position (when its weapon is ready) or the point 200 from it towards pos.
// PON_FIXTURE teth: poke=0x4F0007D8:{0|0x10064|0x20064|0x10000|0x1FFFF|0x20000|0x50064} poke=0x4F0007D0:{0x40500000|0}
// PON_FIXTURE teth: poke=0x4F0007CC:{0x40600000|0} poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000
// PON_FIXTURE teth: stub=0x00083751:{0|1} stub=0x00083595:{0|1} stub=0x00114096:{0|1|0|0} stub=0x000C2918:{0|0|1}
// PON_FIXTURE teth: execute=0x0008444F
// PON_TEST: conv=thiscall args=ptr,{0|2|5|2|5},{0|0x3FC00000|0xC0400000|0x4E6E6B28} ret=bool seeds=256 use=teth
PON_FUNC(0x00098C7F) bool SX3AIBrain::InTether(Vec3* pos, s32 mode, f32 margin) {
    for (;;) {
        if (tetherKind == 0)
            return true;
        if (mode != 5)
            break;
        if (!owner->IsRecent(0x2D))
            goto check;
        margin = 480.0f;
        mode = 0;
    }
    if (mode == 2) {
        if (InTether(pos, 0, 0.0f))
            return true;
        if (!owner->WeaponCheck())
            return false;
        Vec3 tmp;
        if (InTether(owner->GetPosition(&tmp), 0, 0.0f))
            return true;
        Vec3* p = owner->GetPosition(&tmp);
        Vec3 d;
        d.z = pos->z - p->z;
        d.y = pos->y - p->y;
        d.x = pos->x - p->x;
        d.Normalize_00023E46();
        d.x *= 200.0f;
        d.y *= 200.0f;
        d.z *= 200.0f;
        return InTether(&d, 0, 0.0f);
    }
check:
    if (tetherKind == 1) {
        OvlActor* a = tetherActor;
        if (a == NULL)
            return true;
        return Vec3_WithinDistance_00114096(*pos, a->pos, (f32)((x87)(s32)tetherRadius + (x87)margin));
    }
    if (tetherKind != 2)
        return true;
    void* volume = tetherVolume;
    if (volume == NULL)
        return true;
    Vec3 q;
    q.x = pos->x;
    q.z = pos->z;
    q.y = pos->y + 9.6f;
    return Volume_Contains_000C2918(&q, volume, margin);
}

// ==== SX3AIBrain (3/4): tether, goals, the action queue ============================================

// VectorMath.cpp / other files (results through the hidden pointer, read back from EAX).
Vec3* Vec3_ClampToSphere_00114221(Vec3* out, const Vec3* p, const Vec3* center, f32 radius);
PON_REF(0x00114221, &Vec3_ClampToSphere_00114221);
Vec3* Volume_Clamp_000C29E3(Vec3* out, const Vec3* p, void* volume);    // hypothesis
PON_REF(0x000C29E3, &Volume_Clamp_000C29E3);
Vec2* __thiscall Vec3_XZ_00113018(const Vec3* v, Vec2* out);
PON_REF(0x00113018, &Vec3_XZ_00113018);
Vec2* AI_FlatFacing_00022DA9(Vec2* out, OvlActor* actor);   // the actor's facing in the XZ plane
PON_REF(0x00022DA9, &AI_FlatFacing_00022DA9);
OvlActor* Actor_FromHandle_000ABBBE(s32 handle);            // hypothesis
PON_REF(0x000ABBBE, &Actor_FromHandle_000ABBBE);
void Actor_Print_000AF45D(OvlActor* actor);                 // prints the actor (hypothesis)
PON_REF(0x000AF45D, &Actor_Print_000AF45D);

// SX3NavMesh methods that return a Vec3, declared with the hidden pointer
// (the original reads the result back from EAX).
struct OvlNavMesh {
    Vec3* ProjectOntoPoly(Vec3* out, const Vec3* p, s32 poly);     // 0x000A07FF
    Vec3* ClampToPoly(Vec3* out, const Vec3* p, s32 poly);         // 0x000A08D7
};
PON_REF(0x000A07FF, &OvlNavMesh::ProjectOntoPoly);
PON_REF(0x000A08D7, &OvlNavMesh::ClampToPoly);

// "Tether ID#%i to #%i": the brain's number and the actor's handle. The NULL
// message has a %i without an argument (original).
// PON_TEST: conv=thiscall args={0x40000000|0x40000000|0},{100|0|-5|0x12345} ret=void use=gp
PON_FUNC(0x00098E6A) void SX3AIBrain::TetherToActor(OvlActor* actor, s32 radius) {
    if (actor == NULL) {
        RimTrace("Subject AI #%i was told to tether to a NULL actor. Cancelling tether\n");
        return;
    }
    if (radius <= 0) {
        RimTrace("Tether with negative (or 0) radius! Tether Canceled. (Tether ID#%i to #%i)\n", id, actor->m_14C);
        return;
    }
    tetherActor = NULL;
    tetherKind = 0;
    tetherVolume = NULL;
    tetherTime = Ovl_LevelTime();
    tetherKind = 1;
    tetherActor = actor;
    tetherRadius = (u16)radius;
}

// PON_TEST: conv=thiscall args=ptr ret=void use=gp
PON_FUNC(0x00098EE1) void SX3AIBrain::TetherToVolume(void* volume) {
    tetherActor = NULL;
    tetherVolume = NULL;
    tetherKind = 0;
    tetherTime = Ovl_LevelTime();
    tetherKind = 2;
    tetherVolume = volume;
}

// `p` moved into the tether (kind 2: 4.6 higher). Returns out.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=96 use=teth stub=0x00114221:{0x40700000} stub=0x000C29E3:{0x40700000}
PON_FUNC(0x00098F1A) Vec3* SX3AIBrain::ClampToTether(Vec3* out, Vec3* p) {
    Vec3 tmp;
    if (tetherKind != 0) {
        if (tetherKind == 1) {
            OvlActor* a = tetherActor;
            if (a != NULL) {
                Vec3* r = Vec3_ClampToSphere_00114221(&tmp, p, &a->pos, (f32)(s32)tetherRadius);
                f32 y = r->y;
                out->x = r->x;
                out->y = y;
                out->z = r->z;
                return out;
            }
        } else if (tetherKind == 2) {
            void* volume = tetherVolume;
            if (volume != NULL) {
                Vec3* r = Volume_Clamp_000C29E3(&tmp, p, volume);
                f32 y = r->y + 4.6f;
                out->x = r->x;
                out->y = y;
                out->z = r->z;
                return out;
            }
        }
    }
    *out = *p;
    return out;
}

// Dot product of brain b's backward direction with the unit direction from
// it to `p` (x87, unrounded).
// PON_TEST: conv=thiscall args=0x40000000,float,float,float ret=double seeds=128 poke=0x40000380:0x40100000
// PON_TEST: poke=0x40100060:0x40110000 execute=0x0008444F,0x00083A70 stub=0x00023E46:f{1}
PON_FUNC(0x00098FCA) x87 SX3AIBrain::DotBack(SX3AIBrain* b, Vec3 p) {
    Vec3 pos, back, d;
    b->owner->GetPosition(&pos);
    b->owner->Backward(&back);
    d.x = (f32)((x87)p.x - (x87)pos.x);
    d.y = (f32)((x87)p.y - (x87)pos.y);
    d.z = (f32)((x87)p.z - (x87)pos.z);
    d.Normalize_00023E46();
    return (x87)back.z * d.z + (x87)back.y * d.y + (x87)d.x * back.x;
}

// The same with brain b's left direction.
// PON_TEST: conv=thiscall args=0x40000000,float,float,float ret=double seeds=128 poke=0x40000380:0x40100000
// PON_TEST: poke=0x40100060:0x40110000 execute=0x0008444F,0x00083AA0 stub=0x00023E46:f{1}
PON_FUNC(0x00099030) x87 SX3AIBrain::DotLeft(SX3AIBrain* b, Vec3 p) {
    Vec3 pos, left, d;
    b->owner->GetPosition(&pos);
    b->owner->Left(&left);
    d.x = (f32)((x87)p.x - (x87)pos.x);
    d.y = (f32)((x87)p.y - (x87)pos.y);
    d.z = (f32)((x87)p.z - (x87)pos.z);
    d.Normalize_00023E46();
    return (x87)left.z * d.z + (x87)left.y * d.y + (x87)d.x * left.x;
}

// Sets the route's goal to `pos` (mode 2: unchanged) or to the nearest point
// of the tether on the meshes; when that is outside the tether the open
// polygon nearest to it (not more than 150 below it) inside the tether is
// taken. Returns 1, or -1 when no goal was found; `out` gets the point.
// PON_FIXTURE goal: this=0x4F000100 poke=0x00303AF0:{1|0|1|1} poke=0x4F000378:{0|0|0|1}
// PON_FIXTURE goal: poke=0x4F000364:{0x1000|0x0001|0x2000} poke=0x00300830:0x40500000 poke=0x00300834:0x40500000
// PON_FIXTURE goal: poke=0x00300838:0x40500000 poke=0x40500000:{0|2|4} poke=0x40500004:0x40600000
// PON_FIXTURE goal: poke=0x40600028:{0|0x43000000|0xC3000000} poke=0x4060004C:{0x43000000|0xC3480000}
// PON_FIXTURE goal: poke=0x40600070:0x41200000 stub=0x000A0921:{0|1}
// PON_FIXTURE goal: stub=0x000A3839:{-1|0|1|-1|-2} stub=0x000A0A75:{0|2|3} stub=0x000A03B0:{0|1}
// PON_FIXTURE goal: stub=0x00098C7F:{0|0|1|0} stub=0x000A06E9:{1|0|1} stub=0x00017DC0:f{100|1e9|50|nan|3e37}
// PON_FIXTURE goal: stub=0x00098F1A:{0x40700000} stub=0x000A07FF:{0x40700000} stub=0x000A08D7:{0x40700000}
// PON_FIXTURE goal: poke=0x40700004:{0x43000000|0x43C80000|0}
// PON_TEST: conv=thiscall args=ptr,{0|2|1|5},ptr ret=int seeds=256 use=goal
PON_FUNC(0x00099096) s32 SX3AIBrain::SetGoal(Vec3* pos, s32 mode, Vec3* out) {
    *out = *pos;
    if (mode == 2)
        return g_navMeshes.SetGoal(&route, *pos);
    Vec3 tmp;
    Vec3* c = ClampToTether(&tmp, pos);
    out->x = c->x;
    out->y = c->y;
    out->z = c->z;
    f32 y = out->y;
    if (noNav || g_navMeshes.numMeshes <= 0)
        return 1;
    if (g_navMeshes.SetGoal(&route, *out) == -1) {
        if (g_navMeshes.SetGoal(&route, *pos) < 0)
            return -1;
        if (route.goalPoly == 0)
            route.goalPoly = (u8)g_navMeshes.meshes[route.goalMesh]->FindNearestEdgePoly(*out, false);
        Vec3 tmp2;
        c = ClampToTether(&tmp2, pos);
        out->x = c->x;
        out->y = c->y;
        out->z = c->z;
    }
    Vec3 t;
    c = ((OvlNavMesh*)g_navMeshes.meshes[route.goalMesh])->ProjectOntoPoly(&t, out, route.goalPoly);
    out->x = c->x;
    out->y = c->y;
    out->z = c->z;
    if (!g_navMeshes.meshes[route.goalMesh]->polys[route.goalPoly].Contains(out)) {
        c = ((OvlNavMesh*)g_navMeshes.meshes[route.goalMesh])->ClampToPoly(&t, out, route.goalPoly);
        out->x = c->x;
        out->y = c->y;
        out->z = c->z;
    }
    SX3NavMesh* mesh = g_navMeshes.meshes[route.goalMesh];
    if (InTether(out, mode, 101.0f))
        return 1;
    y = y - 150.0f;
    s32 best = 0;
    f32 bestDist = 2.73e37f;
    for (s32 i = 1; i < mesh->numPolys; i++) {
        if (!mesh->IsPolyOpen(i))
            continue;
        Vec3* center = (Vec3*)((u8*)mesh->polys + i * 0x24);
        if (y > center->y)
            continue;
        f32 d = (f32)Vec3_DistanceSq_00017DC0(center, out);
        if (d >= bestDist)
            continue;
        if (!InTether(center, 0, 0.0f))
            continue;
        bestDist = d;
        best = i;
    }
    if (best == 0)
        return -1;
    Vec3* center = &mesh->polys[best].center;
    out->x = center->x;
    out->y = center->y;
    out->z = center->z;
    return 1;
}

// PON_TEST: conv=thiscall args=float,float,float ret=bool seeds=96 poke=0x4F000359:{0x500|0x505|0x003}
// PON_TEST: poke=0x4F000344:{0x40200000|0} stub=0x00098C7F:{0|1|1} stub=0x00097F0C:{0|1}
PON_FUNC(0x00099360) bool SX3AIBrain::CanReach(Vec3 pos) {
    if (route.mesh != route.goalMesh)
        return false;
    if (!InTether(&pos, 0, 0.0f))
        return false;
    if (navMesh == NULL)
        return false;
    if (!IsReachable(&pos))
        return false;
    return true;
}

// Queues an action at the back (or the front) of the 14-slot ring, from the
// "next action" fields; kind 0xFF queues the current action again. A full
// queue drops it (the front reports an overflow).
// PON_FIXTURE enq: poke=0x4F000380:0x40100000 stub=0x00083AD0:{0|0|1|0} poke=0x002EF594:0x40300000
// PON_FIXTURE enq: poke=0x403000B4:{0|1} poke=0x4F000590:{0|5|13|3|12} poke=0x4F000594:{0|6|0|4|13|1}
// PON_TEST: conv=thiscall args={0xFF|5|0x12|0x1FF},int,int,{0|1|2},{0|1|3},{0|1|0|0x100|1|1} ret=void seeds=512
// The overflow message's call shares its cleanup with the next call, so the
// harness takes a stale word for a second RimTrace argument: masked.
// PON_TEST: use=enq use=gp argmask=0x00117227:1:0
PON_FUNC(0x000993AA) void SX3AIBrain::Enqueue(s32 kind, s32 arg, s32 a3, u8 a4, u8 a5, u8 front) {
    if (owner->IsDead()) {
        RimTrace("Attempt to Enqueue a command on a dead AI (# %i). Command ignored.\n", id);
        return;
    }
    s32 slot;
    if (front) {
        if (--queueHead == -1)
            queueHead = 13;
        slot = queueHead;
        if (queueTail == slot) {
            if (Ovl_Debug(0xB4) == 0) {
                RimTrace("Action Queue Overflow in AI:");
                Actor_Print_000AF45D(owner->actor);
            }
            if (++queueHead == 14)
                queueHead = 0;
            return;
        }
    } else {
        slot = queueTail;
        queueTail = slot + 1;
        if (slot + 1 == 14)
            queueTail = 0;
        if (queueTail == queueHead) {
            s32 t = queueTail - 1;
            queueTail = t;
            if (t == -1)
                queueTail = 13;
            return;
        }
    }
    SX3AIAction* a = &queue[slot];
    if (kind == 0xFF) {
        memcpy(a, &current, sizeof(SX3AIAction));
        RecordHistory(a, 2);
    } else {
        a->kind = (u8)kind;
        a->arg = nextArg;
        a->flags = (u8)(a4 * 4 + (u8)nextFlags + a5);
        a->m_08 = a3;
        a->pos = nextPos;
        RecordHistory(a, 0);
    }
}

// Whether an action can run now: 1 yes (kinds 9-12, 4-8 unless m_33E), 0 no,
// 2 started (kinds 0, 3, 0x2D, 0x2E press pad bits unless blocked; 0x23 with
// flag 0x20), -1 for kind 0x1B. The 0x2F test can never be reached (the kind
// is 0, 3, 0x2D or 0x2E there).
// dead: 0x000995BA-0x000995C3 is the 0x2F branch inside the block only kinds
// 0, 3, 0x2D and 0x2E reach (the switch above sends 0x2F to "return 0").
// PON_TEST: conv=thiscall args=ptr ret=int seeds=256 dead=0x000995BA-0x000995C3
// PON_TEST: poke=0x40000100:{0|1|3|4|8|9|0xA|0xB|0xC|0x1B|0x23|0x2C|0x2D|0x2E|0x2F|0x30}
// PON_TEST: poke=0x4F00043E:{0|1} poke=0x4F000108:{0|0x20|0xF20} poke=0x4F000184:{0|0x800|0x8000000}
// PON_TEST: poke=0x4F00018C:{0|0x800|0x8000000}
PON_FUNC(0x00099506) s32 SX3AIBrain::CheckAction(SX3AIAction* a) {
    u8 k = a->kind;
    switch (k) {
    case 9:
    case 10:
    case 11:
    case 12:
        return 1;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        if (!m_33E)
            return 1;
        flags &= 0xFFFFF0FF;
        return 0;
    case 0x1B:
        return -1;
    case 0x23:
        if (flags & 0x20) {
            pad |= 0x200;
            return 2;
        }
        flags &= 0xFFFFF0FF;
        return 0;
    case 0:
    case 3:
    case 0x2D:
    case 0x2E:
        if (((u8)(lockBits >> 27) | (u8)(blocks >> 27)) & 1)
            return 0;
        if (k == 0x2E && (((u8)(lockBits >> 11) | (u8)(blocks >> 11)) & 1))
            return 0;
        if (k == 0x2D)
            pad |= 0x2000;
        if (flags & 0x20)
            pad |= 0x400000;
        if (a->kind == 0x2F && !TargetKnown())
            return 0;
        pad |= 0x40;
        return 2;
    }
    return 0;
}

// The heading (degrees) the current action wants: towards its point (0xA,
// 0xB) or actor (0xC; the actor's own facing without one), its argument
// (9), else 0.
// PON_TEST: conv=thiscall ret=double seeds=128 poke=0x4F000598:{0xA|0xB|9|0xC|0xC|0} poke=0x4F00059C:{5|-90|400}
// PON_TEST: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 stub=0x000ABBBE:{0|0x40500000}
// PON_TEST: execute=0x0008444F stub=0x00113018:{0x40600000} stub=0x00022DA9:{0x40600000}
PON_FUNC(0x000995FD) x87 SX3AIBrain::ActionHeading() {
    u8 k = current.kind;
    Vec3 pos;
    Vec3* p;
    Vec3* t;
    if (k == 0xA || k == 0xB) {
        p = owner->GetPosition(&pos);
        t = &current.pos;
    } else if (k == 9) {
        return (x87)current.arg;
    } else if (k == 0xC) {
        OvlActor* a = Actor_FromHandle_000ABBBE(current.arg);
        if (a == NULL) {
            Vec2 f;
            AI_FlatFacing_00022DA9(&f, owner->actor);
            return f.HeadingDegrees();
        }
        p = owner->GetPosition(&pos);
        t = &a->pos;
    } else {
        return 0.0f;
    }
    Vec3 d;
    d.z = t->z - p->z;
    d.y = t->y - p->y;
    d.x = t->x - p->x;
    Vec2 xz;
    return Vec3_XZ_00113018(&d, &xz)->HeadingDegrees();
}

// PON_TEST: conv=thiscall ret=bool seeds=128 poke=0x4F000108:{0|0x100|0xF00} poke=0x4F000598:{0|3|0x2D|0x2E|0x2F|1}
// PON_TEST: poke=0x4F000184:{0|0x800} poke=0x4F00018C:{0|0x800} poke=0x4F0003A8:{4|1} poke=0x4F0003B0:{1|0}
// PON_TEST: poke=0x4F000380:0x40100000 poke=0x401002AC:{0x40200000|0} poke=0x40200000:{0x2000|0}
// PON_TEST: stub=0x00097CC6:{0|1}
PON_FUNC(0x000996C9) bool SX3AIBrain::IsBusy() {
    if (flags & 0xF00) {
        u8 k = current.kind;
        if (k == 3 || k == 0 || k == 0x2D)
            return true;
    }
    if (current.kind == 0x2E && !((((u8)(blocks >> 11)) | (u8)(lockBits >> 11)) & 1))
        return true;
    if (state == 4 && mode == 1) {
        u8* node = owner->m_2AC;
        if (node != NULL && (node[1] & 0x20) && TargetKnown())
            return true;
    }
    if (current.kind == 0x2F && TargetKnown())
        return true;
    return false;
}

// Ends a finished wait; on narrow paths (corridor width below 151) the actor
// sets control bit 0x100000. While waiting the controls are frozen (false);
// else whether the current action may go on.
// PON_TEST: conv=thiscall ret=bool seeds=256 use=gp poke=0x407006B0:{0|100|200} poke=0x4F000418:{50|150|300}
// PON_TEST: poke=0x4F00041C:{0|1} poke=0x4F000108:{0|0x20|0x120|0x100} poke=0x4F000380:0x40100000
// PON_TEST: poke=0x401002C8:{0x40200000|0} poke=0x40200038:0x40300000 poke=0x403000C0:{0x42C80000|0x43480000}
// PON_TEST: poke=0x40100060:0x40400000 poke=0x4F0005B0:{0|0|50|150} stub=0x00099506:{0|1|2|-1|3}
PON_FUNC(0x00099754) bool SX3AIBrain::UpdateWait() {
    s32 now = Ovl_LevelTime();
    if (now >= waitUntil && waiting) {
        waiting = 0;
        waitUntil = 0;
    }
    if (flags & 0x20) {
        OvlPath* path = owner->path;
        if (path != NULL && 151.0f > path->info->m_C0)
            owner->actor->control |= 0x100000;
    }
    if (waiting) {
        owner->actor->moveBits = owner->actor->control;
        owner->actor->control &= 0x8100000;
        m_33E = 0;
        return false;
    }
    if (!(flags & 0xF00)) {
        m_33E = 0;
        return true;
    }
    s32 r = CheckAction(&current);
    s32 t = m_4B0;
    m_33E = 0;
    if (t != 0) {
        if (t > now) {
            if (r == 0 || r == 2)
                return true;
            return false;
        }
        flags &= 0xFFFFF0FF;
        m_4B0 = 0;
        return true;
    }
    if (r == 0 || r == 1)
        return true;
    if (r == -1)
        return false;
    return true;
}

// Slot 0 of the SX3AIBrain, SX3AICombatantBase, SX3AIFactionController and
// SX3AISquad vftables (one folded body): the destructors of these classes
// have nothing of their own, so ~SX3AIEntity is called out of line.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x00099845) void* __thiscall SX3AICombatantBase_ScalarDeletingDtor_00099845(SX3AIEntity* self, u32 flags) {
    self->SX3AIEntity::~SX3AIEntity();
    if (flags & 1)
        operator delete(self);
    return self;
}

// "AI_Brain" (SX2AI.cpp's AI_CreateHeader allocates it).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00099861) SX3AIBrain::SX3AIBrain(OvlHeader* o) {
    VectorConstructorIterator_00011087(queue, sizeof(SX3AIAction), 14, (void*)&EmptyCtor_000FA33B);
    VectorConstructorIterator_00011087(history, sizeof(SX3AIHistory), 16, (void*)&EmptyCtor_000FA33B);
    Init();
    owner = o;
}

// ==== SX3AIBrain (4/4): moving ======================================================================

PON_REF(0x0008444F, &OvlHeader::GetPositionV);
PON_REF(0x00097839, &OvlHeader::Fn_00097839);

// A flanking point for brain b: when the actor, `dist` x 5 along `dir`, would
// come within `dist` of b (not the player) from behind it, the point beside b
// (FlankPoint) on the side the actor and the header's point +0x28C are on;
// else zero.
// PON_FIXTURE flank: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 poke=0x40000380:0x40200000
// PON_FIXTURE flank: poke=0x40200060:0x40210000 poke=0x4011016C:0x40100000 execute=0x0008444F
// PON_FIXTURE flank: poke=0x002EEC54:0x40700000 poke=0x40700144:{0|0x40210000|0}
// PON_FIXTURE flank: stub=0x00019E36:f{1|100|0.5|nan} stub=0x00098FCA:f{-1|0.5|0|-0.25|nan}
// PON_FIXTURE flank: stub=0x00099030:f{1|-1|0|0.5|-0.5|nan} stub=0x000982F6:{0x40600000}
// PON_TEST: conv=thiscall args=ptr,0x40000000,float,float,float,{0x40000000|0x42480000|0} ret=ptr seeds=256 use=flank
PON_FUNC(0x000998CC) Vec3* SX3AIBrain::FlankTowards(Vec3* out, SX3AIBrain* b, Vec3 dir, f32 dist) {
    Vec3 tmp;
    Vec3* p = owner->GetPosition(&tmp);
    f32 s = dist * 5.0f;
    dir.x = dir.x * s + p->x;
    dir.y = dir.y * s + p->y;
    dir.z = dir.z * s + p->z;
    Vec3* q = b->owner->GetPosition(&tmp);
    dir.x = dir.x - q->x;
    dir.y = dir.y - q->y;
    dir.z = dir.z - q->z;
    if (dist > Vec3_Length_00019E36(&dir) && b->owner->actor != (OvlActor*)g_gamePointers->playerActor &&
        0.0f > DotBack(b, owner->GetPositionV())) {
        dir = owner->actor->header->m_28C;
        Vec3* r;
        if (DotLeft(b, owner->GetPositionV()) > 0.0f) {
            r = FlankPoint(&dir, b, 1, DotLeft(b, dir) > 0.0f);
        } else {
            Vec3 hp = owner->actor->header->m_28C;
            r = FlankPoint(&dir, b, 0, DotLeft(b, hp) > 0.0f);
        }
        f32 x = r->x;
        out->y = r->y;
        out->z = r->z;
        out->x = x;
        return out;
    }
    out->y = 0.0f;
    out->z = 0.0f;
    out->x = 0.0f;
    return out;
}

// Starts moving to `pos` (mode: 2 to the target, 4, 5, 9, 10 a weapon, ...):
// stops the old move, keeps the goal inside the tether and on the meshes, and
// sets the header's goal (+0x214, 1e-5 higher). False when the goal is
// refused (outside the tether, or on no mesh).
// PON_FIXTURE move: poke=0x4F000380:0x40100000 poke=0x40100314:{0x0303|0x0909|0x0101|0x0202} poke=0x401001B4:int
// PON_FIXTURE move: poke=0x00303AF0:{1|0|1|1} poke=0x4F000378:{0|0|0|1} poke=0x002EEC54:0x40700000
// PON_FIXTURE move: poke=0x40700004:{0|0x20|5} poke=0x4F000394:{0|0x20} poke=0x4F000364:{0x1000|0x0001|0x2000}
// PON_FIXTURE move: poke=0x00300830:0x40500000 poke=0x00300834:0x40500000 poke=0x40500004:0x40600000
// PON_FIXTURE move: stub=0x00098C7F:{0|1|1|0} stub=0x00099096:{-1|1|1} stub=0x000A06E9:{1|0|1} stub=0x000A03B0:{0|1}
// PON_FIXTURE move: stub=0x000A3839:{-1|0|1|1} stub=0x000A08D7:{0x40800000} stub=0x000A07FF:{0x40800000}
// PON_TEST: conv=thiscall args=float,float,float,{2|4|5|9|10|1},int ret=bool seeds=256 use=move
PON_FUNC(0x00099AEB) bool SX3AIBrain::MoveTo(Vec3 pos, s32 mode, OvlActor* target) {
    if ((mode == 2 || owner->m_314 == 9) && !InTether(&pos, mode, 0.0f))
        return false;
    u8 wasThree = owner->m_314 == 3;
    StopMove(mode == 4, wasThree, true);
    pad |= 0x8000;
    moving = 1;
    owner->m_314 = (u8)mode;
    owner->m_315 = (u8)mode;
    if (mode == 2) {
        owner->m_30C = owner->target;
        target = owner->target;
    } else if (mode != 5) {
        SetFlags_000629AD(1);
    }
    Vec3 p = pos;
    owner->Fn_00097839(&p);
    if (mode != 4 && !InTether(&p, mode, 30.0f)) {
        route.ClearState();
        if (SetGoal(&p, mode, &p) == -1) {
            AI_ReportCurrent_0009D13E(id);
            RimTrace("AI #%i, Destination much too far off legal area, ( %i, %i, %i ) \n", id, (s32)pos.x, (s32)pos.y,
                     (s32)(0.0f - pos.z));
        } else if (g_navMeshes.meshes[route.goalMesh] != NULL &&
                   g_navMeshes.meshes[route.goalMesh]->IsPolyOpen(route.goalPoly) &&
                   !g_navMeshes.meshes[route.goalMesh]->polys[route.goalPoly].Contains(&p)) {
            Vec3 t;
            Vec3* c = ((OvlNavMesh*)g_navMeshes.meshes[route.goalMesh])->ClampToPoly(&t, &p, route.goalPoly);
            p.x = c->x;
            p.y = c->y;
            p.z = c->z;
        }
    }
    f32 y, z;
    if (!noNav) {
        if (g_navMeshes.numMeshes > 0) {
            route.ClearState();
            if (g_navMeshes.SetGoal(&route, p) == -1) {
                RimTrace("AI# %i could not find a reasonable spot for this location on any mesh. AI will Not move\n",
                         id);
                if (mode == 10)
                    RimTrace("WARNING! AI# %i found a weapon in an illegal area, possibly under world\n");
                owner->goal = pos;
                StopMove(false, false, true);
                return false;
            }
            Vec3 t;
            Vec3* c = ((OvlNavMesh*)g_navMeshes.meshes[route.goalMesh])->ProjectOntoPoly(&t, &p, route.goalPoly);
            p.x = c->x;
            y = c->y;
            z = c->z;
            goto done;
        }
    } else if (g_navMeshes.numMeshes > 0) {
        goto guess;
    }
    if (((Ovl_Clock() ^ id) & 0x1F) == 0)
        RimTrace("WARNING!!! No Nav mesh loaded in this level! AI will guess where to go...\n");
guess:
    p.x = pos.x;
    z = pos.z;
    y = pos.y;
done:
    pad |= 0x8000;
    p.y = y + 1e-5f;
    moving = 1;
    p.z = z;
    owner->m_30C = target;
    owner->goal = p;
    return true;
}

// Moves the current goal to `pos` (kept inside the tether and on the mesh).
// PON_FIXTURE upd: poke=0x4F000380:0x40100000 poke=0x40100314:{0x0303|0x0909|0x0402|0x0202}
// PON_FIXTURE upd: poke=0x00300830:0x40500000 poke=0x00300834:{0x40500000|0} poke=0x4F000364:{0x1000|0x0001}
// PON_FIXTURE upd: stub=0x00098C7F:{0|1|1|0} stub=0x00099096:{-1|1|1} stub=0x000A06E9:{1|0|1} stub=0x000A08D7:{0x40800000}
// PON_TEST: conv=thiscall args=ptr,{0|2|9} ret=void seeds=128 use=upd
PON_FUNC(0x00099E77) void SX3AIBrain::UpdateGoal(Vec3* pos, s32 mode) {
    s8 m = (s8)owner->m_314;
    if ((m == 2 || m == 9) && !InTether(pos, m, 0.0f))
        return;
    Vec3 p;
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    route.ClearState();
    if (owner->m_315 != 4 && !InTether(&p, mode, 0.0f)) {
        route.ClearState();
        if (SetGoal(pos, (s8)owner->m_314, &p) == -1)
            return;
        if (g_navMeshes.meshes[route.goalMesh] != NULL &&
            g_navMeshes.meshes[route.goalMesh]->IsPolyOpen(route.goalPoly)) {
            Vec3 t;
            Vec3* c = ((OvlNavMesh*)g_navMeshes.meshes[route.goalMesh])->ClampToPoly(&t, &p, route.goalPoly);
            p.x = c->x;
            p.y = c->y;
            p.z = c->z;
        }
    }
    owner->goal = p;
}

// The queueing wrappers set the "next action" fields Enqueue copies.
// PON_TEST: conv=thiscall args=int,int,float,float,float,int,int ret=void
PON_FUNC(0x00099FC7) void SX3AIBrain::EnqueueAt(s32 kind, s32 arg, Vec3 pos, s32 a3, u8 a5) {
    nextPos = pos;
    nextArg = arg;
    nextFlags = 0;
    Enqueue(kind, arg, a3, 0, a5, 0);
}

// PON_TEST: conv=thiscall args=int,int,int,int ret=void
PON_FUNC(0x0009A013) void SX3AIBrain::EnqueueArg(s32 kind, s32 arg, s32 a3, u8 a5) {
    nextArg = arg;
    nextPos.x = 0.0f;
    nextPos.y = 0.0f;
    nextPos.z = 0.0f;
    nextFlags = 0;
    Enqueue(kind, arg, a3, 0, a5, 0);
}

// PON_TEST: conv=thiscall args=int,int,int,int ret=void
PON_FUNC(0x0009A053) void SX3AIBrain::EnqueueArgFlag(s32 kind, s32 arg, s32 a3, u8 a5) {
    nextArg = arg;
    nextPos.x = 0.0f;
    nextPos.y = 0.0f;
    nextPos.z = 0.0f;
    nextFlags = 1;
    Enqueue(kind, arg, a3, 0, a5, 0);
}

// PON_TEST: conv=thiscall args=int,int,float,float,float,int,int ret=void
PON_FUNC(0x0009A097) void SX3AIBrain::EnqueueAtFlag(s32 kind, s32 arg, Vec3 pos, s32 a3, u8 a5) {
    nextPos = pos;
    nextArg = arg;
    nextFlags = 1;
    Enqueue(kind, arg, a3, 0, a5, 0);
}

// PON_TEST: conv=thiscall args=int,int,ptr,int,int ret=void
PON_FUNC(0x0009A0E7) void SX3AIBrain::PushAt(s32 kind, s32 arg, Vec3* pos, s32 a3, u8 a5) {
    nextPos = *pos;
    nextFlags = 0;
    nextArg = arg;
    Enqueue(kind, arg, a3, 0, a5, 1);
}

// PON_TEST: conv=thiscall args=int,int,int,int ret=void
PON_FUNC(0x0009A12C) void SX3AIBrain::PushArg(s32 kind, s32 arg, s32 a3, u8 a5) {
    nextArg = arg;
    nextPos.x = 0.0f;
    nextPos.y = 0.0f;
    nextPos.z = 0.0f;
    nextFlags = 0;
    Enqueue(kind, arg, a3, 0, a5, 1);
}

// Set: every brain evades (debug, hypothesis; .bss of this file).
PON_DATA(0x002FBE90) s32 g_aiAlwaysEvade = 0;

PON_REF(0x0008790F, &OvlHeader::MeleeOff);
x87 WrapDegrees_00017DEF(f32 degrees);          // LevelScript_B13.cpp's range (ST0 result)
PON_REF(0x00017DEF, &WrapDegrees_00017DEF);
Vec3* HeadingToDirXZ_0008333B(Vec3* out, f32 degrees);     // AIHeader.cpp
PON_REF(0x0008333B, &HeadingToDirXZ_0008333B);

// One of the six escape directions from a grenade: the throw direction `dir`
// turned by 0, +37 or -37 degrees, away from (i < 3) or past (i >= 3) it.
static inline void GrenadeEscape(Vec3* c, Vec3* dir, s32 i, f32 r) {
    Vec2 xz;
    Vec3 t;
    Vec3* v;
    if (i == 1 || i == 4) {
        v = HeadingToDirXZ_0008333B(&t, (f32)WrapDegrees_00017DEF((f32)(Vec3_XZ_00113018(dir, &xz)->HeadingDegrees() + (x87)37.0f)));
    } else if (i == 2 || i == 5) {
        v = HeadingToDirXZ_0008333B(&t, (f32)WrapDegrees_00017DEF((f32)(Vec3_XZ_00113018(dir, &xz)->HeadingDegrees() - (x87)37.0f)));
    } else {
        v = dir;
    }
    f32 x = v->x, y = v->y, z = v->z;
    if (i >= 3) {
        f32 n = 0.0f - r;
        c->x = n * x;
        c->y = y * n;
        c->z = z * n;
    } else {
        c->x = x * r;
        c->y = y * r;
        c->z = z * r;
    }
}

// While avoiding a grenade (header +0x310): unless blocked (bit 13) or not
// due this update, flees when within its radius + 50 to the best of six
// points around it (inside the tether, reachable), or stops walking (0x10 of
// actor +0xA2) within 1.41 x the radius. Without a grenade but flags
// 0xC00000 it may draw (60%) or evade (96%), and stops avoiding. Always false.
// PON_FIXTURE gup: poke=0x4F000380:0x40100000 poke=0x40100310:{0x40200000|0x40200000|0x40200000|0} poke=0x40100060:0x40110000
// PON_FIXTURE gup: poke=0x4F000108:{0|0x400000|0x800000|0x400006} poke=0x4F000430:{0|0|0|0x20000000}
// PON_FIXTURE gup: poke=0x4F000184:{0|0|0x2000|0x8000000} poke=0x4F00018C:{0|0x4000000|0x800|0}
// PON_FIXTURE gup: poke=0x40100315:{0x0D|4|0x0D} poke=0x4F00043C:{1|0|1} poke=0x002EEC54:0x40700000
// PON_FIXTURE gup: poke=0x40700004:{3|0|4|8} poke=0x4F000194:{0|1|2|3}
// PON_FIXTURE gup: poke=0x401100CC:{0|0|0x42C80000|0xC3960000} poke=0x401100D0:0 poke=0x401100D4:{0|0x42200000}
// PON_FIXTURE gup: poke=0x402000CC:{0x41200000|0xC2480000|0x43480000|0x43530000|0xC3530000} poke=0x402000D0:0 poke=0x402000D4:{0|0|0x41F00000}
// PON_FIXTURE gup: poke=0x40200438:0x40300000 poke=0x4030004C:{0x3F800000|0|0xBF19999A} poke=0x40300050:{0|0x3F800000|0x3F4CCCCD}
// PON_FIXTURE gup: stub=0x00049A37:f{100|200|50|100|nan} stub=0x00083751:{0|1} stub=0x00083595:{1|0}
// PON_FIXTURE gup: stub=0x0004BDF5:{0|61|97|100|60|50} stub=0x00098C7F:{1|0|1} stub=0x00097F0C:{1|1|0}
// PON_FIXTURE gup: execute=0x00017DC0,0x00023E46,0x00113018,0x00112C99,0x00017DEF,0x0008333B
// PON_FIXTURE gup: poke=0x002FBE90:{0|0|0|1} poke=0x40110178:{0x40400000|0x40400000|0x40400000|0}
// PON_FIXTURE gup: poke=0x40400864:{0x40500000|0x40500000|0x40500000|0} poke=0x40500055:{0xF0|0x32|0x64|0}
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=gup
PON_FUNC(0x0009A16D) bool SX3AIBrain::UpdateGrenade() {
    OvlHeader* h = owner;
    if (h->grenade == NULL) {
        if (!(flags & 0xC00000)) {
            GrenadeDone();
            return false;
        }
        if (!h->IsRecent(0x2D) && !((blocks | lockBits) & 0x8000800) && owner->WeaponCheck()) {
            if (Random_Range_0004BDF5(0, 100) > 60) {
                pad |= 0x40;
                owner->actor->control |= 0x40000;
            }
        } else if ((flags & 0x400000) && !(((u8)(blocks >> 27) | (u8)(lockBits >> 27)) & 1)) {
            if (Random_Range_0004BDF5(0, 100) > 0x60)
                owner->actor->control |= 0x10000;
        }
        flags &= ~6u;
        if ((flags & 0x400000) && moving && owner->m_315 == 0xD)
            StopMove(false, false, false);
        return false;
    }
    if ((options >> 29) & 1) {
        GrenadeDone();
        return false;
    }
    if (!(((u8)(lockBits >> 13) | (u8)(blocks >> 13)) & 1) &&
        (h->m_315 != 0xD || (((Ovl_Clock() - 3) ^ id) & 7) == 0)) {
        Vec3 me = h->actor->pos;
        Vec3 g = h->grenade->pos;
        f32 r = (f32)(Grenade_GetStat14_00049A37(h->grenade->type->cls) + (x87)50.0f);
        f32 d = (f32)Vec3_DistanceSq_00017DC0(&me, &g);
        f32 rr = r * 1.41f;
        if (!(d > rr * rr)) {
            if (d > r * r) {
                if ((moving == 0) & ~((u8)(lockBits >> 26) | (u8)(blocks >> 26)) & 1)
                    owner->actor->control |= 0x100000;
            } else {
                OvlWeaponInfo* info = owner->grenade->weaponInfo;
                Vec3 dir;
                dir.x = 0.0f - info->m_50;
                dir.y = 0.0f;
                dir.z = info->m_4C;
                dir.Normalize_00023E46();
                Vec3* gp = &owner->grenade->pos;
                f32 a = gp->z * dir.z + gp->y * dir.y + gp->x * dir.x;
                f32 b = dir.z * me.z + dir.y * me.y + dir.x * me.x;
                if (50.0f > b - a) {
                    dir.x *= -1.0f;
                    dir.y *= -1.0f;
                    dir.z *= -1.0f;
                }
                f32 best = 2.73e37f;
                r = r + 50.0f;
                Vec3 bestPos;
                for (s32 i = 0; i < 6; i++) {
                    Vec3 c;
                    GrenadeEscape(&c, &dir, i, r);
                    Vec3* q = &owner->grenade->pos;
                    c.x = q->x + c.x;
                    c.y = q->y + c.y;
                    c.z = q->z + c.z;
                    if (InTether(&c, 0xD, 500.0f) && IsReachable(&c)) {
                        x87 dd = Vec3_DistanceSq_00017DC0(&owner->actor->pos, &c);
                        f32 df = (f32)dd;
                        if ((x87)best > dd) {
                            best = df;
                            bestPos = c;
                        }
                    }
                }
                if (2.73e37f > best) {
                    owner->MeleeOff(0);
                    MoveTo(bestPos, 0xD, owner->grenade);
                }
            }
        }
    }
    if (moving && !((options >> 29) & 1))
        owner->actor->control |= 0x20;
    if (g_aiAlwaysEvade != 0 || (((Ovl_Clock() ^ id) & 3) == 0 && moving)) {
        OvlActorAI* ai = owner->actor->ai;
        if (ai != NULL) {
            OvlFightAI* f = ai->fightAI;
            if (f != NULL) {
                f32 chance = (f32)(s32)f->evadeChance;
                if (g_aiAlwaysEvade != 0)
                    chance = 110.0f;
                if (!(chance > 0.0f))
                    return false;
                if (!(chance > (f32)Random_Range_0004BDF5(0, 100)))
                    return false;
            }
        }
        pad |= 0x1010;
    }
    return false;
}

// Within 420 of a blast source (Grenade_GetStat14 is called and ignored),
// unless blocked (bit 13) or in a scripted move, the actor runs 420 from the
// source along the first of eight directions (0, +-60, +-100, +-140, 180
// degrees from the line to it, mirrored for odd brain numbers) that is inside
// the tether and reachable. The line's y is the actor's height (original
// quirk: the difference is overwritten before normalizing).
// PON_FIXTURE blast: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 poke=0x40000144:0x40200000
// PON_FIXTURE blast: poke=0x401100CC:{0|0x42C80000|0xC3960000} poke=0x401100D0:{0|0x41200000} poke=0x401100D4:{0|0x42200000}
// PON_FIXTURE blast: poke=0x400000CC:{0x41200000|0xC2480000|0x43480000} poke=0x400000D0:0 poke=0x400000D4:{0|0x41F00000}
// PON_FIXTURE blast: stub=0x00023E46:f{100|500|420|10} stub=0x00049A37:f{1}
// PON_FIXTURE blast: poke=0x4F000184:{0|0x2000|0} poke=0x4F00018C:{0|0|0x2000} poke=0x4F00043C:{0|1} poke=0x4F000108:{0|0x400}
// PON_FIXTURE blast: poke=0x4F000194:{0|1} stub=0x00098C7F:{0|1|1|0|1} stub=0x00097F0C:{0|0|1}
// PON_FIXTURE blast: execute=0x00113018,0x00112C99,0x00017DEF,0x0008333B
// PON_TEST: conv=thiscall args=0x40000000,int ret=bool seeds=256 use=blast
PON_FUNC(0x0009A7EB) bool SX3AIBrain::AvoidBlast(OvlActor* source, s32 attacker) {
    OvlActor* me = owner->actor;
    Vec3 d;
    d.x = me->pos.x - source->pos.x;
    d.y = me->pos.y - source->pos.y;
    d.z = me->pos.z - source->pos.z;
    d.y = owner->actor->pos.y;
    f32 len = (f32)d.Normalize_00023E46();
    Grenade_GetStat14_00049A37(source->type->cls);
    if (len > 420.0f)
        return false;
    if (((u8)(blocks >> 13) | (u8)(lockBits >> 13)) & 1)
        return false;
    if (moving && (flags & 0x400))
        return false;
    Vec2 xz;
    f32 heading = (f32)Vec3_XZ_00113018(&d, &xz)->HeadingDegrees();
    for (s32 i = 0; i < 8; i++) {
        f32 off;
        switch (i) {
        case 0: off = 0.0f; break;
        case 1: off = 60.0f; break;
        case 2: off = -60.0f; break;
        case 3: off = 100.0f; break;
        case 4: off = -100.0f; break;
        case 5: off = 140.0f; break;
        case 6: off = -140.0f; break;
        default: off = 180.0f; break;
        }
        if (id & 1)
            off = off * -1.0f;
        Vec3 t;
        Vec3* v = HeadingToDirXZ_0008333B(&t, (f32)WrapDegrees_00017DEF(off + heading));
        Vec3 c;
        c.x = v->x * 420.0f + source->pos.x;
        c.y = source->pos.y + v->y * 420.0f;
        c.z = source->pos.z + v->z * 420.0f;
        if (InTether(&c, 0xD, 300.0f) && IsReachable(&c)) {
            MoveTo(c, 0xD, NULL);
            return true;
        }
    }
    return false;
}

PON_REF(0x000889DD, &OvlHeader::LookAtPoint);
PON_REF(0x00087D92, &OvlHeader::SetTarget);
PON_REF(0x0008D745, &OvlHeader::OnSeenAttack);

// An event reaches the brain (sets its bit): event 10 makes faction 5 queue
// action 0xD; event 1 from an actor with a brain at `pos` turns the head
// there and, depending on flinching and relations, reports the attack or
// targets the attacker (or the one the attacker targets) and moves to `pos`.
// PON_FIXTURE ev: poke=0x4F000198:{5|0|5} poke=0x4F000184:{0|0x4000|0x2000} poke=0x4F00018C:{0|0|0x2000}
// PON_FIXTURE ev: stub=0x00097BA6:{0|1} poke=0x4000016C:{0x40100000|0|0x40100000} poke=0x4010005C:{0x40200000|0x40200000|0}
// PON_FIXTURE ev: poke=0x4F000108:{0|0x10|0x100|0} poke=0x4F000380:0x40300000 poke=0x40300090:{0|1}
// PON_FIXTURE ev: poke=0x40300314:{1|1|2} stub=0x0009C2D5:{0|1|1|0} poke=0x401001B4:{0x40400000|0}
// PON_FIXTURE ev: poke=0x4040016C:{0x40500000|0} poke=0x4050005C:{0x40600000|0}
// PON_TEST: conv=thiscall args={10|1|1|3|40},int,{0x40700000|0x40700000|0},{0x40000000|0x40000000|0} ret=void seeds=256 use=ev
PON_FUNC(0x0009AA64) void SX3AIBrain::Event(s32 id, s32 a2, Vec3* pos, OvlActor* from) {
    events |= 1u << id;
    if (id == 10 && faction == 5 && !(((u8)(blocks >> 14) | (u8)(lockBits >> 14)) & 1) && !HasQueued(0xD))
        EnqueueArg(0xD, 0, 0, 0);
    if (from == NULL || from->header == NULL || from->header->brain == NULL || id != 1 || pos == NULL)
        return;
    if (!(flags & 0x10) && owner->headMode == 0)
        owner->LookAtPoint(1, *pos, 0x3C);
    u32 f = flags;
    if (f & 0x10) {
        if (Hates(from->header->brain))
            owner->OnSeenAttack(from->header);
        return;
    }
    if (owner->m_314 != 1)
        return;
    if (((u8)(blocks >> 13) | (u8)(lockBits >> 13)) & 1)
        return;
    if (f & 0x100)
        return;
    OvlActor* t;
    if (Hates(from->header->brain)) {
        t = from;
    } else {
        OvlActor* ft = from->header->target;
        if (ft == NULL)
            return;
        OvlHeader* fh = ft->header;
        if (fh == NULL || fh->brain == NULL)
            return;
        if (!Hates(fh->brain))
            return;
        t = fh->actor;
    }
    owner->SetTarget(t, false);
    MoveTo(*pos, 2, NULL);
}

PON_REF(0x000834CB, &OvlHeader::UnloadWeapon);
PON_REF(0x0008DC29, &OvlHeader::SetPathNode);
PON_REF(0x0008DE6F, &OvlHeader::FindCoverPoint);
PON_REF(0x000AF4C3, &OvlActor::Fn_000AF4C3);
PON_REF(0x00017B23, &SX3AIBrain::AddFlags_00017B23);
PON_REF(0x00019817, &SX3AIBrain::RemoveFlags_00019817);
bool __thiscall Vec3_IsZero_00059611(const Vec3* v);       // declared in SX3NavMesh.h
x87 __thiscall Vec3_HeadingDegrees_00113490(const Vec3* v);
PON_REF(0x00113490, &Vec3_HeadingDegrees_00113490);
u8 Actor_PlayAction_000AC5A0(OvlActor* actor, s32 a2, s32 a3);   // SX2Actor.cpp
PON_REF(0x000AC5A0, &Actor_PlayAction_000AC5A0);
u8 Actor_SetAction_000AC5C3(OvlActor* actor, s32 action, bool flag);
PON_REF(0x000AC5C3, &Actor_SetAction_000AC5C3);
void __thiscall SkBrain_ExtendTime_000691DA(OvlHeader* self, s32 ms);     // Skeleton.cpp
PON_REF(0x000691DA, &SkBrain_ExtendTime_000691DA);
void* Rim_FindPathNode_00118D03(s32 handle, void** zoneOut);    // gameRimExeAI.cpp
PON_REF(0x00118D03, &Rim_FindPathNode_00118D03);
void* PathNode_FromHandle_00095F7F(s32 handle);         // SX2AI.cpp's range (hypothesis)
PON_REF(0x00095F7F, &PathNode_FromHandle_00095F7F);
OvlActor* Actor_FromHandle_000AF37C(s32 handle);        // hypotheses (three lookups of SX2Actor.cpp's range)
PON_REF(0x000AF37C, &Actor_FromHandle_000AF37C);
OvlActor* Actor_FromHandle_000AF41E(s32 handle);
PON_REF(0x000AF41E, &Actor_FromHandle_000AF41E);
OvlActor* Actor_FromHandle_000AF3CD(s32 handle);
PON_REF(0x000AF3CD, &Actor_FromHandle_000AF3CD);
struct OvlFightAIMoods {        // AnimEd\FightAI.cpp
    void AddMoodLayer(s32 id, bool setHealth);  // 0x000615C2
    void RemoveMoodLayer(s32 id);               // 0x0005FE0C
};
PON_REF(0x000615C2, &OvlFightAIMoods::AddMoodLayer);
PON_REF(0x0005FE0C, &OvlFightAIMoods::RemoveMoodLayer);

// Makes `a` the current action and starts it: returns 0 (done or refused),
// 1 (running), 2 (an attack, pad bits), 3 (a task ran), 4 (replaced by 0x23
// while flag 0x20), -1 (no target / outside the tether). Flags bit 0x10
// queues the action again.
// PON_FIXTURE act: poke=0x40000100:{0|1|3|4|6|7|8|9|0xA|0xB|0xC|0xD|0xE|0xF|0x10|0x11|0x12|0x13|0x14|0x15|0x16|0x17|0x18|0x19|0x1A|0x1B|0x1C|0x1D|0x1E|0x1F|0x20|0x21|0x22|0x23|0x24|0x25|0x26|0x27|0x28|0x29|0x2A|0x2B|0x2C|0x2D|0x2E|0x2F|0x30|0x31|0x32|0x33|0x34|0x35|0x36|0xFE|0xFF}
// PON_FIXTURE act: poke=0x4F000108:{0|0|0|0x20|0x10} poke=0x40000101:{0|1|3|0x10|0x12|2}
// PON_FIXTURE act: poke=0x4F000184:{0|0|0x8000000|0x800|0x40000000} poke=0x4F00018C:{0|0|0x800}
// PON_FIXTURE act: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 poke=0x002EEC54:0x40700000 poke=0x407006B0:{100|0}
// PON_FIXTURE act: poke=0x40000104:{-1|5|0|200|0x2E} poke=0x40000108:{0|7|1}
// PON_FIXTURE act: stub=0x000ABBBE:{0x40200000|0} poke=0x4020016C:{0x40300000|0} stub=0x0009C201:{0|1}
// PON_FIXTURE act: poke=0x401001B4:{0x40400000|0} poke=0x4F0007DA:{0|1|2|0} stub=0x00098C7F:{0|1}
// PON_FIXTURE act: stub=0x00098F1A:{0x40800000} out=0x00098C1E:1@0:0x41200000 out=0x00098C1E:1@4:0 out=0x00098C1E:1@8:0x41A00000
// PON_FIXTURE act: stub=0x00099AEB:{0|1} poke=0x40100314:{0x0303|0x0101|0x0202}
// PON_FIXTURE act: out=0x0008DE6F:0@0:{0x41200000|0} out=0x0008DE6F:0@4:0 out=0x0008DE6F:0@8:{0x41F00000|0} stub=0x00059611:{0|1}
// PON_FIXTURE act: stub=0x00095F7F:{0x40500000} stub=0x00118D03:{0x40500000} stub=0x00113490:f{100|-50|170|nan}
// PON_FIXTURE act: stub=0x000A50FF:{0x40600000|0} stub=0x000AF083:{0|1} stub=0x000AF3CD:{0x40200000|0}
// PON_FIXTURE act: poke=0x40110178:{0x40900000|0} poke=0x40900864:{0x40A00000|0}
// PON_FIXTURE act: poke=0x4F000330:{0|1|0} poke=0x4070013C:0x40B00000 poke=0x40B0004C:{0|1|2}
// PON_FIXTURE act: poke=0x40B0009C:0x40C00000 poke=0x40C00034:{0|1|2} poke=0x40C0006C:0x40D00000
// PON_FIXTURE act: poke=0x40C00124:{1|2} poke=0x40C0015C:0x40D10000 poke=0x40D00034:{5|7} poke=0x40D000BC:{5|0}
// PON_FIXTURE act: poke=0x40D10034:{5|3}
// PON_TEST: conv=thiscall args=0x40000100 ret=int seeds=4096 use=act
PON_FUNC(0x0009AC0D) s32 SX3AIBrain::StartAction(SX3AIAction* a) {
    RecordHistory(a, 1);
    s32 k = a->kind;
    memcpy(&current, a, sizeof(SX3AIAction));
    if ((flags & 0x20) && (k == 4 || (k > 5 && (k <= 8 || k <= 0xC || k <= 0x10)))) {
        PushArg(0x23, 0, 0, 0);
        return 4;
    }
    if (a->flags & 0x10)
        EnqueueAtFlag(a->kind, a->arg, a->pos, a->m_08, a->flags & 3);
    if (k >= 0xFE)
        return 0;
    switch (k) {
    case 0:
    case 3:
    case 0x2D:
    case 0x2E:
    case 0x2F:
        if (((u8)(lockBits >> 27) | (u8)(blocks >> 27)) & 1)
            return 0;
        if (a->kind == 0x2E && (((u8)(lockBits >> 11) | (u8)(blocks >> 11)) & 1))
            return 0;
        SetFlags_000629AD(0x900);
        m_4B0 = Ovl_LevelTime() + a->arg;
        if (a->kind == 0x2D) {
            pad |= 0x2000;
            owner->actor->Fn_000AF4C3(6, 45.0f);
        }
        if (flags & 0x20)
            pad |= 0x400000;
        if (a->kind == 0x2F && !TargetKnown())
            return 0;
        pad |= 0x40;
        return 2;
    case 1: {
        s32 handle = a->arg;
        if (handle == -1) {
            owner->SetTarget(NULL, true);
            return 0;
        }
        OvlActor* t = Actor_FromHandle_000ABBBE(handle);
        if (t == NULL)
            return 0;
        owner->SetTarget(t, true);
        if (t->header == NULL || opinions.IsFamiliar(t->header))
            return 0;
        opinions.Add(t->header, t->pos, 4, Ovl_LevelTime() - 30);
        return 0;
    }
    case 4:
    case 6:
    case 7:
    case 8: {
        Vec3 p = a->pos;
        s32 mode = a->arg;
        if (k == 7) {
            mode = 9;
            OvlActor* t = Actor_FromHandle_000ABBBE(a->arg);
            if (t == NULL)
                return -1;
            p = t->pos;
            owner->m_30C = t;
        } else if (k == 6) {
            OvlActor* t = owner->target;
            if (t == NULL)
                return -1;
            mode = 2;
            TargetVector(t->header, &p);
            owner->m_30C = owner->target;
        }
        if (tetherKind != 0 && !InTether(&p, mode, 0.0f)) {
            u8 f = a->flags & 3;
            if (f != 3 && f != 1) {
                Vec3 t;
                Vec3* c = ClampToTether(&t, &p);
                p.x = c->x;
                p.y = c->y;
                p.z = c->z;
                if (mode == 10)
                    return -1;
                goto move;
            }
            tetherActor = NULL;
            tetherVolume = NULL;
            tetherKind = 0;
        }
        if (mode == 10)
            owner->m_30C = Actor_FromHandle_000AF37C(a->m_08);
    move: {
        u8 f = a->flags & 3;
        if (f == 3 || f == 1)
            owner->MeleeOff(0);
    }
        if (MoveTo(p, mode, owner->m_30C))
            SetFlags_000629AD(0x500);
        if (a->kind == 8)
            EnqueueAt(8, 0, a->pos, (a->flags >> 2) & 3, a->flags & 3);
        return 1;
    }
    case 9:
    case 10:
    case 12:
        StopMove(false, false, false);
        m_33D = 1;
        SetFlags_000629AD(0x500);
        return 1;
    case 11: {
        m_33D = 1;
        SetFlags_000629AD(0x500);
        Vec3 pp, b;
        owner->GetPosition2(&pp);
        owner->Backward(&b);
        f32 h = (f32)(x87)a->arg;
        h = (f32)(Vec3_HeadingDegrees_00113490(&b) + (x87)h);
        if (h > 180.0f)
            h = h - 360.0f;
        else if (-180.0f > h)
            h = h + 360.0f;
        Vec3 t;
        HeadingToDirXZ_0008333B(&t, h);
        return 1;
    }
    case 0xD:
    case 0xE:
    case 0x10: {
        Vec3 p;
        if (k == 0xD) {
            owner->FindCoverPoint(&p, 0, NULL, 0.0f, NULL);
        } else if (k == 0xE) {
            owner->FindCoverPoint(&p, 1, NULL, 0.0f, NULL);
        } else {
            void* node;
            if (a->arg != 0)
                node = PathNode_FromHandle_00095F7F(a->arg);
            else
                node = Rim_FindPathNode_00118D03(a->m_08, NULL);
            owner->FindCoverPoint(&p, 0, node, 0.0f, NULL);
        }
        if (Vec3_IsZero_00059611(&p))
            return 0;
        MoveTo(p, 4, NULL);
        SetFlags_000629AD(0x500);
        return 1;
    }
    case 0x11:
        if (MoveTo(owner->goal, (s8)owner->m_314, NULL))
            SetFlags_000629AD(0x500);
        return 1;
    case 0x12: {
        if (owner->m_314 == 3) {
            owner->goal = a->pos;
            owner->m_314 = (u8)a->arg;
            moving = 1;
        }
        OvlActor* t = Actor_FromHandle_000AF41E(a->m_08);
        MoveTo(a->pos, a->arg, t);
        SetFlags_000629AD(0x700);
        return 0;
    }
    case 0x13:
        owner->m_270 = a->arg;
        return 0;
    case 0x15: {
        s32 me = id;
        g_aiTaskList_00303BA8.Find(a->arg)->Run(me);
        return 3;
    }
    case 0x16:
        if (((u8)(blocks >> 30) | (u8)(lockBits >> 30)) & 1) {
            u8 f = a->flags & 3;
            if (f == 2 || f == 0)
                return 0;
        }
        AI_Bark_0008309E(owner->actor, a->arg, NULL, 0, 0);
        return 0;
    case 0x17:
        owner->UnloadWeapon(false);
        SetFlags_000629AD(0x900);
        m_4B0 = Ovl_LevelTime() + 15;
        return 1;
    case 0x18:
        owner->UnloadWeapon(true);
        SetFlags_000629AD(0x300);
        m_4B0 = Ovl_LevelTime() + 15;
        return 1;
    case 0x1A: {
        s32 t = a->arg;
        if (t <= Ovl_LevelTime())
            return 0;
        m_4B0 = t;
        SetFlags_000629AD(0x300);
        return 1;
    }
    case 0x1B:
        SetFlags_000629AD(0x300);
        m_4B0 = Ovl_LevelTime() + a->arg;
        return 1;
    case 0x1C: {
        Actor_PlayAction_000AC5A0(owner->actor, a->arg, 0);
        SetFlags_000629AD(0x900);
        s32 t = a->m_08;
        if (t == 0)
            t = 0x19;
        m_4B0 = Ovl_LevelTime() + t;
        return 1;
    }
    case 0x1D:
        Actor_SetAction_000AC5C3(owner->actor, a->arg, a->m_08 != 0);
        return 1;
    case 0x1E:
        Actor_SetAction_000AC5C3(owner->actor, a->arg, false);
        m_4B0 = Ovl_LevelTime() + a->m_08;
        SetFlags_000629AD(0x300);
        return 1;
    case 0x1F: {
        s32 n = a->m_08;
        f32 t = (f32)n;
        if (n == 0)
            t = 60.0f;
        owner->actor->Fn_000AF4C3(a->arg, t);
        return 1;
    }
    case 0x31: {
        s32 n = a->m_08;
        f32 t = (f32)n;
        if (n == 0)
            t = 60.0f;
        owner->actor->Fn_000AF4C3(a->arg, t);
        m_4B0 = Ovl_LevelTime() + a->m_08;
        SetFlags_000629AD(0x900);
        return 1;
    }
    case 0x20:
        Wait(a->arg);
        return 1;
    case 0x21:
        SkBrain_ExtendTime_000691DA(owner, a->arg);
        return 0;
    case 0x23:
        SetFlags_000629AD(0x100);
        pad |= 0x200;
        return 1;
    case 0x24:
        AddLock(a->arg, a->m_08, (SX3Task*)this);
        return 0;
    case 0x25:
        RemoveLock(a->arg, (SX3Task*)this, false, false);
        return 0;
    case 0x26:
        RemoveLock(a->arg, g_aiTaskList_00303BA8.Find(a->m_08), true, false);
        return 0;
    case 0x27:
        Event(a->arg, 0, &a->pos, Actor_FromHandle_000ABBBE(a->m_08));
        return 0;
    case 0x28: {
        u32 f = flags;
        if ((f & 0x10) && opinions.count == 0)
            flags = f & ~0x10u;
        return 0;
    }
    case 0x29:
        SetFlags_000629AD(a->arg);
        return 0;
    case 0x2A:
        flags &= ~(u32)a->arg;
        return 0;
    case 0x2B:
        AddFlags_00017B23(a->arg);
        return 0;
    case 0x2C:
        RemoveFlags_00019817(a->arg);
        return 0;
    case 0x30: {
        if (owner->actor->IsPlayer_000AF083())
            return 0;
        OvlActor* g = Actor_FromHandle_000AF3CD(a->arg);
        if (g == NULL)
            return 0;
        OnGrenade(g);
        return 1;
    }
    case 0x32: {
        OvlActorAI* ai = owner->actor->ai;
        if (ai != NULL && ai->fightAI != NULL)
            ((OvlFightAIMoods*)ai->fightAI)->AddMoodLayer(a->arg, true);
        return 0;
    }
    case 0x33: {
        OvlActorAI* ai = owner->actor->ai;
        if (ai != NULL && ai->fightAI != NULL)
            ((OvlFightAIMoods*)ai->fightAI)->RemoveMoodLayer(a->arg);
        return 0;
    }
    case 0x34:
        owner->actor->control |= a->arg;
        return 1;
    case 0x35: {
        u8* level = *(u8**)((u8*)g_gamePointers + 0x13C);
        u8* zone = *(u8**)(level + 0x9C);
        s32 zones = *(s32*)(level + 0x4C);
        for (s32 z = 0; z < zones; z++, zone += 0xF0) {
            s32 n = *(s32*)(zone + 0x34);
            u8* trigger = *(u8**)(zone + 0x6C);
            for (s32 i = 0; i < n; i++, trigger += 0x88) {
                if (*(s32*)(trigger + 0x34) == a->arg) {
                    owner->SetPathNode(trigger);
                    return 1;
                }
            }
        }
        return 1;
    }
    }
    return 0;
}

// ==== SX3AIEntity (2/2): locks ==================================================================

// Clears every lock record (unless `noRemove`, their tasks leave the task list).
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void seeds=64 poke=0x4F00015C:{0x40500000|0} poke=0x4F000170:{0x40600000|0}
// PON_TEST: poke=0x4F000180:{0x40700000|0}
PON_FUNC(0x0009BD86) void SX3AIEntity::ResetLocks(bool noRemove) {
    for (s32 i = 0; i < 10; i++) {
        lockBitsOf[i] = 0;
        lockReleaseOf[i] = 0;
        if (!noRemove && lockOwnerOf[i] != NULL)
            g_aiTaskList_00303BA8.Remove(lockOwnerOf[i]);
        lockOwnerOf[i] = NULL;
    }
    lockBits = 0;
    lockRelease = 0;
    m_90 = 0;
    blocks = 0;
    releasing = 0;
}

// ==== constructors ==============================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0009C25B) SX3AIEntity::SX3AIEntity() {
    ResetLocks(true);
    flags = 0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0009C3A7) SX3AIOpinions::SX3AIOpinions() {
    VectorConstructorIterator_00011087(items, sizeof(SX3AIOpinion), 10, (void*)&EmptyCtor_000FA33B);
    memset(this, 0, sizeof(SX3AIOpinions));
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0009C5A1) SX3AICombatantBase::SX3AICombatantBase() {
    faction = 0;
    group = NULL;
    courageMax = 40;
    courage = 60;
}

// ==== not reconstructed yet (temporary references) ===========================================
PON_REF(0x0009BF82, &SX3AIEntity::ReleaseLocks);
PON_REF(0x0009DF3A, &SX3AISquad::RemoveBrain);
PON_REF(0x0009C699, &SX3AIFactionController::RemoveBrain);
PON_REF(0x0009C34F, &SX3AIBrain::Knows);
PON_REF(0x0009C2D5, &SX3AIBrain::Hates);
PON_REF(0x0009D177, &SX3AIOverlord::NextBrain);
PON_REF(0x0009C298, &SX3AIBrain::IsAlly);
PON_REF(0x0009C0DC, &SX3AIOpinions::Find);
PON_REF(0x0009C201, &SX3AIOpinions::IsFamiliar);
PON_REF(0x0009C457, &SX3AIOpinions::Add);
PON_REF(0x0009BE11, &SX3AIEntity::AddLock);
PON_REF(0x0009BE69, &SX3AIEntity::RemoveLock);
