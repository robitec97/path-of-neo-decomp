// SG_SXBackgroundObject.cpp - Z:\M3\Code\SG\SG_SXBackgroundObject.cpp (0x0016D3EB-0x0016E2D9):
// sgObjectHeader and sgBackgroundObject (see SG_SXBackgroundObject.h), their
// resource file serialisers, the building of a master object's vertex buffer and
// strip meshes from the level geometry, and the cluster background loader.
//
// Bounds: follows SG_SXBackground.cpp (the start is a hypothesis: the sgObjectHeader
// strings and vftable lie between the two files' path strings); .rdata from
// "Vertex Data End" (0x002AE2C4) to "Master Count: " (0x002AE4CC); BSS 0x003415A8
// (the strip index buffer). SG_SXChar_Export.cpp follows at 0x0016E2DA.
//
// Several functions here are unoptimised in the original (locals spilled and
// reloaded, loops with a test at the top): the resource loaders 0x0016D588,
// 0x0016DA05 and 0x0016E162.
#include "SG/SG_SXBackgroundObject.h"

#include <pon/crt.h>

#include "Matrix/Shared/Rendering/SX3Material.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "SG/SG_Display.h"
#include "SU/DkStdexcept.h"
#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"

extern "C" int _stricmp(const char* a, const char* b);

// ---- other files' code ---------------------------------------------------------------------------
// suSharedObject's release (MG_Display.cpp, 0x001578F5); the increment is inline.
s32 __thiscall SGBgo_Release_001578F5(suSharedObject* object);
PON_REF(0x001578F5, &SGBgo_Release_001578F5);
// The constructor iterator of MSVC and the folded empty constructor (hkVector4's).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);
// The out-of-line placement operator new (folded with SG_SX3ResourceManager.cpp's
// actor chunk skip handler, 0x0016AA57).
void* SGBgo_PlacementNew_0016AA57(u32 size, void* where);
PON_REF(0x0016AA57, &SGBgo_PlacementNew_0016AA57);
// The resource block (SG_GraphicsDevice_Xbox.cpp): an offset made an address.
void* sgResourceBlock_Address(u32 offset);
PON_REF(0x00160896, &sgResourceBlock_Address);
// The serialiser's file position (folded SX3MaterialLibrary helpers: m_file's slots 11 / 7).
s32 __thiscall SGBgo_Tell_000A8DBB(sfSerialiser* s);
s32 __thiscall SGBgo_Seek_000A8DB3(sfSerialiser* s, s32 offset, s32 origin);
PON_REF(0x000A8DBB, &SGBgo_Tell_000A8DBB);
PON_REF(0x000A8DB3, &SGBgo_Seek_000A8DB3);
// Reserves `size` bytes of dummy data in the file and returns the offset it starts at.
u32 SG_ReserveBlock_001707ED(sfSerialiser* s, u32 size, s32* written);
PON_REF(0x001707ED, &SG_ReserveBlock_001707ED);
// SG_SX3ResourceManager.cpp: the platform object table (via an out-of-line cast).
class SGBgoResourceManager {
public:
    void Register(void* key, void* object, u32 size, s32 type);   // 0x0016AC9B
};
PON_REF(0x0016AC9B, &SGBgoResourceManager::Register);
SGBgoResourceManager* SGBgo_Cast_00040344(void* manager);
PON_REF(0x00040344, &SGBgo_Cast_00040344);
extern void* g_sgBgoResourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_sgBgoResourceManager_0030FDE8);
// An empty function (0x00023ECD): names data for a debug build.
void SGBgo_Name_00023ECD(const void* a, const void* b);
PON_REF(0x00023ECD, &SGBgo_Name_00023ECD);

