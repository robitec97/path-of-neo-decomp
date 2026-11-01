// float.c - decimal <-> double conversions with LIBCMT's results.
//
// pon_fltout is LIBCMT's _fltout2 (0x002028C8): the double's 17 significant
// decimal digits as LIBCMT computes them (trailing zeros removed), the decimal
// point position and the sign; infinities and NaNs as the digit strings "1#INF",
// "1#IND" (the x87 "indefinite" NaN), "1#QNAN", "1#SNAN", and zero as "0"
// without a sign. The printf formatter rounds these digits again, as LIBCMT's
// _cftoe/_cftof/_cftog do.
//
// pon_strtod is atof's conversion (_fltin2 -> __strgtold12 -> _ld12tod): white
// space is skipped by atof; then a sign, digits with one '.', and an exponent
// introduced by e, E, d or D. LIBCMT keeps 21 significant digits; their value is
// computed exactly here (big numbers) and rounded as LIBCMT rounds (bin_to_double).
#include "pon_libc.h"

typedef union {
    double d;
    u64 u;
} dbits;

// ---- double -> 17 decimal digits: LIBCMT's $I10_OUTPUT (0x00203DC2) --------------------------
// LIBCMT scales the value into [0.1, 1) with its 12-byte extended arithmetic
// (__multtenpow12, __ld12mul, tables of powers of ten), generates 18 digits from
// that approximation and rounds on the 18th alone. Reproduced operation by operation,
// so that the digits (and the last-digit cases where an exact conversion would
// differ) are LIBCMT's.
//
// A _LDBL12 is 12 bytes, little endian: a 16-bit extension word, the 64-bit mantissa
// (low, high dword) and the sign/exponent word; the code reads 16- and 32-bit words
// at even byte offsets, so it is kept as bytes.
typedef struct {
    u8 b[12];
} ld12;

static u16 g16(const ld12* x, int off) { return (u16)(x->b[off] | x->b[off + 1] << 8); }
static u32 g32(const ld12* x, int off) {
    return (u32)x->b[off] | (u32)x->b[off + 1] << 8 | (u32)x->b[off + 2] << 16 | (u32)x->b[off + 3] << 24;
}
static void p16(ld12* x, int off, u16 v) {
    x->b[off] = (u8)v;
    x->b[off + 1] = (u8)(v >> 8);
}
static void p32(ld12* x, int off, u32 v) {
    for (int i = 0; i < 4; i++) x->b[off + i] = (u8)(v >> (8 * i));
}
static ld12 mk12(u16 xt, u32 lo, u32 hi, u16 exp) {
    ld12 r;
    p16(&r, 0, xt);
    p32(&r, 2, lo);
    p32(&r, 6, hi);
    p16(&r, 10, exp);
    return r;
}

// ___addl (0x00203C1A)
static int addl(u32 x, u32 y, u32* sum) {
    u32 r = x + y;
    *sum = r;
    return r < x || r < y;
}

// ___shl_12 / ___shr_12 / ___add_12 (0x00203C99 / 0x00203CC7 / 0x00203C3B): on the
// 96-bit number of the dwords at 0, 4, 8.
static void shl12(ld12* p) {
    u32 a = g32(p, 0), b = g32(p, 4), c = g32(p, 8);
    p32(p, 0, a << 1);
    p32(p, 4, b << 1 | a >> 31);
    p32(p, 8, c << 1 | b >> 31);
}

static void shr12(ld12* p) {
    u32 a = g32(p, 0), b = g32(p, 4), c = g32(p, 8);
    p32(p, 4, b >> 1 | c << 31);
    p32(p, 0, a >> 1 | b << 31);
    p32(p, 8, c >> 1);
}

static void add12(ld12* x, const ld12* y) {
    u32 s;
    if (addl(g32(x, 0), g32(y, 0), &s)) {
        p32(x, 0, s);
        u32 t;
        if (addl(g32(x, 4), 1, &t)) p32(x, 8, g32(x, 8) + 1);
        p32(x, 4, t);
    } else {
        p32(x, 0, s);
    }
    if (addl(g32(x, 4), g32(y, 4), &s)) p32(x, 8, g32(x, 8) + 1);
    p32(x, 4, s);
    addl(g32(x, 8), g32(y, 8), &s);
    p32(x, 8, s);
}

