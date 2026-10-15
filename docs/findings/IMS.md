## NoisePilot3 interactive music (`IMS.cpp`), `0x000C78CC`–`0x000C9CA9`

Sources `src/NoisePilot3/unknown/IMS.cpp` and `IMS.h` (no `__FILE__` string;
the file name follows the RTTI class CIMS, a hypothesis). 69 functions, all
VALIDATED. `NP3Views.h` now includes `IMS.h` instead of its CIMS view (NP3.cpp's
218 functions re-validated).

### Bounds (observed)

- `.rdata`: the unit starts with the two "CNP3MixMan::getGroupMixingGain()"
  messages (`0x00289B50`, after the level file's "HidePos" format), then the
  CIMS vftable (`0x00289BCC`, one slot) and the "CIMS::" messages up to
  "CIMS::update():  Invalid state %i!\n" (`0x0028A934`); NP3.cpp's
  CAudioManVector vftable (`0x0028A95C`) follows.
- Code: getIsPlaying `0x000C78CC` (the level file ends before it) to
  CNP3::getIsCategoryPaused `0x000C9C43`; NP3.cpp starts at `0x000C9CAA`. The
  jump tables of callbackNP3 (`0x000C895D`) and update (`0x000C994E`) are inside.
- Header inlines the linker kept here (they are used by later files too):
  CNP3MixMan::getGroupMixingGain, NP3New<CNP3Index / u8 / CNP3IndexEntry>,
  NP3Delete<CNP3Index>, the CNP3Index / CNP3IndexEntry vector deleting
  destructors, CAudioManConfig's two name setters, the folded "bit 1" flag
  setter, CNP3SampleInstance::getIsFailed, CNP3Preset::addRef / release /
  getIsLoaded, the batch directory hash (`0x000C9A65`, `0x000C9ABF`) and
  binary search (`0x000C9B2E`), CNP3's group gain / mute / pause queries.

### CIMS (observed)

- 0x350 bytes, base CHeapBase, instance pointer `0x0030AC38` (create / destroy /
  out-of-line getInstance; not a CSingleton). CNP3::setup creates it,
  CNP3::update calls update(dt), CNP3::shutdown destroys it; the RIM sound
  commands call start / stop / setup / getIsPlaying.
- setup(name, indexName, wadName, id) names four files: "<name>VersionV3.BIN"
  (the data version v), "<index>_<v>.IDX" (a CNP3Index: count, then sample
  offsets), "<wad>_<v>.WAD" (the WAD base name padded with '_' to 9
  characters; registered as CNP3 auxiliary source 1 with setFilenameSource(1,
  name, 4)) and "<name>_<v>.IMS" (size word, then the music data). Nothing is
  set up when the debug file source is 0 or 3; set up again with the same id it
  does nothing.
- update() runs a state machine until the state stays the same: 1-12 load the
  files (each request counted in `+0x34E`, each completed read in `+0x34C` by
  callbackDiskMan, whose context is the expected size), 12 fixes up the data's
  pointers in place, 14 marks it loaded, 15 "stopped" starts a requested style,
  16 waits for the instance, 17 plays. Any handler returning FALSE stops the
  music (stop(0)). The volume is updated every call.
- Music data (`IMS.h`): songs of 0x50 bytes (style `+0x20`, volume percent
  `+0x24`, loop segment `+0x28`, then count / pointer pairs of regular
  segments (0x18 bytes: sample, beginning, end, jumps), transitions, beginnings
  and ends (8 bytes)); jumps (0x10 bytes: style, target segment, transition).
  Song s owns the sample ids `0x90*s + {0.., 0x48.. beginnings, 0x60.. ends,
  0x78.. transitions}`; the id indexes the CNP3Index of WAD offsets.
- Playback: the first piece is played with CNP3::play on a sample instance
  (user1 0 regular / 3 beginning, user2 the sample id) that gets the offset
  (`+0x78`), the source 1 (`+0x7C`), flags 0x800 | 4, priority 100 and
  channel gains (1, 1, 1e-4, 1e-4, x, x) with x = 0.5 for Dolby Digital
  surround (`0x000E39C8`: XC_AUDIO_FLAGS low word 2 and bit 16), else 1e-4.
  Later pieces are captured (CNP3::captureSample(id, 1, offset, ...,
  callbackAudioMan, kind 0 regular / 1 end / 2 transition, id, &m_capture,
  &m_captureVoice)) and queued on the instance from callbackAudioMan.
  statePlaying chooses the next piece once nothing is queued: after a regular
  segment the next one (or the loop segment while the style's loop count is
  below its limit, `+0x29C`), a jump through a transition when another style is
  requested, the segment's end when the song ends (stop(-1)).
- Volume: global group 1 gain (1e-4 while muted) x music group (category 0x16)
  gain x its data gain (`+0x1A` while CNP3 `+0x36C` is 1, else `+0x16`) x the
  mix manager's group gain, then x (remaining / fade)^4 while fading (x87, the
  counts unsigned), x the song volume / 100 (x87: `fild` of the unsigned
  percentage times 0.01f, rounded once). stop(n > 0) fades over n updates;
  statePlaying stops the music when the counter reaches 0.

### Original slips (observed)

- start() stores the loop limit `m_maxLoops[style]` before checking the style:
  start(-1, ...) writes `m_maxLoops[-1]`, i.e. `m_loopCount[0x2B]`.
- playRegularSegment / playBeginning return TRUE when the sample instance was
  started but could not be set up (it is stopped and the handle cleared).
- The song argument of the play*() helpers is never used; findSong's result is
  ignored by statePlayingRegular.
- stateLoadedDataHeader keeps its load buffer when the read request fails
  (stateLoadedIndexHeader frees it).
- Messages: "udpateVolume" (twice), "stateLoadedHeader" in
  stateLoadedDataHeader, "Faild", and "Invalid current segment type %!" (no
  conversion character).
- The batch name hash (`0x000C9A65`) shifts each character by the low two bits
  of its address, so the hash depends on where the name copy lies (a 0x200-byte
  stack buffer in `0x000C9ABF`: in practice 4-aligned, i.e. the position).

### Harness notes

- Unicorn's `fld m32` / `fstp m32` keep a signalling NaN unchanged (checked
  directly: 0x7FA00000 stays 0x7FA00000; a real x87 gives 0x7FE00000), so a
  float copied through the x87 stack cannot be told from an SSE copy. The
  copies are written through the x87 (`imsFld`) anyway.
- The association of `t*t*t*t*gain` (x87, 53-bit) cannot be pinned down: no
  realistic fade value rounds differently (searched); the x87-vs-float
  mutation is caught.
- NP3New<CNP3Index / CNP3IndexEntry> call the array operator new through its
  thunk `0x000E408B` (`jmp 0x000E6242`), bound as NP3_ClassNewArray_000E408B.
- CNP3SampleInstance and CAudioManConfig come from their headers (the first
  local views were replaced in the naming pass; the view's `m_source` at +0x7C
  is the sample instance's audio source index); `CNP3MixMan::getGroupMixingGain`
  is a member declared in NP3MixMan.h; the debug settings are NP3.h's
  `g_np3DebugSettings_002EF594`, the speaker check AudioManUtility.cpp's
  `NP3_GetIsSurroundAC3_000E39C8`.
