// SG_SXPrim.cpp - the scene graph primitive SG_SXPrim (0x0016F101-0x0016FAE8; file name a
// hypothesis from the class and its messages "SG_SXPrim::Vertex()", "SG_SXPrim::UnFreeze()").
//
// Class names from RTTI: SX3Primitive (vftable 0x002AE5D4, the game's immediate-mode
// primitive interface; SX3Prim.cpp makes one) and SG_SXPrim (bases SX3Primitive and
// sgRenderElement; vftables 0x002AE634 and, for the sgRenderElement part at +0x48,
// 0x002AE61C). SG_SXPrim builds strips vertex by vertex into a static buffer
// (0x0034B300) and copies them into its own vertex buffer when frozen. The same state
// block holds a queue of textured screen quads (0x0034B300 .. 0x00366F50) that
// SGPrim_DrawQuads (MG_Display.cpp's user interface pass) sorts by depth and draws.
//
// The classes are written as plain structures with their vftable pointers set by hand:
// the reconstruction cannot name SG_SXPrim's second vftable (the harness maps only
// primary vftables). Method names are descriptive (hypotheses) except Vertex and
// UnFreeze; slot numbers refer to the SG_SXPrim vftable.
//
// Bounds: follows SG_SXChar_Export.cpp; its .rdata holds the SX3Primitive / SG_SXPrim
// vftables (0x002AE5D4..) and the messages up to 0x002AE6E0; .data 0x002E1A9C (the
// end of the vertex buffer) and 0x002E1AF0 (the default quad depth); BSS 0x0034B300-
// 0x00366F50. sgSceneNode's code follows at 0x0016FAE9.
#include <pon/pon.h>

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"

// Placement new (constructs in given storage) and SXAlloc.cpp's operator delete.
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}
void operator delete(void* p);

// ---- other files' code ---------------------------------------------------------------------------
void Critter_SinCos(f32 angle, f32* s, f32* c);                        // SX3Critters.cpp
PON_REF(0x000BB51E, &Critter_SinCos);
s32 sgVertexFormat_Size_00170A50(u32 format);                          // SG_VertexBuffer.cpp
PON_REF(0x00170A50, &sgVertexFormat_Size_00170A50);
extern "C" void qsort(void* base, unsigned int count, unsigned int size, int (*compare)(const void*, const void*));
// sgRenderElement's constructor and destructor (SG_RenderElement.cpp), on the +0x48 part.
void* __thiscall SGPrim_ElementConstruct_00168734(void* element);
PON_REF(0x00168734, &SGPrim_ElementConstruct_00168734);
void __thiscall SGPrim_ElementDestroy_0016875A(void* element);
PON_REF(0x0016875A, &SGPrim_ElementDestroy_0016875A);
// suSafeDelete for a polymorphic pointer (the folded instance 0x00114D44).
void SGPrim_SafeDelete_00114D44(void* pointer);
PON_REF(0x00114D44, &SGPrim_SafeDelete_00114D44);
extern Mat4 g_mat4Identity_0030BF80;
PON_REF(0x0030BF80, &g_mat4Identity_0030BF80);
// The display (index of AddMatrix) and the depth of the current primitive for the
// materials (0x0033EA48, SG_Material.cpp).
class sgDisplay;
sgDisplay* SGPrim_GetDisplay_0015F1CC();
PON_REF(0x0015F1CC, &SGPrim_GetDisplay_0015F1CC);
s16 __thiscall SGPrim_AddMatrix_0015F30D(sgDisplay* display, const Mat4* m);
PON_REF(0x0015F30D, &SGPrim_AddMatrix_0015F30D);
extern f32 g_sgPrimDepth_0033EA48;
PON_REF(0x0033EA48, &g_sgPrimDepth_0033EA48);
// Materials: an sgMaterial's slot 1 (Apply) and slot 2 (AddToRenderLists); the
// SX3Material owning it (+0x50) and its textures.
class SGPrimRenderer {
public:
    virtual void vf00();
    virtual void Apply(void* object, s32 pass);                          // 1
    virtual void AddToRenderLists(s32 key, void* value, void* object);   // 2
};
struct SGPrimTexture {
    u8 m_00[0x20];
    u32 m_flags;                  // 0x20: 0x200 movie, 0x800 waits for its movie
    u8 m_24[0x5C - 0x24];
    void* m_texture;              // 0x5C: the sgTexture
};
struct SGPrimMaterial {
    SGPrimTexture* GetTexture(s32 index);   // 0x000A896F (SX3Material::GetTexture)
    u8 m_00[0x50];
    SGPrimRenderer* m_renderer;   // 0x50
};
PON_REF(0x000A896F, &SGPrimMaterial::GetTexture);
// The movie player: pauses the game's sounds while a movie texture starts.
void MoviePlayer_SetGameSoundPaused_0003DBBA(s32 paused);
PON_REF(0x0003DBBA, &MoviePlayer_SetGameSoundPaused_0003DBBA);
// The graphics device (SG_GraphicsDevice.h slots: 3 SetCullMode, 43 GetTexture,
// 53 SetDepthRange, 59 DrawPrimitive, 61 DrawPrimitiveUP).
class SGPrimTextureObject {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05();
    virtual void Used();                                                  // 6
};
class SGPrimDevice {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02();
    virtual void SetCullMode(s32 mode);                                   // 3
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08();
    virtual void vf09(); virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13();
    virtual void vf14(); virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18();
    virtual void vf19(); virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28();
    virtual void vf29(); virtual void vf30(); virtual void vf31(); virtual void vf32(); virtual void vf33();
    virtual void vf34(); virtual void vf35(); virtual void vf36(); virtual void vf37(); virtual void vf38();
    virtual void vf39(); virtual void vf40(); virtual void vf41(); virtual void vf42();
    virtual SGPrimTextureObject* GetTexture(s32 stage);                  // 43
    virtual void vf44(); virtual void vf45(); virtual void vf46(); virtual void vf47(); virtual void vf48();
    virtual void vf49(); virtual void vf50(); virtual void vf51(); virtual void vf52();
    virtual void SetDepthRange(s32 index);                               // 53
    virtual void vf54(); virtual void vf55(); virtual void vf56(); virtual void vf57(); virtual void vf58();
    virtual void DrawPrimitive(s32 type, void* buffer, s32 count, s32 unused);         // 59
    virtual void vf60();
    virtual void DrawPrimitiveUP(s32 type, const void* vertices, s32 count, s32 stride);   // 61
    void GetDepthRangeTransform(s32 index, f32* scale, f32* offset);    // 0x00160323
};
PON_REF(0x00160323, &SGPrimDevice::GetDepthRangeTransform);
extern SGPrimDevice* g_sgPrimDevice_003282D8;
PON_REF(0x003282D8, &g_sgPrimDevice_003282D8);
// RimTrace.cpp's ColourF::PackARGB (clamps, 0xAARRGGBB).
struct SGPrimColour {
    f32 r, g, b, a;
    u32 PackARGB() const;         // 0x00117251
};
PON_REF(0x00117251, &SGPrimColour::PackARGB);

