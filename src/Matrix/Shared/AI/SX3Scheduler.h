// SX3Scheduler.h - Matrix\Shared\AI\SX3Scheduler.cpp (0x000A507E-0x000A5500):
// timed AI events ("AI_ScheduledEvent", the scheduler at 0x00303C50) and a
// 40-slot task list (0x00303BA8). Names are descriptive; "tasklist" is the
// debug name of the scheduler's list nodes.
#pragma once
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"

struct SchedActor;

// "AI_ScheduledEvent" (0x20 bytes).
struct ScheduledEvent {
    u8 kind;                    // 0x00: passed to the brain
    u8 flags;                   // 0x01: bits 0-1 from the caller
    u8 m_02[2];
    s32 m_04;                   // 0x04
    s32 m_08;                   // 0x08
    Vec3 pos;                   // 0x0C
    SchedActor* actor;          // 0x18
    s32 time;                   // 0x1C: level time (gamepointers +0x6B0) it fires at

    void Fire();                // 0x000A507E
};
PON_SIZE(ScheduledEvent, 0x20);

// SU_LinkList<ScheduledEvent*> as this file uses it (SU/SU_LinkList.h layout).
struct SchedNode {
    SchedNode* next;
    SchedNode* prev;
    ScheduledEvent* event;
};
struct SchedList {
    SchedNode* head;            // 0x0
    SchedNode* tail;            // 0x4
    s32 count;                  // 0x8
    s32 m_0C;                   // 0xC

    void DeleteHead();                                                    // 0x000A51CA
    SchedNode* InsertAfter(SchedNode* node, ScheduledEvent* event, const char* name);  // 0x000A5328
};

struct SX3Scheduler {
    s32 numEvents;              // 0x00
    s32 m_04;                   // 0x04
    SchedList list;             // 0x08: sorted by time (see Insert)
    u8 m_18[0x190];             // 0x18

    SX3Scheduler();                                                       // 0x000A5388
    ~SX3Scheduler();                                                      // 0x000A5367
    bool HasEvent(u32 kind, SchedActor* actor);                          // 0x000A5199
    void Update();                                                        // 0x000A51F8
    void Clear();                                                         // 0x000A5259
    void Cancel(SchedActor* actor, u32 kind, s32 m_04);                  // 0x000A5284
    void CancelAll(SchedActor* actor);                                   // 0x000A52E2
    void Insert(ScheduledEvent* event, s32 delay);                       // 0x000A53B4
};
PON_SIZE(SX3Scheduler, 0x1A8);

// A task: an id and a function.
struct SX3Task {
    s32 id;                     // 0x0
    s32 (*fn)(s32 arg);         // 0x4

    s32 Run(s32 arg);           // 0x000A50AE
};

struct SX3TaskList {
    s32 m_00;                   // 0x00: 100
    SX3Task* tasks[40];         // 0x04

    SX3TaskList();                              // 0x000A50C3
    bool Contains(SX3Task* task);               // 0x000A50E0
    SX3Task* Find(s32 id);                      // 0x000A50FF
    void RemoveId(s32 id);                      // 0x000A5128
    void Remove(SX3Task* task);                 // 0x000A515A
};
PON_SIZE(SX3TaskList, 0xA4);

extern SX3Scheduler g_scheduler;
PON_REF(0x00303C50, &g_scheduler);
