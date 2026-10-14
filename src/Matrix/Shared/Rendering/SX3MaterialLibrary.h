// SX3MaterialLibrary.h - the material library (Z:\M3\Code\Matrix\Shared\Rendering\
// SX3MaterialLibrary.cpp; RTTI SX3MaterialLibrary, base suNonCopyable).
//
// observed: 0x7C bytes; materials (+0x6C, 0xE4 each) and textures (+0x70, 0x80
// each) point into the loaded file's data (the serialiser's offsets plus the
// base 0x0032C548); a library made with streaming keeps one file entry per
// texture (+0x04: offset and size in the file +0x1C) and reads a texture's
// pixels on first use through the disk manager ("matlib_texture_stream_texture").
// Libraries are kept in a tree by id (0x002D0DF4). Member names are descriptive
// (hypotheses) unless they are serialiser labels.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/Rendering/SX3Material.h"
#include "SU/SU_LinkList.h"
#include "unknown/SUTree.h"

class sfFileBase;
class sfFileHeader;

// suNonCopyable (SU, RTTI; vftable 0x00288D0C with the deleting destructor
// 0x000A8D6F). Its destructor is inline; the out-of-line copy is 0x000A8D68.
class suNonCopyable {
public:
    suNonCopyable() {}
    // The empty statement keeps clang from skipping the vptr store MSVC makes.
    virtual ~suNonCopyable() { ; }
};
PON_SIZE(suNonCopyable, 4);

// A growable array (SU\SU_CommonFunctions.h): data, capacity, count. The
// constructor allocates `capacity` elements at line 0x152; the destructor frees
// them with the suSafeDelete instance 0x0016A70A.
void SU_SafeDelete_MatLib_0016A70A(void* pData);   // cdecl, takes &m_data
template <class T>
struct SUArray {
    T* m_data;           // 0x00
    s32 m_capacity;      // 0x04
    s32 m_count;         // 0x08
    SUArray(s32 capacity);
    ~SUArray() { SU_SafeDelete_MatLib_0016A70A(&m_data); }
};

// A texture's place in the library file (12 bytes; constructor 0x00066A8B
// zeroes the three words, code shared with sfStreamBuffer).
struct SX3MatLibFileEntry {
    u32 m_00;
    u32 m_offset;        // 0x04
    u32 m_size;          // 0x08
    SX3MatLibFileEntry();
};

// The tree of libraries by id (SUTree.h template instance, u32 keys;
// layout as LouieTree.h's).
class SX3MaterialLibrary;
struct SX3LibraryNode {
    SUTreeNode m_link;               // 0x00
    u32 m_key;                       // 0x10
    SX3MaterialLibrary* m_library;   // 0x14
};
struct SX3LibraryTree {
    SX3LibraryNode* m_pool;          // 0x00
    s32 m_capacity;                  // 0x04
    SX3LibraryNode* m_root;          // 0x08
    s32 m_count;                     // 0x0C
    SX3LibraryNode* m_free;          // 0x10
    SX3LibraryTree* m_next;          // 0x14
    s32 m_canGrow;                   // 0x18
    s32 m_growBy;                    // 0x1C

    s32 GetTotalCount();                              // 0x000A8DC3 (folded for every tree)
    SX3LibraryNode* Find(u32 key);                    // 0x000A9043
    void Remove(u32 key);                             // 0x000A9061
    void Clear();                                     // 0x000A9079
    void AllocNodes(SX3LibraryNode** out, s32 count); // 0x0013FFC9 (folded, another file)
};
PON_SIZE(SX3LibraryTree, 0x20);

class SX3MaterialLibrary : public suNonCopyable {
public:
    SX3MaterialLibrary(s32 platform);                 // 0x000A90EA
    virtual ~SX3MaterialLibrary();                    // 0x000A916F (deleting 0x000A92C5)
    // vftable slot 1 (0x000A93DB); the last two arguments are not used.
    virtual void Serialise(sfSerialiser* s, void* a2, s32 a3);