// The vertex buffer of a primitive (sgVertexBuffer: slot 3 locks, slot 4 unlocks).
class SGPrimVertexBuffer {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02();
    virtual void* Lock();                                                 // 3
    virtual void Unlock();                                                // 4
    s32 m_04;
    s32 m_count;                  // 0x08
    s32 m_stride;                 // 0x0C
};
SGPrimVertexBuffer* sgVertexBuffer_Create_00170AC5(s32 count, u32 format);
PON_REF(0x00170AC5, &sgVertexBuffer_Create_00170AC5);

// ---- the classes ---------------------------------------------------------------------------------
// SX3Primitive's own slots are empty bodies folded across the program (0x0016F108
// ret 0xC, 0x0016F10B ret 4, 0x0016F10E ret 0x10, 0x0016F111 ret 8; SG_SXPrim keeps
// several of them).
struct SX3Primitive {
    const void* m_vptr;           // 0x00
    void Empty4(s32 a);                                                   // 0x0016F10B
    void Empty8(s32 a, s32 b);                                            // 0x0016F111
    void Empty12(s32 a, s32 b, s32 c);                                    // 0x0016F108
    void Empty16(s32 a, s32 b, s32 c, s32 d);                             // 0x0016F10E
};

struct SG_SXPrim {
    const void* m_vptr;           // 0x00: SX3Primitive part
    u8 m_04[0x48 - 4];
    const void* m_elementVptr;    // 0x48: sgRenderElement part
    SGPrimRenderer* m_material;   // 0x4C: sgRenderElement::m_material
    SGPrimVertexBuffer* m_buffer; // 0x50: made when frozen
    s32 m_append;                 // 0x54: 1 (UnFreeze's argument)
    s32 m_58;                     // 0x58: 1
    s32 m_useMatrix;              // 0x5C: draw with m_matrix
    Mat4 m_matrix;                // 0x60
    s32 m_alpha;                  // 0xA0: 0xFF
    f32 m_depth;                  // 0xA4
    f32 m_A8;                     // 0xA8

