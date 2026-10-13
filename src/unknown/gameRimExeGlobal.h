// gameRimExeGlobal.h - CGameRimExeGlobal, the RIM command executor for global
// game state ("GLOBAL"), and the views of the objects its command handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeGlobal@@, vftable 0x002A53F0, base CRimExecuteClass); handler
// names come from their RIM log messages where they have one, else from what
// they do. All names of other modules' functions are descriptive.
#pragma once
#include <pon/pon.h>

#include "AnimEd/Camera.h"
#include "Matrix/Shared/General/SX2Game.h"
#include "unknown/gameRimExeAI.h"

class CGameRimExeGlobal : public CRimExecuteClass {
public:
    CGameRimExeGlobal();                                   // 0x00123A3A
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x00126FEF
};

// ---- views ------------------------------------------------------------------------------
// The Louie UI object (pointer at 0x002EFB4C; SX2Game.cpp's Louie_002EFB4C).
struct RimHud;
struct RimLouieItem {
    void Fn_00139A0F(s32 a, s32 b);                       // thiscall, ret 8
};
struct RimLouie {
    RimHud* hud;                  // 0x00: tested before the HUD calls
    u8 m_04[0x24 - 0x04];
    u8 m_flags24;                 // 0x24: 0x80 = a save is pending (command 0xDC)
    u8 m_25[0x5F0 - 0x25];
    s32 m_5F0;                    // 0x5F0: command 0xC9 returns 1 while 0 (or without Louie)

    RimLouieItem* FindItem_00144DA7(s32 id, s32 a2);     // SX2Game.cpp: FindItem
    BOOL Fn_00145861(RimLouieItem* item);
    void Fn_00145886(s32 a);
    void Fn_00145490(s32 a, s32 b);
    void Fn_00145D62(s32 a, s32 b);
    void Save_00144831(void* data, s32 size);             // SX2Game.cpp: Save (SaveGame, 0x2570 bytes)
};
PON_OFFSET(RimLouie, m_flags24, 0x24);
PON_OFFSET(RimLouie, m_5F0, 0x5F0);
// The HUD behind RimLouie::hud (thiscall methods of another module).
struct RimHud {
    void Fn_000F9529();
    void Fn_000F967D(s32 a, s32 b);
    void Fn_000F8D7B();
    void Fn_000F9B16(s32 a);
};

// The viewport's 0xE8-byte extras (SX2Viewport::extras; gameRimExeAI.h's RimCameraSet).
struct RimExtras94 { void Fn_000A9FDA(f32 a, f32 b, f32 c, s32 d); };
struct RimExtrasB8 { void Fn_000A9EBD(Vec4 colour, s32 d); };
struct RimExtrasBC { void Fn_000AAF4E(const Vec3* pos, const Mat4* m, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f); };
struct RimExtrasC0 { void Fn_000AB0C2(s32 a, s32 b, s32 c, s32 d, f32 e, s32 f); };
struct RimExtrasC4 { void Fn_000AB18E(s32 a, s32 b, s32 c, s32 d, f32 e, s32 f); };
struct RimExtrasDC { void Fn_000AB657(RimActor* actor, s32 a); };
struct RimViewExtras {
    void Fn_000A9E2A(f32 a, f32 b, f32 c, f32 d, f32 e, s32 f);
    u8 m_00[0x94];
    RimExtras94 m_94;             // 0x94
    u8 m_95[0xB8 - 0x95];
    RimExtrasB8 m_B8;             // 0xB8
    u8 m_B9[0xBC - 0xB9];
    RimExtrasBC m_BC;             // 0xBC
    u8 m_BD[0xC0 - 0xBD];
    RimExtrasC0 m_C0;             // 0xC0
    u8 m_C1[0xC4 - 0xC1];
    RimExtrasC4 m_C4;             // 0xC4
    u8 m_C5[0xDC - 0xC5];
    RimExtrasDC m_DC;             // 0xDC
};
PON_OFFSET(RimViewExtras, m_94, 0x94);
PON_OFFSET(RimViewExtras, m_B8, 0xB8);
PON_OFFSET(RimViewExtras, m_BC, 0xBC);
PON_OFFSET(RimViewExtras, m_C0, 0xC0);
PON_OFFSET(RimViewExtras, m_C4, 0xC4);
PON_OFFSET(RimViewExtras, m_DC, 0xDC);

