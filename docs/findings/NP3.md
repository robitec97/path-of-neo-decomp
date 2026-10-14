## NoisePilot3 sound engine, first part (`NP3.cpp`, `NP3Group.cpp`, `NP3Instance.cpp`, `NP3MiscMan.cpp`, `NP3MixMan.cpp`), `0x000C9CAA`–`0x000D3453`

Sources in `src/NoisePilot3/unknown/` (no `__FILE__` strings: file names follow
the RTTI classes and are hypotheses); headers `NP3.h`, `NP3Chains.h`,
`NP3Group.h`, `NP3Instance.h`, `NP3MiscMan.h`, `NP3MixMan.h`, `NP3Views.h`
(minimal views of the classes of later files: presets, instances, sequences,
resource manager, audio manager front end, CIMS, reverb manager).

### Bounds (observed, from `.rdata` order)

- **NP3.cpp** `0x000C9CAA`–`0x000D128F`: its `.rdata` starts with the
  CAudioManVector vftable (`0x0028A95C`, right after CIMS's last message
  `0x0028A934`) and ends with the last "CNP3::capturePresetForPresetInstance()"
  message (`0x0028E638`); the code starts with CAudioManVector::operator==. The
  CChain / CTrain instance vftables (`0x0028CF44`–`0x0028D054`) and the CNP3 /
  CSingleton<CNP3> vftables sit among its messages. The header helpers before it
  (`0x000C9996`–`0x000C9C43`: CAudioManConfig name setters, CNP3Preset refcount /
  state helpers, the batch hash, CNP3 group gain / mute / pause queries) are the
  tail of CIMS's file (`0x000C78CC`–`0x000C9C43`); NP3.cpp binds them with
  PON_REF.
- **NP3Group.cpp** `0x000D1290`–`0x000D1B60`: CNP3PresetData / CNP3SequenceData
  messages, then the CNP3Group vftable and messages (`0x0028E678`–`0x0028E7FB`).
- **NP3Instance.cpp** `0x000D1B61`–`0x000D223B`: the float 1e9 (`0x0028E7FC`,
  default max distance), the CNP3Instance vftable and its messages.
- **NP3MiscMan.cpp** `0x000D223C`–`0x000D2ABA`: CNP3SoundMode /
  CSingleton<CNP3MiscMan> / CNP3MiscMan vftables, messages, "SoundModes.bin".
- **NP3MixMan.cpp** `0x000D2ABB`–`0x000D3453` (past the range end 0x000D3000):
  CNP3MixManProgram vftable, messages, CSingleton<CNP3MixMan> / CNP3MixMan
  vftables, "common\Sound\MixManData". CNP3Preset's vftable (`0x0028EEAC`)
  starts the next unit; its code starts at `0x000D3454` (folded flag setters,
  then CNP3Preset()).

### CNP3 (observed)

- 0x430 bytes, a CSingleton (instance `0x002EA6D8`). Holds the WAD indices
  (sample / lipsync 0x4000 entries, preset / sequence / group), the "loaded" /
  "listed" bit sets per preset id, `CTrain<CNP3Preset>` (0x28A presets, keyed by
  the id's low halfword), the "graveyard" `CTrain<CNP3PresetData>` (data of
  released presets, newest first, 0x64), the sample (0x190, sorted by priority
  0..100 with one "head" per priority), preset and sequence (0xC8 each) instance
  chains, 7 global groups (gain, mute count, pause count), WAD versions, the
  language (11 = none) and batch file handles.
- Sound types: 0 sample, 1 preset, 2 sequence (CNP3Instance slot 24). Group
  categories map to the 7 global groups with one switch (`np3GlobalGroup`).
- `play` ignores the ids 0x6B2 (preset) / 0x2C3 (sequence), NIL, ids above
  16383, everything while the debug "file source" is 0, and everything before a
  language is set. Preset instances started while the game is paused get flag
  0x800 (hypothesis: they keep playing).