    void SetUseMatrix(s32 use);                                           // 1: 0x0016F230
    void SetMaterial(SGPrimMaterial* material);                           // 2: 0x0016F2C2
    void Submit(SGPrimMaterial* material, s32 a2, s32 a3);                // 3: 0x0016F25F
    void Freeze();                                                        // 5: 0x0016F51A
    void Begin();                                                         // 6: 0x0016F2D7
    void End();                                                           // 7: 0x0016F304
    void Vertex(f32 x, f32 y, f32 z);                                     // 8: 0x0016F319
    void Colour(u8 r, u8 g, u8 b, u8 a);                                  // 9: 0x0016F852
    void TexCoord(f32 u, f32 v);                                          // 10: 0x0016F4AE
    void Normal(f32 x, f32 y, f32 z);                                     // 11: 0x0016F4DD
    void SetAlpha(s32 alpha);                                             // 15: 0x0016F23A
    s32 GetAlpha();                                                       // 16: 0x0016F247
    void SetMatrix(const Mat4* m);                                        // 17: 0x0016F2CF
    void UnFreeze(s32 append);                                            // 18: 0x0016F588
    void SetDepth(f32 depth);                                             // 19: 0x0016F24E
};
PON_OFFSET(SG_SXPrim, m_elementVptr, 0x48);
PON_OFFSET(SG_SXPrim, m_matrix, 0x60);
PON_OFFSET(SG_SXPrim, m_A8, 0xA8);
PON_SIZE(SG_SXPrim, 0xAC);

extern const void* const g_SX3Primitive_vftable[17];
PON_REF(0x002AE5D4, &g_SX3Primitive_vftable);
extern const void* const g_SG_SXPrim_vftable[20];
PON_REF(0x002AE634, &g_SG_SXPrim_vftable);
extern const void* const g_SG_SXPrim_vftable48[4];
PON_REF(0x002AE61C, &g_SG_SXPrim_vftable48);

// A queued screen quad (0x4C bytes).
struct SGPrimQuad {
    f32 m_left, m_top;            // 0x00
    f32 m_right, m_bottom;        // 0x08
    f32 m_uvTL[2];                // 0x10: texture coordinates of the corners
    f32 m_uvBL[2];                // 0x18
    f32 m_uvTR[2];                // 0x20
    f32 m_uvBR[2];                // 0x28
    SGPrimColour m_colour;        // 0x30
    SGPrimMaterial* m_material;   // 0x40
    f32 m_depth;                  // 0x44: sort key (> 0: fixed depth 10)
    f32 m_z;                      // 0x48
};
PON_SIZE(SGPrimQuad, 0x4C);

// The vertex layout DrawPrimitiveUP is given (SG_GraphicsDevice.h's sgQuadVertex).
struct SGPrimQuadVertex {
    f32 x, y, z;
    u32 colour;
    f32 u, v;
};
PON_SIZE(SGPrimQuadVertex, 0x18);

// ---- data ----------------------------------------------------------------------------------------
PON_DATA(0x0034B300) u8 g_sgPrimVertices[0x7800];          // strips being built
PON_DATA(0x00352B08) SGPrimQuad* g_sgPrimQuadList[0x400];  // the queued quads, sorted when drawn
PON_DATA(0x00353B08) u8* g_sgPrimWrite;                    // next vertex in g_sgPrimVertices
PON_DATA(0x00353B0C) u8 g_sgPrimActive;                    // between Begin and End
PON_DATA(0x00353B10) u32 g_sgPrimFormat;                   // 1 position, 4 normal, 0x20 colour, 0x40 uv
PON_DATA(0x00353B14) s32 g_sgPrimVertexCount;
PON_DATA(0x00353B18) s32 g_sgPrimStripVertices;            // vertices of the current strip
PON_DATA(0x00353B1C) s32 g_sgPrimStrips;
PON_DATA(0x00353B20) u8 g_sgPrimColour[4];                 // b, g, r, a (doubled, saturated)
PON_DATA(0x00353B24) s32 g_sgPrimMovieWait;                // the game sounds were paused for a movie texture
PON_DATA(0x00353B28) f32 g_sgPrimRotation;                 // degrees, around g_sgPrimCenter
PON_DATA(0x00353B2C) s32 g_sgPrimQuadCount;
PON_DATA(0x00353B30) f32 g_sgPrimTexCoord[2];
PON_DATA(0x00353B38) f32 g_sgPrimNormal[3];
PON_DATA(0x00353B44) f32 g_sgPrimCenter[2];
PON_DATA(0x00353B50) SGPrimQuad g_sgPrimQuads[0x400];
extern u8* g_sgPrimVerticesEnd_002E1A9C;                   // 0x00352B00
PON_REF(0x002E1A9C, &g_sgPrimVerticesEnd_002E1A9C);
extern f32 g_sgPrimQuadDefaultZ_002E1AF0;                  // 10
PON_REF(0x002E1AF0, &g_sgPrimQuadDefaultZ_002E1AF0);

// ---- SX3Primitive ----------------------------------------------------------------------------------
// SX3Primitive's destructor, out of line (only the unwind tables use it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016F101) void __thiscall SX3Primitive_Destroy(SX3Primitive* primitive) {
    primitive->m_vptr = g_SX3Primitive_vftable;
}

