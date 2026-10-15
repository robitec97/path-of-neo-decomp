// SG_SXBackground.cpp - Z:\M3\Code\SG\SG_SXBackground.cpp (0x0016C6A6-0x0016D3EA): the scene
// graph side of the level background: per-object vertex colour buffers and light
// sets, the drawing of a sector's visible objects, the gamma ramps, and the
// static memory blocks of the level (XBMemory.h's map) with the std::map<u32, u32>
// and std::string members this file instantiated.
//
// Bounds: follows SG_SX3ResourceManager.cpp (0x0016C6A5); its .rdata runs from
// "Z:\M3\Code\SG\SG_SXBackground.cpp" (0x002AE1F0) to "DefaultGamma" (0x002AE2B4);
// BSS 0x00340FA0-0x003415A0 (six 256-byte gamma ramps and a flag).
// SG_SXBackgroundObject.cpp follows at 0x0016D3EB.
//
// Names: "sgProcessObjectHeader()" is named by its message; every other name is
// descriptive (hypothesis). The level structures follow src/unknown/Level3D2.cpp:
// a sector (0xF0 bytes) holds objects (0x90 bytes) and the level holds sectors
// (+0x9C) and object groups (+0xA4, 0xC0 bytes).
#include <pon/pon.h>

#include <pon/crt.h>

#include "SU/DkStdexcept.h"
#include "SU/DkString.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/XBMemory.h"

// ---- the level as this file reads it -----------------------------------------------------------
struct SGBgObject;
struct SGBgModel;

// An object's group (Level3D2.cpp's LevelObjectGroup; +0x4D the flags' second byte).
struct SGBgGroupRef {
    u8 m_00[0x4D];
    u8 m_flags4D;                    // 0x4D: bit 0 = always visible
};
// The scene graph part of an object (sgObjectHeader, 0x9C bytes, SG_SXBackgroundObject.cpp):
// the light set its shader reads.
struct SGBgObjectHeader {
    u8 m_00[0x0C];
    f32 m_lightPos[3][4];            // 0x0C: three light positions in object space (w = 1)
    f32 m_lightColour[3][4];         // 0x3C: their colours (a = 1)
    f32 m_ambient[4];                // 0x6C
    u8 m_7C[0x9C - 0x7C];
};
PON_OFFSET(SGBgObjectHeader, m_lightColour, 0x3C);
PON_OFFSET(SGBgObjectHeader, m_ambient, 0x6C);
// The background object of an object (object +0x6C): its name, vertex count and model.
struct SGBgObjectFile {
    u8 m_00[4];
    char m_name[0x24];               // 0x04
    s32 m_vertexCount;               // 0x28
    u8 m_2C[0xBC - 0x2C];
    SGBgModel* m_model;              // 0xBC: sgBackgroundObject
};
// An object of a sector (0x90 bytes; Level3D2.cpp's LevelObject).
struct SGBgObject {
    f32 m_matrix[16];                // 0x00
    f32 m_sphere[3];                 // 0x40: bounding sphere centre
    f32 m_radius;                    // 0x4C
    u32 m_flags;                     // 0x50: 2 lit, 0x80 never drawn, 0x100 no lights, 0x20000 visible,
                                     //       0x10000 / 0x200000 (bytes 0x51 / 0x52 tested below)
    u8 m_54[0x60 - 0x54];
    SGBgGroupRef* m_group;           // 0x60
    u8 m_64[0x6C - 0x64];
    SGBgObjectFile* m_file;          // 0x6C
    u16 m_70;
    s16 m_lod;                       // 0x72
    u8 m_74;
    u8 m_alpha;                      // 0x75
    u8 m_76[2];
    u32* m_colours;                  // 0x78: vertex colours (bytes r, g, b, a)
    SGBgObjectHeader* m_header;      // 0x7C
    u8 m_80[0x90 - 0x80];
};
PON_SIZE(SGBgObject, 0x90);
PON_OFFSET(SGBgObject, m_flags, 0x50);
PON_OFFSET(SGBgObject, m_colours, 0x78);
// The active lists of a sector (+0xB0).
struct SGBgActiveLists {
    s32 m_size;
    s32 m_visCount;                  // 0x04
    s32 m_colCount;                  // 0x08
    SGBgObject** m_vis;              // 0x0C
};
// A sector (0xF0 bytes).
struct SGBgSector {
    u8 m_00[2];
    u8 m_flags;                      // 0x02: bit 0 loaded
    u8 m_03[0x10 - 3];
    char m_name[0x30 - 0x10];        // 0x10
    s32 m_objectCount;               // 0x30
    u8 m_34[0x44 - 0x34];
    s32 m_lightCount;                // 0x44
    u8 m_48[0x68 - 0x48];
    SGBgObject* m_objects;           // 0x68
    u8 m_6C[0xB0 - 0x6C];
    SGBgActiveLists* m_active;       // 0xB0
    u8 m_B4[0xF0 - 0xB4];
};
PON_SIZE(SGBgSector, 0xF0);
PON_OFFSET(SGBgSector, m_objects, 0x68);
PON_OFFSET(SGBgSector, m_active, 0xB0);
// An object group of the level (0xC0 bytes, +0xA4).
struct SGBgLevelGroup {
    u8 m_00[0xBC];
    void* m_master;                  // 0xBC
};
PON_SIZE(SGBgLevelGroup, 0xC0);
// The level geometry.
struct SGBgLevel {
    u8 m_00[4];
    char m_name[0x48];               // 0x04
    s32 m_sectorCount;               // 0x4C
    u8 m_50[0x58 - 0x50];
    s32 m_groupCount;                // 0x58
    u8 m_5C[0x9C - 0x5C];
    SGBgSector* m_sectors;           // 0x9C
    u8 m_A0[4];
    SGBgLevelGroup* m_groups;        // 0xA4
    u8 m_A8[0xC0 - 0xA8];
    u32 m_flags;                     // 0xC0: 4 = streamed
};
PON_OFFSET(SGBgLevel, m_sectorCount, 0x4C);
PON_OFFSET(SGBgLevel, m_sectors, 0x9C);
PON_OFFSET(SGBgLevel, m_groups, 0xA4);
PON_OFFSET(SGBgLevel, m_flags, 0xC0);

