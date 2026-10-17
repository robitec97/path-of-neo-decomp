// LouieFont.cpp - Louie fonts (0x0013C2B2-0x0013D0FF; Louie\LouieFont.cpp by the alphabetical
// order of the Louie files, a hypothesis). See LouieFont.h.
//
// Bounds (observed): LouieFile.cpp ends with LouieFile's scalar deleting destructor
// (0x0013C296-0x0013C2B1); LouieFile's .rdata ends with "Louie" (0x002A8310). This file's
// .rdata follows: the button icon tables (0x002A8318, 0x002A8380), the MapNewButtonIcon
// messages, the glyph / page / font labels, "FontMapArray", "LouieFontSource" and
// "louie_font_file" (0x002A85D0); LouieHooks.cpp's "Bad hook ID ..." comes next and its code
// starts at 0x0013D100 (an actor's value as a float).
#define SU_LINKLIST_FILE "z:/m3/code/SU/su_linklist.h"
#include "Louie/LouieFont.h"

#include "NoisePilot3/unknown/DiskManFront.h"
#include "SU/SUList.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include <pon/crt.h>

#define LOUIEFONT_SUTREE_FILE "z:/m3/code/SU/SUTree.h"

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- externals ----------------------------------------------------------------------------------
// The controller configuration (Pad / ControllerSettings): its first 16 words are the joypad
// inputs of the 16 game inputs.
extern s32* g_louieFontControllerConfig_002FBE10;
PON_REF(0x002FBE10, &g_louieFontControllerConfig_002FBE10);
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The empty debug hook (0x00023ECD), called with the object in ECX.
void __thiscall LouieFont_DebugHook_00023ECD(void* self);
PON_REF(0x00023ECD, &LouieFont_DebugHook_00023ECD);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
void __thiscall sfFileDataBlock_Construct_00117B53(void* self);
PON_REF(0x00117B53, &sfFileDataBlock_Construct_00117B53);
bool __thiscall sfFileDataBlock_Open_00117BB0(void* self, u8* data, int size, int mode);
PON_REF(0x00117BB0, &sfFileDataBlock_Open_00117BB0);
// LouieFile.cpp: a file's texture library (index from the running load count).
void Louie_LoadMaterialsForPath(const char* path, LouieMaterialLib** out, s32* index);
PON_REF(0x00139703, &Louie_LoadMaterialsForPath);
// The SUTree.h instances shared with other trees (folded) and the font tree's Clear
// (LouieFile.cpp area).
template <> void LouieFontTree::Clear();
template <> void LouieTree<LouieFontGlyph>::ReleaseAll();
template <> s32 LouieTree<LouieFontGlyph>::GetTotalCount();
PON_REF(0x000A8DC3, &LouieTree<LouieFontGlyph>::GetTotalCount);
template <> LouieTextIter* LouieFontTree::Find(LouieTextIter* result, s32 key);
template <> void LouieFontTree::Insert(Node* node, s32 key);
PON_REF(0x00139B73, &LouieFontTree::Clear);
PON_REF(0x001483A3, &LouieTree<LouieFontGlyph>::ReleaseAll);
PON_REF(0x000F7E2F, &LouieFontTree::Find);
PON_REF(0x0014769E, &LouieFontTree::Insert);
PON_REF(0x0011786C, &SUTreeBase::InsertFixup);
void __thiscall LouieFontNode_Destruct(void* node);    // 0x00138C0E (LouieFile.cpp area)
PON_REF(0x00138C0E, &LouieFontNode_Destruct);
// The last node of a tree (LouieKeyframe.cpp area).
struct LouieFontTreeIter {
    SUTreeNode* m_node;
    void* m_tree;
    void Last();                                      // 0x0013FF94
};
PON_REF(0x0013FF94, &LouieFontTreeIter::Last);

// ---- template instances: declarations ------------------------------------------------------------
template <> void LouieTree<LouieFontGlyph>::Clear();
template <> void LouieTree<LouieFontGlyph>::AllocNodes(Node** out, s32 count);
template <> void LouieTree<LouieFontGlyph>::AddBlock(s32 count);
template <> void LouieTree<LouieFontGlyph>::Grow(s32 count);
template <> LouieTree<LouieFontGlyph>::Node* LouieTree<LouieFontGlyph>::GetFreeNode();
template <> SULinkNode<LouieFontPage>::~SULinkNode();
template <> LouieFontPageList::Node* LouieFontPageList::NewNode(Node* prev, Node* next, const char* name);
template <> LouieFontPage* LouieFontPageList::AddTail(const char* name);
template <> void LouieFontPageList::Clear();
template <> void LouieFontTree::AllocNodes(Node** out, s32 count);
template <> void LouieFontTree::AddBlock(s32 count);
template <> void LouieFontTree::Grow(s32 count);
template <> LouieFontTree::Node* LouieFontTree::GetFreeNode();

