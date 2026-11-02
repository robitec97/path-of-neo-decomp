// hkSolveStep.cpp - Havok library (hkdynamics): the solver step of a
// simulation island with constraints (0x001B5D30-0x001B60CC).
//
// Library code reconstructed from the binary (no RTTI). The island's
// integrate (0x001B08E0) calls it (cdecl, nine arguments) when the island has
// constraints. It lays the solver's data out in the hkSolverBuffer singleton's
// buffer (instance 0x003969EC, marked in use meanwhile): a zero accumulator for
// the fixed world, one per motion (motion slot 3; the motion's +8 keeps its
// block's offset), a type 3 end marker and room up to 0x90 + the island's
// accumulator bytes (+0x14); then the Jacobians (+0x0C bytes; constraint slot
// 9 writes them through an {Jacobians, schemas} cursor), the impulses (+0x18
// dwords + 8 bytes, zeroed) and the schemas (+0x10 bytes, ended by 0x400).
// What does not fit goes to one block of hkMemory's stack: everything, the
// impulses and schemas only, or those and the Jacobians from the point where
// fewer than +8 bytes (the largest constraint's) are left in the buffer.
// Then the solver 0x0020D040 runs, the timer value "MiNumJacobians" records
// the row count, and on success each motion takes its velocities back and
// integrates (motion slot 4 with the solver info's +0x20 scale). Names are
// hypotheses (docs/findings/hkSolve.md, hkSolverBuffer.md, hkSimulationIsland.md).
#include "havok/hkdynamics/motion/hkMotions.h"

// ---- the data -----------------------------------------------------------------------------------
// The solver buffer singleton (src/havok/hkconstraintsolver/hkSolverBuffer.cpp).
struct hkSolverBufferView {
    const void* m_vtable;   // 0x00
    u16 m_memSizeAndFlags;
    s16 m_referenceCount;
    u8* m_buffer;           // 0x08
    s32 m_bufferSize;       // 0x0C
    u8 m_inUse;             // 0x10
};
extern hkSolverBufferView* g_hkSolverBufferInstance_003969EC;
PON_REF(0x003969EC, &g_hkSolverBufferInstance_003969EC);

// The bodies of a constraint (hkConstraint +0x0C / +0x10, SX2Constraints.h).
struct hkConstraintBodiesView {
    u8 m_00[0x0C];
    hkEntity* m_entityA;   // 0x0C
    hkEntity* m_entityB;   // 0x10
};

// What constraint slot 9 reads (the step's argument 2: the accumulators of
// the two bodies, then the builder's own parameters) and writes through.
struct hkJacobianBuildInput {
    hkSolverBody* m_bodyA;
    hkSolverBody* m_bodyB;
};
struct hkJacobianBuildOutput {
    u8* m_jacobians;
    u8* m_schemas;
};

// The solver's parameters (the step's argument 1; hkSolve.cpp).
struct hkSolverStepInfo {
    u8 m_00[0x20];
    f32 m_integrateScale;   // 0x20: motion slot 4's velocity scale
};

// The solver (src/havok/hkconstraintsolver/hkSolve.cpp, cdecl): 1 on success.
int hkSolveConstraints_0020D040(hkSolverStepInfo* info, u8* schemas, hkSolverBody* accumulators, u32* impulses);
PON_REF(0x0020D040, &hkSolveConstraints_0020D040);

// The timer value name.
extern const char g_hkTimerMiNumJacobians_002B33A4[];   // "MiNumJacobians"
PON_REF(0x002B33A4, &g_hkTimerMiNumJacobians_002B33A4);

// A block of hkMemory's stack (16-byte multiples): its current chunk when
// it fits, else from slot 9.
static inline u8* hkStepStackAlloc(int nbytes) {
    hkMemory* mem = g_hkMemory_0037B1A0;
    int aligned = (nbytes + 15) & ~15;
    if (aligned > mem->m_stackFree)
        return (u8*)mem->allocateStack(aligned);
    u8* p = mem->m_stackCurrent;
    mem->m_stackCurrent = p + aligned;
    mem->m_stackFree -= aligned;
    return p;
}

static inline hkRigidMotionSlots* hkStepMotion(hkEntity* entity) {
    return (hkRigidMotionSlots*)entity->m_motion;
}
static inline hkRigidMotion* hkStepMotionData(hkEntity* entity) {
    return (hkRigidMotion*)entity->m_motion;
}

