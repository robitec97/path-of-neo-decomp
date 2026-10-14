// Level3D2.cpp - the level ("3D2-File") and background-object code that follows
// SX3HeightMap.cpp (0x000C0617-, up to the CNP3MixMan / CIMS code at 0x000C78CC).
// File and directory names are unknown (a hypothesis after the "Loading
// 3D2-File %s" / "Freeing 3D2-File %s" messages); see docs/findings/Level3D2.md.
//
// Bounds: its .rdata starts with its own FLT_EPSILON / FLT_MAX / pi triple
// (0x0028986C, after SX3HeightMap.cpp's path and labels), followed by "Loading
// 3D2-File %s", "BGobjexheader", "gAnimHeaderCache", "activecolobj", RIM and
// clipping messages, "PlayDoorSound()" and "HidePos" strings.
//
// Reconstructed so far: 0x000C0617-0x000C1548 (19 functions); 0x000C1549-0x000C78CB
// are not done yet (see the findings).
#include <pon/pon.h>
#include <pon/crt.h>

#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

extern "C" {
int sprintf(char* buffer, const char* format, ...);
char* strcpy(char* dst, const char* src);
int rand(void);
double sqrt(double x);
}

void RimTrace(const char* format, ...);   // 0x00117227
PON_REF(0x00117227, &RimTrace);
void SXAlloc_SetThreadHeap(int heap, u8 flag);   // 0x0004655D (SXAlloc.cpp)
PON_REF(0x0004655D, &SXAlloc_SetThreadHeap);

// ---- the platform and game globals as this file uses them -----------------------------------------
typedef void* (*Level_AllocFn)(u32 size, const char* name);
typedef void (*Level_FreeFn)(void* p);
extern Level_AllocFn g_levelAlloc_002EFB00;   // the platform's named allocation callback (SXAlloc_AllocNamed)
extern Level_FreeFn g_levelFree_002EFB0C;     // the platform's free callback
PON_REF(0x002EFB00, &g_levelAlloc_002EFB00);
PON_REF(0x002EFB0C, &g_levelFree_002EFB0C);

struct LevelZone {                // an actor's zone (SX2Actor +0x1A0)
    u8 m_00[0xCC];
    s32 m_reverb;                 // 0xCC: 0-6
    u8 m_D0[4];
    s32 m_reverbLevel;            // 0xD4: percent
};
struct LevelActor {
    u8 m_000[0xCC];
    Vec3 m_pos;                   // 0xCC
    u8 m_0D8[0x1A0 - 0xD8];
    LevelZone* m_zone;            // 0x1A0
};
// A sector of the level (0xF0 bytes) as the object lookup reads it.
struct LevelSector {
    u32 m_flags;                  // 0x00: 1 active, 4 hidden (hypotheses)
    u8 m_04[0x30 - 0x4];
    s32 m_objectCount;            // 0x30: objects of 0x90 bytes
    u8 m_34[0x3C - 0x34];
    s32 m_emitterCount;           // 0x3C
    s32 m_spaceWarpCount;         // 0x40
    u8 m_44[0x68 - 0x44];
    u8* m_objects;                // 0x68
    u8 m_6C[0x90 - 0x6C];
    struct LevelEmitterObject* m_emitters;       // 0x90: 0x60-byte records
    struct LevelSpaceWarpObject* m_spaceWarps;   // 0x94: 0x64-byte records
    u8 m_98[0xF0 - 0x98];
};
struct LevelData {                // gamepointers +0x13C
    u8 m_00[0x4C];
    s32 m_sectorCount;            // 0x4C
    u8 m_50[0x9C - 0x50];
    LevelSector* m_sectors;       // 0x9C
};
struct LevelGamePointers {
    u8 m_000[0xC];
    char m_levelFile[0x130];      // 0x00C: name of the level file being loaded
    LevelData* m_level;           // 0x13C
    u8 m_140[0x144 - 0x140];
    LevelActor* m_player;         // 0x144
};
extern LevelGamePointers* g_levelGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_levelGamePointers_002EEC54);

// XBFile.cpp
bool Level_FileExists_00157291(const char* name, s32 a2);
void* Level_FileIncbin_001576CD(const char* name, s32 a2, s32 a3);
PON_REF(0x00157291, &Level_FileExists_00157291);
PON_REF(0x001576CD, &Level_FileIncbin_001576CD);

// The NoisePilot3 audio manager (NoisePilot3 range).
struct LevelAudioManager {
    s32 SetReverb_000D86CF(s32 a1, s32 reverb, f32 level, s32 a4);
};
PON_REF(0x000D86CF, &LevelAudioManager::SetReverb_000D86CF);
LevelAudioManager* Level_AudioManager_000D8EA9();
PON_REF(0x000D8EA9, &Level_AudioManager_000D8EA9);

struct LevelDebugSettings {
    u8 m_000[0x2DC];
    s32 m_effects;                // 0x2DC: space warps and emitters are updated while set
};
extern LevelDebugSettings* g_levelDebugSettings_002EF594;
PON_REF(0x002EF594, &g_levelDebugSettings_002EF594);

// A space warp (SpaceWarp.cpp) as this file drives it.
struct LevelSpaceWarp {
    u8 m_00[0xAD];
    u8 m_flags;                   // 0xAD: 8 suspended
    void SetMatrix(const Mat4* m, u32 flags);   // 0x0013582F
    void SetPos(const Vec3* p);                 // 0x001357F5
};
PON_REF(0x0013582F, &LevelSpaceWarp::SetMatrix);
PON_REF(0x001357F5, &LevelSpaceWarp::SetPos);

// A particle emitter (SoGlo ParticleEngine) as this file drives it.
struct LevelEmitter {
    u8 m_000[0x126];
    u8 m_126;                     // 0x126: 0x80 positioned with SetPos
    u8 m_127[0x12C - 0x127];
    u32 m_flags;                  // 0x12C: 0x10 suspended
    u8 m_130[2];
    u8 m_132;                     // 0x132: 2 follows the camera
    void SetMatrix(const Mat4* m, u32 flags);   // 0x001303F6
    void SetPosOffset(const Vec3* p);           // 0x0012FE9E
    void SetPos(const Vec3* p, s32 a2);         // 0x00130131
};
PON_REF(0x001303F6, &LevelEmitter::SetMatrix);
PON_REF(0x0012FE9E, &LevelEmitter::SetPosOffset);
PON_REF(0x00130131, &LevelEmitter::SetPos);

// The callbacks that create space warps and particle emitters (set by their modules).
typedef void* (*Level_SpaceWarpCreateFn)(s32 type, const Vec3* pos, const Mat4* m, void* owner, void** handle);
typedef void* (*Level_EmitterCreateFn)(s32 type, const Vec3* pos, s32 a3, s32 a4, const Mat4* m, u32 flags, void* owner,
                                       void** handle);
