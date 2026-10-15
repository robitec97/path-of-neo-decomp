// SG_WeatherSystem.cpp - the SG weather system sgWeatherSystem
// (Z:\M3\Code\SG\SG_WeatherSystem.cpp, its __FILE__ in Start; 0x001711DE-0x00171943).
//
// RTTI sgWeatherSystem : SX3WeatherSystem (vftable 0x00289004: slot 0 Start, slot 1
// Draw "sgWeatherSystem::Draw()"). SX3WeatherSystem.cpp keeps the systems and adds the
// boxes (triggers) the weather fills; this file sizes the box array, culls each box
// against the view (range and frustum) and draws the visible ones as particle volumes
// (rain: the particle volume shader with a falling velocity and a hue-shifted colour).
// Names are descriptive (hypotheses) except Draw.
//
// SX3WeatherSystem is declared in SX3WeatherSystem.cpp (no header); the layout below is
// the same (fields used here only).
//
// Bounds: follows SG_VertexBuffer_Xbox.cpp (0x001711DD); .rdata: the file name
// 0x002AEA44 and the message 0x002AEA6C; .data 0x002E1C88-0x002E1CA0 (the tuning
// values); BSS 0x00367878-0x0036788B. The SG shaders follow at 0x00171960.
#include <pon/pon.h>

#include "SG/SG_GraphicsDevice.h"
#include "unknown/VectorMath.h"

// ---- other files' code and data ------------------------------------------------------------------
// SU's vector constructor helper and the empty constructor it runs per box.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

extern "C" double sqrt(double x);   // 0x001F91A8

x87 __thiscall Vec3_DistanceSq_0006918E(const Vec3* self, const Vec3* b);
PON_REF(0x0006918E, &Vec3_DistanceSq_0006918E);
x87 Plane_Distance_00023EAD(const Vec3* point, const Plane* plane);
PON_REF(0x00023EAD, &Plane_Distance_00023EAD);

// ShinyMath.cpp's colour conversions (colours and HSV triples by value).
struct SXColour {
    f32 r, g, b, a;
    SXColour() {}
};
PON_SIZE(SXColour, 16);
struct SXHSV {
    f32 h, s, v;   // hue in degrees
};
PON_SIZE(SXHSV, 12);
SXHSV SXColour_ToHSV(SXColour c);       // 0x0010FF00
PON_REF(0x0010FF00, &SXColour_ToHSV);
SXColour SXColour_FromHSV(SXHSV hsv);   // 0x0010FDBD
PON_REF(0x0010FDBD, &SXColour_FromHSV);

// The code vision effect's pulse (DisplayEffects.cpp), in ST0.
x87 Codevision_PowB();                  // 0x0015E5FF
PON_REF(0x0015E5FF, &Codevision_PowB);

// The particle volume shader's parameters (SG_Shader_Particle.cpp).
void sgShader_ParticleVolume_SetDensity(f32 density);          // 0x0017452E
PON_REF(0x0017452E, &sgShader_ParticleVolume_SetDensity);
void sgShader_ParticleVolume_SetOffset(const Vec3* offset);    // 0x00174568
PON_REF(0x00174568, &sgShader_ParticleVolume_SetOffset);
void sgShader_ParticleVolume_SetVelocity(const Vec3* velocity);   // 0x00174593
PON_REF(0x00174593, &sgShader_ParticleVolume_SetVelocity);
void sgShader_ParticleVolume_SetSize(const Vec3* size);        // 0x001745DC
PON_REF(0x001745DC, &sgShader_ParticleVolume_SetSize);
void sgShader_ParticleVolume_SetC14(const f32* value);         // 0x00174683
PON_REF(0x00174683, &sgShader_ParticleVolume_SetC14);
void sgShader_ParticleVolume_SetC16(const f32* value);         // 0x001746C5
PON_REF(0x001746C5, &sgShader_ParticleVolume_SetC16);
void sgShader_ParticleVolume_SetTime(f32 time);                // 0x00174747
PON_REF(0x00174747, &sgShader_ParticleVolume_SetTime);
void sgShader_ParticleVolume_ResetPrevious();                  // 0x00174760
PON_REF(0x00174760, &sgShader_ParticleVolume_ResetPrevious);

