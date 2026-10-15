// ReverbMan.h - CReverbMan, NoisePilot3's reverb manager: eight priority slots
// of (reverb type 0..6, wetness, fade time); the highest started slot drives
// the audio manager's reverb, faded through two sliders (the wetness, and a
// level that dips to 0 while the reverb type changes). Created on first use
// (s_instance 0x0030ACC0); CNP3::setup sets it up ("CNP3::setup():  Failed to
// setup ReverbMan!"), the level scripts start / stop slots. Code: ReverbMan.cpp
// (0x000D8513-0x000D8EB3).
//
// Class name and base from RTTI (.?AVCReverbMan@@, base CHeapBase, vftable
// 0x00292298 with one slot, the vector deleting destructor 0x000D8E34). Not a
// CSingleton, but with the same create / getInstance / destroy statics. No
// strings: member names are descriptive. NP3.cpp sees this class through a
// view named CNP3ReverbMan (NP3Views.h).
#pragma once
#include "NoisePilot3/unknown/NP3Slider.h"

// One priority slot (16 bytes).
struct SReverbManSlot {
    u32 m_free;      // 0x00 1 = not started (set up to 1, cleared by start(), set by stop())
    s32 m_type;      // 0x04 reverb type 0..6, -1 = none
    f32 m_wetness;   // 0x08 [0, 1]
    s32 m_time;      // 0x0C fade time (15 after setup)
};

#define NP3_REVERB_SLOTS 8

class CReverbMan : public CHeapBase {
public:
    // m_state.
    enum {
        STATE_DISABLED = 0,
        STATE_ENABLED = 1,   // the reverb is on: start() / stop() drive it
        STATE_LOCKED = 2,    // setIsEnabled() refuses (nothing in this unit sets it)
    };

    CReverbMan();                                            // 0x000D8513
    virtual ~CReverbMan();                                   // 0x000D8CB6 (slot 0: 0x000D8E34)
    // `delete` / `delete[]` (vftable slot 0; compiler-generated, written out).
    void* vectorDeletingDestructor(u32 flags);               // 0x000D8E34

    static BOOL destroy();                                   // 0x000D8594
    static BOOL create();                                    // 0x000D8E82
    static CReverbMan* getInstance();                        // 0x000D8EA9 (create, then the instance)

    BOOL update();                                           // 0x000D85AF
    BOOL start(s32 priority, s32 type, f32 wetness, s32 time);   // 0x000D86CF
    BOOL stop(s32 priority);                                 // 0x000D899E
    BOOL setIsEnabled(BOOL enabled, BOOL reset);             // 0x000D8BD5 (counted; NP3Views.h: setIsPaused)
    BOOL shutdown();                                         // 0x000D8C87
    BOOL setup();                                            // 0x000D8D0F

    u32 m_isSetup;                           // 0x04
    s32 m_state;                             // 0x08 STATE_*
    s32 m_enableCount;                       // 0x0C
    SReverbManSlot m_slots[NP3_REVERB_SLOTS];   // 0x10
    s32 m_current;                           // 0x90 slot driving the reverb, -1 = none
    CNP3Slider m_wetness;                    // 0x94
    CNP3Slider m_level;                      // 0xB4 dips to 0 while the type changes

    static CReverbMan* s_instance;           // 0x0030ACC0
};
PON_SIZE(SReverbManSlot, 0x10);
PON_SIZE(CReverbMan, 0xD4);
PON_OFFSET(CReverbMan, m_current, 0x90);
PON_OFFSET(CReverbMan, m_wetness, 0x94);
