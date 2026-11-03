// d3d_internal.h - the Xbox Direct3D 8 (XDK 5849) device on OpenGL 4.1 core: shared
// state of port/host/d3d/*.c.
//
// The game uses D3D only through function calls (the NotInline entry points; no push
// buffer, no raw NV2A writes). Resources live in guest memory with their Xbox layout
// (D3DResource: Common, Data, Lock; pixel containers add Format and Size; surfaces a
// Parent): the game builds many itself (XGSetTextureHeader, D3DResource_Register of
// level data) and reads their fields. Data is a GPU (physical) address; the CPU view
// is Data | 0x80000000 (contiguous memory, docs/PORTING.md).
//
// GL objects mirror guest memory: textures by (address, Format, Size) and checked for
// CPU writes by hashing their memory once per frame; render targets (surfaces) are GL
// textures attached to FBOs, keyed by address and size, and win over memory when the
// same memory is bound as a texture (post effects, the back buffer copy). Every render
// target FBO has GL row 0 = the surface's memory row 0 (the top of the D3D screen); the
// window gets the frame buffer in one flipped blit at present time.
//
// Threads: only one guest thread runs at a time (guest lock), but D3D calls come from
// the main thread and from the loading-screen thread. g_d3d_lock serialises all GL use
// and the context is made current on the calling thread when it changes.
#pragma once
#include "os/gl.h"   // OpenGL 4.1 core on macOS, Linux and Windows
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>

#include "chupathingy/xbox_texels.h"
#include "platform.h"
#include "runtime.h"
#include "threads.h"

#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#endif

// ---- Xbox D3D resources (XDK 5849) -------------------------------------------------------
#define XB_COMMON_REFCOUNT_MASK 0x0000FFFFu
#define XB_COMMON_TYPE_MASK 0x00070000u
#define XB_TYPE_VERTEXBUFFER 0x00000000u
#define XB_TYPE_INDEXBUFFER 0x00010000u
#define XB_TYPE_PUSHBUFFER 0x00020000u
#define XB_TYPE_PALETTE 0x00030000u
#define XB_TYPE_TEXTURE 0x00040000u
#define XB_TYPE_SURFACE 0x00050000u
#define XB_TYPE_FIXUP 0x00060000u
#define XB_COMMON_INTREFCOUNT_MASK 0x00780000u
#define XB_COMMON_D3DCREATED 0x01000000u

// Guest offsets of a resource header.
#define XB_RES_COMMON 0x00
#define XB_RES_DATA 0x04
#define XB_RES_LOCK 0x08
#define XB_RES_FORMAT 0x0C
#define XB_RES_SIZE 0x10
#define XB_RES_PARENT 0x14

// The CPU address of a resource's Data (a GPU address after D3DResource_Register).
static inline u32 xb_cpu(u32 data) { return data | 0x80000000u; }
static inline u32 xb_gpu(u32 addr) { return addr & 0x0FFFFFFFu; }

