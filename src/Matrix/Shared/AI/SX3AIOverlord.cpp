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
void Scheduler_CancelAll(SchedActor* actor);

// AIHeader.cpp: the player's target actor / the player's header.
OvlActor* AI_PlayerTarget_00085845();
OvlHeader* AI_PlayerHeader_00085862();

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
// PON_FIXTURE gren: poke=0x40500084:{0|2|0} poke=0x4050008C:{0|0|2} poke=0x40500008:{0|0x200000}
// PON_FIXTURE gren: poke=0x40500280:0x40800000 poke=0x40600280:0x40800000 poke=0x40700280:0x40800000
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
    giveWay = 60;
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
// PON_FIXTURE others: poke=0x40500280:0x40510000 poke=0x40510060:0x40520000 poke=0x405200CC:{0x42480000|0|0x43960000|0xC2C80000}
// PON_FIXTURE others: poke=0x405200D0:{0|0x40A00000} poke=0x405200D4:{0x42C80000|0|0xC3480000|0x42480000}
// PON_FIXTURE others: poke=0x40600280:0x40610000 poke=0x40610060:0x40620000 poke=0x406200CC:{0x41200000|0xC3480000|0x447A0000}
// PON_FIXTURE others: poke=0x406200D0:{0x40400000|0} poke=0x406200D4:{0xC1A00000|0x41F00000|0}
// PON_TEST: conv=thiscall args=ptr,float,float,float ret=ptr seeds=256 use=hdr use=others execute=0x0008444F
// fabs is executed (transparent CRT): no NaN yaw (its error path cannot run in the harness).
// PON_TEST: stub=0x0002E030:f{0|10|-39|50|-100|-40} execute=0x00017DC0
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
// PON_TEST: conv=thiscall args=ptr,0x40000000,{0|1|2},{0|1|0x101} ret=ptr seeds=96 poke=0x40000280:0x40100000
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
// PON_FIXTURE crowd: poke=0x40500280:0x40510000 poke=0x40510060:0x40520000 poke=0x405200CC:{0x42480000|0|0x43960000|0xC2C80000}
// PON_FIXTURE crowd: poke=0x405200D4:{0x42C80000|0|0xC1A00000|0x42480000} poke=0x40600280:0x40610000 poke=0x40610060:0x40620000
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
// PON_TEST: conv=thiscall args=0x40000000,float,float,float ret=double seeds=128 poke=0x40000280:0x40100000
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
// PON_TEST: conv=thiscall args=0x40000000,float,float,float ret=double seeds=128 poke=0x40000280:0x40100000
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
// PON_FIXTURE goal: stub=0x00098C7F:{0|0|1|0} stub=0x000A06E9:{1|0|1} stub=0x00017DC0:f{100|1e9|50|nan|3e37|100|50}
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
// PON_FIXTURE flank: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 poke=0x40000280:0x40200000
// PON_FIXTURE flank: poke=0x40200060:0x40210000 poke=0x4011016C:0x40100000 execute=0x0008444F
// PON_FIXTURE flank: poke=0x002EEC54:0x40700000 poke=0x40700144:{0|0x40210000|0}
// PON_FIXTURE flank: stub=0x00019E36:f{1|100|0.5|nan} stub=0x00098FCA:f{-1|0.5|0|-0.25|nan}
// PON_FIXTURE flank: stub=0x00099030:f{1|-1|0|0.5|-0.5|nan|0.25|2} stub=0x000982F6:{0x40600000}
// PON_TEST: conv=thiscall args=ptr,0x40000000,float,float,float,{0x40000000|0x42480000|0} ret=ptr seeds=512 use=flank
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
// PON_FIXTURE ev: poke=0x4F000108:{0|0x10|0x100|0|0} poke=0x4F000380:0x40300000 poke=0x40300090:{0|1}
// PON_FIXTURE ev: poke=0x40300314:{1|1|2} stub=0x0009C2D5:{0|1|1|0|0} poke=0x401001B4:{0x40400000|0x40400000|0}
// PON_FIXTURE ev: poke=0x4040016C:{0x40500000|0} poke=0x4050005C:{0x40600000|0}
// PON_TEST: conv=thiscall args={10|1|1|3|1|40},int,{0x40700000|0x40700000|0},{0x40000000|0x40000000|0} ret=void seeds=1024 use=ev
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
// PON_FIXTURE act: poke=0x40000104:{-1|5|0|200|0x2E|10|-200} poke=0x40000108:{0|7|1}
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

// Tunables of Steer (.data).
PON_DATA(0x002D0944) f32 g_aiGiveWayRange = 40.0f;
PON_DATA(0x002D0948) f32 g_aiSteerAhead = 25.0f;

x87 Vec3_DistanceSqXZ_00113376(const Vec3* a, const Vec3* b);     // VectorMath.cpp
PON_REF(0x00113376, &Vec3_DistanceSqXZ_00113376);
struct OvlFightAIBusy {         // AnimEd\FightAI.cpp
    bool IsBusy(u32 checks);    // 0x0005DF94
};
PON_REF(0x0005DF94, &OvlFightAIBusy::IsBusy);

// When brain `from`, `dist` along `dir`, would come within 80 of brain b
// (whose give-way timer has run out), b steps 180 to the side away from
// `from` (if it can reach the point and it is free; not while blocked, bit
// 13) and is told (event 0xB).
// PON_FIXTURE gw: poke=0x40000280:0x40100000 poke=0x40100060:0x40110000 poke=0x400002BC:{0|0|60|-1}
// PON_FIXTURE gw: poke=0x4F000380:0x40200000 poke=0x40200060:0x40210000 execute=0x0008444F,0x00083AA0
// PON_FIXTURE gw: poke=0x401100CC:{0|0x42480000|0xC1F00000} poke=0x401100D4:{0|0x41A00000} poke=0x402100CC:{0x41200000|0xC2200000} poke=0x402100D4:{0|0x41F00000}
// PON_FIXTURE gw: stub=0x00019E36:f{10|100|79.5|nan} stub=0x00099030:f{1|-1|0|nan} stub=0x00099360:{1|0|1}
// PON_FIXTURE gw: stub=0x000985AB:{0|1|0} poke=0x40000084:{0|0x2000|0} poke=0x4000008C:{0|0|0x2000}
// PON_TEST: conv=thiscall args=0x4F000100,0x40000000,float,float,float,{0x40000000|0x42200000} ret=bool seeds=256 use=gw
PON_FUNC(0x0009B6ED) bool SX3AIBrain::GiveWay(SX3AIBrain* from, SX3AIBrain* b, Vec3 dir, f32 dist) {
    if (b->giveWay > 0)
        return false;
    f32 sz = dir.z * dist;
    f32 sy = dir.y * dist;
    f32 sx = dir.x * dist;
    Vec3 tmp;
    Vec3* p = from->owner->GetPosition(&tmp);
    f32 pz = p->z + sz;
    f32 py = p->y + sy;
    f32 px = p->x + sx;
    Vec3* q = b->owner->GetPosition(&tmp);
    Vec3 d;
    d.z = pz - q->z;
    d.y = py - q->y;
    d.x = px - q->x;
    if (!(80.0f > Vec3_Length_00019E36(&d)))
        return false;
    Vec3 mp, bp, l;
    owner->GetPosition(&mp);
    b->owner->GetPosition(&bp);
    owner->Left(&l);
    Vec3 c;
    if (DotLeft(this, mp) > 0.0f) {
        c.x = l.x * 180.0f + bp.x;
        c.z = bp.z + l.z * 180.0f;
        c.y = bp.y + l.y * 180.0f;
    } else {
        l.x = 0.0f - l.x;
        l.z = 0.0f - l.z;
        l.y = 0.0f - l.y;
        c.x = l.x * 180.0f + bp.x;
        c.y = bp.y + l.y * 180.0f;
        c.z = bp.z + l.z * 180.0f;
    }
    if (!CanReach(c))
        return false;
    if (CrowdedAt(c))
        return false;
    if (((u8)(b->blocks >> 13) | (u8)(b->lockBits >> 13)) & 1)
        return false;
    b->giveWay = 60;
    b->owner->giveWayPoint = c;
    b->MoveTo(c, 5, NULL);
    b->Event(0xB, 1, &c, owner->actor);
    return true;
}

// Steering among the other brains: when the actor's fight AI is busy, or a
// flanking point exists, the others give way or the actor steps aside
// (debug +0x2C0 turns this off); every brain within g_aiGiveWayRange of the
// point g_aiSteerAhead along `dir` (in XZ) is pushed along `dir`. Returns
// out = dir.
// PON_FIXTURE steer: poke=0x4F000380:0x40100000 poke=0x40100060:0x40110000 poke=0x40110178:0x40120000
// PON_FIXTURE steer: poke=0x40120864:0x40130000 stub=0x0005DF94:{0|1|0} poke=0x002EF594:0x40300000 poke=0x403002C0:{0|0|1}
// PON_FIXTURE steer: stub=0x0009D177:{0x40500000|0x4F000100|0x40600000|0|0x40500000|0} stub=0x00083AD0:{0|0|1|0}
// PON_FIXTURE steer: poke=0x4F000184:{0|0x2000|0} poke=0x4F0003BC:{0|0|60} poke=0x405002BC:{0|60}
// PON_FIXTURE steer: stub=0x000998CC:{0x40700000} poke=0x40700000:{0|0x41200000} stub=0x00019E36:f{0|5|nan}
// PON_FIXTURE steer: stub=0x00099360:{1|0|1} stub=0x000985AB:{0|1} stub=0x0009B6ED:{0|1}
// PON_FIXTURE steer: out=0x0008444F:0@0:{0x41200000|0x42C80000} out=0x0008444F:0@4:0 out=0x0008444F:0@8:{0|0x41F00000}
// PON_FIXTURE steer: stub=0x00113376:f{100|1599.5|1600|5000|nan}
// PON_TEST: conv=thiscall args=ptr,float,float,float ret=ptr seeds=256 use=steer
PON_FUNC(0x0009B9CF) Vec3* SX3AIBrain::Steer(Vec3* out, Vec3 dir) {
    f32 sz = dir.z * g_aiSteerAhead;
    f32 sy = dir.y * g_aiSteerAhead;
    f32 sx = g_aiSteerAhead * dir.x;
    Vec3 tmp;
    Vec3* p = owner->GetPosition(&tmp);
    Vec3 ahead;
    ahead.x = p->x + sx;
    ahead.y = p->y + sy;
    ahead.z = p->z + sz;
    for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
        if (b->owner->IsDead() || b == this)
            continue;
        if (Ovl_Debug(0x2C0) == 0) {
            if (((OvlFightAIBusy*)owner->actor->ai->fightAI)->IsBusy(0xFFFFFFFF)) {
                giveWay = 60;
                GiveWay(this, b, dir, g_aiGiveWayRange);
            }
            if (!(((u8)(blocks >> 13) | (u8)(lockBits >> 13)) & 1) && giveWay == 0) {
                Vec3* f = FlankTowards(&tmp, b, dir, g_aiGiveWayRange);
                Vec3 fp;
                fp.x = f->x;
                fp.y = f->y;
                fp.z = f->z;
                if (Vec3_Length_00019E36(&fp) > 0.0f) {
                    giveWay = 60;
                    if (CanReach(fp) && !CrowdedAt(fp))
                        owner->giveWayPoint = fp;
                    else if (b->giveWay == 0)
                        GiveWay(this, b, dir, g_aiGiveWayRange);
                }
            }
        }
        Vec3* q = b->owner->GetPosition(&tmp);
        Vec3 bp;
        bp.x = q->x;
        bp.y = q->y;
        bp.z = q->z;
        if ((x87)g_aiGiveWayRange * g_aiGiveWayRange > Vec3_DistanceSqXZ_00113376(&bp, &ahead))
            b->AddPush(dir, 1, (s32)this);
    }
    out->x = dir.x;
    out->y = dir.y;
    out->z = dir.z;
    return out;
}

// Starts queued actions until one runs (1) or replaces itself (4); 0 when
// the queue is empty (then the 0x800000 locks are released).
// PON_TEST: conv=thiscall ret=int seeds=128 use=queue stub=0x0009AC0D:{0|1|4|-1|2|0} poke=0x4F000188:{0|0x800000}
PON_FUNC(0x0009BCEF) s32 SX3AIBrain::RunQueue() {
    if (queueHead == queueTail) {
        if (lockRelease & 0x800000)
            ReleaseLocks(0x800000);
        return 0;
    }
    s32 r = StartAction(&queue[queueHead]);
    if (r == 4)
        return 4;
    if (r == -1)
        RimTrace("AI %i was not able to execute command #%i\n", id, queue[queueHead].kind);
    if (++queueHead == 14)
        queueHead = 0;
    if (r == 0)
        RunQueue();
    return 1;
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

// A task as the lock code copies it (14 bytes: SX3Scheduler.h has the id and
// function only).
struct SX3AITaskCopy {
    s32 id;
    void* fn;
    s32 m_08;
    u16 m_0C;
};

// PON_FIXTURE locks: poke=0x4F00010C:{0|1|0x400|0x80000000} poke=0x4F000110:{0x400|0|2} poke=0x4F000134:{0|0x100000|1}
// PON_FIXTURE locks: poke=0x4F000138:{0x800000|0|0x200000} poke=0x4F00015C:{0x40500000|0|0x4F000100} poke=0x4F000160:{0|0x40600000}
// PON_FIXTURE locks: poke=0x4F000114:{0|5} poke=0x4F00013C:{0x200000|0} poke=0x4F000164:{0x40500000|0}
// PON_FIXTURE locks: poke=0x4F000100:0x00287C00 stub=0x000A50E0:{0|1|1}
// PON_TEST: conv=thiscall args={0x400|1|0|5},{0x400|0x100000|2|0},{0x40500000|0|0x4F000100} ret=bool seeds=128 use=locks
PON_FUNC(0x0009BDE0) bool SX3AIEntity::HasLock(u32 bits, u32 release, SX3Task* owner) {
    for (s32 i = 0; i < 10; i++) {
        if (lockBitsOf[i] == bits && lockReleaseOf[i] == release && lockOwnerOf[i] == owner)
            return true;
    }
    return false;
}

// PON_TEST: conv=thiscall args={0x400|0|0x10},int,ptr ret=void seeds=128 use=locks poke=0x4F000118:1
// PON_TEST: poke=0x4F00011C:1 poke=0x4F000120:1 poke=0x4F000124:1 poke=0x4F000128:1 poke=0x4F00012C:1
// PON_TEST: poke=0x4F000130:{0|1}
PON_FUNC(0x0009BE11) void SX3AIEntity::AddLock(u32 bits, u32 release, SX3Task* owner) {
    if (bits == 0)
        bits = 0x80000000;
    for (s32 i = 0; i < 10; i++) {
        if (lockBitsOf[i] == 0) {
            lockBitsOf[i] = bits;
            lockBits |= bits;
            lockOwnerOf[i] = owner;
            lockReleaseOf[i] = release;
            lockRelease |= release;
            UpdateBlocks();
            return;
        }
    }
    AI_ReportCurrent_0009D13E(id);
}

// Removes the locks with `bits` set by `owner`; their task is run (`run`) or
// dropped. Unknown locks are reported (unless `quiet` or debug +0xB4).
// PON_TEST: conv=thiscall args={0x400|1|0|5|0x80000000|0x400},{0x40500000|0|0x4F000100|0x40600000|0x40500000},{0|1|1},{0|1} ret=void seeds=1024
// PON_TEST: use=locks poke=0x002EF594:0x40300000 poke=0x403000B4:{0|1}
PON_FUNC(0x0009BE69) void SX3AIEntity::RemoveLock(u32 bits, SX3Task* owner, bool run, bool quiet) {
    u8 found = 0;
    u32 release = 0;
    u32 all = 0;
    if (bits == 0)
        bits = 0x80000000;
    for (s32 i = 0; i < 10; i++) {
        if (lockBitsOf[i] == bits && lockOwnerOf[i] == owner) {
            lockBitsOf[i] = 0;
            found = 1;
            if (owner != NULL && g_aiTaskList_00303BA8.Contains(owner)) {
                if (run) {
                    SX3AITaskCopy* t = (SX3AITaskCopy*)lockOwnerOf[i];
                    SX3AITaskCopy copy;
                    copy.id = t->id;
                    copy.fn = t->fn;
                    copy.m_08 = t->m_08;
                    copy.m_0C = t->m_0C;
                    g_aiTaskList_00303BA8.RemoveId(t->id);
                    ((SX3Task*)&copy)->Run(id);
                } else {
                    g_aiTaskList_00303BA8.Remove(lockOwnerOf[i]);
                }
            }
            lockOwnerOf[i] = NULL;
            lockReleaseOf[i] = 0;
        }
        release |= lockReleaseOf[i];
        all |= lockBitsOf[i];
    }
    lockBits = all & 0x7FFFFFFF;
    lockRelease = release;
    if (found) {
        UpdateBlocks();
        return;
    }
    AI_ReportCurrent_0009D13E(id);
    if (!quiet && Ovl_Debug(0xB4) == 0)
        RimTrace(" tried to remove RIMLock: %x. With Originator address %i\n", bits, owner);
}

// Releases (runs the tasks of) the locks whose release conditions match
// `mask`; a pending 0x200000 skip count swallows that bit once. Not re-entered.
// PON_TEST: conv=thiscall args={0x100000|0x200000|0x800000|0x200001|0|1} ret=void seeds=256 use=locks
// PON_TEST: poke=0x4F000190:{0|0x10000|2|0x10001} poke=0x4F000194:int
PON_FUNC(0x0009BF82) void SX3AIEntity::ReleaseLocks(u32 mask) {
    if (releasing != 0)
        return;
    u32 all = 0;
    releasing = 1;
    u8 found = 0;
    u32 release = 0;
    if (mask & 0x200000) {
        u16 n = m_90;
        if (n != 0) {
            mask &= 0xFFDFFFFF;
            m_90 = n - 1;
            if (mask == 0) {
                releasing = 0;
                return;
            }
        }
    }
    for (s32 i = 0; i < 10; i++) {
        if (lockReleaseOf[i] & mask) {
            found = 1;
            SX3Task* t = lockOwnerOf[i];
            if (t != NULL && g_aiTaskList_00303BA8.Contains(t)) {
                SX3AITaskCopy* o = (SX3AITaskCopy*)lockOwnerOf[i];
                SX3AITaskCopy copy;
                copy.id = o->id;
                copy.fn = o->fn;
                copy.m_08 = o->m_08;
                copy.m_0C = o->m_0C;
                g_aiTaskList_00303BA8.RemoveId(o->id);
                ((SX3Task*)&copy)->Run(id);
            }
            lockBitsOf[i] = 0;
            lockOwnerOf[i] = NULL;
            lockReleaseOf[i] = 0;
        }
        release |= lockReleaseOf[i];
        all |= lockBitsOf[i];
    }
    if (found) {
        all = 0;
        release = 0;
        for (s32 i = 0; i < 10; i++) {
            release |= lockReleaseOf[i];
            all |= lockBitsOf[i];
        }
    }
    all &= 0x7FFFFFFF;
    if (!found && mask != 0)
        AI_ReportCurrent_0009D13E(id);
    lockRelease = release;
    lockBits = all;
    UpdateBlocks();
    releasing = 0;
}

// ==== SX3AIOpinions =============================================================================

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0009C0B8) void SX3AIOpinions::Clear() {
    count = 0;
    SX3AIOpinion* o = items;
    for (s32 i = 10; i != 0; i--, o++)
        memset(o, 0, sizeof(SX3AIOpinion));
}

