// SG_FastInstanceDraw.cpp - sgFastInstanceDraw (Z:\M3\Code\SG\SG_FastInstanceDraw.cpp),
// 0x0015F4B9-0x00160212.
//
// Bounds (see docs/findings/SG_FastInstanceDraw.md): it starts with the base
// class's out-of-line inline functions (constructor 0x0015F4B9, destructor
// 0x0015F4CE, deleting destructor 0x0015F4D5) after SG_Display.cpp's deleting
// destructor, and ends with slot 3 (0x0016019E); SG_GraphicsDevice.cpp follows
// at 0x00160213. .rdata 0x002AD3B8-0x002AD457 (the two vftables, the allocation
// name, __FILE__), .data 0x002E13B8 (the vertex format) and the type
// descriptors 0x002E13D8/0x002E13FC, .bss 0x003272B8-0x003282BF (the bone
// matrix table). The functions are in link order.
#include "SG/SG_FastInstanceDraw.h"

#include <pon/crt.h>

#include "SG/SG_Display.h"
#include "unknown/GamePointers.h"

#define SG_FASTINSTANCEDRAW_FILE "Z:\\M3\\Code\\SG\\SG_FastInstanceDraw.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// =====================================================================================
// The actor and its model, as used here (SX2Actor; field names descriptive)
// =====================================================================================
struct FidBoneRange {          // a part group's bones: first matrix and count
    s16 first;
    s16 count;
};
struct FidSkelInfo {           // skeleton data +0x4C
    u32 m_00;
    s32 boneCount;             // 0x04
    u8 m_08[0x10 - 0x08];
    FidBoneRange* ranges;      // 0x10
};
struct FidSkelData {           // skeleton +0x420
    u8 m_00[0x4C];
    FidSkelInfo* info;         // 0x4C
};
struct FidSkeleton {           // actor +0x178 (the skeleton AI, "SkAI")
    u8 m_000[0x208];
    Vec3 m_208;                // 0x208: cleared before each update
    Vec3 m_214;                // 0x214: cleared before each update
    u8 m_220[0x420 - 0x220];
    FidSkelData* data;         // 0x420
    u8 m_424[0x6F0 - 0x424];
    u32 groupMask;             // 0x6F0: bit per part group
    s32 groupOffset[32];       // 0x6F4: first matrix per group

    void Fn_00080A50();                          // (another file)
    void Update_000760AD(s32 a, s32 b);          // SkAI_UpdateSkeleton
    void ResetUnchained_000772C9(s32 a);         // SkAI_ResetUnchained
};
PON_OFFSET(FidSkeleton, data, 0x420);
PON_OFFSET(FidSkeleton, groupMask, 0x6F0);
PON_REF(0x00080A50, &FidSkeleton::Fn_00080A50);
PON_REF(0x000760AD, &FidSkeleton::Update_000760AD);
PON_REF(0x000772C9, &FidSkeleton::ResetUnchained_000772C9);

struct FidModelPart {          // model +0x50[part]
    u8 m_00[0x2C];
    s32 group;                 // 0x2C: -1 = none
    s32 extraCount;            // 0x30
    u8 m_34[0x3C - 0x34];
    s32* extra;                // 0x3C: further matrices of the part
};
struct FidRangeTable {
    u8 m_00[8];
    FidBoneRange* ranges;      // 0x08
};
struct FidMeshList {
    u8 m_00[8];
    FidMesh** meshes;          // 0x08
};
struct FidModel {
    u8 m_00[0x3C];
    FidRangeTable* rangeTable; // 0x3C: else the skeleton's
    u8 m_40[0x4C - 0x40];
    FidMeshList* meshList;     // 0x4C
    FidModelPart* parts[1];    // 0x50
};
PON_OFFSET(FidModel, parts, 0x50);
struct FidActor144_48 {
    u8 m_00[0x40];
    FidModel* model;           // 0x40
};
struct FidActor144 {
    u8 m_00[0x48];
    FidActor144_48* m_48;      // 0x48
};
struct FidActor {
    u8 m_000[0x88];
    u32 flags;                 // 0x88
    u8 m_08C[0x144 - 0x8C];
    FidActor144* m_144;        // 0x144
    u8 m_148[0x178 - 0x148];
    FidSkeleton* skeleton;     // 0x178
    Mat4* matrices;            // 0x17C
};
PON_OFFSET(FidActor, m_144, 0x144);
PON_OFFSET(FidActor, skeleton, 0x178);

