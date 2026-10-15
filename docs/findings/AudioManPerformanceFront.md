## CAudioManPerformanceFront (`AudioManPerformanceFront.cpp`), `0x000EA6D9`–`0x000EB7AA`

### Bounds and contents
- **observed** Starts with the out-of-line copy of the inline
  `CAudioManPlayStateFront::getIsPlaying()` (`0x000EA6D9`) after CAudioManFront's
  unit, ends before CAudioManPlayStateFront's first function `0x000EB7AB`. 44
  functions: 42 PON_FUNCs plus the generated `~CAudioManPlayStateThief`
  (`0x000EA710`) and `~CSingleton<CAudioManPerformanceFront>` (`0x000EAB0C`).
- **observed** CAudioManPerformanceFront (`0xF4` bytes, vftable `0x00299F60`,
  singleton `0x0030ACDC`): the play states (CChain<CAudioManPlayStateFront>),
  the thieves (CChain<CAudioManPlayStateThief>, `0x14`-byte records, vftable
  slot 0 `0x000EAB33`), the listener (position, up, front and the
  world-to-listener matrix: inverse translation times the transposed rotation
  with rows up x front, up, front) and the listener space gains. Its NP3New,
  vector deleting destructor and `CSingleton::create` are in the bank's unit.
- **observed** Performance commands to the back end (type 2): 7 deactivate
  reverb, 8 activate reverb, 9 reverb type, 10 reverb wetness (hundredths of a
  dB, -8000..0; the back end's receivePackets messages "Failed to deactivate /
  activate reverb!", "...set reverb type!", "...set reverb wetness!"), 11
  listener, 12 headphones; ids 0-6 are sent by the play states. The methods
  (`0x000EAFF9`, `0x000EB039`, `0x000EB077`, `0x000EB0B8`) and the flag +0x08
  (`m_reverbActive`) are named accordingly (first named pauseAll / resumeAll /
  sendPerformanceCommand9 / setGain / m_paused).
- **observed** `rob()` takes a voice for a non-queueable wave from another play
  state: among those not being stopped with the same channel count and voice
  kind, the one with the lowest voice priority below `maxPriority` is stopped and
  remembered with the callback (a thief); when the robbed play state is removed
  the first matching thief is told (event 9) and removed. A failed play is
  retried once after `unloadAgedWaves`.
- **observed** `getListenerSpaceGain`: the space gain of the direction's sector
  or, between sectors, a linear interpolation of the edge gains (x87). `setup`
  requires the gain count to divide 360 and reports (but keeps) gains outside
  0.0001..1.
- **observed** Messages of `rob`, `enqueue` and `play` spell the class
  "CAudioManPerfromanceFront".

### Reconstruction notes
- Float-to-integer conversions are MSVC's `__ftol2` (64-bit truncation, low half
  used): written `(s32)(s64)x`, which also gives the original's result for NaN.
- `getListenerSpaceGain`: `dead=0x000EABE9-0x000EABEE` and
  `0x000EABFB-0x000EAC00`: the unsigned-conversion fix-ups (add 2^32 when the
  value converts as negative) cannot run, since the sector size is at most 360
  and the offset is smaller.

### Status
- **complete** all 44 VALIDATED.
- Resolved: performance command 9 sets the reverb type.
