// hkBoxBoxAgent.cpp - Havok library (hkcollide): the box-box collision agent
// (0x00191650-0x00191D68). Timer name "TtBoxBox" (0x002B0CFC); vftable
// 0x002B0CD8; registered for shape types (6, 6) (box = 6, hypothesis). The
// geometry is done by a stack object (hkBoxBoxCollisionDetection, constructor
// 0x00191690 here; its methods are library code of other files) and the agent
// keeps a contact manifold (constructor 0x001A1600, another file). Boxes thinner
// than about half the tolerance are handed to the GJK agent instead.
// Names are hypotheses.
#include "havok/hkcollide/agent/hkAgentLibB.h"

extern const char g_hkTimerBoxBox_002B0CFC[];   // "TtBoxBox"
PON_REF(0x002B0CFC, &g_hkTimerBoxBox_002B0CFC);
// 1.999f (0x002B0CF8): a box is used when twice its half extents' w lane
// exceeds the tolerance.
extern const f32 g_hkBoxBoxThicknessFactor_002B0CF8;
PON_REF(0x002B0CF8, &g_hkBoxBoxThicknessFactor_002B0CF8);

// The GJK agent's creation function (0x00191E50, hkGskAgent.cpp).
hkCollisionAgent* hkGskAgent_createGskAgent_00191E50(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                     const hkCollisionInput& input, hkContactMgr* mgr);
PON_REF(0x00191E50, &hkGskAgent_createGskAgent_00191E50);

// A box shape's half extents (+0x10) and radius (+0x0C).
static inline hkQuadReal hkBoxRadiusB(const hkShape* box) {
    return ((const hkVector4*)((const u8*)box + 0x10))->m_quad + hkQuadSplat(hkConvexRadius(box));
}

// The contact manifold of two boxes (0x60 bytes): up to eight points with
// their contact manager ids.
struct hkBoxBoxManifold {
    hkBoxBoxManifold();   // 0x001A1600 (another file; config/symbols.d/hkBoxBoxAgent.tsv)
    struct Point {
        u16 m_contactPointId;   // 0x00
        u8 m_02[4];
    };
    u8 m_00[0x24];
    Point m_points[8];      // 0x24
    s32 m_numPoints;        // 0x54
    u8 m_58[8];
};
PON_OFFSET(hkBoxBoxManifold, m_numPoints, 0x54);
PON_SIZE(hkBoxBoxManifold, 0x60);

// The box-box query object (stack; 0x110 bytes, the room the agent's frames
// leave for it). The constructor stores the bodies, the transforms and the
// boxes' extents (half extents plus radius), grown by the tolerance.
struct __attribute__((aligned(16))) hkBoxBoxCollisionDetection {
    hkBoxBoxCollisionDetection(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput* input,
                               hkContactMgr* mgr, hkProcessCollisionOutput* result, const hkTransform& wTa,
                               const hkVector4& radiusA, const hkTransform& wTb, const hkVector4& radiusB,
                               f32 tolerance);
    // Other files (thiscall).
    void calcManifold(hkBoxBoxManifold& manifold);       // 0x001A14F0
    // (hkBool results through the hidden pointer, explicit here: the agents
    // pass a stack word.)
    hkBool* calcClosestPoints(hkBool* result, hkCdPoint& point);   // 0x001A13E0
    void setupTransforms();                                        // 0x0019F850
    hkBool* checkIntersection(hkBool* result);                     // 0x0019F9D0

    const hkCdBody* m_bodyA;              // 0x00
    const hkCdBody* m_bodyB;              // 0x04
    const hkCollisionInput* m_input;      // 0x08
    hkContactMgr* m_contactMgr;           // 0x0C
    hkProcessCollisionOutput* m_result;   // 0x10
    const hkTransform* m_wTa;             // 0x14
    const hkTransform* m_wTb;             // 0x18
    u32 m_1C;
    hkVector4 m_radiusA;                  // 0x20
    hkVector4 m_radiusB;                  // 0x30
    hkVector4 m_boundaryA;                // 0x40: m_radiusA + tolerance
    hkVector4 m_boundaryB;                // 0x50
    f32 m_tolerance;                      // 0x60
    f32 m_keepRadius;                     // 0x64: 0.01 (meaning hypothesis)
    u8 m_68[0x110 - 0x68];
};
PON_OFFSET(hkBoxBoxCollisionDetection, m_tolerance, 0x60);
PON_SIZE(hkBoxBoxCollisionDetection, 0x110);
PON_REF(0x001A14F0, &hkBoxBoxCollisionDetection::calcManifold);
PON_REF(0x001A13E0, &hkBoxBoxCollisionDetection::calcClosestPoints);
PON_REF(0x0019F850, &hkBoxBoxCollisionDetection::setupTransforms);
PON_REF(0x0019F9D0, &hkBoxBoxCollisionDetection::checkIntersection);

