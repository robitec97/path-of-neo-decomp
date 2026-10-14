// SX3HeightMap.cpp - Z:\M3\Code\Matrix\Shared\ActorSystem\SX3HeightMap.cpp
// (__FILE__ of the height-data allocation in Serialise 0x000C03AD).
// Functions 0x000C01D1-0x000C0616. See SX3HeightMap.h and docs/findings/SX3Critters.md.
//
// Bounds: SX3Critters.cpp ends with the manager update 0x000C008A; this file
// starts with the constructor 0x000C01D1 (the vftable 0x002897C0 opens its
// .rdata, followed by the serialiser labels and the path); the next file
// (.rdata with its own FLT_EPSILON / FLT_MAX / pi at 0x0028986C, "Loading
// 3D2-File %s") starts at 0x000C0617.
#include "SX3HeightMap.h"

#include "SF_FileSystem/SF_Serialiser.h"
#include "unknown/SXAlloc.h"

#define SX3HEIGHTMAP_FILE "Z:\\M3\\Code\\Matrix\\Shared\\ActorSystem\\SX3HeightMap.cpp"

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                               // 0x0004697B (SXAlloc.cpp)

x87 SU_Truncate(f32 x);   // 0x000BB4A0 (SX3Critters.cpp)

extern const int g_heightMapOpenRead_002A0B30;    // SF_Serialiser.cpp's read mode (5)
extern const int g_heightMapOpenWrite_002A0B34;   // its write mode
PON_REF(0x002A0B30, &g_heightMapOpenRead_002A0B30);
PON_REF(0x002A0B34, &g_heightMapOpenWrite_002A0B34);

extern const Vec3 g_heightMapVec3Zero_0030BFC0;
PON_REF(0x0030BFC0, &g_heightMapVec3Zero_0030BFC0);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000C01D1) SX3HeightMap::SX3HeightMap() {
    m_pos = g_heightMapVec3Zero_0030BFC0;
    m_range = g_heightMapVec3Zero_0030BFC0;
    m_width = 0;
    m_height = 0;
    m_data = NULL;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000C0233) SX3HeightMap::~SX3HeightMap() {
    operator delete(m_data);
}

// Inside the XZ rectangle (edges included; NaN is outside).
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128 poke=0x4F000104:{0|0x447A0000} poke=0x4F00010C:{0|0xC47A0000}
// PON_TEST: poke=0x4F000110:{0x44FA0000|0x45FA0000} poke=0x4F000118:{0x44FA0000|0x7FC00000}
// PON_TEST: poke=0x40000100:{0|0x43FA0000|0x447A0000|0x44960000|0xC4960000|0x7FC00000}
// PON_TEST: poke=0x40000108:{0|0xC3FA0000|0xC47A0000|0x43FA0000|0xC4960000|0x7FC00000}
PON_FUNC(0x000C0243) bool SX3HeightMap::Contains(const Vec3* p) {
    f32 hx = m_range.x * 0.5f;
    f32 hz = m_range.z * 0.5f;
    f32 x = p->x;
    if (x >= m_pos.x - hx && hx + m_pos.x >= x) {
        f32 z = p->z;
        if (z >= m_pos.z - hz && hz + m_pos.z >= z)
            return true;
    }
    return false;
}

// Reads the map and doubles its x/z range (the file stores half sizes).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002897C0 poke=0x4F000110:float poke=0x4F000118:float
PON_FUNC(0x000C02A3) void SX3HeightMap::Load(const char* fileName) {
    sfFile_SXSystem file;
    file.sfFile_SXSystem::Open(fileName, g_heightMapOpenRead_002A0B30);
    sfSerialiser s(&file, 0, 1);
    Serialise(&s);
    m_range.x = m_range.x * 2.0f;
    m_range.z = m_range.z * 2.0f;
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002897C0
PON_FUNC(0x000C033A) void SX3HeightMap::Save(const char* fileName) {
    sfFile_SXSystem file;
    file.sfFile_SXSystem::Open(fileName, g_heightMapOpenWrite_002A0B34);
    sfSerialiser s(&file, 0, 1);
    Serialise(&s);
}

// Version 1, position, range, width, height, then width * height 16-bit
// samples (allocated when reading).
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x0011818F:{0|1} poke=0x4F00011C:{0|3|0x40} poke=0x4F000120:{0|5|0x40}
// PON_TEST: deref=0x001184D9:0:4
PON_FUNC(0x000C03AD) void SX3HeightMap::Serialise(sfSerialiser* s) {
    s32 version = 1;
    s->Serialise(&version, NULL);
    s->SerialiseVec3(&m_pos.x, "World Position: ");
    s->SerialiseVec3(&m_range.x, "World Range: ");
    s->Serialise(&m_width, "Height Data Width: ");
    s->Serialise(&m_height, "Height Data Height: ");
    s32 size = m_height * m_width * 2;
    if (s->IsReading()) {
        m_data = (u16*)operator new(size / 2 * 2, SX3HEIGHTMAP_FILE, 0xEA);
        SXAlloc_SetThreadHeap(-1, 1);
    }
    s->Serialise(m_data, size, "Height Data: ");
}

// Slot 0: the scalar deleting destructor (compiler-generated; written out).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x000C0461) void* __thiscall SX3HeightMap_ScalarDeletingDtor(SX3HeightMap* self, u32 flags) {
    self->SX3HeightMap::~SX3HeightMap();
    if (flags & 1)
        operator delete(self);
    return self;
}

