// SX3Scheduler.cpp - Z:\M3\Code\Matrix\Shared\AI\SX3Scheduler.cpp (__FILE__ of
// the "AI_ScheduledEvent" allocation, 0x000A5406). Functions
// 0x000A507E-0x000A5500. Types in SX3Scheduler.h.
//
// Bounds: its .rdata (path 0x00288914, "tasklist", "AI_ScheduledEvent") follows
// SX3NavMesh.cpp's last string; its dynamic initializers (task list
// 0x00303BA8, scheduler 0x00303C50) follow the nav manager's. The code from
// 0x000A5501 has no AI data and is the next (rendering) file.
#include "SX3Scheduler.h"

#include <pon/crt.h>

#define SX3SCHEDULER_FILE "Z:\\M3\\Code\\Matrix\\Shared\\AI\\SX3Scheduler.cpp"

void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);

// The empty debug hook that names an allocation (0x00023ECD).
void Sched_DebugName_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &Sched_DebugName_00023ECD);

// SU_LinkList instances shared by identical-code folding (other files).
SchedNode* __thiscall SchedList_NewNode_0016563B(SchedList* list, SchedNode* prev, SchedNode* next, const char* name);
SchedNode* __thiscall SchedList_AddTailValue_000A90BE(SchedList* list, ScheduledEvent* value, const char* name);
void __thiscall SchedList_DeleteNode_0014AA73(SchedList* list, SchedNode* node);
void __thiscall SchedList_Clear_0014A9F7(SchedList* list);
void __thiscall SchedList_Remove_0012BEE9(SchedList* list, SchedNode* node);
PON_REF(0x0016563B, &SchedList_NewNode_0016563B);
PON_REF(0x000A90BE, &SchedList_AddTailValue_000A90BE);
PON_REF(0x0014AA73, &SchedList_DeleteNode_0014AA73);
PON_REF(0x0014A9F7, &SchedList_Clear_0014A9F7);
PON_REF(0x0012BEE9, &SchedList_Remove_0012BEE9);

// The actor, its "aiheader" and brain as the scheduler sees them.
struct SchedBrain {
    void Event_0009A0E7(u32 kind, s32 a2, Vec3* pos, s32 a4, s32 a5);   // SX2AI.cpp
};
PON_REF(0x0009A0E7, &SchedBrain::Event_0009A0E7);
struct SchedHeader {
    u8 m_00[0x5C];
    SchedBrain* brain;          // 0x5C
};
struct SchedActor {
    u8 m_000[0x16C];
    SchedHeader* header;        // 0x16C
};

// ---- events ----------------------------------------------------------------------------------
// Passes the event to the actor's brain (if it has one).
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x4F000118:{0|0x40100000} poke=0x4010016C:{0|0x40200000}
// PON_TEST: poke=0x4020005C:{0|0x40300000|0x40300000} poke=0x4F000100:{0x12345678|0x000000FF}
PON_FUNC(0x000A507E) void ScheduledEvent::Fire() {
    if (actor == NULL || actor->header == NULL || actor->header->brain == NULL)
        return;
    actor->header->brain->Event_0009A0E7(kind, m_04, &pos, m_08, 0);
}

// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|0x00011000}
PON_FUNC(0x000A50AE) s32 SX3Task::Run(s32 arg) {
    if (fn != NULL)
        return fn(arg);
    return 0;
}

// ---- the task list ---------------------------------------------------------------------------
// PON_FIXTURE tasks: poke=0x4F000104:{0|0x40100000} poke=0x4F000108:{0x40200000|0} poke=0x4F00019C:{0|0x40300000}
// PON_FIXTURE tasks: poke=0x40100000:{1|5} poke=0x40200000:{5|7} poke=0x40300000:{9|5}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A50C3) SX3TaskList::SX3TaskList() {
    memset((void*)this, 0, sizeof(SX3TaskList));
    m_00 = 100;
}

// PON_TEST: conv=thiscall args={0|0x40100000|0x40200000|0x40300000} ret=bool use=tasks
PON_FUNC(0x000A50E0) bool SX3TaskList::Contains(SX3Task* task) {
    for (s32 i = 0; i < 40; i++)
        if (tasks[i] == task)
            return true;
    return false;
}

// PON_TEST: conv=thiscall args={1|5|7|9|0} ret=ptr use=tasks
PON_FUNC(0x000A50FF) SX3Task* SX3TaskList::Find(s32 id) {
    for (s32 i = 0; i < 40; i++)
        if (tasks[i] != NULL && tasks[i]->id == id)
            return tasks[i];
    return NULL;
}

// PON_TEST: conv=thiscall args={1|5|7|9|0} ret=void use=tasks
PON_FUNC(0x000A5128) void SX3TaskList::RemoveId(s32 id) {
    for (s32 i = 0; i < 40; i++) {
        if (tasks[i] != NULL && tasks[i]->id == id) {
            operator delete(tasks[i]);
            tasks[i] = NULL;
            return;
        }
    }
}