// __ld12mul (0x00204039): *px *= *py.
static void ld12mul(ld12* px, const ld12* py) {
    ld12 t = {{0}};
    int sticky = 0;
    u16 expx = g16(px, 10), expy = g16(py, 10);
    u16 sign = (u16)((expx ^ expy) & 0x8000);
    expx &= 0x7FFF;
    expy &= 0x7FFF;
    u32 expsum = (u32)expx + expy;
    if (expx >= 0x7FFF || expy >= 0x7FFF || (u16)expsum > 0xBFFD) {
        *px = mk12(0, 0, 0x80000000u, (u16)(0x7FFF | sign));
        return;
    }
    if ((u16)expsum <= 0x3FBF) {
        *px = mk12(0, 0, 0, 0);
        return;
    }
    if (expx == 0) {
        expsum++;
        if (!(g32(px, 8) & 0x7FFFFFFF) && !g32(px, 4) && !g32(px, 0)) {
            p16(px, 10, 0);
            return;
        }
    }
    if (expy == 0) {
        expsum++;
        if (!(g32(py, 8) & 0x7FFFFFFF) && !g32(py, 4) && !g32(py, 0)) {
            *px = mk12(0, 0, 0, 0);
            return;
        }
    }
    int roffs = 0;
    for (int i = 0; i < 5; i++) {
        int poffs = i << 1, qoffs = 8;
        for (int j = 5 - i; j > 0; j--) {
            u32 prod = (u32)g16(px, poffs) * g16(py, qoffs);
            u32 sum;
            if (addl(g32(&t, roffs), prod, &sum)) {
                p32(&t, roffs, sum);
                p16(&t, roffs + 4, (u16)(g16(&t, roffs + 4) + 1));
            } else {
                p32(&t, roffs, sum);
            }
            poffs += 2;
            qoffs -= 2;
        }
        roffs += 2;
    }
    expsum += 0xC002;   // - 0x3FFE, as a 16-bit value
    if ((s16)expsum > 0) {
        while (!(t.b[11] & 0x80)) {
            shl12(&t);
            expsum += 0xFFFF;
            if ((s16)expsum <= 0) break;
        }
    }
    if ((s16)expsum <= 0) {
        expsum += 0xFFFF;
        if ((s16)expsum < 0) {
            u16 n = (u16)(0u - expsum);
            expsum += n;
            for (; n; n--) {
                if (t.b[0] & 1) sticky++;
                shr12(&t);
            }
            if (sticky) t.b[0] |= 1;
        }
    }
    if (g16(&t, 0) > 0x8000 || (g32(&t, 0) & 0x1FFFF) == 0x18000) {
        if (g32(&t, 2) == 0xFFFFFFFFu) {
            p32(&t, 2, 0);
            if (g32(&t, 6) == 0xFFFFFFFFu) {
                p32(&t, 6, 0);
                if (g16(&t, 10) == 0xFFFF) {
                    expsum++;
                    p16(&t, 10, 0x8000);
                } else {
                    p16(&t, 10, (u16)(g16(&t, 10) + 1));
                }
            } else {
                p32(&t, 6, g32(&t, 6) + 1);
            }
        } else {
            p32(&t, 2, g32(&t, 2) + 1);
        }
    }
    if ((u16)expsum >= 0x7FFF) {
        *px = mk12(0, 0, 0x80000000u, (u16)(0x7FFF | sign));
        return;
    }
    p16(px, 0, g16(&t, 2));
    p32(px, 2, g32(&t, 4));
    p32(px, 6, g32(&t, 8));
    p16(px, 10, (u16)((u16)expsum | sign));
}

