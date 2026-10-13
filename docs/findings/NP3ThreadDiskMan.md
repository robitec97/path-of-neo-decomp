## NoisePilot3 support classes and small disk-manager files, `0x000F0243`–`0x000F0817`, `0x000F3CB5`–`0x000F43C9`

Files of the range that follows Heap.cpp (see also DiskManBack.md,
DiskManCache.md, DiskManFront.md). None has a `__FILE__` string: each is
named after its class and lives in `src/NoisePilot3/unknown/`. Their bounds
come from `.rdata`, where every translation unit's vftables and strings follow
the previous unit's (vftable first, then its strings). All functions are
VALIDATED except `CThread::threadProc` (see the harness note).

### HeapBase.cpp `0x000F0243`–`0x000F030E` (7 functions)
- **observed** `CHeapBase` (4 bytes, vftable `0x0029B84C`) is the base of every
  NoisePilot3 class: its class-level `operator new`/`delete` use CHeap
  (`capture`/`release`) when `CHeap::s_heap` exists and is set up, else the
  global operators; failures print "CHeapBase::operator new():  Out of memory
  in Heap!" / "...delete():  Heap is corrupted!". `operator new[]`/`delete[]`
  are tail calls to them. Its data (vftable + two strings) directly follows
  Heap.cpp's strings, so it is its own file.
- **observed** `~CHeapBase` is out of line (`0x000F024C`, called by every
  derived destructor) but inlined into its own scalar deleting destructor
  `0x000F02F2`; the reconstruction defines it `inline used` and validates both
  as generated functions.

### CriticalSection.cpp `0x000F030F`–`0x000F03B9` (7)
- **observed** `CCriticalSection` (0x24 bytes, vftable `0x0029B8BC`): set-up
  flag + `RTL_CRITICAL_SECTION`. `setup` initialises once, `enter`/`leave`
  refuse (with a message) when not set up, `shutdown` and the destructor only
  clear the flag (no kernel call).

