// SX3MaterialLibrary.cpp - Z:\M3\Code\Matrix\Shared\Rendering\SX3MaterialLibrary.cpp
// (__FILE__ of the allocation in 0x000A9277), functions 0x000A9043-0x000A971A:
// the library tree by id, the library's constructor / destructor, texture
// streaming, Serialise and the loaders. See SX3MaterialLibrary.h and
// docs/findings/SX3Material.md.
//
// Bounds: the file's .rdata starts with the SX3MaterialLibrary vftable
// (0x00288DE8, before the file's path) and its .data with a static string
// (0x002D0DD8) and the library tree (0x002D0DF4), which 0x000A923E, 0x000A9260
// and 0x000A9590 use; the tree template code before them (0x000A9043-) is this
// file's. SX3PostFX.cpp's .rdata ("PS2DDraw1") follows "Platform: ".
#include "Matrix/Shared/Rendering/SX3MaterialLibrary.h"

#include <pon/crt.h>

#include "NoisePilot3/unknown/DiskManFront.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

extern "C" char* strcpy(char* dst, const char* src);

#define SX3MATERIALLIBRARY_FILE "Z:\\M3\\Code\\Matrix\\Shared\\Rendering\\SX3MaterialLibrary.cpp"

// ---- externals -------------------------------------------------------------------------------
PON_REF(0x0013FFC9, &SX3LibraryTree::AllocNodes);
PON_REF(0x00117A8D, &SUTreeBase::Remove);
template <> SU_LinkList<s32>::Node* SU_LinkList<s32>::NewNode(Node* prev, Node* next, const char* name);
PON_REF(0x0016563B, &SU_LinkList<s32>::NewNode);
template <> void SU_LinkList<s32>::Clear();
PON_REF(0x0014A9F7, &SU_LinkList<s32>::Clear);
PON_REF(0x0016A70A, &SU_SafeDelete_MatLib_0016A70A);
PON_REF(0x000A8E35, &SX3MaterialLibrary_MakePath);
PON_REF(0x000A8E08, &SX3MaterialLibrary_PlatformName);

// The address of loaded file data: offset + base (0x0032C548).
void* SX3_FileDataAddress_MatLib_00160896(u32 offset);
PON_REF(0x00160896, &SX3_FileDataAddress_MatLib_00160896);
// File size on disc (or in the WAD).
u32 File_GetSize_MatLib_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_MatLib_001572E0);
// Checks a loaded block (bool in AL), unpacks it (returns the data, updates the
// size; 0x1000 = page size?) and finishes it (descriptive names, SG area).
u8 MatLib_CheckBlock_001608D5(void* data);
PON_REF(0x001608D5, &MatLib_CheckBlock_001608D5);
void* MatLib_UnpackBlock_0016AA02(void* data, u32* size, u32 align);
PON_REF(0x0016AA02, &MatLib_UnpackBlock_0016AA02);
void MatLib_FinishBlock_00160881(void* data, u32 size);
PON_REF(0x00160881, &MatLib_FinishBlock_00160881);
// sfFileDataBlock as this file uses it: a local whose destructor is not called
// (MSVC removed its dead vptr stores).
void __thiscall sfFileDataBlock_Construct_MatLib_00117B53(void* self);
PON_REF(0x00117B53, &sfFileDataBlock_Construct_MatLib_00117B53);
bool __thiscall sfFileDataBlock_Open_MatLib_00117BB0(void* self, u8* data, int size, int mode);
PON_REF(0x00117BB0, &sfFileDataBlock_Open_MatLib_00117BB0);
extern const int g_matLibOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_matLibOpenModeRead_002A0B30);
// Set while a library serialises (read elsewhere).
extern SX3MaterialLibrary* g_sx3SerialisingLibrary_00306964;
PON_REF(0x00306964, &g_sx3SerialisingLibrary_00306964);
// Non-zero once the game's resources may be loaded (SX2Game.cpp area).
extern u32 g_matLibLoadEnabled_002EEC64;
PON_REF(0x002EEC64, &g_matLibLoadEnabled_002EEC64);
// The disk request callback of streamed textures is the empty debug hook (folded).
void MatLib_StreamDone_00023ECD(u32 bytesRead, void* context, u32 userData);
PON_REF(0x00023ECD, &MatLib_StreamDone_00023ECD);

