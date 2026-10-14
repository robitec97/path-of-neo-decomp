// LouieTextSource.cpp - Z:\M3\Code\Louie\LouieTextSource.cpp (0x00147582-0x001480CA):
// the Louie text tables. See LouieTextSource.h.
//
// Bounds: the file's .rdata starts with "\force_subtitle_on" (0x002A98DC, used
// by ParseTags) right after the render objects' vftables and ends with
// "louie_text_file"; the code from 0x00147582 up to LouieViewport.cpp
// (0x001480CB, the viewport's cache) uses only these types.
#include "Louie/LouieTextSource.h"

#include <pon/crt.h>

#include "NoisePilot3/unknown/DiskManFront.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/SUList.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

extern "C" {
void* memmove(void* dst, const void* src, unsigned int size);
}

#define LOUIETEXTSOURCE_FILE "Z:\\M3\\Code\\Louie\\LouieTextSource.cpp"
#define SUTREE_FILE "z:/m3/code/SU/SUTree.h"
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

inline void* operator new(unsigned int, void* p) throw() {
    return p;
}

// ---- externals ----------------------------------------------------------------------------------
PON_REF(0x0013C5D0, &LouieTextIter::Begin);
PON_REF(0x0013FFAC, &LouieTextIter::Next);
PON_REF(0x0011786C, &SUTreeBase::InsertFixup);
template <> void LouieTextTree::Clear();
template <> void LouieTextGroupTree::Clear();
template <> s32 LouieTextTree::GetTotalCount();
template <> s32 LouieTextGroupTree::GetTotalCount();
template <> LouieTextIter* LouieTextTree::Find(LouieTextIter* result, s32 key);
template <> void LouieTextGroupTree::Insert(Node* node, s32 key);
PON_REF(0x0013A8B8, &LouieTextTree::Clear);
PON_REF(0x0013C10A, &LouieTextGroupTree::Clear);
PON_REF(0x000A8DC3, &LouieTextTree::GetTotalCount);
PON_REF(0x000A8DC3, &LouieTextGroupTree::GetTotalCount);
PON_REF(0x000F7E2F, &LouieTextTree::Find);
PON_REF(0x0014769E, &LouieTextGroupTree::Insert);
// The node destructors (~SUString / ~LouieTextGroup of the payload; LouieFile.cpp area).
void __thiscall LouieTextNode_Destruct_001394F9(void* node);
void __thiscall LouieTextGroupNode_Destruct_0013B67D(void* node);
PON_REF(0x001394F9, &LouieTextNode_Destruct_001394F9);
PON_REF(0x0013B67D, &LouieTextGroupNode_Destruct_0013B67D);
// Builds "...\Text\<name>" (LouieFile.cpp area).
void Louie_MakeTextPath_00138844(char* path, const char* name);
PON_REF(0x00138844, &Louie_MakeTextPath_00138844);
// The empty debug hook (0x00023ECD; called with and without arguments).
void DebugHook_00023ECD(...);
PON_REF(0x00023ECD, &DebugHook_00023ECD);
u32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
void __thiscall sfFileDataBlock_Construct_00117B53(void* self);
PON_REF(0x00117B53, &sfFileDataBlock_Construct_00117B53);
bool __thiscall sfFileDataBlock_Open_00117BB0(void* self, u8* data, int size, int mode);
PON_REF(0x00117BB0, &sfFileDataBlock_Open_00117BB0);

// Leading tags of a text: "\force_subtitle_on" (the subtitle overlay shows such
// texts even with subtitles off).
PON_DATA(0x002D863C) const char* g_louieTextTags[1] = {"\\force_subtitle_on"};
PON_DATA(0x002D8640) s32 g_louieTextTagCount = 1;

