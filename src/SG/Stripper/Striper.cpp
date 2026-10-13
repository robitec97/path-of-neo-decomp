// Striper.cpp - triangle strip generator (0x0017B2AB-0x0017BBAC).
// See Striper.h for what is known and what is hypothesis.
// The two functions after it (0x0017BBAD, 0x0017BBF6) query kernel
// non-volatile settings (video flags, AV region): XAPI library code, not part
// of this file.
#include "Striper.h"

#include <pon/crt.h>

#include "Adjacency.h"
#include "CustomArray.h"
#include "RevisitedRadix.h"
#include "StripperAlloc.h"

static const char kFile[] = "Z:\\M3\\Code\\SG\\Stripper\\Striper.cpp";

// The original swaps strip entries with three xors through memory.
static inline void XorSwap(u32& a, u32& b) {
    a ^= b;
    b ^= a;
    a ^= b;
}

// ---- test fixtures ---------------------------------------------------------------
// "mesh": `this` (0x4F000100) owns adjacency 0x4E200000 with four triangles,
// either at 0x4E100000 forming one strip: T0 (0,1,2) - T1 (2,1,3) - T2 (2,3,4) -
// T3 (4,3,5) (the T2-T3 link may be cut), or at 0x4E110000: (3,4,2) (1,2,3)
// (2,0,1) (4,0,3), where the third start edge can win and a one-sided strip
// needs the shift. Links: neighbour | edge-in-neighbour << 30, -1 = border.
// PON_FIXTURE mesh: poke=0x4F000100:0x4E200000 poke=0x4E20000C:4 poke=0x4E200010:{0x4E100000|0x4E110000}
// PON_FIXTURE mesh: poke=0x4E100000:0 poke=0x4E100004:1 poke=0x4E100008:2
// PON_FIXTURE mesh: poke=0x4E10000C:-1 poke=0x4E100010:-1 poke=0x4E100014:1
// PON_FIXTURE mesh: poke=0x4E100018:2 poke=0x4E10001C:1 poke=0x4E100020:3
// PON_FIXTURE mesh: poke=0x4E100024:0x80000000 poke=0x4E100028:2 poke=0x4E10002C:-1
// PON_FIXTURE mesh: poke=0x4E100030:2 poke=0x4E100034:3 poke=0x4E100038:4
// PON_FIXTURE mesh: poke=0x4E10003C:0x40000001 poke=0x4E100040:-1 poke=0x4E100044:{3|3|-1}
// PON_FIXTURE mesh: poke=0x4E100048:4 poke=0x4E10004C:3 poke=0x4E100050:5
// PON_FIXTURE mesh: poke=0x4E100054:0x80000002 poke=0x4E100058:-1 poke=0x4E10005C:-1
// PON_FIXTURE mesh: poke=0x4E110000:3 poke=0x4E110004:4 poke=0x4E110008:2
// PON_FIXTURE mesh: poke=0x4E11000C:0x40000003 poke=0x4E110010:0x80000001 poke=0x4E110014:-1
// PON_FIXTURE mesh: poke=0x4E110018:1 poke=0x4E11001C:2 poke=0x4E110020:3
// PON_FIXTURE mesh: poke=0x4E110024:0x40000002 poke=0x4E110028:-1 poke=0x4E11002C:0x40000000
// PON_FIXTURE mesh: poke=0x4E110030:2 poke=0x4E110034:0 poke=0x4E110038:1
// PON_FIXTURE mesh: poke=0x4E11003C:-1 poke=0x4E110040:1 poke=0x4E110044:-1
// PON_FIXTURE mesh: poke=0x4E110048:4 poke=0x4E11004C:0 poke=0x4E110050:3
// PON_FIXTURE mesh: poke=0x4E110054:-1 poke=0x4E110058:0 poke=0x4E11005C:-1
// "striper": the mesh, used-triangle tags (one byte per triangle) at 0x4E300000,
// output CustomArrays 0x4E400000 / 0x4E500000 / 0x4E600000 (only passed to stubs), options
// (byte 0x1C 16-bit output, 0x1D one-sided, 0x1E least connected first, 0x1F join).
// PON_FIXTURE striper: use=mesh poke=0x4F000104:0x4E300000 poke=0x4F00010C:0x4E400000
// PON_FIXTURE striper: poke=0x4F000110:0x4E500000 poke=0x4F000118:0x4E600000
// PON_FIXTURE striper: poke=0x4E300000:{0|0|0x00000100|0x01000000|0x00010000|0x00000001}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0017B2AB) Striper::Striper()
    : mAdj(NULL), mTags(NULL), mStripLengths(NULL), mStripRuns(NULL), mSingleStrip(NULL) {
}

