// LouieKeyframe.cpp - Z:\M3\Code\Louie\LouieKeyframe.cpp (0x0013EF94-0x001446BF): Louie
// keyframe timelines (see LouieKeyframe.h).
//
// Bounds (observed): LouieHooks.cpp's .rdata is one message (0x002A85E0); this file's .rdata
// starts with the Quad / Line render object vftables (0x002A8618 / 0x002A8624, constructed
// here at 0x0013EFDC / 0x0013EFF5) and ends with "Begin Keyframe" (0x002A9280, used by the
// last function 0x0014448A); LouieManager.cpp's .rdata (FLT_EPSILON etc., 0x002A9294) and
// code (0x001446C0) follow. __FILE__ is used from 0x00140161 to 0x0014420D.
#include "Louie/LouieKeyframe.h"

#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include <pon/crt.h>

extern "C" {
int rand(void);                                     // CRT 0x001F9A11 (config/symbols.d/Perlin.tsv)
int strcmp(const char* a, const char* b);
}

#define LOUIEKEYFRAME_FILE "Z:\\M3\\Code\\Louie\\LouieKeyframe.cpp"
#define LOUIEKEYFRAME_SULIST_FILE "z:\\m3\\code\\su\\SUList.h"
// Keeps clang from dropping MSVC's NULL test of new's result before a constructor.
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- externals -------------------------------------------------------------------------------
// The empty debug hook (0x00023ECD), called with a string in ECX after serialising it.
void __thiscall LouieKeyframe_DebugHook_00023ECD(void* self);
PON_REF(0x00023ECD, &LouieKeyframe_DebugHook_00023ECD);
// "" (pooled with the end of another literal).
extern const char g_emptyString_0027F6FF[];
PON_REF(0x0027F6FF, &g_emptyString_0027F6FF);
// The out-of-line ~LouieRenderObject (LouieRenderObject.cpp).
void __thiscall LouieRenderObject_Destruct(LouieRenderObject* self);
PON_REF(0x00146F57, &LouieRenderObject_Destruct);
PON_REF(0x000676F4, &LouieLayerGroupContext::operator=);   // folded with SkMat3_Copy (Skeleton.cpp)
u8 Louie_IsLevel13Point2_0013F031();

// The Louie manager (LouieManager.h's LouieManager, 0x002EFB4C) as this file uses it.
struct LkLoadSave;
struct LkPauseMenu;
struct LkManager {
    u8 m_00[0x0C];
    LkPauseMenu* m_pauseMenu;                       // 0x0C: the pause menu overlay
    u8 m_10[0x20 - 0x10];
    u8 m_loadSave[0x05];                            // 0x20: CLoadSaveManager (LoadSaveManager.h)
    u8 m_25;                                        // 0x25: bit 1 set by the hook 0x0013F281
    u8 m_26[0x630 - 0x26];
    u32 m_630;                                      // 0x630: bit 0 set by hook 19
    void SetPendingStop(LouieFile* file);           // 0x00144950
    void LinkFile(s32 id, LouieFile* file);         // 0x0014565C
    void StopFile(LouieFile* file);                 // 0x00145AB5
    void OnPauseHook(LouieHook* hook, LouieFile* file);   // 0x00144EB7
    LkLoadSave* LoadSave() { return (LkLoadSave*)m_loadSave; }
};
PON_REF(0x00144EB7, &LkManager::OnPauseHook);
PON_REF(0x00144950, &LkManager::SetPendingStop);
PON_REF(0x0014565C, &LkManager::LinkFile);
PON_REF(0x00145AB5, &LkManager::StopFile);
extern LkManager* g_lkManager_002EFB4C;
PON_REF(0x002EFB4C, &g_lkManager_002EFB4C);

// The load / save slot tables (LoadSaveManager.cpp): slot name texts (0x2450 "empty", then the
// four slots' names) and the int variables holding each slot's text id.
extern const s16 g_loadSaveSlotTexts[5];            // 0x00282CA8
PON_REF(0x00282CA8, &g_loadSaveSlotTexts);
extern const s16 g_loadSaveSlotHooks[4];            // 0x00282CB4
PON_REF(0x00282CB4, &g_loadSaveSlotHooks);
void ShowStaticPopup_000F88E7(s32 text, s32* args);   // CStaticPromptOverlay::ShowStaticPopupMessage
PON_REF(0x000F88E7, &ShowStaticPopup_000F88E7);

// ---- template instances: declarations ------------------------------------------------------------
// SUList (SU/SUList.h layout): the command lists, the lists of objects embedding a timeline
// (pointer nodes; one AllocNodes for both) and the message handler lists. As in LouieFile.cpp,
// blocks are initialised by an out-of-line function and appended at the tail's next.
typedef SUList<LouieKeyframeCommand*> LouieCommandListBase;
typedef SUList<LouieKeyframeObject*> LouieEmbedderList;
template <> LouieCommandListBase::~SUList();
template <> s32 LouieCommandListBase::GetTotalCount();
template <> void LouieCommandListBase::RemoveNode(Node* node);
template <> void LouieCommandListBase::AllocNodes(Node** out, s32 count);
template <> void LouieCommandListBase::Clear();
template <> void LouieCommandListBase::AddBlock(s32 count);
template <> LouieCommandListBase::Node* LouieCommandListBase::GetFreeNode();
template <> LouieCommandListBase::Node* LouieCommandListBase::Iterator::Insert();
template <> LouieEmbedderList::~SUList();
template <> s32 LouieEmbedderList::GetTotalCount();
template <> void LouieEmbedderList::AllocNodes(Node** out, s32 count);
template <> void LouieEmbedderList::Clear();
template <> void LouieEmbedderList::AddBlock(s32 count);
template <> LouieEmbedderList::Node* LouieEmbedderList::GetFreeNode();
template <> LouieEmbedderList::Node* LouieEmbedderList::Iterator::Insert();
template <> LouieMessageHandlerList::~SUList();
template <> s32 LouieMessageHandlerList::GetTotalCount();
template <> void LouieMessageHandlerList::AllocNodes(Node** out, s32 count);
template <> void LouieMessageHandlerList::Clear();
template <> void LouieMessageHandlerList::AddBlock(s32 count);
template <> LouieMessageHandlerList::Node* LouieMessageHandlerList::GetFreeNode();
template <> LouieMessageHandlerList::Node* LouieMessageHandlerList::Iterator::Insert();
PON_REF(0x0014008B, &LouieEmbedderList::AllocNodes);   // the command list's (identical)
PON_REF(0x00140377, &LouieKeyframeCommandSetText::operator=);         // Random Number's (identical)
PON_REF(0x00140377, &LouieKeyframeCommandSetObjectSize::operator=);
void __thiscall LouieCommandList_InitBlock(LouieCommandListBase* list, s32 count, s32 append, s32 fixed);
void __thiscall LouieEmbedderList_InitBlock(LouieEmbedderList* list, s32 count, s32 append, s32 fixed);
void __thiscall LouieMessageHandlerList_InitBlock(LouieMessageHandlerList* list, s32 count, s32 append, s32 fixed);
LouieCommandListBase::Node* __thiscall LouieCommandList_Append(LouieCommandListBase* list);
LouieEmbedderList::Node* __thiscall LouieEmbedderList_Append(LouieEmbedderList* list);
LouieMessageHandlerList::Node* __thiscall LouieMessageHandlerList_Append(LouieMessageHandlerList* list);

// LouieTree (Louie/LouieTree.h): keyframes of a layer and embedded timelines (pointer nodes),
// keyframe objects, layers.
typedef LouieTree<LouieLayerGroup*> LouieTimelineTree;
template <> void LouieKeyframeTree::AllocNodes(Node** out, s32 count);
template <> void LouieKeyframeTree::AddBlock(s32 count);
template <> void LouieKeyframeTree::Clear();
template <> void LouieKeyframeTree::Grow(s32 count);
template <> LouieKeyframeTree::Node* LouieKeyframeTree::GetFreeNode();
template <> void LouieKeyframeTree::Insert(Node* node, s32 key);
template <> s32 LouieKeyframeTree::GetTotalCount();
template <> LouieTextIter* LouieKeyframeTree::Find(LouieTextIter* result, s32 key);
template <> void LouieTimelineTree::AllocNodes(Node** out, s32 count);
template <> void LouieTimelineTree::AddBlock(s32 count);
template <> void LouieTimelineTree::Clear();
template <> void LouieTimelineTree::Grow(s32 count);
template <> LouieTimelineTree::Node* LouieTimelineTree::GetFreeNode();
template <> void LouieTimelineTree::Insert(Node* node, s32 key);
template <> LouieTextIter* LouieTimelineTree::Find(LouieTextIter* result, s32 key);
template <> s32 LouieTimelineTree::GetTotalCount();
template <> void LouieKeyframeObjectTree::AllocNodes(Node** out, s32 count);
template <> void LouieKeyframeObjectTree::AddBlock(s32 count);
template <> void LouieKeyframeObjectTree::Clear();
template <> void LouieKeyframeObjectTree::Grow(s32 count);
template <> LouieKeyframeObjectTree::Node* LouieKeyframeObjectTree::GetFreeNode();
template <> void LouieKeyframeObjectTree::Insert(Node* node, s32 key);
template <> LouieTextIter* LouieKeyframeObjectTree::Find(LouieTextIter* result, s32 key);
template <> s32 LouieKeyframeObjectTree::GetTotalCount();
template <> void LouieTree<LouieLayer>::AllocNodes(Node** out, s32 count);
template <> void LouieTree<LouieLayer>::AddBlock(s32 count);
template <> void LouieTree<LouieLayer>::Grow(s32 count);
template <> LouieTree<LouieLayer>::Node* LouieTree<LouieLayer>::GetFreeNode();
template <> void LouieTree<LouieLayer>::Insert(Node* node, s32 key);
template <> s32 LouieTree<LouieLayer>::GetTotalCount();
template <> void LouieTree<LouieLayer>::ReleaseAll();
// Folded with other instances: AddBlock of the render-object tree (LouieViewport.cpp), the
// int-keyed Insert (LouieTextSource.cpp), Find (Overlays.cpp), GetTotalCount (SX3 library tree),
// ReleaseAll (LouieViewport.cpp).
PON_REF(0x0013FFC9, &LouieTimelineTree::AllocNodes);
PON_REF(0x00148366, &LouieKeyframeTree::AddBlock);
PON_REF(0x00148366, &LouieTimelineTree::AddBlock);
PON_REF(0x0014769E, &LouieKeyframeTree::Insert);
PON_REF(0x0014769E, &LouieTimelineTree::Insert);
PON_REF(0x0014769E, &LouieKeyframeObjectTree::Insert);
PON_REF(0x0014769E, &LouieTree<LouieLayer>::Insert);
PON_REF(0x000F7E2F, &LouieTimelineTree::Find);
PON_REF(0x000F7E2F, &LouieKeyframeTree::Find);
PON_REF(0x000F7E2F, &LouieKeyframeObjectTree::Find);
PON_REF(0x000A8DC3, &LouieTimelineTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieKeyframeObjectTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieTree<LouieLayer>::GetTotalCount);
PON_REF(0x000A8DC3, &LouieKeyframeTree::GetTotalCount);
PON_REF(0x001483A3, &LouieTree<LouieLayer>::ReleaseAll);

// The hook list (LouieFile.h) and the files' int / string / float variable lists.
template <> LouieHookList::Node* LouieHookList::GetAt(u32 index);
template <> LouieIntVariableList::Node* LouieIntVariableList::GetAt(u32 index);
template <> LouieStringVariableList::Node* LouieStringVariableList::GetAt(u32 index);
template <> LouieFloatVariableList::Node* LouieFloatVariableList::GetAt(u32 index);
PON_REF(0x000F9233, &LouieIntVariableList::GetAt);       // folded (Overlays.cpp area)
PON_REF(0x000F9233, &LouieStringVariableList::GetAt);
PON_REF(0x000F9233, &LouieFloatVariableList::GetAt);

// SU_LinkList (SU/SU_LinkList.h): the frame labels.
template <> SULinkNode<LouieFrameLabel>::~SULinkNode();
template <> LouieFrameLabelList::Node* LouieFrameLabelList::NewNode(Node* prev, Node* next, const char* name);
template <> LouieFrameLabel* LouieFrameLabelList::AddTail(const char* name);
template <> void LouieFrameLabelList::Clear();

// ---- template instance bodies used here -------------------------------------------------------------
// The SUList.h code as this file's instances have it (as LouieFile.cpp's: blocks initialised
// out of line, appending at the iterator one past the tail; another spelling of the path).
template <class T>
__forceinline void LkListAllocPlainBody(SUList<T>* list, SUListNode<T>** out, s32 count) {
    typedef SUListNode<T> Node;
    Node* nodes = (Node*)operator new(count * sizeof(Node), LOUIEKEYFRAME_SULIST_FILE, 111);
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        if (i == count - 1)
            nodes[i].m_next = NULL;
        else
            nodes[i].m_next = &nodes[i + 1];
        if (i == 0)
            nodes[i].m_prev = NULL;
        else
            nodes[i].m_prev = &nodes[i - 1];
    }
    list->m_capacity += count;
}

template <class T>
__forceinline void LkListAllocBody(SUList<T>* list, SUListNode<T>** out, s32 count, SUVectorCtor ctor,
                                   SUVectorDtor dtor) {
    typedef SUListNode<T> Node;
    s32* block = (s32*)operator new(count * sizeof(Node) + 4, LOUIEKEYFRAME_SULIST_FILE, 111);
    Node* nodes;
    if (block == NULL) {
        nodes = NULL;
    } else {
        *block = count;
        nodes = (Node*)(block + 1);
        SU_EhVectorConstructorIterator(nodes, sizeof(Node), count, ctor, dtor);
    }
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        if (i == count - 1)
            nodes[i].m_next = NULL;
        else
            nodes[i].m_next = &nodes[i + 1];
        if (i == 0)
            nodes[i].m_prev = NULL;
        else
            nodes[i].m_prev = &nodes[i - 1];
    }
    list->m_capacity += count;
}

template <class T>
__forceinline void LkListDestroyBody(SUList<T>* list, void* (__thiscall* vdd)(SUListNode<T>*, u32)) {
    if (list->m_pool != NULL)
        vdd(list->m_pool, 3);
    if (list->m_nextBlock != NULL)
        delete list->m_nextBlock;
}

template <class T>
__forceinline void LkListClearBody(SUList<T>* list, void* (__thiscall* vdd)(SUListNode<T>*, u32)) {
    if (list->m_pool != NULL)
        vdd(list->m_pool, 3);
    if (list->m_nextBlock != NULL)
        delete list->m_nextBlock;
    list->m_pool = NULL;
    list->m_nextBlock = NULL;
    list->m_capacity = 0;
    list->m_head = NULL;
    list->m_count = 0;
    list->m_free = NULL;
    list->m_tail = NULL;
    list->m_canGrow = 1;
}

template <class T>
__forceinline void LkListInitBlockBody(SUList<T>* list, s32 count, s32 append, s32 fixed,
                                       SUListNode<T>* (__thiscall* appendNode)(SUList<T>*)) {
    if (count != 0) {
        list->AllocNodes(&list->m_pool, count);
        list->m_free = list->m_pool;
        list->m_canGrow = fixed == 0;
        if (append != 0) {
            for (; count > 0; count--)
                appendNode(list);
        }
    }
}

template <class T>
__forceinline void LkListAddBlockBody(SUList<T>* list, s32 count,
                                      void(__thiscall* initBlock)(SUList<T>*, s32, s32, s32)) {
    if (list->m_pool == NULL) {
        initBlock(list, count, 0, 0);
    } else if (list->m_nextBlock != NULL) {
        list->m_nextBlock->m_canGrow = 1;
        list->m_nextBlock->AddBlock(count);
    } else {
        SUList<T>* block = new (LOUIEKEYFRAME_SULIST_FILE, 0x25A) SUList<T>;
        list->m_nextBlock = block;
        initBlock(block, count, 0, 1);
        list->m_nextBlock->m_canGrow = list->m_canGrow;
    }
}

template <class T>
__forceinline SUListNode<T>* LkListAppendBody(SUList<T>* list) {
    typename SUList<T>::Iterator it(list);
    it.m_node = list->m_tail != NULL ? list->m_tail->m_next : NULL;
    return it.Insert();
}

// The SUTree.h code for trees whose nodes have a constructor / destructor (vector deleting
// destructor of the node array).
template <class T>
__forceinline void LkTreeClearNodesBody(LouieTree<T>* tree, void* (__thiscall* vdd)(LouieTreeNode<T>*, u32)) {
    if (tree->m_pool != NULL)
        vdd(tree->m_pool, 3);
    LouieTree<T>* next = tree->m_next;
    if (next != NULL) {
        next->Clear();
        operator delete(next);
    }
    tree->m_pool = NULL;
    tree->m_next = NULL;
    tree->m_capacity = 0;
    tree->m_count = 0;
    tree->m_free = NULL;
    tree->m_root = NULL;
    tree->m_canGrow = 1;
}

// MSVC's "vector deleting destructor" of a node array (`delete[]` passes 3: the count is in
// the word before the array).
__forceinline void* LkVectorDeletingDtor(void* nodes, u32 flags, u32 size, SUVectorDtor dtor) {
    if (flags & 2) {
        s32* cookie = (s32*)nodes - 1;
        SU_EhVectorDestructorIterator(nodes, size, *cookie, dtor);
        if (flags & 1)
            operator delete(cookie);
        return cookie;
    }
    dtor(nodes);
    if (flags & 1)
        operator delete(nodes);
    return nodes;
}

