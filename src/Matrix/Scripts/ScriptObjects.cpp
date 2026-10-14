// ScriptObjects.cpp - Z:\M3\Code\Matrix\Scripts\ScriptObjects.cpp
// (0x0001ADD6-0x0001C166): CScriptObjects (see ScriptObjects.h), and the
// template / library instances the linker kept in this object: Dinkumware
// std::string's _Eos / _Tidy / default constructor (DkString.h) and
// NoisePilot3's CChain<SX3NP3Resource> (vftable 0x0027F00C, in this file's
// .rdata right after its __FILE__ string).
//
// Evidence: the __FILE__ string (0x0027EFD8) is passed to the tracked operator
// new by 0x0001B49B; this TU's .rdata opens with the per-TU FLT_EPSILON /
// FLT_MAX / pi triple at 0x0027ED48, followed by the CScriptObjects messages;
// the previous file (level scripts) ends at 0x0001ADD5 and the next one (the
// level scripts after ScriptObjects) starts at 0x0001C167 (its .rdata, the
// "IMS_SETUP()" message, follows the CChain vftable).
#include "Matrix/Scripts/ScriptObjects.h"

#include "SU/DkString.h"
#include "SU/SUString.h"

// ---- other translation units (names descriptive) -------------------------------------------
void* operator new(unsigned int size, const char* file, int line) throw();   // SXAlloc.cpp 0x00046D5B
extern "C" void* memcpy(void* dst, const void* src, unsigned int size);       // CRT 0x001F9AB0
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The folded empty function (names an allocation in a tracking build).
void Cso_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &Cso_NameAllocation_00023ECD);
// The folded empty constructor (`mov eax, ecx; ret`), CsoSavedPos's.
extern "C" void CsoSavedPos_Ctor_000FA33B();
PON_REF(0x000FA33B, &CsoSavedPos_Ctor_000FA33B);
void RimTrace(const char* message);                                           // 0x00117227
PON_REF(0x00117227, &RimTrace);
// The Louie timer overlay (Louie\LouieManager.cpp).
void Cso_SetTimerText_001456C8(SUString& text);
void Cso_ShowTimer_00145BE9(s32 type);
void Cso_HideTimer_00145C40();
PON_REF(0x001456C8, &Cso_SetTimerText_001456C8);
PON_REF(0x00145BE9, &Cso_ShowTimer_00145BE9);
PON_REF(0x00145C40, &Cso_HideTimer_00145C40);

// SUString as a local here: the code calls SUString's out-of-line constructor
// and destructor (config/symbols.d/ScriptObjects.tsv maps this view's).
class CsoString {
public:
    CsoString();                 // 0x00117671 SUString::SUString()
    ~CsoString();                // 0x00117479 SUString::~SUString()
    SUString* Str() { return (SUString*)this; }
    char* m_str;
};
PON_SIZE(CsoString, 4);

// The views of other objects.
struct CsoActor {                // the game's actor (LevelScript.h's LsActor)
    u8 m_000[0x40];
    Mat4 matrix;                 // 0x040
    u8 m_080[0xCC - 0x80];
    Vec3 pos;                    // 0x0CC
    u8 m_0D8[0x178 - 0xD8];
    void* ai;                    // 0x178
};
PON_OFFSET(CsoActor, matrix, 0x40);
PON_OFFSET(CsoActor, ai, 0x178);
void Actor_SetPosition_000AC5DF(CsoActor* actor, const Vec3* pos, s32 a3, s32 a4, s32 a5);
PON_REF(0x000AC5DF, &Actor_SetPosition_000AC5DF);

typedef void (*CsoEventFn)(s32 id);
struct CsoGame {                 // GamePointers.h's GamePointers
    u8 m_000[4];
    s32 clock;                   // 0x004
    u8 m_008[0x6A8 - 0x8];
    CsoEventFn event;            // 0x6A8: the level event callback (LevelScript.h)
    u8 m_6AC[0x6B0 - 0x6AC];
    s32 m_6B0;                   // 0x6B0: the clock the timer overlay counts otherwise
};
PON_OFFSET(CsoGame, event, 0x6A8);
PON_OFFSET(CsoGame, m_6B0, 0x6B0);
extern CsoGame* g_csoGame_002EEC54;
PON_REF(0x002EEC54, &g_csoGame_002EEC54);

struct CsoPlayer {               // SX3Player.h's CSX3Player (g_pPlayer)
    u8 m_00[0x4C];
    s32 m_4C;                    // 0x4C: counters and flag sets C4 / CC survive Reset while set
};
extern CsoPlayer* g_csoPlayer_002CF220;
PON_REF(0x002CF220, &g_csoPlayer_002CF220);

PON_DATA(0x002EA678) CScriptObjects* s_scriptObjects;

// A CScriptObjects fixture: this = 0x4F000100 is the object.
// ---- timers -------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0001ADD6) void CScriptObjects::ResetTimers() {
    for (s32 i = 0; i < 15; i++) {
        m_timers[i].start = 0;
        m_timers[i].left = 0;
    }
}

