// MeshMender.h - the mesh "mender" that splits and welds vertices and computes
// smoothed normals, tangents and binormals (0x00150486-0x00154D06).
//
// Class names from RTTI: MeshMender, its nested MeshMender::CanSmoothChecker
// and the three checkers CanSmoothNormalsChecker / CanSmoothTangentsChecker /
// CanSmoothBinormalsChecker. The design (Mend with crease angles, an
// area-weighting factor, "respect existing splits", cylindrical wrapping fix)
// matches NVIDIA's public MeshMender; member and method names follow that
// library (hypothesis), the code is reconstructed from the binary only.
//
// The containers are VC7.1 Dinkumware STL instances (vector, set, map). The
// reconstruction has no STL, so the instances are mirrored below as templates
// with their exact layout (MM-prefixed names; the members keep the library's
// names). Every member that exists out of line in the original is declared
// here and bound to its address in MeshMender.cpp by an explicit
// specialization (PON_FUNC) or a PON_REF (instances other files own). Members
// returning a class (iterator, pair) return it, as MSVC does, through a hidden
// pointer made an explicit first parameter.
#pragma once
#include <pon/pon.h>

#include "SU/DkStdexcept.h"
#include "unknown/Vec3.h"

// ---- library helpers ------------------------------------------------------------------------
struct MMAllocator {};   // std::allocator<T> (empty; one byte inside a container)
struct MMIterTag {};     // iterator category tag (empty, passed by value, never initialised)

// Placement new (constructs in given storage; no allocation).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// ---- mesh data ------------------------------------------------------------------------------------
// A vertex (0x38 bytes).
struct MMVertex {
    Vec3 pos;        // 0x00
    Vec3 normal;     // 0x0C
    f32 s;           // 0x18: texture coordinates
    f32 t;           // 0x1C
    Vec3 tangent;    // 0x20
    Vec3 binormal;   // 0x2C

    // The default constructor zeroes every field (inline).
    MMVertex() {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        normal.x = 0.0f;
        normal.y = 0.0f;
        normal.z = 0.0f;
        s = 0.0f;
        t = 0.0f;
        tangent.x = 0.0f;
        tangent.y = 0.0f;
        tangent.z = 0.0f;
        binormal.x = 0.0f;
        binormal.y = 0.0f;
        binormal.z = 0.0f;
    }
    // The implicit copy constructor and assignment: one body (0x001504E3) for
    // both (identical code); the assignment is mapped in config/symbols.d.
    MMVertex(const MMVertex& other);
    MMVertex& operator=(const MMVertex& other);
};
PON_SIZE(MMVertex, 0x38);
PON_OFFSET(MMVertex, s, 0x18);
PON_OFFSET(MMVertex, tangent, 0x20);
PON_OFFSET(MMVertex, binormal, 0x2C);

// A triangle (0x3C bytes).
struct MMTriangle {
    u32 indices[3];   // 0x00: vertex indices
    Vec3 normal;      // 0x0C: face normal
    Vec3 tangent;     // 0x18
    Vec3 binormal;    // 0x24
    bool handled;     // 0x30: already put into a group
    u32 group;        // 0x34: smoothing group of the current pass (0xFFFFFFFF: none)
    u32 myID;         // 0x38: index in MeshMender::m_Triangles

    MMTriangle() {}
    MMTriangle(const MMTriangle& other);              // 0x00150ABA (implicit: the array copied as a block)
    MMTriangle& operator=(const MMTriangle& other);   // 0x00150C0A (implicit: the array element by element)
};
PON_SIZE(MMTriangle, 0x3C);
PON_OFFSET(MMTriangle, normal, 0x0C);
PON_OFFSET(MMTriangle, tangent, 0x18);
PON_OFFSET(MMTriangle, binormal, 0x24);
PON_OFFSET(MMTriangle, handled, 0x30);
PON_OFFSET(MMTriangle, group, 0x34);

// The map's key order (cdecl; std::less<Vec3> inlined around it): x, then y, then z.
bool MMVec3Less(const Vec3& a, const Vec3& b);   // 0x00150486

// ---- std::vector<T> ---------------------------------------------------------------------------------
struct MMVectorBase {
    void _Xlen() const;   // 0x00151D9F: throws length_error("vector<T> too long") (one body for every instance)
};

template <class T>
struct MMVector : MMVectorBase {
    typedef T value_type;
    MMAllocator m_alval;   // 0x00
    T* m_first;            // 0x04
    T* m_last;             // 0x08
    T* m_end;              // 0x0C

    MMVector() : m_first(0), m_last(0), m_end(0) {}
    MMVector(const MMVector& other);
    ~MMVector() { _Tidy(); }
    MMVector& operator=(const MMVector& other);

    static u32 max_size() { return 0xFFFFFFFFu / sizeof(T); }
    u32 size() const;
    u32 capacity() const;
    T& operator[](u32 i) { return m_first[i]; }
    T** insert(T** ret, T* where, const T& value);
    void push_back(const T& value);
    bool _Buy(u32 count);
    void _Insert_n(T* where, u32 count, const T& value);
    T* _Ufill(T* ptr, u32 count, const T& value);
    void _Tidy();
};

