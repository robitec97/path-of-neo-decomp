## NoisePilot3 slider, reverb manager and audio manager back end (`NP3Slider.cpp`, `ReverbMan.cpp`, `AudioManBack.cpp`), `0x000D821D`–`0x000DD4B4`

Sources in `src/NoisePilot3/unknown/` (no `__FILE__` strings: file names follow
the RTTI classes and are hypotheses); headers `NP3Slider.h`, `ReverbMan.h`,
`AudioManBack.h`, `AudioManBackChains.h`.

### Bounds (observed, from `.rdata` order)

- After CNP3SequenceInstance's last message (`0x00292258`) come four adjacent
  vftables with no strings between them: CNP3Slider `0x00292290`, CReverbMan
  `0x00292298`, CSingleton<CAudioManBack> `0x002922A0`, CAudioManBack
  `0x002922A8`; then CAudioManBack's receivePackets / downloadDSPImage
  messages, the four CChain vftables (`0x00292C14`–`0x00292CD4`), the
  updateCourier / update / setup messages (to `0x002932D0`).
  CSingleton<CAudioManBankBack>'s vftable (`0x002934E0`) starts the next unit.
- **NP3Slider.cpp** `0x000D821D`–`0x000D8512` (8 functions) and
  **ReverbMan.cpp** `0x000D8513`–`0x000D8EB3` (13): nothing separates the two
  classes (no strings); one class per file follows the neighbouring units
  (hypothesis).
- **AudioManBack.cpp** `0x000D8EB4`–`0x000DD4B4` (132 functions): starts with
  CSingleton<CAudioManBack>(); its last function, setup (`0x000DD2B7`), lies
  past `0x000DC000` (CAudioManBankBack's file starts at `0x000DD4B5`).

### CNP3Slider (observed)

- 0x20 bytes: set-up flag, mode, value, end, rate, time, duration. A fade moves
  the value linearly in the mode's space (linear, sqrt, fourth root through two
  CRT `sqrt` calls) and getValue() maps it back (v, v², v⁴; returned in ST0).
  start() jumps to the end value when the time is 0 or the two values are less
  than 0.0001 apart. The rate of the sqrt modes is computed on the x87 stack
  from the unrounded `sqrt` result and the rounded start value.
- The destructor inlines shutdown()'s body; MixMan / MiscMan / ReverbMan call
  the out-of-line copies. NP3MiscMan.h and NP3MixMan.h include NP3Slider.h (the
  first view in NP3MiscMan.h is gone).

### CReverbMan (observed)

- 0xD4 bytes; created on first use (instance `0x0030ACC0`, create
  `0x000D8E82`, getInstance `0x000D8EA9` out of line, destroy `0x000D8594`
  deletes through vftable slot 0). Not a CSingleton (base CHeapBase only).
- Eight priority slots (free flag, reverb type 0..6, wetness, fade time; set
  up as free / -1 / 0 / 15); the highest started slot drives the audio
  manager's reverb. Two sliders (fourth-root mode): the wetness and a level
  that fades to 0 while the type changes (the new type is sent when the level
  is below 0.001 and not fading, then the level fades back to 1). The level
  sent is wetness × level, both rounded to float.
- start() with the same type only fades the wetness; with another type and no
  time both jump; else the level fades out over half the time
  (`AlignUpU32(time, 2) >> 1`). stop() restarts the highest started slot below
  the stopped one, else falls back to slot 0 as a dry reverb (type 0, wetness
  0, faded over 15; a type change fades the level out over 8 first).
