// SX3FastInstanceDraw.cpp - Z:\M3\Code\Matrix\Shared\Rendering\SX3FastInstanceDraw.cpp
// (__FILE__ of the allocation in 0x000A884D): a single function that makes the
// platform's fast instance renderer. Its .rdata is the FLT_EPSILON / FLT_MAX /
// pi triple (0x00288AB0) and the path; SX3Material.cpp follows at 0x000A888B.
//
// RTTI: SX3FastInstanceDraw is the abstract base (vftable 0x002AD3BC: slot 0 the
// destructor 0x0015F4D5, slots 1-9 _purecall); sgFastInstanceDraw (SG code,
// vftable 0x002AD3E8, constructor 0x0015F4F2) is the only class derived from it.
// The caller (0x000BF3B3) keeps the result at +0x1E8 of its object.
#include <pon/pon.h>

void* operator new(unsigned int size, const char* file, int line) throw();

class sgFastInstanceDraw {
public:
    sgFastInstanceDraw();      // 0x0015F4F2 (config/symbols.d/SX3FastInstanceDraw.tsv)
    u8 m_000[0x178];
};
PON_SIZE(sgFastInstanceDraw, 0x178);

// The name is descriptive (a factory with the base class's file name).
// PON_TEST: ret=ptr stub=0x00046D5B:{0|0x4D000000|0x4D000000}
PON_FUNC(0x000A884D) sgFastInstanceDraw* SX3FastInstanceDraw_Create() {
    return new ("Z:\\M3\\Code\\Matrix\\Shared\\Rendering\\SX3FastInstanceDraw.cpp", 0x47) sgFastInstanceDraw;
}
