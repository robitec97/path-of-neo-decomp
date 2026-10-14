// SX2ObjHeaderBody.cpp - the rigid body of a level object (RTTI SX2ObjHeaderBody,
// vftable 0x0029FB64): 0x0010D060-0x0010D950.
//
// No __FILE__ string; .rdata: Havok's constant triple 0x0029FB54, the vftable,
// the impact message 0x0029FBBC; the next triple (0x0029FBFC) starts the
// SXRigidBody sound file (code 0x0010D951). Functions are 16-byte aligned (the
// other havok files are not). The file name follows the RTTI class (hypothesis).
#include "Matrix/Shared/havok/SX2ObjHeaderBody.h"
#include "Matrix/Shared/havok/SX2PhysicsLib.h"
#include "unknown/RimTrace.h"
#include "unknown/GamePointers.h"

// ---- other files and the library -----------------------------------------------------------
Mat4 HavokMatrixToGame_0010A87D(const Mat4* m);   // HavokConvert.cpp (returned through the hidden pointer)
PON_REF(0x0010A87D, &HavokMatrixToGame_0010A87D);
void __thiscall hkEntity_removeActivationListener_001A6310(hkEntity* entity, SX2EntityActivationListener* listener);
PON_REF(0x001A6310, &hkEntity_removeActivationListener_001A6310);
// The NoisePilot3 sound engine (0x002EA6D8, created on demand by NP3New<CNP3>).
struct ObjSoundEngine {
    s32 Play_000CB7B3(s32 id, s32 kind, void (*callback)(s32, s32, s32, SX2ObjHeaderBody*), SX2ObjHeaderBody* user,
                      s32 a5, s32* handle);
    s32 Stop_000CB2B9(s32 handle, s32 kind, s32 a3, s32 a4, s32 a5);
    s32 Fn_000CABF9(s32 handle, s32 kind);
    void SetPosition_000CAF7C(s32 handle, s32 kind, f32 x, f32 y, f32 z);
};
PON_REF(0x000CB7B3, &ObjSoundEngine::Play_000CB7B3);
PON_REF(0x000CB2B9, &ObjSoundEngine::Stop_000CB2B9);
PON_REF(0x000CABF9, &ObjSoundEngine::Fn_000CABF9);
PON_REF(0x000CAF7C, &ObjSoundEngine::SetPosition_000CAF7C);
extern ObjSoundEngine* g_objSound_002EA6D8;
PON_REF(0x002EA6D8, &g_objSound_002EA6D8);
void NP3New_CNP3_00022B83(ObjSoundEngine** instance, u32 count);
PON_REF(0x00022B83, &NP3New_CNP3_00022B83);
// The object impact sounds (SX2Game.cpp loads them): 0x50 bytes each.
struct ObjImpactSound {
    s32 m_key;          // 0x00: the object definition's +0x4C
    u8 m_04[2];
    s16 m_sound;        // 0x06: -1 = none
    u8 m_08[0x50 - 0x08];
};
PON_SIZE(ObjImpactSound, 0x50);
extern ObjImpactSound* g_objectImpactSounds_0030BF68;
PON_REF(0x0030BF68, &g_objectImpactSounds_0030BF68);
extern u32 g_objectImpactSoundsCount_0030BF6C;
PON_REF(0x0030BF6C, &g_objectImpactSoundsCount_0030BF6C);
// The sector of a level object: particle emitters and sounds attached to objects.
struct ObjEmitter {
    void Stop_0013054B(s32 force);   // PfxEmitter::Stop (ParticleEffect.cpp)
};
PON_REF(0x0013054B, &ObjEmitter::Stop_0013054B);
struct SX2ObjSectorEmitter {
    u8 m_00[2];
    u16 m_02;                       // 0x02: flags (bit 1 cleared, bit 2 set when the object breaks)
    u8 m_04[4];
    ObjEmitter* m_emitter;          // 0x08
    SX2ObjHeaderObject* m_object;   // 0x0C
    u8 m_10[0x58 - 0x10];
};
PON_SIZE(SX2ObjSectorEmitter, 0x58);
struct SX2ObjSectorSoundState {
    u8 m_00[0x0C];
    s32 m_0C;
};
struct SX2ObjSectorSound {
    u8 m_00[0x1C];
    SX2ObjHeaderObject* m_object;   // 0x1C
    SX2ObjSectorSoundState* m_20;   // 0x20
    u8 m_24[0x28 - 0x24];
};
PON_SIZE(SX2ObjSectorSound, 0x28);
struct SX2ObjSector {
    u32 m_flags;                    // 0x00
    u8 m_04[0x38 - 0x04];
    s32 m_numSounds;                // 0x38
    s32 m_numEmitters;              // 0x3C
    u8 m_40[0x8C - 0x40];
    SX2ObjSectorSound* m_sounds;    // 0x8C
    SX2ObjSectorEmitter* m_emitters;    // 0x90
};
void Sector_RemoveEmitter_000C0C20(SX2ObjSector* sector, SX2ObjSectorEmitter* emitter);
PON_REF(0x000C0C20, &Sector_RemoveEmitter_000C0C20);
void Sector_StopSound_000C0B2C(SX2ObjSectorSound* sound, s32 force);
PON_REF(0x000C0B2C, &Sector_StopSound_000C0B2C);
// The break sound (the next file).
void SX2ObjHeaderBody_PlayBreakSound_0010E492(SX2ObjHeaderBody* body);
PON_REF(0x0010E492, &SX2ObjHeaderBody_PlayBreakSound_0010E492);
// The debug switch of the impact message.
struct DebugSettingsObjView {
    u8 m_000[0x214];
    s32 m_214;
};

