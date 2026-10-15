// SG_RenderSurface.cpp - render surfaces (Z:\M3\Code\SG\SG_RenderSurface.cpp),
// 0x00169B8A-0x0016A3A8: sgRenderSurface's members and the drawing helpers
// (copies, clears, the separable Gaussian blur).
//
// Bounds (see docs/findings/SG_RenderSurface.md): the __FILE__ (0x002ADEA4) is
// used by Create (0x00169BDD, line 0x33); the file starts after
// sgRenderList_DepthSorted's destructor thunk (SG_RenderList.cpp) and ends with
// the blur (0x0016A2E6); SG_RenderSurface_Xbox.cpp follows at 0x0016A3A9.
// .rdata 0x002ADEA4-0x002ADF08 (the __FILE__ and sgRenderSurface's vftable),
// .data 0x002E1854 and 0x002E1884 (the blur's total weight and spread), .bss
// 0x0033EAB0-0x0033EBD3 (the blur weights, DrawTo's half-texel static).
// The functions are in link order.
#include "SG/SG_RenderSurface.h"

#include "SG/Shaders/SG_ShaderPrograms.h"

#define SG_RENDERSURFACE_FILE "Z:\\M3\\Code\\SG\\SG_RenderSurface.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B); `throw()`: null-checked as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();

// =====================================================================================
// Externals
// =====================================================================================
PON_REF(0x00162EFA, &sgRenderSurface::GetTexture);       // folded getter (+4)
PON_REF(0x00154E95, &sgRenderSurface::GetHeight);        // folded getter (texture +8)
PON_REF(0x00162F17, &sgRenderSurface::GetDepthBuffer);   // folded getter (+8)
PON_REF(0x00023ECD, &sgRenderSurface::GenerateMipmaps);  // the folded empty function

// The Gaussian e^(-x^2 / (2 sigma^2)) / sqrt(2 pi sigma) (ShinyMath.cpp; unrounded ST0).
x87 SXGaussian(f32 x, f32 sigma);
PON_REF(0x00110045, &SXGaussian);

// The filter shader's four taps (SG_Shader_Screen.cpp).
void sgShader_Filter_SetOffset_001761C8(int tap, const sgSurfaceVec2* offset);
PON_REF(0x001761C8, &sgShader_Filter_SetOffset_001761C8);
void sgShader_Filter_SetWeight_001761EC(int tap, f32 weight);
PON_REF(0x001761EC, &sgShader_Filter_SetWeight_001761EC);

// The colour white (1, 1, 1, 1; SG_GraphicsDevice_Xbox.cpp's name).
extern const ColourF g_colourWhite_002D6F40;
PON_REF(0x002D6F40, &g_colourWhite_002D6F40);

// Direct3D (the XDK's D3D8 for Xbox; __stdcall).
extern "C" void __stdcall D3DDevice_SetRenderTarget(void* target, void* zbuffer);
PON_REF(0x0021C490, &D3DDevice_SetRenderTarget);
extern "C" void __stdcall D3DDevice_SetTexture(u32 stage, void* texture);
PON_REF(0x0021C990, &D3DDevice_SetTexture);

// =====================================================================================
// Data
// =====================================================================================
PON_DATA(0x002E1854) f32 g_sgBlurTotal = 1.0f;     // the blur weights' sum (set by the blur)
PON_DATA(0x002E1884) f32 g_sgBlurSpread = 2.5f;    // the taps span +-spread standard deviations
PON_DATA(0x0033EAB0) f32 g_sgBlurWeights[65];      // the weights of the current blur
PON_DATA(0x0033EBB4) s32 g_sgBlurWeightCount;      // their count (never read here)
PON_DATA(0x0033EBC8) sgSurfaceVec2 g_sgDrawToOffset;   // function-local static of sgSurface_DrawTo
PON_DATA(0x0033EBD0) u32 g_sgDrawToOffsetGuard;        // its initialisation guard