// ---- test fixtures ------------------------------------------------------------------------------
// `this` = 0x4F000100. "groups": the group tree at `this` (root +8) with two
// group nodes (0x4E000000 root, 0x4E100000 its right child) whose text trees
// (+0x28) hold nodes 0x4E200000 (key 5, right child 0x4E300000 key 0x76) or are empty.
// PON_FIXTURE groups: poke=0x4F000108:{0x4E000000|0x4E000000|0}
// PON_FIXTURE groups: poke=0x4E000000:0 poke=0x4E000004:0x4E100000 poke=0x4E000008:0 poke=0x4E000010:3
// PON_FIXTURE groups: poke=0x4E000018:{-1|7} poke=0x4E000048:{3|1} poke=0x4E000030:{0x4E200000|0}
// PON_FIXTURE groups: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100008:0x4E000000 poke=0x4E100010:9
// PON_FIXTURE groups: poke=0x4E100018:{4|-1} poke=0x4E100048:{9|3} poke=0x4E100030:{0|0x4E200000}
// PON_FIXTURE groups: poke=0x4E200000:0 poke=0x4E200004:{0x4E300000|0} poke=0x4E200008:0 poke=0x4E200010:{5|1}
// PON_FIXTURE groups: poke=0x4E300000:0 poke=0x4E300004:0 poke=0x4E300008:0x4E200000 poke=0x4E300010:{0x76|8}
// PON_FIXTURE groups: execute=0x0013C5D0,0x0013FFAC,0x00117848

// ==== LouieText ====================================================================================

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00147582) void LouieTextGroup::SetFontFile(LouieString file) {
    char path[260];
    Louie_MakeTextPath_00138844(path, file.m_str);
    m_fontFile = path;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001475D4) LouieText::LouieText() {
    m_soundId = -1;
    m_flags = 0;
}

// Whether the text starts with `tag` (an empty text never matches a tag).
// PON_TEST: args=ptr,ptr,{0|1|2|3} ret=int poke=0x40000100:{0x00620061|0x00000061|0} poke=0x40000104:{0x00000063|0x00640063}
// PON_TEST: poke=0x40100100:{0x00636261|0x00006261|0x00646261}
PON_FUNC(0x001475E8) BOOL LouieText_MatchTag(u16* text, const char* tag, s32 length) {
    s32 i = 0;
    if (text[0] != 0) {
        for (; i < length; i++) {
            if ((s32)tag[i] != (s32)text[i])
                return FALSE;
        }
    }
    return i == length;
}

// Removes each known tag the text starts with and records it in m_flags.
// PON_TEST: conv=thiscall ret=void poke=0x002D8640:{0|1|1} stub=0x0011764F:{0x40300000}
// PON_TEST: stub=0x001475E8:{0|1} stub=0x001175CE:{20|18} poke=0x4F000108:{0|5}
PON_FUNC(0x0014761E) void LouieText::ParseTags() {
    for (s32 i = 0; i < g_louieTextTagCount; i++) {
        u16* buffer = m_text.GetBufferW(0);
        s32 tagLength = strlen(g_louieTextTags[i]);
        if (LouieText_MatchTag(buffer, g_louieTextTags[i], tagLength)) {
            m_flags |= 1 << i;
            memmove(buffer, buffer + tagLength, (m_text.GetLengthW() - tagLength) * 2 + 2);
        }
    }
}

// ==== the SUTree.h template part (int keys) ===========================================================

template <class T>
inline void LouieTreeInsertBody(LouieTree<T>* tree, LouieTreeNode<T>* node, s32 key) {
    node->m_link.parent = NULL;
    node->m_link.right = NULL;
    node->m_link.left = NULL;
    node->m_link.colour = SUTREE_RED;
    node->m_key = key;
    SUTreeNode* parent = NULL;
    SUTreeNode* cur = (SUTreeNode*)tree->m_root;
    if (cur == NULL) {
        tree->m_root = node;
    } else {
        BOOL left;
        do {
            left = FALSE;
            parent = cur;
            if (key < ((LouieTreeNode<T>*)cur)->m_key) {
                cur = cur->left;
                left = TRUE;
            } else {
                cur = cur->right;
            }
        } while (cur != NULL);
        if (left)
            parent->left = &node->m_link;
        else
            parent->right = &node->m_link;
    }
    node->m_link.parent = parent;
    ((SUTreeBase*)tree)->InsertFixup(&node->m_link);
}

// Links a new node by key (red leaf) and rebalances. Also the group tree's (folded).
// PON_TEST: conv=thiscall args=ptr,{-1|3|4|5|9|2|8} ret=void poke=0x4F000108:{0x4E000000|0}
// PON_TEST: poke=0x4E000000:{0|0x4E100000} poke=0x4E000004:{0|0x4E200000} poke=0x4E000010:{4|6}
// PON_TEST: poke=0x4E100000:0 poke=0x4E100004:0 poke=0x4E100010:2 poke=0x4E200000:0 poke=0x4E200004:0 poke=0x4E200010:8
template <> PON_FUNC(0x0014769E) void LouieTextTree::Insert(Node* node, s32 key) {
    LouieTreeInsertBody(this, node, key);
}

