// LevelLoadGate.cpp - the one function between MoviePlayer.cpp and the RPG
// interface (0x0003E49D-0x0003E4DE).
//
// File: unknown, name descriptive. Evidence that it is a translation unit of
// its own (hypothesis): the static std::string objects that one header gives
// every file including it lie in link order 0x002CE4E4 (MoviePlayer.cpp; its
// atexit thunk is registered right before MoviePlayer's two queues),
// 0x002CE500 (nothing else is initialised with it) and 0x002CE51C (followed by
// the RPG interface's static object); the function's only global, 0x002EEBE4,
// lies between MoviePlayer's statics (0x002EEBA4-0x002EEBD3) and the RPG
// interface's (0x002EEC10-0x002EEC4F).
#include <pon/pon.h>

#include "unknown/GamePointers.h"

// The memory-card state inside the object at 0x002EFB4C (+0x20; the
// CLoadSaveManager code, 0x0003B6xx-0x0003DBA3, works on it). Method names
// describe the tests; their meaning is a hypothesis.
class LoadGateCardState {
public:
    BOOL IsBusy_0003B785();     // +4 has bit 3 and none of bits 9-11
    BOOL IsIdle_0003BB64();     // +0x20..+0x2C are 0 and +0xC is 11
};
PON_REF(0x0003B785, &LoadGateCardState::IsBusy_0003B785);
PON_REF(0x0003BB64, &LoadGateCardState::IsIdle_0003BB64);
struct LoadGateShell {
    u8 m_00[0x20];
    LoadGateCardState card;     // 0x20
};
extern LoadGateShell* g_loadGateShell_002EFB4C;
PON_REF(0x002EFB4C, &g_loadGateShell_002EFB4C);

// Never written by the game code (a debug switch left at 0, hypothesis).
PON_DATA(0x002EEBE4) s32 g_levelLoadBlocked;

// Whether a level load may be scheduled now (ScheduleLoadLevel, 0x001383B3,
// queues it otherwise: "Waiting on Memory card. ScheduleLoadLevel: [%d,%d]
// has been queued"): not while the memory card is busy (when the shell is
// enabled, debugsettings+0x2E8).
// "card": the shell at 0x40100000 (its card state at +0x20).
// PON_TEST: ret=int seeds=96 poke=0x002EF594:0x40800000 poke=0x408002E8:{1|1|1|0}
// PON_TEST: poke=0x002EFB4C:{0x40100000|0x40100000|0x40100000|0} poke=0x002EEBE4:{0|0|1}
// PON_TEST: stub=0x0003B785:{1|0|1|2} stub=0x0003BB64:{0|1|0|5}
PON_FUNC(0x0003E49D) BOOL CanScheduleLevelLoad() {
    if (g_debugSettings->m_2E8 != 0 && g_loadGateShell_002EFB4C != NULL) {
        if (g_loadGateShell_002EFB4C->card.IsBusy_0003B785() && !g_loadGateShell_002EFB4C->card.IsIdle_0003BB64())
            return FALSE;
    }
    return g_levelLoadBlocked == 0;
}