static inline FidModel* ActorModel(FidActor* actor) {
    return actor->m_144->m_48->model;
}

FidActor* Actor_CreateAt_000B2155(s32 type, s32 zone, const Vec3* pos, s32 a4, s32 a5, s32 a6, s32 a7,
                                  s32 a8);
PON_REF(0x000B2155, &Actor_CreateAt_000B2155);
void Actor_Free_000B4160(FidActor* actor);
PON_REF(0x000B4160, &Actor_Free_000B4160);
void Actor_SetAction_000AC5C3(FidActor* actor, s32 action, u8 flag);
PON_REF(0x000AC5C3, &Actor_SetAction_000AC5C3);

// The matrices the skeleton update writes to (set before each update).
extern Mat4* g_skelMatrices_003069B8;
PON_REF(0x003069B8, &g_skelMatrices_003069B8);

// gamepointers +0x13C: the level start (zone, position).
struct FidLevelStart {
    u8 m_00[0x64];
    s32 zone;                  // 0x64
    Vec3 pos;                  // 0x68
};

// =====================================================================================
// Meshes and buffers (SG library; names descriptive, classes sgMesh,
// sgVertexBuffer_Xbox, sgIndexBuffer_Xbox by their vftables)
// =====================================================================================
// A locked vertex element: element i is at data + i * stride.
struct FidVertexLock {
    u32 stride;                // 0x00
    u8* data;                  // 0x04
    u32 count;                 // 0x08
    u32 m_0C;                  // 0x0C
    FidVertexLock() : stride(0), data(NULL), count(0), m_0C(0) {}
};

class FidVertexBuffer {        // sgVertexBuffer_Xbox (0x38 bytes)
public:
    FidVertexBuffer(s32 count, s32 format, void* data);   // 0x00171087
    virtual ~FidVertexBuffer();
    // Element accessors (SG_VertexBuffer.cpp): false when the format lacks it.
    u8 LockPositions_00170C5B(FidVertexLock* lock);        // format bit 1
    u8 LockPositionsW_00170CA5(FidVertexLock* lock);       // format bit 2 (x, y, z, bone)
    u8 LockNormals_00170CEF(FidVertexLock* lock);          // format bit 4
    u8 LockPackedNormals_00170D39(FidVertexLock* lock);    // format bit 8
    u8 LockTexCoords_00170E61(FidVertexLock* lock, s32 set);
    u8 LockWeights_00170ECE(FidVertexLock* lock, s32 set);

    u32 m_04;
    s32 count;                 // 0x08
};
PON_REF(0x00170C5B, &FidVertexBuffer::LockPositions_00170C5B);
PON_REF(0x00170CA5, &FidVertexBuffer::LockPositionsW_00170CA5);
PON_REF(0x00170CEF, &FidVertexBuffer::LockNormals_00170CEF);
PON_REF(0x00170D39, &FidVertexBuffer::LockPackedNormals_00170D39);
PON_REF(0x00170E61, &FidVertexBuffer::LockTexCoords_00170E61);
PON_REF(0x00170ECE, &FidVertexBuffer::LockWeights_00170ECE);

class FidIndexBuffer {         // sgIndexBuffer_Xbox (0x24 bytes)
public:
    FidIndexBuffer(s32 count, s32 primitive, void* data);   // 0x00162E1A
    virtual ~FidIndexBuffer();
    virtual u16* Lock();       // 1
    virtual void Unlock();     // 2

    u32 m_04;
    s32 count;                 // 0x08
    s32 primitive;             // 0x0C
};

