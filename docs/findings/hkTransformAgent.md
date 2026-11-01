# hkTransformAgent.cpp (Havok, 0x00193760-0x0019428C)

- Observed: the transform agent (vftable 0x002B0D9C, 0x10 bytes: one child agent at +0x0C) and its symmetric version (0x002B0DBC); registered for (-1, 21) and (21, -1) (HK_SHAPE_TRANSFORM). The child body is the transform shape's child (+0x0C) under a 0x60-byte motion state whose transform is the body's times the shape's (+0x10, hkTransform::setMul 0x001B6850).
- Observed: the static functions take the dispatcher's per type pair tables (+0x118C penetrations, +0x218C closest points, +0x318C linear cast); the creation functions build the child agent from the creation table (+0x18C) with a full copy of the motion state, the other queries copy only its two leading vectors.
- Observed: 0x00193760 is the motion state's out-of-line copy assignment (used by the generic linear casts of part 3).