// =====================================================================================
// sgRenderSurface
// =====================================================================================
// The size of a texel in texture coordinates: 1 / width, 1 / height (x87,
// rounded to float once; the height is fetched first).
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000100:0x002ADF0C
// PON_TEST: stub=0x00154E95:{0|1|3|640|0x80000000|0xFFFFFFFF|0x01000001} stub=0x00169F58:{1|480|0x80000001|0x01000003}
PON_FUNC(0x00169B8A) sgSurfaceVec2* sgRenderSurface::GetTexelSize(sgSurfaceVec2* out) {
    f32 y = (f32)(1.0L / (x87)(u32)GetHeight());
    out->x = (f32)(1.0L / (x87)(u32)GetWidth());
    out->y = y;
    return out;
}

// Makes a render target of a texture (flag 4) and wraps it (line 0x33).
// PON_TEST: args=0x40000100 ret=ptr stub=0x00046D5B:{0x41000000|0} poke=0x4000011C:{0|1|4|0x80}
// PON_TEST: stub=0x0016A721:this
PON_FUNC(0x00169BDD) sgRenderSurface* sgRenderSurface::Create(sgSurfaceTexture* texture) {
    texture->m_flags |= 4;
    return new (SG_RENDERSURFACE_FILE, 0x33) sgRenderSurface_Xbox(texture);
}

// Slot 1: (0, 0, width, height) of the texture.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:0x40100000
// PON_TEST: poke=0x40100004:{0|1|640|0x80000001|0xFFFFFFFF} poke=0x40100008:{0|480|0x7FFFFFFF|0x80000000}
PON_FUNC(0x00169C26) sgRect* sgRenderSurface::GetRect(sgRect* out) {
    out->right = (f32)(u32)m_texture->m_width;
    out->bottom = (f32)(u32)m_texture->m_height;
    out->left = 0.0f;
    out->top = 0.0f;
    return out;
}

// The real surfaces and device (their slots stubbed); the source's texture
// coordinates of (0, 0) and (1, 1) come from its slot 9 (out=). The source's
// rectangle is fetched and not used.
// PON_FIXTURE surf: poke=0x41000000:0x002ADF0C poke=0x42000000:0x002ADF0C
// PON_FIXTURE surf: poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE quad: deref=0x001606F6:0:8 deref=0x001606F6:1:8
// PON_TEST: args=0x41000000,0x42000000,ptr ret=void use=surf,quad
// PON_TEST: out=0x0016A420:0@0:float out=0x0016A420:0@4:float deref=0x0016A420:1:8
PON_FUNC(0x00169C6F) void sgSurface_Copy(sgRenderSurface* dst, sgRenderSurface* src, const ColourF* colour) {
    sgRect rect;
    src->GetRect(&rect);
    sgSurfaceVec2 corner;
    sgSurfaceVec2 uv0;
    corner.x = 0.0f;
    corner.y = 0.0f;
    src->ToTexCoord(&uv0, &corner);
    sgSurfaceVec2 uv1;
    corner.x = 1.0f;
    corner.y = 1.0f;
    src->ToTexCoord(&uv1, &corner);
    dst->Begin();
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    device->SetTextureAddress(0, 0, 0);
    device->SetTexture(0, (sgTexture*)src->GetTexture());
    f32 a[2] = {0.0f, 0.0f};
    f32 b[2] = {1.0f, 1.0f};
    device->DrawQuad(a, b, colour, uv0.x, uv0.y, uv1.x, uv1.y);
    dst->End();
}

