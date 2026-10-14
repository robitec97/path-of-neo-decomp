// RenderPlatform.h - types shared by RenderPlatform.cpp (0x000A5501-0x000A7E6B)
// and RenderFrame.cpp (0x000A7E6C-0x000A884C). File and type names are
// descriptive (no __FILE__ or RTTI names); see docs/findings/RenderPlatform.md.
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

// ---- real-time lights ------------------------------------------------------------------------------
// "rtlight" (0x1DC bytes). Copied whole by its generated operator= (0x000A63B1)
// into the shadow records.
struct RtLight {
    u32 flags;              // 0x000: 0x161 at creation, 4 spot / 8 omni, 0x200 subtractive colour,
                            //        0x8000 kept when it expires (gets 0x10000 instead)
    s32 id;                 // 0x004: matched by the light modifiers (never set here)
    Vec3 position;          // 0x008
    Vec3 target;            // 0x014
    f32 innerRange;         // 0x020: 1.0 (full intensity within it)
    f32 range;              // 0x024: intensity x 100
    u8 r, g, b;             // 0x028
    u8 m_2B;
    u32 m_2C;
    f32 cosInner;           // 0x030: 1.0 for a spot, 0.9 otherwise
    f32 cosCone;            // 0x034: cos(cone), 0.9 for an omni light
    Mat4 proj;              // 0x038: shadow projection (0x000A6320)
    Mat4 view;              // 0x078: inverse look-at from the position
    Mat4 viewProj;          // 0x0B8
    Vec3 direction;         // 0x0F8: unit (target - position)
    s32 alwaysShadow;       // 0x104: full shadow fade, and objects cast without a team test
    f32 m_108;              // 0x108
    s32 modCount;           // 0x10C: light modifiers on this light (at most 5)
    u32 m_110;
    u32 m_114[4];           // 0x114
    Plane planes[6];        // 0x124
    u32 m_184;
    u32 m_188;
    u32 m_18C[12];          // 0x18C
    s32 frame;              // 0x1BC: platform frame of the last change
    s32 life;               // 0x1C0: frames to live + 1 (<= 0: forever; 0 removes it)
    s32 zone;               // 0x1C4
    RtLight* next;          // 0x1C8
    u32 m_1CC;
    u32 m_1D0;
    u32 m_1D4;
    u32 m_1D8;

    RtLight& operator=(const RtLight& other);   // 0x000A63B1 (compiler-generated)
};
PON_SIZE(RtLight, 0x1DC);
PON_OFFSET(RtLight, proj, 0x38);
PON_OFFSET(RtLight, direction, 0xF8);
PON_OFFSET(RtLight, planes, 0x124);
PON_OFFSET(RtLight, frame, 0x1BC);

// "lightmod" (0x1C bytes): fades a light's colour (mode 0) over `frames` frames.
struct RtLightMod {
    s32 lightId;            // 0x00: the light's id
    u8 r, g, b;             // 0x04: target colour (mode 0)
    u8 m_07;
    f32 m_08;               // 0x08: target value of mode 1 (not used by the update)
    s32 frames;             // 0x0C
    s32 elapsed;            // 0x10
    s32 mode;               // 0x14
    RtLightMod* next;       // 0x18
};
PON_SIZE(RtLightMod, 0x1C);

// ---- shadows ----------------------------------------------------------------------------------------
// A pool entry (0x10 bytes; "ShadowObjectPoolPtr" holds 0x400 of them).
struct ShadowNode {
    f32 depth;              // 0x00: sort key (distance along the light)
    s32 kind;               // 0x04: 1 actor, 2 background object
    void* object;           // 0x08
    ShadowNode* next;       // 0x0C
};
PON_SIZE(ShadowNode, 0x10);

