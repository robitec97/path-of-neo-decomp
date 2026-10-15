## NoisePilot3 audio manager back end, `0x000DD4B5`–`0x000E4076`

Thirteen translation units in `src/NoisePilot3/unknown/`, from CAudioManBankBack
(right after CAudioManBack::setup, `0x000DD2B7`–`0x000DD4B4`, AudioManBack.cpp)
to CAudioManWave (ending before the wave header constructor `0x000E4077`, the
first function of the bank front end's unit). None has a `__FILE__` string;
bounds come from `.rdata`, where each unit's vftable(s) and messages follow the
previous unit's. File names are the class names (hypotheses). All 276
functions (263 PON_FUNCs + 13 generated functions) are VALIDATED.

| file | code | functions |
|---|---|---|
| AudioManBankBack.cpp | `0x000DD4B5`–`0x000DED4E` | 52 + `0x000DD86D` |
| AudioManPerformanceBack.cpp | `0x000DED4F`–`0x000DFEE9` | 39 + `0x000DF06D` |
| AudioManPlayStateBack.cpp | `0x000DFEEA`–`0x000E0503` | 18 + `0x000E04E8` |
| AudioManVoiceBack.cpp | `0x000E0504`–`0x000E199F` | 44 + `0x000E0976` |
| AudioManVoiceBuffer.cpp | `0x000E19A0`–`0x000E2072` | 12 |
| AudioManVoiceFrame.cpp | `0x000E2073`–`0x000E288B` | 19 + `0x000E272C` |
| AudioManWaveBack.cpp | `0x000E288C`–`0x000E328E` | 28 + `0x000E314E` |
| AudioManPlayState.cpp | `0x000E328F`–`0x000E3389` | 6 + `0x000E336E` |
| AudioManMatrix.cpp | `0x000E338A`–`0x000E380B` | 11 + `0x000E338A`, `0x000E33EF` |
| AudioManUtility.cpp | `0x000E380C`–`0x000E3B23` | 12 |
| AudioManVector.cpp | `0x000E3B24`–`0x000E3DAF` | 8 + `0x000E3B3F`, `0x000E3B6B` |
| AudioManVoice.cpp | `0x000E3DB0`–`0x000E3EBB` | 6 + `0x000E3EA0` |
| AudioManWave.cpp | `0x000E3EBC`–`0x000E4076` | 8 + `0x000E405B` |

### Structure
- **observed** The back end runs on the audio thread: CAudioManBack
  (AudioManBack.cpp) turns the front end's courier packets into calls on the
  bank (`CAudioManBankBack`, singleton `0x0030ACC4`) and the performance
  (`CAudioManPerformanceBack`, `0x0030ACC8`); back-to-front notifications
  are courier packets of type 3, ids 1–10 (`NP3_NOTIFY_*` in
  AudioManBackViews.h: wave loaded/failed, play state playing/stopped/failed/
  looped, enqueue failed, playing queued, dequeued, memory).
- **observed** Bank (0x328 bytes): four source files (slot 0 = the global WAD,
  checked by `verifySource`; slot 1 is set unchecked), preloaded header
  arrays per source (shared between sources via the "sharee"), the wave
  list, four voice lists (3D, 2D mono, stereo, surround; built with the eh
  vector iterators, so kept as raw storage) and one voice buffer per voice.
  A voice handle counts over the set-up lists in type order (`getVoice`;
  `removeVoiceByHandle` counts every list's capacity, set up or not).
- **observed** Batched loads: `batchWaveLoadBegin/End` nest; `updateWaves`
  runs a header pass then a body pass with `CDiskManBack::suspend(TRUE)`
  around each, the header pass ending when no batched wave is in state 2.
- **observed** Buffer formats: Xbox ADPCM (tag 0x69, 36/72-byte blocks of 64
  samples) for 3D/mono/stereo, 6-channel 16-bit PCM WAVEFORMATEXTENSIBLE (mask
  0x3F, SubFormat = KSDATAFORMAT_SUBTYPE_PCM at `0x00260EC8`) for surround,
  all 44.1 kHz.
- **observed** Performance (0x1D4 bytes): play state list, listener stance
  (DirectSound z negated), headphones, seven I3DL2 reverb presets written by
  `setupReverb` (preset 0 = off), reverb wetness -8000..0 mB pushed to every
  voice buffer as voice wetness + global wetness, clamped.
- **observed** CChain vftable slots (back-end instances, vftables
  `0x00292C14` wave, `0x00292C54` voice, `0x00292C94` play state): 3
  operator[] (`0x00014878`, folded), 4 get, 5 getElement, 6 append
  (`0x000F18C8`, folded), 7 add, 8 remove, 9 move, 10 swap, 13
  allocateLinks, 14 find. Play state chain: get `0x000DB151`, remove
  `0x000DB1EF`.

### Original slips (reproduced)
- `CAudioManVoiceBuffer::setGainSurround`: 3D voices get the five gains in a
  different bin order than 2D voices.
- `CAudioManVoiceBack::setMinMaxDistance` sets the buffer's minimum and
  maximum distance both to the maximum.
- `CAudioManVoiceBack::operator==` assigns the queued wave instead of
  comparing it.
- `CAudioManWave::operator==` ignores flag bits 4–6.
- `CAudioManPerformanceBack::enqueue` reads the front handle of a NULL play
  state when the lookup failed; `play()` prints "CAudioManPerformanceFront::play()";
  `getVoiceBuffer` and the bank's `update` print "CAudioManVoiceBack::";
  `loadWave` prints "CAudioManBack::loadWave()".
- `CAudioManBankBack::captureVoice` looks the wave up twice and ignores its
  first argument; `triggerVoices` calls `getIsBackSetup` (`0x000EC337`) twice
  and drops both results.

### Reconstruction notes
- Virtual calls MSVC did not devirtualize (members, locals) go through an
  `opaque()` asm helper; inline destructors with out-of-line copies are
  `inline __attribute__((used))` plus generated-function rows.
- `CAudioManWaveHeader` (8 bytes) is declared in AudioManWaveBack.h; its
  constructor `0x000E4077` and the empty destructor `0x00023ECD` are mapped in
  config/symbols.d/AudioManBankBack.tsv.
- Shared header NP3Instance.h: additive `CAudioManVector` declarations
  ((x, y, z) constructor, negate, getLength, getDistanceSquared, normalize,
  cross, getDistance); all objects build and NP3Instance.cpp still validates.

### Harness notes
- A stub `out=` that hands back a NULL object whose vptr is then called makes
  both builds call garbage; the original survives the unbalanced stack (EBP
  frame), the clang build (ESP frame) crashes. Tests keep such objects
  non-NULL.
- Loops sized by stubbed reads can hit the instruction limit in one build
  only; read stubs fail often enough to end them.
- One surviving mutant is equivalent: `sum < -8000` vs `<=` in
  `updateVoiceReverb` (both clamp to -8000).

### Open questions
- Whether AudioManUtility's helpers share a file with CAudioManMatrix or
  CAudioManVector (no strings tell).
- `verifySource` accepts a file whose first word is not -1 without reading
  anything else; the meaning of that word is unknown.
