// MeshMender.cpp - the mesh mender (0x00150486-0x00154D06): welds and splits
// vertices so that normals, tangents and binormals can be averaged over the
// triangles around a position within crease angles, and fixes texture seams
// of cylindrical mappings. The only caller is the SG mesh code (0x001645D1).
//
// One translation unit by its .rdata: the CanSmooth*Checker vftables
// (0x002ABB84-0x002ABB98) and the message "found zero length normal when
// calculating tangent basis!..." (0x002ABB98), between the nav stream file's
// strings (src/unknown/SX3NavStream.cpp, ends at 0x00150485) and
// SF_File_SXSystem.cpp's vftable (0x002ABC70, code from 0x00154D07). It has no
// FLT_EPSILON / FLT_MAX / pi triple and no __FILE__ string, so its name and
// directory are unknown; "MeshMender" is its RTTI class name.
//
// In link order: the vector key order, the three checkers, edge tests and the
// tangent gradients, then the VC7.1 Dinkumware library instances the file uses
// (vector<MMTriangle>, vector<MMVertex>, vector<Vec3>, vector<u32>,
// vector<vector<u32>>, set<u32>, map<Vec3, vector<u32>>) interleaved with the
// MeshMender methods. See MeshMender.h for the layouts and
// docs/findings/MeshMender.md.
#include "unknown/MeshMender.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)
// The library's allocator uses the untracked operator new(size) (0x00046D72, SXAlloc.cpp).

extern "C" void* memmove(void* dst, const void* src, unsigned int size);   // 0x001FBD60 (CRT)

// ---- externals ------------------------------------------------------------------------------
// Vec3 helpers of other files.
bool __thiscall Vec3_IsNear(const Vec3* a, const Vec3* b);   // 0x0008328E (AIHeader.cpp): |a - b| < 0.0001 per axis
PON_REF(0x0008328E, &Vec3_IsNear);
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);           // 0x00019E36 (LevelScript_B7.cpp)
PON_REF(0x00019E36, &Vec3_Length_00019E36);
bool __thiscall MM_Vec3Equals_0004CA48(const Vec3* a, const Vec3* b);   // 0x0004CA48 (SXCamera.cpp): all three equal
PON_REF(0x0004CA48, &MM_Vec3Equals_0004CA48);
extern const Vec3 g_vec3Zero_0030BFC0;                        // (0, 0, 0)
PON_REF(0x0030BFC0, &g_vec3Zero_0030BFC0);

// Library instances other files own (identical-code folding).
PON_REF(0x0015E4FC, &MMVector<u32>::size);
PON_REF(0x00171A00, &MMVector<u32>::capacity);
PON_REF(0x0011608C, &MMVector<u32>::_Tidy);        // also vector<MMTriangle>::_Tidy (config/symbols.d)
PON_REF(0x00115E2E, &MMVector<u32>::_Ufill);
u32* MM_Uninitialized_copy(u32* first, u32* last, u32* dest, MMAllocator& al);   // 0x0016D56B (memmove)
PON_REF(0x0016D56B, &MM_Uninitialized_copy);
u32* MM_copy_backward(u32* first, u32* last, u32* dest);                        // 0x00171B63 (memmove)
PON_REF(0x00171B63, &MM_copy_backward);
u32* MM_Copy_opt(u32* first, u32* last, u32* dest, MMIterTag);                  // 0x00161A29 (memmove)
PON_REF(0x00161A29, &MM_Copy_opt);
// std::_Uninitialized_copy of a vector<u32>'s const_iterators (a class: the
// element loop 0x0015124C is this file's).
struct MMConstIterU32 {
    const u32* m_ptr;
};
u32* MM_Uninitialized_copy(MMConstIterU32 first, MMConstIterU32 last, u32* dest, MMAllocator& al);   // 0x00162774
PON_REF(0x00162774, static_cast<u32* (*)(MMConstIterU32, MMConstIterU32, u32*, MMAllocator&)>(&MM_Uninitialized_copy));
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);
PON_REF(0x002C62E0, &g_throwInfo_out_of_range);
// DkString(const char*) and the logic_error constructor are SU_DataSet.cpp's
// (mapped by name in config/symbols.d/SU_DataSet.tsv and its PON_FUNCs).

// MSVC 7.1 keeps the null check of a new-expression whose result is then used;
// clang would delete it. A compiler barrier (forcing a reload) prevents that.
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// `throw E(message)` as MSVC emits it (see SU_DataSet.cpp).
template <class E>
__forceinline void DkThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// ---- library algorithm instances (cdecl templates of <xutility> / <memory>) -------------------------
// Declared before use; bound below.
template <class T> void MM_Construct(T* ptr, const T& value);
template <class T> T* MM_copy(T* first, T* last, T* dest);
template <class T> void MM_fill(T* first, T* last, const T& value);
template <class T> T* MM_Copy_backward_opt(T* first, T* last, T* dest, MMIterTag);
template <class T> T* MM_copy_backward(T* first, T* last, T* dest);
template <class T> T* MM_Uninit_copy(T* first, T* last, T* dest, MMAllocator& al, MMIterTag);
template <class T> T* MM_Uninitialized_copy(T* first, T* last, T* dest, MMAllocator& al);
template <class T> void MM_Uninit_fill_n(T* first, u32 count, const T& value, MMAllocator& al, MMIterTag);
template <class T> void MM_Uninitialized_fill_n(T* first, u32 count, const T& value, MMAllocator& al);
void MM_fill_n(u32* first, u32 count, const u32& value);   // 0x00150D11
template <class T> void MM_Destroy(T* first, T* last, MMAllocator& al, MMIterTag);
template <class T> void MM_Destroy(T* first, T* last, MMAllocator& al);
template <> void MM_Destroy<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last, MMAllocator& al, MMIterTag);
template <> void MM_Destroy<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last, MMAllocator& al);
template <> void MM_Construct<MMVector<u32> >(MMVector<u32>* ptr, const MMVector<u32>& value);
template <> void MM_fill<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last, const MMVector<u32>& value);
template <> MMVector<u32>* MM_Copy_backward_opt<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                                MMVector<u32>* dest, MMIterTag);
template <> MMVector<u32>* MM_copy_backward<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                            MMVector<u32>* dest);
template <> MMVector<u32>* MM_Uninit_copy<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                          MMVector<u32>* dest, MMAllocator& al, MMIterTag);
template <> MMVector<u32>* MM_Uninitialized_copy<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                                 MMVector<u32>* dest, MMAllocator& al);
template <> void MM_Uninit_fill_n<MMVector<u32> >(MMVector<u32>* first, u32 count, const MMVector<u32>& value,
                                                  MMAllocator& al, MMIterTag);
template <> void MM_Uninitialized_fill_n<MMVector<u32> >(MMVector<u32>* first, u32 count,
                                                         const MMVector<u32>& value, MMAllocator& al);

// ---- explicit specializations bound in this file (declared before use) ---------------------------
template <> u32 MMVector<MMTriangle>::size() const;
template <> u32 MMVector<MMTriangle>::capacity() const;
template <> u32 MMVector<MMVertex>::size() const;
template <> u32 MMVector<MMVertex>::capacity() const;
template <> u32 MMVector<Vec3>::size() const;
template <> u32 MMVector<Vec3>::capacity() const;
template <> u32 MMVector<MMVector<u32> >::size() const;
template <> u32 MMVector<MMVector<u32> >::capacity() const;

template <> void MMTreeIter<u32>::_Inc();
template <> void MMTreeIter<u32>::_Dec();
template <> void MMTreeIter<MMVertexChildren>::_Inc();
template <> void MMTreeIter<MMVertexChildren>::_Dec();
template <> void MMTree<u32>::_Lrotate(Node* where);
template <> void MMTree<u32>::_Rrotate(Node* where);
template <> void MMTree<MMVertexChildren>::_Lrotate(Node* where);
template <> void MMTree<MMVertexChildren>::_Rrotate(Node* where);
template <> MMTreeNode<u32>* MMTree<u32>::_Lbound(const u32& key) const;
template <> MMTreeNode<MMVertexChildren>* MMTree<MMVertexChildren>::_Lbound(const Vec3& key) const;
template <> MMTreeNode<u32>::MMTreeNode(MMTreeNode* l, MMTreeNode* p, MMTreeNode* r, const u32& v, char c);
template <> MMTreeNode<u32>* MMTree<u32>::_Buynode();
template <> MMTreeNode<MMVertexChildren>* MMTree<MMVertexChildren>::_Buynode();
template <> MMTreeNode<u32>* MMTree<u32>::_Buynode(Node* left, Node* parent, Node* right, const u32& value, char color);
template <> void MMTree<u32>::_Erase(Node* root);
template <> void MMTree<u32>::_Init();
template <> void MMTree<MMVertexChildren>::_Init();
template <> void MMTreeNode<MMVertexChildren>::DestroyValue();
template <> void MMTree<u32>::clear();
template <> void MMTree<u32>::_Tidy();
template <> void MMTree<MMVertexChildren>::_Tidy();
template <> MMTreePairIb<u32>* MMTree<u32>::insert(MMTreePairIb<u32>* ret, const u32& value);
template <> MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::insert(Iter* ret, Iter where,
                                                                          const MMVertexChildren& value);
template <> MMTreeIter<u32>* MMTree<u32>::find(Iter* ret, const u32& key);
template <> MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::find(Iter* ret, const Vec3& key);
template <> MMVector<u32>& MMTree<MMVertexChildren>::operator[](const Vec3& key);
template <> void MMVector<MMTriangle>::push_back(const MMTriangle& value);
template <> void MMVector<u32>::push_back(const u32& value);
template <> void MMVector<Vec3>::push_back(const Vec3& value);
template <> void MMVector<MMVertex>::push_back(const MMVertex& value);
template <> void MMVector<MMVector<u32> >::push_back(const MMVector<u32>& value);
template <> MMTreeNode<MMVertexChildren>::MMTreeNode(MMTreeNode* l, MMTreeNode* p, MMTreeNode* r,
                                                    const MMVertexChildren& v, char c);
template <> void MMTree<MMVertexChildren>::clear();
template <> void MMTree<MMVertexChildren>::_Erase(Node* root);
template <> MMTreeIter<u32>* MMTree<u32>::erase(Iter* ret, Iter where);
template <> MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::erase(Iter* ret, Iter where);
template <> MMTreeIter<u32>* MMTree<u32>::erase(Iter* ret, Iter first, Iter last);
template <> MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::erase(Iter* ret, Iter first, Iter last);
template <> MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::_Insert(Iter* ret, bool addLeft, Node* where,
                                                                           const MMVertexChildren& value);
template <> MMTreeNode<MMVertexChildren>* MMTree<MMVertexChildren>::_Buynode(Node* left, Node* parent, Node* right,
                                                                           const MMVertexChildren& value,
                                                                           char color);
template <> MMTreePairIb<MMVertexChildren>* MMTree<MMVertexChildren>::insert(MMTreePairIb<MMVertexChildren>* ret,
                                                                            const MMVertexChildren& value);
template <> bool MMVector<u32>::_Buy(u32 count);
template <> void MMVector<MMTriangle>::_Insert_n(MMTriangle* where, u32 count, const MMTriangle& value);
template <> void MMVector<Vec3>::_Insert_n(Vec3* where, u32 count, const Vec3& value);
template <> void MMVector<MMVertex>::_Insert_n(MMVertex* where, u32 count, const MMVertex& value);
template <> void MMVector<u32>::_Insert_n(u32* where, u32 count, const u32& value);
template <> void MMVector<MMVector<u32> >::_Insert_n(MMVector<u32>* where, u32 count, const MMVector<u32>& value);
template <> MMTriangle** MMVector<MMTriangle>::insert(MMTriangle** ret, MMTriangle* where, const MMTriangle& value);
template <> Vec3** MMVector<Vec3>::insert(Vec3** ret, Vec3* where, const Vec3& value);
template <> MMVertex** MMVector<MMVertex>::insert(MMVertex** ret, MMVertex* where, const MMVertex& value);
template <> u32** MMVector<u32>::insert(u32** ret, u32* where, const u32& value);
template <> MMVector<u32>** MMVector<MMVector<u32> >::insert(MMVector<u32>** ret, MMVector<u32>* where,
                                                           const MMVector<u32>& value);
template <> MMVector<u32>::MMVector(const MMVector& other);
template <> MMVector<u32>& MMVector<u32>::operator=(const MMVector& other);
template <> void MMVector<MMVector<u32> >::_Tidy();
template <> MMVector<u32>* MMVector<MMVector<u32> >::_Ufill(MMVector<u32>* ptr, u32 count,
                                                           const MMVector<u32>& value);
template <> MMTreeIter<u32>* MMTree<u32>::_Insert(Iter* ret, bool addLeft, Node* where, const u32& value);
template <> MMTriangle* MMVector<MMTriangle>::_Ufill(MMTriangle* ptr, u32 count, const MMTriangle& value);
template <> Vec3* MMVector<Vec3>::_Ufill(Vec3* ptr, u32 count, const Vec3& value);
template <> MMVertex* MMVector<MMVertex>::_Ufill(MMVertex* ptr, u32 count, const MMVertex& value);

template <> void MM_Construct<Vec3>(Vec3* ptr, const Vec3& value);
template <> Vec3* MM_Copy_backward_opt<Vec3>(Vec3* first, Vec3* last, Vec3* dest, MMIterTag);
template <> MMVertex* MM_Copy_backward_opt<MMVertex>(MMVertex* first, MMVertex* last, MMVertex* dest, MMIterTag);
template <> MMTriangle* MM_Copy_backward_opt<MMTriangle>(MMTriangle* first, MMTriangle* last, MMTriangle* dest,
                                                         MMIterTag);
template <> u32* MM_Copy_backward_opt<u32>(u32* first, u32* last, u32* dest, MMIterTag);
template <> MMTriangle* MM_Uninit_copy<MMTriangle>(MMTriangle* first, MMTriangle* last, MMTriangle* dest,
                                                   MMAllocator& al, MMIterTag);
template <> Vec3* MM_Uninit_copy<Vec3>(Vec3* first, Vec3* last, Vec3* dest, MMAllocator& al, MMIterTag);
template <> MMVertex* MM_Uninit_copy<MMVertex>(MMVertex* first, MMVertex* last, MMVertex* dest, MMAllocator& al,
                                               MMIterTag);
template <> void MM_Uninit_fill_n<MMTriangle>(MMTriangle* first, u32 count, const MMTriangle& value, MMAllocator& al,
                                              MMIterTag);
template <> void MM_Uninit_fill_n<Vec3>(Vec3* first, u32 count, const Vec3& value, MMAllocator& al, MMIterTag);
template <> void MM_Uninit_fill_n<MMVertex>(MMVertex* first, u32 count, const MMVertex& value, MMAllocator& al,
                                            MMIterTag);
template <> void MM_Uninitialized_fill_n<MMTriangle>(MMTriangle* first, u32 count, const MMTriangle& value,
                                                     MMAllocator& al);
template <> void MM_Uninitialized_fill_n<Vec3>(Vec3* first, u32 count, const Vec3& value, MMAllocator& al);
template <> void MM_Uninitialized_fill_n<MMVertex>(MMVertex* first, u32 count, const MMVertex& value,
                                                   MMAllocator& al);

// ==== vector key order, checkers, edge tests ================================================================

// The map's key order: by x, then y, then z (an equal coordinate passes on to
// the next one; a NaN coordinate counts as different and then not less).
// PON_TEST: args=0x40000100,0x40100100 ret=bool seeds=256
// PON_TEST: poke=0x40000100:{0x3F800000|0|0xBF800000|0x7FC00000} poke=0x40100100:{0x3F800000|0|0xBF800000}
// PON_TEST: poke=0x40000104:{0x3F800000|0|0x40000000|0x7FC00000} poke=0x40100104:{0x3F800000|0|0x40000000}
// PON_TEST: poke=0x40000108:{0x3F800000|0|0x80000000|0x7FC00000} poke=0x40100108:{0x3F800000|0|0x41000000}
PON_FUNC(0x00150486) bool MMVec3Less(const Vec3& a, const Vec3& b) {
    if (a.x != b.x)
        return a.x < b.x;
    if (a.y != b.y)
        return a.y < b.y;
    if (a.z != b.z)
        return a.z < b.z;
    return false;
}

// The implicit copy constructor (also the assignment, identical code).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001504E3) MMVertex::MMVertex(const MMVertex& other) {
    pos.x = other.pos.x;
    pos.y = other.pos.y;
    pos.z = other.pos.z;
    normal.x = other.normal.x;
    normal.y = other.normal.y;
    normal.z = other.normal.z;
    s = other.s;
    t = other.t;
    tangent.x = other.tangent.x;
    tangent.y = other.tangent.y;
    tangent.z = other.tangent.z;
    binormal.x = other.binormal.x;
    binormal.y = other.binormal.y;
    binormal.z = other.binormal.z;
}

