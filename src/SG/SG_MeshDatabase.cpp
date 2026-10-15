// SG_MeshDatabase.cpp - meshes (sgMesh), the mesh connectivity database
// (sgMeshDatabase), triangle stripping and the tangent-frame builder
// (Z:\M3\Code\SG\SG_MeshDatabase.cpp), 0x00162EAC-0x0016529B.
//
// Bounds (see docs/findings/SG_MeshDatabase.md): the __FILE__ is used by the
// tangent-frame builder (0x001645D1, lines 0x58A and 0x649), the last function
// before SG_MoviePlayer.cpp (0x0016529C). It starts after the index buffer code
// (SG_IndexBuffer.cpp) with sgMesh's constructor: sgMesh's functions are
// interleaved with the vector<u16> instances this file's stripper uses
// (0x00162F88-0x0016301E), so sgMesh and the database are one translation unit.
// .rdata 0x002ADA00-0x002ADAFF (the sgMesh and sgMeshDatabase vftables, the
// sgStripifyMesh messages, the __FILE__), .data 0x002E15D4-0x002E15E3 (the
// debug line switches), .bss 0x0032C5BC-0x0032C5C7. The functions are in link
// order.
#include "SG/SG_MeshDatabase.h"

#include <pon/crt.h>

#include "SG/SG_GraphicsDevice.h"
#include "SG/Stripper/Striper.h"
#include "unknown/MeshMender.h"
#include "unknown/RimTrace.h"

#define SG_MESHDATABASE_FILE "Z:\\M3\\Code\\SG\\SG_MeshDatabase.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B); MSVC 7.1 null-checks the result
// of every new-expression, `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();
void* operator new(unsigned int size);   // 0x00046D72 (SXAlloc.cpp)
void operator delete(void* p);           // 0x0004697B (SXAlloc.cpp)
extern "C" void* memmove(void* dest, const void* src, unsigned int count);

// `throw E(message)` as MSVC emits it (see SG_GraphicsDevice_Xbox.cpp).
template <class E>
__forceinline void sgMeshThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// =====================================================================================
// Externals
// =====================================================================================
PON_REF(0x001578F5, &suSharedObject_Release);

// The vertex buffer (SG_VertexBuffer.cpp).
PON_REF(0x00170C5B, &sgMeshVertexBuffer::LockPositions_00170C5B);
PON_REF(0x00170CA5, &sgMeshVertexBuffer::LockPositionsW_00170CA5);
PON_REF(0x00170CEF, &sgMeshVertexBuffer::LockNormals_00170CEF);
PON_REF(0x00170D39, &sgMeshVertexBuffer::LockPackedNormals_00170D39);
PON_REF(0x00170D83, &sgMeshVertexBuffer::LockFloat4_00170D83);
PON_REF(0x00170DCD, &sgMeshVertexBuffer::LockColours_00170DCD);
PON_REF(0x00170E61, &sgMeshVertexBuffer::LockTexCoords_00170E61);
PON_REF(0x00170ECE, &sgMeshVertexBuffer::LockWeights_00170ECE);
PON_REF(0x00170F29, &sgMeshVertexBuffer::LockFrame_00170F29);
PON_REF(0x00170F8E, &sgMeshVertexBuffer::LockPackedFrame_00170F8E);
// Packs a unit vector into 11:11:10 bits (cdecl).
u32 sgPackNormal_00170861(const Vec3* v);
PON_REF(0x00170861, &sgPackNormal_00170861);
// Unpacks one (a Vec3 returned by value: the hidden result pointer is explicit).
Vec3* sgUnpackNormal_001708AA(Vec3* ret, u32 packed);
PON_REF(0x001708AA, &sgUnpackNormal_001708AA);
// Creates a vertex buffer of `count` vertices of `format` (`new`, SG_VertexBuffer.cpp line 0x1A8).
sgMeshVertexBuffer* sgVertexBuffer_Create_00170AC5(s32 count, u32 format);
PON_REF(0x00170AC5, &sgVertexBuffer_Create_00170AC5);

// The index buffer factory of this build: the folded `return 0` stub 0x000187A3
// (cdecl (count, type)); its result is used without a NULL check.
sgIndexBuffer* sgIndexBuffer_Create_000187A3(s32 count, s32 type);
PON_REF(0x000187A3, &sgIndexBuffer_Create_000187A3);

// The mesh's folded getter (+0x0C; shared with sfFileDataBlock::Tell).
PON_REF(0x00117B81, &sgMesh::GetVertexBuffer);

// A 16-byte copy returning `this` (thiscall; another file's out-of-line copy).
struct sgMeshFloat4 {
    f32 v[4];
    sgMeshFloat4* Assign_00038C0C(const sgMeshFloat4* other);
};
PON_REF(0x00038C0C, &sgMeshFloat4::Assign_00038C0C);

// The folded empty function (a debug hook; called with the new mesh).
void sgMeshDebugHook_00023ECD(sgMesh* mesh);
PON_REF(0x00023ECD, &sgMeshDebugHook_00023ECD);

// Library instances shared with other files (identical-code folding).
PON_REF(0x0011608C, &sgU16Vector::_Tidy);
PON_REF(0x0011608C, &sgMeshEdgeVector::_Tidy);
PON_REF(0x0011608C, &sgMeshFaceVector::_Tidy);
PON_REF(0x0011608C, &MMVector<MMVertex>::_Tidy);
PON_REF(0x00150A26, &sgMeshEdgeVector::size);
PON_REF(0x00150A65, &sgMeshEdgeVector::capacity);
PON_REF(0x00163CE9, &sgMeshFaceVector::_Xlen);   // the edge vector's (identical code folded)
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);

// =====================================================================================
// Data
// =====================================================================================
// Debug lines of DrawNormals (all on in .data): binormal, tangent, their length, normal.
PON_DATA(0x002E15D4) s32 g_sgMeshDrawBinormals = 1;
PON_DATA(0x002E15D8) s32 g_sgMeshDrawTangents = 1;
PON_DATA(0x002E15DC) f32 g_sgMeshNormalLength = 20.0f;
PON_DATA(0x002E15E0) s32 g_sgMeshDrawNormalLines = 1;
// Draw switches (both off): draw the debug lines, skip the mesh itself.
PON_DATA(0x0032C5BC) s32 g_sgMeshDrawNormals;
PON_DATA(0x0032C5C0) s32 g_sgMeshSkipDraw;
// The tangent builder's flag: smaller crease angles (0.1 instead of 0.5) and
// "respect existing splits" (hypothesis: a debug option; off).
PON_DATA(0x0032C5C4) u8 g_sgMeshMendTight;

// =====================================================================================
// sgMesh
// =====================================================================================
// The vertex buffer's reference is taken without a NULL check, the others with one.
// PON_TEST: conv=thiscall args=0x40000100,{0|0x40100100},0x40200100,{0|0x40300100},int ret=ptr
// PON_TEST: poke=0x40000104:{0|1|5} poke=0x40100104:{0|2} poke=0x40300104:{0|7}
PON_FUNC(0x00162EAC) sgMesh::sgMesh(sgMeshVertexBuffer* vertices, sgIndexBuffer* indices, suSharedObject* material,
                                    suSharedObject* extra, u32* vertexMap)
    : sgRenderElement(material), m_vertexMap(vertexMap), m_vertices(vertices), m_extra(extra), m_indices(indices),
      m_18(0) {
    suSharedObject_AddRef(vertices);
    if (m_indices)
        suSharedObject_AddRef(m_indices);
    if (m_extra)
        suSharedObject_AddRef(m_extra);
}

// sgRenderElement's slot 2 (inline; emitted with sgMesh's vftable).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00162EFA) suSharedObject* sgRenderElement::GetMaterial() {
    return m_material;
}

// sgRenderElement's slot 3 (inline; no reference taken).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00162EFE) void sgRenderElement::SetMaterial(suSharedObject* material) {
    m_material = material;
}

// The vftable store, then ~sgRenderElement (a tail call).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00162F08) sgMesh::~sgMesh() {
    ;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00162F13) sgIndexBuffer* sgMesh::GetIndexBuffer() {
    return m_indices;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00162F17) u32* sgMesh::GetVertexMap() {
    return m_vertexMap;
}

