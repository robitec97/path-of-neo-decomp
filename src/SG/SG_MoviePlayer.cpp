// SG_MoviePlayer.cpp - the CRI Sofdec movie player (Z:\M3\Code\SG\SG_MoviePlayer.cpp),
// 0x0016529C-0x00165EB5: sgMoviePlayer_CRI (the game's MoviePlayer, MoviePlayer.cpp),
// sgMovie_CRI (a playing movie, a Movie2) and sgTexture_Movie (a double-buffered
// texture the frames are copied into).
//
// Bounds (see docs/findings/SG_MoviePlayer.md): the __FILE__ is used by
// 0x001653DC, 0x00165666, 0x00165A00 and 0x00165CAE. It starts after the mesh
// database's tangent builder (0x001645D1, SG_MeshDatabase.cpp) with CRIMovie's
// out-of-line constructor and ends with sgMoviePlayer_CRI::Play (0x00165CAE);
// SG_NormalizationCubeMap.cpp follows at 0x00165EB6. .rdata
// 0x002ADB00-0x002ADCC3 (the CRI error format, __FILE__, the work buffer label,
// the three vftables, "d:\Movies", the messages, "List_MovieList"), .data
// 0x002E16F0 (the start timeout), .bss 0x0032C6AC-0x0032C6BB. CRIMovie's
// destructor and deleting destructor were emitted with Pad.cpp (0x0003A584).
// The functions are in link order.
#include "unknown/Pad.h"   // CRIMovie, MoviePlayer.h

#include <pon/crt.h>

#include "SG/SG_GraphicsDevice.h"   // sgGpu_*
#include "SG/Shaders/SG_Shader.h"   // suNonCopyable
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define SG_MOVIEPLAYER_FILE "Z:\\M3\\Code\\SG\\SG_MoviePlayer.cpp"   // __FILE__ of the original

// =====================================================================================
// Externals
// =====================================================================================
// ---- the CRI Sofdec library (PSFD sections; cdecl) --------------------------------------
// A player handle: a C function table (the handle is passed first).
struct CRIMwPly;
struct CRIMwPlyFuncs {
    void* m_00[5];
    void (*Destroy)(CRIMwPly* h);                              // +0x14
    void (*StartFname)(CRIMwPly* h, const char* name);        // +0x18
    void (*Stop)(CRIMwPly* h);                                 // +0x1C
    s32 (*GetStatus)(CRIMwPly* h);                             // +0x20: 1 starting, 3 finished, 4 error (hypotheses)
    void* m_24;
    void (*Pause)(CRIMwPly* h, s32 on);                        // +0x28
};
struct CRIMwPly {
    CRIMwPlyFuncs* vt;
};
// The creation parameters (0x30 bytes, cleared first).
struct CRIMwPlyCreateParams {
    s32 m_00;                    // 3
    void* m_04;                  // 0x003567E0 (library data)
    s32 width;                   // 0x08
    s32 height;                  // 0x0C
    s32 m_10;                    // 2
    s32 m_14;                    // 1
    void* work;                  // 0x18: the work buffer
    u32 workSize;                // 0x1C
    s32 m_20;                    // 0x20: 0
    s32 m_24;                    // 0x24: 0
    u8 m_28[0x30 - 0x28];
};
PON_SIZE(CRIMwPlyCreateParams, 0x30);
// The library's initialisation parameters (0x20 bytes, cleared first).
struct CRIMwInitParams {
    f32 fps;                     // 50 (PAL 50 Hz) or 59.94
    s32 m_04;                    // 2
    s32 m_08;                    // 0
    s32 m_0C;                    // 1
    u8 m_10[0x20 - 0x10];
};
PON_SIZE(CRIMwInitParams, 0x20);
struct CRIMwPath {
    const char* path;
};
u32 criMwPly_CalcWorkSize_001CF0A0(CRIMwPlyCreateParams* params);
PON_REF(0x001CF0A0, &criMwPly_CalcWorkSize_001CF0A0);
CRIMwPly* criMwPly_Create_001CF9B0(CRIMwPlyCreateParams* params);
PON_REF(0x001CF9B0, &criMwPly_Create_001CF9B0);
void criMwPly_GetFrame_001D0A30(CRIMwPly* h, void* frame);
PON_REF(0x001D0A30, &criMwPly_GetFrame_001D0A30);
void criMwPly_CopyFrame_001D0B50(CRIMwPly* h, void* frame, u32* buffer);
PON_REF(0x001D0B50, &criMwPly_CopyFrame_001D0B50);
void criMwPly_ReleaseFrame_001D03E0(CRIMwPly* h);
PON_REF(0x001D03E0, &criMwPly_ReleaseFrame_001D03E0);
void criMwPly_StartFname_001D0DB0(CRIMwPly* h, const char* name);
PON_REF(0x001D0DB0, &criMwPly_StartFname_001D0DB0);
void criMw_ExecServer_001BF890();
PON_REF(0x001BF890, &criMw_ExecServer_001BF890);
void criMw_SetPath_001C0080(CRIMwPath* path);
PON_REF(0x001C0080, &criMw_SetPath_001C0080);
void criMw_Fn_001C0070(s32 a1);
PON_REF(0x001C0070, &criMw_Fn_001C0070);
void criMw_Fn_001BFF30();
PON_REF(0x001BFF30, &criMw_Fn_001BFF30);
void criMw_SetErrorCallback_001BF880(void (*callback)(void* object, const char* message), void* object);
PON_REF(0x001BF880, &criMw_SetErrorCallback_001BF880);
void criMw_Init_001CFF70(CRIMwInitParams* params);
PON_REF(0x001CFF70, &criMw_Init_001CFF70);
void criMw_Finish_001CFE60();
PON_REF(0x001CFE60, &criMw_Finish_001CFE60);
void criMw_Fn_001BFC00();
PON_REF(0x001BFC00, &criMw_Fn_001BFC00);
extern u8 g_criMwData_003567E0[];
PON_REF(0x003567E0, &g_criMwData_003567E0);

