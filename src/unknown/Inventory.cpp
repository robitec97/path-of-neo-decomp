// Inventory.cpp - the actor inventory (0x0003B089-0x0003B68D, between the font
// loader 0x0003AF8E and the CLoadSaveManager / memory-card file). See
// Inventory.h for the layout and what is known and what is hypothesis.
#include "Inventory.h"

#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"

// ---- externals -----------------------------------------------------------------------------
// Attaches an actor to a parent (actor+0x3F4; NULL detaches it: a dropped item).
void Actor_Attach_000ABDDA(InvActor* actor, InvActor* parent, s32 a3);
PON_REF(0x000ABDDA, &Actor_Attach_000ABDDA);
// Refreshes the player's HUD while debugsettings+0x2E8 is set (hypothesis).
void Hud_Refresh_0013D21D();
PON_REF(0x0013D21D, &Hud_Refresh_0013D21D);
// Resets a released item (its +0x16C block; refreshes the HUD when its parent is
// the player). Name descriptive.
void Item_Release_000B4F79(InvActor* item);
PON_REF(0x000B4F79, &Item_Release_000B4F79);
// Puts `item` into actor+0x42C (rightHand) or +0x428 (WeaponStats.cpp's name).
void Actor_QueueWeapon_000B4F02(InvActor* actor, InvActor* item, bool rightHand);
PON_REF(0x000B4F02, &Actor_QueueWeapon_000B4F02);

// The player object (g_pPlayer, SX3Player.cpp) as seen here: its inventory.
struct InvPlayer {
    u8 m_00[0xD8];
    Inventory* m_inventory;     // 0xD8
};
extern InvPlayer* g_invPlayer_002CF220;
PON_REF(0x002CF220, &g_invPlayer_002CF220);

// MSVC 7.1 keeps tests of `this` for NULL (callers use a NULL inventory); clang
// assumes `this` is never NULL and deletes them unless the pointer goes through
// an empty asm statement first.
static inline const void* Inventory_Opaque(const void* p) {
    __asm__("" : "+r"(p));
    return p;
}

static inline bool Inventory_IsPlayer(InvActor* actor) {
    return (void*)g_gamePointers->playerActor == (void*)actor;
}