// The old buffer is released through a real sgIndexBuffer_Xbox (Release stubbed).
// PON_TEST: conv=thiscall args={0|0x40000100} ret=void poke=0x4F000114:{0|0x41000000}
// PON_TEST: poke=0x41000000:0x002AD9EC poke=0x40000104:{0|3}
PON_FUNC(0x00162F1B) void sgMesh::SetIndexBuffer(sgIndexBuffer* indices) {
    if (m_indices)
        suSharedObject_Release(m_indices);
    m_indices = indices;
    if (indices)
        suSharedObject_AddRef(indices);
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void poke=0x4F000110:{0|0x41000000}
// PON_TEST: poke=0x41000000:0x002AD9EC poke=0x40000104:{0|3}
PON_FUNC(0x00162F3C) void sgMesh::SetExtra(suSharedObject* extra) {
    if (m_extra)
        suSharedObject_Release(m_extra);
    m_extra = extra;
    if (extra)
        suSharedObject_AddRef(extra);
}

// The implicit assignment, out of line.
// PON_TEST: conv=thiscall args=ptr ret=ptr
// PON_TEST: poke=0x40000100:1 poke=0x40000104:2 poke=0x40000108:3 poke=0x4000010C:4 poke=0x40000110:5 poke=0x40000114:6
PON_FUNC(0x00162F5D) sgMeshLineVertex& sgMeshLineVertex::operator=(const sgMeshLineVertex& other) {
    x = other.x;
    y = other.y;
    z = other.z;
    colour = other.colour;
    u = other.u;
    v = other.v;
    return *this;
}

// ---- vector<u16> algorithms (memmove is transparent: it runs in both builds) --------
// PON_TEST: args=0x40000100,{0x40000100|0x40000102|0x40000110},0x40100120,int ret=ptr
PON_FUNC(0x00162F88) u16* sgU16_Copy_backward_opt(const u16* first, const u16* last, u16* dest, DkNonscalarPtrTag) {
    s32 count = last - first;
    return (u16*)memmove(dest - count, first, count * sizeof(u16));
}

// PON_TEST: args=0x40000100,{0|1|2|7},0x40100100 ret=void poke=0x40100100:{0x1234|0xFFFF8001}
PON_FUNC(0x00162FA9) void sgU16_fill_n(u16* first, u32 count, const u16& value) {
    for (; count != 0; --count, ++first)
        *first = value;
}

// PON_TEST: args=0x40000100,{0x40000100|0x40000102|0x40000110},0x40100100,ptr,int ret=ptr
PON_FUNC(0x00162FC5) u16* sgU16_Uninit_copy(const u16* first, const u16* last, u16* dest, DkAllocator& al,
                                            DkNonscalarPtrTag) {
    u32 count = last - first;
    return (u16*)memmove(dest, first, count * sizeof(u16)) + count;
}

// 0x00162FE8: sgMesh's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_MeshDatabase.tsv).

// PON_TEST: args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x00163004) u16* sgU16_copy_backward(const u16* first, const u16* last, u16* dest) {
    return sgU16_Copy_backward_opt(first, last, dest, DkNonscalarPtrTag());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
PON_FUNC(0x0016301E) u16* sgU16_Uninitialized_copy(const u16* first, const u16* last, u16* dest, DkAllocator& al) {
    return sgU16_Uninit_copy(first, last, dest, al, DkNonscalarPtrTag());
}

// A vertex of a debug line: position, colour and the two texture coordinates.
static inline void sgMeshLineVertex_Set(sgMeshLineVertex* v, f32 x, f32 y, f32 z, u32 colour, f32 s, f32 t) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->colour = colour;
    v->u = s;
    v->v = t;
}

// Debug lines from every vertex along its normal (red), tangent (green) and
// binormal (blue), when the buffer has packed tangent frames.
// The buffer is a real object with poked lock results (the lock stubs fill
// the locks: stride, data); the device is the real one, whose DrawPrimitiveUP
// reads its arguments; the line pair handed to it is compared.
// PON_FIXTURE dn: conv=thiscall ret=void poke=0x4F00010C:0x40000000 poke=0x40000008:{0|1|2}
// PON_FIXTURE dn: poke=0x40000010:{0x60000|0x20000|0x40000|0xFFFFFFFF}
// PON_FIXTURE dn: out=0x00170C5B:0@0:12 out=0x00170C5B:0@4:0x41000000 stub=0x00170C5B:{0|1}
// PON_FIXTURE dn: out=0x00170CA5:0@0:16 out=0x00170CA5:0@4:0x41100000
// PON_FIXTURE dn: out=0x00170D39:0@0:4 out=0x00170D39:0@4:0x41200000
// PON_FIXTURE dn: out=0x00170F8E:0@0:4 out=0x00170F8E:0@4:{0x41300000|0x41400000}
// PON_FIXTURE dn: poke=0x41000000:float poke=0x41000004:float poke=0x41000008:float poke=0x41000010:float
// PON_FIXTURE dn: poke=0x41100000:float poke=0x41100004:float poke=0x41100008:float poke=0x41100014:float
// PON_FIXTURE dn: out=0x001708AA:0@0:float out=0x001708AA:0@4:float out=0x001708AA:0@8:float
// PON_FIXTURE dn: poke=0x003282D8:0x4E000000 poke=0x4E000000:0x002AD89C deref=0x00161E8A:1:48 execute=0x00162F5D
// PON_TEST: use=dn poke=0x002E15E0:{1|0|1} poke=0x002E15D8:{1|1|0} poke=0x002E15D4:{1|0|1|1}
// PON_TEST: poke=0x002E15DC:float seeds=128
PON_FUNC(0x0016303B) void sgMesh::DrawNormals() {
    u32 format = m_vertices->m_format;
    if (!(format & 0x20000) || !(format & 0x40000))
        return;
    sgVertexLock normals;
    sgVertexLock tangents;
    sgVertexLock binormals;
    sgVertexLock positions;
    u8 hasPositions = m_vertices->LockPositions_00170C5B(&positions);
    sgVertexLock positionsW;
    m_vertices->LockPositionsW_00170CA5(&positionsW);
    m_vertices->LockPackedNormals_00170D39(&normals);
    m_vertices->LockPackedFrame_00170F8E(&tangents, 0);
    m_vertices->LockPackedFrame_00170F8E(&binormals, 1);
    sgMeshLineVertex line[2];
    for (int k = 0; k < 2; k++)
        sgMeshLineVertex_Set(&line[k], 0.0f, 0.0f, 0.0f, 0xFFFFFFFF, 0.0f, 0.0f);
    for (u32 i = 0; i < (u32)m_vertices->m_count; i++) {
        const f32* p = hasPositions ? (const f32*)(positions.data + i * positions.stride)
                                    : (const f32*)(positionsW.data + i * positionsW.stride);
        f32 px = p[0];
        f32 py = p[1];
        f32 pz = p[2];
        Vec3 tmp;
        sgUnpackNormal_001708AA(&tmp, *(u32*)(normals.data + i * normals.stride));
        f32 nx = tmp.x, ny = tmp.y, nz = tmp.z;
        sgUnpackNormal_001708AA(&tmp, *(u32*)(tangents.data + i * tangents.stride));
        f32 tx = tmp.x, ty = tmp.y, tz = tmp.z;
        sgUnpackNormal_001708AA(&tmp, *(u32*)(binormals.data + i * binormals.stride));
        f32 bx = tmp.x, by = tmp.y, bz = tmp.z;
        if (g_sgMeshDrawNormalLines) {
            sgMeshLineVertex a, b;
            sgMeshLineVertex_Set(&a, px, py, pz, 0xFFFF0000, 0.0f, 1.0f);
            line[0] = a;
            f32 s = g_sgMeshNormalLength;
            sgMeshLineVertex_Set(&b, nx * s + px, ny * s + py, nz * s + pz, 0xFFFF0000, 1.0f, 0.0f);
            line[1] = b;
            sgGraphicsDevice::s_instance->DrawPrimitiveUP(3, line, 2, 0);
        }
        if (g_sgMeshDrawTangents) {
            sgMeshLineVertex a, b;
            sgMeshLineVertex_Set(&a, px, py, pz, 0xFF00FF00, 0.0f, 1.0f);
            line[0] = a;
            f32 s = g_sgMeshNormalLength;
            sgMeshLineVertex_Set(&b, tx * s + px, ty * s + py, tz * s + pz, 0xFF00FF00, 1.0f, 0.0f);
            line[1] = b;
            sgGraphicsDevice::s_instance->DrawPrimitiveUP(3, line, 2, 0);
        }
        if (g_sgMeshDrawBinormals) {
            sgMeshLineVertex a, b;
            sgMeshLineVertex_Set(&a, px, py, pz, 0xFF0000FF, 0.0f, 1.0f);
            line[0] = a;
            f32 s = g_sgMeshNormalLength;
            sgMeshLineVertex_Set(&b, bx * s + px, by * s + py, bz * s + pz, 0xFF0000FF, 1.0f, 0.0f);
            line[1] = b;
            sgGraphicsDevice::s_instance->DrawPrimitiveUP(3, line, 2, 0);
        }
    }
}