template <class T>
inline void LouieTreeAllocBody(LouieTree<T>* tree, LouieTreeNode<T>** out, s32 count, SUVectorCtor ctor,
                               SUVectorDtor dtor) {
    typedef LouieTreeNode<T> Node;
    s32* block = (s32*)operator new(count * sizeof(Node) + 4, SUTREE_FILE, 950);
    Node* nodes;
    if (block == NULL) {
        nodes = NULL;
    } else {
        nodes = (Node*)(block + 1);
        *block = count;
        SU_EhVectorConstructorIterator(nodes, sizeof(Node), count, ctor, dtor);
    }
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
    tree->m_capacity += count;
}

template <class T>
inline void LouieTreeAddBlockBody(LouieTree<T>* tree, s32 count) {
    if (count != 0) {
        tree->AllocNodes(&tree->m_pool, count);
        tree->m_canGrow = 0;
        tree->m_free = tree->m_pool;
    }
}

template <class T>
inline void LouieTreeGrowBody(LouieTree<T>* tree, s32 count) {
    if (tree->m_pool == NULL) {
        tree->AddBlock(count);
    } else if (tree->m_next != NULL) {
        tree->m_next->Grow(count);
    } else {
        LouieTree<T>* next = new (SUTREE_FILE, 0x2A6) LouieTree<T>;
        tree->m_next = next;
        next->AddBlock(count);
        tree->m_next->m_canGrow = 1;
    }
}

template <class T>
inline LouieTreeNode<T>* LouieTreeGetFreeNodeBody(LouieTree<T>* tree) {
    for (;;) {
        if (tree->m_free != NULL) {
            LouieTreeNode<T>* node = tree->m_free;
            tree->m_free = (LouieTreeNode<T>*)node->m_link.right;
            node->m_link.parent = NULL;
            node->m_link.right = NULL;
            node->m_link.left = NULL;
            return node;
        }
        if (tree->m_next != NULL) {
            tree = tree->m_next;
        } else {
            if (tree->m_canGrow == 0)
                return NULL;
            tree->Grow(tree->m_growBy);
            tree->m_canGrow = 1;
        }
    }
}

// The node constructors / destructors passed to the vector iterators.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0014774A) LouieTreeNode<LouieText>* __thiscall LouieTextNode_Construct(LouieTreeNode<LouieText>* node) {
    new (&node->m_data) LouieText;
    return node;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00147B1C) LouieTreeNode<LouieTextGroup>* __thiscall LouieTextGroupNode_Construct(
    LouieTreeNode<LouieTextGroup>* node) {
    new (&node->m_data) LouieTextGroup;
    return node;
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x0014780A) void LouieTextTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieTextNode_Construct,
                       (SUVectorDtor)LouieTextNode_Destruct_001394F9);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x001479A8) void LouieTextTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x001479C9) void LouieTextTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// Overflow chain: this (0x4F000100) -> 0x4E100000 -> 0x4E200000. Grow is
// stubbed; its argument (m_growBy) is poked with the address of the block's
// m_free, so the stub's out= value gives the block a free node.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x001479C9:0:{0x4E0000C0}
template <> PON_FUNC(0x00147AD6) LouieTextTree::Node* LouieTextTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// PON_TEST: conv=thiscall args=ptr,{1|2|3} ret=void stub=0x00046D5B:{0x4E000000|0x4E000000|0}
template <> PON_FUNC(0x00147B2B) void LouieTextGroupTree::AllocNodes(Node** out, s32 count) {
    LouieTreeAllocBody(this, out, count, (SUVectorCtor)LouieTextGroupNode_Construct,
                       (SUVectorDtor)LouieTextGroupNode_Destruct_0013B67D);
}

// PON_TEST: conv=thiscall args={0|2} ret=void
template <> PON_FUNC(0x00147DD0) void LouieTextGroupTree::AddBlock(s32 count) {
    LouieTreeAddBlockBody(this, count);
}