// _pow10pos / _pow10neg (0x002E8C58 / 0x002E8DB8): 10^1..10^7, 10^8..10^56,
// 10^64..10^448, 10^512..10^3584, 10^4096, and their reciprocals.
static const struct {
    u16 xt;
    u32 lo, hi;
    u16 exp;
} pow10tab[2][29] = {
    {
        {0x0000, 0x00000000, 0xA0000000, 0x4002}, {0x0000, 0x00000000, 0xC8000000, 0x4005},
        {0x0000, 0x00000000, 0xFA000000, 0x4008}, {0x0000, 0x00000000, 0x9C400000, 0x400C},
        {0x0000, 0x00000000, 0xC3500000, 0x400F}, {0x0000, 0x00000000, 0xF4240000, 0x4012},
        {0x0000, 0x00000000, 0x98968000, 0x4016}, {0x0000, 0x00000000, 0xBEBC2000, 0x4019},
        {0x0000, 0x04000000, 0x8E1BC9BF, 0x4034}, {0x0000, 0xCCEDA100, 0xD3C21BCE, 0x404E},
        {0xF020, 0x2B70B59E, 0x9DC5ADA8, 0x4069}, {0x5DD0, 0x1AE525FD, 0xEB194F8E, 0x4083},
        {0x9671, 0x0E4395D7, 0xAF298D05, 0x409E}, {0xBFF9, 0x81ED44A0, 0x82818F12, 0x40B9},
        {0x3CBF, 0xFFCFA6D5, 0xC2781F49, 0x40D3}, {0xC66F, 0x80E98CE0, 0x93BA47C9, 0x41A8},
        {0x85BC, 0x3927556B, 0xE070F78D, 0x427C}, {0xDDBC, 0x9DF9DE8E, 0xAA7EEBFB, 0x4351},
        {0xE6A1, 0xF2CCE376, 0x81842F29, 0x4426}, {0x1028, 0xAEF8AA17, 0xC4C5E310, 0x44FA},
        {0xA7EB, 0xEBF7F3D4, 0x957A4AE1, 0x45CF}, {0xCC65, 0xA60E91C7, 0xE319A0AE, 0x46A3},
        {0x650D, 0x81750C17, 0xC9767586, 0x4D48}, {0x4258, 0x3993A7E4, 0xB2B8353B, 0x53ED},
        {0xA74D, 0xC53D5DE5, 0x9E8B3B5D, 0x5A92}, {0x5DFF, 0x20A1F0A6, 0x8CA554C0, 0x6137},
        {0xFDD1, 0xD88B5A8B, 0xF9895D25, 0x67DB}, {0x95AA, 0xBF27F3F8, 0xDD5DC8A2, 0x6E80},
        {0xC94C, 0x8A20979B, 0xC4605202, 0x7525},
    },
    {
        {0xCCCD, 0xCCCCCCCD, 0xCCCCCCCC, 0x3FFB}, {0x3D71, 0x70A3D70A, 0xA3D70A3D, 0x3FF8},
        {0x645A, 0x8D4FDF3B, 0x83126E97, 0x3FF5}, {0xD3C3, 0xE219652C, 0xD1B71758, 0x3FF1},
        {0x0FD0, 0x1B478423, 0xA7C5AC47, 0x3FEE}, {0xA640, 0xAF6C69B6, 0x8637BD05, 0x3FEB},
        {0x3D33, 0xE57A42BC, 0xD6BF94D5, 0x3FE7}, {0xFDC2, 0x8461CEFD, 0xABCC7711, 0x3FE4},
        {0x4C2F, 0xC44DE15B, 0xE69594BE, 0x3FC9}, {0xC492, 0x44753B53, 0x9ABE14CD, 0x3FAF},
        {0x67DE, 0x453994BA, 0xCFB11EAD, 0x3F94}, {0x2324, 0xBABCE2C6, 0x8B61313B, 0x3F7A},
        {0x5561, 0xB17EC159, 0xBB127C53, 0x3F5F}, {0xEED7, 0xBE068D2F, 0xFB158592, 0x3F44},
        {0x3F24, 0xA539E9A5, 0xA87FEA27, 0x3F2A}, {0xAC7D, 0x64BCE4A1, 0xDDD0467C, 0x3E55},
        {0x7B63, 0x5423CC06, 0x91FF8377, 0x3D81}, {0xFA91, 0x637A193A, 0xC0314325, 0x3CAC},
        {0x8921, 0x478238D1, 0xFD00B897, 0x3BD7}, {0x88DC, 0xB11B0858, 0xA686E3E8, 0x3B03},
        {0x84C6, 0xB6074245, 0xDB377599, 0x3A2E}, {0x7133, 0xDB23D21C, 0x9049EE32, 0x395A},
        {0x87A6, 0xDA57C0BE, 0xA2A682A5, 0x32B5}, {0x68E2, 0x52A711B2, 0xB759449F, 0x2C10},
        {0x4925, 0x34362DE4, 0xCEAE534F, 0x256B}, {0x598F, 0xDEC0A404, 0xE8FB7DC2, 0x1EC6},
        {0xE79E, 0x91575A88, 0x8350BF3C, 0x1822}, {0x4B4E, 0x83FD6265, 0x9406AF8F, 0x117D},
        {0x2DE4, 0xD2CE9FDE, 0xA6DD04C8, 0x0AD8},
    },
};

