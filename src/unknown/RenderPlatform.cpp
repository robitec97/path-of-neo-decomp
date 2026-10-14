// RenderPlatform.cpp - the translation unit 0x000A5501-0x000A7E6B (name and
// directory unknown; descriptive). See docs/findings/RenderPlatform.md.
//
// Contents, in address order: the ".dcs" patch model loader, real-time lights
// ("rtlight") and their colour fades ("lightmod"), the shadow object pools and
// the per-viewport shadow light selection, the viewport constructor, the render
// callbacks the platform interface points to, the viewport creation
// ("viewport"), the shared render init (0x000A7AFB) and the platform init
// (0x000A7D58: "debugsettings", "gamepointers").
//
// Bounds: SX3Scheduler.cpp ends at 0x000A5500 (its .rdata ends with
// "AI_ScheduledEvent"); this file's .rdata starts with "ModelBRPS" and runs to
// "debugsettings" (0x00288AA0) without a FLT_EPSILON/FLT_MAX/pi triple; the
// triple at 0x00288AB0 opens SX3FastInstanceDraw.cpp's. The next file
// (RenderFrame.cpp, 0x000A7E6C) has its own static std::string and .bss
// (0x002D0D9C, 0x00303E00...); this one has the static string 0x002D0D80 and
// the .bss word 0x00303DF8.
#include <pon/pon.h>
#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/RenderPlatform.h"
#include "unknown/VectorMath.h"

extern "C" {
char* strrchr(const char* s, int c);
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
int sprintf(char* buffer, const char* format, ...);
}

// ---- externals -------------------------------------------------------------------------------
// The empty debug hook (0x00023ECD), called with the model and its texture library.
void RenderPlatform_DebugHook_00023ECD(void* a, void* b);
PON_REF(0x00023ECD, &RenderPlatform_DebugHook_00023ECD);

bool File_Exists_00157291(const char* name, bool inWad);
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x00157291, &File_Exists_00157291);
PON_REF(0x001576CD, &File_Incbin_001576CD);

// SX3MaterialLibrary.cpp: the library of a model is destroyed by the model's
// address (used as the library id) and loaded by name.
void SX3MaterialLibrary_Destroy(u32 id);                                                    // 0x000A9590
void* SX3MaterialLibrary_LoadXbox(const char* name, s32 kind, s32 number, u8 text);         // 0x000A96BA
PON_REF(0x000A9590, &SX3MaterialLibrary_Destroy);
PON_REF(0x000A96BA, &SX3MaterialLibrary_LoadXbox);

// The streaming resource manager (0x0030FDE8, SX3ResourceManager.cpp); slot 9
// loads a model file (in this build the shared empty "return 0" 0x000AB706).
class RenderPlatformResourceManager {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void* LoadModel(const char* name, s32* jointCount, s32 a3, s32 a4, s32 a5);   // 9
};
extern RenderPlatformResourceManager* g_renderResourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_renderResourceManager_0030FDE8);

// ---- the platform interface (0x002EEC88, 0xED4 bytes) -------------------------------------------
// Hooks the platform may set (all NULL in this build unless noted).
extern void (*g_pfModelLoaded_002EF324)(void* model);
PON_REF(0x002EF324, &g_pfModelLoaded_002EF324);
extern void (*g_pfModelFreed_002EF328)(void* model);
PON_REF(0x002EF328, &g_pfModelFreed_002EF328);

// ---- .dcs patch models ---------------------------------------------------------------------------
// A patch object (0x40-byte header + its inline data words).
struct DCPatchObject {
    u8 m_00[0x0F];
    u8 m_0F;                // 0x0F: cleared when loaded
    u8 m_10[0x1C - 0x10];
    s32 index;              // 0x1C: its index in the model
    u8 m_20[0x24 - 0x20];
    s32 hasStrips;          // 0x24: the first strip block (+0x34) is present
    u8 m_28[0x2C - 0x28];
    s32 group;              // 0x2C: objects following one of the same group share its data
    s32 dataCount;          // 0x30: inline data words (rounded up to 4)
    u32 strips;             // 0x34: size in the file, then a pointer into the strip block
    u32 strips2;            // 0x38: the same for the second block
    void* data;             // 0x3C: the inline data (+0x40)
};
PON_SIZE(DCPatchObject, 0x40);

// One cloth record (0x80 bytes): four arrays.
struct DCClothRecord {
    s32 count0;             // 0x00: entries of 0x18 bytes
    void* data0;            // 0x04
    s32 count8;             // 0x08: entries of 0x2C bytes
    void* data8;            // 0x0C
    s32 count10;            // 0x10: entries of 0x50 bytes
    void* data10;           // 0x14
    s32 count18;            // 0x18: words
    void* data18;           // 0x1C
    u8 m_20[0x80 - 0x20];
};
PON_SIZE(DCClothRecord, 0x80);

struct DCCloth {
    s32 m_00;
    s32 count;              // 0x04: words at +0x08
    void* words;            // 0x08
    s32 m_0C;
    s32 recordCount;        // 0x10
    DCClothRecord* records; // 0x14
};
PON_SIZE(DCCloth, 0x18);

// "DCPatchModel": the file header (0x50 bytes) and the object table.
struct DCPatchModel {
    u8 m_00[0x18];
    void* jointMatrices;    // 0x18: joints x 0x24 bytes
    u32 jointOffsets;       // 0x1C: the joint count in the file, then joints x 12 bytes
    void* jointPositions;   // 0x20: joints x 12 bytes
    u8 m_24[0x38 - 0x24];
    s32 m_38;               // 0x38: cleared when loaded
    DCCloth* cloth;         // 0x3C: non-zero in the file when the model has cloth
    u16 brpsCount;          // 0x40
    u8 m_42[2];
    void* brps;             // 0x44: "ModelBRPS", brpsCount x 0x94 bytes
    s32 objectCount;        // 0x48
    s32 version;            // 0x4C: 11
    DCPatchObject* objects[1];  // 0x50
};
PON_OFFSET(DCPatchModel, brps, 0x44);
PON_OFFSET(DCPatchModel, objects, 0x50);

// Frees a model unless `keep` (the caller's model name matched a fixed string):
// its texture library, the BRPS block, then the platform hook. The objects,
// joints and cloth blocks are not freed (original behaviour).
// PON_TEST: args=ptr,{0|1|0x100} ret=void poke=0x002EFB0C:0x0004696D poke=0x002EF328:{0|0x000187A3}
// PON_TEST: poke=0x40000144:{0|0x4C000000|0x4C000000}
PON_FUNC(0x000A5501) void DCPatchModel_Free(DCPatchModel* model, u8 keep) {
    if (keep)
        return;
    SX3MaterialLibrary_Destroy((u32)model);
    if (model->brps != NULL)
        g_pfnFree(model->brps);
    if (g_pfModelFreed_002EF328 != NULL)
        g_pfModelFreed_002EF328(model);
}

// Loads "<path minus extension>_11" (a WAD file) into separately allocated
// blocks, or hands a ".dcs_11" file to the resource manager when one exists.
// `file` is an already loaded image (freed here). Version 11 only.
// The file image is built by pokes for 0 or 8 joints (two layouts), two objects
// (the second in the first one's group or not), cloth with one record and two
// BRPS entries; allocations return distinct arena blocks. File_Exists may also
// create the resource manager (out=), which reaches its second LoadModel call.
// PON_TEST: args=str:actors/neo.lvl,{0|0x40100100},{0|0x40200100},int,int ret=ptr seeds=96
// PON_TEST: poke=0x0030FDE8:{0|0|0|0x4D000000} poke=0x4D000000:0x4D000100 poke=0x4D000124:0x000AB706
// PON_TEST: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:ptr poke=0x002EFB0C:0x0004696D
// PON_TEST: poke=0x002EF324:{0|0x000187A3} stub=0x00157291:{0|1} stub=0x001576CD:{0|0x40100100|0x40100100}
// PON_TEST: out=0x00157291:*0x0030FDE8:{0|0x4D000000} execute=0x001FA1D0,0x001FA1E0,0x001FA2C8
// PON_TEST: deref=0x00157291:0:18 deref=0x001576CD:0:18 deref=0x000A96BA:0:18
// PON_TEST: poke=0x4010011C:{0|8} poke=0x4010013C:{0|1} poke=0x40100140:{0|2} poke=0x40100148:2
// PON_TEST: poke=0x4010014C:{11|11|11|10} poke=0x4010017C:1 poke=0x40100184:5 poke=0x40100188:{1|4} poke=0x4010018C:8
// PON_TEST: poke=0x40100190:4 poke=0x401001D8:{0|1} poke=0x401001E0:{5|6} poke=0x401001E4:0 poke=0x401001E8:0
// PON_TEST: poke=0x401001EC:4 poke=0x401001FC:1 poke=0x40100208:1 poke=0x40100214:1 poke=0x4010021C:1
// PON_TEST: poke=0x40100224:1 poke=0x4010022C:1 poke=0x4010035C:1 poke=0x40100364:5 poke=0x40100368:{1|4}
// PON_TEST: poke=0x4010036C:8 poke=0x40100370:4 poke=0x401003B8:{0|1} poke=0x401003C0:{5|6} poke=0x401003C4:0
// PON_TEST: poke=0x401003C8:0 poke=0x401003CC:4 poke=0x401003DC:1 poke=0x401003E8:1 poke=0x401003F4:1
// PON_TEST: poke=0x401003FC:1 poke=0x40100404:1 poke=0x4010040C:1
PON_FUNC(0x000A5532) DCPatchModel* DCPatchModel_Load(char* path, u8* file, s32* jointCount, s32 a4, s32 a5) {
    char name[0x400];
    char dcsName[0x400];
    char suffix[16];
    if (g_renderResourceManager_0030FDE8 != NULL) {
        *strrchr(path, '.') = 0;
        sprintf(suffix, ".dcs_%d", 11);
        strcat(path, suffix);
        return (DCPatchModel*)g_renderResourceManager_0030FDE8->LoadModel(path, jointCount, 0, 0, a5);
    }
    u32 i;
    for (i = 0; i < strlen(path); i++) {
        if (path[i] != '.')
            dcsName[i] = path[i];
    }
    dcsName[i] = 0;
    strcpy(name, path);
    sprintf(name + strlen(name), "_%d", 11);
    if (file == NULL) {
        for (i = 0; i < strlen(name); i++) {
            if (name[i] == '.')
                break;
            dcsName[i] = name[i];
        }
        dcsName[i] = 0;
        sprintf(dcsName + strlen(dcsName), ".dcs_%d", 11);
        if (File_Exists_00157291(dcsName, true)) {
            strcpy(path, dcsName);
            RimTrace(".DCS MODEL AVAILABLE LOADING FILE %s\n", dcsName);
            if (g_renderResourceManager_0030FDE8 == NULL)
                return NULL;
            return (DCPatchModel*)g_renderResourceManager_0030FDE8->LoadModel(dcsName, jointCount, 0, 0, 0);
        }
        file = (u8*)File_Incbin_001576CD(name, true, false);
    }
    DCPatchModel* src = (DCPatchModel*)file;
    if (src == NULL || src->version != 11)
        return NULL;

    DCPatchModel* model = (DCPatchModel*)g_pfnAlloc(src->objectCount * 4 + 0x50, "DCPatchModel");
    memcpy(model, file, 0x50);
    s32 joints = (s32)model->jointOffsets;
    u32 offset = model->objectCount * 4 + 0x50;
    if (jointCount != NULL)
        *jointCount = joints;
    if (joints == 0) {
        model->jointOffsets = 0;
        model->jointPositions = NULL;
        model->jointMatrices = NULL;
    } else {
        u32 size = joints * 12;
        model->jointOffsets = (u32)g_pfnAlloc(size, "DCjointoffsets");
        memcpy((void*)model->jointOffsets, file + offset, size);
        offset += size;
        model->jointPositions = g_pfnAlloc(size, "DCjointpositions");
        memcpy(model->jointPositions, file + offset, size);
        offset += size;
        u32 size2 = joints * 0x24;
        model->jointMatrices = g_pfnAlloc(size2, "DCjointpositions");
        memcpy(model->jointMatrices, file + offset, size2);
        offset += size2;
    }

    // Point the file's object table at the objects and add up the strip blocks.
    u8* p = file + offset;
    u32 stripTotal = 0;
    for (s32 n = 0; n < src->objectCount; n++) {
        src->objects[n] = (DCPatchObject*)p;
        DCPatchObject* o = (DCPatchObject*)p;
        u32 strips = o->strips2 + o->strips;
        stripTotal += strips;
        p += strips + ((o->dataCount + 3) & ~3) * 4 + 0x40;
    }

    s32 lastGroup = -2;
    void* lastData = NULL;
    s32 lastCount = 0;
    u8* strips = NULL;
    if (stripTotal != 0)
        strips = (u8*)g_pfnAlloc(stripTotal, "DCtristrips");
    u32 pos = offset;
    for (s32 n = 0; n < model->objectCount; n++) {
        DCPatchObject* from = src->objects[n];
        pos += 0x40;
        DCPatchObject* o = (DCPatchObject*)g_pfnAlloc(((from->dataCount + 3) & ~3) * 4 + 0x40, "DCPatchObject");
        memcpy(o, from, 0x40);
        model->objects[n] = o;
        o->m_0F = 0;
        model->objects[n]->index = n;
        if (o->dataCount != 0) {
            u32 size = ((o->dataCount + 3) & ~3) << 2;
            o->data = (u8*)o + 0x40;
            memcpy((u8*)o + 0x40, file + pos, size);
            pos += size;
        }
        if (lastGroup == o->group) {
            o->data = lastData;
            o->dataCount = lastCount;
        } else {
            lastGroup = o->group;
            lastData = o->data;
            lastCount = o->dataCount;
        }
        if (o->hasStrips != 0) {
            u32 size = o->strips;
            o->strips = (u32)strips;
            memcpy(strips, file + pos, size);
            strips += size;
            pos += size;
        }
        u32 size2 = o->strips2;
        if (size2 != 0) {
            o->strips2 = (u32)strips;
            memcpy(strips, file + pos, size2);
            strips += size2;
            pos += size2;
        }
    }

    u8* q = file + pos;
    if (model->cloth != NULL) {
        model->cloth = (DCCloth*)g_pfnAlloc(0x18, "Cloth");
        memcpy(model->cloth, q, 0x18);
        q += 0x18;
        model->cloth->words = g_pfnAlloc(model->cloth->count << 2, "Cloth");
        memcpy(model->cloth->words, q, model->cloth->count << 2);
        q += model->cloth->count * 4;
        model->cloth->records = (DCClothRecord*)g_pfnAlloc(model->cloth->recordCount << 7, "Cloth");
        memcpy(model->cloth->records, q, model->cloth->recordCount << 7);
        q += model->cloth->recordCount << 7;
        for (s32 n = 0; n < model->cloth->recordCount; n++) {
            DCClothRecord* r = &model->cloth->records[n];
            u32 size = r->count10 * 0x50;
            r->data10 = g_pfnAlloc(size, "Cloth");
            memcpy(r->data10, q, size);
            q += size;
            size = r->count0 * 0x18;
            r->data0 = g_pfnAlloc(size, "Cloth");
            memcpy(r->data0, q, size);
            q += size;
            size = r->count8 * 0x2C;
            r->data8 = g_pfnAlloc(size, "Cloth");
            memcpy(r->data8, q, size);
            q += size;
            size = r->count18 << 2;
            r->data18 = g_pfnAlloc(size, "Cloth");
            memcpy(r->data18, q, size);
            q += size;
        }
    }
    model->brps = g_pfnAlloc(model->brpsCount * 0x94, "ModelBRPS");
    memcpy(model->brps, q, model->brpsCount * 0x94);
    model->m_38 = 0;
    g_pfnFree(file);
    void* library = SX3MaterialLibrary_LoadXbox(name, 2, 11, 0);
    RenderPlatform_DebugHook_00023ECD(model, library);
    if (g_pfModelLoaded_002EF324 != NULL)
        g_pfModelLoaded_002EF324(model);
    return model;
}

