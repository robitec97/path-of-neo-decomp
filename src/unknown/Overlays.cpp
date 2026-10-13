// Overlays.cpp - the game's HUD and menu overlays (Louie files with game code):
// subtitles, health bars, weapon selector, reticle, focus bar, FMV files,
// animated button icons, pause menu, prompts, start screen, choice prompt, and
// the option hooks of the options screen (functions 0x000F5DB3-0x000F9BBB).
// See Overlays.h for the classes and what is known about the Louie library.
#include "unknown/Overlays.h"

#include <pon/crt.h>

#include "Matrix/Shared/General/SX2Game.h"
#include "unknown/Inventory.h"
#include "unknown/RimTrace.h"
#include "unknown/WeaponStats.h"

extern "C" {
char* strcpy(char* dst, const char* src);
char* strstr(const char* s, const char* sub);
int tolower(int c);
int sprintf(char* buffer, const char* format, ...);
}

// ---- the Louie library ----------------------------------------------------------------------------
PON_REF(0x001396D9, &LouieFile::GetHookValue);
PON_REF(0x001396EE, &LouieFile::GetFloatHookValue);
PON_REF(0x00139A0F, &LouieFile::SendEvent);
PON_REF(0x0013A465, &LouieFile::FindObject);
PON_REF(0x001384DA, &LouieFile::SetActive);
PON_REF(0x001398EC, &LouieFile::Restart_001398EC);
PON_REF(0x0013AA36, &LouieFile::Animate_0013AA36);
PON_REF(0x0013C2F7, &LouieFile::GetMaterial_0013C2F7);
// LouieFile's constructor, destructor and the virtual methods called directly are
// mapped in config/symbols.d/Overlays.tsv.
PON_REF(0x0013C5D0, &LouieTreeIter::Begin);
PON_REF(0x0013FFAC, &LouieTreeIter::Next);
PON_REF(0x000A8DD9, &LouieMovieList::GetMovie);
PON_REF(0x000A896F, &LouieMovie_GetMaterial_000A896F);
PON_REF(0x00145F36, &LouieRenderObject::GetColour);
PON_REF(0x00146C9C, &LouieRenderObject::SetColour);
PON_REF(0x00138922, &LouieButton::GetName);
PON_REF(0x0014078A, &LouieMap::Lookup);
PON_REF(0x000A8DC3, &LouieTree::GetTotalCount);
PON_REF(0x0003A84C, &LouiePad::IsPressed);
PON_REF(0x00144DA7, &LouieManager::FindFile);
PON_REF(0x00145551, &LouieManager::LoadFile);
PON_REF(0x00145A2D, &LouieManager::StartFile);
PON_REF(0x00145AB5, &LouieManager::StopFile);
PON_REF(0x00145886, &LouieManager::Pause);
PON_REF(0x001459D3, &LouieManager::ReleaseFocus_001459D3);
PON_REF(0x00144839, &LouieManager::SetVibration_00144839);
PON_REF(0x00144A1D, &LouieManager_GetWeaponSelector_00144A1D);
PON_REF(0x00145DBD, &LouieManager_StopFileById_00145DBD);
PON_REF(0x00144F56, &LouieManager_FindFile4_00144F56);
PON_REF(0x00145B7C, &LouieManager_ShowFile_00145B7C);
PON_REF(0x002EFB4C, &g_louieManager_002EFB4C);
// The language names ("English", ...; 11 entries, out of range gives the first).
const char* Louie_GetLanguageName_00138460(s32 language);
PON_REF(0x00138460, &Louie_GetLanguageName_00138460);
// Schedules a level load ("ScheduleLoadLevel: [%d,%d]").
void ScheduleLoadLevel_001383B3(s32 level, s32 loadpoint, s32 a3, s32 a4);
PON_REF(0x001383B3, &ScheduleLoadLevel_001383B3);

// SUList / SU_LinkList members compiled elsewhere (folded copies).
template <> void SU_LinkList<PendingPrompt>::Clear();
template <> void SU_LinkList<ChoiceEntry>::Clear();
PON_REF(0x0014A9F7, &SU_LinkList<PendingPrompt>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<ChoiceEntry>::Clear);
// Unlinks and deletes the head node (0x000A51CA; not part of SU_LinkList.h's API).
void __thiscall SULinkList_RemoveHead_000A51CA(SU_LinkList<PendingPrompt>* list);
PON_REF(0x000A51CA, &SULinkList_RemoveHead_000A51CA);

// ---- the game -------------------------------------------------------------------------------------
// The max health of an actor (actor+0x3C4 for some classes, else its AI's +0x28),
// returned in ST0 (stored as a float by every caller here).
f32 Actor_GetMaxHealth_0013D100(HudActor* actor);
PON_REF(0x0013D100, &Actor_GetMaxHealth_0013D100);
// The weapons in an actor's hands (+0x420 right, +0x41C left) and the ones a
// switch will take (+0x42C right, +0x428 left); NULL for no actor.
HudActor* Actor_GetRightWeapon_000B4D13(HudActor* actor);
HudActor* Actor_GetLeftWeapon_000B4CF3(HudActor* actor);
HudActor* Actor_GetPendingLeft_000B4D23(HudActor* actor);
HudActor* Actor_GetPendingRight_000B5049(HudActor* actor);
PON_REF(0x000B4D13, &Actor_GetRightWeapon_000B4D13);
PON_REF(0x000B4CF3, &Actor_GetLeftWeapon_000B4CF3);
PON_REF(0x000B4D23, &Actor_GetPendingLeft_000B4D23);
PON_REF(0x000B5049, &Actor_GetPendingRight_000B5049);
// Equips the player's inventory slot (the Louie hook behind the weapon switch).
void Player_EquipSlot_0013D4E6(s32 a1, s32 a2, s32 slot, u8 a4);
PON_REF(0x0013D4E6, &Player_EquipSlot_0013D4E6);
// Weapon_IsGun (WeaponStats.h) as the HUD tests it: only AL is a result.
u8 Weapon_IsGunByte_00049856(s32 type, BOOL withPistols);
PON_REF(0x00049856, &Weapon_IsGunByte_00049856);
// Finds an actor by the two ids an NPC health bar keeps.
HudActor* Actor_Find_0002B575(GamePointers* gp, s32 a, s32 b);
PON_REF(0x0002B575, &Actor_Find_0002B575);
// actor->+0x178->+0x864 + 0x10 (thiscall on the actor).
HudFocusInfo* __thiscall Actor_GetFocusInfo_000AF102(HudActor* actor);
PON_REF(0x000AF102, &Actor_GetFocusInfo_000AF102);
// A stat of an actor's class table (row from +0x5C->+0x98), returned in ST0.
f32 Brain_GetStat_00021E6B(void* stats, s32 index);
PON_REF(0x00021E6B, &Brain_GetStat_00021E6B);
// Clears the pads' state (0x0003AC87) before a level restart.
void Pad_ResetAll_0003AC87();
PON_REF(0x0003AC87, &Pad_ResetAll_0003AC87);
// Menu events of the choice prompt outside 100..199 (cdecl; event, file).
void Game_OnMenuEvent_0002BCF4(s32 event, LouieFile* file);
PON_REF(0x0002BCF4, &Game_OnMenuEvent_0002BCF4);
// CLoadSaveManager::OnOverlayEvent (LoadSaveManager.h) on the manager's +0x20.
struct HudLoadSave {
    void OnOverlayEvent(s32 event, LouieFile* file);   // 0x0003D10E
};
PON_REF(0x0003D10E, &HudLoadSave::OnOverlayEvent);
// The camera blender of the viewport (AnimEd/Camera.h CCamBlender::FindCamera).
struct HudCamBlender {
    void* FindCamera(s32 id, bool create, f32 blend);   // 0x00054C97
};
PON_REF(0x00054C97, &HudCamBlender::FindCamera);
struct HudViewport {
    u8 m_000[0x2AC];
    HudCamBlender* m_camBlender;   // 0x2AC
};
extern HudViewport* g_hudViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_hudViewport_002EEC5C);
// The NP3 sound engine (created on first use by 0x00022E10) and its volumes.
struct HudSoundEngine {
    s32 SetVolume(s32 channel, f32 volume);   // 0x000CABB9: clamped to 0.0001..1
};
PON_REF(0x000CABB9, &HudSoundEngine::SetVolume);
s32 NP3_Create_00022E10();
PON_REF(0x00022E10, &NP3_Create_00022E10);
extern HudSoundEngine* g_np3_002EA6D8;
PON_REF(0x002EA6D8, &g_np3_002EA6D8);
// The pad configuration (+0x30: the weapon switch button; 4 without one).
struct HudPadConfig {
    u8 m_00[0x30];
    s32 m_switchButton;
};
extern HudPadConfig* g_padConfig_002FBE10;
PON_REF(0x002FBE10, &g_padConfig_002FBE10);

// Game option globals: the language (index into 0x00138460's names; 0..11) and
// the subtitles switch (byte), the RIM pause flag (byte), the pause menu state.
extern s32 g_language_002EF59C;
PON_REF(0x002EF59C, &g_language_002EF59C);
extern u8 g_subtitles_002EF5A8;
PON_REF(0x002EF5A8, &g_subtitles_002EF5A8);
extern u8 g_rimPaused_002EEC95;
PON_REF(0x002EEC95, &g_rimPaused_002EEC95);
extern s32 g_pauseState_002EED34;
PON_REF(0x002EED34, &g_pauseState_002EED34);
// The FMV files seen (save game + 0x7E0: 100 words of bits, file id >> 5 / & 31).
extern u32 g_fmvSeen_002F0340[100];
PON_REF(0x002F0340, &g_fmvSeen_002F0340);
// The text tables of the subtitles (map of maps) and of the button icons.
extern LouieTree g_textTable_0030F914;
PON_REF(0x0030F914, &g_textTable_0030F914);
extern LouieTree g_buttonIconTable_0030F93C;
PON_REF(0x0030F93C, &g_buttonIconTable_0030F93C);
// An option (0..11) restored to -1 by the options backup (case 6).
PON_DATA(0x002D5EE8) s32 g_option_002D5EE8 = -1;

// ---- statics of this file -------------------------------------------------------------------------
PON_DATA(0x0030B8F8) s32 g_overlayFlag_0030B8F8;
PON_DATA(0x0030B8FC) CHealthBarOverlay* CHealthBarOverlay::s_instance;
PON_DATA(0x0030B900) s32 CNPCHealthBarOverlay::s_count;
PON_DATA(0x0030B910) s32 g_startScreenTimer_0030B910;
PON_DATA(0x0030B948) s32 g_goalScroll_0030B948;
PON_DATA(0x0030B94C) s32 CStaticPromptOverlay::s_count;
PON_DATA(0x0030B950) StaticPrompt CStaticPromptOverlay::s_prompts[10];
PON_DATA(0x0030B9C8) SU_LinkList<PendingPrompt> CPromptManager::s_pending;
PON_DATA(0x002D5EEC) s32 CPromptManager::s_answer = -1;

// The options saved while the options screen is open (0x000F8AE6 / 0x000F8C27).
struct OptionsBackup {
    s32 m_264;     // 0x00
    u8 m_244;      // 0x04
    u8 m_05[3];
    s32 m_220;     // 0x08
    s32 m_224;     // 0x0C
    s32 m_22C;     // 0x10
    s32 m_230;     // 0x14
    u8 m_270;      // 0x18
    u8 m_234;      // 0x19
    u8 m_238;      // 0x1A
    u8 m_268;      // 0x1B
    u8 m_23C;      // 0x1C
    u8 m_1D[3];
    s32 m_254;     // 0x20
    u8 m_25C;      // 0x24
    u8 m_25[3];
    s32 m_260;     // 0x28
    u8 m_274;      // 0x2C
    u8 m_2D[2];
    u8 m_278;      // 0x2F
};
PON_SIZE(OptionsBackup, 0x30);
PON_DATA(0x0030B914) OptionsBackup g_optionsBackup_0030B914;

// .rdata tables (passed by address or indexed by the code).
// Reticle curves shown per reticle type: first and last child index.
PON_RDATA(0x0029E080) const s32 kReticleCurveRange[8][2] = {
    {1, 7}, {0x14, 0x14}, {0xC, 0xE}, {9, 0xB}, {0xF, 0x13}, {0x15, 0x1A}, {0x1B, 0x1C}, {0x1D, 0x1F},
};
// Hooks of the focus bar's scale per focus stage 1..14 (background, bar).
PON_RDATA(0x0029E0C0) const s32 kFocusBackgroundScaleHooks[14] = {
    0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x32, 0x33,
};
PON_RDATA(0x0029E0F8) const s32 kFocusScaleHooks[14] = {4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 14, 15};
// Events of the goal lines of file 4, the choice prompt's text and colour hooks.
PON_RDATA(0x0029E778) const s32 kGoalLineEvents[5] = {6, 7, 8, 9, 10};
PON_RDATA(0x0029E78C) const s32 kChoiceTextHooks[6] = {0, 1, 2, 3, 4, 5};
PON_RDATA(0x0029E7A4) const s32 kChoiceColourHooks[4] = {7, 8, 9, 10};

static inline HudActor* PlayerActor() {
    return (HudActor*)g_gamePointers->playerActor;
}
static inline Inventory* PlayerInventory() {
    return (Inventory*)g_pPlayer->m_inventory;
}
// The object embedded in a node of an object tree.
static inline LouieObject* NodeObject(SUTreeNode* node) {
    return (LouieObject*)((u8*)node + 0x14);
}
static inline void* NodeWord(SUTreeNode* node, u32 offset) {
    return *(void**)((u8*)node + offset);
}

// ---- test fixtures --------------------------------------------------------------------------------
// "mgr": the Louie manager at 0x40800000; "hooks": GetHookValue / GetFloatHookValue
// give slots at 0x40E00000 / 0x40E10000 (ints 0/1/-1, floats with fractions).
// PON_FIXTURE mgr: poke=0x002EFB4C:0x40800000
// PON_FIXTURE hooks: stub=0x001396D9:{0x40E00000|0x40E00010} poke=0x40E00000:{0|1|-1|5} poke=0x40E00010:{0|1|2}
// PON_FIXTURE fhooks: stub=0x001396EE:{0x40E10000|0x40E10010} poke=0x40E10000:{0x3F800000|0x3E99999A|0xBF000000|0}
// PON_FIXTURE fhooks: poke=0x40E10010:{0x40400000|0x3DCCCCCD|0x7FC00000}
// "player": gamepointers at 0x40A00000 with the player actor 0x40B00000.
// PON_FIXTURE player: poke=0x002EEC54:0x40A00000 poke=0x40A00144:{0x40B00000|0x40B00000|0x40B00000|0}

// ==== file statics, CInteractOverlay ===============================================================

// Never set to anything but 0 in this build.
// PON_TEST: ret=bool poke=0x0030B8F8:{0|1}
PON_FUNC(0x000F5DB3) bool Overlays_ClearFlag_000F5DB3() {
    g_overlayFlag_0030B8F8 = 0;
    return true;
}

// PON_TEST: ret=void poke=0x0030B8F8:{0|1|-1}
PON_FUNC(0x000F5DBD) void Overlays_ResetFlag_000F5DBD() {
    if (g_overlayFlag_0030B8F8 != 0)
        g_overlayFlag_0030B8F8 = 0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F5DCE) CInteractOverlay::CInteractOverlay() {}

// Signals the active file 0x91 (hypothesis: the interact prompt).
// PON_TEST: ret=void use=mgr,hooks stub=0x00144DA7:{0|0x40300100|0x40300100}
// PON_TEST: poke=0x4030035C:{0|1|0x101|0xFE}
PON_FUNC(0x000F5DE0) void Overlays_SignalInteract_000F5DE0() {
    LouieFile* file = g_louieManager_002EFB4C->FindFile(0x91, 0);
    if (file != NULL && (file->m_flags & 1)) {
        file->SendEvent(1, 0);
        *file->GetHookValue(0) = 1;
    }
}

// ==== CSubtitleOverlay (1/2) =======================================================================
// "queue": read/write indices (bytes 0x2C0/0x2C1) and five {text id, frames}
// entries from 0x2C2: free (-2), cancelled (-1) or shown for 0..0xFF frames.
// PON_FIXTURE queue: poke=0x4F0003C0:{0x00000000|0x00070100|0xFFFF0000|0xFFFE0203|0xFFFF0401|0x00070404}
// PON_FIXTURE queue: poke=0x4F0003C4:{0x00080000|0xFFFF001F|0xFFFE001E|0x00090005}
// PON_FIXTURE queue: poke=0x4F0003C8:{0x00090000|0xFFFF0020|0xFFFE0003}
// PON_FIXTURE queue: poke=0x4F0003CC:{0x000A0000|0xFFFF00FF|0xFFFE0001}
// PON_FIXTURE queue: poke=0x4F0003D0:{0x00060000|0xFFFF0021|0xFFFE0010}
// PON_FIXTURE queue: poke=0x4F0003D4:{0|5|0x1F}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F5E1E) void CSubtitleOverlay::ClearQueue() {
    m_write = 0;
    m_read = 0;
    for (s32 i = 0; i < 5; i++) {
        m_queue[i].m_textId = -2;
        m_queue[i].m_frames = 0;
    }
}

// PON_TEST: conv=thiscall ret=int use=queue
PON_FUNC(0x000F5E45) BOOL CSubtitleOverlay::IsQueueEmpty() {
    return m_queue[m_read].m_textId == -2;
}

// Full when not empty and the indices meet.
// PON_TEST: conv=thiscall args={-1|7|0x12345} ret=void seeds=96 use=queue execute=0x000F5E45
PON_FUNC(0x000F5E5D) void CSubtitleOverlay::Queue(s32 textId) {
    if (textId == -1)
        return;
    if (!IsQueueEmpty() && m_read == m_write)
        return;
    m_queue[m_write].m_textId = (s16)textId;
    m_queue[m_write].m_frames = 0;
    if (++m_write == 5)
        m_write = 0;
}

// PON_TEST: conv=thiscall ret=void use=queue execute=0x000F5E45
PON_FUNC(0x000F5EA9) void CSubtitleOverlay::Pop() {
    if (!IsQueueEmpty()) {
        m_queue[m_read].m_textId = -2;
        m_queue[m_read].m_frames = 0;
        if (++m_read == 5)
            m_read = 0;
    }
}

// PON_TEST: conv=thiscall args={-1|7|8|9|5|0x10006|-2} ret=void seeds=96 use=queue
PON_FUNC(0x000F5EDC) void CSubtitleOverlay::Cancel(s32 textId) {
    if (textId == -1)
        return;
    for (s32 i = 0; i < 5; i++) {
        if (m_queue[i].m_textId == textId) {
            if (m_queue[i].m_frames < 30)
                RimTrace("WARNING -- Subtitle for text ID %d being cancelled after only %d frames\n", textId,
                         (s32)m_queue[i].m_frames);
            m_queue[i].m_textId = -1;
            return;
        }
    }
}

// Shows the subtitle at the read index once, counts its frames, and drops a
// cancelled one after 30 frames.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 use=queue,hooks execute=0x000F5E45,0x000F5EA9
PON_FUNC(0x000F5F31) void CSubtitleOverlay::Update(LouiePad* pad) {
    if (IsQueueEmpty())
        return;
    s16 textId = m_queue[m_read].m_textId;
    if (textId == -1) {
        if (m_queue[m_read].m_frames > 30) {
            Pop();
            *GetHookValue(0) = -1;
            SendEvent(1, 0);
            return;
        }
    } else if (m_queue[m_read].m_frames == 0) {
        *GetHookValue(0) = textId;
        SendEvent(1, 0);
    }
    m_queue[m_read].m_frames++;
}

// PON_TEST: conv=thiscall ret=void use=hooks
PON_FUNC(0x000F5FB4) void CSubtitleOverlay::Reset() {
    ClearQueue();
    *GetHookValue(0) = -1;
    SendEvent(1, 0);
}

// The file restarts itself when its animation ends.
// PON_TEST: conv=thiscall ret=void use=mgr
PON_FUNC(0x000F5FD5) void CSubtitleOverlay::OnFinished() {
    g_louieManager_002EFB4C->m_subtitles = this;
    g_louieManager_002EFB4C->StartFile(this, 0, 1);
    Reset();
}

// ==== CHealthBarOverlay (1/2) ======================================================================

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F5FF8) void CHealthBarOverlay::Init() {
    m_health = -1.0f;
    m_potentialHealth = -1.0f;
    m_2CC = -1.0f;
    m_2C8 = -1.0f;
    s_instance = this;
}

