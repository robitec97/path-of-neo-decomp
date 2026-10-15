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
#include "unknown/VectorMath.h"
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
// The math library (Matrix.cpp's Mat4: copy, Invert, TransformPoint) and a
// point transform of another file (out: x, y, z, w).
struct SGBgMat4 {
    f32 m[16];
    void Transform4(f32* out, const f32* in) const;       // 0x00038AF6
};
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
// The folded empty function (0x00023ECD) also takes (name, data) pairs: allocation
// names, and the gamma ramps' names (hypothesis: a loader of a debug build).
void SGBg_Name_00023ECD(const void* a, const void* b);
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

// ---- data ----------------------------------------------------------------------------------------------
// The gamma ramps (red, green, blue: 256 bytes each) of the default and the
// NeoVision ("Codevision") palettes, and whether the default one was set up.
PON_DATA(0x00340FA0) u8 g_sgGammaNeoVision[3][0x100];
PON_DATA(0x003412A0) u8 g_sgGammaDefault[3][0x100];
PON_DATA(0x003415A0) u8 g_sgGammaDefaultSet;

// ---- objects and sectors ------------------------------------------------------------------------------
// Whether the level is streamed (its sectors are marked loaded as their clusters arrive).
// PON_TEST: args=ptr ret=bool poke=0x0030FDE8:{0|0x40500000|0x40500000} poke=0x400001C0:{0|4|0xFFFB|0xFFFF}
PON_FUNC(0x0016C6A6) bool SGBg_IsStreamed(SGBgLevel* level) {
    if (g_sgBgResourceManager_0030FDE8 != NULL && (level->m_flags & 4))
        return true;
    return false;
}

// Whether an object is shown: its group's always-visible bit or its own 0x20000 bit.
// PON_TEST: args={0|0x40000100} ret=int poke=0x40000160:{0|0x40100000} poke=0x4010004C:{0|0x100|0xFF00}
// PON_TEST: poke=0x40000150:{0|0x20000|0xFFFDFFFF}
PON_FUNC(0x0016C6C5) s32 SGBg_IsObjectVisible(SGBgObject* object) {
    if (object != NULL &&
        ((object->m_group != NULL && (object->m_group->m_flags4D & 1)) || (((u8*)&object->m_flags)[2] & 2)))
        return 1;
    return 0;
}

// Resets both gamma palettes to the identity.
// PON_TEST: ret=void poke=0x003415A0:{0|1}
PON_FUNC(0x0016C6E7) void SGBg_ResetGamma() {
    for (s32 i = 0; i < 0x100; i++) {
        g_sgGammaDefault[0][i] = (u8)i;
        g_sgGammaNeoVision[0][i] = (u8)i;
        g_sgGammaDefault[1][i] = (u8)i;
        g_sgGammaNeoVision[1][i] = (u8)i;
        g_sgGammaDefault[2][i] = (u8)i;
        g_sgGammaNeoVision[2][i] = (u8)i;
    }
    g_sgGammaDefaultSet = 0;
}

// A level that is not streamed has all its sectors loaded. /GL: the callee
// keeps ECX (the level), so it runs for real.
// PON_TEST: args=0x40000100 ret=void poke=0x0030FDE8:{0|0x40500000} poke=0x400001C0:{0|4}
// PON_TEST: poke=0x4000014C:{0|1|3} poke=0x4000019C:0x40100000 execute=0x0016C6A6
PON_FUNC(0x0016C71D) void SGBg_MarkAllSectorsLoaded(SGBgLevel* level) {
    if (SGBg_IsStreamed(level))
        return;
    SGBgSector* sector = level->m_sectors;
    for (s32 n = level->m_sectorCount; n > 0; n--, sector++)
        sector->m_flags |= 1;
}

// Draws a visible object (flag 0x20000, not 0x80) with an alpha below 0x80 as
// transparent (mode 0xD, flag 0x20); a fully transparent one (alpha 0) is skipped.
// PON_TEST: args=ptr,ptr,0x40000100,{0|0x3F800000|0xC0000000|0x7FC00000} ret=void poke=0x40000150:{0x20000|0x20080|0|0x200FF|0x20020}
// PON_TEST: poke=0x40000175:{0|1|0x7F|0x80|0xFF} poke=0x4000016C:0x40100000 poke=0x401000BC:{0|0x40200000|0x40200000}
PON_FUNC(0x0016C748) void SGBg_DrawObject(void* a1, void* a2, SGBgObject* object, f32 depth) {
    u32 flags = object->m_flags;
    if ((s8)flags < 0 || !(flags & 0x20000))
        return;
    s32 mode = depth != 0.0f ? 0xD : 0;
    object->m_flags = flags & ~0x20u;
    u8 alpha = object->m_alpha;
    if (alpha >= 1) {
        if (alpha < 0x80) {
            mode = 0xD;
            object->m_flags = (flags & ~0x20u) | 0x20;
        }
        if (object->m_file->m_model != NULL)
            object->m_file->m_model->Draw(object, depth, mode);
    }
}