// ---- XDK ------------------------------------------------------------------------------------
extern "C" u32 __stdcall D3DDevice_InsertFence();
extern "C" void __stdcall D3DDevice_BlockOnFence(u32 fence);

// ---- game -----------------------------------------------------------------------------------
// SXAlloc.cpp: an aligned allocation in a given heap.
void* SXAlloc_MemAlignInHeap(int a1, u32 size, int name, int heap, s32 offset);
PON_REF(0x00046989, &SXAlloc_MemAlignInHeap);
// The folded empty function (a debug hook; called with 1 before an exclusive movie's frame buffer is taken).
void sgMovieDebugHook_00023ECD(s32 a1);
PON_REF(0x00023ECD, &sgMovieDebugHook_00023ECD);
// The current viewport (SXCamera.cpp's SXViewport): +0x4C0 is raised to at least 2
// while a movie exists (hypothesis: a frame interval).
struct sgMovieViewport {
    u8 m_000[0x4C0];
    s32 m_4C0;
};
extern sgMovieViewport* g_sgMovieViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_sgMovieViewport_002EEC5C);
// Cleared by the movie's destructor (another file's state, 0x0016F8C2 reads it).
extern s32 g_sgMovieState_00353B24;
PON_REF(0x00353B24, &g_sgMovieState_00353B24);

// The game display (MG_Display.cpp) as used here.
class mgDisplayGame {
public:
    void EnableFullScreenEffectBuffer();     // 0x00157AF4
    void DisableFullScreenEffectBuffer();    // 0x00157B98
    void BuildNormalizationCubeMap();        // 0x00157D09
};
PON_REF(0x00157AF4, &mgDisplayGame::EnableFullScreenEffectBuffer);
PON_REF(0x00157B98, &mgDisplayGame::DisableFullScreenEffectBuffer);
PON_REF(0x00157D09, &mgDisplayGame::BuildNormalizationCubeMap);
extern mgDisplayGame* g_sgMovieDisplay_003126A8;
PON_REF(0x003126A8, &g_sgMovieDisplay_003126A8);

// IsPal50Hz (another file): 50 Hz output.
u8 sgMovie_IsPal50Hz_0003FA81();
PON_REF(0x0003FA81, &sgMovie_IsPal50Hz_0003FA81);

// NoisePilot3 and the disk manager, kept running while a movie starts.
BOOL sgMovie_NP3Create_00022E10();
PON_REF(0x00022E10, &sgMovie_NP3Create_00022E10);
struct sgMovieNP3 {
    BOOL Update_000CEFF0(f32 dt, f32 a2);
};
PON_REF(0x000CEFF0, &sgMovieNP3::Update_000CEFF0);
extern sgMovieNP3* g_sgMovieNP3_002EA6D8;
PON_REF(0x002EA6D8, &g_sgMovieNP3_002EA6D8);
BOOL sgMovie_DiskManCreate_0002CD82();
PON_REF(0x0002CD82, &sgMovie_DiskManCreate_0002CD82);
struct sgMovieDiskMan {
    BOOL Update_000F4ECB(BOOL send);
};
PON_REF(0x000F4ECB, &sgMovieDiskMan::Update_000F4ECB);
extern sgMovieDiskMan* g_sgMovieDiskMan_002EB708;
PON_REF(0x002EB708, &g_sgMovieDiskMan_002EB708);
BOOL sgMovie_SleeperCreate_0002BEFB();
PON_REF(0x0002BEFB, &sgMovie_SleeperCreate_0002BEFB);
struct sgMovieSleeper {
    void Sleep_000F0405(u32 microseconds);
};
PON_REF(0x000F0405, &sgMovieSleeper::Sleep_000F0405);
extern sgMovieSleeper* g_sgMovieSleeper_002EB6A4;
PON_REF(0x002EB6A4, &g_sgMovieSleeper_002EB6A4);

// MoviePlayer.cpp / SUString.cpp.
PON_REF(0x0003DF00, &MoviePlayer::FindMovie);
PON_REF(0x0003DD83, &MoviePlayer::GetMovieAudioByName);
PON_REF(0x0003E1CC, &Movie2::soundLoad);
PON_REF(0x0003E2E8, &Movie2::soundStart);
MovieString* __thiscall sgMovieString_Assign_00117708(MovieString* self, const MovieString& other);
PON_REF(0x00117708, &sgMovieString_Assign_00117708);
char* __thiscall sgMovieString_GetBuffer_001176E6(const MovieString* self, s32 minLength);
PON_REF(0x001176E6, &sgMovieString_GetBuffer_001176E6);
// The list instances (SU_LinkList.h): NewNode is emitted here, the others are shared.
template <> SULinkNode<Movie2*>* SU_LinkList<Movie2*>::NewNode(SULinkNode<Movie2*>* prev, SULinkNode<Movie2*>* next,
                                                              const char* name);   // 0x0016563B
template <> SULinkNode<Movie2*>* SU_LinkList<Movie2*>::AddTailValue(Movie2* value, const char* name);   // 0x000A90BE
PON_REF(0x000A90BE, &SU_LinkList<Movie2*>::AddTailValue);
PON_REF(0x0014A9F7, &SU_LinkList<Movie2*>::Clear);

