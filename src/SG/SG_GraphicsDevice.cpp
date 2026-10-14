// SG_GraphicsDevice.cpp - the platform-independent graphics device and the GPU
// memory bookkeeping (Z:\M3\Code\SG\SG_GraphicsDevice.cpp, 0x00160213-0x00160880).
//
// Bounds: the __FILE__ is used by sgGraphicsDevice::Create (0x00160548, `new` of
// the 0x2CC-byte Xbox device at line 0xBF). The file's .rdata runs from "GPU:
// Unknown" (0x002AD468) over the TraceDiagnostics texts and the __FILE__ to the
// 16777215.0 constant and the sgGraphicsDevice vftable (0x002AD634); its .bss is
// 0x003282C0-0x003282DB and its .data the region size table 0x002E1420 (before
// the type descriptor 0x002E146C). SG_GraphicsDevice_Xbox.cpp starts at
// 0x00160881 (its .bss 0x0032C548.. is used from there on). Names are
// descriptive except TraceDiagnostics; see SG_GraphicsDevice.h and
// docs/findings/SG_GraphicsDevice.md.
#include "SG/SG_GraphicsDevice.h"

#include "SG/Shaders/SG_ShaderUtility.h"
#include "unknown/RimTrace.h"

#define SG_GRAPHICSDEVICE_FILE "Z:\\M3\\Code\\SG\\SG_GraphicsDevice.cpp"   // __FILE__ of the original

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// ---- externals ---------------------------------------------------------------------------
// MSVC's `eh vector constructor iterator` (stdcall: array, element size, count, constructor).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);

// The folded empty function (0x00023ECD), here with sgGpu_Marker's arguments.
void sgEmpty_00023ECD(int id, const char* text);
PON_REF(0x00023ECD, &sgEmpty_00023ECD);

// ---- data ----------------------------------------------------------------------------------
PON_RDATA(0x002AD458) extern const u32 g_sgQuadVertexFormat = 0x61;
PON_RDATA(0x002AD45C) extern const u32 g_sgClearAll = 7;
PON_RDATA(0x002AD460) extern const u32 g_sgClearDepthStencil = 6;
PON_RDATA(0x002AD464) extern const u32 g_sgQuadVertexStride = 0x18;
PON_RDATA(0x002AD468) extern const char g_gpuUnknownLabel[] = "GPU: Unknown";

// Sizes of the video heap's regions (index = category; 1-4 are 720x512x4 bytes).
PON_DATA(0x002E1420) u32 g_gpuRegionSizes[18] = {
    0,       0x168000, 0x168000, 0x168000, 0x168000, 0x80000, 0x80000, 0x20000, 0x60000,
    0x18000, 0,        0,        0,        0,        0,       0,       0,       0,
};

PON_DATA(0x003282C0) u8 sgGraphicsDevice::s_traceDiagnostics;
PON_DATA(0x003282C4) const char* g_gpuLabel;
PON_DATA(0x003282C8) int g_gpuLabelLine;
PON_DATA(0x003282CC) u32 g_gpuHeapBase;
PON_DATA(0x003282D0) u32 g_gpuHeapSize;
PON_DATA(0x003282D4) int g_gpuCategory;
PON_DATA(0x003282D8) sgGraphicsDevice* sgGraphicsDevice::s_instance;

// ---- test fixtures ---------------------------------------------------------------------------
// "dev": `this` (0x4F000100) has the Xbox device's vftable, so virtual calls
// reach the original slots (stubbed).
// PON_FIXTURE dev: poke=0x4F000100:0x002AD89C
// "ranges": the five depth ranges of `this` (near, far, allocation, clip near,
// clip far) and the depth scale, as floats that do not sum exactly.
// PON_FIXTURE ranges: use=dev poke=0x4F000104:float poke=0x4F000108:float poke=0x4F00010C:float
// PON_FIXTURE ranges: poke=0x4F000118:float poke=0x4F00011C:float poke=0x4F000120:float
// PON_FIXTURE ranges: poke=0x4F00012C:float poke=0x4F000130:float poke=0x4F000134:float
// PON_FIXTURE ranges: poke=0x4F000140:float poke=0x4F000144:float poke=0x4F000148:float
// PON_FIXTURE ranges: poke=0x4F000154:float poke=0x4F000158:float poke=0x4F00015C:float
// PON_FIXTURE ranges: poke=0x4F000110:float poke=0x4F000114:float poke=0x4F000124:float poke=0x4F000128:float
// PON_FIXTURE ranges: poke=0x4F00016C:{0x4B7FFFFF|0x3F800000|0x477FFF00}
// "quad": the corner points a (0x40000100) and b (0x40100100) of DrawQuad,
// inside or touching the full-screen limits (0.001 / 0.999), and the device
// pointer (0x4D000000, Xbox vftable) for DrawFullScreenTriangle.
// PON_FIXTURE quad: poke=0x40000100:{0|0x3A83126F|0x3A83126E|0x3F000000|0xBF800000|0x7FC00000}
// PON_FIXTURE quad: poke=0x40000104:{0|0x3A83126F|0x3D000000|0x3A800000}
// PON_FIXTURE quad: poke=0x40100100:{0x3F800000|0x3F7FBE77|0x3F7FBE76|0x3F400000}
// PON_FIXTURE quad: poke=0x40100104:{0x3F800000|0x3F7FBE77|0x40000000|0x3F7FBE76}
// PON_FIXTURE quad: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C