// The resource manager (SX3ResourceManager, 0x0030FDE8) as far as the library uses it.
struct SX3MatLibResourceManagerData {
    u8 m_00[0x28];
    s32 m_pendingStreams;   // 0x28: incremented per streamed texture
};
class SX3MatLibResourceManager2 {
public:
    void RemoveLibrary_0016AD22(SX3MaterialLibrary* library);
};
PON_REF(0x0016AD22, &SX3MatLibResourceManager2::RemoveLibrary_0016AD22);
extern SX3MatLibResourceManager2* g_sx3MatLibResourceManager2_0030FDE8;
PON_REF(0x0030FDE8, &g_sx3MatLibResourceManager2_0030FDE8);

PON_DATA(0x002D0DF4) SX3LibraryTree g_sx3MaterialLibraries = {NULL, 0, NULL, 0, NULL, NULL, 0, 10};

// ---- test fixtures ---------------------------------------------------------------------------
// "tree": a search tree at 0x4E000000 (this +0x08) of keys 50 (root), 20, 80, 70 with
// libraries 0x4D0000x0; links only point down.
// PON_FIXTURE tree: poke=0x4F000108:{0x4E000000|0x4E000000|0} poke=0x4E000010:50 poke=0x4E000014:0x4D000010
// PON_FIXTURE tree: poke=0x4E000000:0x4E000100 poke=0x4E000004:0x4E000200 poke=0x4E000110:20 poke=0x4E000114:0x4D000020
// PON_FIXTURE tree: poke=0x4E000100:0 poke=0x4E000104:0 poke=0x4E000210:80 poke=0x4E000214:0x4D000030
// PON_FIXTURE tree: poke=0x4E000200:0x4E000300 poke=0x4E000204:0 poke=0x4E000310:70 poke=0x4E000314:{0x4D000040|0}
// PON_FIXTURE tree: poke=0x4E000300:0 poke=0x4E000304:0
// "lib": a library with 0-3 materials and textures and its file entries.
// PON_FIXTURE lib: poke=0x4F000100:0x00288DEC poke=0x4F000174:{0|1|3|-1} poke=0x4F000178:{0|2|3|-1}
// PON_FIXTURE lib: poke=0x4F00016C:{0x4D000000|0x4D000000|0} poke=0x4F000170:{0x4C000000|0}
// PON_FIXTURE lib: poke=0x4F000154:{0|0|2} poke=0x4F000164:{0|1}

// ---- the library tree (SUTree.h instance) ---------------------------------------------------
// PON_TEST: conv=thiscall args={50|20|80|70|60|0} ret=ptr use=tree
PON_FUNC(0x000A9043) SX3LibraryNode* SX3LibraryTree::Find(u32 key) {
    SX3LibraryNode* node = m_root;
    while (node != NULL) {
        if (node->m_key == key)
            break;
        if (key < node->m_key)
            node = (SX3LibraryNode*)node->m_link.left;
        else
            node = (SX3LibraryNode*)node->m_link.right;
    }
    return node;
}

// PON_TEST: conv=thiscall args={50|20|80|70|60} ret=void use=tree execute=0x000A9043
PON_FUNC(0x000A9061) void SX3LibraryTree::Remove(u32 key) {
    ((SUTreeBase*)this)->Remove(&Find(key)->m_link);
}

// Frees the node blocks and the overflow trees (nodes are trivial).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4D000000} poke=0x4F000114:{0|0x4E000000} poke=0x4E000014:0
PON_FUNC(0x000A9079) void SX3LibraryTree::Clear() {
    if (m_pool != NULL)
        operator delete(m_pool);
    SX3LibraryTree* next = m_next;
    if (next != NULL) {
        next->Clear();
        operator delete(next);
    }
    m_pool = NULL;
    m_next = NULL;
    m_capacity = 0;
    m_count = 0;
    m_free = NULL;
    m_root = NULL;
    m_canGrow = 1;
}