// ---- real-time lights ------------------------------------------------------------------------------
extern RenderLightOwner* g_renderGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_renderGamePointers_002EEC54);
// The platform frame counter (first word of the platform interface).
extern s32 g_renderFrame_002EEC88;
PON_REF(0x002EEC88, &g_renderFrame_002EEC88);

void SX2Game_ClearEffectLinks_0004134C();
PON_REF(0x0004134C, &SX2Game_ClearEffectLinks_0004134C);
extern "C" double cos(double x);

// Adds a light to the owner's list. Negative colour components make a
// subtractive light (their low bytes negated); `life` > 0 counts frames.
// PON_TEST: args=ptr,int,ptr,{0|0x40300100},float,{0|0|0x41F00000|0x7FC00000|0x80000000},{0|5|-5|200},{0|7|-7},{3|-3|255},{-1|0|1|30},{0|0x10|0x200} ret=ptr
// PON_TEST: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100} poke=0x002EEC54:0x40500100 execute=0x0011319D
// PON_TEST: execute=0x001F9FF4
PON_FUNC(0x000A5B28) RtLight* RtLight_Create(RenderLightOwner* owner, s32 zone, const Vec3* position, const Vec3* target,
                                             f32 intensity, f32 cone, s32 r, s32 g, s32 b, s32 life, u32 flags) {
    RtLight* light = (RtLight*)g_pfnAlloc(0x1DC, "rtlight");
    memset(light, 0, 0x1DC);
    light->flags = flags | 0x161;
    if (cone == 0.0f)
        light->flags = (flags | 0x161) | 8;
    else
        light->flags = (flags | 0x161) | 4;
    light->life = life;
    if (life > 0)
        light->life = life + 1;
    light->zone = zone;
    light->position = *position;
    f32 m30;
    if (target == NULL) {
        m30 = 0.9f;
        light->cosCone = 0.9f;
    } else {
        light->target = *target;
        Vec3_SubTo(&light->direction, &light->target, &light->position);
        Vec3_Normalize(&light->direction);
        light->cosCone = (f32)cos((double)cone * (double)0.017453292f);
        m30 = 1.0f;
    }
    light->cosInner = m30;
    light->innerRange = 1.0f;
    light->range = intensity * 100.0f;
    if (r < 0 || g < 0 || b < 0) {
        ((u8*)&light->flags)[1] |= 2;
        r = (u8)-(s8)r;
        g = (u8)-(s8)g;
        b = (u8)-(s8)b;
    }
    light->r = (u8)r;
    light->b = (u8)b;
    light->g = (u8)g;
    light->next = owner->lights;
    owner->lightCount++;
    owner->lights = light;
    g_renderGamePointers_002EEC54->m_1B0 = 1;
    owner->flags |= 1;
    light->modCount = 0;
    light->frame = g_renderFrame_002EEC88;
    light->m_108 = 0.0f;
    return light;
}

// Frees every light and light modifier.
// PON_TEST: args=ptr ret=void poke=0x002EFB0C:0x0004696D poke=0x400002AC:{0|0x40100100} poke=0x401002C8:{0|0x40200100}
// PON_TEST: poke=0x402002C8:0 poke=0x400002B4:{0|0x40300100} poke=0x40300118:{0|0x40400100} poke=0x40400118:0
PON_FUNC(0x000A5C9D) void RtLights_Clear(RenderLightOwner* owner) {
    SX2Game_ClearEffectLinks_0004134C();
    for (RtLight* light = owner->lights; light != NULL;) {
        RtLight* next = light->next;
        g_pfnFree(light);
        light = next;
    }
    owner->flags |= 1;
    owner->lights = NULL;
    owner->lightCount = 0;
    for (RtLightMod* mod = owner->mods; mod != NULL;) {
        RtLightMod* next = mod->next;
        g_pfnFree(mod);
        mod = next;
    }
    owner->mods = NULL;
}

// PON_TEST: args=ptr,ptr,int,int,int ret=void
PON_FUNC(0x000A5CFC) void RtLight_SetColour(RenderLightOwner* owner, RtLight* light, u8 r, u8 g, u8 b) {
    light->r = r;
    light->g = g;
    light->b = b;
    light->frame = g_renderFrame_002EEC88;
    owner->flags |= 1;
}

// Expires `light` and removes every expired light (life 0) from the list.
// PON_TEST: args=ptr,{0|0x40100100|0x40200100} ret=void poke=0x002EFB0C:0x0004696D
// PON_TEST: poke=0x400002AC:{0|0x40100100} poke=0x401002C8:{0|0x40200100} poke=0x402002C8:{0|0x40300100}
// PON_TEST: poke=0x403002C8:0 poke=0x401002C0:{0|1|-1} poke=0x402002C0:{0|5} poke=0x403002C0:{0|-1}
PON_FUNC(0x000A5D28) void RtLights_Remove(RenderLightOwner* owner, RtLight* expire) {
    RtLight* prev = NULL;
    RtLight* light = owner->lights;
    while (light != NULL) {
        RtLight* next = light->next;
        if (light == expire)
            light->life = 0;
        if (light->life == 0) {
            if (prev != NULL)
                prev->next = next;
            else
                owner->lights = next;
            g_pfnFree(light);
            owner->flags |= 1;
            owner->lightCount--;
        } else {
            prev = light;
        }
        light = next;
    }
}

// A new modifier for `light` (at most 5 per light).
// PON_TEST: args=ptr,ptr ret=ptr poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100}
// PON_TEST: poke=0x4010020C:{0|4|5|6}
PON_FUNC(0x000A5D88) RtLightMod* RtLightMod_New(RenderLightOwner* owner, RtLight* light) {
    if (light->modCount >= 5)
        return NULL;
    RtLightMod* mod = (RtLightMod*)g_pfnAlloc(0x1C, "lightmod");
    memset(mod, 0, 0x1C);
    mod->elapsed = 0;
    mod->lightId = light->id;
    light->modCount++;
    mod->next = owner->mods;
    owner->mods = mod;
    return mod;
}

// PON_TEST: args=ptr,{0|0x40100100|0x40200100|0x40300100} ret=void poke=0x002EFB0C:0x0004696D
// PON_TEST: poke=0x400002B4:{0|0x40100100} poke=0x40100118:{0|0x40200100} poke=0x40200118:{0|0x40300100}
// PON_TEST: poke=0x40300118:0
PON_FUNC(0x000A5DDB) void RtLightMod_Delete(RenderLightOwner* owner, RtLightMod* remove) {
    RtLightMod* prev = NULL;
    RtLightMod* mod = owner->mods;
    while (mod != NULL) {
        RtLightMod* next = mod->next;
        if (mod == remove) {
            if (prev != NULL)
                prev->next = next;
            else
                owner->mods = next;
            g_pfnFree(mod);
        } else {
            prev = mod;
        }
        mod = next;
    }
}

