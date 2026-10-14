// SX3Material.cpp - Z:\M3\Code\Matrix\Shared\Rendering\SX3Material.cpp
// (__FILE__ of the texture allocation in 0x000A8B1F), functions
// 0x000A888B-0x000A9042: shader properties, textures and materials of a
// material library, the header code the file emitted (suNonCopyable,
// sfFileBase, sfSerialiser file wrappers, the library tree's count) and the
// library's lookup / texture-data functions.
//
// Bounds (docs/findings/SX3Material.md): SX3FastInstanceDraw.cpp is the single
// function 0x000A884D before it (its .rdata is FLT_EPSILON/FLT_MAX/pi and its
// path; the material serialiser labels follow directly). The file's .rdata ends
// with "Texture Data End"/"Start" (0x000A8FC5); SX3MaterialLibrary.cpp's starts
// with the library vftable (0x00288DE8), so the tree and library code from
// 0x000A9043 is SX3MaterialLibrary.cpp's.
#include "Matrix/Shared/Rendering/SX3MaterialLibrary.h"

#include <pon/crt.h>

#include "SF_FileSystem/SF_Serialiser.h"

extern "C" char* strrchr(const char* s, int c);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" int sprintf(char* buf, const char* format, ...);

#define SX3MATERIAL_FILE "Z:\\M3\\Code\\Matrix\\Shared\\Rendering\\SX3Material.cpp"
#define SU_COMMONFUNCTIONS_FILE "z:\\m3\\code\\su\\sumath\\..\\SU_CommonFunctions.h"

// ---- externals -------------------------------------------------------------------------------
// The renderer of a material (SG\SG_Material.cpp): kind 0 skeleton, 1 background,
// 2 particle, 3 Louie.
SX3MaterialRenderer* sgMaterial_Create_MatLib_001787A7(int kind, SX3Material* material);
PON_REF(0x001787A7, &sgMaterial_Create_MatLib_001787A7);
// Format code and flags of a texture format (SG_Texture.cpp area; cdecl).
void sgTexture_FormatInfo_0016FD57(s32* format, s32* flags, u32 fileFormat);
PON_REF(0x0016FD57, &sgTexture_FormatInfo_0016FD57);
// The address of loaded file data: offset + base (0x0032C548).
void* SX3_FileDataAddress_00160896(u32 offset);
PON_REF(0x00160896, &SX3_FileDataAddress_00160896);
// MSVC's `vector constructor iterator` and the element constructor of the file
// entries (code shared with sfStreamBuffer).
void __stdcall VectorConstructorIterator_MatLib_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_MatLib_00011087);
void MatLibFileEntry_Ctor_00066A8B();
PON_REF(0x00066A8B, &MatLibFileEntry_Ctor_00066A8B);

// The resource manager (SX3ResourceManager, 0x0030FDE8) as far as the library uses it.
class SX3MatLibResourceManager {
public:
    void Fn_0014C1A3();
    void AddTextureData_0016AC9B(SX3MaterialLibrary* library, void* data, s32 size, s32 a4);
    void RemoveLibrary_0016AD22(SX3MaterialLibrary* library);
};
PON_REF(0x0014C1A3, &SX3MatLibResourceManager::Fn_0014C1A3);
PON_REF(0x0016AC9B, &SX3MatLibResourceManager::AddTextureData_0016AC9B);
PON_REF(0x0016AD22, &SX3MatLibResourceManager::RemoveLibrary_0016AD22);
extern SX3MatLibResourceManager* g_sx3MatLibResourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_sx3MatLibResourceManager_0030FDE8);

PON_REF(0x000A93B4, &SX3MaterialLibrary::GetTexture);

// ---- test fixtures ---------------------------------------------------------------------------
// "matlib": the material's library at 0x4E000000 (type +0x38).
// PON_FIXTURE matlib: poke=0x4F000100:0x4E000000 poke=0x4E000038:{0|1|2|3|4}
// "layers": four texture slots at +0xC0, some NULL, with flags at +0x20.
// PON_FIXTURE layers: poke=0x4F0001C0:{0x4D000000|0} poke=0x4F0001C4:{0x4D000100|0x4D000100|0}
// PON_FIXTURE layers: poke=0x4F0001C8:{0x4D000200|0} poke=0x4F0001CC:0x4D000300
// PON_FIXTURE layers: poke=0x4D000020:{0|1|0x40} poke=0x4D000120:{0|0x100|0x41} poke=0x4D000220:{0|0x400} poke=0x4D000320:{0|0x40|0x1000}
// PON_FIXTURE layers: poke=0x4F000154:{-1|0|1|2|3|4}

