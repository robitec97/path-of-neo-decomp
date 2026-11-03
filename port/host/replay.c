// replay.c - captures for the differential replay (tools/port_replay.py,
// docs/findings/port_replay.md): the guest memory at the entry and the exit of
// chosen reconstructed functions, so that the ORIGINAL x86 code (loaded at its
// original addresses, never run by the port) can be run offline on the same
// state and its results compared with the port's.
//
// Build: PON_REPLAY_FUNCS=0x000FE9E3,0x000FE5A5 tools/build_port.py --from c
//   wraps those functions in the generated C (c/game_replay.c): every call runs
//   pon_replay_enter() before the function and pon_replay_exit() after it. Off
//   by default; without it nothing here is ever called.
// Run (environment):
//   PON_REPLAY_DIR=DIR        captures go to DIR/NNN_ADDR/ (nothing is captured when unset)
//   PON_REPLAY_SKIP=N         calls of each function to let pass first (0)
//   PON_REPLAY_COUNT=K        captures per function (1)
//   PON_REPLAY_EVERY=E        then capture every E-th call (1)
//   PON_REPLAY_ARM=FILE[,FILE...]  count calls only once FILE exists (e.g. a PNG written by
//                             the input script's `shot`, to start at a chosen moment); each
//                             further file that appears starts a new stage: the call and
//                             capture counts start again (a host thread polls every 20 ms)
//   PON_REPLAY_WINDOW=SECONDS after each arming, capture only for this much game time
//                             (time spent writing captures not counted); functions with a
//                             per-function COUNT are exempt (0 = no limit, the default)
//   PON_REPLAY_MATCH="I EXPR" only calls whose argument I (0 = first, `this` for methods)
//                             equals the u32 at EXPR: an address then steps, *N reads the
//                             u32 at the current address and adds N, +N adds N (as
//                             script.c's `watchmem`), e.g. "0 0x002EEC54 *0x144 *0x468" for
//                             the player's character controller (the word at player actor + 0x468)
//   SKIP, COUNT and EVERY take per-function values after the default, MATCH per-function
//   conditions (all that apply must hold), separated by commas / semicolons:
//     PON_REPLAY_COUNT="2,0x000B65AB:20"
//     PON_REPLAY_MATCH="0x000FE9E3:0 0x002EEC54 *0x144 *0x468; 0x000B65AB:0 0x002D0668"
//
// A capture directory holds meta.txt (key=value: function, arguments and their
// wasm types, the shadow stack, the result), pre.dump (the memory in use at
// entry: the XBE range, the module's data and the main shadow stack, the guest
// heap's and contiguous memory's used ranges) and post.dump (the pages that
// differ at exit). The first capture of a run also writes DIR/base_0.dump, every
// non-zero page in use then; a pre.dump holds only the pages that differ from
// the base (so a capture costs a few kB to MB, not the 20+ MB of the whole
// state). When a capture differs from the base in more than REBASE_PAGES pages,
// the next capture that is not nested in another writes a new base (base_N),
// itself stored as the pages that differ from base_N-1 ("BASD", u32 N-1).
// Dump format (gzip when the system's libz loads, else raw): "PONRPAG1", u32
// range count, (start, end) pairs, then a marker: "BAS3", u32 N (pre.dump: pages
// not listed are those of base_N.dump; a listed page is stored XOR the base's
// page, or as is where the base has none) or "XOR1" (post.dump: pages stored
// XOR the page at entry) or none (a base: pages as they are); then (u32 page
// address, 4096 bytes) records, ended by 0xFFFFFFFF. (XOR with a nearly equal
// page is mostly zeros: a capture takes a few kB.)
// After each PON_REPLAY_ARM file the log says "replay: stage N settled" once no
// capture has happened for 3 s (input scripts can wait for it with `until`).
// meta.txt's `interleaved=1`: another guest thread ran guest code during the
// call (the function blocked and gave the guest lock up): its writes are in
// the exit state too.
//
// Guest code runs with the guest lock held, so other guest threads are stopped
// while a capture is written. Host threads that write guest memory without it
// (the vertical-blank counter 0x00328328) can differ; the replay ignores it.
#include <dlfcn.h>
#include <stddef.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "runtime.h"
#include "threads.h"