// Draws an object at depth 0 with the given mode (no lod: -1).
// PON_TEST: args=0x40000100,{0|0xC|0x12} ret=void poke=0x40000150:{0|0x80|0x7F} poke=0x4000016C:0x40100000
// PON_TEST: poke=0x401000BC:{0|0x40200000|0x40200000}
PON_FUNC(0x0016C7B2) void SGBg_DrawObjectFlat(SGBgObject* object, s32 mode) {
    if ((object->m_flags & 0x80) || object->m_file->m_model == NULL)
        return;
    object->m_lod = -1;
    object->m_file->m_model->Draw(object, 0.0f, mode);
}

// ---- std::map<u32, u32> members instantiated here (XBMemory.h's XBMap) -------------------------------
// "tree": XBMemory.cpp's red-black tree of 0x18-byte nodes at 0x4B000000 (head,
// nil) .. 0x4B000E00 with keys 10..130 in order; "treemap": `this` is the map
// with that head; rotations and _Inc run.
// PON_FIXTURE tree: poke=0x4B000000:0x4B000400 poke=0x4B000004:0x4B000100
// PON_FIXTURE tree: poke=0x4B000008:0x4B000A00 poke=0x4B000014:0x101
// PON_FIXTURE tree: poke=0x4B000100:0x4B000200 poke=0x4B000104:0x4B000000 poke=0x4B000108:0x4B000300
// PON_FIXTURE tree: poke=0x4B000200:0x4B000400 poke=0x4B000204:0x4B000100 poke=0x4B000208:0x4B000000
// PON_FIXTURE tree: poke=0x4B000300:0x4B000700 poke=0x4B000304:0x4B000100 poke=0x4B000308:0x4B000A00
// PON_FIXTURE tree: poke=0x4B000400:0x4B000000 poke=0x4B000404:0x4B000200 poke=0x4B000408:0x4B000500
// PON_FIXTURE tree: poke=0x4B000500:0x4B000600 poke=0x4B000504:0x4B000400 poke=0x4B000508:0x4B000000
// PON_FIXTURE tree: poke=0x4B000600:0x4B000000 poke=0x4B000604:0x4B000500 poke=0x4B000608:0x4B000000
// PON_FIXTURE tree: poke=0x4B000700:0x4B000800 poke=0x4B000704:0x4B000300 poke=0x4B000708:0x4B000900
// PON_FIXTURE tree: poke=0x4B000800:0x4B000000 poke=0x4B000804:0x4B000700 poke=0x4B000808:0x4B000000
// PON_FIXTURE tree: poke=0x4B000900:0x4B000000 poke=0x4B000904:0x4B000700 poke=0x4B000908:0x4B000000
// PON_FIXTURE tree: poke=0x4B000A00:0x4B000B00 poke=0x4B000A04:0x4B000300 poke=0x4B000A08:0x4B000000
// PON_FIXTURE tree: poke=0x4B000B00:0x4B000000 poke=0x4B000B04:0x4B000A00 poke=0x4B000B08:0x4B000C00
// PON_FIXTURE tree: poke=0x4B000C00:0x4B000000 poke=0x4B000C04:0x4B000B00 poke=0x4B000C08:0x4B000E00
// PON_FIXTURE tree: poke=0x4B000E00:0x4B000000 poke=0x4B000E04:0x4B000C00 poke=0x4B000E08:0x4B000000
// PON_FIXTURE tree: poke=0x4B00040C:10 poke=0x4B00060C:20 poke=0x4B00050C:30 poke=0x4B00020C:40
// PON_FIXTURE tree: poke=0x4B00010C:50 poke=0x4B00080C:60 poke=0x4B00070C:70 poke=0x4B00090C:80
// PON_FIXTURE tree: poke=0x4B00030C:90 poke=0x4B000B0C:100 poke=0x4B000C0C:110 poke=0x4B000E0C:120
// PON_FIXTURE tree: poke=0x4B000A0C:130
// PON_FIXTURE tree: poke=0x4B000E14:{0|1} poke=0x4B000114:{0|1} poke=0x4B000214:{0|1} poke=0x4B000314:{0|1}
// PON_FIXTURE tree: poke=0x4B000414:{0|1} poke=0x4B000514:{0|1} poke=0x4B000614:{0|1} poke=0x4B000714:{0|1}
// PON_FIXTURE tree: poke=0x4B000814:{0|1} poke=0x4B000914:{0|1} poke=0x4B000A14:{0|1} poke=0x4B000B14:{0|1}
// PON_FIXTURE tree: poke=0x4B000C14:{0|1}
// PON_FIXTURE treemap: use=tree poke=0x4F000104:0x4B000000 poke=0x4F000108:{0|1|13}
// PON_FIXTURE treemap: execute=0x001565C9,0x001565FF,0x00156585
// "keys": a key pointer (0x40000100) to one of the keys, between them or outside.
// PON_FIXTURE keys: poke=0x40000100:{5|10|20|25|50|55|90|120|125|130|135}