// Render states (D3DRS_*, the 5849 numbering the game passes; D3D__RenderState at
// guest 0x0022BBC0, one dword per state).
enum {
    XRS_PSALPHAINPUTS0 = 0x00,
    XRS_PSFINALCOMBINERINPUTSABCD = 0x08,
    XRS_PSFINALCOMBINERINPUTSEFG = 0x09,
    XRS_PSCONSTANT0_0 = 0x0A,
    XRS_PSCONSTANT1_0 = 0x12,
    XRS_PSALPHAOUTPUTS0 = 0x1A,
    XRS_PSRGBINPUTS0 = 0x22,
    XRS_PSCOMPAREMODE = 0x2A,
    XRS_PSFINALCOMBINERCONSTANT0 = 0x2B,
    XRS_PSFINALCOMBINERCONSTANT1 = 0x2C,
    XRS_PSRGBOUTPUTS0 = 0x2D,
    XRS_PSCOMBINERCOUNT = 0x35,
    XRS_PSDOTMAPPING = 0x37,
    XRS_PSINPUTTEXTURE = 0x38,
    XRS_ZFUNC = 0x39,
    XRS_ALPHAFUNC = 0x3A,
    XRS_ALPHABLENDENABLE = 0x3B,
    XRS_ALPHATESTENABLE = 0x3C,
    XRS_ALPHAREF = 0x3D,
    XRS_SRCBLEND = 0x3E,
    XRS_DESTBLEND = 0x3F,
    XRS_ZWRITEENABLE = 0x40,
    XRS_DITHERENABLE = 0x41,
    XRS_SHADEMODE = 0x42,
    XRS_COLORWRITEENABLE = 0x43,
    XRS_STENCILZFAIL = 0x44,
    XRS_STENCILPASS = 0x45,
    XRS_STENCILFUNC = 0x46,
    XRS_STENCILREF = 0x47,
    XRS_STENCILMASK = 0x48,
    XRS_STENCILWRITEMASK = 0x49,
    XRS_BLENDOP = 0x4A,
    XRS_BLENDCOLOR = 0x4B,
    XRS_SWATHWIDTH = 0x4C,
    XRS_POLYGONOFFSETZSLOPESCALE = 0x4D,
    XRS_POLYGONOFFSETZOFFSET = 0x4E,
    XRS_POINTOFFSETENABLE = 0x4F,
    XRS_WIREFRAMEOFFSETENABLE = 0x50,
    XRS_SOLIDOFFSETENABLE = 0x51,
    XRS_DEPTHCLIPCONTROL = 0x52,
    XRS_STIPPLEENABLE = 0x53,
    XRS_FOGENABLE = 0x5C,
    XRS_FOGTABLEMODE = 0x5D,
    XRS_FOGSTART = 0x5E,
    XRS_FOGEND = 0x5F,
    XRS_FOGDENSITY = 0x60,
    XRS_RANGEFOGENABLE = 0x61,
    XRS_WRAP0 = 0x62,
    XRS_LIGHTING = 0x66,
    XRS_SPECULARENABLE = 0x67,
    XRS_POINTSIZE = 0x74,
    XRS_POINTSPRITEENABLE = 0x76,
    XRS_PRESENTATIONINTERVAL = 0x7F,
    XRS_PSTEXTUREMODES = 0x88,
    XRS_VERTEXBLEND = 0x89,
    XRS_FOGCOLOR = 0x8A,
    XRS_FILLMODE = 0x8B,
    XRS_BACKFILLMODE = 0x8C,
    XRS_TWOSIDEDLIGHTING = 0x8D,
    XRS_NORMALIZENORMALS = 0x8E,
    XRS_ZENABLE = 0x8F,
    XRS_STENCILENABLE = 0x90,
    XRS_STENCILFAIL = 0x91,
    XRS_FRONTFACE = 0x92,
    XRS_CULLMODE = 0x93,
    XRS_TEXTUREFACTOR = 0x94,
    XRS_ZBIAS = 0x95,
    XRS_LOGICOP = 0x96,
    XRS_EDGEANTIALIAS = 0x97,
    XRS_MULTISAMPLEANTIALIAS = 0x98,
    XRS_MULTISAMPLEMASK = 0x99,
    XRS_MULTISAMPLEMODE = 0x9A,
    XRS_MULTISAMPLERENDERTARGETMODE = 0x9B,
    XRS_SHADOWFUNC = 0x9C,
    XRS_LINEWIDTH = 0x9D,
    XRS_SAMPLEALPHA = 0x9E,
    XRS_DXT1NOISEENABLE = 0x9F,
    XRS_YUVENABLE = 0xA0,
    XRS_OCCLUSIONCULLENABLE = 0xA1,
    XRS_STENCILCULLENABLE = 0xA2,
    XRS_ROPZCMPALWAYSREAD = 0xA3,
    XRS_ROPZREAD = 0xA4,
    XRS_DONOTCULLUNCOMPRESSED = 0xA5,
    XRS_MAX = 0xA6,
};
#define XB_RENDERSTATE_ADDR 0x0022BBC0u   // D3D__RenderState (the game reads FILLMODE there)