// __multtenpow12 (0x0020425B): *p *= 10^pow, one table factor per octal digit of
// pow; a factor whose extension word is >= 0x8000 is used with its low mantissa
// dword one less ("unrounded").
static void multtenpow12(ld12* p, int pow, int mult12) {
    int neg = 0;
    if (pow == 0) return;
    if (pow < 0) {
        pow = -pow;
        neg = 1;
    }
    if (!mult12) p16(p, 0, 0);
    int base = -8;      // index of the entry before the current group
    while (pow) {
        base += 7;
        int last3 = pow & 7;
        pow >>= 3;
        if (!last3) continue;
        int k = base + last3;
        ld12 f = mk12(pow10tab[neg][k].xt, pow10tab[neg][k].lo, pow10tab[neg][k].hi, pow10tab[neg][k].exp);
        if (g16(&f, 0) >= 0x8000) p32(&f, 2, g32(&f, 2) - 1);
        ld12mul(p, &f);
    }
}

int pon_fltout(double x, char* man, int* decpt, int* sign) {
    dbits b = {x};
    u32 hi = (u32)(b.u >> 32), lo = (u32)b.u;
    int neg = (int)(hi >> 31);
    int bexp = (int)((hi >> 20) & 0x7FF);
    u64 frac = b.u & 0x000FFFFFFFFFFFFFull;
    *sign = neg ? '-' : ' ';
    if (bexp == 0 && frac == 0) {       // zero, without a sign
        *sign = ' ';
        *decpt = 0;
        man[0] = '0';
        man[1] = 0;
        return 1;
    }
    if (bexp == 0x7FF) {
        // The tests of the 80-bit value (explicit integer bit, quiet bit = bit 62).
        const char* s;
        if (frac == 0) s = "1#INF";
        else if (!(frac & 0x0008000000000000ull)) s = "1#SNAN";
        else if (neg && frac == 0x0008000000000000ull) s = "1#IND";
        else s = "1#QNAN";
        int i = 0;
        for (; s[i]; i++) man[i] = s[i];
        man[i] = 0;
        *decpt = 1;
        return 0;
    }
    // ___dtold (0x0020280E): the double as an x87 extended value, normalised.
    u32 manhi = (lo >> 21) | (hi & 0xFFFFF) << 11, manlo = lo << 11;
    u16 expn;
    if (bexp == 0) {
        expn = 0x3C01;
        do {
            manhi = manhi << 1 | manlo >> 31;
            manlo <<= 1;
            expn--;
        } while (!(manhi & 0x80000000u));
    } else {
        expn = (u16)(bexp + 0x3C00);
        manhi |= 0x80000000u;
    }
    // $I10_OUTPUT: estimate of the decimal exponent, scaling into [0.1, 1).
    s32 r = (s32)expn * 0x4D10 + (s32)((expn >> 8) + (manhi >> 24) * 2) * 0x4D - 0x134312F4;
    s16 ir = (s16)(r >> 16);
    ld12 v = mk12(0, manlo, manhi, expn);
    multtenpow12(&v, -ir, 1);
    if (g16(&v, 10) >= 0x3FFF) {
        static const ld12 one_tenth = {{0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xFB, 0x3F}};
        ir++;
        ld12mul(&v, &one_tenth);
    }
    enum { NDIGITS = 17 };       // _fltout2's request (21 at most)
    int shift = (int)g16(&v, 10) - 0x3FFE;
    p16(&v, 10, 0);
    for (int i = 0; i < 8; i++) shl12(&v);
    if (shift < 0) {
        shift = -shift & 0xFF;
        for (; shift > 0; shift--) shr12(&v);
    }
    char* p = man;
    for (int i = NDIGITS + 1; i > 0; i--) {   // fixed point: the integer part is byte 11
        ld12 t = v;
        shl12(&v);
        shl12(&v);
        add12(&v, &t);
        shl12(&v);
        *p++ = (char)(v.b[11] + '0');
        v.b[11] = 0;
    }
    p--;
    if (*p >= '5') {
        p--;
        while (p >= man && *p == '9') *p-- = '0';
        if (p < man) {
            p++;
            ir++;
        }
        (*p)++;
    } else {
        p--;
        while (p >= man && *p == '0') p--;
        if (p < man) {
            *sign = ' ';
            *decpt = 0;
            man[0] = '0';
            man[1] = 0;
            return 1;
        }
    }
    p[1] = 0;
    *decpt = ir;
    return 1;
}

