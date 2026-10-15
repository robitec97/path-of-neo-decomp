## SG\SG_SX3ResourceManager.cpp (`0x0016A9E0`–`0x0016C6A5`, `src/SG/SG_SX3ResourceManager.cpp`, `.h`)

- **observed** Bounds: follows the render surfaces (`0x0016A9DF`); .rdata from "BGTextures" /
  "%s_%s.clt_%d" (`0x002ADF94`) through the SG_SX3ResourceManager vftable (`0x002AE174`)
  to "RESMAN: storing writeback %x for %x\n" (`0x002AE1C8`); .data `0x002E1918` (asynchronous
  texture reads on) and `0x002E1920` (actor chunk handlers "SX3ACTOR" / "_HEADER_" / "PATCHOBJ");
  BSS `0x0033EBE0`–`0x00340F98`. SG_SXBackground.cpp follows at `0x0016C6A6`.
- **observed** The game's manager is a static SG_SX3ResourceManager at `0x0033EC00` (dynamic
  initialiser `0x0021A09C`, 0x198 bytes): the SX3ResourceManager base, a std::deque of 0x8C-byte
  load requests (+0x140), a critical section for the queue and the platform object table (+0x154),
  a quit flag (+0x170), the worker thread (+0x174), a critical section and flag (`0x0033EBEC`) for the
  loading screen (+0x178) and the loading screen thread (+0x194). Its vftable replaces slots 0/1
  (FindActor / AddActor under the lock), 6/7 (cluster geometry / materials), 9 (load an actor, with
  "writebacks": addresses the actor data is stored to when it arrives), 10, and adds the deleting
  destructor (slot 12).
- **observed** Requests: 0 cluster geometry (the cluster's block of the level file, read in place,
  then the background loader `0x0016E162` and the group / sector linking), 1 cluster materials
  ("MaterialBlock" copied into 0xE4-byte "SX3LayerMaterial"s) and textures ("BGTextures", made into
  sgTextures by the disk callback `0x0016AEA9`), 2 actor (".dcs" header + model chunks, then the
  "<name>x" material library), 3 clear bit 0 of `0x002EED30`. While `0x0033EBE0` is clear the
  request runs at once on the caller's thread. A request counts on the cluster (+0x66) and on the
  manager (+0x28); texture reads count on +0x64.
- **observed** The platform object table (0x200 × {key, object, size, type} at `0x0033ED98`) keeps
  what was loaded per actor data / cluster / cluster + 1; type 0 is freed with the platform free
  callback, type 1 is physical memory whose write-combining is undone.
- **original bug** The constructor sets the loading screen thread's priority on the start routine's
  address (`SetThreadPriority(0x0016AFF7, 1)`) instead of the returned handle.
- **original quirk** WorkerThread_LoadClusterGeometry formats the cluster name with `sprintf(buf,
  name)` (the name is the format); SetupClusterGeometry calls `strstr("LOB_Pillar_Bottom", name)`
  and ignores the result; without a level, an actor file is opened twice (mode 5, then 0x45) and only
  the second result is used; LoadLevelFileMaterialLibrary frees a NULL block (`SXAlloc_Free(0, 0)`)
  when the allocation fails.
- **observed** Local sfFileDataBlocks are never destroyed at normal exit (their inline destructor
  only restores the base vptr); only the unwind funclets call the out-of-line `~sfFileBase`
  (`0x000A8DAC`). The reconstruction makes `~sfFileBase` inline in this file, as SF_File_SXSystem.cpp does.
- **reconstruction** The vftable slots are non-virtual members with their own names (the vftable is
  the original's); the destructor (`0x0016C0DD`) and the deleting destructor are written out because
  MSVC called SX3ResourceManager's implicit destructor out of line (`0x0016C00B`, written as
  `SX3ResourceManager_DestroyMembers`, explicit member destructor calls). The deque is mirrored as
  SGRequestDeque (its _Tidy is SX3ResourceManager.cpp's `0x0014C356`). `SleepEx` (`0x0017C079`) is
  added to config/symbols.d. config/noreturn.d: both thread loops (they end in ExitThread) and
  deque _Xlen (_Growmap uses EAX after the call). config/function_overrides.d splits the worker
  thread start routine `0x0016C20C` from `0x0016C1DE`.
- **harness** Tests that construct an `suCriticalSection` run its constructor with `shallow=` (the
  stub would leave the section pointer the destructor passes to RtlLeaveCriticalSection stale);
  sfFile_Xbox's constructor likewise, so the virtual Open goes through the real vftable.
- **complete** 50 functions VALIDATED.