// Slot 1: the debug lines, then the mesh (indexed when it has indices, else a strip).
// The device is the real one: both draw slots read their arguments.
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x4E000000 poke=0x4E000000:0x002AD89C
// PON_TEST: poke=0x0032C5BC:{0|0|1} poke=0x0032C5C0:{0|1|0|0} poke=0x4F000114:{0|0x40000000}
PON_FUNC(0x001634DC) void sgMesh::Draw() {
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    if (g_sgMeshDrawNormals)
        DrawNormals();
    if (!g_sgMeshSkipDraw) {
        if (m_indices)
            device->DrawIndexedPrimitive((sgVertexBuffer*)m_vertices, m_indices, 0, 0);
        else
            device->DrawPrimitive(2, (sgVertexBuffer*)m_vertices, 0, 0);
    }
}

// =====================================================================================
// vector<u16> (the stripper's index lists)
// =====================================================================================
// PON_TEST: conv=thiscall args=0x40000100,{0|1|3},ptr ret=ptr
PON_FUNC(0x00163528) u16* sgU16Vector::_Ufill(u16* ptr, u32 count, const u16& value) {
    sgU16_fill_n(ptr, count, value);
    return ptr + count;
}

// vector<T>::_Xlen(): throws length_error("vector<T> too long"); _CxxThrowException
// never returns (config/noreturn.tsv), the `int3` after it cannot run.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00163548) void sgU16Vector::_Xlen() const {
    sgMeshThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

// vector<u16>::_Insert_n(where, count, value): no EH frame (the u16 copies cannot throw).
// The copy and fill helpers are stubbed (their calls compared): with the
// independent pokes some vectors are inconsistent (first NULL, last not), and
// executed copies of such ranges would run for gigabytes. `where` <= `last`
// always (the inline fill loops are bounded). The capacity overflow to 0
// (0x00163600) needs a "negative" size and capacity (first 0x90000000): the
// capacity is a signed shift of the byte distance, never above 0x3FFFFFFF for
// a valid vector.
// PON_FIXTURE in: conv=thiscall ret=void seeds=512 stub=0x00046D72:0x4C000000
// PON_FIXTURE in: poke=0x4F000104:{0|0x0FFFFFF0|0x90000000} poke=0x4F000108:{0x0FFFFFF4|0x10000000}
// PON_FIXTURE in: poke=0x4F00010C:{0x0FFFFFF8|0x10000010|0x10000004}
// PON_FIXTURE in: poke=0x0FFFFFF0:0x22221111 poke=0x0FFFFFF4:0x44443333 poke=0x40000100:0x5555
// PON_TEST: use=in args={0x0FFFFFF0|0x0FFFFFF2},{0|1|2|3|0x3FFFFFFF|0x7FFFFFFF|0xFFFFFFF0},0x40000100
PON_FUNC(0x00163588) void sgU16Vector::_Insert_n(u16* where, u32 count, const u16& value) {
    u16 tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        u16* newVec = (u16*)::operator new(cap * sizeof(u16));
        u16* ptr = sgU16_Uninitialized_copy(m_first, where, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        sgU16_Uninitialized_copy(where, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where) < count) {
        sgU16_Uninitialized_copy(where, m_last, where + count, m_alval);
        _Ufill(m_last, count - (m_last - where), tmp);
        m_last += count;
        u16* end = m_last - count;
        for (u16* p = where; p != end; ++p)
            *p = tmp;
    } else {
        u16* oldEnd = m_last;
        m_last = sgU16_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        sgU16_copy_backward(where, oldEnd - count, oldEnd);
        u16* end = where + count;
        for (u16* p = where; p != end; ++p)
            *p = tmp;
    }
}

// vector<u16>::insert(where, value).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000002|0x4D000010},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000002} poke=0x4F000108:{0x4D000000|0x4D000004}
PON_FUNC(0x00163733) u16** sgU16Vector::insert(u16** ret, u16* where, const u16& value) {
    u32 off = size() == 0 ? 0 : where - m_first;
    _Insert_n(where, 1, value);
    *ret = m_first + off;
    return ret;
}

// vector<u16>::push_back.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 execute=0x00163528,0x00162FA9
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000002|0x4D000004}
// PON_TEST: poke=0x4F00010C:{0x4D000002|0x4D000004|0x4D000010} poke=0x40000100:{0x1234|0xFFFF5678}
PON_FUNC(0x00163779) void sgU16Vector::push_back(const u16& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        u16* ignored;
        insert(&ignored, m_last, value);
    }
}

// =====================================================================================
// A vector comparison and the face constructor
// =====================================================================================
// Whether two vectors are equal within `tolerance` per component (x87: each
// difference in double precision, as MSVC computes a float difference that it
// passes to fabs). A member of the vector class in the original (thiscall);
// written as a free function (Vec3 is a shared header).
// Every component is poked (no NaN: fabs is executed for real).
// PON_TEST: conv=thiscall args=0x40000100,float ret=bool poke=0x4F000100:float poke=0x4F000104:float
// PON_TEST: poke=0x4F000108:float poke=0x40000100:{0|0x3F800000|0x3F800001} poke=0x40000104:float
// PON_TEST: poke=0x40000108:{0|0x3A83126F|0xBF000000}
PON_FUNC(0x001637CB) u8 __thiscall sgVec3_NearlyEquals(const Vec3* self, const Vec3& other, f32 tolerance) {
    if (fabs((double)self->x - (double)other.x) > tolerance)
        return 0;
    if (fabs((double)self->y - (double)other.y) > tolerance)
        return 0;
    if (fabs((double)self->z - (double)other.z) > tolerance)
        return 0;
    return 1;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00163836) sgMeshFace::sgMeshFace() {
    for (int i = 0; i < 3; i++) {
        edges[i] = 0;
        v[i] = 0;
    }
}

// =====================================================================================
// sgMeshDatabase
// =====================================================================================
// Slot 1: adds the triangles of a mesh's index buffer by its primitive type
// (0 fan, 1 list, 2 strip). The database and the buffer are real objects
// (sgMeshDatabase's vftable: the add slots read their arguments).
// PON_TEST: conv=thiscall args=0x40000100 ret=void poke=0x4F000100:0x002ADA1C stub=0x00162F13:0x41000000
// PON_TEST: poke=0x41000000:0x002AD9EC poke=0x4100000C:{0|1|2|3} poke=0x41000008:{0|6|7}
// PON_TEST: stub=0x00162E74:0x42000000 stub=0x00117B81:0x43000000 poke=0x43000008:{0|9}
PON_FUNC(0x0016384F) void sgMeshDatabase::AddMesh(sgMesh* mesh) {
    sgIndexBuffer* buffer = mesh->GetIndexBuffer();
    s32 type = buffer->m_type;
    u16* indices = buffer->Lock();
    s32 count = buffer->m_count;
    s32 vertexCount = mesh->GetVertexBuffer()->m_count;
    switch (type) {
    case 0:
        AddTriangleFan(indices, count, vertexCount);
        break;
    case 1:
        AddTriangleList(indices, count, vertexCount);
        break;
    case 2:
        AddTriangleStrip(indices, count, vertexCount);
        break;
    }
    buffer->Unlock();
}

// Slot 4: one triangle per three indices (the original's trip count is
// (count - 1) / 3 + 1, unsigned, for count > 0). AddTriangle (slot 5) is the
// real one, stubbed: it reads its three words.
// PON_TEST: conv=thiscall args=0x40000100,{0|-1|1|3|5|6|7},int ret=void poke=0x4F000100:0x002ADA1C
// PON_TEST: poke=0x40000100:0x00020001 poke=0x40000104:0x00040003 poke=0x40000108:0x00060005
PON_FUNC(0x001638C5) void sgMeshDatabase::AddTriangleList(const u16* indices, s32 count, s32 vertexCount) {
    if (count > 0) {
        for (u32 n = (u32)(count - 1) / 3 + 1; n != 0; n--, indices += 3)
            AddTriangle(indices[0], indices[1], indices[2]);
    }
}