extern Level_SpaceWarpCreateFn g_levelSpaceWarpCreate_002EF3E4;
extern Level_EmitterCreateFn g_levelEmitterCreate_002EF3E0;
PON_REF(0x002EF3E4, &g_levelSpaceWarpCreate_002EF3E4);
PON_REF(0x002EF3E0, &g_levelEmitterCreate_002EF3E0);

struct LevelViewportCamera {
    u8 m_00[0x38];
    Vec3 m_pos;                   // 0x38
};
struct LevelViewport {
    u8 m_000[0x238];
    Mat4 m_camMatrix;             // 0x238
    u8 m_278[0x27C - 0x278];
    Vec3 m_camPos;                // 0x27C
    u8 m_288[0x2AC - 0x288];
    LevelViewportCamera* m_camera;   // 0x2AC
};
extern LevelViewport* g_levelViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_levelViewport_002EEC5C);

// Matrix with the out-of-line "transform a point" copy of another file.
struct LevelMat4 : Mat4 {
    Vec3* Transform_00038AF6(Vec3* result, const Vec3* v) const;     // TransformPoint by value
};
PON_REF(0x00038AF6, &LevelMat4::Transform_00038AF6);

x87 __thiscall Level_Vec3Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Level_Vec3Length_00019E36);

// =================================================================================================
// RIM trigger data
// =================================================================================================

// A RIM trigger's variable-size data follows the 0x88-byte record: this hands
// out its pieces (0x40 bytes when flag 0x20, 0x60 for boxes (flag 2) or 0x40
// for flag 4, an even number of 16-bit words, 0x1C bytes when +0x84 is not
// negative) and returns the end. Types 1, 3, 2, 14 and 0x16-0x1C get flag 0x10
// (2 and 14 also lose 0x8000); type-3 boxes are lowered by 20.
struct LevelTrigger {
    u8 m_00[0x30];
    u32 m_flags;                  // 0x30
    u8 m_34[0x5C - 0x34];
    f32* m_box;                   // 0x5C
    u8* m_60;                     // 0x60
    s16 m_type;                   // 0x64
    u8 m_66[0x78 - 0x66];
    s16 m_wordCount;              // 0x78
    u8 m_7A[2];
    u8* m_words;                  // 0x7C
    u8 m_80[4];
    s32 m_84;                     // 0x84: -1 or a 0x1C-byte block
};
// PON_FIXTURE trg: poke=0x40000164:{1|2|3|4|14|0x16|0x1C|0x1D|0x15} poke=0x40000130:{0|2|4|0x20|0x22|0x8024|6}
// PON_FIXTURE trg: poke=0x40000178:{0|1|3|0xFFFF} poke=0x40000184:{-1|0|5}
// PON_TEST: args=0x40000100,0x40100100 ret=ptr seeds=128 use=trg
PON_FUNC(0x000C0617) u8* Level_SetupTrigger(LevelTrigger* t, u8* data) {
    s16 type = t->m_type;
    s32 kind = type;
    if (kind == 1 || kind == 3) {
        t->m_flags |= 0x10;
    } else if (kind == 2 || kind == 14) {
        t->m_flags = (t->m_flags & ~0x8000u) | 0x10;
    } else if (kind > 0x15 && kind <= 0x1C) {
        t->m_flags |= 0x10;
    }
    u32 flags = t->m_flags;
    u8* p = data;
    if (flags & 0x20) {
        t->m_60 = p;
        p += 0x40;
    }
    if (flags & 2) {
        t->m_box = (f32*)p;
        if (type == 3) {
            ((f32*)p)[15] = ((f32*)p)[15] - 20.0f;
            t->m_box[23] = t->m_box[23] - 20.0f;
        }
        p += 0x60;
    } else if (flags & 4) {
        t->m_box = (f32*)p;
        p += 0x40;
    }
    s16 words = t->m_wordCount;
    if (words != 0) {
        t->m_words = p;
        p += ((words + 1) & ~1) * 2;
    }
    if (t->m_84 >= 0) {
        t->m_84 = (s32)p;
        p += 0x1C;
    } else {
        t->m_84 = 0;
    }
    return p;
}

// =================================================================================================
// Level files
// =================================================================================================

// Loads "<name>_63" (format version 0x3F) unless a block is given; a file of
// another version, or a "required" one whose +0x64 is -1, is freed and NULL
// returned. `required` also skips the existence test.
// PON_FIXTURE lf: poke=0x002EEC54:0x40700000 stub=0x00157291:{0|1} stub=0x001576CD:{0|0x4C000000}
// PON_FIXTURE lf: poke=0x4C000000:{0x3F|0x3E} poke=0x4C000064:{-1|0} poke=0x4C100000:{0x3F|0x3E} poke=0x4C100064:{-1|0}
// PON_TEST: args=str:Levels\B1_Lobby,{0|1|0x100},{0|0x4C100000} ret=ptr seeds=96 use=lf
// PON_TEST: execute=0x001FA2C8,0x001FA1D0,0x001FA140 deref=0x00117227:1:16
PON_FUNC(0x000C06D8) void* Level_Load3D2File(const char* name, u8 required, void* data) {
    char path[0x100];
    sprintf(g_levelGamePointers_002EEC54->m_levelFile, "%s", name);
    strcpy(path, name);
    sprintf(path + strlen(path), "_%d", 0x3F);
    RimTrace("Loading 3D2-File %s\n", path);
    if (data == NULL) {
        if (!required && !Level_FileExists_00157291(path, 1))
            return NULL;
        data = Level_FileIncbin_001576CD(path, 1, 0);
        if (data == NULL)
            return NULL;
    }
    if (*(s32*)data == 0x3F && (((s32*)data)[0x19] != -1 || !required))
        return data;
    g_levelFree_002EFB0C(data);
    return NULL;
}

