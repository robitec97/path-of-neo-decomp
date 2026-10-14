// SX3Material.h - materials and textures of a material library
// (Z:\M3\Code\Matrix\Shared\Rendering\SX3Material.cpp and SX3MaterialLibrary.cpp).
//
// What is known (see docs/findings/SX3Material.md):
//   * observed: SX3MaterialLibrary (RTTI, base suNonCopyable, vftable 0x00288DEC:
//     deleting destructor, Serialise) owns 0xE4-byte materials (+0x6C) and
//     0x80-byte textures (+0x70), read from a ".mlb"/".mlt" file by
//     sfSerialiser with the labels used as member names below.
//   * observed: a material's texture slots (+0xC0) point into the library's
//     textures; SG\SG_Material.cpp reads them (its SX3MaterialLayer is this
//     SX3Texture, its SX3MaterialProp this SX3MaterialProp).
//   * The class names SX3Material / SX3MaterialLibrary come from the file names,
//     the RTTI and the RimTrace message "SX3MaterialLibarary::Serialise()";
//     SX3Texture, SX3MaterialProp and all member names are descriptive
//     (hypotheses), mostly the serialiser labels.
#pragma once
#include <pon/pon.h>

class sfSerialiser;
class SX3Material;
class SX3MaterialLibrary;

// Global operator new with source position (SXAlloc.cpp, 0x00046D5B); `throw()`
// gives MSVC's NULL test before a constructor.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// The scene-graph texture made from an SX3Texture's pixel data
// (SG\SG_Texture.cpp, 0x3C bytes; only created and deleted here).
class sgTexture {
public:
    // 0x0017044B: (width, height, mip maps, format, format flags, pixel data)
    sgTexture(u32 width, u32 height, u32 mipCount, s32 format, s32 formatFlags, void* data);
    virtual ~sgTexture();
    u8 m_04[0x3C - 4];
};
PON_SIZE(sgTexture, 0x3C);

// The material's renderer: an sgMaterial_SX3LayerMaterial made by
// sgMaterial_Create (SG\SG_Material.cpp); only deleted here.
class SX3MaterialRenderer {
public:
    virtual ~SX3MaterialRenderer();
};

// A 0x14-byte shader property ("ShaderType", "Parameter0".."Parameter3").
// The constructor is also the element constructor of SX2CollisionMesh's
// materials (vector constructor iterator at 0x000FFAB3).
struct SX3MaterialProp {
    s32 m_type;            // 0x00 "ShaderType" (0x21 colour, 0x22, 0x24: SG_Material.cpp)
    f32 m_value[4];        // 0x04 "Parameter0".."Parameter3"

    SX3MaterialProp();                         // 0x000A888B
    s32 GetType();                             // 0x000A889C
    f32 GetValue(int i);                       // 0x000A889F
    void Serialise(sfSerialiser* s);           // 0x000A88AA
};
PON_SIZE(SX3MaterialProp, 0x14);

// One texture of the library (0x80 bytes).
class SX3Texture {
public:
    ~SX3Texture();                             // 0x000A8B1A (Release)
    void Release();                            // 0x000A8916
    void CreateTexture(sfSerialiser* s, s32 size);   // 0x000A8B1F (arguments unused)
    void Serialise(sfSerialiser* s);           // 0x000A8BB8

    char m_name[0x20];     // 0x00 "Name"
    u32 m_flags;           // 0x20 "Flags" (0x40, 0x80, 0x100, 0x400, 0x1000: SG_Material.cpp)
    u32 m_textureId;       // 0x24 "Texture ID"
    u32 m_crc;             // 0x28 "CRC" (version >= 4)
    u32 m_width;           // 0x2C "Width"
    u32 m_height;          // 0x30 "Height"
    u32 m_format;          // 0x34 "Format"
    u32 m_size;            // 0x38 "Size"
    u32 m_mipCount;        // 0x3C "Mip Map Count"
    u32 m_blending;        // 0x40 "Blending"
    u32 m_vramAddr;        // 0x44 "VRamAddr" (version >= 4)
    u32 m_refCount;        // 0x48 "RefCount" (version >= 4)
    f32 m_uvOffsetU;       // 0x4C "UVOffset u"
    f32 m_uvOffsetV;       // 0x50 "UVOffset v"
    f32 m_scaleU;          // 0x54 "Scale u"
    f32 m_scaleV;          // 0x58 "Scale v"
    // 0x5C "UVChannel" (version >= 5) in the file; CreateTexture takes it as the
    // offset of the pixel data and replaces it by the sgTexture.
    union {
        u32 m_uvChannel;
        sgTexture* m_texture;
    };
    s32 m_mipMapBias;      // 0x60 "MipMapBias" (version >= 3)
    f32 m_alpha;           // 0x64 "Alpha" (version >= 2)
    u8 m_68[0x70 - 0x68];
    s32 m_paletteSize;     // 0x70 "Palette size"
    s32 m_pixelDataSize;   // 0x74 "Pixel data size"
    u8 m_78[0x80 - 0x78];
};
PON_SIZE(SX3Texture, 0x80);
PON_OFFSET(SX3Texture, m_texture, 0x5C);
PON_OFFSET(SX3Texture, m_pixelDataSize, 0x74);

// One material of the library (0xE4 bytes).
class SX3Material {
public:
    ~SX3Material();                            // 0x000A8B94 (Release)
    void Release();                            // 0x000A892C
    u32 GetSortKey();                          // 0x000A8942
    SX3MaterialProp* GetProp(int i);           // 0x000A895E
    SX3Texture* GetTexture(int i);             // 0x000A896F
    void Serialise(sfSerialiser* s);           // 0x000A897D
    void ResolveTextures();                    // 0x000A8AB6
    u8 HasTextureFlag(u32 mask);               // 0x000A8AE7
    sgTexture* GetSgTexture(int i);            // 0x000A8B99
    void SetLibrary(SX3MaterialLibrary* library);   // 0x000A8BAA

    SX3MaterialLibrary* m_library;   // 0x00
    char m_name[0x20];     // 0x04 "Name"
    u32 m_flags;           // 0x24 "Flags"
    u32 m_materialId;      // 0x28 "MaterialID"
    u32 m_crc;             // 0x2C "CRC" (version >= 4)
    u32 m_blending;        // 0x30 "Blending"
    u32 m_sortGroup;       // 0x34 "SortGroup"
    u32 m_properties;      // 0x38 "Material Properties"
    f32 m_colour[4];       // 0x3C "Color"
    f32 m_alpha;           // 0x4C "Alpha"
    // 0x50 "UVTiling" (version >= 2) in the file; Serialise then replaces it by
    // the renderer from sgMaterial_Create.
    union {
        u32 m_uvTiling;
        SX3MaterialRenderer* m_renderer;
    };
    s32 m_layerCount;      // 0x54 "Layer Count"
    u16 m_textureIndex[4]; // 0x58 "TextureIndex"
    u8 m_60[0xC0 - 0x60];
    SX3Texture* m_textures[4];   // 0xC0
    SX3MaterialProp m_props[1];  // 0xD0 (version >= 3)
};
PON_SIZE(SX3Material, 0xE4);
PON_OFFSET(SX3Material, m_flags, 0x24);
PON_OFFSET(SX3Material, m_renderer, 0x50);
PON_OFFSET(SX3Material, m_textures, 0xC0);
PON_OFFSET(SX3Material, m_props, 0xD0);