// PON_TEST: conv=thiscall args=int,int,int ret=void
PON_FUNC(0x0016F108) void SX3Primitive::Empty12(s32, s32, s32) {}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0016F10B) void SX3Primitive::Empty4(s32) {}

// PON_TEST: conv=thiscall args=int,int,int,int ret=void
PON_FUNC(0x0016F10E) void SX3Primitive::Empty16(s32, s32, s32, s32) {}

// PON_TEST: conv=thiscall args=int,int ret=void
PON_FUNC(0x0016F111) void SX3Primitive::Empty8(s32, s32) {}

// SX3Primitive's scalar deleting destructor (slot 0).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x0016F114) void* __thiscall SX3Primitive_DeletingDestructor(SX3Primitive* primitive, u32 flags) {
    primitive->m_vptr = g_SX3Primitive_vftable;
    if (flags & 1)
        operator delete(primitive);
    return primitive;
}

// Rotates a point by g_sgPrimRotation degrees around g_sgPrimCenter (/GL: the point's
// x in EDI, y in ESI).
// PON_TEST: args=0x40000100,0x40100100 ret=void poke=0x40000100:{0|0x3F800000|0xC2C80000} poke=0x40100100:{0x40400000|0xBF000000}
// PON_TEST: poke=0x00353B28:{0|0x42B40000|0x43870000|0x41F00000} poke=0x00353B44:{0|0x3F000000} poke=0x00353B48:{0|0x40000000}
// PON_TEST: out=0x000BB51E:1:{0x3F800000|0x3F3504F3|0x3EFFFFFF} out=0x000BB51E:2:{0|0x3F3504F3|0x3F5DB3D7}
PON_FUNC(0x0016F131) void SGPrim_RotatePoint(f32* x, f32* y) {
    f32 s, c;
    Critter_SinCos(g_sgPrimRotation * 0.017453292f, &s, &c);
    f32 cx = g_sgPrimCenter[0];
    f32 cy = g_sgPrimCenter[1];
    f32 dx = *x - cx;
    f32 dy = *y - cy;
    *x = dx * c - dy * s + cx;
    *y = dx * s + dy * c + cy;
}

// The constructor.
// PON_TEST: conv=thiscall ret=ptr stub=0x00168734:this
PON_FUNC(0x0016F1B0) SG_SXPrim* __thiscall SG_SXPrim_Construct(SG_SXPrim* prim) {
    prim->m_vptr = g_SX3Primitive_vftable;
    SGPrim_ElementConstruct_00168734(&prim->m_elementVptr);
    prim->m_buffer = NULL;
    prim->m_useMatrix = 0;
    prim->m_vptr = g_SG_SXPrim_vftable;
    prim->m_elementVptr = g_SG_SXPrim_vftable48;
    prim->m_append = 1;
    prim->m_58 = 1;
    new (&prim->m_matrix) Mat4(g_mat4Identity_0030BF80);
    prim->m_alpha = 0xFF;
    prim->m_depth = 0.0f;
    prim->m_A8 = 0.0f;
    return prim;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0016F230) void SG_SXPrim::SetUseMatrix(s32 use) {
    m_useMatrix = use;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0016F23A) void SG_SXPrim::SetAlpha(s32 alpha) {
    m_alpha = alpha;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0016F247) s32 SG_SXPrim::GetAlpha() {
    return m_alpha;
}

// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x0016F24E) void SG_SXPrim::SetDepth(f32 depth) {
    m_depth = depth;
}

// Slot 3: files the primitive through its material (with its own matrix when set).
// PON_TEST: conv=thiscall args=ptr,int,int ret=void poke=0x4F000100:0x002AE634 poke=0x4F00015C:{0|1|2}
// PON_TEST: poke=0x4F00014C:0x40500000 poke=0x40500000:0x002AFA74 stub=0x0015F30D:{0|5|0xFFFF8001}
// PON_TEST: poke=0x4F0001A4:{0|0x3F800000}
PON_FUNC(0x0016F25F) void SG_SXPrim::Submit(SGPrimMaterial* material, s32 a2, s32 a3) {
    ((void (__thiscall*)(SG_SXPrim*, SGPrimMaterial*))((void**)m_vptr)[2])(this, material);
    s32 key = 0;
    if (m_useMatrix == 1)
        key = SGPrim_AddMatrix_0015F30D(SGPrim_GetDisplay_0015F1CC(), &m_matrix);
    g_sgPrimDepth_0033EA48 = m_depth;
    m_material->AddToRenderLists(key, &m_elementVptr, NULL);
}

// The sgRenderElement part's draw (slot 1 of 0x002AE61C; `this` is the +0x48 part):
// the frozen buffer as a strip.
// PON_TEST: conv=thiscall this=0x4F000148 ret=void poke=0x003282D8:0x40500000 poke=0x40500000:0x002AD89C
PON_FUNC(0x0016F2A9) void __thiscall SG_SXPrim_ElementDraw(void* element) {
    g_sgPrimDevice_003282D8->DrawPrimitive(2, *(void**)((u8*)element + 8), 0, 0);
}