// PON_FIXTURE op: poke=0x4F000100:{0x40000000|0|5} poke=0x4F000128:{0x40000000|5|0} poke=0x4F000150:{0|0x40000000}
// PON_FIXTURE op: poke=0x4F000178:{0x40000000|7} poke=0x4F0001F0:{0x40000000|0} poke=0x4F000268:{0x40000000|9}
// PON_FIXTURE op: poke=0x4F000290:{0|1|10|11} poke=0x4F000294:{0x40100000|0}
// PON_TEST: conv=thiscall args={0x40000000|0|5} ret=ptr seeds=96 use=op
PON_FUNC(0x0009C0DC) SX3AIOpinion* SX3AIOpinions::Find(OvlHeader* h) {
    for (s32 i = 0; i < 10; i++) {
        if (items[i].header == h)
            return &items[i];
    }
    return NULL;
}

// PON_TEST: conv=thiscall args={0x40000000|0|5} ret=bool seeds=96 use=op
PON_FUNC(0x0009C100) bool SX3AIOpinions::Has(OvlHeader* h) {
    for (s32 i = 0; i < 10; i++) {
        if (items[i].header == h)
            return true;
    }
    return false;
}

// PON_TEST: conv=thiscall args={0x40000000|0|5} ret=void seeds=96 use=op
PON_FUNC(0x0009C11E) void SX3AIOpinions::Remove(OvlHeader* h) {
    for (s32 i = 0; i < 10; i++) {
        if (items[i].header == h) {
            items[i].header = NULL;
            count--;
            return;
        }
    }
}

// Forgets the opinion updated longest ago (with none, index -1: the word
// before the array; never happens as callers test the count).
// PON_TEST: conv=thiscall ret=void seeds=96 use=op poke=0x4F000110:int poke=0x4F000138:int poke=0x4F000160:int
// PON_TEST: poke=0x4F000188:int poke=0x4F000200:{5|0x7FFFFFFF} stub=0x0009C11E:{0}
PON_FUNC(0x0009C147) void SX3AIOpinions::RemoveOldest() {
    s32 best = -1;
    s32 oldest = 0x7FFFFFFF;
    for (s32 i = 0; i < 10; i++) {
        if (items[i].header != NULL && items[i].time < oldest) {
            best = i;
            oldest = items[i].time;
        }
    }
    Remove(items[best].header);
}

// The relation to `h`'s actor: the opinion's weight + relation, else the
// faction relation (overlord table).
// PON_TEST: conv=thiscall args={0x40000000|0x40100000} ret=int seeds=96 use=op execute=0x0009C0DC
// PON_TEST: poke=0x4F000294:0x40300000 poke=0x40300098:{0|3|9} poke=0x4010005C:0x40400000 poke=0x40400098:{0|2|9}
// PON_TEST: poke=0x4F000124:{0x41200000|0xC2C80000|0x7FC00000} poke=0x4F000120:int
PON_FUNC(0x0009C17F) s32 SX3AIOpinions::RelationTo(OvlHeader* h) {
    SX3AIOpinion* o = Find(h);
    if (o == NULL)
        return g_aiOverlord.relations[owner->faction][((SX3AICombatantBase*)h->brain)->faction];
    return (s32)o->m_24 + o->m_20;
}

// Weights decay by 0.91 per call; below 2 they become 0.
// PON_TEST: conv=thiscall ret=void seeds=96 use=op poke=0x4F000124:{0x41200000|0x40000000|0x40100000|0x7FC00000|0}
// PON_TEST: poke=0x4F00014C:{0xC2C80000|0x4000A3D7} poke=0x4F000174:float poke=0x4F00019C:{0x80000000|0x3F800000}
PON_FUNC(0x0009C1C1) void SX3AIOpinions::Decay() {
    SX3AIOpinion* o = items;
    for (s32 i = 10; i != 0; i--, o++) {
        if (o->header != NULL && o->m_24 != 0.0f) {
            o->m_24 = o->m_24 * 0.91f;
            if (2.0f > o->m_24)
                o->m_24 = 0.0f;
        }
    }
}

// PON_TEST: conv=thiscall args={0x40000000|0|5} ret=bool seeds=96 use=op execute=0x0009C0DC,0x0009C100
// PON_TEST: poke=0x4F000115:{0|2|3|0xFF}
PON_FUNC(0x0009C201) bool SX3AIOpinions::IsFamiliar(OvlHeader* h) {
    if (!Has(h))
        return false;
    return Find(h)->maxLevel > 2;
}

// PON_TEST: conv=thiscall args={0x40000000|0|5} ret=bool seeds=96 use=op execute=0x0009C100 stub=0x0009C0DC:{0x40500000|0}
PON_FUNC(0x0009C227) u8 SX3AIOpinions::LevelOf(OvlHeader* h) {
    if (Has(h)) {
        SX3AIOpinion* o = Find(h);
        if (o != NULL)
            return o->level;
    }
    return 0;
}

// ==== empty debug hooks ==========================================================================

// PON_TEST: conv=thiscall args=int,float,float,float,int,int,int ret=void
PON_FUNC(0x0009C252) void SX3AIDebugDraw::Mark(s32 a1, Vec3 pos, s32 a5, s32 a6, s32 a7) {
}

// Also slot code of other files' vftables (identical code folding).
// PON_TEST: conv=thiscall args=int,ptr,int,int,int ret=void
PON_FUNC(0x0009C255) void SX3AIDebugDraw::Line(s32 a1, void* a2, s32 a3, s32 a4, s32 a5) {
}

// PON_TEST: conv=thiscall args=int,ptr,int,int,int,int ret=void
PON_FUNC(0x0009C258) void SX3AIDebugDraw::Text(s32 a1, void* a2, s32 a3, s32 a4, s32 a5, s32 a6) {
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

// ==== relations ====================================================================================

// The relation to brain `other` (0 without a header); negative is friendly.
// PON_TEST: conv=thiscall args={0x40000000|0} ret=int seeds=64 poke=0x40000280:{0x40100000|0} stub=0x0009C17F:{5|-400}
PON_FUNC(0x0009C273) s32 SX3AIBrain::RelationTo(SX3AIBrain* other) {
    if (other == NULL || other->owner == NULL)
        return 0;
    return opinions.RelationTo(other->owner);
}

// PON_FIXTURE rel: poke=0x4F000198:{0|1|2} poke=0x40000098:{0|1|2} poke=0x002FD2EC:{0xFC18FED4|0x012C0000|0xFED50258}
// PON_FIXTURE rel: poke=0x002FD300:{0xFC7C012C|0x0000FED4} poke=0x002FD314:{0x00000258|0xFC7DFED3}
// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=128 use=rel stub=0x0009C273:{-300|-299|300|299|-900|-901|0}
PON_FUNC(0x0009C298) u8 SX3AIBrain::IsAlly(SX3AIBrain* other) {
    if (g_aiOverlord.relations[faction][other->faction] <= -300)
        return 1;
    return RelationTo(other) <= -300;
}

// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=128 use=rel stub=0x0009C273:{-300|-299|300|299|-900|-901|0}
PON_FUNC(0x0009C2D5) u8 SX3AIBrain::Hates(SX3AIBrain* other) {
    if (g_aiOverlord.relations[faction][other->faction] >= 300)
        return 1;
    return RelationTo(other) >= 300;
}

// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=128 use=rel stub=0x0009C273:{-300|-299|300|299|-900|-901|0}
PON_FUNC(0x0009C312) u8 SX3AIBrain::IsCloseAlly(SX3AIBrain* other) {
    if (g_aiOverlord.relations[faction][other->faction] <= -900)
        return 1;
    return RelationTo(other) <= -900;
}

// Whether the brain knows where `h`'s actor is: allies always; others when
// the opinion is at most `maxAge` updates old and at least `minLevel`
// (-1: any).
// PON_TEST: conv=thiscall args=0x40000000,{-1|9|3|0},{20|0|100} ret=bool seeds=128 use=gp
// PON_TEST: stub=0x0009C298:{0|1|0} stub=0x0009C0DC:{0x40500000|0} poke=0x40500010:{100|50|80|0}
// PON_TEST: poke=0x407006B0:{100|120} poke=0x40500014:{0|3|9|10|0xFF}
PON_FUNC(0x0009C34F) bool SX3AIBrain::Knows(OvlHeader* h, s32 minLevel, s32 maxAge) {
    if (IsAlly(h->brain))
        return true;
    SX3AIOpinion* o = opinions.Find(h);
    if (o == NULL || o->time + maxAge < Ovl_LevelTime())
        return false;
    if (minLevel == -1)
        return true;
    return (s32)o->level >= minLevel;
}

// ==== SX3AIOpinions (2/2): adding ====================================================================

// A free record for `h` (the oldest is forgotten when all ten are used),
// starting at the faction relation.
// PON_FIXTURE add: use=op poke=0x4F000294:0x40300000 poke=0x40300098:{0|3} poke=0x40300094:int
// PON_FIXTURE add: poke=0x4010005C:0x40400000 poke=0x40400098:{0|2|9} poke=0x40000000:0x40400000
// PON_TEST: conv=thiscall args={0x40000000|0x40100000} ret=ptr seeds=512 use=add stub=0x0009C147:{0}
// PON_TEST: poke=0x4F0001C8:{0|0x40000000|8} poke=0x4F000218:{0|5|6} poke=0x4F000240:{0|5|7} poke=0x4F0001A0:{4|0}
// PON_TEST: poke=0x4F000100:{0x40000000|0|5|6} poke=0x4F000150:{0|0x40000000|3} poke=0x4F0001F0:{0x40000000|0|9}
PON_FUNC(0x0009C3CD) SX3AIOpinion* SX3AIOpinions::Create(OvlHeader* h) {
    if (count >= 10)
        RemoveOldest();
    count++;
    for (s32 i = 0; i < 10; i++) {
        if (items[i].header == NULL) {
            SX3AIOpinion* o = &items[i];
            memset(o, 0, sizeof(SX3AIOpinion));
            o->header = h;
            o->m_20 = g_aiOverlord.relations[owner->faction][((SX3AICombatantBase*)h->brain)->faction];
            return o;
        }
    }
    AI_ReportCurrent_0009D13E(owner->id);
    items[0].header = h;
    return &items[0];
}

// Records seeing `h`'s actor at `pos` with `level` at `time` (0: now). A
// lower level does not replace a higher one within 10 updates (levels 9 and
// 10 within 20).
// PON_TEST: conv=thiscall args={0x40000000|0x40100000},float,float,float,{0|3|9|10|11},{0|100|95|0} ret=void seeds=1024
// PON_TEST: use=add use=gp execute=0x0009C0DC stub=0x0009C3CD:{0x4F000150} poke=0x4F000114:{0|3|9|10|11}
// PON_TEST: poke=0x4F000110:{100|85|91|0} poke=0x407006B0:{100|110} poke=0x4F000115:{0|9|11}
PON_FUNC(0x0009C457) void SX3AIOpinions::Add(OvlHeader* h, Vec3 pos, s32 level, s32 time) {
    SX3AIOpinion* o = Find(h);
    if (o == NULL)
        o = Create(h);
    s32 t = time;
    if (t == 0)
        t = Ovl_LevelTime();
    u8 cur = o->level;
    if ((s32)cur > level && t - o->time < 10)
        return;
    if ((cur == 10 || cur == 9) && level < (s32)cur && t - o->time < 20)
        return;
    o->time = t;
    if ((s32)cur != level)
        o->level = (u8)level;
    if (level > (s32)o->maxLevel)
        o->maxLevel = (u8)level;
    o->pos = pos;
}

// PON_TEST: conv=thiscall args=0x40000000,{0|5} ret=void seeds=64 poke=0x40000010:int
PON_FUNC(0x0009C4ED) void SX3AIOpinions::AddCopy(SX3AIOpinion* from, s32 time) {
    if (time == 0)
        time = from->time;
    Add(from->header, from->pos, from->level, time);
}

// PON_TEST: conv=thiscall args={0x40000000|0x40100000},int ret=void seeds=64 use=add execute=0x0009C0DC
// PON_TEST: stub=0x0009C3CD:{0x4F000150}
PON_FUNC(0x0009C524) void SX3AIOpinions::AddCount(OvlHeader* h, s32 n) {
    SX3AIOpinion* o = Find(h);
    if (o == NULL)
        o = Create(h);
    o->m_1C += n;
    o->m_20 += n;
}

// PON_TEST: conv=thiscall args={0x40000000|0x40100000},int ret=void seeds=64 use=add execute=0x0009C0DC
// PON_TEST: stub=0x0009C3CD:{0x4F000150}
PON_FUNC(0x0009C547) void SX3AIOpinions::AddWeight(OvlHeader* h, s32 n) {
    SX3AIOpinion* o = Find(h);
    if (o == NULL)
        o = Create(h);
    o->m_24 = (f32)n + o->m_24;
}

// PON_TEST: conv=thiscall args={0x40000000|0x40100000} ret=void seeds=64 use=add execute=0x0009C0DC
// PON_TEST: stub=0x0009C3CD:{0x4F000150} poke=0x4F000120:{0|409|410|1000} poke=0x4F000170:{0|409|410|-5}
PON_FUNC(0x0009C570) void SX3AIOpinions::RaiseTo410(OvlHeader* h) {
    SX3AIOpinion* o = Find(h);
    if (o == NULL)
        o = Create(h);
    s32 v = o->m_20;
    if (v < 410) {
        o->m_1C += 410 - v;
        o->m_20 = 410;
    }
}

// ==== SX3AIFactionController ==========================================================================

// PON_FIXTURE fc: poke=0x4F0001A0:{0|0x40500000|0} poke=0x4F0001A4:{0x40500000|0} poke=0x4F0001CC:{0|7}
// PON_FIXTURE fc: poke=0x4F0001C8:{0|9} poke=0x4F000184:int poke=0x4F00018C:int poke=0x4F000198:int poke=0x4F00019C:int
// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=64 use=fc
// PON_TEST: poke=0x4F00019C:{0|5} poke=0x4F000194:{0|1}
PON_FUNC(0x0009C5F7) bool SX3AIFactionController::AddBrain(SX3AIBrain* brain) {
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] == NULL) {
            brains[i] = brain;
            brain->group = this;
            brain->faction = faction;
            brain->blocks = blocks | lockBits;
            count++;
            return true;
        }
    }
    return false;
}

// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=64 use=fc
// PON_TEST: poke=0x4F0002A0:{0|5} poke=0x4F0002A4:{0|5} poke=0x4F0002A8:{0|1} poke=0x4F0002AC:{0|1}
PON_FUNC(0x0009C64B) bool SX3AIFactionController::AddSquad(SX3AISquad* squad) {
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] == NULL) {
            squads[i] = squad;
            squad->faction = faction;
            squad->group = this;
            squad->blocks = blocks | lockBits;
            return true;
        }
    }
    return false;
}

// PON_TEST: conv=thiscall args={0x40500000|0x40600000|0} ret=bool seeds=64 use=fc
PON_FUNC(0x0009C699) bool SX3AIFactionController::RemoveBrain(SX3AIBrain* brain) {
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] == brain) {
            brains[i] = NULL;
            brain->group = NULL;
            brain->blocks = 0;
            count--;
            return true;
        }
    }
    return false;
}

// PON_TEST: conv=thiscall args={0x40500000|0x40600000|0} ret=bool seeds=64 use=fc poke=0x4F0002A0:{0x40500000|0}
// PON_TEST: poke=0x4F0002CC:{0x40600000|0}
PON_FUNC(0x0009C6D9) bool SX3AIFactionController::RemoveSquad(SX3AISquad* squad) {
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] == squad) {
            squads[i] = NULL;
            squad->faction = 0;
            squad->group = NULL;
            squad->blocks = 0;
            return true;
        }
    }
    return false;
}