// Texture stage states (D3DTSS_*, 5849).
enum {
    XTSS_ADDRESSU = 0,
    XTSS_ADDRESSV = 1,
    XTSS_ADDRESSW = 2,
    XTSS_MAGFILTER = 3,
    XTSS_MINFILTER = 4,
    XTSS_MIPFILTER = 5,
    XTSS_MIPMAPLODBIAS = 6,
    XTSS_MAXMIPLEVEL = 7,
    XTSS_MAXANISOTROPY = 8,
    XTSS_COLORKEYOP = 9,
    XTSS_COLORSIGN = 10,
    XTSS_ALPHAKILL = 11,
    XTSS_COLOROP = 12,
    XTSS_COLORARG0 = 13,
    XTSS_COLORARG1 = 14,
    XTSS_COLORARG2 = 15,
    XTSS_ALPHAOP = 16,
    XTSS_ALPHAARG0 = 17,
    XTSS_ALPHAARG1 = 18,
    XTSS_ALPHAARG2 = 19,
    XTSS_RESULTARG = 20,
    XTSS_TEXTURETRANSFORMFLAGS = 21,
    XTSS_BORDERCOLOR = 29,
    XTSS_MAX = 32,
};

// D3DVSDT_* vertex data types.
enum {
    XVSDT_FLOAT1 = 0x12,
    XVSDT_FLOAT2 = 0x22,
    XVSDT_FLOAT3 = 0x32,
    XVSDT_FLOAT4 = 0x42,
    XVSDT_D3DCOLOR = 0x40,
    XVSDT_SHORT1 = 0x15,
    XVSDT_SHORT2 = 0x25,
    XVSDT_SHORT3 = 0x35,
    XVSDT_SHORT4 = 0x45,
    XVSDT_NORMSHORT1 = 0x11,
    XVSDT_NORMSHORT2 = 0x21,
    XVSDT_NORMSHORT3 = 0x31,
    XVSDT_NORMSHORT4 = 0x41,
    XVSDT_NORMPACKED3 = 0x16,
    XVSDT_PBYTE1 = 0x14,
    XVSDT_PBYTE2 = 0x24,
    XVSDT_PBYTE3 = 0x34,
    XVSDT_PBYTE4 = 0x44,
    XVSDT_FLOAT2H = 0x72,
    XVSDT_NONE = 0x02,
};

// D3DVERTEXATTRIBUTEFORMAT's element (SelectVertexShaderDirect), 16 per format.
typedef struct {
    u32 stream, offset, type;
    u8 tess_type, tess_source, pad[2];
} XbAttr;
_Static_assert(sizeof(XbAttr) == 16, "D3DVERTEXSHADERINPUT");

// ---- device state ------------------------------------------------------------------------
typedef struct {
    u32 x, y, w, h;
    float minz, maxz;
} XbViewport;

typedef struct {
    bool created;
    u32 rs[XRS_MAX];
    u32 tss[4][XTSS_MAX];
    u32 tex[4];   // guest addresses of the bound resources (0: none)
    struct {
        u32 vb, stride;
    } stream[16];
    float vsc[192][4];   // vertex shader constants (NV2A slots: D3D c-96 = 0)
    float psc[8][4];     // pixel shader constants c0..c7 (floats as given)
    u32 ps;              // pixel shader handle (guest D3DPixelShader) or 0
    u32 vs_program;      // guest address of the program LoadVertexShaderProgram got
    u32 vs_load_addr;
    XbAttr attr[16];     // the format SelectVertexShaderDirect got
    float vdata[16][4];  // SetVertexData4f / SetVertexDataColor
    XbViewport vp;
    float clip_near, clip_far;
    u32 rt, ds;          // the render target / depth stencil surfaces (guest addresses)
    u32 shader_constant_mode;
    // present parameters (Direct3D_CreateDevice)
    u32 pp_buffers[3], pp_depth, pp_refresh, pp_flags;
    u32 vblank_cb, swap_cb;
    u32 swap_count;
    u64 frame;           // swaps finished
    u32 fence;
    u32 tiles[8][6];
    u16 gamma[3][256];
    bool gamma_identity;
} D3DState;