// Picks an entry (16 bytes: +4 a distance, +6 a key) of a list: the smallest
// key from `minKey` below the object's limit (100 without object), then the
// farthest entry of that key within sqrt(maxDist2); an object without flag 8
// then gets a random one of the following entries of equal key and distance
// (and flag 8), an object with flag 8 its stored choice (+0x72). Original
// quirk: the following entries' distance is compared unsquared.
struct LevelPickEntry {
    u8 m_00[4];
    s16 m_dist;                   // 0x04
    u16 m_key;                    // 0x06
    u8 m_08[8];
};
struct LevelPickObject {
    u8 m_00[0x50];
    u32 m_flags;                  // 0x50
    u8 m_54[0x6C - 0x54];
    f32* m_6C;                    // 0x6C: +0x24 the key limit
    u8 m_70[2];
    s16 m_choice;                 // 0x72
};
// (Equal distances only compare equal unsquared at distance 1.)
// PON_FIXTURE pk: poke=0x40200104:{1|1|3|10} poke=0x40200106:{1|1|2|5} poke=0x40200114:{1|1|3|10} poke=0x40200116:{1|1|2|5}
// PON_FIXTURE pk: poke=0x40200124:{1|1|3|10} poke=0x40200126:{1|1|2|5} poke=0x40200134:{1|10} poke=0x40200136:{1|5}
// PON_FIXTURE pk: poke=0x40300150:{0|8|0} poke=0x40300172:{0|7} poke=0x4030016C:0x40400000 poke=0x40400024:{0x40A00000|0x40000000|0x42C80000}
// r = rand() % (same + 1) <= same <= count - 1 - best < count, so the clamp to
// count - 1 cannot run (dead=).
// PON_TEST: args={0x42C80000|0x41200000|0x44FA0000|0},{0|1|2|3},0x40200100,{0|1|2|3|4},{0|0x40300100|0x40300100} ret=int seeds=256 use=pk
// PON_TEST: dead=0x000C0887-0x000C0889
PON_FUNC(0x000C0792) s32 Level_PickEntry(f32 maxDist2, s16 minKey, LevelPickEntry* entries, s32 count, LevelPickObject* obj) {
    s32 best = -1;
    s32 bestKey;
    if (obj != NULL)
        bestKey = (s32)obj->m_6C[9];
    else
        bestKey = 100;
    for (s32 i = 0; i < count; i++) {
        u16 key = entries[i].m_key;
        if (!(minKey > (s16)key) && (s16)key < (s16)bestKey) {
            bestKey = key;
            best = i;
        }
    }
    f32 bestDist = 0.0f;
    for (s32 i = 0; i < count; i++) {
        f32 d = (f32)entries[i].m_dist;
        d = d * d;
        if ((u16)bestKey == entries[i].m_key && maxDist2 > d && d > bestDist) {
            bestDist = d;
            best = i;
        }
    }
    if (best < 0 || obj == NULL)
        return best;
    u32 flags = obj->m_flags;
    if (flags & 8)
        return obj->m_choice;
    s32 same = 0;
    for (s32 j = best + 1; j < count; j++) {
        if ((u16)bestKey != entries[j].m_key)
            break;
        if (!(bestDist == (f32)entries[j].m_dist))
            break;
        same++;
    }
    if (same == 0)
        return best;
    obj->m_flags = flags | 8;
    s32 r = rand() % (same + 1);
    if (r >= count)
        r = count - 1;
    return best + r;
}

// The sector whose object array holds `object` (NULL when none).
// PON_FIXTURE sec: poke=0x002EEC54:{0|0x40700000|0x40700000} poke=0x4070013C:0x40800000 poke=0x4080009C:{0|0x4C000000|0x4C000000}
// PON_FIXTURE sec: poke=0x4080004C:{0|1|2} poke=0x4C000068:0x4D000000 poke=0x4C000030:{0|1|2} poke=0x4C000158:0x4D000400 poke=0x4C000120:{1|3}
// PON_TEST: args={0x4D000000|0x4D000090|0x4D000120|0x4D0003FF|0x4D000400|0x4D0004A0|0x4D000550} ret=ptr seeds=128 use=sec
PON_FUNC(0x000C089E) LevelSector* Level_FindObjectSector(u32 object) {
    LevelGamePointers* gp = g_levelGamePointers_002EEC54;
    if (gp == NULL)
        return NULL;
    LevelData* level = gp->m_level;
    LevelSector* sector = level->m_sectors;
    if (sector == NULL)
        return NULL;
    s32 count = level->m_sectorCount;
    for (s32 i = 0; i < count; i++, sector++) {
        u32 base = (u32)sector->m_objects;
        if (object >= base && object < base + sector->m_objectCount * 0x90)
            return sector;
    }
    return NULL;
}

// Gives an object (+0x40C) its animation header cache: 0x100C bytes from the
// main heap, header {?, 0x400, data} cleared.
struct LevelHeaderCache {
    u32 m_00;
    u32 m_capacity;               // 0x04: 0x400
    u8* m_data;                   // 0x08: right after the header
};
struct LevelCacheOwner {
    u8 m_000[0x40C];
    LevelHeaderCache* m_cache;    // 0x40C
};
// PON_TEST: args=0x40000100 ret=void poke=0x4000050C:{0|0x4C000000} stub=0x002EFB00:{0x4D000000} poke=0x002EFB00:0x0004696D
PON_FUNC(0x000C08EE) void Level_CreateAnimHeaderCache(LevelCacheOwner* owner) {
    if (owner->m_cache != NULL)
        return;
    SXAlloc_SetThreadHeap(0, 0);
    LevelHeaderCache* cache = (LevelHeaderCache*)g_levelAlloc_002EFB00(0x100C, "gAnimHeaderCache");
    SXAlloc_SetThreadHeap(-1, 1);
    memset(cache, 0, 0xC);
    cache->m_data = (u8*)(cache + 1);
    cache->m_capacity = 0x400;
    owner->m_cache = cache;
}

// Sets the audio reverb of the player's zone (preset 0-6, level in percent).
// PON_FIXTURE rv: poke=0x002EEC54:{0|0x40700000|0x40700000} poke=0x40700144:{0|0x40800000|0x40800000}
// PON_FIXTURE rv: poke=0x408001A0:{0|0x40900000|0x40900000} poke=0x409000CC:{-1|0|6|7|3} poke=0x409000D4:int
// PON_TEST: ret=int seeds=128 use=rv stub=0x000D8EA9:{0x4C000000} stub=0x000D86CF:{0|1|5}
PON_FUNC(0x000C0944) s32 Level_UpdateReverb() {
    LevelGamePointers* gp = g_levelGamePointers_002EEC54;
    if (gp == NULL || gp->m_player == NULL || gp->m_player->m_zone == NULL)
        return 0;
    LevelZone* zone = gp->m_player->m_zone;
    s32 reverb = zone->m_reverb;
    f32 level = (f32)zone->m_reverbLevel * 0.01f;
    if (reverb < 0 || reverb > 6)
        return 0;
    return Level_AudioManager_000D8EA9()->SetReverb_000D86CF(1, reverb, level, 0xF) != 0;
}

// =================================================================================================
// Sound, space-warp and particle objects of the level
// =================================================================================================

// A level sound object: flags +0 (1 point source, 2 plane volume, 0x20 can
// fire, 0x80 / 0x100 on / off, 0x400 attached, 0x800 audible), position +8,
// radius +0x14, planes +0x18, attachment matrix +0x1C.
struct LevelSoundObject {
    u16 m_flags;                  // 0x00
    u8 m_02[6];
    Vec3 m_pos;                   // 0x08
    f32 m_radius;                 // 0x14
    Plane* m_planes;              // 0x18: six planes (inside: all distances <= 0)
    Mat4* m_attach;               // 0x1C
};

