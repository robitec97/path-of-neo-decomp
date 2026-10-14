// AIHeader.cpp - helpers of the actor AI: barks (dialog lines by event and
// voice), the "aiheader" object's methods (targets, weapons, grenades, aim,
// head tracking, combos, hide nodes) and small vector helpers (functions
// 0x00082F37-0x00089B8A, between the controller-scheme file and
// Matrix\Shared\AI\SX2AI.cpp). See AIHeader.h and docs/findings/AIHeader.md.
//
// File: name and directory are hypotheses. The name follows the allocation
// tag of the 0x360-byte object at actor+0x16C ("aiheader", allocated by
// SX2AI.cpp's 0x00089B8B), whose methods most of these functions are. The
// start is the 4-byte gap before the bark tables (.rdata 0x00285F50); the end is
// SX2AI.cpp's creator. Whether this code is SX2AI.cpp's own first part is open
// (its .rdata, .data and .bss continue without a visible gap into SX2AI.cpp's).
#include "AIHeader.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

// ---- externals ---------------------------------------------------------------------------

s32 AI_RandomRange_0004BDF5(s32 lo, s32 hi);     // lo + rand() % (hi - lo)
PON_REF(0x0004BDF5, &AI_RandomRange_0004BDF5);
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);   // returned in ST0
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);

// The dialog manager (Matrix\Shared\Dialog\DialogMan.cpp, singleton 0x0030FDE4).
struct AIDialogMan {
    static AIDialogMan* GetInstance_00149747();
    // Plays line `line` of voice `voice` for the actor; 1 when it plays.
    s32 Shout_00149CD3(AIActor* actor, s32 voice, s32 line, s32 a4, f32 volume);
};
PON_REF(0x00149747, &AIDialogMan::GetInstance_00149747);
PON_REF(0x00149CD3, &AIDialogMan::Shout_00149CD3);

PON_REF(0x000AF095, &AIActor::IsCrouched_000AF095);
PON_REF(0x0009BF82, &AIBrain::ClearFlags_0009BF82);
PON_REF(0x00097D02, &AIBrain::Event_00097D02);
PON_REF(0x0009CE1E, &AIGroupAll::Add_0009CE1E);
PON_REF(0x00049DAC, &Actor_WeaponCheck_00049DAC);
PON_REF(0x00049E0D, &Actor_HasCategory13Weapon_00049E0D);
PON_REF(0x00021E6B, &Stat_00021E6B);
PON_REF(0x0009DD30, &Reach_0009DD30);
PON_REF(0x0009DD9A, &Reach_0009DD9A);
PON_REF(0x000AF083, &AIActor::IsPlayer_000AF083);
PON_REF(0x000AF4C3, &AIActor::Action_000AF4C3);
PON_REF(0x000629AD, &AIBrain::SetFlags_000629AD);
PON_REF(0x000996C9, &AIBrain::CanChangeAim_000996C9);
PON_REF(0x0009C298, &AIBrain::Notify_0009C298);
PON_REF(0x0009C457, &AIBrainList::Add_0009C457);
PON_REF(0x0009C227, &AIBrainList::Find_0009C227);
PON_REF(0x0009E19E, &AISquad::Report_0009E19E);
PON_REF(0x000978C6, &AIBrain::SetSlot_000978C6);
PON_REF(0x00097888, &AIBrain::SetSlot_00097888);
PON_REF(0x00097945, &AIBrain::SetMove_00097945);
PON_REF(0x00098C1E, &AIBrain::TargetVector_00098C1E);
PON_REF(0x000691DA, &AIHeader::ExtendTime_000691DA);
PON_REF(0x00056CF8, &Vec3_LengthSq_00056CF8);
PON_REF(0x00049E2C, &Actor_WeaponCheck_00049E2C);
PON_REF(0x000A2980, &PathNext_000A2980);
PON_REF(0x0009C34F, &AIBrain::Knows_0009C34F);
PON_REF(0x0009C2D5, &AIBrain::IsHostile_0009C2D5);
PON_REF(0x0009D177, &AIGroupAll::Next_0009D177);
PON_REF(0x00017DEF, &AI_WrapDegrees_00017DEF);
PON_REF(0x000978F3, &AIBrain::Queue_000978F3);
PON_REF(0x0009A12C, &AIBrain::Action_0009A12C);
PON_REF(0x0009CBDB, &AIGroupAll::Fn_0009CBDB);
PON_REF(0x00059611, &Vec3_IsZero_00059611);
PON_REF(0x00019E36, &AI_Vec3Length_00019E36);
PON_REF(0x0004BE19, &AI_RandomFloat_0004BE19);
PON_REF(0x00047263, &AI_Sweep_00047263);
PON_REF(0x00023ECD, &AI_DebugDraw_00023ECD);
PON_REF(0x000977F3, &Route_000977F3);
PON_REF(0x000966E3, &RouteTo_000966E3);
PON_REF(0x000965E2, &RouteStart_000965E2);
PON_REF(0x002EEC5C, &g_aiViewport_002EEC5C);
PON_REF(0x002EECA4, &g_aiFrameTime_002EECA4);
PON_REF(0x0002276B, &AI_EyeHeight_0002276B);
PON_REF(0x00027528, &AI_Atan2_00027528);
PON_REF(0x002CF220, &g_aiPlayer_002CF220);
PON_REF(0x000A548B, &AI_Event_000A548B);
PON_REF(0x0009AA64, &AIBrain::Event_0009AA64);
PON_REF(0x0009C524, &AIBrainList::Add_0009C524);
PON_REF(0x0009C547, &AIBrainList::Add_0009C547);
PON_REF(0x00098C7F, &AIBrain::Accepts_00098C7F);
PON_REF(0x00097F0C, &AIBrain::Reachable_00097F0C);
PON_REF(0x00097BA6, &AIBrain::HasAction_00097BA6);
PON_REF(0x0009A013, &AIBrain::StartAction_0009A013);
PON_REF(0x00099FC7, &AIBrain::GoTo_00099FC7);
PON_REF(0x00097B2A, &AIBrain::Fn_00097B2A);
PON_REF(0x0005C200, &AIFightAI::SetFightMessage_0005C200);
PON_REF(0x000AF374, &AIActor::HasGun_000AF374);
PON_REF(0x000496D5, &Weapon_IsGrenade_000496D5);
PON_REF(0x000ABA5E, &AI_NextPickup_000ABA5E);
PON_REF(0x00099AEB, &AIBrain::EnqueueAt_00099AEB);
PON_REF(0x000962E8, &AI_FindCover_000962E8);
PON_REF(0x0009C201, &AIBrainList::Remembers_0009C201);
PON_REF(0x00098BC5, &AIBrain::Sees_00098BC5);
PON_REF(0x00022DA9, &AI_FlatFacing_00022DA9);
PON_REF(0x00084C9A, &AI_ChooseLook_00084C9A);
PON_REF(0x0009D52B, &AIGroupAll::RemoveHeader_0009D52B);
PON_REF(0x0009D42B, &AIGroupAll::RemoveBrain_0009D42B);

// ---- data -------------------------------------------------------------------------------------
// .data 0x002D0810-0x002D088F: tunables first (definition order), then the
// statics of the functions in address order (the order continues into
// SX2AI.cpp's functions: 0x002D0890 0x0008A059, 0x002D08A4 0x0008AAE7, ...).
// 0x002D0840-0x002D0854 are read only by SX2AI.cpp's 0x0008E8C0 and are left
// to that file; 0x002D0820, 0x002D083C and 0x002D084C are not referenced.
PON_DATA(0x002D0810) f32 g_ai_2D0810 = 55.0f;            // 0x000869BA, 0x0008AAE7
PON_DATA(0x002D0814) f32 g_aiHeader318Default = 240.0f;  // header+0x318 (FightAI.cpp: brain318Default)
PON_DATA(0x002D0818) s32 g_aiNextGrenadeTime = 100;      // level time of the next grenade throw
PON_DATA(0x002D081C) f32 g_aiCloseDistance = 230.0f;     // DampSpeed: closer than this, speed 1
PON_DATA(0x002D0820) f32 g_aiUnused820 = 450.0f;
PON_DATA(0x002D0824) f32 g_ai_2D0824 = 50.0f;            // 0x00087F09
PON_DATA(0x002D0828) f32 g_ai_2D0828 = 150.0f;           // 0x00087F09
PON_DATA(0x002D082C) f32 g_aiDefaultRange = 800.0f;      // WeaponRange without weapon stats
PON_DATA(0x002D0830) f32 g_ai_2D0830 = 270.0f;           // 0x00087F09
PON_DATA(0x002D0834) f32 g_ai_2D0834 = 10.0f;            // 0x00087F09
PON_DATA(0x002D0838) f32 g_ai_2D0838 = 35.0f;            // 0x00087F09
PON_DATA(0x002D0858) f32 g_aiMeleeVortexInit = 490.0f;   // FightAI.cpp: melee vortex default
PON_DATA(0x002D085C) f32 g_aiMeleeVortex = 490.0f;       // set by RIM GLOBAL command 0x44
PON_DATA(0x002D0860) f32 g_aiTurnScale = 120.0f;         // SetTurn: degrees per unit of turn rate
PON_DATA(0x002D0864) f32 g_aiWalkDistance = 150.0f;      // ChooseSpeed
PON_DATA(0x002D0868) f32 g_aiRunDistance = 300.0f;       // ChooseSpeed
PON_DATA(0x002D086C) f32 g_aiFatigueWalk = 10.0f;        // DampSpeed
PON_DATA(0x002D0870) f32 g_aiFatigueRun = 60.0f;         // DampSpeed
PON_DATA(0x002D0874) f32 g_aiFatigueRate = 0.4f;         // DampSpeed (1 while the brain blocks it)
PON_DATA(0x002D0878) f32 g_aiThrowBack = 55.0f;          // AI_GrenadeAllowed: throw start behind the thrower
PON_DATA(0x002D087C) s32 g_aiThrowWait = 52;             // AI_ThrowTimingOk
PON_DATA(0x002D0880) f32 g_aiFleeLimit = -100.0f;        // ShouldFlee
PON_DATA(0x002D0884) f32 g_aiFleeSquadLoss = 0.25f;
PON_DATA(0x002D0888) f32 g_aiFleeTargetLoss = 0.5f;
PON_DATA(0x002D088C) f32 g_aiFleeOwnLoss = 2.0f;

// .bss of this file, in address order (statics of the functions; the order
// continues into SX2AI.cpp's: 0x002FBE40 0x0008D3C5, 0x002FBE44 0x0009042C, ...).
PON_DATA(0x002FBE28) u32 g_reactDelayTimesCount;        // records of ReactDelayTimes.bin (SX2Game.cpp loads it)
PON_DATA(0x002FBE2C) AIReactDelay* g_reactDelayTimes;    // its records
PON_DATA(0x002FBE34) void* g_aiUpdateBrain;              // set by SX2AI.cpp's update (brain +0x94), cleared by BeginUpdate
PON_DATA(0x002FBE3C) s16 g_aiTurnScheme;                // SetTurn: 0 or 1
PON_DATA(0x002FBE3E) u8 g_aiGrenadeCheckTarget;         // AI_GrenadeAllowed: spare recently engaged targets
// After the AI group object 0x002FBEA8 (not defined here).
PON_DATA(0x002FBF5C) s32 g_aiFleeAlways;                // ShouldFlee: courage flags above 0 do not stop fleeing
PON_DATA(0x002FBF98) AITeamEntry* g_aiCoverNode;        // OnHit: the last cover node handed out

// ---- the bark tables (.rdata 0x00285F50-0x002874BF) ------------------------------------------

// Dialog line per event and voice set (0x2C: any set); column 2 is used by a
// lone actor, column 3 by one whose group has more than one member.
struct AIBarkLine {
    s32 event;
    s32 voiceSet;
    s32 lineAlone;              // column 2
    s32 lineInGroup;            // column 3
};
PON_SIZE(AIBarkLine, 0x10);
PON_RDATA(0x00285F50) const AIBarkLine g_aiBarkLines[177] = {
    {0, 0x2C, 0, 0}, {1, 0x2C, 2, 1}, {2, 0x2C, 3, 3}, {3, 0x2C, 5, 4}, {4, 0x2C, 34, 34}, {5, 0x2C, 34, 34},
    {6, 0x2C, 35, 35}, {7, 0x2C, 37, 36}, {8, 0x2C, 38, 38}, {9, 0x2C, 39, 39}, {10, 0x2C, 42, 40}, {11, 0x2C, 43, 43},
    {12, 0x2C, 44, 44}, {13, 0x2C, 46, 45}, {14, 0x2C, 48, 47}, {15, 0x2C, 48, 47}, {16, 0x2C, 49, 49}, {17, 0x2C, 49, 49},
    {18, 0x2C, 50, 50}, {19, 0x2C, 51, 51}, {20, 0x2C, 52, 52}, {21, 0x2C, 54, 53}, {22, 0x2C, 54, 53}, {23, 0x2C, 56, 55},
    {24, 0x2C, 57, 57}, {25, 0x2C, 59, 58}, {26, 0x2C, 59, 58}, {27, 0x2C, 60, 60}, {28, 0x2C, 61, 61}, {29, 0x2C, 62, 62},
    {30, 0x2C, 63, 63}, {31, 0x2C, 64, 64}, {32, 0x2C, 65, 65}, {33, 0x2C, 66, 66}, {34, 0x2C, 67, 67}, {35, 0x2C, 68, 68},
    {36, 0x2C, 69, 69}, {37, 0x2C, 70, 70}, {38, 0x2C, 71, 71}, {39, 0x2C, 72, 72}, {40, 0x2C, 73, 73}, {41, 0x2C, 74, 74},
    {42, 0x2C, 75, 75}, {43, 0x2C, 76, 76}, {44, 0x2C, 78, 78}, {45, 0x2C, 79, 79}, {46, 0x2C, 81, 80}, {47, 0x2C, 83, 82},
    {48, 0x2C, 84, 84}, {49, 0x2C, 86, 85}, {50, 0x2C, 87, 87}, {51, 0x2C, 89, 88}, {52, 0x2C, 103, 103}, {53, 0x2C, 104, 104},
    {54, 0x2C, 105, 105}, {55, 0x2C, 106, 106}, {56, 0x2C, 107, 107}, {57, 0x2C, 108, 108}, {58, 0x2C, 109, 109}, {59, 0x2C, 110, 110},
    {60, 0x2C, 111, 111}, {61, 0x2C, 118, 118}, {62, 0x2C, 119, 119}, {63, 0x2C, 120, 120}, {64, 0x2C, 121, 121}, {65, 0x2C, 122, 122},
    {66, 0x2C, 123, 123}, {67, 0x2C, 124, 124}, {68, 0x2C, 125, 125}, {69, 0x2C, 126, 126}, {70, 0x2C, 127, 127}, {71, 0x2C, 128, 128},
    {72, 0x2C, 129, 129}, {73, 0x2C, 130, 130}, {74, 0x2C, 131, 131}, {75, 0x2C, 132, 132}, {76, 0x2C, 133, 133}, {77, 0x2C, 134, 134},
    {78, 0x2C, 135, 135}, {79, 0x2C, 136, 136}, {23, 15, 11, 11}, {47, 15, 14, 14}, {46, 15, 13, 13}, {48, 15, 15, 15},
    {51, 15, 15, 15}, {7, 15, 11, 11}, {43, 15, 12, 12}, {27, 15, 12, 12}, {18, 15, 13, 13}, {4, 15, 14, 14},
    {5, 15, 14, 14}, {8, 15, 14, 14}, {11, 15, 14, 14}, {14, 15, 14, 14}, {15, 15, 14, 14}, {16, 15, 14, 14},
    {17, 15, 14, 14}, {20, 15, 14, 14}, {25, 15, 14, 14}, {26, 15, 14, 14}, {30, 15, 14, 14}, {3, 15, 15, 15},
    {24, 15, 15, 15}, {44, 4, 18, 18}, {8, 4, 19, 19}, {9, 4, 20, 20}, {10, 4, 22, 21}, {11, 4, 23, 23},
    {13, 4, 24, 24}, {14, 4, 26, 25}, {18, 4, 27, 27}, {23, 4, 29, 28}, {24, 4, 30, 30}, {49, 4, 31, 31},
    {25, 4, 33, 32}, {26, 4, 33, 32}, {44, 5, 18, 18}, {8, 5, 19, 19}, {9, 5, 20, 20}, {10, 5, 22, 21},
    {11, 5, 23, 23}, {13, 5, 24, 24}, {14, 5, 26, 25}, {18, 5, 27, 27}, {23, 5, 29, 28}, {24, 5, 30, 30},
    {49, 5, 31, 31}, {25, 5, 33, 32}, {26, 5, 33, 32}, {80, 12, 41, 41}, {23, 9, 90, 90}, {7, 9, 90, 90},
    {44, 9, 91, 91}, {46, 9, 91, 91}, {47, 9, 91, 91}, {48, 9, 91, 91}, {51, 9, 92, 92}, {18, 9, 93, 93},
    {4, 9, 93, 93}, {5, 9, 92, 92}, {8, 9, 92, 92}, {11, 9, 92, 92}, {14, 9, 92, 92}, {15, 9, 92, 92},
    {16, 9, 92, 92}, {17, 9, 92, 92}, {20, 9, 92, 92}, {25, 9, 92, 92}, {26, 9, 92, 92}, {3, 9, 93, 93},
    {46, 9, 93, 93}, {24, 9, 93, 93}, {48, 9, 93, 93}, {23, 10, 94, 94}, {7, 10, 94, 94}, {44, 10, 95, 95},
    {46, 10, 95, 95}, {47, 10, 96, 96}, {48, 10, 97, 97}, {51, 10, 97, 97}, {18, 10, 95, 95}, {4, 10, 96, 96},
    {5, 10, 96, 96}, {8, 10, 96, 96}, {11, 10, 96, 96}, {14, 10, 96, 96}, {15, 10, 96, 96}, {16, 10, 96, 96},
    {17, 10, 96, 96}, {20, 10, 96, 96}, {25, 10, 96, 96}, {26, 10, 96, 96}, {3, 10, 97, 97}, {46, 10, 97, 97},
    {24, 10, 97, 97}, {48, 10, 97, 97}, {-1, -1, -1, -1},
};

// Voice set per actor type (actor+0x148).
struct AIVoiceSetOfType {
    s32 type;
    s32 voiceSet;
};
PON_RDATA(0x00286A60) const AIVoiceSetOfType g_aiVoiceSetOfType[152] = {
    {0xE, 11}, {0x118, 11}, {0x84, 11}, {0x10D, 11}, {0x26, 11}, {0x27, 11}, {0x172, 11}, {0x28, 11},
    {0x30, 11}, {0x41, 11}, {0xB3, 11}, {0x44, 11}, {0x45, 11}, {0x7A, 11}, {0x12A, 11}, {0x49, 11},
    {0x48, 11}, {0xA3, 11}, {0x78, 11}, {0xFE, 11}, {0x10E, 11}, {0x72, 17}, {0x79, 17}, {0x7C, 17},
    {0x7D, 17}, {0xA5, 17}, {0xA6, 17}, {0xA7, 17}, {0x4B, 17}, {0x2C, 16}, {0x82, 16}, {0xB5, 16},
    {0xB4, 16}, {0x9F, 16}, {0x120, 16}, {0xAD, 16}, {0x5, 36}, {0x7, 24}, {0x58, 21}, {0x85, 18},
    {0x9E, 19}, {0x59, 20}, {0x5A, 4}, {0x5B, 22}, {0x50, 23}, {0x86, 5}, {0x1, 30}, {0x8E, 30},
    {0x31, 31}, {0x32, 31}, {0x4C, 31}, {0x4D, 25}, {0x33, 25}, {0x36, 4}, {0x37, 4}, {0x65, 4},
    {0x66, 5}, {0x67, 4}, {0x68, 5}, {0x69, 4}, {0x6A, 5}, {0x6B, 4}, {0x6C, 5}, {0x6D, 4},
    {0x90, 43}, {0x70, 5}, {0x71, 4}, {0x54, 33}, {0x93, 26}, {0x94, 34}, {0x95, 34}, {0x96, 27},
    {0x97, 28}, {0x83, 35}, {0x4F, 5}, {0x5D, 32}, {0x98, 29}, {0x34, 12}, {0x129, 12}, {0x119, 12},
    {0x7B, 12}, {0x5F, 12}, {0x100, 12}, {0x46, 12}, {0x47, 12}, {0x4E, 37}, {0x51, 38}, {0x5E, 39},
    {0x3D, 40}, {0x74, 41}, {0x75, 42}, {0x0, 0}, {0x40, 0}, {0x42, 0}, {0x43, 0}, {0xD, 0},
    {0x77, 0}, {0x9D, 0}, {0x2F, 0}, {0xAC, 0}, {0x3B, 0}, {0x76, 0}, {0x99, 0}, {0x9A, 0},
    {0x11F, 0}, {0x9C, 0}, {0x35, 1}, {0x91, 1}, {0x92, 1}, {0x38, 1}, {0x39, 1}, {0xC, 8},
    {0x87, 8}, {0x53, 8}, {0x19, 8}, {0x1A, 8}, {0x55, 7}, {0xA0, 7}, {0x11A, 7}, {0x11B, 7},
    {0xD2, 7}, {0xD3, 7}, {0xD4, 7}, {0x88, 7}, {0x89, 7}, {0x8A, 7}, {0x8B, 7}, {0x8C, 7},
    {0x8D, 7}, {0x73, 6}, {0xA1, 6}, {0xA2, 6}, {0x3F, 14}, {0x107, 14}, {0x108, 14}, {0x60, 10},
    {0x61, 10}, {0x11D, 10}, {0x56, 10}, {0x62, 10}, {0x63, 10}, {0x52, 10}, {0x64, 10}, {0x6E, 9},
    {0x6F, 9}, {0x102, 9}, {0x106, 9}, {0x103, 9}, {0x101, 9}, {0xB8, 13}, {0x5C, 15}, {-1, -1},
};

// The voices of each set (-1: none).
PON_RDATA(0x00286F20) const s32 g_aiVoices[45][8] = {
    {49, 50, 51, 52, 53, 54, 55, 56},
    {20, 21, 22, 23, 24, 25, -1, -1},
    {0, 1, 2, -1, -1, -1, -1, -1},
    {59, 60, 61, -1, -1, -1, -1, -1},
    {10, 11, 12, 14, -1, -1, -1, -1},
    {15, 16, 17, 19, -1, -1, -1, -1},
    {65, 66, -1, -1, -1, -1, -1, -1},
    {62, 63, 64, -1, -1, -1, -1, -1},
    {26, 27, 28, -1, -1, -1, -1, -1},
    {32, 33, -1, -1, -1, -1, -1, -1},
    {35, 36, -1, -1, -1, -1, -1, -1},
    {38, -1, -1, -1, -1, -1, -1, -1},
    {3, -1, -1, -1, -1, -1, -1, -1},
    {9, -1, -1, -1, -1, -1, -1, -1},
    {8, -1, -1, -1, -1, -1, -1, -1},
    {5, -1, -1, -1, -1, -1, -1, -1},
    {58, -1, -1, -1, -1, -1, -1, -1},
    {37, -1, -1, -1, -1, -1, -1, -1},
    {6, -1, -1, -1, -1, -1, -1, -1},
    {57, -1, -1, -1, -1, -1, -1, -1},
    {7, -1, -1, -1, -1, -1, -1, -1},
    {39, -1, -1, -1, -1, -1, -1, -1},
    {31, -1, -1, -1, -1, -1, -1, -1},
    {47, -1, -1, -1, -1, -1, -1, -1},
    {34, -1, -1, -1, -1, -1, -1, -1},
    {15, 16, 17, 18, 19, -1, -1, -1},
    {46, -1, -1, -1, -1, -1, -1, -1},
    {42, -1, -1, -1, -1, -1, -1, -1},
    {44, -1, -1, -1, -1, -1, -1, -1},
    {14, -1, -1, -1, -1, -1, -1, -1},
    {14, -1, -1, -1, -1, -1, -1, -1},
    {10, 11, 12, 13, 14, -1, -1, -1},
    {40, -1, -1, -1, -1, -1, -1, -1},
    {48, -1, -1, -1, -1, -1, -1, -1},
    {45, -1, -1, -1, -1, -1, -1, -1},
    {41, -1, -1, -1, -1, -1, -1, -1},
    {48, -1, -1, -1, -1, -1, -1, -1},
    {0, -1, -1, -1, -1, -1, -1, -1},
    {1, -1, -1, -1, -1, -1, -1, -1},
    {2, -1, -1, -1, -1, -1, -1, -1},
    {59, -1, -1, -1, -1, -1, -1, -1},
    {60, -1, -1, -1, -1, -1, -1, -1},
    {61, -1, -1, -1, -1, -1, -1, -1},
    {29, 30, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1},
};

// ==== barks ======================================================================================

// Which column of the bark table the actor uses: 3 when its group (or squad)
// has more than one member, else 2. /GL: callers keep EDX across the call.
// PON_FIXTURE bark: poke=0x4000016C:{0x40100000|0x40100000|0x40100000|0} poke=0x4010005C:{0x40200000|0x40200000|0}
// PON_FIXTURE bark: poke=0x4020009C:{0x40300000|0x40300000|0} poke=0x40200098:{3|1|3|0}
// PON_FIXTURE bark: poke=0x4030009C:{1|2|0|5} poke=0x4020027C:{0x40400000|0|0x40400000} poke=0x4040029C:{2|1|7}
// PON_TEST: args=0x40000000 ret=int seeds=128 use=bark
PON_FUNC(0x00082F37) s32 AI_BarkColumn(AIActor* actor) {
    AIBrain* brain = actor->header != NULL ? actor->header->brain : NULL;
    if (brain != NULL && brain->group != NULL) {
        if (brain->m_98 == 3)
            return (brain->group->count > 1) + 2;
        if (brain->squad != NULL)
            return (brain->squad->count > 1) + 2;
    }
    return 2;
}

// The dialog line for `event`: the actor's own voice set first (only sets 4,
// 5, 9, 10, 12 and 15 have their own lines), else the lines of every set.
// PON_TEST: args=0x40000000,{0|1|10|33|44|58|62|200|-1} ret=int seeds=256 use=bark execute=0x00082F37
// PON_TEST: poke=0x400004A4:{15|4|5|12|9|10|0|11|3|16}
PON_FUNC(0x00082F8D) s32 AI_BarkLine(AIActor* actor, s32 event) {
    s32 line = -1;
    s32 column = AI_BarkColumn(actor);
    s32 voiceSet = actor->voiceSet;
    if (voiceSet == 15 || voiceSet == 4 || voiceSet == 5 || voiceSet == 12 || voiceSet == 9 || voiceSet == 10) {
        for (s32 i = 0; g_aiBarkLines[i].event != -1; i++) {
            if (g_aiBarkLines[i].event == event && g_aiBarkLines[i].voiceSet == voiceSet) {
                line = ((const s32*)&g_aiBarkLines[i])[column];
                if (line != -1)
                    return line;
                break;
            }
        }
    }
    for (s32 i = 0; g_aiBarkLines[i].event != -1; i++)
        if (g_aiBarkLines[i].event == event && g_aiBarkLines[i].voiceSet == 0x2C)
            return ((const s32*)&g_aiBarkLines[i])[column];
    return line;
}

// Whether the actor must still wait before barking `event` again: the wait is
// drawn from ReactDelayTimes.bin (SX2Game.cpp loads it; record `event`, lo/hi by
// column) and compared with the actor's bark timer; the player never waits.
// PON_FIXTURE delay: poke=0x002FBE2C:0x40500000 poke=0x40500000:{5|0|9|9} poke=0x40500004:{30|0|4|9}
// PON_FIXTURE delay: poke=0x40500008:{7|0|7} poke=0x4050000C:{8|0|2} poke=0x40500010:{0|1|20} poke=0x40500014:{0|0|60}
// PON_FIXTURE delay: poke=0x40500018:{0|3} poke=0x4050001C:{0|2}
// PON_FIXTURE delay: poke=0x002EEC54:0x40600000 poke=0x40600144:{0|0x40000000|0}
// PON_FIXTURE delay: poke=0x400004AC:{0|4|10|40|0xFFFFFFFF} stub=0x0004BDF5:{3|0|25|9}
// PON_TEST: args=0x40000000,{0|1} ret=bool seeds=256 use=bark use=delay execute=0x00082F37
PON_FUNC(0x0008302D) bool AI_BarkWaiting(AIActor* actor, s32 event) {
    const AIReactDelay* delay = &g_reactDelayTimes[event];
    u32 wait, hi;
    if (AI_BarkColumn(actor) == 2) {
        wait = delay->lo2;
        hi = delay->hi2;
    } else {
        wait = delay->lo3;
        hi = delay->hi3;
    }
    if (wait < hi)
        wait = AI_RandomRange_0004BDF5(wait, hi);
    if (actor == (AIActor*)g_gamePointers->playerActor)
        wait = 0;
    if (wait != 0 && actor->barkTime < wait) {
        actor->barkWaiting = 1;
        return true;
    }
    actor->barkTime = 0;
    actor->barkWaiting = 0;
    return false;
}

