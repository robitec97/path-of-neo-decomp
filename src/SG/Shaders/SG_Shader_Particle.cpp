// SG_Shader_Particle.cpp - the particle shaders: sgShader_Particle,
// sgShader_ParticleCodevision, sgShader_Particle_BulletTrail and
// sgShader_ParticleVolume (with the particle volume's drawing helpers),
// 0x00174427-0x00174F78.
//
// File name: hypothesis (the classes, RTTI, and their program names
// "SG_Shader_Particle*"). Its .data (0x002E210C-0x002E2157: programs, group
// word, the volume's changed flag and density, the bullet trail's fade
// distances) precedes the header-defined static string 0x002E2158; the type
// descriptors and the volume / trail constants follow it. Linked after a
// data-only translation unit (the normal map pixel shader names, 0x002E20E4)
// and before SG_Shader_Reflection.cpp (0x00174F79). See
// docs/findings/SG_Shader_Particle.md.
//
// The volume ("rain"/"dust" box around the camera, hypothesis) is drawn by
// SG\MG_Display.cpp code (0x0015A4A3) with the streak buffer made by
// 0x00174E85; its vertex constants are one static block (0x00367B80, 18
// registers) filled by the setters and by slot 2.
#include "SU/SU_DataSet_Registration.h"

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderUtility.h"
#include "unknown/VectorMath.h"

// ---- externals ----------------------------------------------------------------------
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// SG_Material.cpp: texture offset / scale of the material.
extern f32 g_sgMaterialTexOffset;   // 0x00374E68
extern f32 g_sgMaterialTexScale;    // 0x00374E6C
PON_REF(0x00374E68, &g_sgMaterialTexOffset);
PON_REF(0x00374E6C, &g_sgMaterialTexScale);

// The second device pointer (0x0032C568; the same device object in the game).
extern sgGraphicsDevice* g_sgGraphicsDevice_0032C568;
PON_REF(0x0032C568, &g_sgGraphicsDevice_0032C568);

// The frame time and the game's flags (SX2Game.cpp's .data; names descriptive).
extern f32 g_sgFrameTime_002EED2C;
PON_REF(0x002EED2C, &g_sgFrameTime_002EED2C);
extern u8 g_sgGameFlags_002EED30;
PON_REF(0x002EED30, &g_sgGameFlags_002EED30);

// The game's random generator (SX3Player.cpp's SXRandom: a 4-byte LCG state).
struct sgParticleRandom {
    u32 seed;
    x87 FloatRange_00047C7D(f32 lo, f32 hi);   // lo..hi, unrounded in ST0
};
PON_REF(0x00047C7D, &sgParticleRandom::FloatRange_00047C7D);

// The length of a vector, unrounded in ST0 (another file).
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Vec3_Length_00019E36);

// Vertex buffers (SG\SG_VertexBuffer.cpp): create (count, format) and lock.
struct sgVertexLock {
    u32 stride;     // 0x00
    u8* data;       // 0x04
    u32 count;      // 0x08
    u32 m_0C;
};
class sgVertexBuffer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void Unlock();                     // 0x10
    u8 Lock_00170CA5(sgVertexLock* lock);
    u32 m_04;
    u32 count;                                 // 0x08: vertices
};
PON_REF(0x00170CA5, &sgVertexBuffer::Lock_00170CA5);
sgVertexBuffer* sgVertexBuffer_Create_00170AC5(u32 count, int format);
PON_REF(0x00170AC5, &sgVertexBuffer_Create_00170AC5);

// The device's draw call (slot 59, 0x00161F46): primitive type 3 (hypothesis:
// line list), buffer, primitive count, start.
class sgParticleDevice : public sgGraphicsDevice {
public:
    virtual void vf38();   // 0xE0
    virtual void vf39();   // 0xE4
    virtual void vf3A();   // 0xE8
    virtual void Draw(int type, sgVertexBuffer* buffer, int count, int start);   // 0xEC
};