// PON_TEST: conv=thiscall args={4|10} ret=void poke=0x4F000100:{0|0x4E000000|0x4E000000} poke=0x4F000114:{0|0x4E100000}
// PON_TEST: stub=0x00046D5B:{0x4E200000|0}
template <> PON_FUNC(0x00147DF1) void LouieTextGroupTree::Grow(s32 count) {
    LouieTreeGrowBody(this, count);
}

// Overflow chain: this (0x4F000100) -> 0x4E100000 -> 0x4E200000. Grow is
// stubbed; its argument (m_growBy) is poked with the address of the block's
// m_free, so the stub's out= value gives the block a free node.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4E000000} poke=0x4F000114:{0|0x4E100000} poke=0x4F000118:{0|1}
// PON_TEST: poke=0x4E100010:{0|0x4E000040} poke=0x4E100014:{0|0x4E200000} poke=0x4E100018:{0|1} poke=0x4E10001C:0x4E100010
// PON_TEST: poke=0x4E200010:{0|0x4E000080} poke=0x4E200014:0 poke=0x4E200018:{0|1} poke=0x4E20001C:0x4E200010
// PON_TEST: poke=0x4F00011C:0x4F000110 out=0x00147DF1:0:{0x4E0000C0}
template <> PON_FUNC(0x00147E85) LouieTextGroupTree::Node* LouieTextGroupTree::GetFreeNode() {
    return LouieTreeGetFreeNodeBody(this);
}

// ==== LouieTextSource ================================================================================

// PON_TEST: conv=thiscall ret=void poke=0x4F000124:{0|0x4E000000}
PON_FUNC(0x00147706) LouieTextSource::~LouieTextSource() {
    SUString* missing = m_missing;
    if (missing != NULL) {
        ((LouieString*)missing)->~LouieString();
        operator delete(missing);
    }
}

// The font id of a group (0 if there is no such group).
// PON_TEST: conv=thiscall args={3|9|1|4} ret=int use=groups
PON_FUNC(0x00147759) s32 LouieTextSource::GetFontId(s32 group) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_groups;
    it.Begin();
    while (it.m_node != NULL) {
        LouieTreeNode<LouieTextGroup>* node = (LouieTreeNode<LouieTextGroup>*)it.m_node;
        if (node->m_data.m_id == group)
            return node->m_data.m_fontId;
        it.Next(0);
    }
    return 0;
}

// PON_TEST: conv=thiscall ret=int use=groups
PON_FUNC(0x00147791) s32 LouieTextSource::NextGroupId() {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_groups;
    s32 id = -1;
    it.Begin();
    while (it.m_node != NULL) {
        s32 groupId = ((LouieTreeNode<LouieTextGroup>*)it.m_node)->m_data.m_id;
        if (id < groupId)
            id = groupId;
        it.Next(0);
    }
    return id + 1;
}

// `this` is a group: its text tree is at +0x14 (nodes poked as in "groups").
// PON_TEST: conv=thiscall ret=int execute=0x0013C5D0,0x0013FFAC,0x00117848 poke=0x4F00011C:{0x4E200000|0}
// PON_TEST: poke=0x4E200000:0 poke=0x4E200004:{0x4E300000|0} poke=0x4E200008:0 poke=0x4E200010:{5|1|-3}
// PON_TEST: poke=0x4E300000:0 poke=0x4E300004:0 poke=0x4E300008:0x4E200000 poke=0x4E300010:{0x76|8|-9}
PON_FUNC(0x001477CC) s32 LouieTextGroup::NextTextId() {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_texts;
    s32 id = -1;
    it.Begin();
    while (it.m_node != NULL) {
        s32 key = ((LouieTreeNode<LouieText>*)it.m_node)->m_key;
        if (id < key)
            id = key;
        it.Next(0);
    }
    return id + 1;
}

