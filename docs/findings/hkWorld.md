# hkWorld.cpp (Havok part 2) — 0x001A6080-0x001AB9CF

`src/havok/hkdynamics/world/hkWorld.cpp`, declarations in
`src/havok/hkdynamics/hkdynamics.h` and `src/Matrix/Shared/havok/HavokLib.h`.
Config: `config/{symbols,generated_functions,function_overrides,custom_conventions,callee_types}.d/hkWorld.tsv`.

## Object file

One object: hkWorld and the classes it defines inline (rigid body cinfo
functions 0x001A6080-0x001A61E0, hkEntity / hkWorldObject methods, the
backstepping listener, the null contact manager factory, hkNullCollisionFilter's
constructor / destructors, the island pair collector, the local arrays, the
island merge / split, motion type changes, the step, construction and
destruction). Its .rdata (vftables 0x002B1E1C-0x002B1FB8, timer strings
0x002B1EDC-0x002B1F40) bounds it; the next object (hkUnaryAction, 0x001AB9D0)
starts after 0x001AB9CF.

## Status (2026-11-03: finished)

123 functions (112 PON_FUNC + 11 config/generated_functions.d rows), all
VALIDATED in one recorded run of the whole file (2026-11-03, `-j 2`, 64 seeds,
100 % coverage each). The only inconclusive seeds are 2 of
splitSimulationIslands (0x001A8E30; a timeout or page limit in both builds,
the other 62 pass).

Test fixes on 2026-11-03 (the code was right). Six tests still poked world
fields at 0x4F000000 + offset instead of 0x4F000100 + offset, so they ran on
random memory:
- addEntity 0x001A9A10 (ids +0x130 / +0x134) and addPhantom 0x001A8BE0 (id
  +0x130, phantoms +0x120);
- removePhantom 0x001A8D10 and updateCollisionFilterOnWorld 0x001A9E40
  (phantoms +0x120; this caused their 13 / 14 inconclusive seeds, now 0);
- collide 0x001AA3B0 and simulate 0x001AA5F0 (solver iterations +0x17C /
  +0x180; simulate's enable flags +0x23C / +0x23D, now one dword poke because
  a dword poke at +0x23C overwrote the byte poked at +0x23D).
collide's test now also compares the lock / in-collide bytes (+0x12C, 2
bytes) at the island post-collide callback (`deref=0x001B2780`).

The source keeps `island->m_14 -= n` in splitSimulationIslands (0x001A907F is
`sub [esi+0x14], eax` on the old island, then `add` on the new one); the
committed version cf748cb had `+=`, which the test rejects (mutation M6).

Mutation checks (`--no-record`, the source restored byte-identical afterwards
and compared with a copy): 21 mutations in 23 runs; with the final tests 20
FAIL as they should. Mutated
were moveEntityFromFixedIsland (the old constraint skip), mergeIslands (+0x28
flag, the +0x18 sum), mergeAgents (duplicate count, duplicate test),
splitSimulationIslands (sign of the +0x14 move, first group index), simulate
(clearing the deactivation list), collide (the in-collide flag around the
callback; it survived first, so the deref was added), hkWorld(cinfo) (`/ 2`
to `>> 1` of the half query size, the 0.99 constant), ~hkWorld (delete the
fixed island), addIslandMergeRequest (reserve size), hkArray insertAt (copy
direction), removeProperty (the missing value), updatePhantomOverlaps (the
phantom type test), moveEntityToFixedIsland (the fixed test), removePhantom
(index), addEntity (pre-increment of the id), addPhantom (no increment).
The one survivor is equivalent: ~hkWorld's memory class argument to
deallocateChunk (0x1A to 0x1B); hkMemory slot 5 (0x001830A0) reads only the
pointer and the size, so the harness does not compare it.

Port check (2026-11-03, `PON_PORT_BUILD=~/tools/pon-port/agents/hk-world-final`,
full build): hkWorld.cpp compiles into the core
(`bc/havok__hkdynamics__world__hkWorld.bc`), all 123 addresses are in
`table.tsv`, `stubbed.txt` and `table_missing.txt` are empty.

