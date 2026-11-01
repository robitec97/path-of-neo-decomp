// XBTextureManager.cpp - mip chain builder (0x0017811B-0x0017841D).
// See XBTextureManager.h for what is known and what is hypothesis.
#include "XBTextureManager.h"

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();

static const char kFile[] = "Z:\\M3\\Code\\Matrix\\xbox\\Code\\Graphics\\XBTextureManager.cpp";

// ---- externals ----------------------------------------------------------------------
// The folded empty function: names an allocation in debug builds.
void XB_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &XB_NameAllocation_00023ECD);

// XGRAPHICS (XDK library, WINAPI).
extern "C" void __stdcall XGSwizzleRect(const void* pSource, u32 Pitch, const void* pRect, void* pDest,
                                        u32 Width, u32 Height, const void* pPoint, u32 BytesPerPixel);
PON_REF(0x00237793, &XGSwizzleRect);
extern "C" long __stdcall XGCompressRect(void* pDestBuf, u32 DestFormat, u32 dwDestPitch, u32 dwWidth,
                                         u32 dwHeight, const void* pSrcData, u32 SrcFormat, u32 dwSrcPitch,
                                         float fAlphaRef, u32 dwFlags);
PON_REF(0x0022E7C4, &XGCompressRect);

// SG_Texture.cpp: game format -> D3D format (first) and a second value (cleared first).
void sgTexture_FormatToD3D_0016FD57(u32* d3dFormat, u32* extra, int format);
PON_REF(0x0016FD57, &sgTexture_FormatToD3D_0016FD57);
// SG_Texture.cpp: `new sgTexture_Xbox(width, height, levels, d3dFormat, extra, 0)` (0x3C bytes).
sgTexture* sgTexture_Create_0017000B(u32 width, u32 height, u32 levels, u32 d3dFormat, u32 extra);
PON_REF(0x0017000B, &sgTexture_Create_0017000B);

// SG_Texture_Xbox.cpp: lock/unlock one level (D3DTexture_LockRect inside the
// texture's critical section).
class sgTexture {
public:
    void LockRect_0017038B(u32 level, XBLockedRect* rect, u32 flags);
    void UnlockRect_001703C8(u32 level);
};
PON_REF(0x0017038B, &sgTexture::LockRect_0017038B);
PON_REF(0x001703C8, &sgTexture::UnlockRect_001703C8);

// ---- functions --------------------------------------------------------------------------

// The inner loop is MMX in an __asm block (register use, the `lea ecx, [ecx]`
// alignment filler and the C outer loop around it); `emms` after the rows.
// Note: a width of 0 or 1 with height >= 2 runs the inner loop 2^32 times (as
// in the original), so the test keeps width >= 2.
// PON_TEST: args=ptr,{2|4|6|8|12},{0|1|2|3|4|6},int ret=ptr seeds=48 stub=0x00046D5B:ptr
PON_FUNC(0x0017811B) u32* XBMipData_Downsample32(const u32* src, u32 width, u32 height, u32 level) {
    u32 rows = height >> 1;
    u32 cols = width >> 1;
    u32* data = (u32*)operator new(rows * cols * 4, kFile, 0x2A6);
    XB_NameAllocation_00023ECD(data, "XBMipData");
    const u32* row0 = src;
    const u32* row1 = src + width;
    u32* out = data;
    for (; rows != 0; rows--) {
#ifdef PON_PORT
        // The MMX loop below in C: each output byte is the average (sum >> 2) of the
        // 2x2 source bytes of its channel; the counter runs as `dec ecx; jne`.
        u32 n = cols, i = 0;
        do {
            const u8* a = (const u8*)row0 + i * 8;
            const u8* b = (const u8*)row1 + i * 8;
            u8* o = (u8*)(out + i);
            for (int c = 0; c < 4; c++) o[c] = (u8)((a[c] + b[c] + a[c + 4] + b[c + 4]) >> 2);
            i++;
        } while (--n != 0);
#else
        __asm {
            mov ecx, cols
            xor eax, eax
            xor edx, edx
            mov ebx, out
            mov esi, row0
            mov edi, row1
            pxor mm7, mm7
        next:
            movq mm0, [esi + eax]
            movq mm1, [edi + eax]
            movq mm2, mm0
            movq mm3, mm1
            add eax, 8
            punpcklbw mm0, mm7
            punpcklbw mm1, mm7
            punpckhbw mm2, mm7
            punpckhbw mm3, mm7
            paddw mm0, mm1
            paddw mm2, mm3
            paddw mm0, mm2
            psrlw mm0, 2
            packuswb mm0, mm0
            movd [ebx + edx], mm0
            add edx, 4
            dec ecx
            jne next
        }
#endif
        out += cols;
        row0 += width * 2;
        row1 += width * 2;
    }
#ifndef PON_PORT
    __asm emms
#endif
    return data;
}