// Two triangles' vectors may be averaged when their directions are within the
// crease angle (cosine), or when both are zero. The vectors are normalized
// first, and a zero vector normalizes to (0, 0, 1), so only vectors whose
// length overflows (scaled to zero) pass the zero test.
// PON_FIXTURE checker: conv=thiscall args=0x40000100,0x40100100,0x40200100 ret=bool seeds=256
// PON_FIXTURE checker: execute=0x00023E46 stub=0x0008328E:{0|1|1} deref=0x0008328E:ecx:12
// PON_FIXTURE checker: poke=0x40200100:{0x3F000000|0xBF800000|0x3F800000|0x7FC00000|0x3F7FFFFF|0x3F800001}
// Components picked so that the two vectors are often equal and the dot of
// (0.1, 0.2, 3) or (0.1, 0.2, 0.2) with itself straddles 1.0 depending on the
// association order (0x3F7FFFFF vs 1.0, 0x3F800001 vs 1.0).
// PON_FIXTURE vecA: {0x3DCCCCCD|0x3F800000}
// PON_FIXTURE vecB: {0x3E4CCCCD|0}
// PON_FIXTURE vecC: {0x40400000|0x3E4CCCCD|0x3DCCCCCD}
// PON_TEST: use=checker seeds=1024
// PON_TEST: poke=0x40000118:use=vecA poke=0x4000011C:use=vecB poke=0x40000120:use=vecC
// PON_TEST: poke=0x40100118:use=vecA poke=0x4010011C:use=vecB poke=0x40100120:use=vecC
PON_FUNC(0x0015053E) bool CanSmoothTangentsChecker::CanSmooth(MMTriangle* t1, MMTriangle* t2,
                                                             const f32& minCreaseAngle) {
    Vec3 a = t1->tangent;
    Vec3 b = t2->tangent;
    a.Normalize_00023E46();
    b.Normalize_00023E46();
    if (a.z * b.z + a.y * b.y + a.x * b.x >= minCreaseAngle)
        return true;
    return Vec3_IsNear(&a, &g_vec3Zero_0030BFC0) && Vec3_IsNear(&b, &g_vec3Zero_0030BFC0);
}

// PON_TEST: use=checker seeds=1024
// PON_TEST: poke=0x40000124:use=vecA poke=0x40000128:use=vecB poke=0x4000012C:use=vecC
// PON_TEST: poke=0x40100124:use=vecA poke=0x40100128:use=vecB poke=0x4010012C:use=vecC
PON_FUNC(0x001505F7) bool CanSmoothBinormalsChecker::CanSmooth(MMTriangle* t1, MMTriangle* t2,
                                                              const f32& minCreaseAngle) {
    Vec3 a = t1->binormal;
    Vec3 b = t2->binormal;
    a.Normalize_00023E46();
    b.Normalize_00023E46();
    if (a.z * b.z + a.y * b.y + a.x * b.x >= minCreaseAngle)
        return true;
    return Vec3_IsNear(&a, &g_vec3Zero_0030BFC0) && Vec3_IsNear(&b, &g_vec3Zero_0030BFC0);
}

// Whether the edge (p0, p1) is an edge of the triangle (triA, triB, triC), in
// either direction (vertex indices).
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100,0x40300100,0x40400100 ret=bool seeds=512
// PON_TEST: poke=0x40000100:{0|1|2} poke=0x40100100:{0|1|2|3} poke=0x40200100:{0|1|2} poke=0x40300100:{0|1|2|3}
// PON_TEST: poke=0x40400100:{0|1|2}
PON_FUNC(0x001506B0) bool MeshMender::TriHasEdge(const u32& p0, const u32& p1, const u32& triA, const u32& triB,
                                                 const u32& triC) {
    return (p0 == triB && p1 == triA) || (p0 == triA && p1 == triB) || (p0 == triB && p1 == triC) ||
           (p0 == triC && p1 == triB) || (p0 == triC && p1 == triA) || (p0 == triA && p1 == triC);
}

// The same with positions compared within 0.0001 per axis.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=bool seeds=512 stub=0x0008328E:{0|1}
PON_FUNC(0x0015070E) bool MeshMender::TriHasEdge(const Vec3& p0, const Vec3& p1, const Vec3& triA, const Vec3& triB,
                                                 const Vec3& triC) {
    return (Vec3_IsNear(&p0, &triB) && Vec3_IsNear(&p1, &triA)) ||
           (Vec3_IsNear(&p0, &triA) && Vec3_IsNear(&p1, &triB)) ||
           (Vec3_IsNear(&p0, &triB) && Vec3_IsNear(&p1, &triC)) ||
           (Vec3_IsNear(&p0, &triC) && Vec3_IsNear(&p1, &triB)) ||
           (Vec3_IsNear(&p0, &triC) && Vec3_IsNear(&p1, &triA)) ||
           (Vec3_IsNear(&p0, &triA) && Vec3_IsNear(&p1, &triC));
}

// Whether two triangles share an edge by vertex index (the existing splits are
// respected). The indices are copied to locals first; `verts` is unused.
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,ptr ret=bool seeds=512 execute=0x001506B0
// PON_TEST: deref=0x001506B0:0:4 deref=0x001506B0:1:4 deref=0x001506B0:2:4 deref=0x001506B0:3:4 deref=0x001506B0:4:4
// PON_TEST: poke=0x40000100:{0|1|2} poke=0x40000104:{1|2|5} poke=0x40000108:{2|0|7}
// PON_TEST: poke=0x40100100:{0|1|2|5} poke=0x40100104:{1|2|0} poke=0x40100108:{2|7|1}
PON_FUNC(0x001507CC) bool MeshMender::SharesEdgeRespectSplits(MMTriangle* t1, MMTriangle* t2,
                                                              MMVector<MMVertex>& verts) {
    u32 a0 = t1->indices[0];
    u32 a1 = t1->indices[1];
    u32 a2 = t1->indices[2];
    u32 b0 = t2->indices[0];
    u32 b1 = t2->indices[1];
    u32 b2 = t2->indices[2];
    return TriHasEdge(a1, a0, b0, b1, b2) || TriHasEdge(a0, a2, b0, b1, b2) || TriHasEdge(a2, a1, b0, b1, b2);
}

// The texture-space gradients of a triangle: tangent = d(pos)/ds and
// binormal = d(pos)/dt, scaled by 1 / det of the texture edges (1 when
// |det| <= 0.0001; a NaN det divides).
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100,0x40300100,0x40400100 ret=void seeds=256
// PON_TEST: poke=0x40000100:float poke=0x40000104:float poke=0x40000108:float poke=0x40000118:float poke=0x4000011C:float
// PON_TEST: poke=0x40100100:float poke=0x40100104:float poke=0x40100108:float poke=0x40100118:{0x3F800000|0x3F000000|0x3C23D70A|0x38D1B717|0x38D1B718}
// PON_TEST: poke=0x4010011C:{0|0x3F800000|0x3E800000} poke=0x40200100:float poke=0x40200104:float poke=0x40200108:float
// PON_TEST: poke=0x40200118:{0|0x3F800000|0x3E800000} poke=0x4020011C:{0x3F800000|0x3F000000|0x3C23D70A|0x38D1B717}
PON_FUNC(0x00150864) void MeshMender::GetGradients(const MMVertex& v0, const MMVertex& v1, const MMVertex& v2,
                                                   Vec3& tangent, Vec3& binormal) {
    f32 e1x = v1.pos.x - v0.pos.x;
    f32 s2 = v2.s - v0.s;
    f32 t2 = v2.t - v0.t;
    f32 t1 = v1.t - v0.t;
    f32 e1y = v1.pos.y - v0.pos.y;
    f32 e1z = v1.pos.z - v0.pos.z;
    f32 e2x = v2.pos.x - v0.pos.x;
    f32 e2y = v2.pos.y - v0.pos.y;
    f32 e2z = v2.pos.z - v0.pos.z;
    f32 s1 = v1.s - v0.s;
    f32 det = t2 * s1 - s2 * t1;
    f32 scale = 1.0f;
    if (!(fabs((f64)det) <= (f64)0.0001f))
        scale = 1.0f / det;
    tangent.x = (e1x * t2 - e2x * t1) * scale;
    tangent.y = (e1y * t2 - e2y * t1) * scale;
    tangent.z = (e1z * t2 - e2z * t1) * scale;
    binormal.x = (e2x * s1 - e1x * s2) * scale;
    binormal.y = (e2y * s1 - e1y * s2) * scale;
    binormal.z = (e2z * s1 - e1z * s2) * scale;
}

// ==== library instances (1) ====================================================================================

// ---- generic bodies -------------------------------------------------------------------------------------------
// The members of the two tree instances share their code; each instance's
// specialization below holds the whole body (forced inline helpers), as each
// MSVC instance does, and calls the other members out of line.
#define MM_INLINE inline __attribute__((always_inline))

namespace MMTreeImpl {

template <class V>
MM_INLINE void Inc(MMTreeIter<V>* it) {
    if (it->m_node->isnil)
        return;   // end() stays
    if (!it->m_node->right->isnil) {
        MMTreeNode<V>* node = it->m_node->right;   // the smallest node of the right subtree
        while (!node->left->isnil)
            node = node->left;
        it->m_node = node;
    } else {
        MMTreeNode<V>* parent;   // climb while coming from a right child
        while (!(parent = it->m_node->parent)->isnil && it->m_node == parent->right)
            it->m_node = parent;
        it->m_node = parent;
    }
}

template <class V>
MM_INLINE void Dec(MMTreeIter<V>* it) {
    if (it->m_node->isnil) {
        it->m_node = it->m_node->right;   // end(): the rightmost node
    } else if (!it->m_node->left->isnil) {
        MMTreeNode<V>* node = it->m_node->left;   // the largest node of the left subtree
        while (!node->right->isnil)
            node = node->right;
        it->m_node = node;
    } else {
        MMTreeNode<V>* parent;   // climb while coming from a left child
        while (!(parent = it->m_node->parent)->isnil && it->m_node == parent->left)
            it->m_node = parent;
        if (!parent->isnil)
            it->m_node = parent;
    }
}

template <class V>
MM_INLINE void Lrotate(MMTree<V>* t, MMTreeNode<V>* where) {
    MMTreeNode<V>* node = where->right;
    where->right = node->left;
    if (!node->left->isnil)
        node->left->parent = where;
    node->parent = where->parent;
    if (where == t->m_head->parent)
        t->m_head->parent = node;
    else if (where == where->parent->left)
        where->parent->left = node;
    else
        where->parent->right = node;
    node->left = where;
    where->parent = node;
}

template <class V>
MM_INLINE void Rrotate(MMTree<V>* t, MMTreeNode<V>* where) {
    MMTreeNode<V>* node = where->left;
    where->left = node->right;
    if (!node->right->isnil)
        node->right->parent = where;
    node->parent = where->parent;
    if (where == t->m_head->parent)
        t->m_head->parent = node;
    else if (where == where->parent->right)
        where->parent->right = node;
    else
        where->parent->left = node;
    node->right = where;
    where->parent = node;
}

// The first node whose key is not less than `key`.
template <class V>
MM_INLINE MMTreeNode<V>* Lbound(const MMTree<V>* t, const typename MMTreeTraits<V>::Key& key) {
    MMTreeNode<V>* node = t->m_head->parent;
    MMTreeNode<V>* where = t->m_head;
    while (!node->isnil) {
        if (MMTreeTraits<V>::less(MMTreeTraits<V>::key(node->value), key)) {
            node = node->right;
        } else {
            where = node;
            node = node->left;
        }
    }
    return where;
}

// end() unless the key is there.
template <class V>
MM_INLINE MMTreeIter<V>* Find(MMTree<V>* t, MMTreeIter<V>* ret, const typename MMTreeTraits<V>::Key& key) {
    MMTreeIter<V> where = {t->_Lbound(key)};
    if (where.m_node == t->m_head || MMTreeTraits<V>::less(key, MMTreeTraits<V>::key(where.m_node->value)))
        ret->m_node = t->m_head;
    else
        *ret = where;
    return ret;
}

// The head node: links NULL (each constructed with a null-checked placement
// new; only the first check can fail), black, not nil (_Init sets that).
template <class V>
MM_INLINE MMTreeNode<V>* BuyHead() {
    MMTreeNode<V>* node = (MMTreeNode<V>*)::operator new(sizeof(MMTreeNode<V>));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes new(size) is never NULL
    if (node != NULL)
        node->left = NULL;
    node->parent = NULL;
    node->right = NULL;
    node->color = MM_BLACK;
    node->isnil = 0;
    return node;
}

template <class V>
MM_INLINE void Init(MMTree<V>* t) {
    t->m_head = t->_Buynode();
    t->m_head->isnil = 1;
    t->m_head->parent = t->m_head;
    t->m_head->left = t->m_head;
    t->m_head->right = t->m_head;
    t->m_size = 0;
}

template <class V>
MM_INLINE void Clear(MMTree<V>* t) {
    t->_Erase(t->m_head->parent);
    t->m_head->parent = t->m_head;
    t->m_size = 0;
    t->m_head->left = t->m_head;
    t->m_head->right = t->m_head;
}

template <class V>
MM_INLINE void Tidy(MMTree<V>* t) {
    MMTreeIter<V> ignored;
    t->erase(&ignored, t->begin(), t->end());
    operator delete(t->m_head);
    t->m_head = NULL;
    t->m_size = 0;
}

// erase(first, last): clears at once when the range is everything.
template <class V>
MM_INLINE MMTreeIter<V>* EraseRange(MMTree<V>* t, MMTreeIter<V>* ret, MMTreeIter<V> first, MMTreeIter<V> last) {
    if (first.m_node == t->m_head->left && last.m_node == t->m_head) {
        t->clear();
        ret->m_node = t->m_head->left;
        return ret;
    }
    while (first.m_node != last.m_node) {
        MMTreeIter<V> where = first;
        first._Inc();
        MMTreeIter<V> ignored;
        t->erase(&ignored, where);
    }
    *ret = first;
    return ret;
}


// _Insert(addLeft, where, value): links a new red node below `where` (left or
// right) and rebalances.
template <class V>
MM_INLINE MMTreeIter<V>* Insert(MMTree<V>* t, MMTreeIter<V>* ret, bool addLeft, MMTreeNode<V>* where,
                                const V& value) {
    typedef MMTreeNode<V> Node;
    if (MMTreeTraits<V>::max_size() - 1 <= t->m_size)
        DkThrow<std::length_error>("map/set<T> too long", &g_throwInfo_length_error);
    Node* newNode = t->_Buynode(t->m_head, where, t->m_head, value, MM_RED);
    t->m_size++;
    if (where == t->m_head) {   // first node
        t->m_head->parent = newNode;
        t->m_head->left = newNode;
        t->m_head->right = newNode;
    } else if (addLeft) {
        where->left = newNode;
        if (where == t->m_head->left)
            t->m_head->left = newNode;
    } else {
        where->right = newNode;
        if (where == t->m_head->right)
            t->m_head->right = newNode;
    }

    for (Node* node = newNode; node->parent->color == MM_RED;) {
        if (node->parent == node->parent->parent->left) {
            Node* uncle = node->parent->parent->right;
            if (uncle->color == MM_RED) {
                node->parent->color = MM_BLACK;
                uncle->color = MM_BLACK;
                node->parent->parent->color = MM_RED;
                node = node->parent->parent;
            } else {
                if (node == node->parent->right) {
                    node = node->parent;
                    t->_Lrotate(node);
                }
                node->parent->color = MM_BLACK;
                node->parent->parent->color = MM_RED;
                t->_Rrotate(node->parent->parent);
            }
        } else {
            Node* uncle = node->parent->parent->left;
            if (uncle->color == MM_RED) {
                node->parent->color = MM_BLACK;
                uncle->color = MM_BLACK;
                node->parent->parent->color = MM_RED;
                node = node->parent->parent;
            } else {
                if (node == node->parent->left) {
                    node = node->parent;
                    t->_Rrotate(node);
                }
                node->parent->color = MM_BLACK;
                node->parent->parent->color = MM_RED;
                t->_Lrotate(node->parent->parent);
            }
        }
    }
    t->m_head->parent->color = MM_BLACK;   // the root is black
    ret->m_node = newNode;
    return ret;
}


// What erase(where) destroys inline before freeing a node.
MM_INLINE void DestroyErased(MMTreeNode<u32>*) {}
MM_INLINE void DestroyErased(MMTreeNode<MMVertexChildren>* node) {
    node->value.~MMVertexChildren();
}

// erase(where): unlinks the node, rebalances, frees it and returns its
// successor. Erasing end() throws out_of_range.
template <class V>
MM_INLINE MMTreeIter<V>* EraseWhere(MMTree<V>* t, MMTreeIter<V>* ret, MMTreeIter<V> where) {
    typedef MMTreeNode<V> Node;
    Node* erased = where.m_node;
    if (erased->isnil)
        DkThrow<std::out_of_range>("invalid map/set<T> iterator", &g_throwInfo_out_of_range);
    where._Inc();

    Node* fix;         // the node taking the erased node's place
    Node* fixParent;
    Node* node = erased;
    if (node->left->isnil)
        fix = node->right;
    else if (node->right->isnil)
        fix = node->left;
    else {
        node = where.m_node;     // two children: splice in the successor
        fix = node->right;
    }

    if (node == erased) {        // at most one child
        fixParent = erased->parent;
        if (!fix->isnil)
            fix->parent = fixParent;
        if (t->m_head->parent == erased)
            t->m_head->parent = fix;
        else if (fixParent->left == erased)
            fixParent->left = fix;
        else
            fixParent->right = fix;
        if (t->m_head->left == erased) {
            if (fix->isnil)
                t->m_head->left = fixParent;
            else {
                Node* min = fix;
                while (!min->left->isnil)
                    min = min->left;
                t->m_head->left = min;
            }
        }
        if (t->m_head->right == erased) {
            if (fix->isnil)
                t->m_head->right = fixParent;
            else {
                Node* max = fix;
                while (!max->right->isnil)
                    max = max->right;
                t->m_head->right = max;
            }
        }
    } else {                     // the successor takes the erased node's place
        erased->left->parent = node;
        node->left = erased->left;
        if (node == erased->right)
            fixParent = node;
        else {
            fixParent = node->parent;
            if (!fix->isnil)
                fix->parent = fixParent;
            fixParent->left = fix;
            node->right = erased->right;
            erased->right->parent = node;
        }
        if (t->m_head->parent == erased)
            t->m_head->parent = node;
        else if (erased->parent->left == erased)
            erased->parent->left = node;
        else
            erased->parent->right = node;
        node->parent = erased->parent;
        char color = node->color;
        node->color = erased->color;
        erased->color = color;
    }

    if (erased->color == MM_BLACK) {   // a black node is gone: rebalance
        for (; fix != t->m_head->parent && fix->color == MM_BLACK; fix = fixParent, fixParent = fix->parent) {
            if (fix == fixParent->left) {
                Node* sibling = fixParent->right;
                if (sibling->color == MM_RED) {
                    sibling->color = MM_BLACK;
                    fixParent->color = MM_RED;
                    t->_Lrotate(fixParent);
                    sibling = fixParent->right;
                }
                if (sibling->isnil) {
                    // (cannot happen in a valid tree) climb
                } else if (sibling->left->color == MM_BLACK && sibling->right->color == MM_BLACK) {
                    sibling->color = MM_RED;
                } else {
                    if (sibling->right->color == MM_BLACK) {
                        sibling->left->color = MM_BLACK;
                        sibling->color = MM_RED;
                        t->_Rrotate(sibling);
                        sibling = fixParent->right;
                    }
                    sibling->color = fixParent->color;
                    fixParent->color = MM_BLACK;
                    sibling->right->color = MM_BLACK;
                    t->_Lrotate(fixParent);
                    break;
                }
            } else {
                Node* sibling = fixParent->left;
                if (sibling->color == MM_RED) {
                    sibling->color = MM_BLACK;
                    fixParent->color = MM_RED;
                    t->_Rrotate(fixParent);
                    sibling = fixParent->left;
                }
                if (sibling->isnil) {
                    // (cannot happen in a valid tree) climb
                } else if (sibling->right->color == MM_BLACK && sibling->left->color == MM_BLACK) {
                    sibling->color = MM_RED;
                } else {
                    if (sibling->left->color == MM_BLACK) {
                        sibling->right->color = MM_BLACK;
                        sibling->color = MM_RED;
                        t->_Lrotate(sibling);
                        sibling = fixParent->left;
                    }
                    sibling->color = fixParent->color;
                    fixParent->color = MM_BLACK;
                    sibling->left->color = MM_BLACK;
                    t->_Rrotate(fixParent);
                    break;
                }
            }
        }
        fix->color = MM_BLACK;
    }

    DestroyErased(erased);
    operator delete(erased);
    if (0 < t->m_size)
        --t->m_size;
    *ret = where;
    return ret;
}

// insert(value): pair<iterator, bool>; an equal key is not inserted again.
template <class V>
MM_INLINE MMTreePairIb<V>* InsertValue(MMTree<V>* t, MMTreePairIb<V>* ret, const V& value) {
    typedef MMTreeTraits<V> Tr;
    MMTreeNode<V>* tryNode = t->m_head->parent;
    MMTreeNode<V>* whereNode = t->m_head;
    bool addLeft = true;
    while (!tryNode->isnil) {
        whereNode = tryNode;
        addLeft = Tr::less(Tr::key(value), Tr::key(tryNode->value));
        tryNode = addLeft ? tryNode->left : tryNode->right;
    }
    MMTreeIter<V> where = {whereNode};
    MMTreeIter<V> inserted;
    if (addLeft) {
        if (where.m_node == t->m_head->left) {   // begin()
            ret->first = *t->_Insert(&inserted, true, whereNode, value);
            ret->second = true;
            return ret;
        }
        where._Dec();
    }
    if (Tr::less(Tr::key(where.m_node->value), Tr::key(value))) {
        ret->first = *t->_Insert(&inserted, addLeft, whereNode, value);
        ret->second = true;
        return ret;
    }
    ret->first = where;
    ret->second = false;
    return ret;
}

}  // namespace MMTreeImpl