// ---- data ---------------------------------------------------------------------------------------
// The icon (font page) of each joypad input 0..24 (-1: none).
PON_RDATA(0x002A8318) const s32 g_louieJoyInputIcons[25] = {
    5, 4, 0, 0x12, 0x14, 0x13, 3, 0xA, 1, 0x11, 0xE, 8, 0xC, 0x10, 0xD, 0xB, 7, 7, 7, 7, 6, 6, 6, 6, -1,
};
// The font page showing each of the 16 game inputs (-1: not remappable).
PON_RDATA(0x002A8380) const s32 g_louieInputIconSlots[16] = {
    0x10, 0x15, 9, 0xA, 0xD, 1, 0xE, 0x11, 8, -1, 2, 3, -1, -1, -1, -1,
};

// ---- test fixtures ------------------------------------------------------------------------------
// `this` = 0x4F000100. "pages": the font's page list (+0x3C, count +0x44) with two nodes
// 0x40300000 -> 0x40310000 (a page's CRC at node +0x20).
// PON_FIXTURE pages: poke=0x4F00013C:{0x40300000|0} poke=0x40300000:0x40310000 poke=0x40310000:0
// PON_FIXTURE pages: poke=0x40300020:0x11 poke=0x40310020:0x22

// ---- font pages ---------------------------------------------------------------------------------
// The page's out-of-line destructor (its path).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013C2B2) void __thiscall LouieFontPage_Destruct(LouieFontPage* page) {
    page->~LouieFontPage();
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0013C2BA) LouieFontPage& LouieFontPage::operator=(const LouieFontPage& other) {
    m_00 = other.m_00;
    m_width = other.m_width;
    m_height = other.m_height;
    m_platform = other.m_platform;
    *m_path.Str() = *((LouieFileString&)other.m_path).Str();
    m_14 = other.m_14;
    m_crc = other.m_crc;
    return *this;
}

// ---- fonts: materials and button icons ----------------------------------------------------------
// PON_TEST: conv=thiscall args={-1|0|5|21|22} ret=int poke=0x4F000154:{0|0x40300000}
PON_FUNC(0x0013C2F7) s32 LouieFont::GetPageMaterialChecked(s32 page) {
    if (m_materialMap != NULL && page >= 0 && page < 0x16)
        return m_materialMap[page];
    return 0;
}

// PON_TEST: args={-1|0|5|9|15|16} ret=int
PON_FUNC(0x0013C315) s32 LouieFont_GetInputIconSlot(s32 input) {
    if (input < 0 || (u32)input >= 0x10)
        return -1;
    return g_louieInputIconSlots[input];
}

// map[slot of game input `input`] = original[icon of joypad input `joyInput`]; the messages'
// names are mixed up in the original.
// PON_TEST: args={0|1|9|12|-1},{-1|0|3|24|25},ptr,ptr ret=void poke=0x40200100:{7|9} poke=0x40200110:{1|9}
// PON_TEST: poke=0x40300140:{7|8} poke=0x40300104:{1|7} poke=0x40300128:{0|9}
PON_FUNC(0x0013C32E) void MapNewButtonIcon(s32 input, s32 joyInput, s32* original, s32* map) {
    if (joyInput < 0 || joyInput >= 0x19) {
        RimTrace("MapNewButtonIcon -- nInputValue (%d) out of range\n", joyInput);
        return;
    }
    s32 icon = g_louieJoyInputIcons[joyInput];
    if (icon == -1) {
        RimTrace("MapNewButtonIcon -- kInput value (%d) does not have an icon\n", joyInput);
        return;
    }
    s32 slot = LouieFont_GetInputIconSlot(input);
    if (slot == -1) {
        RimTrace("MapNewButtonIcon -- nJoyInput %d is not re-mappable\n", input);
        return;
    }
    if (map[slot] != original[icon])
        map[slot] = original[icon];
}