// Sets or clears "audible" (0x800) by the camera: within the radius of a
// point source or inside the six planes of a volume. /GL passes the object in
// ESI (config/custom_conventions.d/Level3D2.tsv); returns 1.
// PON_FIXTURE so: poke=0x002EEC5C:0x40700000 poke=0x407002AC:0x40800000 poke=0x40800038:float poke=0x4080003C:float poke=0x40800040:float
// PON_FIXTURE so: poke=0x40000100:{0|1|2|3|0x401|0x801|0x802} poke=0x40000108:float poke=0x4000010C:float poke=0x40000110:float
// PON_FIXTURE so: poke=0x40000114:{0|0x42C80000|0x7F000000} poke=0x4000011C:{0|0x40900000} poke=0x40900030:float poke=0x40900034:float poke=0x40900038:float
// PON_FIXTURE so: poke=0x40000118:0x40A00000 poke=0x40A00000:{0|0x3F800000} poke=0x40A0000C:{0xC2C80000|0x42C80000|0}
// PON_FIXTURE so: poke=0x40A0001C:{0xC2C80000|0} poke=0x40A0002C:{0xC2C80000|0x3F800000} poke=0x40A0003C:0xC2C80000
// PON_FIXTURE so: poke=0x40A0004C:{0xC2C80000|0x3F800000} poke=0x40A0005C:0xC2C80000
// PON_TEST: args=0x40000100 ret=int seeds=192 use=so stub=0x00019E36:f{0|50|100|1000}
PON_FUNC(0x000C09B5) s32 Level_UpdateSoundAudible(LevelSoundObject* obj) {
    Vec3 cam = g_levelViewport_002EEC5C->m_camera->m_pos;
    u16 flags = obj->m_flags;
    if (flags & 1) {
        Vec3 p;
        if ((flags & 0x400) && obj->m_attach != NULL) {
            p.x = obj->m_attach->m[12] + obj->m_pos.x;
            p.y = obj->m_attach->m[13] + obj->m_pos.y;
            p.z = obj->m_attach->m[14] + obj->m_pos.z;
        } else {
            p = obj->m_pos;
        }
        Vec3 d;
        d.x = p.x - cam.x;
        d.y = p.y - cam.y;
        d.z = p.z - cam.z;
        if ((x87)obj->m_radius >= Level_Vec3Length_00019E36(&d)) {
            obj->m_flags |= 0x800;
            return 1;
        }
    } else if (flags & 2) {
        Plane* plane = obj->m_planes;
        s32 i = 6;
        do {
            if (plane->n.z * cam.z + plane->n.y * cam.y + plane->n.x * cam.x + plane->d > 0.0f)
                goto outside;
            plane++;
        } while (--i != 0);
        obj->m_flags |= 0x800;
        return 1;
    }
outside:
    obj->m_flags &= ~0x800;
    return 1;
}

// Volume curve of a sound object: mode 1 tests flags 0x80 / 0x40, other modes
// 0x200 / 0x100: v^4, or the fourth root (two sqrt calls), else v. /GL passes
// the mode in EAX and the object in ECX; returns 1.
// PON_TEST: args={0|1|2},0x40000100,{0|0x3F000000|0x3F800000|0x3E800000},ptr ret=int seeds=96
// PON_TEST: poke=0x40000102:{0|0x40|0x80|0xC0|0x100|0x200|0x300} execute=0x001F91A8
PON_FUNC(0x000C0A94) s32 Level_SoundCurve(s32 mode, LevelSoundObject* obj, f32 v, f32* out) {
    u32 flags = *(u16*)((u8*)obj + 2);
    f32 r;
    if (flags & (mode != 1 ? 0x200 : 0x80))
        r = v * v * v * v;
    else if (flags & (mode != 1 ? 0x100 : 0x40))
        r = (f32)sqrt(sqrt(v));
    else
        r = v;
    *out = r;
    return 1;
}

// A level object callback: event 9 clears +0xC (-1), event 2 clears +0x10.
// PON_TEST: args={9|2|0|5},int,int,int,0x40000100 ret=void
PON_FUNC(0x000C0B0C) void Level_ObjectEvent(s32 event, s32, s32, s32, s32* obj) {
    if (event == 9)
        obj[3] = -1;
    else if (event == 2)
        obj[4] = 0;
}

// Switches a firable sound object (flag 0x20) on (1: +0x80, -0x100) or off
// (0: +0x100, -0x80); returns 0 for objects that cannot fire, else 1.
// PON_TEST: args=0x40000100,{0|1|2|-1} ret=int poke=0x40000100:{0|0x20|0xA0|0x120|0x1A0|0xFFFF}
PON_FUNC(0x000C0B2C) s32 Level_FireSoundObject(u16* obj, s32 on) {
    u16 flags = *obj;
    if (!(flags & 0x20))
        return 0;
    if (on == 1)
        *obj = (u16)((flags & 0xFEFF) | 0x80);
    else if (on == 0)
        *obj = (u16)((flags & 0xFF7F) | 0x100);
    return 1;
}

// A space warp object (0x64 bytes): type +0, flags +4, handle +0xC, parent
// matrix +0x10, matrix +0x24; created through the space-warp module's callback.
struct LevelSpaceWarpObject {
    s32 m_type;                   // 0x00: -1 none
    u32 m_flags;                  // 0x04: 7 any, 2 create, 8 never
    u8 m_08[4];
    LevelSpaceWarp* m_handle;     // 0x0C
    Mat4* m_parent;               // 0x10
    u8 m_14[0x10];
    Mat4 m_matrix;                // 0x24: relative to the parent (its translation is the offset)
};
PON_SIZE(LevelSpaceWarpObject, 0x64);
// PON_FIXTURE sw: poke=0x40100100:{-1|1|7} poke=0x40100110:{0|0x40200000} poke=0x40200030:float poke=0x40200034:float poke=0x40200038:float
// PON_FIXTURE sw: poke=0x002EF3E4:0x00023ECD stub=0x00023ECD:{0|0x4C000000} deref=0x00023ECD:1:12
// PON_TEST: args=ptr,0x40100100 ret=int seeds=96 use=sw
PON_FUNC(0x000C0B61) s32 Level_CreateSpaceWarp(void* owner, LevelSpaceWarpObject* obj) {
    if (obj->m_type == -1)
        return 0;
    Vec3 p;
    if (obj->m_parent != NULL) {
        Mat4 m;
        Mat4_Multiply(&obj->m_matrix, obj->m_parent, &m);
        Mat4* parent = obj->m_parent;
        p.x = parent->m[12] + obj->m_matrix.m[12];
        p.y = parent->m[13] + obj->m_matrix.m[13];
        p.z = parent->m[14] + obj->m_matrix.m[14];
        obj->m_handle = (LevelSpaceWarp*)g_levelSpaceWarpCreate_002EF3E4(obj->m_type, &p, &m, owner, (void**)&obj->m_handle);
    } else {
        p.x = obj->m_matrix.m[12];
        p.y = obj->m_matrix.m[13];
        p.z = obj->m_matrix.m[14];
        obj->m_handle = (LevelSpaceWarp*)g_levelSpaceWarpCreate_002EF3E4(obj->m_type, &p, &obj->m_matrix, owner,
                                                                         (void**)&obj->m_handle);
    }
    return obj->m_handle != NULL;
}