u32 pon_heap_used_ranges(int contig, u32* out, u32 max_ranges);   // memory.c
u32 w2c_pon_GetCurrentThreadId(struct w2c_pon* ctx);              // threads.c

#define PAGE 4096u
#define XBE_LO 0x00010000u
#define XBE_HI 0x004AB000u      // 0x004AA760 rounded up
#define MODULE_LO 0x00500000u
#define MAX_RANGES 8192
#define FUNC_SLOTS 32768   // open addressing; up to ~20,000 wrapped functions
#define MAX_ACTIVE 32
#define STACK_SIZE 0x00100000u  // the main thread's shadow stack (tools/build_port.py)
#define REBASE_PAGES 128u
#define MAX_ARMS 8

// ---- gzip through the system's libz (no link flag needed) --------------------------------
static void* (*p_gzopen)(const char*, const char*);
static int (*p_gzwrite)(void*, const void*, unsigned);
static int (*p_gzclose)(void*);

typedef struct {
    void* gz;
    FILE* f;
} Out;

static bool out_open(Out* o, const char* path) {
    memset(o, 0, sizeof *o);
    if (p_gzopen) o->gz = p_gzopen(path, "wb1");
    if (!o->gz) o->f = fopen(path, "wb");
    return o->gz || o->f;
}
static void out_write(Out* o, const void* p, size_t n) {
    if (o->gz) p_gzwrite(o->gz, p, (unsigned)n);
    else fwrite(p, 1, n, o->f);
}
static void out_close(Out* o) {
    if (o->gz) p_gzclose(o->gz);
    if (o->f) fclose(o->f);
}

// ---- configuration -----------------------------------------------------------------------
#define MAX_MATCH 16
#define MAX_OVERRIDES 32
typedef struct {
    u32 func;   // 0: every function
    int arg;
    u32 start;
    int n;
    char op[8];
    u32 v[8];
} Match;

typedef struct {
    u32 def;
    int n;
    u32 func[MAX_OVERRIDES], value[MAX_OVERRIDES];
} Setting;   // a default and per-function values

static struct {
    pthread_once_t once;
    bool on;
    char dir[900];
    Setting skip, count, every;
    char arm[MAX_ARMS][512];
    int narm;
    volatile int stage;   // arm files seen so far (the poll thread)
    volatile u64 stage_us, last_capture_us;
    u64 window_us, cost_us, stage_seen_us, stage_cost_us;   // capture window, time spent capturing
    int cur_stage;        // the stage the counters belong to
    Match match[MAX_MATCH];
    int nmatch;
    u32 seq;
} g = {.once = PTHREAD_ONCE_INIT};

static struct {
    u32 addr, calls, captured;
} g_funcs[FUNC_SLOTS];

static int func_slot(u32 addr) {
    u32 h = (addr * 2654435761u) & (FUNC_SLOTS - 1);
    for (u32 i = 0; i < FUNC_SLOTS; i++, h = (h + 1) & (FUNC_SLOTS - 1)) {
        if (g_funcs[h].addr == addr) return (int)h;
        if (!g_funcs[h].addr) {
            g_funcs[h].addr = addr;
            return (int)h;
        }
    }
    return -1;
}

// "N" or "N,ADDR:N,ADDR:N" (ADDR:N alone keeps the default `def`).
static void parse_setting(Setting* st, const char* env, u32 def) {
    st->def = def;
    st->n = 0;
    const char* s = getenv(env);
    if (!s || !*s) return;
    char buf[512], *save = NULL;
    snprintf(buf, sizeof buf, "%s", s);
    for (char* t = strtok_r(buf, ", \t", &save); t; t = strtok_r(NULL, ", \t", &save)) {
        char* colon = strchr(t, ':');
        if (!colon) st->def = (u32)strtoul(t, NULL, 0);
        else if (st->n < MAX_OVERRIDES) {
            st->func[st->n] = (u32)strtoul(t, NULL, 16);
            st->value[st->n++] = (u32)strtoul(colon + 1, NULL, 0);
        }
    }
}

static bool has_setting(const Setting* st, u32 func) {
    for (int i = 0; i < st->n; i++)
        if (st->func[i] == func) return true;
    return false;
}

