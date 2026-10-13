// RevisitedRadix.cpp - radix sorter over 32-bit keys (0x0017AF81-0x0017B2AA).
// See RevisitedRadix.h for what is known and what is hypothesis.
#include "RevisitedRadix.h"

#include <pon/crt.h>

#include "StripperAlloc.h"

static const char kFile[] = "Z:\\M3\\Code\\SG\\Stripper\\RevisitedRadix.cpp";

// ---- test fixtures ---------------------------------------------------------------
// `this` is 0x4F000100: histogram 0x4E000000 (0x1000 bytes), offsets 0x4E001000,
// index buffers 0x4E002000 / 0x4E003000 holding the permutation 5 2 7 0 3 6 1 4
// (valid for 8 keys; Sort() replaces the buffers by identity ones when it needs
// more room). Allocations return fresh, distinct buffers.
// PON_FIXTURE sorter: poke=0x4F000100:0x4E000000 poke=0x4F000104:0x4E001000 poke=0x4F000108:{0|2|8|8}
// PON_FIXTURE sorter: poke=0x4F00010C:0x4E002000 poke=0x4F000110:0x4E003000
// PON_FIXTURE sorter: poke=0x4E002000:5 poke=0x4E002004:2 poke=0x4E002008:7 poke=0x4E00200C:0
// PON_FIXTURE sorter: poke=0x4E002010:3 poke=0x4E002014:6 poke=0x4E002018:1 poke=0x4E00201C:4
// Keys (first pointer argument): small, equal, high-byte and negative values.
// PON_FIXTURE keys: poke=0x40000100:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x40000104:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x40000108:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x4000010C:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x40000110:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x40000114:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x40000118:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}
// PON_FIXTURE keys: poke=0x4000011C:{0|1|2|0x100|0x7F000000|0x80000000|0xFFFFFFFF}

// PON_TEST: conv=thiscall ret=void
// PON_TEST: poke=0x4F000100:{0|0x4E000000} poke=0x4F000104:{0|0x4E001000}
// PON_TEST: poke=0x4F00010C:{0|0x4E002000} poke=0x4F000110:{0|0x4E003000}
PON_FUNC(0x0017AF81) RadixSorter::~RadixSorter() {
    StripperDelete(mOffset);
    StripperDelete(mHistogram);
    StripperDelete(mIndices2);
    StripperDelete(mIndices);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|1|5|8} poke=0x4F00010C:0x4E002000
PON_FUNC(0x0017AFCC) void RadixSorter::ResetIndices() {
    for (u32 i = 0; i < mCurrentSize; i++)
        mIndices[i] = i;
}

// PON_TEST: conv=thiscall ret=ptr stub=0x00046D5B:ptr
PON_FUNC(0x0017AFE2) RadixSorter::RadixSorter() {
    mIndices = NULL;
    mIndices2 = NULL;
    mCurrentSize = 0;
    mHistogram = StripperNewArray<u32>(256 * 4, kFile, 48);
    mOffset = StripperNewArray<u32>(256, kFile, 49);
    ResetIndices();
}

// Four stable counting passes, least significant byte first, over the current
// order. A pass is skipped when one byte value holds every key; nothing is
// done when the keys are already in order. In signed mode the last pass puts
// the keys with the top bit set (negative) first.
// PON_TEST: conv=thiscall args=ptr,{0|1|2|3|8|8|8},bool ret=ptr seeds=256 use=sorter use=keys
// PON_TEST: stub=0x00046D5B:ptr execute=0x0017AFCC
PON_FUNC(0x0017B024) RadixSorter& RadixSorter::Sort(const u32* input, u32 nb, bool signedValues) {
    if (nb > mCurrentSize) {
        StripperDelete(mIndices2);
        StripperDelete(mIndices);
        mIndices = StripperNewArray<u32>(nb, kFile, 87);
        mIndices2 = StripperNewArray<u32>(nb, kFile, 88);
        mCurrentSize = nb;
        ResetIndices();
    }

    // Histograms of the four key bytes; at the same time check whether the
    // current order already sorts the keys.
    memset(mHistogram, 0, 256 * 4 * sizeof(u32));
    bool alreadySorted = true;
    const u32* indices = mIndices;
    const u8* p = (const u8*)input;
    const u8* pe = (const u8*)&input[nb];
    u32* h0 = &mHistogram[0];
    u32* h1 = &mHistogram[256];
    u32* h2 = &mHistogram[512];
    u32* h3 = &mHistogram[768];
    if (!signedValues) {
        u32 prevVal = input[indices[0]];
        while (p != pe) {
            u32 val = input[*indices++];
            if (val < prevVal)
                alreadySorted = false;
            prevVal = val;
            h0[*p++]++;
            h1[*p++]++;
            h2[*p++]++;
            h3[*p++]++;
        }
    } else {
        s32 prevVal = (s32)input[indices[0]];
        while (p != pe) {
            s32 val = (s32)input[*indices++];
            if (val < prevVal)
                alreadySorted = false;
            prevVal = val;
            h0[*p++]++;
            h1[*p++]++;
            h2[*p++]++;
            h3[*p++]++;
        }
    }
    if (alreadySorted)
        return *this;

    u32 nbNegativeValues = 0;
    if (signedValues) {
        u32* h = &mHistogram[768];
        for (u32 i = 128; i < 256; i++)
            nbNegativeValues += h[i];
    }

    for (u32 j = 0; j < 4; j++) {
        u32* curCount = &mHistogram[j << 8];
        bool performPass = true;
        for (u32 i = 0; i < 256; i++) {
            if (curCount[i] == nb) {
                performPass = false;
                break;
            }
            if (curCount[i])
                break;
        }
        if (!performPass)
            continue;

        if (j == 3 && signedValues) {
            mOffset[0] = nbNegativeValues;
            for (u32 i = 1; i < 128; i++)
                mOffset[i] = mOffset[i - 1] + curCount[i - 1];
            mOffset[128] = 0;
            for (u32 i = 129; i < 256; i++)
                mOffset[i] = mOffset[i - 1] + curCount[i - 1];
        } else {
            mOffset[0] = 0;
            for (u32 i = 1; i < 256; i++)
                mOffset[i] = mOffset[i - 1] + curCount[i - 1];
        }

        const u8* inputBytes = (const u8*)input + j;
        u32* order = mIndices;
        u32* orderEnd = &mIndices[nb];
        while (order != orderEnd) {
            u32 id = *order++;
            mIndices2[mOffset[inputBytes[id << 2]]++] = id;
        }
        u32* tmp = mIndices;
        mIndices = mIndices2;
        mIndices2 = tmp;
    }
    return *this;
}