// The XDK's xgraphics.h Swizzler (as MG_Display.h; Set is MG_Display.cpp's 0x00157864).
struct Swizzler {
    u32 m_width, m_height, m_depth;
    u32 m_maskU, m_maskV, m_maskW;
    u32 m_u, m_v, m_w;
    void Set(u32 width, u32 height, u32 depth);
    void SetU(u32 u) { m_u = u; }
    void SetV(u32 v) { m_v = v; }
    void IncU() { m_u = (m_u - m_maskU) & m_maskU; }
    void IncV() { m_v = (m_v - m_maskV) & m_maskV; }
    u32 Get2D() const { return m_u | m_v; }
};
PON_SIZE(Swizzler, 0x24);
PON_REF(0x00157864, &Swizzler::Set);

// ---- textures (SG_Texture.cpp) -----------------------------------------------------------------
// sgTexture as this file sees it (vftable 0x002AE78C). Named apart from SG_Texture.cpp's
// own reconstruction; config/symbols.d/SG_MoviePlayer.tsv maps its constructor
// (0x00170059) and its destructor: sgTexture's implicit destructor is suNonCopyable's,
// whose out-of-line copy 0x000A8D68 the movie texture's destructor calls.
class sgMovieTextureBase : public suNonCopyable {
public:
    sgMovieTextureBase();                    // 0x00170059
    ~sgMovieTextureBase();                   // 0x000A8D68
    virtual void Bind(s32 stage);            // 1 (D3DDevice_SetTexture)
    virtual void* GetLevel(s32 level);       // 2
    virtual void* Lock(s32 level);           // 3
    virtual void Unlock(s32 level);          // 4
    virtual u8 vf05();                       // 5
    virtual void InsertFence();              // 6

    s32 m_width;                 // 0x04
    s32 m_height;                // 0x08
    s32 m_0C;
    s32 m_10;
    s32 m_14;
    s32 m_18;
    u32 m_1C;                    // 0x1C: bit 0 swizzled (hypothesis)
    s32 m_20;
};
PON_SIZE(sgMovieTextureBase, 0x24);

// sgTexture_Xbox (0x3C bytes): a texture over given memory.
class sgMovieTextureXbox : public sgMovieTextureBase {
public:
    sgMovieTextureXbox(s32 width, s32 height, s32 levels, s32 a4, s32 a5, u32 memory);   // 0x0017044B
    u8 m_24[0x3C - 0x24];
};
PON_SIZE(sgMovieTextureXbox, 0x3C);

// Rounds `value` up to a multiple of `align` (another file).
u32 sgAlignUp_00170432(u32 value, u32 align);
PON_REF(0x00170432, &sgAlignUp_00170432);

// suSafeDelete for polymorphic types (the folded instance, SU_DataSet.h).
void suSafeDeleteTexture_00114D44(sgMovieTextureXbox*& p);
PON_REF(0x00114D44, &suSafeDeleteTexture_00114D44);

// The object a Movie2 was queued with (Movie2::m_20; MoviePlayer.cpp's queued
// value): two of its slots are called when the movie ends or shows its first
// frames (hypotheses).
class sgMovieListener {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void OnFinished();               // 6 (+0x18)
    virtual void OnFrame();                  // 7 (+0x1C)
};

// =====================================================================================
// Classes
// =====================================================================================
// The movie texture (RTTI sgTexture_Movie : sgTexture, vftable 0x002ADBB0, 0x40 bytes):
// two sgTexture_Xbox, one shown while the other is filled.
class sgTexture_Movie : public sgMovieTextureBase {
public:
    sgTexture_Movie(s32 width, s32 height, s32 a3, s32 a4, u8 exclusive);   // 0x00165666
    virtual ~sgTexture_Movie();              // 0: 0x00165886 (deleting 0x00165A7D)
    virtual void Bind(s32 stage);            // 1: 0x0016535C
    virtual void* GetLevel(s32 level);       // 2: 0x0016537B
    virtual void* Lock(s32 level);           // 3: 0x00165380
    virtual void Unlock(s32 level);          // 4: 0x001653AD
    virtual u8 vf05();                       // 5: 0x001653D0
    virtual void InsertFence();              // 6: 0x0016536A
    void Clear(sgMovieTextureXbox* texture); // 0x0016530F (does not use `this`)

    sgMovieTextureXbox* m_textures[2];       // 0x24
    s32 m_current;                           // 0x2C: the one shown
    void* m_memory[2];                       // 0x30: the texel memory (not exclusive)
    u32 m_fences[2];                         // 0x38
};
PON_SIZE(sgTexture_Movie, 0x40);
PON_OFFSET(sgTexture_Movie, m_textures, 0x24);
PON_OFFSET(sgTexture_Movie, m_fences, 0x38);

// A playing movie (RTTI sgMovie_CRI : CRIMovie : Movie2, vftable 0x002ADB74, 0xD8 bytes).
class sgMovie_CRI : public CRIMovie {
public:
    sgMovie_CRI(sgMoviePlayer_CRI* player, u8 exclusive, MovieTextureFrame* frame, s32 a4);   // 0x001653DC
    virtual ~sgMovie_CRI();                  // 0: 0x00165565 (deleting 0x001658F3)

    // CRIMovie's m_38 starts the frame record the library fills (0x88 bytes).
    u8 m_3C[4];
    s32 m_40;                    // 0x40
    u8 m_44[0x58 - 0x44];
    s32 m_58;                    // 0x58
    u8 m_5C[0xC0 - 0x5C];
    CRIMwPly* m_handle;          // 0xC0
    u32 m_C4;
    u8 m_startPending;           // 0xC8: paused at start; resumed by the first update
    u8 m_C9[3];
    void* m_work;                // 0xCC: the work buffer
    u32* m_frame;                // 0xD0: the decoded frame (32-bit texels)
    u8 m_exclusive;              // 0xD4: full-screen movie (GPU memory, no screen effects)
    u8 m_D5[3];
};
PON_SIZE(sgMovie_CRI, 0xD8);
PON_OFFSET(sgMovie_CRI, m_handle, 0xC0);
PON_OFFSET(sgMovie_CRI, m_exclusive, 0xD4);