extern D3DState g_d3d;
extern pthread_mutex_t g_d3d_lock;

// Every entry point that touches GL: takes the renderer lock and makes the context
// current on this thread if another thread used it last.
void d3d_enter(void);
void d3d_leave(void);
#define D3D_ENTER() d3d_enter()
#define D3D_LEAVE() d3d_leave()

// The render scale (settings.ini render_scale, PON_RENDER_SCALE): every render target's GL
// texture is g_d3d_scale times the surface's size; GL viewports, scissors and clear
// rectangles are scaled with it. The shaders and the game keep the guest sizes (the
// vertex programs write guest pixels, textures are sampled with normalized coordinates),
// and guest memory always holds guest-size pictures (read-backs are box-filtered,
// uploads into targets replicate pixels). Set once, at the first GL use.
extern u32 g_d3d_scale;

// Texture unit for uploads and helper passes (the shaders use units 0-3).
#define D3D_SCRATCH_UNIT GL_TEXTURE7
void d3d_target_drawn(void);

// Lazily creates GL objects (first use after the device exists).
void d3d_gl_init(void);
void d3d_log_gl_errors(const char* where);

// ---- render targets (d3d_texture.c) -------------------------------------------------------------
typedef struct RtEntry {
    u32 gpu;           // physical address of the surface memory
    u32 width, height;
    u32 sw, sh;        // the GL texture's size: width, height x the render scale
    u32 format;        // D3DFORMAT of the surface
    u32 pitch;
    bool depth, linear;
    GLuint tex;        // GL_RGBA8 or GL_DEPTH24_STENCIL8
    u64 last_used;     // frame
    bool rendered;     // drawn into or cleared since it was made
} RtEntry;

RtEntry* d3d_rt_for_surface(u32 surface);
RtEntry* d3d_rt_find(u32 gpu, u32 width, u32 height, bool depth);
// Binds the FBO of the current render target (+ depth); returns its size.
bool d3d_bind_target(u32* w, u32* h);
void d3d_targets_invalidate(void);
// The GL texture of a guest surface (frame/back buffer) for presenting / dumping.
GLuint d3d_surface_texture(u32 surface, u32* w, u32* h);

// ---- textures (d3d_texture.c) --------------------------------------------------------------------
typedef struct {
    GLuint tex;
    GLenum target;         // GL_TEXTURE_2D or GL_TEXTURE_CUBE_MAP
    u32 width, height;
    bool linear;           // texel coordinates
    bool signed_fmt;
    u32 format;            // D3DFORMAT
    u32 levels;
} BoundTexture;
// Resolves stage `stage`'s texture (uploading or taking a render target), binds it to
// texture unit `stage` with the stage's sampler state. false: no texture (unit 0 white).
bool d3d_bind_texture(int stage, BoundTexture* out);
void d3d_texture_frame_end(void);
void d3d_texture_stats(char* buf, size_t n);

// ---- programs (d3d_program.c) ----------------------------------------------------------------
// Binds the GL program for the current vertex program / pixel shader and sets its
// uniforms; false: nothing can be drawn with this state (logged once).
bool d3d_program_bind(const BoundTexture tex[4], const bool tex_ok[4], u32 rt_w, u32 rt_h);

// ---- draws (d3d_draw.c) -------------------------------------------------------------------------------
void d3d_draw_init(void);
void d3d_apply_state(u32 rt_w, u32 rt_h);

// ---- present (d3d_device.c) ---------------------------------------------------------------------
void d3d_present(u32 front_surface);

// Simple helpers.
static inline float u2f(u32 v) {
    float f;
    memcpy(&f, &v, 4);
    return f;
}
static inline u32 f2u(float f) {
    u32 v;
    memcpy(&v, &f, 4);
    return v;
}
u64 d3d_hash(const void* p, size_t n);