// ==== depth ranges ================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00160213) sgDepthRange* __thiscall sgDepthRange_Construct(sgDepthRange* self) {
    self->m_near = 0.0f;
    self->m_far = 0.0f;
    self->m_allocation = 0.0f;
    self->m_clipNear = 0.0f;
    self->m_clipFar = 0.0f;
    return self;
}

// ==== GPU memory bookkeeping =======================================================================

// PON_TEST: args=ptr,int ret=void
PON_FUNC(0x00160231) void sgGpu_SetLabel(const char* label, int line) {
    g_gpuLabel = label;
    g_gpuLabelLine = line;
}

// PON_TEST: ret=void
PON_FUNC(0x00160244) void sgGpu_ResetLabel() {
    g_gpuLabelLine = 0;
    g_gpuLabel = g_gpuUnknownLabel;
}

// PON_TEST: ret=ptr poke=0x003282C4:{0|0x40000000}
PON_FUNC(0x00160256) const char* sgGpu_GetLabel() {
    return g_gpuLabel;
}

// PON_TEST: args=int ret=void
PON_FUNC(0x0016025C) void sgGpu_SetCategory(int category) {
    g_gpuCategory = category;
}

// PON_TEST: ret=int poke=0x003282D4:{0|1|3}
PON_FUNC(0x00160266) int sgGpu_GetCategory() {
    return g_gpuCategory;
}

// PON_TEST: args=int,int ret=void
PON_FUNC(0x0016026C) void sgGpu_SetHeap(u32 base, u32 size) {
    g_gpuHeapBase = base;
    g_gpuHeapSize = size;
}

// PON_TEST: ret=int poke=0x003282CC:{0|0x83000000} poke=0x003282D0:{0|0x7A4000}
PON_FUNC(0x0016027F) u32 sgGpu_GetHeapEnd() {
    return g_gpuHeapBase + g_gpuHeapSize;
}

// The offset of region `region` in the heap: the sum of the sizes before it.
// PON_TEST: args={-1|0|1|2|5|9|12|18} ret=int
PON_FUNC(0x0016028D) u32 sgGpu_GetRegionOffset(int region) {
    u32 offset = 0;
    for (int i = 0; i < region; i++)
        offset += g_gpuRegionSizes[i];
    return offset;
}

// The address of a region (0 without a heap or for region 0); the category is
// used up by it.
// PON_TEST: args={0|1|3|12} ret=int poke=0x003282CC:{0|0x83000000|0x83000000} poke=0x003282D4:{0|2}
// PON_TEST: execute=0x0016028D
PON_FUNC(0x001602A6) u32 sgGpu_TakeRegionAddress(int region) {
    u32 address = 0;
    if (g_gpuHeapBase != 0 && region != 0)
        address = sgGpu_GetRegionOffset(region) + g_gpuHeapBase;
    g_gpuCategory = 0;
    return address;
}

// ==== sgGraphicsDevice ==============================================================================

// PON_TEST: conv=thiscall ret=void poke=0x003282D8:{0|0x4F000100}
PON_FUNC(0x001602CC) sgGraphicsDevice::~sgGraphicsDevice() {
    s_instance = NULL;
}

// Slot 57. Runs TraceDiagnostics (slot 63) once when it has been asked for.
// PON_TEST: conv=thiscall ret=void use=dev poke=0x003282C0:{0|1|0x80}
PON_FUNC(0x001602DA) void sgGraphicsDevice::BeginScene() {
    m_inScene = 1;
    if (s_traceDiagnostics)
        TraceDiagnostics();
}

// Slot 58.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001602F0) void sgGraphicsDevice::EndScene() {
    m_inScene = 0;
}

// PON_TEST: conv=thiscall args={0|1|4},float,float,float ret=void
PON_FUNC(0x001602F5) void sgGraphicsDevice::SetDepthRangeParams(int index, f32 allocation, f32 nearZ, f32 farZ) {
    sgDepthRange* range = &m_depthRanges[index];
    range->m_near = nearZ;
    range->m_far = farZ;
    range->m_allocation = allocation;
}