// The texture frame's size fields (MoviePlayer.h's MovieTextureFrame keeps them in padding).
static inline s32* sgMovieFrameWidth(MovieTextureFrame* frame) {
    return (s32*)((u8*)frame + 0x2C);
}
static inline s32* sgMovieFrameHeight(MovieTextureFrame* frame) {
    return (s32*)((u8*)frame + 0x30);
}

// =====================================================================================
// Data
// =====================================================================================
PON_DATA(0x0032C6AC) s32 g_sgMovieWidth;          // the frame size of the last movie made
PON_DATA(0x0032C6B0) s32 g_sgMovieHeight;
PON_DATA(0x0032C6B8) u32 g_sgMovieGpuOffset;      // used part of the GPU region 4 (exclusive movies)
PON_DATA(0x002E16F0) s32 g_sgMovieStartTries = 240;

// =====================================================================================
// Functions
// =====================================================================================
// CRIMovie's constructor (out of line here; its destructor is Pad.cpp's).
// PON_TEST: conv=thiscall args=int,{0|1|0x100},int,int ret=ptr
PON_FUNC(0x0016529C) CRIMovie::CRIMovie(s32 a1, u8 counted, s32 a3, s32 a4) : Movie2(a1, counted, a3, a4) {
    m_38 = 0;
}

// Takes `size` bytes (rounded up to 16 KB) of GPU region 4 for an exclusive
// movie, cleared. A static helper; /GL passes the size in EAX and the result
// pointer in EDI (config/custom_conventions.d).
// PON_TEST: args={0|1|0x4000|0x4001|0x80000},ptr ret=void poke=0x0032C6B8:{0|0x4000|0x8000}
// PON_TEST: stub=0x001602A6:0x4C000000
PON_FUNC(0x001652C4) void sgMovie_TakeGpuMemory(u32 size, void** out) {
    u32 aligned = (size + 0x3FFF) & ~0x3FFFu;
    *out = (void*)(sgGpu_TakeRegionAddress(4) + g_sgMovieGpuOffset);
    g_sgMovieGpuOffset += aligned;
    sgGpu_GetHeapEnd();
    memset(*out, 0, aligned);
}

// The library's error callback.
// PON_TEST: args=ptr,str:bad|x ret=void
PON_FUNC(0x001652FE) void sgMoviePlayer_CRI_ErrorCallback(void* object, const char* message) {
    RimTrace("sgMoviePlayer_CRI_ErrorCallback() - CRI ERROR: %s\n", message);
}

// Clears a texture to 0 (row by row).
// PON_TEST: conv=thiscall args=0x40000000 ret=void poke=0x40000000:0x002AE7D8 poke=0x40000004:{0|1|3|-1}
// PON_TEST: poke=0x40000008:{0|1|2} stub=0x001703ED:0x41000000
PON_FUNC(0x0016530F) void sgTexture_Movie::Clear(sgMovieTextureXbox* texture) {
    s32 width = texture->m_width;
    s32 height = texture->m_height;
    u32* texels = (u32*)texture->Lock(0);
    for (s32 y = 0; y < height; y++) {
        for (s32 x = 0; x < width; x++)
            texels[x] = 0;
        texels += width;
    }
    texture->Unlock(0);
}

// Slot 1: binds the texture not being filled.
// PON_TEST: conv=thiscall args=int ret=void poke=0x4F00012C:{0|1} poke=0x4F000124:0x40000000
// PON_TEST: poke=0x4F000128:0x40100000 poke=0x40000000:0x002AE7D8 poke=0x40100000:0x002AE7D8
PON_FUNC(0x0016535C) void sgTexture_Movie::Bind(s32 stage) {
    m_textures[1 - m_current]->Bind(stage);
}

// Slot 6: a fence after the frame was used.
// PON_TEST: conv=thiscall ret=void poke=0x4F00012C:{0|1}
PON_FUNC(0x0016536A) void sgTexture_Movie::InsertFence() {
    m_fences[m_current] = D3DDevice_InsertFence();
}

// Slot 2: the texels (Lock).
// PON_TEST: conv=thiscall args=int ret=ptr poke=0x4F000100:0x002ADBB0
PON_FUNC(0x0016537B) void* sgTexture_Movie::GetLevel(s32 level) {
    return Lock(level);
}

// Slot 3: waits for the GPU to finish with the texture to fill, then locks it.
// PON_TEST: conv=thiscall args=int ret=ptr poke=0x4F00012C:{0|1} poke=0x4F000124:0x40000000
// PON_TEST: poke=0x4F000128:0x40100000 poke=0x40000000:0x002AE7D8 poke=0x40100000:0x002AE7D8
// PON_TEST: poke=0x4F000138:{0|7} poke=0x4F00013C:{0|9}
PON_FUNC(0x00165380) void* sgTexture_Movie::Lock(s32 level) {
    s32 back = 1 - m_current;
    if (m_fences[back]) {
        D3DDevice_BlockOnFence(m_fences[back]);
        m_fences[back] = 0;
    }
    return m_textures[back]->Lock(0);
}

// Slot 4: unlocks the filled texture and shows it.
// PON_TEST: conv=thiscall args=int ret=void poke=0x4F00012C:{0|1} poke=0x4F000124:0x40000000
// PON_TEST: poke=0x4F000128:0x40100000 poke=0x40000000:0x002AE7D8 poke=0x40100000:0x002AE7D8
PON_FUNC(0x001653AD) void sgTexture_Movie::Unlock(s32 level) {
    m_textures[1 - m_current]->Unlock(0);
    m_current = 1 - m_current;
}