// A particle emitter object (0x58 bytes): type +0 (s16, -1 none), flags +2
// (0x80 off), handle +8, parent matrix +0xC, matrix +0x18 (its z offset is
// subtracted from an attached position). With a parent, the emitter gets the
// product matrix with the parent's translation.
struct LevelEmitterObject {
    s16 m_type;                   // 0x00
    u8 m_flags;                   // 0x02
    u8 m_03[5];
    LevelEmitter* m_handle;       // 0x08
    Mat4* m_parent;               // 0x0C
    u8 m_10[8];
    Mat4 m_matrix;                // 0x18: relative to the parent (its translation is the offset)
};
PON_SIZE(LevelEmitterObject, 0x58);
// PON_FIXTURE em: poke=0x40100100:{0xFFFF|1|7|0x8007} poke=0x40100102:{0|0x80} poke=0x4010010C:{0|0x40200000}
// PON_FIXTURE em: poke=0x40200030:float poke=0x40200034:float poke=0x40200038:float
// PON_FIXTURE em: poke=0x002EF3E0:0x00023ECD stub=0x00023ECD:{0|0x4C000000} deref=0x00023ECD:1:12 deref=0x00023ECD:4:64 execute=0x00110F9A
// PON_TEST: args=ptr,0x40100100 ret=int seeds=96 use=em
PON_FUNC(0x000C0C20) s32 Level_CreateEmitter(void* owner, LevelEmitterObject* obj) {
    s16 type = obj->m_type;
    if (type == -1 || (obj->m_flags & 0x80))
        return 0;
    Vec3 p;
    if (obj->m_parent != NULL) {
        Mat4 m;
        Mat4_Multiply(&obj->m_matrix, obj->m_parent, &m);
        Mat4* parent = obj->m_parent;
        m.m[12] = parent->m[12];
        m.m[13] = parent->m[13];
        m.m[14] = parent->m[14];
        p.x = obj->m_matrix.m[12] + parent->m[12];
        p.y = obj->m_matrix.m[13] + parent->m[13];
        p.z = parent->m[14] - obj->m_matrix.m[14];
        obj->m_handle =
            (LevelEmitter*)g_levelEmitterCreate_002EF3E0(obj->m_type, &p, 0, 0, &m, 0xC8000000, owner, (void**)&obj->m_handle);
    } else {
        p.x = obj->m_matrix.m[12];
        p.y = obj->m_matrix.m[13];
        p.z = obj->m_matrix.m[14];
        obj->m_handle = (LevelEmitter*)g_levelEmitterCreate_002EF3E0(type, &p, 0, 0, &obj->m_matrix, 0xC0000000, owner,
                                                                     (void**)&obj->m_handle);
    }
    return obj->m_handle != NULL;
}

// Places the level's space warps (debug setting +0x2DC): suspended (flag 8)
// in hidden or inactive sectors, created on demand (flag 2, not 8), moved with
// their parent matrix.
// PON_FIXTURE uw: poke=0x002EF594:0x40700000 poke=0x407002DC:{0|1|1} poke=0x4080004C:{0|1|2} poke=0x4080009C:0x4C000000
// PON_FIXTURE uw: poke=0x4C000000:{1|5|0|1} poke=0x4C000094:{0|0x4D000000|0x4D000000} poke=0x4C000040:{0|1|2}
// PON_FIXTURE uw: poke=0x4C0000F0:{1|0} poke=0x4C000184:0x4D000000 poke=0x4C000130:{0|1}
// PON_FIXTURE uw: poke=0x4D000004:{0|2|3|10|1} poke=0x4D00000C:{0|0x4E000000} poke=0x4D000010:{0|0x4E100000}
// PON_FIXTURE uw: poke=0x4D000068:{0|2|1} poke=0x4D000070:{0|0x4E000000} poke=0x4D000074:{0|0x4E100000}
// PON_FIXTURE uw: stub=0x000C0B61:{0|1|1} deref=0x001357F5:0:12 deref=0x0013582F:0:64
// PON_TEST: args=0x40800000 ret=void seeds=192 use=uw
PON_FUNC(0x000C0D1F) void Level_UpdateSpaceWarps(LevelData* level) {
    if (g_levelDebugSettings_002EF594->m_effects == 0)
        return;
    LevelSector* sector = level->m_sectors;
    for (s32 s = 0; s < level->m_sectorCount; s++, sector++) {
        LevelSpaceWarpObject* obj = sector->m_spaceWarps;
        if (obj == NULL)
            continue;
        for (s32 i = 0; i < sector->m_spaceWarpCount; i++, obj++) {
            u32 flags = obj->m_flags;
            if (!(flags & 7))
                continue;
            Mat4 m;
            const Mat4* matrix;
            if (obj->m_handle != NULL) {
                if ((sector->m_flags & 4) || !(sector->m_flags & 1)) {
                    obj->m_handle->m_flags |= 8;
                    continue;
                }
                obj->m_handle->m_flags &= ~8;
            } else {
                if (!(flags & 2) || (flags & 8) || (sector->m_flags & 4) || !(sector->m_flags & 1))
                    continue;
                if (!Level_CreateSpaceWarp(sector, obj))
                    continue;
            }
            Vec3 p;
            if (obj->m_parent != NULL) {
                Mat4_Multiply(&obj->m_matrix, obj->m_parent, &m);
                obj->m_handle->SetMatrix(&m, 0x8000000);
                Mat4* parent = obj->m_parent;
                p.x = parent->m[12] + obj->m_matrix.m[12];
                p.y = parent->m[13] + obj->m_matrix.m[13];
                p.z = parent->m[14] + obj->m_matrix.m[14];
            } else {
                obj->m_handle->SetMatrix(&obj->m_matrix, 0x8000000);
                p.x = obj->m_matrix.m[12];
        p.y = obj->m_matrix.m[13];
        p.z = obj->m_matrix.m[14];
            }
            obj->m_handle->SetPos(&p);
        }
    }
}

