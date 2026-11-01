# hkKeyFrameUtility / hkInertiaTensorComputer (0x001BD840-0x001BE80F)

Status: **analysed, not yet reconstructed** (work stopped at the coordinator's
wrap-up order). No source file exists yet; planned files
`src/havok/hkutilities/hkKeyFrameUtility.cpp` (0x001BD840) and
`src/havok/hkutilities/hkInertiaTensorComputer.cpp` (0x001BD9A0-0x001BDE60).
Names are descriptive (hypotheses): no __FILE__ strings; the game's own
declarations give the bindings.

Done: none. Remaining: 0x001BD840, 0x001BD9A0, 0x001BD9F0, 0x001BDA80,
0x001BDB30, 0x001BDBD0, 0x001BDC70, 0x001BDE60 (0x001BDE30, the
hkArray<hkMassElement> storage free, is only reached from EH unwinding: skip).

## Bindings the game already declares
- `hkKeyFrameUtility_applyHardKeyFrame_001BD840(pos, rot, invDt, body)` cdecl
  (SX2KeyframeBodyAction.cpp).
- SX2PhysicsLib.h: `computeSphereVolumeMassProperties_001BD9F0(r, m, out)`,
  `computeBoxVolumeMassProperties_001BDA80(halfExtents, m, out)`,
  `computeCylinderVolumeMassProperties_001BDE60(a, b, r, m, out)` (really a
  capsule: two half spheres + cylinder); `hkMassProperties` layout 0x50.

## Semantics (from the disassembly)
- **0x001BD840** applyHardKeyFrame: motion = body+0x3C. tmp = rotate(rot,
  motion+0x20) via the game copy 0x00103875; linVel = splat(invDt) * ((tmp +
  pos) - motion+0x70). Inline activateIfInIsland (isActive 0x001A61F0 into an
  hkBool; if false and body+0x44 != 0 -> activate 0x001A6210); motion
  (reloaded) slot +0x50(&linVel). q.setMulInverse(rot, motion+0x30)
  (0x0010A9A1), q.normalize() (0x0010A923). x87: t = (f32)|q.w|;
  if !(|t| >= 1) ang = _CIacos(t) (**0x001F9E50, argument in ST0**) else
  ang = (t <= 0 ? pi(0x002B3598) : 0); a2 = ang + ang; f = (f32)a2;
  if (a2 < 0.001f) angVel = 0 else { q.getAxis(&axis) (0x0010AAA7);
  s = (f32)(f * invDt); angVel = splat(s) * axis }. Activation check again,
  then slot +0x54(&angVel).
  Port: 0x001F9E50 has no port/libc binding; use `acos` under PON_PORT. The
  harness cannot compare its ST0 argument (stub it; reads no stack words).
- **0x001BD9A0** hkMassElement ctor (thiscall, 0x90 bytes): +0,+4 = 0;
  +0x10..+0x8F zero vectors; 1.0 at +0x50, +0x64, +0x78 (identity transform
  at +0x50); returns this.
- **0x001BD9F0** sphere: mass <= 0 -> 1; radius <= 0 -> 1 (NaN continues).
  x87 r2 = r*r; inertia rows zeroed then diagonal (f32)((m*r2)*0.4f) at
  +0x20/+0x34/+0x48; com = 0; +4 = mass; +0 = (f32)((r2*r)*4.18879f); 0.
- **0x001BDA80** box: mass <= 0 -> 1; m' = m*(1/3) (0x00284DE8) x87;
  Ixx = ((y2+z2)*m'), Iyy = ((x2+z2)*m') with unrounded squares, Izz from
  f32-rounded squares; volume ((z*y)*x)*8.0f; 0.
- **0x001BDB30 / 0x001BDBD0** shift inertia to / from the centre of mass
  (d, m, I) cdecl: diagonal -/+ (sum of the other two squares)*m (fsubr),
  off-diagonals +/- (m*a)*b written symmetrically (+4/+0x10, +0x18/+0x24,
  +0x20/+8).
- **0x001BDC70** combine(hkArray<hkMassElement>*, out): 1 if size <= 0 or
  total mass <= 0; loop 1 sums mass/volume (x87, f32 store each step) and com
  += splat(m) * transformedPos(elem+0x50, elem+0x10) (0x001B69D0);
  inv = (f32)(1/total); com *= inv; inertia zero; loop 2: I = copy,
  changeBasis(elem+0x50) (0x001B6F50), c = transformedPos - com,
  shiftFromCom(&c, m, &I), out inertia add (0x001B6DA0); 0.
- **0x001BDE60** capsule (2470 bytes, asm kept in the agent scratchpad): axis
  = b - a, h = sqrtss; if h > 0 normalise (rsqrtss + Newton), dot with
  (0,0,1); if |dot| < 0.99999f (0x0029FEB8) rotation from axis-angle
  (cross (0,0,1) x axis normalised, angle (f32)hkMath_acos(dot) 0x0010A8DB;
  0x001B6B60, 0x001B7020) else identity. x87 volumes: sphere (r2*r)*4/3pi
  (0x002B35A4), cylinder ((h*r)*r)*pi (0x002B35A0); masses by volume share.
  Three hkMassElements pushed into a local hkArray (reserveMore 0x00184D90,
  freed with class 0x12): cylinder (inertia (h2*0.25*(1/3) + r2*0.25),
  r2*0.5, scaled by hkMatrix3::mul 0x001B6DE0), two half spheres at
  +-h/2 rotated (0x001B6AA0), inertia = sphere(radius, sphereMass) * 0.5
  shifted by (0, 0, +-0.375 r) (0x00288A30 / 0x002B35A8); then combine.
  Test plan: out= on reserveMore to point the array at fixture memory, stub
  0x001BDC70.
