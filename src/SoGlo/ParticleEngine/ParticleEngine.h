// ParticleEngine.h - the SoGlo particle engine's effect WADs: loading the
// particle and space warp definition WADs and the particle texture library,
// and finding definitions and their textures (0x0012CE67-0x0012D45F).
//
// File name: hypothesis (no __FILE__ string): the code is the engine's C API
// ("particleEngineGetMaterialCRC" in a message) and precedes the ParticleEffect
// TU (ParticleEffect.cpp, 0x0012D460) and SpaceWarps.cpp
// (Z:\M3\Code\SoGlo\ParticleEngine\SpaceWarps.cpp). Function and type names are
// descriptive.
#pragma once
#include <pon/pon.h>

// A particle definition in the particle WAD (fields as used here).
struct PfxDef {
    s32 version;                  // 0x000: 7
    u8 m_004[0x14 - 0x04];
    char name[0x22];              // 0x014
    s16 childId;                  // 0x036: definition spawned by this one (-1: none)
    u8 m_038[0xC8 - 0x38];
    s16 m_0C8;                    // 0x0C8: negative values become 0x7FFF on lookup
    u8 m_0CA[0x128 - 0xCA];
    PfxDef* child;                // 0x128: set on lookup from childId
    u8 m_12C[0x164 - 0x12C];
    s16 m_164;                    // 0x164: negative values become 0x7FFF on lookup
    u8 m_166[0x1DC - 0x166];
    s16 lastFrame;                // 0x1DC: last texture frame (random frames: firstFrame..)
    u8 m_1DE[0x1E0 - 0x1DE];
    s16 firstFrame;               // 0x1E0
    s16 frameMode;                // 0x1E2: > 1: always frame 0
    u8 m_1E4[0x1E8 - 0x1E4];
    u8 frames[1];                 // 0x1E8: texture indices
};
PON_OFFSET(PfxDef, childId, 0x36);
PON_OFFSET(PfxDef, m_0C8, 0xC8);
PON_OFFSET(PfxDef, child, 0x128);
PON_OFFSET(PfxDef, m_164, 0x164);
PON_OFFSET(PfxDef, lastFrame, 0x1DC);
PON_OFFSET(PfxDef, frameMode, 0x1E2);
PON_OFFSET(PfxDef, frames, 0x1E8);

// A WAD as loaded: count, offsets of the records after the offset table (-1:
// missing), the records.
struct PfxWad {
    s32 count;                    // 0x00
    s32 offsets[1];               // 0x04
};

// A texture of the particle texture library (0xE4-byte records).
struct PfxTexture {
    u8 m_00[4];
    char name[0x28];              // 0x04
    u32 crc;                      // 0x2C: material CRC
    u32 flags;                    // 0x30: 2 / 4 = the two blend types (returned as 1 / 2)
};
PON_OFFSET(PfxTexture, crc, 0x2C);
PON_OFFSET(PfxTexture, flags, 0x30);

// The particle texture library (particles\<name>_TEX.mlb, loaded by 0x000A96BA):
// records at +0x6C, count at +0x74 (the record accessor 0x000A8DD9 is the
// Louie file's movie list accessor of Overlays.h, identical code).
class PfxTextureLib {
public:
    virtual ~PfxTextureLib();     // slot 0: scalar deleting destructor
    PfxTexture* Get_000A8DD9(u32 index, s32 a2);   // index past the end: record 0
    u8 m_04[0x6C - 0x04];
    PfxTexture* textures;         // 0x6C
    u8 m_70[0x74 - 0x70];
    s32 numTextures;              // 0x74
};
PON_OFFSET(PfxTextureLib, textures, 0x6C);
PON_OFFSET(PfxTextureLib, numTextures, 0x74);

extern PfxWad* g_pfxWad;                       // 0x0030F7D8: common\effects\<name>.wad
extern PfxWad* g_pfxSpaceWarpWad;              // 0x0030F7DC: common\effects\<name>_SW.wad
extern PfxTextureLib* g_pfxTextures;           // 0x0030F7E0: particles\<name>_TEX.mlb
extern s32 g_pfxNumParticles;                  // 0x0030F7E4
extern s32 g_pfxNumSpaceWarps;                 // 0x0030F7E8
extern s32 g_pfxNumTextures;                   // 0x0030F7EC
extern s32 g_pfxLoadStage;                     // 0x0030F7F0: streamed loading: 1-3 next file, 0 idle

void Pfx_UpdateCounts();                                         // 0x0012CE67
void* Pfx_FindSpaceWarp(s32 id);                                 // 0x0012CEAD
PfxDef* Pfx_FindParticle(s32 id);                                // 0x0012CEFC
void Pfx_FreeWads();                                             // 0x0012CF9E
s32 Pfx_LoadWads(const char* effects, const char* spaceWarps, bool streamed);   // 0x0012D015
s32 Pfx_GetTextureType(s32 kind, u32 id);                        // 0x0012D2B7
u32 particleEngineGetMaterialCRC(s32 id);                        // 0x0012D3C4 (name from its message)
