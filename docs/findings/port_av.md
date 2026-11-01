# Port: audio (DirectSound) and movies (CRI Sofdec)

Module of the Mac port (docs/PORTING.md, Phase 3): the 35 DirectSound imports on
a software mixer with SDL3 audio output, and the 14 CRI Sofdec imports on
pl_mpeg. Files:

| File | What |
|---|---|
| `port/host/dsound/dsound.c` | the XDK 5849 DirectSound entry points (`w2c_pon_*`) |
| `port/host/dsound/dsound_mixer.c` | mixer: resampling, Xbox ADPCM, mix bins, 3D, Doppler, I3DL2 reverb, limiter |
| `port/host/dsound/dsound_device.c` | `pon_audio_init`: SDL3 audio stream, clock thread without a device, WAV capture |
| `port/host/dsound/dsound_internal.h` | shared state |
| `port/host/dsound/tests/` | `run.sh` + `test_dsound.c` (built only with `-DPON_AV_TEST`) |
| `port/host/movie/cri_movie.c` | CRI Sofdec on pl_mpeg |
| `port/host/movie/tests/` | `run.sh` + `test_movie.c` (PNG frames from the disc image) |
| `port/third_party/pl_mpeg/` | pl_mpeg.h (MIT), commit c871f2be |

## How the game uses DirectSound

NoisePilot3's back end (`src/NoisePilot3/unknown/AudioMan*Back.cpp`, its own
thread, `CAudioManBack::update` calls `DirectSoundDoWork`):

- `DirectSoundCreate`, `DirectSoundUseFullHRTF`, `DownloadEffectsImage` (DSP
  image from the disc; reverb index 0, crosstalk index 1), a dry
  `SetI3DL2Listener`, mix bin headroom (bins 0-2, 4, 5, 10: 1; LFE: 2),
  distance/rolloff/Doppler factors 1.
- One buffer per voice: `CreateSoundBuffer` with `dwBufferBytes = 0` and the
  bank's format (Xbox ADPCM mono/stereo, 64 samples per 36-byte block per
  channel; surround voices 6-channel 16-bit PCM WAVEFORMATEXTENSIBLE), 3D voices
  with `DSBCAPS_CTRL3D | DSBCAPS_MUTE3DATMAXDISTANCE` (0x20010). Then
  `SetBufferData` binds two "frames" of the engine's memory (0x1FEC bytes per
  channel for 3D/mono, 0x7FB0 stereo, 0xE300 surround).
- Streaming: the buffer loops (`Play(0, 0, DSBPLAY_LOOPING)`); the engine polls
  `GetCurrentPosition` (it rereads every 1 ms for up to 16.7 ms if the cursor is
  past the end) and refills the frame the cursor left, between `Lock`/`Unlock`
  of that frame (the data is written to the bound memory directly).
- `StopEx(0, DSBSTOPEX_ENVELOPE)` and then a busy loop on `GetStatus` until
  not playing (with the guest lock held): StopEx must report stopped at once.
- Gains: `SetMixBins` once (all at -8000 mB: 3D voices 3D_FL, 3D_BL, 3D_FR,
  3D_BR, center, I3DL2, LFE; mono the five speakers + I3DL2; stereo L/R pairs
  for front, center, back, I3DL2; surround the six speakers), then
  `SetMixBinVolumes_8` for the channel gains (3D voices in a scrambled order,
  an original slip kept), LFE and reverb send; `SetVolume`; `SetFrequency` from
  the pitch; `SetFormat` for another sample rate; `SetHeadroom` 600 (2D) / 0 (3D).
- 3D: listener `SetPosition`/`SetOrientation` and buffer `SetPosition`/
  `SetVelocity` deferred, `CommitDeferredSettings` every update; the engine
  sets a 3D voice's minimum and maximum distance both to its maximum (an
  original slip), so DirectSound's distance law is flat up to there and the
  voice is muted beyond it; distance attenuation is the engine's own (volume).

## The mixer

- 48 kHz float, stereo (or 5.1 with `PON_AUDIO_CHANNELS=6`), SDL3
  `SDL_OpenAudioDeviceStream` with a get-callback, 512-frame device buffers,
  rendered in chunks of up to 256 frames. One mutex covers the DirectSound
  state; the audio thread reads sample data from guest memory without the guest
  lock and never calls guest code. Without a device (or `PON_AUDIO=0`) a clock
  thread mixes in real time into a scratch buffer, so cursors still move.
