// SG_Texture_Xbox.h - the Xbox textures of
// Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_Texture_Xbox.cpp (0x00170337-0x001707EC).
//
// Class names are original (RTTI): sgTexture_Xbox (base sgTexture, vftable 0x002AE7D8,
// 0x3C bytes) and sgTextureCube_Xbox (base sgTextureCube, vftable 0x002AE884, 0x70
// bytes). A texture owns a D3D texture header over texel memory that is either given or
// taken from the video heap (sgGpu_*, then SXAlloc heap 2). Method and field names are
// descriptive (hypotheses).
#pragma once
#include <pon/pon.h>

#include "Matrix/xbox/Code/Graphics/XBTextureManager.h"   // XBLockedRect
#include "SG/SG_Texture.h"

// A 2D texture.
class sgTexture_Xbox : public sgTexture {
public:
    // `memory` NULL: allocated (aligned to 0x80, tiled textures to 0x4000) and cleared.
    sgTexture_Xbox(s32 width, s32 height, s32 levels, s32 format, u32 flags, u8* memory);   // 0x0017044B
    virtual ~sgTexture_Xbox();                    // 0: 0x0017033D (deleting 0x001705B8)
    virtual void Bind(s32 stage);                 // 1: 0x0017037B
    virtual u8* GetLevelData(s32 level);          // 2: 0x001705D4 (never returns for level != 0)
    virtual u8* Lock(s32 level);                  // 3: 0x001703ED
    virtual void Unlock(s32 level);               // 4: 0x00170407

    // Under the device lock: D3DTexture_LockRect / nothing (UnlockRect is empty on Xbox).
    void LockRect(s32 level, XBLockedRect* out, u32 flags);   // 0x0017038B
    void UnlockRect(s32 level);                   // 0x001703C8

    u8 m_d3d[0x14];   // 0x24: the D3D texture header (D3DResource_Register)
    u8* m_memory;     // 0x38: the given or allocated memory (m_data is it aligned)
};
PON_SIZE(sgTexture_Xbox, 0x3C);

// A cube texture: one level of six square faces in one block of memory, each face
// also a 2D texture (sgTexture_Xbox over the face's texels) with a render surface.
class sgTextureCube_Xbox : public sgTextureCube {
public:
    sgTextureCube_Xbox(s32 size, s32 format, u8* memory);   // 0x0017060F
    virtual ~sgTextureCube_Xbox();                // 0: 0x001707E8 (deleting 0x001707CC)
    virtual void Bind(s32 stage);                 // 1: 0x0017040C
    virtual u8* GetLevelData(s32 level);          // 2: 0x00170337 (the faces' memory)
    virtual sgTexture* GetFaceTexture(s32 face);  // 10: 0x0017041C
    virtual sgRenderSurface* GetFaceSurface(s32 face);   // 11: 0x00170427

    u8* m_faceData;                   // 0x24: the faces' texels (aligned)
    u8 m_d3d[0x14];                   // 0x28: the D3D cube texture header
    sgTexture_Xbox* m_faces[6];       // 0x3C
    sgRenderSurface* m_surfaces[6];   // 0x54
    u8* m_memory;                     // 0x6C: the given or allocated memory
};
PON_SIZE(sgTextureCube_Xbox, 0x70);
PON_OFFSET(sgTextureCube_Xbox, m_faces, 0x3C);
PON_OFFSET(sgTextureCube_Xbox, m_memory, 0x6C);

// Rounds `value` up to a multiple of `align` (cdecl; folded with the sound code's copies).
u32 AlignUpU32(u32 value, u32 align);   // 0x00170432