// ---- std::set / std::map (red-black tree) --------------------------------------------------------------
enum { MM_RED = 0, MM_BLACK = 1 };   // node colours

template <class V>
struct MMTreeNode {
    MMTreeNode* left;     // 0x00
    MMTreeNode* parent;   // 0x04
    MMTreeNode* right;    // 0x08
    V value;              // 0x0C
    char color;           // MM_RED / MM_BLACK
    char isnil;           // 1 for the head node

    MMTreeNode(MMTreeNode* l, MMTreeNode* p, MMTreeNode* r, const V& v, char c);
    void DestroyValue();   // the allocator's destroy(&value)
};

// pair<const Vec3, vector<u32>>: a position and the triangles that use it.
struct MMVertexChildren {
    Vec3 first;
    MMVector<u32> second;

    MMVertexChildren(const Vec3& key, const MMVector<u32>& value);   // 0x00152E47
    MMVertexChildren(const MMVertexChildren& other);                 // 0x00152BC8
    ~MMVertexChildren() { ; }   // 0x00151A2B (compiler-generated, see config/generated_functions.d)
};
PON_SIZE(MMVertexChildren, 0x1C);
PON_SIZE(MMVector<u32>, 0x10);
PON_OFFSET(MMVector<u32>, m_first, 0x04);

template <class V>
struct MMTreeIter {
    MMTreeNode<V>* m_node;
    void _Inc();
    void _Dec();
};

template <class V>
struct MMTreePairIb {   // pair<iterator, bool>
    MMTreeIter<V> first;
    bool second;
};

// Key access and order of the two instances.
template <class V>
struct MMTreeTraits;
template <>
struct MMTreeTraits<u32> {   // std::set<u32>
    typedef u32 Key;
    static const u32& key(const u32& v) { return v; }
    static bool less(const u32& a, const u32& b) { return a < b; }
    static u32 max_size() { return 0x3FFFFFFF; }
};
template <>
struct MMTreeTraits<MMVertexChildren> {   // std::map<Vec3, vector<u32>>
    typedef Vec3 Key;
    static const Vec3& key(const MMVertexChildren& v) { return v.first; }
    static bool less(const Vec3& a, const Vec3& b) { return MMVec3Less(a, b); }
    static u32 max_size() { return 0x9249249; }
};

template <class V>
struct MMTree {
    typedef MMTreeNode<V> Node;
    typedef MMTreeIter<V> Iter;
    typedef typename MMTreeTraits<V>::Key Key;

    u8 m_comp;        // 0x00: comparator and allocators (empty)
    Node* m_head;     // 0x04: left = leftmost, parent = root, right = rightmost
    u32 m_size;       // 0x08

    MMTree() { _Init(); }
    ~MMTree() { _Tidy(); }

    Iter begin() { Iter it = {m_head->left}; return it; }
    Iter end() { Iter it = {m_head}; return it; }

    void _Init();
    void _Tidy();
    void clear();
    void _Erase(Node* root);
    Node* _Buynode();
    Node* _Buynode(Node* left, Node* parent, Node* right, const V& value, char color);
    Iter* erase(Iter* ret, Iter where);
    Iter* erase(Iter* ret, Iter first, Iter last);
    MMTreePairIb<V>* insert(MMTreePairIb<V>* ret, const V& value);
    Iter* insert(Iter* ret, Iter where, const V& value);
    Iter* _Insert(Iter* ret, bool addLeft, Node* where, const V& value);
    Node* _Lbound(const Key& key) const;
    Iter* find(Iter* ret, const Key& key);
    void _Lrotate(Node* where);
    void _Rrotate(Node* where);
    MMVector<u32>& operator[](const Vec3& key);   // map only
};
typedef MMTree<u32> MMIndexSet;                     // std::set<u32>
typedef MMTree<MMVertexChildren> MMVertexChildrenMap;   // std::map<Vec3, vector<u32>>
PON_SIZE(MMIndexSet, 0x0C);
PON_SIZE(MMTreeNode<u32>, 0x14);
PON_SIZE(MMTreeNode<MMVertexChildren>, 0x2C);
PON_OFFSET(MMTreeNode<MMVertexChildren>, color, 0x28);
PON_OFFSET(MMTreeNode<u32>, color, 0x10);

// ---- MeshMender ----------------------------------------------------------------------------------
class MeshMender {
public:
    // Decides whether two triangles' vectors may be averaged (one per vector kind).
    class CanSmoothChecker {
    public:
        virtual bool CanSmooth(MMTriangle* t1, MMTriangle* t2, const f32& minCreaseAngle) = 0;
    };

    MeshMender();    // 0x00153C46
    ~MeshMender();   // 0x00153AAA