// Places the level's particle emitters (debug setting +0x2DC) like the space
// warps; camera-bound emitters (+0x132 bit 1) take the camera matrix and
// position. Flag 0x20 keeps the emitter's own matrix (only the position follows
// the parent); emitters without a parent get matrix flags 0.
// PON_FIXTURE ue: poke=0x002EF594:0x40700000 poke=0x407002DC:{0|1|1} poke=0x4080004C:{0|1|2} poke=0x4080009C:0x4C000000
// PON_FIXTURE ue: poke=0x4C000000:{1|5|0|1} poke=0x4C000090:0x4D000000 poke=0x4C00003C:{0|1|2}
// PON_FIXTURE ue: poke=0x4C0000F0:{1|0} poke=0x4C000180:0x4D000000 poke=0x4C00012C:{0|1}
// PON_FIXTURE ue: poke=0x4D000002:{0|2|3|10|0x81|0x21|0x22} poke=0x4D000008:{0|0x4E000000|0x4E000000} poke=0x4D00000C:{0|0x4E100000}
// PON_FIXTURE ue: poke=0x4D00005A:{0|2|1|0x21} poke=0x4D000060:{0|0x4E000000} poke=0x4D000064:{0|0x4E100000}
// PON_FIXTURE ue: poke=0x4E000124:{0|0x800000} poke=0x4E000130:{0|0x20000} poke=0x002EEC5C:0x40900000
// PON_FIXTURE ue: stub=0x000C0C20:{0|1} deref=0x00130131:0:12 deref=0x0012FE9E:0:12 deref=0x001303F6:0:64 execute=0x001101ED,0x00110F9A
// PON_TEST: args=0x40800000 ret=void seeds=256 use=ue
PON_FUNC(0x000C0EB9) void Level_UpdateEmitters(LevelData* level) {
    if (g_levelDebugSettings_002EF594->m_effects == 0)
        return;
    LevelSector* sector = level->m_sectors;
    for (s32 s = 0; s < level->m_sectorCount; s++, sector++) {
        LevelEmitterObject* obj = sector->m_emitters;
        for (s32 i = 0; i < sector->m_emitterCount; i++, obj++) {
            u8 flags = obj->m_flags;
            if (flags & 0x80)
                continue;
            if (!(flags & 7))
                continue;
            LevelEmitter* e = obj->m_handle;
            if (e == NULL) {
                if (!(flags & 2) || (flags & 8) || (sector->m_flags & 4) || !(sector->m_flags & 1))
                    continue;
                Level_CreateEmitter(sector, obj);
                continue;
            }
            if ((sector->m_flags & 4) || !(sector->m_flags & 1)) {
                e->m_flags |= 0x10;
                continue;
            }
            e->m_flags &= ~0x10u;
            Vec3 p;
            Mat4* parent = obj->m_parent;
            if (parent != NULL) {
                if (!(obj->m_flags & 0x20)) {
                    Mat4 m;
                    Mat4_Multiply(&obj->m_matrix, parent, &m);
                    Mat4* pm = obj->m_parent;
                    m.m[12] = pm->m[12];
                    m.m[13] = pm->m[13];
                    m.m[14] = pm->m[14];
                    obj->m_handle->SetMatrix(&m, 0x8000000);
                }
                parent = obj->m_parent;
                p.x = parent->m[12] + obj->m_matrix.m[12];
                p.y = parent->m[13] + obj->m_matrix.m[13];
                p.z = parent->m[14] - obj->m_matrix.m[14];
            } else {
                obj->m_handle->SetMatrix(&obj->m_matrix, 0);
                p.x = obj->m_matrix.m[12];
                p.y = obj->m_matrix.m[13];
                p.z = obj->m_matrix.m[14];
            }
            e = obj->m_handle;
            if (e->m_132 & 2) {
                Mat4 m;
                m = g_levelViewport_002EEC5C->m_camMatrix;
                LevelViewport* vp = g_levelViewport_002EEC5C;
                m.m[12] = vp->m_camPos.x;
                m.m[13] = vp->m_camPos.y;
                m.m[14] = vp->m_camPos.z;
                obj->m_handle->SetMatrix(&m, 0x8000000);
                obj->m_handle->SetPosOffset(&g_levelViewport_002EEC5C->m_camPos);
            } else if (e->m_126 & 0x80) {
                e->SetPos(&p, 0);
            } else {
                e->SetPosOffset(&p);
            }
        }
    }
}

// Whether a space warp of the sector (by handle) applies to a body: 1.0 for
// a sector without warps, a warp with an empty object list, or one whose list
// holds a sector object whose physics record (+0x80) has `body` at +4;
// otherwise 0.0.
struct LevelBodyRef {
    u8 m_00[4];
    s32 m_body;                   // 0x04
};
struct LevelWarpList {            // the space-warp object's +0x14 / +0x18
    s32 m_count;
    u8** m_objects;
};
// PON_FIXTURE wf: poke=0x40000140:{0|1|2} poke=0x40000194:0x4C000000 poke=0x40000130:{0|1|2} poke=0x40000168:0x4D000000
// PON_FIXTURE wf: poke=0x4C00000C:{0x77|0x88} poke=0x4C000014:{0|1|2} poke=0x4C000018:0x4C800000 poke=0x4C800000:{0x4D000000|0x4D000090}
// PON_FIXTURE wf: poke=0x4C800004:0x4D000090 poke=0x4C000070:{0x77|0x99} poke=0x4C000078:{0|1}
// PON_FIXTURE wf: poke=0x4D000080:{0|0x4E000000} poke=0x4D000110:{0|0x4E000000} poke=0x4E000000:{0|-1|-2|0x4E100000} poke=0x4E100004:{5|6}
// PON_TEST: args={0|0x40000100|0x40000100},{0x77|0x88},{5|6} ret=double seeds=192 use=wf
PON_FUNC(0x000C10C1) x87 Level_SpaceWarpAffects(LevelSector* sector, void* handle, s32 body) {
    if (sector == NULL || sector->m_spaceWarpCount == 0)
        return 1.0f;
    s32 n = sector->m_spaceWarpCount;
    LevelSpaceWarpObject* warp = sector->m_spaceWarps;
    if (n <= 0)
        return 0.0f;
    do {
        if (handle == (void*)warp->m_handle) {
            LevelWarpList* list = (LevelWarpList*)&warp->m_14[0];
            if (list->m_count == 0)
                return 1.0f;
            for (s32 j = 0; j < list->m_count; j++) {
                u8* target = list->m_objects[j];
                u8* obj = sector->m_objects;
                for (s32 k = 0; k < sector->m_objectCount; k++, obj += 0x90) {
                    if (target != obj)
                        continue;
                    LevelBodyRef** ref = *(LevelBodyRef***)(obj + 0x80);
                    if (ref == NULL)
                        continue;
                    LevelBodyRef* r = *ref;
                    if (r == NULL || r == (LevelBodyRef*)-1 || r == (LevelBodyRef*)-2)
                        continue;
                    if (r->m_body == body)
                        return 1.0f;
                }
            }
        }
        warp++;
    } while (--n > 0);
    return 0.0f;
}