// Above 1500 the bar is 1.5 times as long; otherwise max health / 1000
// (unrounded x87 product).
// PON_TEST: conv=thiscall args={0x44BB8000|0x44BB8001|0x447A0000|0x3F800000|0x42C80000|0x7FC00000|0x461C4000|0x3E99999A} ret=double
PON_FUNC(0x000F6027) x87 CHealthBarOverlay::ScaleMaxHealth(f32 maxHealth) {
    if (maxHealth > 1500.0f)
        return 1.5f;
    return (x87)maxHealth * (x87)0.001f;
}

// "health": the player's health (0x40B003C0) and, as his class (+0x144 -> +0x28)
// is 0xD, 0x11 or 0x14, his max health (0x40B003C4: 1000 gives a scale of
// exactly 1, 1600 the 1.5 cap); Actor_GetMaxHealth and ScaleMaxHealth run.
// PON_FIXTURE health: poke=0x40B003C0:{0x42C80000|0x3F800000|0x41200000|0x7FC00000|0} poke=0x40B00144:0x40B10000
// PON_FIXTURE health: poke=0x40B10028:{0xD|0x11|0x14} poke=0x40B003C4:{0x447A0000|0x447A0000|0x44C80000|0x42C80000|0|0x7FC00000}
// PON_FIXTURE health: execute=0x000F6027,0x0013D100

// The health ratio times the full width (float hook 2), scaled by the max health;
// event 4 once the ratio falls to the threshold (float hook 3, flag hook 3).
// PON_TEST: conv=thiscall ret=float seeds=128 use=player,hooks,fhooks,health
PON_FUNC(0x000F604B) f32 CHealthBarOverlay::CalculateHealthBarWidth() {
    f32 maxHealth = Actor_GetMaxHealth_0013D100(PlayerActor());
    if (maxHealth == 0.0f) {
        RimTrace("Warning:  Max Health for Neo is 0.\n");
        return 0.0f;
    }
    f32 scale = (f32)ScaleMaxHealth(maxHealth);
    f32 ratio = PlayerActor()->m_health / maxHealth;
    s32* low = GetHookValue(3);
    if (*GetFloatHookValue(3) >= ratio) {
        if (*low == 0)
            SendEvent(4, 0);
    } else {
        *low = 0;
    }
    f32 width = ratio * *GetFloatHookValue(2);
    if (scale != 1.0f)
        width = width * scale;
    return width;
}

// PON_TEST: conv=thiscall args=float ret=void use=fhooks
PON_FUNC(0x000F6125) void CHealthBarOverlay::SetHealthBarWidth(f32 width) {
    *GetFloatHookValue(0) = width;
    SendEvent(1, 0);
}