// PON_TEST: conv=thiscall args={0|3|14|15|-1},int ret=void
PON_FUNC(0x0001ADE8) void CScriptObjects::SetTimer(s32 id, s32 frames) {
    if (id >= 0 && id < 15) {
        m_timers[id].start = frames;
        m_timers[id].left = frames;
    } else {
        RimTrace("CScriptObjects -- id out of bounds in SetTimer()");
    }
}

// PON_TEST: conv=thiscall args={0|3|14|15|-1} ret=bool poke=0x4F000104:{0|1|-1} poke=0x4F00011C:{0|5|-3}
// PON_TEST: poke=0x4F000174:{0|1|-1}
PON_FUNC(0x0001AE11) bool CScriptObjects::HasTimerElapsed(s32 id) {
    if (id >= 0 && id < 15)
        return m_timers[id].left <= 0;
    RimTrace("CScriptObjects -- id out of bounds in HasTimerElapsed()");
    return false;
}

// PON_TEST: conv=thiscall args={0|3|14|15|-1} ret=int
PON_FUNC(0x0001AE3B) s32 CScriptObjects::GetTimeElapsed(s32 id) {
    if (id >= 0 && id < 15)
        return m_timers[id].start - m_timers[id].left;
    RimTrace("CScriptObjects -- id out of bounds in GetTimeElapsed()");
    return 0;
}

// An expired timer fires the level's event callback with its id.
// PON_TEST: conv=thiscall args=int ret=void poke=0x002EEC54:0x40800000 poke=0x408006A8:{0|0x00018DD4}
PON_FUNC(0x0001AE62) void CScriptObjects::TimerExpired(s32 id) {
    if (g_csoGame_002EEC54->event != NULL)
        g_csoGame_002EEC54->event(id);
}

// ---- the clock --------------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void
PON_FUNC(0x0001AE7B) void CScriptObjects::StopClock(bool hide) {
    m_clockRunning = 0;
    m_clockExpired = 0;
    m_gameClock = 0;
    m_minutes = 0;
    m_seconds = 0;
    m_lastTick = 0;
    if (hide)
        Cso_HideTimer_00145C40();
}

// Starts the clock at minutes:seconds and shows it ("%d:%d", seconds below 10
// with a leading zero). The string lives in the third argument's slot.
// PON_TEST: conv=thiscall args={0|2|0x105},{0|9|10|59|0x10A},{0|1|0x100},int ret=void poke=0x002EEC54:0x40800000
PON_FUNC(0x0001AEA6) void CScriptObjects::StartClock(u8 minutes, u8 seconds, u8 gameClock, s32 type) {
    m_gameClock = gameClock;
    m_minutes = minutes;
    m_clockRunning = 1;
    m_clockExpired = 0;
    m_seconds = seconds;
    m_lastTick = g_csoGame_002EEC54->clock;
    Cso_ShowTimer_00145BE9(type);
    CsoString text;
    text.Str()->Format(m_seconds < 10 ? "%d:0%d" : "%d:%d", m_minutes, m_seconds);
    Cso_SetTimerText_001456C8(*text.Str());
}

// Counts the running clock down once per 30 ticks of the chosen clock and
// redraws it; at 0:00 it is marked expired.
// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x002EEC54:0x40800000 poke=0x40800104:{100|129|130|200}
// PON_TEST: poke=0x408007B0:{130|5|100} poke=0x4F00017C:{100|99|0} poke=0x4F000178:{0x0000|0x0001|0x0100|0x0A02|0x0901|0x3B00}
// PON_TEST: poke=0x4F000180:{0x00010000|0x00010100|0x00000100|0x01010000|0x00010001|0}
PON_FUNC(0x0001AF43) void CScriptObjects::UpdateClock() {
    if (!m_clockRunning || m_clockExpired)
        return;
    s32 now = m_gameClock ? g_csoGame_002EEC54->clock : g_csoGame_002EEC54->m_6B0;
    if ((u32)(now - m_lastTick) >= 30) {
        m_lastTick = now;
        if (m_seconds > 0) {
            m_seconds--;
        } else if (m_minutes > 0) {
            m_minutes--;
            m_seconds = 59;
        }
        CsoString text;
        text.Str()->Format(m_seconds < 10 ? "%d:0%d" : "%d:%d", m_minutes, m_seconds);
        Cso_SetTimerText_001456C8(*text.Str());
    }
    if (m_minutes == 0 && m_seconds == 0)
        m_clockExpired = 1;
}

// PON_TEST: conv=thiscall args={0|1|0x100} ret=void poke=0x4F000180:{0|1}
PON_FUNC(0x0001B017) void CScriptObjects::PauseClock(bool pause) {
    if (!m_clockExpired)
        m_clockRunning = !pause;
}

