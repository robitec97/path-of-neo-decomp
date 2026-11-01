// test_movie.c - a host-native test of the CRI Sofdec replacement, outside the
// game (built only with -DPON_AV_TEST: port/host/movie/tests/run.sh).
//
// It plays movies from the disc image through cri_movie.c the way
// SG_MoviePlayer.cpp does - Create with the game's parameters, StartFname, the
// start loop (GetFrame / ReleaseFrame / ExecServer until GetStatus leaves 1),
// Pause(1), then per 60 Hz update Pause(0) once, ExecServer, GetStatus,
// GetFrame, CopyFrame, ReleaseFrame - with the handle's methods called through
// the indirect-call table entries the module installs, on a simulated clock.
// It checks the frame count and timing against the stream, the end status,
// and writes a few frames as PNG (the CopyFrame output: B, G, R, A bytes).
//   test_movie OUTDIR ISO [movie ...]
#ifdef PON_AV_TEST
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "iso.h"
#include "runtime.h"

// ---- the runtime the module uses --------------------------------------------------------
uint8_t* pon_mem;
w2c_game pon_game;
static wasm_rt_funcref_table_t g_table;
static u32 g_heap_next = 0x00800000;
static u64 g_now_us = 1000;

u32 pon_heap_alloc(u32 size, u32 align) {
    u32 a = (g_heap_next + align - 1) & ~(align - 1);
    g_heap_next = a + size;
    return a;
}
void pon_heap_free(u32 a) {}
void pon_vlog(const char* sys, const char* fmt, va_list ap) {
    fprintf(stderr, "[%s] ", sys);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
}
void pon_log(const char* sys, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    pon_vlog(sys, fmt, ap);
    va_end(ap);
}
void pon_log_once(const char* key, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    pon_vlog("once", fmt, ap);
    va_end(ap);
}
u64 pon_ticks_us(void) { return g_now_us; }
wasm_rt_funcref_table_t* w2c_game_0x5F_indirect_function_table(w2c_game* g) { return &g_table; }
const wasm_rt_funcref_t* pon_func(u32 addr) { return NULL; }

static int g_fail;
#define CHECK(cond, ...)                  \
    do {                                  \
        printf((cond) ? "ok:   " : "FAIL: "); \
        printf(__VA_ARGS__);              \
        printf("\n");                     \
        if (!(cond)) g_fail++;            \
    } while (0)

// ---- PNG (stored deflate) --------------------------------------------------------------------
static u32 crc_table[256];
static u32 crc(const u8* p, size_t n, u32 c) {
    if (!crc_table[1])
        for (u32 i = 0; i < 256; i++) {
            u32 v = i;
            for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            crc_table[i] = v;
        }
    c = ~c;
    while (n--) c = crc_table[(c ^ *p++) & 0xFF] ^ (c >> 8);
    return ~c;
}
static void be32(u8* p, u32 v) {
    p[0] = v >> 24, p[1] = v >> 16, p[2] = v >> 8, p[3] = v;
}
static void chunk(FILE* f, const char* type, const u8* data, u32 n) {
    u8 h[8];
    be32(h, n);
    memcpy(h + 4, type, 4);
    fwrite(h, 1, 8, f);
    if (n) fwrite(data, 1, n, f);
    u32 c = crc((const u8*)type, 4, 0);
    c = crc(data, n, c);
    be32(h, c);
    fwrite(h, 1, 4, f);
}
// BGRA rows (stride bytes) -> RGB PNG
static void write_png(const char* path, const u8* bgra, int w, int h, int stride) {
    size_t raw_n = (size_t)h * (1 + w * 3);
    u8* raw = malloc(raw_n);
    for (int y = 0; y < h; y++) {
        u8* r = raw + (size_t)y * (1 + w * 3);
        r[0] = 0;
        for (int x = 0; x < w; x++) {
            const u8* s = bgra + (size_t)y * stride + x * 4;
            r[1 + x * 3] = s[2], r[2 + x * 3] = s[1], r[3 + x * 3] = s[0];
        }
    }
    size_t nblocks = (raw_n + 65534) / 65535;
    size_t z_n = 2 + raw_n + nblocks * 5 + 4;
    u8* z = malloc(z_n);
    size_t o = 0;
    z[o++] = 0x78, z[o++] = 0x01;
    u32 a = 1, b = 0;
    for (size_t i = 0; i < raw_n; i++) a = (a + raw[i]) % 65521, b = (b + a) % 65521;
    for (size_t i = 0; i < raw_n; i += 65535) {
        u32 n = raw_n - i > 65535 ? 65535 : (u32)(raw_n - i);
        z[o++] = i + n >= raw_n;
        z[o++] = n & 0xFF, z[o++] = n >> 8, z[o++] = ~n & 0xFF, z[o++] = (~n >> 8) & 0xFF;
        memcpy(z + o, raw + i, n);
        o += n;
    }
    be32(z + o, (b << 16) | a);
    o += 4;
    FILE* f = fopen(path, "wb");
    if (!f) return;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    u8 ihdr[13];
    be32(ihdr, (u32)w);
    be32(ihdr + 4, (u32)h);
    ihdr[8] = 8, ihdr[9] = 2, ihdr[10] = 0, ihdr[11] = 0, ihdr[12] = 0;
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", z, (u32)o);
    chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(raw);
    free(z);
    printf("      wrote %s\n", path);
}