// Slot 2: the material's renderer becomes the element's material.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0016F2C2) void SG_SXPrim::SetMaterial(SGPrimMaterial* material) {
    m_material = material->m_renderer;
}

// Slot 17.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0016F2CF) void SG_SXPrim::SetMatrix(const Mat4* m) {
    m_matrix = *m;
}

// Slot 6: starts a strip; a primitive without a buffer yet starts from scratch.
// PON_TEST: conv=thiscall ret=void poke=0x4F000150:{0|0x40100000}
PON_FUNC(0x0016F2D7) void SG_SXPrim::Begin() {
    g_sgPrimActive = 1;
    g_sgPrimWrite = g_sgPrimVertices;
    if (m_buffer == NULL) {
        g_sgPrimStripVertices = 0;
        g_sgPrimStrips = 0;
        g_sgPrimVertexCount = 0;
        g_sgPrimFormat = 0;
    }
}

// Slot 7: ends the strip.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016F304) void SG_SXPrim::End() {
    g_sgPrimStrips++;
    g_sgPrimStripVertices = 0;
    g_sgPrimActive = 0;
}

// Slot 8: appends a vertex (rotated when a rotation is set) with the current normal,
// colour and texture coordinate as the format has them; the first vertex of a later
// strip is meant to be duplicated around the previous strip's last one (degenerate
// triangles). Original bugs: both room checks are inverted (the copies are made only
// when fewer than two vertices are in the buffer and fewer than two fit after them;
// otherwise a message), and the write pointer is not advanced over the copies.
// PON_TEST: conv=thiscall args=float,float,float ret=void seeds=96 poke=0x00353B28:{0|0|0x3F800000|0xBF800000}
// PON_TEST: poke=0x00353B08:{0x0034B300|0x0034B340|0x00352AF0|0x0034B310} poke=0x00353B10:{0|0x25|0x65|0x45}
// PON_TEST: poke=0x00353B14:{0|3} poke=0x00353B18:{0|1|2} poke=0x00353B1C:{0|1|2} stub=0x00170A50:{0x10|0x24}
// PON_TEST: stub=0x0016F131:{0} poke=0x002E1A9C:{0x00352B00|0x0034B330|0x0034B360}
PON_FUNC(0x0016F319) void SG_SXPrim::Vertex(f32 x, f32 y, f32 z) {
    if (g_sgPrimRotation > 0.5f || -0.5f > g_sgPrimRotation)
        SGPrim_RotatePoint(&x, &y);
    u8* p = g_sgPrimWrite;
    u32 format = g_sgPrimFormat;
    *(f32*)p = x;
    p += 4;
    *(f32*)p = y;
    p += 4;
    *(f32*)p = z;
    p += 4;
    g_sgPrimWrite = p;
    if (format & 4) {
        *(f32*)p = g_sgPrimNormal[0];
        p += 4;
        *(f32*)p = g_sgPrimNormal[1];
        p += 4;
        *(f32*)p = g_sgPrimNormal[2];
        p += 4;
        g_sgPrimWrite = p;
    }
    if (format & 0x20) {
        *p++ = g_sgPrimColour[0];
        *p++ = g_sgPrimColour[1];
        *p++ = g_sgPrimColour[2];
        *p++ = g_sgPrimColour[3];
        g_sgPrimWrite = p;
    }
    if (format & 0x40) {
        *(f32*)p = g_sgPrimTexCoord[0];
        p += 4;
        *(f32*)p = g_sgPrimTexCoord[1];
        p += 4;
        g_sgPrimWrite = p;
    }
    if (g_sgPrimVertexCount == 0)
        g_sgPrimFormat = format | 1;
    g_sgPrimVertexCount++;
    g_sgPrimStripVertices++;
    if (g_sgPrimStrips > 0 && g_sgPrimStripVertices == 1) {
        s32 size = sgVertexFormat_Size_00170A50(g_sgPrimFormat);
        u8* end = g_sgPrimWrite;
        s32 twice = size * 2;
        if (twice < end - g_sgPrimVertices) {
            RimTrace("SG_SXPrim::Vertex() - No verts in buffer\n");
        } else if (twice < g_sgPrimVerticesEnd_002E1A9C - end) {
            RimTrace("SG_SXPrim::Vertex() - No room in buffer\n");
        } else {
            u8* last = end - size;
            memcpy(end, last, size);
            memcpy(end + size, last, size);
            memcpy(last, end - twice, size);
        }
    }
}

