// hkMath.cpp - Havok math library: the atan2 approximation (0x001B6F80-0x001B7011).
//
// Between hkMatrix3.cpp and hkRotation.cpp; its constants (0x002B3558-0x002B3564)
// lie in .rdata between the deactivators' strings and the convex-sweep shape's.
// No __FILE__ string; the file name is a hypothesis. x87 code.
#include "havok/hkmath/hkmath.h"

static const f32 kAtanEpsilon = 0x1p-23f;        // 0x002B3558: FLT_EPSILON
static const f32 kAtanC1 = 0x1.eff088p-4f;       // 0x002B3564: 0.121079
static const f32 kAtanC2 = 0x1.7f11c8p-4f;       // 0x002B3560: 0.0935228
static const f32 kPi = 0x1.921fb6p+1f;           // 0x002B355C
static const f32 kHalfPi = 0x1.921fb6p+0f;       // 0x00284C1C

// atan2(y, x) from a cubic in t = min/max of |y|, |x| (t - c1 t^2 - c2 t^3),
// then mirrored into the right quadrant. NaN takes the |y| > |x| branch.
// PON_TEST: args={0|0x3F800000|0xBF800000|0x3F000000|0x40400000|0xC0200000|0x7FC00000|0x80000000|0x51000000},{0|0x3F800000|0xBF800000|0x3F000000|0xC0400000|0x40200000|0x7FC00000|0x80000000|0x3A83126F} ret=double
PON_FUNC(0x001B6F80) x87 hkMath::atan2fApproximation(f32 y, f32 x) {
    x87 ay = __builtin_fabsl(y);
    x87 ax = __builtin_fabsl(x);
    x87 r;
    if (ay <= ax) {
        x87 t = ay / (ax + kAtanEpsilon);
        x87 t2 = t * t;
        r = (t - kAtanC1 * t2) - t2 * t * kAtanC2;
    } else {
        x87 t = ax / (ay + kAtanEpsilon);
        x87 t2 = t * t;
        r = kHalfPi - ((t - kAtanC1 * t2) - t2 * t * kAtanC2);
    }
    if (x < 0.0f)
        r = kPi - r;
    if (y < 0.0f)
        r = -r;
    return r;
}
