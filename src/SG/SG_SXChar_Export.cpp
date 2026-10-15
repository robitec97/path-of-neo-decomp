// SG_SXChar_Export.cpp - Z:\M3\Code\SG\SG_SXChar_Export.cpp (0x0016E2DA-0x0016F100): the
// scene graph side of characters (".dcs" actor models): sgRenderObject (the drawable of an
// actor model: sgActorElements sharing skinned vertex buffers) built from the exported
// patches or read from a resource file, and the submission of an actor's model to the
// display.
//
// Class names from RTTI: sgActorElement (base sgMesh, vftable 0x002AE4E0) and
// sgRenderObject (vftable 0x002AE4FC: deleting destructor, Serialise, Draw,
// DrawSkinned, AddElement). Serialiser labels name some fields; everything else is
// descriptive (hypotheses).
//
// Bounds: the start is a hypothesis (0x0016E2DA deletes an actor data's model, the
// functions after it use this file's BSS 0x0034B1E8..); the .rdata runs from the
// sgActorElement / sgRenderObject vftables (0x002AE4E0) and "Patch Object Index: " to the
// file path (0x002AE5A8); BSS 0x0034B1E8-0x0034B2FC. SG_SXPrim's code follows at 0x0016F101.
#include <pon/pon.h>

#include <pon/crt.h>

#include "SF_FileSystem/SF_Serialiser.h"
#include "SG/SG_Display.h"
#include "SG/SG_MeshDatabase.h"
#include "unknown/VectorMath.h"

// ---- other files' code ---------------------------------------------------------------------------
PON_REF(0x001578F5, &suSharedObject_Release);
// The platform object table (SG_SX3ResourceManager.cpp).
class SGChResourceManager {
public:
    bool IsActorLoaded(const char* name);                       // 0x0016ABFA
    void Register(void* key, void* object, u32 size, s32 type);  // 0x0016AC9B
    void Unregister(void* key);                                  // 0x0016AD22
};
PON_REF(0x0016ABFA, &SGChResourceManager::IsActorLoaded);
PON_REF(0x0016AC9B, &SGChResourceManager::Register);
PON_REF(0x0016AD22, &SGChResourceManager::Unregister);
extern SGChResourceManager* g_sgChResourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_sgChResourceManager_0030FDE8);
// The resource block and the dummy data reserve (SG_GraphicsDevice_Xbox.cpp, SG_Texture_Xbox.cpp).
void* sgResourceBlock_Address(u32 offset);
PON_REF(0x00160896, &sgResourceBlock_Address);
u32 SG_ReserveBlock_001707ED(sfSerialiser* s, u32 size, s32* written);
PON_REF(0x001707ED, &SG_ReserveBlock_001707ED);
// Vertex buffers (SG_VertexBuffer.cpp): creation and the resource file serialiser.
sgMeshVertexBuffer* sgVertexBuffer_Create_00170AC5(s32 count, u32 format);
PON_REF(0x00170AC5, &sgVertexBuffer_Create_00170AC5);
sgMeshVertexBuffer* sgVertexBuffer_Serialise_00170B47(sfSerialiser* s, sgMeshVertexBuffer* buffer);
PON_REF(0x00170B47, &sgVertexBuffer_Serialise_00170B47);
// Index buffers: the folded `return 0` function stands in for their creation here too.
sgIndexBuffer* SGCh_IndexBufferCreate_000187A3(s32 count, s32 type);
PON_REF(0x000187A3, &SGCh_IndexBufferCreate_000187A3);
// The material library (SX3MaterialLibrary.cpp): the library of a model and a material
// (whose renderer is at +0x50).
struct SGChMaterial {
    u8 m_00[0x50];
    suSharedObject* m_renderer;   // 0x50: sgMaterial_SX3LayerMaterial
};
struct SGChLibrary {
    SGChMaterial* GetMaterial(s32 index, s32 unused);         // 0x000A8DD9
};
PON_REF(0x000A8DD9, &SGChLibrary::GetMaterial);
SGChLibrary* SX3MaterialLibrary_Find_000A9260(u32 id);
PON_REF(0x000A9260, &SX3MaterialLibrary_Find_000A9260);
// sgMaterial_SX3LayerMaterial::HasLayerFlag100Combined (SG_Material.cpp).
u8 __thiscall SGCh_HasLayerFlag100Combined_00178AC9(suSharedObject* material);
PON_REF(0x00178AC9, &SGCh_HasLayerFlag100Combined_00178AC9);
// sgMesh's tangent frame builder (SG_MeshDatabase.cpp): a new mesh.
sgMesh* sgMesh_BuildTangentFrames_001645D1(sgMesh* mesh, s32 a2, s32 a3);
PON_REF(0x001645D1, &sgMesh_BuildTangentFrames_001645D1);
// The display (index of AddMatrix kept whole) and its render lists (slot 7 adds).
s32 __thiscall sgDisplay_AddMatrix_0015F30D(sgDisplay* display, const Mat4* m);
PON_REF(0x0015F30D, &sgDisplay_AddMatrix_0015F30D);
class SGChRenderList {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void Add(s32 key, void* element, void* object);   // 7
};
// A material's slot 2 (sgMaterial::AddToRenderLists).
class SGChMaterialRenderer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void AddToRenderLists(s32 key, void* value, void* object);   // 2
};
extern u8* g_sgChDebugSettings_002EF594;
PON_REF(0x002EF594, &g_sgChDebugSettings_002EF594);