// ---- decimal string -> double ----------------------------------------------------------------
enum { BIN_LIMBS = 48 };   // 10^21 * 2^70 / 10^347 needs ~1290 bits

typedef struct {
    int n;
    u32 limb[BIN_LIMBS];   // little endian, base 2^32
} binbig;

static void bin_mul(binbig* b, u32 m, u32 add) {
    u64 carry = add;
    for (int i = 0; i < b->n; i++) {
        u64 v = (u64)b->limb[i] * m + carry;
        b->limb[i] = (u32)v;
        carry = v >> 32;
    }
    if (carry) b->limb[b->n++] = (u32)carry;
}

static int bin_bits(const binbig* b) {
    if (!b->n) return 0;
    return (b->n - 1) * 32 + 32 - __builtin_clz(b->limb[b->n - 1]);
}

static void bin_trim(binbig* b) {
    while (b->n && !b->limb[b->n - 1]) b->n--;
}

static void bin_shl(binbig* b, int s) {
    int words = s / 32, bits = s % 32;
    if (!b->n) return;
    int n = b->n + words + 1;
    for (int i = n - 1; i >= 0; i--) {
        int src = i - words;
        u32 hi = src >= 0 && src < b->n ? b->limb[src] : 0;
        u32 lo = src - 1 >= 0 && src - 1 < b->n ? b->limb[src - 1] : 0;
        b->limb[i] = bits ? hi << bits | lo >> (32 - bits) : hi;
    }
    b->n = n;
    bin_trim(b);
}

static int bin_bit(const binbig* b, int i) {
    return i >= 0 && i / 32 < b->n ? (int)(b->limb[i / 32] >> (i % 32)) & 1 : 0;
}

static int bin_cmp(const binbig* a, const binbig* b) {
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->limb[i] != b->limb[i]) return a->limb[i] < b->limb[i] ? -1 : 1;
    return 0;
}

static void bin_sub(binbig* a, const binbig* b) {   // a -= b, a >= b
    s64 borrow = 0;
    for (int i = 0; i < a->n; i++) {
        s64 v = (s64)a->limb[i] - (i < b->n ? b->limb[i] : 0) - borrow;
        borrow = v < 0;
        a->limb[i] = (u32)v;
    }
    bin_trim(a);
}

// b * 2^exp2 (+ a nonzero remainder below it if sticky) as a double, rounded as
// LIBCMT's _ld12cvt (0x002025B1) rounds its 80-bit intermediate: to nearest, but an
// exact tie rounds toward zero (_RoundMan only rounds up when bits below the half
// are set); a subnormal is first rounded to 2^-1075 and then truncated to 2^-1074.
static double bin_to_double(const binbig* b, int exp2, int sticky, int neg) {
    dbits r;
    int bits = bin_bits(b);
    if (!bits) {
        r.u = (u64)neg << 63;
        return r.d;
    }
    u64 top = 0;                            // the top 64 bits, the rest in sticky
    for (int i = 0; i < 64; i++) top = top << 1 | (u64)bin_bit(b, bits - 1 - i);
    for (int i = 0; i < bits - 64 && !sticky; i++) sticky |= bin_bit(b, i);
    int e = exp2 + bits - 1;               // value = 1.xxx * 2^e
    if (e > 1023) {
        r.u = (u64)neg << 63 | 0x7FF0000000000000ull;
        return r.d;
    }
    if (e < -1022) {
        int s1 = 10 + (-1022 - e);         // bits below 2^-1075
        u64 t;
        if (s1 >= 64) {
            t = s1 == 64 && (sticky || (top << 1)) ? 1 : 0;
        } else {
            t = top >> s1;
            u64 rest = top & ((1ull << s1) - 1), half = 1ull << (s1 - 1);
            if (rest > half || (rest == half && sticky)) t++;
        }
        r.u = (u64)neg << 63 | t >> 1;      // reaching 2^52 gives the smallest normal
        return r.d;
    }
    u64 mant = top >> 11;
    u64 rest = top & 0x7FF;
    if (rest > 0x400 || (rest == 0x400 && sticky)) mant++;
    if (mant >> 53) {
        mant >>= 1;
        e++;
        if (e > 1023) {
            r.u = (u64)neg << 63 | 0x7FF0000000000000ull;
            return r.d;
        }
    }
    r.u = (u64)neg << 63 | (u64)(e + 1023) << 52 | (mant & 0x000FFFFFFFFFFFFFull);
    return r.d;
}

