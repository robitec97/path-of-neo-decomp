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

// =================================================================================================
// Sector visibility: objects, object groups and active-object lists
// =================================================================================================

PON_DATA(0x002D4E1C) f32 g_levelObjectFadeDepthScale = -1.0f;   // multiplies an object's view z (0x000C1814)
PON_DATA(0x002D4E20) u8 g_levelObjectFadeMinAlpha = 0x20;       // objects behind the player fade out to this
PON_DATA(0x002D4E21) u8 g_levelObjectFadeOutStep = 0x10;
PON_DATA(0x002D4E22) u8 g_levelObjectFadeInStep = 0x10;
PON_DATA(0x002D4E23) u8 g_levelGroupFadeMinAlpha = 0x20;        // the same for object groups (0x000C165C)
PON_DATA(0x002D4E24) u8 g_levelGroupFadeOutStep = 0x10;
PON_DATA(0x002D4E25) u8 g_levelGroupFadeInStep = 0x10;
PON_DATA(0x002D4E28) f32 g_levelGroupFadeDistance = 20.0f;     // an object this close to the camera-player line hides its group

x87 Level_PlaneDistance_00023EAD(const Vec3* p, const Plane* plane);   // n . p + d, unrounded
PON_REF(0x00023EAD, &Level_PlaneDistance_00023EAD);
x87 __thiscall Level_Vec3DistanceSq_0006918E(const Vec3* a, const Vec3* b);
PON_REF(0x0006918E, &Level_Vec3DistanceSq_0006918E);
// The shared empty function (`ret`), here called as a debug sphere drawer.
void Level_DebugDrawSphere_00023ECD(s32 kind, s32 a2, const Vec3* center, f32 radius, f32 a5, f32 a6, s32 a7, s32 a8,
                                    f32 size);
PON_REF(0x00023ECD, &Level_DebugDrawSphere_00023ECD);

struct LevelObjectGroup;
// A sector object (0x90 bytes) as the visibility code reads it.
struct LevelObject {
    u8 m_00[0x30];
    Vec3 m_center;                // 0x30
    u8 m_3C[4];
    Vec3 m_sphere;                // 0x40: bounding sphere centre
    f32 m_radius;                 // 0x4C
    u32 m_flags;                  // 0x50: 0x80 never drawn, 0x400000 hides the player, 0x20000 visible
    s32 m_mesh;                   // 0x54
    u8 m_58[4];
    f32 m_depth;                  // 0x5C
    LevelObjectGroup* m_group;    // 0x60
    u8 m_64[0x6C - 0x64];
    u8* m_model;                  // 0x6C
    u16 m_70;
    s16 m_lod;                    // 0x72
    u8 m_74;
    u8 m_alpha;                   // 0x75
    u8 m_alphaTarget;             // 0x76
    u8 m_alphaSteps;              // 0x77
    u8 m_78[0x90 - 0x78];
};
PON_SIZE(LevelObject, 0x90);
// A group of objects (0x78 bytes, sector +0x9C).
struct LevelObjectGroup {
    u8 m_00[0x28];
    Vec3 m_pos;                   // 0x28
    u8 m_34[4];
    s16 m_count;                  // 0x38
    u8 m_3A[0x4C - 0x3A];
    u32 m_flags;                  // 0x4C: 2 skipped, 8 fades, 0x10 transparent
    u8 m_50[4];
    u8 m_alpha;                   // 0x54
    u8 m_55[3];
    LevelObject** m_objects;      // 0x58
    u8 m_5C[0x78 - 0x5C];
};
PON_SIZE(LevelObjectGroup, 0x78);
// The active-object lists of a sector (sector +0xB0, flag 0x20000).
struct LevelActiveLists {
    s32 m_size;                   // 0x00: bytes allocated
    s32 m_visCount;               // 0x04
    s32 m_colCount;               // 0x08
    LevelObject** m_vis;          // 0x0C
    LevelObject** m_col;          // 0x10
};
// The sector as the code below reads it (LevelSector with names for its other fields).
struct LevelSectorEx {
    u32 m_flags;                  // 0x00: 0x20000 active lists allocated, 0x1C0000 rebuild them
    u8 m_04[0x30 - 0x04];
    u32 m_objectCount;            // 0x30
    u8 m_34[0x60 - 0x34];
    s32 m_groupCount;             // 0x60
    Plane* m_planes;              // 0x64: six clip planes
    LevelObject* m_objects;       // 0x68
    u8 m_6C[0x9C - 0x6C];
    LevelObjectGroup* m_groups;   // 0x9C
    u8 m_A0[0xB0 - 0xA0];
    LevelActiveLists* m_active;   // 0xB0
    u8 m_B4[0xF0 - 0xB4];
};
PON_SIZE(LevelSectorEx, 0xF0);
struct LevelPlayer {
    u8 m_000[0xFC];
    Vec3 m_eye;                   // 0x0FC
    u8 m_108[0x1AC - 0x108];
    f32 m_fadeDepth;              // 0x1AC
};
struct LevelDebugSettingsVis {
    u8 m_000[0x1A8];
    s32 m_fade;                   // 0x1A8
    u8 m_1AC[0x1B4 - 0x1AC];
    s32 m_drawSpheres;            // 0x1B4
};
struct LevelCameraEx {
    u8 m_00[0xA8];
    Vec3 m_pos;                   // 0xA8
};

// Classifies a sphere {centre, radius} against six clip planes (0: outside
// one of them; the distance to plane 4 is stored in *depth) and then against
// four more: 1 inside all of them by the radius, else -1.
// PON_FIXTURE cs: poke=0x4020010C:{0x41200000|0|0xC1200000|0x41200000}
// PON_FIXTURE cs: stub=0x00023EAD:f{20|20|20|5|-5|-20|nan|10|1e30}
// PON_TEST: args=0x40000100,0x40100100,0x40200100,0x40300100 ret=int seeds=256 use=cs
PON_FUNC(0x000C1549) s32 Level_ClassifySphere(const Plane* planes, const Plane* clip, const f32* sphere, f32* depth) {
    f32 r = -sphere[3];
    const Vec3* c = (const Vec3*)sphere;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &planes[0]))
        return 0;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &planes[1]))
        return 0;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &planes[2]))
        return 0;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &planes[3]))
        return 0;
    x87 d = Level_PlaneDistance_00023EAD(c, &planes[4]);
    *depth = (f32)d;
    if ((x87)r > d)
        return 0;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &planes[5]))
        return 0;
    r = sphere[3];
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &clip[0]))
        return -1;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &clip[1]))
        return -1;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &clip[2]))
        return -1;
    if ((x87)r > Level_PlaneDistance_00023EAD(c, &clip[3]))
        return -1;
    return 1;
}

// Fades an object group (flag 8) that stands between the camera and the
// player: when its centre (at the height between its own and the player's eye)
// is nearer than the player (less the player's +0x1AC), any of its objects
// with flag 0x400000 (not 0x80) whose sphere comes within 20 of the camera or
// of the camera-player segment fades it out; otherwise it fades back in.
// Below full alpha (0x80) it gets flag 0x10.
// PON_FIXTURE gf: poke=0x002EEC5C:0x40700000 poke=0x407002AC:0x40800000 poke=0x002EEC54:0x40900000 poke=0x40900144:0x40A00000
// PON_FIXTURE gf: poke=0x40A001AC:{0|0x41200000|0xC1200000} poke=0x40300100:{0|0x42C80000|0xC2C80000}
// PON_FIXTURE gf: poke=0x4000014C:{0|8|0x18|0x1A} poke=0x40000154:{0|0x10|0x20|0x80|0x78|0x90|0xFF} poke=0x40000138:{0|1|2|0xFFFF}
// PON_FIXTURE gf: poke=0x40000158:0x4C000000 poke=0x4C000000:0x4D000000 poke=0x4C000004:0x4D000100
// PON_FIXTURE gf: poke=0x4D000050:{0|0x400000|0x400080|0x400000} poke=0x4D000150:{0x400000|0x400001}
// PON_FIXTURE gf: poke=0x4D00004C:{0|0x41200000|0x42C80000} poke=0x4D00014C:{0x40A00000|0}
// PON_FIXTURE gf: poke=0x002EF594:0x40B00000 poke=0x40B001B4:{0|1}
// PON_FIXTURE gf: stub=0x00038AF6:{0x40C00000} poke=0x40C00008:{0|0x41200000|0xC1200000|0x42C80000}
// PON_FIXTURE gf: stub=0x0006918E:f{0|100|399|401|1e6|nan} stub=0x00113397:f{0|100|1000|1e6}
// PON_TEST: args=0x40000100,0x40100100,0x40200100,0x40300100 ret=void seeds=256 use=gf
PON_FUNC(0x000C165C) void Level_FadeGroup(LevelObjectGroup* g, const Vec3* eye, const LevelMat4* view, const f32* depth) {
    if (!(g->m_flags & 8))
        return;
    g->m_flags &= ~0x10u;
    LevelCameraEx* cam = (LevelCameraEx*)g_levelViewport_002EEC5C->m_camera;
    Vec3 c;
    c.x = g->m_pos.x;
    c.y = (g->m_pos.y + eye->y) * 0.5f;
    c.z = g->m_pos.z;
    Vec3 t;
    f32 z = 0.0f - view->Transform_00038AF6(&t, &c)->z;
    LevelPlayer* player = (LevelPlayer*)g_levelGamePointers_002EEC54->m_player;
    if (*depth - player->m_fadeDepth > z) {
        LevelObject** objects = g->m_objects;
        for (s32 n = g->m_count; n > 0; n--) {
            LevelObject* o = *objects++;
            u32 flags = o->m_flags;
            if (!(flags & 0x400000) || (s8)flags < 0)
                continue;
            f32 d = (f32)Level_Vec3DistanceSq_0006918E(&cam->m_pos, &o->m_sphere);
            f32 r2 = o->m_radius * o->m_radius;
            if (d - r2 > g_levelGroupFadeDistance * g_levelGroupFadeDistance)
                d = (f32)Vec3_SegmentDistanceSq(&o->m_sphere, &cam->m_pos, eye);
            if (g_levelGroupFadeDistance * g_levelGroupFadeDistance > d - r2) {
                if (((LevelDebugSettingsVis*)g_levelDebugSettings_002EF594)->m_drawSpheres != 0)
                    Level_DebugDrawSphere_00023ECD(1, 0, &o->m_sphere, o->m_radius, 0.0f, 0.0f, 0, 0, 5.0f);
                if (g->m_alpha > g_levelGroupFadeMinAlpha)
                    g->m_alpha -= g_levelGroupFadeOutStep;
                goto done;
            }
        }
    }
    g->m_alpha += g_levelGroupFadeInStep;
    if (g->m_alpha > 0x80)
        g->m_alpha = 0x80;
done:
    if (g->m_alpha < 0x80)
        g->m_flags |= 0x10;
}

// Fades an object (when fading is on): one with flag 0x400000 takes the alpha
// of its group when that fades (8), else fades out while it is nearer than the
// player and back in otherwise; any other object approaches its alpha target
// (+0x76) over +0x77 steps.
// PON_FIXTURE of: poke=0x002EEC54:0x40700000 poke=0x40700001:{0|2|0} poke=0x002EF594:0x40900000 poke=0x409001A8:{0|1|1}
// PON_FIXTURE of: poke=0x40000150:{0|0x400000|0x400000} poke=0x40000160:{0|0x4C000000} poke=0x4C00004C:{0|8} poke=0x4C000054:{0x30|0x80}
// PON_FIXTURE of: poke=0x40000175:{0x10|0x20|0x21|0x40|0x80|0x7F80|0x3080} poke=0x40000177:{0|1|3}
// PON_FIXTURE of: stub=0x00038AF6:{0x40C00000} poke=0x40C00008:{0|0x41200000|0xC1200000|0x42C80000} poke=0x40300100:{0|0x41200000|0xC1200000}
// The step is (target - alpha) / steps with target != alpha and 1 <= steps <= 255,
// never 0: the "step == 0" store cannot run (dead=).
// PON_TEST: args=0x40000100,0x40100100,0x40200100,0x40300100 ret=void seeds=256 use=of dead=0x000C1918-0x000C191B
PON_FUNC(0x000C1814) void Level_FadeObject(LevelObject* o, const Vec3*, const LevelMat4* view, const f32* depth) {
    if (((u8*)g_levelGamePointers_002EEC54)[1] & 2)
        return;
    if (((LevelDebugSettingsVis*)g_levelDebugSettings_002EF594)->m_fade == 0)
        return;
    if (((u8*)&o->m_flags)[2] & 0x40) {
        LevelObjectGroup* g = o->m_group;
        if (g != NULL && (g->m_flags & 8)) {
            o->m_alpha = g->m_alpha;
            return;
        }
        Vec3 c = o->m_center;
        Vec3 t;
        if (*depth > view->Transform_00038AF6(&t, &c)->z * g_levelObjectFadeDepthScale) {
            u8 a = o->m_alpha;
            if (a > g_levelObjectFadeMinAlpha)
                o->m_alpha = a - g_levelObjectFadeOutStep;
        } else {
            o->m_alpha += g_levelObjectFadeInStep;
            if (o->m_alpha > 0x80)
                o->m_alpha = 0x80;
        }
        return;
    }
    u8 target = o->m_alphaTarget;
    u8 alpha = o->m_alpha;
    if (target == alpha)
        return;
    if (!(o->m_alphaSteps > 0))
        o->m_alphaSteps = 1;
    u8 steps = o->m_alphaSteps;
    f32 step = (f32)((s32)target - (s32)alpha) / (f32)steps;
    o->m_alphaSteps = steps - 1;
    if (step == 0.0f)
        o->m_alpha = target;
    else
        o->m_alpha = (u8)((s32)step + alpha);
}

// Allocates a sector's active-object lists (flag 0x20000): the 0x14-byte
// header and two pointer arrays (visible, colliding) of the sector's object
// count; the bytes are added to gamepointers +0x9E0.
// PON_TEST: args=0x40000100 ret=void poke=0x40000100:{0|0x20000|0x10000} poke=0x40000130:{0|3|7}
// PON_TEST: poke=0x002EEC54:0x40700000 stub=0x002EFB00:{0x4C000000|0x4D000000} poke=0x002EFB00:0x0004696D
PON_FUNC(0x000C192E) void Level_AllocActiveLists(LevelSectorEx* sector) {
    if (sector->m_flags & 0x20000)
        return;
    sector->m_active = (LevelActiveLists*)g_levelAlloc_002EFB00(0x14, "activeobjstr");
    sector->m_active->m_visCount = 0;
    sector->m_active->m_colCount = 0;
    sector->m_active->m_vis = (LevelObject**)g_levelAlloc_002EFB00(sector->m_objectCount * 4, "activevisobj");
    sector->m_active->m_col = (LevelObject**)g_levelAlloc_002EFB00(sector->m_objectCount * 4, "activecolobj");
    sector->m_active->m_size = sector->m_objectCount * 8 + 0x14;
    sector->m_flags |= 0x20000;
    *(s32*)((u8*)g_levelGamePointers_002EEC54 + 0x9E0) += sector->m_active->m_size;
}

// Rebuilds a sector's active-object lists for the flags given (0x80000 the
// visible list: objects without 0x80 whose group is not skipped; 0x100000 the
// colliding list: objects without 0x1000; 0x40000 both) and clears the
// rebuild flags (0x1C0000). Allocates the lists first unless 0x20000 is given.
// PON_FIXTURE al: poke=0x40000130:{0|1|2|3} poke=0x40000168:0x4C000000 poke=0x400001B0:0x4D000000
// PON_FIXTURE al: poke=0x4D00000C:0x4E000000 poke=0x4D000010:0x4E100000
// PON_FIXTURE al: poke=0x4C000050:{0|0x80|0x1000|0x1080} poke=0x4C000060:{0|0x4E200000} poke=0x4E20004C:{0|2}
// PON_FIXTURE al: poke=0x4C0000E0:{0|0x80|0x1000|0x1080} poke=0x4C0000F0:{0|0x4E200000} poke=0x4C000170:{0|0x1080}
// PON_TEST: args=0x40000100,{0x20000|0x60000|0xA0000|0x120000|0x1A0000|0|0x80000} ret=void seeds=192 use=al
PON_FUNC(0x000C19C5) void Level_BuildActiveLists(LevelSectorEx* sector, u32 flags) {
    LevelObject* o = sector->m_objects;
    if (!(flags & 0x20000))
        Level_AllocActiveLists(sector);
    if (!(flags & 0x1C0000))
        return;
    if (flags & 0x40000)
        flags |= 0x180000;
    u32 n = sector->m_objectCount;
    s32 visCount = 0;
    s32 colCount = 0;
    LevelObject** vis = sector->m_active->m_vis;
    LevelObject** col = sector->m_active->m_col;
    u32 wantCol = flags & 0x100000;
    u32 wantVis = flags & 0x80000;
    for (; n != 0; n--, o++) {
        if (wantVis && !(o->m_flags & 0x80) && (o->m_group == NULL || !(o->m_group->m_flags & 2))) {
            *vis++ = o;
            visCount++;
        }
        if (wantCol && !(((u8*)&o->m_flags)[1] & 0x10)) {
            *col++ = o;
            colCount++;
        }
    }
    if (wantVis)
        sector->m_active->m_visCount = visCount;
    if (wantCol)
        sector->m_active->m_colCount = colCount;
    ((u8*)&sector->m_flags)[2] &= 0xE3;
}