// ---- construction --------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,int ret=ptr
PON_FUNC(0x0010D060) SX2ObjHeaderBody::SX2ObjHeaderBody(const void* cinfo, u32 id) : SX2RigidBody(cinfo, 8) {
    m_D8 = 0;
    m_DC = 0;
    m_B4 = 0;
    m_D4 = 1;
    m_E0 = 0.0f;
    m_id = id;
    m_E4 = -1;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010D0C0) SX2ObjHeaderBody::~SX2ObjHeaderBody() {
    ;
}

// ---- the object follows the body -------------------------------------------------------------
// The object's matrix from the body (centre moved back), its kept position
// (unless its placement says otherwise) and the members of its group (kind 4)
// placed relative to it. Counts the break delay down.
// PON_FIXTURE obj: poke=0x4F000114:0x40100100 poke=0x4F0001C4:0x40200100 poke=0x4F0001B4:{0|1|5}
// PON_FIXTURE obj: poke=0x4F0001B8:{0x41200000|0} poke=0x4F0001BC:0x3F800000 poke=0x4F0001C0:0xC0A00000
// PON_FIXTURE obj: poke=0x40200164:{0|0x40300100} poke=0x4030014C:{0|0x40400100} poke=0x4040010C:{0x40|0x80|0}
// PON_FIXTURE obj: poke=0x40200180:{0|0x40500100} poke=0x40500128:{0|0x40600100} poke=0x40600180:{0x40700100|0}
// PON_FIXTURE obj: poke=0x4070012C:{0x40800100|0} poke=0x40800180:0x40900100 poke=0x4090012C:0
// PON_FIXTURE obj: poke=0x40600164:0x40A00100 poke=0x40800164:0x40A00100
// PON_FIXTURE obj: stub=0x0010330F:{4|3|4} execute=0x0011012B execute=0x0010A87D execute=0x001101ED
// PON_FIXTURE obj: execute=0x001123B0 execute=0x00110252
// PON_TEST: conv=thiscall ret=void use=obj
// PON_TEST: out=0x001116DA:1:{0x3F800000|0} out=0x001116DA:1@4:0x40000000 out=0x001116DA:1@8:{0xC0400000|0x3F000000}
PON_FUNC(0x0010D0D0) void SX2ObjHeaderBody::vf05() {
    s32 left = (s32)m_B4 - 1;
    m_B4 = left > 0 ? left : 0;
    SX2ObjHeaderObject* obj = m_object;
    ((const hkTransform*)(m_collidable.m_motion + 0x20))->get4x4ColumnMajor_001B6710(obj->m_matrix.m);
    obj->m_matrix = HavokMatrixToGame_0010A87D(&obj->m_matrix);
    Vec3 off;
    Mat4_RotateVector(&m_centre, &off, &m_object->m_matrix);
    m_object->m_matrix.m[12] = m_object->m_matrix.m[12] - off.x;
    m_object->m_matrix.m[13] = m_object->m_matrix.m[13] - off.y;
    m_object->m_matrix.m[14] = m_object->m_matrix.m[14] - off.z;
    obj = m_object;
    SX2ObjHeaderPlacement* placement = obj->m_placement;
    if (placement == NULL || placement->m_4C == NULL || !(placement->m_4C->m_0C & 0xC0)) {
        const u32* p = (const u32*)&obj->m_matrix.m[12];
        ((u32*)&obj->m_lastPosition)[0] = p[0];
        ((u32*)&m_object->m_lastPosition)[1] = ((const u32*)&m_object->m_matrix.m[12])[1];
        ((u32*)&m_object->m_lastPosition)[2] = ((const u32*)&m_object->m_matrix.m[12])[2];
    }
    SX2PhysicsRecord* record = m_object->m_record;
    if (record != NULL) {
        SX2ObjHeaderObject* o = (SX2ObjHeaderObject*)record->m_group;
        while (o != NULL) {
            SX2PhysicsRecord* r = o->m_record;
            if (r == NULL)
                break;
            if (SX2PhysicsRecord_GetKind(r) == 4) {
                Mat4 packed;
                packed.SetPacked(&o->m_placement->m_packed);
                o->m_matrix.SetProduct(&packed, &m_object->m_matrix);
                u32 x = ((const u32*)&o->m_matrix.m[12])[0];
                u32 y = ((const u32*)&o->m_matrix.m[12])[1];
                u32 z = ((const u32*)&o->m_matrix.m[12])[2];
                ((u32*)&o->m_lastPosition)[0] = x;
                ((u32*)&o->m_lastPosition)[1] = y;
                ((u32*)&o->m_lastPosition)[2] = z;
            }
            o = (SX2ObjHeaderObject*)r->m_next;
        }
    }
}