// One shadow-casting light of the frame (0x214 bytes).
struct ShadowRecord {
    f32 fade;               // 0x000: smoothed shadow strength
    s32 frames;             // 0x004: frames since it was (re)assigned
    s32 width;              // 0x008: 0x100
    s32 height;             // 0x00C: 0x100
    u8 m_010[0x1C - 0x10];
    Vec4 bounds;            // 0x01C: bounding sphere of the casters
    RtLight* light;         // 0x02C: the light (NULL: unused)
    RtLight lightCopy;      // 0x030: the light as used this frame
    s32 casterCount;        // 0x20C
    ShadowNode* casters;    // 0x210: sorted by depth
};
PON_SIZE(ShadowRecord, 0x214);
PON_OFFSET(ShadowRecord, lightCopy, 0x30);
PON_OFFSET(ShadowRecord, casters, 0x210);

// "shadowheaderptr" (0xA44 bytes, game pointers +0x1B8).
struct ShadowHeader {
    u32 m_000;
    s32 maxLights;          // 0x004: 4
    s32 activeLights;       // 0x008
    u8 m_00C[0x1E8 - 0x00C];
    ShadowRecord records[4];    // 0x1E8
    s32 poolSize;           // 0xA38: 0x400
    ShadowNode* pool;       // 0xA3C
    ShadowNode* freeList;   // 0xA40
};
PON_SIZE(ShadowHeader, 0xA44);
PON_OFFSET(ShadowHeader, records, 0x1E8);
PON_OFFSET(ShadowHeader, poolSize, 0xA38);

// The light lists live in the game pointers block (GamePointers.h, 0x1A8-0x1B8).
struct RenderLightOwner {
    u32 flags;              // 0x000: bit 0: the lights changed
    u8 m_004[0x144 - 0x004];
    struct RenderActor* playerActor;    // 0x144
    u8 m_148[0x14C - 0x148];
    struct RenderActor* actors;         // 0x14C: linked through +0x80
    u8 m_150[0x1A8 - 0x150];
    s32 lightCount;         // 0x1A8
    RtLight* lights;        // 0x1AC
    s32 m_1B0;              // 0x1B0: set to 1 when a light is added
    RtLightMod* mods;       // 0x1B4
    ShadowHeader* shadows;  // 0x1B8: "shadowheaderptr"
    u8 m_1BC[0x6BC - 0x1BC];
    u32 bgObjectCount;      // 0x6BC
    struct RenderBgObject* bgObjects[1];    // 0x6C0
};
PON_OFFSET(RenderLightOwner, lights, 0x1AC);
PON_OFFSET(RenderLightOwner, shadows, 0x1B8);
PON_OFFSET(RenderLightOwner, bgObjectCount, 0x6BC);

// ---- the viewport ("viewport", 0x4CC bytes; SXCamera.h / SX2Game.h) --------------------------
// The camera of a viewport (SXCamera.h's SXCamera, 0x7C bytes at +0x234).
struct RenderCamera {
    void* override;             // 0x00
    Mat4 matrix;                // 0x04: world -> camera
    void* target;               // 0x44
    Vec3 position;              // 0x48
    void* fightingCam;          // 0x54
    u8 m_58[0x64 - 0x58];
    f32 fov;                    // 0x64
    u8 m_68[0x78 - 0x68];
    void* blender;              // 0x78

    RenderCamera& operator=(const RenderCamera& other);   // 0x000A7ED1 (compiler-generated)
};
PON_SIZE(RenderCamera, 0x7C);

