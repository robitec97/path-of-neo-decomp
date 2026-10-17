// SX3PostFX.cpp - Z:\M3\Code\Matrix\Shared\Rendering\SX3PostFX.cpp (__FILE__ of
// the allocations in 0x000AA8A7, 0x000AA916, 0x000AA95C, 0x000AACB3, 0x000AAF0D,
// 0x000AB265, 0x000AB2F4), functions 0x000A971B-0x000AB6C7. See SX3PostFX.h and
// docs/findings/SX3PostFX.md.
//
// Bounds: SX3MaterialLibrary.cpp ends with 0x000A96BA; its .rdata ends with
// "Platform: " and this file's starts with "PS2DDraw1". The four small helpers
// at the start (a Vec4 copy, a matrix * point, the ramp setter and a thunk) are
// used by this file (the first two also elsewhere) and are taken as its own.
// SX3Prim.cpp starts at 0x000AB6C8.
#include "Matrix/Shared/Rendering/SX3PostFX.h"

#include <pon/crt.h>

#include "unknown/SXAlloc.h"

void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

#define SX3POSTFX_FILE "Z:\\M3\\Code\\Matrix\\Shared\\Rendering\\SX3PostFX.cpp"

// ---- externals -------------------------------------------------------------------------------
PON_REF(0x0030C028, &g_sinTable);
extern SX3PostFXViewport* g_postFXViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_postFXViewport_002EEC5C);
// Game state flags; bit 0 freezes the effects (pause).
extern u32 g_postFXGameFlags_002EED30;
PON_REF(0x002EED30, &g_postFXGameFlags_002EED30);
// Screen-safe area scale (the platform interface, SXCamera.h).
extern f32 g_postFXSafeScaleX_002EF260;
PON_REF(0x002EF260, &g_postFXSafeScaleX_002EF260);
extern f32 g_postFXSafeScaleY_002EF264;
PON_REF(0x002EF264, &g_postFXSafeScaleY_002EF264);

// The SG screen effect records at 0x00326E58 (three of 0x50 bytes, each two
// 0x28-byte halves); the tint is record 2 (hypothesis: SG's post-process state).
struct SX3PostFXTintHalf {
    u32 m_active;          // 0x00
    u32 m_04;
    f32 m_r;               // 0x08
    u32 m_0C;
    f32 m_g;               // 0x10
    u32 m_14;
    f32 m_b;               // 0x18
    u32 m_1C;
    s32 m_frames;          // 0x20
    s32 m_elapsed;         // 0x24
};
PON_SIZE(SX3PostFXTintHalf, 0x28);
struct SX3PostFXTintRecord {
    SX3PostFXTintHalf m_current;
    SX3PostFXTintHalf m_next;
};
extern SX3PostFXTintRecord g_postFXTintRecords_00326E58[3];
PON_REF(0x00326E58, &g_postFXTintRecords_00326E58);

// The SG effect switch (0x0015D6BE returns the byte at 0x00326F4C).
u8 PostFX_SgEffectOn_0015D6BE();
PON_REF(0x0015D6BE, &PostFX_SgEffectOn_0015D6BE);

// CRT, game helpers.
extern "C" double sin(double x);
extern "C" double fabs(double x);
x87 __thiscall Vec3_Distance_PostFX_00011030(const Vec3* self, const Vec3* other);
PON_REF(0x00011030, &Vec3_Distance_PostFX_00011030);
x87 Random_Float_PostFX_0004BE19(f32 scale, BOOL positive);
PON_REF(0x0004BE19, &Random_Float_PostFX_0004BE19);
void Rim_StopGlobalScript_PostFX_00129198(u32 hash);
PON_REF(0x00129198, &Rim_StopGlobalScript_PostFX_00129198);
void Rim_StartGlobalScripts_PostFX_00129137(u32 hash);
PON_REF(0x00129137, &Rim_StartGlobalScripts_PostFX_00129137);

// The actor as far as the sources use it (SX2Actor.cpp).
struct SX3PostFXActorState {
    u8 m_000[0x5D5];
    u8 m_5D5;              // 0x5D5: bit 0 switches the RIM scripts
    u8 m_5D6;              // 0x5D6: 0x40 ends the actor's effects
};
class SX3PostFXActor {
public:
    u8 GetHardpointMatrix(s32 hardpoint, Mat4* out, s32 a3);   // 0x000AF14C
    u8 m_000[0x178];
    SX3PostFXActorState* m_178;    // 0x178
};
PON_REF(0x000AF14C, &SX3PostFXActor::GetHardpointMatrix);
struct SX3PostFXGamePointers {
    u8 m_000[0x144];
    SX3PostFXActor* m_player;      // 0x144
};
extern SX3PostFXGamePointers* g_postFXGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_postFXGamePointers_002EEC54);

// ---- data ------------------------------------------------------------------------------------
// The ripple colour byte: (1 - lift ratio) * 32 + 96; fan vertices with index & 2
// get the fan scale.
PON_DATA(0x002D0E70) f32 g_postFXColourBase = 96.0f;
PON_DATA(0x002D0E74) f32 g_postFXColourScale = 32.0f;
PON_DATA(0x002D0E78) u32 g_postFXFanMask = 2;

// ---- header helpers ----------------------------------------------------------------------------
// A Vec4 copy (returns nothing; also called by SG\Shaders code).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x000A971B) void __thiscall Vec4_Assign_000A971B(Vec4* self, const Vec4* src) {
    self->x = src->x;
    self->y = src->y;
    self->z = src->z;
    self->w = src->w;
}

// The matrix applied to (v, 1); the result is returned through the hidden pointer.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr execute=0x00110D22
PON_FUNC(0x000A9738) Vec4* __thiscall Mat4_TransformPoint4_000A9738(const Mat4* self, Vec4* result, const Vec3* v) {
    Vec4 t;
    t.x = v->x;
    t.y = v->y;
    t.z = v->z;
    t.w = 1.0f;
    self->Transform(&t, &t);
    result->x = t.x;
    result->y = t.y;
    result->z = t.z;
    result->w = t.w;
    return result;
}

// PON_TEST: conv=thiscall args=float,{0|1|30|-4} ret=void
PON_FUNC(0x000A97A3) void SX3PostFXRamp::Set(f32 target, s32 frames) {
    f32 value = m_value;
    f32 count = (f32)frames;
    m_elapsed = 0;
    m_start = value;
    m_target = target;
    m_frames = count;
    if (frames == 0)
        m_value = target;
    else
        m_step = (target - value) / count;
}

// PON_TEST: ret=bool stub=0x0015D6BE:{0|1|0x100}
PON_FUNC(0x000A97E8) u8 SX3PostFX_SgEffectOn() {
    return PostFX_SgEffectOn_0015D6BE();
}

// ---- mesh builders (PS2 era names) ---------------------------------------------------------------
// A grid of cols x rows vertices (x, y or z, 1) centred on 0, `stride` bytes apart.
// With a depth the grid lies in the x-z plane.
// PON_TEST: args={0|0x40000100},float,float,{0|0|0x3FC00000|0xC0000000},{0|1|2|3|17},{0|1|2|4|6|8},{16|12} ret=ptr seeds=96
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C000000}
PON_FUNC(0x000A97ED) f32* SX3PostFX_PS2DDraw1(f32* buffer, f32 width, f32 height, f32 depth, s32 cols, s32 rows,
                                              s32 stride) {
    if (buffer == NULL)
        buffer = (f32*)g_pfnAlloc(cols * rows * 16, "PS2DDraw1");
    memset(buffer, 0, cols * rows * 16);
    f32 stepX = (f32)((x87)width / (x87)(u32)(cols - 1));
    x87 inv = (x87)1.0f / (x87)(u32)(rows - 1);
    f32 invRows = (f32)inv;
    f32 stepY = (f32)(inv * (x87)height);
    f32 stepZ = invRows * depth;
    f32 y = height * -0.5f;
    f32 z = depth * -0.5f;
    if (stepZ != 0.0f) {
        y = z;
        stepY = stepZ;
        z = 0.0f;
    }
    f32* p = buffer;
    for (s32 r = rows; r > 0; r--) {
        f32 x = width * -0.5f;
        for (s32 c = cols; c > 0; c--) {
            p[0] = x;
            if (stepZ != 0.0f) {
                p[2] = y;
                p[1] = z;
            } else {
                p[1] = y;
                p[2] = z;
            }
            p[3] = 1.0f;
            x = x + stepX;
            p = (f32*)((u8*)p + stride);
        }
        y = y + stepY;
    }
    return buffer;
}