// The vertex buffer (SG_VertexBuffer.cpp): creation, the resource file serialiser,
// the element locks (false when the format lacks the element; the lock record is
// {stride, data, count, ...}) and slot 4, the unlock.
struct SGBgoLock {
    s32 m_stride;
    u8* m_data;
    s32 m_count;
    s32 m_0C;
};
class SGBgoVertexBuffer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void Unlock();                                   // 4
    u8 LockPositions(SGBgoLock* lock);                       // 0x00170C5B
    u8 LockNormals(SGBgoLock* lock);                         // 0x00170CEF
    u8 LockPackedNormals(SGBgoLock* lock);                   // 0x00170D39
    u8 LockTexCoords(SGBgoLock* lock, s32 set);              // 0x00170E61
    u8 LockPackedPositions(SGBgoLock* lock);                 // 0x00170FF3
    u8 LockPackedTexCoords(SGBgoLock* lock, s32 set);        // 0x0017103D
};
PON_REF(0x00170C5B, &SGBgoVertexBuffer::LockPositions);
PON_REF(0x00170CEF, &SGBgoVertexBuffer::LockNormals);
PON_REF(0x00170D39, &SGBgoVertexBuffer::LockPackedNormals);
PON_REF(0x00170E61, &SGBgoVertexBuffer::LockTexCoords);
PON_REF(0x00170FF3, &SGBgoVertexBuffer::LockPackedPositions);
PON_REF(0x0017103D, &SGBgoVertexBuffer::LockPackedTexCoords);
SGBgoVertexBuffer* sgVertexBuffer_Create_00170AC5(s32 count, u32 format);
PON_REF(0x00170AC5, &sgVertexBuffer_Create_00170AC5);
SGBgoVertexBuffer* sgVertexBuffer_Serialise_00170B47(sfSerialiser* s, void* buffer);
PON_REF(0x00170B47, &sgVertexBuffer_Serialise_00170B47);
// Packers of SG_VertexBuffer.cpp: 3 floats into 3 shorts, a normal into 11:11:10,
// 2 floats into 2 shorts (out-pointer returned).
struct SGBgoShort3 {
    s16 v[3];
};
struct SGBgoShort2 {
    s16 v[2];
};
SGBgoShort3* sgPackPosition_0017091C(SGBgoShort3* out, const f32* in);
PON_REF(0x0017091C, &sgPackPosition_0017091C);
u32 sgNormal_Pack_00170861(const f32* normal);
PON_REF(0x00170861, &sgNormal_Pack_00170861);
SGBgoShort2* sgPackTexCoord_00170940(SGBgoShort2* out, const f32* in);
PON_REF(0x00170940, &sgPackTexCoord_00170940);
// Index buffers (SG_IndexBuffer.cpp): the resource file serialiser, and the creation
// function the background objects call, which is the folded `return 0` function
// 0x000187A3 in this build (slot 1 locks, slot 2 unlocks).
class SGBgoIndexBuffer {
public:
    virtual void vf00();
    virtual u16* Lock();                                     // 1
    virtual void Unlock();                                   // 2
};
SGBgoIndexBuffer* SGBgo_IndexBufferSerialise_00162D0C(sfSerialiser* s, SGBgoIndexBuffer* buffer);
PON_REF(0x00162D0C, &SGBgo_IndexBufferSerialise_00162D0C);
SGBgoIndexBuffer* SGBgo_IndexBufferCreate_000187A3(s32 count, s32 type);
PON_REF(0x000187A3, &SGBgo_IndexBufferCreate_000187A3);
// sgMesh (SG_MeshDatabase.cpp): its constructor (vertices, indices, material, extra,
// vertex map) and index buffer; +0x18 the material id.
struct SGBgoMesh {
    u8 m_00[0x18];
    s32 m_materialID;                                        // 0x18
    SGBgoIndexBuffer* GetIndexBuffer();                      // 0x00162F13
};
PON_REF(0x00162F13, &SGBgoMesh::GetIndexBuffer);
SGBgoMesh* __thiscall sgMesh_Construct_00162EAC(void* mesh, SGBgoVertexBuffer* vertices, SGBgoIndexBuffer* indices,
                                                void* material, void* extra, u32* vertexMap);
PON_REF(0x00162EAC, &sgMesh_Construct_00162EAC);
// The display's matrix list (index in EAX, kept whole by the callers) and render
// lists (slot 7 adds an entry), and the material of an element (slot 2), whose slot
// 4 files it.
s32 __thiscall sgDisplay_AddMatrix_0015F30D(sgDisplay* display, const Mat4* m);
PON_REF(0x0015F30D, &sgDisplay_AddMatrix_0015F30D);
class SGBgoRenderList {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void Add(s32 matrix, void* element, void* object);   // 7
};
class SGBgoMaterial {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void AddToRenderLists(s32 matrix, void* element, void* object, f32 depth);   // 4
};
class SGBgoElement {
public:
    virtual void vf00();
    virtual void vf01();
    virtual SGBgoMaterial* GetMaterial();                    // 2
};
u8 Codevision_IsStrong_0015EB76();
PON_REF(0x0015EB76, &Codevision_IsStrong_0015EB76);

// The level geometry's object groups (0xC0 bytes, Level3D2.cpp): what a master
// object is built from.
struct SGBgoGroupElement {           // 0x24 bytes
    s32 m_00;                        // 0x00: set to 1
    SX3Material* m_material;         // 0x04
    s32 m_materialIndex;             // 0x08
    u8 m_0C[0x18 - 0x0C];
    s32 m_stripCount;                // 0x18: strips in the group's strip stream
    u8 m_1C[0x24 - 0x1C];
};
PON_SIZE(SGBgoGroupElement, 0x24);
struct SGBgoGroup;
struct SGBgoGroupLod {               // 0x10 bytes
    u8 m_00[0xC];
    SGBgoGroup* m_group;             // 0x0C
};
struct SGBgoGroup {
    u8 m_00[4];
    char m_name[0x24];               // 0x04
    s32 m_vertexCount;               // 0x28
    u8 m_2C[0x34 - 0x2C];
    u32 m_34;                        // 0x34: 0 = no geometry
    u8 m_38[0x5C - 0x38];
    u16 m_lodCount;                  // 0x5C
    u8 m_5E[0x88 - 0x5E];
    f32* m_positions;                // 0x88: Vec3 per vertex
    f32* m_normals;                  // 0x8C: Vec3 per vertex
    f32* m_texCoords;                // 0x90: Vec2 per vertex
    u8 m_94[0xA0 - 0x94];
    u16* m_strips;                   // 0xA0: {length, indices...} per strip
    u8 m_A4[0xB0 - 0xA4];
    SGBgoGroupLod* m_lods;           // 0xB0
    s32 m_elementCount;              // 0xB4
    SGBgoGroupElement* m_elements;   // 0xB8
    sgBackgroundObject* m_object;    // 0xBC
};
PON_OFFSET(SGBgoGroup, m_positions, 0x88);
PON_OFFSET(SGBgoGroup, m_object, 0xBC);
// The cluster's geometry pointers (SG_SX3ResourceManager.cpp's SGResGeometryPointers).
struct SGBgoGeometryPointers {
    sgBackgroundObject* m_masters[2000];   // 0x0000
    sgObjectHeader* m_instances[10000];    // 0x1F40
    s32 m_masterCount;                     // 0xBB80
    s32 m_instanceCount;                   // 0xBB84
};
PON_SIZE(SGBgoGeometryPointers, 0xBB88);

