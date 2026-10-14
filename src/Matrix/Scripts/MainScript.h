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

// ScriptSetup.cpp's camera track list ("camTrackList", 0x28 bytes, at 0x002EB6AC).
struct ScriptCamTrackList {
    void* m_00;                  // 0x00
    u8 m_04[0x10 - 0x04];
    LsZone* zone;                // 0x10: the player's zone it was built for
    u8 m_14[0x28 - 0x14];

    ScriptCamTrackList();        // 0x0002C341
    void Rebuild_0002C7F0();     // 0x0002C7F0
};
PON_REF(0x0002C7F0, &ScriptCamTrackList::Rebuild_0002C7F0);
extern ScriptCamTrackList* g_scriptCamTracks_002EB6AC;
PON_REF(0x002EB6AC, &g_scriptCamTracks_002EB6AC);

// The level lists (GamePointers +0x18C; 12-byte records, ScriptSetup.cpp).
struct LsLevelEntry {            // 0x34 bytes
    u8 m_00[4];
    s32 resource;                // 0x04: preloaded when >= 0
    s32 resource2;               // 0x08: preloaded when > 0
    u8 m_0C[0x34 - 0x0C];
};
struct LsLevelList {             // 12 bytes
    u8 m_00[8];
    LsLevelEntry* entries;       // 0x08
};
