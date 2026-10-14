// SX2RigidBody.cpp - Shiny's rigid body base class (RTTI SX2RigidBody, vftable
// 0x0029FA9C) and the level background body (RTTI SX2WorldBackground, vftable
// 0x0029FAFC): 0x0010CE79-0x0010D05F.
//
// No __FILE__ string; the file starts after SX2CharacterRigidBody.cpp's switch
// table and its .rdata (Havok's constant triple 0x0029FA88, then both
// vftables) ends before SX2ObjHeaderBody's triple (0x0029FB54). The file name
// follows the RTTI class (hypothesis).
#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "Matrix/Shared/havok/SX2WorldBackground.h"
#include "Matrix/Shared/havok/SX2BuoyancyAction.h"
#include "Matrix/Shared/havok/SX2CollisionMesh.h"
#include "Matrix/Shared/havok/SX2PhysicsLib.h"

hkVector4* HavokToGamePoint(hkVector4* result, const hkVector4* v);   // 0x000FCA6A (SX2CharacterController.cpp)

// ---- SX2RigidBody -------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,{1|2|7|8} ret=ptr
PON_FUNC(0x0010CE79) SX2RigidBody::SX2RigidBody(const void* cinfo, s32 type) : hkRigidBody(cinfo) {
    m_buoyancy = NULL;
    m_A4 = -1;
    m_A8 = -1;
    m_type = type;
    m_AC = 0;
}

// The empty statement keeps clang's vftable store (MSVC stores it too).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0010CEB7) SX2RigidBody::~SX2RigidBody() {
    ;
}

// Slot 16: both counters (-1 = off) count on.
// PON_TEST: conv=thiscall ret=void poke=0x4F0001A4:{0xFFFFFFFF|0|5} poke=0x4F0001A8:{0xFFFFFFFF|7|0x7FFFFFFF}
PON_FUNC(0x0010CEC2) void SX2RigidBody::vf10() {
    if (m_A4 != -1)
        m_A4++;
    if (m_A8 != -1)
        m_A8++;
}

// A body entering water (SX2SimpleSpaceWarp): wakes it and gives it a buoyancy
// action (once).
// PON_TEST: conv=thiscall ret=void poke=0x4F0001B0:{0|0x40000100}
// PON_TEST: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4E200100
PON_FUNC(0x0010CEE3) void SX2RigidBody::StartBuoyancy() {
    if (m_buoyancy == NULL) {
        activate_001A6210();
        m_buoyancy = new SX2BuoyancyAction(this);
    }
}

// Leaving the water: the action leaves the world.
// PON_TEST: conv=thiscall ret=void poke=0x4F0001B0:{0|0x40000100} poke=0x4F000108:0x40100100
PON_FUNC(0x0010CF36) void SX2RigidBody::StopBuoyancy() {
    if (m_buoyancy != NULL) {
        m_world->removeAction_001A6A50(m_buoyancy);
        m_buoyancy = NULL;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F0001B0:0x40100100
PON_FUNC(0x0010CF51) void SX2RigidBody::SetWaterPlane(const hkVector4& plane) {
    activate_001A6210();
    m_buoyancy->m_plane = plane;
}

// The body's position in game space.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F00013C:0x40100100 execute=0x000FCA6A
// PON_TEST: poke=0x401001B0:{0x3F800000|0xC0000000} poke=0x401001B4:{0x41200000|0} poke=0x401001B8:0x3F000000
PON_FUNC(0x0010CFE7) Vec3 SX2RigidBody::GetPosition() {
    hkVector4 p;
    HavokToGamePoint(&p, &MotionOf(this)->m_transform.m_translation);
    Vec3 out;
    out.x = p.m_quad[0];
    out.y = p.m_quad[1];
    out.z = p.m_quad[2];
    return out;
}

// ---- SX2WorldBackground ----------------------------------------------------------------------
// Body type 1. 0x0010D02E (SX2RigidBody's deleting destructor) is slot 0 of
// both vftables: the background has no destructor of its own.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
PON_FUNC(0x0010CF6E) SX2WorldBackground::SX2WorldBackground(const void* cinfo, SX2CollisionMesh* mesh)
    : SX2RigidBody(cinfo, 1) {
    m_group = NULL;
    m_material = NULL;
    m_mesh = mesh;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0010CFA0) void* SX2WorldBackground::GetLoadedObject() {
    return m_group;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0010CFA7) s32 SX2WorldBackground::vf0E() {
    return (s32)m_mesh;
}

// The material group (and surface material) of a triangle of the mesh.
// PON_TEST: conv=thiscall args={0|3|7} ret=void poke=0x4F0001B4:0x40100100 poke=0x40100128:0x40200100
// PON_TEST: poke=0x40200100:0x1234 poke=0x4020010C:0x80000123 poke=0x4020011C:0x7FFF
PON_FUNC(0x0010CFAE) void SX2WorldBackground::vf0D(s32 triangle) {
    u32 group;
    u32 index;
    m_group = SX2DecodeMaterial_000AB993(m_mesh->m_materials[triangle], &group, &index, &m_material);
}
