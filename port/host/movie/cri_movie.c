// cri_movie.c - CRI Sofdec (the movie player library the game links) on pl_mpeg.
//
// The game's side (src/SG/SG_MoviePlayer.cpp) uses 14 library entry points and
// five methods of the player handle's function table:
//   criMw_SetPath("d:\Movies"), criMw_Fn_001C0070(0), criMw_Fn_001BFF30(),
//   criMw_SetErrorCallback, criMw_Init(fps 50/59.94)    once, sgMoviePlayer_CRI()
//   criMwPly_CalcWorkSize / criMwPly_Create(params)        per movie: the frame size
//       (512x256 full screen, 256x128 in a texture), a work buffer the game
//       allocates (GPU region 4 or its heap)
//   handle->vt: StartFname +0x18, GetStatus +0x20, Pause +0x28, Stop +0x1C,
//       Destroy +0x14; criMwPly_StartFname
//   criMw_ExecServer (the library's server, every update)
//   criMwPly_GetFrame(h, frame record at Movie+0x38): +0 non-zero when a frame
//       is due, +8 its width (> 0), +0x20 its number (0 = the first: the
//       listener's "first frame" call)
//   criMwPly_CopyFrame(h, record, buffer): the frame as 32-bit ARGB8888 (memory
//       B, G, R, A) with the create width as the row length; the game then copies
//       it (swizzled or not) into its double-buffered movie texture
//   criMwPly_ReleaseFrame(h)
//   criMw_Finish, criMw_Fn_001BFC00                         shutdown
// The handle is guest memory (in the work buffer) whose first word is the
// original function table (0x002E4EB8 in the XBE's .data); the table's entries
// are original library addresses, and this module puts host functions at those
// indices of the module's indirect-call table, so the game's indirect calls
// land here.
//
// Status (Sofdec's MWE_PLY_STAT): 0 stopped, 1 preparing, 2 playing, 3 ended,
// 4 error. A movie starts preparing; the next server call opens it (playing);
// its clock runs in real time while it plays unpaused, and a frame is due when
// the clock reaches index / frame rate (late frames are decoded and skipped).
//
// The .sfd files are MPEG-1 program streams, 512x256 (in-texture ones 256x128,
// PowerBubble 256x256); three also carry ADX audio, which the Xbox game never
// plays: the library's sound output gets its DirectSound object from a global
// (0x0037C0E0) that nothing writes, so its ADX playback fails ("DirectSound
// Object is NULL", 0x002B57A0). Movie sound comes from NoisePilot instead
// (FMVSoundsV2.bin: movie name -> sound id, Movie2::soundLoad/soundStart).
// Read from the disc image (port/host/iso.h).
#include <math.h>
#include <pthread.h>
#include <stdlib.h>

#include "iso.h"
#include "runtime.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#define PLM_NO_STDIO
#define PL_MPEG_IMPLEMENTATION
#include <stdio.h>
#include "pl_mpeg/pl_mpeg.h"
#pragma clang diagnostic pop

#define CRI_VTABLE 0x002E4EB8u      // the player handle's function table (.data)
#define CRI_VT_SLOTS 16
#define HANDLE_MAGIC 0x564D4C50u     // "PLMV"
#define HANDLE_BYTES 0x40u
#define MAX_MOVIES 8
#define FRAME_RECORD_BYTES 0x88u

enum { ST_STOP = 0, ST_PREP = 1, ST_PLAYING = 2, ST_END = 3, ST_ERROR = 4 };

typedef struct {
    bool used;
    u32 handle;          // guest address
    u32 own_alloc;       // guest allocation made here (no work buffer)
    int width, height;   // the create parameters: the output frame size
    int status;
    bool paused;
    char path[260];
    PonIsoEntry file;
    u64 file_pos;
    plm_t* plm;
    double fps;
    double clock;        // seconds of movie time
    u64 last_us;
    plm_frame_t* frame;  // the frame due (pl_mpeg's memory)
    int frame_index;     // its number; -1 before the first
    bool decoded_all;
    bool held;           // GetFrame handed it out, not released yet
} Movie;

static Movie g_movies[MAX_MOVIES];
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static char g_dir[260] = "Movies";
static u32 g_error_cb, g_error_obj;
static float g_init_fps;
static bool g_vt_installed;