// Advances the owner's modifiers of `light` by one frame: mode 0 blends the
// colour towards the target; a finished modifier is deleted.
// SetColour keeps EDX (the modifier) for the caller (/GL), so it is executed.
// PON_TEST: args=ptr,ptr ret=void poke=0x002EFB0C:0x0004696D execute=0x000A5CFC shallow=0x000A5DDB
// PON_TEST: poke=0x40100104:{0|9} poke=0x40100128:{0x00FF8040|0x00102030} poke=0x4010012A:{0|0xFF|0x80}
// PON_TEST: poke=0x400002B4:{0|0x40300100} poke=0x40300100:{0|9} poke=0x40300104:{0x00FF0010|0x00001020}
// PON_TEST: poke=0x4030010C:{1|4|30} poke=0x40300110:{0|3|29|-1} poke=0x40300114:{0|0|1} poke=0x40300118:{0|0x40400100}
// PON_TEST: poke=0x40400100:{0|9} poke=0x40400104:{0x00808080|0x00FFFFFF} poke=0x4040010C:{2|7}
// PON_TEST: poke=0x40400110:{0|1|2|6} poke=0x40400114:{0|1} poke=0x40400118:0
PON_FUNC(0x000A5E1C) void RtLightMods_Update(RenderLightOwner* owner, RtLight* light) {
    for (RtLightMod* mod = owner->mods; mod != NULL;) {
        RtLightMod* next = mod->next;
        if (mod->lightId == light->id) {
            f32 frames = (f32)mod->frames;
            f32 t = (f32)(mod->elapsed + 1) / frames;
            f32 s = 1.0f - t;
            if (mod->mode == 0)
                RtLight_SetColour(owner, light, (s32)((f32)light->r * s + (f32)mod->r * t),
                                  (s32)((f32)light->g * s + (f32)mod->g * t),
                                  (s32)((f32)light->b * s + (f32)mod->b * t));
            mod->elapsed++;
            if (mod->elapsed > mod->frames) {
                RtLightMod_Delete(owner, mod);
                light->modCount--;
            }
        }
        mod = next;
    }
}

// A colour fade of `frames` frames for `light` (RIM light command).
// PON_TEST: args=ptr,int,int ret=void shallow=0x000A5D88 poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100}
// PON_TEST: poke=0x002EEC54:0x40500100 poke=0x4000020C:{0|5|9}
PON_FUNC(0x000A5EFB) void RtLight_FadeColour(RtLight* light, u32 colour, s32 frames) {
    RtLightMod* mod = RtLightMod_New(g_renderGamePointers_002EEC54, light);
    if (mod != NULL) {
        mod->mode = 0;
        *(u32*)&mod->r = colour;
        mod->frames = frames;
    }
}

// Mode 1 modifier (RIM light command); its value is not used by the update.
// PON_TEST: args=ptr,float,int ret=void shallow=0x000A5D88 poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100}
// PON_TEST: poke=0x002EEC54:0x40500100 poke=0x4000020C:{0|5|9}
PON_FUNC(0x000A5F23) void RtLight_FadeValue(RtLight* light, f32 value, s32 frames) {
    RtLightMod* mod = RtLightMod_New(g_renderGamePointers_002EEC54, light);
    if (mod != NULL) {
        mod->m_08 = value;
        mod->frames = frames;
        mod->mode = 1;
    }
}

// ---- shadow pools -----------------------------------------------------------------------------------
// Shadow list nodes freed and never counted up in this build.
PON_DATA(0x00303DF8) s32 g_shadowListCount_00303DF8;

// The first viewport of the platform's list (0x002EF590), linked through +0x480.
extern RenderViewport* g_renderViewportList_002EF590;
PON_REF(0x002EF590, &g_renderViewportList_002EF590);
PON_REF(0x00303E28, &g_renderViewports);

// Frees the shadow lists of every viewport in the list, then (eight times) the
// list of the ninth RenderFrame viewport (original behaviour: one viewport).
// PON_TEST: ret=void poke=0x002EFB0C:0x0004696D poke=0x00303DF8:{0|5}
// PON_TEST: poke=0x002EF590:{0|0x40000100} poke=0x40000580:{0|0x40100100} poke=0x40100580:0
// PON_TEST: poke=0x40000598:{0|0x40200100} poke=0x40200148:{0|0x40300100} poke=0x40300148:0
// PON_TEST: poke=0x40100598:{0|0x40400100} poke=0x40400148:0 poke=0x00306920:{0|0x40500100|0x40500100}
// PON_TEST: poke=0x40500148:{0|0x40600100} poke=0x40600148:0
PON_FUNC(0x000A5F52) void Shadow_FreeViewportLists() {
    for (RenderViewport* vp = g_renderViewportList_002EF590; vp != NULL; vp = vp->next) {
        for (ShadowListNode* node = vp->shadowList; node != NULL;) {
            ShadowListNode* next = node->next;
            g_pfnFree(node);
            g_shadowListCount_00303DF8--;
            node = next;
        }
        vp->shadowList = NULL;
    }
    for (s32 i = 8; i != 0; i--) {
        for (ShadowListNode* node = g_renderViewports[8].shadowList; node != NULL;) {
            ShadowListNode* next = node->next;
            g_pfnFree(node);
            g_shadowListCount_00303DF8--;
            node = next;
        }
        g_renderViewports[8].shadowList = NULL;
    }
}

// "shadowheaderptr" and its pool of 0x400 nodes, all on the free list.
// PON_TEST: args=ptr ret=void poke=0x002EFB00:0x00046B8A stub=0x00046B8A:ptr
PON_FUNC(0x000A5FB9) void Shadow_CreateHeader(RenderLightOwner* owner) {
    owner->shadows = (ShadowHeader*)g_pfnAlloc(0xA44, "shadowheaderptr");
    memset(owner->shadows, 0, 0xA44);
    owner->shadows->maxLights = 4;
    owner->shadows->poolSize = 0x400;
    owner->shadows->pool = (ShadowNode*)g_pfnAlloc(owner->shadows->poolSize << 4, "ShadowObjectPoolPtr");
    owner->shadows->freeList = owner->shadows->pool;
    ShadowHeader* header = owner->shadows;
    ShadowNode* node = header->freeList;
    for (s32 n = header->poolSize; n > 0; n--) {
        node->next = node + 1;
        node++;
    }
    node[-1].next = NULL;
}

// Returns a record's casters to the free list.
// PON_TEST: args=ptr,ptr ret=void poke=0x40100310:{0|0x40200100} poke=0x4020010C:{0|0x40300100}
// PON_TEST: poke=0x4030010C:0
PON_FUNC(0x000A6060) void Shadow_ReleaseCasters(ShadowHeader* header, ShadowRecord* record) {
    ShadowNode* last = record->casters;
    if (last != NULL) {
        while (last->next != NULL)
            last = last->next;
        if (last != NULL)
            last->next = header->freeList;
    }
    if (record->casters != NULL)
        header->freeList = record->casters;
    record->casters = NULL;
    record->casterCount = 0;
}

// Takes a node from the free list and inserts it after the casters nearer
// than `depth` (a NaN depth goes first).
// PON_TEST: args=ptr,ptr,{0x3F800000|0x40400000|0x41200000|0x7FC00000},int,ptr ret=void
// PON_TEST: poke=0x40000B40:0x40500100 poke=0x4050010C:{0|0x40600100}
// PON_TEST: poke=0x40100310:{0|0x40200100} poke=0x40200100:{0x40000000|0x41200000} poke=0x4020010C:{0|0x40300100}
// PON_TEST: poke=0x40300100:{0x40800000|0x41A00000} poke=0x4030010C:0
PON_FUNC(0x000A60A9) void Shadow_AddCaster(ShadowHeader* header, ShadowRecord* record, f32 depth, s32 kind, void* object) {
    ShadowNode* node = header->freeList;
    header->freeList = node->next;
    node->kind = kind;
    node->depth = depth;
    node->object = object;
    ShadowNode* prev = NULL;
    for (ShadowNode* cur = record->casters; cur != NULL; cur = cur->next) {
        if (!(depth > cur->depth))
            break;
        prev = cur;
    }
    if (prev == NULL) {
        node->next = record->casters;
        record->casters = node;
    } else {
        node->next = prev->next;
        prev->next = node;
    }
    record->casterCount++;
}

// ---- shadow casters and lights ----------------------------------------------------------------------
bool Planes_ContainSphere(const Plane* planes, const Vec4* sphere, s32 count, bool inside);    // SXCamera.cpp
PON_REF(0x0004C4B8, &Planes_ContainSphere);
void Viewport_BuildProjection(Mat4* out, f32 width, f32 height, f32 focal, f32 farZ, f32 aspect);
PON_REF(0x0004BBE2, &Viewport_BuildProjection);
void __thiscall Plane_Clear(Plane* plane);
PON_REF(0x0004C4A1, &Plane_Clear);
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// Signed distance of a sphere's centre to the first of the planes (x87, unrounded).
x87 Render_PlaneDistance_00023EAD(const Vec4* sphere, const Plane* plane);
PON_REF(0x00023EAD, &Render_PlaneDistance_00023EAD);
void __thiscall Colour_Clamp(Vec4* colour, f32 max);                                            // SX2Game.cpp
PON_REF(0x0003F9F6, &Colour_Clamp);

struct DebugSettingsRender {
    u8 m_000[0x154];
    s32 shadows;            // 0x154: dynamic shadows on
    u8 m_158[0x1BC - 0x158];
    s32 m_1BC;              // 0x1BC: wait for 3.3 frame times (slow motion test)
    u8 m_1C0[0x2A0 - 0x1C0];
    s32 m_2A0;              // 0x2A0: other actors than the player cast shadows
    u8 m_2A4[0x338 - 0x2A4];
    s32 m_338;              // 0x338: Render_ClearViewFade clears the viewport fades
};
extern DebugSettingsRender* g_renderDebug_002EF594;
PON_REF(0x002EF594, &g_renderDebug_002EF594);
// Platform flag word; bit 0 freezes the game (pause).
extern u32 g_renderPlatformFlags_002EED30;
PON_REF(0x002EED30, &g_renderPlatformFlags_002EED30);

// An actor as far as the shadow code uses it (SX2Actor.cpp).
class RenderActor {
public:
    u8 IsPlayer_000AF083();
    u8 m_000[0x80];
    RenderActor* next;      // 0x080
    u8 m_084[0x89 - 0x84];
    u8 m_089;               // 0x089: 0x10 casts a shadow
    u8 m_08A;               // 0x08A: 4 visible
    u8 m_08B;
    u32 m_08C;              // 0x08C: 8 set when it casts a shadow; 0x40 no sector ambient
    u8 m_090[4];
    s32 m_094;              // 0x094: -1 not placed
    u8 m_098[0xCC - 0x98];
    Vec3 position;          // 0x0CC
    u8 m_0D8[0x120 - 0xD8];
    Vec4 bounds;            // 0x120: bounding sphere
    u8 m_130[0x144 - 0x130];
    u8* m_144;              // 0x144: bit 0 of its first byte: drawn
    u8 m_148[0x1A0 - 0x148];
    struct RenderSector* zone;  // 0x1A0
    u8 m_1A4[0x3BC - 0x1A4];
    u16 shadowMask;         // 0x3BC: bits of the shadow lights that see it
    u8 m_3BE[0x4C9 - 0x3BE];
    u8 m_4C9;               // 0x4C9: 0x40 hidden
};
PON_REF(0x000AF083, &RenderActor::IsPlayer_000AF083);
PON_OFFSET(RenderActor, bounds, 0x120);
PON_OFFSET(RenderActor, shadowMask, 0x3BC);

// A background object as far as the shadow code uses it.
struct RenderBgObject {
    u8 m_00[0x40];
    Vec4 bounds;            // 0x40
    u32 flags;              // 0x50: 0x1000000 casts a shadow, 0x80 not, 0x800000 grows the bounds
    u8 m_54[0x74 - 0x54];
    u8 shadowMask;          // 0x74
};
PON_OFFSET(RenderBgObject, flags, 0x50);

// A sector (zone) as far as the lighting code uses it.
struct RenderSector {
    u8 m_00;
    u8 flags1;              // 0x01: 0x40 has an ambient colour
    u8 m_02[0xD0 - 0x02];
    u32 ambient;            // 0x0D0
    u8 m_D4[0xE0 - 0xD4];
    u32 actorAmbient;       // 0x0E0
};

