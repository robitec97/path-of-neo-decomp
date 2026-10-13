// RpgInterface.h - the upgrade ("RPG") menu: four pages of items the player
// unlocks with CSX3Player's flag sets (functions 0x0003E4DF-0x0003F9F5; one
// static object at 0x002EEC14).
//
// File name: unknown. "rpginterface" is the debug name its code gives every
// list it fills; there is no __FILE__ or RTTI. Its code lies between
// MoviePlayer.cpp (and 0x0003E49D) and SX2Game.cpp, and its static object is
// constructed between their dynamic initializers (0x00218DE8). All names are
// descriptive; interpretations marked "hypothesis" are unconfirmed.
//
// How it works (from the code): a page (RpgPage) is a camera path and three
// sector objects of the menu level (two display objects, one centre) with a
// list of items (RpgItem). An item is unlocked when its CSX3Player flag-98 bit
// is set and buyable while its flag-C0 bit is set (and its prerequisite's
// flag-98 bit, if any). The pad moves between pages (camera blends) and items
// (stick direction or buttons), accept opens an item menu, a yes/no prompt
// spends one point (m_points) and unlocks the item; RIM scripts run on open,
// on purchase and for an item's preview.
#pragma once
#include <pon/pon.h>

#include "SU/SU_LinkList.h"
#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// ---- views of the menu level ---------------------------------------------------------------
// A camera path of the level (AnimEd/Camera.h's CamPath, 0xE0 bytes).
struct RpgCamPath {
    u8 m_00[0x1C];
    u32 handle;                 // 0x1C: matched with RpgPage::m_cameraId
    u8 m_20[0xE0 - 0x20];
};
PON_SIZE(RpgCamPath, 0xE0);

// Animation state of a sector object (SX2Game.h's SX2ObjState / SX2ObjAnim).
struct RpgObjAnim {
    f32 time;                   // 0x00
    u16 start;                  // 0x04
    u16 last;                   // 0x06: last frame (Resolve walks frames 0..last)
};
struct RpgObjState {
    u16 m_00;
    u16 frame;                  // 0x02
    u8 m_04[0x24 - 0x04];
    Mat4Packed placement;       // 0x24
    u32* m_44;                  // 0x44: bit 0 / bit 1 flags, [4] animation data
    u8 m_48[0x4C - 0x48];
    RpgObjAnim* anim;           // 0x4C
};
PON_OFFSET(RpgObjState, placement, 0x24);
PON_OFFSET(RpgObjState, m_44, 0x44);
PON_OFFSET(RpgObjState, anim, 0x4C);

// An object of a sector (SX2Game.h's SX2SectorObject, 0x90 bytes).
struct RpgSectorObject {
    u8 m_00[0x40];
    f32 x;                      // 0x40: position (the items' directions are taken in x/y)
    f32 y;                      // 0x44
    u8 m_48[0x50 - 0x48];
    u32 flags50;                // 0x50: 0x80 hides the object (hypothesis)
    u8 m_54[0x58 - 0x54];
    u32 id;                     // 0x58: matched with RpgPage::m_objectIds
    u8 m_5C[0x64 - 0x5C];
    RpgObjState* state;         // 0x64
    u8 m_68[0x90 - 0x68];
};
PON_SIZE(RpgSectorObject, 0x90);
PON_OFFSET(RpgSectorObject, flags50, 0x50);
PON_OFFSET(RpgSectorObject, state, 0x64);

// The objects an item lights up (0x78-byte records at sector+0x9C).
struct RpgItemObject {
    u8 m_00[0x24];
    u32 id;                     // 0x24: matched with RpgItem::id
    u8 m_28[0x50 - 0x28];
    s32 state;                  // 0x50: 1 locked, 2 buyable, 3 unlocked (or g_rpgItemState)
    u8 m_54[0x78 - 0x54];
};
PON_SIZE(RpgItemObject, 0x78);