// The text of (id, group); text 0x76 of the group when the id is missing. A
// group that has neither gives its first text (an empty group the address 0x14:
// the iterator's node plus the payload offset); without the group, an empty
// string (created on first use) and a warning.
// PON_TEST: conv=thiscall args={5|0x76|8|2},{3|9|1|4} ret=ptr seeds=128 use=groups
// PON_TEST: stub=0x000F7E2F:{0x40500000|0x40500010} poke=0x40500000:{0|0x4E200000} poke=0x40500010:{0|0x4E300000}
// PON_TEST: poke=0x4F000124:{0|0x4E400000} stub=0x00046D5B:{0x4E500000|0}
PON_FUNC(0x001478AD) SUString* LouieTextSource::GetText(s32 id, s32 group) {
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_groups;
    LouieText* text = NULL;
    it.Begin();
    if (it.m_node != NULL) {
        do {
            LouieTreeNode<LouieTextGroup>* node = (LouieTreeNode<LouieTextGroup>*)it.m_node;
            if (node->m_data.m_id == group) {
                LouieTextIter first;
                first.m_node = NULL;
                first.m_tree = &node->m_data.m_texts;
                first.Begin();
                text = &((LouieTreeNode<LouieText>*)first.m_node)->m_data;
                LouieTextIter found;
                SUTreeNode* hit = node->m_data.m_texts.Find(&found, id)->m_node;
                if (hit == NULL) {
                    LouieTextIter fallback;
                    hit = node->m_data.m_texts.Find(&fallback, 0x76)->m_node;
                }
                if (hit != NULL) {
                    text = &((LouieTreeNode<LouieText>*)hit)->m_data;
                    break;
                }
            }
            it.Next(0);
        } while (it.m_node != NULL);
        if (text != NULL)
            return &text->m_text;
    }
    if (m_missing == NULL) {
        LouieString* missing = new (LOUIETEXTSOURCE_FILE, 100) LouieString;
        KEEP_NULL_CHECK();
        m_missing = missing->Str();
        m_missing->Empty();
    }
    SUString* result = m_missing;
    RimTrace("Warning:  Text not found.  Text ID %d, Group ID %d\n", id, group);
    return result;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00147A5D) LouieTextSource::LouieTextSource() {
    m_version = 0;
    m_missing = NULL;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00147A7F) LouieTextGroup::LouieTextGroup() {
    m_fontId = -1;
    m_0C = -1;
    m_id = -1;
}

// Reads (or writes) a group: language name, font file, then its texts (ids
// from the file since version 26, else numbered; leading tags stripped).
// GetFreeNode returning -0x14 gives a NULL text (the original tests it).
// PON_TEST: conv=thiscall args=ptr,ptr ret=bool seeds=128 stub=0x000A8DC3:{0|1|2|3} stub=0x0011818F:{0|1|1}
// PON_TEST: stub=0x00147AD6:{0x4E000000|0x4E000000|0xFFFFFFEC} poke=0x40100134:{0x19|0x1A|0x1C}
// PON_TEST: out=0x001184D9:0:{1|3|5}
// The font file passed by value is built by the (stubbed) copy constructor:
// PON_TEST: argmask=0x00147582:0:0
PON_FUNC(0x00147BCE) u8 LouieTextGroup::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s->BeginBlock("Begin LouieText Data");
    s32 length = m_langName.GetLength() + 1;
    s->Serialise(&length, "LangNameLength:\t\t");
    s->Serialise(m_langName.GetBuffer(length), length, "LangName:\t\t");
    DebugHook_00023ECD();
    length = m_fontFile.GetLength() + 1;
    s->Serialise(&length, "FontFileLength:\t\t");
    s->Serialise(m_fontFile.GetBuffer(length), length, "FontFile:\t\t");
    SetFontFile(*(LouieString*)&m_fontFile);
    s32 count = m_texts.GetTotalCount();
    s->Serialise(&count, "NumLouieTexts:\t");
    m_texts.AddBlock(count);
    s->BeginBlock("Begin LouieTextList Data");
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_texts;
    it.Begin();
    for (s32 i = 0; i < count; i++) {
        if (s->IsReading()) {
            LouieTextTree::Node* node = m_texts.GetFreeNode();
            m_texts.m_count++;
            LouieText* text = &node->m_data;
            s32 id;
            if (header->m_version < 0x1A) {
                id = NextTextId();
            } else {
                s->Serialise(&id, "Text ID:\t");
                s->Serialise(&text->m_soundId, "Sound ID:\t");
            }
            m_texts.Insert(node, id);
            text->m_text.Empty();
            __asm__("" : "+r"(text));   // the original tests the text after using it
            if (text != NULL) {
                s32 textLength = text->m_text.GetLengthW() + 1;
                s->Serialise(&textLength, "TextLength:\t\t");
                s->Serialise(text->m_text.GetBufferW(textLength - 1), textLength * 2, "Text:\t\t");
                DebugHook_00023ECD(text->m_text.GetBuffer(0), "GlyphText");
                if (s->IsReading())
                    text->ParseTags();
            }
        }
        it.Next(0);
    }
    s->EndBlock("End LouieTextList Data");
    s->EndBlock("End LouieText Data");
    return 1;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr stub=0x00147E85:{0x4E000000} stub=0x00147791:{0|7}
