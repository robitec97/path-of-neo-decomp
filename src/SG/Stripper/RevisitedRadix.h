// RevisitedRadix.h - a radix sorter over 32-bit keys (Z:\M3\Code\SG\Stripper\RevisitedRadix.cpp).
//
// observed: the file name comes from the __FILE__ strings of its allocations;
// the sorter returns an index list (keys are not moved), sorts four 8-bit
// passes (least significant byte first), skips a pass when one byte value
// holds every key, stops early when the input is already in order, and in
// signed mode places keys with the top bit set first.
// hypothesis: the four Stripper file names (Adjacency, CustomArray,
// RevisitedRadix, Striper) are those of Pierre Terdiman's public triangle
// stripper; the class name RadixSorter follows it. Member names are descriptive.
#pragma once
#include <pon/pon.h>

class RadixSorter {
public:
    RadixSorter();                                                   // 0x0017AFE2
    ~RadixSorter();                                                  // 0x0017AF81

    // Sorts `nb` keys; the result is a permutation (GetIndices()). Successive
    // calls refine the previous order (stable passes), so the last call gives
    // the primary key.
    RadixSorter& Sort(const u32* input, u32 nb, bool signedValues = true);  // 0x0017B024
    u32* GetIndices() const { return mIndices; }                     // inline in every caller
    void ResetIndices();                                             // 0x0017AFCC

    u32* mHistogram;     // 0x00: 4 x 256 counters, one histogram per key byte
    u32* mOffset;        // 0x04: 256 output offsets of the current pass
    u32 mCurrentSize;    // 0x08: capacity of the two index buffers
    u32* mIndices;       // 0x0C: sorted order
    u32* mIndices2;      // 0x10: scratch order of the current pass
};
PON_SIZE(RadixSorter, 0x14);
PON_OFFSET(RadixSorter, mCurrentSize, 0x08);
PON_OFFSET(RadixSorter, mIndices2, 0x10);
