// SXCamera.h - the game camera and the viewport's projection, frustum and
// clipping helpers (functions 0x0004B22B-0x0004CAB6).
//
// File: Z:\M3\Code\Matrix\Shared\General\SXCamera.cpp, the __FILE__ of the two
// allocations in SXCamera_Init (0x0004B22B), which allocates "CFightingCam"
// and "CCamBlender" (allocation names). Everything else here is named
// descriptively; interpretations marked "hypothesis" are unconfirmed.
//
// The functions from 0x0004C8BE on (string hash, text parsing, pow, Vec3 ==,
// Mat4 * Vec3) are general helpers that look like header inline functions
// emitted out of line with this file (hypothesis); they are reconstructed here
// because they lie between this file's code and AnimEd\Camera.cpp.
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

struct SX2Actor;
struct SXCamera;

// ---- AnimEd camera classes (AnimEd\Camera.cpp), as far as this file uses them ----
// AnimEd/Camera.h defines the full classes and sets ANIMED_CAMERA_CLASSES
// before it includes this header.
#ifndef ANIMED_CAMERA_CLASSES
// "CFightingCam", 0x33C bytes; constructor 0x00054865 (config/symbols.d).
class CFightingCam {
public:
    CFightingCam();
    u8 m_000[0x33C];
};
PON_SIZE(CFightingCam, 0x33C);

// "CCamBlender", 0xE0 bytes; constructor 0x0004FDD2 (config/symbols.d).
class CCamBlender {
public:
    CCamBlender();
    // Both thiscall methods of AnimEd\Camera.cpp; names are hypotheses.
    void Update_00054CF9(void* actorAI, u32* flags);    // runs the cameras for the actor
    const Mat4* Blend_0004CFA5(f32* fov);               // blended camera matrix, writes the fov

    u8 m_00[0x38];
    Vec3 m_38;          // 0x38: blended position
    u8 m_44[4];
    Mat4 m_48;          // 0x48: matrix used while the platform flag 0x002EED30 bit 0 is set
    f32 m_88;           // 0x88: fov used with m_48
    u8 m_8C[0xE0 - 0x8C];
};
PON_SIZE(CCamBlender, 0xE0);
PON_OFFSET(CCamBlender, m_48, 0x48);
#endif  // ANIMED_CAMERA_CLASSES

// ---- the camera ----------------------------------------------------------------------
// The camera of a viewport (embedded at SXViewport+0x234, 0x7C bytes). The
// platform interface's camera-init slot (0x002EF2A0) is SXCamera_Init.
struct SXCamera {
    // Optional per-frame override: when set, Update() calls it instead of using
    // the blender; a zero result skips the post-update hook.
    BOOL (*m_override)(SXCamera* camera);   // 0x00
    Mat4 matrix;                            // 0x04: world -> camera
    SX2Actor* target;                       // 0x44: defaults to the player's actor
    Vec3 position;                          // 0x48
    CFightingCam* fightingCam;              // 0x54
    u8 m_58[0x64 - 0x58];
    f32 fov;                                // 0x64: degrees (30 at start); the viewport uses half of it
    u8 m_68[0x78 - 0x68];
    CCamBlender* blender;                   // 0x78

    void Update();                          // 0x0004B2F8
    void SetTarget(SX2Actor* actor);        // 0x0004B3BB
};
PON_SIZE(SXCamera, 0x7C);
PON_OFFSET(SXCamera, target, 0x44);
PON_OFFSET(SXCamera, position, 0x48);
PON_OFFSET(SXCamera, fov, 0x64);
PON_OFFSET(SXCamera, blender, 0x78);

void SXCamera_Init(SXCamera* camera);       // 0x0004B22B

// ---- the viewport ----------------------------------------------------------------------
// "viewport" (0x4CC bytes, allocated and filled by 0x000A7306; the current one
// is at 0x002EEC5C). Only the fields this file uses are named.
struct SXViewport {
    Mat4 viewProj;              // 0x000: camera.matrix * proj (0x00041F84)
    u8 m_040[0x48 - 0x40];
    s32 width;                  // 0x048: pixels
    s32 height;                 // 0x04C
    u8 m_050[0x64 - 0x50];
    f32 centerX;                // 0x064: width / 2 - 0.5
    f32 centerY;                // 0x068: height / 2 - 0.5
    f32 m_06C;
    f32 nearZ;                  // 0x070: 0.01 at creation
    f32 farZ;                   // 0x074: 10000 at creation
    u8 m_078[0x84 - 0x78];
    f32 hfov;                   // 0x084: horizontal half angle, degrees
    f32 vfov;                   // 0x088: vertical half angle, degrees
    f32 focal;                  // 0x08C: projection scale in pixels
    f32 invFocal;               // 0x090
    Mat4 proj;                  // 0x094: Viewport_BuildProjection
    u8 m_0D4[0x114 - 0xD4];
    // Frustum planes, camera space (local) and world space. Order: +x side,
    // -x side, -y side, +y side, near, far.
    Plane worldPlanes[6];       // 0x114
    Plane localPlanes[6];       // 0x174
    // Planes of the frustum limited to the screen-safe area (0x002EF260/64);
    // order: +y, -y, +x, -x side, near, far (copies of worldPlanes[4/5]).
    Plane safePlanes[6];        // 0x1D4
    SXCamera camera;            // 0x234
    u8 m_2B0[0x4CC - 0x2B0];
};
PON_SIZE(SXViewport, 0x4CC);
PON_OFFSET(SXViewport, focal, 0x8C);
PON_OFFSET(SXViewport, proj, 0x94);
PON_OFFSET(SXViewport, worldPlanes, 0x114);
PON_OFFSET(SXViewport, localPlanes, 0x174);
PON_OFFSET(SXViewport, safePlanes, 0x1D4);
PON_OFFSET(SXViewport, camera, 0x234);

