# hkListAgent.cpp (Havok, 0x00192CE0-0x0019375C)

- Observed: the list agent (vftable 0x002B0D58, 0x28 bytes, an hkInplaceArray of child agents with room for four at +0x18) and its symmetric version (0x002B0D78, which also overrides slot 3 and has its own destructor 0x00193670, a jump to ~hkListAgent 0x00193320). Registered for (10, -1) and (-1, 10) (HK_SHAPE_LIST, any); the static functions registered are the shape-collection agent's 0x00194840 / 0x00194480 / 0x00194660.
- Observed: children come from the list's array at +0x0C (8 bytes each); the input's shape-collection filter (input+4, slot 0, hkBool result read through the returned pointer) decides per child; accepted children get an agent from the dispatcher's creation table (dispatcher = input+0, table [typeA][typeB] at +0x18C), the others the null agent 0x0019CD10. Slot 7 (0x00192EC0) re-applies the filter.
- Observed: 0x00192CE0 is an out-of-line hkCdBodyPairCollector early-out getter (byte at +4), called by the bounding-volume agent.
- Harness: fake slots whose callee takes no arguments must be real argument-free functions (0x001828B0, 0x001D66A0) or the harness compares 16 stack words.