// ---- the actor data ------------------------------------------------------------------------------
// A patch model (the drawable of an actor lod): its renderer (+0x4C).
class SGChPatchRenderer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void DrawSkinned(void* actor, void* patch, s32 list, s32 key);   // 3
};
struct SGChPatch {
    u8 m_00[0x4C];
    SGChPatchRenderer* m_renderer;   // 0x4C
};
// An actor's model set (actor +0x144): the base model (+0x48) and two lod models;
// each starts with its name, the patch model at +0x40.
struct SGChModelRef {
    char m_name[0x40];
    SGChPatch* m_patch;           // 0x40
};
struct SGChModelSet {
    u8 m_00[0x48];
    SGChModelRef* m_base;         // 0x48
    SGChModelRef* m_lod1;         // 0x4C
    SGChModelRef* m_lod2;         // 0x50
};
struct SGChActor {
    u8 m_00[0x144];
    SGChModelSet* m_models;       // 0x144
    u8 m_148[0x178 - 0x148];
    u8* m_178;                    // 0x178: +0x6EC the skeleton (sgMaterial_AddSkinnedObject)
    u8 m_17C[0x4C8 - 0x17C];
    u32 m_flags4C8;               // 0x4C8: 0x20 = drawn twice (debug)
};
PON_OFFSET(SGChActor, m_models, 0x144);
PON_OFFSET(SGChActor, m_flags4C8, 0x4C8);

// ---- data ----------------------------------------------------------------------------------------
PON_DATA(0x0034B1E8) u16 g_sgActorMatrixKey;     // the key the actor models are drawn with
PON_DATA(0x0034B1EC) u8 g_sgActorDebugPass;      // set while the debug copy is drawn
PON_DATA(0x0034B1F0) s32 g_sgActorForcedLod;     // used instead of the lod while 0x0034B1F4 is set
PON_DATA(0x0034B1F4) u8 g_sgActorForceLod;
PON_DATA(0x0034B1F8) sgMeshVertexBuffer* g_sgRenderObjectBuffers[0x40];   // sgRenderObject::Serialise
PON_DATA(0x0034B2F8) s32 g_sgRenderObjectBufferCount;

// Placement new (constructs in given storage).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// ---- classes ---------------------------------------------------------------------------------------
// An element of an actor model: an sgMesh with the patch it belongs to and the bones
// per vertex (0x2C bytes; allocated as 0x30).
class sgActorElement : public sgMesh {
public:
    sgActorElement(sgMeshVertexBuffer* vertices, sgIndexBuffer* indices, suSharedObject* material, s32 patch,
                   s32 maxBones);   // 0x0016E4A6
    virtual ~sgActorElement();      // 0x0016E504 (deleting 0x0016E4E8)

    u32 m_1C;                       // 0x1C
    s32 m_patch;                    // 0x20 "Patch Object Index"
    s32 m_maxBones;                 // 0x24 "Max Bone Count"
    f32 m_28;                       // 0x28: 1; 0 for every element after the export
};
PON_SIZE(sgActorElement, 0x2C);

// std::vector<sgRenderElement*> / <sgMeshVertexBuffer*> (VC7.1 layout; the pointer
// vector members are shared instances of other files).
struct sgChPtrVector {
    DkAllocator m_alval;
    void** m_first;               // 0x04
    void** m_last;                // 0x08
    void** m_end;                 // 0x0C
    sgChPtrVector() : m_first(0), m_last(0), m_end(0) {}
    ~sgChPtrVector() { _Tidy(); }
    static u32 max_size() { return 0x3FFFFFFF; }
    u32 size() const;             // 0x0015E4FC
    u32 capacity() const;         // 0x00171A00
    void _Tidy();                 // 0x0011608C
    void _Xlen() const;           // 0x0016D758 (SG_SXBackgroundObject.cpp's instance)
    void reserve(u32 count);      // 0x0016E9EF
    void push_back(void* const& value);   // 0x0016D9C5 (SG_SXBackgroundObject.cpp's instance)
};
PON_SIZE(sgChPtrVector, 0x10);
PON_REF(0x0015E4FC, &sgChPtrVector::size);
PON_REF(0x00171A00, &sgChPtrVector::capacity);
PON_REF(0x0011608C, &sgChPtrVector::_Tidy);
PON_REF(0x0016D758, &sgChPtrVector::_Xlen);
PON_REF(0x0016D9C5, &sgChPtrVector::push_back);
void** sgChPtr_Uninitialized_copy_00162774(void** first, void** last, void** dest, DkAllocator& al);
PON_REF(0x00162774, &sgChPtr_Uninitialized_copy_00162774);

class sgRenderObject {
public:
    sgRenderObject();                                                     // 0x0016ECC7
    virtual ~sgRenderObject();                                            // 0: 0x0016E993 (deleting 0x0016E9D3)
    virtual void Serialise(sfSerialiser* s);                              // 1: 0x0016EA8E
    virtual void Draw(void* unused);                                      // 2: 0x0016E8BA
    virtual void DrawSkinned(SGChActor* actor, u32 a2, s32 list, s32 key);   // 3: 0x0016E8F4
    virtual void AddElement(sgRenderElement* element);                    // 4: 0x0016ECFB
    void UnregisterVertexData();                                          // 0x0016E509
    void SerialiseVertexData(sfSerialiser* s);                            // 0x0016E516

    sgChPtrVector m_elements;     // 0x04: sgActorElements
    sgChPtrVector m_buffers;      // 0x14: vertex buffers
};
PON_OFFSET(sgRenderObject, m_buffers, 0x14);