// PON_TEST: conv=thiscall args={0|3} ret=int poke=0x4F000154:{0|0x40300000}
PON_FUNC(0x0013C38E) s32 LouieFont::GetPageMaterial(s32 page) {
    if (m_materialMap != NULL)
        return m_materialMap[page];
    return 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00014C:{0|0x40300000} poke=0x40300000:0x002A7C14
PON_FUNC(0x0013C3A3) void LouieFont::ReleaseMaterials() {
    if (m_materials != NULL)
        m_materials->Delete(1);
}

// ---- glyphs -------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013C3B1) LouieFontGlyph::LouieFontGlyph() {
    m_id = 0;
    m_preAdvance = 0;
    m_charWidth = 0;
    m_postAdvance = 0;
    m_18 = 0;
    m_font = NULL;
    m_page = 0;
    m_x = 0;
    m_y = 0;
    memset(&m_sizeX, 0, 8);
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40100134:{0x14|0x15|0x1C}
PON_FUNC(0x0013C3E3) void LouieFontGlyph::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->Serialise(&m_id, "ID:\t");
    s->Serialise(&m_sizeX, "SizeX:\t");
    s->Serialise(&m_sizeY, "SizeY:\t");
    s->Serialise(&m_preAdvance, "PreAdvance:\t");
    s->Serialise(&m_postAdvance, "PostAdvance:\t");
    if (header->m_version > 0x14)
        s->Serialise(&m_charWidth, "CharWidth:\t");
    else
        m_charWidth = m_postAdvance;
    s->Serialise(&m_page, "FontPage:\t");
    s->Serialise(&m_x, "XCoord:\t");
    s->Serialise(&m_y, "YCoord:\t");
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013C490) LouieFontPage::LouieFontPage() : m_00(-1), m_width(-1), m_height(-1), m_platform(-1) {
    m_14 = 0;
    m_crc = -1;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void poke=0x40100134:{0x1B|0x1C} stub=0x001175C5:{0|7}
PON_FUNC(0x0013C4B6) void LouieFontPage::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s32 length = m_path.Str()->GetLength() + 1;
    s->Serialise(&length, "Font Path Length:\t");
    s->Serialise(m_path.Str()->GetBuffer(length - 1), length, "Font Path:\t");
    s->Serialise(&m_height, "Material Height:\t");
    s->Serialise(&m_width, "Material Width:\t");
    if (header->m_version > 0x1B) {
        s->Serialise(&m_platform, "Platform:\t");
        s->Serialise(&m_crc, "CRC:\t");
    }
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{2|-1|0|1|3}
PON_FUNC(0x0013C54C) BOOL LouieFontPage::IsForThisPlatform() {
    return m_platform == 2 || m_platform == -1;
}

// ---- the glyph tree (u16 keys) --------------------------------------------------------------------
// The glyph tree's out-of-line destructor (LouieFont::m_glyphs, +0x08): only EH
// unwind code calls it (0x00214CCD), so Ghidra never made it a function.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013C560) void __thiscall LouieGlyphTree_Destroy(LouieTree<LouieFontGlyph>* tree) {
    tree->Clear();
}

// Links a new red leaf by key (only the key's low 16 bits are stored) and rebalances.
// PON_TEST: conv=thiscall args=ptr,{2|4|6|8|0x10009} ret=void poke=0x4F000108:{0x4E000000|0}
// PON_TEST: poke=0x4E000000:{0|0x4E100000} poke=0x4E000004:{0|0x4E200000} poke=0x4E000010:{4|0xFFFF0006}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100010:2 poke=0x4E200000:0 poke=0x4E200004:0 poke=0x4E200010:8
PON_FUNC(0x0013C565) void LouieGlyphTree::Insert(Node* node, u16 key) {
    node->m_link.parent = NULL;
    node->m_link.right = NULL;
    node->m_link.left = NULL;
    node->m_link.colour = SUTREE_RED;
    *(u16*)&node->m_key = key;
    SUTreeNode* parent = NULL;
    SUTreeNode* cur = (SUTreeNode*)m_root;
    BOOL left = FALSE;
    while (cur != NULL) {
        left = FALSE;
        parent = cur;
        if (key < *(u16*)&((Node*)cur)->m_key) {
            cur = cur->left;
            left = TRUE;
        } else {
            cur = cur->right;
        }
    }
    if (parent == NULL)
        m_root = node;
    else if (left)
        parent->left = &node->m_link;
    else
        parent->right = &node->m_link;
    node->m_link.parent = parent;
    ((SUTreeBase*)this)->InsertFixup(&node->m_link);
}