class FidMesh {                // sgMesh (vftable 0x002ADA00, 0x1C bytes)
public:
    FidMesh(FidVertexBuffer* vb, FidIndexBuffer* ib, void* material, s32 a4, s32 a5);   // 0x00162EAC
    virtual ~FidMesh();
    virtual void vf01();
    virtual void* GetMaterial();          // 2: 0x00162EFA
    virtual void vf03(s32 a);             // 3: 0x00162EFE
    FidVertexBuffer* GetVertexBuffer_00117B81();   // +0x0C (a folded getter)
    FidIndexBuffer* GetIndexBuffer_00162F13();     // +0x14
};
PON_REF(0x00117B81, &FidMesh::GetVertexBuffer_00117B81);
PON_REF(0x00162F13, &FidMesh::GetIndexBuffer_00162F13);

// sgRenderList (vftable 0x002ADDE8): slot 7 files {key, value, object}.
class FidRenderListView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void Add(u32 key, void* value, const void* object);   // 7: 0x00168829 (key: 16 bits)
};

s32 sgVertexFormat_Size_00170A50(s32 format);            // bytes per vertex
PON_REF(0x00170A50, &sgVertexFormat_Size_00170A50);
Vec3* sgNormal_Unpack_001708AA(Vec3* out, u32 packed);
PON_REF(0x001708AA, &sgNormal_Unpack_001708AA);
u32 sgNormal_Pack_00170861(const Vec3* n);
PON_REF(0x00170861, &sgNormal_Pack_00170861);
// (index + 50) / 3 as a float in ST0 (the second argument is unused).
x87 sgBoneMatrixIndex_0016E46B(s32 index, s32 a2);
PON_REF(0x0016E46B, &sgBoneMatrixIndex_0016E46B);
u8 sgCodeVisionOn_0015D6C4();                            // (the bullet-trail file)
PON_REF(0x0015D6C4, &sgCodeVisionOn_0015D6C4);

PON_REF(0x00038AF6, &Mat4::Transform_00038AF6);
PON_REF(0x0002DFFA, &Mat4::InvTransform_0002DFFA);
extern Vec3 g_vec3Zero_0030BFC0;
PON_REF(0x0030BFC0, &g_vec3Zero_0030BFC0);

// SG_SX3ResourceManager (0x0030FDE8): the vertex data block is registered with it.
class FidResourceManager {
public:
    void Unregister_0016AD22(void* owner);
    void Register_0016AC9B(void* owner, u8* data, u32 size, s32 flag);
};
PON_REF(0x0016AD22, &FidResourceManager::Unregister_0016AD22);
PON_REF(0x0016AC9B, &FidResourceManager::Register_0016AC9B);
extern FidResourceManager* g_resourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_resourceManager_0030FDE8);
u8* sgResource_AlignBlock_0016AA02(void* memory, u32* size, u32 align);
PON_REF(0x0016AA02, &sgResource_AlignBlock_0016AA02);

// The platform allocator callbacks (memalign, free) and the heap selection.
extern void* (*g_platformMemAlign_002EFB04)(u32 align, u32 size, const char* name);
PON_REF(0x002EFB04, &g_platformMemAlign_002EFB04);
extern void (*g_platformFree_002EFB0C)(void* p);
PON_REF(0x002EFB0C, &g_platformFree_002EFB0C);
void SXAlloc_SetThreadHeap(int heap, u8 flag);   // 0x0004655D (SXAlloc.cpp)
PON_REF(0x0004655D, &SXAlloc_SetThreadHeap);
s32 SX3Heap_AlignUp(s32 value, s32 align);       // 0x00047495 (SX3Heap.cpp)
PON_REF(0x00047495, &SX3Heap_AlignUp);

// =====================================================================================
// Data
// =====================================================================================
PON_DATA(0x002E13B8) s32 g_fidVertexFormat = 0x49;   // format of the baked vertices
PON_DATA(0x003272B8) s32 g_fidMatrixCount;           // matrices loaded for the current frame
PON_DATA(0x003272C0) Mat4 g_fidMatrices[64];         // the bone matrices of the frame

// =====================================================================================
// Functions
// =====================================================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015F4B9) SX3FastInstanceDraw::SX3FastInstanceDraw() {}

// Only the derived destructor's unwind table refers to it.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015F4CE) void __thiscall SX3FastInstanceDraw_Destruct(SX3FastInstanceDraw* self) {
    self->SX3FastInstanceDraw::~SX3FastInstanceDraw();
}