// Frees a sector's active-object lists.
// PON_TEST: args=0x40000100 ret=void poke=0x400001B0:{0|0x4C000000} poke=0x4C000000:int poke=0x4C00000C:{0|0x4D000000}
// PON_TEST: poke=0x4C000010:{0|0x4E000000} poke=0x002EEC54:0x40700000 poke=0x002EFB0C:0x0004696D
PON_FUNC(0x000C1AA1) void Level_FreeActiveLists(LevelSectorEx* sector) {
    if (sector->m_active != NULL) {
        *(s32*)((u8*)g_levelGamePointers_002EEC54 + 0x9E0) -= sector->m_active->m_size;
        if (sector->m_active->m_vis != NULL)
            g_levelFree_002EFB0C(sector->m_active->m_vis);
        if (sector->m_active->m_col != NULL)
            g_levelFree_002EFB0C(sector->m_active->m_col);
        g_levelFree_002EFB0C(sector->m_active);
    }
    sector->m_active = NULL;
    ((u8*)&sector->m_flags)[2] &= 0xFD;
}

// Frees the active-object lists of every sector that has them.
// PON_TEST: args=0x40000100 ret=void poke=0x4000014C:{0|1|2|3} poke=0x4000019C:0x4C000000
// PON_TEST: poke=0x4C000000:{0|0x20000} poke=0x4C0000F0:{0|0x20000} poke=0x4C0001E0:{0x20000|0}
PON_FUNC(0x000C1B01) void Level_FreeAllActiveLists(LevelData* level) {
    LevelSectorEx* sector = (LevelSectorEx*)level->m_sectors;
    for (u32 n = level->m_sectorCount; n != 0; n--, sector++) {
        if (((u8*)&sector->m_flags)[2] & 2)
            Level_FreeActiveLists(sector);
    }
}

// Lays out three variable-size tables of a level block after its 0x20-byte
// header: each present table (+0x10: 0x2C-byte entries, +0x14: 0x20-byte,
// +0x18: 0x2C-byte) gets a 0xC-byte header {s16 count, ?, entries}; returns the end.
struct LevelTableHeader {
    s16 m_count;
    u8 m_02[6];
    u8* m_entries;                // 0x08
};
// PON_TEST: args=0x40000100,0x40100100 ret=ptr seeds=96 poke=0x40100110:{0|1} poke=0x40100114:{0|1} poke=0x40100118:{0|1}
// PON_TEST: poke=0x40000120:{0|1|2|0xFFFF} poke=0x4000012C:{0|1|3} poke=0x40000138:{0|2} poke=0x4000014C:{0|1} poke=0x40000158:{0|1}
PON_FUNC(0x000C1B2F) u8* Level_LayoutTables(u8* base, u8* rec) {
    LevelTableHeader** h = (LevelTableHeader**)(rec + 0x10);
    u8* p = base + 0x20;
    if (*h != NULL) {
        *h = (LevelTableHeader*)p;
        p += 0xC;
        (*h)->m_entries = p;
        p += (*h)->m_count * 0x2C;
    }
    h = (LevelTableHeader**)(rec + 0x14);
    if (*h != NULL) {
        *h = (LevelTableHeader*)p;
        p += 0xC;
        (*h)->m_entries = p;
        p += (*h)->m_count * 0x20;
    }
    h = (LevelTableHeader**)(rec + 0x18);
    if (*h != NULL) {
        *h = (LevelTableHeader*)p;
        p += 0xC;
        (*h)->m_entries = p;
        p += (*h)->m_count * 0x2C;
    }
    return p;
}

// =================================================================================================
// Triggers, lights and the level's path data
// =================================================================================================

// Whether trigger b (a sphere: shape 1 in the low nibble of +0x30) touches
// trigger a: a sphere (centres within the sum of the radii), a box (six planes
// +0x5C) or a plane quad (the plane at +0x38 within the radius on either side,
// four edge planes +0x5C). Other shapes never touch.
struct LevelTriggerShape {
    u8 m_00[0x30];
    u32 m_flags;                  // 0x30: low nibble the shape
    u8 m_34[4];
    Vec3 m_pos;                   // 0x38: centre (shape 4: the plane normal, distance at 0x44)
    u8 m_44[0x54 - 0x44];
    f32 m_radius;                 // 0x54
    u8 m_58[4];
    Plane* m_planes;              // 0x5C
};
// PON_FIXTURE tov: poke=0x40100130:{1|1|1|0x11|2} poke=0x40000130:{1|2|4|3|0x14|0x12} poke=0x40100154:{0x41200000|0x42C80000|0}
// PON_FIXTURE tov: poke=0x40000154:{0x41200000|0} poke=0x4000015C:0x4C000000 stub=0x0011319D:{0}
// PON_FIXTURE tov: out=0x0011319D:0:float out=0x0011319D:0@4:float out=0x0011319D:0@8:float
// PON_FIXTURE tov: stub=0x00023EAD:f{0|5|-5|20|-20|nan|100}
// PON_TEST: args=0x40000100,0x40100100 ret=bool seeds=256 use=tov
PON_FUNC(0x000C1B91) bool Level_TriggerTouches(LevelTriggerShape* a, LevelTriggerShape* b) {
    if ((u8)(b->m_flags & 0xF) != 1)
        return false;
    switch (a->m_flags & 0xF) {
    case 1: {
        Vec3 d;
        Vec3_SubTo(&d, &b->m_pos, &a->m_pos);
        f32 r = a->m_radius + b->m_radius;
        if (r * r > d.z * d.z + d.y * d.y + d.x * d.x)
            return true;
        return false;
    }
    case 2: {
        f32 r = b->m_radius;
        Plane* plane = a->m_planes;
        s32 i = 6;
        do {
            if (Level_PlaneDistance_00023EAD(&b->m_pos, plane) > (x87)r)
                return false;
            plane++;
        } while (--i > 0);
        return true;
    }
    case 4: {
        f32 r = b->m_radius;
        const Plane* face = (const Plane*)&a->m_pos;
        f32 d = (f32)Level_PlaneDistance_00023EAD(&b->m_pos, face);
        if (!(r > d))
            return false;
        if (!(d > 0.0f - r))
            return false;
        if (!((x87)r > Level_PlaneDistance_00023EAD(&b->m_pos, face)))
            return false;
        Plane* plane = a->m_planes;
        s32 i = 4;
        do {
            if (Level_PlaneDistance_00023EAD(&b->m_pos, plane) > (x87)r)
                return false;
            plane++;
        } while (--i > 0);
        return true;
    }
    }
    return false;
}

// Resets the lights (0x1DC bytes, sector +0x70, count +0x44) of a sector:
// flag 8 clears 0x10 / 0x1000 / 0x4000; a light with 4 but not 0x2000 loses 0x4000.
// PON_TEST: args=0x40000100 ret=void poke=0x40000144:{0|1|2} poke=0x40000170:0x4C000000
// PON_TEST: poke=0x4C000000:{0|8|0x5018|0x4004|0x6004|0xFFFFFFFF|0x500C} poke=0x4C0001DC:{0x5018|0x4004}
PON_FUNC(0x000C1CD0) void Level_ResetLights(LevelSectorEx* sector) {
    u32* light = *(u32**)((u8*)sector + 0x70);
    for (u32 n = *(u32*)((u8*)sector + 0x44); n != 0; n--) {
        u32 f = *light;
        if (f & 8)
            *light = f & 0xFFFFAFEF;
        f = *light;
        if ((f & 4) && !(f & 0x2000))
            *light = f & ~0x4000u;
        light += 0x1DC / 4;
    }
}

// Lays out the two tables (+0x1D0, +0x1D8: 0xC-byte header and 0x2C-byte
// entries) of each light of a sector that has flag 0x80; returns the end.
// PON_TEST: args=0x40000100,0x40100100 ret=ptr seeds=96 poke=0x40100144:{0|1|2|-1} poke=0x40100170:0x4C000000
// PON_TEST: poke=0x4C000000:{0|0x80} poke=0x4C0001D0:{0|1} poke=0x4C0001D8:{0|1} poke=0x4C0001DC:{0x80|0} poke=0x4C0003AC:{0|1}
// PON_TEST: poke=0x4C0003B4:{1|0} poke=0x40000100:{0|1|3} poke=0x4000010C:{1|2} poke=0x40000118:{0|2} poke=0x40000124:{0|5}
PON_FUNC(0x000C1D0C) u8* Level_LayoutLightTables(u8* p, LevelSectorEx* sector) {
    u8* light = *(u8**)((u8*)sector + 0x70);
    s32 n = *(s32*)((u8*)sector + 0x44);
    if (n <= 0)
        return p;
    do {
        if (light[0] & 0x80) {
            LevelTableHeader** h = (LevelTableHeader**)(light + 0x1D0);
            if (*h != NULL) {
                *h = (LevelTableHeader*)p;
                p += 0xC;
                (*h)->m_entries = p;
                p += (*h)->m_count * 0x2C;
            }
            h = (LevelTableHeader**)(light + 0x1D8);
            if (*h != NULL) {
                *h = (LevelTableHeader*)p;
                p += 0xC;
                (*h)->m_entries = p;
                p += (*h)->m_count * 0x2C;
            }
        }
        light += 0x1DC;
    } while (--n != 0);
    return p;
}

// Lays out the level's path data at `data`: +0x50 records of 0x18 bytes, then
// +0x54 nodes (0x3C bytes: flag 1 gets a 0xD0-byte block at +0x38, a word
// count at +0x1A an even-sized word array at the same +0x38), then +0x58
// edges (0x7C bytes) whose node indices (+8, +0xC) become pointers; an edge
// longer than 300 (not flag 0x10) gets flag 8. Returns the end.
struct LevelPathNode {
    u8 m_flags;                   // 0x00
    u8 m_01[3];
    Vec3 m_pos;                   // 0x04
    u8 m_10[0x1A - 0x10];
    u16 m_wordCount;              // 0x1A
    u8 m_1C[0x38 - 0x1C];
    u8* m_data;                   // 0x38
};
struct LevelPathEdge {
    u8 m_flags;                   // 0x00: 0x10 short, 8 long
    u8 m_01[7];
    LevelPathNode* m_from;        // 0x08: an index in the file
    LevelPathNode* m_to;          // 0x0C
};
struct LevelPaths {
    u8 m_00[0x50];
    s32 m_count50;                // 0x50
    s32 m_nodeCount;              // 0x54
    s32 m_edgeCount;              // 0x58
    u8 m_5C[0x80 - 0x5C];
    u8* m_data;                   // 0x80
    u8* m_nodes;                  // 0x84
    u8* m_edges;                  // 0x88
};
// PON_FIXTURE lp: poke=0x40000150:{0|1|2} poke=0x40000154:{0|1|2|3} poke=0x40000158:{0|1|2}
// PON_FIXTURE lp: poke=0x40100100:{0|1|0x11} poke=0x4010011A:{0|1|2|0xFFFF} poke=0x40100118:{0|1} poke=0x40100132:{0|1}
// PON_FIXTURE lp: poke=0x40100154:{1|0} poke=0x40100156:{0|3} poke=0x40100190:{0|1}
// PON_FIXTURE lp: poke=0x40100118:{0|0x10} poke=0x40100120:{0|1} poke=0x40100124:{0|1} poke=0x40100130:{0|0x10} poke=0x40100138:{0|1} poke=0x4010013C:{1|0}
// PON_FIXTURE lp: poke=0x401001A0:{0|0x10} poke=0x401001A8:{0|1} poke=0x401001AC:{1|0}
// PON_FIXTURE lp: stub=0x001132E8:f{0|90000|90000.01|1e6|nan}
// PON_TEST: args=0x40000100,0x40100100 ret=ptr seeds=256 use=lp
PON_FUNC(0x000C1D76) u8* Level_LayoutPaths(LevelPaths* level, u8* data) {
    u8* nodes = data + level->m_count50 * 0x18;
    s32 n = level->m_nodeCount;
    u8* edges = nodes + n * 0x3C;
    u8* p = edges + level->m_edgeCount * 0x7C;
    level->m_data = data;
    level->m_nodes = nodes;
    level->m_edges = edges;
    LevelPathNode* node = (LevelPathNode*)nodes;
    for (; n > 0; n--) {
        if (node->m_flags & 1) {
            node->m_data = p;
            p += 0xD0;
        }
        node = (LevelPathNode*)((u8*)node + 0x3C);
    }
    n = level->m_nodeCount;
    node = (LevelPathNode*)level->m_nodes;
    for (; n > 0; n--) {
        u16 count = node->m_wordCount;
        if (count != 0) {
            node->m_data = p;
            p += ((count + 1) & ~1) * 2;
        }
        node = (LevelPathNode*)((u8*)node + 0x3C);
    }
    u8* base = level->m_nodes;
    LevelPathEdge* e = (LevelPathEdge*)edges;
    for (s32 m = level->m_edgeCount; m > 0; m--) {
        LevelPathNode* from = (LevelPathNode*)(base + (s32)e->m_from * 0x3C);
        LevelPathNode* to = (LevelPathNode*)(base + (s32)e->m_to * 0x3C);
        e->m_from = from;
        e->m_to = to;
        if (!(e->m_flags & 0x10) && Vec3_DistanceSq(&from->m_pos, &to->m_pos) > (x87)90000.0f)
            e->m_flags |= 8;
        else
            e->m_flags &= ~8;
        e = (LevelPathEdge*)((u8*)e + 0x7C);
    }
    return p;
}

// Finds the level's start trigger (flag 0x80): without a player spawn id
// (player +0x4C) first in the start sector (+0x64), else the first one of any
// sector with that id at +0x34 (the sector becomes the start sector). Its
// position becomes the start position (+0x68) and its direction the start
// heading (+0x80, degrees + 180). Returns the trigger or NULL.
x87 Level_Atan2_00027528(f32 y, f32 x);
PON_REF(0x00027528, &Level_Atan2_00027528);
extern u8* g_levelPlayer_002CF220;   // the player object (SX3Player.h's g_pPlayer)
PON_REF(0x002CF220, &g_levelPlayer_002CF220);
struct LevelStart {
    u8 m_00[0x4C];
    s32 m_sectorCount;            // 0x4C
    u8 m_50[0x64 - 0x50];
    s32 m_startSector;            // 0x64
    Vec3 m_startPos;              // 0x68
    u8 m_74[0x80 - 0x74];
    f32 m_startHeading;           // 0x80
    u8 m_84[0x9C - 0x84];
    u8* m_sectors;                // 0x9C
};
// PON_FIXTURE fs: poke=0x002CF220:0x40700000 poke=0x4070004C:{0|0|7}
// PON_FIXTURE fs: poke=0x4000014C:{0|1|2} poke=0x40000164:{-1|0|1} poke=0x4000019C:0x4C000000
// PON_FIXTURE fs: poke=0x4C000034:{0|1|2} poke=0x4C00006C:0x4D000000 poke=0x4C000124:{0|1|2} poke=0x4C00015C:0x4D100000
// PON_FIXTURE fs: poke=0x4D000030:{0|0x80} poke=0x4D000034:{7|8} poke=0x4D0000B8:{0x80|0} poke=0x4D0000BC:{7|8}
// PON_FIXTURE fs: poke=0x4D100030:{0x80|0} poke=0x4D100034:{7|8} poke=0x4D1000B8:{0x80|0} poke=0x4D1000BC:{7|8}
// PON_FIXTURE fs: stub=0x00027528:f{0|1|-3.14159|0.5}
// PON_TEST: args=0x40000100 ret=ptr seeds=256 use=fs
PON_FUNC(0x000C1E53) u8* Level_FindStartTrigger(LevelStart* level) {
    s32 spawn = *(s32*)(g_levelPlayer_002CF220 + 0x4C);
    s32 i = 0;
    u8* t;
    if (spawn == 0 && level->m_startSector >= 0) {
        u8* sector = level->m_sectors + level->m_startSector * 0xF0;
        t = *(u8**)(sector + 0x6C);
        for (s32 n = *(s32*)(sector + 0x34); n > 0; n--) {
            if (t[0x30] & 0x80)
                goto found;
            t += 0x88;
        }
    }
    {
        u8* sector = level->m_sectors;
        for (; i < level->m_sectorCount; i++, sector += 0xF0) {
            s32 n = *(s32*)(sector + 0x34);
            if (n == 0)
                continue;
            t = *(u8**)(sector + 0x6C);
            for (; n > 0; n--) {
                if ((t[0x30] & 0x80) && (spawn == 0 || *(s32*)(t + 0x34) == spawn)) {
                    level->m_startPos = *(Vec3*)(t + 0x38);
                    x87 a = Level_Atan2_00027528(*(f32*)(t + 0x48), *(f32*)(t + 0x50));
                    level->m_startSector = i;
                    level->m_startHeading = (f32)(a * (x87)57.295776f + (x87)180.0f);
                    return t;
                }
                t += 0x88;
            }
        }
    }
    return NULL;
found:
    level->m_startPos = *(Vec3*)(t + 0x38);
    level->m_startHeading =
        (f32)(Level_Atan2_00027528(*(f32*)(t + 0x48), *(f32*)(t + 0x50)) * (x87)57.295776f + (x87)180.0f);
    return t;
}

// Gives a RIM (+0x64) its 0x54-byte, cleared "BGobjexheader".
// PON_TEST: args=0x40000100 ret=void stub=0x002EFB00:{0x4C000000} poke=0x002EFB00:0x0004696D
PON_FUNC(0x000C1F4D) void Level_CreateObjectHeader(u8* rim) {
    void* h = g_levelAlloc_002EFB00(0x54, "BGobjexheader");
    memset(h, 0, 0x54);
    *(void**)(rim + 0x64) = h;
}