// A RIM script record of a sector (0x7C bytes at sector+0x98; its name is first).
struct RpgRim {
    u8 m_00[4];
    u8 flags04;                 // 0x04: bits 2 and 4 are cleared before it is started
};
struct RpgRimRecord {
    u8 m_00[0x44];
    RpgRim* rim;                // 0x44
    u8 m_48[0x68 - 0x48];
    u32 id;                     // 0x68
    u8 m_6C[0x7C - 0x6C];
};
PON_SIZE(RpgRimRecord, 0x7C);

// A sector of the level (SX2Game.h's SX2Sector, 0xF0 bytes): the menu uses the first.
struct RpgSector {
    u8 m_00[2];
    u8 flags02;                 // 0x02: bit 3 set when a display object is shown/hidden
    u8 m_03[0x30 - 0x03];
    s32 objectCount;            // 0x30
    u8 m_34[0x5C - 0x34];
    s32 rimCount;               // 0x5C
    s32 itemObjectCount;        // 0x60
    u8 m_64[0x68 - 0x64];
    RpgSectorObject* objects;   // 0x68
    u8 m_6C[0x98 - 0x6C];
    RpgRimRecord* rims;         // 0x98
    RpgItemObject* itemObjects; // 0x9C
    u8 m_A0[0xF0 - 0xA0];
};
PON_SIZE(RpgSector, 0xF0);
PON_OFFSET(RpgSector, objectCount, 0x30);
PON_OFFSET(RpgSector, rimCount, 0x5C);
PON_OFFSET(RpgSector, objects, 0x68);
PON_OFFSET(RpgSector, rims, 0x98);

// The level (GamePointers::m_13C).
struct RpgLevel {
    u8 m_00[0x50];
    s32 camPathCount;           // 0x50
    u8 m_54[0x9C - 0x54];
    RpgSector* sectors;         // 0x9C
    RpgCamPath* camPaths;       // 0xA0
};
PON_OFFSET(RpgLevel, camPathCount, 0x50);
PON_OFFSET(RpgLevel, sectors, 0x9C);
PON_OFFSET(RpgLevel, camPaths, 0xA0);

// ---- the menu --------------------------------------------------------------------------------
// One upgrade (0x28 bytes).
struct RpgItem {
    u32 id;                     // 0x00: id of its RpgItemObject
    RpgItemObject* object;      // 0x04: resolved by RpgPage::Resolve
    s32 text;                   // 0x08: HUD text id shown while browsing
    s32 menuText;               // 0x0C: base HUD text id of its item menu
    s32 m_10;                   // 0x10: cleared, not used
    s32 flag;                   // 0x14: CSX3Player flag bit (98: unlocked, C0: buyable)
    s32 prereq;                 // 0x18: flag-98 bit required to buy it, -1 = none
    u32 script;                 // 0x1C: RIM script started to preview it (hypothesis)
    Vec2 dir;                   // 0x20: unit direction from the page centre (stick selection)
};
PON_SIZE(RpgItem, 0x28);
PON_OFFSET(RpgItem, flag, 0x14);
PON_OFFSET(RpgItem, dir, 0x20);

typedef SULinkNode<RpgItem> RpgItemNode;

// One page (0x34 bytes).
class RpgPage {
public:
    RpgPage();                                      // 0x0003EAC1
    ~RpgPage();                                     // 0x0003E658
    void Hide();                                    // 0x0003E4DF
    bool Resolve(RpgLevel* level, RpgSector* sector);  // 0x0003E66B
    void UpdateItemStates();                        // 0x0003E7F9
    void Show(u8 setCamera);                        // 0x0003E866
    void AddItem(u32 id, s32 text, s32 menuText, s32 flag, s32 prereq, u32 script);  // 0x0003ECB5

    u32 m_cameraId;             // 0x00: handle of its camera path
    u32 m_objectIds[3];         // 0x04: ids of its two display objects and its centre object
    RpgSectorObject* m_display1;   // 0x10
    RpgSectorObject* m_display2;   // 0x14
    RpgSectorObject* m_centre;     // 0x18
    RpgCamPath* m_camera;       // 0x1C
    RpgItemNode* m_current;     // 0x20: selected item
    SU_LinkList<RpgItem> m_items;  // 0x24
};
PON_SIZE(RpgPage, 0x34);
PON_OFFSET(RpgPage, m_camera, 0x1C);
PON_OFFSET(RpgPage, m_items, 0x24);