// A random brain `brain` hates among the visible (actor flag 0x20000000, not
// 4) ones; with more than 16 a random slot is replaced. The position and the
// `exclude` test are computed and not used (original).
// PON_FIXTURE many: poke=0x002FD3C0:{19|19|12|-1} poke=0x002FD1EC:0x40500000 poke=0x405006DC:0 poke=0x40500280:0x40501000 poke=0x40501060:0x40502000 poke=0x40502088:0x20000000
// PON_FIXTURE many: poke=0x405020CC:{0x44610000|0x44E10000} poke=0x405020D0:0 poke=0x405020D4:0x41F00000 poke=0x40501204:{0|1|5} poke=0x002FD1F0:0x40510000 poke=0x405106DC:1 poke=0x40510280:0x40511000 poke=0x40511060:0x40512000
// PON_FIXTURE many: poke=0x40512088:0x20000000 poke=0x405120CC:{0xC3160000|0xC3960000} poke=0x405120D0:0 poke=0x405120D4:0x00000000 poke=0x40511204:{0|1|5} poke=0x002FD1F4:0x40520000 poke=0x405206DC:2 poke=0x40520280:0x40521000
// PON_FIXTURE many: poke=0x40521060:0x40522000 poke=0x40522088:0x20000000 poke=0x405220CC:{0x42C80000|0x43480000} poke=0x405220D0:0 poke=0x405220D4:0x00000000 poke=0x40521204:{0|1|5} poke=0x002FD1F8:0x40530000 poke=0x405306DC:3
// PON_FIXTURE many: poke=0x40530280:0x40531000 poke=0x40531060:0x40532000 poke=0x40532088:{0x20000000|0x20000000|0x20000004} poke=0x405320CC:{0x44610000|0x44E10000} poke=0x405320D0:0 poke=0x405320D4:0x00000000 poke=0x40531204:{0|1|5} poke=0x002FD1FC:0x40540000
// PON_FIXTURE many: poke=0x405406DC:4 poke=0x40540280:0x40541000 poke=0x40541060:0x40542000 poke=0x40542088:0x20000000 poke=0x405420CC:{0x43960000|0x44160000} poke=0x405420D0:0 poke=0x405420D4:0x00000000 poke=0x40541204:{0|1|5}
// PON_FIXTURE many: poke=0x002FD200:0x40550000 poke=0x405506DC:5 poke=0x40550280:0x40551000 poke=0x40551060:0x40552000 poke=0x40552088:0x20000000 poke=0x405520CC:{0x42C80000|0x43480000} poke=0x405520D0:0 poke=0x405520D4:0x437A0000
// PON_FIXTURE many: poke=0x40551204:{0|1|5} poke=0x002FD204:0x40560000 poke=0x405606DC:6 poke=0x40560280:0x40561000 poke=0x40561060:0x40562000 poke=0x40562088:0x20000000
// PON_FIXTURE many: poke=0x405620CC:{0xC3160000|0xC3960000} poke=0x405620D0:0 poke=0x405620D4:0x00000000 poke=0x40561204:{0|1|5} poke=0x002FD208:0x40570000 poke=0x405706DC:7 poke=0x40570280:0x40571000 poke=0x40571060:0x40572000
// PON_FIXTURE many: poke=0x40572088:0x20000000 poke=0x405720CC:{0x43960000|0x44160000} poke=0x405720D0:0 poke=0x405720D4:0x00000000 poke=0x40571204:{0|1|5} poke=0x002FD20C:0x40580000 poke=0x405806DC:8 poke=0x40580280:0x40581000
// PON_FIXTURE many: poke=0x40581060:0x40582000 poke=0x40582088:{0x20000000|0x20000000|0x20000004} poke=0x405820CC:{0xC3160000|0xC3960000} poke=0x405820D0:0 poke=0x405820D4:0x00000000 poke=0x40581204:{0|1|5} poke=0x002FD210:0x40590000 poke=0x405906DC:9
// PON_FIXTURE many: poke=0x40590280:0x40591000 poke=0x40591060:0x40592000 poke=0x40592088:0x20000000 poke=0x405920CC:{0x42C80000|0x43480000} poke=0x405920D0:0 poke=0x405920D4:0x41F00000 poke=0x40591204:{0|1|5} poke=0x002FD214:0x405A0000
// PON_FIXTURE many: poke=0x405A06DC:10 poke=0x405A0280:0x405A1000 poke=0x405A1060:0x405A2000 poke=0x405A2088:0x20000000 poke=0x405A20CC:{0x42480000|0x42C80000} poke=0x405A20D0:0 poke=0x405A20D4:0x437A0000 poke=0x405A1204:{0|1|5}
// PON_FIXTURE many: poke=0x002FD218:0x405B0000 poke=0x405B06DC:11 poke=0x405B0280:0x405B1000 poke=0x405B1060:0x405B2000 poke=0x405B2088:0x20000000 poke=0x405B20CC:{0x42480000|0x42C80000} poke=0x405B20D0:0 poke=0x405B20D4:0x41F00000
// PON_FIXTURE many: poke=0x405B1204:{0|1|5} poke=0x002FD21C:0x405C0000 poke=0x405C06DC:12 poke=0x405C0280:0x405C1000 poke=0x405C1060:0x405C2000 poke=0x405C2088:0x20000000
// PON_FIXTURE many: poke=0x405C20CC:{0x42480000|0x42C80000} poke=0x405C20D0:0 poke=0x405C20D4:0x41F00000 poke=0x405C1204:{0|1|5} poke=0x002FD220:0x405D0000 poke=0x405D06DC:13 poke=0x405D0280:0x405D1000 poke=0x405D1060:0x405D2000
// PON_FIXTURE many: poke=0x405D2088:{0x20000000|0x20000000|0x20000004} poke=0x405D20CC:{0x44160000|0x44960000} poke=0x405D20D0:0 poke=0x405D20D4:0x437A0000 poke=0x405D1204:{0|1|5} poke=0x002FD224:0x405E0000 poke=0x405E06DC:14 poke=0x405E0280:0x405E1000
// PON_FIXTURE many: poke=0x405E1060:0x405E2000 poke=0x405E2088:0x20000000 poke=0x405E20CC:{0x43480000|0x43C80000} poke=0x405E20D0:0 poke=0x405E20D4:0x00000000 poke=0x405E1204:{0|1|5} poke=0x002FD228:0x405F0000 poke=0x405F06DC:15
// PON_FIXTURE many: poke=0x405F0280:0x405F1000 poke=0x405F1060:0x405F2000 poke=0x405F2088:0x20000000 poke=0x405F20CC:{0x44160000|0x44960000} poke=0x405F20D0:0 poke=0x405F20D4:0x41F00000 poke=0x405F1204:{0|1|5} poke=0x002FD22C:0x40600000
// PON_FIXTURE many: poke=0x406006DC:16 poke=0x40600280:0x40601000 poke=0x40601060:0x40602000 poke=0x40602088:0x20000000 poke=0x406020CC:{0x42C80000|0x43480000} poke=0x406020D0:0 poke=0x406020D4:0x41F00000 poke=0x40601204:{0|1|5}
// PON_FIXTURE many: poke=0x002FD230:0x40610000 poke=0x406106DC:17 poke=0x40610280:0x40611000 poke=0x40611060:0x40612000 poke=0x40612088:0x20000000 poke=0x406120CC:{0x44610000|0x44E10000} poke=0x406120D0:0 poke=0x406120D4:0x00000000
// PON_FIXTURE many: poke=0x40611204:{0|1|5} poke=0x002FD234:0x40620000 poke=0x406206DC:18 poke=0x40620280:0x40621000 poke=0x40621060:0x40622000 poke=0x40622088:{0x20000000|0x20000000|0x20000004}
// PON_FIXTURE many: poke=0x406220CC:{0x42C80000|0x43480000} poke=0x406220D0:0 poke=0x406220D4:0x00000000 poke=0x40621204:{0|1|5} poke=0x002FD238:0x40630000 poke=0x406306DC:19 poke=0x40630280:0x40631000 poke=0x40631060:0x40632000
// PON_FIXTURE many: poke=0x40632088:0x20000000 poke=0x406320CC:{0x43960000|0x44160000} poke=0x406320D0:0 poke=0x406320D4:0x437A0000 poke=0x40631204:{0|1|5}
// PON_FIXTURE pick: poke=0x40000280:0x40100000 poke=0x40100060:0x40110000 execute=0x0009D177,0x0004BDF5
// PON_FIXTURE pick: stub=0x0009C2D5:{1|1|1|0}
// PON_TEST: conv=thiscall args=0x40000000,ptr ret=ptr seeds=256 use=many use=pick stub=0x0009D1CF:{0|1}
PON_FUNC(0x0009C71A) SX3AIBrain* SX3AIFactionController::PickEnemy(SX3AIBrain* brain, SX3AIBrain* exclude) {
    Vec3 pos;
    brain->owner->GetPosition(&pos);
    if (!g_aiOverlord.HasBrain(exclude))
        g_aiOverlord.NextBrain(NULL);
    SX3AIBrain* cand[16];
    s32 n = 0;
    for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
        u32 f = b->owner->actor->m_88;
        if ((f & 0x20000000) && !(f & 4) && brain->Hates(b)) {
            if (n == 16)
                cand[Random_Range_0004BDF5(0, 16)] = b;
            else
                cand[n++] = b;
        }
    }
    if (n == 0)
        return NULL;
    return cand[Random_Range_0004BDF5(0, n)];
}

PON_REF(0x00085845, &AI_PlayerTarget_00085845);
PON_REF(0x00085862, &AI_PlayerHeader_00085862);

// Picks a target for `brain` among the visible brains it hates (up to 16,
// nearest kept): candidates within 1.4 x the nearest distance + 150 (or the
// preferred one's distance + 20) are weighted by relation + 20 x limit /
// distance (at least 1; +1400 for `prefer`; 1 for the player's target) and
// drawn at random. Without a preference, while fewer than half of the faction
// target the player, the player's brain is taken when it is a candidate.
// PON_FIXTURE tgt: use=many use=pick execute=0x0008444F,0x00017DC0 poke=0x401100CC:{0|0x42C80000} poke=0x401100D4:{0|0x42480000}
// PON_FIXTURE tgt: stub=0x0009C273:{0|50|-400|1000} stub=0x00085845:{0x40502000|0|0x40532000}
// PON_FIXTURE tgt: stub=0x00085862:{0x40511000|0|0x40521000} poke=0x4F00019C:{1|4|10}
// PON_TEST: conv=thiscall args=0x40000000,int,float,{0|0|0x40551000|0x40521000} ret=ptr seeds=512 use=tgt
PON_FUNC(0x0009C7CC) SX3AIBrain* SX3AIFactionController::PickTarget(SX3AIBrain* brain, s32 a2, f32 a3, OvlHeader* prefer) {
    Vec3 myPos;
    brain->owner->GetPosition(&myPos);
    SX3AIBrain* cand[16];
    f32 dist[16];
    s32 weight[16];
    s32 n = 0;
    f32 best = 2.73e37f;
    s32 bestIdx = 0;
    u8 full = 0;
    for (SX3AIBrain* b = g_aiOverlord.NextBrain(NULL); b != NULL; b = g_aiOverlord.NextBrain(b)) {
        u32 f = b->owner->actor->m_88;
        if (!(f & 0x20000000) || (f & 4))
            continue;
        if (brain->Hates(b)) {
            if (full) {
                // Draws until it hits the nearest one, which is replaced
                // (original; probably meant to spare it).
                do {
                    n = Random_Range_0004BDF5(0, 16);
                } while (n != bestIdx);
            }
            cand[n] = b;
            Vec3 t;
            x87 d = Vec3_DistanceSq_00017DC0(&myPos, b->owner->GetPosition(&t));
            f32 df = (f32)d;
            dist[n] = (f32)d;
            if ((x87)best > d) {
                best = df;
                bestIdx = n;
            }
            n++;
        }
        if (n == 16)
            full = 1;
    }
    if (full)
        n = 16;
    if (n == 0)
        return NULL;
    x87 r = (x87)sqrt((double)best) * (x87)1.4f + (x87)150.0f;
    f32 limit = (f32)(r * r);
    s32 total = 0;
    if (prefer != NULL) {
        Vec3 t;
        if (Vec3_DistanceSq_00017DC0(&myPos, prefer->GetPosition(&t)) > (x87)limit)
            limit = (f32)(Vec3_DistanceSq_00017DC0(&myPos, prefer->GetPosition(&t)) + (x87)20.0f);
    }
    s32 m = 0;
    for (s32 i = 0; i < n; i++) {
        if (!(limit > dist[i]))
            continue;
        SX3AIBrain* c = cand[i];
        cand[m] = c;
        s32 rel = brain->RelationTo(c);
        f32 w = limit * 20.0f / dist[i];
        s32 wi = (s32)((f32)rel + w);
        weight[m] = wi;
        if (wi <= 0)
            weight[m] = 1;
        if (prefer != NULL && c->owner == prefer)
            weight[m] += 0x578;
        if (AI_PlayerTarget_00085845() == c->owner->actor)
            weight[m] = 1;
        total += weight[m];
        m++;
    }
    if (m == 0)
        return NULL;
    s32 roll = Random_Range_0004BDF5(0, total);
    s32 k;
    for (k = 0; k < m; k++) {
        roll -= weight[k];
        if (roll <= 0)
            break;
    }
    OvlHeader* ph = AI_PlayerHeader_00085862();
    if (prefer != NULL || ph == NULL)
        return cand[k];
    SX3AIBrain* pick = cand[k];
    if (pick->owner == AI_PlayerHeader_00085862())
        return cand[k];
    if (0.5f > (f32)ph->m_204 / (f32)count) {
        for (s32 j = 0; j < m; j++) {
            if (cand[j]->owner == ph)
                return cand[j];
        }
    }
    return pick;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0009CA9B) SX3AIFactionController::SX3AIFactionController() {
    faction = 0;
    count = 0;
    for (s32 i = 0; i < 64; i++)
        brains[i] = NULL;
    for (s32 i = 0; i < 12; i++)
        squads[i] = NULL;
}

// Slot 1: passes the faction's lock bits to its squads, and with each
// brain's squad's to the brains.
// PON_FIXTURE fcall: poke=0x4F0001A0:{0x40500000|0} poke=0x4F0001A4:0 poke=0x4F0001A8:0 poke=0x4F0001AC:0 poke=0x4F0001B0:0 poke=0x4F0001B4:{0x40700000|0x40500000} poke=0x4F0001B8:0 poke=0x4F0001BC:0
// PON_FIXTURE fcall: poke=0x4F0001C0:0 poke=0x4F0001C4:0 poke=0x4F0001C8:0 poke=0x4F0001CC:0 poke=0x4F0001D0:0 poke=0x4F0001D4:0 poke=0x4F0001D8:0 poke=0x4F0001DC:0
// PON_FIXTURE fcall: poke=0x4F0001E0:0 poke=0x4F0001E4:0 poke=0x4F0001E8:0 poke=0x4F0001EC:0 poke=0x4F0001F0:0 poke=0x4F0001F4:0 poke=0x4F0001F8:0 poke=0x4F0001FC:0
// PON_FIXTURE fcall: poke=0x4F000200:0 poke=0x4F000204:0 poke=0x4F000208:0 poke=0x4F00020C:0 poke=0x4F000210:0 poke=0x4F000214:0 poke=0x4F000218:0 poke=0x4F00021C:0
// PON_FIXTURE fcall: poke=0x4F000220:0 poke=0x4F000224:0 poke=0x4F000228:0 poke=0x4F00022C:0 poke=0x4F000230:0 poke=0x4F000234:0 poke=0x4F000238:0 poke=0x4F00023C:0
// PON_FIXTURE fcall: poke=0x4F000240:0 poke=0x4F000244:0 poke=0x4F000248:0 poke=0x4F00024C:0 poke=0x4F000250:0 poke=0x4F000254:0 poke=0x4F000258:0 poke=0x4F00025C:0
// PON_FIXTURE fcall: poke=0x4F000260:0 poke=0x4F000264:0 poke=0x4F000268:0 poke=0x4F00026C:0 poke=0x4F000270:0 poke=0x4F000274:0 poke=0x4F000278:0 poke=0x4F00027C:0
// PON_FIXTURE fcall: poke=0x4F000280:0 poke=0x4F000284:0 poke=0x4F000288:0 poke=0x4F00028C:0 poke=0x4F000290:0 poke=0x4F000294:0 poke=0x4F000298:0 poke=0x4F00029C:{0x40900000|0}
// PON_FIXTURE fcall: poke=0x4F0002A0:{0x40600000|0} poke=0x4F0002A4:0 poke=0x4F0002A8:0 poke=0x4F0002AC:0 poke=0x4F0002B0:0 poke=0x4F0002B4:0 poke=0x4F0002B8:0 poke=0x4F0002BC:0
// PON_FIXTURE fcall: poke=0x4F0002C0:0 poke=0x4F0002C4:0 poke=0x4F0002C8:0 poke=0x4F0002CC:{0x40700000|0}
// PON_TEST: conv=thiscall ret=void seeds=96 use=fc use=fcall poke=0x4F000184:int poke=0x4F00018C:int
// PON_TEST: poke=0x4050027C:{0x40800000|0} poke=0x4070027C:{0|0x40800000} poke=0x40800084:int poke=0x4080008C:int
PON_FUNC(0x0009CAD5) void SX3AIFactionController::UpdateBlocks() {
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] != NULL)
            squads[i]->blocks = blocks | lockBits;
    }
    for (s32 i = 0; i < 64; i++) {
        SX3AIBrain* b = brains[i];
        if (b != NULL) {
            SX3AISquad* q = b->squad;
            u32 qb = q != NULL ? (q->blocks | q->lockBits) : 0;
            b->blocks = blocks | lockBits | qb;
        }
    }
}

