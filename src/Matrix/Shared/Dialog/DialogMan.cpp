// DialogMan.cpp - Z:\M3\Code\Matrix\Shared\Dialog\DialogMan.cpp (0x00148636-0x0014A137):
// CDialogMan and the SUList instances it emitted. See DialogMan.h.
//
// Bounds: the CDialogTracker constructor follows LouieViewport.cpp; the file's
// .rdata runs from the CDialogTracker vftable / "CDialogMan::registerCallback()"
// through the table of 67 voice files (0x002AA188) and their names; the
// resource manager code starts at 0x0014A138.
#include "Matrix/Shared/Dialog/DialogMan.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define DIALOGMAN_FILE "Z:\\M3\\Code\\Matrix\\Shared\\Dialog\\DialogMan.cpp"
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- externals ----------------------------------------------------------------------------------
// The NP3 sound engine (0x002EA6D8, created by 0x00022E10).
struct DialogSoundEngine {
    s32 GetState_000C9C22(s32 what, s32* out);                              // 0x000C9C22
    s32 IsLoaded_000C9D01(s32 a1, s32* loaded);                             // 0x000C9D01
    s32 Release_000CABF9(s32 sound, s32 a2);                                // 0x000CABF9
    s32 Resume_000CACF9(s32 sound, s32 a2);                                 // 0x000CACF9
    s32 Pause_000CAD68(s32 sound, s32 a2, s32 pause);                       // 0x000CAD68
    s32 SetPosition_000CAF7C(s32 sound, s32 a2, f32 x, f32 y, f32 z);       // 0x000CAF7C
    s32 SetDistanceScale_000CB0B7(s32 sound, s32 a2, f32 scale);            // 0x000CB0B7
    s32 SetFlag_000CB20F(s32 sound, s32 a2, s32 a3);                        // 0x000CB20F
    s32 Stop_000CB2B9(s32 sound, s32 a2, s32 a3, s32 a4, s32 a5);           // 0x000CB2B9
    s32 Play_000CB7B3(s32 preset, s32 a2, DialogSoundCallback callback, void* context, s32 a5,
                      s32* sound);                                          // 0x000CB7B3
    s32 IsPresetLoaded_000D0D51(s32 preset, s32 a2, s32 a3);                // 0x000D0D51
};
PON_REF(0x000C9C22, &DialogSoundEngine::GetState_000C9C22);
PON_REF(0x000C9D01, &DialogSoundEngine::IsLoaded_000C9D01);
PON_REF(0x000CABF9, &DialogSoundEngine::Release_000CABF9);
PON_REF(0x000CACF9, &DialogSoundEngine::Resume_000CACF9);
PON_REF(0x000CAD68, &DialogSoundEngine::Pause_000CAD68);
PON_REF(0x000CAF7C, &DialogSoundEngine::SetPosition_000CAF7C);
PON_REF(0x000CB0B7, &DialogSoundEngine::SetDistanceScale_000CB0B7);
PON_REF(0x000CB20F, &DialogSoundEngine::SetFlag_000CB20F);
PON_REF(0x000CB2B9, &DialogSoundEngine::Stop_000CB2B9);
PON_REF(0x000CB7B3, &DialogSoundEngine::Play_000CB7B3);
PON_REF(0x000D0D51, &DialogSoundEngine::IsPresetLoaded_000D0D51);
s32 NP3_Create_00022E10();
PON_REF(0x00022E10, &NP3_Create_00022E10);
extern DialogSoundEngine* g_dialogSound_002EA6D8;
PON_REF(0x002EA6D8, &g_dialogSound_002EA6D8);
// The mix manager (0x002EA6DC, created by 0x00022E2B).
struct DialogMixMan {
    s32 GetProgram_000D2B7D(u8 program, s32* out);                          // 0x000D2B7D
    s32 StartProgram_000D2F39(u8 program, s32 a2, s32 a3);                  // 0x000D2F39
    s32 Fn_000D3097(s32 a1, s32 a2, s32 a3);                                // 0x000D3097
};
PON_REF(0x000D2B7D, &DialogMixMan::GetProgram_000D2B7D);
PON_REF(0x000D2F39, &DialogMixMan::StartProgram_000D2F39);
PON_REF(0x000D3097, &DialogMixMan::Fn_000D3097);
s32 MixMan_Ensure_00022E2B();
PON_REF(0x00022E2B, &MixMan_Ensure_00022E2B);
extern DialogMixMan* g_dialogMixMan_002EA6DC;
PON_REF(0x002EA6DC, &g_dialogMixMan_002EA6DC);
// The audio listener (0x0030ACA8, created by 0x000CB5B9) and NP3 vectors.
struct DialogAudioVector {
    DialogAudioVector();               // 0x000E3B24 (CAudioManVector, vftable 0x0028A95C)
    ~DialogAudioVector();              // 0x000E3B6B
    s32 DistanceSquared_000E3C35(DialogAudioVector* other, f32* out);   // 0x000E3C35
    void* m_vptr;
    f32 x, y, z;
};
PON_REF(0x000E3C35, &DialogAudioVector::DistanceSquared_000E3C35);
struct DialogListener {
    s32 GetPosition_000E9DAD(DialogAudioVector** out, s32 a2, s32 a3);   // 0x000E9DAD
};
PON_REF(0x000E9DAD, &DialogListener::GetPosition_000E9DAD);
s32 Listener_Ensure_000CB5B9();
PON_REF(0x000CB5B9, &Listener_Ensure_000CB5B9);
extern DialogListener* g_dialogListener_0030ACA8;
PON_REF(0x0030ACA8, &g_dialogListener_0030ACA8);
// The mix programs of the checkpoints (4 bytes each; byte 3 the program).
extern u8* g_checkpointMix_0030ACB0;
PON_REF(0x0030ACB0, &g_checkpointMix_0030ACB0);
s32 SX2Game_CheckpointNumber();                    // 0x000428FE (SX2Game.cpp)
u32 NP3_RandomRange(u32 lo, u32 hi);               // 0x000F07DB (NP3 utilities)
BOOL LoadSave_IsEnabled();                         // 0x0003B68E
// The UI manager's subtitles (LouieManager.cpp).
struct DialogLouie {
    void ShowSubtitle(s32 textId);                 // 0x00144907
    s32 FindSubtitleText(s32 key);                 // 0x0014491C
    void HideSubtitle(s32 textId);                 // 0x0014493B
};
PON_REF(0x00144907, &DialogLouie::ShowSubtitle);
PON_REF(0x0014491C, &DialogLouie::FindSubtitleText);
PON_REF(0x0014493B, &DialogLouie::HideSubtitle);
extern DialogLouie* g_dialogLouie_002EFB4C;
PON_REF(0x002EFB4C, &g_dialogLouie_002EFB4C);
// Dialog is off while set (0x002EEC95); game flags (gamepointers +0: 0x10 = no listener test).
extern u8 g_dialogMuted_002EEC95;
PON_REF(0x002EEC95, &g_dialogMuted_002EEC95);
extern u32* g_dialogGameFlags_002EEC54;
PON_REF(0x002EEC54, &g_dialogGameFlags_002EEC54);
// The disk manager (its +0x134 is 1 while the disc is busy).
s32 DiskManFront_Create_0002CD82();
PON_REF(0x0002CD82, &DiskManFront_Create_0002CD82);
extern u8* g_dialogDiskMan_002EB708;
PON_REF(0x002EB708, &g_dialogDiskMan_002EB708);
// Files.
u8 File_Exists_00157291(const char* name, u8 inWad);
PON_REF(0x00157291, &File_Exists_00157291);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);
u8* File_Load_001576CD(const char* name, u8 inWad, s32 a3);
PON_REF(0x001576CD, &File_Load_001576CD);
// The empty debug hook (0x00023ECD).
void DebugHook_00023ECD(...);
PON_REF(0x00023ECD, &DebugHook_00023ECD);
// The 67 voice files ("common\Dialog\DefaultLines\<voice>_1.bin").
extern const char* const g_dialogVoiceFiles[DIALOG_VOICE_COUNT];
PON_REF(0x002AA188, &g_dialogVoiceFiles);