// Slot 2: a fan around the first index.
// PON_TEST: conv=thiscall args=0x40000100,{0|-1|2|3|5},int ret=void poke=0x4F000100:0x002ADA1C
// PON_TEST: poke=0x40000100:0x00020001 poke=0x40000104:0x00040003 poke=0x40000108:0x00060005
PON_FUNC(0x0016390B) void sgMeshDatabase::AddTriangleFan(const u16* indices, s32 count, s32 vertexCount) {
    for (s32 i = 0; i < count - 2; i++)
        AddTriangle(indices[0], indices[i + 1], indices[i + 2]);
}

// Slot 3: a strip; the winding flips after every triangle added (a rejected,
// degenerate one resets it).
// PON_TEST: conv=thiscall args=0x40000100,{0|-1|3|4|6},int ret=void poke=0x4F000100:0x002ADA1C
// PON_TEST: poke=0x40000100:0x00020001 poke=0x40000104:0x00040003 poke=0x40000108:0x00060005
// PON_TEST: stub=0x00164280:{0|1|1|0x100}
PON_FUNC(0x0016394E) void sgMeshDatabase::AddTriangleStrip(const u16* indices, s32 count, s32 vertexCount) {
    u8 flip = 0;
    for (s32 i = 0; i < count - 2; i++) {
        u8 added;
        if (flip)
            added = AddTriangle(indices[i], indices[i + 2], indices[i + 1]);
        else
            added = AddTriangle(indices[i], indices[i + 1], indices[i + 2]);
        flip = added ? !flip : 0;
    }
}

// ---- vector<sgMeshFace> sizes and vector<u16>::empty ----------------------------------
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000014|0x4D0000C8}
PON_FUNC(0x001639B0) u32 sgMeshFaceVector::size() const {
    return m_first == 0 ? 0 : m_last - m_first;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000002|0x4D000010}
PON_FUNC(0x001639C6) u8 sgU16Vector::empty() const {
    return size() == 0;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x4D000000} poke=0x4F00010C:{0x4D000000|0x4D000014|0x4D0000C8}
PON_FUNC(0x001639E2) u32 sgMeshFaceVector::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// ---- the edge and face algorithms -----------------------------------------------------------
// PON_TEST: args=0x40000100,{0x40000100|0x40000110|0x40000130},0x40100100 ret=void
// PON_TEST: poke=0x40100100:1 poke=0x40100104:2 poke=0x40100108:3 poke=0x4010010C:4
PON_FUNC(0x001639F8) void sgMeshEdge_fill(sgMeshEdge* first, sgMeshEdge* last, const sgMeshEdge& value) {
    for (; first != last; ++first)
        *first = value;
}

// PON_TEST: args=0x40000100,{0x40000100|0x40000114|0x4000013C},0x40100100 ret=void
// PON_TEST: poke=0x40100100:1 poke=0x40100104:2 poke=0x40100108:3 poke=0x4010010C:4 poke=0x40100110:5
PON_FUNC(0x00163A1A) void sgMeshFace_fill(sgMeshFace* first, sgMeshFace* last, const sgMeshFace& value) {
    for (; first != last; ++first)
        *first = value;
}

// PON_TEST: args=0x40000100,{0x40000100|0x40000110|0x40000130},0x40100140,int ret=ptr
// PON_TEST: poke=0x40000100:1 poke=0x40000104:2 poke=0x40000110:3 poke=0x40000124:4
PON_FUNC(0x00163A3D) sgMeshEdge* sgMeshEdge_Copy_backward_opt(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest,
                                                             DkNonscalarPtrTag) {
    while (first != last)
        *--dest = *--last;
    return dest;
}

// PON_TEST: args=0x40000100,{0x40000100|0x40000114|0x4000013C},0x40100140,int ret=ptr
// PON_TEST: poke=0x40000100:1 poke=0x40000104:2 poke=0x40000114:3 poke=0x40000128:4
PON_FUNC(0x00163A66) sgMeshFace* sgMeshFace_Copy_backward_opt(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest,
                                                             DkNonscalarPtrTag) {
    while (first != last)
        *--dest = *--last;
    return dest;
}

// The allocator's construct (placement new: null-checked).
// PON_TEST: args={0|0x40000100},0x40100100 ret=void poke=0x40100100:1 poke=0x40100104:2 poke=0x4010010C:3
PON_FUNC(0x00163A90) void sgMeshEdge_Construct(sgMeshEdge* ptr, const sgMeshEdge& value) {
    if (ptr != NULL)
        *ptr = value;
}

// PON_TEST: args={0|0x40000100},0x40100100 ret=void poke=0x40100100:1 poke=0x40100104:2 poke=0x40100110:3
PON_FUNC(0x00163AA5) void sgMeshFace_Construct(sgMeshFace* ptr, const sgMeshFace& value) {
    if (ptr != NULL)
        *ptr = value;
}

// PON_TEST: args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x00163ACB) sgMeshEdge* sgMeshEdge_copy_backward(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest) {
    return sgMeshEdge_Copy_backward_opt(first, last, dest, DkNonscalarPtrTag());
}

// PON_TEST: args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x00163AE5) sgMeshFace* sgMeshFace_copy_backward(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest) {
    return sgMeshFace_Copy_backward_opt(first, last, dest, DkNonscalarPtrTag());
}

// The construct calls are compared (stubbed; they read both words).
// PON_TEST: args=0x40000100,{0x40000100|0x40000110|0x40000130},0x40100100,ptr,int ret=ptr
PON_FUNC(0x00163AFF) sgMeshEdge* sgMeshEdge_Uninit_copy(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest,
                                                       DkAllocator& al, DkNonscalarPtrTag) {
    for (; first != last; ++dest, ++first)
        sgMeshEdge_Construct(dest, *first);
    return dest;
}

// PON_TEST: args=0x40000100,{0x40000100|0x40000114|0x4000013C},0x40100100,ptr,int ret=ptr
PON_FUNC(0x00163B25) sgMeshFace* sgMeshFace_Uninit_copy(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest,
                                                       DkAllocator& al, DkNonscalarPtrTag) {
    for (; first != last; ++dest, ++first)
        sgMeshFace_Construct(dest, *first);
    return dest;
}

// PON_TEST: args=0x40000100,{0|1|3},0x40100100,ptr,int ret=void
PON_FUNC(0x00163B4B) void sgMeshEdge_Uninit_fill_n(sgMeshEdge* first, u32 count, const sgMeshEdge& value,
                                                   DkAllocator& al, DkNonscalarPtrTag) {
    for (; count != 0; --count, ++first)
        sgMeshEdge_Construct(first, value);
}