// ==== SX3AIOverlord: the brain table =================================================================

// The brains in turn (NULL: the first), up to index `lastBrain`.
// PON_TEST: conv=thiscall args={0|0x40000000} ret=ptr seeds=96 poke=0x4F001618:{-1|0|3|63} poke=0x400006DC:{-1|0|2|63}
// PON_TEST: poke=0x4F001444:{0|0x40500000} poke=0x4F001448:{0x40600000|0} poke=0x4F001450:{0|0x40700000}
// PON_TEST: poke=0x4F001440:0x40800000
PON_FUNC(0x0009D177) SX3AIBrain* SX3AIOverlord::NextBrain(SX3AIBrain* after) {
    s32 last = lastBrain;
    s32 i;
    if (after == NULL) {
        if (last < 0)
            return NULL;
        i = 0;
    } else {
        i = after->slot + 1;
        if (i > last)
            return NULL;
    }
    do {
        if (brains[i] != NULL)
            return brains[i];
        i++;
    } while (i <= last);
    return NULL;
}

// PON_TEST: conv=thiscall args={0|0x40500000|0x40600000} ret=bool seeds=64 poke=0x4F001444:{0|0x40500000}
// PON_TEST: poke=0x4F001540:{0x40600000|0}
PON_FUNC(0x0009D1CF) bool SX3AIOverlord::HasBrain(SX3AIBrain* brain) {
    if (brain == NULL)
        return false;
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] == brain)
            return true;
    }
    return false;
}

// ==== SX3AIOverlord (1/3) ===========================================================================

extern SX3NavMesh g_defaultNavMesh_00303B08;     // built by the dynamic initializers
PON_REF(0x00303B08, &g_defaultNavMesh_00303B08);
extern s32 g_aiUpdatingId_002FBE34;             // the AI being updated (SX2AI.cpp's .bss)
PON_REF(0x002FBE34, &g_aiUpdatingId_002FBE34);

void __stdcall eh_vector_constructor_iterator_001F93BA(void* p, u32 size, s32 count, void* ctor, void* dtor);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
void __stdcall eh_vector_destructor_iterator_001F92F8(void* p, u32 size, s32 count, void* dtor);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
extern const void* const SX3AIOverlord_vftable_00287DE0[];
PON_REF(0x00287DE0, &SX3AIOverlord_vftable_00287DE0);
void __thiscall SX3AIEntity_Dtor_00097864(SX3AIEntity* self);      // ~SX3AIEntity by address (the element destructor)
PON_REF(0x00097864, &SX3AIEntity_Dtor_00097864);
void __thiscall SX3AIFactionController_Ctor_0009CA9B(SX3AIFactionController* self);
PON_REF(0x0009CA9B, &SX3AIFactionController_Ctor_0009CA9B);

// ~SX3AIOverlord: the faction controllers are destroyed through the
// destructor iterator (their destructor is ~SX3AIEntity), then the base part
// (inlined: its vptr).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0009CB46) void __thiscall SX3AIOverlord_Dtor_0009CB46(SX3AIOverlord* self) {
    *(const void* const**)self = SX3AIOverlord_vftable_00287DE0;
    eh_vector_destructor_iterator_001F92F8(self->factionStore, 0x1D0, 10, (void*)&SX3AIEntity_Dtor_00097864);
    *(const void* const**)self = SX3AIEntity_vftable_002879BC;
}

// Slot 0 of the SX3AIOverlord vftable (compiler-generated; written out).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x0009CB8C) void* __thiscall SX3AIOverlord_ScalarDeletingDtor_0009CB8C(SX3AIOverlord* self, u32 flags) {
    SX3AIOverlord_Dtor_0009CB46(self);
    if (flags & 1)
        operator delete(self);
    return self;
}

// PON_TEST: conv=thiscall args={3|0|7} ret=ptr seeds=64 poke=0x4F001414:{0x40500000|0} poke=0x405002D8:{3|7}
// PON_TEST: poke=0x4F001418:{0x40600000|0} poke=0x406002D8:{7|0} poke=0x4F001440:{0|0x40700000} poke=0x407002D8:{0|3}
PON_FUNC(0x0009CBA8) SX3AISquad* SX3AIOverlord::FindSquad(s32 number) {
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] != NULL && squads[i]->number == number)
            return squads[i];
    }
    return NULL;
}

PON_REF(0x00097AA5, &SX3AIBrain::UpdateNavMask);
void Cs_AddFlags30000000_0001F0AE(OvlActor* actor);     // CharacterScripts.cpp
PON_REF(0x0001F0AE, &Cs_AddFlags30000000_0001F0AE);
void __thiscall Actor_ApplyMood_000AF54C(OvlActor* actor);   // SX2Actor.cpp
PON_REF(0x000AF54C, &Actor_ApplyMood_000AF54C);

// Registers a brain: its number (the actor's handle, given one from nextId
// if it has none), its nav mesh and route, faction, optional squad, the
// player's flags (faction 6), mood, and a slot. The no-mesh warning prints
// the overlord's number (original).
// PON_FIXTURE add2: poke=0x40000280:{0x40100000|0x40100000|0} poke=0x40100060:0x40110000 poke=0x4011014C:{-1|5|-1}
// PON_FIXTURE add2: poke=0x401101A0:0x40120000 poke=0x4F001610:{2000|7} stub=0x000A29C1:{0x40200000|0}
// PON_FIXTURE add2: poke=0x4020007C:{3|0} execute=0x0008444F poke=0x40000244:{0|0x40200000}
// PON_FIXTURE add2: poke=0x4F001444:{0|0x40500000} poke=0x4F001448:{0|0x40500000} poke=0x4F001618:{0|1|5}
// PON_TEST: conv=thiscall args=0x40000000,{0|6|3},{0|0x40800000} ret=void seeds=128 use=add2
// PON_TEST: stub=0x0009C5F7:{0|1} stub=0x0009E9E9:{0}
PON_FUNC(0x0009CBDB) void SX3AIOverlord::AddBrain(SX3AIBrain* brain, s32 faction, SX3AISquad* squad) {
    OvlHeader* h = brain->owner;
    if (h != NULL) {
        OvlActor* a = h->actor;
        if (a->m_14C == -1) {
            a->m_14C = nextId;
            brain->id = brain->owner->actor->m_14C;
            nextId++;
        }
        brain->id = brain->owner->actor->m_14C;
    } else {
        brain->id = nextId;
        nextId++;
    }
    OvlHeader* o = brain->owner;
    OVL_OPAQUE(o);
    brain->navMesh = g_navMeshes.FindMesh(o->actor->team->id, o->GetPositionV(), false, true);
    if (brain->navMesh != NULL) {
        brain->route.Reset(brain->navMesh->slot);
    } else {
        RimTrace("Warning, AI character %i was spawned in a place without a NavMesh.  I hope your not going to have "
                 "him move around.\n",
                 id);
        brain->route.Reset(-1);
    }
    brain->UpdateNavMask();
    if (brain->navMesh == NULL)
        RimTrace("Error! No mesh found for section AI spawned in!\n");
    Faction(faction)->AddBrain(brain);
    if (squad != NULL)
        squad->Add(brain);
    if (faction == 6)
        Cs_AddFlags30000000_0001F0AE(brain->owner->actor);
    OvlHeader* h2 = brain->owner;
    OVL_OPAQUE(h2);
    if (h2 != NULL && h2->actor != NULL)
        Actor_ApplyMood_000AF54C(h2->actor);
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] == NULL) {
            brain->slot = i;
            brains[i] = brain;
            if (i > lastBrain)
                lastBrain = i;
            return;
        }
    }
}

// Removes a squad from the overlord and its faction, and deletes it.
// PON_TEST: conv=thiscall args=0x40000000 ret=void seeds=64 poke=0x40000000:0x00288028 poke=0x40000098:{0|3|9}
// PON_TEST: poke=0x4F001414:{0x40000000|0} poke=0x4F001418:{0|0x40000000} stub=0x0009C6D9:{0|1}
PON_FUNC(0x0009CD44) void SX3AIOverlord::DeleteSquad(SX3AISquad* squad) {
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] == squad) {
            squads[i] = NULL;
            break;
        }
    }
    SX3AIFactionController* f = Faction(squad->faction);
    OVL_OPAQUE(f);
    if (f != NULL)
        f->RemoveSquad(squad);
    delete squad;
}

OvlActor* Actor_NextActive_000ABA35(OvlActor* actor);       // SX2Actor.cpp
PON_REF(0x000ABA35, &Actor_NextActive_000ABA35);
PON_REF(0x0008D4EE, &OvlHeader::Forget);

// Every actor's header forgets `actor`; the squads too (the loop runs over 20
// entries, so it also calls the squad method on the first 8 brains:
// original); scheduled events for it are cancelled; it stops being watched.
// PON_FIXTURE fa: stub=0x000ABA35:{0x40500000|0x40600000|0} poke=0x4050016C:{0x40510000|0} poke=0x4060016C:{0|0x40610000}
// PON_FIXTURE fa: poke=0x4F001414:{0x40700000|0} poke=0x4F001440:{0|0x40800000} poke=0x4F001444:{0x40900000|0}
// PON_FIXTURE fa: poke=0x4F001460:{0x40A00000|0} poke=0x4F001464:0
// PON_TEST: conv=thiscall args=0x40000000 ret=void seeds=64 use=fa poke=0x4F000198:{0x40000000|0} poke=0x4F0001AC:{0x40000000|5}
PON_FUNC(0x0009CD91) void SX3AIOverlord::ForgetActor(OvlActor* actor) {
    for (OvlActor* a = Actor_NextActive_000ABA35(NULL); a != NULL; a = Actor_NextActive_000ABA35(a)) {
        if (a->header != NULL)
            a->header->Forget(actor);
    }
    SX3AISquad** q = squads;
    OVL_OPAQUE(q);
    for (s32 i = 20; i != 0; i--, q++) {
        if (*q != NULL)
            (*q)->Forget(actor);
    }
    Scheduler_CancelAll((SchedActor*)actor);
    for (s32 i = 0; i < 6; i++) {
        if (watchers[i] == actor)
            watchers[i] = NULL;
    }
}

// PON_TEST: conv=thiscall args={0x40500000|0|0x40600000} ret=int seeds=64 poke=0x4F001444:{0|0x40500000}
// PON_TEST: poke=0x4F001540:{0x40600000|0}
PON_FUNC(0x0009CDFF) s32 SX3AIOverlord::IndexOf(SX3AIBrain* brain) {
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] == brain)
            return i;
    }
    return -1;
}

// PON_TEST: conv=thiscall args=ptr ret=void seeds=64 poke=0x4F000198:{0|5|5} poke=0x4F00019C:{0|5|5} poke=0x4F0001A0:{0|5|5}
// PON_TEST: poke=0x4F0001A4:{0|5|5} poke=0x4F0001A8:{0|5|5} poke=0x4F0001AC:{0|5|5|5}
PON_FUNC(0x0009CE1E) void SX3AIOverlord::AddWatcher(OvlActor* actor) {
    for (s32 i = 0; i < 6; i++) {
        if (watchers[i] == NULL) {
            watchers[i] = actor;
            return;
        }
    }
}

// PON_TEST: conv=thiscall args=0x40000000,{0|3|9} ret=void seeds=64 stub=0x0009C64B:{0|1} poke=0x4F001610:int
// PON_TEST: poke=0x4F001414:{0|5} poke=0x4F001418:{0|5} poke=0x4F00141C:5 poke=0x4F001420:5 poke=0x4F001424:5
// PON_TEST: poke=0x4F001428:5 poke=0x4F00142C:5 poke=0x4F001430:5 poke=0x4F001434:5 poke=0x4F001438:5
// PON_TEST: poke=0x4F00143C:5 poke=0x4F001440:{0|5}
PON_FUNC(0x0009CE44) void SX3AIOverlord::AddSquad(SX3AISquad* squad, s32 faction) {
    squad->id = nextId;
    nextId++;
    Faction(faction)->AddSquad(squad);
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] == NULL) {
            squads[i] = squad;
            return;
        }
    }
    squad->faction = faction;
}

// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x4F001414:{0x40500000|0} poke=0x4F001440:{0|0x40600000}
// PON_TEST: poke=0x4F001444:{0x40700000|0} poke=0x4F001540:{0|0x40800000}
PON_FUNC(0x0009CEA1) void SX3AIOverlord::ResetAllLocks() {
    ResetLocks(false);
    for (s32 i = 0; i < 10; i++)
        Faction(i)->ResetLocks(false);
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] != NULL)
            squads[i]->ResetLocks(false);
    }
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] != NULL)
            brains[i]->ResetLocks(false);
    }
}

// Back to the start of a level: counters, numbers, empty squad and brain
// tables, cleared locks, and the faction relations (-1000 friends, positive
// hostile; faction 8 friends with all, faction 9 hostile to all but 8).
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0009CF04) void SX3AIOverlord::Reset(s32 unused) {
    memset((u8*)this + 0xC0, 0, 0x20);
    losTests = 0;
    losTestsSum = 0;
    losTestsAvg = 0.0f;
    updates = 0.0f;
    resetStats = 0;
    nextId = 2000;
    id = 999999;
    for (s32 i = 0; i < 12; i++)
        squads[i] = NULL;
    for (s32 i = 0; i < 10; i++) {
        Faction(i)->id = i + 999000;
        Faction(i)->faction = i;
    }
    for (s32 i = 0; i < 64; i++)
        brains[i] = NULL;
    defaultMesh = (SX3NavMesh*)&g_defaultNavMesh_00303B08;
    ResetAllLocks();
    for (s32 i = 0; i < 10; i++) {
        for (s32 j = 0; j < 10; j++)
            relations[i][j] = i == j ? -1000 : 0;
    }
    relations[5][6] = -1000;
    relations[5][7] = -800;
    relations[5][2] = 600;
    relations[5][4] = 600;
    relations[5][3] = 800;
    relations[6][2] = 600;
    relations[6][3] = 950;
    relations[6][5] = -1000;
    relations[6][7] = -1000;
    relations[6][4] = 400;
    relations[2][3] = -950;
    relations[2][1] = -1000;
    relations[2][4] = 200;
    relations[2][6] = 700;
    relations[2][7] = 700;
    relations[2][5] = 650;
    relations[3][6] = 900;
    relations[3][7] = 600;
    relations[3][5] = 700;
    relations[3][4] = 500;
    relations[3][2] = -350;
    relations[3][1] = -350;
    relations[4][2] = 300;
    relations[4][3] = 500;
    relations[4][5] = 300;
    relations[4][6] = 400;
    relations[4][7] = 900;
    relations[1][3] = -400;
    relations[1][2] = -1000;
    relations[1][4] = 250;
    relations[1][6] = 200;
    relations[1][7] = 200;
    relations[1][5] = 200;
    for (s32 i = 0; i < 10; i++) {
        relations[8][i] = -1000;
        relations[i][8] = -1000;
        if (i != 9 && i != 8) {
            relations[9][i] = 1000;
            relations[i][9] = -1000;
        }
    }
    lastBrain = 0;
    m_1514 = 0;
    m_B4 = 0;
    m_F0 = 0;
    m_B8 = 0;
}

// The AI being updated (0x002FBE34 when `id` is -1) is reported when it is
// not an actor any more, or that the caller is outside the AI update.
// PON_TEST: args={-1|0|5|-7} ret=void seeds=64 poke=0x002FBE34:{0|9|-2} stub=0x000AF37C:{0|0x40000000}
PON_FUNC(0x0009D13E) void AI_ReportCurrent_0009D13E(s32 id) {
    if (id == -1)
        id = g_aiUpdatingId_002FBE34;
    if (id <= 0) {
        RimTrace("\nOutside of AI update function. Can not determine what intiated call\n");
        return;
    }
    if (Actor_FromHandle_000AF37C(id) == NULL)
        RimTrace("\nCurrently updating AI could not be found in actor list! (possibly dead) ID: %i \n", id);
}

// Slot 1: the overlord's lock bits go to each faction controller, which
// passes them on.
// PON_FIXTURE fvt: poke=0x4F0001F4:0x00287DD4 poke=0x4F0003C4:0x00287DD4 poke=0x4F000594:0x00287DD4 poke=0x4F000764:0x00287DD4
// PON_FIXTURE fvt: poke=0x4F000934:0x00287DD4 poke=0x4F000B04:0x00287DD4 poke=0x4F000CD4:0x00287DD4 poke=0x4F000EA4:0x00287DD4
// PON_FIXTURE fvt: poke=0x4F001074:0x00287DD4 poke=0x4F001244:0x00287DD4
// PON_TEST: conv=thiscall ret=void seeds=64 use=fvt poke=0x4F000184:int poke=0x4F00018C:int
PON_FUNC(0x0009D1F7) void SX3AIOverlord::UpdateBlocks() {
    for (s32 i = 0; i < 10; i++) {
        SX3AIFactionController* f = Faction(i);
        f->blocks = blocks | lockBits;
        f->UpdateBlocks();
    }
}

// ==== line-of-sight cache (1/2) =======================================================================

// PON_TEST: conv=thiscall args={0|5|127} ret=void seeds=64 poke=0x4F003500:0x40500000
PON_FUNC(0x0009D22B) void LOSCache::Free(s32 i) {
    recs[i].b = 0;
    recs[i].a = 0;
}

