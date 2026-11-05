// d3d_device.c - the D3D device: creation, the frame swap and presenting, the vertical
// blank and swap callbacks, fences, tiles, the gamma ramp; the GL context and renderer
// lock; frame dumps (PON_DUMP_FRAMES=dir).
//
// Swap (XDK 5849, 0x00221020): flags 0 means COPY|FINISH (5). COPY (1) or BYPASSCOPY (2)
// make the front buffer (BufferSurfaces[1]) the render target with no depth buffer and
// bind the back buffer (BufferSurfaces[0]) to texture stage 0 (stages 1-3 cleared); COPY
// also copies the back buffer into it. FINISH (4) shows the front buffer. The game draws
// its 720x480 back buffer into the 640x480 frame buffer itself between Swap(2) and Swap(4).
//
// The vertical blank: the game's callback (sgVBlankCallback, 0x001613BD) counts blanks in
// a global that SwapBackBuffer spin-waits on while it holds the guest lock, so the callback
// runs like the Xbox's vertical blank interrupt: on a host thread of its own, preempting
// whatever guest thread runs (it takes no guest lock; a lock would deadlock with the spin).
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#endif
#include <math.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "d3d_internal.h"

void pon_soak_frame(void);   // port/host/soak/soak.c (PON_SOAK_STATS)

D3DState g_d3d;
pthread_mutex_t g_d3d_lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER;

#ifdef __APPLE__
static CGLContextObj g_cgl;
#endif
static pthread_t g_gl_owner;
static bool g_gl_owner_set;
static int g_lock_depth;
static int g_drawable_w, g_drawable_h;

// ---- the renderer lock and the GL context ------------------------------------------------------
void d3d_enter(void) {
    pthread_mutex_lock(&g_d3d_lock);
    g_lock_depth++;
#ifndef __APPLE__
    pon_gl_enter();   // Linux, Windows: the context follows the guest lock (os/gl.h)
#endif
    pthread_t self = pthread_self();
    if (!g_gl_owner_set || !pthread_equal(self, g_gl_owner)) {
#ifdef __APPLE__
        if (!g_cgl) {
            // The first GL user: SDL made the context current on the main thread.
            if (!CGLGetCurrentContext()) SDL_GL_MakeCurrent(pon_window, pon_gl);
            g_cgl = CGLGetCurrentContext();
            if (!g_cgl) pon_fatal("d3d: no OpenGL context");
        } else {
            CGLSetCurrentContext(g_cgl);
        }
#endif
        if (g_gl_owner_set) pon_log_once("d3d-thread-switch", "d3d: GL context moved to another thread (loading screen)");
        g_gl_owner = self;
        g_gl_owner_set = true;
    }
    d3d_gl_init();
}

void d3d_leave(void) {
    g_lock_depth--;
#ifndef __APPLE__
    pon_gl_leave();
#endif
    pthread_mutex_unlock(&g_d3d_lock);
}

void d3d_log_gl_errors(const char* where) {
    for (int i = 0; i < 8; i++) {
        GLenum e = glGetError();
        if (e == GL_NO_ERROR) return;
        char key[96];
        snprintf(key, sizeof key, "gl-error-%s-%x", where, e);
        pon_log_once(key, "d3d: GL error 0x%X in %s", e, where);
    }
}

void pon_render_on_resize(int w, int h) {
    g_drawable_w = w;
    g_drawable_h = h;
}

// ---- hashing ---------------------------------------------------------------------------------
u64 d3d_hash(const void* p, size_t n) {
    const u8* b = p;
    u64 h0 = 0x9E3779B97F4A7C15ull ^ n, h1 = 0xC2B2AE3D27D4EB4Full, h2 = 0x165667B19E3779F9ull, h3 = 0x27D4EB2F165667C5ull;
    const u64 m = 0x9FB21C651E98DF25ull;
    size_t i = 0;
    for (; i + 32 <= n; i += 32) {
        u64 a, c, d, e;
        memcpy(&a, b + i, 8);
        memcpy(&c, b + i + 8, 8);
        memcpy(&d, b + i + 16, 8);
        memcpy(&e, b + i + 24, 8);
        h0 = (h0 ^ a) * m;
        h1 = (h1 ^ c) * m;
        h2 = (h2 ^ d) * m;
        h3 = (h3 ^ e) * m;
        h0 ^= h0 >> 29;
        h1 ^= h1 >> 29;
        h2 ^= h2 >> 29;
        h3 ^= h3 >> 29;
    }
    for (; i + 8 <= n; i += 8) {
        u64 a;
        memcpy(&a, b + i, 8);
        h0 = (h0 ^ a) * m;
        h0 ^= h0 >> 29;
    }
    for (; i < n; i++) h1 = (h1 ^ b[i]) * m;
    u64 h = h0 ^ (h1 * 3) ^ (h2 * 5) ^ (h3 * 7);
    h ^= h >> 31;
    h *= m;
    h ^= h >> 29;
    return h;
}

