// test_dsound.c - a host-native test of the DirectSound replacement, outside the
// game (built only with -DPON_AV_TEST: port/host/dsound/tests/run.sh).
//
// It drives dsound.c through its w2c_pon_* entry points with structures laid
// out in a fake guest memory, as NoisePilot3's back end does, renders with
// ds_mixer_render and checks the result:
//   1. Xbox ADPCM: a test signal encoded here (IMA, 64 frames per 36-byte block,
//      the last nibble padding) decodes back within the codec's error;
//      the encoded file is also written as a WAVE_FORMAT 0x69 .wav for ffmpeg.
//   2. streaming: a looping 2D mono ADPCM buffer of two frames bound with
//      SetBufferData, refilled through Lock/Unlock whenever GetCurrentPosition
//      leaves a frame (the engine's scheme), plays the whole signal without
//      gaps (output compared with the source);
//   3. volume / mix bins: -600 mB and a left-only bin give the expected levels;
//   4. 3D: a source to the listener's right is louder on the right, behind it
//      quieter in stereo, and muted beyond the maximum distance;
//   5. frequency: a 16-bit PCM one-shot at twice its rate ends in half the time
//      (GetStatus) and its pitch doubles;
//   6. reverb: an I3DL2 preset with a send leaves a tail after the source stops.
// Output: out_*.wav in the directory given as argv[1].
#ifdef PON_AV_TEST
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "../dsound_internal.h"

// ---- the runtime the module uses ------------------------------------------------------
uint8_t* pon_mem;
static u32 g_heap_next = 0x00100000;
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
u64 pon_ticks_us(void) { return 0; }

static struct w2c_pon* X = NULL;
static int g_fail;
#define CHECK(cond, ...)                         \
    do {                                         \
        if (!(cond)) {                           \
            printf("FAIL: " __VA_ARGS__);        \
            printf("\n");                        \
            g_fail++;                            \
        } else {                                 \
            printf("ok:   " __VA_ARGS__);        \
            printf("\n");                        \
        }                                        \
    } while (0)