// PON_TEST: conv=thiscall ret=void use=player stub=0x000F604B:float
PON_FUNC(0x000F6148) void CHealthBarOverlay::UpdateHealth() {
    m_health = PlayerActor()->m_health;
    SetHealthBarWidth(CalculateHealthBarWidth());
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=void use=hooks
PON_FUNC(0x000F6174) void CHealthBarOverlay::PlayHit(s32 direction) {
    *GetHookValue(4) = m_hitLabels[direction];
    SendEvent(7, 0);
}

// PON_TEST: conv=thiscall ret=float seeds=128 use=player,hooks,fhooks,health
PON_FUNC(0x000F619A) f32 CHealthBarOverlay::CalculatePotentialHealthBarWidth() {
    f32 maxHealth = Actor_GetMaxHealth_0013D100(PlayerActor());
    if (maxHealth == 0.0f) {
        RimTrace("Warning:  CHealthBarOverlay::CalculatePotentialHealthBarWidth.  Max Health for Neo is 0.\n");
        return 0.0f;
    }
    f32 scale = (f32)ScaleMaxHealth(maxHealth);
    f32 ratio = PlayerActor()->m_potentialHealth / maxHealth;
    f32 width = *GetFloatHookValue(2) * ratio;
    if (scale != 1.0f)
        width = width * scale;
    return width;
}

// PON_TEST: conv=thiscall args=float ret=void use=fhooks
PON_FUNC(0x000F623A) void CHealthBarOverlay::SetPotentialHealthBarWidth(f32 width) {
    *GetFloatHookValue(1) = width;
    SendEvent(2, 0);
}

// ==== CWeaponSelectorOverlay (1/3) =================================================================

// Event 0xC when told so or when a hand's weapon type changed.
// PON_TEST: conv=thiscall args={0|1},{0|0x40100100},{0|0x40200100} ret=void seeds=96
// PON_TEST: poke=0x40100248:{5|6} poke=0x40200248:{7|8} poke=0x4F0003D4:{5|7|-1} poke=0x4F0003D8:{7|8|-1}
PON_FUNC(0x000F625D) void CWeaponSelectorOverlay::SetHands(BOOL changed, HudActor* right, HudActor* left) {
    BOOL differs = FALSE;
    if (right != NULL) {
        if (right->m_type != m_rightType) {
            m_rightType = right->m_type;
            differs = TRUE;
        }
    } else {
        m_rightType = -1;
    }
    if (left != NULL) {
        if (left->m_type != m_leftType) {
            m_leftType = left->m_type;
            differs = TRUE;
        }
    } else {
        m_leftType = -1;
    }
    if (changed || differs)
        SendEvent(0xC, 0);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F62C2) void CWeaponSelectorOverlay::ResetState() {
    m_2C0 = -1;
    m_ammo = -1;
    m_rightType = -1;
    m_leftType = -1;
}

// Cycles the player's inventory slot (direction 8: next, otherwise previous)
// unless a switch is pending.
// "inv": the player's inventory 0x40C00000 with 0..3 items.
// PON_FIXTURE inv: poke=0x002CF220:0x40C10000 poke=0x40C100D8:0x40C00000 poke=0x40C00028:{0|1|2|3}
// PON_TEST: conv=thiscall args={8|2} ret=int seeds=128 use=player,inv
// PON_TEST: stub=0x000B4D13:{0|0x40300000|0x40300000} stub=0x000B5049:{0|0x40300000|0x40300000|0x40310000}
// PON_TEST: stub=0x000B4CF3:{0|0x40320000} stub=0x000B4D23:{0|0x40320000|0x40320000}
// PON_TEST: out=0x0003B0E9:1:{0|1|2} stub=0x0003B089:{0|0x40330000|0x40330000}
PON_FUNC(0x000F62DE) BOOL CWeaponSelectorOverlay::ChangeCurrentWeapon(s32 direction) {
    HudActor* right = Actor_GetRightWeapon_000B4D13(PlayerActor());
    HudActor* pendingRight = Actor_GetPendingRight_000B5049(PlayerActor());
    HudActor* left = Actor_GetLeftWeapon_000B4CF3(PlayerActor());
    HudActor* pendingLeft = Actor_GetPendingLeft_000B4D23(PlayerActor());
    if (right != pendingRight || left != pendingLeft) {
        RimTrace("CWeaponSelectorOverlay::ChangeCurrentWeapon.  Already scheduled a weapon switch.  Skipping "
                 "this one...\n");
        return FALSE;
    }
    s32 slot = 0;
    if (right != NULL) {
        s32 hand;
        PlayerInventory()->Find((InvActor*)right, &slot, &hand);
        s32 count = PlayerInventory()->m_count;
        if (count <= 1)
            return FALSE;
        if (direction == 8) {
            if (++slot >= count)
                slot = 0;
        } else {
            if (--slot < 0)
                slot = count - 1;
        }
    }
    if (PlayerInventory()->GetItem((InvActor*)PlayerActor(), slot, 1) != NULL) {
        Player_EquipSlot_0013D4E6(0, 0, slot, 0);
        return TRUE;
    }
    return FALSE;
}

// ==== CNPCHealthBarOverlay (1/3) ===================================================================

// PON_TEST: conv=thiscall ret=int poke=0x0030B900:{0|1|6|-1}
PON_FUNC(0x000F63DB) BOOL CNPCHealthBarOverlay::OnStop() {
    m_stopped = 1;
    if (s_count > 0)
        s_count--;
    return TRUE;
}

// PON_TEST: ret=void poke=0x0030B900:{0|1|6|-1}
PON_FUNC(0x000F63F4) void CNPCHealthBarOverlay::ResetCount() {
    if (s_count > 0)
        RimTrace("Warning -- NPC health bars were left running.  If this is not intended, you should double check "
                 "the RIM calls.\n");
    s_count = 0;
}

// Offset of the bar for its screen slot (float hook pairs 0/1 ... 10/11).
// PON_TEST: conv=thiscall ret=void seeds=96 use=fhooks poke=0x4F0003C8:{0|1|2|3|4|5|6|-1}
// PON_TEST: poke=0x4F000130:{0x3F800000|0x41200000} poke=0x4F000138:{0x40000000|0x3DCCCCCD}
PON_FUNC(0x000F6410) void CNPCHealthBarOverlay::UpdatePosition() {
    s32 x, y;
    switch (m_slot) {
    case 0:
        x = 0;
        y = 1;
        break;
    case 1:
        x = 2;
        y = 3;
        break;
    case 2:
        x = 4;
        y = 5;
        break;
    case 3:
        x = 6;
        y = 7;
        break;
    case 4:
        x = 8;
        y = 9;
        break;
    case 5:
        x = 10;
        y = 11;
        break;
    default:
        return;
    }
    m_offsetX = *GetFloatHookValue(x) - m_38;
    m_offsetY = *GetFloatHookValue(y) - m_30;
}

// PON_TEST: args={-1|0|3|5|6|7} ret=void
PON_FUNC(0x000F64A2) void CNPCHealthBarOverlay::Hide(s32 slot) {
    if (slot >= 0 && slot < 6)
        LouieManager_StopFileById_00145DBD(0x54, slot);
}

// PON_TEST: conv=thiscall args={0|1} ret=void use=hooks
PON_FUNC(0x000F64BA) void CNPCHealthBarOverlay::SetFlag8(BOOL on) {
    s32* flag = GetHookValue(8);
    if (on) {
        if (*flag == 0)
            SendEvent(4, 0);
    } else {
        *flag = 0;
    }
}

// Opens a bar (file 0x54, slot) for the actor ids a/b with icon c; at most six.
// The slot test `slot < 0 && slot >= 6` can never be true (original bug: no
// range check).
// PON_TEST: args=int,int,int,{-1|0|3|5|7} ret=void seeds=96 use=mgr,hooks
// PON_TEST: poke=0x0030B900:{0|5|6|7} stub=0x00145551:{0|0x40300100|0x40300100}
PON_FUNC(0x000F64E2) void CNPCHealthBarOverlay::Show(s32 actorA, s32 actorB, s32 icon, s32 slot) {
    if (s_count >= 6)
        return;
    s_count++;
    if (slot < 0 && slot >= 6)
        return;
    CNPCHealthBarOverlay* bar = (CNPCHealthBarOverlay*)g_louieManager_002EFB4C->LoadFile(0x54, slot);
    if (bar == NULL)
        return;
    *bar->GetHookValue(1) = actorA;
    *bar->GetHookValue(2) = actorB;
    *bar->GetHookValue(3) = icon;
    bar->m_slot = slot;
    g_louieManager_002EFB4C->StartFile(bar, 0, 1);
}

// ==== CReticleOverlay (1/4) ========================================================================

// PON_TEST: conv=thiscall ret=int use=hooks
PON_FUNC(0x000F655A) BOOL CReticleOverlay::OnStop() {
    s32* lockedOn = GetHookValue(2);
    if (*lockedOn == 1)
        *lockedOn = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void use=hooks
PON_FUNC(0x000F656D) void CReticleOverlay::SignalHit() {
    if (*GetHookValue(1) == 0)
        SendEvent(3, 0);
}

// PON_TEST: conv=thiscall ret=int use=hooks
PON_FUNC(0x000F6589) BOOL CReticleOverlay::IsLockedOn() {
    return *GetHookValue(2) == 1;
}

// Distance to the target over the weapon's range (0 without a target or range).
// "weapon": the reticle's weapon 0x40300000 with stats (range 0, 10, 300).
// PON_FIXTURE weapon: poke=0x4F0003D0:{0|0x40300000|0x40300000|0x40300000} poke=0x4030043C:{0|0x40310000|0x40310000}
// PON_FIXTURE weapon: poke=0x40310128:{0|0x40320000|0x40320000} poke=0x40320040:{0|10|300|-5}
// PON_TEST: conv=thiscall ret=double seeds=128 use=weapon
PON_FUNC(0x000F659B) x87 CReticleOverlay::GetRangeFraction() {
    HudActor* weapon = m_weapon;
    if (weapon != NULL && weapon->m_weaponFX != NULL && weapon->m_weaponFX->m_stats != NULL &&
        weapon->m_weaponFX->m_stats->m_range > 0) {
        x87 distance = Player_TargetDistance();
        if (distance > 0)
            return distance / (x87)m_weapon->m_weaponFX->m_stats->m_range;
    }
    return 0.0f;
}

// Reticle type by weapon type (1: any other gun).
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F0003D0:{0|0x40300000|0x40300000|0x40300000|0x40300000}
// PON_TEST: poke=0x40300148:{6|9|0x2A|0x2B|0x2C|0x2D|0x2E|0x2F|0xB2|0x170|0x171|0x172|0x1000|-1|0}
PON_FUNC(0x000F65F2) s32 CReticleOverlay::GetReticleType() {
    if (m_weapon == NULL)
        return 0;
    s32 type = m_weapon->m_type;
    switch (type) {
    case 6:
        return 5;
    case 9:
        return 2;
    case 0x2A:
        return 4;
    case 0x2B:
        return 7;
    case 0x2D:
        return 6;
    case 0x2E:
        return 3;
    case 0xB2:
        return 0;
    case 0x170:
        return 4;
    case 0x171:
        return 5;
    }
    if (Weapon_IsGunByte_00049856(type, TRUE) != 0)
        return 1;
    return 0;
}

// TRUE (and no weapon) while there is no player with an AI.
// PON_TEST: conv=thiscall ret=int use=player poke=0x40B00178:{0|0x40C00000|0x40C00000}
PON_FUNC(0x000F6664) BOOL CReticleOverlay::UpdateWeapon() {
    if (g_gamePointers != NULL && PlayerActor() != NULL && PlayerActor()->m_ai != NULL) {
        m_weapon = Actor_GetRightWeapon_000B4D13(PlayerActor());
        return FALSE;
    }
    m_weapon = NULL;
    return TRUE;
}

// ==== CInteractOverlay (2/2) =======================================================================

// Folded: also CHealthBarOverlay's and CFocusBarOverlay's slot 4.
// PON_TEST: conv=thiscall ret=void use=mgr
PON_FUNC(0x000F66A0) void CInteractOverlay::OnFinished() {
    g_louieManager_002EFB4C->StartFile(this, 0, 1);
}

// ==== CFocusBarOverlay (1/3) =======================================================================

// PON_TEST: conv=thiscall ret=void poke=0x4F000350:{1|30|60|0|-3}
PON_FUNC(0x000F66B1) void CFocusBarOverlay::Init() {
    m_focus = -1.0f;
    m_maxFocus = -1.0f;
    m_stage = -1;
    m_2C8 = -1;
    m_playerStage = -1;
    m_2D8 = -1;
    m_2DC = -1;
    m_step = 1.0f / (f32)m_250;
}

// A float hook moves only by more than one step (the difference in double).
// 1 + 2^-23 minus 0.75 * 2^-23 against a step of 1 tests the rounding: in double
// the difference exceeds the step, rounded to float it would not.
// PON_TEST: conv=thiscall args={0x33C00000|0x3F800000|0x3F000001|0x3E800000} ret=void seeds=192
// PON_TEST: poke=0x4F0003C0:{0x3F800000|0x3D088889|0x3C23D70A} stub=0x001396EE:0x40E20000
// PON_TEST: poke=0x40E20000:{0x3F800001|0x3F800000|0x3E99999A|0x7FC00000}
PON_FUNC(0x000F6707) void CFocusBarOverlay::SetBackgroundSize(f32 size) {
    f32* current = GetFloatHookValue(2);
    if (fabs((double)*current - (double)size) > (double)m_step) {
        *current = size;
        SendEvent(6, 0);
    }
}

// PON_TEST: conv=thiscall args={0x33C00000|0x3F800000|0x3F000001|0x3E800000} ret=void seeds=192
// PON_TEST: poke=0x4F0003C0:{0x3F800000|0x3D088889|0x3C23D70A} stub=0x001396EE:0x40E20000
// PON_TEST: poke=0x40E20000:{0x3F800001|0x3F800000|0x3E99999A|0x7FC00000}
PON_FUNC(0x000F674E) void CFocusBarOverlay::SetSize(f32 size) {
    f32* current = GetFloatHookValue(1);
    if (fabs((double)*current - (double)size) > (double)m_step) {
        *current = size;
        SendEvent(1, 0);
    }
}

// Scale of the player's focus stage (1..14) in percent from an int hook, as a
// fraction; 100 when unset.
// PON_TEST: conv=thiscall args=0x0029E0F8 ret=double seeds=96 use=hooks poke=0x002CF220:0x40C10000
// PON_TEST: poke=0x40C10044:{0|1|7|14|15|-1} poke=0x40E00000:{0|1|-1|50|150|33}
PON_FUNC(0x000F6795) x87 CFocusBarOverlay::GetStageScale(const s32* hooks) {
    s32 stage = g_pPlayer->m_44;
    s32 scale = 100;
    if (stage > 0 && stage < 15) {
        scale = *GetHookValue(hooks[stage - 1]);
        if (scale <= 0) {
            RimTrace("Warning: FOCUS meter scale for focus stage %d was set to %d in focurbar.lou.  Defaulting "
                     "to 100.\n",
                     stage, scale);
            scale = 100;
        }
    }
    return (x87)scale * (x87)0.01f;
}

// PON_TEST: conv=thiscall ret=double seeds=96 use=fhooks
PON_FUNC(0x000F67E8) x87 CFocusBarOverlay::GetDefaultSize() {
    f32 stageScale = (f32)GetStageScale(kFocusScaleHooks);
    f32 size = *GetFloatHookValue(0);
    if (size <= 0.0f) {
        RimTrace("Warning: FOCUS meter default size set to %d in focurbar.lou.  Defaulting to 0.2.\n", (double)size);
        size = 0.2f;
    }
    return (x87)size * (x87)stageScale;
}

// ==== CInteractOverlay's destructor, CFMVOverlay (1/3), FMVLouieFile (1/2) ========================

// Folded: the destructor of every overlay without its own (scalar deleting
// destructor 0x000F8FD8).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F6842) CInteractOverlay::~CInteractOverlay() {}

// Animates only once the FMV has been seen.
// "seen": seen bits for words 0..3 and file ids around them.
// PON_FIXTURE seen: poke=0x002F0340:{0|0x00020000|0xFFFFFFFF} poke=0x002F0344:{0|0x00000001|0x80000000}
// PON_FIXTURE seen: poke=0x4F000308:{0x11|0x20|0x31|0x3F|5}
// PON_TEST: conv=thiscall args=ptr ret=void use=seen poke=0x4F0003C8:{-1|0|1|99|100|0x80000000}
PON_FUNC(0x000F6847) void CFMVOverlay::Update(LouiePad* pad) {
    s32 index = m_seenIndex;
    if (index >= 0 && (u32)index < 100 && (g_fmvSeen_002F0340[index] & (1u << (m_fileId & 31))))
        LouieFile::Update(pad);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000308:{0|0x11|0x20|0xC7F|0xC80|0xFFFF|-1|0x7FFFFFFF}
PON_FUNC(0x000F687B) void CFMVOverlay::InitSeenIndex() {
    s32 fileId = m_fileId;
    m_seenIndex = fileId >> 5;
    if ((u32)m_seenIndex >= 100) {
        RimTrace("WARNING -- Corrupt Louie file id (%d) found.\n", fileId);
        m_seenIndex = 99;
    }
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F68A9) FMVLouieFile::FMVLouieFile() {
    m_doneEvent = -1;
    m_readyEvent = -1;
    m_fmvFlags = 0;
}

// Sends the "fmvdone" event once (files 0xF and 0x96 may send it again).
// PON_TEST: conv=thiscall ret=void poke=0x4F0003C4:{0|1|2|0xFF} poke=0x4F000308:{0xF|0x96|0x10}
// PON_TEST: poke=0x4F0003C0:{0xFFFF|0x0003|0x8000|0x7FFF}
PON_FUNC(0x000F68D2) void FMVLouieFile::vf06() {
    u8 flags = m_fmvFlags;
    if (flags & 1)
        return;
    if (m_fileId == 0xF || m_fileId == 0x96)
        flags &= ~1;
    else
        flags |= 1;
    m_fmvFlags = flags;
    if (m_doneEvent >= 0)
        SendEvent(m_doneEvent, 0);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F0003C2:{0xFFFF|0x0003|0x8000|0x7FFF}
PON_FUNC(0x000F6913) void FMVLouieFile::vf07() {
    if (m_readyEvent >= 0)
        SendEvent(m_readyEvent, 0);
}

// PON_TEST: conv=thiscall ret=int poke=0x002EFB4C:{0|0x40800000} poke=0x40800024:{0|0xFFFFFFFF|0x0200}
PON_FUNC(0x000F692B) BOOL FMVLouieFile::OnStop() {
    SX2Game_ClearPadInput();
    if (g_louieManager_002EFB4C != NULL)
        g_louieManager_002EFB4C->m_25 &= ~2;
    return TRUE;
}

// Every movie with materials (and its materials flagged 0x200) gets flag 0x4000.
// "movies": a movie list at 0x40400000 with 0..2 movies (records at 0x40500000,
// 0x405000E4 as the stub of GetMovie returns them) and their materials.
// PON_FIXTURE movies: poke=0x4F0002F0:{0|0x40400000|0x40400000} poke=0x40400074:{0|1|2|-1}
// PON_FIXTURE movies: stub=0x000A8DD9:{0x40500000|0x405000E4|0} poke=0x40500024:{0|0x100|0x4100} poke=0x40500054:{0|1|3}
// PON_FIXTURE movies: poke=0x40500108:{0x100|0} poke=0x40500138:{2|0}
// PON_FIXTURE movies: stub=0x000A896F:{0x40600000|0x40600100|0x40600200} poke=0x40600020:{0|0x200|0x201}
// PON_FIXTURE movies: poke=0x40600120:{0x200|0} poke=0x40600220:{0x4200|1}
// PON_TEST: conv=thiscall ret=void seeds=128 use=movies
PON_FUNC(0x000F6941) void FMVLouieFile::MarkMoviesLooping() {
    if (m_movies == NULL)
        return;
    for (s32 i = 0; i < m_movies->m_count; i++) {
        LouieMovie* movie = m_movies->GetMovie(i, 0);
        if (movie == NULL)
            return;
        if (movie->m_flags & 0x100) {
            movie->m_flags |= 0x4000;
            for (u32 j = 0; j < movie->m_materialCount; j++) {
                LouieMovieMaterial* material = LouieMovie_GetMaterial_000A896F(movie, j);
                if (material->m_flags & 0x200)
                    material->m_flags |= 0x4000;
            }
        }
    }
}

// ==== CAnimedInputsOverlay (1/2), helpers ==========================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F69BC) CAnimedInputsOverlay::CAnimedInputsOverlay() {}

// The material CRC itself when a movie of the file uses it, else 0.
// PON_TEST: conv=thiscall args={0|0x1234|-1} ret=int seeds=96 use=movies poke=0x4050002C:{0|0x1234|5}
// PON_TEST: poke=0x40500110:{0x1234|-1}
PON_FUNC(0x000F69CE) s32 CAnimedInputsOverlay::FindMaterial(s32 crc) {
    if (m_movies != NULL) {
        s32 count = m_movies->m_count;
        for (s32 i = 0; i < count; i++) {
            if (m_movies->GetMovie(i, 0)->m_materialCrc == crc)
                return crc;
        }
    }
    return 0;
}

// Copies a string (called by SX2Game's 0x00040349; an inline helper emitted here).
// PON_TEST: args=ptr,str:abc|Z:\\M3\\x.lou| ret=void
PON_FUNC(0x000F6A10) void Overlays_StrCopy_000F6A10(char* dst, const char* src) {
    strcpy(dst, src);
}

// SUList<T>::GetTotalCount instances (SUList.h). The recursion is not folded, so
// every element type has its own copy.
// "blocks": three chained blocks with counts.
// PON_FIXTURE blocks: poke=0x4F000110:{0|3|-1} poke=0x4F000118:{0|0x40300000} poke=0x40300010:{2|7} poke=0x40300018:{0|0x40310000}
// PON_FIXTURE blocks: poke=0x40310010:{5|1} poke=0x40310018:0
// PON_TEST: conv=thiscall ret=int use=blocks
template <> PON_FUNC(0x000F6A20) s32 SUList<LouieIntVar>::GetTotalCount() {
    return GetTotalCountBody();
}

// PON_TEST: conv=thiscall ret=int use=blocks
template <> PON_FUNC(0x000F6A36) s32 SUList<LouieStringVar>::GetTotalCount() {
    return GetTotalCountBody();
}

// Clamps each component to 0..1 (NaN stays) and packs it, truncated, as ARGB.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000100:{0x3F800000|0x3F7FFFFF|0x3F000000|0xBF800000|0x7FC00000|0x40000000}
// PON_TEST: poke=0x4F000104:{0x3E4CCCCD|0x3C808081|0|0x3F800001|0xBE000000|0x7FC00000|0x41000000}
// PON_TEST: poke=0x4F000108:{0x3F7F7F80|0x3D000000|0x3F800000|0xC0000000|0x3F800001}
// PON_TEST: poke=0x4F00010C:{0x3BFFFFFF|0x3F7FFFFF|0x3E999999|0xFF800000|0x3FC00000|0x7F800000}
PON_FUNC(0x000F6A4C) u32 HudColour::ToARGB() {
    f32 c[4];
    for (s32 i = 0; i < 4; i++) {
        f32 v = m_c[i];
        if (0.0f > v)
            c[i] = 0.0f;
        else if (v > 1.0f)
            c[i] = 1.0f;
        else
            c[i] = v;
    }
    x87 scale = 255.0f;
    u32 argb = (s32)((x87)c[0] * scale);
    argb = (argb << 8) | (s32)((x87)c[1] * scale);
    argb = (argb << 8) | (s32)((x87)c[2] * scale);
    return (argb << 8) | (s32)((x87)c[3] * scale);
}

// ==== constructors, CHealthBarOverlay (2/2) ========================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F6B21) CSubtitleOverlay::CSubtitleOverlay() {
    ClearQueue();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F6B3A) CHealthBarOverlay::CHealthBarOverlay() {
    Init();
}

// Reads the hit animation labels of object 4.
// "labels": object 0x40300000 whose labels (0x40400000...) are named hit_left,
// hit_right, hit_front, hit_behind or other (SUString::Compare runs).
// PON_FIXTURE labels: stub=0x0013A465:0x40300000 poke=0x403000BC:{0|0x40400000} execute=0x001175FE
// PON_FIXTURE labels: poke=0x40400000:{0x40400100|0} poke=0x40400008:{0x40410000|0x40410010|0x40410020|0x40410030|0x40410040} poke=0x4040000C:11
// PON_FIXTURE labels: poke=0x40400100:{0x40400200|0} poke=0x40400108:{0x40410000|0x40410010|0x40410020|0x40410030|0x40410040} poke=0x4040010C:12
// PON_FIXTURE labels: poke=0x40400200:{0x40400300|0} poke=0x40400208:{0x40410000|0x40410010|0x40410020|0x40410030|0x40410040} poke=0x4040020C:13
// PON_FIXTURE labels: poke=0x40400300:{0x40400400|0} poke=0x40400308:{0x40410000|0x40410010|0x40410020|0x40410030|0x40410040} poke=0x4040030C:14
// PON_FIXTURE labels: poke=0x40400400:0 poke=0x40400408:{0x40410000|0x40410010|0x40410020|0x40410030|0x40410040} poke=0x4040040C:15
// PON_FIXTURE labels: poke=0x40410000:0x5F746968 poke=0x40410004:0x7466656C poke=0x40410008:0x00000000
// PON_FIXTURE labels: poke=0x40410010:0x5F746968 poke=0x40410014:0x68676972 poke=0x40410018:0x00000074
// PON_FIXTURE labels: poke=0x40410020:0x5F746968 poke=0x40410024:0x6E6F7266 poke=0x40410028:0x00000074
// PON_FIXTURE labels: poke=0x40410030:0x5F746968 poke=0x40410034:0x69686562 poke=0x40410038:0x0000646E
// PON_FIXTURE labels: poke=0x40410040:0x5F746968 poke=0x40410044:0x00007075
// PON_TEST: conv=thiscall ret=void use=labels
PON_FUNC(0x000F6B53) void CHealthBarOverlay::ReadHitLabels() {
    LouieLabel* label = FindObject(4)->m_labels;
    while (label != NULL) {
        LouieLabel* current = label;
        label = label->m_next;
        if (current->m_name.Compare("hit_left") == 0)
            m_hitLabels[0] = current->m_value;
        else if (current->m_name.Compare("hit_right") == 0)
            m_hitLabels[2] = current->m_value;
        else if (current->m_name.Compare("hit_front") == 0)
            m_hitLabels[1] = current->m_value;
        else if (current->m_name.Compare("hit_behind") == 0)
            m_hitLabels[3] = current->m_value;
    }
}

// PON_TEST: args={0|1|3} ret=void poke=0x0030B8FC:{0|0x40300000}
PON_FUNC(0x000F6BE3) void CHealthBarOverlay::PlayHitOnHud(s32 direction) {
    if (s_instance != NULL)
        s_instance->PlayHit(direction);
}

// PON_TEST: conv=thiscall ret=void use=player stub=0x000F619A:float
PON_FUNC(0x000F6BF7) void CHealthBarOverlay::UpdatePotentialHealth() {
    m_potentialHealth = PlayerActor()->m_potentialHealth;
    SetPotentialHealthBarWidth(CalculatePotentialHealthBarWidth());
}

// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 poke=0x002EEC54:{0|0x40A00000|0x40A00000|0x40A00000}
// PON_TEST: poke=0x40A00144:{0|0x40B00000|0x40B00000} poke=0x40B003C0:{0x42C80000|0x7FC00000} poke=0x40B003C4:{0x42480000|0}
// PON_TEST: poke=0x4F0003C0:{0x42C80000|0x3F800000|0x7FC00000} poke=0x4F0003C4:{0x42480000|0}
PON_FUNC(0x000F6C23) void CHealthBarOverlay::Update(LouiePad* pad) {
    if (g_gamePointers != NULL && PlayerActor() != NULL) {
        if (m_health != PlayerActor()->m_health)
            UpdateHealth();
        if (m_potentialHealth != PlayerActor()->m_potentialHealth)
            UpdatePotentialHealth();
        return;
    }
    RimTrace("Warning: CHealthBarOverlay::Update ");
    if (g_gamePointers == NULL)
        RimTrace("gGamePointers is NULL!\n");
    else if (PlayerActor() == NULL)
        RimTrace("gGamePointers->PlayerPtr is NULL!\n");
}

// ==== CWeaponSelectorOverlay (2/3) =================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F6CB3) CWeaponSelectorOverlay::CWeaponSelectorOverlay() {
    m_switching = 0;
    m_switchFlags = 0;
    m_selected = NULL;
    ResetState();
}

// Icon of a weapon from the file's (weapon type, icon) table: entry 1 for type
// 0xB0 while the player has flag 8, else the matching entry from 2 on, else entry 0.
// "icons": a table of five pairs at 0x40400000.
// PON_FIXTURE icons: poke=0x4F00031C:0x40400000 poke=0x4F000324:{0|2|3|5}
// PON_FIXTURE icons: poke=0x40400004:100 poke=0x4040000C:101 poke=0x40400010:0xB0 poke=0x40400014:102
// PON_FIXTURE icons: poke=0x40400018:0x11 poke=0x4040001C:103 poke=0x40400020:0x22 poke=0x40400024:104
// PON_TEST: conv=thiscall args={0|0x40300000} ret=int seeds=96 use=icons,player poke=0x40B004C8:{0|8|0xFF}
// PON_TEST: poke=0x40300144:{0|0x40310000|0x40310000} poke=0x4031002C:{0xB0|0x11|0x22|5}
PON_FUNC(0x000F6CE0) s32 CWeaponSelectorOverlay::GetIcon(HudActor* weapon) {
    if (weapon != NULL && weapon->m_desc != NULL) {
        s32 type = weapon->m_desc->m_weaponType;
        if (type == 0xB0 && (PlayerActor()->m_4C8 & 8))
            return m_pairs[1].m_value;
        for (s32 i = 2; i < m_pairCount; i++) {
            if (m_pairs[i].m_key == type)
                return m_pairs[i].m_value;
        }
    }
    return m_pairs[0].m_value;
}

// Number of items (int hook 0x11; 2 when an unranked item is the only one), the
// icons of the hands (hooks 0xD and 1) and the hands' types.
// PON_TEST: conv=thiscall ret=void seeds=128 use=icons,player,inv,hooks
// PON_TEST: poke=0x002CF220:{0|0x40C10000|0x40C10000|0x40C10000} poke=0x40C100D8:{0|0x40C00000|0x40C00000}
// PON_TEST: stub=0x000B4D13:{0|0x40300000} stub=0x000B4CF3:{0|0x40320000} stub=0x000F6CE0:{101|102}
// PON_TEST: stub=0x0003B089:{0|0x40330000|0x40340000} poke=0x4033043C:{0|0x40350000} poke=0x40350126:{0|1|-1}
// PON_TEST: poke=0x4034043C:0x40360000 poke=0x40360126:{0|5}
PON_FUNC(0x000F6D56) void CWeaponSelectorOverlay::UpdateInventory() {
    s32* count = GetHookValue(0x11);
    s32 items = 0;
    if (g_pPlayer != NULL && g_pPlayer->m_inventory != NULL)
        items = PlayerInventory()->m_count;
    *count = items;
    s32 rightIcon = m_pairs[0].m_value;
    HudActor* left = NULL;
    HudActor* right = NULL;
    if (items > 0) {
        right = Actor_GetRightWeapon_000B4D13(PlayerActor());
        left = Actor_GetLeftWeapon_000B4CF3(PlayerActor());
        rightIcon = GetIcon(right);
    }
    if (*count == 1 && right == NULL) {
        for (s32 slot = 0; slot < 3; slot++) {
            right = (HudActor*)PlayerInventory()->GetItem(NULL, slot, 1);
            if (right != NULL && right->m_weaponFX != NULL && *(s16*)((u8*)right->m_weaponFX + 0x126) <= 0) {
                *count = 2;
                break;
            }
        }
        if (*count == 1)
            right = NULL;
    }
    s32 icon = left != NULL ? rightIcon : m_pairs[0].m_value;
    *GetHookValue(0xD) = icon;
    *GetHookValue(1) = rightIcon;
    SetHands(*count == 0, right, left);
    SendEvent(0xA, 1);
    SendEvent(0xD, 1);
}

// PON_TEST: conv=thiscall args={0|1} ret=void use=icons,hooks stub=0x000F6CE0:{101|102}
PON_FUNC(0x000F6E81) void CWeaponSelectorOverlay::ShowWeapon(BOOL selected) {
    s32 icon = selected ? GetIcon(m_selected) : m_pairs[0].m_value;
    *GetHookValue(0xB) = icon;
    *GetHookValue(0) = selected != 0;
    SendEvent(6, 0);
}

// PON_TEST: conv=thiscall ret=void use=icons,hooks,mgr
PON_FUNC(0x000F6ED3) void CWeaponSelectorOverlay::OnFinished() {
    if (m_pairCount > 2) {
        *GetHookValue(6) = m_pairs[0].m_value;
        *GetHookValue(0xD) = m_pairs[0].m_value;
        *GetHookValue(1) = m_pairs[0].m_value;
    }
    g_louieManager_002EFB4C->StartFile(this, 0, 1);
    g_louieManager_002EFB4C->m_weaponSelector = this;
}

// PON_TEST: conv=thiscall args={0|6|0xD} ret=void use=hooks stub=0x000F6CE0:{101|102}
PON_FUNC(0x000F6F35) void CWeaponSelectorOverlay::SetIconHook(s32 index) {
    s32* hook = GetHookValue(index);
    *hook = GetIcon(m_selected);
}

// While the player's switch timer (CSX3Player+0x120) runs the selected weapon is
// shown; when it ends it is hidden again.
// PON_TEST: conv=thiscall ret=void poke=0x002CF220:0x40C10000 poke=0x40C10120:{0|1|5|-1}
// PON_TEST: poke=0x4F0003C8:{0|1|1} poke=0x4F000300:{0|2|0xFF}
PON_FUNC(0x000F6F58) void CWeaponSelectorOverlay::UpdateSwitchTimer() {
    if (g_pPlayer->m_120 > 0) {
        if (m_switching == 0) {
            m_200 |= 2;
            m_switching = 1;
            ShowWeapon(TRUE);
        }
        g_pPlayer->m_120--;
    } else if (m_switching != 0) {
        m_200 &= ~2;
        m_switching = 0;
        m_selected = NULL;
        ShowWeapon(FALSE);
    }
}

// ==== CNPCHealthBarOverlay (2/3) ===================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F6FAE) CNPCHealthBarOverlay::CNPCHealthBarOverlay() {
    m_slot = -1;
    m_stopped = 0;
    m_health = -1.0f;
}

// Counts the bar out unless it was stopped already.
// PON_TEST: conv=thiscall ret=void poke=0x4F0003C4:{0|1} poke=0x0030B900:{0|2}
PON_FUNC(0x000F6FDE) CNPCHealthBarOverlay::~CNPCHealthBarOverlay() {
    if (!m_stopped)
        CNPCHealthBarOverlay::OnStop();
}

// Icon (int hook 7) for the actor id in hook 1 from the (id, icon) table.
// PON_TEST: conv=thiscall ret=void seeds=96 use=icons stub=0x001396D9:{0x40E00000|0x40E00010}
// PON_TEST: poke=0x40E00010:{0x11|0xB0|0x22|7|100}
PON_FUNC(0x000F6FF7) void CNPCHealthBarOverlay::UpdateIcon() {
    s32 count = m_pairCount;
    if (count == 0)
        return;
    s32* icon = GetHookValue(7);
    s32 key = *GetHookValue(1);
    for (s32 i = 0; i < count; i++) {
        if (m_pairs[i].m_key == key) {
            *icon = m_pairs[i].m_value;
            return;
        }
    }
    *icon = m_pairs[0].m_value;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F704C) void CNPCHealthBarOverlay::OnStart() {
    m_stopped = 0;
    m_health = -1.0f;
    UpdateIcon();
    SendEvent(3, 1);
    UpdatePosition();
}

// Bar width in pixels (int hook 6 is the full width): at least 2, 1 when dead.
// PON_TEST: conv=thiscall args=0x40100100 ret=int seeds=128 use=hooks stub=0x0013D100:{100|0x7FC00000|1|0}
// PON_TEST: poke=0x401004C0:{0x42C80000|0x3F800000|0|0x42480000|0x447A0000|0x7FC00000} poke=0x40E00000:{100|50|1|0|-5}
PON_FUNC(0x000F707E) s32 CNPCHealthBarOverlay::CalculateBarWidth(HudActor* actor) {
    f32 maxHealth = Actor_GetMaxHealth_0013D100(actor);
    s32 fullWidth = *GetHookValue(6);
    if (actor->m_health == 0.0f)
        return 1;
    s32 width = (s32)(actor->m_health / maxHealth * (f32)fullWidth);
    if (width < 2)
        width = 2;
    if (width > fullWidth)
        width = fullWidth;
    return width;
}

// PON_TEST: args={-1|0|5|6},{0|1} ret=void use=mgr stub=0x00144DA7:{0|0x40300100}
PON_FUNC(0x000F70E1) void CNPCHealthBarOverlay::SetFlag8For(s32 slot, BOOL on) {
    if (slot < 0 || slot >= 6)
        return;
    CNPCHealthBarOverlay* bar = (CNPCHealthBarOverlay*)g_louieManager_002EFB4C->FindFile(0x54, slot);
    if (bar != NULL)
        bar->SetFlag8(on);
}

// ==== CReticleOverlay (2/4) ========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F7110) CReticleOverlay::CReticleOverlay() {
    m_curveFlags = 0;
    m_weapon = NULL;
    m_colour = 0;
    m_object = NULL;
    m_lockOnFrame = 0x19;
    memset(m_curves, 0, sizeof(m_curves));
    m_type = -1;
    m_weaponType = -1;
}

// A projectile of the player hit something.
// PON_TEST: args={0|0x40300000} ret=void seeds=96 poke=0x002EEC54:{0|0x40A00000|0x40A00000}
// PON_TEST: poke=0x40A00144:{0x40B00000|0x40B00000|0x40C00000} poke=0x002EFB4C:{0|0x40800000|0x40800000}
// PON_TEST: poke=0x403003F8:{0x40B00000|0x40B00000|0} poke=0x40300400:{0|1|1} poke=0x40800004:{0|0x40900000|0x40900000}
PON_FUNC(0x000F7166) void CReticleOverlay::OnActorHit(HudActor* actor) {
    if (g_gamePointers != NULL && actor != NULL && g_louieManager_002EFB4C != NULL &&
        actor->m_owner == PlayerActor() && actor->m_400 != 0 && g_louieManager_002EFB4C->m_reticle != NULL)
        g_louieManager_002EFB4C->m_reticle->SignalHit();
}

