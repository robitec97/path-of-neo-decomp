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