// Texture coordinates (u, v, 1, 1) from (u0, v0) to (u1, v1).
// PON_TEST: args={0|0x40000100},float,float,float,float,{0|1|2|4|17},{0|1|2|4|7},{16|8} ret=ptr seeds=96
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C000000}
PON_FUNC(0x000A9906) f32* SX3PostFX_PS2DDraw2(f32* buffer, f32 u0, f32 v0, f32 u1, f32 v1, s32 cols, s32 rows,
                                              s32 stride) {
    if (buffer == NULL)
        buffer = (f32*)g_pfnAlloc(cols * rows * 16, "PS2DDraw2");
    memset(buffer, 0, cols * rows * 16);
    f32 stepU = (f32)(((x87)u1 - (x87)u0) / (x87)(u32)(cols - 1));
    f32 stepV = (f32)(((x87)v1 - (x87)v0) / (x87)(u32)(rows - 1));
    f32* p = buffer;
    f32 v = v0;
    for (s32 r = rows; r > 0; r--) {
        f32 u = u0;
        for (s32 c = cols; c > 0; c--) {
            p[0] = u;
            u = u + stepU;
            p[1] = v;
            p[2] = 1.0f;
            p[3] = 1.0f;
            p = (f32*)((u8*)p + stride);
        }
        v = v + stepV;
    }
    return buffer;
}

// Index pairs (i, i + cols) for strips between rows. The original sizes the
// buffer for (rows - 1) x cols pairs but writes (rows - 1) x rows.
// PON_TEST: args={0|0x40000100},{0|1|3|16},{0|1|2|4} ret=ptr poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C000000}
PON_FUNC(0x000A99CE) s32* SX3PostFX_PS2DDraw3(s32* buffer, s32 cols, s32 rows) {
    s32 index = 0;
    if (buffer == NULL)
        buffer = (s32*)g_pfnAlloc((rows - 1) * cols * 8, "PS2DDraw3");
    s32* p = buffer;
    for (s32 r = rows - 1; r > 0; r--) {
        for (s32 c = rows; c > 0; c--) {
            p[0] = index;
            p[1] = cols + index;
            p += 2;
            index++;
        }
    }
    return buffer;
}

// A fan of `rings` rings of `segments` vertices around a centre vertex: positions
// (x, y, 0) or, with `zFlag`, (x, 0, y), radius 0.5 per ring step, and uvs.
// The sine table is a local of 40 floats (segments + segments/4 entries).
// segments 0xCCCCCCD0 (with rings 0) reaches the unsigned-to-float fix-up 0x000A9AD9: its sine table
// count wraps to 4. Rings 2^31 + 1 reach the ring count's fix-up 0x000A9B4D (the vertex count wraps:
// 4 x (2^31 + 1) + 1 = 5); positions 60 bytes below the guard page 0x4E000000 end the run at the
// first write of ring 2, after the centre and ring 1 (the ring count rounds to 2^31, scale 2^-31;
// without the fix-up it is negative). Only 32 segments or fewer stay inside the sine table: with 0xCCCCCCD0 segments and
// rings >= 1 the vertex count is huge, and the memsets stop at the guard or the lazy-page limit.
// PON_TEST: args=ptr,ptr,float,float,{0|0|0x3F800000},{0|1|4|8|16|32|0xCCCCCCD0|4},{0|1|2|3|0|0x80000001},int
// PON_TEST: ret=void seeds=160 poke=0x40000100:{0|0x4C000000|0x4DFFFFC4} poke=0x40100100:{0|0x4C100000} guard=0x4E000000
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C200000}
// PON_TEST: stub=0x001FA0A4:f{0|0.5|-0.7071067811865476|1}
PON_FUNC(0x000A9A25) void SX3PostFX_Fan(f32** positions, f32** uvs, f32, f32, f32 zFlag, u32 segments, u32 rings, s32) {
    f32 sines[40];
    f32 step;
    u32 count = segments * rings + 1;
    f32* pos = *positions;
    f32* uv = *uvs;
    if (pos == NULL) {
        pos = (f32*)g_pfnAlloc(count * 12, "DDfanpos");
        *positions = pos;
    }
    if (uv == NULL) {
        uv = (f32*)g_pfnAlloc(count * 8, "DDfanuvs");
        *uvs = uv;
    }
    memset(pos, 0, count * 12);
    memset(uv, 0, count * 8);
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    uv[0] = 0.5f;
    uv[1] = 0.5f;
    pos += 3;
    uv += 2;
    f32 angle = 0.0f;
    step = (f32)((x87)6.28318548f / (x87)segments);
    u32 quarter = segments >> 2;
    for (u32 i = 0; i < segments + quarter; i++) {
        sines[i] = (f32)sin((double)angle);
        angle = step + angle;
    }
    if (rings != 0) {
        f32 ringCount = (f32)(x87)rings;
        u32 r = 0;
        do {
            r++;
            f32 scale = (f32)(s32)r / ringCount;
            for (u32 j = 0; j < segments; j++) {
                f32 x = sines[j] * scale * 0.5f;
                f32 y = sines[quarter + j] * scale * 0.5f;
                pos[0] = x;
                if (zFlag != 0.0f) {
                    pos[2] = y;
                    pos[1] = 0.0f;
                } else {
                    pos[1] = y;
                    pos[2] = 0.0f;
                }
                uv[0] = x + 0.5f;
                uv[1] = y + 0.5f;
                pos += 3;
                uv += 2;
            }
        } while (r < rings);
    }
}

// The fan's indices: the centre and the first ring, then each ring paired with
// the next one (closing on its first vertex).
// PON_TEST: args={0|0x40000100},{0|1|3|8},{0|1|2|3} ret=ptr poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C000000}
PON_FUNC(0x000A9BE9) s32* SX3PostFX_FanIndices(s32* buffer, u32 segments, s32 rings) {
    if (buffer == NULL)
        buffer = (s32*)g_pfnAlloc((segments + (segments + 1) * (rings - 1) * 2 + 2) * 4, "PS2DDraw3");
    s32* p = buffer;
    *p++ = 0;
    s32 index = 1;
    s32 k = index;
    for (u32 j = segments; j != 0; j--)
        *p++ = k++;
    *p++ = index;
    for (s32 r = rings - 1; r > 0; r--) {
        s32 first = index;
        for (s32 j = (s32)segments; j > 0; j--) {
            p[0] = index;
            p[1] = index + (s32)segments;
            p += 2;
            index++;
        }
        p[0] = first;
        p[1] = first + (s32)segments;
        p += 2;
    }
    return buffer;
}

// ---- levels ---------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A9C77) SX3PostFXRamp::SX3PostFXRamp() {
    memset(this, 0, sizeof(SX3PostFXRamp));
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A9C8B) SX3PostFXLevels::SX3PostFXLevels() {
    m_14 = 0;
    m_00 = 0.1f;
    m_04 = 0.1f;
    m_08 = 1;
    m_0C = 0.0f;
    m_10 = 0.0f;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A9CE3) void SX3PostFXLevels::Reset() {
    m_14 = 0;
    m_00 = 0.1f;
    m_04 = 0.1f;
    m_08 = 1;
    m_0C = 0.0f;
    m_10 = 0.0f;
}

