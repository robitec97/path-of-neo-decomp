// SX3Player.cpp - CSX3Player (0x00047C56-0x000495C7, between CSX3Heap and
// CSX3Ticker): the player's game state, the LCG random helper at the start of
// the range, and the SUList template instances the file emitted.
// See SX3Player.h for what is known and what is hypothesis.
#include "SX3Player.h"

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define SX3PLAYER_FILE "Z:\\M3\\Code\\Matrix\\Shared\\General\\SX3Player.cpp"

// Placement new (no <new> in the freestanding build).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

extern "C" char* strcpy(char* dst, const char* src);

// ---- externals -------------------------------------------------------------------------
PON_REF(0x0003A44F, &Flags_0003A3E1::Set);
PON_REF(0x0003A479, &Flags_0003A3E1::Clear);
PON_REF(0x0003A4B6, &Flags_0003A3E1::IsSet);
PON_REF(0x0003A561, &Flags_0003A3E1::ClearRange);
PON_REF(0x0009C2D5, &ActorFaction_0009C2D5::CheckRelation);
PON_REF(0x0003B26F, &Inventory_0003B26F::Init);
PON_REF(0x0003B3B4, &Inventory_0003B26F::Add);
PON_REF(0x001604AE, &SX3PlayerGoalNode_Dtor);
PON_REF(0x00138B45, &SUList<SX3PlayerGoal>::ReleaseAll);

// x87 squared distance |a - b|^2, returned unrounded (same declaration as VectorMath.cpp).
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);

// HUD: when debugsettings+0x2E8 is set, calls 0x000F71A9 on (*0x002EFB4C)+4.
void Hud_OnPlayerKill_000F76DC();
PON_REF(0x000F76DC, &Hud_OnPlayerKill_000F76DC);
// HUD item 0x55: print "%d" (0 <= value < 1000000), show with text "0", hide.
void Hud_SetScore_00145687(s32 value);
void Hud_ShowScore_00145BB7();
void Hud_HideScore_00145DEB();
PON_REF(0x00145687, &Hud_SetScore_00145687);
PON_REF(0x00145BB7, &Hud_ShowScore_00145BB7);
PON_REF(0x00145DEB, &Hud_HideScore_00145DEB);
// 0x000F9845(id, 0); also called with 0x6C when a script adds a goal.
void Notify_000F989D(s32 id);
PON_REF(0x000F989D, &Notify_000F989D);
s32 LevelLookup_0003BBE8(s32 level, s32 loadpoint, s32 a3);
s32 Lookup_000407A7(s32 value);
PON_REF(0x0003BBE8, &LevelLookup_0003BBE8);
PON_REF(0x000407A7, &Lookup_000407A7);
// Creates an actor of `type` (0x110, 0x111, 0x113: items given to the player).
SX2Actor* SpawnActor_000B2155(s32 type, s32 team, Vec3* pos, int a4, int a5, int a6, int a7, int a8);
PON_REF(0x000B2155, &SpawnActor_000B2155);
// Called on actor+0x40 and on GamePointers::collisionWorld when an actor's
// position is restored (names descriptive).
void __thiscall ActorSub40_Reset_00112280(void* sub);
void __thiscall CollisionWorld_Update_00107034(SXCollisionWorld* world, SX2Actor* actor, int a2);
PON_REF(0x00112280, &ActorSub40_Reset_00112280);
PON_REF(0x00107034, &CollisionWorld_Update_00107034);

// Object at 0x0030F7B4 (RIMimRunTime.cpp code).
class RimRunTime_0030F7B4 {
public:
    void Fn_0012CC6A(f32 a, SX2Actor* actor, s32 c);   // 0x0012CC6A, ret 0xC
};
extern RimRunTime_0030F7B4 g_rimRunTime_0030F7B4;
PON_REF(0x0012CC6A, &RimRunTime_0030F7B4::Fn_0012CC6A);
PON_REF(0x0030F7B4, &g_rimRunTime_0030F7B4);

// Object behind the pointer at 0x0030FDE8: +0x3A tested by Reset(); its
// 0x0014AD50 returns (+0x40)->+8 (a name) when +0x48 == 1, else NULL.
class LevelState_0030FDE8 {
public:
    const char* GetName_0014AD50();
    u8 m_00[0x3A];
    bool m_3A;
};
extern LevelState_0030FDE8* g_levelState_0030FDE8;
extern s32 g_flag_002EEC64;
PON_REF(0x0014AD50, &LevelState_0030FDE8::GetName_0014AD50);
PON_REF(0x0030FDE8, &g_levelState_0030FDE8);
PON_REF(0x002EEC64, &g_flag_002EEC64);

// s16 per actor movement class (SX2ActorMove::m_36); values <= -300 exclude
// the actor from CSX3Player's effects.
extern s16 g_s16Table_002FD364[];
PON_REF(0x002FD364, &g_s16Table_002FD364);
// Platform interface word at 0x002EED68 (bit 25 tested by SlowActor).
extern u32 g_platformFlags_002EED68;
PON_REF(0x002EED68, &g_platformFlags_002EED68);
// Platform interface callback (set to 0x00138049 by 0x00177EEF): starts effect
// `id` at `pos`. The sixth argument is a 4-byte bit-field structure passed by
// value.
extern s32 (*g_pfnStartEffect_002EF3E0)(s32 id, Vec3* pos, int a3, int a4, int a5, u32 flags,
                                        SX2ActorTeam* team, int a8);
PON_REF(0x002EF3E0, &g_pfnStartEffect_002EF3E0);

// ---- data ------------------------------------------------------------------------------
// Unlock table (hypothesis): flag id of CSX3Player::m_flags98, and the level /
// load point it belongs to; sorted by level.
struct SX3UnlockEntry {
    s32 id;
    s32 level;
    s32 loadpoint;
    s32 m_0C;
};
PON_DATA(0x002CEE60) static SX3UnlockEntry s_unlockTable[34] = {
    {27, 5, 0, 1},  {6, 5, 1, 0},   {9, 5, 2, 0},   {21, 5, 5, 0},  {23, 5, 5, 0},  {7, 6, 0, 0},
    {18, 6, 0, 0},  {19, 6, 0, 1},  {22, 6, 0, 1},  {25, 6, 2, 0},  {34, 7, 1, 0},  {24, 7, 0, 1},
    {2, 7, 1, 0},   {1, 7, 1, 0},   {12, 8, 0, 0},  {16, 8, 0, 1},  {3, 9, 0, 0},   {10, 9, 0, 1},
    {28, 10, 9, 0}, {8, 10, 9, 0},  {26, 10, 9, 1}, {35, 10, 9, 1}, {0, 11, 7, 0},  {20, 11, 7, 1},
    {13, 11, 7, 1}, {11, 11, 7, 1}, {14, 12, 1, 1}, {33, 13, 0, 1}, {31, 17, 0, 0}, {30, 5, 0, 0},
    {5, 5, 0, 0},   {32, 5, 2, 0},  {29, 6, 0, 0},  {15, 5, 0, 0},
};

