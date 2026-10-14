// ScriptObjects.h - CScriptObjects (Matrix\Scripts\ScriptObjects.cpp): the
// level scripts' shared state, a 0x1C4-byte singleton (0x002EA678) created on
// first use. The class name is its allocation name and the prefix of its
// messages ("CScriptObjects -- id out of bounds in SetTimer()"); the method
// names in those messages are used, the others are descriptive.
//
// It keeps 15 countdown timers (an expired timer fires the level event
// callback, GamePointers +0x6A8, with its id), an on-screen clock (minutes /
// seconds shown through the Louie timer overlay), 16 counters, five 32-bit
// flag sets, three saved actor positions / matrices and two saved health
// values.
#pragma once
#include <pon/pon.h>

#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

struct CsoActor;

struct CsoTimer {                // 8 bytes
    s32 start;                   // 0x00: the value it was set to
    s32 left;                    // 0x04: frames left (counted down by Update)
};

// A saved actor placement: its position and its matrix (constructed by the
// folded empty constructor 0x000FA33B through the vector constructor iterator).
struct CsoSavedPos {             // 0x4C bytes
    Vec3 pos;                    // 0x00
    Mat4 matrix;                 // 0x0C
};

class CScriptObjects {
public:
    CScriptObjects();                                    // 0x0001B478
    // The singleton (0x002EA678), created on first use ("CScriptObjects", 0x1C4 bytes).
    static CScriptObjects* GetInstance();                // 0x0001B49B

    void ResetTimers();                                  // 0x0001ADD6
    void SetTimer(s32 id, s32 frames);                   // 0x0001ADE8
    bool HasTimerElapsed(s32 id);                        // 0x0001AE11
    s32 GetTimeElapsed(s32 id);                          // 0x0001AE3B
    void TimerExpired(s32 id);                           // 0x0001AE62: the level event callback
    void StopClock(bool hide);                           // 0x0001AE7B
    void StartClock(u8 minutes, u8 seconds, u8 gameClock, s32 type);   // 0x0001AEA6
    void UpdateClock();                                  // 0x0001AF43
    void PauseClock(bool pause);                         // 0x0001B017
    void SetFlagCC(s32 bit, bool on);                    // 0x0001B031
    bool IsFlagCC(s32 bit);                              // 0x0001B056
    void SetFlagC4(s32 bit, bool on);                    // 0x0001B06D
    bool IsFlagC4(s32 bit);                              // 0x0001B092
    void SetFlagC8(s32 bit, bool on);                    // 0x0001B0A9
    bool IsFlagC8(s32 bit);                              // 0x0001B0CE
    void IncrementCounter(s32 id, s32 amount);           // 0x0001B0E5
    void DecrementCounter(s32 id, s32 amount);           // 0x0001B10F
    void SetCounter(s32 id, s32 value);                  // 0x0001B139
    s32 GetCounterValue(s32 id);                         // 0x0001B161
    void SetFlagD0(s32 bit, bool on);                    // 0x0001B187
    bool IsFlagD0(s32 bit);                              // 0x0001B1AC
    void SetFlagD4(s32 bit, bool on);                    // 0x0001B1C3
    bool IsFlagD4(s32 bit);                              // 0x0001B1E8
    void PushActorPos(CsoActor* actor, s32 id);          // 0x0001B1FF
    void PopActorPos(CsoActor* actor, s32 id);           // 0x0001B26D
    // The position saved for actor slot `id` (0..2; NULL and a message otherwise).
    Vec3* GetActorPos(s32 id);                           // 0x0001B2D7
    void PushActorHealth(s32 id, f32 health);            // 0x0001B300
    f32 GetSavedHealth(s32 id);                          // 0x0001B32C
    void Reset();                                        // 0x0001B35E
    void Update();                                       // 0x0001B3A7
    void ResetAll();                                     // 0x0001B500
    void Restart();                                      // 0x0001B516 (`jmp Reset`)

    CsoTimer m_timers[15];       // 0x000
    u8 m_minutes;                // 0x078
    u8 m_seconds;                // 0x079
    u8 m_07A[2];
    s32 m_lastTick;              // 0x07C: the clock value of the last second
    u8 m_clockExpired;           // 0x080
    u8 m_clockRunning;           // 0x081
    u8 m_gameClock;              // 0x082: count GamePointers +0x4 (else +0x6B0)
    u8 m_083;
    s32 m_counters[16];          // 0x084
    u32 m_flagsC4;               // 0x0C4
    u32 m_flagsC8;               // 0x0C8
    u32 m_flagsCC;               // 0x0CC
    u32 m_flagsD0;               // 0x0D0
    u32 m_flagsD4;               // 0x0D4
    CsoSavedPos m_saved[3];      // 0x0D8
    f32 m_health[2];             // 0x1BC
};
PON_SIZE(CsoSavedPos, 0x4C);
PON_SIZE(CScriptObjects, 0x1C4);
PON_OFFSET(CScriptObjects, m_minutes, 0x78);
PON_OFFSET(CScriptObjects, m_counters, 0x84);
PON_OFFSET(CScriptObjects, m_saved, 0xD8);
PON_OFFSET(CScriptObjects, m_health, 0x1BC);
PON_REF(0x0001B49B, &CScriptObjects::GetInstance);
PON_REF(0x0001B2D7, &CScriptObjects::GetActorPos);