// PON_TEST: conv=thiscall ret=int seeds=64 poke=0x4F003500:0x40500000 poke=0x40500002:{0|1} poke=0x4050002A:{0|1}
// PON_TEST: poke=0x40500052:{0|7}
PON_FUNC(0x0009D24D) s32 LOSCache::FindFree() {
    s16* p = &recs[0].b;
    for (s32 i = 0; i < 128; i++, p += sizeof(LOSRecord) / 2) {
        if (*p == 0)
            return i;
    }
    return -1;
}

// Frees the records of every pair with brain slot `slot`.
// PON_TEST: conv=thiscall args={-1|0|5|63|64} ret=void seeds=64 stub=0x0009D22B:{0}
// PON_TEST: poke=0x4F000100:{-1|0x00030002} poke=0x4F00010A:{0xFFFFFFFF|0x00050004} poke=0x4F000280:{-1|7}
PON_FUNC(0x0009D26C) void LOSCache::ForgetBrain(s32 slot) {
    if (slot == -1 || slot >= 64)
        return;
    s16* col = &table[0][slot];
    s16* row = table[slot];
    for (s32 k = 64; k != 0; k--) {
        if (*col != -1) {
            Free(*col);
            *col = -1;
        }
        if (*row != -1) {
            Free(*row);
            *row = -1;
        }
        row++;
        col += 64;
    }
}

BOOL Actor_LOSBlocked_00085879(OvlActor* a, OvlActor* b, bool atFeet);     // AIHeader.cpp
PON_REF(0x00085879, &Actor_LOSBlocked_00085879);

// Tests the line of sight from `from` to `to` (counted in the overlord):
// clear sets all three times; blocked records where, on from's side when
// from is `a`.
// PON_TEST: conv=thiscall args=0x40000000,0x40100000 ret=void seeds=64 use=gp stub=0x00085879:{0|1|1}
// PON_TEST: poke=0x4000014C:{3|4} poke=0x4F000100:{3|0x00040003} poke=0x4000016C:0x40200000 poke=0x40200348:0x40300000
PON_FUNC(0x0009D2D4) void LOSRecord::Update(OvlActor* from, OvlActor* to) {
    g_aiOverlord.losTests++;
    g_aiOverlord.losTestsTotal++;
    s32 now = Ovl_LevelTime();
    if (!Actor_LOSBlocked_00085879(from, to, false)) {
        clearTime = now;
        timeB = now;
        timeA = now;
        return;
    }
    if (from->m_14C == a) {
        timeA = now;
        blockA = *(Vec3*)((u8*)from->header->m_348 + 0x64);
    } else {
        timeB = now;
        blockB = *(Vec3*)((u8*)from->header->m_348 + 0x64);
    }
}

// PON_TEST: args=0x40000000 ret=void seeds=64 poke=0x4000016C:0x40100000 poke=0x4010005C:0x40200000
// PON_TEST: poke=0x402006DC:{-1|0|5} stub=0x0009D26C:{0}
PON_FUNC(0x0009D36F) void LOS_ForgetActor_0009D36F(OvlActor* actor) {
    s32 slot = actor->header->brain->slot;
    if (slot != -1)
        g_losCache.ForgetBrain(slot);
}

// ==== SX3AIOverlord (2/3) ===========================================================================

void* operator new(unsigned int size, const char* file, int line) throw();     // SXAlloc.cpp (0x00046D5B)
void SX3AI_DebugName_00023ECD(void* object, const char* name);    // empty in this build
PON_REF(0x00023ECD, &SX3AI_DebugName_00023ECD);

// The squad with `number`, created ("AI_Squad") when there is none.
// PON_TEST: conv=thiscall args={3|7},{0|5} ret=ptr seeds=64 poke=0x4F001414:{0x40500000|0} poke=0x405002D8:{3|7}
// PON_TEST: stub=0x00046D5B:{0x40600000|0} stub=0x0009CE44:{0}
PON_FUNC(0x0009D393) SX3AISquad* SX3AIOverlord::GetSquad(s32 number, s32 faction) {
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] != NULL && squads[i]->number == number)
            return squads[i];
    }
    SX3AISquad* q = new (SX3AIOVERLORD_FILE, 0x37) SX3AISquad();
    SX3AI_DebugName_00023ECD(q, "AI_Squad");
    q->number = number;
    AddSquad(q, faction);
    return q;
}

// Marks the brain dying (0x80000000), makes every brain and squad forget its
// actor, and (unless it was already dying and is not registered) takes it out
// of its groups, the line-of-sight cache and the brain table.
// PON_FIXTURE rb: poke=0x40000008:{0|0x80000000} poke=0x40000280:0x40100000 poke=0x40100060:0x40110000
// PON_FIXTURE rb: poke=0x4F001444:{0x40500000|0|0x40000000} poke=0x40500280:0x40510000 poke=0x4F001448:{0x40000000|0}
// PON_FIXTURE rb: poke=0x4F00144C:{0x40000000|0x40600000} poke=0x40600280:0x40610000 poke=0x4F001414:{0x40700000|0}
// PON_FIXTURE rb: poke=0x4F001618:{0|1|2|5} stub=0x0009CDFF:{-1|3}
// PON_TEST: conv=thiscall args=0x40000000 ret=void seeds=128 use=rb
PON_FUNC(0x0009D42B) void SX3AIOverlord::RemoveBrain(SX3AIBrain* brain) {
    u8 wasDying = 0;
    if (brain->flags & 0x80000000)
        wasDying = 1;
    brain->SetFlags_000629AD(0x80000000);
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] != NULL)
            brains[i]->owner->Forget(brain->owner->actor);
    }
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] != NULL)
            squads[i]->opinions.Remove(brain->owner);
    }
    if (wasDying && IndexOf(brain) == -1)
        return;
    brain->LeaveGroups();
    LOS_ForgetActor_0009D36F(brain->owner->actor);
    for (s32 i = 0; i < 64; i++) {
        if (brains[i] == brain) {
            brain->slot = -1;
            brains[i] = NULL;
            if (i == lastBrain) {
                lastBrain = 0;
                for (s32 j = i; j >= 0; j--) {
                    if (brains[j] != NULL) {
                        lastBrain = j;
                        break;
                    }
                }
            }
            return;
        }
    }
}

// PON_TEST: conv=thiscall args=0x40000000 ret=void stub=0x0009CD91:{0}
PON_FUNC(0x0009D52B) void SX3AIOverlord::ForgetHeader(OvlHeader* h) {
    ForgetActor(h->actor);
}

// The overlord (0x002FBEA8), run by the dynamic initializers (0x00218FBC).
// PON_TEST: conv=thiscall ret=ptr stub=0x0009CF04:{0}
PON_FUNC(0x0009D53A) SX3AIOverlord::SX3AIOverlord() {
    eh_vector_constructor_iterator_001F93BA(factionStore, 0x1D0, 10, (void*)&SX3AIFactionController_Ctor_0009CA9B,
                                            (void*)&SX3AIEntity_Dtor_00097864);
    Reset(1);
}

// ==== line-of-sight cache (2/2) =======================================================================

// Updates since the line was last tested (the later of the two blocked times).
// PON_TEST: conv=thiscall ret=int use=gp poke=0x4F000108:int poke=0x4F00010C:int
PON_FUNC(0x0009DB86) s32 LOSRecord::Age() {
    s32 t = timeA;
    if (t <= timeB)
        t = timeB;
    return Ovl_LevelTime() - t;
}

// Whether the last test found the line clear.
// PON_TEST: conv=thiscall ret=bool seeds=64 use=gp poke=0x4F000104:{5|9} poke=0x4F000108:{5|7} poke=0x4F00010C:{3|9}
PON_FUNC(0x0009DB9F) bool LOSRecord::IsClear() {
    s32 age = Age();
    return age == Ovl_LevelTime() - clearTime;
}

// PON_TEST: conv=thiscall args=int,int ret=void
PON_FUNC(0x0009DBBF) void LOSRecord::Init(s16 a_, s16 b_) {
    a = a_;
    b = b_;
    timeB = -1000;
    timeA = -1000;
    clearTime = -1000;
}

// The cache at 0x002FD3C8 (dynamic initializer 0x00218FD2): free records,
// every pair unknown.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0009DBE1) LOSCache::LOSCache() {
    VectorConstructorIterator_00011087(records, sizeof(LOSRecord), 128, (void*)&EmptyCtor_000FA33B);
    recs = records;
    memset(table, 0xFF, sizeof(table));
}

// A record for brain slots i and j (NULL when out of range or full).
// /GL: callers keep EDX and ECX across FindFree and Init, which run.
// PON_TEST: conv=thiscall args={-1|0|5|63|64},{-1|0|7|63|64} ret=ptr seeds=128 execute=0x0009D24D,0x0009DBBF
// PON_TEST: poke=0x4F003500:0x40500000 poke=0x40500002:{0|1} poke=0x4050002A:{0|1} poke=0x40500052:{0|7}
PON_FUNC(0x0009DC14) LOSRecord* LOSCache::Create(s32 i, s32 j) {
    if (i == -1 || j == -1 || i >= 64 || j >= 64)
        return NULL;
    s32 k = FindFree();
    if (k == -1)
        return NULL;
    LOSRecord* r = &recs[k];
    r->Init((s16)i, (s16)j);
    table[i][j] = (s16)k;
    return r;
}

// Moves a brain to another faction (a dead one keeps its dying flag).
// PON_TEST: conv=thiscall args=0x40000000,{0|3|6} ret=void seeds=64 poke=0x40000008:{0|0x80000000|0x80000010}
// PON_TEST: stub=0x0009D42B:{0} stub=0x0009CBDB:{0}
PON_FUNC(0x0009DC69) void SX3AIOverlord::ChangeFaction(SX3AIBrain* brain, s32 faction) {
    u8 dead = 0;
    if (brain->flags & 0x80000000) {
        dead++;
        RimTrace("ChangeAIFaction: WARNING!!! Faction changed for dead character");
    }
    RemoveBrain(brain);
    if (!dead)
        brain->flags &= 0x7FFFFFFF;
    AddBrain(brain, faction, NULL);
}

// The record of two actors' brains (created when missing).
// PON_FIXTURE losget: poke=0x4000016C:0x40100000 poke=0x4010005C:0x40200000 poke=0x402006DC:{-1|0|5|63|64|9}
// PON_FIXTURE losget: poke=0x4030016C:0x40400000 poke=0x4040005C:0x40500000 poke=0x405006DC:{-1|0|9|63|64|5}
// PON_FIXTURE losget: poke=0x4F003500:0x40600000 stub=0x0009DC14:{0}
// PON_TEST: conv=thiscall args=0x40000000,0x40300000 ret=ptr seeds=128 use=losget
// PON_TEST: poke=0x4F000110:{0xFFFFFFFF|0x00030003} poke=0x4F000390:{0xFFFFFFFF|0x00040004} poke=0x4F000108:{0xFFFFFFFF|0x00020002}
PON_FUNC(0x0009DCAB) LOSRecord* LOSCache::Get(OvlActor* a, OvlActor* b) {
    s32 i = a->header->brain->slot;
    s32 j = b->header->brain->slot;
    if (i == -1 || j == -1)
        return NULL;
    if (i > j) {
        s32 t = i;
        i = j;
        j = t;
    }
    if (i >= 64 || j >= 64)
        return NULL;
    s16* e = &table[i][j];
    if (*e == -1) {
        Create(i, j);
        if (*e == -1)
            return NULL;
    }
    return &recs[*e];
}

// ==== SX3AISquad (1/2) ===============================================================================

// Forgets `actor` as the squad's leader brain (+0x234) or followed header.
// PON_TEST: conv=thiscall args=0x40000000 ret=void seeds=64 poke=0x4000016C:0x40100000 poke=0x4010005C:0x40200000
// PON_TEST: poke=0x4F000334:{0x40200000|0} poke=0x4F000390:{0x40100000|5}
PON_FUNC(0x0009DF09) void SX3AISquad::Forget(OvlActor* actor) {
    if ((void*)opinions.owner == actor->header->brain)
        opinions.owner = NULL;
    if (m_290 == actor->header)
        m_290 = NULL;
}

PON_REF(0x000978C6, &SX3AIBrain::SetState);

// Takes a brain out of the squad (it gets its group's lock bits back; a
// brain in state 4 is set to 0); the last one deletes the squad.
// PON_TEST: conv=thiscall args={0x40000000|0x40500000} ret=bool seeds=64 poke=0x4F000340:{0x40000000|0}
// PON_TEST: poke=0x4F000344:{0|0x40000000} poke=0x4F000394:{0x40000000|0} poke=0x400002A8:{4|1} poke=0x4000009C:0x40100000
// PON_TEST: poke=0x40100084:int poke=0x4010008C:int poke=0x4F00039C:{1|2} stub=0x0009CD44:{0}
PON_FUNC(0x0009DF3A) bool SX3AISquad::RemoveBrain(SX3AIBrain* brain) {
    for (s32 i = 0; i < 20; i++) {
        if (members[i] == brain) {
            members[i] = NULL;
            if (brain == captain)
                captain = NULL;
            brain->squad = NULL;
            if (brain->state == 4)
                brain->SetState(0, -1);
            SX3AIFactionController* g = brain->group;
            brain->blocks = g->blocks | g->lockBits;
            if (--count != 0)
                return true;
            g_aiOverlord.DeleteSquad(this);
            return false;
        }
    }
    return false;
}

// PON_TEST: conv=thiscall ret=ptr use=gp
PON_FUNC(0x0009E2BC) SX3AISquad::SX3AISquad() {
    for (s32 i = 0; i < 20; i++)
        members[i] = NULL;
    m_290 = NULL;
    captain = NULL;
    faction = 0;
    number = 0;
    count = 0;
    size = 0;
    state = 0;
    phase = 0;
    phaseTime = 0;
    m_2B0 = 0;
    prevTarget = 0;
    target = 0;
    created = Ovl_LevelTime();
    m_2B4 = 75.0f;
}

// Slot 1: the members get their faction's and the squad's lock bits.
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x4F000184:int poke=0x4F00018C:int
// PON_TEST: poke=0x4F000340:{0x40500000|0} poke=0x4050009C:0x40600000 poke=0x40600084:int poke=0x4060008C:int
// PON_TEST: poke=0x4F000344:0 poke=0x4F000348:0 poke=0x4F00034C:0 poke=0x4F000350:0 poke=0x4F000354:0 poke=0x4F000358:0
// PON_TEST: poke=0x4F00035C:0 poke=0x4F000360:0 poke=0x4F000364:0 poke=0x4F000368:0 poke=0x4F00036C:0 poke=0x4F000370:0
// PON_TEST: poke=0x4F000374:0 poke=0x4F000378:0 poke=0x4F00037C:0 poke=0x4F000380:0 poke=0x4F000384:0
// PON_TEST: poke=0x4F000388:{0|0x40500000} poke=0x4F00038C:0
PON_FUNC(0x0009E347) void SX3AISquad::UpdateBlocks() {
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m != NULL) {
            SX3AIFactionController* g = m->group;
            m->blocks = g->blocks | g->lockBits | blocks | lockBits;
        }
    }
}

// ==== line-of-sight queries ===========================================================================

// Whether `a` can see `b`: the cached test is repeated when older than
// `maxAge`, or (unless -1) older than `maxAge2` and not clear.
// PON_FIXTURE losq: stub=0x0009DCAB:{0x40500000|0x40500000|0} use=gp poke=0x407006B0:{100|200}
// PON_FIXTURE losq: poke=0x40500004:{100|50|90} poke=0x40500008:{100|50|190} poke=0x4050000C:{40|100|150}
// PON_FIXTURE losq: execute=0x0009DB86,0x0009DB9F stub=0x0009D2D4:{0}
// PON_TEST: args=0x40000000,0x40100000,{0|20|200},{-1|5|60} ret=bool seeds=128 use=losq
PON_FUNC(0x0009DD30) bool LOS_CanSee_0009DD30(OvlActor* a, OvlActor* b, s32 maxAge, s32 maxAge2) {
    LOSRecord* r = g_losCache.Get(a, b);
    if (r == NULL)
        return false;
    u8 test = 0;
    if (r->Age() > maxAge)
        test++;
    if (maxAge2 != -1 && !r->IsClear() && r->Age() > maxAge2)
        test = 1;
    if (test)
        r->Update(a, b);
    return r->IsClear();
}

PON_REF(0x0008448E, &OvlHeader::GetHeadPosition);
x87 Vec3_PitchDegrees_001134BE(const Vec3* v);      // VectorMath.cpp
PON_REF(0x001134BE, &Vec3_PitchDegrees_001134BE);

