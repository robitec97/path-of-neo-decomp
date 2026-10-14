// XBMain.cpp - the game's main() and Initialize() on the Xbox, 0x001563F8-0x0015672C
// (file name unknown; probably Matrix\xbox\Code\General; names from the messages
// "main()" / "Initialize()", the others descriptive).
//
// Placement (observed): its .rdata is 0x002AC314-0x002AC5E3 (Initialize's and
// main's messages, the 2^-20 constant); .data: header std::string 0x002D89B8
// (atexit thunk 0x0021B662), the heap sizes 0x002D89D8/0x002D89DC; its dynamic
// initializers construct the resource bundle 0x00310308 (XBResource.cpp's
// constructor 0x00156D4B) and the two fonts 0x00310330/0x003102DC. The std::map
// instance code at 0x00156585-0x00156699 sits between its functions but serves
// the next unit (XBUtil.cpp, see there).
#include <pon/pon.h>

#include "unknown/RimTrace.h"
#include "unknown/XBInput.h"
#include "unknown/XBMain.h"

extern "C" {
int vsprintf(char* buffer, const char* format, __builtin_va_list args);   // 0x001FACF6
// XAPI (config/symbols.d/SF_File_SXSystem.tsv).
struct XMemoryStatus {
    DWORD length;
    DWORD memoryLoad;
    DWORD totalPhys;        // 0x08
    DWORD availPhys;        // 0x0C
    DWORD totalPageFile;    // 0x10
    DWORD availPageFile;    // 0x14
    DWORD totalVirtual;     // 0x18
    DWORD availVirtual;     // 0x1C
};
void __stdcall GlobalMemoryStatus(XMemoryStatus* status);
}

// ---- externals -------------------------------------------------------------------------
class suDataSetManager {
public:
    static void Create();                               // 0x001171ED (SU_DataSet.cpp)
};
PON_REF(0x001171ED, &suDataSetManager::Create);
void sgGraphicsDevice_Create_00160548();                // SG_GraphicsDevice.cpp
PON_REF(0x00160548, &sgGraphicsDevice_Create_00160548);
void XB_PrintMemoryStatus2_001575B6();                  // XBFile.cpp's copy of XB_PrintMemoryStatus
PON_REF(0x001575B6, &XB_PrintMemoryStatus2_001575B6);
bool XBFile_StartAsyncLoad_00157536();                  // "MATRIX_ASYNC_LOAD" thread (XBFile.cpp)
PON_REF(0x00157536, &XBFile_StartAsyncLoad_00157536);

// The resource bundle "D:\Resources.xpr" (XBResource.cpp) and the two fonts.
class XBMainResource {
public:
    s32 Create(const char* name, s32 count, void* table);   // 0x00156D5C (0 = loaded)
    u8 m_data[0x14];
};
PON_REF(0x00156D5C, &XBMainResource::Create);
class XBMainFont {
public:
    s32 Create(const XBMainResource* block, u32 textureOffset, u32 fontOffset);   // 0x00177BC6 (XBFont.cpp)
};
PON_REF(0x00177BC6, &XBMainFont::Create);
extern XBMainResource g_xbResources_00310308;
PON_REF(0x00310308, &g_xbResources_00310308);
extern XBMainFont g_xbFont_00310330;
PON_REF(0x00310330, &g_xbFont_00310330);
extern XBMainFont g_xbFont_003102DC;
PON_REF(0x003102DC, &g_xbFont_003102DC);

// The NoisePilot3 audio heap and the disk manager front end.
BOOL ADMAN_SetupHeap_000D1278(u32 size, u32 count, u32 align);
PON_REF(0x000D1278, &ADMAN_SetupHeap_000D1278);
class XBMainDiskManFront {
public:
    static BOOL Create();                               // 0x0002CD82 (CSingleton<CDiskManFront>::create)
    BOOL setup(u32 courierSize, u32 maxRequests, u32 throttle, u32 seqSlots, u32 randomSlots, u32 superSlots,
               u32 a7, u32 a8, u32 a9, void* pauseCallback, void* suspendCallback, u32 a12);   // 0x000F562E
};
PON_REF(0x0002CD82, &XBMainDiskManFront::Create);
PON_REF(0x000F562E, &XBMainDiskManFront::setup);
extern XBMainDiskManFront* g_xbDiskManFront_002EB708;
PON_REF(0x002EB708, &g_xbDiskManFront_002EB708);
void SX2Game_PauseWithSound();                          // 0x000440C9 (SX2Game.cpp; passed by address)
PON_REF(0x000440C9, &SX2Game_PauseWithSound);
void SX2Game_SuspendForMenu();                          // 0x000440FC
PON_REF(0x000440FC, &SX2Game_SuspendForMenu);