// PON_TEST: conv=thiscall args={0|0x40100000|0x40200000|0x40300000} ret=void use=tasks stub=0x000A50E0:{1|1|0}
PON_FUNC(0x000A515A) void SX3TaskList::Remove(SX3Task* task) {
    if (!Contains(task))
        return;
    for (s32 i = 0; i < 40; i++) {
        if (tasks[i] != NULL && tasks[i] == task) {
            operator delete(tasks[i]);
            tasks[i] = NULL;
            return;
        }
    }
}

// ---- the scheduler ---------------------------------------------------------------------------
// "sched": a scheduler at 0x4F000100 with up to three events (nodes 0x40100000..).
// PON_FIXTURE sched: poke=0x4F000110:{0|1|2|3} poke=0x4F000108:{0x40100000|0} poke=0x40100000:{0x40110000|0}
// PON_FIXTURE sched: poke=0x40110000:{0x40120000|0} poke=0x40120000:0 poke=0x40100008:0x40500000
// PON_FIXTURE sched: poke=0x40110008:0x40510000 poke=0x40120008:0x40520000
// PON_FIXTURE sched: poke=0x40500000:{1|2} poke=0x40510000:{2|1} poke=0x40520000:{1|3}
// PON_FIXTURE sched: poke=0x40500018:{0x40600000|0x40700000} poke=0x40510018:{0x40700000|0x40600000}
// PON_FIXTURE sched: poke=0x40520018:0x40600000 poke=0x40500004:{5|7} poke=0x40510004:{7|5} poke=0x40520004:5
// PON_FIXTURE sched: poke=0x4050001C:{0|100|200} poke=0x4051001C:{100|300} poke=0x4052001C:{300|500}
// PON_FIXTURE sched: poke=0x002EEC54:0x40800000 poke=0x40800000:0 poke=0x408006B0:{0|150|1000}

// PON_TEST: conv=thiscall args={1|2|3|0x101},{0x40600000|0x40700000} ret=bool use=sched
PON_FUNC(0x000A5199) bool SX3Scheduler::HasEvent(u32 kind, SchedActor* actor) {
    if (list.count == 0)
        return false;
    for (SchedNode* node = list.head; node != NULL; node = node->next) {
        ScheduledEvent* event = node->event;
        if (event->actor == actor && event->kind == kind)
            return true;
    }
    return false;
}

// Unlinks and deletes the head node (the list is not empty).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x40100000 poke=0x40100000:{0|0x40200000}
PON_FUNC(0x000A51CA) void SchedList::DeleteHead() {
    SchedNode* node = head;
    head = node->next;
    if (head != NULL)
        head->prev = NULL;
    else
        tail = NULL;
    SchedList_DeleteNode_0014AA73(this, node);
}

// PON_TEST: args={1|2},{0x40600000|0x40700000} ret=bool stub=0x000A5199:{0|1}
PON_FUNC(0x000A51E5) bool Scheduler_HasEvent(u32 kind, SchedActor* actor) {
    return g_scheduler.HasEvent(kind, actor);
}

// Fires (and deletes) every event that is due (the list is in time order).
// PON_TEST: conv=thiscall ret=void use=sched
PON_FUNC(0x000A51F8) void SX3Scheduler::Update() {
    if (list.count == 0)
        return;
    s32 now = *(s32*)g_gamePointers->m_6B0;
    SchedNode* node = list.head;
    while (node != NULL) {
        SchedNode* cur = node;
        ScheduledEvent* event = node->event;
        node = node->next;
        if (event->time > now)
            break;
        event->Fire();
        operator delete(event);
        SchedList_Remove_0012BEE9(&list, cur);
        numEvents--;
    }
}

// PON_TEST: conv=thiscall ret=void use=sched stub=0x000A51CA:{0} out=0x000A51CA:*0x4F000110:{0|0|1}
PON_FUNC(0x000A5259) void SX3Scheduler::Clear() {
    while (list.count != 0) {
        operator delete(list.head->event);
        list.DeleteHead();
    }
    numEvents = 0;
}

// Deletes the actor's events of `kind` with m_04 (0x37373737: any).
// PON_TEST: conv=thiscall args={0x40600000|0x40700000},{1|2|3},{5|7|0x37373737} ret=void use=sched
PON_FUNC(0x000A5284) void SX3Scheduler::Cancel(SchedActor* actor, u32 kind, s32 m_04) {
    if (list.count == 0)
        return;
    SchedNode* node = list.head;
    while (node != NULL) {
        SchedNode* cur = node;
        ScheduledEvent* event = node->event;
        node = node->next;
        if (event->actor == actor && event->kind == kind && (m_04 == 0x37373737 || m_04 == event->m_04)) {
            operator delete(event);
            SchedList_Remove_0012BEE9(&list, cur);
            numEvents--;
        }
    }
}

// PON_TEST: conv=thiscall args={0x40600000|0x40700000} ret=void use=sched
PON_FUNC(0x000A52E2) void SX3Scheduler::CancelAll(SchedActor* actor) {
    if (list.count == 0)
        return;
    SchedNode* node = list.head;
    while (node != NULL) {
        SchedNode* cur = node;
        ScheduledEvent* event = node->event;
        node = node->next;
        if (event->actor == actor) {
            operator delete(event);
            SchedList_Remove_0012BEE9(&list, cur);
            numEvents--;
        }
    }
}