// Walks from `face` across the edge middle-newest of each triangle while the
// neighbour exists and is not tagged. Writes the vertices to strip[] (the two
// given first), the triangles to faces[], tags them, returns the vertex count.
// PON_TEST: conv=thiscall args={0|1|2|3},{1|2|3|4},{1|2|3|4},ptr,ptr,ptr ret=int seeds=128 use=mesh
// PON_TEST: execute=0x0017A84E,0x0017A7F8 poke=0x40500100:{0|0|0x00000100|0x01000000|0x00010000}
PON_FUNC(0x0017B2BE) u32 Striper::TrackStrip(u32 face, u32 oldest, u32 middle, u32* strip, u32* faces,
                                             u8* tags) {
    u32 length = 2;
    strip[0] = oldest;
    strip[1] = middle;
    bool doTheStrip = true;
    while (doTheStrip) {
        u32 newest = mAdj->mFaces[face].OppositeVertex(oldest, middle);
        strip[length++] = newest;
        *faces++ = face;
        tags[face] = 1;
        u8 curEdge = mAdj->mFaces[face].FindEdge(middle, newest);
        u32 link = mAdj->mFaces[face].ATri[curEdge];
        if (link == 0xFFFFFFFF) {
            doTheStrip = false;
        } else {
            face = link & 0x3FFFFFFF;
            if (tags[face])
                doTheStrip = false;
        }
        oldest = middle;
        middle = newest;
    }
    return length;
}