// ---- the vertical blank -----------------------------------------------------------------------
// The game's blanks follow the display's refresh when it is 60 Hz or a multiple (120 Hz:
// every second refresh), through a CoreVideo display link; otherwise, and whenever the
// link stops (display asleep), a 60 Hz timer. A free-running timer drifts against the
// display: the game presents right after its blank (SwapBackBuffer), so presents then
// wander across the display's refreshes and frames are shown for 1 or 3 refreshes
// instead of 2 at times (judder). CoreVideo is loaded at run time (the app does not link
// it); PON_VBLANK=timer turns the display link off.
static pthread_t g_vblank_thread;
static volatile u32 g_vblank_count;
static volatile u64 g_vblank_us;      // time of the last blank (pacing statistics)

static pthread_mutex_t g_dl_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_dl_cond = PTHREAD_COND_INITIALIZER;
static volatile u64 g_dl_refreshes;   // display refreshes seen by the link
static u32 g_dl_div;                  // refreshes per game blank; 0: the timer
static bool g_dl_on;                  // the link runs (also with the timer: pacing statistics)

#ifdef __APPLE__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include <CoreVideo/CoreVideo.h>
#include <dlfcn.h>

static CVReturn dl_callback(CVDisplayLinkRef link, const CVTimeStamp* now, const CVTimeStamp* out, CVOptionFlags fin,
                            CVOptionFlags* fout, void* user) {
    (void)link, (void)now, (void)out, (void)fin, (void)fout, (void)user;
    pthread_mutex_lock(&g_dl_lock);
    g_dl_refreshes++;
    pthread_cond_broadcast(&g_dl_cond);
    pthread_mutex_unlock(&g_dl_lock);
    return kCVReturnSuccess;
}

// Starts a display link on the main display; returns the refreshes per 60 Hz blank, or 0
// (the timer; the link still runs for the pacing statistics).
static u32 display_link_start(double hz) {
    const char* mode = getenv("PON_VBLANK");
    bool timer = mode && !strcmp(mode, "timer");
    void* cv = dlopen("/System/Library/Frameworks/CoreVideo.framework/CoreVideo", RTLD_LAZY);
    void* cg = dlopen("/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics", RTLD_LAZY);
    __typeof__(&CVDisplayLinkCreateWithActiveCGDisplays) create = cv ? dlsym(cv, "CVDisplayLinkCreateWithActiveCGDisplays") : NULL;
    __typeof__(&CVDisplayLinkSetCurrentCGDisplay) set_display = cv ? dlsym(cv, "CVDisplayLinkSetCurrentCGDisplay") : NULL;
    __typeof__(&CVDisplayLinkSetOutputCallback) set_cb = cv ? dlsym(cv, "CVDisplayLinkSetOutputCallback") : NULL;
    __typeof__(&CVDisplayLinkGetNominalOutputVideoRefreshPeriod) period = cv ? dlsym(cv, "CVDisplayLinkGetNominalOutputVideoRefreshPeriod") : NULL;
    __typeof__(&CVDisplayLinkStart) start = cv ? dlsym(cv, "CVDisplayLinkStart") : NULL;
    __typeof__(&CGMainDisplayID) main_display = cg ? dlsym(cg, "CGMainDisplayID") : NULL;
    if (!create || !set_display || !set_cb || !period || !start || !main_display) {
        pon_log("d3d", "vertical blank: no CoreVideo display link; a %.0f Hz timer", hz);
        return 0;
    }
    CVDisplayLinkRef link = NULL;
    if (create(&link) != kCVReturnSuccess || !link) return 0;
    set_display(link, main_display());
    CVTime p = period(link);
    double refresh = (p.flags & kCVTimeIsIndefinite) || !p.timeValue ? 0 : (double)p.timeScale / (double)p.timeValue;
    u32 div = refresh > 0 ? (u32)(refresh / hz + 0.5) : 0;
    set_cb(link, dl_callback, NULL);
    g_dl_on = start(link) == kCVReturnSuccess;
    if (!g_dl_on) return 0;
    if (!div || fabs(refresh / div - hz) > hz * 0.02) {
        pon_log("d3d", "vertical blank: the display refreshes at %.2f Hz, not a multiple of %.0f Hz; a timer", refresh, hz);
        return 0;
    }
    if (timer) {
        pon_log("d3d", "vertical blank: a %.0f Hz timer (PON_VBLANK=timer; the display refreshes at %.2f Hz)", hz, refresh);
        return 0;
    }
    pon_log("d3d", "vertical blank: every %u. refresh of the display (%.2f Hz, display link)", div, refresh);
    return div;
}
#pragma clang diagnostic pop
#else
// Linux, Windows: no display link here yet; the 60 Hz timer.
static u32 display_link_start(double hz) {
    (void)g_dl_on;
    pon_log("d3d", "vertical blank: a %.0f Hz timer", hz);
    return 0;
}
#endif

// Guest threads waiting for the game's next blank (PonPort_WaitVBlank).
static pthread_mutex_t g_blank_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_blank_cond = PTHREAD_COND_INITIALIZER;

static void vblank_tick(void) {
    g_vblank_us = pon_ticks_us();
    g_vblank_count++;
    u32 cb = g_d3d.vblank_cb;
    if (cb) pon_callv1(cb, 0);   // as the interrupt: no guest lock (see the file comment)
    pthread_mutex_lock(&g_blank_lock);
    pthread_cond_broadcast(&g_blank_cond);
    pthread_mutex_unlock(&g_blank_lock);
}