// Plays the actor's line for `event` (picking its voice first); `noWait`
// skips the bark timer. The volume falls with the distance of `target` to the
// player (0.01 per unit).
// PON_FIXTURE shout: poke=0x400004A0:{-1|7|-1|3} stub=0x00083201:{-1|5|5} stub=0x00082F8D:{-1|12|30|30}
// PON_FIXTURE shout: poke=0x400004B4:{1|2} stub=0x0008302D:{0|1|0} stub=0x00149CD3:{1|0|1|2}
// PON_FIXTURE shout: stub=0x00017DC0:f{0|100|12345.5|2.25}
// PON_TEST: args=0x40000000,{1|2},{0|0x40000000|0x40700000|0x40700000},int,{0|0|1} ret=bool seeds=256
// PON_TEST: use=bark use=shout execute=0x001F91A8 poke=0x40000144:0x40800000 poke=0x40800000:{0|1|0|0}
// PON_TEST: poke=0x40100084:{0|0x40000000|0|0} poke=0x4010008C:{0|0|0x40000000|0x80000000}
// PON_TEST: poke=0x002EEC54:0x40600000 poke=0x40600144:{0x40900000|0x40000000|0x40900000|0x40700000}
// PON_TEST: poke=0x407000CC:{0x41200000|0} poke=0x409000CC:{0x42C80000|0x3F800000}
PON_FUNC(0x0008309E) bool AI_Bark(AIActor* actor, s32 event, AIActor* target, s32 a4, BOOL noWait) {
    AIBrain* brain = actor->header->brain;
    if ((brain->m_8C | brain->m_84) & 0x40000000)
        return false;
    if (actor->voice == -1) {
        s32 voice = AI_PickVoice(actor);
        if (voice == -1)
            return false;
        actor->voice = voice;
    }
    s32 line = AI_BarkLine(actor, event);
    if (line == -1)
        return false;
    actor->barkTarget = target;
    f32 distance;
    if (target == NULL || target == (AIActor*)g_gamePointers->playerActor)
        distance = 0.0f;
    else
        distance = (f32)sqrt((f64)Vec3_DistanceSq_00017DC0(&((AIActor*)g_gamePointers->playerActor)->pos,
                                                           &target->pos));
    if (!noWait) {
        if (actor->barkEvent != event) {
            actor->barkTime = 0;
            actor->barkEvent = event;
            actor->barkWaiting = 0;
        }
        if (AI_BarkWaiting(actor, event))
            return false;
    }
    if (actor == (AIActor*)g_gamePointers->playerActor)
        distance = 0.0f;
    return AIDialogMan::GetInstance_00149747()->Shout_00149CD3(actor, actor->voice, line, a4,
                                                               (f32)(distance * 0.01)) == 1;
}

// The voice set of an actor type, -1 when it has none.
// PON_TEST: args={0xE|0x118|0x2C|0x4B|0xB5|0|-1|1000} ret=int
PON_FUNC(0x000831BF) s32 AI_VoiceSetOfType(s32 type) {
    for (s32 i = 0; g_aiVoiceSetOfType[i].type != -1; i++)
        if (g_aiVoiceSetOfType[i].type == type)
            return g_aiVoiceSetOfType[i].voiceSet;
    return -1;
}

// PON_TEST: args={0|1|11|17|44|20|3} ret=int
PON_FUNC(0x000831E2) s32 AI_VoiceCount(s32 voiceSet) {
    s32 count = 0;
    for (s32 i = 0; i < 8; i++)
        if (g_aiVoices[voiceSet][i] != -1)
            count++;
    return count;
}

// Draws one of the voices of the actor's type and remembers the voice set.
// PON_TEST: args=0x40000000 ret=int seeds=128 poke=0x40000148:{0xE|0x2C|0x72|0x96|7|-5|0x11F}
// PON_TEST: stub=0x0004BDF5:{0|1|2|3} execute=0x000831BF,0x000831E2
PON_FUNC(0x00083201) s32 AI_PickVoice(AIActor* actor) {
    s32 voiceSet = AI_VoiceSetOfType(actor->type);
    s32 voice = -1;
    if (voiceSet != -1)
        voice = g_aiVoices[voiceSet][AI_RandomRange_0004BDF5(0, AI_VoiceCount(voiceSet))];
    actor->voiceSet = voiceSet;
    return voice;
}

// The eight voice slots of an actor type (-1 where none) and how many are used.
// PON_TEST: args={0xE|0x2C|0x72|0x96|7|-5|0x11F},0x40000000,0x40100000 ret=int execute=0x000831BF
PON_FUNC(0x00083242) BOOL AI_GetVoicesOfType(s32 type, s32* voices, s32* count) {
    *count = 0;
    for (s32 i = 0; i < 8; i++)
        voices[i] = -1;
    s32 voiceSet = AI_VoiceSetOfType(type);
    if (voiceSet != -1) {
        for (u32 i = 0; i < 8; i++) {
            if (g_aiVoices[voiceSet][i] != -1) {
                voices[i] = g_aiVoices[voiceSet][i];
                (*count)++;
            }
        }
    }
    return TRUE;
}

// ==== vector and actor helpers ===================================================================

// Whether two points are within 0.0001 of each other in every coordinate.
// PON_TEST: conv=thiscall this=0x40000000 args=0x40100000 ret=bool seeds=128
// PON_TEST: poke=0x40000000:{0x3F800000|0x3F800000|0x42C80000|0x7FC00000} poke=0x40100000:{0x3F800000|0x3F800347|0x42C80000|0}
// PON_TEST: poke=0x40000004:{0|0xC1200000|0x3A83126F} poke=0x40100004:{0|0xC1200000|0x38D1B717|0x3A83126F}
// PON_TEST: poke=0x40000008:{0x41000000|0x00000001|0x41000000} poke=0x40100008:{0x41000000|0x80000001|0x41000010}
PON_FUNC(0x0008328E) bool __thiscall Vec3_IsNear(const Vec3* a, const Vec3* b) {
    return fabs((f64)a->x - (f64)b->x) < 0.0001f && fabs((f64)a->y - (f64)b->y) < 0.0001f &&
           fabs((f64)a->z - (f64)b->z) < 0.0001f;
}

// The side of b relative to a in the XZ plane: 1 or -1 (also -1 when parallel).
// PON_TEST: args=0x40000000,0x40100000 ret=float seeds=128
// PON_TEST: poke=0x40000000:{0x3F800000|0|0x42C80000|0xBF800000} poke=0x40000008:{0|0x3F800000|0x40000000|0x3F800000}
// PON_TEST: poke=0x40100000:{0|0x3F800000|0x42C80000|0x3F800000} poke=0x40100008:{0x3F800000|0|0x40000000|0xBF800000}
PON_FUNC(0x000832F9) f32 Vec3_CrossSignXZ(const Vec3* a, const Vec3* b) {
    return b->z * a->x - a->z * b->x > 0.0f ? 1.0f : -1.0f;
}

// The unit vector of a heading in degrees in the XZ plane: (cos, 0, -sin);
// returns `out`. MSVC passes the unrounded angle to cos and its float copy to sin.
// PON_TEST: args=0x40000000,{0|0x42B40000|0x42340000|0xC1F00000|0x43340000|0x42F6E9D5|0x447A1000|0x80000000} ret=ptr execute=0x001F9FF4,0x001FA0A4
PON_FUNC(0x0008333B) Vec3* HeadingToDirXZ(Vec3* out, f32 degrees) {
    x87 radians = (x87)degrees * (x87)0.017453292f;
    f32 radiansF = (f32)radians;
    f32 c = (f32)cos((f64)radians);
    x87 s = -(x87)sin((f64)radiansF);
    out->x = c;
    out->y = 0.0f;
    out->z = (f32)s;
    return out;
}

// The same in two dimensions: (cos, -sin).
// PON_TEST: args=0x40000000,{0|0x42B40000|0x42340000|0xC1F00000|0x43340000|0x42F6E9D5|0x447A1000|0x80000000} ret=ptr execute=0x001F9FF4,0x001FA0A4
PON_FUNC(0x0008337E) Vec2* HeadingToDir2(Vec2* out, f32 degrees) {
    x87 radians = (x87)degrees * (x87)0.017453292f;
    f32 radiansF = (f32)radians;
    f32 c = (f32)cos((f64)radians);
    x87 s = -(x87)sin((f64)radiansF);
    out->x = c;
    out->y = (f32)s;
    return out;
}

// Heights of the actor, crouched or standing (hypothesis: head and chest).
// PON_TEST: conv=thiscall ret=float stub=0x000AF095:{0|1|0x100}
PON_FUNC(0x000833B8) f32 AIActor::HeadHeight() {
    return IsCrouched_000AF095() ? 100.0f : 172.0f;
}

// PON_TEST: conv=thiscall ret=float stub=0x000AF095:{0|1|0x100}
PON_FUNC(0x000833DF) f32 AIActor::ChestHeight() {
    return IsCrouched_000AF095() ? 80.0f : 140.0f;
}

// Clears the brain's flags of `mask` (through 0x0009BF82) when any is set.
// PON_TEST: conv=thiscall this=0x40000000 args={1|0x10|0x300|0x80000000} ret=void poke=0x40000088:{0|0x10|0xFFFFFFFF|0x300}
PON_FUNC(0x00083406) void AIBrain::ClearFlags(u32 mask) {
    if (m_88 & mask)
        ClearFlags_0009BF82(mask);
}

// A 4-bit cell of a square grid (two cells per byte, high nibble first); 7
// outside the grid.
// PON_TEST: conv=thiscall this=0x40000000 args={0|1|2|5|7|8|-1},{0|1|3|6|7|9} ret=bool seeds=128
// PON_TEST: poke=0x40000000:0x40100000 poke=0x40000004:{8|7|4|0} poke=0x40100000:int poke=0x40100004:int
// PON_TEST: poke=0x40100008:int poke=0x4010000C:int poke=0x40100010:int poke=0x40100014:int poke=0x40100018:int
// PON_TEST: poke=0x4010001C:int
PON_FUNC(0x0008341B) u8 AIGrid::Get(u32 x, u32 y) {
    u32 size = m_size;
    if (x < size && y < size) {
        s32 i = size * x + y;
        if (i & 1)
            return m_cells[i / 2] & 0xF;
        return m_cells[i / 2] >> 4;
    }
    return 7;
}

// The object of node `i` (0x24-byte nodes at +4; flag 0x20 of byte +0xE: it has
// one, index +0x1F into the table at +0x94).
// PON_TEST: conv=thiscall this=0x40000000 args={0|1|2|3} ret=ptr seeds=96 poke=0x40000004:0x40100000
// PON_TEST: poke=0x40000094:0x40200000 poke=0x4010000E:{0|0x20|0xE0|0x1F} poke=0x40100032:{0x20|0} poke=0x40100056:0x20
// PON_TEST: poke=0x4010007A:{0x20|0} poke=0x4010001F:{0|3|-1|1} poke=0x40100043:{2|0x7F} poke=0x40100067:{1|-2}
// PON_TEST: poke=0x4010008B:4
PON_FUNC(0x00083459) void* AINodeSet::NodeObject(s32 i) {
    AINode* node = &m_nodes[i];
    if (node->m_0E & 0x20)
        return m_objects[node->object];
    return NULL;
}

// A stat of the actor (0x00021E6B, row 6) scaled by its FightAI percentage at
// +0x6B; the x87 value is returned unrounded.
// PON_TEST: args=0x40000000 ret=double poke=0x40000178:0x40100000 poke=0x40100864:0x40200000
// PON_TEST: poke=0x4020006B:{0|100|0x80|0x37|0xFF} stub=0x00021E6B:f{0|1.5|-3.25|1e-3|7}
PON_FUNC(0x00083485) x87 AI_ScaledStat(AIActor* actor) {
    return Stat_00021E6B(actor->header, 6) * (x87)actor->ai->fightAI->m_6B * (x87)0.01f;
}

// Restores the melee vortex default (RIM GLOBAL command 0x44 changes it).
// PON_TEST: ret=void poke=0x002D0858:{0x43F50000|0x3F800000|0x7FC00001} poke=0x002D085C:int
PON_FUNC(0x000834BA) void AI_ResetMeleeVortex() {
    g_aiMeleeVortex = g_aiMeleeVortexInit;
}

// ==== aiheader methods ===============================================================================

// Puts the clip of the actor's weapon (+0x420, else +0x41C) back into its
// reserve, optionally raising brain event 0xC, and sends the actor message 0x12.
// PON_FIXTURE weapon: poke=0x40000420:{0x40100000|0|0|0x40100000} poke=0x4000041C:{0x40200000|0|0x40200000}
// PON_FIXTURE weapon: poke=0x4010043C:{0x40300000|0x40300000|0} poke=0x4020043C:{0x40400000|0|0x40400000}
// PON_FIXTURE weapon: poke=0x4030009C:{0x0005|0xFFFE|0x7FFF} poke=0x4030009E:{0x0010|0|0x7FFF|0x8001}
// PON_FIXTURE weapon: poke=0x4040009C:{3|0} poke=0x4040009E:{9|0|1}
// PON_FIXTURE header: poke=0x4F00015C:0x40500000 poke=0x4F000160:0x40000000
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|0x100} ret=void seeds=128 use=weapon use=header
// PON_TEST: poke=0x40000178:0x40600000 poke=0x406005F0:0x000B65AB
PON_FUNC(0x000834CB) void AIHeader::UnloadWeapon(bool notify) {
    AIActor* weapon = actor->weapon;
    if (weapon == NULL) {
        weapon = actor->weapon2;
        if (weapon == NULL)
            return;
    }
    AIWeaponState* state = weapon->weaponState;
    if (state == NULL || state->reserve == 0)
        return;
    state->reserve += state->clip;
    weapon->weaponState->clip = 0;
    if (notify)
        brain->Event_00097D02(0xC);
    AIActorAI* ai = actor->ai;
    ai->message(0x12, ai, 0);
}

// Whether the held weapon (+0x420) is of class 0x13 or lacks flag 4.
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=96 use=header
// PON_TEST: poke=0x40000420:{0|0x40100000|0x40100000|0x40100000} poke=0x40100144:0x40200000
// PON_TEST: poke=0x40200028:{0x13|0x12|0x13|0} poke=0x40100088:{4|0|0xFF|0xFB}
PON_FUNC(0x00083540) bool AIHeader::WeaponIsReady() {
    AIActor* weapon = actor->weapon;
    if (weapon == NULL)
        return false;
    if (weapon->typeInfo->m_28 == 0x13)
        return true;
    return !(weapon->m_88 & 4);
}

// Whether the actor's AI is upside down (+0x230 below -0.01; gameRimExeAI.cpp's name).
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool use=header poke=0x40000178:{0x40100000|0x40100000|0}
// PON_TEST: poke=0x40100230:{0xBC23D70A|0xBC23D70B|0|0xBF800000|0xFFC00000}
PON_FUNC(0x00083571) bool AIHeader::IsOnCeiling() {
    AIActorAI* ai = actor->ai;
    return ai != NULL && -0.01f > ai->m_230;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=bool use=header stub=0x00049DAC:{0|1|0x101}
PON_FUNC(0x00083595) bool AIHeader::WeaponCheck() {
    return Actor_WeaponCheck_00049DAC(actor);
}

// Whether the held weapon has a weapon state and is of category 13 or its
// stats' +0xBC exceed 5.
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=96 use=header
// PON_TEST: poke=0x40000420:{0|0x40100000|0x40100000|0x40100000} poke=0x4010043C:{0x40200000|0|0x40200000}
// PON_TEST: poke=0x40200128:0x40300000 poke=0x403000BC:{0x40A00000|0x40A00001|0|0x7FC00000|0x42C80000}
// PON_TEST: stub=0x00049E0D:{0|1|0|0}
PON_FUNC(0x0008359F) bool AIHeader::HasLongWeapon() {
    AIActor* weapon = actor->weapon;
    if (weapon != NULL && weapon->weaponState != NULL) {
        if (Actor_HasCategory13Weapon_00049E0D(actor) || actor->weapon->weaponState->stats->m_BC > 5.0f)
            return true;
    }
    return false;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=bool use=header poke=0x40000420:{0|0x40100000}
PON_FUNC(0x000835F1) bool AIHeader::IsHoldingWeapon() {
    return actor->weapon != NULL;
}

// Whether `a` can reach `b` (0x0009DD30, with half of `range` above 4) or,
// when `fallback` is set, 0x0009DD9A says so.
// PON_TEST: args=ptr,ptr,{0|4|5|9|-7|100},{0|1|0x100} ret=bool stub=0x0009DD30:{0|1|0|0x100} stub=0x0009DD9A:{1|0|0x100}
PON_FUNC(0x00083602) bool Actor_CanReach(AIActor* a, AIActor* b, s32 range, bool fallback) {
    s32 half = -1;
    if (range > 4)
        half = range / 2;
    if (Reach_0009DD30(a, b, range, half))
        return true;
    if (!fallback)
        return false;
    return Reach_0009DD9A(a, b, range);
}

// Whether `actor` (flag 0x20000000) can be reached; never the player while
// debugsettings +0xF4 is set.
// PON_TEST: args=ptr,0x40000000 ret=bool seeds=96 poke=0x002EF594:0x40800000 poke=0x408000F4:{0|1|1}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900144:{0x40000000|0x40000000|0} poke=0x40000088:{0x20000000|0|0xFFFFFFFF}
// PON_TEST: stub=0x0009DD30:{0|1|0x100}
PON_FUNC(0x0008364C) bool AI_CanReachActor(AIActor* from, AIActor* actor) {
    if (AI_DebugF4() != 0 && actor == (AIActor*)g_gamePointers->playerActor)
        return false;
    if (!(actor->m_88 & 0x20000000))
        return false;
    return Reach_0009DD30(from, actor, 0, -1);
}

// A grenade throw of the actor: the next throw waits 210-300 updates, one
// grenade fewer, and the grenade joins the AI group 0x002FBEA8.
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x40000000} ret=bool poke=0x4F000424:{0|3|-1}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006B0:{0|1000|-5} stub=0x0004BDF5:{210|299|250}
PON_FUNC(0x0008368A) bool AIHeader::OnGrenadeSpawned(AIActor* grenade) {
    if (grenade == NULL)
        RimTrace("AI tried to launch a grenade, but none was spawned\n");
    s32 now = AI_LevelTime();
    g_aiNextGrenadeTime = AI_RandomRange_0004BDF5(210, 300) + now;
    grenades--;
    g_aiGroup_002FBEA8.Add_0009CE1E(grenade);
    return true;
}

// Whether the actor may act on its own now: not while the brain holds it
// (flags 0x2000 of +0x84/+0x8C, 0xF00 / 0x200000 of +0x08, state 3 or 4), and with
// brain +0x33C set only in header states 1, 2, 5, or 4 without a weapon.
// PON_FIXTURE free: poke=0x4050008C:{0|0x2000|0|0|0} poke=0x40500084:{0|0|0x2000|0} poke=0x40500008:{0|0|0x100|0x200000|0}
// PON_FIXTURE free: poke=0x405002A8:{0|4|3|1|0} poke=0x4050033C:{0|1|1|1|0x100} poke=0x4F000415:{1|5|2|4|4|3|0}
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=128 use=header use=free stub=0x00049DAC:{0|1}
PON_FUNC(0x000836DE) bool AIHeader::CanActAlone() {
    AIBrain* b = brain;
    if ((b->m_8C | b->m_84) & 0x2000)
        return false;
    if (b->flags & 0xF00)
        return false;
    if (b->flags & 0x200000)
        return false;
    if (b->state == 4 || b->state == 3)
        return false;
    if (b->m_33C == 0)
        return true;
    u8 s = m_315;
    if (s == 1 || s == 5 || s == 2)
        return true;
    if (s == 4 && !Actor_WeaponCheck_00049DAC(actor))
        return true;
    return false;
}

// Whether the level clock (gamepointers+0x6B0) is at most `frames` updates
// past the time at +0x1FC (FightAI.cpp calls it TimeReached).
// PON_TEST: conv=thiscall this=0x4F000100 args={0|10|-5|0x7FFFFFFF} ret=bool poke=0x4F0002FC:{0|100|-10000|5}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006B0:{0|105|110|-9995}
PON_FUNC(0x00083751) bool AIHeader::IsRecent(s32 frames) {
    return m_1FC + frames >= AI_LevelTime();
}

// Whether the actor is engaged this update (then +0x1FC becomes the level time):
// it adopts the target's AI as its +0x660 (telling its brain when both are of
// one class), and is engaged while its animation (+0x200) plays on, or when a
// target (+0x1BC / +0x1B4) or its leader is within reach (+0x318 + 120) and
// one of them is flagged 4. Otherwise +0x1FC is moved off the current time.
// PON_FIXTURE engage: poke=0x4F000160:0x40000000 poke=0x40000178:{0x40100000|0x40100000|0x40100000|0}
// PON_FIXTURE engage: poke=0x4F0002B4:{0x41000000|0|0x41000000|0x41000000} poke=0x4F0002BC:{0|0x41100000|0x41100000|0}
// PON_FIXTURE engage: poke=0x41000178:{0x41200000|0|0x41200000} poke=0x41100178:{0x41300000|0x41300000|0}
// PON_FIXTURE engage: poke=0x40100660:{0|0x41200000} poke=0x4F00015C:0x40500000 poke=0x4050008C:{0x400|0|0}
// PON_FIXTURE engage: poke=0x40500084:{0|0x400|0} poke=0x002EEC54:0x40900000 poke=0x40900000:{0|0x10|0}
// PON_FIXTURE engage: poke=0x409006B0:{100|7|-3} poke=0x41000144:0x41400000 poke=0x40000144:0x41400000
// PON_FIXTURE engage: poke=0x4140002C:{3|3|4} poke=0x4100016C:0x41500000 poke=0x4000016C:0x4F000100
// PON_FIXTURE engage: poke=0x41500000:0 poke=0x4150005C:0x40500000
// PON_FIXTURE engage: poke=0x40100680:{0|0|1|0|0} poke=0x40100684:{0|0|0|1|0} poke=0x4F0001B4:{0|1|2|0|3|0}
// PON_FIXTURE engage: poke=0x4F000300:{-1|-1|0x1F84|5|-1|7} poke=0x401006D4:{0x40200000|0|0x40200000}
// PON_FIXTURE engage: poke=0x40200034:{0x40300000|0x40300000|0} poke=0x40300002:{0x1F84|5|7|-1}
// PON_FIXTURE engage: stub=0x000AF083:{0|1|1|1|0} poke=0x401005D4:{0|4|0|4|0} poke=0x412005D4:{0|4|4|0}
// PON_FIXTURE engage: poke=0x413005D4:{4|0|0|4} poke=0x4F000418:{0|0x42C80000|0x447A0000|0xC2F00000}
// PON_FIXTURE engage: stub=0x00017DC0:f{0|14400|57600|1e9|240000} poke=0x40100668:{1|0|1|1}
// PON_FIXTURE engage: poke=0x4010041C:{0x41100000|0x41000000} poke=0x4F0002FC:{100|7|5|0|-3}
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=1024 use=engage stub=0x0009C298:{0|1}
PON_FUNC(0x0008376D) bool AIHeader::UpdateEngaged() {
    AIActor* self = actor;
    GamePointers* gp = g_gamePointers;
    s32 now = AI_LevelTime();
    if (self->ai == NULL)
        return false;
    AIActor* target = m_1B4;
    if (target != NULL && self->ai->m_660 != target->ai) {
        if ((brain->m_8C | brain->m_84) & 0x400) {
            if (!(gp->m_000 & 0x10) && target->typeInfo->m_2C == self->typeInfo->m_2C)
                target->header->brain->Notify_0009C298(self->header->brain);
            actor->ai->m_660 = m_1B4->ai;
        }
    }
    AIActorAI* ai = actor->ai;
    if (((ai->m_680 == NULL && ai->m_684 == NULL) || (m_B4 & 1)) && !(m_B4 & 2)) {
        if (m_200 != -1) {
            if (ai->m_6D4 != NULL && ai->m_6D4->anim != NULL && m_200 == ai->m_6D4->anim->id)
                goto engaged;
            m_200 = -1;
        }
        if (!actor->IsPlayer_000AF083()) {
            if (actor->ai->m_5D4 & 4)
                goto engaged;
            if (m_1FC == now)
                m_1FC = now - 1;
            return false;
        }
        AIActor* other = m_1BC;
        if (other == NULL)
            other = m_1B4;
        if (other == NULL || other->ai == NULL)
            other = m_1B4;
        if (other != NULL) {
            AIActor* me = actor;
            f32 reach = (f32)((x87)m_318 + (x87)120.0f);
            x87 d2 = Vec3_DistanceSq_00017DC0(&me->pos, &other->pos);
            if ((x87)reach * (x87)reach > d2 && ((me->ai->m_5D4 & 4) || (other->ai->m_5D4 & 4))) {
                m_1FC = now;
                return true;
            }
        }
        AIActor* target2 = m_1B4;
        if (target2 != NULL && other != target2 && target2->ai != NULL &&
            ((actor->ai->m_5D4 & 4) || (target2->ai->m_5D4 & 4))) {
            f32 reach = (f32)((x87)m_318 + (x87)120.0f);
            if ((x87)reach * (x87)reach > Vec3_DistanceSq_00017DC0(&actor->pos, &target2->pos))
                goto engaged;
        }
        AIActorAI* own = actor->ai;
        if (own->m_668 == NULL)
            return false;
        AIActor* leader = own->actor;
        if (!(own->m_5D4 & 4) && !(leader->ai->m_5D4 & 4))
            return false;
        f32 reach = (f32)((x87)m_318 + (x87)120.0f);
        if (!((x87)reach * (x87)reach > Vec3_DistanceSq_00017DC0(&actor->pos, &leader->pos)))
            return false;
        if (m_200 == -1 && own->m_6D4 != NULL && own->m_6D4->anim != NULL)
            m_200 = own->m_6D4->anim->id;
    } else {
        if (m_200 == -1 && ai->m_6D4 != NULL && ai->m_6D4->anim != NULL && ai->m_6D4->anim->id != 0x1F84)
            m_200 = ai->m_6D4->anim->id;
    }
engaged:
    m_1FC = now;
    return true;
}

// The actor's backward and left directions (negated rows of its matrix).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=ptr use=header poke=0x40000060:float poke=0x40000064:float
// PON_TEST: poke=0x40000068:{0|0x80000000|0x3F800000}
PON_FUNC(0x00083A70) Vec3 AIHeader::Backward() {
    AIActor* a = actor;
    Vec3 v;
    v.x = 0.0f - a->matrix[2].x;
    v.y = 0.0f - a->matrix[2].y;
    v.z = 0.0f - a->matrix[2].z;
    return v;
}

// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=ptr use=header poke=0x40000040:float poke=0x40000044:float
// PON_TEST: poke=0x40000048:{0|0x80000000|0x3F800000}
PON_FUNC(0x00083AA0) Vec3 AIHeader::Left() {
    AIActor* a = actor;
    Vec3 v;
    v.x = 0.0f - a->matrix[0].x;
    v.y = 0.0f - a->matrix[0].y;
    v.z = 0.0f - a->matrix[0].z;
    return v;
}

// Flag 0x200 of the actor's AI (gameRimExeAI.cpp's IsDead).
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool use=header poke=0x40000178:0x40100000 poke=0x401005D4:{0|0x200|0xFFFFFDFF}
PON_FUNC(0x00083AD0) bool AIHeader::IsDead() {
    return (actor->ai->m_5D4 >> 9) & 1;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=bool use=header poke=0x40000088:{0|0x10|0xFFFFFFEF}
PON_FUNC(0x00083AE5) bool AIHeader::ActorFlag10() {
    return (actor->m_88 >> 4) & 1;
}

// Whether the actor may throw a grenade: always, except the player without
// +0xB1 bit 7 (WeaponStats.cpp's CanThrow).
// PON_TEST: conv=thiscall this=0x4F000100 ret=int use=header poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x40900144:{0x40000000|0|0x40000000} poke=0x4F0001B1:{0|0|0x80|0x7F}
PON_FUNC(0x00083AF4) BOOL AIHeader::CanThrow() {
    if (actor == (AIActor*)g_gamePointers->playerActor && !(m_B1 & 0x80))
        return FALSE;
    return TRUE;
}

// Puts the brain into flag 0x10 once: an unarmed, unsure (+0x2E0 below 0.6)
// non-player actor plays action 0xB; brain event after (1 - sureness) * 13 +
// 0..4 + 2 updates; with a header and an id the brain's list at +0xA0 gets
// that header's actor position.
// PON_FIXTURE flinch: poke=0x40500008:{0|0|0x10|0} poke=0x405002E0:{0|0x3F19999A|0x3F800000|0xBF800000|0x3F000000}
// PON_FIXTURE flinch: stub=0x000AF083:{0|1|0} stub=0x0004BDF5:{0|4|2}
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x41000000|0x41000000},{-1|3|-1|0} ret=void seeds=128
// PON_TEST: use=header use=flinch poke=0x41000060:0x41100000 poke=0x411000CC:float poke=0x411000D0:float
// PON_TEST: poke=0x411000D4:float
PON_FUNC(0x00083B15) void AIHeader::Flinch(AIHeader* other, s32 id) {
    if (brain->flags & 0x10)
        return;
    brain->SetFlags_000629AD(0x10);
    if (0.6f > brain->sureness && !actor->IsPlayer_000AF083())
        actor->Action_000AF4C3(0xB, 12.0f);
    f32 delay = (1.0f - brain->sureness) * 13.0f;
    brain->Event_00097D02((s32)((f32)AI_RandomRange_0004BDF5(0, 5) + delay + 2.0f));
    if (other != NULL && id != -1)
        brain->list.Add_0009C457(other, other->actor->pos, id, 0);
}

// Starts aiming at `target` (else +0x1B4) once 40 updates after the last
// change, or when the brain allows it (0x000996C9): AI flag 0x80000 and +0x1D4.
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x41000000} ret=void seeds=96 use=header stub=0x000996C9:{0|1}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|139|140|-5} poke=0x4F0002E0:{60|100|99|0x7FFFFFF0}
// PON_TEST: poke=0x4F0002E4:{0|1|0x100} poke=0x4F0002B4:{0|0x41100000} poke=0x40000178:0x40100000
PON_FUNC(0x00083BF2) void AIHeader::StartAim(AIActor* target) {
    s32 now = AI_LevelTime();
    if (now >= m_1E0 + 40 || brain->CanChangeAim_000996C9()) {
        actor->ai->m_5D4 |= 0x80000;
        if (target == NULL)
            target = m_1B4;
        m_1D4 = target;
        m_1E0 = now;
    }
    if (!m_1E4)
        m_1E4 = 1;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=void seeds=96 use=header
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|139|140|-5} poke=0x4F0002E0:{60|100|99|0x7FFFFFF0}
// PON_TEST: poke=0x4F0002E4:{0|1|0x100} poke=0x40000178:0x40100000 poke=0x401005D4:{0xFFFFFFFF|0x80000}
PON_FUNC(0x00083C57) void AIHeader::StopAim() {
    s32 now = AI_LevelTime();
    if (now >= m_1E0 + 40) {
        actor->ai->m_5D4 &= ~0x80000u;
        m_1D4 = NULL;
        m_1E0 = now;
    }
    if (m_1E4)
        m_1E4 = 0;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=void
PON_FUNC(0x00083C9B) void AIHeader::ClearAimOffsets() {
    m_250.x = 0.0f;
    m_250.y = 0.0f;
    m_250.z = 0.0f;
    m_238 = 0.0f;
    m_244 = 0.0f;
    m_24C = 0.0f;
}

// ==== movement ====================================================================================

// Sets the turn of this update: the actor's turn rate (+0xA8, per scheme
// 0x002FBE3C) and its movement bits at +0xA0: 0x10 slow (turning less than
// 22 / 8 degrees, or forced), 2 turning on the spot (over 135), 1 cleared and
// 8 / 4 turn right / left (over 46 while engaged or aiming). Returns the bits.
// PON_FIXTURE turn: poke=0x4F000370:{0|1|2|3|-1} poke=0x4F0002D4:{0|0x41000000} poke=0x002FBE3C:{0|1|2|0|1}
// PON_FIXTURE turn: poke=0x400000A4:{0|0x10|0} poke=0x4050033D:{0|0|1|0} poke=0x002D0860:{0x42F00000|0x3F800000}
// PON_FIXTURE turn: poke=0x400000A0:int poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200} poke=0x4F0002FC:{90|50|0}
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x41000000|0xC2C80000|0x43480000|0x42400000|0xC3700000|0x7FC00000|0x44FA0000},{-1|0|1|2|3}
// PON_TEST: ret=int seeds=256 use=header use=turn execute=0x00083751
PON_FUNC(0x00083CCB) u32 AIHeader::SetTurn(f32 turn, s32 mode) {
    if (mode == -1)
        mode = m_270;
    m_23C = turn;
    actor->turn = turn;
    if (m_1D4 == NULL && mode >= 1)
        *(u32*)&m_244 = *(u32*)&m_23C;
    s16 scheme = g_aiTurnScheme;
    if (scheme == 0) {
        actor->turnRate = turn / g_aiTurnScale;
        if (fabs(actor->turnRate) > 4.0f)
            actor->turnRate = actor->turnRate * 0.5f;
    } else if (scheme == 1) {
        actor->turnRate = 0.0f - turn / g_aiTurnScale;
        if (actor->turnRate > 4.0f)
            actor->turnRate = 4.0f;
        if (-4.0f > actor->turnRate)
            actor->turnRate = -4.0f;
    }
    f32 size = (f32)fabs(turn);
    f32 limit = mode > 1 ? 8.0f : 22.0f;
    AIActor* a = actor;
    if (!(limit > size) || (a->m_A4 & 0x10) || brain->m_33D)
        a->m_A0 |= 0x10;
    else
        a->m_A0 &= ~0x10u;
    if (size > 135.0f) {
        actor->m_A0 |= 2;
    } else if (mode > 0 && size > 46.0f && (IsRecent(0x2D) || m_1D4 != NULL)) {
        actor->m_A0 &= ~1u;
        if (turn > 0.0f)
            actor->m_A0 |= 8;
        else
            actor->m_A0 |= 4;
    }
    return actor->m_A0;
}