// Joins all strips into one: between two strips the last vertex of the first
// and the first vertex of the next are repeated (degenerate triangles); a
// one-sided strip that would start on an odd position repeats its first vertex
// once more, or drops it when its second vertex is the same.
// Test note: `new` and the CustomArray constructor stubs return the same
// value; MSVC keeps the constructor's return value (`this`), clang the result
// of operator new, which are equal except in a stub.
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=256 use=striper
// PON_TEST: poke=0x4F00011C:{0|1|0x0100|0x0101} stub=0x00046D5B:{0|0x4C000000|0x4C000000|0x4C000000}
// PON_TEST: stub=0x0017ADFA:0x4C000000 poke=0x40000100:{0|1|2|3|3} poke=0x40000104:0x4B000000
// PON_TEST: poke=0x40000108:0x4B100000 poke=0x4B000000:{1|2|3|4} poke=0x4B000004:{1|2|3|4}
// PON_TEST: poke=0x4B000008:{1|2|3|4} poke=0x4B100000:{0|1|0x00010001|0x00020000} poke=0x4B100004:{0|1|0x00010001|0x00020000}
// PON_TEST: poke=0x4B100008:{0|1|0x00010001|0x00020000} poke=0x4B10000C:{0|1|0x00010001|0x00020000}
// PON_TEST: poke=0x4B100010:{0|1|0x00010001|0x00020000} poke=0x4B100014:{0|1|0x00010001|0x00020000}
// PON_TEST: poke=0x4B100018:{0|1|0x00010001|0x00020000} poke=0x4B10001C:{0|1|0x00010001|0x00020000}
// PON_TEST: poke=0x4B100020:{0|1|0x00010001|0x00020000} poke=0x4B100024:{0|1|0x00010001|0x00020000}
// PON_TEST: poke=0x4B100028:{0|1|0x00010001|0x00020000} poke=0x4B10002C:{0|1|0x00010001|0x00020000}
PON_FUNC(0x0017B36C) bool Striper::ConnectAllStrips(StriperResult& result) {
    mSingleStrip = new (kFile, 359) CustomArray(0x1000, NULL);
    if (!mSingleStrip)
        return false;
    mTotalLength = 0;
    u16* wrefs = mWordRefs ? (u16*)result.StripRuns : NULL;
    u32* drefs = mWordRefs ? NULL : (u32*)result.StripRuns;
    for (u32 k = 0; k < result.NbStrips; k++) {
        if (k) {
            u32 lastRef = drefs ? drefs[-1] : (u32)wrefs[-1];
            u32 firstRef = drefs ? drefs[0] : (u32)wrefs[0];
            if (mWordRefs)
                mSingleStrip->Store((u16)lastRef).Store((u16)firstRef);
            else
                mSingleStrip->Store(lastRef).Store(firstRef);
            mTotalLength += 2;
            if (mOneSided && (mTotalLength & 1)) {
                u32 secondRef = drefs ? drefs[1] : (u32)wrefs[1];
                if (firstRef != secondRef) {
                    if (mWordRefs)
                        mSingleStrip->Store((u16)firstRef);
                    else
                        mSingleStrip->Store(firstRef);
                    mTotalLength++;
                } else {
                    result.StripLengths[k]--;
                    if (wrefs)
                        wrefs++;
                    if (drefs)
                        drefs++;
                }
            }
        }
        for (u32 j = 0; j < result.StripLengths[k]; j++) {
            u32 ref = drefs ? drefs[j] : (u32)wrefs[j];
            if (mWordRefs)
                mSingleStrip->Store((u16)ref);
            else
                mSingleStrip->Store(ref);
        }
        if (wrefs)
            wrefs += result.StripLengths[k];
        if (drefs)
            drefs += result.StripLengths[k];
        mTotalLength += result.StripLengths[k];
    }
    result.NbStrips = 1;
    result.StripRuns = mSingleStrip->Collapse(NULL);
    result.StripLengths = &mTotalLength;
    return true;
}

// PON_TEST: conv=thiscall ret=ptr
// PON_TEST: poke=0x4F000100:{0|0x4E200000} poke=0x4F000104:{0|0x4E300000} poke=0x4F00010C:{0|0x4E400000}
// PON_TEST: poke=0x4F000110:{0|0x4E500000} poke=0x4F000118:{0|0x4E600000}
PON_FUNC(0x0017B56B) Striper& Striper::FreeUsedRam() {
    StripperDelete(mSingleStrip);
    StripperDelete(mStripRuns);
    StripperDelete(mStripLengths);
    StripperDelete(mTags);
    StripperDelete(mAdj);
    return *this;
}

// Builds the adjacency of the triangles and keeps the options.
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128 use=striper execute=0x0017A784
// PON_TEST: stub=0x00046D5B:{0|0x4C000000|0x4C000000} stub=0x0017A9B8:{0|1|0x100|1} stub=0x0017AA9C:{0|1|0x100|1}
// PON_TEST: poke=0x40000100:{0|3} poke=0x40000104:{0|0x4B000000} poke=0x40000108:{0|0x4B100000}
// PON_TEST: poke=0x4000010C:{0|0x01010101|0x00010001|0x01000100}
PON_FUNC(0x0017B5E7) bool Striper::Init(StriperCreate& create) {
    FreeUsedRam();
    mAdj = new (kFile, 71) Adjacencies;
    if (!mAdj)
        return false;
    AdjacenciesCreate ac;
    ac.NbFaces = create.NbFaces;
    ac.DFaces = create.DFaces;
    ac.WFaces = create.WFaces;
    if (!mAdj->Init(ac) || !mAdj->CreateDatabase()) {
        StripperDelete(mAdj);
        return false;
    }
    mWordRefs = create.WordRefs;
    mOneSided = create.OneSided;
    mLeastConnectedFirst = create.LeastConnectedFirst;
    mConnectAllStrips = create.ConnectAllStrips;
    return true;
}

