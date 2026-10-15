## NoisePilot3 sound engine, second part: presets, instances, sequences, resource manager (`NP3Preset.cpp`, `NP3PresetInstance.cpp`, `NP3ResourceMan.cpp`, `NP3ResourceManRequest.cpp`, `NP3SampleInstance.cpp`, `NP3Sequence.cpp`, `NP3SequenceInstance.cpp`), `0x000D3454`-`0x000D821C`

Sources and headers in `src/NoisePilot3/unknown/` (no `__FILE__` strings: file names
follow the RTTI classes and are hypotheses). The CNP3Slider / CReverbMan /
CAudioManBack units that follow (`0x000D821D`-`0x000DD4B4`) have their own findings.
NP3.cpp keeps seeing these classes through its views (NP3Views.h, ChainInstances.h);
the new headers are not included together with those views.

### Bounds (observed, from `.rdata` order)

- **NP3Preset.cpp** `0x000D3454`-`0x000D41CB`: the CNP3Preset vftable (`0x0028EEAC`)
  and the "CNP3Preset::..." messages (to `0x0028F18F`). Code: three flag setters
  setup() calls (kept copies of bodies other classes share: also called from
  `0x000E3FB2` / `0x000F3E87`), then the class.
- **NP3PresetInstance.cpp** `0x000D41CC`-`0x000D591C`: vftable `0x0028F194`, messages to
  `0x0029044B`. The code starts with two CNP3SampleInstance flag setters only this file
  calls (`0x000D41CC` bit 0x8000, `0x000D41E2` bit 0x10000).
- **NP3ResourceMan.cpp** `0x000D591D`-`0x000D5DC6` and **NP3ResourceManRequest.cpp**
  `0x000D5DC7`-`0x000D6677`: one run of messages (`0x0029044C`-`0x00290C27`) holding the
  CSingleton<CNP3ResourceMan> (`0x002905B4`), CNP3ResourceMan (`0x002906B8`) and
  CNP3ResourceManRequest (`0x00290A10`) vftables; no gap separates the classes, so the
  split into two files is a hypothesis. The request's `load()` (`0x000D5DC7`) prints
  "CNP3ResourceMan::load()", its `setup()` "CNP3ResourceManFront::setup()".
- **NP3SampleInstance.cpp** `0x000D6678`-`0x000D75CA`: vftable `0x00290C2C`, messages to
  `0x0029197B`.
- **NP3Sequence.cpp** `0x000D75CB`-`0x000D775F`: vftable `0x00291980` and two messages.
- **NP3SequenceInstance.cpp** `0x000D7760`-`0x000D821C`: vftable `0x00291A0C`, messages and
  the constants 65536 / 65535 (to `0x0029228B`); CNP3Slider's vftable follows.

### Classes (observed)

- **CNP3Preset** (0xC0): flags (setup, unload request, capturing, 0x08 "count loads",
  0x10 counted in `g_np3PresetsLoading_0030ACB4`, 0x20 / 0x40 fast, 0x80 faster), train
  index, id, owner callback + user word, state, data offset in the presets' WAD, the
  captured sample and its second handle per layer (32 each), refcount, load count, a
  0x40-aligned load buffer, loaded / requested counters, CNP3PresetData. States 0-12:
  request the data (disk priority 9 fast, 10 faster, else 7; from the sample WAD when the
  presets are part of it; or take it from CNP3's graveyard), parse the header and layers,
  capture each layer's sample (capture kind and flags by group: 10-13 kind 2, 11 "faster";
  0x15 kind 3; 0x58 kind 0; both 0x15 / 0x58 flag 10 + faster), wait for the audio
  manager's callbacks, playable, failed, unload, purge. `update()` loops while a handler
  succeeds and changes the state; `shutdown()` requests the unload and updates (sleeping
  16666 us) until state 0.
- **CNP3PresetInstance** (0xF4): the master preset index, a time (frames while loading,
  then seconds), one sample instance per layer (32), counters of captured / failed /
  done layers. It starts every layer paused with the layer's settings
  (`setSampleInstanceInitialSettings`: priority (+1 with layer flag 0x100, max 100),
  channel gains (all ones with layer flag 0x80; LFE (index 3) only with 0x04, at 1 with
  0x40 else 0.0001; group 11: front three; 0x1B / 0x1C: front pair; groups 0-2, 0x15,
  0x16, 0x32, 0x57, 0x58: rears at 0.5 only on Dolby Digital output (`0x000E39C8`); others
  rears at 0.5), random gain / pitch (native and aux, re-randomized on loop with layer flag
  0x10), a random start delay, capture kind and flags, reverb wetness, Doppler factor,
  position and distances for positional layers (flag 0x04)). `statePlaying` resumes each
  layer when its start time falls into the frame (in range, group not full, player
  conditions of layer flags 0x400 / 0x800), stops out-of-range layers (range checked every
  16 frames, staggered by the instance index), and sets every frame: gain = instance gain x
  group data gain (+0x0C for the player, else +0x08) x mix gain (CNP3MixMan,
  `0x000C78E3`) x group gain x global group gain (near-silence 0.0001 when the global
  group is muted); pitch = pitch bend (layer +0x10 semitone hundredths over +0x12, bent
  away or back with flag 8) x group pitch (player: group data +0x10 unless 0, else the
  update's second argument) x instance pitch.
- **CNP3SampleInstance** (0x94): the captured sample + handle, the play state's voice and
  play state, priority (CNP3 re-sorts on change), capture argument, capture kind, retries,
  native / aux gains [0.0001, 1] and pitches [0.25, 4], the start delay. Settings go to the
  voice (audio manager front end) and to the base.
- **CNP3Sequence** (0x1A, packed): flags, CNP3SequenceData (m_02 bit 0 random order, bit 1
  one layer at a time with a random gap between m_04 and m_06), the last layer played.
- **CNP3SequenceInstance** (0x88): time to the next layer, 8 preset instance handles. The
  next preset: the only one; in order; or at random (up to 16 picks for a loaded one other
  than the last, else the first loaded one from after the last); a different, unlisted
  first pick is captured for later with the class's own callback (released as soon as it
  loads) unless the disk manager is throttled (`CDiskManFront::m_throttled`). The gap is
  65536 (never) without flag 2; the time only runs down while it is at most 65535.