typedef SULinkNode<RpgPage> RpgPageNode;

// The menu (0x3C bytes; the one instance is g_rpgInterface).
class RpgInterface {
public:
    RpgInterface();                                 // 0x0003F4C5
    ~RpgInterface();                                // 0x0003F4BD
    void SetCamera(RpgCamPath* path);               // 0x0003E580: blends from the previous one
    void StartScript(u32 id);                       // 0x0003E5C2: starts a RIM script of the first sector
    bool ResolvePages();                            // 0x0003E8C0
    void UpdateHud();                               // 0x0003E90B
    RpgItem* GetCurrentItem();                      // 0x0003EAA4
    void UpdatePage();                              // 0x0003EB17
    bool Close();                                   // 0x0003ECF4
    void Update();                                  // 0x0003ED1A
    bool Open();                                    // 0x0003F504

    s32 m_points;               // 0x00: upgrades the player may buy (not set by the constructor)
    u8 m_open;                  // 0x04
    u8 m_closing;               // 0x05: Close() only acts while set
    u8 m_itemMenu;              // 0x06: an item's menu is open
    u8 m_confirm;               // 0x07: the yes/no prompt is open
    u8 m_exitPrompt;            // 0x08: leaving with points left (hypothesis)
    u8 m_lockedPrompt;          // 0x09: the item's prerequisite is missing (hypothesis)
    s32 m_confirmChoice;        // 0x0C: 1 = yes
    s32 m_itemChoice;           // 0x10: 1 = buy (hypothesis; 0 = preview)
    s32 m_confirmText;          // 0x14: HUD text base of the prompt (0x70 or 0x6E)
    s32 m_blendFrames;          // 0x18: 30
    RpgCamPath* m_camera;       // 0x1C
    RpgCamPath* m_prevCamera;   // 0x20
    SU_LinkList<RpgPage> m_pages;  // 0x24
    RpgPageNode* m_current;     // 0x34
    RpgPageNode* m_previous;    // 0x38: the page UpdatePage() last showed
};
PON_SIZE(RpgInterface, 0x3C);
PON_OFFSET(RpgInterface, m_confirmChoice, 0x0C);
PON_OFFSET(RpgInterface, m_camera, 0x1C);
PON_OFFSET(RpgInterface, m_pages, 0x24);
PON_OFFSET(RpgInterface, m_previous, 0x38);

// Instances of SU_LinkList.h this file emitted (defined in RpgInterface.cpp)
// and the folded copy it calls.
template <> s32 SU_LinkList<RpgItem>::IndexOf(RpgItemNode* node);                            // 0x0003E641
template <> SULinkNode<RpgPage>::~SULinkNode();                                              // 0x0003EAB9
template <> RpgItemNode* SU_LinkList<RpgItem>::NewNode(RpgItemNode* prev, RpgItemNode* next,
                                                       const char* name);                    // 0x0003EAEC
template <> RpgItem* SU_LinkList<RpgItem>::AddTail(const char* name);                        // 0x0003EC1E
template <> void SU_LinkList<RpgPage>::Clear();                                              // 0x0003EC46
template <> RpgPageNode* SU_LinkList<RpgPage>::NewNode(RpgPageNode* prev, RpgPageNode* next,
                                                       const char* name);                    // 0x0003EC76
template <> RpgPage* SU_LinkList<RpgPage>::AddTail(const char* name);                        // 0x0003F495
template <> void SU_LinkList<RpgItem>::Clear();                                              // 0x0014A9F7

// ---- globals and helpers -------------------------------------------------------------------
extern s32 g_rpgItemState;          // 0x002EEC10: when non-zero, every item object gets this state
extern RpgInterface g_rpgInterface; // 0x002EEC14

bool Rpg_IsSpecialFlag(s32 flag);                                   // 0x0003E51E: flags 0x24-0x29
void Rpg_SetObjectFrame(RpgSectorObject* object, s32 frame);        // 0x0003E533
