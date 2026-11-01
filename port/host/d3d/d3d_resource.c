// d3d_resource.c - D3D resources in guest memory (Register, AddRef, Release, GetType,
// LockRect, Lock2) and the XGRAPHICS helpers the game calls (header setters, swizzling,
// DXT compression, buffers). Behaviour follows the XDK 5849 code in the XBE.
#include "d3d_internal.h"

#define STB_DXT_STATIC
#define STB_DXT_IMPLEMENTATION
#include "stb/stb_dxt.h"

// ---- resources -----------------------------------------------------------------------------------
// Data += base; Data is then masked to a physical address except for push buffers (0x0021BF90).
void w2c_pon_D3DResource_Register(struct w2c_pon* ctx, u32 res, u32 base) {
    (void)ctx;
    u32 data = rd32(res + XB_RES_DATA) + base;
    if ((rd32(res) & XB_COMMON_TYPE_MASK) != XB_TYPE_PUSHBUFFER) {
        if ((data & 0xF0000000u) != 0x80000000u && (data & 0xF0000000u) != 0)
            pon_log_once("d3d-register-va", "d3d: D3DResource_Register of 0x%08X + 0x%08X: not contiguous memory",
                         rd32(res + XB_RES_DATA), base);
        else if (data < 0x80000000u && data >= PON_HEAP_LO)
            pon_log_once("d3d-register-heap",
                         "d3d: a resource registered in the guest heap (0x%08X): the GPU view (|0x80000000) differs",
                         data);
        data &= 0x0FFFFFFFu;
    }
    wr32(res + XB_RES_DATA, data);
}

// The low 16 bits count references; a surface with a parent references it too (0x0021BE70).
u32 w2c_pon_D3DResource_AddRef(struct w2c_pon* ctx, u32 res) {
    u32 c = rd32(res);
    if (!(c & 0xFFFF) && (c & XB_COMMON_TYPE_MASK) == XB_TYPE_SURFACE && rd32(res + XB_RES_PARENT))
        w2c_pon_D3DResource_AddRef(ctx, rd32(res + XB_RES_PARENT));
    c++;
    wr32(res, c);
    return c & 0xFFFF;
}

// 0x0021BEB0: the last reference releases a surface's parent; a resource D3D created
// would be freed (the game only releases headers it made itself, never D3D's).
u32 w2c_pon_D3DResource_Release(struct w2c_pon* ctx, u32 res) {
    u32 c = rd32(res);
    if ((c & 0xFFFF) == 1) {
        if ((c & XB_COMMON_TYPE_MASK) == XB_TYPE_SURFACE && rd32(res + XB_RES_PARENT))
            w2c_pon_D3DResource_Release(ctx, rd32(res + XB_RES_PARENT));
        if (!(c & XB_COMMON_INTREFCOUNT_MASK)) {
            if (c & XB_COMMON_D3DCREATED)
                pon_log_once("d3d-destroy", "d3d: release of a D3D-created resource 0x%08X (not freed)", res);
            wr32(res, c - 1);
            return 0;
        }
    }
    if (c & 0xFFFF) c--;
    wr32(res, c);
    return c & 0xFFFF;
}

// D3DRTYPE: SURFACE 1, VOLUME 2, TEXTURE 3, VOLUMETEXTURE 4, CUBETEXTURE 5, VERTEXBUFFER 6,
// INDEXBUFFER 7, PUSHBUFFER 8, PALETTE 9, FIXUP 10 (0x0021BF00).
u32 w2c_pon_D3DResource_GetType(struct w2c_pon* ctx, u32 res) {
    (void)ctx;
    u32 type = rd32(res) & XB_COMMON_TYPE_MASK;
    u32 fmt = rd32(res + XB_RES_FORMAT);
    switch (type) {
    case XB_TYPE_VERTEXBUFFER: return 6;
    case XB_TYPE_INDEXBUFFER: return 7;
    case XB_TYPE_PUSHBUFFER: return 8;
    case XB_TYPE_PALETTE: return 9;
    case XB_TYPE_TEXTURE:
        if (fmt & 4) return 5;
        return (fmt & 0xF0) > 0x20 ? 4 : 3;
    case XB_TYPE_SURFACE: return (fmt & 0xF0) > 0x20 ? 2 : 1;
    default: return 10;
    }
}

