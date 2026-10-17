// SG_WeatherSystem.h - the SG weather system sgWeatherSystem
// (Z:\M3\Code\SG\SG_WeatherSystem.cpp, 0x001711DE-0x00171943).
//
// RTTI sgWeatherSystem : SX3WeatherSystem (vftable 0x00289004: slot 0 Start, slot 1 Draw
// "sgWeatherSystem::Draw()"); created by SX3WeatherSystem.cpp (0x000AB960, 0x3C bytes, only
// the vptr is set). Names are descriptive (hypotheses) except Draw.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/Rendering/SX3WeatherSystem.h"

class sgWeatherSystem : public SX3WeatherSystem {
public:
    sgWeatherSystem() {}
    ~sgWeatherSystem();                                        // 0x001711DE (not virtual)
    virtual BOOL Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5);   // 0: 0x0017149E
    virtual void Draw();                                       // 1: 0x00171570
    // 0 outside (beyond the range or behind one frustum plane), 1 crossing, 2 inside.
    s32 ClassifyBox(u32 index);                                // 0x001711E9
};
PON_SIZE(sgWeatherSystem, 0x3C);
