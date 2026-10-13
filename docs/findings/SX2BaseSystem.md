# SX2BaseSystem.cpp and SX2BroadPhaseBorder (`0x000FA7D2`–`0x000FB6F9`)

Sources: `src/Matrix/Shared/havok/SX2BaseSystem.cpp/.h` (`Z:\M3\Code\Matrix\Shared\havok\SX2BaseSystem.cpp`,
from its `__FILE__` string `0x0029EB0C`) and `SX2BroadPhaseBorder.cpp/.h`
(name after the class, hypothesis). See SX2ActorBody.md for the file-boundary
method (per-file Havok constants, exception funclets).

## SX2BaseSystem.cpp (`0x000FA7D2`–`0x000FAFA0`, 45 functions)

- **observed** `.rdata`: pi copy `0x0029EAF4`, hkBaseObject vftable, "UsedByHavok",
  the `__FILE__` string, the console / factory / stream vftables, "rb", "wb". The
  `.text` begins with hkBaseObject's deleting destructor (first needed here).
- **observed** `SX2BaseSystem_Init` (`0x000FAE92`, called by `0x0010A604`): points
  Havok's malloc/free hooks (`0x002E4704`/`0x002E4708`, through
  `0x0030BBDC`/`0x0030BBE0`) at `SX2Havok_Malloc` (tracked operator new on heap
  0, `__FILE__` line 0x2C, named "UsedByHavok") and `SX2Havok_Free`; once
  (`0x0030BBD8`): a pool memory manager (0x4340 bytes, line 0x50, installed by
  `0x00182C00`), the stream buffer factory, the console and SX2PhysicsError as
  the hkError singleton, then `0x00183610`. `SX2BaseSystem_Quit` (`0x000FA8DD`)
  undoes it.
- **observed** Havok header code compiled here: `hkSingleton<T>::replaceInstance`
  for hkError/hkConsole/hkStreambufFactory (`0x0037B1A4/A8/AC`), hkDefaultConsole
  (two hkOstreams on consoles 1 and 2), hkDefaultStreambufFactory (console =
  hkDebugConsoleStreamWriter printing through RIMTRACE "%s"; readers are
  hkStdioStreamReader, wrapped in a 4 KB buffered reader when slot 4 says
  false; writers hkStdioStreamWriter always behind a buffered writer),
  the stdio stream classes over CRT fopen/fread/fwrite/fseek/ftell/fflush/fclose.
- **observed** Folded: `0x000FAA37` (hkBool true) is hkDebugConsoleStreamWriter
  slot 1 and slots 4/7 of the reader, 4 of the writer; `0x000FADDF` (vptr =
  hkBaseObject's) is ~hkReferencedObject, ~hkDebugConsoleStreamWriter and
  ~hkDefaultStreambufFactory; `0x000FADB7` is also SX2PhysicsError's slot 0.
- **observed** CRT twins: `0x001FB52F` is fread and `0x001FB9AA` fwrite (Ghidra's
  FID called both "_fread"); `0x001FB424` is fopen (`_fsopen(name, mode, 0x40)`).

## SX2BroadPhaseBorder.cpp (`0x000FAFA1`–`0x000FB6F9`, 10 functions)

- **observed** SX2BroadPhaseBorder: hkReferencedObject + hkWorldDeletionListener
  (+8) + hkPhantomOverlapListener (+0xC), `+0x10` the SX2Physics manager (whose
  `+0x10` is the hkWorld). The constructor (called by `0x0010A558`) takes an
  extra reference, registers as world deletion listener and adds six flat
  hkAabbPhantoms on the faces of the broad phase's extent (world `+0x210`/`+0x220`).
- **observed** Overlap callback: a rigid body whose "loaded object" (slot 12)
  exists gets flag 0x80 and is removed through `SX2Physics 0x001043ED` (messages
  "%s loaded object fell out of the physical world." and, for handle -1,
  "Already deleted object ..."); an actor body is removed through `0x00104304`
  ("%s actor fell out of the physical world."); other bodies are reported
  ("Rigid body overlapping broad-phase border, probably a ragdoll body ...").
  A phantom with an actor (property 0x55C585) kills the actor (100000 damage
  through `0x000B65AB`, debug settings `+0xD4`/`+0x2C8` cleared around the call)
  when its `+0x94` > 1, no NIM script runs and debug `+0xB0` is clear; a phantom
  without actor on collision layer 9 or 11 prints "Spacewarp / Levitate region
  overlapping edge of world.".
- **observed** `0x000FB18E` destroys the phantom construction info (properties
  array, memory class 0x12); many other files call it (it is never inlined).

## Harness limitations met

- Memory a stubbed callee would see at call time is not compared, only final
  memory: removing `settings->m_0D4 = 0` before the damage call (it is restored
  after) passes. `deref=` covers only frame objects passed by pointer.
- Argument words of `0x00023ECD` (empty) and the dropped line number of the
  tracked operator new are unobservable (the callees read none).

## Status

All 55 functions VALIDATED; mutation checks fail except the two unobservable
cases above.