// The material library (SX3MaterialLibrary.cpp): a material by index.
struct SGBgoLibrary {
    SX3Material* GetMaterial(s32 index, s32 unused);         // 0x000A8DD9
};
PON_REF(0x000A8DD9, &SGBgoLibrary::GetMaterial);
SGBgoLibrary* SX3MaterialLibrary_Find_000A9260(u32 id);
PON_REF(0x000A9260, &SX3MaterialLibrary_Find_000A9260);

// The element vector's shared instances (SU_DataSet.cpp's pointer vector code).
PON_REF(0x0015E4FC, &sgElementVector::size);
PON_REF(0x00171A00, &sgElementVector::capacity);
PON_REF(0x00115E2E, &sgElementVector::_Ufill);
PON_REF(0x0011608C, &sgElementVector::_Tidy);

// ---- data ------------------------------------------------------------------------------------------
// The strip indices of one element joined into one strip (degenerate triangles between).
PON_DATA(0x003415A8) u16 g_sgStripIndices[0x4E20];

// Placement new (constructs in given storage).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}
void* operator new(unsigned int size, const char* file, int line) throw();   // SXAlloc.cpp 0x00046D5B
void operator delete(void* p);                                               // 0x0004697B

// ---- sgObjectHeader ----------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0016D3EB) s32 sgBackgroundObject::GetLodCount() {
    return m_lodCount;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000114:{0|0x40100000}
PON_FUNC(0x0016D3EF) void sgBackgroundObject::FreeLods() {
    if (m_lods != NULL) {
        operator delete(m_lods);
        m_lods = NULL;
    }
}

// The light set's constructor: its two hkVector4[3] arrays.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0016D406) SGLightSet* __thiscall SGLightSet_Construct(SGLightSet* set) {
    VectorConstructorIterator_00011087(set->m_pos, 0x10, 3, (void*)EmptyCtor_000FA33B);
    VectorConstructorIterator_00011087(set->m_colour, 0x10, 3, (void*)EmptyCtor_000FA33B);
    return set;
}

// PON_TEST: conv=thiscall args={0|0x40100000} ret=void poke=0x4F000104:{0|0x40200000} poke=0x40100004:{0|5}
PON_FUNC(0x0016D42D) void sgObjectHeader::SetVertices(suSharedObject* vertices) {
    if (m_vertices != NULL)
        SGBgo_Release_001578F5(m_vertices);
    m_vertices = vertices;
    if (vertices != NULL)
        ((u32*)vertices)[1]++;
}

// Records the vertex data of a cluster's geometry block (between "Vertex Start End"
// and "Vertex Data End") as the key's physical platform object, and skips it.
// PON_TEST: args=ptr,ptr,ptr ret=void stub=0x000A8DBB:{0x100|0x2400} poke=0x0030FDE8:0x40500000
// PON_TEST: stub=0x00160896:{0x80001000} execute=0x00040344
PON_FUNC(0x0016D44E) void sgSerialiseVertexData(sfSerialiser* s, void* pointers, void* key) {
    s32 start = SGBgo_Tell_000A8DBB(s);
    s->Serialise(&start, "Vertex Start End");
    s32 end = SGBgo_Tell_000A8DBB(s);
    s->Serialise(&end, "Vertex Data End");
    SGBgo_Seek_000A8DB3(s, end, 2);
    s32 size = end - start;
    void* address = sgResourceBlock_Address(start);
    SGBgoResourceManager* manager = SGBgo_Cast_00040344(g_sgBgoResourceManager_0030FDE8);
    manager->Register(key, address, size, 1);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0016D4D2) sgObjectHeader::sgObjectHeader() {
    m_vertices = NULL;
    m_sectionAndObjectID = 0;
    SGLightSet_Construct(&m_lights);
    memset(&m_lights, 0, sizeof(m_lights));
}

// Inline; the deleting destructor (0x0016D503) is compiler-generated.
inline sgObjectHeader::~sgObjectHeader() {
    if (m_vertices != NULL)
        SGBgo_Release_001578F5(m_vertices);
}

// PON_TEST: conv=thiscall args=0x40100100 ret=void poke=0x4F000104:{0|0x40200000} stub=0x00170B47:{0|0x40300000}
// PON_TEST: stub=0x0011818F:{0|1} execute=0x0016D42D
PON_FUNC(0x0016D52C) void sgObjectHeader::Serialise(sfSerialiser* s) {
    s->Serialise(&m_sectionAndObjectID, "SectionAndObjectID: ");
    SGBgoVertexBuffer* vertices = sgVertexBuffer_Serialise_00170B47(s, m_vertices);
    if (s->IsReading())
        SetVertices((suSharedObject*)vertices);
}

