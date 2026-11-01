# hkSphereTriangleAgent.cpp (Havok, 0x0018F470-0x0019014C)

- Observed: the sphere-triangle agent (timer "TtSphereTriangle", vftable 0x002B0C00, 0x20 bytes: contact manager +8, contact point id +0xC, a triangle distance cache +0x10 set up by 0x0019DB40) and hkSymmetricAgent<hkSphereTriangleAgent> (vftable 0x002B0C20). Registered (0x001900E0) for shape types (5, 4) (symmetric) and (4, 5).
- Observed: the triangle's vertices are at shape+0x10 (three vectors); its radius at +0x0C. The distance query 0x0019DFC0 (point, vertices, cache, result) returns the normal and distance; the agent's own helper 0x0018F5A0 (called by 0x00187AE2) builds the contact point and returns 0 / 1 / 2.
- Observed: the cleanup 0x0018F470 is folded with the sphere-capsule agent's (both vftables use it); unlike the sphere-sphere one it does not reset the id.
- Observed: the symmetric agents wrap their collectors in stack objects with vftables 0x002B0A44 (points), 0x002B0A54 (pairs) and 0x002B0A4C (linear casts: FLT_MAX early-out, the path at +0x10, the child at +0x20); processCollision negates the normals of the points the base added.
- Float: vertex transforms SSE ((c0 x + c1 y) + (c2 z + t)); radius sums and the tolerance comparison x87, unrounded (a test radius pair whose float sum rounds catches a rounded sum).
- Harness: fake vftable slots of the fixtures need their stack bytes (config/stub_stack_bytes.d/hkcollide_agents*.tsv); the pair collector's flip object has 3 unwritten bytes (compared as 5 + 4 bytes).
