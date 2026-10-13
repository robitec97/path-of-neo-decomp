// ParticleEngine.cpp - the SoGlo particle engine's effect WADs (0x0012CE67-0x0012D45F).
//
// Bounds (observed): rimRunTime.cpp ends with the RIM run-time object's
// constructor at 0x0012CE66. This code's strings ("SPACEWARP %d NOT IN WAD" ..
// "ERROR: Effect (%d) does not exist", 0x002A75D8-0x002A7723) and .bss
// (0x0030F7D8-0x0030F7F3) follow rimRunTime.cpp's; the next TU (ParticleEffect.cpp,
// 0x0012D460: its .rdata starts with the FLT_EPSILON / FLT_MAX / pi triplet at
// 0x002A7724, its .data with the random seeds at 0x002D7D44) begins with the
// engine's emitter list helper. No __FILE__ string: the file name is a
// hypothesis (findings/ParticleEngine.md).
//
// The particle WAD and the space warp WAD are a count, an offset table (-1:
// missing) and the records; the texture library is a material library object.
// The platform interface gets the texture library after loading (0x002EF3A8)
// and before freeing (0x002EF3A4).
#include "ParticleEngine.h"

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include <pon/crt.h>

extern "C" int sprintf(char* buffer, const char* format, ...);   // CRT 0x001FA2C8

// ---- globals ---------------------------------------------------------------------------
PON_DATA(0x0030F7D8) PfxWad* g_pfxWad;
PON_DATA(0x0030F7DC) PfxWad* g_pfxSpaceWarpWad;
PON_DATA(0x0030F7E0) PfxTextureLib* g_pfxTextures;
PON_DATA(0x0030F7E4) s32 g_pfxNumParticles;
PON_DATA(0x0030F7E8) s32 g_pfxNumSpaceWarps;
PON_DATA(0x0030F7EC) s32 g_pfxNumTextures;
PON_DATA(0x0030F7F0) s32 g_pfxLoadStage;

// ---- externals -------------------------------------------------------------------------
// The level's files (SX2Game.cpp's declarations).
bool File_Exists_00157291(const char* name, bool inWad);
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x00157291, &File_Exists_00157291);
PON_REF(0x001576CD, &File_Incbin_001576CD);
// Loads a material library (path, 3, 7, 0 here).
PfxTextureLib* MaterialLib_Load_000A96BA(const char* path, s32 a2, s32 a3, s32 a4);
PON_REF(0x000A96BA, &MaterialLib_Load_000A96BA);
PON_REF(0x000A8DD9, &PfxTextureLib::Get_000A8DD9);
// The particle generator's random numbers (ParticleEffect.cpp).
u32 Pfx_Rand_0012D4BA();
PON_REF(0x0012D4BA, &Pfx_Rand_0012D4BA);
// The platform's texture library hooks (XBRender.cpp: 0x00166302 / 0x001662DA).
extern PfxTextureLib* (*g_pfnPfxTexturesFree_002EF3A4)(PfxTextureLib* lib);
extern PfxTextureLib* (*g_pfnPfxTexturesLoaded_002EF3A8)(PfxTextureLib* lib);
PON_REF(0x002EF3A4, &g_pfnPfxTexturesFree_002EF3A4);
PON_REF(0x002EF3A8, &g_pfnPfxTexturesLoaded_002EF3A8);
// GamePointers +4: the frame counter ("not in WAD" is only reported in the
// first 30 frames).
struct PfxGamePointers {
    u8 m_00[4];
    s32 frame;                    // 0x04
};
extern PfxGamePointers* g_pfxGamePointers;
PON_REF(0x002EEC54, &g_pfxGamePointers);

// MSVC's float-to-int conversion (__ftol2): the low 32 bits of the 64-bit truncation.
inline s32 Pfx_Ftol(x87 value) {
    return (s32)(s64)value;
}

