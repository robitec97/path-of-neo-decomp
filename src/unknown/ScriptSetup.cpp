// ScriptSetup.cpp - the script system's set-up and helpers (0x00027565-0x0002D386):
// the character records' scripts and the trigger path routines
// ("PathRoutineList"), load points ("LoadPointList"), the level lists
// ("LevelList", "Matrix3 Test Levels", ...), level loading (".lvl_%d"), and the
// helpers the level and character scripts call (triggers, objects, spawning,
// particles, space warps, bullet attractors, camera track triggers, hit sounds).
//
// File name descriptive (no __FILE__ string). Evidence for the bounds: the
// .rdata of MainScript.cpp ends before the per-TU FLT_EPSILON / FLT_MAX / pi
// triple at 0x0027F248 that opens this file's (strings above, up to
// "playHitReax(): ..." at 0x002825D8); the next triple (0x0028261C) opens the
// path routines' file (src/unknown/PathRoutines.cpp from 0x0002D387). The code
// follows MainScript.cpp's last inline helpers (0x00027554).
#include "Matrix/Scripts/MainScript.h"

#include <pon/crt.h>

#include "unknown/SXAlloc.h"
#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/SX3Collide.h"
#include "unknown/VectorMath.h"

extern void* (*g_ssPfnRealloc_002EFB08)(void* p, u32 size, const char* name, u32 oldSize);   // Pad.cpp's g_pfnRealloc_002EFB08
PON_REF(0x002EFB08, &g_ssPfnRealloc_002EFB08);