// The sector with id `id` (+0xC), or NULL.
// PON_TEST: args=0x40000100,{0|5|7|-1} ret=ptr poke=0x4000014C:{0|1|2|3} poke=0x4000019C:0x4C000000
// PON_TEST: poke=0x4C00000C:{5|7} poke=0x4C0000FC:{7|-1} poke=0x4C0001EC:{0|5}
PON_FUNC(0x000C1F73) u8* Level_FindSectorById(LevelData* level, s32 id) {
    u8* sector = (u8*)level->m_sectors;
    for (s32 n = level->m_sectorCount; n > 0; n--) {
        if (*(s32*)(sector + 0xC) == id)
            return sector;
        sector += 0xF0;
    }
    return NULL;
}

// =================================================================================================
// RIM scripts: binding a script's object references
// =================================================================================================

s32 Game_LowMemoryMode_000F5967();
PON_REF(0x000F5967, &Game_LowMemoryMode_000F5967);
u8* Level_CamPathFixup_0004F4C2(u8* data, u8* path);   // AnimEd/Camera.h's CamPath_Fixup
PON_REF(0x0004F4C2, &Level_CamPathFixup_0004F4C2);
struct LevelRimExecute {          // gamepointers +0x410 (RimExecute.h's CRimExecute)
    bool Start(void* rim);        // 0x0012BF73
};
PON_REF(0x0012BF73, &LevelRimExecute::Start);

// An object reference of a script (0x28 bytes): name, the id of its sector
// (0: level-wide), its handle (type in bits 18-22) and the object found.
struct LevelRimRef {
    char m_name[0x18];
    s32 m_sector;                 // 0x18
    u32 m_handle;                 // 0x1C
    u8* m_object;                 // 0x20: the object (low memory: its index in the header's list)
    u8 m_24[4];
};
PON_SIZE(LevelRimRef, 0x28);
struct LevelRimParam {
    s32 m_type;
    s32 m_value;
};
struct LevelRimCommand {          // RimTypes.h's RimCommand
    u8 m_00[4];
    u8 m_flags;                   // 0x04: 8 its parameters 3-5 are command indices (jumps)
    u8 m_05[3];
    LevelRimParam* m_params;      // 0x08
    u8 m_0C[4];
};
struct LevelRimFrame {            // RimTypes.h's RimFrame
    u16 m_frame;
    u16 m_count;
    LevelRimCommand* m_commands;
};
struct LevelRim {                 // RimTypes.h's CRim
    u8 m_00[4];
    u8 m_flags04;                 // 0x04: 0x40 its references are in the sector given, 4 not started
    u8 m_flags05;                 // 0x05: 4 low-memory reference list, 8 jumps already bound
    u8 m_06[0x12 - 0x06];
    u16 m_12;
    u16 m_refCount;               // 0x14
    u16 m_frameCount;             // 0x16
    LevelRimRef* m_refs;          // 0x18
    LevelRimFrame* m_frames;      // 0x1C
};
// A script header (RimTypes.h's RimHeader).
struct LevelRimHeader {
    char m_name[0x40];
    u32 m_flags;                  // 0x40: 4 not started
    LevelRim* m_rim;              // 0x44
    u8 m_48[0x68 - 0x48];
    s32 m_id;                     // 0x68
    u8* m_locals;                 // 0x6C: the group the script belongs to (gameRimExeGroup.h's RimGroup)
    u8 m_70[4];
    u8* m_data;                   // 0x74: objects of a script loaded without a level / the low-memory list
};
// The level as the binder searches it.
struct LevelBind {
    u8 m_00[0x4C];
    s32 m_sectorCount;            // 0x4C
    s32 m_camPathCount;           // 0x50
    s32 m_count54;                // 0x54
    u8 m_58[0x60 - 0x58];
    s32 m_markerCount;            // 0x60
    u8 m_64[0x9C - 0x64];
    u8* m_sectors;                // 0x9C
    u8* m_camPaths;               // 0xA0: 0xE0 bytes, handle +0x1C
    u8 m_A4[0xB0 - 0xA4];
    u8* m_markers;                // 0xB0: 0x94 bytes, handle +0x7C
    u8* m_B4;                     // 0xB4: 0x7C bytes, handle +0x68
};

// Searches `count` records of `size` bytes (or, from a script group, `count`
// pointers) for the handle at `offset`.
#define LEVEL_FIND(list, count, size, offset)                                  \
    for (s32 n_ = (count); n_ > 0; n_--) {                                     \
        if (*(u32*)((list) + (offset)) == handle) {                           \
            obj = (list);                                                      \
            goto check;                                                        \
        }                                                                      \
        (list) += (size);                                                      \
    }                                                                          \
    goto missing;
#define LEVEL_FIND_PTR(table, count, offset)                                   \
    {                                                                          \
        u8** p_ = (u8**)(table);                                               \
        for (s32 n_ = (count); n_ > 0; n_--) {                                 \
            u8* o_ = *p_++;                                                    \
            if (*(u32*)(o_ + (offset)) == handle) {                           \
                obj = o_;                                                      \
                goto check;                                                    \
            }                                                                  \
        }                                                                      \
        goto missing;                                                          \
    }

// Binds a script's object references: without a level the objects follow in
// the script's own data (+0x74: lights with their tables, camera paths,
// emitters, space warps); otherwise each handle is looked up by type in the
// script's group, its sector (by id, or the sector given when the script says
// so) or the level (lights and camera paths of handle sector 0, markers, ...).
// Missing handles are reported. In low-memory mode the references hold
// indices into a list of the objects. Then the jump parameters of the
// commands become command pointers (once), the script is started unless its
// header says not, and the script of the player's spawn point is started.
// PON_FIXTURE rb: poke=0x40000140:{0|4} poke=0x40000144:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x40000168:{0|7}
// PON_FIXTURE rb: poke=0x4000016C:{0|0|0x4D000000} poke=0x40000174:0x4E000000
// PON_FIXTURE rb: poke=0x4C000004:{0|0x40|0x44|0x800|0x840|0x400|0x8040} poke=0x4C000010:{0|0x10000|0x30000} poke=0x4C000014:{0|1|2|3|0x10002|0x20001|0x20003|0x10003}
// PON_FIXTURE rb: poke=0x4C000018:0x4C100000 poke=0x4C00001C:0x4C200000
// PON_FIXTURE rb: poke=0x4C100018:{0|7|0} poke=0x4C10001C:{0|0x40005|0x80005|0xC0005|0x140005|0x180005|0x1C0005|0x2C0005|0x300005|0x340005|0x380005|0x400005|0x440005}
// PON_FIXTURE rb: poke=0x4C100040:{0|7|0} poke=0x4C100044:{0|0x40005|0x80005|0xC0005|0x140005|0x180005|0x1C0005|0x2C0005|0x300005|0x340005|0x380005|0x400005|0x440005}
// PON_FIXTURE rb: poke=0x4C100068:{0|7|0} poke=0x4C10006C:{0|0x40005|0x80005|0xC0005|0x140005|0x180005|0x1C0005|0x2C0005|0x300005|0x340005|0x380005|0x400005|0x440005}
// PON_FIXTURE rb: poke=0x4C200000:{0|0x10000|0x20000} poke=0x4C200004:0x4C300000 poke=0x4C200008:{0x10000|0x20000} poke=0x4C20000C:0x4C300000
// PON_FIXTURE rb: poke=0x4C300004:{0|8|0xF7|0xFF} poke=0x4C300008:0x4C400000 poke=0x4C300014:{8|0} poke=0x4C300018:0x4C400000
// PON_FIXTURE rb: poke=0x4C40001C:{0|1|2} poke=0x4C400024:{0|3} poke=0x4C40002C:{1|5}
// PON_FIXTURE rb: stub=0x000F5967:{0|0|1} stub=0x002EFB00:{0x4F000000} poke=0x002EFB00:0x0004696D
// PON_FIXTURE rb: stub=0x000C1F73:{0x4D100000|0x4D100000|0} stub=0x0004F4C2:{0x4E000800}
// PON_FIXTURE rb: poke=0x4E000000:{0|0x80} poke=0x4E0001D0:{0|1} poke=0x4E0001D8:{0|1} poke=0x4E0001DC:{1|2}
// PON_FIXTURE rb: poke=0x002EEC54:0x40700000 poke=0x40700410:{0|0x40800000|0x40800000} poke=0x002CF220:0x40900000 poke=0x40900050:{0|7}
// The level: sectors, camera paths, the 0x7C-byte records, markers.
// PON_FIXTURE rb: poke=0x4010014C:{0|1|2} poke=0x4010019C:0x4D100000 poke=0x40100150:{0|1|2} poke=0x401001A0:0x4D200000
// PON_FIXTURE rb: poke=0x40100154:{0|1|2} poke=0x401001B4:0x4D300000 poke=0x40100160:{0|1|2} poke=0x401001B0:0x4D400000
// PON_FIXTURE rb: poke=0x4D20001C:{0x7FFFFFFF|0x2C0005} poke=0x4D2000FC:0x2C0005 poke=0x4D300068:{0x7FFFFFFF|0x7FFFFFFF|0x380005} poke=0x4D3000E4:0x380005 poke=0x4D40007C:{0x7FFFFFFF|0x180005} poke=0x4D400110:0x180005
// The sector 0x4D100000 (and the lights of the next one, 0x4D1000F0).
// PON_FIXTURE rb: poke=0x4D100030:{0|1|2} poke=0x4D100068:0x4E100000 poke=0x4D100034:{0|1|2} poke=0x4D10006C:0x4E200000
// PON_FIXTURE rb: poke=0x4D100038:{0|1|2} poke=0x4D10008C:0x4E300000 poke=0x4D10003C:{0|1|2} poke=0x4D100090:0x4E400000
// PON_FIXTURE rb: poke=0x4D100040:{0|1|2} poke=0x4D100094:0x4E500000 poke=0x4D100044:{0|1|2} poke=0x4D100070:0x4E600000
// PON_FIXTURE rb: poke=0x4D100054:{0|1|2} poke=0x4D100084:0x4E700000 poke=0x4D10005C:{0|1|2} poke=0x4D100098:0x4E800000
// PON_FIXTURE rb: poke=0x4D100060:{0|1|2} poke=0x4D10009C:0x4E900000
// PON_FIXTURE rb: poke=0x4D100134:{0|1|2} poke=0x4D100160:0x4E600000
// PON_FIXTURE rb: poke=0x4E100058:{0x7FFFFFFF|0x80005} poke=0x4E1000E8:0x80005 poke=0x4E200034:{0x7FFFFFFF|0x140005} poke=0x4E2000BC:0x140005
// PON_FIXTURE rb: poke=0x4E300004:{0x7FFFFFFF|0x340005} poke=0x4E30002C:0x340005 poke=0x4E400004:{0x7FFFFFFF|0x300005} poke=0x4E40005C:0x300005
// PON_FIXTURE rb: poke=0x4E500008:{0x7FFFFFFF|0x400005} poke=0x4E50006C:0x400005 poke=0x4E600004:{0x7FFFFFFF|0xC0005} poke=0x4E6001E0:0xC0005
// PON_FIXTURE rb: poke=0x4E700020:{0x7FFFFFFF|0x1C0005} poke=0x4E70005C:0x1C0005 poke=0x4E800068:{0x7FFFFFFF|0x380005} poke=0x4E8000E4:0x380005
// PON_FIXTURE rb: poke=0x4E900024:{0x7FFFFFFF|0x440005} poke=0x4E90009C:0x440005
// The script's group: pointer lists to the same records.
// PON_FIXTURE rb: poke=0x4D000038:{0|0x10001|0x20002|0x10002} poke=0x4D00003C:{0|0x10001|0x20002|0x20001}
// PON_FIXTURE rb: poke=0x4D000040:{0|1|2|2} poke=0x4D000044:{0|0x10001|0x20002|0x10002}
// PON_FIXTURE rb: poke=0x4D000058:0x4D500000 poke=0x4D00005C:0x4D500100 poke=0x4D000060:0x4D500200 poke=0x4D000064:0x4D500300
// PON_FIXTURE rb: poke=0x4D000068:0x4D500400 poke=0x4D00006C:0x4D500500 poke=0x4D000070:0x4D500600 poke=0x4D000074:0x4D500700
// PON_FIXTURE rb: poke=0x4D500000:0x4E100000 poke=0x4D500004:0x4E100090 poke=0x4D500100:0x4E200000 poke=0x4D500104:0x4E200088
// PON_FIXTURE rb: poke=0x4D500200:0x4E800000 poke=0x4D500204:0x4E80007C poke=0x4D500300:0x4E400000 poke=0x4D500304:0x4E400058
// PON_FIXTURE rb: poke=0x4D500400:0x4E500000 poke=0x4D500404:0x4E500064 poke=0x4D500500:0x4E600000 poke=0x4D500504:0x4E6001DC
// PON_FIXTURE rb: poke=0x4D500600:0x4E300000 poke=0x4D500604:0x4E300028 poke=0x4D500700:0x4E700000 poke=0x4D500704:0x4E70003C
// PON_TEST: args=0x40000100,{0|0x40100100|0x40100100},{0|0x4D100000} ret=void seeds=768 use=rb
PON_FUNC(0x000C1F98) void Level_BindRim(LevelRimHeader* h, LevelBind* level, u8* sector) {
    LevelRim* rim = h->m_rim;
    if (rim == NULL)
        return;
    u8* data = h->m_data;
    u8 sameSector = (rim->m_flags04 >> 6) & 1;
    rim->m_12 &= 1;
    u8 lowMem = 0;
    if (h->m_locals != NULL) {
        lowMem = Game_LowMemoryMode_000F5967() != 0;
        if (lowMem) {
            rim->m_flags05 |= 4;
            h->m_data = (u8*)g_levelAlloc_002EFB00(rim->m_refCount * 4, "lowmemptrlist");
        }
    }
    LevelRimRef* ref = rim->m_refs;
    for (s32 i = 0; i < (s32)rim->m_refCount; i++, ref++) {
        u32 handle = ref->m_handle;
        u8* obj = NULL;
        u32 type = (handle >> 18) & 0x1F;
        if (level == NULL) {
            switch (type) {
            case 3: {
                obj = data;
                data += 0x1DC;
                if (obj[0] & 0x80) {
                    LevelTableHeader** t = (LevelTableHeader**)(obj + 0x1D0);
                    if (*t != NULL) {
                        *t = (LevelTableHeader*)data;
                        data += 0xC;
                        (*t)->m_entries = data;
                        data += (*t)->m_count * 0x2C;
                    }
                    t = (LevelTableHeader**)(obj + 0x1D8);
                    if (*t != NULL) {
                        *t = (LevelTableHeader*)data;
                        data += 0xC;
                        (*t)->m_entries = data;
                        data += (*t)->m_count * 0x2C;
                    }
                }
                goto check;
            }
            case 0xB:
                obj = data;
                data = Level_CamPathFixup_0004F4C2(data + 0xE0, data);
                *(u32*)(obj + 0x28) = 0;
                *(u32*)(obj + 0x2C) = 0;
                goto check;
            case 0xC:
                obj = data;
                data += 0x58;
                goto check;
            case 0x10:
                obj = data;
                data += 0x64;
                goto check;
            }
            goto missing;
        }
        if (ref->m_sector == 0) {
            if (type == 3) {
                u8* s = level->m_sectors;
                s32 count = level->m_sectorCount;
                for (s32 j = 0; j < count; j++, s += 0xF0) {
                    s32 lights = *(s32*)(s + 0x44);
                    u8* light = *(u8**)(s + 0x70);
                    for (s32 k = 0; k < lights; k++, light += 0x1DC) {
                        if (*(u32*)(light + 4) == handle) {
                            obj = light;
                            j = count;
                            break;
                        }
                    }
                }
                goto check;
            }
            if (type == 0xB) {
                u8* p = level->m_camPaths;
                LEVEL_FIND(p, level->m_camPathCount, 0xE0, 0x1C)
            }
            goto missing;
        }
        if (sector == NULL || !sameSector)
            sector = Level_FindSectorById((LevelData*)level, ref->m_sector);
        if (sector == NULL)
            goto missing;
        switch (type) {
        case 2: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x58), *(s16*)(g + 0x38), 0x58)
            u8* p = *(u8**)(sector + 0x68);
            LEVEL_FIND(p, *(s32*)(sector + 0x30), 0x90, 0x58)
        }
        case 3: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x6C), *(s16*)(g + 0x38), 4)
            u8* p = *(u8**)(sector + 0x70);
            LEVEL_FIND(p, *(s32*)(sector + 0x44), 0x1DC, 4)
        }
        case 5: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x5C), *(s16*)(g + 0x3A), 0x34)
            u8* p = *(u8**)(sector + 0x6C);
            LEVEL_FIND(p, *(s32*)(sector + 0x34), 0x88, 0x34)
        }
        case 6: {
            u8* p = level->m_markers;
            LEVEL_FIND(p, level->m_markerCount, 0x94, 0x7C)
        }
        case 7: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x74), *(s16*)(g + 0x46), 0x20)
            u8* p = *(u8**)(sector + 0x84);
            LEVEL_FIND(p, *(s32*)(sector + 0x54), 0x3C, 0x20)
        }
        case 0xC: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x64), *(s16*)(g + 0x3E), 4)
            u8* p = *(u8**)(sector + 0x90);
            LEVEL_FIND(p, *(s32*)(sector + 0x3C), 0x58, 4)
        }
        case 0xD: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x70), *(s16*)(g + 0x44), 4)
            u8* p = *(u8**)(sector + 0x8C);
            LEVEL_FIND(p, *(s32*)(sector + 0x38), 0x28, 4)
        }
        case 0xE: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x60), *(s16*)(g + 0x3C), 0x68)
            u8* p = level->m_B4;
            for (s32 n = level->m_count54; n > 0; n--) {
                if (*(u32*)(p + 0x68) == handle) {
                    obj = p;
                    goto store;
                }
                p += 0x7C;
            }
            p = *(u8**)(sector + 0x98);
            LEVEL_FIND(p, *(s32*)(sector + 0x5C), 0x7C, 0x68)
        }
        case 0x10: {
            u8* g = h->m_locals;
            if (g != NULL)
                LEVEL_FIND_PTR(*(u8**)(g + 0x68), *(s16*)(g + 0x40), 8)
            u8* p = *(u8**)(sector + 0x94);
            LEVEL_FIND(p, *(s32*)(sector + 0x40), 0x64, 8)
        }
        case 0x11: {
            u8* p = *(u8**)(sector + 0x9C);
            LEVEL_FIND(p, *(s32*)(sector + 0x60), 0x78, 0x24)
        }
        }
        goto missing;
    check:
        if (obj != NULL)
            goto store;
    missing:
        if (ref->m_handle != 0)
            RimTrace("RIM ERROR: unable to find %s, handle %x for type %d in %s\n", ref, handle, type, h);
    store:
        if (lowMem) {
            ((u8**)h->m_data)[i] = obj;
            obj = (u8*)i;
        }
        ref->m_object = obj;
    }
    if (!(rim->m_flags05 & 8)) {
        LevelRimFrame* frame = rim->m_frames;
        for (s32 n = rim->m_frameCount; n > 0; n--, frame++) {
            LevelRimCommand* base = frame->m_commands;
            s32 count = frame->m_count;
            if (count <= 0)
                continue;
            LevelRimCommand* c = base;
            do {
                if ((c->m_flags >> 3) & 1) {
                    c->m_params[3].m_value = c->m_params[3].m_value * 0x10 + (s32)base;
                    c->m_params[4].m_value = c->m_params[4].m_value * 0x10 + (s32)base;
                    c->m_params[5].m_value = c->m_params[5].m_value * 0x10 + (s32)base;
                }
                c++;
            } while (--count != 0);
        }
    }
    LevelRimExecute* exec = *(LevelRimExecute**)((u8*)g_levelGamePointers_002EEC54 + 0x410);
    if (exec != NULL && !(h->m_flags & 4))
        exec->Start(rim);
    if (*(LevelRimExecute**)((u8*)g_levelGamePointers_002EEC54 + 0x410) != NULL &&
        *(s32*)(g_levelPlayer_002CF220 + 0x50) == h->m_id) {
        h->m_flags &= ~4u;
        rim->m_flags04 &= ~4;
        (*(LevelRimExecute**)((u8*)g_levelGamePointers_002EEC54 + 0x410))->Start(rim);
    }
}
#undef LEVEL_FIND
#undef LEVEL_FIND_PTR