struct SGBgMapValue {            // pair<const u32, u32>
    u32 m_key;
    u32 m_value;
};
struct SGBgMapIter {
    XBMapNode* m_node;
    void _Dec();                 // 0x0016C7E3
};
struct SGBgMapPairIb {           // pair<iterator, bool>
    XBMapNode* m_node;
    u8 m_inserted;
};

// iterator::_Dec.
// PON_TEST: conv=thiscall ret=void seeds=128 use=tree this=0x4A000000
// PON_TEST: poke=0x4A000000:{0x4B000000|0x4B000100|0x4B000200|0x4B000400|0x4B000600|0x4B000700|0x4B000900|0x4B000B00|0x4B000E00|0x4B000A00}
PON_FUNC(0x0016C7E3) void SGBgMapIter::_Dec() {
    if (m_node->isnil) {
        m_node = m_node->right;
    } else if (!m_node->left->isnil) {
        XBMapNode* node = m_node->left;
        while (!node->right->isnil)
            node = node->right;
        m_node = node;
    } else {
        XBMapNode* parent;
        while (!(parent = m_node->parent)->isnil && m_node == parent->left)
            m_node = parent;
        if (!parent->isnil)
            m_node = parent;
    }
}

// The node constructor.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,0x40400100,small ret=ptr poke=0x40400100:{3|0x7FFF} poke=0x40400104:int
PON_FUNC(0x0016C822) XBMapNode* __thiscall SGBgMapNode_Construct(XBMapNode* node, XBMapNode* left, XBMapNode* parent,
                                                                XBMapNode* right, const SGBgMapValue& value, char color) {
    node->left = left;
    node->parent = parent;
    node->right = right;
    node->key = value.m_key;
    node->value = value.m_value;
    node->color = color;
    node->isnil = 0;
    return node;
}

// _Lbound: the first node whose key is not less than `key`.
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=64 use=treemap use=keys
PON_FUNC(0x0016CB3A) XBMapNode* __thiscall SGBgMap_Lbound(const XBMap* map, const u32& key) {
    XBMapNode* where = map->m_head;
    XBMapNode* node = where->parent;
    while (!node->isnil) {
        if (node->key < key) {
            node = node->right;
        } else {
            where = node;
            node = node->left;
        }
    }
    return where;
}

// _Buynode.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,small ret=ptr stub=0x00046D72:{0|0x40500000|0x40500000}
PON_FUNC(0x0016CB63) XBMapNode* __thiscall SGBgMap_Buynode(XBMap* map, XBMapNode* left, XBMapNode* parent,
                                                         XBMapNode* right, const SGBgMapValue& value, char color) {
    XBMapNode* node = (XBMapNode*)operator new(sizeof(XBMapNode));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes operator new never returns NULL
    if (node != NULL)
        SGBgMapNode_Construct(node, left, parent, right, value, color);
    return node;
}

// find.
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr seeds=64 use=treemap use=keys execute=0x0016CB3A
PON_FUNC(0x0016CB92) SGBgMapIter* __thiscall SGBgMap_find(XBMap* map, SGBgMapIter* ret, const u32& key) {
    SGBgMapIter where;
    where.m_node = SGBgMap_Lbound(map, key);
    SGBgMapIter end;
    SGBgMapIter* result;
    if (where.m_node == map->m_head || key < where.m_node->key) {
        end.m_node = map->m_head;
        result = &end;
    } else {
        result = &where;
    }
    ret->m_node = result->m_node;
    return ret;
}

// ---- std::string::append(const string&, pos, count) ---------------------------------------------
// "string": `this` is a string (short or long) and `right` (0x40000100) another; _Grow
// (stubbed) may fail.
// Positions past the end (_Xran) only with a count of 0 or 1, and the too-long case
// (_Xlen) with a size of 0xFFFFFFF8, so that the copies after the stubbed throwers stay small.
// PON_FIXTURE string: poke=0x4F000104:{0x64636261|0x40800000} poke=0x4F000114:{0|3|20|0xFFFFFFF8} poke=0x4F000118:{15|31}
// PON_FIXTURE string: poke=0x40000104:{0x34333231|0x40900000} poke=0x40000114:{4|9|12}
// PON_TEST: conv=thiscall args=0x40000100,{0|1|4|13},{0|1|2|8} ret=ptr seeds=128 use=string
// PON_TEST: poke=0x40000118:{15|31} stub=0x00115E4E:{0|1|1}
PON_FUNC(0x0016CBCC) DkString& DkString::append(const DkString& right, u32 pos, u32 count) {
    if (right.m_size < pos)
        _Xran();
    u32 rest = right.m_size - pos;
    if (rest < count)
        count = rest;
    if (npos - m_size <= count)
        _Xlen();
    if (count != 0) {
        u32 newSize = m_size + count;
        if (_Grow(newSize, false)) {
            memcpy(_Myptr() + m_size, right.c_str() + pos, count);
            _Eos(newSize);
        }
    }
    return *this;
}

// ---- std::map<u32, u32> members (2) --------------------------------------------------------------
// The thrown object's construction as MSVC emits it (see SU_DataSet.cpp).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);

