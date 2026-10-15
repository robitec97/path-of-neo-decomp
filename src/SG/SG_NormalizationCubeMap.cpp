// SG_NormalizationCubeMap.cpp - the normalization cube map
// (Z:\M3\Code\SG\SG_NormalizationCubeMap.cpp), 0x00165EB6-0x0016616D.
//
// Bounds (see docs/findings/SG_NormalizationCubeMap.md): the __FILE__ is used by
// the constructor (0x001660ED, line 0x19). It starts after SG_MoviePlayer.cpp's
// last function (0x00165CAE) with the texel helper, whose .bss (0x0032C6BC)
// follows the movie player's, and ends with the deleting destructor
// (0x00166152); the particle element code follows at 0x0016616E. .rdata
// 0x002ADCC4-0x002ADCF7 (the vftable, the __FILE__), .data 0x002E1710 (0.5).
// The functions are in link order.
#include <pon/pon.h>

#include "unknown/Vec3.h"

#define SG_NORMALIZATIONCUBEMAP_FILE "Z:\\M3\\Code\\SG\\SG_NormalizationCubeMap.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B); `throw()`: null-checked as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// =====================================================================================
// Externals
// =====================================================================================
// A face of the cube texture (an sgTexture_Xbox, vftable 0x002AE7D8; SG_Texture.cpp;
// the slots used here).
class sgCubeFace {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual u32* Lock(s32 level);    // 3 (+0x0C)
    virtual void Unlock(s32 level);  // 4 (+0x10)
    s32 m_width;                     // 0x04
    s32 m_height;                    // 0x08
};

// The cube texture (RTTI sgTextureCube_Xbox, vftable 0x002AE884, 0x70 bytes;
// SG_Texture.cpp). Its constructor is mapped in config/symbols.d/SG_NormalizationCubeMap.tsv.
class sgTextureCube_Xbox {
public:
    sgTextureCube_Xbox(u32 size, s32 a2, s32 a3);   // 0x0017060F (a2 = a3 = 0: a cube)
    virtual ~sgTextureCube_Xbox();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual sgCubeFace* GetFace(s32 face);   // 10 (+0x28): 0x0017041C
    u8 m_04[0x70 - 0x04];
};
PON_SIZE(sgTextureCube_Xbox, 0x70);

// suSafeDelete for polymorphic types (the folded instance, SU_DataSet.h).
void suSafeDeleteCube_00114D44(sgTextureCube_Xbox*& p);
PON_REF(0x00114D44, &suSafeDeleteCube_00114D44);

// The XDK's xgraphics.h Swizzler (layout and inline helpers as in MG_Display.h;
// Set is the out-of-line copy 0x00157864 of MG_Display.cpp).
struct Swizzler {
    u32 m_width, m_height, m_depth;
    u32 m_maskU, m_maskV, m_maskW;
    u32 m_u, m_v, m_w;
    void Set(u32 width, u32 height, u32 depth);   // 0x00157864
    void SetU(u32 u) { m_u = u; }
    void SetV(u32 v) { m_v = v; }
    void SetW(u32 w) { m_w = w; }
    void IncU() { m_u = (m_u - m_maskU) & m_maskU; }
    void IncV() { m_v = (m_v - m_maskV) & m_maskV; }
    u32 Get2D() const { return m_u | m_v; }
};
PON_SIZE(Swizzler, 0x24);
PON_REF(0x00157864, &Swizzler::Set);

// =====================================================================================
// The class and its data
// =====================================================================================
// RTTI sgNormalizationCubeMap (vftable 0x002ADCC8, one slot); mgDisplayGame
// makes it (MG_Display.cpp, size 0x002E1224) and rebuilds it after a movie.
class sgNormalizationCubeMap {
public:
    sgNormalizationCubeMap(u32 size);              // 0x001660ED
    virtual ~sgNormalizationCubeMap();             // 0: 0x00166000 (deleting 0x00166152)
    void Build();                                  // 0x00166011: fills the six faces

    sgTextureCube_Xbox* m_cube;                         // 0x04
};
PON_SIZE(sgNormalizationCubeMap, 8);

// Texel spacing of the face being built: 1 / (width - 1).
PON_DATA(0x0032C6BC) f32 g_sgNcmTexelScale;
// The offset that centres the texel coordinates (0.5).
PON_DATA(0x002E1710) f32 g_sgNcmCentre = 0.5f;