// Loads and binds the level's scripts: first the level-wide ones (+0xB4,
// count +0x54), then per sector its scripts (+0x98, count +0x5C), which are
// first added to their object group (+0x6C: an index into the sector's groups,
// -1 none). The debug setting +0x2EC can restrict loading to scripts with
// (2, 5) or without (3, 6) flag 0x100.
bool Level_RimLoad_0012C744(LevelRimHeader* h, u8 reload, u8 inPlace);   // rimRunTime.h's Rim_Load
PON_REF(0x0012C744, &Level_RimLoad_0012C744);
struct LevelDebugSettingsRim {
    u8 m_000[0x2EC];
    s32 m_rimFilter;              // 0x2EC
};
// PON_FIXTURE lr: poke=0x002EF594:0x40700000 poke=0x407002EC:{0|2|3|5|6|1}
// PON_FIXTURE lr: poke=0x40000154:{0|1|2} poke=0x400001B4:0x4C000000 poke=0x4C000040:{0|0x100} poke=0x4C0000BC:{0x100|0}
// PON_FIXTURE lr: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE lr: poke=0x4D00005C:{0|1|2|-1} poke=0x4D000098:0x4E000000 poke=0x4D00009C:0x4E100000
// PON_FIXTURE lr: poke=0x4D00014C:{2|0} poke=0x4D000188:0x4E000000 poke=0x4D00018C:0x4E100000
// PON_FIXTURE lr: poke=0x4E000040:{0|0x100} poke=0x4E00006C:{-1|0|1} poke=0x4E0000BC:{0x100|0} poke=0x4E0000E8:{1|-1}
// PON_FIXTURE lr: poke=0x4E10003C:{0|1} poke=0x4E100060:0x4E200000 poke=0x4E1000B4:{0|2} poke=0x4E1000D8:0x4E300000
// PON_FIXTURE lr: stub=0x0012C744:{0|1|1}
// PON_TEST: args=0x40000100 ret=void seeds=256 use=lr
PON_FUNC(0x000C25AE) void Level_LoadRims(LevelBind* level) {
    s32 mode = ((LevelDebugSettingsRim*)g_levelDebugSettings_002EF594)->m_rimFilter;
    u32 want = 0;
    u8 filter = 0;
    if (mode == 3 || mode == 6) {
        want = 0;
        filter = 1;
    } else if (mode == 2 || mode == 5) {
        want = 0x100;
        filter = 1;
    }
    LevelRimHeader* h = (LevelRimHeader*)level->m_B4;
    for (s32 n = level->m_count54; n > 0; n--) {
        if (filter && (h->m_flags & 0x100) != want)
            RimTrace("Skipping %s\n", h);
        else if (!Level_RimLoad_0012C744(h, 0, 0))
            RimTrace("warning! Failed to load rim: %s\n", h);
        else
            Level_BindRim(h, level, NULL);
        h = (LevelRimHeader*)((u8*)h + 0x7C);
    }
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 count = *(s32*)(sector + 0x5C);
        if (count == 0)
            continue;
        h = *(LevelRimHeader**)(sector + 0x98);
        for (s32 n = count; n > 0; n--) {
            if (!filter || (h->m_flags & 0x100) == want) {
                s32 index = (s32)h->m_locals;
                if (index < 0) {
                    h->m_locals = NULL;
                } else {
                    u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                    h->m_locals = group;
                    (*(LevelRimHeader***)(group + 0x60))[*(s16*)(group + 0x3C)] = h;
                    (*(s16*)(h->m_locals + 0x3C))++;
                }
            }
            h = (LevelRimHeader*)((u8*)h + 0x7C);
        }
        h = *(LevelRimHeader**)(sector + 0x98);
        for (s32 n = *(s32*)(sector + 0x5C); n > 0; n--) {
            if (filter && (h->m_flags & 0x100) != want)
                RimTrace("Skipping %s\n", h);
            else if (!Level_RimLoad_0012C744(h, 0, 0))
                RimTrace("warning! Failed to load rim: %s\n", h);
            else
                Level_BindRim(h, level, sector);
            h = (LevelRimHeader*)((u8*)h + 0x7C);
        }
    }
}

// Links the level's sound objects (0x28 bytes, sector +0x8C, count +0x38):
// +0x1C an object index (the object's matrix), +0x24 a group index (the sound
// is added to the group's list +0x70, count +0x44); -1 means none.
// PON_FIXTURE ls: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE ls: poke=0x4D000038:{0|1|2|-1} poke=0x4D00008C:0x4E000000 poke=0x4D000068:0x4E100000 poke=0x4D00009C:0x4E200000
// PON_FIXTURE ls: poke=0x4D000128:{2|0} poke=0x4D00017C:0x4E000000 poke=0x4D000158:0x4E100000 poke=0x4D00018C:0x4E200000
// PON_FIXTURE ls: poke=0x4E00001C:{-1|0|2} poke=0x4E000024:{-1|0|1} poke=0x4E000044:{1|-1} poke=0x4E00004C:{1|-1}
// PON_FIXTURE ls: poke=0x4E200044:{0|1} poke=0x4E200070:0x4E300000 poke=0x4E2000BC:{0|2} poke=0x4E2000E8:0x4E400000
// PON_TEST: args=0x40000100 ret=void seeds=128 use=ls
PON_FUNC(0x000C272F) void Level_LinkSounds(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x38);
        if (n == 0 || n <= 0)
            continue;
        u8* snd = *(u8**)(sector + 0x8C);
        do {
            s32 object = *(s32*)(snd + 0x1C);
            if (object < 0)
                *(u8**)(snd + 0x1C) = NULL;
            else
                *(u8**)(snd + 0x1C) = *(u8**)(sector + 0x68) + object * 0x90;
            s32 index = *(s32*)(snd + 0x24);
            if (index < 0) {
                *(u8**)(snd + 0x24) = NULL;
            } else {
                u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                *(u8**)(snd + 0x24) = group;
                (*(u8***)(group + 0x70))[*(s16*)(group + 0x44)] = snd;
                (*(s16*)(*(u8**)(snd + 0x24) + 0x44))++;
            }
            snd += 0x28;
        } while (--n != 0);
    }
}

// The trigger of a sector with the id `id` (+0x34), or NULL.
// PON_TEST: args={0|5|7},0x40000100 ret=ptr poke=0x40000134:{0|1|2|3} poke=0x4000016C:0x4C000000
// PON_TEST: poke=0x4C000034:{5|7} poke=0x4C0000BC:{7|0} poke=0x4C000144:{0|5}
PON_FUNC(0x000C27AA) u8* Level_FindSectorTrigger(s32 id, u8* sector) {
    u8* t = *(u8**)(sector + 0x6C);
    for (s32 n = *(s32*)(sector + 0x34); n > 0; n--) {
        if (*(s32*)(t + 0x34) == id)
            return t;
        t += 0x88;
    }
    return NULL;
}

// The trigger of any sector with the id `id`, or NULL.
// PON_TEST: args={0|5|7},0x40000100 ret=ptr poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_TEST: poke=0x4D000034:{0|1|2} poke=0x4D00006C:0x4C000000 poke=0x4D000124:{0|2} poke=0x4D00015C:0x4C100000
// PON_TEST: poke=0x4C000034:{5|1} poke=0x4C0000BC:{3|0} poke=0x4C100034:{7|1} poke=0x4C1000BC:{5|7}
PON_FUNC(0x000C27CC) u8* Level_FindTrigger(s32 id, LevelBind* level) {
    u8* sector = level->m_sectors;
    s32 s = level->m_sectorCount;
    if (s <= 0)
        return NULL;
    do {
        s32 n = *(s32*)(sector + 0x34);
        if (n != 0) {
            u8* t = *(u8**)(sector + 0x6C);
            for (; n > 0; n--) {
                if (*(s32*)(t + 0x34) == id)
                    return t;
                t += 0x88;
            }
        }
        sector += 0xF0;
    } while (--s > 0);
    return NULL;
}

// Links the level's triggers: +0x58 a group index (the trigger is added to
// the group's list +0x5C, count +0x3A), +0x68 / +0x6C the ids of linked
// triggers (looked up in the sector, then in the level), +0x84 an attachment
// whose object index becomes the object's matrix, placing the trigger.
// PON_FIXTURE lt: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE lt: poke=0x4D000034:{0|1|2|-1} poke=0x4D00006C:0x4E000000 poke=0x4D000068:0x4E100000 poke=0x4D00009C:0x4E200000
// PON_FIXTURE lt: poke=0x4D000124:{2|0} poke=0x4D00015C:0x4E000000 poke=0x4D000158:0x4E100000 poke=0x4D00018C:0x4E200000
// PON_FIXTURE lt: poke=0x4E000058:{-1|0|1} poke=0x4E000068:{0|5} poke=0x4E00006C:{0|7} poke=0x4E000084:{0|0x4E500000}
// PON_FIXTURE lt: poke=0x4E0000E0:{1|-1} poke=0x4E0000F0:{5|0} poke=0x4E0000F4:{9|0} poke=0x4E00010C:{0x4E500100|0}
// PON_FIXTURE lt: poke=0x4E500000:{0|1|2} poke=0x4E500100:{1|0}
// PON_FIXTURE lt: poke=0x4E20003A:{0|1} poke=0x4E20005C:0x4E300000 poke=0x4E2000B2:{0|2} poke=0x4E2000D4:0x4E400000
// PON_FIXTURE lt: stub=0x000C27AA:{0|0x4E000000} stub=0x000C27CC:{0|0x4E000088}
// PON_TEST: args=0x40000100 ret=void seeds=192 use=lt
PON_FUNC(0x000C2810) void Level_LinkTriggers(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x34);
        if (n == 0 || n <= 0)
            continue;
        u8* t = *(u8**)(sector + 0x6C);
        do {
            s32 index = *(s32*)(t + 0x58);
            if (index < 0) {
                *(u8**)(t + 0x58) = NULL;
            } else {
                u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                *(u8**)(t + 0x58) = group;
                (*(u8***)(group + 0x5C))[*(s16*)(group + 0x3A)] = t;
                (*(s16*)(*(u8**)(t + 0x58) + 0x3A))++;
            }
            s32 id = *(s32*)(t + 0x68);
            if (id != 0) {
                u8* other = Level_FindSectorTrigger(id, sector);
                *(u8**)(t + 0x68) = other;
                if (other == NULL)
                    *(u8**)(t + 0x68) = Level_FindTrigger(id, level);
            }
            id = *(s32*)(t + 0x6C);
            if (id != 0) {
                u8* other = Level_FindSectorTrigger(id, sector);
                *(u8**)(t + 0x6C) = other;
                if (other == NULL)
                    *(u8**)(t + 0x6C) = Level_FindTrigger(id, level);
            }
            LevelTriggerAttach* attach = *(LevelTriggerAttach**)(t + 0x84);
            if (attach != NULL) {
                Mat4* m = (Mat4*)(*(u8**)(sector + 0x68) + (s32)attach->m_matrix * 0x90);
                attach->m_matrix = m;
                Mat4_TransformPoint(&attach->m_pos, (Vec3*)(t + 0x38), m);
                Mat4_RotateVector(&attach->m_dir, (Vec3*)(t + 0x48), attach->m_matrix);
            }
            t += 0x88;
        } while (--n != 0);
    }
}

// Whether a sphere (centre p, radius) touches a sphere (1) or box (2) trigger.
// PON_FIXTURE st2: poke=0x40100130:{1|2|4|0x11|0x12} poke=0x40100154:{0x41200000|0|0x42C80000} poke=0x4010015C:0x4C000000
// PON_FIXTURE st2: stub=0x0011319D:{0} out=0x0011319D:0:float out=0x0011319D:0@4:float out=0x0011319D:0@8:float
// PON_FIXTURE st2: poke=0x4C000000:{0|0x3F800000} poke=0x4C00000C:{0xC2C80000|0x42C80000|0} poke=0x4C00001C:{0xC2C80000|0}
// PON_FIXTURE st2: poke=0x4C00002C:{0xC2C80000|0x3F800000} poke=0x4C00003C:0xC2C80000 poke=0x4C00004C:{0xC2C80000|0x3F800000} poke=0x4C00005C:0xC2C80000
// PON_FIXTURE st2: poke=0x40000100:float poke=0x40000104:float poke=0x40000108:float
// PON_TEST: args=0x40000100,0x40100100,{0x41200000|0|0x42C80000|0x7FC00000} ret=bool seeds=256 use=st2
PON_FUNC(0x000C2918) bool Level_SphereTouchesTrigger(const Vec3* p, LevelTriggerShape* t, f32 radius) {
    Vec3 c = *p;
    switch (t->m_flags & 0xF) {
    case 1: {
        Vec3 d;
        Vec3_SubTo(&d, &c, &t->m_pos);
        f32 r = t->m_radius + radius;
        if (r * r > d.z * d.z + d.y * d.y + d.x * d.x)
            return true;
        return false;
    }
    case 2: {
        const Plane* plane = t->m_planes;
        s32 i = 6;
        do {
            if (plane->n.z * c.z + plane->n.y * c.y + plane->n.x * c.x + plane->d > radius)
                return false;
            plane++;
        } while (--i > 0);
        return true;
    }
    }
    return false;
}

// The x87 copy of a float (fld/fstp: a signalling NaN comes out quiet).
static inline f32 Level_X87Copy(f32 v) {
    x87 x = v;
    __asm__("" : "+t"(x));
    return (f32)x;
}

// Clamps a point into a sphere (1: onto its surface when outside) or box (2:
// pushed back along every plane it lies outside of; all planes test the
// original point) trigger; other shapes leave it.
// PON_FIXTURE ct: poke=0x40100130:{1|2|4|0x11|0x12} poke=0x40100154:{0x41200000|0|0x42C80000} poke=0x4010015C:0x4C000000
// PON_FIXTURE ct: poke=0x40100138:float poke=0x4010013C:float poke=0x40100140:float
// PON_FIXTURE ct: stub=0x0011319D:{0} out=0x0011319D:0:float out=0x0011319D:0@4:float out=0x0011319D:0@8:float
// PON_FIXTURE ct: poke=0x4C000000:{0|0x3F800000} poke=0x4C00000C:{0xC2C80000|0x42C80000|0} poke=0x4C000014:{0x3F800000|0}
// PON_FIXTURE ct: poke=0x4C00001C:{0xC2C80000|0x3F800000} poke=0x4C000028:{0x3F800000|0x3F000000} poke=0x4C00002C:0xC2C80000
// PON_FIXTURE ct: poke=0x4C00003C:{0xC2C80000|0x3F800000} poke=0x4C00004C:0xC2C80000 poke=0x4C00005C:{0x3F800000|0xC2C80000}
// PON_FIXTURE ct: poke=0x40000100:float poke=0x40000104:float poke=0x40000108:float
// PON_TEST: args=0x40200100,0x40000100,0x40100100 ret=void seeds=256 use=ct execute=0x001F91A8
PON_FUNC(0x000C29E3) void Level_ClampToTrigger(Vec3* out, const Vec3* p, LevelTriggerShape* t) {
    Vec3 r = *p;
    Vec3 c = *p;
    switch (t->m_flags & 0xF) {
    case 1: {
        Vec3 d;
        Vec3_SubTo(&d, &c, &t->m_pos);
        f32 d2 = d.z * d.z + d.y * d.y + d.x * d.x;
        f32 radius = t->m_radius;
        if (radius * radius > d2)
            break;
        f64 s = sqrt((f64)d2);
        f32 len = (f32)s;
        if (0.0 >= s) {
            out->x = Level_X87Copy(p->x);
            out->y = p->y;
            out->z = p->z;
            return;
        }
        f32 k = radius / len;
        f32 x = k * d.x;
        f32 z = k * d.z;
        f32 y = k * d.y;
        r.x = t->m_pos.x + x;
        r.y = t->m_pos.y + y;
        r.z = t->m_pos.z + z;
        break;
    }
    case 2: {
        const Plane* plane = t->m_planes;
        s32 i = 6;
        do {
            f32 dist = plane->n.x * c.x + c.z * plane->n.z + c.y * plane->n.y + plane->d;
            if (dist > 0.0f) {
                r.x = r.x - plane->n.x * dist;
                r.y = r.y - dist * plane->n.y;
                r.z = r.z - dist * plane->n.z;
            }
            plane++;
        } while (--i != 0);
        break;
    }
    }
    *out = r;
}