### Sleeper.cpp `0x000F03BA`–`0x000F0429` (5)
- **observed** `CSleeper` (a CSingleton, instance `0x002EB6A4`, created by game
  code `0x0002BEFB`): `sleep(us)` = `Sleep(max(us / 1000, 1))` unless 0. Every
  NoisePilot3 wait loop sleeps 16666 us (one 60 Hz frame) through it. No
  strings: the boundary with CThread's file comes from the vftable order
  (`0x0029B93C`/`0x0029B944` before CThread's `0x0029B94C`).

### Thread.cpp `0x000F042A`–`0x000F061F` (5 + threadProc)
- **observed** `CThread` (0x2C bytes): `setup(proc, context, priority,
  periodUs)` creates an auto-reset event and a thread (`CreateThread`,
  `SetThreadPriority`); the thread waits until the object is set up, then
  calls `proc(context, 1)`, and after every wait on the event (or the period)
  `proc(context, 2)` until the quit flag is set, then `proc(context, 3)`, sets
  the finished flag and `ExitThread(0)`. `shutdown` sets quit, signals the
  event and sleeps until the thread finished.
- **harness** `CThread::threadProc` (`0x000F04C4`) ends with
  `call ExitThread; pop edi; pop esi` and no `ret`: the next function
  (`~CThread`, `0x000F052C`) follows. The harness's stub of ExitThread returns,
  so the original runs on into `~CThread`; no reconstruction can match that.
  The body is reconstructed (bound to its address with PON_REF, it is the
  start routine `setup` passes) but not validated. Needed: a way to declare a
  callee as never returning (end the run when it is called).

### Ticker.cpp `0x000F0620`–`0x000F0696` (5)
- **observed** `CTicker` (0x10 bytes) has the layout and code of the game's
  CSX3Ticker: its `update()` is CSX3Ticker::update (`0x000495C8`, folded). The
  global `0x0030ACE4` (NoisePilot3's clock, read through `getTime()`) is never
  constructed: zero-initialised .bss, its vptr stays 0, which works because
  `getTime()` only touches data members.

### Utility.cpp `0x000F0697`–`0x000F0817` (5)
- **observed** MT19937 (reference constants) with state at `0x0030ACF8`, index
  `0x002D5958` (625 = never seeded: seeds itself from the NoisePilot3 clock),
  a random range `lo..hi`, a memcpy wrapper (used by CCourier and the disk
  manager) and a radians-to-degrees scale whose product stays on the x87 stack
  (float factor 57.2957763671875).

### DiskManRequestBack.cpp `0x000F3CB5`–`0x000F3D52` (5)
- **observed** `CDiskManRequestBack` (0x40 bytes, vftable `0x0029D01C`) adds
  to CDiskManRequest the back end's state (see DiskManBack.md), bytes done,
  the front end's request id (-1 for back-end requests), the locked cache
  slot and the fetched piece. Its vftable adds `operator=` (slot 3) and
  `operator==` (slot 4, `CDiskManRequest::operator== == 1`). Its .rdata is the
  vftable only, right after CDiskManCache's strings and before CDiskManFile's
  vftable.

### DiskManFile.cpp `0x000F3D53`–`0x000F42FA` (14)
- **observed** `CDiskManFile` (0x6C bytes, vftable `0x0029D034`): set-up flags
  (bit 0 set up, 1 read, 2 create, 3 always), an XAPI file handle and a
  0x60-byte name ('/' converted to '\'). `open`, `seek`, `getSize`,
  `getCurrentPosition` and `read` retry every 100 us until the call succeeds
  (except "file not found"-type errors in `open`), report the first failure
  through the disc-error callback `0x0030B6C8` (and the recovery afterwards).
  The callbacks (`0x0030B6C4` eject, `0x0030B6C8` error) are installed by
  CDiskManBack::setup. `read` with `exact` rewinds and fails on a short read.
  `0x0030B6CC`, when set, makes `read` skip one ReadFile and take its failure
  path (hypothesis: a debug switch; nothing in these files sets it).
- **observed** The flag setters `0x000C99F1`, `0x000E3EBC`, `0x000D3454` are
  identical code folded with other classes' setters (other files' ranges).

### DiskManRequest.cpp `0x000F42FB`–`0x000F43C9` (5)
- **observed** `CDiskManRequest` (0x28 bytes, vftable `0x0029D308`): flags
  (bit 0 cancelled, bit 1 blocking), id (`operator==` compares it), the info
  word (cache type, memory type, priority, file slot 0xFF = none), offset,
  buffer, size, completion callback `(bytesRead, context, userData)` and its
  two words. Its setters were emitted with CDiskManBack's code
  (`0x000F0818`–`0x000F0892`). Its .rdata is the vftable only; CDiskManFront's
  file (CDiskManFrontFile vftable `0x0029D318`) follows, so the next file starts
  at `0x000F43CA`.

### Shared declarations
- `Courier.h` declares CCourier (Courier.cpp, `0x000ED8A8`–`0x000EE28D`, not
  reconstructed): methods bound with PON_REF in the header, constructor and
  destructor in config/symbols.d/DiskManBack.tsv. Packet command types and the
  disk manager's use of them are in DiskManBack.md.
- `Singleton.h` (CSingleton<T>) gained a `scalarDeletingDestructor` member,
  used for instances whose destructor MSVC inlined into the derived class but
  called out of line from the scalar deleting destructor.
- `Chain.h` (shared with Heap.cpp) gained `CChain::isFull()` (declaration only,
  additive; Heap.cpp re-validated).

## Update (coordinator, 2026-10-13)

- `CThread::threadProc` (`0x000F04C4`) is now a `PON_FUNC` and VALIDATED: `ExitThread` is in
  `config/noreturn.tsv`; the test drives both loops through stubs (`out=` on the sleep and wait
  stubs writes `m_isSetup` / `m_quit`).