// PON_TEST: conv=thiscall ret=void use=mgr stub=0x000F6589:{0|1|0} poke=0x40800008:{0|1|2|20}
PON_FUNC(0x000F71A9) void CReticleOverlay::ShowLockOn() {
    if (!IsLockedOn() && g_louieManager_002EFB4C->m_reticleType > 1) {
        SendEvent(5, 0);
        g_louieManager_002EFB4C->m_reticleType = 1;
    }
}

// The curves' colour: int hook 3 when the file has more than three, else 0x202020FF.
// PON_TEST: conv=thiscall ret=int use=hooks poke=0x4F0003D4:{0|0x11223344} stub=0x000F6A20:{0|3|4|9}
PON_FUNC(0x000F71D9) u32 CReticleOverlay::GetColour() {
    if (m_colour == 0) {
        if (m_intVars.GetTotalCount() > 3)
            m_colour = *GetHookValue(3);
        else
            m_colour = 0x202020FF;
    }
    return m_colour;
}

// PON_TEST: conv=thiscall ret=void use=hooks
PON_FUNC(0x000F721A) void CReticleOverlay::OnStart() {
    m_type = -1;
    m_weaponType = -1;
    *GetHookValue(2) = 0;
    SendEvent(1, 0);
    SendEvent(2, 0);
}

// The lock-on animation's last frame times the weapon's spread scale: 2 or more,
// at most the frame count; 20 without a weapon.
// PON_TEST: conv=thiscall ret=int seeds=96 poke=0x4F0003D0:{0|0x40300000|0x40300000} poke=0x403003E8:{0|0x40310000|0x40310000}
// PON_TEST: poke=0x40310064:{0x3F000000|0x3F800000|0x3DCCCCCD|0x40000000|0x7FC00000} poke=0x4F0003C4:{0x19|1|0|100|-4}
PON_FUNC(0x000F724D) s32 CReticleOverlay::GetMaxSpread() {
    if (m_weapon != NULL && m_weapon->m_spread != NULL) {
        s32 frames = m_lockOnFrame;
        s32 spread = (s32)((f32)frames * m_weapon->m_spread->m_scale);
        if (spread < 2)
            spread = 2;
        if (spread > frames)
            spread = frames;
        return spread;
    }
    return 0x14;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=void stub=0x000F724D:{2|20|5} poke=0x40100100:{0|5|20|30|-1}
PON_FUNC(0x000F7286) void CReticleOverlay::StepSpread(s32* spread) {
    s32 max = GetMaxSpread();
    if (*spread < max)
        (*spread)++;
    else if (*spread > max)
        (*spread)--;
}

// ==== CFocusBarOverlay (2/3), CFMVOverlay (2/3), FMVLouieFile (2/2) ===============================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F72A0) CFocusBarOverlay::CFocusBarOverlay() {
    Init();
}

// The argument (the player's max focus) is not used.
// PON_TEST: conv=thiscall args=float ret=double seeds=96 use=fhooks
PON_FUNC(0x000F72B9) x87 CFocusBarOverlay::GetBackgroundDefaultSize(f32 a1) {
    f32 stageScale = (f32)GetStageScale(kFocusBackgroundScaleHooks);
    f32 size = *GetFloatHookValue(3);
    if (size <= 0.0f) {
        RimTrace("Warning: FOCUS meter background default size set to %d in focurbar.lou.  Defaulting to 0.2.\n",
                 (double)size);
        size = 0.2f;
    }
    return (x87)size * (x87)stageScale;
}

// Focus over max focus times the default size, clamped to 0..1 (NaN stays).
// PON_TEST: conv=thiscall args={0x42C80000|0|0xC2C80000|0x7FC00000|0x447A0000} ret=float seeds=128 use=player
// PON_TEST: poke=0x40B003D4:{0x42C80000|0|0xC1200000|0x7FC00000|0x41200000} stub=0x000F67E8:{0x3F000000|1|0x3E4CCCCD}
PON_FUNC(0x000F7315) f32 CFocusBarOverlay::GetSize(f32 focus) {
    f32 defaultSize = (f32)GetDefaultSize();
    f32 maxFocus = PlayerActor()->m_maxFocus;
    f32 size = 0.0f;
    if (maxFocus > 0.0f) {
        size = focus / maxFocus * defaultSize;
        if (0.0f > size)
            return 0.0f;
    }
    if (size > 1.0f)
        size = 1.0f;
    return size;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F7371) CFMVOverlay::CFMVOverlay() {
    m_seenIndex = -1;
}

// Marks the FMV seen (file 0x11 also sets bit 18 of its word).
// PON_TEST: conv=thiscall ret=int use=seen poke=0x4F0003C8:{-1|0|1|2|100}
PON_FUNC(0x000F738A) BOOL CFMVOverlay::OnStop() {
    s32 index = m_seenIndex;
    if (index >= 0 && (u32)index < 100) {
        s32 fileId = m_fileId;
        if (!(g_fmvSeen_002F0340[index] & (1u << (fileId & 31)))) {
            if (fileId == 0x11)
                ((u8*)&g_fmvSeen_002F0340[index])[2] |= 4;
            g_fmvSeen_002F0340[m_seenIndex] |= 1u << (m_fileId & 31);
        }
    }
    return FMVLouieFile::OnStop();
}

// Finds the "fmvdone" / "fmvready" labels.
// "fmvlabels": labels at 0x40400000..; SUString::CompareNoCase is stubbed (its
// original allocates two strings through the heap, which the harness cannot run).
// PON_FIXTURE fmvlabels: poke=0x4F0001DC:{0|0x40400000} stub=0x001177C0:{0|1|1}
// PON_FIXTURE fmvlabels: poke=0x40400000:{0x40410000|0x40410010|0x40410020} poke=0x40400004:0x0005 poke=0x4040000C:{0x40400100|0}
// PON_FIXTURE fmvlabels: poke=0x40400100:{0x40410000|0x40410010|0x40410020} poke=0x40400104:0x0007 poke=0x4040010C:{0x40400200|0}
// PON_FIXTURE fmvlabels: poke=0x40400200:{0x40410000|0x40410010|0x40410020} poke=0x40400204:0x8009 poke=0x4040020C:0
// PON_FIXTURE fmvlabels: poke=0x40410000:0x64766D66 poke=0x40410004:0x00656E6F
// PON_FIXTURE fmvlabels: poke=0x40410010:0x52564D46 poke=0x40410014:0x79646165 poke=0x40410018:0x00000000
// PON_FIXTURE fmvlabels: poke=0x40410020:0x69766F6D poke=0x40410024:0x00000065
// PON_TEST: conv=thiscall ret=void seeds=96 use=fmvlabels poke=0x002EFB4C:{0|0x40800000} poke=0x40800024:{0|0x200|0xFF00}
PON_FUNC(0x000F73EE) void FMVLouieFile::OnStart() {
    m_doneEvent = -1;
    m_readyEvent = -1;
    m_fmvFlags = 0;
    for (LouieFileLabel* label = m_labels; label != NULL; label = label->m_next) {
        if (label->m_name.CompareNoCase("fmvdone") == 0)
            m_doneEvent = label->m_value;
        else if (label->m_name.CompareNoCase("fmvready") == 0)
            m_readyEvent = label->m_value;
    }
    MarkMoviesLooping();
    if (g_louieManager_002EFB4C != NULL)
        g_louieManager_002EFB4C->m_25 |= 2;
}

// ==== statics of the Louie hooks ===================================================================

// "tree": the test trees of the hooks: a two-level tree whose first node
// (0x40700000) holds a second tree (+0x28: root 0x40710000) with nodes keyed
// 1, 2, 3 (+0x18) and values (+0x10); 0x00138922-style node fields as needed.
// PON_FIXTURE tree: execute=0x0013C5D0,0x0013FFAC,0x00117848
// PON_FIXTURE tree: poke=0x40700000:0 poke=0x40700004:0 poke=0x40700008:0 poke=0x40700030:{0x40710000|0}
// PON_FIXTURE tree: poke=0x40710000:0x40710100 poke=0x40710004:0x40710200 poke=0x40710008:0 poke=0x40710010:20 poke=0x40710018:{2|7}
// PON_FIXTURE tree: poke=0x40710100:0 poke=0x40710104:0 poke=0x40710108:0x40710000 poke=0x40710110:10 poke=0x40710118:{1|7}
// PON_FIXTURE tree: poke=0x40710200:0 poke=0x40710204:0 poke=0x40710208:0x40710000 poke=0x40710210:30 poke=0x40710218:{3|9}

// The value (+0x10) of the first text table's entry keyed `key` (+0x18), -1 when
// none (the manager's 0x0014491C calls it on its subtitle overlay; `this` is
// not used).
// PON_TEST: conv=thiscall args={1|2|3|4} ret=int seeds=96 use=tree stub=0x000A8DC3:{0|1|1|1}
// PON_TEST: poke=0x0030F91C:{0x40700000|0x40700000|0}
PON_FUNC(0x000F746B) s32 CSubtitleOverlay::FindTextValue(s32 key) {
    if (g_textTable_0030F914.GetTotalCount() > 0) {
        LouieTreeIter first;
        first.m_node = NULL;
        first.m_tree = &g_textTable_0030F914;
        first.Begin();
        LouieTreeIter it;
        it.m_node = NULL;
        it.m_tree = (u8*)first.m_node + 0x28;
        it.Begin();
        for (; it.m_node != NULL; it.Next(0)) {
            if (*(s32*)((u8*)it.m_node + 0x18) == key)
                return *(s32*)((u8*)it.m_node + 0x10);
        }
    }
    return -1;
}

// ==== CHealthBarOverlay::OnStart, CWeaponSelectorOverlay (3/3) =====================================

// Init runs for real (the original keeps ECX across it).
// PON_TEST: conv=thiscall ret=void poke=0x002EEC54:{0|0x40A00000|0x40A00000} poke=0x40A00144:{0|0x40B00000} execute=0x000F5FF8
PON_FUNC(0x000F74CE) void CHealthBarOverlay::OnStart() {
    Init();
    ReadHitLabels();
    SendEvent(6, 1);
    if (g_gamePointers != NULL && PlayerActor() != NULL) {
        UpdateHealth();
        UpdatePotentialHealth();
    }
}

// The player's weapon changed (the game calls it through 0x000F7EE8): with a
// switch requested, reports the hands to the caller; otherwise shows the newly
// selected weapon while the switch timer runs.
// PON_TEST: conv=thiscall args=ptr,ptr,0x40200100,0x40300100,{0|0x40400100|0x40500100} ret=void seeds=128
// PON_TEST: poke=0x4F0003CC:{0|4|5|0xFF} poke=0x4F0003D0:{0|0x40400100} poke=0x002CF220:0x40C10000 poke=0x40C10120:{0|1|-1}
// PON_TEST: stub=0x000B4D13:{0|0x40600000} stub=0x0003B089:{0x40610000|0x40620000|0}
PON_FUNC(0x000F7509) void CWeaponSelectorOverlay::OnWeaponChanged(HudActor** right, HudActor** left,
                                                                  Inventory* inventory, HudActor* owner,
                                                                  HudActor* selected) {
    if (m_switchFlags & 4) {
        *right = Actor_GetRightWeapon_000B4D13(owner);
        if (*right != NULL) {
            *left = Actor_GetLeftWeapon_000B4CF3(owner);
        } else {
            *right = (HudActor*)inventory->GetItem((InvActor*)owner, 0, 1);
            *left = (HudActor*)inventory->GetItem((InvActor*)owner, 0, 0);
        }
    } else {
        BOOL show = g_pPlayer->m_120 > 0 && selected != NULL && m_selected != selected;
        m_selected = selected;
        if (show)
            ShowWeapon(TRUE);
    }
    m_switchFlags = 0;
}

// The ammo text (string hook 7): the count unless a gun is shown (cleared then).
// "strvars": the string hooks: block 0x4F00019C with eight nodes at 0x40400000.
// PON_FIXTURE strvars: poke=0x4F0002A4:{0x40400000|0} stub=0x000F6A36:{8|7|0|9}
// PON_FIXTURE strvars: poke=0x40400010:0x40400100 poke=0x40400110:0x40400200 poke=0x40400210:0x40400300
// PON_FIXTURE strvars: poke=0x40400310:0x40400400 poke=0x40400410:0x40400500 poke=0x40400510:0x40400600
// PON_FIXTURE strvars: poke=0x40400610:{0x40400700|0} poke=0x40400710:0
// PON_TEST: conv=thiscall args={0|1} ret=void seeds=96 use=strvars poke=0x4F0003C4:{0|1|42|9999|10000|-3}
PON_FUNC(0x000F759E) void CWeaponSelectorOverlay::SetAmmoText(BOOL show) {
    char text[8];
    text[0] = 0;
    if (!show && m_ammo > 0 && m_ammo < 10000)
        sprintf(text, "%d", m_ammo);
    SUList<LouieStringVar>* vars = &m_stringVars;
    if (vars->GetTotalCount() > 7)
        vars->GetAtBody(7)->m_data.value = text;
}

// ==== CNPCHealthBarOverlay (3/3) ===================================================================

// Follows the actor's health; hides the bar (event 2) when it is gone or dead.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 use=hooks poke=0x4F00035C:{0|1|0x101}
// PON_TEST: poke=0x002EEC54:0x40A00000 poke=0x40A00144:{0|0x40B00000|0x40B00000}
// PON_TEST: stub=0x0002B575:{0|0x40300000|0x40300000|0x40300000} poke=0x40300088:{0|0x10|0x20}
// PON_TEST: poke=0x40300178:0x40310000 poke=0x403105D5:{0|2|1} poke=0x403003C0:{0x42C80000|0x41200000|0x7FC00000}
// PON_TEST: poke=0x4F0003C0:{0x42C80000|0|0x7FC00000} stub=0x000F707E:{2|50}
PON_FUNC(0x000F7622) void CNPCHealthBarOverlay::Update(LouiePad* pad) {
    if (!(m_flags & 1))
        return;
    if (g_gamePointers->playerActor == NULL)
        return;
    s32* b = GetHookValue(2);
    s32* a = GetHookValue(1);
    HudActor* actor = Actor_Find_0002B575(g_gamePointers, *a, *b);
    if (actor != NULL && !(actor->m_flags88 & 0x10) && !(actor->m_ai->m_5D5 & 2)) {
        if (m_health != actor->m_health) {
            s32* width = GetHookValue(0);
            *width = CalculateBarWidth(actor);
            m_health = actor->m_health;
            SendEvent(1, 0);
        }
    } else {
        SendEvent(2, 0);
    }
}

// ==== CReticleOverlay (3/4) ========================================================================

// PON_TEST: ret=void poke=0x002EF594:0x40A10000 poke=0x40A102E8:{0|1|1} use=mgr poke=0x40800004:{0|0x40900000}
PON_FUNC(0x000F76DC) void CReticleOverlay::ShowLockOnFromHud() {
    if (g_debugSettings->m_2E8 != 0 && g_louieManager_002EFB4C != NULL && g_louieManager_002EFB4C->m_reticle != NULL)
        g_louieManager_002EFB4C->m_reticle->ShowLockOn();
}

// The last frame of "end_lockon_anim" among the first child's animations.
// "objtree": the reticle object 0x40300000 with a child tree (+0x3C: root
// 0x40700000); the first child (node 0x40700000, object at +0x14) holds the
// animation tree (root 0x40710000 at +0x1C), nodes pointing (+0x14) to
// animations 0x40720000.. (+0 frames, +0x74 name).
// PON_FIXTURE objtree: poke=0x4F0003D8:0x40300000 poke=0x40300044:{0x40700000|0}
// PON_FIXTURE objtree: poke=0x40700000:0 poke=0x40700004:0 poke=0x40700008:0 poke=0x4070001C:{0x40710000|0}
// PON_FIXTURE objtree: poke=0x40710000:0x40710100 poke=0x40710004:0 poke=0x40710008:0 poke=0x40710014:{0x40720000|0}
// PON_FIXTURE objtree: poke=0x40710100:0 poke=0x40710104:0 poke=0x40710108:0x40710000 poke=0x40710114:{0x40720100|0x40720100|0}
// PON_FIXTURE objtree: poke=0x40720000:{30|1} poke=0x40720074:{0x40730000|0x40730020} poke=0x40720100:{0x40|7} poke=0x40720174:{0x40730000|0x40730020}
// PON_FIXTURE objtree: poke=0x40730000:0x5F646E65 poke=0x40730004:0x6B636F6C poke=0x40730008:0x615F6E6F poke=0x4073000C:0x006D696E
// PON_FIXTURE objtree: poke=0x40730020:0x5F646E65 poke=0x40730024:0x6B636F6C poke=0x40730028:0x615F6E6F poke=0x4073002C:0x0078696E
// PON_TEST: conv=thiscall ret=void seeds=96 use=objtree execute=0x0013C5D0,0x0013FFAC,0x00117848,0x001175FE
PON_FUNC(0x000F7702) void CReticleOverlay::FindLockOnAnimation() {
    LouieTreeIter child;
    child.m_node = NULL;
    child.m_tree = m_object->m_children;
    child.Begin();
    LouieTreeIter anim;
    anim.m_node = NULL;
    anim.m_tree = NodeObject(child.m_node);
    anim.Begin();
    while (anim.m_node != NULL) {
        s32* record = (s32*)NodeWord(anim.m_node, 0x14);
        if (record != NULL && ((SUString*)((u8*)record + 0x74))->Compare("end_lockon_anim") == 0)
            m_lockOnFrame = *record - 1;
        anim.Next(0);
    }
}