// ---- flag sets and counters ------------------------------------------------------------------
// PON_FIXTURE flags: poke=0x4F0001C4:{0|0x80000001|0xFFFFFFFF} poke=0x4F0001C8:{0|0x10|0xFFFFFFFF}
// PON_FIXTURE flags: poke=0x4F0001CC:{0|0x20|0xFFFFFFFF} poke=0x4F0001D0:{0|1|0xFFFFFFFF} poke=0x4F0001D4:{0|4|0xFFFFFFFF}
// PON_TEST: conv=thiscall args={0|5|31},{0|1|0x100} ret=void use=flags
PON_FUNC(0x0001B031) void CScriptObjects::SetFlagCC(s32 bit, bool on) {
    u32 mask = 1u << bit;
    if (on)
        m_flagsCC |= mask;
    else
        m_flagsCC &= ~mask;
}

// PON_TEST: conv=thiscall args={0|5|31} ret=bool use=flags
PON_FUNC(0x0001B056) bool CScriptObjects::IsFlagCC(s32 bit) {
    return (m_flagsCC & (1u << bit)) != 0;
}

// PON_TEST: conv=thiscall args={0|5|31},{0|1|0x100} ret=void use=flags
PON_FUNC(0x0001B06D) void CScriptObjects::SetFlagC4(s32 bit, bool on) {
    u32 mask = 1u << bit;
    if (on)
        m_flagsC4 |= mask;
    else
        m_flagsC4 &= ~mask;
}

// PON_TEST: conv=thiscall args={0|5|31} ret=bool use=flags
PON_FUNC(0x0001B092) bool CScriptObjects::IsFlagC4(s32 bit) {
    return (m_flagsC4 & (1u << bit)) != 0;
}

// PON_TEST: conv=thiscall args={0|5|31},{0|1|0x100} ret=void use=flags
PON_FUNC(0x0001B0A9) void CScriptObjects::SetFlagC8(s32 bit, bool on) {
    u32 mask = 1u << bit;
    if (on)
        m_flagsC8 |= mask;
    else
        m_flagsC8 &= ~mask;
}

// PON_TEST: conv=thiscall args={0|5|31} ret=bool use=flags
PON_FUNC(0x0001B0CE) bool CScriptObjects::IsFlagC8(s32 bit) {
    return (m_flagsC8 & (1u << bit)) != 0;
}

// PON_TEST: conv=thiscall args={0|7|15|16|-1},int ret=void
PON_FUNC(0x0001B0E5) void CScriptObjects::IncrementCounter(s32 id, s32 amount) {
    if (id >= 0 && id < 16)
        m_counters[id] += amount;
    else
        RimTrace("CScriptObjects -- id out of bounds in IncrementCounter()");
}

// PON_TEST: conv=thiscall args={0|7|15|16|-1},int ret=void
PON_FUNC(0x0001B10F) void CScriptObjects::DecrementCounter(s32 id, s32 amount) {
    if (id >= 0 && id < 16)
        m_counters[id] -= amount;
    else
        RimTrace("CScriptObjects -- id out of bounds in DecrementCounter()");
}

// PON_TEST: conv=thiscall args={0|7|15|16|-1},int ret=void
PON_FUNC(0x0001B139) void CScriptObjects::SetCounter(s32 id, s32 value) {
    if (id >= 0 && id < 16)
        m_counters[id] = value;
    else
        RimTrace("CScriptObjects -- id out of bounds in SetCounter()");
}

// PON_TEST: conv=thiscall args={0|7|15|16|-1} ret=int
PON_FUNC(0x0001B161) s32 CScriptObjects::GetCounterValue(s32 id) {
    if (id >= 0 && id < 16)
        return m_counters[id];
    RimTrace("CScriptObjects -- id out of bounds in GetCounterValue()");
    return 0;
}

// PON_TEST: conv=thiscall args={0|5|31},{0|1|0x100} ret=void use=flags
PON_FUNC(0x0001B187) void CScriptObjects::SetFlagD0(s32 bit, bool on) {
    u32 mask = 1u << bit;
    if (on)
        m_flagsD0 |= mask;
    else
        m_flagsD0 &= ~mask;
}

// PON_TEST: conv=thiscall args={0|5|31} ret=bool use=flags
PON_FUNC(0x0001B1AC) bool CScriptObjects::IsFlagD0(s32 bit) {
    return (m_flagsD0 & (1u << bit)) != 0;
}

// PON_TEST: conv=thiscall args={0|5|31},{0|1|0x100} ret=void use=flags
PON_FUNC(0x0001B1C3) void CScriptObjects::SetFlagD4(s32 bit, bool on) {
    u32 mask = 1u << bit;
    if (on)
        m_flagsD4 |= mask;
    else
        m_flagsD4 &= ~mask;
}

// PON_TEST: conv=thiscall args={0|5|31} ret=bool use=flags
PON_FUNC(0x0001B1E8) bool CScriptObjects::IsFlagD4(s32 bit) {
    return (m_flagsD4 & (1u << bit)) != 0;
}