// 0x0015F4D5: SX3FastInstanceDraw's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_FastInstanceDraw.tsv).

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015F4F2) sgFastInstanceDraw::sgFastInstanceDraw()
    : m_frames(NULL), m_frameCount(0), m_capacity(0), m_memory(NULL), m_vertexData(NULL), m_memorySize(0),
      m_indexData(NULL) {}

// Each frame: slot 3 (0), then the index buffer, the vertex buffer and the
// mesh are deleted (slot 0 with 1) when set. Frames 0 and 1 are real meshes
// whose buffers come from the poked getters' stubs.
// PON_FIXTURE frames: poke=0x4F00025C:0x40100000 poke=0x40100000:0x40200000 poke=0x40100004:0x40210000
// PON_FIXTURE frames: poke=0x40200000:0x002ADA00 poke=0x40210000:0x002ADA00
// PON_FIXTURE frames: stub=0x00162F13:{0|0x40300000} stub=0x00117B81:{0x40400000|0}
// PON_FIXTURE frames: poke=0x40300000:0x002AD9EC poke=0x40400000:0x002ADA00
// PON_TEST: conv=thiscall ret=void use=frames poke=0x4F000264:{0|1|2}
PON_FUNC(0x0015F530) void sgFastInstanceDraw::ReleaseFrames() {
    for (int i = 0; i < m_capacity; i++) {
        m_frames[i]->vf03(0);
        FidIndexBuffer* ib = m_frames[i]->GetIndexBuffer_00162F13();
        if (ib)
            delete ib;
        FidVertexBuffer* vb = m_frames[i]->GetVertexBuffer_00117B81();
        if (vb)
            delete vb;
        if (m_frames[i])
            delete m_frames[i];
    }
    operator delete(m_frames);
    m_frames = NULL;
}

// Slot 4.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015F5B9) void sgFastInstanceDraw::End() {
    Actor_Free_000B4160(m_actor);
    m_actor = NULL;
}

// Slot 5.
// PON_TEST: conv=thiscall ret=void poke=0x4F000254:0x40100000 poke=0x40100178:0x40200000
// PON_TEST: poke=0x4010017C:{0x40300000|0}
PON_FUNC(0x0015F5CD) void sgFastInstanceDraw::Update() {
    m_actor->skeleton->m_214.x = 0.0f;
    m_actor->skeleton->m_214.y = 0.0f;
    m_actor->skeleton->m_214.z = 0.0f;
    m_actor->skeleton->m_208.x = 0.0f;
    m_actor->skeleton->m_208.y = 0.0f;
    m_actor->skeleton->m_208.z = 0.0f;
    m_actor->skeleton->Fn_00080A50();
    g_skelMatrices_003069B8 = m_actor->matrices;
    m_actor->skeleton->Update_000760AD(0, 100);
}

// Slot 6.
// PON_TEST: conv=thiscall args={0|0x4048|-1} ret=void poke=0x4F000254:0x40100000 poke=0x40100178:0x40200000
PON_FUNC(0x0015F64A) void sgFastInstanceDraw::SetAnim(int anim) {
    m_actor->skeleton->ResetUnchained_000772C9(0);
    Actor_SetAction_000AC5C3(m_actor, anim, 0);
}