// ---- test fixtures -------------------------------------------------------------------------
// `this` (0x4F000100) is the inventory. Items I1-I4 are actors at
// 0x41000000/0x41100000/0x41200000/0x41300000 with weaponFX blocks F1-F4 at
// 0x42000000.. (rank at +0x126, poked through the dword at +0x124), stats
// records at 0x43000000/0x43100000, descriptions at 0x45000000/0x45100000.
// "slots": slots 0-3 hold items or NULL; count 0-3.
// PON_FIXTURE slots: poke=0x4F000100:{0|0x41000000|0x41100000|0x41200000|0x41300000}
// PON_FIXTURE slots: poke=0x4F000104:{0|0x41000000|0x41100000|0x41200000|0x41300000|0x41300000}
// PON_FIXTURE slots: poke=0x4F000108:{0|0x41000000|0x41100000|0x41200000|0x41300000}
// PON_FIXTURE slots: poke=0x4F00010C:{0|0x41000000|0x41100000|0x41200000|0x41300000|0x41100000}
// PON_FIXTURE slots: poke=0x4F000110:{0|0x41000000|0x41100000|0x41200000|0x41300000}
// PON_FIXTURE slots: poke=0x4F000114:{0|0x41000000|0x41100000|0x41200000|0x41300000|0x41200000}
// PON_FIXTURE slots: poke=0x4F000118:{0|0x41000000|0x41300000} poke=0x4F00011C:{0|0x41100000|0x41200000}
// PON_FIXTURE slots: poke=0x4F000128:{0|1|2|3}
// "items": weaponFX (or none), ids 1/2, descriptions with categories 1 / 0x1E / 5,
// and the +0x3FC actor whose weaponFX an item without one uses.
// PON_FIXTURE items: poke=0x4100043C:{0x42000000|0x42000000|0} poke=0x41000148:{1|2} poke=0x41000144:{0x45000000|0}
// PON_FIXTURE items: poke=0x410003FC:{0x41100000|0}
// PON_FIXTURE items: poke=0x4110043C:{0x42100000|0x42100000|0} poke=0x41100148:{1|2} poke=0x41100144:{0x45100000|0}
// PON_FIXTURE items: poke=0x411003FC:{0x41200000|0}
// PON_FIXTURE items: poke=0x4120043C:{0x42200000|0x42200000|0} poke=0x41200148:{1|2} poke=0x41200144:{0x45100000|0}
// PON_FIXTURE items: poke=0x412003FC:{0x41000000|0}
// PON_FIXTURE items: poke=0x4130043C:{0x42300000|0x42300000|0} poke=0x41300148:{1|2} poke=0x41300144:{0x45000000|0}
// PON_FIXTURE items: poke=0x413003FC:{0x41100000|0}
// PON_FIXTURE items: poke=0x45000028:{5|5|1|0x1E} poke=0x45100028:{5|5|1|0x1E}
// "fx": ranks -1, 0, 1, 2, 5, -32768 and stats records whose +0xD4 is 0 or 1.
// PON_FIXTURE fx: poke=0x42000124:{0x00050000|0xFFFF0000|0|0x00010000|0x00020000|0x80000000}
// PON_FIXTURE fx: poke=0x42100124:{0x00050000|0xFFFF0000|0|0x00010000|0x00020000}
// PON_FIXTURE fx: poke=0x42200124:{0x00050000|0xFFFF0000|0|0x00010000|0x00020000}
// PON_FIXTURE fx: poke=0x42300124:{0x00050000|0xFFFF0000|0|0x00010000|0x00020000}
// PON_FIXTURE fx: poke=0x42000128:{0x43000000|0x43100000|0} poke=0x42100128:{0x43000000|0x43100000|0}
// PON_FIXTURE fx: poke=0x42200128:{0x43000000|0x43100000|0} poke=0x42300128:{0x43000000|0x43100000|0}
// PON_FIXTURE fx: poke=0x430000D4:{0|1} poke=0x431000D4:{0|1}
// "gp": gamepointers at 0x40900000; the player actor is the first pointer
// argument (0x40000100) or another actor; its right-hand weapon is I1, I2 or none.
// PON_FIXTURE gp: poke=0x002EEC54:0x40900000 poke=0x40900144:{0x40000100|0x40000100|0x40A00000|0}
// PON_FIXTURE gp: poke=0x40000520:{0x41000000|0x41100000|0} poke=0x40A00520:{0x41000000|0}
// "player": g_pPlayer at 0x40D00000 with its inventory at 0x40E00000.
// PON_FIXTURE player: poke=0x002CF220:0x40D00000 poke=0x40D000D8:0x40E00000

// ---- methods ---------------------------------------------------------------------------------
// The item of a slot (right or left hand). `owner` is not read; a NULL
// inventory gives NULL.
// PON_TEST: conv=thiscall this={0x4F000100|0x4F000100|0} args=ptr,{0|1|2|3},{0|1|2|0x100|0xFFFFFF01} ret=ptr
PON_FUNC(0x0003B089) InvActor* Inventory::GetItem(InvActor* owner, s32 slot, u8 right) {
    if (Inventory_Opaque(this) == NULL)
        return NULL;
    if (right)
        return m_slots[slot].right;
    return m_slots[slot].left;
}

// The first of slots 0-2 whose right item has the highest weaponFX rank (0 when
// none has a rank above -1).
// PON_TEST: conv=thiscall ret=int seeds=256 use=slots,items,fx execute=0x0003B38F
PON_FUNC(0x0003B0A8) s32 Inventory::BestRankedSlot() {
    s32 best = 0;
    s32 bestRank = -1;
    for (s32 i = 0; i < 3; i++) {
        InvActor* item = m_slots[i].right;
        if (item != NULL) {
            InvWeaponFX* fx = GetWeaponFX(item);
            if (fx != NULL && fx->m_126 > bestRank) {
                bestRank = fx->m_126;
                best = i;
            }
        }
    }
    return best;
}