static u32 setting(const Setting* st, u32 func) {
    for (int i = 0; i < st->n; i++)
        if (st->func[i] == func) return st->value[i];
    return st->def;
}

// "[ADDR:]I EXPR; [ADDR:]I EXPR ..."
static void parse_match(const char* s) {
    char buf[1024], *save1 = NULL;
    snprintf(buf, sizeof buf, "%s", s);
    for (char* item = strtok_r(buf, ";", &save1); item && g.nmatch < MAX_MATCH; item = strtok_r(NULL, ";", &save1)) {
        Match* m = &g.match[g.nmatch];
        memset(m, 0, sizeof *m);
        char* save = NULL;
        char* t = strtok_r(item, " \t", &save);
        if (!t) continue;
        char* colon = strchr(t, ':');
        if (colon) {
            m->func = (u32)strtoul(t, NULL, 16);
            t = colon + 1;
        }
        m->arg = atoi(t);
        t = strtok_r(NULL, " \t", &save);
        if (!t) continue;
        m->start = (u32)strtoul(t, NULL, 0);
        while ((t = strtok_r(NULL, " \t", &save)) && (t[0] == '*' || t[0] == '+') && m->n < 8) {
            m->op[m->n] = t[0];
            m->v[m->n++] = (u32)strtoul(t + 1, NULL, 0);
        }
        g.nmatch++;
    }
}

// The arm files, polled from a host thread of our own (no guest code runs there).
static void* arm_poll(void* unused) {
    (void)unused;
    int settled = 0;
    for (;;) {
        if (g.stage < g.narm && access(g.arm[g.stage], F_OK) == 0) {
            g.stage_us = pon_ticks_us();
            g.stage++;
        }
        u64 last = g.last_capture_us > g.stage_us ? g.last_capture_us : g.stage_us;
        if (g.stage > settled && pon_ticks_us() - last > 3000000) {
            settled = g.stage;
            pon_log("replay", "stage %d settled: %u captures so far", settled, g.seq);
        }
        usleep(20000);
    }
    return NULL;
}

static void init(void) {
    const char* dir = getenv("PON_REPLAY_DIR");
    if (!dir || !*dir) return;
    snprintf(g.dir, sizeof g.dir, "%s", dir);
    mkdir(g.dir, 0755);
    const char* s;
    parse_setting(&g.skip, "PON_REPLAY_SKIP", 0);
    parse_setting(&g.count, "PON_REPLAY_COUNT", 1);
    parse_setting(&g.every, "PON_REPLAY_EVERY", 1);
    if ((s = getenv("PON_REPLAY_ARM")) && *s) {
        char buf[4096], *save = NULL;
        snprintf(buf, sizeof buf, "%s", s);
        for (char* t = strtok_r(buf, ",", &save); t && g.narm < MAX_ARMS; t = strtok_r(NULL, ",", &save))
            snprintf(g.arm[g.narm++], sizeof g.arm[0], "%s", t);
        pthread_t th;
        pthread_create(&th, NULL, arm_poll, NULL);
        pthread_detach(th);
    } else {
        g.stage = g.cur_stage = 1;
    }
    if ((s = getenv("PON_REPLAY_MATCH")) && *s) parse_match(s);
    if ((s = getenv("PON_REPLAY_WINDOW")) && *s) g.window_us = (u64)(atof(s) * 1e6);
    void* z = dlopen("/usr/lib/libz.1.dylib", RTLD_NOW | RTLD_LOCAL);
    if (z) {
        p_gzopen = (void* (*)(const char*, const char*))dlsym(z, "gzopen");
        p_gzwrite = (int (*)(void*, const void*, unsigned))dlsym(z, "gzwrite");
        p_gzclose = (int (*)(void*))dlsym(z, "gzclose");
        if (!p_gzopen || !p_gzwrite || !p_gzclose) p_gzopen = NULL;
    }
    g.on = true;
    pon_log("replay", "capturing into %s: skip %u, count %u, every %u (%d per-function values), %d conditions%s%s%s",
            g.dir, g.skip.def, g.count.def, g.every.def, g.skip.n + g.count.n + g.every.n, g.nmatch,
            g.narm ? ", armed by " : "", g.narm ? g.arm[0] : "", p_gzopen ? "" : " (no libz: raw dumps)");
}