// "levels": the five ramps, some finished, one NaN; the viewport at 0x4D000000.
// PON_FIXTURE levels: poke=0x002EEC5C:0x4D000000 poke=0x4F000124:{0x3F800000|0x40000000|0x7FC00000}
// PON_FIXTURE levels: poke=0x4F000128:{0|0x3F800000|0x41200000} poke=0x4F00012C:{0|0x41200000|0x7FC00000}
// PON_FIXTURE levels: poke=0x4F000140:{0x41200000|0} poke=0x4F000144:{0|0x41200000}
// PON_FIXTURE levels: poke=0x4F000158:{0x41200000|0x3F800000} poke=0x4F00015C:{0|0x3F800000}
// PON_FIXTURE levels: poke=0x4F000170:{0x41200000|0x7FC00000} poke=0x4F000174:{0|0x41200000}
// PON_FIXTURE levels: poke=0x4F000188:{0x41200000|0x40400000} poke=0x4F00018C:{0|0x40400000|0x41200000}
// PON_TEST: conv=thiscall ret=void use=levels
PON_FUNC(0x000A9D0D) void SX3PostFXLevels::Update() {
    m_ramps[0].Update();
    m_ramps[1].Update();
    m_ramps[2].Update();
    m_ramps[3].Update();
    m_ramps[4].Update();
    SX3PostFXViewport* vp = g_postFXViewport_002EEC5C;
    vp->levels[0] = m_ramps[0].m_value;
    g_postFXViewport_002EEC5C->levels[1] = m_ramps[1].m_value;
    g_postFXViewport_002EEC5C->levels[2] = m_ramps[2].m_value;
    g_postFXViewport_002EEC5C->levels[3] = m_ramps[3].m_value;
    g_postFXViewport_002EEC5C->levels[4] = m_ramps[4].m_value;
}

// PON_TEST: conv=thiscall args=float,float,float,float,float,{0|10} ret=void poke=0x002EEC5C:0x4D000000
// PON_TEST: poke=0x4D0004BC:0x4E000000
PON_FUNC(0x000A9E2A) void SX3PostFXLevels::SetLevels(f32 r3, f32 r4, f32 r1, f32 r2, f32 r0, s32 frames) {
    g_postFXViewport_002EEC5C->postFX->m_levels.m_ramps[3].Set(r3, frames);
    g_postFXViewport_002EEC5C->postFX->m_levels.m_ramps[4].Set(r4, frames);
    g_postFXViewport_002EEC5C->postFX->m_levels.m_ramps[1].Set(r1, frames);
    g_postFXViewport_002EEC5C->postFX->m_levels.m_ramps[2].Set(r2, frames);
    g_postFXViewport_002EEC5C->postFX->m_levels.m_ramps[0].Set(r0, frames);
}

// Record 2 takes record 1's current half with the new colour (0..255 -> 0..1).
// PON_TEST: conv=thiscall args=float,float,float,float,int ret=void
PON_FUNC(0x000A9EBD) void SX3PostFXTint::Set(Vec4 colour, s32 frames) {
    g_postFXTintRecords_00326E58[2].m_current = g_postFXTintRecords_00326E58[1].m_current;
    g_postFXTintRecords_00326E58[2].m_current.m_elapsed = 0;
    g_postFXTintRecords_00326E58[2].m_current.m_r = colour.x * 0.00392156886f;
    g_postFXTintRecords_00326E58[2].m_current.m_frames = frames;
    g_postFXTintRecords_00326E58[2].m_current.m_g = colour.y * 0.00392156886f;
    g_postFXTintRecords_00326E58[2].m_current.m_b = colour.z * 0.00392156886f;
    g_postFXTintRecords_00326E58[2].m_current.m_active = 1;
    g_postFXTintRecords_00326E58[1].m_current.m_active = 1;
    g_postFXTintRecords_00326E58[2].m_next.m_active = 1;
    g_postFXTintRecords_00326E58[0].m_current.m_active = 1;
}

// ---- shake ----------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000A9F38) SX3PostFXShake::SX3PostFXShake() {
    memset(this, 0, sizeof(SX3PostFXShake));
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000A9F51) void SX3PostFXShake::Reset() {
    memset(this, 0, sizeof(SX3PostFXShake));
}

// PON_TEST: conv=thiscall ret=void stub=0x0004BE19:f{0.25|-0.5|0.333333333333|0}
// PON_TEST: poke=0x4F00010C:{0x40000000|0x3DCCCCCD} poke=0x4F000110:{0x41200000|0} poke=0x4F000114:{0|0x41200000}
PON_FUNC(0x000A9F5F) void SX3PostFXShake::Update() {
    m_ramp.Update();
    f32 amount = m_ramp.m_value;
    m_offset.x = (f32)(Random_Float_PostFX_0004BE19(1.0f, FALSE) * (x87)amount);
    m_offset.y = (f32)(Random_Float_PostFX_0004BE19(1.0f, FALSE) * (x87)amount);
    m_offset.z = (f32)(Random_Float_PostFX_0004BE19(1.0f, FALSE) * (x87)amount);
}

// Shakes from `amount` down to 0; a tint (0..100) tints the screen grey, a flash
// (0..100) sets the levels at once and brings them back to rest in twice the time.
// The tint setter keeps EDX (/GL), so it runs for real.
// PON_TEST: conv=thiscall args=float,{0|0|25|-3},{0|0|40|0x7FC00000},{0|10} ret=void poke=0x002EEC5C:0x4D000000
// PON_TEST: poke=0x4D0004BC:0x4E000000 poke=0x4E00000C:float poke=0x4E000010:float execute=0x000A9EBD
PON_FUNC(0x000A9FDA) void SX3PostFXShake::Start(f32 amount, f32 flash, f32 tint, s32 frames) {
    f32 count = (f32)frames;
    m_ramp.m_value = amount;
    m_ramp.m_start = amount;
    m_ramp.m_elapsed = 0.0f;
    m_ramp.m_target = 0.0f;
    m_ramp.m_frames = count;
    if (frames == 0)
        m_ramp.m_value = 0.0f;
    else
        m_ramp.m_step = (0.0f - amount) / count;
    SX3PostFXViewport* vp = g_postFXViewport_002EEC5C;
    if (tint != 0.0f) {
        f32 t = tint * 0.01f;
        Vec4 colour;
        colour.x = t;
        colour.y = t;
        colour.z = t;
        colour.w = 1.0f;
        vp->postFX->m_tint.Set(colour, frames);
    }
    if (flash != 0.0f) {
        f32 f = flash * 0.01f;
        f32 f15 = f * 15.0f;
        vp->postFX->m_levels.SetLevels(0.0f, 0.0f, f15, f15, f * 100.0f, 0);
        SX3PostFX* fx = g_postFXViewport_002EEC5C->postFX;
        fx->m_levels.SetLevels(0.0f, 0.0f, fx->m_levels.m_10, fx->m_levels.m_10, fx->m_levels.m_0C, frames * 2);
    }
}