// How far a point lies outside a sphere (1: the L1 length of the radius
// vector towards it, a quirk) or box (2: the sum of the positive plane
// distances) trigger; 0 inside or for other shapes.
// PON_TEST: args=0x40000100,0x40100100 ret=float seeds=256 use=ct execute=0x001F91A8
PON_FUNC(0x000C2BC0) f32 Level_DistanceOutsideTrigger(const Vec3* p, LevelTriggerShape* t) {
    Vec3 c = *p;
    f32 sum = 0.0f;
    switch (t->m_flags & 0xF) {
    case 1: {
        Vec3 d;
        Vec3_SubTo(&d, &c, &t->m_pos);
        f32 d2 = d.z * d.z + d.y * d.y + d.x * d.x;
        f32 radius = t->m_radius;
        if (radius * radius > d2)
            break;
        f64 s = sqrt((f64)d2);
        f32 len = (f32)s;
        if (0.0 >= s)
            return 0.0f;
        f32 k = radius / len;
        f32 x = k * d.x;
        f32 z = k * d.z;
        f32 y = k * d.y;
        f32 ax = 0.0f > x ? 0.0f - x : x;
        f32 ay = 0.0f > y ? 0.0f - y : y;
        f32 xy = ay + ax;
        f32 az = 0.0f > z ? 0.0f - z : z;
        sum = az + xy;
        break;
    }
    case 2: {
        const Plane* plane = t->m_planes;
        s32 i = 6;
        do {
            f32 dist = plane->n.z * c.z + plane->n.y * c.y + c.x * plane->n.x + plane->d;
            if (dist > 0.0f)
                sum = dist + sum;
            plane++;
        } while (--i != 0);
        break;
    }
    }
    return sum;
}

// Links the level's space warps (sector +0x94, count +0x40): parent object
// (+0x10, an index: its matrix), group (+0x1C: added to the group's list
// +0x68, count +0x40) and the handles of the objects it affects (+0x18,
// count +0x14: objects (type 2, from the group when it has one) and emitters
// (type 0xC) become pointers).
// PON_FIXTURE lw: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE lw: poke=0x4D000040:{0|1|2|-1} poke=0x4D000094:0x4E000000 poke=0x4D000068:0x4E100000 poke=0x4D00009C:0x4E200000
// PON_FIXTURE lw: poke=0x4D000030:{0|1|2} poke=0x4D00003C:{0|1|2} poke=0x4D000090:0x4E600000
// PON_FIXTURE lw: poke=0x4D000130:{2|0} poke=0x4D000184:0x4E000400 poke=0x4D000158:0x4E100000 poke=0x4D00018C:{0x4E200000|0} poke=0x4D000120:1
// PON_FIXTURE lw: poke=0x4D00012C:{0|1} poke=0x4D000180:0x4E600000 poke=0x4E2000B0:{0|1} poke=0x4E2000D0:0x4E800000
// PON_FIXTURE lw: poke=0x4E000410:{-1|0} poke=0x4E000414:{0|2} poke=0x4E000418:0x4E700010 poke=0x4E00041C:{-1|0}
// PON_FIXTURE lw: poke=0x4E000474:-1 poke=0x4E000478:0 poke=0x4E000480:-1
// PON_FIXTURE lw: poke=0x4E000010:{-1|0|2} poke=0x4E00001C:{-1|0|1|0} poke=0x4E000074:{1|-1} poke=0x4E000080:{-1|1}
// PON_FIXTURE lw: poke=0x4E000014:{0|1|2|3} poke=0x4E000018:0x4E700000 poke=0x4E000078:{2|0} poke=0x4E00007C:0x4E700010
// PON_FIXTURE lw: poke=0x4E700000:{0x80005|0x300005|0x80006|0x40005} poke=0x4E700004:{0x80005|0x300005|0x300006} poke=0x4E700008:{0x80006|0x80005}
// PON_FIXTURE lw: poke=0x4E700010:{0x80005|0x300005} poke=0x4E700014:{0x300005|0x80005}
// PON_FIXTURE lw: poke=0x4E100058:{0x80005|0} poke=0x4E1000E8:{0x80006|0x80005} poke=0x4E600004:{0x300005|0} poke=0x4E60005C:{0x300006|0x300005}
// PON_FIXTURE lw: poke=0x4E200038:{0|1|2} poke=0x4E200058:0x4E800000 poke=0x4E800000:0x4E100000 poke=0x4E800004:0x4E100090
// PON_FIXTURE lw: poke=0x4E200040:{0|1} poke=0x4E200068:{0x4E300000|0} poke=0x4E2000B8:{0|2} poke=0x4E2000E0:0x4E400000
// PON_TEST: args=0x40000100 ret=void seeds=256 use=lw
PON_FUNC(0x000C2D26) void Level_LinkSpaceWarps(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x40);
        if (n == 0 || n <= 0)
            continue;
        u8* w = *(u8**)(sector + 0x94);
        do {
            s32 parent = *(s32*)(w + 0x10);
            if (parent < 0)
                *(u8**)(w + 0x10) = NULL;
            else
                *(u8**)(w + 0x10) = *(u8**)(sector + 0x68) + parent * 0x90;
            s32 index = *(s32*)(w + 0x1C);
            if (index < 0) {
                *(u8**)(w + 0x1C) = NULL;
            } else {
                u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                *(u8**)(w + 0x1C) = group;
                if (group != NULL && *(u8***)(group + 0x68) != NULL) {
                    (*(u8***)(group + 0x68))[*(s16*)(group + 0x40)] = w;
                    (*(s16*)(*(u8**)(w + 0x1C) + 0x40))++;
                }
            }
            if (*(s32*)(w + 0x14) != 0) {
                u8** list = *(u8***)(w + 0x18);
                for (s32 j = 0; j < *(s32*)(w + 0x14); j++, list++) {
                    s32 handle = *(s32*)list;
                    u32 type = (handle >> 18) & 0x1F;
                    if (type == 2) {
                        u8* group = *(u8**)(w + 0x1C);
                        if (group != NULL) {
                            u8** objs = *(u8***)(group + 0x58);
                            for (s32 k = *(s16*)(group + 0x38); k > 0; k--) {
                                u8* o = *objs++;
                                if (*(s32*)(o + 0x58) == handle) {
                                    *list = o;
                                    break;
                                }
                            }
                        } else {
                            u8* o = *(u8**)(sector + 0x68);
                            for (s32 k = *(s32*)(sector + 0x30); k > 0; k--) {
                                if (*(s32*)(o + 0x58) == handle) {
                                    *list = o;
                                    break;
                                }
                                o += 0x90;
                            }
                        }
                    } else if (type == 0xC) {
                        u8* e = *(u8**)(sector + 0x90);
                        for (s32 k = *(s32*)(sector + 0x3C); k > 0; k--) {
                            if (*(s32*)(e + 4) == handle) {
                                *list = e;
                                break;
                            }
                            e += 0x58;
                        }
                    }
                }
            }
            w += 0x64;
        } while (--n != 0);
    }
}

// Links the level's particle emitters (sector +0x90, count +0x3C): parent
// object (+0xC, an index: its matrix) and group (+0x14: added to the group's
// list +0x64, count +0x3E).
// PON_FIXTURE le: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE le: poke=0x4D00003C:{0|1|2|-1} poke=0x4D000090:0x4E000000 poke=0x4D000068:0x4E100000 poke=0x4D00009C:{0x4E200000|0x4E200000|0}
// PON_FIXTURE le: poke=0x4D00012C:{2|0} poke=0x4D000180:0x4E000000 poke=0x4D000158:0x4E100000 poke=0x4D00018C:0x4E200000
// PON_FIXTURE le: poke=0x4E00000C:{-1|0|2} poke=0x4E000014:{-1|0|1|0} poke=0x4E000064:{1|-1} poke=0x4E00006C:{-1|1}
// PON_FIXTURE le: poke=0x4E20003E:{0|1} poke=0x4E200064:{0x4E300000|0} poke=0x4E2000B6:{0|2} poke=0x4E2000DC:0x4E400000
// PON_TEST: args=0x40000100 ret=void seeds=192 use=le
PON_FUNC(0x000C2E62) void Level_LinkEmitters(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x3C);
        if (n == 0 || n <= 0)
            continue;
        u8* e = *(u8**)(sector + 0x90);
        do {
            s32 parent = *(s32*)(e + 0xC);
            if (parent < 0)
                *(u8**)(e + 0xC) = NULL;
            else
                *(u8**)(e + 0xC) = *(u8**)(sector + 0x68) + parent * 0x90;
            s32 index = *(s32*)(e + 0x14);
            if (index < 0) {
                *(u8**)(e + 0x14) = NULL;
            } else {
                u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                *(u8**)(e + 0x14) = group;
                if (group != NULL && *(u8***)(group + 0x64) != NULL) {
                    (*(u8***)(group + 0x64))[*(s16*)(group + 0x3E)] = e;
                    (*(s16*)(*(u8**)(e + 0x14) + 0x3E))++;
                }
            }
            e += 0x58;
        } while (--n != 0);
    }
}

// Links the level's objects: the physics record's two object indices
// (+0x80 -> +0x28 / +0x2C) and the parent object (+0x68; out of range:
// reported when too large, then none). An animated object (+0x64, not flag
// 0x10, animation +0x44 clear) keeps its local matrix packed in the animation
// (+0x24) and gets its world matrix: local * parent.
// PON_FIXTURE lo: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE lo: poke=0x4D000030:{0|1|2|3} poke=0x4D000068:0x4E000000 poke=0x4D000120:{1|0} poke=0x4D000158:0x4E000090
// PON_FIXTURE lo: poke=0x4E000080:{0|0x4E500000} poke=0x4E500028:{-1|0|1} poke=0x4E50002C:{1|-1}
// PON_FIXTURE lo: poke=0x4E000068:{-1|0|1|2|5} poke=0x4E000064:{0|0x4E600000} poke=0x4E000050:{0|0x10} poke=0x4E600044:{0|1}
// PON_FIXTURE lo: poke=0x4E00006C:0x4E700000 poke=0x4E000058:int
// PON_FIXTURE lo: poke=0x4E0000F8:{0|1|3} poke=0x4E0000F4:{0x4E600000|0} poke=0x4E000110:0x4E500100 poke=0x4E0000FC:0x4E700000
// PON_FIXTURE lo: deref=0x00110F9A:0:64
// PON_TEST: args=0x40000100 ret=void seeds=192 use=lo
PON_FUNC(0x000C2EE3) void Level_LinkObjects(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        u8* o = *(u8**)(sector + 0x68);
        for (s32 i = 0; i < *(s32*)(sector + 0x30); i++, o += 0x90) {
            u8* phys = *(u8**)(o + 0x80);
            if (phys != NULL) {
                s32 a = *(s32*)(phys + 0x28);
                *(u8**)(phys + 0x28) = a < 0 ? NULL : *(u8**)(sector + 0x68) + a * 0x90;
                s32 b = *(s32*)(phys + 0x2C);
                *(u8**)(phys + 0x2C) = b < 0 ? NULL : *(u8**)(sector + 0x68) + b * 0x90;
            }
            s32 parent = *(s32*)(o + 0x68);
            if (parent >= *(s32*)(sector + 0x30))
                RimTrace("WARNING: object %s is out of bound. Handle: 0x%x\n", *(u8**)(o + 0x6C) + 4, *(u32*)(o + 0x58));
            if (parent < 0 || parent >= *(s32*)(sector + 0x30)) {
                *(u8**)(o + 0x68) = NULL;
                continue;
            }
            *(u8**)(o + 0x68) = *(u8**)(sector + 0x68) + *(s32*)(o + 0x68) * 0x90;
            u8* anim = *(u8**)(o + 0x64);
            if (anim != NULL && !(o[0x50] & 0x10) && *(s32*)(anim + 0x44) == 0) {
                ((Mat4Packed*)(anim + 0x24))->Set((Mat4*)o);
                Mat4 local(*(Mat4*)o);
                Mat4_Multiply(&local, *(Mat4**)(o + 0x68), (Mat4*)o);
            }
        }
    }
}


// Links the level's 0xC0-byte records (+0xA4, count +0x58): each record's
// child table (+0xB0, 0x10-byte entries, count +0x5C) turns child indices
// (+0xC) into pointers; a child gets its slot + 1 (+0x5E) and flag 0x20 (+2).
// A record with children that is itself a child gets slot 0.
// PON_FIXTURE lc: poke=0x40000158:{0|1|2|3} poke=0x400001A4:0x4D000000
// PON_FIXTURE lc: poke=0x4D0000B0:{0|0x4E000000} poke=0x4D00005C:{0|1|2} poke=0x4D000000:{0|0x200000}
// PON_FIXTURE lc: poke=0x4D000170:{0x4E100000|0} poke=0x4D00011C:{1|0|0x10000} poke=0x4D0000C0:{0x200000|0}
// PON_FIXTURE lc: poke=0x4D000230:{0|0x4E000000} poke=0x4D0001DC:{2|1} poke=0x4D0002F0:0
// PON_FIXTURE lc: poke=0x4E00000C:{-1|1|2} poke=0x4E00001C:{2|-1|0} poke=0x4E10000C:{2|-1}
// PON_TEST: args=0x40000100 ret=void seeds=128 use=lc
PON_FUNC(0x000C2FE6) void Level_LinkHierarchy(u8* level) {
    u8* r = *(u8**)(level + 0xA4);
    for (s32 n = *(s32*)(level + 0x58); n > 0; n--, r += 0xC0) {
        u8* table = *(u8**)(r + 0xB0);
        if (table == NULL)
            continue;
        if (*(u16*)(r + 0x5C) != 0) {
            u8** child = (u8**)(table + 0xC);
            s32 i = 0;
            do {
                s32 index = *(s32*)child;
                if (index < 0) {
                    *child = NULL;
                } else {
                    u8* c = *(u8**)(level + 0xA4) + index * 0xC0;
                    *child = c;
                    *(s16*)(c + 0x5E) = (s16)(i + 1);
                    (*child)[2] |= 0x20;
                }
                child += 4;
                i++;
            } while (i < (s32)*(u16*)(r + 0x5C));
        }
        if (r[2] & 0x20)
            *(s16*)(r + 0x5E) = 0;
    }
}

// The 0xD0-byte path-node data ("BGkfpathnode", a node's +0x38 block):
// four keys of {int, float, int} twice, two float quadruples, four keys of
// {int, float, int, int} and a tail. 0x000C3063 is its assignment (by the
// member-wise copy loops and the x87 float copies, presumably the implicit
// operator=; written out here because clang's would copy the floats bitwise).
struct LevelKey3 {
    s32 a;
    f32 b;
    s32 c;
};
struct LevelKey4 {
    s32 a;
    f32 b;
    s32 c;
    s32 d;
};
struct LevelPathKeys {
    LevelKey3 m_00[4];
    LevelKey3 m_30[4];
    f32 m_60[4];
    f32 m_70[4];
    LevelKey4 m_80[4];
    s32 m_C0;
    u8 m_C4;
    u8 m_C5;
    u16 m_C6;
    s32 m_C8;
    s32 m_CC;

    LevelPathKeys& operator=(const LevelPathKeys& o);
};
PON_SIZE(LevelPathKeys, 0xD0);
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=64
// PON_TEST: poke=0x40000104:{0x7F800001|0x3F800000} poke=0x40000164:{0xFF812345|0} poke=0x40000184:{0x7FA00000|1}
PON_FUNC(0x000C3063) LevelPathKeys& LevelPathKeys::operator=(const LevelPathKeys& o) {
    for (s32 i = 0; i < 4; i++) {
        m_00[i].a = o.m_00[i].a;
        m_00[i].b = Level_X87Copy(o.m_00[i].b);
        m_00[i].c = o.m_00[i].c;
    }
    for (s32 i = 0; i < 4; i++) {
        m_30[i].a = o.m_30[i].a;
        m_30[i].b = Level_X87Copy(o.m_30[i].b);
        m_30[i].c = o.m_30[i].c;
    }
    for (s32 i = 0; i < 4; i++)
        m_60[i] = Level_X87Copy(o.m_60[i]);
    for (s32 i = 0; i < 4; i++)
        m_70[i] = Level_X87Copy(o.m_70[i]);
    for (s32 i = 0; i < 4; i++) {
        m_80[i].a = o.m_80[i].a;
        m_80[i].b = Level_X87Copy(o.m_80[i].b);
        m_80[i].c = o.m_80[i].c;
        m_80[i].d = o.m_80[i].d;
    }
    m_C0 = o.m_C0;
    m_C4 = o.m_C4;
    m_C5 = o.m_C5;
    m_C6 = o.m_C6;
    m_C8 = o.m_C8;
    m_CC = o.m_CC;
    return *this;
}

