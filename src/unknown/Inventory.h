// Inventory.h - the actor inventory ("Inventory", 0x34 bytes at actor+0x440 and
// CSX3Player+0xD8), 0x0003B089-0x0003B68D. File name and directory unknown
// (no __FILE__ string; hypothesis Matrix\Shared\General\Inventory.cpp after the
// alphabetical link order of that directory). Class name from the message
// "Warning Inventory::setInventoryItemAtNextEmptySlot"; every other method name
// is descriptive.
//
// Other files declare their own views of this class (SX3Player.h
// Inventory_0003B26F, SX2Game.h SX2Inventory, WeaponStats.h WeaponInventory,
// gameRimExeAI.h RimInventory).
#pragma once
#include <pon/pon.h>

// A weapon's stats record (weaponFX+0x128). +0xD4 non-zero: two items of the same
// id share a slot (the second goes to the left hand; hypothesis: dual-wieldable).
struct InvWeaponStats {
    u8 m_000[0xD4];
    s32 m_D4;
};
PON_OFFSET(InvWeaponStats, m_D4, 0xD4);

// The per-type block of a weapon actor (actor+0x43C, "weaponFX").
struct InvWeaponFX {
    u8 m_000[0x126];
    s16 m_126;                  // 0x126: rank; the slot with the highest is reselected,
                                //        the lowest is replaced when all slots are full
    InvWeaponStats* m_128;      // 0x128
};
PON_OFFSET(InvWeaponFX, m_126, 0x126);
PON_OFFSET(InvWeaponFX, m_128, 0x128);

// Actor description (actor+0x144): +0x28 is the item category (1: always goes to
// the left hand of slot 0, 0x1E: never paired).
struct InvActorDesc {
    u8 m_00[0x28];
    s32 m_28;
};

// The actor's AI (actor+0x178) as seen here.
struct InvActorAI {
    u8 m_000[0x5D4];
    u32 m_5D4;                  // 0x5D4: bits 0x400200 allow the spare slot to be released
    u8 m_5D8[0x680 - 0x5D8];
    s32 m_680;
    s32 m_684;
};
PON_OFFSET(InvActorAI, m_5D4, 0x5D4);
PON_OFFSET(InvActorAI, m_680, 0x680);

// The actor (owner or item) as seen by the inventory.
struct InvActor {
    u8 m_000[0x88];
    u32 m_flags88;              // 0x88: 0x40000000 set when released from the spare slot
    u8 m_08C[0x94 - 0x8C];
    s32 m_094;                  // 0x94: -1 for a dropped item
    f32 m_098;                  // 0x98: -1.0f for a dropped item
    u8 m_09C[0x144 - 0x9C];
    InvActorDesc* m_desc;       // 0x144
    s32 m_id;                   // 0x148: item type id (pairs need equal ids)
    u8 m_14C[0x178 - 0x14C];
    InvActorAI* m_ai;           // 0x178
    u8 m_17C[0x3FC - 0x17C];
    InvActor* m_3FC;            // 0x3FC: actor whose weaponFX an item without one uses
    u8 m_400[0x420 - 0x400];
    InvActor* m_rightWeapon;    // 0x420: the item in the right hand (WeaponStats.h)
    u8 m_424[0x43C - 0x424];
    InvWeaponFX* m_weaponFX;    // 0x43C
};
PON_OFFSET(InvActor, m_flags88, 0x88);
PON_OFFSET(InvActor, m_desc, 0x144);
PON_OFFSET(InvActor, m_ai, 0x178);
PON_OFFSET(InvActor, m_3FC, 0x3FC);
PON_OFFSET(InvActor, m_rightWeapon, 0x420);
PON_OFFSET(InvActor, m_weaponFX, 0x43C);

// One slot: an item for each hand. Equipping takes the right item into the right
// hand (0x000B4F02 with 1) and the left one into the left hand.
struct InventorySlot {
    InvActor* left;             // +0: the second item of a pair
    InvActor* right;            // +4: the slot's item
};

class Inventory {
public:
    // Slots 0-2; slot 3 is a spare filled only by setInventoryItemAtNextEmptySlot
    // with its "empty slot code" and released by ReleaseSpare.
    InventorySlot m_slots[4];   // 0x00
    InvActor* m_lastLeft;       // 0x20: last left item taken out by RemoveItem
    InvActor* m_lastRight;      // 0x24: last right item taken out
    s32 m_count;                // 0x28: right items in slots 0-2
    InvActor* m_2C;             // 0x2C: (player's inventory) the item left in the slot by RemoveItem
    u8 m_30;
    u8 m_31;
    u8 m_32[2];

    InvActor* GetItem(InvActor* owner, s32 slot, u8 right);                     // 0x0003B089
    s32 BestRankedSlot();                                                        // 0x0003B0A8
    bool Find(InvActor* item, s32* slot, s32* hand);                             // 0x0003B0E9
    static BOOL IsPairable(InvActor* item);                                      // 0x0003B13B
    BOOL CanPairWith(s32 slot, InvActor* item);                                  // 0x0003B167
    s32 setInventoryItemAtNextEmptySlot(InvActor* owner, InvActor* item, u8 useSpare);   // 0x0003B1C0
    bool Init();                                                                 // 0x0003B26F
    InvActor* GetLastRemoved(s32 hand);                                          // 0x0003B295
    bool ClearLastRemoved(s32 hand);                                             // 0x0003B2B2
    void Compact();                                                              // 0x0003B2D4
    void ReleaseSpare(InvActor* owner);                                          // 0x0003B31F
    InvWeaponFX* GetWeaponFX(InvActor* item);                                    // 0x0003B38F
    void AddItem(InvActor* owner, InvActor* item);                               // 0x0003B3B4
    bool RemoveItem(InvActor* owner, InvActor* item, u8 reselect, u8 drop, u8 keepPair);   // 0x0003B4D0
};
PON_SIZE(Inventory, 0x34);
PON_OFFSET(Inventory, m_lastLeft, 0x20);
PON_OFFSET(Inventory, m_count, 0x28);
PON_OFFSET(Inventory, m_30, 0x30);