// The fight data of an AI (RimActorAI::m_864; gameRimExeAI.h's RimActorAI864):
// nine stats, each a signed byte plus a float (command 0x9E), and a state.
struct RimFightStats {
    u8 m_000[0x8D];
    s8 stat8D;                    // 0x8D
    u8 m_08E;
    s8 stat8F;                    // 0x8F
    u8 m_090[0x94 - 0x90];
    s8 stat94;                    // 0x94
    u8 m_095[0x98 - 0x95];
    s8 stat98;                    // 0x98
    u8 m_099[0x9C - 0x99];
    s8 stat9C;                    // 0x9C
    u8 m_09D;
    s8 stat9E;                    // 0x9E
    u8 m_09F;
    s8 statA0;                    // 0xA0
    s8 statA1;                    // 0xA1
    u8 m_0A2;
    s8 statA3;                    // 0xA3
    u8 m_0A4[0x45C - 0xA4];
    f32 m_45C;                    // 0x45C-0x47C: the float parts
    f32 m_460;
    f32 m_464;
    f32 m_468;
    f32 m_46C;
    f32 m_470;
    f32 m_474;
    f32 m_478;
    f32 m_47C;
    u8 m_480[0x48C - 0x480];
    f32 m_48C;                    // 0x48C: compared with 20 (command 0x9F)
    u8 m_490[0x498 - 0x490];
    s32 m_498;                    // 0x498: compared with params[1] (command 0x9F)
};
PON_OFFSET(RimFightStats, stat8D, 0x8D);
PON_OFFSET(RimFightStats, statA3, 0xA3);
PON_OFFSET(RimFightStats, m_45C, 0x45C);
PON_OFFSET(RimFightStats, m_48C, 0x48C);
PON_OFFSET(RimFightStats, m_498, 0x498);

// Actor field set by command 0xC8 (beyond gameRimExeAI.h's RimActor).
struct RimGlobalActor {
    u8 m_000[0x4E8];
    s32 m_4E8;                    // 0x4E8: 0..5
};
PON_OFFSET(RimGlobalActor, m_4E8, 0x4E8);

// A trigger of the weather system's group (gameRimExeAI.h's RimTrigger).
struct RimWeatherBox {
    u8 m_00[0x0C];
    f32 m_0C;
    u8 m_10[0x1C - 0x10];
    f32 m_1C;
    u8 m_20[0x2C - 0x20];
    f32 m_2C;
    u8 m_30[0x3C - 0x30];
    f32 m_3C;
    u8 m_40[0x4C - 0x40];
    f32 m_4C;
    u8 m_50[0x5C - 0x50];
    f32 m_5C;
};
PON_OFFSET(RimWeatherBox, m_5C, 0x5C);
struct RimWeatherTrigger {
    u8 m_00[0x30];
    u32 flags;                    // 0x30: 2 = box (+0x5C), 0x40000000 = sphere (radius), 0x200 = off
    u8 m_34[0x38 - 0x34];
    Vec3 pos;                     // 0x38
    u8 m_44[0x54 - 0x44];
    f32 radius;                   // 0x54
    u8 m_58[0x5C - 0x58];
    RimWeatherBox* box;           // 0x5C
    u8 m_60[0x66 - 0x60];
    u16 type;                     // 0x66: 0xC
};
PON_OFFSET(RimWeatherTrigger, flags, 0x30);
PON_OFFSET(RimWeatherTrigger, pos, 0x38);
PON_OFFSET(RimWeatherTrigger, radius, 0x54);
PON_OFFSET(RimWeatherTrigger, box, 0x5C);
PON_OFFSET(RimWeatherTrigger, type, 0x66);