// Finds an item in slots 0-3: *hand = 0 for a right item, 1 for a left one. A
// slot whose right item is NULL is skipped, left item and all.
// PON_TEST: conv=thiscall args={0x41000000|0x41100000|0x41200000|0x41300000|0},ptr,ptr ret=bool seeds=256 use=slots
PON_FUNC(0x0003B0E9) bool Inventory::Find(InvActor* item, s32* slot, s32* hand) {
    if (item == NULL)
        return false;
    for (s32 i = 0; i < 4; i++) {
        InvActor* right = m_slots[i].right;
        if (right == NULL)
            continue;
        if (right == item) {
            *slot = i;
            *hand = 0;
            return true;
        }
        if (m_slots[i].left == item) {
            *slot = i;
            *hand = 1;
            return true;
        }
    }
    return false;
}

// True when the item's stats allow a second item of its id in the same slot.
// PON_TEST: args={0x41000000|0x41100000|0x41200000|0} ret=int seeds=128 use=items,fx
PON_FUNC(0x0003B13B) BOOL Inventory::IsPairable(InvActor* item) {
    if (item != NULL && item->m_weaponFX != NULL && item->m_weaponFX->m_128 != NULL &&
        item->m_weaponFX->m_128->m_D4 != 0)
        return TRUE;
    return FALSE;
}

// True when `item` may go into the left hand of `slot`: category 1 always,
// 0x1E never, otherwise a pairable item of the same id as the slot's right item.
// PON_TEST: conv=thiscall args={-1|0|1|2|3},{0x41000000|0x41100000|0x41200000|0x41300000|0} ret=int seeds=256
// PON_TEST: use=slots,items,fx execute=0x0003B13B
PON_FUNC(0x0003B167) BOOL Inventory::CanPairWith(s32 slot, InvActor* item) {
    if (item != NULL && item->m_desc != NULL) {
        s32 category = item->m_desc->m_28;
        if (category == 0x1E)
            return FALSE;
        if (category == 1)
            return TRUE;
    }
    if (slot >= 0 && slot < 3) {
        InvActor* right = m_slots[slot].right;
        if (right != NULL && IsPairable(item) && right->m_id == item->m_id)
            return TRUE;
    }
    return FALSE;
}

// Puts an item into the first slot it pairs with (left hand), else into the
// first free right hand (counted), else - with useSpare - into the spare slot 3
// after warning three times. Returns the slot, -1 when not stored.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},{0x41000000|0x41100000|0x41200000|0x41300000|0},{0|1|2|0x100|0xFFFFFF01}
// PON_TEST: ret=int seeds=512 use=slots,items,fx,gp execute=0x0003B167,0x0003B13B
PON_FUNC(0x0003B1C0) s32 Inventory::setInventoryItemAtNextEmptySlot(InvActor* owner, InvActor* item, u8 useSpare) {
    if (owner == NULL || item == NULL)
        return -1;
    s32 result = -1;
    s32 i;
    for (i = 0; i < 3; i++) {
        if (CanPairWith(i, item)) {
            m_slots[i].left = item;
            result = i;
            goto stored;
        }
    }
    for (i = 0; i < 3; i++) {
        if (m_slots[i].right == NULL) {
            m_slots[i].right = item;
            m_count++;
            result = i;
            goto stored;
        }
    }
    if (!useSpare)
        return result;
    for (i = 3; i != 0; i--)
        RimTrace("Warning Inventory::setInventoryItemAtNextEmptySlot -- reached \"empty\" slot code!\n");
    m_slots[3].right = item;
    result = 3;
stored:
    Actor_Attach_000ABDDA(item, owner, 0);
    if (result != -1 && Inventory_IsPlayer(owner))
        Hud_Refresh_0013D21D();
    return result;
}

// PON_TEST: conv=thiscall ret=bool
PON_FUNC(0x0003B26F) bool Inventory::Init() {
    m_31 = 0;
    m_2C = NULL;
    for (s32 i = 0; i < 4; i++) {
        m_slots[i].left = NULL;
        m_slots[i].right = NULL;
    }
    m_lastLeft = NULL;
    m_lastRight = NULL;
    m_30 = 0;
    m_count = 0;
    return true;
}

// The last item RemoveItem took out of a hand (0 = right, 1 = left).
// PON_TEST: conv=thiscall args={0|1|2|-1} ret=ptr
PON_FUNC(0x0003B295) InvActor* Inventory::GetLastRemoved(s32 hand) {
    if (hand == 0)
        return m_lastRight;
    if (hand == 1)
        return m_lastLeft;
    return NULL;
}