// PON_TEST: args=0x40000100,{0|1|3},0x40100100,ptr,int ret=void
PON_FUNC(0x00163B6D) void sgMeshFace_Uninit_fill_n(sgMeshFace* first, u32 count, const sgMeshFace& value,
                                                   DkAllocator& al, DkNonscalarPtrTag) {
    for (; count != 0; --count, ++first)
        sgMeshFace_Construct(first, value);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
PON_FUNC(0x00163B8F) sgMeshEdge* sgMeshEdge_Uninitialized_copy(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest,
                                                              DkAllocator& al) {
    return sgMeshEdge_Uninit_copy(first, last, dest, al, DkNonscalarPtrTag());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
PON_FUNC(0x00163BAC) sgMeshFace* sgMeshFace_Uninitialized_copy(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest,
                                                              DkAllocator& al) {
    return sgMeshFace_Uninit_copy(first, last, dest, al, DkNonscalarPtrTag());
}

// PON_TEST: args=ptr,int,ptr,ptr ret=void
PON_FUNC(0x00163BC9) void sgMeshEdge_Uninitialized_fill_n(sgMeshEdge* first, u32 count, const sgMeshEdge& value,
                                                          DkAllocator& al) {
    sgMeshEdge_Uninit_fill_n(first, count, value, al, DkNonscalarPtrTag());
}

// PON_TEST: args=ptr,int,ptr,ptr ret=void
PON_FUNC(0x00163BE6) void sgMeshFace_Uninitialized_fill_n(sgMeshFace* first, u32 count, const sgMeshFace& value,
                                                          DkAllocator& al) {
    sgMeshFace_Uninit_fill_n(first, count, value, al, DkNonscalarPtrTag());
}

// ---- sgMeshDatabase: edges and faces -----------------------------------------------------------
// Slot 10.
// PON_TEST: conv=thiscall args={0|1|7|-1} ret=ptr
PON_FUNC(0x00163C03) sgMeshEdge* sgMeshDatabase::GetEdge(s32 index) {
    return &m_edges.m_first[index];
}

// Records `face` on the edge (a, b) (found or added through slot 8), at most twice.
// The database is a real one (slot 8 stubbed: the edge index).
// PON_TEST: conv=thiscall args=int,int,int ret=int poke=0x4F000100:0x002ADA1C poke=0x4F000108:0x4D000000
// PON_TEST: stub=0x00164222:{0|1|3} poke=0x4D00000C:{0|1|2|3} poke=0x4D00001C:{0|1|2} poke=0x4D00003C:{1|2}
PON_FUNC(0x00163C10) s32 sgMeshDatabase::AddEdgeFace(u16 a, u16 b, s32 face) {
    s32 index = FindOrAddEdge(a, b);
    sgMeshEdge* edge = &m_edges.m_first[index];
    if (edge->faceCount < 2) {
        edge->faces[edge->faceCount] = face;
        m_edges.m_first[index].faceCount++;
    }
    return index;
}

// Slot 7.
// PON_TEST: conv=thiscall args={0|1|7|-1} ret=ptr
PON_FUNC(0x00163C4A) sgMeshFace* sgMeshDatabase::GetFace(s32 index) {
    return &m_faces.m_first[index];
}

// The edge between a and b (either order), or -1. The count comes from slot 9 (stubbed).
// PON_TEST: conv=thiscall args={1|2|0x10002},{2|1|3|0x50001} ret=int poke=0x4F000100:0x002ADA1C
// PON_TEST: poke=0x4F000108:0x4D000000 stub=0x00163ABB:{0|1|3|-1} poke=0x4D000000:{0x00020001|0x00010002}
// PON_TEST: poke=0x4D000010:{0x00030001|0x00010003|0x00020001} poke=0x4D000020:{0x00020001|0x00030002}
PON_FUNC(0x00163C5A) s32 sgMeshDatabase::FindEdge(u16 a, u16 b) {
    s32 count = GetEdgeCount();
    sgMeshEdge* edge = m_edges.m_first;
    for (s32 i = 0; i < count; i++, edge++) {
        if ((a == edge->v0 && b == edge->v1) || (b == edge->v0 && a == edge->v1))
            return i;
    }
    return -1;
}

// vector<sgMeshEdge>::_Ufill / vector<sgMeshFace>::_Ufill.
// PON_TEST: conv=thiscall args=0x40000100,{0|1|3},ptr ret=ptr
PON_FUNC(0x00163CA3) sgMeshEdge* sgMeshEdgeVector::_Ufill(sgMeshEdge* ptr, u32 count, const sgMeshEdge& value) {
    sgMeshEdge_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// PON_TEST: conv=thiscall args=0x40000100,{0|1|3},ptr ret=ptr
PON_FUNC(0x00163CC5) sgMeshFace* sgMeshFaceVector::_Ufill(sgMeshFace* ptr, u32 count, const sgMeshFace& value) {
    sgMeshFace_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// vector<T>::_Xlen() of the edge vector, also called by the face vector's
// _Insert_n (identical code folded).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00163CE9) void sgMeshEdgeVector::_Xlen() const {
    sgMeshThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

// The vftable store, then the two vectors (faces first, a tail call for the edges).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00163D29) sgMeshDatabase::~sgMeshDatabase() {
    ;
}

// vector<sgMeshEdge>::_Insert_n(where, count, value). Its catch block
// (0x00163E4C: frees the new array, rethrows) is EH code, not a function
// (config/not_functions.d, function_overrides.d). size() and capacity() are the
// folded out-of-line instances, stubbed with values per call (0x0B000000 reaches
// the capacity overflow to 0).
// PON_FIXTURE ie: conv=thiscall ret=void seeds=512 stub=0x00046D72:0x4C000000
// PON_FIXTURE ie: stub=0x00150A26:{0|1|3|0x0B000000} stub=0x00150A65:{0|2|8|0x0B000000}
// PON_FIXTURE ie: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000010|0x4D000030}
// PON_FIXTURE ie: poke=0x4F00010C:{0x4D000020|0x4D000040|0x4D000100}
// PON_TEST: use=ie args={0x4D000000|0x4D000010},{0|1|2|3|0x0FFFFFFF|0xFFFFFFF0},ptr
PON_FUNC(0x00163D43) void sgMeshEdgeVector::_Insert_n(sgMeshEdge* where, u32 count, const sgMeshEdge& value) {
    sgMeshEdge tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        sgMeshEdge* newVec = (sgMeshEdge*)::operator new(cap * sizeof(sgMeshEdge));
        // try: (catch block 0x00163E4C frees newVec and rethrows)
        sgMeshEdge* ptr = sgMeshEdge_Uninitialized_copy(m_first, where, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        sgMeshEdge_Uninitialized_copy(where, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where) < count) {
        sgMeshEdge_Uninitialized_copy(where, m_last, where + count, m_alval);
        _Ufill(m_last, count - (m_last - where), tmp);
        m_last += count;
        sgMeshEdge_fill(where, m_last - count, tmp);
    } else {
        sgMeshEdge* oldEnd = m_last;
        m_last = sgMeshEdge_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        sgMeshEdge_copy_backward(where, oldEnd - count, oldEnd);
        sgMeshEdge_fill(where, where + count, tmp);
    }
}

// vector<sgMeshFace>::_Insert_n (catch block 0x00164010).
// PON_FIXTURE if: conv=thiscall ret=void seeds=512 stub=0x00046D72:0x4C000000
// PON_FIXTURE if: stub=0x001639B0:{0|1|3|0x0B000000} stub=0x001639E2:{0|2|8|0x0B000000}
// PON_FIXTURE if: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000014|0x4D00003C}
// PON_FIXTURE if: poke=0x4F00010C:{0x4D000028|0x4D000050|0x4D000140}
// PON_TEST: use=if args={0x4D000000|0x4D000014},{0|1|2|3|0x0CCCCCCC|0xFFFFFFF0},ptr
PON_FUNC(0x00163F01) void sgMeshFaceVector::_Insert_n(sgMeshFace* where, u32 count, const sgMeshFace& value) {
    sgMeshFace tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        sgMeshFace* newVec = (sgMeshFace*)::operator new(cap * sizeof(sgMeshFace));
        // try: (catch block 0x00164010 frees newVec and rethrows)
        sgMeshFace* ptr = sgMeshFace_Uninitialized_copy(m_first, where, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        sgMeshFace_Uninitialized_copy(where, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where) < count) {
        sgMeshFace_Uninitialized_copy(where, m_last, where + count, m_alval);
        _Ufill(m_last, count - (m_last - where), tmp);
        m_last += count;
        sgMeshFace_fill(where, m_last - count, tmp);
    } else {
        sgMeshFace* oldEnd = m_last;
        m_last = sgMeshFace_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        sgMeshFace_copy_backward(where, oldEnd - count, oldEnd);
        sgMeshFace_fill(where, where + count, tmp);
    }
}

// 0x001640D0: sgMeshDatabase's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_MeshDatabase.tsv).

// vector<sgMeshEdge>::insert(where, value).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000010|0x4D000040},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000010} stub=0x00150A26:{0|1|3}
PON_FUNC(0x001640EC) sgMeshEdge** sgMeshEdgeVector::insert(sgMeshEdge** ret, sgMeshEdge* where,
                                                          const sgMeshEdge& value) {
    u32 off = size() == 0 ? 0 : where - m_first;
    _Insert_n(where, 1, value);
    *ret = m_first + off;
    return ret;
}

// vector<sgMeshFace>::insert(where, value) (the vector is valid: `where` and `first`
// are face-aligned, the distance an exact multiple of 20 as pointer subtraction needs).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000014|0x4D000050},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0x4D000000|0x4D000014} stub=0x001639B0:{0|1|3}
PON_FUNC(0x00164129) sgMeshFace** sgMeshFaceVector::insert(sgMeshFace** ret, sgMeshFace* where,
                                                          const sgMeshFace& value) {
    u32 off = size() == 0 ? 0 : where - m_first;
    _Insert_n(where, 1, value);
    *ret = m_first + off;
    return ret;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0016416E) sgMeshDatabase::sgMeshDatabase() {}

// vector<sgMeshEdge>::push_back.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x00150A26:{0|1|2} stub=0x00150A65:{0|2|3}
PON_FUNC(0x001641A2) void sgMeshEdgeVector::push_back(const sgMeshEdge& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        sgMeshEdge* ignored;
        insert(&ignored, m_last, value);
    }
}

// vector<sgMeshFace>::push_back.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x001639B0:{0|1|2} stub=0x001639E2:{0|2|3}
PON_FUNC(0x001641E2) void sgMeshFaceVector::push_back(const sgMeshFace& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        sgMeshFace* ignored;
        insert(&ignored, m_last, value);
    }
}

// Slot 8: the index of the edge (a, b), added when new (ordered v0 < v1, no faces).
// The edge handed to push_back is compared.
// PON_TEST: conv=thiscall args={1|2|0x50002},{2|1|0x70001} ret=int stub=0x00163C5A:{-1|0|5}
// PON_TEST: stub=0x00150A26:{0|4} deref=0x001641A2:0:16
PON_FUNC(0x00164222) s32 sgMeshDatabase::FindOrAddEdge(u16 a, u16 b) {
    if (a > b) {
        u16 t = a;
        a = b;
        b = t;
    }
    s32 index = FindEdge(a, b);
    if (index < 0) {
        index = m_edges.size();
        sgMeshEdge edge;
        edge.faces[0] = 0;
        edge.faces[1] = 0;
        edge.faceCount = 0;
        edge.v0 = a;
        edge.v1 = b;
        m_edges.push_back(edge);
    }
    return index;
}

// Slot 5: a face for the triangle (a, b, c) unless two corners coincide; its
// corners are ordered by its first two edges. GetEdge (slot 10) is the real
// one (database poked, run for real); the face handed to push_back is compared.
// PON_FIXTURE at: conv=thiscall ret=bool poke=0x4F000100:0x002ADA1C poke=0x4F000108:0x4D000000
// PON_FIXTURE at: stub=0x00163C10:{0|1|2} stub=0x001639B0:{0|5} execute=0x00163C03
// PON_FIXTURE at: poke=0x4D000000:{0x00020001|0x00030001} poke=0x4D000010:{0x00030001|0x00030002|0x00020001}
// PON_FIXTURE at: poke=0x4D000020:{0x00030002|0x00040001} deref=0x001641E2:0:20
// PON_TEST: use=at args={1|2|0x10001},{2|3|1},{3|1|0x20003}
PON_FUNC(0x00164280) u8 sgMeshDatabase::AddTriangle(u16 a, u16 b, u16 c) {
    if (a == b || b == c || c == a)
        return 0;
    s32 faceIndex = m_faces.size();
    sgMeshFace face;
    face.edges[0] = AddEdgeFace(a, b, faceIndex);
    face.edges[1] = AddEdgeFace(a, c, faceIndex);
    face.edges[2] = AddEdgeFace(b, c, faceIndex);
    sgMeshEdge* e0 = GetEdge(face.edges[0]);
    u16 v0 = e0->v0;
    u16 v1 = e0->v1;
    sgMeshEdge* e1 = GetEdge(face.edges[1]);
    u16 v2 = (v0 == e1->v0 || v1 == e1->v0) ? e1->v1 : e1->v0;
    face.v[2] = v2;
    face.v[1] = v1;
    face.v[0] = v0;
    m_faces.push_back(face);
    return 1;
}

// Slot 6.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x00163AC3) s32 sgMeshDatabase::GetFaceCount() {
    return m_faces.size();
}

