// core.c - the module instance, calls into guest code, traps, logging, names.
#include <execinfo.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "runtime.h"
#include "wasm-rt-impl.h"

uint8_t* pon_mem;
w2c_game pon_game;
struct w2c_pon pon_ctx;
_Thread_local u32 pon_guest_sp;

// wasm-rt-impl.c leaves the trap jump buffer to the embedder when it is built
// with WASM_RT_TRAP_HANDLER (tools/build_port.py).
WASM_RT_THREAD_LOCAL wasm_rt_jmp_buf g_wasm_rt_jmp_buf;
static wasm_rt_memory_t g_memory;
static wasm_rt_funcref_table_t* g_table;

wasm_rt_memory_t* w2c_env_memory(struct w2c_env* env) {
    (void)env;
    return &g_memory;
}

// ---- logging ---------------------------------------------------------------------------
static FILE* g_logfile;
static pthread_mutex_t g_log_lock = PTHREAD_MUTEX_INITIALIZER;
static u64 g_t0;

void pon_vlog(const char* sys, const char* fmt, va_list ap) {
    char line[2048];
    vsnprintf(line, sizeof line, fmt, ap);
    if (!g_t0) g_t0 = pon_ticks_us();   // lines before pon_module_init: time from the first line
    double t = (pon_ticks_us() - g_t0) / 1e6;
    pthread_mutex_lock(&g_log_lock);
    fprintf(stderr, "[%9.3f %-6s] %s\n", t, sys, line);
    if (!g_logfile && pon_data_dir()) {
        char path[1024];
        snprintf(path, sizeof path, "%s/pon.log", pon_data_dir());
        g_logfile = fopen(path, "w");
    }
    if (g_logfile) {
        fprintf(g_logfile, "[%9.3f %-6s] %s\n", t, sys, line);
        fflush(g_logfile);
    }
    pthread_mutex_unlock(&g_log_lock);
    pon_script_on_log(line);
}

void pon_log(const char* sys, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    pon_vlog(sys, fmt, ap);
    va_end(ap);
}

// A small set of keys already logged (open addressing on the string hash).
#define ONCE_SLOTS 8192
static u64 g_once[ONCE_SLOTS];

static bool once(const char* key) {
    u64 h = 1469598103934665603ull;
    for (const char* p = key; *p; p++) h = (h ^ (u8)*p) * 1099511628211ull;
    if (!h) h = 1;
    pthread_mutex_lock(&g_log_lock);
    bool first = false;
    for (u32 i = 0; i < ONCE_SLOTS; i++) {
        u64* s = &g_once[(h + i) % ONCE_SLOTS];
        if (*s == h) break;
        if (!*s) {
            *s = h;
            first = true;
            break;
        }
    }
    pthread_mutex_unlock(&g_log_lock);
    return first;
}

void pon_log_once(const char* key, const char* fmt, ...) {
    if (!once(key)) return;
    va_list ap;
    va_start(ap, fmt);
    pon_vlog("once", fmt, ap);
    va_end(ap);
}

static void backtrace_log(void) {
    void* frames[48];
    int n = backtrace(frames, 48);
    char** syms = backtrace_symbols(frames, n);
    for (int i = 1; i < n && syms; i++) pon_log("bt", "%s", syms[i]);
    free(syms);
}

_Noreturn void pon_fatal(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    pon_vlog("FATAL", fmt, ap);
    va_end(ap);
    backtrace_log();
    exit(1);
}

u64 pon_ticks_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64)ts.tv_sec * 1000000u + (u64)ts.tv_nsec / 1000u;
}

// ---- names --------------------------------------------------------------------------------
typedef struct {
    u32 addr;
    char* name;
} NameRow;
static NameRow* g_names;
static size_t g_nnames;

static int name_cmp(const void* a, const void* b) {
    u32 x = ((const NameRow*)a)->addr, y = ((const NameRow*)b)->addr;
    return x < y ? -1 : x > y;
}

void pon_names_load(const char* path) {
    FILE* f = fopen(path, "r");
    if (!f) return;
    size_t cap = 16384;
    g_names = malloc(cap * sizeof *g_names);
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        char* tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        char* end = strpbrk(tab + 1, "\t\n");
        if (end) *end = 0;
        if (g_nnames == cap) g_names = realloc(g_names, (cap *= 2) * sizeof *g_names);
        g_names[g_nnames].addr = (u32)strtoul(line, NULL, 16);
        g_names[g_nnames].name = strdup(tab + 1);
        g_nnames++;
    }
    fclose(f);
    qsort(g_names, g_nnames, sizeof *g_names, name_cmp);
}

const char* pon_name(u32 addr) {
    size_t lo = 0, hi = g_nnames;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (g_names[mid].addr < addr) lo = mid + 1;
        else hi = mid;
    }
    return lo < g_nnames && g_names[lo].addr == addr ? g_names[lo].name : "?";
}

// ---- the module --------------------------------------------------------------------------
void pon_module_init(void) {
    if (!g_t0) g_t0 = pon_ticks_us();
    wasm_rt_init();
    wasm_rt_allocate_memory(&g_memory, 65536, 65536, false, WASM_DEFAULT_PAGE_SIZE);   // all 4 GB, committed lazily
    pon_mem = g_memory.data;
    wasm2c_game_instantiate(&pon_game, NULL, &pon_ctx);
    g_table = w2c_game_0x5F_indirect_function_table(&pon_game);
    pon_log("core", "module ready: memory %llu MB reserved, table %u entries, main shadow stack at 0x%08X",
            (unsigned long long)(g_memory.size >> 20), g_table->size, pon_guest_sp);
}