namespace MMVectorImpl {

// The element destruction before a buffer is freed: an empty loop for
// trivially destructible elements (kept by MSVC, no effect), the out-of-line
// _Destroy for vectors.
template <class T>
MM_INLINE void DestroyRange(MMVector<T>* v) {}
MM_INLINE void DestroyRange(MMVector<MMVector<u32> >* v) {
    MM_Destroy(v->m_first, v->m_last, v->m_alval);
}

// _Insert_n(where, count, value) of the element-wise instances. The value is
// copied first (it may be an element).
template <class T>
MM_INLINE void InsertN(MMVector<T>* v, T* where, u32 count, const T& value) {
    T tmp = value;
    u32 cap = v->capacity();
    if (count == 0)
        return;
    if (MMVector<T>::max_size() - v->size() < count)
        v->_Xlen();
    if (cap < v->size() + count) {
        cap = MMVector<T>::max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < v->size() + count)
            cap = v->size() + count;
        T* newVec = (T*)::operator new(cap * sizeof(T));
        // try: (catch block: frees newVec and rethrows)
        T* ptr = MM_Uninitialized_copy(v->m_first, where, newVec, v->m_alval);
        ptr = v->_Ufill(ptr, count, tmp);
        MM_Uninitialized_copy(where, v->m_last, ptr, v->m_alval);
        count += v->size();
        if (v->m_first != 0) {
            DestroyRange(v);
            ::operator delete(v->m_first);
        }
        v->m_end = newVec + cap;
        v->m_last = newVec + count;
        v->m_first = newVec;
    } else if ((u32)(v->m_last - where) < count) {
        // the new elements reach past the old end
        MM_Uninitialized_copy(where, v->m_last, where + count, v->m_alval);
        // try: (catch block: destroys the moved elements and rethrows)
        v->_Ufill(v->m_last, count - (v->m_last - where), tmp);
        v->m_last += count;
        MM_fill(where, v->m_last - count, tmp);
    } else {
        T* oldEnd = v->m_last;
        v->m_last = MM_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, v->m_alval);
        MM_copy_backward(where, oldEnd - count, oldEnd);
        MM_fill(where, where + count, tmp);
    }
}

// insert(where, value): returns an iterator to the new element.
template <class T>
MM_INLINE T** Insert(MMVector<T>* v, T** ret, T* where, const T& value) {
    u32 off = v->size() == 0 ? 0 : where - v->m_first;
    v->_Insert_n(where, 1, value);
    *ret = v->m_first + off;
    return ret;
}

// push_back(value): constructs in place when there is room.
template <class T>
MM_INLINE void PushBack(MMVector<T>* v, const T& value) {
    if (v->size() < v->capacity()) {
        v->m_last = v->_Ufill(v->m_last, 1, value);
    } else {
        T* ignored;
        v->insert(&ignored, v->m_last, value);
    }
}

}  // namespace MMVectorImpl

// ---- vector sizes ---------------------------------------------------------------------------------------------
// PON_FIXTURE vec: conv=thiscall ret=int poke=0x4F000104:{0|0x4D000000|0x4D000000}
// size(): the element count of [first, last) (0 without a buffer).
// PON_TEST: use=vec poke=0x4F000108:{0x4D000000|0x4D0000F0|0x4D003C00}
template <> PON_FUNC(0x00150A10) u32 MMVector<MMTriangle>::size() const {
    return m_first == 0 ? 0 : m_last - m_first;
}

// PON_TEST: use=vec poke=0x4F000108:{0x4D000000|0x4D000010|0x4D001000}
template <> PON_FUNC(0x00150A26) u32 MMVector<MMVector<u32> >::size() const {
    return m_first == 0 ? 0 : m_last - m_first;
}

// PON_TEST: use=vec poke=0x4F000108:{0x4D000000|0x4D0000E0|0x4D003800}
template <> PON_FUNC(0x00150A39) u32 MMVector<MMVertex>::size() const {
    return m_first == 0 ? 0 : m_last - m_first;
}

// capacity(): the element count of [first, end).
// PON_TEST: use=vec poke=0x4F00010C:{0x4D000000|0x4D0000F0|0x4D003C00}
template <> PON_FUNC(0x00150A4F) u32 MMVector<MMTriangle>::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// PON_TEST: use=vec poke=0x4F00010C:{0x4D000000|0x4D000010|0x4D001000}
template <> PON_FUNC(0x00150A65) u32 MMVector<MMVector<u32> >::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// PON_TEST: use=vec poke=0x4F00010C:{0x4D000000|0x4D00000C|0x4D000C00}
template <> PON_FUNC(0x00150A78) u32 MMVector<Vec3>::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// PON_TEST: use=vec poke=0x4F000108:{0x4D000000|0x4D00000C|0x4D000C00}
template <> PON_FUNC(0x00150A8E) u32 MMVector<Vec3>::size() const {
    return m_first == 0 ? 0 : m_last - m_first;
}

// PON_TEST: use=vec poke=0x4F00010C:{0x4D000000|0x4D0000E0|0x4D003800}
template <> PON_FUNC(0x00150AA4) u32 MMVector<MMVertex>::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// The implicit copy constructor: the index array is copied as a block, the
// flag as a byte (its padding is not copied).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00150ABA) MMTriangle::MMTriangle(const MMTriangle& other) {
    indices[0] = other.indices[0];
    indices[1] = other.indices[1];
    indices[2] = other.indices[2];
    normal.x = other.normal.x;
    normal.y = other.normal.y;
    normal.z = other.normal.z;
    tangent.x = other.tangent.x;
    tangent.y = other.tangent.y;
    tangent.z = other.tangent.z;
    binormal.x = other.binormal.x;
    binormal.y = other.binormal.y;
    binormal.z = other.binormal.z;
    handled = other.handled;
    group = other.group;
    myID = other.myID;
}

// ---- tree fixtures --------------------------------------------------------------------------------------------
// A binary search tree of 13 nodes (plus head, black and nil), node n at
// base + n * 0x100 with links (left, parent, right) and a colour picked per seed
// (red 0 / black 1), so that erasing or inserting at different nodes takes every
// branch of the red-black fix-ups. In key order:
// L(4) R2(6) R1(5) P(2) X(1) S1(8) S(7) S2(9) Y(3) Q1(B) Q2(C) Q3(E) M(A).
//              X
//         P          Y
//       L         S     M
//         R1    S1 S2  Q1
//       R2               Q2
//                          Q3
// The head's root / leftmost / rightmost are picked too (X or P, L or R2, M or
// Q3), to reach the root and leftmost/rightmost updates of every shape.
// "settree": set<u32> nodes (0x14 bytes, colour at +0x10) at 0x4A000000, keys
// 10, 20, ... 130 in key order; "maptree": map nodes (0x2C bytes, colour at
// +0x28) at 0x4B000000, keys (1, 0, 0) ... (13, 0, 0).
// PON_FIXTURE settree: poke=0x4A000000:{0x4A000400|0x4A000600} poke=0x4A000004:{0x4A000100|0x4A000200} poke=0x4A000008:{0x4A000A00|0x4A000E00} poke=0x4A000010:0x101
// PON_FIXTURE settree: poke=0x4A000100:0x4A000200 poke=0x4A000104:0x4A000000 poke=0x4A000108:0x4A000300 poke=0x4A000110:{0|1} poke=0x4A00010C:50
// PON_FIXTURE settree: poke=0x4A000200:0x4A000400 poke=0x4A000204:0x4A000100 poke=0x4A000208:0x4A000000 poke=0x4A000210:{0|1} poke=0x4A00020C:40
// PON_FIXTURE settree: poke=0x4A000300:0x4A000700 poke=0x4A000304:0x4A000100 poke=0x4A000308:0x4A000A00 poke=0x4A000310:{0|1} poke=0x4A00030C:90
// PON_FIXTURE settree: poke=0x4A000400:0x4A000000 poke=0x4A000404:0x4A000200 poke=0x4A000408:0x4A000500 poke=0x4A000410:{0|1} poke=0x4A00040C:10
// PON_FIXTURE settree: poke=0x4A000500:0x4A000600 poke=0x4A000504:0x4A000400 poke=0x4A000508:0x4A000000 poke=0x4A000510:{0|1} poke=0x4A00050C:30
// PON_FIXTURE settree: poke=0x4A000600:0x4A000000 poke=0x4A000604:0x4A000500 poke=0x4A000608:0x4A000000 poke=0x4A000610:{0|1} poke=0x4A00060C:20
// PON_FIXTURE settree: poke=0x4A000700:0x4A000800 poke=0x4A000704:0x4A000300 poke=0x4A000708:0x4A000900 poke=0x4A000710:{0|1} poke=0x4A00070C:70
// PON_FIXTURE settree: poke=0x4A000800:0x4A000000 poke=0x4A000804:0x4A000700 poke=0x4A000808:0x4A000000 poke=0x4A000810:{0|1} poke=0x4A00080C:60
// PON_FIXTURE settree: poke=0x4A000900:0x4A000000 poke=0x4A000904:0x4A000700 poke=0x4A000908:0x4A000000 poke=0x4A000910:{0|1} poke=0x4A00090C:80
// PON_FIXTURE settree: poke=0x4A000A00:0x4A000B00 poke=0x4A000A04:0x4A000300 poke=0x4A000A08:0x4A000000 poke=0x4A000A10:{0|1} poke=0x4A000A0C:130
// PON_FIXTURE settree: poke=0x4A000B00:0x4A000000 poke=0x4A000B04:0x4A000A00 poke=0x4A000B08:0x4A000C00 poke=0x4A000B10:{0|1} poke=0x4A000B0C:100
// PON_FIXTURE settree: poke=0x4A000C00:0x4A000000 poke=0x4A000C04:0x4A000B00 poke=0x4A000C08:0x4A000E00 poke=0x4A000C10:{0|1} poke=0x4A000C0C:110
// PON_FIXTURE settree: poke=0x4A000E00:0x4A000000 poke=0x4A000E04:0x4A000C00 poke=0x4A000E08:0x4A000000 poke=0x4A000E10:{0|1} poke=0x4A000E0C:120
// PON_FIXTURE maptree: poke=0x4B000000:{0x4B000400|0x4B000600} poke=0x4B000004:{0x4B000100|0x4B000200} poke=0x4B000008:{0x4B000A00|0x4B000E00} poke=0x4B000028:0x101
// PON_FIXTURE maptree: poke=0x4B000100:0x4B000200 poke=0x4B000104:0x4B000000 poke=0x4B000108:0x4B000300 poke=0x4B000128:{0|1} poke=0x4B00010C:0x40A00000 poke=0x4B000110:0 poke=0x4B000114:0
// PON_FIXTURE maptree: poke=0x4B000200:0x4B000400 poke=0x4B000204:0x4B000100 poke=0x4B000208:0x4B000000 poke=0x4B000228:{0|1} poke=0x4B00020C:0x40800000 poke=0x4B000210:0 poke=0x4B000214:0
// PON_FIXTURE maptree: poke=0x4B000300:0x4B000700 poke=0x4B000304:0x4B000100 poke=0x4B000308:0x4B000A00 poke=0x4B000328:{0|1} poke=0x4B00030C:0x41100000 poke=0x4B000310:0 poke=0x4B000314:0
// PON_FIXTURE maptree: poke=0x4B000400:0x4B000000 poke=0x4B000404:0x4B000200 poke=0x4B000408:0x4B000500 poke=0x4B000428:{0|1} poke=0x4B00040C:0x3F800000 poke=0x4B000410:0 poke=0x4B000414:0
// PON_FIXTURE maptree: poke=0x4B000500:0x4B000600 poke=0x4B000504:0x4B000400 poke=0x4B000508:0x4B000000 poke=0x4B000528:{0|1} poke=0x4B00050C:0x40400000 poke=0x4B000510:0 poke=0x4B000514:0
// PON_FIXTURE maptree: poke=0x4B000600:0x4B000000 poke=0x4B000604:0x4B000500 poke=0x4B000608:0x4B000000 poke=0x4B000628:{0|1} poke=0x4B00060C:0x40000000 poke=0x4B000610:0 poke=0x4B000614:0
// PON_FIXTURE maptree: poke=0x4B000700:0x4B000800 poke=0x4B000704:0x4B000300 poke=0x4B000708:0x4B000900 poke=0x4B000728:{0|1} poke=0x4B00070C:0x40E00000 poke=0x4B000710:0 poke=0x4B000714:0
// PON_FIXTURE maptree: poke=0x4B000800:0x4B000000 poke=0x4B000804:0x4B000700 poke=0x4B000808:0x4B000000 poke=0x4B000828:{0|1} poke=0x4B00080C:0x40C00000 poke=0x4B000810:0 poke=0x4B000814:0
// PON_FIXTURE maptree: poke=0x4B000900:0x4B000000 poke=0x4B000904:0x4B000700 poke=0x4B000908:0x4B000000 poke=0x4B000928:{0|1} poke=0x4B00090C:0x41000000 poke=0x4B000910:0 poke=0x4B000914:0
// PON_FIXTURE maptree: poke=0x4B000A00:0x4B000B00 poke=0x4B000A04:0x4B000300 poke=0x4B000A08:0x4B000000 poke=0x4B000A28:{0|1} poke=0x4B000A0C:0x41500000 poke=0x4B000A10:0 poke=0x4B000A14:0
// PON_FIXTURE maptree: poke=0x4B000B00:0x4B000000 poke=0x4B000B04:0x4B000A00 poke=0x4B000B08:0x4B000C00 poke=0x4B000B28:{0|1} poke=0x4B000B0C:0x41200000 poke=0x4B000B10:0 poke=0x4B000B14:0
// PON_FIXTURE maptree: poke=0x4B000C00:0x4B000000 poke=0x4B000C04:0x4B000B00 poke=0x4B000C08:0x4B000E00 poke=0x4B000C28:{0|1} poke=0x4B000C0C:0x41300000 poke=0x4B000C10:0 poke=0x4B000C14:0
// PON_FIXTURE maptree: poke=0x4B000E00:0x4B000000 poke=0x4B000E04:0x4B000C00 poke=0x4B000E08:0x4B000000 poke=0x4B000E28:{0|1} poke=0x4B000E0C:0x41400000 poke=0x4B000E10:0 poke=0x4B000E14:0
// Any node of the trees, or the head.
// PON_FIXTURE setnode: {0x4A000000|0x4A000100|0x4A000200|0x4A000300|0x4A000400|0x4A000500|0x4A000600|0x4A000700|0x4A000800|0x4A000900|0x4A000A00|0x4A000B00|0x4A000C00|0x4A000E00}
// PON_FIXTURE mapnode: {0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000500|0x4B000600|0x4B000700|0x4B000800|0x4B000900|0x4B000A00|0x4B000B00|0x4B000C00|0x4B000E00}
// "set" / "map": `this` is a tree with that head; the iterator steps and
// rotations (pure functions of the links) run for real.
// PON_FIXTURE set: use=settree poke=0x4F000104:0x4A000000 poke=0x4F000108:{0|12|0x3FFFFFFD|0x3FFFFFFE} execute=0x00150EE6,0x00150F94,0x00150E60,0x00150EA2
// PON_FIXTURE map: use=maptree poke=0x4F000104:0x4B000000 poke=0x4F000108:{0|12|0x9249247|0x9249248} execute=0x00150F1C,0x00150B86,0x00150F52,0x00150B16,0x00150486
// Keys between and around the trees' keys.
// PON_FIXTURE setkey: {5|10|15|50|55|130|131|0xFFFFFFFF}
// PON_FIXTURE mapkey: {0|0x3F800000|0x3FC00000|0x40A00000|0x40B00000|0x41500000|0x41600000|0x7FC00000}

