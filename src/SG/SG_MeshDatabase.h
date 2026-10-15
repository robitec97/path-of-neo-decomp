// SG_MeshDatabase.h - meshes and the mesh connectivity database of
// Z:\M3\Code\SG\SG_MeshDatabase.cpp (0x00162EAC-0x0016529B).
//
// Class names are RTTI: sgMesh (sgRenderElement, vftable 0x002ADA00) and
// sgMeshDatabase (no base, vftable 0x002ADA1C). Method, field and helper names
// are descriptive hypotheses (only sgStripifyMesh is named by its messages).
// The containers are VC7.1 Dinkumware vector instances, mirrored with their
// exact layout as in SU/SU_DataSet.h (members keep the library's names).
#pragma once
#include <pon/pon.h>

#include "unknown/SG_IndexBuffer.h"
#include "unknown/SG_RenderElement.h"
#include "SU/SU_DataSet.h"   // DkAllocator, DkNonscalarPtrTag

// ---- the vertex buffer, as the mesh code uses it (SG_VertexBuffer.cpp) ---------------------
// A locked vertex element: element i is at data + i * stride.
struct sgVertexLock {
    u32 stride;                // 0x00
    u8* data;                  // 0x04
    u32 count;                 // 0x08
    u32 m_0C;                  // 0x0C
    sgVertexLock() : stride(0), data(0), count(0), m_0C(0) {}
};
PON_SIZE(sgVertexLock, 0x10);

// Format bits (+0x10): which elements a vertex has.
enum {
    SG_VB_POSITION = 0x1,          // float3
    SG_VB_POSITION_W = 0x2,        // float4
    SG_VB_NORMAL = 0x4,            // float3
    SG_VB_PACKED_NORMAL = 0x8,     // 11:11:10
    SG_VB_FLOAT4 = 0x10,           // float4 (hypothesis: a colour)
    SG_VB_COLOUR = 0x20,           // u32
    SG_VB_FRAME = 0x1000,          // three float3 (0x1000, 0x2000, 0x4000): tangent, binormal, normal
    SG_VB_PACKED_FRAME = 0x20000,  // packed (0x20000, 0x40000, 0x80000)
};

// sgVertexBuffer_Xbox (0x38 bytes; base sgVertexBuffer : suSharedObject).
class sgMeshVertexBuffer : public suSharedObject {
public:
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void Unlock();     // 4 (+0x10): 0x00171185 (hypothesis)

    // The element accessors: false when the format lacks the element.
    u8 LockPositions_00170C5B(sgVertexLock* lock);
    u8 LockPositionsW_00170CA5(sgVertexLock* lock);
    u8 LockNormals_00170CEF(sgVertexLock* lock);
    u8 LockPackedNormals_00170D39(sgVertexLock* lock);
    u8 LockFloat4_00170D83(sgVertexLock* lock);
    u8 LockColours_00170DCD(sgVertexLock* lock);
    u8 LockTexCoords_00170E61(sgVertexLock* lock, s32 set);
    u8 LockWeights_00170ECE(sgVertexLock* lock, s32 set);
    u8 LockFrame_00170F29(sgVertexLock* lock, s32 axis);
    u8 LockPackedFrame_00170F8E(sgVertexLock* lock, s32 axis);

    s32 m_count;               // 0x08: vertices
    u32 m_0C;
    u32 m_format;              // 0x10
    u8 m_14[0x38 - 0x14];
};
PON_SIZE(sgMeshVertexBuffer, 0x38);

// ---- sgMesh --------------------------------------------------------------------------------
// A vertex buffer, optionally an index buffer, the material (sgRenderElement)
// and the original vertex of each vertex (made by the tangent builder). The
// buffers are reference counted (the constructor takes references, the
// setters swap them; the destructor releases only the material).
class sgMesh : public sgRenderElement {
public:
    sgMesh(sgMeshVertexBuffer* vertices, sgIndexBuffer* indices, suSharedObject* material, suSharedObject* extra,
           u32* vertexMap);                                    // 0x00162EAC
    virtual ~sgMesh();                                         // 0: 0x00162F08 (deleting 0x00162FE8)
    virtual void Draw();                                       // 1: 0x001634DC
    // Slots 4 (the empty 0x00023ECD) and 5 (0x00018760, false) are inherited
    // folded bodies; not called here.
    virtual void vf04();
    virtual u8 vf05();

