// stdlib.c - LIBCMT's conversions, rand, qsort and atexit.
#include "pon_libc.h"

int PON_NAME(abs)(int x) { return x < 0 ? -x : x; }

// atol (0x001FC4C7): white space (LIBCMT's isspace for 0..255), one sign, decimal
// digits; no overflow check (the value wraps).
long PON_NAME(atol)(const char* s) {
    const u8* p = (const u8*)s;
    while (pon_ctype(*p) & CT_SPACE) p++;
    u32 c = *p++;
    u32 sign = c;
    if (c == '-' || c == '+') c = *p++;
    u32 total = 0;
    while (c >= '0' && c <= '9') {
        total = total * 10 + (c - '0');
        c = *p++;
    }
    return (long)(sign == '-' ? 0u - total : total);
}
int PON_NAME(atoi)(const char* s) { return (int)PON_NAME(atol)(s); }
// The reconstruction's name for the jump thunk to atol (0x001FC51F).
long PON_NAME(Atol_001FC51F)(const char* s) { return PON_NAME(atol)(s); }

// strtoxl (0x001FC2F0), LIBCMT's strtol/strtoul: white space, a sign, base 0
// (0x / 0 prefixes) or 2..36; on overflow LONG_MAX / LONG_MIN (ULONG_MAX); with
// no digits *end = the start of the string (also after a bare "0x").
enum { SX_UNSIGNED = 1, SX_NEG = 2, SX_OVERFLOW = 4, SX_READDIGIT = 8 };
static u32 strtoxl(const char* nptr, char** endptr, int ibase, int flags) {
    const u8* p = (const u8*)nptr;
    u32 number = 0;
    u8 c = *p++;
    while (pon_ctype(c) & CT_SPACE) c = *p++;
    if (c == '-') {
        flags |= SX_NEG;
        c = *p++;
    } else if (c == '+') {
        c = *p++;
    }
    if (ibase < 0 || ibase == 1 || ibase > 36) {
        if (endptr) *endptr = (char*)nptr;
        return 0;
    }
    u32 base = (u32)ibase;
    if (base == 0) {
        if (c != '0') base = 10;
        else if (*p == 'x' || *p == 'X') base = 16;
        else base = 8;
    }
    if (base == 16 && c == '0' && (*p == 'x' || *p == 'X')) {
        p++;
        c = *p++;
    }
    u32 maxval = 0xFFFFFFFFu / base;
    u32 maxdigit = 0xFFFFFFFFu % base;
    for (;;) {
        unsigned t = pon_ctype(c);
        u32 digit;
        if (t & CT_DIGIT) digit = (u32)(c - '0');
        else if (t & CT_ALPHA) digit = (u32)((c >= 'a' && c <= 'z' ? c - 0x20 : c) - 'A' + 10);
        else break;
        if (digit >= base) break;
        flags |= SX_READDIGIT;
        if (number < maxval || (number == maxval && digit <= maxdigit))
            number = number * base + digit;
        else
            flags |= SX_OVERFLOW;
        c = *p++;
    }
    p--;
    if (!(flags & SX_READDIGIT)) {
        if (endptr) p = (const u8*)nptr;
        number = 0;
    } else if ((flags & SX_OVERFLOW) ||
               (!(flags & SX_UNSIGNED) &&
                (((flags & SX_NEG) && number > 0x80000000u) || (!(flags & SX_NEG) && number > 0x7FFFFFFFu)))) {
        if (flags & SX_UNSIGNED) number = 0xFFFFFFFFu;
        else number = (flags & SX_NEG) ? 0x80000000u : 0x7FFFFFFFu;
    }
    if (endptr) *endptr = (char*)p;
    if (flags & SX_NEG) number = 0u - number;
    return number;
}

long PON_NAME(strtol)(const char* s, char** end, int base) { return (long)strtoxl(s, end, base, 0); }
unsigned long PON_NAME(strtoul)(const char* s, char** end, int base) { return strtoxl(s, end, base, SX_UNSIGNED); }