// ==== the character records' scripts and the path routines ==========================================
// The script functions (creators) of the character records (other files; names
// from their files in the comments).
void Ss_Script_00021688(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021688
PON_REF(0x00021688, &Ss_Script_00021688);
void Ss_Script_000216C8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_000216C8
PON_REF(0x000216C8, &Ss_Script_000216C8);
void Ss_Script_00021708(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021708
PON_REF(0x00021708, &Ss_Script_00021708);
void Ss_Script_00021748(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021748
PON_REF(0x00021748, &Ss_Script_00021748);
void Ss_Script_00021788(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021788
PON_REF(0x00021788, &Ss_Script_00021788);
void Ss_Script_000217C8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_000217C8
PON_REF(0x000217C8, &Ss_Script_000217C8);
void Ss_Script_00021808(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021808
PON_REF(0x00021808, &Ss_Script_00021808);
void Ss_Script_00021848(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021848
PON_REF(0x00021848, &Ss_Script_00021848);
void Ss_Script_00021888(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021888
PON_REF(0x00021888, &Ss_Script_00021888);
void Ss_Script_000218C8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_000218C8
PON_REF(0x000218C8, &Ss_Script_000218C8);
void Ss_Script_00021908(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021908
PON_REF(0x00021908, &Ss_Script_00021908);
void Ss_Script_00021948(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021948
PON_REF(0x00021948, &Ss_Script_00021948);
void Ss_Script_00021988(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021988
PON_REF(0x00021988, &Ss_Script_00021988);
void Ss_Script_000219C8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_000219C8
PON_REF(0x000219C8, &Ss_Script_000219C8);
void Ss_Script_00021A08(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021A08
PON_REF(0x00021A08, &Ss_Script_00021A08);
void Ss_Script_00021A48(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021A48
PON_REF(0x00021A48, &Ss_Script_00021A48);
void Ss_Script_00021A88(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021A88
PON_REF(0x00021A88, &Ss_Script_00021A88);
void Ss_Script_00021AC8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021AC8
PON_REF(0x00021AC8, &Ss_Script_00021AC8);
void Ss_Script_00021B08(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021B08
PON_REF(0x00021B08, &Ss_Script_00021B08);
void Ss_Script_00021B48(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021B48
PON_REF(0x00021B48, &Ss_Script_00021B48);
void Ss_Script_00021B88(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021B88
PON_REF(0x00021B88, &Ss_Script_00021B88);
void Ss_Script_00021BC8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021BC8
PON_REF(0x00021BC8, &Ss_Script_00021BC8);
void Ss_Script_00021C08(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021C08
PON_REF(0x00021C08, &Ss_Script_00021C08);
void Ss_Script_00021C48(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021C48
PON_REF(0x00021C48, &Ss_Script_00021C48);
void Ss_Script_00021C88(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021C88
PON_REF(0x00021C88, &Ss_Script_00021C88);
void Ss_Script_00021CC8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021CC8
PON_REF(0x00021CC8, &Ss_Script_00021CC8);
void Ss_Script_00021D08(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021D08
PON_REF(0x00021D08, &Ss_Script_00021D08);
void Ss_Script_00021D48(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021D48
PON_REF(0x00021D48, &Ss_Script_00021D48);
void Ss_Script_00021D88(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021D88
PON_REF(0x00021D88, &Ss_Script_00021D88);
void Ss_Script_00021DC8(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021DC8
PON_REF(0x00021DC8, &Ss_Script_00021DC8);
void Ss_Script_00021E08(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_00021E08
PON_REF(0x00021E08, &Ss_Script_00021E08);
void Ss_Script_0002355A(LsGame* game, LsActor* actor, LsState* state);   // Cs_Create_0002355A
PON_REF(0x0002355A, &Ss_Script_0002355A);
void Ss_Script_00023D24(LsGame* game, LsActor* actor, LsState* state);   // Ms_Create_00023D24
PON_REF(0x00023D24, &Ss_Script_00023D24);
void Ss_Script_00023D64(LsGame* game, LsActor* actor, LsState* state);   // Ms_Create_00023D64
PON_REF(0x00023D64, &Ss_Script_00023D64);
void Ss_Script_00023DA4(LsGame* game, LsActor* actor, LsState* state);   // Ms_Create_00023DA4
PON_REF(0x00023DA4, &Ss_Script_00023DA4);
void Ss_Script_00023DE4(LsGame* game, LsActor* actor, LsState* state);   // Ms_Create_00023DE4
PON_REF(0x00023DE4, &Ss_Script_00023DE4);
void Ss_Script_000302C7(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_Glow
PON_REF(0x000302C7, &Ss_Script_000302C7);
void Ss_Script_00030307(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_Dropped
PON_REF(0x00030307, &Ss_Script_00030307);
void Ss_Script_00030347(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_Decaying
PON_REF(0x00030347, &Ss_Script_00030347);
void Ss_Script_00030387(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_DecayingBeam
PON_REF(0x00030387, &Ss_Script_00030387);
void Ss_Script_000303C7(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_Glow2
PON_REF(0x000303C7, &Ss_Script_000303C7);
void Ss_Script_00030407(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_Idle
PON_REF(0x00030407, &Ss_Script_00030407);
void Ss_Script_00030447(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_PickupFlash
PON_REF(0x00030447, &Ss_Script_00030447);
void Ss_Script_00037D76(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037D76
PON_REF(0x00037D76, &Ss_Script_00037D76);
void Ss_Script_00037DB6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037DB6
PON_REF(0x00037DB6, &Ss_Script_00037DB6);
void Ss_Script_00037DF6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037DF6
PON_REF(0x00037DF6, &Ss_Script_00037DF6);
void Ss_Script_00037E36(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037E36
PON_REF(0x00037E36, &Ss_Script_00037E36);
void Ss_Script_00037E76(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037E76
PON_REF(0x00037E76, &Ss_Script_00037E76);
void Ss_Script_00037EB6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037EB6
PON_REF(0x00037EB6, &Ss_Script_00037EB6);
void Ss_Script_00037EF6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037EF6
PON_REF(0x00037EF6, &Ss_Script_00037EF6);
void Ss_Script_00037F36(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037F36
PON_REF(0x00037F36, &Ss_Script_00037F36);
void Ss_Script_00037F76(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037F76
PON_REF(0x00037F76, &Ss_Script_00037F76);
void Ss_Script_00037FB6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037FB6
PON_REF(0x00037FB6, &Ss_Script_00037FB6);
void Ss_Script_00037FF6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00037FF6
PON_REF(0x00037FF6, &Ss_Script_00037FF6);
void Ss_Script_00038036(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038036
PON_REF(0x00038036, &Ss_Script_00038036);
void Ss_Script_00038076(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038076
PON_REF(0x00038076, &Ss_Script_00038076);
void Ss_Script_000380B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000380B6
PON_REF(0x000380B6, &Ss_Script_000380B6);
void Ss_Script_000380F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000380F6
PON_REF(0x000380F6, &Ss_Script_000380F6);
void Ss_Script_00038136(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038136
PON_REF(0x00038136, &Ss_Script_00038136);
void Ss_Script_00038176(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038176
PON_REF(0x00038176, &Ss_Script_00038176);
void Ss_Script_000381B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000381B6
PON_REF(0x000381B6, &Ss_Script_000381B6);
void Ss_Script_000381F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000381F6
PON_REF(0x000381F6, &Ss_Script_000381F6);
void Ss_Script_00038236(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038236
PON_REF(0x00038236, &Ss_Script_00038236);
void Ss_Script_00038276(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038276
PON_REF(0x00038276, &Ss_Script_00038276);
void Ss_Script_000382B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000382B6
PON_REF(0x000382B6, &Ss_Script_000382B6);
void Ss_Script_000382F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000382F6
PON_REF(0x000382F6, &Ss_Script_000382F6);
void Ss_Script_00038336(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038336
PON_REF(0x00038336, &Ss_Script_00038336);
void Ss_Script_00038376(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038376
PON_REF(0x00038376, &Ss_Script_00038376);
void Ss_Script_000383B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000383B6
PON_REF(0x000383B6, &Ss_Script_000383B6);
void Ss_Script_000383F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000383F6
PON_REF(0x000383F6, &Ss_Script_000383F6);
void Ss_Script_00038436(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038436
PON_REF(0x00038436, &Ss_Script_00038436);
void Ss_Script_00038476(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038476
PON_REF(0x00038476, &Ss_Script_00038476);
void Ss_Script_000384B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000384B6
PON_REF(0x000384B6, &Ss_Script_000384B6);
void Ss_Script_000384F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000384F6
PON_REF(0x000384F6, &Ss_Script_000384F6);
void Ss_Script_00038536(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038536
PON_REF(0x00038536, &Ss_Script_00038536);
void Ss_Script_00038576(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038576
PON_REF(0x00038576, &Ss_Script_00038576);
void Ss_Script_000385B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000385B6
PON_REF(0x000385B6, &Ss_Script_000385B6);
void Ss_Script_000385F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000385F6
PON_REF(0x000385F6, &Ss_Script_000385F6);
void Ss_Script_00038636(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038636
PON_REF(0x00038636, &Ss_Script_00038636);
void Ss_Script_00038676(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038676
PON_REF(0x00038676, &Ss_Script_00038676);
void Ss_Script_000386B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000386B6
PON_REF(0x000386B6, &Ss_Script_000386B6);
void Ss_Script_000386F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000386F6
PON_REF(0x000386F6, &Ss_Script_000386F6);
void Ss_Script_00038736(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038736
PON_REF(0x00038736, &Ss_Script_00038736);
void Ss_Script_00038776(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038776
PON_REF(0x00038776, &Ss_Script_00038776);
void Ss_Script_000387B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000387B6
PON_REF(0x000387B6, &Ss_Script_000387B6);
void Ss_Script_000387F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000387F6
PON_REF(0x000387F6, &Ss_Script_000387F6);
void Ss_Script_00038836(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038836
PON_REF(0x00038836, &Ss_Script_00038836);
void Ss_Script_00038876(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038876
PON_REF(0x00038876, &Ss_Script_00038876);
void Ss_Script_000388B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000388B6
PON_REF(0x000388B6, &Ss_Script_000388B6);
void Ss_Script_000388F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000388F6
PON_REF(0x000388F6, &Ss_Script_000388F6);
void Ss_Script_00038936(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038936
PON_REF(0x00038936, &Ss_Script_00038936);
void Ss_Script_00038976(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038976
PON_REF(0x00038976, &Ss_Script_00038976);
void Ss_Script_000389B6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000389B6
PON_REF(0x000389B6, &Ss_Script_000389B6);
void Ss_Script_000389F6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_000389F6
PON_REF(0x000389F6, &Ss_Script_000389F6);
void Ss_Script_00038A36(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038A36
PON_REF(0x00038A36, &Ss_Script_00038A36);
void Ss_Script_00038A76(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038A76
PON_REF(0x00038A76, &Ss_Script_00038A76);
void Ss_Script_00038AB6(LsGame* game, LsActor* actor, LsState* state);   // WS_Script_00038AB6
PON_REF(0x00038AB6, &Ss_Script_00038AB6);
// The trigger path routines (src/unknown/PathRoutines.cpp).
void Ss_PathRoutine_0002D3F5(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine00_MarkPlayer
PON_REF(0x0002D3F5, &Ss_PathRoutine_0002D3F5);
void Ss_PathRoutine_0002D984(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine01_OpenDoor0
PON_REF(0x0002D984, &Ss_PathRoutine_0002D984);
void Ss_PathRoutine_0002D9AB(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine02_OpenDoor1
PON_REF(0x0002D9AB, &Ss_PathRoutine_0002D9AB);
void Ss_PathRoutine_0002D9D2(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine03_OpenDoor2
PON_REF(0x0002D9D2, &Ss_PathRoutine_0002D9D2);
void Ss_PathRoutine_0002D430(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine04_MarkActor
PON_REF(0x0002D430, &Ss_PathRoutine_0002D430);
void Ss_PathRoutine_0002D45E(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine05_MarkNonPlayer
PON_REF(0x0002D45E, &Ss_PathRoutine_0002D45E);
void Ss_PathRoutine_0002DABC(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine06_HurtActor
PON_REF(0x0002DABC, &Ss_PathRoutine_0002DABC);
void Ss_PathRoutine_0002DA47(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine07_Anim39FC
PON_REF(0x0002DA47, &Ss_PathRoutine_0002DA47);
void Ss_PathRoutine_0002D9F9(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine08_DoorSound0
PON_REF(0x0002D9F9, &Ss_PathRoutine_0002D9F9);
void Ss_PathRoutine_0002DA20(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine09_DoorSound1
PON_REF(0x0002DA20, &Ss_PathRoutine_0002DA20);
void Ss_PathRoutine_0002DB33(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine10_FlipActor
PON_REF(0x0002DB33, &Ss_PathRoutine_0002DB33);
void Ss_PathRoutine_00023ECD(void* a, LsActor* actor, LsTrigger* trigger);   // DebugDrawSweep
PON_REF(0x00023ECD, &Ss_PathRoutine_00023ECD);
void Ss_PathRoutine_0002DBFE(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine12_PlayerFlag40To80
PON_REF(0x0002DBFE, &Ss_PathRoutine_0002DBFE);
void Ss_PathRoutine_0002DC3B(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine13_PlayerClearFlags
PON_REF(0x0002DC3B, &Ss_PathRoutine_0002DC3B);
void Ss_PathRoutine_0002DA6E(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine14_OpenDoor3
PON_REF(0x0002DA6E, &Ss_PathRoutine_0002DA6E);
void Ss_PathRoutine_0002DA95(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine15_DoorSound3
PON_REF(0x0002DA95, &Ss_PathRoutine_0002DA95);
void Ss_PathRoutine_0002DC69(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine16_KillActor
PON_REF(0x0002DC69, &Ss_PathRoutine_0002DC69);
void Ss_PathRoutine_0002DDAD(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine17_KillNonPlayer
PON_REF(0x0002DDAD, &Ss_PathRoutine_0002DDAD);
void Ss_PathRoutine_0002DEB2(void* a, LsActor* actor, LsTrigger* trigger);   // PathRoutine18_KillPlayer
PON_REF(0x0002DEB2, &Ss_PathRoutine_0002DEB2);
void Ms_Create_0002737D(LsGame* game, LsActor* actor, LsState* state);   // MainScript.cpp
PON_REF(0x0002737D, &Ms_Create_0002737D);

// The script of character record `index` (100-byte records at GamePointers +0x154, +0x24).
typedef void (*SsRecordScript)(LsGame* game, LsActor* actor, LsState* state);
#define SS_SCRIPT(index) (*(SsRecordScript*)(game->characters + (index) * 100 + 0x24))
// Path routine `index` (the list grows by one each time).
#define SS_PATH_ROUTINE(index, fn)                                                                    \
    do {                                                                                               \
        game->pathRoutines = (void**)g_ssPfnRealloc_002EFB08(game->pathRoutines,                       \
                                                             game->numPathRoutines * 4 + 4,            \
                                                             "PathRoutineList", game->numPathRoutines * 4); \
        game->pathRoutines[game->numPathRoutines] = (void*)(fn);                                       \
        game->numPathRoutines = (index) + 1;                                                           \
    } while (0)

// Gives every character record its script and builds the path routine list.
// PON_TEST: args=ptr ret=void poke=0x40000254:0x40800000 poke=0x400002A0:{0|3} poke=0x400002A4:{0|0x40900000}
// PON_TEST: poke=0x002EFB08:0x00046AC8 stub=0x00046AC8:{0x40A00000|0x40B00000}
PON_FUNC(0x00027565) void Script_RegisterScripts(LsGame* game) {
    game->mainScript = (LsScriptFn)Ms_Create_0002737D;
    SS_SCRIPT(14) = Ss_Script_0002355A;
    SS_SCRIPT(269) = Ss_Script_0002355A;
    SS_SCRIPT(39) = Ss_Script_0002355A;
    SS_SCRIPT(40) = Ss_Script_0002355A;
    SS_SCRIPT(298) = Ss_Script_0002355A;
    SS_SCRIPT(163) = Ss_Script_0002355A;
    SS_SCRIPT(69) = Ss_Script_0002355A;
    SS_SCRIPT(72) = Ss_Script_0002355A;
    SS_SCRIPT(68) = Ss_Script_00021688;
    SS_SCRIPT(73) = Ss_Script_0002355A;
    SS_SCRIPT(132) = Ss_Script_0002355A;
    SS_SCRIPT(120) = Ss_Script_0002355A;
    SS_SCRIPT(122) = Ss_Script_0002355A;
    SS_SCRIPT(254) = Ss_Script_0002355A;
    SS_SCRIPT(38) = Ss_Script_0002355A;
    SS_SCRIPT(44) = Ss_Script_000217C8;
    SS_SCRIPT(0) = Ss_Script_00021908;
    SS_SCRIPT(1) = Ss_Script_00021C88;
    SS_SCRIPT(47) = Ss_Script_00021DC8;
    SS_SCRIPT(52) = Ss_Script_00021A88;
    SS_SCRIPT(281) = Ss_Script_00021A88;
    SS_SCRIPT(297) = Ss_Script_00021A88;
    SS_SCRIPT(95) = Ss_Script_00021A88;
    SS_SCRIPT(184) = Ss_Script_00021A08;
    SS_SCRIPT(123) = Ss_Script_00021A48;
    SS_SCRIPT(51) = Ss_Script_00021808;
    SS_SCRIPT(49) = Ss_Script_00021808;
    SS_SCRIPT(50) = Ss_Script_00021808;
    SS_SCRIPT(53) = Ss_Script_00021B88;
    SS_SCRIPT(145) = Ss_Script_00021B88;
    SS_SCRIPT(146) = Ss_Script_00021B88;
    SS_SCRIPT(56) = Ss_Script_00021B88;
    SS_SCRIPT(57) = Ss_Script_00021B88;
    SS_SCRIPT(147) = Ss_Script_00021B88;
    SS_SCRIPT(54) = Ss_Script_00021CC8;
    SS_SCRIPT(55) = Ss_Script_00021CC8;
    SS_SCRIPT(59) = Ss_Script_00021948;
    SS_SCRIPT(287) = Ss_Script_00021988;
    SS_SCRIPT(156) = Ss_Script_00021988;
    SS_SCRIPT(153) = Ss_Script_00021988;
    SS_SCRIPT(154) = Ss_Script_00021988;
    SS_SCRIPT(61) = Ss_Script_00021708;
    SS_SCRIPT(5) = Ss_Script_00021808;
    SS_SCRIPT(78) = Ss_Script_00021708;
    SS_SCRIPT(77) = Ss_Script_00021808;
    SS_SCRIPT(76) = Ss_Script_00021808;
    SS_SCRIPT(79) = Ss_Script_00021808;
    SS_SCRIPT(143) = Ss_Script_00021808;
    SS_SCRIPT(144) = Ss_Script_00021808;
    SS_SCRIPT(150) = Ss_Script_00021808;
    SS_SCRIPT(103) = Ss_Script_00021808;
    SS_SCRIPT(80) = Ss_Script_000217C8;
    SS_SCRIPT(81) = Ss_Script_00021708;
    SS_SCRIPT(117) = Ss_Script_00021708;
    SS_SCRIPT(82) = Ss_Script_00021AC8;
    SS_SCRIPT(100) = Ss_Script_00021AC8;
    SS_SCRIPT(268) = Ss_Script_00021808;
    SS_SCRIPT(83) = Ss_Script_00021B08;
    SS_SCRIPT(25) = Ss_Script_00021B08;
    SS_SCRIPT(26) = Ss_Script_00021B08;
    SS_SCRIPT(84) = Ss_Script_00021B88;
    SS_SCRIPT(85) = Ss_Script_00021C08;
    SS_SCRIPT(160) = Ss_Script_00021BC8;
    SS_SCRIPT(210) = Ss_Script_00021C08;
    SS_SCRIPT(211) = Ss_Script_00021C08;
    SS_SCRIPT(212) = Ss_Script_00021C08;
    SS_SCRIPT(137) = Ss_Script_00021C08;
    SS_SCRIPT(141) = Ss_Script_00021C08;
    SS_SCRIPT(86) = Ss_Script_00021DC8;
    SS_SCRIPT(98) = Ss_Script_00021DC8;
    SS_SCRIPT(99) = Ss_Script_00021DC8;
    SS_SCRIPT(87) = Ss_Script_00021808;
    SS_SCRIPT(88) = Ss_Script_00021808;
    SS_SCRIPT(89) = Ss_Script_00021808;
    SS_SCRIPT(90) = Ss_Script_00021808;
    SS_SCRIPT(91) = Ss_Script_000218C8;
    SS_SCRIPT(133) = Ss_Script_000218C8;
    SS_SCRIPT(158) = Ss_Script_000218C8;
    SS_SCRIPT(92) = Ss_Script_00021C48;
    SS_SCRIPT(115) = Ss_Script_000218C8;
    SS_SCRIPT(162) = Ss_Script_000218C8;
    SS_SCRIPT(161) = Ss_Script_000218C8;
    SS_SCRIPT(96) = Ss_Script_00021D88;
    SS_SCRIPT(97) = Ss_Script_00021DC8;
    SS_SCRIPT(285) = Ss_Script_00021DC8;
    SS_SCRIPT(67) = Ss_Script_00021DC8;
    SS_SCRIPT(75) = Ss_Script_000217C8;
    SS_SCRIPT(130) = Ss_Script_000217C8;
    SS_SCRIPT(159) = Ss_Script_000218C8;
    SS_SCRIPT(173) = Ss_Script_00021888;
    SS_SCRIPT(118) = Ss_Script_000219C8;
    SS_SCRIPT(114) = Ss_Script_00021748;
    SS_SCRIPT(121) = Ss_Script_00021748;
    SS_SCRIPT(124) = Ss_Script_00021788;
    SS_SCRIPT(125) = Ss_Script_00021748;
    SS_SCRIPT(165) = Ss_Script_00021748;
    SS_SCRIPT(166) = Ss_Script_00021748;
    SS_SCRIPT(167) = Ss_Script_00021748;
    SS_SCRIPT(7) = Ss_Script_00021848;
    SS_SCRIPT(62) = Ss_Script_00021C08;
    SS_SCRIPT(135) = Ss_Script_00021B48;
    SS_SCRIPT(131) = Ss_Script_00021808;
    SS_SCRIPT(116) = Ss_Script_00021708;
    SS_SCRIPT(94) = Ss_Script_00021708;
    SS_SCRIPT(134) = Ss_Script_00021DC8;
    SS_SCRIPT(110) = Ss_Script_00021DC8;
    SS_SCRIPT(111) = Ss_Script_00021DC8;
    SS_SCRIPT(258) = Ss_Script_00021DC8;
    SS_SCRIPT(262) = Ss_Script_00021DC8;
    SS_SCRIPT(259) = Ss_Script_00021DC8;
    SS_SCRIPT(257) = Ss_Script_00021DC8;
    SS_SCRIPT(183) = Ss_Script_00038A76;
    SS_SCRIPT(151) = Ss_Script_00021DC8;
    SS_SCRIPT(63) = Ss_Script_00021B88;
    SS_SCRIPT(3) = Ss_Script_00021E08;
    SS_SCRIPT(93) = Ss_Script_00021808;
    SS_SCRIPT(225) = Ss_Script_00021D48;
    SS_SCRIPT(255) = Ss_Script_00021D08;
    SS_SCRIPT(225) = Ss_Script_00021D48;
    SS_SCRIPT(41) = Ss_Script_00038836;
    SS_SCRIPT(9) = Ss_Script_00038876;
    SS_SCRIPT(43) = Ss_Script_000388B6;
    SS_SCRIPT(45) = Ss_Script_000388F6;
    SS_SCRIPT(6) = Ss_Script_00038936;
    SS_SCRIPT(42) = Ss_Script_00038976;
    SS_SCRIPT(369) = Ss_Script_00038936;
    SS_SCRIPT(368) = Ss_Script_00038976;
    SS_SCRIPT(46) = Ss_Script_00038A36;
    SS_SCRIPT(178) = Ss_Script_00038AB6;
    SS_SCRIPT(188) = Ss_Script_000389F6;
    SS_SCRIPT(187) = Ss_Script_000389B6;
    SS_SCRIPT(74) = Ss_Script_00030447;
    SS_SCRIPT(4) = Ss_Script_000387F6;
    SS_SCRIPT(185) = Ss_Script_000387F6;
    SS_SCRIPT(60) = Ss_Script_00030407;
    SS_SCRIPT(24) = Ss_Script_00038776;
    SS_SCRIPT(189) = Ss_Script_000387B6;
    SS_SCRIPT(11) = Ss_Script_00030307;
    SS_SCRIPT(8) = Ss_Script_00038676;
    SS_SCRIPT(33) = Ss_Script_00030307;
    SS_SCRIPT(16) = Ss_Script_00038736;
    SS_SCRIPT(34) = Ss_Script_00030307;
    SS_SCRIPT(15) = Ss_Script_000386F6;
    SS_SCRIPT(176) = Ss_Script_00030307;
    SS_SCRIPT(177) = Ss_Script_000386B6;
    SS_SCRIPT(126) = Ss_Script_00030347;
    SS_SCRIPT(164) = Ss_Script_00030347;
    SS_SCRIPT(266) = Ss_Script_00030347;
    SS_SCRIPT(127) = Ss_Script_00030347;
    SS_SCRIPT(128) = Ss_Script_00030347;
    SS_SCRIPT(129) = Ss_Script_00030347;
    SS_SCRIPT(196) = Ss_Script_00030347;
    SS_SCRIPT(197) = Ss_Script_00030347;
    SS_SCRIPT(198) = Ss_Script_00030347;
    SS_SCRIPT(199) = Ss_Script_00030347;
    SS_SCRIPT(203) = Ss_Script_00030347;
    SS_SCRIPT(200) = Ss_Script_00030347;
    SS_SCRIPT(223) = Ss_Script_00030347;
    SS_SCRIPT(202) = Ss_Script_00030347;
    SS_SCRIPT(226) = Ss_Script_00030387;
    SS_SCRIPT(289) = Ss_Script_00030387;
    SS_SCRIPT(291) = Ss_Script_00030347;
    SS_SCRIPT(213) = Ss_Script_00030347;
    SS_SCRIPT(214) = Ss_Script_00030347;
    SS_SCRIPT(215) = Ss_Script_00030347;
    SS_SCRIPT(216) = Ss_Script_00030347;
    SS_SCRIPT(217) = Ss_Script_00030347;
    SS_SCRIPT(232) = Ss_Script_00030347;
    SS_SCRIPT(248) = Ss_Script_00030347;
    SS_SCRIPT(253) = Ss_Script_00030347;
    SS_SCRIPT(251) = Ss_Script_00030347;
    SS_SCRIPT(246) = Ss_Script_00030347;
    SS_SCRIPT(235) = Ss_Script_00030347;
    SS_SCRIPT(244) = Ss_Script_00030347;
    SS_SCRIPT(242) = Ss_Script_00030347;
    SS_SCRIPT(240) = Ss_Script_00030347;
    SS_SCRIPT(238) = Ss_Script_00030347;
    SS_SCRIPT(236) = Ss_Script_00030347;
    SS_SCRIPT(260) = Ss_Script_00030347;
    SS_SCRIPT(228) = Ss_Script_00030347;
    SS_SCRIPT(230) = Ss_Script_00030347;
    SS_SCRIPT(229) = Ss_Script_000380B6;
    SS_SCRIPT(231) = Ss_Script_00038076;
    SS_SCRIPT(233) = Ss_Script_00038036;
    SS_SCRIPT(245) = Ss_Script_00037FB6;
    SS_SCRIPT(239) = Ss_Script_00037E76;
    SS_SCRIPT(234) = Ss_Script_00037FF6;
    SS_SCRIPT(241) = Ss_Script_00037F76;
    SS_SCRIPT(243) = Ss_Script_00037F36;
    SS_SCRIPT(249) = Ss_Script_00037EF6;
    SS_SCRIPT(252) = Ss_Script_00037EB6;
    SS_SCRIPT(250) = Ss_Script_00037E36;
    SS_SCRIPT(247) = Ss_Script_00037DF6;
    SS_SCRIPT(237) = Ss_Script_00037D76;
    SS_SCRIPT(261) = Ss_Script_00037DB6;
    SS_SCRIPT(190) = Ss_Script_00038136;
    SS_SCRIPT(191) = Ss_Script_00038176;
    SS_SCRIPT(267) = Ss_Script_000381B6;
    SS_SCRIPT(192) = Ss_Script_00038236;
    SS_SCRIPT(193) = Ss_Script_000380F6;
    SS_SCRIPT(194) = Ss_Script_000381F6;
    SS_SCRIPT(204) = Ss_Script_000382B6;
    SS_SCRIPT(205) = Ss_Script_000382F6;
    SS_SCRIPT(206) = Ss_Script_00038336;
    SS_SCRIPT(207) = Ss_Script_00038376;
    SS_SCRIPT(209) = Ss_Script_000383B6;
    SS_SCRIPT(201) = Ss_Script_00038276;
    SS_SCRIPT(224) = Ss_Script_000383F6;
    SS_SCRIPT(208) = Ss_Script_00038436;
    SS_SCRIPT(227) = Ss_Script_00038476;
    SS_SCRIPT(290) = Ss_Script_000384B6;
    SS_SCRIPT(292) = Ss_Script_000384F6;
    SS_SCRIPT(218) = Ss_Script_00038536;
    SS_SCRIPT(219) = Ss_Script_00038576;
    SS_SCRIPT(220) = Ss_Script_000385B6;
    SS_SCRIPT(221) = Ss_Script_000385F6;
    SS_SCRIPT(222) = Ss_Script_00038636;
    SS_SCRIPT(168) = Ss_Script_000302C7;
    SS_SCRIPT(169) = Ss_Script_000302C7;
    SS_SCRIPT(170) = Ss_Script_000302C7;
    SS_SCRIPT(265) = Ss_Script_000302C7;
    SS_SCRIPT(171) = Ss_Script_000302C7;
    SS_SCRIPT(174) = Ss_Script_000302C7;
    SS_SCRIPT(175) = Ss_Script_000302C7;
    SS_SCRIPT(279) = Ss_Script_000302C7;
    SS_SCRIPT(271) = Ss_Script_00023DE4;
    SS_SCRIPT(272) = Ss_Script_00023D24;
    SS_SCRIPT(273) = Ss_Script_00023D64;
    SS_SCRIPT(274) = Ss_Script_00023DE4;
    SS_SCRIPT(275) = Ss_Script_00023DA4;
    SS_SCRIPT(276) = Ss_Script_00023DE4;
    SS_SCRIPT(277) = Ss_Script_00023DE4;
    SS_SCRIPT(284) = Ss_Script_000216C8;
    SS_SCRIPT(312) = Ss_Script_000303C7;
    SS_SCRIPT(314) = Ss_Script_000303C7;
    SS_SCRIPT(315) = Ss_Script_000303C7;
    SS_SCRIPT(316) = Ss_Script_000303C7;
    SS_SCRIPT(317) = Ss_Script_000303C7;
    SS_SCRIPT(318) = Ss_Script_000303C7;
    SS_SCRIPT(319) = Ss_Script_000303C7;
    SS_SCRIPT(320) = Ss_Script_000303C7;
    SS_SCRIPT(321) = Ss_Script_000303C7;
    SS_SCRIPT(322) = Ss_Script_000303C7;
    SS_SCRIPT(323) = Ss_Script_000303C7;
    SS_SCRIPT(324) = Ss_Script_000303C7;
    SS_SCRIPT(325) = Ss_Script_000303C7;
    SS_SCRIPT(326) = Ss_Script_000303C7;
    SS_SCRIPT(327) = Ss_Script_000303C7;
    SS_SCRIPT(328) = Ss_Script_000303C7;
    SS_SCRIPT(329) = Ss_Script_000303C7;
    SS_SCRIPT(330) = Ss_Script_000303C7;
    SS_SCRIPT(331) = Ss_Script_000303C7;
    SS_SCRIPT(332) = Ss_Script_000303C7;
    SS_SCRIPT(333) = Ss_Script_000303C7;
    SS_SCRIPT(334) = Ss_Script_000303C7;
    SS_SCRIPT(335) = Ss_Script_000303C7;
    SS_SCRIPT(336) = Ss_Script_000303C7;
    SS_SCRIPT(337) = Ss_Script_000303C7;
    SS_SCRIPT(338) = Ss_Script_000303C7;
    SS_SCRIPT(339) = Ss_Script_000303C7;
    SS_SCRIPT(340) = Ss_Script_000303C7;
    SS_SCRIPT(341) = Ss_Script_000303C7;
    SS_SCRIPT(342) = Ss_Script_000303C7;
    SS_SCRIPT(343) = Ss_Script_000303C7;
    SS_SCRIPT(344) = Ss_Script_000303C7;
    SS_SCRIPT(345) = Ss_Script_000303C7;
    SS_SCRIPT(346) = Ss_Script_000303C7;
    SS_SCRIPT(347) = Ss_Script_000303C7;
    SS_SCRIPT(348) = Ss_Script_000303C7;
    SS_SCRIPT(349) = Ss_Script_000303C7;
    SS_SCRIPT(350) = Ss_Script_000303C7;
    SS_SCRIPT(351) = Ss_Script_000303C7;
    SS_SCRIPT(352) = Ss_Script_000303C7;
    SS_SCRIPT(353) = Ss_Script_000303C7;
    SS_SCRIPT(354) = Ss_Script_000303C7;
    SS_SCRIPT(355) = Ss_Script_000303C7;
    SS_SCRIPT(356) = Ss_Script_000303C7;
    SS_SCRIPT(357) = Ss_Script_000303C7;
    SS_SCRIPT(358) = Ss_Script_000303C7;
    SS_SCRIPT(359) = Ss_Script_000303C7;
    SS_SCRIPT(360) = Ss_Script_000303C7;
    SS_SCRIPT(361) = Ss_Script_000303C7;
    SS_SCRIPT(362) = Ss_Script_000303C7;
    SS_SCRIPT(363) = Ss_Script_000303C7;
    SS_SCRIPT(364) = Ss_Script_000303C7;
    SS_SCRIPT(365) = Ss_Script_000303C7;
    SS_SCRIPT(366) = Ss_Script_000303C7;
    SS_SCRIPT(367) = Ss_Script_000303C7;
    SS_SCRIPT(422) = Ss_Script_000303C7;
    SS_SCRIPT(12) = Ss_Script_00021B48;
    SS_PATH_ROUTINE(0, Ss_PathRoutine_0002D3F5);
    SS_PATH_ROUTINE(1, Ss_PathRoutine_0002D984);
    SS_PATH_ROUTINE(2, Ss_PathRoutine_0002D9AB);
    SS_PATH_ROUTINE(3, Ss_PathRoutine_0002D9D2);
    SS_PATH_ROUTINE(4, Ss_PathRoutine_0002D430);
    SS_PATH_ROUTINE(5, Ss_PathRoutine_0002D45E);
    SS_PATH_ROUTINE(6, Ss_PathRoutine_0002DABC);
    SS_PATH_ROUTINE(7, Ss_PathRoutine_0002DA47);
    SS_PATH_ROUTINE(8, Ss_PathRoutine_0002D9F9);
    SS_PATH_ROUTINE(9, Ss_PathRoutine_0002DA20);
    SS_PATH_ROUTINE(10, Ss_PathRoutine_0002DB33);
    SS_PATH_ROUTINE(11, Ss_PathRoutine_00023ECD);
    SS_PATH_ROUTINE(12, Ss_PathRoutine_0002DBFE);
    SS_PATH_ROUTINE(13, Ss_PathRoutine_0002DC3B);
    SS_PATH_ROUTINE(14, Ss_PathRoutine_0002DA6E);
    SS_PATH_ROUTINE(15, Ss_PathRoutine_0002DA95);
    SS_PATH_ROUTINE(16, Ss_PathRoutine_0002DC69);
    SS_PATH_ROUTINE(17, Ss_PathRoutine_0002DDAD);
    SS_PATH_ROUTINE(18, Ss_PathRoutine_0002DEB2);
}

// ==== the level lists ================================================================================
// Appends a load point (level) to a level list ("LoadPointList", cleared) and
// gives it its list / index bits; its callback (usually the empty hook) runs
// with them. The last two arguments are not used.
static inline LsLevelEntry* Ss_NewEntry(LsLevelList* list) {
    list->entries = (LsLevelEntry*)g_ssPfnRealloc_002EFB08(list->entries, list->count * 0x34 + 0x34, "LoadPointList",
                                                           list->count * 0x34);
    LsLevelEntry* entry = list->entries + list->count;
    memset(entry, 0, 0x34);
    list->count++;
    return entry;
}
static inline void Ss_EntryBits(LsGame* game, LsLevelList* list, LsLevelEntry* entry) {
    u16 bits = (u16)(((u16)(game->numLevelLists - 1) << 10) | (entry->m_2C & 0x3FF));
    entry->m_2C = bits;
    entry->m_2C = (u16)((bits & 0xFC03) | (((u8)list->count - 1) & 0x3F) << 4);
}
// PON_FIXTURE lp: poke=0x40100100:{0|1|3} poke=0x40100108:{0|0x40200000} poke=0x002EFB08:0x00046AC8
// PON_FIXTURE lp: stub=0x00046AC8:{0x40300000|0x40400000} poke=0x40000280:{1|2|0x14}
// PON_FIXTURE lp: deref=0x00023ECD:0:0x34
// PON_TEST: args=ptr,ptr,str:core|,str:,{0|1|0x101},{0x28|-1},str:levels\a.3d2,str:Test,str:TESTWAD,{0|0x00023ECD},int,int
// PON_TEST: ret=void use=lp
PON_FUNC(0x00028B1A) void Ss_AddLoadPoint(LsGame* game, LsLevelList* list, const char* packs, const char* str20, u8 m_18,
                                         s32 resource, const char* file, const char* name, const char* wad,
                                         LsLevelEntryFn fn, s32, s32) {
    LsLevelEntry* entry = Ss_NewEntry(list);
    entry->file = file;
    entry->wad = wad;
    entry->resource = resource;
    entry->packs = packs;
    entry->m_20 = str20;
    entry->m_18 = m_18;
    entry->resource2 = 0;
    entry->m_00 = 0;
    entry->m_24 = 0;
    entry->fn = fn;
    Ss_EntryBits(game, list, entry);
    if (fn != NULL)
        fn(entry, 0, entry->m_2C >> 10, (entry->m_2C >> 4) & 0x3F);
    entry->name = name;
}

// The same for a flying level (+0x00 = 4).
// PON_TEST: args=ptr,ptr,str:core|,str:,{0|1|0x101},{0x28|-1},str:levels\a.3d2,str:Test,str:TESTWAD,{0|0x00023ECD},int,int
// PON_TEST: ret=void use=lp
PON_FUNC(0x00028BE7) void Ss_AddFlyingLoadPoint(LsGame* game, LsLevelList* list, const char* packs, const char* str20,
                                               u8 m_18, s32 resource, const char* file, const char* name,
                                               const char* wad, LsLevelEntryFn fn, s32, s32) {
    LsLevelEntry* entry = Ss_NewEntry(list);
    entry->resource2 = 0;
    entry->m_24 = 0;
    entry->file = file;
    entry->wad = wad;
    entry->resource = resource;
    entry->packs = packs;
    entry->m_20 = str20;
    entry->m_18 = m_18;
    entry->m_00 = 4;
    entry->fn = fn;
    Ss_EntryBits(game, list, entry);
    if (fn != NULL)
        fn(entry, 0, entry->m_2C >> 10, (entry->m_2C >> 4) & 0x3F);
    entry->name = name;
}

// The empty hook as a load point callback, and the AI tutorial's "save game
// variables" callback (AITutorialScript.cpp).
void Ss_Hook_00023ECD(LsLevelEntry* entry, s32 a2, s32 list, s32 index);
PON_REF(0x00023ECD, &Ss_Hook_00023ECD);
void Ss_LevelFn_000110F0(LsLevelEntry* entry, s32 a2, s32 list, s32 index);
PON_REF(0x000110F0, &Ss_LevelFn_000110F0);

// The original's "" (MSVC merged it into the end of the previous literal; the
// harness compares empty strings by address).
extern const char g_ssEmpty_0027F6FF[];
PON_REF(0x0027F6FF, &g_ssEmpty_0027F6FF);

// Builds the level lists (GamePointers +0x18C / +0x180): test levels, the AI
// test and tutorial levels, the beats; the order gives every level its list
// and index (GamePointers +0x120 / +0x124).
// PON_TEST: args=ptr ret=void poke=0x4000028C:{0|0x40900000} poke=0x002EFB08:0x00046AC8
// PON_TEST: stub=0x00046AC8:{0x40A00000|0x40B00000|0x40C00000} stub=0x00028B1A:0 stub=0x00028BE7:0
PON_FUNC(0x00028CB8) void Ss_BuildLevelLists(LsGame* game) {
    LsLevelList* list;
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 12, "LevelList", 0);
    list = &game->levels[0];
    memset(list, 0, 12);
    game->numLevelLists = 1;
    list->name = "Matrix3 Test Levels";
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 40, "levels\\ScottB_Test.3d2", "Scott B Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DarranTest.3d2", "Darran Character Test", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 72, "levels\\Fight_Arena.3d2", "Fight Arena", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Previz.3d2", "Gabe's Gangbang", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Trainstation.3d2", "M3 Test Trainstation", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\M3_TEST_CHURCH.3d2", "M3 Test Church", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Beat4_Library_TestLev_Final.3d2", "Test Library", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\M3_TEST_SURFACEWORLD.3d2", "M3 Test SurfaceWorld", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\M3_TEST_EKA.3d2", "M3 Test Eka", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Beat4_Library_David_Test.3d2", "Davids Test Library", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\gunrange.3d2", "Gun Range", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Christian_noAI.3d2", "Christian Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Standard.3d2", "David Test 2", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Camera_Targeting_Demo.3d2", "Camera & Targeting Demo", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting", g_ssEmpty_0027F6FF, 0, 14, "levels\\AI_Warehouse.3d2", "AI Warehouse", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_riot,stance_kungfu,b5_lobby", "Gun_Pistol,Gun_Shotgun,Gun_M16,Gun_AgentPistol,Gun_MP5_SMG", 0, 14, "levels\\SAXS_Lobby.3d2", "Lobby", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Church_Tower.3d2", "Church Tower", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\CPT_Meet.3d2", "Naves Test", "CPT_Meet", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\CameraTestEnvironment.3d2", "Camera Test Environment", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Skala_AI_Testing_Grounds_01.3d2", "AI Testing Grounds", "Skala_AI_Testing_Grounds_01", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Skala_AI_Testing_Grounds_02.3d2", "Gameplay Test Scenario", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\m3_test_charlie.3d2", "Charlie Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\material_test.3d2", "Rob's Material Test", "TEST_Material", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\ParticleTest.3d2", "Rob's Particle Test", "TEST_Particle", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Chaz_Testlevel.3d2", "Chaz Test", "TEST_Chaztestlevel", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Franco_Test_Level_01.3d2", "Franco Test Lobby", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\charlie_working.3d2", "SS Charlie Working", "B6_Subway_Showdown", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\GabeAnimTest.3d2", "GabeAnimTest", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\ScottEdwardTest.3d2", "ScottEdwardTest", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\RimTestArea.3d2", "RimTestArea", "B8_Dilapidated_Warehouse", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Config1.3d2", "Designer RIM Test 1 - JAY", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DesignerRIMTest2.3d2", "Designer RIM Test 2 - BERRYHILL", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DesignerRIMTest3.3d2", "Designer RIM Test 3 - FROGAN", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DesignerRIMTest4.3d2", "Designer RIM Test 4 - BJ", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DesignerRIMTest5.3d2", "Designer RIM Test 5 - BEAUMONT", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DesignerRIMTest6.3d2", "Designer RIM Test 6 - KLEE", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DesignerRIMTest7.3d2", "Designer RIM Test 7 - DP", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\HoltyRIMTest.3d2", "Holty RIM Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\SorenInterpolationTest.3d2", "SorenInterpolationTest", "B12_5_Bane", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\B11_Ken_Test.3d2", "B11 Ken Test", "B11_Great_Hall", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DEMO_HotelHallway.3d2", "DEMO Hotel Hallway", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, g_ssEmpty_0027F6FF, g_ssEmpty_0027F6FF, 0, 0, "levels\\Overlay.3d2", "Overlay", "Main_Menu", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\DEMO_Rooftop.3d2", "DEMO Rooftop", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 72, "levels\\DEMO_NormalMaps.3d2", "DEMO NormalMaps", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Gatling_Pinball.3d2", "Gatling Gallery PinBall", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_agent,stance_riot,b5_ascent_rooftop", g_ssEmpty_0027F6FF, 0, 14, "levels\\SoundTest.3d2", "Sound Test", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Overlay_Test.3d2", "Overlay Testing", "Main_Menu", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 40, "levels\\JumpTest.3d2", "Jump Test", "JumpTest", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Ross_01.3d2", "Ross Test 01", "Ross_01", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_agent,1hsword,staff,b13_building_interior", g_ssEmpty_0027F6FF, 0, 40, "levels\\MarkTest.3d2", "Mark Test", "B13_Building_Interior", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,1hsword,2hsword,staff,stance_kungfu,stance_morpheus,stance_trinityandrebel,B3_Dojo", g_ssEmpty_0027F6FF, 0, 73, "levels\\dojo_jump_room_test_01.3d2", "Dojo Jump Test", "B3_Dojo", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_agent,b13_street", g_ssEmpty_0027F6FF, 0, 14, "levels\\JoeTest.3d2", "Joe test", "B13_Street", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\rafael_test.3d2", "Rafael's Material Test", "TEST_Material", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 24, "LevelList", 12);
    list = &game->levels[1];
    memset(list, 0, 12);
    game->numLevelLists = 2;
    list->name = "AI Testing Grounds";
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\HideNodeTest.3d2", "Hide Node Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\LadderClimbTest.3d2", "Ladder Climb Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\H2HTest.3d2", "Hand to Hand Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\MeshDestructionTest.3d2", "Mesh Destruction Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\WallRunTest.3d2", "Wall Run Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\CeilingRunTest.3d2", "Ceiling Run Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\LongJumpTest.3d2", "Long Jump Test", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_riot,stance_kungfu,b5_lobby", g_ssEmpty_0027F6FF, 0, 14, "levels\\AIBallet.3d2", "AI Ballet", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\HideNodeTest2.3d2", "Hide Node Test for Saxs", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_riot,stance_kungfu,b5_lobby", g_ssEmpty_0027F6FF, 0, 14, "levels\\AITestScenario2.3d2", "AI Test Scenario 2", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\MaterialTest2.3d2", "Material Test 2", "MaterialTest2", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting", g_ssEmpty_0027F6FF, 0, 14, "levels\\torg.3d2", "torg", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 36, "LevelList", 24);
    list = &game->levels[2];
    memset(list, 0, 12);
    game->numLevelLists = 3;
    list->name = "AI Tutorial Levels";
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\AITutorial1.3d2", "AITutorial Part 1", "AI_Tutorial01", (LsLevelEntryFn)Ss_LevelFn_000110F0, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\LobbyFightDemo.3d2", "Lobby Fight Demo", "AI_LobbyFight", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Dojo_demo.3d2", "Dojo Demo", "AI_DoJo", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\SS_trainstation.3d2", "Subway Showdown Demo", "AI_SubwayShowdown", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\TeaConfig.3d2", "Tea House", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\ChateauGreatHall.3d2", "Chateau Great Hall", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\CubicleOffice.3d2", "Cubicle Office", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\OraclePark.3d2", "OraclePark", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 48, "LevelList", 36);
    list = &game->levels[3];
    memset(list, 0, 12);
    game->numLevelLists = 4;
    list->name = "Beat 1 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_doberman,stance_agent,ONCEILING,stance_riot,stance_kungfu,b1_lobby_dream", g_ssEmpty_0027F6FF, 1, 14, "levels\\B1_Lobby_Dream.3d2", "Lobby Dream", "B1_Lobby_Dream", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 60, "LevelList", 48);
    list = &game->levels[4];
    memset(list, 0, 12);
    game->numLevelLists = 5;
    list->name = "Beat 2 Levels";
    Ss_AddLoadPoint(game, list, "core,stance_agent,stance_mra,b2_Rat_Maze", g_ssEmpty_0027F6FF, 1, 269, "levels\\B2_Rat_Maze.3d2", "Rat Maze", "B2_Rat_Maze", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,ladder,shooting,stance_mra,stance_agent,flocking,b2_scaffolding", g_ssEmpty_0027F6FF, 1, 269, "levels\\B2_Scaffolding.3d2", "Scaffolding", "B2_Scaffolding", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_mra,stance_agent,B2_Chased_Streets", g_ssEmpty_0027F6FF, 0, 269, "levels\\B2_Chased_Streets.3d2", "Chased Streets", "B2_Chased_Streets", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 72, "LevelList", 60);
    list = &game->levels[5];
    memset(list, 0, 12);
    game->numLevelLists = 6;
    list->name = "Beat 3 Levels";
    Ss_AddLoadPoint(game, list, "core,ladder,1hsword,stance_kungfu,stance_brucelee,flocking,B3_KungFu_Compound", "H2H_Hits", 1, 69, "levels\\B3_KungFu_Compound.3d2", "Kung Fu Compound", "B3_KungFu_Compound", Ss_Hook_00023ECD, 0, 657088);
    Ss_AddLoadPoint(game, list, "core,SLIDING,2hsword,1hsword,stance_trinityandrebel,stance_ninjagirl,stance_blindswordsman,b3_bamboo_forest", g_ssEmpty_0027F6FF, 0, 254, "levels\\B3_Bamboo_Forest.3d2", "Bamboo Forest", "B3_Bamboo_Forest", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,2hsword,stance_kungfu,b3_japanese_winter", g_ssEmpty_0027F6FF, 1, 132, "levels\\B3_Japanese_winter.3d2", "Japanese Winter", "B3_Japanese_winter", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_axegang,stance_doberman,stance_kungfu,1hsword,2hsword,staff,B3_Axe_Army", g_ssEmpty_0027F6FF, 1, 72, "levels\\B3_Axe_Army.3d2", "Axe Army", "B3_Axe_Army", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_kungfu,shooting,B3_Gunrunners", "Gun_Pistol,Gun_MP5_SMG", 1, 163, "levels\\B3_Gunrunners.3d2", "Gunrunners", "B3_Gunrunners", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,1hsword,2hsword,staff,stance_kungfu,stance_morpheus,B3_Dojo", g_ssEmpty_0027F6FF, 1, 73, "levels\\B3_Dojo.3d2", "Dojo", "B3_Dojo", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\B3_Skyline.3d2", "Skyline", "B3_Skyline", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 84, "LevelList", 72);
    list = &game->levels[6];
    memset(list, 0, 12);
    game->numLevelLists = 7;
    list->name = "Beat 4 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_riot,stance_morpheus,b4_lafayette_hotel", g_ssEmpty_0027F6FF, 1, 38, "levels\\B4_Lafayette_Hotel.3d2", "Lafayette Hotel", "B4_Lafayette_Hotel", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,onceiling,shooting,B4_Lafayette_Basement", g_ssEmpty_0027F6FF, 0, 14, "levels\\B4_Lafayette_Basement.3d2", "Lafayette Basement", "B4_Lafayette_Basement", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,ladder,shooting,STANCE_AGENT,stance_trinityandrebel,stance_riot,b4_sewer_underground", g_ssEmpty_0027F6FF, 0, 38, "levels\\B4_Sewer_Underground.3d2", "Sewer Underground", "B4_Sewer_Underground", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 96, "LevelList", 84);
    list = &game->levels[7];
    memset(list, 0, 12);
    game->numLevelLists = 8;
    list->name = "Beat 5 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,b5_lobby", "Gun_Pistol,Gun_Shotgun,Gun_M16,Gun_AgentPistol,Gun_MP5_SMG", 1, 14, "levels\\B5_Lobby.3d2", "Lobby", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_agent,stance_riot,b5_ascent_rooftop", g_ssEmpty_0027F6FF, 1, 14, "levels\\B5_Ascent_Rooftop.3d2", "Ascent Rooftop", "B5_Ascent_Rooftop", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,helicopter,stance_agent,b5_helicopter", g_ssEmpty_0027F6FF, 1, 178, "levels\\B5_Helicopter.3d2", "Helicopter", "B5_Helicopter", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 108, "LevelList", 96);
    list = &game->levels[8];
    memset(list, 0, 12);
    game->numLevelLists = 9;
    list->name = "Beat 6 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,ladder,sliding,stance_agent,b6_subway_showdown", g_ssEmpty_0027F6FF, 0, 120, "levels\\B6_Subway_Showdown.3d2", "Subway Showdown", "B6_Subway_Showdown", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_agent,ladder,shooting,flocking,b6_train_station", g_ssEmpty_0027F6FF, 1, 120, "levels\\B6_Train_Station.3d2", "Train Station", "B6_Train_Station", Ss_Hook_00023ECD, 0, 147430);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 120, "levels\\B6_Underground_Construction.3d2", "Underground Construction", "B6_Underground_Construction", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_agent,shooting,flocking,b6_urban_sprawl", g_ssEmpty_0027F6FF, 0, 120, "levels\\B6_Urban_Sprawl.3d2", "Urban Sprawl", "B6_Urban_Sprawl", Ss_Hook_00023ECD, 0, 626176);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 120, "levels\\B6_Urban_Sprawl_02.3d2", "TEMPORARY - 2nd Half of Urban Sprawl", "B6_Urban_Sprawl", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\B6_Subway_Underground.3d2", "Subway Underground", "B6_Subway_Underground", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 120, "LevelList", 108);
    list = &game->levels[9];
    memset(list, 0, 12);
    game->numLevelLists = 10;
    list->name = "Beat 6.5 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,staff,stance_agent,b6_5_hotel_hallway", g_ssEmpty_0027F6FF, 0, 120, "levels\\B6_5_Hotel_Hallway.3d2", "Hotel Hallway", "B6_5_Hotel_Hallway", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 132, "LevelList", 120);
    list = &game->levels[10];
    memset(list, 0, 12);
    game->numLevelLists = 11;
    list->name = "Beat 7 Levels";
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 40, "levels\\B7_Parking_Garage.3d2", "Parking Garage", "B7_Parking_Garage", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,B7_Hallway_Warehouse_loft", g_ssEmpty_0027F6FF, 1, 40, "levels\\B7_Hallway_Warehouse_Loft.3d2", "Hallway Warehouse Loft", "B7_Hallway_Warehouse_Loft", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,stance_trinityandrebel,stance_morpheus,B7_Chinatown", g_ssEmpty_0027F6FF, 1, 40, "levels\\B7_Chinatown.3d2", "Chinatown", "B7_Chinatown", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,ladder,stance_agent,stance_riot,b7_library_meuseum", g_ssEmpty_0027F6FF, 1, 40, "levels\\B7_Library_Meuseum.3d2", "Library Museum", "B7_Library_Museum", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,onceiling,shooting,stance_agent,B7_Cortechs_Redux", g_ssEmpty_0027F6FF, 0, 40, "levels\\B7_Cortechs_Redux.3d2", "Cortechs Redux", "B7_Cortechs_Redux", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_agent,stance_morpheus,stance_riot,b7_church_tower", g_ssEmpty_0027F6FF, 1, 40, "levels\\B7_Church_Tower.3d2", "Church Tower", "B7_Church_Tower", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 40, "levels\\B7_City_Streets.3d2", "City Streets", "B7_City_Streets", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 40, "levels\\B7_School.3d2", "School", "B7_School", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_doberman,B7_Club_Hel", g_ssEmpty_0027F6FF, 1, 40, "levels\\B7_Club_Hel.3d2", "Club Hel", "B7_Club_Hel", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "flying,b7_red_pill_interface", g_ssEmpty_0027F6FF, 1, 40, "levels\\B7_Red_Pill_Interface.3d2", "Red Pill Interface", "B7_Red_Pill_Interface", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 144, "LevelList", 132);
    list = &game->levels[11];
    memset(list, 0, 12);
    game->numLevelLists = 12;
    list->name = "Beat 8 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,stance_riot,b8_captains_meeting", g_ssEmpty_0027F6FF, 1, 40, "levels\\B8_Captains_Meeting.3d2", "Captains Meeting", "B8_Captains_Meeting", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,SLIDING,FLOCKING,stance_trinityandrebel,stance_morpheus,B8_AI_Tutorial", g_ssEmpty_0027F6FF, 1, 40, "levels\\B8_AI_Tutorial.3d2", "AI Tutorial", "B8_AI_Tutorial", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,b8_sewer_junction", g_ssEmpty_0027F6FF, 1, 40, "levels\\B8_Sewer_Junction.3d2", "Sewer Junction", "B8_Sewer_Junction", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,stance_riot,b8_dilapidated_warehouse", g_ssEmpty_0027F6FF, 1, 40, "levels\\B8_Dilapidated_Warehouse.3d2", "Dilapidated Warehouse", "B8_Dilapidated_Warehouse", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,B8_Restaurant_Bar", g_ssEmpty_0027F6FF, 1, 40, "levels\\B8_Restaurant_Bar.3d2", "Restaurant Bar", "B8_Restaurant_Bar", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,sliding,shooting,stance_trinityandrebel,stance_riot,b8_sewer_sluice", g_ssEmpty_0027F6FF, 0, 40, "levels\\B8_Sewer_Sluice.3d2", "Sewer Sluice", "B8_Sewer_Sluice", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 40, "levels\\B8_Underground_Garage.3d2", "Underground Garage", "B8_Underground_Garage", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "flying,b8_captains_interface", g_ssEmpty_0027F6FF, 1, 40, "levels\\B8_Captains_Interface.3d2", "Captains Rescue Interface", "B8_Captains_Interface", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 156, "LevelList", 144);
    list = &game->levels[12];
    memset(list, 0, 12);
    game->numLevelLists = 13;
    list->name = "Beat 9 Levels";
    Ss_AddLoadPoint(game, list, "core,stance_seraph,B9_Teahouse", g_ssEmpty_0027F6FF, 1, 40, "levels\\B9_Teahouse.3d2", "Teahouse", "B9_Teahouse", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_seraph,B9_Teahouse_part2", g_ssEmpty_0027F6FF, 1, 40, "levels\\B9_Teahouse_Part2.3d2", "Teahouse Part 2", "B9_Teahouse_part2", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_seraph,polefight,flocking,B9_Chinese_Market", g_ssEmpty_0027F6FF, 1, 40, "levels\\B9_Chinese_Market.3d2", "Chinese Market", "B9_Chinese_Market", Ss_Hook_00023ECD, 0, 913824);
    Ss_AddLoadPoint(game, list, "core,stance_seraph,staff,B9_Movie_Theatre", g_ssEmpty_0027F6FF, 1, 40, "levels\\B9_Movie_Theatre.3d2", "Movie Theater", "B9_Movie_Theatre", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 168, "LevelList", 156);
    list = &game->levels[13];
    memset(list, 0, 12);
    game->numLevelLists = 14;
    list->name = "Beat 10 Levels";
    Ss_AddLoadPoint(game, list, "core,stance_agent,shooting,staff,flocking,b10_big_brawl", g_ssEmpty_0027F6FF, 0, 40, "levels\\B10_Big_Brawl.3d2", "Big Brawl", "B10_Big_Brawl", Ss_Hook_00023ECD, 0, 641252);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 180, "LevelList", 168);
    list = &game->levels[14];
    memset(list, 0, 12);
    game->numLevelLists = 15;
    list->name = "Beat 11 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_doberman,1hsword,2hsword,b11_great_hall", g_ssEmpty_0027F6FF, 0, 40, "levels\\B11_Great_Hall.3d2", "Great Hall", "B11_Great_Hall", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_doberman,stance_witch,staff,b11_endless_chambers_a", g_ssEmpty_0027F6FF, 0, 40, "levels\\B11_Endless_Chambers_A.3d2", "Endless Chambers A", "B11_Endless_Chambers_A", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,FLOCKING,shooting,stance_doberman,stance_witch,onceiling,b11_endless_chambers_b", g_ssEmpty_0027F6FF, 1, 40, "levels\\B11_Endless_Chambers_B.3d2", "Endless Chambers B", "B11_Endless_Chambers_B", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,stance_witch,stance_doberman,2hsword,staff,b11_endless_chambers_c", g_ssEmpty_0027F6FF, 1, 40, "levels\\B11_Endless_Chambers_C.3d2", "Endless Chambers C", "B11_Endless_Chambers_C", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 192, "LevelList", 180);
    list = &game->levels[15];
    memset(list, 0, 12);
    game->numLevelLists = 16;
    list->name = "Beat 12 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,stance_morpheus,B12_Television_Superstore", g_ssEmpty_0027F6FF, 1, 40, "levels\\B12_Television_Superstore.3d2", "Television Superstore", "B12_Television_Superstore", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,stance_morpheus,2hsword,b12_old_church", g_ssEmpty_0027F6FF, 1, 40, "levels\\B12_Old_Church.3d2", "Old Church", "B12_Old_Church", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,shooting,stance_agent,stance_morpheus,staff,flocking,B12_Senate_Floor", g_ssEmpty_0027F6FF, 1, 40, "levels\\B12_Senate_Floor.3d2", "Senate Floor", "B12_Senate_Floor", Ss_Hook_00023ECD, 0, 1007236);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 204, "LevelList", 192);
    list = &game->levels[16];
    memset(list, 0, 12);
    game->numLevelLists = 17;
    list->name = "Beat 12.5 Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_neorw,STANCE_AGENT,stance_trinityandrebel,ladder,b12_5_bane", g_ssEmpty_0027F6FF, 1, 39, "levels\\B12_5_Bane.3d2", "Bane", "B12_5_Bane", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 216, "LevelList", 204);
    list = &game->levels[17];
    memset(list, 0, 12);
    game->numLevelLists = 18;
    list->name = "Beat 13 Levels";
    Ss_AddLoadPoint(game, list, "core,stance_agent,flocking,b13_crater", g_ssEmpty_0027F6FF, 1, 298, "levels\\B13_Crater.3d2", "Crater", "B13_Crater", Ss_Hook_00023ECD, 0, 13792);
    Ss_AddLoadPoint(game, list, "core,stance_agent,FLOCKING,b13_street", g_ssEmpty_0027F6FF, 1, 122, "levels\\B13_Street.3d2", "Street", "B13_Street", Ss_Hook_00023ECD, 0, 13792);
    Ss_AddFlyingLoadPoint(game, list, "flying,b13_canyon,flocking", g_ssEmpty_0027F6FF, 0, 122, "levels\\B13_Canyon.3d2", "Canyon", "B13_Canyon", Ss_Hook_00023ECD, 0, 13792);
    Ss_AddLoadPoint(game, list, "core,stance_agent,ONCEILING,staff,b13_building_interior,flocking", g_ssEmpty_0027F6FF, 0, 122, "levels\\B13_Building_Interior.3d2", "Building Interior", "B13_Building_Interior", Ss_Hook_00023ECD, 0, 13792);
    Ss_AddFlyingLoadPoint(game, list, "core,flying,stance_agent,flocking,b13_sky", g_ssEmpty_0027F6FF, 0, 122, "levels\\B13_Sky.3d2", "Sky", "B13_Sky", Ss_Hook_00023ECD, 0, 39328);
    Ss_AddFlyingLoadPoint(game, list, "flying,megasmith,b13_mega_smith,flocking", g_ssEmpty_0027F6FF, 0, 298, "levels\\B13_Mega_Smith.3d2", "B13_Mega_Smith", "B13_Mega_Smith", Ss_Hook_00023ECD, 0, 340000);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 228, "LevelList", 216);
    list = &game->levels[18];
    memset(list, 0, 12);
    game->numLevelLists = 19;
    list->name = "Minigame Levels";
    Ss_AddLoadPoint(game, list, "all", g_ssEmpty_0027F6FF, 0, 14, "levels\\Mini_Smash_TV.3d2", "Smash TV", "Mini_Smash_TV", Ss_Hook_00023ECD, 0, 0);
    game->levels = (LsLevelList*)g_ssPfnRealloc_002EFB08(game->levels, 240, "LevelList", 228);
    list = &game->levels[19];
    memset(list, 0, 12);
    game->numLevelLists = 20;
    list->name = "Overlay Levels";
    Ss_AddLoadPoint(game, list, "core,shooting,stance_trinityandrebel,b5_lobby", g_ssEmpty_0027F6FF, 0, 14, "levels\\B5_Lobby.3d2", "Lobby", "B5_Lobby", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "RPG_Interface", g_ssEmpty_0027F6FF, 0, 425, "levels\\RPG_Interface.3d2", "RPG Interface", "RPG_Interface", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "startscreen", g_ssEmpty_0027F6FF, 0, 425, "levels\\StartScreen.3d2", "Start Screen", "Main_Menu", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core,FLOCKING", g_ssEmpty_0027F6FF, 0, 14, "levels\\Credits.3d2", "Credits", "Credits", Ss_Hook_00023ECD, 0, 270000);
    Ss_AddLoadPoint(game, list, "core", g_ssEmpty_0027F6FF, 0, 14, "levels\\Char_Graveyard.3d2", "Character Graveyard", "TESTWAD", Ss_Hook_00023ECD, 0, 0);
    Ss_AddLoadPoint(game, list, "core", g_ssEmpty_0027F6FF, 0, 14, "levels\\Shiny_Logo.3d2", "Shiny Logo", "Shiny_Logo", Ss_Hook_00023ECD, 0, 509120);
    Ss_AddLoadPoint(game, list, "core", g_ssEmpty_0027F6FF, 0, 14, "levels\\GettingDown.3d2", "Getting Down", "GettingDown", Ss_Hook_00023ECD, 0, 0);
}

// ==== actor helpers ==================================================================================
// Hints for the player: 0x10 and (2, 0xB or 4) set GamePointers +0x1D8 bit 4 /
// bit 5 once; every hint is kept in +0x1D4 (hypothesis: the last hint shown).
// PON_TEST: conv=thiscall args={0x10|2|0xB|4|5|0x20} ret=void poke=0x002EEC54:0x40000000
// PON_TEST: poke=0x40000144:{0x4F000100|0x4F000100|0} poke=0x400001D8:{0|0x10|0x20|0x30}
PON_FUNC(0x0002A7DA) void __thiscall Ss_Actor_Hint_0002A7DA(LsActor* actor, s32 hint) {
    LsGame* g = g_lsGame_002EEC54;
    if (actor != g->player)
        return;
    if (hint == 0x10) {
        if (!((u8)g->m_1D8 & (u8)hint)) {
            g->m_1D8 |= hint;
            g = g_lsGame_002EEC54;
        }
    } else if (hint == 2 || hint == 0xB || hint == 4) {
        if (!(g->m_1D8 & 0x20)) {
            g->m_1D8 |= 0x20;
            g = g_lsGame_002EEC54;
        }
    }
    g->m_1D4 = hint;
}

// With the player object's flag 0x1B: the actor's focus (+0x3D0, hypothesis)
// runs while AI +0x5D4 bit 8 or actor +0xA2 bit 3 asks for it (true while
// above 0), else it recovers (0x000B20BA); out of the fight both are cleared.
// 0x000AF0E5 publishes changes (with GamePointers +0x1D0 bit 5 always).
void __thiscall Ss_Actor_Fn_000B20BA(LsActor* actor);
PON_REF(0x000B20BA, &Ss_Actor_Fn_000B20BA);
void __thiscall Ss_Actor_Fn_000AF102(LsActor* actor);
PON_REF(0x000AF102, &Ss_Actor_Fn_000AF102);
void __thiscall Ss_Actor_Fn_000B0FC2(LsActor* actor);
PON_REF(0x000B0FC2, &Ss_Actor_Fn_000B0FC2);
void __thiscall Ss_Actor_Fn_000AF0E5(LsActor* actor);
PON_REF(0x000AF0E5, &Ss_Actor_Fn_000AF0E5);
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x002CF220:0x40000000 stub=0x00047D78:{0|1|1|1}
// PON_TEST: poke=0x4F000278:0x40100000 poke=0x401005D4:{0|0x100|0x200|0x400000|0} poke=0x4F0001A0:{0|0x80000|0}
// PON_TEST: poke=0x002EF594:0x40200000 poke=0x402000B0:{0|1} poke=0x4F0004D0:{0|0x3F800000|0xBF800000|0x7FC00000}
// PON_TEST: poke=0x4F0004D4:{0|0x3F800000|0x7FC00000} poke=0x002EEC54:0x40300000 poke=0x403001D0:{0|0x20}
PON_FUNC(0x0002A829) s32 __thiscall Cs_Actor_Section_0002A829(LsActor* actor) {
    if (!((CSX3Player*)g_lsPlayer_002CF220)->IsFlag98Set(0x1B))
        return 0;
    s32 result = 0;
    u32 flags = actor->ai->m_flags5D4;
    if (flags & 0x400200) {
        actor->m_3D4 = 0.0f;
        actor->m_3D0 = 0.0f;
    } else if ((actor->m_flagsA0 & 0x80000) || (flags & 0x100)) {
        actor->m_3D8 = 0;
        Ss_Actor_Fn_000AF102(actor);
        if (g_lsDebug_002EF594->m_0B0 == 0)
            Ss_Actor_Fn_000B0FC2(actor);
        if (actor->m_3D0 > 0.0f)
            result = 1;
        else
            actor->m_3D0 = 0.0f;
    } else {
        Ss_Actor_Fn_000B20BA(actor);
    }
    if (g_lsGame_002EEC54->m_1D0 & 0x20)
        Ss_Actor_Fn_000AF0E5(actor);
    if (g_lsDebug_002EF594->m_0B0 != 0 && actor->m_3D0 != actor->m_3D4)
        Ss_Actor_Fn_000AF0E5(actor);
    return result;
}

// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x0002A905) void __thiscall Cs_Actor_Fn_0002A905(LsActor* actor, f32 value) {
    actor->m_3D4 = value;
    Ss_Actor_Fn_000AF0E5(actor);
}

// Unless animation 0xA74 / 0xA75 is playing: plays 0xA74 and makes trigger
// `trigger` of the actor's zone the AI's +0x29C.
void Ss_Actor_SetAction_000AC5C3(LsActor* actor, s32 anim, s32 a3);
PON_REF(0x000AC5C3, &Ss_Actor_SetAction_000AC5C3);
// PON_TEST: conv=thiscall args=ptr,{0|3} ret=void poke=0x4F000278:0x40800000
// PON_TEST: poke=0x408006D4:0x40900000 poke=0x40900034:0x40A00000 poke=0x40A00000:{0x0A740000|0x0A750000|0x00050000}
// PON_TEST: poke=0x4F0002A0:0x40B00000 poke=0x40B0006C:0x40C00000
PON_FUNC(0x0002A91B) void LsActor::Fn_0002A91B(LsGame*, s32 trigger) {
    s32 anim = ai->m_6D4->current->id;
    LsZone* z = zone;
    if (anim != 0xA74 && anim != 0xA75) {
        Ss_Actor_SetAction_000AC5C3(this, 0xA74, 0);
        ai->m_29C = &z->triggers[trigger];
    }
}

// Trigger `index` of zone `zone` (*zoneOut = the zone); an index out of range
// lists the zone's triggers (with a NULL format: an original slip); a trigger
// of another zone than the actor's loses its fired bit.
void Ss_DebugPrintf_00156F2E(const char* format, ...);
PON_REF(0x00156F2E, &Ss_DebugPrintf_00156F2E);
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1|2},{0|1|-1|5} ret=ptr poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x40900034:{0|2|3} poke=0x40900124:{0|1|2} poke=0x40900214:{2|3} poke=0x4090006C:0x40A00000
// PON_TEST: poke=0x4090015C:0x40B00000 poke=0x4090024C:0x40C00000 poke=0x4F0002A0:{0x40900000|0x409000F0|0}
PON_FUNC(0x0002A973) LsTrigger* LsActor::GetTrigger_0002A973(LsGame* game, LsZone** zoneOut, s32 zoneIndex, s32 index) {
    LsZone* z = &game->map->zones[zoneIndex];
    LsTrigger* t = z->triggers;
    *zoneOut = z;
    if (index < 0 || index >= z->numTriggers) {
        for (s32 i = 0; i < z->numTriggers; i++, t++)
            Ss_DebugPrintf_00156F2E(NULL, "Trigger %d = %s \n", i, t);
    }
    if (z != this->zone)
        z->triggers[index].m_flags30 &= ~0x40;
    return &z->triggers[index];
}

// ==== a five-value fade (hypothesis: fog / light colour) ==============================================
struct SsFade {                  // 0x002EB524
    s32 step;                    // 0x00
    s32 steps;                   // 0x04
    u8 m_08[0x1C - 0x08];
    f32 current[5];              // 0x1C
    f32 target[5];               // 0x30
    f32 delta[5];                // 0x44
    u8 active;                   // 0x58: CharacterScripts.cpp's 0x000227D9 runs the fade while set
};
extern SsFade g_ssFade_002EB524;
PON_REF(0x002EB524, &g_ssFade_002EB524);
extern f32 g_ssFadeOut3_002CF77C[3];   // receive current[3], [1], [2]
PON_REF(0x002CF77C, &g_ssFadeOut3_002CF77C);
extern f32 g_ssFadeOut2_002F397C[2];   // receive current[4], [0]
PON_REF(0x002F397C, &g_ssFadeOut2_002F397C);

// One step: current += delta (published), done after `steps` steps or when
// every value reached its target. Original slip: the third value is compared
// with the second one instead of its target. (The argument is not used.)
// PON_FIXTURE fade: poke=0x002EB524:{0|1|4|5|6} poke=0x002EB528:{5|5|0|5}
// PON_FIXTURE fade: poke=0x002EB540:{0x3F800000|0x3F000000} poke=0x002EB544:{0|0x3F000000} poke=0x002EB548:{0|0x3F800000}
// PON_FIXTURE fade: poke=0x002EB54C:0x3E800000 poke=0x002EB550:{0x40000000|0x7FC00000}
// PON_FIXTURE fade: poke=0x002EB554:{0x3F800000|0x3F400000} poke=0x002EB558:{0x3E800000|0x3F000000} poke=0x002EB55C:0x3F800000
// PON_FIXTURE fade: poke=0x002EB560:{0x3F000000|0x3F400000} poke=0x002EB564:{0x40400000|0x40000000}
// PON_FIXTURE fade: poke=0x002EB568:{0|0x3E800000} poke=0x002EB56C:{0|0x3E800000} poke=0x002EB570:{0|0x3F000000}
// PON_FIXTURE fade: poke=0x002EB574:{0x3E800000|0} poke=0x002EB578:{0x3F800000|0} poke=0x002EB57C:1
// PON_TEST: args=int ret=bool seeds=256 use=fade
PON_FUNC(0x0002A9FE) u8 Cs_Fn_0002A9FE(s32) {
    SsFade& f = g_ssFade_002EB524;
    s32 steps = f.steps;
    u16 done = 0;
    if (f.step > steps)
        return 0;
    f32 a = f.current[0] + f.delta[0];
    f.step++;
    f32 targetA = f.target[0];
    f32 b = f.current[1] + f.delta[1];
    f32 c = f.current[2] + f.delta[2];
    f32 d = f.current[3] + f.delta[3];
    f32 e = f.current[4] + f.delta[4];
    f.current[0] = a;
    f.current[1] = b;
    f.current[2] = c;
    f.current[3] = d;
    f.current[4] = e;
    g_ssFadeOut3_002CF77C[0] = d;
    g_ssFadeOut2_002F397C[0] = e;
    g_ssFadeOut2_002F397C[1] = a;
    g_ssFadeOut3_002CF77C[1] = b;
    g_ssFadeOut3_002CF77C[2] = c;
    if (a == targetA)
        done++;
    f32 targetB = f.target[1];
    if (b == targetB)
        done++;
    if (c == b)
        done++;
    f32 targetD = f.target[3];
    if (d == targetD)
        done++;
    f32 targetE = f.target[4];
    if (e == targetE)
        done++;
    if (done != 5 && f.step != steps)
        return 0;
    f32 targetC = f.target[2];
    f.steps = 0;
    f.step = 0;
    f.current[0] = targetA;
    g_ssFadeOut2_002F397C[1] = targetA;
    f.current[1] = targetB;
    g_ssFadeOut3_002CF77C[1] = targetB;
    f.current[2] = targetC;
    g_ssFadeOut3_002CF77C[2] = targetC;
    f.current[3] = targetD;
    g_ssFadeOut3_002CF77C[0] = targetD;
    f.current[4] = targetE;
    g_ssFadeOut2_002F397C[0] = targetE;
    f.active = 0;
    return 1;
}

// ==== level loading =================================================================================
LsLevelEntry* Ss_LevelEntry_000C1513(LsGame* game, s32 list, s32 index, s32 a4);
PON_REF(0x000C1513, &Ss_LevelEntry_000C1513);
extern s32 g_ssLoadSizes_002EF3D0[2];
PON_REF(0x002EF3D0, &g_ssLoadSizes_002EF3D0);
extern void* g_ssLoader_0030FDE8;     // the level pack loader (MainScript.cpp's g_msLoader_0030FDE8)
PON_REF(0x0030FDE8, &g_ssLoader_0030FDE8);
extern "C" char* strcpy(char* dst, const char* src);   // CRT 0x001FA1D0 (config/symbols.d)
extern "C" char* strrchr(const char* s, int c);         // CRT 0x001FA320 (transparent)
extern "C" int sprintf(char* buf, const char* format, ...);   // CRT 0x001FA2C8
s32 __thiscall Ss_Loader_Find_0014F196(void* loader, const char* name, s32 a2);
PON_REF(0x0014F196, &Ss_Loader_Find_0014F196);
void __thiscall Ss_Loader_Load_0014A8B5(void* loader, s32 entry);
PON_REF(0x0014A8B5, &Ss_Loader_Load_0014A8B5);
void Ss_LoadLevelFile_000C43E0(const char* file, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7);
PON_REF(0x000C43E0, &Ss_LoadLevelFile_000C43E0);
void AI_ResetMeleeVortex_000834BA();
PON_REF(0x000834BA, &AI_ResetMeleeVortex_000834BA);
s32 Ss_Empty2_000187A3(LsLevel* map, s32 a2);          // the folded empty function (returns 0)
PON_REF(0x000187A3, &Ss_Empty2_000187A3);
LsCollisionWorld* Ss_CreateCollision_0010A5F9(LsLevel* map);
PON_REF(0x0010A5F9, &Ss_CreateCollision_0010A5F9);
void SX2Game_RestorePausedFlag_00042419();
PON_REF(0x00042419, &SX2Game_RestorePausedFlag_00042419);

// Loads level `index` of list `list`: from its file (unless 0x002EEC64 is set:
// then the pack "<file without extension>.lvl_3" through the loader), then the
// collision world, the start zone (the viewport's and the actor's) and the
// level's resources. Returns true.
// PON_FIXTURE load: stub=0x000C1513:0x40800000 poke=0x40800010:0x40900000 poke=0x40900000:0x6576656C
// PON_FIXTURE load: poke=0x40900004:0x5C736C poke=0x40900006:0x2E61 poke=0x40900008:0x64336D poke=0x002EEC64:{0|1|1}
// PON_FIXTURE load: poke=0x0030FDE8:{0x40A00000|0} execute=0x001FA1D0 poke=0x4000023C:{0x40B00000|0}
// PON_FIXTURE load: poke=0x40B00064:{-1|0|2} poke=0x40B0009C:0x40C00000 poke=0x002EEC5C:0x40D00000
// PON_FIXTURE load: poke=0x4000028C:0x40E00000 poke=0x40E00014:0x40F00000 poke=0x40E00008:0x41000000
// PON_FIXTURE load: deref=0x0014F196:0:12
// PON_TEST: conv=thiscall args=ptr,{0|1},{0|1|2} ret=bool use=load
PON_FUNC(0x0002AB8B) u8 __thiscall Ms_Actor_LoadLevel_0002AB8B(LsActor* actor, LsGame* game, s32 list, s32 index) {
    LsLevelEntry* entry = Ss_LevelEntry_000C1513(game, list, index, 1);
    g_ssLoadSizes_002EF3D0[0] = 0x3500;
    g_ssLoadSizes_002EF3D0[1] = 0x3000;
    if (g_lsNoPreload_002EEC64 == 0) {
        Ss_LoadLevelFile_000C43E0(entry->file, 1, 0, 0, 1, 0, 0);
    } else if (g_ssLoader_0030FDE8 != NULL) {
        char name[0x100];
        strcpy(name, entry->file);
        char* dot = strrchr(name, '.');
        if (dot != NULL)
            *dot = 0;
        sprintf(name + strlen(name), ".lvl_%d", 3);
        s32 found = Ss_Loader_Find_0014F196(g_ssLoader_0030FDE8, name, 0);
        Ss_Loader_Load_0014A8B5(g_ssLoader_0030FDE8, found);
    }
    AI_ResetMeleeVortex_000834BA();
    game->m_1C0 = Ss_Empty2_000187A3(game->map, 1);
    game->collisionWorld = Ss_CreateCollision_0010A5F9(game->map);
    if (game->map != NULL && game->map->startZone == -1)
        game->map->startZone = 0;
    g_lsViewport_002EEC5C->m_2E8 = &game->map->zones[game->map->startZone];
    actor->zone = g_lsViewport_002EEC5C->m_2E8;
    LsLevelList* l = &game->levels[list];
    game->m_184 = l->entries[index].resource;
    game->m_188 = l->entries[index].resource2;
    SX2Game_RestorePausedFlag_00042419();
    return 1;
}

// On the first game frame of a loaded saved game: SX2Game_LoadGameInitialize.
extern s32 g_ssLoadRecord_002EED5C;
PON_REF(0x002EED5C, &g_ssLoadRecord_002EED5C);
u8 SX2Game_LoadGameInitialize_00046152();
PON_REF(0x00046152, &SX2Game_LoadGameInitialize_00046152);
// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x002EEC54:0x40800000 poke=0x40800004:{0|0|1}
// PON_TEST: poke=0x002EED5C:{0|1|1} stub=0x00046152:{0|1|0x100}
PON_FUNC(0x0002ACFF) u8 __thiscall Ms_Actor_Fn_0002ACFF(LsActor*, LsGame*) {
    if (g_lsGame_002EEC54->clock == 0 && g_ssLoadRecord_002EED5C != 0 && SX2Game_LoadGameInitialize_00046152())
        return 1;
    return 0;
}

// Forwards to 0x000C6460(actor, actor zone, a1, a2, a3, entry a4 of the
// 24-byte table 0x002EA6E0 (NULL for a4 < 0), a5).
struct SsDoorEntry {             // 24 bytes
    u8 m_00[24];
};
extern SsDoorEntry g_ssDoorTable_002EA6E0[];
PON_REF(0x002EA6E0, &g_ssDoorTable_002EA6E0);
void Ss_Fn_000C6460(LsActor* actor, LsZone* zone, void* a1, s32 a2, f32 a3, SsDoorEntry* entry, s32 a5);
PON_REF(0x000C6460, &Ss_Fn_000C6460);
// PON_TEST: conv=thiscall args=ptr,int,float,{-1|0|3},int ret=void
PON_FUNC(0x0002AD25) void LsActor::Fn_0002AD25(void* a1, s32 a2, f32 a3, s32 a4, s32 a5) {
    SsDoorEntry* entry = NULL;
    if (a4 >= 0)
        entry = &g_ssDoorTable_002EA6E0[a4];
    Ss_Fn_000C6460(this, zone, a1, a2, a3, entry, a5);
}

// Out-of-line copies of the object animation calls.
// PON_TEST: args=ptr,float,float,float ret=void
PON_FUNC(0x0002AD5F) void BgObj_SetAnimRange_0002AD5F(LsBgObject* obj, f32 frame, f32 end, f32 speed) {
    BgObj_SetAnimRange_000C675E(obj, frame, end, speed);
}
// PON_TEST: args=ptr,int ret=void
PON_FUNC(0x0002AD86) void BgObj_StartAnim_0002AD86(LsBgObject* obj, s32 mode) {
    BgObj_StartAnim_000C66DE(obj, mode);
}

// ==== shooting =======================================================================================
s32 Random_Next_0004BDBB();
PON_REF(0x0004BDBB, &Random_Next_0004BDBB);

// out = in with a random rotation (Euler angles of up to x / y / z 1/4096 turns,
// x87 products) on its 3x3 part; the position row is copied, the last column
// set to (0, 0, 0, 1).
// PON_TEST: args=ptr,ptr,float,float,float ret=void seeds=128 stub=0x0004BDBB:{0|1|32767|65535|12345}
// PON_TEST: poke=0x40100130:0x3F800000 poke=0x40100134:0x40000000 poke=0x40100138:{0xC0400000|0x7FC00000}
PON_FUNC(0x0002AD8B) void Ss_JitterMatrix(Mat4* out, const Mat4* in, f32 x, f32 y, f32 z) {
    x = (f32)((x87)Random_Next_0004BDBB() * x * (x87)1.52587890625e-05f);
    y = (f32)((x87)Random_Next_0004BDBB() * y * (x87)1.52587890625e-05f);
    f32 zz = (f32)((x87)Random_Next_0004BDBB() * z * (x87)1.52587890625e-05f);
    Mat4 r;
    Mat4_FromEuler4096(&r, x, y, zz);
    Mat4_Multiply3x3(&r, in, out);
    out->m[12] = in->m[12];
    out->m[13] = in->m[13];
    out->m[15] = 1.0f;
    out->m[14] = in->m[14];
    out->m[3] = 0.0f;
    out->m[7] = 0.0f;
    out->m[11] = 0.0f;
}

SX3Collide* Ss_Sweep_00047263(Vec3* start, Vec3* end, f32 radius, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9,
                              s32 a10, s32 a11, s32 a12, s32 a13);   // SX3Collide.cpp's SX3Collide_Sweep
PON_REF(0x00047263, &Ss_Sweep_00047263);
LsZone* Ss_TraceSegment_00044F93(const Vec3* from, const Vec3* to, LsZone* zone, s32 depth);   // SX2Game.cpp's Vis_TraceSegment
PON_REF(0x00044F93, &Ss_TraceSegment_00044F93);
LsActor* Ss_SpawnProjectile_000B2128(LsActor* holder, s32 type, s32 zone, const Mat4* m, s32 a5, s32 a6, s32 a7);
PON_REF(0x000B2128, &Ss_SpawnProjectile_000B2128);
s32 Ss_Actor_Fn_000B5077(LsActor* actor);
PON_REF(0x000B5077, &Ss_Actor_Fn_000B5077);
s32 Ss_Actor_Fn_000B5059(LsActor* actor);
PON_REF(0x000B5059, &Ss_Actor_Fn_000B5059);
void RimTrace(const char* format, ...);
PON_REF(0x00117227, &RimTrace);

extern f32 g_ssFrameRate_002EECA4;        // other files: g_aiFrameTime_002EECA4
PON_REF(0x002EECA4, &g_ssFrameRate_002EECA4);
extern s32 g_ssLiftNearEdge_002D07A4;     // MainScript.cpp's g_msLiftNearEdge_002D07A4 (no shot jitter while set)
PON_REF(0x002D07A4, &g_ssLiftNearEdge_002D07A4);

static inline void Ss_TagProjectile(LsActor* weapon, LsActor* shot) {
    if (shot->bulletFX != NULL) {
        shot->bulletFX->weaponType = (u16)weapon->cls->id;
        shot->bulletFX->stats = weapon->weaponFX->stats;
        shot->bulletFX->m_6C = weapon->weaponFX->m_12C;
    }
}

// A weapon fires (thiscall on the weapon): from the muzzle (`muzzle` in the
// weapon's frame) towards the holder's target (with `aim`) or along the
// weapon; an AI holder's shot is refused when a 50-unit sweep from the muzzle
// hits ("AI was trying to shoot his hide node, silly bugger!"). The first
// projectile gets the weapon's matrix with a 15-unit jitter (none with
// 0x002D07A4 set; type 0xBB none at all), then one more per extra projectile
// of the stats (+0xD8) with the stats' spread. Returns the last projectile.
// PON_FIXTURE shot: poke=0x002EEC5C:0x40800000 poke=0x408002B0:{0x3F800000|0x3F000000} poke=0x002EECA4:0x3F800000
// PON_FIXTURE shot: poke=0x002EEC54:0x40900000 poke=0x40900144:{0x40A00000|0x40B00000} poke=0x40A00178:{0x40C00000|0}
// PON_FIXTURE shot: poke=0x40C005D4:{0|0x100} poke=0x4F0004F4:{0x40A00000|0x40B00000|0x40B00000} poke=0x40B0016C:0x40D00000
// PON_FIXTURE shot: poke=0x40D001B4:{0|1} poke=0x4F0004E8:0x40E00000 poke=0x40A003E0:{0|0x40E00000}
// PON_FIXTURE shot: stub=0x00046D8A:0x40F00000 poke=0x40F000BC:{0|0|1} stub=0x00044F93:0x41000000
// PON_FIXTURE shot: poke=0x4F000244:0x41700000 poke=0x4170002C:{0xBB|6|0x171|5} poke=0x4F00053C:0x41100000 poke=0x41100128:0x41200000
// PON_FIXTURE shot: poke=0x412000D8:{0|1|3} poke=0x41200084:{4|10} stub=0x000B2128:{0x41300000|0x41400000}
// PON_FIXTURE shot: poke=0x41300438:{0|0x41500000} poke=0x41400438:{0x41600000|0} poke=0x002D07A4:{0|1}
// PON_FIXTURE shot: stub=0x000B5077:{0|1|1} stub=0x000B5059:{0|1} poke=0x40A00460:{0|1} poke=0x40B00460:{1|0}
// PON_FIXTURE shot: execute=0x00023E46,0x00019E36,0x001F91A8 execute=0x0002AD8B stub=0x0004BDBB:{5|40000}
// PON_FIXTURE shot: deref=0x00047263:0:12 deref=0x00047263:1:12 deref=0x000B2128:3:64 deref=0x00044F93:1:12
// PON_TEST: conv=thiscall args={1|2},{0|1|0x100},ptr ret=ptr seeds=256 use=shot execute=0x001101ED,0x001115A2
PON_FUNC(0x0002AE3B) LsActor* __thiscall Ss_Weapon_Shoot_0002AE3B(LsActor* weapon, s32 type, u8 aim, const Vec3* muzzle) {
    f32 step = g_lsViewport_002EEC5C->m_2B0 / g_ssFrameRate_002EECA4;
    LsActor* player = g_lsGame_002EEC54->player;
    LsActor* holder = weapon->holder;
    u8 plain = 0;
    if (player != NULL && player->ai != NULL && (player->ai->m_flags5D4 & 0x100))
        plain = 1;
    if (step != 1.0f)
        plain = 1;
    Mat4* wm = (Mat4*)weapon->matrix;
    Mat4 m;
    Vec3 p;
    Vec3 dir;
    // The shot's matrix is the weapon's with the muzzle's world position as its
    // translation (m[12..14]) and the aim direction as its third row (m[8..10]):
    // the original keeps both in m's frame slots ([ebp+0x30], [ebp+0x20]). Found
    // by the port's differential replay (bullets left from the weapon's origin
    // along its own axis); the test now gives the weapon a matrix and a target.
    if (holder != player) {
        m = *wm;
        p = *muzzle;
        Mat4_TransformPoint(muzzle, &p, wm);
        m.m[12] = p.x;
        m.m[13] = p.y;
        m.m[14] = p.z;
        if (weapon->holder->brain->m_1B4 != NULL && aim) {
            LsActorTarget* t = weapon->m_3E8;
            dir.x = t->pos.x - p.x;
            dir.y = t->pos.y - p.y;
            dir.z = t->pos.z - p.z;
        } else {
            dir.x = p.x - wm->m[12];
            dir.y = p.y - wm->m[13];
            dir.z = p.z - wm->m[14];
        }
        dir.Normalize_00023E46();
        Vec3 from = p;
        m.m[8] = dir.x;
        m.m[9] = dir.y;
        m.m[10] = dir.z;
        p.x = dir.x * 50.0f + from.x;
        p.y = dir.y * 50.0f + from.y;
        p.z = dir.z * 50.0f + from.z;
        Ss_Sweep_00047263(&from, &p, 0.0f, 0, 0, 0, 0, 0xF000, 0x20001000, 0, 0, 0, 0);
        if (SX3Collide_GetDefault()->flags & 1) {
            RimTrace("AI was trying to shoot his hide node, silly bugger!\n");
            return NULL;
        }
    } else {
        m = *wm;
        p = *muzzle;
        Mat4_TransformPoint(muzzle, &p, wm);
        m.m[12] = p.x;
        m.m[13] = p.y;
        m.m[14] = p.z;
        u32 targetSlot = (u32)&weapon->holder->target;
        if (targetSlot != 0 && weapon->holder->target != NULL && aim) {
            LsActorTarget* t = weapon->holder->target;
            dir.x = t->pos.x - p.x;
            dir.y = t->pos.y - p.y;
            dir.z = t->pos.z - p.z;
        } else {
            dir.x = p.x - wm->m[12];
            dir.y = p.y - wm->m[13];
            dir.z = p.z - wm->m[14];
        }
        dir.Normalize_00023E46();
        m.m[8] = dir.x;
        m.m[9] = dir.y;
        m.m[10] = dir.z;
    }
    Mat4 jittered;
    if (g_ssLiftNearEdge_002D07A4 == 0)
        Ss_JitterMatrix(&jittered, &m, 15.0f, 15.0f, 15.0f);
    else
        Ss_JitterMatrix(&jittered, &m, 0.0f, 0.0f, 0.0f);
    LsZone* zone = Ss_TraceSegment_00044F93(&holder->m_0D8, (const Vec3*)&m.m[12], holder->zone, 0);
    Mat4* shotMatrix = (Mat4*)weapon->weaponFX->shotMatrix;
    *shotMatrix = weapon->cls->id == 0xBB ? m : jittered;
    LsActor* shot = Ss_SpawnProjectile_000B2128(holder, type, zone->number, (Mat4*)weapon->weaponFX->shotMatrix, 0, 0, 0);
    shot->weapon = weapon;
    if (weapon->cls->id == 0xBB)
        shot->m_flags8C |= 0x100;
    s32 id = weapon->cls->id;
    if (id == 6 || id == 0x171) {
        if (holder != g_lsGame_002EEC54->player ||
            (Ss_Actor_Fn_000B5077(holder) != 0 && Ss_Actor_Fn_000B5059(holder) != 0)) {
            if (holder->m_460 & 1)
                shot->m_flags8C |= 0x800;
        }
    }
    if (!plain)
        shot->m_flags8C |= 0x900;
    Ss_TagProjectile(weapon, shot);
    LsWeaponStats* stats = weapon->weaponFX->stats;
    f32 spread = (f32)stats->spread;
    for (s32 i = 0; i < weapon->weaponFX->stats->projectiles - 1; i++) {
        Mat4 extra;
        Ss_JitterMatrix(&extra, (Mat4*)weapon->weaponFX->shotMatrix, spread, spread, spread);
        shot = Ss_SpawnProjectile_000B2128(holder, type, zone->number, &extra, 0, 0, 0);
        shot->weapon = weapon;
        if (!plain)
            shot->m_flags8C |= 0x100;
        Ss_TagProjectile(weapon, shot);
    }
    if (weapon->m_3E8 != NULL)
        weapon->m_3E8->shots++;
    return shot;
}

// ==== spawning and lookups ==========================================================================
// Spawns the player (character record GamePointers +0x184) at the level's
// start (zone, position, heading); with debug settings +0x314 == 3 also the
// record +0x188 (kept in GamePointers +0x148). The player starts with
// animation 0x2B7D (debug +0x314 == 4, levels 10.9, 11.7), 0x3B5D (levels 19.1,
// 19.2) or 1. False when the spawn fails.
// PON_FIXTURE spawn: poke=0x40000284:{0|7|7} poke=0x40000288:9 poke=0x002EF594:0x40800000 poke=0x40800314:{0|3|4}
// PON_FIXTURE spawn: poke=0x4000023C:0x40900000 poke=0x40900064:2 poke=0x40900080:0x42B40000
// PON_FIXTURE spawn: stub=0x000B2155:{0x40A00000|0x40B00000|0} poke=0x40A0026C:0x40C00000 poke=0x40C0005C:{0|0x40D00000}
// PON_FIXTURE spawn: poke=0x002EEC54:0x40000100 poke=0x40000220:{10|11|19|19|0} poke=0x40000224:{9|7|1|2|0}
// PON_TEST: args=ptr ret=bool seeds=128 use=spawn
PON_FUNC(0x0002B373) u8 Ms_Fn_0002B373(LsGame* game) {
    s32 record = game->m_184;
    if (record == 0)
        return 1;
    if (g_lsDebug_002EF594->m_314 == 3) {
        LsLevel* map = game->map;
        LsActor* player = Actor_Spawn_000B2155(record, map->startZone, &map->startPos, 1, 0, 1, 0, 0);
        Actor_SetHeading_000ACA6C(player, game->map->startHeading, 1, 1);
        Actor_Fn_000AC56D(player, 1, 1);
        LsActor* other = Actor_Spawn_000B2155(game->m_188, game->map->startZone, &game->map->startPos, 0, 0, 1, 0, 0);
        Actor_SetHeading_000ACA6C(other, game->map->startHeading, 1, 1);
        Actor_Fn_000AC56D(other, 1, 1);
        game->m_148 = other;
        return 1;
    }
    LsLevel* map = game->map;
    LsActor* player = Actor_Spawn_000B2155(record, map->startZone, &map->startPos, 1, 0, 1, 0, 0);
    if (player == NULL)
        return 0;
    if (player->brain->agent != NULL)
        g_lsNimLocks_002FBEA8.Fn_0009CBDB(player->brain->agent, 6, 0);
    Actor_SetHeading_000ACA6C(player, game->map->startHeading, 1, 1);
    s32 anim;
    LsGame* g = g_lsGame_002EEC54;
    if (g_lsDebug_002EF594->m_314 == 4 || (g->level == 10 && g->loadpoint == 9) || (g->level == 11 && g->loadpoint == 7))
        anim = 0x2B7D;
    else if (g->level == 0x13 && (g->loadpoint == 1 || g->loadpoint == 2))
        anim = 0x3B5D;
    else
        anim = 1;
    Actor_Fn_000AC56D(player, anim, 1);
    return 1;
}

// Object `i` of a trigger's linked objects (NULL past its +0x78 count; a
// trigger with +0x32 bits 0x32 has none: "trigobj called on non-obj %s").
// PON_TEST: args=ptr,ptr,{0|1|2|-1} ret=ptr poke=0x40000168:0x40800000 poke=0x40100130:{0|0x20000|0x10000}
// PON_TEST: poke=0x40100178:{0|2|3} poke=0x4010017C:0x40900000 poke=0x40900000:0x00030001 poke=0x40900004:0x00000007
PON_FUNC(0x0002B4E8) LsBgObject* Script_TriggerObject_0002B4E8(LsZone* zone, LsTrigger* trigger, s32 i) {
    if (trigger->m_32[0] & 0x32) {
        Ss_DebugPrintf_00156F2E("trigobj called on non-obj %s\n", trigger);
        return NULL;
    }
    if (i >= trigger->numObjects)
        return NULL;
    return &zone->objects[trigger->objects[i]];
}

// Whether character record `record`'s resources are in (0x000ABAAD(record, 1)).
u8 Ss_Record_Fn_000ABAAD(u8* record, s32 a2);
PON_REF(0x000ABAAD, &Ss_Record_Fn_000ABAAD);
// PON_TEST: args={0|1|7} ret=bool poke=0x002EEC54:0x40000000 poke=0x40000154:0x40800000 stub=0x000ABAAD:{0|1|0x100}
PON_FUNC(0x0002B523) bool Ss_ResourceReady_0002B523(s32 record) {
    return Ss_Record_Fn_000ABAAD(g_lsGame_002EEC54->characters + record * 100, 1) != 0;
}

// The first actor of a list (linked through +0x80) with type +0x148 and id +0x14C.
// PON_TEST: args={3|4},{7|8},{0|0x40000100} ret=ptr poke=0x40000248:{3|4} poke=0x4000024C:{7|8} poke=0x40000180:{0|0x40100100}
// PON_TEST: poke=0x40100248:{3|4} poke=0x4010024C:{7|8} poke=0x40100180:0
PON_FUNC(0x0002B546) LsActor* Ss_FindActorIn_0002B546(s32 type, s32 id, LsActor* actor) {
    while (actor != NULL) {
        LsActor* next = actor->next;
        if (actor->type == type && actor->m_14C == id)
            return actor;
        actor = next;
    }
    return NULL;
}

// The actor with type / id in GamePointers +0x14C, else in +0x150.
// PON_TEST: args=ptr,int,int ret=ptr stub=0x0002B546:{0|0x40800000}
PON_FUNC(0x0002B575) LsActor* Script_FindActor_0002B575(LsGame* game, s32 type, s32 id) {
    LsActor* found = Ss_FindActorIn_0002B546(type, id, game->actors);
    if (found == NULL)
        found = Ss_FindActorIn_0002B546(type, id, *(LsActor**)&game->m_150[0]);
    return found;
}

// The position of trigger `trigger` of zone `zone`.
// PON_TEST: args=ptr,ptr,{0|2},{0|3} ret=ptr poke=0x4010023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x4090006C:0x40A00000 poke=0x4090024C:0x40B00000
PON_FUNC(0x0002B5AB) Vec3 Script_TriggerPos_0002B5AB(LsGame* game, s32 zone, s32 trigger) {
    LsTrigger* t = &game->map->zones[zone].triggers[trigger];
    Vec3 pos;
    pos.x = t->pos.x;
    pos.y = t->pos.y;
    pos.z = t->pos.z;
    return pos;
}

u8 Ss_InitLevel_00043913();    // SX2Game.cpp's SX2Game_InitLevel
PON_REF(0x00043913, &Ss_InitLevel_00043913);
// `jmp SX2Game_InitLevel` (the game argument is not passed on).
// PON_TEST: args=ptr ret=bool stub=0x00043913:{0|1|0x100}
PON_FUNC(0x0002B5F5) u8 Ms_Fn_0002B5F5(LsGame*) {
    return Ss_InitLevel_00043913();
}

void Ss_Pads_StopRumble_0003AC87();
PON_REF(0x0003AC87, &Ss_Pads_StopRumble_0003AC87);
void Ss_ScheduleLoadLevel_001383B3(s32 level, s32 loadpoint, s32 unused, s32 loadGame);   // LouieFile.cpp
PON_REF(0x001383B3, &Ss_ScheduleLoadLevel_001383B3);
// Stops the rumble and schedules a level load (its arguments go on to ScheduleLoadLevel).
// PON_TEST: args=int,int,int,int ret=void
PON_FUNC(0x0002B5FA) void Ss_LoadLevel_0002B5FA(s32 level, s32 loadpoint, s32 unused, s32 loadGame) {
    Ss_Pads_StopRumble_0003AC87();
    Ss_ScheduleLoadLevel_001383B3(level, loadpoint, unused, loadGame);
}

void Ss_Level_Fn_000B1FE4(LsLevel* map);
PON_REF(0x000B1FE4, &Ss_Level_Fn_000B1FE4);
// PON_TEST: args=ptr ret=void
PON_FUNC(0x0002B604) void Ms_Fn_0002B604(LsGame* game) {
    Ss_Level_Fn_000B1FE4(game->map);
}

void Ss_Level_SpawnGroup_000B1DB7(LsLevel* map, s32 group, s32 zone);
PON_REF(0x000B1DB7, &Ss_Level_SpawnGroup_000B1DB7);
// PON_TEST: args=ptr,int,int ret=void
PON_FUNC(0x0002B615) void Script_Fn_0002B615(LsGame* game, s32 a2, s32 a3) {
    Ss_Level_SpawnGroup_000B1DB7(game->map, a2, a3);
}

// Whether the player's brain +0xB0 bit 15 is set (false without a player or brain).
// PON_TEST: args=ptr ret=bool poke=0x40000244:{0|0x40800000} poke=0x4080016C:{0|0x40900000} poke=0x409000B0:{0|0x8000|0x7FFF}
PON_FUNC(0x0002B630) u8 Cs_Fn_0002B630(LsGame* game) {
    if (game->player != NULL && game->player->brain != NULL)
        return (game->player->brain->m_0B0 >> 15) & 1;
    return 0;
}

// ==== effects, space warps, objects ====================================================================
// The platform interface's callbacks (0x002EEC88 + ...; names descriptive).
extern void* (*g_ssCreateSpaceWarp_002EF3E4)(s32 type, const Vec3* pos, s32 a3, s32 a4, void** handle);
PON_REF(0x002EF3E4, &g_ssCreateSpaceWarp_002EF3E4);
extern s32 (*g_ssStartParticle_002EF3E0)(s32 effect, const Vec3* pos, s32 a3, s32 a4, s32 a5, u32 flags, s32 a7,
                                         s32* handle);
PON_REF(0x002EF3E0, &g_ssStartParticle_002EF3E0);
extern void (*g_ssObjectChanged_002EF31C)(LsBgObject* obj);
PON_REF(0x002EF31C, &g_ssObjectChanged_002EF31C);

// A space warp of `type` at `pos`, unless *handle already holds one.
// PON_TEST: args=int,ptr,int,int,{0|0x40400100|0x40400100} ret=ptr poke=0x40400100:{0|0x40500000} poke=0x002EF3E4:0x00023ECD
// PON_TEST: stub=0x00023ECD:{0|0x40600000}
PON_FUNC(0x0002B657) void* Script_CreateSpaceWarp_0002B657(s32 type, const Vec3* pos, s32 a3, s32 a4, void** handle) {
    if (handle != NULL && *handle != NULL)
        return *handle;
    return g_ssCreateSpaceWarp_002EF3E4(type, pos, a3, a4, handle);
}

void __thiscall Ss_SpaceWarp_SetPos_001357F5(void* warp, const Vec3* pos);
PON_REF(0x001357F5, &Ss_SpaceWarp_SetPos_001357F5);
void __thiscall Ss_SpaceWarp_SetParams_0013585B(void* warp, f32 strength, f32 a2, f32 a3);
PON_REF(0x0013585B, &Ss_SpaceWarp_SetParams_0013585B);
// PON_TEST: args={0|0x40000100},ptr ret=void
PON_FUNC(0x0002B67F) void Script_SetSpaceWarpPos_0002B67F(void* warp, const Vec3* pos) {
    if (warp != NULL)
        Ss_SpaceWarp_SetPos_001357F5(warp, pos);
}
// PON_TEST: args={0|0x40000100},float,float,float ret=void
PON_FUNC(0x0002B691) void Script_SetSpaceWarpParams_0002B691(void* warp, f32 strength, f32 a2, f32 a3) {
    if (warp != NULL)
        Ss_SpaceWarp_SetParams_0013585B(warp, strength, a2, a3);
}

// A particle effect at `pos`, unless *handle already holds one; none while
// debug settings +0x2DC is 0 or for effect -1. The flags keep 0xD8C00008.
// PON_TEST: args={-1|5},ptr,int,int,int,int,{0|0x40600100|0x40600100} ret=int poke=0x40600100:{0|7}
// PON_TEST: poke=0x002EF594:0x40800000 poke=0x408002DC:{0|1} poke=0x002EF3E0:0x00023ECD stub=0x00023ECD:{0|9}
PON_FUNC(0x0002B6B9) s32 Script_StartParticle_0002B6B9(s32 effect, const Vec3* pos, s32 a3, s32 a4, u32 flags, s32 a6,
                                                       s32* handle) {
    if (handle != NULL && *handle != 0)
        return *handle;
    if (g_lsDebug_002EF594->m_2DC == 0 || effect == -1)
        return 0;
    return g_ssStartParticle_002EF3E0(effect, pos, a3, 0, a4, flags & 0xD8C00008, a6, handle);
}

void __thiscall Ss_PfxEmitter_Stop_0013054B(void* emitter, s32 a);
PON_REF(0x0013054B, &Ss_PfxEmitter_Stop_0013054B);
// PON_TEST: args={0|0x40000100},int ret=void
PON_FUNC(0x0002B709) void Ss_StopEffect_0002B709(void* emitter, s32 a) {
    if (emitter != NULL)
        Ss_PfxEmitter_Stop_0013054B(emitter, a);
}

// Hides (flag 0x80) or shows an object and tells the platform.
// PON_TEST: args=ptr,{0|1|0x100} ret=void poke=0x40000150:{0|0x80|0xFF}
PON_FUNC(0x0002B71B) void Script_SetObjectHidden_0002B71B(LsBgObject* obj, bool hide) {
    if (!hide)
        obj->flags &= ~0x80u;
    else
        obj->flags |= 0x80;
    g_ssObjectChanged_002EF31C(obj);
}

// Goo from the actor's collision contact (thiscall), unless its surface has
// flag 3 or there is no contact.
void Goo_AddFromCollision_000FA07F(LsActor* actor, LsActorContact* contact, s32 a);
PON_REF(0x000FA07F, &Goo_AddFromCollision_000FA07F);
// PON_TEST: conv=thiscall args=int ret=void poke=0x4F0002B0:0x40800000 poke=0x408000E0:{0|1|2}
// PON_TEST: poke=0x408000E8:{0|0x40900000} poke=0x40900038:{0|8}
PON_FUNC(0x0002B739) void __thiscall Ss_Actor_AddGoo_0002B739(LsActor* actor, s32 a) {
    LsActorContact* contact = actor->contact;
    if (contact->m_E0 == 0)
        return;
    if (contact->surface != NULL && (contact->surface->flags & 8))
        return;
    Goo_AddFromCollision_000FA07F(actor, contact, a);
}

// The index of the actor's zone in the level (unsigned division by 0xF0).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x4F0002A0:{0x40900000|0x409000F0|0x409002D0|0x408FFF10}
PON_FUNC(0x0002B769) u32 LsActor::ZoneIndex_0002B769(LsGame* game) {
    return (u32)((u8*)zone - (u8*)game->map->zones) / 0xF0;
}

// Clears the player's brain +0xB0 bit 0 when `enable` is set, else sets it
// (bit 0: the player's control is off, hypothesis; the main script passes 1).
// PON_TEST: args=ptr,{0|1|0x100} ret=void poke=0x40000244:{0|0x40800000} poke=0x4080016C:0x40900000
// PON_TEST: poke=0x409000B0:{0|1|0xFF}
PON_FUNC(0x0002B78B) void Ms_Fn_0002B78B(LsGame* game, u8 enable) {
    if (game->player == NULL)
        return;
    if (enable)
        game->player->brain->m_0B0 &= ~1u;
    else
        game->player->brain->m_0B0 |= 1;
}

// Resets the fade's outputs (thiscall; neither argument is used): (-10, 160,
// -208) and (0, 0).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0002B7B6) void __thiscall Ms_Actor_Fn_0002B7B6(LsActor*, LsGame*) {
    g_ssFadeOut3_002CF77C[0] = -10.0f;
    g_ssFadeOut2_002F397C[0] = 0.0f;
    g_ssFadeOut2_002F397C[1] = 0.0f;
    g_ssFadeOut3_002CF77C[1] = 160.0f;
    g_ssFadeOut3_002CF77C[2] = -208.0f;
}

// The reserve a weapon uses (thiscall): a left-hand weapon hands its reserve
// to the right-hand one (clamped to the stats' +0x2C) and uses that.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F0004F4:{0|0x40800000|0x40800000} poke=0x4080041C:{0x4F000100|0}
// PON_TEST: poke=0x40800420:0x40900000 poke=0x4090043C:0x40A00000 poke=0x40A00128:0x40B00000 poke=0x40B0002C:{10|30}
// PON_TEST: poke=0x4F00053C:0x40C00000 poke=0x40C0009C:{0x00050000|0|0x000F0000} poke=0x40A0009C:{0x00070000|0x00140000}
PON_FUNC(0x0002B7FC) s16* __thiscall Ss_Weapon_Reserve_0002B7FC(LsActor* weapon) {
    LsActor* holder = weapon->holder;
    if (holder == NULL || weapon != holder->leftWeapon)
        return &weapon->weaponFX->m_reserve;
    s16 reserve = weapon->weaponFX->m_reserve;
    if (reserve != 0) {
        weapon->holder->rightWeapon->weaponFX->m_reserve += reserve;
        LsWeaponFX* fx = weapon->holder->rightWeapon->weaponFX;
        if (fx->m_reserve > fx->stats->maxReserve)
            weapon->holder->rightWeapon->weaponFX->m_reserve = (s16)weapon->holder->rightWeapon->weaponFX->stats->maxReserve;
        weapon->weaponFX->m_reserve = 0;
    }
    return &weapon->holder->rightWeapon->weaponFX->m_reserve;
}

// The animation id the actor's AI is playing (thiscall).
// PON_TEST: conv=thiscall ret=int poke=0x4F000278:0x40800000 poke=0x408006D4:0x40900000 poke=0x40900034:0x40A00000
// PON_TEST: poke=0x40A00000:{0x0C8E0000|0xFFFF0000|0x00050000}
PON_FUNC(0x0002B8B6) s32 __thiscall Cs_Actor_Fn_0002B8B6(LsActor* actor) {
    return actor->ai->m_6D4->current->id;
}

// The first weapon of the player's list (+0x3EC) of a weapon category (0x11,
// 0xD, 0x13, 0x14, 0x1E) and type `type`; with `loaded` only one with ammo or
// reserve.
// PON_FIXTURE fw: poke=0x002EEC54:0x40000000 poke=0x40000144:0x40100000 poke=0x401003EC:{0|0x40200000}
// PON_FIXTURE fw: poke=0x40200144:0x40300000 poke=0x40300028:{0x11|0xD|0x13|0x14|0x1E|5} poke=0x4030002C:{7|8}
// PON_FIXTURE fw: poke=0x4020043C:0x40400000 poke=0x4040009C:{0|1|0x10000} poke=0x40200080:{0|0x40500000}
// PON_FIXTURE fw: poke=0x40500144:0x40600000 poke=0x40600028:{0x1E|0x11} poke=0x4060002C:7 poke=0x4050043C:0x40700000
// PON_FIXTURE fw: poke=0x4070009C:{0|2} poke=0x40500080:0
// PON_TEST: args={7|8},{0|1|0x100} ret=ptr seeds=128 use=fw
PON_FUNC(0x0002B8CA) LsActor* Ss_FindWeapon_0002B8CA(s32 type, s32 loaded) {
    for (LsActor* a = g_lsGame_002EEC54->player->m_3EC; a != NULL; a = a->next) {
        s32 category = a->cls->m_28;
        if ((category == 0x11 || category == 0xD || category == 0x13 || category == 0x14 || category == 0x1E) &&
            a->cls->id == type) {
            if (!loaded || a->weaponFX->m_reserve != 0 || a->weaponFX->m_ammo != 0)
                return a;
        }
    }
    return NULL;
}

// Makes the actor attack `target` (0x000B64FA); with `take` it takes the
// target's weapon (a dropped one -1: a pick-up of the same type) into its hands.
void Ss_Actor_Fn_000B64FA(LsActor* actor, LsActor* target, s32 take);
PON_REF(0x000B64FA, &Ss_Actor_Fn_000B64FA);
void Ss_Actor_Fn_000B58D2(LsActor* actor, s32 a2);
PON_REF(0x000B58D2, &Ss_Actor_Fn_000B58D2);
void Ss_Actor_Equip_000B4F02(LsActor* actor, LsActor* weapon, s32 a3);
PON_REF(0x000B4F02, &Ss_Actor_Equip_000B4F02);
void Ss_Actor_Equip_000B59FB(LsActor* actor, LsActor* weapon, s32 right, s32 a4, s32 a5);
PON_REF(0x000B59FB, &Ss_Actor_Equip_000B59FB);
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=void stub=0x0002B8CA:{0x40800000|0}
// PON_TEST: poke=0x40000194:{-1|0} poke=0x40000244:0x40900000 poke=0x4F000520:{0|0x40A00000} poke=0x4F000278:0x40B00000
// PON_TEST: poke=0x40B005D4:{0|0xFFFFFFFF|0x02100085}
PON_FUNC(0x0002B934) void LsActor::Fn_0002B934(LsActor* target, bool take) {
    Ss_Actor_Fn_000B64FA(this, target, take);
    if (!take)
        return;
    LsActor* weapon = target;
    if (target->m_094 == -1)
        weapon = Ss_FindWeapon_0002B8CA(target->cls->id, 0);
    m_434 = 1;
    if (rightWeapon != NULL)
        Ss_Actor_Fn_000B58D2(this, 0);
    Ss_Actor_Equip_000B4F02(this, weapon, 1);
    Ss_Actor_Equip_000B59FB(this, weapon, 1, 1, -1);
    ai->m_flags5D4 &= 0xFDEFFF7A;
    ai->m_flags5D4 |= 0x100000;
}

// A weapon fires one projectile at `at` along `m` jittered by the stats'
// spread (thiscall; the second argument is not used).
// PON_FIXTURE fire: poke=0x4F00053C:0x40800000 poke=0x40800128:0x40900000 poke=0x40900084:{4|-3|0}
// PON_FIXTURE fire: execute=0x0002AD8B stub=0x0004BDBB:{5|40000} stub=0x00044F93:0x40A00000 stub=0x000B2128:0x40B00000
// PON_FIXTURE fire: poke=0x002EEC5C:0x40C00000 poke=0x40C002B0:{0x3F800000|0x3F000000} poke=0x002EECA4:0x3F800000
// PON_FIXTURE fire: poke=0x002EEC54:0x40D00000 poke=0x40D00144:{0|0x40E00000} poke=0x40E00178:{0|0x40F00000}
// PON_FIXTURE fire: poke=0x40F005D4:{0|0x100} poke=0x40B00438:{0|0x41000000} poke=0x4F000244:0x41100000 poke=0x4110002C:9
// PON_FIXTURE fire: deref=0x000B2128:3:64
// PON_TEST: conv=thiscall args=int,int,ptr,ptr ret=ptr seeds=128 use=fire
PON_FUNC(0x0002B9C1) LsActor* __thiscall Ss_Weapon_Fire_0002B9C1(LsActor* weapon, s32 type, s32, const Vec3* at,
                                                               const Mat4* m) {
    f32 spread = (f32)weapon->weaponFX->stats->spread;
    Mat4 jittered;
    Ss_JitterMatrix(&jittered, m, spread, spread, spread);
    LsZone* zone = Ss_TraceSegment_00044F93(&weapon->m_0D8, at, weapon->zone, 0);
    LsActor* shot = Ss_SpawnProjectile_000B2128(weapon, type, zone->number, &jittered, 0, 0, 0);
    shot->weapon = weapon;
    f32 step = g_lsViewport_002EEC5C->m_2B0 / g_ssFrameRate_002EECA4;
    LsActor* player = g_lsGame_002EEC54->player;
    u8 plain = 0;
    if (player != NULL && player->ai != NULL && (player->ai->m_flags5D4 & 0x100))
        plain++;
    if (step != 1.0f)
        plain = 1;
    if (!plain)
        shot->m_flags8C |= 0x100;
    Ss_TagProjectile(weapon, shot);
    return shot;
}

// Spawns character record `record` in `zone` at `pos` (by value); unless
// `keep`, gives it the id +0x14C and starts its first animation.
// PON_TEST: args=int,int,int,float,float,float,{0|1|0x100},int ret=ptr stub=0x000B2155:0x40800000
PON_FUNC(0x0002BAD1) LsActor* Ss_Spawn_0002BAD1(s32 record, s32 zone, s32 id, Vec3 pos, u8 keep, s32 a8) {
    LsActor* actor = Actor_Spawn_000B2155(record, zone, &pos, 0, 0, 0, a8, 0);
    if (!keep) {
        actor->m_14C = id;
        Actor_Fn_000AC56D(actor, 1, 1);
    }
    return actor;
}

// Positions a particle emitter: attached (mode 1), absolute (2) or as an offset.
void __thiscall Ss_Emitter_SetPosAttached_0012FF28(void* emitter, const Vec3* pos, s32 a);
PON_REF(0x0012FF28, &Ss_Emitter_SetPosAttached_0012FF28);
void __thiscall Ss_Emitter_SetPos_00130131(void* emitter, const Vec3* pos, s32 a);
PON_REF(0x00130131, &Ss_Emitter_SetPos_00130131);
void __thiscall Ss_Emitter_SetPosOffset_0012FE9E(void* emitter, const Vec3* pos);
PON_REF(0x0012FE9E, &Ss_Emitter_SetPosOffset_0012FE9E);
// PON_TEST: args={0|0x40000100},ptr,{0|1|2|3} ret=void
PON_FUNC(0x0002BB14) void Ss_SetEmitterPos_0002BB14(void* emitter, const Vec3* pos, s32 mode) {
    if (emitter == NULL)
        return;
    if (mode == 1)
        Ss_Emitter_SetPosAttached_0012FF28(emitter, pos, 0);
    else if (mode == 2)
        Ss_Emitter_SetPos_00130131(emitter, pos, 0);
    else
        Ss_Emitter_SetPosOffset_0012FE9E(emitter, pos);
}

// Whether the actor faces the trigger (thiscall): its forward vector turned
// by the AI's +0x65C (degrees, sin / cos) against the trigger's direction,
// a dot product of at least 0.8 (true for NaN too).
extern "C" double sin(double x);   // CRT 0x001FA0A4
extern "C" double cos(double x);   // CRT 0x001F9FF4
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128 poke=0x4F000278:{0x40800000|0x40800000|0}
// PON_TEST: poke=0x4080065C:{0|0x42B40000|0xC3340000|0x41F00000} poke=0x4F000160:{0|0x3F800000|0xBF3504F3}
// PON_TEST: poke=0x4F000164:{0|0x3F000000} poke=0x4F000168:{0xBF800000|0|0x3F3504F3}
// PON_TEST: poke=0x40000148:{0|0x3F800000|0xBF800000} poke=0x4000014C:0 poke=0x40000150:{0x3F800000|0|0x7FC00000}
// PON_TEST: stub=0x001FA0A4:f{0|1|-1|0.5} stub=0x001F9FF4:f{1|0|-0.5|0.866}
PON_FUNC(0x0002BB4C) u8 __thiscall Ss_Actor_FacesTrigger_0002BB4C(LsActor* actor, const LsTrigger* trigger) {
    if (actor->ai == NULL)
        return 0;
    f32 vx = 0.0f - actor->matrix[8];
    f32 vz = 0.0f - actor->matrix[10];
    f32 vy = 0.0f - actor->matrix[9];
    f32 angle = actor->ai->m_65C * -0.0055555556900799274f * 3.1415927410125732f;
    f32 s = (f32)sin((f64)angle);
    f32 c = (f32)cos((f64)angle);
    f32 x = s * vz + c * vx;
    f32 z = c * vz - vx * s;
    f32 dot = trigger->dir.z * z + trigger->dir.y * vy + trigger->dir.x * x;
    return !(0.8f > dot);
}

// Whether the level is 14.1.
// PON_TEST: ret=bool poke=0x002EEC54:0x40000000 poke=0x40000120:{14|13} poke=0x40000124:{1|0}
PON_FUNC(0x0002BC39) u8 Ss_IsLevel14_1_0002BC39() {
    return g_lsGame_002EEC54->level == 14 && g_lsGame_002EEC54->loadpoint == 1;
}

void Ss_Pad1_Rumble_0003A682(s32 motor, f32 strength, s32 frames, s32 fade, s32 slot);   // Pad.cpp
PON_REF(0x0003A682, &Ss_Pad1_Rumble_0003A682);
void Ss_Pad2_Rumble_0003A725(s32 motor, f32 strength, s32 frames, s32 fade, s32 slot);
PON_REF(0x0003A725, &Ss_Pad2_Rumble_0003A725);
// PON_TEST: args=int,float,int,int,int ret=void
PON_FUNC(0x0002BC56) void Ss_Rumble1_0002BC56(s32 motor, f32 strength, s32 frames, s32 fade, s32 slot) {
    Ss_Pad1_Rumble_0003A682(motor, strength, frames, fade, slot);
}
// PON_TEST: args=int,float,int,int,int ret=void
PON_FUNC(0x0002BC76) void Ss_Rumble2_0002BC76(s32 motor, f32 strength, s32 frames, s32 fade, s32 slot) {
    Ss_Pad2_Rumble_0003A725(motor, strength, frames, fade, slot);
}

// Restarts the level (17.0 restarts at 17.4, 17.3 at 17.2).
// PON_TEST: ret=void poke=0x002EEC54:0x40000000 poke=0x40000120:{17|16} poke=0x40000124:{0|3|1}
PON_FUNC(0x0002BC96) void Ss_RestartLevel_0002BC96() {
    s32 level = g_lsGame_002EEC54->level;
    if (level == 0x11 && g_lsGame_002EEC54->loadpoint == 0) {
        Ss_Pads_StopRumble_0003AC87();
        Ss_ScheduleLoadLevel_001383B3(level, 4, 0, 0);
    } else if (level == 0x11 && g_lsGame_002EEC54->loadpoint == 3) {
        Ss_Pads_StopRumble_0003AC87();
        Ss_ScheduleLoadLevel_001383B3(0x11, 2, 0, 0);
    } else {
        s32 index = g_lsGame_002EEC54->loadpoint;
        Ss_Pads_StopRumble_0003AC87();
        Ss_ScheduleLoadLevel_001383B3(level, index, 0, 0);
    }
}

// ==== menu events ====================================================================================
extern s32 g_ssDifficulty_002EF598;    // MainScript.cpp's g_msDifficulty_002EF598
PON_REF(0x002EF598, &g_ssDifficulty_002EF598);
extern s32 g_ssDifficulty2_002EFCF8;   // set with it (hypothesis: the chosen difficulty)
PON_REF(0x002EFCF8, &g_ssDifficulty2_002EFCF8);
void __thiscall Ss_ChoicePrompt_Close_000F8760(void* overlay);   // Overlays.cpp's CChoicePromptOverlay::Close
PON_REF(0x000F8760, &Ss_ChoicePrompt_Close_000F8760);
void* Ss_LouieManager_ShowFile_00145B7C(s32 id, s32 subId);
PON_REF(0x00145B7C, &Ss_LouieManager_ShowFile_00145B7C);

// The game's answer to a menu event: 2-4 a new game at difficulty 0-2 (level
// 4.0), 5 level 3.0 (the player object's +0x3C counts it once), 7 / 8 the
// viewport's +0x4C0 (8: then level 10.2), 9 / 11 close the prompt and show
// Louie file 0x12, 10 / 13 / 14 / 16 / 17 restart the level, 15 level 19.2.
// PON_TEST: args={1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18},ptr ret=void seeds=128
// PON_TEST: poke=0x002CF220:0x40800000 poke=0x4080003C:{0|1} poke=0x002EEC5C:0x40900000
PON_FUNC(0x0002BCF4) void Game_OnMenuEvent_0002BCF4(s32 event, void* prompt) {
    switch (event) {
    case 2:
        g_ssDifficulty_002EF598 = 0;
        g_ssDifficulty2_002EFCF8 = 0;
        Ss_ScheduleLoadLevel_001383B3(4, 0, 1, 1);
        break;
    case 3:
        g_ssDifficulty_002EF598 = 1;
        g_ssDifficulty2_002EFCF8 = 1;
        Ss_ScheduleLoadLevel_001383B3(4, 0, 1, 1);
        break;
    case 4:
        g_ssDifficulty_002EF598 = 2;
        g_ssDifficulty2_002EFCF8 = 2;
        Ss_ScheduleLoadLevel_001383B3(4, 0, 1, 1);
        break;
    case 5:
        if (g_lsPlayer_002CF220->m_3C == 0)
            g_lsPlayer_002CF220->m_3C++;
        Ss_ScheduleLoadLevel_001383B3(3, 0, 1, 0);
        break;
    case 7:
        g_lsViewport_002EEC5C->m_4C0 = 0x18;
        break;
    case 8:
        g_lsViewport_002EEC5C->m_4C0 = 3;
        Ss_ScheduleLoadLevel_001383B3(10, 2, 0, 0);
        break;
    case 9:
    case 11:
        Ss_ChoicePrompt_Close_000F8760(prompt);
        Ss_LouieManager_ShowFile_00145B7C(0x12, 0);
        break;
    case 10:
    case 13:
    case 14:
    case 16:
    case 17:
        Ss_RestartLevel_0002BC96();
        break;
    case 15:
        Ss_Pads_StopRumble_0003AC87();
        Ss_ScheduleLoadLevel_001383B3(0x13, 2, 0, 0);
        break;
    }
}

// ==== NoisePilot3 CSleeper singleton (template instances placed here) =================================
#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"

extern "C" void CSleeper_Ctor_000F03E8();
PON_REF(0x000F03E8, &CSleeper_Ctor_000F03E8);
extern "C" void CSingleton_Sleeper_Dtor_000F03FA();
PON_REF(0x000F03FA, &CSingleton_Sleeper_Dtor_000F03FA);
void __thiscall Ss_CSingleton_Sleeper_Dtor_000F03FA(void* self);
PON_REF(0x000F03FA, &Ss_CSingleton_Sleeper_Dtor_000F03FA);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x002EB6A4, &CSingleton<CSleeper>::s_instance);

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x0002BDF8) void NP3New<CSleeper>(CSleeper*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CSleeper_Ctor_000F03E8, (void*)&CSingleton_Sleeper_Dtor_000F03FA);
}

// Slot 0 of the CSleeper vftable (0x0029B944): MSVC's vector deleting
// destructor (CSleeper has no destructor of its own: ~CSingleton<CSleeper>).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0029B944
PON_FUNC(0x0002BE96) void* __thiscall CSleeper_VectorDeletingDestructor_0002BE96(CSleeper* self, u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(CSleeper), *cookie, (void*)&CSingleton_Sleeper_Dtor_000F03FA);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    Ss_CSingleton_Sleeper_Dtor_000F03FA(self);
    if (flags & 1)
        CHeapBase::operator delete(self);
    return self;
}

// Preloads character record `id` (waits until 0x0002B523 says it is in)
// unless 0x002EEC64 is set; returns true.
// PON_TEST: args=int ret=bool poke=0x002EEC64:{0|1} stub=0x0002B523:{1|0|1}
PON_FUNC(0x0002BEE1) u8 Script_LoadResource_0002BEE1(s32 id) {
    if (g_lsNoPreload_002EEC64 == 0) {
        while (!Ss_ResourceReady_0002B523(id)) {
        }
    }
    return 1;
}

// PON_TEST: ret=int poke=0x002EB6A4:{0|0x40000100}
template <> PON_FUNC(0x0002BEFB) BOOL CSingleton<CSleeper>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// Fades the audio engine out over 30 sleeps of 33.3 ms (0x000CEFF0(1, 1) each)
// after 0x000CC42C; returns true.
class CNP3;
PON_REF(0x00022E10, &CSingleton<CNP3>::create);
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
void __thiscall Ss_NP3_Fn_000CC42C(CNP3* np3);
PON_REF(0x000CC42C, &Ss_NP3_Fn_000CC42C);
void __thiscall Ss_NP3_Fn_000CEFF0(CNP3* np3, f32 a, f32 b);
PON_REF(0x000CEFF0, &Ss_NP3_Fn_000CEFF0);
PON_REF(0x000F0405, &CSleeper::sleep);
// PON_TEST: ret=int poke=0x002EA6D8:0x40000100 poke=0x002EB6A4:0x40100100
PON_FUNC(0x0002BF16) s32 Ss_FadeAudio_0002BF16() {
    Ss_Pads_StopRumble_0003AC87();
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    CSingleton<CSleeper>::create();
    CSleeper* sleeper = CSingleton<CSleeper>::s_instance;
    Ss_NP3_Fn_000CC42C(np3);
    for (s32 i = 30; i != 0; i--) {
        Ss_NP3_Fn_000CEFF0(np3, 1.0f, 1.0f);
        sleeper->sleep(0x8234);
    }
    return 1;
}

// ==== level change ===================================================================================
extern s32 g_ssLoadMode_002EED48;      // non-zero: a saved game is being loaded (hypothesis)
PON_REF(0x002EED48, &g_ssLoadMode_002EED48);
extern s32 g_ssNextLevel_002EED4C;     // the scheduled level (-1: none)
PON_REF(0x002EED4C, &g_ssNextLevel_002EED4C);
extern s32 g_ssNextIndex_002EED50;     // its load point
PON_REF(0x002EED50, &g_ssNextIndex_002EED50);
extern void (*g_ssLevelChangeCb_002EFB3C)(s32 a);
PON_REF(0x002EFB3C, &g_ssLevelChangeCb_002EFB3C);
extern void (*g_ssPlatformCb_002EFB40)(s32 a);   // MainScript.cpp's g_msPlatformCallback_002EFB40
PON_REF(0x002EFB40, &g_ssPlatformCb_002EFB40);
void __thiscall Ss_Loader_Fn_0014FC0E(void* loader);
PON_REF(0x0014FC0E, &Ss_Loader_Fn_0014FC0E);
void SX2UnloadLevel_000442BF(s32 a);
PON_REF(0x000442BF, &SX2UnloadLevel_000442BF);
void SX2Game_ResumeFrame_00043F53(s32 a1, s32 a2);
PON_REF(0x00043F53, &SX2Game_ResumeFrame_00043F53);
void Ss_Fn_00155A97(s32 a);
PON_REF(0x00155A97, &Ss_Fn_00155A97);

// Performs a scheduled level change (thiscall on the main script's actor):
// fades the audio, unloads the level (or hands over to the pack loader) and
// makes the scheduled level the current one; for a loaded saved game only
// the level is switched. False when no level is scheduled.
// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x002EED4C:{-1|3|5} poke=0x002EED50:{2|0} poke=0x002EED48:{0|0|1}
// PON_TEST: poke=0x002EFB3C:{0|0x00023ECD} poke=0x002EFB40:{0|0x00023ECD} poke=0x002EEC54:0x40800000
// PON_TEST: poke=0x002EEC64:{0|1|1} poke=0x0030FDE8:{0x40900000|0} poke=0x002EF594:0x40A00000 poke=0x40A00314:{0|4}
// PON_TEST: stub=0x0002BF16:1
PON_FUNC(0x0002BF68) u8 __thiscall Ms_Actor_Fn_0002BF68(LsActor*, LsGame* game) {
    if (g_ssNextLevel_002EED4C < 0)
        return 0;
    if (g_ssLoadMode_002EED48 == 0) {
        if (g_ssLevelChangeCb_002EFB3C != NULL)
            g_ssLevelChangeCb_002EFB3C(1);
        g_lsGame_002EEC54->m_000[1] |= 0x20;
        Ss_FadeAudio_0002BF16();
        if (g_lsNoPreload_002EEC64 != 0 && g_ssLoader_0030FDE8 != NULL) {
            Ss_Loader_Fn_0014FC0E(g_ssLoader_0030FDE8);
            return 1;
        }
        SX2UnloadLevel_000442BF(1);
        SX2Game_ResumeFrame_00043F53(0, 0);
        game->clock = 0;
        game->m_008 = 0.0f;
        game->loadpoint = g_ssNextIndex_002EED50;
        game->level = g_ssNextLevel_002EED4C;
        g_ssNextLevel_002EED4C = -1;
        g_ssNextIndex_002EED50 = -1;
        return 1;
    }
    SX2Game_ResumeFrame_00043F53(0, 0);
    game->loadpoint = g_ssNextIndex_002EED50;
    game->level = g_ssNextLevel_002EED4C;
    g_ssNextLevel_002EED4C = -1;
    g_ssNextIndex_002EED50 = -1;
    Ss_Fn_00155A97(g_lsDebug_002EF594->m_314 == 4 ? 0xB : 1);
    if (g_ssPlatformCb_002EFB40 != NULL)
        g_ssPlatformCb_002EFB40(0);
    return 1;
}

// ==== bullet attractors ==============================================================================
// The vector from the closest point of a ray (a matrix: position row +0x30,
// direction (-x, y, -z) of row 2 times `scale`, 0..1 along it) to the
// trigger's position; returns its length (ST0).
// PON_FIXTURE seg: poke=0x40000120:{0x3F800000|0|0x3F3504F3} poke=0x40000124:{0|0x3F800000|0x3E99999A}
// PON_FIXTURE seg: poke=0x40000128:{0|0x3F800000|0xBF3504F3} poke=0x40000130:{0|0x42C80000} poke=0x40000134:0x41200000
// PON_FIXTURE seg: poke=0x40000138:{0|0xC2480000} poke=0x40100138:{0x42C80000|0|0x3F99999A} poke=0x4010013C:{0x41200000|0x7FC00000}
// PON_FIXTURE seg: poke=0x40100140:{0xC2C80000|0x44FA0000}
// PON_TEST: args=ptr,ptr,{0x42C80000|0x3F800000|0},ptr ret=double use=seg stub=0x00019E36:f{0|5|123.25}
// PON_TEST: deref=0x00019E36:ecx:12
PON_FUNC(0x0002C067) x87 Ss_RayToTrigger_0002C067(const Mat4* ray, const LsTrigger* trigger, f32 scale, Vec3* out) {
    f32 dz = 0.0f - ray->m[10] * scale;
    f32 tx = trigger->pos.x;
    f32 tz = trigger->pos.z;
    f32 px = ray->m[12];
    f32 ty = trigger->pos.y;
    f32 dx = 0.0f - ray->m[8] * scale;
    f32 dy = ray->m[9] * scale;
    f32 py = ray->m[13];
    f32 pz = ray->m[14];
    f32 num = (tz - pz) * dz + (ty - py) * dy + (tx - px) * dx;
    f32 den = dz * dz + dy * dy + dx * dx;
    f32 t = num / den;
    if (0.0f > t)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    f32 cx = dx * t + px;
    f32 cy = dy * t + py;
    f32 cz = dz * t + pz;
    Vec3 v;
    v.x = tx - cx;
    v.y = ty - cy;
    v.z = tz - cz;
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    return Vec3_Length_00019E36(&v);
}

// A list of bullet attractor triggers ("bulletAttractor" nodes of 8 bytes).
struct SsAttractorNode {
    LsTrigger* trigger;          // 0x00
    SsAttractorNode* next;       // 0x04
};
struct SsAttractorList {
    SsAttractorNode* head;       // 0x00
    s32 count;                   // 0x04

    SsAttractorList();
    void Clear();
    u8 Add(LsTrigger* trigger);
    u8 FindNearest(Vec3* pos, Vec3* dir, const Mat4* ray, f32 scale);
};
extern void (*g_ssPfnFree_002EFB0C)(void* p);
PON_REF(0x002EFB0C, &g_ssPfnFree_002EFB0C);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0002C194) SsAttractorList::SsAttractorList() {
    head = NULL;
    count = 0;
}

// Frees the nodes from the last one (the head pointer itself is left as it was).
// PON_FIXTURE al: poke=0x4F000100:0x40800000 poke=0x4F000104:{0|1|2|3} poke=0x40800004:{0|0x40900000}
// PON_FIXTURE al: poke=0x40900004:{0|0x40A00000} poke=0x40A00004:0 poke=0x002EFB0C:0x00023ECD
// PON_TEST: conv=thiscall ret=void use=al
PON_FUNC(0x0002C19E) void SsAttractorList::Clear() {
    while (count != 0) {
        SsAttractorNode* first = head;
        SsAttractorNode* node = first;
        SsAttractorNode* prev = NULL;
        bool freed = false;
        for (s32 i = 0; i < count; i++) {
            if (i != 0) {
                prev = node;
                node = node->next;
            } else {
                prev = NULL;
            }
            if (node->next == NULL) {
                if (prev != NULL) {
                    g_ssPfnFree_002EFB0C(node);
                    prev->next = NULL;
                } else {
                    g_ssPfnFree_002EFB0C(first);
                }
                count--;
                freed = true;
                break;
            }
        }
        (void)freed;
    }
}

// Appends a trigger; false when the list ends early.
// PON_TEST: conv=thiscall args=ptr ret=bool use=al poke=0x4F000100:{0|0x40800000} poke=0x002EFB00:0x00046AC8
// PON_TEST: stub=0x00046AC8:0x40B00000
PON_FUNC(0x0002C1FA) u8 SsAttractorList::Add(LsTrigger* trigger) {
    if (count == 0 && head == NULL) {
        head = (SsAttractorNode*)g_pfnAlloc(8, "bulletAttractor");
        head->trigger = trigger;
        head->next = NULL;
        count++;
        return 1;
    }
    SsAttractorNode* node = head;
    for (s32 i = 0; i < count - 1; i++) {
        node = node->next;
        if (node == NULL)
            return 0;
    }
    node->next = (SsAttractorNode*)g_pfnAlloc(8, "bulletAttractor");
    node->next->trigger = trigger;
    node->next->next = NULL;
    count++;
    return 1;
}

// The attractor nearest to the ray within its radius (+0x54; the unrounded
// distance) and closer than any before (1e8 at first): its position and the
// vector to it. False when none qualifies.
// PON_FIXTURE fn: poke=0x4F000100:0x40800000 poke=0x4F000104:{0|1|2} poke=0x40800000:0x40900000 poke=0x40800004:0x40A00000
// PON_FIXTURE fn: poke=0x40A00000:0x40B00000 poke=0x40900054:{0x42C80000|0x41200000} poke=0x40B00054:{0x447A0000|0x40A00000}
// PON_FIXTURE fn: stub=0x0002C067:f{5|50|100|100.000001|99.9999999|1e9|nan} out=0x0002C067:3:float
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float ret=bool seeds=128 use=fn
PON_FUNC(0x0002C273) u8 SsAttractorList::FindNearest(Vec3* pos, Vec3* dir, const Mat4* ray, f32 scale) {
    f32 best = 100000000.0f;
    u8 found = 0;
    SsAttractorNode* node = NULL;
    for (s32 i = 0; i < count; i++) {
        node = node != NULL ? node->next : head;
        LsTrigger* t = node->trigger;
        Vec3 v;
        x87 len = Ss_RayToTrigger_0002C067(ray, t, scale, &v);
        f32 d = (f32)len;
        if ((x87)t->radius > len && best > d) {
            pos->x = t->pos.x;
            pos->y = t->pos.y;
            pos->z = t->pos.z;
            dir->x = v.x;
            dir->y = v.y;
            dir->z = v.z;
            best = d;
            found = 1;
        }
    }
    return found;
}

// Collects the bullet attractor triggers (kind 0x27) of `zone` (flag 0x80) and
// of the zone where the ray from the source's +0xC0 along its +0x20 direction
// (scaled, as (-x, y, -z)) ends.
struct SsRaySource {
    u8 m_00[0x20];
    Vec3 dir;                    // 0x20
    u8 m_2C[0xC0 - 0x2C];
    Vec3 pos;                    // 0xC0
};
// PON_FIXTURE ga: poke=0x400001E8:{0|0x80} poke=0x40000134:{0|2} poke=0x4000016C:0x40800000
// PON_FIXTURE ga: poke=0x40800064:{0x27|5} poke=0x408000EC:{0x27|0x23} stub=0x00044F93:{0x40000100|0x40900000}
// PON_FIXTURE ga: poke=0x409000E8:{0x80|0} poke=0x40900034:{1|0} poke=0x4090006C:0x40A00000 poke=0x40A00064:0x27
// PON_FIXTURE ga: deref=0x00044F93:0:12 deref=0x00044F93:1:12
// PON_TEST: args=ptr,ptr,ptr,float ret=void seeds=128 use=ga
PON_FUNC(0x0002C701) void Ss_GatherAttractors_0002C701(LsZone* zone, const SsRaySource* src, SsAttractorList* list,
                                                       f32 scale) {
    if (zone->m_E8 & 0x80) {
        for (s32 i = 0; i < zone->numTriggers; i++) {
            LsTrigger* t = &zone->triggers[i];
            if (t->kind == 0x27)
                list->Add(t);
        }
    }
    Vec3 from;
    Vec3 to;
    from.x = src->pos.x;
    to.x = from.x - src->dir.x * scale;
    from.y = src->pos.y;
    to.y = src->dir.y * scale + from.y;
    from.z = src->pos.z;
    to.z = from.z - src->dir.z * scale;
    LsZone* end = Ss_TraceSegment_00044F93(&from, &to, zone, 0);
    if (end != zone && (end->m_E8 & 0x80)) {
        for (s32 i = 0; i < end->numTriggers; i++) {
            LsTrigger* t = &end->triggers[i];
            if (t->kind == 0x27)
                list->Add(t);
        }
    }
}

// ==== camera track triggers ==========================================================================
// PON_TEST: conv=thiscall ret=ptr poke=0x002EEC54:0x40000000 poke=0x40000144:0x40100000
PON_FUNC(0x0002C341) ScriptCamTrackList::ScriptCamTrackList() {
    head = NULL;
    count = 0;
    zone = g_lsGame_002EEC54->player->zone;
    heading = 5000.0f;
    path = NULL;
    active = 0;
    m_0C = 0;
    m_1C = 0;
    m_20 = 0;
    m_24 = 0;
}

// Frees the nodes from the last one (as SsAttractorList::Clear); clears +0x0C first.
// PON_FIXTURE tl: poke=0x4F000100:0x40800000 poke=0x4F000104:{0|1|2|3} poke=0x40800004:{0|0x40900000}
// PON_FIXTURE tl: poke=0x40900004:{0|0x40A00000} poke=0x40A00004:0 poke=0x002EFB0C:0x00023ECD
// PON_TEST: conv=thiscall ret=void use=tl
PON_FUNC(0x0002C37F) void ScriptCamTrackList::Clear_0002C37F() {
    m_0C = 0;
    while (count != 0) {
        ScriptTriggerNode* first = head;
        ScriptTriggerNode* node = first;
        ScriptTriggerNode* prev = NULL;
        for (s32 i = 0; i < count; i++) {
            if (i != 0) {
                prev = node;
                node = node->next;
            } else {
                prev = NULL;
            }
            if (node->next == NULL) {
                if (prev != NULL) {
                    g_ssPfnFree_002EFB0C(node);
                    prev->next = NULL;
                } else {
                    g_ssPfnFree_002EFB0C(first);
                }
                count--;
                break;
            }
        }
    }
}

// Appends a camera track trigger ("cameraTrackTrigger"); false when the list ends early.
// PON_TEST: conv=thiscall args=ptr ret=bool use=tl poke=0x4F000100:{0|0x40800000} poke=0x002EFB00:0x00046AC8
// PON_TEST: stub=0x00046AC8:0x40B00000
PON_FUNC(0x0002C3DF) u8 ScriptCamTrackList::Add_0002C3DF(LsTrigger* trigger) {
    if (count == 0 && head == NULL) {
        head = (ScriptTriggerNode*)g_pfnAlloc(8, "cameraTrackTrigger");
        head->trigger = trigger;
        head->next = NULL;
        count++;
        return 1;
    }
    ScriptTriggerNode* node = head;
    for (s32 i = 0; i < count - 1; i++) {
        node = node->next;
        if (node == NULL)
            return 0;
    }
    node->next = (ScriptTriggerNode*)g_pfnAlloc(8, "cameraTrackTrigger");
    node->next->trigger = trigger;
    node->next->next = NULL;
    count++;
    return 1;
}

// The track camera (2) of the fired camera track triggers (thiscall): a fired
// trigger (+0x30 bit 6) starts the camera on its path (object 0 of the
// trigger, a camera path of the level) for `actor` (NULL: the player) unless
// it already ran (+0x31 bit 5: until the pad / 0x002EED68 says otherwise);
// a trigger without +0x2C ends it as soon as the pad moves (0x002EED80 /
// 0x002EED84) or 0x002EED6B bits 6/7 are set. False (and the camera
// released) when no trigger is active.
void* __thiscall Ss_Cam_GetActor_00038C8C(void* camera);
PON_REF(0x00038C8C, &Ss_Cam_GetActor_00038C8C);
void __thiscall Ss_Cam_SetActor_0003A379(void* camera, LsActor* actor);
PON_REF(0x0003A379, &Ss_Cam_SetActor_0003A379);
void __thiscall Ss_Cam_SetTrigger_000BB86C(void* camera, LsTrigger* trigger);   // a folded function (also SX3Critter slot 3)
PON_REF(0x000BB86C, &Ss_Cam_SetTrigger_000BB86C);
void __thiscall Ss_Cam_Release_00039233(void* camera, s32 frames);
PON_REF(0x00039233, &Ss_Cam_Release_00039233);
x87 __thiscall Ss_Mat4_HeadingXDegrees_000680A4(const void* m);
PON_REF(0x000680A4, &Ss_Mat4_HeadingXDegrees_000680A4);
extern u32 g_ssPadFlags_002EED68;       // MainScript.cpp's g_msGameFlags_002EED68
PON_REF(0x002EED68, &g_ssPadFlags_002EED68);
extern f32 g_ssPadX_002EED80;
PON_REF(0x002EED80, &g_ssPadX_002EED80);
extern f32 g_ssPadY_002EED84;
PON_REF(0x002EED84, &g_ssPadY_002EED84);
static inline void* Ss_TrackCamera(bool create) {
    return ((LsCamBlender*)g_lsViewport_002EEC5C->blender)->FindCamera(2, create, 1.0f);
}
static inline u32& Ss_TriggerFlags(LsTrigger* t) {
    return *(u32*)&t->m_flags30;
}
// PON_FIXTURE tu: stub=0x00054C97:{0|0x40800000|0x40800000} stub=0x00038C8C:{0x40000100|0x40000100|0} poke=0x002EEC54:0x40100000
// PON_FIXTURE tu: poke=0x40100244:{0x40200000|0x40200000|0} poke=0x002EEC5C:0x40300000 poke=0x40300278:{1|1|1|0}
// PON_FIXTURE tu: poke=0x403002AC:{0x40400000|0x40400000|0} poke=0x4F000100:{0x40500000|0x40500000|0}
// PON_FIXTURE tu: poke=0x4F000104:{1|2|2|-1|0} poke=0x4F000108:{0|0|0x40A00000} poke=0x4F00010C:{0|0|0|1}
// PON_FIXTURE tu: poke=0x4F000118:{0x459C4000|0x459C4000|0x3F800000} poke=0x4010023C:0x40600000
// PON_FIXTURE tu: poke=0x406000A0:0x40A00000 poke=0x40500000:0x40700000 poke=0x40500004:{0|0x40800100}
// PON_FIXTURE tu: poke=0x40800100:0x40900000 poke=0x4070007C:0x40B00000 poke=0x40B00000:0 poke=0x4090007C:0x40B00000
// PON_FIXTURE tu: poke=0x40700030:{0x40|0x40|0x2040|0|0x2000} poke=0x40900030:{0x40|0x2040|0} poke=0x4070002C:{0|0|1}
// PON_FIXTURE tu: poke=0x4090002C:{0|1} poke=0x002EED68:{0|1|1|0xC0000000} poke=0x002EED80:{0|0|0|0x3F800000}
// PON_FIXTURE tu: poke=0x002EED84:{0|0x40000000|0xBF800000} stub=0x000680A4:f{10|-45.5}
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0} ret=bool seeds=1024 use=tu
PON_FUNC(0x0002C458) u8 ScriptCamTrackList::Update_0002C458(LsActor* actor) {
    void* cam = Ss_TrackCamera(false);
    if (cam != NULL && Ss_Cam_GetActor_00038C8C(cam) != actor)
        return 0;
    ScriptCamTrackList* self = this;
    __asm__("" : "+r"(self));
    if (self == NULL)
        return 0;
    LsGame* g = g_lsGame_002EEC54;
    if (actor == NULL && (g == NULL || g->player == NULL))
        return 0;
    if (*(s32*)&g_lsViewport_002EEC5C->camera[0x278 - 0x234] == 0)
        return 0;
    ScriptTriggerNode* node = head;
    if (node == NULL || count == 0 || g == NULL || g->map == NULL || g->map->cameraPaths == NULL)
        return 0;
    u8 running = 0;
    if (count > 0) {
        for (s32 i = 0; i < count; i++) {
            LsTrigger* t = node->trigger;
            void* p = g->map->cameraPaths + t->objects[0] * 0xE0;
            u32 flags = Ss_TriggerFlags(t);
            if (flags & 0x40) {
                if (m_0C) {
                    void* c = Ss_TrackCamera(false);
                    if (c != NULL)
                        Ss_Cam_Release_00039233(c, -1);
                    m_0C = 0;
                    active = 0;
                    t->m_flags31 |= 0x20;
                    return 0;
                }
                if (!(flags & 0x2000)) {
                    if (path != p) {
                        if (heading == 5000.0f && g_lsViewport_002EEC5C->blender != NULL)
                            heading = (f32)(Ss_Mat4_HeadingXDegrees_000680A4((u8*)g_lsViewport_002EEC5C->blender + 8) +
                                            (x87)180.0f);
                        path = p;
                    }
                    void* c = Ss_TrackCamera(true);
                    if (actor != NULL)
                        Ss_Cam_SetActor_0003A379(c, actor);
                    if (c != NULL) {
                        Ss_Cam_SetTrigger_000BB86C(c, t);
                        active = 1;
                        if (t->m_2C == 0 && (g_ssPadX_002EED80 != 0.0f || g_ssPadY_002EED84 != 0.0f ||
                                             (g_ssPadFlags_002EED68 & 0xC0000000))) {
                            Ss_Cam_Release_00039233(c, -1);
                            active = 0;
                            Ss_TriggerFlags(t) |= 0x2000;
                            return 0;
                        }
                    }
                    running = 1;
                    g = g_lsGame_002EEC54;
                } else {
                    running = 1;
                    if ((g_ssPadFlags_002EED68 & 0xF) && g_ssPadX_002EED80 == 0.0f && g_ssPadY_002EED84 == 0.0f) {
                        Ss_TriggerFlags(t) = flags & ~0x2000u;
                        g = g_lsGame_002EEC54;
                    }
                }
            } else {
                Ss_TriggerFlags(t) = flags & ~0x2000u;
                g = g_lsGame_002EEC54;
            }
            if (node->next != NULL)
                node = node->next;
        }
        if (running)
            return running;
    }
    path = NULL;
    void* c = Ss_TrackCamera(false);
    if (c != NULL) {
        Ss_Cam_Release_00039233(c, 0x14);
        active = 0;
        running = 0;
    }
    return running;
}

// Rebuilds the list for the player's zone (flag 8): its camera track triggers
// (kind 0x23) with a camera ("Camera Track Trigger has no Camera attached, %s").
// PON_FIXTURE rb: poke=0x4F000100:{0|0x40800000} stub=0x0002C37F:0 stub=0x00054C97:{0|0x40900000}
// PON_FIXTURE rb: poke=0x002EEC54:0x40000000 poke=0x40000144:0x40100000 poke=0x401001A0:0x40200000
// PON_FIXTURE rb: poke=0x402000E8:{0|8} poke=0x40200034:{0|1|2} poke=0x4020006C:0x40300000
// PON_FIXTURE rb: poke=0x40300064:{0x23|5} poke=0x40300078:{0|1} poke=0x403000EC:0x23 poke=0x40300100:{1|0}
// PON_TEST: conv=thiscall ret=void use=rb
PON_FUNC(0x0002C7F0) void ScriptCamTrackList::Rebuild_0002C7F0() {
    if (head != NULL)
        Clear_0002C37F();
    void* c = Ss_TrackCamera(false);
    if (c != NULL)
        Ss_Cam_Release_00039233(c, 0x14);
    head = NULL;
    count = 0;
    zone = g_lsGame_002EEC54->player->zone;
    LsZone* z = g_lsGame_002EEC54->player->zone;
    active = 0;
    if (z->m_E8 & 8) {
        for (s32 i = 0; i < z->numTriggers; i++) {
            LsTrigger* t = &z->triggers[i];
            if (t->kind == 0x23) {
                if (t->numObjects != 0)
                    Add_0002C3DF(t);
                else
                    RimTrace("Camera Track Trigger has no Camera attached, %s", t);
            }
        }
    }
}

// rand() % n (0 for n == 0).
extern "C" int rand(void);
// PON_TEST: args={0|1|7|-5|100} ret=int stub=0x001F9A11:{0|5|32767|12345}
PON_FUNC(0x0002C89F) s32 Ss_RandomMod_0002C89F(s32 n) {
    if (n == 0)
        return 0;
    return rand() % n;
}

// ==== doors ==========================================================================================
// The door routine of a trigger (the path routines call it): with the fired
// trigger in front of the actor it starts a door animation (shoulder 0x34D /
// 0x14D0 with AI +0x5D5 bit 0, kicks 0x88C / 0xBC0 with actor +0xA0 bit 6, else
// pushes 0x884 / 0x886 / 0x1099 by `mode`) and returns 1; while one plays it
// opens the trigger's doors (0x0002AD25 with the door entry `doors`; the fifth
// argument is not used) at the animation's event, at double
// speed for shoulder and kick animations (returns 2 for kicks). -1 otherwise.
static inline bool Ss_IsAnim(LsActor* actor, s32 anim) {
    return Cs_Actor_Fn_0002B8B6(actor) == anim;
}
// PON_FIXTURE door: poke=0x40100278:0x40800000 poke=0x408005D4:{0|0|0|0x100|0x400} poke=0x40200100:0x40900000
// PON_FIXTURE door: poke=0x40900030:{0x40|0x40|0x40|0} poke=0x4020010C:0x40A00000 stub=0x0002B4E8:0x40B00000
// PON_FIXTURE door: poke=0x40B00050:{0|0|0x40000} stub=0x0002BB4C:{1|1|1|0}
// PON_FIXTURE door: stub=0x0002B8B6:{5|5|5|5|0x34D|0x882|0x883|0x14D0|0x88C|0x88D|0x88E|0xBC0|0xBC1|0xBC2|0x383|0x884|0x886|0x1099}
// PON_FIXTURE door: poke=0x401001A0:{0|0x1000|0x40|0x1040} poke=0x40000244:{0x40100100|0} poke=0x408006D4:0x40C00000
// PON_FIXTURE door: poke=0x40C00044:{0|2|2}
// PON_TEST: args=ptr,ptr,ptr,int,int,{0x3F800000|0x3FC00000|0x7FC00000},{0|1|2|3} ret=int seeds=512 use=door
PON_FUNC(0x0002C8B6) s32 Script_Fn_0002C8B6(LsGame* game, LsActor* actor, LsState* state, s32 doors, s32, f32 speed,
                                           s32 mode) {
    if (actor->ai->m_flags5D4 & 0x1404C00)
        return -1;
    LsTrigger* t = state->trigger;
    if (!(t->m_flags30 & 0x40))
        return -1;
    LsBgObject* obj = Script_TriggerObject_0002B4E8(state->zone, t, 0);
    state->object = obj;
    if (obj->flags & 0x40000) {
        actor->m_flagsA0 &= ~0x80000u;
        actor->m_flagsA0 &= ~0x1000u;
        return -1;
    }
    if (!Ss_Actor_FacesTrigger_0002BB4C(actor, state->trigger))
        return -1;
    Ss_Actor_Hint_0002A7DA(actor, 0x10);
    if (!(Ss_IsAnim(actor, 0x1099) || Ss_IsAnim(actor, 0x383) || Ss_IsAnim(actor, 0x884) || Ss_IsAnim(actor, 0x886) ||
          Ss_IsAnim(actor, 0x34D) || Ss_IsAnim(actor, 0x882) || Ss_IsAnim(actor, 0x883) || Ss_IsAnim(actor, 0x14D0) ||
          Ss_IsAnim(actor, 0x88C) || Ss_IsAnim(actor, 0x88D) || Ss_IsAnim(actor, 0x88E) || Ss_IsAnim(actor, 0xBC0) ||
          Ss_IsAnim(actor, 0xBC1) || Ss_IsAnim(actor, 0xBC2))) {
        u32 a0 = actor->m_flagsA0;
        if ((a0 & 0x1000) || actor != game->player) {
            if (actor->ai->m_flags5D4 & 0x100) {
                Ss_Actor_SetAction_000AC5C3(actor, mode != 0 ? 0x14D0 : 0x34D, 1);
            } else if (a0 & 0x40) {
                if (mode == 0)
                    Ss_Actor_SetAction_000AC5C3(actor, 0x88C, 1);
                else if (mode == 1 || mode == 3)
                    Ss_Actor_SetAction_000AC5C3(actor, 0xBC0, 1);
            } else {
                if (mode == 0)
                    Ss_Actor_SetAction_000AC5C3(actor, 0x884, 1);
                else if (mode == 1)
                    Ss_Actor_SetAction_000AC5C3(actor, 0x886, 1);
                else if (mode == 3)
                    Ss_Actor_SetAction_000AC5C3(actor, 0x1099, 1);
            }
            actor->m_flagsA0 &= ~0x1000u;
            return 1;
        }
    }
    if (Ss_IsAnim(actor, 0x34D) || Ss_IsAnim(actor, 0x882) || Ss_IsAnim(actor, 0x883) || Ss_IsAnim(actor, 0x14D0)) {
        if (actor->ai->m_6D4->flags44 & 2)
            actor->Fn_0002AD25(state->trigger, 0, speed * 2.0f, doors, 0);
    } else if (Ss_IsAnim(actor, 0x88C) || Ss_IsAnim(actor, 0x88D) || Ss_IsAnim(actor, 0x88E) ||
               Ss_IsAnim(actor, 0xBC0) || Ss_IsAnim(actor, 0xBC1) || Ss_IsAnim(actor, 0xBC2)) {
        if (actor->ai->m_6D4->flags44 & 2)
            actor->Fn_0002AD25(state->trigger, 0, speed * 2.0f, doors, 0);
        return 2;
    } else if (Ss_IsAnim(actor, 0x383) || Ss_IsAnim(actor, 0x884) || Ss_IsAnim(actor, 0x886) ||
               Ss_IsAnim(actor, 0x1099)) {
        if (actor->ai->m_6D4->flags44 & 2)
            actor->Fn_0002AD25(state->trigger, 0, speed, doors, 0);
        return 1;
    }
    actor->m_flagsA0 &= ~0x1000u;
    return -1;
}

// ceil(log2(n)) (0 for 0 and 1).
// PON_TEST: args={0|1|2|3|4|5|7|8|9|0x80000000|0xFFFFFFFF|0x40000001} ret=int
PON_FUNC(0x0002CC5D) s32 Ss_CeilLog2_0002CC5D(u32 n) {
    s32 bits = 0;
    s32 rest = 0;
    if (n == 0)
        return 0;
    if (n != 1) {
        do {
            if (n & 1)
                rest = 1;
            n >>= 1;
            bits++;
        } while (n != 1);
    }
    if (rest == 1)
        bits++;
    return bits;
}

// ==== NoisePilot3 CDiskManFront singleton (template instances placed here) ===========================
class CDiskManFront;
template <> BOOL CSingleton<CDiskManFront>::create();   // 0x0002CD82, defined below
#include "NoisePilot3/unknown/DiskManFront.h"

extern "C" void CDiskManFront_Ctor_000F54E8();
PON_REF(0x000F54E8, &CDiskManFront_Ctor_000F54E8);
extern "C" void CDiskManFront_Dtor_000F5593();
PON_REF(0x000F5593, &CDiskManFront_Dtor_000F5593);
PON_REF(0x002EB708, &CSingleton<CDiskManFront>::s_instance);

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x0002CC86) void NP3New<CDiskManFront>(CDiskManFront*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CDiskManFront_Ctor_000F54E8, (void*)&CDiskManFront_Dtor_000F5593);
}

// Slot 0 of the CDiskManFront vftable (0x0029DC34): MSVC's vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0029DC34
PON_FUNC(0x0002CD34) void* __thiscall CDiskManFront_VectorDeletingDestructor_0002CD34(CDiskManFront* self, u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)self - 1;
        eh_vector_destructor_iterator_001F92F8(self, sizeof(CDiskManFront), *cookie, (void*)&CDiskManFront_Dtor_000F5593);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    self->CDiskManFront::~CDiskManFront();
    if (flags & 1)
        CHeapBase::operator delete(self);
    return self;
}

// PON_TEST: ret=int poke=0x002EB708:{0|0x40000100}
template <> PON_FUNC(0x0002CD82) BOOL CSingleton<CDiskManFront>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// ==== hit sounds and effects =========================================================================
s32 __thiscall Ss_NP3_Play_000CB7B3(CNP3* np3, s32 sound, s32 a2, void* cb, LsActor* actor, s32 a5, s32* handle);
PON_REF(0x000CB7B3, &Ss_NP3_Play_000CB7B3);
void __thiscall Ss_NP3_SetPos_000CAF7C(CNP3* np3, s32 handle, s32 a2, f32 x, f32 y, f32 z);
PON_REF(0x000CAF7C, &Ss_NP3_SetPos_000CAF7C);
void __thiscall Ss_NP3_SetVolume_000CB0B7(CNP3* np3, s32 handle, s32 a2, f32 volume);
PON_REF(0x000CB0B7, &Ss_NP3_SetVolume_000CB0B7);
void __thiscall Ss_Actor_AddSound_0007AE65(LsActor* actor, s32 handle, s32 a2);
PON_REF(0x0007AE65, &Ss_Actor_AddSound_0007AE65);
void Ss_SoundDone_0007AEF6();   // the sound callback passed to the engine
PON_REF(0x0007AEF6, &Ss_SoundDone_0007AEF6);
extern u8* g_ssHitSounds_002EB6B4;      // rows of 0x1C s16 entries (+8 bytes)
PON_REF(0x002EB6B4, &g_ssHitSounds_002EB6B4);
extern u8* g_ssHitEffects_002EB6B0;     // 36-byte rows of s16 effects (+8 bytes)
PON_REF(0x002EB6B0, &g_ssHitEffects_002EB6B0);

static inline void Ss_PlaySound(s32 sound, const Vec3* p, LsActor* actor, LsActor* other, s32 a7) {
    CSingleton<CNP3>::create();
    CNP3* np3 = CSingleton<CNP3>::s_instance;
    s32 handle = -1;
    if (Ss_NP3_Play_000CB7B3(np3, sound, 2, (void*)&Ss_SoundDone_0007AEF6, actor, a7, &handle) == 1) {
        Ss_NP3_SetPos_000CAF7C(np3, handle, 2, p->x, p->y, p->z);
        Ss_NP3_SetVolume_000CB0B7(np3, handle, 2, other->m_4E4);
        Ss_Actor_AddSound_0007AE65(actor, handle, 2);
    }
}

// A bullet's hit at `pos`: by the hit type (0xBF-0xCA: a column of the hit
// sound table and an effect slot) and the material of the actor's +0x41C
// object (+0x404 -> +0x3A, or +0x4C2): a sound (the type itself for others)
// and up to three particle effects.
// PON_FIXTURE hit: poke=0x4030041C:0x40800000 poke=0x40800404:{0|0x40900000|0x40900000} poke=0x4090003A:{0|0x00010000|0x6005|0x2003}
// PON_FIXTURE hit: poke=0x408004BC:{0|0|1} poke=0x408004C0:0x00110000 stub=0x00022E10:1 poke=0x002EA6D8:0x40A00000
// PON_FIXTURE hit: stub=0x000CB7B3:{0|1|1} poke=0x002EB6B4:0x40B00000 poke=0x40B00008:0x00050004 poke=0x40B00014:0x00070006
// PON_FIXTURE hit: poke=0x002EB6B0:0x40C00000 poke=0x40C00008:{0x00030002|0xFFFFFFFF} poke=0x40C0000C:{0xFFFF0005|0x00060007}
// PON_FIXTURE hit: poke=0x40C00010:{0x0009FFFF|0x00080001} poke=0x40C00014:0x000B000A poke=0x408002A0:0x40D00000
// PON_FIXTURE hit: stub=0x0002CC5D:{0|1|3|10}
// PON_TEST: args={0xC4|0xC3|0xC0|0xCA|0xC8|0xC9|0xC5|0xC1|0xC7|0xC2|0xBF|0xC6|0x10},float,float,float,ptr,ptr,int
// PON_TEST: ret=void seeds=512 use=hit deref=0x0002B6B9:1:12 deref=0x0002B6B9:3:64 execute=0x001101ED
PON_FUNC(0x0002CD9D) void Ss_PlayHitEffects_0002CD9D(s32 type, f32 x, f32 y, f32 z, LsActor* actor, LsActor* other,
                                                    s32 a7) {
    Vec3 p;
    p.x = x;
    p.y = y;
    p.z = z;
    s32 column = -1;
    s32 fx = -1;
    LsActor* obj = actor->leftWeapon;
    switch (type) {
    case 0xC4: column = 0; break;
    case 0xC3: column = 7; fx = 3; break;
    case 0xC0: column = 6; fx = 3; break;
    case 0xCA: column = 0xB; fx = 9; break;
    case 0xC8: column = 0xA; fx = 6; break;
    case 0xC9: column = 9; fx = 6; break;
    case 0xC5: column = 5; fx = 0; break;
    case 0xC1: column = 8; fx = 3; break;
    case 0xC7: column = 4; fx = 0; break;
    case 0xC2: column = 2; fx = 0; break;
    case 0xBF: column = 1; fx = 0; break;
    case 0xC6: column = 3; fx = 0; break;
    }
    LsSurfaceInfo* surface = obj->surface;
    if (surface == NULL)
        return;
    if (column == -1) {
        Ss_PlaySound(type, &p, actor, other, a7);
        return;
    }
    u32 material = surface->material;
    if (obj->m_4BC != 0)
        material = obj->m_4C2;
    u32 bits = (u32)Ss_CeilLog2_0002CC5D(material & 0x1FFF);
    s32 row = (material >> 13) & 7;
    if (material == 0)
        bits = (u32)Ss_CeilLog2_0002CC5D(8);
    row = row + bits * 8;
    s32 sound = *(s16*)(g_ssHitSounds_002EB6B4 + (row * 0x1C + column) * 2 + 8);
    if (bits > 9)
        return;
    Ss_PlaySound(sound, &p, actor, other, a7);
    if (fx == -1)
        return;
    u8* effects = g_ssHitEffects_002EB6B0 + row * 36;
    Mat4 m;
    m = *(Mat4*)obj->matrix;
    // The effects start at the hit: the matrix's translation is the hit point
    // (found by the port's differential replay; the test now compares the matrix).
    m.m[12] = p.x;
    m.m[13] = p.y;
    m.m[14] = p.z;
    s32 e = *(s16*)(effects + fx * 2 + 8);
    if (e != -1)
        Script_StartParticle_0002B6B9(e, &p, 0, (s32)&m, 0x48000000, (s32)obj->zone, NULL);
    e = *(s16*)(effects + fx * 2 + 0xA);
    if (e != -1)
        Script_StartParticle_0002B6B9(e, &p, 0, (s32)&m, 0x48000000, (s32)obj->zone, NULL);
    e = *(s16*)(effects + fx * 2 + 0xC);
    if (e != -1)
        Script_StartParticle_0002B6B9(e, &p, 0, (s32)&m, 0x48000000, (s32)obj->zone, NULL);
}

// A weapon sound at (x, y, z): types 6-0xA and 0xCC-0xD1 pick a column of the
// weapon sound table (0x002EB6BC, 0x1C-byte records keyed by the class +0x44
// of the actor's +0x41C weapon; none while the disk manager's +0x134 is
// set), other types are sounds themselves.
extern u32 g_ssWeaponSoundCount_002EB6B8;
PON_REF(0x002EB6B8, &g_ssWeaponSoundCount_002EB6B8);
extern u8* g_ssWeaponSounds_002EB6BC;
PON_REF(0x002EB6BC, &g_ssWeaponSounds_002EB6BC);
// PON_FIXTURE ws: poke=0x002EB708:0x40800000 poke=0x40800134:{0|0|1} poke=0x4040041C:0x40900000 poke=0x40900144:0x40A00000
// PON_FIXTURE ws: poke=0x40A00044:{5|6|9} poke=0x002EB6B8:{0|2|3} poke=0x002EB6BC:0x40B00000 poke=0x40B00000:6
// PON_FIXTURE ws: poke=0x40B0001C:5 poke=0x40B00004:0x00220011 poke=0x40B00020:0x00440033 poke=0x40B0000C:0x00660055
// PON_FIXTURE ws: poke=0x40B00028:0x00880077 poke=0x002EA6D8:0x40C00000 stub=0x00022E10:1 stub=0x0002CD82:1
// PON_FIXTURE ws: stub=0x000CB7B3:{0|1|1}
// PON_TEST: args={6|7|0xD1|8|9|0xA|0xCC|0xCD|0xCF|0xD0|0xCE|0x30},float,float,float,ptr,ptr,int ret=void seeds=256
// PON_TEST: use=ws
PON_FUNC(0x0002D0DD) void Ss_PlayWeaponSound_0002D0DD(s32 type, f32 x, f32 y, f32 z, LsActor* actor, LsActor* other,
                                                     s32 a7) {
    s32 column;
    switch (type) {
    case 6: column = 0; break;
    case 7: column = 1; break;
    case 0xD1: column = 2; break;
    case 8: column = 3; break;
    case 9: column = 4; break;
    case 0xA: column = 5; break;
    case 0xCC: column = 6; break;
    case 0xCD: column = 7; break;
    case 0xCF: column = 8; break;
    case 0xD0: column = 9; break;
    case 0xCE: column = 0xA; break;
    default: {
        Vec3 p;
        p.x = x;
        p.y = y;
        p.z = z;
        Ss_PlaySound(type, &p, actor, other, a7);
        return;
    }
    }
    CSingleton<CDiskManFront>::create();
    if (*(s32*)((u8*)CSingleton<CDiskManFront>::s_instance + 0x134) != 0)
        return;
    s32 key = actor->leftWeapon->cls->soundId;
    u8* rec = g_ssWeaponSounds_002EB6BC;
    for (u32 i = 0; i < g_ssWeaponSoundCount_002EB6B8; i++, rec += 0x1C) {
        if (*(s32*)rec == key) {
            Vec3 p;
            p.x = x;
            p.y = y;
            p.z = z;
            Ss_PlaySound(*(s16*)(rec + column * 2 + 4), &p, actor, other, a7);
            return;
        }
    }
}

// The bullet-on-body sound of an actor hit by a projectile (kind 4, not from
// weapon type 0xBB): looked up by the actor's class +0x44 in 0x003069D8 (8-byte
// records), played 100 units above the actor ("playHitReax():  No
// bullet-on-body sound to play for actor ID %i!").
extern u32 g_ssBodySoundCount_003069DC;
PON_REF(0x003069DC, &g_ssBodySoundCount_003069DC);
extern u8* g_ssBodySounds_003069D8;
PON_REF(0x003069D8, &g_ssBodySounds_003069D8);
// PON_FIXTURE hr: poke=0x40200400:{0|0x40300000|0x40300000} poke=0x40300144:0x40400000 poke=0x4040002C:{5|0xBB}
// PON_FIXTURE hr: poke=0x40000244:0x40500000 poke=0x40500044:{7|8} poke=0x003069DC:{0|1|2} poke=0x003069D8:0x40600000
// PON_FIXTURE hr: poke=0x40600000:8 poke=0x40600004:0x1234 poke=0x40600008:7 poke=0x4060000C:0x8001
// PON_FIXTURE hr: poke=0x400001CC:0x3F800000 poke=0x400001D0:{0x42C80000|0x3F8CCCCD} poke=0x400001D4:0x447A0000
// PON_FIXTURE hr: poke=0x002EA6D8:0x40C00000 stub=0x00022E10:1 stub=0x000CB7B3:{0|1|1}
// PON_TEST: args=ptr,{4|4|3},{0|0x40200100|0x40200100} ret=void seeds=128 use=hr
PON_FUNC(0x0002D2A3) void Ss_PlayHitReax_0002D2A3(LsActor* actor, s32 kind, LsActor* projectile) {
    if (kind != 4 || projectile == NULL || projectile->weapon == NULL || projectile->weapon->cls->id == 0xBB)
        return;
    s32 key = actor->cls->soundId;
    u8* rec = g_ssBodySounds_003069D8;
    u32 i = 0;
    for (; i < g_ssBodySoundCount_003069DC; i++, rec += 8) {
        if (*(s32*)rec == key)
            break;
    }
    if (i >= g_ssBodySoundCount_003069DC) {
        RimTrace("playHitReax():  No bullet-on-body sound to play for actor ID %i!\n", key);
        return;
    }
    s32 handle = -1;
    CSingleton<CNP3>::create();
    if (Ss_NP3_Play_000CB7B3(CSingleton<CNP3>::s_instance, *(u16*)(rec + 4), 2, NULL, NULL, 0, &handle) == 1) {
        CSingleton<CNP3>::create();
        Ss_NP3_SetPos_000CAF7C(CSingleton<CNP3>::s_instance, handle, 2, actor->pos.x, actor->pos.y + 100.0f,
                               actor->pos.z);
    }
}