// ---- other files' code ---------------------------------------------------------------------------
extern void* g_sgBgResourceManager_0030FDE8;         // g_resourceManager
PON_REF(0x0030FDE8, &g_sgBgResourceManager_0030FDE8);

// sgBackgroundObject (SG_SXBackgroundObject.cpp): draws an object (0x0016D63C), and
// its element list (sgRenderElement: +8 the vertex remap, slot 4 = unlock).
class SGBgElement;
struct SGBgElementVector {
    u8 m_alval;
    SGBgElement** m_first;           // 0x04
    SGBgElement** m_last;            // 0x08
    SGBgElement** m_end;             // 0x0C
    s32 size() const;                // 0x0015E4FC (shared instance)
};
PON_REF(0x0015E4FC, &SGBgElementVector::size);
struct SGBgModel {
    void Draw(SGBgObject* object, f32 depth, s32 mode);   // 0x0016D63C
    u8 m_00[4];
    SGBgElementVector m_elements;    // 0x04
};
PON_REF(0x0016D63C, &SGBgModel::Draw);
// The remap of an element's vertices into the object's (folded getters of other files).
struct SGBgRemap {
    u8 m_00[8];
    s32 m_count;                     // 0x08
};
class SGBgElement {
public:
    u32* GetRemap();                 // 0x00162F17: +8
    SGBgRemap* GetRemapInfo();       // 0x00117B81: +0xC
    void SetColours(void* buffer);   // 0x00162F3C (sgMesh: the colour vertex buffer)
};
PON_REF(0x00162F17, &SGBgElement::GetRemap);
PON_REF(0x00117B81, &SGBgElement::GetRemapInfo);
PON_REF(0x00162F3C, &SGBgElement::SetColours);
// sgVertexBuffer (SG_VertexBuffer.cpp): creation, the colour stream's lock (fills a
// {stride, data, count, ...} record) and slot 4 (unlock).
struct SGBgLock {
    s32 m_stride;
    u8* m_data;
    s32 m_08;
    s32 m_0C;
};
class SGBgVertexBuffer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void Unlock();           // 4
    void LockColours(SGBgLock* lock);   // 0x00170E17
};
PON_REF(0x00170E17, &SGBgVertexBuffer::LockColours);
SGBgVertexBuffer* sgVertexBuffer_Create_00170AC5(s32 count, u32 format);
PON_REF(0x00170AC5, &sgVertexBuffer_Create_00170AC5);
// The light gatherer (SX2Light_Gather, 0x000AD412): records of 0x40 bytes; the
// first holds the ambient colour (+0x28), the others a light (+0x38).
struct SGBgLightRecord {
    u8 m_00[0x28];
    f32 m_colour[4];                 // 0x28
    u8* m_light;                     // 0x38: position +8, colour bytes +0x28
    u8 m_3C[4];
};
PON_SIZE(SGBgLightRecord, 0x40);
s32 SX2Light_Gather_000AD412(SGBgSector* sector, const f32* center, f32 radius, SGBgLightRecord* records,
                             s32 maxLights, s32 recordSize, void* a7, u8 a8, u8 a9, u8 a10);
