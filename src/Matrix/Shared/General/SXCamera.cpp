// SXCamera.cpp - the game camera (embedded in the viewport), the viewport's
// projection and frustum planes, polygon clipping against the camera-space
// frustum, two random-number helpers and general helpers emitted with this file
// (0x0004B22B-0x0004CAB6, between the weapon code and AnimEd\Camera.cpp).
// See SXCamera.h and docs/findings/SXCamera.md for what is known.
//
// Float code: scalar SSE, except where MSVC kept a value on the x87 stack (CRT
// results in ST0 and expressions passed to the CRT as double); those are
// written with the x87 type so they round where the original rounds.
// `0.0f - x` (subss) and `-x` (fchs) are kept apart: they differ for x = 0.
#include "SXCamera.h"

#include <pon/crt.h>

#include "unknown/GamePointers.h"

#define SXCAMERA_FILE "Z:\\M3\\Code\\Matrix\\Shared\\General\\SXCamera.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();

extern "C" {
double cos(double x);                       // 0x001F9FF4 (config/symbols.d/VectorMath.tsv)
double tan(double x);                       // 0x001FA8D8 (config/symbols.d/SXCamera.tsv)
int rand(void);                             // 0x001F9A11 (config/symbols.d/Perlin.tsv)
double atof(const char* s);                 // 0x001FAA24 (config/symbols.d/SF_Serialiser.tsv)
int isspace(int c);
int isdigit(int c);
int strncmp(const char* a, const char* b, unsigned int n);
}
// The CRT atan and pow are called through one-jump thunks (0x001FA81C -> 0x001FA836,
// 0x001FAABC -> 0x001FAADB); results in ST0.
x87 Crt_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Crt_atan_001FA81C);
x87 Crt_pow_001FAABC(double x, double y);
PON_REF(0x001FAABC, &Crt_pow_001FAABC);

// Names an allocation for the memory tracker; an empty function in this build
// (identical-code folding: SX3Collide.cpp knows the same address as DebugDrawSweep).
void Alloc_SetName_00023ECD(void* p, const char* name);
PON_REF(0x00023ECD, &Alloc_SetName_00023ECD);

// p . plane.n + plane.d on the x87 stack, returned unrounded (other file).
x87 Plane_Distance_00023EAD(const Vec3* point, const Plane* plane);
PON_REF(0x00023EAD, &Plane_Distance_00023EAD);

PON_REF(0x00054CF9, &CCamBlender::Update_00054CF9);
PON_REF(0x0004CFA5, &CCamBlender::Blend_0004CFA5);

// The current viewport (0x000A7306 stores each new one here and at 0x002EF590).
extern SXViewport* g_viewport;
PON_REF(0x002EEC5C, &g_viewport);

// Platform interface words (struct at 0x002EEC88).
extern u32 g_platformFlags_002EED30;        // bit 0: cameras are not blended (SXCamera::Update)
PON_REF(0x002EED30, &g_platformFlags_002EED30);
extern u32 g_platformFlags_002EED68;        // passed to CCamBlender::Update_00054CF9
PON_REF(0x002EED68, &g_platformFlags_002EED68);
extern f32 g_safeScaleX_002EF260;           // screen-safe fraction of the width
PON_REF(0x002EF260, &g_safeScaleX_002EF260);
extern f32 g_safeScaleY_002EF264;           // screen-safe fraction of the height
PON_REF(0x002EF264, &g_safeScaleY_002EF264);
extern f32 g_aspect_002EF270;               // pixel aspect (0x000A7AFB)
PON_REF(0x002EF270, &g_aspect_002EF270);
extern f32 g_aspectX_002EF274;              // horizontal scale of projected points
PON_REF(0x002EF274, &g_aspectX_002EF274);
// Called with the camera after Update() unless the override returned 0
// (0x000A7AFB installs 0x000187A3).
extern void (*g_cameraPostUpdate_002EF2A8)(SXCamera* camera);
PON_REF(0x002EF2A8, &g_cameraPostUpdate_002EF2A8);

// Near plane distance for the projection matrix (another file's static,
// set by the dynamic initializer at 0x00219F75).
extern f32 g_nearZ_0032C570;
PON_REF(0x0032C570, &g_nearZ_0032C570);

// What Update() reads of the target actor.
struct CameraTarget {
    u8 m_000[0x178];
    void* m_ai;                 // 0x178: passed to the blender
};

// debugsettings+0x2FC: while set, Update() leaves the camera matrix alone.
static inline s32 DebugCameraFrozen() {
    return *(const s32*)((const u8*)g_debugSettings + 0x2FC);
}

static const f32 kDegToRad = 0x1.1df46ap-6f;  // 0.0174532924f
static const f32 kRadToDeg = 0x1.ca5dcp+5f;   // 57.2957763671875f
static const f32 kHalfPi = 0x1.921fb6p+0f;    // 1.57079637f

// ---- data ------------------------------------------------------------------------------
// Vertices of the polygon being clipped: the 3 or 4 input vertices, then the
// pool for the vertices clipping creates (up to the next referenced global,
// 0x002F3948: 18 vertices; hypothesis).
PON_DATA(0x002F3288) static ClipVertex s_clipVerts[18];

// The near distance of the last projection matrix (written only).
PON_DATA(0x002CF27C) static f32 s_projNearZ = 10.0f;

// State of Random_Next.
PON_DATA(0x002CF280) static u32 s_randState[3] = {0x45B5BF46, 0xF745DBF5, 0x870BF98B};