// ---- data -------------------------------------------------------------------------------
// The programs (registered by 0x00175846; names as in SG_ShaderRegistration.cpp).
PON_DATA(0x002E210C) u32 g_sgShader_Particle_id = 0xFFFFB000u;
PON_DATA(0x002E2110) const char* g_sgShader_Particle_name = "sgShader_Particle";
PON_DATA(0x002E2114) const char* g_sgShader_Particle_vs = "SG_Shader_Particle";
PON_DATA(0x002E2118) s32 g_sgParticleShaderGroup = 1;
PON_DATA(0x002E211C) u32 g_sgShader_ParticleCodevision_id = 0xFFFFB000u;
PON_DATA(0x002E2120) const char* g_sgShader_ParticleCodevision_name = "sgShader_ParticleCodevision";
PON_DATA(0x002E2124) const char* g_sgShader_ParticleCodevision_vs = "SG_Shader_ParticleCodevision";
PON_DATA(0x002E2128) const char* g_sgShader_ParticleCodevision_ps = "SG_Shader_ParticleCodevision";
PON_DATA(0x002E212C) u32 g_sgShader_ParticleVolume_id = 0xFFFFB000u;
PON_DATA(0x002E2130) const char* g_sgShader_ParticleVolume_name = "sgShader_ParticleVolume";
PON_DATA(0x002E2134) const char* g_sgShader_ParticleVolume_vs = "SG_Shader_ParticleVolume";
PON_DATA(0x002E2138) s32 g_sgParticleVolumeChanged = 1;      // set by the volume setters; read by no code
PON_DATA(0x002E213C) f32 g_sgParticleVolumeDensity = 1.0f;   // share of the streaks drawn
PON_DATA(0x002E2140) u32 g_sgShader_Particle_BulletTrail_id = 0xFFFFB000u;
PON_DATA(0x002E2144) const char* g_sgShader_Particle_BulletTrail_name = "sgShader_Particle_BulletTrail";
PON_DATA(0x002E2148) const char* g_sgShader_Particle_BulletTrail_vs = "SG_Shader_BulletTrail";
PON_DATA(0x002E214C) const char* g_sgShader_Particle_BulletTrail_ps = "SG_Shader_BulletTrail";
PON_DATA(0x002E2150) f32 g_sgBulletTrailFadeNear = 4.0f;
PON_DATA(0x002E2154) f32 g_sgBulletTrailFadeFar = 5.0f;
// ... and the constants after the file's static string (0x002E2158).
PON_DATA(0x002E2174) Vec3 g_sgParticleVolumeSize = {100.0f, 100.0f, 100.0f};
PON_DATA(0x002E2180) Vec3 g_sgParticleVolumeVelocity = {0.0f, -9.8f, 0.0f};   // stored * 100 by the setter
PON_DATA(0x002E2204) f32 g_sgBulletTrailC5X = 1.45f;
PON_DATA(0x002E2208) f32 g_sgBulletTrailC4W = 1.87f;
PON_DATA(0x002E220C) f32 g_sgBulletTrailWidth = 30.0f;
PON_DATA(0x002E2238) f32 g_sgParticleVolumeFadeNear = 1700.0f;
PON_DATA(0x002E223C) f32 g_sgParticleVolumeFadeFar = 2700.0f;
PON_DATA(0x002E2240) f32 g_sgParticleVolumeMinStep = 0.015f;
PON_DATA(0x002E2244) f32 g_sgParticleVolumeJump = 1000.0f;     // a larger move resets the previous matrix