// Adds the shadow-casting actors of `zone` inside the light's frustum to the
// record and grows the casters' bounding sphere. Returns the number added.
// PON_FIXTURE actor: poke=0x4000024C:{0|0x40500100} poke=0x40500180:{0|0x40600100} poke=0x40600180:0
// PON_FIXTURE actor: poke=0x405005C9:{0|0|0x40} poke=0x40500194:{0|-1|0|0} poke=0x405002A0:{7|7|7|3}
// PON_FIXTURE actor: poke=0x40500189:{0|0x10} poke=0x4050018A:{4|4|4|0} poke=0x40500244:0x40700100 poke=0x40700100:{1|1|1|0}
// PON_FIXTURE actor: poke=0x40500220:float poke=0x40500224:float poke=0x40500228:float poke=0x4050022C:{0x40000000|0x40000000|0x41200000}
// PON_FIXTURE actor: poke=0x406005C9:0 poke=0x40600194:0 poke=0x406002A0:7 poke=0x40600189:{0|0x10}
// PON_FIXTURE actor: poke=0x4060018A:4 poke=0x40600244:0x40700100 poke=0x40600220:float poke=0x40600224:float
// PON_FIXTURE actor: poke=0x40600228:float poke=0x4060022C:{0x3F800000|0x42C80000}
// PON_FIXTURE actor: poke=0x002EF594:0x40800000 poke=0x408002A0:{0|1} poke=0x40400204:{0|1}
// PON_FIXTURE actor: stub=0x000AF083:{0|1|0x100} stub=0x0004C4B8:{0|1|1} stub=0x00023EAD:f{2.5|-1|0.1}
// PON_FIXTURE actor: stub=0x00113E41:f{3.3|100|0.5|3.0000001|3.0000001} poke=0x40A0010C:{0|0x40A00000|0x40A00000|0x40A00000}
// PON_TEST: args=ptr,{0|7|7|7},ptr,ptr,ptr,{1|2|0x10008},0x40A00100 ret=int use=actor shallow=0x000A60A9 seeds=256
// PON_TEST: poke=0x40200B40:0x40900100 poke=0x4090010C:0x40900200 poke=0x4090020C:0x40900300 poke=0x40300310:0
PON_FUNC(0x000A6118) s32 Shadow_AddActors(RenderLightOwner* owner, s32 zone, ShadowHeader* header, ShadowRecord* record,
                                          RtLight* light, u16 mask, Vec4* bounds) {
    s32 count = 0;
    if (zone != 0) {
        for (RenderActor* actor = owner->actors; actor != NULL; actor = actor->next) {
            if (actor->m_4C9 & 0x40)
                continue;
            if (actor->m_094 == -1)
                continue;
            if ((s32)(u32)actor->zone != zone)
                continue;
            if (!(actor->m_08A & 4))
                continue;
            if (!(*actor->m_144 & 1))
                continue;
            if (!actor->IsPlayer_000AF083()) {
                if (g_renderDebug_002EF594->m_2A0 == 0)
                    continue;
                if (!(actor->m_089 & 0x10) && light->alwaysShadow == 0)
                    continue;
            }
            Vec4* sphere = &actor->bounds;
            if (!Planes_ContainSphere(light->planes, sphere, 6, false))
                continue;
            x87 depth = Render_PlaneDistance_00023EAD(sphere, light->planes) + (x87)actor->bounds.w;
            actor->m_08C |= 8;
            actor->shadowMask |= mask;
            Shadow_AddCaster(header, record, (f32)depth, 1, actor);
            if (bounds->w == 0.0f) {
                bounds->Copy_00038C0C(sphere);
            } else {
                Vec3 dir;
                x87 len = Vec3_DirLength((const Vec3*)bounds, (const Vec3*)sphere, &dir);
                f32 lenf = (f32)len;
                if (len + (x87)actor->bounds.w > (x87)bounds->w) {
                    Vec3_MulAdd((Vec3*)bounds, (const Vec3*)bounds, &dir,
                                (actor->bounds.w + bounds->w + lenf) * 0.5f - bounds->w);
                    bounds->w = (actor->bounds.w + bounds->w + lenf) * 0.5f;
                }
            }
            count++;
        }
    }
    return count;
}

// Hands the (up to four) chosen lights to the records in order and clears the
// rest; the chosen slots are cleared.
// PON_TEST: args=ptr,ptr ret=void poke=0x40100100:{0|0x4C000000} poke=0x40100104:{0|0x4C100000}
// PON_TEST: poke=0x40100108:{0|0x4C200000} poke=0x4010010C:{0|0x4C300000}
PON_FUNC(0x000A62C9) void Shadow_AssignLights(ShadowHeader* header, RtLight** lights) {
    s32 used = 0;
    ShadowRecord* record = header->records;
    for (s32 i = 0; i < 4; i++) {
        if (lights[i] != NULL) {
            record->frames = 0;
            record->light = lights[i];
            lights[i] = NULL;
            used++;
            record++;
        }
    }
    for (s32 i = used; i < 4; i++)
        header->records[i].light = NULL;
}

// The light's shadow view: projection, inverse look-at from its position to
// its target (up = y) and their product.
// PON_TEST: args=ptr,{0x100|64},{0x100|0},float ret=void
PON_FUNC(0x000A6320) void Shadow_SetupLightView(RtLight* light, s32 width, s32 height, f32 focal) {
    Viewport_BuildProjection(&light->proj, (f32)width, (f32)height, focal, light->range, 1.0f);
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    light->view.LookAt(&light->position, &light->target, &up);
    light->view.Invert();
    Mat4_Multiply(&light->view, &light->proj, &light->viewProj);
}

// The compiler-generated copy: plain members word by word, the matrices with
// Mat4::operator=.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000A63B1) RtLight& RtLight::operator=(const RtLight& other) {
    memcpy(this, &other, 0x38);
    proj = other.proj;
    view = other.view;
    viewProj = other.viewProj;
    memcpy(&direction, &other.direction, 0x1DC - 0xF8);
    return *this;
}

// Ages the lights (unless paused) and runs their modifiers; an expired light
// is freed unless it has flag 0x8000 (it gets 0x10000 and stays; the next
// removal then unlinks it with its successor, original behaviour).
// PON_TEST: args=ptr ret=void poke=0x002EFB0C:0x0004696D poke=0x002EED30:{0|1|0|0} shallow=0x000A5E1C
// PON_TEST: poke=0x400002AC:{0|0x40100100} poke=0x401002C8:{0|0x40200100} poke=0x402002C8:{0|0x40300100}
// PON_TEST: poke=0x403002C8:0 poke=0x401002C0:{0|1|2|-1} poke=0x402002C0:{0|1|5} poke=0x403002C0:{0|1|-1}
// PON_TEST: poke=0x40100100:{0|0x8000} poke=0x40200100:{0|0x8000} poke=0x4010020C:{0|1} poke=0x4020020C:{0|2}
// PON_TEST: poke=0x400002B4:0
PON_FUNC(0x000A656A) void RtLights_Update(RenderLightOwner* owner) {
    RtLight* prev = NULL;
    RtLight* light = owner->lights;
    while (light != NULL) {
        RtLight* next = light->next;
        if (light->life > 0 && !(g_renderPlatformFlags_002EED30 & 1)) {
            light->life--;
            if (light->modCount > 0)
                RtLightMods_Update(owner, light);
        }
        if (light->life == 0) {
            if (light->flags & 0x8000) {
                light->flags |= 0x10000;
            } else {
                if (prev != NULL)
                    prev->next = next;
                else
                    owner->lights = next;
                owner->lightCount--;
                owner->flags |= 1;
                g_pfnFree(light);
            }
        } else {
            prev = light;
        }
        light = next;
    }
}

// A light slot of SX2Light_Gather (SX2Actor.cpp, 0x40 bytes).
struct RenderLightSlot {
    u32 type;
    u8 m_04[0x10 - 0x04];
    Vec3 pos;               // 0x10
    Vec3 dir;               // 0x1C
    Vec4 colour;            // 0x28
    RtLight* light;         // 0x38
    u32 m_3C;
};
PON_SIZE(RenderLightSlot, 0x40);
s32 Render_LightGather_000AD412(RenderSector* sector, const Vec3* pos, f32 radius, RenderLightSlot* slots, s32 maxLights,
                                u32 mask, const u8* ambient, u8 noColour, u8 noDirectional, u8 allSectors);
PON_REF(0x000AD412, &Render_LightGather_000AD412);

// The lit colour of a point with normal `normal`: the sector's (or the actor's
// sector's) ambient plus up to three lights by their angle, clamped to 255.
// The dynamic lights are hidden from the gather (light count 0) meanwhile.
// PON_TEST: args={0|0x40000100|0x40000100},ptr,ptr,float,ptr,{0|0x40500100} ret=void poke=0x40000101:{0|0x40}
// PON_TEST: poke=0x400001D0:0x10203040 poke=0x4050018C:{0|0x40} poke=0x405002A0:0x40600100 poke=0x406001E0:0x50607080
// PON_TEST: poke=0x002EEC54:0x40700100 poke=0x407002A8:{0|3} stub=0x000AD412:{0|1|2|3|4} execute=0x00113E24
// PON_TEST: out=0x000AD412:3@0x28:float out=0x000AD412:3@0x2C:float out=0x000AD412:3@0x30:float
// PON_TEST: out=0x000AD412:3@0x34:float out=0x000AD412:3@0x5C:float out=0x000AD412:3@0x60:float
// PON_TEST: out=0x000AD412:3@0x64:float out=0x000AD412:3@0x68:float out=0x000AD412:3@0x6C:float
// PON_TEST: out=0x000AD412:3@0x70:float out=0x000AD412:3@0x9C:float out=0x000AD412:3@0xA0:float
// PON_TEST: out=0x000AD412:3@0xA4:float out=0x000AD412:3@0xA8:float out=0x000AD412:3@0xAC:float
// PON_TEST: out=0x000AD412:3@0xB0:float out=0x000AD412:3@0xDC:float out=0x000AD412:3@0xE8:float
// PON_TEST: deref=0x000AD412:6:4 deref=0x0003F9F6:ecx:16
PON_FUNC(0x000A6601) void Light_ColourAt(RenderSector* sector, const Vec3* pos, const Vec3* normal, f32 radius, u8* out,
                                         RenderActor* actor) {
    RenderLightSlot slots[8];
    u8 ambient[4];
    ambient[0] = 8;
    ambient[1] = 8;
    ambient[2] = 8;
    ambient[3] = 0xFF;
    for (s32 i = 0; i < 8; i++) {
        slots[i].colour.x = 0.0f;
        slots[i].colour.y = 0.0f;
        slots[i].colour.z = 0.0f;
        slots[i].colour.w = 0.0f;
    }
    if (sector != NULL && (sector->flags1 & 0x40)) {
        *(u32*)ambient = sector->ambient;
        if (actor != NULL && !(actor->m_08C & 0x40))
            *(u32*)ambient = actor->zone->actorAmbient;
    }
    s32 saved = g_renderGamePointers_002EEC54->lightCount;
    g_renderGamePointers_002EEC54->lightCount = 0;
    s32 n = Render_LightGather_000AD412(sector, pos, radius, slots, 4, 0x20, ambient, 0, 0, 0);
    g_renderGamePointers_002EEC54->lightCount = saved;
    Vec4 sum = slots[0].colour;
    for (s32 i = 1; i < n; i++) {
        x87 nd = -Vec3_Dot(normal, &slots[i].dir);
        f32 w = 0.0f;
        if (!((x87)0.0f > nd))
            w = (f32)nd;
        if (w > 1.0f)
            w = 1.0f;
        sum.x = w * slots[i].colour.x + sum.x;
        sum.y = slots[i].colour.y * w + sum.y;
        sum.z = slots[i].colour.z * w + sum.z;
    }
    Colour_Clamp(&sum, 255.0f);
    out[0] = (u8)(s32)sum.x;
    out[1] = (u8)(s32)sum.y;
    out[2] = (u8)(s32)sum.z;
    out[3] = 0xFF;
}