// Tracks a strip from `face` for each of its three edges (forwards, then
// backwards from the start), keeps the longest, tags its triangles and appends
// it to the output. A one-sided strip whose first triangle would be wound the
// wrong way is reversed (and shifted by one vertex when still wrong). Returns
// the number of triangles used.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=int seeds=256 use=striper
// PON_TEST: poke=0x4F00011C:{0|1|0x0100|0x0101|0x0100} stub=0x00046D5B:ptr execute=0x0017B2BE
PON_FUNC(0x0017B6A5) u32 Striper::ComputeBestStrip(u32 face) {
    u32* strip[3];
    u32* faces[3];
    u32 length[3];
    u32 firstLength[3];
    u32 refs0[3];
    u32 refs1[3];
    AdjTriangle* tri = &mAdj->mFaces[face];
    refs0[0] = tri->VRef[0];
    refs1[0] = tri->VRef[1];
    refs0[1] = tri->VRef[2];
    refs1[1] = tri->VRef[0];
    refs0[2] = tri->VRef[1];
    refs1[2] = tri->VRef[2];

    for (u32 j = 0; j < 3; j++) {
        strip[j] = StripperNewArray<u32>(mAdj->mNbFaces + 2 + 1 + 2, kFile, 206);
        faces[j] = StripperNewArray<u32>(mAdj->mNbFaces + 2, kFile, 207);
        memset(strip[j], 0xFF, (mAdj->mNbFaces + 2 + 1 + 2) * sizeof(u32));
        memset(faces[j], 0xFF, (mAdj->mNbFaces + 2) * sizeof(u32));
        u8* tags = StripperNewArray<u8>(mAdj->mNbFaces, kFile, 212);
        memcpy(tags, mTags, mAdj->mNbFaces);

        // Forwards, then reverse and continue from the other end.
        length[j] = TrackStrip(face, refs0[j], refs1[j], &strip[j][0], &faces[j][0], tags);
        firstLength[j] = length[j];
        for (u32 i = 0; i < length[j] / 2; i++)
            XorSwap(strip[j][i], strip[j][length[j] - i - 1]);
        for (u32 i = 0; i < (length[j] - 2) / 2; i++)
            XorSwap(faces[j][i], faces[j][length[j] - i - 3]);
        u32 newRef0 = strip[j][length[j] - 3];
        u32 newRef1 = strip[j][length[j] - 2];
        u32 extraLength =
            TrackStrip(face, newRef0, newRef1, &strip[j][length[j] - 3], &faces[j][length[j] - 3], tags);
        length[j] += extraLength - 3;
        StripperDelete(tags);
    }

    u32 longest = length[0];
    u32 best = 0;
    if (length[1] > longest) {
        longest = length[1];
        best = 1;
    }
    if (length[2] > longest) {
        longest = length[2];
        best = 2;
    }
    u32 nbFaces = longest - 2;
    for (u32 j = 0; j < nbFaces; j++)
        mTags[faces[best][j]] = 1;

    if (mOneSided && (firstLength[best] & 1)) {
        if (longest == 3 || longest == 4) {
            XorSwap(strip[best][1], strip[best][2]);
        } else {
            for (u32 j = 0; j < longest / 2; j++)
                XorSwap(strip[best][j], strip[best][longest - j - 1]);
            if ((longest - firstLength[best]) & 1) {
                for (u32 j = longest; j > 0; j--)
                    strip[best][j] = strip[best][j - 1];
                longest++;
            }
        }
    }

    for (u32 j = 0; j < longest; j++) {
        u32 ref = strip[best][j];
        if (mWordRefs)
            mStripRuns->Store((u16)ref);
        else
            mStripRuns->Store(ref);
    }
    mStripLengths->Store(longest);

    for (u32 j = 0; j < 3; j++) {
        StripperDelete(faces[j]);
        StripperDelete(strip[j]);
    }
    return nbFaces;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0017B981) Striper::~Striper() {
    FreeUsedRam();
}