// Sets the speed bits: 1 walking (no turn bit set), 0x80 for speed 2, 0x40 for 3.
// Speed 3 drops to 2 when the target is nearer than 170 or the turn is over 65
// degrees; while flinching without an aim, speed 2 becomes 3 unless m_270 is 1 or 2.
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|2|3|-1} ret=void seeds=256 use=header
// PON_TEST: poke=0x400000A0:{0|0x20|0x0E|0x22|0} poke=0x4F000370:{0|1|2|3} poke=0x40500008:{0|0x10|0x10|0}
// PON_TEST: poke=0x4F0002D4:{0|0|0x41000000} poke=0x4F000324:{0x43480000|0x42C80000|0x432A0000|0x7FC00000}
// PON_TEST: poke=0x4F00033C:{0|0x42C80000|0xC2C80000|0x42820000|0x42820001}
PON_FUNC(0x00083E9F) void AIHeader::SetSpeed(s32 speed) {
    if (speed > 0 && !(actor->m_A0 & 0xE))
        actor->m_A0 |= 1;
    if ((actor->m_A0 & 0x20) && m_270 != 1)
        speed = 3;
    if ((brain->flags & 0x10) && m_1D4 == NULL && speed == 2 && m_270 != 2 && m_270 != 1)
        speed = 3;
    if (speed > 2) {
        if (170.0f > m_224)
            speed = 2;
        if (fabs(m_23C) > 65.0f)
            speed = 2;
    }
    if (speed == 2)
        actor->m_A0 |= 0x80;
    if (speed == 3)
        actor->m_A0 |= 0x40;
}

// The speed to move at (1-3) by the brain's state and the target distance +0x224.
// PON_FIXTURE speed: poke=0x40500008:{0|0x10|0x400010|0x10|0x10} stub=0x000AF083:{0|1}
// PON_FIXTURE speed: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200|105} poke=0x4F0002FC:{95|100|0}
// PON_FIXTURE speed: poke=0x4F000324:{0x43480000|0x43C80000|0x43160000|0x43160001|0x43AF0001|0x435C0000|0x432A0000}
// PON_FIXTURE speed: poke=0x4F000374:{3|2|1|0} poke=0x40000178:{0x40100000|0x40100000|0} poke=0x40100864:{0x40200000|0}
// PON_FIXTURE speed: poke=0x40200444:{3|2|5}
// PON_TEST: conv=thiscall this=0x4F000100 ret=int seeds=256 use=header use=speed execute=0x00083751
PON_FUNC(0x00083F5D) s32 AIHeader::ChooseSpeed() {
    u32 flags = brain->flags;
    if (!(flags & 0x10))
        return actor->IsPlayer_000AF083() ? 2 : 1;
    if (flags & 0xC00000)
        return 1;
    if (IsRecent(7)) {
        if (m_224 > g_aiRunDistance) {
            AIActorAI* ai = actor->ai;
            if (ai != NULL && ai->fightAI != NULL && ai->fightAI->m_444 > 2)
                return 2;
            return 3;
        }
        if (m_224 > g_aiWalkDistance)
            return 2;
        return 1;
    }
    s32 mode = m_274;
    if (mode == 3)
        return 170.0f > m_224 ? 2 : 3;
    if (mode == 2)
        return m_224 > 350.0f ? 3 : 2;
    return 220.0f > m_224 ? 2 : 3;
}

// Damps speed changes with a fatigue value (+0x278, 0..100 before adding the
// speed times 0x002D0874): below 60 speed 3 becomes 2, below 10 speed 2 becomes 1.
// PON_TEST: conv=thiscall this=0x4F000100 args={1|2|3|0} ret=int seeds=256 use=header
// PON_TEST: poke=0x4050008C:{0|0x2000|0} poke=0x40500084:{0|0|0x2000|0} poke=0x002D0874:{0x3ECCCCCD|0x41200000}
// PON_TEST: poke=0x4F000324:{0x43480000|0x42C80000|0x43660000} poke=0x40500008:{0|0x10|0}
// PON_TEST: poke=0x4F000370:{0|1|0|2} poke=0x4F000378:{0xBF800000|0x42200000|0x42C80001|0x40A00000|0x42700000|0x41100000|0x41F00000|0x41000000}
PON_FUNC(0x00084020) s32 AIHeader::DampSpeed(s32 speed) {
    AIBrain* b = brain;
    if ((b->m_8C | b->m_84) & 0x2000)
        g_aiFatigueRate = 1.0f;
    if (g_aiCloseDistance > m_224 && !(b->flags & 0x10) && m_270 == 0)
        return 1;
    if (0.0f > m_278)
        m_278 = 0.0f;
    if (m_278 > 100.0f)
        m_278 = 100.0f;
    f32 fatigue = (f32)speed * g_aiFatigueRate + m_278;
    m_278 = fatigue;
    if (g_aiFatigueRun > fatigue && speed == 3)
        speed = 2;
    if (g_aiFatigueWalk > fatigue && speed == 2)
        speed = 1;
    return speed;
}

// Turns the brain's virtual pad bits (+0x320) into the actor's control bits
// (+0xA0); without a path object (+0x2C8) the actor only stands (0x1000).
// The argument is not used.
// PON_FIXTURE pad: poke=0x4F0003C8:{0x41000000|0x41000000|0x41000000|0} poke=0x41000038:0x41100000
// PON_FIXTURE pad: poke=0x411000C0:{0x43170000|0x43160000|0x43180000|0x7FC00000}
// PON_FIXTURE pad: poke=0x40500320:int poke=0x4050008C:{0|0|0x8000000|0x10000000|0x20000000|0}
// PON_FIXTURE pad: poke=0x40500084:{0|0|0|0x10000000|0|0x38000000} poke=0x400000A4:{0|0x100000}
// PON_TEST: conv=thiscall this=0x4F000100 args=int ret=void seeds=512 use=header use=pad poke=0x400000A0:int
PON_FUNC(0x000840EB) void AIHeader::ApplyPad(s32 unused) {
    actor->m_A0 &= 0xFFFFFF2C;
    actor->m_A0 &= ~0x100000u;
    if (m_2C8 == NULL) {
        actor->m_A0 |= 0x1000;
        return;
    }
    if (151.0f > m_2C8->m_38->m_C0)
        actor->m_A0 |= 0x100000;
    if (brain->pad & 0x20000)
        actor->m_A0 |= 0x100000;
    if ((brain->pad & 0x40) && !AI_Blocked(brain, 27)) {
        actor->m_A0 |= 0x1040000;
        if (actor->m_A4 & 0x100000)
            actor->m_A0 |= 0x100000;
    }
    if ((brain->pad & 0x400000) && !AI_Blocked(brain, 28)) {
        if (m_2C8->m_38->m_C0 > 151.0f)
            actor->m_A0 |= 0x10;
        else
            actor->m_A0 |= 0x13;
    }
    if ((brain->pad & 1) && !AI_Blocked(brain, 28) && (brain->pad & 0x7F000000) != 0x7F000000)
        actor->m_A0 |= 0x12;
    if ((brain->pad & 0x2000000) && !AI_Blocked(brain, 28))
        actor->m_A0 |= 4;
    if ((brain->pad & 0x1000000) && (brain->pad & 0x40000000) && !AI_Blocked(brain, 28))
        actor->m_A0 |= 4;
    if ((brain->pad & 0x4000000) && !AI_Blocked(brain, 28))
        actor->m_A0 |= 8;
    if ((brain->pad & 0x1000000) && (brain->pad & 0x80000000) == 0x80000000 && !AI_Blocked(brain, 28))
        actor->m_A0 |= 8;
    u32 pad = brain->pad;
    if (pad & 4)
        actor->m_A0 |= 1;
    else if (pad & 8)
        actor->m_A0 |= 2;
    pad = brain->pad;
    if ((pad & 0x8000) && !AI_Blocked(brain, 28)) {
        if (pad & 0x10000000)
            actor->m_A0 |= 1;
        if (brain->pad & 0x20000000)
            actor->m_A0 |= 2;
    } else {
        if ((pad & 0x10000000) && !AI_Blocked(brain, 28))
            actor->m_A0 |= 0xD;
        if ((brain->pad & 0x20000000) && !AI_Blocked(brain, 28))
            actor->m_A0 |= 0xE;
    }
    if (brain->pad & 0x200) {
        actor->m_A0 |= 0x1000;
        if ((brain->pad & 0x80000000) == 0x80000000)
            actor->m_A0 |= 8;
        if (brain->pad & 0x40000000)
            actor->m_A0 |= 4;
        if (brain->pad & 0x40000)
            actor->m_A0 |= 0x400;
    }
    if ((brain->pad & 0x8000000) && !AI_Blocked(brain, 29))
        actor->m_A0 |= 0x1C;
}

// ==== positions, paths, weapon ranges ===============================================================

// The actor's position: this one returns a Vec3 (through the caller's
// pointer, which MSVC returns in EAX); the next two fill an out parameter.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=ptr use=header poke=0x400000CC:float
// PON_TEST: poke=0x400000D0:float poke=0x400000D4:float
PON_FUNC(0x0008444F) Vec3* AIHeader::GetPosition(Vec3* out) {
    *out = actor->pos;
    return out;
}

// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=void use=header poke=0x400000CC:float
// PON_TEST: poke=0x400000D0:float poke=0x400000D4:float
PON_FUNC(0x0008446F) void AIHeader::GetPosition2(Vec3* out) {
    *out = actor->pos;
}

// The actor's head position (HeadHeight above its position).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=void use=header poke=0x400000CC:float
// PON_TEST: poke=0x400000D0:{0|0x3F800001|0x4CBEBC20|0xC2C80000} poke=0x400000D4:float
// PON_TEST: stub=0x000833B8:f{100|172|0.333333333333|-3}
PON_FUNC(0x0008448E) void AIHeader::GetHeadPosition(Vec3* out) {
    *out = actor->pos;
    out->y = (f32)((x87)actor->HeadHeight() + (x87)out->y);
}

// The same with the heights 100 (crouched) and 175.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=ptr use=header poke=0x400000CC:float
// PON_TEST: poke=0x400000D0:float poke=0x400000D4:float stub=0x000AF095:{0|1|0x100}
PON_FUNC(0x000844BD) Vec3* AIHeader::GetEyePosition(Vec3* out) {
    AIActor* a = actor;
    Vec3 p = a->pos;
    if (a->IsCrouched_000AF095())
        p.y += 100.0f;
    else
        p.y += 175.0f;
    *out = p;
    return out;
}

// What the brain reports for the target (+0x1B8, else +0x1B4); zero without one.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=ptr use=header
// PON_TEST: poke=0x4F0002B8:{0|0x41000000|0} poke=0x4F0002B4:{0|0|0x41100000} poke=0x4100016C:int poke=0x4110016C:int
// PON_TEST: deref=0x00098C1E:1:12 out=0x00098C1E:1@0:float out=0x00098C1E:1@4:float out=0x00098C1E:1@8:float
PON_FUNC(0x00084528) Vec3* AIHeader::GetTargetVector(Vec3* out) {
    Vec3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    AIActor* target = m_1B8;
    if (target != NULL || (target = m_1B4) != NULL)
        brain->TargetVector_00098C1E(target->header, &v);
    *out = v;
    return out;
}

// The id (+0x64) of the current path node, 0 without one.
// PON_TEST: conv=thiscall this=0x4F000100 ret=int poke=0x4F00036C:{0|0x41000000} poke=0x41000064:{5|0xFFFF|0x8000}
PON_FUNC(0x0008458A) s32 AIHeader::PathNodeId() {
    AIPathNode* node = m_26C;
    if (node == NULL)
        return 0;
    return node->id;
}

// Steps to the next path node (0x000A2980 from the current and the previous
// one) and takes its position (+0x38) as the goal +0x25C.
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool poke=0x4F000368:{0|0x41000000|0x41000000} poke=0x4F00036C:{0x41100000|0}
// PON_TEST: stub=0x000A2980:{0x41200000|0} poke=0x41200038:float poke=0x4120003C:float poke=0x41200040:float
PON_FUNC(0x0008459A) bool AIHeader::NextPathNode() {
    if (m_268 != NULL) {
        AIPathNode* next = PathNext_000A2980(m_268, m_26C);
        m_26C = m_268;
        m_268 = next;
        if (next != NULL) {
            m_25C = next->pos;
            return true;
        }
    }
    m_26C = NULL;
    return false;
}

// The range of the weapon in hand (stats +0xE0), else 0x002D082C (800).
// PON_TEST: conv=thiscall this=0x4F000100 ret=double use=header
// PON_TEST: poke=0x40000420:{0|0x41000000|0x41000000|0x41000000} poke=0x4100043C:{0x41100000|0|0x41100000}
// PON_TEST: poke=0x41100128:{0x41200000|0x41200000|0} poke=0x412000E0:{0|1000|0x7FFFFFFF|-5|0x01000001}
PON_FUNC(0x000845F1) x87 AIHeader::WeaponRange() {
    AIActor* weapon = actor->weapon;
    if (weapon != NULL && weapon->weaponState != NULL && weapon->weaponState->stats != NULL) {
        s32 range = weapon->weaponState->stats->range;
        if (range != 0)
            return (x87)range;
    }
    return g_aiDefaultRange;
}

// The engagement range: header +0x320 when set (0 unless 0x00049E2C allows it),
// else the weapon's +0xDC (800 without stats, 0 without a weapon).
// PON_TEST: conv=thiscall this=0x4F000100 ret=double seeds=96 use=header stub=0x00049E2C:{0|1}
// PON_TEST: poke=0x4F000420:{0|0x43480000|0|0x7FC00000|0x80000000} poke=0x40000420:{0|0x41000000|0x41000000}
// PON_TEST: poke=0x4100043C:{0x41100000|0|0x41100000} poke=0x41100128:{0x41200000|0x41200000|0}
// PON_TEST: poke=0x412000DC:{1500|0x7FFFFFFF|-1}
PON_FUNC(0x00084630) x87 AIHeader::EngageRange() {
    if (m_320 != 0.0f) {
        if (Actor_WeaponCheck_00049E2C(actor))
            return m_320;
        return 0.0f;
    }
    AIActor* weapon = actor->weapon;
    if (weapon == NULL)
        return 0.0f;
    if (weapon->weaponState != NULL && weapon->weaponState->stats != NULL)
        return (x87)weapon->weaponState->stats->engageRange;
    return 800.0f;
}

// Stops what the actor does: action 0xC (unless brain flag 0x20), clears brain
// flag 0x4000, resets the brain's two slots and its move (unless blocked, flag
// 0x400 or `keepMove`), and tells the squad the target's position (`pos`, else
// the target's own) with the target's entry in the brain's list.
// PON_FIXTURE stop: poke=0x40500008:{0|0x20|0x400|0x4000|0} poke=0x4050008C:{0|0x2000|0|0x8|0}
// PON_FIXTURE stop: poke=0x40500084:{0|0|0x8|0} poke=0x4F0002B4:{0x41000000|0x41000000|0} poke=0x4050027C:{0x41100000|0|0x41100000}
// PON_FIXTURE stop: poke=0x4100016C:0x41200000 poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
// PON_FIXTURE stop: poke=0x40300000:float poke=0x40300004:float poke=0x40300008:float
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x40300000},{0|1|0x100} ret=void seeds=128 use=header use=stop
PON_FUNC(0x00084696) void AIHeader::StopActing(const Vec3* pos, bool keepMove) {
    if (!(brain->flags & 0x20))
        actor->Action_000AF4C3(0xC, 4.0f);
    brain->flags &= ~0x4000u;
    brain->SetSlot_000978C6(0, -1);
    brain->SetSlot_00097888(0, -1);
    AIBrain* b = brain;
    if (!AI_Blocked(b, 13) && !(b->flags & 0x400) && !keepMove)
        b->SetMove_00097945(0, 0, 0);
    if (m_1B4 != NULL && brain->squad != NULL && !AI_Blocked(brain, 3)) {
        s32 entry = brain->list.Find_0009C227(m_1B4->header);
        Vec3 p = pos != NULL ? *pos : m_1B4->pos;
        brain->squad->Report_0009E19E(brain, m_1B4->header, p, entry);
    }
}

// Start of the actor's AI update: refreshes the position copy every 16th
// update, clears the strafe bit, moves the brain's pad and event words to
// their "previous" slots, decays the brain's push vector (+0x2E4) by 0.95 and
// marks a change of the control bits.
// PON_FIXTURE begin: poke=0x002EEC54:0x40900000 poke=0x409006B0:{0x20|0x31|0x7F} poke=0x4000014C:{0|0x11|0x2F}
// PON_FIXTURE begin: poke=0x4F00030C:{0x40|0|0x30} poke=0x400000A0:int poke=0x400000A4:int
// PON_FIXTURE begin: poke=0x40000178:0x40100000 poke=0x401006D4:{0|0x41000000|0x41000000} poke=0x41000060:{0|1}
// PON_FIXTURE begin: poke=0x40100680:{0|1|0} poke=0x40100684:{0|0|1} poke=0x40500320:int poke=0x40500328:int
// PON_FIXTURE begin: poke=0x405002E4:{0x3F800000|0x3D000000|0x3E000000|0} poke=0x405002E8:{0|0x3D000000|0x3F000000}
// PON_FIXTURE begin: poke=0x405002EC:{0|0x3D000000|0xBC000000} stub=0x00056CF8:f{1|0.03|0.04000000283122063|0.05}
// PON_TEST: conv=thiscall this=0x4F000100 ret=void seeds=128 use=header use=begin
PON_FUNC(0x000847AB) void AIHeader::BeginUpdate() {
    s32 now = AI_LevelTime();
    m_32C = 0;
    brain->m_338 = 0;
    if (((actor->id ^ now) & 0xF) == 0)
        GetPosition2(&m_22C);
    if (m_20C > now && (actor->m_A0 & 0x40000))
        actor->m_A0 &= ~0x40000u;
    AIAnimState* anim = actor->ai->m_6D4;
    if (anim != NULL && anim->m_60 != NULL)
        ExtendTime_000691DA(0x11);
    AIActor* a = actor;
    AIActorAI* ai = a->ai;
    if (ai != NULL && (ai->m_680 != NULL || ai->m_684 != NULL) && (a->m_A0 & 0x40000))
        a->m_A0 &= ~0x40000u;
    brain->prevPad = brain->pad;
    brain->pad = 0;
    brain->m_32C = brain->m_328;
    brain->m_328 = 0;
    m_27C = 0;
    m_B4w = 0;
    Vec3* push = &brain->push;
    push->x *= 0.95f;
    push->y *= 0.95f;
    push->z *= 0.95f;
    push = &brain->push;
    if (0.04f > Vec3_LengthSq_00056CF8(push)) {
        push->x = 0.0f;
        push->y = 0.0f;
        push->z = 0.0f;
    }
    a = actor;
    if ((a->m_A4 ^ a->m_A0) & 0xFBFFFFFF)
        a->m_A0 |= 0x4000000;
    g_aiUpdateBrain = NULL;
}

// The reaction time: header +0xAC when set, else 0.15 / 0.33 for the player
// (0.33 while recently engaged, locked on or with brain +0x230 above 0) and
// 0.33 / 0.11 for others (flinching or not).
// PON_TEST: conv=thiscall this=0x4F000100 ret=float seeds=256 use=header stub=0x000AF083:{1|1|1|1|0}
// PON_TEST: poke=0x4F0001AC:{0|0|0|0x3F000000|0x7FC00000|0} poke=0x4F000190:{0|0|5|2|0} poke=0x4F000194:{0|5|0|3|1}
// PON_TEST: poke=0x4F000444:{0|1|0} poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|500} poke=0x4F0002FC:{50|0}
// PON_TEST: poke=0x400003E0:{0|0|1} poke=0x40500230:{0|1|0x80|0x7F} poke=0x40500008:{0|0x10}
// PON_TEST: poke=0x4F00015C:{0x40500000|0x40500000|0x40500000|0}
PON_FUNC(0x0008491A) f32 AIHeader::ReactionTime() {
    if (m_AC != 0.0f)
        return m_AC;
    if (actor->IsPlayer_000AF083()) {
        s32 mode = headTrack.current;
        if (mode == 0)
            mode = headTrack.saved;
        if (mode != 5 && (m_344 != 0 || headTrack.current != 0 || headTrack.saved != 0)) {
            if (IsRecent(0x5A) || actor->lock != NULL || (s8)brain->m_230 > 0)
                return 0.33f;
        }
        return 0.15f;
    }
    AIBrain* b = brain;
    if (b != NULL && (b->flags & 0x10))
        return 0.33f;
    return 0.11f;
}

// ==== head tracking (header+0x64) ====================================================================

