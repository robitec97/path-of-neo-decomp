// Adjacency.cpp - triangle adjacency for the stripper (0x0017A784-0x0017ACB5).
// See Adjacency.h for what is known and what is hypothesis.
#include "Adjacency.h"

#include "RevisitedRadix.h"
#include "StripperAlloc.h"

static const char kFile[] = "Z:\\M3\\Code\\SG\\Stripper\\Adjacency.cpp";

// ---- test fixtures ---------------------------------------------------------------
// "faces": three triangles at 0x4E100000 (stride 0x18) sharing some edges.
// PON_FIXTURE faces: poke=0x4F000110:0x4E100000
// PON_FIXTURE faces: poke=0x4E100000:{0|1} poke=0x4E100004:{1|2} poke=0x4E100008:2
// PON_FIXTURE faces: poke=0x4E100018:{2|1} poke=0x4E10001C:{1|3} poke=0x4E100020:{3|0}
// PON_FIXTURE faces: poke=0x4E100030:0 poke=0x4E100034:{2|3} poke=0x4E100038:{3|1}
// "edges": six edges at 0x4E000000 (Ref0, Ref1, FaceNb) and a sorter (0x4D000000,
// returned by every Sort()) whose order 1 4 3 0 5 2 sorts them by (Ref1, Ref0):
// (0,1) (0,2) (1,2)x2 (1,3) (2,3). The alternatives make a pair at the start
// (e4 = 0,1), a pair at the end (e2 = 1,3) or a non-manifold triple (e5 = 1,2).
// PON_FIXTURE edges: poke=0x4F000100:{0|1|2|6|6|6|6} poke=0x4F000108:0x4E000000
// PON_FIXTURE edges: poke=0x4E000000:1 poke=0x4E000004:2 poke=0x4E000008:{1|0}
// PON_FIXTURE edges: poke=0x4E00000C:0 poke=0x4E000010:1 poke=0x4E000014:0
// PON_FIXTURE edges: poke=0x4E000018:{2|1} poke=0x4E00001C:3 poke=0x4E000020:1
// PON_FIXTURE edges: poke=0x4E000024:1 poke=0x4E000028:2 poke=0x4E00002C:0
// PON_FIXTURE edges: poke=0x4E000030:0 poke=0x4E000034:{2|1} poke=0x4E000038:0
// PON_FIXTURE edges: poke=0x4E00003C:1 poke=0x4E000040:{3|3|2} poke=0x4E000044:1
// PON_FIXTURE edges: poke=0x4D00000C:0x4D000100 poke=0x4D000100:1 poke=0x4D000104:4 poke=0x4D000108:3
// PON_FIXTURE edges: poke=0x4D00010C:0 poke=0x4D000110:5 poke=0x4D000114:2

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0017A784) Adjacencies::Adjacencies()
    : mNbEdges(0), mCurrentNbFaces(0), mEdges(NULL), mNbFaces(0), mFaces(NULL) {
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x4E000000} poke=0x4F000110:{0|0x4E100000}
PON_FUNC(0x0017A797) Adjacencies::~Adjacencies() {
    StripperDelete(mEdges);
    StripperDelete(mFaces);
}

// PON_TEST: conv=thiscall args=int,int,int ret=bool poke=0x4F000100:{0|1|5} poke=0x4F000108:0x4E000000
PON_FUNC(0x0017A7C0) bool Adjacencies::AddEdge(u32 ref0, u32 ref1, u32 face) {
    mEdges[mNbEdges].Ref0 = ref0;
    mEdges[mNbEdges].Ref1 = ref1;
    mEdges[mNbEdges].FaceNb = face;
    mNbEdges++;
    return true;
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3} ret=bool
// PON_TEST: poke=0x4F000100:{0|1|2} poke=0x4F000104:{0|1|2} poke=0x4F000108:{0|1|2}
PON_FUNC(0x0017A7F8) u8 AdjTriangle::FindEdge(u32 vref0, u32 vref1) {
    u8 edgeNb = 0xFF;
    if ((VRef[0] == vref0 && VRef[1] == vref1) || (VRef[0] == vref1 && VRef[1] == vref0))
        edgeNb = 0;
    else if ((VRef[0] == vref0 && VRef[2] == vref1) || (VRef[0] == vref1 && VRef[2] == vref0))
        edgeNb = 1;
    else if ((VRef[1] == vref0 && VRef[2] == vref1) || (VRef[1] == vref1 && VRef[2] == vref0))
        edgeNb = 2;
    return edgeNb;
}

// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2|3} ret=int
// PON_TEST: poke=0x4F000100:{0|1|2} poke=0x4F000104:{0|1|2} poke=0x4F000108:{0|1|2}
PON_FUNC(0x0017A84E) u32 AdjTriangle::OppositeVertex(u32 vref0, u32 vref1) {
    u32 ref = 0xFFFFFFFF;
    if ((VRef[0] == vref0 && VRef[1] == vref1) || (VRef[0] == vref1 && VRef[1] == vref0))
        ref = VRef[2];
    else if ((VRef[0] == vref0 && VRef[2] == vref1) || (VRef[0] == vref1 && VRef[2] == vref0))
        ref = VRef[1];
    else if ((VRef[1] == vref0 && VRef[2] == vref1) || (VRef[1] == vref1 && VRef[2] == vref0))
        ref = VRef[0];
    return ref;
}

// Stores the triangle without links and lists its edges, smaller reference first.
// PON_TEST: conv=thiscall args={0|1|2|7},{0|1|2|7},{0|1|2|7} ret=bool execute=0x0017A7C0
// PON_TEST: poke=0x4F000100:{0|3} poke=0x4F000104:{0|1|3} poke=0x4F000108:0x4E000000 poke=0x4F000110:0x4E100000
PON_FUNC(0x0017A8A9) bool Adjacencies::AddTriangle(u32 ref0, u32 ref1, u32 ref2) {
    AdjTriangle* tri = &mFaces[mCurrentNbFaces];
    tri->VRef[0] = ref0;
    tri->VRef[1] = ref1;
    tri->VRef[2] = ref2;
    tri->ATri[0] = 0xFFFFFFFF;
    tri->ATri[1] = 0xFFFFFFFF;
    tri->ATri[2] = 0xFFFFFFFF;
    if (ref0 < ref1)
        AddEdge(ref0, ref1, mCurrentNbFaces);
    else
        AddEdge(ref1, ref0, mCurrentNbFaces);
    if (ref0 < ref2)
        AddEdge(ref0, ref2, mCurrentNbFaces);
    else
        AddEdge(ref2, ref0, mCurrentNbFaces);
    if (ref1 < ref2)
        AddEdge(ref1, ref2, mCurrentNbFaces);
    else
        AddEdge(ref2, ref1, mCurrentNbFaces);
    mCurrentNbFaces++;
    return true;
}

// Links two triangles across their common edge ref0-ref1.
// PON_TEST: conv=thiscall args={0|1|2},{0|1|2},{0|1|2|3},{0|1|2|3} ret=bool seeds=128 use=faces execute=0x0017A7F8
PON_FUNC(0x0017A949) bool Adjacencies::UpdateLink(u32 firstTri, u32 secondTri, u32 ref0, u32 ref1) {
    AdjTriangle* tri0 = &mFaces[firstTri];
    AdjTriangle* tri1 = &mFaces[secondTri];
    u8 edgeNb0 = tri0->FindEdge(ref0, ref1);
    if (edgeNb0 == 0xFF)
        return false;
    u8 edgeNb1 = tri1->FindEdge(ref0, ref1);
    if (edgeNb1 == 0xFF)
        return false;
    tri0->ATri[edgeNb0] = secondTri | ((u32)edgeNb1 << 30);
    tri1->ATri[edgeNb1] = firstTri | ((u32)edgeNb0 << 30);
    return true;
}

// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128 stub=0x00046D5B:{0|0x4C000000|0x4C800000}
// PON_TEST: poke=0x40000100:{0|1|2|3} poke=0x40000104:{0|0x4B000000} poke=0x40000108:{0|0x4B100000}
PON_FUNC(0x0017A9B8) bool Adjacencies::Init(AdjacenciesCreate& create) {
    mNbFaces = create.NbFaces;
    mFaces = StripperNewArray<AdjTriangle>(mNbFaces, kFile, 55);
    if (!mFaces)
        return false;
    mEdges = StripperNewArray<AdjEdge>(mNbFaces * 3, kFile, 56);
    if (!mEdges)
        return false;
    for (u32 i = 0; i < mNbFaces; i++) {
        u32 ref0 = create.DFaces ? create.DFaces[i * 3 + 0] : create.WFaces ? create.WFaces[i * 3 + 0] : 0;
        u32 ref1 = create.DFaces ? create.DFaces[i * 3 + 1] : create.WFaces ? create.WFaces[i * 3 + 1] : 1;
        u32 ref2 = create.DFaces ? create.DFaces[i * 3 + 2] : create.WFaces ? create.WFaces[i * 3 + 2] : 2;
        AddTriangle(ref0, ref1, ref2);
    }
    return true;
}

// Sorts the edges so that equal edges are neighbours and links the two
// triangles of each shared edge. Fails on a failed allocation, a failed link
// or an edge shared by three triangles. Frees the edge list on success.
// (The failed-allocation paths leak the buffers allocated before.)
// PON_TEST: conv=thiscall ret=bool seeds=256 use=edges use=faces
// PON_TEST: stub=0x00046D5B:{0|0x4C000000|0x4C100000|0x4C200000|0x4C300000|0x4C400000|0x4C500000}
// PON_TEST: stub=0x0017B024:0x4D000000 stub=0x0017A949:{0|1|1|1}
PON_FUNC(0x0017AA9C) bool Adjacencies::CreateDatabase() {
    RadixSorter core;
    u32* faceNb = StripperNewArray<u32>(mNbEdges, kFile, 145);
    if (!faceNb)
        return false;
    u32* vRefs0 = StripperNewArray<u32>(mNbEdges, kFile, 146);
    if (!vRefs0)
        return false;
    u32* vRefs1 = StripperNewArray<u32>(mNbEdges, kFile, 147);
    if (!vRefs1)
        return false;
    for (u32 i = 0; i < mNbEdges; i++) {
        faceNb[i] = mEdges[i].FaceNb;
        vRefs0[i] = mEdges[i].Ref0;
        vRefs1[i] = mEdges[i].Ref1;
    }

    // Least significant key first: the order is by Ref1, then Ref0, then face.
    u32* sorted = core.Sort(faceNb, mNbEdges).Sort(vRefs0, mNbEdges).Sort(vRefs1, mNbEdges).GetIndices();

    u32 lastRef0 = vRefs0[sorted[0]];
    u32 lastRef1 = vRefs1[sorted[0]];
    u32 count = 0;
    u32 tmpBuffer[3];
    for (u32 i = 0; i < mNbEdges; i++) {
        u32 face = faceNb[sorted[i]];
        u32 ref0 = vRefs0[sorted[i]];
        u32 ref1 = vRefs1[sorted[i]];
        if (ref0 == lastRef0 && ref1 == lastRef1) {
            tmpBuffer[count++] = face;
            if (count == 3) {
                StripperDelete(vRefs1);
                StripperDelete(vRefs0);
                StripperDelete(faceNb);
                return false;
            }
        } else {
            if (count == 2 && !UpdateLink(tmpBuffer[0], tmpBuffer[1], lastRef0, lastRef1)) {
                StripperDelete(vRefs1);
                StripperDelete(vRefs0);
                StripperDelete(faceNb);
                return false;
            }
            count = 1;
            tmpBuffer[0] = face;
            lastRef0 = ref0;
            lastRef1 = ref1;
        }
    }
    bool status = true;
    if (count == 2)
        status = UpdateLink(tmpBuffer[0], tmpBuffer[1], lastRef0, lastRef1);

    StripperDelete(vRefs1);
    StripperDelete(vRefs0);
    StripperDelete(faceNb);
    StripperDelete(mEdges);
    return status;
}