// ---- saved actor positions and health ---------------------------------------------------------
// Saves an actor's matrix and position in slot `id` (0..2); the actor needs an AI.
// PON_TEST: conv=thiscall args={0x40000100|0},{0|2|3|-1} ret=void poke=0x40000278:{0x40800000|0}
PON_FUNC(0x0001B1FF) void CScriptObjects::PushActorPos(CsoActor* actor, s32 id) {
    if (actor == NULL || actor->ai == NULL) {
        RimTrace("CScriptObjects -- bad actor sent to PushActorPos()");
    } else if (id >= 0 && id < 3) {
        m_saved[id].matrix = actor->matrix;
        m_saved[id].pos.x = actor->pos.x;
        m_saved[id].pos.y = actor->pos.y;
        m_saved[id].pos.z = actor->pos.z;
    } else {
        RimTrace("CScriptObjects -- id out of bounds in PushActorPos()");
    }
}

// Puts an actor back to slot `id`'s position (0x000AC5DF) and matrix. Its
// messages are PushActorPos's.
// PON_TEST: conv=thiscall args={0x40000100|0},{0|2|3|-1} ret=void poke=0x40000278:{0x40800000|0}
PON_FUNC(0x0001B26D) void CScriptObjects::PopActorPos(CsoActor* actor, s32 id) {
    if (actor == NULL || actor->ai == NULL) {
        RimTrace("CScriptObjects -- bad actor sent to PushActorPos()");
    } else if (id >= 0 && id < 3) {
        Actor_SetPosition_000AC5DF(actor, &m_saved[id].pos, 1, 0, 1);
        actor->matrix = m_saved[id].matrix;
    } else {
        RimTrace("CScriptObjects -- id out of bounds in PushActorPos()");
    }
}

// PON_TEST: conv=thiscall args={0|2|3|-1} ret=ptr
PON_FUNC(0x0001B2D7) Vec3* CScriptObjects::GetActorPos(s32 id) {
    if (id >= 0 && id < 3)
        return &m_saved[id].pos;
    RimTrace("CScriptObjects -- bad actor sent to PushActorPos()");
    return NULL;
}

// PON_TEST: conv=thiscall args={0|1|2|-1},float ret=void
PON_FUNC(0x0001B300) void CScriptObjects::PushActorHealth(s32 id, f32 health) {
    if (id >= 0 && id < 2)
        m_health[id] = health;
    else
        RimTrace("CScriptObjects -- id out of bounds in PushActorHealth()");
}

// PON_TEST: conv=thiscall args={0|1|2|-1} ret=float
PON_FUNC(0x0001B32C) f32 CScriptObjects::GetSavedHealth(s32 id) {
    if (id >= 0 && id < 2)
        return m_health[id];
    RimTrace("CScriptObjects -- id out of bounds in GetSavedHealth()");
    return 0.0f;
}

// ---- lifetime ---------------------------------------------------------------------------------
// Clears the timers, the clock and three flag sets; the counters and the flag
// sets C4 / CC only while the player object's +0x4C is 0.
// PON_TEST: conv=thiscall ret=void poke=0x002CF220:0x40800000 poke=0x4080004C:{0|1}
PON_FUNC(0x0001B35E) void CScriptObjects::Reset() {
    ResetTimers();
    StopClock(false);
    m_flagsD4 = 0;
    m_flagsD0 = 0;
    m_flagsC8 = 0;
    if (g_csoPlayer_002CF220->m_4C == 0) {
        m_flagsCC = 0;
        m_flagsC4 = 0;
        for (s32 i = 0; i < 16; i++)
            m_counters[i] = 0;
    }
}

// Per frame: counts the timers down (firing the level event for each that
// runs out), then the clock.
// PON_TEST: conv=thiscall ret=void seeds=96 poke=0x4F000104:{0|1|2|-1} poke=0x4F00010C:{1|5} poke=0x4F000174:{1|0|7}
// PON_TEST: poke=0x4F000144:{1|0x80000000|3}
PON_FUNC(0x0001B3A7) void CScriptObjects::Update() {
    for (s32 i = 0; i < 15; i++) {
        s32 left = m_timers[i].left;
        if (left > 0) {
            left--;
            m_timers[i].left = left;
            if (left <= 0)
                TimerExpired(i);
        }
    }
    UpdateClock();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0001B478) CScriptObjects::CScriptObjects() {
    VectorConstructorIterator_00011087(m_saved, sizeof(CsoSavedPos), 3, (void*)&CsoSavedPos_Ctor_000FA33B);
    Reset();
}

// PON_TEST: args= ret=ptr poke=0x002EA678:{0|0x40800000} stub=0x00046D5B:{0x40900000|0}
PON_FUNC(0x0001B49B) CScriptObjects* CScriptObjects::GetInstance() {
    if (s_scriptObjects == NULL) {
        s_scriptObjects = new ("Z:\\M3\\Code\\Matrix\\Scripts\\ScriptObjects.cpp", 0x23) CScriptObjects;
        Cso_NameAllocation_00023ECD(s_scriptObjects, "CScriptObjects");
    }
    return s_scriptObjects;
}