// The first node in order (unchanged for an empty tree).
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:0x40300000 poke=0x40300008:{0|0x4E000000}
// PON_TEST: poke=0x4E000000:{0|0x4E100000} poke=0x4E100000:{0|0x4E200000} poke=0x4E200000:0
PON_FUNC(0x0013C5D0) void LouieTextIter::Begin() {
    SUTreeNode* node = ((SUTreeBase*)m_tree)->m_root;
    if (node != NULL) {
        while (node->left != NULL)
            node = node->left;
        m_node = node;
    }
}

// The glyph node constructor.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013C5E7) void* __thiscall LouieGlyphNode_Construct(void* node) {
    new (&((LouieTreeNode<LouieFontGlyph>*)node)->m_data) LouieFontGlyph;
    return node;
}

// The page list's node destructor.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0013C5F6) SULinkNode<LouieFontPage>::~SULinkNode() {
}

// The first 16 game inputs' icons follow the controller configuration (fonts with at least
// 19 pages, i.e. the button fonts).
// PON_TEST: conv=thiscall ret=void poke=0x002FBE10:{0|0x40300000|0x40300000} poke=0x4F000154:{0|0x40400000|0x40400000}
// PON_TEST: poke=0x4F000144:{0x13|0x12|0x20}
PON_FUNC(0x0013C5FE) void LouieFont::RemapButtonIcons() {
    s32* config = g_louieFontControllerConfig_002FBE10;
    if (config == NULL || m_materialMap == NULL || m_pages.m_count < 0x13)
        return;
    for (s32 i = 0; i < 0x10; i++)
        MapNewButtonIcon(i, config[i], m_iconMaterials, m_materialMap);
}

// "FontMapArray": the pages' CRCs; the first 25 are kept as the icons' originals, then the
// icons are remapped (the old array is freed even when there are no pages).
// PON_TEST: conv=thiscall ret=void use=pages poke=0x4F000154:{0|0x40500000} poke=0x4F000144:{0|2|0x20}
// PON_TEST: poke=0x002EFB0C:0x7C200000 poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40600000}
PON_FUNC(0x0013C63B) void LouieFont::BuildMaterialMap() {
    if (m_materialMap != NULL)
        g_pfnFree(m_materialMap);
    if (m_pages.m_count == 0)
        return;
    u32 size = m_pages.m_count << 2;
    m_materialMap = (s32*)g_pfnAlloc(size, "FontMapArray");
    LouieFontPageList::Node* node = m_pages.m_head;
    if (node != NULL) {
        s32 i = 0;
        do {
            LouieFontPageList::Node* cur = node;
            node = node->m_next;
            m_materialMap[i] = cur->m_data.m_crc;
            i++;
        } while (node != NULL);
    }
    memset(m_iconMaterials, 0, sizeof(m_iconMaterials));
    if (size >= 0x64)
        size = 0x64;
    memcpy(m_iconMaterials, m_materialMap, size);
    RemapButtonIcons();
}

// PON_TEST: conv=thiscall args={2|4|6|8|5|0x10004} ret=ptr poke=0x4F000108:{0x4E000000|0}
// PON_TEST: poke=0x4E000000:{0|0x4E100000} poke=0x4E000004:{0|0x4E200000} poke=0x4E000010:{4|0xFFFF0006}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100010:2 poke=0x4E200000:0 poke=0x4E200004:0 poke=0x4E200010:8
PON_FUNC(0x0013C6BA) LouieGlyphTree::Node* LouieGlyphTree::FindNode(u16 key) {
    Node* node = m_root;
    while (node != NULL) {
        u16 k = *(u16*)&node->m_key;
        if (k == key)
            break;
        if (k <= key)
            node = (Node*)node->m_link.right;
        else
            node = (Node*)node->m_link.left;
    }
    return node;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40300000} poke=0x4F000114:{0|0x40400000}
// PON_TEST: poke=0x40400000:{0|0x40500000} poke=0x40400014:0
template <> PON_FUNC(0x0013C6DA) void LouieTree<LouieFontGlyph>::Clear() {
    ClearBody();
}

