// Striper.h - triangle strip generator (Z:\M3\Code\SG\Stripper\Striper.cpp).
//
// observed: class and method name "Striper" / "Compute" from the caller's
// message "sgStripifyMesh() - Striper.Compute() failed" (0x001643AC, the only
// user; it builds the input from an sgMeshDatabase with all four options on).
// observed: Init() builds the triangle adjacency; Compute() grows, from each
// not yet used triangle, the longest of three strips (one per starting edge,
// tracked both ways), optionally visiting triangles with the fewest
// neighbours first, and returns the strip lengths and vertex references
// (16- or 32-bit); optionally all strips are joined into one by repeating
// vertices (degenerate triangles).
// hypothesis: the library is Pierre Terdiman's public triangle stripper (same
// four file names); option and member names are descriptive.
#pragma once
#include <pon/pon.h>

class Adjacencies;
class CustomArray;

// Input of Striper::Init() (built on the stack by 0x001643AC).
struct StriperCreate {
    u32 NbFaces;             // 0x00
    const u32* DFaces;       // 0x04: 3 vertex references per triangle, or NULL
    const u16* WFaces;       // 0x08: used when DFaces is NULL
    bool WordRefs;           // 0x0C: output 16-bit references (else 32-bit)
    bool OneSided;           // 0x0D: keep every strip's winding
    bool LeastConnectedFirst;  // 0x0E: start strips at triangles with the fewest neighbours
    bool ConnectAllStrips;   // 0x0F: join all strips into one
};
PON_SIZE(StriperCreate, 0x10);

// Output of Striper::Compute() (only these fields are written).
struct StriperResult {
    u32 NbStrips;            // 0x00
    u32* StripLengths;       // 0x04: vertices per strip
    void* StripRuns;         // 0x08: the strips' vertex references, u16 or u32 (WordRefs)
};

class Striper {
public:
    Striper();                                                   // 0x0017B2AB
    ~Striper();                                                  // 0x0017B981

    bool Init(StriperCreate& create);                            // 0x0017B5E7
    bool Compute(StriperResult& result);                         // 0x0017B986

    Striper& FreeUsedRam();                                      // 0x0017B56B
    u32 ComputeBestStrip(u32 face);                              // 0x0017B6A5
    u32 TrackStrip(u32 face, u32 oldest, u32 middle, u32* strip, u32* faces, u8* tags);  // 0x0017B2BE
    bool ConnectAllStrips(StriperResult& result);                // 0x0017B36C

    Adjacencies* mAdj;            // 0x00
    u8* mTags;                    // 0x04: triangles already in a strip (during Compute); see below
    u32 mNbStrips;                // 0x08
    CustomArray* mStripLengths;   // 0x0C
    CustomArray* mStripRuns;      // 0x10
    u32 mTotalLength;             // 0x14: length of the joined strip
    CustomArray* mSingleStrip;    // 0x18: the joined strip
    bool mWordRefs;               // 0x1C: StriperCreate options
    bool mOneSided;               // 0x1D
    bool mLeastConnectedFirst;    // 0x1E
    bool mConnectAllStrips;       // 0x1F
};
PON_SIZE(Striper, 0x20);
// The tag arrays are bool in spirit (0/1); they are bytes here because MSVC tests
// the whole byte (any nonzero byte is set) while clang assumes a bool is 0 or 1.
PON_OFFSET(Striper, mStripLengths, 0x0C);
PON_OFFSET(Striper, mSingleStrip, 0x18);
PON_OFFSET(Striper, mWordRefs, 0x1C);