// .bss
PON_DATA(0x00367A80) f32 g_sgParticleVolumeTime;               // scales the velocity offset
// The bullet trail's six vertex registers (0x00367A88).
struct sgBulletTrailConstants {
    f32 start[4];     // c0 = (start, 1)
    f32 end[4];       // c1 = (end, length): w set by slot 2
    f32 colour[4];    // c2
    f32 scale[4];     // c3 = (texture 3 width / target width, height / target height, -, -)
    f32 c4[4];        // (width, width, set by 0x00174807, 1.87)
    f32 c5[4];        // (1.45, fade near, 1 / (fade far - near), set by 0x001747F8)
};
PON_SIZE(sgBulletTrailConstants, 0x60);
PON_DATA(0x00367A88) sgBulletTrailConstants g_sgBulletTrailConstants;
PON_DATA(0x00367AE8) Vec3 g_sgParticleVolumeCentre;           // (0, 0, 0) (static initialiser 0x0021A2BA)
PON_DATA(0x00367AF4) Vec3 g_sgParticleVolumeOffset;           // (0, 0, 0) (static initialiser 0x0021A2EB)
PON_DATA(0x00367B00) Mat4 g_sgParticleVolumeMatrix[2];        // set by index (0x00174547)
// The volume's 18 vertex registers (0x00367B80; implicit constructor 0x001744E3).
struct sgParticleVolumeConstants {
    Mat4 transform[2];   // c0-c7: (scale, offset) * matrix, (scale, offset) * previous matrix
    f32 c8[4];           // offset + velocity * time / size, 1
    f32 c9[4];           // -velocity * step / size, 0
    f32 c10[4];          // 1 / size, 0
    f32 c11[4];          // 0
    f32 c12[4];          // direction, 0
    f32 c13[4];
    f32 c14[4];          // zeroed by the constructor
    f32 c15[4];          // the colour static
    f32 c16[4];          // zeroed by the constructor
    f32 c17[4];          // (fade near, 1 / (far - near), -, -)
};
PON_SIZE(sgParticleVolumeConstants, 0x120);
PON_DATA(0x00367B80) sgParticleVolumeConstants g_sgParticleVolumeConstants;
PON_DATA(0x00367CA0) Mat4 g_sgParticleVolumePrevMatrix;       // identity (static initialiser 0x0021A326)
PON_DATA(0x00367CE0) Vec3 g_sgBulletTrailTarget;              // (0, 0, 0) (static initialiser 0x0021A336)
PON_DATA(0x00367CEC) f32 g_sgParticleVolumeColour[4];         // slot 2's function-local static (7, 0, 0, 0)
PON_DATA(0x00367CFC) u32 g_sgParticleVolumeColourGuard;

// The implicit constructor of the volume's block: the two matrices (empty
// constructor through the array constructor) and two zeroed registers.
struct sgParticleVolumeConstantsInit {
    sgParticleVolumeConstantsInit();
};

// ---- functions --------------------------------------------------------------------------

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF1FC:0x5A5A5A5A
PON_FUNC(0x00174427) sgShader_Particle::sgShader_Particle() {
    u32* m = (u32*)m_unknown10;
    m[0] = 0;
    m[1] = 0;
    m[2] = 0;
    m[3] = 0;
}