// Trivial nodes: plain `new[]` and the non-EH vector constructor iterator.
// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x0013C71F) void LouieTree<LouieFontGlyph>::AllocNodes(Node** out, s32 count) {
    Node* nodes = (Node*)operator new(count << 6, LOUIEFONT_SUTREE_FILE, 950);
    if (nodes != NULL)
        VectorConstructorIterator_00011087(nodes, sizeof(Node), count, (void*)LouieGlyphNode_Construct);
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

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000108:{0|5} stub=0x00046D5B:{0x40500000|0}
template <> PON_FUNC(0x0013C7B7) LouieFontPageList::Node* LouieFontPageList::NewNode(Node* prev, Node* next, const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x0013C810) void LouieTree<LouieFontGlyph>::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args=ptr,{2|7} ret=ptr stub=0x0013C6BA:{0|0x4E000000}
PON_FUNC(0x0013C831) LouieTextIter* LouieGlyphTree::Find(LouieTextIter* result, u16 key) {
    Node* node = FindNode(key);
    if (node != NULL) {
        result->m_node = &node->m_link;
        result->m_tree = this;
    } else {
        result->m_node = NULL;
        result->m_tree = NULL;
    }
    return result;
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:{0|0x4E300000} poke=0x4E100014:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013C858) void LouieTree<LouieFontGlyph>::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x0013C7B7:{0x40500000}
template <> PON_FUNC(0x0013C8EC) LouieFontPage* LouieFontPageList::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0x40300000|0} poke=0x40300000:{0x40310000|0} poke=0x40310000:0
template <> PON_FUNC(0x0013C914) void LouieFontPageList::Clear() {
    ClearBody();
}

// The glyph of character `c` in font `font` (the first font / glyph when missing).
// PON_TEST: conv=thiscall args=int,{0x41|0x10041} ret=ptr stub=0x000F7E2F:this out=0x000F7E2F:0:{0x4E000000|0}
// PON_TEST: out=0x000F7E2F:0@4:{0x4F000100} poke=0x4F000108:0x4E000000 poke=0x4E000000:0 poke=0x4E000010:3
// PON_TEST: stub=0x0013C831:this out=0x0013C831:0:{0x4E100000|0} out=0x0013C831:0@4:{0x4E00001C}
// PON_TEST: poke=0x4E000024:0x4E100000 poke=0x4E100000:0 execute=0x0013C5D0
PON_FUNC(0x0013C944) LouieFontGlyph* LouieFontSource::GetGlyph(s32 font, u16 c) {
    LouieTextIter it;
    m_fonts.Find(&it, font);
    if (it.m_node == NULL)
        it.Begin();
    LouieGlyphTree* glyphs = &((LouieFontTree::Node*)it.m_node)->m_data.m_glyphs;
    glyphs->Find(&it, c);
    if (it.m_node == NULL) {
        it.m_node = NULL;
        it.m_tree = glyphs;
        it.Begin();
    }
    return &((LouieTreeNode<LouieFontGlyph>*)it.m_node)->m_data;
}

// "treefree": the overflow chain this -> 0x4E100000 -> 0x4E200000 (Grow stubbed).
// PON_FIXTURE treefree: poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_FIXTURE treefree: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1}
// PON_FIXTURE treefree: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1}
// PON_TEST: conv=thiscall ret=ptr use=treefree out=0x0013C858:ecx@0x10:{0x4E0000C0}
template <> PON_FUNC(0x0013C998) LouieTree<LouieFontGlyph>::Node* LouieTree<LouieFontGlyph>::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// The page list's out-of-line destructor.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0013C9DE) void __thiscall LouieFontPageList_Destroy(LouieFontPageList* list) {
    list->Clear();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000154:{0|0x40300000} poke=0x002EFB0C:0x7C200000
PON_FUNC(0x0013C9E3) LouieFont::~LouieFont() {
    if (m_materialMap != NULL)
        g_pfnFree(m_materialMap);
    ReleaseMaterials();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013CA41) LouieFont::LouieFont() : m_id(-1) {
    m_pointSize = 0;
    m_numPages = 0;
    m_materialWidth = 0;
    m_materialHeight = 0;
    m_maxTextHeight = 0;
    m_materials = NULL;
    m_materialIndex = -1;
    m_materialMap = NULL;
}