// The vertex skinned by up to four bones: (index, weight) pairs in
// bones01.xy, bones01.zw, bones23.xy, bones23.zw; the matrix is the weighted
// sum of the bones' 3x4 parts with 1.0 in the fourth column.
// PON_TEST: args=ptr,ptr,ptr,ptr,0x40500000,0x40600000 ret=void seeds=64
// PON_TEST: poke=0x40500000:{0x41200000|0xC2C80000|0x42C80000} poke=0x40500004:float
// PON_TEST: poke=0x40500008:{0x40A00000|0|0x43000000} poke=0x4050000C:float
// PON_TEST: poke=0x40600000:{0x41F00000|0x3F800000} poke=0x40600004:float
// PON_TEST: poke=0x40600008:{0xC1A00000|0x42000000} poke=0x4060000C:float
// PON_TEST: execute=0x0016E46B,0x00110BEC,0x0002DFFA deref=0x00110BEC:ecx:64
PON_FUNC(0x0015F674) void sgFastInstanceDraw_SkinVertex(const Vec3* pos, Vec3* outPos, Vec3* outNormal,
                                                        const Vec3* normal, const Vec4* bones01,
                                                        const Vec4* bones23) {
    Mat4 m;
    for (int i = 0; i < 16; i++)
        m.m[i] = 0.0f;
    for (int k = 0; k < 4; k++) {
        s32 index = 0;
        f32 weight = 0.0f;
        switch (k) {
        case 0:
            index = (s32)bones01->x;
            weight = bones01->y;
            break;
        case 1:
            index = (s32)bones01->z;
            weight = bones01->w;
            break;
        case 2:
            index = (s32)bones23->x;
            weight = bones23->y;
            break;
        case 3:
            index = (s32)bones23->z;
            weight = bones23->w;
            break;
        }
        const Mat4* bone = &g_fidMatrices[(s32)sgBoneMatrixIndex_0016E46B(index, 2)];
        m.m[0] += bone->m[0] * weight;
        m.m[1] += bone->m[1] * weight;
        m.m[2] += bone->m[2] * weight;
        m.m[4] += bone->m[4] * weight;
        m.m[5] += bone->m[5] * weight;
        m.m[6] += bone->m[6] * weight;
        m.m[8] += bone->m[8] * weight;
        m.m[9] += bone->m[9] * weight;
        m.m[10] += bone->m[10] * weight;
        m.m[12] += bone->m[12] * weight;
        m.m[13] += bone->m[13] * weight;
        m.m[14] += bone->m[14] * weight;
        m.m[3] = 1.0f;
        m.m[7] = 1.0f;
        m.m[11] = 1.0f;
        m.m[15] = 1.0f;
    }
    Vec3 p = *pos;
    Vec3 t;
    m.TransformPoint(&p, &t);
    *outPos = t;
    Vec3 r;
    *outNormal = *m.InvTransform_0002DFFA(&r, normal);
}

// Slot 7. The frame is clamped (unsigned) to the last one added; the display
// (stubbed) is a fixture with real render lists in slots 5 and 6.
// PON_FIXTURE disp: stub=0x0015F1CC:0x4C000000 stub=0x0015F39B:{0x4A000000|0x4A100000}
// PON_FIXTURE disp: poke=0x4A000000:0x002ADDE8 poke=0x4A100000:0x002ADDE8
// PON_TEST: conv=thiscall args={0|1|2|-1},0x40500000 ret=void use=disp
// PON_TEST: poke=0x4F000260:{2|3|0|1} poke=0x4F00025C:0x40100000 poke=0x40100000:{0x40200000|0}
// PON_TEST: poke=0x40100004:0x40200000 poke=0x40100008:0x40210000 poke=0x40200000:0x002ADA00
// PON_TEST: poke=0x40210000:0x002ADA00 stub=0x0015D6C4:{0|1|0x100} stub=0x0015F30D:{0|5|0x12340007}
PON_FUNC(0x0015F8B8) void sgFastInstanceDraw::Draw(u32 frame, const Mat4* world) {
    if (frame > (u32)(m_frameCount - 1))
        frame = m_frameCount - 1;
    sgDisplay* display = sgDisplay::GetCurrent();
    Mat4 m;
    m.SetProduct(world, &display->m_viewProj);
    m.Transpose();
    u32 matrix = (u16)display->AddMatrix(&m);
    FidMesh* mesh = m_frames[frame];
    if (mesh) {
        mesh->GetMaterial();
        ((FidRenderListView*)display->GetRenderList(5))->Add(matrix, mesh, world);
        if (sgCodeVisionOn_0015D6C4())
            ((FidRenderListView*)display->GetRenderList(6))->Add(matrix, mesh, world);
    }
}

// The table grows to first + count; the matrices are copied one by one.
// PON_TEST: args={0|3|60},{0|1|2|4|-1},ptr ret=void poke=0x003272B8:{0|2|5|64} execute=0x001101ED
PON_FUNC(0x0015F953) void sgFastInstanceDraw_CopyMatrices(s32 first, s32 count, const Mat4* src) {
    s32 end = first + count;
    if (g_fidMatrixCount <= end)
        g_fidMatrixCount = end;
    Mat4* dst = &g_fidMatrices[first];
    for (s32 i = count; i > 0; i--)
        *dst++ = *src++;
}

