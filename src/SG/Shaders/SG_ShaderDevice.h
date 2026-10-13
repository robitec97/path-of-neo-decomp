// SG_ShaderDevice.h - what the screen and skeleton shaders (and XBRender.cpp)
// use of the graphics device and of D3D. Declarations only; the device is
// SG_GraphicsDevice.cpp's sgGraphicsDevice, implemented by
// sgGraphicsDevice_Xbox (vftable 0x002AD89C). Slot names are hypotheses from
// what the Xbox implementation does.
#pragma once
#include <pon/pon.h>

// A texture: the shaders read its size (u32 width at +4, height at +8).
struct sgTextureInfo {
    void* vptr;
    u32 width;                 // 0x04
    u32 height;                // 0x08
};

// The render target behind device slot 55: slots 6/7 return its size.
class sgRenderTarget {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual u32 GetWidth();    // 0x18
    virtual u32 GetHeight();   // 0x1C
};

// The viewport rectangle (left, top, right, bottom): slot 48 copies it from
// device +0xA4 and returns it by value.
struct sgRect {
    f32 left, top, right, bottom;
};

class sgGraphicsDevice {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void SetCullMode(int mode);                                   // 0x0C (0x001609D8)
    virtual void SetDepthBias(float bias);                                // 0x10 (0x00161B1A; hypothesis)
    virtual void vf05();
    virtual void SetZWriteEnable(u8 enable);                              // 0x18 (0x00160D56)
    virtual void SetZEnable(u8 enable);                                   // 0x1C (0x00160D81: render state 0x8F, 2 with the W buffer)
    virtual void vf08();
    virtual void SetBlendMode(int mode);                                  // 0x24 (0x00160B3D: 0 opaque, 1 alpha, 2 additive, ...)
    virtual void SetRenderState3C(u8 value);                              // 0x28 (0x00160AFA: render state 0x3C)
    virtual void vf0B();
    virtual void vf0C();
    virtual void vf0D();
    virtual void vf0E();
    virtual void vf0F();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf1A();
    virtual void vf1B();
    virtual void vf1C();
    virtual void vf1D();
    virtual void vf1E();
    virtual void vf1F();
    virtual void SetVertexShader(u32 handle, int constants);              // 0x80 (0x00161B74)
    virtual void vf21();
    virtual void vf22();
    // count 4-float registers; register numbers as on the Xbox (-96..95).
    virtual void SetVertexShaderConstant(int reg, const void* data, int count);   // 0x8C (0x00160E3F)
    virtual void SetPixelShaderConstant(int reg, const void* data, int count);    // 0x90 (0x00160E67: D3D)
    virtual void SetStreamSource(int stream, void* buffer);                // 0x94 (0x00161DBC; buffer +0xC stride, +0x1C D3D buffer)
    virtual void SetTextureAddress(int stage, int u, int v);              // 0x98 (0x00160ED1: address modes u/v, 0 clamp, 1 mirror, else wrap)
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void SetTexture(int stage, void* texture);                    // 0xA8 (0x00160E8C: NULL = the default texture)
    virtual sgTextureInfo* GetTexture(int stage);                         // 0xAC (0x00160EC3: +0x90[stage])
    virtual void vf2C();
    virtual void vf2D();
    virtual void vf2E();
    virtual void Clear(const f32* colour, f32 depth, u32 flags);          // 0xBC (0x00161BB8: 1 colour, 2 depth, 4 stencil)
    virtual sgRect GetViewport();                                         // 0xC0 (0x00161C05: copy of +0xA4)
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual sgRenderTarget* GetRenderTarget();                            // 0xDC (0x0016094E: +0x24C)

    // SG_GraphicsDevice.cpp (non-virtual): two values derived from the
    // device's per-index tables (thiscall, ret 0xC).
    void GetScale_00160323(int index, f32* a, f32* b);
};
PON_REF(0x00160323, &sgGraphicsDevice::GetScale_00160323);

extern sgGraphicsDevice* g_sgGraphicsDevice_003282D8;
PON_REF(0x003282D8, &g_sgGraphicsDevice_003282D8);

// D3D8 (XDK). The *Fast / constant helpers take the register (+96) in ECX and
// the data in EDX: __fastcall (the count, where there is one, on the stack).
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(int reg, const void* data);
PON_REF(0x0021F290, &D3DDevice_SetVertexShaderConstant1);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant4(int reg, const void* data);
PON_REF(0x0021F340, &D3DDevice_SetVertexShaderConstant4);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstantNotInline(int reg, const void* data, u32 dwords);
PON_REF(0x0021F4D0, &D3DDevice_SetVertexShaderConstantNotInline);
extern "C" void __stdcall D3DDevice_SetPixelShaderConstant(int reg, const void* data, u32 count);
PON_REF(0x0021D570, &D3DDevice_SetPixelShaderConstant);

// The XDK's inline D3DDevice_SetVertexShaderConstant (register + 96; one, four
// or any number of 4-float registers).
__forceinline void D3D_SetVertexShaderConstant(int reg, const void* data, u32 count) {
    if (count == 1)
        D3DDevice_SetVertexShaderConstant1(reg + 96, data);
    else if (count == 4)
        D3DDevice_SetVertexShaderConstant4(reg + 96, data);
    else
        D3DDevice_SetVertexShaderConstantNotInline(reg + 96, data, count * 4);
}
