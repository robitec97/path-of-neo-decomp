// MainScript.h - functions of Matrix\Scripts\MainScript.cpp (0x0002359A-0x00027564)
// that the character scripts (src/unknown/CharacterScripts.cpp) and the script
// set-up file (src/unknown/ScriptSetup.cpp) call. Names descriptive.
#pragma once
#include "unknown/LevelScript.h"

// The level's actor script getter (dispatch on GamePointers +0x120 / +0x124):
// calls the level's getter with (game, actor, state, &callback, state->brain->+0xB8)
// and returns the callback (NULL: none).
LsScriptFn Script_GetActorScript(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000245C3, &Script_GetActorScript);

// ScriptSetup.cpp's camera track list ("camTrackList", 0x28 bytes, at 0x002EB6AC):
// the camera track triggers (kind 0x23) of the player's zone.
struct ScriptTriggerNode {       // 8 bytes ("cameraTrackTrigger" / "bulletAttractor")
    LsTrigger* trigger;          // 0x00
    ScriptTriggerNode* next;     // 0x04
};
struct ScriptCamTrackList {
    ScriptTriggerNode* head;     // 0x00
    s32 count;                   // 0x04
    void* path;                  // 0x08: the camera path in use (level +0xA0, 0xE0-byte records)
    u8 m_0C;                     // 0x0C: release the camera at the next fired trigger
    u8 m_0D[0x10 - 0x0D];
    LsZone* zone;                // 0x10: the player's zone it was built for
    u8 active;                   // 0x14: the track camera runs
    u8 m_15[0x18 - 0x15];
    f32 heading;                 // 0x18: 5000 until set from the view
    s32 m_1C;                    // 0x1C
    s32 m_20;                    // 0x20
    s32 m_24;                    // 0x24

    ScriptCamTrackList();        // 0x0002C341
    void Clear_0002C37F();
    u8 Add_0002C3DF(LsTrigger* trigger);
    u8 Update_0002C458(LsActor* actor);
    void Rebuild_0002C7F0();     // 0x0002C7F0
};
PON_SIZE(ScriptCamTrackList, 0x28);
PON_REF(0x0002C7F0, &ScriptCamTrackList::Rebuild_0002C7F0);
extern ScriptCamTrackList* g_scriptCamTracks_002EB6AC;
PON_REF(0x002EB6AC, &g_scriptCamTracks_002EB6AC);

// The level lists (GamePointers +0x18C; 12-byte records, ScriptSetup.cpp).
struct LsLevelEntry;
typedef void (*LsLevelEntryFn)(LsLevelEntry* entry, s32 a2, s32 list, s32 index);
struct LsLevelEntry {            // 0x34 bytes ("LoadPointList")
    s32 m_00;                    // 0x00: 0 (4 for the flying levels, 0x00028BE7)
    s32 resource;                // 0x04: preloaded when >= 0
    s32 resource2;               // 0x08: preloaded when > 0
    const char* name;            // 0x0C: "Scott B Test", ...
    const char* file;            // 0x10: "levels\ScottB_Test.3d2", ...
    const char* wad;             // 0x14: "TESTWAD", "B5_Lobby", ...
    u8 m_18;                     // 0x18
    u8 m_19[0x1C - 0x19];
    const char* packs;           // 0x1C: "core,shooting,..." (animation / resource packs, hypothesis)
    const char* m_20;            // 0x20: "" for every level
    s32 m_24;                    // 0x24
    LsLevelEntryFn fn;           // 0x28: called once with (entry, 0, list, index)
    u16 m_2C;                    // 0x2C: bits 4-9 the index in the list, bits 10-15 the list
    u8 m_2E[0x34 - 0x2E];
};
struct LsLevelList {             // 12 bytes ("LevelList")
    s32 count;                   // 0x00
    const char* name;            // 0x04: "Matrix3 Test Levels", "AI Testing Grounds", ...
    LsLevelEntry* entries;       // 0x08
};