// Adds the shadow-casting background objects inside the light's frustum; those
// with flag 0x800000 grow the bounding sphere (radius x 0.75 for the first,
// then by 0.375 instead of 0.5). `zone` is not used. Returns 0.
// PON_FIXTURE bg: poke=0x400007BC:{0|1|2|3} poke=0x400007C0:0x40500100 poke=0x400007C4:0x40600100 poke=0x400007C8:0x40500100
// PON_FIXTURE bg: poke=0x40500150:{0x01800000|0x01000000|0x01800080|0x00800000} poke=0x40600150:{0x01800000|0x01000000}
// PON_FIXTURE bg: poke=0x40500140:float poke=0x40500144:float poke=0x40500148:float poke=0x4050014C:{0x40000000|0x41200000}
// PON_FIXTURE bg: poke=0x40600140:float poke=0x40600144:float poke=0x40600148:float poke=0x4060014C:{0x3F800000|0x42C80000}
// PON_FIXTURE bg: stub=0x0004C4B8:{0|1|1} stub=0x00023EAD:f{2.5|-1|0.1} stub=0x00113E41:f{1|3.3|100|0.5|3.0000001}
// PON_FIXTURE bg: poke=0x4070010C:{0|0|0x40A00000}
// PON_TEST: args=ptr,int,ptr,ptr,ptr,{1|2|0x108},{0|0x80000000|0x200},0x40700100 ret=int use=bg shallow=0x000A60A9
// PON_TEST: poke=0x40200B40:0x40900100 poke=0x4090010C:0x40900200 poke=0x4090020C:0x40900300 poke=0x40300310:0
PON_FUNC(0x000A677C) s32 Shadow_AddBgObjects(RenderLightOwner* owner, s32 zone, ShadowHeader* header, ShadowRecord* record,
                                             RtLight* light, u8 mask, u32 flags, Vec4* bounds) {
    for (u32 i = 0; i < owner->bgObjectCount; i++) {
        RenderBgObject* obj = owner->bgObjects[i];
        if (!(obj->flags & 0x1000000))
            continue;
        if ((s8)obj->flags < 0)
            continue;
        Vec4* sphere = &obj->bounds;
        const Plane* planes = light->planes;
        if (!Planes_ContainSphere(planes, sphere, 6, false))
            continue;
        x87 depth = Render_PlaneDistance_00023EAD(sphere, planes) + (x87)obj->bounds.w;
        obj->flags |= flags;
        obj->shadowMask |= mask;
        Shadow_AddCaster(header, record, (f32)depth, 2, obj);
        if (!(((u8*)&obj->flags)[2] & 0x80))
            continue;
        f32 w;
        if (bounds->w == 0.0f) {
            bounds->Copy_00038C0C(sphere);
            w = bounds->w * 0.75f;
        } else {
            Vec3 dir;
            x87 len = Vec3_DirLength((const Vec3*)bounds, (const Vec3*)sphere, &dir);
            f32 lenf = (f32)len;
            if (!(len + (x87)obj->bounds.w > (x87)bounds->w))
                continue;
            Vec3_MulAdd((Vec3*)bounds, (const Vec3*)bounds, &dir, (obj->bounds.w + bounds->w + lenf) * 0.5f - bounds->w);
            w = (obj->bounds.w + bounds->w + lenf) * 0.375f;
        }
        bounds->w = w;
    }
    return 0;
}

// The viewport constructor: the world and camera-space planes are cleared
// inline, the screen-safe planes through the vector constructor.
// PON_TEST: conv=thiscall args= ret=ptr
PON_FUNC(0x000A68D0) RenderViewport::RenderViewport() {
    for (s32 i = 0; i < 6; i++) {
        worldPlanes[i].n.x = 0.0f;
        worldPlanes[i].n.y = 0.0f;
        worldPlanes[i].n.z = 0.0f;
        worldPlanes[i].d = 0.0f;
    }
    for (s32 i = 0; i < 6; i++) {
        localPlanes[i].n.x = 0.0f;
        localPlanes[i].n.y = 0.0f;
        localPlanes[i].n.z = 0.0f;
        localPlanes[i].d = 0.0f;
    }
    VectorConstructorIterator_00011087(safePlanes, 0x10, 6, (void*)&Plane_Clear);
}

void Render_DebugPrintf_00156F2E(const char* format, ...);
PON_REF(0x00156F2E, &Render_DebugPrintf_00156F2E);
// The CRT atan through its one-jump thunk (0x001FA81C -> 0x001FA836); result in ST0.
x87 Render_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Render_atan_001FA81C);
extern RenderViewport* g_renderViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_renderViewport_002EEC5C);

// Picks this frame's shadow lights: the four nearest shadow lights around a
// point 300 units behind the camera (spot lights with flag 0x10, without
// 0x1000), at most the header's maximum. Each record copies its light, fades
// its strength by the player's position in the cone and range, collects the
// casters (background objects, then actors) and, when there are actors, aims
// the light at their bounding sphere and narrows its cone to fit.
// PON_FIXTURE sel: poke=0x002EF594:0x40800000 poke=0x40800254:{0|1|1|1|1} poke=0x40000244:{0x42000000|0x42000000|0x42000000|0}
// PON_FIXTURE sel: poke=0x400002B8:0x41000000 poke=0x41000004:{4|4|1|0} poke=0x41000008:{0|2}
// PON_FIXTURE sel: poke=0x002EEC5C:0x43000000 poke=0x43000240:float poke=0x43000250:float poke=0x43000260:float
// PON_FIXTURE sel: poke=0x4300027C:float poke=0x43000280:float poke=0x43000284:float poke=0x430002E8:0x43100000
// PON_FIXTURE sel: poke=0x420000CC:float poke=0x420000D0:float poke=0x420000D4:float poke=0x420001A0:{7|0}
// PON_FIXTURE sel: out=0x000AD412:3@0x138:{0|0x44000000|0x44000000} out=0x000AD412:3@0x178:{0|0x44100000}
// PON_FIXTURE sel: out=0x000AD412:3@0x1B8:{0|0x44000000|0x44200000} out=0x000AD412:3@0x1F8:{0|0x44300000}
// PON_FIXTURE sel: poke=0x44000000:{0x14|0x15|0x1014|0x10} poke=0x44100000:{0x14|0x34} poke=0x44200000:{0x14|4}
// PON_FIXTURE sel: poke=0x44300000:{0x14|0x114}
// PON_FIXTURE lt0: poke=0x44000008:float poke=0x4400000C:float poke=0x44000010:float poke=0x44000020:{0x3F800000|0x42C80000}
// PON_FIXTURE lt0: poke=0x44000024:{0x447A0000|0x43480000} poke=0x44000030:{0x3F800000|0x3F666666} poke=0x44000034:{0x3F000000|0x3F666666}
// PON_FIXTURE lt0: poke=0x440000F8:float poke=0x440000FC:float poke=0x44000100:float poke=0x44000104:{0|0|1}
// PON_FIXTURE lt1: poke=0x44100008:float poke=0x4410000C:float poke=0x44100010:float poke=0x44100020:0x3F800000
// PON_FIXTURE lt1: poke=0x44100024:{0x447A0000|0x41200000} poke=0x44100030:0x3F800000 poke=0x44100034:{0x3F000000|0x3F7FFFFF}
// PON_FIXTURE lt1: poke=0x441000F8:0x3F800000 poke=0x441000FC:0 poke=0x44100100:0 poke=0x44100104:0
// PON_FIXTURE lt2: poke=0x44200008:0 poke=0x4420000C:0 poke=0x44200010:0 poke=0x44200020:0x3F800000
// PON_FIXTURE lt2: poke=0x44200024:0x447A0000 poke=0x44200030:0x3F800000 poke=0x44200034:0x3F000000
// PON_FIXTURE lt2: poke=0x442000F8:0 poke=0x442000FC:0 poke=0x44200100:0x3F800000 poke=0x44200104:{0|1}
// PON_FIXTURE lt3: poke=0x44300008:float poke=0x4430000C:float poke=0x44300010:float poke=0x44300020:0x3F800000
// PON_FIXTURE lt3: poke=0x44300024:0x447A0000 poke=0x44300030:0x3F800000 poke=0x44300034:0x3F000000
// PON_FIXTURE lt3: poke=0x443000F8:0 poke=0x443000FC:0x3F800000 poke=0x44300100:0 poke=0x44300104:0
// PON_FIXTURE rec: poke=0x410001E8:float poke=0x410003FC:float poke=0x41000610:float poke=0x41000824:float
// PON_TEST: args=ptr ret=void seeds=512 use=sel,lt0,lt1,lt2,lt3,rec
// PON_TEST: shallow=0x000A62C9,0x000A63B1 stub=0x000A6118:{0|1|2} execute=0x001137F5,0x00113E24,0x00113E41
// PON_TEST: execute=0x001F9FF4,0x001FA81C,0x001FA836,0x001FD319 out=0x000A677C:7@0xC:float out=0x000A677C:7@0:float
// PON_TEST: out=0x000A677C:7@4:float out=0x000A677C:7@8:float
PON_FUNC(0x000A6A1B) void Shadow_SelectLights(RenderLightOwner* owner) {
    RenderLightSlot slots[8];
    Vec3 eye;
    RtLight* chosen[4];
    ShadowHeader* header = owner->shadows;
    if (g_renderDebug_002EF594->shadows == 0 || owner->playerActor == NULL)
        return;
    for (s32 i = 0; i < 8; i++) {
        slots[i].colour.x = 0.0f;
        slots[i].colour.y = 0.0f;
        slots[i].colour.z = 0.0f;
        slots[i].colour.w = 0.0f;
    }
    RenderViewport* vp = g_renderViewport_002EEC5C;
    eye.x = vp->camera.position.x - vp->camera.matrix.m[2] * 300.0f;
    eye.y = vp->camera.position.y - vp->camera.matrix.m[6] * 300.0f;
    eye.z = vp->camera.position.z - vp->camera.matrix.m[10] * 300.0f;
    Render_LightGather_000AD412((RenderSector*)vp->startSector, &eye, 1000.0f, slots, 4, 0x10, NULL, 0, 1, 1);
    s32 count = 0;
    for (s32 i = 0; i < 4; i++) {
        RtLight* light = slots[4 + i].light;
        chosen[i] = NULL;
        if (light != NULL && (light->flags & 0x10) && (light->flags & 4) && !(light->flags & 0x1000)) {
            chosen[count] = light;
            count++;
        }
    }
    Render_DebugPrintf_00156F2E("NrShadowLights: %d\n", count);
    if (count > header->maxLights)
        count = header->maxLights;
    if (count == 0 && header->activeLights == 0) {
        header->activeLights = 0;
        for (s32 i = 0; i < 4; i++)
            header->records[i].frames++;
        return;
    }
    Shadow_AssignLights(header, chosen);
    header->activeLights = 0;
    for (s32 i = 0; i < 4; i++) {
        ShadowRecord* r = &header->records[i];
        if (r->light == NULL)
            continue;
        r->lightCopy = *r->light;
        r->frames++;
        header->activeLights++;
        RenderActor* player = owner->playerActor;
        Vec3 toPlayer;
        toPlayer.x = player->position.x - r->lightCopy.position.x;
        toPlayer.y = player->position.y - r->lightCopy.position.y;
        toPlayer.z = player->position.z - r->lightCopy.position.z;
        f32 dist = Vec3_Normalize(&toPlayer);
        f32 dot = (f32)Vec3_Dot(&toPlayer, &r->lightCopy.direction);
        f32 t = (r->lightCopy.cosInner - dot) / (r->lightCopy.cosInner - r->lightCopy.cosCone);
        if (0.0f > t)
            t = 0.0f;
        else if (t > 1.0f)
            t = 1.0f;
        f32 fade = 1.0f - t;
        if (dist > r->lightCopy.innerRange) {
            if (dist > r->lightCopy.range)
                fade = 0.0f;
            else
                fade = (1.0f - (dist - r->lightCopy.innerRange) / (r->lightCopy.range - r->lightCopy.innerRange)) * fade;
        }
        r->fade = (fade - r->fade) * 0.536f + r->fade * 0.67f;
        if (r->light->alwaysShadow != 0)
            r->fade = 1.0f;
        Shadow_ReleaseCasters(header, r);
        u32 bit = 1 << i;
        r->bounds.w = 0.0f;
        Shadow_AddBgObjects(owner, (s32)(u32)owner->playerActor->zone, header, r, r->light, (u8)bit, 0x80000000,
                            &r->bounds);
        if (Shadow_AddActors(owner, (s32)(u32)owner->playerActor->zone, header, r, r->light, (u16)bit, &r->bounds) == 0)
            continue;
        r->width = 0x100;
        r->height = 0x100;
        f32 len = (f32)Vec3_DirLength(&r->lightCopy.position, (const Vec3*)&r->bounds, &r->lightCopy.direction);
        f32 ratio = len / r->bounds.w;
        r->lightCopy.target.x = r->bounds.x;
        r->lightCopy.target.y = r->bounds.y;
        r->lightCopy.target.z = r->bounds.z;
        f32 focal = (f32)r->height * ratio * 0.5f;
        if (r->lightCopy.alwaysShadow == 0)
            Shadow_SetupLightView(&r->lightCopy, r->width, r->height, focal);
        r->lightCopy.cosCone = (f32)cos((double)Render_atan_001FA81C((double)(1.0 / (double)ratio)));
    }
}