// Projectiles near an object: in a multiplayer game (gamepointers +4 > 1),
// for an object without flag 0x1000, every actor (list gamepointers +0x14C,
// next +0x80) without +0x46C carrying a projectile weapon (+0x144 -> +0x2C)
// whose sphere (+0xCC, radius +0x12C) touches the object's is registered.
bool Level_WeaponIsType4A_0004968E(s32 type);
bool Level_WeaponIsWeapon_0004996A(s32 type);
bool Level_WeaponIsTypeA8_00049697(s32 type);
bool Level_WeaponIsTypeAE_000496B6(s32 type);
void Level_ProjectileRegister_00049BDA(u8* actor, s32 type);
PON_REF(0x0004968E, &Level_WeaponIsType4A_0004968E);
PON_REF(0x0004996A, &Level_WeaponIsWeapon_0004996A);
PON_REF(0x00049697, &Level_WeaponIsTypeA8_00049697);
PON_REF(0x000496B6, &Level_WeaponIsTypeAE_000496B6);
PON_REF(0x00049BDA, &Level_ProjectileRegister_00049BDA);
// PON_FIXTURE pj: poke=0x002EEC54:0x40700000 poke=0x40700004:{0|1|2|3} poke=0x4070014C:{0|0x4C000000}
// PON_FIXTURE pj: poke=0x40000150:{0|0x1000} poke=0x4000014C:{0x41200000|0|0x42C80000} poke=0x40000140:float poke=0x40000144:float poke=0x40000148:float
// PON_FIXTURE pj: poke=0x4C00046C:{0|1|0} poke=0x4C000144:0x4C800000 poke=0x4C80002C:int poke=0x4C00012C:{0x41200000|0x3F800000}
// PON_FIXTURE pj: poke=0x4C000080:{0|0x4D000000} poke=0x4D00046C:0 poke=0x4D000144:0x4C800000 poke=0x4D00012C:0x41A00000
// PON_FIXTURE pj: stub=0x0004968E:{0|0|1} stub=0x0004996A:{0|1} stub=0x00049697:{0|1} stub=0x000496B6:{0|1}
// PON_FIXTURE pj: stub=0x0006918E:f{0|100|400|401|1e6|nan}
// PON_TEST: args=ptr,0x40000100 ret=void seeds=256 use=pj
PON_FUNC(0x000C3167) void Level_HitProjectiles(void*, LevelObject* o) {
    if (*(s32*)((u8*)g_levelGamePointers_002EEC54 + 4) <= 1)
        return;
    if (((u8*)&o->m_flags)[1] & 0x10)
        return;
    f32 radius = o->m_radius;
    Vec3 c = o->m_sphere;
    for (u8* a = *(u8**)((u8*)g_levelGamePointers_002EEC54 + 0x14C); a != NULL; a = *(u8**)(a + 0x80)) {
        if (*(s32*)(a + 0x46C) != 0)
            continue;
        if (!Level_WeaponIsType4A_0004968E(*(s32*)(*(u8**)(a + 0x144) + 0x2C)) &&
            !Level_WeaponIsWeapon_0004996A(*(s32*)(*(u8**)(a + 0x144) + 0x2C)) &&
            !Level_WeaponIsTypeA8_00049697(*(s32*)(*(u8**)(a + 0x144) + 0x2C)) &&
            !Level_WeaponIsTypeAE_000496B6(*(s32*)(*(u8**)(a + 0x144) + 0x2C)))
            continue;
        f32 r = (f32)((x87)radius + (x87)*(f32*)(a + 0x12C));
        if ((x87)r * (x87)r > Level_Vec3DistanceSq_0006918E((Vec3*)(a + 0xCC), &c))
            Level_ProjectileRegister_00049BDA(a, *(s32*)(*(u8**)(a + 0x144) + 0x2C));
    }
}

// The physics world (gamepointers +0x1BC) as this file calls it.
struct LevelPhysics {
    void SetObjectFrozen(LevelObject* o, u8 frozen);   // 0x001036DC
};
PON_REF(0x001036DC, &LevelPhysics::SetObjectFrozen);

// Wakes an object (+0x52 bit 4): its sector gets flag 0x80, the physics
// world unfreezes it and nearby projectiles are registered.
// PON_TEST: args=0x40000100 ret=void stub=0x000C089E:{0x4C000000} poke=0x4C000000:{0|0x80|1} poke=0x40000152:{0|4|0xFB}
// PON_TEST: poke=0x002EEC54:0x40700000 poke=0x407001BC:int
PON_FUNC(0x000C3260) void Level_WakeObject(LevelObject* o) {
    ((u8*)&o->m_flags)[2] |= 4;
    u8* sector = (u8*)Level_FindObjectSector((u32)o);
    sector[0] |= 0x80;
    (*(LevelPhysics**)((u8*)g_levelGamePointers_002EEC54 + 0x1BC))->SetObjectFrozen(o, 0);
    Level_HitProjectiles(sector, o);
}

// Puts an object back to sleep: clears +0x52 bit 4 and freezes it.
// PON_TEST: args=0x40000100 ret=void poke=0x40000152:{0|4|0xFF} poke=0x002EEC54:0x40700000 poke=0x407001BC:int
PON_FUNC(0x000C3295) void Level_SleepObject(LevelObject* o) {
    ((u8*)&o->m_flags)[2] &= 0xFB;
    (*(LevelPhysics**)((u8*)g_levelGamePointers_002EEC54 + 0x1BC))->SetObjectFrozen(o, 1);
}

// The last door sound played (PlayDoorSound, 0x000C5C10); -1 none.
PON_DATA(0x002D4E2C) s32 g_levelDoorSound = -1;

// An event callback: event 9 forgets the last door sound.
// PON_TEST: args={9|0|8|10},int,int ret=void poke=0x002D4E2C:{0|5|-1}
PON_FUNC(0x000C32B1) void Level_DoorSoundEvent(s32 event) {
    if (event == 9)
        g_levelDoorSound = -1;
}

// Forwards (on != 0, a2) to a display method (0x003126A8 slot; the shared
// empty `ret 8` body 0x0016F111 in this build).
struct LevelDisplay {
    void Fn_0016F111(u8 on, s32 a2);
};
PON_REF(0x0016F111, &LevelDisplay::Fn_0016F111);
extern LevelDisplay* g_levelDisplay_003126A8;
PON_REF(0x003126A8, &g_levelDisplay_003126A8);
// PON_TEST: args={0|1|5},int ret=void poke=0x003126A8:int
PON_FUNC(0x000C32C0) void Level_DisplayCall(s32 on, s32 a2) {
    g_levelDisplay_003126A8->Fn_0016F111(on != 0, a2);
}

// Gathers the lights of every object with flag 0x4000 (+0x51 bit 0x40) and
// calls the light callback (0x002EF320) after each.
s32 Level_LightGather_000AD412(u8* sector, const Vec3* center, f32 radius, s32 a4, s32 a5, u32 a6, u8* a7, u8 a8,
                               u8 a9, u8 a10);   // SX2Light_Gather
PON_REF(0x000AD412, &Level_LightGather_000AD412);
typedef void (*Level_LightFn)(LevelViewport* vp, u8* level, u8* sector);
extern Level_LightFn g_levelLightCallback_002EF320;
PON_REF(0x002EF320, &g_levelLightCallback_002EF320);
// PON_FIXTURE lg: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE lg: poke=0x4D000030:{0|1|2} poke=0x4D000068:0x4E000000 poke=0x4D000120:{1|0} poke=0x4D000158:0x4E000090
// PON_FIXTURE lg: poke=0x4E000050:{0|0x400000|0x4000} poke=0x4E0000E0:{0x4000|0} poke=0x4E00004C:float poke=0x4E0000DC:float
// PON_FIXTURE lg: poke=0x4E000064:0x4E500000 poke=0x4E0000F4:0x4E500000 poke=0x4E500050:int
// PON_FIXTURE lg: poke=0x002EF320:{0|0x00023ECD} poke=0x002EEC5C:int
// PON_TEST: args=0x40000100 ret=void seeds=128 use=lg
PON_FUNC(0x000C32D9) void Level_GatherObjectLights(u8* level) {
    for (u32 s = 0; s < *(u32*)(level + 0x4C); s++) {
        u8* sector = *(u8**)(level + 0x9C) + s * 0xF0;
        for (u32 i = 0; i < *(u32*)(sector + 0x30); i++) {
            LevelObject* o = (LevelObject*)(*(u8**)(sector + 0x68) + i * 0x90);
            if (!(((u8*)&o->m_flags)[1] & 0x40))
                continue;
            Level_LightGather_000AD412(sector, &o->m_sphere, o->m_radius, *(s32*)(*(u8**)((u8*)o + 0x64) + 0x50), 4,
                                       0x20000, NULL, 0, 0, 0);
            if (g_levelLightCallback_002EF320 != NULL)
                g_levelLightCallback_002EF320(g_levelViewport_002EEC5C, level, sector);
        }
    }
}

// Relocates a level block loaded in place (+0xE8: offset of a table: the
// sector array, then each sector's object array) and lays out the arrays that
// follow the 0xF0-byte header: markers (+0xB0, 0x94 bytes, count +0x60) and
// models (+0xA4, 0xC0 bytes, count +0x58) and, after them, each model's data
// (16-byte aligned to the block): flag 0x20 two arrays (+0xA8 / +0x98, 4 and
// 6 bytes per +0x94 entry), flag 8 a table block (+0xAC), +0x5C child
// entries (+0xB0, 16 bytes), +0xB4 records of 0x24 bytes (+0xB8, their +4
// cleared); +0x40 becomes the model's index. Every object's model index
// (+0x54) becomes its model pointer (+0x6C). Returns the block, or NULL
// without a table.
// PON_FIXTURE rl: poke=0x400001E8:{0|0x2000|0x2000} poke=0x40002100:{0x3000|0x3004} poke=0x40002104:0x4000 poke=0x40002108:0x5000
// PON_FIXTURE rl: poke=0x4000014C:{0|1|2} poke=0x40000160:{0|0x11} poke=0x40000158:{0|1|2|3}
// PON_FIXTURE rl: poke=0x40003130:{0|1|2} poke=0x40003134:{0|1|2} poke=0x40003220:{0|1} poke=0x40003224:{0|2}
// PON_FIXTURE rl: poke=0x40004154:{0|1|2} poke=0x400041E4:{1|0} poke=0x40005154:{2|0} poke=0x400051E4:{0|3}
// PON_FIXTURE rl: poke=0x400001F0:{0|0x20|8|0x28} poke=0x40000284:{0|1|3} poke=0x40000298:{0|1} poke=0x4000024C:{0|2} poke=0x400002A4:{0|1|2} poke=0x400002A8:{0|1}
// PON_FIXTURE rl: poke=0x400002B0:{0|0x20|8|0x28} poke=0x40000344:{0|1|3} poke=0x40000358:{0|1} poke=0x4000030C:{0|2} poke=0x40000364:{0|1|2} poke=0x40000368:{0|1}
// PON_FIXTURE rl: poke=0x40000370:{0|0x20|8|0x28} poke=0x40000404:{0|1|3} poke=0x40000418:{0|1} poke=0x400003CC:{0|2} poke=0x40000424:{0|1|2} poke=0x40000428:{0|1}
// PON_FIXTURE rl: poke=0x40000BD0:{0|0x20|8|0x28} poke=0x40000C64:{0|1|3} poke=0x40000C78:{0|1} poke=0x40000C2C:{0|2} poke=0x40000C84:{0|1|2} poke=0x40000C88:{0|1}
// PON_FIXTURE rl: poke=0x40000C90:{0|0x20|8|0x28} poke=0x40000D24:{0|1|3} poke=0x40000D38:{0|1} poke=0x40000CEC:{0|2} poke=0x40000D44:{0|1|2} poke=0x40000D48:{0|1}
// PON_FIXTURE rl: poke=0x40000D50:{0|0x20|8|0x28} poke=0x40000DE4:{0|1|3} poke=0x40000DF8:{0|1} poke=0x40000DAC:{0|2} poke=0x40000E04:{0|1|2} poke=0x40000E08:{0|1}
// PON_TEST: args=0x40000100 ret=ptr seeds=256 use=rl
PON_FUNC(0x000C337A) u8* Level_RelocateModels(u8* level) {
    s32 table = *(s32*)(level + 0xE8);
    if (table == 0)
        return NULL;
    s32* t = (s32*)(level + table);
    u8* sectors = level + *t++;
    *(u8**)(level + 0x9C) = sectors;
    for (s32 i = 0; i < *(s32*)(level + 0x4C); i++)
        *(u8**)(sectors + i * 0xF0 + 0x68) = level + *t++;
    u8* p = level + 0xF0;
    s32 markers = *(s32*)(level + 0x60);
    if (markers != 0) {
        *(u8**)(level + 0xB0) = p;
        p += markers * 0x94;
        u32 mis = (u32)(p - level) & 0xF;
        if (mis != 0)
            p += 0x10 - mis;
    }
    u8* model = p;
    *(u8**)(level + 0xA4) = p;
    p += *(s32*)(level + 0x58) * 0xC0;
    for (s32 i = 0; i < *(s32*)(level + 0x58); i++, model += 0xC0) {
        u32 flags = *(u32*)model;
        if ((flags & 0x20) && *(u8**)(model + 0xA8) != NULL) {
            *(u8**)(model + 0xA8) = p;
            s32 n = *(s32*)(model + 0x94);
            p += n * 4;
            *(u8**)(model + 0x98) = p;
            p += n * 6;
            u32 mis = (u32)(p - level) & 0xF;
            if (mis != 0)
                p += 0x10 - mis;
        }
        if (flags & 8) {
            *(u8**)(model + 0xAC) = p;
            p = Level_LayoutTables(p, p);
        }
        u16 children = *(u16*)(model + 0x5C);
        if (children != 0) {
            *(u8**)(model + 0xB0) = p;
            p += children * 16;
        }
        if (*(u8**)(model + 0xB8) != NULL) {
            *(u8**)(model + 0xB8) = p;
            p += *(u32*)(model + 0xB4) * 0x24;
            for (u32 j = 0; j < *(u32*)(model + 0xB4); j++)
                *(u32*)(*(u8**)(model + 0xB8) + j * 0x24 + 4) = 0;
        }
        *(s32*)(model + 0x40) = i;
    }
    u8* sector = *(u8**)(level + 0x9C);
    for (s32 s = 0; s < *(s32*)(level + 0x4C); s++, sector += 0xF0) {
        u8* o = *(u8**)(sector + 0x68);
        for (s32 i = 0; i < *(s32*)(sector + 0x30); i++, o += 0x90)
            *(u8**)(o + 0x6C) = *(u8**)(level + 0xA4) + *(s32*)(o + 0x54) * 0xC0;
    }
    return level;
}

// Sector callbacks: a sector that becomes active (flag 2) builds its active
// lists, one that becomes inactive frees them; an object change rebuilds its
// sector's visible list.
// PON_TEST: args=int,0x40000100 ret=void poke=0x40000100:{0|2|0x20000|0x20002}
PON_FUNC(0x000C3509) void Level_SectorActivated(s32, LevelSectorEx* sector) {
    sector->m_flags |= 2;
    Level_BuildActiveLists(sector, 0x1C0000);
}

// PON_TEST: args=int,0x40000100 ret=void poke=0x40000100:{0|2|0x20000|0xFFFFFFFF}
PON_FUNC(0x000C351E) void Level_SectorDeactivated(s32, LevelSectorEx* sector) {
    sector->m_flags &= ~2u;
    Level_FreeActiveLists(sector);
}

// PON_TEST: args=int ret=void stub=0x000C089E:{0|0x4C000000}
PON_FUNC(0x000C352D) void Level_ObjectChanged(u32 object) {
    LevelSector* sector = Level_FindObjectSector(object);
    if (sector != NULL)
        Level_BuildActiveLists((LevelSectorEx*)sector, 0x80000);
}

// ---- explosions ----------------------------------------------------------------------------------
struct LevelPlayerFlags {
    bool IsFlag94Set(u8 flag);    // 0x00047DAB (CSX3Player)
};
PON_REF(0x00047DAB, &LevelPlayerFlags::IsFlag94Set);
struct LevelContactHandler {
    void AddTouchedBody(void* body);   // 0x00100DFD (SX2ContactEventHandler)
};
PON_REF(0x00100DFD, &LevelContactHandler::AddTouchedBody);
struct LevelPhysicsEx {
    void ApplyImpulse(LevelObject* o, const Vec3* pos, const Vec3* impulse);   // 0x00103D7E (SX2Physics)
};
PON_REF(0x00103D7E, &LevelPhysicsEx::ApplyImpulse);
class LevelBody {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual bool CanPush(s32 a1, f32 force);   // 8
};
PON_DATA(0x002D4E50) f32 g_levelExplosionImpulse = 0.01f;   // impulse per damage and force

void Level_SetObjectAnimation(LevelObject* o, f32 frame, f32 speed, f32 a4);   // 0x000C675E
void Level_SetObjectState(LevelObject* o, u32 state);                       // 0x000C66DE
PON_REF(0x000C675E, &Level_SetObjectAnimation);   // TEMP until defined below
PON_REF(0x000C66DE, &Level_SetObjectState);       // TEMP until defined below

