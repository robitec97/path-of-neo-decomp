// SX3Collide.h - swept-sphere collision state ("SX3Collide", 0x108 bytes) and
// the functions that move it through the level (0x00046D8A-0x00047390).
//
// The type names come from the allocation names "SX3Collide" and
// "SX2StoreColData"; function and member names are descriptive. The file name
// follows Shiny's convention and is a hypothesis.
#pragma once
#include <pon/pon.h>

#include "Vec3.h"

// Per-collider data allocated with each SX3Collide ("SX2StoreColData").
struct SX2StoreColData {
    f32 m_00;              // value given to SX3Collide_Create
    u8 m_04[0x20];
    void* m_24;            // freed with the collider
};
PON_SIZE(SX2StoreColData, 0x28);

struct SX3Collide {
    Vec3 boxMin;           // 0x00: bounds of the sweep (grown by radius + 3)
    u32 m_0C;
    Vec3 boxMax;           // 0x10
    u32 m_1C;
    Vec3 start;            // 0x20: current position
    u32 m_2C;
    Vec3 end;              // 0x30: target position
    u8 m_3C[0x1C];
    Vec3 dir;              // 0x58: unit direction start -> end
    Vec3 firstHitPos;      // 0x64: state at the first hit of a sweep
    Vec3 firstHitNormal;   // 0x70
    Vec3 wallNormal;       // 0x7C: first steep surface hit (|normal.y| < 0.7071)
    Vec3 floorNormal;      // 0x88: first flat surface hit
    Vec3 firstHitDir;      // 0x94
    Vec3 normal;           // 0xA0: contact normal written by the level query
    Vec3 center;           // 0xAC: middle of the sweep
    f32 boundRadius;       // 0xB8: half the length + radius
    u32 flags;             // 0xBC: 1 hit, 2 floor, 4 wall
    f32 length;            // 0xC0: |end - start|
    u32 m_C4;
    f32 radius;            // 0xC8
    f32 t;                 // 0xCC: fraction of the sweep before the hit, 1 = free
    u32 hit[3];            // 0xD0: hit details written by the level query
    f32 firstT;            // 0xDC: t of the first hit, -1 = none yet
    u32 firstHit[3];       // 0xE0: hit[] at the first hit
    f32 skin;              // 0xEC: distance kept from surfaces
    SX2StoreColData* store;  // 0xF0
    u8 m_F4[0x14];
};
PON_SIZE(SX3Collide, 0x108);
PON_OFFSET(SX3Collide, dir, 0x58);
PON_OFFSET(SX3Collide, normal, 0xA0);
PON_OFFSET(SX3Collide, flags, 0xBC);
PON_OFFSET(SX3Collide, t, 0xCC);
PON_OFFSET(SX3Collide, firstT, 0xDC);
PON_OFFSET(SX3Collide, store, 0xF0);

SX3Collide* SX3Collide_GetDefault();                                                    // 0x00046D8A
SX3Collide* SX3Collide_Create(f32 value);                                               // 0x00046D90
void SX3Collide_Destroy(SX3Collide* c);                                                 // 0x00046DF1
void SX3Collide_ComputeBounds(SX3Collide* c, f32 t);                                    // 0x00046E37
SX3Collide* SX3Collide_Begin(SX3Collide* c, const Vec3* start, const Vec3* end, f32 radius);  // 0x00046F44
void SX3Collide_Step(SX3Collide* c, s32* iteration, s32 maxIterations);                 // 0x0004702F
SX3Collide* SX3Collide_Sweep(Vec3* start, Vec3* end, f32 radius, int a4, int a5, s32 maxIterations,
                             SX3Collide* c, int a8, int a9);                            // 0x00047263
