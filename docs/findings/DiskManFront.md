## NoisePilot3 disk manager front end (`DiskManFront.cpp`), `0x000F43CA`–`0x000F57EE`

- **observed** Bounds. No `__FILE__` string; the file follows CDiskManRequest's
  (its `.rdata` is the CDiskManRequest vftable `0x0029D308` only) and its own
  `.rdata` starts with the CDiskManFrontFile vftable (`0x0029D318`), then the
  `CDiskManFront::releaseFile/removeRequest` strings, the
  CSingleton<CDiskManFront> vftable (`0x0029D398`), the other CDiskManFront
  strings and the CDiskManFront vftable (`0x0029DC34`, up to `0x0029DE40`).
  The next file starts with the CDiskManRequestFront constructor `0x000F57EF`
  (vftable `0x0029DEA4` and its strings follow CDiskManFront's). The first
  function, `0x000F43CA`, is CDiskManFrontFile's inline `addRef` emitted out of
  line, placed with its first user. 35 functions, all VALIDATED
  (`src/NoisePilot3/unknown/DiskManFront.cpp`, 2 of them compiler-generated:
  `config/generated_functions.d/DiskManFront.tsv`).
- **observed** `CDiskManFront` (0x138 bytes, singleton at `0x002EB708`, created
  by `0x0002CD82` / NP3New `0x0002CC86` in game code, which also holds its
  vector deleting destructor `0x0002CD34`): set-up flag, disc-ready flag (`+0x08`,
  1 unless the back end reported an eject or a disc error), sort-by-priority
  flag, a CTicker (`+0x10`), wait start (`+0x20`), update thread id (`+0x24`),
  CCriticalSection (`+0x28`), CThread (`+0x4C`), CCourier (`+0x78`), next request
  id (`+0xBC`), `CChain<CDiskManRequestFront>` (`+0xC0`), file-size answer
  (`+0xF4`, -2 = none), `CChain<CDiskManFrontFile>` (`+0xF8`, 58 files), the
  game's disc callbacks (`+0x12C` eject, `+0x130` error) and the back end's
  throttle state (`+0x134`).
- **observed** Protocol with CDiskManBack (courier packets, type/id): front
  sends `1/0` read request (info word, id, offset, buffer, size), `1/2` capture
  file (handle + 0x60-byte name), `1/3` release file (handle), `2/0` file-size
  query (name), `0/0` heartbeat (every update while the disc is ready). The back
  end answers `3/0` file size, `3/1` read done (id, bytes), `3/2..3/5` disc
  ejected / returned / error / recovered (front calls the game callbacks with
  TRUE/FALSE/FALSE/TRUE), `3/6` throttle state. Type 2 is unknown to the front.
- **observed** `setup(courierSize, maxRequests, throttle, seq/rand/super slots,
  seq/rand/super slot KB, onDiscEject, onDiscError, sortByPriority)` (the game
  calls it from `0x001566C3` with 0x4800, 450, 64, 2, 8, 1, 96, 32, 128, ..., 0)
  checks the slot *sizes* (the message says "slots"), reuses the back end's
  "CDiskManBack::setup(): Throttle point is beyond max request count!" string,
  sets up the back end (version 0x6D), its courier paired with the back end's,
  the update thread (`procThreadUpdate`, priority 1, 1000 us) and the file
  chain, then runs one update and sleeps 2 ms.
- **observed** Blocking reads (no callback) set the request's flag bit 1, speed
  the update thread up to 1 ms (`CThread::m_period`; `update()` restores 16666 us
  after 1 s), run `update(TRUE)` themselves when called on the update thread and
  poll every millisecond until the state is 3 (done) or 4 (failed).
  `requestRead`'s 13th and `captureFileBatch`'s 2nd argument are never read
  (callers pass e.g. 1 and 0).
- **observed** `captureFile` reuses a file of the same name, else an unused
  slot, else a new link (`append` of a stack CDiskManFrontFile), else the least
  recently released file (after telling the back end to release it); its
  setup-failure message in that last branch says "CDiskManFront::getFileHandle()".
- **observed** Batch ("WAD") files: names are hashed (`0x000C9ABF`) and looked
  up in a table loaded as "WADHeader" (`0x0030B860`, `0x000C9B2E`); `0x000F596D`
  gives the batch file's name and the entry's offset. Names then pass through
  `0x00157013` (game path conversion).
- **observed** Folded code: CDiskManFrontFile's vftable slot 2 is
  CDiskManBackFile::operator== (`0x000F0919`); `CDiskManRequestFront::getFilename`
  `0x000F584B` is the same bytes as `sgVertexBuffer_Xbox` slot 2; CChain
  `getFirst` `0x00013833` and NP3Delete `0x000D8EED` serve every instance. This
  file holds `CSingleton<CSleeper>::destroy` (`0x000F4600`),
  `CSingleton<CDiskManBack>::destroy` (`0x000F461B`) and `CChain<T>::isFull` for
  both chains (`0x000F45B2`, `0x000F45D9`).
- **inferred** MSVC inlined `~CSingleton<CDiskManFront>` into `~CDiskManFront`
  but called it out of line (`0x000F44BB`) from its scalar deleting destructor:
  reconstructed as an inline `used` specialization plus a hand-written
  `scalarDeletingDestructor` (`0x000F44C6`) that calls the copy by address.
- **inferred** Calls on the embedded chains are virtual in the original (MSVC did
  not devirtualize); the reconstruction calls them through a reference so clang
  keeps them virtual. MSVC evaluated `request->getFilename()` before
  `files[i]` in `files[i]->setup(request->getFilename())`; the reconstruction
  hoists it into a local.
- **hypothesis** Names: `closeFile` (`0x000F454A`), `findRequest`,
  `notifyCaller`, `requestStateDone`, `addRef`, `shutdown`, the member names, the
  request states (`DiskManRequestFront.h`) and the batch helpers are descriptive.
- **declarations** `src/NoisePilot3/unknown/DiskManRequestFront.h` declares the
  next file's CDiskManRequestFront (0x34 bytes: state `+0x28`, heap copy of the
  file name `+0x2C`, bytes read `+0x30`) for this file's use; its code is not
  reconstructed.
- **harness** Fields of a stack-local request that is only passed by pointer to
  stubbed callees (`requestRead`, `requestReadBatch`: the CDiskManRequestFront
  built for `addRequest`) are not observable: a mutation `offset += batchOffset`
  -> `offset = batchOffset` passes. They were checked against the disassembly
  by hand. An attempt to make them observable by running `addRequest` with a
  fake vftable whose append slot is `CDiskManRequest::operator=` fails because
  that `ret 4` callee unbalances `addRequest`'s register pops.
- **test design** Waiting loops end through `out=` on the stubbed
  `CSleeper::sleep(1000)`: the pointer argument trick writes the request state
  (`0x40600128 = 1000 + 0x405FFD40`) or the file-size answer. Dead instructions
  `0x000F458A` / `0x000F4A63` (`or eax,-1` after `getFile()` already excluded
  0xFF) are excluded with `dead=`.
