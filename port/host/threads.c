// threads.c - guest threads, the guest lock, handles, events, critical sections, time.
//
// The game was written for the Xbox's single CPU. Guest threads run on host
// threads but hold one guest lock while they run guest code, so only one runs
// at a time; a thread gives the lock up whenever it blocks (Sleep, waits, a
// contended critical section, file reads, the frame swap). This keeps the
// original's memory-ordering assumptions (one core, x86) on a multi-core arm64.
#include <pthread.h>
#include <stdatomic.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "os/os.h"
#include "runtime.h"
#include "threads.h"

// ---- the guest lock ------------------------------------------------------------------
static pthread_mutex_t g_gil = PTHREAD_MUTEX_INITIALIZER;
static _Thread_local int t_gil_depth;   // >0 while this thread holds the lock

// Preemption (tools/port/PonPort.cpp insertPreemptPoints): the Xbox scheduler preempts a
// thread that spins waiting for another guest thread; here only the lock holder runs guest
// code, so such a spin would never end. Every loop back-edge of the game code reads the
// word at PREEMPT_FLAG; a watchdog sets it when a thread has waited for the guest lock
// while the holder kept it longer than a quantum (PON_PREEMPT_MS, default 20; PON_PREEMPT=0:
// off), and the holder's next back-edge calls pon.Preempt, which hands the lock over.
// Threads that block give the lock up as before; this only ends long runs without a block.
#define PREEMPT_FLAG 0x004AF000u   // guest memory between the XBE (ends 0x004AA760) and the module data
static _Atomic int g_gil_waiters;
static _Atomic u64 g_gil_since;      // when the holder took the lock
static _Atomic u32 g_gil_gen;        // acquisitions so far
static _Atomic u32 g_preempt_count;
static u64 g_preempt_quantum_us = 20000;
static pthread_once_t g_watchdog_once = PTHREAD_ONCE_INIT;

static void* preempt_watchdog(void* arg) {
    (void)arg;
    for (;;) {
        usleep(2000);
        if (atomic_load(&g_gil_waiters) > 0 && pon_ticks_us() - atomic_load(&g_gil_since) > g_preempt_quantum_us &&
            rd32(PREEMPT_FLAG) == 0)
            wr32(PREEMPT_FLAG, 1);
    }
    return NULL;
}

static void start_watchdog(void) {
    const char* e = getenv("PON_PREEMPT");
    if (e && !strcmp(e, "0")) {
        pon_log("threads", "PON_PREEMPT=0: no preemption of guest threads");
        return;
    }
    const char* q = getenv("PON_PREEMPT_MS");
    if (q && atoi(q) > 0) g_preempt_quantum_us = (u64)atoi(q) * 1000u;
    pthread_t th;
    pthread_create(&th, NULL, preempt_watchdog, NULL);
    pthread_detach(th);
}

static void gil_take(void) {
    if (pthread_mutex_trylock(&g_gil) != 0) {
        pthread_once(&g_watchdog_once, start_watchdog);
        atomic_fetch_add(&g_gil_waiters, 1);
        pthread_mutex_lock(&g_gil);
        atomic_fetch_sub(&g_gil_waiters, 1);
    }
    atomic_store(&g_gil_since, pon_ticks_us());
    atomic_fetch_add(&g_gil_gen, 1);
}

// pon.Preempt: a loop back-edge of the game code saw PREEMPT_FLAG set.
void w2c_pon_Preempt(struct w2c_pon* ctx) {
    (void)ctx;
    if (t_gil_depth == 0) return;   // a host thread running guest code without the lock (vertical blank)
    wr32(PREEMPT_FLAG, 0);
    if (atomic_load(&g_gil_waiters) == 0) return;
    u32 gen = atomic_load(&g_gil_gen);
    u64 held = pon_ticks_us() - atomic_load(&g_gil_since);
    int d = pon_block_begin();
    // let a waiter take the lock (pthread mutexes are not fair): until one did, or 2 ms
    u64 t0 = pon_ticks_us();
    while (atomic_load(&g_gil_gen) == gen && atomic_load(&g_gil_waiters) > 0 && pon_ticks_us() - t0 < 2000)
        sched_yield();
    pon_block_end(d);
    u32 n = atomic_fetch_add(&g_preempt_count, 1) + 1;
    if (n <= 3 || n % 1000 == 0)
        pon_log("threads", "preempted a guest thread that held the lock %.1f ms (%u so far)", held / 1000.0, n);
}

