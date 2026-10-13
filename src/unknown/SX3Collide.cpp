// SX3Collide.cpp - swept-sphere collision: a collider moves from start to end;
// the level query (SXCollisionWorld::Sweep) reports the first hit, and each
// step slides the remaining movement along the hit surface.
// See SX3Collide.h for what is known and what is hypothesis.
#include "SX3Collide.h"

#include <pon/crt.h>

#include "GamePointers.h"
#include "SXAlloc.h"

// Draws a sweep when DebugSettings::drawCollision is set; compiled out of this
// build (empty function), the call remains.
void DebugDrawSweep(int kind, const Vec3* start, const Vec3* end, int a4, f32 size);
PON_REF(0x00023ECD, &DebugDrawSweep);

// Collision statistics, in the platform interface (struct at 0x002EEC88).
extern s32 g_statSweeps;
PON_REF(0x002EF6CC, &g_statSweeps);
extern s32 g_statSphereSweeps;
PON_REF(0x002EF6D8, &g_statSphereSweeps);
extern s32 g_statRaySweeps;
PON_REF(0x002EF6DC, &g_statRaySweeps);

PON_DATA(0x002F2F30) s32 g_sweepIterations;        // steps taken by the last sweep
PON_DATA(0x002F2F38) SX3Collide g_defaultCollide;  // used when a sweep gets no collider

// ---- test fixtures ---------------------------------------------------------------
// A collider passed as the first pointer argument (0x40000100).
// PON_FIXTURE collider: poke=0x400001C8:{0|0x3F800000|0x40000000} poke=0x400001CC:{0x3F800000|0x3F000000|0}
// PON_FIXTURE collider: poke=0x400001A4:{0x3F800000|0x3F000000|0x7FC00000|0xBF350481|0x3F350481|0x3F350480}
// PON_FIXTURE collider: poke=0x400001BC:{0|2|4|6} poke=0x400001C0:{0x3F800000|0x41200000}

// PON_TEST: ret=ptr
PON_FUNC(0x00046D8A) SX3Collide* SX3Collide_GetDefault() {
    return &g_defaultCollide;
}

// PON_TEST: args=float ret=ptr
PON_FUNC(0x00046D90) SX3Collide* SX3Collide_Create(f32 value) {
    SX3Collide* c = (SX3Collide*)g_pfnAlloc(sizeof(SX3Collide), "SX3Collide");
    memset(c, 0, sizeof(SX3Collide));
    c->store = (SX2StoreColData*)g_pfnAlloc(sizeof(SX2StoreColData), "SX2StoreColData");
    memset(c->store, 0, sizeof(SX2StoreColData));
    c->store->m_00 = value;
    c->skin = 1.0f;
    return c;
}

// PON_TEST: args=ptr ret=void poke=0x400001F0:{0|0x40800100} poke=0x40800124:{0|0x41000000}
PON_FUNC(0x00046DF1) void SX3Collide_Destroy(SX3Collide* c) {
    if (c->store) {
        if (c->store->m_24) {
            g_pfnFree(c->store->m_24);
            c->store->m_24 = NULL;
        }
        g_pfnFree(c->store);
        c->store = NULL;
    }
    g_pfnFree(c);
}

// Bounding box of the part of the sweep up to fraction t, grown by radius + 3.
// PON_TEST: args=ptr,float ret=void use=collider
PON_FUNC(0x00046E37) void SX3Collide_ComputeBounds(SX3Collide* c, f32 t) {
    c->boxMin = c->start;
    c->boxMax = c->end;
    if (t < 1.0f) {
        Vec3_Sub(&c->boxMax, &c->boxMin);
        Vec3_Scale(&c->boxMax, t);
        Vec3_Add(&c->boxMax, &c->boxMin);
    }
    if (c->boxMin.x > c->boxMax.x) {
        c->boxMin.x = c->boxMax.x;
        c->boxMax.x = c->start.x;
    }
    if (c->boxMin.y > c->boxMax.y) {
        c->boxMin.y = c->boxMax.y;
        c->boxMax.y = c->start.y;
    }
    if (c->boxMin.z > c->boxMax.z) {
        c->boxMin.z = c->boxMax.z;
        c->boxMax.z = c->start.z;
    }
    if (c->radius != 0.0f) {
        f32 grow = c->radius + 3.0f;
        c->boxMin.x -= grow;
        c->boxMin.y -= grow;
        c->boxMin.z -= grow;
        c->boxMax.x += grow;
        c->boxMax.y += grow;
        c->boxMax.z += grow;
    }
}