    sgMeshVertexBuffer* GetVertexBuffer();                     // 0x00117B81 (folded getter, another file)
    sgIndexBuffer* GetIndexBuffer();                           // 0x00162F13
    u32* GetVertexMap();                                       // 0x00162F17 (folded getter)
    void SetIndexBuffer(sgIndexBuffer* indices);               // 0x00162F1B
    void SetExtra(suSharedObject* extra);                      // 0x00162F3C
    void DrawNormals();                                        // 0x0016303B: debug lines

    u32* m_vertexMap;              // 0x08
    sgMeshVertexBuffer* m_vertices;   // 0x0C
    suSharedObject* m_extra;       // 0x10: a second shared object (unknown; NULL from the tangent builder)
    sgIndexBuffer* m_indices;      // 0x14
    u32 m_18;                      // 0x18: cleared by the constructor
};
PON_SIZE(sgMesh, 0x1C);
PON_OFFSET(sgMesh, m_vertexMap, 0x08);
PON_OFFSET(sgMesh, m_indices, 0x14);

// The debug line vertex of DrawNormals (DrawPrimitiveUP stride 0x18).
struct sgMeshLineVertex {
    f32 x, y, z;
    u32 colour;                    // 0x0C
    f32 u, v;                      // 0x10
    sgMeshLineVertex& operator=(const sgMeshLineVertex& other);   // 0x00162F5D (out of line)
};
PON_SIZE(sgMeshLineVertex, 0x18);

// ---- std::vector<u16> ------------------------------------------------------------------------------
struct sgU16Vector {
    DkAllocator m_alval;
    u16* m_first;                  // 0x04
    u16* m_last;                   // 0x08
    u16* m_end;                    // 0x0C
    sgU16Vector() : m_first(0), m_last(0), m_end(0) {}
    ~sgU16Vector() { _Tidy(); }
    static u32 max_size() { return 0x7FFFFFFF; }
    u32 size() const { return m_first == 0 ? 0 : m_last - m_first; }
    u32 capacity() const { return m_first == 0 ? 0 : m_end - m_first; }
    u8 empty() const;                                          // 0x001639C6
    u16* _Ufill(u16* ptr, u32 count, const u16& value);        // 0x00163528
    void _Xlen() const;                                        // 0x00163548
    void _Insert_n(u16* where, u32 count, const u16& value);   // 0x00163588
    u16** insert(u16** ret, u16* where, const u16& value);     // 0x00163733
    void push_back(const u16& value);                          // 0x00163779
    void _Tidy();                                              // 0x0011608C (folded: DataSetRecordVector::_Tidy)
};
PON_SIZE(sgU16Vector, 0x10);

// The u16 algorithms (cdecl templates of <xutility>/<memory>).
u16* sgU16_Copy_backward_opt(const u16* first, const u16* last, u16* dest, DkNonscalarPtrTag);   // 0x00162F88
void sgU16_fill_n(u16* first, u32 count, const u16& value);                                      // 0x00162FA9
u16* sgU16_Uninit_copy(const u16* first, const u16* last, u16* dest, DkAllocator& al,
                       DkNonscalarPtrTag);                                                        // 0x00162FC5
u16* sgU16_copy_backward(const u16* first, const u16* last, u16* dest);                          // 0x00163004
u16* sgU16_Uninitialized_copy(const u16* first, const u16* last, u16* dest, DkAllocator& al);    // 0x0016301E