// ---- map<Vec3, vector<u32>> / set<u32> members (1) --------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void seeds=256 use=map args=use=mapnode
template <> PON_FUNC(0x00150B16) void MMTree<MMVertexChildren>::_Rrotate(Node* where) {
    MMTreeImpl::Rrotate(this, where);
}

// The set's node constructor.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr
template <> PON_FUNC(0x00150B5A) MMTreeNode<u32>::MMTreeNode(MMTreeNode* l, MMTreeNode* p, MMTreeNode* r,
                                                            const u32& v, char c)
    : left(l), parent(p), right(r), value(v), color(c), isnil(0) {}

// PON_TEST: conv=thiscall ret=void seeds=128 use=maptree poke=0x4F000100:use=mapnode
template <> PON_FUNC(0x00150B86) void MMTreeIter<MMVertexChildren>::_Dec() {
    MMTreeImpl::Dec(this);
}

// ---- algorithms (1) ----------------------------------------------------------------------------------------------
// std::fill for positions (the assignment inline).
// PON_TEST: args=ptr,{0x40000100|0x4000010C|0x40000130},ptr ret=void seeds=32
template <> PON_FUNC(0x00150BC5) void MM_fill<Vec3>(Vec3* first, Vec3* last, const Vec3& value) {
    for (; first != last; ++first) {
        first->x = value.x;
        first->y = value.y;
        first->z = value.z;
    }
}

// std::fill for vertices (the assignment out of line).
// PON_TEST: args=ptr,{0x40000100|0x40000138|0x400001A8},ptr ret=void seeds=32
template <> PON_FUNC(0x00150BED) void MM_fill<MMVertex>(MMVertex* first, MMVertex* last, const MMVertex& value) {
    for (; first != last; ++first)
        *first = value;
}

// The implicit assignment: the index array element by element.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00150C0A) MMTriangle& MMTriangle::operator=(const MMTriangle& other) {
    for (int i = 0; i < 3; ++i)
        indices[i] = other.indices[i];
    normal.x = other.normal.x;
    normal.y = other.normal.y;
    normal.z = other.normal.z;
    tangent.x = other.tangent.x;
    tangent.y = other.tangent.y;
    tangent.z = other.tangent.z;
    binormal.x = other.binormal.x;
    binormal.y = other.binormal.y;
    binormal.z = other.binormal.z;
    handled = other.handled;
    group = other.group;
    myID = other.myID;
    return *this;
}

// std::_Copy_backward_opt (element-wise: the tag is never read).
// PON_TEST: args=ptr,{0x40000100|0x4000013C|0x400001B4},0x40200200,int ret=ptr seeds=32
template <> PON_FUNC(0x00150C75) MMTriangle* MM_Copy_backward_opt<MMTriangle>(MMTriangle* first, MMTriangle* last,
                                                                              MMTriangle* dest, MMIterTag) {
    while (first != last)
        *--dest = *--last;
    return dest;
}

// PON_TEST: args=ptr,{0x40000100|0x4000010C|0x40000130},0x40200200,int ret=ptr seeds=32
template <> PON_FUNC(0x00150C9C) Vec3* MM_Copy_backward_opt<Vec3>(Vec3* first, Vec3* last, Vec3* dest, MMIterTag) {
    while (first != last) {
        --dest;
        --last;
        dest->x = last->x;
        dest->y = last->y;
        dest->z = last->z;
    }
    return dest;
}

// PON_TEST: args=ptr,{0x40000100|0x40000138|0x400001A8},0x40200200,int ret=ptr seeds=32
template <> PON_FUNC(0x00150CC7) MMVertex* MM_Copy_backward_opt<MMVertex>(MMVertex* first, MMVertex* last,
                                                                          MMVertex* dest, MMIterTag) {
    while (first != last)
        *--dest = *--last;
    return dest;
}

// The scalar version: one memmove.
// PON_TEST: args=0x40000100,{0x40000100|0x40000104|0x40000140},0x40000180,int ret=ptr seeds=32
template <> PON_FUNC(0x00150CEE) u32* MM_Copy_backward_opt<u32>(u32* first, u32* last, u32* dest, MMIterTag) {
    u32 count = last - first;
    return (u32*)memmove(dest - count, first, count * sizeof(u32));
}

// std::fill_n for 4-byte values (the value is read again for every element).
// PON_TEST: args=ptr,{0|1|3|0x10},ptr ret=void seeds=32
PON_FUNC(0x00150D11) void MM_fill_n(u32* first, u32 count, const u32& value) {
    for (; 0 < count; --count, ++first)
        *first = value;
}

// The allocator's construct for positions (placement new: null-checked).
// PON_TEST: args={0|0x40000100},ptr ret=void
template <> PON_FUNC(0x00150D2C) void MM_Construct<Vec3>(Vec3* ptr, const Vec3& value) {
    if (ptr != NULL) {
        ptr->x = value.x;
        ptr->y = value.y;
        ptr->z = value.z;
    }
}

// PON_TEST: use=checker seeds=1024
// PON_TEST: poke=0x4000010C:use=vecA poke=0x40000110:use=vecB poke=0x40000114:use=vecC
// PON_TEST: poke=0x4010010C:use=vecA poke=0x40100110:use=vecB poke=0x40100114:use=vecC
PON_FUNC(0x00150D49) bool CanSmoothNormalsChecker::CanSmooth(MMTriangle* t1, MMTriangle* t2,
                                                            const f32& minCreaseAngle) {
    Vec3 a = t1->normal;
    Vec3 b = t2->normal;
    a.Normalize_00023E46();
    b.Normalize_00023E46();
    if (a.z * b.z + a.y * b.y + a.x * b.x >= minCreaseAngle)
        return true;
    return Vec3_IsNear(&a, &g_vec3Zero_0030BFC0) && Vec3_IsNear(&b, &g_vec3Zero_0030BFC0);
}

// ---- map / set members (2) ----------------------------------------------------------------------------------------
// _Lbound(key): the first node whose key is not less than `key`.
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=256 use=map poke=0x40000100:use=mapkey
// PON_TEST: poke=0x40000104:{0|0x3F800000} poke=0x40000108:{0|0xBF800000}
template <> PON_FUNC(0x00150E02) MMTreeNode<MMVertexChildren>* MMTree<MMVertexChildren>::_Lbound(const Vec3& key) const {
    return MMTreeImpl::Lbound(this, key);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=256 use=set poke=0x40000100:use=setkey
template <> PON_FUNC(0x00150E37) MMTreeNode<u32>* MMTree<u32>::_Lbound(const u32& key) const {
    return MMTreeImpl::Lbound(this, key);
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=set args=use=setnode
template <> PON_FUNC(0x00150E60) void MMTree<u32>::_Lrotate(Node* where) {
    MMTreeImpl::Lrotate(this, where);
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=set args=use=setnode
template <> PON_FUNC(0x00150EA2) void MMTree<u32>::_Rrotate(Node* where) {
    MMTreeImpl::Rrotate(this, where);
}

// PON_TEST: conv=thiscall ret=void seeds=128 use=settree poke=0x4F000100:use=setnode
template <> PON_FUNC(0x00150EE6) void MMTreeIter<u32>::_Inc() {
    MMTreeImpl::Inc(this);
}

// PON_TEST: conv=thiscall ret=void seeds=128 use=maptree poke=0x4F000100:use=mapnode
template <> PON_FUNC(0x00150F1C) void MMTreeIter<MMVertexChildren>::_Inc() {
    MMTreeImpl::Inc(this);
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=map args=use=mapnode
template <> PON_FUNC(0x00150F52) void MMTree<MMVertexChildren>::_Lrotate(Node* where) {
    MMTreeImpl::Lrotate(this, where);
}

// PON_TEST: conv=thiscall ret=void seeds=128 use=settree poke=0x4F000100:use=setnode
template <> PON_FUNC(0x00150F94) void MMTreeIter<u32>::_Dec() {
    MMTreeImpl::Dec(this);
}

// ---- algorithms (2) -------------------------------------------------------------------------------------------
// std::copy for 4-byte values: dispatches to the memmove version.
// PON_TEST: args=ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x00150FD3) u32* MM_copy<u32>(u32* first, u32* last, u32* dest) {
    return MM_Copy_opt(first, last, dest, MMIterTag());
}

// std::fill for triangles (the assignment out of line).
// PON_TEST: args=ptr,{0x40000100|0x4000013C|0x400001B4},ptr ret=void seeds=32
template <> PON_FUNC(0x00150FED) void MM_fill<MMTriangle>(MMTriangle* first, MMTriangle* last,
                                                          const MMTriangle& value) {
    for (; first != last; ++first)
        *first = value;
}

// std::copy_backward: dispatches on the (uninitialised) iterator tag.
// PON_TEST: args=ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x0015100A) MMTriangle* MM_copy_backward<MMTriangle>(MMTriangle* first, MMTriangle* last,
                                                                          MMTriangle* dest) {
    return MM_Copy_backward_opt(first, last, dest, MMIterTag());
}

// PON_TEST: args=ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x00151024) Vec3* MM_copy_backward<Vec3>(Vec3* first, Vec3* last, Vec3* dest) {
    return MM_Copy_backward_opt(first, last, dest, MMIterTag());
}

// PON_TEST: args=ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x0015103E) MMVertex* MM_copy_backward<MMVertex>(MMVertex* first, MMVertex* last,
                                                                      MMVertex* dest) {
    return MM_Copy_backward_opt(first, last, dest, MMIterTag());
}

// std::_Uninit_copy: constructs copies in place (the allocator's construct is a
// null-checked placement new).
// PON_TEST: args=0x40000100,{0x40000100|0x4000013C|0x400001B4},{0|0x40200100},ptr,int ret=ptr seeds=32
template <> PON_FUNC(0x00151058) MMTriangle* MM_Uninit_copy<MMTriangle>(MMTriangle* first, MMTriangle* last,
                                                                        MMTriangle* dest, MMAllocator& al,
                                                                        MMIterTag) {
    for (; first != last; ++dest, ++first)
        if (dest != NULL)
            new (dest) MMTriangle(*first);
    return dest;
}

// PON_TEST: args=0x40000100,{0x40000100|0x4000010C|0x40000130},{0|0x40200100},ptr,int ret=ptr seeds=32
template <> PON_FUNC(0x00151082) Vec3* MM_Uninit_copy<Vec3>(Vec3* first, Vec3* last, Vec3* dest, MMAllocator& al,
                                                            MMIterTag) {
    for (; first != last; ++dest, ++first)
        MM_Construct(dest, *first);
    return dest;
}

// PON_TEST: args=0x40000100,{0x40000100|0x40000138|0x400001A8},{0|0x40200100},ptr,int ret=ptr seeds=32
template <> PON_FUNC(0x001510A8) MMVertex* MM_Uninit_copy<MMVertex>(MMVertex* first, MMVertex* last, MMVertex* dest,
                                                                    MMAllocator& al, MMIterTag) {
    for (; first != last; ++dest, ++first)
        if (dest != NULL)
            new (dest) MMVertex(*first);
    return dest;
}

// ---- set / map members (3) ------------------------------------------------------------------------------------
// The set's _Buynode(left, parent, right, value, colour): allocates and
// constructs a node (null-checked; no exception frame in this instance).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr stub=0x00046D72:{0|0x4C000000}
template <> PON_FUNC(0x001510D2) MMTreeNode<u32>* MMTree<u32>::_Buynode(Node* left, Node* parent, Node* right,
                                                                        const u32& value, char color) {
    Node* node = (Node*)::operator new(sizeof(Node));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes new(size) is never NULL
    if (node != NULL)
        new (node) Node(left, parent, right, value, color);
    return node;
}

// The head nodes.
// PON_TEST: conv=thiscall ret=ptr stub=0x00046D72:{0|0x4C000000}
template <> PON_FUNC(0x00151101) MMTreeNode<MMVertexChildren>* MMTree<MMVertexChildren>::_Buynode() {
    return MMTreeImpl::BuyHead<MMVertexChildren>();
}

// PON_TEST: conv=thiscall ret=ptr stub=0x00046D72:{0|0x4C000000}
template <> PON_FUNC(0x0015112B) MMTreeNode<u32>* MMTree<u32>::_Buynode() {
    return MMTreeImpl::BuyHead<u32>();
}

// Frees a subtree (recursively on the right, iteratively on the left).
// PON_TEST: conv=thiscall ret=void use=settree args={0x4A000000|0x4A000100|0x4A000200|0x4A000300|0x4A000400|0x4A000700}
template <> PON_FUNC(0x00151155) void MMTree<u32>::_Erase(Node* root) {
    for (Node* node = root; !node->isnil; root = node) {
        _Erase(node->right);
        node = node->left;
        operator delete(root);
    }
}

// ---- algorithms (3) -------------------------------------------------------------------------------------------
// std::_Uninit_fill_n: constructs count copies in place.
// PON_TEST: args={0|0x40000100},{0|1|3},ptr,ptr,int ret=void seeds=32
template <> PON_FUNC(0x00151187) void MM_Uninit_fill_n<MMTriangle>(MMTriangle* first, u32 count,
                                                                   const MMTriangle& value, MMAllocator& al,
                                                                   MMIterTag) {
    for (; 0 < count; --count, ++first)
        if (first != NULL)
            new (first) MMTriangle(value);
}

// PON_TEST: args={0|0x40000100},{0|1|3},ptr,ptr,int ret=void seeds=32
template <> PON_FUNC(0x001511AD) void MM_Uninit_fill_n<Vec3>(Vec3* first, u32 count, const Vec3& value,
                                                             MMAllocator& al, MMIterTag) {
    for (; 0 < count; --count, ++first)
        MM_Construct(first, value);
}

// PON_TEST: args={0|0x40000100},{0|1|3},ptr,ptr,int ret=void seeds=32
template <> PON_FUNC(0x001511CF) void MM_Uninit_fill_n<MMVertex>(MMVertex* first, u32 count, const MMVertex& value,
                                                                 MMAllocator& al, MMIterTag) {
    for (; 0 < count; --count, ++first)
        if (first != NULL)
            new (first) MMVertex(value);
}

// std::_Uninitialized_copy: dispatches on the (uninitialised) iterator tag.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x001511F5) MMTriangle* MM_Uninitialized_copy<MMTriangle>(MMTriangle* first, MMTriangle* last,
                                                                               MMTriangle* dest, MMAllocator& al) {
    return MM_Uninit_copy(first, last, dest, al, MMIterTag());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x00151212) Vec3* MM_Uninitialized_copy<Vec3>(Vec3* first, Vec3* last, Vec3* dest,
                                                                   MMAllocator& al) {
    return MM_Uninit_copy(first, last, dest, al, MMIterTag());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x0015122F) MMVertex* MM_Uninitialized_copy<MMVertex>(MMVertex* first, MMVertex* last,
                                                                           MMVertex* dest, MMAllocator& al) {
    return MM_Uninit_copy(first, last, dest, al, MMIterTag());
}

// std::_Uninit_copy from a vector<u32>'s const_iterators (a class, so the
// element loop rather than memmove).
// PON_TEST: args=0x40000100,{0x40000100|0x40000104|0x40000110},{0|0x40200100},ptr,int ret=ptr seeds=32
PON_FUNC(0x0015124C) u32* MM_Uninit_copy(MMConstIterU32 first, MMConstIterU32 last, u32* dest, MMAllocator& al,
                                         MMIterTag) {
    for (; first.m_ptr != last.m_ptr; ++dest, ++first.m_ptr)
        if (dest != NULL)
            *dest = *first.m_ptr;
    return dest;
}

// ==== MeshMender (1) =========================================================================================

