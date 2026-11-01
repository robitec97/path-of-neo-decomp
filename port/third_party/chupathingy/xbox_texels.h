// xbox_texels.h - Xbox texture layouts (D3D 8 Format/Size words, swizzling, mip
// levels) and texel conversion to 32-bit ARGB.
//
// Adapted from Chupathingy's port/linux/src/xbox_textures.c (GPL-3.0, commit
// 9990568507eede8b81edd5437a4860de5465c408, https://github.com/ChupathingyCE/chupathingyce):
// the format table, the description of a Format/Size word pair, level sizes and
// offsets, swizzle masks, texel conversion and DXT decoding. Changes for the Path
// of Neo port: fixed-width types (unsigned long is 64-bit on the Mac), no GL, no
// Halo PC layouts, a swizzle/unswizzle of whole rectangles for XGSwizzleRect.
// Licence: GPL-3.0 (LICENSE in this directory).
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum xt_kind {
    XT_UNKNOWN,
    XT_A8R8G8B8, XT_X8R8G8B8, XT_R5G6B5, XT_A1R5G5B5, XT_X1R5G5B5, XT_A4R4G4B4,
    XT_L8, XT_AL8, XT_A8, XT_A8L8, XT_P8, XT_G8B8, XT_R8B8, XT_R6G5B5,
    XT_L16, XT_V16U16, XT_A8B8G8R8, XT_B8G8R8A8, XT_R8G8B8A8, XT_R5G5B5A1,
    XT_R4G4B4A4, XT_YUY2, XT_UYVY, XT_D24S8, XT_D16, XT_F24S8, XT_F16,
    XT_DXT1, XT_DXT3, XT_DXT5,
};

typedef struct {
    uint32_t format;      // D3DFORMAT (the Format word's bits 8..15)
    uint32_t kind;        // enum xt_kind
    uint32_t bytes;       // per texel; per 4x4 block for DXT
    uint32_t width, height, depth, levels;
    uint32_t pitch;       // bytes per row of level 0 (linear: from the Size word)
    bool linear;          // texel coordinates, rows `pitch` apart
    bool compressed;      // DXT
    bool cube;
    bool depth_format;    // D24S8 / D16 (and the float variants)
} xt_desc;

// The kind and bytes of a D3DFORMAT; false if unknown.
bool xt_format_info(uint32_t format, uint32_t* kind, uint32_t* bytes, bool* linear);
// A texture's (or surface's) geometry from its Format and Size words.
void xt_describe(uint32_t format_word, uint32_t size_word, xt_desc* d);
uint32_t xt_level_dim(uint32_t base, uint32_t level);
uint32_t xt_level_bytes(const xt_desc* d, uint32_t level);
uint32_t xt_level_offset(const xt_desc* d, uint32_t level);
uint32_t xt_level_pitch(const xt_desc* d, uint32_t level);
// Bytes of one face (all levels; cube faces 128-aligned) and of the whole texture.
uint32_t xt_face_size(const xt_desc* d);
uint32_t xt_total_size(const xt_desc* d);

// One level (all slices) of an uncompressed texture into 0xAARRGGBB words.
void xt_decode_level(const xt_desc* d, uint32_t level, const uint8_t* src, uint32_t* dst);
// One DXT level into 0xAARRGGBB words (for formats GL cannot take).
void xt_dxt_decode_level(uint32_t kind, const uint8_t* src, uint32_t width, uint32_t height, uint32_t* dst);

// Morton order of a width x height (x depth) power-of-two texture.
typedef struct {
    uint32_t x, y, z;
} xt_swizzle_masks;
xt_swizzle_masks xt_masks(uint32_t width, uint32_t height, uint32_t depth);
uint32_t xt_spread(uint32_t mask, uint32_t value);
// Copies a w x h rectangle at (sx, sy) of a linear image (pitch bytes per row)
// into a swizzled texture of tw x th texels at (dx, dy), `bpp` bytes per texel.
void xt_swizzle_rect(const uint8_t* src, uint32_t pitch, uint32_t sx, uint32_t sy, uint32_t w, uint32_t h,
                     uint8_t* dst, uint32_t tw, uint32_t th, uint32_t dx, uint32_t dy, uint32_t bpp);
// The reverse: a swizzled texture into a linear image.
void xt_unswizzle(const uint8_t* src, uint32_t tw, uint32_t th, uint32_t bpp, uint8_t* dst, uint32_t pitch);