// Name, bit depth (32, not kept), glyph count, sizes, the pages for this platform (version >
// 20; their count is the list's from version 28 on, else NumFontPages), the material size and
// the glyphs (read ones point back to the font). Returns the font's id.
// The serialiser's mode is read for real (IsReading / IsWriting run), so it stays the same.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int poke=0x40100134:{0x14|0x15|0x1C|0x1C} execute=0x00118196,0x0011818F
// PON_TEST: poke=0x40000104:0x40700000 poke=0x40700004:{0|1|0x101} out=0x001184D9:0:{2|1|0} stub=0x0013C54C:{0|1} use=pages
// PON_TEST: stub=0x0013C998:{0x40800000|0x40810000} stub=0x0013C8EC:{0x40900000}
// PON_TEST: poke=0x4F000110:{0x40A00000|0} poke=0x40A00000:0 poke=0x40A00004:0 poke=0x40A00008:0 poke=0x40A00010:3
// PON_TEST: execute=0x0013C5D0,0x0013FFAC,0x00117848
PON_FUNC(0x0013CAAA) s32 LouieFont::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s32 length;
    s32 bitDepth;
    s32 glyphCount;
    if (s->IsWriting())
        length = m_name.Str()->GetLength() + 1;
    s->Serialise(&length, "NameLength:\t");
    s->Serialise(m_name.Str()->GetBuffer(length - 1), length, "Name:\t");
    LouieFont_DebugHook_00023ECD(this);
    if (s->IsWriting())
        bitDepth = 0x20;
    s->Serialise(&bitDepth, "BitDepth:\t");
    if (s->IsWriting())
        glyphCount = m_glyphs.GetTotalCount();
    s->Serialise(&glyphCount, "NumChrs:\t");
    m_glyphs.AddBlock(glyphCount);
    s->Serialise(&m_pointSize, "PointSize:\t");
    s->Serialise(&m_numPages, "NumFontPages:\t");
    if (header->m_version > 0x14) {
        s->Serialise(&m_maxTextHeight, "MaxTextHeight:\t");
        s->BeginBlock("Begin Font Pages");
        s32 pages;
        if (header->m_version > 0x1B) {
            pages = m_pages.m_count;
            s->Serialise(&pages, "Num Font LMTs:\t");
        } else {
            pages = m_numPages;
        }
        LouieFontPageList::Node* node = NULL;
        if (!s->IsReading())
            node = m_pages.m_head;
        LouieFontPage page;
        for (s32 i = 0; i < pages; i++) {
            LouieFontPage* p;
            if (s->IsReading()) {
                p = &page;
            } else {
                p = &node->m_data;
                node = node->m_next;
            }
            p->Serialise(s, header);
            if (s->IsReading() && page.IsForThisPlatform())
                *m_pages.AddTail("LouieFontPageList") = page;
        }
        s->EndBlock("End Font Pages");
    }
    s->Serialise(&m_materialWidth, "Material Width:\t");
    s->Serialise(&m_materialHeight, "Material Height:\t");
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_glyphs;
    it.Begin();
    for (s32 i = 0; i < glyphCount; i++) {
        LouieTreeNode<LouieFontGlyph>* node;
        LouieFontGlyph* glyph;
        if (s->IsReading()) {
            node = m_glyphs.GetFreeNode();
            m_glyphs.m_count++;
            glyph = &node->m_data;
        } else {
            glyph = &((LouieTreeNode<LouieFontGlyph>*)it.m_node)->m_data;
        }
        glyph->Serialise(s, header);
        if (s->IsReading()) {
            glyph->m_font = this;
            m_glyphs.Insert(node, (u16)glyph->m_id);
        }
        it.Next(0);
    }
    return m_id;
}