// D3DTexture_LockRect(texture, level, D3DLOCKED_RECT* {Pitch, pBits}, rect, flags) through
// Lock2DSurface (0x00223BC0): the level's CPU address plus the rectangle's offset.
// Memory a render target was drawn into is read back first, so the CPU sees the picture.
void w2c_pon_D3DTexture_LockRect(struct w2c_pon* ctx, u32 tex, u32 level, u32 locked, u32 rect, u32 flags) {
    (void)ctx;
    xt_desc d;
    xt_describe(rd32(tex + XB_RES_FORMAT), rd32(tex + XB_RES_SIZE), &d);
    u32 base = xb_cpu(rd32(tex + XB_RES_DATA));
    u32 pitch = xt_level_pitch(&d, level);
    u32 bits = base + xt_level_offset(&d, level);
    if (rect) {
        u32 left = rd32(rect + 0), top = rd32(rect + 4);
        bits += top * pitch + left * (d.compressed ? d.bytes / 4 : d.bytes);
    }
    if (locked) {
        wr32(locked + 0, pitch);
        wr32(locked + 4, bits);
    }
    extern void d3d_rt_readback(u32 gpu, u32 width, u32 height);
    extern void d3d_texture_invalidate(u32 gpu);
    D3D_ENTER();
    if (!(flags & 0x20))   // not D3DLOCK_NOOVERWRITE: the CPU may read what was drawn there
        d3d_rt_readback(xb_gpu(rd32(tex + XB_RES_DATA)), d.width, d.height);
    // the CPU writes it now (and the game's unlock makes no D3D call)
    d3d_texture_invalidate(xb_gpu(bits));
    D3D_LEAVE();
}

// D3DVertexBuffer_Lock2(buffer, flags) (0x002211D0): the CPU address of the data.
u32 w2c_pon_D3DVertexBuffer_Lock2(struct w2c_pon* ctx, u32 vb, u32 flags) {
    (void)ctx;
    (void)flags;
    if (!vb) return 0x80000000u;
    return xb_cpu(rd32(vb + XB_RES_DATA));
}

// ---- XGRAPHICS: resource headers -------------------------------------------------------------------
// The XDK's per-format byte (0x0024F740): bit 0 swizzled, bits 2..5 bits per texel. The
// table is in the loaded XBE; read it there.
static u32 xg_format_byte(u32 fmt) { return fmt < 0x42 ? rd8(0x0024F740 + fmt) : 0; }
static bool xg_compressed(u32 fmt) { return fmt == 0x0C || fmt == 0x0E || fmt == 0x0F; }
static u32 log2u(u32 v) { return v ? (u32)__builtin_ctz(v) : 0; }   // bsf, as the XDK

// 0x0022F138: the Format and Size words of a texture or surface; returns its size in bytes.
static u32 xg_encode(u32 w, u32 h, u32 depth, u32 levels, u32 fmt, u32 pitch, bool cube, bool volume, u32* fmt_word,
                     u32* size_word) {
    u32 info = xg_format_byte(fmt);
    u32 bpp = info & 0x3C;
    u32 size = 0, lw = 0, lh = 0, ld = 0, sw = 0, sh = 0;
    if (!(info & 1) && !xg_compressed(fmt)) {
        // linear
        if (!levels) levels = 1;
        if (!pitch) pitch = ((bpp * w >> 3) + 0x3F) & ~0x3Fu;
        sw = w;
        sh = h;
        size = h * pitch;
    } else {
        lw = log2u(w);
        lh = log2u(h);
        ld = log2u(depth);
        u32 minlog = xg_compressed(fmt) ? 2 : 0;
        if (!levels) {
            u32 m = lw > lh ? lw : lh;
            if (ld > m) m = ld;
            levels = m + 1;
        }
        u32 a = lw, b = lh, c = ld;
        for (u32 i = 0; i < levels; i++) {
            u32 ea = a > minlog ? a : minlog, eb = b > minlog ? b : minlog;
            size += ((1u << (ea + eb + c)) * bpp) >> 3;
            if (a) a--;
            if (b) b--;
            if (c) c--;
        }
        if (cube) size = ((size + 0x7F) & ~0x7Fu) * 6;
    }
    *fmt_word = (ld << 28) | (lh << 24) | (lw << 20) | (levels << 16) | (fmt << 8) | ((volume ? 3u : 2u) << 4) |
                (cube ? 4u : 0u) | 8u | 1u;
    if (sw) *size_word = (((pitch >> 6) - 1) << 24) | ((sh - 1) << 12) | (sw - 1);
    else *size_word = 0;
    return size;
}

