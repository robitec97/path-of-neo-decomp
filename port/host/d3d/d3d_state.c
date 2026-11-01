// d3d_state.c - device state the game sets: render and texture stage states, shader
// constants, the vertex and pixel shaders, vertex inputs, textures, streams, the
// viewport, depth clip planes, render targets. GL state follows at draw time
// (d3d_draw.c); here only the state is recorded.
#include "d3d_internal.h"

void d3d_ps_set(u32 handle);
void d3d_ps_constant(u32 reg, const float v[4]);

// ---- render states ----------------------------------------------------------------------------
// D3D__RenderState (guest 0x0022BBC0) is kept current: the game reads FILLMODE there.
void w2c_pon_D3DDevice_SetRenderStateNotInline(struct w2c_pon* ctx, u32 state, u32 value) {
    (void)ctx;
    if (state >= XRS_MAX) {
        pon_log_once("d3d-rs-range", "d3d: SetRenderState(0x%X, 0x%X): no such state", state, value);
        return;
    }
    g_d3d.rs[state] = value;
    wr32(XB_RENDERSTATE_ADDR + 4 * state, value);
    if (state == XRS_ZBIAS) {
        // D3DDevice_SetRenderState_ZBias (0x0021DE80): the polygon offset states.
        float z = -(float)value;
        u32 on = value != 0;
        w2c_pon_D3DDevice_SetRenderStateNotInline(ctx, XRS_POLYGONOFFSETZSLOPESCALE, f2u(z * 0.25f));
        w2c_pon_D3DDevice_SetRenderStateNotInline(ctx, XRS_POLYGONOFFSETZOFFSET, f2u(z));
        w2c_pon_D3DDevice_SetRenderStateNotInline(ctx, XRS_POINTOFFSETENABLE, on);
        w2c_pon_D3DDevice_SetRenderStateNotInline(ctx, XRS_WIREFRAMEOFFSETENABLE, on);
        w2c_pon_D3DDevice_SetRenderStateNotInline(ctx, XRS_SOLIDOFFSETENABLE, on);
        return;
    }
    switch (state) {
    case XRS_ZFUNC: case XRS_ALPHAFUNC: case XRS_ALPHABLENDENABLE: case XRS_ALPHATESTENABLE: case XRS_ALPHAREF:
    case XRS_SRCBLEND: case XRS_DESTBLEND: case XRS_ZWRITEENABLE: case XRS_COLORWRITEENABLE: case XRS_STENCILZFAIL:
    case XRS_STENCILPASS: case XRS_STENCILFUNC: case XRS_STENCILREF: case XRS_STENCILMASK: case XRS_STENCILWRITEMASK:
    case XRS_BLENDOP: case XRS_BLENDCOLOR: case XRS_POINTOFFSETENABLE: case XRS_WIREFRAMEOFFSETENABLE:
    case XRS_SOLIDOFFSETENABLE: case XRS_POLYGONOFFSETZSLOPESCALE: case XRS_POLYGONOFFSETZOFFSET: case XRS_FILLMODE:
    case XRS_BACKFILLMODE: case XRS_ZENABLE: case XRS_STENCILENABLE: case XRS_STENCILFAIL: case XRS_FRONTFACE:
    case XRS_CULLMODE: case XRS_ZBIAS: case XRS_LINEWIDTH: case XRS_STENCILCULLENABLE: case XRS_DITHERENABLE:
    case XRS_SHADEMODE: case XRS_SPECULARENABLE: case XRS_MULTISAMPLEANTIALIAS: case XRS_MULTISAMPLEMASK:
    case XRS_TEXTUREFACTOR:
        break;
    case XRS_FOGENABLE:
        if (value) pon_log_once("d3d-fog", "d3d: D3DRS_FOGENABLE set: fog is not implemented");
        break;
    default: {
        char key[48];
        snprintf(key, sizeof key, "d3d-rs-%X", state);
        pon_log_once(key, "d3d: render state 0x%X = 0x%X recorded, not applied", state, value);
        break;
    }
    }
}

void w2c_pon_D3DDevice_SetTextureStageStateNotInline(struct w2c_pon* ctx, u32 stage, u32 state, u32 value) {
    (void)ctx;
    if (stage >= 4 || state >= XTSS_MAX) {
        pon_log_once("d3d-tss-range", "d3d: SetTextureStageState(%u, %u, 0x%X) out of range", stage, state, value);
        return;
    }
    g_d3d.tss[stage][state] = value;
}

