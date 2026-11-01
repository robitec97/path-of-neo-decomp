// hkIterativeLinearCastAgent.cpp - Havok library (hkcollide): the generic
// linear cast of the collision agents (0x0019E350-0x0019EAEF): body A is cast
// along a path against B with getClosestPoints, moving A to the estimated time
// of impact until the distance is small enough.
//
// 0x0019E730 is slot 3 (linearCast) of the vftables of the agents that have no
// cast of their own (0x002B0B6C, 0x002B0B8C, 0x002B0BDC, ...: capsule,
// sphere, box agents); 0x0019E350 is its static version (the dispatcher's
// getClosestPoints function for the pair's shape types instead of the agent's
// slot 2), registered as the linear cast function of those agents. Names are
// hypotheses (Havok part 1 calls 0x0019E350 hkAgent_linearCastByClosestPoints
// in hkcollide.h). The two bodies are the same code (one inline template).
//
// The local closest-point collector is the library's (vftable 0x002B0F54,
// config/symbols.d/hkIterativeLinearCastAgent.tsv), the copy of A's motion
// state is made by the library's copy constructor 0x00193760. The original's
// exception frame (for those locals) is plumbing.
//
// Float code: x87 on stored floats (53-bit precision), rounded where the
// original stores; the path products are SSE.
#include "havok/hkcollide/hkCollideMathUtil.h"
#include "havok/hkcollide/hkCollisionDispatcher.h"

// The library's collector that keeps the closest point (slot 1 0x001A3E90:
// the point replaces the kept one if none is kept or it is closer).
class hkLinearCastClosestCollector {
public:
    hkLinearCastClosestCollector() { reset(); }
    virtual ~hkLinearCastClosestCollector() {
        ;
    }
    virtual void addCdPoint(const hkCdPoint& point);
    void reset() {
        m_hit.m_bool = 0;
        m_point[3] = 3.40282346638528859812e+38f;
        m_earlyOutDistance = 3.40282346638528859812e+38f;
    }
    hkCdPointCollector& collector() { return *(hkCdPointCollector*)this; }
    // The kept point (the object is placed 16-byte aligned).
    hkContactPoint& point() { return *(hkContactPoint*)m_point; }
    f32 distance() const { return m_point[3]; }

    f32 m_earlyOutDistance;    // 0x04
    hkBool m_hit;              // 0x08
    u8 m_09[7];
    f32 m_point[8];            // 0x10: an hkContactPoint; w of the position is the distance
};
PON_OFFSET(hkLinearCastClosestCollector, m_point, 0x10);
PON_SIZE(hkLinearCastClosestCollector, 0x30);

// The first 0x60 bytes of a motion state (with the transform at +0x20),
// copied by the library's copy constructor 0x00193760.
struct __attribute__((aligned(16))) hkMotionStateCopy {
    hkMotionStateCopy(const hkMotionStateCopy& other);
    hkVector4 m_00[2];
    hkTransform m_transform;   // 0x20
};
PON_SIZE(hkMotionStateCopy, 0x60);

// The collision input without the cast's extras (16 bytes).
struct hkCollisionInputCopy {
    hkCollisionDispatcher* m_dispatcher;
    u32 m_04;
    f32 m_tolerance;
    const hkCollisionTolerances* m_config;
};