Re-validation by the coordinator on 2026-11-02 failed eight functions; the
shared-header edits made since (inline ~hkEntityListener, hkAction's
allocator, hkWorldObject constructors, broad phase slot 5 `updateAabbs`,
hkSimulationIsland's full declaration) changed none of hkWorld's code paths
(the island deletes stay virtual calls of slot 0). Findings:

- 0x001A9AC0 moveEntityFromFixedIsland: **reconstruction bug** (behaviour).
  For each of the entity's constraints the original tests
  `A == entity && !B->m_fixed` and otherwise falls through to `!A->m_fixed`
  (0x001A9BF7 jumps to 0x001A9C3B), so a constraint whose first body is the
  entity and whose second body is fixed queues the merge request
  (entity, entity) when the entity is not fixed, which is always the case
  here (hkRigidBody's setMotionType clears m_fixed before the call). The
  reconstruction skipped such constraints. A self-merge is harmless at run
  time (processIslandMergeRequests skips pairs in one island), so this does not explain
  the port's "stuck" symptom, but the request list differed. The test also
  missed it: entity->m_fixed was not poked, and getEntities' `out=` used
  argument index 1 (stale stack: it wrote into the world's +0x04 in one build
  and elsewhere in the other) instead of 0.
- The other seven were test problems (the code was right):
  - 0x001A9450 mergeAgents: the local copy's stubbed constructor left its
    size and capacity as stale stack (now `out=` ecx@4 / ecx@8); the agent's
    vftable 0x0029F0B0 has _purecall in slot 5, whose stub pops a guessed
    byte count (now the GSK agent 0x002B0D08 and the simple constraint
    contact manager 0x002B3080, both slots `ret`).
  - 0x001A9740 mergeIslands: a's actions / constraints / pending pairs were
    random memory; a capacity of 2^30 or more doubles past INT_MAX, where
    MSVC's signed `jl` and clang's `cmova` (signed overflow is undefined)
    differ. No array can have such a capacity; the arrays are now poked.
  - 0x001AA070 moveEntityToFixedIsland: the getEntities `out=` index (as above).
  - 0x001AB110 ~hkWorld: the phantom size poke hit the island merge request
    count (0x4F000124 is world + 0x24; the phantoms are at + 0x120), so the
    stubbed removePhantom loop never ended (31 inconclusive seeds), and the
    active / inactive island loops never ran. The stubs now shrink the lists
    (`out=` on removePhantom / removeEntity), the fixed island is never NULL.
  - 0x001AAFC0 setCollisionFilter: the null filter constructor's stub also
    answers NULL, which runs the two NULL tests of the filter.
  - 0x001AA8A0 hkWorld(cinfo): the allocations now fail per seed where the
    original tests them, and the contact manager factory is deleted when its
    count drops to 0; 0x001AADAC is dead (proof in the test comment).
  - 0x001AB860 setFromCinfo: more properties than twice the capacity.
- The constraint type tests (getConstraints 0x001A7530 and both motion type
  moves) stubbed SX2BreakableBallSocket's slot 9 (0x00100BBB) instead of slot
  8 (0x001AD630), so type 11 never came up; fixed (passed before by luck of
  the default stub values).

Not reconstructed (EH-unwind-only, unreachable from code): operator deletes
0x001A6780 / 0x001A67A0 / 0x001A67F0 / 0x001A6840, array destructors
0x001A76F0 / 0x001A7720, and 0x001A6810 (the cast collector base's deleting
destructor, never emitted). 0x001A7750 (the 4-byte array destructor) is
reconstructed: the 3-axis sweep's vector destructor iterator reaches it, so
it is not EH-only.

## Folded functions and shared bodies

- 0x001A8060 / 0x001A7E90: hkLocalArray<hkWorldObject*> constructor /
  destructor, also hkLocalArray<int> (the island split's union-find arrays;
  bound in symbols.d).
- 0x001D66A0 (the library's empty function) is the union-find's destructor
  (called with ECX = the object; `hkUnionFind_destruct_001D66A0`).
- 0x001A7820 isCollisionEnabled serves two vftables of hkNullCollisionFilter
  (CC and ray / collidable).
- ~hkBacksteppingCollisionListener is the folded empty destructor 0x001835D0.
- hkBroadPhaseListener's slots 1 / 2 are _purecall (bound to 0x001FA474,
  declared non-pure: clang traps an abstract class's deleting destructor).
- 0x001A7870 (hkNullCollisionFilter's deleting destructor) and its thunks
  0x001A7850 / 0x001A7860 are generated rows (the Mac build trapped on 0x001A7870).

## Harness notes

- `this` is 0x4F000100: world fields are 0x4F000100 + offset. Several early
  tests poked 0x4F000000 + offset (fixed: m_entitiesToRemove, m_constraintsToRemove,
  m_entitiesToCleanUp, the world's dispatcher at +0x138 = 0x4F000238).
- Virtual calls need real vftables whose slots pop the right argument bytes:
  broad phase 0x002BA080 (slots 1 / 3 / 5 / 9), shapes 0x002B1610 (getAabb
  slot 6), phantoms 0x002B20D0, SX2CollisionFilter's CC vftable 0x0029EFCC
  (not 0x0029EFC0, the shape collection one), islands 0x002B2FDC, actions
  0x0029EAA8, constraints 0x002B2428 (slot 10 ret 4), motions 0x002B32A8
  (slot 5 returns 0x80), deactivators 0x002B3204 (slots 5 / 6 take two arguments).
- The dispatcher's addPairs is stubbed; its effect on the island pair
  collector (a local) is written with `out=0x002069A0:**0x40500124@...`
  (through the listener pointer the function stores at dispatcher + 0x24).
- `out=` stack indices count from 0 (getEntities' array is `0@`).
- NULL-handle tests in the original (`h ? h - 0x10 : 0` passed by reference)
  need an asm barrier (`hkHandleCollidable`, `hkOtherCollidable`), else
  clang drops the test.
- `&object->m_collidable` NULL tests (only for object 0xFFFFFFF4) are
  declared dead with that proof.
- Constraints with SX2BreakableBallSocket's vftable 0x0029F1D0: getType
  (slot 8) is 0x001AD630, getConstraintInfo (slot 10) 0x001AD740. Island
  agents: the GSK agent 0x002B0D08 (slot 5 0x00191D70) with the simple
  constraint contact manager 0x002B3080 (slot 4 0x001B30F0); avoid vftables
  with _purecall in a called slot (its stub pops a guessed byte count).
- Stubbed local-array constructors (0x001A80F0, 0x001A8060, ...) leave the
  array on stale stack: give data, size and (when the function reads it) the
  capacity with `out=...:ecx@0/@4/@8`.
- Loops `while (list.m_size > 0) remove(list[0])` around a stubbed remover
  need `out=remover:*0xADDR:{0}` on the list's size (~hkWorld), else they
  never end (inconclusive seeds).

## Names and open questions

- World +0x250 (vftable 0x002B1E9C, `hkWorldObject250`): slot 1 (0x001B3220)
  answers true when either collidable's entity is fixed or keyframed (motion
  type 6); the island stores 0 / -1 in a new agent entry's +0x0C from it
  (backstep counter). Real name unknown.
- hkBroadPhaseCastCollector slot 1 (0x00206D10) takes (handle, cast index)
  and returns a float in ST0 (declaration corrected; not reconstructed).
- 0x00206C30 sorts pairs (renamed `hkBroadPhaseHandlePair_sort_00206C30`).
- hkMotion slot 5 returns a count (0x80 for the motions seen) that the island
  sums at +0x14; slots 1 / 2 are the integration steps (names hypotheses).

## Rest of Havok part 2's range

Reconstructed and validated by other agents (2026-11-02): see hkGsk.md,
hkPenetration.md, hkPhantoms.md, hkConstraints.md, hkRigidBody.md,
hkEntityCallbackUtil.md, hkSimulationIsland.md and hkContactMgrs.md.