void pon_lock_guest(void) {
    if (t_gil_depth++ == 0) gil_take();
}

void pon_unlock_guest(void) {
    if (--t_gil_depth == 0) {
        pon_gl_on_block();   // Linux, Windows: the GL context goes with the guest lock (os/os.h)
        pthread_mutex_unlock(&g_gil);
    }
}

// Gives the lock up completely around a blocking host call; returns the depth to restore.
int pon_block_begin(void) {
    int d = t_gil_depth;
    if (d) {
        pon_gl_on_block();   // Linux, Windows: the GL context goes with the guest lock (os/os.h)
        t_gil_depth = 0;
        pthread_mutex_unlock(&g_gil);
    }
    return d;
}

void pon_block_end(int depth) {
    if (depth) {
        gil_take();
        t_gil_depth = depth;
    }
}

void pon_yield(void) {
    int d = pon_block_begin();
    sched_yield();
    pon_block_end(d);
}

// ---- handles -------------------------------------------------------------------------
// Guest handle values: 0x1000 + 4 * index (never 0 or INVALID_HANDLE_VALUE).
#define MAX_HANDLES 4096
static struct {
    int type;
    void* obj;
} g_handles[MAX_HANDLES];
static pthread_mutex_t g_handle_lock = PTHREAD_MUTEX_INITIALIZER;

u32 pon_handle_new(int type, void* obj) {
    pthread_mutex_lock(&g_handle_lock);
    for (u32 i = 1; i < MAX_HANDLES; i++)
        if (!g_handles[i].type) {
            g_handles[i].type = type;
            g_handles[i].obj = obj;
            pthread_mutex_unlock(&g_handle_lock);
            return 0x1000 + 4 * i;
        }
    pthread_mutex_unlock(&g_handle_lock);
    pon_fatal("out of guest handles");
}

static int handle_index(u32 h) {
    if (h < 0x1000 || (h & 3)) return -1;
    u32 i = (h - 0x1000) / 4;
    return i < MAX_HANDLES ? (int)i : -1;
}

void* pon_handle_get(u32 h, int type) {
    int i = handle_index(h);
    if (i < 0) return NULL;
    return g_handles[i].type == type ? g_handles[i].obj : NULL;
}

int pon_handle_type(u32 h) {
    int i = handle_index(h);
    return i < 0 ? PON_H_NONE : g_handles[i].type;
}

void pon_handle_close(u32 h) {
    int i = handle_index(h);
    if (i < 0) return;
    pthread_mutex_lock(&g_handle_lock);
    g_handles[i].type = PON_H_NONE;
    g_handles[i].obj = NULL;
    pthread_mutex_unlock(&g_handle_lock);
}

// ---- waitable objects (events, threads) --------------------------------------------------
typedef struct {
    pthread_mutex_t m;
    pthread_cond_t c;
    bool signaled, manual;
    u32 exit_code;
} Waitable;

static Waitable* waitable_new(bool manual, bool signaled) {
    Waitable* w = calloc(1, sizeof *w);
    pthread_mutex_init(&w->m, NULL);
    pthread_cond_init(&w->c, NULL);
    w->manual = manual;
    w->signaled = signaled;
    return w;
}

static void waitable_set(Waitable* w) {
    pthread_mutex_lock(&w->m);
    w->signaled = true;
    pthread_cond_broadcast(&w->c);
    pthread_mutex_unlock(&w->m);
}

#define WAIT_OBJECT_0 0u
#define WAIT_TIMEOUT 0x102u
#define WAIT_FAILED 0xFFFFFFFFu
#define INFINITE 0xFFFFFFFFu