// Slot 6 (the body leaves the world): no longer levitated, then an object
// flagged 2 is removed (unless flagged 8, which is cleared instead) and, unless
// flagged 0x10, reset for its next appearance.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F0001D8:{0|1|2} poke=0x400001F4:0x40300100
// PON_TEST: poke=0x4F0001C4:0x40200100 poke=0x40200180:0x40400100
// PON_TEST: poke=0x40400120:{0x40000000|0x41200000|0x41900000|0x40400000|0|0x41A00000}
// PON_TEST: stub=0x001043ED:0 poke=0x40200150:{0xFFFFFFFF|0x00400001}
PON_FUNC(0x0010D670) void SX2ObjHeaderBody::vf06(SX2Physics* physics) {
    if (m_D8 != 0) {
        m_D8 = 0;
        hkEntity_removeActivationListener_001A6310(this, physics->m_activationListener);
    }
    SX2ObjHeaderObject* obj = m_object;
    s32 flags = (s32)obj->m_record->m_flags;
    if (flags & 2) {
        if (flags & 8) {
            SX2PhysicsRecord* record = obj->m_record;
            record->m_flags = (f32)((s32)record->m_flags & ~8);
            return;
        }
        physics->RemoveLoadedObject_001043ED(obj, 1);
        if (!((s32)m_object->m_record->m_flags & 0x10)) {
            m_object->m_flags &= ~0x400000;
            m_object->m_76 = 0;
            m_object->m_77 = 0x1E;
        }
    }
}

// Slot 8: an impact breaks the object when it is faster than the object's
// break speed (record +0x10, none when not positive) and at least 0.99; not
// while the break delay runs.
// PON_TEST: conv=thiscall args=int,{0x3F7D70A4|0x3F7D70A3|0x41200000|0x40A00000|0x7FC00000} ret=bool
// PON_TEST: poke=0x4F0001C4:0x40200100 poke=0x40200180:{0x40400100|0x40400100|0} poke=0x4F0001B4:{0|0|3}
// PON_TEST: poke=0x40400110:{0x40C00000|0|0xBF800000|0x3F800000} poke=0x002EF594:0x40500100
// PON_TEST: poke=0x40500314:{0|0|1} poke=0x4020016C:0x40600100 stub=0x0010330F:{0|4}
PON_FUNC(0x0010D220) bool SX2ObjHeaderBody::vf08(s32 a, s32 speedBits) {
    f32 speed = __builtin_bit_cast(f32, speedBits);
    if (0.99f > speed)
        return false;
    SX2PhysicsRecord* record = m_object->m_record;
    if (record == NULL)
        return false;
    SX2PhysicsRecord_GetKind(record);
    if (m_B4 != 0)
        return false;
    SX2ObjHeaderObject* obj = m_object;
    f32 breakSpeed = obj->m_record->m_10;
    if (((DebugSettingsObjView*)g_debugSettings)->m_214 != 0)
        RimTrace("impactspeed on object %s was %.2f, needed breakspeed was %.2f\n", (const char*)obj->m_def + 4,
                 (double)speed, (double)breakSpeed);
    if (breakSpeed > 0.0f && speed > breakSpeed)
        return true;
    return false;
}