// ---- test fixtures ---------------------------------------------------------------------
// "wads": the particle WAD 0x40600000 (3 entries: 0 at 0x40600020, 1 missing,
// 2 at 0x40600410; child links 0 -> none or 1 (missing), 2 -> none or 0) and
// the space warp WAD 0x40700000 (2 entries: 0 missing, 1 at +0); the frame
// counter (GamePointers 0x40900000 +4) below or above 30.
// PON_FIXTURE wads: poke=0x0030F7D8:{0x40600000|0x40600000|0} poke=0x0030F7DC:{0x40700000|0x40700000|0}
// PON_FIXTURE wads: poke=0x0030F7E4:{3|3|3|0} poke=0x0030F7E8:{2|2|1|0}
// PON_FIXTURE wads: poke=0x40600000:3 poke=0x40600004:0x10 poke=0x40600008:-1 poke=0x4060000C:0x400
// PON_FIXTURE wads: poke=0x40600020:{7|7|7|6} poke=0x40600054:{0xFFFF0000|0x00010000} poke=0x406000E8:{0x8000|0x7000|0xFFFF|0}
// PON_FIXTURE wads: poke=0x40600184:{0xFFFF|0x1234|0} poke=0x40600410:{7|7|8}
// PON_FIXTURE wads: poke=0x40600444:{0x00000000|0xFFFF0000} poke=0x406004D8:{0x8000|0x7000} poke=0x40600574:{0xFFFF|1}
// PON_FIXTURE wads: poke=0x40700000:2 poke=0x40700004:-1 poke=0x40700008:0
// PON_FIXTURE wads: poke=0x002EEC54:0x40900000 poke=0x40900004:{0|29|30|100}
// "tex": the texture library 0x40800000 (records at 0x40810000, 0xE4 bytes)
// and the frames of definition 0 (lastFrame, firstFrame, frameMode, frames).
// PON_FIXTURE tex: poke=0x0030F7E0:{0x40800000|0x40800000|0x40800000|0} stub=0x000A8DD9:{0x40810000|0x408100E4|0}
// PON_FIXTURE tex: poke=0x40810030:{0|2|4|6} poke=0x40810114:{0|4} poke=0x4081002C:int poke=0x40811110:int
// PON_FIXTURE tex: poke=0x406001FC:{5|1|0|0x10} poke=0x40600200:{0x00010002|0x00020001|0x00000000|0xFFFF0003}
// PON_FIXTURE tex: poke=0x40600208:0x44332211 poke=0x4060020C:0x88776655 poke=0x40600210:0xCCBBAA99

// ---- the WADs --------------------------------------------------------------------------
// PON_TEST: ret=void use=wads use=tex poke=0x40800074:int
PON_FUNC(0x0012CE67) void Pfx_UpdateCounts() {
    g_pfxNumParticles = 0;
    g_pfxNumSpaceWarps = 0;
    g_pfxNumTextures = 0;
    if (g_pfxWad != NULL)
        g_pfxNumParticles = g_pfxWad->count;
    if (g_pfxSpaceWarpWad != NULL)
        g_pfxNumSpaceWarps = g_pfxSpaceWarpWad->count;
    if (g_pfxTextures != NULL)
        g_pfxNumTextures = g_pfxTextures->numTextures;
}

// The space warp definition `id` (NULL: none; a missing one is reported in the
// first 30 frames).
// PON_TEST: args={-1|0|1|2} ret=ptr use=wads
PON_FUNC(0x0012CEAD) void* Pfx_FindSpaceWarp(s32 id) {
    if (g_pfxSpaceWarpWad == NULL)
        return NULL;
    if (id >= 0 && id < g_pfxNumSpaceWarps) {
        s32 offset = g_pfxSpaceWarpWad->offsets[id];
        if (offset != -1)
            return (u8*)g_pfxSpaceWarpWad + offset + 4 + g_pfxNumSpaceWarps * 4;
        if (g_pfxGamePointers->frame < 30)
            RimTrace("SPACEWARP %d NOT IN WAD\n", id);
    }
    return NULL;
}

// The particle definition `id` (version 7); fixes up two limits and links the
// child definition (recursively).
// PON_TEST: args={-1|0|1|2|3} ret=ptr use=wads
PON_FUNC(0x0012CEFC) PfxDef* Pfx_FindParticle(s32 id) {
    if (g_pfxWad == NULL)
        return NULL;
    if (id >= 0 && id < g_pfxNumParticles) {
        s32 offset = g_pfxWad->offsets[id];
        if (offset == -1) {
            if (g_pfxGamePointers->frame >= 30)
                return NULL;
            RimTrace("PARTICLE %d NOT IN WAD\n", id);
            return NULL;
        }
        PfxDef* def = (PfxDef*)((u8*)g_pfxWad + offset + 4 + g_pfxNumParticles * 4);
        if (def->m_0C8 < 0)
            def->m_0C8 = 0x7FFF;
        if (def->m_164 < 0)
            def->m_164 = 0x7FFF;
        if (def->version == 7) {
            if (def->childId != -1)
                def->child = Pfx_FindParticle(def->childId);
            else
                def->child = NULL;
            return def;
        }
        RimTrace("PARTICLE VERSION ERROR %s\n", def->name);
    }
    return NULL;
}

