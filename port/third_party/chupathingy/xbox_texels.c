// xbox_texels.c - Xbox texture layouts and texel conversion; see xbox_texels.h.
// Adapted from Chupathingy's port/linux/src/xbox_textures.c (GPL-3.0, commit
// 9990568507eede8b81edd5437a4860de5465c408).
#include "xbox_texels.h"

#include <stdlib.h>
#include <string.h>

// ---- formats ------------------------------------------------------------------------------
typedef struct {
    uint8_t kind, bytes, linear;
} format_information;

static const format_information g_formats[0x42] = {
    [0x00] = {XT_L8, 1, 0},        [0x01] = {XT_AL8, 1, 0},       [0x02] = {XT_A1R5G5B5, 2, 0},
    [0x03] = {XT_X1R5G5B5, 2, 0},  [0x04] = {XT_A4R4G4B4, 2, 0},  [0x05] = {XT_R5G6B5, 2, 0},
    [0x06] = {XT_A8R8G8B8, 4, 0},  [0x07] = {XT_X8R8G8B8, 4, 0},  [0x0b] = {XT_P8, 1, 0},
    [0x0c] = {XT_DXT1, 8, 0},      [0x0e] = {XT_DXT3, 16, 0},     [0x0f] = {XT_DXT5, 16, 0},
    [0x10] = {XT_A1R5G5B5, 2, 1},  [0x11] = {XT_R5G6B5, 2, 1},    [0x12] = {XT_A8R8G8B8, 4, 1},
    [0x13] = {XT_L8, 1, 1},        [0x16] = {XT_R8B8, 2, 1},      [0x17] = {XT_G8B8, 2, 1},
    [0x19] = {XT_A8, 1, 0},        [0x1a] = {XT_A8L8, 2, 0},      [0x1b] = {XT_AL8, 1, 1},
    [0x1c] = {XT_X1R5G5B5, 2, 1},  [0x1d] = {XT_A4R4G4B4, 2, 1},  [0x1e] = {XT_X8R8G8B8, 4, 1},
    [0x1f] = {XT_A8, 1, 1},        [0x20] = {XT_A8L8, 2, 1},      [0x24] = {XT_YUY2, 2, 1},
    [0x25] = {XT_UYVY, 2, 1},      [0x27] = {XT_R6G5B5, 2, 0},    [0x28] = {XT_G8B8, 2, 0},
    [0x29] = {XT_R8B8, 2, 0},      [0x2a] = {XT_D24S8, 4, 0},     [0x2b] = {XT_F24S8, 4, 0},
    [0x2c] = {XT_D16, 2, 0},       [0x2d] = {XT_F16, 2, 0},       [0x2e] = {XT_D24S8, 4, 1},
    [0x2f] = {XT_F24S8, 4, 1},     [0x30] = {XT_D16, 2, 1},       [0x31] = {XT_F16, 2, 1},
    [0x32] = {XT_L16, 2, 0},       [0x33] = {XT_V16U16, 4, 0},    [0x35] = {XT_L16, 2, 1},
    [0x36] = {XT_V16U16, 4, 1},    [0x37] = {XT_R6G5B5, 2, 1},    [0x38] = {XT_R5G5B5A1, 2, 0},
    [0x39] = {XT_R4G4B4A4, 2, 0},  [0x3a] = {XT_A8B8G8R8, 4, 0},  [0x3b] = {XT_B8G8R8A8, 4, 0},
    [0x3c] = {XT_R8G8B8A8, 4, 0},  [0x3d] = {XT_R5G5B5A1, 2, 1},  [0x3e] = {XT_R4G4B4A4, 2, 1},
    [0x3f] = {XT_A8B8G8R8, 4, 1},  [0x40] = {XT_B8G8R8A8, 4, 1},  [0x41] = {XT_R8G8B8A8, 4, 1},
};