// Slot 9: the object breaks apart. Its matrix follows the body once more; each
// group member of kind 3 gets a body of its own (break delay 60) pushed with
// the velocity of the old body at its position (times its mass and 1.25),
// members of kind 4 are flagged broken; the break sound plays unless the
// object was broken already; the sector's emitters and sounds on the object
// stop, and the object's body goes.
// PON_FIXTURE brk: poke=0x0030BF68:0 stub=0x000C089E:{0x40B00100|0x40B00100|0} poke=0x40B00190:{0|0x40C00100}
// PON_FIXTURE brk: poke=0x40B0013C:{0|1|2} poke=0x40C0010C:{0x40200100|0} poke=0x40C00108:{0|0x40D00100}
// PON_FIXTURE brk: poke=0x40C00164:0x40200100 poke=0x40C00160:0x40E00100 poke=0x40B0018C:{0|0x40F00100}
// PON_FIXTURE brk: poke=0x40B00138:{0|1|2} poke=0x40F0011C:{0x40200100|0} poke=0x40F00120:{0x41000100|0}
// PON_FIXTURE brk: poke=0x40F00144:0x40200100 poke=0x40F00148:0x41000100 poke=0x4100010C:{0xFFFFFFFF|3}
// PON_FIXTURE brk: poke=0x40200150:{0x80|0x1000|0} poke=0x00000038:0 poke=0x0000003C:0 poke=0x0000008C:0
// PON_FIXTURE brk: poke=0x00000090:0
// (A NULL sector reads no emitters or sounds: the words at 0x38 / 0x3C / 0x8C / 0x90 are 0.)
// PON_TEST: conv=thiscall args=0x41100100 ret=void use=obj,brk seeds=160
// PON_TEST: out=0x001116DA:1:{0x3F800000|0} out=0x001116DA:1@4:0x40000000 out=0x001116DA:1@8:{0xC0400000|0x3F000000}
// PON_TEST: stub=0x00108F0E:{0x41200100|0x41300100} poke=0x4120013C:0x41400100 poke=0x4130013C:0x41400100
// PON_TEST: poke=0x4140012C:{0x3E800000|0|0x40000000} poke=0x4F00013C:0x41500100 poke=0x41500100:0x4E100000
// PON_TEST: poke=0x4E100058:0x00182EE0 out=0x00182EE0:1:{0x3F800000|0x41200000} out=0x00182EE0:1@4:0xC0000000
// PON_TEST: out=0x00182EE0:1@8:{0|0x3F000000} poke=0x41400100:0x4E100000 poke=0x4E10005C:0x0016F10B
// PON_TEST: deref=0x0016F10B:0:12 stub=0x001A61F0:0x41600100 poke=0x41600100:{0|1} poke=0x41200144:{0|0x41700100}
// PON_TEST: poke=0x41300144:0x41700100 stub=0x001043ED:0
PON_FUNC(0x0010D2E0) void SX2ObjHeaderBody::vf09(s32 physicsArg) {
    SX2Physics* physics = (SX2Physics*)physicsArg;
    SX2ObjSector* sector = (SX2ObjSector*)Obj_GetSector_000C089E(m_object);
    SX2ObjHeaderObject* obj = m_object;
    ((const hkTransform*)(m_collidable.m_motion + 0x20))->get4x4ColumnMajor_001B6710(obj->m_matrix.m);
    obj->m_matrix = HavokMatrixToGame_0010A87D(&obj->m_matrix);
    Vec3 off;
    Mat4_RotateVector(&m_centre, &off, &obj->m_matrix);
    obj->m_matrix.m[12] = obj->m_matrix.m[12] - off.x;
    obj->m_matrix.m[13] = obj->m_matrix.m[13] - off.y;
    obj->m_matrix.m[14] = obj->m_matrix.m[14] - off.z;
    Mat4 inverse;
    inverse.SetInverse(&obj->m_matrix);
    SX2PhysicsRecord* record = m_object->m_record;
    if (record == NULL)
        return;
    SX2ObjSector* objectSector = (SX2ObjSector*)Obj_GetSector_000C089E(m_object);
    SX2ObjHeaderObject* o = (SX2ObjHeaderObject*)record->m_group;
    while (o != NULL) {
        SX2PhysicsRecord* r = o->m_record;
        if (r == NULL)
            break;
        switch (SX2PhysicsRecord_GetKind(r)) {
        case 3: {
            Mat4 packed;
            packed.SetPacked(&o->m_placement->m_packed);
            o->m_matrix.SetProduct(&packed, &obj->m_matrix);
            SX2ObjHeaderBody* body = physics->CreateObjectBody((SX2PhysicsObject*)o, 1);
            body->m_B4 = 0x3C;
            hkMotion* motion = body->m_motion;
            f32 invMass = motion->m_inertiaAndMassInv.m_quad[3];
            f32 mass = 0.0f;
            if (invMass != 0.0f)
                mass = 1.0f / invMass;
            hkVector4 velocity;
            m_motion->getPointVelocity(*(const hkVector4*)((const u8*)motion + 0xB0), velocity);
            velocity.m_quad[0] = velocity.m_quad[0] * mass * 1.25f;
            velocity.m_quad[1] = velocity.m_quad[1] * mass * 1.25f;
            velocity.m_quad[2] = velocity.m_quad[2] * mass * 1.25f;
            hkBool active;
            if (!*body->isActive_001A61F0(&active) && body->m_island != NULL)
                body->activate_001A6210();
            body->m_motion->applyLinearImpulse(velocity);
            o->m_flags &= ~0x1080;
            break;
        }
        case 4:
            o->m_flags = (o->m_flags & ~0x1000) | 0x80;
            break;
        }
        o = (SX2ObjHeaderObject*)r->m_next;
    }
    if (!(m_object->m_flags & 0x80))
        SX2ObjHeaderBody_PlayBreakSound_0010E492(this);
    m_object->m_flags |= 0x1080;
    if (objectSector != NULL)
        objectSector->m_flags |= 0x180000;
    SX2ObjSectorEmitter* emitter = sector->m_emitters;
    if (emitter != NULL) {
        for (s32 i = 0; i < sector->m_numEmitters; i++, emitter++) {
            if (emitter->m_object != NULL && emitter->m_object == m_object) {
                if (emitter->m_emitter == NULL) {
                    Sector_RemoveEmitter_000C0C20(sector, emitter);
                } else {
                    emitter->m_02 = (u16)((emitter->m_02 & 0xFFFD) | 4);
                    emitter->m_emitter->Stop_0013054B(1);
                    emitter->m_emitter = NULL;
                }
            }
        }
    }
    SX2ObjSectorSound* sound = sector->m_sounds;
    if (sound != NULL) {
        SX2ObjHeaderObject* self = m_object;
        for (s32 i = 0; i < sector->m_numSounds; i++, sound++) {
            if (sound->m_object != NULL && sound->m_object == self && sound->m_20 != NULL)
                Sector_StopSound_000C0B2C(sound, sound->m_20->m_0C == -1 ? 1 : 0);
        }
    }
    physics->RemoveLoadedObject_001043ED(m_object, 1);
}