// Reset() and the saved health values.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0001B500) void CScriptObjects::ResetAll() {
    Reset();
    m_health[0] = 0.0f;
    m_health[1] = 0.0f;
}

// Another member with Reset()'s body (MSVC emitted `jmp Reset`); called by
// MainScript.cpp (0x00026F80).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0001B516) void CScriptObjects::Restart() {
    Reset();
}

// ---- std::string (Dinkumware, DkString.h) members kept in this object -------------------------
// PON_TEST: conv=thiscall args={0|3|15|20} ret=void poke=0x4F000118:{0|15|16|31} poke=0x4F000104:0x40800000
PON_FUNC(0x0001B3D9) void DkString::_Eos(u32 newSize) {
    m_size = newSize;
    _Myptr()[newSize] = 0;
}

// PON_TEST: conv=thiscall args={0|1|0x100},{0|3|10} ret=void poke=0x4F000118:{0|15|16|31} poke=0x4F000104:0x40800000
PON_FUNC(0x0001B51B) void DkString::_Tidy(bool built, u32 newSize) {
    if (built && BUF_SIZE <= m_res) {
        char* p = m_bx.ptr;
        if (0 < newSize)
            memcpy(m_bx.buf, p, newSize);
        operator delete(p);
    }
    m_res = BUF_SIZE - 1;
    _Eos(newSize);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0001B5A6) DkString::DkString() {
    m_res = BUF_SIZE - 1;
    _Eos(0);
}

// ---- CChain<SX3NP3Resource>: declarations ---------------------------------------------------
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"

// The element (8 bytes; RTTI names only the chain instance). Its code is in another
// file's range: constructor 0x0014A2B7, operator= 0x0014A2C1, operator== 0x0014A2D8;
// the destructor is the folded empty function 0x00023ECD
// (config/symbols.d/ScriptObjects.tsv maps them).
class SX3NP3Resource {
public:
    SX3NP3Resource();
    ~SX3NP3Resource();
    SX3NP3Resource& operator=(const SX3NP3Resource& other);
    BOOL operator==(const SX3NP3Resource& other) const;
    u32 m_00;
    u32 m_04;
};
PON_SIZE(SX3NP3Resource, 8);

template <> CChainLink<SX3NP3Resource>::~CChainLink();
template <> void* CChainLink<SX3NP3Resource>::vectorDeletingDestructor(u32 flags);
template <> void NP3New<CChainLink<SX3NP3Resource> >(CChainLink<SX3NP3Resource>*& p, u32 count);
template <> void NP3Delete<CChainLink<SX3NP3Resource> >(CChainLink<SX3NP3Resource>*& p, BOOL array);
template <> CChain<SX3NP3Resource>::CChain();
template <> void* CChain<SX3NP3Resource>::vectorDeletingDestructor(u32 flags);
template <> CChain<SX3NP3Resource>& CChain<SX3NP3Resource>::operator=(const CChain<SX3NP3Resource>& other);
template <> BOOL CChain<SX3NP3Resource>::operator==(const CChain<SX3NP3Resource>& other) const;
template <> BOOL CChain<SX3NP3Resource>::get(u32 index, SX3NP3Resource** out) const;
template <> BOOL CChain<SX3NP3Resource>::add(const SX3NP3Resource* data, s32 before, s32* outIndex);
template <> BOOL CChain<SX3NP3Resource>::remove(s32 index, SX3NP3Resource* out);
template <> BOOL CChain<SX3NP3Resource>::move(s32 index, s32 before);
template <> BOOL CChain<SX3NP3Resource>::swap(s32 a, s32 b);
template <> BOOL CChain<SX3NP3Resource>::allocateLinks(u32 count);
template <> BOOL CChain<SX3NP3Resource>::find(const SX3NP3Resource* key, CChainLink<SX3NP3Resource>** out, s32 direction, s32 start);
template <> BOOL CChain<SX3NP3Resource>::setup(u32 count, u32 growBy, CChain<SX3NP3Resource>::Compare less, CChain<SX3NP3Resource>::Compare greater);
template <> BOOL CChain<SX3NP3Resource>::shutdown();
template <> BOOL CChain<SX3NP3Resource>::grow();
template <> BOOL CChain<SX3NP3Resource>::getLink(u32 index, CChainLink<SX3NP3Resource>** out) const;
template <> CChainLink<SX3NP3Resource>* CChain<SX3NP3Resource>::getLinkFast(u32 index) const;
template <> u32 CChain<SX3NP3Resource>::getCapacity() const;
template <> s32 CChain<SX3NP3Resource>::getNext(s32 index) const;
template <> void NP3New<CChain<SX3NP3Resource> >(CChain<SX3NP3Resource>*& p, u32 count);

#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"

// MSVC inlined setData() into add() (operator= / operator== are not virtual).
template <>
struct NP3ChainInlineSetData<SX3NP3Resource> {
    enum { value = 1 };
};