// Whether `a` sees `b`, also counting a blocked line as seen when it is
// steep (within 70 degrees of level) and the point that blocked it lies more
// than 0.8 x the distance from `a`'s head. When the blocked test is older
// than `maxAge` it is repeated only if the block lies within 160 of `b`'s
// head and not within 160 of `a`'s.
// PON_FIXTURE losf: use=losq poke=0x4000016C:0x40200000 poke=0x40200060:0x40000000 poke=0x4010016C:0x40300000
// PON_FIXTURE losf: poke=0x40300060:0x40100000 poke=0x400000CC:{0|0x42C80000} poke=0x400000D0:{0|0x42480000} poke=0x400000D4:0
// PON_FIXTURE losf: poke=0x401000CC:{0x43C80000|0x41200000|0} poke=0x401000D0:{0|0x447A0000} poke=0x401000D4:{0x43960000|0}
// PON_FIXTURE losf: poke=0x40500010:{0|0x43960000|0x42480000} poke=0x40500014:0 poke=0x40500018:{0|0x43480000}
// PON_FIXTURE losf: execute=0x0008448E,0x00017DC0,0x001134BE,0x00023E46 stub=0x000AF095:{0|1}
// PON_TEST: args=0x40000000,0x40100000,{0|20|200} ret=bool seeds=256 use=losf
PON_FUNC(0x0009DD9A) bool LOS_CanSeeFar_0009DD9A(OvlActor* a, OvlActor* b, s32 maxAge) {
    LOSRecord* r = g_losCache.Get(a, b);
    if (r == NULL)
        return false;
    if (r->Age() > maxAge)
        r->Update(a, b);
    if (r->IsClear())
        return true;
    Vec3 d;
    d.x = b->pos.x - a->pos.x;
    d.y = b->pos.y - a->pos.y;
    d.z = b->pos.z - a->pos.z;
    f32 len = (f32)d.Normalize_00023E46();
    if (fabs((double)Vec3_PitchDegrees_001134BE(&d)) > (double)70.0f)
        return false;
    Vec3 head;
    if (Ovl_LevelTime() - r->timeA > maxAge) {
        b->header->GetHeadPosition(&head);
        if (Vec3_DistanceSq_00017DC0(&head, &r->blockA) > (x87)25600.0f)
            return false;
        a->header->GetHeadPosition(&head);
        if ((x87)25600.0f > Vec3_DistanceSq_00017DC0(&head, &r->blockA))
            return false;
        r->Update(a, b);
    }
    f32 lim = (f32)((x87)len * (x87)0.8f);
    a->header->GetHeadPosition(&head);
    lim = (f32)((x87)lim * (x87)lim);
    if (Vec3_DistanceSq_00017DC0(&head, &r->blockA) > (x87)lim)
        return true;
    return false;
}

// ==== SX3AISquad (2/2) ===============================================================================

// PON_TEST: conv=thiscall args=0x40000000 ret=bool poke=0x4000027C:{0x4F000100|0}
PON_FUNC(0x0009DFBD) bool SX3AISquad::Has(SX3AIBrain* brain) {
    return brain->squad == this;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0009DFCF) void SX3AISquad::SetCaptain(SX3AIBrain* brain) {
    captain = brain;
}

// PON_FIXTURE mem: poke=0x4F000340:{0|0x40500000} poke=0x4F000344:{0|0x40600000} poke=0x4F000348:0 poke=0x4F00034C:0
// PON_FIXTURE mem: poke=0x4F000350:0 poke=0x4F000354:0 poke=0x4F000358:0 poke=0x4F00035C:0 poke=0x4F000360:0
// PON_FIXTURE mem: poke=0x4F000364:0 poke=0x4F000368:0 poke=0x4F00036C:0 poke=0x4F000370:0 poke=0x4F000374:0
// PON_FIXTURE mem: poke=0x4F000378:0 poke=0x4F00037C:0 poke=0x4F000380:0 poke=0x4F000384:0
// PON_FIXTURE mem: poke=0x4F000388:{0|0x40700000} poke=0x4F00038C:{0|0x40800000}
// PON_TEST: conv=thiscall ret=ptr seeds=64 use=mem
PON_FUNC(0x0009DFDC) SX3AIBrain* SX3AISquad::FirstMember() {
    for (s32 i = 0; i < 20; i++) {
        if (members[i] != NULL)
            return members[i];
    }
    return NULL;
}

// The last living member becomes the captain.
// PON_TEST: conv=thiscall ret=void seeds=64 use=mem stub=0x00083AD0:{0|1|0}
PON_FUNC(0x0009DFFD) void SX3AISquad::ChooseCaptain() {
    SX3AIBrain* c = NULL;
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m != NULL && !m->owner->IsDead())
            c = members[i];
    }
    if (c != NULL) {
        captain = c;
        RimTrace("New Captain Chosen for Squad\n");
    } else {
        RimTrace("No acceptable Captain found for squad!\n");
    }
}

// PON_TEST: conv=thiscall args={0|0x40500000|0x40600000|0x40700000|0x40800000|5} ret=ptr seeds=96 use=mem
PON_FUNC(0x0009E04C) SX3AIBrain* SX3AISquad::NextMember(SX3AIBrain* after) {
    s32 i = 0;
    if (after == NULL) {
        for (; i < 20; i++) {
            if (members[i] != NULL)
                return members[i];
        }
        return NULL;
    }
    for (; i < 20; i++) {
        if (members[i] == after)
            break;
    }
    for (i++; i < 20; i++) {
        if (members[i] != NULL)
            return members[i];
    }
    return NULL;
}

// Shares the freshest opinion of `h` among the squad (taken over by the
// squad, reporter `brain`, else the first member); a member's newer one
// (level above 4) wins. The reporter learns it when it is 10 updates newer
// than its own.
// PON_FIXTURE share: use=mem execute=0x0009C0DC stub=0x0009C4ED:{0} stub=0x0009C457:{0} stub=0x0009E04C:{0x40500000|0}
// PON_FIXTURE share: poke=0x405000A0:{0x40100000|0} poke=0x405000B0:{10|50} poke=0x405000B4:{3|5}
// PON_FIXTURE share: poke=0x406000A0:{0x40100000|7} poke=0x406000B0:{30|9} poke=0x406000B4:{5|9}
// PON_FIXTURE share: poke=0x407000A0:{0|0x40100000} poke=0x407000B0:{60|1} poke=0x407000B4:{9|1}
// PON_FIXTURE share: poke=0x408000A0:{0x40100000|0} poke=0x408000B0:{20|70} poke=0x408000B4:{1|6}
// PON_FIXTURE share: poke=0x4F0001A0:{0x40100000|0} poke=0x4F0001B0:{0|40} poke=0x4F0001B4:{2|8}
// PON_TEST: conv=thiscall args={0|0x40500000|0x40600000},0x40100000 ret=bool seeds=256 use=share
PON_FUNC(0x0009E0A4) bool SX3AISquad::ShareOpinion(SX3AIBrain* brain, OvlHeader* h) {
    SX3AIOpinion* own = NULL;
    SX3AIOpinion* best = NULL;
    SX3AIBrain* b = brain;
    if (b == NULL)
        b = NextMember(NULL);
    else
        own = b->opinions.Find(h);
    if (b == NULL)
        return false;
    opinions.owner = b;
    SX3AIOpinion* s = opinions.Find(h);
    if (s != NULL)
        best = s;
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m != NULL) {
            SX3AIOpinion* o = m->opinions.Find(h);
            if (o != NULL && (best == NULL || (o->time > best->time && o->level > 4)))
                best = o;
        }
    }
    if (best == NULL)
        return false;
    opinions.AddCopy(best, 0);
    if (brain == NULL)
        return true;
    if (best == own)
        return false;
    if (own != NULL && best->time <= own->time + 10)
        return false;
    b->opinions.Add(h, best->pos, 4, best->time);
    return true;
}

// `brain` reports `h`'s actor at `pos`: the squad and every other member
// learn it (level 4); members searching (state 1) for that actor stop and
// wait 30-60 seconds.
// PON_FIXTURE rep: use=mem use=gp stub=0x0009C457:{0} poke=0x405002A8:{1|0} poke=0x40500280:0x40510000
// PON_FIXTURE rep: poke=0x405101B4:{0x40200000|0} poke=0x40100060:0x40200000 poke=0x406002A8:1 poke=0x40600280:0x40610000
// PON_FIXTURE rep: poke=0x406101B4:{0x40200000|5} poke=0x407002A8:1 poke=0x40700280:0x40710000 poke=0x407101B4:0x40200000
// PON_TEST: conv=thiscall args={0|0x40500000|0x40800000},0x40100000,float,float,float,{4|9} ret=bool seeds=128
// PON_TEST: use=rep execute=0x0004BDF5
PON_FUNC(0x0009E19E) bool SX3AISquad::Report(SX3AIBrain* brain, OvlHeader* h, Vec3 pos, s32 level) {
    if (brain == NULL)
        return false;
    opinions.owner = brain;
    opinions.Add(h, pos, level, 0);
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m != NULL && m != brain) {
            if (m->state == 1 && m->owner->target == h->actor) {
                m->SetState(0, -1);
                m->Wait(Random_Range_0004BDF5(0x1E, 0x3C));
            }
            members[i]->opinions.Add(h, pos, 4, 0);
        }
    }
    return true;
}

void __thiscall AIBrain_ClearFlags_00083406(SX3AIEntity* e, u32 mask);   // header helper (AIHeader.cpp's range)
PON_REF(0x00083406, &AIBrain_ClearFlags_00083406);

// PON_TEST: conv=thiscall args=int ret=void seeds=64 use=mem
PON_FUNC(0x0009E28C) void SX3AISquad::ClearFlags(u32 mask) {
    AIBrain_ClearFlags_00083406(this, mask);
    for (s32 i = 0; i < 20; i++) {
        if (members[i] != NULL)
            AIBrain_ClearFlags_00083406(members[i], mask);
    }
}

// Ends an attack: no target, the members' headers drop +0x2AC, and the
// squad's attack lock (0x2000, release 0x800) goes.
// PON_TEST: conv=thiscall ret=void seeds=64 use=mem stub=0x0009BDE0:{0|1} stub=0x0009BE69:{0}
// PON_TEST: poke=0x40500280:0x40510000 poke=0x405102AC:{0|5} poke=0x40800280:0x40810000 poke=0x408102AC:{5|0}
PON_FUNC(0x0009E388) void SX3AISquad::EndAttack() {
    target = 0;
    prevTarget = 0;
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m != NULL) {
            u8** p = &m->owner->m_2AC;
            if (*p != NULL)
                *p = NULL;
        }
    }
    if (HasLock(0x2000, 0x800, (SX3Task*)this))
        RemoveLock(0x2000, (SX3Task*)this, false, false);
}

// PON_TEST: conv=thiscall ret=ptr seeds=64 poke=0x4F000394:{0|0x40500000} stub=0x0009DFFD:{0}
PON_FUNC(0x0009E3E7) SX3AIBrain* SX3AISquad::Captain() {
    if (captain == NULL)
        ChooseCaptain();
    return captain;
}

// Stops what the squad does (an attack ends; moves 6-8 drop their locks and
// the members stop moving); the members go idle.
// PON_TEST: conv=thiscall ret=void seeds=96 use=mem use=gp poke=0x4F00033C:{0|5|6|8|9}
// PON_TEST: stub=0x0009E388:{0} stub=0x0009BE69:{0} poke=0x40500280:0x40510000 poke=0x40800280:0x40810000
PON_FUNC(0x0009E3FC) void SX3AISquad::Stop() {
    s32 st = state;
    if (st == 5)
        EndAttack();
    if (st >= 6 && st <= 8) {
        RemoveLock(0x400, (SX3Task*)this, false, false);
        RemoveLock(0x2000, (SX3Task*)this, false, false);
    }
    phase = 0;
    phaseTime = Ovl_LevelTime();
    state = 0;
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m != NULL) {
            m->flags &= 0xFFFE7FFF;
            members[i]->SetState(0, -1);
            members[i]->SetMode(0, -1);
            if (st >= 6 && st <= 8) {
                members[i]->owner->m_270 = 0;
                members[i]->StopMove(false, false, false);
            }
        }
    }
}

// Attacks `target` (0: the current one): the squad takes its attack lock,
// state 5, and the members state 4.
// PON_TEST: conv=thiscall args={0|7} ret=bool seeds=96 use=mem use=gp poke=0x4F00033C:{0|5} poke=0x4F0003A8:{0|3}
// PON_TEST: stub=0x0009E3FC:{0} stub=0x0009BDE0:{0|1} stub=0x0009BE69:{0} stub=0x0009BE11:{0}
PON_FUNC(0x0009E4B0) bool SX3AISquad::Attack(s32 t) {
    if (state == 5)
        Stop();
    if (HasLock(0x2000, 0x800, (SX3Task*)this))
        RemoveLock(0x2000, (SX3Task*)this, false, false);
    AddLock(0x2000, 0x800, (SX3Task*)this);
    if (t != 0) {
        prevTarget = target;
        target = t;
    }
    if (target == 0)
        return false;
    phase = 0;
    state = 5;
    phaseTime = Ovl_LevelTime();
    for (s32 i = 0; i < 20; i++) {
        if (members[i] != NULL) {
            members[i]->SetState(4, -1);
            members[i]->SetMode(0, -1);
        }
    }
    return true;
}

// SX2AI.cpp's range: the next cover node of a zone (AIHeader.h: AI_FindCover).
u32* AI_FindCover_000962E8(u32* from, u32 flags, s32 team, s32 zone, bool a5);
PON_REF(0x000962E8, &AI_FindCover_000962E8);
PON_REF(0x00086DED, &OvlHeader::WantsReload);

// The squad takes positions round its target: the captain goes to the
// target's 0x1000 node (barks 0x3F, fires two volleys, waits 30); the others
// to the next nodes (the first one preferring 0x2000 / 0x8000 nodes), each
// after a further 16-28 updates, holding there longer behind cover. False
// when the nodes run out.
// PON_FIXTURE take: use=mem use=gp poke=0x4F0003A8:0x40900000 execute=0x0004BDF5
// PON_FIXTURE take: stub=0x000962E8:{0x40A00000|0x40B00000|0|0x40C00000|0x40A00000|0x40B00000|0x40C00000}
// PON_FIXTURE take: poke=0x40A00000:{0x1000|0x2000|0x8000} poke=0x40A00038:{0|1} poke=0x40B00000:{0|0x8000|0x1000}
// PON_FIXTURE take: poke=0x40B00038:{1|0} poke=0x40C00000:{0x2000|0x80000|0} poke=0x40C00038:0
// PON_FIXTURE take: stub=0x0009E3E7:{0x40500000|0|0x40600000} poke=0x405002B0:{0|1} poke=0x406002B0:{1|0}
// PON_FIXTURE take: poke=0x407002B0:{0|1} poke=0x408002B0:{0|2} poke=0x40500280:0x40510000 poke=0x40600280:0x40610000
// PON_FIXTURE take: poke=0x40700280:0x40710000 poke=0x40800280:0x40810000
// PON_TEST: conv=thiscall ret=bool seeds=256 use=take
PON_FUNC(0x0009E569) bool SX3AISquad::TakePositions() {
    phase = 1;
    phaseTime = Ovl_LevelTime();
    u32* node0 = AI_FindCover_000962E8(NULL, 0x1000, -1, target, false);
    s32 k = -1;
    SX3AIBrain* cap = NULL;
    s32 delay = 0x10;
    if (node0 != NULL && (cap = Captain()) != NULL) {
        cap->owner->m_2AC = (u8*)node0;
        delay = Random_Range_0004BDF5(0x10, 0x1C) + 0x10;
        cap->SetMode(1, -1);
        OvlActor* a = cap->owner->actor;
        AI_Bark_0008309E(a, 0x3F, a, 0, 0);
        cap->EnqueueArg(0x31, 3, 0x14, 2);
        cap->EnqueueArg(0x31, 4, 0x14, 2);
        cap->EnqueueArg(0x1B, 0x1E, 0, 2);
        if (node0[0xE] != 0)
            cap->EnqueueAt(0x10, 0, *(Vec3*)(node0 + 1), node0[8], 2);
        else
            cap->EnqueueAt(4, 0, *(Vec3*)(node0 + 1), 0, 2);
        SkBrain_ExtendTime_000691DA(cap->owner, 0x5A);
    }
    AI_FindCover_000962E8(NULL, 0x7F000, -1, target, false);
    u32* node = NULL;
    u32* first = NULL;
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = members[i];
        if (m == NULL)
            continue;
        k++;
        if (cap == m || m->mode == 1)
            continue;
        if (k == 0) {
            u32* n = AI_FindCover_000962E8(node, 0x2000, -1, target, false);
            if (n == NULL) {
                n = AI_FindCover_000962E8(node, 0x8000, -1, target, false);
                if (n == NULL) {
                    node = AI_FindCover_000962E8(node, 0x7F000, -1, target, false);
                    goto place;
                }
            }
            first = n;
            node = n;
        } else {
            node = AI_FindCover_000962E8(node, 0x7F000, -1, target, false);
            if (node == first)
                node = AI_FindCover_000962E8(node, 0x7F000, -1, target, false);
            if (node == NULL)
                return false;
            if (((u8*)node)[1] & 0x10)
                node = AI_FindCover_000962E8(node, 0x7F000, -1, target, false);
            if (node == first)
                node = AI_FindCover_000962E8(node, 0x7F000, -1, target, false);
            delay += Random_Range_0004BDF5(0x10, 0x1C);
            m->EnqueueArg(0x1B, delay, 0, 2);
        }
    place: {
        u32 f = *node;
        if (!(f & 0x2000)) {
            s32 t = (s8)(f >> 8) < 0 ? delay + 0x14 : delay - 0xC;
            if (t >= 0x96)
                t = 0x96;
            SkBrain_ExtendTime_000691DA(m->owner, t);
        }
    }
        m->owner->m_2AC = (u8*)node;
        if (node[0xE] != 0)
            m->EnqueueAt(0x10, 0, *(Vec3*)(node + 1), node[8], 2);
        else
            m->EnqueueAt(4, 0, *(Vec3*)(node + 1), 0, 2);
        m->SetMode(1, -1);
    }
    return true;
}

