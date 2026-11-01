# hkmath (Havok part 2) — 0x001B6710-0x001B70FF

`src/havok/hkmath/{hkTransform,hkVector4,hkQuaternion,hkMatrix3,hkMath,hkRotation}.cpp`,
shared helpers in `src/havok/hkmath/hkmath.h`. These files stay with Havok part 2
after the range change (0x001B0000+ moved to Havok part 3).

## Status

All 20 functions VALIDATED (100 %, 64 seeds), mutation-checked:
0x001B6710 get4x4ColumnMajor, 0x001B6780 set4x4ColumnMajor, 0x001B67F0 setInverse,
0x001B6850 setMul, 0x001B68D0 setMulInverseMul, 0x001B69D0 setTransformedPos,
0x001B6A20 setTransformedInversePos, 0x001B6AA0 setRotatedDir,
0x001B6AF0 setRotatedInverseDir, 0x001B6B60 hkQuaternion::setAxisAngle,
0x001B6BA0 hkQuaternion::setFromRotation (x87), 0x001B6CC0 hkMatrix3::setTranspose,
0x001B6D10 isApproximatelyEqual, 0x001B6DA0 add, 0x001B6DE0 mul(scalar),
0x001B6E30 setMul, 0x001B6EA0 setMulInverse, 0x001B6F10 mul(matrix),
0x001B6F50 changeBasis, 0x001B6F80 hkMath::atan2fApproximation (x87),
0x001B7020 hkRotation::setFromQuaternion (x87; yw / zw kept on the x87 stack).

## Notes

- Packed SSE throughout (`hkQuadReal`); negation must be an explicit sign
  xor behind an asm barrier (`hkQuadNeg`): LLVM folds a negation into the
  following multiply, which changes the sign of NaN results.
- fsin / fcos / fsqrt are inline asm with `#ifdef PON_PORT` variants
  (sin / cos / sqrt).
- Tests use cancellation fixtures (values around 2^35) so that a changed
  association order fails.
