// HavokConvert.cpp - matrix conversion between the game's and Havok's spaces,
// and the out-of-line copies of hkMemory's destructor (0x0010A6B9-0x0010A8DA).
//
// The file has no __FILE__ string; its .rdata is Havok's per-file constant
// triple (FLT_EPSILON, FLT_MAX, pi) at 0x0029F844 and hkMemory's vftable
// (0x0029F854). The next triple (0x0029F944) belongs to the file that starts
// at 0x0010A8DB (it reads that triple's pi). The file name is descriptive.
//
// The game is in centimetres with x and z the other way round (row-major Mat4,
// translation in row 3); Havok in metres. The conversion swaps the x and z
// axes, negates five elements and scales the translation by 0.01 / 100.
#define HK_EMIT_CONVERT_COPIES   // hkMemory's destructor (0x0010A6B9, generated_functions.d)
#include "Matrix/Shared/havok/HavokLib.h"
#include "unknown/VectorMath.h"

// hkMemory (Havok header class, RTTI vftable 0x0029F854): the out-of-line
// copies of its inline destructor (0x0010A6B9) and of the deleting destructor
// (0x0010A6C0, slot 8) lie here; both are emitted from HavokLib.h
// (HK_EMIT_CONVERT_COPIES) and validated through
// config/generated_functions.d/HavokConvert.tsv.

// ---- matrix conversion -------------------------------------------------------------------
// Game axes to Havok axes in place: x and z swapped (elements 0 / 10, 1 / 9,
// 2 / 8, 4 / 6 and the translation's 12 / 14), then elements 2, 6, 8, 9 and
// 14 multiplied by -1.
// PON_TEST: args=ptr ret=void
// PON_TEST: poke=0x40000100:{0x3F800000|0x7FC00001|0} poke=0x40000108:{0x3F000000|0xFFC00002|0x80000000}
// PON_TEST: poke=0x40000120:{0xBF800000|0x7F800000} poke=0x40000138:{0x42C80000|0xFF800001}
PON_FUNC(0x0010A6DD) void GameToHavokAxes(Mat4* m) {
    f32 k = -1.0f;
    __asm__("" : "+x"(k));   // a real multiply: NaN signs stay as they are (x * -1 is not -x)
    f32 t = m->m[0];
    m->m[0] = m->m[10];
    m->m[10] = t;
    t = m->m[1];
    m->m[1] = m->m[9];
    m->m[9] = t;
    t = m->m[2];
    m->m[2] = m->m[8];
    m->m[8] = t;
    t = m->m[4];
    m->m[4] = m->m[6];
    m->m[6] = t;
    t = m->m[12];
    m->m[12] = m->m[14];
    m->m[14] = t;
    m->m[2] = m->m[2] * k;
    m->m[6] = m->m[6] * k;
    m->m[8] = m->m[8] * k;
    m->m[9] = m->m[9] * k;
    m->m[14] = m->m[14] * k;
}

// The reverse: the same five elements multiplied by -1 first, then the swaps.
// PON_TEST: args=ptr ret=void
// PON_TEST: poke=0x40000100:{0x3F800000|0x7FC00001|0} poke=0x40000108:{0x3F000000|0xFFC00002|0x80000000}
// PON_TEST: poke=0x40000120:{0xBF800000|0x7F800000} poke=0x40000138:{0x42C80000|0xFF800001}
PON_FUNC(0x0010A77E) void HavokToGameAxes(Mat4* m) {
    f32 k = -1.0f;
    __asm__("" : "+x"(k));   // a real multiply (see above)
    m->m[2] = m->m[2] * k;
    m->m[6] = m->m[6] * k;
    m->m[8] = m->m[8] * k;
    m->m[9] = m->m[9] * k;
    m->m[14] = m->m[14] * k;
    f32 t = m->m[0];
    m->m[0] = m->m[10];
    m->m[10] = t;
    t = m->m[1];
    m->m[1] = m->m[9];
    m->m[9] = t;
    t = m->m[2];
    m->m[2] = m->m[8];
    m->m[8] = t;
    t = m->m[4];
    m->m[4] = m->m[6];
    m->m[6] = t;
    t = m->m[12];
    m->m[12] = m->m[14];
    m->m[14] = t;
}

// A game matrix in Havok space (callers: SX2Physics.cpp, SX2CharacterController.cpp,
// SX2KeyframeBodyAction.cpp): the translation scaled to metres, then the axes.
// PON_TEST: args=ptr,ptr ret=ptr execute=0x0011012B
// PON_TEST: poke=0x40100130:{0x42C80000|0xC2480000|0x3F800000} poke=0x40100134:{0x41200000|0x7FC00001}
// PON_TEST: poke=0x40100138:{0|0x447A0000}
PON_FUNC(0x0010A81F) Mat4 GameToHavokMatrix(const Mat4* m) {
    Mat4 t(*m);
    t.m[12] = t.m[12] * 0.01f;
    t.m[13] = t.m[13] * 0.01f;
    t.m[14] = t.m[14] * 0.01f;
    GameToHavokAxes(&t);
    return Mat4(t);
}

// A Havok matrix in game space (callers: SX2ActorBody.cpp, SX2ObjHeaderBody):
// the axes back, then the translation scaled to centimetres.
// PON_TEST: args=ptr,ptr ret=ptr execute=0x0011012B
// PON_TEST: poke=0x40100130:{0x3F800000|0xBF000000|0x3C23D70A} poke=0x40100134:{0x41200000|0x7FC00001}
// PON_TEST: poke=0x40100138:{0|0x40A00000}
PON_FUNC(0x0010A87D) Mat4 HavokToGameMatrix(const Mat4* m) {
    Mat4 t(*m);
    HavokToGameAxes(&t);
    t.m[12] = t.m[12] * 100.0f;
    t.m[13] = t.m[13] * 100.0f;
    t.m[14] = t.m[14] * 100.0f;
    return Mat4(t);
}