// _Insert: links a new red node under `where` and rebalances.
// The new node (0x4B000F00) is built by the real _Buynode / node constructor.
// PON_TEST: conv=thiscall args=ptr,{0|1},{0x4B000000|0x4B000200|0x4B000400|0x4B000600|0x4B000800|0x4B000900|0x4B000E00|0x4B000A00},ptr
// PON_TEST: ret=ptr seeds=512 use=treemap poke=0x4F000108:{0|1|13|0x1FFFFFFE} shallow=0x0016CB63,0x0016C822
// PON_TEST: stub=0x00046D72:{0x4B000F00}
PON_FUNC(0x0016CEFA) SGBgMapIter* __thiscall SGBgMap_Insert(XBMap* map, SGBgMapIter* ret, bool addLeft,
                                                          XBMapNode* where, const SGBgMapValue& value) {
    if (map->m_size >= 0x1FFFFFFE) {
        alignas(4) char textStorage[sizeof(DkString)];
        alignas(4) char objectStorage[sizeof(std::length_error)];
        DkString* text = new (textStorage) DkString("map/set<T> too long");
        std::length_error* object = new (objectStorage) std::length_error(*text);
        _CxxThrowException(object, &g_throwInfo_length_error);
    }
    XBMapNode* added = SGBgMap_Buynode(map, map->m_head, where, map->m_head, value, XBMAP_RED);
    map->m_size++;
    if (where == map->m_head) {
        map->m_head->parent = added;
        map->m_head->left = added;
        map->m_head->right = added;
    } else if (addLeft) {
        where->left = added;
        if (where == map->m_head->left)
            map->m_head->left = added;
    } else {
        where->right = added;
        if (where == map->m_head->right)
            map->m_head->right = added;
    }
    XBMapNode* node = added;
    while (node->parent->color == XBMAP_RED) {
        XBMapNode* parent = node->parent;
        if (parent == parent->parent->left) {
            XBMapNode* uncle = parent->parent->right;
            if (uncle->color == XBMAP_RED) {
                node->parent->color = XBMAP_BLACK;
                uncle->color = XBMAP_BLACK;
                node->parent->parent->color = XBMAP_RED;
                node = node->parent->parent;
            } else {
                if (node == parent->right) {
                    node = parent;
                    map->_Lrotate(node);
                }
                node->parent->color = XBMAP_BLACK;
                node->parent->parent->color = XBMAP_RED;
                map->_Rrotate(node->parent->parent);
            }
        } else {
            XBMapNode* uncle = parent->parent->left;
            if (uncle->color == XBMAP_RED) {
                node->parent->color = XBMAP_BLACK;
                uncle->color = XBMAP_BLACK;
                node->parent->parent->color = XBMAP_RED;
                node = node->parent->parent;
            } else {
                if (node == parent->left) {
                    node = parent;
                    map->_Rrotate(node);
                }
                node->parent->color = XBMAP_BLACK;
                node->parent->parent->color = XBMAP_RED;
                map->_Lrotate(node->parent->parent);
            }
        }
    }
    map->m_head->parent->color = XBMAP_BLACK;
    ret->m_node = added;
    return ret;
}

// std::string operator+(const string&, const string&).
// PON_TEST: args=ptr,ptr,ptr ret=ptr stub=0x0016CBCC:{0x40500000}
PON_FUNC(0x0016D061) DkString* DkConcat_0016D061(DkString* ret, const DkString& left, const DkString& right) {
    DkString text(left);
    new (ret) DkString(text.append(right, 0, DkString::npos));
    return ret;
}

// ---- the level's static memory blocks (XBMemory.h's map, g_xbMemoryMap) ----------------------------
// "mm": `this` is a memory map whose map is the test tree (head at +0xC), its
// current block / key at +0 / +4.
// PON_FIXTURE mm: use=tree poke=0x4F000108:0 poke=0x4F00010C:0x4B000000 poke=0x4F000110:{1|13}
// PON_FIXTURE mm: poke=0x4F000100:0x40600000 poke=0x4F000104:{0|50|90}

// Frees a block (key 0: the current one) and forgets it.
// PON_TEST: conv=thiscall args={0|10|50|55|130} ret=void seeds=64 use=mm execute=0x0016CB92,0x0016CB3A
// PON_TEST: poke=0x4B000110:{0|0x40700000} poke=0x4B000410:{0|0x40710000} poke=0x4B000A10:0x40720000
PON_FUNC(0x0016D0B3) void __thiscall SGBg_FreeStaticMemory(XBMemoryMap* memoryMap, u32 key) {
    if (key == 0)
        key = memoryMap->m_04;
    SGBgMapIter it;
    SGBgMap_find(&memoryMap->m_map, &it, key);
    XBStaticMemory* memory = (XBStaticMemory*)it.m_node->value;
    if (memory != NULL) {
        memory->~XBStaticMemory();
        operator delete(memory);
    }
    XBMapIter erased;
    erased.m_node = it.m_node;
    memoryMap->m_map.erase(&erased, erased);
    if (key == (u32)memoryMap->m_04) {
        memoryMap->m_00 = 0;
        memoryMap->m_04 = 0;
    }
}

