// CustomArray.cpp - growable byte stream made of linked blocks (0x0017ACB6-0x0017AF80).
// See CustomArray.h for what is known and what is hypothesis.
#include "CustomArray.h"

#include <pon/crt.h>

#include "StripperAlloc.h"

static const char kFile[] = "Z:\\M3\\Code\\SG\\Stripper\\CustomArray.cpp";

// ---- test fixtures ---------------------------------------------------------------
// "cells": three linked blocks at 0x4E000000 / 0x4E000100 / 0x4E000200 whose bytes
// are at 0x4D000000 / 0x4D100000 / 0x4D200000 (0x1000 bytes each, partly used).
// PON_FIXTURE cells: poke=0x4E000000:{0|0x4E000100|0x4E000100} poke=0x4E000004:0x4D000000
// PON_FIXTURE cells: poke=0x4E000008:{0|3|0x10} poke=0x4E00000C:0x1000
// PON_FIXTURE cells: poke=0x4E000100:{0|0x4E000200} poke=0x4E000104:0x4D100000
// PON_FIXTURE cells: poke=0x4E000108:{0|5|0x10} poke=0x4E00010C:0x1000
// PON_FIXTURE cells: poke=0x4E000200:0 poke=0x4E000204:0x4D200000 poke=0x4E000208:{0|1|0x20} poke=0x4E00020C:0x1000
// "array": `this` (0x4F000100) uses those blocks; bit state: count 0..7 in byte 0x18, mask in byte 0x19.
// PON_FIXTURE array: use=cells poke=0x4F000100:{0x4E000000|0x4E000100|0x4E000200} poke=0x4F000104:0x4E000000
// PON_FIXTURE array: poke=0x4F000108:{0|0x4D800000} poke=0x4F00010C:{0|0x4D900000} poke=0x4F000114:{0|0x00030002}
// PON_FIXTURE array: poke=0x4F000118:{0|0|1|0x5507|0xFF03|0x0100}

// ---- blocks ----------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4D000000}
PON_FUNC(0x0017ACB6) CustomBlock::~CustomBlock() {
    StripperDelete(Addy);
}

// hypothesis: declared by the library (an implicit destructor would have been
// inlined into ~CustomArray); it only destroys Item.
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4D000000}
PON_FUNC(0x0017ACCB) CustomCell::~CustomCell() {
}

// Appends a block: the first one has `size` bytes, a successor twice the
// size of its predecessor. The new block becomes the current one.
// PON_TEST: conv=thiscall args={0|0x4E000000|0x4E000100},{0|0x10|0x1000} ret=ptr use=array seeds=128
// PON_TEST: stub=0x00046D5B:{0|0x4C000000|0x4C800000|0x4C900000}
PON_FUNC(0x0017ACD3) CustomArray& CustomArray::NewBlock(CustomCell* previousCell, u32 size) {
    CustomCell* cell = new (kFile, 104) CustomCell;
    cell->Item.Max = previousCell ? previousCell->Item.Max * 2 : size;
    cell->Item.Addy = StripperNewArray<u8>(cell->Item.Max, kFile, 110);
    cell->Item.Size = 0;
    mCurrentCell = cell;
    if (previousCell)
        previousCell->NextCustomCell = cell;
    return *this;
}

// PON_TEST: conv=thiscall args={0|1|2|4|0x10} ret=ptr use=array
// PON_TEST: poke=0x4E000008:{0|0xFFE|0xFFF|0x1000} poke=0x4E000108:{0|0xFFC|0x1000} poke=0x4E000208:{0|0xFF0|0x1000}
PON_FUNC(0x0017AD39) CustomArray& CustomArray::CheckArray(u32 bytesNeeded) {
    if (mCurrentCell->Item.Size + bytesNeeded > mCurrentCell->Item.Max)
        NewBlock(mCurrentCell);
    return *this;
}

// PON_TEST: conv=thiscall ret=int use=array
PON_FUNC(0x0017AD5A) u32 CustomArray::GetOffset() {
    CustomCell* p = mInitCell;
    u32 offset = 0;
    while (p->NextCustomCell) {
        offset += p->Item.Size;
        p = p->NextCustomCell;
    }
    return offset + p->Item.Size;
}