class hkBoxBoxAgent : public hkCollisionAgent {
public:
    hkBoxBoxAgent(hkContactMgr* mgr) { m_contactMgr = mgr; }
    static hkCollisionAgent* createBoxBoxAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                               const hkCollisionInput& input, hkContactMgr* mgr);
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);
    static void registerAgent(hkCollisionDispatcher* dispatcher);

    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;
    void cleanup() override;

    u32 m_0C;
    hkBoxBoxManifold m_manifold;   // 0x10
};
PON_OFFSET(hkBoxBoxAgent, m_manifold, 0x10);
PON_SIZE(hkBoxBoxAgent, 0x70);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "boxes": A (0x40000100) and B (0x40100100) are boxes (half extents +0x10,
// radius +0x0C) with motion states; the input has a tolerance.
// PON_FIXTURE boxes: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B100000
// PON_FIXTURE boxes: poke=0x40100100:0x4B200000 poke=0x40100108:0x4B300000
// PON_FIXTURE boxes: poke=0x4B00000C:{0|0x3D4CCCCD} poke=0x4B000010:{0x3F800000|0x3F000000}
// PON_FIXTURE boxes: poke=0x4B000014:{0x3E800000|0x40000000} poke=0x4B000018:{0x3DCCCCCD|0x3F800000}
// PON_FIXTURE boxes: poke=0x4B00001C:{0x3F800000|0x3C23D70A|0|0x7FC00000}
// PON_FIXTURE boxes: poke=0x4B20000C:{0|0x3E000000} poke=0x4B200010:{0x3F800000|0x3E99999A}
// PON_FIXTURE boxes: poke=0x4B200014:{0x3F000000|0x40400000} poke=0x4B200018:{0x3F800000|0x3E800000}
// PON_FIXTURE boxes: poke=0x4B20001C:{0x3F800000|0x3C23D70A|0x3DCCCCCD}
// PON_FIXTURE boxes: poke=0x40200108:{0|0x3DCCCCCD|0x3D4CCCCD|0x3F800000|0x7FC00000}
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004
// The detector's constructor: the extents it is given (stack vectors).
// PON_FIXTURE detector: deref=0x00191690:6:0x10 deref=0x00191690:8:0x10

// Slot 5: gives every manifold point back and deletes the agent.
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x4A540000 poke=0x4A540000:0x5A540000
// PON_TEST: poke=0x4F000108:0x4C800000 poke=0x4C800000:0x4A530000 poke=0x4A530008:0x5A530008
// PON_TEST: poke=0x4F000164:{0|1|3|8|-1}
PON_FUNC(0x00191650) void hkBoxBoxAgent::cleanup() {
    for (int i = 0; i < m_manifold.m_numPoints; i++)
        m_contactMgr->removeContactPoint(m_manifold.m_points[i].m_contactPointId);
    delete this;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,ptr,ptr,ptr,ptr,float ret=ptr
// PON_TEST: poke=0x40600100:{0x3F800000|0} poke=0x40600104:{0x3F000000|0x7FC00000} poke=0x40600108:0x3E800000
// PON_TEST: poke=0x4060010C:{0|0x3DCCCCCD}
PON_FUNC(0x00191690) hkBoxBoxCollisionDetection::hkBoxBoxCollisionDetection(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput* input, hkContactMgr* mgr,
    hkProcessCollisionOutput* result, const hkTransform& wTa, const hkVector4& radiusA, const hkTransform& wTb,
    const hkVector4& radiusB, f32 tolerance) {
    m_bodyA = &bodyA;
    m_bodyB = &bodyB;
    m_input = input;
    m_contactMgr = mgr;
    m_result = result;
    m_wTa = &wTa;
    m_wTb = &wTb;
    m_radiusA = radiusA;
    m_radiusB = radiusB;
    hkQuadReal t = hkQuadSplat(tolerance);
    m_tolerance = tolerance;
    m_keepRadius = 0.01f;
    m_boundaryA.m_quad = t + m_radiusA.m_quad;
    m_boundaryB.m_quad = t + m_radiusB.m_quad;
}

// A box agent, or the GJK agent's when either box is too thin for the box
// code at this tolerance.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem use=boxes stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00191720) hkCollisionAgent* hkBoxBoxAgent::createBoxBoxAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkContactMgr* mgr) {
    const f32* extentsA = (const f32*)((const u8*)bodyA.m_shape + 0x10);
    const f32* extentsB = (const f32*)((const u8*)bodyB.m_shape + 0x10);
    if (!((x87)extentsA[3] * g_hkBoxBoxThicknessFactor_002B0CF8 <= input.m_tolerance) &&
        !((x87)extentsB[3] * g_hkBoxBoxThicknessFactor_002B0CF8 <= input.m_tolerance))
        return new hkBoxBoxAgent(mgr);
    return hkGskAgent_createGskAgent_00191E50(bodyA, bodyB, input, mgr);
}

// Slot 4: the manifold is updated by the detector.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=boxes use=detector
// PON_TEST: poke=0x4F000108:0x4C800000
PON_FUNC(0x001917E0) void hkBoxBoxAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                          const hkCollisionInput& input,
                                                          hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerBoxBox_002B0CFC);
    hkVector4 radiusA, radiusB;
    radiusA.m_quad = hkBoxRadiusB(bodyA.m_shape);
    radiusB.m_quad = hkBoxRadiusB(bodyB.m_shape);
    hkBoxBoxCollisionDetection detector(bodyA, bodyB, &input, m_contactMgr, &result, bodyA.getTransform(), radiusA,
                                        bodyB.getTransform(), radiusB, input.m_tolerance);
    detector.calcManifold(m_manifold);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// The closest points, when the detector finds them within the tolerance.
