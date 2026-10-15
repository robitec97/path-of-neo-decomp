## CAudioManWaveFront (`AudioManWaveFront.cpp`), `0x000ED3FC`–`0x000ED8A7`

### Bounds and contents
- **observed** Between CAudioManVoiceFront's unit and Courier.cpp (`0x000ED8A8`).
  16 functions: 15 PON_FUNCs plus the generated scalar deleting destructor
  `0x000ED88C`. The unit starts with CAudioManWaveFrontCallback's `operator=`
  (`0x000ED3FC`) and `operator==` (`0x000ED41F`).
- **observed** CAudioManWaveFrontCallback (`0x10` bytes, no vftable: wave id,
  callback, two user words) is a load notification the bank keeps per wave; its
  constructor is the folded "zero four words" body `0x000E694E` (bank unit), its
  destructor the folded empty function `0x00023ECD`.
- **observed** CAudioManWaveFront (`0x24` bytes, base CAudioManWave, vftable
  `0x0029A9A0`, 7 slots) mirrors a back-end wave: it asks the back end to load
  it while it has users (bank command 0: handle, sample, file, offset, flags) and
  to unload it when it has none (bank command 1: back-end handle), and keeps the
  back-end handle and channel count (`m_channels`, +0x20, 16 bits) reported on
  load. `update()` runs the state handlers until the state settles (a failure
  moves it to the failed state, a second one purges it); `shutdown()` unloads
  and polls `update()` once per 60 Hz frame until idle.

### Harness notes
- The sample and file halfwords travel in full argument words; the harness
  compares only their low halves (`argmask=...:0xFFFF`).

### Status
- **complete** all 16 VALIDATED.
- Names: class and "::operator=()", "::setup()", "::unload()", "::update()" from
  messages; the other methods, states and members descriptive.