// The blur's weights: `taps` samples of the Gaussian over -spread..+spread
// (every tap's weight rounded to float, the sum taken over the unrounded
// values), then scaled so that they add up to g_sgBlurTotal. A static helper;
// /GL passes `taps` in ESI (config/custom_conventions.d). The Gaussian runs for real.
// PON_TEST: args={1|2|5|12|16|0} ret=void execute=0x00110045 poke=0x002E1854:{0x3F800000|0x40000000|0x3F000000}
// PON_TEST: poke=0x002E1884:{0x40200000|0x3F800000|0x40400000}
PON_FUNC(0x00169D67) void sgSurface_SetBlurWeights(s32 taps) {
    f32 step = 1.0f / (f32)(taps - 1);
    f32 t = 0.0f;
    f32 total = 0.0f;
    for (s32 i = 0; i < taps; i++) {
        x87 d = (x87)t - 0.5f;
        x87 w = SXGaussian((f32)((d + d) * g_sgBlurSpread), 1.0f);
        g_sgBlurWeights[i] = (f32)w;
        total = (f32)(w + total);
        t += step;
    }
    f32 scale = g_sgBlurTotal / total;
    for (s32 i = 0; i < taps; i++)
        g_sgBlurWeights[i] *= scale;
    g_sgBlurWeightCount = taps;
}

// Draws a remapped surface's texture over another's memory (the depth buffer
// into the quarter-size target, MG_Display.cpp): render target and texture set
// on D3D directly, the quad over the whole target with texture coordinates up
// to the source surface's scale, white; then state caching around the texture
// reset. Both surfaces' rectangles are fetched and not used.
// PON_FIXTURE rm: args=0x41000000,0x42000000 ret=void poke=0x41000004:0x46000000 poke=0x4100000C:0x43000000
// PON_FIXTURE rm: poke=0x42000008:0x46100000 poke=0x4200000C:0x44000000 poke=0x43000000:0x002ADF0C
// PON_FIXTURE rm: poke=0x44000000:0x002ADF0C poke=0x4400000C:float poke=0x44000010:float
// PON_TEST: use=rm poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C use=quad
PON_FUNC(0x00169E11) void sgSurface_CopyRemapped(sgRemappedRenderSurface_Xbox* dst, sgRemappedRenderSurface_Xbox* src) {
    sgRenderSurface* source = src->m_source;
    sgRect dstRect;
    dst->m_source->GetRect(&dstRect);
    sgRect srcRect;
    source->GetRect(&srcRect);
    f32 u1 = source->m_scaleX;
    f32 v1 = source->m_scaleY;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    D3DDevice_SetRenderTarget(dst->m_surface, NULL);
    D3DDevice_SetTexture(0, src->m_texture);
    f32 a[2] = {0.0f, 0.0f};
    f32 b[2] = {1.0f, 1.0f};
    device->DrawQuad(a, b, &g_colourWhite_002D6F40, 0.0f, 0.0f, u1, v1);
    device->SetStateCaching(0);
    device->SetTexture(0, NULL);
    device->SetStateCaching(1);
}

// Clears a surface to a colour and depth (colour, z and stencil).
// PON_TEST: args=0x41000000,float,float,float,float,float ret=void poke=0x41000000:0x002ADF0C
// PON_TEST: poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C deref=0x00161BB8:0:16
PON_FUNC(0x00169EE2) void sgSurface_Fill(sgRenderSurface* surface, ColourF colour, f32 depth) {
    surface->Begin();
    sgGraphicsDevice::s_instance->Clear(&colour, depth, g_sgClearAll);
    surface->End();
}

// suNonCopyable's constructor stores no vftable of its own (inline, elided).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00169F17) sgRenderSurface::sgRenderSurface(sgSurfaceTexture* texture)
    : m_texture(texture), m_depthBuffer(NULL), m_scaleX(1.0f), m_scaleY(1.0f) {}