PON_REF(0x00023ECD, &NP3_NameAllocation_00023ECD);
PON_REF(0x000E6242, &NP3_ClassNew_000E6242);
PON_REF(0x000E449A, &NP3_ClassDelete_000E449A);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);

// Constructors and destructors the array forms pass to the runtime iterators, by address.
extern "C" void CChainLink_SX3NP3Resource_Ctor_0001BCCF();
PON_REF(0x0001BCCF, &CChainLink_SX3NP3Resource_Ctor_0001BCCF);
extern "C" void CChainLink_SX3NP3Resource_Dtor_0001B356();
PON_REF(0x0001B356, &CChainLink_SX3NP3Resource_Dtor_0001B356);
extern "C" void CChain_SX3NP3Resource_Ctor_0001C138();
PON_REF(0x0001C138, &CChain_SX3NP3Resource_Ctor_0001C138);
extern "C" void CChain_SX3NP3Resource_Dtor_0001B5BB();
PON_REF(0x0001B5BB, &CChain_SX3NP3Resource_Dtor_0001B5BB);

// ==== CChain<SX3NP3Resource> (links of 0x14 bytes) ===============================================
// NoisePilot3's chained list (Heap\Chain.h) for an 8-byte element (RTTI names
// the instance; vftable 0x0027F00C). The member bodies are NP3ChainImpl's
// (Heap\ChainImpl.h), bound to this instance's addresses as in
// NoisePilot3\unknown\ChainInstances.cpp. The element's operator= / operator==
// are not virtual (calls to 0x0014A2C1 / 0x0014A2D8), so MSVC inlined setData()
// into add(); its destructor is the folded empty function.
// "chainNR": a chain at this = 0x4F000100 that is its own root, with four links
// at 0x4E000000 listed 0 -> 1 -> 2 -> 3 and a free link 4 (link 5 follows it);
// "otherNR": a second chain at 0x4F800100 (links at 0x4E800000).
// PON_FIXTURE chainNR: poke=0x4F000100:0x0027F00C poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:4 poke=0x4F00010C:{0|4|4|1}
// PON_FIXTURE chainNR: poke=0x4F000110:{0x4E000000|0x4E000000|0x4E000014|0} poke=0x4F000114:{0x4E00003C|0x4E00003C|0x4E000000|0} poke=0x4F000118:{0|0x4E000050}
// PON_FIXTURE chainNR: poke=0x4F00011C:{0|2} poke=0x4F000120:0 poke=0x4F000124:0x4F000100 poke=0x4F000128:0x4E000000 poke=0x4F00012C:0 poke=0x4F000130:0 use=linksNR
// PON_FIXTURE linksNR: poke=0x4E000000:0 poke=0x4E000004:0x4E000014 poke=0x4E000008:0
// PON_FIXTURE linksNR: poke=0x4E000014:1 poke=0x4E000018:0x4E000028 poke=0x4E00001C:0x4E000000
// PON_FIXTURE linksNR: poke=0x4E000028:2 poke=0x4E00002C:0x4E00003C poke=0x4E000030:0x4E000014
// PON_FIXTURE linksNR: poke=0x4E00003C:3 poke=0x4E000040:0 poke=0x4E000044:0x4E000028
// PON_FIXTURE linksNR: poke=0x4E000050:4 poke=0x4E000054:{0|0x4E000064} poke=0x4E000058:0
// PON_FIXTURE otherNR: poke=0x4F800100:0x0027F00C poke=0x4F800104:{1|1|1|0} poke=0x4F800108:4 poke=0x4F80010C:{4|4|4|3} poke=0x4F800110:0x4E800000 poke=0x4F800114:0x4E80003C
// PON_FIXTURE otherNR: poke=0x4F800118:0 poke=0x4F80011C:{0|0|0|2} poke=0x4F800120:0 poke=0x4F800124:0x4F800100 poke=0x4F800128:0x4E800000 poke=0x4F80012C:0 poke=0x4F800130:0
// PON_FIXTURE otherNR: poke=0x4E800000:0 poke=0x4E800004:0x4E800014 poke=0x4E800008:0
// PON_FIXTURE otherNR: poke=0x4E800014:1 poke=0x4E800018:0x4E800028 poke=0x4E80001C:0x4E800000
// PON_FIXTURE otherNR: poke=0x4E800028:2 poke=0x4E80002C:0x4E80003C poke=0x4E800030:0x4E800014
// PON_FIXTURE otherNR: poke=0x4E80003C:3 poke=0x4E800040:0 poke=0x4E800044:0x4E800028
// PON_FIXTURE instance: poke=0x0030ACF4:{0|0x4F000100|0x4F000100|0x4F000100}
// PON_FIXTURE getinst: execute=0x000EED20,0x000EE4AE

// The link's destructor (empty body; the payload's destructor runs). MSVC called
// it out of line from delete and passed it to the eh vector iterators.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0001B356) CChainLink<SX3NP3Resource>::~CChainLink() {
    // m_data's destructor
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4}
template <> PON_FUNC(0x0001B3F5) void* CChainLink<SX3NP3Resource>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::linkVectorDeletingDestructor(this, flags, (void*)&CChainLink_SX3NP3Resource_Dtor_0001B356);
}