// The part's group selects the bone range (the model's table, else the
// skeleton's) when the skeleton enables it; the part's extra matrices follow.
// PON_FIXTURE bones: poke=0x40100178:{0x40200000|0} poke=0x4010017C:0x41000000
// PON_FIXTURE bones: poke=0x40100144:0x40110000 poke=0x40110048:0x40120000 poke=0x40120040:0x40130000
// PON_FIXTURE bones: poke=0x40130050:0x40140000 poke=0x40130054:0x40150000
// PON_FIXTURE bones: poke=0x4014002C:{-1|0|2|31} poke=0x40150000:{1|0|-1|3}
// PON_FIXTURE bones: poke=0x40140030:{0|1|3} poke=0x4014003C:0x40160000
// PON_FIXTURE bones: poke=0x40160000:{0|2|9} poke=0x40160004:{1|3} poke=0x40160008:4
// PON_FIXTURE bones: poke=0x402006F0:{0|5|0xFFFFFFFF|0x80000004} poke=0x402006F4:{0|3|-2}
// PON_FIXTURE bones: poke=0x402006FC:{1|6} poke=0x40200770:{2|7}
// PON_FIXTURE bones: poke=0x40200420:{0x40170000|0} poke=0x4017004C:0x40180000 poke=0x40180004:{1|4|7}
// PON_FIXTURE bones: poke=0x40180010:0x40190000 poke=0x4013003C:{0|0x401A0000}
// PON_FIXTURE bones: poke=0x40190000:0x00020001 poke=0x40190008:0x00030002 poke=0x4019007C:0x00010005
// PON_FIXTURE bones: poke=0x401A0008:0x401B0000 poke=0x401B0000:0x00040000 poke=0x401B0008:0x00020003
// PON_FIXTURE bones: poke=0x401B007C:0x00010001
// PON_TEST: args={0|1},0x40100000 ret=int seeds=128 use=bones stub=0x0015F953:{}
PON_FUNC(0x0015F990) u8 sgFastInstanceDraw_LoadBoneMatrices(s32 part, FidActor* actor) {
    FidSkeleton* skeleton = actor->skeleton;
    FidSkelData* data = NULL;
    if (skeleton)
        data = skeleton->data;
    FidModel* model = ActorModel(actor);
    FidModelPart* modelPart = model->parts[part];
    s32 group = modelPart->group;
    g_fidMatrixCount = 0;
    u8 result = 1;
    s32 first, count;
    if (group >= 0) {
        if (skeleton->groupMask & (1u << (group & 31))) {
            FidBoneRange* ranges = model->rangeTable ? model->rangeTable->ranges : data->info->ranges;
            first = ranges[group].first + skeleton->groupOffset[group];
            count = ranges[group].count;
        } else {
            first = 0;
            count = data ? data->info->boneCount : 1;
            result = 0;
        }
    } else {
        first = 0;
        count = data ? data->info->boneCount : 1;
    }
    sgFastInstanceDraw_CopyMatrices(0, count, &actor->matrices[first]);
    if (skeleton && (skeleton->groupMask & (1u << (group & 31)))) {
        for (s32 i = 0; i < modelPart->extraCount; i++)
            sgFastInstanceDraw_CopyMatrices(i + count, 1, &actor->matrices[modelPart->extra[i]]);
    }
    return result;
}

// The vertex data block is freed through the platform callback after the
// resource manager forgets it; the base's inline destructor stores its vftable.
// PON_TEST: conv=thiscall ret=void poke=0x4F000268:{0|0x40700000} stub=0x0015F530:{}
// PON_TEST: poke=0x002EFB0C:0x7C100000
PON_FUNC(0x0015FA91) sgFastInstanceDraw::~sgFastInstanceDraw() {
    ReleaseFrames();
    if (m_memory) {
        g_resourceManager_0030FDE8->Unregister_0016AD22(this);
        g_platformFree_002EFB0C(m_memory);
        m_memory = NULL;
    }
}

// 0x0015FAE9: sgFastInstanceDraw's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_FastInstanceDraw.tsv).