// SU_LinkList<s32>::AddTailValue (the stream tracking list).
// PON_TEST: conv=thiscall args=int,ptr ret=ptr poke=0x4F000104:{0|0x4D000000} stub=0x0016563B:{0x4C000000|0x4C000100}
template <> PON_FUNC(0x000A90BE) SU_LinkList<s32>::Node* SU_LinkList<s32>::AddTailValue(s32 value, const char* name) {
    return AddTailValueBody(value, name);
}

// ---- construction --------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|2|-1} ret=ptr
PON_FUNC(0x000A90EA) SX3MaterialLibrary::SX3MaterialLibrary(s32 platform) : m_files(100), m_streamBuffers(100) {
    m_platform = platform;
    m_type = 1;
    m_30 = NULL;
    m_34 = 0;
    m_fileName = NULL;
    m_streamed = NULL;
    m_24 = 0;
    m_2C = 0;
    m_streamTracking = 0;
    m_28 = 1;
}

// PON_TEST: conv=thiscall ret=void use=lib poke=0x0030FDE8:0x4B000000 poke=0x4F000164:{0|1|2}
PON_FUNC(0x000A916F) SX3MaterialLibrary::~SX3MaterialLibrary() {
    if (m_streamList.m_count != 0)
        m_streamList.Clear();
    if (m_list5C.m_count != 0)
        m_list5C.Clear();
    for (s32 i = 0; i < m_materialCount; i++) {
        // Integer arithmetic keeps the NULL test of the element address (as MSVC made it).
        SX3Material* material = (SX3Material*)((u32)m_materials + i * sizeof(SX3Material));
        if (material != NULL)
            material->~SX3Material();
    }
    for (s32 i = 0; i < m_textureCount; i++) {
        SX3Texture* texture = (SX3Texture*)((u32)m_textures + i * sizeof(SX3Texture));
        if (texture != NULL)
            texture->~SX3Texture();
    }
    g_sx3MatLibResourceManager2_0030FDE8->RemoveLibrary_0016AD22(this);
    g_pfnFree(m_30);
    m_30 = NULL;
}

// Prepares the tree for 0x80 libraries.
// PON_TEST: ret=void
PON_FUNC(0x000A923E) void SX3MaterialLibrary_InitTree() {
    g_sx3MaterialLibraries.AllocNodes(&g_sx3MaterialLibraries.m_pool, 0x80);
    g_sx3MaterialLibraries.m_canGrow = 0;
    g_sx3MaterialLibraries.m_free = g_sx3MaterialLibraries.m_pool;
}

// PON_TEST: args={50|20|80|70|60} ret=ptr stub=0x000A9043:{0|0x4E000000|0x4E000100}
PON_FUNC(0x000A9260) SX3MaterialLibrary* SX3MaterialLibrary_Find(u32 id) {
    SX3LibraryNode* node = g_sx3MaterialLibraries.Find(id);
    if (node == NULL)
        return NULL;
    return node->m_library;
}

// Platform -1 means Xbox (2).
// PON_TEST: args={-1|0|1|2} ret=ptr stub=0x00046D5B:{0|0x4D000000|0x4D000000}
PON_FUNC(0x000A9277) SX3MaterialLibrary* SX3MaterialLibrary_Create(s32 platform) {
    if (platform == -1)
        platform = 2;
    return new (SX3MATERIALLIBRARY_FILE, 0xAB) SX3MaterialLibrary(platform);
}

