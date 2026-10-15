// AudioManBack.h - CAudioManBack, the audio manager's back end (worker side; a
// CSingleton, instance 0x0030ACD0): it owns the DirectSound object and the
// courier to the front end (CAudioManFront), creates the back-end bank
// (CAudioManBankBack), performance (CAudioManPerformanceBack) and disk manager
// (CDiskManBack) singletons, and turns the front end's packets into calls on
// them. Code: AudioManBack.cpp (0x000D8EB4-0x000DD4B4), with the CChain
// instances of the back-end classes (AudioManBackChains.h).
//
// Class name and base from RTTI (.?AVCAudioManBack@@, base
// CSingleton<CAudioManBack>, vftable 0x002922A8: one slot, the vector deleting
// destructor 0x000DF133 emitted in CAudioManPerformanceBack's range). Method
// names from the messages (receivePackets, downloadDSPImage, updateCourier,
// update, setup) or descriptive (shutdown, setIdle, clearIdle: as
// CDiskManBack's). The member offsets match AudioManBackViews.h (the back-end
// classes' view of this class).
#pragma once
#include "NoisePilot3/unknown/Courier.h"
#include "NoisePilot3/unknown/Singleton.h"

struct IDirectSound;

class CAudioManBack;
template <> CSingleton<CAudioManBack>::CSingleton();   // 0x000D8EB4 (destructor: inline, AudioManBack.cpp)

class CAudioManBack : public CSingleton<CAudioManBack> {
public:
    // The front end's packet types (CCourier) and the commands of each.
    enum {
        COMMAND_SYSTEM = 0,        // 0: (none), 1: set a source file name
        COMMAND_BANK = 1,          // CAudioManBankBack (waves, voices)
        COMMAND_PERFORMANCE = 2,   // CAudioManPerformanceBack (play states, listener, reverb)
        COMMAND_NOTIFY = 3,        // back end -> front end only
    };
    // The front end's AUDIOMAN version setup() expects.
    enum { VERSION = 0x6D };

    CAudioManBack();              // 0x000D923B
    virtual ~CAudioManBack();     // 0x000D9656

    // The compiler's vector deleting destructor (slot 0; emitted in
    // CAudioManPerformanceBack's range).
    void* vectorDeletingDestructor(u32 flags);   // 0x000DF133

    BOOL shutdown();                             // 0x000D9517
    BOOL receivePackets();                       // 0x000D96A3
    BOOL downloadDSPImage(const char* name);     // 0x000DA136
    // The performance pauses its play states while no packet arrived for
    // 200 ms (descriptive names, as CDiskManBack's idle flag).
    BOOL setIdle();                              // 0x000DA288
    BOOL clearIdle();                            // 0x000DA2AC
    BOOL updateCourier(BOOL send, BOOL receive); // 0x000DC0EA
    BOOL update();                               // 0x000DC658
    BOOL setup(u32 version, const char* source, u32 courierSize, u32 numWaves, u32 num3D, u32 numMono,
               u32 numStereo, u32 numSurround, u32 numPlayStates, const char* dspImage);   // 0x000DD2B7

    u32 m_isSetup;                 // 0x04
    u32 m_idle;                    // 0x08 see setIdle()
    u32 m_lastPacketTime;          // 0x0C clock of the last packet
    CCourier m_courier;            // 0x10 to / from the front end
    IDirectSound* m_directSound;   // 0x54
};
PON_SIZE(CAudioManBack, 0x58);
PON_OFFSET(CAudioManBack, m_courier, 0x10);
PON_OFFSET(CAudioManBack, m_directSound, 0x54);

PON_REF(0x0030ACD0, &CSingleton<CAudioManBack>::s_instance);
