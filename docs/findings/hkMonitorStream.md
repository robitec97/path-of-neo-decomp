# hkMonitorStream (0x00206430-0x0020650B)

src/havok/hkbase/monitor/hkMonitorStream.cpp. Part of block 0x00204500 (block_204500_scope.md).

## Observed
- Havok's timers (e.g. 0x00188E30, "TtConvexWelder") append 12-byte records {name, rdtsc}
  at 0x003969DC while it is below 0x003969E0; 0x003969D8 is the buffer start, 0x003969E4 a
  fourth pointer cleared with them.
- An 8-byte reference-counted singleton (list node 0x002EA3F4, instance 0x003969E8, vftable
  0x002B9FDC, memory class 0x16): created by 0x002064D0 (clears the four pointers), destroyed
  by 0x00206430 (hkMemory slot 1 on the buffer, clears them), deleting destructor 0x002064A0.
- Nothing in the binary allocates the buffer: the stream stays empty, every timer is a no-op.

## Status
0x00206430, 0x002064A0 (generated), 0x002064D0 (missed by Ghidra; function_overrides.d): VALIDATED.
Class name hypothesis.