// A sample clamped to the grid, scaled to 0..1 (unrounded). Original quirk:
// rows are m_height samples apart, so only square maps are read correctly.
// PON_TEST: conv=thiscall args={-1|0|1|2|5|100},{-1|0|1|3|7|100} ret=double seeds=128
// PON_TEST: poke=0x4F00011C:{1|3|4} poke=0x4F000120:{1|2|4} poke=0x4F000124:0x4D000000
PON_FUNC(0x000C047D) x87 SX3HeightMap::GetSample(s32 x, s32 z) {
    s32 maxX = m_width - 1;
    if (x < 0)
        x = 0;
    if (x > maxX)
        x = maxX;
    s32 maxZ = m_height - 1;
    if (z < 0)
        z = 0;
    if (z > maxZ)
        z = maxZ;
    s32 sample = m_data[m_height * z + x];
    return (x87)sample * (x87)1.5259021893143654e-05f;
}

// The height under p (p->y outside the map). Original quirk: the "bilinear"
// interpolation blends the z neighbour with the x fraction and the two x
// neighbours' blends with the z fraction.
// PON_FIXTURE gh: poke=0x4F000104:{0|0x447A0000} poke=0x4F000108:float poke=0x4F00010C:{0|0xC47A0000}
// PON_FIXTURE gh: poke=0x4F000110:{0x44FA0000|0x45FA0000} poke=0x4F000114:float poke=0x4F000118:{0x44FA0000|0x45FA0000}
// PON_FIXTURE gh: poke=0x4F00011C:{3|4|16} poke=0x4F000120:{3|4|16}
// PON_FIXTURE gh: poke=0x40000100:{0|0x43FA0000|0x447A0000|0x44960000|0xC3AF0000} poke=0x40000108:{0|0xC3FA0000|0xC47A0000|0x43DC0000}
// PON_FIXTURE gh: stub=0x000C047D:f{0|0.5|0.123456789|1|0.75}
// PON_TEST: conv=thiscall args=0x40000100,{0|1|0x100} ret=double seeds=192 use=gh execute=0x000C0243,0x000BB4A0
PON_FUNC(0x000C04C6) x87 SX3HeightMap::GetHeight(const Vec3* p, bool interpolate) {
    if (!Contains(p))
        return p->y;
    f32 x0 = m_pos.x - m_range.x * 0.5f;
    f32 z0 = m_pos.z - m_range.z * 0.5f;
    f32 fx = (p->x - x0) * (f32)m_width / m_range.x;
    f32 fh = (f32)m_height;
    f32 fz = fh - (p->z - z0) * fh / m_range.z;
    s32 iz = (s32)fz;
    s32 ix = (s32)fx;
    f32 h00 = (f32)GetSample(ix, iz);
    if (!interpolate)
        return (x87)h00 * m_range.y + m_pos.y;
    s32 maxZ = m_height - 1;
    s32 iz1 = iz + 1;
    f32 h01 = (f32)GetSample(ix, iz1 < maxZ ? iz1 : maxZ);
    s32 maxX = m_width - 1;
    s32 ix1 = ix + 1;
    f32 h10 = (f32)GetSample(ix1 >= maxX ? maxX : ix1, iz);
    if (!(iz1 < maxZ))
        iz1 = maxZ;
    if (ix1 >= maxX)
        ix1 = maxX;
    f32 tx = (f32)((x87)fx - SU_Truncate(fx));
    f32 a = (f32)(((x87)h01 - h00) * tx + h00);
    x87 tz = (x87)fz - SU_Truncate(fz);
    x87 b = (GetSample(ix1, iz1) - h10) * tx + h10;
    return ((b - a) * tz + a) * m_range.y + m_pos.y;
}