PON_REF(0x000AD412, &SX2Light_Gather_000AD412);
// The math library (Matrix.cpp): a copy, inversion and point transform.
struct SGBgMat4 {
    f32 m[16];
    SGBgMat4(const SGBgObject& object);                   // 0x0011012B (copy)
    bool Invert();                                        // 0x00110941
    void TransformPoint(const f32* in, f32* out) const;   // 0x00110BEC
    void Transform4(f32* out, const f32* in) const;       // 0x00038AF6 (out: x, y, z, w)
};
PON_REF(0x00110941, &SGBgMat4::Invert);
PON_REF(0x00110BEC, &SGBgMat4::TransformPoint);
PON_REF(0x00038AF6, &SGBgMat4::Transform4);
// The game's viewport (+0x238 the view matrix) and debug settings (+0x150).
extern u8* g_sgBgViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_sgBgViewport_002EEC5C);
extern u8* g_sgBgDebugSettings_002EF594;
PON_REF(0x002EF594, &g_sgBgDebugSettings_002EF594);
// The vertex buffer header allocator (XBBufferAllocator.cpp; the call is a folded
// empty function, 0x00023ECD).
class SGBgBufferAllocator {
public:
    void Hook_00023ECD();
};
PON_REF(0x00023ECD, &SGBgBufferAllocator::Hook_00023ECD);
extern SGBgBufferAllocator* g_sgBgBufferAllocator_00374E00;
PON_REF(0x00374E00, &g_sgBgBufferAllocator_00374E00);
// The folded empty function (0x00023ECD) also names allocations / data for a debug build.
void SGBg_Name_00023ECD(const void* data, const void* name);
PON_REF(0x00023ECD, &SGBg_Name_00023ECD);
// sgObjectHeader's constructor (SG_SXBackgroundObject.cpp).
SGBgObjectHeader* __thiscall sgObjectHeader_Construct_0016D4D2(void* header);
PON_REF(0x0016D4D2, &sgObjectHeader_Construct_0016D4D2);
void* operator new(unsigned int size, const char* file, int line) throw();   // SXAlloc.cpp 0x00046D5B
// The group setup (SG_SXBackgroundObject.cpp).
void SG_SetupGroup_0016E2C3(SGBgLevel* level, SGBgLevelGroup* group, s32 a3);
PON_REF(0x0016E2C3, &SG_SetupGroup_0016E2C3);
// XBMemory.cpp: the static memory blocks (g_xbMemoryMap, 0x0031031C).
extern XBMemoryMap g_xbMemoryMap;
PON_REF(0x0031031C, &g_xbMemoryMap);
