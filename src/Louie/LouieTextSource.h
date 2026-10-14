// LouieTextSource.h - Louie text tables (Z:\M3\Code\Louie\LouieTextSource.cpp,
// 0x00147582-0x001480CA): a tree of text groups (one per language / font file,
// key = group id), each a tree of texts (key = text id, UTF-16 text in an
// SUString, a sound id and tag flags). The game's tables are 0x0030F914 (the
// text source) and 0x0030F93C; files are "Glyph" serialiser files (version 28).
//
// The trees are instances of the SUTree.h template (pooled nodes in blocks of
// m_growBy, an overflow tree chained at +0x14), reconstructed here for the two
// node types of this file. Class and member names are descriptive; the labels
// of the serialisers (LangName, FontFile, NumLouieTexts, Text ID, Sound ID,
// TextLength, Text, NumLouieTextGroups) name the fields.
#pragma once
#include <pon/pon.h>

#include "SU/SUString.h"
#include "unknown/SUTree.h"

class sfSerialiser;
class sfFileHeader;

// SUString (SU/SUString.h) where this file's code calls the out-of-line
// constructor, copy constructor and destructor (config/symbols.d/LouieManager.tsv
// maps LouieString's; LouieTextSource.tsv the copy constructor).
class LouieString {
public:
    LouieString();                         // 0x00117671
    LouieString(const LouieString& other); // 0x00117682
    ~LouieString();                        // 0x00117479
    SUString* Str() { return (SUString*)this; }
    char* m_str;
};
PON_SIZE(LouieString, 4);

// A text (payload of a text node).
struct LouieText {
    LouieText();                       // 0x001475D4
    void ParseTags();                  // 0x0014761E: strips leading "\force_subtitle_on" & co.

    SUString m_text;                   // 0x00: UTF-16 characters
    s32 m_soundId;                     // 0x04: "Sound ID", -1
    u32 m_flags;                       // 0x08: bit n = leading tag n was present
};
PON_SIZE(LouieText, 0x0C);

// In-order iterator over one of the trees (LouieManager.h's LouieTreeIterator).
struct LouieTextIter {
    SUTreeNode* m_node;
    void* m_tree;

    void Begin();                      // 0x0013C5D0
    void Next(s32 a1);                 // 0x0013FFAC
};

// The SUTree.h template part for an int key: nodes {SUTreeNode, key, payload}.
template <class T>
struct LouieTreeNode {
    SUTreeNode m_link;                 // 0x00
    s32 m_key;                         // 0x10
    T m_data;                          // 0x14
};

template <class T>
struct LouieTree {
    typedef LouieTreeNode<T> Node;

    Node* m_pool;                      // 0x00: this block's nodes
    s32 m_capacity;                    // 0x04
    Node* m_root;                      // 0x08
    s32 m_count;                       // 0x0C
    Node* m_free;                      // 0x10: free nodes, linked through m_link.right
    LouieTree* m_next;                 // 0x14: overflow tree
    s32 m_canGrow;                     // 0x18
    s32 m_growBy;                      // 0x1C: 10

    // Inline in the original (MSVC emitted the stores and the out-of-line Clear).
    LouieTree() {
        m_pool = NULL;
        m_next = NULL;
        m_growBy = 10;
        Clear();
    }
    ~LouieTree() { Clear(); }

    void Clear();                                  // 0x0013A8B8 texts / 0x0013C10A groups (LouieFile.cpp area)
    s32 GetTotalCount();                           // 0x000A8DC3 (folded)
    LouieTextIter* Find(LouieTextIter* result, s32 key);   // 0x000F7E2F (folded)
    void Insert(Node* node, s32 key);              // 0x0014769E (folded for both node types)
    void AllocNodes(Node** out, s32 count);        // texts 0x0014780A, groups 0x00147B2B
    void AddBlock(s32 count);                      // texts 0x001479A8, groups 0x00147DD0
    void Grow(s32 count);                          // texts 0x001479C9, groups 0x00147DF1
    Node* GetFreeNode();                           // texts 0x00147AD6, groups 0x00147E85
};

typedef LouieTree<LouieText> LouieTextTree;
PON_SIZE(LouieTextTree, 0x20);
PON_SIZE(LouieTreeNode<LouieText>, 0x20);

// A text group (payload of a group node).
struct LouieTextGroup {
    LouieTextGroup();                              // 0x00147A7F
    void SetFontFile(LouieString file);            // 0x00147582: "...\Text\<file>" (0x00138844)
    s32 NextTextId();                              // 0x001477CC: largest key + 1
    u8 Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00147BCE

    SUString m_langName;               // 0x00: "LangName"
    s32 m_fontId;                      // 0x04: -1 (GetFontId returns it; not read from the file)
    SUString m_fontFile;               // 0x08: "FontFile"
    s32 m_0C;                          // 0x0C: the group id (set by the loader)
    s32 m_10;                          // 0x10: not initialised
    LouieTextTree m_texts;             // 0x14
    s32 m_id;                          // 0x34: the group id (key)
};
PON_SIZE(LouieTextGroup, 0x38);

typedef LouieTree<LouieTextGroup> LouieTextGroupTree;
PON_SIZE(LouieTreeNode<LouieTextGroup>, 0x4C);

class LouieTextSource {
public:
    LouieTextSource();                             // 0x00147A5D
    ~LouieTextSource();                            // 0x00147706
    s32 GetFontId(s32 group);                      // 0x00147759
    s32 NextGroupId();                             // 0x00147791
    SUString* GetText(s32 id, s32 group);          // 0x001478AD
    LouieTextGroup* AddGroup(s32* id);             // 0x00147ECB
    s32 Serialise(sfSerialiser* s, s32 a2);        // 0x00147EFB: the last group id read, -1 for a newer version
    s32 LoadFile(const char* name, s32 a2);        // 0x00147FF2
    s32 LoadFile(SUString* name, s32 a2);          // 0x001480AD

    LouieTextGroupTree m_groups;       // 0x00
    s32 m_version;                     // 0x20: of the last file read
    SUString* m_missing;               // 0x24: empty string returned for missing texts
};
PON_SIZE(LouieTextSource, 0x28);

BOOL LouieText_MatchTag(u16* text, const char* tag, s32 length);   // 0x001475E8
