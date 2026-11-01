// time.c - LIBCMT's time(): seconds since 1970 (UTC) as MSVC 7.1's 32-bit time_t.
// Havok's licence-key check calls it (docs/findings/block_204500_scope.md).
#include "pon_libc.h"

PON_IMPORT(pon_crt_time) s32 host_time(void);

s32 PON_NAME(time)(s32* out) {
    s32 t = host_time();
    if (out) *out = t;
    return t;
}