// Maps range `index` into its slice of the depth buffer: z' = z * scale +
// offset, with scale = (allocation / total) * (depth scale / far) and offset =
// (allocations before it) * depth scale - scale * near.
// PON_TEST: conv=thiscall args={0|1|2|4|-1},ptr,ptr ret=void seeds=256 use=ranges
PON_FUNC(0x00160323) void sgGraphicsDevice::GetDepthRangeTransform(int index, f32* scale, f32* offset) {
    sgDepthRange* range = &m_depthRanges[index];
    f32 nearZ = range->m_near;
    f32 farZ = range->m_far;
    f32 allocation = range->m_allocation;
    f32 total = 0.0f;
    for (int i = 0; i < 5; i++)
        total = m_depthRanges[i].m_allocation + total;
    f32 depthScale = m_depthScale;
    f32 start = 0.0f;
    for (int i = 0; i < index; i++)
        start = m_depthRanges[i].m_allocation + start;
    f32 s = allocation / total * (depthScale / farZ);
    *scale = s;
    *offset = start * depthScale - s * nearZ;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x001603A7) void sgGraphicsDevice::GetClipRange(f32* nearZ, f32* farZ) {
    *nearZ = m_near;
    *farZ = m_far;
}

// Slot 63: prints the depth ranges ("Total depth range allocation" is always 0:
// nothing is summed in the original).
// PON_TEST: conv=thiscall ret=void seeds=64 use=ranges
PON_FUNC(0x001603BC) void sgGraphicsDevice::TraceDiagnostics() {
    RimTrace("================================================================\n");
    RimTrace("sgGraphicsDevice::TraceDiagnostics() - Graphics Device Report\n\n");
    RimTrace("Device Depth Ranges\n");
    RimTrace("-------------------\n");
    f32 total = 0.0f;
    for (int i = 0; i < 5; i++) {
        sgDepthRange* range = &m_depthRanges[i];
        f32 nearZ = range->m_near;
        f32 farZ = range->m_far;
        f32 allocation = range->m_allocation;
        f32 depthScale = m_depthScale;
        RimTrace("Depth Range %d:     Near: %2.2f    Far %2.2f    Allocation: %2.2f\n", i, (f64)nearZ, (f64)farZ,
                 (f64)allocation);
        RimTrace("\t                  Device Range: %2.2f\n", (f64)(((x87)farZ - nearZ) * depthScale * allocation));
        RimTrace("                    Clip Range - Near: %2.2f, Far: %2.2f\n", (f64)range->m_clipNear,
                 (f64)range->m_clipFar);
    }
    RimTrace("\n\nTotal depth range allocation : %2.2f\n", (f64)total);
    s_traceDiagnostics = 0;
}

// Slot 45 (hypothesis: the texture filter of a stage; linear).
// PON_TEST: conv=thiscall args=int ret=int
PON_FUNC(0x00160494) int sgGraphicsDevice::GetTextureFilter(int stage) {
    return 1;
}

// Slot 46.
// PON_TEST: conv=thiscall args=int ret=float
PON_FUNC(0x0016049A) f32 sgGraphicsDevice::GetMipMapLodBias(int stage) {
    return 0.0f;
}

// Slot 15.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001604A3) u32 sgGraphicsDevice::GetColourWriteMask() {
    return 0xF;
}

// Slot 18.
// PON_TEST: conv=thiscall ret=float
PON_FUNC(0x001604A7) f32 sgGraphicsDevice::GetDepthBias() {
    return 0.0f;
}

// A tail jump to the folded empty function (identical bodies of several files
// were folded into this one; its callers pass (id, text)).
// PON_TEST: args=int,ptr ret=void
PON_FUNC(0x001604AE) void sgGpu_Marker(int id, const char* text) {
    sgEmpty_00023ECD(id, text);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001604B3) sgGraphicsDevice::sgGraphicsDevice() {
    VectorConstructorIterator_00011087(m_depthRanges, sizeof(sgDepthRange), 5, (void*)sgDepthRange_Construct);
    m_depthRange = 0;
    m_quadStride = 0;
    m_depthScale = 16777215.0f;
    m_near = 0.1f;
    m_far = 1000.0f;
    m_inScene = 0;
    m_79 = 1;
    s_instance = this;
}