// ---- sgMeshDatabase: edges and faces of a triangle mesh ----------------------------------------
// An edge between two vertices (v0 < v1) and up to two faces.
struct sgMeshEdge {
    u16 v0, v1;                    // 0x00
    s32 faces[2];                  // 0x04
    s32 faceCount;                 // 0x0C
};
PON_SIZE(sgMeshEdge, 0x10);

// A face: its vertices (in the order of its first two edges) and its three edges.
struct sgMeshFace {
    u16 v[3];                      // 0x00
    s32 edges[3];                  // 0x08
    sgMeshFace();                  // 0x00163836 (out of line)
};
PON_SIZE(sgMeshFace, 0x14);

struct sgMeshEdgeVector {
    DkAllocator m_alval;
    sgMeshEdge* m_first;           // 0x04
    sgMeshEdge* m_last;            // 0x08
    sgMeshEdge* m_end;             // 0x0C
    sgMeshEdgeVector() : m_first(0), m_last(0), m_end(0) {}
    ~sgMeshEdgeVector() { _Tidy(); }
    static u32 max_size() { return 0x0FFFFFFF; }
    u32 size() const;                                                       // 0x00150A26 (folded, MeshMender.cpp)
    u32 capacity() const;                                                   // 0x00150A65 (folded, MeshMender.cpp)
    sgMeshEdge* _Ufill(sgMeshEdge* ptr, u32 count, const sgMeshEdge& value);   // 0x00163CA3
    void _Xlen() const;                                                     // 0x00163CE9 (also the face vector's)
    void _Insert_n(sgMeshEdge* where, u32 count, const sgMeshEdge& value);  // 0x00163D43
    sgMeshEdge** insert(sgMeshEdge** ret, sgMeshEdge* where, const sgMeshEdge& value);   // 0x001640EC
    void push_back(const sgMeshEdge& value);                                // 0x001641A2
    void _Tidy();                                                           // 0x0011608C (folded)
};
PON_SIZE(sgMeshEdgeVector, 0x10);

struct sgMeshFaceVector {
    DkAllocator m_alval;
    sgMeshFace* m_first;           // 0x04
    sgMeshFace* m_last;            // 0x08
    sgMeshFace* m_end;             // 0x0C
    sgMeshFaceVector() : m_first(0), m_last(0), m_end(0) {}
    ~sgMeshFaceVector() { _Tidy(); }
    static u32 max_size() { return 0x0CCCCCCC; }
    u32 size() const;                                                       // 0x001639B0
    u32 capacity() const;                                                   // 0x001639E2
    sgMeshFace* _Ufill(sgMeshFace* ptr, u32 count, const sgMeshFace& value);   // 0x00163CC5
    void _Xlen() const;                                                     // 0x00163CE9 (the edge vector's)
    void _Insert_n(sgMeshFace* where, u32 count, const sgMeshFace& value);  // 0x00163F01
    sgMeshFace** insert(sgMeshFace** ret, sgMeshFace* where, const sgMeshFace& value);   // 0x00164129
    void push_back(const sgMeshFace& value);                                // 0x001641E2
    void _Tidy();                                                           // 0x0011608C (folded)
};
PON_SIZE(sgMeshFaceVector, 0x10);

// The edge and face algorithms (cdecl templates).
void sgMeshEdge_fill(sgMeshEdge* first, sgMeshEdge* last, const sgMeshEdge& value);          // 0x001639F8
void sgMeshFace_fill(sgMeshFace* first, sgMeshFace* last, const sgMeshFace& value);          // 0x00163A1A
sgMeshEdge* sgMeshEdge_Copy_backward_opt(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest,
                                         DkNonscalarPtrTag);                                  // 0x00163A3D
sgMeshFace* sgMeshFace_Copy_backward_opt(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest,
                                         DkNonscalarPtrTag);                                  // 0x00163A66