// ---- the disc -----------------------------------------------------------------------
static void load_cb(plm_buffer_t* self, void* user) {
    Movie* m = user;
    if (self->discard_read_bytes) plm_buffer_discard_read_bytes(self);
    size_t room = self->capacity - self->length;
    u64 left = m->file.size > m->file_pos ? m->file.size - m->file_pos : 0;
    size_t want = room < left ? room : (size_t)left;
    size_t got = want ? pon_iso_pread(self->bytes + self->length, want, m->file.offset + m->file_pos) : 0;
    m->file_pos += got;
    self->length += got;
    if (got == 0) self->has_ended = TRUE;
}

static void seek_cb(plm_buffer_t* self, size_t offset, void* user) {
    ((Movie*)user)->file_pos = offset;
}

static size_t tell_cb(plm_buffer_t* self, void* user) {
    return (size_t)((Movie*)user)->file_pos;
}

// "d:\Movies\x.sfd", "Movies\x.sfd" or "x.sfd" (in the SetPath directory).
static bool find_movie(const char* name, char* path, size_t cap, PonIsoEntry* e) {
    const char* n = name;
    if (n[0] && n[1] == ':') n += 2;
    while (*n == '\\' || *n == '/') n++;
    if (name[0] && name[1] == ':') {
        snprintf(path, cap, "%s", n);
        if (pon_iso_find(path, e) && !e->dir) return true;
    }
    snprintf(path, cap, "%s\\%s", g_dir, n);
    if (pon_iso_find(path, e) && !e->dir) return true;
    snprintf(path, cap, "%s", n);
    return pon_iso_find(path, e) && !e->dir;
}

static void close_movie(Movie* m) {
    if (m->plm) plm_destroy(m->plm);   // and its demuxer and buffer
    m->plm = NULL;
    m->frame = NULL;
}

static bool open_movie(Movie* m) {
    close_movie(m);
    m->file_pos = 0;
    plm_buffer_t* buffer = plm_buffer_create_with_callbacks(load_cb, seek_cb, tell_cb, m->file.size, m);
    if (!buffer) return false;
    m->plm = plm_create_with_buffer(buffer, 1);
    if (!m->plm) return false;
    plm_set_audio_enabled(m->plm, 0);   // the ADX streams of three movies: see above
    if (!plm_probe(m->plm, 4 << 20) || plm_get_num_video_streams(m->plm) < 1) {
        pon_log("movie", "%s: no MPEG-1 video found", m->path);
        close_movie(m);
        return false;
    }
    m->fps = plm_get_framerate(m->plm);
    if (!(m->fps > 1.0 && m->fps < 120.0)) m->fps = 30.0;
    m->clock = 0;
    m->frame = NULL;
    m->frame_index = -1;
    m->decoded_all = false;
    m->held = false;
    pon_log("movie", "%s: %dx%d, %.3f fps, into %dx%d", m->path, plm_get_width(m->plm), plm_get_height(m->plm), m->fps,
            m->width, m->height);
    return true;
}

// ---- the clock --------------------------------------------------------------------------
// PON_MOVIE_SKIP=SECONDS (test runs): every movie ends after that much movie time, as if it
// had played to its last frame; the game goes on as after a whole movie. Unset or 0: off.
static double movie_skip_seconds(void) {
    static double s = -1;
    if (s < 0) {
        const char* e = getenv("PON_MOVIE_SKIP");
        s = e ? atof(e) : 0;
        if (!(s > 0)) s = 0;
        if (s > 0) pon_log("movie", "PON_MOVIE_SKIP: movies end after %.2f s", s);
    }
    return s;
}

static void tick(Movie* m) {
    u64 now = pon_ticks_us();
    if (m->status == ST_PLAYING && !m->paused && m->last_us) m->clock += (now - m->last_us) / 1e6;
    m->last_us = now;
    double skip = movie_skip_seconds();
    if (skip > 0 && m->status == ST_PLAYING && m->clock >= skip) {
        pon_log("movie", "%s: skipped at %.2f s (PON_MOVIE_SKIP)", m->path, m->clock);
        m->status = ST_END;
    }
}