// ---- test fixtures --------------------------------------------------------------------------------
// The step info, solver info (scale), the build input, gravity; the island's
// sizes (+8 largest constraint, +0xC Jacobian bytes, +0x10 schema bytes, +0x14
// accumulator bytes, +0x18 rows); the solver buffer (big enough or not);
// hkMemory with room on its stack or not; two entities with fixed motions
// (vftable 0x002B3228: slots 3 / 4 run for real); two contact constraints
// (vftable 0x002B33C4: slot 9 0x001B6260 stubbed, its cursor advanced with out=).
// PON_FIXTURE step: poke=0x40100120:{0x3F800000|0x3F000000}
// PON_FIXTURE step: poke=0x40400108:{0x40|0x100} poke=0x4040010C:{0x60|0x200|0} poke=0x40400110:{0x20|0x40}
// PON_FIXTURE step: poke=0x40400114:{0x80|0x100} poke=0x40400118:{2|0|5}
// PON_FIXTURE step: poke=0x003969EC:0x4D800000 poke=0x4D800008:0x4D810000 poke=0x4D80000C:{0x4000|0x100|0x200|0x80|0x10|0x2C0}
// PON_FIXTURE step: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C poke=0x4E000008:0x4E100000
// PON_FIXTURE step: poke=0x4E00000C:{0x1000|0x10|0} poke=0x4E000014:{0|0x4E100000|0x4E200000}
// PON_FIXTURE step: poke=0x40500100:0x40600100 poke=0x40500104:0x40610100 poke=0x4060013C:0x40700100 poke=0x4061013C:0x40710100
// PON_FIXTURE step: poke=0x40700100:0x002B3228 poke=0x40710100:0x002B3228 poke=0x40700108:{0x80|0|0x100} poke=0x40710108:{0x100|0x80}
// PON_FIXTURE step: execute=0x001B4BA0 execute=0x001B4AC0
// PON_FIXTURE step: poke=0x40800100:0x40900100 poke=0x40800104:0x40910100 poke=0x40900100:0x002B33C4 poke=0x40910100:0x002B33C4
// PON_FIXTURE step: poke=0x4090010C:0x40600100 poke=0x40900110:0x40610100 poke=0x4091010C:0x40610100 poke=0x40910110:0x40600100
// PON_FIXTURE step: deref=0x001B6260:0:8 deref=0x001B6260:1:8
// PON_FIXTURE step: out=0x001B6260:1@0:{0x4D810400|0xFFFFFFF0|0x4D814000} out=0x001B6260:1@4:{0x4D820000|0x4D820100}
// PON_FIXTURE step: stub=0x0020D040:{1|0|1} poke=0x003969DC:0x4D600000 poke=0x003969E0:{0x4D700000|0x4D600000}

