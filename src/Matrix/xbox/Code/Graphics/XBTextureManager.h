// XBTextureManager.h - mip chain builder of the Xbox texture code
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\XBTextureManager.cpp, 0x0017811B-0x0017841D).
//
// Observed: only four functions of this file were linked, between XBRender.cpp
// (0x00177EEF, its __FILE__) and SG_Material.cpp (first function 0x0017841E).
// Two allocate with this file's __FILE__ ("XBMipData", "XBMipData8"); the
// other two are only used by the third, which is called from 0x0015F069.
// Names are descriptive (hypotheses), from what the code does.
#pragma once
#include <pon/pon.h>

class sgTexture;

// D3DLOCKED_RECT (XDK): what sgTexture::LockRect fills in.
struct XBLockedRect {
    s32 Pitch;
    void* pBits;
};
PON_SIZE(XBLockedRect, 8);

// Next mip level of a 32-bit (A8R8G8B8) image: each output texel is the
// rounded-down average of a 2x2 block, per channel (MMX). `level` is unused.
u32* XBMipData_Downsample32(const u32* src, u32 width, u32 height, u32 level);

// Next mip level of an 8-bit image (2x2 average). `level` is unused.
u8* XBMipData_Downsample8(const u8* src, u32 width, u32 height, u32 level);

// Swizzles an 8-bit image into locked texture memory (XGSwizzleRect, 1 byte per texel).
void XBTexture_Swizzle8(const void* src, void* dst, u32 width, u32 height);

// Creates a texture with a mip chain from a linear image: the smallest level
// count n >= 1 with (16 << n) > min(width, height), at most 9 and at most
// `maxLevels` when non-zero; each level compressed (formats 0x0C, 0x0E, 0x0F)
// or swizzled (format 1, 8 bits). Frees every level's source image, the
// caller's (level 0) only when bit 0 of `keepSource` is clear.
sgTexture* XBTexture_CreateMipmapped(void* image, u32 width, u32 height, int format, u32 maxLevels,
                                     u8 keepSource);
