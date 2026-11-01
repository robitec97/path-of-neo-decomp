// hkcollide.h - Havok's collision library (hkcollide) as reconstructed from the
// binary: the types the collision agents share (bodies, inputs, outputs,
// collectors, the contact manager, the agent base class, agent registration)
// and the monitor-stream timers they record.
//
// Shared by the Havok reconstruction files under src/havok/hkcollide/ (part 1:
// the agents 0x001856D0-0x00193FFF; part 3: 0x00194000-). Class names follow
// Havok's own strings where they exist ("hkShapeCollection::castRay",
// "hkBvAgent", RTTI hkCdPointCollector / hkCdBodyPairCollector / hkShape ...);
// the other names and all field names are descriptive (hypotheses) unless
// stated. Edit additively: other files include this header.
#pragma once
#include "havok/hkbase/hkbase.h"
#include "havok/hkmath/hkmath.h"

// ---- monitor stream (timers) ------------------------------------------------------------
// Havok's timer macros: when the stream has room (current < end), an entry of
// three words is appended: the timer's name (a string in .rdata whose first
// two characters are the command: "Tt" begin, "Et" end, "Lt" list begin, "St"
// sub-timer, "Lt"/"Et" ...), the low word of the time-stamp counter, and a
// word left as it is.
extern char* g_hkMonitorStreamCurrent_003969DC;
extern char* g_hkMonitorStreamEnd_003969E0;
PON_REF(0x003969DC, &g_hkMonitorStreamCurrent_003969DC);
PON_REF(0x003969E0, &g_hkMonitorStreamEnd_003969E0);

static inline void hkMonitorTimer(const char* name) {
    char* p = g_hkMonitorStreamCurrent_003969DC;
    if (p < g_hkMonitorStreamEnd_003969E0) {
        *(const char**)p = name;
        *(u32*)(p + 4) = (u32)__builtin_ia32_rdtsc();
        g_hkMonitorStreamCurrent_003969DC = p + 12;
    }
}
// "Et": the end of the innermost timer (0x002B0B44).
extern const char g_hkTimerEnd_002B0B44[];
PON_REF(0x002B0B44, &g_hkTimerEnd_002B0B44);

// Havok's FLT_EPSILON-style constants used by the agents (.rdata).
extern const f32 g_hkZeroF_0027ECCC;    // 0.0f
extern const f32 g_hkOneF_0027ECD0;     // 1.0f
extern const f32 g_hkHalfF_0027EADC;    // 0.5f
PON_REF(0x0027ECCC, &g_hkZeroF_0027ECCC);
PON_REF(0x0027ECD0, &g_hkOneF_0027ECD0);
PON_REF(0x0027EADC, &g_hkHalfF_0027EADC);
// The x axis (1, 0, 0, 0): the normal used when two centres coincide
// (0x002E47C0; the y and z axes follow).
extern const hkVector4 g_hkAxisX_002E47C0;
PON_REF(0x002E47C0, &g_hkAxisX_002E47C0);

// ---- bodies ------------------------------------------------------------------------------------
// A body in a collision query: the shape, its key in the parent collection, the
// motion state (its transform at +0x20, so the position at +0x50) and the
// parent body. hkCollidable starts with these fields (HavokLib.h).
struct hkCdBody {
    const hkShape* m_shape;       // 0x00
    u32 m_shapeKey;               // 0x04
    const u8* m_motion;           // 0x08: motion state; +0x20 the transform
    const hkCdBody* m_parent;     // 0x0C

    const hkTransform& getTransform() const { return *(const hkTransform*)(m_motion + 0x20); }
};
PON_SIZE(hkCdBody, 0x10);

// The input of every collision query; +8 the tolerance (distance below which
// points are reported).
struct hkCollisionInput {
    u8 m_00[8];
    f32 m_tolerance;              // 0x08
};

// A contact point: the position (its w lane holds the distance) and the
// separating normal.
struct hkContactPoint {
    hkVector4 m_position;         // 0x00; w = distance
    hkVector4 m_separatingNormal; // 0x10
};
PON_SIZE(hkContactPoint, 0x20);

// The point handed to an hkCdPointCollector.
struct __attribute__((aligned(16))) hkCdPoint {
    hkContactPoint m_contact;     // 0x00
    const hkCdBody* m_cdBodyA;    // 0x20
    const hkCdBody* m_cdBodyB;    // 0x24
};
PON_SIZE(hkCdPoint, 0x30);

// A contact point of a processCollision result: the point and the contact
// manager's id for it.
struct __attribute__((aligned(16))) hkProcessCdPoint {
    hkContactPoint m_contact;     // 0x00
    u16 m_contactPointId;         // 0x20
};
PON_SIZE(hkProcessCdPoint, 0x30);

