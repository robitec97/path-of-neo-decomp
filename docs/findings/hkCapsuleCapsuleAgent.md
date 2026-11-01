# hkCapsuleCapsuleAgent.cpp (Havok, 0x0018DA30-0x0018F468)

- Observed: 0x0018DA70 computes the closest points of a capsule body's axis and a segment with a radius (clamping flags 1/2/4/8 like 0x0019D7C0's), writes out[0] and, when the axes are nearly parallel (|ca - b^2| <= 0.2 * ca), one point per end into out[1] / out[2]; each point is written only when closer than the distance already in it (callers preset FLT_MAX or the tolerance). The parallel case keeps its parameters on the x87 stack across both ends (no rounding between them).
- Observed: processCollision inlines it with body B's capsule transformed into a local segment array (built with the vector constructor iterator) and the outputs preset to the tolerance.
- Observed: getClosestPoints' perpendicular normal (degenerate cases) leaves the normal's w lane as the stack held it; that lane is excluded from the comparison of the point passed to the collector.
- Observed: getPenetrations ignores the tolerance (radius sum only).