void sgMeshEdge_Construct(sgMeshEdge* ptr, const sgMeshEdge& value);                          // 0x00163A90
void sgMeshFace_Construct(sgMeshFace* ptr, const sgMeshFace& value);                          // 0x00163AA5
sgMeshEdge* sgMeshEdge_copy_backward(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest);  // 0x00163ACB
sgMeshFace* sgMeshFace_copy_backward(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest);  // 0x00163AE5
sgMeshEdge* sgMeshEdge_Uninit_copy(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest, DkAllocator& al,
                                   DkNonscalarPtrTag);                                        // 0x00163AFF
sgMeshFace* sgMeshFace_Uninit_copy(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest, DkAllocator& al,
                                   DkNonscalarPtrTag);                                        // 0x00163B25
void sgMeshEdge_Uninit_fill_n(sgMeshEdge* first, u32 count, const sgMeshEdge& value, DkAllocator& al,
                              DkNonscalarPtrTag);                                             // 0x00163B4B
void sgMeshFace_Uninit_fill_n(sgMeshFace* first, u32 count, const sgMeshFace& value, DkAllocator& al,
                              DkNonscalarPtrTag);                                             // 0x00163B6D
sgMeshEdge* sgMeshEdge_Uninitialized_copy(sgMeshEdge* first, sgMeshEdge* last, sgMeshEdge* dest,
                                          DkAllocator& al);                                   // 0x00163B8F
sgMeshFace* sgMeshFace_Uninitialized_copy(sgMeshFace* first, sgMeshFace* last, sgMeshFace* dest,
                                          DkAllocator& al);                                   // 0x00163BAC
void sgMeshEdge_Uninitialized_fill_n(sgMeshEdge* first, u32 count, const sgMeshEdge& value,
                                     DkAllocator& al);                                        // 0x00163BC9
void sgMeshFace_Uninitialized_fill_n(sgMeshFace* first, u32 count, const sgMeshFace& value,
                                     DkAllocator& al);                                        // 0x00163BE6

class sgMeshDatabase {
public:
    sgMeshDatabase();                                          // 0x0016416E
    virtual ~sgMeshDatabase();                                 // 0: 0x00163D29 (deleting 0x001640D0)
    virtual void AddMesh(sgMesh* mesh);                        // 1: 0x0016384F
    virtual void AddTriangleFan(const u16* indices, s32 count, s32 vertexCount);     // 2: 0x0016390B
    virtual void AddTriangleStrip(const u16* indices, s32 count, s32 vertexCount);   // 3: 0x0016394E
    virtual void AddTriangleList(const u16* indices, s32 count, s32 vertexCount);    // 4: 0x001638C5
    virtual u8 AddTriangle(u16 a, u16 b, u16 c);               // 5: 0x00164280 (false when degenerate)
    virtual s32 GetFaceCount();                                // 6: 0x00163AC3
    virtual sgMeshFace* GetFace(s32 index);                    // 7: 0x00163C4A
    virtual s32 FindOrAddEdge(u16 a, u16 b);                   // 8: 0x00164222
    virtual s32 GetEdgeCount();                                // 9: 0x00163ABB
    virtual sgMeshEdge* GetEdge(s32 index);                    // 10: 0x00163C03

    s32 AddEdgeFace(u16 a, u16 b, s32 face);                   // 0x00163C10
    s32 FindEdge(u16 a, u16 b);                                // 0x00163C5A: -1 when absent
    void GetIndices(sgU16Vector* out);                         // 0x00164354: three per face

    sgMeshEdgeVector m_edges;      // 0x04
    sgMeshFaceVector m_faces;      // 0x14
};
PON_SIZE(sgMeshDatabase, 0x24);
PON_OFFSET(sgMeshDatabase, m_edges, 0x04);
PON_OFFSET(sgMeshDatabase, m_faces, 0x14);

// Rebuilds the mesh's triangles as one strip (the Stripper library); returns the mesh.
sgMesh* sgStripifyMesh(sgMesh* mesh);                          // 0x001643AC
// Builds a new mesh with tangent frames (MeshMender) from `mesh`, which is deleted.
sgMesh* sgMesh_BuildTangentFrames(sgMesh* mesh, u8 stripify, u8 packed);   // 0x001645D1
