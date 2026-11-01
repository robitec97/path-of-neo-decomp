# Havok base library (hkbase), 0x001828B0-0x00185720

Reconstructed by Havok part 1 (src/havok/hkbase/). Library code, validated like
the game code. Class names: RTTI (hkMemory, hkSerializable, hkError,
hkConsole, hkStreamWriter/Reader, hkSeekableStreamReader, hkStdio*, hkDefault*),
Havok's own strings (".\error\hkError.cpp", the hkClass reflection names
"hkClass", "name", "parent", "cinfoFunctions", "declaredMembers", ...,
the hkClass type names "hkString", "hkArray", ...) or the game's existing
declarations (hkPoolMemory, hkBufferedStreamReader/Writer, hkOstream);
everything else is a descriptive hypothesis.

## Files (link order)

| Range | File | Contents |
|---|---|---|
| 0x001828B0-0x00182BBB | hkSerializable.cpp | hkSerializable slots 1-3; the name registry singleton (hash map object -> name) |
| 0x00182BC0-0x00182CEF | hkMemory.cpp | system malloc/free hooks (`_aligned_malloc/_aligned_free`), hkMemory::replaceInstance, the stack allocator (slots 9/10) |
| 0x00182D00 | error/hkError.cpp | the fatal error report (`__FILE__` .\error\hkError.cpp, line 27) |
| 0x00182D70-0x001834F0 | hkPoolMemory.cpp | the pool memory manager (17 free lists, 0x2000-byte system blocks) |
| 0x00183510-0x00184285 | hkBaseSystem.cpp | init/quit, the singleton list, the banner, the default error handler (vftable 0x002B055C) and its two small maps |
| 0x00184290-0x00184585 | hkOstream.cpp | hkOstream |
| 0x00184590-0x00184D1D | hkStreams.cpp | hkStreamWriter::seek / hkStreamReader::skip defaults, hkBufferedStreamReader / Writer |
| 0x00184D20-0x00184DFC | hkArray.cpp | hkArray storage reallocation (cdecl, element size argument) |
| 0x00184E00-0x00185124 | hkPointerMap.cpp | the pointer hash map (open addressing, hash `(key >> 4) * 0x9E3779B1`) |
| 0x00185130-0x00185309 | hkString.cpp | string/memory helpers (some jmp thunks to the CRT), the shared string representation's free |
| 0x00185310-0x00185536, 0x00185660-0x00185720 | hkClass.cpp | hkClass (reflection), its construction-info functions |
| 0x00185570-0x00185655 | hkStackTracer.cpp | EBP-chain stack traces for fatal errors |

## Observed

- The singleton list (head 0x0037B1B8; nodes {create, next, &instance}):
  initSingletons creates in list order; a creation function that returns
  NULL is unlinked and retried after the others (dependencies). The nodes are
  linked in by static initializers (0x0021xxxx, the initializer agent).
- The memory manager slots: 0/1 allocate/deallocate with a 16-byte header
  {0x02345656, size, class} (0xDEADBEEF after free), 2/3 the aligned
  variants (header also holds the offset to the chunk), 4/5 chunks, 6
  printStatistics ("Statistics are disabled, please enable them in
  hkbase/config/hkConfigMemoryStats.h"), 7 calculateStatistics, 8 the
  destructor, 9/10 a stack allocator (chunks of at least 0x1000 bytes, the
  previous state saved in the chunk's first 16 bytes).
- The pool's free-list index function is inline; its fall-through for sizes
  above 0x2000 writes to address 0 (HK_ASSERT style) and is dead in the
  constructor (dead= ranges with the proof in the test comment).
- Several classes are laid out like hkReferencedObject but their
  constructors set no reference count (hkOstream; the collision agents in
  hkcollide): declared on hkBaseObject with an explicit size word.
- Ghidra missed every slot reached only through a vftable (pool slots 0-3,
  5-7; buffered reader slots 1, 4-9; writer slots 1, 3; error handler slots
  4, 5, 13, 14; hkClass slots 1, 3, 5; base system quit / hook creation):
  config/function_overrides.d/{hkPoolMemory,hkStreams,hkBaseSystem,hkClass}.tsv.
- Identical bodies folded: the error handler's slots 1/2 (fatal message),
  6/7/8 (disable at a position) and 9/10/11 (enable); the empty destructor
  0x001835D0 (vptr = hkBaseObject's vftable) serves every class whose
  destructor is empty (bound by name in config/symbols.d).
- 0x001835E0 (an hkArray<12-byte> destructor) and 0x001828C0 / 0x001828D0 are
  referenced only by exception-unwind funclets (0x00216xxx-0x00218xxx): not
  needed (the port has no exceptions); not reconstructed.

## Not Havok

0x00182535 (an SEH finally block of XAPI code), 0x00182660 (`bsf eax, ecx`)
and 0x0018288C-0x001828AA (kernel import jump thunks ExQueryNonVolatileSetting,
XcSHAUpdate/Init/Final, XcHMAC, DbgPrint) are XAPI (the range 0x00182000
boundary of tools/platform_surface.py is approximate). The port replaces them
with the XAPI layer.

## Port notes

- hkStackTracer::getStackTrace reads EBP/ESP (inline asm); the port variant
  returns no frames.
- The fatal error path writes to address 0; the port variant traps
  (`__builtin_trap`).
- `rdtsc` (monitor timers, hkcollide) uses `__builtin_ia32_rdtsc` (the port
  maps it to the host clock).