// 0x0022F2D7: a texture header {Common 0x40001, Data, Lock 0, Format, Size}.
static u32 xg_texture_header(u32 w, u32 h, u32 depth, u32 levels, u32 usage, u32 fmt, u32 pitch, bool cube,
                             bool volume, u32 data, u32 tex) {
    u32 fw, sz;
    u32 size = xg_encode(w, h, depth, levels, fmt, pitch, cube, volume, &fw, &sz);
    if (usage & 0x10000) fw &= ~8u;   // the border colour from the texture
    wr32(tex + XB_RES_COMMON, 0x40001);
    wr32(tex + XB_RES_DATA, data);
    wr32(tex + XB_RES_LOCK, 0);
    wr32(tex + XB_RES_FORMAT, fw);
    wr32(tex + XB_RES_SIZE, sz);
    return size;
}

// XGSetTextureHeader(Width, Height, Levels, Usage, Format, Pool, pTexture, Data, Pitch) is
// defined in d3d_xg_import.c (it returns the size whatever type the import has).
u32 d3d_xg_set_texture_header(u32 w, u32 h, u32 levels, u32 usage, u32 fmt, u32 tex, u32 data, u32 pitch) {
    return xg_texture_header(w, h, 1, levels, usage, fmt, pitch, false, false, data, tex);
}

// XGSetCubeTextureHeader(EdgeLength, Levels, Usage, Format, Pool, pCubeTexture, Data, Pitch).
u32 w2c_pon_XGSetCubeTextureHeader(struct w2c_pon* ctx, u32 edge, u32 levels, u32 usage, u32 fmt, u32 pool, u32 tex,
                                   u32 data, u32 pitch) {
    (void)ctx;
    (void)pool;
    return xg_texture_header(edge, edge, 1, levels, usage, fmt, pitch, true, false, data, tex);
}

// XGSetSurfaceHeader(Width, Height, Format, pSurface, Data, Pitch): {Common 0x50001, Data,
// Lock 0, Format, Size, Parent 0}.
void w2c_pon_XGSetSurfaceHeader(struct w2c_pon* ctx, u32 w, u32 h, u32 fmt, u32 surf, u32 data, u32 pitch) {
    (void)ctx;
    u32 fw, sz;
    xg_encode(w, h, 1, 1, fmt, pitch, false, false, &fw, &sz);
    wr32(surf + XB_RES_COMMON, 0x50001);
    wr32(surf + XB_RES_DATA, data);
    wr32(surf + XB_RES_LOCK, 0);
    wr32(surf + XB_RES_FORMAT, fw);
    wr32(surf + XB_RES_SIZE, sz);
    wr32(surf + XB_RES_PARENT, 0);
}

// ---- XGRAPHICS: swizzling and compression ------------------------------------------------------------
// XGSwizzleRect(pSource, Pitch, pRect, pDest, Width, Height, pPoint, BytesPerPixel):
// a rectangle of a linear image into a swizzled Width x Height texture.
void w2c_pon_XGSwizzleRect(struct w2c_pon* ctx, u32 src, u32 pitch, u32 rect, u32 dst, u32 w, u32 h, u32 point,
                           u32 bpp) {
    (void)ctx;
    u32 sx = 0, sy = 0, rw = w, rh = h, dx = 0, dy = 0;
    if (rect) {
        sx = rd32(rect + 0);
        sy = rd32(rect + 4);
        rw = rd32(rect + 8) - sx;
        rh = rd32(rect + 12) - sy;
    }
    if (point) {
        dx = rd32(point + 0);
        dy = rd32(point + 4);
    }
    if (!pitch) pitch = w * bpp;
    if (!bpp || !w || !h) return;
    xt_swizzle_rect(gptr(src), pitch, sx, sy, rw, rh, gptr(dst), w, h, dx, dy, bpp);
}