// ---- textures ------------------------------------------------------------------------------------
// Reads a texture's pixels from the library file once: into a buffer from the
// platform memalign callback, through the disk manager. Without `wait` the
// request carries the (empty) callback, the library and the index, and the
// index goes to the stream tracking list when tracking is on.
// PON_TEST: conv=thiscall args={0|1|2},{0|1} ret=void poke=0x4F000120:0x4C000000 poke=0x4C000000:{0|1|0}
// PON_TEST: poke=0x4C000001:{0|0|1} poke=0x4C000002:0 poke=0x4F000104:0x4C100000 poke=0x4F000110:0x4C200000
// PON_TEST: poke=0x4F000148:{0|1} poke=0x0030FDE8:{0|0x4B000000} poke=0x002EB708:0x4A000000
// PON_TEST: deref=0x0004655D:*0x4C000000:4
PON_FUNC(0x000A92E1) void SX3MaterialLibrary::StreamTexture(s32 index, s32 wait) {
    u8* streamed = &m_streamed[index];
    if (*streamed != 0)
        return;
    *streamed = 1;
    SXAlloc_SetThreadHeap(0, 0);
    void** buffer = &m_streamBuffers.m_data[index];
    *buffer = g_pfnMemAlign(0x40, m_files.m_data[index].m_size, "matlib_texture_stream_texture");
    SXAlloc_SetThreadHeap(-1, 1);
    SX3MatLibResourceManagerData* resources = (SX3MatLibResourceManagerData*)g_sx3MatLibResourceManager2_0030FDE8;
    if (resources != NULL)
        resources->m_pendingStreams++;
    if (wait != 0) {
        CSingleton<CDiskManFront>::create();
        CSingleton<CDiskManFront>::s_instance->requestRead(8, m_fileName, m_files.m_data[index].m_offset, 0,
                                                           m_streamBuffers.m_data[index], m_files.m_data[index].m_size,
                                                           0, NULL, NULL, 0, NULL, TRUE, 1);
    } else {
        if (m_streamTracking)
            m_streamList.AddTailValue(index, "streamtracking");
        CSingleton<CDiskManFront>::create();
        CSingleton<CDiskManFront>::s_instance->requestRead(8, m_fileName, m_files.m_data[index].m_offset, 0,
                                                           m_streamBuffers.m_data[index], m_files.m_data[index].m_size,
                                                           0, MatLib_StreamDone_00023ECD, this, index, NULL, TRUE, 1);
    }
}

// PON_TEST: conv=thiscall args={0|1|5} ret=ptr poke=0x4F00012C:{0|1|0} poke=0x4F000120:{0|0x4C000000|0x4C000000} poke=0x4F000170:0x4D000000
PON_FUNC(0x000A93B4) SX3Texture* SX3MaterialLibrary::GetTexture(s32 index) {
    if (m_2C == 0 && m_streamed != NULL)
        StreamTexture(index, 0);
    return &m_textures[index];
}

// ---- serialisation -------------------------------------------------------------------------------
// Header "SX3MaterialLibrary" version 2, platform check, counts and list offsets;
// the lists are used in place in the loaded file. Materials are bound to the
// library before and after the textures are read.
// PON_TEST: conv=thiscall args=ptr,ptr,int ret=void poke=0x40000108:0x4C000000 poke=0x4C000000:0x002A0B4C
// PON_TEST: poke=0x4F00013C:{2|1|0|5} out=0x001184D9:0:{2|1|0|3|7}
// PON_TEST: poke=0x4F000174:{0|1|3|-1} poke=0x4F000178:{0|2|3|-1} deref=0x001186F6:ecx@0x34:4
PON_FUNC(0x000A93DB) void SX3MaterialLibrary::Serialise(sfSerialiser* s, void*, s32) {
    g_sx3SerialisingLibrary_00306964 = this;
    sfFileHeader header;
    header.SetFileIdentifier(g_sx3MaterialLibraryId);
    header.m_version = 2;
    header.Serialise(s);
    s->IsReading();
    s32 platform = m_platform;
    s->Serialise(&platform, "Platform: ");
    if (platform != m_platform)
        RimTrace("SX3MaterialLibarary::Serialise() - Invalid data for platform. Loaded: %s. Needed: %s\n",
                 SX3MaterialLibrary_PlatformName(platform), SX3MaterialLibrary_PlatformName(m_platform));
    s32 materialCount = m_materialCount;
    s32 textureCount = m_textureCount;
    s->Serialise(&m_type, "Material Library Type: ");
    s->Serialise(&materialCount, "MaterialCount: ");
    s->Serialise(&textureCount, "TextureCount: ");
    s32 materialOffset = s->m_file->Tell();
    s->Serialise(&materialOffset, "MaterialList Offset:");
    s32 textureOffset = s->m_file->Tell();
    s->Serialise(&textureOffset, "TextureList Offset:");
    s32 endOffset = s->m_file->Tell();
    s->Serialise(&endOffset, "TextureList End Offset: ");
    m_materials = (SX3Material*)SX3_FileDataAddress_MatLib_00160896(materialOffset);
    m_textures = (SX3Texture*)SX3_FileDataAddress_MatLib_00160896(textureOffset);
    m_materialCount = materialCount;
    m_textureCount = textureCount;
    s->m_file->Seek(endOffset, 2);
    SerialiseTextureData(s);
    s->m_file->Tell();
    for (s32 i = 0; i < materialCount; i++) {
        SX3Material* material = GetMaterial(i, 0);
        material->SetLibrary(this);
        material->Serialise(s);
    }
    for (s32 i = 0; i < textureCount; i++)
        GetTexture(i)->Serialise(s);
    for (s32 i = 0; i < materialCount; i++)
        GetMaterial(i, 0)->SetLibrary(this);
}