// ---- the hooks called by "Call Hook" commands (LouieHooks.cpp unless noted; Hook(hook, file)) ----
typedef void (*LouieHookFn)(LouieHook* hook, LouieFile* file);
void LouieHook_ReloadLevel(LouieHook* hook, LouieFile* file);          // 0x0013DA34
void LouieHook_LoadFrontEnd(LouieHook* hook, LouieFile* file);         // 0x0013DA61
void LouieHook_GetFileCount(LouieHook* hook, LouieFile* file);         // 0x0013E4F3
void LouieHook_WeaponHint(LouieHook* hook, LouieFile* file);           // 0x0013D36D
void LouieHook_CurrentWeaponSlot(LouieHook* hook, LouieFile* file);    // 0x0013D430
void LouieHook_LoadChapter(LouieHook* hook, LouieFile* file);          // 0x0013D917
void LouieHook_SetInventoryFlag31(LouieHook* hook, LouieFile* file);   // 0x0013D4D6
void LouieHook_ReticlePosition(LouieHook* hook, LouieFile* file, f32 a3, f32 a4);   // 0x0013E241
void LouieHook_CountChapters(LouieHook* hook, LouieFile* file);        // 0x0013D672
void LouieHook_CountPlayedChapters(LouieHook* hook, LouieFile* file);  // 0x0013D6A4
void LouieHook_IsChapterPlayed(LouieHook* hook, LouieFile* file);      // 0x0013D7EC
void LouieHook_StartNewGame(LouieHook* hook, LouieFile* file);         // 0x0013D849
void LouieHooksGetWeaponStatus(LouieHook* hook, LouieFile* file);      // 0x0013E572
void LouieHook_ShowGoals(LouieHook* hook, LouieFile* file);            // 0x0013D9F8
void LouieHook_ScrollGoals(LouieHook* hook, LouieFile* file);          // 0x0013DA09
void LouieHook_ClearValue(LouieHook* hook, LouieFile* file);           // 0x0013D41C
void LouieHook_MoveChoice(LouieHook* hook, LouieFile* file);           // 0x0013DA79
void LouieHook_Pause(LouieHook* hook, LouieFile* file, s32 resume);    // 0x0013DAAA
void LouieHook_PauseFrame(LouieHook* hook, LouieFile* file, u8 pause); // 0x0013DABA
void LouieHook_SelectChoice(LouieHook* hook, LouieFile* file);         // 0x0013DAD3
void Options_HandleHook_000F99A3(LouieHook* hook, LouieFile* file);    // Overlays.cpp
void LouieHook_NextOption(LouieHook* hook, LouieFile* file);           // 0x0013E8C1
void LouieHook_PrevOption(LouieHook* hook, LouieFile* file);           // 0x0013EC0E
void LouieHook_SaveOptions(LouieHook* hook, LouieFile* file);          // 0x0013EF59
void LouieHook_OptionText(LouieHook* hook, LouieFile* file);           // 0x0013E0C1
void LouieHook_RestoreOptions(LouieHook* hook, LouieFile* file);       // 0x0013DAFD
void LouieHook_BackupOptions(LouieHook* hook, LouieFile* file);        // 0x0013DAE4
void LouieHook_GetPlayerFlag(LouieHook* hook, LouieFile* file);        // 0x0013DE0C
void LouieHook_GetFlagCDC(LouieHook* hook, LouieFile* file);           // 0x0013DD96
void LouieHook_TogglePlayerFlag(LouieHook* hook, LouieFile* file);     // 0x0013DDCA
void LouieHook_GetFlag4D8To4(LouieHook* hook, LouieFile* file);        // 0x0013DE44
void LouieHook_GetFlag4D8To2(LouieHook* hook, LouieFile* file);        // 0x0013DE78
void LouieHook_GetConfigType(LouieHook* hook, LouieFile* file);        // 0x0013DEAC
void LouieHook_GetTwo(LouieHook* hook, LouieFile* file);               // 0x0013DEC5
void LouieHook_SetLanguage(LouieHook* hook, LouieFile* file);          // 0x0013E228
void LouieHook_ResetMoviePlayer(LouieHook* hook, LouieFile* file);     // 0x0013DF0A
void LouieHook_MaterialsCommand(LouieHook* hook, LouieFile* file);     // 0x0013DF1E
void LouieHook_IsSpecialLevel(LouieHook* hook, LouieFile* file);       // 0x0013DF5B
void LouieHook_GetFlag4D8To0(LouieHook* hook, LouieFile* file);        // 0x0013DFB0
void LouieHook_SetFlag942(LouieHook* hook, LouieFile* file);           // 0x0013DFE5
void LouieHook_TakeFlag942(LouieHook* hook, LouieFile* file);          // 0x0013E001
void LouieKeyframe_EmptyHook_00023ECD(LouieHook* hook, LouieFile* file);   // the shared empty function
PON_REF(0x0013DA34, &LouieHook_ReloadLevel);
PON_REF(0x0013DA61, &LouieHook_LoadFrontEnd);
PON_REF(0x0013E4F3, &LouieHook_GetFileCount);
PON_REF(0x0013D36D, &LouieHook_WeaponHint);
PON_REF(0x0013D430, &LouieHook_CurrentWeaponSlot);
PON_REF(0x0013D917, &LouieHook_LoadChapter);
PON_REF(0x0013D4D6, &LouieHook_SetInventoryFlag31);
PON_REF(0x0013E241, &LouieHook_ReticlePosition);
PON_REF(0x0013D672, &LouieHook_CountChapters);
PON_REF(0x0013D6A4, &LouieHook_CountPlayedChapters);
PON_REF(0x0013D7EC, &LouieHook_IsChapterPlayed);
PON_REF(0x0013D849, &LouieHook_StartNewGame);
PON_REF(0x0013E572, &LouieHooksGetWeaponStatus);
PON_REF(0x0013D9F8, &LouieHook_ShowGoals);
PON_REF(0x0013DA09, &LouieHook_ScrollGoals);
PON_REF(0x0013D41C, &LouieHook_ClearValue);
PON_REF(0x0013DA79, &LouieHook_MoveChoice);
PON_REF(0x0013DAAA, &LouieHook_Pause);
PON_REF(0x0013DABA, &LouieHook_PauseFrame);
PON_REF(0x0013DAD3, &LouieHook_SelectChoice);
PON_REF(0x000F99A3, &Options_HandleHook_000F99A3);
PON_REF(0x0013E8C1, &LouieHook_NextOption);
PON_REF(0x0013EC0E, &LouieHook_PrevOption);
PON_REF(0x0013EF59, &LouieHook_SaveOptions);
PON_REF(0x0013E0C1, &LouieHook_OptionText);
PON_REF(0x0013DAFD, &LouieHook_RestoreOptions);
PON_REF(0x0013DAE4, &LouieHook_BackupOptions);
PON_REF(0x0013DE0C, &LouieHook_GetPlayerFlag);
PON_REF(0x0013DD96, &LouieHook_GetFlagCDC);
PON_REF(0x0013DDCA, &LouieHook_TogglePlayerFlag);
PON_REF(0x0013DE44, &LouieHook_GetFlag4D8To4);
PON_REF(0x0013DE78, &LouieHook_GetFlag4D8To2);
PON_REF(0x0013DEAC, &LouieHook_GetConfigType);
PON_REF(0x0013DEC5, &LouieHook_GetTwo);
PON_REF(0x0013E228, &LouieHook_SetLanguage);
PON_REF(0x0013DF0A, &LouieHook_ResetMoviePlayer);
PON_REF(0x0013DF1E, &LouieHook_MaterialsCommand);
PON_REF(0x0013DF5B, &LouieHook_IsSpecialLevel);
PON_REF(0x0013DFB0, &LouieHook_GetFlag4D8To0);
PON_REF(0x0013DFE5, &LouieHook_SetFlag942);
PON_REF(0x0013E001, &LouieHook_TakeFlag942);
PON_REF(0x00023ECD, &LouieKeyframe_EmptyHook_00023ECD);
void LouieHook_SaveSlotState_0013F1E6(LouieHook* hook, LouieFile* file);
void LouieHook_SetManagerFlag_0013F281(LouieHook* hook, LouieFile* file);
// The UI shell (the manager's base, LouieManager.h's LouieGameUI): the pause menu overlay +0x0C,
// the save manager +0x20 (LoadSaveManager.h's CLoadSaveManager).
struct LkPauseMenu {
    void RestartLevel();                                               // 0x000F86F7 (Overlays.cpp)
};
PON_REF(0x000F86F7, &LkPauseMenu::RestartLevel);
struct LkLoadSave {
    void ShowDashboardPrompt(LouieHook* hook, LouieFile* file);        // 0x0003D22F
    void Hook_MemCardBoot(LouieHook* hook, LouieFile* file);           // 0x0003BE54
    void ShowNoSpace(LouieHook* hook, LouieFile* file);                // 0x0003C8D6
    void Hook_LoadCheck(LouieHook* hook, LouieFile* file);             // 0x0003C825
    void FillSlotNames(LouieFile* file);                               // 0x0003D2CB
    void SetGameSlotFromHook(LouieHook* hook, LouieFile* file);        // 0x0003C06D
    void Hook_LoadGame(LouieHook* hook, LouieFile* file);              // 0x0003CE9B
};
PON_REF(0x0003D22F, &LkLoadSave::ShowDashboardPrompt);
PON_REF(0x0003BE54, &LkLoadSave::Hook_MemCardBoot);
PON_REF(0x0003C8D6, &LkLoadSave::ShowNoSpace);
PON_REF(0x0003C825, &LkLoadSave::Hook_LoadCheck);
PON_REF(0x0003D2CB, &LkLoadSave::FillSlotNames);
PON_REF(0x0003C06D, &LkLoadSave::SetGameSlotFromHook);
PON_REF(0x0003CE9B, &LkLoadSave::Hook_LoadGame);
struct LkWeaponSelector {                                              // the file itself
    void SetIconHook(s32 varId);                                       // 0x000F6F35 (Overlays.cpp)
};
PON_REF(0x000F6F35, &LkWeaponSelector::SetIconHook);
BOOL LoadSave_IsEnabled();                                             // 0x0003B68E
PON_REF(0x0003B68E, &LoadSave_IsEnabled);
void siLockPlayerController_Xbox();                                    // 0x0015602C (its messages)
PON_REF(0x0015602C, &siLockPlayerController_Xbox);
void Louie_UnlockPlayerController_001560CE();                          // 0x001560CE (hypothesis: the unlock)
PON_REF(0x001560CE, &Louie_UnlockPlayerController_001560CE);
// The current viewport (SXCamera.cpp): +0x4C0 cleared by hook 18.
extern u8* g_lkViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_lkViewport_002EEC5C);
extern s32 g_lkLanguage_002EF59C;                                     // the language option
PON_REF(0x002EF59C, &g_lkLanguage_002EF59C);
extern LouieHookList g_louieHooks;                                     // 0x0030F8F4 (LouieFile.cpp)
PON_REF(0x0030F8F4, &g_louieHooks);

// The non-EH "vector constructor iterator" (trivially destructible element types).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);

// The NoisePilot3 sound engine (0x002EA6D8, created on demand by 0x00022E10).
struct LkSoundEngine {
    s32 Play_000CB7B3(s32 sound, s32 a2, s32 a3, s32 a4, s32 a5, s32* handle);   // 0x000CB7B3
};
PON_REF(0x000CB7B3, &LkSoundEngine::Play_000CB7B3);
extern LkSoundEngine* g_lkSoundEngine_002EA6D8;
PON_REF(0x002EA6D8, &g_lkSoundEngine_002EA6D8);
void NP3_EnsureSoundEngine_00022E10();
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_00022E10);
void __thiscall LouieObjectTree_RemoveObject(LouieObjectTree* tree, s32 id);
LouieIntVariable* __thiscall LouieIntVariable_Assign(LouieIntVariable* self, LouieIntVariable* other);
void* __thiscall LouieMessageHandlerNode_VectorDeletingDtor(LouieMessageHandlerList::Node* nodes, u32 flags);
LouieTree<LouieLayer>::Node* __thiscall LouieLayerNode_Construct(LouieTree<LouieLayer>::Node* node);
void __thiscall LouieLayerNode_Destruct(LouieTree<LouieLayer>::Node* node);
void* __thiscall LouieLayerNode_VectorDeletingDtor(LouieTree<LouieLayer>::Node* nodes, u32 flags);
LouieMessageHandlerList::Node* __thiscall LouieMessageHandlerNode_Construct(LouieMessageHandlerList::Node* node);
// ~LouieMessageHandler (0x001415BF) as the node destructor the vector iterators get.
void __thiscall LouieMessageHandler_Destruct(void* handler);
PON_REF(0x001415BF, &LouieMessageHandler_Destruct);

// ---- this file's globals ---------------------------------------------------------------------
// The shuffled deck of 1..5 behind "Random Number" commands for the range 1..5, and the
// position of the next card (5: reshuffle).
PON_DATA(0x002D8050) s32 g_louieRandomDeck[5] = {1, 2, 3, 4, 5};
PON_DATA(0x0030F980) s32 g_louieRandomDeckPos = 0;
// Cleared when a layer group is reset (nothing else in the image reads it).
PON_DATA(0x0030F974) s32 g_louie_0030F974 = 0;
// The next layer group id (each constructed group takes one).
PON_DATA(0x0030F978) s32 g_louieNextGroupId = 0;

// ==== render object helpers ===================================================================

// PON_TEST: conv=thiscall args=0x40000100,0x40100100,{0|0x40200100} ret=void
PON_FUNC(0x0013EF94) void LouieRenderObject::GetPosition(f32* x, f32* y, f32* z) {
    *x = m_position[0];
    *y = m_position[1];
    if (z != NULL)
        *z = m_position[2];
}

// PON_TEST: conv=thiscall args=0x40000100,{0|0x40100100},{0|0x40200100} ret=void
PON_FUNC(0x0013EFB6) void LouieRenderObject::GetSize(f32* x, f32* y, f32* z) {
    *x = m_size[0];
    if (y != NULL)
        *y = m_size[1];
    if (z != NULL)
        *z = m_size[2];
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013EFDC) LouieRenderObjectQuad::LouieRenderObjectQuad() {
    m_type = 1;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013EFF5) LouieRenderObjectLine::LouieRenderObjectLine() {
    m_50 = 0;
    m_4C = 0.0f;
    m_48 = 0.0f;
    m_44 = 0.0f;
    m_type = 4;
    m_size[0] = 0.02f;
}

// Level 0x13 (the front end), loadpoint 2: timelines are then read into heap 0.
// PON_TEST: ret=bool poke=0x002EEC54:0x40000000 poke=0x40000120:{0x13|0x12|0x13} poke=0x40000124:{2|2|1}
PON_FUNC(0x0013F031) u8 Louie_IsLevel13Point2_0013F031() {
    if (g_gamePointers->level == 0x13 && g_gamePointers->loadpoint == 2)
        return 1;
    return 0;
}

// The base copy runs for real (it keeps ECX).
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr execute=0x00145EEF
PON_FUNC(0x0013F04E) LouieRenderObjectLine* LouieRenderObjectLine::CopyLine(LouieRenderObjectLine* other) {
    LouieRenderObject::CopyFrom(other);
    m_44 = other->m_44;
    m_48 = other->m_48;
    m_4C = other->m_4C;
    m_50 = other->m_50;
    return this;
}

// ==== commands (1/3) =========================================================================

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F076) BOOL LouieKeyframeCommandPlaySound::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command PlaySound");
    s->Serialise(&m_soundId, "SoundID:\t");
    s->EndBlock("End Command PlaySound");
    return TRUE;
}

// The out-of-line copy assignment of an int variable (LouieFile.h's LouieVariable<s32>;
// compiler-generated: the name through SUString::operator=), used by the Int Conditional copy.
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x0013F0AE) LouieIntVariable* __thiscall LouieIntVariable_Assign(LouieIntVariable* self,
                                                                         LouieIntVariable* other) {
    *self->m_name.Str() = *other->m_name.Str();
    self->m_value = other->m_value;
    self->m_id = other->m_id;
    return self;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013F0CF) LouieKeyframeCommandSetVariableObjectString::~LouieKeyframeCommandSetVariableObjectString() {
    ;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013F105) LouieKeyframeCommandChangeMaterial::~LouieKeyframeCommandChangeMaterial() {
    ;
}

// Slot 2 of the Change Material vftable (compiler-generated scalar deleting destructor).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x0013F13B) void* __thiscall LouieKeyframeCommandChangeMaterial_DeletingDtor(
    LouieKeyframeCommandChangeMaterial* self, u32 flags) {
    self->LouieKeyframeCommandChangeMaterial::~LouieKeyframeCommandChangeMaterial();
    if (flags & 1)
        operator delete(self);
    return self;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013F157) LouieKeyframeCommandGoto::~LouieKeyframeCommandGoto() {
    ;
}

// Slot 2 of the Goto vftable (compiler-generated scalar deleting destructor).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x0013F18D) void* __thiscall LouieKeyframeCommandGoto_DeletingDtor(LouieKeyframeCommandGoto* self,
                                                                            u32 flags) {
    self->LouieKeyframeCommandGoto::~LouieKeyframeCommandGoto();
    if (flags & 1)
        operator delete(self);
    return self;
}

// The out-of-line destructor of the blit / line objects (an empty body: a jump to
// ~LouieRenderObject; hypothesis: ~LouieRenderObjectBlit, folded with the line's).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013F1A9) void __thiscall LouieRenderObjectBlit_Destruct(LouieRenderObject* self) {
    LouieRenderObject_Destruct(self);
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F1AE) BOOL LouieKeyframeCommandCallHook::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Call Hook");
    s->Serialise(&m_hookId, "HookID:\t");
    s->EndBlock("End Command Call Hook");
    return TRUE;
}

// Hook (called through the Call Hook dispatcher): the state of a save slot. The hook's
// return variable holds a slot index 0..3 (in: is the slot's text "empty"; a slot whose text
// is 0x1DE2 also shows popup 0x2454 with the slot number) or 4..7 (is the slot's text id the
// last one, 0x1DD3).
// PON_TEST: args=0x40000100,0x40100100 ret=void seeds=128 stub=0x001396D9:{0x40200100|0x40300100}
// PON_TEST: poke=0x40200100:{0|3|4|7|0xFFFFFFFF|8|1|5} poke=0x40300100:{0x2450|0x1DE2|0x1DD3|0x1DD0|2}
// PON_TEST: deref=0x000F88E7:1:8
PON_FUNC(0x0013F1E6) void LouieHook_SaveSlotState_0013F1E6(LouieHook* hook, LouieFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    s32 slot = *value;
    if (slot >= 0 && slot < 4) {
        s32 text = *file->GetHookValue(g_loadSaveSlotHooks[slot]);
        if (text == 0x1DE2) {
            s32 args[2];
            args[0] = *value + 1;
            args[1] = 0;
            ShowStaticPopup_000F88E7(0x2454, args);
        }
        *value = g_loadSaveSlotTexts[*value] == text;
    } else if (slot >= 4 && slot < 8) {
        *value = *file->GetHookValue(g_loadSaveSlotHooks[slot - 4]) == g_loadSaveSlotTexts[4];
    }
}

// Hook: sets (value 1) or clears bit 1 of the manager's byte +0x25.
// PON_TEST: args=0x40000100,0x40100100 ret=void stub=0x001396D9:{0x40200100} poke=0x40200100:{0|1|2}
// PON_TEST: poke=0x002EFB4C:0x40300000
PON_FUNC(0x0013F281) void LouieHook_SetManagerFlag_0013F281(LouieHook* hook, LouieFile* file) {
    if (*file->GetHookValue(hook->m_returnVariableId) == 1)
        g_lkManager_002EFB4C->m_25 |= 2;
    else
        g_lkManager_002EFB4C->m_25 &= ~2;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F2A5) BOOL LouieKeyframeCommandLinkFile::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command LinkFile");
    s->Serialise(&m_fileId, "FileID:\t");
    s->EndBlock("End Command LinkFile");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,int ret=void poke=0x002EFB4C:{0|0x40500000|0x40500000}
// PON_TEST: poke=0x4F000108:{0xFFFFFFFF|3}
PON_FUNC(0x0013F2DD) void LouieKeyframeCommandLinkFile::Execute(LouieKeyframe*, LouieFile* file, LouieLayerGroup*,
                                                                LouieCommandList*, s32) {
    LkManager* manager = g_lkManager_002EFB4C;
    if (manager != NULL) {
        if (m_fileId == -1)
            manager->SetPendingStop(file);
        else
            manager->LinkFile(m_fileId, file);
    }
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F305) BOOL LouieKeyframeCommandContinue::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Continue");
    s->Serialise(&m_groupId, "LayerGroupID:\t");
    s->EndBlock("End Command Continue");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,0x40200100,ptr,{0|1} ret=void poke=0x401002E4:{2|1|0}
PON_FUNC(0x0013F33D) void LouieKeyframeCommandContinue::Execute(LouieKeyframe*, LouieFile* file, LouieLayerGroup* group,
                                                                LouieCommandList*, s32 flag) {
    if (flag == 0 && file->m_1E4 == 2)
        group->m_stopped = 0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013F35C) LouieKeyframeCommandGoto::LouieKeyframeCommandGoto() {
    m_labelResolved = 0;
    m_frame = 1;
    m_groupId = 0;
    m_commandType = 0;
    m_varId = -1;
    m_type = 4;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int poke=0x40100134:{6|10|11|0x13|0x14}
// PON_TEST: stub=0x0011818F:{0|1} poke=0x4F000114:{0|0|5} stub=0x001175C5:{0|7}
PON_FUNC(0x0013F3B0) BOOL LouieKeyframeCommandGoto::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Command Goto");
    s->Serialise(&m_frame, "FrameIdx:\t");
    s->Serialise(&m_groupId, "LayerGroupID:\t");
    if (header->m_version <= 10 && s->IsReading() && m_groupId == 0)
        m_groupId = -1;
    s->Serialise(&m_commandType, "CommandType:\t");
    s->Serialise(&m_varId, "GotoVarID:\t");
    if (header->m_version > 0x13) {
        s32 length = m_label.Str()->GetLength() + 1;
        s->Serialise(&length, "Frame Label Length:\t\t");
        s->Serialise(m_label.Str()->GetBuffer(length - 1), length, "Frame Label:\t\t");
    }
    s->EndBlock("End Command Goto");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int stub=0x001175C5:{0|7}
PON_FUNC(0x0013F47A) BOOL LouieKeyframeCommandSetVariableObjectString::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Set Variable Object String");
    s->Serialise(&m_varId, "DestinationID:\t");
    s32 length = m_value.Str()->GetLength() + 1;
    s->Serialise(&length, "NewStringVariableValueLength:\t");
    s->Serialise(m_value.Str()->GetBuffer(length), length, "NewValue:\t\t");
    LouieKeyframe_DebugHook_00023ECD(&m_value);
    s->EndBlock("End Command Set Variable Object String");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013F4F4) LouieKeyframeCommandSetPosition::LouieKeyframeCommandSetPosition() {
    m_objectId = -1;
    m_commandType = 0;
    m_varId = -1;
    m_pos[0] = -1.0f;
    m_pos[1] = -1.0f;
    m_pos[2] = -1.0f;
    m_type = 0x10;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int poke=0x40100134:{5|6|7}
PON_FUNC(0x0013F527) BOOL LouieKeyframeCommandSetPosition::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Command Set Position");
    s->Serialise(&m_pos[0], "XPos:\t");
    s->Serialise(&m_pos[1], "YPos:\t");
    if (header->m_version <= 6) {
        s->Serialise(&m_objectId, "LayerGroupID:\t");
        m_objectId = 0;
    } else {
        s->Serialise(&m_objectId, "KFObjectID:\t");
    }
    s->Serialise(&m_commandType, "CommandType:\t");
    s->Serialise(&m_varId, "VarID:\t");
    s->EndBlock("End Command Set Position");
    return TRUE;
}

// Moves the object's render object to the command's position (SetX / SetY keep the other
// coordinates; z always comes from the object then).
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x40000104:{0|0x40100100|0x40100100|0x40100100}
// PON_TEST: poke=0x4F000104:{0x10|0xE|0xF|0x11} execute=0x0013EF94
PON_FUNC(0x0013F5BE) void LouieKeyframeCommandSetPosition::Apply(LouieKeyframeObject* object) {
    LouieRenderObject* o = object->m_object;
    if (o == NULL)
        return;
    f32 x = m_pos[0];
    f32 y = m_pos[1];
    f32 z = m_pos[2];
    s32 type = m_type;
    f32 px, py, pz;
    if (type != 0x10)
        o->GetPosition(&px, &py, &pz);
    if (type == 0xE) {
        y = py;
        z = pz;
    } else if (type == 0xF) {
        x = px;
        z = pz;
    }
    o->m_position[0] = x;
    o->m_position[1] = y;
    o->m_position[2] = z;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013F65B) LouieKeyframeCommandChangeMaterial::LouieKeyframeCommandChangeMaterial() {
    m_objectId = -1;
    m_materialId = -1;
    m_path.Str()->Format(g_emptyString_0027F6FF);
    m_type = 0xC;
    m_commandType = 0;
    m_stringVarId = -1;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int poke=0x40100134:{5|6|7} stub=0x001175C5:{0|9}
PON_FUNC(0x0013F6BD) BOOL LouieKeyframeCommandChangeMaterial::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Command Change Material");
    s->Serialise(&m_materialId, "MaterialID:\t");
    if (header->m_version <= 6) {
        s->Serialise(&m_objectId, "LayerGroupID:\t");
        m_objectId = 0;
    } else {
        s->Serialise(&m_objectId, "KFObjectID:\t");
    }
    s->Serialise(&m_commandType, "CommandType:\t");
    s->Serialise(&m_stringVarId, "StringVarID:\t");
    s32 length = m_path.Str()->GetLength() + 1;
    s->Serialise(&length, "MaterialPathLength:\t");
    s->Serialise(m_path.Str()->GetBuffer(length), length, "MaterialPath:\t\t");
    LouieKeyframe_DebugHook_00023ECD(&m_path);
    s->EndBlock("End Command Change Material");
    return TRUE;
}

// The material id from an int variable ("StringVarID" names it for both kinds).
// PON_TEST: conv=thiscall args=ptr,ptr,0x40200100 ret=int stub=0x001396D9:{0x40300100}
PON_FUNC(0x0013F785) BOOL LouieKeyframeCommandChangeMaterial::GetMaterialId(LouieFile* file, SUString*, s32* crc) {
    *crc = *file->GetHookValue(m_stringVarId);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F79F) BOOL LouieKeyframeCommandLoadFont::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Load Font");
    s->Serialise(&m_fontId, "FontID:\t");
    s->EndBlock("End Command Load Font");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F7D7) BOOL LouieKeyframeCommandLoadMaterial::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Load Material");
    s->Serialise(&m_materialId, "MaterialID:\t");
    s->EndBlock("End Command Load Material");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F80F) BOOL LouieKeyframeCommandLoadText::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Load Text");
    s->Serialise(&m_textId, "TextID:\t");
    s->EndBlock("End Command Load Text");
    return TRUE;
}