// Slot 5: asks the texture shown.
// PON_TEST: conv=thiscall ret=bool poke=0x4F00012C:{0|1} poke=0x4F000124:0x40000000
// PON_TEST: poke=0x4F000128:0x40100000 poke=0x40000000:0x002AE7D8 poke=0x40100000:0x002AE7D8
PON_FUNC(0x001653D0) u8 sgTexture_Movie::vf05() {
    return m_textures[m_current]->vf05();
}

// The movie: a CRI player for the frame size (512x256 exclusive, 256x128 in a
// texture, written back into the texture frame), its work buffer from the GPU
// region (exclusive; the screen effects buffer is given up meanwhile) or the
// heap of the front end (level 0x13) or the current one, and a buffer for the
// decoded frame.
// PON_FIXTURE mc: conv=thiscall args=ptr,{0|1|0x100},0x40100000,int ret=ptr poke=0x002EEC5C:0x41000000
// PON_FIXTURE mc: poke=0x410004C0:{0|1|2|5} poke=0x002EEC54:0x42000000 poke=0x42000120:{0|0x13}
// PON_FIXTURE mc: stub=0x001CF0A0:{0x1000|0x12345} stub=0x00046989:0x43000000 stub=0x001602A6:0x44000000
// PON_FIXTURE mc: poke=0x003126A8:0x45000000 poke=0x0032C6B8:{0|0x4000} deref=0x001CF9B0:0:48
// PON_FIXTURE mc: stub=0x00046D5B:{0x46000000|0}
// PON_TEST: use=mc
PON_FUNC(0x001653DC) sgMovie_CRI::sgMovie_CRI(sgMoviePlayer_CRI* player, u8 exclusive, MovieTextureFrame* frame,
                                              s32 a4)
    : CRIMovie((s32)player, 0, 0, a4) {
    m_exclusive = exclusive;
    m_work = NULL;
    m_frame = NULL;
    m_startPending = 0;
    if (g_sgMovieViewport_002EEC5C->m_4C0 < 2)
        g_sgMovieViewport_002EEC5C->m_4C0 = 2;
    CRIMwPlyCreateParams params;
    memset(&params, 0, sizeof(params));
    s32* width = sgMovieFrameWidth(frame);
    s32* height = sgMovieFrameHeight(frame);
    if (exclusive) {
        *width = 0x200;
        *height = 0x100;
    } else {
        *width = 0x100;
        *height = 0x80;
    }
    g_sgMovieWidth = *width;
    params.width = *width;
    g_sgMovieHeight = *height;
    params.height = *height;
    params.m_20 = 0;
    params.m_00 = 3;
    params.m_04 = g_criMwData_003567E0;
    params.m_10 = 2;
    params.m_14 = 1;
    params.m_24 = 0;
    params.workSize = criMwPly_CalcWorkSize_001CF0A0(&params);
    s32 heap = g_gamePointers->level == 0x13 ? 0 : -1;
    if (exclusive) {
        g_sgMovieDisplay_003126A8->DisableFullScreenEffectBuffer();
        sgMovie_TakeGpuMemory(params.workSize, &m_work);
    } else {
        m_work = SXAlloc_MemAlignInHeap(0x40, params.workSize, (int)"sgMovie_CRI work buffer", heap, 0);
    }
    params.work = m_work;
    m_handle = criMwPly_Create_001CF9B0(&params);
    u32 frameBytes = g_sgMovieHeight * g_sgMovieWidth * 4;
    if (exclusive) {
        sgMovieDebugHook_00023ECD(1);
        sgMovie_TakeGpuMemory(frameBytes, (void**)&m_frame);
    } else {
        m_frame = (u32*)operator new(frameBytes + 0x10, SG_MOVIEPLAYER_FILE, 0x18E);
    }
}

// Frees the player and the buffers (the GPU region is simply reset), gives
// the screen effects buffer back and rebuilds the normalization cube map
// (its memory was overwritten).
// PON_TEST: conv=thiscall ret=void poke=0x002EEC5C:0x41000000 poke=0x410004C0:{0|2|3}
// PON_TEST: poke=0x4F0001C0:0x42000000 poke=0x42000000:0x42100000 poke=0x003126A8:0x45000000
// PON_TEST: poke=0x4F0001CC:{0|0x43000000} poke=0x4F0001D4:{0|1|0x100} poke=0x002EFB0C:0x7C200000
PON_FUNC(0x00165565) sgMovie_CRI::~sgMovie_CRI() {
    if (g_sgMovieViewport_002EEC5C->m_4C0 < 2)
        g_sgMovieViewport_002EEC5C->m_4C0 = 2;
    m_handle->vt->Destroy(m_handle);
    if (m_work) {
        if (m_exclusive)
            g_sgMovieGpuOffset = 0;
        else
            g_pfnFree(m_work);
    }
    if (!m_exclusive)
        ::operator delete(m_frame);
    m_frame = NULL;
    if (m_exclusive)
        g_sgMovieDisplay_003126A8->EnableFullScreenEffectBuffer();
    g_sgMovieDisplay_003126A8->BuildNormalizationCubeMap();
    g_sgMovieState_00353B24 = 0;
}

// CRIMoviePlayer's inline destructor, out of line (only the unwind data of
// sgMoviePlayer_CRI's constructor refers to it): ~MoviePlayer, a tail call.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016561B) void __thiscall CRIMoviePlayer_Destruct(CRIMoviePlayer* self) {
    self->MoviePlayer::~MoviePlayer();
}

// Shuts the library down; ~CRIMoviePlayer (inline, empty) leaves ~MoviePlayer.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00165620) sgMoviePlayer_CRI::~sgMoviePlayer_CRI() {
    criMw_Finish_001CFE60();
    criMw_Fn_001BFC00();
}