// PON_TEST: conv=thiscall args={0|1|2|-1} ret=bool
PON_FUNC(0x0003B2B2) bool Inventory::ClearLastRemoved(s32 hand) {
    if (hand == 0) {
        m_lastRight = NULL;
        return true;
    }
    if (hand == 1) {
        m_lastLeft = NULL;
        return true;
    }
    return false;
}

// Closes gaps: every slot (0-2) without a right item is overwritten by the
// slots after it and slot 2 is cleared. A gap followed by another gap is not
// revisited, so one gap may remain.
// PON_TEST: conv=thiscall ret=void seeds=256 use=slots
PON_FUNC(0x0003B2D4) void Inventory::Compact() {
    for (s32 i = 0; i < 3; i++) {
        if (m_slots[i].right == NULL) {
            for (s32 j = i; j < 2; j++) {
                m_slots[j].right = m_slots[j + 1].right;
                m_slots[j].left = m_slots[j + 1].left;
            }
            m_slots[2].right = NULL;
            m_slots[2].left = NULL;
        }
    }
}

// Releases the spare slot's items when the owner's AI allows it (its +0x5D4 has
// bit 0x200 or 0x400000, or +0x680/+0x684 are both 0).
// PON_TEST: conv=thiscall this={0x4F000100|0x4F000100|0x4F000100|0} args=ptr ret=void seeds=256
// PON_TEST: poke=0x40000278:{0x44000000|0x44000000|0x44000000|0} poke=0x440005D4:{0|0|0x200|0x400000|1|0x400200}
// PON_TEST: poke=0x44000680:{0|1|0} poke=0x44000684:{0|0|1}
// PON_TEST: poke=0x4F000118:{0|0x41000000} poke=0x4F00011C:{0|0x41100000}
PON_FUNC(0x0003B31F) void Inventory::ReleaseSpare(InvActor* owner) {
    if (Inventory_Opaque(this) == NULL)
        return;
    InvActorAI* ai = owner->m_ai;
    if (ai == NULL)
        return;
    if ((ai->m_5D4 & 0x400200) == 0 && (ai->m_684 != 0 || ai->m_680 != 0))
        return;
    InvActor* item = m_slots[3].right;
    if (item != NULL) {
        Item_Release_000B4F79(item);
        item->m_flags88 |= 0x40000000;
        m_slots[3].right = NULL;
    }
    item = m_slots[3].left;
    if (item != NULL) {
        Item_Release_000B4F79(item);
        item->m_flags88 |= 0x40000000;
        m_slots[3].left = NULL;
    }
}

// The item's weaponFX, else that of its +0x3FC actor. `this` is not used.
// PON_TEST: conv=thiscall args={0x41000000|0x41100000|0x41200000|0x41300000} ret=ptr use=items
PON_FUNC(0x0003B38F) InvWeaponFX* Inventory::GetWeaponFX(InvActor* item) {
    InvWeaponFX* fx = item->m_weaponFX;
    if (fx == NULL) {
        if (item->m_3FC != NULL)
            fx = item->m_3FC->m_weaponFX;
        else
            fx = NULL;
    }
    return fx;
}

// Stores an item in the first free right hand of slots 0-2; with all three
// taken it replaces the slot of the lowest rank below 1 (slot 0 if none) that
// is not in the player's right hand, dropping both of its items.
// PON_TEST: conv=thiscall args=ptr,{0x41000000|0x41100000|0x41200000|0x41300000} ret=void seeds=512
// PON_TEST: use=slots,items,fx,gp
// PON_TEST: poke=0x4F000104:{0|0x41000000|0x41100000|0x41300000|0x41300000}
// PON_TEST: poke=0x4F00010C:{0|0x41000000|0x41100000|0x41200000|0x41100000|0x41200000}
// PON_TEST: poke=0x4F000114:{0|0x41000000|0x41100000|0x41200000|0x41300000|0x41200000}
PON_FUNC(0x0003B3B4) void Inventory::AddItem(InvActor* owner, InvActor* item) {
    s32 i;
    for (i = 0; i < 3; i++) {
        if (m_slots[i].right == NULL) {
            m_slots[i].right = item;
            goto stored;
        }
    }
    {
        s32 bestRank = 1;
        s32 best = 0;
        for (i = 0; i < 3; i++) {
            InvActor* right = m_slots[i].right;
            InvWeaponFX* fx = right->m_weaponFX;
            if (fx != NULL) {
                s32 rank = fx->m_126;
                if (rank < bestRank) {
                    InvActor* player = (InvActor*)g_gamePointers->playerActor;
                    if (player != NULL && player->m_rightWeapon != right) {
                        best = i;
                        bestRank = rank;
                    }
                }
            }
        }
        InventorySlot* slot = &m_slots[best];
        if (slot->right != NULL) {
            Actor_Attach_000ABDDA(slot->right, NULL, 0);
            slot->right->m_094 = -1;
            slot->right->m_098 = -1.0f;
        }
        if (slot->left != NULL) {
            Actor_Attach_000ABDDA(slot->left, NULL, 0);
            slot->left->m_094 = -1;
            slot->left->m_098 = -1.0f;
        }
        slot->right = item;
        slot->left = NULL;
    }
stored:
    Actor_Attach_000ABDDA(item, owner, 0);
    m_count++;
    if (Inventory_IsPlayer(owner))
        Hud_Refresh_0013D21D();
}

