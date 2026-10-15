## CAudioManFront and CAudioManConfig (`AudioManFront.cpp`), `0x000E9737`–`0x000EA6D8`

### Bounds and contents
- **observed** Starts with CAudioManConfig's constructor (vftable `0x00298BE8`)
  after the bank front end's unit, ends before the performance front end's first
  function `0x000EA6D9`. 53 functions: 51 PON_FUNCs plus the generated
  `~CSingleton<CAudioManFront>` (`0x000E98C7`) and CAudioManConfig's scalar
  deleting destructor (`0x000E99EA`). The linker also placed here
  NP3New<CAudioManBankFront> (`0x000E98EE`), CAudioManBankFront's vector
  deleting destructor (`0x000E999C`) and `CSingleton<CAudioManBankFront>::create`
  (`0x000E9AC8`).
- **observed** CAudioManFront (`0x208` bytes, vftable `0x00298C00`, singleton
  `0x0030ACA8`) owns the courier to the back end (+0x10), the update thread and
  four source file names of `0x60` chars; it forwards the game's requests to the
  bank and the performance and turns the back end's notifications (packet type 3,
  ids 0-10, `receivePackets`) into calls on them. Packet types: 0 system (0 frame
  done, 1 source file name), 1 bank, 2 performance, 3 notifications.

### Original slips (reproduced)
- **observed** The constructor and `shutdown` clear the first byte of `0x60`
  file names, `0x60` bytes apart (the name length used as the count): four are
  inside the object, the other writes land past its end.
- **observed** `setFilenameSource` checks the performance twice; the second check
  was evidently meant for the bank.
- **observed** `setup` tests `&config->m_sampleWad` (an array's address) for NULL.

### Reconstruction notes
- `procThreadUpdate` (`0x000EA2CE`) follows a jump table inside `receivePackets`
  (`0x000EA2A2`, parent `0x000EA00D`): the function database missed its start,
  hence `config/function_overrides.d/AudioManFront.tsv` and
  `config/not_functions.d/AudioManFront.tsv`.
- `NP3Delete<CAudioManBankFront / CAudioManPerformanceFront / CAudioManBack>` are
  one folded body (`0x000D8EED`), bound in `config/symbols.d/AudioManFront.tsv`.

### Status
- **complete** all 53 VALIDATED.
- Open: what `m_E0` (config +0xE0, 30.0, copied to the front end) controls.