- Captures retry twice: after unloading up to 0x60 aged presets, then all
  (`unloadAgedPresets`, once per frame). Preset loads are retried 8 times and
  sample instance loads twice (`handle*Failed`).
- Callbacks (static, cdecl): `callbackNP3` routes sample events to the owning
  preset instance and preset events to the owning sequence instance;
  `callbackAudioMan` routes the audio manager's events 0..9 to sample instances.

### Template instances emitted here (observed)

- `CChain<unsigned short>` (links 0x0E bytes: NoisePilot3 packs to 2 bytes, as
  CNP3Group (0x22, gain at 0x0A) and CNP3Sequence (0x1A) show; NP3Chains.h has
  a packed `CChainLink<u16>` specialization), `CChain<CNP3ResourceManRequest>`,
  `CTrain<CNP3Preset>`, `CTrain<CNP3PresetData>`; bodies from ChainImpl.h and a
  local `np3Train` set copied from Heap.cpp's CTrain (getPredecessor here inlines
  getRightmost).
- Folded helpers whose kept copy is here: getLast `0x000CA66D`, isEmpty
  `0x000CA874`, CTrain rotateRight / rotateLeft `0x000CB5D4` / `0x000CB62C`,
  getPredecessor `0x000CD550`, insertNode `0x000CF706`, NP3New<CTrainLink>
  `0x000CD300` (defined for one instance, the others mapped in
  `config/symbols.d/NP3.tsv`). `0x000CF513` is a CChain<CNP3Preset> member not
  declared in Chain.h ("next free index", growing the chain): bound as a free
  `__thiscall` function rather than extending Chain.h.
- The vector deleting destructors of CNP3Sequence, CNP3Group, CAudioManFront,
  CNP3MiscMan, CNP3ResourceMan and the NP3New of the classes CNP3 creates are
  here too.

### Original slips (observed)

- `add*Instance`: on failure the element at `*outIndex` (the caller's value)
  is removed, not the new one.
- `setPitch`: the sample / sequence failure prints "CNP3::setGain():  Failed to
  set pitch!".
- `handlePresetsLoadingFailed`: the retry message names the last preset looked at.
- `CNP3MixMan::stopLevel(-1, fade, a3)` stops every level with `a3` as the fade.
- `CNP3SequenceData::operator=` copies all 32 id slots whatever the count.
- `CNP3Instance::setMinMaxDistance` raises the minimum to 0.01 and lowers it
  back to the given value (no clamp).
- `loadIndex` frees a single index object with `delete[]` semantics (flags 3).
- `shutdown` leaves the batch file handles at their old values.

### Harness notes

- /GL callees that keep ECX / EDX for their caller run with `execute=`
  (`muteGroup` 0x000C9BB4, CNP3PresetHeader() 0x000D12A4, getHasMusicFlag
  0x000D2B62).
- Arrays of objects in CNP3MixMan are kept as raw storage so the constructor
  can call MSVC's eh vector iterators as the original does.
- CNP3Instance is abstract (slot 24 pure): clang emits a trap for its deleting
  destructor, so slot 0 (0x000D2220) is written out as
  `scalarDeletingDestructor`. CNP3MixManProgram's destructor is inline (its
  deleting destructor 0x000D2E8A inlines it); the out-of-line copy 0x000D2B09 is
  a generated function. A PON_FUNC is weak and never inlined.
- A virtual call through a vptr that a stubbed constructor would have stored
  (CNP3Instance() calling the position's operator=) needs the real vftable
  poked, or the stub of the unknown target pops nothing and the reconstruction
  returns through a wrong stack slot.
- `dead=`: CChain<u16>::add's inlined setData() failure branch (two aligned
  halfwords always compare equal after the copy; clang folds the test) and a
  NULL re-test in CTrain::insertNode.
- The recursion of `getCapacity` into lazily filled memory never ends unless
  the test pokes a terminating link.
- The tail-jumping functions here (thunks 0x000CBDE0 / 0x000CBDE5, the
  out-of-line destructors) have known bodies, so the harness follows the jump
  for their `ret N`; no `stub_stack_bytes` rows were needed.
