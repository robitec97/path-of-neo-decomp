// dsound_internal.h - the DirectSound replacement's shared state (port/host/dsound).
//
// dsound.c implements the XDK 5849 DirectSound entry points the game imports;
// dsound_mixer.c is the software mixer that SDL's audio thread (or a clock
// thread without a device) runs. Both work on the buffers below under one host
// mutex (g_ds.lock). The mixer reads sample data straight from guest memory
// (the game owns it: SetBufferData) and never calls guest code.
#pragma once
#include <pthread.h>
#include <stdbool.h>

#include "runtime.h"

#define DS_OK 0x00000000u
#define DSERR_GENERIC 0x80004005u
#define DSERR_INVALIDCALL 0x88780032u
#define DSERR_OUTOFMEMORY 0x8007000Eu
#define DSERR_UNSUPPORTED 0x80004001u

#define DSBVOLUME_MIN (-10000)
#define DSBVOLUME_MAX 0

// DSBUFFERDESC.dwFlags
#define DSBCAPS_CTRL3D 0x00000010u
#define DSBCAPS_MUTE3DATMAXDISTANCE 0x00020000u
// Play / StopEx / Lock flags
#define DSBPLAY_LOOPING 0x00000001u
#define DSBPLAY_FROMSTART 0x00000002u
#define DSBSTOPEX_ENVELOPE 0x00000001u
#define DSBLOCK_FROMWRITECURSOR 0x00000001u
#define DSBLOCK_ENTIREBUFFER 0x00000002u
// GetStatus
#define DSBSTATUS_PLAYING 0x00000001u
#define DSBSTATUS_LOOPING 0x00000004u
// 3D
#define DS3D_DEFERRED 1u
#define DS3DMODE_NORMAL 0u
#define DS3DMODE_HEADRELATIVE 1u
#define DS3DMODE_DISABLE 2u

// Mix bins (XDK 5849 DSMIXBIN_*, indices).
enum {
    BIN_FRONT_LEFT, BIN_FRONT_RIGHT, BIN_FRONT_CENTER, BIN_LFE, BIN_BACK_LEFT, BIN_BACK_RIGHT,
    BIN_3D_FRONT_LEFT, BIN_3D_FRONT_RIGHT, BIN_3D_BACK_LEFT, BIN_3D_BACK_RIGHT,
    BIN_I3DL2, BIN_FXSEND_0,   // 11..31: effect sends (the game uses none; mixed nowhere)
    BIN_COUNT = 32
};

enum { FMT_NONE, FMT_PCM8, FMT_PCM16, FMT_ADPCM };

#define DS_MAX_BUFFERS 1024
#define DS_MAX_ROUTES 32
#define ADPCM_BLOCK_BYTES 36   // per channel
#define ADPCM_BLOCK_FRAMES 64
#define DS_MAX_CHANNELS 6

typedef struct {
    float x, y, z;
} Vec3;

// The 3D parameters of a buffer (IDirectSound3DBuffer); `pending` collects the
// deferred ones until CommitDeferredSettings.
typedef struct {
    Vec3 position, velocity;
    float min_distance, max_distance;
    u32 mode;
} Ds3DParams;

typedef struct {
    u8 channel, bin;
} DsRoute;

typedef struct {
    bool used;
    u32 object;          // the guest object address handed to the game
    u32 refs;
    u32 caps;            // DSBUFFERDESC.dwFlags
    // format
    int fmt;
    int channels;
    u32 rate;            // nSamplesPerSec
    u32 block_align;     // bytes per frame (PCM) or per ADPCM block (36 * channels)
    // data: guest memory the game bound (SetBufferData) or that CreateSoundBuffer took
    u32 data, bytes;
    u32 owned;           // guest allocation made here (freed on release / rebinding)
    u32 frames;          // whole frames in [data, data + bytes)
    // controls
    s32 volume;          // mB
    s32 headroom;        // mB
    u32 frequency;       // Hz, 0 = the format's rate
    int nroutes;
    DsRoute routes[DS_MAX_ROUTES];
    s32 bin_volume[BIN_COUNT];   // mB, per bin
    Ds3DParams d3, pending;
    u32 pending_mask;    // which of `pending` were set deferred (bits below)
    // play state (shared with the mixer)
    bool playing, looping;
    double position;     // frames
    u32 lap;             // incremented each time a looping buffer wraps
    u32 epoch;           // bumped whenever the data may have changed (decoded block cache)
    // mixer-private
    s32 cache_block[2];
    u32 cache_key[2];
    s16 cache[2][ADPCM_BLOCK_FRAMES * DS_MAX_CHANNELS];
    float gain_now[DS_MAX_ROUTES];   // the gains the last chunk ended with (ramps)
    bool gains_valid;
    int fade;            // frames of fade-out left after a stop (de-click), 0 = none
    double fade_pos;
    float fade_gain[DS_MAX_ROUTES];
} DsBuffer;

enum { P3D_POSITION = 1, P3D_VELOCITY = 2, P3D_MIN = 4, P3D_MAX = 8, P3D_MODE = 16 };

// DSI3DL2LISTENER (dsound.h), 0x30 bytes.
typedef struct {
    s32 room, room_hf;
    float room_rolloff_factor, decay_time, decay_hf_ratio;
    s32 reflections;
    float reflections_delay;
    s32 reverb;
    float reverb_delay, diffusion, density, hf_reference;
} DsI3DL2;

typedef struct {
    Vec3 position, velocity, front, top;
    float distance_factor, rolloff_factor, doppler_factor;
} DsListener;

typedef struct {
    pthread_mutex_t lock;
    bool created;
    u32 object;          // the IDirectSound guest object
    u32 refs;
    DsBuffer buffers[DS_MAX_BUFFERS];
    DsListener listener, listener_pending;
    u32 listener_pending_mask;
    DsI3DL2 i3dl2, i3dl2_pending;
    bool i3dl2_pending_set;
    u32 i3dl2_serial;
    u32 bin_headroom[BIN_COUNT];
    bool headphones;
    // output
    int out_rate, out_channels;
    float master;        // PON_AUDIO_VOLUME
    bool doppler;        // PON_AUDIO_DOPPLER (default on)
    bool reverb;         // PON_AUDIO_REVERB (default on)
    u64 frames_mixed;
} DsState;

extern DsState g_ds;

// dsound_mixer.c
void ds_mixer_config(int rate, int channels);    // before the first render
void ds_mixer_render(float* out, int frames);    // interleaved out_channels; takes g_ds.lock itself
void ds_mixer_reset_reverb(void);
// ADPCM: one block of `channels` channels -> 64 frames interleaved.
void ds_adpcm_decode_block(const u8* block, int channels, s16* out);
// Byte offset <-> frame of a buffer.
u32 ds_frame_to_byte(const DsBuffer* b, u32 frame);
u32 ds_byte_to_frame(const DsBuffer* b, u32 byte);
void ds_invalidate(DsBuffer* b);
float ds_mb_to_gain(s32 mb);

// dsound.c
void ds_init_state(void);   // defaults (idempotent)
bool ds_audio_open(void);   // the SDL device (or the clock thread)
