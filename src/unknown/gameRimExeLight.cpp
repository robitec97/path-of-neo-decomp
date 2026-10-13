// gameRimExeLight.cpp - CGameRimExeLight, the RIM script commands for level
// lights (0x001280C5-0x001282A7).
//
// Bounds (observed): the CGameRimExeGroup file ends with its RegisterFunctions
// at 0x001280C4; this file's code runs from the constructor to
// CGameRimExeLight::RegisterFunctions (0x0012825D-0x001282A7, RTTI vftable slot
// 5), followed by the CGameRimExeParticle constructor (0x001282A8). Its .rdata
// is the "LIGHT" name (0x002A5AB8) after the CGameRimExeLight vftable
// (0x002A5AA0). No __FILE__ string; the file name is a hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; here the second argument is the light the command applies to
// (RimLight). Without one, every handler searches the level for the light
// params[0] and ignores the result (a left-over of a debug message,
// hypothesis).
#include "gameRimExeLight.h"

// ---- externals -------------------------------------------------------------------------
// Light state changes of another module (0x000A5D88 finds the light's state
// record): fade to intensity `value` over `frames` (+8, +0xC, mode +0x14 = 1)
// and fade to a colour (+4, +0xC, mode 0). Names are hypotheses.
void Light_FadeIntensity_000A5F23(RimLight* light, f32 value, s32 frames);
PON_REF(0x000A5F23, &Light_FadeIntensity_000A5F23);
void Light_FadeColour_000A5EFB(RimLight* light, RimLightColour colour, s32 frames);
PON_REF(0x000A5EFB, &Light_FadeColour_000A5EFB);

// The resource manager (pointer at 0x0030FDE8; gameRimExeGlobal.h's
// RimResourceManager) finds a resource by CRC and type (0x0014B4CD, thiscall,
// ret 0xC); the light's resource holds a texture at +8.
struct RimLightResource {
    u8 m_00[8];
    RimBgTexture* texture;        // 0x08
};
struct RimLightResources {
    RimLightResource* Find_0014B4CD(u32 crc, s32 a2, s32 type);
};
PON_REF(0x0014B4CD, &RimLightResources::Find_0014B4CD);
extern RimLightResources* g_lightResources_0030FDE8;
PON_REF(0x0030FDE8, &g_lightResources_0030FDE8);
// Movie textures (gameRimExeBgObj.cpp): start (two zero arguments) / stop.
void Texture_StartMovie_0003E04D(RimBgTexture* texture, s32 a, s32 b);
PON_REF(0x0003E04D, &Texture_StartMovie_0003E04D);
void Texture_StopMovie_0003E167(RimBgTexture* texture);
PON_REF(0x0003E167, &Texture_StopMovie_0003E167);

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100, light 0x40100100 (or NULL),
// command 0x40200100 with its parameters at 0x40400000, result 0x40300100.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000 poke=0x40400004:int
// "level": three zones (0x40990000) with 0-3 lights each (handles 5/6, 7, 8/9/10).
// PON_FIXTURE level: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000
// PON_FIXTURE level: poke=0x4098004C:{0|1|2|3|-1} poke=0x4098009C:0x40990000
// PON_FIXTURE level: poke=0x40990044:{0|2|2} poke=0x40990070:0x409A0000
// PON_FIXTURE level: poke=0x40990134:{1|0|-1} poke=0x40990160:0x409B0000
// PON_FIXTURE level: poke=0x40990224:{3|2} poke=0x40990250:0x409C0000
// PON_FIXTURE level: poke=0x409A0004:5 poke=0x409A01E0:6 poke=0x409B0004:7
// PON_FIXTURE level: poke=0x409C0004:8 poke=0x409C01E0:9 poke=0x409C03BC:10

// ---- CGameRimExeLight ------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001280C5) CGameRimExeLight::CGameRimExeLight() : CRimExecuteClass("LIGHT") {
    m_numFunctions = 6;
}