// PON_TEST: args=int ret=void
PON_FUNC(0x0016D116) void SGBg_FreeLevelMemory(u32 key) {
    SGBg_FreeStaticMemory(&g_xbMemoryMap, key);
}

// insert(value): pair<iterator, bool>.
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr seeds=128 use=treemap use=keys
// PON_TEST: execute=0x0016C7E3 stub=0x0016CEFA:{0x40300000} out=0x0016CEFA:0:{0x4B000F00}
PON_FUNC(0x0016D125) SGBgMapPairIb* __thiscall SGBgMap_insert(XBMap* map, SGBgMapPairIb* ret,
                                                            const SGBgMapValue& value) {
    XBMapNode* node = map->m_head->parent;
    XBMapNode* where = map->m_head;
    bool addLeft = true;
    while (!node->isnil) {
        where = node;
        addLeft = value.m_key < node->key;
        node = addLeft ? node->left : node->right;
    }
    SGBgMapIter it;
    it.m_node = where;
    if (addLeft) {
        if (where == map->m_head->left) {
            ret->m_node = SGBgMap_Insert(map, &it, true, where, value)->m_node;
            ret->m_inserted = 1;
            return ret;
        }
        it._Dec();
    }
    if (it.m_node->key < value.m_key) {
        ret->m_node = SGBgMap_Insert(map, &it, addLeft, where, value)->m_node;
        ret->m_inserted = 1;
    } else {
        ret->m_node = it.m_node;
        ret->m_inserted = 0;
    }
    return ret;
}

// insert(hint, value).
// PON_TEST: conv=thiscall args=ptr,{0x4B000000|0x4B000400|0x4B000100|0x4B000900|0x4B000A00|0x4B000600},0x40000100
// PON_TEST: ret=ptr seeds=256 use=treemap use=keys execute=0x0016C7E3 stub=0x0016CEFA:{0x40300000}
// PON_TEST: out=0x0016CEFA:0:{0x4B000F00} stub=0x0016D125:{0x40310000} out=0x0016D125:0:{0x4B000F10}
PON_FUNC(0x0016D1B6) SGBgMapIter* __thiscall SGBgMap_insertHint(XBMap* map, SGBgMapIter* ret, SGBgMapIter where,
                                                               const SGBgMapValue& value) {
    if (map->m_size == 0) {
        SGBgMap_Insert(map, ret, true, map->m_head, value);
        return ret;
    }
    if (where.m_node == map->m_head->left) {
        if (value.m_key < where.m_node->key) {
            SGBgMap_Insert(map, ret, true, where.m_node, value);
            return ret;
        }
    } else if (where.m_node == map->m_head) {
        XBMapNode* last = map->m_head->right;
        if (last->key < value.m_key) {
            SGBgMap_Insert(map, ret, false, last, value);
            return ret;
        }
    } else {
        if (value.m_key < where.m_node->key) {
            SGBgMapIter before = where;
            before._Dec();
            if (before.m_node->key < value.m_key) {
                if (before.m_node->right->isnil)
                    SGBgMap_Insert(map, ret, false, before.m_node, value);
                else
                    SGBgMap_Insert(map, ret, true, where.m_node, value);
                return ret;
            }
        }
        if (where.m_node->key < value.m_key) {
            XBMapIter after;
            after.m_node = where.m_node;
            after._Inc();
            if (after.m_node == map->m_head || value.m_key < after.m_node->key) {
                if (where.m_node->right->isnil)
                    SGBgMap_Insert(map, ret, false, where.m_node, value);
                else
                    SGBgMap_Insert(map, ret, true, after.m_node, value);
                return ret;
            }
        }
    }
    SGBgMapPairIb result;
    ret->m_node = SGBgMap_insert(map, &result, value)->m_node;
    return ret;
}

// operator[]: the value for `key`, inserted as 0 when missing.
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=64 use=treemap use=keys execute=0x0016CB3A
// PON_TEST: stub=0x0016D1B6:{0x40300000} out=0x0016D1B6:0:{0x4B000F00}
PON_FUNC(0x0016D291) u32& __thiscall SGBgMap_index(XBMap* map, const u32& key) {
    SGBgMapIter where;
    where.m_node = SGBgMap_Lbound(map, key);
    if (where.m_node == map->m_head || key < where.m_node->key) {
        SGBgMapValue value;
        value.m_key = key;
        value.m_value = 0;
        where = *SGBgMap_insertHint(map, &where, where, value);
    }
    return where.m_node->value;
}