// PON_TEST: args={0|0x40000100},ptr,ptr,float ret=ptr use=collider
PON_FUNC(0x00046F44) SX3Collide* SX3Collide_Begin(SX3Collide* c, const Vec3* start, const Vec3* end, f32 radius) {
    if (c == NULL) {
        c = &g_defaultCollide;
        g_defaultCollide.store = NULL;
        g_defaultCollide.skin = 1.0f;
    }
    c->firstHit[2] = 0;
    c->hit[2] = 0;
    c->hit[0] = 0;
    c->flags = 0;
    c->firstT = -1.0f;
    c->start = *start;
    c->end = *end;
    c->radius = radius;
    SX3Collide_ComputeBounds(c, 1.0f);
    x87 length = Vec3_DirLength(&c->start, &c->end, &c->dir);
    c->length = (f32)length;
    Vec3_MulAdd(&c->center, &c->start, &c->dir, (f32)(length * 0.5f));
    c->boundRadius = c->length * 0.5f + radius;
    return c;
}

// After the level query: advance to the hit, remove the normal component from
// the direction, remember the first hit and the first wall/floor normals, and
// aim at what is left of the movement.
// PON_TEST: args=ptr,ptr,{0|1|2|3} ret=void seeds=256 use=collider execute=0x001F9F1B
// PON_TEST: poke=0x40100100:{-1|0|1|2}
PON_FUNC(0x0004702F) void SX3Collide_Step(SX3Collide* c, s32* iteration, s32 maxIterations) {
    if (c->t == 1.0f) {
        c->start = c->end;
        (*iteration)++;
        return;
    }
    f32 advance = c->length * c->t - c->skin;
    if (advance > 0.0f)
        Vec3_AddScaled(&c->start, &c->dir, advance);
    Vec3_Normalize(&c->normal);
    x87 along = Vec3_Dot(&c->dir, &c->normal);
    c->dir.x = (f32)(c->dir.x - along * c->normal.x);
    c->dir.y = (f32)(c->dir.y - along * c->normal.y);
    c->dir.z = (f32)(c->dir.z - along * c->normal.z);
    if (*iteration == -1) {
        c->firstT = c->t;
        c->firstHit[0] = c->hit[0];
        c->firstHit[1] = c->hit[1];
        c->firstHit[2] = c->hit[2];
        c->firstHitPos = c->start;
        c->firstHitNormal = c->normal;
        c->firstHitDir = c->dir;
    }
    // Steep surface (wall). MSVC compiled `fabs(y) < 0.7071f` with `jb`, which
    // also takes this branch when y is NaN.
    if (!(fabs(c->normal.y) >= 0.7071f)) {
        if (!(c->flags & 4))
            c->wallNormal = c->normal;
        c->flags |= 5;
    } else {
        if (!(c->flags & 2))
            c->floorNormal = c->normal;
        c->flags |= 3;
    }
    if (maxIterations != 0) {
        Vec3_MulAdd(&c->end, &c->start, &c->dir, (1.0f - c->t) * c->length);
        Vec3_Add(&c->end, &c->normal);
    }
    (*iteration)++;
    if (*iteration != maxIterations) {
        SX3Collide_ComputeBounds(c, 1.0f);
        x87 length = Vec3_DirLength(&c->start, &c->end, &c->dir);
        c->length = (f32)length;
        Vec3_MulAdd(&c->center, &c->start, &c->dir, (f32)(length * 0.5f));
        c->boundRadius = c->length * 0.5f + c->radius;
    }
}

// Sweeps a sphere of `radius` (0: a ray) from *start towards *end, sliding
// along what it hits, for at most maxIterations steps; writes the final
// position back to *start and the final target to *end.
// PON_TEST: args=ptr,ptr,float,int,int,{1|2|3},{0|0x40600100},int,int ret=ptr seeds=256
// PON_TEST: execute=0x00046F44 out=0x001032EE:0@0xCC:{0x3F800000|0x3F000000|0} out=0x0004702F:1:{0|1|2|3}
// PON_TEST: poke=0x002EF594:0x40800000 poke=0x40800180:{0|1} poke=0x002EEC54:0x40900000 poke=0x409001BC:0x40A00000
// PON_TEST: poke=0x40100000:{0|0x3F800000} poke=0x40000100:{0|0x3F800000}
PON_FUNC(0x00047263) SX3Collide* SX3Collide_Sweep(Vec3* start, Vec3* end, f32 radius, int a4, int a5,
                                                  s32 maxIterations, SX3Collide* c, int a8, int a9) {
    if (g_debugSettings->drawCollision)
        DebugDrawSweep(1, start, end, 0, 5.0f);
    s32 iteration = -1;
    c = SX3Collide_Begin(c, start, end, radius);
    g_sweepIterations = 0;
    g_statSweeps++;
    if (radius == 0.0f)
        g_statRaySweeps++;
    else
        g_statSphereSweeps++;
    do {
        c->t = 1.0f;
        if (c->start.x != c->end.x || c->start.y != c->end.y || c->start.z != c->end.z)
            g_gamePointers->collisionWorld->Sweep(c, start, end, a8, a9);
        SX3Collide_Step(c, &iteration, maxIterations);
    } while (c->t != 1.0f && iteration != maxIterations);
    g_sweepIterations = iteration;
    *start = c->start;
    *end = c->end;
    return c;
}