// Deletes the library with that id and removes it from the tree.
// PON_TEST: args={50|20} ret=void stub=0x000A9260:{0|0x4D000000} poke=0x4D000000:0x00288DEC
PON_FUNC(0x000A9590) void SX3MaterialLibrary_Destroy(u32 id) {
    SX3MaterialLibrary* library = SX3MaterialLibrary_Find(id);
    if (library != NULL)
        delete library;
    g_sx3MaterialLibraries.Remove(id);
}

// Loads a library file (when loading is enabled): reads it whole, unpacks it and
// serialises the library from it.
// PON_TEST: args=ptr,str:louie\matlib.msb ret=ptr poke=0x002EEC64:{0|1|1|1} stub=0x001608D5:{0|1|1}
// PON_TEST: poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x4C000000} poke=0x002EB708:0x4A000000 poke=0x40000100:0x00288DEC
// PON_TEST: stub=0x0016AA02:{0x4C100000} out=0x0016AA02:1:{0x100|0x2000}
PON_FUNC(0x000A95B5) SX3MaterialLibrary* SX3MaterialLibrary_Load(SX3MaterialLibrary* library, const char* path) {
    if (g_matLibLoadEnabled_002EEC64 == 0)
        return library;
    SXAlloc_SetThreadHeap(0, 1);
    u32 size = File_GetSize_MatLib_001572E0(path, false);
    void* data = g_pfnMemAlign(0x40, size, path);
    SXAlloc_SetThreadHeap(-1, 1);
    if (!MatLib_CheckBlock_001608D5(data)) {
        SXAlloc_Free(data, 0);
        return library;
    }
    data = MatLib_UnpackBlock_0016AA02(data, &size, 0x1000);
    CSingleton<CDiskManFront>::create();
    CSingleton<CDiskManFront>::s_instance->requestRead(0, path, 0, 0, data, size, 0, NULL, NULL, 0, NULL, TRUE, 0);
    MatLib_FinishBlock_00160881(data, size);
    u32 block[5];
    sfFileDataBlock_Construct_MatLib_00117B53(block);
    sfFileDataBlock_Open_MatLib_00117BB0(block, (u8*)data, size, g_matLibOpenModeRead_002A0B30);
    sfSerialiser s((sfFileBase*)block, 0, 0);
    library->Serialise(&s, NULL, 0);
    return library;
}

// "<name>" -> "<name>.ml[bt]_<kind><platform X><number>" for the Xbox, then load it.
// PON_TEST: args=str:levels\b1.lvl_3,{1|2|3|4},{0|3},{0|1} ret=ptr
PON_FUNC(0x000A96BA) SX3MaterialLibrary* SX3MaterialLibrary_LoadXbox(const char* name, s32 kind, s32 number, u8 text) {
    char path[0x400];
    char fullPath[0x400];
    strcpy(path, name);
    SX3MaterialLibrary_MakePath(path, 2, kind, number, text);
    strcpy(fullPath, path);
    SX3MaterialLibrary* library = SX3MaterialLibrary_Create(2);
    SX3MaterialLibrary_Load(library, fullPath);
    return library;
}