// SU_LinkList<Movie2*>::NewNode (a folded instance also used by other lists of pointers).
// PON_TEST: conv=thiscall args=ptr,ptr,str:x ret=ptr stub=0x00046D5B:0x4C000000 poke=0x4F000108:{0|5}
template <> PON_FUNC(0x0016563B) SULinkNode<Movie2*>* SU_LinkList<Movie2*>::NewNode(SULinkNode<Movie2*>* prev,
                                                                                    SULinkNode<Movie2*>* next,
                                                                                    const char* name) {
    return NewNodeBody(prev, next, name);
}

// Two textures over GPU memory (exclusive: no extra arguments) or over heap
// memory aligned to 0x80 bytes; the texture takes the first one's parameters
// and both are cleared.
// PON_FIXTURE tm: conv=thiscall args={1|2|16},{1|4|8},int,0x48000000,{0|1|0x100} ret=ptr
// PON_FIXTURE tm: stub=0x00046D5B:{0x40000000|0x40100000|0}
// PON_FIXTURE tm: poke=0x40000000:0x002AE7D8 poke=0x40100000:0x002AE7D8 poke=0x40000004:3 poke=0x40000008:2
// PON_FIXTURE tm: poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x43000000|0x43000040} stub=0x00170432:{0x43000080|0x43000100}
// PON_TEST: use=tm
PON_FUNC(0x00165666) sgTexture_Movie::sgTexture_Movie(s32 width, s32 height, s32 a3, s32 a4, u8 exclusive) {
    m_current = 0;
    m_memory[0] = NULL;
    m_memory[1] = NULL;
    m_fences[0] = 0;
    m_fences[1] = 0;
    if (exclusive) {
        // The GPU memory address goes into the dead parameter a4 (MSVC's slot
        // reuse, kept: the harness cannot make the stub of the register-convention
        // helper write its result, so both builds then read a4).
        u32 bytes = width * height * 4;
        sgMovie_TakeGpuMemory(bytes, (void**)&a4);
        m_textures[0] = new (SG_MOVIEPLAYER_FILE, 0x95) sgMovieTextureXbox(width, height, 1, 0, 1, (u32)a4);
        memset((void*)a4, 0, bytes);
        sgMovie_TakeGpuMemory(bytes, (void**)&a4);
        m_textures[1] = new (SG_MOVIEPLAYER_FILE, 0xA5) sgMovieTextureXbox(width, height, 1, 0, 1, (u32)a4);
        memset((void*)a4, 0, bytes);
    } else {
        u32 bytes = width * height * 4 + 0x100;
        SXAlloc_SetThreadHeap(0, 1);
        m_memory[0] = g_pfnMemAlign(0x40, bytes, "sgTexture_Movie() - TextureData");
        m_memory[1] = g_pfnMemAlign(0x40, bytes, "sgTexture_Movie() - TextureData");
        u32 texels0 = sgAlignUp_00170432((u32)m_memory[0], 0x80);
        u32 texels1 = sgAlignUp_00170432((u32)m_memory[1], 0x80);
        SXAlloc_SetThreadHeap(-1, 1);
        m_textures[0] = new (SG_MOVIEPLAYER_FILE, 0xBA) sgMovieTextureXbox(width, height, 1, a3, a4, texels0);
        m_textures[1] = new (SG_MOVIEPLAYER_FILE, 0xBB) sgMovieTextureXbox(width, height, 1, a3, a4, texels1);
    }
    sgMovieTextureXbox* first = m_textures[0];
    m_width = first->m_width;
    m_height = first->m_height;
    m_10 = first->m_10;
    m_0C = first->m_0C;
    m_18 = first->m_18;
    m_1C = first->m_1C;
    Clear(m_textures[0]);
    Clear(m_textures[1]);
}

// The textures and their memory; sgTexture's destructor (suNonCopyable's out-of-line copy) last.
// PON_TEST: conv=thiscall ret=void poke=0x4F000130:{0|0x43000000} poke=0x4F000134:{0|0x43100000}
// PON_TEST: poke=0x002EFB0C:0x7C200000
PON_FUNC(0x00165886) sgTexture_Movie::~sgTexture_Movie() {
    suSafeDeleteTexture_00114D44(m_textures[0]);
    suSafeDeleteTexture_00114D44(m_textures[1]);
    if (m_memory[0])
        g_pfnFree(m_memory[0]);
    if (m_memory[1])
        g_pfnFree(m_memory[1]);
    m_memory[0] = NULL;
    m_memory[1] = NULL;
}

// 0x001658F3: sgMovie_CRI's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_MoviePlayer.tsv).

// Initialises the library: the movie directory, the error callback and the
// frame rate (50 or 59.94 Hz).
// PON_TEST: conv=thiscall ret=ptr stub=0x0003FA81:{0|1|0x100} deref=0x001C0080:0:4 deref=0x001CFF70:0:16
PON_FUNC(0x0016590F) sgMoviePlayer_CRI::sgMoviePlayer_CRI() {
    CRIMwPath path;
    memset(&path, 0, sizeof(path));
    path.path = "d:\\Movies";
    criMw_SetPath_001C0080(&path);
    criMw_Fn_001C0070(0);
    criMw_Fn_001BFF30();
    criMw_SetErrorCallback_001BF880(sgMoviePlayer_CRI_ErrorCallback, NULL);
    CRIMwInitParams params;
    memset(&params, 0, sizeof(params));
    params.fps = sgMovie_IsPal50Hz_0003FA81() ? 50.0f : 59.94f;
    params.m_04 = 2;
    params.m_08 = 0;
    params.m_0C = 1;
    criMw_Init_001CFF70(&params);
}

// 0x001659BD: sgMoviePlayer_CRI's deleting destructor (compiler-generated).