// Stops the file (and quits its linked file the same way: a virtual call to this slot).
// The test gives `this` the Stop command's vftable (0x002A8E48): a call to the original
// through Quit's own vftable would run the original while the reconstruction's is a stub.
// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,{0|0|1} ret=void poke=0x4F000100:0x002A8E48
// PON_TEST: poke=0x401002E4:{2|2|1} poke=0x40100314:{0|0x40200100} poke=0x402002E4:{1|2}
// PON_TEST: poke=0x40200314:0 poke=0x002EFB4C:0x40500000
PON_FUNC(0x0013F847) void LouieKeyframeCommandQuit::Execute(LouieKeyframe*, LouieFile* file, LouieLayerGroup*,
                                                            LouieCommandList*, s32 flag) {
    if (flag == 0 && file->m_1E4 == 2) {
        file->m_stopped = 0;
        g_lkManager_002EFB4C->StopFile(file);
        LouieFile* linked = file->m_linkedFile;
        if (linked != NULL)
            Execute(NULL, linked, NULL, NULL, 0);
    }
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F88B) BOOL LouieKeyframeCommandRemoveObject::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Remove Object");
    s->Serialise(&m_objectId, "ObjectID:\t");
    s->EndBlock("End Command Remove Object");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013F8C3) LouieKeyframeCommandSetText::LouieKeyframeCommandSetText() {
    m_varType = 0;
    m_varId = -1;
    m_objectId = -1;
    m_type = 0xB;
}

// The out-of-line destructor of a command (its own vptr store is dead: only the base's is
// left), shared by every command without members to destroy.
void __thiscall LouieKeyframeCommand_Destruct_0014042C(LouieKeyframeCommand* self);

// Slot 2 of most command vftables (compiler-generated scalar deleting destructor, folded).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x0013F8DF) void* __thiscall LouieKeyframeCommand_DeletingDtor_0013F8DF(LouieKeyframeCommand* self,
                                                                                u32 flags) {
    LouieKeyframeCommand_Destruct_0014042C(self);
    if (flags & 1)
        operator delete(self);
    return self;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int poke=0x40100134:{0xC|0xD|0x1C}
PON_FUNC(0x0013F8FB) BOOL LouieKeyframeCommandSetText::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Command Set Text");
    s->Serialise(&m_objectId, "ObjectID:\t");
    if (header->m_version > 0xC)
        s->Serialise(&m_varType, "Variable Type:\t");
    s->Serialise(&m_varId, "VariableID:\t");
    s->EndBlock("End Command Set Text");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013F95D) LouieKeyframeCommandSetObjectSize::LouieKeyframeCommandSetObjectSize() {
    m_heightVarId = -1;
    m_widthVarId = -1;
    m_objectId = -1;
    m_type = 0x16;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F979) BOOL LouieKeyframeCommandSetObjectSize::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command SetObjectSize");
    s->Serialise(&m_widthVarId, "WidthVariableID:\t");
    s->Serialise(&m_heightVarId, "HeightVariableID:\t");
    s->Serialise(&m_objectId, "KFObjID:\t");
    s->EndBlock("End Command SetObjectSize");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013F9D1) LouieKeyframeCommandSetVariableObjectFloat::LouieKeyframeCommandSetVariableObjectFloat() {
    m_varId = 0;
    m_type = 0x15;
    m_value = 0.0f;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013F9ED) BOOL LouieKeyframeCommandSetVariableObjectFloat::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Set Variable Object Float");
    s->Serialise(&m_varId, "VariableID:\t");
    s->Serialise(&m_value, "NewValue:\t");
    s->EndBlock("End Command Set Variable Object Float");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,int ret=void stub=0x001396EE:{0x40300100}
PON_FUNC(0x0013FA35) void LouieKeyframeCommandSetVariableObjectFloat::Execute(LouieKeyframe*, LouieFile* file,
                                                                              LouieLayerGroup*, LouieCommandList*,
                                                                              s32) {
    *file->GetFloatHookValue(m_varId) = m_value;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013FA4D) BOOL LouieKeyframeCommandSetVariableObjectInt::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Set Variable Object Int");
    s->Serialise(&m_varId, "DestinationID:\t");
    s->Serialise(&m_value, "NewValue:\t");
    s->EndBlock("End Command Set Variable Object Int");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,0x40200100,ptr,{0|1} ret=void poke=0x401002E4:{2|1|0}
PON_FUNC(0x0013FA95) void LouieKeyframeCommandStop::Execute(LouieKeyframe*, LouieFile* file, LouieLayerGroup* group,
                                                            LouieCommandList*, s32 flag) {
    if (flag == 0 && file->m_1E4 == 2)
        group->m_stopped = 1;
}

// ==== messages and hooks of LouieFile.h ==========================================================

// PON_TEST: conv=thiscall args=ptr ret=int stub=0x001175C5:{0|5}
PON_FUNC(0x0013FAB7) s32 LouieMessage::Serialise(sfSerialiser* s) {
    s->BeginBlock("Begin Message Data");
    s->Serialise(&m_id, "ID:\t\t");
    s32 length = m_name.Str()->GetLength() + 1;
    s->Serialise(&length, "NameLength:\t");
    s->Serialise(m_name.Str()->GetBuffer(length), length, "Name:\t\t");
    s->EndBlock("End Message Data");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int stub=0x001175C5:{0|5}
PON_FUNC(0x0013FB27) s32 LouieHook::Serialise(sfSerialiser* s) {
    s->BeginBlock("Begin Hook Data");
    s32 length = m_name.Str()->GetLength() + 1;
    s->Serialise(&length, "NameLength:\t\t");
    s->Serialise(m_name.Str()->GetBuffer(length), length, "Name:\t\t\t");
    LouieKeyframe_DebugHook_00023ECD(&m_name);
    s->Serialise(&m_id, "ID:\t\t\t");
    s->Serialise(&m_returnVariableType, "ReturnVariableType:\t");
    s->Serialise(&m_returnVariableId, "ReturnVariableID:\t");
    s->Serialise(&m_returnMessage, "ReturnMessage:\t\t");
    s->EndBlock("End Hook Data");
    return TRUE;
}

// ==== keyframe objects (1/2), bounds, the context ================================================

// Refreshes a text object's text (its file's variables may have changed).
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:0x40100100 poke=0x40100114:{3|2|3|3}
// PON_TEST: poke=0x4F00011C:{0x40200100|0x40200100|0|0x40200100} poke=0x40200128:{0x40300100|0x40300100|0x40300100|0}
PON_FUNC(0x0013FBCE) void LouieKeyframeObject::UpdateText() {
    if (m_object->m_type == 3 && m_group != NULL) {
        LouieFile* file = m_group->m_owner;
        if (file != NULL)
            ((LouieRenderObjectText*)m_object)->UpdateText((s32)file);
    }
}

// Layer flag 4 sets a blit's flag 1.
// PON_TEST: conv=thiscall args={0|4|5|0xFFFFFFFB} ret=void poke=0x4F000104:{0|0x40100100|0x40100100}
// PON_TEST: poke=0x40100114:{2|3}
PON_FUNC(0x0013FBEE) void LouieKeyframeObject::ApplyLayerFlags(u32 flags) {
    if (flags & 4) {
        LouieRenderObject* o = m_object;
        if (o != NULL && o->m_type == 2)
            ((LouieRenderObjectBlit*)o)->m_flags |= 1;
    }
}

// PON_TEST: conv=thiscall args=0x40000100 ret=void
PON_FUNC(0x0013FC09) void LouieBounds::Union(LouieBounds* other) {
    if (other->m_y1 > m_y1)
        m_y1 = other->m_y1;
    if (m_y0 > other->m_y0)
        m_y0 = other->m_y0;
    if (m_x0 > other->m_x0)
        m_x0 = other->m_x0;
    if (other->m_x1 > m_x1)
        m_x1 = other->m_x1;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0013FC50) x87 LouieBounds::GetWidth() {
    return (x87)m_x1 - m_x0;
}

// PON_TEST: conv=thiscall ret=double
PON_FUNC(0x0013FC57) x87 LouieBounds::GetHeight() {
    return (x87)m_y1 - m_y0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013FC5D) LouieLayerGroupContext::LouieLayerGroupContext() {
    m_gotoFrame = -1;
    m_time = 0;
    m_maxKeyframes = 100;
    m_loaded = 1;
    m_fps = 30;
    m_10 = 0;
    m_14 = 0;
    m_stopped = 0;
    m_20 = 0;
}

// Whether a group is reachable by the file's direction keys (the file maps all four and the
// group has a tab order).
// PON_TEST: conv=thiscall args=0x40100100 ret=bool poke=0x4F000128:0x40200100 poke=0x40200358:{0|1|5}
// PON_TEST: poke=0x40100190:{0xFFFFFFFF|0|3}
PON_FUNC(0x0013FC89) u8 LouieLayerGroup::IsLinked_0013FC89(LouieLayerGroup* group) {
    BOOL linked = FALSE;
    if (m_owner->m_hasDirections != 0 && group->m_tabOrder >= 0)
        linked = TRUE;
    return linked;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000128:{0|0x40200100|0x40200100} poke=0x4020035C:{0|1|0xFFFFFFFE|3}
PON_FUNC(0x0013FCA6) u8 LouieLayerGroup::IsOwnerActive() {
    LouieFile* file = m_owner;
    if (file != NULL && (file->m_flags & 1))
        return 1;
    return 0;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013FCBD) BOOL LouieKeyframeCommandCallMessage::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Call Message");
    s->Serialise(&m_messageId, "MsgID:\t");
    s->EndBlock("End Command Call Message");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013FCF5) BOOL LouieKeyframeCommandRandomNumber::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Random Number");
    s->Serialise(&m_varId, "VarID:\t");
    s->Serialise(&m_start, "StartRange:\t");
    s->Serialise(&m_end, "EndRange:\t");
    s->EndBlock("End Command Random Number");
    return TRUE;
}

// Shuffles the deck: each card swaps with a random one.
// PON_TEST: ret=void stub=0x001F9A11:{0|1|2|3|4|7|0x7FFF}
PON_FUNC(0x0013FD4D) void Louie_ShuffleRandomDeck() {
    for (s32* card = g_louieRandomDeck; card < g_louieRandomDeck + 5; card++) {
        s32* other = &g_louieRandomDeck[rand() % 5];
        s32 value = *card;
        *card = *other;
        *other = value;
    }
}

// The next card (a random 1..5 without repeats within five draws).
// PON_TEST: ret=int poke=0x0030F980:{0|3|4|5}
PON_FUNC(0x0013FD7A) s32 Louie_DrawRandomCard() {
    s32 pos = g_louieRandomDeckPos;
    if (pos == 5) {
        Louie_ShuffleRandomDeck();
        pos = 0;
    }
    s32 card = g_louieRandomDeck[pos];
    g_louieRandomDeckPos = pos + 1;
    return card;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013FD9B) LouieKeyframeCommandSetTextFormatting::LouieKeyframeCommandSetTextFormatting() {
    m_objectId = -1;
    m_type = 0x17;
    memset(m_varIds, 0, sizeof(m_varIds));
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013FDC3) BOOL LouieKeyframeCommandSetTextFormatting::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Set Text Formatting");
    s->Serialise(&m_objectId, "TextObjectID:\t");
    s->Serialise(&m_varIds[0], "VarID1:\t");
    s->Serialise(&m_varIds[1], "VarID2:\t");
    s->EndBlock("End Command Set Text Formatting");
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013FE1B) LouieKeyframeCommandSetAlpha::LouieKeyframeCommandSetAlpha() {
    m_objectId = -1;
    m_commandType = 0;
    m_varId = -1;
    m_colour = 0xFF;
    m_type = 0x13;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x0013FE3E) BOOL LouieKeyframeCommandSetAlpha::Serialise(sfSerialiser* s, sfFileHeader*) {
    s->BeginBlock("Begin Command Set Alpha");
    s->Serialise(&m_colour, "Alpha:\t");
    s->Serialise(&m_objectId, "Object ID:\t");
    s->Serialise(&m_commandType, "Command Type:\t");
    s->Serialise(&m_varId, "Variable ID:\t");
    s->EndBlock("End Command Set Alpha");
    return TRUE;
}

// Gives the object's render object the command's colour.
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x40000104:{0|0x40100100} execute=0x0010FEA4
// PON_TEST: poke=0x4F000108:{0xFF|0x80402010|0xFFFFFFFF}
PON_FUNC(0x0013FEA6) void LouieKeyframeCommandSetAlpha::Apply(LouieKeyframeObject* object) {
    if (object->m_object != NULL) {
        HudColour colour(m_colour);
        object->m_object->SetBaseColour(colour.m_c[0], colour.m_c[1], colour.m_c[2], colour.m_c[3]);
    }
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013FEEC) LouieFrameLabel::LouieFrameLabel() {
    m_frame = 1;
}

// ==== template instances (1/3) ===================================================================

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0013FEFF) LouieCommandListBase::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000118:{0|0x40400000} poke=0x40400018:0
template <> PON_FUNC(0x0013FF26) s32 LouieCommandListBase::GetTotalCount() {
    return GetTotalCountBody();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0013FF3C) LouieEmbedderList::~SUList() {
    DestroyBody();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000118:{0|0x40400000} poke=0x40400018:0
template <> PON_FUNC(0x0013FF63) s32 LouieEmbedderList::GetTotalCount() {
    return GetTotalCountBody();
}

// The timeline tree's out-of-line destructor (LouieLayerGroup::m_timelines, +0x9C):
// only EH unwind code calls it (0x00214FB2), so Ghidra never made it a function.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013FF79) void __thiscall LouieTimelineTree_Destroy(LouieTimelineTree* tree) {
    tree->Clear();
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000118:{0|0x40400000} poke=0x40400018:0
template <> PON_FUNC(0x0013FF7E) s32 LouieMessageHandlerList::GetTotalCount() {
    return GetTotalCountBody();
}

// Moves to the last node (the rightmost from the root); stays put for an empty tree.
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:0x40100000 poke=0x40100008:{0|0x4E000000}
// PON_TEST: poke=0x4E000004:{0|0x4E100000} poke=0x4E100004:{0|0x4E200000} poke=0x4E200004:0
PON_FUNC(0x0013FF94) void LouieTextIter::Last() {
    SUTreeNode* node = ((SUTreeBase*)m_tree)->m_root;
    if (node != NULL) {
        while (node->right != NULL)
            node = node->right;
        m_node = node;
    }
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000100:{0|0x4E000000}
PON_FUNC(0x0013FFAC) void LouieTextIter::Next(s32) {
    if (m_node != NULL)
        m_node = m_node->Next();
    else
        Begin();
}

// Trivial nodes: plain new, no constructor, no NULL test (also the embedded-timeline tree's).
// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000}
template <> PON_FUNC(0x0013FFC9) void LouieKeyframeTree::AllocNodes(Node** out, s32 count) {
    Node* nodes = (Node*)operator new(count * sizeof(Node), SUTREE_FILE, 950);
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        if (i == count - 1)
            nodes[i].m_link.right = NULL;
        else
            nodes[i].m_link.right = &nodes[i + 1].m_link;
        if (i == 0)
            nodes[i].m_link.parent = NULL;
        else
            nodes[i].m_link.parent = &nodes[i - 1].m_link;
    }
    m_capacity += count;
}

// PON_TEST: conv=thiscall args=0x4E000000 ret=void poke=0x4F000108:{0x4E000000|0x4E100000} poke=0x4F00010C:{0x4E000000|0x4E200000}
// PON_TEST: poke=0x4F000114:{0|0x4E300000} poke=0x4F000110:{3|4}
// PON_TEST: poke=0x4E000004:{0|0x4E100000} poke=0x4E000008:{0|0x4E200000} poke=0x4E100008:0 poke=0x4E200004:0
template <> PON_FUNC(0x0014002B) void LouieCommandListBase::RemoveNode(Node* node) {
    RemoveNodeBody(node);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000}
template <> PON_FUNC(0x0014008B) void LouieCommandListBase::AllocNodes(Node** out, s32 count) {
    LkListAllocPlainBody(this, out, count);
}

// ==== commands (2/3) ============================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001400EA) LouieKeyframeCommandSetVariableObjectString::LouieKeyframeCommandSetVariableObjectString() {
    m_varId = -1;
    m_value.Str()->Format(g_emptyString_0027F6FF);
    m_type = 0xD;
}

// Slot 2 of the Set Variable Object String vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00140140) void* __thiscall LouieKeyframeCommandSetVariableObjectString_DeletingDtor(
    LouieKeyframeCommandSetVariableObjectString* self, u32 flags) {
    self->LouieKeyframeCommandSetVariableObjectString::~LouieKeyframeCommandSetVariableObjectString();
    if (flags & 1)
        operator delete(self);
    return self;
}

// The out-of-line copy of the inline ~LouieCommandList.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014015C) void __thiscall LouieCommandList_Destruct(LouieCommandList* self) {
    self->~LouieCommandList();
}

// Gives *slot a copy of a blit, text or line object (allocating one of the object's type when
// *slot is NULL); other types are left alone.
// PON_TEST: args=0x40000100,0x40100100 ret=void poke=0x40000100:{0|0x40200100} poke=0x40100114:{2|3|4|1}
// PON_TEST: stub=0x00046D5B:{0|0x40300100}
PON_FUNC(0x00140161) void Louie_CloneRenderObject_00140161(LouieRenderObject** slot, LouieRenderObject* object) {
    LouieRenderObject* copy;
    switch (object->m_type) {
    case 4:
        copy = *slot;
        if (copy == NULL) {
            copy = new (LOUIEKEYFRAME_FILE, 0x76) LouieRenderObjectLine;
            KEEP_NULL_CHECK();
        }
        ((LouieRenderObjectLine*)copy)->CopyLine((LouieRenderObjectLine*)object);
        break;
    case 3:
        copy = *slot;
        if (copy == NULL) {
            copy = new (LOUIEKEYFRAME_FILE, 0x5D) LouieRenderObjectText;
            KEEP_NULL_CHECK();
        }
        ((LouieRenderObjectText*)copy)->CopyText((LouieRenderObjectText*)object);
        break;
    case 2:
        copy = *slot;
        if (copy == NULL) {
            copy = new (LOUIEKEYFRAME_FILE, 0x64) LouieRenderObjectBlit;
            KEEP_NULL_CHECK();
        }
        ((LouieRenderObjectBlit*)copy)->CopyBlit((LouieRenderObjectBlit*)object);
        break;
    default:
        return;
    }
    *slot = copy;
}

// Slot 2 of the abstract command's vftable (compiler-generated, ~LouieKeyframeCommand inlined).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00140265) void* __thiscall LouieKeyframeCommand_DeletingDtor_00140265(LouieKeyframeCommand* self,
                                                                                u32 flags) {
    self->LouieKeyframeCommand::~LouieKeyframeCommand();
    if (flags & 1)
        operator delete(self);
    return self;
}

// The commands' copy assignments (compiler-generated: every member but the vptr).
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x00140282) LouieKeyframeCommandGoto& LouieKeyframeCommandGoto::operator=(const LouieKeyframeCommandGoto& other) {
    m_type = other.m_type;
    m_commandType = other.m_commandType;
    m_varId = other.m_varId;
    m_frame = other.m_frame;
    m_groupId = other.m_groupId;
    m_labelResolved = other.m_labelResolved;
    *m_label.Str() = *((LouieFileString&)other.m_label).Str();
    return *this;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x001402BF) LouieKeyframeCommandChangeMaterial& LouieKeyframeCommandChangeMaterial::operator=(
    const LouieKeyframeCommandChangeMaterial& other) {
    m_type = other.m_type;
    m_objectId = other.m_objectId;
    m_materialId = other.m_materialId;
    *m_path.Str() = *((LouieFileString&)other.m_path).Str();
    m_commandType = other.m_commandType;
    m_stringVarId = other.m_stringVarId;
    return *this;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x001402F8) LouieKeyframeCommandSetVariableObjectString& LouieKeyframeCommandSetVariableObjectString::operator=(
    const LouieKeyframeCommandSetVariableObjectString& other) {
    m_type = other.m_type;
    m_varId = other.m_varId;
    *m_value.Str() = *((LouieFileString&)other.m_value).Str();
    return *this;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x0014031D) LouieKeyframeCommandSetPosition& LouieKeyframeCommandSetPosition::operator=(
    const LouieKeyframeCommandSetPosition& other) {
    m_type = other.m_type;
    m_objectId = other.m_objectId;
    m_pos[0] = other.m_pos[0];
    m_pos[1] = other.m_pos[1];
    m_pos[2] = other.m_pos[2];
    m_commandType = other.m_commandType;
    m_varId = other.m_varId;
    return *this;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x00140350) LouieKeyframeCommandSetAlpha& LouieKeyframeCommandSetAlpha::operator=(
    const LouieKeyframeCommandSetAlpha& other) {
    m_type = other.m_type;
    m_colour = other.m_colour;
    m_objectId = other.m_objectId;
    m_commandType = other.m_commandType;
    m_varId = other.m_varId;
    return *this;
}

// Folded for every 0x14-byte command (Random Number, Set Text, SetObjectSize).
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x00140377) LouieKeyframeCommandRandomNumber& LouieKeyframeCommandRandomNumber::operator=(
    const LouieKeyframeCommandRandomNumber& other) {
    m_type = other.m_type;
    m_varId = other.m_varId;
    m_start = other.m_start;
    m_end = other.m_end;
    return *this;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x00140398) LouieKeyframeCommandSetTextFormatting& LouieKeyframeCommandSetTextFormatting::operator=(
    const LouieKeyframeCommandSetTextFormatting& other) {
    m_type = other.m_type;
    for (s32 i = 0; i < 2; i++)
        m_varIds[i] = other.m_varIds[i];
    m_objectId = other.m_objectId;
    return *this;
}

// Runs a command list for this keyframe (a4 of each command: the list).
// PON_TEST: conv=thiscall args=ptr,0x40100100,{0|1} ret=void poke=0x4F000104:0x40200100 poke=0x40200124:0x40300100
// PON_TEST: poke=0x40300128:0x40400100 poke=0x40100108:{0|0x40500000}
// PON_TEST: poke=0x40500000:0x40600000 poke=0x40500008:{0|0x40500010} poke=0x40500010:0x40600100 poke=0x40500018:0
// PON_TEST: poke=0x40600000:0x002A8E48 poke=0x40600100:0x002A8E48
PON_FUNC(0x001403C8) void LouieKeyframe::RunCommands(LouieLayerGroup*, LouieCommandList* list, s32 flag) {
    LouieFile* file = m_layer->m_group->m_owner;
    for (LouieCommandList::Node* node = list->m_head; node != NULL; node = node->m_next)
        node->m_data->Execute(this, file, m_layer->m_group, list, flag);
}

// The base constructor keeps ECX (/GL): it runs for real.
// PON_TEST: conv=thiscall ret=ptr execute=0x0013F4F4
PON_FUNC(0x00140402) LouieKeyframeCommandSetXPosition::LouieKeyframeCommandSetXPosition() {
    m_type = 0xE;
}

