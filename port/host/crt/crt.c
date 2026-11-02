// crt.c - the host side of the game core's C runtime (port/libc).
//
// port/libc runs inside the module; it forwards here what needs the host: the
// transcendental maths (the Mac's libm, where LIBCMT used the x87's fsin, fpatan,
// fyl2x...), per-thread C runtime data, log lines and fatal errors.
#include <math.h>
#include <stdlib.h>
#include <time.h>

#include "runtime.h"

// ---- diagnostics -------------------------------------------------------------------------
// An unrecoverable C runtime error (pure virtual call, uncaught C++ exception):
// LIBCMT ends the program with a message; so does the port, with a backtrace.
void w2c_pon_pon_abort(struct w2c_pon* ctx, u32 why) {
    (void)ctx;
    pon_fatal("libc: %s", why ? gstr(why) : "abort");
}

void w2c_pon_pon_log(struct w2c_pon* ctx, u32 text) {
    (void)ctx;
    pon_log("libc", "%s", text ? gstr(text) : "(null)");
}

// ---- per-thread data (LIBCMT's _getptd) ----------------------------------------------------
// struct pon_ptd in port/libc/pon_libc.h: holdrand (rand's seed, 1 in a new thread),
// strtok's position. Allocated in guest memory on the thread's first use; guest
// threads run on their own host threads, so a host thread-local identifies them.
enum { PTD_SIZE = 16 };
static _Thread_local u32 t_ptd;

u32 w2c_pon_pon_crt_ptd(struct w2c_pon* ctx) {
    (void)ctx;
    if (!t_ptd) {
        t_ptd = pon_heap_alloc(PTD_SIZE, 4);
        if (!t_ptd) pon_fatal("libc: no guest memory for the C runtime's thread data");
        memset(gptr(t_ptd), 0, PTD_SIZE);
        wr32(t_ptd, 1);
    }
    return t_ptd;
}

// ---- maths ---------------------------------------------------------------------------------
f64 w2c_pon_pon_crt_sin(struct w2c_pon* ctx, f64 x) { (void)ctx; return sin(x); }
f64 w2c_pon_pon_crt_cos(struct w2c_pon* ctx, f64 x) { (void)ctx; return cos(x); }
f64 w2c_pon_pon_crt_tan(struct w2c_pon* ctx, f64 x) { (void)ctx; return tan(x); }
f64 w2c_pon_pon_crt_acos(struct w2c_pon* ctx, f64 x) { (void)ctx; return acos(x); }
f64 w2c_pon_pon_crt_atan(struct w2c_pon* ctx, f64 x) { (void)ctx; return atan(x); }
f64 w2c_pon_pon_crt_atan2(struct w2c_pon* ctx, f64 y, f64 x) { (void)ctx; return atan2(y, x); }
f64 w2c_pon_pon_crt_pow(struct w2c_pon* ctx, f64 x, f64 y) { (void)ctx; return pow(x, y); }
f64 w2c_pon_pon_crt_log(struct w2c_pon* ctx, f64 x) { (void)ctx; return log(x); }
f64 w2c_pon_pon_crt_log10(struct w2c_pon* ctx, f64 x) { (void)ctx; return log10(x); }
f64 w2c_pon_pon_crt_fmod(struct w2c_pon* ctx, f64 x, f64 y) { (void)ctx; return fmod(x, y); }

// time(): the Mac's clock, as a 32-bit time_t (port/libc/time.c).
u32 w2c_pon_pon_crt_time(struct w2c_pon* ctx) {
    (void)ctx;
    return (u32)(s32)time(NULL);   // wasm2c declares i32 results as u32
}