// Makes a level's block current (made, 2 MB, when missing and `create`); key 0
// clears the current block.
// PON_TEST: conv=thiscall args={0|10|50|55|130},{0|1} ret=ptr seeds=64 use=mm execute=0x0016CB92,0x0016CB3A
// PON_TEST: poke=0x4B000110:{0|0x40700000} poke=0x4B000410:0x40710000 stub=0x00046D5B:{0|0x40800000|0x40800000}
// PON_TEST: stub=0x0016D291:{0x40900000}
PON_FUNC(0x0016D2D3) XBStaticMemory* __thiscall SGBg_SelectStaticMemory(XBMemoryMap* memoryMap, u32 key, bool create) {
    if (key != 0) {
        SGBgMapIter it;
        SGBgMap_find(&memoryMap->m_map, &it, key);
        if (it.m_node != memoryMap->m_map.m_head) {
            memoryMap->m_00 = (s32)it.m_node->value;
            memoryMap->m_04 = key;
            return (XBStaticMemory*)memoryMap->m_00;
        }
        if (create) {
            XBStaticMemory* memory = new ("../Code/General/XBMemory.h", 0xB8) XBStaticMemory(0x200000);
            SGBg_Name_00023ECD(memory, "XBStaticMemory");
            SGBgMap_index(&memoryMap->m_map, key) = (u32)memory;
            memoryMap->m_00 = (s32)memory;
            memoryMap->m_04 = key;
            return memory;
        }
    }
    memoryMap->m_00 = 0;
    memoryMap->m_04 = 0;
    return NULL;
}

// ---- drawing and lighting ------------------------------------------------------------------------------
// Draws the visible objects of a sector's active list; the depth is the object's
// view-space z (flag 0x10000), 0, or -2 for flagged objects in a debug mode.
// "sector": the active list (0x40100000) of three objects 0x40200000.. with a model.
// PON_FIXTURE sector: poke=0x400001B0:0x40100000 poke=0x40100004:{0|1|3} poke=0x4010000C:0x40110000
// PON_FIXTURE sector: poke=0x40110000:0x40200000 poke=0x40110004:0x40200090 poke=0x40110008:0x40200120
// PON_FIXTURE sector: poke=0x40200050:{0x20000|0x20100|0x120000|0x120100|0x10000} poke=0x402000E0:{0x20100|0x20000}
// PON_FIXTURE sector: poke=0x40200170:{0x120000|0x20000} poke=0x40200060:0 poke=0x402000F0:0 poke=0x40200180:0
// PON_TEST: args=ptr,0x40000100 ret=void seeds=64 use=sector poke=0x002EF594:0x40300000 poke=0x40300150:{0|1}
// PON_TEST: poke=0x002EEC5C:0x40400000 execute=0x0016C6C5 stub=0x00038AF6:{0} out=0x00038AF6:0@8:{0|0x3F800000|0x42000000}
PON_FUNC(0x0016C854) void SGBg_DrawSector(void* a1, SGBgSector* sector) {
    bool debugMode = *(s32*)(g_sgBgDebugSettings_002EF594 + 0x150) != 0;
    SGBgObject** objects = sector->m_active->m_vis;
    s32 count = sector->m_active->m_visCount;
    for (; count > 0; count--) {
        SGBgObject* object = *objects++;
        if (!SGBg_IsObjectVisible(object))
            continue;
        f32 depth;
        if (debugMode && (((u8*)&object->m_flags)[2] & 0x10)) {
            depth = -2.0f;
        } else if (((u8*)&object->m_flags)[1] & 1) {
            f32 view[4];
            ((SGBgMat4*)(g_sgBgViewport_002EEC5C + 0x238))->Transform4(view, object->m_sphere);
            depth = view[2];
        } else {
            depth = 0.0f;
        }
        SGBg_DrawObject(a1, sector, object, depth);
    }
}

