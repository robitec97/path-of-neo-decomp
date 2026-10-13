// Flags128.cpp - a set of 128 flag bits with an "all set" switch
// (0x0003A3E1-0x0003A583; class Flags_0003A3E1, declared in
// Matrix/Shared/General/SX3Player.h, its main user).
//
// File name and directory unknown (no __FILE__, no RTTI, no messages): the
// name is descriptive. Bounds (observed): ScripterCams.cpp ends with
// CTrackTriggerCamera::SetActor at 0x0003A3E0; 0x0003A584 is CRIMovie's
// destructor, the first code of the pad file (src/unknown/Pad.cpp). These
// functions are not inline (/Ob1 would have inlined WordFor and BitIndex into
// Set and Clear), so they come from a .cpp of their own or from the start of
// the pad file; nothing ties them to the pad code, which neither calls them nor
// shares data with them (hypothesis: a file of their own).
//
// Users: CSX3Player's three flag sets (+0x98, +0xAC, +0xC0), the level save
// record, RIM commands. Bits of negative numbers fall into the first word, the
// shift count taken modulo 32 as the x86 shift does; from bit 128 on nothing is
// set or cleared and IsSet() is false (unless `all`).
#include "Matrix/Shared/General/SX3Player.h"

// The "all" byte as the original tests and copies it (any non-zero value;
// clang would test or store a `bool` as 0/1).
static inline u8& AllByte(Flags_0003A3E1* f) {
    return *(u8*)&f->m_all;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003A3E1) Flags_0003A3E1::Flags_0003A3E1() {
    m_bits[0] = 0;
    m_bits[1] = 0;
    m_bits[2] = 0;
    m_bits[3] = 0;
    m_all = false;
}

// PON_TEST: conv=thiscall args={0|31|32|63|64|95|96|127|128|-1|0x7FFFFFFF|0x80000000} ret=ptr
PON_FUNC(0x0003A3F4) u32* Flags_0003A3E1::WordFor(s32 bit) {
    if (bit < 32)
        return &m_bits[0];
    if (bit < 64)
        return &m_bits[1];
    if (bit < 96)
        return &m_bits[2];
    if (bit < 128)
        return &m_bits[3];
    return NULL;
}

// PON_TEST: conv=thiscall args={0|31|32|63|64|95|96|127|128|-1|0x7FFFFFFF|0x80000000} ret=int
PON_FUNC(0x0003A425) s32 Flags_0003A3E1::BitIndex(s32 bit) {
    if (bit < 32)
        return bit;
    if (bit < 64)
        return bit - 32;
    if (bit < 96)
        return bit - 64;
    if (bit < 128)
        return bit - 96;
    return bit;
}

// The word and index helpers run for real (they are pure).
// PON_TEST: conv=thiscall args={0|5|31|32|40|64|77|96|127|128|-1|-33} ret=void execute=0x0003A3F4,0x0003A425
PON_FUNC(0x0003A44F) void Flags_0003A3E1::Set(s32 bit) {
    u32* word = WordFor(bit);
    if (word != NULL)
        *word |= 1u << (BitIndex(bit) & 31);
}

// PON_TEST: conv=thiscall args={0|5|31|32|40|64|77|96|127|128|-1|-33} ret=void execute=0x0003A3F4,0x0003A425
PON_FUNC(0x0003A479) void Flags_0003A3E1::Clear(s32 bit) {
    u32* word = WordFor(bit);
    if (word != NULL)
        *word &= ~(1u << (BitIndex(bit) & 31));
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003A4A5) void Flags_0003A3E1::ClearAll() {
    m_bits[0] = 0;
    m_bits[1] = 0;
    m_bits[2] = 0;
    m_bits[3] = 0;
    m_all = false;
}

// PON_TEST: conv=thiscall args={0|5|31|32|40|64|77|96|127|128|-1|-33} ret=bool poke=0x4F000110:{0|0|0|1|2|0x80}
PON_FUNC(0x0003A4B6) bool Flags_0003A3E1::IsSet(s32 bit) {
    if (AllByte(this) != 0)
        return true;
    if (bit < 32)
        return (m_bits[0] & (1u << (bit & 31))) != 0;
    if (bit < 64)
        return (m_bits[1] & (1u << ((bit - 32) & 31))) != 0;
    if (bit < 96)
        return (m_bits[2] & (1u << ((bit - 64) & 31))) != 0;
    if (bit < 128)
        return (m_bits[3] & (1u << ((bit - 96) & 31))) != 0;
    return false;
}

// PON_TEST: conv=thiscall args=int,int,int,int,{0|1|2|0x100|0xFF} ret=void poke=0x4F000110:{0|1|0x80}
PON_FUNC(0x0003A515) void Flags_0003A3E1::Merge(Flags_0003A3E1 other) {
    m_bits[0] |= other.m_bits[0];
    m_bits[1] |= other.m_bits[1];
    m_bits[2] |= other.m_bits[2];
    m_bits[3] |= other.m_bits[3];
    u8 all = AllByte(&other);
    if (all != 0)
        AllByte(this) = all;
}

// PON_TEST: conv=thiscall args=int,int,int,int,{0|1|2|0x100|0xFF} ret=void
PON_FUNC(0x0003A53D) void Flags_0003A3E1::Assign(Flags_0003A3E1 other) {
    m_bits[0] = other.m_bits[0];
    m_bits[1] = other.m_bits[1];
    m_bits[2] = other.m_bits[2];
    m_bits[3] = other.m_bits[3];
    AllByte(this) = AllByte(&other);
}

// Clears bits first..last (inclusive; last + 1 wraps as in the original).
// PON_TEST: conv=thiscall args={0|3|31|100|-2|130},{-1|0|3|5|40|127|129|0x7FFFFFFF} ret=void
PON_FUNC(0x0003A561) void Flags_0003A3E1::ClearRange(s32 first, s32 last) {
    s32 end = (s32)((u32)last + 1u);
    for (s32 bit = first; bit < end; bit++)
        Clear(bit);
}