// PON_TEST: args=ptr,{0|1|2|3|4|7|8},{0|1|2|3|4|5},int ret=ptr seeds=64 stub=0x00046D5B:ptr
PON_FUNC(0x001781F0) u8* XBMipData_Downsample8(const u8* src, u32 width, u32 height, u32 level) {
    u32 rows = height >> 1;
    u32 cols = width >> 1;
    u8* data = (u8*)operator new(rows * cols, kFile, 0x30B);
    XB_NameAllocation_00023ECD(data, "XBMipData8");
    const u8* row = src;
    u8* out = data;
    for (; rows != 0; rows--) {
        for (u32 x = 0; x < cols; x++)
            out[x] = (u8)((row[width + x * 2] + row[width + x * 2 + 1] + row[x * 2] + row[x * 2 + 1]) >> 2);
        out += cols;
        row += width * 2;
    }
    return data;
}

// PON_TEST: args=ptr,ptr,int,int ret=void
PON_FUNC(0x001782A2) void XBTexture_Swizzle8(const void* src, void* dst, u32 width, u32 height) {
    XGSwizzleRect(src, 0, NULL, dst, width, height, NULL, 1);
}

// The lock stub fills in the pitch and the bits pointer; the down-samplers are
// stubs (their result becomes the next level's source).
// PON_TEST: args=ptr,{16|31|32|100|0x1000|0x2000},{16|64|0x1000|0x3000},{1|0xC|0xE|0xF|5},{0|1|2|3|9},{0|1|0x100}
// PON_TEST: ret=ptr seeds=96 out=0x0017038B:1:int out=0x0017038B:1@4:ptr
PON_FUNC(0x001782BF) sgTexture* XBTexture_CreateMipmapped(void* image, u32 width, u32 height, int format,
                                                         u32 maxLevels, u8 keepSource) {
    u32 shortSide = width > height ? height : width;
    u32 levels;
    for (levels = 1; levels < 9; levels++)
        if ((1u << (levels + 4)) > shortSide)
            break;
    if (maxLevels != 0 && levels > maxLevels)
        levels = maxLevels;
    u32 d3dFormat;
    u32 extra = 0;
    sgTexture_FormatToD3D_0016FD57(&d3dFormat, &extra, format);
    sgTexture* texture = sgTexture_Create_0017000B(width, height, levels, d3dFormat, extra);
    for (u32 level = 0; levels != 0; level++) {
        XBLockedRect rect;
        texture->LockRect_0017038B(level, &rect, 0x20);
        if (format == 0x0C)
            XGCompressRect(rect.pBits, 0x0C, rect.Pitch, width, height, image, 0x12, width * 4, 0.0f, 10);
        else if (format == 0x0E || format == 0x0F)
            XGCompressRect(rect.pBits, format, rect.Pitch, width, height, image, 0x12, width * 4, 0.0f, 0);
        else if (format == 1)
            XBTexture_Swizzle8(image, rect.pBits, width, height);
        if (--levels != 0) {
            void* next;
            if (format == 1)
                next = XBMipData_Downsample8((const u8*)image, width, height, level);
            else
                next = XBMipData_Downsample32((const u32*)image, width, height, level);
            height >>= 1;
            width >>= 1;
            if (level != 0 || !(keepSource & 1))
                operator delete(image);
            image = next;
        } else {
            if (level != 0 || !(keepSource & 1))
                operator delete(image);
        }
        texture->UnlockRect_001703C8(level);
    }
    return texture;
}