// Slot 9.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x00163ABB) s32 sgMeshDatabase::GetEdgeCount() {
    return m_edges.size();
}

// The corners of every face, three per face, into `out` (emptied first).
// The database is a real one (the count and face slots stubbed).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002ADA1C stub=0x00163AC3:{0|1|2|-1}
// PON_TEST: stub=0x00163C4A:{0x41000000|0x41000014} poke=0x41000000:0x00020001 poke=0x41000004:3
// PON_TEST: poke=0x41000014:0x00050004 poke=0x41000018:6
PON_FUNC(0x00164354) void sgMeshDatabase::GetIndices(sgU16Vector* out) {
    out->_Tidy();
    s32 count = GetFaceCount();
    for (s32 i = 0; i < count; i++) {
        sgMeshFace* face = GetFace(i);
        out->push_back(face->v[0]);
        out->push_back(face->v[1]);
        out->push_back(face->v[2]);
    }
}

// =====================================================================================
// Stripping and the tangent-frame builder
// =====================================================================================
// Rebuilds the mesh's triangles as strips (one, all four Striper options on),
// joined by degenerate triangles, into a new 16-bit index buffer set on the
// mesh. Each strip copies the strip runs from their start (the run pointer is
// never advanced; with all strips connected there is one). The index buffer
// comes from the factory 0x000187A3, which returns NULL in this build (the
// lock would then fault).
// The database, Striper and vector members are stubbed: the index list's
// first/last come from GetIndices' out=, the strip vector's from push_back's;
// Compute's result is poked; the create block handed to Init and the strip
// vector's growth are compared.
// PON_FIXTURE st: args=0x40000100 ret=ptr stub=0x0017B5E7:{0|1|1|1} stub=0x0017B986:{0|1|1|1}
// PON_FIXTURE st: out=0x00164354:0@4:{0|0x4D000000} out=0x00164354:0@8:{0x4D000000|0x4D000006|0x4D000012}
// PON_FIXTURE st: deref=0x0017B5E7:0:16 out=0x0017B986:0@0:{0|1|2|0x80000000} out=0x0017B986:0@4:0x41000000
// PON_FIXTURE st: out=0x0017B986:0@8:0x41100000 poke=0x41000000:{0|2|3|5} poke=0x41000004:{3|4|1}
// PON_FIXTURE st: poke=0x41100000:0x00020001 poke=0x41100004:0x00040003 poke=0x41100008:0x00060005
// PON_FIXTURE st: out=0x00163779:ecx@4:{0|0x4C000000} out=0x00163779:ecx@8:{0x4C000000|0x4C000004|0x4C000010}
// PON_FIXTURE st: stub=0x001639C6:{0|1} poke=0x4C000000:0x22221111 poke=0x4C000004:0x44443333
// PON_FIXTURE st: stub=0x000187A3:0x4B000000 poke=0x4B000000:0x002AD9EC stub=0x00162E74:0x4A000000
// PON_TEST: use=st seeds=256
PON_FUNC(0x001643AC) sgMesh* sgStripifyMesh(sgMesh* mesh) {
    sgMeshDatabase database;
    database.AddMesh(mesh);
    StriperCreate create;
    create.DFaces = NULL;
    create.WFaces = NULL;
    create.NbFaces = 0;
    create.WordRefs = true;
    create.ConnectAllStrips = true;
    create.OneSided = true;
    create.LeastConnectedFirst = true;
    sgU16Vector indices;
    database.GetIndices(&indices);
    create.WFaces = indices.m_first;
    create.NbFaces = indices.size() / 3;
    Striper striper;
    if (!striper.Init(create)) {
        RimTrace("sgStripifyMesh() - non-manifold strip");
    } else {
        StriperResult result;
        if (!striper.Compute(result)) {
            RimTrace("sgStripifyMesh() - Striper.Compute() failed\n");
        } else if (result.NbStrips == 0) {
            RimTrace("sgStripifyMesh() - Partial object contains no valid strips");
        } else {
            sgU16Vector strip;
            const u16* runs = (const u16*)result.StripRuns;
            const u32* lengths = result.StripLengths;
            u32 last = 0;
            for (s32 i = 0; i < (s32)result.NbStrips; i++) {
                s32 length = lengths[i];
                if (length >= 3) {
                    if (i > 0 && !strip.empty()) {   // join with a degenerate triangle
                        strip.push_back(*(const u16*)&last);
                        strip.push_back(*runs);
                    }
                    for (s32 k = 0; k < length; k++)
                        strip.push_back(runs[k]);
                    last = strip.m_first[strip.size() - 1];
                }
            }
            sgIndexBuffer* buffer = sgIndexBuffer_Create_000187A3(strip.size(), 2);
            u16* out = buffer->Lock();
            for (s32 k = 0; k < (s32)strip.size(); k++)
                out[k] = strip.m_first[k];
            buffer->Unlock();
            mesh->SetIndexBuffer(buffer);
        }
    }
    return mesh;
}