// Key (314-443) -> flag of CSX3Player::m_flagsAC.
struct SX3KeyFlag {
    s32 key;
    s32 flag;
};
PON_DATA(0x002CF080) static SX3KeyFlag s_keyFlags[52] = {
    {314, 1},   {315, 2},   {316, 3},   {317, 6},   {318, 5},   {319, 8},   {320, 10},  {321, 47},
    {322, 48},  {323, 49},  {324, 50},  {325, 51},  {326, 52},  {327, 53},  {328, 54},  {329, 55},
    {330, 56},  {331, 63},  {332, 64},  {333, 65},  {334, 67},  {335, 68},  {340, 74},  {341, 75},
    {342, 76},  {343, 77},  {344, 78},  {345, 79},  {346, 80},  {347, 81},  {348, 82},  {349, 83},
    {350, 84},  {351, 85},  {352, 86},  {353, 87},  {354, 88},  {355, 89},  {356, 90},  {357, 91},
    {358, 92},  {359, 93},  {360, 94},  {361, 95},  {362, 96},  {363, 97},  {364, 98},  {365, 99},
    {366, 100}, {367, 101}, {422, 7},   {443, 102},
};

// The player (constructed by the dynamic initializer at 0x00218E66, destroyed
// at exit through 0x0021B014) and the pointer the rest of the game uses.
PON_DATA(0x002F3040) CSX3Player g_player;
PON_DATA(0x002CF220) CSX3Player* g_pPlayer = &g_player;
// The list set (dynamic initializer 0x00218E88, exit 0x0021B02D).
PON_DATA(0x002F3200) SX3ListSet_002F3200 g_listSet_002F3200;
PON_DATA(0x002CF240) SX3ListSet_002F3200* g_pListSet_002F3200 = &g_listSet_002F3200;

// ---- test fixtures ---------------------------------------------------------------------
// "gp": GamePointers at 0x40900000 with a player actor at 0x40A00000 (its
// team 0x40A80000, brain 0x40B00000 -> faction 0x40B80000, AI 0x40C00000).
// PON_FIXTURE gp: poke=0x002EEC54:0x40900000 poke=0x40900144:0x40A00000 poke=0x40900004:int
// PON_FIXTURE gp: poke=0x40A001A0:0x40A80000 poke=0x40A80004:{0|1|2} poke=0x40A0016C:0x40B00000
// PON_FIXTURE gp: poke=0x40B0005C:0x40B80000 poke=0x40A00178:0x40C00000
// "dbg": DebugSettings at 0x40800000.
// PON_FIXTURE dbg: poke=0x002EF594:0x40800000 poke=0x408001AC:{0|1} poke=0x408002DC:{0|1} poke=0x408002E8:{0|1}
// "level": level / load point around the special cases of this file.
// PON_FIXTURE level: poke=0x40900120:{0|2|3|5|6|10|10|11|11|17|18|19} poke=0x40900124:{0|1|7|9}
// "actor": the actor argument (0x40000100) with its movement block at 0x40D00000.
// PON_FIXTURE actor: poke=0x40000538:0x40D00000 poke=0x40D00036:{0|1|2} poke=0x40D00060:{0|4|8|0xC|0x10|0x14}
// PON_FIXTURE actor: poke=0x002FD364:{0|0xFED4FED4|0xFED5FED5|0xFED3FED3}

// ---- random numbers --------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|5|0x100},{10|0x8000|0x10000|0xFFFFFFFF} ret=int
PON_FUNC(0x00047C56) u32 SXRandom::Range(u32 lo, u32 hi) {
    m_seed = m_seed * 1664525 + 1013904223;
    return (m_seed >> 16) % (hi - lo) + lo;
}

// The integer is converted on the x87 stack (unsigned: +2^32 when negative)
// and the whole expression stays there, rounded only by the caller.
// PON_TEST: conv=thiscall args=float,float ret=double seeds=128
PON_FUNC(0x00047C7D) x87 SXRandom::FloatRange(f32 lo, f32 hi) {
    x87 unit = (x87)Range(0, 0x8000) * (x87)(1.0f / 32768.0f);
    return ((x87)hi - (x87)lo) * unit + (x87)lo;
}

// ---- CSX3Player --------------------------------------------------------------------------
// Flag 0x24 is cleared on levels 3-17, except level 10 load point 9 and level
// 11 load point 7.
// PON_TEST: conv=thiscall ret=void use=gp use=level stub=0x0003A4B6:{0|1}
PON_FUNC(0x00047CB2) void CSX3Player::UpdateFlag24ForLevel() {
    s32 level = g_gamePointers->level;
    if (level < 3 || level > 17)
        return;
    if (level == 10 && g_gamePointers->loadpoint == 9)
        return;
    if (level == 11 && g_gamePointers->loadpoint == 7)
        return;
    if (m_flags98.IsSet(0x24))
        m_flags98.Clear(0x24);
}

// PON_TEST: conv=thiscall ret=void use=gp
PON_FUNC(0x00047D02) void CSX3Player::RecordPlayerKill() {
    Hud_OnPlayerKill_000F76DC();
    m_playerKillTime = g_gamePointers->m_004;
}

// PON_TEST: conv=thiscall ret=int use=gp
PON_FUNC(0x00047D17) s32 CSX3Player::TimeSince34() {
    return g_gamePointers->m_004 - m_enemyKillTime;
}