// The weather system (0x000AB960 returns it; slot 0 starts it).
class RimWeather {
public:
    virtual BOOL Start(s32 a, s32 count, s32 b, s32 c, s32 d);   // slot 0
    void AddBox_000AB732(Vec3 min, Vec3 max);
    void Fn_000AB8DD(Vec3 scale, s32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g);
    f32 m_04[3];
    f32 m_10;                     // 0x10
    f32 m_14;                     // 0x14
};
PON_OFFSET(RimWeather, m_10, 0x10);

// A level section (0x000C1F73 finds it by handle).
struct RimSection {
    u8 m_00;
    u8 m_flags01;                 // 0x01: 0x80 / 0x01 set by commands 0x1F / 0x94
};

// The resource manager (pointer at 0x0030FDE8).
struct RimMaterial {
    u8 m_00[0x54];
    s32 numLayers;                // 0x54
    u8 m_58[0x70 - 0x58];
    u8 layers[0x50];              // 0x70: copied by MaterialReplace
    u8 m_C0[0x10];                // 0xC0: copied by MaterialReplace
};
PON_OFFSET(RimMaterial, layers, 0x70);
PON_OFFSET(RimMaterial, m_C0, 0xC0);
struct RimMaterialRef {
    u8 m_00[8];
    RimMaterial* material;        // 0x08
};
struct RimResource70 {
    u8 m_00[0x60];
    s32 m_60;                     // 0x60 / 0x64: compared with params[0] / params[1] (command 0xD4)
    s32 m_64;
};
struct RimResourceManager {
    u8 m_00[0x70];
    RimResource70* m_70;          // 0x70
    RimMaterialRef* FindMaterial_0014B4CD(s32 crc, s32 a2, s32 a3);
    bool Fn_0014AD60();
};
PON_OFFSET(RimResourceManager, m_70, 0x70);

// The object at 0x00310188 (0x0003A84C tests one of its flags).
struct RimFlags310188 {
    bool IsSet_0003A84C(s32 flag);
};
// The block behind the pointer at 0x002FBE10 (flag numbers for command 0x39).
struct RimFlagIds2FBE10 {
    u8 m_00[8];
    s32 m_08;
    s32 m_0C;
    s32 m_10;
    s32 m_14;
    s32 m_18;
    u8 m_1C[0x20 - 0x1C];
    s32 m_20;
    u8 m_24[0x28 - 0x24];
    s32 m_28;
    s32 m_2C;
};
PON_OFFSET(RimFlagIds2FBE10, m_2C, 0x2C);

// The RIM run-time object at 0x0030F7B4: finds an entry by name hash.
struct RimRunTimeEntry {
    u8 m_00[0x18];
    s32 m_18;                     // 0x18
};
struct RimGlobalRunTime {
    RimRunTimeEntry* Find_0012C5FE(u32 hash);
};
// The list at 0x0030F7C4 (nodes allocated one by one; the payload's destructor
// is 0x0012C666).
struct RimNimPayload {
    ~RimNimPayload();             // 0x0012C666 (config/symbols.d)
    u8 m_00[8];
    RimRunTimeEntry* entry;       // 0x08 (node +0x10)
};
struct RimNimNode {
    RimNimNode* next;             // 0x00
    RimNimNode* prev;             // 0x04
    RimNimPayload payload;        // 0x08

    ~RimNimNode();                                         // 0x00126C70
    RimNimNode* ScalarDelete(u32 flags);                   // 0x00126C78 (compiler-generated)
};
PON_OFFSET(RimNimNode, payload, 0x08);
struct RimNimList {
    RimNimNode* head;             // 0x00
    RimNimNode* tail;             // 0x04
    s32 count;                    // 0x08

    void DeleteNode(RimNimNode* node);                     // 0x00126C97
    void Clear();                                          // 0x00126CB3
    void Remove(RimNimNode* node);                         // 0x00126CD5
};

// Mix manager level configurations (SX2Game.cpp: 4-byte records, the music
// program at +2).
struct RimMixConfig {
    u8 m_00[2];
    u8 program;                   // 0x02
    u8 m_03;
};

// ---- helpers of this file -------------------------------------------------------------------
s32 __fastcall Rim_CritterKind(s32 kind);                  // 0x00124FB1
