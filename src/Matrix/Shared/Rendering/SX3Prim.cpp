// SX3Prim.cpp - Z:\M3\Code\Matrix\Shared\Rendering\SX3Prim.cpp (__FILE__ of the
// allocation in 0x000AB6C8): a single function that makes an SX3Primitive (RTTI,
// 0xAC bytes, constructor 0x0016F1B0 in the SG code). Its .rdata is only the
// path; SX3WeatherSystem.cpp's starts with that class's vftable (0x00288FF4).
// Callers: the Louie render objects (0x00144A6C, LouieRenderObject.h "LouiePrim").
#include <pon/pon.h>

void* operator new(unsigned int size, const char* file, int line) throw();

class SX3Primitive {
public:
    SX3Primitive();            // 0x0016F1B0
    virtual ~SX3Primitive();
    u8 m_04[0xAC - 4];
};
PON_SIZE(SX3Primitive, 0xAC);

// PON_TEST: ret=ptr stub=0x00046D5B:{0|0x4D000000|0x4D000000}
PON_FUNC(0x000AB6C8) SX3Primitive* SX3Prim_Create() {
    return new ("Z:\\M3\\Code\\Matrix\\Shared\\Rendering\\SX3Prim.cpp", 0x34) SX3Primitive;
}