// PON_TEST: conv=thiscall ret=ptr execute=0x0013F4F4
PON_FUNC(0x00140417) LouieKeyframeCommandSetYPosition::LouieKeyframeCommandSetYPosition() {
    m_type = 0xF;
}

// The out-of-line copy of the inline ~LouieKeyframeCommand (folded with every command
// destructor that has nothing else to do: only the base vptr store is left).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014042C) void __thiscall LouieKeyframeCommand_Destruct_0014042C(LouieKeyframeCommand* self) {
    self->LouieKeyframeCommand::~LouieKeyframeCommand();
}

// The context's constructor keeps EDX (/GL): it runs for real.
// PON_TEST: conv=thiscall ret=ptr execute=0x0013FC5D
PON_FUNC(0x00140433) LouieKeyframeObject::LouieKeyframeObject() {
    m_materialList = -1;
    m_group = NULL;
    m_timeline = NULL;
    m_timelineId = -1;
    m_08 = 0;
    m_id = -1;
    m_object = NULL;
    m_boundsZ = 0.0f;
    m_boundsY = 0.0f;
    m_boundsX = 0.0f;
}

// The out-of-line copy of the inline ~LouieLayerTree (a jump to Clear).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0 poke=0x4F000114:0
PON_FUNC(0x0014046D) void __thiscall LouieLayerTree_Destruct(LouieLayerTree* self) {
    self->~LouieLayerTree();
}

// The group's own render object: a copy of `object` scaled from the group's bounds into the
// parent object's box, with the parent's alpha applied.
// PON_TEST: conv=thiscall args={0|0x40100100},0x40200100 ret=ptr poke=0x4F00016C:{0|0x40300100}
// PON_TEST: poke=0x40300100:0x002A98C8 out=0x00140161:0:0x40400100 stub=0x00145F36:{0}
// PON_TEST: out=0x00145F36:3:{0x3F000000|0x3F800000|0x3E800000} out=0x00145F36:0:{0x3F800000|0}
// PON_TEST: poke=0x4F00012C:{0|0x3F000000} poke=0x4F000130:{0x3F800000|0x40000000} poke=0x4F000134:{0|0x3E000000}
// PON_TEST: poke=0x4F000138:{0x3F800000|0x3F400000} execute=0x0013EF94
PON_FUNC(0x00140472) LouieRenderObject* LouieLayerGroup::PlaceObject(LouieRenderObject* parent, LouieRenderObject* object) {
    if (m_object == NULL)
        Louie_CloneRenderObject_00140161(&m_object, object);
    else
        m_object->CopyFrom(object);
    if (parent != NULL) {
        f32 px, py, pz, ox, oy, oz;
        parent->GetPosition(&px, &py, &pz);
        object->GetPosition(&ox, &oy, &oz);
        f32 parentW = parent->m_size[0];
        f32 parentH = parent->m_size[1];
        f32 objectW = object->m_size[0];
        f32 objectH = object->m_size[1];
        LouieRenderObject* o = m_object;
        LouieBounds b = m_bounds;
        f32 sx = parentW / (b.m_x1 - b.m_x0);
        f32 sy = parentH / (b.m_y1 - b.m_y0);
        o->m_size[0] = objectW * sx;
        o->m_size[2] = 1.0f;
        o->m_size[1] = objectH * sy;
        o = m_object;
        o->m_position[0] = sx * (ox - b.m_x0) + px;
        o->m_position[2] = pz;
        o->m_position[1] = sy * (oy - b.m_y0) + py;
        f32 c0, c1, c2, c3, alpha;
        parent->GetColour(&c0, &c1, &c2, &c3);
        m_object->GetColour(&c0, &c1, &c2, &alpha);
        c3 = alpha * c3;
        m_object->SetBaseColour(c0, c1, c2, c3);
    }
    return m_object;
}

// Starts the timeline again at a keyframe (at least 1); objects embedding it get its state.
__forceinline void LkCopyContextToObjectsBody(LouieLayerGroup* group) {
    if (group->m_embedders.GetTotalCount() > 0) {
        for (LouieEmbedderList::Node* node = group->m_embedders.m_head; node != NULL; node = node->m_next)
            node->m_data->m_context = *group;
    }
}

// "embedders": the list at +0x70 (count +0x80, next block +0x88, head +0x78) with one or two
// objects (0x40200100, 0x40300100) in nodes at 0x40100100 / 0x40100110.
// PON_FIXTURE embedders: execute=0x0013FF63 poke=0x4F000180:{0|2|1} poke=0x4F000188:0
// PON_FIXTURE embedders: poke=0x4F000178:{0x40100100|0x40100100|0} poke=0x40100100:0x40200100
// PON_FIXTURE embedders: poke=0x40100108:{0|0x40100110} poke=0x40100110:0x40300100 poke=0x40100118:0
// PON_TEST: conv=thiscall args={0|1|5|0xFFFFFFFF} ret=void use=embedders
PON_FUNC(0x001405C6) void LouieLayerGroup::GotoFrame(s32 frame) {
    m_gotoFrame = frame < 1 ? 1 : frame;
    m_time = -1;
    m_stopped = 0;
    LkCopyContextToObjectsBody(this);
}

// The keyframe of a frame label, -1 when no keyframe has it.
// PON_TEST: conv=thiscall args=0x40100100 ret=int poke=0x4F0001BC:{0|0x40200100|0x40200100}
// PON_TEST: poke=0x40200100:{0|0x40300100} poke=0x40200108:0x40500000 poke=0x4020010C:3 poke=0x40300100:0
// PON_TEST: poke=0x40300108:0x40500010 poke=0x4030010C:7 stub=0x001175EC:{0|1|0xFFFFFFFF}
PON_FUNC(0x00140609) s32 LouieLayerGroup::FindFrameLabel(SUString* label) {
    LouieFrameLabelList::Node* node = m_frameLabels.m_head;
    while (node != NULL) {
        LouieFrameLabelList::Node* cur = node;
        node = node->m_next;
        if (cur->m_data.m_name.Str()->Compare(*label) == 0)
            return cur->m_data.m_frame;
    }
    return -1;
}

// The object tree's out-of-line destructor (LouieKeyframe::m_objects, +0x2C): only
// EH unwind code calls it (0x00214EFE, 0x00214F51), so Ghidra never made it a function.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0014063A) void __thiscall LouieKeyframeObjectTree_Destroy(LouieKeyframeObjectTree* tree) {
    tree->Clear();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x0014063F) void LouieCommandListBase::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x00140687) void LouieEmbedderList::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F000108:{0|0x40100100} poke=0x40100118:{0|0x40200100}
// PON_TEST: poke=0x40200118:0
template <> PON_FUNC(0x001406CF) LouieHookList::Node* LouieHookList::GetAt(u32 index) {
    return GetAtBody(index);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4E000000} poke=0x4F000104:0x40100100
