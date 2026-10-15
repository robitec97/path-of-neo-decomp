// NP3MixMan.h - CNP3MixMan (CSingleton<CNP3MixMan>::s_instance 0x002EA6DC,
// 0x2230 bytes) and its programs (CNP3MixManProgram): mixing snapshots that
// attenuate the 32 buses; the active program of each of 8 priority levels,
// the highest active level wins; gains are faded with one slider per bus
// ("common\Sound\MixManData").
//
// Class names from RTTI (CNP3MixManProgram vftable 0x0028ED10,
// CSingleton<CNP3MixMan> 0x0028ED98, CNP3MixMan 0x0028EDE0); method names from
// the messages ("CNP3MixMan::getIsProgramActive()", "figureGroupMixingGains",
// "startProgram", "loadData", "setup"); others descriptive. Code:
// NP3MixMan.cpp (0x000D2ABB-0x000D3453; file name after the class, a hypothesis).
#pragma once
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/Chain.h"
#include "NoisePilot3/unknown/NP3MiscMan.h"
#include "NoisePilot3/unknown/NP3Slider.h"

#define NP3_MIXMAN_PROGRAMS 0x60
#define NP3_MIXMAN_BUSES 0x20
#define NP3_MIXMAN_LEVELS 8

// A program: per-bus attenuation (hundredths of a dB, 0..8000, in the low 13
// bits) and flags (bit 13 "mute", bit 14 "unless music", bit 15 "keep the
// lower level's mix"; names descriptive), its fade-out / fade-in times and its
// priority level.
class CNP3MixManProgram {
public:
    CNP3MixManProgram();                                                    // 0x000D3139
    // Inline: the vector deleting destructor (slot 0, 0x000D2E8A) inlines it;
    // the out-of-line copy (0x000D2B09, a generated function) is what the eh
    // vector iterators get. The empty statement keeps clang's vptr store.
    __attribute__((used)) virtual ~CNP3MixManProgram() { ; }
    virtual CNP3MixManProgram& operator=(const CNP3MixManProgram& other);   // slot 1, 0x000D2B10

    x87 getAttenuationDb(u32 bus);                   // 0x000D2ABB (ST0)
    x87 getBusGain(u32 bus);                         // 0x000D2ADD (ST0)
    BOOL set(const u32* record);                     // 0x000D2B3B
    BOOL getHasMusicFlag();                          // 0x000D2B62 (name descriptive)
    BOOL setAttenuation(u32 bus, s32 value);         // 0x000D2E55
    BOOL reset();                                    // 0x000D2EA7

    NP3_CLASS_OPERATORS

    union {
        u32 m_header;            // 0x04
        struct {
            u32 m_fadeOut : 8;   // 0x04
            u32 m_fadeIn : 8;    // 0x05
            u32 m_level : 16;    // 0x06 priority level 0..7 (0xFFFF = none)
        };
    };
    u16 m_buses[NP3_MIXMAN_BUSES];   // 0x08
};

class CNP3MixMan;
template <> CSingleton<CNP3MixMan>::CSingleton();   // 0x000D2E1C (destructor: inline, NP3MixMan.cpp)

class CNP3MixMan : public CSingleton<CNP3MixMan> {
public:
    CNP3MixMan();                                                   // 0x000D314B
    virtual ~CNP3MixMan();                                          // 0x000D3243

    s32 getActiveProgram();                                         // 0x000D2AF3
    BOOL getIsProgramActive(u32 program, BOOL* out);                // 0x000D2B7D
    BOOL applyProgram(u32 fade, BOOL keepAbove);                    // 0x000D2BC2 (name descriptive)
    BOOL figureGroupMixingGains();                                  // 0x000D2D39
    BOOL update(f32 dt);                                            // 0x000D2EFC
    BOOL startProgram(u32 program, s32 fade, BOOL a3);              // 0x000D2F39
    BOOL stopProgram(u32 program, s32 fade, BOOL a3);               // 0x000D2FB5 (name descriptive)
    BOOL stopLevel(s32 level, s32 fade, BOOL a3);                   // 0x000D3097 (name descriptive)
    BOOL unloadData(s32 fade);                                      // 0x000D30EF (name descriptive)
    BOOL shutdown();                                                // 0x000D31F0
    BOOL loadData(s32 fade);                                        // 0x000D32B6
    BOOL setup();                                                   // 0x000D33C4
    // A header inline ("CNP3MixMan::getGroupMixingGain()"); the linker kept the
    // copy emitted in CIMS's file (IMS.cpp).
    BOOL getGroupMixingGain(u32 group, f32* out);                   // 0x000C78E3

    // The member arrays are constructed / destroyed with MSVC's eh vector
    // iterators (written out in the constructor and destructor), so they are
    // kept as raw storage here.
    CNP3MixManProgram* programs() { return (CNP3MixManProgram*)m_programData; }
    CNP3Slider* busGain() { return (CNP3Slider*)m_busGainData; }

    u32 m_isSetup;                                          // 0x004
    u32 m_dataLoaded;                                       // 0x008
    u32 m_groupBus[NP3_MIXMAN_PROGRAMS];                    // 0x00C bus of each group (0 = master only)
    f32 m_groupGain[NP3_MIXMAN_PROGRAMS];                   // 0x18C
    u8 m_programData[NP3_MIXMAN_PROGRAMS * 0x48];           // 0x30C CNP3MixManProgram[0x60]
    u8 m_busGainData[NP3_MIXMAN_BUSES * 0x20];              // 0x1E0C CNP3Slider[0x20]
    s32 m_levelProgram[NP3_MIXMAN_LEVELS];                  // 0x220C -1 = none
    s32 m_topLevel;                                         // 0x222C -1 = none
};
PON_SIZE(CNP3MixManProgram, 0x48);
PON_SIZE(CNP3MixMan, 0x2230);
PON_OFFSET(CNP3MixMan, m_programData, 0x30C);
PON_OFFSET(CNP3MixMan, m_busGainData, 0x1E0C);
PON_OFFSET(CNP3MixMan, m_levelProgram, 0x220C);
