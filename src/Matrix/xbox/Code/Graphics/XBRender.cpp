// XBRender.cpp - Xbox render start-up and the platform callbacks it installs
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\XBRender.cpp, 0x00177D71-0x0017811A).
//
// Bounds: the __FILE__ is used by XBRender_Init (0x00177EEF, `new` at line
// 0x1B5), the file's last function (XBTextureManager.cpp follows at
// 0x0017811B). The eleven functions before it (from 0x00177D71) are only used
// through the pointers XBRender_Init stores into the platform interface, or by
// each other; the function before them (0x00177D10) belongs to the buffer
// allocator. Its .bss is 0x00374E08-0x00374E67 (critical section, display,
// frame timer). Function names are descriptive; see docs/findings/XBRender.md.
#include <pon/pon.h>

#include <xbox/xboxkrnl.h>

#include "SG/Shaders/SG_ShaderDevice.h"

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();

static const char kFile[] = "Z:\\M3\\Code\\Matrix\\xbox\\Code\\Graphics\\XBRender.cpp";

// ---- externals ----------------------------------------------------------------------
// The game display (MG_Display.cpp): constructor 0x0015BAEA (mapped in
// config/symbols.d/XBRender.tsv), 0x2B060 bytes, vftable 0x002ACDBC.
class mgDisplayGame {
public:
    mgDisplayGame();
    virtual void vf00();
    virtual void vf01();       // 0x00157BCA
    virtual void vf02();
    virtual void vf03();       // 0x00159438
    u8 m_04[0x2B060 - 4];
};
PON_SIZE(mgDisplayGame, 0x2B060);

// The CPU time stamp counter (rdtsc), 64 bits.
u64 XB_ReadTimeStamp_00155A94();
PON_REF(0x00155A94, &XB_ReadTimeStamp_00155A94);

// XAPI GetLocalTime (WINAPI): SYSTEMTIME.
struct XBSystemTime {
    u16 year, month, dayOfWeek, day, hour, minute, second, milliseconds;
};
PON_SIZE(XBSystemTime, 16);
extern "C" void __stdcall GetLocalTime_0017C77C(XBSystemTime* time);
PON_REF(0x0017C77C, &GetLocalTime_0017C77C);

// The platform interface (a struct at 0x002EEC88 filled by several files; see
// docs/FINDINGS.md): the fields used here, by address.
extern u8 g_2EEC80;                                            // while set, 0x00177ED5 does nothing
PON_REF(0x002EEC80, &g_2EEC80);
extern f32 g_xbPlatformScale_002EF268;                        // set to 1.0
PON_REF(0x002EF268, &g_xbPlatformScale_002EF268);
extern f32 g_xbPlatformScale_002EF26C;                        // set to 1.0
PON_REF(0x002EF26C, &g_xbPlatformScale_002EF26C);
extern s32 g_xbScreenWidth_002EF24C;
PON_REF(0x002EF24C, &g_xbScreenWidth_002EF24C);
extern s32 g_xbScreenHeight_002EF250;
PON_REF(0x002EF250, &g_xbScreenHeight_002EF250);
extern s32 g_xbScreenBits_002EF254;
PON_REF(0x002EF254, &g_xbScreenBits_002EF254);
extern void (*g_xbPlatformInit_002EF424)(int arg);
PON_REF(0x002EF424, &g_xbPlatformInit_002EF424);
extern void (*g_xbPlatformFn_002EF434)(f32 a, f32 b, f32 c, f32 d, f32 e);
PON_REF(0x002EF434, &g_xbPlatformFn_002EF434);
extern void (*g_xbPlatformFn_002EF43C)(int a, f32 b, f32 c, f32 d, f32 e);
PON_REF(0x002EF43C, &g_xbPlatformFn_002EF43C);
extern void (*g_xbPlatformFn_002EF554)();
PON_REF(0x002EF554, &g_xbPlatformFn_002EF554);
extern void (*g_xbPlatformFn_002EF558)();
PON_REF(0x002EF558, &g_xbPlatformFn_002EF558);