// Byte table of Hash_Bytes (256 random words; not a CRC table).
PON_DATA(0x002CF290) static u32 s_hashTable[256] = {
    0x00000001, 0x2C11F801, 0xDFD8F60E, 0x6C8FA2B7, 0xB573754C, 0x1522DCDD, 0x21615D3A, 0xE1B307F3,
    0x12AFA158, 0x53D18179, 0x70950126, 0x941702EF, 0x756FE824, 0x694801D5, 0x36DF4DD2, 0x63D80FAB,
    0xB8AE95B0, 0x902439F1, 0x090C6F3E, 0x2B7C6A27, 0x8344B5FC, 0x67D3C5CD, 0x22F5516A, 0x2FB00E63,
    0xFC761508, 0x87B00169, 0x27EBA056, 0x8CC0B85F, 0xE33D3ED4, 0x95DA08C5, 0x13E5C802, 0x9DD9E41B,
    0xD4577F60, 0x3DD6B7E1, 0x096AF46E, 0x1A00CD97, 0x4B10E2AC, 0x22EAAABD, 0x683F119A, 0x62D070D3,
    0xA8D034B8, 0xAA363D59, 0x58CECB86, 0x40F589CF, 0x4F630184, 0x38918BB5, 0xB85B8E32, 0x0A6A948B,
    0x9A099510, 0x402871D1, 0x11E7859E, 0xEE73CD07, 0x4142FB5C, 0x39D68BAD, 0x0FE19DCA, 0xE35B2F43,
    0x75590068, 0x66433549, 0x929182B6, 0x71EC773F, 0xBBAC3034, 0xF2BD8AA5, 0x5743A062, 0x5AB120FB,
    0x5ABFD6C0, 0xDDD867C1, 0xDC3522CE, 0xD0EC6877, 0xE106000C, 0xB7C6689D, 0xED3FF5FA, 0xC75749B3,
    0x126B7818, 0x1A75E939, 0x0546C5E6, 0x8A9C80AF, 0x48A3CAE4, 0x756D0595, 0x7060FE92, 0xA594896B,
    0x12354470, 0x896599B1, 0xDAC6CBFE, 0xCB419FE7, 0x9C44F0BC, 0xAFA9418D, 0xB87D1A2A, 0x428BC023,
    0x33229BC8, 0xC92D5929, 0xB1C19516, 0x0FBCA61F, 0xE594D194, 0x716EFC85, 0x0036A8C2, 0xD7BBCDDB,
    0x16E4DE20, 0xD10F07A1, 0x68CF812E, 0x390A7357, 0x8BAACD6C, 0x2C2E167D, 0x3E7C0A5A, 0x167F9293,
    0x3D596B78, 0x08888519, 0x9994F046, 0x0FC3E78F, 0x008A4444, 0x87526F75, 0xB0079EF2, 0x238DEE4B,
    0xCA09A3D0, 0x4ED3B191, 0xFA42425E, 0x379DE2C7, 0x1EA2961C, 0x1FC3E76D, 0x90DFC68A, 0x0279C103,
    0xF9AAE728, 0xF2666D09, 0xEF13D776, 0x92E944FF, 0x364F22F4, 0x37665E65, 0x05D6E122, 0x7131EABB,
    0x479E9580, 0x98729781, 0x4BD20F8E, 0x1612EE37, 0xCB574ACC, 0x5499B45D, 0x360B4EBA, 0x33814B73,
    0x43720ED8, 0x146610F9, 0x45514AA6, 0x0B23BE6F, 0x026E6DA4, 0xD1B9C955, 0x94676F52, 0xCE8EC32B,
    0x165EB330, 0x2F6AB971, 0x92F1E8BE, 0xC54095A7, 0xBEB3EB7C, 0x5C9E7D4D, 0x5921A2EA, 0xB45D31E3,
    0xB8C9E288, 0x5FE670E9, 0xC02049D6, 0xC42A53DF, 0x6F332454, 0x661BB045, 0x2B3C4982, 0xDF4B779B,
    0xD7C4FCE0, 0x70FB1761, 0xADD4CDEE, 0x47BDD917, 0x8C63782C, 0x8181423D, 0xFA05C31A, 0xDD947453,
    0x6A8D6238, 0x1A068CD9, 0x4413D506, 0x5374054F, 0xC5A84704, 0xB41B1335, 0x06986FB2, 0x4CCF080B,
    0xF80C7290, 0x8622B151, 0x536DBF1E, 0x21E1B887, 0xDED0F0DC, 0xB4B1032D, 0x1D5AAF4A, 0xC56E12C3,
    0x8C578DE8, 0xCBA564C9, 0xA67EEC36, 0x0837D2BF, 0x3D98D5B4, 0x1B06F225, 0xFF7EE1E2, 0x3640747B,
    0x5E301440, 0x53A08741, 0x436FBC4E, 0xC9C333F7, 0x2727558C, 0x7F5CC01D, 0xFC83677A, 0xAFF10D33,
    0x24836598, 0x3161F8B9, 0xDD748F66, 0x5B6CBC2F, 0xAD8FD064, 0x89EE4D15, 0xBBB2A012, 0xA086BCEB,
    0x1BEAE1F0, 0x69F39931, 0x764DC57E, 0x17394B67, 0x4D51A63C, 0xF273790D, 0x35A2EBAA, 0x7EE463A3,
    0xBC2BE948, 0x2B9B48A9, 0x2FC7BE96, 0x5FC9C19F, 0x3AD83714, 0x6FA02405, 0xDDB6AA42, 0xE648E15B,
    0x1DB7DBA0, 0xF55AE721, 0x4D3ADAAE, 0xB3DAFED7, 0x5FFAE2EC, 0x96A42DFD, 0xFB9C3BDA, 0x21CF1613,
    0x0F2C18F8, 0xAE705499, 0x650B79C6, 0x31C5E30F, 0x097D09C4, 0xAAAB76F5, 0x34CE0072, 0x27EDE1CB,
    0xDAD20150, 0xADD57111, 0xC229FBDE, 0x8AFF4E47, 0x448E0B9C, 0x5C5DDEED, 0x4612580A, 0x05F82483,
    0xBC1EF4A8, 0xB1C01C89, 0xF592C0F6, 0x6798207F, 0xEC494874, 0x795F45E5, 0xECFBA2A2, 0xBB9CBE3B,
};