// Damages the objects an explosion hit (a NULL entry ends the list): an
// object the player holds while player flag 0x2E is set is spared; a
// breakable one (animation +0x4C -> +0xC flag 0x40000, at frame 0 when 0x80000)
// without 0x40000 is woken and starts breaking; health (+0x70) drops by a
// quarter of the damage; a pushable physics body is pushed away from the
// explosion.
// PON_FIXTURE ex: poke=0x40000100:0x4C000000 poke=0x40000104:{0x4C000100|0} poke=0x40000108:{0|0x4C000200}
// PON_FIXTURE ex: poke=0x002EEC54:0x40700000 poke=0x40700144:{0|0x40800000} poke=0x408004C4:{0|0x4C000000|0x4C000100}
// PON_FIXTURE ex: poke=0x002CF220:0x40900000 stub=0x00047DAB:{0|1}
// PON_FIXTURE ex: poke=0x4C000064:{0|0x4D000000} poke=0x4D00004C:{0|0x4D100000} poke=0x4D10000C:{0|0x40000|0xC0000|0x80000}
// PON_FIXTURE ex: poke=0x4D100000:{0|0x3F800000} poke=0x4C000050:{0|0x40000}
// PON_FIXTURE ex: poke=0x4C000070:{0|5|100|0xFFFF} poke=0x4C000080:{0|0x4D200000} poke=0x4D200000:{0|-1|-2|0x4D300000}
// PON_FIXTURE ex: poke=0x4D300004:{0|0x4D400000} poke=0x4D400000:0x4D500000 poke=0x4D500020:0x0016F111 stub=0x0016F111:{0|1}
// PON_FIXTURE ex: poke=0x4C000164:0x4D000000 poke=0x4C000170:{3|50} poke=0x4C000180:0x4D200000
// PON_FIXTURE ex: poke=0x4C000264:{0|0x4D000000} poke=0x4C000250:0 poke=0x4C000270:{7|0} poke=0x4C000280:{0|0x4D200000}
// PON_FIXTURE ex: poke=0x407001BC:0x40A00000 poke=0x40A00020:int
// PON_FIXTURE ex: poke=0x40100100:float poke=0x40100104:float poke=0x40100108:float
// PON_FIXTURE ex: stub=0x00023E46:f{1} out=0x00023E46:ecx:float out=0x00023E46:ecx@8:float
// PON_TEST: args=int,0x40000100,{0|1|2|3},{0|0x41200000|0x42C80000|0x47000000},0x40100100,{0|0x3F800000|0x40000000},int,int ret=void
// PON_TEST: seeds=256 use=ex
PON_FUNC(0x000C3549) void Level_DamageObjects(void*, LevelObject** objects, s32 count, f32 damage, const Vec3* pos,
                                             f32 force, s32, s32) {
    damage = damage * 0.25f;
    for (s32 i = 0; i < count; i++) {
        LevelObject* o = objects[i];
        if (o == NULL)
            return;
        u8* holder = *(u8**)((u8*)g_levelGamePointers_002EEC54 + 0x144);
        if (holder != NULL && *(LevelObject**)(holder + 0x4C4) != NULL && *(LevelObject**)(holder + 0x4C4) == o &&
            ((LevelPlayerFlags*)g_levelPlayer_002CF220)->IsFlag94Set(0x2E))
            continue;
        u8* anim = *(u8**)((u8*)o + 0x64);
        if (anim != NULL) {
            f32* state = *(f32**)(anim + 0x4C);
            if (state != NULL) {
                u32 f = *(u32*)((u8*)state + 0xC);
                if ((f & 0x40000) && !(o->m_flags & 0x40000) && (!(f & 0x80000) || *(*(f32**)(anim + 0x4C)) == 0.0f)) {
                    Level_WakeObject(o);
                    Level_SetObjectAnimation(o, 0.0f, -1.0f, 1.0f);
                    Level_SetObjectState(o, 2);
                }
            }
        }
        s16* health = (s16*)((u8*)o + 0x70);
        *health -= (s16)(s32)damage;
        if (*health < 0)
            *health = 0;
        u8** phys = *(u8***)((u8*)o + 0x80);
        if (phys == NULL)
            continue;
        u8* rec = *phys;
        if (rec == NULL || rec == (u8*)-1 || rec == (u8*)-2)
            continue;
        LevelBody* body = *(LevelBody**)(rec + 4);
        if (body == NULL)
            continue;
        if (!body->CanPush(0, Level_X87Copy(force)))
            continue;
        u8* physics = *(u8**)((u8*)g_levelGamePointers_002EEC54 + 0x1BC);
        (*(LevelContactHandler**)(physics + 0x20))->AddTouchedBody(body);
        f32 k = g_levelExplosionImpulse * damage * force;
        Vec3 d;
        d.x = pos->x - o->m_sphere.x;
        d.y = pos->y - o->m_sphere.y;
        d.z = pos->z - o->m_sphere.z;
        d.Normalize_00023E46();
        Vec3 impulse;
        impulse.x = d.x * k * 2.0f;
        impulse.y = k;
        impulse.z = d.z * k * 2.0f;
        (*(LevelPhysicsEx**)((u8*)g_levelGamePointers_002EEC54 + 0x1BC))->ApplyImpulse(o, pos, &impulse);
    }
}

// A background explosion ("BGExplo") at `pos` (NULL: the origin): collects
// up to 64 colliding objects of the visible sectors (only the attacker's zone
// unless `mode` is given) whose half-radius sphere touches the blast, nearest
// first. Objects of a group with flag 4, or held by the player while player
// flag 0x2E is set, are skipped; model type 0xBED only breaks with weapon
// 0xB1, 0xBEC only for the player's own (or no) owner and grenades (weapons
// 0x2B, 0x2D, or any weapon when `mode` is given). The first acceptable
// object sets `mode` to 2. Objects with flag 0x10000000 are counted in
// *count. Then they are damaged (0x000C3549) and, with the debug setting
// +0x214, listed.
bool Level_WeaponIsGrenade_000496D5(s32 type);
PON_REF(0x000496D5, &Level_WeaponIsGrenade_000496D5);
struct LevelActorOwner {
    bool IsPlayer();              // 0x000AF083 (SX2Actor)
};
PON_REF(0x000AF083, &LevelActorOwner::IsPlayer);
// PON_FIXTURE bx: poke=0x002EEC5C:0x40700000 poke=0x407002E4:{0|1|2} poke=0x407002EC:0x4C000000 poke=0x407002F0:0x4C100000
// PON_FIXTURE bx: poke=0x4C0000B0:{0|0x4C200000|0x4C200000|0x4C200000} poke=0x4C200008:{0|1|2|3} poke=0x4C200010:0x4C300000
// PON_FIXTURE bx: poke=0x4C1000B0:0x4C200100 poke=0x4C200108:{1|2} poke=0x4C200110:0x4C300010
// PON_FIXTURE bx: poke=0x4C300000:0x4D000000 poke=0x4C300004:0x4D000100 poke=0x4C300008:0x4D000200 poke=0x4C300010:0x4D000300 poke=0x4C300014:0x4D000000
// PON_FIXTURE bx: poke=0x4D000060:{0|0x4E000000} poke=0x4E00004C:{0|4} poke=0x4D000050:{0|0x30000000|0x100000|0x10000000}
// PON_FIXTURE bx: poke=0x4D00006C:0x4E100000 poke=0x4E10004C:{0xBED|0xBEC|0|0xBEC} poke=0x4D00004C:{0x41200000|0x42C80000}
// PON_FIXTURE bx: poke=0x4D000040:{0|0x41200000|0x43480000} poke=0x4D000044:0 poke=0x4D000048:0
// PON_FIXTURE bx: poke=0x4D000160:0 poke=0x4D000150:{0|0x10000000|0x20000000} poke=0x4D00016C:0x4E200000 poke=0x4E20004C:{0xBEC|0xBED|5}
// PON_FIXTURE bx: poke=0x4D00014C:0x41200000 poke=0x4D000140:{0|0x40A00000} poke=0x4D000144:0 poke=0x4D000148:0
// PON_FIXTURE bx: poke=0x4D000260:0 poke=0x4D000250:{0|0x10000000} poke=0x4D00026C:0x4E300000 poke=0x4E30004C:{0|0xBED}
// PON_FIXTURE bx: poke=0x4D00024C:0x41200000 poke=0x4D000240:{0x40000000|0x41000000} poke=0x4D000244:0 poke=0x4D000248:0
// PON_FIXTURE bx: poke=0x4D000360:0 poke=0x4D000350:0 poke=0x4D00036C:0x4E300000 poke=0x4D00034C:0x41200000 poke=0x4D000340:0x40800000
// PON_FIXTURE bx: poke=0x4D000344:0 poke=0x4D000348:0
// PON_FIXTURE bx: poke=0x400002A0:{0x4C000000|0x4C000000|0x4C100000} poke=0x40000244:0x4E400000 poke=0x4E40002C:{0xB1|0x2B|0x2D|7}
// PON_FIXTURE bx: poke=0x400004F8:{0|0x4E500000} stub=0x000AF083:{0|1} stub=0x000496D5:{0|0|0|1}
// PON_FIXTURE bx: poke=0x002EEC54:0x40800000 poke=0x40800144:{0|0x40900000} poke=0x409004C4:{0|0x4D000000|0x4D000100}
// PON_FIXTURE bx: poke=0x002CF220:0x40A00000 stub=0x00047DAB:{0|1} poke=0x002EF594:0x40B00000 poke=0x40B00214:{0|1}
// PON_FIXTURE bx: stub=0x001132C5:f{0|25|100|400|1e4|1e9} stub=0x0011319D:{0} deref=0x000C3549:1:256
// PON_TEST: args=int,{0|0x40000100|0x40000100},{0|0x41200000|0x42C80000|0x47C35000},float,{0|0x40100100},float,int,{0|0|0|1},{0|0x40200100}
// PON_TEST: ret=void seeds=512 use=bx
PON_FUNC(0x000C3740) void Level_Explode(void* a1, u8* actor, f32 radius, f32 damage, const Vec3* pos, f32 force, s32 a7,
                                       s32 mode, s32* count) {
    if (count != NULL)
        *count = 0;
    f32 dist[64];
    LevelObject* hits[64];
    for (s32 i = 0; i < 64; i++)
        dist[i] = 1e8f;
    for (s32 i = 0; i < 64; i++)
        hits[i] = NULL;
    Vec3 origin;
    origin.z = 0.0f;
    origin.y = 0.0f;
    origin.x = 0.0f;
    if (pos == NULL)
        pos = &origin;
    LevelSectorEx** sectors = (LevelSectorEx**)((u8*)g_levelViewport_002EEC5C + 0x2EC);
    for (s32 s = *(s32*)((u8*)g_levelViewport_002EEC5C + 0x2E4); s > 0; s--, sectors++) {
        LevelSectorEx* sector = *sectors;
        if (mode == 0 && actor != NULL && (u8*)sector != *(u8**)(actor + 0x1A0))
            continue;
        LevelActiveLists* lists = sector->m_active;
        if (lists == NULL)
            continue;
        LevelObject** objs = lists->m_col;
        for (s32 n = lists->m_colCount; n > 0; n--) {
            LevelObject* o = *objs++;
            if (o->m_group != NULL && (o->m_group->m_flags & 4))
                continue;
            u8 ok = 1;
            if (actor != NULL) {
                s32 type = *(s32*)(o->m_model + 0x4C);
                if (type == 0xBED) {
                    if (*(s32*)(*(u8**)(actor + 0x144) + 0x2C) != 0xB1)
                        ok = 0;
                } else if (type == 0xBEC) {
                    LevelActorOwner* owner = *(LevelActorOwner**)(actor + 0x3F8);
                    if (owner != NULL && !owner->IsPlayer())
                        ok = 0;
                    if (!Level_WeaponIsGrenade_000496D5(*(s32*)(*(u8**)(actor + 0x144) + 0x2C))) {
                        s32 w = *(s32*)(*(u8**)(actor + 0x144) + 0x2C);
                        if (w != 0x2B && w != 0x2D && mode == 0)
                            ok = 0;
                    }
                }
            }
            u8* holder = *(u8**)((u8*)g_levelGamePointers_002EEC54 + 0x144);
            if (holder != NULL && *(LevelObject**)(holder + 0x4C4) != NULL && *(LevelObject**)(holder + 0x4C4) == o &&
                ((LevelPlayerFlags*)g_levelPlayer_002CF220)->IsFlag94Set(0x2E))
                ok = 0;
            if (ok && mode == 0)
                mode = 2;
            if ((((u8*)&o->m_flags)[1] & 0x10) || ok != 1)
                continue;
            Vec3 d;
            Vec3_SubTo(&d, &o->m_sphere, pos);
            f32 d2 = (f32)Vec3_LengthSq(&d);
            f32 r = o->m_radius * 0.5f + radius;
            if (!(r * r > d2))
                continue;
            s32 j = 0;
            for (; j < 64; j++) {
                if (dist[j] > d2)
                    break;
            }
            if (j >= 64)
                continue;
            for (s32 m = 62; m >= j; m--) {
                dist[m + 1] = Level_X87Copy(dist[m]);
                hits[m + 1] = hits[m];
            }
            dist[j] = d2;
            hits[j] = o;
            if (count != NULL && (((u8*)&o->m_flags)[3] & 0x10))
                (*count)++;
        }
    }
    Level_DamageObjects(a1, hits, 64, Level_X87Copy(damage), pos, Level_X87Copy(force), a7, mode);
    if (((s32*)g_levelDebugSettings_002EF594)[0x214 / 4] != 0) {
        for (s32 i = 0; i < 64; i++) {
            LevelObject* o = hits[i];
            if (o != NULL)
                RimTrace("BGExplo hit object %s, new health=%d, address 0x%x, position(%.1f,%.1f,%.1f), \n",
                         o->m_model + 4, (s32) * (s16*)((u8*)o + 0x70), o, (f64)o->m_center.x, (f64)o->m_center.y,
                         (f64)o->m_center.z);
        }
    }
}

// ---- drawing ---------------------------------------------------------------------------------------
// Entries of the render callbacks (RenderPlatform.h's RenderCallbacks at 0x002EF240).
typedef void (*Level_SortFn)(void* lib, s32 a2);
typedef void (*Level_DrawLevelFn)(void* lib);
typedef void (*Level_DrawSectorFn)(void* lib, LevelSectorEx* sector);
extern Level_SortFn g_levelSortBegin_002EF2E8;          // +0xA8
extern Level_SortFn g_levelSortEnd_002EF2EC;            // +0xAC
extern Level_DrawSectorFn g_levelDrawSector_002EF2FC;   // +0xBC
extern Level_DrawLevelFn g_levelDrawLevel_002EF300;     // +0xC0
PON_REF(0x002EF2E8, &g_levelSortBegin_002EF2E8);
PON_REF(0x002EF2EC, &g_levelSortEnd_002EF2EC);
PON_REF(0x002EF2FC, &g_levelDrawSector_002EF2FC);
PON_REF(0x002EF300, &g_levelDrawLevel_002EF300);
struct LevelResourceManager {
    void WaitForRequests();       // 0x0014C1A3 (SX3ResourceManager)
};
PON_REF(0x0014C1A3, &LevelResourceManager::WaitForRequests);
extern LevelResourceManager* g_levelResourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_levelResourceManager_0030FDE8);

// Draws the visible sectors (debug setting +0x130), last first, between the
// sort begin / end callbacks: a sector with flag 0x10000 that is not hidden
// (4, unless game flag 0x800) is drawn by the platform's sector callback or
// Level_FadeObjects. A visible sector still streaming in (0x200000 without 4)
// makes it wait for the resource manager. A platform level callback replaces
// all of it (and the sort end).
// PON_FIXTURE dl: poke=0x002EF2E8:{0|0x00023ECD} poke=0x002EF2EC:{0|0x00023ECD} poke=0x002EF594:0x40700000 poke=0x40700130:{0|1|1|1}
// PON_FIXTURE dl: poke=0x002EF300:{0|0|0|0x00023ECD} poke=0x002EF2FC:{0|0x00023ECD} poke=0x002EEC5C:0x40800000
// PON_FIXTURE dl: poke=0x408002E4:{0|1|2|3} poke=0x408002EC:0x4C000000 poke=0x408002F0:0x4C100000 poke=0x408002F4:0x4C200000
// PON_FIXTURE dl: poke=0x4C000000:{0|4|0x10000|0x10004|0x200000|0x210000|0x200004} poke=0x4C100000:{0x10000|0x200000|0x10004}
// PON_FIXTURE dl: poke=0x4C200000:{0x10000|0x210004|0} poke=0x002EEC54:0x40900000 poke=0x40900001:{0|8}
// PON_FIXTURE dl: poke=0x0030FDE8:{0|0x40A00000}
// PON_TEST: args=int ret=void seeds=192 use=dl
PON_FUNC(0x000C3A1A) void Level_DrawSectors(void* lib) {
    if (g_levelSortBegin_002EF2E8 != NULL)
        g_levelSortBegin_002EF2E8(lib, 1);
    if (*(s32*)((u8*)g_levelDebugSettings_002EF594 + 0x130) != 0) {
        if (g_levelDrawLevel_002EF300 != NULL) {
            g_levelDrawLevel_002EF300(lib);
            return;
        }
        s32 i = *(s32*)((u8*)g_levelViewport_002EEC5C + 0x2E4) - 1;
        u8 streaming = 0;
        if (i >= 0) {
            for (s32 n = i + 1; n != 0; n--, i--) {
                LevelSectorEx* sector = ((LevelSectorEx**)((u8*)g_levelViewport_002EEC5C + 0x2EC))[i];
                u32 f = sector->m_flags;
                if ((f & 0x200000) && !(f & 4))
                    streaming = 1;
                if ((f & 4) && !(((u8*)g_levelGamePointers_002EEC54)[1] & 8))
                    continue;
                if (!(f & 0x10000))
                    continue;
                if (g_levelDrawSector_002EF2FC != NULL)
                    g_levelDrawSector_002EF2FC(lib, sector);
                else
                    Level_FadeObjects(lib, (LevelSector*)sector);
            }
            if (streaming && g_levelResourceManager_0030FDE8 != NULL)
                g_levelResourceManager_0030FDE8->WaitForRequests();
        }
    }
    if (g_levelSortEnd_002EF2EC != NULL)
        g_levelSortEnd_002EF2EC(lib, 1);
}