// The light of the level with this handle (zones in order), NULL without one.
// PON_TEST: args={5|6|7|8|9|10|1} ret=ptr seeds=256 use=level
PON_FUNC(0x001280E3) RimLight* Rim_FindLight(s32 handle) {
    RimLevel* level = Rim_Level();
    RimLightZone* zone = (RimLightZone*)level->zones;
    s32 numZones = level->numZones;
    for (s32 z = 0; z < numZones; z++, zone++) {
        RimLight* light = zone->lights;
        for (s32 i = 0; i < zone->numLights; i++, light++) {
            if (light->handle == handle)
                return light;
        }
    }
    return NULL;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: light flag 0 on.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40100100:int
PON_FUNC(0x0012813B) bool RimLight_On(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimLight* light = (RimLight*)data;
    if (light == NULL)
        Rim_FindLight(cmd->params[0].i);
    else
        light->flags |= 1;
    return true;
}

// 0x02: light flag 0 off.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd poke=0x40100100:int
PON_FUNC(0x0012815B) bool RimLight_Off(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimLight* light = (RimLight*)data;
    if (light == NULL)
        Rim_FindLight(cmd->params[0].i);
    else
        light->flags &= ~1;
    return true;
}

// 0x03: fade the light to intensity params[1] (float) over params[2] frames.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd poke=0x4040000C:float poke=0x40400014:int
PON_FUNC(0x0012817B) bool RimLight_FadeIntensity(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimLight* light = (RimLight*)data;
    RimParam* params = cmd->params;
    if (light == NULL) {
        Rim_FindLight(params[0].i);
        return false;
    }
    Light_FadeIntensity_000A5F23(light, params[1].f, params[2].i);
    return true;
}

// 0x04: fade the light to the colour (params[1], params[2], params[3],
// params[4]: one byte each) over params[5] frames.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd poke=0x4040000C:int poke=0x40400014:int
// PON_TEST: poke=0x4040001C:int poke=0x40400024:int poke=0x4040002C:int
PON_FUNC(0x001281AE) bool RimLight_FadeColour(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimLight* light = (RimLight*)data;
    RimParam* params = cmd->params;
    if (light == NULL) {
        Rim_FindLight(params[0].i);
        return false;
    }
    RimLightColour colour;
    colour.r = (u8)params[1].i;
    colour.g = (u8)params[2].i;
    colour.b = (u8)params[3].i;
    colour.a = (u8)params[4].i;
    Light_FadeColour_000A5EFB(light, colour, params[5].i);
    return true;
}

// 0x05: start (params[1] != 0) or stop the movie of the light's texture
// resource; false without the resource manager, the resource or its texture.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=cmd
// PON_TEST: poke=0x0030FDE8:{0|0x40500000|0x40500000} poke=0x40100204:int poke=0x4040000C:{0|1|0x100}
// PON_TEST: stub=0x0014B4CD:{0|0x40510000|0x40520000} poke=0x40510008:{0|0x40600000} poke=0x40520008:0x40610000
PON_FUNC(0x001281F8) bool RimLight_Movie(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimLight* light = (RimLight*)data;
    if (g_lightResources_0030FDE8 == NULL)
        return false;
    if (light == NULL) {
        Rim_FindLight(cmd->params[0].i);
        return false;
    }
    RimLightResource* resource = g_lightResources_0030FDE8->Find_0014B4CD(light->textureCrc, 0, 0x20);
    if (resource == NULL)
        return false;
    RimBgTexture* texture = resource->texture;
    if (texture == NULL)
        return false;
    if (cmd->params[1].i != 0)
        Texture_StartMovie_0003E04D(texture, 0, 0);
    else
        Texture_StopMovie_0003E167(texture);
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every LIGHT command (ids 1-5)
// through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A5AA0
PON_FUNC(0x0012825D) bool CGameRimExeLight::RegisterFunctions() {
    SetFunction(0x01, RimLight_On);
    SetFunction(0x02, RimLight_Off);
    SetFunction(0x03, RimLight_FadeIntensity);
    SetFunction(0x04, RimLight_FadeColour);
    SetFunction(0x05, RimLight_Movie);
    return true;
}