// Slot 10.
// PON_TEST: conv=thiscall args=float,float ret=void poke=0x00353B14:{0|1} poke=0x00353B10:{0|0x40|0x21}
PON_FUNC(0x0016F4AE) void SG_SXPrim::TexCoord(f32 u, f32 v) {
    g_sgPrimTexCoord[0] = u;
    g_sgPrimTexCoord[1] = v;
    if (g_sgPrimVertexCount == 0)
        g_sgPrimFormat |= 0x40;
}

// Slot 11.
// PON_TEST: conv=thiscall args=float,float,float ret=void poke=0x00353B14:{0|1} poke=0x00353B10:{0|0x40|0x21}
PON_FUNC(0x0016F4DD) void SG_SXPrim::Normal(f32 x, f32 y, f32 z) {
    g_sgPrimNormal[0] = x;
    g_sgPrimNormal[1] = y;
    g_sgPrimNormal[2] = z;
    if (g_sgPrimVertexCount == 0)
        g_sgPrimFormat |= 4;
}

// Slot 5: copies the built vertices into the primitive's buffer (made on the first
// freeze) and resets the builder.
// PON_TEST: conv=thiscall ret=void poke=0x4F000150:{0|0x40100000} stub=0x00170AC5:{0x40100000}
// PON_TEST: poke=0x40100000:0x002AEA2C poke=0x40100008:{0|3} poke=0x4010000C:{0x10|0x18} stub=0x0017117D:{0x40200000}
PON_FUNC(0x0016F51A) void SG_SXPrim::Freeze() {
    if (m_buffer == NULL)
        m_buffer = sgVertexBuffer_Create_00170AC5(g_sgPrimVertexCount, g_sgPrimFormat);
    void* data = m_buffer->Lock();
    memcpy(data, g_sgPrimVertices, m_buffer->m_stride * m_buffer->m_count);
    m_buffer->Unlock();
    g_sgPrimWrite = g_sgPrimVertices;
    g_sgPrimStrips = 0;
    g_sgPrimVertexCount = 0;
    g_sgPrimStripVertices = 0;
    g_sgPrimFormat = 0;
}

// Slot 18.
// PON_TEST: conv=thiscall args={0|1|2} ret=void
PON_FUNC(0x0016F588) void SG_SXPrim::UnFreeze(s32 append) {
    if (append == 0)
        RimTrace("SG_SXPrim::UnFreeze() - Append mode not supported on UnFreeze()\n");
    else
        m_append = append;
}

// ---- the screen quad queue -------------------------------------------------------------------------
// qsort comparator: deeper quads (lower -depth) first.
// PON_TEST: args=0x40000100,0x40100100 ret=int poke=0x40000100:0x40200000 poke=0x40100100:0x40300000
// PON_TEST: poke=0x40200044:{0|0x3F800000|0xBF800000|0x7FC00000} poke=0x40300044:{0|0x3F800000|0x40000000|0x7FC00000}
PON_FUNC(0x0016F5A3) int SGPrim_CompareQuads(const void* a, const void* b) {
    f32 da = 0.0f - (*(SGPrimQuad* const*)a)->m_depth;
    f32 db = 0.0f - (*(SGPrimQuad* const*)b)->m_depth;
    if (db > da)
        return -1;
    if (da > db)
        return 1;
    return 0;
}

