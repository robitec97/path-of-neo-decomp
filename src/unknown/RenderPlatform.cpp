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
// PON_TEST: poke=0x40100190:4 poke=0x401001D8:{0|1} poke=0x401001E0:{5|6} poke=0x401001E4:0 poke=0x401001E8:4
// PON_TEST: poke=0x401001EC:0 poke=0x401001FC:1 poke=0x40100208:1 poke=0x40100214:1 poke=0x4010021C:1
// PON_TEST: poke=0x40100224:1 poke=0x4010022C:1 poke=0x4010035C:1 poke=0x40100364:5 poke=0x40100368:{1|4}
// PON_TEST: poke=0x4010036C:8 poke=0x40100370:4 poke=0x401003B8:{0|1} poke=0x401003C0:{5|6} poke=0x401003C4:0
// PON_TEST: poke=0x401003C8:4 poke=0x401003CC:0 poke=0x401003DC:1 poke=0x401003E8:1 poke=0x401003F4:1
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
// "rtlight" (0x1DC bytes).
struct RtLight {
    u32 flags;              // 0x000: 0x161 at creation, 4 spot / 8 omni, 0x200 subtractive colour
    s32 id;                 // 0x004: matched by the light modifiers (never set here)
    Vec3 position;          // 0x008
    Vec3 target;            // 0x014
    f32 m_20;               // 0x020: 1.0
    f32 range;              // 0x024: intensity x 100
    u8 r, g, b;             // 0x028
    u8 m_2B;
    u8 m_2C[0x30 - 0x2C];
    f32 m_30;               // 0x030: 1.0 for a spot, 0.9 otherwise
    f32 cosCone;            // 0x034: cos(cone), 0.9 for an omni light
    u8 m_38[0xF8 - 0x38];
    Vec3 direction;         // 0x0F8: unit (target - position)
    u8 m_104[0x108 - 0x104];
    f32 m_108;              // 0x108
    s32 modCount;           // 0x10C: light modifiers on this light (at most 5)
    u8 m_110[0x1BC - 0x110];
    s32 frame;              // 0x1BC: platform frame of the last change
    s32 life;               // 0x1C0: frames to live + 1 (<= 0: forever; 0 removes it)
    s32 zone;               // 0x1C4
    RtLight* next;          // 0x1C8
    u8 m_1CC[0x1DC - 0x1CC];
};
PON_SIZE(RtLight, 0x1DC);
PON_OFFSET(RtLight, direction, 0xF8);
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

struct ShadowHeader;

// The light lists live in the game pointers block (GamePointers.h, 0x1A8-0x1B8).
struct RenderLightOwner {
    u32 flags;              // 0x000: bit 0: the lights changed
    u8 m_004[0x1A8 - 0x004];
    s32 lightCount;         // 0x1A8
    RtLight* lights;        // 0x1AC
    s32 m_1B0;              // 0x1B0: set to 1 when a light is added
    RtLightMod* mods;       // 0x1B4
    ShadowHeader* shadows;  // 0x1B8: "shadowheaderptr"
};
PON_OFFSET(RenderLightOwner, lights, 0x1AC);
PON_OFFSET(RenderLightOwner, shadows, 0x1B8);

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
    light->m_30 = m30;
    light->m_20 = 1.0f;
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
// PON_TEST: args=ptr ret=void poke=0x002EFB0C:0x0004696D poke=0x400001AC:{0|0x40100100} poke=0x401002C8:{0|0x40200100}
// PON_TEST: poke=0x402002C8:0 poke=0x400001B4:{0|0x40300100} poke=0x40300118:{0|0x40400100} poke=0x40400118:0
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
// PON_TEST: poke=0x400001AC:{0|0x40100100} poke=0x401002C8:{0|0x40200100} poke=0x402002C8:{0|0x40300100}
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
// PON_TEST: poke=0x400001B4:{0|0x40100100} poke=0x40100118:{0|0x40200100} poke=0x40200118:{0|0x40300100}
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
// PON_TEST: args=ptr,ptr ret=void poke=0x002EFB0C:0x0004696D execute=0x000A5CFC,0x000A5DDB
// PON_TEST: poke=0x40100104:{0|9} poke=0x40100128:{0x00FF8040|0x00102030} poke=0x4010012A:{0|0xFF|0x80}
// PON_TEST: poke=0x400001B4:{0|0x40300100} poke=0x40300100:{0|9} poke=0x40300104:{0x00FF0010|0x00001020}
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
// PON_TEST: args=ptr,int,int ret=void execute=0x000A5D88 poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100}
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
// PON_TEST: args=ptr,float,int ret=void execute=0x000A5D88 poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x4C000100}
// PON_TEST: poke=0x002EEC54:0x40500100 poke=0x4000020C:{0|5|9}
PON_FUNC(0x000A5F23) void RtLight_FadeValue(RtLight* light, f32 value, s32 frames) {
    RtLightMod* mod = RtLightMod_New(g_renderGamePointers_002EEC54, light);
    if (mod != NULL) {
        mod->m_08 = value;
        mod->frames = frames;
        mod->mode = 1;
    }
}