static bool matches(u32 addr, const u64* args, u32 nargs) {
    for (int i = 0; i < g.nmatch; i++) {
        const Match* m = &g.match[i];
        if (m->func && m->func != addr) continue;
        u32 a = m->start;
        for (int k = 0; k < m->n; k++) a = m->op[k] == '*' ? rd32(a) + m->v[k] : a + m->v[k];
        if ((u32)m->arg >= nargs || (u32)args[m->arg] != rd32(a)) return false;
    }
    return true;
}

// ---- memory in use --------------------------------------------------------------------------
typedef struct {
    u32 n;
    u32 r[2 * MAX_RANGES];
} Ranges;

static void add_range(Ranges* rs, u32 lo, u32 hi) {
    lo &= ~(PAGE - 1);
    hi = (hi + PAGE - 1) & ~(PAGE - 1);
    if (lo >= hi || rs->n >= MAX_RANGES) return;
    if (rs->n && rs->r[2 * rs->n - 1] == lo) {   // adjacent: merge
        rs->r[2 * rs->n - 1] = hi;
        return;
    }
    rs->r[2 * rs->n] = lo;
    rs->r[2 * rs->n + 1] = hi;
    rs->n++;
}

static u32 heap_base(void) { return *w2c_game_0x5F_heap_base(&pon_game); }

static void used_ranges(Ranges* rs) {
    static u32 tmp[2 * MAX_RANGES];
    rs->n = 0;
    add_range(rs, XBE_LO, XBE_HI);
    add_range(rs, MODULE_LO, heap_base());
    for (int c = 0; c < 2; c++) {
        u32 n = pon_heap_used_ranges(c, tmp, MAX_RANGES);
        if (n > MAX_RANGES) {
            pon_log_once("replay-ranges", "replay: %u used ranges, only %u dumped", n, MAX_RANGES);
            n = MAX_RANGES;
        }
        for (u32 i = 0; i < n; i++) add_range(rs, tmp[2 * i], tmp[2 * i + 1]);
    }
}

static const u8 k_zero[PAGE];

static void write_header(Out* o, const Ranges* rs) {
    out_write(o, "PONRPAG1", 8);
    out_write(o, &rs->n, 4);
    out_write(o, rs->r, 8 * rs->n);
}

static void write_page(Out* o, u32 a, const void* data) {
    out_write(o, &a, 4);
    out_write(o, data, PAGE);
}

// The page XOR a reference page (NULL: as it is).
static void write_page_xor(Out* o, u32 a, const u8* data, const u8* ref) {
    if (!ref) {
        write_page(o, a, data);
        return;
    }
    u64 x[PAGE / 8], d, r;
    for (u32 i = 0; i < PAGE / 8; i++) {
        memcpy(&d, data + 8 * i, 8);
        memcpy(&r, ref + 8 * i, 8);
        x[i] = d ^ r;
    }
    write_page(o, a, x);
}

// The shadow stack of the calling thread: the main thread's lies under
// __heap_base; another thread's is a large heap block (memory.c: header at the
// page start: magic "PONH", usable size, block start, class 0xFFFFFFFF).
static void stack_bounds(u32 sp, u32* lo, u32* hi) {
    u32 hb = heap_base();
    if (sp <= hb && sp >= MODULE_LO) {
        *lo = hb - STACK_SIZE;
        *hi = hb;
        return;
    }
    *lo = *hi = 0;
    for (u32 p = (sp - 1) & ~(PAGE - 1), k = 0; p >= PON_HEAP_LO && k < 4096; p -= PAGE, k++) {
        if (rd32(p) == 0x484E4F50u && rd32(p + 8) == p && rd32(p + 12) == 0xFFFFFFFFu &&
            p + 16 + rd32(p + 4) >= sp) {
            *lo = p + 16;
            *hi = p + 16 + rd32(p + 4);
            return;
        }
    }
}

// ---- captures ----------------------------------------------------------------------------------
// A set of pages sorted by address (a cursor walks it in address order).
typedef struct {
    u32 n, cap;
    u32* addr;
    u8* data;
} Snap;