// Slot 3: deletes every movie, empties the list.
// The movies are real sgMovie_CRI objects (their deleting destructor stubbed).
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x40000000} poke=0x40000000:{0|0x40100000}
// PON_TEST: poke=0x40000008:{0|0x41000000} poke=0x40100000:0 poke=0x40100008:{0x41100000|0}
// PON_TEST: poke=0x41000000:0x002ADB74 poke=0x41100000:0x002ADB74
PON_FUNC(0x001659D9) void sgMoviePlayer_CRI::StopAll() {
    SULinkNode<Movie2*>* node = m_movies.m_head;
    while (node != NULL) {
        Movie2* movie = node->m_data;
        node = node->m_next;
        if (movie)
            delete movie;
    }
    m_movies.Clear();
}

// Gives the movie's texture frame a movie texture of the frame's size (the
// frame's old data is deleted).
// PON_TEST: args=0x40000000 ret=void poke=0x40000018:0x41000000 poke=0x400000D4:{0|1|0x100}
// PON_TEST: poke=0x4100002C:{0|0x100} poke=0x41000030:{0|0x80} poke=0x4100005C:{0|0x42000000}
// PON_TEST: poke=0x42000000:0x002ADB74 stub=0x00046D5B:{0x43000000|0}
PON_FUNC(0x00165A00) void sgMovie_CRI_CreateTexture(sgMovie_CRI* movie) {
    MovieTextureFrame* frame = (MovieTextureFrame*)movie->m_18;
    u8 exclusive = movie->m_exclusive;
    s32 height = *sgMovieFrameHeight(frame);
    s32 width = *sgMovieFrameWidth(frame);
    MovieFrameData* old = frame->data;
    frame->data = (MovieFrameData*)(void*)new (SG_MOVIEPLAYER_FILE, 0x6B) sgTexture_Movie(width, height, 0, 1, exclusive);
    if (old)
        delete old;
}

// 0x00165A7D: sgTexture_Movie's deleting destructor (compiler-generated).

// Slot 2 (returns 1): every movie's status; a finished movie (with a listener)
// or a failed one ends the update. A new frame is copied into the texture
// frame's movie texture (made on first use), swizzled when the texture is.
// The CRI handle's function table points at library functions whose stubs
// read the words compared (GetStatus 0x001CFF70 stubbed with the states,
// Stop 0x001C0480, Pause 0x001D0B50); the listener's slots 6/7 are the empty
// 0x00023ECD. The thunk 0x001BF890 has no known argument count: the two
// register saves the original pushes before it are masked.
// PON_FIXTURE up: conv=thiscall ret=int poke=0x4F000108:{0|0x40000000} poke=0x40000000:{0|0x40100000}
// PON_FIXTURE up: poke=0x40000008:{0|0x41000000} poke=0x40100008:{0|0x41000000} poke=0x40100000:0
// PON_FIXTURE up: poke=0x410000C0:0x42000000 poke=0x42000000:0x42100000
// PON_FIXTURE up: poke=0x42100020:0x001CFF70 stub=0x001CFF70:{1|2|3|4} poke=0x4210001C:0x001C0480
// PON_FIXTURE up: poke=0x42100028:0x001D0B50 poke=0x41000020:{0|0x43000000}
// PON_FIXTURE up: poke=0x43000000:0x43100000 poke=0x43100018:0x00023ECD poke=0x4310001C:0x00023ECD
// PON_FIXTURE up: argmask=0x001BF890:0:0 argmask=0x001BF890:1:0 poke=0x410000C8:{0|1} poke=0x4100002C:{0|2|3}
// PON_FIXTURE up: out=0x001D0A30:1@0:{0|1} poke=0x41000058:{0|0|1} poke=0x41000040:{1|1|0}
// PON_FIXTURE up: poke=0x41000018:0x44000000 poke=0x4400005C:{0|0x45000000} poke=0x44000021:{0|0x40}
// PON_FIXTURE up: poke=0x45000000:0x002ADBB0 poke=0x45000004:{0|1|2} poke=0x45000008:{0|1|2}
// PON_FIXTURE up: poke=0x4500001C:{0|1} stub=0x00165380:0x46000000 execute=0x00157864
// PON_FIXTURE up: poke=0x0032C6AC:{1|2|4} poke=0x410000D0:0x47000000
// PON_TEST: use=up seeds=256
PON_FUNC(0x00165A99) s32 sgMoviePlayer_CRI::UpdateMovies() {
    if (m_movies.m_head == NULL)
        return 1;
    criMw_ExecServer_001BF890();
    SULinkNode<Movie2*>* next;
    for (SULinkNode<Movie2*>* node = m_movies.m_head; node != NULL; node = next) {
        next = node->m_next;
        sgMovie_CRI* movie = (sgMovie_CRI*)node->m_data;
        if (movie == NULL)
            continue;
        u32* frameBuffer = movie->m_frame;
        s32 status = movie->m_handle->vt->GetStatus(movie->m_handle);
        if (status == 3) {
            if (movie->m_20 != 0) {
                ((sgMovieListener*)movie->m_20)->OnFinished();
                return 1;
            }
        } else if (status == 4) {
            RimTrace("CRI ERROR CAUGHT. CRI messed with us. Cleaning up...\n");
            if (((MovieTextureFrame*)movie->m_18)->flags21 & 0x40) {
                ((sgMovieListener*)movie->m_20)->OnFinished();
                return 1;
            }
            movie->m_handle->vt->Stop(movie->m_handle);
            return 1;
        }
        if (movie->m_startPending)
            movie->m_handle->vt->Pause(movie->m_handle, 0);
        movie->m_startPending = 0;
        if (movie->m_soundState == 2)
            movie->soundStart();
        criMwPly_GetFrame_001D0A30(movie->m_handle, &movie->m_38);
        if (movie->m_38 != 0) {
            if (movie->m_58 == 0 && movie->m_40 > 0 && movie->m_20 != 0)
                ((sgMovieListener*)movie->m_20)->OnFrame();
            sgTexture_Movie* texture = (sgTexture_Movie*)(void*)((MovieTextureFrame*)movie->m_18)->data;
            if (texture == NULL) {
                sgMovie_CRI_CreateTexture(movie);
                texture = (sgTexture_Movie*)(void*)((MovieTextureFrame*)movie->m_18)->data;
                if (texture == NULL)
                    goto release;
            }
            {
                criMwPly_CopyFrame_001D0B50(movie->m_handle, &movie->m_38, frameBuffer);
                s32 width = texture->m_width;
                s32 height = texture->m_height;
                u8 swizzled = texture->m_1C & 1;
                u32* texels = (u32*)texture->Lock(0);
                Swizzler swizzler;
                swizzler.Set(width, height, 1);
                swizzler.SetV(0);
                u32* row = frameBuffer;
                for (s32 y = 0; y < height; y++) {
                    swizzler.SetU(0);
                    u32* src = row;
                    for (s32 x = 0; x < width; x++) {
                        if (swizzled)
                            texels[swizzler.Get2D()] = *src;
                        else
                            *(u32*)((u8*)texels + ((u8*)src - (u8*)frameBuffer)) = *src;
                        src++;
                        swizzler.IncU();
                    }
                    swizzler.IncV();
                    row += g_sgMovieWidth;
                }
                texture->Unlock(0);
            }
        release:
            criMwPly_ReleaseFrame_001D03E0(movie->m_handle);
        }
        movie->m_handle->vt->GetStatus(movie->m_handle);
    }
    return 1;
}

