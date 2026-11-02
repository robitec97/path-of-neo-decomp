# hkAabbUtil.cpp (Havok, 0x001A4070)

- Observed: hkAabbUtil_calcAabbOfPoints_001A4070(points, numPoints, striding, aabb) (cdecl): min = max =
  the first point (w 0, copied as integers), then for every point (the first again) max x, y, z then
  min x, y, z by x87 compares of the stored floats: the stored value is kept only when strictly
  greater (max) / smaller (min); ties and NaN take the point's value. Caller: hkConvexVerticesShape's
  copyVertexData 0x0019BB10 (a port stub before). VALIDATED; mutations (>= for >, <= for <) fail.
