// d3d_xg_import.c - the import XGSetTextureHeader, defined without game.h.
//
// The XDK function returns the texture's size and sgTexture_Xbox / sgTextureCube_Xbox use
// it, but the import's type comes from whichever declaration of the game the link sees
// first: `void` while SG_RenderSurface_Xbox.cpp declares it so (docs/findings/
// port_d3d.md), `u32` once every declaration returns the size. This file does not see the
// generated prototype, so one definition returning the size serves both (on arm64 and
// x86-64 a caller expecting void ignores the result register).
#include <stdint.h>

struct w2c_pon;
uint32_t d3d_xg_set_texture_header(uint32_t w, uint32_t h, uint32_t levels, uint32_t usage, uint32_t fmt,
                                   uint32_t tex, uint32_t data, uint32_t pitch);

uint32_t w2c_pon_XGSetTextureHeader(struct w2c_pon* ctx, uint32_t w, uint32_t h, uint32_t levels, uint32_t usage,
                                    uint32_t fmt, uint32_t pool, uint32_t tex, uint32_t data, uint32_t pitch) {
    (void)ctx;
    (void)pool;
    return d3d_xg_set_texture_header(w, h, levels, usage, fmt, tex, data, pitch);
}
