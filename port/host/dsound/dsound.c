// dsound.c - the XDK 5849 DirectSound entry points the game imports (35), on the
// software mixer of dsound_mixer.c.
//
// The game's audio engine (NoisePilot3's back end, src/NoisePilot3/unknown/
// AudioMan*Back.cpp) uses DirectSound like this:
//   - one DirectSound object (DirectSoundCreate), a DSP image (ignored here: the
//     effects are modelled in the mixer), an I3DL2 listener (reverb presets),
//     the listener's position and orientation (deferred, then
//     CommitDeferredSettings every update), mix bin headroom;
//   - one buffer per voice, created without memory (dwBufferBytes 0) and bound
//     with SetBufferData to two frames of the engine's own memory; the engine
//     streams Xbox ADPCM (mono/stereo) or 6-channel 16-bit PCM into the frame
//     the play cursor is not in (GetCurrentPosition), loops the buffer
//     (Play(DSBPLAY_LOOPING)), stops it with StopEx and waits for GetStatus;
//   - mix bins: SetMixBins once (all at -8000 mB), then SetMixBinVolumes for
//     the speaker/3D/center/LFE/reverb gains; SetVolume, SetFrequency (pitch),
//     SetFormat (sample rate); 3D voices: SetPosition/SetVelocity (deferred),
//     SetMin/MaxDistance.
// Every object the game sees is a small block of guest memory (magic, index);
// the game never looks inside them.
#include <math.h>
#include <stdlib.h>

#include "dsound_internal.h"

DsState g_ds = {.lock = PTHREAD_MUTEX_INITIALIZER};

#define OBJ_MAGIC_DS 0x53443F44u    // "D?DS"
#define OBJ_MAGIC_BUF 0x46425344u   // "DSBF"
#define S_OK 0u

static bool g_inited;

void ds_init_state(void) {
    if (g_inited) return;
    g_inited = true;
    DsListener l = {
        .position = {0, 0, 0}, .velocity = {0, 0, 0}, .front = {0, 0, 1}, .top = {0, 1, 0},
        .distance_factor = 1.0f, .rolloff_factor = 1.0f, .doppler_factor = 1.0f,
    };
    g_ds.listener = l;
    g_ds.listener_pending = l;
    // DirectSound's I3DL2 defaults, with the room silent until the game sets one.
    DsI3DL2 d = {DSBVOLUME_MIN, 0, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100.0f, 100.0f, 5000.0f};
    g_ds.i3dl2 = d;
    g_ds.i3dl2_pending = d;
    if (!g_ds.out_rate) {
        g_ds.out_rate = 48000;
        g_ds.out_channels = 2;
    }
    const char* v = getenv("PON_AUDIO_VOLUME");
    g_ds.master = v ? (float)atof(v) : 1.0f;
    v = getenv("PON_AUDIO_DOPPLER");
    g_ds.doppler = !(v && v[0] == '0');
    v = getenv("PON_AUDIO_REVERB");
    g_ds.reverb = !(v && v[0] == '0');
}

// ---- objects -----------------------------------------------------------------------
static u32 new_object(u32 magic, u32 index) {
    u32 a = pon_heap_alloc(0x20, 16);
    if (!a) return 0;
    memset(gptr(a), 0, 0x20);
    wr32(a, magic);
    wr32(a + 4, index);
    return a;
}

// The buffer behind a guest object (lock held), or NULL (logged once).
static DsBuffer* buf_get(u32 obj, const char* fn) {
    if (obj >= 0x1000 && rd32(obj) == OBJ_MAGIC_BUF) {
        u32 i = rd32(obj + 4);
        if (i < DS_MAX_BUFFERS && g_ds.buffers[i].used && g_ds.buffers[i].object == obj) return &g_ds.buffers[i];
    }
    char key[96];
    snprintf(key, sizeof key, "dsound:badbuf:%s", fn);
    pon_log_once(key, "dsound: %s on 0x%08X, which is no sound buffer", fn, obj);
    return NULL;
}

#define LOCK() pthread_mutex_lock(&g_ds.lock)
#define UNLOCK() pthread_mutex_unlock(&g_ds.lock)
#define BUF_OR_FAIL(obj)                       \
    LOCK();                                    \
    DsBuffer* b = buf_get(obj, __func__ + 8);  \
    if (!b) {                                  \
        UNLOCK();                              \
        return DSERR_INVALIDCALL;              \
    }