PON_FUNC(0x001406E7) void LouieTextIter::Remove() {
    SUTreeNode* node = m_node;
    Next(0);
    ((SUTreeBase*)m_tree)->Remove(node);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400014:0
template <> PON_FUNC(0x00140700) void LouieKeyframeTree::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400014:0
template <> PON_FUNC(0x00140745) void LouieTimelineTree::Clear() {
    ClearBody();
}

// The node with a key (Overlays.cpp calls it LouieMap::Lookup), NULL when absent.
struct LouieMap {
    SUTreeNode* Lookup(s32 key);
};
// PON_TEST: conv=thiscall args={-1|3|4|5|9|2|8} ret=ptr poke=0x4F000108:{0x4E000000|0}
// PON_TEST: poke=0x4E000000:{0|0x4E100000} poke=0x4E000004:{0|0x4E200000} poke=0x4E000010:{4|6}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100010:2 poke=0x4E200000:0 poke=0x4E200004:0 poke=0x4E200010:8
PON_FUNC(0x0014078A) SUTreeNode* LouieMap::Lookup(s32 key) {
    SUTreeNode* node = ((SUTreeBase*)this)->m_root;
    while (node != NULL) {
        s32 k = ((LouieTreeNode<s32>*)node)->m_key;
        if (k == key)
            break;
        if (k > key)
            node = node->left;
        else
            node = node->right;
    }
    return node;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400014:0
template <> PON_FUNC(0x001407A8) void LouieKeyframeObjectTree::Clear() {
    ClearBody();
}

// The keyframe object tree's node constructor (passed to the vector constructor iterator).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001407ED) LouieKeyframeObjectTree::Node* __thiscall LouieKeyframeObjectNode_Construct(
    LouieKeyframeObjectTree::Node* node) {
    new (&node->m_data) LouieKeyframeObject;
    return node;
}

// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x001407FC) SULinkNode<LouieFrameLabel>::~SULinkNode() {}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000108:{0|5} stub=0x00046D5B:{0x40500000}
template <> PON_FUNC(0x00140804) LouieFrameLabelList::Node* LouieFrameLabelList::NewNode(Node* prev, Node* next,
                                                                                    const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100 ret=void stub=0x000F9233:{0x40300100}
// PON_TEST: poke=0x4F000108:{0|1|2|3|4|5|6|7|8|9|10} poke=0x40300104:{1|2|3} poke=0x4F000114:{1|2|3}
// PON_TEST: poke=0x40200108:{1|2|3}
PON_FUNC(0x0014085D) void LouieKeyframeCommandIntConditional::Run(LouieKeyframe* keyframe, LouieFile* file,
                                                                  LouieLayerGroup* group) {
    s32 value = file->m_intVars.GetAt(m_lvalueId)->m_data.m_value;
    bool result;
    switch (m_compareType) {
    case 0:
        result = value < m_compare.m_value;
        break;
    case 1:
        result = value <= m_compare.m_value;
        break;
    case 2:
        result = value == m_compare.m_value;
        break;
    case 3:
        result = value > m_compare.m_value;
        break;
    case 4:
        result = value >= m_compare.m_value;
        break;
    case 5:
        result = value < group->m_loaded;
        break;
    case 6:
        result = value <= group->m_loaded;
        break;
    case 7:
        result = value == group->m_loaded;
        break;
    case 8:
        result = value > group->m_loaded;
        break;
    case 9:
        result = value >= group->m_loaded;
        break;
    default:
        result = true;
        break;
    }
    keyframe->RunCommands(group, result ? &m_true : &m_false, 0);
}

// "layerkf": the layer tree (+0x3C, root +0x44) holds layers in the nodes 0x4E000000 (key 3,
// root) and 0x4E100000 (key 9); their keyframe trees (+0x14 in the node, root +0x1C) hold the
// keyframe nodes 0x4D000000 (key 1, root) -> 0x4D100000 (key 5) whose payloads are the
// keyframes 0x4C000000 (index 1) and 0x4C100000 (index {5|2}).
// PON_FIXTURE iter: execute=0x0013C5D0,0x0013FFAC,0x00117848
// PON_FIXTURE layerkf: use=iter poke=0x4E000000:0 poke=0x4E000004:0x4E100000 poke=0x4E000008:0 poke=0x4E000010:3
// PON_FIXTURE layerkf: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100008:0x4E000000 poke=0x4E100010:9
// PON_FIXTURE layerkf: poke=0x4E00001C:{0x4D000000|0x4D000000|0} poke=0x4E10001C:0x4D000000
// PON_FIXTURE layerkf: poke=0x4D000000:0 poke=0x4D000004:0x4D100000 poke=0x4D000008:0 poke=0x4D000010:1
// PON_FIXTURE layerkf: poke=0x4D100000:0 poke=0x4D100004:0 poke=0x4D100008:0x4D000000 poke=0x4D100010:5
// PON_FIXTURE layerkf: poke=0x4D000014:0x4C000000 poke=0x4D100014:0x4C100000 poke=0x4C000000:1 poke=0x4C100000:{5|2}
// PON_TEST: conv=thiscall args={0|0x4E000014} ret=ptr use=layerkf poke=0x4F00015C:0x4E000014
// PON_TEST: poke=0x4F000108:{0|1|3|7}
PON_FUNC(0x00140927) LouieKeyframe* LouieLayerGroup::GetCurrentKeyframe(LouieLayer* layer) {
    s32 frame = m_loaded == 0 ? 1 : m_loaded;
    if (layer == NULL)
        layer = m_firstLayer;
    LouieTextIter found;
    found.m_node = NULL;
    found.m_tree = layer;
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = layer;
    found.Begin();
    it.Begin();
    if (it.m_node == NULL)
        return NULL;
    SUTreeNode* node = found.m_node;
    do {
        if (((LouieKeyframeTree::Node*)it.m_node)->m_data->m_index > frame)
            break;
        node = it.m_node;
        it.Next(0);
    } while (it.m_node != NULL);
    return ((LouieKeyframeTree::Node*)node)->m_data;
}

// PON_TEST: conv=thiscall ret=void use=embedders
PON_FUNC(0x0014099D) void LouieLayerGroup::CopyContextToObjects() {
    LkCopyContextToObjectsBody(this);
}

// The largest index of any layer's last keyframe (at least 1).
// PON_TEST: conv=thiscall ret=int use=layerkf poke=0x4F000144:{0x4E000000|0x4E000000|0} execute=0x0013FF94
PON_FUNC(0x001409C6) s32 LouieLayerGroup::GetLastFrame() {
    LouieTextIter it;
    it.m_tree = &m_layers;
    it.m_node = NULL;
    s32 last = -1;
    it.Begin();
    if (it.m_node != NULL) {
        do {
            LouieTextIter end;
            end.m_node = NULL;
            end.m_tree = &((LouieTree<LouieLayer>::Node*)it.m_node)->m_data;
            end.Last();
            s32 index = ((LouieKeyframeTree::Node*)end.m_node)->m_data->m_index;
            if (index > last)
                last = index;
            it.Next(0);
        } while (it.m_node != NULL);
        if (last >= 1)
            return last;
    }
    return 1;
}

// The keyframe the timeline's time has reached (not past the last one).
// PON_TEST: conv=thiscall args=0x40100100,float ret=int stub=0x001409C6:{1|3|7|0x7FFFFFFF}
// PON_TEST: poke=0x4F000100:{0|33|100|1000|0xFFFFFFFF}
PON_FUNC(0x00140A26) s32 LouieLayerGroup::GetFrameAtTime(s32* lastFrame, f32 msPerFrame) {
    s32 frame = (s32)((f32)m_time / msPerFrame + 1.0f);
    s32 last = GetLastFrame();
    *lastFrame = last;
    if (last <= frame)
        return last;
    return frame;
}

// Sends a message to the group: every layer's current keyframe runs the commands of its
// handler for the message (only while Louie is enabled in the debug settings and, unless
// forced, while the file is active). The file's current group is this one meanwhile.
// PON_TEST: conv=thiscall args={3|4},{0|1} ret=void use=layerkf poke=0x4F000144:{0x4E000000|0x4E000000|0}
// PON_TEST: poke=0x002EF594:0x40800000 poke=0x408002E8:{1|1|1|0} stub=0x0013FCA6:{0|1|0x100}
// PON_TEST: poke=0x4F000128:0x40900000 poke=0x409001EC:0x40A00000 stub=0x00140927:{0x40B00000|0x40C00000}
// PON_TEST: poke=0x40B00054:{0x40B10000|0} poke=0x40B10000:4 poke=0x40B10028:0 poke=0x40C00054:0x40C10000
// PON_TEST: poke=0x40C10000:3 poke=0x40C10028:0x40C20000 poke=0x40C20000:4 poke=0x40C20028:0
PON_FUNC(0x00140A52) void LouieLayerGroup::SendEvent_00140A52(s32 event, s32 force) {
    if (g_debugSettings->m_2E8 == 0)
        return;
    if (force == 0 && !IsOwnerActive())
        return;
    LouieLayerGroup** current = &m_owner->m_currentGroup;
    LouieLayerGroup* saved = *current;
    *current = this;
    BOOL handled = FALSE;
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_layers;
    it.Begin();
    if (it.m_node != NULL) {
        do {
            LouieKeyframe* keyframe = GetCurrentKeyframe(&((LouieTree<LouieLayer>::Node*)it.m_node)->m_data);
            for (LouieMessageHandlerList::Node* node = keyframe->m_handlers.m_head; node != NULL;
                 node = node->m_next) {
                if (node->m_data.m_messageId == event) {
                    handled = TRUE;
                    keyframe->RunCommands(this, &node->m_data.m_commands, 0);
                    break;
                }
            }
            it.Next(0);
        } while (it.m_node != NULL);
        if (handled)
            CopyContextToObjects();
    }
    m_owner->m_currentGroup = saved;
}

// ==== the hook dispatcher =======================================================================

// Calls the hook the command names (by its position in the hook list 0x0030F8F4; the hook's
// own id selects the function). Ids 43-48 and those above 72 do nothing.
// PON_TEST: conv=thiscall args=0x40100100 ret=void seeds=512 stub=0x001406CF:{0x40200100}
// PON_TEST: poke=0x40200104:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32|33|34|35|36|37|38|39|40|41|42|43|44|45|46|47|48|49|50|51|52|53|54|55|56|57|58|59|60|61|62|63|64|65|66|67|68|69|70|71|72|73|0xFFFFFFFF}
// PON_TEST: poke=0x002EFB4C:0x40300000 poke=0x4030000C:0x40400000 poke=0x002EEC5C:0x40500000
// PON_TEST: stub=0x0003B68E:{0|1} stub=0x001396D9:{0x40600100} poke=0x40600100:{0|1|1|1|2}
// PON_TEST: poke=0x40100130:{0x3F800000|0x40000000} poke=0x40100134:{0x40400000|0} poke=0x40100138:{0x3E800000|0x41000000}
// PON_TEST: poke=0x4010013C:{0x3F000000|0x42000000}
PON_FUNC(0x00140B07) void LouieKeyframeCommandCallHook::CallHook(LouieFile* file) {
    LouieHook* hook = &g_louieHooks.GetAt(m_hookId)->m_data;
    switch (hook->m_id) {
    case 0:
        g_lkManager_002EFB4C->m_pauseMenu->RestartLevel();
        break;
    case 1:
        g_lkManager_002EFB4C->LoadSave()->ShowDashboardPrompt(hook, file);
        break;
    case 2:
        LouieHook_ReloadLevel(hook, file);
        break;
    case 3:
        LouieHook_LoadFrontEnd(hook, file);
        break;
    case 4:
        LouieHook_GetFileCount(hook, file);
        break;
    case 5:
        g_lkManager_002EFB4C->LoadSave()->Hook_MemCardBoot(hook, file);
        break;
    case 6:
        g_lkManager_002EFB4C->LoadSave()->ShowNoSpace(hook, file);
        break;
    case 7:
        LouieKeyframe_EmptyHook_00023ECD(hook, file);
        break;
    case 8:
        g_lkManager_002EFB4C->LoadSave()->Hook_LoadCheck(hook, file);
        break;
    case 9:
        g_lkManager_002EFB4C->OnPauseHook(hook, file);
        break;
    case 10:
        LouieHook_WeaponHint(hook, file);
        break;
    case 11:
        LouieHook_CurrentWeaponSlot(hook, file);
        break;
    case 12:
        file->SendEvent(hook->m_returnMessage, 0);
        break;
    case 13:
        LouieHook_LoadChapter(hook, file);
        break;
    case 14:
        LouieHook_SetInventoryFlag31(hook, file);
        break;
    case 15: {
        LouieBounds bounds = file->m_bounds;
        LouieHook_ReticlePosition(hook, file, bounds.m_y1 - bounds.m_y0, bounds.m_x1 - bounds.m_x0);
        break;
    }
    case 16:
        LouieHook_CountChapters(hook, file);
        break;
    case 17:
        ((LkWeaponSelector*)file)->SetIconHook(hook->m_returnVariableId);
        break;
    case 18:
        *(s32*)(g_lkViewport_002EEC5C + 0x4C0) = 0;
        break;
    case 19:
        if (LoadSave_IsEnabled())
            g_lkManager_002EFB4C->m_630 |= 1;
        break;
    case 20:
        LouieHook_StartNewGame(hook, file);
        break;
    case 21:
    case 22:
    case 23:
    case 24:
        LouieHooksGetWeaponStatus(hook, file);
        break;
    case 25:
        LouieHook_ShowGoals(hook, file);
        break;
    case 26:
        LouieKeyframe_EmptyHook_00023ECD(hook, file);
        break;
    case 27:
        LouieHook_ScrollGoals(hook, file);
        break;
    case 28:
        LouieHook_ClearValue(hook, file);
        break;
    case 29:
        LouieHook_MoveChoice(hook, file);
        break;
    case 30:
    case 31:
        LouieHook_Pause(hook, file, hook->m_id == 30);
        break;
    case 32:
    case 33:
        LouieHook_PauseFrame(hook, file, hook->m_id == 32);
        break;
    case 34:
        LouieHook_SelectChoice(hook, file);
        break;
    case 35:
        if (*file->GetHookValue(hook->m_returnVariableId) == 1)
            siLockPlayerController_Xbox();
        else
            Louie_UnlockPlayerController_001560CE();
        break;
    case 36:
        g_lkManager_002EFB4C->LoadSave()->FillSlotNames(file);
        break;
    case 37:
        g_lkManager_002EFB4C->LoadSave()->SetGameSlotFromHook(hook, file);
        break;
    case 38:
        g_lkManager_002EFB4C->LoadSave()->Hook_LoadGame(hook, file);
        break;
    case 39:
        Options_HandleHook_000F99A3(hook, file);
        break;
    case 40:
        LouieHook_SaveSlotState_0013F1E6(hook, file);
        break;
    case 41:
        LouieHook_SetManagerFlag_0013F281(hook, file);
        break;
    case 42:
        *file->GetHookValue(hook->m_returnVariableId) = g_lkLanguage_002EF59C;
        break;
    case 49:
        LouieHook_CountPlayedChapters(hook, file);
        break;
    case 50:
        LouieHook_NextOption(hook, file);
        break;
    case 51:
        LouieHook_PrevOption(hook, file);
        break;
    case 52:
        LouieHook_SaveOptions(hook, file);
        break;
    case 53:
        LouieHook_OptionText(hook, file);
        break;
    case 54:
        LouieHook_BackupOptions(hook, file);
        break;
    case 55:
        LouieHook_RestoreOptions(hook, file);
        break;
    case 56:
        LouieHook_GetPlayerFlag(hook, file);
        break;
    case 57:
        LouieHook_GetFlagCDC(hook, file);
        break;
    case 58:
        LouieHook_TogglePlayerFlag(hook, file);
        break;
    case 59:
        LouieHook_GetFlag4D8To4(hook, file);
        break;
    case 60:
    case 61:
    case 64:
        LouieHook_GetFlag4D8To2(hook, file);
        break;
    case 62:
        LouieHook_GetConfigType(hook, file);
        break;
    case 63:
        LouieHook_GetTwo(hook, file);
        break;
    case 65:
        LouieHook_SetLanguage(hook, file);
        break;
    case 66:
        LouieHook_ResetMoviePlayer(hook, file);
        break;
    case 67:
        LouieHook_MaterialsCommand(hook, file);
        break;
    case 68:
        LouieHook_IsChapterPlayed(hook, file);
        break;
    case 69:
        LouieHook_IsSpecialLevel(hook, file);
        break;
    case 70:
        LouieHook_GetFlag4D8To0(hook, file);
        break;
    case 71:
        LouieHook_SetFlag942(hook, file);
        break;
    case 72:
        LouieHook_TakeFlag942(hook, file);
        break;
    }
}

// ==== commands (3/3) ============================================================================

// Jumps to a keyframe of the target group (this file's own for id -1; any other becomes the
// file's pending group): by label (looked up once), by int variable, the next or previous
// keyframe, else the stored index. An empty label only warns and jumps to keyframe 1.
// PON_TEST: conv=thiscall args=0x40100100 ret=void stub=0x001391C7:{0|0x40200100|0x40200100}
// PON_TEST: poke=0x4F000114:{0xFFFFFFFF|3} poke=0x4F000108:{1|1|2|3|4|5} poke=0x4F000118:{0|0|1}
// PON_TEST: stub=0x001175DE:{0|1} stub=0x001396D9:{0x40300100} poke=0x40300100:{7|0} poke=0x40200108:{1|4}
PON_FUNC(0x00141059) void LouieKeyframeCommandGoto::Run(LouieFile* file) {
    s32 id = m_groupId;
    LouieLayerGroup* group = file->FindLayerGroup(id);
    if (group == NULL)
        return;
    if (id != -1)
        file->m_pendingGroup = group;
    s32 frame = 1;
    switch (m_commandType) {
    case 1:
        if (m_labelResolved == 0) {
            if (!m_label.Str()->IsEmpty()) {
                frame = group->FindFrameLabel(m_label.Str());
                m_frame = frame;
                m_labelResolved = 1;
            } else {
                RimTrace("Warning:  Goto command called w/ empty frame label!\n");
            }
            break;
        }
        frame = m_frame;
        break;
    case 2:
        frame = *file->GetHookValue(m_varId);
        break;
    case 3:
        frame = group->m_loaded + 1;
        break;
    case 4:
        frame = group->m_loaded - 1;
        break;
    default:
        frame = m_frame;
        break;
    }
    group->GotoFrame(frame);
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,int ret=void stub=0x000F9233:{0x40200100}
PON_FUNC(0x001410F4) void LouieKeyframeCommandSetVariableObjectString::Execute(LouieKeyframe*, LouieFile* file,
                                                                               LouieLayerGroup*, LouieCommandList*,
                                                                               s32) {
    *file->m_stringVars.GetAt(m_varId)->m_data.m_value.Str() = *m_value.Str();
}

// Sets the position from float variables (SetX / SetY: one variable; Set Position: three in a
// row), then moves the object.
// PON_TEST: conv=thiscall args=0x40000100,0x40100100 ret=void poke=0x4F00011C:{0xFFFFFFFF|3|4}
// PON_TEST: poke=0x4F000104:{0xE|0xF|0x10|0x11} stub=0x000F9233:{0|0x40200100|0x40300100|0x40400100}
// PON_TEST: poke=0x40200104:0x3F800000 poke=0x40300104:0x40000000 poke=0x40400104:0xC0400000
PON_FUNC(0x00141117) void LouieKeyframeCommandSetPosition::ApplyVariables(LouieKeyframeObject* object, LouieFile* file) {
    s32 id = m_varId;
    if (id < 0)
        return;
    LouieFloatVariableList* vars = &file->m_floatVars;
    LouieFloatVariableList::Node* var = vars->GetAt(id);
    if (var == NULL)
        return;
    f32 x = m_pos[0];
    f32 y = m_pos[1];
    f32 z = m_pos[2];
    s32 type = m_type;
    if (type == 0xE) {
        x = var->m_data.m_value;
    } else if (type == 0xF) {
        y = var->m_data.m_value;
    } else if (type == 0x10) {
        x = var->m_data.m_value;
        y = vars->GetAt(id + 1)->m_data.m_value;
        z = vars->GetAt(id + 2)->m_data.m_value;
    }
    m_pos[0] = x;
    m_pos[1] = y;
    m_pos[2] = z;
    Apply(object);
}

// The material named by a string variable: its path and id (FALSE when no material of the
// file's list has that path).
// PON_TEST: conv=thiscall args=0x40100100,0x40200100,0x40300100 ret=int poke=0x4F000118:{0xFFFFFFFF|2}
// PON_TEST: stub=0x000F9233:{0|0x40400100|0x40400100} use=iter poke=0x40100164:{0|0x4E000000}
// PON_TEST: poke=0x4E000000:0 poke=0x4E000004:0x4E100000 poke=0x4E000008:0 poke=0x4E100000:0 poke=0x4E100004:0
// PON_TEST: poke=0x4E100008:0x4E000000 stub=0x001FA580:{1|0|1} stub=0x0013890E:{0x40500100}
PON_FUNC(0x001411E0) BOOL LouieKeyframeCommandChangeMaterial::FindMaterial(LouieFile* file, SUString* path, s32* crc) {
    if (m_stringVarId < 0)
        return FALSE;
    LouieStringVariableList::Node* var = file->m_stringVars.GetAt(m_stringVarId);
    if (var == NULL)
        return FALSE;
    LouieFileString wanted;
    LouieFileString name;
    wanted.Str()->Format("%s", var->m_data.m_value.Str()->GetBuffer(0));
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &file->m_materialList;
    it.Begin();
    for (SUTreeNode* node = it.m_node; node != NULL; node = it.m_node) {
        CLouieResourceElement* element = &((LouieMaterialListTree::Node*)node)->m_data;
        name.Str()->Format("%s", element->GetPath()->GetBuffer(0));
        char* b = wanted.Str()->GetBuffer(0);
        char* a = name.Str()->GetBuffer(0);
        if (strcmp(a, b) == 0) {
            *path = *element->GetPath();
            *crc = element->m_id;
            return TRUE;
        }
        it.Next(0);
    }
    return FALSE;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,int ret=void stub=0x000F9233:{0x40200100}
PON_FUNC(0x0014130B) void LouieKeyframeCommandSetVariableObjectInt::Execute(LouieKeyframe*, LouieFile* file,
                                                                            LouieLayerGroup*, LouieCommandList*, s32) {
    file->m_intVars.GetAt(m_varId)->m_data.m_value = m_value;
}

// Deletes a blit, text or line render object (a quad's is kept: it leaks).
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x40100100} poke=0x40100114:{1|2|3|4|5}
PON_FUNC(0x0014132A) void LouieKeyframeObject::DeleteObject() {
    LouieRenderObject* o = m_object;
    if (o == NULL)
        return;
    switch (o->m_type) {
    case 2:
        LouieRenderObjectBlit_Destruct(o);
        break;
    case 3:
        LouieRenderObject_Destruct(o);
        break;
    case 4:
        LouieRenderObjectBlit_Destruct(o);
        break;
    default:
        return;
    }
    operator delete(o);
}

// PON_TEST: conv=thiscall args=0x40100100 ret=void poke=0x4F000104:0x40200100 deref=0x0013FC09:0:16
PON_FUNC(0x00141361) void LouieKeyframeObject::ExtendBounds(LouieBounds* bounds) {
    LouieRenderObject* o = m_object;
    f32 x = o->m_position[0];
    f32 y = o->m_position[1];
    f32 w = o->m_size[0];
    f32 h = o->m_size[1];
    LouieBounds b;
    b.m_x0 = x;
    b.m_y0 = y;
    b.m_y1 = y + h;
    b.m_x1 = x + w;
    bounds->Union(&b);
}

// "timelines": the embedded-timeline tree (+0x9C, root +0xA4) with the nodes 0x4E000000 /
// 0x4E100000 (payloads at +0x14: the groups 0x4C000000 / 0x4C100000).
// PON_FIXTURE timelines: use=iter poke=0x4F0001A4:{0x4E000000|0x4E000000|0}
// PON_FIXTURE timelines: poke=0x4E000000:0 poke=0x4E000004:0x4E100000 poke=0x4E000008:0 poke=0x4E000010:3
// PON_FIXTURE timelines: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100008:0x4E000000 poke=0x4E100010:9
// PON_FIXTURE timelines: poke=0x4E000014:0x4C000000 poke=0x4E100014:0x4C100000
// PON_TEST: conv=thiscall args={0x4C000000|0x4C100000|0x4C200000} ret=int use=timelines
PON_FUNC(0x001413AA) BOOL LouieLayerGroup::HasTimeline(LouieLayerGroup* group) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_timelines;
    it.Begin();
    while (it.m_node != NULL) {
        if (((LouieTimelineTree::Node*)it.m_node)->m_data == group)
            return TRUE;
        it.Next(0);
    }
    return FALSE;
}

// Restarts the embedded timelines reachable by the direction keys: the first at keyframe 2
// (it has the focus: the current tab becomes 0), the others at keyframe 1.
// PON_TEST: conv=thiscall ret=void use=timelines poke=0x4F000128:0x40100100 poke=0x40100358:{0|1|1}
// PON_TEST: stub=0x000A8DC3:{0|2|2} poke=0x4F000198:{5|0xFFFFFFFF}
PON_FUNC(0x001413EC) void LouieLayerGroup::Activate_001413EC() {
    if (m_owner->m_hasDirections == 0)
        return;
    if (m_timelines.GetTotalCount() <= 0)
        return;
    m_tab = -1;
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_timelines;
    it.Begin();
    while (it.m_node != NULL) {
        s32 frame;
        if (m_tab == -1) {
            m_tab = 0;
            frame = 2;
        } else {
            frame = 1;
        }
        ((LouieTimelineTree::Node*)it.m_node)->m_data->GotoFrame(frame);
        it.Next(0);
    }
}

// Walks the objects and does nothing with them (the loop body is empty in this build).
// PON_TEST: conv=thiscall ret=void use=iter poke=0x4F000134:{0|0x4E000000} poke=0x4E000000:0
// PON_TEST: poke=0x4E000004:0 poke=0x4E000008:0
PON_FUNC(0x0014145D) void LouieKeyframe::VisitObjects() {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_objects;
    it.Begin();
    while (it.m_node != NULL)
        it.Next(0);
}

// The union of the objects' boxes (each object's box is first unioned with an empty one).
// PON_TEST: conv=thiscall args=0x40100100 ret=void use=iter poke=0x4F000134:{0|0x4E000000}
// PON_TEST: poke=0x4E000000:0 poke=0x4E000004:0 poke=0x4E000008:0 deref=0x0013FC09:0:16
PON_FUNC(0x00141488) void LouieKeyframe::GetBounds(LouieBounds* bounds) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_objects;
    it.Begin();
    while (it.m_node != NULL) {
        LouieBounds b;
        b.m_y0 = 1000.0f;
        b.m_y1 = 0.0f;
        b.m_x1 = 0.0f;
        b.m_x0 = 1000.0f;
        ((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.ExtendBounds(&b);
        bounds->Union(&b);
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall args={3|9|4} ret=ptr use=iter poke=0x4F000134:{0|0x4E000000|0x4E000000}
// PON_TEST: poke=0x4E000000:0 poke=0x4E000004:0x4E100000 poke=0x4E000008:0 poke=0x4E000014:3
// PON_TEST: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100008:0x4E000000 poke=0x4E100014:9
PON_FUNC(0x001414F0) LouieKeyframeObject* LouieKeyframe::FindObject(s32 id) {
    LouieTextIter it;
    it.m_tree = &m_objects;
    it.m_node = NULL;
    it.Begin();
    while (it.m_node != NULL) {
        if (((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.m_id == id)
            return &((LouieKeyframeObjectTree::Node*)it.m_node)->m_data;
        it.Next(0);
    }
    return NULL;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0014152F) void LouieKeyframeCommandCallMessage::Send(LouieLayerGroup* group) {
    group->SendEvent_00140A52(m_messageId, 0);
}

// A random number in [StartRange, EndRange] into an int variable (an empty range gives
// 0..99 + StartRange; 1..5 draws from the shuffled deck, without repeats).
// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,int ret=void stub=0x000F9233:{0x40200100}
// PON_TEST: poke=0x4F00010C:{1|1|0|3|7} poke=0x4F000110:{5|4|2|1|7} stub=0x001F9A11:{0|7|0x7FFF|123}
PON_FUNC(0x00141540) void LouieKeyframeCommandRandomNumber::Execute(LouieKeyframe*, LouieFile* file,
                                                                    LouieLayerGroup*, LouieCommandList*, s32) {
    s32 start = m_start;
    s32 range = m_end - start + 1;
    if (range <= 0)
        range = 100;
    s32 value;
    if (start == 1 && range == 5)
        value = Louie_DrawRandomCard();
    else
        value = rand() % range + m_start;
    file->m_intVars.GetAt(m_varId)->m_data.m_value = value;
}

// The colour from an int variable, then Apply.
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=void stub=0x000F9233:{0x40200100}
PON_FUNC(0x00141590) void LouieKeyframeCommandSetAlpha::ApplyVariable(LouieKeyframeObject* object, LouieFile* file) {
    m_colour = file->m_intVars.GetAt(m_varId)->m_data.m_value;
    Apply(object);
}

// The out-of-line copy of the inline ~LouieTree (a jump to Clear).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0 poke=0x4F000114:0
PON_FUNC(0x001415BA) void __thiscall LouieKeyframeTree_Destruct(LouieKeyframeTree* self) {
    self->~LouieKeyframeTree();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000104:0 poke=0x4F00011C:0
PON_FUNC(0x001415BF) LouieMessageHandler::~LouieMessageHandler() {}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x001415C7) void LouieKeyframeObjectTree::AllocNodes(Node** out, s32 count) {
    Node* nodes = (Node*)operator new(count * sizeof(Node), SUTREE_FILE, 950);
    if (nodes != NULL)
        VectorConstructorIterator_00011087(nodes, sizeof(Node), count, (void*)LouieKeyframeObjectNode_Construct);
    else
        nodes = NULL;
    *out = nodes;
    for (s32 i = 0; i < count; i++) {
        if (i == count - 1)
            nodes[i].m_link.right = NULL;
        else
            nodes[i].m_link.right = &nodes[i + 1].m_link;
        if (i == 0)
            nodes[i].m_link.parent = NULL;
        else
            nodes[i].m_link.parent = &nodes[i - 1].m_link;
    }
    m_capacity += count;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0 poke=0x4F000114:0
PON_FUNC(0x00141660) LouieLayer::~LouieLayer() {}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x00141695) void LouieKeyframeTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x00141729) void LouieTimelineTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args={0|2|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x001417BD) void LouieCommandListBase::AddBlock(s32 count) {
    LkListAddBlockBody(this, count, LouieCommandList_InitBlock);
}

// PON_TEST: conv=thiscall args={0|2|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x00141858) void LouieEmbedderList::AddBlock(s32 count) {
    LkListAddBlockBody(this, count, LouieEmbedderList_InitBlock);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x00140804:{0x40400000}
template <> PON_FUNC(0x001418F3) LouieFrameLabel* LouieFrameLabelList::AddTail(const char* name) {
    return AddTailBody(name);
}

// Deletes the render object of the object with an id and removes its node (a missing id
// is not checked).
// PON_TEST: conv=thiscall args=int ret=void out=0x000F7E2F:0:{0x4E000000} out=0x000F7E2F:0@4:{0x4F000100}
PON_FUNC(0x0014191B) void __thiscall LouieObjectTree_RemoveObject(LouieObjectTree* tree, s32 id) {
    LouieTextIter it;
    tree->Find(&it, id);
    ((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.DeleteObject();
    it.Remove();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00141943) LouieObjectTree::LouieObjectTree() {}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014195D) LouieCommandList::LouieCommandList() {}

// Deletes every command (virtual deleting destructors) and empties the list.
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x40500000|0x40500000} poke=0x40500000:{0x40600000|0}
// PON_TEST: poke=0x40500008:{0|0x40500010} poke=0x40500010:0x40600100 poke=0x40500018:0
// PON_TEST: poke=0x40600000:0x002A8E48 poke=0x40600100:0x002A8E48
PON_FUNC(0x00141970) void LouieCommandList::DeleteAll() {
    Node* node = m_head;
    while (node != NULL) {
        if (node->m_data != NULL)
            delete node->m_data;
        Node* current = node;
        node = node->m_next;
        RemoveNode(current);
    }
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,int ret=void
PON_FUNC(0x0014199A) void LouieKeyframeCommandIntConditional::Execute(LouieKeyframe* keyframe, LouieFile* file,
                                                                      LouieLayerGroup* group, LouieCommandList*, s32) {
    Run(keyframe, file, group);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001419AE) LouieLayer::LouieLayer() {
    m_flags = 1;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001419F4) LouieKeyframeCommandIntConditional::~LouieKeyframeCommandIntConditional() {
    m_true.DeleteAll();
    m_false.DeleteAll();
}

// Ends a pass through the timeline: a restart (`restart`) rewinds the time and keeps the file
// playing (+0x1E4 = 2); otherwise the file's state becomes 1; the keyframe is reset to 0 at
// the last keyframe or on a restart. Objects embedding the timeline get its state.
// PON_TEST: conv=thiscall args={0|1} ret=void poke=0x4F000128:0x40100100 poke=0x4F00015C:0x40200100
// PON_TEST: poke=0x4F000108:{1|5} execute=0x0013FF94 poke=0x40200108:0x4D000000 poke=0x4D000004:{0|0x4D100000}
// PON_TEST: poke=0x4D100004:0 poke=0x4D000014:0x4C000000 poke=0x4D100014:0x4C100000 poke=0x4C000000:1 poke=0x4C100000:5
PON_FUNC(0x00141A5F) void LouieLayerGroup::Finish(s32 restart) {
    if (restart != 0) {
        m_owner->m_currentGroup = this;
        m_time = 0;
    }
    LouieTextIter last;
    last.m_node = NULL;
    last.m_tree = m_firstLayer;
    last.Last();
    if (((LouieKeyframeTree::Node*)last.m_node)->m_data->m_index == m_loaded || restart != 0) {
        m_loaded = 0;
        if (restart != 0) {
            m_owner->m_1E4 = 2;
            CopyContextToObjects();
            return;
        }
    }
    m_owner->m_1E4 = 1;
    CopyContextToObjects();
}

// Advances the timeline by one frame (33 ms; 30 keyframes per second): a stopped timeline
// only takes a pending jump and re-enters its keyframe; otherwise the time selects the
// keyframe (a pending jump wins), and the pass ends at the last keyframe.
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0xFFFFFFFF|0|66|0xFFFFFFF0} poke=0x4F000118:{0|0|1}
// PON_TEST: poke=0x4F00011C:{0xFFFFFFFF|3|0} poke=0x4F000108:{0|1|3} stub=0x00140A26:{1|2|3|5}
// PON_TEST: out=0x00140A26:0:{1|3|9} poke=0x4F000128:0x40100100 poke=0x401002E4:{2|1}
PON_FUNC(0x00141ACE) void LouieLayerGroup::Update_00141ACE() {
    m_20 = 1;
    if (m_time < 0)
        m_time = -1;
    if (m_stopped != 0) {
        s32 frame = m_gotoFrame;
        if (frame > 0) {
            m_gotoFrame = -1;
            m_loaded = frame;
        }
        EnterFrame(1);
        return;
    }
    s32 time;
    if (m_time < 0)
        time = (s32)((f32)(m_gotoFrame - 1) * 0x1.0aaaaap+5f + 1.0f);
    else
        time = m_time + 0x21;
    m_time = time;
    s32 lastFrame;
    s32 frame = GetFrameAtTime(&lastFrame, 0x1.0aaaaap+5f);
    if (m_gotoFrame > 0) {
        frame = m_gotoFrame;
        if (frame == m_loaded)
            m_loaded = 0;
        m_gotoFrame = -1;
    }
    if (frame != m_loaded)
        SetFrame(frame);
    if (m_stopped == 0 && m_gotoFrame == -1 && lastFrame <= frame) {
        s32 state = m_owner->m_1E4;
        m_stopped = 0;
        if (state == 2)
            Finish(1);
    }
}

// PON_TEST: conv=thiscall args=0x40100100,0x40200100,float,0x40300100 ret=void
// PON_TEST: out=0x000F7E2F:0:{0|0x4E000000|0x4E000000} poke=0x4E000018:0x40500100 poke=0x40100104:0x40400100
// PON_TEST: execute=0x0013EF94,0x0013EFB6 stub=0x00145F36:{0} out=0x00145F36:0:{0x3F800000|0}
// PON_TEST: out=0x00145F36:3:{0x3F000000|0x40000000} poke=0x40300114:{3|2} poke=0x40400194:0x3F800000
// PON_TEST: poke=0x40500194:0x40000000
PON_FUNC(0x00141B97) void LouieLayerGroup::Tween(LouieKeyframeObject* from, LouieKeyframe* next, f32 t,
                                                 LouieRenderObject* out) {
    LouieTextIter it;
    next->m_objects.Find(&it, from->m_id);
    SUTreeNode* node = it.m_node;
    if (node == NULL)
        return;
    LouieRenderObject* a = from->m_object;
    f32 ax, ay, az, aw, ah, ad, a0, a1, a2, a3;
    a->GetPosition(&ax, &ay, &az);
    a->GetSize(&aw, &ah, &ad);
    a->GetColour(&a0, &a1, &a2, &a3);
    LouieRenderObject* b = ((LouieKeyframeObjectTree::Node*)node)->m_data.m_object;
    f32 bx, by, bz, bw, bh, bd, b0, b1, b2, b3;
    b->GetPosition(&bx, &by, &bz);
    b->GetSize(&bw, &bh, &bd);
    b->GetColour(&b0, &b1, &b2, &b3);
    out->m_position[0] = (bx - ax) * t + ax;
    out->m_position[1] = (by - ay) * t + ay;
    out->m_position[2] = az;
    out->m_size[0] = (bw - aw) * t + aw;
    out->m_size[1] = (bh - ah) * t + ah;
    out->m_size[2] = ad;
    out->SetBaseColour((b0 - a0) * t + a0, (b1 - a1) * t + a1, (b2 - a2) * t + a2, (b3 - a3) * t + a3);
    if (out->m_type == 3) {
        ((LouieRenderObjectText*)out)->m_textSize =
            (1.0f - t) * ((LouieRenderObjectText*)from->m_object)->m_textSize +
            ((LouieRenderObjectText*)((LouieKeyframeObjectTree::Node*)node)->m_data.m_object)->m_textSize * t;
    }
}

// Draws the timeline: for every layer's current keyframe (visible layers: flag 1) each object
// is copied into a local blit or text object (other types reuse the previous copy: the first
// object must be a blit or text), tweened towards the next keyframe when the keyframe tweens
// (by keyframe while the file's state is 0, else by time), then added to the viewport, or
// drawn through its embedded timeline placed in the copy (with this group's own object).
// A tween on a layer's last keyframe is dropped with a warning.
// "render": layer node 0x4E000000 (flags at +0x48, keyframe tree root +0x1C), keyframe
// 0x4C000000 (tween +0x28, objects root +0x34) with the object nodes 0x4B000000 (render object
// +0x18: a blit, embedded timeline +0x34) and 0x4B100000 (a text).
// PON_FIXTURE render: use=iter poke=0x4F000144:{0x4E000000|0x4E000000|0} poke=0x4E000000:0 poke=0x4E000004:0
// PON_FIXTURE render: poke=0x4E000008:0 poke=0x4E000048:{1|1|0} stub=0x00140927:{0x4C000000}
// PON_FIXTURE render: poke=0x4C000000:2 poke=0x4C000028:{0|1|1} poke=0x4C000034:0x4B000000
// PON_FIXTURE render: poke=0x4B000000:0 poke=0x4B000004:0x4B100000 poke=0x4B000008:0 poke=0x4B000018:0x4A000000
// PON_FIXTURE render: poke=0x4B100000:0 poke=0x4B100004:0 poke=0x4B100008:0x4B000000 poke=0x4B100018:0x4A100000
// PON_FIXTURE render: poke=0x4B000034:{0|0x49000000} poke=0x4B100034:0 poke=0x49000044:0
// PON_FIXTURE render: poke=0x4A000014:2 poke=0x4A100014:{3|4} execute=0x00146E70,0x00146EB6
// PON_FIXTURE render: out=0x000F7E2F:0:{0x4D000000} out=0x000F7E2F:0@4:{0x4E000014}
// PON_FIXTURE render: poke=0x4D000004:{0x4D100000|0} poke=0x4D100004:0 poke=0x4D100014:0x4C100000 poke=0x4C100000:{4|2}
// PON_FIXTURE render: poke=0x4F000128:0x40100100 poke=0x401002E4:{0|1|2} poke=0x4F000108:{2|3} poke=0x4F00010C:{30|25}
// PON_FIXTURE render: poke=0x4F000100:{0xFFFFFFFF|66|100}
// PON_TEST: conv=thiscall args=0x40200100,{0|0x40300100} ret=void use=render seeds=128
PON_FUNC(0x00141D69) void LouieLayerGroup::Render(LouieViewport* viewport, LouieRenderObject* parent) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_layers;
    u32 blitStorage[sizeof(LouieRenderObjectBlit) / 4];
    u32 textStorage[sizeof(LouieRenderObjectText) / 4];
    LouieRenderObjectBlit* blit = new (blitStorage) LouieRenderObjectBlit;
    LouieRenderObjectText* text = new (textStorage) LouieRenderObjectText;
    LouieRenderObject* copy;
    it.Begin();
    if (it.m_node != NULL) {
        do {
            LouieLayer* layer = &((LouieTree<LouieLayer>::Node*)it.m_node)->m_data;
            LouieKeyframe* keyframe = GetCurrentKeyframe(layer);
            LouieTextIter next;
            next.m_node = NULL;
            if (keyframe->m_tween != 0) {
                LouieTextIter found;
                LouieTextIter* f = layer->m_keyframes.Find(&found, keyframe->m_index);
                next.m_node = f->m_node;
                next.m_tree = f->m_tree;
                next.Next(0);
                if (next.m_node == NULL) {
                    RimTrace("Warning:  Tween placed on last keyframe of layer!  Ignoring tween.\n");
                    keyframe->m_tween = 0;
                }
            }
            if (layer == NULL || (layer->m_flags & 1)) {
                LouieTextIter objects;
                objects.m_node = NULL;
                objects.m_tree = &keyframe->m_objects;
                objects.Begin();
                while (objects.m_node != NULL) {
                    LouieKeyframeObject* object = &((LouieKeyframeObjectTree::Node*)objects.m_node)->m_data;
                    LouieRenderObject* source = object->m_object;
                    if (source->m_type == 2)
                        copy = blit;
                    else if (source->m_type == 3)
                        copy = text;
                    copy->CopyFrom(source);
                    if (keyframe->m_tween != 0) {
                        f32 t;
                        if (m_owner->m_1E4 == 0) {
                            s32 index = keyframe->m_index;
                            LouieKeyframe* following = ((LouieKeyframeTree::Node*)next.m_node)->m_data;
                            t = (f32)(m_loaded - index) / (f32)(following->m_index - index);
                        } else {
                            s32 now = (m_loaded * 1000 - 1000) / m_fps;
                            s32 start = GetCurrentKeyframe(layer)->m_index * 1000 - 1000;
                            s32 fps = m_fps;
                            start /= fps;
                            s32 end = (((LouieKeyframeTree::Node*)next.m_node)->m_data->m_index * 1000 - 1000) / fps;
                            s32 time = m_time;
                            if (time == -1)
                                time = now;
                            else
                                time -= 1000 / m_fps;
                            t = (f32)(time - start) / (f32)(end - start);
                        }
                        if (t > 0.0f)
                            Tween(object, ((LouieKeyframeTree::Node*)next.m_node)->m_data, t, copy);
                    }
                    LouieLayerGroup* timeline = object->m_timeline;
                    if (timeline != NULL)
                        timeline->Render(viewport, PlaceObject(parent, copy));
                    else if (parent != NULL)
                        viewport->AddObject(copy, m_owner, parent, &m_bounds);
                    else
                        viewport->AddObject(copy, m_owner, NULL, NULL);
                    objects.Next(0);
                }
            }
            it.Next(0);
        } while (it.m_node != NULL);
    }
    LouieRenderObject_Destruct(text);
    LouieRenderObject_Destruct(blit);
}

// ==== command slot 0 (Execute) and helpers ======================================================

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,int ret=void poke=0x401002E4:{2|1}
PON_FUNC(0x00141FD1) void LouieKeyframeCommandCallHook::Execute(LouieKeyframe*, LouieFile* file, LouieLayerGroup*,
                                                                LouieCommandList*, s32) {
    if (file->m_1E4 == 2)
        CallHook(file);
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,{0|1} ret=void poke=0x401002E4:{2|1}
PON_FUNC(0x00141FE7) void LouieKeyframeCommandGoto::Execute(LouieKeyframe*, LouieFile* file, LouieLayerGroup*,
                                                            LouieCommandList*, s32 flag) {
    if (file->m_1E4 == 2 && flag == 0)
        Run(file);
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void stub=0x001414F0:{0|0x40300100} poke=0x4F000118:{0|1|2}
PON_FUNC(0x00142004) void LouieKeyframeCommandSetPosition::Run(LouieKeyframe* keyframe, LouieFile* file) {
    LouieKeyframeObject* object = keyframe->FindObject(m_objectId);
    if (object == NULL)
        return;
    if (m_commandType == 1)
        ApplyVariables(object, file);
    else
        Apply(object);
}

// Changes an object's material: the id comes from the material whose path a string variable
// names (type 1), an int variable (type 2) or the command; it goes into the render object's
// CRC when it has one, else into its material index.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void stub=0x001414F0:{0|0x40300100|0x40300100} poke=0x4F000114:{0|1|2|3}
// PON_TEST: stub=0x0013F785:{0|1} stub=0x001411E0:{0|1} out=0x0013F785:2:{7|9} out=0x001411E0:2:{11|13}
// PON_TEST: poke=0x40300104:0x40400100 poke=0x4040011C:{0|5}
PON_FUNC(0x00142035) void LouieKeyframeCommandChangeMaterial::Run(LouieKeyframe* keyframe, LouieFile* file) {
    LouieKeyframeObject* object = keyframe->FindObject(m_objectId);
    if (object == NULL)
        return;
    LouieFileString path;
    s32 crc;
    s32 type = m_commandType;
    BOOL found;
    if (type == 1) {
        found = FindMaterial(file, path.Str(), &crc);
    } else if (type == 2) {
        found = GetMaterialId(file, path.Str(), &crc);
    } else {
        crc = m_materialId;
        found = TRUE;
    }
    if (found) {
        LouieRenderObject* o = object->m_object;
        if (o->m_materialCrc != 0)
            o->m_materialCrc = crc;
        else
            o->m_materialIndex = crc;
    }
}

// PON_TEST: conv=thiscall args=0x40100100,ptr,ptr,ptr,int ret=void
PON_FUNC(0x001420C8) void LouieKeyframeCommandRemoveObject::Execute(LouieKeyframe* keyframe, LouieFile*,
                                                                    LouieLayerGroup*, LouieCommandList*, s32) {
    LouieObjectTree_RemoveObject(&keyframe->m_objects, m_objectId);
}

// Gives a text object its text from a string variable (type 0) or a text id from an int
// variable (type 1), then refreshes it.
// PON_TEST: conv=thiscall args=0x40100100,0x40200100,ptr,ptr,int ret=void out=0x000F7E2F:0:{0|0x4E000000|0x4E000000}
// PON_TEST: poke=0x4E000018:{0|0x40300100|0x40300100} poke=0x4F000110:{0|1|2} stub=0x000F9233:{0x40400100}
PON_FUNC(0x001420DA) void LouieKeyframeCommandSetText::Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup*,
                                                               LouieCommandList*, s32) {
    LouieTextIter it;
    keyframe->m_objects.Find(&it, m_objectId);
    if (it.m_node == NULL)
        return;
    LouieRenderObjectText* text = (LouieRenderObjectText*)((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.m_object;
    if (text == NULL)
        return;
    text->ResetPaging();
    switch (m_varType) {
    case 0:
        text->SetText(file->m_stringVars.GetAt(m_varId)->m_data.m_value.Str());
        break;
    case 1:
        text->SetTextId(file->m_intVars.GetAt(m_varId)->m_data.m_value);
        break;
    default:
        return;
    }
    text->UpdateText((s32)file);
}

// Sets an object's width / height (bounds and render object size) from float variables.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,int ret=void stub=0x001414F0:{0|0x40300100|0x40300100|0x40300100}
// PON_TEST: poke=0x40300104:{0|0x40400100|0x40400100} poke=0x4F000108:{0xFFFFFFFF|2|0xFFFFFFFF} poke=0x4F00010C:{0xFFFFFFFF|5}
// PON_TEST: execute=0x0013EFB6 stub=0x001396EE:{0x40500100|0x40600100}
PON_FUNC(0x0014215C) void LouieKeyframeCommandSetObjectSize::Execute(LouieKeyframe* keyframe, LouieFile* file,
                                                                     LouieLayerGroup*, LouieCommandList*, s32) {
    LouieKeyframeObject* object = keyframe->FindObject(m_objectId);
    if (object == NULL)
        return;
    LouieRenderObject* o = object->m_object;
    if (o == NULL)
        return;
    s32 heightId = m_heightVarId;
    if (heightId < 0 && m_widthVarId < 0)
        return;
    f32 bx = object->m_boundsX;
    f32 by = object->m_boundsY;
    f32 bz = object->m_boundsZ;
    f32 sx, sy, sz;
    o->GetSize(&sx, &sy, &sz);
    if (heightId >= 0) {
        f32 v = *file->GetFloatHookValue(heightId);
        sy = v;
        by = v;
    }
    s32 widthId = m_widthVarId;
    if (widthId >= 0) {
        f32 v = *file->GetFloatHookValue(widthId);
        sx = v;
        bx = v;
    }
    object->m_boundsX = bx;
    object->m_boundsY = by;
    object->m_boundsZ = bz;
    o = object->m_object;
    o->m_size[0] = sx;
    o->m_size[1] = sy;
    o->m_size[2] = sz;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00142241) void LouieLayerGroup::Reset() {
    m_linkCount = 0;
    g_louie_0030F974 = 0;
    m_loaded = 1;
    m_layers.ReleaseAll();
    m_stopped = 0;
}

// The union of every keyframe's box (layer by layer, keyframe by keyframe).
// "keyframes": one layer (node 0x4E000000) whose keyframe tree (root at node +0x1C) holds the
// keyframes 0x4C000000 / 0x4C100000 in the nodes 0x4D000000 / 0x4D100000.
// PON_FIXTURE keyframes: use=iter poke=0x4F000144:{0x4E000000|0x4E000000|0} poke=0x4E000000:0 poke=0x4E000004:0
// PON_FIXTURE keyframes: poke=0x4E000008:0 poke=0x4E00001C:{0x4D000000|0} poke=0x4D000000:0
// PON_FIXTURE keyframes: poke=0x4D000004:{0|0x4D100000} poke=0x4D000008:0 poke=0x4D100000:0 poke=0x4D100004:0
// PON_FIXTURE keyframes: poke=0x4D100008:0x4D000000 poke=0x4D000014:0x4C000000 poke=0x4D100014:0x4C100000
// PON_TEST: conv=thiscall args=0x40100100 ret=void use=keyframes deref=0x00141488:0:16 deref=0x0013FC09:0:16
PON_FUNC(0x00142268) void LouieLayerGroup::GetBounds(LouieBounds* out) {
    LouieTextIter layers;
    layers.m_node = NULL;
    layers.m_tree = &m_layers;
    layers.Begin();
    while (layers.m_node != NULL) {
        LouieTextIter keyframes;
        keyframes.m_node = NULL;
        keyframes.m_tree = &((LouieTree<LouieLayer>::Node*)layers.m_node)->m_data;
        keyframes.Begin();
        while (keyframes.m_node != NULL) {
            LouieBounds b;
            b.m_y0 = 1000.0f;
            b.m_y1 = 0.0f;
            b.m_x1 = 0.0f;
            b.m_x0 = 1000.0f;
            ((LouieKeyframeTree::Node*)keyframes.m_node)->m_data->GetBounds(&b);
            out->Union(&b);
            keyframes.Next(0);
        }
        layers.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001422F5) void LouieLayerGroup::UpdateBounds() {
    LouieBounds* b = &m_bounds;
    b->m_y0 = 1000.0f;
    b->m_y1 = 0.0f;
    b->m_x1 = 0.0f;
    b->m_x0 = 1000.0f;
    GetBounds(b);
}

// Moves the focus between the embedded timelines with tab orders: the event (one of the
// file's four direction messages, button map entries 16-19) selects the next tab from the
// focused group's key map (wrapping around); the old focus goes back to keyframe 1, the new
// one to keyframe 2. FALSE when the group is not the focused one or nothing changed.
// PON_TEST: conv=thiscall args={3|4|5|6|7},0x40100100 ret=bool seeds=256 poke=0x4F000198:{1|1|1|0|0xFFFFFFFF}
// PON_TEST: poke=0x40100190:{1|1|2|0xFFFFFFFF}
// PON_TEST: stub=0x001413AA:{0|1|1} poke=0x40100194:{0x01000302|0x03020100|0xFF000102|0x05050505}
// PON_TEST: poke=0x4F000128:0x40200100 poke=0x402003AC:0x00040003 poke=0x402003B0:0x00060005 stub=0x000A8DC3:{4|4|2}
// PON_TEST: out=0x000F7E2F:0:{0|0x4E000000|0x4E000000} poke=0x4E000014:{0|0x40300100|0x40300100}
PON_FUNC(0x0014231D) u8 LouieLayerGroup::ForwardEvent_0014231D(s32 event, LouieLayerGroup* group) {
    if (m_tab != group->m_tabOrder)
        return 0;
    if (!HasTimeline(group))
        return 0;
    u8* keys = (u8*)&group->m_keyMap;
    LouieFile* file = m_owner;
    s32 oldTab = m_tab;
    if (file->m_buttonMap[16] == event)
        m_tab = keys[2];
    else if (file->m_buttonMap[18] == event)
        m_tab = keys[3];
    else if (file->m_buttonMap[19] == event)
        m_tab = keys[0];
    else if (file->m_buttonMap[17] == event)
        m_tab = keys[1];
    s32 count = m_timelines.GetTotalCount();
    if (m_tab < 0)
        m_tab = count - 1;
    else if (m_tab >= count)
        m_tab = 0;
    if (oldTab == m_tab)
        return 0;
    LouieTextIter it;
    m_timelines.Find(&it, m_tab);
    if (it.m_node != NULL) {
        LouieLayerGroup* focus = ((LouieTimelineTree::Node*)it.m_node)->m_data;
        if (focus != NULL) {
            group->GotoFrame(1);
            focus->GotoFrame(2);
            return 1;
        }
    }
    m_tab = oldTab;
    return 0;
}

// Walks every keyframe of every layer (whose object walk does nothing in this build).
// PON_TEST: conv=thiscall ret=void use=keyframes
PON_FUNC(0x0014241A) void LouieLayerGroup::Stop_0014241A() {
    LouieTextIter layers;
    layers.m_node = NULL;
    layers.m_tree = &m_layers;
    layers.Begin();
    while (layers.m_node != NULL) {
        LouieTextIter keyframes;
        keyframes.m_node = NULL;
        keyframes.m_tree = &((LouieTree<LouieLayer>::Node*)layers.m_node)->m_data;
        keyframes.Begin();
        while (keyframes.m_node != NULL) {
            ((LouieKeyframeTree::Node*)keyframes.m_node)->m_data->VisitObjects();
            keyframes.Next(0);
        }
        layers.Next(0);
    }
}

// Deletes the commands (the keyframe's and its handlers') and the objects' render objects.
// The iterator's Remove runs for real (one node: the tree becomes empty).
// PON_TEST: conv=thiscall ret=void poke=0x4F000154:{0|0x40100100} poke=0x40100128:{0|0x40100200}
// PON_TEST: poke=0x40100228:0 use=iter poke=0x4F000134:{0|0x4E000000} poke=0x4E000000:0 poke=0x4E000004:0
// PON_TEST: poke=0x4E000008:0 poke=0x4E00000C:1 execute=0x001406E7
PON_FUNC(0x00142476) void LouieKeyframe::Clear() {
    m_commands.DeleteAll();
    for (LouieMessageHandlerList::Node* node = m_handlers.m_head; node != NULL; node = node->m_next)
        node->m_data.m_commands.DeleteAll();
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_objects;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.DeleteObject();
        it.Remove();
    }
}

// Plays a sound by id through the NoisePilot3 engine (FALSE for a negative id or a failure).
// PON_TEST: args={0xFFFFFFFF|0|7} ret=int poke=0x002EA6D8:0x40100100 stub=0x000CB7B3:{0|1|2} deref=0x000CB7B3:5:4
PON_FUNC(0x001424D0) BOOL Louie_PlaySound(s32 sound) {
    if (sound < 0)
        return FALSE;
    s32 handle = -1;
    NP3_EnsureSoundEngine_00022E10();
    return g_lkSoundEngine_002EA6D8->Play_000CB7B3(sound, 1, 0, 0, 0, &handle) != 0;
}

// The keyframe's sound, while its file plays.
// PON_TEST: conv=thiscall ret=int poke=0x4F000170:{0xFFFFFFFF|3} poke=0x4F000104:0x40100100 poke=0x40100124:0x40200100
// PON_TEST: poke=0x40200128:0x40300100 poke=0x403002E4:{2|1}
PON_FUNC(0x00142509) BOOL LouieKeyframe::PlaySound() {
    if (m_soundId >= 0 && m_layer->m_group->m_owner->m_1E4 == 2)
        return Louie_PlaySound(m_soundId);
    return FALSE;
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,int ret=void poke=0x401002E4:{2|1}
PON_FUNC(0x0014252D) void LouieKeyframeCommandCallMessage::Execute(LouieKeyframe*, LouieFile* file,
                                                                   LouieLayerGroup* group, LouieCommandList*, s32) {
    if (file->m_1E4 == 2)
        Send(group);
}

// Adds the labels of the layer's keyframes to a label list.
// PON_TEST: conv=thiscall args=0x40100100 ret=void use=iter poke=0x4F000108:{0|0x4D000000}
// PON_TEST: poke=0x4D000000:0 poke=0x4D000004:0 poke=0x4D000008:0 poke=0x4D000014:0x4C000000
// PON_TEST: stub=0x001175DE:{0|1} stub=0x001418F3:{0x40200100}
PON_FUNC(0x00142546) void LouieLayer::AddFrameLabels(LouieFrameLabelList* labels) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_keyframes;
    it.Begin();
    while (it.m_node != NULL) {
        LouieKeyframe* keyframe = ((LouieKeyframeTree::Node*)it.m_node)->m_data;
        if (!keyframe->m_label.Str()->IsEmpty()) {
            LouieFrameLabel* label = labels->AddTail("LouieFrameLabel");
            *label->m_name.Str() = *keyframe->m_label.Str();
            label->m_frame = keyframe->m_index;
        }
        it.Next(0);
    }
}

// Sets a text object's two "%d#" values from int variables.
// PON_TEST: conv=thiscall args=0x40100100,0x40200100,ptr,ptr,int ret=void out=0x000F7E2F:0:{0|0x4E000000}
// PON_TEST: poke=0x4E000018:0x40300100 poke=0x40300114:{3|2} stub=0x001396D9:{0x40400100|0x40500100}
PON_FUNC(0x001425AA) void LouieKeyframeCommandSetTextFormatting::Execute(LouieKeyframe* keyframe, LouieFile* file,
                                                                         LouieLayerGroup*, LouieCommandList*, s32) {
    LouieTextIter it;
    keyframe->m_objects.Find(&it, m_objectId);
    if (it.m_node == NULL)
        return;
    LouieRenderObjectText* text = (LouieRenderObjectText*)((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.m_object;
    if (text->m_type != 3)
        return;
    s32 a = *file->GetHookValue(m_varIds[0]);
    s32 b = *file->GetHookValue(m_varIds[1]);
    text->SetValues(a, b);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,int ret=void stub=0x001414F0:{0|0x40300100} poke=0x4F000110:{0|1|2}
PON_FUNC(0x001425FF) void LouieKeyframeCommandSetAlpha::Execute(LouieKeyframe* keyframe, LouieFile* file,
                                                                LouieLayerGroup*, LouieCommandList*, s32) {
    LouieKeyframeObject* object = keyframe->FindObject(m_objectId);
    if (object == NULL)
        return;
    if (m_commandType == 1)
        ApplyVariable(object, file);
    else
        Apply(object);
}

// ==== template instances (2/3) ===================================================================

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x00142630) void LouieKeyframeObjectTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// The message handler nodes' vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:2
PON_FUNC(0x00142651) void* __thiscall LouieMessageHandlerNode_VectorDeletingDtor(LouieMessageHandlerList::Node* nodes,
                                                                                u32 flags) {
    return LkVectorDeletingDtor(nodes, flags, sizeof(LouieMessageHandlerList::Node),
                                (SUVectorDtor)LouieMessageHandler_Destruct);
}

// Overflow chain: this (0x4F000100) -> 0x4E100000 -> 0x4E200000. Grow / AddBlock are stubbed;
// the argument (m_growBy) is poked with the address of the block's m_free, so the stub's out=
// value gives the block a free node.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x00141695:0:{0x4E0000C0}
template <> PON_FUNC(0x0014269C) LouieKeyframeTree::Node* LouieKeyframeTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x00141729:0:{0x4E0000C0}
template <> PON_FUNC(0x001426E2) LouieTimelineTree::Node* LouieTimelineTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// The layer tree's node constructor / destructor (passed to the EH vector iterators).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00142728) LouieTree<LouieLayer>::Node* __thiscall LouieLayerNode_Construct(LouieTree<LouieLayer>::Node* node) {
    new (&node->m_data) LouieLayer;
    return node;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00142737) void __thiscall LouieLayerNode_Destruct(LouieTree<LouieLayer>::Node* node) {
    node->m_data.~LouieLayer();
}

// Block chain: this (0x4F000100) -> 0x4E100000 -> 0x4E200000; AddBlock is stubbed and gives the
// block a free node through out= (its m_free, +0x14 of the list it is called on).
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000114:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000} poke=0x4F00011C:{0|1}
// PON_TEST: poke=0x4E100014:{0|0x4E000040} poke=0x4E100018:{0|0x4E200000} poke=0x4E10001C:{0|1}
// PON_TEST: poke=0x4E200014:{0|0x4E000080} poke=0x4E200018:0 poke=0x4E20001C:{0|1} out=0x001417BD:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x0014273F) LouieCommandListBase::Node* LouieCommandListBase::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000114:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000} poke=0x4F00011C:{0|1}
// PON_TEST: poke=0x4E100014:{0|0x4E000040} poke=0x4E100018:{0|0x4E200000} poke=0x4E10001C:{0|1}
// PON_TEST: poke=0x4E200014:{0|0x4E000080} poke=0x4E200018:0 poke=0x4E20001C:{0|1} out=0x00141858:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x00142782) LouieEmbedderList::Node* LouieEmbedderList::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x001427C5) void LouieKeyframeObjectTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x40300000:{0|0x40400000} poke=0x40400000:0
template <> PON_FUNC(0x00142859) void LouieFrameLabelList::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00142889) LouieKeyframeCommandIntConditional::LouieKeyframeCommandIntConditional() {
    m_lvalueId = 0;
    m_type = 5;
}

// Slot 2 of the Int Conditional vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x001428EA) void* __thiscall LouieKeyframeCommandIntConditional_DeletingDtor(
    LouieKeyframeCommandIntConditional* self, u32 flags) {
    self->LouieKeyframeCommandIntConditional::~LouieKeyframeCommandIntConditional();
    if (flags & 1)
        operator delete(self);
    return self;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,int ret=void
PON_FUNC(0x00142906) void LouieKeyframeCommandPlaySound::Execute(LouieKeyframe*, LouieFile*, LouieLayerGroup*,
                                                                 LouieCommandList*, s32) {
    Louie_PlaySound(m_soundId);
}

// Enters the current keyframe: embedded timelines advance (with their object's state, the
// file's current group restored after), a newly reached keyframe runs its commands and plays
// its sound (not when resuming), then text objects refresh.
// PON_TEST: conv=thiscall args={0|1} ret=void use=iter poke=0x4F000144:{0x4E000000|0x4E000000|0} poke=0x4E000000:0
// PON_TEST: poke=0x4E000004:0 poke=0x4E000008:0 stub=0x00140927:{0x4C000000} poke=0x4C000000:{2|3}
// PON_TEST: poke=0x4C000034:{0x4B000000|0} poke=0x4B000000:0 poke=0x4B000004:0 poke=0x4B000008:0
// PON_TEST: poke=0x4B000034:{0|0x49000000} poke=0x4F000108:2 poke=0x4F000128:0x40100100 poke=0x401001EC:0x40200100
PON_FUNC(0x00142912) void LouieLayerGroup::EnterFrame(s32 resume) {
    LouieTextIter layers;
    layers.m_node = NULL;
    layers.m_tree = &m_layers;
    layers.Begin();
    if (layers.m_node == NULL)
        return;
    do {
        LouieKeyframe* keyframe = GetCurrentKeyframe(&((LouieTree<LouieLayer>::Node*)layers.m_node)->m_data);
        LouieTextIter objects;
        objects.m_node = NULL;
        objects.m_tree = &keyframe->m_objects;
        objects.Begin();
        while (objects.m_node != NULL) {
            LouieKeyframeObject* object = &((LouieKeyframeObjectTree::Node*)objects.m_node)->m_data;
            LouieLayerGroup* timeline = object->m_timeline;
            if (timeline != NULL) {
                LouieLayerGroup* saved = m_owner->m_currentGroup;
                *(LouieLayerGroupContext*)timeline = object->m_context;
                timeline->Update_00141ACE();
                m_owner->m_currentGroup = saved;
                object->m_context = *timeline;
            }
            objects.Next(0);
        }
        if (resume == 0 && m_loaded == keyframe->m_index) {
            keyframe->RunCommands(this, &keyframe->m_commands, 0);
            keyframe->PlaySound();
        }
        objects.Begin();
        while (objects.m_node != NULL) {
            ((LouieKeyframeObjectTree::Node*)objects.m_node)->m_data.UpdateText();
            objects.Next(0);
        }
        layers.Next(0);
    } while (layers.m_node != NULL);
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,{0|1} ret=void poke=0x401002E4:{2|1}
PON_FUNC(0x00142A05) void LouieKeyframeCommandSetPosition::Execute(LouieKeyframe* keyframe, LouieFile* file,
                                                                   LouieLayerGroup*, LouieCommandList*, s32 flag) {
    if (file->m_1E4 == 2 && flag == 0)
        Run(keyframe, file);
}

// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,{0|1} ret=void poke=0x401002E4:{2|1}
PON_FUNC(0x00142A26) void LouieKeyframeCommandChangeMaterial::Execute(LouieKeyframe* keyframe, LouieFile* file,
                                                                      LouieLayerGroup*, LouieCommandList*, s32 flag) {
    if (file->m_1E4 == 2 && flag == 0)
        Run(keyframe, file);
}

// The out-of-line copy of the inline ~SU_LinkList (a jump to Clear).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0
PON_FUNC(0x00142A47) void __thiscall LouieFrameLabelList_Destruct(LouieFrameLabelList* self) {
    self->~SU_LinkList();
}

// Rebuilds the frame label list from every layer's keyframes.
// PON_TEST: conv=thiscall ret=void use=iter poke=0x4F000144:{0x4E000000|0} poke=0x4E000000:0 poke=0x4E000004:0
// PON_TEST: poke=0x4E000008:0
PON_FUNC(0x00142A4C) void LouieLayerGroup::Start_00142A4C() {
    m_frameLabels.Clear();
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_layers;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieTree<LouieLayer>::Node*)it.m_node)->m_data.AddFrameLabels(&m_frameLabels);
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x00142A96) LouieMessageHandlerList::~SUList() {
    LkListDestroyBody(this, LouieMessageHandlerNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00142ABD) void LouieTree<LouieLayer>::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieLayerNode_Construct, (SUVectorDtor)LouieLayerNode_Destruct);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x001427C5:0:{0x4E0000C0}
template <> PON_FUNC(0x00142B60) LouieKeyframeObjectTree::Node* LouieKeyframeObjectTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000118:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400018:0
template <> PON_FUNC(0x00142BA6) void LouieMessageHandlerList::Clear() {
    LkListClearBody(this, LouieMessageHandlerNode_VectorDeletingDtor);
}

// "insert": the iterator (this) at node {0|0x4E100000}; the list 0x40500000 has head / tail
// {0|0x4E100000}; GetFreeNode returns 0x4E000000.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:{0|0x4E100000|0x4E200000} poke=0x4F000104:0x40500000
// PON_TEST: poke=0x40500008:{0|0x4E100000} poke=0x4050000C:{0|0x4E100000} stub=0x0014273F:{0x4E000000}
// PON_TEST: poke=0x4E100004:{0|0x4E300000}
template <> PON_FUNC(0x00142BEE) LouieCommandListBase::Node* LouieCommandListBase::Iterator::Insert() {
    return InsertBody();
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:{0|0x4E100000|0x4E200000} poke=0x4F000104:0x40500000
// PON_TEST: poke=0x40500008:{0|0x4E100000} poke=0x4050000C:{0|0x4E100000} stub=0x00142782:{0x4E000000}
// PON_TEST: poke=0x4E100004:{0|0x4E300000}
template <> PON_FUNC(0x00142C5E) LouieEmbedderList::Node* LouieEmbedderList::Iterator::Insert() {
    return InsertBody();
}

// The layer nodes' vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:2
PON_FUNC(0x00142CCE) void* __thiscall LouieLayerNode_VectorDeletingDtor(LouieTree<LouieLayer>::Node* nodes, u32 flags) {
    return LkVectorDeletingDtor(nodes, flags, sizeof(LouieTree<LouieLayer>::Node), (SUVectorDtor)LouieLayerNode_Destruct);
}

// The message handler nodes' constructor.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00142D19) LouieMessageHandlerList::Node* __thiscall LouieMessageHandlerNode_Construct(
    LouieMessageHandlerList::Node* node) {
    new (&node->m_data) LouieMessageHandler;
    return node;
}

// Moves to another keyframe: the file's current group becomes this one, and the keyframe is
// entered while the file plays.
// PON_TEST: conv=thiscall args={1|2|5} ret=void poke=0x4F000108:{1|2} poke=0x4F000128:0x40100100 poke=0x401002E4:{2|1}
PON_FUNC(0x00142D28) void LouieLayerGroup::SetFrame(s32 frame) {
    if (frame == m_loaded)
        return;
    m_owner->m_currentGroup = this;
    m_loaded = frame;
    if (m_owner->m_1E4 == 2)
        EnterFrame(0);
}

// Adds an embedded timeline with a tab order to the tab tree (key: its tab order).
// PON_TEST: conv=thiscall args=0x40100100 ret=void stub=0x001426E2:{0x4E000000}
PON_FUNC(0x00142D53) void LouieLayerGroup::AddTimeline(LouieLayerGroup* group) {
    LouieTimelineTree::Node* node = m_timelines.GetFreeNode();
    m_timelines.m_count++;
    node->m_data = group;
    m_timelines.Insert(node, group->m_tabOrder);
}

// PON_TEST: conv=thiscall args={0|1} ret=void
PON_FUNC(0x00142D7D) void LouieLayerGroup::Restart_00142D7D(s32 restart) {
    Start_00142A4C();
    m_stopped = 0;
    Activate_001413EC();
    Finish(restart);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00142D9F) LouieKeyframe::~LouieKeyframe() {
    Clear();
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x4E100000} poke=0x4E100008:{0|0x4E200000}
// PON_TEST: stub=0x00142BEE:{0x4E000000} deref=0x00142BEE:ecx:8
PON_FUNC(0x00142DF9) LouieCommandListBase::Node* __thiscall LouieCommandList_Append(LouieCommandListBase* list) {
    return LkListAppendBody(list);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x00142E1B) void LouieTree<LouieLayer>::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x4E100000} poke=0x4E100008:{0|0x4E200000}
// PON_TEST: stub=0x00142C5E:{0x4E000000} deref=0x00142C5E:ecx:8
PON_FUNC(0x00142E3C) LouieEmbedderList::Node* __thiscall LouieEmbedderList_Append(LouieEmbedderList* list) {
    return LkListAppendBody(list);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400014:0
template <> PON_FUNC(0x00142E5E) void LouieTree<LouieLayer>::Clear() {
    LkTreeClearNodesBody(this, LouieLayerNode_VectorDeletingDtor);
}

// PON_TEST: conv=thiscall args={0|2|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000118:{0|0x4E100000}
// PON_TEST: poke=0x4F00011C:{0|1} stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x00142EA3) void LouieMessageHandlerList::AddBlock(s32 count) {
    LkListAddBlockBody(this, count, LouieMessageHandlerList_InitBlock);
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x0014008B:{0} out=0x0014008B:0:{0x4E000000}
PON_FUNC(0x00142F3E) void __thiscall LouieCommandList_InitBlock(LouieCommandListBase* list, s32 count, s32 append,
                                                               s32 fixed) {
    LkListInitBlockBody(list, count, append, fixed, LouieCommandList_Append);
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x0014008B:{0} out=0x0014008B:0:{0x4E000000}
PON_FUNC(0x00142F7C) void __thiscall LouieEmbedderList_InitBlock(LouieEmbedderList* list, s32 count, s32 append,
                                                                s32 fixed) {
    LkListInitBlockBody(list, count, append, fixed, LouieEmbedderList_Append);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00142FBA) void LouieMessageHandlerList::AllocNodes(Node** out, s32 count) {
    LkListAllocBody(this, out, count, (SUVectorCtor)LouieMessageHandlerNode_Construct,
                    (SUVectorDtor)LouieMessageHandler_Destruct);
}

// Copies another list's commands (new copies through the factory, or the same commands when
// `share`).
// PON_TEST: conv=thiscall args=0x40100100,{0|1} ret=void poke=0x40100108:{0|0x40500000} poke=0x40500000:0x40600000
// PON_TEST: poke=0x40500008:{0|0x40500010} poke=0x40500010:0x40600100 poke=0x40500018:0 stub=0x00142DF9:{0x40700000}
PON_FUNC(0x0014305A) void LouieCommandList::Copy(LouieCommandList* other, s32 share) {
    Clear();
    for (Node* node = other->m_head; node != NULL; node = node->m_next) {
        LouieKeyframeCommand* command;
        if (share != 0)
            command = node->m_data;
        else
            command = CreateCommand(node->m_data->m_type, node->m_data);
        LouieCommandList_Append(this)->m_data = command;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0014309F) void LouieCommandList::Assign(LouieCommandList* other) {
    Copy(other, 0);
}

// PON_TEST: conv=thiscall args=ptr ret=void stub=0x00142E3C:{0x40500000}
PON_FUNC(0x001430AD) void LouieLayerGroup::AddEmbedder(LouieKeyframeObject* object) {
    LouieEmbedderList_Append(&m_embedders)->m_data = object;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001430BE) LouieKeyframe::LouieKeyframe() {
    m_soundId = -1;
    m_6C = 0;
    m_layer = NULL;
    m_tween = 0;
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0014311F) void LouieTree<LouieLayer>::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000114:{0|0x4E000000} poke=0x4F000118:{0|0x4E100000} poke=0x4F00011C:{0|1}
// PON_TEST: poke=0x4E100014:{0|0x4E000040} poke=0x4E100018:{0|0x4E200000} poke=0x4E10001C:{0|1}
// PON_TEST: poke=0x4E200014:{0|0x4E000080} poke=0x4E200018:0 poke=0x4E20001C:{0|1} out=0x00142EA3:ecx@0x14:{0x4E0000C0}
template <> PON_FUNC(0x001431B3) LouieMessageHandlerList::Node* LouieMessageHandlerList::GetFreeNode() {
    return GetFreeNodeBody();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001431F6) LouieLayerTree::LouieLayerTree() {}

// Deletes every layer's keyframes and removes their nodes.
// PON_TEST: conv=thiscall ret=void use=keyframes execute=0x001406E7
PON_FUNC(0x00143210) void LouieLayerGroup::ClearLayers() {
    LouieTextIter layers;
    layers.m_tree = &m_layers;
    layers.m_node = NULL;
    layers.Begin();
    if (layers.m_node == NULL)
        return;
    do {
        LouieTextIter keyframes;
        keyframes.m_node = NULL;
        keyframes.m_tree = &((LouieTree<LouieLayer>::Node*)layers.m_node)->m_data;
        keyframes.Begin();
        while (keyframes.m_node != NULL) {
            LouieKeyframe* keyframe = ((LouieKeyframeTree::Node*)keyframes.m_node)->m_data;
            delete keyframe;
            keyframes.Remove();
        }
        layers.Next(0);
    } while (layers.m_node != NULL);
}

// The Int Conditional's copy assignment (compiler-generated).
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr
PON_FUNC(0x0014327D) LouieKeyframeCommandIntConditional& LouieKeyframeCommandIntConditional::operator=(
    const LouieKeyframeCommandIntConditional& other) {
    m_type = other.m_type;
    m_compareType = other.m_compareType;
    m_lvalueId = other.m_lvalueId;
    LouieIntVariable_Assign(&m_compare, (LouieIntVariable*)&other.m_compare);
    m_true.Assign((LouieCommandList*)&other.m_true);
    m_false.Assign((LouieCommandList*)&other.m_false);
    return *this;
}

// ==== serialisers, layer group construction ========================================================

// "Begin Layer": a layer and, when reading, its keyframes (allocated from heap 0 for the front
// end, level 0x13 load point 2). Writing serialises no keyframes and returns FALSE.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int stub=0x001175C5:{0|4} stub=0x000A8DC3:{0|1|2} stub=0x0011818F:{0|1|1}
// PON_TEST: stub=0x0013F031:{0|1} stub=0x0014269C:{0x4E000000} stub=0x00046D5B:{0|0x4D000000|0x4D000000}
// PON_TEST: stub=0x0014448A:{0|1|1} poke=0x4D000000:{3|5} use=iter poke=0x4F000108:{0|0x4C000000} poke=0x4C000000:0
// PON_TEST: poke=0x4C000004:0 poke=0x4C000008:0
PON_FUNC(0x001432C2) BOOL LouieLayer::Serialise(sfSerialiser* s, sfFileHeader* header) {
    BOOL result = FALSE;
    s->BeginBlock("Begin Layer");
    s->Serialise(&m_id, "ID:\t\t\t");
    s32 length = m_name.Str()->GetLength() + 1;
    s->Serialise(&length, "NameLength:\t\t");
    s->Serialise(m_name.Str()->GetBuffer(length), length, "Name:\t\t\t");
    LouieKeyframe_DebugHook_00023ECD(&m_name);
    s->Serialise(&m_depth, "TreeDepth:\t\t");
    s->Serialise(&m_row, "TimelineGridRow:\t");
    s->Serialise((s32*)&m_flags, "LayerFlags:\t\t");
    s32 count = m_keyframes.GetTotalCount();
    s->Serialise(&count, "NumKeyframes:\t\t");
    if (Louie_IsLevel13Point2_0013F031())
        SXAlloc_SetThreadHeap(0, 1);
    m_keyframes.AddBlock(count);
    SXAlloc_SetThreadHeap(-1, 1);
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_keyframes;
    s32 i = 0;
    it.Begin();
    if (count > 0) {
        do {
            if (s->IsReading()) {
                if (Louie_IsLevel13Point2_0013F031())
                    SXAlloc_SetThreadHeap(0, 1);
                LouieKeyframeTree::Node* node = m_keyframes.GetFreeNode();
                m_keyframes.m_count++;
                SXAlloc_SetThreadHeap(-1, 1);
                if (Louie_IsLevel13Point2_0013F031())
                    SXAlloc_SetThreadHeap(0, 1);
                LouieKeyframe* keyframe = new (LOUIEKEYFRAME_FILE, 0x896) LouieKeyframe;
                KEEP_NULL_CHECK();
                node->m_data = keyframe;
                SXAlloc_SetThreadHeap(-1, 1);
                keyframe->m_layer = this;
                result = keyframe->Serialise(s, header);
                m_keyframes.Insert(node, keyframe->m_index);
            }
            if (result == FALSE)
                break;
            i++;
            it.Next(0);
        } while (i < count);
    }
    s->EndBlock("End Layer");
    return result;
}

// Links the object to its embedded timeline (looked up once by id, which then knows its
// embedders); a timeline with a tab order is counted (`count`) or added to the group's tabs.
// PON_TEST: conv=thiscall args={0|0x40100100} ret=void poke=0x4F000124:{0xFFFFFFFF|3|3} poke=0x4F000120:{0|0x40200100}
// PON_TEST: poke=0x4F00011C:0x40300100 poke=0x40300128:0x40400100 stub=0x0013A465:{0x40500100}
// PON_TEST: poke=0x40500190:{0xFFFFFFFF|1} poke=0x40200190:{0xFFFFFFFF|2}
PON_FUNC(0x001434A9) void LouieKeyframeObject::LinkTimeline(u16* count) {
    s32 id = m_timelineId;
    if (id < 0)
        return;
    if (m_timeline == NULL) {
        m_timeline = m_group->m_owner->FindSymbol(id);
        m_timeline->AddEmbedder(this);
    }
    if (m_timeline->m_tabOrder < 0)
        return;
    if (count != NULL)
        (*count)++;
    else
        m_group->AddTimeline(m_timeline);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x0030F978:{0|7}
PON_FUNC(0x001434F6) LouieLayerGroup::LouieLayerGroup() {
    m_type = 0;
    m_owner = NULL;
    m_bounds.m_y0 = 1000.0f;
    m_bounds.m_y1 = 0.0f;
    m_bounds.m_x1 = 0.0f;
    m_bounds.m_x0 = 1000.0f;
    m_firstLayer = NULL;
    m_object = NULL;
    m_tabOrder = -1;
    m_keyMap = 0;
    m_tab = 0;
    m_nextLayerId = 0;
    Reset();
    m_id = g_louieNextGroupId++;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00016C:{0|0x40100100}
PON_FUNC(0x001435C9) LouieLayerGroup::~LouieLayerGroup() {
    LouieRenderObject* object = m_object;
    if (object != NULL) {
        LouieRenderObject_Destruct(object);
        operator delete(object);
    }
    ClearLayers();
}

// PON_TEST: conv=thiscall args={0|0x40100100} ret=void use=iter poke=0x4F000134:{0|0x4E000000}
// PON_TEST: poke=0x4E000000:0 poke=0x4E000004:0 poke=0x4E000008:0
PON_FUNC(0x0014364E) void LouieKeyframe::LinkObjects(u16* count) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_objects;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieKeyframeObjectTree::Node*)it.m_node)->m_data.LinkTimeline(count);
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall args={0|0x40100100} ret=void use=iter poke=0x4F000108:{0|0x4E000000}
// PON_TEST: poke=0x4E000000:0 poke=0x4E000004:0 poke=0x4E000008:0 poke=0x4E000014:0x4C000000
PON_FUNC(0x00143689) void LouieLayer::LinkObjects(u16* count) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_keyframes;
    it.Begin();
    while (it.m_node != NULL) {
        ((LouieKeyframeTree::Node*)it.m_node)->m_data->LinkObjects(count);
        it.Next(0);
    }
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x0014311F:0:{0x4E0000C0}
template <> PON_FUNC(0x001436C1) LouieTree<LouieLayer>::Node* LouieTree<LouieLayer>::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:{0|0x4E100000|0x4E200000} poke=0x4F000104:0x40500000
// PON_TEST: poke=0x40500008:{0|0x4E100000} poke=0x4050000C:{0|0x4E100000} stub=0x001431B3:{0x4E000000}
// PON_TEST: poke=0x4E100024:{0|0x4E300000}
template <> PON_FUNC(0x00143707) LouieMessageHandlerList::Node* LouieMessageHandlerList::Iterator::Insert() {
    return InsertBody();
}

// The command factory (by "Type:"; a copy of `from` when given; NULL for unknown types).
// Constructors of the small commands are inline, so are their copies.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25},{0|0x40100100}
// PON_TEST: ret=ptr seeds=512 stub=0x00046D5B:{0x40200000|0x40200000|0}
PON_FUNC(0x00143777) LouieKeyframeCommand* LouieCommandList::CreateCommand(s32 type, LouieKeyframeCommand* from) {
    switch (type) {
    case 6: {
        LouieKeyframeCommandCallHook* c = new (LOUIEKEYFRAME_FILE, 0x16F) LouieKeyframeCommandCallHook;
        if (from != NULL)
            *c = *(LouieKeyframeCommandCallHook*)from;
        return c;
    }
    case 8: {
        LouieKeyframeCommandContinue* c = new (LOUIEKEYFRAME_FILE, 0x179) LouieKeyframeCommandContinue;
        if (from != NULL)
            *c = *(LouieKeyframeCommandContinue*)from;
        return c;
    }
    case 4: {
        LouieKeyframeCommandGoto* c = new (LOUIEKEYFRAME_FILE, 0x183) LouieKeyframeCommandGoto;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandGoto*)from;
        return c;
    }
    case 5: {
        LouieKeyframeCommandIntConditional* c =
            new (LOUIEKEYFRAME_FILE, 0x18D) LouieKeyframeCommandIntConditional;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandIntConditional*)from;
        return c;
    }
    case 0: {
        LouieKeyframeCommandLoadFont* c = new (LOUIEKEYFRAME_FILE, 0x197) LouieKeyframeCommandLoadFont;
        if (from != NULL)
            *c = *(LouieKeyframeCommandLoadFont*)from;
        return c;
    }
    case 2: {
        LouieKeyframeCommandLoadMaterial* c = new (LOUIEKEYFRAME_FILE, 0x1A1) LouieKeyframeCommandLoadMaterial;
        if (from != NULL)
            *c = *(LouieKeyframeCommandLoadMaterial*)from;
        return c;
    }
    case 1: {
        LouieKeyframeCommandLoadText* c = new (LOUIEKEYFRAME_FILE, 0x1AB) LouieKeyframeCommandLoadText;
        if (from != NULL)
            *c = *(LouieKeyframeCommandLoadText*)from;
        return c;
    }
    case 9: {
        LouieKeyframeCommandQuit* c = new (LOUIEKEYFRAME_FILE, 0x1B5) LouieKeyframeCommandQuit;
        if (from != NULL)
            *c = *(LouieKeyframeCommandQuit*)from;
        return c;
    }
    case 10: {
        LouieKeyframeCommandRemoveObject* c = new (LOUIEKEYFRAME_FILE, 0x1BF) LouieKeyframeCommandRemoveObject;
        if (from != NULL)
            *c = *(LouieKeyframeCommandRemoveObject*)from;
        return c;
    }
    case 11: {
        LouieKeyframeCommandSetText* c = new (LOUIEKEYFRAME_FILE, 0x1C9) LouieKeyframeCommandSetText;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetText*)from;
        return c;
    }
    case 7: {
        LouieKeyframeCommandSetVariableObjectInt* c =
            new (LOUIEKEYFRAME_FILE, 0x1D3) LouieKeyframeCommandSetVariableObjectInt;
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetVariableObjectInt*)from;
        return c;
    }
    case 3: {
        LouieKeyframeCommandStop* c = new (LOUIEKEYFRAME_FILE, 0x1DD) LouieKeyframeCommandStop;
        if (from != NULL)
            *c = *(LouieKeyframeCommandStop*)from;
        return c;
    }
    case 12: {
        LouieKeyframeCommandChangeMaterial* c =
            new (LOUIEKEYFRAME_FILE, 0x1E7) LouieKeyframeCommandChangeMaterial;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandChangeMaterial*)from;
        return c;
    }
    case 13: {
        LouieKeyframeCommandSetVariableObjectString* c =
            new (LOUIEKEYFRAME_FILE, 0x1F1) LouieKeyframeCommandSetVariableObjectString;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetVariableObjectString*)from;
        return c;
    }
    case 14: {
        LouieKeyframeCommandSetPosition* c = new (LOUIEKEYFRAME_FILE, 0x1FB) LouieKeyframeCommandSetXPosition;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetPosition*)from;
        return c;
    }
    case 15: {
        LouieKeyframeCommandSetPosition* c = new (LOUIEKEYFRAME_FILE, 0x205) LouieKeyframeCommandSetYPosition;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetPosition*)from;
        return c;
    }
    case 16: {
        LouieKeyframeCommandSetPosition* c = new (LOUIEKEYFRAME_FILE, 0x20F) LouieKeyframeCommandSetPosition;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetPosition*)from;
        return c;
    }
    case 17: {
        LouieKeyframeCommandCallMessage* c = new (LOUIEKEYFRAME_FILE, 0x219) LouieKeyframeCommandCallMessage;
        if (from != NULL)
            *c = *(LouieKeyframeCommandCallMessage*)from;
        return c;
    }
    case 18: {
        LouieKeyframeCommandRandomNumber* c = new (LOUIEKEYFRAME_FILE, 0x223) LouieKeyframeCommandRandomNumber;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandRandomNumber*)from;
        return c;
    }
    case 19: {
        LouieKeyframeCommandSetAlpha* c = new (LOUIEKEYFRAME_FILE, 0x22D) LouieKeyframeCommandSetAlpha;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetAlpha*)from;
        return c;
    }
    case 20: {
        LouieKeyframeCommandPlaySound* c = new (LOUIEKEYFRAME_FILE, 0x236) LouieKeyframeCommandPlaySound;
        if (from != NULL)
            *c = *(LouieKeyframeCommandPlaySound*)from;
        return c;
    }
    case 21: {
        LouieKeyframeCommandSetVariableObjectFloat* c =
            new (LOUIEKEYFRAME_FILE, 0x23F) LouieKeyframeCommandSetVariableObjectFloat;
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetVariableObjectFloat*)from;
        return c;
    }
    case 22: {
        LouieKeyframeCommandSetObjectSize* c =
            new (LOUIEKEYFRAME_FILE, 0x248) LouieKeyframeCommandSetObjectSize;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetObjectSize*)from;
        return c;
    }
    case 23: {
        LouieKeyframeCommandSetTextFormatting* c =
            new (LOUIEKEYFRAME_FILE, 0x251) LouieKeyframeCommandSetTextFormatting;
        KEEP_NULL_CHECK();
        if (from != NULL)
            *c = *(LouieKeyframeCommandSetTextFormatting*)from;
        return c;
    }
    case 24: {
        LouieKeyframeCommandLinkFile* c = new (LOUIEKEYFRAME_FILE, 0x25B) LouieKeyframeCommandLinkFile;
        if (from != NULL)
            *c = *(LouieKeyframeCommandLinkFile*)from;
        return c;
    }
    }
    return NULL;
}