struct RenderViewport {
    Mat4 viewProj;              // 0x000
    s32 x;                      // 0x040: pixels (Viewport_SetRect)
    s32 y;                      // 0x044
    s32 width;                  // 0x048: pixels
    s32 height;                 // 0x04C
    s32 m_050;                  // 0x050: platform 0x002EF254
    s32 left;                   // 0x054
    s32 top;                    // 0x058
    s32 right;                  // 0x05C: width
    s32 bottom;                 // 0x060: height
    f32 centerX;                // 0x064: width / 2 - 0.5
    f32 centerY;                // 0x068
    f32 m_06C;                  // 0x06C: 1.0
    f32 nearZ;                  // 0x070: 0.01
    f32 farZ;                   // 0x074: 10000
    u8 m_078[0x80 - 0x78];
    f32 halfFov;                // 0x080
    u8 m_084[0x8C - 0x84];
    f32 focal;                  // 0x08C
    u8 m_090[0x94 - 0x90];
    Mat4 proj;                  // 0x094
    Mat4 m_0D4;                 // 0x0D4
    Plane worldPlanes[6];       // 0x114
    Plane localPlanes[6];       // 0x174
    Plane safePlanes[6];        // 0x1D4
    RenderCamera camera;        // 0x234
    f32 dt;                     // 0x2B0
    f32 dtScale;                // 0x2B4
    f32 dtBlendTime;            // 0x2B8
    f32 timeScale;              // 0x2BC
    f32 timeScaleTarget;        // 0x2C0
    f32 timeScaleBlendTime;     // 0x2C4
    f32 m_2C8;                  // 0x2C8: 1.0
    f32 m_2CC;                  // 0x2CC: 1.0
    f32 m_2D0;                  // 0x2D0
    u8 fixedDt;                 // 0x2D4 (SX2Game.h)
    u8 noPortals;               // 0x2D5
    u8 m_2D6[2];                // 0x2D6: not copied by operator=
    struct RenderSortNode* sortPool;        // 0x2D8: 4000 nodes (0xBB80 bytes)
    struct RenderSortNode* sortCursor;      // 0x2DC: next free node
    struct RenderSortNode** sortBuckets;    // 0x2E0: 2000 lists by depth
    u32 visibleCount;           // 0x2E4
    void* startSector;          // 0x2E8
    void* visible[100];         // 0x2EC
    struct RenderLightOwner* gamePointers;  // 0x47C
    RenderViewport* next;       // 0x480
    f32 m_484[5];               // 0x484
    struct ShadowListNode* shadowList;      // 0x498: nodes linked through +0x48
    u8 m_49C[0x4BC - 0x49C];
    void* extras;               // 0x4BC: SX3PostFX object
    s32 m_4C0;                  // 0x4C0
    s32 m_4C4;
    s32 m_4C8;

    RenderViewport();           // 0x000A68D0
    RenderViewport& operator=(const RenderViewport& other);    // 0x000A7F79 (compiler-generated)
};
PON_SIZE(RenderViewport, 0x4CC);
PON_OFFSET(RenderViewport, camera, 0x234);
PON_OFFSET(RenderViewport, sortPool, 0x2D8);
PON_OFFSET(RenderViewport, dt, 0x2B0);
PON_OFFSET(RenderViewport, gamePointers, 0x47C);
PON_OFFSET(RenderViewport, shadowList, 0x498);

// A depth-sorted draw entry (12 bytes): type 1 sorted object, 2 shadow
// receiver (bucket 0), 3 first-drawn object (bucket 1).
struct RenderSortNode {
    s32 type;
    void* object;               // 0x04
    RenderSortNode* next;       // 0x08
};
PON_SIZE(RenderSortNode, 12);

struct ShadowListNode {
    u8 m_00[0x48];
    ShadowListNode* next;       // 0x48
};

// The viewports of RenderFrame.cpp: eight render-target viewports (0x00303E28)
// and one more right after them (0x00306488).
extern RenderViewport g_renderViewports[9];