// ---- textures and streams ------------------------------------------------------------------------
void w2c_pon_D3DDevice_SetTexture(struct w2c_pon* ctx, u32 stage, u32 texture) {
    (void)ctx;
    if (stage >= 4) return;
    g_d3d.tex[stage] = texture;
}

void w2c_pon_D3DDevice_SetStreamSource(struct w2c_pon* ctx, u32 stream, u32 vb, u32 stride) {
    (void)ctx;
    if (stream >= 16) return;
    g_d3d.stream[stream].vb = vb;
    g_d3d.stream[stream].stride = stride;
}

// ---- vertex shader constants ---------------------------------------------------------------------
// Every entry point takes the NV2A slot (D3D register + 96 in the 192-constant mode).
static void set_vsc(u32 reg, u32 data, u32 count) {
    for (u32 i = 0; i < count; i++) {
        u32 r = reg + i;
        if (r >= 192) {
            pon_log_once("d3d-vsc-range", "d3d: vertex shader constant slot %u out of range", r);
            return;
        }
        for (int k = 0; k < 4; k++) g_d3d.vsc[r][k] = rdf32(data + 16 * i + 4 * k);
    }
}

void w2c_pon_D3DDevice_SetVertexShaderConstant1(struct w2c_pon* ctx, u32 reg, u32 data) {
    (void)ctx;
    set_vsc(reg, data, 1);
}

void w2c_pon_D3DDevice_SetVertexShaderConstant1Fast(struct w2c_pon* ctx, u32 reg, u32 data) {
    (void)ctx;
    set_vsc(reg, data, 1);
}

void w2c_pon_D3DDevice_SetVertexShaderConstantNotInline(struct w2c_pon* ctx, u32 reg, u32 data, u32 dwords) {
    (void)ctx;
    set_vsc(reg, data, dwords / 4);
}

void w2c_pon_D3DDevice_SetVertexShaderConstantNotInlineFast(struct w2c_pon* ctx, u32 reg, u32 data, u32 dwords) {
    (void)ctx;
    set_vsc(reg, data, dwords / 4);
}

// D3DSCM_96CONSTANTS 0, 192CONSTANTS 1, 192CONSTANTSANDFIXEDPIPELINE 2, | 0x10
// NORESERVEDCONSTANTS. The game uses 0x11 (all 192 slots its own).
void w2c_pon_D3DDevice_SetShaderConstantMode(struct w2c_pon* ctx, u32 mode) {
    (void)ctx;
    if ((mode & ~0x10u) != 1) pon_log_once("d3d-scm", "d3d: shader constant mode 0x%X (only 192 constants is handled)", mode);
    g_d3d.shader_constant_mode = mode;
}

// ---- vertex shader -------------------------------------------------------------------------------
// The program (the .xvu file contents: header, then 16-byte instructions) is used from
// guest memory at draw time; the game loads every draw and always at address 0.
void w2c_pon_D3DDevice_LoadVertexShaderProgram(struct w2c_pon* ctx, u32 program, u32 address) {
    (void)ctx;
    if (address) pon_log_once("d3d-vs-addr", "d3d: LoadVertexShaderProgram at address %u (only 0 is handled)", address);
    g_d3d.vs_program = program;
    g_d3d.vs_load_addr = address;
}

void w2c_pon_D3DDevice_SelectVertexShaderDirect(struct w2c_pon* ctx, u32 vaf, u32 address) {
    (void)ctx;
    if (address) pon_log_once("d3d-vs-sel", "d3d: SelectVertexShaderDirect at address %u (only 0 is handled)", address);
    if (!vaf) {
        pon_log_once("d3d-vaf-null", "d3d: SelectVertexShaderDirect without an attribute format");
        return;
    }
    memcpy(g_d3d.attr, gptr(vaf), sizeof g_d3d.attr);
}

void w2c_pon_D3DDevice_SetVertexData4f(struct w2c_pon* ctx, u32 reg, f32 a, f32 b, f32 c, f32 d) {
    (void)ctx;
    if (reg >= 16) {
        pon_log_once("d3d-vdata", "d3d: SetVertexData4f(%d): immediate mode is not implemented", (int)reg);
        return;
    }
    g_d3d.vdata[reg][0] = a;
    g_d3d.vdata[reg][1] = b;
    g_d3d.vdata[reg][2] = c;
    g_d3d.vdata[reg][3] = d;
}