    SX3Material* GetMaterial(s32 index, s32 unused);  // 0x000A8DD9
    void EnableStreamTracking();                      // 0x000A8DF0
    u8 ReturnTrue_000A8E2B(void* a1);                 // 0x000A8E2B
    u8 ReturnTrue_000A8E30(void* a1, s32 a2);         // 0x000A8E30
    SX3Material* FindMaterialByCrc(u32 crc, s32 a2);  // 0x000A8F8A
    void SerialiseTextureData(sfSerialiser* s);       // 0x000A8FC5
    void StreamTexture(s32 index, s32 a2);            // 0x000A92E1
    SX3Texture* GetTexture(s32 index);                // 0x000A93B4

    SUArray<SX3MatLibFileEntry> m_files;   // 0x04: per texture
    SUArray<void*> m_streamBuffers;        // 0x10: per texture
    const char* m_fileName;                // 0x1C
    u8* m_streamed;                        // 0x20: per texture, 1 once requested
    u32 m_24;
    u8 m_28;                               // 0x28: 1
    u8 m_29[3];
    u32 m_2C;                              // 0x2C: streaming off when set
    void* m_30;                            // 0x30: freed with the platform free callback
    u32 m_34;
    s32 m_type;                            // 0x38 "Material Library Type" (1); sgMaterial_Create's kind
    s32 m_platform;                        // 0x3C "Platform": 0 PS2, 1 Win32, 2 Xbox
    u8 m_40[0x48 - 0x40];
    u8 m_streamTracking;                   // 0x48: streamed texture indices go to m_streamList
    u8 m_49[3];
    SU_LinkList<s32> m_streamList;         // 0x4C ("streamtracking")
    SU_LinkList<s32> m_list5C;             // 0x5C
    SX3Material* m_materials;              // 0x6C
    SX3Texture* m_textures;                // 0x70
    s32 m_materialCount;                   // 0x74
    s32 m_textureCount;                    // 0x78
};
PON_SIZE(SX3MaterialLibrary, 0x7C);
PON_OFFSET(SX3MaterialLibrary, m_type, 0x38);
PON_OFFSET(SX3MaterialLibrary, m_streamList, 0x4C);
PON_OFFSET(SX3MaterialLibrary, m_materials, 0x6C);

// The library tree by id (0x002D0DF4).
extern SX3LibraryTree g_sx3MaterialLibraries;

// Builds a library file name: drops the extension of `path`, appends ".mlt"
// (text) or ".mlb", then "_ED"/"_IN"/"_SO"/"_LE" (kind 1-4), "P"/"W"/"X"
// (platform 0-2) and the number.
void SX3MaterialLibrary_MakePath(char* path, s32 platform, s32 kind, s32 number, u8 text);   // 0x000A8E35
// The platform's name for messages; the platform comes in EAX (/GL convention).
const char* SX3MaterialLibrary_PlatformName(s32 platform);                   // 0x000A8E08
// The library file identifier "SX3MaterialLibrary" (0x002D0DD4, SX3Material.cpp's .data).
extern const char* g_sx3MaterialLibraryId;

void SX3MaterialLibrary_InitTree();                                          // 0x000A923E
SX3MaterialLibrary* SX3MaterialLibrary_Find(u32 id);                         // 0x000A9260
SX3MaterialLibrary* SX3MaterialLibrary_Create(s32 platform);                 // 0x000A9277
void SX3MaterialLibrary_Destroy(u32 id);                                     // 0x000A9590
SX3MaterialLibrary* SX3MaterialLibrary_Load(SX3MaterialLibrary* library, const char* path);   // 0x000A95B5
SX3MaterialLibrary* SX3MaterialLibrary_LoadXbox(const char* name, s32 kind, s32 number, u8 text);   // 0x000A96BA