// ---- small slots ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0010D630) void* SX2ObjHeaderBody::GetLoadedObject() {
    return m_object;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0010D640) s32 SX2ObjHeaderBody::vf15() {
    return m_id;
}

// PON_TEST: conv=thiscall args={0|0x80|0x1080|0x400000|0xFFFFFFFF} ret=bool poke=0x4F0001C4:0x40200100
// PON_TEST: poke=0x40200150:{0|0x80|0x1000|0x400080}
PON_FUNC(0x0010D650) bool SX2ObjHeaderBody::vf0F(s32 mask) {
    return (m_object->m_flags & mask) == 0;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F0001C4:0x40200100 poke=0x4020016C:0x40300100
// PON_TEST: poke=0x403001B8:0x40400100 poke=0x40400104:{0|0x40500100} poke=0x40500138:{7|0x123}
PON_FUNC(0x0010D710) s32 SX2ObjHeaderBody::vf11() {
    SX2ObjHeaderDefSound* sound = m_object->m_def->m_B8->m_04;
    if (sound != NULL)
        return sound->m_38;
    return 0;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F0001C4:0x40200100 poke=0x4020016C:0x40300100
PON_FUNC(0x0010D730) s32 SX2ObjHeaderBody::vf12() {
    return m_object->m_def->m_4C;
}

// The impact sound's event callback: event 9 (finished) forgets the handle.
// PON_TEST: args={9|8|0},int,int,ptr ret=void
PON_FUNC(0x0010D740) void SX2ObjHeaderBody::ImpactSoundEvent(s32 event, s32 a2, s32 a3, SX2ObjHeaderBody* body) {
    if (event == 9)
        body->m_E4 = -1;
}

// ---- the impact sound ------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=int poke=0x4F0001E4:{0xFFFFFFFF|3|0x55} poke=0x002EA6D8:{0|0x40100100}
PON_FUNC(0x0010D790) s32 SX2ObjHeaderBody::StopImpactSound() {
    if (m_E4 != -1) {
        if (g_objSound_002EA6D8 == NULL)
            NP3New_CNP3_00022B83(&g_objSound_002EA6D8, 0);
        ObjSoundEngine* sound = g_objSound_002EA6D8;
        sound->Stop_000CB2B9(m_E4, 2, 0, 0, 0);
        sound->Fn_000CABF9(m_E4, 2);
        m_E4 = -1;
    }
    return 1;
}

// Slot 16: a playing impact sound follows the body.
// PON_TEST: conv=thiscall ret=void poke=0x4F0001E4:{0xFFFFFFFF|3|0x55} poke=0x002EA6D8:{0|0x40100100}
// PON_TEST: poke=0x4F0001A4:{0xFFFFFFFF|4} poke=0x4F0001A8:{0xFFFFFFFF|9} execute=0x0010CFE7 execute=0x000FCA6A
// PON_TEST: poke=0x4F00013C:0x40200100 poke=0x402001B0:{0x3F800000|0xBF000000} poke=0x402001B4:0x40000000
// PON_TEST: poke=0x402001B8:{0|0x41200000} execute=0x0010CEC2
PON_FUNC(0x0010D800) void SX2ObjHeaderBody::vf10() {
    if (m_E4 != -1) {
        Vec3 p = GetPosition();
        if (g_objSound_002EA6D8 == NULL)
            NP3New_CNP3_00022B83(&g_objSound_002EA6D8, 0);
        g_objSound_002EA6D8->SetPosition_000CAF7C(m_E4, 2, p.x, p.y, p.z);
    }
    SX2RigidBody::vf10();
}

// Plays the impact sound of the object's definition (slot 18's key in the
// impact sound table) at the body, replacing a playing one. Always 1.
// PON_TEST: conv=thiscall ret=int poke=0x002EA6D8:{0|0x40100100} poke=0x4F000100:0x4E100000
// PON_TEST: poke=0x4E100048:0x000187A3 stub=0x000187A3:{7|9|0x55} poke=0x0030BF68:0x40300100
// PON_TEST: poke=0x0030BF6C:{0|1|3} poke=0x40300100:{7|1} poke=0x40300150:{9|7} poke=0x403001A0:0x55
// PON_TEST: poke=0x40300104:{0x00120000|0xFFFF0000} poke=0x40300154:{0x00340000|0xFFFF0000}
// PON_TEST: poke=0x403001A4:0x00560000 poke=0x4F0001E4:{0xFFFFFFFF|3} stub=0x000CB7B3:{1|0|2}
// PON_TEST: out=0x000CB7B3:5:{4|8} execute=0x0010CFE7 execute=0x000FCA6A poke=0x4F00013C:0x40200100
// PON_TEST: poke=0x402001B0:{0x3F800000|0xBF000000} poke=0x402001B4:0x40000000
PON_FUNC(0x0010D880) s32 SX2ObjHeaderBody::PlayImpactSound() {
    if (g_objSound_002EA6D8 == NULL)
        NP3New_CNP3_00022B83(&g_objSound_002EA6D8, 0);
    ObjSoundEngine* sound = g_objSound_002EA6D8;
    s32 key = vf12();
    u32 count = g_objectImpactSoundsCount_0030BF6C;
    ObjImpactSound* entry = g_objectImpactSounds_0030BF68;
    for (u32 i = 0; i < count; i++, entry++) {
        if (entry->m_key == key) {
            if (entry->m_sound == -1)
                return 1;
            StopImpactSound();
            if (sound->Play_000CB7B3((u16)entry->m_sound, 2, ImpactSoundEvent, this, 0, &m_E4) == 1) {
                Vec3 p = GetPosition();
                sound->SetPosition_000CAF7C(m_E4, 2, p.x, p.y, p.z);
            }
            return 1;
        }
    }
    return 1;
}
