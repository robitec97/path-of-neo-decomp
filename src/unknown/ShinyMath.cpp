// ShinyMath.cpp - colour and scalar helpers (0x0010FDBD-0x001100F4): HSV <->
// RGB, a packed colour as four floats, pow / wrap / gaussian wrappers and a
// four-float set.
//
// No __FILE__ string; .rdata after SX2SimpleSpaceWarp's data starts with
// "SHINYMATRIX2" (0x0029FE88) and float constants (e at 0x0029FEBC is read by
// 0x00110045). Matrix.cpp follows at 0x001100F5. The file and class names are
// descriptive (SG_Material.cpp calls the HSV pair sgColour_FromHSV / ToHSV,
// Louie the packed colour HudColour).
#include <pon/pon.h>

x87 PowF_0004CA2D(f32 x, f32 y);      // math.h float pow (SXCamera.cpp)
PON_REF(0x0004CA2D, &PowF_0004CA2D);
x87 FloorF_000BB4A0(f32 x);           // floor of a float (another file)
PON_REF(0x000BB4A0, &FloorF_000BB4A0);
extern "C" double sqrt(double x);

static inline f32 Bits(u32 v) {
    return __builtin_bit_cast(f32, v);
}

// A colour as four floats (red, green, blue, alpha).
struct SXColour {
    f32 r, g, b, a;
    SXColour() {}
    SXColour(u32 rgba);                                   // 0x0010FEA4
    SXColour* Set(f32 r, f32 g, f32 b, f32 a);            // 0x001100C5
};
PON_SIZE(SXColour, 16);
struct SXHSV {
    f32 h, s, v;   // hue in degrees
};
PON_SIZE(SXHSV, 12);

// HSV to RGB (alpha 1): six sectors of 60 degrees; hues of 360 or more are 0.
// PON_TEST: args=ptr,{0|0x42700000|0x42F00000|0x43340000|0x43700000|0x43870000|0x43960000|0x43B40000|0x43B3FFFF|0xC1200000|0x7FC00000},{0x3F800000|0x3F000000|0},{0x3F800000|0x3E800000}
// PON_TEST: ret=ptr seeds=192
PON_FUNC(0x0010FDBD) SXColour SXColour_FromHSV(SXHSV hsv) {
    f32 h = hsv.h;
    if (h >= 360.0f)
        h = 0.0f;
    h = h * Bits(0x3C888889);
    s32 sector = (s32)h;
    f32 f = h - (f32)sector;
    f32 q = (1.0f - f * hsv.s) * hsv.v;
    f32 t = (1.0f - (1.0f - f) * hsv.s) * hsv.v;
    f32 p = (1.0f - hsv.s) * hsv.v;
    SXColour c;
    f32 r = 0.0f, g = 0.0f, b = 0.0f;
    switch (sector) {
    case 0:
        r = hsv.v;
        g = t;
        b = p;
        break;
    case 1:
        r = q;
        g = hsv.v;
        b = p;
        break;
    case 2:
        r = p;
        g = hsv.v;
        b = t;
        break;
    case 3:
        r = p;
        g = q;
        b = hsv.v;
        break;
    case 4:
        r = t;
        g = p;
        b = hsv.v;
        break;
    case 5:
        r = hsv.v;
        g = p;
        b = q;
        break;
    }
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = 1.0f;
    return c;
}

// A packed colour (red in the top byte, alpha in the low one) as floats 0..1.
// PON_TEST: conv=thiscall args={0|0xFFFFFFFF|0x12345678|0x80FF0001} ret=ptr
PON_FUNC(0x0010FEA4) SXColour::SXColour(u32 rgba) {
    f32 k = Bits(0x3B808081);
    r = (f32)(s32)(rgba >> 24) * k;
    g = (f32)(s32)((rgba >> 16) & 0xFF) * k;
    b = (f32)(s32)((rgba >> 8) & 0xFF) * k;
    a = (f32)(s32)(rgba & 0xFF) * k;
}

// RGB to HSV: hue in degrees (0 for greys), saturation, value (the maximum).
// PON_TEST: args=ptr,{0|0x3F800000|0x3F000000|0x3E800000|0x7FC00000},{0|0x3F800000|0x3F000000|0x3E800000},{0|0x3F800000|0x3F000000|0x3E800000|0xBF800000},float
// PON_TEST: ret=ptr seeds=256
PON_FUNC(0x0010FF00) SXHSV SXColour_ToHSV(SXColour c) {
    f32 r = c.r, g = c.g, b = c.b;
    f32 hi1 = g > b ? g : b;
    f32 hi2 = r > g ? r : g;
    f32 hi = hi2 > hi1 ? hi2 : hi1;
    f32 lo1 = b > g ? g : b;
    f32 lo2 = g > r ? r : g;
    f32 lo = lo1 > lo2 ? lo2 : lo1;
    f32 s = hi != 0.0f ? (hi - lo) / hi : 0.0f;
    f32 h;
    if (s == 0.0f) {
        h = 0.0f;
    } else {
        f32 d = hi - lo;
        f32 sector = 0.0f;
        if (r == hi)
            sector = (g - b) / d;
        else if (g == hi)
            sector = (b - r) / d + 2.0f;
        else if (b == hi)
            sector = (r - g) / d + 4.0f;
        h = sector * 60.0f;
        if (0.0f > h)
            h = h + 360.0f;
    }
    SXHSV out;
    out.h = h;
    out.s = s;
    out.v = hi;
    return out;
}

// PON_TEST: args=float,float ret=double
PON_FUNC(0x0011000B) x87 SXPow(f32 x, f32 y) {
    return PowF_0004CA2D(x, y);
}

// value - floor(value / range) * range (x87).
// PON_TEST: args={0x41200000|0xC0400000|0x3F000000},{0x40400000|0x3F800000|0xC0000000} ret=double
// PON_TEST: stub=0x000BB4A0:f{3|-1|0|0.5}
PON_FUNC(0x00110024) x87 SXWrap(f32 value, f32 range) {
    x87 f = FloorF_000BB4A0(value / range);
    return (x87)value - f * (x87)range;
}

// A gaussian: e^(-x^2 / (2 sigma^2)) / max(sqrt(2 pi sigma), 0.001).
// PON_TEST: args={0|0x3F800000|0xC0000000},{0x3F800000|0x40000000|0} ret=double execute=0x0011000B
// PON_TEST: stub=0x001F91A8:f{1|2.5066283|0.0001} stub=0x0004CA2D:f{1|0.5|0.1353}
PON_FUNC(0x00110045) x87 SXGaussian(f32 x, f32 sigma) {
    x87 root = sqrt((double)((x87)sigma * 6.28318548f));
    f32 rootF = (f32)root;
    f32 denom = (x87)0.001f > root ? 0.001f : rootF;
    f32 e = 2.71828175f;
    f32 exponent = (0.0f - x * x) / (sigma * sigma * 2.0f);
    x87 p = SXPow(e, exponent);
    return p * ((x87)1.0 / denom);
}

// PON_TEST: conv=thiscall args=float,float,float,float ret=ptr
PON_FUNC(0x001100C5) SXColour* SXColour::Set(f32 r_, f32 g_, f32 b_, f32 a_) {
    r = r_;
    g = g_;
    b = b_;
    a = a_;
    return this;
}