// Gives every lit object (flag 2, visible, not flag 0x100) the ambient colour and
// up to three lights around it, in object space.
// "lit": two objects (0x40100000) of the sector, each with an object header
// (0x40400000 / 0x40410000); the light records come from the gatherer's out-parameter.
// PON_FIXTURE lit: poke=0x40000130:{0|1|2} poke=0x40000168:0x40100000
// PON_FIXTURE lit: poke=0x40100050:{2|0x20002|0x20102|0x20000} poke=0x401000E0:{0x20002|2}
// PON_FIXTURE lit: poke=0x40100060:0 poke=0x401000F0:0 poke=0x4010007C:{0x40400000|0x40400000|0} poke=0x4010010C:0x40410000
// PON_TEST: args=ptr,ptr,0x40000100 ret=void seeds=96 use=lit execute=0x0016C6C5
// PON_TEST: stub=0x000AD412:{0|1|2|3|4} out=0x000AD412:3@0x28:{0x437F0000|0x3F800000} out=0x000AD412:3@0x78:{0x40500000}
// PON_TEST: out=0x000AD412:3@0xB8:{0x40510000} out=0x000AD412:3@0xF8:{0x40500000}
// PON_TEST: poke=0x40500008:0x3F800000 poke=0x4050000C:0x40000000 poke=0x40500010:0xC0400000 poke=0x40500028:0x00FF8040
// PON_TEST: poke=0x40510008:0x41200000 poke=0x40510028:0x00102030
// PON_TEST: stub=0x00110BEC:{0} out=0x00110BEC:1@0:{0x3F800000|0x40000000} out=0x00110BEC:1@4:{0|0x3F000000}
// PON_TEST: out=0x00110BEC:1@8:{0xBF800000} deref=0x00110BEC:0:12
PON_FUNC(0x0016C8EC) void SGBg_LightObjects(void* a1, void* a2, SGBgSector* sector) {
    if (sector->m_objectCount == 0)
        return;
    SGBgLightRecord lights[8];
    for (s32 i = 0; i < 8; i++) {
        lights[i].m_colour[0] = 0.0f;
        lights[i].m_colour[1] = 0.0f;
        lights[i].m_colour[2] = 0.0f;
        lights[i].m_colour[3] = 0.0f;
    }
    SGBgObject* object = sector->m_objects;
    for (s32 n = sector->m_objectCount; n > 0; n--, object++) {
        u32 flags = object->m_flags;
        if (!((flags >> 1) & 1) || !SGBg_IsObjectVisible(object) || (flags & 0x100))
            continue;
        s32 count = SX2Light_Gather_000AD412(sector, object->m_sphere, object->m_radius, lights, 3, 0x40, NULL, 1,
                                             0, 1);
        if (count <= 0)
            continue;
        SGBgObjectHeader* header = object->m_header;
        if (header == NULL)
            return;
        Mat4 toObject(*(const Mat4*)object);
        toObject.Invert();
        header->m_ambient[0] = lights[0].m_colour[0] * (1.0f / 255.0f);
        header->m_ambient[1] = lights[0].m_colour[1] * (1.0f / 255.0f);
        header->m_ambient[2] = lights[0].m_colour[2] * (1.0f / 255.0f);
        header->m_ambient[3] = lights[0].m_colour[3] * (1.0f / 255.0f);
        s32 used = count - 1;
        for (s32 i = 0; i < used; i++) {
            u8* light = lights[i + 1].m_light;
            header->m_lightColour[i][0] = (f32)light[0x28] * (1.0f / 255.0f);
            header->m_lightColour[i][1] = (f32)light[0x29] * (1.0f / 255.0f);
            header->m_lightColour[i][2] = (f32)light[0x2A] * (1.0f / 255.0f);
            header->m_lightColour[i][3] = 1.0f;
            Vec3 world;
            world.x = *(f32*)(light + 8);
            world.y = *(f32*)(light + 0xC);
            world.z = *(f32*)(light + 0x10);
            Vec3 local;
            toObject.TransformPoint(&world, &local);
            header->m_lightPos[i][0] = local.x;
            header->m_lightPos[i][1] = local.y;
            header->m_lightPos[i][2] = local.z;
            header->m_lightPos[i][3] = 1.0f;
        }
        for (s32 i = used; i < 3; i++) {
            header->m_lightColour[i][0] = 0.0f;
            header->m_lightColour[i][1] = 0.0f;
            header->m_lightColour[i][2] = 0.0f;
            header->m_lightColour[i][3] = 1.0f;
            header->m_lightPos[i][0] = 1.0f;
            header->m_lightPos[i][1] = 0.0f;
            header->m_lightPos[i][2] = 0.0f;
            header->m_lightPos[i][3] = 1.0f;
        }
    }
}

