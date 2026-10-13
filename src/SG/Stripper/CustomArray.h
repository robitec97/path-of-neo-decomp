// CustomArray.h - a growable byte stream made of linked blocks
// (Z:\M3\Code\SG\Stripper\CustomArray.cpp).
//
// observed: the class name is the file name (__FILE__ strings of its
// allocations). Values (bytes, 16-bit, 32-bit words and single bits) are
// appended to the current block; a full block gets a successor twice its size;
// Collapse() copies every block into one buffer.
// hypothesis: the library is Pierre Terdiman's public triangle stripper (same
// four file names); the block/cell structure names follow it. Member names are
// descriptive.
#pragma once
#include <pon/pon.h>

// One block of storage.
struct CustomBlock {
    u8* Addy;    // 0x00: the bytes
    u32 Size;    // 0x04: bytes used
    u32 Max;     // 0x08: bytes allocated

    CustomBlock() : Addy(NULL) {}
    ~CustomBlock();                      // 0x0017ACB6 (frees Addy)
};
PON_SIZE(CustomBlock, 0x0C);

// A block in the singly linked list of an array.
struct CustomCell {
    CustomCell* NextCustomCell;   // 0x00
    CustomBlock Item;             // 0x04

    CustomCell() { NextCustomCell = NULL; }
    ~CustomCell();                       // 0x0017ACCB (destroys Item)
};
PON_SIZE(CustomCell, 0x10);

class CustomArray {
public:
    CustomArray(u32 startSize, void* inputBuffer);         // 0x0017ADFA
    ~CustomArray();                                         // 0x0017AF39

    CustomArray& NewBlock(CustomCell* previousCell, u32 size = 0);   // 0x0017ACD3
    CustomArray& CheckArray(u32 bytesNeeded);               // 0x0017AD39
    u32 GetOffset();                                        // 0x0017AD5A: bytes stored in all blocks
    CustomArray& Store(u8 b);                               // 0x0017AD72
    CustomArray& Store(u16 w);                              // 0x0017AEDB
    CustomArray& Store(u32 d);                              // 0x0017AF0B
    CustomArray& StoreBit(bool bit);                        // 0x0017ADA9
    CustomArray& EndBits();                                 // 0x0017ADE2
    void* Collapse(void* userBuffer);                       // 0x0017AE4B

    CustomCell* mCurrentCell;   // 0x00: block being filled
    CustomCell* mInitCell;      // 0x04: first block
    u8* mCollapsed;             // 0x08: buffer allocated by Collapse(NULL)
    void** mAddresses;          // 0x0C: freed by the destructor; no linked function fills it
                                //       (hypothesis: a stack of pushed addresses, counts below)
    void* mLastAddress;         // 0x10: where the last value was stored
    u16 mNbPushedAddresses;     // 0x14: cleared by the constructor and by Collapse()
    u16 mNbAllocatedAddresses;  // 0x16: cleared by the constructor
    u8 mBitCount;               // 0x18: bits pending in mBitMask
    u8 mBitMask;                // 0x19: pending bits, first bit highest
};
PON_SIZE(CustomArray, 0x1C);
PON_OFFSET(CustomArray, mLastAddress, 0x10);
PON_OFFSET(CustomArray, mNbPushedAddresses, 0x14);
PON_OFFSET(CustomArray, mBitCount, 0x18);
PON_OFFSET(CustomArray, mBitMask, 0x19);