// Saves the head-tracking state (the RIM code pushes it around scripted looks).
// PON_TEST: conv=thiscall this=0x4F000100 ret=void poke=0x4F00012C:{0|3|7|0|9} poke=0x4F000130:{0|8|2|5|-1}
// PON_TEST: poke=0x4F00013C:int
PON_FUNC(0x000849BF) void AIHeadTrack::Push() {
    pushedTime = endTime;
    s32 mode = current;
    s32 effective = mode != 0 ? mode : saved;
    if (effective > 6)
        mode = saved;
    pushed = mode;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=void poke=0x4F00012C:{0|3|7|0|9} poke=0x4F000130:{0|8|2|5|-1}
// PON_TEST: poke=0x4F000134:int poke=0x4F000138:int
PON_FUNC(0x000849DF) void AIHeadTrack::Pop() {
    endTime = pushedTime;
    s32 mode = current;
    if (mode == 0)
        mode = saved;
    s32 restore = pushed;
    if (mode > 6) {
        saved = restore;
    } else {
        saved = 0;
        current = restore;
    }
}

// Sets the head-tracking mode: 0 stops (unless a mode above 6 is active),
// above 6 is kept on top of the current one; 2 looks at `point` (with `a4`),
// 3 follows `target`, 4 looks at `target`'s position (not at its own actor),
// 5 only sets the mode; `duration` > 0 ends it after that many updates.
// PON_FIXTURE track: poke=0x4F000130:{0|3|7|0|9|2} poke=0x4F000134:{0|8|2|5}
// PON_FIXTURE track: poke=0x41000000:int poke=0x41000004:int poke=0x41000008:int
// PON_FIXTURE track: poke=0x4000016C:{0x4F0000A0|0x40500000|0} poke=0x400000CC:float poke=0x400000D0:float
// PON_FIXTURE track: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|-7}
// PON_TEST: conv=thiscall this=0x4F000104 args={0|1|2|3|4|5|6|7|9},{0|0x40000000|0x40000000},{0|0x41000000},int,{0|0|30|-2}
// PON_TEST: ret=void seeds=512 use=track
PON_FUNC(0x00084A03) void AIHeadTrack::Set(s32 mode, AIActor* target, const Vec3* point, s32 a4, s32 duration) {
    if (mode == 4) {
        if (target != NULL) {
            AIHeader* header = target->header;
            if (header == NULL || &header->headTrack != this)
                goto set;
            mode = 0;
        }
    } else if (mode != 0) {
        if (mode > 6) {
            if (current <= 6)
                saved = current;
            current = mode;
            return;
        }
        goto set;
    }
    {
        s32 active = current;
        if (active == 0)
            active = saved;
        saved = 0;
        if (active <= 6)
            current = 0;
        return;
    }
set:
    if (current > 6)
        saved = mode;
    else
        saved = 0;
    current = mode;
    if (duration != 0)
        endTime = AI_LevelTime() + duration;
    else
        endTime = 0;
    if (mode == 5)
        return;
    if (mode == 3)
        followActor = target;
    if (mode == 4) {
        lookActor = target;
        point = &target->pos;
    } else {
        if (mode == 2)
            m_40 = a4;
        if (point == NULL)
            return;
    }
    this->point = *point;
}

// The direction the head tracking wants: the looked-at point for modes 1-6
// (+0x0C), the backward direction for modes 5 and 8 and unknown modes, and the
// backward direction turned by +-20..80 degrees for modes 9-16.
// PON_FIXTURE dir: poke=0x4F000190:{0|1|5|8|9|10|11|12|13|14|15|16|17|7|3} poke=0x4F000194:{0|6|9|16|5}
// PON_FIXTURE dir: poke=0x4F000170:float poke=0x4F000174:float poke=0x4F000178:float
// PON_FIXTURE dir: poke=0x40000060:float poke=0x40000064:float poke=0x40000068:float poke=0x4000014C:int
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40100000 ret=ptr seeds=256 use=header use=dir
// PON_TEST: execute=0x00113018,0x00112C99,0x00017DEF,0x0008333B,0x001F9FF4,0x001FA0A4
PON_FUNC(0x00084AD5) Vec3 AIHeader::HeadTrackDirection() {
    s32 mode = headTrack.current;
    if (mode == 0)
        mode = headTrack.saved;
    if (mode == 5)
        goto backward;
    mode = headTrack.current;
    if (mode == 0)
        mode = headTrack.saved;
    if (mode == 8)
        goto backward;
    mode = headTrack.current;
    if (mode == 0)
        mode = headTrack.saved;
    if (mode <= 6)
        return headTrack.lookAt;
    {
        mode = headTrack.current;
        if (mode == 0)
            mode = headTrack.saved;
        f32 offset;
        switch (mode) {
        case 9:
            offset = 20.0f;
            break;
        case 10:
            offset = 40.0f;
            break;
        case 11:
            offset = 60.0f;
            break;
        case 12:
            offset = 80.0f;
            break;
        case 13:
            offset = -20.0f;
            break;
        case 14:
            offset = -40.0f;
            break;
        case 15:
            offset = -60.0f;
            break;
        case 16:
            offset = -80.0f;
            break;
        default:
            RimTrace("Illegal headtrack mode (%d) for actor id %d\n", headTrack.current, actor->id);
            goto backward;
        }
        AIActor* a = actor;
        Vec3 dir;
        dir.x = 0.0f - a->matrix[2].x;
        dir.y = 0.0f - a->matrix[2].y;
        dir.z = 0.0f - a->matrix[2].z;
        HeadingToDirXZ(&dir, (f32)AI_WrapDegrees_00017DEF((f32)(dir.XZ().HeadingDegrees() + (x87)offset)));
        Vec3 r;     // the original turns a local and copies it out
        r.x = dir.x;
        r.y = dir.y;
        r.z = dir.z;
        return r;
    }
backward:
    AIActor* a = actor;
    Vec3 v;
    v.x = 0.0f - a->matrix[2].x;
    v.y = 0.0f - a->matrix[2].y;
    v.z = 0.0f - a->matrix[2].z;
    return v;
}

// Chooses what the head looks at (base mode, target and time; header `h` of
// the actor, its eye position and view direction) and returns the unit
// direction: the player keeps looking at its lock-on target; a flinching AI
// looks at its target (or along `dir` with brain flag 8); otherwise the
// nearest hostile within 22 degrees and 2000 units of the view (mode 4), else
// nothing (mode 5).
// PON_FIXTURE look: poke=0x40000178:0x40100000 poke=0x40100660:{0|0x41000000|0x41000000} poke=0x4100041C:0x41100000
// PON_FIXTURE look: poke=0x4110016C:0x4F000400 poke=0x4F000460:0x41100000 poke=0x002EEC54:0x40900000
// PON_FIXTURE look: poke=0x409006B0:{100|200} poke=0x4F0002FC:{90|100|0} stub=0x000AF083:{1|1|0|0|1|0}
// PON_FIXTURE look: poke=0x40500008:{0x10|0x12|0x18|0x10|0} poke=0x4F0002B4:{0x41200000|0|0x41200000|0x41200000}
// PON_FIXTURE look: poke=0x4120016C:0x4F000600 poke=0x4F000660:0x41200000 stub=0x0009C34F:{0|1|0}
// PON_FIXTURE look: stub=0x0004BDF5:{3|7|14|20} stub=0x00098C1E:{0|1|1|0x100} stub=0x0009C2D5:{0|1|1|1}
// PON_FIXTURE look: stub=0x0009D177:{0x41300000|0x41300000|0x41300000|0|0x41300000|0} poke=0x41300280:0x4F000800
// PON_FIXTURE look: poke=0x4F000860:0x41400000 poke=0x414000CC:float poke=0x414000D0:float poke=0x414000D4:float
// PON_FIXTURE look: stub=0x00017DC0:f{100|2e38|5|1e6} stub=0x001140BD:{0|1|1}
// PON_FIXTURE look: stub=0x000844BD:0x40300000 poke=0x40300000:float poke=0x40300004:float poke=0x40300008:float
// PON_FIXTURE look: stub=0x000833B8:f{172|100}
// PON_TEST: conv=thiscall this=0x4F000164 args=0x40200000,0x4F000100,float,float,float,float,float,float ret=ptr seeds=512
// PON_TEST: use=header use=look deref=0x00023E46:ecx:12 deref=0x001140BD:0:12 deref=0x001140BD:1:12 deref=0x001140BD:2:12
PON_FUNC(0x00084C9A) Vec3 AIHeadTrack::ChooseLook(AIHeader* h, Vec3 eye, Vec3 dir) {
    Vec3 v;
    if (h->actor->IsPlayer_000AF083() && h->actor->ai->m_660 != NULL && h->IsRecent(0x14)) {
        saved = 4;
        lookActor = h->actor->ai->m_660->actor;
        Vec3 tmp;
        point = *lookActor->header->GetEyePosition(&tmp);
        Vec3 tmp2;
        Vec3* e = h->GetEyePosition(&tmp2);
        v.x = point.x - e->x;
        v.y = point.y - e->y;
        v.z = point.z - e->z;
        v.Normalize_00023E46();
        s32 now = AI_LevelTime();
        endTime = AI_RandomRange_0004BDF5(3, 5) + now;
    }
    if (!h->actor->IsPlayer_000AF083() && (h->brain->flags & 0x10)) {
        if (h->m_1B4 == NULL) {
            Vec3* e = h->GetEyePosition(&eye);
            v.x = point.x - e->x;
            v.y = point.y - e->y;
            v.z = point.z - e->z;
        } else {
            h->brain->TargetVector_00098C1E(h, &point);
            if (!(h->brain->flags & 2) && !h->brain->Knows_0009C34F(h->m_1B4->header, -1, 8)) {
                if (h->brain->flags & 8) {
                    point.x = dir.x * 1000.0f + eye.x;
                    point.y = eye.y + dir.y * 1000.0f;
                    point.z = eye.z + dir.z * 1000.0f;
                } else if (h->m_1B4 != NULL) {
                    saved = 1;
                    s32 now = AI_LevelTime();
                    endTime = AI_RandomRange_0004BDF5(7, 15) + now;
                    h->brain->TargetVector_00098C1E(h->m_1B4->header, &point);
                    point.y = (f32)((x87)h->m_1B4->HeadHeight() + (x87)point.y);
                }
            } else {
                saved = 4;
                lookActor = h->m_1B4;
                s32 now = AI_LevelTime();
                endTime = AI_RandomRange_0004BDF5(14, 26) + now;
            }
            h->GetHeadPosition(&v);
            v.x = (v.x - point.x) * -1.0f;
            v.y = (v.y - point.y) * -1.0f;
            v.z = (v.z - point.z) * -1.0f;
        }
        v.Normalize_00023E46();
        Vec3* e = h->GetEyePosition(&eye);
        v.x = point.x - e->x;
        v.y = point.y - e->y;
        v.z = point.z - e->z;
        v.Normalize_00023E46();
        return v;
    }

    AIBrain* best = NULL;
    Vec3 back;
    back.x = dir.x * -1.0f;
    back.y = dir.y * -1.0f;
    back.z = dir.z * -1.0f;
    Vec3 far;
    far.x = dir.x * 2000.0f + eye.x;
    far.y = dir.y * 2000.0f + eye.y;
    far.z = dir.z * 2000.0f + eye.z;
    f32 bestDistance = 2.73e37f;
    for (AIBrain* other = g_aiGroup_002FBEA8.Next_0009D177(NULL); other != NULL;
         other = g_aiGroup_002FBEA8.Next_0009D177(other)) {
        if (!h->brain->IsHostile_0009C2D5(other))
            continue;
        if (h->actor->IsPlayer_000AF083()) {
            v = other->owner->actor->pos;
        } else if (!h->brain->TargetVector_00098C1E(other->owner, &v)) {
            continue;
        }
        if ((best == NULL || !(Vec3_DistanceSq_00017DC0(&eye, &v) > (x87)bestDistance)) &&
            Vec3_InCone(&v, &far, &back, 22.0f, 2000.0f)) {
            best = other;
            bestDistance = (f32)Vec3_DistanceSq_00017DC0(&eye, &v);
        }
    }
    bool player = h->actor->IsPlayer_000AF083();
    s32 now = AI_LevelTime();
    endTime = (player ? AI_RandomRange_0004BDF5(2, 5) : AI_RandomRange_0004BDF5(11, 15)) + now;
    if (best != NULL) {
        saved = 4;
        lookActor = best->owner->actor;
        player = h->actor->IsPlayer_000AF083();
        now = AI_LevelTime();
        endTime = (player ? AI_RandomRange_0004BDF5(6, 10) : AI_RandomRange_0004BDF5(13, 17)) + now;
    } else {
        saved = 5;
        now = AI_LevelTime();
        endTime = AI_RandomRange_0004BDF5(4, 8) + now;
    }
    return lookAt;
}

// ==== team entries and path corridors =================================================================

// The next usable entry of the actor's team (+0x1A0) after `start`: records of
// 0x18 bytes (+0x50 count, +0x80) with flag 2 and without 0x100 own +0x0E
// entries of 0x3C bytes from index +0x12 (+0x84). NULL when `start` is the last
// one; when `start` is not found the scan restarts at the first entry.
// PON_FIXTURE team: poke=0x40000060:0x40000000 poke=0x400001A0:0x41000000 poke=0x41000050:{3|2}
// PON_FIXTURE team: poke=0x41000080:0x41100000 poke=0x41000084:0x41200000
// PON_FIXTURE team: poke=0x41100000:{2|0x102|3|0} poke=0x4110000E:{2|1|0} poke=0x41100012:{0|5}
// PON_FIXTURE team: poke=0x41100018:2 poke=0x41100026:{1|3} poke=0x4110002A:{4|1}
// PON_FIXTURE team: poke=0x41100030:2 poke=0x4110003E:{3|2} poke=0x41100042:{7|0}
// PON_TEST: args=0x40000000,{0|0x41200000|0x4120003C|0x412000F0|0x41200078|0x4120012C|0x412001A4|0x41200001}
// PON_TEST: ret=ptr seeds=256 use=team
PON_FUNC(0x0008518D) AITeamEntry* AI_NextTeamEntry(AIHeader* h, AITeamEntry* start) {
    AITeam* team = h->actor->team;
    for (;;) {
        s32 n = team->recordCount;
        AITeamRecord* record = team->records;
        bool found = false;
        while (n > 0) {
            if ((record->flags & 2) && !(record->flags & 0x100)) {
                AITeamEntry* entry = (AITeamEntry*)((u8*)team->entries + record->first * 0x3C);
                if (start == NULL && record->count > 0)
                    return entry;
                for (s32 k = record->count; k > 0; k--) {
                    if (found)
                        return entry;
                    if (entry == start)
                        found = true;
                    entry = (AITeamEntry*)((u8*)entry + 0x3C);
                }
            }
            n--;
            record++;
        }
        if (found)
            return NULL;
        start = NULL;
    }
}

// The corridor slot (0-3) of the actor on its path object (header+0x2C8),
// -1 without one: the header's +0x300 when set, else the path's link list.
// PON_FIXTURE corr: poke=0x4000016C:0x4F000100 poke=0x4F0003C8:{0x41000000|0x41000000|0x41000000|0}
// PON_FIXTURE corr: poke=0x4F000400:{-1|-1|2|-1} poke=0x41000038:0x41100000 poke=0x411000C8:{0x41200000|0x41200000|0}
// PON_FIXTURE corr: poke=0x41200000:{0x40100000|0x40000000} poke=0x41200004:{1|3|0} poke=0x4120000C:{0x41300000|0}
// PON_FIXTURE corr: poke=0x41300000:{0x40000000|0x40200000} poke=0x41300004:{2|0} poke=0x4130000C:0
// PON_TEST: args=0x40000000 ret=int seeds=128 use=corr
PON_FUNC(0x00085205) s32 AI_CorridorSlot(AIActor* actor) {
    AIHeader* h = actor->header;
    AIPathRef* path = h->m_2C8;
    if (path == NULL)
        return -1;
    s32 slot = h->m_300;
    if (slot != -1)
        return slot;
    for (AIPathLink* link = path->m_38->links; link != NULL; link = link->next)
        if (link->actor == actor)
            return link->slot;
    return -1;
}

// The corridor point of the actor's slot (zero without one); returns `out`.
// PON_TEST: args=0x40400000,0x40000000 ret=ptr seeds=128 use=corr stub=0x00085205:{0|1|-1|3|2}
// PON_TEST: poke=0x41100080:float poke=0x41100084:float poke=0x41100088:float poke=0x41100090:float
// PON_TEST: poke=0x41100094:float poke=0x41100098:float poke=0x411000A0:float poke=0x411000A4:float
// PON_TEST: poke=0x411000A8:float poke=0x411000B0:float poke=0x411000B4:float poke=0x411000B8:float
PON_FUNC(0x00085242) Vec3* AI_CorridorPoint(Vec3* out, AIActor* actor) {
    AIPathRef* path = actor->header->m_2C8;
    if (path == NULL) {
        out->y = 0.0f;
        out->z = 0.0f;
        out->x = 0.0f;
        return out;
    }
    AIPathInfo* info = path->m_38;
    s32 slot = AI_CorridorSlot(actor);
    if (slot == -1) {
        out->y = 0.0f;
        out->z = 0.0f;
        out->x = 0.0f;
        return out;
    }
    out->y = info->points[slot].y;
    out->z = info->points[slot].z;
    out->x = info->points[slot].x;
    return out;
}

// Whether corridor slot `i` is in use (+0x8C not 1e8) and at least 50.001 wide.
// PON_TEST: conv=thiscall this=0x41000000 args={0|1|2|3|-1} ret=bool seeds=96 poke=0x41000038:{0x41100000|0}
// PON_TEST: poke=0x4110008C:{0x4CBEBC20|0|0x7FC00000} poke=0x4110009C:{0|0x4CBEBC20} poke=0x411000AC:0x3F800000
// PON_TEST: poke=0x411000BC:0x4CBEBC20 poke=0x41100070:{0x42480106|0x42480105|0x7FC00000|0x42C80000}
// PON_TEST: poke=0x41100074:{0x42480000|0x42C80000} poke=0x41100078:0x43480000 poke=0x4110007C:0
PON_FUNC(0x000852C0) bool AIPathRef::SlotUsable(s32 i) {
    AIPathInfo* info = m_38;
    if (info == NULL || i < 0)
        return false;
    if (info->points[i].w == 1e8f)
        return false;
    if (50.001f > info->widths[i])
        return false;
    return true;
}

// PON_TEST: conv=thiscall this=0x41000000 args={0|1|2|3|-1} ret=bool seeds=96 poke=0x41000038:{0x41100000|0}
// PON_TEST: poke=0x4110008C:{0x4CBEBC20|0|0x7FC00000} poke=0x4110009C:{0|0x4CBEBC20} poke=0x411000AC:0x3F800000
// PON_TEST: poke=0x411000BC:0x4CBEBC20
PON_FUNC(0x00085302) bool AIPathRef::SlotUsed(s32 i) {
    AIPathInfo* info = m_38;
    if (info == NULL)
        return false;
    if (i < 0)
        return false;
    if (info->points[i].w == 1e8f)
        return false;
    return true;
}

// PON_TEST: conv=thiscall this=0x41000000 ret=bool poke=0x41000038:{0x41100000|0|0x41100000}
// PON_TEST: poke=0x411000C0:{0x43170000|0x43160000|0x7FC00000|0}
PON_FUNC(0x00085333) bool AIPathRef::IsNarrow() {
    return m_38 != NULL && 151.0f > m_38->m_C0;
}

// Whether the actor's corridor point lies to the right of its backward direction.
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=128 use=header use=corr
// PON_TEST: poke=0x40000060:float poke=0x40000068:float poke=0x41100080:float poke=0x41100088:float
// PON_TEST: poke=0x41100090:float poke=0x41100098:float poke=0x411000A0:float poke=0x411000A8:float
// PON_TEST: execute=0x00085242,0x00085205,0x000832F9
PON_FUNC(0x00085351) bool AIHeader::CorridorOnRight() {
    AIActor* a = actor;
    Vec3 back;
    back.x = 0.0f - a->matrix[2].x;
    back.y = 0.0f - a->matrix[2].y;
    back.z = 0.0f - a->matrix[2].z;
    Vec3 point;
    AI_CorridorPoint(&point, a);
    return Vec3_CrossSignXZ(&point, &back) > 0.0f;
}

// The neighbouring corridor slot (wrapping 0-3).
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|0x100} ret=int use=header stub=0x00085205:{0|1|2|3|-1|4|-2}
PON_FUNC(0x000853AD) s32 AIHeader::NextCorridorSlot(bool back) {
    s32 slot = AI_CorridorSlot(actor) + (back ? -1 : 1);
    if (slot == -1)
        slot = 3;
    if (slot == 4)
        slot = 0;
    return slot;
}

// PON_TEST: conv=thiscall this=0x41000000 args=0x40100000,{0|1|2|3} ret=ptr seeds=96 poke=0x41000038:{0x41100000|0}
// PON_TEST: poke=0x41100080:float poke=0x41100084:float poke=0x41100088:float poke=0x41100090:float
// PON_TEST: poke=0x41100094:float poke=0x41100098:float poke=0x411000B0:float poke=0x411000B4:float
PON_FUNC(0x000853D7) Vec3 AIPathRef::SlotPoint(s32 i) {
    Vec3 v;
    if (m_38 == NULL) {
        v.y = 0.0f;
        v.z = 0.0f;
        v.x = 0.0f;
        return v;
    }
    AIPathInfo* info = m_38;
    v.y = info->points[i].y;
    v.z = info->points[i].z;
    v.x = info->points[i].x;
    return v;
}

// PON_TEST: conv=thiscall this=0x41000000 args={0|1|3} ret=float poke=0x41000038:{0x41100000|0}
// PON_TEST: poke=0x4110008C:float poke=0x4110009C:float poke=0x411000BC:float
PON_FUNC(0x0008542C) f32 AIPathRef::SlotW(s32 i) {
    AIPathInfo* info = m_38;
    if (info == NULL)
        return 0.0f;
    return info->points[i].w;
}

// Whether a usable, wide enough corridor slot points against `dir`.
// PON_TEST: conv=thiscall this=0x41000000 args=0x40100000 ret=bool seeds=256 poke=0x41000038:0x41100000
// PON_TEST: poke=0x41100080:float poke=0x41100084:float poke=0x41100088:float poke=0x4110008C:{0|0x4CBEBC20}
// PON_TEST: poke=0x41100090:float poke=0x41100094:float poke=0x41100098:float poke=0x4110009C:{0x4CBEBC20|0}
// PON_TEST: poke=0x411000A0:float poke=0x411000A4:float poke=0x411000A8:float poke=0x411000AC:{0|0x4CBEBC20}
// PON_TEST: poke=0x411000B0:float poke=0x411000B4:float poke=0x411000B8:float poke=0x411000BC:0
// PON_TEST: poke=0x41100070:{0x42C80000|0x42480000} poke=0x41100074:{0x42C80000|0x7FC00000} poke=0x41100078:0x42C80000
// PON_TEST: poke=0x4110007C:{0x42480106|0} poke=0x40100000:float poke=0x40100004:float poke=0x40100008:float
PON_FUNC(0x0008544C) bool AIPathRef::AnySlotFacing(const Vec3* dir) {
    AIPathInfo* info = m_38;
    for (s32 i = 0; i < 4; i++) {
        if (info->points[i].w != 1e8f && !(50.001f > info->widths[i])) {
            AIPoint* p = &info->points[i];
            if (0.0f > p->z * dir->z + p->y * dir->y + p->x * dir->x)
                return true;
        }
    }
    return false;
}

// The actor's corridor: its slot's point, the slot's corner and the next
// slot's corner (wrapping), and both half-widths (12). The player test result
// is not used.
// PON_TEST: args=0x40000000,0x40100000,0x40200000,0x40300000,0x40400000,0x40500000 ret=void seeds=128 use=corr
// PON_TEST: stub=0x00085205:{0|1|-1|3|2} stub=0x000AF083:{0|1}
// PON_TEST: poke=0x41100000:float poke=0x41100004:float poke=0x41100008:float poke=0x4110000C:float
// PON_TEST: poke=0x41100018:float poke=0x41100024:float poke=0x41100028:float poke=0x41100080:float
// PON_TEST: poke=0x41100090:float poke=0x411000B0:float poke=0x411000B8:float
PON_FUNC(0x000854C2) void AI_GetCorridor(AIActor* actor, Vec3* point, Vec3* corner, Vec3* nextCorner, f32* halfWidth,
                                         f32* halfWidth2) {
    actor->IsPlayer_000AF083();
    AIPathRef* path = actor->header->m_2C8;
    if (path == NULL)
        return;
    AIPathInfo* info = path->m_38;
    s32 slot = AI_CorridorSlot(actor);
    if (slot == -1)
        slot = 0;
    point->x = info->points[slot].x;
    point->y = info->points[slot].y;
    point->z = info->points[slot].z;
    *corner = info->corners[slot];
    slot++;
    *nextCorner = info->corners[slot % 4];
    *halfWidth = 12.0f;
    *halfWidth2 = 12.0f;
}

// A path event of the actor (+0x2AC flags): 0x1000 barks 0x3D and queues two
// brain actions; 0x4000 gives a grenade; 0x40000 / 0x8000 queue others; then
// brain event 5.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void seeds=128 use=header poke=0x4F0003AC:{0|0x41000000}
// PON_TEST: poke=0x41000000:{0x1000|0x4000|0x44000|0x40000|0x8000|0|0x5000|0xFFFFFFFF} poke=0x40500332:{0|1}
// PON_TEST: poke=0x4F000424:int
PON_FUNC(0x00085570) void AIHeader::OnPathEvent() {
    brain->Queue_000978F3(2, -1);
    if (m_2AC == NULL)
        return;
    if (m_2AC->flags & 0x1000) {
        AI_Bark(actor, 0x3D, actor, 0, FALSE);
        brain->Action_0009A12C(0x31, 5, 0x1E, 2);
        brain->Action_0009A12C(0x31, 4, 0x1E, 2);
    }
    u32 flags = m_2AC->flags;
    if (flags & 0x4000) {
        grenades++;
        brain->Action_0009A12C(0x2D, 0x34, 0, 2);
        if (m_2AC->flags & 0x40000)
            brain->Action_0009A12C(0xD, 0, 0, 2);
    } else if (flags & 0x40000) {
        if (!(brain->m_330 & 0x10000))
            brain->Action_0009A12C(0xD, 0, 0, 2);
    } else if (flags & 0x8000) {
        brain->Action_0009A12C(0x1F, 0xA, 0x12, 2);
    }
    brain->Event_00097D02(5);
}

// Whether the brain's owner is past `target` along its corridor by more than
// `margin` (or within the owner's engagement range of it); true without a slot.
// PON_FIXTURE past: poke=0x40500280:0x4F000100 stub=0x00085205:{-1|0|1|2} stub=0x0009C34F:{0|1|1|1}
// PON_FIXTURE past: poke=0x4F000420:{0|0x42C80000|0x7FC00000|0} poke=0x400000CC:float poke=0x400000D0:float
// PON_FIXTURE past: poke=0x400000D4:float stub=0x00017DC0:f{10|1e5|20000} execute=0x00085242
// PON_FIXTURE past: out=0x00098C1E:1@0:float out=0x00098C1E:1@4:float out=0x00098C1E:1@8:float
// PON_TEST: conv=thiscall this=0x40500000 args={0|0x41000000|0x41000000},float ret=bool seeds=256 use=header use=corr use=past
// PON_TEST: poke=0x41100080:float poke=0x41100084:float poke=0x41100088:float
PON_FUNC(0x00085637) bool AIBrain::IsPastTarget(AIHeader* target, f32 margin) {
    if (AI_CorridorSlot(owner->actor) == -1)
        return true;
    if (target == NULL)
        return false;
    if (!Knows_0009C34F(target, -1, 0x22))
        return false;
    Vec3 axis;
    AI_CorridorPoint(&axis, owner->actor);
    Vec3 tv;
    TargetVector_00098C1E(target, &tv);
    AIHeader* o = owner;
    if (o->m_320 > 0.0f) {
        f32 range2 = (f32)((x87)o->m_320 * (x87)o->m_320);
        if ((x87)range2 > Vec3_DistanceSq_00017DC0(&tv, &o->actor->pos))
            return true;
    }
    f32 a = tv.y * axis.y + tv.z * axis.z + tv.x * axis.x;
    Vec3* p = &o->actor->pos;
    f32 b = p->y * axis.y + p->z * axis.z + p->x * axis.x + margin;
    return a > b;
}

// Puts the header's actor into corridor slot `slot` (the path's slot mask +0xC4
// and its link; +0x300 keeps it without a link).
// PON_TEST: args=0x4F000100,{0|1|2|3} ret=void seeds=128 use=header use=corr poke=0x411000C4:int
PON_FUNC(0x0008574C) void AI_SetCorridorSlot(AIHeader* h, s32 slot) {
    AIPathRef* path = h->m_2C8;
    AIActor* a = h->actor;
    if (path == NULL)
        return;
    AIPathInfo* info = path->m_38;
    AIPathLink* link = info->links;
    while (link != NULL && link->actor != a)
        link = link->next;
    if (link == NULL) {
        h->m_300 = slot;
        return;
    }
    if (link->slot != -1)
        info->slotMask &= (u8)~(u8)(1 << link->slot);
    info->slotMask |= (u8)(1 << slot);
    link->slot = slot;
    h->m_300 = slot;
}

// PON_TEST: args=int,int,int ret=void
PON_FUNC(0x000857BB) void AI_GroupCall(s32 a, s32 b, s32 c) {
    g_aiGroup_002FBEA8.Fn_0009CBDB(a, b, c);
}

// Default brain values of a header (also called by SX2AI.cpp's creator).
// PON_TEST: args={0|0x4F000100} ret=void
PON_FUNC(0x000857D2) void AI_ResetHeader(AIHeader* h) {
    if (h == NULL)
        return;
    h->m_270 = 0;
    h->m_C0 = 8000.0f;
    h->m_C4 = 1.0f;
    h->m_210 = 1.0f;
    h->m_C8 = 63.0f;
    h->m_31C = g_aiMeleeVortex;
    h->m_318 = g_aiHeader318Default;
    h->m_320 = 0.0f;
}

// PON_TEST: ret=ptr poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x40000000} poke=0x4000016C:0x4F000100
// PON_TEST: poke=0x4F0002B4:int
PON_FUNC(0x00085845) AIActor* AI_PlayerTarget() {
    AIActor* player = (AIActor*)g_gamePointers->playerActor;
    if (player == NULL)
        return NULL;
    return player->header->m_1B4;
}

// PON_TEST: ret=ptr poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x40000000} poke=0x4000016C:int
PON_FUNC(0x00085862) AIHeader* AI_PlayerHeader() {
    AIActor* player = (AIActor*)g_gamePointers->playerActor;
    if (player == NULL)
        return NULL;
    return player->header;
}

// ==== line of sight ===================================================================================

// Whether the line from `a` to `b` is blocked: from their AI's eye points
// (+0x760), else their positions raised by 1.7 times a's height (+0x12C; the
// original uses a's height for b too) unless `atFeet`, else (when zero) their
// +0x120 points. The hit collider goes to a's header (+0x348); actors of one
// team pass their team to the sweep.
// PON_FIXTURE los: poke=0x40000178:{0|0x41000000} poke=0x40100178:{0|0x41100000|0} poke=0x41000760:float
// PON_FIXTURE los: poke=0x41000764:float poke=0x41000768:float poke=0x41100760:{0|0x3F800000} poke=0x41100764:0
// PON_FIXTURE los: poke=0x41100768:0 poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float
// PON_FIXTURE los: poke=0x400001CC:{0|0x3F800000|0x7FC00000} poke=0x401000CC:{0|0x42C80000} poke=0x401000D0:0
// PON_FIXTURE los: poke=0x401000D4:0 poke=0x40000120:float poke=0x40100120:float poke=0x40000124:float
// PON_FIXTURE los: poke=0x400001A0:{0x41200000|0x41300000} poke=0x401001A0:0x41200000
// PON_FIXTURE los: poke=0x4000016C:{0x4F000100|0} stub=0x00059611:{0|1|0|0|1} stub=0x00046D8A:0x41400000
// PON_FIXTURE los: stub=0x00047263:{0x41500000|0x41600000} poke=0x415000BC:{1|3} poke=0x416000BC:{0|2}
// PON_FIXTURE los: poke=0x002EF594:0x40800000 poke=0x40800180:{0|1}
// PON_TEST: args=0x40000000,0x40100000,{0|1|0x100} ret=int seeds=256 use=los deref=0x00047263:0:12 deref=0x00047263:1:12
PON_FUNC(0x00085879) BOOL Actor_LOSBlocked(AIActor* a, AIActor* b, bool atFeet) {
    BOOL blocked = 0;
    Vec3 from;
    if (a->ai != NULL) {
        from = a->ai->eye;
    } else {
        from = a->pos;
        if (!atFeet)
            from.y = a->height * 1.7f + a->pos.y;
    }
    Vec3 to;
    if (b->ai != NULL) {
        to = b->ai->eye;
    } else {
        to = b->pos;
        if (!atFeet)
            to.y = a->height * 1.7f + b->pos.y;
    }
    if (Vec3_IsZero_00059611(&from))
        from = a->m_120;
    if (Vec3_IsZero_00059611(&to))
        to = b->m_120;
    SX3Collide* c = SX3Collide_GetDefault();
    SX3Collide* hit = AI_Sweep_00047263(&from, &to, 0.0f, a->team == b->team ? &a->team : NULL, 0, 0, c,
                                        0xF001, 0x20001000, 0, 0, 0, 0);
    if (hit->flags & 1) {
        blocked = 1;
        AIHeader* h = a->header;
        if (h != NULL)
            h->m_348 = hit;
        if (g_debugSettings->drawCollision != 0) {
            Vec3 size;
            size.x = 14.0f;
            size.y = 0.0f;
            size.z = 0.0f;
            AI_DebugDraw_00023ECD(4, NULL, &hit->firstHitPos, size, 0, 0, 5.0f);
        }
    }
    return blocked;
}

// Whether the line between two points is blocked (`team` is passed by address).
// PON_TEST: args=0x40000000,0x40100000,{0|0x41200000} ret=int seeds=128 stub=0x00046D8A:0x41400000
// PON_TEST: poke=0x40000000:float poke=0x40000004:float poke=0x40000008:float poke=0x40100000:float
// PON_TEST: poke=0x40100004:float poke=0x40100008:float stub=0x00047263:{0x41500000|0x41600000}
// PON_TEST: poke=0x415000BC:{1|3} poke=0x416000BC:{0|2} poke=0x002EF594:0x40800000 poke=0x40800180:{0|1}
// PON_TEST: deref=0x00047263:0:12 deref=0x00047263:1:12 deref=0x00047263:3:4
PON_FUNC(0x00085A70) BOOL AI_LineBlocked(const Vec3* from, const Vec3* to, AITeam* team) {
    Vec3 a = *from;
    Vec3 b = *to;
    BOOL blocked = 0;
    SX3Collide* c = SX3Collide_GetDefault();
    SX3Collide* hit = AI_Sweep_00047263(&a, &b, 0.0f, team != NULL ? &team : NULL, 0, 0, c, 0xF001, 0x20001000, 0,
                                        0, 0, 0);
    if (hit->flags & 1) {
        blocked = 1;
        if (g_debugSettings->drawCollision != 0) {
            Vec3 size;
            size.x = 14.0f;
            size.y = 0.0f;
            size.z = 0.0f;
            AI_DebugDraw_00023ECD(4, NULL, &hit->firstHitPos, size, 0, 0, 5.0f);
        }
    }
    return blocked;
}

// PON_TEST: args=0x40000000 ret=void poke=0x4000016C:0x4F000100
PON_FUNC(0x00085B47) void AI_ClearTarget(AIActor* actor) {
    AIHeader* h = actor->header;
    h->m_1B4 = NULL;
    h->m_1CC = 0;
    h->m_1D0 = 0;
    h->m_220 = 0;
}

// ==== routes ==============================================================================================

