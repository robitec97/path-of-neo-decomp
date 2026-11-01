// hkShapeTypes.cpp - Havok library (hkcollide): the alternate shape types every
// world registers (0x001997C0) and the names of the shape types (0x00199850,
// strings 0x002B1010-0x002B127B). Function names are descriptive (hypotheses);
// the type names are Havok's strings.
#include "havok/hkcollide/hkCollisionDispatcher.h"

// Which shape types are also handled as which others (cdecl; called first by
// the game's SX2RegisterCollisionAgents 0x000FF0B5): the convex primitives as
// convex shapes, the collections, MOPP as a bounding volume tree, convex
// shapes as sphere-represented, planes and sampled height fields as height fields.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x001997C0) void hkRegisterAlternateShapeTypes(hkCollisionDispatcher* dispatcher) {
    dispatcher->registerAlternateShapeType(HK_SHAPE_SPHERE, HK_SHAPE_CONVEX);
    dispatcher->registerAlternateShapeType(HK_SHAPE_TRIANGLE, HK_SHAPE_CONVEX);
    dispatcher->registerAlternateShapeType(HK_SHAPE_BOX, HK_SHAPE_CONVEX);
    dispatcher->registerAlternateShapeType(HK_SHAPE_CAPSULE, HK_SHAPE_CONVEX);
    dispatcher->registerAlternateShapeType(HK_SHAPE_CONVEX_VERTICES, HK_SHAPE_CONVEX);
    dispatcher->registerAlternateShapeType(HK_SHAPE_UTILITY_CONVEX_SWEEP, HK_SHAPE_CONVEX);
    dispatcher->registerAlternateShapeType(HK_SHAPE_TRIANGLE_COLLECTION, HK_SHAPE_COLLECTION);
    dispatcher->registerAlternateShapeType(HK_SHAPE_LIST, HK_SHAPE_COLLECTION);
    dispatcher->registerAlternateShapeType(HK_SHAPE_MOPP, HK_SHAPE_BV_TREE);
    dispatcher->registerAlternateShapeType(HK_SHAPE_CONVEX, HK_SHAPE_SPHERE_REP);
    dispatcher->registerAlternateShapeType(HK_SHAPE_PLANE, HK_SHAPE_HEIGHT_FIELD);
    dispatcher->registerAlternateShapeType(HK_SHAPE_SAMPLED_HEIGHT_FIELD, HK_SHAPE_HEIGHT_FIELD);
}

// PON_TEST: args={-1|0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32|-2|0x80000000} ret=ptr seeds=200
PON_FUNC(0x00199850) const char* hkGetShapeTypeName(int type) {
    switch (type) {
    case HK_SHAPE_ALL: return "HK_SHAPE_ALL";
    case HK_SHAPE_CONVEX: return "HK_SHAPE_CONVEX";
    case HK_SHAPE_COLLECTION: return "HK_SHAPE_COLLECTION";
    case HK_SHAPE_BV_TREE: return "HK_SHAPE_BV_TREE";
    case HK_SHAPE_SPHERE: return "HK_SHAPE_SPHERE";
    case HK_SHAPE_TRIANGLE: return "HK_SHAPE_TRIANGLE";
    case HK_SHAPE_BOX: return "HK_SHAPE_BOX";
    case HK_SHAPE_CAPSULE: return "HK_SHAPE_CAPSULE";
    case HK_SHAPE_CONVEX_VERTICES: return "HK_SHAPE_CONVEX_VERTICES";
    case HK_SHAPE_MULTI_SPHERE: return "HK_SHAPE_MULTI_SPHERE";
    case HK_SHAPE_LIST: return "HK_SHAPE_LIST";
    case HK_SHAPE_TRIANGLE_COLLECTION: return "HK_SHAPE_TRIANGLE_COLLECTION";
    case HK_SHAPE_MULTI_RAY: return "HK_SHAPE_MULTI_RAY";
    case HK_SHAPE_HEIGHT_FIELD: return "HK_SHAPE_HEIGHT_FIELD";
    case HK_SHAPE_SAMPLED_HEIGHT_FIELD: return "HK_SHAPE_SAMPLED_HEIGHT_FIELD";
    case HK_SHAPE_TRI_PATCH: return "HK_SHAPE_TRI_PATCH";
    case HK_SHAPE_SPHERE_REP: return "HK_SHAPE_SPHERE_REP";
    case HK_SHAPE_BV: return "HK_SHAPE_BV";
    case HK_SHAPE_PLANE: return "HK_SHAPE_PLANE";
    case HK_SHAPE_MOPP: return "HK_SHAPE_MOPP";
    case HK_SHAPE_TRANSFORM: return "HK_SHAPE_TRANSFORM";
    case HK_SHAPE_PHANTOM_CALLBACK: return "HK_SHAPE_PHANTOM_CALLBACK";
    case HK_SHAPE_UTILITY_CONVEX_SWEEP: return "HK_SHAPE_UTILITY_CONVEX_SWEEP";
    case HK_SHAPE_USER0: return "HK_SHAPE_USER0";
    case HK_SHAPE_USER0 + 1: return "HK_SHAPE_USER1";
    case HK_SHAPE_USER0 + 2: return "HK_SHAPE_USER2";
    case HK_SHAPE_USER0 + 3: return "HK_SHAPE_USER3";
    case HK_SHAPE_USER0 + 4: return "HK_SHAPE_USER4";
    case HK_SHAPE_USER0 + 5: return "HK_SHAPE_USER5";
    case HK_SHAPE_USER0 + 6: return "HK_SHAPE_USER6";
    case HK_SHAPE_USER0 + 7: return "HK_SHAPE_USER7";
    default: return "unknown";
    }
}