static void snap_add(Snap* s, u32 a, const u8* p) {
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 4096;
        s->addr = realloc(s->addr, sizeof(u32) * s->cap);
        s->data = realloc(s->data, (size_t)PAGE * s->cap);
    }
    s->addr[s->n] = a;
    memcpy(s->data + (size_t)PAGE * s->n, p, PAGE);
    s->n++;
}

static void snap_free(Snap* s) {
    free(s->addr);
    free(s->data);
    memset(s, 0, sizeof *s);
}

// The page at `a` (NULL if the set has none); calls must come in address order.
static const u8* snap_at(const Snap* s, u32 a, u32* cur) {
    while (*cur < s->n && s->addr[*cur] < a) (*cur)++;
    return *cur < s->n && s->addr[*cur] == a ? s->data + (size_t)PAGE * *cur : NULL;
}

// The run's base: the memory in use at the first capture (DIR/base_N.dump). Every
// capture's pre.dump holds only the pages that differ from it.
static Snap g_base;
static u32 g_base_index, g_last_delta;
static bool g_have_base;
static int g_nactive;

typedef struct {
    bool used, interleaved;
    u32 addr, seq, call, thread;
    char path[1024];
    Ranges pre;
    Snap delta;      // pages at entry that differ from the base
    u64 t0;
} Capture;
static Capture g_active[MAX_ACTIVE];