static u32 waitable_wait(Waitable* w, u32 ms) {
    int d = pon_block_begin();
    bool main_thread = pon_is_main_thread();
    u64 deadline = ms == INFINITE ? 0 : pon_ticks_us() + (u64)ms * 1000u;
    u32 r = WAIT_OBJECT_0;
    pthread_mutex_lock(&w->m);
    while (!w->signaled) {
        // The main thread wakes every 16 ms to pump window events (no beachball
        // while it waits for a loader thread).
        u64 now = pon_ticks_us();
        if (deadline && now >= deadline) {
            r = WAIT_TIMEOUT;
            break;
        }
        u64 slice = main_thread ? 16000u : (deadline ? deadline - now : 1000000u);
        if (deadline && now + slice > deadline) slice = deadline - now;
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        u64 ns = (u64)ts.tv_nsec + slice * 1000u;
        ts.tv_sec += (time_t)(ns / 1000000000u);
        ts.tv_nsec = (long)(ns % 1000000000u);
        pthread_cond_timedwait(&w->c, &w->m, &ts);
        if (main_thread && !w->signaled) {
            pthread_mutex_unlock(&w->m);
            pon_pump_events();
            pthread_mutex_lock(&w->m);
        }
    }
    if (r == WAIT_OBJECT_0 && !w->manual) w->signaled = false;
    pthread_mutex_unlock(&w->m);
    pon_block_end(d);
    return r;
}

static _Thread_local u32 t_last_error;
u32 w2c_pon_GetLastError(struct w2c_pon* ctx) {
    (void)ctx;
    return t_last_error;
}
void pon_set_last_error(u32 e) { t_last_error = e; }

// Named events: a second CreateEventA with the same name returns the same event
// with last error ERROR_ALREADY_EXISTS (183), as XAPI does; otherwise the last
// error is cleared (XBFile_StartAsyncLoad tests it right after the call).
#define ERROR_ALREADY_EXISTS 183u
static struct {
    char name[64];
    Waitable* w;
} g_named[64];
static pthread_mutex_t g_named_lock = PTHREAD_MUTEX_INITIALIZER;

u32 w2c_pon_CreateEventA(struct w2c_pon* ctx, u32 security, u32 manual, u32 initial, u32 name) {
    (void)ctx;
    (void)security;
    const char* n = gstr(name);
    if (n && *n) {
        pthread_mutex_lock(&g_named_lock);
        for (int i = 0; i < 64; i++)
            if (g_named[i].w && !strcmp(g_named[i].name, n)) {
                Waitable* w = g_named[i].w;
                pthread_mutex_unlock(&g_named_lock);
                pon_set_last_error(ERROR_ALREADY_EXISTS);
                return pon_handle_new(PON_H_EVENT, w);
            }
        Waitable* w = waitable_new(manual != 0, initial != 0);
        for (int i = 0; i < 64; i++)
            if (!g_named[i].w) {
                snprintf(g_named[i].name, sizeof g_named[i].name, "%s", n);
                g_named[i].w = w;
                break;
            }
        pthread_mutex_unlock(&g_named_lock);
        pon_set_last_error(0);
        return pon_handle_new(PON_H_EVENT, w);
    }
    pon_set_last_error(0);
    return pon_handle_new(PON_H_EVENT, waitable_new(manual != 0, initial != 0));
}

u32 w2c_pon_SetEvent(struct w2c_pon* ctx, u32 h) {
    (void)ctx;
    Waitable* w = pon_handle_get(h, PON_H_EVENT);
    if (!w) return 0;
    waitable_set(w);
    return 1;
}

u32 w2c_pon_WaitForSingleObject(struct w2c_pon* ctx, u32 h, u32 ms) {
    (void)ctx;
    Waitable* w = pon_handle_get(h, PON_H_EVENT);
    if (!w) w = pon_handle_get(h, PON_H_THREAD);
    if (!w) {
        pon_log_once("wait-bad", "WaitForSingleObject(0x%X): not a waitable handle", h);
        return WAIT_FAILED;
    }
    return waitable_wait(w, ms);
}

// CloseHandle for every handle type; files register their closer here.
static void (*g_closers[8])(u32 h, void* obj);
void pon_handle_set_closer(int type, void (*fn)(u32, void*)) { g_closers[type] = fn; }