// =====================================================================================
// Functions
// =====================================================================================
// The colour of texel (x, y) of `face` (a static helper; /GL passes the face in
// EAX, config/custom_conventions.d): the direction from the cube's centre
// through the texel, normalized, packed as 0xFFrrggbb with each component
// mapped from [-1, 1] by c * 127 + 128 (x87, truncated).
// PON_TEST: args={0|1|2|3|4|5|6},{0|1|3|63},{0|2|63} ret=int poke=0x0032C6BC:{0x3F800000|0x3C820821|0x3E2AAAAB}
// PON_TEST: poke=0x002E1710:{0x3F000000|0x3F000000|0}
PON_FUNC(0x00165EB6) u32 sgNcm_Texel(s32 face, s32 x, s32 y) {
    f32 u = (f32)x * g_sgNcmTexelScale - g_sgNcmCentre;
    f32 v = (f32)y * g_sgNcmTexelScale - g_sgNcmCentre;
    Vec3 dir;
    dir.x = u;
    dir.y = v;
    dir.z = 0.0f;
    switch (face) {
    case 0:   // +x
        dir.x = 0.5f;
        dir.y = 0.0f - v;
        dir.z = 0.0f - u;
        break;
    case 1:   // -x
        dir.x = -0.5f;
        dir.y = 0.0f - v;
        dir.z = u;
        break;
    case 2:   // +y
        dir.y = 0.5f;
        dir.z = v;
        break;
    case 3:   // -y
        dir.y = -0.5f;
        dir.z = 0.0f - v;
        break;
    case 4:   // +z
        dir.y = 0.0f - v;
        dir.z = 0.5f;
        break;
    case 5:   // -z
        dir.x = 0.0f - u;
        dir.y = 0.0f - v;
        dir.z = -0.5f;
        break;
    }
    dir.Normalize_00023E46();
    s32 r = (s32)((x87)dir.x * 127.0f + 128.0f);
    s32 g = (s32)((x87)dir.y * 127.0f + 128.0f);
    s32 b = (s32)((x87)dir.z * 127.0f + 128.0f);
    return 0xFF000000 | (r << 16) | (g << 8) | b;
}

// The cube is deleted through suSafeDelete.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00166000) sgNormalizationCubeMap::~sgNormalizationCubeMap() {
    suSafeDeleteCube_00114D44(m_cube);
}

// Fills the six faces, texel by texel in swizzled order.
// The texture and face objects are poked with distinct vftables whose slots
// read their arguments (the face slot stubbed); the texel helper is stubbed.
// PON_FIXTURE b: conv=thiscall ret=void poke=0x4F000104:{0|0x40000000} poke=0x40000000:0x002AE884
// PON_FIXTURE b: stub=0x0017041C:0x41000000 poke=0x41000000:0x002AE7D8 poke=0x41000004:{1|2|4}
// PON_FIXTURE b: poke=0x41000008:{1|2|3|0} stub=0x001703ED:0x42000000 execute=0x00157864
// PON_TEST: use=b seeds=128
PON_FUNC(0x00166011) void sgNormalizationCubeMap::Build() {
    sgTextureCube_Xbox* cube = m_cube;
    if (!cube)
        return;
    for (s32 face = 0; face < 6; face++) {
        sgCubeFace* surface = cube->GetFace(face);
        s32 width = surface->m_width;
        s32 height = surface->m_height;
        g_sgNcmTexelScale = 1.0f / (f32)(width - 1);
        u32* texels = surface->Lock(0);
        Swizzler swizzler;
        swizzler.Set(width, height, 0);
        swizzler.SetW(0);
        swizzler.SetV(0);
        for (s32 y = 0; y < height; y++) {
            swizzler.SetU(0);
            for (s32 x = 0; x < width; x++) {
                texels[swizzler.Get2D()] = sgNcm_Texel(face, x, y);
                swizzler.IncU();
            }
            swizzler.IncV();
        }
        surface->Unlock(0);
    }
}

// The cube texture is made at `size` ("GPU: NormalizationCubeMap"), then filled.
// PON_TEST: conv=thiscall args=int ret=ptr stub=0x00046D5B:{0|0x40000000}
PON_FUNC(0x001660ED) sgNormalizationCubeMap::sgNormalizationCubeMap(u32 size) : m_cube(NULL) {
    m_cube = new (SG_NORMALIZATIONCUBEMAP_FILE, 0x19) sgTextureCube_Xbox(size, 0, 0);
    Build();
}

// 0x00166152: the deleting destructor (compiler-generated,
// config/generated_functions.d/SG_NormalizationCubeMap.tsv).