// Slots 3-8 and 13: the texture's fields.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x40000000
PON_FUNC(0x00169F3F) s32 sgRenderSurface::GetPitch() {
    return m_texture->m_pitch;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x40000000
PON_FUNC(0x00169F46) s32 sgRenderSurface::GetTexture14() {
    return m_texture->m_14;
}

// Level 0's memory (the texture's slot 2, a real sgTexture_Xbox's, stubbed).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x40000000 poke=0x40000000:0x002AE7D8
PON_FUNC(0x00169F4D) u32 sgRenderSurface::GetData() {
    return m_texture->GetLevelData(0);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x40000000
PON_FUNC(0x00169F58) s32 sgRenderSurface::GetWidth() {
    return m_texture->m_width;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:0x40000000
PON_FUNC(0x00169F5F) s32 sgRenderSurface::GetFormat() {
    return m_texture->m_format;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00169F66) void sgRenderSurface::SetDepthBuffer(sgRenderSurface* depth) {
    m_depthBuffer = depth;
}

// Draws `src` into `dst` over the quad (0, 0)-`corner`: texture coordinates
// from (`texel` - 0.5) texels (a half-texel shift, a function-local static
// initialised once) to that plus `size` texels, the far end scaled by the
// source's texture coordinate scale (as coded: the near end is not), filtered,
// clamped. The source's slot 9 values for (0, 0) and (1, 1) are fetched and
// not used.
// PON_FIXTURE dt: args=0x41000000,0x42000000,0x40200100,0x40300100,ptr,0x40400100 ret=void use=surf,quad
// PON_FIXTURE dt: stub=0x00169B8A:0x40000000 out=0x00169B8A:0@0:{0x3B800000|0x3A800000}
// PON_FIXTURE dt: out=0x00169B8A:0@4:{0x3BCCCCCD|0x3B088889} poke=0x4200000C:{0x3F800000|0x44200000}
// PON_FIXTURE dt: poke=0x42000010:{0x3F800000|0x43F00000} poke=0x40300100:float poke=0x40300104:float
// PON_FIXTURE dt: poke=0x40400100:{0x3F800000|0x40000000} poke=0x40400104:{0x3F800000|0x3F000000}
// PON_FIXTURE dt: poke=0x0033EBD0:{0|0|1|3} poke=0x0033EBC8:{0xBF000000|0x3E800000} poke=0x0033EBCC:0xBF000000
// PON_FIXTURE dt: deref=0x0016A420:1:8
// PON_TEST: use=dt
PON_FUNC(0x00169F70) void sgSurface_DrawTo(sgRenderSurface* dst, sgRenderSurface* src, const sgSurfaceVec2* corner,
                                           const sgSurfaceVec2* texel, const ColourF* colour,
                                           const sgSurfaceVec2* size) {
    sgSurfaceVec2 texelSize;
    src->GetTexelSize(&texelSize);
    if (!(g_sgDrawToOffsetGuard & 1)) {
        g_sgDrawToOffsetGuard |= 1;
        g_sgDrawToOffset.x = -0.5f;
        g_sgDrawToOffset.y = -0.5f;
    }
    f32 u0 = (texel->x + g_sgDrawToOffset.x) * texelSize.x;
    f32 v0 = (texel->y + g_sgDrawToOffset.y) * texelSize.y;
    f32 u1 = (size->x + u0) * src->m_scaleX;
    f32 v1 = (size->y + v0) * src->m_scaleY;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    device->SetTextureAddress(0, 0, 0);
    device->SetTextureFilter(0, 1);
    sgSurfaceVec2 point;
    sgSurfaceVec2 tc0;
    point.x = 0.0f;
    point.y = 0.0f;
    src->ToTexCoord(&tc0, &point);
    sgSurfaceVec2 tc1;
    point.x = 1.0f;
    point.y = 1.0f;
    src->ToTexCoord(&tc1, &point);
    dst->Begin();
    device->SetTexture(0, (sgTexture*)src->GetTexture());
    device->SetTextureAddress(0, 0, 0);
    f32 a[2] = {0.0f, 0.0f};
    device->DrawQuad(a, &corner->x, colour, u0, v0, u1, v1);
    dst->End();
}

// One direction of the blur: `taps` / 4 passes of the 4-tap filter shader over
// `src` into `dst` (the first pass replaces, the others add: blend 2), each tap
// with its weight and an offset of (t - 0.5) * `spread` texture scales along the
// direction (t running 0..1 over all taps). A static helper; /GL passes `src` in
// EAX (config/custom_conventions.d). The surfaces and device are real (slots
// stubbed); DrawTo (stubbed) gets its corner, texel shift and size by address.
// PON_FIXTURE bp: args=0x42000000,{0|1|2},{0|3|4|12|16},float,0x41000000 ret=void use=surf
// PON_FIXTURE bp: poke=0x4200000C:{0x3F800000|0x44200000} poke=0x42000010:{0x3F800000|0x43F00000}
// PON_FIXTURE bp: poke=0x0033EAB0:float poke=0x0033EAB4:float poke=0x0033EAB8:float poke=0x0033EAC4:float
// PON_FIXTURE bp: deref=0x001761C8:1:8 deref=0x00169F70:2:8 deref=0x00169F70:3:8 deref=0x00169F70:5:8
// PON_TEST: use=bp
PON_FUNC(0x0016A0FE) void sgSurface_BlurPass(sgRenderSurface* src, s32 vertical, s32 taps, f32 spread,
                                             sgRenderSurface* dst) {
    s32 passes = taps / 4;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    for (s32 stage = 0; stage < 4; stage++) {
        device->SetTexture(stage, (sgTexture*)src->GetTexture());
        device->SetTextureAddress(stage, 0, 0);
    }
    f32 step = 1.0f / (f32)taps;
    f32 t = 0.0f;
    f32 scaleX = src->m_scaleX;
    f32 scaleY = src->m_scaleY;
    device->SetDepthRange(1);
    s32 weight = 0;
    device->SetShader(g_sgShader_Filter_id, 0);
    sgSurfaceVec2 size;
    sgSurfaceVec2 texel;
    sgSurfaceVec2 corner;
    size.x = 1.0f;
    size.y = 1.0f;
    texel.x = 0.5f;
    texel.y = 0.5f;
    for (s32 pass = 0; pass < passes; pass++) {
        for (s32 tap = 0; tap < 4; tap++) {
            sgShader_Filter_SetWeight_001761EC(tap, g_sgBlurWeights[weight++]);
            f32 d = (t - 0.5f) * spread;
            sgSurfaceVec2 offset;
            if (!vertical) {
                offset.x = scaleX * d;
                offset.y = 0.0f;
            } else {
                offset.x = 0.0f;
                offset.y = scaleY * d;
            }
            sgShader_Filter_SetOffset_001761C8(tap, &offset);
            t += step;
        }
        device->SetBlendMode(pass == 0 ? 0 : 2);
        corner.x = 1.0f;
        corner.y = 1.0f;
        sgSurface_DrawTo(dst, src, &corner, &texel, &g_colourWhite_002D6F40, &size);
    }
    device->SetShader(g_sgShader_Screen_id, 0);
    device->SetDepthRange(0);
    for (s32 stage = 0; stage < 4; stage++)
        device->SetTexture(stage, NULL);
}

// The separable Gaussian blur of `src` into `dst`: mode 0 horizontal only, 1
// vertical only, else vertical, the result copied back into `src`, then
// horizontal. `scale` holds the horizontal and vertical spreads; `total` the
// weights' sum. Z off.
// PON_TEST: args=0x41000000,0x42000000,0x40200100,{4|12|16},{0|1|2|3},float ret=void
// PON_TEST: poke=0x40200100:float poke=0x40200104:float poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
PON_FUNC(0x0016A2E6) void sgSurface_BlurGaussian(sgRenderSurface* dst, sgRenderSurface* src,
                                                 const sgSurfaceVec2* scale, s32 taps, s32 mode, f32 total) {
    g_sgBlurTotal = total;
    u8 horizontal = 1;
    u8 vertical = 1;
    if (mode == 0)
        vertical = 0;
    else if (mode == 1)
        horizontal = 0;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    device->SetZEnable(0);
    device->SetZWriteEnable(0);
    sgSurface_SetBlurWeights(taps);
    if (vertical) {
        sgSurface_BlurPass(src, 1, taps, scale->y, dst);
        if (!horizontal)
            return;
        device->SetShader(g_sgShader_Screen_id, 0);
        device->SetBlendMode(0);
        sgSurface_Copy(src, dst, &g_colourWhite_002D6F40);
    }
    if (horizontal)
        sgSurface_BlurPass(src, 0, taps, scale->x, dst);
}
