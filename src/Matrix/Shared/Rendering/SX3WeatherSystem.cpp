// SX3WeatherSystem.cpp - Z:\M3\Code\Matrix\Shared\Rendering\SX3WeatherSystem.cpp
// (__FILE__ of the allocation in 0x000AB960), functions 0x000AB706-0x000AB992.
//
// observed: SX3WeatherSystem (RTTI, vftable 0x00288FF8: slot 0 a `return 0`
// with five arguments, slot 1 empty) is the base of sgWeatherSystem
// (SG\SG_WeatherSystem.cpp, vftable 0x00289004: slot 0 0x0017149E, slot 1
// 0x00171570 "sgWeatherSystem::Draw()"). This file keeps up to 16 weather
// systems (0x00306970, count 0x003069B0), set up by the RIM command
// "WeatherSystem" (gameRimExeGlobal.cpp 0x00125C7D: Start through slot 0,
// AddBox per trigger, 0x000AB8DD with the scale and seven parameters).
// Bounds: the class vftable starts the file's .rdata (before its path);
// SX2Actor.cpp's .rdata starts with its float triple (0x00289044).
// Member names are descriptive (hypotheses).
#include <pon/pon.h>

#include "unknown/VectorMath.h"

void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

extern "C" double sqrt(double x);

// A box (min, max) of a trigger the weather fills.
struct SX3WeatherBox {
    Vec3 min;
    Vec3 max;
};
PON_SIZE(SX3WeatherBox, 0x18);

class SX3WeatherSystem {
public:
    SX3WeatherSystem() {}
    ~SX3WeatherSystem();                                       // 0x000AB70B (sgWeatherSystem's 0x001711DE jumps here)
    virtual u8 Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5);   // slot 0: 0x000AB706
    virtual void Draw();                                       // slot 1: 0x00023ECD (empty)

    SX3WeatherBox* AddBox(Vec3 min, Vec3 max);                 // 0x000AB732
    void SetDepthRange(f32 nearDist, f32 farDist);             // 0x000AB7E3
    void SetParams(Vec3 scale, s32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g);   // 0x000AB8DD (empty)

    u8 m_04[0x0C - 4];
    void* m_0C;            // 0x0C: freed by the destructor
    f32 m_near;            // 0x10: set by the RIM command
    f32 m_far;             // 0x14
    f32 m_radius;          // 0x18: far * sqrt(3)
    f32 m_diagonal;        // 0x1C: of the last box
    u32 m_boxCount;        // 0x20
    u32 m_boxCapacity;     // 0x24
    u8 m_28[4];
    f32 m_nearDepth;       // 0x2C: z / w of the near distance
    f32 m_farDepth;        // 0x30
    SX3WeatherBox* m_boxes;    // 0x34: freed by the destructor
    u8 m_38[0x3C - 0x38];
};
PON_SIZE(SX3WeatherSystem, 0x3C);

// The SG weather system (only its destructor and vftable are used here).
class sgWeatherSystem : public SX3WeatherSystem {
public:
    sgWeatherSystem() {}
    ~sgWeatherSystem();                                        // 0x001711DE
    virtual u8 Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5);   // 0x0017149E
    virtual void Draw();                                       // 0x00171570
};

// The current viewport (SXCamera.h): the projection matrix at +0x94.
struct SX3WeatherViewport {
    u8 m_000[0x94];
    Mat4 proj;                 // 0x94
};
extern SX3WeatherViewport* g_weatherViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_weatherViewport_002EEC5C);

Vec4* __thiscall Mat4_TransformPoint4_000A9738(const Mat4* self, Vec4* result, const Vec3* v);

// The weather systems (.bss).
extern sgWeatherSystem* g_weatherSystems_00306970[16];
PON_REF(0x00306970, &g_weatherSystems_00306970);
extern s32 g_weatherSystemCount_003069B0;
PON_REF(0x003069B0, &g_weatherSystemCount_003069B0);