// The curve objects by name (children of the reticle object).
// "curvetree": three children whose names hit every compare (and none).
// PON_FIXTURE curvetree: poke=0x4F0003D8:0x40300000 poke=0x40300044:{0x40700000|0x40700000|0x40700000|0}
// PON_FIXTURE curvetree: poke=0x40700000:0x40700100 poke=0x40700004:0x40700200 poke=0x40700008:0 poke=0x4070003C:{0x40730000|0x40730020|0x40730040|0x40730060|0x40730080|0x407300A0|0x407300C0}
// PON_FIXTURE curvetree: poke=0x40700100:0 poke=0x40700104:0 poke=0x40700108:0x40700000 poke=0x4070013C:{0x40730000|0x40730020|0x40730040|0x40730060|0x40730080|0x407300A0|0x407300C0}
// PON_FIXTURE curvetree: poke=0x40700200:0 poke=0x40700204:0 poke=0x40700208:0x40700000 poke=0x4070023C:{0x40730000|0x40730020|0x40730040|0x40730060|0x40730080|0x407300A0|0x407300C0}
// PON_FIXTURE curvetree: poke=0x40730000:0x76727563 poke=0x40730004:0x00007365
// PON_FIXTURE curvetree: poke=0x40730020:0x72737361 poke=0x40730024:0x656C6669 poke=0x40730028:0x6E696C5F poke=0x4073002C:0x00007365
// PON_FIXTURE curvetree: poke=0x40730040:0x75616C67 poke=0x40730044:0x6568636E poke=0x40730048:0x75635F72 poke=0x4073004C:0x73657672 poke=0x40730050:0x00000000
// PON_FIXTURE curvetree: poke=0x40730060:0x76616568 poke=0x40730064:0x73697079 poke=0x40730068:0x5F6C6F74 poke=0x4073006C:0x76727563 poke=0x40730070:0x00007365
// PON_FIXTURE curvetree: poke=0x40730080:0x5F474D53 poke=0x40730084:0x76727563 poke=0x40730088:0x00007365
// PON_FIXTURE curvetree: poke=0x407300A0:0x746F6873 poke=0x407300A4:0x5F6E7567 poke=0x407300A8:0x76727563 poke=0x407300AC:0x00000065
// PON_FIXTURE curvetree: poke=0x407300C0:0x746F6873 poke=0x407300C4:0x5F6E7567 poke=0x407300C8:0x76727563 poke=0x407300CC:0x00007365
// PON_TEST: conv=thiscall ret=void seeds=96 use=curvetree execute=0x0013C5D0,0x0013FFAC,0x00117848,0x001175FE
PON_FUNC(0x000F7776) void CReticleOverlay::FindCurves() {
    memset(m_curves, 0, sizeof(m_curves));
    LouieTreeIter it;
    it.m_node = NULL;
    it.m_tree = m_object->m_children;
    it.Begin();
    while (it.m_node != NULL) {
        LouieObject* object = NodeObject(it.m_node);
        SUString* name = &object->m_name;
        if (name->Compare("curves") == 0)
            m_curves[0] = object;
        else if (name->Compare("assrifle_lines") == 0)
            m_curves[4] = object;
        else if (name->Compare("glauncher_curves") == 0)
            m_curves[3] = object;
        else if (name->Compare("heavypistol_curves") == 0)
            m_curves[2] = object;
        else if (name->Compare("SMG_curves") == 0)
            m_curves[5] = object;
        else if (name->Compare("shotgun_curve") == 0)
            m_curves[7] = object;
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=void use=mgr,hooks stub=0x0013A465:{0|0x40300000}
PON_FUNC(0x000F7864) void CReticleOverlay::OnFinished() {
    g_louieManager_002EFB4C->m_reticle = this;
    g_louieManager_002EFB4C->StartFile(this, 0, 1);
    m_object = FindObject(1);
    if (m_object != NULL) {
        FindLockOnAnimation();
        FindCurves();
    }
    *GetHookValue(2) = 0;
}

// Fades the render objects of every group of a curve object to alpha (or, at
// alpha 0 with setColour, gives them `colour` with the object's last component;
// the result becomes the colour for the following objects).
// "rendertree": a curve object (tree, root 0x40700000) with one group node whose
// group (0x40740000) holds a render tree (+0x2C, root 0x40710000) of two nodes
// pointing (+0x18) to render objects 0x40760000 / 0x40760100.
// PON_FIXTURE rendertree: poke=0x40700000:0 poke=0x40700004:0 poke=0x40700008:0 poke=0x40700014:0x40740000
// PON_FIXTURE rendertree: poke=0x40740034:{0x40710000|0}
// PON_FIXTURE rendertree: poke=0x40710000:0x40710100 poke=0x40710004:0 poke=0x40710008:0 poke=0x40710018:{0x40760000|0}
// PON_FIXTURE rendertree: poke=0x40710100:0 poke=0x40710104:0 poke=0x40710108:0x40710000 poke=0x40710118:0x40760100
// PON_TEST: conv=thiscall args=0x40780000,{0|0x3F000000|0x3F800000|0xBF800000|0x7FC00000},{0x80FF4020|0x01020304},{0|1} ret=void seeds=128
// PON_TEST: use=rendertree execute=0x0013C5D0,0x0013FFAC,0x00117848 poke=0x40780008:{0x40700000|0x40700000|0x40700000|0}
// PON_TEST: out=0x00145F36:0:{0x3F800000|0x3E800000} out=0x00145F36:1:{0x3F000000|0x3DCCCCCD}
// PON_TEST: out=0x00145F36:2:{0x3F400000|0x3C23D70A} out=0x00145F36:3:{0x3E99999A|0x3F800000|0x40000000}
PON_FUNC(0x000F78AE) void CReticleOverlay::SetCurveColour(void* tree, f32 alpha, u32 colour, BOOL setColour) {
    LouieTreeIter group;
    group.m_node = NULL;
    group.m_tree = tree;
    group.Begin();
    while (group.m_node != NULL) {
        LouieTreeIter it;
        it.m_node = NULL;
        it.m_tree = (u8*)NodeWord(group.m_node, 0x14) + 0x2C;
        it.Begin();
        while (it.m_node != NULL) {
            LouieRenderObject* object = (LouieRenderObject*)NodeWord(it.m_node, 0x18);
            if (object != NULL) {
                f32 c0, c1, c2, c3;
                object->GetColour(&c0, &c1, &c2, &c3);
                if (alpha > 0.0f) {
                    ((LouieRenderObject*)NodeWord(it.m_node, 0x18))->SetColour(c0 * alpha, c1 * alpha, c2 * alpha,
                                                                               c3 * alpha);
                } else {
                    if (setColour) {
                        HudColour mixed(colour);
                        mixed.m_c[3] = c3;
                        colour = mixed.ToARGB();
                    }
                    ((LouieRenderObject*)NodeWord(it.m_node, 0x18))->m_colour = colour;
                }
            }
            it.Next(0);
        }
        group.Next(0);
    }
}

// Shows the children of object 1 within the reticle type's range (children 0
// and 8 always).
// "vistree": object 1 (0x40300000) with three children (root 0x40700000).
// PON_FIXTURE vistree: stub=0x0013A465:{0|0x40300000|0x40300000|0x40300000} poke=0x40300044:{0x40700000|0x40700000|0x40700500|0}
// PON_FIXTURE vistree: poke=0x40700000:0 poke=0x40700004:0x40700100 poke=0x40700008:0 poke=0x40700048:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700100:0 poke=0x40700104:0x40700200 poke=0x40700108:0x40700000 poke=0x40700148:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700200:0 poke=0x40700204:0x40700300 poke=0x40700208:0x40700100 poke=0x40700248:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700300:0 poke=0x40700304:0x40700400 poke=0x40700308:0x40700200 poke=0x40700348:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700400:0 poke=0x40700404:0x40700500 poke=0x40700408:0x40700300 poke=0x40700448:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700500:0 poke=0x40700504:0x40700600 poke=0x40700508:0x40700400 poke=0x40700548:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700600:0 poke=0x40700604:0x40700700 poke=0x40700608:0x40700500 poke=0x40700648:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700700:0 poke=0x40700704:0x40700800 poke=0x40700708:0x40700600 poke=0x40700748:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700800:0 poke=0x40700804:0x40700900 poke=0x40700808:0x40700700 poke=0x40700848:{0|1|0xFF}
// PON_FIXTURE vistree: poke=0x40700900:0 poke=0x40700904:0 poke=0x40700908:0x40700800 poke=0x40700948:{0|1|0xFF}
// (a chain of ten children, the root's right links; from child 5 when the root is 0x40700500)
// PON_TEST: conv=thiscall ret=void seeds=128 use=vistree execute=0x0013C5D0,0x0013FFAC,0x00117848
// PON_TEST: poke=0x4F0003C8:{0|1|2|3|7}
PON_FUNC(0x000F79BD) void CReticleOverlay::UpdateCurveVisibility() {
    LouieObject* object = FindObject(1);
    if (object == NULL)
        return;
    LouieTreeIter it;
    it.m_node = NULL;
    it.m_tree = object->m_children;
    s32 index = 0;
    it.Begin();
    while (it.m_node != NULL) {
        BOOL visible;
        if (index == 0 || index == 8)
            visible = TRUE;
        else if (index < kReticleCurveRange[m_weaponType][0] || index > kReticleCurveRange[m_weaponType][1])
            visible = FALSE;
        else
            visible = TRUE;
        if (visible)
            *(u32*)((u8*)it.m_node + 0x48) |= 1;
        else
            *(u32*)((u8*)it.m_node + 0x48) &= ~1u;
        it.Next(0);
        index++;
    }
}

// PON_TEST: conv=thiscall ret=void stub=0x000F65F2:{0|1|5} poke=0x4F0003C8:{0|1|-1}
PON_FUNC(0x000F7A34) void CReticleOverlay::UpdateReticleType() {
    s32 type = GetReticleType();
    if (type != m_weaponType) {
        m_weaponType = type;
        UpdateCurveVisibility();
    }
}

// ==== CFocusBarOverlay (3/3) =======================================================================

// The bar's size, and event 7 while the player's focus is below his focus stage.
// PON_TEST: conv=thiscall ret=void seeds=96 use=player,hooks poke=0x40B003D0:{0x41200000|0x40400000|0|0x7FC00000}
// PON_TEST: stub=0x000F7315:{0|0x3F000000} stub=0x000AF102:{0|0x40300000|0x40300000} poke=0x403000AA:{0|3|10|-1}
PON_FUNC(0x000F7A52) void CFocusBarOverlay::UpdateFocus() {
    SetSize(GetSize(PlayerActor()->m_focus));
    HudFocusInfo* info = Actor_GetFocusInfo_000AF102(PlayerActor());
    if (info == NULL)
        return;
    s32* hook = GetHookValue(0x34);
    if ((f32)info->m_stage > PlayerActor()->m_focus) {
        if (*hook == 0)
            SendEvent(7, 0);
    } else if (*hook == 1) {
        *hook = 0;
    }
}

// PON_TEST: conv=thiscall ret=void use=player
PON_FUNC(0x000F7AD7) void CFocusBarOverlay::UpdateBackground() {
    SetBackgroundSize((f32)GetBackgroundDefaultSize(PlayerActor()->m_maxFocus));
}

// ==== CFMVOverlay (3/3) ============================================================================

// Shows the "subtitles" object while subtitles are on.
// "subtree": the file's object tree (+0x40: root 0x40700000) of two objects
// (name pointer at node + 0x3C).
// PON_FIXTURE subtree: poke=0x4F000148:{0x40700000|0x40700000|0} execute=0x0013C5D0,0x0013FFAC,0x00117848 stub=0x001177C0:{0|1|1}
// PON_FIXTURE subtree: poke=0x40700000:0x40700100 poke=0x40700004:0 poke=0x40700008:0 poke=0x4070003C:{0x40730000|0x40730010|0x40730020|0x40730030} poke=0x40700048:{0|3}
// PON_FIXTURE subtree: poke=0x40700100:0 poke=0x40700104:0 poke=0x40700108:0x40700000 poke=0x4070013C:{0x40730000|0x40730010|0x40730020|0x40730030} poke=0x40700148:{3|0}
// PON_FIXTURE subtree: poke=0x40730000:0x74627553 poke=0x40730004:0x656C7469 poke=0x40730008:0x00000073
// PON_FIXTURE subtree: poke=0x40730010:0x74627573 poke=0x40730014:0x656C7469 poke=0x40730018:0x00000073
// PON_FIXTURE subtree: poke=0x40730020:0x74627573 poke=0x40730024:0x656C7469 poke=0x40730028:0x00000000
// PON_FIXTURE subtree: poke=0x40730030:0x00006F6E
// PON_TEST: conv=thiscall ret=void seeds=96 use=subtree poke=0x002EF5A8:{0|1|0x100}
PON_FUNC(0x000F7B01) void CFMVOverlay::ShowSubtitleLayer() {
    LouieTreeIter it;
    it.m_node = NULL;
    it.m_tree = m_objects;
    it.Begin();
    for (; it.m_node != NULL; it.Next(0)) {
        if (((SUString*)((u8*)it.m_node + 0x3C))->CompareNoCase("subtitles") == 0) {
            if (g_subtitles_002EF5A8)
                *(u32*)((u8*)it.m_node + 0x48) |= 1;
            else
                *(u32*)((u8*)it.m_node + 0x48) &= ~1u;
            return;
        }
    }
}

// ==== CAnimedInputsOverlay (2/2) ===================================================================

// For languages 1, 3 and 5 an icon of the sticks or triggers has its own
// texture: "<name>.lmt" becomes "<name>_<language>" (lower case), and the
// material of the button with that name is used.
// "buttons": the button tree (+0x15C: root 0x40700000) of two buttons
// (material at node + 0x24, name at node + 0x1C): the first (material 5) named
// like a stick or trigger icon, the second (material 6) a localized name.
// PON_FIXTURE buttons: poke=0x4F000264:{0x40700000|0x40700000|0x40700000|0}
// PON_FIXTURE buttons: poke=0x40700000:0x40700100 poke=0x40700004:0 poke=0x40700008:0 poke=0x40700024:6 poke=0x4070001C:{0x40730140|0x40730140|0x40730180|0x407301C0}
// PON_FIXTURE buttons: poke=0x40700100:0 poke=0x40700104:0 poke=0x40700108:0x40700000 poke=0x40700124:5 poke=0x4070011C:{0x407300C0|0x407300C0|0x40730000|0x40730040|0x40730080|0x40730100}
// PON_FIXTURE buttons: execute=0x0013C5D0,0x0013FFAC,0x00117848,0x00138922,0x001FA1D0,0x001FA490,0x00138460,0x001FB397
// PON_FIXTURE buttons: poke=0x40730000:0x69725F78 poke=0x40730004:0x61746867 poke=0x40730008:0x6F6C616E poke=0x4073000C:0x69747367 poke=0x40730010:0x625F6B63 poke=0x40730014:0x6F747475 poke=0x40730018:0x6D6C2E6E poke=0x4073001C:0x00000074
// PON_FIXTURE buttons: poke=0x40730040:0x656C5F78 poke=0x40730044:0x6E617466 poke=0x40730048:0x676F6C61 poke=0x4073004C:0x63697473 poke=0x40730050:0x75625F6B poke=0x40730054:0x6E6F7474 poke=0x40730058:0x746D6C2E poke=0x4073005C:0x00000000
// PON_FIXTURE buttons: poke=0x40730080:0x69725F78 poke=0x40730084:0x5F746867 poke=0x40730088:0x67697274 poke=0x4073008C:0x2E726567 poke=0x40730090:0x00746D6C
// PON_FIXTURE buttons: poke=0x407300C0:0x656C5F78 poke=0x407300C4:0x745F7466 poke=0x407300C8:0x67676972 poke=0x407300CC:0x6C2E7265 poke=0x407300D0:0x0000746D
// PON_FIXTURE buttons: poke=0x40730100:0x75625F79 poke=0x40730104:0x6E6F7474 poke=0x40730108:0x746D6C2E poke=0x4073010C:0x00000000
// PON_FIXTURE buttons: poke=0x40730140:0x656C5F78 poke=0x40730144:0x745F7466 poke=0x40730148:0x67676972 poke=0x4073014C:0x665F7265 poke=0x40730150:0x636E6572 poke=0x40730154:0x00000068
// PON_FIXTURE buttons: poke=0x40730180:0x69725F78 poke=0x40730184:0x5F746867 poke=0x40730188:0x67697274 poke=0x4073018C:0x5F726567 poke=0x40730190:0x6C617469 poke=0x40730194:0x006E6169
// PON_FIXTURE buttons: poke=0x407301C0:0x656C5F78 poke=0x407301C4:0x6E617466 poke=0x407301C8:0x676F6C61 poke=0x407301CC:0x63697473 poke=0x407301D0:0x75625F6B poke=0x407301D4:0x6E6F7474 poke=0x407301D8:0x6170735F poke=0x407301DC:0x6873696E poke=0x407301E0:0x00000000
// PON_TEST: conv=thiscall args=0x40100100 ret=void seeds=384 use=buttons poke=0x002EF59C:{1|1|1|3|5|0|2}
// PON_TEST: poke=0x40100100:{5|5|6|7}
PON_FUNC(0x000F7B55) void CAnimedInputsOverlay::RemapButton(s32* material) {
    if (g_language_002EF59C != 1 && g_language_002EF59C != 3 && g_language_002EF59C != 5)
        return;
    char name[256];
    char other[256];
    LouieTreeIter it;
    it.m_tree = m_buttonMap;
    it.m_node = NULL;
    char* found = NULL;
    it.Begin();
    if (it.m_node == NULL)
        return;
    do {
        LouieButton* button = (LouieButton*)((u8*)it.m_node + 0x14);
        if (*material == button->m_material) {
            button->GetName(name);
            if ((found = strstr(name, "x_rightanalogstick_button")) != NULL ||
                (found = strstr(name, "x_leftanalogstick_button")) != NULL ||
                (found = strstr(name, "x_right_trigger")) != NULL || (found = strstr(name, "x_left_trigger")) != NULL)
                goto rename;
        }
        it.Next(0);
    } while (it.m_node != NULL);
    if (found == NULL)
        return;
rename : {
    char* suffix = strstr(found, ".lmt");
    if (suffix == NULL)
        return;
    *suffix = '_';
    suffix++;
    strcpy(suffix, Louie_GetLanguageName_00138460(g_language_002EF59C));
    for (; *suffix != 0; suffix++)
        *suffix = (char)tolower(*suffix);
    it.Begin();
    while (it.m_node != NULL) {
        LouieButton* button = (LouieButton*)((u8*)it.m_node + 0x14);
        button->GetName(other);
        if (strstr(other, found) != NULL) {
            *material = button->m_material;
            return;
        }
        it.Next(0);
    }
}
}

// Picks the button icon of a render object by the pad button it shows (the
// source file's materials 1, 10, 14, 8, 17, 16, 13, 9, 7) and remaps it.
// PON_TEST: conv=thiscall args={0|0x40300000},0x40400000 ret=void seeds=128 poke=0x40300014:{2|1}
// PON_TEST: poke=0x40300054:{0|2|4|8|0x10|0x20|0x40|0x80|0x100|0x200|0x400|6} poke=0x4030001C:{7|0}
// PON_TEST: stub=0x0013C2F7:{7|0x30} stub=0x000F69CE:{0|7|9}
PON_FUNC(0x000F7CC3) void CAnimedInputsOverlay::UpdateButtonIcon(LouieRenderObject* object, LouieFile* source) {
    if (object == NULL || object->m_type != 2)
        return;
    u32 buttons = object->m_buttons;
    s32 material;
    if (buttons & 2)
        material = source->GetMaterial_0013C2F7(1);
    else if (buttons & 4)
        material = source->GetMaterial_0013C2F7(10);
    else if (buttons & 8)
        material = source->GetMaterial_0013C2F7(14);
    else if (buttons & 0x10)
        material = source->GetMaterial_0013C2F7(8);
    else if (buttons & 0x20)
        material = source->GetMaterial_0013C2F7(17);
    else if (buttons & 0x40)
        material = source->GetMaterial_0013C2F7(16);
    else if (buttons & 0x80)
        material = source->GetMaterial_0013C2F7(13);
    else if (buttons & 0x100)
        material = source->GetMaterial_0013C2F7(9);
    else if (buttons & 0x200)
        material = source->GetMaterial_0013C2F7(7);
    else
        material = 0;
    RemapButton(&material);
    s32 found = FindMaterial(material);
    if (found != 0 && found != object->m_material)
        object->m_material = found;
}

// Updates every render object of the "button_icons" object from the first
// button icon file of the table.
// "icontree": the icon table (root 0x40700000, its first file at node + 0x14),
// the file's objects (+0x40: root 0x40740000) named other / button_icons, whose
// group tree (root at object + 8) has one group (0x40750000 at node + 0x14) with
// a render tree (+0x2C: root 0x40760000) of one render object.
// PON_FIXTURE icontree: poke=0x0030F944:0x40700000 poke=0x40700000:0 poke=0x40700004:0 poke=0x40700008:0
// PON_FIXTURE icontree: poke=0x4F000148:{0x40740000|0x40740000|0} execute=0x0013C5D0,0x0013FFAC,0x00117848 stub=0x001177C0:{0|1|1}
// PON_FIXTURE icontree: poke=0x4074001C:{0x40770000|0} poke=0x40740000:0x40740100 poke=0x40740004:0 poke=0x40740008:0 poke=0x4074003C:{0x40730000|0x40730010|0x40730020}
// PON_FIXTURE icontree: poke=0x40740100:0 poke=0x40740104:0 poke=0x40740108:0x40740000 poke=0x4074013C:{0x40730000|0x40730010|0x40730020} poke=0x4074011C:{0x40770000|0}
// PON_FIXTURE icontree: poke=0x40770000:0 poke=0x40770004:0 poke=0x40770008:0 poke=0x40770014:0x40750000 poke=0x40750034:{0x40760000|0}
// PON_FIXTURE icontree: poke=0x40760000:0 poke=0x40760004:0 poke=0x40760008:0 poke=0x40760018:0x40780000
// PON_FIXTURE icontree: poke=0x40730000:0x74747562 poke=0x40730004:0x695F6E6F poke=0x40730008:0x736E6F63 poke=0x4073000C:0x00000000
// PON_FIXTURE icontree: poke=0x40730010:0x54545542 poke=0x40730014:0x495F4E4F poke=0x40730018:0x534E4F43 poke=0x4073001C:0x00000000
// PON_FIXTURE icontree: poke=0x40730020:0x6568746F poke=0x40730024:0x00000072
// PON_TEST: conv=thiscall ret=void seeds=96 use=icontree stub=0x000A8DC3:{0|1|2}
PON_FUNC(0x000F7D5E) void CAnimedInputsOverlay::OnUpdateControllerConfig() {
    if (g_buttonIconTable_0030F93C.GetTotalCount() == 0)
        return;
    LouieTreeIter outer;
    outer.m_node = NULL;
    outer.m_tree = &g_buttonIconTable_0030F93C;
    outer.Begin();
    LouieFile* source = (LouieFile*)((u8*)outer.m_node + 0x14);
    LouieTreeIter it;
    it.m_node = NULL;
    it.m_tree = m_objects;
    it.Begin();
    if (it.m_node == NULL)
        return;
    LouieObject* icons;
    for (;;) {
        icons = NodeObject(it.m_node);
        if (icons->m_name.CompareNoCase("button_icons") == 0)
            break;
        it.Next(0);
        if (it.m_node == NULL)
            return;
    }
    outer.m_node = NULL;
    outer.m_tree = icons;
    outer.Begin();
    while (outer.m_node != NULL) {
        it.m_node = NULL;
        it.m_tree = (u8*)NodeWord(outer.m_node, 0x14) + 0x2C;
        it.Begin();
        while (it.m_node != NULL) {
            UpdateButtonIcon((LouieRenderObject*)NodeWord(it.m_node, 0x18), source);
            it.Next(0);
        }
        outer.Next(0);
    }
}

// ==== the subtitle hooks ===========================================================================

// Find of the map instance emitted here: an iterator at the key's node, or an
// end iterator {NULL, NULL}.
// PON_TEST: conv=thiscall args=0x40100100,{1|2|3} ret=ptr stub=0x0014078A:{0|0x40300000}
PON_FUNC(0x000F7E2F) LouieTreeIter* LouieMap::Find(LouieTreeIter* result, s32 key) {
    SUTreeNode* node = Lookup(key);
    SUTreeNode* found;
    void* tree;
    if (node != NULL) {
        found = node;
        tree = this;
    } else {
        found = NULL;
        tree = NULL;
    }
    result->m_node = found;
    result->m_tree = tree;
    return result;
}

// The text's flag bit 0 in the first text table: shown even with subtitles off
// (`this` is not used).
// PON_TEST: conv=thiscall args={1|2|3} ret=int seeds=96 stub=0x000A8DC3:{0|1|1}
// PON_TEST: execute=0x0013C5D0,0x000F7E2F,0x0014078A poke=0x0030F91C:{0x40700000|0x40700000|0}
// PON_TEST: poke=0x40700000:0 poke=0x40700030:{0x40710000|0} poke=0x40710000:0x40710100 poke=0x40710004:0x40710200 poke=0x40710010:2
// PON_TEST: poke=0x40710100:0 poke=0x40710104:0 poke=0x40710110:1 poke=0x40710200:0 poke=0x40710204:0 poke=0x40710210:3
// PON_TEST: poke=0x4071001C:{0|1|3} poke=0x4071011C:{1|0} poke=0x4071021C:{0x11|2}
PON_FUNC(0x000F7E56) BOOL CSubtitleOverlay::IsTextForced(s32 textId) {
    if (g_textTable_0030F914.GetTotalCount() > 0) {
        LouieTreeIter it;
        it.m_node = NULL;
        it.m_tree = &g_textTable_0030F914;
        it.Begin();
        ((LouieMap*)((u8*)it.m_node + 0x28))->Find(&it, textId);
        if (it.m_node != NULL)
            return *(u32*)((u8*)it.m_node + 0x1C) & 1;
    }
    return FALSE;
}

// A RIM subtitle request: queue (show) or cancel; ignored with subtitles off
// unless the text is forced, and queued only while RIM is not paused.
// PON_TEST: conv=thiscall args={5|-1},{0|1} ret=void poke=0x002EF5A8:{0|1} poke=0x002EEC95:{0|1}
// PON_TEST: stub=0x000F7E56:{0|1}
PON_FUNC(0x000F7EA3) void CSubtitleOverlay::OnSubtitle(s32 textId, BOOL show) {
    if (!g_subtitles_002EF5A8 && !IsTextForced(textId))
        return;
    if (!show)
        Cancel(textId);
    else if (!g_rimPaused_002EEC95)
        Queue(textId);
}

// The game's weapon-change notification while the HUD is on.
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=void poke=0x002EF594:0x40A10000 poke=0x40A102E8:{0|1|1}
// PON_TEST: stub=0x00144A1D:{0|0x40300100}
PON_FUNC(0x000F7EE8) void Overlays_OnWeaponChanged_000F7EE8(HudActor** right, HudActor** left, Inventory* inventory,
                                                            HudActor* owner, HudActor* selected) {
    if (g_debugSettings->m_2E8 != 0) {
        CWeaponSelectorOverlay* selector = LouieManager_GetWeaponSelector_00144A1D();
        if (selector != NULL)
            selector->OnWeaponChanged(right, left, inventory, owner, selected);
    }
}

// ==== CWeaponSelectorOverlay (3/3) =================================================================

// ResetState runs for real (the original keeps ECX across it).
// PON_TEST: conv=thiscall ret=void execute=0x000F62C2
PON_FUNC(0x000F7F1A) void CWeaponSelectorOverlay::OnStart() {
    ResetState();
    SetAmmoText(TRUE);
    ShowWeapon(FALSE);
    m_switching = 0;
    UpdateInventory();
}

// The ammo bar (float hook 1 = ammo / clip of float hook 0) and text of the
// weapons in hand; guns show a bar of 99.
// "guns": right 0x40300000 / left 0x40310000 weapons with stats.
// PON_FIXTURE guns: stub=0x000B4D13:{0|0x40300000|0x40300000} stub=0x000B4CF3:{0|0x40310000}
// PON_FIXTURE guns: poke=0x4030043C:0x40320000 poke=0x40320128:0x40330000 poke=0x4033002C:{12|30|0}
// PON_FIXTURE guns: poke=0x40300144:0x40340000 poke=0x4034002C:{0x11|0x22}
// PON_FIXTURE guns: poke=0x4031043C:0x40350000 poke=0x40350128:0x40360000 poke=0x4036002C:{6|7}
// PON_FIXTURE guns: stub=0x00049A99:{0|5|12|100|7} stub=0x00049856:{0|1|0x100|0x201}
// PON_TEST: conv=thiscall ret=void seeds=128 use=player,guns,fhooks poke=0x4F0003C4:{-1|0|5|12|17}
PON_FUNC(0x000F7F41) void CWeaponSelectorOverlay::UpdateAmmo() {
    HudActor* right = Actor_GetRightWeapon_000B4D13(PlayerActor());
    if (right != NULL) {
        s32 ammo = Weapon_GetAmmo((WeaponActor*)right);
        s32 clip = right->m_weaponFX->m_stats->m_clipSize;
        s32 isGun = Weapon_IsGunByte_00049856(right->m_desc->m_weaponType, TRUE);
        if (isGun)
            clip = 0x63;
        HudActor* left = Actor_GetLeftWeapon_000B4CF3(PlayerActor());
        if (left != NULL) {
            ammo += Weapon_GetAmmo((WeaponActor*)left);
            clip += left->m_weaponFX->m_stats->m_clipSize;
        }
        if (m_ammo == ammo)
            return;
        m_ammo = ammo;
        f32* full = GetFloatHookValue(0);
        f32 fill;
        if (ammo > clip)
            fill = *full;
        else
            fill = (f32)ammo * *full / (f32)clip;
        *GetFloatHookValue(1) = fill;
        SetAmmoText(isGun);
    } else {
        if (m_ammo == -1)
            return;
        m_ammo = -1;
        SetAmmoText(FALSE);
    }
    SendEvent(0xB, 0);
}

// The switch button requests a switch (not for weapon 0xB0 or category 0x1E in
// a special move, nor without a switch timer); left / right cycle the weapons.
// PON_TEST: conv=thiscall args=0x40100000 ret=void seeds=192 use=player poke=0x4F00035C:{0|1|0x101}
// PON_TEST: poke=0x002FBE10:{0|0x40D00000} poke=0x40D00030:{6|9} stub=0x0003A84C:{0|1|0|0|1|0x100}
// PON_TEST: poke=0x40B004C8:{0|8|0xFF} stub=0x000B4D13:{0|0x40300000} poke=0x40300144:0x40340000
// PON_TEST: poke=0x4034002C:{0xB0|0x11|0x22} poke=0x40340028:{0x1E|1}
// PON_TEST: poke=0x002CF220:0x40C10000 poke=0x40C10120:{0|1|3} poke=0x40C100D8:{0|0x40C00000} poke=0x4F0003C8:{0|1}
// PON_TEST: stub=0x000F62DE:{0|1}
PON_FUNC(0x000F804D) void CWeaponSelectorOverlay::Update(LouiePad* pad) {
    if (!(m_flags & 1))
        return;
    if (g_gamePointers->playerActor == NULL)
        return;
    s32 button = g_padConfig_002FBE10 != NULL ? g_padConfig_002FBE10->m_switchButton : 4;
    if (pad->IsPressed(button)) {
        bool allowed = true;
        if (PlayerActor()->m_4C8 & 8) {
            HudActor* right = Actor_GetRightWeapon_000B4D13(PlayerActor());
            if (right != NULL && (right->m_desc->m_weaponType == 0xB0 || right->m_desc->m_category == 0x1E))
                allowed = false;
        }
        if (g_pPlayer->m_120 == 0)
            allowed = false;
        if (allowed) {
            if (m_switching == 0 && g_pPlayer->m_inventory != NULL)
                PlayerInventory()->m_31 = 1;
            m_switchFlags |= 4;
        }
    } else if (pad->IsPressed(5)) {
        if (ChangeCurrentWeapon(2))
            SendEvent(4, 0);
    } else if (pad->IsPressed(3)) {
        if (ChangeCurrentWeapon(8))
            SendEvent(5, 0);
    }
    UpdateAmmo();
    UpdateSwitchTimer();
}

// ==== CReticleOverlay (4/4) ========================================================================

// Fades the curves out (once after they were shown).
// PON_TEST: conv=thiscall ret=void seeds=96 use=objtree poke=0x4F0003CC:{0|1|3}
// PON_TEST: execute=0x0013C5D0,0x0013FFAC,0x00117848 poke=0x4F0003D8:{0x40300000|0x40300000|0}
PON_FUNC(0x000F8157) void CReticleOverlay::FadeCurves() {
    if (!(m_curveFlags & 1))
        return;
    m_curveFlags &= ~1u;
    if (m_object == NULL)
        return;
    LouieTreeIter it;
    it.m_node = NULL;
    it.m_tree = m_object->m_children;
    it.Begin();
    while (it.m_node != NULL) {
        SetCurveColour(NodeObject(it.m_node), 0.0f, 0, FALSE);
        it.Next(0);
    }
}

// Fades in the visible curves by the target range fraction (0 < f <= 1).
// PON_TEST: conv=thiscall args={0|0x3E800000|0x3F800000|0x3F800001|0xBF800000|0x7FC00000} ret=void seeds=96
// PON_TEST: poke=0x4F0003DC:{0|0x40300000} poke=0x4F0003E4:{0x40310000|0} poke=0x4F0003F8:0x40320000
// PON_TEST: poke=0x40300034:{1|0|3} poke=0x40310034:{1|2} poke=0x40320034:{0x101|0}
PON_FUNC(0x000F81B8) void CReticleOverlay::UpdateCurveAlpha(f32 fraction) {
    if (fraction > 0.0f && fraction <= 1.0f) {
        for (s32 i = 0; i < 8; i++) {
            LouieObject* curve = m_curves[i];
            if (curve != NULL && (curve->m_34 & 1)) {
                Player_TargetDistance();
                m_curveFlags |= 1;
                SetCurveColour(curve, 1.0f - fraction, 0, FALSE);
            }
        }
    }
}

// Colours the curves while the weapon spreads (stat 0x34 times the class's
// stat 0xF above 10, with a positive spread).
// PON_TEST: conv=thiscall ret=void seeds=256 use=objtree execute=0x0013C5D0,0x0013FFAC,0x00117848
// PON_TEST: poke=0x4F0003D0:{0|0x40400000|0x40400000|0x40400000} poke=0x404003F4:{0|0x40410000} poke=0x4041016C:{0|0x40420000}
// PON_TEST: poke=0x4040043C:{0|0x40430000|0x40430000|0x40430000} poke=0x40430128:{0|0x40440000|0x40440000}
// PON_TEST: poke=0x40440034:{0|10|11|30|30} poke=0x40430014:{0|0x3F800000|0x3F800000|0xBF800000} stub=0x000F71D9:{0x11223344}
// PON_TEST: poke=0x40300044:{0x40700000|0x40700000|0x40700000|0}
PON_FUNC(0x000F8229) void CReticleOverlay::UpdateSpreadCurves() {
    f32 scale = 1.0f;
    HudActor* weapon = m_weapon;
    if (weapon != NULL && weapon->m_3F4 != NULL && weapon->m_3F4->m_16C != NULL)
        scale = Brain_GetStat_00021E6B(weapon->m_3F4->m_16C, 0xF);
    if (m_object == NULL || weapon == NULL)
        return;
    HudWeaponFX* fx = weapon->m_weaponFX;
    if (fx == NULL || fx->m_stats == NULL)
        return;
    if ((f32)fx->m_stats->m_34 * scale > 10.0f && fx->m_14 > 0.0f) {
        m_curveFlags |= 1;
        LouieTreeIter it;
        it.m_node = NULL;
        it.m_tree = m_object->m_children;
        it.Begin();
        while (it.m_node != NULL) {
            SetCurveColour(NodeObject(it.m_node), 0.0f, GetColour(), TRUE);
            it.Next(0);
        }
    }
}

// ==== CFocusBarOverlay::OnStart / UpdateStage / Update ============================================

// Takes the player's focus stage over: max focus = stage * 20/3.
// PON_TEST: conv=thiscall ret=void seeds=96 poke=0x002CF220:{0|0x40C10000|0x40C10000} poke=0x40C10044:{0|3}
// PON_TEST: poke=0x002EEC54:{0|0x40A00000|0x40A00000|0x40A00000} poke=0x40A00144:{0|0x40B00000|0x40B00000}
// PON_TEST: stub=0x000481D9:{0|3|7|0x1000001} execute=0x000F66B1 poke=0x4F000350:{30|60}
PON_FUNC(0x000F82FD) void CFocusBarOverlay::OnStart() {
    Init();
    SendEvent(3, 0);
    if (g_pPlayer == NULL || g_gamePointers == NULL || g_gamePointers->playerActor == NULL)
        return;
    m_playerStage = g_pPlayer->m_44;
    s32 stage = g_pPlayer->ComputeValue44();
    g_pPlayer->SetValue44(stage);
    m_playerStage = stage;
    f32 focus = (f32)stage * 6.6666665f;
    PlayerActor()->m_maxFocus = focus;
    m_maxFocus = focus;
    PlayerActor()->m_focus = focus;
    m_focus = focus;
    UpdateFocus();
    UpdateBackground();
}

// PON_TEST: conv=thiscall ret=void seeds=96 use=player poke=0x002CF220:0x40C10000 poke=0x40C10044:{0|3|5}
// PON_TEST: poke=0x4F0003D4:{3|5} poke=0x4F0003D0:{0x41A00000|0x3F800000|0x7FC00000} poke=0x40B003D4:{0x41A00000|0}
// PON_TEST: poke=0x4F0003CC:{0x41A00000|0xBF800000} poke=0x40B003D0:{0x41A00000|0x40000000|0x7FC00000}
PON_FUNC(0x000F83AF) void CFocusBarOverlay::UpdateStage() {
    s32 stage = g_pPlayer->m_44;
    if (m_playerStage != stage) {
        m_playerStage = stage;
        m_focus = -1.0f;
    }
    if (m_maxFocus != PlayerActor()->m_maxFocus) {
        m_maxFocus = PlayerActor()->m_maxFocus;
        UpdateBackground();
        m_focus = -1.0f;
    }
    if (m_focus != PlayerActor()->m_focus) {
        m_focus = PlayerActor()->m_focus;
        UpdateFocus();
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void seeds=96 use=player poke=0x002CF220:0x40C10000 poke=0x40C10044:{0|3|0|5}
// PON_TEST: poke=0x4F0003C4:{0|3|-1} poke=0x4F00035C:{1|0x21|0xFFFFFFFF}
PON_FUNC(0x000F8449) void CFocusBarOverlay::Update(LouiePad* pad) {
    if (g_gamePointers->playerActor == NULL)
        return;
    s32 stage = g_pPlayer->m_44;
    if (m_stage != stage) {
        m_stage = stage;
        if (stage == 0) {
            RimTrace("WARNING -- FocusStage just set to FocusStage_NoFocus.\n");
            m_flags = (m_flags & ~1u) | 0x20;
            return;
        }
    } else if (stage == 0) {
        return;
    }
    UpdateStage();
}

// ==== CFMVOverlay::OnStart, CReticleOverlay::Update ================================================

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F849E) void CFMVOverlay::OnStart() {
    InitSeenIndex();
    ShowSubtitleLayer();
    FMVLouieFile::OnStart();
}

// PON_TEST: conv=thiscall args={0|0x3F000000|0x7FC00000} ret=void
PON_FUNC(0x000F84B5) void CReticleOverlay::UpdateCurves(f32 fraction) {
    FadeCurves();
    UpdateCurveAlpha(fraction);
    UpdateSpreadCurves();
}

// The reticle's state (manager + 8): 1 none, 20 / spread steps while a target is
// in range or a fight camera runs; the curves fade in by the range fraction.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=256 use=mgr,player stub=0x000F6664:{0|0|0|1}
// PON_TEST: poke=0x002EEC5C:0x40D10000 poke=0x40D102AC:0x40D20000 stub=0x00054C97:{0|0|0x40D30000|0|0x40D30000}
// PON_TEST: stub=0x000F6589:{0|0|0|1} poke=0x40B003E0:{0|0x40D40000|0x40D40000} poke=0x40D40004:{0|1} poke=0x40D40008:{0|0|2}
// PON_TEST: poke=0x002CF220:0x40C10000 poke=0x40C101A8:{3|3|0} stub=0x000F659B:{0|1|0x3F000000|2|0x7FC00000}
// PON_TEST: poke=0x40B004C8:{0|4} poke=0x40800008:{0|1|2|20} poke=0x4F0003C0:{1|2|20|-1}
PON_FUNC(0x000F84D7) void CReticleOverlay::Update(LouiePad* pad) {
    if (UpdateWeapon())
        return;
    s32* state = &g_louieManager_002EFB4C->m_reticleType;
    f32 fraction = 0.0f;
    void* fightCamera = g_hudViewport_002EEC5C->m_camBlender->FindCamera(0xC, false, 1.0f);
    void* camera2 = g_hudViewport_002EEC5C->m_camBlender->FindCamera(2, false, 1.0f);
    void* camera9 = g_hudViewport_002EEC5C->m_camBlender->FindCamera(9, false, 1.0f);
    bool forced = false;
    if (!IsLockedOn()) {
        HudTargetInfo* target = PlayerActor()->m_target;
        if (target != NULL && g_pPlayer->m_1A8 == 3) {
            fraction = (f32)GetRangeFraction();
            if (fraction > 0.0f && fraction <= 1.0f)
                StepSpread(state);
            else
                *state = (PlayerActor()->m_4C8 & 4) ? 0x14 : 1;
        } else if ((camera2 != NULL || camera9 != NULL) && target != NULL && (target->m_08 != 0 || target->m_04 != 0)) {
            forced = true;
            StepSpread(state);
        } else if (fightCamera != NULL) {
            StepSpread(state);
        } else {
            *state = 1;
        }
        if (m_type != *state || fightCamera != NULL || forced) {
            UpdateReticleType();
            m_type = *state;
            SendEvent(1, 0);
        }
    }
    if (*state > 1) {
        UpdateCurves(fraction);
        SendEvent(2, 0);
    }
}

// ==== CPauseMenuOverlay ============================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F8652) CPauseMenuOverlay::CPauseMenuOverlay() {}

// The pause button: closes the "Pause Menu" group when the game is paused
// (state 1), opens the file when it is not (state 0).
// PON_TEST: conv=thiscall ret=void seeds=96 use=mgr poke=0x4F00035C:{0|1|0x41} poke=0x002EED34:{0|1|2}
// PON_TEST: poke=0x4F0002EC:0x40300000 poke=0x40300064:0x40310000
// PON_TEST: poke=0x40310000:{0x73756150|0x73756150} poke=0x40310004:{0x654D2065|0x654D2066} poke=0x40310008:0x0000756E
PON_FUNC(0x000F8664) void CPauseMenuOverlay::Toggle() {
    if (m_flags & 1) {
        if (g_pauseState_002EED34 == 1 && strcmp(m_currentGroup->m_name, "Pause Menu") == 0)
            g_louieManager_002EFB4C->StopFile(this);
    } else if (g_pauseState_002EED34 == 0) {
        g_louieManager_002EFB4C->StartFile(this, 0, 1);
    }
}

// PON_TEST: conv=thiscall ret=void use=mgr
PON_FUNC(0x000F86BC) void CPauseMenuOverlay::OnStart() {
    SX2Game_SetSoundState(1, 0, 1);
    g_louieManager_002EFB4C->Pause(0);
}

// PON_TEST: conv=thiscall ret=int use=mgr
PON_FUNC(0x000F86D8) BOOL CPauseMenuOverlay::OnStop() {
    SX2Game_SetSoundState(0, 0, 1);
    g_louieManager_002EFB4C->Pause(1);
    return TRUE;
}

// Restarts at level 0x13, load point 2 (hypothesis: the training level).
// PON_TEST: ret=void
PON_FUNC(0x000F86F7) void CPauseMenuOverlay::RestartLevel() {
    Pad_ResetAll_0003AC87();
    ScheduleLoadLevel_001383B3(0x13, 2, 0, 0);
}

// PON_TEST: conv=thiscall ret=void use=mgr
PON_FUNC(0x000F870D) void CPauseMenuOverlay::OnFinished() {
    LouieFile::OnFinished();
    g_louieManager_002EFB4C->m_pauseMenu = this;
}

// ==== CChoicePromptOverlay (1/3) ===================================================================

// Takes the letterbox away while the prompt shows.
// PON_TEST: conv=thiscall ret=void stub=0x00041EEC:{0|2|-1|1}
PON_FUNC(0x000F871F) void CChoicePromptOverlay::OnStart() {
    m_letterbox = SX2Game_Letterbox(-2);
    if (m_letterbox > 0) {
        for (s32 i = 0; i < m_letterbox; i++)
            SX2Game_Letterbox(0);
    }
    m_stackTop = 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F8756) void CChoicePromptOverlay::SendEventC() {
    SendEvent(0xC, 0);
}

// PON_TEST: conv=thiscall ret=void use=mgr
PON_FUNC(0x000F8760) void CChoicePromptOverlay::Close() {
    g_louieManager_002EFB4C->StopFile(this);
}

// PON_TEST: conv=thiscall ret=void use=mgr
PON_FUNC(0x000F876D) void CChoicePromptOverlay::OnFinished() {
    LouieFile::OnFinished();
    g_louieManager_002EFB4C->m_choicePrompt = this;
}

// ==== PendingPrompt, CPromptManager (1/3) ==========================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F877E) PendingPrompt::PendingPrompt() {
    m_id = -1;
    memset(m_data, 0, sizeof(m_data));
}

// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x000F8798) PendingPrompt::PendingPrompt(s32 id) {
    m_id = id;
    memset(m_data, 0, sizeof(m_data));
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F87B7) CPromptManager::CPromptManager() {}

// PON_TEST: conv=thiscall ret=int use=hooks
PON_FUNC(0x000F87C9) BOOL CPromptManager::OnStop() {
    s32* showing = GetHookValue(0xD);
    if (*showing != 0) {
        RimTrace("CPromptManager::OnStop -- Overlay was forcibly stopped while displaying a message!\n");
        *showing = 0;
    }
    return TRUE;
}

// PON_TEST: args=int ret=void
PON_FUNC(0x000F87EB) void CPromptManager::SetAnswer(s32 id) {
    s_answer = id;
}

// PON_TEST: conv=thiscall args=0x40100100 ret=void use=mgr,hooks poke=0x40100100:{-1|0|7}
PON_FUNC(0x000F87F5) void CPromptManager::Show(PendingPrompt* prompt) {
    g_louieManager_002EFB4C->StartFile(this, 0, 1);
    if (prompt->m_id >= 0) {
        *GetHookValue(0) = prompt->m_id;
        *GetHookValue(0xE) = prompt->m_data[0];
        *GetHookValue(0xF) = prompt->m_data[1];
    }
}

// ==== CStaticPromptOverlay =========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F8840) CStaticPromptOverlay::CStaticPromptOverlay() {}

// PON_TEST: ret=void poke=0x0030B94C:{0|3}
PON_FUNC(0x000F8852) void CStaticPromptOverlay::ResetCount() {
    s_count = 0;
}

// Shows the previous queued message instead of stopping while there is one.
// PON_TEST: conv=thiscall ret=int seeds=96 use=mgr,hooks poke=0x0030B94C:{-1|0|1|2|9|10|11}
// PON_TEST: poke=0x0030B950:0x11 poke=0x0030B954:0x12 poke=0x0030B958:0x13 poke=0x0030B95C:0x21 poke=0x0030B960:0x22
// PON_TEST: poke=0x0030B964:0x23 poke=0x0030B9B0:0x91 poke=0x0030B9B4:0x92 poke=0x0030B9B8:0x93
PON_FUNC(0x000F885A) BOOL CStaticPromptOverlay::OnStop() {
    if (s_count < 0 || s_count >= 10)
        return TRUE;
    s_count--;
    if (s_count <= 0 || s_count >= 10)
        return TRUE;
    *GetHookValue(0) = s_prompts[s_count - 1].m_text;
    *GetHookValue(1) = s_prompts[s_count - 1].m_arg0;
    *GetHookValue(2) = s_prompts[s_count - 1].m_arg1;
    g_louieManager_002EFB4C->ReleaseFocus_001459D3(this);
    Restart_001398EC(1);
    return FALSE;
}

// Queues a popup message (file 0x84); at most ten per frame.
// PON_TEST: args=int,{0|0x40100100} ret=void seeds=96 use=mgr,hooks poke=0x0030B94C:{0|1|9|10|11}
// PON_TEST: poke=0x40100100:0x55 poke=0x40100104:0x66 stub=0x00145551:{0|0x40300100|0x40300100}
PON_FUNC(0x000F88E7) void CStaticPromptOverlay::ShowStaticPopupMessage(s32 text, const s32* args) {
    if (s_count >= 10) {
        RimTrace("CStaticPromptOverlay::ShowStaticPopupMessage.  Warning, skipping static popup message.  More than "
                 "%d RIM calls to ShowStaticMessage on same frame.\n",
                 s_count);
        return;
    }
    LouieFile* file = g_louieManager_002EFB4C->LoadFile(0x84, 0);
    if (file == NULL)
        return;
    if (args != NULL) {
        s_prompts[s_count].m_arg0 = args[0];
        *file->GetHookValue(1) = s_prompts[s_count].m_arg0;
        s_prompts[s_count].m_arg1 = args[1];
        *file->GetHookValue(2) = s_prompts[s_count].m_arg1;
    } else {
        s_prompts[s_count].m_arg1 = 0;
        s_prompts[s_count].m_arg0 = 0;
    }
    s_prompts[s_count].m_text = text;
    *file->GetHookValue(0) = text;
    s_count++;
    g_louieManager_002EFB4C->StartFile(file, 0, 1);
}

// ==== CStartScreenManager ==========================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F89B4) CStartScreenManager::CStartScreenManager() {}

// PON_TEST: conv=thiscall ret=int poke=0x002EEC54:0x40A00000 poke=0x40A00000:{0|0x80|0x1FF}
PON_FUNC(0x000F89C6) BOOL CStartScreenManager::OnStop() {
    *(u8*)&g_gamePointers->m_000 &= 0x7F;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x000F89D2) void CStartScreenManager::Update(LouiePad* pad) {
    Animate_0013AA36(pad);
}

// PON_TEST: conv=thiscall ret=void poke=0x002EEC54:0x40A00000 poke=0x40A00000:{0|0x80|0x17F}
PON_FUNC(0x000F89D7) void CStartScreenManager::OnStart() {
    g_startScreenTimer_0030B910 = 0xC;
    *(u8*)&g_gamePointers->m_000 |= 0x80;
}

// ==== option hooks: switches =======================================================================
// Each returns 0 when nothing changed (unless forced), else 2 for off and 1 for on.
// PON_FIXTURE options: use=mgr poke=0x40800268:{0|1|5} poke=0x40800244:{0|1|5} poke=0x40800270:{0|1|5}
// PON_FIXTURE options: poke=0x40800234:{0|1|5} poke=0x40800238:{0|1|5} poke=0x4080023C:{0|1|5}

// PON_TEST: args={0|1|5},{0|1} ret=int use=options
PON_FUNC(0x000F89EA) s32 Options_SetFlag268_000F89EA(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (!force && manager->m_options.m_78 == value)
        return 0;
    manager->m_options.m_78 = value;
    return (value == 0) + 1;
}

// PON_TEST: args={0|1|5},{0|1} ret=int use=options
PON_FUNC(0x000F8A14) s32 Options_SetFlag244_000F8A14(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (!force && manager->m_options.m_54 == value)
        return 0;
    manager->m_options.m_54 = value;
    return (value == 0) + 1;
}

// PON_TEST: args={0|1|5},{0|1} ret=int use=options
PON_FUNC(0x000F8A3E) s32 Options_SetFlag270_000F8A3E(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (!force && manager->m_options.m_80 == value)
        return 0;
    manager->m_options.m_80 = value;
    return (value == 0) + 1;
}

// PON_TEST: args={0|1|5},{0|1} ret=int use=options
PON_FUNC(0x000F8A68) s32 Options_SetFlag234_000F8A68(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (!force && manager->m_options.m_44 == value)
        return 0;
    manager->m_options.m_44 = value;
    return (value == 0) + 1;
}

// PON_TEST: args={0|1|5},{0|1} ret=int use=options
PON_FUNC(0x000F8A92) s32 Options_SetFlag238_000F8A92(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (!force && manager->m_options.m_48 == value)
        return 0;
    manager->m_options.m_48 = value;
    return (value == 0) + 1;
}

// PON_TEST: args={0|1|5},{0|1} ret=int use=options
PON_FUNC(0x000F8ABC) s32 Options_SetFlag23C_000F8ABC(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (!force && manager->m_options.m_4C == value)
        return 0;
    manager->m_options.m_4C = value;
    return (value == 0) + 1;
}

// ==== option backup ================================================================================

// Saves one option (index 0..16; 6 has nothing to save) while the options
// screen is open; switches are kept as bytes.
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|-1} ret=void seeds=128 use=mgr
PON_FUNC(0x000F8AE6) void Options_Backup_000F8AE6(s32 index) {
    LouieOptions* options = &g_louieManager_002EFB4C->m_options;
    OptionsBackup* backup = &g_optionsBackup_0030B914;
    switch (index) {
    case 0:
        backup->m_264 = options->m_74;
        break;
    case 1:
        backup->m_244 = options->m_54 != 0;
        break;
    case 2:
        backup->m_220 = options->m_30;
        break;
    case 3:
        backup->m_224 = options->m_34;
        break;
    case 4:
        backup->m_22C = options->m_3C;
        break;
    case 5:
        backup->m_230 = options->m_40;
        break;
    case 7:
        backup->m_270 = options->m_80 != 0;
        break;
    case 8:
        backup->m_234 = options->m_44 != 0;
        break;
    case 9:
        backup->m_238 = options->m_48 != 0;
        break;
    case 10:
        backup->m_268 = options->m_78 != 0;
        break;
    case 11:
        backup->m_23C = options->m_4C != 0;
        break;
    case 12:
        backup->m_254 = options->m_64;
        break;
    case 13:
        backup->m_25C = options->m_6C != 0;
        break;
    case 14:
        backup->m_260 = options->m_70;
        break;
    case 15:
        backup->m_274 = options->m_84 != 0;
        break;
    case 16:
        backup->m_278 = options->m_88 != 0;
        break;
    }
}