// Whether two triangles share an edge: by vertex index when the existing splits
// are respected, else by position (the positions are copied to locals first).
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100 ret=bool seeds=256
// PON_TEST: poke=0x4F000110:{0|1|2} stub=0x0015070E:{0|1} stub=0x001507CC:{0|1}
// PON_TEST: poke=0x40000100:{0|1|2} poke=0x40000104:{1|2|3} poke=0x40000108:{2|3|0}
// PON_TEST: poke=0x40100100:{0|1|3} poke=0x40100104:{1|2|0} poke=0x40100108:{3|2|1} poke=0x40200104:0x4D000000
// PON_TEST: deref=0x0015070E:0:12 deref=0x0015070E:1:12 deref=0x0015070E:2:12 deref=0x0015070E:3:12 deref=0x0015070E:4:12
PON_FUNC(0x00151272) bool MeshMender::SharesEdge(MMTriangle* t1, MMTriangle* t2, MMVector<MMVertex>& verts) {
    if (m_RespectExistingSplits == 1)
        return SharesEdgeRespectSplits(t1, t2, verts);
    Vec3 a0 = verts[t1->indices[0]].pos;
    Vec3 a1 = verts[t1->indices[1]].pos;
    Vec3 a2 = verts[t1->indices[2]].pos;
    Vec3 b0 = verts[t2->indices[0]].pos;
    Vec3 b1 = verts[t2->indices[1]].pos;
    Vec3 b2 = verts[t2->indices[2]].pos;
    return TriHasEdge(a1, a0, b0, b1, b2) || TriHasEdge(a0, a2, b0, b1, b2) || TriHasEdge(a2, a1, b0, b1, b2);
}

// A triangle's face normal (when computing normals: the cross product of its
// edges, blended with its normalized direction unless weighted by area) and
// its tangent / binormal gradients.
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,{1|1|0|2} ret=void seeds=512 execute=0x00023E46
// PON_TEST: poke=0x4F00010C:{0|0x3F800000|0x3F000000|0x3E99999A|0x7FC00000|0x3F7FFFFF}
// PON_TEST: poke=0x40000100:{0|1|2} poke=0x40000104:{1|2|0} poke=0x40000108:{2|0|1} poke=0x40100104:0x4D000000
// PON_TEST: poke=0x4D000000:float poke=0x4D000004:float poke=0x4D000008:float
// PON_TEST: poke=0x4D000038:float poke=0x4D00003C:float poke=0x4D000040:float
// PON_TEST: poke=0x4D000070:float poke=0x4D000074:float poke=0x4D000078:float
PON_FUNC(0x001513E3) void MeshMender::ComputeFaceVectors(MMTriangle* t, MMVector<MMVertex>& verts,
                                                         s32 computeNormals) {
    if (computeNormals == 1) {
        const MMVertex& v0 = verts[t->indices[0]];
        const MMVertex& v1 = verts[t->indices[1]];
        const MMVertex& v2 = verts[t->indices[2]];
        f32 e1x = v1.pos.x - v0.pos.x;
        f32 e1y = v1.pos.y - v0.pos.y;
        f32 e1z = v1.pos.z - v0.pos.z;
        f32 e2x = v2.pos.x - v0.pos.x;
        f32 e2y = v2.pos.y - v0.pos.y;
        f32 e2z = v2.pos.z - v0.pos.z;
        t->normal.y = e1z * e2x - e2z * e1x;
        t->normal.x = e2z * e1y - e2y * e1z;
        t->normal.z = e2y * e1x - e1y * e2x;
        if (m_WeightNormalsByArea < 1.0f) {
            Vec3 dir = t->normal;
            dir.Normalize_00023E46();
            f32 unweighted = 1.0f - m_WeightNormalsByArea;
            f32 wx = t->normal.x * m_WeightNormalsByArea;
            f32 wy = t->normal.y * m_WeightNormalsByArea;
            f32 wz = t->normal.z * m_WeightNormalsByArea;
            t->normal.x = dir.x * unweighted + wx;
            t->normal.y = dir.y * unweighted + wy;
            t->normal.z = dir.z * unweighted + wz;
        }
    }
    GetGradients(verts[t->indices[0]], verts[t->indices[1]], verts[t->indices[2]], t->tangent, t->binormal);
}

// binormal = normal x tangent.
static MM_INLINE void MMCrossNormalTangent(MMVertex& v) {
    v.binormal.x = v.tangent.z * v.normal.y - v.tangent.y * v.normal.z;
    v.binormal.y = v.tangent.x * v.normal.z - v.tangent.z * v.normal.x;
    v.binormal.z = v.tangent.y * v.normal.x - v.tangent.x * v.normal.y;
}

// Makes every vertex's tangent and binormal orthogonal to its normal and to
// each other (Gram-Schmidt), normalized. A degenerate pair is rebuilt: a
// binormal almost parallel to the tangent from normal x tangent; a lost tangent
// from binormal x normal; both lost from an axis (x or y, whichever the normal
// is shorter along) crossed with the normal. Normals of length <= 1e-5 are
// reported.
// The normalizations are stubbed (the vectors stay as computed) and the
// lengths come from the stub (around the 1e-5, 0.001 and 0.5 limits), so
// every rebuild case runs; tangent (0.2, ..) with binormal (10, ..) gives a
// binormal almost parallel to the tangent.
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=2048 execute=0x00150A39 stub=0x00117227:0
// PON_TEST: stub=0x00019E36:f{0|0.000005|0.00002|0.0005|0.001|0.0011|0.5|0.6|1} stub=0x00023E46:f{1}
// PON_TEST: poke=0x40000104:0x4D000000 poke=0x40000108:{0x4D000000|0x4D000038|0x4D000070|0x4D000038}
// PON_TEST: deref=0x00023E46:ecx:12
// PON_TEST: poke=0x4D00000C:{0|0x3F800000|0xBF000000|0x3E99999A|0x7F7FFFFF} poke=0x4D000010:{0|0x3F800000|0xBF000000|0x3E99999A|0x7F7FFFFF} poke=0x4D000014:{0|0x3F800000|0xBF000000|0x3E99999A|0x7F7FFFFF}
// PON_TEST: poke=0x4D000020:{0|0x3F800000|0x3E4CCCCD|0x3DCCCCCD|0x40400000} poke=0x4D000024:{0|0x3F800000|0x3E4CCCCD|0x3DCCCCCD|0x40400000} poke=0x4D000028:{0|0x3F800000|0x3E4CCCCD|0x3DCCCCCD|0x40400000}
// PON_TEST: poke=0x4D00002C:{0|0x3F800000|0x41200000|0x3E99999A|0xC0000000} poke=0x4D000030:{0|0x3F800000|0x41200000|0x3E99999A|0xC0000000} poke=0x4D000034:{0|0x3F800000|0x41200000|0x3E99999A|0xC0000000}
// PON_TEST: poke=0x4D000044:{0|0x3F800000|0xBF000000|0x3E99999A} poke=0x4D000048:{0|0x3F800000|0xBF000000|0x3E99999A} poke=0x4D00004C:{0|0x3F800000|0xBF000000|0x3E99999A}
// PON_TEST: poke=0x4D000058:{0|0x3F800000|0x3E4CCCCD|0x3DCCCCCD|0x40400000} poke=0x4D00005C:{0|0x3F800000|0x3E4CCCCD|0x3DCCCCCD|0x40400000} poke=0x4D000060:{0|0x3F800000|0x3E4CCCCD|0x3DCCCCCD|0x40400000}
// PON_TEST: poke=0x4D000064:{0|0x3F800000|0x41200000|0x3E99999A|0xC0000000} poke=0x4D000068:{0|0x3F800000|0x41200000|0x3E99999A|0xC0000000} poke=0x4D00006C:{0|0x3F800000|0x41200000|0x3E99999A|0xC0000000}
PON_FUNC(0x00151557) void MeshMender::OrthogonalizeTangentBasis(MMVector<MMVertex>& verts) {
    u32 count = verts.size();
    for (u32 i = 0; i < count; ++i) {
        if (Vec3_Length_00019E36(&verts[i].normal) <= (x87)1e-5f)
            RimTrace("found zero length normal when calculating tangent basis!,\t\t\t\t\t if you are not using mesh "
                     "mender to compute normals, you\t\t\t\t\t must still pass in valid normals to be used when "
                     "calculating\t\t\t\t\t tangents and binormals.");
        MMVertex& v = verts[i];
        f32 nx = v.normal.x;
        f32 ny = v.normal.y;
        f32 nz = v.normal.z;
        f32 tx = v.tangent.x;
        f32 ty = v.tangent.y;
        f32 tz = v.tangent.z;
        f32 bx = v.binormal.x;
        f32 by = v.binormal.y;
        f32 bz = v.binormal.z;
        f32 dotNT = nx * tx + nz * tz + ny * ty;
        f32 tpx = tx - nx * dotNT;   // the tangent without its normal part
        f32 tpy = ty - ny * dotNT;
        f32 tpz = tz - nz * dotNT;
        f32 dotTB = tpx * bx + tpz * bz + tpy * by;
        f32 dotNB = bx * nx + bz * nz + by * ny;
        f32 bpx = bx - nx * dotNB - tpx * dotTB;   // the binormal without its normal and tangent parts
        f32 bpy = by - ny * dotNB - tpy * dotTB;
        f32 bpz = bz - nz * dotNB - tpz * dotTB;
        v.tangent.x = tpx;
        v.tangent.y = tpy;
        v.tangent.z = tpz;
        verts[i].tangent.Normalize_00023E46();
        MMVertex& w = verts[i];
        w.binormal.x = bpx;
        w.binormal.y = bpy;
        w.binormal.z = bpz;
        verts[i].binormal.Normalize_00023E46();
        f32 tangentLength = (f32)Vec3_Length_00019E36(&verts[i].tangent);
        f32 binormalLength = (f32)Vec3_Length_00019E36(&verts[i].binormal);
        MMVertex& u = verts[i];
        if (!(tangentLength <= 0.001f) && !(binormalLength <= 0.001f)) {
            if (u.tangent.z * u.binormal.z + u.tangent.y * u.binormal.y + u.tangent.x * u.binormal.x > 0.999f)
                MMCrossNormalTangent(u);
        } else if (tangentLength > 0.5f) {
            MMCrossNormalTangent(u);
        } else if ((f64)binormalLength > 0.5) {
            u.tangent.x = u.normal.z * u.binormal.y - u.normal.y * u.binormal.z;   // binormal x normal
            u.tangent.y = u.normal.x * u.binormal.z - u.normal.z * u.binormal.x;
            u.tangent.z = u.normal.y * u.binormal.x - u.normal.x * u.binormal.y;
        } else {
            // The axis the normal is shorter along: dot(normal, x axis) and
            // dot(normal, y axis) as MSVC simplified them (the zero products kept).
            const f32 zero = 0.0f;
            f32 alongX = (u.normal.z + u.normal.y) * zero + u.normal.x;
            f32 alongY = (u.normal.z + u.normal.x) * zero + u.normal.y;
            f32 axisX;   // the axis is (axisX, axisY, 0)
            f32 axisY;
            if (alongY > alongX) {
                axisX = 1.0f;
                axisY = zero;
            } else {
                axisY = 1.0f;
                axisX = zero;
            }
            u.tangent.x = u.normal.y * zero - axisY * u.normal.z;   // normal x axis
            u.tangent.y = axisX * u.normal.z - u.normal.x * zero;
            u.tangent.z = axisY * u.normal.x - u.normal.y * axisX;
            MMCrossNormalTangent(u);
        }
    }
}

// ---- set / map members (4) ------------------------------------------------------------------------------------
// find(key): end() unless the key is there.
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr seeds=256 use=map execute=0x00150E02 poke=0x40000100:use=mapkey
// PON_TEST: poke=0x40000104:{0|0x3F800000} poke=0x40000108:{0|0xBF800000}
template <> PON_FUNC(0x001519AF) MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::find(Iter* ret,
                                                                                            const Vec3& key) {
    return MMTreeImpl::Find(this, ret, key);
}

// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr seeds=256 use=set execute=0x00150E37 poke=0x40000100:use=setkey
template <> PON_FUNC(0x001519F1) MMTreeIter<u32>* MMTree<u32>::find(Iter* ret, const u32& key) {
    return MMTreeImpl::Find(this, ret, key);
}

// The out-of-line destructor of pair<const Vec3, vector<u32>> (compiler-
// generated; only the unwind tables refer to it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00151A2B) void __thiscall MMVertexChildren_Destroy(MMVertexChildren* pair) {
    pair->~MMVertexChildren();
}

// _Init: a fresh head node linked to itself, no elements.
// PON_TEST: conv=thiscall ret=void stub=0x00151101:0x4C000000
template <> PON_FUNC(0x00151A33) void MMTree<MMVertexChildren>::_Init() {
    MMTreeImpl::Init(this);
}

// PON_TEST: conv=thiscall ret=void stub=0x0015112B:0x4C000000
template <> PON_FUNC(0x00151A58) void MMTree<u32>::_Init() {
    MMTreeImpl::Init(this);
}

// clear(): frees every node.
// PON_TEST: conv=thiscall ret=void use=set
template <> PON_FUNC(0x00151A7D) void MMTree<u32>::clear() {
    MMTreeImpl::Clear(this);
}

// ---- algorithms (4) -------------------------------------------------------------------------------------------
// std::_Uninitialized_fill_n: dispatches on the (uninitialised) iterator tag.
// PON_TEST: args=ptr,int,ptr,ptr ret=void
template <> PON_FUNC(0x00151AA3) void MM_Uninitialized_fill_n<MMTriangle>(MMTriangle* first, u32 count,
                                                                          const MMTriangle& value, MMAllocator& al) {
    MM_Uninit_fill_n(first, count, value, al, MMIterTag());
}

// PON_TEST: args=ptr,int,ptr,ptr ret=void
template <> PON_FUNC(0x00151AC0) void MM_Uninitialized_fill_n<Vec3>(Vec3* first, u32 count, const Vec3& value,
                                                                    MMAllocator& al) {
    MM_Uninit_fill_n(first, count, value, al, MMIterTag());
}

// PON_TEST: args=ptr,int,ptr,ptr ret=void
template <> PON_FUNC(0x00151ADD) void MM_Uninitialized_fill_n<MMVertex>(MMVertex* first, u32 count,
                                                                        const MMVertex& value, MMAllocator& al) {
    MM_Uninit_fill_n(first, count, value, al, MMIterTag());
}

// The allocator's destroy for a map node's value (the vector's _Tidy).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x00151AFA) void MMTreeNode<MMVertexChildren>::DestroyValue() {
    value.~MMVertexChildren();
}

// ==== MeshMender (2) =========================================================================================

// Replaces a vertex index in the listed triangles.
// PON_TEST: conv=thiscall args={0|1|2},{7|8},0x40000100 ret=void seeds=256 execute=0x0015E4FC
// PON_TEST: poke=0x40000104:0x4D000000 poke=0x40000108:{0x4D000000|0x4D000004|0x4D00000C}
// PON_TEST: poke=0x4D000000:{0|1|2} poke=0x4D000004:{1|0} poke=0x4D000008:{2|0|1} poke=0x4F000118:0x4C000000
// PON_TEST: poke=0x4C000000:{0|1|2} poke=0x4C000004:{1|2|0} poke=0x4C000008:{2|0|1}
// PON_TEST: poke=0x4C00003C:{0|1|2} poke=0x4C000040:{1|2|0} poke=0x4C000044:{2|0|1}
// PON_TEST: poke=0x4C000078:{0|1|2} poke=0x4C00007C:{1|2|0} poke=0x4C000080:{2|0|1}
PON_FUNC(0x00151B02) void MeshMender::UpdateIndices(u32 oldIndex, u32 newIndex, MMVector<u32>& triangles) {
    for (u32 i = 0; i < triangles.size(); ++i) {
        u32 tri = triangles[i];
        for (u32 j = 0; j < 3; ++j)
            if (m_Triangles.m_first[tri].indices[j] == oldIndex)
                m_Triangles.m_first[tri].indices[j] = newIndex;
    }
}

// Writes every triangle's vertex indices into the index list.
// PON_TEST: conv=thiscall args=0x40000100 ret=void execute=0x00150A10 poke=0x4F000118:{0|0x4C000000|0x4C000000}
// PON_TEST: poke=0x4F00011C:{0x4C000000|0x4C00003C|0x4C0000B4} poke=0x40000104:0x4D000000
PON_FUNC(0x00151B5A) void MeshMender::WriteIndices(MMVector<u32>& indices) {
    u32 index = 0;
    for (u32 i = 0; i < m_Triangles.size(); ++i) {
        indices[index] = m_Triangles[i].indices[0];
        indices[index + 1] = m_Triangles[i].indices[1];
        indices[index + 2] = m_Triangles[i].indices[2];
        index += 3;
    }
}