// ---- SX3MaterialProp -------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A888B) SX3MaterialProp::SX3MaterialProp() {
    m_type = 0;
    m_value[0] = 0;
    m_value[1] = 0;
    m_value[2] = 0;
    m_value[3] = 0;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000A889C) s32 SX3MaterialProp::GetType() {
    return m_type;
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=float
PON_FUNC(0x000A889F) f32 SX3MaterialProp::GetValue(int i) {
    return m_value[i];
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x000A88AA) void SX3MaterialProp::Serialise(sfSerialiser* s) {
    s->BeginBlock(NULL);
    s->Serialise(&m_type, "ShaderType: ");
    s->Serialise(&m_value[0], "Parameter0: ");
    s->Serialise(&m_value[1], "Parameter1: ");
    s->Serialise(&m_value[2], "Parameter2: ");
    s->Serialise(&m_value[3], "Parameter3: ");
    s->EndBlock(NULL);
}

// ---- release ---------------------------------------------------------------------------------
// The sgTexture is deleted through its virtual destructor.
// PON_TEST: conv=thiscall ret=void poke=0x4F00015C:{0|0x4D000000} poke=0x4D000000:0x002AFA34
PON_FUNC(0x000A8916) void SX3Texture::Release() {
    if (m_texture != NULL)
        delete m_texture;
    m_texture = NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000150:{0|0x4D000000} poke=0x4D000000:0x002AFA34
PON_FUNC(0x000A892C) void SX3Material::Release() {
    if (m_renderer != NULL)
        delete m_renderer;
    m_renderer = NULL;
}

// Draw order key: 0 for opaque materials (blending bit 0 without flag 2), else
// 20 - sort group for blended ones (bits 1/2).
// PON_TEST: conv=thiscall ret=int poke=0x4F000124:{0|2|3} poke=0x4F000130:{0|1|2|4|6|7} poke=0x4F000134:{0|3|20|-1}
PON_FUNC(0x000A8942) u32 SX3Material::GetSortKey() {
    u32 key = 0;
    if (!(m_flags & 2) && (m_blending & 1))
        return 0;
    if (m_blending & 6)
        key = 0x14 - m_sortGroup;
    return key;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=ptr
PON_FUNC(0x000A895E) SX3MaterialProp* SX3Material::GetProp(int i) {
    return &m_props[i];
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x000A896F) SX3Texture* SX3Material::GetTexture(int i) {
    return m_textures[i];
}

// Reads or writes the material ("Version" 4 when writing); the "UVTiling" word
// is then overwritten by the renderer for the library's kind.
// PON_TEST: conv=thiscall args=ptr ret=void use=matlib out=0x001184D9:0:{1|2|3|4|5}
PON_FUNC(0x000A897D) void SX3Material::Serialise(sfSerialiser* s) {
    s->BeginBlock(NULL);
    s->Serialise(m_name, 0x20, "Name: ");
    s32 version = 4;
    s->Serialise(&version, "Version: ");
    s->Serialise(&m_flags, "Flags: ");
    s->Serialise(&m_materialId, "MaterialID: ");
    if (version >= 4)
        s->Serialise(&m_crc, "CRC: ");
    s->Serialise(&m_blending, "Blending: ");
    s->Serialise(&m_sortGroup, "SortGroup: ");
    s->Serialise(&m_properties, "Material Properties: ");
    s->SerialiseColour(m_colour, "Color: ");
    s->Serialise(&m_alpha, "Alpha: ");
    if (version >= 2)
        s->Serialise(&m_uvTiling, "UVTiling: ");
    if (version >= 3)
        m_props[0].Serialise(s);
    s->Serialise((u32*)&m_layerCount, "Layer Count: ");
    for (int i = 0; i < 4; i++)
        s->Serialise(&m_textureIndex[i], "TextureIndex: ");
    s->EndBlock(NULL);
    m_renderer = sgMaterial_Create_MatLib_001787A7(m_library->m_type, this);
}

// Points the texture slots at the library's textures.
// PON_TEST: conv=thiscall ret=void use=matlib poke=0x4F000154:{-1|0|1|2|4} stub=0x000A93B4:{0x4D000000|0x4D000080|0}
PON_FUNC(0x000A8AB6) void SX3Material::ResolveTextures() {
    for (s32 i = 0; i < m_layerCount; i++)
        m_textures[i] = m_library->GetTexture(m_textureIndex[(u16)i]);
}

// PON_TEST: conv=thiscall args={0x40|0x100|0x400|0x1001} ret=bool use=layers
PON_FUNC(0x000A8AE7) u8 SX3Material::HasTextureFlag(u32 mask) {
    for (s32 i = 0; i < m_layerCount; i++) {
        SX3Texture* texture = m_textures[i];
        if (texture != NULL && (texture->m_flags & mask))
            return 1;
    }
    return 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A8B1A) SX3Texture::~SX3Texture() {
    Release();
}

// Makes the sgTexture from the pixel data in the loaded file (the "UVChannel"
// word is its offset). The arguments are not used.
// PON_TEST: conv=thiscall args=ptr,int ret=void out=0x0016FD57:0:{1|9|0x2A} out=0x0016FD57:1:{0|1}
// PON_TEST: stub=0x00046D5B:{0|0x4D000000|0x4D000000}
PON_FUNC(0x000A8B1F) void SX3Texture::CreateTexture(sfSerialiser*, s32) {
    s32 format, flags;
    sgTexture_FormatInfo_0016FD57(&format, &flags, m_format);
    void* data = SX3_FileDataAddress_00160896(m_uvChannel);
    m_texture = new (SX3MATERIAL_FILE, 0x114) sgTexture(m_width, m_height, m_mipCount, format, flags, data);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A8B94) SX3Material::~SX3Material() {
    Release();
}

// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr use=layers poke=0x4F0001C0:0x4D000000 poke=0x4F0001C8:0x4D000200
PON_FUNC(0x000A8B99) sgTexture* SX3Material::GetSgTexture(int i) {
    return m_textures[i]->m_texture;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x000A8BAA) void SX3Material::SetLibrary(SX3MaterialLibrary* library) {
    m_library = library;
    ResolveTextures();
}

// Reads or writes the texture ("Version" 5 when writing), then makes its sgTexture.
// PON_TEST: conv=thiscall args=ptr ret=void out=0x001184D9:0:{1|2|3|4|5|6}
PON_FUNC(0x000A8BB8) void SX3Texture::Serialise(sfSerialiser* s) {
    s->BeginBlock(NULL);
    s32 version = 5;
    s->Serialise(&version, "Version: ");
    s->Serialise(m_name, 0x20, "Name: ");
    s->Serialise(&m_flags, "Flags: ");
    s->Serialise(&m_textureId, "Texture ID: ");
    if (version >= 4)
        s->Serialise(&m_crc, "CRC: ");
    s->Serialise(&m_width, "Width: ");
    s->Serialise(&m_height, "Height: ");
    s->Serialise(&m_format, "Format: ");
    s->Serialise(&m_size, "Size: ");
    s->Serialise(&m_mipCount, "Mip Map Count: ");
    if (version >= 2)
        s->Serialise(&m_alpha, "Alpha: ");
    if (version >= 3)
        s->Serialise(&m_mipMapBias, "MipMapBias: ");
    s->Serialise(&m_blending, "Blending: ");
    if (version >= 4) {
        s->Serialise(&m_vramAddr, "VRamAddr: ");
        s->Serialise(&m_refCount, "RefCount: ");
    }
    s->Serialise(&m_uvOffsetU, "UVOffset u: ");
    s->Serialise(&m_uvOffsetV, "UVOffset v: ");
    s->Serialise(&m_scaleU, "Scale u: ");
    s->Serialise(&m_scaleV, "Scale v: ");
    if (version >= 5)
        s->Serialise(&m_uvChannel, "UVChannel: ");
    s->Serialise(&m_pixelDataSize, "Pixel data size: ");
    CreateTexture(s, m_pixelDataSize);
    s->Serialise(&m_paletteSize, "Palette size: ");
    s->EndBlock(NULL);
}

// ---- header code emitted here ------------------------------------------------------------------
// Out-of-line copy of the inline ~suNonCopyable (also used by unwind code).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A8D68) void __thiscall suNonCopyable_Destroy_000A8D68(suNonCopyable* self) {
    self->suNonCopyable::~suNonCopyable();
}

// suNonCopyable's scalar deleting destructor (vftable 0x00288D0C slot 0).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000A8D6F) void* __thiscall suNonCopyable_DeletingDtor_000A8D6F(suNonCopyable* self, u32 flags) {
    self->suNonCopyable::~suNonCopyable();
    if (flags & 1)
        operator delete(self);
    return self;
}

// `return true`: sfFileBase::IsEOF (slot 9); identical code is shared by many
// vftables and callbacks (the RIM executors' slot 4, the RIM handlers of
// commands 0x5E/0x6C/0xEA, a level condition).
// PON_TEST: conv=thiscall ret=bool
PON_FUNC(0x000A8D8C) bool sfFileBase::IsEOF() {
    return true;
}

// sfFileBase's scalar deleting destructor (vftable 0x00288D14 slot 0), with the
// destructor inlined.
extern const void* const g_sfFileBaseVftable_00288D14[17];
PON_REF(0x00288D14, &g_sfFileBaseVftable_00288D14);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000A8D8F) void* __thiscall sfFileBase_DeletingDtor_000A8D8F(sfFileBase* self, u32 flags) {
    *(const void* const**)self = g_sfFileBaseVftable_00288D14;
    if (flags & 1)
        operator delete(self);
    return self;
}

