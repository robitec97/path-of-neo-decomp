// SX2BroadPhaseBorder.cpp - the edge of the physical world (0x000FAFA1-0x000FB6F9).
//
// No __FILE__ string: the file name follows the class (hypothesis). Bounds: its
// .rdata starts at the per-file FLT_EPSILON/FLT_MAX/pi copies (0x0029EBD8), then
// the vftables of hkWorldDeletionListener and hkPhantomOverlapListener (first
// needed here), the messages and the class's three vftables; the code starts
// with an out-of-line operator delete only this file's exception handlers use
// and ends with the destructor (SX2BuoyancyAction.cpp's .rdata begins at
// 0x0029ED74). See SX2BroadPhaseBorder.h.
#define HK_EMIT_BORDER_COPIES   // ~hkWorldDeletionListener (0x000FAFBB)
#include "Matrix/Shared/havok/SX2BroadPhaseBorder.h"

#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"

// The fields of DebugSettings (GamePointers.h) this file uses.
struct DebugSettingsBorderView {
    u8 m_000[0xB0];
    s32 m_0B0;       // 0x0B0: no actor is killed by the border while set
    u8 m_0B4[0xD4 - 0xB4];
    s32 m_0D4;       // 0x0D4 and 0x2C8: cleared around the kill (hypothesis: invulnerability flags)
    u8 m_0D8[0x2C8 - 0xD8];
    s32 m_2C8;
};
PON_OFFSET(DebugSettingsBorderView, m_0D4, 0xD4);
PON_OFFSET(DebugSettingsBorderView, m_2C8, 0x2C8);

// The level object behind a rigid body (SX2RigidBody::GetLoadedObject).
struct SX2LoadedObjectView {
    u8 m_00[0x50];
    u8 m_flags50;        // 0x50: bit 0x80 set when it touched the border
    u8 m_51[0x6C - 0x51];
    const u8* m_6C;      // 0x6C: record whose +4 is the object's name
    u8 m_70[0x80 - 0x70];
    s32* m_80;           // 0x80: 0 = (hypothesis) not loaded, -1 = already deleted
};
PON_OFFSET(SX2LoadedObjectView, m_80, 0x80);

// A running NIM script (gameRimExeAI.cpp's g_nimRim_0030F780): no kills meanwhile.
extern void* g_nimRim_0030F780;
PON_REF(0x0030F780, &g_nimRim_0030F780);
// Hurts an actor's AI by *amount; the float it returns in ST0 is dropped
// (gameRimExeTrigger.cpp's declaration, with the AI as void*).
f32 Actor_Hurt_000B65AB(s32 type, void* ai, s32* amount);
PON_REF(0x000B65AB, &Actor_Hurt_000B65AB);
extern s32 g_hurtType_002D0668;
PON_REF(0x002D0668, &g_hurtType_002D0668);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4D000000

// Out-of-line class operator delete of memory class 0x2C (phantoms), called
// only by the constructor's exception handlers.
// PON_TEST: args=ptr ret=void use=mem poke=0x40000104:{0x90|0x94}
PON_FUNC(0x000FAFA1) void hkPhantom_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, HK_MEMCLASS_PHANTOM);
}

// The world is going away: stop listening and drop the listener's reference.
// `this` is the hkWorldDeletionListener part (+8): the border is at 0x4F0000F8,
// its physics manager (0x40800100) at this + 8.
// PON_TEST: conv=thiscall args=ptr ret=void
// PON_TEST: poke=0x4F000108:0x40800100 poke=0x40800110:0x40900100 poke=0x4F0000F8:0x0029ED70
// PON_TEST: poke=0x4F0000FC:{0x00010014|0x00020014}
PON_FUNC(0x000FAFDF) void SX2BroadPhaseBorder::worldDeletedCallback(hkWorld*) {
    m_physics->m_world->removeWorldDeletionListener_001A6AE0(this);
    removeReference();
}

