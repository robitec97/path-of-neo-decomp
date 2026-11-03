// math.c - LIBCMT's maths functions.
//
// The reconstruction declares the functions LIBCMT returns on the x87 stack as
// returning `x87` (long double), which is double in the port. sqrt, fabs and
// floor are wasm instructions; the transcendental functions are computed by the
// host's libm (port/host/crt/crt.c) - correctly rounded or within an ulp, where
// LIBCMT used the x87 instructions (fsin, fpatan, fyl2x, ...). Domain errors give
// NaN as there (LIBCMT also sets errno and calls _matherr, which the game does
// not replace).
//
// Several names are the same original function, declared by different files of
// the reconstruction (`Crt_sin_001FA0A4`, `Level_Sin_001FA0A4`); each is defined.
#include "pon_libc.h"

PON_IMPORT(pon_crt_sin) double host_sin(double x);
PON_IMPORT(pon_crt_cos) double host_cos(double x);
PON_IMPORT(pon_crt_tan) double host_tan(double x);
PON_IMPORT(pon_crt_acos) double host_acos(double x);
PON_IMPORT(pon_crt_atan) double host_atan(double x);
PON_IMPORT(pon_crt_atan2) double host_atan2(double y, double x);
PON_IMPORT(pon_crt_pow) double host_pow(double x, double y);
PON_IMPORT(pon_crt_log) double host_log_(double x);
PON_IMPORT(pon_crt_log10) double host_log10(double x);
PON_IMPORT(pon_crt_fmod) double host_fmod(double x, double y);

#define FN1(name, expr) \
    double PON_NAME(name)(double x) { return expr; }
#define FN2(name, expr) \
    double PON_NAME(name)(double x, double y) { return expr; }

// sqrt (0x001F91A8)
FN1(sqrt, __builtin_sqrt(x))
FN1(Crt_sqrt_001F91A8, __builtin_sqrt(x))
float PON_NAME(sqrtf)(float x) { return __builtin_sqrtf(x); }
// fabs (0x001F9F1B), floor (0x001FBBAF)
FN1(fabs, __builtin_fabs(x))
FN1(floor, __builtin_floor(x))
FN1(ceil, __builtin_ceil(x))
// sin (0x001FA0A4), cos (0x001F9FF4), tan (0x001FA8D8)
FN1(sin, host_sin(x))
FN1(Crt_sin_001FA0A4, host_sin(x))
FN1(Level_Sin_001FA0A4, host_sin(x))
FN1(cos, host_cos(x))
FN1(Crt_cos_001F9FF4, host_cos(x))
FN1(tan, host_tan(x))
FN1(Crt_tan_001FA8D8, host_tan(x))
// acos (0x001F9E64) and its x87-argument twin _CIacos (0x001F9E50)
FN1(acos, host_acos(x))
FN1(Crt_Acos_001F9E64, host_acos(x))
FN1(Ms_CIacos_001F9E64, host_acos(x))
// asin (0x001FA764, long taken for acos: docs/findings/port_replay.md) as LIBCMT
// computes it for |x| < 1: fpatan(x, sqrt((1 + x)(1 - x))); +-1 gives +-pi/2, |x| > 1 NaN.
static double crt_asin(double x) { return host_atan2(x, __builtin_sqrt((1.0 + x) * (1.0 - x))); }
FN1(asin, crt_asin(x))
FN1(Crt_asin_001FA764, crt_asin(x))
// atan (0x001FA81C), atan2 (0x001F9FCC)
FN1(atan, host_atan(x))
FN1(Crt_atan_001FA81C, host_atan(x))
FN1(Render_atan_001FA81C, host_atan(x))
FN2(atan2, host_atan2(x, y))
FN2(Ms_atan2_001F9FCC, host_atan2(x, y))
// pow (0x001FAABC), log (0x001FB1E0), log10 (0x001FB2BC), fmod (0x001FACD4)
FN2(pow, host_pow(x, y))
FN2(Crt_pow_001FAABC, host_pow(x, y))
FN1(log, host_log_(x))
FN1(CRT_Log_001FB1E0, host_log_(x))
FN1(log10, host_log10(x))
FN1(CRT_Log10_001FB2BC, host_log10(x))
FN2(fmod, host_fmod(x, y))