static void meta_line(const char* path, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
static void meta_line(const char* path, const char* fmt, ...) {
    FILE* f = fopen(path, "a");
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

static int begin(u32 addr, u32 call, const char* sig, const u64* args, u32 nargs) {
    u64 t_begin = pon_ticks_us();
    int slot = -1;
    for (int i = 0; i < MAX_ACTIVE; i++)
        if (!g_active[i].used) {
            slot = i;
            break;
        }
    if (slot < 0) return -1;
    Capture* c = &g_active[slot];
    memset(c, 0, offsetof(Capture, pre));
    memset(&c->delta, 0, sizeof c->delta);
    c->used = true;
    c->thread = w2c_pon_GetCurrentThreadId(&pon_ctx);
    c->addr = addr;
    c->call = call;
    c->seq = ++g.seq;
    c->t0 = pon_ticks_us();
    snprintf(c->path, sizeof c->path, "%s/%03u_%08X", g.dir, c->seq, addr);
    mkdir(c->path, 0755);
    char meta[1100];
    snprintf(meta, sizeof meta, "%s/meta.txt", c->path);
    unlink(meta);
    u32 sp = pon_guest_sp, slo, shi;
    stack_bounds(sp, &slo, &shi);
    meta_line(meta, "addr=0x%08X", addr);
    meta_line(meta, "name=%s", pon_name(addr));
    meta_line(meta, "seq=%u", c->seq);
    meta_line(meta, "call=%u", call);
    meta_line(meta, "thread=%u", w2c_pon_GetCurrentThreadId(&pon_ctx));
    meta_line(meta, "main_thread=%d", pon_is_main_thread() ? 1 : 0);
    meta_line(meta, "sig=%s", sig);
    for (u32 i = 0; i < nargs; i++) meta_line(meta, "arg%u=0x%llX", i, (unsigned long long)args[i]);
    meta_line(meta, "sp=0x%08X", sp);
    meta_line(meta, "stack_lo=0x%08X", slo);
    meta_line(meta, "stack_hi=0x%08X", shi);
    meta_line(meta, "heap_base=0x%08X", heap_base());

    // The base (first capture of the run), then pre.dump: the pages in use that differ from it.
    used_ranges(&c->pre);
    char path[1100];
    Out o;
    if (!g_have_base || (g_last_delta > REBASE_PAGES && g_nactive == 0)) {
        // A new base: the first one whole, later ones as the pages that differ from the previous base.
        u32 index = g_have_base ? g_base_index + 1 : 0;
        snprintf(path, sizeof path, "%s/base_%u.dump", g.dir, index);
        if (!out_open(&o, path)) {
            pon_log("replay", "cannot write %s", path);
            c->used = false;
            return -1;
        }
        write_header(&o, &c->pre);
        if (g_have_base) {
            out_write(&o, "BASD", 4);
            out_write(&o, &g_base_index, 4);
        }
        Snap nb;
        memset(&nb, 0, sizeof nb);
        u32 cur = 0, written = 0;
        for (u32 i = 0; i < c->pre.n; i++)
            for (u32 a = c->pre.r[2 * i]; a < c->pre.r[2 * i + 1]; a += PAGE) {
                const u8* parent = g_have_base ? snap_at(&g_base, a, &cur) : NULL;
                bool nonzero = memcmp(gptr(a), k_zero, PAGE) != 0;
                if (nonzero) snap_add(&nb, a, gptr(a));
                if (memcmp(gptr(a), parent ? parent : k_zero, PAGE)) {
                    write_page_xor(&o, a, gptr(a), parent);
                    written++;
                }
            }
        u32 end = 0xFFFFFFFFu;
        out_write(&o, &end, 4);
        out_close(&o);
        snap_free(&g_base);
        g_base = nb;
        g_base_index = index;
        g_have_base = true;
        pon_log("replay", "base snapshot %u: %u pages, %u written (%.0f ms)", g_base_index, g_base.n, written,
                (pon_ticks_us() - c->t0) / 1000.0);
    }
    snprintf(path, sizeof path, "%s/pre.dump", c->path);
    if (!out_open(&o, path)) {
        pon_log("replay", "cannot write %s", path);
        c->used = false;
        return -1;
    }
    write_header(&o, &c->pre);
    out_write(&o, "BAS3", 4);   // (no page record has address 0x33534142: marks a delta dump)
    out_write(&o, &g_base_index, 4);
    u32 cur = 0;
    for (u32 i = 0; i < c->pre.n; i++)
        for (u32 a = c->pre.r[2 * i]; a < c->pre.r[2 * i + 1]; a += PAGE) {
            const u8* b = snap_at(&g_base, a, &cur);
            if (!memcmp(gptr(a), b ? b : k_zero, PAGE)) continue;
            snap_add(&c->delta, a, gptr(a));
            write_page_xor(&o, a, gptr(a), b);
        }
    u32 end = 0xFFFFFFFFu;
    out_write(&o, &end, 4);
    out_close(&o);
    meta_line(meta, "pre_pages=%u", c->delta.n);
    meta_line(meta, "base=%u", g_base_index);
    g_last_delta = c->delta.n;
    g_nactive++;
    meta_line(meta, "pre_ms=%.1f", (pon_ticks_us() - c->t0) / 1000.0);
    pon_log("replay", "capture %u: %s (0x%08X) call %u, %u pages differ from the base, %.0f ms", c->seq,
            pon_name(addr), addr, call, c->delta.n, (pon_ticks_us() - c->t0) / 1000.0);
    c->t0 = g.last_capture_us = pon_ticks_us();
    g.cost_us += c->t0 - t_begin;
    return slot;
}

static void finish(Capture* c, char rt, u64 ret) {
    u64 t_finish = pon_ticks_us();
    u64 t_body = t_finish - c->t0;
    char meta[1100], path[1100];
    snprintf(meta, sizeof meta, "%s/meta.txt", c->path);
    snprintf(path, sizeof path, "%s/post.dump", c->path);
    static Ranges post;
    used_ranges(&post);
    // The union of the ranges at entry and at exit, in address order.
    static Ranges all;
    all.n = 0;
    u32 i = 0, j = 0;
    while (i < c->pre.n || j < post.n) {
        const u32* r;
        if (j >= post.n || (i < c->pre.n && c->pre.r[2 * i] <= post.r[2 * j])) r = &c->pre.r[2 * i++];
        else r = &post.r[2 * j++];
        if (all.n && r[0] <= all.r[2 * all.n - 1]) {
            if (r[1] > all.r[2 * all.n - 1]) all.r[2 * all.n - 1] = r[1];
        } else if (all.n < MAX_RANGES) {
            all.r[2 * all.n] = r[0];
            all.r[2 * all.n + 1] = r[1];
            all.n++;
        }
    }
    Out o;
    u32 changed = 0;
    if (out_open(&o, path)) {
        write_header(&o, &post);
        out_write(&o, "XOR1", 4);
        // A page's content at entry: the capture's delta, else the base, else zero;
        // pages outside the ranges in use at entry count as zero (the replay maps
        // only those ranges).
        u32 kd = 0, kb = 0, kp = 0;
        for (u32 n = 0; n < all.n; n++)
            for (u32 a = all.r[2 * n]; a < all.r[2 * n + 1]; a += PAGE) {
                while (kp < c->pre.n && c->pre.r[2 * kp + 1] <= a) kp++;
                bool in_pre = kp < c->pre.n && c->pre.r[2 * kp] <= a;
                const u8* old = snap_at(&c->delta, a, &kd);
                const u8* b = snap_at(&g_base, a, &kb);
                if (!old) old = b ? b : k_zero;
                if (!in_pre) old = k_zero;
                const u8* cur = gptr(a);
                if (memcmp(cur, old, PAGE)) {
                    write_page_xor(&o, a, cur, old == k_zero ? NULL : old);
                    changed++;
                }
            }
        u32 end = 0xFFFFFFFFu;
        out_write(&o, &end, 4);
        out_close(&o);
    }
    meta_line(meta, "ret_type=%c", rt);
    meta_line(meta, "ret=0x%llX", (unsigned long long)ret);
    meta_line(meta, "sp_exit=0x%08X", pon_guest_sp);
    meta_line(meta, "post_pages=%u", changed);
    meta_line(meta, "body_us=%llu", (unsigned long long)t_body);
    meta_line(meta, "interleaved=%d", c->interleaved ? 1 : 0);
    meta_line(meta, "done=1");
    pon_log("replay", "capture %u: done, %u pages changed (function body %.2f ms)", c->seq, changed, t_body / 1000.0);
    snap_free(&c->delta);
    c->used = false;
    g_nactive--;
    g.last_capture_us = pon_ticks_us();
    g.cost_us += g.last_capture_us - t_finish;
}

// ---- the hooks the generated wrappers call -----------------------------------------------------
// sig: one letter per argument (i = i32, I = i64, f = f32, d = f64; args[] holds the
// bits). Returns a token for pon_replay_exit (-1: this call is not captured).
int pon_replay_enter(u32 addr, const char* sig, const u64* args, u32 nargs) {
    pthread_once(&g.once, init);
    if (!g.on) return -1;
    if (g_nactive) {
        // Another guest thread running guest code during a capture: the function
        // gave the guest lock up (it blocked); that capture's exit state has the
        // other thread's writes in it too.
        u32 tid = w2c_pon_GetCurrentThreadId(&pon_ctx);
        for (int i = 0; i < MAX_ACTIVE; i++)
            if (g_active[i].used && g_active[i].thread != tid) g_active[i].interleaved = true;
    }
    int stage = g.stage;
    if (stage == 0) return -1;
    if (stage != g.cur_stage) {
        g.cur_stage = stage;
        for (u32 i = 0; i < FUNC_SLOTS; i++) g_funcs[i].calls = g_funcs[i].captured = 0;
        g.stage_seen_us = pon_ticks_us();
        g.stage_cost_us = g.cost_us;
        pon_log("replay", "armed: stage %d (%s exists)", stage, g.narm ? g.arm[stage - 1] : "");
    }
    if (g.window_us && !has_setting(&g.count, addr) &&
        pon_ticks_us() - g.stage_seen_us - (g.cost_us - g.stage_cost_us) > g.window_us)
        return -1;   // the stage's capture window is over
    int f = func_slot(addr);
    if (f < 0) return -1;
    if (!matches(addr, args, nargs)) return -1;
    u32 call = g_funcs[f].calls++;
    u32 skip = setting(&g.skip, addr), every = setting(&g.every, addr);
    if (!every) every = 1;
    if (call < skip || g_funcs[f].captured >= setting(&g.count, addr) || (call - skip) % every) return -1;
    int token = begin(addr, call, sig, args, nargs);
    if (token >= 0) g_funcs[f].captured++;
    else g_funcs[f].calls--;   // no free slot (deep nesting): try again at the next call
    return token;
}

void pon_replay_exit(int token, u32 addr, char rt, u64 ret) {
    if (token < 0 || token >= MAX_ACTIVE || !g_active[token].used || g_active[token].addr != addr) return;
    finish(&g_active[token], rt, ret);
}
