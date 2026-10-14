# Matrix\Shared\AI\SX3Scheduler.cpp (`0x000A507E`–`0x000A5500`)

Source: `src/Matrix/Shared/AI/SX3Scheduler.cpp`, `SX3Scheduler.h`.
24 functions, all VALIDATED.

- **observed** `.rdata`: the path (`0x00288914`), "tasklist" and "AI_ScheduledEvent".
  These follow SX3NavMesh.cpp's last string. The dynamic initializers construct
  the task list `0x00303BA8` (`0x000A50C3`) and the scheduler `0x00303C50`
  (`0x000A5388`) right after the nav manager.
- **observed** `0x000A5501` and later have no AI data. They use the platform
  callbacks, ".dcs_%d", "rtlight" and shadows, so they belong to the next
  (rendering) file.
- **observed** A scheduled event ("AI_ScheduledEvent", 0x20 bytes) holds:
  - the kind byte
  - flags (2 bits)
  - two ints
  - a position
  - the actor
  - the level time to fire at (gamepointers `+0x6B0`)

  `Update` fires every due event at the list head: it calls the actor's brain
  method `0x0009A0E7(kind, m_04, &pos, m_08, 0)`, then deletes the event.
  `Cancel(actor, kind, m_04)` uses 0x37373737 as "any m_04".
- **observed** The task list is 40 slots of {id, function}, plus an int 100.
- **observed** The scheduler's list is an SU_LinkList<ScheduledEvent*> at `+8`.
  The instances shared with other files are used by address: NewNode `0x0016563B`,
  AddTailValue `0x000A90BE`, DeleteNode `0x0014AA73`, Clear `0x0014A9F7`,
  Remove `0x0012BEE9`. Two instances are emitted here: DeleteHead `0x000A51CA`
  and InsertAfter `0x000A5328`.
- **Original quirk:** `Insert` links a new event after the first later event,
  not before it, so the list is not strictly in time order. `Update` stops at
  the first event not yet due.
- **Mutation checks:** the time comparisons and the "any m_04" test fail as
  expected. The flags mask (`& 0xFC` on a byte just cleared) is an equivalent
  mutant.