// ---- storing -----------------------------------------------------------------------
// Pending bits are flushed first. The original has EndBits() inlined here
// (StoreBit is called directly); it calls the out-of-line EndBits() everywhere else.
// Test note: StoreBit runs for real; bit counts above 8 make it wrap to 0
// without completing a byte, because a completed byte would re-enter this
// function and the harness takes the nested pass over 0x0017AD7E for the
// return of StoreBit.
// PON_TEST: conv=thiscall args={0|0x7F|0x80|0xFF|0x1FF|0xFFFFFF00} ret=ptr use=array execute=0x0017ADA9
// PON_TEST: poke=0x4F000118:{0|0|0x0100|0x00F9|0x55FE|0x01FF}
PON_FUNC(0x0017AD72) CustomArray& CustomArray::Store(u8 b) {
    while (mBitCount)
        StoreBit(false);
    CheckArray(sizeof(u8));
    u8* current = mCurrentCell->Item.Addy + mCurrentCell->Item.Size;
    *current = b;
    mLastAddress = current;
    mCurrentCell->Item.Size += sizeof(u8);
    return *this;
}

// Bits are packed from the most significant end; each full byte is stored.
// PON_TEST: conv=thiscall args={0|1|0x100|0x101|0xFFFFFF00|0xFFFFFF01} ret=ptr use=array
// PON_TEST: poke=0x4F000118:{0|1|0x5507|0xFF07|0x8006|0x0107}
PON_FUNC(0x0017ADA9) CustomArray& CustomArray::StoreBit(bool bit) {
    mBitMask <<= 1;
    if (bit)
        mBitMask |= 1;
    mBitCount++;
    if (mBitCount == 8) {
        mBitCount = 0;
        Store(mBitMask);
        mBitMask = 0;
    }
    return *this;
}

// Pads the pending bits with zeros up to a full byte.
// PON_TEST: conv=thiscall ret=ptr use=array execute=0x0017ADA9
PON_FUNC(0x0017ADE2) CustomArray& CustomArray::EndBits() {
    while (mBitCount)
        StoreBit(false);
    return *this;
}

// ---- construction ------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0x10|0x100|0x1000},{0|0x40100100} ret=ptr use=array
PON_FUNC(0x0017ADFA) CustomArray::CustomArray(u32 startSize, void* inputBuffer) {
    mCollapsed = NULL;
    mAddresses = NULL;
    mNbPushedAddresses = 0;
    mNbAllocatedAddresses = 0;
    mBitCount = 0;
    mBitMask = 0;
    NewBlock(NULL, startSize);
    mInitCell = mCurrentCell;
    if (inputBuffer)
        memcpy(mCurrentCell->Item.Addy, inputBuffer, startSize);
    mLastAddress = mCurrentCell->Item.Addy;
}

// Copies every block, in order, into userBuffer or (NULL) into a buffer of its
// own (replacing the previous one) and returns that buffer.
// PON_TEST: conv=thiscall args={0|0|0x40000100} ret=ptr use=array seeds=128
// PON_TEST: execute=0x0017ADE2,0x0017AD5A stub=0x00046D5B:{0|0x4C000000|0x4C000000}
PON_FUNC(0x0017AE4B) void* CustomArray::Collapse(void* userBuffer) {
    EndBits();
    u8* addy = (u8*)userBuffer;
    CustomCell* p = mInitCell;
    if (!addy) {
        StripperDelete(mCollapsed);
        u32 size = GetOffset();
        mCollapsed = size ? StripperNewArray<u8>(size, kFile, 298) : NULL;
        addy = mCollapsed;
    }
    void* result = addy;
    if (addy) {
        while (p->NextCustomCell) {
            memcpy(addy, p->Item.Addy, p->Item.Size);
            addy += p->Item.Size;
            p = p->NextCustomCell;
        }
        memcpy(addy, p->Item.Addy, p->Item.Size);
        mNbPushedAddresses = 0;
    }
    return result;
}

// PON_TEST: conv=thiscall args={0|0x1234|0xFFFF|0x12345678} ret=ptr use=array
PON_FUNC(0x0017AEDB) CustomArray& CustomArray::Store(u16 w) {
    EndBits();
    CheckArray(sizeof(u16));
    u16* current = (u16*)(mCurrentCell->Item.Addy + mCurrentCell->Item.Size);
    *current = w;
    mLastAddress = current;
    mCurrentCell->Item.Size += sizeof(u16);
    return *this;
}

// PON_TEST: conv=thiscall args=int ret=ptr use=array
PON_FUNC(0x0017AF0B) CustomArray& CustomArray::Store(u32 d) {
    EndBits();
    CheckArray(sizeof(u32));
    u32* current = (u32*)(mCurrentCell->Item.Addy + mCurrentCell->Item.Size);
    *current = d;
    mLastAddress = current;
    mCurrentCell->Item.Size += sizeof(u32);
    return *this;
}

// PON_TEST: conv=thiscall ret=void use=array
PON_FUNC(0x0017AF39) CustomArray::~CustomArray() {
    StripperDelete(mCollapsed);
    StripperDelete(mAddresses);
    CustomCell* cell = mInitCell;
    while (cell) {
        CustomCell* next = cell->NextCustomCell;
        StripperDelete(cell);
        cell = next;
    }
}