// Port-only import (SwapBackBuffer under PON_PORT): returns once the guest counter at
// `count` (the game's blank count, advanced by its callback above) is no longer `seen`,
// sleeping with the guest lock released instead of the original's spin. A 50 ms
// timeout re-checks in case a blank was missed.
void w2c_pon_PonPort_WaitVBlank(struct w2c_pon* ctx, u32 count, u32 seen) {
    (void)ctx;
    if (rd32(count) != seen) return;
    int depth = pon_block_begin();
    pthread_mutex_lock(&g_blank_lock);
    for (int i = 0; i < 4 && rd32(count) == seen; i++) {
        struct timespec dl;
        clock_gettime(CLOCK_REALTIME, &dl);
        dl.tv_nsec += 50 * 1000000L;
        if (dl.tv_nsec >= 1000000000L) dl.tv_sec++, dl.tv_nsec -= 1000000000L;
        pthread_cond_timedwait(&g_blank_cond, &g_blank_lock, &dl);
    }
    pthread_mutex_unlock(&g_blank_lock);
    pon_block_end(depth);
}

static void* vblank_main(void* unused) {
    (void)unused;
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
    // The callback is guest code: this thread gets wasm2c thread state and a shadow stack.
    wasm_rt_init_thread();
    u32 stack = pon_heap_alloc(64 * 1024, 16);
    pon_guest_sp = stack + 64 * 1024;
    u32 hz = g_d3d.pp_refresh ? g_d3d.pp_refresh : 60;
    u64 period_ns = 1000000000ull / hz;
    g_dl_div = display_link_start(hz);
    u64 seen = 0, stall_mark = 0;
    bool stalled = false;   // the link stopped (display asleep): timer blanks until it runs again
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    u64 next = (u64)now.tv_sec * 1000000000ull + (u64)now.tv_nsec + period_ns;
    for (;;) {
        if (g_dl_div && stalled) {
            pthread_mutex_lock(&g_dl_lock);
            if (g_dl_refreshes != stall_mark) {
                stalled = false;
                seen = g_dl_refreshes;
            }
            pthread_mutex_unlock(&g_dl_lock);
        }
        if (g_dl_div && !stalled) {
            // the next g_dl_div refreshes; none within two blanks: the timer takes over
            pthread_mutex_lock(&g_dl_lock);
            if (!seen) seen = g_dl_refreshes;
            struct timespec dl;
            clock_gettime(CLOCK_REALTIME, &dl);
            u64 t = (u64)dl.tv_nsec + 2 * period_ns;
            dl.tv_sec += (time_t)(t / 1000000000ull);
            dl.tv_nsec = (long)(t % 1000000000ull);
            int rc = 0;
            while (g_dl_refreshes < seen + g_dl_div && rc == 0) rc = pthread_cond_timedwait(&g_dl_cond, &g_dl_lock, &dl);
            bool ok = g_dl_refreshes >= seen + g_dl_div;
            if (ok) {
                seen += g_dl_div;
                if (g_dl_refreshes - seen >= g_dl_div) seen = g_dl_refreshes;   // fell behind: no burst
            } else {
                stalled = true;
                stall_mark = g_dl_refreshes;
            }
            pthread_mutex_unlock(&g_dl_lock);
            if (!ok) {
                pon_log_once("d3d-vblank-stall", "d3d: no display refresh for two blanks (display asleep?): timer blanks meanwhile");
                clock_gettime(CLOCK_MONOTONIC, &now);
                next = (u64)now.tv_sec * 1000000000ull + (u64)now.tv_nsec + period_ns;
            }
            vblank_tick();
            continue;
        }
        clock_gettime(CLOCK_MONOTONIC, &now);
        u64 t = (u64)now.tv_sec * 1000000000ull + (u64)now.tv_nsec;
        if (next > t) {
            u64 d = next - t;
            struct timespec ts = {(time_t)(d / 1000000000ull), (long)(d % 1000000000ull)};
            nanosleep(&ts, NULL);
        } else if (t - next > 10 * period_ns) {
            next = t;   // fell far behind (debugger, sleep): no burst of blanks
        }
        next += period_ns;
        vblank_tick();
    }
    return NULL;
}

static void vblank_start(void) {
    static bool started;
    if (started) return;
    started = true;
    pthread_create(&g_vblank_thread, NULL, vblank_main, NULL);
}

