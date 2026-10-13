## NoisePilot3 disk manager back end (`DiskManBack.cpp`), `0x000F0818`–`0x000F2E04`

- **observed** Bounds. No `__FILE__` string; the file is named after its
  class (`src/NoisePilot3/unknown/DiskManBack.cpp`). In `.rdata` its data
  starts right after CTicker's vftable: the CDiskManBackFile vftable
  (`0x0029BA04`), CDiskManBack strings, the CSingleton<CDiskManBack> vftable
  (`0x0029BBBC`), CDiskManBackFile/CDiskManBack strings, the
  CChain<CDiskManCacheSlot*> vftable (`0x0029C05C`), more strings, the
  CDiskManBack vftable (`0x0029C1F0`) and the setup strings up to `0x0029C658`;
  CDiskManCacheSlot's vftable (DiskManCache.cpp) follows. The code starts at
  `0x000F0818` (after Utility.cpp's `NP3_RadToDeg`) with four CDiskManRequest
  setters and ends with `CDiskManBack::setup` (`0x000F2BBF`); `0x000F2E05`
  starts CDiskManCache's file. 76 functions, all VALIDATED.
- **observed** Besides CDiskManBack and CDiskManBackFile, the range holds code
  the linker placed with the first object that used it: CDiskManRequest's
  inline setters (`0x000F0818`–`0x000F0892`, called by the request
  constructors in later files), CDiskManBackFile::addRef, two idle-flag
  helpers, CSingleton<CDiskManBack> (ctor, dtor, scalar deleting dtor),
  CSingleton<CDiskManCache>::create/destroy, NP3New<CDiskManCache>, the
  CDiskManCache vector deleting destructor, `CChain<CDiskManRequestBack>::isFull`,
  NP3Delete for link arrays (`0x000F0F5A`, also used for Heap.cpp's
  CTrainLink<CHeapRecord>) and most of `CChain<CDiskManCacheSlot*>` (20
  functions, `0x000F18BD`–`0x000F2AC2`), whose slot 6 `append` (`0x000F18C8`)
  is the one copy shared by every CChain vftable.
- **observed** `CDiskManBack` (0x20C8 bytes, a CSingleton, instance
  `0x0030ACCC`, created by game code `0x000D92ED`): set-up flag, idle flag
  (no packet for 200 ms), time of the last "ready" pass, suspend count, time
  of the last packet, disk thread id, a CCriticalSection (`+0x1C`) guarding
  the request list, a CCourier (`+0x40`, partner: the front end's courier at
  CDiskManFront `+0x78`), 62 CDiskManBackFile slots (`+0x84`, 0x84 bytes each),
  the next request id (wraps at -2), the request list
  `CChain<CDiskManRequestBack>` (`+0x2080`), and flags: cache-only fetches,
  "a fetch read the disk", throttle point and throttled state.
- **observed** File slots: handles 0..57 belong to the front end (opened by
  `captureFileFromFront` on its command, closed by `releaseFileFromFront`),
  58..61 to the back end's own `requestRead` (`getFileHandle`: the slot with
  the file open, else a free one, else the least recently released one, whose
  cached data is unbound). `CDiskManBackFile::m_link` (`+0x80`) links the same
  file open in both ranges; the cache treats both handles as one file.
- **observed** Packets. Front -> back: type 1 (request) ids 0 read (5 words:
  info, front id, offset, buffer, size), 1 cancel, 2 capture file (handle +
  0x60-byte name), 3 release file; type 2 id 0 file size (name). Type 0 id 0
  is ignored; type 3 (notifications) is rejected. Back -> front: type 3 ids 0
  file size, 1 request done (front id, bytes), 2/3 disc ejected/returned, 4/5
  disc error/recovered, 6 throttle state.
- **observed** Requests (`CDiskManRequestBack`) run a state machine
  (`update(request, state, orBeyond)`, `0x000F20ED`, whose messages say
  "CDiskManBack::update()"): 1 ready (file check), 2 processing (cache fetch;
  `CDiskManCache::fetch` with the type from the info byte), 3 fetched, 4
  copying (memcpy into the caller's buffer), 5 copied (advance; complete -> 6,
  else 2), 6/7 done/failed (callback or notification unless a blocking
  requester waits), 0 removed. `addRequest` keeps the list sorted: higher
  priority first; within a priority, requests of one file stay together and
  ready ones of the same file stay in offset order.
- **observed** `update()` (one tick of the disk thread): receive packets; if
  not suspended, run the passes UPDATE_FINISHED (cache only), UPDATE_READY
  (every 33 ms, cache only; counter `0x0030B6BC`), UPDATE_FETCH (disk reads
  allowed, stops at the first request that read the disk or still needs data)
  and, after a disk read, UPDATE_CACHED (requests whose data is in the newest
  slots); then notify the front end when the list crosses the throttle point
  and send. A blocking `requestRead` on the disk thread calls `update()` itself
  while it waits.
- **observed** `setup(version, courierSize, maxRequests, throttle, seq/rand/super
  slots, seq/rand/super slot KB)` checks the protocol version 0x6D (front and
  back are built separately: "Please get latest Z:\M3\Code\NoisePilot3\!"),
  prints the configuration ("DISKMAN for XBOX (RELEASE)") and installs the
  disc callbacks into CDiskManFile. `onDiscError` holds the game's streaming
  (`SX2Game_HoldStreaming`) instead of notifying when `0x0030B6B8` is set
  (CAudioManFront::setup sets it).
- **observed** Inlining differs per template instance: in
  `CChain<CDiskManCacheSlot*>::remove`/`find` MSVC inlined `isEmpty()` (the
  CHeapRecord instance calls it), so the reconstruction tests the count there.
  `add`'s "copy did not compare equal" branch cannot run for a 4-byte pointer
  (`dead=`); `removeRequest` re-evaluates `getFile()` with an unreachable
  `or ecx, -1` (`dead=`).
- **observed** MSVC 7.1 shapes reproduced by hand: the member array of 62
  CDiskManBackFiles is built/destroyed through the eh vector iterators at its
  place in the member order (`CDiskManBackFileArray`, inline ctor/dtor);
  `~CSingleton<CDiskManBack>` is inlined into `~CDiskManBack` but called out of
  line by its scalar deleting destructor (inline `used` specialization +
  hand-written `scalarDeletingDestructor` calling `0x000F0C2A` through a
  `__thiscall` alias); MSVC calls the request list's virtual members
  (`operator[]`, `add`, `remove`) and the local request's `operator=` through
  the vftable, so the reconstruction uses pointers (clang would bind them
  statically) and the tests run the real request constructors.
- **inferred** `CDiskManRequest`'s info word (`+0x0C`: cache type, memory type,
  priority, file) travels as one u32 in the courier packets, which is why the
  setters rebuild the whole word.
- **hypothesis** The names of the state handlers other than
  requestStateReady/requestStateProcessing, of the idle flag, the packet ids,
  `g_np3AudioStreaming_0030B6B8` and `g_diskManReadyPasses_0030B6BC` are
  descriptive.
- **harness** RimTrace calls whose argument is cleaned up after an unrelated
  instruction make the harness compare one more stack word (a saved register)
  in `onDiscError`: `argmask=0x00117227:1:0`. Random-choice correlation: two
  `out=` lists of one call drawn with the same RNG state pick correlated
  entries when their lengths have the same bit length; `receivePackets`' id
  list has 8 entries so that every type/id combination comes up.