// ---- vector members (1) ---------------------------------------------------------------------------------------
// _Ufill(ptr, count, value): constructs count copies at ptr; returns the end.
// PON_TEST: conv=thiscall args=ptr,{0|1|3},ptr ret=ptr
template <> PON_FUNC(0x00151BCB) MMTriangle* MMVector<MMTriangle>::_Ufill(MMTriangle* ptr, u32 count,
                                                                          const MMTriangle& value) {
    MM_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// PON_TEST: conv=thiscall args=ptr,{0|1|3},ptr ret=ptr
template <> PON_FUNC(0x00151BED) Vec3* MMVector<Vec3>::_Ufill(Vec3* ptr, u32 count, const Vec3& value) {
    MM_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// PON_TEST: conv=thiscall args=ptr,{0|1|3},ptr ret=ptr
template <> PON_FUNC(0x00151C11) MMVertex* MMVector<MMVertex>::_Ufill(MMVertex* ptr, u32 count,
                                                                      const MMVertex& value) {
    MM_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// The out-of-line ~vector<u32> (only the unwind tables refer to it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00151C33) void __thiscall MMVectorU32_Destroy(MMVector<u32>* v) {
    v->~MMVector();
}

// _Insert(addLeft, where, value): links a new red node below `where` and
// rebalances. The new node (0x4A000D00, stubbed _Buynode) hangs below one of
// the tree's leaves.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=set stub=0x001510D2:0x4A000D00
// PON_TEST: poke=0x4A000D00:0x4A000000 poke=0x4A000D08:0x4A000000 poke=0x4A000D10:0
// PON_TEST: poke=0x4A000D04:{0x4A000600|0x4A000800|0x4A000900|0x4A000C00|0x4A000500|0x4A000B00}
// PON_TEST: args=ptr,{0|1},{0x4A000000|0x4A000600|0x4A000800|0x4A000900|0x4A000C00|0x4A000400|0x4A000A00},ptr
template <> PON_FUNC(0x00151C38) MMTreeIter<u32>* MMTree<u32>::_Insert(Iter* ret, bool addLeft, Node* where,
                                                                       const u32& value) {
    return MMTreeImpl::Insert(this, ret, addLeft, where, value);
}

// ---- vector<T>::_Xlen, set members (5) -------------------------------------------------------------------------
// vector<T>::_Xlen() (one body for every vector instance of this file).
// _CxxThrowException never returns: the run ends at that call
// (config/noreturn.tsv), and the original's `int3` after it cannot run.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00151D9F) void MMVectorBase::_Xlen() const {
    DkThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

// erase(where); the iterator steps and rotations run for real.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=set args=ptr,use=setnode
template <> PON_FUNC(0x00151DDF) MMTreeIter<u32>* MMTree<u32>::erase(Iter* ret, Iter where) {
    return MMTreeImpl::EraseWhere(this, ret, where);
}

// std::_Destroy for a range of vectors (each one's ~vector, inline).
// PON_TEST: args=0x40000100,{0x40000100|0x40000110|0x40000130},ptr,int ret=void seeds=32
template <> PON_FUNC(0x00152064) void MM_Destroy<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                                 MMAllocator& al, MMIterTag) {
    for (; first != last; ++first)
        first->~MMVector();
}

// insert(value): pair<iterator, bool>.
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr seeds=512 use=set poke=0x40000100:use=setkey
// PON_TEST: stub=0x00151C38:0x40100100 poke=0x40100100:{0x4A000D00|0x4A000E00}
template <> PON_FUNC(0x0015207D) MMTreePairIb<u32>* MMTree<u32>::insert(MMTreePairIb<u32>* ret, const u32& value) {
    return MMTreeImpl::InsertValue(this, ret, value);
}

// _Buy(count): allocates room for count elements (none for 0).
// PON_TEST: conv=thiscall args={0|1|5|0x3FFFFFFF|0x40000000} ret=bool stub=0x00046D72:0x4C000000
template <> PON_FUNC(0x0015210E) bool MMVector<u32>::_Buy(u32 count) {
    m_first = 0;
    m_last = 0;
    m_end = 0;
    if (count == 0)
        return false;
    if (max_size() < count)
        _Xlen();
    m_first = (u32*)::operator new(count * sizeof(u32));
    m_last = m_first;
    m_end = m_first + count;
    return true;
}

// ---- vector<T>::_Insert_n (element-wise instances) --------------------------------------------------------------
// The size and capacity instances, fill and copy_backward run for real; the
// uninitialized copies and fills are stubbed (their arguments compared). The
// new buffer is 0x4C000000. `this` is a vector of 2 or 4 elements in a buffer
// of room for 4 or 8 at 0x4D000000, `where` one of its first three slots (a
// consistent vector).
// dead= (`cap = 0` when growing by half would exceed max_size()): capacity() is
// a signed pointer difference divided by the element size, so for a vector
// whose buffer is one allocation (first <= last <= end; the Xbox has 64 MB) it
// is below 2^26 / sizeof(T), far below the 2/3 * max_size() (= 2/3 *
// 0xFFFFFFFF / sizeof(T)) that branch needs. Only a corrupt vector with
// last < first could reach it, and then the original's element destroy loop
// (`for (p = first; p != last; ++p)`) runs around the address space.
// PON_FIXTURE insn: conv=thiscall ret=void seeds=512 stub=0x00046D72:0x4C000000 poke=0x4F000104:0x4D000000
// PON_TEST: use=insn execute=0x00150A10,0x00150A4F,0x0015100A,0x00150FED,0x00150ABA
// PON_TEST: poke=0x4F000108:{0x4D000078|0x4D0000F0} poke=0x4F00010C:{0x4D0000F0|0x4D0001E0}
// PON_TEST: args={0x4D000000|0x4D00003C|0x4D000078},{0|1|2|3|0xFFFFFFF0|0x02D82D84},ptr dead=0x001521C0-0x001521C2
// PON_TEST: deref=0x00151BCB:2:0x31 deref=0x00151BCB:2@0x34:8
template <> PON_FUNC(0x00152155) void MMVector<MMTriangle>::_Insert_n(MMTriangle* where, u32 count,
                                                                     const MMTriangle& value) {
    MMVectorImpl::InsertN(this, where, count, value);
}

// vector<u32>'s copy constructor (const_iterators: the element loop).
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr execute=0x0015E4FC,0x00162774,0x0015124C
// PON_TEST: stub=0x0015210E:{0|1|1} out=0x0015210E:ecx@4:0x4C000000 poke=0x40000104:0x4D000000
// PON_TEST: poke=0x40000108:{0x4D000000|0x4D000004|0x4D000010}
template <> PON_FUNC(0x0015231D) MMVector<u32>::MMVector(const MMVector& other) {
    if (_Buy(other.size())) {
        MMConstIterU32 first = {other.m_first};
        MMConstIterU32 last = {other.m_last};
        m_last = MM_Uninitialized_copy(first, last, m_first, m_alval);
    }
}

// dead=: unreachable growth overflow, see vector<MMTriangle>::_Insert_n.
// PON_TEST: use=insn execute=0x00150A8E,0x00150A78,0x00151024,0x00150BC5
// PON_TEST: poke=0x4F000108:{0x4D000018|0x4D000030} poke=0x4F00010C:{0x4D000030|0x4D000060}
// PON_TEST: args={0x4D000000|0x4D00000C|0x4D000018},{0|1|2|3|0xFFFFFFF0|0x0E38E38F},ptr dead=0x00152409-0x0015240B deref=0x00151BED:2:12
template <> PON_FUNC(0x0015238B) void MMVector<Vec3>::_Insert_n(Vec3* where, u32 count, const Vec3& value) {
    MMVectorImpl::InsertN(this, where, count, value);
}

// erase(first, last).
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=set
// PON_TEST: args=ptr,{0x4A000400|0x4A000600|0x4A000200|0x4A000100|0x4A000C00|0x4A000A00},{0x4A000000|0x4A000A00}
template <> PON_FUNC(0x0015256D) MMTreeIter<u32>* MMTree<u32>::erase(Iter* ret, Iter first, Iter last) {
    return MMTreeImpl::EraseRange(this, ret, first, last);
}

// dead=: unreachable growth overflow, see vector<MMTriangle>::_Insert_n.
// PON_TEST: use=insn execute=0x00150A39,0x00150AA4,0x0015103E,0x00150BED,0x001504E3
// PON_TEST: poke=0x4F000108:{0x4D000070|0x4D0000E0} poke=0x4F00010C:{0x4D0000E0|0x4D0001C0}
// PON_TEST: args={0x4D000000|0x4D000038|0x4D000070},{0|1|2|3|0xFFFFFFF0|0x030C30C4},ptr dead=0x0015262B-0x0015262D deref=0x00151C11:2:0x38
template <> PON_FUNC(0x001525C0) void MMVector<MMVertex>::_Insert_n(MMVertex* where, u32 count,
                                                                   const MMVertex& value) {
    MMVectorImpl::InsertN(this, where, count, value);
}

// vector<u32>::_Insert_n: the copies are memmoves, std::fill is inline.
// dead=: unreachable growth overflow, see vector<MMTriangle>::_Insert_n.
// PON_TEST: use=insn execute=0x0015E4FC,0x00171A00,0x00171B63
// PON_TEST: poke=0x4F000108:{0x4D000008|0x4D000010} poke=0x4F00010C:{0x4D000010|0x4D000020}
// PON_TEST: args={0x4D000000|0x4D000004|0x4D000008},{0|1|2|3|0xFFFFFFF0|0x2AAAAAAC},ptr dead=0x001527E1-0x001527E3 deref=0x00115E2E:2:4
template <> PON_FUNC(0x00152788) void MMVector<u32>::_Insert_n(u32* where, u32 count, const u32& value) {
    u32 tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        u32* newVec = (u32*)::operator new(cap * sizeof(u32));
        u32* ptr = MM_Uninitialized_copy(m_first, where, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        MM_Uninitialized_copy(where, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where) < count) {
        // the new elements reach past the old end
        MM_Uninitialized_copy(where, m_last, where + count, m_alval);
        _Ufill(m_last, count - (m_last - where), tmp);
        m_last += count;
        u32* end = m_last - count;
        for (u32* p = where; p != end; ++p)
            *p = tmp;
    } else {
        u32* oldEnd = m_last;
        m_last = MM_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        MM_copy_backward(where, oldEnd - count, oldEnd);
        u32* end = where + count;
        for (u32* p = where; p != end; ++p)
            *p = tmp;
    }
}

// ---- map members (6) ------------------------------------------------------------------------------------------
// erase(where): the value's vector is freed inline.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=map args=ptr,use=mapnode
template <> PON_FUNC(0x00152902) MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::erase(Iter* ret,
                                                                                             Iter where) {
    return MMTreeImpl::EraseWhere(this, ret, where);
}

// Frees a subtree (recursively on the right, iteratively on the left).
// PON_TEST: conv=thiscall ret=void use=maptree args={0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000700}
template <> PON_FUNC(0x00152B8F) void MMTree<MMVertexChildren>::_Erase(Node* root) {
    for (Node* node = root; !node->isnil; root = node) {
        _Erase(node->right);
        node = node->left;
        root->DestroyValue();
        operator delete(root);
    }
}

// pair<const Vec3, vector<u32>>'s copy constructor.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00152BC8) MMVertexChildren::MMVertexChildren(const MMVertexChildren& other)
    : first(other.first), second(other.second) {}

// std::_Destroy for a range of vectors: dispatches on the iterator tag.
// PON_TEST: args=ptr,ptr,ptr ret=void
template <> PON_FUNC(0x00152BF1) void MM_Destroy<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                                 MMAllocator& al) {
    MM_Destroy(first, last, al, MMIterTag());
}

// The allocator's construct for a vector (null-checked placement new).
// PON_TEST: args={0|0x40000100},ptr ret=void
template <> PON_FUNC(0x00152C0B) void MM_Construct<MMVector<u32> >(MMVector<u32>* ptr, const MMVector<u32>& value) {
    if (ptr != NULL)
        new (ptr) MMVector<u32>(value);
}

// vector<u32>::operator=.
// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=ptr seeds=512 stub=0x00046D72:0x4C000000
// PON_TEST: execute=0x0015E4FC,0x00171A00,0x00150FD3,0x00161A29,0x0016D56B stub=0x0015210E:{0|1|1}
// PON_TEST: out=0x0015210E:ecx@4:0x4C100000
// PON_TEST: poke=0x40000104:{0|0x4E000000|0x4E000000} poke=0x40000108:{0x4E000000|0x4E000004|0x4E000010}
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000008|0x4D000010}
// PON_TEST: poke=0x4F00010C:{0x4D000008|0x4D000010|0x4D000020}
template <> PON_FUNC(0x00152C38) MMVector<u32>& MMVector<u32>::operator=(const MMVector& other) {
    if (this != &other) {
        if (other.size() == 0) {
            _Tidy();
        } else if (other.size() <= size()) {
            MM_copy(other.m_first, other.m_last, m_first);
            m_last = m_first + other.size();
        } else if (other.size() <= capacity()) {
            u32* mid = other.m_first + size();
            MM_copy(other.m_first, mid, m_first);
            m_last = MM_Uninitialized_copy(mid, other.m_last, m_last, m_alval);
        } else {
            if (m_first != 0)
                ::operator delete(m_first);
            if (_Buy(other.size()))
                m_last = MM_Uninitialized_copy(other.m_first, other.m_last, m_first, m_alval);
        }
    }
    return *this;
}

// ---- vector members (2) ---------------------------------------------------------------------------------------
// insert(where, value): returns an iterator to the new element.
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D00003C|0x4D000078},ptr ret=ptr execute=0x00150A10
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D00003C|0x4D0000F0}
template <> PON_FUNC(0x00152D16) MMTriangle** MMVector<MMTriangle>::insert(MMTriangle** ret, MMTriangle* where,
                                                                         const MMTriangle& value) {
    return MMVectorImpl::Insert(this, ret, where, value);
}

// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000004|0x4D000008},ptr ret=ptr execute=0x0015E4FC
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D000010}
template <> PON_FUNC(0x00152D58) u32** MMVector<u32>::insert(u32** ret, u32* where, const u32& value) {
    return MMVectorImpl::Insert(this, ret, where, value);
}

// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D00000C|0x4D000018},ptr ret=ptr execute=0x00150A8E
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D00000C|0x4D000030}
template <> PON_FUNC(0x00152D95) Vec3** MMVector<Vec3>::insert(Vec3** ret, Vec3* where, const Vec3& value) {
    return MMVectorImpl::Insert(this, ret, where, value);
}

// ---- set _Tidy ------------------------------------------------------------------------------------------------
// _Tidy (the destructor's body): erases everything and frees the head.
// PON_TEST: conv=thiscall ret=void use=settree poke=0x4F000104:0x4A000000
template <> PON_FUNC(0x00152DDA) void MMTree<u32>::_Tidy() {
    MMTreeImpl::Tidy(this);
}

// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000038|0x4D000070},ptr ret=ptr execute=0x00150A39
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000038|0x4D0000E0}
template <> PON_FUNC(0x00152E05) MMVertex** MMVector<MMVertex>::insert(MMVertex** ret, MMVertex* where,
                                                                     const MMVertex& value) {
    return MMVectorImpl::Insert(this, ret, where, value);
}

// pair<const Vec3, vector<u32>>(key, value).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x00152E47) MMVertexChildren::MMVertexChildren(const Vec3& key, const MMVector<u32>& value)
    : first(key), second(value) {}

// clear(): frees every node.
// PON_TEST: conv=thiscall ret=void use=map
template <> PON_FUNC(0x00152E70) void MMTree<MMVertexChildren>::clear() {
    MMTreeImpl::Clear(this);
}

// The map's node constructor (the value copied by its pair constructor).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr
template <> PON_FUNC(0x00152E96) MMTreeNode<MMVertexChildren>::MMTreeNode(MMTreeNode* l, MMTreeNode* p,
                                                                          MMTreeNode* r,
                                                                          const MMVertexChildren& v, char c)
    : left(l), parent(p), right(r), value(v), color(c), isnil(0) {}

// ---- algorithms on vectors of indices ----------------------------------------------------------------------------
// std::fill (vector assignment out of line).
// PON_TEST: args=ptr,{0x40000100|0x40000110|0x40000130},ptr ret=void seeds=32
template <> PON_FUNC(0x00152EC9) void MM_fill<MMVector<u32> >(MMVector<u32>* first, MMVector<u32>* last,
                                                              const MMVector<u32>& value) {
    for (; first != last; ++first)
        *first = value;
}

// PON_TEST: args=ptr,{0x40000100|0x40000110|0x40000130},0x40200200,int ret=ptr seeds=32
template <> PON_FUNC(0x00152EE6) MMVector<u32>* MM_Copy_backward_opt<MMVector<u32> >(MMVector<u32>* first,
                                                                                     MMVector<u32>* last,
                                                                                     MMVector<u32>* dest,
                                                                                     MMIterTag) {
    while (first != last)
        *--dest = *--last;
    return dest;
}

// std::_Uninit_copy for vectors (the construct out of line; its catch block
// destroys the copies made and rethrows).
// PON_TEST: args=0x40000100,{0x40000100|0x40000110|0x40000130},{0|0x40200100},ptr,int ret=ptr seeds=32
template <> PON_FUNC(0x00152F0D) MMVector<u32>* MM_Uninit_copy<MMVector<u32> >(MMVector<u32>* first,
                                                                               MMVector<u32>* last,
                                                                               MMVector<u32>* dest,
                                                                               MMAllocator& al, MMIterTag) {
    for (; first != last; ++dest, ++first)
        MM_Construct(dest, *first);
    return dest;
}

// ---- push_back -------------------------------------------------------------------------------------------------
// push_back(value): constructs in place when there is room, else inserts.
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00150A10,0x00150A4F
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D00003C|0x4D0000F0}
// PON_TEST: poke=0x4F00010C:{0x4D00003C|0x4D0000F0}
template <> PON_FUNC(0x00152F74) void MMVector<MMTriangle>::push_back(const MMTriangle& value) {
    MMVectorImpl::PushBack(this, value);
}

// PON_TEST: conv=thiscall args=ptr ret=void execute=0x0015E4FC,0x00171A00
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D000010}
// PON_TEST: poke=0x4F00010C:{0x4D000004|0x4D000010}
template <> PON_FUNC(0x00152FB4) void MMVector<u32>::push_back(const u32& value) {
    MMVectorImpl::PushBack(this, value);
}

// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00150A8E,0x00150A78
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D00000C|0x4D000030}
// PON_TEST: poke=0x4F00010C:{0x4D00000C|0x4D000030}
template <> PON_FUNC(0x00152FF4) void MMVector<Vec3>::push_back(const Vec3& value) {
    MMVectorImpl::PushBack(this, value);
}

// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00150A39,0x00150AA4
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000038|0x4D0000E0}
// PON_TEST: poke=0x4F00010C:{0x4D000038|0x4D0000E0}
template <> PON_FUNC(0x00153034) void MMVector<MMVertex>::push_back(const MMVertex& value) {
    MMVectorImpl::PushBack(this, value);
}

