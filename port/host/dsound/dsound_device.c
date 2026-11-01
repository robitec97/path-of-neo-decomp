// dsound_device.c - the mixer's output: an SDL3 audio stream pulling from
// ds_mixer_render on SDL's audio thread. Without a device (none, or
// PON_AUDIO=0) a clock thread runs the mixer in real time into a scratch buffer
// so that play cursors still move and streams still drain.
//
// Environment:
//   PON_AUDIO=0             no device (silent, the clock thread)
//   PON_AUDIO_CHANNELS=6    5.1 output (default stereo)
//   PON_AUDIO_VOLUME=x      master volume (default 1)
//   PON_AUDIO_REVERB=0      no I3DL2 reverb;  PON_AUDIO_DOPPLER=0  no Doppler
//   PON_AUDIO_WAV=path      also write the mixed output to a 16-bit WAV file
//   PON_AUDIO_STATS=1       buffer counts every 5 s (from DirectSoundDoWork)
#include <math.h>
#include <stdlib.h>
#include <unistd.h>

#include "dsound_internal.h"
#include "platform.h"

#define OUT_RATE 48000
#define BLOCK 512

static SDL_AudioStream* g_stream;
static pthread_t g_clock;
static bool g_clock_running;
static FILE* g_wav;
static u32 g_wav_bytes;

static void wav_header(FILE* f, u32 data_bytes, int channels) {
    u8 h[44];
    u32 rate = (u32)g_ds.out_rate, byte_rate = rate * channels * 2;
    memcpy(h, "RIFF", 4);
    u32 v = 36 + data_bytes;
    memcpy(h + 4, &v, 4);
    memcpy(h + 8, "WAVEfmt ", 8);
    v = 16;
    memcpy(h + 16, &v, 4);
    u16 s = 1;
    memcpy(h + 20, &s, 2);
    s = (u16)channels;
    memcpy(h + 22, &s, 2);
    memcpy(h + 24, &rate, 4);
    memcpy(h + 28, &byte_rate, 4);
    s = (u16)(channels * 2);
    memcpy(h + 32, &s, 2);
    s = 16;
    memcpy(h + 34, &s, 2);
    memcpy(h + 36, "data", 4);
    memcpy(h + 40, &data_bytes, 4);
    fseek(f, 0, SEEK_SET);
    fwrite(h, 1, 44, f);
}

// The run may end at any moment (killed by a time limit): the header is kept
// up to date after every block.
static void wav_write(const float* buf, int frames) {
    if (!g_wav) return;
    int n = frames * g_ds.out_channels;
    s16 tmp[BLOCK * 8];
    for (int i = 0; i < n; i++) tmp[i] = (s16)lrintf(buf[i] * 32767.0f);
    fseek(g_wav, 44 + g_wav_bytes, SEEK_SET);
    fwrite(tmp, 2, (size_t)n, g_wav);
    g_wav_bytes += (u32)n * 2;
    wav_header(g_wav, g_wav_bytes, g_ds.out_channels);
    fflush(g_wav);
}

static void SDLCALL feed(void* user, SDL_AudioStream* stream, int additional, int total) {
    float buf[BLOCK * 8];
    int frame_bytes = (int)sizeof(float) * g_ds.out_channels;
    while (additional > 0) {
        int n = (additional + frame_bytes - 1) / frame_bytes;
        if (n > BLOCK) n = BLOCK;
        ds_mixer_render(buf, n);
        wav_write(buf, n);
        SDL_PutAudioStreamData(stream, buf, n * frame_bytes);
        additional -= n * frame_bytes;
    }
}

static void* clock_main(void* arg) {
    float buf[BLOCK * 8];
    u64 start = pon_ticks_us(), done = 0;
    while (g_clock_running) {
        u64 due = (pon_ticks_us() - start) * (u64)g_ds.out_rate / 1000000u;
        while (done < due) {
            int n = due - done > BLOCK ? BLOCK : (int)(due - done);
            ds_mixer_render(buf, n);
            wav_write(buf, n);
            done += (u64)n;
        }
        usleep(5000);
    }
    return NULL;
}

bool ds_audio_open(void) {
    ds_init_state();
    const char* ch = getenv("PON_AUDIO_CHANNELS");
    int channels = ch && atoi(ch) == 6 ? 6 : 2;
    ds_mixer_config(OUT_RATE, channels);
    const char* wav = getenv("PON_AUDIO_WAV");
    if (wav && *wav) {
        g_wav = fopen(wav, "wb");
        if (g_wav) {
            wav_header(g_wav, 0, channels);
            pon_log("dsound", "recording the output to %s", wav);
        }
    }
    const char* on = getenv("PON_AUDIO");
    if (!(on && on[0] == '0')) {
        SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
        SDL_AudioSpec spec = {SDL_AUDIO_F32, channels, OUT_RATE};
        g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, NULL);
        if (g_stream) {
            SDL_ResumeAudioStreamDevice(g_stream);
            pon_log("dsound", "audio: SDL device stream, %d Hz, %d channels (%s)", OUT_RATE, channels,
                    SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
            return true;
        }
        pon_log("dsound", "audio: no output device (%s); mixing silently on a clock", SDL_GetError());
    } else {
        pon_log("dsound", "audio: PON_AUDIO=0, mixing silently on a clock");
    }
    g_clock_running = true;
    pthread_create(&g_clock, NULL, clock_main, NULL);
    return false;
}

void pon_audio_init(void) {
    ds_audio_open();
}