// ---- render callbacks of the platform interface ----------------------------------------------------
#include "Matrix/Shared/General/SXCamera.h"

PON_REF(0x002EF240, &g_renderCallbacks);
PON_REF(0x002EF3E8, &g_renderCallbacksBase);

// Rejects a screen triangle wholly off one side of the viewport, in front of
// z = 1 or degenerate (all on one pixel column or row), else clips it against
// the frustum. Returns the triangles of the clipped fan (vertices - 2).
// PON_FIXTURE tri: poke=0x002EEC5C:0x43000000 poke=0x43000048:{640|0} poke=0x4300004C:{480|0}
// PON_FIXTURE tri: poke=0x4000012C:{0xC0000000|0x41200000|0x44800000|0x7FC00000|0x41200000} poke=0x40000130:{0xC0000000|0x41A00000|0x44800000|0x41A00000}
// PON_FIXTURE tri: poke=0x4010012C:{0xC0000000|0x41200000|0x44800000|0x41300000} poke=0x40100130:{0xC0000000|0x41A00000|0x44800000|0x41B00000}
// PON_FIXTURE tri: poke=0x4020012C:{0xC0000000|0x41200000|0x44800000|0x41400000} poke=0x40200130:{0xC0000000|0x41A00000|0x44800000|0x41C00000}
// PON_FIXTURE tri: poke=0x40000108:{0|0x40000000|0x40000000} poke=0x40100108:{0|0x40000000} poke=0x40200108:{0|0x40000000}
// PON_FIXTURE tri: stub=0x0004B73E:{0|0x4C000000|0x4C000000} poke=0x4C00005C:{0|0x4C100000} poke=0x4C10005C:{0|0x4C200000}
// PON_FIXTURE tri: poke=0x4C20005C:{0|0x4C300000} poke=0x4C30005C:0
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=256 use=tri
PON_FUNC(0x000A6DC8) s32 Render_ClipTriangle(ScreenVertex* a, ScreenVertex* b, ScreenVertex* c) {
    if (0.0f > a->sx && 0.0f > b->sx && 0.0f > c->sx)
        return 0;
    if (0.0f > a->sy && 0.0f > b->sy && 0.0f > c->sy)
        return 0;
    RenderViewport* vp = g_renderViewport_002EEC5C;
    f32 w = (f32)vp->width;
    if (a->sx >= w && b->sx >= w && c->sx >= w)
        return 0;
    f32 h = (f32)vp->height;
    if (a->sy >= h && b->sy >= h && c->sy >= h)
        return 0;
    if (1.0f > a->pos.z && 1.0f > b->pos.z && 1.0f > c->pos.z)
        return 0;
    if ((s32)a->sx == (s32)b->sx && (s32)a->sx == (s32)c->sx)
        return 0;
    if ((s32)a->sy == (s32)b->sy && (s32)a->sy == (s32)c->sy)
        return 0;
    ClipVertex* poly = Clip_Triangle((SXViewport*)vp, a, b, c);
    if (poly == NULL)
        return 0;
    s32 count = 0;
    ClipVertex* prev = NULL;
    for (ClipVertex* v = poly->next; v != NULL; v = v->next) {
        if (prev != NULL)
            count++;
        prev = v;
    }
    return count;
}

// Slot 0x8C: forwards to slot 0x80 (tail jump).
// PON_TEST: args=int ret=int poke=0x002EF2C0:{0x000187A3}
PON_FUNC(0x000A6EC7) s32 Render_Forward080(s32 a) {
    return g_renderCallbacks.fn080(a);
}

// Slot 0x90: forwards to slot 0x7C (tail jump).
// PON_TEST: args=int ret=int poke=0x002EF2BC:{0x000187A3}
PON_FUNC(0x000A6ECD) s32 Render_Forward07C(s32 a) {
    return g_renderCallbacks.fn07C(a);
}

// A quad as the triangles (a, b, c) and (a, c, d) through the clip slot.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int poke=0x002EF2B8:0x000A6DC8 stub=0x000A6DC8:{0|1|2|5}
PON_FUNC(0x000A6ED3) s32 Render_ClipQuad(void* a, void* b, void* c, void* d) {
    s32 n = g_renderCallbacks.clipTriangle(a, b, c);
    return g_renderCallbacks.clipTriangle(a, c, d) + n;
}

// Files an object into the current viewport's depth buckets: depth -1 is a
// shadow receiver (bucket 0), -2 drawn first (bucket 1); otherwise bucket
// depth x 0.1 clamped to 2..1999, or 1990 + the object's fixed sort order.
// PON_TEST: args=ptr,{0xBF800000|0xC0000000|0x41200000|0x3F800000|0x47000000|0x7FC00000|0x45000000} ret=void seeds=128
// PON_TEST: poke=0x002EEC5C:0x43000000 poke=0x430002D8:0x44000000 poke=0x430002DC:{0x44000000|0x4400BB74|0x4400BB80|0x4400BB8C}
// PON_TEST: poke=0x430002E0:0x45000000 poke=0x4000016C:0x40100100 poke=0x40100138:{0|0|5|0xFFFFF000|0x7FFFFFF0}
PON_FUNC(0x000A6EFF) void Render_AddSorted(void* object, f32 depth) {
    RenderViewport* vp = g_renderViewport_002EEC5C;
    RenderSortNode* node = vp->sortCursor;
    RenderSortNode** buckets = vp->sortBuckets;
    if ((u8*)node >= (u8*)vp->sortPool + 0xBB80)
        return;
    f32 key;
    if (depth == -1.0f) {
        key = 0.0f;
        node->type = 2;
    } else if (depth == -2.0f) {
        key = 1.0f;
        node->type = 3;
    } else {
        node->type = 1;
        s32 order = *(s32*)(*(u8**)((u8*)object + 0x6C) + 0x38);
        if (order != 0) {
            key = (f32)(u32)(order + 0x7C6);
        } else {
            key = depth * 0.1f;
            if (2.0f > key)
                key = 2.0f;
            if (key > 1999.0f)
                key = 1999.0f;
        }
    }
    RenderSortNode** bucket = &buckets[(s32)key];
    node->next = *bucket;
    *bucket = node;
    node->object = object;
    g_renderViewport_002EEC5C->sortCursor = node + 1;
}

// Draws the filed objects: bucket 1 (type 3), buckets 1999..1 (type 1, back
// to front) between the shadow-state and pass callbacks, then the shadow
// receivers of bucket 0 (their shadow marks cleared). The begin/end callbacks
// bracket the first drawn object.
// PON_FIXTURE flush: poke=0x002EEC54:0x40500100 poke=0x4050023C:{0x40600100|0x40600100|0}
// PON_FIXTURE flush: poke=0x400003E0:0x00480000 poke=0x00480000:{0|0x42000000} poke=0x42000000:{2|2|1} poke=0x42000004:0x43000000
// PON_FIXTURE flush: poke=0x42000008:{0|0x42000010} poke=0x42000010:2 poke=0x42000014:0x43100000 poke=0x42000018:0
// PON_FIXTURE flush: poke=0x00480004:{0|0x42000020} poke=0x42000020:{3|3|1} poke=0x42000024:0x43200000 poke=0x42000028:{0|0x42000030}
// PON_FIXTURE flush: poke=0x42000030:{1|3} poke=0x42000034:0x43300000 poke=0x42000038:0
// PON_FIXTURE flush: poke=0x00481F3C:{0|0x42000040} poke=0x42000040:{1|1|2} poke=0x42000044:0x43400000 poke=0x42000048:0
// PON_FIXTURE flush: poke=0x00480010:{0|0x42000050} poke=0x42000050:1 poke=0x42000054:0x43500000 poke=0x42000058:0
// PON_FIXTURE flush: poke=0x43000050:{0xC0000000|0x81000000} poke=0x43000074:{0|0xFF} poke=0x43100050:0x80000000
// PON_FIXTURE flush: poke=0x002EF35C:{0|0x000187A3} poke=0x002EF2E8:{0|0x000187A3|0x000187A3} poke=0x002EF2EC:{0|0x000187A3|0x000187A3}
// PON_FIXTURE flush: poke=0x002EF2F0:{0|0x000187A3|0x000187A3} poke=0x002EF2F4:{0|0x000187A3} poke=0x002EF2F8:{0|0x000187A3}
// PON_TEST: args=0x40000100 ret=void seeds=128 use=flush
PON_FUNC(0x000A6FDE) void Render_FlushSorted(RenderViewport* vp) {
    void* lib = *(void**)((u8*)g_renderGamePointers_002EEC54 + 0x13C);
    u8 first = 1;
    if (lib == NULL)
        return;
    if (g_renderCallbacks.shadowState != NULL)
        g_renderCallbacks.shadowState(1, 1);
    RenderSortNode** bucket = &vp->sortBuckets[1];
    if (*bucket != NULL) {
        RenderSortNode* node = *bucket;
        do {
            if (node->type == 3 && g_renderCallbacks.sortDraw != NULL) {
                void* object = node->object;
                if (first) {
                    first = 0;
                    if (g_renderCallbacks.sortBegin != NULL)
                        g_renderCallbacks.sortBegin(lib, 0);
                }
                g_renderCallbacks.sortDraw(lib, object);
            }
            node = node->next;
        } while (node != NULL);
        *bucket = NULL;
    }
    if (g_renderCallbacks.shadowState != NULL)
        g_renderCallbacks.shadowState(1, 0);
    if (g_renderCallbacks.sortPass != NULL)
        g_renderCallbacks.sortPass(0);
    bucket = &vp->sortBuckets[1999];
    for (s32 n = 1999; n != 0; n--, bucket--) {
        RenderSortNode* node = *bucket;
        if (node == NULL)
            continue;
        do {
            if (node->type == 1 && g_renderCallbacks.sortDraw != NULL) {
                void* object = node->object;
                if (first) {
                    first = 0;
                    if (g_renderCallbacks.sortBegin != NULL)
                        g_renderCallbacks.sortBegin(lib, 0);
                }
                g_renderCallbacks.sortDraw(lib, object);
            }
            node = node->next;
        } while (node != NULL);
        *bucket = NULL;
    }
    if (g_renderCallbacks.sortPass != NULL)
        g_renderCallbacks.sortPass(1);
    RenderSortNode** receivers = vp->sortBuckets;
    s32 count = 0;
    if (*receivers != NULL) {
        RenderSortNode* node = *receivers;
        do {
            if (node->type == 2) {
                RenderBgObject* object = (RenderBgObject*)node->object;
                if (g_renderCallbacks.drawReceiver != NULL)
                    g_renderCallbacks.drawReceiver(lib, object);
                ((u8*)&object->flags)[3] &= 0x7F;
                count++;
                object->shadowMask = 0;
            }
            node = node->next;
        } while (node != NULL);
        *receivers = NULL;
    }
    Render_DebugPrintf_00156F2E("NrShadowReceivers: %d\n", count);
    if (!first && g_renderCallbacks.sortEnd != NULL)
        g_renderCallbacks.sortEnd(lib, 0);
}