// The squad's attack: the player inside the target volume is reported (level
// 9) and the attack stops; after 30 idle updates positions are taken; when
// all members are in place (mode 2, or after 900 updates) the squad moves on
// to the next linked trigger and attacks it.
// PON_FIXTURE upa: use=mem use=gp stub=0x00085862:{0|0x40C00000} poke=0x40C00060:0x40C10000 stub=0x000C2918:{0|1|0}
// PON_FIXTURE upa: poke=0x4F0003BC:{0|1|2|1} poke=0x4F0003C0:{0|90|-900} poke=0x407006B0:{100|10}
// PON_FIXTURE upa: poke=0x405002B0:{2|1} poke=0x406002B0:2 poke=0x407002B0:2 poke=0x408002B0:{2|0}
// PON_FIXTURE upa: stub=0x000A2980:{0|0x40D00000} stub=0x0009E3E7:{0x40500000} poke=0x40500280:0x40510000
// PON_FIXTURE upa: stub=0x0009E569:{0|1} stub=0x0009E3FC:{0} stub=0x0009E4B0:{0|1} stub=0x0009E19E:{0|1}
// PON_TEST: conv=thiscall ret=void seeds=256 use=upa
PON_FUNC(0x0009E86D) void SX3AISquad::UpdateAttack() {
    OvlHeader* ph = AI_PlayerHeader_00085862();
    if (ph != NULL && Volume_Contains_000C2918(&ph->actor->pos, (void*)target, 0.0f)) {
        Vec3 pos = ph->actor->pos;
        Report(Captain(), ph, pos, 9);
        Stop();
        return;
    }
    s32 g = phase;
    if (g == 0) {
        if (phaseTime + 0x1E >= Ovl_LevelTime())
            return;
    } else {
        if (g != 1)
            return;
        u8 ready = 1;
        for (s32 i = 0; i < 20; i++) {
            SX3AIBrain* m = members[i];
            if (m != NULL && m->mode != 2) {
                ready = 0;
                break;
            }
        }
        if (phaseTime + 0x384 < Ovl_LevelTime())
            ready = 1;
        if (!ready)
            return;
        phase = 2;
        s32 next = (s32)NavTrigger_Other((NavTrigger*)target, (NavTrigger*)prevTarget);
        s32 t = target;
        Stop();
        if (next == 0)
            return;
        target = t;
        AI_Bark_0008309E(Captain()->owner->actor, 0x42, NULL, 0, 0);
        for (s32 i = 0; i < 20; i++) {
            if (members[i] != NULL)
                members[i]->Wait(0x5A);
        }
        Attack(next);
    }
    if (!TakePositions())
        Stop();
}

s32 AI_TargetAt_000963B8(Vec3 pos);     // SX2AI.cpp's range: what is at a position (hypothesis)
PON_REF(0x000963B8, &AI_TargetAt_000963B8);

// Adds a brain (lock bits of its faction and the squad). While the squad is
// young (15 updates) a member near a target starts the attack; members of an
// attacking squad attack too (mode 2 once positioned).
// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=128 use=mem use=gp poke=0x4000009C:0x40100000
// PON_TEST: poke=0x4F00033C:{0|5|0} poke=0x4F0003A4:{90|100|80} poke=0x407006B0:100 poke=0x40000280:{0x40200000|0}
// PON_TEST: poke=0x40200060:{0x40300000|0} stub=0x000963B8:{0|0x40D00000} stub=0x0009E4B0:{0|1}
// PON_TEST: poke=0x4F0003BC:{0|1} poke=0x4F00039C:{0|3} poke=0x4F0003A0:{2|5} poke=0x4F000340:{0|0x40C00000}
// PON_TEST: poke=0x4F000344:0x40d00000 poke=0x4F000348:0x40d10000 poke=0x4F00034C:0x40d20000 poke=0x4F000350:0x40d30000 poke=0x4F000354:0x40d40000 poke=0x4F000358:0x40d50000
// PON_TEST: poke=0x4F00035C:0x40d60000 poke=0x4F000360:0x40d70000 poke=0x4F000364:0x40d80000 poke=0x4F000368:0x40d90000 poke=0x4F00036C:0x40da0000 poke=0x4F000370:0x40db0000
// PON_TEST: poke=0x4F000374:0x40dc0000 poke=0x4F000378:0x40dd0000 poke=0x4F00037C:0x40de0000 poke=0x4F000380:0x40df0000 poke=0x4F000384:0x40e00000 poke=0x4F000388:0x40e10000
// PON_TEST: poke=0x4F00038C:0x40e20000
PON_FUNC(0x0009E9E9) bool SX3AISquad::Add(SX3AIBrain* brain) {
    for (s32 i = 0; i < 20; i++) {
        if (members[i] == NULL) {
            members[i] = brain;
            SX3AIFactionController* g = brain->group;
            brain->squad = this;
            brain->blocks = g->blocks | g->lockBits | blocks | lockBits;
            if (++count > size)
                size = count;
            if (state != 5) {
                if (Ovl_LevelTime() < created + 0xF) {
                    OvlHeader* h = brain->owner;
                    if (h != NULL && h->actor != NULL) {
                        s32 t = AI_TargetAt_000963B8(h->actor->pos);
                        if (t != 0) {
                            prevTarget = 0;
                            Attack(t);
                        }
                    }
                }
                if (state != 5)
                    return true;
            }
            brain->SetState(4, -1);
            brain->SetMode(0, -1);
            if (phase != 0)
                brain->SetMode(2, -1);
            return true;
        }
    }
    return false;
}

// Takes over the other squad's members (false when they would be more than 20).
// PON_TEST: conv=thiscall args=0x40000000 ret=bool seeds=64 use=mem poke=0x4000029C:{3|19} poke=0x4F00039C:{2|3}
// PON_TEST: poke=0x40000240:{0x40500000|0} poke=0x40000244:{0|0x40600000} poke=0x40000248:{0x40700000|0}
// PON_TEST: stub=0x0009DF3A:{1|1|0} stub=0x0009E9E9:{1}
PON_FUNC(0x0009EAF5) bool SX3AISquad::Merge(SX3AISquad* other) {
    if (other->count + count > 20)
        return false;
    for (s32 i = 0; i < 20; i++) {
        SX3AIBrain* m = other->members[i];
        if (m != NULL) {
            u8 more = other->RemoveBrain(m);
            Add(m);
            if (!more)
                break;
        }
    }
    return true;
}

// Orders: 2 a volley (the captain calls, each member waits 10, reloads or
// pauses, then fires for b (90-240) updates); 3 an assault on `pos` (the
// captain calls twice, members alternate covering and advancing); 6 and 7
// all chase the player; anything else stops the squad (false).
// PON_FIXTURE ord: use=mem use=gp stub=0x0009E3E7:{0x40500000} execute=0x0004BDF5,0x0009E04C stub=0x00086DED:{0|1}
// PON_FIXTURE ord: poke=0x40500280:0x40510000 poke=0x40600280:0x40610000 poke=0x40700280:0x40710000
// PON_FIXTURE ord: poke=0x40800280:0x40810000 poke=0x40500008:{0|0x20} poke=0x40600008:{0x20|0}
// PON_FIXTURE ord: poke=0x40700008:{0|0x20} poke=0x40800008:{0x20|0} poke=0x002EEC54:0x40700000
// PON_FIXTURE ord: poke=0x40700144:0x40E00000 stub=0x0009BE11:{0} stub=0x0009E3FC:{0}
// PON_FIXTURE ord: stub=0x00099AEB:{0|1} stub=0x00087D92:{0}
// PON_TEST: conv=thiscall args={2|3|6|7|5|1|8|-1},float,float,float,int,{0|50} ret=bool seeds=256 use=ord
// PON_TEST: poke=0x4F000348:0x40A00000 poke=0x4F000350:0x40A10000 poke=0x4F000358:0x40A20000 poke=0x4F000360:0x40A30000
PON_FUNC(0x0009EB59) bool SX3AISquad::Order(s32 kind, Vec3 pos, s32 a, s32 b) {
    u32 n = 0;
    state = kind;
    phaseTime = Ovl_LevelTime();
    for (s32 i = 0; i < 20; i++) {
        if (members[i] != NULL) {
            members[i]->SetState(4, -1);
            members[i]->SetMode(0, -1);
        }
    }
    if (kind == 2) {
        Captain()->EnqueueArg(0x16, 0x3F, 1, 2);
        for (SX3AIBrain* m = NextMember(NULL); m != NULL; m = NextMember(m)) {
            m->SetFlags_000629AD(0x8000);
            s32 d = b;
            if (d == 0)
                d = Random_Range_0004BDF5(0x5A, 0xF0);
            m->EnqueueArg(0x1A, Ovl_LevelTime() + 10, 1, 2);
            if (m->owner->WantsReload(0x1E, 0))
                m->EnqueueArg(0x17, 0, 1, 2);
            else
                m->EnqueueArg(0x1B, Random_Range_0004BDF5(5, 0x26), 1, 2);
            m->EnqueueArg(3, d, 1, 2);
        }
        return true;
    }
    if (kind == 3) {
        SX3AIBrain* c = Captain();
        c->EnqueueArg(0x16, 0x3F, 1, 2);
        Scheduler_AddEvent((SchedActor*)c->owner->actor, 0x16, Random_Range_0004BDF5(5, 0x28), 0x3F, 1, NULL, 2);
        c->EnqueueArg(0x16, 0x3D, 1, 2);
        for (SX3AIBrain* m = NextMember(NULL); m != NULL; m = NextMember(m)) {
            m->SetFlags_000629AD(0x8000);
            if (!(n & 1)) {
                m->EnqueueArg(0x1B, Random_Range_0004BDF5(0xC, 0x1A), 1, 2);
                m->EnqueueAt(0xE, a, pos, 1, 2);
            } else {
                s32 lo, hi;
                if ((s32)n % 3 == 2) {
                    if (m->flags & 0x20) {
                        m->EnqueueArg(0x17, 0, 1, 2);
                        m->EnqueueArg(0x1B, Random_Range_0004BDF5(5, 0x28), 1, 2);
                        hi = 0x6E;
                    } else {
                        m->EnqueueAt(0xE, a, pos, 1, 2);
                        hi = 0x64;
                    }
                    lo = 0x37;
                } else if (m->flags & 0x20) {
                    lo = 0x64;
                    hi = 0xA0;
                } else {
                    m->EnqueueAt(0xD, a, pos, 1, 2);
                    lo = 0x50;
                    hi = 0x78;
                }
                m->EnqueueArg(0x2F, Random_Range_0004BDF5(lo, hi), 1, 2);
            }
            n++;
        }
        return true;
    }
    if ((u32)kind == 5 || (u32)kind <= 5 || (u32)kind > 7) {
        Stop();
        return false;
    }
    OvlActor* p = (OvlActor*)g_gamePointers->playerActor;
    AddLock(0x400, 0x200, (SX3Task*)this);
    AddLock(0x2000, 0, (SX3Task*)this);
    for (SX3AIBrain* m = NextMember(NULL); m != NULL; m = NextMember(m)) {
        m->owner->m_270 = 2;
        m->owner->SetTarget(p, true);
        m->MoveTo(p->pos, 9, p);
    }
    return true;
}

// Order 6 after stopping (other kinds: false).
// PON_TEST: conv=thiscall args={5|6|1},float,float,float,int,int ret=bool seeds=64 stub=0x0009E3FC:{0} stub=0x0009EB59:{0|1}
PON_FUNC(0x0009F399) bool SX3AISquad::OrderChase(s32 kind, Vec3 pos, s32 a, s32 b) {
    if (kind == 5)
        return false;
    if (kind != 6)
        return false;
    Stop();
    return Order(6, pos, a, b);
}

// Every 64th update an idle squad of at least three, 60 updates after its
// last order, considers an assault (order 3) on the player (when its first
// member does not hate the player and it knows where he is) or on its first
// member's target. Original bug: the share of members ready to fire is
// compared with 49.0 (not 0.49), so `ok` is always cleared and no assault is
// ever ordered.
// dead: 0x0009F1AB-0x0009F216 and 0x0009F222-0x0009F24C need `ok` set after
// `if (49.0f > ready / count) ok = 0`: count is at least 3 (tested at entry,
// nothing in between writes it) and ready counts members (at most 20), so the
// ratio is below 6.7 and `ok` is always 0 there.
// PON_FIXTURE asl: use=mem use=gp poke=0x4F00033C:{0|0|0|3} poke=0x002FBF60:{0|0|0|1} poke=0x4F0003C0:{0|90}
// PON_FIXTURE asl: poke=0x407006B0:100 poke=0x4F00039C:{3|5|2} poke=0x40700144:{0x40C00000|0}
// PON_FIXTURE asl: poke=0x40C0016C:0x40C10000 poke=0x40C1005C:0x40C20000 stub=0x0009DFDC:{0x40500000}
// PON_FIXTURE asl: stub=0x0009C2D5:{0|1} stub=0x0009C34F:{1|0} poke=0x40500280:0x40510000 poke=0x405101B4:{0x40C00000|0}
// PON_FIXTURE asl: poke=0x40500008:{0x10|0} stub=0x00083751:{0|0|0|1} stub=0x00083595:{1|1|0}
// PON_FIXTURE asl: poke=0x40500084:{0|0|0x100|0x2000} poke=0x4050008C:0 poke=0x40500332:{0|0|1} poke=0x40500490:0
// PON_FIXTURE asl: poke=0x40500494:{0|0|1} poke=0x40600084:{0|0x4000|0x8000000|0} poke=0x4060008C:0 poke=0x40600332:0
// PON_FIXTURE asl: poke=0x40700084:{0|0x800} poke=0x4070008C:0 poke=0x40700332:{0|1} poke=0x40800084:0 poke=0x4080008C:0
// PON_FIXTURE asl: poke=0x40800332:0 poke=0x40600490:0 poke=0x40600494:0 poke=0x40700490:0 poke=0x40700494:0
// PON_FIXTURE asl: poke=0x40800490:0 poke=0x40800494:0
// PON_FIXTURE asl: poke=0x40600490:0 poke=0x40600494:0 poke=0x40700490:0 poke=0x40700494:0 poke=0x40800490:0
// PON_FIXTURE asl: poke=0x40800494:0 poke=0x40600280:0x40610000 poke=0x40700280:0x40710000 poke=0x40800280:0x40810000
// PON_FIXTURE asl: stub=0x00017DC0:f{100|1e6|50000}
// PON_TEST: conv=thiscall ret=int seeds=256 use=asl dead=0x0009F1AB-0x0009F216 dead=0x0009F222-0x0009F24C
PON_FUNC(0x0009EED1) s32 SX3AISquad::ConsiderAssault() {
    s32 now = Ovl_LevelTime();
    if (state != 0)
        return 0;
    if (g_aiOverlord.m_B8 != 0)
        return 0;
    if (now < phaseTime + 0x3C)
        return 0;
    if (count < 3)
        return 0;
    OvlActor* t = (OvlActor*)g_gamePointers->playerActor;
    Vec3 sum;
    sum.x = 0.0f;
    sum.y = 0.0f;
    sum.z = 0.0f;
    s32 recent = 0;
    u8 ok = 1;
    f32 nearest = 2.73e37f;
    if (t != NULL) {
        if (FirstMember()->Hates(t->header->brain))
            t = NULL;
        if (t != NULL) {
            if (!((SX3AIBrain*)this)->Knows(t->header, -1, 10000))
                t = NULL;
            if (t != NULL)
                goto have;
        }
    }
    t = FirstMember()->owner->target;
    if (t == NULL)
        return 0;
have:
    if (!(FirstMember()->flags & 0x10))
        return 0;
    {
        s32 armed = 0;
        s32 ready = 0;
        for (s32 i = 0; i < 20; i++) {
            SX3AIBrain* m = members[i];
            if (m == NULL)
                continue;
            u32 lb = m->lockBits;
            u32 bl = m->blocks;
            if ((((u8)(lb >> 8) | (u8)(bl >> 8)) & 1) || (((u8)(lb >> 13) | (u8)(bl >> 13)) & 1) ||
                (((u8*)&m->options)[2] & 1) || (((u8)(lb >> 14) | (u8)(bl >> 14)) & 1)) {
                ok = 0;
                break;
            }
            if (m->owner->IsRecent(0x14)) {
                recent = 1;
                ok = 0;
                break;
            }
            if (m->queueTail != m->queueHead) {
                ok = 0;
                break;
            }
            if (m->owner->WeaponCheck() && !(((u8*)&m->options)[2] & 1) &&
                !(((u8)(m->blocks >> 14) | (u8)(m->lockBits >> 14)) & 1))
                armed++;
            if (m->owner->WeaponCheck() && !(((u8)(m->lockBits >> 27) | (u8)(m->blocks >> 27)) & 1) &&
                !(((u8)(m->lockBits >> 11) | (u8)(m->blocks >> 11)) & 1))
                ready++;
            Vec3 mp = members[i]->owner->actor->pos;
            x87 d = Vec3_DistanceSq_00017DC0(&mp, &t->pos);
            f32 df = (f32)d;
            if ((x87)nearest > d)
                nearest = df;
            sum.x = mp.x + sum.x;
            sum.y = mp.y + sum.y;
            sum.z = mp.z + sum.z;
        }
        if (armed < 3)
            ok = 0;
        f32 n = (f32)count;
        if (49.0f > (f32)ready / n)
            ok = 0;
        if (recent == 0) {
            if (!ok)
                return 0;
            f32 inv = 1.0f / n;
            sum.x = inv * sum.x;
            sum.y = sum.y * inv;
            sum.z = sum.z * inv;
            if ((x87)640000.0f > Vec3_DistanceSq_00017DC0(&sum, &t->pos))
                ok = 0;
            if (90000.0f > nearest)
                ok = 0;
        }
    }
    if (!ok)
        return 0;
    return Order(3, t->pos, 0, 0) ? 3 : 0;
}