// The game display (MG_Display.cpp's mgDisplayGame) as used here.
class sgWeatherDisplay {
public:
    void DrawParticleVolumes(const Vec3* centre, s32 count);   // 0x0015A4A3
};
PON_REF(0x0015A4A3, &sgWeatherDisplay::DrawParticleVolumes);
extern sgWeatherDisplay* g_sgWeatherDisplay_003126A8;
PON_REF(0x003126A8, &g_sgWeatherDisplay_003126A8);
// The display's particle volume buffer (NULL: nothing to draw with).
extern void* g_mgParticleVolumeBuffer_003126A4;
PON_REF(0x003126A4, &g_mgParticleVolumeBuffer_003126A4);

// The current viewport (SXCamera's; SX2Game.h's SX2Viewport) as used here.
struct sgWeatherViewport {
    u8 m_000[0x70];
    f32 nearZ;                 // 0x070 (hypothesis)
    u8 m_074[0x114 - 0x74];
    Plane worldPlanes[6];      // 0x114: +x, -x, -y, +y, near, far
    u8 m_174[0x27C - 0x174];
    Vec3 cameraPos;            // 0x27C
};
extern sgWeatherViewport* g_sgWeatherViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_sgWeatherViewport_002EEC5C);

extern f32 g_sgFrameTime_002EED2C;      // seconds
PON_REF(0x002EED2C, &g_sgFrameTime_002EED2C);
extern u32 g_sgResGameFlags_002EED30;   // bit 0: paused (hypothesis)
PON_REF(0x002EED30, &g_sgResGameFlags_002EED30);
extern const Vec3 g_vec3Zero_0030BFC0;
PON_REF(0x0030BFC0, &g_vec3Zero_0030BFC0);

// ---- the classes ---------------------------------------------------------------------------------
struct SX3WeatherBox {
    Vec3 min;
    Vec3 max;
};
PON_SIZE(SX3WeatherBox, 0x18);

class SX3WeatherSystem {
public:
    ~SX3WeatherSystem();                                       // 0x000AB70B
    virtual u8 Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5);   // 0
    virtual void Draw();                                       // 1
    void SetDepthRange(f32 nearDist, f32 farDist);             // 0x000AB7E3

    s32 m_particles;       // 0x04: 2000 (hypothesis: particles per volume before scaling)
    s32 m_maxParticles;    // 0x08: 20000
    void* m_0C;            // 0x0C
    f32 m_near;            // 0x10
    f32 m_far;             // 0x14
    f32 m_radius;          // 0x18: far * sqrt(3)
    f32 m_diagonal;        // 0x1C: of the last box
    u32 m_boxCount;        // 0x20
    u32 m_boxCapacity;     // 0x24
    u8 m_28[4];
    f32 m_nearDepth;       // 0x2C
    f32 m_farDepth;        // 0x30
    SX3WeatherBox* m_boxes;    // 0x34
    u32 m_started;         // 0x38: 1 after Start
};
PON_SIZE(SX3WeatherSystem, 0x3C);
// (Both defined in SX3WeatherSystem.cpp.)

class sgWeatherSystem : public SX3WeatherSystem {
public:
    ~sgWeatherSystem();                                        // 0x001711DE (not virtual)
    virtual u8 Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5);   // 0: 0x0017149E
    virtual void Draw();                                       // 1: 0x00171570
    // 0 outside (beyond the range or behind one frustum plane), 1 crossing, 2 inside.
    s32 ClassifyBox(u32 index);                                // 0x001711E9
};

// ---- data ----------------------------------------------------------------------------------------
PON_DATA(0x002E1C88) f32 g_sgWeatherFar = 3000.0f;         // the far distance Start sets
PON_DATA(0x002E1C8C) f32 g_sgWeatherC16Scale = 0.23f;      // brightness factor of the second colour
PON_DATA(0x002E1C90) f32 g_sgWeatherBrightness = 0.12f;    // HSV value of the colours
PON_DATA(0x002E1C94) f32 g_sgWeatherDensity = 0.8f;        // particles drawn per particle
PON_DATA(0x002E1C98) f32 g_sgWeatherVolumeSize = 10.0f;    // the shader's volume size before the boxes
PON_DATA(0x002E1C9C) f32 g_sgWeatherLineWidth = 3.2f;
PON_DATA(0x002E1CA0) u8 g_sgWeatherEnabled = 1;
// Draw's function-local static velocity (initialised once, guard bit 0) and the time.
PON_DATA(0x00367878) Vec3 g_sgWeatherVelocity;
PON_DATA(0x00367884) u32 g_sgWeatherVelocityGuard;
PON_DATA(0x00367888) f32 g_sgWeatherTime;

static inline f32 Bits(u32 v) {
    return __builtin_bit_cast(f32, v);
}

// ---- sgWeatherSystem -----------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001711DE) sgWeatherSystem::~sgWeatherSystem() {
    ;
}