double pon_strtod(const char* s, const char** end) {
    enum { MAX_DIGITS = 21 };
    const char* p = s;
    int neg = 0;
    if (*p == '+' || *p == '-') neg = *p++ == '-';
    char dig[MAX_DIGITS];
    int nd = 0, any = 0;
    s32 exp10 = 0;              // value = 0.dig * 10^exp10 ... kept as integer digits below
    while (*p == '0') {
        p++;
        any = 1;
    }
    while (*p >= '0' && *p <= '9') {
        if (nd < MAX_DIGITS) dig[nd++] = *p;
        else exp10++;
        p++;
        any = 1;
    }
    if (*p == '.') {
        p++;
        if (!nd)
            while (*p == '0') {
                p++;
                exp10--;
                any = 1;
            }
        while (*p >= '0' && *p <= '9') {
            if (nd < MAX_DIGITS) {
                dig[nd++] = *p;
                exp10--;
            }
            p++;
            any = 1;
        }
    }
    if (!any) {
        if (end) *end = s;
        return 0.0;
    }
    if (*p == 'e' || *p == 'E' || *p == 'd' || *p == 'D') {
        const char* q = p + 1;
        int eneg = 0;
        if (*q == '+' || *q == '-') eneg = *q++ == '-';
        if (*q >= '0' && *q <= '9') {
            s32 x = 0;
            while (*q >= '0' && *q <= '9') {
                if (x < 100000) x = x * 10 + (*q - '0');
                q++;
            }
            exp10 += eneg ? -x : x;
            p = q;
        }
    }
    if (end) *end = p;
    while (nd && dig[nd - 1] == '0') {
        nd--;
        exp10++;
    }
    dbits r;
    if (!nd) {
        r.u = (u64)neg << 63;
        return r.d;
    }
    if (exp10 + nd > 311) {
        r.u = (u64)neg << 63 | 0x7FF0000000000000ull;
        return r.d;
    }
    if (exp10 + nd < -326) {
        r.u = (u64)neg << 63;
        return r.d;
    }
    static binbig num, den;
    num.n = 0;
    for (int i = 0; i < nd; i++) {
        if (!num.n) {
            num.limb[0] = (u32)(dig[i] - '0');
            num.n = num.limb[0] ? 1 : 0;
        } else {
            bin_mul(&num, 10, (u32)(dig[i] - '0'));
        }
    }
    if (exp10 >= 0) {
        for (s32 i = 0; i < exp10; i++) bin_mul(&num, 10, 0);
        return bin_to_double(&num, 0, 0, neg);
    }
    den.n = 1;
    den.limb[0] = 1;
    for (s32 i = 0; i < -exp10; i++) bin_mul(&den, 10, 0);
    // q = floor(num * 2^s / den) with at least 66 bits.
    int s2 = 66 + bin_bits(&den) - bin_bits(&num);
    if (s2 < 0) s2 = 0;
    bin_shl(&num, s2);
    int qbits = bin_bits(&num) - bin_bits(&den) + 1;
    static binbig q, shifted;
    q.n = 0;
    for (int i = 0; i < BIN_LIMBS; i++) q.limb[i] = 0;
    for (int i = qbits; i >= 0; i--) {
        shifted = den;
        bin_shl(&shifted, i);
        if (bin_cmp(&num, &shifted) >= 0) {
            bin_sub(&num, &shifted);
            q.limb[i / 32] |= 1u << (i % 32);
            if (q.n < i / 32 + 1) q.n = i / 32 + 1;
        }
    }
    return bin_to_double(&q, -s2, num.n != 0, neg);
}

// ---- atof (0x001FAA24) -----------------------------------------------------------------------
double PON_NAME(atof)(const char* s) {
    const u8* p = (const u8*)s;
    while (pon_ctype(*p) & CT_SPACE) p++;
    return pon_strtod((const char*)p, NULL);
}

double PON_NAME(strtod)(const char* s, char** end) {
    const u8* p = (const u8*)s;
    while (pon_ctype(*p) & CT_SPACE) p++;
    const char* e;
    double v = pon_strtod((const char*)p, &e);
    if (end) *end = (char*)(e == (const char*)p ? s : e);
    return v;
}