// One block for (capacity + 2) frames of vertices and capacity frames of
// 16-bit indices, plus a page, rounded to pages; allocated 64-aligned on the
// physical heap ("sgFastInstanceDraw VertexData").
// PON_FIXTURE mesh: poke=0x4F000254:0x40100000 poke=0x40100144:0x40110000 poke=0x40110048:0x40120000
// PON_FIXTURE mesh: poke=0x40120040:0x40130000 poke=0x4013004C:0x40140000 poke=0x40140008:0x40150000
// PON_FIXTURE mesh: poke=0x40150000:0x40160000 stub=0x00117B81:0x40170000 stub=0x00162F13:0x40180000
// PON_TEST: conv=thiscall ret=void use=mesh poke=0x40170008:{0|10|0x123} poke=0x40180008:{0|36|0x401}
// PON_TEST: poke=0x4F000264:{0|1|8} stub=0x00170A50:{0|20|36} execute=0x00047495
// PON_TEST: poke=0x002EFB04:0x7C100000 stub=0x0016AA02:{0x40800000|0x40800040}
PON_FUNC(0x0015FB05) void sgFastInstanceDraw::AllocVertexData() {
    FidMesh* mesh = ActorModel(m_actor)->meshList->meshes[0];
    s32 vertexCount = mesh->GetVertexBuffer_00117B81()->count;
    s32 indexCount = mesh->GetIndexBuffer_00162F13()->count;
    s32 frameBytes = SX3Heap_AlignUp(sgVertexFormat_Size_00170A50(g_fidVertexFormat) * vertexCount, 1);
    s32 vertexBytes = (m_capacity + 2) * frameBytes;
    s32 size = SX3Heap_AlignUp(vertexBytes + m_capacity * indexCount * 2 + 0x1000, 0x1000);
    SXAlloc_SetThreadHeap(0, 1);
    m_memory = g_platformMemAlign_002EFB04(0x40, size, "sgFastInstanceDraw VertexData");
    SXAlloc_SetThreadHeap(-1, 1);
    m_memorySize = size;
    m_vertexData = sgResource_AlignBlock_0016AA02(m_memory, &m_memorySize, 0x1000);
    g_resourceManager_0030FDE8->Register_0016AC9B(this, m_vertexData, m_memorySize, 1);
    m_indexData = m_vertexData + vertexBytes;
}