// Start-up and the frame.
void SXAlloc_RecordMainThread();                        // 0x000464E3 (SXAlloc.cpp)
PON_REF(0x000464E3, &SXAlloc_RecordMainThread);
void SXAlloc_InitHeap(int heap, int size, int count, int align);   // 0x0004669F
PON_REF(0x0004669F, &SXAlloc_InitHeap);
s32 SX3Heap_AlignUp(s32 value, s32 align);              // 0x00047495
PON_REF(0x00047495, &SX3Heap_AlignUp);
void Platform_Init(s32 arg);                            // 0x000A7D58 (RenderPlatform.cpp)
PON_REF(0x000A7D58, &Platform_Init);
void Render_Init(s32 arg);                              // 0x000A7AFB
PON_REF(0x000A7AFB, &Render_Init);
void XBRender_Init(int arg);                            // 0x00177EEF (XBRender.cpp)
PON_REF(0x00177EEF, &XBRender_Init);
void sfInitialiseMemoryCard_HardDisk();                 // 0x00155A2A
void InitWadFile();                                     // 0x000F5AAD (WadFile.cpp)
PON_REF(0x000F5AAD, &InitWadFile);
void SX2Game_Frame();                                   // 0x00044EC5 (SX2Game.cpp)
PON_REF(0x00044EC5, &SX2Game_Frame);
void XBMain_EmptyHook_00023ECD(s32 a);                  // the folded empty function
PON_REF(0x00023ECD, &XBMain_EmptyHook_00023ECD);

// Platform interface slots (struct at 0x002EEC88, RenderPlatform.cpp).
extern void (*g_pfPlatformInit_002EFAF8)(s32);          // +0xE70
PON_REF(0x002EFAF8, &g_pfPlatformInit_002EFAF8);
extern bool (*g_pfPadInit_002EFB24)();                  // +0xE9C
PON_REF(0x002EFB24, &g_pfPadInit_002EFB24);
extern void (*g_pfRenderInit_002EF424)(s32);            // +0x79C
PON_REF(0x002EF424, &g_pfRenderInit_002EF424);
extern void (*g_pfXBRenderInit_002EF27C)(int);          // +0x5F4
PON_REF(0x002EF27C, &g_pfXBRenderInit_002EF27C);
extern void (*g_pfClearColour_002EF380)(u32);           // +0x6F8: called with 0xFF00FF (magenta)
PON_REF(0x002EF380, &g_pfClearColour_002EF380);

// ---- data -------------------------------------------------------------------------------
PON_DATA(0x002D89D8) s32 g_xbVideoHeapSize = 0x79F800;        // heap 2 (allocation unit 0x1000)
PON_DATA(0x002D89DC) s32 g_xbStreamHeapSize = 0x23C3460;      // heap 1 ("STREAMDATA")

// =====================================================================================
// Data sets, the graphics device, the resource bundle with the two fonts, and
// the async loader thread. false when the resources or the thread fail.
// PON_TEST: conv=cdecl ret=bool stub=0x00156D5C:{0|0|1} stub=0x00157536:{0|1|1|0x100}
PON_FUNC(0x001563F8) bool Initialize() {
    suDataSetManager::Create();
    sgGraphicsDevice_Create_00160548();
    RimTrace("\n----------------\nInitialize() - after XBCreateAudioBuffers()\n");
    XB_PrintMemoryStatus2_001575B6();
    if (g_xbResources_00310308.Create("D:\\Resources.xpr", 6, NULL) != 0) {
        RimTrace("ERROR: Failed to load default resources\n");
        return false;
    }
    g_xbFont_00310330.Create(&g_xbResources_00310308, 0, 0x14);
    g_xbFont_003102DC.Create(&g_xbResources_00310308, 0x950, 0x964);
    return XBFile_StartAsyncLoad_00157536() != 0;
}

