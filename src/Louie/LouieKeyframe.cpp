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

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- externals -------------------------------------------------------------------------------
// The empty debug hook (0x00023ECD), called with a string in ECX after serialising it.
void __thiscall LouieKeyframe_DebugHook_00023ECD(void* self);
PON_REF(0x00023ECD, &LouieKeyframe_DebugHook_00023ECD);
// The out-of-line ~LouieRenderObject (LouieRenderObject.cpp).
void __thiscall LouieRenderObject_Destruct(LouieRenderObject* self);
PON_REF(0x00146F57, &LouieRenderObject_Destruct);
PON_REF(0x000676F4, &LouieLayerGroupContext::operator=);   // folded with SkMat3_Copy (Skeleton.cpp)
u8 Louie_IsLevel13Point2_0013F031();

// The Louie manager (LouieManager.h's LouieManager, 0x002EFB4C) as this file uses it.
struct LkManager {
    u8 m_00[0x25];
    u8 m_25;                                        // 0x25: bit 1 set by the hook 0x0013F281
    void SetPendingStop(LouieFile* file);           // 0x00144950
    void LinkFile(s32 id, LouieFile* file);         // 0x0014565C
    void StopFile(LouieFile* file);                 // 0x00145AB5
};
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
PON_REF(0x000F7E2F, &LouieKeyframeObjectTree::Find);
PON_REF(0x000A8DC3, &LouieTimelineTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieKeyframeObjectTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieTree<LouieLayer>::GetTotalCount);
PON_REF(0x000A8DC3, &LouieKeyframeTree::GetTotalCount);
PON_REF(0x001483A3, &LouieTree<LouieLayer>::ReleaseAll);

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

// ---- this file's globals ---------------------------------------------------------------------
// The shuffled deck of 1..5 behind "Random Number" commands for the range 1..5, and the
// position of the next card (5: reshuffle).
PON_DATA(0x002D8050) s32 g_louieRandomDeck[5] = {1, 2, 3, 4, 5};
extern s32 g_louieRandomDeckPos;                    // 0x0030F980
PON_REF(0x0030F980, &g_louieRandomDeckPos);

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
    m_path.Str()->Format("");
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
// `this` is a Quit command (vftable 0x002A8E68); the linked file's +0x1E4 is not 2, so the
// recursion runs once and ends.
// PON_TEST: conv=thiscall args=ptr,0x40100100,ptr,ptr,{0|0|1} ret=void poke=0x4F000100:0x002A8E68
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
PON_REF(0x0014042C, &LouieKeyframeCommand_Destruct_0014042C);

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
// PON_TEST: conv=thiscall args=0x40100100 ret=int poke=0x4F000128:0x40200100 poke=0x40200358:{0|1|5}
// PON_TEST: poke=0x40100190:{0xFFFFFFFF|0|3}
PON_FUNC(0x0013FC89) u8 LouieLayerGroup::IsLinked_0013FC89(LouieLayerGroup* group) {
    BOOL linked = FALSE;
    if (m_owner->m_hasDirections != 0 && group->m_tabOrder >= 0)
        linked = TRUE;
    return linked;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000128:{0|0x40200100|0x40200100} poke=0x4020035C:{0|1|0xFFFFFFFE|3}
PON_FUNC(0x0013FCA6) BOOL LouieLayerGroup::IsOwnerActive() {
    LouieFile* file = m_owner;
    if (file != NULL && (file->m_flags & 1))
        return TRUE;
    return FALSE;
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