// ---- the render part of the platform interface ----------------------------------------------
// 0x1A8 bytes at 0x002EF240 (platform interface + 0x5B8); the shared render init
// (0x000A7AFB) fills it and copies it to 0x002EF3E8, where the Xbox render init
// finds the shared functions (e.g. `initBase` = 0x002EF424 = the shared init).
struct RenderCallbacks {
    s32 initArg;                // 0x000: 0x002EF240
    u8 m_004[0x0C - 0x04];
    s32 screenWidth;            // 0x00C: 400 when not set
    s32 screenHeight;           // 0x010: 100 when not set
    s32 m_014;                  // 0x014: copied to new viewports (+0x50)
    s32 displayWidth;           // 0x018: display aspect (0: the screen's)
    s32 displayHeight;          // 0x01C
    f32 safeScaleX;             // 0x020: 1.0
    f32 safeScaleY;             // 0x024: 1.0
    u8 m_028[0x30 - 0x28];
    f32 aspect;                 // 0x030: 4:3 (or 16:9) over the screen's ratio
    f32 invAspect;              // 0x034
    f32 m_038;                  // 0x038: 1e6
    void (*init)(s32 arg);      // 0x03C: 0x002EF27C
    void (*fn040)();            // 0x040: 0x000A7610 (calls fn048)
    void (*fn044)();
    void (*fn048)();
    RenderViewport* (*createViewport)(f32 fov, s32 a2, s32 a3, f32 width, f32 height);   // 0x04C
    void (*setViewportAspect)(u8 full);                                                 // 0x050
    void (*setViewportRect)(RenderViewport* vp, f32 x, f32 y, f32 w, f32 h);           // 0x054
    void (*endFrame)(u8 wait);  // 0x058
    void* fn05C;
    void (*cameraInit)(void* camera);   // 0x060: SXCamera_Init
    void* fn064;
    void* fn068;
    void* fn06C;
    void* fn070;
    void* fn074;
    s32 (*clipTriangle)(void* a, void* b, void* c);     // 0x078
    s32 (*fn07C)(s32 a);
    s32 (*fn080)(s32 a);
    void* fn084;
    void* clipQuad;             // 0x088
    void* fn08C;                // 0x08C: calls fn080
    void* fn090;                // 0x090: calls fn07C
    void* fn094;
    void* fn098;
    void* fn09C;
    u8 m_0A0[0xA8 - 0xA0];
    void (*sortBegin)(void* lib, s32 a2);       // 0x0A8
    void (*sortEnd)(void* lib, s32 a2);         // 0x0AC
    void (*sortDraw)(void* lib, void* object);  // 0x0B0
    void (*drawReceiver)(void* lib, void* object);  // 0x0B4
    void (*sortPass)(s32 pass);                 // 0x0B8
    void* fn0BC;
    void* fn0C0;
    void* fn0C4;
    void* fn0C8;
    void* fn0CC;
    u8 m_0D0[0xD4 - 0xD0];
    void* addSorted;            // 0x0D4
    void* flushSorted;          // 0x0D8
    void* fn0DC;
    u8 m_0E0[0xE4 - 0xE0];
    void (*modelLoaded)(void* model);   // 0x0E4: 0x002EF324
    void (*modelFreed)(void* model);    // 0x0E8: 0x002EF328
    u8 m_0EC[0xF4 - 0xEC];
    void* fn0F4;
    void* fn0F8;
    u8 m_0FC[0x104 - 0xFC];
    void* fn104;
    u8 m_108[0x11C - 0x108];
    void (*shadowState)(s32 a, s32 b);  // 0x11C: 0x002EF35C
    void* fn120;
    void* fn124;
    void* fn128;
    void* fn12C;
    u8 m_130[0x134 - 0x130];
    void* fn134;
    void* fn138;
    void* fn13C;
    void* fn140;
    void* fn144;
    void* fn148;
    u8 m_14C[0x16C - 0x14C];
    void* gooInit;              // 0x16C
    void* gooShutdown;          // 0x170
    u8 m_174[0x190 - 0x174];
    s32 textureOffset;          // 0x190: 0x002EF3D0
    s32 textureOffset2;         // 0x194
    u8 m_198[0x1A8 - 0x198];

    RenderCallbacks& operator=(const RenderCallbacks& other);   // 0x000A7616 (compiler-generated)
};
PON_SIZE(RenderCallbacks, 0x1A8);
PON_OFFSET(RenderCallbacks, init, 0x3C);
PON_OFFSET(RenderCallbacks, clipTriangle, 0x78);
PON_OFFSET(RenderCallbacks, sortBegin, 0xA8);
PON_OFFSET(RenderCallbacks, addSorted, 0xD4);
PON_OFFSET(RenderCallbacks, modelLoaded, 0xE4);
PON_OFFSET(RenderCallbacks, shadowState, 0x11C);
PON_OFFSET(RenderCallbacks, gooInit, 0x16C);
PON_OFFSET(RenderCallbacks, textureOffset, 0x190);

extern RenderCallbacks g_renderCallbacks;       // 0x002EF240
extern RenderCallbacks g_renderCallbacksBase;   // 0x002EF3E8