// Restores one option (index 6 resets option 0x002D5EE8 to -1).
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|-1} ret=void seeds=128 use=mgr
PON_FUNC(0x000F8C27) void Options_Restore_000F8C27(s32 index) {
    LouieOptions* options = &g_louieManager_002EFB4C->m_options;
    OptionsBackup* backup = &g_optionsBackup_0030B914;
    switch (index) {
    case 0:
        options->m_74 = backup->m_264;
        break;
    case 1:
        options->m_54 = backup->m_244;
        break;
    case 2:
        options->m_30 = backup->m_220;
        break;
    case 3:
        options->m_34 = backup->m_224;
        break;
    case 4:
        options->m_3C = backup->m_22C;
        break;
    case 5:
        options->m_40 = backup->m_230;
        break;
    case 6:
        g_option_002D5EE8 = -1;
        break;
    case 7:
        options->m_80 = backup->m_270;
        break;
    case 8:
        options->m_44 = backup->m_234;
        break;
    case 9:
        options->m_48 = backup->m_238;
        break;
    case 10:
        options->m_78 = backup->m_268;
        break;
    case 11:
        options->m_4C = backup->m_23C;
        break;
    case 12:
        options->m_64 = backup->m_254;
        break;
    case 13:
        options->m_6C = backup->m_25C;
        break;
    case 14:
        options->m_70 = backup->m_260;
        break;
    case 15:
        options->m_84 = backup->m_274;
        break;
    case 16:
        options->m_88 = backup->m_278;
        break;
    }
}