// ---- IMA encoder (64 frames / 36 bytes, the Xbox block) ---------------------------------
static const int step_t[89] = {
    7,     8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,    34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,   143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,   598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int idx_t[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

static int enc_nibble(int sample, int* pred, int* index) {
    int step = step_t[*index], diff = sample - *pred, code = 0;
    if (diff < 0) {
        code = 8;
        diff = -diff;
    }
    int vd = step >> 3;
    if (diff >= step) code |= 4, diff -= step, vd += step;
    step >>= 1;
    if (diff >= step) code |= 2, diff -= step, vd += step;
    step >>= 1;
    if (diff >= step) code |= 1, vd += step;
    *pred += code & 8 ? -vd : vd;
    if (*pred > 32767) *pred = 32767;
    if (*pred < -32768) *pred = -32768;
    *index += idx_t[code];
    if (*index < 0) *index = 0;
    if (*index > 88) *index = 88;
    return code;
}

// mono: frames (multiple of 64) -> blocks of 36 bytes
static void encode_mono(const s16* in, int frames, u8* out, int* index_carry) {
    int index = *index_carry;
    for (int b = 0; b < frames / 64; b++) {
        const s16* s = in + b * 64;
        u8* o = out + b * 36;
        int pred = s[0];
        o[0] = (u8)(pred & 0xFF);
        o[1] = (u8)((pred >> 8) & 0xFF);
        o[2] = (u8)index;
        o[3] = 0;
        memset(o + 4, 0, 32);
        for (int k = 1; k < 64; k++) {
            int code = enc_nibble(s[k], &pred, &index);
            int n = k - 1;   // nibble n codes sample n + 1
            o[4 + n / 2] |= (u8)(n & 1 ? code << 4 : code);
        }
        // the 64th nibble stays 0
    }
    *index_carry = index;
}

// ---- helpers ------------------------------------------------------------------------------
static void write_wav(const char* dir, const char* name, const float* buf, int frames, int ch, int rate) {
    char path[1024];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE* f = fopen(path, "wb");
    if (!f) return;
    u32 data = (u32)(frames * ch * 2), v;
    u16 s;
    fwrite("RIFF", 1, 4, f);
    v = 36 + data;
    fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    v = 16;
    fwrite(&v, 4, 1, f);
    s = 1;
    fwrite(&s, 2, 1, f);
    s = (u16)ch;
    fwrite(&s, 2, 1, f);
    v = (u32)rate;
    fwrite(&v, 4, 1, f);
    v = (u32)(rate * ch * 2);
    fwrite(&v, 4, 1, f);
    s = (u16)(ch * 2);
    fwrite(&s, 2, 1, f);
    s = 16;
    fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&data, 4, 1, f);
    for (int i = 0; i < frames * ch; i++) {
        float x = buf[i] > 1 ? 1 : buf[i] < -1 ? -1 : buf[i];
        s16 q = (s16)lrintf(x * 32767.0f);
        fwrite(&q, 2, 1, f);
    }
    fclose(f);
    printf("      wrote %s\n", path);
}

static double rms(const float* buf, int frames, int ch, int c) {
    double s = 0;
    for (int i = 0; i < frames; i++) s += (double)buf[i * ch + c] * buf[i * ch + c];
    return frames ? sqrt(s / frames) : 0;
}

// A WAVEFORMATEX at a, returns a.
static u32 put_format(u32 a, u16 tag, u16 ch, u32 rate, u16 bits) {
    memset(gptr(a), 0, 0x14);
    wr16(a, tag);
    wr16(a + 2, ch);
    wr32(a + 4, rate);
    u16 align = tag == 0x69 ? (u16)(36 * ch) : (u16)(ch * bits / 8);
    wr32(a + 8, tag == 0x69 ? rate * align / 64 : rate * align);
    wr16(a + 12, align);
    wr16(a + 14, tag == 0x69 ? 4 : bits);
    wr16(a + 16, tag == 0x69 ? 2 : 0);
    wr16(a + 18, 64);
    return a;
}

static u32 g_ds_obj;
static u32 scratch(u32 bytes) { return pon_heap_alloc(bytes, 16); }

static u32 create_buffer(u32 flags, u32 fmt) {
    u32 desc = scratch(24), out = scratch(4);
    memset(gptr(desc), 0, 24);
    wr32(desc, 24);
    wr32(desc + 4, flags);
    wr32(desc + 12, fmt);
    u32 hr = w2c_pon_IDirectSound_CreateSoundBuffer(X, g_ds_obj, desc, out, 0);
    return hr == 0 ? rd32(out) : 0;
}

static void set_bins(u32 buf, int n, const u32* bins, const s32* vols, bool volumes_only) {
    u32 mb = scratch(8), pairs = scratch(8 * n);
    wr32(mb, (u32)n);
    wr32(mb + 4, pairs);
    for (int i = 0; i < n; i++) {
        wr32(pairs + 8 * i, bins[i]);
        wr32(pairs + 8 * i + 4, (u32)vols[i]);
    }
    if (volumes_only)
        w2c_pon_IDirectSoundBuffer_SetMixBinVolumes_8(X, buf, mb);
    else
        w2c_pon_IDirectSoundBuffer_SetMixBins(X, buf, mb);
}

static u32 status_of(u32 buf) {
    u32 st = scratch(4);
    w2c_pon_IDirectSoundBuffer_GetStatus(X, buf, st);
    return rd32(st);
}

static void stop_all(u32* bufs, int n) {
    for (int i = 0; i < n; i++) w2c_pon_IDirectSoundBuffer_StopEx(X, bufs[i], 0, 1);
    float tmp[1024 * 2];
    ds_mixer_render(tmp, 1024);
}

int main(int argc, char** argv) {
    const char* dir = argc > 1 ? argv[1] : ".";
    pon_mem = calloc(1, 64u << 20);
    ds_init_state();
    g_ds.reverb = true;
    g_ds.doppler = true;
    ds_mixer_config(48000, 2);
    u32 out = scratch(4);
    w2c_pon_DirectSoundCreate(X, 0, out, 0);
    g_ds_obj = rd32(out);
    CHECK(g_ds_obj != 0, "DirectSoundCreate");

    // ---- 1. ADPCM codec -----------------------------------------------------------------
    const int RATE = 22050, SECONDS = 4, FRAMES = RATE * SECONDS / 64 * 64;
    s16* src = malloc(FRAMES * 2);
    for (int i = 0; i < FRAMES; i++) {
        double t = (double)i / RATE;
        double f = 220.0 + 330.0 * t;   // a rising tone, 220 -> 1540 Hz
        double env = 0.6 + 0.3 * sin(2 * M_PI * 0.5 * t);
        src[i] = (s16)(env * 20000.0 * sin(2 * M_PI * (220.0 * t + 165.0 * t * t)) + (f > 1e9 ? 1 : 0));
    }
    int adpcm_bytes = FRAMES / 64 * 36;
    u8* enc = malloc(adpcm_bytes);
    int carry = 0;
    encode_mono(src, FRAMES, enc, &carry);
    s16 blk[64];
    double err = 0, sig = 0;
    for (int b = 0; b < FRAMES / 64; b++) {
        ds_adpcm_decode_block(enc + 36 * b, 1, blk);
        for (int k = 0; k < 64; k++) {
            double d = blk[k] - src[b * 64 + k];
            err += d * d;
            sig += (double)src[b * 64 + k] * src[b * 64 + k];
        }
    }
    double snr = 10 * log10(sig / (err + 1));
    CHECK(snr > 25.0, "ADPCM round trip SNR %.1f dB", snr);
    {   // the encoded sound as a WAVE_FORMAT 0x69 file for an external decoder (ffmpeg)
        char path[1024];
        snprintf(path, sizeof path, "%s/xbox_adpcm_0x69.wav", dir);
        FILE* f = fopen(path, "wb");
        u32 v;
        u16 s;
        fwrite("RIFF", 1, 4, f);
        v = 4 + 8 + 20 + 8 + adpcm_bytes;
        fwrite(&v, 4, 1, f);
        fwrite("WAVEfmt ", 1, 8, f);
        v = 20;
        fwrite(&v, 4, 1, f);
        s = 0x69;
        fwrite(&s, 2, 1, f);
        s = 1;
        fwrite(&s, 2, 1, f);
        v = RATE;
        fwrite(&v, 4, 1, f);
        v = RATE * 36 / 64;
        fwrite(&v, 4, 1, f);
        s = 36;
        fwrite(&s, 2, 1, f);
        s = 4;
        fwrite(&s, 2, 1, f);
        s = 2;
        fwrite(&s, 2, 1, f);
        s = 64;
        fwrite(&s, 2, 1, f);
        fwrite("data", 1, 4, f);
        v = adpcm_bytes;
        fwrite(&v, 4, 1, f);
        fwrite(enc, 1, adpcm_bytes, f);
        fclose(f);
        // and our own decode of it
        float* dec = malloc(FRAMES * sizeof(float));
        for (int b = 0; b < FRAMES / 64; b++) {
            ds_adpcm_decode_block(enc + 36 * b, 1, blk);
            for (int k = 0; k < 64; k++) dec[b * 64 + k] = blk[k] / 32768.0f;
        }
        write_wav(dir, "xbox_adpcm_decoded.wav", dec, FRAMES, 1, RATE);
        free(dec);
    }

    // ---- 2. streaming a looping ADPCM buffer -------------------------------------------------
    // Two frames of 0x1FEC bytes (227 blocks each), as CAudioManVoiceBuffer::setup makes
    // them for a mono voice; refilled when the play cursor moves into the other frame.
    const u32 FRAME_BYTES = 0x1FEC, BUF_BYTES = FRAME_BYTES * 2;
    u32 fmt = put_format(scratch(0x14), 0x69, 1, RATE, 4);
    u32 voice = create_buffer(0, fmt);
    CHECK(voice != 0, "CreateSoundBuffer (ADPCM mono, no memory)");
    u32 data = scratch(BUF_BYTES);
    CHECK(w2c_pon_IDirectSoundBuffer_SetBufferData(X, voice, data, BUF_BYTES) == 0, "SetBufferData");
    {
        u32 bins[6] = {0, 1, 2, 4, 5, 10};
        s32 vols[6] = {-8000, -8000, -8000, -8000, -8000, -8000};
        set_bins(voice, 6, bins, vols, false);
        s32 v2[5] = {0, 0, -10000, -10000, -10000};
        u32 b2[5] = {0, 1, 2, 4, 5};
        set_bins(voice, 5, b2, v2, true);   // front left/right at 0 mB
    }
    u32 fed = 0;   // bytes of `enc` given to the buffer
    u32 p1 = scratch(4), n1 = scratch(4), play = scratch(4);
    // fill both frames
    for (int fr = 0; fr < 2; fr++) {
        w2c_pon_IDirectSoundBuffer_Lock(X, voice, fr * FRAME_BYTES, FRAME_BYTES, p1, n1, 0, 0, 0);
        u32 n = adpcm_bytes - fed < FRAME_BYTES ? adpcm_bytes - fed : FRAME_BYTES;
        memset(gptr(rd32(p1)), 0, FRAME_BYTES);
        memcpy(gptr(rd32(p1)), enc + fed, n);
        fed += n;
        w2c_pon_IDirectSoundBuffer_Unlock(X, voice, rd32(p1), FRAME_BYTES, 0, 0);
    }
    w2c_pon_IDirectSoundBuffer_SetCurrentPosition(X, voice, 0);
    w2c_pon_IDirectSoundBuffer_Play(X, voice, 0, 0, DSBPLAY_LOOPING);
    CHECK(status_of(voice) == (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING), "GetStatus: playing, looping");
    int out_frames = (int)((double)FRAMES / RATE * 48000) + 4800;
    float* mix = calloc((size_t)out_frames * 2, sizeof(float));
    int cur_frame = 0, done = 0, underrun = 0;
    u32 max_play = 0;
    while (done < out_frames) {
        int n = out_frames - done < 480 ? out_frames - done : 480;   // 10 ms, like the engine's update
        ds_mixer_render(mix + done * 2, n);
        done += n;
        w2c_pon_IDirectSoundBuffer_GetCurrentPosition(X, voice, play, 0);
        u32 pos = rd32(play);
        if (pos > max_play) max_play = pos;
        int in_frame = pos >= FRAME_BYTES;
        if (in_frame != cur_frame) {
            // the frame just left gets the next part of the sound
            u32 off = cur_frame * FRAME_BYTES;
            w2c_pon_IDirectSoundBuffer_Lock(X, voice, off, FRAME_BYTES, p1, n1, 0, 0, 0);
            memset(gptr(rd32(p1)), 0, FRAME_BYTES);
            u32 m = fed < (u32)adpcm_bytes ? (adpcm_bytes - fed < FRAME_BYTES ? adpcm_bytes - fed : FRAME_BYTES) : 0;
            if (m) memcpy(gptr(rd32(p1)), enc + fed, m);
            fed += m;
            w2c_pon_IDirectSoundBuffer_Unlock(X, voice, rd32(p1), FRAME_BYTES, 0, 0);
            cur_frame = in_frame;
        }
    }
    CHECK(max_play < BUF_BYTES, "play cursor stays inside the buffer (max 0x%X of 0x%X)", max_play, BUF_BYTES);
    CHECK(fed == (u32)adpcm_bytes, "the whole sound was streamed (%u of %u bytes)", fed, adpcm_bytes);
    // compare with the source resampled to 48 kHz (left channel; mono to FL and FR at 0 mB)
    {
        double e = 0, s = 0;
        int cmp = (int)((double)(FRAMES - 64) / RATE * 48000);
        for (int i = 0; i < cmp; i++) {
            double t = i * (double)RATE / 48000.0;
            int k = (int)t;
            double ref = (src[k] + (src[k + 1] - src[k]) * (t - k)) / 32768.0;
            double d = mix[i * 2] - ref;
            e += d * d;
            s += ref * ref;
        }
        double snr2 = 10 * log10(s / (e + 1e-12));
        CHECK(snr2 > 20.0, "streamed output matches the source: SNR %.1f dB over %.2f s", snr2, cmp / 48000.0);
        (void)underrun;
    }
    write_wav(dir, "out_stream.wav", mix, out_frames, 2, 48000);
    w2c_pon_IDirectSoundBuffer_StopEx(X, voice, 0, 1);
    CHECK(status_of(voice) == 0, "StopEx: GetStatus reports stopped at once");

    // ---- 3. volume and mix bins ---------------------------------------------------------------
    // one block of the source, looped
    const int TONE = 64 * 345;   // 1 s at 22050
    s16* tone = malloc(TONE * 2);
    for (int i = 0; i < TONE; i++) tone[i] = (s16)(16000 * sin(2 * M_PI * 441.0 * i / RATE));
    u32 pcmfmt = put_format(scratch(0x14), 1, 1, RATE, 16);
    u32 pcm = create_buffer(0, pcmfmt);
    u32 pdata = scratch(TONE * 2);
    memcpy(gptr(pdata), tone, TONE * 2);
    w2c_pon_IDirectSoundBuffer_SetBufferData(X, pcm, pdata, TONE * 2);
    {
        u32 bins[2] = {0, 1};
        s32 vols[2] = {0, -10000};
        set_bins(pcm, 2, bins, vols, false);
    }
    w2c_pon_IDirectSoundBuffer_SetVolume(X, pcm, (u32)-600);
    w2c_pon_IDirectSoundBuffer_Play(X, pcm, 0, 0, DSBPLAY_LOOPING);
    float* buf = calloc(48000 * 2, sizeof(float));
    ds_mixer_render(buf, 4800);   // settle ramps
    ds_mixer_render(buf, 24000);
    double l = rms(buf, 24000, 2, 0), r = rms(buf, 24000, 2, 1);
    double expect = 16000.0 / 32768.0 / sqrt(2.0) * pow(10.0, -600 / 2000.0);
    CHECK(fabs(l / expect - 1.0) < 0.03, "SetVolume -600 mB: left RMS %.4f (expected %.4f)", l, expect);
    CHECK(r < 1e-4, "bin volume -10000 on the right: right RMS %.6f", r);
    w2c_pon_IDirectSoundBuffer_StopEx(X, pcm, 0, 1);
    ds_mixer_render(buf, 1024);

    // ---- 4. 3D ------------------------------------------------------------------------------------
    u32 v3d = create_buffer(DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE, pcmfmt);
    w2c_pon_IDirectSoundBuffer_SetBufferData(X, v3d, pdata, TONE * 2);
    {
        // NoisePilot's 3D bins (CAudioManVoiceBuffer::setMixBins), then its gains at 0 mB
        u32 bins[7] = {6, 8, 7, 9, 2, 10, 3};
        s32 vols[7] = {-8000, -8000, -8000, -8000, -8000, -8000, -8000};
        set_bins(v3d, 7, bins, vols, false);
        u32 b2[4] = {6, 7, 8, 9};
        s32 v2[4] = {0, 0, 0, 0};
        set_bins(v3d, 4, b2, v2, true);
    }
    w2c_pon_IDirectSound_SetPosition(X, g_ds_obj, 0, 0, 0, 1);
    w2c_pon_IDirectSound_SetOrientation(X, g_ds_obj, 0, 0, 1, 0, 1, 0, 1);
    w2c_pon_IDirectSoundBuffer_SetMaxDistance(X, v3d, 1e9f, 1);
    w2c_pon_IDirectSoundBuffer_SetMinDistance(X, v3d, 50.0f, 1);
    w2c_pon_IDirectSoundBuffer_SetMaxDistance(X, v3d, 50.0f, 1);
    w2c_pon_IDirectSoundBuffer_SetPosition(X, v3d, 10, 0, 0, 1);   // to the right
    w2c_pon_IDirectSound_CommitDeferredSettings(X, g_ds_obj);
    w2c_pon_IDirectSoundBuffer_Play(X, v3d, 0, 0, DSBPLAY_LOOPING);
    ds_mixer_render(buf, 4800);
    ds_mixer_render(buf, 24000);
    l = rms(buf, 24000, 2, 0), r = rms(buf, 24000, 2, 1);
    CHECK(r > 3 * l, "3D source to the right: right %.4f > 3 x left %.4f", r, l);
    float* track = calloc(48000 * 4 * 2, sizeof(float));
    for (int step = 0; step < 40; step++) {   // once round the listener in 4 s
        double a = 2 * M_PI * step / 40.0;
        w2c_pon_IDirectSoundBuffer_SetPosition(X, v3d, (f32)(10 * sin(a)), 0, (f32)(10 * cos(a)), 1);
        w2c_pon_IDirectSound_CommitDeferredSettings(X, g_ds_obj);
        ds_mixer_render(track + step * 4800 * 2, 4800);
    }
    write_wav(dir, "out_3d_circle.wav", track, 48000 * 4, 2, 48000);
    w2c_pon_IDirectSoundBuffer_SetPosition(X, v3d, 0, 0, -10, 0);   // behind, immediate
    ds_mixer_render(buf, 4800);
    ds_mixer_render(buf, 24000);
    double lb = rms(buf, 24000, 2, 0), rb = rms(buf, 24000, 2, 1);
    w2c_pon_IDirectSoundBuffer_SetPosition(X, v3d, 0, 0, 10, 0);   // ahead
    ds_mixer_render(buf, 4800);
    ds_mixer_render(buf, 24000);
    double lf = rms(buf, 24000, 2, 0), rf = rms(buf, 24000, 2, 1);
    CHECK(fabs(lf - rf) < 0.01 * lf && lb < lf, "ahead: balanced (%.4f / %.4f); behind: quieter in stereo (%.4f)", lf,
          rf, lb);
    (void)rb;
    w2c_pon_IDirectSoundBuffer_SetPosition(X, v3d, 0, 0, 60, 0);   // beyond the maximum distance
    ds_mixer_render(buf, 4800);
    ds_mixer_render(buf, 24000);
    CHECK(rms(buf, 24000, 2, 0) < 1e-5, "muted beyond the maximum distance");
    stop_all(&v3d, 1);

    // ---- 5. frequency ----------------------------------------------------------------------------
    w2c_pon_IDirectSoundBuffer_SetVolume(X, pcm, 0);
    w2c_pon_IDirectSoundBuffer_SetFrequency(X, pcm, RATE * 2);
    w2c_pon_IDirectSoundBuffer_SetCurrentPosition(X, pcm, 0);
    w2c_pon_IDirectSoundBuffer_Play(X, pcm, 0, 0, 0);
    int ms = 0;
    while (status_of(pcm) & DSBSTATUS_PLAYING) {
        ds_mixer_render(buf, 48);
        ms++;
        if (ms > 5000) break;
    }
    CHECK(abs(ms - 500) <= 6, "one-shot of 1 s at twice its rate ends after %d ms", ms);
    {
        // pitch: count zero crossings over 0.25 s of a looping play at twice the rate
        w2c_pon_IDirectSoundBuffer_Play(X, pcm, 0, 0, DSBPLAY_LOOPING);
        ds_mixer_render(buf, 4800);
        ds_mixer_render(buf, 12000);
        int zc = 0;
        for (int i = 1; i < 12000; i++) zc += (buf[2 * i] >= 0) != (buf[2 * i - 2] >= 0);
        double hz = zc / 2.0 / 0.25;
        CHECK(fabs(hz - 882.0) < 10, "pitch at twice the rate: %.0f Hz (882 expected)", hz);
        stop_all(&pcm, 1);
    }

    // ---- 6. reverb ---------------------------------------------------------------------------------
    {
        u32 pre = scratch(0x30);
        // I3DL2 "hall"-like
        wr32(pre + 0x00, (u32)-1000);
        wr32(pre + 0x04, (u32)-300);
        wrf32(pre + 0x08, 0);
        wrf32(pre + 0x0C, 2.5f);
        wrf32(pre + 0x10, 0.8f);
        wr32(pre + 0x14, (u32)-1500);
        wrf32(pre + 0x18, 0.02f);
        wr32(pre + 0x1C, (u32)-200);
        wrf32(pre + 0x20, 0.03f);
        wrf32(pre + 0x24, 100);
        wrf32(pre + 0x28, 100);
        wrf32(pre + 0x2C, 5000);
        w2c_pon_IDirectSound_SetI3DL2Listener(X, g_ds_obj, pre, 1);
        w2c_pon_IDirectSound_CommitDeferredSettings(X, g_ds_obj);
        u32 bins[3] = {0, 1, 10};
        s32 vols[3] = {0, 0, 0};
        set_bins(pcm, 3, bins, vols, false);
        w2c_pon_IDirectSoundBuffer_SetFrequency(X, pcm, 0);
        w2c_pon_IDirectSoundBuffer_SetCurrentPosition(X, pcm, 0);
        w2c_pon_IDirectSoundBuffer_Play(X, pcm, 0, 0, 0);   // 1 s one-shot
        float* rvb = calloc(48000 * 3 * 2, sizeof(float));
        ds_mixer_render(rvb, 48000 * 3);
        double tail = rms(rvb + 2 * (48000 + 9600), 24000, 2, 0);   // 0.2-0.7 s after the end
        double late = rms(rvb + 2 * (48000 * 2 + 24000), 24000, 2, 0);
        CHECK(tail > 0.005 && late < tail, "reverb tail after the sound: %.4f, decaying (%.4f a second later)", tail,
              late);
        write_wav(dir, "out_reverb.wav", rvb, 48000 * 3, 2, 48000);
        CHECK(!(status_of(pcm) & 1), "one-shot ended");
    }

    printf("%s (%d failed)\n", g_fail ? "FAILED" : "all passed", g_fail);
    return g_fail ? 1 : 0;
}
#endif