// ---- actor models ----------------------------------------------------------------------------------
// Deletes the actor data's model (+0x4C).
// PON_TEST: args=0x40000100 ret=void poke=0x4000014C:{0|0x40100000} poke=0x40100000:0x002AE4FC
PON_FUNC(0x0016E2DA) void SG_DeleteActorModel(u8* data) {
    sgRenderObject* model = *(sgRenderObject**)(data + 0x4C);
    if (model != NULL)
        delete model;
    *(sgRenderObject**)(data + 0x4C) = NULL;
}

// The patch model of an actor for a lod (2 and 1 when they exist, else the base
// one); a forced lod replaces the argument while the actor has a lod 1.
// PON_TEST: args=0x40000100,{0|1|2|3} ret=ptr seeds=64 poke=0x0034B1F4:{0|1} poke=0x0034B1F0:{0|1|2}
// PON_TEST: poke=0x40000244:0x40100000 poke=0x40100048:0x40200000 poke=0x4010004C:{0|0x40210000}
// PON_TEST: poke=0x40100050:{0|0x40220000} poke=0x40200040:0x40300000 poke=0x40210040:{0|0x40310000}
// PON_TEST: poke=0x40220040:{0|0x40320000}
PON_FUNC(0x0016E2F2) SGChPatch* SG_GetActorPatch(SGChActor* actor, s32 lod) {
    if (!g_sgActorForceLod || actor->m_models->m_lod1 == NULL)
        ;
    else
        lod = g_sgActorForcedLod;
    if (lod > 1 && actor->m_models != NULL && actor->m_models->m_lod2 != NULL && actor->m_models->m_lod2->m_patch != NULL)
        return actor->m_models->m_lod2->m_patch;
    if (lod > 0 && actor->m_models != NULL && actor->m_models->m_lod1 != NULL && actor->m_models->m_lod1->m_patch != NULL)
        return actor->m_models->m_lod1->m_patch;
    return actor->m_models->m_base->m_patch;
}

// Whether the actor's base model is loaded.
// PON_TEST: args=0x40000100 ret=bool poke=0x40000244:0x40100000 poke=0x40100048:0x40200000 poke=0x0030FDE8:0x40500000
PON_FUNC(0x0016E35B) bool SG_IsActorModelLoaded(SGChActor* actor) {
    return g_sgChResourceManager_0030FDE8->IsActorLoaded(actor->m_models->m_base->m_name);
}

// Draws an actor's patch model (/GL: the actor in EDI); in a debug mode, flagged
// actors are drawn again with lod 2 through their own matrix. Original bug: when
// lod 2 has no patch model but the actor is loaded, the NULL patch is used (the test
// keeps the actor unloaded there: a call through a garbage vftable breaks the
// reconstruction's stack, not the original's ebp frame).
// PON_TEST: args=0x40000100,0x40400000 ret=void seeds=64 poke=0x400005C8:{0|0x20} poke=0x002EF594:0x40300000
// PON_TEST: poke=0x40300150:{0|1} stub=0x0016E2F2:{0|0x40500000} stub=0x0016E35B:{0} poke=0x40500000:0
// PON_TEST: poke=0x4050004C:0x40600000 poke=0x40600000:0x002AE4FC poke=0x4040004C:0x40610000 poke=0x40610000:0x002AE4FC
// PON_TEST: poke=0x0034B1E8:{0|0x1234|0x8001} stub=0x0015F1CC:{0x40700000} stub=0x0015F30D:{0|0x12345|0xFFFF8001}
PON_FUNC(0x0016E374) void SG_DrawActorPatch(SGChActor* actor, SGChPatch* patch) {
    if ((actor->m_flags4C8 & 0x20) && *(s32*)(g_sgChDebugSettings_002EF594 + 0x150) != 0) {
        sgDisplay* display = sgDisplay::GetCurrent();
        Mat4 m;
        m.SetProduct((const Mat4*)actor, &display->m_viewProj);
        m.Transpose();
        s32 key = (s16)sgDisplay_AddMatrix_0015F30D(display, &m);
        g_sgActorDebugPass = 1;
        SGChPatch* lod2 = SG_GetActorPatch(actor, 2);
        if (lod2 != NULL || SG_IsActorModelLoaded(actor))
            lod2->m_renderer->DrawSkinned(actor, lod2, 0, key);
        g_sgActorDebugPass = 0;
    }
    patch->m_renderer->DrawSkinned(actor, patch, 0, g_sgActorMatrixKey);
}

// Submits an actor at a lod once its model is loaded.
// PON_TEST: args=ptr,{0|1|2} ret=void stub=0x0016E2F2:{0|0x40500000} stub=0x0016E35B:{0|1}
PON_FUNC(0x0016E413) void SG_SubmitActor(SGChActor* actor, s32 lod) {
    SGChPatch* patch = SG_GetActorPatch(actor, lod);
    if (patch != NULL && SG_IsActorModelLoaded(actor))
        SG_DrawActorPatch(actor, patch);
}

// Submits an actor's base model once it is loaded.
// PON_TEST: args=0x40000100 ret=void poke=0x40000244:0x40100000 poke=0x40100048:0x40200000
// PON_TEST: poke=0x40200040:{0|0x40300000} stub=0x0016E35B:{0|1}
PON_FUNC(0x0016E440) void SG_SubmitActorBase(SGChActor* actor) {
    SGChPatch* patch = actor->m_models->m_base->m_patch;
    if (patch != NULL && SG_IsActorModelLoaded(actor))
        SG_DrawActorPatch(actor, patch);
}