// Plans the actor's route: to `goal` (keeping its flags in +0x18C), or along
// the current path event (+0x2AC), or by the team `team` (-1: its own).
// PON_FIXTURE route: poke=0x4000016C:0x4F000100 poke=0x400001A0:0x41000000 poke=0x400001AC:float
// PON_FIXTURE route: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x41100000 poke=0x4110009C:0x41200000
// PON_FIXTURE route: poke=0x4F0003AC:{0|0x41300000|0x41300000} poke=0x4F0003A4:{0|0x41400000|0x41400000}
// PON_FIXTURE route: poke=0x41300000:{0|8|0} poke=0x41300004:float poke=0x41300008:float poke=0x4130000C:float
// PON_FIXTURE route: poke=0x4130001A:{0|1|1} poke=0x41300038:0x41500000 poke=0x41400000:{5|0}
// PON_FIXTURE route: poke=0x41400004:{0|0x41000000|0x41600000} poke=0x41400008:0x41700000 poke=0x41700000:{0|2}
// PON_FIXTURE route: poke=0x4F0001B0:int poke=0x4F0003BC:{0|0x41300000} poke=0x4F00028C:{0|0x10000|0x8000000}
// PON_FIXTURE route: poke=0x41800000:int stub=0x000977F3:{0|1|1} stub=0x000966E3:{0|1|1}
// PON_FIXTURE route: out=0x000977F3:7:{0x41800000|0|0x41800000}
// PON_TEST: args=0x40000000,{0|0|0x41800000},{-1|0|2} ret=void seeds=256 use=route
PON_FUNC(0x00085B6C) void AI_PlanRoute(AIActor* actor, s32* goal, s32 team) {
    AIHeader* h = actor->header;
    bool found = false;
    AITeam* target;
    if (team != -1)
        target = (AITeam*)((u8*)((GamePointers13CView*)g_gamePointers->m_13C)->teams + team * 0xF0);
    else
        target = actor->team;
    u8 buffer[0x100];
    if (goal != NULL) {
        AITeam* own = actor->team;
        found = Route_000977F3(own, &actor->pos, actor->m_1AC, h->m_B8, goal, 0, buffer, &goal,
                               own == target ? NULL : target);
        if (found)
            h->m_B1 &= ~1;
        if (goal != NULL)
            h->m_18C ^= ((u32)*goal << 16 ^ h->m_18C) & 0xCE0000;
    } else if (h->m_2AC == NULL) {
        found = Route_000977F3(target, &actor->pos, actor->m_1AC, h->m_B8, NULL, 0, buffer, &goal, NULL);
    } else {
        AIRouteState* state = h->m_2A4;
        AIPathEvent* event = h->m_2AC;
        AITeam* from = state != NULL ? state->team : actor->team;
        if (event->m_1A != 0) {
            found = RouteTo_000966E3(from, event, &h->m_2B0, buffer, -1.0f, h->m_B1 & 1);
        } else {
            if (state == NULL)
                return;
            state->m_02 = state->m_00 - 1;
        }
        if (!found)
            return;
        AIPathEvent* node = (event->flags & 8) ? event->link : event;
        if (h->m_2BC != node)
            h->m_2BC = node;
        h->m_2B0 = event->pos;
    }
    if (found) {
        h->m_1D0 = 0;
        h->m_220 = 0;
        AITeam* via = h->m_2A4 != NULL && h->m_2A4->team != NULL ? h->m_2A4->team : actor->team;
        RouteStart_000965E2(h, via, buffer);
        if (h->m_2A4->info->flags & 2) {
            h->m_18C = (h->m_18C & ~0x40000u) | 0x8000000;
        } else {
            h->m_18C &= ~0x8000000u;
            if (h->m_18C & 0xFFFF0000)
                return;
            h->m_18C |= 0x40000;
        }
    }
}

// Takes the actor off the path object `info`: stops its move (header states
// 4), frees its link and clears its slot bit, and clears the header's path.
// PON_FIXTURE leave: poke=0x4000016C:0x4F000100 poke=0x4F000415:{4|0|0} poke=0x4F000414:{0|4|0}
// PON_FIXTURE leave: poke=0x411000C8:{0x41200000|0x41300000|0} poke=0x41200000:{0x40000000|0x40100000}
// PON_FIXTURE leave: poke=0x41200004:{1|-1|3} poke=0x41200008:{0|0x3F800000|0x7FC00000} poke=0x4120000C:{0|0x41300000}
// PON_FIXTURE leave: poke=0x41300000:0x40000000 poke=0x41300004:2 poke=0x41300008:0 poke=0x4130000C:0
// PON_FIXTURE leave: poke=0x411000C4:int poke=0x002EFB0C:0x7C100000
// PON_TEST: args={0x41100000|0x41100000|0},0x40000000 ret=void seeds=128 use=header use=leave
PON_FUNC(0x00085D77) void AI_LeavePath(AIPathInfo* info, AIActor* actor) {
    AIHeader* h = actor->header;
    if (h->m_315 == 4 || h->m_314 == 4)
        h->brain->SetMove_00097945(1, 0, 0);
    if (info == NULL)
        return;
    AIPathLink* prev = NULL;
    AIPathLink* link = info->links;
    if (link != NULL) {
        while (link->actor != actor) {
            prev = link;
            link = link->next;
            if (link == NULL)
                break;
        }
        if (link != NULL) {
            s32 slot = link->slot;
            if (slot != -1) {
                u8 mask = ~(u8)(1 << slot);
                if (link->side == 0.0f)
                    info->slotMask &= mask;
                else
                    info->slotMask2 &= mask;
            }
            if (prev == NULL)
                info->links = link->next;
            else
                prev->next = link->next;
            g_pfnFree(link);
        }
    }
    actor->header->m_2C8 = NULL;
    actor->header->m_300 = -1;
}

// The fill of the weapon in hand's clip (clip / clip size; 1 without one or
// for class 0x13), unrounded.
// PON_TEST: args=0x40000000 ret=double seeds=96 poke=0x40000420:{0|0x41000000|0x41000000|0x41000000}
// PON_TEST: poke=0x4100043C:{0x41100000|0|0x41100000} poke=0x41000144:0x41200000 poke=0x41200028:{0x13|1|2}
// PON_TEST: poke=0x4110009C:{7|0|0xFFFF|30} poke=0x41100128:0x41300000 poke=0x41300030:{30|7|-4}
PON_FUNC(0x00085E40) x87 AI_ClipFill(AIActor* actor) {
    AIActor* weapon = actor->weapon;
    if (weapon != NULL && weapon->weaponState != NULL && weapon->typeInfo->m_28 != 0x13)
        return (x87)weapon->weaponState->clip / (x87)weapon->weaponState->stats->clipSize;
    return 1.0f;
}

// Allocates the actor's 0x78-byte "aimdata" (+0x3E8).
// PON_TEST: args=0x40000000 ret=void poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x41000000|0x41100000}
PON_FUNC(0x00085E89) void AI_CreateAimData(AIActor* actor) {
    AIAimData* aim = (AIAimData*)g_pfnAlloc(0x78, "aimdata");
    actor->aim = aim;
    memset(aim, 0, 0x78);
}

// The hit chance of `shooter` with `weapon` (+0x64 of its aim data): 1 within
// the weapon's minimum range, falling off over its range span, plus terms of
// the aim's +0x60 / +0x68 (and for the player a drift +0x74 grown by `moving`).
// The player without a lock-on gets the weapon's fixed value.
// PON_FIXTURE acc: poke=0x40100000:0x40100000 poke=0x4010043C:0x41000000 poke=0x41000128:0x41100000
// PON_FIXTURE acc: poke=0x41100000:float poke=0x41100004:{0x42C80000|0x447A0000|0} poke=0x41100008:{0x44FA0000|0x3F800000|0|0xC47A0000}
// PON_FIXTURE acc: poke=0x4110001C:int poke=0x41100024:float poke=0x41100028:float poke=0x41100050:float poke=0x41100054:float
// PON_FIXTURE acc: poke=0x40200060:{0|0x3F000000|0x80000000|0xBF800000} poke=0x40200068:{0|3|-2}
// PON_FIXTURE acc: poke=0x40200074:{0|0x3E800000|0x80000000|0x40000000} poke=0x40200064:int
// PON_FIXTURE acc: stub=0x000AF083:{1|1|0|1|0} poke=0x400003E0:{0|0x41200000|0x41200000} poke=0x4120000C:float
// PON_FIXTURE acc: poke=0x41200010:float poke=0x41200014:float poke=0x400000CC:float poke=0x400000D0:float
// PON_FIXTURE acc: poke=0x400000D4:float poke=0x002EEC5C:0x40C00000 poke=0x40C002AC:0x40C10000 poke=0x40C100DC:{0|0|1}
// PON_FIXTURE acc: poke=0x4000016C:0x4F000100 poke=0x4F0002B4:{0x41300000|0|0x41300000} poke=0x413000CC:float
// PON_FIXTURE acc: poke=0x413000D0:float poke=0x413000D4:float execute=0x00019E36,0x001F91A8
// For other actors the clamp of the fall-off to 1 cannot run: it needs
// (length - minRange) / span < 0, but a length below minRange (the float
// comparison rounds monotonically) took the "certain" branch, and with a
// negative span the length (a square root, never below 0) exceeds the span,
// which returned 0 before.
// PON_TEST: args=0x40200000,{0x40100000|0x40100000|0},0x40000000,{0|1|0x100} ret=void seeds=512 use=acc
// PON_TEST: dead=0x000860F8-0x000860FA
PON_FUNC(0x00085EAE) void AI_UpdateHitChance(AIAimData* aim, AIActor* weapon, AIActor* shooter, bool moving) {
    if (aim == NULL || weapon == NULL)
        return;
    AIWeaponStats* stats = weapon->weaponState->stats;
    f32 minRange = stats->minRange;
    f32 span = stats->rangeSpan;
    f32 k24 = stats->m_24;
    f32 drift = stats->drift;
    if (!moving)
        drift = 0.0f;
    f32 zero = 0.0f;
    if (shooter->IsPlayer_000AF083() && shooter->lock == NULL) {
        *(u32*)&aim->hitChance = *(u32*)&stats->m_1C;
        return;
    }
    if (shooter->IsPlayer_000AF083()) {
        Vec3 d;
        d.x = shooter->lock->aim.x - shooter->pos.x;
        d.y = shooter->lock->aim.y - shooter->pos.y;
        d.z = shooter->lock->aim.z - shooter->pos.z;
        x87 length = AI_Vec3Length_00019E36(&d);
        f32 lengthF = (f32)length;
        if ((x87)stats->minRange > length || g_aiViewport_002EEC5C->blender->m_DC != 0)
            goto certain;
        f32 t = 1.0f - (lengthF - minRange) / span;
        if (t > 1.0f)
            t = 1.0f;
        if (0.0f > t)
            t = 0.0f;
        if (aim->m_60 == 0.0f)
            aim->m_74 = 0.0f;
        f32 prev = aim->m_74;
        if (prev == 0.0f)
            prev = zero;
        f32 sum = stats->m_00 * aim->m_60 + prev;
        aim->m_74 = aim->m_74 + drift;
        aim->hitChance = ((f32)aim->m_68 * k24 + sum) * stats->m_50 + t;
        if (aim->hitChance > 1.0f)
            aim->hitChance = 1.0f;
        if (0.0f > aim->hitChance)
            aim->hitChance = 0.0f;
        return;
    }
    {
        AIActor* target = shooter->header->m_1B4;
        if (target == NULL) {
            aim->hitChance = 0.0f;
            return;
        }
        Vec3 d;
        d.x = target->pos.x - shooter->pos.x;
        d.y = target->pos.y - shooter->pos.y;
        d.z = target->pos.z - shooter->pos.z;
        x87 length = AI_Vec3Length_00019E36(&d);
        f32 lengthF = (f32)length;
        if ((x87)stats->minRange > length)
            goto certain;
        if (lengthF > span) {
            aim->hitChance = 0.0f;
            return;
        }
        f32 t = 1.0f - (lengthF - minRange) / span;
        if (t > 1.0f)
            t = 1.0f;
        f32 v = (aim->m_60 * stats->m_00 + (f32)aim->m_68 * k24) * stats->m_54 + t;
        aim->hitChance = v;
        if (v > 1.0f)
            aim->hitChance = 1.0f;
        if (0.0f > aim->hitChance)
            aim->hitChance = 0.0f;
        return;
    }
certain:
    aim->hitChance = 1.0f;
}

// Scatters the aim point `target` of `weapon`'s owner by the weapon's spread
// (owner stat 0 times +0x0C and the header's +0x210) times the miss chance,
// plus a second spread (+0x14) when the aim's +0x5C exceeds the weapon's
// +0x10; each axis is limited to the spread. The state's +0x118 gets the spread used.
// PON_FIXTURE scatter: poke=0x400003F4:0x40000000 poke=0x4000016C:0x4F000100 poke=0x4000043C:0x41000000
// PON_FIXTURE scatter: poke=0x41000128:0x41100000 poke=0x4110000C:float poke=0x41100010:{0x3F000000|0x7FC00000|0}
// PON_FIXTURE scatter: poke=0x41100014:float poke=0x4F000310:{0x3F800000|0x40000000|0x3E800000}
// PON_FIXTURE scatter: poke=0x40100064:{0|0x3F000000|0x3F800000|0x3E99999A} poke=0x4010005C:{0x3F800000|0|0x3F000001}
// PON_FIXTURE scatter: poke=0x40200000:float poke=0x40200004:float poke=0x40200008:float
// PON_FIXTURE scatter: stub=0x00021E6B:f{1|2.5|0.333333333333|10} stub=0x0004BE19:f{0.25|-0.5|0.49999|-0.125|0}
// PON_TEST: args=0x40000000,0x40100000,0x40200000 ret=void seeds=256 use=scatter
PON_FUNC(0x0008613D) void AI_ScatterAim(AIActor* weapon, AIAimData* aim, Vec3* target) {
    AIHeader* ownerHeader = weapon->owner->header;
    AIWeaponStats* stats = weapon->weaponState->stats;
    f32 spread = (f32)(Stat_00021E6B(weapon->owner->header, 0) * (x87)stats->spread * (x87)ownerHeader->m_210);
    f32 extra = stats->m_14 * ownerHeader->m_210;
    f32 x = (f32)(AI_RandomFloat_0004BE19(1.0f, FALSE) * (x87)spread * ((x87)1.0f - (x87)aim->hitChance));
    f32 y = (f32)(AI_RandomFloat_0004BE19(1.0f, FALSE) * (x87)spread * ((x87)1.0f - (x87)aim->hitChance));
    f32 z = (f32)(AI_RandomFloat_0004BE19(1.0f, FALSE) * (x87)spread * ((x87)1.0f - (x87)aim->hitChance));
    if (aim->distance > weapon->weaponState->stats->m_10) {
        x = (f32)(AI_RandomFloat_0004BE19(1.0f, FALSE) * (x87)extra + (x87)x);
        y = (f32)(AI_RandomFloat_0004BE19(1.0f, FALSE) * (x87)extra + (x87)y);
        z = (f32)(AI_RandomFloat_0004BE19(1.0f, FALSE) * (x87)extra + (x87)z);
    }
    if (x > spread)
        x = spread;
    f32 low = 0.0f - spread;
    if (low > x)
        x = low;
    if (y > spread)
        y = spread;
    if (low > y)
        y = low;
    if (z > spread)
        z = spread;
    if (low > z)
        z = low;
    target->x += x;
    target->y += y;
    target->z += z;
    weapon->weaponState->m_118 = (1.0f - aim->hitChance) * spread + extra;
}

// Aims `weapon` (held by `shooter`) at `target` / `targetPos`: works out the
// muzzle point (the owner's chest-height point 50 units back, or `offset`
// through the weapon's matrix), the hit chance, the aim matrix (+0x18-0x57:
// side, up, back, muzzle), the aim point (the target's position + 100 for
// classes 0xB2 / 0xB7, else between its AI's two eye points), how long the
// same target has been aimed at (+0x60; +0x44C of the target) and scatters
// the aim point. The aim data becomes the weapon's (+0x3E8).
// PON_FIXTURE aimw: poke=0x400003F4:{0x40500000|0|0x40500000} poke=0x4050008A:{0|4|0} poke=0x40000088:{0|4|4}
// PON_FIXTURE aimw: poke=0x40500070:float poke=0x40500074:float poke=0x40500078:float poke=0x40500060:float
// PON_FIXTURE aimw: poke=0x40500068:float stub=0x0002276B:f{140|80} poke=0x40600000:float poke=0x40600004:float
// PON_FIXTURE aimw: poke=0x4070008A:{0|2|2} poke=0x002EF594:0x40800000 poke=0x4080031C:{0|0|1}
// PON_FIXTURE aimw: poke=0x002EEC5C:0x40C00000 poke=0x40C00288:0x40C10000 poke=0x40C102D4:{4|3|1}
// PON_FIXTURE aimw: poke=0x40C002B0:{0x3F800000|0x3D088889} poke=0x002EECA4:{0x3D088889|0x3F800000}
// PON_FIXTURE aimw: poke=0x400003E8:{0|0x40D00000} poke=0x40D0000C:float poke=0x40D00010:float poke=0x40D00014:float
// PON_FIXTURE aimw: poke=0x40E00000:float poke=0x40E00004:float poke=0x40E00008:float poke=0x40F00000:{5|-1}
// PON_FIXTURE aimw: poke=0x41000178:{0x41100000|0x41100000|0} poke=0x41000144:0x41200000 poke=0x4120002C:{0xB2|0xB7|1}
// PON_FIXTURE aimw: poke=0x41100754:float poke=0x41100758:float poke=0x4110075C:float poke=0x41100760:float
// PON_FIXTURE aimw: poke=0x41100764:float poke=0x41100768:float poke=0x410000CC:float poke=0x410000D0:float
// PON_FIXTURE aimw: poke=0x410000D4:float poke=0x4100044C:{0|0x42300000|0x42340000|0x7FC00000}
// PON_FIXTURE aimw: poke=0x4100016C:0x4F000100 poke=0x41300008:{0x41000000|0|0x41000000} poke=0x41300000:int
// PON_FIXTURE aimw: poke=0x41300060:{0|0x3F800000|0xBF800000|0x7FC00000} poke=0x41300064:{0x3F000000|0xBF800000}
// PON_FIXTURE aimw: poke=0x41300068:int poke=0x4000043C:0x41400000 execute=0x001115A2,0x00113E41,0x00113317,0x001F91A8
// PON_TEST: args=0x41300000,{0x41000000|0x41000000|0},0x40E00000,0x40F00000,0x40000000,{0x40700000|0x40700000|0},0x40600000
// PON_TEST: ret=bool seeds=512 use=header use=aimw
PON_FUNC(0x000862E3) bool AI_AimWeapon(AIAimData* aim, AIActor* target, Vec3* targetPos, s32* id, AIActor* weapon,
                                       AIActor* shooter, const Vec3* offset) {
    AIActor* owner = weapon->owner;
    Vec3 muzzle;
    if ((owner != NULL && !(owner->m_88 & 0x40000)) || (weapon->m_88 & 4)) {
        muzzle.x = owner->matrix[3].x;
        *(u32*)&muzzle.y = *(u32*)&owner->matrix[3].y;
        muzzle.z = owner->matrix[3].z;
        muzzle.x = owner->matrix[3].x - owner->matrix[2].x * 50.0f;
        muzzle.z = owner->matrix[3].z - owner->matrix[2].z * 50.0f;
        muzzle.y = (f32)(AI_EyeHeight_0002276B(owner) + (x87)muzzle.y);
    } else {
        Mat4_TransformPoint(offset, &muzzle, (const Mat4*)weapon->matrix);
    }
    AI_UpdateHitChance(aim, weapon, shooter, false);
    if (shooter != NULL) {
        if ((shooter->m_88 & 0x20000) && AI_Debug31C() == 0) {
            s32 mode = g_aiViewport_002EEC5C->camera->mode;
            if (mode == 4 || mode == 3)
                aim->hitChance = 0.0f;
        }
        if (weapon->aim != NULL)
            *targetPos = weapon->aim->targetPos;
    }
    if (0.0f > aim->hitChance)
        aim->hitChance = 0.0f;
    aim->targetPos = *targetPos;
    weapon->weaponState->m_118 = 0.0f;
    Vec3 dir;
    aim->distance = (f32)Vec3_DirLength(&muzzle, targetPos, &dir);
    Vec3 unused;
    Vec3_Dot(&dir, &unused);
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    aim->back.x = 0.0f - dir.x;
    aim->back.y = dir.y;
    aim->back.z = 0.0f - dir.z;
    aim->m_44 = 0.0f;
    Vec3 side;
    Vec3_Cross(&dir, &up, &side);
    Vec3_Cross(&dir, &side, &up);
    aim->up = up;
    aim->side = side;
    aim->origin = muzzle;
    aim->m_24 = 0.0f;
    aim->m_34 = 0.0f;
    aim->m_54 = 1.0f;
    if (target != NULL && target->ai != NULL) {
        s32 cls = target->typeInfo->m_2C;
        if (cls == 0xB2 || cls == 0xB7) {
            aim->targetPos = target->pos;
            aim->targetPos.y += 100.0f;
        } else {
            AIActorAI* ai = target->ai;
            aim->targetPos.x = (ai->m_754.x + ai->eye.x) * 0.5f;
            aim->targetPos.y = (ai->m_754.y + ai->eye.y) * 0.5f;
            aim->targetPos.z = (ai->m_754.z + ai->eye.z) * 0.5f;
        }
    }
    aim->flags &= ~3u;
    if (target != NULL) {
        aim->flags |= 1;
        if (aim->target == target) {
            target->m_450 = 1;
            aim->target->m_44C += g_aiViewport_002EEC5C->m_2B0 / g_aiFrameTime_002EECA4;
            if (aim->target->m_44C >= 45.0f)
                aim->target->m_44C = 600.0f;
            if (aim->m_60 >= 0.0f)
                aim->m_60 = g_aiViewport_002EEC5C->m_2B0 / g_aiFrameTime_002EECA4 + aim->m_60;
        } else {
            aim->m_68 = 0;
            if (aim->m_60 > 0.0f)
                aim->m_60 = 0.0f;
        }
        aim->target = target;
        aim->id = *id;
        target->header->m_B0 |= 0x10;
        target->header->m_1F0 = shooter;
    } else {
        aim->target = NULL;
        aim->m_68 = 0;
    }
    weapon->m_88 |= 0x400;
    shooter->m_88 |= 0x400;
    weapon->aim = aim;
    AI_ScatterAim(weapon, aim, &aim->targetPos);
    return true;
}

// The point to aim at on `actor`: (1 - t) of the way from its AI's eye point
// (+0x760) to its second one (+0x754), else (one is zero, or class 0xB7) its
// +0x120 point.
// PON_TEST: args=0x40100000,0x40000000,float ret=ptr seeds=128 poke=0x40000178:0x41000000 stub=0x00059611:{0|0|1|0}
// PON_TEST: poke=0x41000754:float poke=0x41000758:float poke=0x4100075C:float poke=0x41000760:float
// PON_TEST: poke=0x41000764:float poke=0x41000768:float poke=0x40000144:0x41100000 poke=0x4110002C:{1|0xB7|2}
// PON_TEST: poke=0x40000120:float poke=0x40000124:float poke=0x40000128:float
PON_FUNC(0x000866BC) Vec3 AI_AimPoint(AIActor* actor, f32 t) {
    AIActorAI* ai = actor->ai;
    Vec3* a = &ai->m_754;
    Vec3* b = &ai->eye;
    Vec3 r;
    if (!Vec3_IsZero_00059611(a) && !Vec3_IsZero_00059611(b) && actor->typeInfo->m_2C != 0xB7) {
        f32 s = 1.0f - t;
        r.x = b->x + (a->x - b->x) * s;
        r.y = b->y + (a->y - b->y) * s;
        r.z = b->z + (a->z - b->z) * s;
    } else {
        r = actor->m_120;
    }
    return r;
}

// The nearest actor whose target (+0x1B4) is this header's actor; kept in +0x1BC.
// PON_FIXTURE near: stub=0x0009D177:{0x41000000|0x41100000|0x41000000|0|0x41100000|0}
// PON_FIXTURE near: poke=0x41000280:0x4F000400 poke=0x41100280:0x4F000600 poke=0x4F0005B4:{0x40000000|0}
// PON_FIXTURE near: poke=0x4F0007B4:{0x40000000|0x40000000|0} poke=0x4F000460:0x41200000 poke=0x4F000660:0x41300000
// PON_FIXTURE near: stub=0x00017DC0:f{100|2.73e37|5|2.7299999096756326e+37}
// PON_TEST: conv=thiscall this=0x4F000100 ret=ptr seeds=256 use=header use=near poke=0x4F0002BC:int
// PON_TEST: deref=0x00017DC0:0:12 poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float
PON_FUNC(0x00086776) AIActor* AIHeader::FindNearestAttacker() {
    Vec3 me = actor->pos;
    f32 best = 2.73e37f;
    for (AIBrain* b = g_aiGroup_002FBEA8.Next_0009D177(NULL); b != NULL; b = g_aiGroup_002FBEA8.Next_0009D177(b)) {
        AIHeader* h = b->owner;
        if (h->m_1B4 == actor) {
            AIActor* attacker = h->actor;
            x87 d = Vec3_DistanceSq_00017DC0(&me, &attacker->pos);
            f32 dF = (f32)d;
            if ((x87)best > d) {
                best = dF;
                m_1BC = attacker;
            }
        }
    }
    if (best == 2.73e37f)
        m_1BC = NULL;
    return m_1BC;
}

// Marks which actors the camera sees (+0x4C8 bit 1): flag 0x40 always, actors
// of the player's team or flag 0x40000 when flag 0x80 is clear or nothing
// blocks the line from the camera (blender +0xA8) to their +0xFC point;
// +0x4D0 counts the updates since.
// PON_FIXTURE vis: poke=0x002EEC54:0x40900000 poke=0x40900144:0x40000000 poke=0x400001A0:0x41000000
// PON_FIXTURE vis: poke=0x4090014C:{0x41100000|0x41100000|0} poke=0x41100080:{0x41200000|0} poke=0x41200080:{0x41300000|0}
// PON_FIXTURE vis: poke=0x41300080:0 poke=0x411004C8:{0|0x40|0x80|0xC1} poke=0x412004C8:{0x80|0|0x81} poke=0x413004C8:{0x80|1}
// PON_FIXTURE vis: poke=0x4110016C:{1|0} poke=0x4120016C:1 poke=0x4130016C:{1|1|0} poke=0x411001A0:{0x41000000|0}
// PON_FIXTURE vis: poke=0x412001A0:{0|0x41000000} poke=0x41200088:{0|0x40000} poke=0x413001A0:0x41000000
// PON_FIXTURE vis: poke=0x411004D0:int poke=0x412004D0:int poke=0x413004D0:int poke=0x002EEC5C:0x40C00000
// PON_FIXTURE vis: poke=0x40C002AC:0x40C10000 poke=0x40C100A8:float poke=0x40C100AC:float poke=0x40C100B0:float
// PON_FIXTURE vis: stub=0x00047263:{0|0x41400000|0x41500000} poke=0x414000BC:{1|0} poke=0x415000BC:{0|3}
// PON_TEST: ret=void seeds=256 use=vis deref=0x00047263:0:12 deref=0x00047263:1:12
// PON_TEST: poke=0x411000FC:float poke=0x41100100:float poke=0x41300104:float
PON_FUNC(0x00086840) void AI_UpdateVisibility() {
    AITeam* playerTeam = ((AIActor*)g_gamePointers->playerActor)->team;
    for (AIActor* a = (AIActor*)g_gamePointers->m_14C; a != NULL; a = a->next) {
        a->m_4C8 &= ~1u;
        u32 flags = a->m_4C8;
        if (a->header == NULL)
            continue;
        if (!(flags & 0x40)) {
            a->m_4D0++;
            if (a->team != playerTeam && !(a->m_88 & 0x40000))
                continue;
            if (flags & 0x80) {
                Vec3 from = g_aiViewport_002EEC5C->blender->m_A8;
                Vec3 to = a->m_FC;
                SX3Collide* hit = AI_Sweep_00047263(&from, &to, 0.0f, NULL, 0, 0, NULL, 0xF000, 0x401000, 0, 0,
                                                    0, 0);
                if (hit != NULL && (hit->flags & 1))
                    continue;
                a->m_4C8 |= 1;
                a->m_4D0 = 0;
                continue;
            }
        }
        a->m_4C8 = flags | 1;
        a->m_4D0 = 0;
    }
}

// Clears the player's hidden bit (+0x4C8 bit 2) unless it is in a hiding move,
// and leaves player state 3.
// PON_TEST: ret=void seeds=128 poke=0x002EEC54:0x40900000 poke=0x40900144:0x40000000 poke=0x40000470:{0|1|1}
// PON_TEST: poke=0x400000A0:{0|0x4000|0x880000|0x800000|0x2000000} poke=0x002CF220:0x41000000 poke=0x41000008:{3|0|3|1}
// PON_TEST: poke=0x400004C8:int
PON_FUNC(0x0008695F) void AI_UpdatePlayerHidden() {
    AIActor* player = (AIActor*)g_gamePointers->playerActor;
    u32 bits = player->m_A0;
    if (player->m_470 != 0 && (bits & 0x2004000))
        return;
    if (g_aiPlayer_002CF220->state == 3 && (bits & 0x800000) && (bits & 0x80000))
        return;
    ((AIActor*)g_gamePointers->playerActor)->m_4C8 &= ~4u;
    if (g_aiPlayer_002CF220->state == 3)
        g_aiPlayer_002CF220->state = 0;
}

// Drops the player's lock-on when the locked actor is no longer hostile and
// visible, is flagged 0x10, or is more than 0x002D0810 (55) degrees above the
// player (class 0xB7 excepted); a locked object goes with its flag 0x80.
// PON_FIXTURE plock: poke=0x002EEC54:0x40900000 poke=0x40900144:0x40000000 poke=0x400003E0:{0|0x41000000|0x41000000}
// PON_FIXTURE plock: poke=0x41000008:{0x41100000|0x41100000|0} poke=0x41000004:{0x41200000|0} poke=0x41200050:{0|0x80}
// PON_FIXTURE plock: poke=0x4000016C:0x4F000100 poke=0x4110016C:0x4F000400 poke=0x4F00045C:0x41300000
// PON_FIXTURE plock: stub=0x0009C2D5:{1|0|1|1} poke=0x411004C8:{1|0|0x11|1} poke=0x41100144:0x41400000
// PON_FIXTURE plock: poke=0x4140002C:{1|0xB7} poke=0x411000CC:float poke=0x411000D0:{0x43480000|0x43C80000|0}
// PON_FIXTURE plock: poke=0x411000D4:float poke=0x400000CC:float poke=0x400000D0:0 poke=0x400000D4:float
// PON_FIXTURE plock: stub=0x00027528:f{0.9599|1.2|0.5} poke=0x002CF220:0x41500000 poke=0x415001A8:int
// PON_TEST: ret=void seeds=256 use=header use=plock execute=0x001F91A8
PON_FUNC(0x000869BA) void AI_CheckPlayerLock() {
    AIActor* player = (AIActor*)g_gamePointers->playerActor;
    AILock* lock = player->lock;
    if (lock == NULL)
        return;
    AIActor* target = lock->actor;
    bool drop = false;
    if (target != NULL) {
        if (!player->header->brain->IsHostile_0009C2D5(target->header->brain) || !(target->m_4C8 & 1))
            drop = true;
        if (target->m_4C8 & 0x10)
            drop = true;
        Vec3* p = &((AIActor*)g_gamePointers->playerActor)->pos;
        f32 dx = target->pos.x - p->x;
        f32 dz = target->pos.z - p->z;
        f32 dy = target->pos.y - p->y;
        if (target->typeInfo->m_2C != 0xB7 && dy > 200.0f) {
            f32 h = (f32)sqrt((f64)((x87)dz * (x87)dz + (x87)dx * (x87)dx));
            x87 angle = AI_Atan2_00027528(dy, h) * (x87)0x1.45F306p-2f * (x87)180.0f;
            if (angle > (x87)g_ai_2D0810)
                drop = true;
        }
    } else {
        AILockObject* object = lock->object;
        if (object == NULL || !(object->m_50 & 0x80))
            return;
        drop = true;
    }
    if (drop) {
        ((AIActor*)g_gamePointers->playerActor)->lock = NULL;
        ((AIActor*)g_gamePointers->playerActor)->m_3E4 = NULL;
        g_aiPlayer_002CF220->m_1A0 = 1;
        g_aiPlayer_002CF220->m_1A8 = 0;
    }
}