// Decodes up to the frame due now; true when a new one is due (a 512x256
// frame takes about half a millisecond: the guest lock is kept).
static bool advance(Movie* m) {
    if (!m->plm || m->status != ST_PLAYING || m->paused) return false;
    int due = (int)floor(m->clock * m->fps + 1e-6);
    if (due <= m->frame_index) return false;
    bool fresh = false;
    while (m->frame_index < due && !m->decoded_all) {
        plm_frame_t* f = plm_decode_video(m->plm);
        if (!f) {
            m->decoded_all = true;
            break;
        }
        m->frame = f;
        m->frame_index++;
        fresh = true;
    }
    // the end: the last frame has had its time
    if (m->decoded_all && m->clock * m->fps >= m->frame_index + 1) m->status = ST_END;
    return fresh;
}

static void server(Movie* m) {
    tick(m);
    if (m->status == ST_PREP) {
        if (open_movie(m)) {
            m->status = ST_PLAYING;
            m->last_us = pon_ticks_us();
        } else {
            m->status = ST_ERROR;
        }
    }
    if (m->status == ST_PLAYING && m->decoded_all && m->clock * m->fps >= m->frame_index + 1) m->status = ST_END;
}

// ---- handles ---------------------------------------------------------------------------
static Movie* movie_of(u32 h, const char* fn) {
    if (h && rd32(h) == CRI_VTABLE && rd32(h + 4) == HANDLE_MAGIC) {
        u32 i = rd32(h + 8);
        if (i < MAX_MOVIES && g_movies[i].used && g_movies[i].handle == h) return &g_movies[i];
    }
    char key[80];
    snprintf(key, sizeof key, "movie:badhandle:%s", fn);
    pon_log_once(key, "movie: %s on 0x%08X, which is no player handle", fn, h);
    return NULL;
}

static void start(Movie* m, u32 name) {
    const char* s = gstr(name);
    close_movie(m);
    m->paused = false;
    m->clock = 0;
    m->frame_index = -1;
    m->held = false;
    if (!s || !find_movie(s, m->path, sizeof m->path, &m->file)) {
        pon_log("movie", "StartFname(%s): not on the disc", s ? s : "(null)");
        snprintf(m->path, sizeof m->path, "%s", s ? s : "");
        m->status = ST_ERROR;
        return;
    }
    m->status = ST_PREP;
}

// The function table's methods (cdecl, the handle first).
static void vt_destroy(void* inst, u32 h) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "Destroy");
    if (m) {
        close_movie(m);
        m->used = false;
        wr32(h + 4, 0);
        u32 own = m->own_alloc;
        m->own_alloc = 0;
        if (own) pon_heap_free(own);
    }
    pthread_mutex_unlock(&g_lock);
}

static void vt_start(void* inst, u32 h, u32 name) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "StartFname");
    if (m) start(m, name);
    pthread_mutex_unlock(&g_lock);
}

static void vt_stop(void* inst, u32 h) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "Stop");
    if (m) {
        close_movie(m);
        m->status = ST_STOP;
    }
    pthread_mutex_unlock(&g_lock);
}

static u32 vt_status(void* inst, u32 h) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "GetStatus");
    int st = ST_ERROR;
    if (m) {
        tick(m);
        if (m->status == ST_PLAYING && m->decoded_all && m->clock * m->fps >= m->frame_index + 1) m->status = ST_END;
        st = m->status;
    }
    pthread_mutex_unlock(&g_lock);
    return (u32)st;
}

static void vt_pause(void* inst, u32 h, u32 on) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "Pause");
    if (m) {
        tick(m);
        m->paused = on != 0;
    }
    pthread_mutex_unlock(&g_lock);
}

static u32 vt_other(void* inst, u32 h, u32 a, u32 b) {
    pon_log_once("movie:vt_other", "movie: an unmodelled method of the player's function table (handle 0x%08X)", h);
    return 0;
}

