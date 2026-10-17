// SX3WeatherSystem.h - the weather system base class SX3WeatherSystem and its boxes
// (Z:\M3\Code\Matrix\Shared\Rendering\SX3WeatherSystem.cpp, 0x000AB706-0x000AB992).
//
// RTTI SX3WeatherSystem (vftable 0x00288FF8: slot 0 a `return 0` with five arguments, slot 1
// the folded empty function 0x00023ECD) is the base of sgWeatherSystem (SG/SG_WeatherSystem.h),
// the only kind SX3WeatherSystem.cpp creates. SX3WeatherSystem.cpp keeps up to 16 systems and adds
// the boxes (triggers) the weather fills; sgWeatherSystem sizes the box array, culls and draws.
// Member names are descriptive (hypotheses).
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

class sgWeatherSystem;   // SG/SG_WeatherSystem.h

// A box (min, max) of a trigger the weather fills.
struct SX3WeatherBox {
    Vec3 min;
    Vec3 max;
};
PON_SIZE(SX3WeatherBox, 0x18);

class SX3WeatherSystem {
public:
    SX3WeatherSystem() {}
    ~SX3WeatherSystem();                                       // 0x000AB70B (not virtual; sgWeatherSystem's 0x001711DE jumps here)
    // 0: 0x000AB706 (return 0). A BOOL: both slot bodies set all of EAX (`xor eax, eax`;
    // sgWeatherSystem's 1 through `mov eax, edi`) and the RIM command tests EAX.
    virtual BOOL Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5);
    virtual void Draw();                                       // 1: 0x00023ECD (empty)

    SX3WeatherBox* AddBox(Vec3 min, Vec3 max);                 // 0x000AB732
    void SetDepthRange(f32 nearDist, f32 farDist);             // 0x000AB7E3
    void SetParams(Vec3 scale, s32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g);   // 0x000AB8DD (empty)

    s32 m_particles;       // 0x04: 2000 (hypothesis: particles per volume before scaling)
    s32 m_maxParticles;    // 0x08: 20000
    void* m_0C;            // 0x0C: freed by the destructor (sgWeatherSystem::Start clears it)
    f32 m_near;            // 0x10: set by the RIM command (its params[11]) after Start
    f32 m_far;             // 0x14: params[12]
    f32 m_radius;          // 0x18: far * sqrt(3)
    f32 m_diagonal;        // 0x1C: of the last box
    u32 m_boxCount;        // 0x20
    u32 m_boxCapacity;     // 0x24
    u8 m_28[4];
    f32 m_nearDepth;       // 0x2C: z / w of the near distance
    f32 m_farDepth;        // 0x30
    SX3WeatherBox* m_boxes;    // 0x34: freed by the destructor
    u32 m_started;         // 0x38: 1 after sgWeatherSystem::Start
};
PON_SIZE(SX3WeatherSystem, 0x3C);
PON_OFFSET(SX3WeatherSystem, m_particles, 0x04);
PON_OFFSET(SX3WeatherSystem, m_0C, 0x0C);
PON_OFFSET(SX3WeatherSystem, m_near, 0x10);
PON_OFFSET(SX3WeatherSystem, m_boxCount, 0x20);
PON_OFFSET(SX3WeatherSystem, m_nearDepth, 0x2C);
PON_OFFSET(SX3WeatherSystem, m_boxes, 0x34);
PON_OFFSET(SX3WeatherSystem, m_started, 0x38);

// The weather systems (0x00306970, count 0x003069B0).
void SX3WeatherSystem_FreeAll();                 // 0x000AB8E0 (SX2Game's unload)
// UpdateAll's only caller (mgDisplayGame::UpdateWeather 0x0015A59B) pushes the frame step, which
// the body never reads: an unused float parameter (cdecl, the caller pops it).
void SX3WeatherSystem_UpdateAll(f32 frameStep);  // 0x000AB91F: SetDepthRange, then Draw (slot 1)
sgWeatherSystem* SX3WeatherSystem_Create();      // 0x000AB960