// ---- the ripple -------------------------------------------------------------------------------------
// "ripple": a 2x2 or 3x2 grid (fan: 2 segments x 2 rings) at `this`, its meshes built
// by the executed builders, a ring of radius 10 and half width 4, the view matrix
// at 0x4D000000 (with a perspective w), the world matrix at +0xB8.
// PON_FIXTURE ripple: execute=0x000A97ED,0x000A9906,0x000A99CE,0x000A9A25,0x000A9BE9,0x000A9738,0x00110D22
// PON_FIXTURE ripple: execute=0x0011012B,0x001101ED,0x001105E4 stub=0x001FA0A4:f{0|0.5|-0.25|1}
// PON_FIXTURE ripple: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C000000|0x4C100000|0x4C200000|0x4C300000}
// PON_FIXTURE ripple: poke=0x4F000104:{2|3|4} poke=0x4F000108:{2|3} poke=0x4F00010C:{0x42F00000|0x41200000}
// PON_FIXTURE ripple: poke=0x4F000110:{0x3F800000|0x40000000} poke=0x4F000114:{0x40400000|0x3F800000}
// PON_FIXTURE ripple: poke=0x4F000144:{0x40800000|0x40A00000|0x7FC00000} poke=0x4F00014C:{0x3F800000|0}
// PON_FIXTURE ripple: poke=0x4F000150:{0x41200000|0|0x40A00000} poke=0x4F000154:0x42200000 poke=0x4F00015C:{0|0xBF800000}
// PON_FIXTURE ripple: poke=0x4F000160:{0x41200000|0x4C000001} poke=0x4F000168:{0|0x3F800000}
// PON_FIXTURE ripple: poke=0x4F00016C:{0xBF800000|0x42C80000|0|0x42C80000} poke=0x4F000170:{0|0x42C80000|0}
// PON_FIXTURE ripple: poke=0x4F000174:{0|0|1000|0x3FF} poke=0x4F000178:{0|0|500|0x3FE} poke=0x4F00017C:{8|8|30} poke=0x4F000180:{8|8|200}
// PON_FIXTURE ripple: poke=0x4F000184:9 poke=0x4F000188:{9|300} poke=0x4F00018C:0x40000000 poke=0x4F000190:{0x3FC00000|0x3F000000}
// PON_FIXTURE ripple: poke=0x4F000194:{0x3F800000|0} poke=0x4F000198:{0x3F800000|0x40000000}
// PON_FIXTURE ripple: poke=0x4F00019C:{0|0x40000000} poke=0x4F0001A0:0 poke=0x4F0001A4:{0|0x3F800000}
// PON_FIXTURE ripple: poke=0x4F0001A8:{0|0|0x4C000000} poke=0x4F0001AC:0x4C100000 poke=0x4F0001B0:0x4C200000 poke=0x4F0001B4:{0|0x4C300000}
// PON_FIXTURE ripple: poke=0x4F0001B8:0x3F800000 poke=0x4F0001CC:0x3F800000 poke=0x4F0001E0:0x3F800000 poke=0x4F0001F4:0x3F800000
// PON_FIXTURE ripple: poke=0x4F0001E8:{0|0x3F800000} poke=0x4F0001EC:{0|0x40000000} poke=0x4F0001F0:0
// PON_FIXTURE ripple: poke=0x002EED30:{0|0|1} poke=0x002EF260:{0x3F800000|0x3F666666} poke=0x002EF264:{0x3F800000|0x3F4CCCCD}
// PON_FIXTURE ripple: poke=0x4D000000:0x3F800000 poke=0x4D000014:0x3F800000 poke=0x4D000018:{0|0x3F800000}
// PON_FIXTURE ripple: poke=0x4D00001C:{0x3F800000|0} poke=0x4D000024:0 poke=0x4D000028:0 poke=0x4D00002C:0
// PON_FIXTURE ripple: poke=0x4D00003C:{0x40000000|0x3F800000} poke=0x4D000004:0 poke=0x4D000008:0 poke=0x4D00000C:0
// PON_FIXTURE ripple: poke=0x4D000010:0 poke=0x4D000020:0 poke=0x4D000030:0 poke=0x4D000034:0 poke=0x4D000038:0
// "sintab": sine / cosine entries for phase 0 stepping by 8 (the table is .bss, filled at run time).
// PON_FIXTURE sintab: poke=0x0030C048:0xBF400000 poke=0x0030C448:0x3E800000 poke=0x0030C068:0x3E800000 poke=0x0030C468:0x3F7FFFB1 poke=0x0030C088:0x3F7FFFB1 poke=0x0030C488:0x3F000000
// PON_FIXTURE sintab: poke=0x0030C0A8:0x3F000000 poke=0x0030C4A8:0xBF400000 poke=0x0030C0C8:0xBF400000 poke=0x0030C4C8:0x3E800000 poke=0x0030C0E8:0x3E800000 poke=0x0030C4E8:0x3F7FFFB1
// PON_FIXTURE sintab: poke=0x0030C108:0x3F7FFFB1 poke=0x0030C508:0x3F000000 poke=0x0030C128:0x3F000000 poke=0x0030C528:0xBF400000 poke=0x0030C148:0xBF400000 poke=0x0030C548:0x3E800000
// PON_FIXTURE sintab: poke=0x0030C168:0x3E800000 poke=0x0030C568:0x3F7FFFB1 poke=0x0030C188:0x3F7FFFB1 poke=0x0030C588:0x3F000000 poke=0x0030C1A8:0x3F000000 poke=0x0030C5A8:0xBF400000
// PON_FIXTURE sintab: poke=0x0030C1C8:0xBF400000 poke=0x0030C5C8:0x3E800000 poke=0x0030C1E8:0x3E800000 poke=0x0030C5E8:0x3F7FFFB1
// PON_FIXTURE ripple: stub=0x00011030:f{8|13|5|11.5|20|6.5|12|10|33554432|33554432}
// PON_TEST: conv=thiscall args={0|0|0x4D000000|0x4D000000} ret=void seeds=256 use=ripple,sintab
// PON_TEST: poke=0x4F000100:{0x1|0x3|0x5|0x9|0x11|0x31|0x51|0x19|0x1D|0x7|0xD|0x59|0xB|0x1B|0x5B|0x3B}
// The ring test runs on the x87 stack (radius - width unrounded); the
// distance and the fabs of (d - radius) / width are x87 values.
PON_FUNC(0x000AA11A) void SX3PostFXRipple::Run(const Mat4* viewProj) {
    if (m_positions == NULL || (m_flags & 2)) {
        if (m_flags & 8) {
            SX3PostFX_Fan(&m_positions, &m_uvs, 1.0f, 1.0f, 0.0f, m_cols, m_rows, 0xC);
            m_indices = SX3PostFX_FanIndices(m_indices, m_cols, m_rows);
        } else {
            if (viewProj == NULL)
                m_positions = SX3PostFX_PS2DDraw1(m_positions, 1.0f, 1.0f, 0.0f, m_cols, m_rows, 0xC);
            else
                m_positions = SX3PostFX_PS2DDraw1(m_positions, 1.0f, 0.0f, 1.0f, m_cols, m_rows, 0xC);
            m_uvs = SX3PostFX_PS2DDraw2(m_uvs, 0.0f, 0.0f, 1.0f, 1.0f, m_cols, m_rows, 8);
            m_indices = SX3PostFX_PS2DDraw3(m_indices, m_cols, m_rows);
        }
        if (m_colours == NULL)
            m_colours = (u8*)g_pfnAlloc(m_rows * m_cols * 4, "ripplecolor");
        memset(m_colours, 0x80, m_rows * m_cols * 4);
    }
    u32 flags = m_flags;
    s32 count;
    if (flags & 8)
        count = m_rows * m_cols + 1;
    else
        count = m_rows * m_cols;
    if (!(g_postFXGameFlags_002EED30 & 1)) {
        m_time = m_time + 1.0f;
        m_width = m_widthStep + m_width;
        m_height = m_heightStep + m_height;
        m_radius = m_radiusStep + m_radius;
    }
    if (m_time > m_duration && m_duration != -1.0f) {
        m_width = m_widthStart;
        m_height = m_heightStart;
        m_time = 0.0f;
        m_radius = m_radiusStart;
        m_flags = flags & ~1u;
        return;
    }
    if (viewProj == NULL) {
        s32 phaseU = m_phaseU;
        s32 phaseV = m_phaseV;
        u8 order[16] = {7, 5, 10, 2, 13, 9, 0, 11, 3, 12, 8, 14, 1, 15, 6, 4};
        for (s32 i = 0; i < count; i++) {
            f32* p = &m_positions[i * 3];
            if ((m_flags & 8) && (g_postFXFanMask & i)) {
                p[0] = (m_fanScale * p[0]) * m_scale[0];
                p[1] = (m_fanScale * m_scale[1]) * p[1];
                p[2] = (m_fanScale * p[2]) * m_scale[2];
            } else {
                p[0] = p[0] * m_scale[0];
                p[1] = m_scale[1] * p[1];
                p[2] = p[2] * m_scale[2];
            }
        }
        if (m_flags & 0x10) {
            for (s32 k = 0; k < count; k++) {
                s32 index = order[k & 15] + (k & ~15);
                if (index >= count)
                    index = k;
                m_phaseU += m_phaseStepU;
                m_phaseV += m_phaseStepV;
                if (m_phaseU > 0x3FF)
                    m_phaseU -= 0x400;
                if (m_phaseV > 0x3FF)
                    m_phaseV -= 0x400;
                if (m_flags & 0x20) {
                    f32* uv = &m_uvs[index * 2];
                    uv[0] = (g_sinTable[m_phaseU] * m_wobbleUV) * m_wobble + uv[0];
                    uv[1] = (g_sinTable[0x100 + m_phaseV] * m_wobbleUV) * m_wobble + uv[1];
                } else if (m_flags & 0x40) {
                    f32* p = &m_positions[index * 3];
                    p[0] = (g_sinTable[m_phaseU] * m_wobblePos) * m_wobble + p[0];
                    p[1] = (g_sinTable[0x100 + m_phaseV] * m_wobblePos) * m_wobble + p[1];
                    p[2] = (g_sinTable[0x100 + m_phaseV] * m_wobblePos) * m_wobble + p[2];
                }
            }
        }
        s32 u = m_phaseRateU + phaseU;
        s32 v = m_phaseRateV + phaseV;
        m_phaseU = u;
        m_phaseV = v;
        if (u > 0x3FF)
            m_phaseU = u - 0x400;
        if (v > 0x3FF)
            m_phaseV = v - 0x400;
        return;
    }

    f32 ratio = m_height / m_heightMax;
    if (0.0f > ratio)
        ratio = 0.0f;
    Mat4 world;
    if (flags & 4) {
        Mat4 view(*viewProj);
        world = m_matrix;
        world.Multiply(&view);
    }
    for (s32 i = 0; i < count; i++) {
        f32* p = &m_positions[i * 3];
        p[0] = p[0] * m_scale[0] + m_centre.x;
        p[1] = p[1] * m_scale[1] + m_centre.y;
        p[2] = p[2] * m_scale[2] + m_centre.z;
        Vec4 out;
        Vec4* screen;
        if (m_flags & 4) {
            Vec3 local;
            local.x = p[0] - m_matrix.m[12];
            local.y = p[1] - m_matrix.m[13];
            local.z = p[2] - m_matrix.m[14];
            screen = Mat4_TransformPoint4_000A9738(&world, &out, &local);
        } else {
            screen = Mat4_TransformPoint4_000A9738(viewProj, &out, (const Vec3*)p);
        }
        f32 w = screen->w;
        f32 x = screen->x;
        f32 y = screen->y;
        f32 inv = 1.0f / w;
        m_uvs[i * 2] = ((x * inv) * g_postFXSafeScaleX_002EF260 + 1.0f) * 0.5f;
        m_uvs[i * 2 + 1] = ((y * inv) * g_postFXSafeScaleY_002EF264 + 1.0f) * 0.333333343f;
        f32* v = &m_uvs[i * 2 + 1];
        if (*v > 0.666666687f)
            *v = 0.666666687f;
        f32 d = (f32)Vec3_Distance_PostFX_00011030(&m_centre, (const Vec3*)&m_positions[i * 3]);
        if ((x87)d > (x87)m_radius - (x87)m_width && m_radius + m_width > d) {
            x87 q = fabs((double)(((x87)d - (x87)m_radius) / (x87)m_width));
            f32 edge = m_scale[0] * 0.5f - 50.0f;
            f32 lift = (f32)((x87)m_height - q * (x87)m_height);
            if (d > edge) {
                f32 t = 1.0f - (d - edge) * 0.0199999996f;
                if (0.0f > t)
                    t = 0.0f;
                lift = t * lift;
            }
            s32 colour;
            if (m_height != 0.0f) {
                f32 r = lift / (m_height * 0.5f);
                if (r > 1.0f)
                    r = 2.0f - r;
                colour = (s32)((1.0f - r * ratio) * g_postFXColourScale + g_postFXColourBase);
            } else {
                colour = 0x80;
            }
            m_colours[i * 4] = (u8)colour;
            m_colours[i * 4 + 1] = (u8)colour;
            m_colours[i * 4 + 2] = (u8)colour;
            m_positions[i * 3 + 1] = m_positions[i * 3 + 1] + lift;
        }
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F0001A8:{0|0x4C000000} poke=0x002EFB0C:0x7C200000
PON_FUNC(0x000AA84C) SX3PostFXRipple::~SX3PostFXRipple() {
    if (m_positions != NULL) {
        g_pfnFree(m_positions);
        g_pfnFree(m_uvs);
        g_pfnFree(m_indices);
        g_pfnFree(m_colours);
        m_positions = NULL;
    }
}

// ---- ripple slots ------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4C000000|0x4C000000} poke=0x4C000000:{0|1|3} poke=0x002EEC5C:0x4D000000
PON_FUNC(0x000AA890) void SX3PostFXRippleSlot::UpdateWorld() {
    SX3PostFXRipple* ripple = m_ripple;
    if (ripple != NULL && (ripple->m_flags & 1))
        ripple->Run(&g_postFXViewport_002EEC5C->viewProj);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0|0x4C000000} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AA8A7) void SX3PostFXRippleSlot::CreateScreen() {
    if (m_ripple == NULL) {
        m_ripple = (SX3PostFXRipple*)operator new(0xF8, SX3POSTFX_FILE, 0x30D);
        memset((void*)m_ripple, 0, 0xF8);
        m_ripple->m_flags = 0;
        m_ripple->m_cols = 16;
        m_ripple->m_rows = 16;
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4C000000|0x4C000000} poke=0x4C000000:{0|1|3}
PON_FUNC(0x000AA8E8) void SX3PostFXRippleSlot::UpdateScreen() {
    SX3PostFXRipple* ripple = m_ripple;
    if (ripple != NULL && (ripple->m_flags & 1))
        ripple->Run(NULL);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x4C000000}
PON_FUNC(0x000AA8FB) void SX3PostFXRippleSlot::Destroy() {
    if (m_ripple != NULL) {
        delete m_ripple;
        m_ripple = NULL;
    }
}

// ---- haze (+0xC4) --------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0|0x4C000000} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AA916) void SX3PostFXHaze::Create() {
    if (m_ripple == NULL) {
        m_ripple = (SX3PostFXRipple*)operator new(0xF8, SX3POSTFX_FILE, 0x368);
        memset((void*)m_ripple, 0, 0xF8);
        m_ripple->m_flags = 0;
        m_ripple->m_cols = 16;
        m_ripple->m_rows = 16;
    }
}

// PON_TEST: conv=thiscall args=ptr,int,{0|1},float,float,float,float,float,int,float,int,int ret=void
// PON_TEST: poke=0x4F000104:{0|0x4C000000} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AA95C) void SX3PostFXHaze::AddActorSource(SX3PostFXActor* actor, s32 hardpoint, s32 follow, f32 x, f32 y,
                                                       f32 z, f32 a, f32 b, s32 frames, f32 c, s32 d, s32 e) {
    if (m_ripple == NULL)
        Create();
    SX3PostFXSource* s = (SX3PostFXSource*)operator new(0x40, SX3POSTFX_FILE, 0x3B3);
    s->m_pos.x = x;
    s->m_pos.y = y;
    s->m_pos.z = z;
    s->m_18 = a;
    s->m_frame = 0;
    s->m_frames = frames;
    s->m_actor = actor;
    s->m_hardpoint = hardpoint;
    s->m_1C = b;
    s->m_20 = c;
    s->m_30 = e;
    s->m_flags = 2;
    if (follow != 0)
        s->m_flags = 6;
    s->m_38 = -1;
    s->m_34 = d;
    s->m_next = m_sources;
    m_sources = s;
}