// Prints GlobalMemoryStatus in MB (virtual, physical, paging file).
// PON_TEST: conv=cdecl ret=void out=0x0017E422:0@8:{0x4000000|0x80000000|0xFFFFFFFF}
// PON_TEST: out=0x0017E422:0@12:{0x123456|0x89876543} out=0x0017E422:0@16:{0|0x80000001}
// PON_TEST: out=0x0017E422:0@20:{7|0xFFF00000} out=0x0017E422:0@24:{0x8000000|0x80000000}
// PON_TEST: out=0x0017E422:0@28:{1|0x40000000|0xC0000000}
PON_FUNC(0x0015646D) void XB_PrintMemoryStatus() {
    XMemoryStatus status;
    GlobalMemoryStatus(&status);
    const f32 toMB = 1.0f / 1048576.0f;
    RimTrace("%2.3f total MB of virtual memory.\n", (double)((x87)status.totalVirtual * toMB));
    RimTrace("%2.3f  free MB of virtual memory.\n", (double)((x87)status.availVirtual * toMB));
    RimTrace("%2.3f total MB of physical memory.\n", (double)((x87)status.totalPhys * toMB));
    RimTrace("%2.3f  free MB of physical memory.\n", (double)((x87)status.availPhys * toMB));
    RimTrace("%2.3f total MB of paging file.\n", (double)((x87)status.totalPageFile * toMB));
    RimTrace("%2.3f  free MB of paging file.\n", (double)((x87)status.availPageFile * toMB));
}

// Formats into a local buffer and drops it (debug output compiled out).
// PON_TEST: conv=cdecl args=str:abc%d,int ret=void
PON_FUNC(0x00156564) void XB_DebugPrintf(const char* format, ...) {
    char buffer[0x400];
    __builtin_va_list args;
    __builtin_va_start(args, format);
    vsprintf(buffer, format, args);
}

// The audio (ADMAN) heap and the disk manager front end.
// PON_TEST: conv=cdecl ret=void stub=0x000D1278:{0|1} stub=0x000F562E:{0|1}
PON_FUNC(0x001566C3) void XB_InitDiskMan() {
    if (!ADMAN_SetupHeap_000D1278(0x674000, 0x12C0, 4)) RimTrace("Initialize():  Failed to setup ADMAN heap!\n");
    XBMainDiskManFront::Create();
    if (!g_xbDiskManFront_002EB708->setup(0x4800, 0x1C2, 0x40, 2, 8, 1, 0x60, 0x20, 0x80,
                                          (void*)&SX2Game_PauseWithSound, (void*)&SX2Game_SuspendForMenu, 0))
        RimTrace("Initialize():  Failed to setup DiskMan!\n");
}

// Never returns: after the start-up it runs the frame loop (the test ends at the
// first SX2Game_Frame, listed in config/noreturn.d/XBMain.tsv for that reason).
// PON_TEST: conv=cdecl ret=void
PON_FUNC(0x0015672D) void main() {
    SXAlloc_RecordMainThread();
    XB_PrintMemoryStatus();
    RimTrace("\n----------------\nBefore Diskman Initialization\n");
    XB_PrintMemoryStatus2_001575B6();
    XB_InitDiskMan();
    g_pfPlatformInit_002EFAF8 = Platform_Init;
    Platform_Init(1);
    RimTrace("\n----------------\nBefore Heap Allocations\n");
    XB_PrintMemoryStatus2_001575B6();
    SXAlloc_InitHeap(2, SX3Heap_AlignUp(g_xbVideoHeapSize, 0x1000), 0x100, 0x80);
    RimTrace("\n----------------\nmain() - after InitAllocHeap() VIDEO MEMORY %d\n", g_xbVideoHeapSize);
    XB_PrintMemoryStatus2_001575B6();
    SXAlloc_InitHeap(1, SX3Heap_AlignUp(g_xbStreamHeapSize, 0x40), 0x3E8, 0x40);
    RimTrace("\n----------------\nmain() - after InitAllocHeap() STREAMDATA MEMORY %d\n", g_xbStreamHeapSize);
    XB_PrintMemoryStatus2_001575B6();
    Initialize();
    g_pfPadInit_002EFB24 = XBInput_Init;
    sfInitialiseMemoryCard_HardDisk();
    XBInput_InitPads();
    InitWadFile();
    g_pfRenderInit_002EF424 = Render_Init;
    g_pfXBRenderInit_002EF27C = XBRender_Init;
    XBRender_Init(2);
    g_pfClearColour_002EF380(0xFF00FF);
    RimTrace("\n----------------\nmain() - After Initialization() \n");
    XBMain_EmptyHook_00023ECD(1);
    for (;;) {
        XBInput_Update();
        SX2Game_Frame();
    }
}