// ---- calling the handle's methods as the game does ----------------------------------------------
static u32 vt_call(u32 h, u32 off, u32 a, int args) {
    u32 vt = rd32(h), fn = rd32(vt + off);
    if (fn >= g_table.size || !g_table.data[fn].func) {
        printf("FAIL: no function at 0x%08X (slot +0x%X)\n", fn, off);
        g_fail++;
        return 0;
    }
    void* inst = g_table.data[fn].module_instance;
    if (args == 1) return ((u32(*)(void*, u32))g_table.data[fn].func)(inst, h);
    ((void (*)(void*, u32, u32))g_table.data[fn].func)(inst, h, a);
    return 0;
}

static u32 put_str(const char* s) {
    u32 a = pon_heap_alloc((u32)strlen(s) + 1, 4);
    strcpy((char*)gptr(a), s);
    return a;
}

static void play(const char* outdir, const char* name, int w, int h, double expect_frames, double fps) {
    printf("-- %s into %dx%d\n", name, w, h);
    u32 params = pon_heap_alloc(0x30, 16);
    memset(gptr(params), 0, 0x30);
    wr32(params + 0x00, 3);
    wr32(params + 0x08, (u32)w);
    wr32(params + 0x0C, (u32)h);
    wr32(params + 0x10, 2);
    wr32(params + 0x14, 1);
    u32 work_size = w2c_pon_criMwPly_CalcWorkSize_001CF0A0(NULL, params);
    u32 work = pon_heap_alloc(work_size, 64);
    wr32(params + 0x18, work);
    wr32(params + 0x1C, work_size);
    u32 handle = w2c_pon_criMwPly_Create_001CF9B0(NULL, params);
    CHECK(handle != 0, "criMwPly_Create");
    u32 frame = pon_heap_alloc((u32)(w * h * 4 + 0x10), 16);
    u32 rec = pon_heap_alloc(0x88, 16);
    w2c_pon_criMwPly_StartFname_001D0DB0(NULL, handle, put_str(name));
    int tries = 0;
    do {   // sgMoviePlayer_CRI::Play's start loop
        w2c_pon_criMwPly_GetFrame_001D0A30(NULL, handle, rec);
        w2c_pon_criMwPly_ReleaseFrame_001D03E0(NULL, handle);
        w2c_pon_criMw_ExecServer_001BF890(NULL);
        g_now_us += 16666;
        tries++;
    } while (vt_call(handle, 0x20, 0, 1) == 1 && tries < 240);
    CHECK(vt_call(handle, 0x20, 0, 1) == 2, "started after %d tries, status 2", tries);
    vt_call(handle, 0x28, 1, 2);   // paused for the first update
    g_now_us += 500000;            // (a pause must hold the clock)
    int frames = 0, updates = 0, first_frame_calls = 0, last_index = -1;
    bool pending = true, order_ok = true, alpha_ok = true;
    int shots[4] = {0, 24, 72, -1};
    while (updates < 60 * 120) {   // sgMoviePlayer_CRI::UpdateMovies at 60 Hz
        w2c_pon_criMw_ExecServer_001BF890(NULL);
        u32 st = vt_call(handle, 0x20, 0, 1);
        if (st == 3 || st == 4) break;
        if (pending) vt_call(handle, 0x28, 0, 2);
        pending = false;
        w2c_pon_criMwPly_GetFrame_001D0A30(NULL, handle, rec);
        if (rd32(rec)) {
            int idx = (int)rd32(rec + 0x20);
            if (idx == 0 && (s32)rd32(rec + 8) > 0) first_frame_calls++;
            if (idx <= last_index) order_ok = false;
            last_index = idx;
            memset(gptr(frame), 0, (size_t)w * h * 4);
            w2c_pon_criMwPly_CopyFrame_001D0B50(NULL, handle, rec, frame);
            if (rd8(frame + 3) != 0xFF || rd8(frame + (u32)(w * h * 4) - 1) != 0xFF) alpha_ok = false;
            for (int k = 0; k < 3; k++)
                if (idx == shots[k] || (k == 2 && frames == 0 && idx > shots[k])) {
                    char path[1024];
                    snprintf(path, sizeof path, "%s/%s_%04d.png", outdir, name, idx);
                    write_png(path, (const u8*)gptr(frame), w, h, w * 4);
                }
            frames++;
            w2c_pon_criMwPly_ReleaseFrame_001D03E0(NULL, handle);
        }
        g_now_us += 16667;
        updates++;
    }
    u32 st = vt_call(handle, 0x20, 0, 1);
    {
        char path[1024];
        snprintf(path, sizeof path, "%s/%s_last_%04d.png", outdir, name, last_index);
        write_png(path, (const u8*)gptr(frame), w, h, w * 4);
    }
    double seconds = updates / 60.0;
    CHECK(st == 3, "ended (status %u) after %.2f s of updates", st, seconds);
    CHECK(first_frame_calls == 1, "frame 0 delivered once (the listener's first-frame call)");
    CHECK(order_ok, "frame numbers increase");
    CHECK(alpha_ok, "opaque frames (alpha 0xFF in the first and last texel)");
    CHECK(fabs(last_index + 1 - expect_frames) <= 1, "last frame %d (the stream has %.0f)", last_index, expect_frames);
    CHECK(fabs(seconds - expect_frames / fps) < 0.1, "played in %.2f s (%.0f frames at %.3f fps: %.2f s)", seconds,
          expect_frames, fps, expect_frames / fps);
    int shown = frames;
    double rate = fps < 60 ? fps : 60;
    CHECK(shown >= (int)(expect_frames * fmin(1.0, 60.0 / fps)) - 2, "%d frames shown at 60 Hz updates (%.1f/s)", shown,
          shown / seconds);
    (void)rate;
    vt_call(handle, 0x14, 0, 1);   // Destroy
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: test_movie OUTDIR ISO [name WxH frames fps]...\n");
        return 2;
    }
    pon_mem = calloc(1, 256u << 20);
    g_table.size = 0x00500000;
    g_table.data = calloc(g_table.size, sizeof(wasm_rt_funcref_t));
    // the original function table of the player handle, as in the XBE's .data
    static const u32 vt[16] = {0, 0, 0, 0x001D7F20, 0x001D8240, 0x001CF8D0, 0x001D7A20, 0x001D7620,
                               0x001D7AD0, 0x001D7B30, 0x001D7670, 0x001D7BC0, 0x001D7C00, 0x001D7C50,
                               0x001D7C80, 0x001D7950};
    memcpy(gptr(0x002E4EB8), vt, sizeof vt);
    if (!pon_iso_open(argv[2])) {
        fprintf(stderr, "cannot open %s\n", argv[2]);
        return 2;
    }
    u32 path = pon_heap_alloc(4, 4);
    wr32(path, put_str("d:\\Movies"));
    w2c_pon_criMw_SetPath_001C0080(NULL, path);
    u32 init = pon_heap_alloc(0x20, 4);
    memset(gptr(init), 0, 0x20);
    wrf32(init, 50.0f);
    w2c_pon_criMw_Init_001CFF70(NULL, init);
    for (int i = 3; i + 3 < argc + 1 && i < argc; i += 4) {
        int w = 512, h = 256;
        sscanf(argv[i + 1], "%dx%d", &w, &h);
        play(argv[1], argv[i], w, h, atof(argv[i + 2]), atof(argv[i + 3]));
    }
    // a missing movie: status 4 (the game's "CRI ERROR CAUGHT" path)
    {
        u32 params = pon_heap_alloc(0x30, 16);
        memset(gptr(params), 0, 0x30);
        wr32(params + 8, 512);
        wr32(params + 12, 256);
        u32 hdl = w2c_pon_criMwPly_Create_001CF9B0(NULL, params);
        vt_call(hdl, 0x18, put_str("NoSuchMovie.sfd"), 2);
        w2c_pon_criMw_ExecServer_001BF890(NULL);
        CHECK(vt_call(hdl, 0x20, 0, 1) == 4, "a missing movie reports status 4");
        vt_call(hdl, 0x14, 0, 1);
    }
    printf("%s (%d failed)\n", g_fail ? "FAILED" : "all passed", g_fail);
    return g_fail ? 1 : 0;
}
#endif