// The result of processCollision: the array the agents append their points to.
struct hkProcessCollisionOutput {
    hkArray<hkProcessCdPoint>* m_contactPoints;   // 0x00
};

// ---- collectors (RTTI interfaces) ------------------------------------------------------------
// (The game declares its own views of both: SX2CharacterController.h,
// SX2SimpleSpaceWarp.cpp.)
class hkCdPointCollector {
public:
    virtual ~hkCdPointCollector();
    virtual void addCdPoint(const hkCdPoint& point);                                 // slot 1 (+4)
    f32 m_earlyOutDistance;       // 0x04
};
class hkCdBodyPairCollector {
public:
    virtual ~hkCdBodyPairCollector();
    virtual void addCdBodyPair(const hkCdBody& bodyA, const hkCdBody& bodyB);        // slot 1 (+4)
    hkBool m_earlyOut;            // 0x04
};

// ---- contact manager ------------------------------------------------------------------------
// Contact point ids are u16; 0xFFFF is "none".
enum { HK_INVALID_CONTACT_POINT = 0xFFFF };
class hkContactMgr {
public:
    virtual void vf00();
    virtual u16 addContactPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                hkProcessCdPoint& point);                            // slot 1 (+4)
    virtual void removeContactPoint(u32 id);                                         // slot 2 (+8)
};

enum { HK_MEMCLASS_AGENT = 0x1A };

// ---- agents ----------------------------------------------------------------------------------------
// The agent base class (memory class 0x1A; deleting destructor 0x00198CF0,
// shared by the agents that declare no destructor). Laid out like an
// hkReferencedObject (the class operator new stores the size at +4) but the
// creation functions never set a reference count. Slot 7 (0x001896F0) is
// empty.
class hkCollisionAgent : public hkBaseObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_AGENT)
    virtual void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdBodyPairCollector& collector);                  // slot 1
    virtual void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                  hkCdPointCollector& collector);                    // slot 2
    virtual void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                            hkCdPointCollector& collector, hkCdPointCollector* startCollector);   // slot 3
    virtual void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                  hkProcessCollisionOutput& result);                 // slot 4
    virtual void cleanup();                                                          // slot 5
    virtual void vf06();
    virtual void vf07(int a, int b, int c);                                          // slot 7: empty (ret 0xC)

    u16 m_memSizeAndFlags;        // 0x04: written by operator new
    u16 m_06;
    hkContactMgr* m_contactMgr;   // 0x08
};
PON_OFFSET(hkCollisionAgent, m_contactMgr, 0x08);

// The functions a collision agent type registers with the dispatcher.
typedef hkCollisionAgent* (*hkAgentCreateFunc)(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                               const hkCollisionInput& input, hkContactMgr* mgr);
typedef void (*hkAgentGetPenetrationsFunc)(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                           const hkCollisionInput& input, hkCdBodyPairCollector& collector);
typedef void (*hkAgentGetClosestPointsFunc)(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                            const hkCollisionInput& input, hkCdPointCollector& collector);
typedef void (*hkAgentLinearCastFunc)(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdPointCollector& collector, hkCdPointCollector* startCollector);
struct hkCollisionAgentFuncs {
    hkAgentCreateFunc m_createFunc;                         // 0x00
    hkAgentGetPenetrationsFunc m_getPenetrationsFunc;       // 0x04
    hkAgentGetClosestPointsFunc m_getClosestPointsFunc;     // 0x08
    hkAgentLinearCastFunc m_linearCastFunc;                 // 0x0C
};
PON_SIZE(hkCollisionAgentFuncs, 0x10);

// The world's collision dispatcher (declared by the game in
// SX2CollisionAgents.cpp as well; members here are the library's).
class hkCollisionDispatcher;
// Registers an agent type for a pair of shape types (thiscall, 0x00197970).
void __thiscall hkCollisionDispatcher_registerCollisionAgent_00197970(hkCollisionDispatcher* dispatcher,
                                                                      const hkCollisionAgentFuncs* funcs,
                                                                      int typeA, int typeB);
PON_REF(0x00197970, &hkCollisionDispatcher_registerCollisionAgent_00197970);
// The default linear cast (casts by getClosestPoints steps; 0x0019E350, cdecl).
void hkAgent_linearCastByClosestPoints_0019E350(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                const hkCollisionInput& input, hkCdPointCollector& collector,
                                                hkCdPointCollector* startCollector);
PON_REF(0x0019E350, &hkAgent_linearCastByClosestPoints_0019E350);

// ---- convex shapes -------------------------------------------------------------------------------
// The radius of a convex shape (hkConvexShape +0x0C; a sphere's radius, the
// extra radius of other convex shapes).
static inline f32 hkConvexRadius(const hkShape* shape) {
    return *(const f32*)((const u8*)shape + 0x0C);
}
