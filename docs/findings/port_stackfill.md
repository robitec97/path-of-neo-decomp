# Stack-fill sweep (2026-11-05, agent stackfill)

Question: which locals does the original set (or pass on) that the reconstruction leaves
uninitialised? The differential harness starts every test with a zero-filled stack, so a local
the original sets to 0 and the reconstruction never sets looks the same in both builds. Bug 5
of the port's replay (`hkGsk::m_skipPenetration`, commit 73baa68, `port_replay.md`) was of
that kind.

**Result: no new reconstruction bug.** 10,398 functions swept; 6 value differences and 239
functions with frame-object candidates, every one triaged as a harness artefact or as the
original reading its own uninitialised local (below). No source change. Open: the
hidden-seed check of the failed functions stopped at 252 of 359 (see Numbers).

## The options

`tools/validate.py`:

- `--stackfill 0xNN`: `stackfill=0xNN` for every selected test (replacing a spec's own value):
  the stack below the entry starts filled with that byte in both builds. Implies `--no-record`
  (the specs run are not the sources'). Default behaviour unchanged.
- `--framederef N` (with `--stackfill`): the new opt-in key `framederef=N` for every selected
  test (also usable in a `PON_TEST`). At every compared call, the first N bytes behind each
  argument word, ECX and EDX that point into the running frame in both builds are compared; a
  byte the original has set while the reconstruction's still holds the fill is reported as
  `call #i: ...: framederef *argK+0xA-0xB set only by the original (returns to 0xSITE)`, after
  the seed's other differences.
- `PON_MAX_LAZY_PAGES` (environment, `tools/emu/machine.py`): lowers the lazy-page limit
  (default 8192). With a filled stack, walks through random pointers no longer stop in the
  zero-filled stack, so seeds run to the limit (4.5 minutes per run at 8192); the last part of
  the sweep used 2048 (a seed reaching it in both builds is inconclusive, as before).

Why `framederef`: `--stackfill` alone compares values (return, memory, call arguments). Bug 5's
flag sat in an object built in the frame and passed by address to a stubbed callee, where only
the pointer is compared (and relaxed). On the code before the fix (hkGskAgent.cpp of 73baa68^,
compiled into a private object) `framederef` reports `*ecx+0xC set only by the original` at
the call of `hkGsk::getClosestFeature` in all six callers, and on the fixed code nothing.

What it does not count (the original's frame holds those bytes for other reasons), each
checked on a case of the sweep:
- bytes from the next frame address passed to any call of the run on (in either build; the
  words the original's call site pushed count, a stubbed virtual call's count being unknown):
  another object;
- words equal to an entry register value (register saves, MSVC's `push ecx` reserving a
  local) or to an address in the function's own code (stale return addresses, `__EH_prolog`'s);
- the EH registration record at fs:[0] (next, handler, state word);
- objects built by a stubbed constructor (`??0`, `stub=...:this`) or by the vector
  constructor iterator 0x00011087, from that call on.
ECX/EDX are taken also when the callee's signature misses them (a thiscall Ghidra calls cdecl,
as `getClosestFeature`) if the callee's code reads the register before writing it
(`machine.reads_register`). What remains is a candidate: bytes past the object's end up to the
next passed address are other locals, laid out differently by the two compilers.

Harness self-test with the changed harness: `pytest tests/harness` 67 passed.

## Method

1. Sweep `validate.py --stackfill 0xA7 --framederef 0x40 -v` over all 10,398 validated
   functions (the game region's 8,491, Havok, the static initialisers, compiler-generated
   functions), in the order Havok, physics/collision, AI, actors, animation/skeleton, camera,
   scripts, the rest; two processes. Run from a copy of the inputs outside iCloud
   (`~/tools/pon-port/agents/stackfill/tree`: src, include, config, tools, build/obj, the
   analysis caches, the XBE; its objects byte-identical to `build/obj` apart from the COFF
   timestamp): with evicted files a single `validate.py` start took over 15 minutes.
2. The filters above were added while the sweep ran: every Havok and physics candidate, and
   the 79 functions of the first three batches that call one of the 135 callees the first
   ECX scan missed, were run again with the final harness.
3. Candidates sorted by a static reading of the callee (`reads.py`): does the callee (or a
   function it passes the pointer to, three levels) read those bytes before writing them?
   `noise` = never read; `read`, `unknown` (the pointer escapes to a virtual call, is stored,
   indexed) = triaged by hand against the original's disassembly and the reconstruction's
   types. Spot checks of `noise` (callees that only write the object) agreed.
4. Value differences: `watch.py` (writes to an address in both builds) and `uninit.py`
   (reads of stack bytes nothing wrote since the entry, per build) name the instruction.
5. Second fill byte: plain `--stackfill 0x5C` over Havok and physics (2,011 functions; 0xA7
   as a float is -4.6e-15, close to 0; 0x5C5C5C5C is 2.5e17).

## Numbers

| Batch | Run | VALIDATED | PARTIAL | FAILED | framederef only | value diff | timeout |
|---|---|---|---|---|---|---|---|
| Havok | 1,400 | 1,233 | 0 | 167 | 165 | 2 | 0 |
| physics/collision | 611 | 589 | 1 | 21 | 21 | 0 | 0 |
| AI | 903 | 859 | 0 | 44 | 44 | 0 | 0 |
| actors | 639 | 624 | 0 | 13 | 12 | 1 | 2 |
| animation/skeleton | 230 | 212 | 0 | 17 | 17 | 0 | 1 |
| camera | 178 | 170 | 0 | 8 | 7 | 1 | 0 |
| scripts | 900 | 875 | 0 | 25 | 24 | 1 | 0 |
| the rest | 5,537 | 5,474 | 1 | 62 | 61 | 1 | 0 |
| **total** | **10,398** | **10,036** | **2** | **357** | **351** | **6** | **3** |
| rerun, final filters: Havok / physics / ECX callers | 166 / 21 / 79 | 108 / 4 / 62 | 3 / 0 / 0 | 54 / 17 / 17 | 53 / 17 / 17 | 1 / 0 / 0 | 1 / 0 / 0 |
| 0x5C, Havok + physics | 2,011 | 2,005 | 2 | 2 | - | 2 | 2 |

Framederef candidates after the final filters: 239 functions; 206 `noise` by `reads.py`, 33
triaged by hand: all noise, apart from one artefact (CLoadSaveManager, below). The 3+1
timeouts, rerun with a 2-hour limit: `hkWorld::splitSimulationIslands` 0x001A8E30 and
`Actors_UpdateAll` 0x000B4989 VALIDATED; `SkAI_RunEvents` 0x0007AF15 (16,384 seeds) and
`SX2AnimPlayerCallback` 0x000B65AB (18,432 seeds) FAILED with framederef candidates only, all
noise (appendix).

**Hidden-seed check (stopped part way, 2026-11-05 23:55).** `validate.py -v` shows the first
three failing seeds of a function only, so a value difference in a later seed of a function
whose shown seeds have framederef notes only would have gone unseen. All 359 FAILED functions
are being run again with plain `--stackfill 0xA7` (no framederef): a value difference anywhere
makes them fail. Done 252 of 359: FAILED only the six known value differences (four of them
among the 252: 0x00019F90, 0x00055471, 0x001BC3F0, 0x001BCBF0), PARTIAL the known four
(welders, hkWorld constructor, `splitSimulationIslands` at the 2048-page limit), every other
VALIDATED. **107 not run yet**: `~/tools/pon-port/agents/stackfill/logs/V_remaining.txt`
(logs `V_failed.log`, `V_failed2.log`). To resume, from `~/tools/pon-port/agents/stackfill`:
`PON_MAX_LAZY_PAGES=2048 STALL=900 J=2 CHUNK=10 ~/tools/venv-pon/bin/python -I driver.py 0xA7 -
logs/V_failed3.log logs/V_remaining.txt` (or `validate.py --stackfill 0xA7 -v` with those
addresses in the project), then look at anything FAILED besides 0x000AFEA3 and 0x0014BC92.

## Bugs fixed

None. No stack location the original's code writes and the reconstruction leaves unset was
found beyond bug 5 (whose six functions pass the sweep).

## Value differences (all six: no bug)

| Function | Difference | Why |
|---|---|---|
| `Actor_UpdatePhysics` 0x000AFEA3 | `m_pos.y`, sweep `to.y` = 0xA7A7A7A7 in the original, 0 / 0.1f in the reconstruction | The original leaves `drop` (inlined `Actor_UpdateFree`) uninitialised before frame 2; the reconstruction uses 0.0f (its source says so). Original reads its own uninitialised local |
| `CFollowCamera2::Update` 0x00055471 | eye offset (+0x6C/+0x74) | `uninit.py`: the original reads `w` [ebp+0x28..0x30] at 0x00055FC1/C6/D5 unset (written only at 0x00055B31, another path); the reconstruction sets `w = 0` (commented). Original reads its own uninitialised local |
| `B7_LibraryMuseum_Condition` 0x00019F90 | return 1 / 0, an extra `Vec3_Length` | The original reads `near` (entry-0x8, 0x0001A06A) unset when no 0x13 actor exists; the reconstruction uses NULL (commented). Original reads its own uninitialised local |
| `hkGeomHull::setTriangle` 0x001BCBF0 | edge 5 `m_info` 0x0000 / 0xA7A7 | `e5.m_info` is never assigned in the original either (it copies its own stack slot, as the source says); harmless: `hkGeom_removeRedundantVertices` 0x001B93A0 clears every edge's `m_info` (0x001B9403) before reading it. Original reads its own uninitialised local |
| `hkGeom_buildHullRecursive` 0x001BC3F0 | writes at fill-dependent addresses | The test's leaf-hull stubs write some edge words only; `removeRedundantVertices` (shallow) reads the unwritten `m_twin` (`movzx ecx, word [eax+2]` = 0xA7A7 in both builds) and indexes from each build's own hull object (0x001B943D). Stubs |
| `SX3ResourceManager::GetStreamData` 0x0014BC92 | reconstruction times out | `sprintf(suffix, ".hdr_%d", 5)` is stubbed, so `suffix[0x10]` stays the fill in both builds; the executed `strcat` 0x001FA1E0 runs to the first 0 byte beyond it, which lies elsewhere in each frame. Stubs |

Both 0x5C failures are the two hull functions again. The PARTIALs (coverage lower with the
fill, both builds alike): the capsule/sphere welders' `processCollision` 0x00186970 /
0x00187960 (the welder's uninitialised entries, `port_replay.md` item 2; with 0x5C they run
away), `hkWorld::hkWorld` 0x001AA8A0 and `SX2Physics::CountObjectsInSphere` 0x00104CD8 (a
field a stubbed callee would set), `FindSaveGame_Internal` 0x0015529B.

One to know for the port (no store in the original's code, so by the rule not a bug):
`CLoadSaveManager::Update_MemCardLoadCheck` 0x0003D884 queues a `LoadSaveMessage` whose two
short arguments nobody assigns (as in `Update_MemCardLoad` 0x0003CEF9, which passes the frame's
own unassigned word there; that one shows no difference in the sweep). MSVC placed the
message at [ebp-8] so that the unassigned word is the `error` local at [ebp-4]
(`mov eax,[ebp-4]; mov [ebp-8],eax; lea eax,[ebp-8]`): in the original the arguments are the
error code's halves, in the reconstruction (`u32 raw[2]`) stack contents. They reach
`ShowStaticPopup_000F88E7` as the error texts' format arguments; harmless unless one of those
texts formats them.

## Frame-object candidates (all noise)

By kind, with examples (every hand triage is in the appendix):

| Kind | Examples |
|---|---|
| bytes past the object's end (other locals of the original) | `hkBool` result buffers at odd addresses (hkShapeCollectionAgent 0x00194480 ..., hkBvTreeAgent 0x00196D30, hkWorldRayCaster 0x00206D10); `hkCdPoint` (0x30) +0x30 (0x0018B8B0); Vec3 / quaternion / matrix outs (+0xC, +0x10, +0x28); `f32 ratio[3]`, `s16 zones[10]`, `SkAI* found[3]`, `f32 c[8]`, `char key[7]`, shader constants (16 bytes per constant) |
| output of an earlier stubbed call (stale in the original, the fill in the reconstruction) | `Quat_FromMat4` 0x00067D16 then `SkMat3_FromQuat` (0x000760AD); `FightCom::SlotOffset`'s and `Text_ParseInt`'s results from the previous loop iteration (0x0005E940, 0x00066CB8) |
| callee writes before it reads | `AIHeader::GetPosition` (`fstp [eax]`), `Mat4_ToEulerDegrees` (movsd), `Script_TriggerPos` |
| not an argument | word 3 of the window at a 2-push virtual call (0x001B17C0) |

## Limits

- `framederef` looks at the first N bytes (0x40 in the sweep) behind each pointer; a field
  further into a big frame object is not seen. It reports one-sided bytes only: a field both
  builds set, to different values, in an object passed by address to a stub is still not
  compared (only `deref=` compares it). A next step: compare, automatically, the bytes the
  callee reads (`reads.py` finds them statically) for every frame object passed to a stub.
- `reads.py` is a linear, flow-insensitive reading (approximate; it said `read` for
  `Text_ParseInt`, which writes first).
- The harness only sees paths its seeds reach; the sweep used the tests as they are.

## Files changed

| File | Why |
|---|---|
| `tools/validate.py` | `--stackfill`, `--framederef` options; `framederef` documented |
| `tools/emu/machine.py` | `framederef=`: frame snapshots at calls, `reads_register`; `PON_MAX_LAZY_PAGES` |
| `tools/emu/differential.py` | `framederef=`: comparison and filters |
| `docs/findings/port_stackfill.md` | this file |

Own files (`~/tools/pon-port/agents/stackfill/`): `driver.py` (chunked sweep: chunks of 25,
two processes, a silent process killed after 5-10 minutes and its function logged TIMEOUT),
`order.py` + `batch_*.txt` (the order), `classify.py`, `summary.py`, `prio.py` + `reads.py`
(static callee reads), `altcheck.py` (validate against another version of a source file, e.g.
the code before a fix), `watch.py`, `uninit.py`, `site.sh` (disassembly before a call site),
`logs/` (`A7_*` the sweep, `F_*` the reruns, `C5_*` the 0x5C pass, `P_*` the sorted
candidates), `doc/notes.md` (the appendix below).

To repeat a batch: `PON_MAX_LAZY_PAGES=2048 $PY -I tools/validate.py --stackfill 0xA7
--framederef 0x40 -v ADDR...`, then `prio.py LOG`.

## Appendix: hand triage notes

(The working notes, in the order the batches came; addresses are the original's.)

## Havok
- 0x001BC3F0 hkGeom_buildHullRecursive: value diff (mem 0x7F14xxxx / tracks fill). Write at 0x001B943D in
  hkGeom_removeRedundantVertices (shallow) `mov word [ebx+ecx*8+6], dx` with ecx = `movzx ecx, word [eax+2]`
  (m_twin of an edge) = 0xA7A7 in both builds: the test's leaf stubs (out= of 0x001BCAE0/0x001BCB40/0x001BCBF0)
  write some edge words only; the unwritten m_twin halves are stack fill in both builds; the index then
  addresses from each build's own hull object (layout differs). ARTEFACT (stubs don't model the leaf hulls;
  both builds read the same uninitialised value).
- 0x001BCBF0 hkGeomHull::setTriangle: mem this+0x3C 0x00000003 / 0xA7A70003: e5.m_info never assigned
  in the original either (it copies its own stack slot: lane 1 of a temporary, as the source comment says);
  the reconstruction copies its own unset slot. removeRedundantVertices 0x001B93A0 clears every edge's
  m_info first (0x001B9400: `mov word [edx+eax*8+6], cx`, cx = 0) before reading it. ARTEFACT (original
  reads its own uninitialised local; rule: never imitate stale stack).
- 0x00186970 / 0x00187960 (capsule/sphere welder processCollision): PARTIAL with fill (cov 49 % / 33 %):
  the welder reads its entries' uninitialised fields (port_replay.md item 2) in both builds alike.
- Havok unknown (manual):
  - 0x00189820, 0x0018A1F0 hkCapsuleTriangle: array of 2 built by VectorConstructorIterator 0x00011087 (stubbed): noise (filter added later)
  - 0x0018B8B0: hkCdPoint (PON_SIZE 0x30) passed to collector->addCdPoint; +0x30-0x37 beyond: noise
  - 0x00194480/0x00194660/0x00194840/0x00194950/0x001965E0/0x00196D30: `hkBool enabled` (1 byte, odd address,
    `lea eax,[ebp-0x28d]`) passed as the result buffer of the filter's isCollisionEnabled (virtual); offsets >= 1 beyond: noise
- Physics unknown (manual):
  - 0x000FCFBD HurtTouchedBodies: &int damage [ebp-0xc] passed to a virtual; +4-7 = [ebp-8] the mass float: noise
  - 0x001025AB: hkPropertyValue (4 bytes) +0x10: beyond (fixed by the pushed-words bound): noise
- AI:
  - 0x00086E1F AI_GrenadeAllowed: GetPosition 0x0008444F writes its Vec3 out (`fstp dword [eax]`, capstone marked it a read; reads.py fixed): noise
  - 0x0008729A FindBackOffPoint: Vec3 [ebp-0x28] (12 bytes) to SX3AIBrain::InTether; +0x26-0x27 beyond: noise
  - 0x0005E940 FightCom::Rebuild: SlotOffset's hidden Vec3 result [ebp-0x40] holds the previous loop iteration's result in the original: out-param, noise
- Havok final pass (F_havok): 166 functions with candidates rerun: 108 VALIDATED, 3 PARTIAL, 54 FAILED (42 noise by
  reads.py, 12 unknown, all triaged noise), 1 TIMEOUT (0x001A8E30, rerun separately)
  - 0x001A1D20 getTetrahedronFace: `f32 ratio[3]` (12 bytes) to hkGsk_selectTriangleVertex (reads weights[0..2]); +0x10-0x27 beyond: noise
  - 0x001B17C0 collideNarrowPhaseBackstep: word 3 of the window is not an argument (the call site pushes 2, `call [ebx+0x10]`): noise
  - 0x00206D10 addBroadPhaseHandle: hkBool result buffer `lea edx,[esp+0x1f]` (1 byte) to a virtual; +1-8 beyond: noise
  - 0x001AA8A0 hkWorld::hkWorld PARTIAL (98 %): `mov eax,[esp+0x44]; js` = a local hkArray's capacity that the stubbed
    constructor would set; fill negative -> skip the deallocation in both builds: artefact (stubbed constructor)
- Physics final pass (F_physics): 21 rerun: 4 VALIDATED, 17 FAILED (15 noise by reads.py, 2 unknown: noise by hand)
  - 0x0010D2E0 SX2ObjHeaderBody vf09: hkVector4 at [esp+0x30] to a virtual (`call [eax+0x58]`); +0x10 = [esp+0x40]
    (`mov [esp+0x40], eax`, another local): noise
  - 0x0008BABB AI_UpdateAim: SX3Collide_Sweep(&from, &to) two Vec3 (12 bytes); +0xC.. beyond: noise
  - 0x000971F6 AI_BuildRoute: `s16 zones[10]` (0x14 bytes) to AI_ZoneRoute; +0x14.. beyond: noise
- AI batch: 903 run, 859 VALIDATED, 44 FAILED, all framederef (41 noise by reads.py, 3 unknown -> noise by hand); no value diff.
  Spot checks of reads.py "noise": Script_TriggerPos 0x0002B5AB writes its Vec3 result (no read); FightCom::SlotOffset same.
- Actors:
  - 0x000AFEA3 Actor_UpdatePhysics (value diff, seeds 28/37/56): Actor_UpdateFree (inlined) `drop` is uninitialised in the
    original before frame 2 (source comment says so); the reconstruction uses 0.0f. With the fill the original's
    m_pos.y / sweep `to.y` = 0xA7A7A7A7 (the stale value), the reconstruction's 0 / 0.1f. ARTEFACT (original reads its
    own uninitialised local; C++ cannot leave it uninitialised without UB)
- Actors batch: 639 (2 TIMEOUT at 300 s: 0x000B65AB, 0x000B4989), 13 FAILED: 12 framederef noise by reads.py, 1 unknown
  (0x000BEEC7 SX3Critter_Smith::UpdateOrientation: Vec3 [ebp+0x48] (12 bytes) as ECX of Vec3_HeadingZDegrees; +0xC beyond: noise),
  1 value diff (0x000AFEA3 above, artefact)
- Anim:
  - 0x00066CB8 LTFFile::Load: "read" by reads.py is a flow-insensitivity artefact: Text_ParseInt 0x0004C945 writes *out
    first (0x0004C978 jmp 0x0004C998 `mov [edi], eax`) before its loop reads it; the caller's [ebp-0x1c] holds the previous
    loop iteration's value: noise
  - 0x00073EC5 SkAI_BuildPose: Mat4_ToEulerDegrees writes its Vec3 out with movsd (12 bytes, no read); Mat4_FromQuatTrans
    arg1 (Vec3) +0x18 beyond; Sk_SampleQuatTrack4 arg1 (quaternion out, 16 bytes) +0x28 beyond: noise
  - 0x000803C3 SkAI_UpdateCrowd: `SkAI* found[3]` to SkAI_FindActorsInRange; the callee reads out[j] only for j < count
    (entries it wrote) and writes out[i]; the original's bytes are stale from the previous use: noise
  - 0x001770B1 sgShader_Skeleton::Setup: `f32 c[8]` (0x20 bytes) to D3DDevice_SetVertexShaderConstantNotInline (EDX,
    8 dwords); +0x20 beyond: noise
  - 0x001776CE sgShader_1Bone_NM_Pass2 vf02: 1 constant (16 bytes) at [ebp-0x14] to SetVertexShaderConstant; +0x10 beyond: noise
  - TIMEOUT 0x0007AF15 (rerun later)
  - 0x000760AD SkAI_UpdateSkeleton: quaternion [ebp-0x54] is the ECX output of Quat_FromMat4 0x00067D16 (stubbed; writes it
    in reality, edi = ecx) and then read by SkMat3_FromQuat: original's bytes stale: noise (out-param of an earlier stubbed call)
- Anim batch: 230 (1 TIMEOUT 0x0007AF15), 17 FAILED framederef: 11 noise by reads.py, 6 by hand; no value diff.
- Camera batch: 178, 8 FAILED: 7 framederef noise (reads.py), 1 value diff:
  - 0x00055471 CFollowCamera2::Update (seed 3): uninit.py: the original reads [ebp+0x28..0x30] (`w`) uninitialised at
    0x00055FC1/0x00055FC6/0x00055FD5 (written only at 0x00055B31 on another path); the reconstruction sets w = 0
    (source comment: "the second test reads `w` without it being set"); no uninitialised read in the reconstruction.
    ARTEFACT (original reads its own uninitialised local)
- Scripts:
  - 0x00019F90 B7_LibraryMuseum_Condition (seed 5): uninit.py: the original reads entry-0x8 uninitialised at 0x0001A06A
    (`near`, set only when a 0x13 actor exists; the source says "original: uninitialized", the reconstruction uses NULL);
    with the fill the original goes on to Vec3_Length and returns 1. ARTEFACT (original reads its own uninitialised local)
- Scripts batch: 900, 25 FAILED: all framederef noise (reads.py), 1 of them also the value diff 0x00019F90 (artefact).
- 0x5C plain pass, Havok: 1400 (2 TIMEOUT: 0x00186970, 0x00187960 welders, runaway on the welder's uninitialised floats),
  2 FAILED = the same two artefacts as with 0xA7 (0x001BC3F0, 0x001BCBF0).
- Rest:
  - 0x0003D884 CLoadSaveManager::Update_MemCardLoadCheck (framederef, reads.py "read" at +4): QueueMessage 0x0003CB7F copies
    both words of the 8-byte LoadSaveMessage. The original never assigns the args either (`mov eax,[ebp-4]; mov [ebp-8],eax;
    lea eax,[ebp-8]`): MSVC put the message at [ebp-8] so that its unassigned args word is the `error` local at [ebp-4];
    the queued args are the error code's halves in the original, the reconstruction's `raw[1]` is uninitialised (source:
    "arguments are not initialised by the original"). They reach ShowStaticPopup_000F88E7 as format arguments of the error
    texts. ARTEFACT by the rule (no store in the original's code); noted for the port. (Update_MemCardLoad 0x0003CEF9,
    request 5, also leaves the args unassigned: `mov [ebp-8], ebx`; [ebp-4] is not `error` there; no difference in the sweep)
  - 0x000DA136 CAudioManBack::downloadDSPImage: IDirectSound_DownloadEffectsImage arg4 = ppImageDesc `lea ecx,[ebp-0x10]`
    (one pointer out); +4 beyond (arg3, the DSEFFECTIMAGELOC at [ebp-0x18], is set in both): noise
- F_ecx (79 functions of Havok/physics/AI calling a callee whose ECX use the first scan missed): 62 VALIDATED, 17 FAILED,
  all framederef noise by reads.py
  - 0x000CCDC4 CNP3::loadWADSequences: CDiskManFront::getFileSize(name, &size) with size = [ebp-8] (4 bytes); +4 beyond: noise
  - 0x00138844 Louie_FormatTextPath: `char key[] = "\\Text\\"` (7 bytes, movsd+movsw+movsb) to strstr; +7 beyond: noise
  - 0x0014BC92 SX3ResourceManager::GetStreamData (value diff: original returned / reconstruction timeout, seeds 1/4/5):
    sprintf(suffix, ".hdr_%d", 5) is stubbed, so `char suffix[0x10]` stays the fill in both builds; the executed strcat
    0x001FA1E0 then appends until the first 0 byte beyond it: in the original's frame after 0x10 bytes (the next locals),
    in the reconstruction's after a long run of fill (uninit.py: the CRT's reads at 0x001FA27C of entry-0x24..0x2C in the
    original, entry-0x114..0x120 in the reconstruction), overrunning `path`. ARTEFACT (stubbed sprintf; both builds read the
    same uninitialised buffer, its extent differs with the layout)
  - 0x0014448A LouieKeyframe::Serialise: sfSerialiser::SerialiseInt(&count [ebp-0xc] (4 bytes)); +4 beyond: noise
  - 0x0015348F MeshMender::FixCylindricalWrapping: MMTree<u32> (0xC bytes: comp, head, size) at [ebp-0x38] to _Init / _Tidy;
    +0x14.. beyond: noise
  - 0x00157966 mgDisplayGame::SetViewport: 16-byte viewport at [ebp-0x14] to a virtual (`call [eax+0xc4]`); +0x10 = [ebp-4] beyond: noise
  - 0x0016DC6F sgProcessMasterObject: sgPackPosition's hidden result [ebp-0x34] (sgPackedPosition, written by the callee); +0x10 beyond: noise
  - 0x0017346F sgShader_Background vf02: D3DDevice_SetPixelShaderConstant(0, c, 1): one constant (16 bytes) at [ebp-0x14]; +0x10 beyond: noise
  - 0x0015529B FindSaveGame_Internal PARTIAL (92 %, 11 inconclusive): both builds alike (passes); the paths depend on stack contents read by both
- Rest batch: 5537 run (lazy-page limit 2048 from about 0x0004xxxx on), 5474 VALIDATED, 1 PARTIAL, 62 FAILED: 61 framederef
  (52 noise by reads.py, 9 by hand incl. the LoadSaveManager message), 1 value diff (GetStreamData, artefact)
- Timeout reruns (first 64/128 seeds checked meanwhile):
  - 0x0007AF15 SkAI_RunEvents: SkAI_FindActorsInRange's `found` array +0x28 beyond: noise
  - 0x000B65AB SX2AnimPlayerCallback: AddBodiesInSphere(&centre [ebp-0x44]) +0x18.. beyond; Actor_FindPickup(&pos [ebp-0x2c],
    a Vec3 set by the three movss) +0x10 beyond: noise
  - 0x0007AF15 SkAI_RunEvents (full 16,384 seeds: FAILED, framederef only in the shown seeds): also CNP3::play's handle out
    `&[ebp+8]` (4 bytes, `or [ebp+8], -1`) +0x2C beyond; Vec3_RotateYApprox ECX = Vec3 [ebp-0xc] +0xC beyond: noise