// ---- device creation -------------------------------------------------------------------------
// D3D's default render and texture stage states (the XDK's initial values).
static void default_states(void) {
    memset(g_d3d.rs, 0, sizeof g_d3d.rs);
    u32* rs = g_d3d.rs;
    rs[XRS_ZFUNC] = 0x203;   // D3DCMP_LESSEQUAL
    rs[XRS_ALPHAFUNC] = 0x207;
    rs[XRS_SRCBLEND] = 1;    // ONE
    rs[XRS_DESTBLEND] = 0;   // ZERO
    rs[XRS_ZWRITEENABLE] = 1;
    rs[XRS_SHADEMODE] = 0x1D01;
    rs[XRS_COLORWRITEENABLE] = 0x01010101;
    rs[XRS_STENCILZFAIL] = 0x1E00;
    rs[XRS_STENCILPASS] = 0x1E00;
    rs[XRS_STENCILFUNC] = 0x207;
    rs[XRS_STENCILMASK] = 0xFFFFFFFF;
    rs[XRS_STENCILWRITEMASK] = 0xFFFFFFFF;
    rs[XRS_BLENDOP] = 0x8006;   // ADD
    rs[XRS_FILLMODE] = 0x1B02;
    rs[XRS_BACKFILLMODE] = 0x1B02;
    rs[XRS_ZENABLE] = 1;
    rs[XRS_STENCILFAIL] = 0x1E00;
    rs[XRS_FRONTFACE] = 0x900;   // CW
    rs[XRS_CULLMODE] = 0x901;    // CCW
    rs[XRS_LINEWIDTH] = f2u(1.0f);
    rs[XRS_MULTISAMPLEMASK] = 0xFFFFFFFF;
    rs[XRS_LOGICOP] = 0;
    for (int i = 0; i < XRS_MAX; i++) wr32(XB_RENDERSTATE_ADDR + 4 * i, rs[i]);
    for (int s = 0; s < 4; s++) {
        u32* t = g_d3d.tss[s];
        memset(t, 0, sizeof g_d3d.tss[s]);
        t[XTSS_ADDRESSU] = t[XTSS_ADDRESSV] = t[XTSS_ADDRESSW] = 1;   // WRAP
        t[XTSS_MAGFILTER] = t[XTSS_MINFILTER] = 1;                    // POINT
        t[XTSS_MIPFILTER] = 0;
        t[XTSS_MAXANISOTROPY] = 1;
        t[XTSS_COLOROP] = s == 0 ? 4 : 1;   // MODULATE / DISABLE
        t[XTSS_COLORARG1] = 2;               // TEXTURE
        t[XTSS_COLORARG2] = 1;               // CURRENT
        t[XTSS_ALPHAOP] = s == 0 ? 2 : 1;    // SELECTARG1 / DISABLE
        t[XTSS_ALPHAARG1] = 2;
        t[XTSS_ALPHAARG2] = 1;
    }
    for (int i = 0; i < 16; i++) {
        g_d3d.vdata[i][0] = g_d3d.vdata[i][1] = g_d3d.vdata[i][2] = 0;
        g_d3d.vdata[i][3] = 1;
    }
    g_d3d.gamma_identity = true;
    for (int c = 0; c < 3; c++)
        for (int i = 0; i < 256; i++) g_d3d.gamma[c][i] = (u16)i;
}

// The app's icon (Dock, app switcher): the game's dashboard title image, the XBE's
// $$XTIMAGE section (loaded at 0x004A6F60): an XPR0 bundle {"XPR0", total size, header
// size, texture header {Common, Data, Lock, Format, Size}}, the texels at header size +
// Data; 128x128 DXT1 with transparent corners.
#define XBE_TITLE_IMAGE 0x004A6F60u

static void set_app_icon(void) {
    if (!pon_is_main_thread() || memcmp(gptr(XBE_TITLE_IMAGE), "XPR0", 4)) return;
    u32 hdr = rd32(XBE_TITLE_IMAGE + 8), tex = XBE_TITLE_IMAGE + 12;
    xt_desc d;
    xt_describe(rd32(tex + XB_RES_FORMAT), rd32(tex + XB_RES_SIZE), &d);
    if (!d.compressed || d.width > 512 || d.height > 512 || hdr + rd32(tex + XB_RES_DATA) >= 0x2800) return;
    u32* px = malloc((size_t)d.width * d.height * 4);
    if (!px) return;
    xt_dxt_decode_level(d.kind, gptr(XBE_TITLE_IMAGE + hdr + rd32(tex + XB_RES_DATA)), d.width, d.height, px);
    SDL_Surface* icon = SDL_CreateSurfaceFrom((int)d.width, (int)d.height, SDL_PIXELFORMAT_ARGB8888, px, (int)d.width * 4);
    if (icon && SDL_SetWindowIcon(pon_window, icon)) pon_log("d3d", "app icon: the title image (%ux%u)", d.width, d.height);
    if (icon) SDL_DestroySurface(icon);
    free(px);
}