// ---- animations --------------------------------------------------------------------------------------
// An animation record (0x2C bytes, sector +0x7C, count +0x4C): flags +0xC (1
// an object's, 2 / 4 a light's, 0x20 playing, 0x1000 uses the model's
// keyframes, 0x80000 ...), its object or light +0x24, the next record +0x28.
void Level_UpdateAnimation(u8* anim, u8* sector, s32 a3);   // 0x000C754B
PON_REF(0x000C754B, &Level_UpdateAnimation);   // TEMP until defined below

// Links the level's animation records: an object animation gets its object
// (flag 0x2000, an object header "BGobjexheader" pointing back at it, the
// model's keyframes when it has them), its next record, and wakes, hides or
// sleeps the object as its flags and the debug settings +0x320 / +0x324 say;
// a light animation gets its light and weight 1. Each is then updated once.
// PON_FIXTURE la: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE la: poke=0x4D00004C:{0|1|2|-1} poke=0x4D00007C:0x4E000000 poke=0x4D000030:{0|1|2} poke=0x4D000068:0x4E100000
// PON_FIXTURE la: poke=0x4D000044:{0|1|2} poke=0x4D000070:0x4E200000 poke=0x4D00013C:{1|0} poke=0x4D00016C:0x4E000000
// PON_FIXTURE la: poke=0x4D000120:1 poke=0x4D000158:0x4E100000 poke=0x4D000134:1 poke=0x4D000160:0x4E200000
// PON_FIXTURE la: poke=0x4E00000C:{1|2|4|0|0x21|0x81000|0x80001|0x1021} poke=0x4E000024:{-1|0|1|2} poke=0x4E000028:{-1|0|1}
// PON_FIXTURE la: poke=0x4E000004:{0|0x10001|0x10002} poke=0x4E000038:{1|6|0x21} poke=0x4E000050:{0|1|3} poke=0x4E000054:{0|-1}
// PON_FIXTURE la: poke=0x4E100050:{0|0x2000} poke=0x4E100064:{0|0x4E300000} poke=0x4E10006C:0x4E400000 poke=0x4E1000F4:0
// PON_FIXTURE la: poke=0x4E1000FC:0x4E400000 poke=0x4E300044:{0|0x4E500000|0} poke=0x4E300024:{0|1|0x10000}
// PON_FIXTURE la: poke=0x4E300028:{0|1} poke=0x4E400000:{0|8} poke=0x4E4000AC:int
// PON_FIXTURE la: poke=0x002EF594:0x40700000 poke=0x40700320:{0|0|1} poke=0x40700324:{0|0|1}
// PON_FIXTURE la: stub=0x000C1F4D:{0} out=0x000C1F4D:0@0x64:{0x4E600000}
// PON_TEST: args=0x40000100 ret=void seeds=256 use=la
PON_FUNC(0x000C3F10) void Level_LinkAnimations(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x4C);
        if (n == 0 || n <= 0)
            continue;
        u8* a = *(u8**)(sector + 0x7C);
        do {
            *(u16*)(a + 0x1C) = 0;
            *(u16*)(a + 0x1E) = 0;
            u32 f = *(u32*)(a + 0xC);
            if (f & 1) {
                s32 index = *(s32*)(a + 0x24);
                if (index < *(s32*)(sector + 0x30) && index >= 0) {
                    LevelObject* o = (LevelObject*)(*(u8**)(sector + 0x68) + index * 0x90);
                    *(LevelObject**)(a + 0x24) = o;
                    if (!(o->m_flags & 0x2000))
                        o->m_flags |= 0x2000;
                    if (*(u8**)(*(u8**)(a + 0x24) + 0x64) == NULL)
                        Level_CreateObjectHeader(*(u8**)(a + 0x24));
                    u8* header = *(u8**)(*(u8**)(a + 0x24) + 0x64);
                    *(u8**)(header + 0x4C) = a;
                    s32 next = *(s32*)(a + 0x28);
                    if (next < 0)
                        *(u8**)(a + 0x28) = NULL;
                    else
                        *(u8**)(a + 0x28) = *(u8**)(sector + 0x7C) + next * 0x2C;
                    if (*(u8**)(header + 0x44) == NULL && (**(u8**)(*(u8**)(a + 0x24) + 0x6C) & 8)) {
                        a[0xD] |= 0x10;
                        *(u8**)(header + 0x44) = *(u8**)(*(u8**)(*(u8**)(a + 0x24) + 0x6C) + 0xAC);
                    }
                    if (*(u8**)(header + 0x44) != NULL &&
                        *(s16*)(header + 0x28) + *(s16*)(header + 0x26) + *(s16*)(header + 0x24) == 0)
                        ((Mat4Packed*)(header + 0x24))->Set(*(Mat4**)(a + 0x24));
                    if (*(u16*)(a + 6) == *(u16*)(a + 4))
                        *(u32*)(a + 0xC) &= ~0x20u;
                    if ((a[0xC] & 0x20) || *(s32*)((u8*)g_levelDebugSettings_002EF594 + 0x320) != 0)
                        Level_WakeObject(*(LevelObject**)(a + 0x24));
                    if (a[0xE] & 8)
                        (*(LevelObject**)(a + 0x24))->m_flags |= 2;
                    if (*(s32*)((u8*)g_levelDebugSettings_002EF594 + 0x324) != 0)
                        Level_SleepObject(*(LevelObject**)(a + 0x24));
                } else {
                    *(u8**)(a + 0x24) = NULL;
                }
            } else if (f & 6) {
                s32 index = *(s32*)(a + 0x24);
                if (index < *(s32*)(sector + 0x44) && index >= 0)
                    *(u8**)(a + 0x24) = *(u8**)(sector + 0x70) + index * 0x1DC;
                else
                    *(u8**)(a + 0x24) = NULL;
                *(f32*)(a + 8) = 1.0f;
            }
            Level_UpdateAnimation(a, sector, 1);
            a += 0x2C;
        } while (--n != 0);
    }
}

// Links the level's path nodes (0x3C bytes, sector +0x84, count +0x54) into
// their groups (+0x24: list +0x74, count +0x46); a keyframed node (flag 0x40)
// gets a 0xE4-byte "BGkfpathnode" {object index, object, +4..+0xC, keys} in
// place of its object index (+0x14), copying the node's keys (+0x38, flag 1),
// marks its sector (0x40) and is placed at its first key.
void Level_PlacePathNode(u8* sector, u8* node);   // 0x000C6620
PON_REF(0x000C6620, &Level_PlacePathNode);   // TEMP until defined below
// PON_FIXTURE ln: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE ln: poke=0x4D000054:{0|1|2|-1} poke=0x4D000084:0x4E000000 poke=0x4D000068:0x4E100000 poke=0x4D00009C:0x4E200000
// PON_FIXTURE ln: poke=0x4D000000:{0|0x40|1} poke=0x4D000144:{1|0} poke=0x4D000174:0x4E000000 poke=0x4D000158:0x4E100000 poke=0x4D00018C:0x4E200000
// PON_FIXTURE ln: poke=0x4E000000:{0|0x40|0x41|1} poke=0x4E000024:{-1|0|1} poke=0x4E000014:{0|1|3} poke=0x4E000038:0x4E300000
// PON_FIXTURE ln: poke=0x4E00003C:{0x40|0} poke=0x4E000060:{1|-1} poke=0x4E000050:2
// PON_FIXTURE ln: poke=0x4E200046:{0|1} poke=0x4E200074:0x4E400000 poke=0x4E2000BE:{0|2} poke=0x4E2000EC:0x4E500000
// PON_FIXTURE ln: stub=0x002EFB00:{0x4F000000|0x4F100000} poke=0x002EFB00:0x0004696D
// PON_TEST: args=0x40000100 ret=void seeds=192 use=ln
PON_FUNC(0x000C40A8) void Level_LinkPathNodes(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x54);
        u8* node = *(u8**)(sector + 0x84);
        if (n <= 0)
            continue;
        do {
            s32 index = *(s32*)(node + 0x24);
            if (index < 0) {
                *(u8**)(node + 0x24) = NULL;
            } else {
                u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                *(u8**)(node + 0x24) = group;
                (*(u8***)(group + 0x74))[*(s16*)(group + 0x46)] = node;
                (*(s16*)(*(u8**)(node + 0x24) + 0x46))++;
            }
            if (node[0] & 0x40) {
                s32* k = (s32*)g_levelAlloc_002EFB00(0xE4, "BGkfpathnode");
                s32 object = *(s32*)(node + 0x14);
                k[0] = object;
                k[1] = (s32)(*(u8**)(sector + 0x68) + object * 0x90);
                k[2] = *(s32*)(node + 4);
                k[3] = *(s32*)(node + 8);
                k[4] = *(s32*)(node + 0xC);
                *(s32**)(node + 0x14) = k;
                *(u32*)sector |= 0x40;
                if (node[0] & 1)
                    *(LevelPathKeys*)(k + 5) = **(LevelPathKeys**)(node + 0x38);
                Level_PlacePathNode(sector, node);
            }
            node += 0x3C;
        } while (--n != 0);
    }
}

// ---- light shadows -------------------------------------------------------------------------------------
// A render viewport (RenderPlatform.h's RenderViewport, 0x4CC bytes) as a
// light's shadow view sets it up.
struct LevelShadowViewport {
    u8 m_000[0x48];
    s32 m_width;                  // 0x048
    s32 m_height;                 // 0x04C
    u8 m_050[0x70 - 0x50];
    f32 m_nearZ;                  // 0x070
    f32 m_farZ;                   // 0x074
    u8 m_078[0x8C - 0x78];
    f32 m_focal;                  // 0x08C
    u8 m_090[0x114 - 0x90];
    Plane m_planes[6];            // 0x114
    u8 m_174[0x238 - 0x174];
    Mat4 m_view;                  // 0x238: the camera's matrix
    u8 m_278[4];
    Vec3 m_eye;                   // 0x27C
    u8 m_288[0x4CC - 0x288];

    LevelShadowViewport();        // 0x000A68D0 (config/symbols.d/Level3D2.tsv)
};
PON_SIZE(LevelShadowViewport, 0x4CC);
x87 Level_Acos_00023F1D(f32 x);
PON_REF(0x00023F1D, &Level_Acos_00023F1D);
void Level_ViewportSetFov_0004BCA5(f32 degrees, LevelShadowViewport* vp, f32 aspect);
void Level_ShadowSetupLightView_000A6320(u8* light, s32 width, s32 height, f32 focal);
void Level_ViewportUpdateFrustum_0004BE58(LevelShadowViewport* vp);
PON_REF(0x0004BCA5, &Level_ViewportSetFov_0004BCA5);
PON_REF(0x000A6320, &Level_ShadowSetupLightView_000A6320);
PON_REF(0x0004BE58, &Level_ViewportUpdateFrustum_0004BE58);

// Sets up a shadow-casting light (flags 0x70; RenderPlatform.h's RtLight): a
// 256 x 256 view with the cone's field of view from the light's view matrix
// (+0x78) and position, near 0 and far its range (+0x24); the light keeps
// the view's frustum planes (+0x124: planes 4, 5, 0-3) and its direction
// (+0xF8: the view's negated z axis).
// PON_FIXTURE ls2: poke=0x40000100:{0|0x10|0x40|0x71|0x8F} poke=0x40000134:float poke=0x40000124:float
// PON_FIXTURE ls2: poke=0x40000108:float poke=0x4000010C:float poke=0x40000110:float poke=0x40000180:float poke=0x40000190:float poke=0x400001A0:float
// PON_FIXTURE ls2: stub=0x00023F1D:f{0|0.5|1.5707963|3}
// PON_FIXTURE ls2: out=0x0004BE58:0@0x114:float out=0x0004BE58:0@0x120:float out=0x0004BE58:0@0x128:float out=0x0004BE58:0@0x13C:float
// PON_FIXTURE ls2: out=0x0004BE58:0@0x140:float out=0x0004BE58:0@0x14C:float out=0x0004BE58:0@0x154:float out=0x0004BE58:0@0x168:float
// PON_FIXTURE ls2: out=0x0004BE58:0@0x170:float out=0x0004BCA5:1@0x8C:float
// PON_FIXTURE ls2: deref=0x0004BE58:0:0x288 deref=0x000A6320:0:4 deref=0x001101ED:ecx@-0x238:0x238
// PON_TEST: args=0x40000100 ret=void seeds=128 use=ls2
PON_FUNC(0x000C417B) void Level_SetupLightShadow(u8* light) {
    LevelShadowViewport vp;
    memset(&vp, 0, 0x4CC);
    vp.m_width = 0x100;
    vp.m_height = 0x100;
    if (!(light[0] & 0x70))
        return;
    Level_ViewportSetFov_0004BCA5((f32)(Level_Acos_00023F1D(Level_X87Copy(*(f32*)(light + 0x34))) * (x87)57.295776f),
                                  &vp, 1.0f);
    Level_ShadowSetupLightView_000A6320(light, vp.m_width, vp.m_height, Level_X87Copy(vp.m_focal));
    vp.m_view = *(Mat4*)(light + 0x78);
    vp.m_eye = *(Vec3*)(light + 8);
    vp.m_nearZ = 0.0f;
    vp.m_farZ = *(f32*)(light + 0x24);
    Level_ViewportUpdateFrustum_0004BE58(&vp);
    Plane* planes = (Plane*)(light + 0x124);
    planes[0] = vp.m_planes[4];
    planes[1] = vp.m_planes[5];
    planes[2] = vp.m_planes[0];
    planes[3] = vp.m_planes[1];
    planes[4] = vp.m_planes[2];
    planes[5] = vp.m_planes[3];
    *(f32*)(light + 0xF8) = 0.0f - *(f32*)(light + 0x80);
    *(f32*)(light + 0xFC) = 0.0f - *(f32*)(light + 0x90);
    *(f32*)(light + 0x100) = 0.0f - *(f32*)(light + 0xA0);
}

// Sets up the level's lights (0x1DC bytes, sector +0x70, count +0x44): the
// shadow view, the two object indices (+0x1CC, +0x1D4: their matrices), flag
// 0x2000 adds 0x4000, and the group (+0x110: list +0x6C, count +0x42).
// PON_FIXTURE ll: poke=0x4000014C:{0|1|2} poke=0x4000019C:0x4D000000
// PON_FIXTURE ll: poke=0x4D000044:{0|1|2|-1} poke=0x4D000070:0x4E000000 poke=0x4D000068:0x4E100000 poke=0x4D00009C:0x4E200000
// PON_FIXTURE ll: poke=0x4D000134:{1|0} poke=0x4D000160:0x4E000400 poke=0x4D000158:0x4E100000 poke=0x4D00018C:0x4E200000
// PON_FIXTURE ll: poke=0x4E000000:{0|0x2000|0x6000|0x4000} poke=0x4E0001CC:{-1|0|2} poke=0x4E0001D4:{1|-1} poke=0x4E000110:{-1|0|1}
// PON_FIXTURE ll: poke=0x4E0001DC:{0x2000|0} poke=0x4E0003A8:{0|-1} poke=0x4E0003B0:{-1|3} poke=0x4E0002EC:{1|-1}
// PON_FIXTURE ll: poke=0x4E000400:0x2000 poke=0x4E0005CC:1 poke=0x4E0005D4:-1 poke=0x4E000510:{-1|0}
// PON_FIXTURE ll: poke=0x4E200042:{0|1} poke=0x4E20006C:0x4E300000 poke=0x4E2000BA:{0|2} poke=0x4E2000E4:0x4E400000
// PON_TEST: args=0x40000100 ret=void seeds=192 use=ll
PON_FUNC(0x000C4306) void Level_SetupLights(LevelBind* level) {
    u8* sector = level->m_sectors;
    for (s32 s = level->m_sectorCount; s > 0; s--, sector += 0xF0) {
        s32 n = *(s32*)(sector + 0x44);
        if (n == 0 || n <= 0)
            continue;
        u8* light = *(u8**)(sector + 0x70);
        do {
            Level_SetupLightShadow(light);
            s32 a = *(s32*)(light + 0x1CC);
            if (a < 0)
                *(u8**)(light + 0x1CC) = NULL;
            else
                *(u8**)(light + 0x1CC) = *(u8**)(sector + 0x68) + a * 0x90;
            s32 b = *(s32*)(light + 0x1D4);
            if (b < 0)
                *(u8**)(light + 0x1D4) = NULL;
            else
                *(u8**)(light + 0x1D4) = *(u8**)(sector + 0x68) + b * 0x90;
            u32 f = *(u32*)light;
            if (f & 0x2000)
                *(u32*)light = f | 0x4000;
            s32 index = *(s32*)(light + 0x110);
            if (index < 0) {
                *(u8**)(light + 0x110) = NULL;
            } else {
                u8* group = *(u8**)(sector + 0x9C) + index * 0x78;
                *(u8**)(light + 0x110) = group;
                (*(u8***)(group + 0x6C))[*(s16*)(group + 0x42)] = light;
                (*(s16*)(*(u8**)(light + 0x110) + 0x42))++;
            }
            light += 0x1DC;
        } while (--n != 0);
    }
}