// "sources": three sources at 0x4C000000/100/200 (linked forwards) with
// triggers / actors / ids chosen per seed.
// PON_FIXTURE sources: poke=0x4F000108:{0|0x4C000000|0x4C000000} poke=0x4C00003C:{0x4C000100|0} poke=0x4C00013C:0x4C000200
// PON_FIXTURE sources: poke=0x4C00023C:0 poke=0x4C000024:{7|8} poke=0x4C000124:{7|8} poke=0x4C000224:7
// PON_FIXTURE sources: poke=0x4C000028:{0x40000100|0x40000200} poke=0x4C000128:0x40000100 poke=0x4C000228:0x40000100
// PON_FIXTURE sources: poke=0x4C00002C:{1|2} poke=0x4C00012C:1 poke=0x4C00022C:{1|2}
// PON_FIXTURE sources: poke=0x4C000030:{5|6} poke=0x4C000130:5 poke=0x4C000230:6
// PON_TEST: conv=thiscall args={7|8|9} ret=void use=sources
PON_FUNC(0x000AAA03) void SX3PostFXHaze::RemoveTriggerSources(void* trigger) {
    SX3PostFXSource* prev = NULL;
    SX3PostFXSource* s = m_sources;
    while (s != NULL) {
        SX3PostFXSource* next = s->m_next;
        if (s->m_trigger == trigger) {
            operator delete(s);
            s = prev;
            if (prev != NULL)
                prev->m_next = next;
            else
                m_sources = next;
        }
        prev = s;
        s = next;
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000200},{1|2},{-1|5|6} ret=void use=sources
PON_FUNC(0x000AAA40) void SX3PostFXHaze::RemoveActorSources(SX3PostFXActor* actor, s32 hardpoint, s32 id) {
    SX3PostFXSource* prev = NULL;
    SX3PostFXSource* s = m_sources;
    while (s != NULL) {
        SX3PostFXSource* next = s->m_next;
        if (s->m_actor == actor && s->m_hardpoint == hardpoint && (id == -1 || id == s->m_30)) {
            operator delete(s);
            s = prev;
            if (prev != NULL)
                prev->m_next = next;
            else
                m_sources = next;
        }
        prev = s;
        s = next;
    }
}

// Sources follow their trigger or hardpoint; a source ends after its frames,
// when the hardpoint is gone or the actor has state 0x40. The ripple runs in
// screen space while sources exist.
// PON_TEST: conv=thiscall ret=void use=sources poke=0x4F000104:{0x4D000000|0x4D000000|0} poke=0x4D000000:{0|1}
// PON_TEST: poke=0x4C000000:{0|4|5|6} poke=0x4C000100:{6|5|0} poke=0x4C000200:{4|6}
// PON_TEST: poke=0x4C000004:{0|9|-2} poke=0x4C000008:{10|10|1|-1} poke=0x4C000104:{3|0} poke=0x4C000108:{4|9} poke=0x4C000204:0 poke=0x4C000208:{0|5}
// PON_TEST: poke=0x40000278:{0|0x4E000000} poke=0x4E0005D6:{0|0x40} stub=0x000AF14C:{0|1|1}
// PON_TEST: out=0x000AF14C:1@0x30:float out=0x000AF14C:1@0x34:float out=0x000AF14C:1@0x38:float
PON_FUNC(0x000AAA94) void SX3PostFXHaze::Update() {
    if (m_ripple == NULL)
        return;
    SX3PostFXSource* s = m_sources;
    if (s != NULL)
        m_flags |= 1;
    else
        m_flags &= ~1u;
    SX3PostFXSource* prev = NULL;
    while (s != NULL) {
        SX3PostFXSource* next = s->m_next;
        u32 flags = s->m_flags;
        if (flags & 4) {
            if (flags & 1) {
                Vec3* at = (Vec3*)(s->m_trigger + 0x38);
                s->m_pos.x = at->x;
                s->m_pos.y = at->y;
                s->m_pos.z = at->z;
            } else if (flags & 2) {
                Mat4 m;
                if (!s->m_actor->GetHardpointMatrix(s->m_hardpoint, &m, 0)) {
                    s->m_frame = s->m_frames;
                    goto remove;
                }
                s->m_pos.x = m.m[12];
                s->m_pos.y = m.m[13];
                s->m_pos.z = m.m[14];
                SX3PostFXActorState* state = s->m_actor->m_178;
                if (state != NULL && (state->m_5D6 & 0x40)) {
                    s->m_frame = s->m_frames;
                    goto remove;
                }
            }
        }
        s->m_frame++;
        if (s->m_frame >= s->m_frames) {
        remove:
            operator delete(s);
            if (prev != NULL)
                prev->m_next = next;
            else
                m_sources = next;
        } else {
            prev = s;
        }
        s = next;
    }
    if ((m_flags & 1) && (m_ripple->m_flags & 1))
        m_ripple->Run(NULL);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0|0x4C000000}
// PON_TEST: poke=0x4C00003C:{0x4C000100|0} poke=0x4C00013C:0
PON_FUNC(0x000AAB88) void SX3PostFXHaze::Destroy() {
    if (m_ripple != NULL) {
        delete m_ripple;
        m_ripple = NULL;
    }
    SX3PostFXSource* s = m_sources;
    while (s != NULL) {
        SX3PostFXSource* next = s->m_next;
        operator delete(s);
        s = next;
    }
    m_sources = NULL;
}

// ---- script switch (+0xD0) -------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000AABC3) SX3PostFXScriptSwitch::SX3PostFXScriptSwitch() {
    m_00 = 0;
    m_onTime = 0.0f;
    m_offTime = 0.0f;
}