- Sample data stays in guest memory. PCM is read at mix time; Xbox ADPCM is
  decoded per block into a two-block cache keyed by block, loop lap and a data
  epoch that `Unlock`, `SetBufferData`, `SetCurrentPosition` and `Play` bump.
  Block layout (OpenCE's CC0 finding, confirmed here against ffmpeg's
  `adpcm_ima_xbox`): per channel a 4-byte header (sample, step index), then
  4-byte nibble groups interleaved by channel; 64 frames per block: the header
  sample, then 63 nibbles; the 64th nibble pads.
- Resampling: linear interpolation at `frequency x Doppler / 48000`.
- Gain per route (channel -> bin) = volume x bin volume (mB), for 3D voices
  times the DirectSound inverse-distance attenuation (all bins) and, for the
  four 3D bins, an equal-power quad pan of the source direction in listener
  space (speakers at +-45 and +-135 degrees, spread out within one unit of the
  listener or straight above/below). Gains ramp across each chunk.
- **Headroom is not applied** (voice or mix bin): the XDK pairs them (2D
  voices 600 mB down, speaker bins one 6 dB step back up), so their net effect
  is 0 dB; applying one side only would make 2D and 3D voices differ by 6 dB.
  To be checked against a recording of the original if levels sound off.
- Doppler: `(c + v_listener) / (c + v_source)` along the line to the source,
  c = 343 / distance factor, clamped to 0.5-2 (`PON_AUDIO_DOPPLER=0` turns it
  off). The game never sets the listener's velocity.
- Output: 3D bins go to the matching speakers (the DSP image's crosstalk effect
  on the Xbox); stereo is L = FL + 0.707 C + 0.707 BL (R likewise), **LFE
  dropped**; 5.1 passes the six bins. Master volume `PON_AUDIO_VOLUME`, then a
  peak limiter (instant attack per chunk, ~1.5 s release) and a hard clip.
- Reverb ("light", not the DSP image): the I3DL2 bin, low-passed by RoomHF at
  HFReference and scaled by Room, feeds a pre-delay line with four early
  reflection taps (Reflections, ReflectionsDelay) and a Freeverb-style late part
  (eight damped combs, four all-passes; feedback from DecayTime, damping from
  DecayHFRatio, all-pass gain from Diffusion; ReverbDelay; Reverb level) into
  the four speaker bins. Density, RoomRolloffFactor and per-voice I3DL2 source
  settings are not modelled. `PON_AUDIO_REVERB=0` turns it off.
- `DownloadEffectsImage` returns an empty effect map; `DirectSoundUseFullHRTF`
  and `EnableHeadphones` are recorded only (no HRTF filtering).
- Debug: `PON_AUDIO_WAV=path` writes the mixed output to a WAV (header kept
  valid while running); `PON_AUDIO_STATS=1` logs buffer counts every 5 s.

## Movies

- The game (`src/SG/SG_MoviePlayer.cpp`): a player per movie created with the
  output size (512x256 full screen, 256x128 in a texture), a work buffer the
  game allocates (`CalcWorkSize`; GPU region 4 for full-screen movies) and a
  frame buffer of width x height x 4. `StartFname`, then a start loop
  (`GetFrame`/`ReleaseFrame`/`ExecServer`/16.7 ms wait while status 1, at most
  240 times), `Pause(1)`; every update `ExecServer`, status (3: the listener's
  `OnFinished`; 4: error), `Pause(0)` once, `GetFrame` into the 0x88-byte
  record at `Movie+0x38` (+0 non-zero: a frame; +8 width; +0x20 frame number,
  0 = the listener's first-frame call), `CopyFrame` (ARGB8888 into the frame
  buffer), the game's copy (swizzled or linear) into its double-buffered
  `sgTexture_Movie`, `ReleaseFrame`.