// Host functions at the original method addresses of the table.
static void install_vtable(void) {
    if (g_vt_installed) return;
    g_vt_installed = true;
    wasm_rt_funcref_table_t* t = w2c_game_0x5F_indirect_function_table(&pon_game);
    // function types of guest functions with the same signatures
    const wasm_rt_funcref_t* t_i_i = pon_func(0x00165A99);    // u32 (u32): sgMoviePlayer_CRI::UpdateMovies
    const wasm_rt_funcref_t* t_i_v = pon_func(0x00165A00);    // void (u32): sgMovie_CRI_CreateTexture
    const wasm_rt_funcref_t* t_ii_v = pon_func(0x001652FE);   // void (u32, u32): the error callback
    for (int slot = 3; slot < CRI_VT_SLOTS; slot++) {
        u32 a = rd32(CRI_VTABLE + 4 * slot);
        if (!a || a >= t->size) continue;
        if (t->data[a].func) {
            pon_log("movie", "function table slot %d: 0x%08X is a module function, left alone", slot, a);
            continue;
        }
        wasm_rt_function_ptr_t fn = (wasm_rt_function_ptr_t)vt_other;
        wasm_rt_func_type_t type = NULL;
        switch (slot * 4) {
        case 0x14: fn = (wasm_rt_function_ptr_t)vt_destroy, type = t_i_v ? t_i_v->func_type : NULL; break;
        case 0x18: fn = (wasm_rt_function_ptr_t)vt_start, type = t_ii_v ? t_ii_v->func_type : NULL; break;
        case 0x1C: fn = (wasm_rt_function_ptr_t)vt_stop, type = t_i_v ? t_i_v->func_type : NULL; break;
        case 0x20: fn = (wasm_rt_function_ptr_t)vt_status, type = t_i_i ? t_i_i->func_type : NULL; break;
        case 0x28: fn = (wasm_rt_function_ptr_t)vt_pause, type = t_ii_v ? t_ii_v->func_type : NULL; break;
        }
        wasm_rt_funcref_t ref = {0};
        ref.func_type = type;
        ref.func = fn;
        ref.module_instance = &pon_game;
        t->data[a] = ref;
    }
}

// ---- the library's entry points ----------------------------------------------------------
void w2c_pon_criMw_SetPath_001C0080(struct w2c_pon* ctx, u32 path) {
    const char* p = path ? gstr(rd32(path)) : NULL;
    if (p) {
        const char* n = p;
        if (n[0] && n[1] == ':') n += 2;
        while (*n == '\\' || *n == '/') n++;
        snprintf(g_dir, sizeof g_dir, "%s", n);
    }
    pon_log("movie", "criMw_SetPath(%s)", p ? p : "(null)");
}

void w2c_pon_criMw_Fn_001C0070(struct w2c_pon* ctx, u32 a) {}
void w2c_pon_criMw_Fn_001BFF30(struct w2c_pon* ctx) {}

void w2c_pon_criMw_SetErrorCallback_001BF880(struct w2c_pon* ctx, u32 cb, u32 obj) {
    g_error_cb = cb;
    g_error_obj = obj;
}

// CRIMwInitParams: +0 the display rate (50 or 59.94).
void w2c_pon_criMw_Init_001CFF70(struct w2c_pon* ctx, u32 params) {
    g_init_fps = params ? rdf32(params) : 0;
    pon_log("movie", "criMw_Init: %.2f Hz display (movies run on their own frame rate in real time)", g_init_fps);
}

void w2c_pon_criMw_Finish_001CFE60(struct w2c_pon* ctx) {
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_MOVIES; i++)
        if (g_movies[i].used) close_movie(&g_movies[i]);
    pthread_mutex_unlock(&g_lock);
}

void w2c_pon_criMw_Fn_001BFC00(struct w2c_pon* ctx) {}

void w2c_pon_criMw_ExecServer_001BF890(struct w2c_pon* ctx) {
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_MOVIES; i++)
        if (g_movies[i].used) server(&g_movies[i]);
    pthread_mutex_unlock(&g_lock);
}

// CRIMwPlyCreateParams: +8 width, +0xC height, +0x18 work, +0x1C work size.
u32 w2c_pon_criMwPly_CalcWorkSize_001CF0A0(struct w2c_pon* ctx, u32 params) {
    return 0x1000;
}

u32 w2c_pon_criMwPly_Create_001CF9B0(struct w2c_pon* ctx, u32 params) {
    install_vtable();
    int w = (int)rd32(params + 8), h = (int)rd32(params + 0xC);
    u32 work = rd32(params + 0x18), work_size = rd32(params + 0x1C);
    pthread_mutex_lock(&g_lock);
    int idx = -1;
    for (int i = 0; i < MAX_MOVIES; i++)
        if (!g_movies[i].used) {
            idx = i;
            break;
        }
    if (idx < 0) {
        pthread_mutex_unlock(&g_lock);
        pon_log("movie", "criMwPly_Create: more than %d players", MAX_MOVIES);
        return 0;
    }
    Movie* m = &g_movies[idx];
    memset(m, 0, sizeof *m);
    u32 handle = work && work_size >= HANDLE_BYTES ? work : 0;
    if (!handle) {
        handle = m->own_alloc = pon_heap_alloc(HANDLE_BYTES, 16);
        if (!handle) {
            pthread_mutex_unlock(&g_lock);
            return 0;
        }
    }
    memset(gptr(handle), 0, HANDLE_BYTES);
    wr32(handle, CRI_VTABLE);
    wr32(handle + 4, HANDLE_MAGIC);
    wr32(handle + 8, (u32)idx);
    m->used = true;
    m->handle = handle;
    m->width = w > 0 ? w : 512;
    m->height = h > 0 ? h : 256;
    m->status = ST_STOP;
    m->frame_index = -1;
    pthread_mutex_unlock(&g_lock);
    pon_log("movie", "criMwPly_Create: %dx%d, handle 0x%08X", w, h, handle);
    return handle;
}