// SUList<SX3PlayerGoal>::GetTotalCount (SUList.h).
// PON_TEST: conv=thiscall ret=int use=blocks
template <> PON_FUNC(0x000F8D65) s32 SUList<SX3PlayerGoal>::GetTotalCount() {
    return GetTotalCountBody();
}

// ==== CChoicePromptOverlay (2/3) ===================================================================

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F8D7B) void CChoicePromptOverlay::ClearChoices() {
    m_choices.Clear();
    m_cancelEvent = -1;
    m_title = -1;
    m_scroll = 0;
    m_selection = 0;
}

// Saves the prompt on the stack: title, (text, event) pairs, -2, cancel event.
// "choices": up to three choices at 0x40400000.. (head at +0x2D0).
// PON_FIXTURE choices: poke=0x4F0003D0:{0|0x40400000|0x40400000|0x40400000} poke=0x4F0003D8:{0|3|5|1}
// PON_FIXTURE choices: poke=0x40400000:{0x40400100|0|0x40400100} poke=0x40400008:0x1A31 poke=0x4040000C:0xE
// PON_FIXTURE choices: poke=0x40400100:{0x40400200|0} poke=0x40400108:0xE4 poke=0x4040010C:0xF
// PON_FIXTURE choices: poke=0x40400200:0 poke=0x40400208:0x1234 poke=0x4040020C:0x10
// PON_TEST: conv=thiscall ret=void use=choices poke=0x4F0004AC:{0|20|40|0xEC} poke=0x4F0003C8:{5|-1} poke=0x4F0003CC:{0x1988|-1}
PON_FUNC(0x000F8DA7) void CChoicePromptOverlay::PushState() {
    u32 top = m_stackTop;
    m_stack[top] = (s16)m_title;
    top++;
    for (SULinkNode<ChoiceEntry>* node = m_choices.m_head; node != NULL; node = node->m_next) {
        m_stack[top] = (s16)node->m_data.m_text;
        m_stack[top + 1] = (s16)node->m_data.m_event;
        top += 2;
    }
    m_stack[top] = -2;
    m_stack[top + 1] = (s16)m_cancelEvent;
    m_stackTop += 20;
}

// Text hooks of the four visible choices (the selected one in colour 11, the
// others 12), title and cancel event.
// PON_TEST: conv=thiscall ret=void seeds=128 use=choices,hooks poke=0x4F0003C4:{0|1|2|-1} poke=0x4F0003C0:{0|1|2}
PON_FUNC(0x000F8E12) void CChoicePromptOverlay::RefreshDisplay() {
    for (const s32* hook = kChoiceTextHooks; hook < kChoiceTextHooks + 6; hook++)
        *GetHookValue(*hook) = -1;
    *GetHookValue(4) = m_title;
    *GetHookValue(5) = m_cancelEvent;
    s32 index = 0;
    for (SULinkNode<ChoiceEntry>* node = m_choices.m_head; node != NULL; index++) {
        SULinkNode<ChoiceEntry>* current = node;
        node = node->m_next;
        if (index >= m_scroll && index < m_scroll + 4) {
            s32 text = current->m_data.m_text;
            *GetHookValue(kChoiceTextHooks[index - m_scroll]) = text;
            s32 colour = *GetHookValue(index - m_scroll == m_selection ? 0xB : 0xC);
            *GetHookValue(kChoiceColourHooks[index - m_scroll]) = colour;
        }
    }
}

// Moves the selection, scrolling lists of more than four choices.
// PON_TEST: conv=thiscall args={0|1} ret=void seeds=128 poke=0x4F0003C0:{0|1|2|3} poke=0x4F0003C4:{0|1|2}
// PON_TEST: poke=0x4F0003D8:{0|1|3|4|5|7}
PON_FUNC(0x000F8EDB) void CChoicePromptOverlay::MoveSelection(BOOL up) {
    s32 selection = m_selection;
    s32 count = m_choices.m_count;
    BOOL changed = FALSE;
    if (up) {
        if (selection > 0) {
            selection--;
            changed = TRUE;
        }
    } else {
        s32 last = count < 4 ? count - 1 : 3;
        if (selection < last) {
            selection++;
            changed = TRUE;
        }
    }
    if (count > 4) {
        if (!up) {
            if (m_selection == 3 && m_scroll + 4 < count) {
                m_scroll++;
                changed = TRUE;
            }
        } else if (m_selection == 0 && m_scroll > 0) {
            m_scroll--;
            changed = TRUE;
        }
    }
    if (changed) {
        m_selection = selection;
        RefreshDisplay();
    }
}

// Runs the selected choice's event (100..199 go to the load/save manager).
// PON_TEST: conv=thiscall ret=void seeds=96 use=choices,mgr poke=0x4F0003C0:{0|1|2} poke=0x4F0003C4:{0|1}
// PON_TEST: poke=0x4040000C:{0xE|100|199|200|99}
PON_FUNC(0x000F8F69) void CChoicePromptOverlay::Select() {
    SX2Game_ClearPadInput();
    SULinkNode<ChoiceEntry>* node = m_choices.m_head;
    if (node == NULL)
        return;
    s32 index = -m_scroll;
    for (;;) {
        SULinkNode<ChoiceEntry>* current = node;
        node = node->m_next;
        if (index == m_selection) {
            s32 event = current->m_data.m_event;
            if (event >= 100 && event <= 199)
                ((HudLoadSave*)g_louieManager_002EFB4C->m_loadSave)->OnOverlayEvent(event, this);
            else
                Game_OnMenuEvent_0002BCF4(event, this);
            return;
        }
        index++;
        if (node == NULL)
            return;
    }
}

// ==== CPromptManager (2/3), CInteractOverlay's deleting destructor ================================

// PON_TEST: ret=void poke=0x002D5EEC:{-1|3}
PON_FUNC(0x000F8FC6) void CPromptManager::ClearPending() {
    s_pending.Clear();
    s_answer = -1;
}

// ==== option hooks: values =========================================================================
// Each clamps and returns the value, or 0 when nothing changed (unless forced).
// PON_FIXTURE values: use=mgr poke=0x40800220:{0|50|100} poke=0x40800224:{0|50|100} poke=0x40800260:{1|50|100}
// PON_FIXTURE values: poke=0x40800264:{1|50|100} poke=0x4080022C:{0|50|100} poke=0x40800230:{0|5|11}

// PON_TEST: args={-5|0|1|50|100|101},{0|1} ret=int use=values
PON_FUNC(0x000F8FF4) s32 Options_SetVolume220_000F8FF4(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (value < 0)
        value = 0;
    else if (value > 100)
        value = 100;
    if (!force && manager->m_options.m_30 == value)
        return 0;
    manager->m_options.m_30 = value;
    return value;
}

// PON_TEST: args={-5|0|1|50|100|101},{0|1} ret=int use=values
PON_FUNC(0x000F9027) s32 Options_SetVolume224_000F9027(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (value < 0)
        value = 0;
    else if (value > 100)
        value = 100;
    if (!force && manager->m_options.m_34 == value)
        return 0;
    manager->m_options.m_34 = value;
    return value;
}

// PON_TEST: args={-5|0|1|50|100|101},{0|1} ret=int use=values
PON_FUNC(0x000F905A) s32 Options_Set260_000F905A(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (value < 1)
        value = 1;
    else if (value > 100)
        value = 100;
    if (!force && manager->m_options.m_70 == value)
        return 0;
    manager->m_options.m_70 = value;
    return value;
}

// PON_TEST: args={-5|0|1|50|100|101},{0|1} ret=int use=values
PON_FUNC(0x000F908F) s32 Options_Set264_000F908F(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (value < 1)
        value = 1;
    else if (value > 100)
        value = 100;
    if (!force && manager->m_options.m_74 == value)
        return 0;
    manager->m_options.m_74 = value;
    return value;
}

// PON_TEST: args={-5|0|1|50|100|101},{0|1} ret=int use=values
PON_FUNC(0x000F90C4) s32 Options_SetVolume22C_000F90C4(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (value < 0)
        value = 0;
    else if (value > 100)
        value = 100;
    if (!force && manager->m_options.m_3C == value)
        return 0;
    manager->m_options.m_3C = value;
    return value;
}

// These three return the clamped value either way.
// PON_TEST: args={-5|0|5|11|12},{0|1} ret=int use=values
PON_FUNC(0x000F90F7) s32 Options_Set230_000F90F7(s32 value, BOOL force) {
    LouieManager* manager = g_louieManager_002EFB4C;
    if (value < 0)
        value = 0;
    else if (value > 11)
        value = 11;
    if (force || manager->m_options.m_40 != value)
        manager->m_options.m_40 = value;
    return value;
}

// PON_TEST: args={-5|0|5|11|12},{0|1} ret=int poke=0x002EF59C:{0|5|11}
PON_FUNC(0x000F9127) s32 Options_SetLanguage_000F9127(s32 value, BOOL force) {
    if (value < 0)
        value = 0;
    else if (value > 11)
        value = 11;
    if (force || g_language_002EF59C != value)
        g_language_002EF59C = value;
    return value;
}

// PON_TEST: args={-5|0|5|11|12},{0|1} ret=int poke=0x002D5EE8:{0|5|11}
PON_FUNC(0x000F9150) s32 Options_Set2D5EE8_000F9150(s32 value, BOOL force) {
    if (value < 0)
        value = 0;
    else if (value > 11)
        value = 11;
    if (force || g_option_002D5EE8 != value)
        g_option_002D5EE8 = value;
    return value;
}