    f32 m_MinNormalsCreaseCosAngle;     // 0x00
    f32 m_MinTangentsCreaseCosAngle;    // 0x04
    f32 m_MinBinormalsCreaseCosAngle;   // 0x08
    f32 m_WeightNormalsByArea;          // 0x0C: 0 = unweighted, 1 = by area
    s32 m_RespectExistingSplits;        // 0x10: 1 = share edges by index, else by position
    MMVector<MMTriangle> m_Triangles;   // 0x14
    MMVertexChildrenMap m_VertexChildrenMap;   // 0x24: triangles per vertex position
    u32 m_OriginalNumVerts;             // 0x30

    // Edge tests (MeshMender.cpp).
    bool TriHasEdge(const u32& p0, const u32& p1, const u32& triA, const u32& triB,
                    const u32& triC);                                            // 0x001506B0
    bool TriHasEdge(const Vec3& p0, const Vec3& p1, const Vec3& triA, const Vec3& triB,
                    const Vec3& triC);                                           // 0x0015070E
    bool SharesEdgeRespectSplits(MMTriangle* t1, MMTriangle* t2, MMVector<MMVertex>& verts);   // 0x001507CC
    void GetGradients(const MMVertex& v0, const MMVertex& v1, const MMVertex& v2, Vec3& tangent,
                      Vec3& binormal);                                           // 0x00150864
    bool SharesEdge(MMTriangle* t1, MMTriangle* t2, MMVector<MMVertex>& verts);  // 0x00151272
    void ComputeFaceVectors(MMTriangle* t, MMVector<MMVertex>& verts, s32 computeNormals);   // 0x001513E3
    void OrthogonalizeTangentBasis(MMVector<MMVertex>& verts);                  // 0x00151557
    void UpdateIndices(u32 oldIndex, u32 newIndex, MMVector<u32>& triangles);    // 0x00151B02
    void WriteIndices(MMVector<u32>& indices);                                   // 0x00151B5A
    void FindNeighbors(MMTriangle* t, MMVector<u32>& candidates, MMTriangle*& neighbor1, MMTriangle*& neighbor2,
                       MMVector<MMVertex>& verts);                               // 0x001531FF
    void AppendToMapping(u32 index, u32 originalCount, MMVector<u32>& mapping);  // 0x001532B5
    void FixCylindricalWrapping(MMVector<MMVertex>& verts, MMVector<u32>& indices,
                                MMVector<u32>& mapping);                         // 0x0015348F
    void BuildGroups(MMTriangle* t, MMVector<u32>& candidates, MMVector<MMVector<u32> >& groups,
                     MMVector<MMVertex>& verts, CanSmoothChecker* checker,
                     const f32& minCreaseAngle);                                  // 0x00153D64
    void SetUpData(MMVector<MMVertex>& verts, MMVector<u32>& indices, MMVector<u32>& mapping,
                   s32 computeNormals);                                           // 0x00153EA7
    void ProcessNormals(MMVector<u32>& triIDs, MMVector<MMVertex>& verts, MMVector<u32>& mapping,
                        Vec3 pos);                                                // 0x0015403F
    void ProcessTangents(MMVector<u32>& triIDs, MMVector<MMVertex>& verts, MMVector<u32>& mapping,
                         Vec3 pos);                                               // 0x00154420
    void ProcessBinormals(MMVector<u32>& triIDs, MMVector<MMVertex>& verts, MMVector<u32>& mapping,
                          Vec3 pos);                                              // 0x001547F4
    // The entry point (the SG mesh code, 0x001645D1): always returns true.
    bool Mend(MMVector<MMVertex>& verts, MMVector<u32>& indices, MMVector<u32>& mapping,
              f32 minNormalsCreaseCosAngle, f32 minTangentsCreaseCosAngle, f32 minBinormalsCreaseCosAngle,
              f32 weightNormalsByArea, s32 computeNormals, s32 respectExistingSplits,
              s32 fixCylindricalWrapping);                                        // 0x00154BC8
};
PON_SIZE(MeshMender, 0x34);
PON_OFFSET(MeshMender, m_Triangles, 0x14);
PON_OFFSET(MeshMender, m_VertexChildrenMap, 0x24);
PON_OFFSET(MeshMender, m_OriginalNumVerts, 0x30);

class CanSmoothNormalsChecker : public MeshMender::CanSmoothChecker {
public:
    virtual bool CanSmooth(MMTriangle* t1, MMTriangle* t2, const f32& minCreaseAngle);   // 0x00150D49
};
class CanSmoothTangentsChecker : public MeshMender::CanSmoothChecker {
public:
    virtual bool CanSmooth(MMTriangle* t1, MMTriangle* t2, const f32& minCreaseAngle);   // 0x0015053E
};
class CanSmoothBinormalsChecker : public MeshMender::CanSmoothChecker {
public:
    virtual bool CanSmooth(MMTriangle* t1, MMTriangle* t2, const f32& minCreaseAngle);   // 0x001505F7
};