// (argmask: the harness counts the original's `push edi`, a register save
// scheduled after the first body instruction, as an argument of the link
// destructor, which takes none.)
// PON_TEST: args=ptr,{0|1} ret=void poke=0x40000100:{0|0x40800100} argmask=0x0001B356:0:0
template <> PON_FUNC(0x0001B440) void NP3Delete<CChainLink<SX3NP3Resource> >(CChainLink<SX3NP3Resource>*& p, BOOL array) {
    NP3ChainImpl::np3DeleteLinks(p, array);
}

// PON_TEST: conv=thiscall ret=int use=chainNR
template <> PON_FUNC(0x0001B564) BOOL CChain<SX3NP3Resource>::shutdown() {
    return NP3ChainImpl::shutdown(this);
}

// PON_TEST: conv=thiscall args={0|2|4|-1},ptr ret=int use=chainNR execute=0x0001B5FA
template <> PON_FUNC(0x0001B5C6) BOOL CChain<SX3NP3Resource>::get(u32 index, SX3NP3Resource** out) const {
    return NP3ChainImpl::get(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1},ptr ret=int use=chainNR
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
template <> PON_FUNC(0x0001B5FA) BOOL CChain<SX3NP3Resource>::getLink(u32 index, CChainLink<SX3NP3Resource>** out) const {
    return NP3ChainImpl::getLink(this, index, out);
}

// PON_TEST: conv=thiscall args={0|3|4|5|9|-1} ret=ptr use=chainNR
// PON_TEST: poke=0x4F000120:{0|0x4F800100|0x4F800100} poke=0x4F800108:{2|8} poke=0x4F800128:0x4E800000
// PON_TEST: poke=0x4F800120:{0|0x4F900100} poke=0x4F900108:{1|9} poke=0x4F900120:0 poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x0001B635) CChainLink<SX3NP3Resource>* CChain<SX3NP3Resource>::getLinkFast(u32 index) const {
    return NP3ChainImpl::getLinkFast(this, index);
}