static inline void hkBoxBox_getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                             const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerBoxBox_002B0CFC);
    hkVector4 radiusA, radiusB;
    radiusA.m_quad = hkBoxRadiusB(bodyA.m_shape);
    radiusB.m_quad = hkBoxRadiusB(bodyB.m_shape);
    hkBoxBoxCollisionDetection detector(bodyA, bodyB, NULL, NULL, NULL, bodyA.getTransform(), radiusA,
                                        bodyB.getTransform(), radiusB, input.m_tolerance);
    hkCdPoint point;
    point.m_cdBodyA = &bodyA;
    point.m_cdBodyB = &bodyB;
    u32 hit;   // an hkBool in a word (the tests' stubs write words)
    detector.calcClosestPoints((hkBool*)&hit, point);
    if (((hkBool*)&hit)->m_bool)
        collector.addCdPoint(point);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 2. (The stub of the detector writes the hkBool result word.)
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=boxes use=collector use=detector
// PON_TEST: out=0x001A13E0:0:{0|1|0x100} deref=0x001A13E0:1@0x20:8
PON_FUNC(0x001918E0) void hkBoxBoxAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                          const hkCollisionInput& input,
                                                          hkCdPointCollector& collector) {
    hkBoxBox_getClosestPoints(bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=boxes use=collector use=detector
// PON_TEST: out=0x001A13E0:0:{0|1|0x100} deref=0x001A13E0:1@0x20:8
PON_FUNC(0x00191A00) void hkBoxBoxAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                const hkCollisionInput& input,
                                                                hkCdPointCollector& collector) {
    hkBoxBox_getClosestPoints(bodyA, bodyB, input, collector);
}

// The pair when the boxes intersect.
static inline void hkBoxBox_getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                            const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerBoxBox_002B0CFC);
    hkVector4 radiusA, radiusB;
    radiusA.m_quad = hkBoxRadiusB(bodyA.m_shape);
    radiusB.m_quad = hkBoxRadiusB(bodyB.m_shape);
    hkBoxBoxCollisionDetection detector(bodyA, bodyB, NULL, NULL, NULL, bodyA.getTransform(), radiusA,
                                        bodyB.getTransform(), radiusB, input.m_tolerance);
    detector.setupTransforms();
    u32 hit;
    detector.checkIntersection((hkBool*)&hit);
    if (((hkBool*)&hit)->m_bool)
        collector.addCdBodyPair(bodyA, bodyB);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=boxes use=pairs use=detector
// PON_TEST: out=0x0019F9D0:0:{0|1|0x100}
PON_FUNC(0x00191B10) void hkBoxBoxAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                         const hkCollisionInput& input,
                                                         hkCdBodyPairCollector& collector) {
    hkBoxBox_getPenetrations(bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=boxes use=pairs use=detector
// PON_TEST: out=0x0019F9D0:0:{0|1|0x100}
PON_FUNC(0x00191C20) void hkBoxBoxAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                               const hkCollisionInput& input,
                                                               hkCdBodyPairCollector& collector) {
    hkBoxBox_getPenetrations(bodyA, bodyB, input, collector);
}

// Box (6) against box.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00191D30) void hkBoxBoxAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createBoxBoxAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 6, 6);
}