// The empty statement keeps clang from skipping the vptr store MSVC makes.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A8DAC) sfFileBase::~sfFileBase() {
    ;
}

// sfSerialiser's inline file wrappers (out-of-line copies; their caller
// 0x0016D44E was compiled without inlining).
struct SX3MatSerialiserView {
    void* m_vptr;
    sfStream* m_stream;    // 0x04
    sfFileBase* m_file;    // 0x08
    int Seek(int offset, int origin);
    int Tell();
};

// PON_TEST: conv=thiscall args=int,{0|1|2} ret=int poke=0x4F000108:0x4D000000 poke=0x4D000000:0x002A0B4C
PON_FUNC(0x000A8DB3) int SX3MatSerialiserView::Seek(int offset, int origin) {
    return m_file->Seek(offset, origin);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:0x4D000000 poke=0x4D000000:0x002A0B4C
PON_FUNC(0x000A8DBB) int SX3MatSerialiserView::Tell() {
    return m_file->Tell();
}

// Node count of a tree and its overflow trees.
// PON_TEST: conv=thiscall ret=int poke=0x4F000114:{0|0x4D000000} poke=0x4D000014:{0|0x4D000100} poke=0x4D000114:0
PON_FUNC(0x000A8DC3) s32 SX3LibraryTree::GetTotalCount() {
    s32 count = m_count;
    if (m_next != NULL)
        count += m_next->GetTotalCount();
    return count;
}

// ---- library lookups --------------------------------------------------------------------------
// An index past the end gives the first material.
// PON_TEST: conv=thiscall args={-1|0|1|5|6},int ret=ptr poke=0x4F000174:{0|1|6} poke=0x4F00016C:0x4D000000
PON_FUNC(0x000A8DD9) SX3Material* SX3MaterialLibrary::GetMaterial(s32 index, s32) {
    if (index >= m_materialCount)
        index = 0;
    return &m_materials[index];
}

// PON_TEST: conv=thiscall ret=void poke=0x0030FDE8:{0|0x4D000000}
PON_FUNC(0x000A8DF0) void SX3MaterialLibrary::EnableStreamTracking() {
    if (g_sx3MatLibResourceManager_0030FDE8 != NULL)
        g_sx3MatLibResourceManager_0030FDE8->Fn_0014C1A3();
    m_streamTracking = 1;
}

// PON_TEST: args={0|1|2|3|-1} ret=ptr
PON_FUNC(0x000A8E08) const char* SX3MaterialLibrary_PlatformName(s32 platform) {
    switch (platform) {
    case 0:
        return "PS2";
    case 1:
        return "Win32";
    case 2:
        return "Xbox";
    }
    return "Unknown platform";
}

// PON_TEST: conv=thiscall args=ptr ret=bool
PON_FUNC(0x000A8E2B) u8 SX3MaterialLibrary::ReturnTrue_000A8E2B(void*) {
    return 1;
}

// PON_TEST: conv=thiscall args=ptr,int ret=bool
PON_FUNC(0x000A8E30) u8 SX3MaterialLibrary::ReturnTrue_000A8E30(void*, s32) {
    return 1;
}

// An unknown kind leaves the suffix buffer uninitialised (as in the original).
// PON_TEST: args=str:levels\b1.lvl_3|str:matlib,{0|1|2|3},{0|1|2|3|4|5},{0|7|-12},{0|1|0x100} ret=void
PON_FUNC(0x000A8E35) void SX3MaterialLibrary_MakePath(char* path, s32 platform, s32 kind, s32 number, u8 text) {
    char numberText[0x34];
    char suffix[0x34];
    char* dot = strrchr(path, '.');
    if (dot != NULL)
        *dot = 0;
    strcat(path, text ? ".mlt" : ".mlb");
    switch (kind) {
    case 1:
        strcpy(suffix, "_ED");
        break;
    case 2:
        strcpy(suffix, "_IN");
        break;
    case 3:
        strcpy(suffix, "_SO");
        break;
    case 4:
        strcpy(suffix, "_LE");
        break;
    }
    switch (platform) {
    case 0:
        strcat(suffix, "P");
        break;
    case 1:
        strcat(suffix, "W");
        break;
    case 2:
        strcat(suffix, "X");
        break;
    }
    sprintf(numberText, "%d", number);
    strcat(suffix, numberText);
    strcat(path, suffix);
}

// ---- SUArray instances (SU_CommonFunctions.h) -----------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|100} ret=ptr stub=0x00046D5B:{0|0x4D000000|0x4D000000}
template <> PON_FUNC(0x000A8EF8) SUArray<SX3MatLibFileEntry>::SUArray(s32 capacity) {
    m_count = 0;
    m_capacity = capacity;
    void* block = operator new(capacity * sizeof(SX3MatLibFileEntry), SU_COMMONFUNCTIONS_FILE, 0x152);
    SX3MatLibFileEntry* data = NULL;
    if (block != NULL) {
        VectorConstructorIterator_MatLib_00011087(block, sizeof(SX3MatLibFileEntry), capacity,
                                                  (void*)&MatLibFileEntry_Ctor_00066A8B);
        data = (SX3MatLibFileEntry*)block;
    }
    m_data = data;
}

// PON_TEST: conv=thiscall args={0|1|100} ret=ptr
template <> PON_FUNC(0x000A8F5E) SUArray<void*>::SUArray(s32 capacity) {
    m_count = 0;
    m_capacity = capacity;
    m_data = (void**)operator new(capacity * sizeof(void*), SU_COMMONFUNCTIONS_FILE, 0x152);
}

// ---- library: lookups and texture data ----------------------------------------------------------
// Searches the materials for a CRC; `a2` is passed on to GetMaterial (unused there).
// PON_TEST: conv=thiscall args={0x1234|0x99|7},{0|1} ret=ptr execute=0x000A8DD9 poke=0x4F00016C:0x4D000000
// PON_TEST: poke=0x4F000174:{0|1|2|3} poke=0x4D00002C:{7|0x99} poke=0x4D000110:{0x1234|0x99} poke=0x4D0001F4:0x1234
PON_FUNC(0x000A8F8A) SX3Material* SX3MaterialLibrary::FindMaterialByCrc(u32 crc, s32 a2) {
    s32 count = m_materialCount;
    for (s32 i = 0; i < count; i++) {
        SX3Material* material = GetMaterial(i, 0);
        if (material->m_crc == crc) {
            if (a2 == 0)
                return material;
            return GetMaterial(i, a2);
        }
    }
    return NULL;
}

// Binary files only: hands the block between the two offsets to the resource
// manager and moves the file to its end.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000108:0x4D000000 poke=0x4D000000:0x002A0B4C
// PON_TEST: stub=0x00118610:{0|0|1} poke=0x0030FDE8:0x4C000000 out=0x001184D9:0:{0x100|0x2000}
PON_FUNC(0x000A8FC5) void SX3MaterialLibrary::SerialiseTextureData(sfSerialiser* s) {
    if (s->IsText())
        return;
    s32 start = s->m_file->Tell();
    s->Serialise(&start, "Texture Data Start");
    s32 end = s->m_file->Tell();
    s->Serialise(&end, "Texture Data End");
    s->m_file->Seek(end, 2);
    s32 size = end - start;
    void* data = SX3_FileDataAddress_00160896(start);
    g_sx3MatLibResourceManager_0030FDE8->AddTextureData_0016AC9B(this, data, size, 1);
}

// ---- data ----------------------------------------------------------------------------------------
// The library file identifier (SX3MaterialLibrary::Serialise); in this file's .data
// after its static string (0x002D0DB8).
PON_DATA(0x002D0DD4) const char* g_sx3MaterialLibraryId = "SX3MaterialLibrary";