// vector<vector<u32>>::_Tidy: destroys the elements and frees the buffer.
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4D000000}
template <> PON_FUNC(0x00153074) void MMVector<MMVector<u32> >::_Tidy() {
    if (m_first != 0) {
        MM_Destroy(m_first, m_last, m_alval);
        ::operator delete(m_first);
    }
    m_first = 0;
    m_last = 0;
    m_end = 0;
}

// ---- map members (7) ------------------------------------------------------------------------------------------
// erase(first, last).
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=map
// PON_TEST: args=ptr,{0x4B000400|0x4B000600|0x4B000200|0x4B000100|0x4B000C00|0x4B000A00},{0x4B000000|0x4B000A00}
template <> PON_FUNC(0x001530A1) MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::erase(Iter* ret,
                                                                                             Iter first,
                                                                                             Iter last) {
    return MMTreeImpl::EraseRange(this, ret, first, last);
}

// _Buynode(left, parent, right, value, colour): allocates and constructs a node
// (null-checked; its catch block frees the node and rethrows).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr stub=0x00046D72:{0|0x4C000000}
template <> PON_FUNC(0x001530F4) MMTreeNode<MMVertexChildren>* MMTree<MMVertexChildren>::_Buynode(
    Node* left, Node* parent, Node* right, const MMVertexChildren& value, char color) {
    Node* node = (Node*)::operator new(sizeof(Node));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes new(size) is never NULL
    if (node != NULL)
        new (node) Node(left, parent, right, value, color);
    return node;
}

// ---- algorithms on vectors of indices (2) ------------------------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x0015315F) MMVector<u32>* MM_copy_backward<MMVector<u32> >(MMVector<u32>* first,
                                                                                 MMVector<u32>* last,
                                                                                 MMVector<u32>* dest) {
    return MM_Copy_backward_opt(first, last, dest, MMIterTag());
}

// std::_Uninit_fill_n for vectors (its catch block destroys the copies made).
// PON_TEST: args={0|0x40000100},{0|1|3},ptr,ptr,int ret=void seeds=32
template <> PON_FUNC(0x00153179) void MM_Uninit_fill_n<MMVector<u32> >(MMVector<u32>* first, u32 count,
                                                                       const MMVector<u32>& value, MMAllocator& al,
                                                                       MMIterTag) {
    for (; 0 < count; --count, ++first)
        MM_Construct(first, value);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr
template <> PON_FUNC(0x001531DD) MMVector<u32>* MM_Uninitialized_copy<MMVector<u32> >(MMVector<u32>* first,
                                                                                      MMVector<u32>* last,
                                                                                      MMVector<u32>* dest,
                                                                                      MMAllocator& al) {
    return MM_Uninit_copy(first, last, dest, al, MMIterTag());
}

// The out-of-line ~set<u32> (only the unwind tables refer to it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001531FA) void __thiscall MMIndexSet_Destroy(MMIndexSet* set) {
    set->~MMTree();
}

// ==== MeshMender (3) =========================================================================================

// The (up to two) triangles among `candidates` that share an edge with `t`.
// The list holds triangle pointers in a vector<u32> instance (the original's
// vector of pointers shares its code); its size is computed inline here.
// The list is built by a stubbed push_back that points it at two prepared
// entries (0x4E000000).
// PON_TEST: conv=thiscall args=0x4C000000,0x40000100,0x40100100,0x40200100,0x40300100 ret=void seeds=256
// PON_TEST: execute=0x0015E4FC stub=0x00151272:{0|1|1} deref=0x00152FB4:0:4
// PON_TEST: out=0x00152FB4:ecx@4:0x4E000000 out=0x00152FB4:ecx@8:{0x4E000004|0x4E000008|0x4E000000}
// PON_TEST: poke=0x4E000000:{0x4C00003C|0x4C000078} poke=0x4E000004:{0x4C000078|0x4C0000B4}
// PON_TEST: poke=0x4F000118:0x4C000000 poke=0x40000104:0x4D000000 poke=0x40000108:{0x4D000000|0x4D000004|0x4D00000C|0x4D000010}
// PON_TEST: poke=0x4D000000:{0|1|2} poke=0x4D000004:{1|0} poke=0x4D000008:{2|3|0} poke=0x4D00000C:{3|1}
PON_FUNC(0x001531FF) void MeshMender::FindNeighbors(MMTriangle* t, MMVector<u32>& candidates, MMTriangle*& neighbor1,
                                                    MMTriangle*& neighbor2, MMVector<MMVertex>& verts) {
    neighbor1 = NULL;
    neighbor2 = NULL;
    MMVector<u32> neighbors;
    for (u32 i = 0; i < candidates.size(); ++i) {
        MMTriangle* other = &m_Triangles.m_first[candidates[i]];
        if (other != t && SharesEdge(t, other, verts))
            neighbors.push_back((u32&)other);
    }
    u32 count = neighbors.m_first == 0 ? 0 : neighbors.m_last - neighbors.m_first;
    if (count > 0)
        neighbor1 = (MMTriangle*)neighbors[0];
    if (count > 1)
        neighbor2 = (MMTriangle*)neighbors[1];
}

// Appends the original vertex of a vertex to the new-to-old mapping: an added
// vertex (index >= the original count) maps through the mapping itself.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5},{2|4},0x40000100 ret=void stub=0x00152FB4:0 deref=0x00152FB4:0:4
// PON_TEST: poke=0x40000104:0x4D000000 poke=0x4D00000C:{7|8} poke=0x4D000014:{9|6}
PON_FUNC(0x001532B5) void MeshMender::AppendToMapping(u32 index, u32 originalCount, MMVector<u32>& mapping) {
    if (index >= originalCount)
        index = mapping[index];
    mapping.push_back(index);
}

// ---- library instances (3) -------------------------------------------------------------------------------------
// The out-of-line ~vector<vector<u32>> (only the unwind tables refer to it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001532DB) void __thiscall MMVectorVectorU32_Destroy(MMVector<MMVector<u32> >* v) {
    v->~MMVector();
}

// _Tidy (the destructor's body): erases everything and frees the head.
// PON_TEST: conv=thiscall ret=void use=maptree poke=0x4F000104:0x4B000000
template <> PON_FUNC(0x001532E0) void MMTree<MMVertexChildren>::_Tidy() {
    MMTreeImpl::Tidy(this);
}

// _Insert(addLeft, where, value): links a new red node below `where` and
// rebalances. The new node (0x4B000D00, stubbed _Buynode) hangs below one of
// the tree's leaves.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=map stub=0x001530F4:0x4B000D00
// PON_TEST: poke=0x4B000D00:0x4B000000 poke=0x4B000D08:0x4B000000 poke=0x4B000D28:0
// PON_TEST: poke=0x4B000D04:{0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000500|0x4B000B00}
// PON_TEST: args=ptr,{0|1},{0x4B000000|0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000400|0x4B000A00},ptr
template <> PON_FUNC(0x0015330B) MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::_Insert(
    Iter* ret, bool addLeft, Node* where, const MMVertexChildren& value) {
    return MMTreeImpl::Insert(this, ret, addLeft, where, value);
}

// std::_Uninitialized_fill_n for vectors: dispatches on the iterator tag.
// PON_TEST: args=ptr,int,ptr,ptr ret=void
template <> PON_FUNC(0x00153472) void MM_Uninitialized_fill_n<MMVector<u32> >(MMVector<u32>* first, u32 count,
                                                                              const MMVector<u32>& value,
                                                                              MMAllocator& al) {
    MM_Uninit_fill_n(first, count, value, al, MMIterTag());
}

// ==== MeshMender (4) =========================================================================================

// The texture seam of a cylindrical mapping: when an edge's two s (or t)
// coordinates both lie in [0, 1] and differ by more than 0.5, the triangle
// wraps around; its vertex with the smaller coordinate gets a copy with the
// coordinate + 1 (once per triangle corner; a corner already split this way is
// only shifted again). The new vertex goes to the end of the list and into the
// new-to-old mapping.
// PON_FIXTURE wrapset: shallow=0x00151A58 stub=0x0015112B:0x4C000000 execute=0x001504E3,0x0015E4FC
// PON_FIXTURE wrapset: stub=0x001519F1:0x40500100 poke=0x40500100:{0x4C000000|0x4C000000|0x4C100000}
// PON_FIXTURE wrapset: deref=0x001519F1:1:4 deref=0x0015207D:1:4
// PON_FIXTURE wrapset: deref=0x00153034:0:0x38 stub=0x00150A39:{4|5|9}
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100 ret=void seeds=1024 use=wrapset
// PON_TEST: poke=0x40000104:0x4D000000 poke=0x40100104:0x4E000000 poke=0x40100108:{0x4E000000|0x4E00000C|0x4E000018}
// PON_TEST: poke=0x4E000000:{0|1|2|3} poke=0x4E000004:{1|2|3|0} poke=0x4E000008:{2|3|0|1}
// PON_TEST: poke=0x4E00000C:{3|0|1} poke=0x4E000010:{0|1|2} poke=0x4E000014:{1|2|3}
// PON_TEST: poke=0x4D000018:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD} poke=0x4D00001C:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD} poke=0x4D000050:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD} poke=0x4D000054:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD}
// PON_TEST: poke=0x4D000088:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD} poke=0x4D00008C:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD} poke=0x4D0000C0:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD} poke=0x4D0000C4:{0|0x3DCCCCCD|0x3F666666|0x3F800000|0x3F000000|0x3FC00000|0xBDCCCCCD|0x3ECCCCCD}
PON_FUNC(0x0015348F) void MeshMender::FixCylindricalWrapping(MMVector<MMVertex>& verts, MMVector<u32>& indices,
                                                             MMVector<u32>& mapping) {
    for (u32 tri = 0; tri < indices.size(); tri += 3) {
        MMIndexSet split;   // the corners of this triangle split already
        for (u32 e = 0; e < 3; ++e) {
            u32 e1 = e == 2 ? 0 : e + 1;
            f32 s0 = verts[indices[tri + e]].s;
            f32 s1 = verts[indices[tri + e1]].s;
            if (s0 <= 1.0f && s1 <= 1.0f && s0 >= 0.0f && s1 >= 0.0f && fabs((f64)s0 - (f64)s1) > 0.5f) {
                u32 low = e;
                if (s0 > s1)
                    low = e1;
                MMTreeIter<u32> found;
                if (split.find(&found, low)->m_node == split.m_head) {
                    u32 old = indices[tri + low];
                    MMVertex copy = verts[old];
                    MMTreePairIb<u32> ignored;
                    split.insert(&ignored, low);
                    copy.s += 1.0f;
                    indices[tri + low] = verts.size();
                    verts.push_back(copy);
                    AppendToMapping(old, m_OriginalNumVerts, mapping);
                } else {
                    verts[indices[tri + low]].s += 1.0f;
                }
            }
            f32 t0 = verts[indices[tri + e]].t;
            f32 t1 = verts[indices[tri + e1]].t;
            if (t0 <= 1.0f && t1 <= 1.0f && t0 >= 0.0f && t1 >= 0.0f && fabs((f64)t0 - (f64)t1) > 0.5f) {
                u32 low = e;
                if (t0 > t1)
                    low = e1;
                MMTreeIter<u32> found;
                if (split.find(&found, low)->m_node == split.m_head) {
                    u32 old = indices[tri + low];
                    MMVertex copy = verts[old];
                    MMTreePairIb<u32> ignored;
                    split.insert(&ignored, low);
                    copy.t += 1.0f;
                    indices[tri + low] = verts.size();
                    verts.push_back(copy);
                    AppendToMapping(old, m_OriginalNumVerts, mapping);
                } else {
                    verts[indices[tri + low]].t += 1.0f;
                }
            }
        }
    }
}

// ---- library instances (4) -------------------------------------------------------------------------------------
// vector<vector<u32>>::_Ufill.
// PON_TEST: conv=thiscall args=ptr,{0|1|3},ptr ret=ptr
template <> PON_FUNC(0x001537DA) MMVector<u32>* MMVector<MMVector<u32> >::_Ufill(MMVector<u32>* ptr, u32 count,
                                                                                const MMVector<u32>& value) {
    MM_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// insert(value): pair<iterator, bool>; the key comparisons run for real.
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr seeds=512 use=map poke=0x40000100:use=mapkey
// PON_TEST: poke=0x40000104:{0|0x3F800000} stub=0x0015330B:0x40100100 poke=0x40100100:{0x4B000D00|0x4B000E00}
template <> PON_FUNC(0x001537FC) MMTreePairIb<MMVertexChildren>* MMTree<MMVertexChildren>::insert(
    MMTreePairIb<MMVertexChildren>* ret, const MMVertexChildren& value) {
    return MMTreeImpl::InsertValue(this, ret, value);
}

// vector<vector<u32>>::_Insert_n (the element copies and destructions out of line).
// dead=: unreachable growth overflow, see vector<MMTriangle>::_Insert_n.
// PON_TEST: use=insn execute=0x00150A26,0x00150A65,0x0015315F,0x00152EC9,0x0015231D,0x00152BF1,0x0015E4FC
// PON_TEST: poke=0x4F000108:{0x4D000020|0x4D000040} poke=0x4F00010C:{0x4D000040|0x4D000080}
// PON_TEST: args={0x4D000000|0x4D000010|0x4D000020},{0|1|2|3|0xFFFFFFF0|0x0AAAAAAC},0x40000100 dead=0x0015390F-0x00153911 deref=0x001537DA:2@4:12
// PON_TEST: poke=0x40000104:0
// PON_TEST: poke=0x4D000004:0 poke=0x4D000014:0 poke=0x4D000024:0 poke=0x4D000034:0
template <> PON_FUNC(0x0015389D) void MMVector<MMVector<u32> >::_Insert_n(MMVector<u32>* where, u32 count,
                                                                         const MMVector<u32>& value) {
    MMVectorImpl::InsertN(this, where, count, value);
}

// ==== MeshMender (5) =========================================================================================
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00153AAA) MeshMender::~MeshMender() {}

// ---- library instances (5) -------------------------------------------------------------------------------------
// insert(hint, value): uses the hint when the value belongs right next to it.
// PON_TEST: conv=thiscall args=ptr,{0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000500|0x4B000600|0x4B000700|0x4B000800|0x4B000900|0x4B000A00|0x4B000B00|0x4B000C00|0x4B000E00},0x40000100 ret=ptr seeds=1024 use=map poke=0x40000100:use=mapkey
// PON_TEST: poke=0x40000104:{0|0x3F800000} stub=0x0015330B:0x40100100 poke=0x40100100:{0x4B000D00|0x4B000E00}
template <> PON_FUNC(0x00153ADC) MMTreeIter<MMVertexChildren>* MMTree<MMVertexChildren>::insert(
    Iter* ret, Iter where, const MMVertexChildren& value) {
    Iter next;
    if (m_size == 0) {
        _Insert(ret, true, m_head, value);
        return ret;
    }
    if (where.m_node == m_head->left) {   // begin()
        if (MMVec3Less(value.first, where.m_node->value.first)) {
            _Insert(ret, true, where.m_node, value);
            return ret;
        }
    } else if (where.m_node == m_head) {   // end()
        if (MMVec3Less(m_head->right->value.first, value.first)) {
            _Insert(ret, false, m_head->right, value);
            return ret;
        }
    } else if (MMVec3Less(value.first, where.m_node->value.first) &&
               (next = where, next._Dec(), MMVec3Less(next.m_node->value.first, value.first))) {
        if (next.m_node->right->isnil)
            _Insert(ret, false, next.m_node, value);
        else
            _Insert(ret, true, where.m_node, value);
        return ret;
    } else if (MMVec3Less(where.m_node->value.first, value.first) &&
               ((next = where, next._Inc(), next.m_node == m_head) ||
                MMVec3Less(value.first, next.m_node->value.first))) {
        if (where.m_node->right->isnil)
            _Insert(ret, false, where.m_node, value);
        else
            _Insert(ret, true, next.m_node, value);
        return ret;
    }
    MMTreePairIb<MMVertexChildren> result;
    *ret = insert(&result, value)->first;
    return ret;
}

// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000010|0x4D000020},ptr ret=ptr execute=0x00150A26
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000010|0x4D000040}
template <> PON_FUNC(0x00153C09) MMVector<u32>** MMVector<MMVector<u32> >::insert(MMVector<u32>** ret,
                                                                                 MMVector<u32>* where,
                                                                                 const MMVector<u32>& value) {
    return MMVectorImpl::Insert(this, ret, where, value);
}

// ==== MeshMender (6) =========================================================================================
// The defaults: normals smoothed within acos(0.3), tangents and binormals
// within 90 degrees, normals not weighted by area, splits not respected.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00153C46) MeshMender::MeshMender() {
    m_MinNormalsCreaseCosAngle = 0.3f;
    m_RespectExistingSplits = 0;
    m_MinTangentsCreaseCosAngle = 0.0f;
    m_MinBinormalsCreaseCosAngle = 0.0f;
    m_WeightNormalsByArea = 0.0f;
}

// ---- library instances (6) -------------------------------------------------------------------------------------
// operator[](key): inserts {key, empty list} when the key is missing.
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=256 use=map execute=0x00150E02,0x00152E47,0x0015231D,0x0015E4FC
// PON_TEST: execute=0x0015210E,0x00162774,0x0015124C,0x0011608C poke=0x40000100:use=mapkey poke=0x40000104:{0|0x3F800000}
// PON_TEST: stub=0x00153ADC:0x40100100 poke=0x40100100:{0x4B000200|0x4B000300}
template <> PON_FUNC(0x00153C9F) MMVector<u32>& MMTree<MMVertexChildren>::operator[](const Vec3& key) {
    Iter where = {_Lbound(key)};
    if (where.m_node == m_head || MMVec3Less(key, where.m_node->value.first)) {
        Iter inserted;
        where = *insert(&inserted, where, MMVertexChildren(key, MMVector<u32>()));
    }
    return where.m_node->value.second;
}