bool xt_format_info(uint32_t format, uint32_t* kind, uint32_t* bytes, bool* linear) {
    if (format < sizeof g_formats / sizeof g_formats[0] && g_formats[format].kind != XT_UNKNOWN) {
        *kind = g_formats[format].kind;
        *bytes = g_formats[format].bytes;
        *linear = g_formats[format].linear;
        return true;
    }
    *kind = XT_A8R8G8B8;
    *bytes = 4;
    *linear = false;
    return false;
}

static bool kind_compressed(uint32_t kind) { return kind == XT_DXT1 || kind == XT_DXT3 || kind == XT_DXT5; }

// ---- geometry ------------------------------------------------------------------------------
uint32_t xt_level_dim(uint32_t base, uint32_t level) {
    uint32_t v = level < 32 ? base >> level : 0;
    return v ? v : 1;
}

void xt_describe(uint32_t format_word, uint32_t size_word, xt_desc* d) {
    memset(d, 0, sizeof *d);
    d->format = (format_word >> 8) & 0xFF;
    bool linear;
    xt_format_info(d->format, &d->kind, &d->bytes, &linear);
    d->cube = (format_word & 4) != 0;
    d->compressed = kind_compressed(d->kind);
    d->depth_format = d->kind == XT_D24S8 || d->kind == XT_D16 || d->kind == XT_F24S8 || d->kind == XT_F16;
    if (size_word) {
        d->width = (size_word & 0xFFF) + 1;
        d->height = ((size_word >> 12) & 0xFFF) + 1;
        d->depth = 1;
        d->levels = 1;
        d->pitch = ((size_word >> 24) + 1) * 64;
        d->linear = true;
    } else {
        d->width = 1u << ((format_word >> 20) & 0xF);
        d->height = 1u << ((format_word >> 24) & 0xF);
        d->depth = 1u << ((format_word >> 28) & 0xF);
        d->levels = (format_word >> 16) & 0xF;
        if (!d->levels) d->levels = 1;
        d->linear = linear;
        d->pitch = d->compressed ? ((d->width + 3) / 4) * d->bytes : d->width * d->bytes;
    }
    if (((format_word >> 4) & 0xF) != 3) d->depth = 1;
}

uint32_t xt_level_bytes(const xt_desc* d, uint32_t level) {
    uint32_t w = xt_level_dim(d->width, level), h = xt_level_dim(d->height, level);
    uint32_t z = xt_level_dim(d->depth, level);
    if (d->compressed) return ((w + 3) / 4) * ((h + 3) / 4) * d->bytes * z;
    if (d->linear) return d->pitch * h;
    return w * h * z * d->bytes;
}

uint32_t xt_level_offset(const xt_desc* d, uint32_t level) {
    uint32_t off = 0;
    for (uint32_t i = 0; i < level && i < d->levels; i++) off += xt_level_bytes(d, i);
    return off;
}

uint32_t xt_level_pitch(const xt_desc* d, uint32_t level) {
    if (d->linear) return d->pitch;
    if (d->compressed) return ((xt_level_dim(d->width, level) + 3) / 4) * d->bytes;
    return xt_level_dim(d->width, level) * d->bytes;
}

uint32_t xt_face_size(const xt_desc* d) {
    uint32_t size = xt_level_offset(d, d->levels);
    if (d->cube) size = (size + 127) & ~127u;
    return size;
}

uint32_t xt_total_size(const xt_desc* d) { return xt_face_size(d) * (d->cube ? 6 : 1); }

// ---- swizzling ------------------------------------------------------------------------------
xt_swizzle_masks xt_masks(uint32_t width, uint32_t height, uint32_t depth) {
    xt_swizzle_masks m = {0, 0, 0};
    uint32_t bit = 1, mask_bit = 1;
    bool done;
    // bits of x, y and z alternate until each dimension runs out
    do {
        done = true;
        if (bit < width) {
            m.x |= mask_bit;
            mask_bit <<= 1;
            done = false;
        }
        if (bit < height) {
            m.y |= mask_bit;
            mask_bit <<= 1;
            done = false;
        }
        if (bit < depth) {
            m.z |= mask_bit;
            mask_bit <<= 1;
            done = false;
        }
        bit <<= 1;
    } while (!done && bit);
    return m;
}