// Something entered a border phantom. `this` is the hkPhantomOverlapListener
// part (+0xC; the physics manager 0x40800100 is at this + 4); the event
// (0x40000100) points at the collidable (0x40100100), whose owner (0x40200100)
// is a rigid body (real SX2ActorBody vftable; slots 11 and 12 stubbed) or a
// phantom (collision filter info at +0x28), by the collidable's type.
// PON_FIXTURE event: poke=0x40000104:0x40100100 poke=0x40100120:{0x40200100|0x40200100|0}
// PON_FIXTURE event: poke=0x40200100:0x0029EA34 poke=0x40200128:{9|11|3}
// PON_FIXTURE event: poke=0x4F000104:0x40800100 poke=0x0030F780:{0|0|0|0x40A00100}
// PON_TEST: conv=thiscall args=0x40000100 ret=void seeds=128 use=event poke=0x40100118:{1|1|1|1|2|2|0}
// PON_TEST: stub=0x000187A3:{0x40400100|0x40400100|0} stub=0x000FA17D:{0x40500100|0}
// PON_TEST: poke=0x40400150:{0|0x80|0x41} poke=0x40400180:0x40600100 poke=0x40600100:{0|5|-1}
// PON_TEST: poke=0x4040016C:0x40700100 poke=0x40500244:0x40700200
// PON_TEST: out=0x000FA412:0:{0x40B00100|0x40B00100|0} poke=0x40B00194:{2|1|5|0x80000000}
// PON_TEST: poke=0x40B00278:0x40C00100 poke=0x002EF594:0x40D00000
// PON_TEST: poke=0x40D000B0:{0|0|1} poke=0x40D000D4:{7|1} poke=0x40D002C8:{3|0}
PON_FUNC(0x000FB00F) void SX2BroadPhaseBorder::collidableAddedCallback(const hkCollidableAddedEvent& event) {
    hkCollidable* collidable = event.m_collidable;
    SX2RigidBody* body = (SX2RigidBody*)hkGetRigidBody(collidable);
    if (body) {
        SX2LoadedObjectView* object = (SX2LoadedObjectView*)body->GetLoadedObject();
        if (object) {
            object->m_flags50 |= 0x80;
            if (*object->m_80 != 0) {
                RimTrace("%s loaded object fell out of the physical world.\n", object->m_6C + 4);
                if (*object->m_80 == -1) {
                    RimTrace("Already deleted object overlapping broad-phase border, should be ok.\n");
                    return;
                }
            }
            m_physics->RemoveLoadedObject_001043ED(object, 1);
        } else if (body->GetActor()) {
            RimTrace("%s actor fell out of the physical world.\n", body->GetActor()->m_144 + 4);
            m_physics->RemoveRigidBody_00104304(body);
        } else {
            RimTrace("Rigid body overlapping broad-phase border, probably a ragdoll body these should be "
                     "cleaned up somewhere else.\n");
        }
        return;
    }
    hkPhantom* phantom = hkGetPhantom(collidable);
    if (!phantom)
        return;
    SX2ActorPhysicsView* actor = (SX2ActorPhysicsView*)phantom->getProperty(SX2_PHANTOM_ACTOR_PROPERTY).m_data;
    if (actor) {
        if (actor->m_094 > 1 && !g_nimRim_0030F780 && !g_debugSettings->m_0B0) {
            DebugSettingsBorderView* settings = (DebugSettingsBorderView*)g_debugSettings;
            s32 amount = 100000;
            s32 saved2C8 = settings->m_2C8;
            s32 savedD4 = settings->m_0D4;
            settings->m_0D4 = 0;
            ((DebugSettingsBorderView*)g_debugSettings)->m_2C8 = 0;
            Actor_Hurt_000B65AB(g_hurtType_002D0668, actor->m_ai, &amount);
            ((DebugSettingsBorderView*)g_debugSettings)->m_0D4 = savedD4;
            ((DebugSettingsBorderView*)g_debugSettings)->m_2C8 = saved2C8;
        }
    } else if (phantom->m_collidable.m_collisionFilterInfo == 9 || phantom->m_collidable.m_collisionFilterInfo == 11) {
        RimTrace("Spacewarp / Levitate region overlapping edge of world.\n");
    }
}

// The construction info's destructor: frees the properties array unless its
// storage is not owned. Called, never inlined (also by other files).
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F00010C:0x4D200000 poke=0x4F000114:{0|1|4|0x80000004|0x7FFFFFFF}
PON_FUNC(0x000FB18E) hkAabbPhantomCinfo::~hkAabbPhantomCinfo() {
    if (m_properties.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_properties.m_data, (m_properties.m_capacityAndFlags & 0x7FFFFFFF) * 8,
                                             HK_MEMCLASS_ARRAY);
}

static inline void hkVector4_set(hkVector4& v, f32 x, f32 y, f32 z) {
    v.m_quad = (hkQuadReal){x, y, z, 0.0f};
}

// One border phantom: listened to by the border, added to the world (which
// keeps the reference).
static inline void AddBorderPhantom(hkWorld* world, const hkAabbPhantomCinfo& info, hkPhantomOverlapListener* listener) {
    hkAabbPhantom* phantom = new hkAabbPhantom(&info);
    phantom->addPhantomOverlapListener_001AC1A0(listener);
    world->addPhantom_001A8BE0(phantom)->removeReference();
}