// Strips the whole mesh. With "least connected first" the triangles are
// visited by number of neighbours (radix sort), else in order.
// Test note: every allocation returns the same buffer, because the CustomArray
// constructor stub must return what `new` returned (see ConnectAllStrips), so
// the tags and the visiting order share their memory here. The fake sorter's
// order is a fixed list or the neighbour counts themselves (so they are seen).
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=256 use=mesh poke=0x4E20000C:{0|4|6|6}
// PON_TEST: poke=0x4F000100:{0|0x4E200000|0x4E200000|0x4E200000}
// PON_TEST: poke=0x4F00011C:{0|0x00010000|0x01000000|0x01010000|0x01010101}
// PON_TEST: stub=0x00046D5B:{0|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000} stub=0x0017ADFA:0x4C000000
// PON_TEST: stub=0x0017B024:0x4D000000 poke=0x4D00000C:{0x4D000100|0x4C000000} poke=0x4D000100:{4|0|3}
// PON_TEST: poke=0x4D000104:{1|4} poke=0x4D000108:0 poke=0x4D00010C:2 poke=0x4D000110:3 poke=0x4D000114:5
// PON_TEST: stub=0x0017B6A5:1
PON_FUNC(0x0017B986) bool Striper::Compute(StriperResult& result) {
    if (!mAdj)
        return false;
    mStripLengths = new (kFile, 107) CustomArray(0x1000, NULL);
    if (!mStripLengths)
        return false;
    mStripRuns = new (kFile, 108) CustomArray(0x1000, NULL);
    if (!mStripRuns)
        return false;
    mTags = StripperNewArray<u8>(mAdj->mNbFaces, kFile, 109);
    if (!mTags)
        return false;
    u32* connectivity = StripperNewArray<u32>(mAdj->mNbFaces, kFile, 110);
    if (!connectivity)
        return false;
    memset(mTags, 0, mAdj->mNbFaces);
    memset(connectivity, 0, mAdj->mNbFaces * sizeof(u32));

    if (mLeastConnectedFirst) {
        for (u32 i = 0; i < mAdj->mNbFaces; i++) {
            AdjTriangle* tri = &mAdj->mFaces[i];
            if (tri->ATri[0] != 0xFFFFFFFF)
                connectivity[i]++;
            if (tri->ATri[1] != 0xFFFFFFFF)
                connectivity[i]++;
            if (tri->ATri[2] != 0xFFFFFFFF)
                connectivity[i]++;
        }
        RadixSorter rs;
        u32* sorted = rs.Sort(connectivity, mAdj->mNbFaces).GetIndices();
        memcpy(connectivity, sorted, mAdj->mNbFaces * sizeof(u32));
    } else {
        for (u32 i = 0; i < mAdj->mNbFaces; i++)
            connectivity[i] = i;
    }

    mNbStrips = 0;
    u32 totalNbFaces = 0;
    u32 index = 0;
    while (totalNbFaces != mAdj->mNbFaces) {
        while (mTags[connectivity[index]])
            index++;
        u32 firstFace = connectivity[index];
        totalNbFaces += ComputeBestStrip(firstFace);
        mNbStrips++;
    }

    StripperDelete(connectivity);
    StripperDelete(mTags);

    result.NbStrips = mNbStrips;
    result.StripLengths = (u32*)mStripLengths->Collapse(NULL);
    result.StripRuns = mStripRuns->Collapse(NULL);
    if (mConnectAllStrips)
        ConnectAllStrips(result);
    return true;
}