// Clears the player's mark `id` (15 records of 8 bytes at +0x124).
// PON_TEST: args={3|7|0|-1} ret=void seeds=96 poke=0x002CF220:{0x41000000|0x41000000|0}
// PON_TEST: poke=0x41000124:{1|0|1} poke=0x41000128:{3|7|0} poke=0x4100012C:{1|2} poke=0x41000130:{7|3}
// PON_TEST: poke=0x41000194:1 poke=0x41000198:{0|-1|7}
PON_FUNC(0x00086B0C) void AI_ClearPlayerMark(s32 id) {
    AIPlayer* player = g_aiPlayer_002CF220;
    if (player == NULL)
        return;
    for (s32 i = 0; i < 15; i++) {
        if (player->marks[i].active == 1 && player->marks[i].id == id) {
            player->marks[i].id = 0;
            g_aiPlayer_002CF220->marks[i].active = 0;
            return;
        }
    }
}

// Sets the low (or, for a value without low bits, the high) half of the
// route flags (+0x18C), keeping the old ones in +0x190; 0x1000000 replaces all.
// PON_TEST: args=0x40000000,{1|0x20|0x10000|0x1000000|0|0xFFFF} ret=void seeds=128 poke=0x4000016C:0x4F000100
// PON_TEST: poke=0x4F00028C:{1|0x10001|0x1000000|0|0x20} poke=0x4F000294:int
PON_FUNC(0x00086B4E) void AI_SetRouteFlags(AIActor* actor, u32 flags) {
    AIHeader* h = actor->header;
    if (flags & 0xFFFF) {
        u32 old = h->m_18C;
        if ((old & 0xFFFF) == flags)
            return;
        h->m_190 = old;
        h->m_18C = (old & 0xFFFF0000) | flags;
    } else {
        u32 old = h->m_18C;
        if ((old & 0xFFFF0000) == flags)
            return;
        h->m_190 = old;
        h->m_18C = (old & 0xFFFF) | flags;
        if (flags == 0x1000000)
            h->m_18C = 0x1000000;
    }
    h->m_194 = 0;
}

// The compiler-generated copy assignment of a 0x3C-byte route record (its bit
// fields are copied one member at a time, so some words are copied repeatedly).
// PON_TEST: conv=thiscall this=0x40000000 args=0x40100000 ret=ptr poke=0x40100000:int poke=0x40100014:int
// PON_TEST: poke=0x40100018:int poke=0x40100020:int poke=0x4010002C:int poke=0x40100034:int poke=0x40100038:int
PON_FUNC(0x00086BC6) AIRouteRecord& AIRouteRecord::operator=(const AIRouteRecord& o) {
    m_00 = o.m_00;
    m_04 = o.m_04;
    m_08 = o.m_08;
    m_0C = o.m_0C;
    m_10 = o.m_10;
    m_14 = o.m_14;
    m_18 = o.m_18;
    m_19 = o.m_19;
    m_1A = o.m_1A;
    m_1C = o.m_1C;
    m_1E = o.m_1E;
    m_20 = o.m_20;
    m_24 = o.m_24;
    m_28 = o.m_28;
    for (s32 i = 0; i < 3; i++)
        m_2C[i] = o.m_2C[i];
    m_38 = o.m_38;
    return *this;
}

// Fires pad combo `combo` (0-63) of the actor when it is available (or
// `force`): its bits go to +0xB8/+0xBC and +0xC0/+0xC4; the available masks
// are cleared either way.
// PON_TEST: args=0x40000000,{0|5|31|32|40|63|64},{0|1|0x100} ret=void seeds=128 poke=0x400000B0:int poke=0x400000B4:int
// PON_TEST: poke=0x400000B8:int poke=0x400000BC:int poke=0x400000C0:int poke=0x400000C4:int poke=0x4000014C:int
PON_FUNC(0x00086C6A) void AI_FireCombo(AIActor* actor, s32 combo, bool force) {
    u32 bit = 1;
    if (combo >= 32) {
        combo -= 32;
        bit <<= combo & 31;
        if ((actor->combosHi & bit) || force) {
            actor->firedHi |= bit;
            actor->doneHi |= bit;
            goto done;
        }
    } else {
        bit <<= combo & 31;
        if ((actor->combosLo & bit) || force) {
            actor->firedLo |= bit;
            actor->doneLo |= bit;
            goto done;
        }
    }
    RimTrace("actor with entity id %d is trying to call combo %d but it's not available\n", actor->id, combo);
done:
    actor->combosLo = 0;
    actor->combosHi = 0;
}

// Starts the actor's flag-1 state (+0x90) when its AI is idle (no 0xC0 / 0x400E00
// flags and no link); false when it is busy or already in it.
// PON_TEST: args={0|0x40000000} ret=bool seeds=128 poke=0x40000178:{0x41000000|0x41000000|0}
// PON_TEST: poke=0x410005D4:{0|0x40|0x200|0x400000|0} poke=0x41000684:{0|0|0|0|1} poke=0x41000680:{0|1|0}
// PON_TEST: poke=0x40000090:{0|1|0xFE}
PON_FUNC(0x00086CE0) bool AI_EnterState1(AIActor* actor) {
    if (actor != NULL && actor->ai != NULL) {
        u32 flags = actor->ai->m_5D4;
        if (!(flags & 0xC0) && !(flags & 0x400E00) && actor->ai->m_684 == NULL && actor->ai->m_680 == NULL) {
            if (!(actor->m_90 & 1)) {
                actor->m_90 |= 1;
                return true;
            }
        }
    }
    return false;
}

// Has every AI targeting the player raise event 0x18 (0x000A548B, delay 0-29);
// returns how many did.
// PON_TEST: ret=int seeds=96 stub=0x0009D177:{0x41000000|0x41100000|0|0x41000000|0} poke=0x41000280:0x4F000400
// PON_TEST: poke=0x41100280:0x4F000600 poke=0x4F0005B4:{0x40000000|0} poke=0x4F0007B4:{0x40000000|0x40100000}
// PON_TEST: poke=0x4F000460:0x41200000 poke=0x4F000660:0x41300000 poke=0x002EEC54:0x40900000 poke=0x40900144:0x40000000
// PON_TEST: stub=0x0004BDF5:{0|17|29}
PON_FUNC(0x00086D2E) s32 AI_AlertPlayerAttackers() {
    s32 count = 0;
    for (AIBrain* b = g_aiGroup_002FBEA8.Next_0009D177(NULL); b != NULL; b = g_aiGroup_002FBEA8.Next_0009D177(b)) {
        if (b->owner->m_1B4 == (AIActor*)g_gamePointers->playerActor) {
            s32 delay = AI_RandomRange_0004BDF5(0, 30);
            AI_Event_000A548B(b->owner->actor, 0x18, delay, 0x19, 0, 0, 1);
            count++;
        }
    }
    return count;
}

// Whether the header's brain is a squad member (m_98 3) of a fighting class
// (not 0x5F, 0x7B, 0x100, 0x119, 0x129).
// PON_TEST: args=0x4F000100 ret=bool use=header poke=0x40500098:{3|3|3|3|3|3|3|1} poke=0x40000144:0x41000000
// PON_TEST: poke=0x4100002C:{0x5F|0x7B|0x100|0x119|0x129|0x60|1|0x5F}
PON_FUNC(0x00086D8F) bool AI_IsSquadFighter(AIHeader* h) {
    if (h->brain->m_98 == 3) {
        s32 cls = h->actor->typeInfo->m_2C;
        if (cls != 0x5F && cls != 0x7B && cls != 0x100 && cls != 0x119 && cls != 0x129)
            return true;
    }
    return false;
}

// The larger of two floats (the second when they compare unordered).
// PON_TEST: args=float,float ret=float seeds=128
PON_FUNC(0x00086DCC) f32 AI_MaxF(f32 a, f32 b) {
    return a > b ? a : b;
}

// Whether the actor reloads now: more likely the emptier its clip, by `percent`
// (a random 0-99 below percent - fill% + 100). The second argument is unused.
// PON_TEST: conv=thiscall this=0x4F000100 args={0|20|-50|80},int ret=bool seeds=128 use=header
// PON_TEST: stub=0x00085E40:f{1|0.5|0|0.333333333333|0.99} stub=0x0004BDF5:{0|50|99|75}
PON_FUNC(0x00086DED) bool AIHeader::WantsReload(s32 percent, s32 unused) {
    s32 fill = (s32)(AI_ClipFill(actor) * (x87)100.0f);
    return AI_RandomRange_0004BDF5(0, 100) < percent - fill + 100;
}

// Whether `thrower` may throw a grenade (type `type`, -1: the one in hand) at
// `target`: not when it would land within the blast radius of the thrower,
// or (with 0x002FBE3E) of a target engaged within 52 updates; other AIs near
// the impact or the throw line are told (hostile: event 6 and two list
// entries; allies: event 7 with a bark 6 of the thrower, which then may not
// throw).
// PON_FIXTURE gren: poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float poke=0x4000016C:0x4F000100
// PON_FIXTURE gren: poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float poke=0x4100016C:{0x4F000400|0x4F000400|0x4F000600}
// PON_FIXTURE gren: poke=0x4F00045C:{0x41500000|0} poke=0x4F00065C:0x41500000 poke=0x40000420:{0|0x41100000|0x41100000}
// PON_FIXTURE gren: poke=0x41100144:0x41200000 poke=0x41200028:{0x13|0x12|0x13} poke=0x4120002C:{2|5}
// PON_FIXTURE gren: poke=0x4110043C:{0x41300000|0} poke=0x41300128:0x41400000 poke=0x414000BC:{0x40A00000|0x41A00000}
// PON_FIXTURE gren: poke=0x40000060:float poke=0x40000068:float stub=0x00049A5A:f{1|3|20|0.5|100}
// PON_FIXTURE gren: poke=0x002FBE3E:{0|1|1} poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|10} poke=0x4F0006FC:{90|0}
// PON_FIXTURE gren: poke=0x4F0004FC:{90|0} poke=0x40500330:{0|0x80|0x40000|0x40080}
// PON_FIXTURE gren: stub=0x00114096:{0|0|1|0} stub=0x00114702:{0|1|1} stub=0x0009C2D5:{0|1|0} stub=0x0009C298:{0|1}
// PON_FIXTURE gren: stub=0x0009D177:{0x41600000|0x41500000|0x40500000|0x41700000|0|0x41600000|0}
// PON_FIXTURE gren: poke=0x41600280:0x4F000800 poke=0x41700280:0x4F000A00 poke=0x4F000860:0x41800000
// PON_FIXTURE gren: poke=0x4F000A60:0x41900000 poke=0x41800178:{0x41A00000|0} poke=0x41900178:0x41B00000
// PON_FIXTURE gren: poke=0x41A005D4:{0|0x1000000|0x200} poke=0x41B005D4:{0x200|0|0x1000000}
// PON_FIXTURE gren: stub=0x0008444F:0x41C00000 poke=0x41C00000:float poke=0x41C00004:float poke=0x41C00008:float
// PON_TEST: args=0x40000000,0x41000000,{-1|-1|2|7} ret=bool seeds=512 use=header use=gren
// PON_TEST: execute=0x00083751,0x00023E46,0x001F91A8
// PON_TEST: deref=0x00114702:0:12 deref=0x00114702:1:12 deref=0x00114702:2:12 deref=0x0009AA64:2:12
PON_FUNC(0x00086E1F) bool AI_GrenadeAllowed(AIActor* thrower, AIActor* target, s32 type) {
    Vec3 from = thrower->pos;
    AIHeader* th = thrower->header;
    AIBrain* targetBrain = target->header->brain;
    Vec3 to = target->pos;
    s32 grenade = type;
    if (type == -1) {
        AIActor* weapon = thrower->weapon;
        if (weapon != NULL && weapon->typeInfo->m_28 == 0x13)
            grenade = weapon->typeInfo->m_2C;
        else
            grenade = -1;
    }
    if (targetBrain != NULL)
        targetBrain->Event_0009AA64(6, 1, &from, thrower);
    AIActor* me = th->actor;
    f32 k = g_aiThrowBack;
    Vec3 start;
    start.x = (0.0f - me->matrix[2].x) * k + from.x;
    start.y = from.y + (0.0f - me->matrix[2].y) * k;
    start.z = from.z + (0.0f - me->matrix[2].z) * k;
    Vec3 dir;
    dir.x = to.x - start.x;
    dir.y = to.y - start.y;
    dir.z = to.z - start.z;
    dir.Normalize_00023E46();
    to.x = dir.x * 80.0f + to.x;
    to.y = to.y + dir.y * 80.0f;
    to.z = to.z + dir.z * 80.0f;
    x87 r = Grenade_GetStat14ByIndex(grenade);
    f32 radius = (f32)r;
    if ((x87)2.0f > r && thrower->weapon != NULL && thrower->weapon->weaponState != NULL)
        radius = thrower->weapon->weaponState->stats->m_BC;
    if (radius > 5.0f)
        radius += 170.0f;
    bool allowed = true;
    if (g_aiGrenadeCheckTarget != 0 && target->header->IsRecent(0x34) &&
        !((thrower->header->brain->m_330 >> 7) & 1))
        return false;
    if (Vec3_WithinDistance(thrower->pos, to, radius))
        return false;
    for (AIBrain* b = g_aiGroup_002FBEA8.Next_0009D177(NULL); b != NULL; b = g_aiGroup_002FBEA8.Next_0009D177(b)) {
        if (b->owner->actor->ai->m_5D4 & 0x200)
            continue;
        if (b == targetBrain || b == th->brain)
            continue;
        Vec3 tmp;
        Vec3 p = *b->owner->GetPosition(&tmp);
        if (grenade == -1 && !(radius > 20.0f)) {
            AIActorAI* ai = b->owner->actor->ai;
            if (ai != NULL && (ai->m_5D4 & 0x1000000))
                continue;
        } else if (Vec3_WithinDistance(p, to, radius)) {
            goto near;
        }
        if (!Vec3_SegmentWithinDistance(&p, &start, &to, g_aiThrowBack))
            continue;
    near:
        if (th->brain->IsHostile_0009C2D5(b)) {
            b->Event_0009AA64(6, 1, &from, thrower);
            th->brain->list.Add_0009C524(b->owner, 1);
            th->brain->list.Add_0009C547(b->owner, 6);
        } else if (!th->brain->Notify_0009C298(b) && ((th->brain->m_330 >> 18) & 1)) {
            b->Event_0009AA64(6, 1, &from, thrower);
        } else {
            b->Event_0009AA64(7, 1, &from, thrower);
            AI_Bark(thrower, 6, target, 0, FALSE);
            allowed = false;
        }
    }
    return allowed;
}

// Whether `thrower` may throw at `target` now: the target was not engaged
// within 0x002D087C (52) updates, or the thrower's brain option 0x80 allows it.
// PON_TEST: args=0x40000000,0x41000000 ret=bool seeds=96 poke=0x4100016C:0x4F000400 poke=0x4F0006FC:{90|0|95}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200} poke=0x002D087C:{52|0}
// PON_TEST: poke=0x4000016C:0x4F000100 poke=0x4F00015C:0x40500000 poke=0x40500330:{0|0x80} execute=0x00083751
PON_FUNC(0x00087261) bool AI_ThrowTimingOk(AIActor* thrower, AIActor* target) {
    if (!target->header->IsRecent(g_aiThrowWait))
        return true;
    if ((thrower->header->brain->m_330 >> 7) & 1)
        return true;
    return false;
}

// Looks for a point to back off to from the target: up to six candidates at
// the missing distance (+130) straight back, half of it, and 70 degrees to
// either side (full and half), the first one the brain accepts (0x00098C7F
// and 0x00097F0C) goes to `out`. False when far enough away already.
// The switch's default (distance + 60 straight back) cannot run: the loop
// only counts 0-5.
// PON_FIXTURE back: poke=0x4F0002B4:{0x41000000|0x41000000|0} poke=0x400000CC:float poke=0x400000D0:float
// PON_FIXTURE back: poke=0x400000D4:float poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
// PON_FIXTURE back: stub=0x00023E46:f{100|300|500|50} stub=0x00084630:f{0|200|1000|0}
// PON_FIXTURE back: stub=0x00098C7F:{0|1|1|0|1|1|0|0|0|0|0|1} stub=0x00097F0C:{0|1|0|0|1}
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40200000 ret=bool seeds=512 use=header use=back
// PON_TEST: execute=0x00113018,0x00112C99,0x00017DEF,0x0008333B,0x001F9FF4,0x001FA0A4
// PON_TEST: deref=0x00098C7F:0:12 deref=0x00097F0C:0:12 dead=0x00087456-0x0008746F
PON_FUNC(0x0008729A) bool AIHeader::FindBackOffPoint(Vec3* out) {
    AIActor* target = m_1B4;
    if (target == NULL)
        return false;
    Vec3 d;
    d.x = actor->pos.x - target->pos.x;
    d.y = actor->pos.y - target->pos.y;
    d.z = actor->pos.z - target->pos.z;
    f32 length = (f32)d.Normalize_00023E46();
    f32 range = (f32)EngageRange();
    f32 wanted = 400.0f;
    if (!(range == 0.0f))
        wanted = range;
    if (length > wanted)
        return false;
    f32 missing = wanted - length;
    f32 distance = missing + 130.0f;
    for (s32 i = 0; i < 6; i++) {
        Vec3 off;
        f32 scale = distance;
        switch (i) {
        case 0:
            off.x = d.x * scale;
            off.y = d.y * scale;
            off.z = d.z * scale;
            break;
        case 1: {
            x87 half = (x87)scale * (x87)0.5;
            off.x = (f32)((x87)d.x * half);
            off.y = (f32)((x87)d.y * half);
            off.z = (f32)((x87)d.z * half);
            break;
        }
        case 2:
        case 3: {
            Vec3 dir;
            Vec3* p = HeadingToDirXZ(&dir, (f32)AI_WrapDegrees_00017DEF((f32)(d.XZ().HeadingDegrees() + (x87)70.0f)));
            if (i == 3)
                scale *= 0.5f;
            off.x = p->x * scale;
            off.y = p->y * scale;
            off.z = p->z * scale;
            break;
        }
        case 4:
        case 5: {
            Vec3 dir;
            Vec3* p = HeadingToDirXZ(&dir, (f32)AI_WrapDegrees_00017DEF((f32)(d.XZ().HeadingDegrees() - (x87)70.0f)));
            if (i == 5)
                scale *= 0.5f;
            off.x = p->x * scale;
            off.y = p->y * scale;
            off.z = p->z * scale;
            break;
        }
        default: {
            f32 k = missing + 60.0f;
            off.x = k * d.x;
            off.y = d.y * k;
            off.z = d.z * k;
            break;
        }
        }
        Vec3* pos = &actor->pos;
        off.x = pos->x + off.x;
        off.y = pos->y + off.y;
        off.z = pos->z + off.z;
        if (brain->Accepts_00098C7F(&off, 0, 0.0f) && brain->Reachable_00097F0C(&off)) {
            *out = off;
            return true;
        }
    }
    return false;
}

// The best weapon pickup for the actor within `range` (else brain +0x2DC):
// unowned weapons with ammo (guns only with brain option 0x2000000) the brain
// can reach, not far below, scored by distance (closer to the target when it
// has one), skipping ones an ally also goes for when that ally is nearer.
// NULL while the AI is busy (flags 0x4400) or recently engaged with a short range.
// PON_FIXTURE fw: poke=0x405002DC:{0|300} poke=0x40000178:{0|0x41000000|0x41000000|0x41000000} poke=0x410005D4:{0|0x400|0}
// PON_FIXTURE fw: poke=0x4F0002BC:{0|0x41100000} poke=0x4F0002B4:{0x41200000|0|0x41200000} poke=0x41200178:{0x41300000|0}
// PON_FIXTURE fw: poke=0x41100178:0x41300000 poke=0x413005D4:{0|0x200} poke=0x413002B8:{0x41000000|0x41700000}
// PON_FIXTURE fw: poke=0x4120016C:0x4F000400 poke=0x4110016C:0x4F000400 poke=0x4F0005B4:{0x40000000|0}
// PON_FIXTURE fw: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200} poke=0x4F0002FC:{80|200}
// PON_FIXTURE fw: stub=0x000ABA5E:{0x41400000|0x41500000|0x41600000|0|0x41400000|0}
// PON_FIXTURE fw: poke=0x4140043C:{0x41700000|0x41700000|0} poke=0x415003F4:{0|0x40000000} poke=0x4150043C:0x41700000
// PON_FIXTURE fw: poke=0x4160043C:0x41700000 poke=0x4140009E:{0|5} poke=0x4140009C:{0|3} poke=0x4170009C:{2|0}
// PON_FIXTURE fw: poke=0x41400144:0x41800000 poke=0x41500144:0x41800000 poke=0x41600144:0x41800000
// PON_FIXTURE fw: poke=0x4180002C:{1|0xB0|1|1} poke=0x40000144:0x41900000 poke=0x4190002C:{3|4}
// PON_FIXTURE fw: stub=0x000496D5:{0|0|1|0} stub=0x000AF374:{0|1|0} poke=0x40500330:{0|0x2000000}
// PON_FIXTURE fw: stub=0x00098C7F:{1|1|0|1} poke=0x400000D0:{0|0x447A0000} poke=0x414000D0:{0|0xC5000000|0x43480000}
// PON_FIXTURE fw: stub=0x00017DC0:f{1e4|400|9999|250000|8100|9000|1e5} stub=0x001F91A8:f{100|2000|30|3000|0}
// PON_FIXTURE fw: stub=0x0009D177:{0x41A00000|0x41B00000|0|0x41B00000|0} poke=0x41A00280:{0x4F000100|0x4F000A00}
// PON_FIXTURE fw: poke=0x41B00280:0x4F000A00 poke=0x4F000D0C:{0x41400000|0x41500000|0} poke=0x4F000A60:0x41C00000
// PON_FIXTURE fw: stub=0x0009C298:{0|0|1|0}
// PON_TEST: conv=thiscall this=0x4F000100 args={0|20|21|99|100|500} ret=ptr seeds=2048 use=header use=fw
// PON_TEST: execute=0x00083751
PON_FUNC(0x00087547) AIActor* AIHeader::FindWeapon(s32 range) {
    if (range == 0)
        range = brain->m_2DC;
    if (range == 0)
        return NULL;
    AIActor* me = actor;
    if (me->ai != NULL && (me->ai->m_5D4 & 0x4400))
        return NULL;
    AIActor* target = m_1BC != NULL ? m_1BC : m_1B4;
    if (IsRecent(0x1E)) {
        if (range < 0x15)
            return NULL;
        if (target != NULL && target->ai != NULL && !(target->ai->m_5D4 & 0x404200) &&
            !(target->ai->m_2B8 > 14.0f) && target->header->m_1B4 == me)
            return NULL;
    }
    f32 bestScore = 0.0f;
    AIActor* best = NULL;
    f32 targetDist2 = 999900.0f;
    if (target != NULL)
        targetDist2 = (f32)Vec3_DistanceSq_00017DC0(&target->pos, &me->pos);
    for (AIActor* w = AI_NextPickup_000ABA5E(NULL); w != NULL; w = AI_NextPickup_000ABA5E(w)) {
        if (w->weaponState == NULL || w->owner != NULL)
            continue;
        if (Weapon_IsGrenade_000496D5(actor->typeInfo->m_2C))
            continue;
        if (w->HasGun_000AF374()) {
            if (!((brain->m_330 >> 25) & 1))
                continue;
        } else if (w->weaponState->reserve + w->weaponState->clip == 0) {
            continue;
        }
        if (w->typeInfo->m_2C == 0xB0)
            continue;
        if (!brain->Accepts_00098C7F(&w->pos, 10, 0.0f))
            continue;
        if (actor->pos.y - 1000.0f > w->pos.y)
            continue;
        f32 dist = (f32)sqrt((f64)Vec3_DistanceSq_00017DC0(&w->pos, &actor->pos));
        f32 score = dist - (f32)range * 10.0f;
        if (!(0.0f < score))
            score = 3.7f;
        f32 score2 = score * score;
        if (target != NULL) {
            x87 d2 = Vec3_DistanceSq_00017DC0(&w->pos, &target->pos);
            f32 d2f = (f32)d2;
            if ((x87)10000.0f > d2)
                continue;
            if (range < 100) {
                if (score2 > d2f && score2 > targetDist2)
                    continue;
                score = (6500.0f - d2f) * 0.5f + score;
            }
        }
        for (AIBrain* b = g_aiGroup_002FBEA8.Next_0009D177(NULL); b != NULL; b = g_aiGroup_002FBEA8.Next_0009D177(b)) {
            AIHeader* other = b->owner;
            if (other == this || other->m_30C != w)
                continue;
            if (brain->Notify_0009C298(b))
                goto next;
            x87 od = Vec3_DistanceSq_00017DC0(&w->pos, &other->actor->pos);
            f32 odf = (f32)od;
            if ((x87)8100.0f > od)
                goto next;
            if (dist * dist > odf)
                goto next;
        }
        {
            f32 value = 6500.0f - dist - score;
            if (0.0f > value)
                continue;
            if (value > bestScore) {
                bestScore = value;
                best = w;
            }
        }
    next:;
    }
    return best;
}

// Throws a grenade at the target when the actor has one, the throw timer is
// up, the brain is free and both throw checks pass (event 2, action 0x2D).
// PON_FIXTURE thr: poke=0x4F000424:{0|2|1|3} poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200|50}
// PON_FIXTURE thr: poke=0x002D0818:{50|150|100} poke=0x40500008:{0|0x100|0} poke=0x4F0002B4:0x41000000
// PON_FIXTURE thr: poke=0x4100016C:0x4F000400 poke=0x4F0006FC:{0|200} poke=0x40500330:{0|0x80}
// PON_FIXTURE thr: stub=0x00086E1F:{1|0|1} stub=0x00097BA6:{0|1|0} poke=0x4F000428:int
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=256 use=header use=thr execute=0x00087261,0x00083751
PON_FUNC(0x00087857) bool AIHeader::TryThrowGrenade() {
    if (grenades <= 0)
        return false;
    if (AI_LevelTime() <= g_aiNextGrenadeTime)
        return false;
    if (brain->flags & 0xF00)
        return false;
    AIActor* target = m_1B4;
    AIActor* me = actor;
    if (!AI_ThrowTimingOk(me, target))
        return false;
    if (!AI_GrenadeAllowed(me, target, grenadeType))
        return false;
    if (brain->HasAction_00097BA6(0x2D))
        return false;
    ExtendTime_000691DA(2);
    brain->Action_0009A12C(0x2D, 0x34, 0, 0);
    return true;
}

// Whether the actor was engaged in the last update with a target and its
// brain's +0x490 equals +0x494.
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=96 use=header poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x409006B0:{100|200} poke=0x4F0002FC:{99|100|0} poke=0x4000016C:0x4F000100
// PON_TEST: poke=0x4F0002B4:{0|1|1} poke=0x40500490:{3|3|1} poke=0x40500494:{3|1|3} execute=0x00083751
PON_FUNC(0x000878DA) bool AIHeader::IsEngagedNow() {
    if (!IsRecent(1))
        return false;
    if (actor->header->m_1B4 == NULL)
        return false;
    return brain->m_490 == brain->m_494;
}

// Ends melee (gameRimExeAI.cpp's MeleeOff): drops the engagement time, tells
// the FightAI (message 1), arms the actor or sends an unarmed one to the best
// weapon pickup, and with brain option 0x8000 starts action 0xD.
// PON_FIXTURE moff: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200} poke=0x4F0002FC:{100|50}
// PON_FIXTURE moff: poke=0x40000178:0x41000000 poke=0x41000864:0x41100000 stub=0x00049E2C:{1|0|0|1|1}
// PON_FIXTURE moff: poke=0x4050008C:{0|0x800|0|0x4000|0x2000} poke=0x40500084:0 poke=0x400000A0:int
// PON_FIXTURE moff: poke=0x40000420:{0|0|1} poke=0x4F000415:{1|1|2} poke=0x40500490:{3|3|1} poke=0x40500494:3
// PON_FIXTURE moff: poke=0x405002DC:{100|0} stub=0x00087547:{0x41200000|0} poke=0x412000CC:float
// PON_FIXTURE moff: poke=0x412000D0:float poke=0x412000D4:float poke=0x4120014C:int
// PON_FIXTURE moff: poke=0x40500330:{0x8000|0|0x8000} stub=0x00097BA6:{0|1}
// PON_TEST: conv=thiscall this=0x4F000100 args=int ret=void seeds=256 use=header use=moff
PON_FUNC(0x0008790F) void AIHeader::MeleeOff(s32 unused) {
    s32 now = AI_LevelTime();
    if (m_1FC == now)
        m_1FC = now - 1;
    actor->ai->fightAI->SetFightMessage_0005C200(1);
    if (Actor_WeaponCheck_00049E2C(actor)) {
        if (!AI_Blocked(brain, 11))
            actor->m_A0 |= 0x1000000;
    } else if (actor->weapon == NULL && m_315 == 1 && brain->m_490 == brain->m_494 && brain->m_2DC > 0) {
        AIActor* pickup = FindWeapon(0);
        if (pickup != NULL)
            brain->GoTo_00099FC7(4, 10, pickup->pos, pickup->id, 0);
    }
    AIBrain* b = brain;
    if (((b->m_330 >> 15) & 1) && !AI_Blocked(b, 14) && !AI_Blocked(b, 13) && Actor_WeaponCheck_00049E2C(actor) &&
        !brain->HasAction_00097BA6(0xD))
        brain->StartAction_0009A013(0xD, 0, 0, 0);
    brain->Fn_00097B2A(0, 0);
}