// ---- the element vector's algorithms ------------------------------------------------------------
// std::_Uninit_copy for pointers (the shared _Copy_opt / memmove instance of
// SG_GraphicsDevice_Xbox.cpp, 0x00161A29).
sgRenderElement** SGBgo_Uninit_copy_00161A29(sgRenderElement** first, sgRenderElement** last,
                                             sgRenderElement** dest, DkAllocator& al, DkNonscalarPtrTag);
PON_REF(0x00161A29, &SGBgo_Uninit_copy_00161A29);
sgRenderElement** Dk_copy_backward_00171B63(sgRenderElement** first, sgRenderElement** last, sgRenderElement** dest);
PON_REF(0x00171B63, &Dk_copy_backward_00171B63);

// std::uninitialized_copy for pointers: one body shared by every pointer type
// (SG_SX3ResourceManager.cpp's deque map, SU_DataSet.cpp, SG_Shader.cpp, MeshMender.cpp).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr stub=0x00161A29:{0x40400000}
PON_FUNC(0x0016D56B) sgRenderElement** SGBgo_Uninitialized_copy(sgRenderElement** first, sgRenderElement** last,
                                                               sgRenderElement** dest, DkAllocator& al) {
    return SGBgo_Uninit_copy_00161A29(first, last, dest, al, DkNonscalarPtrTag());
}

// Reads an object header (in the resource block) and returns it.
// PON_TEST: args=ptr,ptr ret=ptr stub=0x001707ED:{0x100} stub=0x00160896:{0x40300000} stub=0x0016AA57:{0|0x40300000}
PON_FUNC(0x0016D588) sgObjectHeader* sgObjectHeader_Load(sfSerialiser* s, sgObjectHeader* header) {
    u8 reading = s->IsReading();
    (void)reading;
    s->BeginBlock("sgObjectHeader");
    s32 written = 0;
    void* address = sgResourceBlock_Address(SG_ReserveBlock_001707ED(s, 0x1CC, &written));
    void* memory = SGBgo_PlacementNew_0016AA57(sizeof(sgObjectHeader), address);
    header = memory != NULL ? new (memory) sgObjectHeader : NULL;
    header->Serialise(s);
    s->EndBlock(NULL);
    return header;
}

// ---- sgBackgroundObject ---------------------------------------------------------------------------
// Files the elements of a placed object: its world-view-projection matrix goes into
// the display's matrix list; mode 0x12 lists go to list 0x12, transparent objects
// (flag 0x20, unless the strong NeoVision effect is on) to lists 0xE and 0xC, the
// rest through their material.
// "draw": the display (0x40500000; its render lists 0x40600000 with SG_RenderList's
// vftable), two elements with sgMesh's vftable whose materials (0x40800000) have
// sgMaterial_Background's vftable.
// PON_FIXTURE draw: poke=0x4F000108:0x40100000 poke=0x4F00010C:{0x40100000|0x40100004|0x40100008}
// PON_FIXTURE draw: poke=0x40100000:0x40200000 poke=0x40100004:0x40210000 poke=0x40200000:0x002ADA00
// PON_FIXTURE draw: poke=0x40210000:0x002ADA00 stub=0x00162EFA:{0x40800000} poke=0x40800000:0x002AFA74
// PON_FIXTURE draw: stub=0x0015F1CC:{0x40500000} stub=0x0015F39B:{0x40600000} poke=0x40600000:0x002ADDE8
// PON_FIXTURE draw: stub=0x0015F30D:{0|0x12345|0xFFFF8001} execute=0x0015E4FC
// PON_TEST: conv=thiscall args=0x40000100,{0|0x3F800000|0xC0000000},{0|0xD|0x12} ret=void seeds=64 use=draw
// PON_TEST: poke=0x40000150:{0|0x20|0x20020} stub=0x0015EB76:{0|1}
PON_FUNC(0x0016D63C) void sgBackgroundObject::Draw(void* object, f32 depth, s32 mode) {
    sgDisplay* display = sgDisplay::GetCurrent();
    Mat4 m;
    m.SetProduct((const Mat4*)object, &display->m_viewProj);
    m.Transpose();
    s32 matrix = sgDisplay_AddMatrix_0015F30D(display, &m);
    s32 count = m_elements.size();
    for (s32 i = 0; i < count; i++) {
        SGBgoElement* element = (SGBgoElement*)m_elements.m_first[i];
        SGBgoMaterial* material = element->GetMaterial();
        sgDisplay* current = sgDisplay::GetCurrent();
        if (mode == 0x12) {
            ((SGBgoRenderList*)current->GetRenderList(0x12))->Add(matrix, element, object);
        } else if ((((u8*)object)[0x50] & 0x20) && !Codevision_IsStrong_0015EB76()) {
            ((SGBgoRenderList*)current->GetRenderList(0xE))->Add(matrix, element, object);
            ((SGBgoRenderList*)current->GetRenderList(0xC))->Add(matrix, element, object);
        } else {
            material->AddToRenderLists((s16)matrix, element, object, depth);
        }
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000114:{0|0x40100000} stub=0x0016D3EF:{0}
PON_FUNC(0x0016D725) sgBackgroundObject::~sgBackgroundObject() {
    FreeLods();
}

// _CxxThrowException never returns: the run ends at that call.
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016D758) void sgElementVector::_Xlen() const {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(std::length_error)];
    DkString* text = new (textStorage) DkString("vector<T> too long");
    std::length_error* object = new (objectStorage) std::length_error(*text);
    _CxxThrowException(object, &g_throwInfo_length_error);
}