// One 4x4 block of source texels as RGBA bytes (edges repeated).
static void fetch_block(const u8* src, u32 src_fmt, u32 src_pitch, u32 w, u32 h, u32 bx, u32 by, u8 rgba[64]) {
    xt_desc d;
    for (u32 y = 0; y < 4; y++)
        for (u32 x = 0; x < 4; x++) {
            u32 px = bx * 4 + x, py = by * 4 + y;
            if (px >= w) px = w - 1;
            if (py >= h) py = h - 1;
            u32 argb;
            if (src_fmt == 0x12 || src_fmt == 0x1E || src_fmt == 0x06 || src_fmt == 0x07) {
                if (src_fmt == 0x06 || src_fmt == 0x07) {
                    // swizzled source
                    xt_swizzle_masks m = xt_masks(w, h, 1);
                    memcpy(&argb, src + (xt_spread(m.x, px) | xt_spread(m.y, py)) * 4, 4);
                } else {
                    memcpy(&argb, src + py * src_pitch + px * 4, 4);
                }
                if (src_fmt == 0x1E || src_fmt == 0x07) argb |= 0xFF000000u;
            } else {
                (void)d;
                argb = 0xFFFF00FFu;
            }
            u8* o = rgba + (y * 4 + x) * 4;
            o[0] = (u8)(argb >> 16);
            o[1] = (u8)(argb >> 8);
            o[2] = (u8)argb;
            o[3] = (u8)(argb >> 24);
        }
}

// XGCompressRect(pDestBuf, DestFormat, dwDestPitch, dwWidth, dwHeight, pSrcData, SrcFormat,
// dwSrcPitch, fAlphaRef, dwFlags): ARGB into DXT1 (0x0C), DXT2/3 (0x0E) or DXT4/5 (0x0F).
u32 w2c_pon_XGCompressRect(struct w2c_pon* ctx, u32 dst, u32 dst_fmt, u32 dst_pitch, u32 w, u32 h, u32 src,
                           u32 src_fmt, u32 src_pitch, f32 alpha_ref, u32 flags) {
    (void)ctx;
    if (src_fmt != 0x12 && src_fmt != 0x1E && src_fmt != 0x06 && src_fmt != 0x07) {
        pon_log_once("d3d-xgc-src", "d3d: XGCompressRect from format 0x%X is not implemented", src_fmt);
        return 0x80004005u;
    }
    if (!xg_compressed(dst_fmt)) {
        pon_log_once("d3d-xgc-dst", "d3d: XGCompressRect to format 0x%X is not implemented", dst_fmt);
        return 0x80004005u;
    }
    if (alpha_ref > 0.0f && dst_fmt == 0x0C)
        pon_log_once("d3d-xgc-aref", "d3d: XGCompressRect alpha reference %g for DXT1 ignored (opaque blocks)",
                     (double)alpha_ref);
    (void)flags;
    u32 bb = dst_fmt == 0x0C ? 8 : 16;
    u32 bw = (w + 3) / 4, bh = (h + 3) / 4;
    if (!dst_pitch) dst_pitch = bw * bb;
    if (!src_pitch) src_pitch = w * 4;
    const u8* s = gptr(src);
    u8* out = gptr(dst);
    for (u32 by = 0; by < bh; by++)
        for (u32 bx = 0; bx < bw; bx++) {
            u8 rgba[64];
            fetch_block(s, src_fmt, src_pitch, w, h, bx, by, rgba);
            u8* block = out + by * dst_pitch + bx * bb;
            if (dst_fmt == 0x0C) {
                stb_compress_dxt_block(block, rgba, 0, STB_DXT_HIGHQUAL);
            } else if (dst_fmt == 0x0F) {
                stb_compress_dxt_block(block, rgba, 1, STB_DXT_HIGHQUAL);
            } else {
                // DXT3: explicit 4-bit alpha, then a colour block
                for (int i = 0; i < 8; i++)
                    block[i] = (u8)((rgba[(i * 2) * 4 + 3] >> 4) | (rgba[(i * 2 + 1) * 4 + 3] & 0xF0));
                stb_compress_dxt_block(block + 8, rgba, 0, STB_DXT_HIGHQUAL);
            }
        }
    return 0;
}

// ---- XGRAPHICS: buffers ------------------------------------------------------------------------------
// XGBuffer {refcount, pData, size} (0x00232F7A).
u32 w2c_pon_XGBufferCreate(struct w2c_pon* ctx, u32 size, u32 out) {
    (void)ctx;
    u32 b = pon_heap_alloc(12, 16);
    u32 data = pon_heap_alloc(size ? size : 1, 16);
    if (!b || !data) return 0x8007000Eu;
    wr32(b + 0, 1);
    wr32(b + 4, data);
    wr32(b + 8, size);
    if (out) wr32(out, b);
    return 0;
}

u32 w2c_pon_XGBuffer_GetBufferPointer(struct w2c_pon* ctx, u32 b) {
    (void)ctx;
    return b ? rd32(b + 4) : 0;
}