// Whether to hit the target in melee: no ready weapon, a target, brain option
// 0x100, not blocked, engaged within 90 updates, and the melee vortex (+0x31C)
// plus 120 exceeds the squared distance (the original compares a length with
// a squared length).
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool seeds=256 use=header stub=0x00083540:{0|1|0|0}
// PON_TEST: poke=0x4F0002B4:{0x41000000|0x41000000|0} poke=0x40500330:{0x100|0|0x100} poke=0x4050008C:{0|0x2000|0}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409006B0:{100|200} poke=0x4F0002FC:{90|50} execute=0x00083751
// PON_TEST: poke=0x4F00041C:{0x43F50000|0|0x7FC00000} stub=0x00017DC0:f{100|610|611|1e6}
PON_FUNC(0x00087A58) bool AIHeader::WantsMelee() {
    if (WeaponIsReady())
        return false;
    AIActor* target = m_1B4;
    if (target == NULL)
        return false;
    if (!((brain->m_330 >> 8) & 1))
        return false;
    if (AI_Blocked(brain, 13))
        return false;
    if (!IsRecent(0x5A))
        return false;
    return (x87)m_31C + (x87)120.0f > Vec3_DistanceSq_00017DC0(&actor->pos, &target->pos);
}

// The best hide node: of the team entries flagged 0x200 (not 0x100), the one
// nearest the actor among those at least 900 units from the target (or the
// actor), else the first one between 400 and 900 units.
// PON_FIXTURE hide: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x41000000 poke=0x4100004C:{2|1|0}
// PON_FIXTURE hide: poke=0x4100009C:0x41100000 poke=0x41100054:{3|1} poke=0x41100084:0x41200000
// PON_FIXTURE hide: poke=0x41100144:{2|0} poke=0x41100174:0x41300000 poke=0x41200000:{0x200|0x300|0}
// PON_FIXTURE hide: poke=0x4120003C:{0x200|0x200} poke=0x41200078:{0x200|0x100} poke=0x41300000:0x200
// PON_FIXTURE hide: poke=0x4F0002B4:{0|0x41400000} poke=0x414000CC:float poke=0x414000D0:float poke=0x414000D4:float
// PON_FIXTURE hide: stub=0x00017DC0:f{1e5|1e6|2e5|810000|5e6|300000} stub=0x0008444F:0x41500000
// PON_TEST: conv=thiscall this=0x4F000100 args=int ret=ptr seeds=256 use=header use=hide deref=0x00017DC0:0:12
PON_FUNC(0x00087AD6) AITeamEntry* AIHeader::FindHideNode(s32 unused) {
    AITeamEntry* best = NULL;
    AITeamEntry* fallback = NULL;
    GamePointers13CView* level = (GamePointers13CView*)g_gamePointers->m_13C;
    u8* teams = (u8*)level->teams;
    Vec3 ref = actor->pos;
    f32 bestDistance = 2.73e37f;
    if (m_1B4 != NULL)
        ref = m_1B4->pos;
    s32 teamCount = level->teamCount;
    if (teamCount <= 0)
        return NULL;
    AITeam* team = (AITeam*)teams;
    do {
        s32 n = team->entryCount;
        AITeamEntry* entry = team->entries;
        for (; n > 0; n--) {
            u32 flags = entry->flags;
            if (!(flags & 0x100) && ((flags >> 9) & 1)) {
                x87 d = Vec3_DistanceSq_00017DC0(&ref, &entry->pos);
                f32 dF = (f32)d;
                if ((x87)810000.0f > d) {
                    if (best == NULL && fallback == NULL && dF > 160000.0f)
                        fallback = entry;
                } else {
                    Vec3 tmp;
                    x87 d2 = Vec3_DistanceSq_00017DC0(GetPosition(&tmp), &entry->pos);
                    f32 d2F = (f32)d2;
                    if ((x87)bestDistance > d2) {
                        best = entry;
                        bestDistance = d2F;
                    }
                }
            }
            entry = (AITeamEntry*)((u8*)entry + 0x3C);
        }
        team = (AITeam*)((u8*)team + 0xF0);
    } while (--teamCount != 0);
    if (best == NULL && fallback != NULL)
        best = fallback;
    return best;
}

// Whether the actor should flee (brain flag 0x10 required): always with no
// courage (+0x238 = 0; only with 0x002FBF5C set when positive), else when the
// courage (+0x239) less its own losses and the squad's, plus the target's,
// drops to 0x002D0880 (-100).
// PON_FIXTURE flee: poke=0x40500008:{0x10|0x10|0x10|0} poke=0x002FBF5C:{0|1|1} poke=0x40500238:{0|1|0xFF|0}
// PON_FIXTURE flee: poke=0x40500239:{0|5|0x9C|0x7F} poke=0x40000178:{0x41000000|0} poke=0x41000864:0x41100000
// PON_FIXTURE flee: poke=0x41100028:{100|0|50} poke=0x400003C0:{0x42480000|0|0x42C80000}
// PON_FIXTURE flee: poke=0x4F0002BC:{0|0x41200000} poke=0x4F0002B4:{0x41300000|0} poke=0x41300178:{0x41000000|0}
// PON_FIXTURE flee: poke=0x413003C0:{0|0x42200000} poke=0x4130016C:0x4F000400 poke=0x4F000460:0x40000000
// PON_FIXTURE flee: poke=0x410005D4:{0|0x200} poke=0x4050027C:{0|0x41400000} poke=0x4140029C:{3|1} poke=0x414002A0:{4|0}
// PON_FIXTURE flee: poke=0x002D0880:{0xC2C80000|0x42C80000}
// PON_TEST: conv=thiscall this=0x4F000100 args=int ret=bool seeds=512 use=header use=flee
PON_FUNC(0x00087C31) bool AIHeader::ShouldFlee(s32 unused) {
    AIBrain* b = brain;
    if (!(b->flags & 0x10))
        return false;
    if (g_aiFleeAlways == 0 && b->courageFlag > 0)
        return false;
    bool flee = false;
    if (b->courageFlag == 0)
        flee = true;
    else if (b->courage == 0)
        return false;
    f32 value = (f32)b->courage;
    AIActor* me = actor;
    if (me->ai != NULL) {
        f32 health = me->health / (f32)me->ai->fightAI->maxHealth;
        value = value - (1.0f - health) * g_aiFleeOwnLoss * 100.0f;
    }
    AIActor* target = m_1BC;
    if (target == NULL)
        target = m_1B4;
    if (target != NULL && target->ai != NULL && !(target->header->actor->ai->m_5D4 & 0x200)) {
        f32 health = target->health / (f32)target->ai->fightAI->maxHealth;
        value = (1.0f - health) * g_aiFleeTargetLoss * 100.0f + value;
    }
    if (b->squad != NULL) {
        AISquad* squad = brain->squad;
        f32 left = (f32)squad->count / (f32)squad->size;
        value = value - (1.0f - left) * g_aiFleeSquadLoss * 100.0f;
    }
    if (g_aiFleeLimit >= value)
        flee = true;
    return flee;
}

// Sets the actor's target: keeps the old one while the brain holds it (flag
// 0x2000) unless `force`; a new target clears the brain's flags 0x2000 / 0xE,
// stops its move in header state 2, warns about friendly or dying targets,
// and counts the attackers of each actor (header +0x204).
// PON_FIXTURE tgt: poke=0x4F0002B4:{0|0x41000000|0x41100000} poke=0x40500008:{0|0x2000|0x200E|0xFFFF}
// PON_FIXTURE tgt: poke=0x4100016C:0x4F000400 poke=0x4110016C:0x4F000600 poke=0x4F000460:0x41000000
// PON_FIXTURE tgt: poke=0x4F000660:0x41100000 poke=0x41000178:0x41200000 poke=0x41100178:0x41300000
// PON_FIXTURE tgt: poke=0x412005D4:{0|0x200} poke=0x413005D4:{0x200|0} poke=0x4F000414:{2|0|0} poke=0x4F000415:{0|2|1}
// PON_FIXTURE tgt: poke=0x4050033C:{1|0} poke=0x4F00045C:0x41400000 poke=0x4F00065C:0x41500000 stub=0x0009C298:{0|1|2}
// PON_FIXTURE tgt: poke=0x4100014C:int poke=0x4110014C:int poke=0x4F000504:int poke=0x4F000704:int poke=0x40500094:int
// PON_TEST: conv=thiscall this=0x4F000100 args={0|0x41000000|0x41100000},{0|1|0x100} ret=void seeds=512
// PON_TEST: use=header use=tgt
PON_FUNC(0x00087D92) void AIHeader::SetTarget(AIActor* target, bool force) {
    if (m_1B4 == target)
        return;
    if (force && (brain->flags & 0x2000))
        brain->flags &= ~0x2000u;
    if (m_1B4 != NULL) {
        if ((m_1B4->header->actor->ai->m_5D4 & 0x200) || target == NULL) {
            brain->flags &= ~0x2000u;
            if (target == NULL)
                goto change;
        }
        if ((brain->flags & 0x2000) && !force)
            return;
    }
change:
    if (target != m_1B4) {
        brain->flags &= ~0x2000u;
        brain->flags &= ~0xEu;
        if ((m_314 == 2 || m_315 == 2) && brain->m_33C != 0)
            brain->SetMove_00097945(0, 0, 0);
        if (target == NULL) {
            AI_ClearTarget(actor);
            StopAim();
            ClearAimOffsets();
        }
    }
    if (target != NULL) {
        if (brain->Notify_0009C298(target->header->brain) == 1)
            RimTrace("WARNING: Target for AI #%d set to Friendly (#%d)!!\n", brain->m_94, target->id);
        if (target->header->actor->ai->m_5D4 & 0x200)
            RimTrace("WARNING: Target for AI  #%d set to dead/dying actor(#%d). (Don't worry, just continue)\n",
                     brain->m_94, target->id);
        m_1CC = target->id;
    }
    AIActor* old = m_1B4;
    if (target != old) {
        if (old != NULL)
            old->header->m_204--;
        if (target != NULL)
            target->header->m_204++;
    }
    m_1B4 = target;
}

// The distance the actor wants to keep for move mode `mode`: mode 2 (attack)
// uses the weapon range plus the brain's +0x284 (+270 with pad bit 0x40 of the
// last update) when it can reach the target and may shoot, else 150 (+35 while
// engaged); 2.73e37 means "anywhere" (mode 11, or no reachable cover).
// PON_FIXTURE dist: poke=0x002EEC54:0x40900000 poke=0x40900004:{0|1|4} poke=0x40500094:{0|4|1}
// PON_FIXTURE dist: stub=0x00098C7F:{0|1|0|1} poke=0x4F0002B4:{0x41000000|0x41000000|0} poke=0x405006DA:{1|0}
// PON_FIXTURE dist: poke=0x40500339:{0|8|0|0} stub=0x00083602:{1|0|1} poke=0x40500330:{0|0x100|0x200000|0}
// PON_FIXTURE dist: stub=0x00049DAC:{1|0|1} stub=0x00086E1F:{0|1|0} poke=0x4F000418:{0|0x42C80000|0}
// PON_FIXTURE dist: poke=0x4F00041C:{0|0x42C80000} poke=0x40500284:float
// PON_FIXTURE dist: poke=0x40500324:{0|0x40|0xFFFFFFBF} poke=0x409006B0:{100|200} poke=0x4F0002FC:{90|50}
// PON_FIXTURE dist: poke=0x40000420:{0|0x41700000} poke=0x4170043C:0x41710000 poke=0x41710128:0x41720000
// PON_FIXTURE dist: poke=0x417200E0:{0|900|0x7FFFFFFF}
// PON_TEST: conv=thiscall this=0x4F000100 args={2|2|2|11|4|8|9|10|3|0|7} ret=float seeds=512 use=header use=dist
// PON_TEST: execute=0x00083751,0x000845F1
PON_FUNC(0x00087F09) f32 AIHeader::KeepDistance(s32 mode) {
    if (mode == 11) {
        if (((brain->m_94 ^ g_gamePointers->m_004) & 3) == 0 && brain->Accepts_00098C7F(&actor->pos, 0, 0.0f))
            return 2.73e37f;
        return g_ai_2D0824;
    }
    if (mode == 2) {
        if (m_1B4 == NULL)
            return 1000.0f;
        if (((brain->m_94 ^ g_gamePointers->m_004) & 3) == 0 && brain->m_6DA != 0 &&
            !brain->Accepts_00098C7F(&actor->pos, 0, 0.0f) && !brain->Accepts_00098C7F(&m_214, 0, 0.0f))
            return 2.73e37f;
        if (brain->m_338 & 0x800)
            return g_ai_2D0828;
        if (!Actor_CanReach(actor, m_1B4, 3, false))
            return g_ai_2D0824;
        if (!((brain->m_330 >> 8) & 1) && Actor_WeaponCheck_00049DAC(actor)) {
            if (AI_GrenadeAllowed(actor, m_1B4, -1) || (m_318 == 0.0f && m_31C == 0.0f) ||
                ((brain->m_330 >> 21) & 1)) {
                AIBrain* b = brain;
                f32 range = (f32)(WeaponRange() + (x87)b->m_284);
                if (!((b->prevPad >> 6) & 1))
                    return range;
                return g_ai_2D0830 + range;
            }
        }
        f32 d = g_ai_2D0828;
        if (!IsRecent(0x2D))
            return d;
        return g_ai_2D0838 + d;
    }
    if (mode == 4)
        return g_ai_2D0834 + g_ai_2D0824;
    if (mode == 8)
        return 10.0f;
    if (mode == 9)
        return g_ai_2D0828;
    if (mode == 10) {
        if (actor->weapon != NULL)
            return 10000.0f;
        return 10.0f;
    }
    if (mode == 3)
        return 5.0f;
    return g_ai_2D0824;
}

// 10 when `other` (reachable, with an AI) is within the larger of its AI's
// +0x6C4 * 100 * header +0xC4 and the mean of both actors' +0x1AC (and 4000
// units at most), else 0.
// PON_FIXTURE close: poke=0x41000178:{0x41100000|0x41100000|0} poke=0x4100016C:0x4F000400 poke=0x4F000460:0x41000000
// PON_FIXTURE close: poke=0x41000088:{0x20000000|0|0x20000000} stub=0x00017DC0:f{100|1.6e7|16000001|2500|1e6}
// PON_FIXTURE close: poke=0x411006C4:{0x3F800000|0x40000000|0} poke=0x4F0001C4:{0x3F800000|0x40400000}
// PON_FIXTURE close: poke=0x400001AC:float poke=0x410001AC:float
// PON_TEST: conv=thiscall this=0x4F000100 args=0x41000000 ret=int seeds=256 use=header use=close
PON_FUNC(0x00088140) s32 AIHeader::IsClose(AIActor* other) {
    if (other->ai == NULL)
        return 0;
    if (!(other->header->actor->m_88 & 0x20000000))
        return 0;
    AIActor* me = actor;
    f32 d2 = (f32)Vec3_DistanceSq_00017DC0(&me->pos, &other->pos);
    if (d2 > 1.6e7f)
        return 0;
    f32 a = other->ai->m_6C4 * 100.0f * m_C4;
    f32 b = (me->m_1AC + other->m_1AC) * 0.5f;
    f32 r = a > b ? a : b;
    if (r * r > d2)
        return 10;
    return 0;
}

// Tells the brain about every other AI (not an ally) close to the actor:
// event 1 and a list entry 2 with its position (not while blocked, bits 1 and 5).
// PON_FIXTURE alert: poke=0x4050008C:{0|2|0x22|0} poke=0x40500084:{0|0|0|0x20}
// PON_FIXTURE alert: stub=0x0009D177:{0x41000000|0x41100000|0|0x41000000|0} poke=0x41000280:0x4F000400
// PON_FIXTURE alert: poke=0x41100280:0x4F000600 poke=0x4F000460:0x41200000 poke=0x4F000660:0x41300000
// PON_FIXTURE alert: stub=0x0009C298:{0|1|0} stub=0x00088140:{0|10|10} poke=0x412000CC:float poke=0x412000D0:float
// PON_FIXTURE alert: poke=0x412000D4:float poke=0x4120016C:int poke=0x413000CC:float poke=0x4130016C:int
// PON_TEST: conv=thiscall this=0x4F000100 ret=void seeds=128 use=header use=alert
PON_FUNC(0x000881F0) void AIHeader::AlertOthers() {
    AIBrain* b = brain;
    if (AI_Blocked(b, 1) && AI_Blocked(b, 5))
        return;
    for (AIBrain* other = g_aiGroup_002FBEA8.Next_0009D177(NULL); other != NULL;
         other = g_aiGroup_002FBEA8.Next_0009D177(other)) {
        AIActor* oa = other->owner->actor;
        if (brain->Notify_0009C298(other))
            continue;
        s32 v = IsClose(oa);
        if (v == 0)
            continue;
        brain->Event_0009AA64(1, v, &oa->pos, oa);
        brain->list.Add_0009C457(oa->header, oa->pos, 2, 0);
    }
}

// Reacts to being hit by `src`: takes it as the target (unless one is set and
// changes are blocked), then either records it (brain option 0x1000000) and
// moves to it, or stops (slots, flag 0x4000, event after 0-5 updates), barks
// event 1 and, when free, runs to a cover node (0x002FBF98) or towards the
// attacker. The second argument is not used.
// PON_FIXTURE hit: poke=0x4050008C:{0|0x2000|0|0x400|0} poke=0x40500008:{0|0x400|0} poke=0x405002A8:{0|4|3|1|0|0}
// PON_FIXTURE hit: poke=0x4F0002B4:{0|0x41000000|0x41100000} poke=0x41500060:{0x41000000|0x41100000}
// PON_FIXTURE hit: poke=0x41000000:int poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
// PON_FIXTURE hit: poke=0x40500330:{0|0x1000000|0} stub=0x00098C7F:{1|0|1} stub=0x000836DE:{1|0|1}
// PON_FIXTURE hit: poke=0x400001A0:0x41200000 poke=0x41200004:int poke=0x002FBF98:int stub=0x000962E8:{0|0x41300000}
// PON_FIXTURE hit: poke=0x41300004:float poke=0x41300008:float poke=0x4130000C:float stub=0x00098C1E:{1|0|1}
// PON_FIXTURE hit: out=0x00098C1E:1@0:float out=0x00098C1E:1@4:float out=0x00098C1E:1@8:float stub=0x0004BDF5:{0|5|3}
// PON_TEST: conv=thiscall this=0x4F000100 args=0x41500000,int ret=void seeds=512 use=header use=hit
// PON_TEST: deref=0x00098C7F:0:12
PON_FUNC(0x000882A3) void AIHeader::OnHit(AIHeader* src, s32 unused) {
    AIBrain* b = brain;
    if (AI_Blocked(b, 13) || (b->flags & 0x400) || b->state == 4 || b->state == 3)
        return;
    if (m_1B4 != NULL && m_1B4 != src->actor) {
        if (AI_Blocked(b, 10))
            return;
        SetTarget(src->actor, false);
    }
    if (brain->m_330 & 0x1000000) {
        brain->list.Add_0009C457(src, src->actor->pos, 5, 0);
        if (!brain->Accepts_00098C7F(&src->actor->pos, 2, 0.0f))
            return;
        AIActor* sa = src->actor;
        brain->EnqueueAt_00099AEB(sa->pos, 2, sa);
        return;
    }
    if (brain->state == 1)
        return;
    brain->SetSlot_000978C6(1, -1);
    brain->SetSlot_00097888(0, -1);
    brain->SetFlags_000629AD(0x4000);
    brain->Event_00097D02(AI_RandomRange_0004BDF5(0, 6));
    AI_Bark(actor, 1, src->actor, 0, FALSE);
    if (!CanActAlone())
        return;
    AITeamEntry* node = AI_FindCover_000962E8(g_aiCoverNode, 0x400, actor->team->m_04, 0, 0);
    if (node == NULL) {
        Vec3 tv;
        if (!brain->TargetVector_00098C1E(src, &tv))
            return;
        if (!brain->Accepts_00098C7F(&tv, 2, 0.0f))
            return;
        brain->EnqueueAt_00099AEB(tv, 2, src->actor);
    } else {
        g_aiCoverNode = node;
        brain->SetSlot_00097888(1, -1);
        brain->EnqueueAt_00099AEB(node->pos, 0, NULL);
    }
}

// Handles the target going out of sight (`lost`: dropped; `search`: look for
// it). A lost target ends the action, with bark 0x17 when no other hostile
// is known; a search barks 3, stops and moves to the last seen position; else
// the brain follows a remembered or known target (bark 2), or gives up.
// Afterwards a searching brain (state 1) advances its search slots 2-4 by time.
// PON_FIXTURE lose: poke=0x002EEC54:0x40900000 poke=0x409006B0:{200|50} poke=0x4F0002B4:{0x41000000|0x41000000|0}
// PON_FIXTURE lose: stub=0x0009D177:{0x41100000|0x41200000|0|0x41100000|0} poke=0x41100280:0x4F000400
// PON_FIXTURE lose: poke=0x41200280:0x4F000600 poke=0x4F000460:{0x41300000|0} poke=0x4F000660:{0x41000000|0x41300000}
// PON_FIXTURE lose: poke=0x41300178:0x41400000 poke=0x41000178:0x41400000 poke=0x414005D4:{0|0x200|0}
// PON_FIXTURE lose: stub=0x0009C2D5:{1|0|1} stub=0x0009C34F:{0|1|0|1} poke=0x4130016C:int poke=0x4100016C:int
// PON_FIXTURE lose: poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float stub=0x00017DC0:f{100|50000|40000}
// PON_FIXTURE lose: poke=0x4050008C:{0|0x2000|0} poke=0x40500008:{0|0x400|0} poke=0x405002A8:{1|1|0|1}
// PON_FIXTURE lose: poke=0x4050033C:{0|1|0} poke=0x405002AC:{0|2|3|4|1} poke=0x40500290:{0|10|200|-50}
// PON_FIXTURE lose: stub=0x0004BE19:f{0.5|0.7|0.65|0.9} stub=0x00086D8F:{0|1|1} stub=0x0009C201:{0|1|1}
// PON_FIXTURE lose: stub=0x00098BC5:{0|1|0} stub=0x00098C7F:{0|1|1} stub=0x000836DE:{1|0|1} poke=0x40500288:{0|100}
// PON_FIXTURE lose: out=0x00098C1E:1@0:float out=0x00098C1E:1@4:float out=0x00098C1E:1@8:float
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|0|0x100},{0|0|1|1} ret=void seeds=1024 use=header use=lose
// The search path's StopActing(NULL) cannot run: the target was not NULL on
// entry and only AI_Bark runs before it is read again; neither the bark code
// nor the dialog manager it calls sets a header's target (SetTarget does).
// PON_TEST: deref=0x00084696:0:12 deref=0x00098C7F:0:12 dead=0x000885E5-0x000885E5
PON_FUNC(0x000884C3) void AIHeader::OnTargetLost(bool lost, bool search) {
    s32 now = AI_LevelTime();
    AIActor* target = m_1B4;
    if (target == NULL) {
        StopActing(NULL, false);
        return;
    }
    if (lost) {
        bool alone = true;
        for (AIBrain* b = g_aiGroup_002FBEA8.Next_0009D177(NULL); b != NULL; b = g_aiGroup_002FBEA8.Next_0009D177(b)) {
            AIActor* oa = b->owner->actor;
            if (oa->ai->m_5D4 & 0x200)
                continue;
            if (!brain->IsHostile_0009C2D5(b))
                continue;
            AI_OPAQUE(oa);
            if (oa == NULL || oa == m_1B4)
                continue;
            if (brain->Knows_0009C34F(oa->header, -1, 0xE10))
                alone = false;
        }
        if (alone)
            AI_Bark(actor, 0x17, NULL, 0, FALSE);
        StopActing(NULL, false);
        return;
    }
    Vec3 p;
    if (search) {
        p = target->pos;
        AI_Bark(actor, 3, NULL, 0, FALSE);
        StopActing(m_1B4 != NULL ? &p : NULL, false);
        AIBrain* b = brain;
        if (!AI_Blocked(b, 13) && !(b->flags & 0x400)) {
            AIActor* t = m_1B4;
            if (t != NULL && Vec3_DistanceSq_00017DC0(&actor->pos, &p) > (x87)40000.0f)
                brain->EnqueueAt_00099AEB(p, 2, t);
        }
    } else {
        if (brain->list.Remembers_0009C201(target->header) && !brain->Sees_00098BC5(m_1B4)) {
            if (m_1B4 != NULL)
                brain->list.Add_0009C457(m_1B4->header, m_1B4->pos, 9, 0);
            AI_Bark(actor, 2, NULL, 0, FALSE);
            if (brain->m_33C == 0) {
                brain->TargetVector_00098C1E(m_1B4->header, &p);
                if (brain->Accepts_00098C7F(&p, 2, 0.0f))
                    brain->EnqueueAt_00099AEB(p, 2, NULL);
            }
            StopActing(NULL, true);
            return;
        }
        if (CanActAlone() && brain->Knows_0009C34F(m_1B4->header, -1, 0xF)) {
            brain->TargetVector_00098C1E(m_1B4->header, &p);
            if (brain->Accepts_00098C7F(&p, 2, 0.0f))
                brain->EnqueueAt_00099AEB(p, 2, NULL);
        } else if (m_1B4 != NULL && brain->Knows_0009C34F(m_1B4->header, -1, now - brain->m_288 - 10)) {
            StopActing(NULL, true);
            return;
        }
    }
    AIBrain* b = brain;
    if (b->state != 1)
        return;
    if (b->m_33C == 0 && b->search < 2)
        b->SetSlot_00097888(2, -1);
    if (brain->search == 2 && brain->searchTime + 12 < now && brain->m_33C == 0) {
        actor->Action_000AF4C3(10, 10.0f);
        brain->SetSlot_00097888(3, -1);
    }
    s32 step = brain->search;
    if (step < 3 || brain->searchTime + 100 >= now || brain->m_33C != 0)
        return;
    if (step != 4 && AI_RandomFloat_0004BE19(1.0f, TRUE) > (x87)0.65f && AI_IsSquadFighter(this)) {
        actor->Action_000AF4C3(0xD, 10.0f);
        brain->SetSlot_00097888(4, -1);
        return;
    }
    actor->Action_000AF4C3(0xA, 10.0f);
    brain->SetSlot_00097888(3, -1);
}

// The signed angle between the head-tracking direction and the direction
// from the head to `point`, unrounded.
// PON_FIXTURE angle: poke=0x4F000190:{0|9|3} poke=0x4F000194:{0|6} poke=0x4F000170:float poke=0x4F000174:float
// PON_FIXTURE angle: poke=0x4F000178:float poke=0x40000060:float poke=0x40000064:float poke=0x40000068:float
// PON_FIXTURE angle: poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float poke=0x400000A0:{0|0x100000}
// PON_TEST: conv=thiscall this=0x4F000100 args=float,float,float ret=double seeds=128 use=header use=angle
// PON_TEST: execute=0x00084AD5,0x0008448E,0x000833B8,0x000AF095,0x00113018,0x00112C99,0x00017DEF,0x0008333B
// PON_TEST: execute=0x001F9FF4,0x001FA0A4 deref=0x00023E46:ecx:12 deref=0x00112D8F:0:12 deref=0x00112D8F:1:12
PON_FUNC(0x00088911) x87 AIHeader::AngleTo(Vec3 point) {
    Vec3 dir = HeadTrackDirection();
    Vec3 head;
    GetHeadPosition(&head);
    Vec3 d;
    d.x = point.x - head.x;
    d.y = point.y - head.y;
    d.z = point.z - head.z;
    d.Normalize_00023E46();
    return Vec3_SignedAngleDegrees(&dir, &d);
}

// The same in the XZ plane, from the actor's flat facing (0x00022DA9) to `point`.
// PON_TEST: conv=thiscall this=0x4F000100 args=float,float ret=double seeds=128 use=header
// PON_TEST: poke=0x40000060:float poke=0x40000064:float poke=0x40000068:float poke=0x400000CC:float
// PON_TEST: poke=0x400000D4:float execute=0x00022DA9,0x001F91A8 deref=0x00022716:ecx:8 deref=0x00112D1D:0:8
// PON_TEST: deref=0x00112D1D:1:8
PON_FUNC(0x00088979) x87 AIHeader::AngleTo2D(Vec2 point) {
    Vec2 facing;
    AI_FlatFacing_00022DA9(&facing, actor);
    Vec2 d;
    d.x = point.x - actor->pos.x;
    d.y = point.y - actor->pos.z;
    d.Normalize_00022716();
    return Vec2_SignedAngleDegrees(&facing, &d);
}

// Head-tracking shortcuts: look at a point, at an actor, or a plain mode.
// PON_TEST: conv=thiscall this=0x4F000100 args={0|2|9},float,float,float,{0|30} ret=void deref=0x00084A03:2:12
PON_FUNC(0x000889DD) void AIHeader::LookAtPoint(s32 mode, Vec3 point, s32 duration) {
    headTrack.Set(mode, NULL, &point, 0, duration);
}

// PON_TEST: conv=thiscall this=0x4F000100 args={0|3|4},ptr,{0|30} ret=void
PON_FUNC(0x000889F9) void AIHeader::HeadTrack(s32 mode, AIActor* target, s32 duration) {
    headTrack.Set(mode, target, NULL, 0, duration);
}

// PON_TEST: conv=thiscall this=0x4F000100 args={0|2|5|9},int,{0|30} ret=void
PON_FUNC(0x00088A14) void AIHeader::SetHeadMode(s32 mode, s32 a4, s32 duration) {
    headTrack.Set(mode, NULL, NULL, a4, duration);
}