// ---- test fixtures ---------------------------------------------------------------------
// Pointer arguments are 0x40000100 + i * 0x100000; `this` is 0x4F000100.
// "poly": a polygon of 2-4 linked vertices at 0x40100100 + 0x100 * i (x from a
// small set, the other interpolated fields random, some already clipped).
// PON_FIXTURE poly: poke=0x40100100:{0xBF800000|0x3F800000|0x3F000000|0xBF000000|0x00000000|0x40000000|0x40400000|0xC0400000} poke=0x40100104:float poke=0x40100108:float poke=0x4010010C:float poke=0x40100110:float poke=0x40100114:float
// PON_FIXTURE poly: poke=0x40100118:float poke=0x40100138:float poke=0x4010013C:float poke=0x40100154:{0|0|0|1} poke=0x4010015C:0x40100200
// PON_FIXTURE poly: poke=0x40100200:{0xBF800000|0x3F800000|0x3F000000|0xBF000000|0x00000000|0x40000000|0x40400000|0xC0400000} poke=0x40100204:float poke=0x40100208:float poke=0x4010020C:float poke=0x40100210:float poke=0x40100214:float
// PON_FIXTURE poly: poke=0x40100218:float poke=0x40100238:float poke=0x4010023C:float poke=0x40100254:{0|0|0|1} poke=0x4010025C:{0x40100300|0x40100300|0}
// PON_FIXTURE poly: poke=0x40100300:{0xBF800000|0x3F800000|0x3F000000|0xBF000000|0x00000000|0x40000000|0x40400000|0xC0400000} poke=0x40100304:float poke=0x40100308:float poke=0x4010030C:float poke=0x40100310:float poke=0x40100314:float
// PON_FIXTURE poly: poke=0x40100318:float poke=0x40100338:float poke=0x4010033C:float poke=0x40100354:{0|0|0|1} poke=0x4010035C:{0x40100400|0x40100400|0}
// PON_FIXTURE poly: poke=0x40100400:{0xBF800000|0x3F800000|0x3F000000|0xBF000000|0x00000000|0x40000000|0x40400000|0xC0400000} poke=0x40100404:float poke=0x40100408:float poke=0x4010040C:float poke=0x40100410:float poke=0x40100414:float
// PON_FIXTURE poly: poke=0x40100418:float poke=0x40100438:float poke=0x4010043C:float poke=0x40100454:{0|0|0|1} poke=0x4010045C:0
// "plane": n = (+-1 or 0.5, 0, 0 or 0.25), d from a small set including NaN.
// PON_FIXTURE plane: poke=0x40300100:{0x3F800000|0x3F800000|0x3F800000|0xBF800000|0x3F000000} poke=0x40300104:{0x00000000} poke=0x40300108:{0x00000000|0x00000000|0x3E800000} poke=0x4030010C:{0x00000000|0x3E800000|0xBE800000|0xBFC00000|0x7FC00000|0x3F800000}
// "frustum": the current viewport (0x40900000) with a 90-degree camera-space
// frustum (near 1, far 50) and the centre of the viewport argument.
// PON_FIXTURE frustum: poke=0x002EEC5C:0x40900000 poke=0x4090008C:{0x43800000|0x43964000} poke=0x40900174:0x3F3504F3 poke=0x40900178:0x00000000 poke=0x4090017C:0xBF3504F3 poke=0x40900180:0x00000000 poke=0x40900184:0xBF3504F3
// PON_FIXTURE frustum: poke=0x40900188:0x00000000 poke=0x4090018C:0xBF3504F3 poke=0x40900190:0x00000000 poke=0x40900194:0x00000000 poke=0x40900198:0xBF3504F3 poke=0x4090019C:0xBF3504F3 poke=0x409001A0:0x00000000
// PON_FIXTURE frustum: poke=0x409001A4:0x00000000 poke=0x409001A8:0x3F3504F3 poke=0x409001AC:0xBF3504F3 poke=0x409001B0:0x00000000 poke=0x409001B4:0x00000000 poke=0x409001B8:0x00000000 poke=0x409001BC:0xBF800000
// PON_FIXTURE frustum: poke=0x409001C0:0xBF800000 poke=0x409001C4:0x00000000 poke=0x409001C8:0x00000000 poke=0x409001CC:0x3F800000 poke=0x409001D0:0x42480000
// PON_FIXTURE frustum: poke=0x40000164:float poke=0x40000168:float
// "verts": input vertices at the pointer arguments 1-4.
// PON_FIXTURE verts: poke=0x40100100:{0xC1400000|0xBF800000|0x00000000|0x40400000|0x41A00000|0x3E99999A|0x7F800000} poke=0x40100104:{0xC0A00000|0x00000000|0x3F800000|0x41000000|0xBF333333} poke=0x40100108:{0xBF000000|0xC0000000|0xC1200000|0xC2C80000|0xBFC00000|0xC1F00000}
// PON_FIXTURE verts: poke=0x40100140:int poke=0x40100138:float poke=0x4010013C:float
// PON_FIXTURE verts: poke=0x40200100:{0xC1400000|0xBF800000|0x00000000|0x40400000|0x41A00000|0x3E99999A|0x7F800000} poke=0x40200104:{0xC0A00000|0x00000000|0x3F800000|0x41000000|0xBF333333} poke=0x40200108:{0xBF000000|0xC0000000|0xC1200000|0xC2C80000|0xBFC00000|0xC1F00000}
// PON_FIXTURE verts: poke=0x40200140:int poke=0x40200138:float poke=0x4020013C:float
// PON_FIXTURE verts: poke=0x40300100:{0xC1400000|0xBF800000|0x00000000|0x40400000|0x41A00000|0x3E99999A|0x7F800000} poke=0x40300104:{0xC0A00000|0x00000000|0x3F800000|0x41000000|0xBF333333} poke=0x40300108:{0xBF000000|0xC0000000|0xC1200000|0xC2C80000|0xBFC00000|0xC1F00000}
// PON_FIXTURE verts: poke=0x40300140:int poke=0x40300138:float poke=0x4030013C:float
// PON_FIXTURE verts: poke=0x40400100:{0xC1400000|0xBF800000|0x00000000|0x40400000|0x41A00000|0x3E99999A|0x7F800000} poke=0x40400104:{0xC0A00000|0x00000000|0x3F800000|0x41000000|0xBF333333} poke=0x40400108:{0xBF000000|0xC0000000|0xC1200000|0xC2C80000|0xBFC00000|0xC1F00000}
// PON_FIXTURE verts: poke=0x40400140:int poke=0x40400138:float poke=0x4040013C:float

// ---- the camera ------------------------------------------------------------------------

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0004B22B) void SXCamera_Init(SXCamera* camera) {
    memset((void*)camera, 0, sizeof(SXCamera));
    camera->fightingCam = new (SXCAMERA_FILE, 22) CFightingCam;
    Alloc_SetName_00023ECD(camera->fightingCam, "CFightingCam");
    camera->blender = new (SXCAMERA_FILE, 24) CCamBlender;
    Alloc_SetName_00023ECD(camera->blender, "CCamBlender");
    camera->m_override = NULL;
    camera->fov = 30.0f;
    camera->matrix.m[15] = 1.0f;
    camera->matrix.m[10] = 1.0f;
    camera->matrix.m[5] = 1.0f;
    camera->matrix.m[0] = 1.0f;
}