// The box's centre must be within (diagonal + radius) of the camera; then its eight
// corners are tested against the six frustum planes (negative distance = outside).
// The test runs the distance functions on real geometry: the viewport (0x40200000) has
// the camera at the origin and the frustum |x|, |y| <= 100, z <= 100 and x + y + z >= -25;
// box 0 (20 wide) has one corner beyond the tilted plane, box 1 crosses x = 100, box 2 lies
// beyond it (210 away: out of range for a radius of 10), box 3 (400 wide) has every corner
// outside three planes, box 4 (10 wide) is inside.
// PON_FIXTURE geo: poke=0x002EEC5C:0x40200000 poke=0x4020027C:0 poke=0x40200280:0 poke=0x40200284:0
// PON_FIXTURE geo: poke=0x40200114:0xBF800000 poke=0x40200118:0 poke=0x4020011C:0 poke=0x40200120:0x42C80000
// PON_FIXTURE geo: poke=0x40200124:0x3F800000 poke=0x40200128:0 poke=0x4020012C:0 poke=0x40200130:0x42C80000
// PON_FIXTURE geo: poke=0x40200134:0 poke=0x40200138:0xBF800000 poke=0x4020013C:0 poke=0x40200140:0x42C80000
// PON_FIXTURE geo: poke=0x40200144:0 poke=0x40200148:0x3F800000 poke=0x4020014C:0 poke=0x40200150:0x42C80000
// PON_FIXTURE geo: poke=0x40200154:0 poke=0x40200158:0 poke=0x4020015C:0xBF800000 poke=0x40200160:0x42C80000
// PON_FIXTURE geo: poke=0x40200164:0x3F800000 poke=0x40200168:0x3F800000 poke=0x4020016C:0x3F800000 poke=0x40200170:0x41C80000
// PON_FIXTURE geo: poke=0x4F000134:0x40100000 poke=0x40100000:0xC1200000 poke=0x40100004:0xC1200000
// PON_FIXTURE geo: poke=0x40100008:0xC1200000 poke=0x4010000C:0x41200000 poke=0x40100010:0x41200000
// PON_FIXTURE geo: poke=0x40100014:0x41200000 poke=0x40100018:0x42B40000 poke=0x4010001C:0xC1200000
// PON_FIXTURE geo: poke=0x40100020:0xC1200000 poke=0x40100024:0x42DC0000 poke=0x40100028:0x41200000
// PON_FIXTURE geo: poke=0x4010002C:0x41200000 poke=0x40100030:0x43480000 poke=0x40100034:0xC1200000
// PON_FIXTURE geo: poke=0x40100038:0xC1200000 poke=0x4010003C:0x435C0000 poke=0x40100040:0x41200000
// PON_FIXTURE geo: poke=0x40100044:0x41200000 poke=0x40100048:0xC3480000 poke=0x4010004C:0xC3480000
// PON_FIXTURE geo: poke=0x40100050:0xC3480000 poke=0x40100054:0x43480000 poke=0x40100058:0x43480000
// PON_FIXTURE geo: poke=0x4010005C:0x43480000 poke=0x40100060:0xC0A00000 poke=0x40100064:0xC0A00000
// PON_FIXTURE geo: poke=0x40100068:0xC0A00000 poke=0x4010006C:0x40A00000 poke=0x40100070:0x40A00000
// PON_FIXTURE geo: poke=0x40100074:0x40A00000
// PON_TEST: conv=thiscall args={0|1|2|3|4} ret=int seeds=160 use=geo execute=0x0006918E,0x00023EAD
// PON_TEST: poke=0x4F000118:{0x447A0000|0x41200000|0x447A0000} poke=0x4F00011C:{0|0x7FC00000|0|0x41200000}
// PON_TEST: deref=0x0006918E:ecx:12 deref=0x00023EAD:0:12
PON_FUNC(0x001711E9) s32 sgWeatherSystem::ClassifyBox(u32 index) {
    f32 range = (f32)((x87)m_diagonal + (x87)m_radius);
    const SX3WeatherBox* box = &m_boxes[index];
    Vec3 centre;
    centre.x = (box->max.x - box->min.x) * 0.5f + box->min.x;
    centre.y = (box->max.y - box->min.y) * 0.5f + box->min.y;
    centre.z = (box->max.z - box->min.z) * 0.5f + box->min.z;
    sgWeatherViewport* viewport = g_sgWeatherViewport_002EEC5C;
    if (Vec3_DistanceSq_0006918E(&centre, &viewport->cameraPos) > (x87)range * (x87)range)
        return 0;
    Vec3 corners[8];
    corners[0].x = box->max.x; corners[0].y = box->max.y; corners[0].z = box->max.z;
    corners[1].x = box->min.x; corners[1].y = box->max.y; corners[1].z = box->max.z;
    corners[2].x = box->max.x; corners[2].y = box->min.y; corners[2].z = box->max.z;
    corners[3].x = box->min.x; corners[3].y = box->min.y; corners[3].z = box->max.z;
    corners[4].x = box->max.x; corners[4].y = box->max.y; corners[4].z = box->min.z;
    corners[5].x = box->min.x; corners[5].y = box->max.y; corners[5].z = box->min.z;
    corners[6].x = box->max.x; corners[6].y = box->min.y; corners[6].z = box->min.z;
    corners[7].x = box->min.x; corners[7].y = box->min.y; corners[7].z = box->min.z;
    s32 outside[6] = {0, 0, 0, 0, 0, 0};
    for (s32 c = 0; c < 8; c++) {
        for (s32 p = 0; p < 6; p++) {
            if ((x87)0.0 > Plane_Distance_00023EAD(&corners[c], &viewport->worldPlanes[p]))
                outside[p]++;
        }
    }
    for (s32 p = 0; p < 6; p++) {
        if (outside[p] == 8)
            return 0;
    }
    for (s32 p = 0; p < 6; p++) {
        if (outside[p] != 0)
            return 1;
    }
    return 2;
}