// While the player's state bit 0x5D5 & 1 is set the "on" time counts and the
// script 0xE15A0B06 gives way to 0x5D188C5D once; the reverse when it is clear.
// PON_TEST: conv=thiscall ret=void poke=0x002EEC54:0x4D000000 poke=0x4D000144:{0|0x4D100000|0x4D100000}
// PON_TEST: poke=0x4D100178:0x4D200000 poke=0x4D2005D5:{0|1|0x10} poke=0x4F000104:{0|0x40000000} poke=0x4F000108:{0|0x3F800000}
PON_FUNC(0x000AABD6) void SX3PostFXScriptSwitch::Update() {
    SX3PostFXActor* player = g_postFXGamePointers_002EEC54->m_player;
    if (player == NULL)
        return;
    if (player->m_178->m_5D5 & 1) {
        m_onTime = m_onTime + 1.0f;
        if (m_offTime != 0.0f) {
            Rim_StopGlobalScript_PostFX_00129198(0xE15A0B06);
            Rim_StartGlobalScripts_PostFX_00129137(0x5D188C5D);
            m_offTime = 0.0f;
        }
    } else {
        m_offTime = m_offTime + 1.0f;
        if (m_onTime != 0.0f) {
            Rim_StopGlobalScript_PostFX_00129198(0x5D188C5D);
            Rim_StartGlobalScripts_PostFX_00129137(0xE15A0B06);
            m_onTime = 0.0f;
        }
    }
}

// ---- shock waves ----------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000AAC83) SX3PostFXShockwaves::SX3PostFXShockwaves() {
    m_flags = 0;
    m_waves = NULL;
    m_04 = 0.0f;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00012C:{0|0x4C000000}
PON_FUNC(0x000AAC95) SX3PostFXShockwave::~SX3PostFXShockwave() {
    if (m_ripple != NULL) {
        delete m_ripple;
        m_ripple = NULL;
    }
}

// A fan ripple (8 x 3) growing from the centre over `seconds` (30 frames each).
// PON_TEST: conv=thiscall args={0|0x40000100},{0|0x40100100},float,float,{0x3F800000|0x40000000|0},float,float,float ret=void
// PON_TEST: poke=0x4F00012C:{0|0x4C000000|0x4C000000} poke=0x4C000000:{0|0|1} stub=0x00046D5B:{0x4D000000}
// PON_TEST: poke=0x4F000120:float poke=0x4F000124:{0|0x3F800000} poke=0x4F000128:{0x3F800000|0}
// PON_TEST: deref=0x001101ED:ecx@-0xB8:0x98
PON_FUNC(0x000AACB3) void SX3PostFXShockwave::StartRipple(const Vec3* pos, const Mat4* matrix, f32 sizeX, f32 sizeY,
                                                         f32 seconds, f32 height, f32 heightEnd, f32 width) {
    if (m_ripple == NULL) {
        m_ripple = (SX3PostFXRipple*)operator new(0xF8, SX3POSTFX_FILE, 0x573);
        memset((void*)m_ripple, 0, 0xF8);
        m_ripple->m_flags = 0;
        m_ripple->m_cols = 8;
        m_ripple->m_rows = 3;
    }
    if (m_ripple->m_flags & 1)
        return;
    m_ripple->m_flags |= 1;
    m_ripple->m_scale[0] = sizeX;
    m_ripple->m_scale[1] = sizeY;
    m_ripple->m_scale[2] = 0.0f;
    SX3PostFXRipple* r = m_ripple;
    r->m_scaleStart[0] = r->m_scale[0];
    r->m_scaleStart[1] = r->m_scale[1];
    r->m_scaleStart[2] = r->m_scale[2];
    r = m_ripple;
    r->m_scaleEnd[0] = r->m_scale[0];
    r->m_scaleEnd[1] = r->m_scale[1];
    r->m_scaleEnd[2] = r->m_scale[2];
    f32 frames = seconds * 30.0f;
    m_ripple->m_30 = 0x200;
    m_ripple->m_34 = 0x200;
    m_ripple->m_38 = 1.0f;
    m_ripple->m_3C = 1.0f;
    m_ripple->m_40 = 0.0f;
    m_ripple->m_widthStart = width;
    m_ripple->m_widthStep = 1.0f;
    m_ripple->m_heightMax = 40.0f;
    m_ripple->m_heightStart = height;
    m_ripple->m_heightStep = 0.0f - (height - heightEnd) / frames;
    m_ripple->m_radiusStart = 0.0f;
    m_ripple->m_radiusStep = 1000.0f / frames;
    m_ripple->m_duration = (f32)(s32)frames;
    m_ripple->m_time = 0.0f;
    m_ripple->m_phaseStepU = 8;
    m_ripple->m_phaseStepV = 8;
    m_ripple->m_phaseRateU = 9;
    m_ripple->m_phaseRateV = 9;
    m_ripple->m_wobble = 2.0f;
    m_ripple->m_fanScale = m_20;
    m_ripple->m_wobblePos = m_24;
    m_ripple->m_wobbleUV = m_28;
    if (pos != NULL) {
        m_ripple->m_centre.x = pos->x;
        m_ripple->m_centre.y = pos->y;
        m_ripple->m_centre.z = pos->z;
    }
    if (matrix != NULL) {
        m_ripple->m_flags |= 4;
        m_ripple->m_matrix = *matrix;
    }
    m_ripple->m_flags |= 2;
    m_ripple->m_flags |= 8;
    m_ripple->m_flags |= 0x10;
    if (m_24 != 0.0f)
        m_ripple->m_flags |= 0x40;
    if (m_28 != 0.0f)
        m_ripple->m_flags |= 0x20;
    m_ripple->m_width = m_ripple->m_widthStart;
    m_ripple->m_height = m_ripple->m_heightStart;
    m_ripple->m_radius = m_ripple->m_radiusStart;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0|0x4C000000} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AAF0D) void SX3PostFXRippleSlot::CreateWorld() {
    if (m_ripple == NULL) {
        m_ripple = (SX3PostFXRipple*)operator new(0xF8, SX3POSTFX_FILE, 0x2B5);
        memset((void*)m_ripple, 0, 0xF8);
        m_ripple->m_flags = 0;
        m_ripple->m_cols = 16;
        m_ripple->m_rows = 16;
    }
}