- setIsEnabled(enabled, reset) is counted (first enable turns the front end's
  reverb on and restarts the current slot; last disable turns it off).
  CNP3::pauseAll passes FALSE (disable), resumeAll TRUE (NP3.cpp's first view
  called it setIsPaused). The front end's calls are CAudioManFront's
  activateReverb / deactivateReverb / setReverbType / setReverbWetness
  (performance commands 8 / 7 / 9 / 10, named after the back end's messages).
  shutdown() calls setIsEnabled(TRUE, TRUE) before clearing.
- `dead=`: start()'s unsigned fix-up `fadd 2^32` after converting
  `AlignUpU32(time, 2) >> 1` (the shift clears the sign bit).

### CAudioManBack (observed)

- 0x58 bytes, instance `0x0030ACD0` (NP3New, create and the vector deleting
  destructor are emitted in CAudioManPerformanceBack's range). Holds the
  courier to the front end (partner: CAudioManFront +0x10, mode 3), the
  DirectSound object, an idle flag and the last packet's time.
- receivePackets: type 0 (system: id 1 sets a source file name), 1 (bank: 14
  commands), 2 (performance: 13 commands), 3 (notifications: "Back End should
  not receive notification messages!"); unknown types / ids are skipped
  (dequeuePacketData(NULL, size)). Each command's locals start at -1 / 0 /
  -8000 (wetness in mB) before the dequeue. A failed wave load is reported to
  the front end (notify packet 2 with its handle). The listener stance copies
  three global vectors (`0x002D551C` origin, `0x002D552C` (0,1,0),
  `0x002D553C` (0,0,1)) before overwriting their components.
- updateCourier: 200 ms without packets set the idle flag and pause all play
  states (setIdle / clearIdle, as CDiskManBack's).
- setup checks the AUDIOMAN version (0x6D), sets up courier, DirectSound
  (full HRTF), the DSP image (read through CDiskManBack, then a dry I3DL2
  listener: room / reflections / reverb -10000 mB, HF reference 5000), the
  bank and the performance, prints the configuration, sends notify packet 0
  and runs one update; any failure shuts down again.
- Original slips: the bank / performance update failures print
  "CAudioManFront::update()"; several messages say "recievePackets".

### Template instances emitted here (observed)

- CChain<CAudioManWaveBack> (links 0x34), <CAudioManVoiceBack> (0xFC),
  <CAudioManPlayStateBack> (0x2C), <CDiskManRequestBack> (0x4C): every member
  but the folded ones (getFirst `0x00013833`, allocLink `0x00015BAC`,
  operator[] `0x00014878`, append `0x000F18C8`, findIndex `0x0014B2B4`,
  findData `0x00014536`). CChainLink<CAudioManVoiceBack>::setData is folded
  with PlayStateBack's (`0x000DCDD8`; both use slots 5 / 6);
  CChainLink<CDiskManRequestBack>::setData (`0x000DD0D5`) is also
  ChainInstances.cpp's CDiskManRequestFront one.
- The members are spread over the unit: link destructors / NP3New of the
  singletons (`0x000D8FD5`–`0x000D9149`), link vector deleting destructors /
  NP3Delete<link> / shutdown (`0x000D9308`–`0x000D9614`), get … CChainLink()
  per instance (`0x000DA2CE`–`0x000DBFA5`), the chain vector deleting
  destructors, operator= / setup, add / setData / grow / NP3New<CChain> /
  CChain() (to `0x000DD2B6`).
- `0x000D8EED`, the folded NP3Delete for every class with a virtual destructor
  (kept copy here), is defined as NP3Delete<CAudioManBankBack>: `delete p`
  through slot 0 with 1, or for arrays slot 0 with 3 (an empty array — cookie
  0 — goes to the global operator delete).

### Reconstruction notes

- Bodies from NP3ChainImpl (ChainImpl.h) as in ChainInstances.cpp; the
  boilerplate was generated by a scratch script (gen.py) from one description
  per instance. The out-of-line ~CChain and CChainLink() copies and
  ~CSingleton<CAudioManBack> are generated functions
  (`config/generated_functions.d/AudioManBack.tsv`).
- The payload and singleton classes come from the NP3Back agent's headers
  (AudioManWaveBack.h, AudioManVoiceBack.h, AudioManPlayStateBack.h,
  AudioManBankBack.h, AudioManPerformanceBack.h) and DiskManBack.h; the
  singletons' slot-0 vector deleting destructors are free `__thiscall`
  functions (their classes' headers are not this unit's).
  CAudioManPerformanceBack::activateReverb (`0x000DEEDF`) returns BOOL (0 when
  not set up).

### Harness notes

- NP3Delete<CChainLink<T> > (`0x000D9437`...): the original's register save
  (`push edi`) before the out-of-line link destructor is counted as its
  argument: `argmask=<link destructor>:0:0` (as ChainInstances.cpp).
- receivePackets: one-argument RIMTRACE calls share the cleanup of
  two-argument ones (`argmask=0x00117227:1:0`). The receivePacket stub draws
  one random number per call for type, id and size, so the id list repeats
  0..15 once per type entry to reach every command. dequeuePacketDataU32s is a
  varargs member (`this`, count, pointers): `out=` can only fill the first two
  pointers (every call has them; shorter calls have stack garbage at the later
  indices), so the wave-load flags word stays 0 and a swap of its bit
  extraction is not detected. The vectors passed by address are compared with
  `deref` (bank position / velocity from +4: their constructor is a stubbed
  call, so the vptr word is stale stack).
- setup's version-mismatch path, the RIMTRACE configuration dump and every
  failure path run; DirectSound calls are stubbed (stdcall XDK symbols in
  config/symbols.d/AudioManBack.tsv).