// push_back(value).
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00150A26,0x00150A65
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000010|0x4D000040}
// PON_TEST: poke=0x4F00010C:{0x4D000010|0x4D000040}
template <> PON_FUNC(0x00153D24) void MMVector<MMVector<u32> >::push_back(const MMVector<u32>& value) {
    MMVectorImpl::PushBack(this, value);
}

// ==== MeshMender (7): grouping and the per-position passes =====================================================

// (Test: the neighbours come from FindNeighbors' out-parameters; the
// recursion runs for real and ends as every triangle is marked handled.)
// Puts `t` and, recursively, its edge neighbours among `candidates` into
// smoothing groups: a triangle joins the group of a neighbour whose vector it
// can be averaged with (the second neighbour's group wins when both qualify),
// else it starts a new group. Each group lists triangle ids.
// PON_TEST: conv=thiscall args={0|0x4C000000},0x40000100,0x40100100,0x40200100,0x40300100,0x40400100 ret=void seeds=512
// PON_TEST: poke=0x4C000030:{0|0|1} poke=0x4C000034:{0xFFFFFFFF|2} poke=0x4C000038:5
// PON_TEST: out=0x001531FF:2:{0|0x4C100000|0x4C200000} out=0x001531FF:3:{0|0x4C200000|0x4C100000}
// PON_TEST: poke=0x4C100034:{0xFFFFFFFF|1|3} poke=0x4C200034:{0xFFFFFFFF|0|2} poke=0x4C100030:{0|1} poke=0x4C200030:{0|1}
// PON_TEST: poke=0x40300100:0x4E000000 poke=0x4E000000:0x00150D49 stub=0x00150D49:{0|1}
// PON_TEST: poke=0x40100104:0x4D000000 poke=0x40100108:0x4D000040 stub=0x00150A26:{0|4|7}
// PON_TEST: deref=0x00152FB4:0:4 deref=0x00153D24:0@4:12
PON_FUNC(0x00153D64) void MeshMender::BuildGroups(MMTriangle* t, MMVector<u32>& candidates,
                                                  MMVector<MMVector<u32> >& groups, MMVector<MMVertex>& verts,
                                                  CanSmoothChecker* checker, const f32& minCreaseAngle) {
    if (t == NULL || t->handled)
        return;
    MMTriangle* neighbor1 = NULL;
    MMTriangle* neighbor2 = NULL;
    FindNeighbors(t, candidates, neighbor1, neighbor2, verts);
    if (neighbor1 != NULL && neighbor1->group != 0xFFFFFFFF && checker->CanSmooth(t, neighbor1, minCreaseAngle)) {
        groups.m_first[neighbor1->group].push_back(t->myID);
        t->group = neighbor1->group;
    }
    if (neighbor2 != NULL && neighbor2->group != 0xFFFFFFFF && checker->CanSmooth(t, neighbor2, minCreaseAngle)) {
        groups.m_first[neighbor2->group].push_back(t->myID);
        t->group = neighbor2->group;
    }
    if (t->group == 0xFFFFFFFF) {
        t->group = groups.size();
        groups.push_back(MMVector<u32>());
        groups.m_last[-1].push_back(t->myID);
    }
    t->handled = true;
    BuildGroups(neighbor1, candidates, groups, verts, checker, minCreaseAngle);
    BuildGroups(neighbor2, candidates, groups, verts, checker, minCreaseAngle);
}

// Builds the triangle list (with face vectors) from the index list, the
// identity new-to-old mapping, and the map from each position to the
// triangles that use it.
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,0x40200100,{0|1} ret=void seeds=256
// PON_TEST: stub=0x00150A39:{0|1|2|1} execute=0x0015E4FC,0x00150A10 poke=0x40100104:0x4E000000
// PON_TEST: poke=0x40100108:{0x4E000000|0x4E00000C|0x4E000018} poke=0x4E000000:{0|1} poke=0x4E000004:{1|2}
// PON_TEST: poke=0x4E000008:{2|0} poke=0x4E00000C:{3|1} poke=0x4E000010:{0|3} poke=0x4E000014:{1|2}
// PON_TEST: poke=0x4F000118:0x4C000000 poke=0x4F00011C:{0x4C000000|0x4C00003C|0x4C000078}
// PON_TEST: poke=0x4C000000:{0|1} poke=0x4C000004:{1|2} poke=0x4C000008:2 poke=0x4C00003C:{2|3} poke=0x4C000040:0
// PON_TEST: poke=0x4C000044:1 poke=0x40000104:0x4D000000
// PON_TEST: out=0x001519AF:0:{0x4F000100|0x4B000000|0x4B000000} poke=0x4F000128:0x4F000100
// PON_TEST: stub=0x00153C9F:0x4B100000
// PON_TEST: deref=0x00152F74:0:12 deref=0x00152F74:0@0x38:4 deref=0x00152FB4:0:4 deref=0x001519AF:1:12 deref=0x00153C9F:0:12
// PON_TEST: deref=0x00152C38:0@4:12
PON_FUNC(0x00153EA7) void MeshMender::SetUpData(MMVector<MMVertex>& verts, MMVector<u32>& indices,
                                                MMVector<u32>& mapping, s32 computeNormals) {
    for (u32 i = 0; i < verts.size(); ++i)
        mapping.push_back(i);
    m_OriginalNumVerts = verts.size();
    for (u32 j = 0; j < indices.size(); j += 3) {
        MMTriangle t;   // handled / group are set by the passes
        t.indices[0] = indices[j];
        t.indices[1] = indices[j + 1];
        t.indices[2] = indices[j + 2];
        ComputeFaceVectors(&t, verts, computeNormals);
        t.myID = m_Triangles.size();
        m_Triangles.push_back(t);
    }
    for (u32 i = 0; i < m_Triangles.size(); ++i) {
        for (u32 k = 0; k < 3; ++k) {
            Vec3 pos = verts[m_Triangles.m_first[i].indices[k]].pos;
            MMTreeIter<MMVertexChildren> found;
            m_VertexChildrenMap.find(&found, pos);
            if (found.m_node != m_VertexChildrenMap.m_head) {
                found.m_node->value.second.push_back(i);
            } else {
                MMVector<u32> empty;
                m_VertexChildrenMap[pos] = empty;
                m_VertexChildrenMap[pos].push_back(i);
            }
        }
    }
}

// The element count of a vector computed inline (MSVC inlined size() here).
template <class T>
static MM_INLINE u32 MMInlineSize(const MMVector<T>& v) {
    return v.m_first == 0 ? 0 : v.m_last - v.m_first;
}

// The per-position pass shared by normals, tangents and binormals: groups the
// triangles at `pos` (BuildGroups with the vector's checker and crease angle),
// averages each group's face vectors, and gives every vertex at `pos` its
// group's vector; a vertex already used by an earlier group is duplicated
// (appended, mapped to its original, and the group's triangles re-indexed).
// The sums add the face vector and the running sum in the order MSVC used per
// vector kind (`sumFirstX`: the x sum is sum + face).
template <class Checker, bool sumFirstX>
static MM_INLINE void MMProcessVectors(MeshMender* self, MMVector<u32>& triIDs, MMVector<MMVertex>& verts,
                                       MMVector<u32>& mapping, Vec3& pos, const f32& minCreaseAngle,
                                       Vec3 MMTriangle::*faceVector, Vec3 MMVertex::*vertexVector) {
    MMVector<MMVector<u32> > groups;
    for (u32 i = 0; i < triIDs.size(); ++i) {
        MMTriangle& t = self->m_Triangles.m_first[triIDs[i]];
        t.group = 0xFFFFFFFF;
        t.handled = false;
    }
    Checker checker;
    for (u32 i = 0; i < triIDs.size(); ++i) {
        MMTriangle* t = &self->m_Triangles.m_first[triIDs[i]];
        if (!t->handled)
            self->BuildGroups(t, triIDs, groups, verts, &checker, minCreaseAngle);
    }

    MMVector<Vec3> groupVectors;
    for (u32 g = 0; g < MMInlineSize(groups); ++g) {
        Vec3 sum;
        sum.x = 0.0f;
        sum.y = 0.0f;
        sum.z = 0.0f;
        MMVector<u32>& group = groups.m_first[g];
        for (u32 k = 0; k < group.size(); ++k) {
            const Vec3& face = self->m_Triangles.m_first[group.m_first[k]].*faceVector;
            sum.x = sumFirstX ? sum.x + face.x : face.x + sum.x;
            sum.y = face.y + sum.y;
            sum.z = face.z + sum.z;
        }
        sum.Normalize_00023E46();
        groupVectors.push_back(sum);
    }

    MMIndexSet seen;   // vertices given a vector by an earlier group
    for (u32 g = 0; g < MMInlineSize(groups); ++g) {
        MMVector<u32>& group = groups.m_first[g];
        MMIndexSet thisGroup;
        for (u32 k = 0; k < group.size(); ++k) {
            u32 tri = group.m_first[k];
            for (u32 j = 0; j < 3; ++j) {
                if (!MM_Vec3Equals_0004CA48(&verts.m_first[self->m_Triangles.m_first[tri].indices[j]].pos, &pos))
                    continue;
                MMTreeIter<u32> found;
                if (seen.find(&found, self->m_Triangles.m_first[tri].indices[j])->m_node == seen.m_head) {
                    verts.m_first[self->m_Triangles.m_first[tri].indices[j]].*vertexVector =
                        groupVectors.m_first[g];
                } else {
                    MMVertex copy;
                    copy = verts.m_first[self->m_Triangles.m_first[tri].indices[j]];
                    copy.*vertexVector = groupVectors.m_first[g];
                    u32 old = self->m_Triangles.m_first[tri].indices[j];
                    u32 newIndex = verts.size();
                    verts.push_back(copy);
                    self->AppendToMapping(old, self->m_OriginalNumVerts, mapping);
                    self->UpdateIndices(old, newIndex, group);
                }
                MMTreePairIb<u32> ignored;
                thisGroup.insert(&ignored, self->m_Triangles.m_first[tri].indices[j]);
            }
        }
        for (MMTreeIter<u32> it = thisGroup.begin(); it.m_node != thisGroup.m_head; it._Inc()) {
            MMTreePairIb<u32> ignored;
            seen.insert(&ignored, it.m_node->value);
        }
    }
}

// The per-position passes (normals only when Mend computes them).
// The test: three triangles (ids 0-2 at 0x4C000000) at the position; the
// grouping is stubbed and its groups vector (0x4E000000: {0, 1}, {2}) is
// written through its out-parameter; the sets' head nodes come from a stubbed
// _Buynode (0x4A000000), and a stubbed insert points the set at a one-node
// tree (0x4A800000) so that the merge loop runs; find's result (read back
// through its returned pointer, as the original does) is chosen; the
// group vectors' push_back is stubbed and points their list at 0x4B000000.
// (Executed callees run their whole call tree for real, including the real
// allocator: allocating callees are stubbed or run `shallow`.)
// PON_FIXTURE pass: conv=thiscall args=0x40000100,0x40100100,0x40200100,float,float,float ret=void seeds=512
// PON_FIXTURE pass: execute=0x0015E4FC,0x00150EE6,0x00023E46,0x00019E36,0x001504E3 shallow=0x00151A58
// PON_FIXTURE pass: out=0x00152FF4:ecx@4:0x4B000000 deref=0x00152FF4:0:12
// PON_FIXTURE pass: stub=0x0015112B:0x4A000000 out=0x0015207D:ecx@4:0x4A800000
// PON_FIXTURE pass: stub=0x001519F1:0x40500100 poke=0x40500100:{0x4A000000|0x4A800000|0x4A900000}
// PON_FIXTURE pass: deref=0x001519F1:1:4 deref=0x0015207D:1:4
// PON_FIXTURE pass: poke=0x4A800000:0x4A900000 poke=0x4A800004:0x4A900000 poke=0x4A800008:0x4A900000 poke=0x4A800010:0x101
// PON_FIXTURE pass: poke=0x4A900000:0x4A800000 poke=0x4A900004:0x4A800000 poke=0x4A900008:0x4A800000 poke=0x4A900010:0
// PON_FIXTURE pass: poke=0x4A90000C:{1|7}
// PON_FIXTURE pass: stub=0x0004CA48:{0|1|1} stub=0x00150A39:{3|4} deref=0x00153034:0:0x38 deref=0x00153D64:4:4
// PON_FIXTURE pass: out=0x00153D64:2@4:0x4E000000 out=0x00153D64:2@8:{0x4E000010|0x4E000020}
// PON_FIXTURE pass: poke=0x4E000004:0x4E100000 poke=0x4E000008:{0x4E100004|0x4E100008} poke=0x4E000014:0x4E100010
// PON_FIXTURE pass: poke=0x4E000018:0x4E100014 poke=0x4E100000:{0|1} poke=0x4E100004:{1|2} poke=0x4E100010:{2|0}
// PON_FIXTURE pass: poke=0x40000104:0x4D000000 poke=0x40000108:{0x4D000004|0x4D000008|0x4D00000C}
// PON_FIXTURE pass: poke=0x4D000000:0 poke=0x4D000004:1 poke=0x4D000008:2 poke=0x4F000118:0x4C000000
// PON_FIXTURE pass: poke=0x4C000000:{0|1} poke=0x4C000004:{1|2} poke=0x4C000008:{2|3}
// PON_FIXTURE pass: poke=0x4C00003C:{2|0} poke=0x4C000040:{3|1} poke=0x4C000044:{0|4}
// PON_FIXTURE pass: poke=0x4C000078:{1|3} poke=0x4C00007C:{4|0} poke=0x4C000080:{2|1}
// PON_FIXTURE pass: poke=0x4C00000C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000010:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000014:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000018:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C00001C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000020:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000024:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000028:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C00002C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000048:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C00004C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000050:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000054:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000058:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C00005C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000060:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000064:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000068:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000084:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000088:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C00008C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C000090:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000094:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C000098:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_FIXTURE pass: poke=0x4C00009C:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C0000A0:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000} poke=0x4C0000A4:{0|0x3F800000|0x3E99999A|0xBF000000|0x40400000}
// PON_TEST: use=pass
PON_FUNC(0x0015403F) void MeshMender::ProcessNormals(MMVector<u32>& triIDs, MMVector<MMVertex>& verts,
                                                     MMVector<u32>& mapping, Vec3 pos) {
    MMProcessVectors<CanSmoothNormalsChecker, false>(this, triIDs, verts, mapping, pos, m_MinNormalsCreaseCosAngle,
                                                     &MMTriangle::normal, &MMVertex::normal);
}

// PON_TEST: use=pass
PON_FUNC(0x00154420) void MeshMender::ProcessTangents(MMVector<u32>& triIDs, MMVector<MMVertex>& verts,
                                                      MMVector<u32>& mapping, Vec3 pos) {
    MMProcessVectors<CanSmoothTangentsChecker, true>(this, triIDs, verts, mapping, pos, m_MinTangentsCreaseCosAngle,
                                                     &MMTriangle::tangent, &MMVertex::tangent);
}

// PON_TEST: use=pass
PON_FUNC(0x001547F4) void MeshMender::ProcessBinormals(MMVector<u32>& triIDs, MMVector<MMVertex>& verts,
                                                       MMVector<u32>& mapping, Vec3 pos) {
    MMProcessVectors<CanSmoothBinormalsChecker, true>(this, triIDs, verts, mapping, pos,
                                                      m_MinBinormalsCreaseCosAngle, &MMTriangle::binormal,
                                                      &MMVertex::binormal);
}

// Mend: stores the options, optionally fixes cylindrical texture wrapping,
// sets up the triangles, runs the per-position passes for every position, then
// writes the final indices and orthogonalizes the tangent bases.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float,float,float,float,{0|1|2},{0|1},{0|1|2} ret=bool seeds=256
// PON_TEST: poke=0x4F000128:0x4B000000 use=maptree execute=0x00150F1C
PON_FUNC(0x00154BC8) bool MeshMender::Mend(MMVector<MMVertex>& verts, MMVector<u32>& indices, MMVector<u32>& mapping,
                                          f32 minNormalsCreaseCosAngle, f32 minTangentsCreaseCosAngle,
                                          f32 minBinormalsCreaseCosAngle, f32 weightNormalsByArea,
                                          s32 computeNormals, s32 respectExistingSplits,
                                          s32 fixCylindricalWrapping) {
    m_MinNormalsCreaseCosAngle = minNormalsCreaseCosAngle;
    m_MinTangentsCreaseCosAngle = minTangentsCreaseCosAngle;
    m_MinBinormalsCreaseCosAngle = minBinormalsCreaseCosAngle;
    m_WeightNormalsByArea = weightNormalsByArea;
    m_RespectExistingSplits = respectExistingSplits;
    if (fixCylindricalWrapping == 1)
        FixCylindricalWrapping(verts, indices, mapping);
    SetUpData(verts, indices, mapping, computeNormals);
    for (MMTreeIter<MMVertexChildren> it = m_VertexChildrenMap.begin(); it.m_node != m_VertexChildrenMap.m_head;
         it._Inc()) {
        Vec3 pos = it.m_node->value.first;
        if (computeNormals == 1)
            ProcessNormals(it.m_node->value.second, verts, mapping, pos);
        ProcessTangents(it.m_node->value.second, verts, mapping, pos);
        ProcessBinormals(it.m_node->value.second, verts, mapping, pos);
    }
    WriteIndices(indices);
    OrthogonalizeTangentBasis(verts);
    return true;
}
