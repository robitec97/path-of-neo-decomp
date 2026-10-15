## CCourier (`Courier.cpp`), `0x000ED8A8`–`0x000EE28D`

- **observed** Bounds: the CCourier constructor (`0x000ED8A8`, stores vftable
  `0x0029AB18`) follows CAudioManWaveFront's file; its `.rdata` (vftable, then
  the messages from `0x0029AB20` "CCourier::enqueuePacketEnd()..." to
  `0x0029AF60` "...enqueuePacketDataF32()...") ends right before CHeap's vftable
  `0x0029AFA8`, and its code ends with `enqueuePacketDataF32` (`0x000EE263`)
  before Heap.cpp's comparators (`0x000EE28E`). 24 functions.
- **observed** Two rings of `bufferSize` bytes (at most `0xFF7F`: message lengths
  are 16 bits and each allocation is `bufferSize + 0x80`), each 64-byte aligned
  plus 64 inside its allocation, with the courier's address stored in the first
  word of the 64 bytes before the ring. Packet header word: bits 0-9 data size
  (`0x3FF` max), 10-13 command id (15 max), 14-15 command type (3 max), 16-31
  the length of the message the packet starts (set by `sendMessage`).
- **observed** Sending: `enqueuePacketBegin` writes a header at the write
  position (wrapping to the ring start when `writePos + 0x403 >= bufferSize`,
  after waiting until everything up to the old wrap point is sent),
  `enqueuePacketData` appends (moving the open packet to the ring start when it
  would cross the end), `enqueuePacketEnd` stores the data size and advances.
  `sendMessage` copies everything finished since the last message into the
  partner's receive ring at once (`partner->receiveMessage`, `0x000EDCDA`) and
  rounds the write position or wrap point up to 64. Waits for room poll
  `sendMessage(); sleep(1 s); sendMessage();`.
- **observed** Receiving: `receivePacket` reads the 4-byte header (waiting with
  1-second sleeps while the ring is empty) and splits it; `dequeuePacketData`
  fails with a message when fewer bytes are waiting than asked for, else reads
  them (data NULL skips them). `update(&pending, send)` reports waiting data and
  sends when `send == 1` (its result is ignored).
- **inferred** `readReceived` (`0x000EDC32`) and the header packing are inline
  helpers of the original: `receivePacket` inlines `readReceived` (including its
  `if (data)` test of a local's address), `enqueuePacketBegin` / `End` inline
  the packing while `sendMessage` calls the out-of-line copy `0x000ED8EE`. The
  reader and writer keep the other side's position from before the wait
  (`/GL`: the compiler knew `getReceivedSize` writes nothing).
- **hypothesis** Names: class and the `setup` / `sendMessage` / `enqueue*` /
  `dequeue*` methods from messages; `update`, `receivePacket`, `shutdown`,
  `packHeader`, `unpackHeader`, `getReceivedSize`, `writeReceived`,
  `readReceived`, `receiveMessage` and all members are descriptive.
- **harness** The one-argument RIMTRACE calls of `enqueuePacketBegin` /
  `enqueuePacketData` share the two-argument calls' stack cleanup, so the
  harness counts a stale second word: `argmask=0x00117227:1:0`. Waits end through
  the sleep stub (`out=0x000F0405:*ADDR:value` marks the ring sent / no message in
  flight) or a `getReceivedSize` stub answering 0 or 0x400.
- **complete** 24 functions VALIDATED (23 PON_FUNCs, the scalar deleting
  destructor `0x000EDB6F` as a generated function). Courier.h gained named
  members (replacing `m_state[8]`), the F32 methods and the ring helpers;
  DiskManBack.cpp and DiskManFront.cpp (106 functions) re-validated. Mutations
  checked: header mask, wrap of the write position, wrap threshold, type/id
  order, moved-packet size, U32 value (the `>`/`>=` mutant of `sendMessage`'s
  wrap test is equivalent: equality means an empty message, which returns
  earlier).