- **CNP3ResourceMan** (0x40) / **CNP3ResourceManRequest** (0xC8): a local WAD is a
  0x800-byte list (count, u16 preset ids) read with `CDiskManFront::requestRead(9, ...)`;
  every id is captured (`capturePreset(id, 0, 1, 0, CNP3::callbackPreset, id, 1, 1)`) and
  listed; the request then waits until no FLAG_10 preset is loading and until every listed
  preset is loaded (failing when memory is low, on unload, or after 10 s and 300 updates:
  "Local WAD %s timeout exceeded ... Bug this to Eric H.!"). At most 16 requests load at
  once (`g_np3RequestsLoading_0030ACBC`). The list (0x30 requests, fixed) is a
  CChain<CNP3ResourceManRequest>; `isFull` (`0x000D5A7A`) and the next-free-index member
  (`0x000D5C96`, cf. CNP3Preset's `0x000CF513`) of that instance are emitted here.

### Folded code (observed)

- `0x000D69C1` (state 0, notify(9)) is the last state of all three instance classes
  (defined as CNP3SampleInstance::stateDone; the others in config/symbols.d).
- `0x000D7866` (`jmp CNP3Instance::notify`) is slot 23 of CNP3PresetInstance and
  CNP3SequenceInstance; `0x000D782D` (the set-up bit) is CNP3SequenceInstance's preset
  events 0/1/3/7/8 and CNP3PresetInstance's sample event 2; `0x000E2A50` (slot 29/30,
  "stop": sets 0x200) and `0x000EB872` (slot 26) are other files' kept copies; sample slot
  24 is `0x000187A3` (returns 0).

### Names (notes for the coordinator)

- NP3.cpp binds `CNP3Preset::unloadData` to `0x000D353E` (NP3Views.h), but the message
  "CNP3Preset::unloadData()" is in `0x000D372A`; to avoid a symbol conflict the source names
  `0x000D353E` `unload()` and `0x000D372A` `releaseData()` (names.manual.d records the
  evidence). Renaming NP3Views.h / NP3.cpp's binding would allow `unloadData` here.
- CNP3Instance's slot 12 (`setPan` in NP3Instance.h) is "setReverbWetness" and slot 19
  (`setReverbMix`) is "setDopplerFactor" by CNP3SampleInstance's messages; the overrides
  keep the base names (C++ requires it), names.manual.d has the message names.
- NP3Views.h names kept where there is no evidence (onAudioMan0-9, onPreset, onPreset2);
  where messages exist the new names differ (requestUnload / requestUnloadAll /
  setRequestCallback / requestLoad, onSampleInstancePlayingFailed / Stopped / Looped,
  onPresetInstanceDone): both spellings bind the same addresses.

### Original slips (observed)

- `CNP3PresetInstance::setSampleInstanceInitialSettings`: the start delay stored is the
  random offset `r` (0 when `delay + r < 0`), not `delay + r`.
- `CNP3SampleInstance::setChannelGains` sends the instance's previous gains to the voice.
- `CNP3SampleInstance::statePreStopping` without a play state stops (event 7) and still
  releases play state -1.
- `CNP3SequenceInstance::resume` resumes its presets with `all` FALSE and reports with
  pause()'s message; `CNP3PresetInstance::resume` reports "CNP3PresetInstance::pause()".
- `CNP3SampleInstance::shutdown` keeps the instance's priority (setup() resets it).

### Reconstruction notes

- The x87 products of `setSampleInstanceInitialSettings` (reverb wetness: int x 0.01 x
  wetness) are written in x87: an SSE version fails the test (double rounding differs).
  The pitch in `statePlaying` multiplies the unrounded ST0 of the semitone conversion
  (`0x000E3853`, callee_types ret=double) on the x87 stack.
- CNP3Preset::stateLoaded's header local has an out-of-line empty destructor (the folded
  `0x00023ECD`) while ~CNP3PresetData inlines it: a local wrapper class
  (`CNP3PresetHeaderLocal`, symbols.d) gives clang the call without changing NP3Group.h.
- Member chains' virtual members are called through pointers so clang keeps them virtual
  (MSVC did not devirtualize); `~CSingleton<CNP3ResourceMan>` is an inline specialization
  (as NP3MiscMan.cpp does for its singleton) with the out-of-line copy as a generated
  function.
- Tests poke the real vftables into objects whose virtual slots are called; the sequence
  instance's statePlaying test switches `this` between two objects (all slots free / all
  taken), since independent pokes cannot make eight handles agree.
- callee_types rows: `CNP3::captureSample` (u16 id, `mov dx` pushes stale upper bits),
  `0x000E3853` (ret=double), `CNP3Sequence::setIndexLayerLast` (u16).

### Status

175 functions VALIDATED (all seeds pass, 100% coverage): 7 generated functions (the
scalar deleting destructors of the five classes with vftables here, the out-of-line
`~CSingleton<CNP3ResourceMan>`) and 168 PON_FUNCs. Mutation checks (--no-record) fail as
expected (state transitions, NaN branch forms, boundary compares, x87 vs SSE rounding,
argument choices, the random / scan selection of sequence layers).