// Shows options 0..5 on the options screen (int hook 6 the index, 7 the value).
// PON_TEST: args=0x40300100,{3|9} ret=void seeds=96 use=mgr,hooks
// PON_TEST: stub=0x000F8FF4:{0|20} stub=0x000F9027:{0|30} stub=0x000F908F:{0|40} stub=0x000F89EA:{0|1|2}
// PON_TEST: stub=0x000F8A14:{0|1|2} stub=0x000F8A3E:{0|2}
PON_FUNC(0x000F9179) void Options_UpdateDisplay_000F9179(LouieFile* file, s32 event) {
    LouieOptions* options = &g_louieManager_002EFB4C->m_options;
    s32* index = file->GetHookValue(6);
    s32* result = file->GetHookValue(7);
    for (s32 i = 0; i < 6; i++) {
        *index = i;
        s32 shown;
        switch (i) {
        case 0:
            shown = Options_SetVolume220_000F8FF4(options->m_30, TRUE);
            break;
        case 1:
            shown = Options_SetVolume224_000F9027(options->m_34, TRUE);
            break;
        case 2:
            shown = Options_Set264_000F908F(options->m_74, TRUE);
            break;
        case 3:
            shown = Options_SetFlag268_000F89EA(options->m_78, TRUE);
            break;
        case 4:
            shown = Options_SetFlag244_000F8A14(options->m_54, TRUE);
            break;
        case 5:
            shown = Options_SetFlag270_000F8A3E(options->m_80, TRUE);
            break;
        }
        if (shown > 0) {
            *result = shown;
            file->SendEvent(event, 0);
        }
    }
    *index = 0;
}

// ==== SUList / SU_LinkList instances ===============================================================

// Folded: also the float hooks (0x001396EE) use it.
// "vars": three int variables (nodes link at +0x10).
// PON_TEST: conv=thiscall args={0|1|2|3|5|0x10} ret=ptr poke=0x4F000108:{0|0x40400000|0x40400000}
// PON_TEST: poke=0x40400010:{0x40400100|0} poke=0x40400110:{0x40400200|0} poke=0x40400210:0
template <> PON_FUNC(0x000F9233) SUList<LouieIntVar>::Node* SUList<LouieIntVar>::GetAt(u32 index) {
    return GetAtBody(index);
}

// Folded between the element types whose operator== compares one word.
// PON_TEST: conv=thiscall args=0x40100100,{0|0x40400000} ret=ptr poke=0x4F000100:{0|0x40400000|0x40400100}
// PON_TEST: poke=0x40100100:{5|6|7} poke=0x40400000:{0x40400100|0} poke=0x40400008:{5|9}
// PON_TEST: poke=0x40400100:{0x40400200|0} poke=0x40400108:{6|5} poke=0x40400200:0 poke=0x40400208:{7|1}
template <> PON_FUNC(0x000F924B) SULinkNode<PendingPrompt>* SU_LinkList<PendingPrompt>::Find(const PendingPrompt& value,
                                                                                          SULinkNode<PendingPrompt>* after) {
    return FindBody(value, after);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0|0x40500000}
template <> PON_FUNC(0x000F9273) SULinkNode<ChoiceEntry>* SU_LinkList<ChoiceEntry>::NewNode(SULinkNode<ChoiceEntry>* prev,
                                                                                         SULinkNode<ChoiceEntry>* next,
                                                                                         const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0|0x40500000}
template <> PON_FUNC(0x000F92AE) SULinkNode<PendingPrompt>* SU_LinkList<PendingPrompt>::NewNode(
    SULinkNode<PendingPrompt>* prev, SULinkNode<PendingPrompt>* next, const char* name) {
    return NewNodeBody(prev, next, name);
}

// ==== the goals screen (file 4) ====================================================================

// Shows the player's goals from line `start` (four lines; kind 2 goals have a
// line of their own).
// "goals": the player's goal list (CSX3Player+0xDC) with three goals, and file
// 4's int variables (eight nodes at 0x40600000..).
// PON_FIXTURE goals: poke=0x002CF220:0x40C10000 poke=0x40C100E4:{0x40400000|0} stub=0x000F8D65:{3|5|9}
// PON_FIXTURE goals: poke=0x40400000:{2|1} poke=0x40400004:{1|0} poke=0x4040000C:0x1001 poke=0x40400010:0x77 poke=0x40400018:0x40400100
// PON_FIXTURE goals: poke=0x40400100:{1|2} poke=0x40400104:{0|1} poke=0x4040010C:0x1002 poke=0x40400110:0x78 poke=0x40400118:{0x40400200|0}
// PON_FIXTURE goals: poke=0x40400200:3 poke=0x40400204:{0x101|0} poke=0x4040020C:0x1003 poke=0x40400210:0x79 poke=0x40400218:0
// PON_FIXTURE goals: stub=0x00144F56:0x40300000 poke=0x40300184:0x40600000 poke=0x40600010:0x40600100
// PON_FIXTURE goals: poke=0x40600110:0x40600200 poke=0x40600210:0x40600300 poke=0x40600310:0x40600400 poke=0x40600410:0
// PON_TEST: args={-1|0|1|2|5} ret=void seeds=96 use=goals,hooks
PON_FUNC(0x000F92EF) void Goals_Show_000F92EF(s32 start) {
    SUList<SX3PlayerGoal>* goals = &g_pPlayer->m_goals;
    LouieFile* file = LouieManager_FindFile4_00144F56();
    for (const s32* line = kGoalLineEvents; line < kGoalLineEvents + 5; line++) {
        file->m_intVars.GetAtBody(1)->m_data.value = -1;
        file->m_intVars.GetAtBody(3)->m_data.value = 0;
        file->SendEvent(*line, 0);
    }
    s32* scrollUp = file->GetHookValue(7);
    s32* scrollDown = file->GetHookValue(8);
    *scrollUp = start <= 0 ? 0 : -1;
    *scrollDown = g_pPlayer->m_goals.GetTotalCount() - start <= 4 ? 0 : -1;
    s32 index = 0;
    const s32* line = kGoalLineEvents;
    for (SUListNode<SX3PlayerGoal>* node = goals->m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_kind == 2) {
            file->m_intVars.GetAtBody(1)->m_data.value = node->m_data.m_id;
            file->m_intVars.GetAtBody(3)->m_data.value = node->m_data.m_done ? 100 : 0;
            file->SendEvent(0xA, 0);
        } else {
            if (index >= start && line < kGoalLineEvents + 4) {
                file->m_intVars.GetAtBody(1)->m_data.value = node->m_data.m_id;
                file->m_intVars.GetAtBody(3)->m_data.value = node->m_data.m_done ? 100 : 0;
                file->m_intVars.GetAtBody(4)->m_data.value = node->m_data.m_value;
                file->SendEvent(*line, 0);
                line++;
            }
            index++;
        }
    }
}

// Scrolls the goals (TRUE when it moved).
// PON_TEST: args={0|1} ret=int poke=0x002CF220:0x40C10000 stub=0x000F8D65:{3|5|9} poke=0x0030B948:{0|1|4|5}
PON_FUNC(0x000F9469) BOOL Goals_Scroll_000F9469(BOOL up) {
    s32 count = g_pPlayer->m_goals.GetTotalCount();
    if (count <= 4)
        return FALSE;
    if (!up) {
        if (g_goalScroll_0030B948 + 4 >= count)
            return FALSE;
        g_goalScroll_0030B948++;
    } else {
        if (g_goalScroll_0030B948 <= 0)
            return FALSE;
        g_goalScroll_0030B948--;
    }
    Goals_Show_000F92EF(g_goalScroll_0030B948);
    return TRUE;
}

// ==== CChoicePromptOverlay (3/3), CPromptManager (3/3) =============================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F94BE) CChoicePromptOverlay::CChoicePromptOverlay() {
    m_letterbox = -1;
    m_stackTop = 0;
    ClearChoices();
}

// The list's destructor clears it (SU_LinkList.h).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F9513) CChoicePromptOverlay::~CChoicePromptOverlay() {}

// PON_TEST: conv=thiscall ret=void use=mgr poke=0x4F00035C:{0|1|0x41}
PON_FUNC(0x000F9529) void CChoicePromptOverlay::Show() {
    if (m_flags & 1) {
        RimTrace("WARNING -- Trying to show a choice prompt, but one is already showing.\n");
        return;
    }
    g_louieManager_002EFB4C->StartFile(this, 0, 1);
    SendEvent(5, 0);
    RefreshDisplay();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F9565) CPromptManager::~CPromptManager() {
    ClearPending();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00035C:{0|1|0x21}
PON_FUNC(0x000F957B) void CPromptManager::OnFinished() {
    ClearPending();
    m_flags |= 0x20;
    SetActive(FALSE);
}

// Answers the prompt being shown (event 2 when the id matches) or shows the next
// pending one.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=96 use=hooks poke=0x002D5EEC:{-1|0|5|-1}
// PON_TEST: poke=0x0030B9D0:{0|1|2} poke=0x0030B9C8:0x40400000
PON_FUNC(0x000F9595) void CPromptManager::Update(LouiePad* pad) {
    if (s_answer >= 0) {
        if (*GetHookValue(0) == s_answer)
            SendEvent(2, 0);
        s_answer = -1;
    } else if (s_pending.m_count != 0) {
        if (*GetHookValue(0xD) == 0) {
            Show(&s_pending.m_head->m_data);
            SULinkList_RemoveHead_000A51CA(&s_pending);
        }
    }
}

// Shows file 0x56 with the value in its first int variable.
// PON_TEST: args={-1|0|7} ret=void stub=0x00145B7C:{0|0x40300000} poke=0x40300184:0x40400000 stub=0x000F6A20:{0|1|2}
PON_FUNC(0x000F95FA) void Overlays_ShowFile56_000F95FA(s32 value) {
    LouieFile* file = LouieManager_ShowFile_00145B7C(0x56, 0);
    if (value < 0 || file == NULL)
        return;
    if (file->m_intVars.GetTotalCount() > 0)
        file->m_intVars.m_head->m_data.value = value;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40400000} stub=0x000F9273:{0x40500000}
template <> PON_FUNC(0x000F962D) ChoiceEntry* SU_LinkList<ChoiceEntry>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40400000} stub=0x000F92AE:{0x40500000}
template <> PON_FUNC(0x000F9655) PendingPrompt* SU_LinkList<PendingPrompt>::AddTail(const char* name) {
    return AddTailBody(name);
}

// Event 0 sets the title, 1 the cancel event, others add a choice.
// PON_TEST: conv=thiscall args=int,{0|1|2|0xE} ret=void stub=0x000F962D:{0x40500008}
PON_FUNC(0x000F967D) void CChoicePromptOverlay::AddChoice(s32 text, s32 event) {
    switch (event) {
    case 0:
        m_title = text;
        break;
    case 1:
        m_cancelEvent = text;
        break;
    default: {
        ChoiceEntry* entry = m_choices.AddTail("ChoicePrompt");
        entry->m_event = event;
        entry->m_text = text;
        break;
    }
    }
}

// Restores the prompt saved last.
// "stack": two saved prompts (title, pairs, -2, cancel).
// PON_FIXTURE stack: poke=0x4F0003E4:0x1A310005 poke=0x4F0003E8:0x00E4000E poke=0x4F0003EC:0xFFFE000F poke=0x4F0003F0:0x00001988
// PON_FIXTURE stack: poke=0x4F0003F8:0x00110006 poke=0x4F0003FC:0x00120013 poke=0x4F000400:0x00000014 poke=0x4F000404:0x1234FFFE
// PON_FIXTURE stack: poke=0x4F00040C:0xFFFE0007 poke=0x4F000410:0x00000020
// PON_TEST: conv=thiscall ret=void use=stack,hooks poke=0x4F0004AC:{0|20|40}
PON_FUNC(0x000F96C1) void CChoicePromptOverlay::PopState() {
    if (m_stackTop == 0)
        return;
    m_stackTop -= 20;
    ClearChoices();
    u32 i = m_stackTop;
    m_title = m_stack[i];
    i++;
    while (m_stack[i] != -2) {
        AddChoice(m_stack[i], m_stack[i + 1]);
        i += 2;
    }
    m_cancelEvent = m_stack[i + 1];
    RefreshDisplay();
    SendEvent(4, 0);
    if (m_stackTop == 0)
        *GetHookValue(0xD) = 0;
}

// Shows a prompt from `size` words: (text, event) pairs (event 0 = title, 1 =
// cancel). With `push` an open prompt is saved first; `extra` gives two
// arguments (int hooks 0xE, 0xF).
// PON_TEST: conv=thiscall args={0|0x40100100},{0|1|2|3|6|-2},{0|1},{0|0x40300100} ret=void seeds=128
// PON_TEST: poke=0x4F00035C:{0|1|0x41} poke=0x40100100:0x1A31 poke=0x40100104:0 poke=0x40100108:0xE4
// PON_TEST: poke=0x4010010C:0xE poke=0x40100110:0x1988 poke=0x40100114:1 use=hooks
PON_FUNC(0x000F9762) void CChoicePromptOverlay::ShowChoicePrompt(const s32* data, s32 size, BOOL push,
                                                                  const s32* extra) {
    if (data == NULL || size % 2 != 0) {
        RimTrace("CChoicePromptOverlay::ShowChoicePrompt -- Bad data aChoiceData %x nSize %d\n", data, size);
        return;
    }
    BOOL hidden = ~m_flags & 1;
    if (!hidden && push)
        PushState();
    if (extra != NULL) {
        *GetHookValue(0xE) = extra[0];
        *GetHookValue(0xF) = extra[1];
    }
    ClearChoices();
    if (size > 1) {
        const s32* pair = data;
        for (s32 i = 1; i < size; i += 2) {
            AddChoice(pair[0], pair[1]);
            pair += 2;
        }
    }
    if (hidden) {
        Show();
    } else {
        RefreshDisplay();
        SendEvent(4, 0);
    }
}

// ==== pending prompts, sound options =============================================================

// Queues a prompt unless one with the same id is pending.
// PON_TEST: args={5|7},{0|0x40100100} ret=void deref=0x000F924B:0:4 stub=0x000F924B:{0|0x40400000} execute=0x000F8798
// PON_TEST: stub=0x000F9655:{0x40500008} poke=0x40100100:0x11 poke=0x40100104:0x22
PON_FUNC(0x000F9845) void CPromptManager::QueuePrompt(s32 id, const s32* data) {
    PendingPrompt key(id);
    if (s_pending.Find(key, NULL) == NULL) {
        PendingPrompt* prompt = s_pending.AddTail("PendingPrompt");
        prompt->m_id = id;
        if (data != NULL)
            memcpy(prompt->m_data, data, sizeof(prompt->m_data));
    }
}

// A second entry point that only jumps to QueuePrompt (the RIM's prompt commands).
// PON_TEST: args=int,ptr ret=void
PON_FUNC(0x000F9898) void Prompt_Queue_000F9898(s32 id, const s32* data) {
    CPromptManager::QueuePrompt(id, data);
}

// PON_TEST: args=int ret=void
PON_FUNC(0x000F989D) void CPromptManager::QueuePromptNoData(s32 id) {
    QueuePrompt(id, NULL);
}

// Sets the sound engine's volumes from the options (percent; channel 1, then
// 0, 5, 2, 3, 6 from one option, 4 from another) and the vibration.
// PON_TEST: ret=void use=mgr poke=0x40800220:{0|50|100|33} poke=0x40800224:{100|7|0x1000001} poke=0x4080022C:{1|99}
// PON_TEST: poke=0x002EA6D8:0x40900000
PON_FUNC(0x000F98AB) void Options_ApplySound_000F98AB() {
    LouieOptions* options = &g_louieManager_002EFB4C->m_options;
    f32 volume = (f32)((x87)options->m_30 * (x87)0.01f);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(1, volume);
    volume = (f32)((x87)options->m_34 * (x87)0.01f);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(0, volume);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(5, volume);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(2, volume);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(3, volume);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(6, volume);
    volume = (f32)((x87)options->m_3C * (x87)0.01f);
    NP3_Create_00022E10();
    g_np3_002EA6D8->SetVolume(4, volume);
    g_louieManager_002EFB4C->SetVibration_00144839(options->m_78);
}

// The options screen's hook: the action in the hook's value (0..11 change an
// option, 12 applies the sound, 13 redraws), the result to int hook 7 and the
// hook's event when something changed.
// PON_TEST: args=0x40100100,0x40300100 ret=void seeds=128 use=mgr stub=0x001396D9:{0x40E00000|0x40E00010}
// PON_TEST: poke=0x40E00000:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|-1} poke=0x4010010C:3 poke=0x40100110:9
// The setters run for real: /GL let the original keep EDX (0) across them, and
// stubs clobber EDX.
// PON_TEST: poke=0x40800220:{0|50|100} poke=0x40800224:{0|60|100} poke=0x40800264:{1|70|100}
// PON_TEST: poke=0x40800268:{0|1} poke=0x40800244:{0|1} poke=0x40800270:{0|1}
// PON_TEST: execute=0x000F8FF4,0x000F9027,0x000F908F,0x000F89EA,0x000F8A14,0x000F8A3E
PON_FUNC(0x000F99A3) void Options_HandleHook_000F99A3(HudHookData* hook, LouieFile* file) {
    LouieOptions* options = &g_louieManager_002EFB4C->m_options;
    s32 action = *file->GetHookValue(hook->m_valueId);
    s32* result = file->GetHookValue(7);
    s32 shown = 0;
    switch (action) {
    case 0:
        shown = Options_SetVolume220_000F8FF4(options->m_30 + 1, FALSE);
        break;
    case 1:
        shown = Options_SetVolume220_000F8FF4(options->m_30 - 1, FALSE);
        break;
    case 2:
        shown = Options_SetVolume224_000F9027(options->m_34 + 1, FALSE);
        break;
    case 3:
        shown = Options_SetVolume224_000F9027(options->m_34 - 1, FALSE);
        break;
    case 4:
        shown = Options_Set264_000F908F(options->m_74 + 1, FALSE);
        break;
    case 5:
        shown = Options_Set264_000F908F(options->m_74 - 1, FALSE);
        break;
    case 6:
        shown = Options_SetFlag268_000F89EA(1, FALSE);
        break;
    case 7:
        shown = Options_SetFlag268_000F89EA(0, FALSE);
        break;
    case 8:
        shown = Options_SetFlag244_000F8A14(1, FALSE);
        break;
    case 9:
        shown = Options_SetFlag244_000F8A14(0, FALSE);
        break;
    case 10:
        shown = Options_SetFlag270_000F8A3E(1, FALSE);
        break;
    case 11:
        shown = Options_SetFlag270_000F8A3E(0, FALSE);
        break;
    case 12:
        Options_ApplySound_000F98AB();
        return;
    case 13:
        Options_UpdateDisplay_000F9179(file, hook->m_eventId);
        break;
    default:
        return;
    }
    if (shown > 0) {
        *result = shown;
        file->SendEvent(hook->m_eventId, 0);
    }
}

// ==== CChoicePromptOverlay: stop, yes/no and default prompts =======================================

// Stopping goes back to a saved prompt first; the last stop gives the letterbox back.
// PON_TEST: conv=thiscall ret=int use=hooks poke=0x4F0004AC:{0|20} poke=0x4F0003E0:{-1|0|2}
PON_FUNC(0x000F9ABA) BOOL CChoicePromptOverlay::OnStop() {
    if (m_stackTop != 0) {
        PopState();
        return FALSE;
    }
    *GetHookValue(0xD) = 0;
    if (m_letterbox > 0) {
        for (s32 i = 0; i < m_letterbox; i++)
            SX2Game_Letterbox(1);
        m_letterbox = -1;
    }
    ClearChoices();
    m_stackTop = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x000F9B16) void CChoicePromptOverlay::ShowYesNo(s32 title) {
    ClearChoices();
    m_title = title;
    AddChoice(0x1A31, 0xE);
    AddChoice(0xE4, 0xF);
    m_cancelEvent = 0x1988;
    Show();
}

// A one-choice prompt (text 0x1DD9) when none is open; else only the argument.
// PON_TEST: conv=thiscall args={0|0x40100100} ret=void use=hooks poke=0x4F00035C:{0|1|0x41} poke=0x40100100:0x77
// PON_TEST: deref=0x000F9762:0:8
PON_FUNC(0x000F9B59) void CChoicePromptOverlay::ShowDefault(const s32* extra) {
    if (!(m_flags & 1)) {
        s32 data[2];
        data[1] = 0;
        data[0] = 0x1DD9;
        *GetHookValue(0xD) = 1;
        ShowChoicePrompt(data, 2, FALSE, extra);
    } else {
        if (extra != NULL)
            *GetHookValue(0xE) = extra[0];
        SendEvent(0xE, 0);
    }
}