float ds_mb_to_gain(s32 mb) {
    if (mb <= DSBVOLUME_MIN) return 0.0f;
    if (mb >= 0) return 1.0f;
    return powf(10.0f, (float)mb / 2000.0f);
}

u32 ds_frame_to_byte(const DsBuffer* b, u32 frame) {
    if (b->fmt == FMT_ADPCM) return frame / ADPCM_BLOCK_FRAMES * b->block_align;
    return frame * b->block_align;
}

u32 ds_byte_to_frame(const DsBuffer* b, u32 byte) {
    if (!b->block_align) return 0;
    if (b->fmt == FMT_ADPCM) return byte / b->block_align * ADPCM_BLOCK_FRAMES;
    return byte / b->block_align;
}

void ds_invalidate(DsBuffer* b) {
    b->epoch++;
}

// Frames in the bound data, the position kept inside them.
static void update_frames(DsBuffer* b) {
    b->frames = b->data && b->block_align ? ds_byte_to_frame(b, b->bytes) : 0;
    if (b->frames == 0 || b->position >= b->frames) b->position = 0;
    ds_invalidate(b);
}

// WAVEFORMATEX (or WAVEFORMATEXTENSIBLE) in guest memory.
static bool parse_format(DsBuffer* b, u32 wfx) {
    if (!wfx) {
        pon_log_once("dsound:nofmt", "dsound: buffer without a format");
        b->fmt = FMT_NONE;
        return false;
    }
    u16 tag = rd16(wfx), channels = rd16(wfx + 2), align = rd16(wfx + 12), bits = rd16(wfx + 14);
    u32 rate = rd32(wfx + 4);
    if (tag == 0xFFFE && rd16(wfx + 16) >= 22) tag = (u16)rd32(wfx + 24);   // SubFormat.Data1
    if (channels < 1 || channels > DS_MAX_CHANNELS) {
        pon_log_once("dsound:channels", "dsound: format with %u channels not supported", channels);
        b->fmt = FMT_NONE;
        return false;
    }
    b->channels = channels;
    b->rate = rate ? rate : 48000;
    if (tag == 0x69) {
        b->fmt = FMT_ADPCM;
        b->block_align = ADPCM_BLOCK_BYTES * channels;
        if (align && align != b->block_align) pon_log_once("dsound:adpcmalign", "dsound: ADPCM block align %u", align);
    } else if (tag == 1 && (bits == 16 || bits == 8)) {
        b->fmt = bits == 16 ? FMT_PCM16 : FMT_PCM8;
        b->block_align = channels * bits / 8;
    } else {
        char key[64];
        snprintf(key, sizeof key, "dsound:fmt:%x:%u", tag, bits);
        pon_log_once(key, "dsound: format tag 0x%X, %u bits not supported", tag, bits);
        b->fmt = FMT_NONE;
        b->block_align = 0;
        return false;
    }
    return true;
}

// The XDK's default mix bins when a buffer is created without any.
static void default_routes(DsBuffer* b) {
    static const u8 by_channels[7][6] = {
        {0}, {BIN_FRONT_LEFT, BIN_FRONT_RIGHT}, {BIN_FRONT_LEFT, BIN_FRONT_RIGHT}, {0},
        {BIN_FRONT_LEFT, BIN_FRONT_RIGHT, BIN_BACK_LEFT, BIN_BACK_RIGHT}, {0},
        {BIN_FRONT_LEFT, BIN_FRONT_RIGHT, BIN_FRONT_CENTER, BIN_LFE, BIN_BACK_LEFT, BIN_BACK_RIGHT},
    };
    b->nroutes = 0;
    if (b->caps & DSBCAPS_CTRL3D) {
        for (int i = 0; i < 4; i++) b->routes[b->nroutes++] = (DsRoute){0, (u8)(BIN_3D_FRONT_LEFT + i)};
        return;
    }
    int ch = b->channels > 0 ? b->channels : 1;
    if (ch == 1) {
        b->routes[b->nroutes++] = (DsRoute){0, BIN_FRONT_LEFT};
        b->routes[b->nroutes++] = (DsRoute){0, BIN_FRONT_RIGHT};
    } else if (ch == 2 || ch == 4 || ch == 6) {
        for (int c = 0; c < ch; c++) b->routes[b->nroutes++] = (DsRoute){(u8)c, by_channels[ch][c]};
    } else {
        for (int c = 0; c < ch; c++) b->routes[b->nroutes++] = (DsRoute){(u8)c, (u8)(c & 1)};
    }
}