template <class GetClosestPoints>
static inline void hkIterativeLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkLinearCastInputM& input,
                                         hkCdPointCollector& collector, hkCdPointCollector* startCollector,
                                         GetClosestPoints getClosestPoints) {
    alignas(16) hkLinearCastClosestCollector closest;
    hkCollisionInputCopy castInput;
    castInput.m_dispatcher = input.m_dispatcher;
    castInput.m_04 = input.m_04;
    castInput.m_tolerance = (f32)((x87)input.m_tolerance + input.m_startPointTolerance);
    castInput.m_config = input.m_config;
    getClosestPoints(bodyA, bodyB, (const hkCollisionInput&)castInput, closest.collector());
    if (!closest.m_hit.m_bool)
        return;

    hkCdPoint point;
    f32 dist = closest.distance();
    point.m_contact = closest.point();
    point.m_cdBodyA = &bodyA;
    point.m_cdBodyB = &bodyB;
    if (dist < input.m_tolerance && startCollector)
        startCollector->addCdPoint(point);

    f32 pathDot = hkDot3M(closest.point().m_separatingNormal.m_quad, input.m_path.m_quad);
    x87 endDist = (x87)closest.distance() + pathDot;
    f32 endDistF = (f32)endDist;
    if (endDist > 0)
        return;
    if ((x87)pathDot + input.m_maxExtraPenetration >= 0)
        return;
    dist = closest.distance();
    if (dist <= input.m_config->m_castEarlyOutDistance) {
        // Close enough already.
        if (dist <= 0) {
            point.m_contact.m_position.m_quad[3] = 0.0f;
            collector.addCdPoint(point);
            return;
        }
        x87 t = (x87)dist / ((x87)dist - endDistF);
        if (t > collector.m_earlyOutDistance)
            return;
        point.m_contact.m_position.m_quad[3] = (f32)t;
        collector.addCdPoint(point);
        return;
    }

    // Iterate: move A to the estimated time of impact.
    alignas(16) hkLinearCastClosestCollector closest2;
    point.m_contact.m_position.m_quad[3] = (f32)((x87)dist / ((x87)dist - endDistF));
    hkMotionStateCopy motion(*(const hkMotionStateCopy*)bodyA.m_motion);
    hkCdBody body;
    body.m_shape = bodyA.m_shape;
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = (const u8*)&motion;
    body.m_parent = &bodyA;
    for (int i = input.m_config->m_castMaxIterations - 1; i >= 0; i--) {
        f32 t = point.m_contact.m_position.m_quad[3];
        hkQuadReal step = hkQuadSplat(t) * input.m_path.m_quad;
        closest2.reset();
        motion.m_transform.m_translation.m_quad =
            ((const hkMotionStateCopy*)bodyA.m_motion)->m_transform.m_translation.m_quad + step;
        getClosestPoints(body, bodyB, (const hkCollisionInput&)castInput, closest2.collector());
        if (!closest2.m_hit.m_bool)
            return;
        hkQuadReal normal = closest2.point().m_separatingNormal.m_quad;
        f32 pn = hkDot3M(normal, input.m_path.m_quad);
        if (pn >= 0)
            return;
        x87 approach = -(x87)pn;
        x87 d2 = closest2.distance();
        if (d2 + (x87)t * approach > approach)
            return;
        x87 t2 = d2 / approach + t;
        if (t2 > collector.m_earlyOutDistance)
            return;
        point.m_contact.m_position = closest2.point().m_position;
        point.m_contact.m_position.m_quad[3] = (f32)t2;
        point.m_contact.m_separatingNormal.m_quad = normal;
        f32 d2f = closest2.distance();
        if (d2f <= input.m_config->m_castEarlyOutDistance)
            break;
    }
    collector.addCdPoint(point);
}

class hkIterativeLinearCastAgent : public hkCollisionAgent {
public:
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;
};