// Queues a textured screen quad (rectangle, texture coordinates of two corners,
// colour, material, sort depth, rotation of the texture in degrees, z). The list
// entry is written before the queue is checked for room.
// PON_TEST: args=0x40000100,0x40100100,0x40200100,0x40300100,float,float,float,float,ptr,float,{0|0|0x42B40000|0xC3340000|0x43B40000|0x7FC00000},float
// PON_TEST: ret=void seeds=96 poke=0x00353B2C:{0|5|0x3FF} poke=0x40200100:0x3E800000 poke=0x40200104:0x3F000000
// PON_TEST: poke=0x40300100:0x3F400000 poke=0x40300104:0x3F800000 stub=0x0016F131:{0}
PON_FUNC(0x0016F5D1) void SGPrim_AddQuad(const f32* topLeft, const f32* bottomRight, const f32* uv0, const f32* uv1,
                                         f32 r, f32 g, f32 b, f32 a, SGPrimMaterial* material, f32 depth, f32 rotation,
                                         f32 z) {
    s32 n = g_sgPrimQuadCount;
    SGPrimQuad* quad = &g_sgPrimQuads[n];
    g_sgPrimQuadList[n] = quad;
    if (n >= 0x3FF)
        return;
    f32 left = topLeft[0];
    f32 top = topLeft[1];
    f32 right = bottomRight[0];
    f32 bottom = bottomRight[1];
    f32 u0 = uv0[0], v0 = uv0[1];
    f32 v1 = uv1[1];
    f32 u1 = uv1[0];
    quad->m_uvTL[0] = u0;
    quad->m_uvTL[1] = v0;
    quad->m_uvBR[0] = u1;
    quad->m_uvBR[1] = v1;
    quad->m_uvTR[0] = u1;
    quad->m_uvTR[1] = v0;
    quad->m_uvBL[0] = u0;
    quad->m_uvBL[1] = v1;
    if (rotation != 0.0f) {
        f32 angle = 0.0f - rotation;
        while (0.0f > angle)
            angle += 360.0f;
        g_sgPrimCenter[0] = (u1 + u0) * 0.5f;
        g_sgPrimCenter[1] = (v1 + v0) * 0.5f;
        g_sgPrimRotation = angle;
        f32 x = u0, y = v0;
        SGPrim_RotatePoint(&x, &y);
        quad->m_uvTL[0] = x;
        quad->m_uvTL[1] = y;
        x = quad->m_uvBR[0];
        y = quad->m_uvBR[1];
        SGPrim_RotatePoint(&x, &y);
        quad->m_uvBR[0] = x;
        quad->m_uvBR[1] = y;
        x = quad->m_uvTR[0];
        y = quad->m_uvTR[1];
        SGPrim_RotatePoint(&x, &y);
        quad->m_uvTR[0] = x;
        quad->m_uvTR[1] = y;
        x = quad->m_uvBL[0];
        y = quad->m_uvBL[1];
        SGPrim_RotatePoint(&x, &y);
        quad->m_uvBL[0] = x;
        quad->m_uvBL[1] = y;
    }
    quad->m_left = left;
    quad->m_top = top;
    g_sgPrimQuadCount++;
    quad->m_right = right;
    quad->m_bottom = bottom;
    quad->m_colour.r = r;
    quad->m_colour.g = g;
    quad->m_colour.b = b;
    quad->m_colour.a = a;
    quad->m_depth = depth;
    quad->m_material = material;
    quad->m_z = z;
}

// PON_TEST: ret=int poke=0x00353B2C:{0|7}
PON_FUNC(0x0016F7E7) s32 SGPrim_GetQuadCount() {
    return g_sgPrimQuadCount;
}

// PON_TEST: ret=void poke=0x00353B2C:{0|7}
PON_FUNC(0x0016F7ED) void SGPrim_ClearQuads() {
    g_sgPrimQuadCount = 0;
}

// The deleting destructor seen from the sgRenderElement part (adjustor thunk).
void* __thiscall SG_SXPrim_DeletingDestructor(SG_SXPrim* prim, u32 flags);   // 0x0016FACD (below)
// PON_TEST: conv=thiscall this=0x4F000148 args={0|1} ret=ptr stub=0x0016FACD:{0x4F000100}
PON_FUNC(0x0016F7F5) void* __thiscall SG_SXPrim_ElementDeletingDestructor(void* element, u32 flags) {
    return SG_SXPrim_DeletingDestructor((SG_SXPrim*)((u8*)element - 0x48), flags);
}

// The destructor: the buffer is deleted, then the sgRenderElement part.
// PON_TEST: conv=thiscall ret=void poke=0x4F000150:{0|0x40100000}
PON_FUNC(0x0016F7FD) void __thiscall SG_SXPrim_Destroy(SG_SXPrim* prim) {
    prim->m_vptr = g_SG_SXPrim_vftable;
    prim->m_elementVptr = g_SG_SXPrim_vftable48;
    prim->m_material = NULL;
    SGPrim_SafeDelete_00114D44(&prim->m_buffer);
    SGPrim_ElementDestroy_0016875A(&prim->m_elementVptr);
    prim->m_vptr = g_SX3Primitive_vftable;
}

// Slot 9: the colour, each component doubled and saturated, stored b, g, r, a.
// PON_TEST: conv=thiscall args={0|0x7F|0x80|0xFF|0x1FF},{0|0x40|0x80},{0|0x7F|0x80|0x1FF},{0|0x80|0xFF} ret=void
// PON_TEST: poke=0x00353B14:{0|1} poke=0x00353B10:{0|0x40}
PON_FUNC(0x0016F852) void SG_SXPrim::Colour(u8 r, u8 g, u8 b, u8 a) {
    s32 c = b * 2;
    g_sgPrimColour[0] = (u8)c;
    if (c >= 0xFF)
        g_sgPrimColour[0] = 0xFF;
    c = g * 2;
    g_sgPrimColour[1] = (u8)c;
    if (c >= 0xFF)
        g_sgPrimColour[1] = 0xFF;
    c = r * 2;
    g_sgPrimColour[2] = (u8)c;
    if (c >= 0xFF)
        g_sgPrimColour[2] = 0xFF;
    c = a * 2;
    g_sgPrimColour[3] = (u8)c;
    if (c >= 0xFF)
        g_sgPrimColour[3] = 0xFF;
    if (g_sgPrimVertexCount == 0)
        g_sgPrimFormat |= 0x20;
}