// ---- frame timing and viewports --------------------------------------------------------------------
// Platform interface fields (0x002EEC88 + offset); names descriptive.
extern s32 g_renderFixedStep_002EEC9C;      // 1 at 60 Hz
PON_REF(0x002EEC9C, &g_renderFixedStep_002EEC9C);
extern f32 g_renderFrameTime_002EECA4;      // frame time in 1/60 s
PON_REF(0x002EECA4, &g_renderFrameTime_002EECA4);
extern f32 g_renderRefreshRate_002EECA8;
PON_REF(0x002EECA8, &g_renderRefreshRate_002EECA8);
extern f32 g_renderTargetFps_002EECB4;
PON_REF(0x002EECB4, &g_renderTargetFps_002EECB4);
extern f32 g_platform_002EED14;
PON_REF(0x002EED14, &g_platform_002EED14);
extern f32 g_platform_002EED18;
PON_REF(0x002EED18, &g_platform_002EED18);
extern f32 g_platform_002EED1C;
PON_REF(0x002EED1C, &g_platform_002EED1C);
extern s32 g_platform_002EED4C;
PON_REF(0x002EED4C, &g_platform_002EED4C);
extern s32 g_platformArg_002EF238;
PON_REF(0x002EF238, &g_platformArg_002EF238);
extern s32 g_renderViewportCount_002EF23C;
PON_REF(0x002EF23C, &g_renderViewportCount_002EF23C);
extern s32 g_renderWidescreen_002EF5A4;
PON_REF(0x002EF5A4, &g_renderWidescreen_002EF5A4);
extern x87 (*g_pfFrameTime_002EFB14)();
PON_REF(0x002EFB14, &g_pfFrameTime_002EFB14);

bool IsPal50Hz();                           // SX2Game.cpp
PON_REF(0x0003FA81, &IsPal50Hz);
void Render_FrameDone_00156F6F();
PON_REF(0x00156F6F, &Render_FrameDone_00156F6F);

// Waits for the frame at 30 fps or less: until 1.3 frame times passed (3.3
// with debug setting 0x1BC), and once more to 3.3 when a frame took over 1.99.
// PON_TEST: ret=void seeds=128 poke=0x002EECB4:{0x41F00000|0x41C80000|0x42700000|0x41F80000}
// PON_TEST: poke=0x002EF594:0x40800000 poke=0x408001BC:{0|1} poke=0x002EFB14:0x00177DD3
// PON_TEST: stub=0x00177DD3:f{0|1.3|1.2999999523162842|1.99|1.9900000095367432|2|3.3|3.2999999523162842|5}
PON_FUNC(0x000A7167) void Render_WaitFrame() {
    if (31.0f > g_renderTargetFps_002EECB4) {
        while ((x87)1.3f > g_pfFrameTime_002EFB14()) {
        }
        if (g_renderDebug_002EF594->m_1BC != 0) {
            while ((x87)3.3f > g_pfFrameTime_002EFB14()) {
            }
        }
        if (g_pfFrameTime_002EFB14() > (x87)1.99f) {
            while ((x87)3.3f > g_pfFrameTime_002EFB14()) {
            }
        }
    }
}

// Clears the current viewport's five fade values (debug setting 0x338); the
// arguments are not used in this build.
// PON_TEST: args=float,float,int ret=void poke=0x002EF594:0x40800000 poke=0x40800338:{0|1} poke=0x002EEC5C:0x43000000
PON_FUNC(0x000A71CD) void Render_ClearViewFade(f32 a, f32 b, s32 frames) {
    if (g_renderDebug_002EF594->m_338 != 0) {
        g_renderViewport_002EEC5C->m_484[0] = 0.0f;
        g_renderViewport_002EEC5C->m_484[1] = 0.0f;
        g_renderViewport_002EEC5C->m_484[2] = 0.0f;
        g_renderViewport_002EEC5C->m_484[3] = 0.0f;
        g_renderViewport_002EEC5C->m_484[4] = 0.0f;
    }
}

// PON_TEST: args={0|1|0x100} ret=void poke=0x002EEC5C:0x43000000
PON_FUNC(0x000A7220) void Render_ResetViewFade(u8 now) {
    if (now) {
        g_renderViewport_002EEC5C->m_484[0] = 0.0f;
        g_renderViewport_002EEC5C->m_484[1] = 0.0f;
        g_renderViewport_002EEC5C->m_484[2] = 0.0f;
        g_renderViewport_002EEC5C->m_484[3] = 0.0f;
        g_renderViewport_002EEC5C->m_484[4] = 0.0f;
        return;
    }
    Render_ClearViewFade(0.0f, 0.0f, 10);
}

// The frame time (2.4 at 50 Hz unless `fixed`, else 2.0) into the platform
// and the current viewport, and its time scaling reset.
// PON_TEST: args={0|1|0x100} ret=void stub=0x0003FA81:{0|1|0x100} poke=0x002EEC5C:0x43000000
PON_FUNC(0x000A7284) void Render_ResetFrameTime(u8 fixed) {
    f32 dt;
    if (IsPal50Hz() && !fixed)
        dt = 2.4f;
    else
        dt = 2.0f;
    g_renderFrameTime_002EECA4 = dt;
    g_renderViewport_002EEC5C->dt = dt;
    g_renderViewport_002EEC5C->dtScale = dt;
    g_renderViewport_002EEC5C->dtBlendTime = 0.0f;
    g_renderViewport_002EEC5C->timeScale = 1.0f;
    g_renderViewport_002EEC5C->timeScaleTarget = 1.0f;
    g_renderViewport_002EEC5C->timeScaleBlendTime = 0.0f;
}

// "viewport": a new viewport of the given screen fractions at the head of the
// platform's list, made current; its camera is set up through slot 0x60.
// PON_TEST: args=float,int,int,{0x3F800000|0x3F000000|0x3EAAAAAB},{0x3F800000|0x3F400000} ret=void
// PON_TEST: poke=0x002EF24C:{640|720|0} poke=0x002EF250:{480|576} poke=0x002EF254:{32|16}
// PON_TEST: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100} poke=0x002EF2A0:0x0004B22B
// PON_TEST: poke=0x002EECA4:{0x40000000|0x4019999A} poke=0x002EF590:{0|0x43000000} poke=0x002EEC54:0x40500100
PON_FUNC(0x000A7306) void Viewport_Create(f32 halfFov, s32 a2, s32 a3, f32 width, f32 height) {
    width = (f32)g_renderCallbacks.screenWidth * width;
    height = (f32)g_renderCallbacks.screenHeight * height;
    RenderViewport* vp = (RenderViewport*)g_pfnAlloc(0x4CC, "viewport");
    memset(vp, 0, 0x4CC);
    vp->dt = g_renderFrameTime_002EECA4;
    vp->dtScale = g_renderFrameTime_002EECA4;
    vp->timeScale = 1.0f;
    vp->timeScaleTarget = 1.0f;
    vp->m_2C8 = 1.0f;
    vp->m_2CC = 1.0f;
    vp->dtBlendTime = 0.0f;
    vp->timeScaleBlendTime = 0.0f;
    vp->m_2D0 = 0.0f;
    s32 w = (s32)width;
    vp->width = w;
    s32 h = (s32)height;
    vp->height = h;
    vp->m_06C = 1.0f;
    vp->nearZ = 0.01f;
    vp->farZ = 10000.0f;
    vp->m_050 = g_renderCallbacks.m_014;
    vp->top = 0;
    vp->left = 0;
    vp->right = w;
    vp->bottom = h;
    vp->halfFov = halfFov;
    vp->centerX = width * 0.5f - 0.5f;
    vp->centerY = height * 0.5f - 0.5f;
    vp->next = g_renderViewportList_002EF590;
    vp->m_484[0] = 0.0f;
    vp->m_484[1] = 0.0f;
    vp->m_484[2] = 0.0f;
    vp->m_484[3] = 0.0f;
    vp->m_484[4] = 0.0f;
    g_renderViewportList_002EF590 = vp;
    g_renderViewport_002EEC5C = vp;
    vp->gamePointers = g_renderGamePointers_002EEC54;
    g_renderViewportCount_002EF23C++;
    g_renderCallbacks.cameraInit(&vp->camera);
}

// Full screen or the 4:3 band (y 0.125, height 0.75) of a 4:3 screen; the
// platform aspect from 4:3 (1.2121 for the band) or 16:9 over the screen's (or
// the display's) ratio.
// PON_TEST: args={0|1|0x100} ret=void poke=0x002EF5A4:{0|0|1} poke=0x002EF294:0x000A7577
// PON_TEST: poke=0x002EF24C:{640|720} poke=0x002EF250:{480|576} poke=0x002EF258:{0|16|1280} poke=0x002EF25C:{9|720}
// PON_TEST: poke=0x002EEC5C:0x43000000
PON_FUNC(0x000A748E) void Viewport_SetAspect(u8 full) {
    f32 ratio;
    f32 base;
    if (g_renderWidescreen_002EF5A4 == 0) {
        if (full)
            g_renderCallbacks.setViewportRect(g_renderViewport_002EEC5C, 0.0f, 0.0f, 1.0f, 1.0f);
        else
            g_renderCallbacks.setViewportRect(g_renderViewport_002EEC5C, 0.0f, 0.125f, 1.0f, 0.75f);
        ratio = (f32)g_renderCallbacks.screenWidth / (f32)g_renderCallbacks.screenHeight;
        base = 1.2121212f;
    } else {
        g_renderCallbacks.setViewportRect(g_renderViewport_002EEC5C, 0.0f, 0.0f, 1.0f, 1.0f);
        if (g_renderCallbacks.displayWidth != 0)
            ratio = (f32)g_renderCallbacks.displayWidth / (f32)g_renderCallbacks.displayHeight;
        else
            ratio = (f32)g_renderCallbacks.screenWidth / (f32)g_renderCallbacks.screenHeight;
        base = 1.777f;
    }
    f32 aspect = base / ratio;
    g_renderCallbacks.aspect = aspect;
    g_renderCallbacks.invAspect = 1.0f / aspect;
}

// The viewport's pixel rectangle and centre from screen fractions.
// PON_TEST: args=ptr,float,float,float,float ret=void poke=0x002EF24C:{640|720|0} poke=0x002EF250:{480|576}
PON_FUNC(0x000A7577) void Viewport_SetRect(RenderViewport* vp, f32 x, f32 y, f32 w, f32 h) {
    s32 sw = g_renderCallbacks.screenWidth;
    s32 sh = g_renderCallbacks.screenHeight;
    f32 pw = (f32)sw * w;
    f32 py = (f32)sh * y;
    f32 ph = (f32)sh * h;
    f32 px = (f32)sw * x;
    s32 ix = (s32)px;
    vp->centerX = pw * 0.5f - 0.5f;
    vp->x = ix;
    s32 iy = (s32)py;
    vp->left = ix;
    vp->width = (s32)pw;
    vp->right = (s32)(px + pw);
    vp->height = (s32)ph;
    vp->y = iy;
    vp->centerY = ph * 0.5f - 0.5f;
    vp->top = iy;
    vp->bottom = (s32)(py + ph);
}

// Slot 0x40: forwards to slot 0x48 (tail jump; empty in this build).
// PON_TEST: ret=void poke=0x002EF288:{0x00023ECD}
PON_FUNC(0x000A7610) void Render_Forward048() {
    g_renderCallbacks.fn048();
}