static inline const f32* sgVertexElement(const sgVertexLock& lock, u32 index) {
    return (const f32*)(lock.data + index * lock.stride);
}
static inline f32* sgVertexElementW(const sgVertexLock& lock, u32 index) {
    return (f32*)(lock.data + index * lock.stride);
}

// Builds a mesh with tangent frames: the triangles go through the mesh
// database, the vertices (position, texture coordinates, normal) through the
// MeshMender (crease angles 0.5, or 0.1 with "respect existing splits" when the
// debug flag is set), and a new vertex buffer gets the mended vertices with the
// other elements copied from their original vertex (the map is kept on the new
// mesh) and float or packed (`packed`) frames: tangent, binormal (negated when
// tangent x binormal is not the tangent within 0.001, as the original tests)
// and normal. The new 16-bit index list comes from the factory 0x000187A3; the
// edge vectors of each triangle are normalized and not used. The old mesh is
// deleted; the new one is stripped when `stripify` is set.
// Most callees are stubbed; locks and vectors are filled with out= and pokes;
// the database constructor runs for real (the original keeps EDX across it).
// PON_FIXTURE bt: args=0x40000100,{0|1},{0|1} ret=ptr seeds=256 execute=0x0016416E
// PON_FIXTURE bt: poke=0x40000100:0x002ADA00 stub=0x00162F13:0x41000000 poke=0x41000000:0x002AD9EC
// PON_FIXTURE bt: poke=0x4100000C:{0|1|2|3} poke=0x41000008:{0|3|6} stub=0x00162E74:0x42000000
// PON_FIXTURE bt: stub=0x00117B81:0x43000000 poke=0x43000000:0x002AEA2C poke=0x43000008:{0|1|2|-1}
// PON_FIXTURE bt: poke=0x43000010:{0|0x37|0x3F}
// PON_FIXTURE bt: out=0x00170C5B:0@0:12 out=0x00170C5B:0@4:0x44000000 stub=0x00170C5B:{0|1}
// PON_FIXTURE bt: out=0x00170CA5:0@0:16 out=0x00170CA5:0@4:0x44100000
// PON_FIXTURE bt: out=0x00170E61:0@0:8 out=0x00170E61:0@4:0x44200000
// PON_FIXTURE bt: out=0x00170CEF:0@0:12 out=0x00170CEF:0@4:0x44300000 stub=0x00170CEF:{0|1}
// PON_FIXTURE bt: out=0x00170DCD:0@0:4 out=0x00170DCD:0@4:0x44400000 stub=0x00170DCD:{0|1}
// PON_FIXTURE bt: out=0x00170D83:0@0:16 out=0x00170D83:0@4:0x44500000 stub=0x00170D83:{0|1}
// PON_FIXTURE bt: out=0x00170ECE:0@0:16 out=0x00170ECE:0@4:0x44600000 stub=0x00170ECE:{0|1|0x101}
// PON_FIXTURE bt: out=0x00170F29:0@0:12 out=0x00170F29:0@4:0x44700000
// PON_FIXTURE bt: out=0x00170F8E:0@0:4 out=0x00170F8E:0@4:0x44800000
// PON_FIXTURE bt: out=0x00170D39:0@0:4 out=0x00170D39:0@4:0x44900000
// PON_FIXTURE bt: stub=0x001639B0:{0|1|2} poke=0x4F0001F4:0x4D000000 poke=0x4D000000:0x00020001
// PON_FIXTURE bt: poke=0x4D000004:3 poke=0x4D000014:0x00050004 poke=0x4D000018:6
// PON_FIXTURE bt: deref=0x00153034:0:56 deref=0x00152FB4:0:4 poke=0x0032C5C4:{0|1}
// PON_FIXTURE bt: stub=0x00150A39:{0|1|2} stub=0x00170AC5:0x45000000 poke=0x45000000:0x002AEA2C
// PON_FIXTURE bt: stub=0x00046D5B:{0x46000000|0x46000000|0} stub=0x000187A3:0x47000000 poke=0x47000000:0x002AD9EC
// PON_FIXTURE bt: stub=0x00162E74:0x48000000 deref=0x00170861:0:12 deref=0x001637CB:ecx:12 stub=0x001637CB:{0|1}
// PON_FIXTURE bt: deref=0x00023E46:ecx:12 out=0x00154BC8:0@4:0x4E100000 out=0x00154BC8:2@4:0x4E000000
// PON_FIXTURE bt: out=0x00154BC8:1@4:{0|0x4E200000|0x4E200000} out=0x00154BC8:1@8:{0x4E200000|0x4E20000C|0x4E200018}
// PON_FIXTURE bt: poke=0x4E200000:0 poke=0x4E200004:1 poke=0x4E200008:2 poke=0x4E20000C:1 poke=0x4E200010:2
// PON_FIXTURE bt: poke=0x4E200014:0x10000 poke=0x4E000000:{0|1} poke=0x4E000004:{1|0}
// PON_FIXTURE bt: poke=0x4E10000C:float poke=0x4E100010:float poke=0x4E100014:float poke=0x4E100020:float
// PON_FIXTURE bt: poke=0x4E100024:float poke=0x4E100028:float poke=0x4E10002C:float poke=0x4E100030:float
// PON_FIXTURE bt: poke=0x4E100034:float poke=0x4E100044:float poke=0x4E100048:float poke=0x4E10004C:float
// PON_FIXTURE bt: poke=0x4E100058:float poke=0x4E10005C:float poke=0x4E100060:float poke=0x4E100064:float
// PON_FIXTURE bt: poke=0x4E100068:float poke=0x4E10006C:float
// PON_TEST: use=bt
PON_FUNC(0x001645D1) sgMesh* sgMesh_BuildTangentFrames(sgMesh* mesh, u8 stripify, u8 packed) {
    sgIndexBuffer* indexBuffer = mesh->GetIndexBuffer();
    u16* indices = indexBuffer->Lock();
    s32 indexCount = indexBuffer->m_count;
    sgMeshVertexBuffer* vertexBuffer = mesh->GetVertexBuffer();
    s32 vertexCount = vertexBuffer->m_count;
    sgMeshDatabase database;
    switch (indexBuffer->m_type) {
    case 0:
        database.AddTriangleFan(indices, indexCount, vertexCount);
        break;
    case 1:
        database.AddTriangleList(indices, indexCount, vertexCount);
        break;
    case 2:
        database.AddTriangleStrip(indices, indexCount, vertexCount);
        break;
    }

    // The original vertices.
    MMVector<MMVertex> verts;
    MMVector<u32> mendIndices;
    MMVector<u32> mapping;
    sgVertexLock positions;
    u8 hasPositions = vertexBuffer->LockPositions_00170C5B(&positions);
    sgVertexLock positionsW;
    vertexBuffer->LockPositionsW_00170CA5(&positionsW);
    sgVertexLock texCoords;
    vertexBuffer->LockTexCoords_00170E61(&texCoords, 0);
    sgVertexLock normals;
    u8 hasNormals = vertexBuffer->LockNormals_00170CEF(&normals);
    for (s32 i = 0; i < vertexCount; i++) {
        MMVertex vertex;
        const f32* p = hasPositions ? sgVertexElement(positions, i) : sgVertexElement(positionsW, i);
        vertex.pos.x = p[0];
        vertex.pos.y = p[1];
        vertex.pos.z = p[2];
        const f32* uv = sgVertexElement(texCoords, i);
        vertex.s = uv[0];
        vertex.t = uv[1];
        if (hasNormals) {
            const f32* n = sgVertexElement(normals, i);
            vertex.normal.x = n[0];
            vertex.normal.y = n[1];
            vertex.normal.z = n[2];
        }
        verts.push_back(vertex);
    }
    s32 faceCount = database.m_faces.size();
    for (s32 f = 0; f < faceCount; f++) {
        const sgMeshFace* face = &database.m_faces.m_first[f];
        u32 index;
        index = face->v[0];
        mendIndices.push_back(index);
        index = face->v[1];
        mendIndices.push_back(index);
        index = face->v[2];
        mendIndices.push_back(index);
    }

    // Mend.
    f32 creaseNormals = 0.5f;
    f32 creaseTangents = 0.5f;
    f32 creaseBinormals = 0.5f;
    s32 respectSplits = 0;
    if (g_sgMeshMendTight) {
        creaseNormals = 0.1f;
        creaseTangents = 0.1f;
        creaseBinormals = 0.1f;
        respectSplits++;
    }
    MeshMender mender;
    mender.Mend(verts, mendIndices, mapping, creaseNormals, creaseTangents, creaseBinormals, 0.0f, 0, respectSplits,
                0);

    // The new vertex buffer.
    sgVertexLock colours;
    u8 hasColours = vertexBuffer->LockColours_00170DCD(&colours);
    sgVertexLock float4s;
    u8 hasFloat4s = vertexBuffer->LockFloat4_00170D83(&float4s);
    sgVertexLock weights0;
    u32 hasWeights0 = vertexBuffer->LockWeights_00170ECE(&weights0, 0);
    sgVertexLock weights1;
    u32 hasWeights1 = vertexBuffer->LockWeights_00170ECE(&weights1, 1);
    u32 format = vertexBuffer->m_format;
    if (packed)
        format = (format & ~SG_VB_NORMAL) | (SG_VB_PACKED_NORMAL | 0x20000 | 0x40000);
    else
        format |= 0x1000 | 0x2000 | 0x4000;
    s32 newCount = verts.size();
    sgMeshVertexBuffer* newBuffer = sgVertexBuffer_Create_00170AC5(newCount, format);
    sgVertexLock newPositions;
    newBuffer->LockPositions_00170C5B(&newPositions);
    sgVertexLock newPositionsW;
    newBuffer->LockPositionsW_00170CA5(&newPositionsW);
    sgVertexLock newTexCoords;
    newBuffer->LockTexCoords_00170E61(&newTexCoords, 0);
    sgVertexLock newColours;
    newBuffer->LockColours_00170DCD(&newColours);
    sgVertexLock newFloat4s;
    newBuffer->LockFloat4_00170D83(&newFloat4s);
    sgVertexLock newWeights0;
    newBuffer->LockWeights_00170ECE(&newWeights0, 0);
    sgVertexLock newWeights1;
    newBuffer->LockWeights_00170ECE(&newWeights1, 1);
    sgVertexLock newNormals;
    sgVertexLock newPackedNormals;
    sgVertexLock newFrame0;
    sgVertexLock newFrame1;
    sgVertexLock newFrame2;
    sgVertexLock newPacked0;
    sgVertexLock newPacked1;
    if (packed) {
        newBuffer->LockPackedNormals_00170D39(&newPackedNormals);
        newBuffer->LockPackedFrame_00170F8E(&newPacked0, 0);
        newBuffer->LockPackedFrame_00170F8E(&newPacked1, 1);
    } else {
        newBuffer->LockNormals_00170CEF(&newNormals);
        newBuffer->LockFrame_00170F29(&newFrame0, 0);
        newBuffer->LockFrame_00170F29(&newFrame1, 1);
        newBuffer->LockFrame_00170F29(&newFrame2, 2);
    }
    u32* vertexMap = (u32*)operator new(newCount * sizeof(u32), SG_MESHDATABASE_FILE, 0x58A);
    for (s32 i = 0; i < newCount; i++) {
        vertexMap[i] = mapping.m_first[i];
        u32 source = mapping.m_first[i];
        const MMVertex* v = &verts.m_first[i];
        if (hasPositions) {
            f32* d = sgVertexElementW(newPositions, i);
            d[0] = v->pos.x;
            d[1] = v->pos.y;
            d[2] = v->pos.z;
        } else {
            f32 w = sgVertexElement(positionsW, source)[3];
            f32* d = sgVertexElementW(newPositionsW, i);
            d[0] = v->pos.x;
            d[1] = v->pos.y;
            d[2] = v->pos.z;
            d[3] = w;
        }
        if (hasColours)
            *(u32*)sgVertexElementW(newColours, i) = *(const u32*)sgVertexElement(colours, source);
        if (hasFloat4s)
            ((sgMeshFloat4*)sgVertexElementW(newFloat4s, i))
                ->Assign_00038C0C((const sgMeshFloat4*)sgVertexElement(float4s, source));
        if (hasWeights0) {
            const u32* s = (const u32*)sgVertexElement(weights0, source);
            u32* d = (u32*)sgVertexElementW(newWeights0, i);
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
        }
        if (hasWeights1) {
            const u32* s = (const u32*)sgVertexElement(weights1, source);
            u32* d = (u32*)sgVertexElementW(newWeights1, i);
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
        }
        sgVertexElementW(newTexCoords, i)[0] = v->s;
        sgVertexElementW(newTexCoords, i)[1] = v->t;

        Vec3 tangent = v->tangent;
        Vec3 binormal = v->binormal;
        Vec3 normal = v->normal;
        Vec3 cross;
        cross.x = v->binormal.z * v->tangent.y - v->binormal.y * v->tangent.z;
        cross.y = v->tangent.z * v->binormal.x - v->binormal.z * v->tangent.x;
        cross.z = v->binormal.y * v->tangent.x - v->tangent.y * v->binormal.x;
        if (!sgVec3_NearlyEquals(&cross, v->tangent, 0.001f)) {
            binormal.x = 0.0f - v->binormal.x;
            binormal.y = 0.0f - v->binormal.y;
            binormal.z = 0.0f - v->binormal.z;
        } else {
            binormal.x = v->binormal.x;
            binormal.y = v->binormal.y;
            binormal.z = v->binormal.z;
        }
        if (packed) {
            *(u32*)sgVertexElementW(newPacked0, i) = sgPackNormal_00170861(&tangent);
            *(u32*)sgVertexElementW(newPacked1, i) = sgPackNormal_00170861(&binormal);
            *(u32*)sgVertexElementW(newPackedNormals, i) = sgPackNormal_00170861(&normal);
        } else {
            f32* d = sgVertexElementW(newNormals, i);
            d[0] = v->normal.x;
            d[1] = v->normal.y;
            d[2] = v->normal.z;
            d = sgVertexElementW(newFrame0, i);
            d[0] = tangent.x;
            d[1] = tangent.y;
            d[2] = tangent.z;
            d = sgVertexElementW(newFrame1, i);
            d[0] = binormal.x;
            d[1] = binormal.y;
            d[2] = binormal.z;
            d = sgVertexElementW(newFrame2, i);
            d[0] = normal.x;
            d[1] = normal.y;
            d[2] = normal.z;
        }
    }
    vertexBuffer->Unlock();
    newBuffer->Unlock();

    // The new index list.
    s32 count = mendIndices.m_first == 0 ? 0 : mendIndices.m_last - mendIndices.m_first;
    sgIndexBuffer* newIndices = sgIndexBuffer_Create_000187A3(count, 1);
    u16* out = newIndices->Lock();
    s32 triangles = count / 3;
    for (s32 t = 0; t < triangles; t++) {
        Vec3 p[3];
        for (int k = 0; k < 3; k++) {
            u32 index = mendIndices.m_first[t * 3 + k];
            const f32* src = hasPositions ? sgVertexElement(newPositions, index) : sgVertexElement(newPositionsW, index);
            p[k].x = src[0];
            p[k].y = src[1];
            p[k].z = src[2];
        }
        Vec3 edge1, edge2;
        edge1.x = p[1].x - p[0].x;
        edge1.y = p[1].y - p[0].y;
        edge1.z = p[1].z - p[0].z;
        edge2.x = p[2].x - p[0].x;
        edge2.y = p[2].y - p[0].y;
        edge2.z = p[2].z - p[0].z;
        edge1.Normalize_00023E46();
        edge2.Normalize_00023E46();
        out[t * 3 + 0] = (u16)mendIndices.m_first[t * 3 + 0];
        out[t * 3 + 1] = (u16)mendIndices.m_first[t * 3 + 1];
        out[t * 3 + 2] = (u16)mendIndices.m_first[t * 3 + 2];
    }
    newIndices->Unlock();

    suSharedObject* material = mesh->GetMaterial();
    sgMesh* result = new (SG_MESHDATABASE_FILE, 0x649) sgMesh(newBuffer, newIndices, material, NULL, vertexMap);
    delete mesh;
    if (stripify)
        result = sgStripifyMesh(result);
    sgMeshDebugHook_00023ECD(result);
    return result;
}