// A D3DCOLOR (0xAARRGGBB) as r, g, b, a.
void w2c_pon_D3DDevice_SetVertexDataColor(struct w2c_pon* ctx, u32 reg, u32 color) {
    (void)ctx;
    if (reg >= 16) {
        pon_log_once("d3d-vdatac", "d3d: SetVertexDataColor(%d): immediate mode is not implemented", (int)reg);
        return;
    }
    g_d3d.vdata[reg][0] = ((color >> 16) & 0xFF) / 255.0f;
    g_d3d.vdata[reg][1] = ((color >> 8) & 0xFF) / 255.0f;
    g_d3d.vdata[reg][2] = (color & 0xFF) / 255.0f;
    g_d3d.vdata[reg][3] = (color >> 24) / 255.0f;
}

// ---- pixel shaders ------------------------------------------------------------------------------
// CreatePixelShader (0x0021D320): a 0xFC-byte block {refcount 1, D3D-owned 1, pointer to
// the definition, the 0xF0-byte D3DPIXELSHADERDEF copied}; the handle is its address.
u32 w2c_pon_D3DDevice_CreatePixelShader(struct w2c_pon* ctx, u32 def, u32 handle_out) {
    (void)ctx;
    u32 ps = pon_heap_alloc(0xFC, 16);
    if (!ps) return 0x8007000E;   // E_OUTOFMEMORY
    wr32(ps + 0, 1);
    wr32(ps + 4, 1);
    wr32(ps + 8, ps + 0xC);
    memcpy(gptr(ps + 0xC), gptr(def), 0xF0);
    if (handle_out) wr32(handle_out, ps);
    return 0;
}

void w2c_pon_D3DDevice_SetPixelShader(struct w2c_pon* ctx, u32 handle) {
    (void)ctx;
    g_d3d.ps = handle;
    d3d_ps_set(handle);
}

// Constants c0..c7 as floats (the XDK packs them into the PSCONSTANT0/1 colour states
// through the shader's PSC0Mapping/PSC1Mapping; the floats are kept, the colours too).
void w2c_pon_D3DDevice_SetPixelShaderConstant(struct w2c_pon* ctx, u32 reg, u32 data, u32 count) {
    (void)ctx;
    for (u32 i = 0; i < count; i++) {
        u32 r = reg + i;
        if (r >= 8) {
            pon_log_once("d3d-psc-range", "d3d: pixel shader constant %u out of range", r);
            return;
        }
        u32 packed = 0;
        for (int k = 0; k < 4; k++) g_d3d.psc[r][k] = rdf32(data + 16 * i + 4 * k);
        d3d_ps_constant(r, g_d3d.psc[r]);
        for (int k = 0; k < 4; k++) {
            float v = g_d3d.psc[r][k];
            float c = v < 0 ? 0 : v > 1 ? 1 : v;
            u32 b = (u32)(c * 255.0f + 0.5f);
            packed |= b << (k == 3 ? 24 : 16 - 8 * k);   // ARGB
        }
        g_d3d.rs[XRS_PSCONSTANT0_0 + r] = packed;
    }
}

// ---- viewport, clip planes, render targets ------------------------------------------------------------
// D3DVIEWPORT8 {X, Y, Width, Height, MinZ, MaxZ}.
void w2c_pon_D3DDevice_SetViewport(struct w2c_pon* ctx, u32 vp) {
    (void)ctx;
    if (!vp) return;
    g_d3d.vp.x = rd32(vp + 0);
    g_d3d.vp.y = rd32(vp + 4);
    g_d3d.vp.w = rd32(vp + 8);
    g_d3d.vp.h = rd32(vp + 12);
    g_d3d.vp.minz = rdf32(vp + 16);
    g_d3d.vp.maxz = rdf32(vp + 20);
}

// Clip planes in depth-buffer units (the game: its depth ranges' slices of 0..16777215).
void w2c_pon_D3DDevice_SetDepthClipPlanes(struct w2c_pon* ctx, f32 nearz, f32 farz, u32 flags) {
    (void)ctx;
    (void)flags;
    g_d3d.clip_near = nearz;
    g_d3d.clip_far = farz;
}

// A NULL colour surface keeps the current one; a NULL depth surface means none.
void w2c_pon_D3DDevice_SetRenderTarget(struct w2c_pon* ctx, u32 rt, u32 ds) {
    (void)ctx;
    if (rt) g_d3d.rt = rt;
    g_d3d.ds = ds;
    d3d_targets_invalidate();
}