const wasm_rt_funcref_t* pon_func(u32 addr) {
    if (addr < g_table->size && g_table->data[addr].func) return &g_table->data[addr];
    char key[64];
    snprintf(key, sizeof key, "nofunc:%08X", addr);
    pon_log_once(key, "no function at 0x%08X (%s) in the module", addr, pon_name(addr));
    return NULL;
}

u32 pon_call0(u32 addr) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    return f ? ((u32(*)(void*))f->func)(f->module_instance) : 0;
}
u32 pon_call1(u32 addr, u32 a) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    return f ? ((u32(*)(void*, u32))f->func)(f->module_instance, a) : 0;
}
u32 pon_call2(u32 addr, u32 a, u32 b) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    return f ? ((u32(*)(void*, u32, u32))f->func)(f->module_instance, a, b) : 0;
}
u32 pon_call3(u32 addr, u32 a, u32 b, u32 c) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    return f ? ((u32(*)(void*, u32, u32, u32))f->func)(f->module_instance, a, b, c) : 0;
}
void pon_callv0(u32 addr) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    if (f) ((void (*)(void*))f->func)(f->module_instance);
}
void pon_callv1(u32 addr, u32 a) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    if (f) ((void (*)(void*, u32))f->func)(f->module_instance, a);
}
void pon_callv2(u32 addr, u32 a, u32 b) {
    const wasm_rt_funcref_t* f = pon_func(addr);
    if (f) ((void (*)(void*, u32, u32))f->func)(f->module_instance, a, b);
}

// Splits "(i32,f32)->f64" into parameter types and the result type ("" for none).
static int split_sig(const char* sig, char params[16][4], char ret[4]) {
    int n = 0;
    const char* p = strchr(sig, '(');
    ret[0] = 0;
    if (!p) return 0;
    p++;
    while (*p && *p != ')' && n < 16) {
        int k = 0;
        while (*p && *p != ',' && *p != ')' && k < 3) params[n][k++] = *p++;
        params[n][k] = 0;
        if (k) n++;
        while (*p && *p != ',' && *p != ')') p++;
        if (*p == ',') p++;
    }
    const char* r = strstr(sig, "->");
    if (r && r[2] != '(') snprintf(ret, 4, "%.3s", r + 2);
    return n;
}

// True when the caller's and the callee's types disagree about a float (see below).
static bool float_mismatch(const char* want, const char* have) {
    char pw[16][4], ph[16][4], rw[4], rh[4];
    int nw = split_sig(want, pw, rw), nh = split_sig(have, ph, rh);
    for (int i = 0; i < nw && i < nh; i++)
        if (strcmp(pw[i], ph[i]) && (pw[i][0] == 'f' || ph[i][0] == 'f')) return true;
    if (rw[0] && strcmp(rw, rh) && (rw[0] == 'f' || rh[0] == 'f')) return true;
    return false;
}

// An indirect call the module's type check rejected (tools/build_port.py routes
// wasm2c's slow path here). A missing function traps; a signature mismatch is
// logged once per target and the call goes ahead, as it did on x86 (extra
// arguments are ignored; arm64 passes them all in registers).
bool pon_call_indirect_miss(const wasm_rt_funcref_table_t* table, wasm_rt_func_type_t expected, u32 index) {
    char key[64];
    if (index >= table->size || !table->data[index].func) {
        pon_log("trap", "indirect call to 0x%08X (%s): no function there", index, pon_name(index));
        backtrace_log();
        wasm_rt_trap(WASM_RT_TRAP_CALL_INDIRECT);
        return false;
    }
    // Integer-only mismatches (extra or missing i32 arguments, an ignored i32
    // result) behave as on x86. A float the other side types differently in the
    // same argument position (f32 vs f64, int vs float), or a float result read
    // with another type, gives wrong values on arm64 (floats travel in their own
    // registers; x86 had them in stack slots and ST0): logged with a backtrace.
    // Logged once per target and caller type.
    const char* want = pon_func_type_name(expected);
    const char* have = pon_func_type_name(table->data[index].func_type);
    snprintf(key, sizeof key, "sig:%08X:%p", index, (const void*)expected);
    if (once(key)) {
        bool floats = float_mismatch(want, have);
        pon_log("once", "indirect call to 0x%08X (%s) as %s, defined as %s%s; called anyway", index, pon_name(index),
                want, have, floats ? " [FLOAT MISMATCH: wrong values on arm64]" : "");
        if (floats) backtrace_log();
    }
    return true;
}

// wasm_rt_trap's hook (wasm-rt-impl.c is compiled with
// -DWASM_RT_TRAP_HANDLER=pon_trap_handler): report where, then unwind to pon_guard.
_Noreturn void pon_trap_handler(wasm_rt_trap_t code) {
    pon_log("trap", "wasm trap: %s", wasm_rt_strerror(code));
    backtrace_log();
    WASM_RT_LONGJMP(g_wasm_rt_jmp_buf, code);
    abort();
}

bool pon_guard(void (*fn)(void*), void* arg, const char* what) {
    wasm_rt_jmp_buf saved = g_wasm_rt_jmp_buf;
    int code = WASM_RT_SETJMP(g_wasm_rt_jmp_buf);   // (wasm_rt_impl_try needs the exception runtime)
    if (code == 0) {
        fn(arg);
        g_wasm_rt_jmp_buf = saved;
        return true;
    }
    g_wasm_rt_jmp_buf = saved;
    pon_log("trap", "%s stopped by a trap (%s)", what, wasm_rt_strerror((wasm_rt_trap_t)code));
    return false;
}
