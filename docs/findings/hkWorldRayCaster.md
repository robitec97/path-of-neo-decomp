# hkWorldRayCaster (0x00206C80-0x00206ECF)

src/havok/hkcollide/castutil/hkWorldRayCaster.cpp (uses hkdynamics.h's class; full layout as a view).

## Observed
- castRay 0x00206C80 (thiscall, 5 arguments: broad phase, input, collision filter, AABB cache,
  output): caster +4 input, +0xC output, +8 the filter's +0x14 interface, +0x34 its +0x10
  interface when input +0x20 is set (else NULL); broad phase slot 12 gets {from, 1 cast,
  &input.to, stride 16, cache}, the caster and 0.
- addBroadPhaseHandle 0x00206D10 (slot 1 of 0x002B1E7C) takes **two** arguments (handle, cast
  index; `ret 8`) and returns the hit fraction in ST0 (`fld [output + 0x14]`): hkdynamics.h's
  declaration `void addBroadPhaseHandle(const void* handle)` is wrong. It filters the owner
  (filter slot 0 with input + index * 0x30), transforms the ray into the object's space
  (inverse of the motion's transform at +0x20), calls the shape's slot 8 and on a hit stores the
  collidable at output +0x20 and rotates the normal back. Reconstructed as
  hkWorldRayCaster_addBroadPhaseHandle_00206D10 (thiscall, bound by address).

## Status
0x00206C80 and 0x00206D10 VALIDATED (mutations of the stride, the filter interface, the sum order
and the stored collidable fail).