// PON_TEST: conv=thiscall ret=int use=gp
PON_FUNC(0x00047D23) s32 CSX3Player::TimeSince38() {
    return g_gamePointers->m_004 - m_playerKillTime;
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void use=gp
PON_FUNC(0x00047D2F) void CSX3Player::SetPlayerByActor(SX2Actor* actor) {
    if (actor == NULL) {
        RimTrace("SX3Player::SetPlayerByActor() aborted because no actor was passed in\n");
        return;
    }
    m_StoredPlayerActorID = m_playerActorID;
    g_gamePointers->playerActor = actor;
    m_playerActorID = actor->m_id;
}

// PON_TEST: conv=thiscall args=small ret=void
PON_FUNC(0x00047D62) void CSX3Player::SetFlag98(s32 bit) {
    m_flags98.Set(bit);
}

// PON_TEST: conv=thiscall args=small ret=void
PON_FUNC(0x00047D6D) void CSX3Player::ClearFlag98(s32 bit) {
    m_flags98.Clear(bit);
}

// PON_TEST: conv=thiscall args=small ret=bool
PON_FUNC(0x00047D78) bool CSX3Player::IsFlag98Set(s32 bit) {
    return m_flags98.IsSet(bit);
}

// PON_TEST: conv=thiscall args={32|33|40|45|63},bool ret=void
PON_FUNC(0x00047D83) void CSX3Player::SetFlag94(s32 bit, bool on) {
    u32 mask = 1u << (bit - 32);
    if (on)
        m_flags94 |= mask;
    else
        m_flags94 &= ~mask;
}

// PON_TEST: conv=thiscall args={32|33|40|45|63} ret=bool
PON_FUNC(0x00047DAB) bool CSX3Player::IsFlag94Set(s32 bit) {
    return (m_flags94 & (1u << (bit - 32))) != 0;
}

// PON_TEST: conv=thiscall args=small ret=void
PON_FUNC(0x00047DC5) void CSX3Player::SetFlagC0(s32 bit) {
    m_flagsC0.Set(bit);
}

// PON_TEST: conv=thiscall args=small ret=void
PON_FUNC(0x00047DD0) void CSX3Player::ClearFlagC0(s32 bit) {
    m_flagsC0.Clear(bit);
}

// PON_TEST: conv=thiscall args=small ret=bool
PON_FUNC(0x00047DDB) bool CSX3Player::IsFlagC0Set(s32 bit) {
    return m_flagsC0.IsSet(bit);
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000108:{0|2|3|4|5}
PON_FUNC(0x00047DE6) bool CSX3Player::IsState3Or4() {
    return m_state == 3 || m_state == 4;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000174:{0|8|0x20|0x28|0x100} poke=0x4F000194:{0|0x2000|0xFFFFDFFF}
PON_FUNC(0x00047DF9) bool CSX3Player::IsFlag74Or94Set() {
    return (m_flags74 & 0x28) != 0 || ((m_flags94 >> 13) & 1) != 0;
}

// PON_TEST: conv=thiscall args={0|0x40000100|0x40100100} ret=bool poke=0x4F00018C:{0|0x40000100}
PON_FUNC(0x00047E11) bool CSX3Player::IsActor8C(SX2Actor* actor) {
    return m_8C != NULL && actor == m_8C;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00047E2A) void CSX3Player::SetPoint7C(const Vec3* point) {
    m_hasPoint7C = true;
    m_point7C = *point;
    m_state = 0;
    m_point7CFrames = 3;
}

// Points the actor at m_point7C and marks its movement block as handled.
// PON_TEST: conv=thiscall args=ptr ret=void use=gp use=actor
PON_FUNC(0x00047E57) void CSX3Player::TurnActorToPoint7C(SX2Actor* actor) {
    if (actor->m_move->m_flags & 0x10)
        return;
    Vec3 dir;
    dir.x = m_point7C.x - actor->m_pos.x;
    dir.y = m_point7C.y - actor->m_pos.y;
    dir.z = m_point7C.z - actor->m_pos.z;
    dir.Normalize_00023E46();
    actor->m_dir = dir;
    actor->m_move->m_speed = actor->m_move->m_savedSpeed;
    actor->m_move->m_36 = 6;
    actor->m_flags88 &= ~1u;
    actor->m_3F8 = g_gamePointers->playerActor;
    actor->m_move->m_flags &= ~8;
    actor->m_move->m_flags &= ~4;
    actor->m_move->m_flags |= 0x10;
    actor->m_move->m_1C = actor->m_move->m_68->m_48;
    actor->m_move->m_20 = actor->m_move->m_68->m_48;
    actor->m_move->m_24 = actor->m_move->m_68->m_48;
}

// Reverses the actor's direction (with a fixed-seed jitter on x) when it comes
// within 250 units of the player while m_flags74 & 0x28 or flag 45 is set.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=256 use=gp use=dbg use=actor
// PON_TEST: poke=0x4F000174:{0|0x28} poke=0x4F000194:{0|0x2000} poke=0x40000220:{0|0x40000000|0x7FC00000|0x47742400|0x47742401}
// PON_TEST: poke=0x40A00220:0 poke=0x40A00224:0 poke=0x40A00228:0 poke=0x40000224:0 poke=0x40000228:0
// PON_TEST: execute=0x00017DC0,0x00047C7D,0x00047C56 poke=0x002EF3E0:0x7C000000 argmask=0x7C000000:5:0x273FFFF7
PON_FUNC(0x00047F4D) void CSX3Player::DeflectActor(SX2Actor* actor) {
    if (!(m_flags74 & 0x28) && !((m_flags94 >> 13) & 1))
        return;
    SX2ActorMove* move = actor->m_move;
    if (!(g_s16Table_002FD364[move->m_36] > -300))
        return;
    if (move->m_flags & 0x10)
        return;
    if (Vec3_DistanceSq_00017DC0(&g_gamePointers->playerActor->m_120, &actor->m_120) > 62500.0f)
        return;
    move->m_flags |= 0x10;
    f32 x = 0.0f - actor->m_dir.x;
    actor->m_dir.x = x;
    actor->m_dir.y = 0.0f - actor->m_dir.y;
    actor->m_dir.z = 0.0f - actor->m_dir.z;
    SXRandom rng;
    rng.m_seed = 0x5287;
    actor->m_dir.x = (f32)(rng.FloatRange(-0.003f, 0.003f) + (x87)x);
    actor->m_3F8 = g_gamePointers->playerActor;
    if (g_debugSettings->m_2DC != 0) {
        // Effect flags: a bit-field structure passed by value. The original assigns
        // only the fields in bits 0x273FFFF7 (all 0 here) and leaves the others
        // uninitialised (stale stack data); the test compares only assigned bits.
        u32 flags = 0;
        g_pfnStartEffect_002EF3E0(0x1CCE, &actor->m_pos, 0, 0, 0, flags, actor->m_team, 0);
        g_pfnStartEffect_002EF3E0(0x1CCF, &actor->m_pos, 0, 0, 0, flags, actor->m_team, 0);
        g_pfnStartEffect_002EF3E0(0x1CD0, &actor->m_pos, 0, 0, 0, flags, actor->m_team, 0);
    }
}

// Stops an actor that comes within 250 units of m_8C.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=256 use=gp use=dbg use=actor execute=0x00017DC0
// PON_TEST: poke=0x002EF3E0:0x7C000000 argmask=0x7C000000:5:0x273FFFF7
// PON_TEST: poke=0x4F00018C:{0|0x40A00000} poke=0x40000220:{0|0x40000000|0x7FC00000|0x47742400|0x47742401}
// PON_TEST: poke=0x40A00220:0 poke=0x40A00224:0 poke=0x40A00228:0 poke=0x40000224:0 poke=0x40000228:0
PON_FUNC(0x000480A2) void CSX3Player::StopActorNear8C(SX2Actor* actor) {
    SX2Actor* target = m_8C;
    if (target == NULL)
        return;
    SX2ActorMove* move = actor->m_move;
    if (!(g_s16Table_002FD364[move->m_36] > -300))
        return;
    if (move->m_flags & 0x10)
        return;
    if (Vec3_DistanceSq_00017DC0(&target->m_120, &actor->m_120) > 62500.0f)
        return;
    actor->m_094 = -1;
    actor->m_098 = -1.0f;
    if (g_debugSettings->m_2DC != 0) {
        // As in DeflectActor(): only bits 0x273FFFF7 are assigned (0).
        u32 flags = 0;
        g_pfnStartEffect_002EF3E0(0x1CCE, &actor->m_pos, 0, 0, 0, flags, actor->m_team, 0);
        g_pfnStartEffect_002EF3E0(0x1CCF, &actor->m_pos, 0, 0, 0, flags, actor->m_team, 0);
        g_pfnStartEffect_002EF3E0(0x1CD0, &actor->m_pos, 0, 0, 0, flags, actor->m_team, 0);
    }
}

// Walks the unlock table from the start while its entries are not before the
// current level / load point; true if `id` is found there (id 30 never).
// PON_TEST: conv=thiscall args={0|1|5|6|15|27|30|31|99} ret=int use=gp
// PON_TEST: poke=0x40900120:{4|5|5|6|7|10|17} poke=0x40900124:{0|1|2|5}
PON_FUNC(0x0004818F) BOOL CSX3Player::IsUnlockAhead(s32 id) {
    s32 level = g_gamePointers->level;
    s32 loadpoint = g_gamePointers->loadpoint;
    if (id != 30) {
        for (SX3UnlockEntry* e = s_unlockTable; e < s_unlockTable + 34; e++) {
            if (e->level < level)
                break;
            if (e->level == level && e->loadpoint < loadpoint)
                break;
            if (id == e->id)
                return TRUE;
        }
    }
    return FALSE;
}

// PON_TEST: conv=thiscall ret=int use=gp use=level stub=0x000407A7:{0|0|3} poke=0x002CF220:0x4F000100
PON_FUNC(0x000481D9) s32 CSX3Player::ComputeValue44() {
    s32 level = g_gamePointers->level;
    s32 loadpoint = g_gamePointers->loadpoint;
    s32 value = Lookup_000407A7(LevelLookup_0003BBE8(level, loadpoint, 0));
    if (level == 0 || level == 1 || level == 2)
        value = 15;
    if (value == 0 && (level > 5 || (level == 5 && loadpoint > 0)))
        value = g_pPlayer->m_44;
    return value;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x00048229) void CSX3Player::SetValue44(s32 value) {
    m_44 = value;
}

// PON_TEST: conv=thiscall args={0|1|5|31|32} ret=bool
PON_FUNC(0x00048233) bool CSX3Player::IsBit24Set(s32 bit) {
    return (m_bits24 & (1u << bit)) != 0;
}

// PON_TEST: conv=thiscall args={0|1|5|31|32} ret=void
PON_FUNC(0x00048247) void CSX3Player::SetBit24(s32 bit) {
    m_bits24 |= 1u << bit;
}

// PON_TEST: conv=thiscall args={0|1|5|31|32} ret=bool
PON_FUNC(0x00048258) bool CSX3Player::IsBit28Set(s32 bit) {
    return (m_bits28 & (1u << bit)) != 0;
}

// PON_TEST: conv=thiscall args={0|1|5|31|32} ret=void
PON_FUNC(0x0004826C) void CSX3Player::SetBit28(s32 bit) {
    m_bits28 |= 1u << bit;
}

// PON_TEST: conv=thiscall args=int,bool ret=void
PON_FUNC(0x0004827D) void CSX3Player::SetFlags74(u32 mask, bool on) {
    if (on)
        m_flags74 |= mask;
    else
        m_flags74 &= ~mask;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00048295) void CSX3Player::CreateInventory() {
    m_inventory = (Inventory_0003B26F*)g_pfnAlloc(sizeof(Inventory_0003B26F), "Inventory");
    m_inventory->Init();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F0001D8:{0|0x40000100}
PON_FUNC(0x000482B5) void CSX3Player::FreeInventory() {
    if (m_inventory != NULL) {
        g_pfnFree(m_inventory);
        m_inventory = NULL;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void use=gp
PON_FUNC(0x000482CF) void CSX3Player::AddToInventory(SX2Actor* item) {
    m_inventory->Add(g_gamePointers->playerActor, item);
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x000482EC) void CSX3Player::AddScore(s32 points) {
    m_score += points;
    Hud_SetScore_00145687(m_score);
}

// PON_TEST: conv=thiscall args=bool ret=void use=dbg
PON_FUNC(0x000482FF) void CSX3Player::EnableScore(bool enable) {
    m_scoreEnabled = enable;
    if (g_debugSettings->m_2E8 != 0) {
        if (enable)
            Hud_ShowScore_00145BB7();
        else
            Hud_HideScore_00145DEB();
    }
}

// Calls SetPlayerByActor() for every active actor whose id is
// m_StoredPlayerActorID (the argument is not used) and always returns NULL, so
// SetPlayerToStoredPlayer() always reports a failure.
// PON_TEST: conv=thiscall args=int ret=ptr seeds=128 use=gp
// PON_TEST: poke=0x4090014C:{0|0x40000100} poke=0x40900150:{0|0x40100100} poke=0x4F000120:{0|5}
// PON_TEST: poke=0x40000180:{0|0x40200100} poke=0x40100180:{0|0x40300100} poke=0x4000024C:{0|5} poke=0x4010024C:{0|5}
// PON_TEST: poke=0x4020024C:{0|5} poke=0x4030024C:{0|5} poke=0x40200180:0 poke=0x40300180:0
// PON_TEST: poke=0x40000598:{0|1} poke=0x40100598:{0|1} poke=0x40200598:{0|1} poke=0x40300598:{0|1}
PON_FUNC(0x00048328) SX2Actor* CSX3Player::FindStoredPlayerActor(s32 id) {
    for (SX2Actor* actor = g_gamePointers->m_14C; actor != NULL; actor = actor->m_next) {
        if (actor->m_id == m_StoredPlayerActorID && actor->m_498)
            SetPlayerByActor(actor);
    }
    for (SX2Actor* actor = g_gamePointers->m_150; actor != NULL; actor = actor->m_next) {
        if (actor->m_id == m_StoredPlayerActorID && actor->m_498)
            SetPlayerByActor(actor);
    }
    return NULL;
}

// PON_TEST: conv=thiscall ret=int use=gp poke=0x40900144:{0|0x40A00000} poke=0x40A00178:{0|0x40C00000}
// PON_TEST: poke=0x40C005D4:{0|0x100|0xFFFFFEFF}
PON_FUNC(0x00048399) BOOL CSX3Player::IsPlayerFlag5D5() {
    SX2Actor* player = g_gamePointers->playerActor;
    if (player != NULL && player->m_ai != NULL && (player->m_ai->m_5D4 & 0x100))
        return TRUE;
    return FALSE;
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=bool use=gp poke=0x40000598:{0|1}
// PON_TEST: poke=0x4000026C:{0|0x40100000} poke=0x4010005C:{0|0x40200000}
PON_FUNC(0x000483C2) bool CSX3Player::IsEnemyOfPlayer(SX2Actor* actor) {
    if (actor != NULL && actor->m_498 && actor->m_brain != NULL && actor->m_brain->m_faction != NULL)
        return g_gamePointers->playerActor->m_brain->m_faction->CheckRelation(actor->m_brain->m_faction);
    return false;
}

// PON_TEST: conv=thiscall args=bool ret=void
PON_FUNC(0x00048406) void CSX3Player::Set7A(bool value) {
    m_7A = !value;
}

// PON_TEST: conv=thiscall args=int,int ret=void poke=0x002EEC64:{0|1} poke=0x0030FDE8:{0|0x40000100}
// PON_TEST: stub=0x0014AD50:{0|0x40000100}
PON_FUNC(0x00048414) void CSX3Player::SetCheckpoint(s32 a, s32 b) {
    RimTrace("SetCheckpoint: 0x%x, 0x%x\n", a, b);
    m_checkpoint[0] = a;
    m_checkpoint[1] = b;
    m_checkpointName[0] = 0;
    if (g_flag_002EEC64 != 0 && g_levelState_0030FDE8 != NULL) {
        const char* name = g_levelState_0030FDE8->GetName_0014AD50();
        if (name != NULL)
            strcpy(m_checkpointName, name);
    }
}

// Copies a data block into m_data, or clears it (except the matrix) for NULL.
// PON_TEST: conv=thiscall args={0|0x40000100} ret=void poke=0x4F0001D4:0x40100100
PON_FUNC(0x00048467) void CSX3Player::SetStoredData(const SX3PlayerData* data) {
    if (data == NULL) {
        m_data->m_64 = 0.0f;
        m_data->m_08 = 0;
        m_data->m_58 = 0.0f;
        m_data->m_5C = 0.0f;
        m_data->m_04 = 0;
        m_data->m_0C.x = 0.0f;
        m_data->m_0C.y = 0.0f;
        m_data->m_0C.z = 0.0f;
        m_data->m_60 = 0.0f;
        m_data->m_00 = 0;
        m_data->m_74 = 0.0f;
        m_data->m_6C = 0;
        m_data->m_70 = 0;
        m_data->m_68 = 0;
    } else {
        m_data->m_64 = data->m_64;
        m_data->m_08 = data->m_08;
        m_data->m_58 = data->m_58;
        m_data->m_5C = data->m_5C;
        m_data->m_18 = data->m_18;
        m_data->m_04 = data->m_04;
        m_data->m_0C = data->m_0C;
        m_data->m_60 = data->m_60;
        m_data->m_00 = data->m_00;
        m_data->m_74 = data->m_74;
        m_data->m_6C = data->m_6C;
        m_data->m_70 = data->m_70;
        m_data->m_68 = data->m_68;
    }
}

// PON_TEST: conv=thiscall args={0|313|314|320|335|340|367|443|444} ret=int
PON_FUNC(0x000485A5) s32 CSX3Player::LookupFlagAC(s32 key) {
    for (s32 i = 0; i < 52; i++) {
        if (s_keyFlags[i].key == key)
            return s_keyFlags[i].flag;
    }
    return 0;
}

// PON_TEST: conv=thiscall args={0|314|339|340|350|367|368|443} ret=void execute=0x000485A5
PON_FUNC(0x000485C8) void CSX3Player::SetFlagACFor(s32 key) {
    m_flagsAC.Set(LookupFlagAC(key));
    Notify_000F989D(key < 340 || key > 367 ? 0x1DFA : 0x2022);
}

// ---- SUList<SX3PlayerFCItem> -----------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40000100} poke=0x4F000118:{0|0x40100100} poke=0x40100118:0
// PON_TEST: execute=0x00048606
template <> PON_FUNC(0x00048606) SUList<SX3PlayerFCItem>::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40000100} poke=0x4F000118:{0|0x40100100} poke=0x40100118:0
template <> PON_FUNC(0x0004862D) void SUList<SX3PlayerFCItem>::Clear() {
    ClearBody();
}

// The goal node's implicit constructor: constructs the payload, leaves the links.
// (The payload constructor returns `this`, as MSVC constructors do; its stub is
// told so because clang reuses that return value.)
// PON_TEST: conv=thiscall ret=ptr stub=0x0003DBA4:0x4F000100
PON_FUNC(0x00048675) void* __thiscall SX3PlayerGoalNode_Ctor(void* node) {
    return new (node) SX3PlayerGoalNode;
}

// PON_TEST: conv=thiscall args=bool ret=void poke=0x0030FDE8:{0|0x40000100} poke=0x4000013A:{0|1}
PON_FUNC(0x00048681) void CSX3Player::Reset(bool full) {
    m_playerActorID = -1;
    m_StoredPlayerActorID = -1;
    m_00 = 0;
    m_04 = 0;
    m_120 = 0;
    m_79 = false;
    m_11C = true;
    m_state = 0;
    m_scoreEnabled = false;
    m_countKills = false;
    m_teamFrames = 0;
    m_team = 0;
    m_48 = false;
    m_flags74 = 0;
    m_78 = false;
    m_8C = NULL;
    m_1AC = 0;
    m_1B0 = 0;
    m_1B4 = 0;
    m_1B8 = 0;
    m_7A = true;
    m_hasPoint7C = false;
    m_point7C.x = 0.0f;
    m_point7C.y = 0.0f;
    m_point7C.z = 0.0f;
    m_score = 0;
    m_90 = false;
    m_kills = 0;
    m_enemyKillTime = 0;
    m_playerKillTime = 0;
    if (full) {
        m_44 = 0;
        m_checkpoint[0] = 0;
        m_checkpoint[1] = 0;
        m_40 = 0;
        m_flags94 = 0;
        m_bits24 = 0;
        m_bits28 = 0;
    }
    if (g_levelState_0030FDE8 != NULL && !g_levelState_0030FDE8->m_3A)
        m_deaths = 0;
    m_goals.ReleaseAll();
}

// Per-frame update.
// PON_TEST: conv=thiscall ret=void seeds=128 use=gp use=dbg poke=0x40900144:{0|0x40A00000|0x40A00000}
// PON_TEST: poke=0x4F000148:{0|1|0|0} poke=0x4F00012C:{0|1} poke=0x4F000108:{0|3}
// PON_TEST: poke=0x4F000188:{0|1|2|0xFFFF|0x8000}
PON_FUNC(0x00048741) void CSX3Player::Update() {
    if (g_debugSettings->m_1AC != 0) {
        for (SX3UnlockEntry* e = s_unlockTable; e < s_unlockTable + 34; e++)
            m_flags98.Set(e->id);
    }
    if (g_gamePointers->playerActor == NULL || m_48)
        return;
    if (g_gamePointers->playerActor->m_team->m_id == m_team) {
        m_teamFrames++;
    } else {
        m_teamFrames = 0;
        m_team = g_gamePointers->playerActor->m_team->m_id;
    }
    if (m_state == 3)
        g_gamePointers->playerActor->m_flags4C8 |= 4;
    if (m_point7CFrames > 0 && --m_point7CFrames <= 0) {
        m_point7CFrames = 0;
        m_hasPoint7C = false;
        g_gamePointers->playerActor->m_flags4C8 &= ~4u;
    }
}

// PON_TEST: conv=thiscall args={0|0x40000100|0x40A00000},{0|0x40100100|0x40A00000},int ret=void seeds=256 use=gp
// PON_TEST: poke=0x4000026C:{0|0x40200000} poke=0x4020005C:{0|0x40300000}
// PON_TEST: poke=0x4010026C:{0|0x40400000} poke=0x4040005C:{0|0x40500000} stub=0x0009C2D5:{0|1}
// PON_TEST: poke=0x4F000118:{0|1}
PON_FUNC(0x00048804) void CSX3Player::HandleCharacterDeath(SX2Actor* pKilled, SX2Actor* pKilledBy, s32 unused) {
    if (pKilled == NULL || pKilled->m_brain == NULL || pKilled->m_brain->m_faction == NULL) {
        RimTrace("CSX3Player::HandleCharacterDeath -- pKilled missing some information. Skipping.\n");
        return;
    }
    if (pKilled == g_gamePointers->playerActor)
        m_deaths++;
    if (pKilledBy == NULL || pKilledBy->m_brain == NULL || pKilledBy->m_brain->m_faction == NULL) {
        RimTrace("CSX3Player::HandleCharacterDeath -- pKilledBy missing some information. Skipping.\n");
        return;
    }
    SX2Actor* player = g_gamePointers->playerActor;
    if (!player->m_brain->m_faction->CheckRelation(pKilled->m_brain->m_faction))
        return;
    m_enemyKillTime = g_gamePointers->m_004;
    if (pKilledBy != player)
        return;
    RecordPlayerKill();
    if (m_countKills)
        m_kills++;
}

// The messages name HandleCharacterDeath (copied in the original source).
// PON_TEST: conv=thiscall args={0|0x40000100},{0|0x40100100|0x40A00000},int ret=void seeds=256 use=gp
// PON_TEST: poke=0x4000026C:{0|0x40200000} poke=0x4020005C:{0|0x40300000}
// PON_TEST: poke=0x4010026C:{0|0x40400000} poke=0x4040005C:{0|0x40500000} stub=0x0009C2D5:{0|1}
// PON_TEST: poke=0x4F000110:{0|1}
PON_FUNC(0x000488AC) void CSX3Player::HandleCharacterHurt(SX2Actor* pHurt, SX2Actor* pHurtBy, s32 damage) {
    ActorFaction_0009C2D5* hurtFaction;
    if (pHurt == NULL || pHurt->m_brain == NULL || (hurtFaction = pHurt->m_brain->m_faction) == NULL) {
        RimTrace("CSX3Player::HandleCharacterDeath -- pHurt missing some information. Skipping.\n");
        return;
    }
    if (pHurtBy == NULL || pHurtBy->m_brain == NULL || pHurtBy->m_brain->m_faction == NULL) {
        RimTrace("CSX3Player::HandleCharacterDeath -- pHurtBy missing some information. Skipping.\n");
        return;
    }
    if (!m_scoreEnabled)
        return;
    SX2Actor* player = g_gamePointers->playerActor;
    if (pHurtBy != player)
        return;
    if (!player->m_brain->m_faction->CheckRelation(hurtFaction))
        return;
    AddScore(damage);
}

// Gives the player the items whose flags (0x25, 0x26, 0x28) are set.
// PON_TEST: conv=thiscall ret=void seeds=128 use=gp use=level stub=0x0003A4B6:{0|1} stub=0x000B2155:{0|0x40000100}
// PON_TEST: poke=0x40900144:{0|0x40A00000|0x40A00000|0x40A00000} poke=0x40A0016C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x4090013C:0x40E00000
PON_FUNC(0x0004892C) void CSX3Player::GiveFlaggedItems() {
    GamePointers* gp = g_gamePointers;
    s32 level = gp->level;
    if (level == 10 && gp->loadpoint == 9)
        return;
    if (level == 11 && gp->loadpoint == 7)
        return;
    if (level == 19)
        return;
    if (gp->playerActor == NULL || gp->playerActor->m_brain == NULL)
        return;
    if (m_flags98.IsSet(0x25)) {
        SX2Actor* item = SpawnActor_000B2155(0x110, g_gamePointers->playerActor->m_team->m_id,
                                             &g_gamePointers->m_13C->m_68, 0, 0, 1, 0, 0);
        if (item != NULL)
            m_inventory->Add(g_gamePointers->playerActor, item);
        m_flags98.Clear(0x25);
        m_flagsC0.Set(0x25);
    }
    if (m_flags98.IsSet(0x26)) {
        SX2Actor* item = SpawnActor_000B2155(0x111, g_gamePointers->playerActor->m_team->m_id,
                                             &g_gamePointers->m_13C->m_68, 0, 0, 1, 0, 0);
        if (item != NULL)
            m_inventory->Add(g_gamePointers->playerActor, item);
        m_flags98.Clear(0x26);
        m_flagsC0.Set(0x26);
    }
    if (m_flags98.IsSet(0x28)) {
        SX2Actor* item = SpawnActor_000B2155(0x113, g_gamePointers->playerActor->m_team->m_id,
                                             &g_gamePointers->m_13C->m_68, 0, 0, 1, 0, 0);
        if (item != NULL)
            m_inventory->Add(g_gamePointers->playerActor, item);
        m_flags98.Clear(0x28);
        m_flagsC0.Set(0x28);
    }
    if (m_flags98.IsSet(0x24))
        m_flagsC0.Set(0x24);
    if (m_flags98.IsSet(0x29))
        m_flagsAC.Set(5);
}

// Flags 44 and 45 of g_pPlayer (read through the global, not `this`).
// PON_TEST: conv=thiscall ret=void use=gp use=level poke=0x40900120:{0|5|10|11|19|19} poke=0x40900124:{0|1|7|9}
// PON_TEST: poke=0x40900144:{0|0x40A00000|0x40A00000|0x40A00000} poke=0x40A0016C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x002CF220:0x4F000100 poke=0x4F000194:{0|0x1000|0x2000|0x3000}
PON_FUNC(0x00048B10) void CSX3Player::ApplyLevelFlags() {
    GamePointers* gp = g_gamePointers;
    s32 level = gp->level;
    if (level == 10 && gp->loadpoint == 9)
        return;
    if (level == 11 && gp->loadpoint == 7)
        return;
    if (level == 19 && gp->loadpoint == 1)
        return;
    if (gp->playerActor == NULL)
        return;
    SX2ActorBrain* brain = gp->playerActor->m_brain;
    if (brain == NULL)
        return;
    if ((g_pPlayer->m_flags94 >> 12) & 1)
        brain->m_188 = 0;
    if ((g_pPlayer->m_flags94 >> 13) & 1)
        g_rimRunTime_0030F7B4.Fn_0012CC6A(1942.3721f, g_gamePointers->playerActor, -1);
}

// Number of actors of `team` (excluding AI flags 0x400200) that are enemies of
// the player.
// PON_TEST: conv=thiscall args={0|1|2} ret=int seeds=128 use=gp stub=0x000483C2:{0|1}
// PON_TEST: poke=0x4090014C:{0|0x40000100} poke=0x40900150:{0|0x40100100}
// PON_TEST: poke=0x40000180:{0|0x40200100} poke=0x40100180:0 poke=0x40200180:0
// PON_TEST: poke=0x40000278:{0|0x40300000} poke=0x40100278:{0|0x40300000} poke=0x40200278:{0|0x40300000}
// PON_TEST: poke=0x403005D4:{0|0x200|0x400000|0x100}
// PON_TEST: poke=0x400002A0:{0|0x40400000} poke=0x401002A0:{0|0x40400000} poke=0x402002A0:{0|0x40400000}
// PON_TEST: poke=0x40400004:{0|1|2}
PON_FUNC(0x00048BA5) s32 CSX3Player::CountEnemiesInTeam(s32 team) {
    s32 count = 0;
    for (SX2Actor* actor = g_gamePointers->m_14C; actor != NULL; actor = actor->m_next) {
        if (actor->m_ai != NULL && !(actor->m_ai->m_5D4 & 0x400200) && actor->m_team != NULL &&
            actor->m_team->m_id == team && IsEnemyOfPlayer(actor))
            count++;
    }
    for (SX2Actor* actor = g_gamePointers->m_150; actor != NULL; actor = actor->m_next) {
        if (actor->m_ai != NULL && !(actor->m_ai->m_5D4 & 0x400200) && actor->m_team != NULL &&
            actor->m_team->m_id == team && IsEnemyOfPlayer(actor))
            count++;
    }
    return count;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000120:{-1|0|5} stub=0x00048328:{0|0x40000100}
PON_FUNC(0x00048C56) void CSX3Player::SetPlayerToStoredPlayer() {
    if (m_StoredPlayerActorID == -1) {
        RimTrace("SX3Player::SetPlayerToStoredPlayer() m_StoredPlayerActorID == -1\n");
        return;
    }
    SX2Actor* actor = FindStoredPlayerActor(m_StoredPlayerActorID);
    if (actor == NULL) {
        RimTrace("SX3Player::SetPlayerToStoredPlayer() failed to find stored actor id %d\n", m_StoredPlayerActorID);
        return;
    }
    SetPlayerByActor(actor);
}

// While flag 3 is set: with IsPlayerFlag5D5() and platform bit 25, slows an
// actor within 225 units of the player (to 0.4 of its speed, then 0.9 per call
// until within 95 units, where it stops); otherwise restores a slowed actor's
// position.
// PON_TEST: conv=thiscall args=ptr,float ret=void seeds=512 use=gp use=actor
// PON_TEST: stub=0x0003A4B6:{0|1|1|1} stub=0x00048399:{0|1|1} poke=0x002EED68:{0|0x02000000|0x02000000}
// PON_TEST: poke=0x40000220:{0|0x40000000|0x7FC00000|0x42BE0000|0x42BE0001|0x42F00000|0x43610000|0x43610001}
// PON_TEST: poke=0x40A00220:0 poke=0x40A00224:0 poke=0x40A00228:0 poke=0x40000224:0 poke=0x40000228:0
// PON_TEST: poke=0x40000188:{0|2|0x200|0x202} poke=0x4000056C:{0|1} execute=0x00017DC0
PON_FUNC(0x00048C94) void CSX3Player::SlowActor(SX2Actor* actor, f32 unused) {
    if (!m_flags98.IsSet(3))
        return;
    if (IsPlayerFlag5D5() && (g_platformFlags_002EED68 & 0x02000000)) {
        SX2ActorMove* move = actor->m_move;
        if (!(g_s16Table_002FD364[move->m_36] > -300))
            return;
        u16 flags = move->m_flags;
        if (flags & 0x10)
            return;
        f32 distSq = (f32)Vec3_DistanceSq_00017DC0(&g_gamePointers->playerActor->m_120, &actor->m_120);
        if (distSq > 50625.0f)
            return;
        if (!(flags & 4)) {
            move->m_flags |= 4;
            actor->m_move->m_savedSpeed = actor->m_move->m_speed;
            actor->m_move->m_speed *= 0.4f;
            actor->m_flags88 |= 1;
        } else if (!(flags & 8)) {
            // MSVC: comiss 9025, d; jb -> a NaN distance also slows down.
            if (!(distSq <= 9025.0f)) {
                move->m_speed *= 0.9f;
            } else {
                move->m_flags |= 8;
                actor->m_move->m_speed = 0.0f;
            }
        }
    } else {
        SX2ActorMove* move = actor->m_move;
        if (!(move->m_flags & 0xC))
            return;
        actor->m_flags88 &= ~2u;
        move->m_flags |= 0x20;
        if (!(actor->m_flags88 & 0x200)) {
            if (actor->m_46C == 0) {
                actor->m_070 = actor->m_0E4;
                ActorSub40_Reset_00112280(&actor->m_040);
                CollisionWorld_Update_00107034(g_gamePointers->collisionWorld, actor, 0);
            } else {
                actor->m_0E4 = actor->m_070;
            }
        } else {
            u32 y = *(u32*)&actor->m_pos.y;
            *(u32*)&actor->m_0E4.y = y;
            *(u32*)&actor->m_070.y = y;
        }
    }
}

// Recomputes m_44 of g_pPlayer and sets two values of the player's actor to
// m_44 * 20/3 (read and written through the global, not `this`).
// PON_TEST: conv=thiscall ret=void use=gp poke=0x002CF220:0x4F000100
PON_FUNC(0x00048E48) void CSX3Player::UpdateValue44() {
    s32 value = g_pPlayer->ComputeValue44();
    g_pPlayer->m_44 = value;
    f32 scaled = (f32)value * 6.6666665f;
    g_gamePointers->playerActor->m_3D4 = scaled;
    g_gamePointers->playerActor->m_3D0 = scaled;
}

// "goals": the list at this+0xDC with three nodes 0x40000100 -> 0x40000200 -> 0x40000300.
// PON_FIXTURE goals: poke=0x4F0001E4:{0|0x40000100} poke=0x40000118:{0|0x40000200} poke=0x40000218:{0|0x40000300}
// PON_FIXTURE goals: poke=0x40000318:0 poke=0x4000010C:{1|2} poke=0x4000020C:{2|3} poke=0x4000030C:{3|4}

// PON_TEST: conv=thiscall args={1|2|3|4|5} ret=void use=goals
PON_FUNC(0x00048E91) void CSX3Player::SetGoalDone(s32 id) {
    for (SX3PlayerGoalNode* node = m_goals.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_id == id) {
            node->m_data.m_done = true;
            return;
        }
    }
}

// PON_TEST: conv=thiscall args={1|2|3|4|5} ret=bool use=goals
PON_FUNC(0x00048EB2) bool CSX3Player::IsGoalDone(s32 id) {
    for (SX3PlayerGoalNode* node = m_goals.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_id == id)
            return node->m_data.m_done;
    }
    return false;
}

// MSVC's compiler-generated "vector deleting destructor" of the goal node
// (`delete[]` calls it with 3: the count is in the word before the array).
// clang generates none for a class without a virtual destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x00048ED4) void* __thiscall SX3PlayerGoalNode_VectorDeletingDtor(SX3PlayerGoalNode* nodes, u32 flags) {
    if (flags & 2) {
        s32* cookie = (s32*)nodes - 1;
        SU_EhVectorDestructorIterator(nodes, sizeof(SX3PlayerGoalNode), *cookie, SX3PlayerGoalNode_Dtor);
        if (flags & 1)
            operator delete(cookie);
        return cookie;
    }
    SX3PlayerGoalNode_Dtor(nodes);
    if (flags & 1)
        operator delete(nodes);
    return nodes;
}

// ---- SUList<SX3PlayerGoal> -------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,{0|1|2|3|10} ret=void stub=0x00046D5B:{0|0x40400000}
template <> PON_FUNC(0x00048F1F) void SUList<SX3PlayerGoal>::AllocNodes(SX3PlayerGoalNode** out, s32 count) {
    AllocNodesBody(out, count);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00048FBF) void CSX3Player::ResetForLevel() {
    Reset(false);
    GiveFlaggedItems();
    ApplyLevelFlags();
    m_flags98.ClearRange(0x40, 0x47);
    m_120 = 0;
}

// PON_TEST: conv=thiscall ret=int use=gp
PON_FUNC(0x00048FEF) s32 CSX3Player::CountEnemiesInPlayerTeam() {
    return CountEnemiesInTeam(g_gamePointers->playerActor->m_team->m_id);
}

// PON_TEST: conv=thiscall ret=int use=gp poke=0x4090013C:0x40E00000 poke=0x40E0004C:{0|1|2|3|-1}
PON_FUNC(0x00049009) s32 CSX3Player::CountEnemiesInAllTeams() {
    GamePointers13C* level = g_gamePointers->m_13C;
    GamePointers13CTeam* team = level->m_teams;
    s32 count = level->m_teamCount;
    s32 total = 0;
    for (s32 i = 0; i < count; i++)
        total += CountEnemiesInTeam(team[i].m_id);
    return total;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40000100} poke=0x4F000118:{0|0x40100100} poke=0x40100118:0
// PON_TEST: execute=0x00049049
template <> PON_FUNC(0x00049049) SUList<SX3PlayerGoal>::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00049070) CSX3Player::~CSX3Player() {
    // `delete m_data`: MSVC calls operator delete without a NULL test for a
    // type without destructor.
    operator delete(m_data);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40000100} poke=0x4F000118:{0|0x40100100} poke=0x40100118:0
template <> PON_FUNC(0x000490B8) void SUList<SX3PlayerGoal>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00049100) void CSX3Player::Shutdown() {
    FreeInventory();
    m_goals.Clear();
    m_flags98.ClearRange(0x40, 0x47);
    m_120 = 0;
}

// PON_TEST: conv=thiscall args={0|1|10} ret=void seeds=128 poke=0x4F000100:{0|0x40000100}
// PON_TEST: poke=0x4F000118:{0|0|0x40100100} poke=0x4F00011C:{0|1} stub=0x00046D5B:{0|0x40400000|0x40400000}
template <> PON_FUNC(0x0004912B) void SUList<SX3PlayerGoal>::AddBlock(s32 count) {
    AddBlockBody(count);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000491E5) CSX3Player::CSX3Player() {
    m_data = new (SX3PLAYER_FILE, 478) SX3PlayerData;
    Reset(true);
}

// PON_TEST: conv=thiscall ret=ptr seeds=128 poke=0x4F000114:{0|0x40000100} poke=0x40000118:{0|0x40000200}
// PON_TEST: poke=0x4F000118:{0|0x40100100} poke=0x40100114:{0|0x40100200} poke=0x40100118:0 poke=0x4010011C:{0|1}
// PON_TEST: poke=0x4F00011C:{0|1}
template <> PON_FUNC(0x00049274) SX3PlayerGoalNode* SUList<SX3PlayerGoal>::GetFreeNode() {
    return GetFreeNodeBody();
}

// `this` is an iterator {node, list}: list at 0x40000100, node 0 or 0x40100100.
// PON_TEST: conv=thiscall ret=ptr seeds=128 poke=0x4F000100:{0|0x40100100} poke=0x4F000104:0x40000100
// PON_TEST: poke=0x40000108:{0|0x40200100} poke=0x4000010C:{0|0x40300100} poke=0x40100114:{0|0x40400100}
// PON_TEST: stub=0x00049274:0x40500100
template <> PON_FUNC(0x000492B7) SX3PlayerGoalNode* SUList<SX3PlayerGoal>::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall args=int,int,int ret=void seeds=128 execute=0x000492B7,0x00049274
// PON_TEST: poke=0x4F0001F0:{0|0x40000100} poke=0x40000118:0 poke=0x4F0001F4:0 poke=0x4F0001F8:0
// PON_TEST: poke=0x4F0001E4:{0|0x40100100} poke=0x4F0001E8:{0|0x40200100}
PON_FUNC(0x00049327) void CSX3Player::AddGoal(s32 kind, s32 id, s32 value) {
    SX3PlayerGoalNode* node = m_goals.Append();
    node->m_data.m_kind = kind;
    node->m_data.m_id = id;
    node->m_data.m_value = value;
}

// ---- the list set at 0x002F3200 -----------------------------------------------------------
// "listdtor": a list at this with a pool and a chained block (whose own next is NULL).
// PON_FIXTURE listdtor: poke=0x4F000100:{0|0x40000100} poke=0x4F000118:{0|0x40100100} poke=0x40100118:0

// PON_TEST: conv=thiscall ret=void use=listdtor execute=0x00049356
template <> PON_FUNC(0x00049356) SUList<ListItem_49356>::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=void use=listdtor execute=0x0004937D
template <> PON_FUNC(0x0004937D) SUList<ListItem_4937D>::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=void use=listdtor execute=0x000493A4
template <> PON_FUNC(0x000493A4) SUList<ListItem_493A4>::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=void use=listdtor execute=0x000493CB
template <> PON_FUNC(0x000493CB) SUList<ListItem_493CB>::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=void use=listdtor
template <> PON_FUNC(0x000493F2) void SUList<ListItem_493A4>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004943A) SX3ListSet_002F3200::~SX3ListSet_002F3200() {
}

// PON_TEST: conv=thiscall ret=void use=listdtor
template <> PON_FUNC(0x0004948B) void SUList<ListItem_49356>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=void use=listdtor
template <> PON_FUNC(0x000494D3) void SUList<ListItem_4937D>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=void use=listdtor
template <> PON_FUNC(0x0004951B) void SUList<ListItem_493CB>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00049563) SX3ListSet_002F3200::SX3ListSet_002F3200() {
    m_00 = false;
}