// Direct3D_CreateDevice(adapter, type, window, flags, D3DPRESENT_PARAMETERS*, IDirect3DDevice8**).
// The game gives its own frame/back/depth surfaces (BufferSurfaces, DepthStencilSurface).
u32 w2c_pon_Direct3D_CreateDevice(struct w2c_pon* ctx, u32 adapter, u32 type, u32 window, u32 flags, u32 pp,
                                  u32 device_out) {
    (void)ctx;
    D3D_ENTER();
    default_states();
    u32 bbw = rd32(pp + 0x00), bbh = rd32(pp + 0x04);
    g_d3d.pp_flags = rd32(pp + 0x28);
    g_d3d.pp_refresh = rd32(pp + 0x2C);
    for (int i = 0; i < 3; i++) g_d3d.pp_buffers[i] = rd32(pp + 0x34 + 4 * i);
    g_d3d.pp_depth = rd32(pp + 0x40);
    pon_log("d3d",
            "CreateDevice: %ux%u format 0x%X count %u multisample 0x%X swap %u flags 0x%X %u Hz interval 0x%X; "
            "buffers 0x%08X 0x%08X 0x%08X depth 0x%08X",
            bbw, bbh, rd32(pp + 0x08), rd32(pp + 0x0C), rd32(pp + 0x10), rd32(pp + 0x14), g_d3d.pp_flags,
            g_d3d.pp_refresh, rd32(pp + 0x30), g_d3d.pp_buffers[0], g_d3d.pp_buffers[1], g_d3d.pp_buffers[2],
            g_d3d.pp_depth);
    if (!g_d3d.pp_buffers[0]) pon_log_once("d3d-no-buffers", "d3d: CreateDevice without BufferSurfaces: unsupported");
    g_d3d.rt = g_d3d.pp_buffers[0];
    g_d3d.ds = g_d3d.pp_depth;
    g_d3d.vp = (XbViewport){0, 0, bbw, bbh, 0.0f, 1.0f};
    g_d3d.shader_constant_mode = 0;
    g_d3d.clip_near = 0.0f;
    g_d3d.clip_far = 16777215.0f;
    {
        extern void d3d_ps_set(u32 handle);
        d3d_ps_set(0);
    }
    // The device object: the game keeps the pointer; a zeroed block is enough.
    static u32 device;
    if (!device) {
        device = pon_heap_alloc(0x100, 16);
        memset(gptr(device), 0, 0x100);
    }
    if (device_out) wr32(device_out, device);
    g_d3d.created = true;
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(pon_window, &w, &h);
    if (!g_drawable_w) {
        g_drawable_w = w;
        g_drawable_h = h;
    }
    D3D_LEAVE();
    vblank_start();
    set_app_icon();
    return 0;
}

void w2c_pon_D3D_SetPushBufferSize(struct w2c_pon* ctx, u32 size, u32 kickoff) {
    (void)ctx;
    (void)size;
    (void)kickoff;
}

u32 w2c_pon_D3DDevice_Release(struct w2c_pon* ctx) {
    (void)ctx;
    pon_log("d3d", "D3DDevice_Release");
    return 0;
}

void w2c_pon_D3DDevice_SetVerticalBlankCallback(struct w2c_pon* ctx, u32 cb) {
    (void)ctx;
    g_d3d.vblank_cb = cb;
}

void w2c_pon_D3DDevice_SetSwapCallback(struct w2c_pon* ctx, u32 cb) {
    (void)ctx;
    g_d3d.swap_cb = cb;
}

// The colour of the HDTV overscan border (writes a RAMDAC register when the display is
// an HDTV; 0x0021CFB0 has no symbol): nothing to do on the Mac.
void w2c_pon_D3DDevice_Unknown_0021CFB0(struct w2c_pon* ctx, u32 colour) {
    (void)ctx;
    (void)colour;
}

// ---- tiles, gamma ----------------------------------------------------------------------------
// D3DTILE {Flags, pMemory, Size, Pitch, ZStartTag, ZOffset}: memory layout hints of the
// NV2A's tiled regions; the GL renderer only keeps them for GetTile.
void w2c_pon_D3DDevice_SetTile(struct w2c_pon* ctx, u32 index, u32 tile) {
    (void)ctx;
    if (index >= 8) return;
    for (int i = 0; i < 6; i++) g_d3d.tiles[index][i] = tile ? rd32(tile + 4 * i) : 0;
}

void w2c_pon_D3DDevice_GetTile(struct w2c_pon* ctx, u32 index, u32 tile) {
    (void)ctx;
    if (index >= 8 || !tile) return;
    for (int i = 0; i < 6; i++) wr32(tile + 4 * i, g_d3d.tiles[index][i]);
}

// D3DGAMMARAMP: red[256], green[256], blue[256] bytes; applied when presenting.
void w2c_pon_D3DDevice_SetGammaRamp(struct w2c_pon* ctx, u32 flags, u32 ramp) {
    (void)ctx;
    (void)flags;
    if (!ramp) return;
    D3D_ENTER();
    bool identity = true;
    for (int c = 0; c < 3; c++)
        for (int i = 0; i < 256; i++) {
            g_d3d.gamma[c][i] = rd8(ramp + c * 256 + i);
            if (g_d3d.gamma[c][i] != i) identity = false;
        }
    g_d3d.gamma_identity = identity;
    extern void d3d_present_gamma_changed(void);
    d3d_present_gamma_changed();
    D3D_LEAVE();
}

// ---- fences and idling -------------------------------------------------------------------------
// GL work is issued in order and every upload copies guest memory at draw time, so the
// CPU may reuse memory as soon as a draw returns: fences are passed at once.
u32 w2c_pon_D3DDevice_InsertFence(struct w2c_pon* ctx) {
    (void)ctx;
    return ++g_d3d.fence;
}

void w2c_pon_D3DDevice_BlockOnFence(struct w2c_pon* ctx, u32 fence) {
    (void)ctx;
    (void)fence;
}

void w2c_pon_D3DDevice_BlockUntilIdle(struct w2c_pon* ctx) { (void)ctx; }

void w2c_pon_D3DDevice_KickPushBuffer(struct w2c_pon* ctx) {
    (void)ctx;
    D3D_ENTER();
    glFlush();
    D3D_LEAVE();
}