// A bone index of the export (stored as matrix register 50 + 3 * bone) back to a bone
// as float, returned on the x87 stack.
// PON_TEST: args={0|50|53|1000|-3|-52|0x7FFFFFF0|0x12345678} ret=double
PON_FUNC(0x0016E46B) x87 sgBoneMatrixIndex(s32 value) {
    return (x87)((value + 0x32) / 3);
}

// The 8-byte units after a vertex record for its weight count (/GL: the count in EAX).
// PON_TEST: args={0|1|2|3|4|5|-1} ret=int
PON_FUNC(0x0016E482) s32 SG_WeightUnits(s32 count) {
    switch (count) {
    case 1:
        return 2;
    case 2:
        return 4;
    case 3:
        return 6;
    case 4:
        return 8;
    }
    return 0;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,int,int ret=ptr
PON_FUNC(0x0016E4A6) sgActorElement::sgActorElement(sgMeshVertexBuffer* vertices, sgIndexBuffer* indices,
                                                  suSharedObject* material, s32 patch, s32 maxBones)
    : sgMesh(vertices, indices, material, NULL, NULL) {
    m_1C = 0;
    m_patch = patch;
    m_maxBones = maxBones;
    m_28 = 1.0f;
}

// The out-of-line destructor: sgMesh's.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016E504) sgActorElement::~sgActorElement() {}

// PON_TEST: conv=thiscall ret=void poke=0x0030FDE8:0x40500000
PON_FUNC(0x0016E509) void sgRenderObject::UnregisterVertexData() {
    g_sgChResourceManager_0030FDE8->Unregister(this);
}

// Records the model's vertex data ("Vertex Start End" .. "Vertex Data End") as this
// object's physical platform object, and skips it.
// PON_TEST: conv=thiscall args=0x40100000 ret=void poke=0x40100008:0x40200000 poke=0x40200000:0x002A0B4C
// PON_TEST: stub=0x00117B81:{0x100|0x2400} stub=0x00160896:{0x80001000} poke=0x0030FDE8:0x40500000
PON_FUNC(0x0016E516) void sgRenderObject::SerialiseVertexData(sfSerialiser* s) {
    s32 start = s->m_file->Tell();
    s->Serialise(&start, "Vertex Start End");
    s32 end = s->m_file->Tell();
    s->Serialise(&end, "Vertex Data End");
    s->m_file->Seek(end, 2);
    s32 size = end - start;
    g_sgChResourceManager_0030FDE8->Register(this, sgResourceBlock_Address(start), size, 1);
}

// SG_WeightUnits as SG_BuildActorVertices calls it: /GL passes the count in EAX and
// relies on ECX / EDX surviving the call, so the test runs the callee for real. The
// first parameter (regparm: EAX) is what the original body reads; the second, a
// stacked copy, is the argument the harness compares with the original's EAX.
__attribute__((regparm(1))) s32 SG_WeightUnits_Gl(s32 countInEax, s32 count);
PON_REF(0x0016E482, &SG_WeightUnits_Gl);

// Builds the skinned vertex buffer of a patch from its exported vertex records
// ({uv, ?, position, bone, normal, weight count, {bone, weight} per weight}, 0x30
// bytes plus 8 per weight unit): positions with w = the first bone's matrix register,
// normals, texture coordinates and, when any vertex has weights, two float4 weight
// streams of {register, weight} pairs. Registers are (bone / 4) * 3 - 50.
// "verts": two records at 0x40100000 (2 weights) and 0x40100040 (no weight; 3 records
// with the third at 0x40100070).
// PON_FIXTURE verts: poke=0x40100010:0x3F800000 poke=0x40100014:0x40000000 poke=0x40100018:0xC0400000
// PON_FIXTURE verts: poke=0x4010001C:{0x48|0x4D|-8} poke=0x40100020:0x3F000000 poke=0x40100024:0xBF000000
// PON_FIXTURE verts: poke=0x40100028:0x3E800000 poke=0x4010002C:{2|4|1} poke=0x40100030:0x60 poke=0x40100034:0x3F400000
// PON_FIXTURE verts: poke=0x40100038:0x64 poke=0x4010003C:0x3E800000 poke=0x40100040:0x68 poke=0x40100044:0x3E000000
// PON_FIXTURE verts: poke=0x40100048:0x6C poke=0x4010004C:0x3D800000
// PON_FIXTURE verts: poke=0x40100050:0x11111111 poke=0x40100054:0x22222222 poke=0x40100060:0x41200000
// PON_FIXTURE verts: poke=0x4010007C:{0|1|3} poke=0x40100090:0x7C poke=0x40100094:0x3F800000
// PON_FIXTURE verts: poke=0x40100070:0x33333333 poke=0x4010008C:0x10 poke=0x401000A0:0x80 poke=0x401000B0:0
// PON_FIXTURE verts: poke=0x401000BC:0 poke=0x401000F0:0 poke=0x401000FC:0
// PON_TEST: args=ptr,0x40100000,{0|1|2|3} ret=ptr seeds=96 use=verts execute=0x0016E482
// PON_TEST: stub=0x00170AC5:{0x40300000} poke=0x40300000:0x002AEA2C
// PON_TEST: out=0x00170CA5:0@0:{16} out=0x00170CA5:0@4:{0x40400000} out=0x00170E61:0@0:{8} out=0x00170E61:0@4:{0x40410000}
// PON_TEST: out=0x00170ECE:0@0:{16} out=0x00170ECE:0@4:{0x40420000|0x40430000} out=0x00170CEF:0@0:{12}
// PON_TEST: out=0x00170CEF:0@4:{0x40440000}
PON_FUNC(0x0016E589) sgMeshVertexBuffer* SG_BuildActorVertices(s32* maxWeights, u8* records, s32 count) {
    *maxWeights = 0;
    u8* record = records;
    for (s32 n = count; n > 0; n--) {
        s32 units = SG_WeightUnits_Gl(*(s32*)(record + 0x2C), *(s32*)(record + 0x2C));
        if (*maxWeights <= units)
            *maxWeights = units;
        record += units * 8 + 0x30;
    }
    s32 most = *maxWeights;
    u32 format = 0;
    if (most > 0)
        format = 0x400;
    if (most > 2)
        format |= 0x800;
    sgMeshVertexBuffer* buffer = sgVertexBuffer_Create_00170AC5(count, format | 0x46);
    sgVertexLock positions;
    sgVertexLock texCoords;
    sgVertexLock weights0;
    sgVertexLock weights1;
    buffer->LockPositionsW_00170CA5(&positions);
    buffer->LockTexCoords_00170E61(&texCoords, 0);
    buffer->LockWeights_00170ECE(&weights0, 0);
    buffer->LockWeights_00170ECE(&weights1, 1);
    sgVertexLock normals;
    buffer->LockNormals_00170CEF(&normals);
    record = records;
    for (s32 i = 0; i < count; i++) {
        f32* p = (f32*)(positions.data + i * positions.stride);
        p[0] = (f32)(x87) * (f32*)(record + 0x10);
        p[1] = (f32)(x87) * (f32*)(record + 0x14);
        p[2] = (f32)(x87) * (f32*)(record + 0x18);
        p[3] = (f32)(*(s32*)(record + 0x1C) / 4) * 3.0f - 50.0f;
        f32* nrm = (f32*)(normals.data + i * normals.stride);
        nrm[0] = *(f32*)(record + 0x20);
        nrm[1] = *(f32*)(record + 0x24);
        nrm[2] = *(f32*)(record + 0x28);
        u32* uv = (u32*)(texCoords.data + i * texCoords.stride);
        uv[0] = *(u32*)(record + 0);
        uv[1] = *(u32*)(record + 4);
        s32 units = SG_WeightUnits_Gl(*(s32*)(record + 0x2C), *(s32*)(record + 0x2C));
        if (*maxWeights != 0) {
            f32* w0 = (f32*)(weights0.data + i * weights0.stride);
            if (units == 0) {
                w0[0] = (f32)(*(s32*)(record + 0x1C) / 4) * 3.0f - 50.0f;
                w0[1] = 1.0f;
                w0[2] = 0.0f;
                w0[3] = 0.0f;
            }
            if (units > 0) {
                w0[0] = 0.0f;
                w0[1] = 0.0f;
                w0[2] = 0.0f;
                w0[3] = 0.0f;
                w0[0] = (f32)(*(s32*)(record + 0x30) / 4) * 3.0f - 50.0f;
                w0[1] = (f32)(x87) * (f32*)(record + 0x34);
                if (units > 1) {
                    w0[2] = (f32)(*(s32*)(record + 0x38) / 4) * 3.0f - 50.0f;
                    w0[3] = (f32)(x87) * (f32*)(record + 0x3C);
                    if (units > 2) {
                        f32* w1 = (f32*)(weights1.data + i * weights1.stride);
                        w1[0] = 0.0f;
                        w1[1] = 0.0f;
                        w1[2] = 0.0f;
                        w1[3] = 0.0f;
                        w1[0] = (f32)(*(s32*)(record + 0x40) / 4) * 3.0f - 50.0f;
                        w1[1] = (f32)(x87) * (f32*)(record + 0x44);
                        if (units > 3) {
                            w1[2] = (f32)(*(s32*)(record + 0x48) / 4) * 3.0f - 50.0f;
                            w1[3] = (f32)(x87) * (f32*)(record + 0x4C);
                        }
                    }
                }
            }
        }
        record += units * 8 + 0x30;
    }
    buffer->Unlock();
    return buffer;
}

// ---- sgRenderObject ------------------------------------------------------------------------------
// Slot 2: files every element with key 0.
// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000108:0x40100000 poke=0x4F00010C:{0x40100000|0x40100008}
// PON_TEST: stub=0x0015F1CC:{0x40500000} execute=0x0015E4FC
PON_FUNC(0x0016E8BA) void sgRenderObject::Draw(void* unused) {
    sgDisplay* display = sgDisplay::GetCurrent();
    s32 count = m_elements.size();
    for (s32 i = 0; i < count; i++)
        display->DrawObject(0, (sgDisplayObject*)m_elements.m_first[i]);
}

// Slot 3: files every element for a skinned actor (the skeleton and actor registered
// with the materials): through the element's material (list 0) or into a render list.
// PON_TEST: conv=thiscall args=0x40000100,int,{0|0|0xC},{0|0x1234|0x18001} ret=void seeds=48
// PON_TEST: poke=0x40000278:{0|0x40100000} poke=0x401006EC:0x40110000 stub=0x001797B4:{0x40200000}
// PON_TEST: poke=0x4F000108:0x40300000 poke=0x4F00010C:{0x40300000|0x40300008} poke=0x40300000:0x40310000
// PON_TEST: poke=0x40300004:0x40320000 poke=0x40310000:0x002ADA00 poke=0x40320000:0x002ADA00
// PON_TEST: stub=0x00162EFA:{0x40400000} poke=0x40400000:0x002AFA74 stub=0x0015F1CC:{0x40500000}
// PON_TEST: stub=0x0015F39B:{0x40600000} poke=0x40600000:0x002ADDE8 execute=0x0015E4FC deref=0x001797B4:0:12
PON_FUNC(0x0016E8F4) void sgRenderObject::DrawSkinned(SGChActor* actor, u32 a2, s32 list, s32 key) {
    sgSkinnedObject object;
    object.m_00 = actor->m_178 != NULL ? *(u32*)(actor->m_178 + 0x6EC) : 0;
    object.m_08 = a2;
    object.actor = (sgMaterialActor*)actor;
    void* skinned = (void*)sgMaterial_AddSkinnedObject(&object);
    s32 count = m_elements.size();
    for (s32 i = 0; i < count; i++) {
        sgRenderElement* element = (sgRenderElement*)m_elements.m_first[i];
        SGChMaterialRenderer* material = (SGChMaterialRenderer*)element->GetMaterial();
        if (list == 0)
            material->AddToRenderLists((s16)key, element, skinned);
        else
            ((SGChRenderList*)sgDisplay::GetCurrent()->GetRenderList(list))->Add(key, element, skinned);
    }
}

// PON_TEST: conv=thiscall ret=void stub=0x0016E509:{0}
PON_FUNC(0x0016E993) sgRenderObject::~sgRenderObject() {
    UnregisterVertexData();
}

// vector<T*>::reserve(count) (the catch block, 0x0016EA7B, frees the new array and
// rethrows; the reconstruction has no exceptions).
// PON_TEST: conv=thiscall args={0|1|3|8|0x40000000} ret=void execute=0x00171A00,0x0015E4FC stub=0x00046D72:{0x40300000}
// PON_TEST: poke=0x4F000104:{0|0x40100000} poke=0x4F000108:{0x40100000|0x40100008} poke=0x4F00010C:{0x40100008|0x40100010}
// PON_TEST: stub=0x0016D758:{0}
PON_FUNC(0x0016E9EF) void sgChPtrVector::reserve(u32 count) {
    if (max_size() < count)
        _Xlen();
    if (capacity() < count) {
        void** ptr = (void**)::operator new(count * sizeof(void*));
        sgChPtr_Uninitialized_copy_00162774(m_first, m_last, ptr, m_alval);
        u32 used = size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = ptr + count;
        m_last = ptr + used;
        m_first = ptr;
    }
}

// Slot 1: reads (or writes) the model ("sgRenderObject", version 1): its vertex
// buffers (through 0x0034B1F8), the vertex data record, and per element the vertex
// buffer index, "MaterialID", "Max Bone Count", "Patch Object Index" and the index
// buffer; reading makes each element an sgActorElement in the resource block.
// "ro": this object with three buffers / elements (sgActorElement-like) when writing.
// PON_FIXTURE ro: poke=0x4F000100:0x002AE4FC poke=0x4F000108:0x40100000 poke=0x4F00010C:{0x40100000|0x40100008|0x4010000C}
// PON_FIXTURE ro: poke=0x4F000118:0x40110000 poke=0x4F00011C:{0x40110000|0x40110004|0x40110008}
// PON_FIXTURE ro: poke=0x40100000:0x40200000 poke=0x40100004:0x40210000 poke=0x40100008:0x40220000
// PON_FIXTURE ro: poke=0x40110000:0x40300000 poke=0x40110004:0x40310000
// PON_FIXTURE ro: poke=0x40200018:7 poke=0x40200020:1 poke=0x40200024:2 poke=0x40210018:8 poke=0x40220018:9
// PON_TEST: conv=thiscall args=0x40500100 ret=void seeds=64 use=ro execute=0x0015E4FC stub=0x0011818F:{0|1}
// PON_TEST: out=0x001184D9:0:{0|1|2} stub=0x00170B47:{0x40600000|0x40610000} stub=0x00162F13:{0x40400000}
// PON_TEST: stub=0x00162D0C:{0|0x40410000} stub=0x001707ED:{0x200} stub=0x00160896:{0|0x40700000|0x40700000}
// PON_TEST: stub=0x0016E4A6:this stub=0x0016E516:{0} stub=0x0016E9EF:{0} stub=0x0016ECFB:{0}
PON_FUNC(0x0016EA8E) void sgRenderObject::Serialise(sfSerialiser* s) {
    s->BeginBlock("sgRenderObject");
    s32 version = 1;
    s->Serialise(&version, "Version: ");
    u8 reading = s->IsReading();
    if (reading)
        g_sgRenderObjectBufferCount = 0;
    else
        g_sgRenderObjectBufferCount = m_buffers.size();
    s->Serialise(&g_sgRenderObjectBufferCount, "Vertex Buffer Count: ");
    s32 bufferCount = g_sgRenderObjectBufferCount;
    for (s32 i = 0; i < bufferCount; i++)
        g_sgRenderObjectBuffers[i] = reading ? NULL : (sgMeshVertexBuffer*)m_buffers.m_first[i];
    SerialiseVertexData(s);
    for (s32 i = 0; i < g_sgRenderObjectBufferCount; i++)
        g_sgRenderObjectBuffers[i] = sgVertexBuffer_Serialise_00170B47(s, g_sgRenderObjectBuffers[i]);
    s32 elementCount = m_elements.size();
    s->Serialise(&elementCount, "ElementCount: ");
    if (reading)
        m_elements.reserve(elementCount);
    for (s32 e = 0; e < elementCount; e++) {
        sgActorElement* element = reading ? NULL : (sgActorElement*)m_elements.m_first[e];
        s32 bufferIndex = 0;
        s->Serialise(&bufferIndex, "Vertex Buffer Index: ");
        s32 materialID = reading ? 0 : element->m_18;
        s->Serialise(&materialID, "MaterialID: ");
        s32 maxBones = reading ? 0 : element->m_maxBones;
        s->Serialise(&maxBones, "Max Bone Count: ");
        s32 patch = reading ? 0 : element->m_patch;
        s->Serialise(&patch, "Patch Object Index: ");
        sgIndexBuffer* indices = sgIndexBuffer::Serialise(s, reading ? NULL : element->GetIndexBuffer());
        s32 written = 0;
        u32 offset = SG_ReserveBlock_001707ED(s, 0x60, &written);
        if (reading) {
            sgMeshVertexBuffer* buffer = g_sgRenderObjectBuffers[bufferIndex];
            void* memory = sgResourceBlock_Address(offset);
            sgActorElement* created =
                memory != NULL ? new (memory) sgActorElement(buffer, indices, NULL, patch, maxBones) : NULL;
            __asm__("" : "+r"(created));   // keeps MSVC's NULL test (clang would drop it for the store below)
            created->m_18 = materialID;
            AddElement(created);
        }
    }
    s->EndBlock(NULL);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0016ECC7) sgRenderObject::sgRenderObject() {}

// Slot 4.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x0016D9C5:{0}
PON_FUNC(0x0016ECFB) void sgRenderObject::AddElement(sgRenderElement* element) {
    m_elements.push_back((void*)element);
}

// Makes the sgRenderObject of an exported actor model: per patch (+0x50, count +0x48)
// one skinned vertex buffer and per material group of its strip stream one element
// (an sgActorElement; for materials with layer flag 0x100, through the tangent frame
// builder). Strips of a group are joined with degenerate triangles; the index buffer
// comes from the folded `return 0` function (as in SG_SXBackgroundObject.cpp).
// Original bug: the final loop is meant to keep m_28 for the "eye", "teeth", "tongue"
// and "mouth" materials, but tests that a name equals all four, so every element's
// m_28 is cleared; it also indexes the elements by patch.
// "chr": a model with one or two patches, each with one group of two strips.
// PON_FIXTURE chr: poke=0x40000148:{0|1|2} poke=0x40000150:0x40100000 poke=0x40000154:0x40110000
// PON_FIXTURE chr: poke=0x40100028:{0|1} poke=0x40100038:0x40200000 poke=0x40110028:1 poke=0x40110038:0x40210000
// PON_FIXTURE chr: poke=0x40200000:0x00020003 poke=0x40200004:0x00050002 poke=0x40200008:0x00030006
// PON_FIXTURE chr: poke=0x4020000C:0x00080007 poke=0x40210000:{0x00010001|0x00000001} poke=0x40210004:0x00090001
// PON_FIXTURE chr: poke=0x40100000:0x00657965 poke=0x40110000:0x74656574 poke=0x40110004:0x00006874
// PON_TEST: args=0x40000100,int,{0|0x40900000} ret=void seeds=96 use=chr stub=0x000A9260:{0x40900000}
// PON_TEST: stub=0x00046D5B:{0|0x40300000|0x40300000|0x40300000} stub=0x0016ECC7:this poke=0x40300000:0x002AE4FC
// PON_TEST: poke=0x40300008:0x40310000 poke=0x40310000:0x40320000 poke=0x40310004:0x40330000
// PON_TEST: poke=0x40320000:0x002AE4E0 poke=0x40330000:0x002AE4E0 stub=0x00162EFA:{0x40340000}
// PON_TEST: poke=0x40340008:0x40350000 poke=0x40350004:{0x00657965|0x00006F6E}
// PON_TEST: stub=0x0016E589:{0x40400000} out=0x0016E589:0:{0|2|4} stub=0x000A8DD9:{0x40500000} poke=0x40500050:0x40510000
// PON_TEST: stub=0x000187A3:{0x40600000} poke=0x40600000:0x002AD9EC stub=0x00162E74:{0x40610000}
// PON_TEST: stub=0x00178AC9:{0|1} stub=0x0016E4A6:this stub=0x00162EAC:this stub=0x001645D1:{0x40700000}
// PON_TEST: poke=0x40700000:0x002ADA00 stub=0x00162EFA:{0x40340000} stub=0x00162F13:{0x40710000} stub=0x00117B81:{0x40720000}
// A NULL object is called through address 0, which holds sgRenderObject's vftable in
// the test; a NULL tangent mesh would be called through a garbage vftable, so the
// builder's stub never returns NULL. The compares after the first equal one are dead:
// a name cannot equal both "eye" and "teeth" (strcmp runs for real: transparent).
// PON_TEST: poke=0x00000000:0x002AE4FC poke=0x00000008:0x40310000 dead=0x0016EFFF-0x0016F065
PON_FUNC(0x0016ED0B) void SG_ProcessCharacter(u8* model, s32 unused, SGChLibrary* library) {
    void* memory = operator new(0x68, "Z:\\M3\\Code\\SG\\SG_SXChar_Export.cpp", 0x257);
    sgRenderObject* object = memory != NULL ? new (memory) sgRenderObject : NULL;
    s32 patchCount = *(s32*)(model + 0x48);
    for (s32 p = 0; p < patchCount; p++) {
        u8* patch = ((u8**)(model + 0x50))[p];
        if (library == NULL)
            library = SX3MaterialLibrary_Find_000A9260((u32)model);
        s32 maxWeights = 0;
        sgMeshVertexBuffer* buffer =
            SG_BuildActorVertices(&maxWeights, *(u8**)(patch + 0x34), *(s32*)(patch + 0x24));
        buffer->m_04++;
        s32 groups = *(s32*)(patch + 0x28);
        *(u8**)(patch + 0x34) = NULL;
        *(s32*)(patch + 0x24) = 0;
        u16* stream = *(u16**)(patch + 0x38);
        for (s32 g = groups; g > 0; g--) {
            u16 materialIndex = stream[0];
            stream += 2;
            suSharedObject* renderer = library->GetMaterial(materialIndex, 0)->m_renderer;
            s32 stripCount = stream[-1];
            s32 total = 0;
            u16* scan = stream;
            for (s32 k = stripCount; k > 0; k--) {
                total += *scan;
                scan += *scan + 1;
            }
            s32 joins = stripCount * 3 - 3;
            if (joins < 0)
                joins = 0;
            sgIndexBuffer* indices = SGCh_IndexBufferCreate_000187A3(total + joins, 2);
            u16* data = indices->Lock();
            s32 position = 0;
            for (s32 k = 0; k < stripCount; k++) {
                s32 length = *stream;
                u16* source = stream + 1;
                if (k > 0 && position > 0 && length > 0) {
                    data[position] = data[position - 1];
                    position++;
                    data[position] = *source;
                    position++;
                    data[position] = *source;
                    position++;
                }
                memcpy(&data[position], source, length * 2);
                position += length;
                stream = stream + length + 1;
            }
            indices->Unlock();
            sgRenderElement* element;
            if (!SGCh_HasLayerFlag100Combined_00178AC9(renderer)) {
                void* elementMemory = operator new(0x30, "Z:\\M3\\Code\\SG\\SG_SXChar_Export.cpp", 0x2E3);
                element = elementMemory != NULL
                              ? new (elementMemory) sgActorElement(buffer, indices, renderer, p, maxWeights)
                              : NULL;
            } else {
                void* meshMemory = operator new(0x1C, "Z:\\M3\\Code\\SG\\SG_SXChar_Export.cpp", 0x2F0);
                sgMesh* mesh = meshMemory != NULL ? new (meshMemory) sgMesh(buffer, indices, renderer, NULL, NULL) : NULL;
                renderer->m_04++;
                sgMesh* tangent = sgMesh_BuildTangentFrames_001645D1(mesh, 1, 0);
                void* elementMemory = operator new(0x30, "Z:\\M3\\Code\\SG\\SG_SXChar_Export.cpp", 0x300);
                if (elementMemory != NULL) {
                    suSharedObject* material = tangent->GetMaterial();
                    sgIndexBuffer* tangentIndices = tangent->GetIndexBuffer();
                    element = new (elementMemory)
                        sgActorElement(tangent->GetVertexBuffer(), tangentIndices, material, p, maxWeights);
                } else {
                    element = NULL;
                }
                if (tangent != NULL)
                    delete tangent;
            }
            object->AddElement(element);
        }
        suSharedObject_Release((suSharedObject*)buffer);
        *(u16**)(patch + 0x38) = NULL;
    }
    *(sgRenderObject**)(model + 0x4C) = object;
    for (s32 i = 0; i < patchCount; i++) {
        sgRenderElement* element = (sgRenderElement*)object->m_elements.m_first[i];
        const char* name = (const char*)(*(u8**)((u8*)element->GetMaterial() + 8) + 4);
        if (strcmp(name, "eye") != 0 || strcmp(name, "teeth") != 0 || strcmp(name, "tongue") != 0 ||
            strcmp(name, "mouth") != 0)
            goto clear;
        {
            const char* patchName = ((const char**)(model + 0x50))[i];
            if (strcmp(patchName, "eye") != 0 || strcmp(patchName, "teeth") != 0 ||
                strcmp(patchName, "tongue") != 0 || strcmp(patchName, "mouth") != 0)
                goto clear;
        }
        continue;
    clear:
        ((sgActorElement*)element)->m_28 = 0.0f;
    }
}

// Reads an actor model (an sgRenderObject in the resource block) from a resource file.
// The NULL block case would call through a garbage vftable; every instruction runs
// with a valid block.
// PON_TEST: args=ptr ret=ptr stub=0x001707ED:{0x100} stub=0x00160896:{0x40300000} stub=0x0016ECC7:this
// PON_TEST: poke=0x40300000:0x002AE4FC
PON_FUNC(0x0016F090) sgRenderObject* sgRenderObject_Load(sfSerialiser* s) {
    s32 written = 0;
    void* memory = sgResourceBlock_Address(SG_ReserveBlock_001707ED(s, 0xD0, &written));
    sgRenderObject* object = memory != NULL ? new (memory) sgRenderObject : NULL;
    __asm__("" : "+r"(object));   // keeps MSVC's NULL test (clang would drop it for the call below)
    object->Serialise(s);
    return object;
}

// PON_TEST: args=ptr ret=void stub=0x0016ED0B:{0}
PON_FUNC(0x0016F0F0) void SG_ProcessCharacterDefault(u8* model) {
    SG_ProcessCharacter(model, 2, NULL);
}