// "Begin Command List": the count, then each command's type and data (reading creates the
// commands through the factory).
// IsReading / IsWriting run for real on the serialiser's stream flag (0x40800004).
// PON_TEST: conv=thiscall args=0x40000100,ptr ret=int stub=0x0013FF26:{0|1|2} execute=0x00118196,0x0011818F
// PON_TEST: poke=0x40000104:0x40800000 poke=0x40800004:{0|1}
// PON_TEST: poke=0x4F000108:0x40500000 poke=0x40500000:0x40600000 poke=0x40500008:0x40500010 poke=0x40500018:0
// PON_TEST: poke=0x40500010:0x40600100 poke=0x40600000:0x002A8E48 poke=0x40600100:0x002A8E48
// PON_TEST: stub=0x00142DF9:{0x40700000} stub=0x00143777:{0x40600100}
PON_FUNC(0x00143D7A) BOOL LouieCommandList::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Command List");
    s32 count = GetTotalCount();
    s->Serialise(&count, "NumCommands:\t");
    s32 i = 0;
    Node* node = m_head;
    s32 type;
    Node* added;
    if (count > 0) {
        do {
            s->BeginBlock("Begin Command");
            if (s->IsWriting())
                type = node->m_data->m_type;
            else
                added = LouieCommandList_Append(this);
            s->Serialise(&type, "Type:\t");
            LouieKeyframeCommand* command;
            if (s->IsReading()) {
                command = CreateCommand(type, NULL);
                added->m_data = command;
            } else {
                command = node->m_data;
            }
            command->Serialise(s, header);
            s->EndBlock("End Command");
            i++;
            if (node != NULL)
                node = node->m_next;
        } while (i < count);
    }
    s->EndBlock("End Command List");
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x00143E5D) BOOL LouieMessageHandler::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Message Handler");
    s->Serialise(&m_messageId, "MessageID:\t");
    m_commands.Serialise(s, header);
    s->EndBlock("End Message Handler");
    return TRUE;
}