// Render statistics of the visible sectors (counters in the platform block).
struct LevelStats {               // 0x002EF658
    s32 m_sectors;                // 0x00
    s32 m_meshChanges;            // 0x04
    s32 m_drawn;                  // 0x08
    s32 m_culled;                 // 0x0C
    s32 m_10;
    s32 m_triangles;              // 0x14: all drawn
    s32 m_18;                     // 0x18: += the level's +0x170 +0x28
    s32 m_1C;                     // 0x1C: += its +0x2C
    s32 m_lodObjects;             // 0x20
    s32 m_lodTriangles;           // 0x24
    s32 m_flag100;                // 0x28
    s32 m_flag100Triangles;       // 0x2C
    s32 m_flag1000000;            // 0x30
    s32 m_flag1;                  // 0x34
};
extern LevelStats g_levelStats_002EF658;
PON_REF(0x002EF658, &g_levelStats_002EF658);
struct LevelMesh {
    u8 m_00[0x34];
    s32 m_triangles;              // 0x34
    u8 m_38[0xB0 - 0x38];
    u8* m_lods;                   // 0xB0: 16-byte records, +0xC the mesh
};
struct LevelVisibility {
    u8 m_000[0x2E4];
    s32 m_sectorCount;            // 0x2E4
    u8 m_2E8[4];
    LevelSector* m_sectors[1];    // 0x2EC
};
struct LevelCounters {
    u8 m_00[0x28];
    s32 m_28;
    s32 m_2C;
};
// PON_FIXTURE st: poke=0x002EEC5C:0x40700000 poke=0x407002E4:{0|1|2} poke=0x407002EC:0x4C000000 poke=0x407002F0:0x4C100000
// PON_FIXTURE st: poke=0x4C000000:{0|4|1} poke=0x4C000030:{0|1|2} poke=0x4C000068:0x4D000000 poke=0x4C100030:1 poke=0x4C100068:0x4D000090
// PON_FIXTURE st: poke=0x4D000050:{0|0x100|0x1000001|1} poke=0x4D000054:{1|2} poke=0x4D000060:{0|0x4E000000} poke=0x4E00004C:{0|0x100}
// PON_FIXTURE st: poke=0x4D00006C:0x4E100000 poke=0x4D000072:{0xFFFF|0|1} poke=0x4E1000B0:{0|0x4E200000} poke=0x4E200000:0 poke=0x4E20001C:0x4E300000
// PON_FIXTURE st: poke=0x4D0000E0:{0|0x2000000} poke=0x4D0000E4:{1|3} poke=0x4D0000F0:0 poke=0x4D0000FC:0x4E100000 poke=0x4D000102:0xFFFF
// PON_FIXTURE st: poke=0x002EEC54:0x40800000 poke=0x40800170:{0|0x40900000}
// PON_TEST: ret=void seeds=192 use=st
PON_FUNC(0x000C117C) void Level_CountRenderStats() {
    s32 lastMesh = -1;
    LevelVisibility* vp = (LevelVisibility*)g_levelViewport_002EEC5C;
    for (s32 s = 0; s < vp->m_sectorCount; s++) {
        LevelSector* sector = vp->m_sectors[s];
        if (sector->m_flags & 4)
            continue;
        g_levelStats_002EF658.m_sectors++;
        s32 n = sector->m_objectCount;
        u8* obj = sector->m_objects;
        if (n <= 0)
            continue;
        do {
            u8* x = *(u8**)(obj + 0x60);
            if ((x != NULL && (*(u32*)(x + 0x4C) & 0x100)) || (obj[0x52] & 2)) {
                g_levelStats_002EF658.m_drawn++;
                s32 mesh = *(s32*)(obj + 0x54);
                if (lastMesh != mesh) {
                    g_levelStats_002EF658.m_meshChanges++;
                    lastMesh = mesh;
                }
                LevelMesh* m = *(LevelMesh**)(obj + 0x6C);
                if (m->m_lods != NULL) {
                    g_levelStats_002EF658.m_lodObjects++;
                    s16 lod = *(s16*)(obj + 0x72);
                    if (lod != -1)
                        m = *(LevelMesh**)(m->m_lods + lod * 16 + 0xC);
                    g_levelStats_002EF658.m_lodTriangles += m->m_triangles;
                }
                g_levelStats_002EF658.m_triangles += m->m_triangles;
                if (*(u32*)(obj + 0x50) & 0x100) {
                    g_levelStats_002EF658.m_flag100++;
                    g_levelStats_002EF658.m_flag100Triangles += m->m_triangles;
                }
                if (obj[0x53] & 1)
                    g_levelStats_002EF658.m_flag1000000++;
                if (obj[0x50] & 1)
                    g_levelStats_002EF658.m_flag1++;
            } else {
                g_levelStats_002EF658.m_culled++;
            }
            obj += 0x90;
        } while (--n != 0);
    }
    LevelCounters* c = *(LevelCounters**)((u8*)g_levelGamePointers_002EEC54 + 0x170);
    if (c != NULL) {
        g_levelStats_002EF658.m_18 += c->m_28;
        g_levelStats_002EF658.m_1C += c->m_2C;
    }
}

// ---- object fading ---------------------------------------------------------------------------------
PON_DATA(0x002D4E4C) u8 g_levelFadeInStep = 0x10;
PON_DATA(0x002D4E4D) u8 g_levelFadeOutStep = 0x10;
PON_DATA(0x002D4E4E) u8 g_levelFadeMinAlpha = 0x38;

// The object renderer (gamepointers +0x140) as this file calls it.
class LevelObjectRenderer {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void Draw(u8* object, f32 z, u32 alpha, s32 a4, s32 a5);   // 3
};
struct LevelDebugSettingsFade {
    u8 m_000[0x1A8];
    s32 m_1A8;                    // 0x1A8: 1 after InitLevel / firstTimeGame
};