// PON_TEST: ret=void use=wads poke=0x0030F7E0:{0x40800000|0x40800000|0} poke=0x40800000:0x40880000
// PON_TEST: poke=0x40880000:0x00126C78 poke=0x002EF3A4:{0|0x7C100000} stub=0x7C100000:{0x40800000|0}
// PON_TEST: poke=0x002EFB0C:0x0004696D
PON_FUNC(0x0012CF9E) void Pfx_FreeWads() {
    if (g_pfnPfxTexturesFree_002EF3A4 != NULL && g_pfxTextures != NULL)
        g_pfxTextures = g_pfnPfxTexturesFree_002EF3A4(g_pfxTextures);
    g_pfxNumParticles = 0;
    g_pfxNumSpaceWarps = 0;
    g_pfxNumTextures = 0;
    if (g_pfxWad != NULL) {
        g_pfnFree(g_pfxWad);
        g_pfxWad = NULL;
    }
    if (g_pfxSpaceWarpWad != NULL) {
        g_pfnFree(g_pfxSpaceWarpWad);
        g_pfxSpaceWarpWad = NULL;
    }
    if (g_pfxTextures != NULL) {
        delete g_pfxTextures;
        g_pfxTextures = NULL;
    }
}

// Loads the effect WADs of a level (the platform's "PFX WADS" hook,
// 0x002EF3DC): common\effects\<effects>.wad, common\effects\<spaceWarps>_SW.wad
// and particles\<effects>_TEX.mlb. Streamed loading loads one file per call
// (stage 0x0030F7F0) once all three exist; false while a file fails to load or
// when WADs are loaded and no streamed load is in progress. A streamed call
// whose files do not all exist returns true without loading anything.
// PON_TEST: args=ptr,ptr,{0|1|0x100|0x101} ret=int seeds=128 poke=0x40000100:0x00616161 poke=0x40100100:0x00626262
// PON_TEST: poke=0x0030F7D8:{0|0|0|0x40600000} poke=0x0030F7DC:{0|0|0x40700000} poke=0x0030F7E0:{0|0|0|0x40800000}
// PON_TEST: poke=0x0030F7F0:{0|0|1|2|3|0} poke=0x40600000:int poke=0x40700000:int poke=0x40800074:int
// PON_TEST: stub=0x00157291:{0|1|1|1} stub=0x001576CD:{0x40600000|0x40700000|0}
// PON_TEST: stub=0x000A96BA:{0x40800000|0x40800000|0} poke=0x002EF3A8:{0|0x7C100000} stub=0x7C100000:0x40880000
PON_FUNC(0x0012D015) s32 Pfx_LoadWads(const char* effects, const char* spaceWarps, bool streamed) {
    char tex[256];
    char wad[256];
    char spaceWarpWad[256];
    if ((g_pfxWad != NULL || g_pfxSpaceWarpWad != NULL || g_pfxTextures != NULL) && g_pfxLoadStage == 0)
        return 0;
    memset(wad, 0, sizeof(wad));
    sprintf(wad, "common\\effects\\%s.wad", effects);
    memset(spaceWarpWad, 0, sizeof(spaceWarpWad));
    sprintf(spaceWarpWad, "common\\effects\\%s_SW.wad", spaceWarps);
    memset(tex, 0, sizeof(tex));
    sprintf(tex, "particles\\%s_TEX.mlb", effects);
    if (!streamed) {
        RimTrace("loading %s\n", wad);
        if (File_Exists_00157291(wad, true))
            g_pfxWad = (PfxWad*)File_Incbin_001576CD(wad, true, false);
        RimTrace("loading %s\n", spaceWarpWad);
        if (File_Exists_00157291(spaceWarpWad, true))
            g_pfxSpaceWarpWad = (PfxWad*)File_Incbin_001576CD(spaceWarpWad, true, false);
        RimTrace("loading %s\n", tex);
        g_pfxTextures = MaterialLib_Load_000A96BA(tex, 3, 7, 0);
        if (g_pfxTextures == NULL)
            return 0;
    } else {
        if (g_pfxLoadStage == 0 && File_Exists_00157291(wad, true) && File_Exists_00157291(spaceWarpWad, true) &&
            File_Exists_00157291(tex, true)) {
            g_pfxLoadStage = 1;
            RimTrace("loading %s\n", wad);
        }
        if (g_pfxLoadStage == 1) {
            g_pfxWad = (PfxWad*)File_Incbin_001576CD(wad, true, true);
            if (g_pfxWad == NULL)
                return 0;
            g_pfxLoadStage = 2;
            RimTrace("loading %s\n", spaceWarpWad);
        }
        if (g_pfxLoadStage == 2) {
            g_pfxSpaceWarpWad = (PfxWad*)File_Incbin_001576CD(spaceWarpWad, true, true);
            if (g_pfxSpaceWarpWad == NULL)
                return 0;
            g_pfxLoadStage = 3;
            RimTrace("loading %s\n", tex);
        }
        if (g_pfxLoadStage == 3) {
            g_pfxTextures = MaterialLib_Load_000A96BA(tex, 3, 7, 0);
            if (g_pfxTextures == NULL)
                return 0;
            g_pfxLoadStage = 0;
            RimTrace("\n");
        }
    }
    Pfx_UpdateCounts();
    if (g_pfnPfxTexturesLoaded_002EF3A8 != NULL && g_pfxTextures != NULL)
        g_pfxTextures = g_pfnPfxTexturesLoaded_002EF3A8(g_pfxTextures);
    return 1;
}