uint32_t xt_spread(uint32_t mask, uint32_t value) {
    uint32_t result = 0, bit = 1;
    while (value && bit) {
        if (mask & bit) {
            if (value & 1) result |= bit;
            value >>= 1;
        }
        bit <<= 1;
    }
    return result;
}

void xt_swizzle_rect(const uint8_t* src, uint32_t pitch, uint32_t sx, uint32_t sy, uint32_t w, uint32_t h,
                     uint8_t* dst, uint32_t tw, uint32_t th, uint32_t dx, uint32_t dy, uint32_t bpp) {
    xt_swizzle_masks m = xt_masks(tw, th, 1);
    for (uint32_t y = 0; y < h; y++) {
        uint32_t oy = xt_spread(m.y, dy + y);
        const uint8_t* row = src + (sy + y) * pitch + sx * bpp;
        for (uint32_t x = 0; x < w; x++) memcpy(dst + (xt_spread(m.x, dx + x) | oy) * bpp, row + x * bpp, bpp);
    }
}

void xt_unswizzle(const uint8_t* src, uint32_t tw, uint32_t th, uint32_t bpp, uint8_t* dst, uint32_t pitch) {
    xt_swizzle_masks m = xt_masks(tw, th, 1);
    for (uint32_t y = 0; y < th; y++) {
        uint32_t oy = xt_spread(m.y, y);
        for (uint32_t x = 0; x < tw; x++) memcpy(dst + y * pitch + x * bpp, src + (xt_spread(m.x, x) | oy) * bpp, bpp);
    }
}