// Slot 2: pixel c0 = (offset, offset, offset, scale) of the material's texture
// coordinates (the D3D setter runs for real).
// PON_TEST: conv=thiscall ret=void poke=0x00374E68:float poke=0x00374E6C:float
// PON_TEST: poke=0x0022BE58:0x4CA00000 poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CC00000
// PON_TEST: poke=0x4CA00784:0x4CD00000 poke=0x4CD00008:0x4CE00000 execute=0x0021D570
PON_FUNC(0x00174447) void sgShader_Particle::vf02() {
    f32 c[4];
    c[0] = g_sgMaterialTexOffset;
    c[1] = g_sgMaterialTexOffset;
    c[2] = g_sgMaterialTexOffset;
    c[3] = g_sgMaterialTexScale;
    D3DDevice_SetPixelShaderConstant(0, c, 1);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF20C:0x5A5A5A5A
PON_FUNC(0x00174480) sgShader_ParticleCodevision::sgShader_ParticleCodevision() {}

// Slot 2: vertex c0 = (texture 1 width, height, 0, 0) (signed conversions).
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_TEST: poke=0x4D000094:0x4C200000 execute=0x00160EC3
// PON_TEST: poke=0x4C200004:{256|0x80000001|5|0xFFFFFFFF} poke=0x4C200008:{0xFFFFFF81|128|3|0x7FFFFFC1}
// PON_TEST: poke=0x0022BE60:0x4C800000 poke=0x0022BE64:0x4C900000 execute=0x00160E3F,0x0021F2F0,0x0021F290
// PON_TEST: poke=0x0022BE58:0x4CA00000 poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CC00000
PON_FUNC(0x00174492) void sgShader_ParticleCodevision::vf02() {
    sgTextureInfo* texture = g_sgGraphicsDevice_003282D8->GetTexture(1);
    f32 c[4];
    c[0] = (f32)(s32)texture->width;
    c[1] = (f32)(s32)texture->height;
    c[2] = 0.0f;
    c[3] = 0.0f;
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(0, c, 1);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001744E3) sgParticleVolumeConstantsInit::sgParticleVolumeConstantsInit() {
    sgParticleVolumeConstants* c = (sgParticleVolumeConstants*)this;
    VectorConstructorIterator_00011087(c->transform, 0x40, 2, (void*)&EmptyCtor_000FA33B);
    c->c14[0] = 0.0f;
    c->c14[1] = 0.0f;
    c->c14[2] = 0.0f;
    c->c14[3] = 0.0f;
    c->c16[0] = 0.0f;
    c->c16[1] = 0.0f;
    c->c16[2] = 0.0f;
    c->c16[3] = 0.0f;
}

// ---- the volume's setters (each marks the volume changed, except 0x00174568) ----
// PON_TEST: args=float ret=void
PON_FUNC(0x0017452E) void sgShader_ParticleVolume_SetDensity(f32 density) {
    g_sgParticleVolumeDensity = density;
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args={0|1},ptr ret=void execute=0x001101ED
PON_FUNC(0x00174547) void sgShader_ParticleVolume_SetMatrix(int index, const Mat4* matrix) {
    g_sgParticleVolumeMatrix[index] = *matrix;
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00174568) void sgShader_ParticleVolume_SetOffset(const Vec3* offset) {
    g_sgParticleVolumeOffset.x = offset->x;
    g_sgParticleVolumeOffset.y = offset->y;
    g_sgParticleVolumeOffset.z = offset->z;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00174593) void sgShader_ParticleVolume_SetVelocity(const Vec3* velocity) {
    f32 scale = 100.0f;
    g_sgParticleVolumeVelocity.x = velocity->x * scale;
    g_sgParticleVolumeVelocity.y = velocity->y * scale;
    g_sgParticleVolumeVelocity.z = velocity->z * scale;
    g_sgParticleVolumeChanged = 1;
}

// The box size, and c10 = its inverse.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x001745DC) void sgShader_ParticleVolume_SetSize(const Vec3* size) {
    g_sgParticleVolumeSize.x = size->x;
    g_sgParticleVolumeSize.y = size->y;
    g_sgParticleVolumeSize.z = size->z;
    g_sgParticleVolumeConstants.c10[0] = 1.0f / size->x;
    g_sgParticleVolumeConstants.c10[1] = 1.0f / size->y;
    g_sgParticleVolumeConstants.c10[2] = 1.0f / size->z;
    g_sgParticleVolumeConstants.c10[3] = 0.0f;
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0017464E) void sgShader_ParticleVolume_SetCentre(const Vec3* centre) {
    g_sgParticleVolumeCentre.x = centre->x;
    g_sgParticleVolumeCentre.y = centre->y;
    g_sgParticleVolumeCentre.z = centre->z;
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00174683) void sgShader_ParticleVolume_SetC14(const f32* value) {
    g_sgParticleVolumeConstants.c14[0] = value[0];
    g_sgParticleVolumeConstants.c14[1] = value[1];
    g_sgParticleVolumeConstants.c14[2] = value[2];
    g_sgParticleVolumeConstants.c14[3] = value[3];
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001746C5) void sgShader_ParticleVolume_SetC16(const f32* value) {
    g_sgParticleVolumeConstants.c16[0] = value[0];
    g_sgParticleVolumeConstants.c16[1] = value[1];
    g_sgParticleVolumeConstants.c16[2] = value[2];
    g_sgParticleVolumeConstants.c16[3] = value[3];
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00174707) void sgShader_ParticleVolume_SetDirection(const Vec3* direction) {
    g_sgParticleVolumeConstants.c12[0] = direction->x;
    g_sgParticleVolumeConstants.c12[1] = direction->y;
    g_sgParticleVolumeConstants.c12[2] = direction->z;
    g_sgParticleVolumeConstants.c12[3] = 0.0f;
    g_sgParticleVolumeChanged = 1;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x00174747) void sgShader_ParticleVolume_SetTime(f32 time) {
    g_sgParticleVolumeTime = time;
    g_sgParticleVolumeChanged = 1;
}

// The previous matrix = the current one.
// PON_TEST: ret=void execute=0x001101ED
PON_FUNC(0x00174760) void sgShader_ParticleVolume_ResetPrevious() {
    g_sgParticleVolumePrevMatrix = g_sgParticleVolumeMatrix[0];
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF21C:0x5A5A5A5A
PON_FUNC(0x00174770) sgShader_Particle_BulletTrail::sgShader_Particle_BulletTrail() {}

// ---- the bullet trail's setters ----
// PON_TEST: args=ptr ret=void
PON_FUNC(0x00174782) void sgShader_BulletTrail_SetStart(const Vec3* p) {
    g_sgBulletTrailConstants.start[0] = p->x;
    g_sgBulletTrailConstants.start[1] = p->y;
    g_sgBulletTrailConstants.start[2] = p->z;
    g_sgBulletTrailConstants.start[3] = 1.0f;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001747BD) void sgShader_BulletTrail_SetEnd(const Vec3* p) {
    g_sgBulletTrailConstants.end[0] = p->x;
    g_sgBulletTrailConstants.end[1] = p->y;
    g_sgBulletTrailConstants.end[2] = p->z;
    g_sgBulletTrailConstants.end[3] = 1.0f;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x001747F8) void sgShader_BulletTrail_SetC5W(f32 value) {
    g_sgBulletTrailConstants.c5[3] = value;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x00174807) void sgShader_BulletTrail_SetC4Z(f32 value) {
    g_sgBulletTrailConstants.c4[2] = value;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x00174816) void sgShader_BulletTrail_SetFadeNear(f32 value) {
    g_sgBulletTrailFadeNear = value;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x00174825) void sgShader_BulletTrail_SetFadeFar(f32 value) {
    g_sgBulletTrailFadeFar = value;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00174834) void sgShader_BulletTrail_SetTarget(const Vec3* p) {
    g_sgBulletTrailTarget.x = p->x;
    g_sgBulletTrailTarget.y = p->y;
    g_sgBulletTrailTarget.z = p->z;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0017485F) void sgShader_BulletTrail_SetColour(const f32* colour) {
    g_sgBulletTrailConstants.colour[0] = colour[0];
    g_sgBulletTrailConstants.colour[1] = colour[1];
    g_sgBulletTrailConstants.colour[2] = colour[2];
    g_sgBulletTrailConstants.colour[3] = colour[3];
}

// Slot 2: c1.w = |target - end| (x87, rounded once), c3.xy = texture 3 size /
// render target size (sizes unsigned on the x87 stack, the texture size
// rounded to float before the division), c4.xy = width, c4.w = 1.87,
// c5.xyz = (1.45, fade near, 1 / (far - near)); six registers from c0 through
// the device pointer 0x0032C568.
// PON_TEST: conv=thiscall ret=void seeds=256 poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_TEST: poke=0x0032C568:0x4D000000 poke=0x4D000090:0x4C100000 poke=0x4D00009C:0x4C200000
// PON_TEST: poke=0x4D00024C:0x4C300000 poke=0x4C300000:0x4C310000 poke=0x4C310018:0x00171A49 poke=0x4C31001C:0x00171A49
// PON_TEST: stub=0x00171A49:{640|0x80000001|3|0xFFFFFFFF|0x01000001}
// PON_TEST: poke=0x4C200004:{256|0x80000001|5|0xFFFFFFFF|0x01000001} poke=0x4C200008:{0xFFFFFF81|128|3|0x7FFFFFC1|0x01000001}
// PON_TEST: execute=0x00160EC3,0x0016094E,0x00019E36,0x001F91A8
// PON_TEST: poke=0x00367CE0:float poke=0x00367CE4:float poke=0x00367CE8:float
// PON_TEST: poke=0x00367A98:float poke=0x00367A9C:float poke=0x00367AA0:float
// PON_TEST: poke=0x002E2150:float poke=0x002E2154:{0x40A00000|0x40800000|0x7FC00000}
PON_FUNC(0x00174897) void sgShader_Particle_BulletTrail::vf02() {
    sgBulletTrailConstants& c = g_sgBulletTrailConstants;
    Vec3 d;
    d.x = g_sgBulletTrailTarget.x - c.end[0];
    d.y = g_sgBulletTrailTarget.y - c.end[1];
    d.z = g_sgBulletTrailTarget.z - c.end[2];
    c.end[3] = (f32)Vec3_Length_00019E36(&d);
    sgTextureInfo* texture = g_sgGraphicsDevice_003282D8->GetTexture(3);
    sgRenderTarget* target = g_sgGraphicsDevice_003282D8->GetRenderTarget();
    f32 w = (f32)(x87)texture->width;
    c.scale[0] = (f32)((x87)w / (x87)target->GetWidth());
    f32 h = (f32)(x87)texture->height;
    x87 sy = (x87)h / (x87)target->GetHeight();
    c.c4[0] = g_sgBulletTrailWidth;
    c.c4[1] = g_sgBulletTrailWidth;
    c.c4[3] = g_sgBulletTrailC4W;
    c.c5[0] = g_sgBulletTrailC5X;
    c.c5[1] = g_sgBulletTrailFadeNear;
    c.c5[2] = 1.0f / (g_sgBulletTrailFadeFar - g_sgBulletTrailFadeNear);
    c.scale[1] = (f32)sy;
    g_sgGraphicsDevice_0032C568->SetVertexShaderConstant(0, &c, 6);
}

// Velocity (0, 0, -9.4), centre (0, 0, 0), size (1, 1, 1) and direction
// (0, 0, -0.5) through the setters.
// PON_TEST: conv=thiscall ret=ptr poke=0x002AF22C:0x5A5A5A5A
PON_FUNC(0x001749FA) sgShader_ParticleVolume::sgShader_ParticleVolume() {
    Vec3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = -9.4f;
    sgShader_ParticleVolume_SetVelocity(&v);
    sgShader_ParticleVolume_SetCentre(&g_vec3Zero_0030BFC0);
    v.x = 1.0f;
    v.y = 1.0f;
    v.z = 1.0f;
    sgShader_ParticleVolume_SetSize(&v);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = -0.5f;
    sgShader_ParticleVolume_SetDirection(&v);
}

// Slot 2: when the volume's matrix moved more than 1000 since the previous
// one, the previous matrix is reset to it; c0-c7 = scale(size) * translate(
// centre - size / 2) * (matrix, previous matrix); c8 = offset + velocity * time
// / size; c9 = -velocity * step / size, the step being the frame time clamped
// to [0.015, 1/15] (0.015 with game flag 1); c11 = 0; c15 = a function-local
// static (7, 0, 0, 0); c17.xy = (fade near, 1 / (far - near)); 18 registers
// through the device pointer 0x0032C568.
// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x0032C568:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_TEST: execute=0x001101ED,0x0011012B,0x00110252
// PON_TEST: poke=0x00367B30:float poke=0x00367B34:{0x3F800000|0x7FC00000|0xC4800000} poke=0x00367B38:float
// PON_TEST: poke=0x00367CD0:{0x3F800000|0x44800000|0x44FA0000} poke=0x00367CD4:float poke=0x00367CD8:float
// PON_TEST: poke=0x00367B00:float poke=0x00367B14:float poke=0x00367B28:float poke=0x00367B3C:0x3F800000
// PON_TEST: poke=0x00367CA0:float poke=0x00367CB4:float poke=0x00367CC8:float
// PON_TEST: poke=0x002E2174:float poke=0x002E2178:float poke=0x002E217C:{0x42C80000|0|0x7FC00000}
// PON_TEST: poke=0x00367AE8:float poke=0x00367AEC:float poke=0x00367AF0:float poke=0x00367A80:float
// PON_TEST: poke=0x00367AF4:float poke=0x00367AF8:float poke=0x00367AFC:float
// PON_TEST: poke=0x002EED2C:{0x3C23D70A|0x3E000000|0x3C000000|0x7FC00000} poke=0x002EED30:{0|1|2}
// PON_TEST: poke=0x002E2240:{0x3C75C290|0x7FC00000} poke=0x00367CFC:{0|1|3}
// PON_TEST: poke=0x002E2238:float poke=0x002E223C:float
PON_FUNC(0x00174A85) void sgShader_ParticleVolume::vf02() {
    sgParticleVolumeConstants& c = g_sgParticleVolumeConstants;
    f32 dx = g_sgParticleVolumePrevMatrix.m[12] - g_sgParticleVolumeMatrix[0].m[12];
    f32 dy = g_sgParticleVolumePrevMatrix.m[13] - g_sgParticleVolumeMatrix[0].m[13];
    f32 dz = g_sgParticleVolumePrevMatrix.m[14] - g_sgParticleVolumeMatrix[0].m[14];
    f32 dist2 = dx * dx + dy * dy + dz * dz;
    f32 jump = g_sgParticleVolumeJump;
    if (dist2 >= jump * jump)
        g_sgParticleVolumePrevMatrix = g_sgParticleVolumeMatrix[0];
    Vec3 size = g_sgParticleVolumeSize;
    Vec3 centre = g_sgParticleVolumeCentre;
    c.c11[0] = 0.0f;
    c.c11[1] = 0.0f;
    c.c11[2] = 0.0f;
    c.c11[3] = 0.0f;
    Mat4 scale(g_mat4Identity);
    scale.m[0] = size.x;
    scale.m[5] = size.y;
    scale.m[10] = size.z;
    Mat4 offset(g_mat4Identity);
    offset.m[12] = centre.x - size.x * 0.5f;
    offset.m[13] = centre.y - size.y * 0.5f;
    offset.m[14] = centre.z - size.z * 0.5f;
    offset.m[15] = 1.0f;
    Mat4 box;
    box.SetProduct(&scale, &offset);
    c.transform[0].SetProduct(&box, &g_sgParticleVolumeMatrix[0]);
    c.transform[1].SetProduct(&box, &g_sgParticleVolumePrevMatrix);
    f32 time = g_sgParticleVolumeTime;
    f32 gx = g_sgParticleVolumeVelocity.x * time;
    f32 gy = g_sgParticleVolumeVelocity.y * time;
    f32 gz = g_sgParticleVolumeVelocity.z * time;
    f32 ix = 1.0f / size.x;
    f32 iy = 1.0f / size.y;
    f32 iz = 1.0f / size.z;
    c.c8[0] = g_sgParticleVolumeOffset.x + ix * gx;
    c.c8[1] = g_sgParticleVolumeOffset.y + iy * gy;
    c.c8[2] = g_sgParticleVolumeOffset.z + iz * gz;
    c.c8[3] = 1.0f;
    f32 step = g_sgFrameTime_002EED2C;
    f32 minStep = g_sgParticleVolumeMinStep;
    if (minStep > step)
        step = minStep;
    const f32 maxStep = 0x1.111112p-4f;   // 1/15
    if (step > maxStep)
        step = maxStep;
    if (g_sgGameFlags_002EED30 & 1)
        step = minStep;
    f32 neg = 0.0f - step;
    c.c9[0] = ix * (g_sgParticleVolumeVelocity.x * neg);
    c.c9[1] = iy * (g_sgParticleVolumeVelocity.y * neg);
    c.c9[2] = iz * (g_sgParticleVolumeVelocity.z * neg);
    c.c9[3] = 0.0f;
    if (!(g_sgParticleVolumeColourGuard & 1)) {
        g_sgParticleVolumeColourGuard |= 1;
        g_sgParticleVolumeColour[0] = 7.0f;
        g_sgParticleVolumeColour[1] = 0.0f;
        g_sgParticleVolumeColour[2] = 0.0f;
        g_sgParticleVolumeColour[3] = 0.0f;
    }
    c.c15[0] = g_sgParticleVolumeColour[0];
    c.c15[1] = g_sgParticleVolumeColour[1];
    c.c15[2] = g_sgParticleVolumeColour[2];
    c.c15[3] = g_sgParticleVolumeColour[3];
    c.c17[0] = g_sgParticleVolumeFadeNear;
    c.c17[1] = 1.0f / (g_sgParticleVolumeFadeFar - g_sgParticleVolumeFadeNear);
    g_sgGraphicsDevice_0032C568->SetVertexShaderConstant(0, &c, 18);
}

// Draws the volume's streak buffer: the volume's vertex shader, then
// (count * density, clamped to 0..count) / 2 primitives of type 3. Called by
// 0x0015A4A3.
// PON_TEST: args=ptr ret=void seeds=96 poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_TEST: poke=0x40000108:{0|1|7|800|0xFFFFFFFB|0x7FFFFFFF}
// PON_TEST: poke=0x002E213C:{0x3F800000|0x3F000000|0x40000000|0xBF800000|0x7FC00000|0x3E99999A}
PON_FUNC(0x00174E2F) void sgShader_ParticleVolume_Draw(sgVertexBuffer* buffer) {
    sgParticleDevice* device = (sgParticleDevice*)g_sgGraphicsDevice_003282D8;
    device->SetVertexShader(g_sgShader_ParticleVolume_id, 0);
    s32 total = (s32)buffer->count;
    s32 n = (s32)((f32)total * g_sgParticleVolumeDensity);
    if (n < 0)
        n = 0;
    if (n > total)
        n = total;
    device->Draw(3, buffer, n / 2, 0);
}

// The volume's streak buffer: `count` pairs of vertices at the same random
// point of the unit box (x, y, z each in -1..1 from a generator seeded with
// 0xA8EB; the first of each pair has w = 0, the second w = 1). Called by
// 0x0015BAEA (SG\MG_Display.cpp) with 400.
// PON_TEST: args={0|1|2|5|0xFFFFFFFF} ret=ptr seeds=64 stub=0x00170AC5:0x4B000000
// PON_TEST: poke=0x4B000000:0x4B100000 poke=0x4B100010:0x00023ECD
// PON_TEST: out=0x00170CA5:0@0:{16|20} out=0x00170CA5:0@4:0x4C000000 execute=0x00047C7D
PON_FUNC(0x00174E85) sgVertexBuffer* sgShader_ParticleVolume_CreateStreaks(int count) {
    sgVertexBuffer* buffer = sgVertexBuffer_Create_00170AC5(count * 2, 2);
    sgVertexLock lock;
    lock.data = NULL;
    lock.count = 0;
    lock.stride = 0;
    lock.m_0C = 0;
    buffer->Lock_00170CA5(&lock);
    sgParticleRandom random;
    random.seed = 0xA8EB;
    for (int i = 0; count > 0; count--, i += 2) {
        f32 a = (f32)random.FloatRange_00047C7D(-1.0f, 1.0f);
        f32 b = (f32)random.FloatRange_00047C7D(-1.0f, 1.0f);
        x87 x = random.FloatRange_00047C7D(-1.0f, 1.0f);
        f32* v = (f32*)(lock.data + i * lock.stride);
        v[0] = (f32)x;
        v[3] = 0.0f;
        v[1] = b;
        v[2] = a;
        v = (f32*)(lock.data + (i + 1) * lock.stride);
        v[2] = a;
        v[0] = (f32)x;
        v[1] = b;
        v[3] = 1.0f;
    }
    buffer->Unlock();
    return buffer;
}