PON_DATA(0x0030FDE4) CDialogMan* g_dialogMan;

// ---- SUList instances emitted here ---------------------------------------------------------------
typedef SUListNode<CDialogTracker> TrackerNode;
typedef SUListNode<DialogLine> LineNode;
template <> void SUList<CDialogTracker>::Clear();
template <> void SUList<DialogLine>::Clear();

// The tracker node destructor (the vptr store of the inline ~CDialogTracker).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00148753) void __thiscall DialogTrackerNode_Destruct(TrackerNode* node) {
    node->m_data.CDialogTracker::~CDialogTracker();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001487DF) TrackerNode* __thiscall DialogTrackerNode_Construct(TrackerNode* node) {
    new (&node->m_data) CDialogTracker;
    return node;
}

// `delete[]` of tracker nodes: MSVC's vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{1|2}
PON_FUNC(0x00148A25) void* __thiscall DialogTrackerNode_VectorDelete(TrackerNode* nodes, u32 flags) {
    if (flags & 2) {
        s32* cookie = (s32*)nodes - 1;
        SU_EhVectorDestructorIterator(nodes, sizeof(TrackerNode), *cookie, (SUVectorDtor)DialogTrackerNode_Destruct);
        if (flags & 1)
            operator delete(cookie);
        return cookie;
    }
    DialogTrackerNode_Destruct(nodes);
    if (flags & 1)
        operator delete(nodes);
    return nodes;
}

template <>
inline TrackerNode* SUList_NewNodes<TrackerNode>(int count) {
    s32* block = (s32*)operator new(count * sizeof(TrackerNode) + 4, SULIST_FILE, 111);
    if (block == NULL)
        return NULL;
    *block = count;
    TrackerNode* nodes = (TrackerNode*)(block + 1);
    SU_EhVectorConstructorIterator(nodes, sizeof(TrackerNode), count, (SUVectorCtor)DialogTrackerNode_Construct,
                                   (SUVectorDtor)DialogTrackerNode_Destruct);
    return nodes;
}
template <>
inline void SUList_DeleteNodes<TrackerNode>(TrackerNode* nodes) {
    DialogTrackerNode_VectorDelete(nodes, 3);
}

// ==== CDialogTracker ===================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00148636) CDialogTracker::CDialogTracker() {
    m_dialogId = -1;
    m_actor = NULL;
    m_line = NULL;
    m_custom = NULL;
    m_sound = -1;
    m_frames = -1;
    m_state = 2;
    m_flags = 0;
    m_subtitle = -1;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr
PON_FUNC(0x00148663) CDialogTracker& CDialogTracker::operator=(const CDialogTracker& other) {
    if (this != &other) {
        m_flags = other.m_flags;
        m_dialogId = other.m_dialogId;
        m_actor = other.m_actor;
        m_line = other.m_line;
        m_custom = other.m_custom;
        m_sound = other.m_sound;
        m_frames = other.m_frames;
        m_state = other.m_state;
        m_subtitle = other.m_subtitle;
    }
    return *this;
}

// ==== CDialogMan (1) ===================================================================================

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1}
PON_FUNC(0x001486A6) BOOL CDialogMan::registerCallback(DialogCallback callback) {
    BOOL ok = m_isSetup != 0;
    if (ok)
        m_callback = callback;
    else
        RimTrace("CDialogMan::registerCallback() - FAILED - CDialogMan is not setup\n");
    return ok;
}

// -1 resets every dialog id (recursively). The loop's failure message cannot
// run: the recursive call (ids 0..0x88) only fails when not set up, which this
// call checked first.
// PON_TEST: dead=0x001486F6-0x001486FC
// PON_TEST: conv=thiscall args={-1|0|5|0x88|0x89|-2} ret=int poke=0x4F000104:{0|1|1} poke=0x4F000138:0x40500000
PON_FUNC(0x001486CB) BOOL CDialogMan::resetDefaultRepeatTimeoutGlobal(s32 dialogId) {
    if (!m_isSetup)
        return FALSE;
    if (dialogId == -1) {
        for (s32 i = 0; i < DIALOG_ID_COUNT; i++) {
            if (!resetDefaultRepeatTimeoutGlobal(i)) {
                RimTrace("CDialogMan::resetDefaultRepeatTimeoutGlobal():  Failed to reset global default repeat "
                         "timeout for DialogID %i!\n",
                         i);
                return FALSE;
            }
        }
    } else {
        if (dialogId < 0 || dialogId > 0x88) {
            RimTrace("CDialogMan::resetDefaultRepeatTimeoutGlobal():  Invalid DialogID %i!\n", dialogId);
            return FALSE;
        }
        m_timers[dialogId] = m_repeatTimeouts[dialogId];
    }
    return TRUE;
}

// ==== SUList instances ===================================================================================

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100018:0
template <> PON_FUNC(0x0014872C) SUList<DialogLine>::~SUList() {
    DestroyBody();
}