// A ripple on the ground (x-z) at `pos`, optionally in a matrix's space.
// PON_TEST: conv=thiscall args=ptr,{0|0x40100100},float,float,{0x3F800000|0x40000000|0},float,float,float ret=void
// PON_TEST: poke=0x4F000100:{0|0x4C000000|0x4C000000} poke=0x4C000000:{0|0|1} stub=0x00046D5B:{0x4D000000}
// PON_TEST: deref=0x001101ED:ecx@-0xB8:0x98
PON_FUNC(0x000AAF4E) void SX3PostFXRippleSlot::StartWorld(const Vec3* pos, const Mat4* matrix, f32 sizeX, f32 sizeZ,
                                                         f32 seconds, f32 height, f32 heightEnd, f32 width) {
    if (m_ripple == NULL)
        CreateWorld();
    if (!(m_ripple->m_flags & 1)) {
        m_ripple->m_flags |= 1;
        m_ripple->m_scale[0] = sizeX;
        m_ripple->m_scale[1] = 0.0f;
        m_ripple->m_scale[2] = sizeZ;
        SX3PostFXRipple* r = m_ripple;
        r->m_scaleStart[0] = r->m_scale[0];
        r->m_scaleStart[1] = r->m_scale[1];
        r->m_scaleStart[2] = r->m_scale[2];
        r = m_ripple;
        r->m_scaleEnd[0] = r->m_scale[0];
        r->m_scaleEnd[1] = r->m_scale[1];
        r->m_scaleEnd[2] = r->m_scale[2];
        f32 frames = seconds * 30.0f;
        m_ripple->m_30 = 0x200;
        m_ripple->m_34 = 0x200;
        m_ripple->m_38 = 1.0f;
        m_ripple->m_3C = 1.0f;
        m_ripple->m_40 = 0.0f;
        m_ripple->m_widthStart = width;
        m_ripple->m_widthStep = 1.0f;
        m_ripple->m_heightMax = 40.0f;
        m_ripple->m_heightStart = height;
        m_ripple->m_heightStep = 0.0f - (height - heightEnd) / frames;
        m_ripple->m_radiusStart = 0.0f;
        m_ripple->m_radiusStep = 1000.0f / frames;
        m_ripple->m_duration = (f32)(s32)frames;
        m_ripple->m_time = 0.0f;
        m_ripple->m_centre.x = pos->x;
        m_ripple->m_centre.y = pos->y;
        m_ripple->m_centre.z = pos->z;
        if (matrix != NULL) {
            m_ripple->m_flags |= 4;
            m_ripple->m_matrix = *matrix;
        }
        m_ripple->m_flags |= 2;
        m_ripple->m_width = m_ripple->m_widthStart;
        m_ripple->m_height = m_ripple->m_heightStart;
        m_ripple->m_radius = m_ripple->m_radiusStart;
    }
    UpdateWorld();
}

// A screen-space wobble (sine phases per vertex and per frame) for `frames` frames.
// PON_TEST: conv=thiscall args=int,int,int,int,float,int ret=void
// PON_TEST: poke=0x4F000100:{0|0x4C000000|0x4C000000} poke=0x4C000000:{0|0|1} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AB0C2) void SX3PostFXRippleSlot::StartScreen(s32 stepU, s32 stepV, s32 rateU, s32 rateV, f32 wobble,
                                                          s32 frames) {
    if (m_ripple == NULL)
        CreateScreen();
    if (!(m_ripple->m_flags & 1)) {
        m_ripple->m_flags |= 1;
        m_ripple->m_scale[0] = 1.0f;
        m_ripple->m_scale[1] = 1.0f;
        m_ripple->m_scale[2] = 0.0f;
        m_ripple->m_phaseU = 0;
        m_ripple->m_phaseV = 0;
        m_ripple->m_phaseStepU = stepU;
        m_ripple->m_phaseStepV = stepV;
        m_ripple->m_phaseRateU = rateU;
        m_ripple->m_phaseRateV = rateV;
        m_ripple->m_wobble = wobble;
        m_ripple->m_30 = 0x200;
        m_ripple->m_34 = 0x100;
        m_ripple->m_duration = (f32)frames;
        m_ripple->m_time = 0.0f;
        m_ripple->m_flags |= 2;
        m_ripple->m_flags |= 0x10;
        m_ripple->m_flags |= 0x20;
        m_ripple->m_wobbleUV = 1.0f;
    }
    UpdateScreen();
}

// The same set-up for the haze ripple (without the "already running" test).
// PON_TEST: conv=thiscall args=int,int,int,int,float,int ret=void
// PON_TEST: poke=0x4F000104:{0|0x4C000000} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AB18E) void SX3PostFXHaze::Start(s32 stepU, s32 stepV, s32 rateU, s32 rateV, f32 wobble, s32 frames) {
    if (m_ripple == NULL)
        Create();
    m_ripple->m_flags |= 1;
    m_ripple->m_scale[0] = 1.0f;
    m_ripple->m_scale[1] = 1.0f;
    m_ripple->m_scale[2] = 0.0f;
    m_ripple->m_phaseU = 0;
    m_ripple->m_phaseV = 0;
    m_ripple->m_phaseStepU = stepU;
    m_ripple->m_phaseStepV = stepV;
    m_ripple->m_phaseRateU = rateU;
    m_ripple->m_phaseRateV = rateV;
    m_ripple->m_wobble = wobble;
    m_ripple->m_30 = 0x200;
    m_ripple->m_34 = 0x100;
    m_ripple->m_duration = (f32)frames;
    m_ripple->m_time = 0.0f;
    m_ripple->m_flags |= 2;
    m_ripple->m_flags |= 0x10;
    m_ripple->m_flags |= 0x20;
    m_ripple->m_wobbleUV = 1.0f;
    Update();
}

// PON_TEST: conv=thiscall args=ptr,float,float,float,float,float,int,float,int ret=void
// PON_TEST: poke=0x4F000104:{0|0x4C000000} stub=0x00046D5B:{0x4D000000}
PON_FUNC(0x000AB265) void SX3PostFXHaze::AddTriggerSource(void* trigger, Vec3 pos, f32 a, f32 b, s32 frames, f32 c, s32 d) {
    if (m_ripple == NULL)
        Create();
    SX3PostFXSource* s = (SX3PostFXSource*)operator new(0x40, SX3POSTFX_FILE, 0x39B);
    s->m_pos.x = pos.x;
    s->m_pos.y = pos.y;
    s->m_pos.z = pos.z;
    s->m_18 = a;
    s->m_frame = 0;
    s->m_frames = frames;
    s->m_trigger = (u8*)trigger;
    s->m_1C = b;
    s->m_38 = -1;
    s->m_20 = c;
    s->m_flags = 1;
    s->m_34 = d;
    s->m_next = m_sources;
    m_sources = s;
}

