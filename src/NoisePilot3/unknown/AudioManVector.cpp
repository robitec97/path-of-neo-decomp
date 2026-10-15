// AudioManVector.cpp - CAudioManVector's out-of-line members (the class is
// declared in NP3Instance.h; its inline virtual slots 0 and 2 were emitted in
// NP3.cpp's range, slot 1 is folded at 0x000F062B), 0x000E3B24-0x000E3DAF.
// Only one message: "CAudioManVector::normalize():  Failed to get length!"
// (0x00297884, after Get2DVoiceTypeForChannelCount's). This unit inlines the
// (x, y, z) constructor and the destructor, which the matrix code and the front
// end call out of line: they are defined `inline` here, and their out-of-line
// copies are generated functions. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/NP3Instance.h"

#include "unknown/RimTrace.h"

extern "C" double sqrt(double x);   // CRT 0x001F91A8 (_sqrt: config/symbols.d/VectorMath.tsv)

// "v": a vector at `this` (x, y, z = 3, -4, 12 or random); the other one at
// 0x40000100, the result at 0x40100100 with the real vftable.
// PON_FIXTURE v: poke=0x4F000104:{0x40400000|0x3F9D70A4|0xC2C80000|0x80000000|0x7F800000}
// PON_FIXTURE v: poke=0x4F000108:{0xC0800000|0x42F6E979|0x3A83126F|0x00000000}
// PON_FIXTURE v: poke=0x4F00010C:{0x41400000|0xBF000000|0x3EAAAAAB} poke=0x40100100:0x0028A95C

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000E3B24) CAudioManVector::CAudioManVector() {
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
}

// Inline here; out-of-line copy 0x000E3B3F (a generated function).
inline __attribute__((used)) CAudioManVector::CAudioManVector(f32 x_, f32 y_, f32 z_) {
    x = x_;
    y = y_;
    z = z_;
}

// Inline here; out-of-line copy 0x000E3B6B (a generated function). The empty
// statement keeps clang from skipping the vptr store MSVC makes.
inline __attribute__((used)) CAudioManVector::~CAudioManVector() {
    ;
}

// The scaled copy goes to *out through out's vptr.
// PON_TEST: conv=thiscall args={0x40000000|0xBF800000|0x3DCCCCCD|0x80000000},{0x40100100|0x4F000100} ret=int use=v
// PON_TEST: deref=0x000F062B:0:16 poke=0x4F000100:0x0028A95C
PON_FUNC(0x000E3B72) BOOL CAudioManVector::scale(f32 s, CAudioManVector* out) {
    *out = CAudioManVector(x * s, y * s, z * s);
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int stub=0x000E3B72:{0|1|5}
PON_FUNC(0x000E3BD4) BOOL CAudioManVector::negate() {
    return scale(-1.0f, this);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=v stub=0x001F91A8:f{13|0|2.5|0.1}
PON_FUNC(0x000E3BE5) BOOL CAudioManVector::getLength(f32* out) {
    *out = (f32)sqrt(x * x + y * y + z * z);
    return TRUE;
}

// The squares summed z first: (dz^2 + dy^2) + dx^2.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=v seeds=128
PON_FUNC(0x000E3C35) BOOL CAudioManVector::getDistanceSquared(const CAudioManVector* other, f32* out) {
    f32 dz = z - other->z;
    f32 dy = y - other->y;
    f32 dx = x - other->x;
    *out = dz * dz + dy * dy + dx * dx;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int use=v stub=0x000E3BE5:{0|1|1} out=0x000E3BE5:0:{0x41500000|0x3F000000|0x00000000}
PON_FUNC(0x000E3C82) BOOL CAudioManVector::normalize() {
    f32 length = 0.0f;
    if (!getLength(&length)) {
        RimTrace("CAudioManVector::normalize():  Failed to get length!\n");
        return FALSE;
    }
    f32 inv = 1.0f / length;
    x *= inv;
    y *= inv;
    z *= inv;
    return TRUE;
}

// *out = this x other, each product in the original's operand order.
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=int use=v seeds=128 deref=0x000F062B:0:16
PON_FUNC(0x000E3CEA) BOOL CAudioManVector::cross(const CAudioManVector* other, CAudioManVector* out) {
    *out = CAudioManVector(y * other->z - z * other->y, other->x * z - x * other->z, x * other->y - other->x * y);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int stub=0x000E3C35:{0|1|1} out=0x000E3C35:1:{0x43290000|0x3F000000|0}
// PON_TEST: stub=0x001F91A8:f{13|0.7071067811865476|0}
PON_FUNC(0x000E3D79) BOOL CAudioManVector::getDistance(const CAudioManVector* other, f32* out) {
    f32 d = 0.0f;
    if (!getDistanceSquared(other, &d))
        return FALSE;
    *out = (f32)sqrt(d);
    return TRUE;
}