// Keeps NoisePilot3 and the disk manager running for `microseconds`.
static inline void sgMovie_Wait(u32 microseconds) {
    sgMovie_NP3Create_00022E10();
    g_sgMovieNP3_002EA6D8->Update_000CEFF0(1.0f, 1.0f);
    sgMovie_DiskManCreate_0002CD82();
    g_sgMovieDiskMan_002EB708->Update_000F4ECB(1);
    sgMovie_SleeperCreate_0002BEFB();
    g_sgMovieSleeper_002EB6A4->Sleep_000F0405(microseconds);
}

// Slot 1: the movie of that name, or a new one: its sound is loaded (waiting
// until it is ready), the file is started (through the handle's own slot for
// frames flagged 0x40) and the library is run until the movie plays (at most
// g_sgMovieStartTries times); it is then left paused for the first update.
// PON_FIXTURE pl: conv=thiscall args=0x40000000,{0|1},0x41000000,int ret=ptr poke=0x40000000:0x40100000
// PON_FIXTURE pl: stub=0x0003DF00:{0|0|0|0x48000000} stub=0x00046D5B:{0x42000000|0x42000000|0}
// PON_FIXTURE pl: poke=0x4F000110:{0|3} poke=0x4200002C:{0|0|1} out=0x0003E1CC:ecx@0x2C:{0|2}
// PON_FIXTURE pl: poke=0x420000C0:0x43000000 poke=0x43000000:0x43100000 poke=0x43100020:0x001CFF70
// PON_FIXTURE pl: stub=0x001CFF70:{1|1|3|4} poke=0x43100018:0x001D0DB0 poke=0x43100028:0x001D0B50
// PON_FIXTURE pl: argmask=0x001BF890:0:0 argmask=0x001BF890:1:0
// PON_FIXTURE pl: poke=0x41000021:{0|0x40} poke=0x002E16F0:{1|2|240} poke=0x002EA6D8:0x44000000
// PON_FIXTURE pl: poke=0x002EB708:0x44100000 poke=0x002EB6A4:0x44200000
// PON_TEST: use=pl seeds=256
PON_FUNC(0x00165CAE) Movie2* sgMoviePlayer_CRI::Play(const MovieString& name, s32 exclusive, MovieTextureFrame* frame,
                                                    s32 a4) {
    Movie2* found = FindMovie(name);
    if (found)
        return found;
    sgMovie_CRI* movie = new (SG_MOVIEPLAYER_FILE, 0x20C) sgMovie_CRI(this, (u8)exclusive, frame, a4);
    m_movies.AddTailValue(movie, "List_MovieList");
    if (!movie)
        return NULL;
    sgMovieString_Assign_00117708(&movie->m_name, name);
    movie->m_1C = m_movies.m_count;
    sgMovieString_Assign_00117708(&movie->m_name, name);
    movie->m_audio = GetMovieAudioByName(name.m_str);
    movie->soundLoad();
    do {
        sgMovie_Wait(1000);
    } while (movie->m_soundState == 1);
    if (frame->flags21 & 0x40)
        movie->m_handle->vt->StartFname(movie->m_handle, sgMovieString_GetBuffer_001176E6(&name, 0));
    else
        criMwPly_StartFname_001D0DB0(movie->m_handle, sgMovieString_GetBuffer_001176E6(&name, 0));
    s32 tries = 0;
    do {
        criMwPly_GetFrame_001D0A30(movie->m_handle, &movie->m_38);
        criMwPly_ReleaseFrame_001D03E0(movie->m_handle);
        criMw_ExecServer_001BF890();
        sgMovie_Wait(0x411A);
        tries++;
    } while (movie->m_handle->vt->GetStatus(movie->m_handle) == 1 && tries < g_sgMovieStartTries);
    if (tries >= g_sgMovieStartTries) {
        RimTrace("Oh shit, couldn't start the movie in time. This will go badly. Retrying\n");
    } else if (movie->m_handle->vt->GetStatus(movie->m_handle) == 4) {
        RimTrace("CRI ERROR CAUGHT. CRI messed with us. Cleaning up and retrying...\n");
    } else {
        movie->m_startPending = 1;
        movie->m_handle->vt->Pause(movie->m_handle, 1);
    }
    return movie;
}