u32 w2c_pon_CloseHandle(struct w2c_pon* ctx, u32 h) {
    (void)ctx;
    int type = pon_handle_type(h);
    if (type == PON_H_NONE) return 0;
    void* obj = pon_handle_get(h, type);
    if (type < 8 && g_closers[type]) g_closers[type](h, obj);
    pon_handle_close(h);   // events/threads: the object stays (another handle may wait on it)
    return 1;
}

// ---- critical sections ----------------------------------------------------------------------
// Keyed by the guest address of the RTL_CRITICAL_SECTION (0x1C bytes, never read
// by game code); created on first use.
#define CS_SLOTS 4096
static struct {
    u32 addr;
    pthread_mutex_t* m;
} g_cs[CS_SLOTS];
static pthread_mutex_t g_cs_lock = PTHREAD_MUTEX_INITIALIZER;

static pthread_mutex_t* cs_get(u32 addr) {
    pthread_mutex_lock(&g_cs_lock);
    u32 i = (addr >> 2) * 2654435761u % CS_SLOTS;
    for (u32 n = 0; n < CS_SLOTS; n++, i = (i + 1) % CS_SLOTS) {
        if (g_cs[i].addr == addr) break;
        if (!g_cs[i].addr) {
            g_cs[i].addr = addr;
            g_cs[i].m = malloc(sizeof(pthread_mutex_t));
            pthread_mutexattr_t at;
            pthread_mutexattr_init(&at);
            pthread_mutexattr_settype(&at, PTHREAD_MUTEX_RECURSIVE);
            pthread_mutex_init(g_cs[i].m, &at);
            break;
        }
    }
    pthread_mutex_t* m = g_cs[i].addr == addr ? g_cs[i].m : NULL;
    pthread_mutex_unlock(&g_cs_lock);
    if (!m) pon_fatal("too many critical sections");
    return m;
}

void w2c_pon_RtlInitializeCriticalSection(struct w2c_pon* ctx, u32 cs) {
    (void)ctx;
    cs_get(cs);
}

void w2c_pon_RtlEnterCriticalSection(struct w2c_pon* ctx, u32 cs) {
    (void)ctx;
    pthread_mutex_t* m = cs_get(cs);
    if (pthread_mutex_trylock(m) == 0) return;
    int d = pon_block_begin();   // the owner needs the guest lock to get to its Leave
    pthread_mutex_lock(m);
    pon_block_end(d);
}

void w2c_pon_RtlLeaveCriticalSection(struct w2c_pon* ctx, u32 cs) {
    (void)ctx;
    pthread_mutex_unlock(cs_get(cs));
}

// ---- threads -------------------------------------------------------------------------------
static _Thread_local u32 t_thread_id;
static _Thread_local u32 t_shadow_stack;
static _Thread_local jmp_buf t_exit;
static _Thread_local Waitable* t_self;
static u32 g_next_tid = 1;
static pthread_mutex_t g_tid_lock = PTHREAD_MUTEX_INITIALIZER;

static u32 new_tid(void) {
    pthread_mutex_lock(&g_tid_lock);
    u32 t = g_next_tid++;
    pthread_mutex_unlock(&g_tid_lock);
    return t;
}

void pon_thread_enter(u32 stack_size) {
    wasm_rt_init_thread();
    if (!t_thread_id) t_thread_id = new_tid();
    if (stack_size) {
        if (stack_size < 256 * 1024) stack_size = 256 * 1024;
        t_shadow_stack = pon_heap_alloc(stack_size, 16);
        pon_guest_sp = t_shadow_stack + stack_size;
    }
    pon_lock_guest();
}

void pon_thread_leave(void) {
    pon_unlock_guest();
    if (t_shadow_stack) pon_heap_free(t_shadow_stack);
    t_shadow_stack = 0;
    wasm_rt_free_thread();
}

void pon_thread_main_init(void) {
    t_thread_id = new_tid();   // the main thread is thread 1
}

u32 w2c_pon_GetCurrentThreadId(struct w2c_pon* ctx) {
    (void)ctx;
    if (!t_thread_id) t_thread_id = new_tid();
    return t_thread_id;
}

typedef struct {
    u32 start, param, stack;
    Waitable* done;
    u32 tid;
} ThreadStart;