void w2c_pon_criMwPly_StartFname_001D0DB0(struct w2c_pon* ctx, u32 h, u32 name) {
    vt_start(NULL, h, name);
}

// The frame record (Sofdec's MwsfdFrmObj, 0x88 bytes): +0 the frame's buffer
// (non-zero: a frame), +4 id, +8 width, +0xC height, +0x10 row bytes, +0x20 the
// frame number.
void w2c_pon_criMwPly_GetFrame_001D0A30(struct w2c_pon* ctx, u32 h, u32 rec) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "GetFrame");
    bool have = false;
    if (m) {
        tick(m);
        if (m->held) {
            have = m->frame != NULL;
        } else if (advance(m)) {
            have = m->frame != NULL;
            m->held = have;
        }
    }
    if (rec) {
        memset(gptr(rec), 0, FRAME_RECORD_BYTES);
        if (have) {
            wr32(rec + 0x00, h + 0x20);
            wr32(rec + 0x04, (u32)m->frame_index);
            wr32(rec + 0x08, (u32)m->width);
            wr32(rec + 0x0C, (u32)m->height);
            wr32(rec + 0x10, (u32)m->width * 4);
            wr32(rec + 0x14, 32);
            wr32(rec + 0x20, (u32)m->frame_index);
        }
    }
    pthread_mutex_unlock(&g_lock);
}

// The due frame as ARGB8888 (A = 0xFF) into `buffer`, rows of the create
// width; a movie larger than that is scaled down to fit (nearest), a smaller
// one sits in the top left corner.
void w2c_pon_criMwPly_CopyFrame_001D0B50(struct w2c_pon* ctx, u32 h, u32 rec, u32 buffer) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "CopyFrame");
    if (!m || !rec || !rd32(rec) || !m->frame || !buffer) {
        pthread_mutex_unlock(&g_lock);
        return;
    }
    plm_frame_t* f = m->frame;
    int fw = (int)f->width, fh = (int)f->height, W = m->width, H = m->height;
    u8* dst = (u8*)gptr(buffer);
    if (fw <= W && fh <= H) {
        plm_frame_to_bgra(f, dst, W * 4);   // (leaves the alpha bytes alone)
        for (int y = 0; y < fh; y++)
            for (int x = 0; x < fw; x++) dst[((size_t)y * W + x) * 4 + 3] = 0xFF;
    } else {
        static u8* tmp;
        static size_t tmp_cap;
        size_t need = (size_t)fw * fh * 4;
        if (need > tmp_cap) {
            tmp = realloc(tmp, need);
            tmp_cap = need;
        }
        plm_frame_to_bgra(f, tmp, fw * 4);
        int ow = fw < W ? fw : W, oh = fh < H ? fh : H;
        for (int y = 0; y < oh; y++) {
            int sy = fh > H ? y * fh / H : y;
            for (int x = 0; x < ow; x++) {
                int sx = fw > W ? x * fw / W : x;
                memcpy(dst + ((size_t)y * W + x) * 4, tmp + ((size_t)sy * fw + sx) * 4, 3);
                dst[((size_t)y * W + x) * 4 + 3] = 0xFF;
            }
        }
        pon_log_once("movie:scaled", "movie: %dx%d frames scaled into %dx%d", fw, fh, W, H);
    }
    pthread_mutex_unlock(&g_lock);
}

void w2c_pon_criMwPly_ReleaseFrame_001D03E0(struct w2c_pon* ctx, u32 h) {
    pthread_mutex_lock(&g_lock);
    Movie* m = movie_of(h, "ReleaseFrame");
    if (m) m->held = false;
    pthread_mutex_unlock(&g_lock);
}