// Grows by 10 nodes: AddBlock and AllocNodes run shallow with new returning
// fresh memory, so a grown block has free nodes.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000114:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000} poke=0x4F00011C:{0|1}
// PON_TEST: poke=0x4E100014:{0|0x4E000040} poke=0x4E100018:0 poke=0x4E10001C:{0|1} poke=0x4F000100:{0|0x4E500000}
// PON_TEST: poke=0x4E100000:{0|0x4E600000} shallow=0x00149270,0x00148A70 stub=0x00046D5B:{0x4E800000}
template <> PON_FUNC(0x0014875A) SUList<CDialogTracker>::Node* SUList<CDialogTracker>::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|8} poke=0x4F000118:{0|0x4E100000} poke=0x4E100004:3 poke=0x4E100018:0
template <> PON_FUNC(0x0014879D) s32 SUList<CDialogTracker>::GetTotalCapacity() {
    return GetTotalCapacityBody();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000110:{0|8} poke=0x4F000118:{0|0x4E100000} poke=0x4E100010:3 poke=0x4E100018:0
template <> PON_FUNC(0x001487B3) s32 SUList<CDialogTracker>::GetTotalCount() {
    return GetTotalCountBody();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000110:{0|8} poke=0x4F000118:{0|0x4E100000} poke=0x4E100010:3 poke=0x4E100018:0
template <> PON_FUNC(0x001487C9) s32 SUList<DialogLine>::GetTotalCount() {
    return GetTotalCountBody();
}

// List at `this`: nodes 0x4E000000 / 0x4E100000 (prev +0x28, next +0x2C).
// PON_TEST: conv=thiscall args={0x4E000000|0x4E100000} ret=void poke=0x4F000108:{0x4E000000|0x4E100000}
// PON_TEST: poke=0x4F00010C:{0x4E100000|0x4E000000} poke=0x4F000114:{0|0x4E200000} poke=0x4F000110:2
// PON_TEST: poke=0x4E000028:{0|0x4E100000} poke=0x4E00002C:{0x4E100000|0} poke=0x4E100028:{0x4E000000|0}
// PON_TEST: poke=0x4E10002C:{0|0x4E000000}
template <> PON_FUNC(0x001487EB) void SUList<CDialogTracker>::RemoveNode(Node* node) {
    RemoveNodeBody(node);
}

// PON_TEST: conv=thiscall args=ptr,{0|1|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x0014884B) void SUList<DialogLine>::AllocNodes(Node** out, s32 count) {
    AllocNodesBody(out, count);
}

// Resets the timers of a voice's lines for a dialog id (-1: all voices; dialog
// -1: every line). A timer is set to its own sign (0 or -1).
// The voice lists are put in zero BSS (0x00490000) with voice 3 holding nodes.
// The failure message of the -1 loop cannot run: the recursive call (voices
// 0..0x42) only fails when not set up, which this call checked first.
// PON_TEST: dead=0x001488F3-0x00148901
// PON_TEST: conv=thiscall args={-1|0|5},{-1|3|0x10} ret=int poke=0x4F000104:{0|1|1} poke=0x4F000128:0x00490000
// PON_TEST: poke=0x00490068:{0|0x4E000000|0x4E000000} poke=0x4E000000:{0x00000300|0x00000003|0x00001003} poke=0x4E000004:{0x8005|0x0004}
// PON_TEST: poke=0x4E000018:{0|0x4E100000} poke=0x4E100000:0x00000500 poke=0x4E100004:0x8000 poke=0x4E100018:0
PON_FUNC(0x001488C6) BOOL CDialogMan::resetDefaultRepeatTimeout(s32 dialogId, s32 voice) {
    if (!m_isSetup)
        return FALSE;
    if (voice == -1) {
        for (s32 i = 0; i < DIALOG_VOICE_COUNT; i++) {
            if (!resetDefaultRepeatTimeout(dialogId, i)) {
                RimTrace("CDialogMan::resetDefaultRepeatTimeout():  Failed to reset default repeat timeout for "
                         "DialogID %i, VoiceID %i!\n",
                         dialogId, i);
                return FALSE;
            }
        }
    } else {
        for (LineNode* node = m_lines[voice].m_head; node != NULL; node = node->m_next) {
            if (node->m_data.m_dialogId == dialogId || dialogId == -1) {
                node->m_data.m_timer = (u16)((s16)node->m_data.m_timer >> 15);
                if (dialogId != -1)
                    break;
            }
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=bool stub=0x001487B3:{3|4} stub=0x0014879D:{4} poke=0x4F000124:{0|1}
template <> PON_FUNC(0x00148943) bool SUList<CDialogTracker>::IsFull() {
    return IsFullBody();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000}
template <> PON_FUNC(0x0014896D) void SUList<DialogLine>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=ptr stub=0x0014875A:{0x4E000000} poke=0x4F000100:{0|0x4E100000}
// PON_TEST: poke=0x4F000104:0x4E200000 poke=0x4E200008:{0|0x4E100000} poke=0x4E20000C:{0|0x4E300000}
// PON_TEST: poke=0x4E100028:{0|0x4E400000}
template <> PON_FUNC(0x001489B5) SUList<CDialogTracker>::Node* SUList<CDialogTracker>::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00148A70) void SUList<CDialogTracker>::AllocNodes(Node** out, s32 count) {
    AllocNodesBody(out, count);
}

// PON_TEST: conv=thiscall args={0|3|0x42} ret=int poke=0x4F000128:0x40300000
PON_FUNC(0x00148B11) BOOL CDialogMan::IsVoiceLoaded(s32 voice) {
    return m_lines[voice].GetTotalCount() != 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100018:0
template <> PON_FUNC(0x00148B2B) SUList<CDialogTracker>::~SUList() {
    DestroyBody();
}

// ~SUList<DialogLine> (0x0014872C) as the vector destructor callback.
void __thiscall DialogLineList_Destruct(void* list);
PON_REF(0x0014872C, &DialogLineList_Destruct);

// The constructor of the voice lists (vector constructor callback).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00148B52) SUList<DialogLine>* __thiscall DialogLineList_Construct(SUList<DialogLine>* list) {
    new (list) SUList<DialogLine>;
    return list;
}

// PON_TEST: conv=thiscall args={0|4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0} poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0
template <> PON_FUNC(0x00148B65) void SUList<DialogLine>::AddBlock(s32 count) {
    AddBlockBody(count);
}

// ==== CDialogMan (2) ===================================================================================

// Per frame: finished shouts wait one frame count (+0x20) and are then removed
// (the last custom shout restarts mix program 5); playing ones follow their
// actor. Line timers never advance (the limit is the timer's own sign: an
// original slip); dialog timers count up to their repeat timeout.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} poke=0x4F000110:{0|0x4E000000|0x4E000000}
// PON_TEST: poke=0x4E00002C:{0|0x4E100000} poke=0x4E10002C:0 poke=0x4E00001C:{-1|5} poke=0x4E000020:{-1|3}
// PON_TEST: poke=0x4E000014:{0|0x40400000} poke=0x4F000134:{1|2} poke=0x4E00000C:{0|0x40500000}
// PON_TEST: poke=0x4E10001C:{-1|7} poke=0x4E100020:{-1|0} poke=0x4E10000C:{0|0x40500000} poke=0x4E100014:0
// The timer increment cannot run: its limit is 0 or 0xFFFF (the timer's sign),
// and 0xFFFF is excluded.
// PON_TEST: dead=0x00148D12-0x00148D13
// PON_TEST: poke=0x4F000128:0x00490000 poke=0x00490008:{0|0x4E200000} poke=0x4E200004:{0x8005|0x0004|0xFFFF}
// PON_TEST: poke=0x4E200018:0 poke=0x4F000138:0x40600000 poke=0x40600000:{0|5|-1} poke=0x4F00013C:{0|2|7}
PON_FUNC(0x00148C1F) BOOL CDialogMan::Update() {
    NP3_Create_00022E10();
    DialogSoundEngine* engine = g_dialogSound_002EA6D8;
    if (!m_isSetup)
        return FALSE;
    TrackerNode* node = m_trackers.m_head;
    while (node != NULL) {
        s32 sound = node->m_data.m_sound;
        if (sound == -1) {
            if (node->m_data.m_frames == sound) {
                if (node->m_data.m_custom != NULL) {
                    if (m_customShouts == 1) {
                        MixMan_Ensure_00022E2B();
                        g_dialogMixMan_002EA6DC->Fn_000D3097(5, -1, 0);
                    }
                    m_customShouts--;
                }
                TrackerNode* next = node->m_next;
                m_trackers.RemoveNode(node);
                node = next;
                continue;
            }
            node->m_data.m_frames++;
        } else {
            u8* actor = (u8*)node->m_data.m_actor;
            if (actor != NULL) {
                f32* position = (f32*)(actor + 0xCC);
                engine->SetPosition_000CAF7C(sound, 1, position[0], position[1] + 150.0f, position[2]);
                engine->SetDistanceScale_000CB0B7(node->m_data.m_sound, 1, *(f32*)(actor + 0x4E4));
            }
        }
        node = node->m_next;
    }
    for (s32 voice = 0; voice < DIALOG_VOICE_COUNT; voice++) {
        for (LineNode* line = m_lines[voice].m_head; line != NULL; line = line->m_next) {
            u16 timer = line->m_data.m_timer;
            u16 limit = (u16)((u32)(s32)(s16)timer >> 16);
            if (timer < limit && limit != 0xFFFF)
                line->m_data.m_timer = timer + 1;
        }
    }
    for (s32 i = 0; i < DIALOG_ID_COUNT; i++) {
        u32 timeout = m_repeatTimeouts[i];
        if (m_timers[i] < timeout && timeout != 0xFFFFFFFF)
            m_timers[i]++;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|0|2|5} ret=bool poke=0x4F000104:{0|1|1} poke=0x002EEC95:{0|0|1}
// PON_TEST: poke=0x4F000130:{3|8} poke=0x4F00012C:0x40300000
PON_FUNC(0x00148D5F) bool CDialogMan::IsCustomLoaded(s32 dialogId) {
    NP3_Create_00022E10();
    DialogSoundEngine* engine = g_dialogSound_002EA6D8;
    if (!m_isSetup || g_dialogMuted_002EEC95 != 0 || dialogId < 0 || dialogId >= (s32)m_customLineCount)
        return false;
    return engine->IsPresetLoaded_000D0D51(m_customLines[dialogId].m_preset, 0, 1) != 0;
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4000011C:{-1|4}
PON_FUNC(0x00148DA7) BOOL CDialogMan::PauseShout(TrackerNode* tracker) {
    s32 sound = tracker->m_data.m_sound;
    if (sound != -1) {
        NP3_Create_00022E10();
        g_dialogSound_002EA6D8->Pause_000CAD68(sound, 1, 0);
    }
    tracker->m_data.m_frames = -1;
    return TRUE;
}

// Stops a shout: its subtitle goes, the game callback hears states 2 and 3.
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x40000114:{0|0x40500000} stub=0x0003B68E:{0|1}
// PON_TEST: stub=0x0014491C:{-1|9} poke=0x4000011C:{-1|4} poke=0x4F000360:{0|0x7C100000}
PON_FUNC(0x00148DD6) BOOL CDialogMan::StopShout(TrackerNode* tracker) {
    if (tracker->m_data.m_custom != NULL) {
        s32 text;
        if (LoadSave_IsEnabled())
            text = g_dialogLouie_002EFB4C->FindSubtitleText(tracker->m_data.m_dialogId);
        else
            text = -1;
        if (text != -1)
            g_dialogLouie_002EFB4C->HideSubtitle(text);
    }
    if (tracker->m_data.m_sound != -1) {
        if (m_callback != NULL) {
            m_callback(2, tracker, 0xFFFF);
            tracker->m_data.m_state = 3;
            m_callback(3, tracker, 0xFFFF);
        }
        s32 sound = tracker->m_data.m_sound;
        NP3_Create_00022E10();
        g_dialogSound_002EA6D8->Stop_000CB2B9(sound, 1, 0, 0, 0);
        sound = tracker->m_data.m_sound;
        NP3_Create_00022E10();
        g_dialogSound_002EA6D8->Release_000CABF9(sound, 1);
        tracker->m_data.m_sound = -1;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4000011C:{-1|4} poke=0x40000120:{-1|0} out=0x000C9C22:1:{0|1}
PON_FUNC(0x00148E7E) BOOL CDialogMan::UpdateShout(TrackerNode* tracker) {
    s32 state = 0;
    NP3_Create_00022E10();
    DialogSoundEngine* engine = g_dialogSound_002EA6D8;
    if (tracker->m_data.m_sound != -1) {
        engine->GetState_000C9C22(4, &state);
        if (state == 0 && tracker->m_data.m_frames == -1)
            engine->Pause_000CAD68(tracker->m_data.m_sound, 1, 1);
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000}
template <> PON_FUNC(0x00148ECC) void SUList<CDialogTracker>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int poke=0x4F000108:{0|0x4E000000} poke=0x4E00002C:{0|0x4E100000}
// PON_TEST: poke=0x4E10002C:0
template <> PON_FUNC(0x00148F14) BOOL SUList<CDialogTracker>::RemoveAt(u32 index) {
    return RemoveAtBody(index);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000114:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000} poke=0x4F00011C:{0|1}
// PON_TEST: poke=0x4E100014:{0|0x4E000040} poke=0x4E100018:0 poke=0x4E10001C:{0|1} poke=0x4F000100:{0|0x4E500000}
// PON_TEST: poke=0x4E100000:{0|0x4E600000} shallow=0x00148B65,0x0014884B stub=0x00046D5B:{0x4E800000}
template <> PON_FUNC(0x00148F35) SUList<DialogLine>::Node* SUList<DialogLine>::GetFreeNode() {
    return GetFreeNodeBody();
}

// "fixture" trackers: list head 0x4E000000 -> 0x4E100000, lines at 0x40400000.
// PON_FIXTURE trk: poke=0x4F000104:{0|1|1|1} poke=0x4F000110:{0x4E000000|0x4E000000|0} poke=0x4E00002C:0x4E100000
// PON_FIXTURE trk: poke=0x4E10002C:0 poke=0x4E00000C:{0|0x40500000} poke=0x4E10000C:{0x40500000|0x40600000}
// PON_FIXTURE trk: poke=0x4E000010:{0|0x40400000} poke=0x4E100010:{0x40400010|0} poke=0x40400000:{0x0303|0x0503}
// PON_FIXTURE trk: poke=0x40400010:{0x0703|0x0306} poke=0x4E000014:{0|0x40300008} poke=0x4E100014:{0x40300010|0}
// PON_FIXTURE trk: poke=0x4F00012C:0x40300000 poke=0x4F000130:{3|8} poke=0x4E000020:{-1|400|5} poke=0x4E100020:{299|300|-1}
// PON_FIXTURE trk: poke=0x4030000C:{2|7} poke=0x40300014:{1|9}

// Stops the default shouts of an actor (NULL: any) for a voice / dialog id (-1: any).
// PON_TEST: conv=thiscall args={0|0x40500000|0x40600000},{-1|3|7},{-1|3|5} ret=int use=trk stub=0x00148DD6:{1}
PON_FUNC(0x00148F78) BOOL CDialogMan::stifleDefault(void* actor, s32 voice, s32 dialogId) {
    if (!m_isSetup)
        return FALSE;
    for (TrackerNode* node = m_trackers.m_head; node != NULL; node = node->m_next) {
        DialogLine* line = node->m_data.m_line;
        if (line != NULL && (actor == NULL || node->m_data.m_actor == actor) &&
            (voice == -1 || line->m_voice == voice) && (dialogId == -1 || line->m_dialogId == dialogId)) {
            StopShout(node);
            node->m_data.m_line = NULL;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0x40500000|0x40600000},{-1|1|2|9} ret=int use=trk stub=0x00148DD6:{1}
PON_FUNC(0x00148FDE) BOOL CDialogMan::stifleCustom(void* actor, s32 dialogId) {
    BOOL match = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (dialogId != -1 && (dialogId < 0 || dialogId >= (s32)m_customLineCount)) {
        RimTrace("CDialogMan::stifleCustom():  Invalid DialogID %i!\n", dialogId);
        return FALSE;
    }
    for (TrackerNode* node = m_trackers.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_custom != NULL && node->m_data.m_actor != NULL &&
            (actor == NULL || node->m_data.m_actor == actor)) {
            if (dialogId != -1) {
                if (node->m_data.m_custom == &m_customLines[dialogId])
                    match = TRUE;
                if (!match)
                    continue;
            }
            StopShout(node);
            match = FALSE;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|1|2|9} ret=int use=trk stub=0x00148DD6:{1}
PON_FUNC(0x00149062) BOOL CDialogMan::stifleCustomActorless(s32 dialogId) {
    BOOL match = FALSE;
    if (!m_isSetup)
        return FALSE;
    if (dialogId != -1 && (dialogId < 0 || dialogId >= (s32)m_customLineCount)) {
        RimTrace("CDialogMan::stifleCustomActorless():  Invalid DialogID %i!\n", dialogId);
        return FALSE;
    }
    for (TrackerNode* node = m_trackers.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_custom != NULL && node->m_data.m_actor == NULL) {
            if (dialogId != -1) {
                if (node->m_data.m_custom == &m_customLines[dialogId])
                    match = TRUE;
                if (!match)
                    continue;
            }
            StopShout(node);
            match = FALSE;
        }
    }
    return TRUE;
}

// Shouting = playing or finished for fewer than 300 frames.
// PON_TEST: conv=thiscall args={0|0x40500000|0x40600000},{-1|1|2|9},ptr ret=int use=trk stub=0x00148E7E:{1} seeds=192
PON_FUNC(0x001490D8) BOOL CDialogMan::getIsShoutingCustom(void* actor, s32 dialogId, BOOL* shouting) {
    BOOL match = FALSE;
    if (!m_isSetup)
        return FALSE;
    *shouting = FALSE;
    if (dialogId != -1 && (dialogId < 0 || dialogId >= (s32)m_customLineCount)) {
        RimTrace("CDialogMan::getIsShoutingCustom():  Invalid DialogID %i!\n", dialogId);
        return FALSE;
    }
    for (TrackerNode* node = m_trackers.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_custom != NULL && node->m_data.m_actor != NULL &&
            (actor == NULL || node->m_data.m_actor == actor)) {
            if (dialogId != -1) {
                if (node->m_data.m_custom == &m_customLines[dialogId])
                    match = TRUE;
                if (!match)
                    continue;
            }
            UpdateShout(node);
            if ((u32)node->m_data.m_frames == 0xFFFFFFFF || (u32)node->m_data.m_frames < 300)
                *shouting = TRUE;
            else
                *shouting = FALSE;
            break;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args={-1|1|2|9},ptr ret=int use=trk stub=0x00148E7E:{1} seeds=192
PON_FUNC(0x00149182) BOOL CDialogMan::getIsShoutingCustomActorless(s32 dialogId, BOOL* shouting) {
    BOOL match = FALSE;
    if (!m_isSetup)
        return FALSE;
    *shouting = FALSE;
    for (TrackerNode* node = m_trackers.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.m_custom != NULL && node->m_data.m_actor == NULL) {
            if (dialogId != -1) {
                if (node->m_data.m_custom == &m_customLines[dialogId])
                    match = TRUE;
                if (!match)
                    continue;
            }
            UpdateShout(node);
            if ((u32)node->m_data.m_frames == 0xFFFFFFFF || (u32)node->m_data.m_frames < 300)
                *shouting = TRUE;
            else
                *shouting = FALSE;
            break;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr stub=0x00148F35:{0x4E000000} poke=0x4F000100:{0|0x4E100000}
// PON_TEST: poke=0x4F000104:0x4E200000 poke=0x4E200008:{0|0x4E100000} poke=0x4E20000C:{0|0x4E300000}
// PON_TEST: poke=0x4E100014:{0|0x4E400000}
template <> PON_FUNC(0x00149200) SUList<DialogLine>::Node* SUList<DialogLine>::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall args={0|4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0} poke=0x4F00011C:{0|1} poke=0x4E100000:{0|0x4E300000} poke=0x4E100018:0
template <> PON_FUNC(0x00149270) void SUList<CDialogTracker>::AddBlock(s32 count) {
    AddBlockBody(count);
}

// ==== CDialogMan (3): loading ===========================================================================

// Adds a voice file's lines (at the head of the voice's list); weights of all
// zero become 34/33/33, weights not summing to 100 are rescaled.
// Records: voice 3 / dialog 5, weights (0,0,0), (10,20,30) or (34,33,33); a
// second record or the terminator.
// PON_TEST: conv=thiscall args={3|4},ptr,{0|0x14|0x28|0x30} ret=int poke=0x4F000104:{0|1|1}
// PON_TEST: poke=0x4F000128:0x40300000 poke=0x40300068:{0|0x4E500000} stub=0x00149200:{0x4E000000|0x4E100000}
// PON_TEST: poke=0x40100100:{0x00000503|0x000005FF} poke=0x40100104:0x00640000 poke=0x40100108:0x00000007
// PON_TEST: poke=0x4010010C:{0|0x000A0000|0x00220000} poke=0x40100110:{0|0x00140000|0x00210000}
// PON_TEST: poke=0x40100114:{0|0x0000001E|0x00000021} poke=0x40100118:{0x0000FFFF|0x000000FF}
// PON_TEST: poke=0x4010011C:0x00320000 poke=0x40100120:0 poke=0x40100124:0x00320000 poke=0x40100128:0x00000032
PON_FUNC(0x0014932A) BOOL CDialogMan::loadLines(s32 voice, u8* buffer, u32 size) {
    SUList<DialogLine>::Iterator it(&m_lines[voice]);
    if (!m_isSetup)
        return FALSE;
    for (u32 offset = 0; offset < size; offset += sizeof(DialogLine)) {
        if (buffer[offset] == 0xFF)
            break;
        DialogLine* line = (DialogLine*)(buffer + offset);
        if (line->m_weight1 == 0 && line->m_weight2 == 0 && line->m_weight3 == 0) {
            RimTrace("CDialogMan::loadLines():  Line for voiceID %i, dialogID %i, has weights of all zero!  "
                     "Correcting...",
                     (s32)line->m_voice, (s32)line->m_dialogId);
            line->m_weight1 = 0x22;
            line->m_weight2 = 0x21;
            line->m_weight3 = 0x21;
        }
        s32 w3 = line->m_weight3;
        s32 w1 = line->m_weight1;
        s32 w2 = line->m_weight2;
        u32 sum = w1 + w3 + w2;
        if (sum != 100) {
            RimTrace("CDialogMan::loadLines():  Line for voiceID %i, dialogID %i, has weights (%i, %i, %i) with "
                     "sum != 100!\n",
                     (s32)line->m_voice, (s32)line->m_dialogId, w1, w2, w3);
            volatile u32 unused = (u32)(s32)line->m_weight1 / sum;
            (void)unused;
            u32 n2 = (u32)(s32)line->m_weight2 / sum;
            u32 n3 = (u32)(s32)line->m_weight3 / sum;
            line->m_weight2 = (s16)n2;
            line->m_weight3 = (s16)n3;
            line->m_weight1 = (s16)(100 - n2 - n3);
        }
        if (line->m_timer == 0xFFFF)
            line->m_timer = 0xFFFF;
        it.m_node = m_lines[voice].m_head;
        LineNode* node = it.Insert();
        node->m_data = *line;
    }
    return TRUE;
}

// Removes a voice's lines (stopping its shouts); -1: every voice.
// PON_TEST: conv=thiscall args={-1|0|0x42} ret=int poke=0x4F000104:{0|1|1} poke=0x4F000128:0x40300000
PON_FUNC(0x00149456) BOOL CDialogMan::unloadLines(s32 voice) {
    if (!m_isSetup)
        return FALSE;
    if (voice == -1) {
        for (u32 i = 0; i < DIALOG_VOICE_COUNT; i++)
            unloadLines(i);
    } else {
        stifleDefault(NULL, voice, -1);
        m_lines[voice].Clear();
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr stub=0x00046D5B:{0x4E000000|0}
PON_FUNC(0x001494A0) CDialogMan::CDialogMan() {
    s32* block = (s32*)operator new(DIALOG_VOICE_COUNT * sizeof(SUList<DialogLine>) + 4, DIALOGMAN_FILE, 0xB57);
    SUList<DialogLine>* lines;
    if (block == NULL) {
        lines = NULL;
    } else {
        *block = DIALOG_VOICE_COUNT;
        lines = (SUList<DialogLine>*)(block + 1);
        SU_EhVectorConstructorIterator(lines, sizeof(SUList<DialogLine>), DIALOG_VOICE_COUNT,
                                       (SUVectorCtor)DialogLineList_Construct, DialogLineList_Destruct);
    }
    m_lines = lines;
    m_isSetup = FALSE;
    m_customLines = NULL;
    m_customLineCount = 0;
    m_customShouts = 0;
    m_repeatTimeouts = NULL;
    for (s32 i = 0; i < DIALOG_ID_COUNT; i++)
        m_timers[i] = 0;
    m_callback = NULL;
}

// PON_TEST: ret=int poke=0x0030FDE4:{0|0x4E000000} stub=0x00046D5B:{0x4E100000|0} stub=0x001494A0:this
PON_FUNC(0x00149542) BOOL CDialogMan::Create() {
    if (g_dialogMan == NULL) {
        g_dialogMan = new (DIALOGMAN_FILE, 0x1C3) CDialogMan;
        DebugHook_00023ECD(g_dialogMan, "DialogMan");
        if (g_dialogMan == NULL)
            return FALSE;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00012C:{0|0x40300000} poke=0x4F000138:{0|0x40400000}
// PON_TEST: poke=0x002EFB0C:0x7C100000
PON_FUNC(0x001495B5) BOOL CDialogMan::shutdown() {
    stifleDefault(NULL, -1, -1);
    stifleCustom(NULL, -1);
    stifleCustomActorless(-1);
    unloadLines(-1);
    m_trackers.Clear();
    if (m_customLines != NULL) {
        g_pfnFree(m_customLines);
        m_customLines = NULL;
        m_customLineCount = 0;
    }
    if (m_repeatTimeouts != NULL) {
        g_pfnFree(m_repeatTimeouts);
        m_repeatTimeouts = NULL;
    }
    m_callback = NULL;
    m_customShouts = 0;
    m_isSetup = FALSE;
    return TRUE;
}

// Loads a voice's lines (unless loaded); -1 unloads all and loads all.
// PON_TEST: conv=thiscall args={-1|0|5} ret=int poke=0x4F000104:{0|1|1} stub=0x00148B11:{0|1|0}
// PON_TEST: stub=0x00157291:{1|0|1|1} stub=0x001572E0:{0|0x28} stub=0x001576CD:{0x40600000|0}
// PON_TEST: stub=0x0014932A:{1|0} poke=0x002EFB0C:0x7C100000
PON_FUNC(0x00149622) BOOL CDialogMan::loadLines(s32 voice) {
    if (!m_isSetup)
        return FALSE;
    const char* message;
    const char* file;
    if (voice == -1) {
        unloadLines(-1);
        u32 i = 0;
        for (;;) {
            if (!loadLines((s32)i)) {
                file = (const char*)i;
                message = "CDialogMan::loadLines():  Failed to load lines for Voice %i!\n";
                break;
            }
            if (++i > 0x42)
                return TRUE;
        }
    } else {
        if (IsVoiceLoaded(voice) == TRUE)
            return TRUE;
        file = g_dialogVoiceFiles[voice];
        if (File_Exists_00157291(file, 1) != 1)
            return TRUE;
        s32 size = File_GetSize_001572E0(file, true);
        if (size < 1) {
            message = "CDialogMan::loadLines():  File %s is empty!\n";
        } else {
            u8* data = File_Load_001576CD(file, 1, 0);
            if (data != NULL) {
                BOOL ok = loadLines(voice, data, size);
                if (!ok)
                    RimTrace("CDialogMan::loadLines():  Failed to load lines from buffer!\n");
                g_pfnFree(data);
                if (!ok)
                    return FALSE;
                return TRUE;
            }
            message = "CDialogMan::loadLines():  Failed to load lines from %s!\n";
        }
    }
    RimTrace(message, file);
    return FALSE;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014970E) CDialogMan::~CDialogMan() {
    shutdown();
}

// PON_TEST: ret=ptr poke=0x0030FDE4:{0|0x4E000000}
PON_FUNC(0x00149747) CDialogMan* CDialogMan::GetInstance() {
    Create();
    return g_dialogMan;
}

// Loads the custom lines and the repeat timeouts (137 of them), allocates 64
// trackers, optionally every voice's default lines, and resets the timers.
// PON_TEST: conv=thiscall args={0|1} ret=int poke=0x4F000104:{0|0|1} stub=0x00157291:{1|1|0|1}
// PON_TEST: stub=0x001572E0:{0x224|0x40|0x224} stub=0x001576CD:{0x40600000|0x40700000|0} stub=0x00149622:{1|0}
// PON_TEST: seeds=192 stub=0x001486CB:{1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|1|0}
PON_FUNC(0x00149752) BOOL CDialogMan::setup(BOOL loadDefaultLines) {
    if (m_isSetup == TRUE)
        return TRUE;
    const char* message;
    if (!File_Exists_00157291("common\\dialog\\CustomLines\\CustomLinesV2.bin", 1)) {
        RimTrace("CDialogMan::setup():  Failed to open %s!\n", "common\\dialog\\CustomLines\\CustomLinesV2.bin");
        goto fail;
    }
    {
        u32 size = File_GetSize_001572E0("common\\dialog\\CustomLines\\CustomLinesV2.bin", true);
        m_customLines = (DialogCustomLine*)File_Load_001576CD("common\\dialog\\CustomLines\\CustomLinesV2.bin", 1, 0);
        if (m_customLines == NULL) {
            message = "CDialogMan::setup():  Failed to load custom lines!\n";
            goto trace;
        }
        m_customLineCount = size >> 3;
        if (!File_Exists_00157291("common\\dialog\\DefaultLines\\RepeatTimeouts.bin", 1)) {
            RimTrace("CDialogMan::setup():  Failed to open %s!\n", "common\\dialog\\DefaultLines\\RepeatTimeouts.bin");
            goto fail;
        }
        size = File_GetSize_001572E0("common\\dialog\\DefaultLines\\RepeatTimeouts.bin", true);
        if (size >> 2 != DIALOG_ID_COUNT) {
            RimTrace("CDialogMan::setup():  %i dialogIDs, but %i repeat timeouts in file %s!\n", DIALOG_ID_COUNT,
                     size >> 2, "common\\dialog\\DefaultLines\\RepeatTimeouts.bin");
            goto fail;
        }
        m_repeatTimeouts = (u32*)File_Load_001576CD("common\\dialog\\DefaultLines\\RepeatTimeouts.bin", 1, 0);
        if (m_repeatTimeouts == NULL) {
            message = "CDialogMan::setup():  Failed to load repeat timeouts for default dialog!\n";
            goto trace;
        }
        m_trackers.AllocNodes(&m_trackers.m_pool, 0x40);
        m_trackers.m_free = m_trackers.m_pool;
        m_trackers.m_canGrow = 0;
        m_callback = NULL;
        m_customShouts = 0;
        m_isSetup = TRUE;
        if (loadDefaultLines == TRUE && !loadLines(-1))
            RimTrace("CDialogMan::setup():  Failed to load all default lines!\n");
        if (m_isSetup) {
            for (s32 i = 0; i < DIALOG_ID_COUNT; i++) {
                if (!resetDefaultRepeatTimeoutGlobal(i)) {
                    RimTrace("CDialogMan::resetDefaultRepeatTimeoutGlobal():  Failed to reset global default repeat "
                             "timeout for DialogID %i!\n",
                             i);
                    return TRUE;
                }
            }
        }
        return TRUE;
    }
trace:
    RimTrace(message);
fail:
    shutdown();
    return FALSE;
}

// ==== CDialogMan (4): shouting ===========================================================================

// The engine's callback for a shout. Event 0 (start): a custom shout shows its
// subtitle and, when the checkpoint's mix program is not running, starts it;
// an actor's shout only starts when the listener is within 10 units (squared
// distance in hundredths <= 100), unless the game flag 0x10 is set. Events 2,
// 7, 9: the game callback hears states 1, 2, 3; 2 and 9 show / hide the subtitle.
// PON_TEST: args={0|0|2|7|9|1},int,int,ptr,int ret=void seeds=512 stub=0x00149747:{0x4F000100}
// PON_TEST: poke=0x4F000360:{0|0x7C100000|0x7C100000} poke=0x40300104:{0|1|0x101} poke=0x40300114:{0|0x40400000}
// PON_TEST: stub=0x0003B68E:{0|1} stub=0x0014491C:{-1|8} poke=0x40300118:{-1|6} poke=0x4030010C:{0|0x40500000}
// PON_TEST: poke=0x002EEC54:0x4D100000 poke=0x4D100000:{0|0x10} poke=0x40300110:{0|0x40400010}
// PON_TEST: stub=0x000E9DAD:{1|0} out=0x000E3C35:1:{0x42C80000|0x42C80001|0} out=0x000D2B7D:1:{0|1}
// PON_TEST: stub=0x000D2B7D:{1|0} stub=0x000428FE:{0|2} poke=0x0030ACB0:0x4D200000 execute=0x000E3B24,0x000E3B6B
PON_FUNC(0x001498C0) void CDialogMan::SoundCallback(s32 event, s32 a2, s32 sound, TrackerNode* tracker, s32 a5) {
    CDialogMan* man = GetInstance();
    if (event == 0) {
        DialogAudioVector actorPosition;
        DialogAudioVector* listener = NULL;
        BOOL start = FALSE;
        f32 distance = 0.0f;
        if (tracker->m_data.m_custom != NULL) {
            if (LoadSave_IsEnabled())
                tracker->m_data.m_subtitle = g_dialogLouie_002EFB4C->FindSubtitleText(tracker->m_data.m_dialogId);
            if (tracker->m_data.m_subtitle != -1) {
                MixMan_Ensure_00022E2B();
                DialogMixMan* mix = g_dialogMixMan_002EA6DC;
                s32 running = 0;
                s32 checkpoint = SX2Game_CheckpointNumber();
                if (mix->GetProgram_000D2B7D(g_checkpointMix_0030ACB0[checkpoint * 4 + 3], &running) == 1 &&
                    running == 0)
                    mix->StartProgram_000D2F39(g_checkpointMix_0030ACB0[checkpoint * 4 + 3], -1, 0);
            }
        }
        u8* actor = (u8*)tracker->m_data.m_actor;
        if (actor != NULL) {
            start = TRUE;
            if (!(*g_dialogGameFlags_002EEC54 & 0x10) && tracker->m_data.m_line != NULL) {
                f32 x = *(f32*)(actor + 0xCC) * 0.01f;
                f32 y = *(f32*)(actor + 0xD0) * 0.01f;
                f32 z = *(f32*)(actor + 0xD4) * 0.01f;
                actorPosition.z = z;
                actorPosition.y = y;
                actorPosition.x = x;
                Listener_Ensure_000CB5B9();
                if (g_dialogListener_0030ACA8->GetPosition_000E9DAD(&listener, 0, 0) == 1) {
                    listener->DistanceSquared_000E3C35(&actorPosition, &distance);
                    if (distance > 100.0f)
                        start = FALSE;
                }
            }
        }
        if (man->m_callback != NULL && start == TRUE) {
            NP3_Create_00022E10();
            g_dialogSound_002EA6D8->Resume_000CACF9(sound, 1);
            tracker->m_data.m_frames = 0;
            tracker->m_data.m_state = 0;
            man->m_callback(0, tracker, a5);
            tracker->m_data.m_flags |= 1;
        }
    } else if (event == 2) {
        if (man->m_callback != NULL && (u8)(tracker->m_data.m_flags & 1) == 1) {
            tracker->m_data.m_state = 1;
            man->m_callback(1, tracker, a5);
        }
        if (tracker->m_data.m_custom != NULL && LoadSave_IsEnabled()) {
            s32 subtitle = tracker->m_data.m_subtitle;
            if (subtitle != -1)
                g_dialogLouie_002EFB4C->ShowSubtitle(subtitle);
        }
    } else if (event == 7) {
        if (man->m_callback != NULL && (u8)(tracker->m_data.m_flags & 1) == 1) {
            tracker->m_data.m_state = 2;
            man->m_callback(2, tracker, 0xFFFF);
        }
    } else if (event == 9) {
        if (man->m_callback != NULL && (u8)(tracker->m_data.m_flags & 1) == 1) {
            tracker->m_data.m_state = 3;
            man->m_callback(3, tracker, 0xFFFF);
        }
        if (tracker->m_data.m_custom != NULL && LoadSave_IsEnabled()) {
            s32 subtitle = tracker->m_data.m_subtitle;
            if (subtitle != -1)
                g_dialogLouie_002EFB4C->HideSubtitle(subtitle);
        }
        tracker->m_data.m_sound = -1;
    }
}

// Starts a shout (a tracker at the head of the list, the sound preset with
// SoundCallback); a custom shout raises the custom-shout count.
// PON_TEST: conv=thiscall args=int,ptr,{0|0x40400000},{-1|0x6B2|12|40},{0|0x40500000} ret=int
// PON_TEST: stub=0x00148943:{0|1|0|0} stub=0x001489B5:{0x4E000000} out=0x000CB7B3:5:{7|8} stub=0x000CB7B3:{1|0|1}
// PON_TEST: poke=0x4F000110:0x4E000000 execute=0x00148636,0x00148663
PON_FUNC(0x00149B5A) BOOL CDialogMan::shout(s32 dialogId, DialogLine* line, DialogCustomLine* custom, s32 preset,
                                          void* actor) {
    CDialogTracker tracker;
    SUList<CDialogTracker>::Iterator it(&m_trackers);
    BOOL result = FALSE;
    NP3_Create_00022E10();
    DialogSoundEngine* engine = g_dialogSound_002EA6D8;
    if (m_trackers.IsFull() == 1) {
        RimTrace("CDialogMan::shout():  Out of dialog trackers!\n");
        return FALSE;
    }
    if (preset == -1 || preset == 0x6B2)
        return FALSE;
    tracker.m_sound = 0;
    tracker.m_frames = -1;
    tracker.m_flags &= ~1;
    tracker.m_dialogId = dialogId;
    tracker.m_line = line;
    tracker.m_custom = custom;
    it.m_node = m_trackers.m_head;
    tracker.m_actor = actor;
    tracker.m_state = 2;
    it.Insert()->m_data = tracker;
    s32 sound = -1;
    if (engine->Play_000CB7B3(preset, 1, (DialogSoundCallback)SoundCallback, m_trackers.m_head, preset, &sound)) {
        if (custom != NULL)
            engine->SetFlag_000CB20F(sound, 1, 1);
        m_trackers.m_head->m_data.m_sound = sound;
        if (actor != NULL) {
            u8* a = (u8*)actor;
            engine->SetPosition_000CAF7C(m_trackers.m_head->m_data.m_sound, 1, *(f32*)(a + 0xCC),
                                         *(f32*)(a + 0xD0) + 150.0f, *(f32*)(a + 0xD4));
            engine->SetDistanceScale_000CB0B7(m_trackers.m_head->m_data.m_sound, 1, *(f32*)(a + 0x4E4));
        }
        result = TRUE;
        if (custom != NULL)
            m_customShouts++;
    } else {
        m_trackers.RemoveAt(0);
    }
    return result;
}

static inline s16 DialogAbs(s16 w) {
    return w < 0 ? (s16)-w : w;
}

// Picks a default line of the voice for the dialog id (after its repeat
// timeouts, its distance and chance), stifles a lower-priority shout of the
// actor, then picks one of the line's three presets by weight (a preset whose
// sound is not loaded, or the one used last time, is retried up to 8 times).
// Every early exit has one value in eight so that most seeds reach the preset choice.
// PON_TEST: conv=thiscall args={0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0},{3|3|3|3|3|3|3|4},{5|5|5|5|5|5|-1|0x89},{0|40|0|40|-200},{0|0|0|0|0|0x44FA0000}
// PON_TEST: ret=int seeds=1536 poke=0x4F000104:{1|1|1|1|1|1|1|0} poke=0x002EEC95:{0|0|0|0|0|0|0|1} poke=0x002EB708:0x4D000000
// PON_TEST: poke=0x4D000134:{0|0|0|0|0|0|0|1} poke=0x4F000138:0x40600000 poke=0x40600014:{0|0|0|5} poke=0x4F000150:{0|9}
// PON_TEST: poke=0x4F000128:0x40300000 poke=0x40300068:{0x4E000000|0x4E000000|0x4E000000|0x4E000000|0x4E000000|0x4E000000|0x4E000000|0}
// PON_TEST: poke=0x4E000000:{0x40050503|0x40050603|0x00050503|0x9C050503}
// PON_TEST: poke=0x4E000004:{0x01F40000|0x01F40000|0x01F40000|0x01F40000|0x01F40000|0x01F48001}
// PON_TEST: poke=0x4E000008:{0x0021000C|0xFFDF000C|0xFFDF000C} poke=0x4E00000C:{0x0021000D|0xFFDF000D|0xFFDF000D}
// PON_TEST: poke=0x4E000010:{0x0022000E|0xFFDE000E|0xFFDE000E} poke=0x4E000018:0 stub=0x000F07DB:{1|20|40|90|100}
// PON_TEST: poke=0x4F000110:{0x4E100000|0x4E100000|0x4E100000|0} poke=0x4E10000C:{0x40500000|0x40500000|0x40500000|0x40600000} poke=0x4E10001C:{3|3|3|-1}
// PON_TEST: poke=0x4E100014:{0|0x40700000} poke=0x40700004:{2|0x50} poke=0x4E100010:{0x40800000|0x40800000|0x40800000|0}
// PON_TEST: poke=0x40800000:{0x00010307|0x00507703} poke=0x4E10002C:0 out=0x000C9D01:1:{0|1|1}
// PON_TEST: stub=0x000C9D01:{1|1|1|1|1|1|1|0} stub=0x00149B5A:{1|0}
PON_FUNC(0x00149CD3) BOOL CDialogMan::shoutDefault(void* actor, s32 voice, s32 dialogId, s32 chance, f32 distance) {
    SUList<DialogLine>* list = &m_lines[voice];
    u32 attempts = 0;
    s32 preset = (s32)0x80000000;
    NP3_Create_00022E10();
    DialogSoundEngine* engine = g_dialogSound_002EA6D8;
    s32 loaded = 0;
    if (!m_isSetup || g_dialogMuted_002EEC95 != 0)
        return FALSE;
    DiskManFront_Create_0002CD82();
    if (*(s32*)(g_dialogDiskMan_002EB708 + 0x134) == 1)
        return FALSE;
    if (dialogId < 0 || dialogId >= DIALOG_ID_COUNT)
        return FALSE;
    u32* timer = &m_timers[dialogId];
    if (*timer < m_repeatTimeouts[dialogId])
        return FALSE;
    LineNode* node = list->m_head;
    for (; node != NULL; node = node->m_next) {
        if (node->m_data.m_voice == voice && node->m_data.m_dialogId == dialogId)
            break;
    }
    if (node == NULL)
        return FALSE;
    DialogLine* line = &node->m_data;
    u16 lineTimer = line->m_timer;
    if (lineTimer < (u16)((u32)(s32)(s16)lineTimer >> 16))
        return FALSE;
    line->m_timer = 0;
    *timer = 0;
    if (distance > (f32)line->m_maxDistance)
        return FALSE;
    s32 percent = line->m_chance + chance;
    if (percent < 0)
        percent = 0;
    else if (percent > 100)
        percent = 100;
    if ((s32)NP3_RandomRange(1, 100) > percent)
        return FALSE;
    for (TrackerNode* t = m_trackers.m_head; t != NULL; t = t->m_next) {
        if (t->m_data.m_actor == actor) {
            if (t->m_data.m_sound != -1) {
                if (t->m_data.m_custom != NULL) {
                    if (t->m_data.m_custom->m_priority >= (u32)(s32)line->m_priority)
                        return FALSE;
                    stifleCustom(t->m_data.m_actor, -1);
                } else if (t->m_data.m_line != NULL) {
                    if (t->m_data.m_line->m_priority >= line->m_priority)
                        return FALSE;
                    stifleDefault(t->m_data.m_actor, t->m_data.m_line->m_voice, t->m_data.m_line->m_dialogId);
                }
            }
            break;
        }
    }
    while (attempts < 8) {
        attempts++;
        s32 roll = NP3_RandomRange(1, 100);
        if (roll <= (s32)DialogAbs(line->m_weight1)) {
            if (!engine->IsLoaded_000C9D01(0, &loaded))
                goto failed;
            if (loaded == 0 && attempts != 8)
                continue;
            if (line->m_weight1 < 0 && attempts != 8)
                continue;
            preset = line->m_preset1;
            line->m_weight1 = -DialogAbs(line->m_weight1);
            line->m_weight2 = DialogAbs(line->m_weight2);
        } else if (roll <= (s32)DialogAbs(line->m_weight2) + (s32)DialogAbs(line->m_weight1)) {
            if (!engine->IsLoaded_000C9D01(0, &loaded))
                goto failed;
            if (loaded == 0 && attempts != 8)
                continue;
            if (line->m_weight2 < 0 && attempts != 8)
                continue;
            preset = line->m_preset2;
            line->m_weight2 = -DialogAbs(line->m_weight2);
            line->m_weight1 = DialogAbs(line->m_weight1);
        } else {
            if (!engine->IsLoaded_000C9D01(0, &loaded))
                goto failed;
            if (loaded == 0 && attempts != 8)
                continue;
            if (line->m_weight3 < 0 && attempts != 8)
                continue;
            preset = line->m_preset3;
            line->m_weight3 = -DialogAbs(line->m_weight3);
            line->m_weight1 = DialogAbs(line->m_weight1);
            line->m_weight2 = DialogAbs(line->m_weight2);
            break;
        }
        line->m_weight3 = DialogAbs(line->m_weight3);
        break;
    }
    if (!shout(dialogId, line, NULL, preset, actor))
        return FALSE;
    if (preset != (s32)0x80000000)
        engine->IsPresetLoaded_000D0D51(0, 0, 0);
    return TRUE;
failed:
    RimTrace("CDialogMan::shoutDefault():  Failed to determine if Preset %i is loaded!\n", preset);
    return FALSE;
}

// PON_TEST: conv=thiscall args={0|0x40500000|0x40500000},{-1|1|2|9} ret=bool poke=0x4F000104:{0|1|1|1} seeds=512
// PON_TEST: poke=0x002EEC95:{0|0|0|1} poke=0x4F00012C:0x40300000 poke=0x4F000130:{3|8} poke=0x40300008:0x0002000C
// PON_TEST: poke=0x4030000C:{2|7} poke=0x40300010:0x0003000D poke=0x40300014:{1|9} poke=0x4F000110:{0|0x4E100000|0x4E100000}
// PON_TEST: poke=0x4E10000C:{0x40500000|0x40500000|0}
// PON_TEST: poke=0x4E10001C:{-1|3} poke=0x4E100014:{0|0x40700000} poke=0x40700004:{2|0x50} poke=0x4E100010:{0|0x40800000}
// PON_TEST: poke=0x40800000:{0x00010307|0x00507703} poke=0x4E10002C:0 stub=0x00149B5A:{1|0}
PON_FUNC(0x00149FF9) bool CDialogMan::shoutCustom(void* actor, s32 dialogId) {
    if (!m_isSetup || g_dialogMuted_002EEC95 != 0)
        return false;
    if (dialogId < 0 || dialogId >= (s32)m_customLineCount)
        return false;
    DialogCustomLine* custom = &m_customLines[dialogId];
    for (TrackerNode* t = m_trackers.m_head; t != NULL; t = t->m_next) {
        if (t->m_data.m_actor == actor) {
            if (t->m_data.m_sound != -1) {
                if (t->m_data.m_custom != NULL) {
                    if (custom->m_priority <= t->m_data.m_custom->m_priority)
                        return false;
                    stifleCustom(t->m_data.m_actor, -1);
                } else if (t->m_data.m_line != NULL) {
                    if (custom->m_priority <= (u32)(s32)t->m_data.m_line->m_priority)
                        return false;
                    stifleDefault(t->m_data.m_actor, t->m_data.m_line->m_voice, t->m_data.m_line->m_dialogId);
                }
            }
            break;
        }
    }
    return shout(dialogId, NULL, custom, custom->m_preset, actor) != 0;
}

// PON_TEST: conv=thiscall args={-1|1|2|9} ret=bool poke=0x4F000104:{0|1|1} poke=0x002EEC95:{0|0|1}
// PON_TEST: poke=0x4F00012C:0x40300000 poke=0x4F000130:{3|8} poke=0x40300008:0x0002000C poke=0x4030000C:{2|7}
// PON_TEST: poke=0x40300010:0x0003000D poke=0x40300014:{1|9} poke=0x4F000110:{0|0x4E100000} poke=0x4E10000C:{0|0x40500000}
// PON_TEST: poke=0x4E10001C:{-1|3} poke=0x4E100014:0x40700000 poke=0x40700004:{2|0x50} poke=0x4E10002C:0
// PON_TEST: stub=0x00149B5A:{1|0}
PON_FUNC(0x0014A0B2) bool CDialogMan::shoutCustomActorless(s32 dialogId) {
    if (!m_isSetup || g_dialogMuted_002EEC95 != 0)
        return false;
    if (dialogId < 0 || dialogId >= (s32)m_customLineCount) {
        RimTrace("CDialogMan::shoutCustomActorless():  Invalid DialogID %i!\n", dialogId);
        return false;
    }
    DialogCustomLine* custom = &m_customLines[dialogId];
    for (TrackerNode* t = m_trackers.m_head; t != NULL; t = t->m_next) {
        if (t->m_data.m_actor == NULL) {
            if (t->m_data.m_sound != -1) {
                if (custom->m_priority <= t->m_data.m_custom->m_priority)
                    return false;
                stifleCustomActorless(-1);
            }
            break;
        }
    }
    return shout(dialogId, NULL, custom, custom->m_preset, NULL) != 0;
}