// PON_TEST: conv=thiscall ret=void seeds=256 execute=0x001101ED
// PON_TEST: poke=0x4F000144:{0|0x40100100|0x40100100} poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x40100100}
// PON_TEST: poke=0x40100278:0x40110000 poke=0x002EED30:{0|1|2|3} poke=0x4F000178:{0x40200100|0x40200100|0x40200100|0}
// PON_TEST: poke=0x002EF594:0x40800000 poke=0x408002FC:{0|0|0|1} poke=0x4F000100:{0|0|0x7C100000}
// PON_TEST: stub=0x7C100000:{0|1|2} poke=0x002EF2A8:{0|0x7C200000} stub=0x0004CFA5:{0x40300100|0x40300200}
PON_FUNC(0x0004B2F8) void SXCamera::Update() {
    if (target == NULL)
        target = g_gamePointers->playerActor;
    if (target != NULL && !(g_platformFlags_002EED30 & 1) && blender != NULL)
        blender->Update_00054CF9(((CameraTarget*)target)->m_ai, &g_platformFlags_002EED68);
    if (DebugCameraFrozen() == 0) {
        if (m_override != NULL) {
            if (!m_override(this))
                return;
        } else if (target != NULL) {
            if (!(g_platformFlags_002EED30 & 1)) {
                matrix = *blender->Blend_0004CFA5(&fov);
            } else {
                matrix = blender->m_48;
                fov = blender->m_88;
            }
            position = blender->m_38;
            return;
        }
    }
    if (g_cameraPostUpdate_002EF2A8 != NULL)
        g_cameraPostUpdate_002EF2A8(this);
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void
PON_FUNC(0x0004B3BB) void SXCamera::SetTarget(SX2Actor* actor) {
    if (actor != NULL)
        target = actor;
}

// ---- clipping --------------------------------------------------------------------------

// One Sutherland-Hodgman step: computes every vertex's distance to the plane;
// returns NULL when all are behind it, `pool` unchanged when none is.
// Otherwise walks the edges: where an edge leaves or enters, the outside end
// is copied to the pool (keeping its links) and moved to the crossing point,
// so the outside vertex stays in the list after it, marked clipped
// (Clip_RemoveClipped unlinks them). Returns the next free pool vertex.
// The viewport argument is not used.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr seeds=512 use=poly use=plane
PON_FUNC(0x0004B3C9) ClipVertex* Clip_Polygon(SXViewport* vp, ClipVertex* poly, ClipVertex* pool,
                                              const Plane* plane) {
    BOOL behind = FALSE;
    BOOL front = FALSE;
    if (poly == NULL)
        return NULL;
    ClipVertex* v = poly;
    do {
        f32 d = v->pos.y * plane->n.y + v->pos.z * plane->n.z + v->pos.x * plane->n.x + plane->d;
        v->dist = d;
        if (0.0f > d)
            behind = TRUE;
        else
            front = TRUE;
        v = v->next;
    } while (v != NULL);
    if (!front)
        return NULL;
    if (!behind)
        return pool;
    v = poly;
    do {
        ClipVertex* next = v->next;
        if (next == NULL)
            next = poly;
        if (0.0f > v->dist && 0.0f > next->dist) {
            next->clipped = TRUE;
            v->clipped = TRUE;
        } else if (!v->clipped || !next->clipped) {
            if (0.0f > v->dist) {
                v->clipped = TRUE;
                *pool = *v;
                v->next = pool;
                v = v->next;
                pool++;
                v->clipped = FALSE;
                f32 t = 0.0f - v->dist / (next->dist - v->dist);
                v->pos.x = v->pos.x - (v->pos.x - next->pos.x) * t;
                v->pos.y = v->pos.y - (v->pos.y - next->pos.y) * t;
                v->pos.z = v->pos.z - (v->pos.z - next->pos.z) * t;
                v->u = v->u - (v->u - next->u) * t;
                v->v = v->v - (v->v - next->v) * t;
                v->r = v->r - (v->r - next->r) * t;
                v->g = v->g - (v->g - next->g) * t;
                v->b = v->b - (v->b - next->b) * t;
                v->a = v->a - (v->a - next->a) * t;
            } else if (0.0f > next->dist) {
                *pool = *next;
                pool->clipped = TRUE;
                next->clipped = FALSE;
                f32 t = 0.0f - next->dist / (v->dist - next->dist);
                next->next = pool;
                next->pos.x = next->pos.x - (next->pos.x - v->pos.x) * t;
                next->pos.y = next->pos.y - (next->pos.y - v->pos.y) * t;
                next->pos.z = next->pos.z - (next->pos.z - v->pos.z) * t;
                next->u = next->u - (next->u - v->u) * t;
                next->v = next->v - (next->v - v->v) * t;
                next->r = next->r - (next->r - v->r) * t;
                next->g = next->g - (next->g - v->g) * t;
                next->b = next->b - (next->b - v->b) * t;
                next->a = next->a - (next->a - v->a) * t;
                pool++;
                if (next != poly) {
                    v = v->next;
                    if (v == NULL)
                        return pool;
                }
            }
        }
        v = v->next;
    } while (v != NULL);
    return pool;
}

// Unlinks the clipped vertices. A clipped first vertex is overwritten with the
// first unclipped one; the walk then starts from that vertex, so the copy at
// the head keeps its old successor (original behaviour).
// PON_TEST: args=0x40100100 ret=void seeds=256 use=poly
// PON_TEST: poke=0x40100154:{0|1} poke=0x40100254:{0|1} poke=0x40100354:{0|1} poke=0x40100454:0
// PON_TEST: poke=0x4010025C:{0x40100300|0x40100400} poke=0x4010035C:0x40100400 poke=0x4010045C:0
PON_FUNC(0x0004B701) void Clip_RemoveClipped(ClipVertex* poly) {
    ClipVertex* v = poly;
    if (poly->clipped) {
        do
            v = v->next;
        while (v->clipped);
        if (poly != v)
            *poly = *v;
    }
    ClipVertex* prev = v;
    do {
        if (v->clipped)
            prev->next = v->next;
        else
            prev = v;
        v = v->next;
    } while (v != NULL);
}

// Copies an input vertex into the clip buffer and unpacks its colour.
static inline void Clip_LoadVertex(ClipVertex* dst, const ScreenVertex* src) {
    *(ScreenVertex*)dst = *src;
    dst->clipped = FALSE;
    dst->r = (f32)((dst->colour >> 16) & 0xFF);
    dst->g = (f32)((dst->colour >> 8) & 0xFF);
    dst->b = (f32)(dst->colour & 0xFF);
    dst->a = (f32)(dst->colour >> 24);
}

// Clips a triangle against near, far and the four sides of the current
// viewport's camera-space frustum, then projects the result and packs the
// interpolated colours (truncated). Returns the vertex list or NULL.
// Dead code: each colour channel is masked to 0..255 (`and esi, 0xFF`, or the top
// byte after `shr 0x18`) right before `test; jge`, so the unsigned-to-float fix-ups
// (`fadd 2^32`) below can never run.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr seeds=512 use=frustum use=verts execute=0x0004B3C9,0x0004B701
// PON_TEST: dead=0x0004B775 dead=0x0004B792 dead=0x0004B7AC dead=0x0004B7C5 dead=0x0004B805 dead=0x0004B822
// PON_TEST: dead=0x0004B83C dead=0x0004B855 dead=0x0004B895 dead=0x0004B8B2 dead=0x0004B8CC dead=0x0004B8E5
PON_FUNC(0x0004B73E) ClipVertex* Clip_Triangle(SXViewport* vp, const ScreenVertex* a, const ScreenVertex* b,
                                               const ScreenVertex* c) {
    Clip_LoadVertex(&s_clipVerts[0], a);
    s_clipVerts[0].next = &s_clipVerts[1];
    Clip_LoadVertex(&s_clipVerts[1], b);
    s_clipVerts[1].next = &s_clipVerts[2];
    Clip_LoadVertex(&s_clipVerts[2], c);
    s_clipVerts[2].next = NULL;
    ClipVertex* pool = Clip_Polygon(vp, s_clipVerts, &s_clipVerts[3], &g_viewport->localPlanes[4]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[5]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[0]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[1]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[2]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    if (Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[3]) == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    for (ClipVertex* v = s_clipVerts; v != NULL; v = v->next) {
        f32 rhw = g_viewport->focal / v->pos.z;
        v->rhw = rhw;
        v->sx = v->pos.x * rhw + vp->centerX;
        v->sy = vp->centerY - v->pos.y * v->rhw;
        u32 colour = (u32)(s64)v->a;
        colour = colour << 8 | (u32)(s64)v->r;
        colour = colour << 8 | (u32)(s64)v->g;
        v->colour = colour << 8 | (u32)(s64)v->b;
    }
    return s_clipVerts;
}

// Clips a quad like Clip_Triangle, without projecting it. *passedNearFar is
// set once near and far did not reject it.
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr,ptr ret=ptr seeds=512 use=frustum use=verts execute=0x0004B3C9,0x0004B701
PON_FUNC(0x0004BA67) ClipVertex* Clip_Quad(SXViewport* vp, const ScreenVertex* a, const ScreenVertex* b,
                                           const ScreenVertex* c, const ScreenVertex* d, BOOL* passedNearFar) {
    *(ScreenVertex*)&s_clipVerts[0] = *a;
    s_clipVerts[0].clipped = FALSE;
    s_clipVerts[0].next = &s_clipVerts[1];
    *(ScreenVertex*)&s_clipVerts[1] = *b;
    s_clipVerts[1].clipped = FALSE;
    s_clipVerts[1].next = &s_clipVerts[2];
    *(ScreenVertex*)&s_clipVerts[2] = *c;
    s_clipVerts[2].clipped = FALSE;
    s_clipVerts[2].next = &s_clipVerts[3];
    *(ScreenVertex*)&s_clipVerts[3] = *d;
    s_clipVerts[3].clipped = FALSE;
    s_clipVerts[3].next = NULL;
    *passedNearFar = FALSE;
    ClipVertex* pool = Clip_Polygon(vp, s_clipVerts, &s_clipVerts[4], &g_viewport->localPlanes[4]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[5]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    *passedNearFar = TRUE;
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[0]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[1]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    pool = Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[2]);
    if (pool == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    if (Clip_Polygon(vp, s_clipVerts, pool, &g_viewport->localPlanes[3]) == NULL)
        return NULL;
    Clip_RemoveClipped(s_clipVerts);
    return s_clipVerts;
}

// ---- projection ------------------------------------------------------------------------

// Perspective matrix (right-handed, z towards the viewer); the near distance
// comes from 0x0032C570 and is remembered in s_projNearZ.
// PON_TEST: args=ptr,{0x44200000|0x43F00000|0|0x7FC00000},{0x43F00000|0x43E00000|0x3F800000},float,{0x447A0000|0x42C80000|0x3C23D70A},float
// PON_TEST: ret=void poke=0x0032C570:{0x3C23D70A|0x3F800000|0|0x41200000|0x447A0000}
PON_FUNC(0x0004BBE2) void Viewport_BuildProjection(Mat4* out, f32 width, f32 height, f32 focal, f32 farZ,
                                                   f32 aspect) {
    f32 nearZ = g_nearZ_0032C570;
    s_projNearZ = nearZ;
    out->m[0] = focal / (width * 0.5f * aspect);
    f32 q = (nearZ + farZ) / (farZ - nearZ);
    out->m[1] = 0.0f;
    out->m[2] = 0.0f;
    out->m[3] = 0.0f;
    out->m[4] = 0.0f;
    out->m[6] = 0.0f;
    out->m[7] = 0.0f;
    out->m[8] = 0.0f;
    out->m[9] = 0.0f;
    out->m[12] = 0.0f;
    out->m[13] = 0.0f;
    out->m[15] = 0.0f;
    out->m[10] = 0.0f - q;
    out->m[11] = 0.0f - q;
    out->m[14] = q * nearZ * -2.0f;
    out->m[5] = focal / (height * 0.5f);
}

// Sets the vertical half angle (degrees), the focal length in pixels that goes
// with the viewport height, and the horizontal half angle for the width.
// PON_TEST: args={0x41700000|0x41F00000|0x42B40000|0|0x7FC00000|0x3F800000},ptr,{0x3F800000|0x3FAAAAAB|0x3F59999A|0}
// PON_TEST: ret=void seeds=128 poke=0x40100148:{640|512|1|0} poke=0x4010014C:{480|448|3|0}
// PON_TEST: execute=0x001FA8D8,0x001FA81C,0x001FA836,0x001FD319
PON_FUNC(0x0004BCA5) void Viewport_SetFov(f32 vfov, SXViewport* vp, f32 aspect) {
    f32 t = (f32)tan((double)(((x87)90.0f - vfov) * (x87)kDegToRad));
    vp->vfov = vfov;
    f32 focal = (f32)vp->height * t * 0.5f;
    vp->focal = focal;
    f32 slope = focal / ((f32)vp->width * aspect) * 2.0f;
    x87 angle = Crt_atan_001FA81C((double)slope);
    vp->invFocal = 1.0f / vp->focal;
    vp->hfov = (f32)((x87)90.0f - angle * (x87)kRadToDeg);
}

// Transforms a world point into camera space and projects it to the screen
// (left unprojected when z == 0).
// PON_TEST: args=ptr,ptr,ptr ret=void seeds=128 poke=0x4000018C:float poke=0x40000164:float poke=0x40000168:float
// PON_TEST: poke=0x002EF274:{0x3F800000|0x3F59999A|0x3F8E38E4} out=0x001115A2:1@0:float out=0x001115A2:1@4:float
// PON_TEST: out=0x001115A2:1@8:{0|0x80000000|0x3F800000|0xC1200000|0x7FC00000|0x3E99999A|0x447A0000}
PON_FUNC(0x0004BD45) void Viewport_ProjectPoint(SXViewport* vp, const Vec3* point, ScreenVertex* out) {
    Mat4_TransformPoint(point, &out->pos, &vp->camera.matrix);
    if (out->pos.z != 0.0f) {
        f32 rhw = 0.0f - vp->focal / out->pos.z;
        out->rhw = rhw;
        out->sx = rhw * out->pos.x * g_aspectX_002EF274 + vp->centerX;
        out->sy = vp->centerY - out->pos.y * out->rhw;
    }
}

// ---- random numbers ------------------------------------------------------------------

// PON_TEST: ret=int seeds=64 poke=0x002CF280:int poke=0x002CF284:int poke=0x002CF288:int
PON_FUNC(0x0004BDBB) s32 Random_Next() {
    s_randState[1] += s_randState[2] ^ s_randState[0];
    s_randState[2] -= s_randState[0] ^ s_randState[1];
    s_randState[0] += s_randState[2] + s_randState[1];
    return (s16)(s_randState[2] >> 16);
}

// PON_TEST: args={0|1|-5|100|0x7FFFFFFF|0x80000000},{0|1|-5|100|0x7FFFFFFF|7} ret=int seeds=128 execute=0x0004BDBB
// PON_TEST: poke=0x002CF280:int poke=0x002CF284:int poke=0x002CF288:int
PON_FUNC(0x0004BDF5) s32 Random_Range(s32 lo, s32 hi) {
    if (hi == lo)
        return lo;
    return (u32)Random_Next() % (u32)(hi - lo) + lo;
}

// PON_TEST: args=float,{0|1|2} ret=double seeds=128 stub=0x001F9A11:{0|1|0x3FFF|0x4000|0x7FFF|0x8000|0xFFFF|0x3039}
PON_FUNC(0x0004BE19) x87 Random_Float(f32 scale, BOOL positive) {
    s32 r = rand() & 0x7FFF;
    f32 f;
    if (positive)
        f = (f32)r * 0x1p-15f;
    else
        f = (f32)(r - 0x4000) * 0x1p-14f;
    return (x87)f * scale;
}

// ---- frustum ---------------------------------------------------------------------------

// d of a world-space plane through the camera position: -(n . position),
// accumulated as ((0 - x) - y) - z.
static inline void Frustum_ToWorld(Plane* world, const SXViewport* vp) {
    world->d = ((0.0f - world->n.x * vp->camera.position.x) - world->n.y * vp->camera.position.y) -
               world->n.z * vp->camera.position.z;
}

// Rebuilds the frustum planes from the field of view and the camera: the
// camera-space planes, their world-space versions, and a second world-space
// set for the screen-safe part of the view.
// PON_TEST: args=ptr ret=void seeds=256 execute=0x00111763,0x001F9FF4,0x001FA81C,0x001FA836,0x001FD319
// PON_TEST: poke=0x40000184:{0x42340000|0x41F00000|0x42B40000|0|0xC1200000|0x7FC00000|0x3F800000}
// PON_TEST: poke=0x40000188:{0x42340000|0x41700000|0x42700000|0|0x3DCCCCCD|0x7FC00000} poke=0x40000170:float poke=0x40000174:float
// PON_TEST: poke=0x4000018C:{0x43800000|0x43200000|0x3F800000|0x7F800000} poke=0x40000148:{640|512|1|0} poke=0x4000014C:{480|448|1}
// PON_TEST: poke=0x002EF260:{0x3F666666|0x3F59999A|0x3F800000} poke=0x002EF264:{0x3F666666|0x3F800000}
// PON_TEST: poke=0x002EF270:{0x3F800000|0x3FAAAAAB|0x3F8E38E4}
// PON_TEST: poke=0x4000037C:float poke=0x40000380:float poke=0x40000384:float
// PON_TEST: poke=0x40000338:{0x3F800000|0x3F3504F3|0} poke=0x4000033C:{0|0x3F3504F3} poke=0x40000340:{0|0xBF3504F3|0x3F800000}
// PON_TEST: poke=0x40000348:{0|0xBF3504F3} poke=0x4000034C:{0x3F800000|0x3F3504F3} poke=0x40000350:{0|0x3E800000|0x3F800000}
// PON_TEST: poke=0x40000358:{0|0x3F3504F3} poke=0x4000035C:{0|0x3E800000} poke=0x40000360:{0x3F800000|0x3F3504F3|0xBF800000}
PON_FUNC(0x0004BE58) void Viewport_UpdateFrustum(SXViewport* vp) {
    f32 h = vp->hfov * kDegToRad;
    f32 v = vp->vfov * kDegToRad;
    f32 farZ = vp->farZ;
    Plane* local = vp->localPlanes;
    Plane* world = vp->worldPlanes;
    const Mat4* m = &vp->camera.matrix;
    const Vec3* pos = &vp->camera.position;

    local[4].n.z = -1.0f;
    local[4].n.y = 0.0f;
    local[4].n.x = 0.0f;
    local[4].d = 0.0f - vp->nearZ;
    local[5].n.y = 0.0f;
    local[5].n.x = 0.0f;
    local[5].n.z = 1.0f;
    local[5].d = farZ;
    local[2].n.x = 0.0f;
    local[3].n.x = 0.0f;
    local[3].n.y = (f32)cos((double)v);
    f32 sv = (f32)-cos((double)((x87)kHalfPi - v));
    local[2].n.z = sv;
    local[2].n.y = 0.0f - local[3].n.y;
    local[3].n.z = sv;
    local[3].d = 0.0f;
    local[2].d = 0.0f;
    local[0].n.x = (f32)cos((double)h);
    local[1].n.y = 0.0f;
    local[0].n.y = 0.0f;
    f32 sh = (f32)-cos((double)((x87)kHalfPi - h));
    local[1].n.z = sh;
    local[1].n.x = 0.0f - local[0].n.x;
    local[0].n.z = sh;
    local[0].d = 0.0f;
    local[1].d = 0.0f;

    Mat4_InvRotateVector(&local[3].n, &world[3].n, m);
    Mat4_InvRotateVector(&local[2].n, &world[2].n, m);
    Frustum_ToWorld(&world[3], vp);
    Frustum_ToWorld(&world[2], vp);
    Mat4_InvRotateVector(&local[0].n, &world[0].n, m);
    Mat4_InvRotateVector(&local[1].n, &world[1].n, m);
    Frustum_ToWorld(&world[0], vp);
    Frustum_ToWorld(&world[1], vp);

    // Near: the camera's -z axis through the position; far: +z, farZ away.
    world[4].n.x = 0.0f - m->m[2];
    world[4].n.y = 0.0f - m->m[6];
    world[4].n.z = 0.0f - m->m[10];
    world[4].d = ((0.0f - world[4].n.x * pos->x) - pos->y * world[4].n.y) - world[4].n.z * pos->z;
    world[5].n.x = m->m[2];
    world[5].n.y = m->m[6];
    world[5].n.z = m->m[10];
    world[5].d = ((0.0f - world[5].n.x * (pos->x - world[5].n.x * farZ)) -
                  world[5].n.y * (pos->y - world[5].n.y * farZ)) -
                 world[5].n.z * (pos->z - world[5].n.z * farZ);

    // Half angles of the screen-safe area.
    x87 qh = (x87)vp->focal / ((x87)vp->width * g_safeScaleX_002EF260 * g_aspect_002EF270);
    f32 hdeg = (f32)((x87)90.0f - Crt_atan_001FA81C((double)(qh + qh)) * (x87)kRadToDeg);
    x87 qv = (x87)vp->focal / ((x87)vp->height * g_safeScaleY_002EF264);
    x87 vdeg = Crt_atan_001FA81C((double)(qv + qv)) * (x87)kRadToDeg;
    Plane p[4] = {};
    f32 h2 = hdeg * kDegToRad;
    f32 v2 = (f32)(((x87)90.0f - vdeg) * (x87)kDegToRad);
    p[2].n.y = (f32)cos((double)v2);
    f32 sv2 = (f32)-cos((double)((x87)kHalfPi - v2));
    p[0].n.z = sv2;
    p[2].n.z = sv2;
    p[0].n.y = -p[2].n.y;
    p[3].n.x = (f32)cos((double)h2);
    f32 sh2 = (f32)-cos((double)((x87)kHalfPi - h2));
    p[1].n.z = sh2;
    p[3].n.z = sh2;
    p[1].n.x = -p[3].n.x;

    Plane* safe = vp->safePlanes;
    Mat4_InvRotateVector(&p[2].n, &safe[0].n, m);
    Mat4_InvRotateVector(&p[0].n, &safe[1].n, m);
    Frustum_ToWorld(&safe[0], vp);
    Frustum_ToWorld(&safe[1], vp);
    Mat4_InvRotateVector(&p[3].n, &safe[2].n, m);
    Mat4_InvRotateVector(&p[1].n, &safe[3].n, m);
    Frustum_ToWorld(&safe[2], vp);
    Frustum_ToWorld(&safe[3], vp);
    safe[4] = world[4];
    safe[5] = world[5];
}

// Clears a plane (out of line; nothing in the binary calls it).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004C4A1) void __thiscall Plane_Clear(Plane* plane) {
    plane->n.x = 0.0f;
    plane->n.y = 0.0f;
    plane->n.z = 0.0f;
    plane->d = 0.0f;
}

// True when the sphere (center, radius in w) is on the inner side of all
// planes: inside == true requires it to reach at least `radius` into each
// half space, false allows it to overlap by up to the radius.
// PON_TEST: args=ptr,ptr,{0|1|2|3|6|-1},bool ret=bool seeds=256 execute=0x00023EAD
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF800000|0|0x3F3504F3} poke=0x40000104:{0|0x3F800000|0xBF3504F3} poke=0x40000108:{0|0x3F800000}
// PON_TEST: poke=0x4000010C:{0|0x40A00000|0xC0A00000|0x7FC00000} poke=0x40000110:{0|0xBF800000|0x3F800000} poke=0x40000114:{0x3F800000|0}
// PON_TEST: poke=0x40000118:{0|0x3F3504F3} poke=0x4000011C:{0|0x40A00000|0xC1200000} poke=0x40000120:{0x3F800000|0} poke=0x40000124:{0|0xBF800000}
// PON_TEST: poke=0x40000128:{0|0x3F800000} poke=0x4000012C:{0|0x41200000|0xC0400000}
// PON_TEST: poke=0x40100100:{0|0x3F800000|0xC0800000|0x40400000} poke=0x40100104:{0|0x3F800000|0xC0800000|0x40400000}
// PON_TEST: poke=0x40100108:{0|0x3F800000|0xC0800000} poke=0x4010010C:{0x3F800000|0x40000000|0|0x40C00000|0x7FC00000}
PON_FUNC(0x0004C4B8) bool Planes_ContainSphere(const Plane* planes, const Vec4* sphere, s32 count, bool inside) {
    f32 limit;
    if (!inside)
        limit = 0.0f - sphere->w;
    else
        limit = sphere->w;
    for (; count > 0; count--, planes++) {
        if ((x87)limit > Plane_Distance_00023EAD((const Vec3*)sphere, planes))
            return false;
    }
    return true;
}

// The four world-space planes through the camera and the edges of a screen
// rectangle (x0, y0, x1, y1), normals pointing inwards, plus copies of the
// near and far planes.
// PON_TEST: args=ptr,ptr,ptr,{0x3F800000|0x3FAAAAAB|0x3F8E38E4|0} ret=void seeds=128
// PON_TEST: execute=0x00111763,0x001137F5,0x00113317,0x001F91A8,0x001F9AB0
// PON_TEST: poke=0x4000018C:{0x43800000|0x43964000|0x3F800000} poke=0x40000164:{0x439FC000|0x43200000|0} poke=0x40000168:{0x436FC000|0x42F00000|0}
// PON_TEST: poke=0x40100100:{0|0x42C80000|0x441FE000|0x3F000000} poke=0x40100104:{0|0x42480000|0x43EF8000}
// PON_TEST: poke=0x40100108:{0x44200000|0x43A00000|0x42C80000} poke=0x4010010C:{0x43F00000|0x43480000|0x42C80000|0x7FC00000}
// PON_TEST: poke=0x4000037C:float poke=0x40000380:float poke=0x40000384:float
// PON_TEST: poke=0x40000338:{0x3F800000|0x3F3504F3|0} poke=0x4000033C:{0|0x3F3504F3|0x7FC00000} poke=0x40000340:{0|0xBF3504F3}
// PON_TEST: poke=0x40000348:{0|0xBF3504F3} poke=0x4000034C:{0x3F800000|0x3F3504F3} poke=0x40000350:{0|0x3E800000|0xFFC00000}
// PON_TEST: poke=0x40000358:{0|0x3F3504F3} poke=0x4000035C:{0|0x3E800000} poke=0x40000360:{0x3F800000|0x3F3504F3}
PON_FUNC(0x0004C506) void Viewport_RectPlanes(SXViewport* vp, const f32* rect, Plane* out, f32 aspect) {
    f32 inv = 1.0f / (vp->focal * 0.001f);
    f32 y0 = 0.0f - (rect[1] - vp->centerY) * inv;
    f32 x1 = (rect[2] - vp->centerX) * inv * aspect;
    f32 x0 = (rect[0] - vp->centerX) * inv * aspect;
    f32 y1 = 0.0f - (rect[3] - vp->centerY) * inv;
    Vec3 d0;
    d0.x = x0;
    d0.y = y0;
    d0.z = -1000.0f;
    Vec3_Normalize(&d0);
    Vec3 d1;
    d1.x = x1;
    d1.y = y1;
    d1.z = -1000.0f;
    Vec3_Normalize(&d1);
    Vec3 axis0 = {-1.0f, 0.0f, 0.0f};
    Vec3 axis1 = {0.0f, -1.0f, 0.0f};
    Vec3 axis2 = {1.0f, 0.0f, 0.0f};
    Vec3 axis3 = {0.0f, 1.0f, 0.0f};
    Plane p[4] = {};
    Vec3_Cross(&d0, &axis0, &p[0].n);
    Vec3_Cross(&d0, &axis1, &p[1].n);
    Vec3_Cross(&d1, &axis2, &p[2].n);
    Vec3_Cross(&d1, &axis3, &p[3].n);
    Vec3_Normalize(&p[0].n);
    Vec3_Normalize(&p[1].n);
    Vec3_Normalize(&p[2].n);
    Vec3_Normalize(&p[3].n);
    const Mat4* m = &vp->camera.matrix;
    Mat4_InvRotateVector(&p[0].n, &out[0].n, m);
    Mat4_InvRotateVector(&p[1].n, &out[1].n, m);
    Mat4_InvRotateVector(&p[2].n, &out[2].n, m);
    Mat4_InvRotateVector(&p[3].n, &out[3].n, m);
    // A real multiply (mulss), not a sign flip: a NaN keeps its sign and is quieted.
    f32 minusOne = -1.0f;
    __asm__("" : "+x"(minusOne));
    for (int i = 0; i < 4; i++) {
        out[i].n.x *= minusOne;
        out[i].n.y *= minusOne;
        out[i].n.z *= minusOne;
    }
    for (int i = 0; i < 4; i++)
        Frustum_ToWorld(&out[i], vp);
    memcpy(&out[4], &vp->worldPlanes[4], 2 * sizeof(Plane));
}

// ---- general helpers ---------------------------------------------------------------

// Table-driven 32-bit hash (shift left by 8, xor the table word of the top
// byte xor the next input byte).
// PON_TEST: args=ptr,{-1|0|1|2|5|16|64} ret=int
PON_FUNC(0x0004C8BE) u32 Hash_Bytes(const u8* data, s32 length) {
    u32 h = 0;
    for (s32 i = 0; i < length; i++)
        h = h << 8 ^ s_hashTable[(data[i] ^ h >> 24) & 0xFF];
    return h;
}

// PON_TEST: args=str:|a|CFightingCam|Z:\M3\Code ret=int execute=0x0004C8BE
PON_FUNC(0x0004C8F1) u32 Hash_String(const char* s) {
    return Hash_Bytes((const u8*)s, strlen(s));
}

// PON_TEST: args=ptr ret=ptr seeds=32 poke=0x40000100:{0x0A092020|0x64636261|0|0x200D0B0C|0x2020200A}
// PON_TEST: poke=0x40000104:{0x00636261|0x20202020|0|0x0A0A0A00}
PON_FUNC(0x0004C908) const char* Text_SkipSpace(const char* s) {
    while (*s != '\0' && isspace(*s))
        s++;
    return s;
}

// PON_TEST: args=ptr ret=ptr seeds=32 execute=0x0004C908 poke=0x40000100:{0x0A626261|0x64636261|0|0x0D0A2020|0x0D616161}
// PON_TEST: poke=0x40000104:{0x0063200A|0x0A000000|0x00202020|0x09206161} poke=0x40000108:{0|0x00616120}
PON_FUNC(0x0004C928) const char* Text_SkipLine(const char* s) {
    while (*s != '\0' && *s != '\n' && *s != '\r')
        s++;
    return Text_SkipSpace(s);
}

// Skips to the first digit (a '-' on the way makes the result negative) and
// reads a decimal number.
// PON_TEST: args=str:|12|-34x|a-b56_7|x9|--3|7,ptr ret=ptr
PON_FUNC(0x0004C945) const char* Text_ParseInt(const char* s, s32* out) {
    s32 sign = 1;
    for (; *s != '\0'; s++) {
        if (isdigit(*s))
            break;
        if (*s == '-')
            sign = -1;
    }
    *out = *s - '0';
    for (s++; *s != '\0'; s++) {
        if (!isdigit(*s))
            break;
        *out = *out * 10 + (*s - '0');
    }
    *out *= sign;
    return s;
}

// Skips to the first digit or '.', converts with atof (a sign before it is
// skipped and lost) and skips the digits and dots.
// PON_TEST: args=str:|1.5|x-2.25y|..3|abc|7,ptr ret=ptr
PON_FUNC(0x0004C9AE) const char* Text_ParseFloat(const char* s, f32* out) {
    for (; *s != '\0'; s++) {
        if (isdigit(*s) || *s == '.')
            break;
    }
    *out = (f32)atof(s);
    while ((*s != '\0' && isdigit(*s)) || *s == '.')
        s++;
    return s;
}

// First position where `what` starts, or the end of the string.
// PON_TEST: args=str:|abc|xxabcx|ab,str:ab|c|abc|x ret=ptr
PON_FUNC(0x0004C9FC) const char* Text_Find(const char* s, const char* what) {
    u32 n = strlen(what);
    for (; *s != '\0'; s++) {
        if (strncmp(s, what, n) == 0)
            break;
    }
    return s;
}

// math.h `float pow(float, float)`: the CRT's double result, unrounded.
// PON_TEST: args=float,float ret=double
PON_FUNC(0x0004CA2D) x87 PowF(f32 x, f32 y) {
    return Crt_pow_001FAABC((double)x, (double)y);
}

// PON_TEST: conv=thiscall args=ptr ret=int seeds=256
// PON_TEST: poke=0x4F000100:{0|0x3F800000|0x80000000|0x7FC00000} poke=0x40000100:{0|0x3F800000|0x80000000|0x7FC00000}
// PON_TEST: poke=0x4F000104:{0|0x3F800000} poke=0x40000104:{0|0x3F800000} poke=0x4F000108:{0|0xBF800000} poke=0x40000108:{0|0xBF800000}
PON_FUNC(0x0004CA48) BOOL __thiscall Vec3_Equals(const Vec3* self, const Vec3* other) {
    return self->x == other->x && self->y == other->y && self->z == other->z;
}

// `Vec3 operator*(const Mat4&, const Vec3&)`-style: the inverse rotation of v.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr execute=0x00111E88
PON_FUNC(0x0004CA81) Vec3* Mat4::Transform_0004CA81(Vec3* result, const Vec3* v) const {
    Vec3 r;
    InvRotateVector(v, &r);
    result->x = r.x;
    result->y = r.y;
    result->z = r.z;
    return result;
}