// PON_TEST: conv=thiscall args={-1|0|1|2|3|-1},{0|0x40100100} ret=int seeds=256 use=chainNR execute=0x0001B5FA
template <> PON_FUNC(0x0001B65B) BOOL CChain<SX3NP3Resource>::remove(s32 index, SX3NP3Resource* out) {
    return NP3ChainImpl::remove(this, index, out);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{-1|0|1|2|3|7} ret=int seeds=256 use=chainNR execute=0x0001B5FA
template <> PON_FUNC(0x0001B78D) BOOL CChain<SX3NP3Resource>::move(s32 index, s32 before) {
    return NP3ChainImpl::move(this, index, before);
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3|7} ret=int seeds=256 use=chainNR execute=0x0001B5FA
template <> PON_FUNC(0x0001B8D3) BOOL CChain<SX3NP3Resource>::swap(s32 a, s32 b) {
    return NP3ChainImpl::swap(this, a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,{1|0|-1},{-1|-1|0|2|9} ret=int seeds=256 use=chainNR execute=0x0001B5FA
// PON_TEST: stub=0x0014A2D8:{0|0|1|0|0|0|1}
template <> PON_FUNC(0x0001B9FA) BOOL CChain<SX3NP3Resource>::find(const SX3NP3Resource* key, CChainLink<SX3NP3Resource>** out, s32 direction, s32 start) {
    return NP3ChainImpl::find(this, key, out, direction, start);
}

// (argmask: the harness counts the original's register save `push edi`, right
// before the first getCapacity() call, as arguments of that call.)
// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=int seeds=256 use=chainNR use=otherNR stub=0x0014A2D8:{1|1|1|0|1}
// PON_TEST: execute=0x0001BB6F,0x00013833,0x0001B5FA,0x0001BB88 argmask=0x0001BB6F:0:0 argmask=0x0001BB6F:1:0
template <> PON_FUNC(0x0001BA93) BOOL CChain<SX3NP3Resource>::operator==(const CChain<SX3NP3Resource>& other) const {
    return NP3ChainImpl::equals(this, other);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:{0|4|0x10} poke=0x4F000120:{0|0x4F800100}
template <> PON_FUNC(0x0001BB6F) u32 CChain<SX3NP3Resource>::getCapacity() const {
    return NP3ChainImpl::getCapacity(this);
}

// PON_TEST: conv=thiscall args={0|1|2|3|9} ret=int use=chainNR execute=0x0001B5FA
template <> PON_FUNC(0x0001BB88) s32 CChain<SX3NP3Resource>::getNext(s32 index) const {
    return NP3ChainImpl::getNext(this, index);
}

// PON_TEST: conv=thiscall args={0|1|4|0x100} ret=int use=instance use=getinst poke=0x4F000104:{0|1}
// PON_TEST: stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
template <> PON_FUNC(0x0001BBBB) BOOL CChain<SX3NP3Resource>::allocateLinks(u32 count) {
    return NP3ChainImpl::allocateLinks(this, count);
}

// (argmask: the harness counts the original's `push edi`, a register save
// scheduled after the first body instruction, as an argument of 0x000E6242.)
// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x0001BC21) void NP3New<CChainLink<SX3NP3Resource> >(CChainLink<SX3NP3Resource>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChainLink_SX3NP3Resource_Ctor_0001BCCF, (void*)&CChainLink_SX3NP3Resource_Dtor_0001B356);
}

// vftable slot 0.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0027F00C
template <> PON_FUNC(0x0001BCE9) void* CChain<SX3NP3Resource>::vectorDeletingDestructor(u32 flags) {
    return NP3ChainImpl::vectorDeletingDestructor(this, flags, (void*)&CChain_SX3NP3Resource_Dtor_0001B5BB);
}

// (argmask: the harness counts the original's `push edi`, a register save right
// before the getFirst() call, as an argument of that call.)
// PON_TEST: conv=thiscall args={0x4F000100|0x4F800100} ret=ptr use=otherNR
// PON_TEST: execute=0x00013833,0x0001BB88,0x0001B5FA,0x0001B5C6 poke=0x4F800104:{0|1|1}
// PON_TEST: stub=0x0001BDB4:{0|1|1} poke=0x4F800100:0x0027F00C poke=0x4F000100:0x0027F00C argmask=0x00013833:0:0
template <> PON_FUNC(0x0001BD3A) CChain<SX3NP3Resource>& CChain<SX3NP3Resource>::operator=(const CChain<SX3NP3Resource>& other) {
    return NP3ChainImpl::assign(this, other);
}

// The overflow test fails for count 2 or 4 with growBy -2 (no huge counts: those
// would link ~2^32 links).
// PON_TEST: conv=thiscall args={1|2|4},{0|2|-2},ptr,ptr ret=int use=chainNR poke=0x4F000104:{0|0|1}
// PON_TEST: stub=0x0001BBBB:{0|1|1}
template <> PON_FUNC(0x0001BDB4) BOOL CChain<SX3NP3Resource>::setup(u32 count, u32 growBy, Compare less, Compare greater) {
    return NP3ChainImpl::setup(this, count, growBy, less, greater);
}

// vftable slot 7.
// PON_TEST: conv=thiscall args={0x40000100|0x4E000020},{-1|-1|0|2|3|9},{0|0x40200100} ret=int seeds=256 use=chainNR
// PON_TEST: stub=0x0001BFA3:{0|1|1|1} stub=0x00015BAC:{0|1|1|1} out=0x00015BAC:0:{0x4E000050|0x4E000050|0x4E000064}
// PON_TEST: execute=0x0001B5FA poke=0x4E000064:5 poke=0x4E000068:{0|0x4E000014} poke=0x4E00006C:{0|0x4E000028}
// PON_TEST: stub=0x0014A2C1:this stub=0x0014A2D8:{1|1|1|0}
template <> PON_FUNC(0x0001BE72) BOOL CChain<SX3NP3Resource>::add(const SX3NP3Resource* data, s32 before, s32* outIndex) {
    return NP3ChainImpl::add(this, data, before, outIndex);
}

// PON_TEST: conv=thiscall ret=int seeds=256 use=chainNR poke=0x4F000104:{0|1|1|1}
// PON_TEST: poke=0x4F00010C:{4|4|3|6} poke=0x4F00011C:{0|2|2|2} poke=0x4F000120:{0|0|0x4F800100}
// PON_TEST: execute=0x0001BB6F stub=0x000EF426:0 out=0x000EF426:1:{0|1|1}
// PON_TEST: out=0x0001C099:0:0x4F900100 stub=0x0001BDB4:{0|1|1} poke=0x4F80011C:{0|2}
// PON_TEST: poke=0x4F800104:1 poke=0x4F800108:2 poke=0x4F80010C:2 poke=0x4F800124:0x4F000100 poke=0x4F800120:0
// PON_TEST: poke=0x4F900108:{0|2} poke=0x4F900128:0x4E900000
template <> PON_FUNC(0x0001BFA3) BOOL CChain<SX3NP3Resource>::grow() {
    return NP3ChainImpl::grow(this);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000E6242:{0|0x40800100|0x40800100} argmask=0x000E6242:1:0
template <> PON_FUNC(0x0001C099) void NP3New<CChain<SX3NP3Resource> >(CChain<SX3NP3Resource>*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CChain_SX3NP3Resource_Ctor_0001C138, (void*)&CChain_SX3NP3Resource_Dtor_0001B5BB);
}

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x0001C138) CChain<SX3NP3Resource>::CChain() {
    NP3ChainImpl::construct(this);
}

// Every remaining member of the instance is emitted here (the generated functions in
// config/generated_functions.d/ScriptObjects.tsv are validated from them).
template class CChainLink<SX3NP3Resource>;
template class CChain<SX3NP3Resource>;