// Room for `boxes` boxes (only the second argument is used), particle counts 2000 /
// 20000, the near distance from the viewport and the far distance 3000.
// PON_TEST: conv=thiscall args=int,{0|1|4|16},int,int,int ret=bool poke=0x002EEC5C:0x40200000
// PON_TEST: poke=0x40200070:float stub=0x00046D5B:{0|0x40300000|0x40300000} stub=0x001F91A8:f{173.2|5196.15}
PON_FUNC(0x0017149E) u8 sgWeatherSystem::Start(s32 a1, s32 boxes, s32 a3, s32 a4, s32 a5) {
    m_0C = NULL;
    m_boxCount = 0;
    m_particles = 2000;
    m_maxParticles = 20000;
    m_boxCapacity = boxes;
    void* memory = operator new(boxes * sizeof(SX3WeatherBox), "Z:\\M3\\Code\\SG\\SG_WeatherSystem.cpp", 0x30);
    if (memory != NULL)
        VectorConstructorIterator_00011087(memory, sizeof(SX3WeatherBox), boxes, (void*)EmptyCtor_000FA33B);
    m_boxes = (SX3WeatherBox*)memory;
    m_started = 1;
    m_near = g_sgWeatherViewport_002EEC5C->nearZ;
    m_far = g_sgWeatherFar;
    m_radius = (f32)sqrt((double)((x87)g_sgWeatherFar * (x87)g_sgWeatherFar * (x87)3.0f));
    SetDepthRange(g_sgWeatherViewport_002EEC5C->nearZ, g_sgWeatherFar);
    return 1;
}