// Links every object to its embedded timeline: the first pass counts the timelines with a tab
// order (m_linkCount), the second makes room for them in the tab tree and adds them.
// PON_TEST: conv=thiscall args={0|1} ret=void poke=0x4F0001CC:{0|3|0xFFFF8000} use=iter poke=0x4F000144:{0|0x4E000000}
// PON_TEST: poke=0x4E000000:0 poke=0x4E000004:0 poke=0x4E000008:0
PON_FUNC(0x00143E9F) void LouieLayerGroup::Prepare_00143E9F(s32 first) {
    u16* count = &m_linkCount;
    if (first != 0)
        *count = 0;
    else if ((s16)*count > 0)
        m_timelines.AddBlock((s16)*count);
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_layers;
    it.Begin();
    if (it.m_node == NULL)
        return;
    u16* arg = first != 0 ? count : NULL;
    do {
        ((LouieTree<LouieLayer>::Node*)it.m_node)->m_data.LinkObjects(arg);
        it.Next(0);
    } while (it.m_node != NULL);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F00010C:{0|0x4E100000} poke=0x4E100028:{0|0x4E200000}
// PON_TEST: stub=0x00143707:{0x4E000000} deref=0x00143707:ecx:8
PON_FUNC(0x00143F13) LouieMessageHandlerList::Node* __thiscall LouieMessageHandlerList_Append(LouieMessageHandlerList* list) {
    return LkListAppendBody(list);
}

// PON_TEST: conv=thiscall args={0|1|3},{0|1},{0|1} ret=void stub=0x00142FBA:{0} out=0x00142FBA:0:{0x4E000000}
PON_FUNC(0x00143F35) void __thiscall LouieMessageHandlerList_InitBlock(LouieMessageHandlerList* list, s32 count,
                                                                      s32 append, s32 fixed) {
    LkListInitBlockBody(list, count, append, fixed, LouieMessageHandlerList_Append);
}

// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int seeds=256 poke=0x40100134:{5|6|0x1C} stub=0x0011818F:{0|1}
// PON_TEST: poke=0x4F000108:{3|4|5|6|7}
PON_FUNC(0x00143F73) BOOL LouieKeyframeCommandIntConditional::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Command Int Conditional");
    s->Serialise(&m_compareType, "CompareType:\t");
    if (header->m_version <= 5 && s->IsReading()) {
        switch (m_compareType) {
        case 3:
            m_compareType = 4;
            break;
        case 4:
            m_compareType = 3;
            break;
        case 5:
            m_compareType = 8;
            break;
        case 6:
            m_compareType = 7;
            break;
        }
    }
    s->Serialise(&m_lvalueId, "LValueID:\t");
    s->Serialise(&m_compare.m_value, "CompareValue:\t");
    m_true.Serialise(s, header);
    m_false.Serialise(s, header);
    s->EndBlock("End Command Int Conditional");
    return TRUE;
}