// vector<sgRenderElement*>::_Insert_n(where, count, value) (as SU_DataSet.cpp's instance).
// PON_TEST: conv=thiscall ret=void seeds=512 execute=0x0015E4FC,0x00171A00 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D00000C}
// PON_TEST: poke=0x4F00010C:{0x4D000008|0x4D000020|0x40000000}
// PON_TEST: args={0x4D000000|0x4D000004},{0|1|2|3|0xFFFFFFF0},ptr stub=0x0016D758:{0}
PON_FUNC(0x0016D798) void sgElementVector::_Insert_n(sgElementIter where, u32 count, sgRenderElement* const& value) {
    sgRenderElement* tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;
        if (cap < size() + count)
            cap = size() + count;
        sgRenderElement** newVec = (sgRenderElement**)::operator new(cap * sizeof(sgRenderElement*));
        sgRenderElement** ptr = SGBgo_Uninitialized_copy(m_first, where.m_ptr, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        SGBgo_Uninitialized_copy(where.m_ptr, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where.m_ptr) < count) {
        SGBgo_Uninitialized_copy(where.m_ptr, m_last, where.m_ptr + count, m_alval);
        _Ufill(m_last, count - (m_last - where.m_ptr), tmp);
        m_last += count;
        sgRenderElement** end = m_last - count;
        for (sgRenderElement** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    } else {
        sgRenderElement** oldEnd = m_last;
        m_last = SGBgo_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        Dk_copy_backward_00171B63(where.m_ptr, oldEnd - count, oldEnd);
        sgRenderElement** end = where.m_ptr + count;
        for (sgRenderElement** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    }
}

// insert(where, value).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000004},ptr ret=ptr execute=0x0015E4FC stub=0x0016D798:{0}
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D00000C} poke=0x4F00010C:0x4D000020
PON_FUNC(0x0016D912) sgElementIter* sgElementVector::insert(sgElementIter* ret, sgElementIter where,
                                                          sgRenderElement* const& value) {
    u32 offset = size() == 0 ? 0 : where.m_ptr - m_first;
    _Insert_n(where, 1, value);
    ret->m_ptr = m_first + offset;
    return ret;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=ptr stub=0x00046D5B:{0x40100000}
PON_FUNC(0x0016D94F) sgBackgroundObject::sgBackgroundObject(s32 lodCount) {
    m_lods = NULL;
    m_lodCount = lodCount;
    m_masterID = 0;
    if (lodCount > 0) {
        m_lods = (sgBackgroundObject**)operator new(lodCount * sizeof(sgBackgroundObject*),
                                                    "Z:\\M3\\Code\\SG\\SG_SXBackgroundObject.cpp", 0x15E);
        for (s32 i = 0; i < lodCount; i++)
            m_lods[i] = NULL;
    }
}

// push_back(value).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x0015E4FC,0x00171A00 stub=0x00115E2E:{0x4D000010}
// PON_TEST: stub=0x0016D912:{0} poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D00000C}
// PON_TEST: poke=0x4F00010C:{0x4D00000C|0x4D000020}
PON_FUNC(0x0016D9C5) void sgElementVector::push_back(sgRenderElement* const& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        sgElementIter end = {m_last};
        sgElementIter ret;
        insert(&ret, end, value);
    }
}

// Reads a background object (in the resource block) and returns it.
// PON_TEST: args=ptr,ptr ret=ptr stub=0x0011818F:{0|1} stub=0x0016D3EB:{0|2} stub=0x001707ED:{0x100}
// PON_TEST: stub=0x00160896:{0x40300000} stub=0x0016AA57:{0|0x40300000|0x40300000} stub=0x0016D94F:this
PON_FUNC(0x0016DA05) sgBackgroundObject* sgBackgroundObject_Load(sfSerialiser* s, sgBackgroundObject* object) {
    u8 reading = s->IsReading();
    s->BeginBlock("BackgroundObject: ");
    s32 lodCount = reading ? 0 : object->GetLodCount();
    s->Serialise(&lodCount, "Lod Count");
    s32 written = 0;
    void* address = sgResourceBlock_Address(SG_ReserveBlock_001707ED(s, 0x60, &written));
    void* memory = SGBgo_PlacementNew_0016AA57(sizeof(sgBackgroundObject), address);
    object = memory != NULL ? new (memory) sgBackgroundObject(lodCount) : NULL;
    object->Serialise(s);
    s->EndBlock(NULL);
    return object;
}

// Reads (or writes) the elements: the vertex buffers (at most 0x80) and, per
// element, its material id, vertex buffer and index buffer, made an sgMesh in the
// resource block.
// "ser": three elements (sgMesh 0x40200000.., index buffers), two vertex buffers.
// PON_FIXTURE ser: poke=0x4F000108:0x40100000 poke=0x4F00010C:{0x40100000|0x40100008|0x4010000C}
// PON_FIXTURE ser: poke=0x40100000:0x40200000 poke=0x40100004:0x40210000 poke=0x40100008:0x40220000
// PON_FIXTURE ser: poke=0x40200018:7 poke=0x40210018:8 poke=0x40220018:9
// PON_TEST: conv=thiscall args=0x40500100 ret=void seeds=64 use=ser execute=0x0015E4FC stub=0x0011818F:{0|1}
// PON_TEST: out=0x001184D9:0:{0|1|2|3} stub=0x00170B47:{0x40300000|0x40310000} stub=0x00162F13:{0x40400000}
// PON_TEST: stub=0x00162D0C:{0|0x40410000} stub=0x001707ED:{0x200} stub=0x00160896:{0|0x40600000|0x40600000}
// PON_TEST: stub=0x00162EAC:this stub=0x0016D9C5:{0}
PON_FUNC(0x0016DAE6) void sgBackgroundObject::Serialise(sfSerialiser* s) {
    u8 reading = s->IsReading();
    s->BeginBlock("sgBackgroundObject");
    s32 elementCount = m_elements.size();
    s->Serialise(&elementCount, "Element Count: ");
    s->Serialise(&m_masterID, "MasterID: ");
    s32 bufferCount = 0;
    s->Serialise(&bufferCount, "VertexBuffer Count: ");
    SGBgoVertexBuffer* buffers[0x80];
    for (s32 i = 0; i < bufferCount; i++) {
        if (i >= 0x80)
            break;
        buffers[i] = NULL;
        buffers[i] = sgVertexBuffer_Serialise_00170B47(s, NULL);
    }
    for (s32 e = 0; e < elementCount; e++) {
        s32 materialID = reading ? 0 : ((SGBgoMesh*)m_elements.m_first[e])->m_materialID;
        s->Serialise(&materialID, "MaterialID: ");
        s32 bufferIndex = 0;
        s->Serialise(&bufferIndex, "VertexBufferIndex: ");
        SGBgoIndexBuffer* indices = SGBgo_IndexBufferSerialise_00162D0C(
            s, reading ? NULL : ((SGBgoMesh*)m_elements.m_first[e])->GetIndexBuffer());
        s32 written = 0;
        void* memory = sgResourceBlock_Address(SG_ReserveBlock_001707ED(s, 0x38, &written));
        SGBgoMesh* mesh = memory != NULL ? sgMesh_Construct_00162EAC(memory, buffers[bufferIndex], indices, NULL, NULL, NULL)
                                         : NULL;
        __asm__("" : "+r"(mesh));   // keeps MSVC's NULL test (clang would drop it for the store below)
        mesh->m_materialID = materialID;
        sgRenderElement* element = (sgRenderElement*)mesh;
        m_elements.push_back(element);
    }
    s->EndBlock(NULL);
}

// ---- building master objects from the level geometry ------------------------------------------------
// Makes the sgBackgroundObject of an object group (and of its lods): one vertex
// buffer (positions or packed positions, normals, packed normals, texture
// coordinates or packed ones, as the buffer's format has them) and one sgMesh per
// element, whose strips are joined into one strip (repeating the last index of a
// strip and the first of the next) in g_sgStripIndices. The index buffer comes from
// 0x000187A3, the folded `return 0` function, so an element with strips would use
// a NULL index buffer in this build.
// "grp": a group (0x40100000) of 3 vertices with two elements (one strip each) in
// the stream at 0x40200000; the vertex buffer (0x40300000, sgVertexBuffer_Xbox) locks
// give stride / data; the index buffer stub (0x40400000) has sgIndexBuffer_Xbox's vftable.
// PON_FIXTURE grp: poke=0x40100004:0x00315A42 poke=0x40100028:{0|3|3|3} poke=0x40100034:{0|1|1}
// PON_FIXTURE grp: poke=0x4010005C:{0|0|1} poke=0x40100088:0x40110000 poke=0x4010008C:0x40120000
// PON_FIXTURE grp: poke=0x40100090:0x40130000 poke=0x401000A0:0x40200000 poke=0x401000B0:0x40140000
// PON_FIXTURE grp: poke=0x401000B4:{0|1|2} poke=0x401000B8:0x40150000 poke=0x40150018:{0|1|2} poke=0x4015003C:1
// PON_FIXTURE grp: poke=0x40200000:0x00000001 poke=0x40200004:0x00020001 poke=0x40200008:0x00030001
// PON_FIXTURE grp: poke=0x4020000C:0x00050004 poke=0x40200010:0x00060001 poke=0x40200014:0x00080007
// PON_FIXTURE grp: poke=0x40200018:0x00090001 poke=0x4020001C:0x000B000A
// PON_FIXTURE grp: poke=0x40110000:0x3F800000 poke=0x40110004:0x40000000 poke=0x40110008:0xC0400000
// PON_FIXTURE grp: poke=0x40120000:0x3F000000 poke=0x40130000:0x3E800000 poke=0x40130004:0xBF800000
// PON_FIXTURE grp: stub=0x00170AC5:{0x40300000} poke=0x40300000:0x002AEA2C
// PON_FIXTURE grp: stub=0x00170C5B:{0|1} stub=0x00170CEF:{0|1} stub=0x00170D39:{0|1} stub=0x00170E61:{0|1}
// PON_FIXTURE grp: stub=0x00170FF3:{0|1} stub=0x0017103D:{0|1} out=0x00170C5B:0@0:{12|16} out=0x00170C5B:0@4:{0x40500000}
// PON_FIXTURE grp: out=0x00170CEF:0@0:{12} out=0x00170CEF:0@4:{0x40510000} out=0x00170D39:0@0:{4} out=0x00170D39:0@4:{0x40520000}
// PON_FIXTURE grp: out=0x00170E61:0@0:{8} out=0x00170E61:0@4:{0x40530000} out=0x00170FF3:0@0:{8} out=0x00170FF3:0@4:{0x40540000}
// PON_FIXTURE grp: out=0x0017103D:0@0:{4} out=0x0017103D:0@4:{0x40550000}
// PON_FIXTURE grp: stub=0x0017091C:{0x40560000} stub=0x00170940:{0x40570000} stub=0x00170861:{0x12345678}
// PON_FIXTURE grp: stub=0x000187A3:{0x40400000} poke=0x40400000:0x002AD9EC stub=0x00162E74:{0x40580000}
// PON_FIXTURE grp: stub=0x000A8DD9:{0x40600000} stub=0x00046D5B:{0|0x40700000|0x40700000} stub=0x0016D94F:this
// PON_FIXTURE grp: poke=0x40700014:0x40710000 stub=0x00162EAC:this
// The lod (a recursive call, which runs for real) is a group without vertices.
// PON_FIXTURE grp: poke=0x4014000C:0x40180000 poke=0x40180028:0
// PON_TEST: args=0x40100000,ptr ret=ptr seeds=128 use=grp
PON_FUNC(0x0016DC6F) sgBackgroundObject* sgProcessMasterObject(SGBgoGroup* group, SGBgoLibrary* library) {
    group->m_object = NULL;
    _stricmp(group->m_name, "B10_BB_StairR_");
    if (group->m_vertexCount == 0 || group->m_34 == 0)
        return NULL;
    RimTrace("sgProcessMasterObject() - Object:'%s', VertexCount: %d\n", group->m_name, group->m_vertexCount);
    s32 lodCount = 0;
    if (group->m_lodCount != 0)
        lodCount = group->m_lodCount;
    void* memory = operator new(sizeof(sgBackgroundObject), "Z:\\M3\\Code\\SG\\SG_SXBackgroundObject.cpp", 0x2B7);
    sgBackgroundObject* object = memory != NULL ? new (memory) sgBackgroundObject(lodCount) : NULL;
    SGBgo_Name_00023ECD(object, "sgBackgroundObject");
    SGBgoVertexBuffer* buffer = sgVertexBuffer_Create_00170AC5(group->m_vertexCount, 0x10045);
    SGBgoLock positions = {0, 0, 0, 0};
    SGBgoLock normals = {0, 0, 0, 0};
    SGBgoLock packedNormals = {0, 0, 0, 0};
    SGBgoLock texCoords = {0, 0, 0, 0};
    SGBgoLock packedPositions = {0, 0, 0, 0};
    SGBgoLock packedTexCoords = {0, 0, 0, 0};
    u8 hasPositions = buffer->LockPositions(&positions);
    u8 hasNormals = buffer->LockNormals(&normals);
    u8 hasPackedNormals = buffer->LockPackedNormals(&packedNormals);
    u8 hasTexCoords = buffer->LockTexCoords(&texCoords, 0);
    u8 hasPackedPositions = buffer->LockPackedPositions(&packedPositions);
    u8 hasPackedTexCoords = buffer->LockPackedTexCoords(&packedTexCoords, 0);
    if (hasPositions) {
        for (s32 i = 0; i < group->m_vertexCount; i++) {
            u32* src = (u32*)(group->m_positions + i * 3);
            u32* dst = (u32*)(positions.m_data + i * positions.m_stride);
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
    } else if (hasPackedPositions) {
        for (s32 i = 0; i < group->m_vertexCount; i++) {
            u8* dst = packedPositions.m_data + i * packedPositions.m_stride;
            SGBgoShort3 packed;
            SGBgoShort3* p = sgPackPosition_0017091C(&packed, group->m_positions + i * 3);
            *(u32*)dst = *(u32*)p;
            *(u16*)(dst + 4) = *(u16*)((u8*)p + 4);
        }
    }
    if (hasNormals) {
        for (s32 i = 0; i < group->m_vertexCount; i++) {
            u32* src = (u32*)(group->m_normals + i * 3);
            u32* dst = (u32*)(normals.m_data + i * normals.m_stride);
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
    }
    if (hasPackedNormals) {
        for (s32 i = 0; i < group->m_vertexCount; i++) {
            u32* dst = (u32*)(packedNormals.m_data + i * packedNormals.m_stride);
            *dst = sgNormal_Pack_00170861(group->m_normals + i * 3);
        }
    }
    if (hasTexCoords) {
        for (s32 i = 0; i < group->m_vertexCount; i++) {
            f32* src = group->m_texCoords + i * 2;
            f32* dst = (f32*)(texCoords.m_data + i * texCoords.m_stride);
            dst[0] = src[0];
            dst[1] = src[1];
        }
    }
    if (hasPackedTexCoords) {
        for (s32 i = 0; i < group->m_vertexCount; i++) {
            f32 uv[2];
            uv[0] = group->m_texCoords[i * 2];
            uv[1] = group->m_texCoords[i * 2 + 1];
            u32* dst = (u32*)(packedTexCoords.m_data + i * packedTexCoords.m_stride);
            SGBgoShort2 packed;
            *dst = *(u32*)sgPackTexCoord_00170940(&packed, uv);
        }
    }
    buffer->Unlock();
    u16* strip = group->m_strips;
    for (s32 e = 0; e < group->m_elementCount; e++) {
        SGBgoGroupElement* element = &group->m_elements[e];
        element->m_00 = 1;
        SX3Material* material = library->GetMaterial(element->m_materialIndex, 0);
        element->m_material = material;
        s32 count = 0;
        u16 last = 0;
        for (s32 n = 0; n < element->m_stripCount; n++) {
            s32 length = *strip + 2;
            strip++;
            if (n > 0) {
                u16 first = *strip;
                g_sgStripIndices[count] = last;
                g_sgStripIndices[count + 1] = last;
                g_sgStripIndices[count + 2] = first;
                g_sgStripIndices[count + 3] = first;
                count += 4;
            }
            u16* end = strip + length;
            last = end[-1];
            memcpy(&g_sgStripIndices[count], strip, length * 2);
            strip = end;
            count += length;
        }
        if (count == 0) {
            RimTrace("sgProcessMasterObject() - 0 vertices in strip\n");
            continue;
        }
        SGBgoIndexBuffer* indices = SGBgo_IndexBufferCreate_000187A3(count, 2);
        memcpy(indices->Lock(), g_sgStripIndices, count * 2);
        indices->Unlock();
        void* renderer = material->m_renderer;
        void* meshMemory = operator new(0x1C, "Z:\\M3\\Code\\SG\\SG_SXBackgroundObject.cpp", 0x394);
        sgRenderElement* mesh = meshMemory != NULL
                                    ? (sgRenderElement*)sgMesh_Construct_00162EAC(meshMemory, buffer, indices, renderer,
                                                                                  NULL, NULL)
                                    : NULL;
        object->m_elements.push_back(mesh);
    }
    group->m_object = object;
    if (lodCount > 0) {
        SGBgoGroupLod* lod = group->m_lods;
        for (s32 i = 0; i < lodCount; i++, lod++)
            object->m_lods[i] = sgProcessMasterObject(lod->m_group, library);
    }
    return object;
}

// Reads a cluster's background ("SG Geometry"): the instance headers and the master
// objects into the cluster's geometry pointers, after the vertex data record.
// PON_TEST: args=ptr,0x40100000,ptr ret=void seeds=64 stub=0x0011818F:{0|1} poke=0x4010BB84:{0|1|3|10000}
// PON_TEST: out=0x001184D9:0:{0|1|2|2000|10000} stub=0x0016D588:{0x40200000} stub=0x0016DA05:{0x40300000}
PON_FUNC(0x0016E162) void SG_LoadClusterBackground(sfSerialiser* s, SGBgoGeometryPointers* pointers, void* key) {
    u8 reading = s->IsReading();
    s32 none = 0;
    s32 masterCount = reading ? 0 : none;
    s->Serialise(&masterCount, "Master Count: ");
    s32 instanceCount = reading ? 0 : pointers->m_instanceCount;
    s->Serialise(&instanceCount, "Instance Count: ");
    pointers->m_masterCount = masterCount;
    pointers->m_instanceCount = instanceCount;
    if (masterCount >= 2000)
        SGBgo_Name_00023ECD("Not enough entries in the fixed cluster master array", NULL);
    if (instanceCount >= 10000)
        SGBgo_Name_00023ECD("Not enough entries in the fixed cluster instance array", NULL);
    sgSerialiseVertexData(s, pointers, key);
    s->BeginBlock("SG Geometry");
    for (s32 i = 0; i < instanceCount; i++) {
        pointers->m_instances[i] = sgObjectHeader_Load(s, NULL);
        pointers->m_instanceCount = instanceCount;
    }
    for (s32 i = 0; i < pointers->m_masterCount; i++) {
        pointers->m_masters[i] = sgBackgroundObject_Load(s, NULL);
        pointers->m_masterCount = masterCount;
    }
    s->EndBlock(NULL);
}

// Sets an object group of the level up (its master object, with the level's
// material library).
// PON_TEST: args=ptr,ptr,int ret=void stub=0x000A9260:{0x40100000} stub=0x0016DC6F:{0x40200000}
PON_FUNC(0x0016E2C3) void SG_SetupGroup(void* level, SGBgoGroup* group, s32 a3) {
    sgProcessMasterObject(group, SX3MaterialLibrary_Find_000A9260((u32)level));
}