// DSMIXBINS {dwMixBinCount, lpMixBinVolumePairs -> {dwMixBin, lVolume}[]}: pair i
// takes channel i % channels (stereo: left, right, left, ...).
static void set_routes(DsBuffer* b, u32 mixbins) {
    u32 count = rd32(mixbins), pairs = rd32(mixbins + 4);
    if (count > DS_MAX_ROUTES) {
        pon_log_once("dsound:manybins", "dsound: %u mix bins, %u used", count, DS_MAX_ROUTES);
        count = DS_MAX_ROUTES;
    }
    int ch = b->channels > 0 ? b->channels : 1;
    b->nroutes = 0;
    for (u32 i = 0; i < count && pairs; i++) {
        u32 bin = rd32(pairs + 8 * i);
        s32 vol = (s32)rd32(pairs + 8 * i + 4);
        if (bin >= BIN_COUNT) continue;
        b->routes[b->nroutes++] = (DsRoute){(u8)(i % ch), (u8)bin};
        b->bin_volume[bin] = vol;
    }
    b->gains_valid = false;
}

// ---- DirectSound -----------------------------------------------------------------------
u32 w2c_pon_DirectSoundCreate(struct w2c_pon* ctx, u32 guid, u32 out, u32 outer) {
    ds_init_state();
    LOCK();
    if (!g_ds.created) {
        g_ds.object = new_object(OBJ_MAGIC_DS, 0);
        g_ds.created = g_ds.object != 0;
        for (int i = 0; i < BIN_COUNT; i++) g_ds.bin_headroom[i] = 0;
    }
    g_ds.refs++;
    u32 obj = g_ds.object;
    UNLOCK();
    if (out) wr32(out, obj);
    pon_log("dsound", "DirectSoundCreate: object 0x%08X, output %d Hz, %d channels", obj, g_ds.out_rate,
            g_ds.out_channels);
    return obj ? S_OK : DSERR_OUTOFMEMORY;
}

void w2c_pon_DirectSoundDoWork(struct w2c_pon* ctx) {
    // The mixer runs on its own thread; nothing is left for the game's thread.
    static u64 last;
    const char* stats = getenv("PON_AUDIO_STATS");
    if (stats && stats[0] == '1') {
        u64 now = pon_ticks_us();
        if (now - last > 5000000) {
            last = now;
            int used = 0, playing = 0;
            LOCK();
            for (int i = 0; i < DS_MAX_BUFFERS; i++) {
                used += g_ds.buffers[i].used;
                playing += g_ds.buffers[i].used && g_ds.buffers[i].playing;
            }
            u64 mixed = g_ds.frames_mixed;
            UNLOCK();
            pon_log("dsound", "%d buffers, %d playing, %llu frames mixed", used, playing, (unsigned long long)mixed);
        }
    }
}

void w2c_pon_DirectSoundUseFullHRTF(struct w2c_pon* ctx) {
    pon_log_once("dsound:hrtf", "dsound: DirectSoundUseFullHRTF (3D voices are panned over four speakers instead)");
}

u32 w2c_pon_IDirectSound_Release(struct w2c_pon* ctx, u32 ds) {
    LOCK();
    u32 refs = g_ds.refs ? --g_ds.refs : 0;
    UNLOCK();
    return refs;
}

// The DSP image is not run: its effects (I3DL2 reverb, crosstalk) are the mixer's.
// *ppImageDesc gets an empty effect map.
u32 w2c_pon_IDirectSound_DownloadEffectsImage(struct w2c_pon* ctx, u32 ds, u32 image, u32 size, u32 loc,
                                              u32 out_desc) {
    pon_log("dsound", "DownloadEffectsImage: %u bytes ignored (reverb index %u, crosstalk index %u)", size,
            loc ? rd32(loc) : 0, loc ? rd32(loc + 4) : 0);
    if (out_desc) {
        static u32 desc;
        if (!desc) {
            desc = pon_heap_alloc(0x40, 16);
            if (desc) memset(gptr(desc), 0, 0x40);
        }
        wr32(out_desc, desc);
    }
    return S_OK;
}

