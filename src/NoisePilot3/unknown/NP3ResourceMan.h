// NP3ResourceMan.h - CNP3ResourceMan, NoisePilot3's loader of "local WADs"
// (preset sets loaded per level, CNP3::loadWADLocal): a CSingleton holding a
// list of requests (CNP3ResourceManRequest). Code: NP3ResourceMan.cpp
// (0x000D591D-0x000D5CE3; its vector deleting destructor 0x000CAB1E and
// creation are emitted in NP3.cpp's range).
//
// Class names and bases from RTTI (CNP3ResourceMan: base
// CSingleton<CNP3ResourceMan>, vftable 0x002906B8; CSingleton<CNP3ResourceMan>:
// vftable 0x002905B4). Method names from the "CNP3ResourceMan::<name>()"
// messages; NP3Views.h (NP3.cpp's view) calls requestUnload "unload",
// requestUnloadAll "release", setRequestCallback "setCallback" and requestLoad
// "load" (both spellings bind the same addresses).
#pragma once
#include "NoisePilot3/unknown/NP3ResourceManRequest.h"
#include "NoisePilot3/unknown/Singleton.h"

class CNP3ResourceMan : public CSingleton<CNP3ResourceMan> {
public:
    CNP3ResourceMan();               // 0x000D5BD5
    virtual ~CNP3ResourceMan();      // 0x000D5BF7

    BOOL requestUnload(s32 handle);                                            // 0x000D591D
    BOOL setRequestCallback(s32 handle, NP3ResourceCallback callback, u32 user1, u32 user2);   // 0x000D596C
    BOOL removeRequest(s32 handle);                                            // 0x000D59B5
    BOOL addRequest(const CNP3ResourceManRequest* request, s32* outHandle);    // 0x000D5A2B
    BOOL requestUnloadAll(s32 except);                                         // 0x000D5AA1
    BOOL updateRequests();                                                     // 0x000D5AF1
    BOOL update();                                                             // 0x000D5B59
    BOOL shutdown();                                                           // 0x000D5B7A
    BOOL setup(u32 budget);                                                    // 0x000D5C4A
    BOOL requestLoad(const char* name, NP3ResourceCallback callback, u32 user1, u32 user2, s32* outHandle);   // 0x000D5CE3

    u32 m_isSetup;                                // 0x04
    CChain<CNP3ResourceManRequest> m_requests;    // 0x08
    u32 m_budget;                                 // 0x3C setup argument, -1 = none (name descriptive)
};
PON_SIZE(CNP3ResourceMan, 0x40);
PON_OFFSET(CNP3ResourceMan, m_requests, 0x08);
