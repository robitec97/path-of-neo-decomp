## Matrix\Shared\Streaming\SX3ResourceManager.cpp (`0x0014A138`–`0x0014FF4B`, `src/Matrix/Shared/Streaming/`)

- **observed** Bounds: the file follows DialogMan.cpp (`0x0014A137`); its .rdata
  runs from "unloadtriggers" / "loadtriggers" (after the DialogMan voice file
  names) through the suCriticalSection (`0x002AB028`), CChain<int> (`0x002AB034`)
  and SX3ResourceManager (`0x002AB728`) vftables to "RESMAN: [RELOAD]\n"
  (`0x002AB99B`); the nav strings that follow belong to the next file
  (`src/unknown/SX3NavStream.cpp`, `0x0014FF4C`). .data `0x002D86F4`–`0x002D8729`
  (a statically initialised CChain<int> and two one-shot flags), BSS from
  `0x0030FDE8` (g_resourceManager) and `0x0030FDEC` (a made-up memory-map entry).
- **observed** SX3ResourceManager is 0x140 bytes: two SU_LinkLists (levels,
  "StreamDataList"), counters (+0x24 streamed materials, +0x28 outstanding
  disk / sound requests, +0x2C heap of new resources, +0x30 disk priority 8),
  flags +0x38..+0x3D (+0x39 busy reloading in place, +0x3B reloading into a
  preloaded level, +0x3D sound allowed), lists of active regions / clusters /
  pending loads, the current level (+0x70) and the previous one (+0x74), nine
  resource lists (+0x78 "Clusters", materials, textures, actors, streamed files,
  four "streamfast" pointer lists) and a CChain<SX3NP3Resource> of sound banks
  (+0x108, ScriptObjects.cpp's instance), +0x13C an unload-in-progress state.
  The game's object is the derived SG_SX3ResourceManager (`0x0016AACE..`, other
  file; +0x140 a std::deque, +0x154 a critical section).
- **observed** Level data: a level ("SX3Level", 0x80 bytes = the header of the
  ".lvl_3" file + run-time fields) has a file table (0x10-byte {hash, offset,
  size} records, looked up by hash of names like "levels\<lvl>_<cluster>.clt_63",
  "animation\<name>.ach_40", "actors\<name>.dcs_11", "louie\<name>.lou",
  "particles\<name>.wad", ".3d2_63", ".mop_63", ".rmp_5"), a stream data file
  (".hdr_5": clusters of 0x74 bytes and regions of 0x54 bytes with load / unload
  trigger handles and cluster indices, fixed up in place) and a memory map
  (".mmp_<n>" / "mmpdebug": preallocated heap offsets per (type, hash)).
- **observed** Streaming: regions are loaded / unloaded by triggers of the level
  geometry (a trigger's +0x30 state: 0x200 off, 0x2000 fired, 0x4000000 fired by
  RIM, 0x20000000 one-shot); a region queues its clusters, which take a reference
  on their materials / textures / animations / actors and request their data
  through the platform manager (vftable slots 6, 7); a region is finished when
  every cluster's two outstanding counts (+0x64) are 0, then its sounds are loaded
  and its background zones marked loaded (zone flag 0x10000, wanted 0x200000).
  PreloadNextLevel reads a whole level in the background into pending loads
  ("preloadfile1".."7") that Load takes over while reloading.
- **observed** Folded code kept here: SU_LinkList Clear (`0x0014A9F7`) and
  DeleteNode (`0x0014AA73`) for elements without destructors, the "node of
  element" lookup (`0x0014A9DB`, used on two different lists), and the CChain<int>
  members that CChain<CDiskManCacheSlot*> shares (getLinkFast `0x0014AEF7`,
  shutdown `0x0014BBD5`, setup `0x0014C59A`). CChain<int> calls the folded
  isEmpty (`0x000CA874`) out of line in remove / find, inlines setData in add.
- **original quirk** FindPreloadedBlock scans m_count + 1 blocks of a type.
- **original quirk** UnLoadCluster with force does `flags &= 0x20` (keeps only the
  sound flag).
- **original quirk** Every "levels\..."/"animation\..." lookup prints a message
  only when the file table has the entry, then dereferences the entry anyway.
- **original quirk** SwitchLevel's in-place reload releases the current level and
  removes it from the list but never frees the 0x80-byte struct (Reset does).
- **original quirk** LoadLevel calls SXAlloc_GetHeap1C a second time and drops the
  result; Update ends with an empty walk over the active cluster list;
  "particles\%s_sw.wad" is formatted with an extra argument; Update / Load pass
  the strings "donthaveit" / "dontneedit" as LoadClusterSound's unused first
  argument; LoadActorVoices skips a file whose size is neither a multiple of 64
  nor of a dialog line (0x14).
- **reconstruction** CChain<int> uses ChainImpl.h where the bodies agree (a local
  NP3ChainInlineSetData<int> = 1); remove / find / findIndex are written out.
  SX3NP3Resource's constructor and destructor are inline (MSVC inlined them in
  LoadClusterSound); the out-of-line constructor is SX3NP3Resource_Construct
  (`0x0014A2B7`, ScriptObjects.cpp maps ??0 there). suCriticalSection and
  SX3ResourceLock have inline destructors with out-of-line copies (`0x0014A7BD`,
  `0x0014AAF6`); the deleting destructor `0x0014A7CD` and ~CChain<int> `0x0014C58F`
  are generated functions. Calls on the m_sounds member go through an opaque
  pointer (ResOpaque) so they stay virtual. CChain<int>::append is mapped by
  symbol (config/symbols.d) because PON_REF cannot name a virtual member.
- **harness** add()'s failure branch (`0x0014E9E4`–`0x0014EA0F`) is dead for an
  int payload (the value just stored is compared with itself) and excluded with
  `dead=`. A virtual call through a wrong vftable is hidden by the original's
  ebp frame but breaks the reconstruction's stack (seen as "esp after return"):
  poke real vftables. The 0x4F000100 `this` puts fields >= 0x100 at 0x4F000200+.
- **complete** 139 PON_FUNCs + 2 generated functions VALIDATED (all 141
  functions of the file).