static void read_i3dl2(u32 a, DsI3DL2* l) {
    l->room = (s32)rd32(a + 0x00);
    l->room_hf = (s32)rd32(a + 0x04);
    l->room_rolloff_factor = rdf32(a + 0x08);
    l->decay_time = rdf32(a + 0x0C);
    l->decay_hf_ratio = rdf32(a + 0x10);
    l->reflections = (s32)rd32(a + 0x14);
    l->reflections_delay = rdf32(a + 0x18);
    l->reverb = (s32)rd32(a + 0x1C);
    l->reverb_delay = rdf32(a + 0x20);
    l->diffusion = rdf32(a + 0x24);
    l->density = rdf32(a + 0x28);
    l->hf_reference = rdf32(a + 0x2C);
}

u32 w2c_pon_IDirectSound_SetI3DL2Listener(struct w2c_pon* ctx, u32 ds, u32 listener, u32 apply) {
    if (!listener) return DSERR_INVALIDCALL;
    DsI3DL2 l;
    read_i3dl2(listener, &l);
    LOCK();
    if (apply & DS3D_DEFERRED) {
        g_ds.i3dl2_pending = l;
        g_ds.i3dl2_pending_set = true;
    } else {
        g_ds.i3dl2 = l;
        g_ds.i3dl2_serial++;
    }
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSound_SetMixBinHeadroom(struct w2c_pon* ctx, u32 ds, u32 bin, u32 headroom) {
    if (bin >= BIN_COUNT || headroom > 7) return DSERR_INVALIDCALL;
    LOCK();
    g_ds.bin_headroom[bin] = headroom;
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSound_EnableHeadphones(struct w2c_pon* ctx, u32 ds, u32 on) {
    LOCK();
    g_ds.headphones = on != 0;
    UNLOCK();
    pon_log("dsound", "EnableHeadphones(%u)", on);
    return S_OK;
}

#define LISTENER_SET(field, value, bit)                \
    LOCK();                                            \
    if (apply & DS3D_DEFERRED) {                       \
        g_ds.listener_pending.field = value;           \
        g_ds.listener_pending_mask |= bit;             \
    } else {                                           \
        g_ds.listener.field = value;                   \
    }                                                  \
    UNLOCK();                                          \
    return S_OK;

enum { L_POS = 1, L_ORIENT = 2, L_DIST = 4, L_ROLL = 8, L_DOPP = 16 };

u32 w2c_pon_IDirectSound_SetPosition(struct w2c_pon* ctx, u32 ds, f32 x, f32 y, f32 z, u32 apply) {
    Vec3 v = {x, y, z};
    LISTENER_SET(position, v, L_POS)
}

u32 w2c_pon_IDirectSound_SetOrientation(struct w2c_pon* ctx, u32 ds, f32 fx, f32 fy, f32 fz, f32 tx, f32 ty, f32 tz,
                                        u32 apply) {
    Vec3 f = {fx, fy, fz}, t = {tx, ty, tz};
    LOCK();
    if (apply & DS3D_DEFERRED) {
        g_ds.listener_pending.front = f;
        g_ds.listener_pending.top = t;
        g_ds.listener_pending_mask |= L_ORIENT;
    } else {
        g_ds.listener.front = f;
        g_ds.listener.top = t;
    }
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSound_SetDistanceFactor(struct w2c_pon* ctx, u32 ds, f32 f, u32 apply) {
    LISTENER_SET(distance_factor, f, L_DIST)
}

u32 w2c_pon_IDirectSound_SetRolloffFactor(struct w2c_pon* ctx, u32 ds, f32 f, u32 apply) {
    LISTENER_SET(rolloff_factor, f, L_ROLL)
}

u32 w2c_pon_IDirectSound_SetDopplerFactor(struct w2c_pon* ctx, u32 ds, f32 f, u32 apply) {
    LISTENER_SET(doppler_factor, f, L_DOPP)
}

u32 w2c_pon_IDirectSound_CommitDeferredSettings(struct w2c_pon* ctx, u32 ds) {
    LOCK();
    u32 m = g_ds.listener_pending_mask;
    DsListener* p = &g_ds.listener_pending;
    if (m & L_POS) g_ds.listener.position = p->position;
    if (m & L_ORIENT) {
        g_ds.listener.front = p->front;
        g_ds.listener.top = p->top;
    }
    if (m & L_DIST) g_ds.listener.distance_factor = p->distance_factor;
    if (m & L_ROLL) g_ds.listener.rolloff_factor = p->rolloff_factor;
    if (m & L_DOPP) g_ds.listener.doppler_factor = p->doppler_factor;
    g_ds.listener_pending_mask = 0;
    if (g_ds.i3dl2_pending_set) {
        g_ds.i3dl2 = g_ds.i3dl2_pending;
        g_ds.i3dl2_pending_set = false;
        g_ds.i3dl2_serial++;
    }
    for (int i = 0; i < DS_MAX_BUFFERS; i++) {
        DsBuffer* b = &g_ds.buffers[i];
        if (!b->used || !b->pending_mask) continue;
        if (b->pending_mask & P3D_POSITION) b->d3.position = b->pending.position;
        if (b->pending_mask & P3D_VELOCITY) b->d3.velocity = b->pending.velocity;
        if (b->pending_mask & P3D_MIN) b->d3.min_distance = b->pending.min_distance;
        if (b->pending_mask & P3D_MAX) b->d3.max_distance = b->pending.max_distance;
        if (b->pending_mask & P3D_MODE) b->d3.mode = b->pending.mode;
        b->pending_mask = 0;
    }
    UNLOCK();
    return S_OK;
}

// DSBUFFERDESC {dwSize, dwFlags, dwBufferBytes, lpwfxFormat, lpMixBins, dwInputMixBin}.
u32 w2c_pon_IDirectSound_CreateSoundBuffer(struct w2c_pon* ctx, u32 ds, u32 desc, u32 out, u32 outer) {
    ds_init_state();
    if (!desc || !out) return DSERR_INVALIDCALL;
    u32 flags = rd32(desc + 4), bytes = rd32(desc + 8), wfx = rd32(desc + 12), mixbins = rd32(desc + 16);
    u32 input_bin = rd32(desc + 20);
    if (input_bin) pon_log_once("dsound:inputbin", "dsound: a buffer with an input mix bin (%u, submix) is mixed normally",
                                input_bin);
    if (flags & ~(DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE)) {
        char key[64];
        snprintf(key, sizeof key, "dsound:caps:%x", flags);
        pon_log_once(key, "dsound: buffer flags 0x%X (only CTRL3D and MUTE3DATMAXDISTANCE are modelled)", flags);
    }
    u32 data = 0;
    if (bytes) {
        data = pon_heap_alloc(bytes, 32);
        if (!data) return DSERR_OUTOFMEMORY;
        memset(gptr(data), 0, bytes);
    }
    LOCK();
    int idx = -1;
    for (int i = 0; i < DS_MAX_BUFFERS; i++)
        if (!g_ds.buffers[i].used) {
            idx = i;
            break;
        }
    if (idx < 0) {
        UNLOCK();
        if (data) pon_heap_free(data);
        pon_log_once("dsound:full", "dsound: more than %d sound buffers", DS_MAX_BUFFERS);
        return DSERR_OUTOFMEMORY;
    }
    u32 obj = new_object(OBJ_MAGIC_BUF, (u32)idx);
    if (!obj) {
        UNLOCK();
        if (data) pon_heap_free(data);
        return DSERR_OUTOFMEMORY;
    }
    DsBuffer* b = &g_ds.buffers[idx];
    memset(b, 0, sizeof *b);
    b->used = true;
    b->object = obj;
    b->refs = 1;
    b->caps = flags;
    b->volume = 0;
    b->headroom = flags & DSBCAPS_CTRL3D ? 0 : 600;
    b->d3 = (Ds3DParams){{0, 0, 0}, {0, 0, 0}, 1.0f, 1e9f, DS3DMODE_NORMAL};
    b->pending = b->d3;
    b->cache_block[0] = b->cache_block[1] = -1;
    parse_format(b, wfx);
    b->data = data;
    b->owned = data;
    b->bytes = bytes;
    update_frames(b);
    default_routes(b);
    if (mixbins) set_routes(b, mixbins);
    UNLOCK();
    wr32(out, obj);
    return S_OK;
}

// ---- buffers ---------------------------------------------------------------------------
u32 w2c_pon_IDirectSoundBuffer_Release(struct w2c_pon* ctx, u32 obj) {
    LOCK();
    DsBuffer* b = buf_get(obj, "Release");
    if (!b) {
        UNLOCK();
        return 0;
    }
    u32 refs = --b->refs;
    u32 owned = 0;
    if (refs == 0) {
        owned = b->owned;
        b->used = false;
        b->playing = false;
        b->fade = 0;
        wr32(obj, 0);
    }
    UNLOCK();
    if (refs == 0) {
        if (owned) pon_heap_free(owned);
        pon_heap_free(obj);
    }
    return refs;
}

u32 w2c_pon_IDirectSoundBuffer_SetBufferData(struct w2c_pon* ctx, u32 obj, u32 data, u32 bytes) {
    BUF_OR_FAIL(obj);
    u32 owned = b->owned;
    b->owned = 0;
    b->data = data;
    b->bytes = data ? bytes : 0;
    update_frames(b);
    UNLOCK();
    if (owned) pon_heap_free(owned);
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_SetFormat(struct w2c_pon* ctx, u32 obj, u32 wfx) {
    BUF_OR_FAIL(obj);
    int channels = b->channels;
    bool ok = parse_format(b, wfx);
    b->frequency = 0;
    update_frames(b);
    if (b->channels != channels) default_routes(b);
    UNLOCK();
    return ok ? S_OK : DSERR_UNSUPPORTED;
}

u32 w2c_pon_IDirectSoundBuffer_Lock(struct w2c_pon* ctx, u32 obj, u32 offset, u32 bytes, u32 p1, u32 n1, u32 p2,
                                    u32 n2, u32 flags) {
    BUF_OR_FAIL(obj);
    u32 size = b->bytes, data = b->data;
    if (flags & DSBLOCK_FROMWRITECURSOR) {
        u32 frame = (u32)b->position;
        offset = ds_frame_to_byte(b, frame) + (b->fmt == FMT_ADPCM ? b->block_align : 256 * b->block_align);
    }
    UNLOCK();
    if (!data || !size) return DSERR_INVALIDCALL;
    if (flags & DSBLOCK_ENTIREBUFFER) {
        offset = 0;
        bytes = size;
    }
    offset %= size;
    if (bytes > size) bytes = size;
    u32 first = bytes <= size - offset ? bytes : size - offset;
    if (p1) wr32(p1, data + offset);
    if (n1) wr32(n1, first);
    if (p2) wr32(p2, first < bytes ? data : 0);
    if (n2) wr32(n2, bytes - first);
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_Unlock(struct w2c_pon* ctx, u32 obj, u32 p1, u32 n1, u32 p2, u32 n2) {
    BUF_OR_FAIL(obj);
    ds_invalidate(b);
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_GetCurrentPosition(struct w2c_pon* ctx, u32 obj, u32 play, u32 write) {
    BUF_OR_FAIL(obj);
    u32 frame = (u32)b->position;
    u32 p = b->frames ? ds_frame_to_byte(b, frame) : 0;
    u32 lead = b->fmt == FMT_ADPCM ? b->block_align : 256 * b->block_align;
    u32 w = b->bytes ? (p + lead) % b->bytes : 0;
    UNLOCK();
    if (play) wr32(play, p);
    if (write) wr32(write, w);
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_SetCurrentPosition(struct w2c_pon* ctx, u32 obj, u32 offset) {
    BUF_OR_FAIL(obj);
    u32 frame = ds_byte_to_frame(b, offset);
    b->position = frame < b->frames ? frame : 0;
    ds_invalidate(b);
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_Play(struct w2c_pon* ctx, u32 obj, u32 r1, u32 r2, u32 flags) {
    BUF_OR_FAIL(obj);
    if (flags & DSBPLAY_FROMSTART) b->position = 0;
    if (!b->playing) {
        b->gains_valid = false;
        ds_invalidate(b);
    }
    b->looping = (flags & DSBPLAY_LOOPING) != 0;
    b->playing = b->frames > 0 && b->fmt != FMT_NONE;
    if (flags & ~(DSBPLAY_LOOPING | DSBPLAY_FROMSTART)) {
        char key[64];
        snprintf(key, sizeof key, "dsound:playflags:%x", flags);
        pon_log_once(key, "dsound: Play flags 0x%X", flags);
    }
    UNLOCK();
    return S_OK;
}

// Stops at once (GetStatus reports it stopped; the game waits for that); the
// mixer fades the last few milliseconds out against clicks. The envelope's
// release (DSBSTOPEX_ENVELOPE) has no envelope set to run.
u32 w2c_pon_IDirectSoundBuffer_StopEx(struct w2c_pon* ctx, u32 obj, u64 timestamp, u32 flags) {
    BUF_OR_FAIL(obj);
    if (b->playing) {
        b->playing = false;
        b->fade = 96;
        b->fade_pos = b->position;
        memcpy(b->fade_gain, b->gain_now, sizeof b->fade_gain);
    }
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_GetStatus(struct w2c_pon* ctx, u32 obj, u32 status) {
    BUF_OR_FAIL(obj);
    u32 s = b->playing ? DSBSTATUS_PLAYING | (b->looping ? DSBSTATUS_LOOPING : 0) : 0;
    UNLOCK();
    if (status) wr32(status, s);
    return S_OK;
}

static s32 clamp_volume(s32 v) {
    return v < DSBVOLUME_MIN ? DSBVOLUME_MIN : v > 0 ? 0 : v;
}

u32 w2c_pon_IDirectSoundBuffer_SetVolume(struct w2c_pon* ctx, u32 obj, u32 volume) {
    BUF_OR_FAIL(obj);
    b->volume = clamp_volume((s32)volume);
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_SetFrequency(struct w2c_pon* ctx, u32 obj, u32 frequency) {
    BUF_OR_FAIL(obj);
    b->frequency = frequency == 0 ? 0 : frequency < 188 ? 188 : frequency > 191999 ? 191999 : frequency;
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_SetHeadroom(struct w2c_pon* ctx, u32 obj, u32 headroom) {
    BUF_OR_FAIL(obj);
    b->headroom = (s32)(headroom > 10000 ? 10000 : headroom);
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_SetMixBins(struct w2c_pon* ctx, u32 obj, u32 mixbins) {
    BUF_OR_FAIL(obj);
    if (mixbins)
        set_routes(b, mixbins);
    else
        default_routes(b);
    UNLOCK();
    return S_OK;
}

u32 w2c_pon_IDirectSoundBuffer_SetMixBinVolumes_8(struct w2c_pon* ctx, u32 obj, u32 mixbins) {
    if (!mixbins) return DSERR_INVALIDCALL;
    BUF_OR_FAIL(obj);
    u32 count = rd32(mixbins), pairs = rd32(mixbins + 4);
    for (u32 i = 0; i < count && i < BIN_COUNT && pairs; i++) {
        u32 bin = rd32(pairs + 8 * i);
        if (bin < BIN_COUNT) b->bin_volume[bin] = clamp_volume((s32)rd32(pairs + 8 * i + 4));
    }
    UNLOCK();
    return S_OK;
}

#define BUF3D_SET(field, value, bit)            \
    BUF_OR_FAIL(obj);                           \
    if (apply & DS3D_DEFERRED) {                \
        b->pending.field = value;               \
        b->pending_mask |= bit;                 \
    } else {                                    \
        b->d3.field = value;                    \
    }                                           \
    UNLOCK();                                   \
    return S_OK;

u32 w2c_pon_IDirectSoundBuffer_SetPosition(struct w2c_pon* ctx, u32 obj, f32 x, f32 y, f32 z, u32 apply) {
    Vec3 v = {x, y, z};
    BUF3D_SET(position, v, P3D_POSITION)
}

u32 w2c_pon_IDirectSoundBuffer_SetVelocity(struct w2c_pon* ctx, u32 obj, f32 x, f32 y, f32 z, u32 apply) {
    Vec3 v = {x, y, z};
    BUF3D_SET(velocity, v, P3D_VELOCITY)
}

u32 w2c_pon_IDirectSoundBuffer_SetMinDistance(struct w2c_pon* ctx, u32 obj, f32 d, u32 apply) {
    BUF3D_SET(min_distance, d, P3D_MIN)
}

u32 w2c_pon_IDirectSoundBuffer_SetMaxDistance(struct w2c_pon* ctx, u32 obj, f32 d, u32 apply) {
    BUF3D_SET(max_distance, d, P3D_MAX)
}