// rand/srand: LIBCMT's per-thread linear congruential generator.
int PON_NAME(rand)(void) {
    struct pon_ptd* ptd = host_ptd();
    ptd->holdrand = ptd->holdrand * 214013u + 2531011u;
    return (int)((ptd->holdrand >> 16) & 0x7FFF);
}

void PON_NAME(srand)(unsigned seed) { host_ptd()->holdrand = seed; }

// atexit: the game never returns from main; nothing registered would run.
int PON_NAME(atexit)(void (*fn)(void)) {
    (void)fn;
    return 0;
}

void* PON_NAME(calloc)(size_t n, size_t size) {
    size_t total = n * size;
    void* p = PON_NAME(malloc)(total);
    if (p) PON_NAME(memset)(p, 0, total);
    return p;
}

// ---- qsort (0x001FADC0) ----------------------------------------------------------------------
// LIBCMT's quicksort exactly (median of three, insertion by selection below 9
// elements, an explicit stack of 30): the order of equal elements and the
// sequence of comparisons are the original's.
typedef int (*qsort_cmp)(const void*, const void*);

static void qswap(char* a, char* b, size_t width) {
    if (a != b)
        while (width--) {
            char t = *a;
            *a++ = *b;
            *b++ = t;
        }
}

static void shortsort(char* lo, char* hi, size_t width, qsort_cmp comp) {
    while (hi > lo) {
        char* max = lo;
        for (char* p = lo + width; p <= hi; p += width)
            if (comp(p, max) > 0) max = p;
        qswap(max, hi, width);
        hi -= width;
    }
}

void PON_NAME(qsort)(void* base, size_t num, size_t width, qsort_cmp comp) {
    enum { CUTOFF = 8, STKSIZ = 30 };
    char *lostk[STKSIZ], *histk[STKSIZ];
    int stkptr = 0;
    if (num < 2 || width == 0) return;
    char* lo = base;
    char* hi = (char*)base + width * (num - 1);
recurse:;
    size_t size = (size_t)(hi - lo) / width + 1;
    if (size <= CUTOFF) {
        shortsort(lo, hi, width, comp);
    } else {
        char* mid = lo + (size / 2) * width;
        if (comp(lo, mid) > 0) qswap(lo, mid, width);
        if (comp(lo, hi) > 0) qswap(lo, hi, width);
        if (comp(mid, hi) > 0) qswap(mid, hi, width);
        char* loguy = lo;
        char* higuy = hi;
        for (;;) {
            if (mid > loguy) {
                do {
                    loguy += width;
                } while (loguy < mid && comp(loguy, mid) <= 0);
            }
            if (mid <= loguy) {
                do {
                    loguy += width;
                } while (loguy <= hi && comp(loguy, mid) <= 0);
            }
            do {
                higuy -= width;
            } while (higuy > mid && comp(higuy, mid) > 0);
            if (higuy < loguy) break;
            qswap(loguy, higuy, width);
            if (mid == higuy) mid = loguy;
        }
        higuy += width;
        if (mid < higuy) {
            do {
                higuy -= width;
            } while (higuy > mid && comp(higuy, mid) == 0);
        }
        if (mid >= higuy) {
            do {
                higuy -= width;
            } while (higuy > lo && comp(higuy, mid) == 0);
        }
        if (higuy - lo >= hi - loguy) {
            if (lo < higuy) {
                lostk[stkptr] = lo;
                histk[stkptr] = higuy;
                ++stkptr;
            }
            if (loguy < hi) {
                lo = loguy;
                goto recurse;
            }
        } else {
            if (loguy < hi) {
                lostk[stkptr] = loguy;
                histk[stkptr] = hi;
                ++stkptr;
            }
            if (lo < higuy) {
                hi = higuy;
                goto recurse;
            }
        }
    }
    --stkptr;
    if (stkptr >= 0) {
        lo = lostk[stkptr];
        hi = histk[stkptr];
        goto recurse;
    }
}