// ---- presenting -------------------------------------------------------------------------------
static GLuint g_present_prog, g_present_vao, g_gamma_tex;
static GLint g_present_loc_src, g_present_loc_gamma, g_present_loc_use_gamma;
static bool g_gamma_dirty = true;

void d3d_present_gamma_changed(void) { g_gamma_dirty = true; }

static GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        pon_log("d3d", "present shader: %s", log);
    }
    return s;
}

static void present_init(void) {
    static const char* vs =
        "#version 410 core\n"
        "out vec2 uv;\n"
        "void main() {\n"
        "  vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n"
        "  uv = vec2(p.x, 1.0 - p.y);\n"   // the surface's row 0 is the top of the picture
        "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
        "}\n";
    static const char* fs =
        "#version 410 core\n"
        "in vec2 uv;\n"
        "uniform sampler2D src;\n"
        "uniform sampler2D gamma;\n"
        "uniform bool use_gamma;\n"
        "out vec4 color;\n"
        "void main() {\n"
        "  vec3 c = texture(src, uv).rgb;\n"
        "  if (use_gamma) {\n"
        "    vec3 i = clamp(c, 0.0, 1.0) * (255.0 / 256.0) + 0.5 / 256.0;\n"
        "    c = vec3(texture(gamma, vec2(i.r, 0.5)).r, texture(gamma, vec2(i.g, 0.5)).g, texture(gamma, vec2(i.b, 0.5)).b);\n"
        "  }\n"
        "  color = vec4(c, 1.0);\n"
        "}\n";
    g_present_prog = glCreateProgram();
    glAttachShader(g_present_prog, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_present_prog, compile(GL_FRAGMENT_SHADER, fs));
    glBindFragDataLocation(g_present_prog, 0, "color");
    glLinkProgram(g_present_prog);
    g_present_loc_src = glGetUniformLocation(g_present_prog, "src");
    g_present_loc_gamma = glGetUniformLocation(g_present_prog, "gamma");
    g_present_loc_use_gamma = glGetUniformLocation(g_present_prog, "use_gamma");
    glGenVertexArrays(1, &g_present_vao);
    glGenTextures(1, &g_gamma_tex);
    glBindTexture(GL_TEXTURE_2D, g_gamma_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// ---- frame dumps --------------------------------------------------------------------------------
static const char* g_dump_dir;
static u32 g_dump_every = 30, g_dump_max = 400, g_dumped;
static u64 g_dump_from;

static void dump_init(void) {
    static bool done;
    if (done) return;
    done = true;
    g_dump_dir = getenv("PON_DUMP_FRAMES");
    if (g_dump_dir && !*g_dump_dir) g_dump_dir = NULL;
    if (getenv("PON_DUMP_EVERY")) g_dump_every = (u32)atoi(getenv("PON_DUMP_EVERY"));
    if (getenv("PON_DUMP_MAX")) g_dump_max = (u32)atoi(getenv("PON_DUMP_MAX"));
    if (getenv("PON_DUMP_FROM")) g_dump_from = (u64)atoll(getenv("PON_DUMP_FROM"));
    if (!g_dump_every) g_dump_every = 1;
    if (g_dump_dir) {
        mkdir(g_dump_dir, 0755);
        pon_log("d3d", "dumping every %u. frame (at most %u) to %s", g_dump_every, g_dump_max, g_dump_dir);
    }
}

// Saves a surface's GL texture as PNG (rows top to bottom as in memory).
bool d3d_save_texture_png(GLuint tex, u32 w, u32 h, const char* path) {
    u8* px = malloc((size_t)w * h * 4);
    if (!px) return false;
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (size_t i = 0; i < (size_t)w * h; i++) px[i * 4 + 3] = 255;
    SDL_Surface* s = SDL_CreateSurfaceFrom((int)w, (int)h, SDL_PIXELFORMAT_ABGR8888, px, (int)w * 4);
    bool ok = s && SDL_SavePNG(s, path);
    if (s) SDL_DestroySurface(s);
    free(px);
    return ok;
}

// The window's picture as presented (black bars included); rows flipped to top-down.
static bool save_window_png(int w, int h, const char* path) {
    u8* px = malloc((size_t)w * h * 4);
    if (!px) return false;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    u8* row = malloc((size_t)w * 4);
    for (int y = 0; row && y < h / 2; y++) {
        memcpy(row, px + (size_t)y * w * 4, (size_t)w * 4);
        memcpy(px + (size_t)y * w * 4, px + (size_t)(h - 1 - y) * w * 4, (size_t)w * 4);
        memcpy(px + (size_t)(h - 1 - y) * w * 4, row, (size_t)w * 4);
    }
    free(row);
    for (size_t i = 0; i < (size_t)w * h; i++) px[i * 4 + 3] = 255;
    SDL_Surface* s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_ABGR8888, px, w * 4);
    bool ok = s && SDL_SavePNG(s, path);
    if (s) SDL_DestroySurface(s);
    free(px);
    return ok;
}

// Script shots (`shot PATH`) and PON_DUMP_FRAMES. PON_SHOT_WINDOW=1: a script shot also
// saves the window (PATH with _window before .png).
static void dump_frame(GLuint tex, u32 w, u32 h, int dw, int dh) {
    const char* shot = pon_script_take_shot();
    if (shot) pon_log("d3d", "frame %llu saved to %s%s", (unsigned long long)g_d3d.frame, shot,
                      d3d_save_texture_png(tex, w, h, shot) ? "" : " (failed)");
    if (shot && getenv("PON_SHOT_WINDOW") && atoi(getenv("PON_SHOT_WINDOW"))) {
        char path[1200];
        size_t n = strlen(shot);
        if (n > 4 && !strcmp(shot + n - 4, ".png")) snprintf(path, sizeof path, "%.*s_window.png", (int)(n - 4), shot);
        else snprintf(path, sizeof path, "%s_window.png", shot);
        pon_log("d3d", "window %dx%d saved to %s%s", dw, dh, path, save_window_png(dw, dh, path) ? "" : " (failed)");
    }
    if (!g_dump_dir || g_dumped >= g_dump_max || g_d3d.frame < g_dump_from) return;
    if (g_d3d.frame % g_dump_every) return;
    char path[1200];
    snprintf(path, sizeof path, "%s/frame_%06llu.png", g_dump_dir, (unsigned long long)g_d3d.frame);
    if (d3d_save_texture_png(tex, w, h, path)) g_dumped++;
}

// Shows a surface in the window: scaled to fit (4:3, or 16:9 with the widescreen flag) with
// black bars, flipped (the surface's row 0 is the top), through the gamma ramp. Frame dumps
// and script shots are the surface at its GL size (the render scale).
void d3d_present(u32 front) {
    dump_init();
    if (!g_present_prog) present_init();
    u32 sw = 0, sh = 0;
    GLuint tex = d3d_surface_texture(front, &sw, &sh);
    int dw = g_drawable_w, dh = g_drawable_h;
    if (dw <= 0 || dh <= 0) SDL_GetWindowSizeInPixels(pon_window, &dw, &dh);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glViewport(0, 0, dw, dh);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (tex) {
        double aspect = (g_d3d.pp_flags & 0x10) ? 16.0 / 9.0 : 4.0 / 3.0;
        int vw = dw, vh = (int)(dw / aspect + 0.5);
        if (vh > dh) {
            vh = dh;
            vw = (int)(dh * aspect + 0.5);
        }
        glViewport((dw - vw) / 2, (dh - vh) / 2, vw, vh);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glUseProgram(g_present_prog);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, g_gamma_tex);
        if (g_gamma_dirty) {
            u8 lut[256 * 4];
            for (int i = 0; i < 256; i++) {
                lut[i * 4 + 0] = (u8)g_d3d.gamma[0][i];
                lut[i * 4 + 1] = (u8)g_d3d.gamma[1][i];
                lut[i * 4 + 2] = (u8)g_d3d.gamma[2][i];
                lut[i * 4 + 3] = 255;
            }
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, lut);
            g_gamma_dirty = false;
        }
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glBindSampler(0, 0);
        glBindSampler(1, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glUniform1i(g_present_loc_src, 0);
        glUniform1i(g_present_loc_gamma, 1);
        glUniform1i(g_present_loc_use_gamma, !g_d3d.gamma_identity);
        glBindVertexArray(g_present_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        dump_frame(tex, sw, sh, dw, dh);
    }
    d3d_log_gl_errors("present");
    d3d_targets_invalidate();   // the default framebuffer and program are bound now
}

// ---- frame pacing statistics (PON_D3D_PACING=1: one log line per 300 frames; =N: per N) -------
// Per frame: the time between presents (taken when CGLFlushDrawable is called), the time
// from the game's last vertical blank to the present, how long CGLFlushDrawable blocked,
// and the game's blanks since the previous present (2 = its 30 fps).
typedef struct {
    u32 n;
    double sum, sum2, min, max;
} PaceStat;

static void pace_add(PaceStat* p, double v) {
    if (!p->n || v < p->min) p->min = v;
    if (!p->n || v > p->max) p->max = v;
    p->sum += v;
    p->sum2 += v * v;
    p->n++;
}

static double pace_sd(const PaceStat* p) {
    double avg = p->sum / p->n, var = p->sum2 / p->n - avg * avg;
    return var > 0 ? sqrt(var) : 0.0;
}

static struct {
    int on;
    u64 last_us, last_refresh;
    u32 last_vblank, frames, slow, vb_hist[6], dr_hist[5];
    PaceStat interval, latency, flush;
} g_pace = {-1};

static void pacing_frame(u64 present_us, u64 blank_us, u64 flush_us) {
    if (g_pace.on < 0) g_pace.on = getenv("PON_D3D_PACING") ? atoi(getenv("PON_D3D_PACING")) : 0;
    if (!g_pace.on) return;
    u32 vb = g_vblank_count;
    u64 refresh = g_dl_refreshes;
    if (g_pace.last_us) {
        // display refreshes between two presents: 2 = each frame shown for two refreshes
        u64 dr = refresh - g_pace.last_refresh;
        g_pace.dr_hist[dr < 4 ? dr : 4]++;
        double dt = (present_us - g_pace.last_us) / 1000.0;
        pace_add(&g_pace.interval, dt);
        pace_add(&g_pace.latency, (double)(present_us - blank_us) / 1000.0);
        pace_add(&g_pace.flush, flush_us / 1000.0);
        if (dt > 1000.0 / 30 * 1.25) g_pace.slow++;
        u32 dv = vb - g_pace.last_vblank;
        g_pace.vb_hist[dv < 5 ? dv : 5]++;
        if (++g_pace.frames == (g_pace.on > 1 ? (u32)g_pace.on : 300u)) {
            const PaceStat *i = &g_pace.interval, *l = &g_pace.latency, *f = &g_pace.flush;
            pon_log("pacing",
                    "%u frames: %.2f fps; present interval avg %.2f sd %.2f min %.2f max %.2f ms (%u over 41.7); "
                    "blank to present avg %.2f sd %.2f max %.2f ms; flush avg %.2f max %.2f ms; blanks per frame "
                    "1:%u 2:%u 3:%u 4:%u 5+:%u; display refreshes per frame 0:%u 1:%u 2:%u 3:%u 4+:%u",
                    g_pace.frames, 1000.0 * i->n / i->sum, i->sum / i->n, pace_sd(i), i->min, i->max, g_pace.slow, l->sum / l->n,
                    pace_sd(l), l->max, f->sum / f->n, f->max, g_pace.vb_hist[1], g_pace.vb_hist[2],
                    g_pace.vb_hist[3], g_pace.vb_hist[4], g_pace.vb_hist[5], g_pace.dr_hist[0], g_pace.dr_hist[1],
                    g_pace.dr_hist[2], g_pace.dr_hist[3], g_pace.dr_hist[4]);
            int on = g_pace.on;
            memset(&g_pace, 0, sizeof g_pace);
            g_pace.on = on;
        }
    }
    g_pace.last_us = present_us;
    g_pace.last_vblank = vb;
    g_pace.last_refresh = refresh;
}

// D3DDevice_Swap(flags): see the file comment. Returns nothing to the game (the XDK
// returns the swap count; the game ignores it).
void w2c_pon_D3DDevice_Swap(struct w2c_pon* ctx, u32 flags) {
    (void)ctx;
    if (flags == 0) flags = 5;
    D3D_ENTER();
    if (flags & 3) {
        u32 back = g_d3d.pp_buffers[0], front = g_d3d.pp_buffers[1];
        if (front) {
            if (flags & 1) {
                // COPY: the back buffer scaled into the front buffer.
                RtEntry* b = d3d_rt_for_surface(back);
                RtEntry* f = d3d_rt_for_surface(front);
                if (b && f) {
                    static GLuint fbo[2];
                    if (!fbo[0]) glGenFramebuffers(2, fbo);
                    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo[0]);
                    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, b->tex, 0);
                    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo[1]);
                    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f->tex, 0);
                    glDisable(GL_SCISSOR_TEST);
                    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
                    glBlitFramebuffer(0, 0, (GLint)b->sw, (GLint)b->sh, 0, 0, (GLint)f->sw, (GLint)f->sh,
                                      GL_COLOR_BUFFER_BIT, GL_LINEAR);
                    f->rendered = true;
                    d3d_targets_invalidate();
                }
            }
            g_d3d.rt = front;
            g_d3d.ds = 0;
            g_d3d.tex[0] = back;
            g_d3d.tex[1] = g_d3d.tex[2] = g_d3d.tex[3] = 0;
            d3d_targets_invalidate();
        }
    }
    if (flags & 4) {
        u32 front = g_d3d.pp_buffers[1] ? g_d3d.pp_buffers[1] : g_d3d.pp_buffers[0];
        d3d_present(front);
        if (getenv("PON_D3D_STATS") && g_d3d.frame % 60 == 0) {
            char buf[256];
            d3d_texture_stats(buf, sizeof buf);
            pon_log("d3d", "frame %llu: %s", (unsigned long long)g_d3d.frame, buf);
        }
        d3d_texture_frame_end();
        // Show it (vsync) with the guest lock given up; the renderer lock is released
        // before the guest lock is taken back (lock order: guest, then renderer).
        int depth = pon_block_begin();
        u64 blank_us = g_vblank_us;   // (read first: a blank may come during the flush)
        u64 flush_t0 = pon_ticks_us();
#ifdef __APPLE__
        CGLFlushDrawable(g_cgl);
#else
        SDL_GL_SwapWindow(pon_window);   // (the context is released at d3d_leave: os/gl.h)
#endif
        u64 flush_us = pon_ticks_us() - flush_t0;
        d3d_leave();
        pon_block_end(depth);
        pacing_frame(flush_t0, blank_us, flush_us);
        g_d3d.swap_count++;
        g_d3d.frame++;
        if (g_d3d.swap_cb) pon_callv1(g_d3d.swap_cb, 0);
        pon_script_on_frame();
        pon_soak_frame();   // PON_SOAK_STATS (port/host/soak/soak.c)
        pon_pump_events();
        D3D_ENTER();
        g_d3d.rt = g_d3d.pp_buffers[0];
        g_d3d.ds = g_d3d.pp_depth;
        d3d_targets_invalidate();
    }
    D3D_LEAVE();
}