// A shock wave: a fan ripple growing (or shrinking) with the wave's frames.
// PON_TEST: conv=thiscall args=ptr,int,{0|1},float,float,float,float,float,int,{0|1},float,int,float,float ret=void
// PON_TEST: stub=0x00046D5B:{0x4C000000|0x4C000000|0} poke=0x4C00002C:0x4D000000
PON_FUNC(0x000AB2F4) void SX3PostFXShockwaves::Add(SX3PostFXActor* actor, s32 hardpoint, s32 follow, f32 x, f32 y, f32 z,
                                                  f32 sizeX, f32 sizeY, s32 frames, s32 grow, f32 a, s32 b, f32 c,
                                                  f32 d) {
    SX3PostFXShockwave* w = new (SX3POSTFX_FILE, 0x4C1) SX3PostFXShockwave;
    w->m_pos.x = x;
    w->m_pos.y = y;
    w->m_pos.z = z;
    w->m_18 = sizeX;
    w->m_frames = frames;
    w->m_1C = sizeY;
    w->m_actor = actor;
    w->m_20 = a;
    w->m_hardpoint = hardpoint;
    w->m_24 = c;
    w->m_frame = 0;
    w->m_28 = d;
    w->m_3C = b;
    w->m_flags = 2;
    if (follow != 0)
        w->m_flags = 6;
    if (grow != 0)
        w->m_flags |= 8;
    else
        w->m_flags |= 0x10;
    w->StartRipple(NULL, NULL, sizeX, sizeY, 0.0f, 0.0f, 0.0f, 0.0f);
    w->m_ripple->m_duration = -1.0f;
    if (grow != 0) {
        w->m_ripple->m_scale[0] = 1.0f;
        w->m_ripple->m_scale[1] = 1.0f;
        SX3PostFXRipple* r = w->m_ripple;
        r->m_scaleStart[0] = r->m_scale[0];
        r->m_scaleStart[1] = r->m_scale[1];
        r->m_scaleStart[2] = r->m_scale[2];
    } else {
        w->m_ripple->m_scaleEnd[0] = 1.0f;
        w->m_ripple->m_scaleEnd[1] = 1.0f;
    }
    w->m_next = m_waves;
    m_waves = w;
}

// "waves": three waves at 0x4C000000/100/200 with ripples at 0x4D000000/100/200.
// PON_FIXTURE waves: poke=0x4F000108:{0|0x4C000000|0x4C000000} poke=0x4C000044:{0x4C000100|0} poke=0x4C000144:0x4C000200
// PON_FIXTURE waves: poke=0x4C000244:0 poke=0x4C00002C:0x4D000000 poke=0x4C00012C:0x4D000100 poke=0x4C00022C:{0x4D000200|0}
// PON_FIXTURE waves: poke=0x4C000034:{0x40000100|0x40000200} poke=0x4C000134:0x40000100 poke=0x4C000234:0x40000100
// PON_FIXTURE waves: poke=0x4C000038:{1|2} poke=0x4C000138:1 poke=0x4C000238:{1|2}
// Moves every wave: the fan scale follows frame / frames between the start and
// end scales; waves follow their trigger or hardpoint (the hardpoint matrix is
// read even when the actor did not give one) and end at frame -1.
// PON_TEST: conv=thiscall ret=void use=waves poke=0x4C000000:{0|8|0x14|0x16|5|0x1C} poke=0x4C000100:{0x10|6|0x0C}
// PON_TEST: poke=0x4C000200:{6|0|0x18} poke=0x4C000004:{0|3|-1} poke=0x4C000008:{4|4|1} poke=0x4C000104:{2|7}
// PON_TEST: poke=0x4C000108:{8|7} poke=0x4C000204:{-1|0} poke=0x4C000208:{0|5} poke=0x002EED30:{0|1|0}
// PON_TEST: poke=0x4C000030:0x4E100000 poke=0x40000278:{0|0x4E000000} poke=0x4E0005D6:{0|0x40} stub=0x000AF14C:{0|1|1}
// PON_TEST: out=0x000AF14C:1@0x30:float out=0x000AF14C:1@0x34:float out=0x000AF14C:1@0x38:float
// PON_TEST: poke=0x4D000018:float poke=0x4D000024:float poke=0x4D00011C:float poke=0x4D000128:float
PON_FUNC(0x000AB440) void SX3PostFXShockwaves::Update() {
    SX3PostFXShockwave* w = m_waves;
    if (w == NULL) {
        m_flags &= ~1u;
        return;
    }
    m_flags |= 1;
    SX3PostFXShockwave* prev = NULL;
    do {
        if (w->m_flags & 0x18) {
            f32 t = (f32)w->m_frame / (f32)w->m_frames;
            SX3PostFXRipple* r = w->m_ripple;
            r->m_scale[0] = (r->m_scaleEnd[0] - r->m_scaleStart[0]) * t + r->m_scaleStart[0];
            r = w->m_ripple;
            r->m_scale[1] = (r->m_scaleEnd[1] - r->m_scaleStart[1]) * t + r->m_scaleStart[1];
            r = w->m_ripple;
            r->m_scale[2] = (r->m_scaleEnd[2] - r->m_scaleStart[2]) * t + r->m_scaleStart[2];
        }
        w->m_ripple->m_flags |= 1;
        w->m_ripple->Run(NULL);
        SX3PostFXShockwave* next = w->m_next;
        u32 flags = w->m_flags;
        if (flags & 4) {
            if (flags & 1) {
                Vec3* at = (Vec3*)(w->m_trigger + 0x38);
                w->m_pos.x = at->x;
                w->m_pos.y = at->y;
                w->m_pos.z = at->z;
            } else if (flags & 2) {
                Mat4 m;
                if (!w->m_actor->GetHardpointMatrix(w->m_hardpoint, &m, 0))
                    w->m_frame = -1;
                SX3PostFXActorState* state = w->m_actor->m_178;
                if (state != NULL && (state->m_5D6 & 0x40))
                    w->m_frame = -1;
                w->m_pos.x = m.m[12];
                w->m_pos.y = m.m[13];
                w->m_pos.z = m.m[14];
            }
        }
        s32 frame = w->m_frame;
        if (frame == -1) {
            delete w;
            if (prev != NULL)
                prev->m_next = next;
            else
                m_waves = next;
        } else {
            if (!(g_postFXGameFlags_002EED30 & 1))
                w->m_frame = frame + 1;
            if (w->m_frame >= w->m_frames)
                w->m_frame = w->m_frames;
            prev = w;
        }
        w = next;
    } while (w != NULL);
}

// PON_TEST: conv=thiscall ret=void use=waves
PON_FUNC(0x000AB5A1) void SX3PostFXShockwaves::Destroy() {
    SX3PostFXShockwave* w = m_waves;
    while (w != NULL) {
        SX3PostFXShockwave* next = w->m_next;
        delete w;
        w = next;
    }
    m_waves = NULL;
}

// ---- the whole object ------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000AB5CC) void SX3PostFX::Update() {
    m_levels.Update();
    m_shake.Update();
    m_worldRipple.UpdateWorld();
    m_screenRipple.UpdateScreen();
    m_haze.Update();
    m_switch.Update();
    m_shockwaves.Update();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000AB617) void SX3PostFX::Reset() {
    m_levels.Reset();
    m_shake.Reset();
    m_worldRipple.Destroy();
    m_screenRipple.Destroy();
    m_haze.Destroy();
    m_shockwaves.Destroy();
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000200},{-1|1|2} ret=void use=waves
PON_FUNC(0x000AB657) void SX3PostFXShockwaves::RemoveForActor(SX3PostFXActor* actor, s32 hardpoint) {
    SX3PostFXShockwave* prev = NULL;
    SX3PostFXShockwave* w = m_waves;
    while (w != NULL) {
        SX3PostFXShockwave* next = w->m_next;
        if (w->m_actor == actor && (hardpoint < 0 || w->m_hardpoint == hardpoint)) {
            if (w->m_ripple != NULL) {
                delete w->m_ripple;
                w->m_ripple = NULL;
            }
            delete w;
            w = prev;
            if (prev != NULL)
                prev->m_next = next;
            else
                m_waves = next;
        }
        prev = w;
        w = next;
    }
}
