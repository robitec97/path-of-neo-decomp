// hkWorldCinfo.cpp - Havok dynamics library: the world's class functions and
// construction info (0x001AF6A0-0x001AF80F).
//
// One object: .rdata 0x002B2720-0x002B2CDB (the world construction info's
// enums and member table 0x002B2788, the cinfo function table 0x002B2928 with
// hkWorld's getOwnedFunc 0x001A7AA0, the member names and "hkWorld"). The
// ball and socket constraint's object follows (code 0x001AF810, .rdata
// 0x002B2CDC). hkWorldCinfo is the game's (Matrix/Shared/havok/SX2PhysicsLib.h;
// member names from the reflection strings).
#include "havok/hkdynamics/hkdynamics.h"

extern hkClass g_hkWorldClass_0037B57C;
PON_REF(0x0037B57C, &g_hkWorldClass_0037B57C);

// createFunc: a new world (memory class 0x2A, 0x260 bytes) for this library
// version (0x4F4C, checked by the constructor).
// PON_TEST: args=ptr ret=ptr poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x001AF6A0) void* hkWorld_createFunc(const void* info) {
    hkReferencedObject* mem = (hkReferencedObject*)g_hkMemory_0037B1A0->allocateChunk(0x260, HK_MEMCLASS_WORLD);
    mem->m_memSizeAndFlags = 0x260;
    return new (mem) hkWorld(*(const hkWorldCinfo*)info, 0x4F4C);
}

// getCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AF700) void hkWorld_getCinfoFunc(const void* object, void* info) {
    ((const hkWorld*)object)->getCinfo(*(hkWorldCinfo*)info);
}

// updateFromCinfoFunc.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001AF710) void hkWorld_updateFromCinfoFunc(void* object, const void* info) {
    ((hkWorld*)object)->updateFromCinfo(*(const hkWorldCinfo*)info);
}

// Slot 3: the class description (hkClass "hkWorld", 0x0037B57C).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AF720) const hkClass* hkWorld::getClassType() {
    return &g_hkWorldClass_0037B57C;
}

// The defaults: gravity -9.8 along y, simulation islands, a broad phase query
// size of 1024 over +-500 with no markers, solver tau 0.6, damping 1, 4
// iterations, no backstepping, the collision tolerances and agent settings,
// deactivation with periods 0.2 / 10.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001AF730) hkWorldCinfo::hkWorldCinfo() {
    m_gravity.m_quad = (hkQuadReal){0.0f, -9.8f, 0.0f, 0.0f};
    m_broadPhaseQuerySize = 0x400;
    m_enableSimulationIslands = 1;
    m_broadPhaseMin.m_quad = (hkQuadReal){-500.0f, -500.0f, -500.0f, 0.0f};
    m_broadPhaseMax.m_quad = (hkQuadReal){500.0f, 500.0f, 500.0f, 0.0f};
    m_broadPhaseNumMarkers = 0;
    m_enableBackstepping = 0;
    m_cullPenetratingPoints = 0;
    m_convexManifoldDriftTolerance = 0.2f;
    m_highFrequencyDeactivationPeriod = 0.2f;
    m_solverTau = 0.6f;
    m_solverDamp = 1.0f;
    m_solverIterations = 4;
    m_backstepAllowPenetrationDepth = -0.03f;
    m_backstepIncrementalPenetration = 0.3f;
    m_minimumDivisibleDeltaTime = 0.001f;
    m_collisionTolerance = 0.1f;
    m_useTims = 1;
    m_convexManifoldWeldTolerance = 0.05f;
    m_convexWelderCullingPlaneTolerance = 0.01f;
    m_convexWelderAcosTolerance = 0.999f;
    m_boxBoxUseAggresiveCompletion = 1;
    m_iterativeLinearCastEarlyOutDistance = 0.01f;
    m_iterativeLinearCastMaxIterations = 20;
    m_enableDeactivation = 1;
    m_lowFrequencyDeactivationPeriod = 10.0f;
}

// initCinfoFunc: constructs the info in place (MSVC tests the pointer; the
// constructor is a tail jump).
// PON_TEST: args={0|ptr} ret=void
PON_FUNC(0x001AF800) void hkWorld_initCinfoFunc(void* info) {
    if (info != NULL)
        new (info) hkWorldCinfo;
}