static void run_start(void* p) {
    ThreadStart* ts = p;
    ts->done->exit_code = pon_call1(ts->start, ts->param);
}

static void* thread_main(void* p) {
    ThreadStart* ts = p;
    t_thread_id = ts->tid;
    t_self = ts->done;
    pon_thread_enter(ts->stack);
    char what[64];
    snprintf(what, sizeof what, "thread %u (0x%08X %s)", ts->tid, ts->start, pon_name(ts->start));
    pon_log("thread", "%s started", what);
    if (setjmp(t_exit) == 0) pon_guard(run_start, ts, what);
    pon_log("thread", "%s exited (%u)", what, ts->done->exit_code);
    waitable_set(ts->done);
    pon_thread_leave();
    free(ts);
    return NULL;
}

u32 w2c_pon_CreateThread(struct w2c_pon* ctx, u32 security, u32 stack_size, u32 start, u32 param, u32 flags,
                         u32 tid_out) {
    (void)ctx;
    (void)security;
    if (flags & 4) pon_log_once("thread-suspended", "CreateThread with CREATE_SUSPENDED: started anyway");
    ThreadStart* ts = calloc(1, sizeof *ts);
    ts->start = start;
    ts->param = param;
    ts->stack = stack_size ? stack_size : 64 * 1024;
    ts->done = waitable_new(true, false);
    ts->tid = new_tid();
    u32 h = pon_handle_new(PON_H_THREAD, ts->done);
    if (tid_out) wr32(tid_out, ts->tid);
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, 16u << 20);   // wasm2c code recurses on the host stack
    pthread_t th;
    pthread_create(&th, &at, thread_main, ts);
    pthread_detach(th);
    return h;
}

void w2c_pon_ExitThread(struct w2c_pon* ctx, u32 code) {
    (void)ctx;
    if (t_self) {
        t_self->exit_code = code;
        longjmp(t_exit, 1);
    }
    pon_fatal("ExitThread(%u) on the main thread", code);
}

u32 w2c_pon_SetThreadPriority(struct w2c_pon* ctx, u32 h, u32 prio) {
    (void)ctx;
    (void)h;
    (void)prio;
    return 1;
}

// ---- sleeping and time ------------------------------------------------------------------------
static void sleep_ms(u32 ms) {
    int d = pon_block_begin();
    if (pon_is_main_thread()) pon_pump_events();
    if (ms) usleep(ms * 1000u);
    else sched_yield();
    pon_block_end(d);
}

void w2c_pon_Sleep(struct w2c_pon* ctx, u32 ms) {
    (void)ctx;
    sleep_ms(ms);
}

u32 w2c_pon_SleepEx(struct w2c_pon* ctx, u32 ms, u32 alertable) {
    (void)ctx;
    (void)alertable;
    sleep_ms(ms);
    return 0;
}

static u64 g_time0;
static u64 elapsed_us(void) {
    if (!g_time0) g_time0 = pon_ticks_us();
    return pon_ticks_us() - g_time0;
}

u32 w2c_pon_GetTickCount(struct w2c_pon* ctx) {
    (void)ctx;
    return (u32)(elapsed_us() / 1000u);
}

// The Xbox's performance counter is the CPU's cycle counter: 733.333 MHz.
#define XBOX_TSC_HZ 733333333ull
u64 pon_xbox_tsc(void) {
    u64 us = elapsed_us();
    return us * (XBOX_TSC_HZ / 1000000u) + us * (XBOX_TSC_HZ % 1000000u) / 1000000u;
}

u64 w2c_pon_pon_rdtsc(struct w2c_pon* ctx) {
    (void)ctx;
    return pon_xbox_tsc();
}

u32 w2c_pon_QueryPerformanceCounter(struct w2c_pon* ctx, u32 out) {
    (void)ctx;
    u64 v = pon_xbox_tsc();
    memcpy(gptr(out), &v, 8);
    return 1;
}

u32 w2c_pon_QueryPerformanceFrequency(struct w2c_pon* ctx, u32 out) {
    (void)ctx;
    u64 v = XBOX_TSC_HZ;
    memcpy(gptr(out), &v, 8);
    return 1;
}