- The handle's function table: the handle is put in the work buffer with the
  original table (0x002E4EB8, XBE .data) as its first word; at the table's
  method addresses (Destroy 0x001CF8D0 +0x14, StartFname 0x001D7A20 +0x18,
  Stop 0x001D7620 +0x1C, GetStatus 0x001D7AD0 +0x20, Pause 0x001D7670 +0x28,
  the others a logger) host functions are written into the module's indirect
  call table, with the function types of guest functions of the same
  signatures, so the game's indirect calls reach them without the slow path.
- Decoding: pl_mpeg over the disc image (`pon_iso_find`/`pon_iso_pread`
  through buffer callbacks; names resolved against `criMw_SetPath`'s
  directory), audio disabled. Status 1 at start, 2 at the next server call,
  3 when the last frame has had its time, 4 when the file is missing or not
  MPEG. The movie clock runs in real time while playing and unpaused; a frame
  is due at index / frame rate (late ones are decoded and skipped);
  `CopyFrame` converts with `plm_frame_to_bgra` (BT.601) and sets A = 0xFF
  (pl_mpeg leaves the alpha bytes alone; the game's frame buffer is
  uninitialised heap or zeroed GPU memory; opaque is an assumption) at the create
  width's row length; a larger movie (PowerBubble, 256x256, into a 256x128
  texture) is scaled down to fit (nearest), a smaller one goes top left.
- Frame rates (pl_mpeg): 24, 29.97 and 30 fps (ffprobe's "48" is an artefact).
- **Movie sound**: separate NoisePilot sounds, not the files' audio.
  `FMVSoundsV2.bin` maps a movie name to a sound id that `Movie2::soundLoad`
  / `soundStart` play through NP3 (and so through DirectSound). Three files
  carry ADX streams (`B13_Smithzilla_Con.sfd`, `B13_Smithzilla_Des.sfd`,
  `serpahfight_256.sfd`), but the original never plays them: the library's
  sound output (`0x001C8C30`, "ADX??_SetupSound") is called by its init
  (`0x001C7980`, via `criMw_Fn_001BFF30`) with the DirectSound object stored at
  `0x0037C0E0`, which nothing writes (its only reference is that read), so its
  `CreateSoundBuffer` path fails with "E2003100700: DirectSound Object is
  NULL. Probably ADX??_SetupSound was not called" (`0x002B57A0`). The port
  plays no ADX either.

## Checks

- `port/host/dsound/tests/run.sh`: ADPCM round trip (33 dB SNR), ffmpeg
  `adpcm_ima_xbox` decodes the same file to the same 64 samples per block
  (max difference 16/32768: ffmpeg rounds the nibble expansion differently);
  a looping two-frame ADPCM voice refilled through Lock/GetCurrentPosition
  plays a 4 s signal gap-free (35 dB SNR against the source at 48 kHz); volume
  -600 mB exact to 0.1 %, bin muting; 3D: right/left, front balance, behind
  quieter, muted past the maximum distance; frequency x2: one-shot ends at
  501 ms, pitch 882 Hz; reverb tail decays. WAVs in `$PON_PORT_BUILD/av_tests`.
- `port/host/movie/tests/run.sh`: Atari, wb_logo, start_screen_512 (512x256),
  serpahfight_256 and PowerBubble (256x128 texture size) played through the
  game's call sequence on a simulated 60 Hz clock: started after one try, every
  frame of the stream delivered once and in order, frame 0 once, ended with
  status 3 after frames / fps, missing file status 4. PNGs in
  `$PON_PORT_BUILD/av_tests/movies`.

- Game run (2026-11-01, 30 s limit): `DirectSoundCreate`, the 14 KB DSP image,
  78 voice buffers (formats and mix bins accepted, nothing logged as
  unsupported), `EnableHeadphones`, then `criMw_SetPath`/`criMw_Init`
  (59.94 Hz); main() then stopped at 2.4 s in Havok's `initSingletons` (an
  indirect call to a missing function), before any sound or movie started.
  The recorded output (`PON_AUDIO_WAV`) is silent up to there, as expected.

## Notes for other modules

- Renderer: movie frames are written by game code into an `sgTexture_Xbox`
  between `sgTexture_Xbox::Lock` (`D3DTexture_LockRect`, level 0, flags 0) and
  `Unlock`, which calls nothing in D3D: the texture changes on every
  `LockRect` (two textures alternate; full-screen ones live in GPU region 4,
  512x256 ARGB8888).