// One update of head tracking for header `h` (eye position and view
// direction): applies a requested mode (+0x44) and the mode's end time,
// works out the wanted look direction for the mode (0 automatic through
// ChooseLook, 1 the point, 2 the view turned by +0x40 degrees, 3 a followed
// object, 4 an actor's head, 5 straight on; overlays above 6 look at the
// target), turns the look direction (+0x0C) towards it at the reaction rate
// (mirroring it across the view when it would swing through the back), keeps
// it from pointing steeply down (rotate 150 degrees) or far behind (a 77-degree
// cone), and puts the look point (+0x18) 1000 units along it.
// PON_FIXTURE upd: poke=0x4F0001A8:{0|0|9|4|2} poke=0x4F000190:{0|1|2|3|4|5|9|12|0|7} poke=0x4F000194:{0|0|4|0|2}
// PON_FIXTURE upd: poke=0x4F0001A0:{0|0|100|50} poke=0x002EEC54:0x40900000 poke=0x409006B0:{60|100}
// PON_FIXTURE upd: poke=0x4F0002B4:{0|0x41000000} poke=0x410000CC:float poke=0x410000D0:float poke=0x410000D4:float
// PON_FIXTURE upd: poke=0x4F000170:{0|0x3F800000|0x3F3504F3} poke=0x4F000174:{0|0xBF7FBE77|0x3F3504F3|0}
// PON_FIXTURE upd: poke=0x4F000178:{0x3F800000|0|0xBF800000} poke=0x4F000164:float poke=0x4F000168:float
// PON_FIXTURE upd: poke=0x4F00016C:float poke=0x4F0001A4:{0|30|-45} poke=0x4F00018C:{0x41100000|0x41200000}
// PON_FIXTURE upd: poke=0x41100084:{0|0x41300000} poke=0x41300000:0x41400000 poke=0x41400030:float
// PON_FIXTURE upd: poke=0x41100038:float poke=0x4110003C:float poke=0x41100040:float poke=0x4F000188:{0|0x41200000}
// PON_FIXTURE upd: poke=0x41200498:{0|1} poke=0x4120016C:0x4F000400 poke=0x412000CC:float poke=0x412000D4:float
// PON_FIXTURE upd: stub=0x000AF083:{1|0|1} poke=0x4F000444:{0|1} poke=0x4F000434:float poke=0x4F000438:float
// PON_FIXTURE upd: poke=0x4F00043C:float poke=0x40500008:{0|0x10}
// PON_FIXTURE upd: stub=0x000844BD:0x41600000
// PON_FIXTURE upd: poke=0x41600000:float poke=0x41600004:float poke=0x41600008:float stub=0x0008491A:f{0.15|0.33|1}
// PON_TEST: conv=thiscall this=0x4F000164 args=0x4F000100,float,float,float,{0x3F800000|0|0xBF800000},0,{0|0x3F800000}
// PON_TEST: ret=void seeds=1024 use=header use=upd
// PON_TEST: execute=0x00023E46,0x001F91A8,0x000832F9,0x0011308C,0x00112E7C,0x00113018,0x00112C99,0x00017DEF
// PON_TEST: execute=0x0008333B,0x001F9FF4,0x001FA0A4,0x00084A03,0x0008448E,0x000833B8,0x000AF095
// PON_TEST: execute=0x00084C9A
PON_FUNC(0x00088A2F) void AIHeadTrack::Update(AIHeader* h, Vec3 eye, Vec3 dir) {
    Vec3 head;
    h->GetHeadPosition(&head);
    if (request != 0 && request != current)
        Set(request, NULL, NULL, 0, 0);
    s32 cur = current;
    s32 mode = cur != 0 ? cur : saved;
    if (mode <= 6) {
        if (endTime != 0 && AI_LevelTime() > endTime) {
            if ((cur != 0 ? cur : saved) != 0) {
                saved = 0;
                current = 0;
            }
        }
    } else if (request == 0) {
        current = saved;
    }
    Vec3 want = lookAt;
    mode = current != 0 ? current : saved;
    if (mode > 6) {
        AIActor* target = h->m_1B4;
        if (target != NULL) {
            want.x = target->pos.x - head.x;
            want.y = target->pos.y - head.y;
            want.z = target->pos.z - head.z;
            want.Normalize_00023E46();
        } else {
            want = dir;
        }
        request = 0;
    }
    mode = current != 0 ? current : saved;
    switch (mode) {
    case 0:
        if (h->actor->IsPlayer_000AF083() && h->m_344 != 0) {
            want.x = h->m_334.x - head.x;
            want.y = h->m_334.y - head.y;
            want.z = h->m_334.z - head.z;
            want.Normalize_00023E46();
        } else {
            Vec3 chosen;
            Vec3* p = AI_ChooseLook_00084C9A(this, &chosen, h, eye, dir);
            want = *p;
            if (current != 0 || saved != 0)
                want = lookAt;
        }
        break;
    case 3: {
        AIFollowObject* follow = (AIFollowObject*)followActor;
        if (follow->m_84 != NULL)
            point = *(Vec3*)((u8*)*follow->m_84 + 0x30);
        else
            point = follow->m_38;
    }
        // fall through
    case 1:
        want.x = point.x - head.x;
        want.y = point.y - head.y;
        want.z = point.z - head.z;
        want.Normalize_00023E46();
        break;
    case 2:
        if ((f32)m_40 == 0.0f) {
            want = dir;
        } else {
            Vec3 tmp;
            Vec3* p = HeadingToDirXZ(
                &tmp, (f32)AI_WrapDegrees_00017DEF((f32)((x87)m_40 + dir.XZ().HeadingDegrees())));
            want = *p;
        }
        break;
    case 4: {
        AIActor* look = lookActor;
        if (look != NULL) {
            if (look->m_498 != 0)
                look->header->GetHeadPosition(&point);
            else
                point = look->pos;
        }
        Vec3 tmp;
        Vec3* e = h->GetEyePosition(&tmp);
        want.x = point.x - e->x;
        want.y = point.y - e->y;
        want.z = point.z - e->z;
        want.Normalize_00023E46();
        break;
    }
    case 5:
        want = dir;
        break;
    }

    f32 d = dir.x * want.x + dir.z * want.z + dir.y * want.y;
    if (-0.5f > d) {
        d = 1.0f;
        want = dir;
    }
    f32 limit = 0.422f > d ? 0.966f : 0.9994f;
    if (limit > lookAt.z * want.z + lookAt.y * want.y + lookAt.x * want.x) {
        f32 rate = h->ReactionTime();
        if (0.5f > dir.x * want.x + dir.z * want.z + dir.y * want.y) {
            f32 s1 = Vec3_CrossSignXZ(&dir, &want);
            f32 s2 = Vec3_CrossSignXZ(&lookAt, &want);
            if ((0.0f > s1 && s2 > 0.0f) || (s1 > 0.0f && 0.0f > s2)) {
                Vec3 a;
                f32 t = want.y * 0.0f;
                if (0.0f > s2) {
                    a.x = t - want.z;
                    a.y = want.z * 0.0f - want.x * 0.0f;
                    a.z = want.x - t;
                } else {
                    a.x = want.z - t;
                    a.y = want.x * 0.0f - want.z * 0.0f;
                    a.z = t - want.x;
                }
                eye = a;
                eye.Normalize_00023E46();
                f32 k = (lookAt.z * eye.z + lookAt.y * eye.y + eye.x * lookAt.x) * 2.0f;
                lookAt.x = lookAt.x - eye.x * k;
                lookAt.y = lookAt.y - eye.y * k;
                lookAt.z = lookAt.z - eye.z * k;
            }
        }
        Vec3 lerped = Vec3_LerpDirection(rate, &lookAt, &want);
        lookAt = lerped;
    }
    aimPoint.x = lookAt.x * 1000.0f + head.x;
    aimPoint.y = lookAt.y * 1000.0f + head.y;
    aimPoint.z = lookAt.z * 1000.0f + head.z;
    if (-0.866f > lookAt.y) {
        Vec3 r;
        r.x = 0.0f;
        r.y = 1.0f;
        r.z = 0.0f;
        Vec3 axis;
        f32 t = lookAt.y * 0.0f;
        axis.x = t - lookAt.z;
        axis.y = lookAt.z * 0.0f - lookAt.x * 0.0f;
        axis.z = lookAt.x - t;
        axis.Normalize_00023E46();
        r.RotateAboutAxis(&axis, 150.0f);
        lookAt = r;
    }
    if (0.1768f > lookAt.z * dir.z + dir.x * lookAt.x) {
        f32 side = Vec3_CrossSignXZ(&dir, &lookAt);
        Vec3 flat = dir;
        f32 angle = (f32)((x87)side * (x87)77.0f);
        if (fabs((f64)lookAt.y) > 0.001f) {
            flat.y = lookAt.y;
            flat.Normalize_00023E46();
        }
        x87 radians = (x87)angle * (x87)-0.0055555557f * (x87)3.1415927f;
        f32 radiansF = (f32)radians;
        f32 sn = (f32)sin((f64)radians);
        f32 cs = (f32)cos((f64)radiansF);
        lookAt.x = cs * flat.x + flat.z * sn;
        lookAt.y = flat.y;
        lookAt.z = flat.z * cs - flat.x * sn;
    }
    request = 0;
}

// ==== teardown and team helpers ======================================================================

void AI_Fn_00095EE1(AIHeader* h);       // SX2AI.cpp
PON_REF(0x00095EE1, &AI_Fn_00095EE1);
AIHeader* AI_NextOnPath_000961EC(GamePointers* gp, AIPathRef* path, AIHeader* prev);   // SX2AI.cpp
PON_REF(0x000961EC, &AI_NextOnPath_000961EC);
void AI_Event_000A54C7(AIActor* actor, s32 id, s32 delay, u32 flags, s32 a5, s32 a6, s32 a7);
PON_REF(0x000A54C7, &AI_Event_000A54C7);
PON_REF(0x000A0921, &AINavPoly::Find_000A0921);
PON_REF(0x000A1DDB, &AINavPoly::TestPath_000A1DDB);

// Deletes the actor's AI: leaves its path, leaves the AI group and, for an
// actor whose +0x498 is set, also deletes the brain (scalar deleting
// destructor, vtable slot 0) after taking it out of the group; then frees the
// header through the allocator's free hook.
// PON_TEST: args=0x4F000100 ret=void seeds=128 use=header poke=0x4F0003C8:{0x41000000|0}
// PON_TEST: poke=0x41000038:{0x41100000|0} poke=0x40000498:{1|0|0x100} poke=0x4F00015C:{0x40500000|0}
// PON_TEST: poke=0x40500000:0x41800000 poke=0x41800000:0x000853AD poke=0x002EFB0C:0x7C100000
PON_FUNC(0x000891C3) __attribute__((disable_tail_calls)) void AI_DeleteHeader(AIHeader* h) {
    if (h->m_2C8 != NULL)
        AI_LeavePath(h->m_2C8->m_38, h->actor);
    g_aiGroup_002FBEA8.RemoveHeader_0009D52B(h);
    if (h->actor->m_498 != 0 && h->brain != NULL) {
        g_aiGroup_002FBEA8.RemoveBrain_0009D42B(h->brain);
        AIBrain* brain = h->brain;
        if (brain != NULL) {
            typedef void(__thiscall * DeleteFn)(AIBrain*, s32);
            (**(DeleteFn**)brain)(brain, 1);
        }
    }
    AI_Fn_00095EE1(h);
    g_pfnFree(h);
}

// The position of the next usable team entry after `*cursor` (AI_NextTeamEntry),
// which it stores back in `*cursor`; zero when there is none. Returns `out`.
// PON_TEST: args=0x40300000,0x4F000100,0x40310000 ret=ptr seeds=128 poke=0x40310000:{0|0x41200000}
// PON_TEST: stub=0x0008518D:{0x41210000|0} poke=0x41210004:float poke=0x41210008:float poke=0x4121000C:float
PON_FUNC(0x00089227) Vec3* AI_NextTeamPosition(Vec3* out, AIHeader* h, AITeamEntry** cursor) {
    AITeamEntry* e = AI_NextTeamEntry(h, *cursor);
    *cursor = e;
    if (e == NULL) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return out;
    }
    out->x = e->pos.x;
    out->y = e->pos.y;
    out->z = e->pos.z;
    return out;
}

// Keeps the actor inside its corridor while it faces its target: picks the
// corridor side (`side` -1: the side its corridor point is on), takes the
// neighbouring slot on that side (else the other side) whose direction is
// within the slot's limit of the target, and presses pad bit 4 or 8 (strafe)
// when the actor is more than 18 (25 while already strafing) inside the
// corridor's edge, or the other one when it is more than 62 (55) outside it.
// Returns 1 when it pressed a bit.
// PON_FIXTURE strafe: poke=0x4F0002B4:{0x40800000|0x40800000|0x40800000|0} poke=0x4F0003C8:{0x41000000|0x41000000|0}
// PON_FIXTURE strafe: poke=0x41000038:0x41100000 poke=0x408000CC:{0xC2C80000|0xC2C80000|0xC2C80000|0x43160000|0xC33E0000}
// PON_FIXTURE strafe: poke=0x408000D0:{0|0|0|0x43160000|0xC33E0000} poke=0x408000D4:{0|0|0|0x43160000|0xC33E0000} poke=0x400000CC:float poke=0x400000D0:float
// PON_FIXTURE strafe: poke=0x400000D4:{0x418F3333|0x4190CCCD|0x41C73333|0x41C8CCCD|0x425B999A|0x425C6666|0x4277999A|0x42786666|0xC18F3333|0xC190CCCD|0xC1C73333|0xC1C8CCCD|0xC25B999A|0xC25C6666|0xC277999A|0xC2786666|0x43160000|0xC33E0000}
// PON_FIXTURE strafe: poke=0x41100000:{0|0|0|0x43160000|0xC33E0000} poke=0x41100004:{0|0|0|0x43160000|0xC33E0000} poke=0x41100008:{0|0|0|0x43160000|0xC33E0000} poke=0x4110000C:{0|0|0|0x43160000|0xC33E0000}
// PON_FIXTURE strafe: poke=0x41100010:{0|0|0|0x43160000|0xC33E0000} poke=0x41100014:{0|0|0|0x43160000|0xC33E0000} poke=0x41100018:{0|0|0|0x43160000|0xC33E0000} poke=0x4110001C:{0|0|0|0x43160000|0xC33E0000}
// PON_FIXTURE strafe: poke=0x41100020:{0|0|0|0x43160000|0xC33E0000} poke=0x41100024:{0|0|0|0x43160000|0xC33E0000} poke=0x41100028:{0|0|0|0x43160000|0xC33E0000} poke=0x4110002C:{0|0|0|0x43160000|0xC33E0000}
// PON_FIXTURE strafe: poke=0x41100080:float poke=0x41100084:float poke=0x41100088:float poke=0x4110008C:{0xBF000000|0x3F000000|0}
// PON_FIXTURE strafe: poke=0x41100090:float poke=0x41100094:float poke=0x41100098:float poke=0x4110009C:{0xBF000000|0x3F000000|0}
// PON_FIXTURE strafe: poke=0x411000A0:float poke=0x411000A4:float poke=0x411000A8:float poke=0x411000AC:{0xBF000000|0x3F800000}
// PON_FIXTURE strafe: poke=0x411000B0:float poke=0x411000B4:float poke=0x411000B8:float poke=0x411000BC:{0xBF000000|0x3F000000}
// PON_FIXTURE strafe: poke=0x40500324:{0|0|4|8|0xC|0x10}
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|-1|0x100} ret=int seeds=2048 use=header use=strafe
// PON_TEST: stub=0x00085351:{0|1} stub=0x00085205:{0|1|2|3|-1} execute=0x000853AD,0x000853D7,0x0008542C,0x00023E46
// PON_TEST: argmask=0x000853AD:0:0xFF
PON_FUNC(0x0008926E) BOOL AIHeader::StrafeInCorridor(s32 side) {
    if (m_1B4 == NULL)
        return 0;
    AIPathRef* path = m_2C8;
    if (path == NULL)
        return 0;
    bool right = side != 0;
    if (side == -1)
        right = CorridorOnRight();
    bool first = true;
    s32 slot = NextCorridorSlot(right);
    Vec3 p = path->SlotPoint(slot);
    f32 w = path->SlotW(slot);
    p.Normalize_00023E46();
    Vec3* target = &m_1B4->pos;
    if (w > (x87)p.y * target->y + (x87)p.z * target->z + (x87)p.x * target->x) {
        first = false;
        slot = NextCorridorSlot(!right);
        path = m_2C8;
        Vec3 q = path->SlotPoint(slot);
        w = path->SlotW(slot);
        q.Normalize_00023E46();
        target = &m_1B4->pos;
        if (w > (x87)q.y * target->y + (x87)q.z * target->z + (x87)q.x * target->x)
            return 0;
    }
    s32 i = AI_CorridorSlot(actor);
    if (!right) {
        i++;
        if (i > 3)
            i = 0;
    }
    Vec3 corner = m_2C8->m_38->corners[i];
    Vec3 dir;
    dir.x = corner.x - target->x;
    dir.y = corner.y - target->y;
    dir.z = corner.z - target->z;
    dir.Normalize_00023E46();
    f32 t = dir.y * 0.0f;
    Vec3 n;
    n.x = t - dir.z;
    n.y = dir.z * 0.0f - dir.x * 0.0f;
    n.z = dir.x - t;
    if (first ? !right : right) {
        n.x = n.x * -1.0f;
        n.y = n.y * -1.0f;
        n.z = n.z * -1.0f;
    }
    f32 edge = corner.y * n.y + corner.z * n.z + corner.x * n.x;
    Vec3* pos = &actor->pos;
    f32 dist = pos->y * n.y + pos->z * n.z + pos->x * n.x - edge;
    AIBrain* b;
    if (dist > -18.0f)
        goto inside;
    b = brain;
    {
        u32 strafing = b->prevPad & 0xC;
        if (strafing != 0 && dist > -25.0f)
            goto inside;
        if (!(-62.0f > dist)) {
            if (strafing == 0)
                return 0;
            if (!(-55.0f > dist))
                return 0;
        }
    }
    if (first)
        b->pad |= 4;
    else
        b->pad |= 8;
    return 1;
inside:
    if (first)
        brain->pad |= 8;
    else
        brain->pad |= 4;
    return 1;
}

// The actors on `path` (or just `other`) that are hostile to this one engage
// it: they remember this actor (300) and, unless they are busy (+0x400), target
// it and get event 0x2A; this actor remembers them (100) and targets them unless
// busy, and they bark 0x38 when it was not their target. For the player, only
// path actors with option 0x20000 react: the player targets them and they may
// start action 0xD (option 0x8000, a usable weapon); then the scan goes on to
// the next actor on the path even when `other` was given. Actors with brain
// flag 0x20 get slot 7 cleared (also the friendly ones when path +0x19 < 2).
// Returns whether any actor engaged.
// PON_FIXTURE onpath: poke=0x4F00045C:0x41500000 poke=0x4F000460:0x41600000 poke=0x4F00085C:0x41700000
// PON_FIXTURE onpath: poke=0x4F000860:0x41800000 poke=0x4F000715:{4|0} poke=0x4F000B15:{4|0}
// PON_FIXTURE onpath: poke=0x4F0005B4:{0x40000000|0} poke=0x4F0009B4:{0x40000000|0}
// PON_FIXTURE onpath: poke=0x41500008:{0x20|0} poke=0x41700008:{0x20|0} poke=0x40500084:{0|0x400}
// PON_FIXTURE onpath: poke=0x4050008C:{0|0|0x400} poke=0x41500084:{0|0x400|0x2000|0x4000}
// PON_FIXTURE onpath: poke=0x4150008C:{0|0|0x400|0x2000|0x4000} poke=0x41700084:{0|0x400|0x2000|0x4000}
// PON_FIXTURE onpath: poke=0x41500330:{0|0x20000|0x28000|0x400000|0x428000|0x8000}
// PON_FIXTURE onpath: poke=0x41700330:{0|0x20000|0x28000|0x400000|0x428000|0x8000} poke=0x41000019:{0|1|2|5}
// PON_TEST: conv=thiscall this=0x4F000100 args=0x41000000,{0|0|0x4F000400|0x4F000100} ret=bool seeds=1024
// PON_TEST: use=header use=onpath poke=0x4F000160:{0x40000000|0x40000000|0}
// PON_TEST: stub=0x000961EC:{0x4F000400|0x4F000800|0x4F000100|0x4F000400|0} stub=0x0009C2D5:{0|1|1}
// PON_TEST: stub=0x000AF083:{0|1} stub=0x00049E2C:{0|1} stub=0x00097BA6:{0|1}
PON_FUNC(0x00089515) bool AIHeader::EngageOnPath(AIPathRef* path, AIHeader* other) {
    if (actor == NULL || this == other)
        return false;
    bool engaged = false;
    AIHeader* h = other;
    if (h == NULL) {
        h = AI_NextOnPath_000961EC(g_gamePointers, path, NULL);
        if (h == NULL)
            return engaged;
    }
    for (;;) {
        if (h != this) {
            if (!brain->IsHostile_0009C2D5(h->brain) && path->m_19 < 2 && (h->brain->flags & 0x20))
                h->brain->SetSlot_00097888(7, -1);
            if (brain->IsHostile_0009C2D5(h->brain)) {
                if (actor->IsPlayer_000AF083() && (h->brain->m_330 & 0x20000)) {
                    if (!((brain->m_8C | brain->m_84) & 0x400))
                        SetTarget(h->actor, false);
                    if (h->brain->flags & 0x20)
                        h->brain->SetSlot_00097888(7, -1);
                    if (h->m_315 == 4 && !((h->brain->m_8C | h->brain->m_84) & 0x2000))
                        h->brain->SetMove_00097945(0, 0, 0);
                    h->brain->list.Add_0009C524(this, 300);
                    engaged = true;
                    AIBrain* b = h->brain;
                    if ((b->m_330 & 0x8000) && !((b->m_8C | b->m_84) & 0x4000) && !((b->m_8C | b->m_84) & 0x2000) &&
                        Actor_WeaponCheck_00049E2C(h->actor) && !h->brain->HasAction_00097BA6(0xD))
                        h->brain->StartAction_0009A013(0xD, 0, 0, 0);
                    goto next;
                }
                if (!((brain->m_8C | brain->m_84) & 0x400)) {
                    SetTarget(h->actor, false);
                    brain->SetFlags_000629AD(0x2000);
                    AI_Event_000A54C7(actor, 0x2A, 300, 0x2000, 0, 0, 0);
                }
                if (h->brain->flags & 0x20)
                    h->brain->SetSlot_00097888(7, -1);
                h->brain->list.Add_0009C524(this, 300);
                brain->list.Add_0009C524(h, 100);
                if (h->m_1B4 != actor)
                    AI_Bark(h->actor, 0x38, actor, 0, 0);
                AIBrain* b = h->brain;
                if (!((b->m_8C | b->m_84) & 0x400) &&
                    ((b->m_330 & 0x400000) || !Actor_WeaponCheck_00049E2C(h->actor))) {
                    h->SetTarget(actor, false);
                    h->brain->SetFlags_000629AD(0x2000);
                    AI_Event_000A54C7(h->actor, 0x2A, 300, 0x2000, 0, 0, 0);
                }
                engaged = true;
            }
        }
        if (other != NULL)
            break;
    next:
        h = AI_NextOnPath_000961EC(g_gamePointers, path, h);
        if (h == NULL)
            break;
    }
    return engaged;
}

// Lets go of the path object (brain flag 0x20, which goes with flag 1): keeps
// it in +0x2C4 and leaves it. Returns whether the actor was on one.
// PON_TEST: conv=thiscall this=0x4F000100 ret=bool use=header poke=0x40500008:{0x21|0x20|0|0xFFFFFFFF}
// PON_TEST: poke=0x4F0003C8:0x41000000 poke=0x41000038:{0x41100000|0}
PON_FUNC(0x000897FC) bool AIHeader::ReleasePath() {
    if (!(brain->flags & 0x20))
        return false;
    brain->flags &= ~0x20;
    brain->flags &= ~1;
    m_2C4 = m_2C8;
    AI_LeavePath(m_2C8->m_38, actor);
    return true;
}

// The special entrance animation for the hide node (+0x214) the actor is
// heading to (header state 0x314 == 4), or -1: tested every fourth update (by
// the AI's number) or within 5 updates of +0x1F8, never when the first actor on
// its path is hostile; the node must be 250-500 away and reachable (the
// navigation polygon's path test, else a clear line 20 above the ground).
// Closer than 310: 0x291A, closer than 400: 0x291B, else 0x291C; the last two
// become 0x2907 within 60 updates of +0x1F8; on the ceiling each is + 0x627 to
// 0x63A (0x2F41-0x2F45).
// PON_FIXTURE entrance: poke=0x4F000414:{4|4|4|0} poke=0x002EEC54:0x40900000 poke=0x40900004:{0|1|2|3}
// PON_FIXTURE entrance: poke=0x40500094:{0|1|4} poke=0x409006B0:{100|160|200} poke=0x4F0002F8:{40|41|95|96|99|101|140|150|155|200}
// PON_FIXTURE entrance: poke=0x4F0003C8:0x41000000 stub=0x000961EC:{0|0|0x4F000400} poke=0x4F00045C:0x41500000
// PON_FIXTURE entrance: stub=0x0009C2D5:{0|0|1} poke=0x40500244:{0|0x41800000|0x41800000}
// PON_FIXTURE entrance: stub=0x000A0921:{0|0x41900000|0x41900000} stub=0x000A1DDB:{0|0|1} stub=0x00085A70:{0|0|1}
// PON_FIXTURE entrance: poke=0x4050025C:{0|3|0xFFFF8001} poke=0x40000178:0x40600000 poke=0x406005F0:{0|0x000B65AB}
// PON_FIXTURE entrance: stub=0x00017DC0:f{0|62499|62500|96099|96100|159999|160000|249999|250000|250001|300000}
// PON_TEST: conv=thiscall this=0x4F000100 ret=int seeds=2048 use=header use=entrance execute=0x00083571
// PON_TEST: poke=0x40000594:{0|1} poke=0x40000590:{0|1}
PON_FUNC(0x0008982F) s32 AIHeader::HideEntrance() {
    if (m_314 != 4)
        return -1;
    GamePointers* gp = g_gamePointers;
    if (((gp->m_004 ^ brain->m_94) & 3) != 0 && m_1F8 + 5 < AI_LevelTime())
        return -1;
    AIHeader* first = AI_NextOnPath_000961EC(gp, m_2C8, NULL);
    if (first != NULL && brain->IsHostile_0009C2D5(first->brain))
        return -1;
    Vec3* pos = &actor->pos;
    Vec3* node = &m_214;
    f32 d = (f32)Vec3_DistanceSq_00017DC0(pos, node);
    if (d > 250000.0f)
        return -1;
    Vec3 from = *pos;
    from.y += 20.0f;
    Vec3 to = *node;
    to.y += 20.0f;
    bool late = false;
    if (brain->m_244 != NULL) {
        void* target = brain->m_244->Find_000A0921(*node, -1, 0);
        if (target != NULL) {
            if (brain->m_244->TestPath_000A1DDB(&actor->pos, node, brain->m_25C, target) != 0)
                return -1;
            goto reachable;
        }
    }
    if (!(AI_LineBlocked(&from, &to, actor->team) == 0))
        return -1;
reachable:
    s32 now = AI_LevelTime();
    if (m_1F8 + 60 > now)
        late = true;
    if (62500.0f > d)
        return -1;
    s32 anim;
    if (96100.0f > d) {
        anim = IsOnCeiling() ? 0x2F45 : 0x291A;
    } else if (160000.0f > d) {
        bool ceiling = IsOnCeiling();
        if (late)
            anim = ceiling ? 0x2F41 : 0x2907;
        else
            anim = ceiling ? 0x2F44 : 0x291B;
    } else {
        if (!(250000.0f > d))
            return -1;
        bool ceiling = IsOnCeiling();
        if (late)
            anim = ceiling ? 0x2F41 : 0x2907;
        else
            anim = ceiling ? 0x2F43 : 0x291C;
    }
    RimTrace("Actor %d Hide node special entrance %d at time %d\n", actor->id, anim, now);
    return anim;
}

// The usable corridor slot of `path` (not in `exclude`, a bit per slot) whose
// direction points most against the direction from the path object to
// `point`; -1 when `point` is (almost) zero or no slot points against it.
// PON_TEST: args=0x4F000100,0x41000000,float,float,float,{0|0|1|2|4|8|5|0xF} ret=int seeds=1024
// PON_TEST: poke=0x41000038:0x41100000 poke=0x41000004:float poke=0x41000008:float poke=0x4100000C:float
// PON_TEST: poke=0x41100080:float poke=0x41100084:float poke=0x41100088:float poke=0x4110008C:{0|0|0x4CBEBC20}
// PON_TEST: poke=0x41100090:float poke=0x41100094:float poke=0x41100098:float poke=0x4110009C:{0|0|0x4CBEBC20}
// PON_TEST: poke=0x411000A0:float poke=0x411000A4:float poke=0x411000A8:float poke=0x411000AC:{0|0|0x4CBEBC20}
// PON_TEST: poke=0x411000B0:float poke=0x411000B4:float poke=0x411000B8:float poke=0x411000BC:{0|0|0x4CBEBC20}
// PON_TEST: poke=0x41100070:{0x42C80000|0x42C80000|0x42480000} poke=0x41100074:{0x42C80000|0x42C80000|0x42480000}
// PON_TEST: poke=0x41100078:{0x42C80000|0x42C80000|0x42480000} poke=0x4110007C:{0x42C80000|0x42C80000|0x42480000}
// PON_TEST: execute=0x000852C0,0x00023E46
PON_FUNC(0x00089A78) s32 AI_SlotToward(AIHeader* unused, AIPathRef* path, Vec3 point, u32 exclude) {
    f32 lenSq = point.z * point.z + point.y * point.y + point.x * point.x;
    f32 neg = 0.0f - lenSq;
    f32 mag;
    if (neg >= 0.0f)
        mag = neg;
    else
        mag = 0.0f - neg;
    if (1e-6f > mag)
        return -1;
    Vec3 dir;
    dir.x = point.x - path->pos.x;
    dir.y = point.y - path->pos.y;
    dir.z = point.z - path->pos.z;
    dir.Normalize_00023E46();
    AIPoint* p = path->m_38->points;
    f32 best = 1.0f;
    s32 slot = -1;
    for (s32 i = 0; i < 4; i++, p++) {
        if (!(exclude & (1 << i)) && path->SlotUsable(i)) {
            f32 dot = p->z * dir.z + p->y * dir.y + p->x * dir.x;
            if (best > dot) {
                slot = i;
                best = dot;
            }
        }
    }
    if (best == 1.0f || best > 0.0f)
        return -1;
    return slot;
}