// Registers with the world (which keeps a reference) and puts a flat phantom
// on each face of the broad phase: +x, -x, +y, -y, +z, -z.
// PON_TEST: conv=thiscall args=0x40800100 ret=ptr seeds=64 use=mem poke=0x40800110:0x40900100
// PON_TEST: poke=0x40900310:{0xC4800000|0xC2C80001} poke=0x40900314:{0xC3000000|0x3F800000}
// PON_TEST: poke=0x40900318:{0xC4FA0000|0x40490FDB} poke=0x4090031C:{0|0x7FC00000}
// PON_TEST: poke=0x40900320:{0x44800000|0x42C80001} poke=0x40900324:{0x43800000|0x41200000}
// PON_TEST: poke=0x40900328:{0x44FA0000|0x47C35000} poke=0x4090032C:{0x3F800000|0}
// PON_TEST: stub=0x001A8BE0:{0x4D100000|0x4D110000|0x4D120000|0x4D130000|0x4D140000|0x4D150000}
// PON_TEST: poke=0x4D100000:0x0029EACC poke=0x4D100004:{0x00010090|0x00020090} poke=0x4D110000:0x0029EACC
// PON_TEST: poke=0x4D110004:0x00010090 poke=0x4D120000:0x0029EACC poke=0x4D120004:0x00010090
// PON_TEST: poke=0x4D130000:0x0029EACC poke=0x4D130004:0x00010090 poke=0x4D140000:0x0029EACC
// PON_TEST: poke=0x4D140004:0x00010090 poke=0x4D150000:0x0029EACC poke=0x4D150004:{0x00010090|0x00030090}
// PON_TEST: execute=0x001AC0D0 execute=0x001B32A0 execute=0x001AFAC0 deref=0x001ABF00:0:64
PON_FUNC(0x000FB1B3) SX2BroadPhaseBorder::SX2BroadPhaseBorder(SX2Physics* physics) : m_physics(physics) {
    addReference();
    hkWorld* world = physics->m_world;
    world->addWorldDeletionListener_001A7110(this);
    hkAabbPhantomCinfo info;
    info.m_00 = 1;
    hkVector4 min = world->m_broadPhaseMin;
    hkVector4 max = world->m_broadPhaseMax;
    f32 x0 = min.m_quad[0], y0 = min.m_quad[1], z0 = min.m_quad[2];
    f32 x1 = max.m_quad[0], y1 = max.m_quad[1], z1 = max.m_quad[2];

    hkVector4_set(info.m_aabbMin, x1, y0, z0);
    hkVector4_set(info.m_aabbMax, x1, y1, z1);
    AddBorderPhantom(world, info, this);
    hkVector4_set(info.m_aabbMin, x0, y0, z0);
    hkVector4_set(info.m_aabbMax, x0, y1, z1);
    AddBorderPhantom(world, info, this);
    hkVector4_set(info.m_aabbMin, x0, y1, z0);
    hkVector4_set(info.m_aabbMax, x1, y1, z1);
    AddBorderPhantom(world, info, this);
    hkVector4_set(info.m_aabbMin, x0, y0, z0);
    hkVector4_set(info.m_aabbMax, x1, y0, z1);
    AddBorderPhantom(world, info, this);
    hkVector4_set(info.m_aabbMin, x0, y0, z1);
    hkVector4_set(info.m_aabbMax, x1, y1, z1);
    AddBorderPhantom(world, info, this);
    hkVector4_set(info.m_aabbMin, x0, y0, z0);
    hkVector4_set(info.m_aabbMax, x1, y1, z0);
    AddBorderPhantom(world, info, this);
}

// Slot 0 of the hkWorldDeletionListener vftable (0x0029ED64): this -= 8, then
// the deleting destructor (written out: clang's thunk inlines a vector deleting
// destructor).
void* __thiscall SX2BroadPhaseBorder_DeletingDtor_000FB6BA(SX2BroadPhaseBorder* self, u32 flags);
PON_REF(0x000FB6BA, &SX2BroadPhaseBorder_DeletingDtor_000FB6BA);
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x000FB6B2) void* __thiscall SX2BroadPhaseBorder_ListenerDeletingDtor(hkWorldDeletionListener* listener,
                                                                              u32 flags) {
    return SX2BroadPhaseBorder_DeletingDtor_000FB6BA((SX2BroadPhaseBorder*)((u8*)listener - 8), flags);
}

// Only the base parts' vftables are restored (no own state to release).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FB6E2) SX2BroadPhaseBorder::~SX2BroadPhaseBorder() {}
// 0x000FB6BA is the scalar deleting destructor; 0x000FAFBB / 0x000FAFC2 are
// hkWorldDeletionListener's destructor and deleting destructor
// (config/generated_functions.d).