// The blend type (0, 1, 2 from texture flags 2 / 4) of a texture: kind 0 the
// definition's texture, 1 the same with a random frame between firstFrame and
// lastFrame, else `id` is the texture index.
// PON_TEST: args={0|1|0|1|2},{0|0|0|1|2|0x18} ret=int seeds=256 use=wads use=tex execute=0x0012CEFC
// PON_TEST: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x7FFFFFFF|0xAAAAAAAA}
PON_FUNC(0x0012D2B7) s32 Pfx_GetTextureType(s32 kind, u32 id) {
    if (g_pfxWad == NULL || g_pfxTextures == NULL)
        return 0;
    u32 index;
    if (kind == 0) {
        PfxDef* def = Pfx_FindParticle(id);
        if (def == NULL)
            return 0;
        if (def->frameMode > 1)
            index = def->frames[0];
        else
            index = def->frames[def->firstFrame];
    } else if (kind == 1) {
        PfxDef* def = Pfx_FindParticle(id);
        if (def == NULL)
            return 0;
        if (def->frameMode > 1) {
            index = def->frames[0];
        } else {
            s32 first = def->firstFrame;
            u32 r = Pfx_Rand_0012D4BA();
            x87 scaled = (x87)r * (s32)(def->lastFrame - first) * (x87)-2.3283064e-10f;
            index = def->frames[first - Pfx_Ftol(scaled)];
        }
    } else {
        index = id;
    }
    PfxTexture* texture = g_pfxTextures->Get_000A8DD9(index, 0);
    if (texture == NULL) {
        RimTrace("ERROR: Texture (%d) does not exist in WAD\n", (index - 8) >> 3);
        return 0;
    }
    if (texture->flags & 2)
        return 1;
    if (texture->flags & 4)
        return 2;
    return 0;
}

// The material CRC of a particle definition's texture.
// PON_TEST: args={0|0|1|2|3} ret=int seeds=128 use=wads use=tex execute=0x0012CEFC
PON_FUNC(0x0012D3C4) u32 particleEngineGetMaterialCRC(s32 id) {
    if (g_pfxWad == NULL || g_pfxTextures == NULL)
        return 0;
    PfxDef* def = Pfx_FindParticle(id);
    if (def == NULL) {
        RimTrace("ERROR: Effect (%d) does not exist\n", id);
        return 0;
    }
    u32 index = def->frameMode > 1 ? def->frames[0] : def->frames[def->firstFrame];
    PfxTexture* texture = g_pfxTextures->Get_000A8DD9(index, 0);
    if (texture == NULL) {
        RimTrace("ERROR: Texture (%d) does not exist in WAD\n", (index - 8) >> 3);
        return 0;
    }
    RimTrace("particleEngineGetMaterialCRC: Particle (%s) Material (%s) Material CRC (0x%x)\n", def->name,
             texture->name, texture->crc);
    return texture->crc;
}