// ---- test fixtures ----------------------------------------------------------------
// Two spheres (radii at shape +0x0C) at motion positions (+0x50) along x, the
// path along x (towards B or away), the tolerances block (early-out distance,
// iterations). The getClosestPoints that runs is the library's sphere-sphere
// one (0x001910F0 / slot 2 0x00190F80, executed with the library's closest
// point collector 0x001A3E90), so every step's geometry is real. Monitor
// stream full (no timer entries). Collector stub vftables: 0x5B620004 (the
// collector), 0x5B620008 (the start collector); shape getType: the triangle shape's 0x0019A0A0, stubbed (a real body, so that no argument words are compared).
// PON_FIXTURE cast: poke=0x003969DC:0x4C000000 poke=0x003969E0:0x4C000000
// PON_FIXTURE cast: poke=0x40000100:0x4A000000 poke=0x40000104:{0|7} poke=0x40000108:0x4B000000 poke=0x4000010C:0
// PON_FIXTURE cast: poke=0x40100100:0x4A100000 poke=0x40100104:0 poke=0x40100108:0x4B100000 poke=0x4010010C:0
// PON_FIXTURE cast: poke=0x4A000000:0x4A800000 poke=0x4A100000:0x4A800000 poke=0x4A800014:0x0019A0A0
// PON_FIXTURE cast: poke=0x4A00000C:{0x3F000000|0x3F800000|0x3E800000} poke=0x4A10000C:{0x3F000000|0x3E800000|0x3F800000}
// PON_FIXTURE cast: poke=0x4B000050:{0|0x3F800000|0xBF000000} poke=0x4B000054:{0|0x3DCCCCCD|0} poke=0x4B000058:0 poke=0x4B00005C:0
// PON_FIXTURE cast: poke=0x4B100050:{0x40400000|0x40000000|0x3FC00000|0x41200000} poke=0x4B100054:{0|0x3E800000|0} poke=0x4B100058:0 poke=0x4B10005C:0
// PON_FIXTURE cast: poke=0x40200100:0x4C100000 poke=0x40200104:0 poke=0x40200108:{0x3DCCCCCD|0x3F000000|0x3F800000|0}
// PON_FIXTURE cast: poke=0x4020010C:0x4B400000 poke=0x40200110:{0x40000000|0x40400000|0x40A00000|0xBF800000|0x41200000}
// PON_FIXTURE cast: poke=0x40200114:{0|0x3DCCCCCD|0x3F000000|0x3F800000} poke=0x40200118:0 poke=0x4020011C:0
// PON_FIXTURE cast: poke=0x40200120:{0|0x3DCCCCCD|0x40000000} poke=0x40200124:{0|0x3D4CCCCD}
// PON_FIXTURE cast: poke=0x4B400018:{0x3C23D70A|0x3DCCCCCD|0x3F000000|0x40000000|0xBF800000|0x38D1B717|0x3A83126F} poke=0x4B40001C:{0|1|3|10|10}
// PON_FIXTURE cast: poke=0x40300100:0x4C300000 poke=0x4C300004:0x5B620004 poke=0x40300104:{0x7F7FFFFF|0x3F000000|0x3F800000|0x3E800000}
// PON_FIXTURE cast: poke=0x40400100:0x4C400000 poke=0x4C400004:0x5B620008 stub=0x0019A0A0:4
// PON_FIXTURE cast: deref=0x5B620004:0:0x28 deref=0x5B620008:0:0x28

// The static version: getClosestPoints from the dispatcher's table for the
// shapes' types.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=cast seeds=300
// PON_TEST: poke=0x4C10239C:0x001910F0 execute=0x001910F0 execute=0x00193760
PON_FUNC(0x0019E350) void hkIterativeLinearCastAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkCdPointCollector& collector,
                                                                       hkCdPointCollector* startCollector) {
    const hkLinearCastInputM& in = (const hkLinearCastInputM&)input;
    int typeA = ((hkShape*)bodyA.m_shape)->getType();
    int typeB = ((hkShape*)bodyB.m_shape)->getType();
    hkAgentGetClosestPointsFunc func = in.m_dispatcher->m_getClosestPointsFuncs[typeA][typeB];
    hkIterativeLinearCast(bodyA, bodyB, in, collector, startCollector,
                          [func](const hkCdBody& a, const hkCdBody& b, const hkCollisionInput& i, hkCdPointCollector& c) {
                              func(a, b, i, c);
                          });
}

// Slot 3 of the agents without a cast of their own: their slot 2.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=cast seeds=300
// PON_TEST: poke=0x4F000100:0x4C500000 poke=0x4C500008:0x00190F80 execute=0x00190F80 execute=0x00193760
PON_FUNC(0x0019E730) void hkIterativeLinearCastAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                 const hkCollisionInput& input,
                                                                 hkCdPointCollector& collector,
                                                                 hkCdPointCollector* startCollector) {
    hkIterativeLinearCast(bodyA, bodyB, (const hkLinearCastInputM&)input, collector, startCollector,
                          [this](const hkCdBody& a, const hkCdBody& b, const hkCollisionInput& i, hkCdPointCollector& c) {
                              getClosestPoints(a, b, i, c);
                          });
}