// The fields XBRender_Init fills, and the functions of other files it stores.
#define XB_SLOT(addr) \
    extern void* g_xbPlatform_##addr; \
    PON_REF(addr, &g_xbPlatform_##addr);
#define XB_FN(addr) \
    void XBPlatformFn_##addr(); \
    PON_REF(addr, &XBPlatformFn_##addr);
XB_SLOT(0x002EF28C) XB_SLOT(0x002EF294) XB_SLOT(0x002EF298)
XB_SLOT(0x002EF2AC) XB_SLOT(0x002EF2B8) XB_SLOT(0x002EF2E4) XB_SLOT(0x002EF2E8) XB_SLOT(0x002EF2EC)
XB_SLOT(0x002EF2F0) XB_SLOT(0x002EF2FC) XB_SLOT(0x002EF310) XB_SLOT(0x002EF318) XB_SLOT(0x002EF31C)
XB_SLOT(0x002EF320) XB_SLOT(0x002EF324) XB_SLOT(0x002EF328) XB_SLOT(0x002EF334) XB_SLOT(0x002EF338)
XB_SLOT(0x002EF33C) XB_SLOT(0x002EF340) XB_SLOT(0x002EF344) XB_SLOT(0x002EF34C) XB_SLOT(0x002EF380)
XB_SLOT(0x002EF394) XB_SLOT(0x002EF398) XB_SLOT(0x002EF39C) XB_SLOT(0x002EF3A4) XB_SLOT(0x002EF3A8)
XB_SLOT(0x002EF3AC) XB_SLOT(0x002EF3B0) XB_SLOT(0x002EF3B4) XB_SLOT(0x002EF3B8) XB_SLOT(0x002EF3BC)
XB_SLOT(0x002EF3D8) XB_SLOT(0x002EF3DC) XB_SLOT(0x002EF3E0) XB_SLOT(0x002EF3E4) XB_SLOT(0x002EFB14)
XB_SLOT(0x002EFB18) XB_SLOT(0x002EFB28) XB_SLOT(0x002EFB2C) XB_SLOT(0x002EFB30) XB_SLOT(0x002EFB3C)
XB_SLOT(0x002EFB40)
XB_FN(0x00023ECD)   // the folded empty function
XB_FN(0x000187A3)   // returns 0
XB_FN(0x0003DCD6) XB_FN(0x0003DEC5) XB_FN(0x0012D015) XB_FN(0x00137D14) XB_FN(0x00138005) XB_FN(0x00138049)
XB_FN(0x0013830C) XB_FN(0x00156CA4) XB_FN(0x001662DA) XB_FN(0x00166302) XB_FN(0x00166310) XB_FN(0x0016C854)
XB_FN(0x0016C8EC) XB_FN(0x0016D116) XB_FN(0x0016D37F) XB_FN(0x0016E2DA) XB_FN(0x0016E440) XB_FN(0x0016F0F0)

// ---- data (.bss) ------------------------------------------------------------------------
// A frame timer: elapsed = (time stamp - start - paused) * 1/733 MHz. The
// dynamic initialiser 0x0021A473 sets start to the time stamp and clears
// paused and the byte at +8 (written out here as zero initialisation).
struct XBTimer {
    u8 m_00[8];
    u8 m_08;
    u8 m_09[7];
    u64 start;                 // 0x10
    u64 paused;                // 0x18
    x87 GetSeconds();          // 0x00177DA8
};
PON_SIZE(XBTimer, 0x20);

PON_DATA(0x00374E08) RTL_CRITICAL_SECTION g_xbRenderLock;
PON_DATA(0x00374E28) mgDisplayGame* g_xbDisplay;
PON_DATA(0x00374E48) XBTimer g_xbFrameTimer;

// ---- functions --------------------------------------------------------------------------
// Fixture: the device (sgGraphicsDevice_Xbox vftable) with its viewport (slot 48 runs).
// PON_FIXTURE dev: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C execute=0x00161C05,0x00038C0C
// PON_FIXTURE dev: poke=0x4D0000A4:float poke=0x4D0000A8:float poke=0x4D0000AC:float poke=0x4D0000B0:float

// Platform slot 0x2EF3AC: forwards to the slot at 0x2EF554 when set (tail jump:
// the caller's arguments are passed on).
// PON_TEST: ret=void seeds=16 poke=0x002EF554:{0|0x00123450}
PON_FUNC(0x00177D71) void XBRender_CallPlatform554() {
    if (g_xbPlatformFn_002EF554 != NULL)
        g_xbPlatformFn_002EF554();
}

// Platform slot 0x2EF3B0: the same for the slot at 0x2EF558.
// PON_TEST: ret=void seeds=16 poke=0x002EF558:{0|0x00123450}
PON_FUNC(0x00177D7D) void XBRender_CallPlatform558() {
    if (g_xbPlatformFn_002EF558 != NULL)
        g_xbPlatformFn_002EF558();
}

// Platform slot 0x2EF3BC: z writes on, device slot 4 (0x00161B1A) with 0.
// PON_TEST: ret=void seeds=16 poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
PON_FUNC(0x00177D89) void XBRender_ResetDepthState() {
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    device->SetZWriteEnable(1);
    device->SetDepthBias(0.0f);
}

// Seconds since the timer started, unrounded (x87).
// PON_TEST: conv=thiscall ret=double seeds=48 poke=0x4F000110:int poke=0x4F000114:{0|1|0x7F}
// PON_TEST: poke=0x4F000118:int poke=0x4F00011C:{0|2}
PON_FUNC(0x00177DA8) x87 XBTimer::GetSeconds() {
    s64 ticks = (s64)(XB_ReadTimeStamp_00155A94() - paused - start);
    return (x87)ticks * (x87)1.3636363636983472e-09;
}

// Platform slots 0x2EFB14 / 0x2EFB18: the frame timer in 1/60 s.
// PON_TEST: ret=double seeds=32
PON_FUNC(0x00177DD3) x87 XBRender_GetFrameTime() {
    return g_xbFrameTimer.GetSeconds() * (x87)60.0f;
}

// Platform slot 0x2EF298: slot 3 of the display (tail jump).
// PON_TEST: ret=void seeds=16 poke=0x00374E28:0x4C000000 poke=0x4C000000:0x002ACDBC
PON_FUNC(0x00177DE4) void XBRender_DisplaySlot3() {
    g_xbDisplay->vf03();
}

// Platform slot 0x2EF28C: forwards five floats to the slot at 0x2EF434.
// PON_TEST: args=float,float,float,float,float ret=void seeds=16 poke=0x002EF434:0x00123450
PON_FUNC(0x00177DEF) void XBRender_Forward434(f32 a, f32 b, f32 c, f32 d, f32 e) {
#ifdef PON_PORT
    // The port: the slot holds Viewport_Create (0x000A7306), whose second and
    // third arguments are integers. x86 copied five stack words whatever their
    // type; arm64 passes floats and integers in different registers, so the
    // integers' bits are moved over explicitly.
    ((void (*)(f32, s32, s32, f32, f32))g_xbPlatformFn_002EF434)(a, __builtin_bit_cast(s32, b),
                                                                 __builtin_bit_cast(s32, c), d, e);
#else
    g_xbPlatformFn_002EF434(a, b, c, d, e);
#endif
}

// Platform slot 0x2EF294: forwards (int, four floats) to the slot at 0x2EF43C.
// PON_TEST: args=int,float,float,float,float ret=void seeds=16 poke=0x002EF43C:0x00123450
PON_FUNC(0x00177E22) void XBRender_Forward43C(int a, f32 b, f32 c, f32 d, f32 e) {
    g_xbPlatformFn_002EF43C(a, b, c, d, e);
}

// Platform slot 0x2EFB28: the local time of day as (hours, minutes, seconds).
// PON_TEST: args=ptr ret=void seeds=32 out=0x0017C77C:0@8:{0x001E0017|0x0000000C|0x003B0000|0xFFFF8000}
// PON_TEST: out=0x0017C77C:0@12:{0x03E7002A|5|0x0000FFFF}
PON_FUNC(0x00177E51) void XBRender_GetTimeOfDay(f32* out) {
    XBSystemTime time;
    GetLocalTime_0017C77C(&time);
    out[0] = (f32)time.hour;
    out[1] = (f32)time.minute;
    out[2] = (f32)time.second;
}

// Screen size (viewport right - left, bottom - top, truncated) and 32 bits per
// pixel into the platform interface.
// PON_TEST: ret=void seeds=32 use=dev
PON_FUNC(0x00177E8B) void XBRender_UpdateScreenSize() {
    sgRect viewport = g_sgGraphicsDevice_003282D8->GetViewport();
    g_xbScreenWidth_002EF24C = (s32)(viewport.right - viewport.left);
    g_xbScreenHeight_002EF250 = (s32)(viewport.bottom - viewport.top);
    g_xbScreenBits_002EF254 = 0x20;
}

// Platform slot 0x2EF3D8: unless 0x2EEC80 is set, the screen size and slot 1
// of the display (tail jump).
// PON_TEST: ret=void seeds=32 use=dev poke=0x002EEC80:{0|1|2|0x100}
// PON_TEST: poke=0x00374E28:0x4C000000 poke=0x4C000000:0x002ACDBC
PON_FUNC(0x00177ED5) void XBRender_Present() {
    if (!g_2EEC80) {
        XBRender_UpdateScreenSize();
        g_xbDisplay->vf01();
    }
}

// Start-up (called from main, 0x0015672D): the render lock, the platform's own
// start-up hook, the platform callbacks, then the game display.
// PON_TEST: args=int ret=void seeds=16 poke=0x002EF424:0x00123450 stub=0x00046D5B:{0|0x48000000|0x48000000}
PON_FUNC(0x00177EEF) void XBRender_Init(int arg) {
    RtlInitializeCriticalSection(&g_xbRenderLock);
    g_xbPlatformInit_002EF424(arg);
    g_xbPlatformScale_002EF268 = 1.0f;
    g_xbPlatformScale_002EF26C = 1.0f;
    g_xbPlatform_0x002EF28C = (void*)&XBRender_Forward434;
    g_xbPlatform_0x002EF294 = (void*)&XBRender_Forward43C;
    g_xbPlatform_0x002EF3D8 = (void*)&XBRender_Present;
    g_xbPlatform_0x002EF298 = (void*)&XBRender_DisplaySlot3;
    g_xbPlatform_0x002EF2B8 = (void*)&XBPlatformFn_0x000187A3;
    g_xbPlatform_0x002EF344 = (void*)&XBPlatformFn_0x0016E440;
    g_xbPlatform_0x002EF33C = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF340 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF34C = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF324 = (void*)&XBPlatformFn_0x0016F0F0;
    g_xbPlatform_0x002EF328 = (void*)&XBPlatformFn_0x0016E2DA;
    g_xbPlatform_0x002EF334 = (void*)&XBPlatformFn_0x0016D37F;
    g_xbPlatform_0x002EF338 = (void*)&XBPlatformFn_0x0016D116;
    g_xbPlatform_0x002EF2E8 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF2EC = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF2F0 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF2FC = (void*)&XBPlatformFn_0x0016C854;
    g_xbPlatform_0x002EF31C = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF310 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF320 = (void*)&XBPlatformFn_0x0016C8EC;
    g_xbPlatform_0x002EF2E4 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF318 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF3AC = (void*)&XBRender_CallPlatform554;
    g_xbPlatform_0x002EF3B0 = (void*)&XBRender_CallPlatform558;
    g_xbPlatform_0x002EF3B8 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF3B4 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EF3BC = (void*)&XBRender_ResetDepthState;
    g_xbPlatform_0x002EF2AC = (void*)&XBPlatformFn_0x00156CA4;
    g_xbPlatform_0x002EF380 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EFB14 = (void*)&XBRender_GetFrameTime;
    g_xbPlatform_0x002EFB18 = (void*)&XBRender_GetFrameTime;
    g_xbPlatform_0x002EFB28 = (void*)&XBRender_GetTimeOfDay;
    g_xbPlatform_0x002EFB2C = (void*)&XBPlatformFn_0x0003DCD6;
    g_xbPlatform_0x002EFB30 = (void*)&XBPlatformFn_0x0003DEC5;
    g_xbPlatform_0x002EF394 = (void*)&XBPlatformFn_0x00137D14;
    g_xbPlatform_0x002EF398 = (void*)&XBPlatformFn_0x00166310;
    g_xbPlatform_0x002EF39C = (void*)&XBPlatformFn_0x0013830C;
    g_xbPlatform_0x002EF3DC = (void*)&XBPlatformFn_0x0012D015;
    g_xbPlatform_0x002EF3E0 = (void*)&XBPlatformFn_0x00138049;
    g_xbPlatform_0x002EF3E4 = (void*)&XBPlatformFn_0x00138005;
    g_xbPlatform_0x002EF3A4 = (void*)&XBPlatformFn_0x00166302;
    g_xbPlatform_0x002EF3A8 = (void*)&XBPlatformFn_0x001662DA;
    g_xbPlatform_0x002EFB3C = (void*)&XBPlatformFn_0x00023ECD;
    g_xbPlatform_0x002EFB40 = (void*)&XBPlatformFn_0x00023ECD;
    g_xbDisplay = new (kFile, 0x1B5) mgDisplayGame;
}