// ---- vertex colours and level setup -----------------------------------------------------------------
// Gives an object its sgObjectHeader and its model's elements a colour vertex
// buffer from the object's vertex colours (bytes r, g, b, a made 0xAARRGGBB),
// through the element's vertex remap when it has one.
// "hdr": the object file (0x40000100) and the object (0x40100100) with colours; the model
// (0x40200000) has two elements; the vertex buffer stub returns one with sgVertexBuffer_Xbox's
// vftable and its lock gives a stride / data.
// PON_FIXTURE hdr: poke=0x40000128:{0|3|3|3} poke=0x400001BC:{0|0x40200000|0x40200000}
// PON_FIXTURE hdr: poke=0x40200008:0x40210000 poke=0x4020000C:{0x40210000|0x40210004|0x40210008}
// PON_FIXTURE hdr: poke=0x40210000:0x40220000 poke=0x40210004:0x40230000
// PON_FIXTURE hdr: poke=0x40240000:2 poke=0x40240004:0 poke=0x40240008:1 poke=0x40250008:{0|2|3}
// PON_FIXTURE hdr: poke=0x40100178:0x40300000 poke=0x40300000:0x11223344 poke=0x40300004:0x55667788
// PON_FIXTURE hdr: poke=0x40300008:0x99AABBCC
// PON_TEST: args=0x40000100,0x40100100 ret=void seeds=64 use=hdr execute=0x0015E4FC
// PON_TEST: stub=0x00046D5B:{0|0x40400000|0x40400000} stub=0x00170AC5:{0x40500000} poke=0x40500000:0x002AEA2C
// PON_TEST: out=0x00170E17:0@0:{4|8} out=0x00170E17:0@4:{0x40600000} deref=0x00170E17:0:16
// PON_TEST: stub=0x00162F17:{0|0x40240000} stub=0x00117B81:{0x40250000}
PON_FUNC(0x0016CC61) void sgProcessObjectHeader(SGBgObjectFile* file, SGBgObject* object) {
    object->m_header = NULL;
    if (file->m_vertexCount == 0) {
        RimTrace("sgProcessObjectHeader() - no vertices in background object %s\n", file->m_name);
        return;
    }
    void* memory = operator new(0x9C, "Z:\\M3\\Code\\SG\\SG_SXBackground.cpp", 0x95);
    object->m_header = memory != NULL ? sgObjectHeader_Construct_0016D4D2(memory) : NULL;
    SGBgModel* model = file->m_model;
    if (model == NULL)
        return;
    s32 count = model->m_elements.size();
    if (count == 0)
        return;
    for (s32 i = 0; i < count; i++) {
        SGBgElement* element = model->m_elements.m_first[i];
        u32* remap = element->GetRemap();
        if (remap == NULL) {
            s32 vertices = file->m_vertexCount;
            SGBgVertexBuffer* buffer = sgVertexBuffer_Create_00170AC5(vertices, 0x10000);
            SGBgLock lock;
            lock.m_data = NULL;
            lock.m_08 = 0;
            lock.m_stride = 0;
            lock.m_0C = 0;
            buffer->LockColours(&lock);
            for (s32 j = 0; j < vertices; j++) {
                u8* c = (u8*)&object->m_colours[j];
                *(u32*)(lock.m_data + j * lock.m_stride) = (u32)c[3] << 24 | (u32)c[0] << 16 | (u32)c[1] << 8 | c[2];
            }
            buffer->Unlock();
            element->SetColours(buffer);
        } else {
            s32 vertices = element->GetRemapInfo()->m_count;
            SGBgVertexBuffer* buffer = sgVertexBuffer_Create_00170AC5(vertices, 0x10000);
            SGBgLock lock;
            lock.m_data = NULL;
            lock.m_08 = 0;
            lock.m_stride = 0;
            lock.m_0C = 0;
            buffer->LockColours(&lock);
            for (s32 j = 0; j < vertices; j++) {
                u8* c = (u8*)&object->m_colours[remap[j]];
                *(u32*)(lock.m_data + j * lock.m_stride) = (u32)c[3] << 24 | (u32)c[0] << 16 | (u32)c[1] << 8 | c[2];
            }
            buffer->Unlock();
            element->SetColours(buffer);
        }
    }
}

// Sets up a level's background (unless it is streamed): clears and sets up the
// groups, and makes the object headers of every sector.
// "lvl": two groups and two sectors (one object each).
// PON_FIXTURE lvl: poke=0x40000158:{0|1|2} poke=0x400001A4:0x40100000 poke=0x4000014C:{0|1|2}
// PON_FIXTURE lvl: poke=0x4000019C:0x40200000 poke=0x40200030:{0|1|2} poke=0x40200068:0x40300000
// PON_FIXTURE lvl: poke=0x40200120:1 poke=0x40200158:0x40310000 poke=0x4030006C:0x40400000 poke=0x403000FC:0x40410000
// PON_FIXTURE lvl: poke=0x4031006C:0x40420000
// PON_TEST: args=0x40000100 ret=bool seeds=48 use=lvl poke=0x0030FDE8:{0|0x40500000} poke=0x400001C0:{0|4|0}
// PON_TEST: poke=0x00374E00:0x40600000 execute=0x0016C6A6
PON_FUNC(0x0016CE2F) bool SGBg_SetupLevel(SGBgLevel* level) {
    g_sgBgBufferAllocator_00374E00->Hook_00023ECD();
    if (!SGBg_IsStreamed(level)) {
        SGBgLevelGroup* group = level->m_groups;
        for (s32 n = level->m_groupCount; n > 0; n--, group++)
            group->m_master = NULL;
        group = level->m_groups;
        for (s32 n = level->m_groupCount; n > 0; n--, group++)
            SG_SetupGroup_0016E2C3(level, group, 0);
        SGBgSector* sector = level->m_sectors;
        for (s32 n = level->m_sectorCount; n > 0; n--, sector++) {
            RimTrace("Lights in section %s: %d\n", sector->m_name, sector->m_lightCount);
            SGBgObject* object = sector->m_objects;
            for (s32 k = sector->m_objectCount; k > 0; k--, object++)
                sgProcessObjectHeader(object->m_file, object);
        }
    }
    SGBg_MarkAllSectorsLoaded(level);
    return true;
}

// Loads a level's background: identity gamma ramps, then the setup inside the
// level's static memory block.
// PON_TEST: args=ptr ret=bool poke=0x003415A0:{0|1}
PON_FUNC(0x0016D37F) bool SGBg_LoadLevel(SGBgLevel* level) {
    SGBg_ResetGamma();
    SGBg_Name_00023ECD(level->m_name, g_sgGammaDefault);
    if (!g_sgGammaDefaultSet)
        SGBg_Name_00023ECD("DefaultGamma", g_sgGammaDefault);
    SGBg_Name_00023ECD("DefaultGamma_NeoVision", g_sgGammaNeoVision);
    SGBg_SelectStaticMemory(&g_xbMemoryMap, (u32)level, true);
    SGBg_SetupLevel(level);
    SGBg_SelectStaticMemory(&g_xbMemoryMap, 0, true);
    return true;
}
