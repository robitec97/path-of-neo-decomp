// AudioManMatrix.cpp - CAudioManMatrix (see AudioManMatrix.h), 0x000E338A-
// 0x000E380B. The vftable (0x00297830) follows CAudioManPlayState's message in
// .rdata; the unit has no strings. It calls CAudioManVector's constructor and
// destructor out of line, which AudioManVector.cpp inlines, so the vector code
// is another unit. File name after the class (a hypothesis).
#include "NoisePilot3/unknown/AudioManMatrix.h"

// ---- other translation units -------------------------------------------------------------
PON_REF(0x000E3BD4, &CAudioManVector::negate);

// Hides an object's type from clang, so that a virtual call on it goes
// through its vptr (MSVC did not devirtualize these calls).
template <class T>
static inline __attribute__((always_inline)) T* opaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

// "m": a matrix at `this` with the real vftable; another one at 0x40000100.
// PON_FIXTURE m: poke=0x4F000100:0x00297830 poke=0x40000100:0x00297830

// Inline (the scalar deleting destructor 0x000E33EF inlines it); the empty
// statement keeps clang from skipping the vptr store MSVC makes. Its
// out-of-line copy 0x000E338A is validated as a generated function.
inline __attribute__((used)) CAudioManMatrix::~CAudioManMatrix() {
    ;
}

// PON_TEST: conv=thiscall args={0x4F000100|0x40000100} ret=ptr seeds=128
PON_FUNC(0x000E3391) CAudioManMatrix& CAudioManMatrix::operator=(const CAudioManMatrix& other) {
    if (this != &other) {
        for (s32 i = 0; i < 4; i++)
            for (s32 j = 0; j < 4; j++)
                m[i][j] = other.m[i][j];
    }
    return *this;
}

// PON_TEST: conv=thiscall args={0|1|2|3|4},ptr ret=int
PON_FUNC(0x000E33B3) BOOL CAudioManMatrix::setRow(u32 row, const CAudioManVector* v) {
    m[row][0] = v->x;
    m[row][1] = v->y;
    m[row][2] = v->z;
    m[row][3] = row == 3 ? 1.0f : 0.0f;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E340C) BOOL CAudioManMatrix::setIdentity() {
    for (s32 i = 0; i < 4; i++)
        for (s32 j = 0; j < 4; j++)
            m[i][j] = i == j ? 1.0f : 0.0f;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000E346B) BOOL CAudioManMatrix::setZero() {
    for (s32 i = 0; i < 4; i++)
        for (s32 j = 0; j < 4; j++)
            m[i][j] = 0.0f;
    return TRUE;
}

// Each sum in the original's order: ((m1k * y + m0k * x) + m2k * z) + m3k.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int seeds=128 execute=0x000E3B24 poke=0x40100100:0x0028A95C
// PON_TEST: deref=0x000F062B:0:16
PON_FUNC(0x000E34C2) BOOL CAudioManMatrix::transformPoint(const CAudioManVector* p, CAudioManVector* out) {
    CAudioManVector r;
    r.x = m[1][0] * p->y + m[0][0] * p->x + m[2][0] * p->z + m[3][0];
    r.y = m[1][1] * p->y + m[0][1] * p->x + m[2][1] * p->z + m[3][1];
    r.z = m[1][2] * p->y + m[0][2] * p->x + m[2][2] * p->z + m[3][2];
    *out = r;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=int stub=0x000E33B3:{1|1|1|0|0}
PON_FUNC(0x000E359B) BOOL CAudioManMatrix::setRows(const CAudioManVector* r0, const CAudioManVector* r1,
                                                 const CAudioManVector* r2, const CAudioManVector* r3) {
    if (!setRow(0, r0) || !setRow(1, r1) || !setRow(2, r2))
        return FALSE;
    return setRow(3, r3) ? TRUE : FALSE;
}

// (The original calls setRow() with the ECX that setIdentity() left alone:
// that callee runs for real.)
// PON_TEST: conv=thiscall args=ptr ret=int execute=0x000E340C stub=0x000E33B3:{0|1|2}
PON_FUNC(0x000E35EA) BOOL CAudioManMatrix::setTranslation(const CAudioManVector* t) {
    if (!setIdentity())
        return FALSE;
    return setRow(3, t) ? TRUE : FALSE;
}

// A local copy of t (assigned through its vptr), negated.
// PON_TEST: conv=thiscall args=ptr ret=int execute=0x000E3B24,0x000F062B stub=0x000E3BD4:{0|1|1} stub=0x000E35EA:{0|1|7}
// PON_TEST: deref=0x000E35EA:0:16
PON_FUNC(0x000E3607) BOOL CAudioManMatrix::setInverseTranslation(const CAudioManVector* t) {
    CAudioManVector neg;
    *opaque(&neg) = *t;
    BOOL ok;
    if (!neg.negate())
        ok = FALSE;
    else
        ok = setTranslation(&neg);
    return ok;
}

// (setZero() keeps ECX for the original's return value: it runs for real.)
// PON_TEST: conv=thiscall ret=ptr execute=0x000E346B
PON_FUNC(0x000E3669) CAudioManMatrix::CAudioManMatrix() {
    setZero();
}

// The transposed copy goes to *this through its vptr.
// PON_TEST: conv=thiscall ret=int use=m seeds=128 deref=0x000E3391:0:0x44
PON_FUNC(0x000E3677) BOOL CAudioManMatrix::transpose() {
    CAudioManMatrix t((Zero()));
    for (s32 j = 0; j < 4; j++)
        for (s32 i = 0; i < 4; i++)
            t.m[j][i] = m[i][j];
    operator=(t);
    return TRUE;
}

// Each element sums from 0: sum = m[i][k] * other[k][j] + sum, k = 0..3.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int use=m seeds=128 poke=0x40100100:0x00297830
// PON_TEST: deref=0x000E3391:0:0x44
PON_FUNC(0x000E3729) BOOL CAudioManMatrix::multiply(const CAudioManMatrix* other, CAudioManMatrix* out) {
    CAudioManMatrix t((Zero()));
    for (s32 i = 0; i < 4; i++)
        for (s32 j = 0; j < 4; j++) {
            f32 sum = 0.0f;
            for (s32 k = 0; k < 4; k++)
                sum = m[i][k] * other->m[k][j] + sum;
            t.m[i][j] = sum;
        }
    *out = t;
    return TRUE;
}