// ---- texel conversion ------------------------------------------------------------------------
static uint32_t expand5(uint32_t v) { return (v << 3) | (v >> 2); }
static uint32_t expand6(uint32_t v) { return (v << 2) | (v >> 4); }
static uint32_t expand4(uint32_t v) { return v * 0x11; }
static uint32_t argb(uint32_t a, uint32_t r, uint32_t g, uint32_t b) { return (a << 24) | (r << 16) | (g << 8) | b; }
static uint8_t clamp_byte(int32_t v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

static uint32_t yuv_to_argb(int32_t y, int32_t u, int32_t v) {
    int32_t c = y - 16, d = u - 128, e = v - 128;
    return argb(255, clamp_byte((298 * c + 409 * e + 128) >> 8), clamp_byte((298 * c - 100 * d - 208 * e + 128) >> 8),
                clamp_byte((298 * c + 516 * d + 128) >> 8));
}

#define TEXEL16(s) ((uint32_t)(s)[0] | ((uint32_t)(s)[1] << 8))
#define TEXEL32(s) (TEXEL16(s) | ((uint32_t)(s)[2] << 16) | ((uint32_t)(s)[3] << 24))

static uint32_t convert_texel(uint32_t kind, const uint8_t* s, uint32_t x, const uint8_t* row) {
    switch (kind) {
    case XT_A8R8G8B8: return TEXEL32(s);
    case XT_X8R8G8B8: return TEXEL32(s) | 0xFF000000u;
    case XT_R5G6B5:
        return argb(255, expand5(TEXEL16(s) >> 11), expand6((TEXEL16(s) >> 5) & 0x3F), expand5(TEXEL16(s) & 0x1F));
    case XT_A1R5G5B5:
        return argb((TEXEL16(s) & 0x8000) ? 255 : 0, expand5((TEXEL16(s) >> 10) & 0x1F),
                    expand5((TEXEL16(s) >> 5) & 0x1F), expand5(TEXEL16(s) & 0x1F));
    case XT_X1R5G5B5:
        return argb(255, expand5((TEXEL16(s) >> 10) & 0x1F), expand5((TEXEL16(s) >> 5) & 0x1F),
                    expand5(TEXEL16(s) & 0x1F));
    case XT_A4R4G4B4:
        return argb(expand4(TEXEL16(s) >> 12), expand4((TEXEL16(s) >> 8) & 0xF), expand4((TEXEL16(s) >> 4) & 0xF),
                    expand4(TEXEL16(s) & 0xF));
    case XT_L8: return argb(255, s[0], s[0], s[0]);
    case XT_AL8: return argb(s[0], s[0], s[0], s[0]);
    case XT_A8: return argb(s[0], 255, 255, 255);
    case XT_A8L8: return argb(s[1], s[0], s[0], s[0]);
    case XT_P8: return argb(255, s[0], s[0], s[0]);
    // V8U8 shares this format: U (the low byte) reads as red, V as green
    case XT_G8B8: return argb(255, s[0], s[1], 0);
    case XT_R8B8: return argb(255, s[1], 0, s[0]);
    case XT_R6G5B5:
        return argb(255, expand6(TEXEL16(s) >> 10), expand5((TEXEL16(s) >> 5) & 0x1F), expand5(TEXEL16(s) & 0x1F));
    case XT_L16: return argb(255, s[1], s[1], s[1]);
    case XT_V16U16: return argb(255, s[1], s[3], 0);
    case XT_A8B8G8R8: return argb(s[3], s[0], s[1], s[2]);
    case XT_B8G8R8A8: return argb(s[0], s[1], s[2], s[3]);
    case XT_R8G8B8A8: return argb(s[0], s[3], s[2], s[1]);
    case XT_R5G5B5A1:
        return argb((TEXEL16(s) & 1) ? 255 : 0, expand5(TEXEL16(s) >> 11), expand5((TEXEL16(s) >> 6) & 0x1F),
                    expand5((TEXEL16(s) >> 1) & 0x1F));
    case XT_R4G4B4A4:
        return argb(expand4(TEXEL16(s) & 0xF), expand4(TEXEL16(s) >> 12), expand4((TEXEL16(s) >> 8) & 0xF),
                    expand4((TEXEL16(s) >> 4) & 0xF));
    case XT_YUY2: {
        const uint8_t* pair = row + (x & ~1u) * 2;
        return yuv_to_argb(pair[(x & 1) ? 2 : 0], pair[1], pair[3]);
    }
    case XT_UYVY: {
        const uint8_t* pair = row + (x & ~1u) * 2;
        return yuv_to_argb(pair[(x & 1) ? 3 : 1], pair[0], pair[2]);
    }
    // depth read as colour (a depth buffer remapped as a texture): the raw bytes
    case XT_D24S8: case XT_F24S8: return TEXEL32(s);
    case XT_D16: case XT_F16: return argb(255, s[1], s[0], 0);
    default: return TEXEL32(s);
    }
}

void xt_decode_level(const xt_desc* d, uint32_t level, const uint8_t* src, uint32_t* dst) {
    uint32_t width = xt_level_dim(d->width, level), height = xt_level_dim(d->height, level);
    uint32_t depth = xt_level_dim(d->depth, level);
    if (d->linear) {
        uint32_t pitch = d->pitch;
        uint32_t row_texels = d->bytes ? pitch / d->bytes : 0;
        if (d->kind == XT_YUY2 || d->kind == XT_UYVY) row_texels &= ~1u;
        for (uint32_t z = 0; z < depth; z++)
            for (uint32_t y = 0; y < height; y++) {
                const uint8_t* row = src + (z * height + y) * pitch;
                uint32_t* out = dst + (z * height + y) * width;
                if (d->kind == XT_A8R8G8B8 && row_texels >= width) {
                    memcpy(out, row, width * 4);
                    continue;
                }
                for (uint32_t x = 0; x < width; x++)
                    out[x] = x < row_texels ? convert_texel(d->kind, row + x * d->bytes, x, row) : 0;
            }
        return;
    }
    xt_swizzle_masks m = xt_masks(width, height, depth);
    uint32_t* xo = malloc(width * sizeof *xo);
    if (!xo) return;
    for (uint32_t x = 0; x < width; x++) xo[x] = xt_spread(m.x, x);
    for (uint32_t z = 0; z < depth; z++) {
        uint32_t zo = xt_spread(m.z, z);
        for (uint32_t y = 0; y < height; y++) {
            uint32_t yo = xt_spread(m.y, y) | zo;
            uint32_t* out = dst + (z * height + y) * width;
            for (uint32_t x = 0; x < width; x++) {
                const uint8_t* t = src + (xo[x] | yo) * d->bytes;
                out[x] = convert_texel(d->kind, t, x, t);
            }
        }
    }
    free(xo);
}

// ---- DXT ----------------------------------------------------------------------------------------
static uint32_t color565(uint32_t v) { return argb(255, expand5(v >> 11), expand6((v >> 5) & 0x3F), expand5(v & 0x1F)); }

static uint32_t mix(uint32_t a, uint32_t b, uint32_t wa, uint32_t wb, uint32_t div) {
    uint32_t r = 0;
    for (int sh = 0; sh < 24; sh += 8) r |= ((((a >> sh) & 0xFF) * wa + ((b >> sh) & 0xFF) * wb) / div) << sh;
    return r | 0xFF000000u;
}

static void dxt_color_block(const uint8_t* block, bool dxt1, uint32_t colors[16]) {
    uint32_t c0 = block[0] | (block[1] << 8), c1 = block[2] | (block[3] << 8);
    uint32_t pal[4];
    uint32_t bits = block[4] | (block[5] << 8) | ((uint32_t)block[6] << 16) | ((uint32_t)block[7] << 24);
    pal[0] = color565(c0);
    pal[1] = color565(c1);
    if (c0 > c1 || !dxt1) {
        pal[2] = mix(pal[0], pal[1], 2, 1, 3);
        pal[3] = mix(pal[0], pal[1], 1, 2, 3);
    } else {
        pal[2] = mix(pal[0], pal[1], 1, 1, 2);
        pal[3] = 0;
    }
    for (int i = 0; i < 16; i++) colors[i] = pal[(bits >> (i * 2)) & 3];
}

void xt_dxt_decode_level(uint32_t kind, const uint8_t* src, uint32_t width, uint32_t height, uint32_t* dst) {
    uint32_t bx_n = (width + 3) / 4, by_n = (height + 3) / 4, bb = kind == XT_DXT1 ? 8 : 16;
    for (uint32_t by = 0; by < by_n; by++)
        for (uint32_t bx = 0; bx < bx_n; bx++) {
            const uint8_t* block = src + (by * bx_n + bx) * bb;
            uint32_t colors[16], alpha[16];
            if (kind == XT_DXT1) {
                dxt_color_block(block, true, colors);
                for (int i = 0; i < 16; i++) alpha[i] = colors[i] >> 24;
            } else {
                dxt_color_block(block + 8, false, colors);
                if (kind == XT_DXT3) {
                    for (int i = 0; i < 16; i++) alpha[i] = expand4((block[i / 2] >> ((i & 1) * 4)) & 0xF);
                } else {
                    uint32_t a0 = block[0], a1 = block[1], v[8];
                    uint64_t bits = 0;
                    for (int b = 0; b < 6; b++) bits |= (uint64_t)block[2 + b] << (b * 8);
                    v[0] = a0;
                    v[1] = a1;
                    if (a0 > a1) {
                        for (int i = 2; i < 8; i++) v[i] = ((8 - i) * a0 + (i - 1) * a1) / 7;
                    } else {
                        for (int i = 2; i < 6; i++) v[i] = ((6 - i) * a0 + (i - 1) * a1) / 5;
                        v[6] = 0;
                        v[7] = 255;
                    }
                    for (int i = 0; i < 16; i++) alpha[i] = v[(bits >> (i * 3)) & 7];
                }
            }
            for (uint32_t y = 0; y < 4; y++)
                for (uint32_t x = 0; x < 4; x++) {
                    uint32_t px = bx * 4 + x, py = by * 4 + y;
                    if (px < width && py < height)
                        dst[py * width + px] = (colors[y * 4 + x] & 0x00FFFFFFu) | (alpha[y * 4 + x] << 24);
                }
        }
}
