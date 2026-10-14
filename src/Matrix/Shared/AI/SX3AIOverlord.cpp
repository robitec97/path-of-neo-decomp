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
