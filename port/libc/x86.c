// x86.c - the SSE intrinsics the reconstruction uses, for the wasm32 game core.
// tools/port/PonPort.cpp renames each `llvm.x86.NAME` call to `pon_x86_NAME`.
// Semantics follow the instructions (operand order, NaN handling).
#include "pon_libc.h"

typedef float f32x4 __attribute__((vector_size(16)));

// rsqrtss: an approximation on the CPU (12 bits); exact here.
f32x4 pon_x86_sse_rsqrt_ss(f32x4 v) {
    v[0] = 1.0f / __builtin_sqrtf(v[0]);
    return v;
}

// maxps/minps: per lane `a > b ? a : b` (`a < b ? a : b`); the second operand
// when either is NaN or both are zero.
f32x4 pon_x86_sse_max_ps(f32x4 a, f32x4 b) {
    f32x4 r;
    for (int i = 0; i < 4; i++) r[i] = a[i] > b[i] ? a[i] : b[i];
    return r;
}

f32x4 pon_x86_sse_min_ps(f32x4 a, f32x4 b) {
    f32x4 r;
    for (int i = 0; i < 4; i++) r[i] = a[i] < b[i] ? a[i] : b[i];
    return r;
}

int pon_x86_sse_movmsk_ps(f32x4 a) {
    int r = 0;
    for (int i = 0; i < 4; i++) {
        unsigned bits;
        __builtin_memcpy(&bits, &((float*)&a)[i], 4);
        r |= (int)(bits >> 31) << i;
    }
    return r;
}

// rdtsc: the Xbox CPU's 733.33 MHz cycle counter, from the host clock.
PON_IMPORT(pon_rdtsc) unsigned long long host_rdtsc(void);
unsigned long long pon_x86_rdtsc(void) { return host_rdtsc(); }