PON_FUNC(0x00147ECB) LouieTextGroup* LouieTextSource::AddGroup(s32* id) {
    LouieTextGroupTree::Node* node = m_groups.GetFreeNode();
    m_groups.m_count++;
    s32 next = NextGroupId();
    *id = next;
    node->m_data.m_id = next;
    m_groups.Insert(node, *id);
    return &node->m_data;
}

// Reads (or writes) a "Glyph" file (version 28 when writing; newer versions are refused).
// The header's version is read by sfFileHeader::Serialise (run shallow) through
// the stream's virtual SerialiseInt (sfStreamBinary 0x00117D1E), whose stub
// writes it.
// PON_TEST: conv=thiscall args=ptr,int ret=int seeds=128 use=groups shallow=0x001186F6 execute=0x001181A4
// PON_TEST: poke=0x40000104:0x40700000 poke=0x40700000:0x002A0C74 poke=0x40700004:{0|1} poke=0x4070000C:{0|1}
// PON_TEST: out=0x00117D1E:0:{0x19|0x1C|0x1D} stub=0x00118196:{0|1} stub=0x0011818F:{0|1} stub=0x000A8DC3:{0|1|3}
// PON_TEST: stub=0x00147ECB:{0x4E500000|0x4E600000} deref=0x00147BCE:1:0x32 deref=0x00147BCE:1@0x34:4
PON_FUNC(0x00147EFB) s32 LouieTextSource::Serialise(sfSerialiser* s, s32 a2) {
    sfFileHeader header;
    s32 id = -1;
    if (s->IsWriting()) {
        header.m_version = 0x1C;
        header.SetFileIdentifier("Glyph");
    }
    header.Serialise(s);
    m_version = header.m_version;
    if (header.m_version > 0x1C)
        return -1;
    s->BeginBlock("Begin LouieTextSource Data");
    LouieTextIter it;
    it.m_node = NULL;
    it.m_tree = &m_groups;
    s32 count = m_groups.GetTotalCount();
    s->Serialise(&count, "NumLouieTextGroups:\t");
    it.Begin();
    for (s32 i = 0; i < count; i++) {
        LouieTextGroup* group;
        if (s->IsReading()) {
            group = AddGroup(&id);
            group->m_0C = id;
        } else if (it.m_node != NULL) {
            group = &((LouieTreeNode<LouieTextGroup>*)it.m_node)->m_data;
        } else {
            group = NULL;
        }
        if (group != NULL)
            group->Serialise(s, &header);
        it.Next(0);
    }
    s->EndBlock("End LouieTextSource Data");
    return id;
}

// PON_TEST: conv=thiscall args=ptr,int ret=int poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40600000|0}
// PON_TEST: poke=0x002EFB0C:0x7C200000 poke=0x002EB708:0x40300000 stub=0x001572E0:{0|0x100}
PON_FUNC(0x00147FF2) s32 LouieTextSource::LoadFile(const char* name, s32 a2) {
    u32 size = File_GetSize_001572E0(name, true);
    void* data = g_pfnMemAlign(0x40, size, "louie_text_file");
    CSingleton<CDiskManFront>::getInstance()->requestRead(8, name, 0, 0, data, size, 0, NULL, NULL, 0, NULL, TRUE, 1);
    u32 block[5];
    sfFileDataBlock_Construct_00117B53(block);
    sfFileDataBlock_Open_00117BB0(block, (u8*)data, size, g_sfOpenModeRead_002A0B30);
    sfSerialiser s((sfFileBase*)block, 0, 1);
    s32 result = Serialise(&s, a2);
    g_pfnFree(data);
    return result;
}

// PON_TEST: conv=thiscall args=ptr,int ret=int
PON_FUNC(0x001480AD) s32 LouieTextSource::LoadFile(SUString* name, s32 a2) {
    return LoadFile(name->GetBuffer(0), a2);
}