// The font tree's node constructor.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013CD17) void* __thiscall LouieFontNode_Construct(void* node) {
    new (&((LouieTreeNode<LouieFont>*)node)->m_data) LouieFont;
    return node;
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x0013CD26) void LouieFontTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieFontNode_Construct, LouieFontNode_Destruct);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x0013CDD7) void LouieFontTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0013CDF8) LouieFontSource::LouieFontSource() {
    m_version = 0;
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: poke=0x4E100000:{0|0x4E300000} poke=0x4E100014:0 stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x0013CE16) void LouieFontTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// PON_TEST: conv=thiscall ret=ptr use=treefree out=0x0013CE16:ecx@0x10:{0x4E0000C0}
template <> PON_FUNC(0x0013CEAA) LouieFontTree::Node* LouieFontTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// Reads (or writes) a "LouieFontSource" file (version 28; newer: -1) into a new font (its id
// one more than the last font's) or the existing font `key`; returns the font's id. Reading
// into an existing font inserts `key` as if it were the node (an original bug; the game
// always passes existing = 0).
// PON_TEST: conv=thiscall args=ptr,{0|0|1|1},{-1|3},ptr ret=int shallow=0x001186F6 execute=0x001181A4
// PON_TEST: poke=0x40000104:0x40700000 poke=0x40700000:0x002A0C74 poke=0x40700004:{0|1} out=0x00117D1E:0:{0x1C|0x1D}
// PON_TEST: stub=0x00118196:{0|1} stub=0x0011818F:{1|0} stub=0x0013CEAA:{0x4E300000} stub=0x000F7E2F:this
// PON_TEST: out=0x000F7E2F:0:{0x4E400000} execute=0x0013FF94 poke=0x4F000108:{0x4E000000|0} poke=0x4E000004:0
// PON_TEST: poke=0x4E000018:{4|9} poke=0x40300100:0x4E300014 poke=0x4E300018:0x4E300018
PON_FUNC(0x0013CEF0) s32 LouieFontSource::Serialise(sfSerialiser* s, s32 existing, s32 key, LouieFont** font) {
    LouieFontTree::Node* node;
    if (existing != 0) {
        if (key == -1)
            return -1;
        LouieTextIter it;
        node = (LouieFontTree::Node*)m_fonts.Find(&it, key)->m_node;
    } else {
        node = m_fonts.GetFreeNode();
        m_fonts.m_count++;
        key = (s32)node;
    }
    *font = &node->m_data;
    sfFileHeader header;
    if (s->IsWriting()) {
        header.m_version = 0x1C;
        header.SetFileIdentifier("LouieFontSource");
    }
    header.Serialise(s);
    m_version = header.m_version;
    if (header.m_version > 0x1C)
        return -1;
    if (s->IsReading()) {
        (*font)->m_glyphs.ReleaseAll();
        LouieFontTreeIter last;
        last.m_node = NULL;
        last.m_tree = this;
        last.Last();
        if (last.m_node != NULL)
            (*font)->m_id = ((LouieFontTree::Node*)last.m_node)->m_data.m_id + 1;
        else
            (*font)->m_id = 0;
    }
    (*font)->Serialise(s, &header);
    if (s->IsReading())
        m_fonts.Insert((LouieFontTree::Node*)key, (*font)->m_id);
    return (*font)->m_id;
}

// Loads a font file (its texture library too, for new fonts) and frees the read buffer.
// PON_TEST: conv=thiscall args=ptr,{0},int,ptr ret=int poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40600000}
// PON_TEST: poke=0x002EFB0C:0x7C200000 poke=0x002EB708:0x40300000 stub=0x001572E0:{0x100}
// PON_TEST: out=0x00139703:1:{0x40500000} out=0x00139703:2:{3} poke=0x40300100:{0|0x40800000}
// PON_TEST: out=0x0013CEF0:3:{0x40800000|0}
PON_FUNC(0x0013CFE5) s32 LouieFontSource::LoadFile(const char* name, s32 existing, s32 key, LouieFont** font) {
    LouieMaterialLib* materials = NULL;
    s32 index;
    if (existing == 0)
        Louie_LoadMaterialsForPath(name, &materials, &index);
    u32 size = File_GetSize_001572E0(name, true);
    void* data = g_pfnMemAlign(0x40, size, "louie_font_file");
    CSingleton<CDiskManFront>::getInstance()->requestRead(8, name, 0, 0, data, size, 0, NULL, NULL, 0, NULL, TRUE, 1);
    u32 block[5];
    sfFileDataBlock_Construct_00117B53(block);
    sfFileDataBlock_Open_00117BB0(block, (u8*)data, size, g_sfOpenModeRead_002A0B30);
    sfSerialiser s((sfFileBase*)block, 0, 1);
    s32 id = Serialise(&s, existing, key, font);
    if (*font != NULL) {
        (*font)->m_materials = materials;
        (*font)->m_materialIndex = index;
    }
    g_pfnFree(data);
    return id;
}

// PON_TEST: conv=thiscall args=ptr,int,int,ptr ret=int
PON_FUNC(0x0013D0DA) s32 LouieFontSource::LoadFile(SUString* name, s32 existing, s32 key, LouieFont** font) {
    return LoadFile(name->GetBuffer(0), existing, key, font);
}
