// dsound_mixer.c - the software mixer behind dsound.c.
//
// Runs on SDL's audio thread (dsound_device.c) in chunks of up to 256 output
// frames. Per chunk, under g_ds.lock, every playing buffer is resampled
// (linear interpolation, its frequency times a Doppler ratio) from guest
// memory and added into the mix bins its routes name, each route's gain ramped
// from the previous chunk's to this chunk's against zipper noise:
//
//   gain = volume x bin volume                     (mB -> linear)
//        x 3D distance attenuation (all bins of a 3D voice)
//        x quad pan of the source's direction      (the four 3D bins)
//
// Voice and mix bin headroom are not applied: the XDK pairs them so that they
// cancel (2D voices 600 mB attenuation, speaker bins one 6 dB step back), and
// an approximation that applied only one side would make 2D and 3D voices
// differ by 6 dB. Then, outside the lock:
//   - the I3DL2 bin feeds a small reverb (pre-delay, four early reflections,
//     eight damped combs, four all-passes; the listener's I3DL2 room, reverb,
//     reflections, decay time / HF ratio, delays and diffusion drive it);
//   - the 3D bins go to the matching speakers (the DSP image's crosstalk effect
//     on the Xbox) and the bins are mixed to the output: 5.1 as is, or stereo
//     L = FL + 0.707 C + 0.707 BL (R likewise), LFE dropped;
//   - master volume and a peak limiter.
//
// Xbox ADPCM is decoded block by block from guest memory into a two-block cache
// per buffer (keyed by block, lap and the data epoch Unlock/SetBufferData bump).
#include <math.h>

#include "dsound_internal.h"

#define CHUNK 256
#define NBINS 11   // FL FR C LFE BL BR 3DFL 3DFR 3DBL 3DBR I3DL2