// Creates the shader manager, the Xbox device (the global device), its two
// depth ranges (0: near 0-0.01, 1: 0.01-10000 with 99% of the depth buffer)
// and the shader utility.
// A failed allocation is not checked after the constructor: the depth ranges
// are then written at address 4 (the tests give address 0 a vftable so that both
// builds go on alike).
// PON_TEST: ret=void stub=0x00046D5B:{0x4C000000|0x4C000000|0} poke=0x4C000000:0x002AD89C poke=0x00000000:0x002AD89C
PON_FUNC(0x00160548) void sgGraphicsDevice::Create() {
    sgShaderManager::Create();
    s_instance = new (SG_GRAPHICSDEVICE_FILE, 0xBF) sgGraphicsDevice_Xbox;
    __asm__ volatile("" ::: "memory");   // MSVC keeps the null check; s_instance is read again
    s_instance->m_depthRanges[0].m_near = 0.0f;
    s_instance->m_depthRanges[0].m_far = 0.01f;
    s_instance->m_depthRanges[0].m_allocation = 0.01f;
    __asm__ volatile("" ::: "memory");
    s_instance->m_depthRanges[1].m_near = 0.01f;
    s_instance->m_depthRanges[1].m_far = 10000.0f;
    s_instance->m_depthRanges[1].m_allocation = 0.99f;
    s_instance->SetDepthRange(0);
    s_instance->SetDepthRange(1);
    sgShaderUtility::Create();
}

// A triangle twice the size of the rectangle a-b (so it covers it), with the
// texture coordinates extended alike: DrawQuad's full-screen case.
// PON_TEST: conv=cdecl args=0x40000100,0x40100100,ptr,float,float,float,float ret=void seeds=128
// PON_TEST: use=quad deref=0x00161E8A:1:72
PON_FUNC(0x001605FD) void sgGraphicsDevice::DrawFullScreenTriangle(const f32* a, const f32* b, const ColourF* colour,
                                                                    f32 u0, f32 v0, f32 u1, f32 v1) {
    u32 c = colour->PackARGB();
    sgGraphicsDevice* device = s_instance;
    sgQuadVertex verts[3];
    verts[0].x = a[0];
    verts[0].y = a[1];
    verts[0].z = 0.1f;
    verts[0].colour = c;
    verts[0].u = u0;
    verts[0].v = v0;
    verts[1].x = (b[0] - a[0]) + b[0];
    verts[1].y = a[1];
    verts[1].z = 0.1f;
    verts[1].colour = c;
    verts[1].u = (u1 - u0) + u1;
    verts[1].v = v0;
    verts[2].x = a[0];
    verts[2].y = (b[1] - a[1]) + b[1];
    verts[2].z = 0.1f;
    verts[2].colour = c;
    verts[2].u = u0;
    verts[2].v = (v1 - v0) + v1;
    device->SetDepthRange(0);
    device->DrawPrimitiveUP(1, verts, 3, 0);
    device->SetDepthRange(1);
}

// A screen-space rectangle from a to b (0..1) as a strip, in depth range 0; a
// rectangle covering the whole screen is drawn as one big triangle instead.
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,ptr,float,float,float,float ret=void seeds=256
// PON_TEST: use=quad use=dev deref=0x00161E8A:1:96 poke=0x4F00017C:{0|0x18}
PON_FUNC(0x001606F6) void sgGraphicsDevice::DrawQuad(const f32* a, const f32* b, const ColourF* colour, f32 u0, f32 v0,
                                                      f32 u1, f32 v1) {
    if (a[0] <= 0.001f && a[1] <= 0.001f && b[0] >= 0.999f && b[1] >= 0.999f) {
        DrawFullScreenTriangle(a, b, colour, u0, v0, u1, v1);
        return;
    }
    u32 c = colour->PackARGB();
    sgQuadVertex verts[4];
    verts[0].x = a[0];
    verts[0].y = a[1];
    verts[0].z = 0.1f;
    verts[0].colour = c;
    verts[0].u = u0;
    verts[0].v = v0;
    verts[1].x = b[0];
    verts[1].y = a[1];
    verts[1].z = 0.1f;
    verts[1].colour = c;
    verts[1].u = u1;
    verts[1].v = v0;
    verts[2].x = a[0];
    verts[2].y = b[1];
    verts[2].z = 0.1f;
    verts[2].colour = c;
    verts[2].u = u0;
    verts[2].v = v1;
    verts[3].x = b[0];
    verts[3].y = b[1];
    verts[3].z = 0.1f;
    verts[3].colour = c;
    verts[3].u = u1;
    verts[3].v = v1;
    SetDepthRange(0);
    DrawPrimitiveUP(2, verts, 4, m_quadStride);
    SetDepthRange(1);
}

// Slot 53: makes range `index` current (the Xbox device then programs it).
// PON_TEST: conv=thiscall args={0|1|4} ret=void use=ranges
PON_FUNC(0x00160861) void sgGraphicsDevice::SetDepthRange(int index) {
    m_depthRange = index;
    m_near = m_depthRanges[index].m_near;
    m_far = m_depthRanges[index].m_far;
}