// "Begin Layer Group": the timeline's settings and (when reading) its layers, keyed by their
// position, which also becomes their id; then the bounds are recomputed.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int stub=0x001175C5:{0|4} stub=0x000A8DC3:{0|1|2} stub=0x0011818F:{0|1|1}
// PON_TEST: stub=0x0013F031:{0|1} stub=0x001436C1:{0x4E000000} stub=0x001432C2:{0|1|1}
// PON_TEST: use=iter poke=0x4F000144:{0|0x4D000000} poke=0x4D000000:0 poke=0x4D000004:0 poke=0x4D000008:0
PON_FUNC(0x00144028) s32 LouieLayerGroup::Serialise(sfSerialiser* s, sfFileHeader* header) {
    m_linkCount = 0;
    s32 result = 1;
    s->BeginBlock("Begin Layer Group");
    s->Serialise(&m_fps, "KeyframesPerSecond:\t");
    s->Serialise(&m_maxKeyframes, "MaxNumKeyframes:\t");
    s->Serialise(&m_nextLayerId, "NextLayerID:\t\t");
    s32 length = m_name.Str()->GetLength() + 1;
    s->Serialise(&length, "NameLength:\t\t");
    s->Serialise(m_name.Str()->GetBuffer(length), length, "Name:\t\t");
    s->Serialise(&m_id, "ID:\t\t\t");
    s->Serialise(&m_tabOrder, "Tab Order:\t\t\t");
    s->Serialise(&m_keyMap, "Key Map:\t\t\t");
    s32 count = m_layers.GetTotalCount();
    s->Serialise(&count, "NumLayers:\t\t");
    if (Louie_IsLevel13Point2_0013F031())
        SXAlloc_SetThreadHeap(0, 1);
    m_layers.AddBlock(count);
    SXAlloc_SetThreadHeap(-1, 1);
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_layers;
    if (s->IsReading()) {
        s32 i = 0;
        it.Begin();
        if (count > 0) {
            do {
                if (Louie_IsLevel13Point2_0013F031())
                    SXAlloc_SetThreadHeap(0, 1);
                LouieTree<LouieLayer>::Node* node = m_layers.GetFreeNode();
                m_layers.m_count++;
                SXAlloc_SetThreadHeap(-1, 1);
                LouieLayer* layer = &node->m_data;
                layer->m_group = this;
                result = layer->Serialise(s, header);
                if (result == 0)
                    break;
                layer->m_id = i;
                m_layers.Insert(node, i);
                i++;
                it.Next(0);
            } while (i < count);
        }
    }
    if (s->IsReading() && count > 0) {
        it.Begin();
        m_firstLayer = &((LouieTree<LouieLayer>::Node*)it.m_node)->m_data;
    }
    s->EndBlock("End Layer Group");
    UpdateBounds();
    return result;
}

// "Begin Keyframe Object": id, type (reading creates the render object of the type: 1 quad,
// 2 blit, 3 text, 4 line), bounds, material list, the render object's own data; files
// before version 15 sized text objects from the bounds; files before version 7 embedded a
// whole layer group here, which is read into a local one and dropped.
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int stub=0x00118196:{0|1} stub=0x0011818F:{0|1|1}
// PON_TEST: stub=0x0013F031:{0|1} stub=0x00046D5B:{0|0x40200000|0x40200000} poke=0x4F000104:0x40300000
// PON_TEST: poke=0x40300014:{1|2|3|4|5} poke=0x4F00011C:0x40400000 poke=0x40400028:0x40500000
// PON_TEST: poke=0x40100134:{6|7|14|15|28} out=0x001184D9:0:{1|2|3|4|0xFFFFFFFE|0xFFFFFFFF}
PON_FUNC(0x0014420D) BOOL LouieKeyframeObject::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin Keyframe Object");
    s->Serialise(&m_id, "ID:\t\t");
    s32 type;
    if (s->IsWriting())
        type = m_object->m_type;
    s->Serialise(&type, "Type:\t\t");
    if (s->IsReading()) {
        if (Louie_IsLevel13Point2_0013F031())
            SXAlloc_SetThreadHeap(0, 1);
        LouieRenderObject* object;
        switch (type) {
        case 1: {
            void* memory = operator new(0x84, LOUIEKEYFRAME_FILE, 0xFB7);
            object = memory != NULL ? new (memory) LouieRenderObjectQuad : NULL;
            m_object = object;
            break;
        }
        case 2:
            object = new (LOUIEKEYFRAME_FILE, 0xFAD) LouieRenderObjectBlit;
            KEEP_NULL_CHECK();
            m_object = object;
            break;
        case 3:
            object = new (LOUIEKEYFRAME_FILE, 0xFA8) LouieRenderObjectText;
            KEEP_NULL_CHECK();
            m_object = object;
            break;
        case 4:
            object = new (LOUIEKEYFRAME_FILE, 0xFB2) LouieRenderObjectLine;
            KEEP_NULL_CHECK();
            m_object = object;
            break;
        }
        SXAlloc_SetThreadHeap(-1, 1);
    }
    s->Serialise(&m_boundsX, "BoundsX:\t");
    s->Serialise(&m_boundsY, "BoundsY:\t");
    s->Serialise(&m_boundsZ, "BoundsZ:\t");
    s->Serialise(&m_materialList, "MaterialListsIdx: ");
    if (s->IsReading() && m_materialList < -1)
        m_materialList = -1;
    m_object->SerialiseBase(s, header);
    m_object->m_materials = (LouieMaterialList*)m_group->m_owner->m_materials;
    if (header->m_version < 0xF && s->IsReading() && type == 3) {
        LouieRenderObject* o = m_object;
        o->m_size[0] = m_boundsX;
        o->m_size[1] = m_boundsY;
        o->m_size[2] = m_boundsZ;
    }
    s->IsReading();
    if (header->m_version > 6)
        s->Serialise(&m_timelineId, "Embedded Timeline ID:\t");
    s->EndBlock("End Keyframe Object");
    if (header->m_version <= 6) {
        LouieLayerGroup embedded;
        embedded.Serialise(s, header);
    }
    return TRUE;
}

// "Begin Keyframe": index, tween, sound (version > 18), label (version > 19), objects (keyed by
// id; written objects first get the layer's flags), message handlers and the command list.
// A failing part returns FALSE before "End Keyframe".
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int stub=0x0011818F:{0|1|1} poke=0x40100134:{0x12|0x13|0x1C}
// PON_TEST: stub=0x001175C5:{0|4} stub=0x000A8DC3:{0|1|2} stub=0x0013F031:{0|1} stub=0x00142B60:{0x4E000000}
// PON_TEST: stub=0x0014420D:{0|1|1} stub=0x0013FF7E:{0|1|2} stub=0x00143F13:{0x4D000000} stub=0x00143E5D:{0|1|1}
// PON_TEST: stub=0x00143D7A:{0|1|1} execute=0x0013FBEE poke=0x4F000104:0x40200000 poke=0x40200024:0x40300000
// PON_TEST: poke=0x40200034:{4|0} use=iter poke=0x4F000134:{0|0x4C000000} poke=0x4C000000:0 poke=0x4C000004:0
// PON_TEST: poke=0x4C000008:0 poke=0x4C000018:0 poke=0x4F000154:{0|0x4B000000} poke=0x4B000028:0
PON_FUNC(0x0014448A) BOOL LouieKeyframe::Serialise(sfSerialiser* s, sfFileHeader* header) {
    BOOL result = TRUE;
    s->BeginBlock("Begin Keyframe");
    s->Serialise(&m_index, "Idx:\t\t\t");
    s->Serialise(&m_tween, "Tween:\t\t\t");
    if (header->m_version > 0x12)
        s->Serialise(&m_soundId, "Sound ID:\t\t");
    s32 i;
    if (header->m_version > 0x13) {
        s32 length = m_label.Str()->GetLength() + 1;
        s->Serialise(&length, "FrameLabelLength:\t\t");
        s->Serialise(m_label.Str()->GetBuffer(length), length, "FrameLabel:\t\t");
    }
    s32 count = m_objects.GetTotalCount();
    s->Serialise(&count, "NumObjects:\t\t");
    if (Louie_IsLevel13Point2_0013F031())
        SXAlloc_SetThreadHeap(0, 1);
    m_objects.AddBlock(count);
    SXAlloc_SetThreadHeap(-1, 1);
    LouieTextIter it;
    it.m_node = NULL;
    i = 0;
    it.m_tree = &m_objects;
    it.Begin();
    if (count > 0) {
        do {
            if (s->IsReading()) {
                if (Louie_IsLevel13Point2_0013F031())
                    SXAlloc_SetThreadHeap(0, 1);
                LouieKeyframeObjectTree::Node* node = m_objects.GetFreeNode();
                m_objects.m_count++;
                SXAlloc_SetThreadHeap(-1, 1);
                LouieKeyframeObject* object = &node->m_data;
                object->m_group = m_layer->m_group;
                result = object->Serialise(s, header);
                m_objects.Insert(node, object->m_id);
            } else {
                LouieKeyframeObject* object = &((LouieKeyframeObjectTree::Node*)it.m_node)->m_data;
                object->ApplyLayerFlags(m_layer->m_flags);
                result = object->Serialise(s, header);
            }
            if (result == FALSE)
                return FALSE;
            i++;
            it.Next(0);
        } while (i < count);
    }
    s32 handlers = m_handlers.GetTotalCount();
    s->Serialise(&handlers, "NumMessageHandlers:\t");
    i = 0;
    LouieMessageHandlerList::Node* node = m_handlers.m_head;
    if (handlers > 0) {
        do {
            LouieMessageHandler* handler;
            if (s->IsReading())
                handler = &LouieMessageHandlerList_Append(&m_handlers)->m_data;
            else
                handler = &node->m_data;
            result = handler->Serialise(s, header);
            if (result == FALSE)
                return FALSE;
            i++;
            if (node != NULL)
                node = node->m_next;
        } while (i < handlers);
    }
    if (!m_commands.Serialise(s, header))
        return FALSE;
    s->EndBlock("End Keyframe");
    return result;
}
