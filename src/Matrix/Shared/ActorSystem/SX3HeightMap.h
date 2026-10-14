// SX3HeightMap.h - Z:\M3\Code\Matrix\Shared\ActorSystem\SX3HeightMap.cpp
// (__FILE__ of the height-data allocation in Serialise 0x000C03AD).
//
// observed: 0x28 bytes (SX3Critters.cpp allocates it with line 0xD06 and loads
// "Levels\<level>.hmap"). A grid of 16-bit heights over the XZ rectangle
// centred on m_pos with size m_range; heights are sample * (1/65535) * m_range.y
// + m_pos.y. Field names are descriptive (from the serialiser labels).
#pragma once
#include <pon/pon.h>

#include "unknown/Vec3.h"

class sfSerialiser;

class SX3HeightMap {
public:
    Vec3 m_pos;            // 0x04: "World Position: " (centre in x/z, base height in y)
    Vec3 m_range;          // 0x10: "World Range: " (sizes; Load scales x and z by 0.5 after reading? see Load)
    s32 m_width;           // 0x1C: "Height Data Width: "
    s32 m_height;          // 0x20: "Height Data Height: "
    u16* m_data;           // 0x24: "Height Data: " (width * height samples)

    SX3HeightMap();                                   // 0x000C01D1
    virtual ~SX3HeightMap();                          // 0x000C0233 (slot 0: 0x000C0461)
    virtual void Load(const char* fileName);          // 0x000C02A3
    virtual void Save(const char* fileName);          // 0x000C033A
    virtual void Serialise(sfSerialiser* s);          // 0x000C03AD

    bool Contains(const Vec3* p);                     // 0x000C0243: inside the XZ rectangle (edges included)
    x87 GetSample(s32 x, s32 z);                      // 0x000C047D: clamped sample, scaled to 0..1
    x87 GetHeight(const Vec3* p, bool interpolate);   // 0x000C04C6: p->y outside the map
};
PON_SIZE(SX3HeightMap, 0x28);