// Slot 2: bakes frame `index` (see SG_FastInstanceDraw.h).
PON_FUNC(0x0015FBEC) int sgFastInstanceDraw::AddFrame(int index) {
    if (index >= m_capacity)
        return 0;
    FidActor* actor = m_actor;
    FidMesh* source = ActorModel(actor)->meshList->meshes[0];
    FidVertexBuffer* sourceVB = source->GetVertexBuffer_00117B81();
    s32 vertexCount = sourceVB->count;
    s32 primitive = source->GetIndexBuffer_00162F13()->primitive;
    FidIndexBuffer* sourceIB = source->GetIndexBuffer_00162F13();
    s32 indexCount = sourceIB->count;
    void* material = source->GetMaterial();

    u8* vertices = m_vertexData + sgVertexFormat_Size_00170A50(g_fidVertexFormat) * vertexCount * index;
    FidVertexBuffer* vb =
        new (SG_FASTINSTANCEDRAW_FILE, 0x22A) FidVertexBuffer(vertexCount, g_fidVertexFormat, vertices);
    u8* indices = m_indexData + indexCount * index * 2;
    FidIndexBuffer* ib = new (SG_FASTINSTANCEDRAW_FILE, 0x22F) FidIndexBuffer(indexCount, primitive, indices);

    FidVertexLock outPos;
    vb->LockPositions_00170C5B(&outPos);
    FidVertexLock outUV;
    vb->LockTexCoords_00170E61(&outUV, 0);
    FidVertexLock outNormal;
    vb->LockPackedNormals_00170D39(&outNormal);
    FidVertexLock inPos, inNormal, inPacked, inUV, inBones01, inBones23;
    sourceVB->LockPositionsW_00170CA5(&inPos);
    u8 hasNormals = sourceVB->LockNormals_00170CEF(&inNormal);
    u8 hasPacked = sourceVB->LockPackedNormals_00170D39(&inPacked);
    sourceVB->LockTexCoords_00170E61(&inUV, 0);
    u8 hasBones01 = sourceVB->LockWeights_00170ECE(&inBones01, 0);
    u8 hasBones23 = sourceVB->LockWeights_00170ECE(&inBones23, 1);
    u8 skinned = sgFastInstanceDraw_LoadBoneMatrices(0, actor);

    for (s32 i = 0; i < vertexCount; i++) {
        const Vec4* src = (const Vec4*)(inPos.data + i * inPos.stride);
        Vec3 normal = g_vec3Zero_0030BFC0;
        if (hasNormals) {
            normal = *(const Vec3*)(inNormal.data + i * inNormal.stride);
        } else if (hasPacked) {
            Vec3 unpacked;
            normal = *sgNormal_Unpack_001708AA(&unpacked, *(const u32*)(inPacked.data + i * inPacked.stride));
        }
        Vec3* dst = (Vec3*)(outPos.data + i * outPos.stride);
        Vec3 n;
        if (skinned) {
            Vec4 zero01;
            const Vec4* b01;
            if (hasBones01) {
                b01 = (const Vec4*)(inBones01.data + i * inBones01.stride);
            } else {
                zero01.x = zero01.y = zero01.z = zero01.w = 0.0f;
                b01 = &zero01;
            }
            Vec4 bones01 = *b01;
            Vec4 zero23;
            const Vec4* b23;
            if (hasBones23) {
                b23 = (const Vec4*)(inBones23.data + i * inBones23.stride);
            } else {
                zero23.x = zero23.y = zero23.z = zero23.w = 0.0f;
                b23 = &zero23;
            }
            Vec4 bones23 = *b23;
            sgFastInstanceDraw_SkinVertex((const Vec3*)src, dst, &n, &normal, &bones01, &bones23);
        } else {
            Mat4* bone = &g_fidMatrices[(s32)sgBoneMatrixIndex_0016E46B((s32)src->w, 2)];
            Vec3 p;
            p.x = src->x;
            p.y = src->y;
            p.z = src->z;
            Vec3 t;
            *dst = *bone->Transform_00038AF6(&t, &p);
            Vec3 r;
            n = *bone->InvTransform_0002DFFA(&r, &normal);
        }
        *(u32*)(outNormal.data + i * outNormal.stride) = sgNormal_Pack_00170861(&n);
        const u32* uvIn = (const u32*)(inUV.data + i * inUV.stride);
        u32* uvOut = (u32*)(outUV.data + i * outUV.stride);
        uvOut[0] = uvIn[0];
        uvOut[1] = uvIn[1];
    }

    u16* dstIndices = ib->Lock();
    u16* srcIndices = sourceIB->Lock();
    for (s32 j = 0; j < indexCount; j++)
        dstIndices[j] = srcIndices[j];
    ib->Unlock();
    sourceIB->Unlock();

    m_frames[index] = new (SG_FASTINSTANCEDRAW_FILE, 0x28A) FidMesh(vb, ib, material, 0, 0);
    m_frameCount++;
    return 0;
}

// Slot 3: `count` frames of the actor type's first mesh. The actor is created
// at the level start with flag 4.
// PON_TEST: conv=thiscall args={0|1|5},{0|0x47|3} ret=void stub=0x00046D5B:0x40700000
// PON_TEST: poke=0x002EEC54:0x40100000 poke=0x4010013C:0x40200000 stub=0x000B2155:0x40300000
// PON_TEST: poke=0x40300088:{0|4|0x10} stub=0x0015FB05:{}
PON_FUNC(0x0016019E) void sgFastInstanceDraw::Begin(int count, int actorType) {
    m_capacity = count;
    m_frames = (FidMesh**)operator new(count * 4, SG_FASTINSTANCEDRAW_FILE, 0x104);
    memset(m_frames, 0, count * 4);
    FidLevelStart* start = (FidLevelStart*)g_gamePointers->m_13C;
    m_actor = Actor_CreateAt_000B2155(actorType, start->zone, &start->pos, 0, 0, 1, 0, 1);
    m_actor->flags |= 4;
    m_actorType = actorType;
    AllocVertexData();
}