// The base class's slot 0 (identical code is SX3ResourceManager's slot 9).
// PON_TEST: conv=thiscall args=int,int,int,int,int ret=bool
PON_FUNC(0x000AB706) u8 SX3WeatherSystem::Start(s32, s32, s32, s32, s32) {
    return 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:{0|0x4D000000} poke=0x4F000134:{0|0x4D100000}
PON_FUNC(0x000AB70B) SX3WeatherSystem::~SX3WeatherSystem() {
    if (m_0C != NULL)
        operator delete(m_0C);
    if (m_boxes != NULL)
        operator delete(m_boxes);
}

// Adds a box while there is room and keeps its diagonal (computed on the x87
// stack, rounded once by sqrt's caller).
// PON_TEST: conv=thiscall args={0|0x3F800003|0x447A1234},{0|0x3F800003},{0|0xC1200001},{0x3F800001|0x45800003|0x42F6E979},{0x45800000|0x3F800005},{0x3FC00001|0x40400007|0x3DCCCCCD} ret=ptr poke=0x4F000120:{0|1|2|3}
// PON_TEST: poke=0x4F000124:{0|2|3|0xFFFFFFFF} poke=0x4F000134:0x4D000000 stub=0x001F91A8:f{1.5|0.333333333333|10}
PON_FUNC(0x000AB732) SX3WeatherBox* SX3WeatherSystem::AddBox(Vec3 min, Vec3 max) {
    if (m_boxCount >= m_boxCapacity)
        return NULL;
    x87 dx = (x87)max.x - (x87)min.x;
    x87 dy = (x87)max.y - (x87)min.y;
    x87 dz = (x87)max.z - (x87)min.z;
    SX3WeatherBox* box = &m_boxes[m_boxCount];
    box->min.x = min.x;
    box->min.y = min.y;
    box->min.z = min.z;
    box = &m_boxes[m_boxCount];
    box->max.x = max.x;
    box->max.y = max.y;
    box->max.z = max.z;
    m_boxCount++;
    m_diagonal = (f32)sqrt((double)(dz * dz + dy * dy + dx * dx));
    return &m_boxes[m_boxCount - 1];
}

// Depths (z / w through the projection) of the points 60 units beyond the near
// and far distances, and the far distance's cube radius.
// PON_TEST: conv=thiscall args=float,float ret=void poke=0x002EEC5C:0x4D000000 execute=0x000A9738,0x00110D22
// PON_TEST: poke=0x4D000094:0x3F800000 poke=0x4D0000A8:0x3F800000 poke=0x4D0000BC:{0x3F800000|0x3F8CCCCD}
// PON_TEST: poke=0x4D0000C0:{0x3F800000|0} poke=0x4D0000CC:{0xC0000000|0xBF800000} poke=0x4D0000D0:{0|0x3F800000}
// PON_TEST: stub=0x001F91A8:f{2|17.320508075688775|0.5}
PON_FUNC(0x000AB7E3) void SX3WeatherSystem::SetDepthRange(f32 nearDist, f32 farDist) {
    Vec3 p;
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 0.0f - (nearDist + 60.0f);
    Vec3 q;
    q.x = 0.0f;
    q.y = 0.0f;
    q.z = 0.0f - (farDist + 60.0f);
    Vec4 a;
    Vec4* r = Mat4_TransformPoint4_000A9738(&g_weatherViewport_002EEC5C->proj, &a, &p);
    f32 nearZ = r->z;
    f32 nearW = r->w;
    Vec4 b;
    r = Mat4_TransformPoint4_000A9738(&g_weatherViewport_002EEC5C->proj, &b, &q);
    x87 farSq = (x87)farDist * (x87)farDist * (x87)3.0f;
    m_farDepth = (1.0f / r->w) * r->z;
    m_near = nearDist;
    m_nearDepth = (1.0f / nearW) * nearZ;
    m_far = farDist;
    m_radius = (f32)sqrt((double)farSq);
}

// Empty in this build (called by the RIM command with the box scale).
// PON_TEST: conv=thiscall args=float,float,float,int,float,float,float,float,float,float ret=void
PON_FUNC(0x000AB8DD) void SX3WeatherSystem::SetParams(Vec3, s32, f32, f32, f32, f32, f32, f32) {
}

// PON_TEST: ret=void poke=0x003069B0:{0|1|3} poke=0x00306970:{0|0x4D000000} poke=0x00306974:0x4D100000 poke=0x00306978:{0|0x4D200000}
PON_FUNC(0x000AB8E0) void SX3WeatherSystem_FreeAll() {
    for (s32 i = 0; i < g_weatherSystemCount_003069B0; i++) {
        sgWeatherSystem* weather = g_weatherSystems_00306970[i];
        if (weather != NULL)
            delete weather;
        g_weatherSystems_00306970[i] = NULL;
    }
    g_weatherSystemCount_003069B0 = 0;
}

// PON_TEST: ret=void poke=0x003069B0:{0|1|3} poke=0x00306970:{0|0x4D000000} poke=0x00306974:0x4D100000 poke=0x00306978:{0|0x4D200000}
// PON_TEST: poke=0x4D000000:0x00288FF8 poke=0x4D100000:0x00289004 poke=0x4D200000:0x00288FF8
PON_FUNC(0x000AB91F) void SX3WeatherSystem_UpdateAll() {
    for (s32 i = 0; i < g_weatherSystemCount_003069B0; i++) {
        if (g_weatherSystems_00306970[i] != NULL) {
            g_weatherSystems_00306970[i]->SetDepthRange(g_weatherSystems_00306970[i]->m_near,
                                                        g_weatherSystems_00306970[i]->m_far);
            g_weatherSystems_00306970[i]->Draw();
        }
    }
}

// PON_TEST: ret=ptr poke=0x003069B0:{0|1|15} stub=0x00046D5B:{0|0x4D000000|0x4D000000}
PON_FUNC(0x000AB960) sgWeatherSystem* SX3WeatherSystem_Create() {
    sgWeatherSystem* weather = new ("Z:\\M3\\Code\\Matrix\\Shared\\Rendering\\SX3WeatherSystem.cpp", 0x7E) sgWeatherSystem;
    g_weatherSystems_00306970[g_weatherSystemCount_003069B0++] = weather;
    return weather;
}