// Fades a sector's objects (flag 0x20000): objects with flag 0x400000 in
// front of the player fade out to the minimum alpha, others back in (to 0x80),
// when fading is on (game flag 0x200 clear and debug +0x1A8 set); an alpha
// target (+0x76) is approached over +0x77 steps. Then every such object is
// drawn with its alpha.
// PON_FIXTURE fd: poke=0x002EEC54:0x40700000 poke=0x40700144:0x40800000 poke=0x40700001:{0|2} poke=0x002EF594:0x40900000 poke=0x409001A8:{0|1|1}
// PON_FIXTURE fd: poke=0x40700140:0x4C000000 poke=0x4C000000:0x4C100000 poke=0x4C10000C:0x000244F7
// PON_FIXTURE fd: poke=0x40000130:{0|1|2} poke=0x40000168:0x4D000000 poke=0x4D000050:{0|0x20000|0x420000} poke=0x4D0000E0:{0x20000|0x420000}
// PON_FIXTURE fd: poke=0x4D000075:{0x10|0x40|0x80|0x7F80} poke=0x4D000077:{0|1|3} poke=0x4D000105:{0x2040|0x38} poke=0x4D000107:{0|2}
// PON_FIXTURE fd: stub=0x00038AF6:{0x4C800000|0x4C900000} poke=0x4C800008:{0|0x42C80000|0xC2C80000} poke=0x4C900008:{0|0xC2C80000|0x42C80000}
// The step is (target - alpha) / steps with target != alpha (|difference| >= 1)
// and 1 <= steps <= 255, so it is never 0: the "step == 0" store cannot run (dead=).
// PON_TEST: args=int,0x40000100 ret=void seeds=256 use=fd dead=0x000C1420-0x000C1424
PON_FUNC(0x000C12C0) void Level_FadeObjects(void*, LevelSector* sector) {
    Vec3 player = g_levelGamePointers_002EEC54->m_player->m_pos;
    LevelMat4* view = (LevelMat4*)&g_levelViewport_002EEC5C->m_camMatrix;
    u8* obj = sector->m_objects;
    Vec3 tmp;
    f32 playerDepth = 0.0f - view->Transform_00038AF6(&tmp, &player)->z;
    u8 fade = 0;
    if (!(((u8*)g_levelGamePointers_002EEC54)[1] & 2) &&
        ((LevelDebugSettingsFade*)g_levelDebugSettings_002EF594)->m_1A8 != 0)
        fade = 1;
    s32 n = sector->m_objectCount;
    for (; n > 0; n--, obj += 0x90) {
        u32 flags = *(u32*)(obj + 0x50);
        if (!(flags & 0x20000))
            continue;
        if ((flags & 0x400000) && fade) {
            Vec3 c = *(Vec3*)(obj + 0x30);
            Vec3 t;
            f32 depth = 0.0f - view->Transform_00038AF6(&t, &c)->z;
            if (playerDepth > depth) {
                u8 a = obj[0x75];
                if (a > g_levelFadeMinAlpha)
                    obj[0x75] = a - g_levelFadeOutStep;
            } else {
                obj[0x75] += g_levelFadeInStep;
                if (obj[0x75] > 0x80)
                    obj[0x75] = 0x80;
            }
        }
        u8 target = obj[0x76];
        u8 alpha = obj[0x75];
        if (target != alpha) {
            if (!(obj[0x77] > 0))
                obj[0x77] = 1;
            u8 steps = obj[0x77];
            f32 step = (f32)((s32)target - (s32)alpha) / (f32)steps;
            obj[0x77] = steps - 1;
            if (step == 0.0f)
                obj[0x75] = target;
            else
                obj[0x75] = (u8)((s32)step + alpha);
        }
        u32 a = obj[0x75];
        LevelObjectRenderer* r = *(LevelObjectRenderer**)((u8*)g_levelGamePointers_002EEC54 + 0x140);
        r->Draw(obj, *(f32*)(obj + 0x5C), a, 0, 0);
    }
}

// Moves the triggers attached to a matrix (flag 1, attachment +0x84 {matrix,
// local position, local direction}) of the visible sectors and recomputes their flags.
struct LevelTriggerAttach {
    Mat4* m_matrix;               // 0x00
    Vec3 m_pos;                   // 0x04
    Vec3 m_dir;                   // 0x10
};
// PON_FIXTURE tt: poke=0x002EEC5C:0x40700000 poke=0x407002E4:{0|1|2} poke=0x407002EC:0x4C000000 poke=0x407002F0:0x4C100000
// PON_FIXTURE tt: poke=0x4C00006C:{0|0x4D000000|0x4D000000} poke=0x4C000034:{0|1|2} poke=0x4C10006C:0x4D000000 poke=0x4C100034:1
// PON_FIXTURE tt: poke=0x4D000030:{0|1|0x401|0x1800401|0x9000001} poke=0x4D000084:{0|0x4E000000} poke=0x4E000000:{0|0x4E100000}
// PON_FIXTURE tt: poke=0x4D0000B8:{1|0x400} poke=0x4D00010C:0x4E000000
// PON_TEST: ret=void seeds=128 use=tt
PON_FUNC(0x000C1467) void Level_UpdateAttachedTriggers() {
    for (s32 s = 0; s < ((LevelVisibility*)g_levelViewport_002EEC5C)->m_sectorCount; s++) {
        LevelSector* sector = ((LevelVisibility*)g_levelViewport_002EEC5C)->m_sectors[s];
        u8* triggers = *(u8**)((u8*)sector + 0x6C);
        if (triggers == NULL)
            continue;
        s32 n = *(s32*)((u8*)sector + 0x34);
        if (n <= 0)
            continue;
        LevelTrigger* t = (LevelTrigger*)triggers;
        do {
            u32 flags = t->m_flags;
            if (flags & 0x400)
                flags = (flags & 0xFE7FFBFF) | 0x8000000;
            else
                flags &= 0xF67FFBFF;
            t->m_flags = flags;
            LevelTriggerAttach* attach = (LevelTriggerAttach*)t->m_84;
            if ((flags & 1) && attach != NULL && attach->m_matrix != NULL) {
                Mat4_TransformPoint(&attach->m_pos, (Vec3*)((u8*)t + 0x38), attach->m_matrix);
                Mat4_RotateVector(&attach->m_dir, (Vec3*)((u8*)t + 0x48), attach->m_matrix);
            }
            t = (LevelTrigger*)((u8*)t + 0x88);
        } while (--n != 0);
    }
}

// A record of the level's 12-byte table +0x18C (count +0x180): entry b
// (0x34 bytes) of list a, or NULL out of range.
struct LevelInfoList {
    s32 m_count;
    u8 m_04[4];
    u8* m_entries;                // 0x08: 0x34-byte records
};
// PON_TEST: args=0x40000100,{-1|0|1|2|5},{-1|0|1|3|7} ret=ptr poke=0x40000280:{0|2|3} poke=0x4000028C:0x4C000000
// PON_TEST: poke=0x4C000000:{0|3} poke=0x4C00000C:{0|7|8} poke=0x4C000008:0x4D000000 poke=0x4C000014:0x4D100000
PON_FUNC(0x000C1513) u8* Level_GetInfo(u8* level, s32 list, s32 index) {
    if (list < *(s32*)(level + 0x180) && list >= 0) {
        LevelInfoList* l = &(*(LevelInfoList**)(level + 0x18C))[list];
        if (index < l->m_count && index >= 0)
            return l->m_entries + index * 0x34;
    }
    return NULL;
}