// Links `event` after `node` (at the tail when node is NULL).
// PON_TEST: conv=thiscall args={0|0x40100000},ptr,str:tasklist ret=ptr poke=0x40100000:{0|0x40200000}
// PON_TEST: stub=0x0016563B:{0x40300000}
PON_FUNC(0x000A5328) SchedNode* SchedList::InsertAfter(SchedNode* node, ScheduledEvent* event, const char* name) {
    if (node == NULL)
        return SchedList_AddTailValue_000A90BE(this, event, name);
    SchedNode* n = SchedList_NewNode_0016563B(this, node, node->next, name);
    n->event = event;
    if (node->next != NULL)
        node->next->prev = n;
    else
        tail = n;
    node->next = n;
    return n;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A5367) SX3Scheduler::~SX3Scheduler() {
    SchedList_Clear_0014A9F7(&list);
}

// PON_TEST: ret=void
PON_FUNC(0x000A536F) void Scheduler_Update() {
    g_scheduler.Update();
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x000A5379) void Scheduler_CancelAll(SchedActor* actor) {
    g_scheduler.CancelAll(actor);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A5388) SX3Scheduler::SX3Scheduler() {
    list.count = 0;
    list.m_0C = 0;
    list.tail = NULL;
    list.head = NULL;
    numEvents = 0;
    m_04 = 0;
    memset(m_18, 0, sizeof(m_18));
}

// Schedules `event` `delay` from now. Original quirk: it goes after the first
// later event (or at the end), not before it.
// PON_TEST: conv=thiscall args=0x40900000,{0|50|200|1000} ret=void use=sched
PON_FUNC(0x000A53B4) void SX3Scheduler::Insert(ScheduledEvent* event, s32 delay) {
    s32 time = *(s32*)g_gamePointers->m_6B0 + delay;
    event->time = time;
    SchedNode* after = list.head;
    for (SchedNode* node = list.head; node != NULL;) {
        after = node;
        ScheduledEvent* e = node->event;
        node = node->next;
        if (e->time > time)
            break;
    }
    list.InsertAfter(after, event, "tasklist");
    numEvents++;
}

// Schedules an event for the actor's brain `delay` from now.
// PON_TEST: args=ptr,{1|0x102},int,int,int,{0|0x40200000},{0|1|3|0x104} ret=void
// PON_TEST: stub=0x00046D5B:{0x40300000} poke=0x40300001:{0|0xFF}
PON_FUNC(0x000A5406) void Scheduler_AddEvent(SchedActor* actor, u32 kind, s32 delay, s32 m_04, s32 m_08, const Vec3* pos,
                                             u32 flags) {
    ScheduledEvent* event = (ScheduledEvent*)operator new(sizeof(ScheduledEvent), SX3SCHEDULER_FILE, 0x2B);
    Sched_DebugName_00023ECD(event, "AI_ScheduledEvent");
    event->actor = actor;
    event->kind = (u8)kind;
    event->m_04 = m_04;
    event->m_08 = m_08;
    event->flags = 0;
    if (pos != NULL) {
        event->pos.x = pos->x;
        event->pos.y = pos->y;
        event->pos.z = pos->z;
    } else {
        event->pos.x = 0.0f;
        event->pos.y = 0.0f;
        event->pos.z = 0.0f;
    }
    event->flags = (event->flags & 0xFC) | (u8)flags;
    g_scheduler.Insert(event, delay);
}

// Schedules it unless the actor has an event of that kind already.
// PON_TEST: args=ptr,{1|2},int,int,int,ptr,{0|1} ret=bool stub=0x000A5199:{0|1}
PON_FUNC(0x000A548B) bool Scheduler_AddUnique(SchedActor* actor, u32 kind, s32 delay, s32 m_04, s32 m_08,
                                              const Vec3* pos, u32 flags) {
    if (g_scheduler.HasEvent(kind, actor))
        return false;
    Scheduler_AddEvent(actor, kind, delay, m_04, m_08, pos, flags);
    return true;
}

// Replaces the actor's events of that kind.
// PON_TEST: args=ptr,{1|2},int,int,int,ptr,{0|1} ret=void
PON_FUNC(0x000A54C7) void Scheduler_Replace(SchedActor* actor, u32 kind, s32 delay, s32 m_04, s32 m_08,
                                            const Vec3* pos, u32 flags) {
    g_scheduler.Cancel(actor, kind, 0x37373737);
    Scheduler_AddEvent(actor, kind, delay, m_04, m_08, pos, flags);
}

// Replaces the actor's events of that kind and m_04.
// PON_TEST: args=ptr,{1|2},int,int,int,ptr,{0|1} ret=void
PON_FUNC(0x000A54E5) void Scheduler_ReplaceSame(SchedActor* actor, u32 kind, s32 delay, s32 m_04, s32 m_08,
                                                const Vec3* pos, u32 flags) {
    g_scheduler.Cancel(actor, kind, m_04);
    Scheduler_AddEvent(actor, kind, delay, m_04, m_08, pos, flags);
}
