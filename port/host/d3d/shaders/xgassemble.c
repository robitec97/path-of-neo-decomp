// xgassemble.c - XGAssembleShader (XGRAPHICS, XDK 5849) for the port.
//
// The retail game never assembles a shader (docs/findings/port_d3d_shaders.md,
// "XGAssembleShader"): its only caller, sgShaderManager_Xbox::LoadShaderFile
// (0x00172F80, src/SG/Shaders/SG_ShaderManager_Xbox.cpp), assembles .vsh/.psh
// sources only when sgShaderManager_Xbox::s_assembleSources (0x00367890, .bss) is
// set, and no code writes that byte; the sources are not on the disc either, so
// even with the flag set File_GetSize would return 0 before the call. The XBE
// holds no shader source text. The game loads the precompiled .xvu/.xpu instead.
//
// So this is the failure path the caller already handles: E_FAIL with the output
// buffers cleared ("Failed to compile %s" trace, NULL shader).
#include "runtime.h"

u32 w2c_pon_XGAssembleShader(struct w2c_pon* ctx, u32 source_name, u32 src_data, u32 src_len, u32 flags,
                             u32 pp_constants, u32 pp_compiled, u32 pp_errors, u32 pp_listing, u32 resolver,
                             u32 resolver_data, u32 p_shader_type) {
    (void)ctx;
    (void)src_data;
    (void)resolver;
    (void)resolver_data;
    pon_log_once("XGAssembleShader",
                 "XGAssembleShader(%s, %u bytes, flags 0x%X): the port has no shader assembler (the retail game "
                 "loads .xvu/.xpu); E_FAIL",
                 source_name ? gstr(source_name) : "(null)", src_len, flags);
    if (pp_constants) wr32(pp_constants, 0);
    if (pp_compiled) wr32(pp_compiled, 0);
    if (pp_errors) wr32(pp_errors, 0);
    if (pp_listing) wr32(pp_listing, 0);
    if (p_shader_type) wr32(p_shader_type, 0);
    return 0x80004005u;   // E_FAIL
}