// Draws the queued quads, deepest first, as 4-vertex strips with their material,
// colour and z (a quad with a positive sort depth at z 10); then empties the queue.
// A movie texture that is not ready skips its quad; one that waits for its movie
// (flag 0x800) pauses the game's sounds once and stops the drawing (the queue is kept).
// "quads": two quads 0x40100000 / 0x40100100 (list at 0x00352B08), their material's
// texture 0x40300000 (flags / sgTexture), the device with sgGraphicsDevice_Xbox's vftable.
// PON_FIXTURE quads: poke=0x00352B08:0x40100000 poke=0x00352B0C:0x40100100 poke=0x00353B2C:{0|1|2}
// PON_FIXTURE quads: poke=0x40100040:0x40200000 poke=0x40100140:0x40200000 poke=0x40200050:0x40210000
// PON_FIXTURE quads: poke=0x40210000:0x002AFA74 poke=0x40100044:{0|0x3F800000|0xBF800000|0x7FC00000}
// PON_FIXTURE quads: poke=0x40100048:{0x3F000000|0x3F1A2B3C} poke=0x40100144:{0|0xBF800000} poke=0x40100148:0x3F45E3D1
// PON_FIXTURE quads: poke=0x003282D8:0x40500000 poke=0x40500000:0x002AD89C poke=0x00353B24:{0|1}
// PON_FIXTURE quads: stub=0x000A896F:{0|0x40300000|0x40300000} poke=0x40300020:{0|0x200|0xA00}
// PON_FIXTURE quads: poke=0x4030005C:{0|0x40310000|0x40310000} stub=0x00160EC3:{0x40600000} poke=0x40600000:0x002AE7D8
// PON_TEST: ret=void seeds=96 use=quads stub=0x001FADC0:{0} out=0x00160323:1:{0x3F800000|0x3E800000|0x3F7A1234}
// PON_TEST: deref=0x00161E8A:1:96
PON_FUNC(0x0016F8C2) void SGPrim_DrawQuads() {
    qsort(g_sgPrimQuadList, g_sgPrimQuadCount, 4, SGPrim_CompareQuads);
    SGPrimDevice* device = g_sgPrimDevice_003282D8;
    for (s32 i = 0; i < g_sgPrimQuadCount; i++) {
        SGPrimQuad* quad = g_sgPrimQuadList[i];
        SGPrimTexture* texture = quad->m_material->GetTexture(0);
        if (texture != NULL && (((u8*)&texture->m_flags)[1] & 2)) {
            if (texture->m_texture == NULL)
                continue;
            if (g_sgPrimMovieWait == 0 && (((u8*)&texture->m_flags)[1] & 8)) {
                MoviePlayer_SetGameSoundPaused_0003DBBA(1);
                g_sgPrimMovieWait = 1;
                return;
            }
        }
        quad->m_material->m_renderer->Apply(NULL, 0);
        device->SetCullMode(0);
        u32 colour = quad->m_colour.PackARGB();
        f32 scale, offset;
        g_sgPrimDevice_003282D8->GetDepthRangeTransform(1, &scale, &offset);
        f32 z;
        if (0.0f >= quad->m_depth)
            z = quad->m_z * scale * 0.8f;
        else
            z = g_sgPrimQuadDefaultZ_002E1AF0;
        SGPrimQuadVertex v[4];
        v[0].x = quad->m_left;
        v[0].y = quad->m_top;
        v[0].z = z;
        v[0].colour = colour;
        v[0].u = quad->m_uvTL[0];
        v[0].v = quad->m_uvTL[1];
        v[1].x = quad->m_right;
        v[1].y = quad->m_top;
        v[1].z = z;
        v[1].colour = colour;
        v[1].u = quad->m_uvTR[0];
        v[1].v = quad->m_uvTR[1];
        v[2].x = quad->m_left;
        v[2].y = quad->m_bottom;
        v[2].z = z;
        v[2].colour = colour;
        v[2].u = quad->m_uvBL[0];
        v[2].v = quad->m_uvBL[1];
        v[3].x = quad->m_right;
        v[3].y = quad->m_bottom;
        v[3].z = z;
        v[3].colour = colour;
        v[3].u = quad->m_uvBR[0];
        v[3].v = quad->m_uvBR[1];
        device->SetDepthRange(0);
        device->DrawPrimitiveUP(2, v, 4, 0);
        device->GetTexture(0)->Used();
    }
    g_sgPrimQuadCount = 0;
}

// Slot 0: the scalar deleting destructor.
// PON_TEST: conv=thiscall args={0|1} ret=ptr stub=0x0016F7FD:{0}
PON_FUNC(0x0016FACD) void* __thiscall SG_SXPrim_DeletingDestructor(SG_SXPrim* prim, u32 flags) {
    SG_SXPrim_Destroy(prim);
    if (flags & 1)
        operator delete(prim);
    return prim;
}