// Advances the time (at least 1/3000 s a frame, nothing while paused), sets the
// particle volume shader up (falling velocity, colours from the green-blue base hue
// with the code vision pulse as desaturation) and draws a volume per visible box.
// PON_TEST: conv=thiscall ret=void seeds=192 poke=0x002E1CA0:{0|1|1|1} poke=0x002EED2C:{0|0x3C888889|0x7FC00000|0x38000000}
// PON_TEST: poke=0x002EED30:{0|0|1} poke=0x00367884:{0|1} poke=0x00367888:{0|0x3A000000|0x40000000|0x3BA3D70A}
// PON_TEST: poke=0x003282D8:0x40500000 poke=0x40500000:0x002AD89C poke=0x003126A4:{0|0x40600000|0x40600000}
// PON_TEST: poke=0x003126A8:0x40700000 poke=0x4F000104:{0|2000|0x80000000|30000|25002} poke=0x4F000108:{20000|1000}
// PON_TEST: poke=0x4F000120:{0|1|3} poke=0x4F000134:0x40100000 stub=0x001711E9:{0|1|2}
// PON_TEST: stub=0x0015E5FF:f{-0.5|0|0.25|1|2|nan} execute=0x0010FF00,0x0010FDBD
// PON_TEST: deref=0x001745DC:0:12 deref=0x00174593:0:12 deref=0x00174683:0:16 deref=0x001746C5:0:16
// PON_TEST: deref=0x0015A4A3:0:12 deref=0x00112118:0:12 poke=0x002E1C90:{0x3DF5C28F|0xBF800000|0x40000000|0x7FC00000}
PON_FUNC(0x00171570) void sgWeatherSystem::Draw() {
    if (!g_sgWeatherEnabled)
        return;
    Vec3 scale;
    scale.x = 0.0625f;
    scale.y = 0.0625f;
    scale.z = 0.0625f;
    f32 dt = g_sgFrameTime_002EED2C;
    if (!(dt > Bits(0x39AEC33E)))   // 1/3000
        dt = Bits(0x39AEC33E);
    if (g_sgResGameFlags_002EED30 & 1)
        dt = 0.0f;
    sgWeatherDisplay* display = g_sgWeatherDisplay_003126A8;
    g_sgWeatherTime = g_sgWeatherTime + dt;
    sgGpu_Marker(0x4E, "sgWeatherSystem::Draw()");
    if (!(g_sgWeatherVelocityGuard & 1)) {
        g_sgWeatherVelocityGuard |= 1;
        g_sgWeatherVelocity.x = 0.0f;
        g_sgWeatherVelocity.y = -11.76f;
        g_sgWeatherVelocity.z = 0.0f;
    }
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    device->SetLineWidth(g_sgWeatherLineWidth);
    Vec3 size;
    size.x = g_sgWeatherVolumeSize;
    size.y = g_sgWeatherVolumeSize;
    size.z = g_sgWeatherVolumeSize;
    sgShader_ParticleVolume_SetSize(&size);
    sgShader_ParticleVolume_SetTime(g_sgWeatherTime);
    sgShader_ParticleVolume_SetVelocity(&g_sgWeatherVelocity);
    sgShader_ParticleVolume_SetOffset(&g_vec3Zero_0030BFC0);
    device->SetTexture(0, NULL);
    device->SetZEnable(1);
    device->SetZWriteEnable(0);
    device->SetBlendMode(2);
    if (g_mgParticleVolumeBuffer_003126A4 == NULL)
        return;
    s32 count = (s32)(s64)((x87)(u32)m_particles * (x87)g_sgWeatherDensity);
    if (count >= m_maxParticles)
        count = m_maxParticles;
    sgShader_ParticleVolume_SetDensity(1.0f);
    f32 pulse = (f32)Codevision_PowB();
    SXColour base;
    base.r = Bits(0x3EB4B4B5);   // 90 / 255
    base.g = 1.0f;
    base.b = Bits(0x3E828283);   // 65 / 255
    base.a = 1.0f;
    SXHSV hsv = SXColour_ToHSV(base);
    f32 desaturation;
    if (0.0f > pulse) {
        desaturation = 0.0f;
    } else {
        desaturation = pulse;
        if (desaturation > 1.0f)
            desaturation = 1.0f;
    }
    hsv.s = 1.0f - desaturation;
    f32 brightness = g_sgWeatherBrightness;
    f32 value;
    if (0.0f > brightness) {
        value = 0.0f;
    } else {
        value = brightness;
        if (value > 1.0f)
            value = 1.0f;
    }
    hsv.v = value;
    SXColour colour = SXColour_FromHSV(hsv);
    sgShader_ParticleVolume_SetC14(&colour.r);
    if (0.0f > brightness) {
        value = 0.0f;
    } else {
        value = brightness;
        if (value > 1.0f)
            value = 1.0f;
    }
    hsv.v = value * g_sgWeatherC16Scale;
    colour = SXColour_FromHSV(hsv);
    sgShader_ParticleVolume_SetC16(&colour.r);
    for (u32 i = 0; i < m_boxCount; i++) {
        if (ClassifyBox(i) == 0)
            continue;
        const SX3WeatherBox* box = &m_boxes[i];
        Vec3 extent;
        extent.x = box->max.x - box->min.x;
        extent.y = box->max.y - box->min.y;
        extent.z = box->max.z - box->min.z;
        Mat4 transform;
        transform.SetIdentity();
        transform.ScaleColumns(&scale);
        Vec3 centre;
        centre.x = extent.x * 0.5f + m_boxes[i].min.x;
        centre.y = extent.y * 0.5f + m_boxes[i].min.y;
        centre.z = extent.z * 0.5f + m_boxes[i].min.z;
        transform.m[12] = centre.x;
        transform.m[13] = centre.y;
        transform.m[14] = centre.z;
        sgShader_ParticleVolume_SetSize(&extent);
        display->DrawParticleVolumes(&centre, count);
    }
    if (g_sgWeatherTime > 0.001f)
        sgShader_ParticleVolume_ResetPrevious();
}