// The solver step (cdecl).
// PON_TEST: args=0x40000100,0x40100100,0x40200100,0x40300100,0x40400100,0x40500100,{0|1|2},0x40800100,{0|1|2}
// PON_TEST: ret=void seeds=200 use=step
PON_FUNC(0x001B5D30) void hkSolveStep_001B5D30(const hkStepInfo& info, hkSolverStepInfo* solverInfo,
                                              hkJacobianBuildInput* in, const hkVector4& gravity,
                                              hkSimulationIsland* island, hkEntity** entities, int numEntities,
                                              hkConstraint** constraints, int numConstraints) {
    u8* stackBlock = NULL;
    u8* jacobianOverflow = NULL;
    hkSolverBufferView* buffer = g_hkSolverBufferInstance_003969EC;
    buffer->m_inUse = 1;
    u8* start = buffer->m_buffer;
    int impulseBytes = island->m_18 * 4 + 8;
    u8* end = start + g_hkSolverBufferInstance_003969EC->m_bufferSize;
    u8* base = start;
    u8* jacobians;
    u8* jacobianLimit;
    u8* impulses;
    u8* schemas;
    for (;;) {
        jacobians = base + island->m_14 + 0x90;
        jacobianLimit = jacobians + island->m_0C;
        u8* cursor = jacobianLimit;
        for (;;) {
            impulses = cursor;
            schemas = impulses + impulseBytes;
            u8* need = schemas + island->m_10 + 4;
            if (need <= end)
                goto fits;
            if (jacobians >= end) {
                // Nothing fits: all of it on the stack.
                int total = need - start;
                stackBlock = hkStepStackAlloc(total);
                end = stackBlock + total;
                base = stackBlock;
                break;
            }
            if (jacobianLimit < end) {
                // The impulses and schemas on the stack.
                int size = island->m_10 + impulseBytes + 4;
                stackBlock = hkStepStackAlloc(size);
                end = stackBlock + size;
                cursor = stackBlock;
                continue;
            }
            // The Jacobians continue on the stack where the buffer runs short.
            int overflowBytes = 2 * island->m_08 - (int)end + island->m_0C + (int)jacobians;
            int size = island->m_10 + overflowBytes + impulseBytes + 4;
            stackBlock = hkStepStackAlloc(size);
            jacobianLimit = end - island->m_08;
            end = stackBlock + size;
            jacobianOverflow = stackBlock;
            cursor = stackBlock + overflowBytes;
        }
    }
fits : {
    hkSolverBody* fixedBody = (hkSolverBody*)base;
    fixedBody->m_type = 2;
    fixedBody->m_invInertiaAndMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    fixedBody->m_linearVelocity.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    fixedBody->m_angularVelocity.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    fixedBody->m_centerOfMass.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    fixedBody->m_matrix.m_col[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    fixedBody->m_matrix.m_col[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    fixedBody->m_matrix.m_col[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkSolverBody* firstMotionBody = fixedBody + 1;
    hkSolverBody* body = firstMotionBody;
    hkEntity** entitiesEnd = entities + numEntities;
    for (hkEntity** e = entities; e < entitiesEnd; e++) {
        hkRigidMotion* motion = hkStepMotionData(*e);
        u32 offset = (u8*)body - base;
        if (motion->m_08 != offset)
            motion->m_08 = offset;
        body = hkStepMotion(*e)->exportToSolver(info, gravity, body);
    }
    body->m_type = 3;

    hkJacobianBuildOutput out;
    out.m_jacobians = jacobians;
    u8* limit = jacobianLimit;
    hkConstraint** constraintsEnd = constraints + numConstraints;
    out.m_schemas = schemas;
    for (hkConstraint** c = constraints; c < constraintsEnd; c++) {
        hkConstraintBodiesView* bodies = (hkConstraintBodiesView*)*c;
        hkRigidMotion* motionB = hkStepMotionData(bodies->m_entityB);
        in->m_bodyA = (hkSolverBody*)(base + hkStepMotionData(bodies->m_entityA)->m_08);
        in->m_bodyB = (hkSolverBody*)(base + motionB->m_08);
        if (!(out.m_jacobians < limit)) {
            out.m_jacobians = jacobianOverflow;
            limit = (u8*)-1;
        }
        (*c)->vf09(in, &out);
    }
    *(u32*)out.m_schemas = 0x400;
    for (int i = 0; i < island->m_18; i++)
        ((u32*)impulses)[i] = 0;
    int solved = hkSolveConstraints_0020D040(solverInfo, schemas, (hkSolverBody*)base, (u32*)impulses);
    char* p = g_hkMonitorStreamCurrent_003969DC;
    if (p < g_hkMonitorStreamEnd_003969E0) {
        *(const char**)p = g_hkTimerMiNumJacobians_002B33A4;
        *(f32*)(p + 4) = (f32)island->m_18;
        g_hkMonitorStreamCurrent_003969DC = p + 8;
    }
    if (solved == 1) {
        f32 scale = solverInfo->m_integrateScale;
        body = firstMotionBody;
        for (hkEntity** e = entities; e < entitiesEnd; e++)
            body = hkStepMotion(*e)->importFromSolver(info, scale, body);
    }
    g_hkSolverBufferInstance_003969EC->m_inUse = 0;
    if (stackBlock != NULL) {
        hkMemory* mem = g_hkMemory_0037B1A0;
        int size = (end - stackBlock + 15) & ~15;
        if (size == 0 || (stackBlock != mem->m_stackData && mem->m_stackData != 0)) {
            mem->m_stackCurrent -= size;
            mem->m_stackFree += size;
        } else {
            mem->deallocateStack(stackBlock, size);
        }
    }
}
}