// ---- polygon clipping against the camera-space frustum ------------------------------
// A vertex as the callers pass it (0x54 bytes).
struct ScreenVertex {
    Vec3 pos;                   // 0x00: camera space
    f32 r, g, b, a;             // 0x0C: colour channels 0..255, unpacked from `colour`
    u8 m_1C[0x2C - 0x1C];
    f32 sx, sy;                 // 0x2C: screen position
    f32 rhw;                    // 0x34: focal / z
    f32 u, v;                   // 0x38: interpolated like the position
    u32 colour;                 // 0x40: 0xAARRGGBB
    u8 m_44[0x54 - 0x44];
};
PON_SIZE(ScreenVertex, 0x54);

// A vertex in the clipper's linked polygon (0x60 bytes).
struct ClipVertex : ScreenVertex {
    BOOL clipped;               // 0x54: outside the current plane
    f32 dist;                   // 0x58: signed distance to the current plane
    ClipVertex* next;           // 0x5C
};
PON_SIZE(ClipVertex, 0x60);

ClipVertex* Clip_Polygon(SXViewport* vp, ClipVertex* poly, ClipVertex* pool, const Plane* plane);  // 0x0004B3C9
void Clip_RemoveClipped(ClipVertex* poly);                                                         // 0x0004B701
ClipVertex* Clip_Triangle(SXViewport* vp, const ScreenVertex* a, const ScreenVertex* b,
                          const ScreenVertex* c);                                                   // 0x0004B73E
ClipVertex* Clip_Quad(SXViewport* vp, const ScreenVertex* a, const ScreenVertex* b, const ScreenVertex* c,
                      const ScreenVertex* d, BOOL* passedNearFar);                                  // 0x0004BA67

// ---- projection and frustum ------------------------------------------------------------
void Viewport_BuildProjection(Mat4* out, f32 width, f32 height, f32 focal, f32 farZ, f32 aspect);  // 0x0004BBE2
void Viewport_SetFov(f32 vfov, SXViewport* vp, f32 aspect);                                         // 0x0004BCA5
void Viewport_ProjectPoint(SXViewport* vp, const Vec3* point, ScreenVertex* out);                   // 0x0004BD45
void Viewport_UpdateFrustum(SXViewport* vp);                                                        // 0x0004BE58
void __thiscall Plane_Clear(Plane* plane);                                                          // 0x0004C4A1
bool Planes_ContainSphere(const Plane* planes, const Vec4* sphere, s32 count, bool inside);        // 0x0004C4B8
void Viewport_RectPlanes(SXViewport* vp, const f32* rect, Plane* out, f32 aspect);                 // 0x0004C506

// ---- random numbers ------------------------------------------------------------------
s32 SXRandom_Next();                      // 0x0004BDBB: three-word generator, returns a signed 16-bit value
s32 SXRandom_Range(s32 lo, s32 hi);       // 0x0004BDF5: lo + Next() % (hi - lo), unsigned
x87 RandomFloat(f32 scale, BOOL positive);  // 0x0004BE19: CRT rand(): [0, 1) or [-0.5, 0.5) times scale

// ---- general helpers (hypothesis: header inline functions emitted here) -------------
u32 Hash_Bytes(const u8* data, s32 length);               // 0x0004C8BE
u32 Hash_String(const char* s);                           // 0x0004C8F1
const char* Text_SkipSpace(const char* s);                // 0x0004C908
const char* Text_SkipLine(const char* s);                 // 0x0004C928
const char* Text_ParseInt(const char* s, s32* out);       // 0x0004C945
const char* Text_ParseFloat(const char* s, f32* out);     // 0x0004C9AE
const char* Text_Find(const char* s, const char* what);   // 0x0004C9FC
x87 PowF(f32 x, f32 y);                                   // 0x0004CA2D: math.h float pow
BOOL __thiscall Vec3_Equals(const Vec3* self, const Vec3* other);   // 0x0004CA48