// The squad's update: chasing squads (6-8) hold their lock and stop when a
// member is hurt or within 400 of its target; attacking squads run their
// attack; volleys end after 110 updates; every 64th update an assault is
// considered. False without members.
// PON_FIXTURE sup: use=mem use=gp stub=0x0009DFDC:{0x40500000|0x40500000|0} poke=0x4F000334:{0|0x40500000}
// PON_FIXTURE sup: poke=0x4F00033C:{6|5|3|8|0} poke=0x4F0003C0:{0|-200} poke=0x407006B0:100 poke=0x40700004:{3|67|4}
// PON_FIXTURE sup: stub=0x0009BDE0:{0|1|0} stub=0x0009BE11:{0} stub=0x00083751:{0|0|1}
// PON_FIXTURE sup: poke=0x40500280:0x40510000 poke=0x405101B4:{0|0x40C00000} poke=0x40510060:0x40C10000
// PON_FIXTURE sup: poke=0x40600280:0x40610000 poke=0x406101B4:{0x40C00000|0} poke=0x40610060:0x40C10000
// PON_FIXTURE sup: poke=0x40700280:0x40710000 poke=0x40800280:0x40810000 stub=0x00017DC0:f{100|1e6|160000}
// PON_FIXTURE sup: stub=0x0009E3FC:{0} stub=0x0009E86D:{0} stub=0x0009EED1:{0|3}
// PON_TEST: conv=thiscall ret=bool seeds=256 use=sup poke=0x4F000194:{0|1}
PON_FUNC(0x0009F254) bool SX3AISquad::Update() {
    if (FirstMember() == NULL)
        return false;
    s32 now = Ovl_LevelTime();
    if (opinions.owner == NULL)
        opinions.owner = FirstMember();
    if (state >= 6 && state <= 8) {
        if (!HasLock(0x400, 0x200, (SX3Task*)this) && !HasLock(0x400, 0, (SX3Task*)this))
            AddLock(0x400, 0, (SX3Task*)this);
        for (s32 i = 0; i < 20; i++) {
            SX3AIBrain* m = members[i];
            if (m == NULL)
                continue;
            if (m->owner->IsRecent(0x14)) {
                Stop();
                return true;
            }
            OvlHeader* h = m->owner;
            if (h->target != NULL && 160000.0f > Vec3_DistanceSq_00017DC0(&h->target->pos, &h->actor->pos)) {
                Stop();
                return true;
            }
        }
    }
    if (state == 5)
        UpdateAttack();
    else if (state == 3 && now > phaseTime + 0x6E)
        Stop();
    if ((((Ovl_Clock() - 3) ^ id) & 0x3F) == 0)
        ConsiderAssault();
    return true;
}

// ==== SX3AIOverlord (3/3): the update =================================================================

extern SX3AIDifficulty g_aiDifficulty;           // 0x002D09B8 (defined below)

// Locks the scripts ask for (taken by the next update, owner the overlord).
PON_DATA(0x002FBE98) u32 g_aiLockToAdd = 0;
PON_DATA(0x002FBE9C) u32 g_aiLockToRemove = 0;
// The debug settings +0xB4 / +0xB8 last seen (the "freeze all" / "no attack" locks follow them).
PON_DATA(0x002FBEA0) s32 g_aiDebugB4 = 0;
PON_DATA(0x002FBEA4) s32 g_aiDebugB8 = 0;
// The owner of those debug locks: the address of the debug settings pointer.
PON_DATA(0x002D0998) SX3Task* g_aiDebugLockOwner = (SX3Task*)&g_debugSettings;
// Set while the debug "freeze" lock is on (SX2AI.cpp's .bss).
extern u8 g_aiFrozen_002FBE38;
PON_REF(0x002FBE38, &g_aiFrozen_002FBE38);
extern s32 g_difficultyLevel_002EF598;           // the game's difficulty level (hypothesis)
PON_REF(0x002EF598, &g_difficultyLevel_002EF598);
extern u8 g_navRebuild_003007D4;                 // SX3NavMesh.cpp's statics: rebuild the path tables,
PON_REF(0x003007D4, &g_navRebuild_003007D4);
extern s32 g_navBlock_003007D0;                  // block / unblock these variation bits
PON_REF(0x003007D0, &g_navBlock_003007D0);
extern s32 g_navUnblock_003007CC;
PON_REF(0x003007CC, &g_navUnblock_003007CC);
void AI_UpdateHeader_0009006B(OvlHeader* h);     // SX2AI.cpp: the player's header
PON_REF(0x0009006B, &AI_UpdateHeader_0009006B);
x87 Cs_Stat_00021E6B(OvlHeader* h, s32 index);   // CharacterScripts.cpp's range: a stat of the actor
PON_REF(0x00021E6B, &Cs_Stat_00021E6B);
s32 AI_LevelStart_00096297();                    // SX2AI.cpp's range (hypothesis)
PON_REF(0x00096297, &AI_LevelStart_00096297);
void Scheduler_Update();                         // SX3Scheduler.cpp
PON_REF(0x00088911, &OvlHeader::AngleTo);

// One AI update: difficulty level, script locks, debug locks, nav mesh
// rebuilds and debug drawing, the player's header, line-of-sight statistics,
// opinions decaying (a tenth of the brains each update), the squads, brains
// noticing watched grenades (event 0x30 after a reaction delay), the
// scheduler, and the first-update report.
// PON_FIXTURE ou: use=gp poke=0x002EF594:0x40300000 poke=0x403000B4:{0|1|0} poke=0x403000B8:{0|0|1}
// PON_FIXTURE ou: poke=0x002FBEA0:{0|1} poke=0x002FBEA4:{1|0} poke=0x002FBE98:{0|0x40} poke=0x002FBE9C:{0x80|0}
// PON_FIXTURE ou: poke=0x002EF598:{1|2} poke=0x003007D4:{0|0|1} poke=0x003007D0:{0|4} poke=0x003007CC:{8|0}
// PON_FIXTURE ou: poke=0x00300830:{0|0x40400000} poke=0x003008EC:{0x40400000|0} poke=0x00303AF0:{0|1|2}
// PON_FIXTURE ou: poke=0x00300834:{0x40400000|0} poke=0x40300220:{0|1} poke=0x403001FC:{1|0} poke=0x40300200:{0|1}
// PON_FIXTURE ou: poke=0x40300204:{1|0} poke=0x40300218:{0|1} poke=0x40300224:{1|0} poke=0x407006B0:{8|13|-3|64}
// PON_FIXTURE ou: poke=0x40700144:{0x40500000|0} poke=0x4050016C:0x40510000 poke=0x4051005C:0x40520000
// PON_FIXTURE ou: poke=0x40520244:{0|0x40400000} poke=0x4F0001EC:{0|1} poke=0x4F0001BC:int
// PON_FIXTURE ou: poke=0x4F001444:{0x40600000|0} poke=0x4F00144C:{0x40600000|0} poke=0x4F001460:{0|0x40600000}
// PON_FIXTURE ou: poke=0x4F001314:{0|0x40800000} poke=0x4F001340:{0x40800000|0}
// PON_FIXTURE ou: poke=0x4070013C:{0|5} poke=0x4F001614:{0|1}
// PON_FIXTURE ou: stub=0x0009D177:{0x40900000|0x40A00000|0|0x40900000|0} poke=0x4F000198:{0x40B00000|0}
// PON_FIXTURE ou: poke=0x4F00019C:0 poke=0x4F0001A0:0 poke=0x4F0001A4:0 poke=0x4F0001A8:0 poke=0x4F0001AC:{0|0x40B00000}
// PON_FIXTURE ou: poke=0x40B00144:0x40B10000 poke=0x40B10028:{0|0xB1|0} poke=0x40B00094:{3|40|8|10|9}
// PON_FIXTURE ou: poke=0x40B003F8:{0x40C00000|0} poke=0x40C0016C:0x40C10000
// PON_FIXTURE ou: poke=0x40900008:{0|0x200000|0x10} poke=0x40900094:{0|1} poke=0x40A00008:{0x10|0}
// PON_FIXTURE ou: poke=0x40A00094:{0|4} poke=0x40900280:0x40910000 poke=0x40A00280:0x40A10000
// PON_FIXTURE ou: poke=0x409100C8:0x42C80000 poke=0x40A100C8:0x42C80000 poke=0x409002E0:0x3F000000
// PON_FIXTURE ou: stub=0x000A51E5:{0|0|1} stub=0x00097BA6:{0|0|1} stub=0x00088911:f{10|-150|90|0}
// PON_FIXTURE ou: stub=0x0009C34F:{0|1|0} stub=0x00085879:{0|1} stub=0x00021E6B:f{0.5|2|0}
// PON_TEST: conv=thiscall ret=void seeds=512 use=ou execute=0x0004BDF5
PON_FUNC(0x0009D593) void SX3AIOverlord::Update() {
    now = Ovl_LevelTime();
    if (g_aiDifficulty.level != g_difficultyLevel_002EF598)
        g_aiDifficulty.level = g_difficultyLevel_002EF598;
    if (g_aiLockToAdd != 0) {
        AddLock(g_aiLockToAdd, 0, (SX3Task*)this);
        g_aiLockToAdd = 0;
    }
    if (g_aiLockToRemove != 0) {
        RemoveLock(g_aiLockToRemove, (SX3Task*)this, false, false);
        g_aiLockToRemove = 0;
    }
    s32 v = Ovl_Debug(0xB4);
    if (v != g_aiDebugB4) {
        g_aiDebugB4 = v;
        if (v == 0) {
            RemoveLock(0xFFFFFFFF, g_aiDebugLockOwner, false, false);
            g_aiFrozen_002FBE38 = 0;
        } else {
            AddLock(0xFFFFFFFF, 0, g_aiDebugLockOwner);
            g_aiFrozen_002FBE38 = 1;
        }
    }
    v = Ovl_Debug(0xB8);
    if (v != g_aiDebugB8) {
        g_aiDebugB8 = v;
        if (v == 0)
            RemoveLock(1, g_aiDebugLockOwner, false, false);
        else
            AddLock(1, 0, g_aiDebugLockOwner);
    }
    if (g_navRebuild_003007D4) {
        for (SX3NavMesh** p = g_navMeshes.meshes; p < g_navMeshes.meshes + 0x30; p++) {
            if (*p != NULL) {
                (*p)->FreeTables();
                (*p)->numTables = 0;
                (*p)->CreatePaths();
            }
        }
        g_navMeshes.ConnectPortals();
        g_navRebuild_003007D4 = 0;
    }
    if (g_navBlock_003007D0 != 0) {
        g_navMeshes.BlockMesh(0, g_navBlock_003007D0);
        g_navBlock_003007D0 = 0;
    }
    if (g_navUnblock_003007CC != 0) {
        g_navMeshes.UnblockMesh(0, g_navUnblock_003007CC);
        g_navUnblock_003007CC = 0;
    }
    if (Ovl_Debug(0x220) != 0 && Ovl_LevelTime() % 8 == 0) {
        for (s32 i = 0; i < g_navMeshes.numMeshes; i++) {
            if (g_navMeshes.meshes[i] != NULL)
                g_navMeshes.meshes[i]->DrawVariations(8);
        }
    }
    if (Ovl_Debug(0x1FC) != 0 && g_gamePointers != NULL) {
        OvlActor* pl = (OvlActor*)g_gamePointers->playerActor;
        if (pl != NULL && pl->header->brain->navMesh != NULL)
            pl->header->brain->navMesh->DrawEdges(1);
    }
    if (Ovl_Debug(0x200) != 0 && Ovl_LevelTime() % 8 == 0) {
        for (s32 i = 0; i < g_navMeshes.numMeshes; i++) {
            if (g_navMeshes.meshes[i] != NULL)
                g_navMeshes.meshes[i]->DrawFlipped(4, true);
        }
    }
    if (Ovl_Debug(0x204) != 0 && g_gamePointers != NULL) {
        OvlActor* pl = (OvlActor*)g_gamePointers->playerActor;
        if (pl != NULL && pl->header->brain->navMesh != NULL)
            pl->header->brain->navMesh->DrawOpenEdges(0);
    }
    if (Ovl_Debug(0x218) != 0)
        g_navMeshes.DrawPortals(1);
    if (Ovl_Debug(0x224) != 0)
        g_navMeshes.DrawLinks(1, Ovl_Debug(0x218) != 0);
    if (g_gamePointers != NULL && g_gamePointers->playerActor != NULL)
        AI_UpdateHeader_0009006B(((OvlActor*)g_gamePointers->playerActor)->header);
    if (resetStats) {
        memset((u8*)this + 0xC0, 0, 0x20);
        losTests = 0;
        losTestsSum = 0;
        losTestsAvg = 0.0f;
        updates = 0.0f;
        resetStats = 0;
    }
    losTestsSum += losTests;
    updates = updates + 1.0f;
    losTestsAvg = (f32)losTestsSum / updates;
    s32 r = now % 10;
    losTests = 0;
    if (r < 64) {
        SX3AIBrain** b = &brains[0] + r;
        OVL_OPAQUE(b);
        for (u32 n = (u32)(0x3F - r) / 10 + 1; n != 0; n--, b += 10) {
            if (*b != NULL)
                (*b)->opinions.Decay();
        }
    }
    for (s32 i = 0; i < 12; i++) {
        if (squads[i] != NULL)
            squads[i]->Update();
    }
    for (s32 w = 0; w < 6; w++) {
        OvlActor* g = watchers[w];
        if (g == NULL || g->type->m_28 == 0xB1)
            continue;
        for (SX3AIBrain* b = NextBrain(NULL); b != NULL; b = NextBrain(b)) {
            if (b->flags & 0x200000)
                continue;
            if ((Ovl_Clock() ^ b->id) & 3)
                continue;
            if (Scheduler_HasEvent(0x30, (SchedActor*)b->owner->actor))
                continue;
            if (b->HasQueued(0x30))
                continue;
            f32 ang = (f32)b->owner->AngleTo(watchers[w]->pos);
            f32 fov = b->owner->fov;
            if (b->flags & 0x10)
                fov = fov + 17.0f;
            OvlActor* thrower = watchers[w]->thrower;
            u8 aware = 0;
            if (watchers[w]->m_94 < 30 && thrower != NULL && b->Knows(thrower->header, 10, 0x20))
                aware = 1;
            else if (fabs((double)ang) > (double)fov)
                continue;
            if (thrower != NULL && b->Knows(thrower->header, 9, 0x3C))
                aware = 1;
            if (!aware && Actor_LOSBlocked_00085879(b->owner->actor, watchers[w], true))
                continue;
            f32 rf = (f32)(x87)Random_Range_0004BDF5(0x1E, 0x2A);
            OvlHeader* h = b->owner;
            f32 delay = (f32)(((x87)1.05f - Cs_Stat_00021E6B(h, 0xD) * (x87)b->m_2E0) * (x87)rf);
            s32 age = g->m_94;
            if (age < 10)
                delay = (f32)(10 - age) + delay;
            Scheduler_AddEvent((SchedActor*)h->actor, 0x30, (s32)delay, g->m_14C, 0, &g->pos, 0);
        }
    }
    Scheduler_Update();
    if (*(void**)((u8*)g_gamePointers + 0x13C) != NULL) {
        if (!m_1514) {
            RimTrace("AIOverlord has begun running\n");
            m_B4 = AI_LevelStart_00096297();
        }
        m_1514 = 1;
    }
}

// ==== difficulty table ===============================================================================

PON_DATA(0x002D09B8) SX3AIDifficulty g_aiDifficulty = {{}, 1, 0, 0, {}};
void LoadDifficultySettings_0003FCBF();          // SX2Game.cpp: loads the file into 0x002F3A10
PON_REF(0x0003FCBF, &LoadDifficultySettings_0003FCBF);
extern f32* g_difficultyData_002F3A10;
PON_REF(0x002F3A10, &g_difficultyData_002F3A10);
void SXAlloc_Free_000468FE(void* p, int a2);
PON_REF(0x000468FE, &SXAlloc_Free_000468FE);

// PON_TEST: conv=thiscall ret=bool seeds=64 stub=0x0003FCBF:{0} poke=0x002F3A10:{0|0x40500000}
PON_FUNC(0x0009F3EA) bool SX3AIDifficulty::Load() {
    LoadDifficultySettings_0003FCBF();
    bool ok;
    if (g_difficultyData_002F3A10 == NULL) {
        f32* v = &values[0][0];
        for (s32 i = 0; i < 0xEA; i++)
            v[i] = 1.0f;
        ok = false;
    } else {
        for (s32 i = 0; i < 26; i++) {
            f32* r = g_difficultyData_002F3A10 + i * 9;
            values[0][i] = r[0] * 0.01f;
            values[1][i] = r[1] * 0.01f;
            values[2][i] = r[2] * 0.01f;
            values[3][i] = r[3] * 0.01f;
            values[4][i] = r[4] * 0.01f;
            values[5][i] = r[5] * 0.01f;
            values[6][i] = r[6] * 0.01f;
            values[7][i] = r[7] * 0.01f;
            values[8][i] = r[8] * 0.01f;
        }
        SXAlloc_Free_000468FE(g_difficultyData_002F3A10, 0);
        ok = true;
    }
    loaded = 1;
    dirty = 0;
    return ok;
}

// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x4F0004AC:{0|1|0x101} stub=0x0009F3EA:{0|1}
PON_FUNC(0x0009F4EB) void SX3AIDifficulty::Reload() {
    if (dirty) {
        loaded = 0;
        Load();
    }
}

// PON_TEST: ret=void seeds=64 poke=0x002D0D64:{0|1|0x100|0x101} stub=0x0009F4EB:{0}
PON_FUNC(0x0009F501) void AI_UpdateDifficulty_0009F501() {
    if (!g_aiDifficulty.loaded || g_aiDifficulty.dirty)
        g_aiDifficulty.Reload();
}

// PON_TEST: ret=void stub=0x000A5002:{0}
PON_FUNC(0x0009F519) void AI_ResetNavMeshes_0009F519() {
    g_navMeshes.Reset();
}