// Takes an item out of slots 0-3. Without keepPair the slot is emptied (a right
// item takes its left partner with it); with keepPair the partner stays (as the
// right item). The player's inventory remembers the item left in the slot (+0x2C).
// reselect: compact and queue the best slot's items for the hands (with
// keepPair == 1 only items of rank above 0); drop == 1: detach the removed
// items. Note: keepPair/drop are compared with 1 there, but tested for non-zero
// before.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},{0x41000000|0x41100000|0x41200000|0x41300000|0},{0|1|2|0x100},{0|1|2},{0|1|2|0x101}
// PON_TEST: ret=bool seeds=1024 use=slots,items,fx,gp,player execute=0x0003B2D4,0x0003B0A8,0x0003B38F
PON_FUNC(0x0003B4D0) bool Inventory::RemoveItem(InvActor* owner, InvActor* item, u8 reselect, u8 drop, u8 keepPair) {
    if (owner == NULL || item == NULL)
        return false;
    InvActor* partner = NULL;     // dropped with the item
    InvActor* remaining = NULL;   // left in the slot
    s32 i;
    for (i = 0; i < 4; i++) {
        InventorySlot* slot = &m_slots[i];
        if (slot->right == item) {
            if (!keepPair) {
                slot->right = NULL;
                m_lastRight = item;
                partner = slot->left;
                m_lastLeft = partner;
                slot->left = NULL;
            } else {
                slot->right = slot->left;
                slot->left = NULL;
                m_lastRight = item;
                remaining = slot->right;
            }
            goto removed;
        }
        if (slot->left == item) {
            slot->left = NULL;
            m_lastLeft = item;
            if (keepPair) {
                remaining = slot->right;
            } else {
                m_lastRight = slot->right;
                slot->right = NULL;
            }
            goto removed;
        }
    }
    return false;

removed:
    if (Inventory_IsPlayer(owner))
        g_invPlayer_002CF220->m_inventory->m_2C = remaining;
    if (i != 3 && remaining == NULL)
        m_count--;
    if (reselect) {
        InvActor* right = NULL;
        InvActor* left = NULL;
        if (m_count > 0) {
            Compact();
            InventorySlot* best = &m_slots[BestRankedSlot()];
            right = best->right;
            left = best->left;
        }
        if (keepPair == 1) {
            if (right != NULL && right->m_weaponFX != NULL && right->m_weaponFX->m_126 > 0)
                Actor_QueueWeapon_000B4F02(owner, right, 1);
            if (left != NULL && left->m_weaponFX != NULL && left->m_weaponFX->m_126 > 0)
                Actor_QueueWeapon_000B4F02(owner, left, 0);
        } else {
            Actor_QueueWeapon_000B4F02(owner, right, 1);
            Actor_QueueWeapon_000B4F02(owner, left, 0);
        }
    }
    if (drop == 1) {
        Actor_Attach_000ABDDA(item, NULL, 0);
        item->m_094 = -1;
        item->m_098 = -1.0f;
        if (partner != NULL) {
            Actor_Attach_000ABDDA(partner, NULL, 0);
            partner->m_094 = -1;
            partner->m_098 = -1.0f;
        }
    }
    if (Inventory_IsPlayer(owner))
        Hud_Refresh_0013D21D();
    return true;
}