// ---- Xbox ADPCM ----------------------------------------------------------------------
static const s16 ima_step[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const s8 ima_index[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

static inline int ima_expand(int nibble, int* predictor, int* index) {
    int step = ima_step[*index];
    int diff = step >> 3;
    if (nibble & 1) diff += step >> 2;
    if (nibble & 2) diff += step >> 1;
    if (nibble & 4) diff += step;
    if (nibble & 8) diff = -diff;
    int p = *predictor + diff;
    p = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
    *predictor = p;
    int i = *index + ima_index[nibble];
    *index = i < 0 ? 0 : i > 88 ? 88 : i;
    return p;
}

// One block (36 bytes per channel): per channel a 4-byte header (first sample,
// step index), then 4-byte groups of eight nibbles (low nibble first),
// alternating between channels. 64 frames: the header's sample is the first,
// the nibbles code the 63 after it, the 64th nibble only pads the block (as
// OpenCE found for Halo's sounds, CC0 port/linux/src/dsound_sdl.c).
void ds_adpcm_decode_block(const u8* block, int channels, s16* out) {
    for (int c = 0; c < channels; c++) {
        const u8* h = block + 4 * c;
        int predictor = (s16)(h[0] | (h[1] << 8));
        int index = h[2] > 88 ? 88 : h[2];
        out[c] = (s16)predictor;
        for (int g = 0; g < 8; g++) {
            const u8* nib = block + 4 * channels + (g * channels + c) * 4;
            for (int k = 0; k < 4; k++) {
                int s = g * 8 + k * 2 + 1;
                out[s * channels + c] = (s16)ima_expand(nib[k] & 15, &predictor, &index);
                if (s + 1 < ADPCM_BLOCK_FRAMES) out[(s + 1) * channels + c] = (s16)ima_expand(nib[k] >> 4, &predictor, &index);
            }
        }
    }
}

// ---- sample fetch ----------------------------------------------------------------------
static const s16* adpcm_block(DsBuffer* b, u32 block, u32 lap) {
    u32 key = lap * 2654435761u ^ b->epoch;
    for (int i = 0; i < 2; i++)
        if (b->cache_block[i] == (s32)block && b->cache_key[i] == key) return b->cache[i];
    // replace the slot not holding the block before this one
    int slot = (b->cache_block[0] == (s32)block - 1) ? 1 : 0;
    u32 off = block * b->block_align;
    if (off + b->block_align > b->bytes) {
        memset(b->cache[slot], 0, sizeof b->cache[slot]);
    } else {
        ds_adpcm_decode_block((const u8*)gptr(b->data + off), b->channels, b->cache[slot]);
    }
    b->cache_block[slot] = (s32)block;
    b->cache_key[slot] = key;
    return b->cache[slot];
}

// Frame `frame` (lap `lap`) of the buffer as floats.
static inline void fetch(DsBuffer* b, u32 frame, u32 lap, float* s) {
    int ch = b->channels;
    switch (b->fmt) {
    case FMT_PCM16: {
        const u8* p = (const u8*)gptr(b->data + frame * b->block_align);
        for (int c = 0; c < ch; c++) s[c] = (s16)(p[2 * c] | (p[2 * c + 1] << 8)) * (1.0f / 32768.0f);
        break;
    }
    case FMT_PCM8: {
        const u8* p = (const u8*)gptr(b->data + frame * b->block_align);
        for (int c = 0; c < ch; c++) s[c] = ((int)p[c] - 128) * (1.0f / 128.0f);
        break;
    }
    case FMT_ADPCM: {
        const s16* blk = adpcm_block(b, frame / ADPCM_BLOCK_FRAMES, lap);
        const s16* f = blk + (frame % ADPCM_BLOCK_FRAMES) * ch;
        for (int c = 0; c < ch; c++) s[c] = f[c] * (1.0f / 32768.0f);
        break;
    }
    default:
        for (int c = 0; c < ch; c++) s[c] = 0;
    }
}

// ---- 3D ----------------------------------------------------------------------------------
static inline Vec3 v_sub(Vec3 a, Vec3 b) { return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline float v_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3 v_cross(Vec3 a, Vec3 b) {
    return (Vec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static inline Vec3 v_norm(Vec3 a, Vec3 fallback) {
    float l = sqrtf(v_dot(a, a));
    if (!(l > 1e-6f) || !isfinite(l)) return fallback;
    return (Vec3){a.x / l, a.y / l, a.z / l};
}

// Equal-power pan over four speakers at -45 (FL), 45 (FR), -135 (BL), 135 (BR)
// degrees; azimuth 0 = ahead, positive = right.
static void quad_pan(float azimuth, float pan[4]) {
    static const float angle[4] = {-45.0f, 45.0f, 135.0f, -135.0f};   // FL FR BR BL (clockwise)
    static const int bin[4] = {0, 1, 3, 2};                            // -> FL FR BL BR order
    float a = azimuth * (180.0f / (float)M_PI);
    for (int i = 0; i < 4; i++) pan[i] = 0;
    for (int i = 0; i < 4; i++) {
        float a0 = angle[i], a1 = angle[(i + 1) % 4];
        float span = a1 - a0;
        if (span < 0) span += 360.0f;
        float d = a - a0;
        while (d < 0) d += 360.0f;
        while (d >= 360.0f) d -= 360.0f;
        if (d <= span) {
            float t = d / span * (float)M_PI * 0.5f;
            pan[bin[i]] = cosf(t);
            pan[bin[(i + 1) % 4]] = sinf(t);
            return;
        }
    }
}

// The 3D factors of a buffer: attenuation, the pan of its four 3D bins, and
// the Doppler frequency ratio.
static void spatialize(const DsBuffer* b, float* attenuation, float pan[4], float* doppler) {
    const DsListener* l = &g_ds.listener;
    *attenuation = 1.0f;
    *doppler = 1.0f;
    for (int i = 0; i < 4; i++) pan[i] = 0.5f;
    if (b->d3.mode == DS3DMODE_DISABLE) return;
    bool relative = b->d3.mode == DS3DMODE_HEADRELATIVE;
    Vec3 rel = relative ? b->d3.position : v_sub(b->d3.position, l->position);
    float dist = sqrtf(v_dot(rel, rel));
    if (!isfinite(dist)) return;
    float mind = b->d3.min_distance > 0 ? b->d3.min_distance : 1e-3f;
    float maxd = b->d3.max_distance > mind ? b->d3.max_distance : mind;
    if ((b->caps & DSBCAPS_MUTE3DATMAXDISTANCE) && dist > maxd) {
        *attenuation = 0.0f;
        return;
    }
    float dc = dist < mind ? mind : dist > maxd ? maxd : dist;
    float rolloff = l->rolloff_factor >= 0 ? l->rolloff_factor : 0;
    *attenuation = mind / (mind + rolloff * (dc - mind));
    // direction in listener space
    Vec3 front = v_norm(l->front, (Vec3){0, 0, 1});
    Vec3 up = v_norm(l->top, (Vec3){0, 1, 0});
    Vec3 right = v_norm(v_cross(up, front), (Vec3){1, 0, 0});
    float x, z;
    if (relative) {
        x = rel.x;
        z = rel.z;
    } else {
        x = v_dot(rel, right);
        z = v_dot(rel, front);
    }
    float h = sqrtf(x * x + z * z);
    float directional = dist > 1e-4f ? h / dist : 0.0f;          // straight above/below: no direction
    directional *= dist < 1.0f ? dist : 1.0f;                     // within a unit: spread out
    float p[4];
    quad_pan(atan2f(x, z), p);
    for (int i = 0; i < 4; i++) pan[i] = directional * p[i] + (1.0f - directional) * 0.5f;
    // Doppler (the listener's velocity is never set by the game: 0)
    if (g_ds.doppler && l->doppler_factor > 0 && dist > 1e-3f) {
        Vec3 dir = {rel.x / dist, rel.y / dist, rel.z / dist};
        float c = 343.0f / (l->distance_factor > 0 ? l->distance_factor : 1.0f);
        float vs = v_dot(b->d3.velocity, dir) * l->doppler_factor;
        float vl = relative ? 0.0f : v_dot(l->velocity, dir) * l->doppler_factor;
        if (vs > c * 0.5f) vs = c * 0.5f;
        if (vs < -c * 0.5f) vs = -c * 0.5f;
        float r = (c + vl) / (c + vs);
        *doppler = r < 0.5f ? 0.5f : r > 2.0f ? 2.0f : isfinite(r) ? r : 1.0f;
    }
}

// ---- mixing a buffer ---------------------------------------------------------------------
static void target_gains(const DsBuffer* b, float* gains, double* step) {
    float base = ds_mb_to_gain(b->volume);
    float att = 1.0f, pan[4] = {1, 1, 1, 1}, doppler = 1.0f;
    bool is3d = (b->caps & DSBCAPS_CTRL3D) != 0;
    if (is3d) spatialize(b, &att, pan, &doppler);
    for (int r = 0; r < b->nroutes; r++) {
        int bin = b->routes[r].bin;
        float g = base * ds_mb_to_gain(b->bin_volume[bin]);
        if (is3d) {
            g *= att;
            if (bin >= BIN_3D_FRONT_LEFT && bin <= BIN_3D_BACK_RIGHT) g *= pan[bin - BIN_3D_FRONT_LEFT];
        }
        gains[r] = bin < NBINS ? g : 0.0f;
    }
    double freq = b->frequency ? b->frequency : b->rate;
    *step = freq * doppler / g_ds.out_rate;
}

static void mix_buffer(DsBuffer* b, float bins[BIN_COUNT][CHUNK], int n) {
    if (!b->data || !b->frames || b->fmt == FMT_NONE) {
        b->playing = false;
        b->fade = 0;
        return;
    }
    float target[DS_MAX_ROUTES];
    double step;
    target_gains(b, target, &step);
    int nr = b->nroutes;
    float s0[DS_MAX_CHANNELS], s1[DS_MAX_CHANNELS], s[DS_MAX_CHANNELS];
    int ch = b->channels;

    if (!b->playing) {   // fading out after a stop
        int m = b->fade < n ? b->fade : n;
        double pos = b->fade_pos;
        for (int i = 0; i < m; i++) {
            u32 f = (u32)pos;
            if (f >= b->frames) break;
            fetch(b, f, b->lap, s);
            float t = (float)(b->fade - i) / 96.0f;
            for (int r = 0; r < nr; r++) bins[b->routes[r].bin][i] += s[b->routes[r].channel] * b->fade_gain[r] * t;
            pos += step;
        }
        b->fade_pos = pos;
        b->fade -= m;
        return;
    }
    if (!b->gains_valid) {
        memcpy(b->gain_now, target, sizeof target);
        b->gains_valid = true;
    }
    float g[DS_MAX_ROUTES], dg[DS_MAX_ROUTES];
    for (int r = 0; r < nr; r++) {
        g[r] = b->gain_now[r];
        dg[r] = (target[r] - g[r]) / n;
    }
    double pos = b->position;
    u32 frames = b->frames;
    int i = 0;
    for (; i < n; i++) {
        u32 f = (u32)pos;
        float frac = (float)(pos - f);
        fetch(b, f, b->lap, s0);
        if (f + 1 < frames)
            fetch(b, f + 1, b->lap, s1);
        else if (b->looping)
            fetch(b, 0, b->lap + 1, s1);
        else
            for (int c = 0; c < ch; c++) s1[c] = 0;
        for (int c = 0; c < ch; c++) s[c] = s0[c] + (s1[c] - s0[c]) * frac;
        for (int r = 0; r < nr; r++) {
            g[r] += dg[r];
            bins[b->routes[r].bin][i] += s[b->routes[r].channel] * g[r];
        }
        pos += step;
        if (pos >= frames) {
            if (b->looping) {
                pos -= frames;
                if (pos >= frames) pos = 0;
                b->lap++;
            } else {
                b->playing = false;
                pos = 0;
                i++;
                break;
            }
        }
    }
    b->position = pos;
    if (i == n)
        memcpy(b->gain_now, target, sizeof target);
    else
        b->gains_valid = false;
}

// ---- reverb --------------------------------------------------------------------------------
#define RV_COMBS 8
#define RV_ALLPASS 4
#define RV_MAXDELAY 32768   // pre-delay line (0.68 s at 48 kHz)
static const int comb_len[RV_COMBS] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};   // Freeverb's, at 44.1 kHz
static const int allpass_len[RV_ALLPASS] = {556, 441, 341, 225};
#define RV_SPREAD 23

typedef struct {
    float* buf;
    int len, at;
    float store;
} Comb;
typedef struct {
    float* buf;
    int len, at;
} Allpass;

static struct {
    bool ready;
    Comb comb[2][RV_COMBS];
    Allpass allpass[2][RV_ALLPASS];
    float pre[RV_MAXDELAY];
    int pre_at;
    float in_lp;
    // derived from the I3DL2 listener
    u32 serial;
    bool active;
    float room, reflections, late, in_lp_coef, feedback[RV_COMBS], damp, ap_gain;
    int er_tap[4], late_tap;
    float energy;
} rv;

static float rv_storage[2 * (RV_COMBS * 1700 * 2 + RV_ALLPASS * 600 * 2)];

static void rv_alloc(void) {
    float* p = rv_storage;
    float scale = g_ds.out_rate / 44100.0f;
    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < RV_COMBS; i++) {
            int len = (int)((comb_len[i] + c * RV_SPREAD) * scale);
            rv.comb[c][i] = (Comb){p, len, 0, 0};
            p += len;
        }
        for (int i = 0; i < RV_ALLPASS; i++) {
            int len = (int)((allpass_len[i] + c * RV_SPREAD) * scale);
            rv.allpass[c][i] = (Allpass){p, len, 0};
            p += len;
        }
    }
    rv.ready = true;
}

void ds_mixer_reset_reverb(void) {
    memset(rv_storage, 0, sizeof rv_storage);
    memset(rv.pre, 0, sizeof rv.pre);
    rv.in_lp = 0;
    for (int c = 0; c < 2; c++)
        for (int i = 0; i < RV_COMBS; i++) rv.comb[c][i].store = 0;
}

static void rv_configure(const DsI3DL2* p) {
    float fs = (float)g_ds.out_rate;
    rv.room = ds_mb_to_gain(p->room);
    rv.reflections = p->reflections > 0 ? powf(10.0f, p->reflections / 2000.0f) : ds_mb_to_gain(p->reflections);
    rv.late = p->reverb > 0 ? powf(10.0f, p->reverb / 2000.0f) : ds_mb_to_gain(p->reverb);
    rv.active = g_ds.reverb && rv.room > 0 && (rv.reflections > 0 || rv.late > 0);
    // the room's high frequencies: a one-pole low pass with gain room_hf at hf_reference
    float hf = ds_mb_to_gain(p->room_hf);
    float fref = p->hf_reference > 20 ? p->hf_reference : 5000.0f;
    float cosw = cosf(2.0f * (float)M_PI * (fref < 0.45f * fs ? fref : 0.45f * fs) / fs);
    if (hf >= 0.999f) {
        rv.in_lp_coef = 0;
    } else {
        if (hf < 0.01f) hf = 0.01f;
        float a = 1.0f - hf * hf, b = 1.0f - hf * hf * cosw;
        rv.in_lp_coef = (b - sqrtf(b * b - a * a)) / a;
    }
    float decay = p->decay_time < 0.1f ? 0.1f : p->decay_time > 20.0f ? 20.0f : p->decay_time;
    for (int i = 0; i < RV_COMBS; i++) {
        float len = (float)rv.comb[0][i].len;
        rv.feedback[i] = powf(10.0f, -3.0f * len / (decay * fs));
    }
    float ratio = p->decay_hf_ratio < 0.1f ? 0.1f : p->decay_hf_ratio > 2.0f ? 2.0f : p->decay_hf_ratio;
    rv.damp = ratio >= 1.0f ? 0.05f : 0.05f + 0.6f * (1.0f - ratio);
    float diffusion = p->diffusion < 0 ? 0 : p->diffusion > 100 ? 100 : p->diffusion;
    rv.ap_gain = 0.3f + 0.4f * diffusion / 100.0f;
    float er = p->reflections_delay < 0 ? 0 : p->reflections_delay > 0.3f ? 0.3f : p->reflections_delay;
    float late = p->reverb_delay < 0 ? 0 : p->reverb_delay > 0.1f ? 0.1f : p->reverb_delay;
    static const float er_scale[4] = {1.0f, 1.37f, 1.71f, 2.13f};
    for (int i = 0; i < 4; i++) {
        int t = (int)(er * er_scale[i] * fs) + 1;
        rv.er_tap[i] = t < RV_MAXDELAY ? t : RV_MAXDELAY - 1;
    }
    int lt = (int)((er + late) * fs) + 1;
    rv.late_tap = lt < RV_MAXDELAY ? lt : RV_MAXDELAY - 1;
}

// Adds the reverb of `in` (the I3DL2 bin) to the four speaker bins.
static void rv_process(const float* in, float bins[BIN_COUNT][CHUNK], int n) {
    if (!rv.ready) rv_alloc();
    if (!rv.active) {
        if (rv.energy != 0) {
            ds_mixer_reset_reverb();
            rv.energy = 0;
        }
        return;
    }
    float energy = 0;
    for (int i = 0; i < n; i++) {
        float x = in[i] * rv.room;
        rv.in_lp = x + rv.in_lp_coef * (rv.in_lp - x);
        x = rv.in_lp;
        if (fabsf(x) < 1e-20f) x = 0;
        rv.pre[rv.pre_at] = x;
        float er_l = 0, er_r = 0;
        for (int t = 0; t < 4; t++) {
            float v = rv.pre[(rv.pre_at - rv.er_tap[t] + RV_MAXDELAY) % RV_MAXDELAY] * 0.5f;
            if (t & 1)
                er_r += v;
            else
                er_l += v;
        }
        float lin = rv.pre[(rv.pre_at - rv.late_tap + RV_MAXDELAY) % RV_MAXDELAY] * 0.015f;
        rv.pre_at = (rv.pre_at + 1) % RV_MAXDELAY;
        float out[2];
        for (int c = 0; c < 2; c++) {
            float acc = 0;
            for (int k = 0; k < RV_COMBS; k++) {
                Comb* cb = &rv.comb[c][k];
                float y = cb->buf[cb->at];
                cb->store = y * (1.0f - rv.damp) + cb->store * rv.damp;
                if (fabsf(cb->store) < 1e-20f) cb->store = 0;
                cb->buf[cb->at] = lin + cb->store * rv.feedback[k];
                if (++cb->at >= cb->len) cb->at = 0;
                acc += y;
            }
            for (int k = 0; k < RV_ALLPASS; k++) {
                Allpass* ap = &rv.allpass[c][k];
                float bv = ap->buf[ap->at];
                float y = -acc + bv;
                ap->buf[ap->at] = acc + bv * rv.ap_gain;
                if (fabsf(ap->buf[ap->at]) < 1e-20f) ap->buf[ap->at] = 0;
                if (++ap->at >= ap->len) ap->at = 0;
                acc = y;
            }
            out[c] = acc * 3.0f * rv.late + (c ? er_r : er_l) * rv.reflections;
        }
        energy += fabsf(out[0]) + fabsf(out[1]);
        bins[BIN_FRONT_LEFT][i] += out[0];
        bins[BIN_FRONT_RIGHT][i] += out[1];
        bins[BIN_BACK_LEFT][i] += out[1] * 0.5f;
        bins[BIN_BACK_RIGHT][i] += out[0] * 0.5f;
    }
    rv.energy = energy;
}

// ---- output ------------------------------------------------------------------------------
static float g_limiter = 1.0f;

void ds_mixer_config(int rate, int channels) {
    g_ds.out_rate = rate;
    g_ds.out_channels = channels;
    rv.ready = false;
    rv.serial = ~0u;
}

static void render_chunk(float* out, int n) {
    static float bins[BIN_COUNT][CHUNK];
    memset(bins, 0, sizeof bins);
    DsI3DL2 i3dl2;
    u32 serial;
    pthread_mutex_lock(&g_ds.lock);
    for (int i = 0; i < DS_MAX_BUFFERS; i++) {
        DsBuffer* b = &g_ds.buffers[i];
        if (b->used && (b->playing || b->fade > 0)) mix_buffer(b, bins, n);
    }
    i3dl2 = g_ds.i3dl2;
    serial = g_ds.i3dl2_serial;
    g_ds.frames_mixed += (u64)n;
    pthread_mutex_unlock(&g_ds.lock);

    if (!rv.ready) rv_alloc();
    if (serial != rv.serial) {
        rv.serial = serial;
        rv_configure(&i3dl2);
    }
    rv_process(bins[BIN_I3DL2], bins, n);

    const float k = 0.70710678f;
    int oc = g_ds.out_channels;
    float peak = 0;
    for (int i = 0; i < n; i++) {
        float fl = bins[BIN_FRONT_LEFT][i] + bins[BIN_3D_FRONT_LEFT][i];
        float fr = bins[BIN_FRONT_RIGHT][i] + bins[BIN_3D_FRONT_RIGHT][i];
        float bl = bins[BIN_BACK_LEFT][i] + bins[BIN_3D_BACK_LEFT][i];
        float br = bins[BIN_BACK_RIGHT][i] + bins[BIN_3D_BACK_RIGHT][i];
        float c = bins[BIN_FRONT_CENTER][i], lfe = bins[BIN_LFE][i];
        float* o = out + i * oc;
        if (oc >= 6) {
            o[0] = fl, o[1] = fr, o[2] = c, o[3] = lfe, o[4] = bl, o[5] = br;
            for (int j = 6; j < oc; j++) o[j] = 0;
        } else if (oc == 2) {
            o[0] = fl + k * c + k * bl;
            o[1] = fr + k * c + k * br;
        } else {
            o[0] = 0.5f * (fl + fr) + k * c + 0.5f * (bl + br);
            for (int j = 1; j < oc; j++) o[j] = o[0];
        }
        for (int j = 0; j < oc; j++) {
            o[j] *= g_ds.master;
            float a = fabsf(o[j]);
            if (a > peak) peak = a;
        }
    }
    // peak limiter: the gain falls at once to keep this chunk under full scale
    // (ramped across it) and recovers slowly (~1.5 s)
    float want = peak > 0.98f ? 0.98f / peak : 1.0f;
    float from = g_limiter, to = want < g_limiter ? want : g_limiter + (1.0f - g_limiter) * 0.004f * n / 64.0f;
    if (to > 1.0f) to = 1.0f;
    if (from != 1.0f || to != 1.0f) {
        for (int i = 0; i < n; i++) {
            float gl = from + (to - from) * (float)(i + 1) / n;
            if (want < gl) gl = want;
            for (int j = 0; j < oc; j++) out[i * oc + j] *= gl;
        }
    }
    g_limiter = to;
    for (int i = 0; i < n * oc; i++) out[i] = out[i] > 1.0f ? 1.0f : out[i] < -1.0f ? -1.0f : out[i];
}

void ds_mixer_render(float* out, int frames) {
    while (frames > 0) {
        int n = frames < CHUNK ? frames : CHUNK;
        render_chunk(out, n);
        out += n * g_ds.out_channels;
        frames -= n;
    }
}
