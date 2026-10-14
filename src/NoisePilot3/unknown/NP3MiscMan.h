// NP3MiscMan.h - CNP3MiscMan (a CSingleton, 0x0030ACA0) and its sound modes
// (CNP3SoundMode): looping ambience modes made of an intro, a loop and an
// outro sound, faded with a gain slider ("common\misc\SoundModes.bin").
//
// Class names from RTTI (CNP3SoundMode vftable 0x0028E8FC, CSingleton<CNP3MiscMan>
// 0x0028E904, CNP3MiscMan 0x0028E90C); method names from the messages
// ("CNP3SoundMode::update()", "CNP3MiscMan::activateSoundMode()", ...), others
// descriptive. Code: NP3MiscMan.cpp (0x000D223C-0x000D2ABA; file name after the
// class, a hypothesis).
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"
#include "NoisePilot3/unknown/Singleton.h"

// The gain slider (its class lies in a later file's range; a view): 0x20
// bytes, current value / target fade.
class CNP3Slider {
public:
    CNP3Slider();                                    // 0x000D821D
    ~CNP3Slider();                                   // 0x000D8319
    BOOL shutdown();                                 // 0x000D8253
    BOOL setup(f32 value, s32 a2);                   // 0x000D8339
    BOOL update(f32 dt);                             // 0x000D826C
    x87 getValue();                                  // 0x000D82B6 (ST0)
    BOOL start(f32 from, f32 to, f32 time, s32 mode);    // 0x000D83B0 (fade from -> to)

    u8 m_00[8];
    s32 m_mode;      // 0x08 (passed back to start())
    u8 m_0C[0x18 - 0x0C];
    f32 m_value;     // 0x18
    f32 m_target;    // 0x1C
};
PON_SIZE(CNP3Slider, 0x20);

// One sound mode's record in SoundModes.bin (5 words).
struct NP3SoundModeRecord {
    u32 m_sounds[3];     // 0x00 intro, loop, outro (preset ids)
    s32 m_fadeInMs;      // 0x0C
    s32 m_fadeOutMs;     // 0x10
};

class CNP3SoundMode : public CHeapBase {
public:
    CNP3SoundMode();                         // 0x000D223C
    virtual ~CNP3SoundMode();                // slot 0 (0x000D29AE, vector deleting); 0x000D282A
    void* vectorDeletingDestructor(u32 flags);   // 0x000D29AE

    BOOL stopPart(u32 part);                 // 0x000D22E3
    BOOL update();                           // 0x000D2326
    BOOL onStarted(s32 part);                // 0x000D23AE
    static void callback(s32 event, s32 type, s32 index, u32 user1, u32 user2);   // 0x000D2420
    BOOL playPart(u32 part);                 // 0x000D2471
    BOOL activate();                         // 0x000D2608
    BOOL deactivate(BOOL all);               // 0x000D264C
    BOOL shutdown();                         // 0x000D2791
    BOOL setup(u32 id);                      // 0x000D2871

    u32 m_isSetup;          // 0x04
    u32 m_id;               // 0x08 record index
    s32 m_handles[3];       // 0x0C playing intro / loop / outro (-1 = none)
    u32 m_activeCount;      // 0x18
    CNP3Slider m_gain;      // 0x1C
};
PON_SIZE(CNP3SoundMode, 0x3C);

class CNP3MiscMan;
template <> CSingleton<CNP3MiscMan>::CSingleton();   // 0x000D228A (destructor: inline, NP3MiscMan.cpp)

class CNP3MiscMan : public CSingleton<CNP3MiscMan> {
public:
    CNP3MiscMan();                                   // 0x000D22C3
    virtual ~CNP3MiscMan();                          // 0x000D28D1

    // The compiler's vector deleting destructor (slot 0), emitted in NP3.cpp's range.
    void* vectorDeletingDestructor(u32 flags);       // 0x000CAAD3

    BOOL updateSoundModes();                         // 0x000D2449
    BOOL update();                                   // 0x000D25E7
    BOOL activateSoundMode(u32 id);                  // 0x000D26FF
    BOOL deactivateSoundMode(u32 id, BOOL all);      // 0x000D2746
    BOOL shutdown();                                 // 0x000D27DA
    BOOL setup();                                    // 0x000D29F9

    u32 m_isSetup;                   // 0x04
    NP3SoundModeRecord* m_records;   // 0x08 SoundModes.bin (after its count)
    u32 m_numSoundModes;             // 0x0C
    CNP3SoundMode* m_soundModes;     // 0x10
};
PON_SIZE(CNP3MiscMan, 0x14);