// The compiler-generated copy of the 0x1A8-byte callback block.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000A7616) RenderCallbacks& RenderCallbacks::operator=(const RenderCallbacks& other) {
    memcpy(this, &other, sizeof(RenderCallbacks));
    return *this;
}

// The platform's reset callback (0x002EFAFC): texture memory offsets.
// PON_TEST: ret=bool
PON_FUNC(0x000A7A55) u8 Render_ResetTextureOffsets() {
    g_renderCallbacks.textureOffset = 0x3500;
    g_renderCallbacks.textureOffset2 = 0x3000;
    return 1;
}

// 50 Hz: frame time 2.4, refresh 50, 25 fps, variable step; 60 Hz: 2.0, 60,
// 30 fps, fixed step.
// PON_TEST: ret=void stub=0x0003FA81:{0|1|0x100}
PON_FUNC(0x000A7A6C) void Platform_SetFrameRate() {
    f32 fps;
    if (IsPal50Hz()) {
        g_renderFixedStep_002EEC9C = 0;
        g_renderFrameTime_002EECA4 = 2.4f;
        g_renderRefreshRate_002EECA8 = 50.0f;
        fps = 25.0f;
    } else {
        g_renderFrameTime_002EECA4 = 2.0f;
        g_renderRefreshRate_002EECA8 = 60.0f;
        fps = 30.0f;
        g_renderFixedStep_002EEC9C = 1;
    }
    g_platform_002EED18 = fps;
    g_renderTargetFps_002EECB4 = fps;
}

// Slot 0x58: ends the frame, then waits for the frame time when asked.
// PON_TEST: args={0|1|0x100} ret=void
PON_FUNC(0x000A7AE9) void Render_EndFrame(u8 wait) {
    Render_FrameDone_00156F6F();
    if (wait)
        Render_WaitFrame();
}

// ---- render and platform initialisation -------------------------------------------------------------
void SXCamera_Init(SXCamera* camera);                   // SXCamera.cpp
PON_REF(0x0004B22B, &SXCamera_Init);
// Functions of other files stored as callbacks.
void Render_Empty_00023ECD();                           // the folded empty function
PON_REF(0x00023ECD, &Render_Empty_00023ECD);
u8 Render_ReturnTrue_000A8D8C();                        // sfFileBase::IsEOF (folded "return true")
PON_REF(0x000A8D8C, &Render_ReturnTrue_000A8D8C);
void Render_Fn_000C3509();
PON_REF(0x000C3509, &Render_Fn_000C3509);
void Render_Fn_000C351E();
PON_REF(0x000C351E, &Render_Fn_000C351E);
void Render_Fn_000C352D();
PON_REF(0x000C352D, &Render_Fn_000C352D);
void Goo_Init_000F9BBC();
PON_REF(0x000F9BBC, &Goo_Init_000F9BBC);
void Goo_Shutdown_000F9C23();
PON_REF(0x000F9C23, &Goo_Shutdown_000F9C23);

// The shared render init (the copy in 0x002EF3E8 is what the Xbox init calls
// first): the screen size (400 x 100 unless set), the 4:3 aspect, the shared
// render callbacks, then the copy of the whole block.
// PON_TEST: args=int ret=void poke=0x002EF24C:{0|640|720} poke=0x002EF250:{0|480|576}
PON_FUNC(0x000A7AFB) void Render_Init(s32 arg) {
    RenderCallbacks& rc = g_renderCallbacks;
    rc.initArg = arg;
    rc.safeScaleX = 1.0f;
    rc.safeScaleY = 1.0f;
    rc.m_038 = 1000000.0f;
    if (rc.screenWidth == 0)
        rc.screenWidth = 400;
    if (rc.screenHeight == 0)
        rc.screenHeight = 100;
    f32 ratio = (f32)rc.screenWidth / (f32)rc.screenHeight;
    f32 aspect = 1.3333334f / ratio;
    rc.aspect = aspect;
    rc.invAspect = 1.0f / aspect;
    rc.init = &Render_Init;
    rc.fn040 = &Render_Forward048;
    rc.fn044 = &Render_Empty_00023ECD;
    rc.setViewportRect = &Viewport_SetRect;
    rc.fn048 = &Render_Empty_00023ECD;
    rc.createViewport = (RenderViewport* (*)(f32, s32, s32, f32, f32))&Viewport_Create;
    rc.setViewportAspect = &Viewport_SetAspect;
    rc.endFrame = &Render_EndFrame;
    rc.fn064 = (void*)&Render_ReturnTrue_000A8D8C;
    rc.fn05C = (void*)&Render_Empty_00023ECD;
    rc.cameraInit = (void (*)(void*))&SXCamera_Init;
    rc.fn068 = (void*)&Stub_000187A3;
    rc.fn06C = NULL;
    rc.fn070 = NULL;
    rc.fn074 = NULL;
    rc.clipTriangle = (s32 (*)(void*, void*, void*))&Render_ClipTriangle;
    rc.fn07C = (s32 (*)(s32))&Stub_000187A3;
    rc.fn080 = (s32 (*)(s32))&Stub_000187A3;
    rc.fn084 = (void*)&Stub_000187A3;
    rc.clipQuad = (void*)&Render_ClipQuad;
    rc.fn08C = (void*)&Render_Forward080;
    rc.fn090 = (void*)&Render_Forward07C;
    rc.fn094 = NULL;
    rc.fn098 = NULL;
    rc.fn09C = NULL;
    rc.sortBegin = NULL;
    rc.sortEnd = NULL;
    rc.sortDraw = NULL;
    rc.drawReceiver = NULL;
    rc.sortPass = NULL;
    rc.fn0BC = NULL;
    rc.fn0C0 = NULL;
    rc.fn0C4 = (void*)&Render_Fn_000C3509;
    rc.fn0C8 = (void*)&Render_Fn_000C351E;
    rc.fn0CC = NULL;
    rc.addSorted = (void*)&Render_AddSorted;
    rc.flushSorted = (void*)&Render_FlushSorted;
    rc.fn0DC = (void*)&Render_Fn_000C352D;
    rc.fn104 = (void*)&Render_Empty_00023ECD;
    rc.modelLoaded = (void (*)(void*))&Render_Empty_00023ECD;
    rc.fn0F4 = (void*)&Render_ReturnTrue_000A8D8C;
    rc.fn0F8 = NULL;
    rc.gooInit = (void*)&Goo_Init_000F9BBC;
    rc.gooShutdown = (void*)&Goo_Shutdown_000F9C23;
    rc.fn120 = (void*)&Stub_000187A3;
    rc.fn124 = (void*)&Render_Empty_00023ECD;
    rc.fn128 = (void*)&Render_Empty_00023ECD;
    rc.fn12C = (void*)&Render_Empty_00023ECD;
    rc.fn134 = NULL;
    rc.fn138 = NULL;
    rc.fn13C = NULL;
    rc.fn140 = (void*)&Render_Empty_00023ECD;
    rc.fn144 = (void*)&Render_Empty_00023ECD;
    rc.fn148 = NULL;
    Render_Empty_00023ECD();
    g_renderCallbacksBase = g_renderCallbacks;
}

// The rest of the platform interface (0x002EEC88, 0xED4 bytes).
extern u8 g_platform_002EEC88[0xED4];
PON_REF(0x002EEC88, &g_platform_002EEC88);
extern void* g_pfReset_002EFAFC;            // 0x000A7A55
PON_REF(0x002EFAFC, &g_pfReset_002EFAFC);
extern void* g_pfAllocInHeap_002EFB04;
PON_REF(0x002EFB04, &g_pfAllocInHeap_002EFB04);
extern void* g_pfAllocNamed_002EFB00;
PON_REF(0x002EFB00, &g_pfAllocNamed_002EFB00);
extern void* g_pfRealloc_002EFB08;
PON_REF(0x002EFB08, &g_pfRealloc_002EFB08);
extern void* g_pfFreeCallback_002EFB0C;
PON_REF(0x002EFB0C, &g_pfFreeCallback_002EFB0C);
extern void* g_pfFrameTimers_002EFB10[3];   // 0x002EFB10-0x002EFB18: frame time functions
PON_REF(0x002EFB10, &g_pfFrameTimers_002EFB10);
extern void* g_pf_002EFB24;
PON_REF(0x002EFB24, &g_pf_002EFB24);
extern void* g_pf_002EFB28;
PON_REF(0x002EFB28, &g_pf_002EFB28);
extern s32 g_platform_002EFB34;
PON_REF(0x002EFB34, &g_platform_002EFB34);
extern s32 g_platform_002EFB38;
PON_REF(0x002EFB38, &g_platform_002EFB38);
extern void* g_renderDebugSettings_002EF594;
PON_REF(0x002EF594, &g_renderDebugSettings_002EF594);

void* SXAlloc_AllocNamed_00046B8A(u32 size, const char* name);
PON_REF(0x00046B8A, &SXAlloc_AllocNamed_00046B8A);
void Render_AllocInHeap_00046C44();
PON_REF(0x00046C44, &Render_AllocInHeap_00046C44);
void Render_FreeCallback_0004696D();
PON_REF(0x0004696D, &Render_FreeCallback_0004696D);
void Render_Realloc_00046D17();
PON_REF(0x00046D17, &Render_Realloc_00046D17);
void Render_DefaultFrameTime_0004F809();     // CTurretCam::GetDamping (folded)
PON_REF(0x0004F809, &Render_DefaultFrameTime_0004F809);

// The platform init (main sets slot 0x002EFAF8 to it and calls it with 1):
// clears the interface, installs the allocator callbacks, allocates
// "debugsettings" (directly) and "gamepointers" (through the callback), then
// the frame rate.
// PON_TEST: args=int ret=void stub=0x00046B8A:{0x4C000100} poke=0x002EFB00:0x00046B8A stub=0x0003FA81:{0|1}
// PON_TEST: deref=0x00046B8A:*0x002EFB00:4 deref=0x00046B8A:*0x002EFB0C:4
PON_FUNC(0x000A7D58) void Platform_Init(s32 arg) {
    memset(g_platform_002EEC88, 0, 0xED4);
    g_platform_002EED4C = -1;
    g_platformArg_002EF238 = arg;
    g_pfAllocInHeap_002EFB04 = (void*)&Render_AllocInHeap_00046C44;
    g_pfAllocNamed_002EFB00 = (void*)&SXAlloc_AllocNamed_00046B8A;
    g_pfFreeCallback_002EFB0C = (void*)&Render_FreeCallback_0004696D;
    g_pfRealloc_002EFB08 = (void*)&Render_Realloc_00046D17;
    g_pfFrameTimers_002EFB10[0] = (void*)&Render_DefaultFrameTime_0004F809;
    g_pfFrameTimers_002EFB10[1] = (void*)&Render_DefaultFrameTime_0004F809;
    g_pfFrameTimers_002EFB10[2] = (void*)&Render_DefaultFrameTime_0004F809;
    g_pfReset_002EFAFC = (void*)&Render_ResetTextureOffsets;
    g_pf_002EFB28 = (void*)&Render_Empty_00023ECD;
    g_pf_002EFB24 = (void*)&Render_ReturnTrue_000A8D8C;
    void* debug = SXAlloc_AllocNamed_00046B8A(0x424, "debugsettings");
    g_renderDebugSettings_002EF594 = debug;
    memset(debug, 0, 0x424);
    RenderLightOwner* gp = (RenderLightOwner*)g_pfnAlloc(0x9E4, "gamepointers");
    memset(gp, 0, 0x9E4);
    *(s32*)((u8*)gp + 0x11C) = 10000;
    g_renderGamePointers_002EEC54 = gp;
    ((u8*)gp)[1] |= 0x20;
    g_platform_002EED14 = 60.0f;
    g_platform_002EED18 = 60.0f;
    g_platform_002EFB34 = 0;
    g_platform_002EFB38 = 0;
    g_platform_002EED1C = 1.0f;
    Platform_SetFrameRate();
}
