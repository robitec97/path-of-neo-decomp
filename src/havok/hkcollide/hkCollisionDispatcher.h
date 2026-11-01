// hkCollisionDispatcher.h - Havok's collision dispatcher and the shape type
// numbers (library code 0x001975B0-0x001999AF, src/havok/hkcollide/; Havok
// part 3). Shared with the other files of 0x00194000-0x0019FFFF; edit
// additively.
//
// Shape type names are Havok's own strings (the type-name function 0x00199850:
// "HK_SHAPE_CONVEX" ...). The dispatcher's name comes from the game's
// declaration (SX2CollisionAgents.cpp, the world's dispatcher at hkWorld+0xC8)
// and the library's message "Agent handling types <%s-%s> would override more
// specialized agent <%s-%s> ..."; field and method names are descriptive
// (hypotheses).
#pragma once
#include "havok/hkcollide/hkcollide.h"

// ---- shape types (0x00199850's strings) ----------------------------------------------------
enum hkShapeType {
    HK_SHAPE_CONVEX = 1,
    HK_SHAPE_COLLECTION = 2,
    HK_SHAPE_BV_TREE = 3,
    HK_SHAPE_SPHERE = 4,
    HK_SHAPE_TRIANGLE = 5,
    HK_SHAPE_BOX = 6,
    HK_SHAPE_CAPSULE = 7,
    HK_SHAPE_CONVEX_VERTICES = 8,
    HK_SHAPE_MULTI_SPHERE = 9,
    HK_SHAPE_LIST = 10,
    HK_SHAPE_TRIANGLE_COLLECTION = 11,
    HK_SHAPE_MULTI_RAY = 12,
    HK_SHAPE_HEIGHT_FIELD = 13,
    HK_SHAPE_SAMPLED_HEIGHT_FIELD = 14,
    HK_SHAPE_TRI_PATCH = 15,
    HK_SHAPE_SPHERE_REP = 16,
    HK_SHAPE_BV = 17,
    HK_SHAPE_PLANE = 18,
    HK_SHAPE_MOPP = 19,
    HK_SHAPE_TRANSFORM = 21,
    HK_SHAPE_PHANTOM_CALLBACK = 22,
    HK_SHAPE_UTILITY_CONVEX_SWEEP = 23,
    HK_SHAPE_USER0 = 24,
    HK_SHAPE_MAX_ID = 32,
    HK_SHAPE_ALL = -1,
};

// The name of a shape type ("unknown" for others; cdecl, 0x00199850).
const char* hkGetShapeTypeName(int type);

// ---- the dispatcher -------------------------------------------------------------------------
// One registration (0x1C bytes): the type pair, the checks switch at the time
// it was made, and the functions.
struct hkAgentRegistration {
    s32 m_typeA;                        // 0x00
    s32 m_typeB;                        // 0x04
    u8 m_checkEnabled;                  // 0x08
    hkCollisionAgentFuncs m_funcs;      // 0x0C
};
PON_SIZE(hkAgentRegistration, 0x1C);

// An alternate type rule: shapes of m_type are also handled as m_alternate.
struct hkShapeInheritance {
    s32 m_type;                         // 0x00
    s32 m_alternate;                    // 0x04
};
PON_SIZE(hkShapeInheritance, 8);

// Who installed a table entry: the registered type pair and how many alternate
// type steps away it was (100: none).
struct hkAgentEntryInfo {
    s8 m_typeA;
    s8 m_typeB;
    s8 m_depth;
};
PON_SIZE(hkAgentEntryInfo, 3);

// vftable 0x002B0F44 (the deleting destructor only); 0x4DA8 bytes; memory
// class 0x22 (the deleting destructor 0x00197D80).
class hkCollisionDispatcher : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(0x22)
    hkCollisionDispatcher(hkAgentCreateFunc defaultCreateFunc, hkReferencedObject* qualityObject);   // 0x00197BF0
    ~hkCollisionDispatcher();                                                                  // 0x00197CA0

    void resetCreationFunctions();                                                             // 0x001975B0
    void setEnableChecks(bool enable);                                                         // 0x00197630
    void setQualityObject(hkReferencedObject* object, int quality);                           // 0x00197640
    void updateTableWithAgent(const hkCollisionAgentFuncs* funcs, int typeA, int typeB, int registeredA,
                              int registeredB, int depth);                                     // 0x001976B0
    void addTypeMask(int type, int alternate, int depth);                                      // 0x00197900
    void registerCollisionAgent(const hkCollisionAgentFuncs* funcs, int typeA, int typeB);     // 0x00197970
    void registerAlternateShapeType(int type, int alternate);                                  // 0x00197A90

    hkAgentCreateFunc m_defaultCreateFunc;                          // 0x0008
    hkReferencedObject* m_qualityObjects[8][8];                     // 0x000C (reference counted)
    u32 m_typeMasks[HK_SHAPE_MAX_ID];                               // 0x010C: a type and its alternates (bits)
    hkAgentCreateFunc m_createFuncs[HK_SHAPE_MAX_ID][HK_SHAPE_MAX_ID];                     // 0x018C
    hkAgentGetPenetrationsFunc m_getPenetrationsFuncs[HK_SHAPE_MAX_ID][HK_SHAPE_MAX_ID];   // 0x118C
    hkAgentGetClosestPointsFunc m_getClosestPointsFuncs[HK_SHAPE_MAX_ID][HK_SHAPE_MAX_ID]; // 0x218C
    hkAgentLinearCastFunc m_linearCastFuncs[HK_SHAPE_MAX_ID][HK_SHAPE_MAX_ID];             // 0x318C
    hkAgentEntryInfo m_entryInfo[HK_SHAPE_MAX_ID][HK_SHAPE_MAX_ID];  // 0x418C
    u8 m_tablesBuilt;                                               // 0x4D8C: an agent was registered
    u8 m_checkEnabled;                                              // 0x4D8D
    u8 m_4D8E[2];
    hkArray<hkShapeInheritance> m_shapeInheritance;                 // 0x4D90
    hkArray<hkAgentRegistration> m_agentRegistrations;              // 0x4D9C
};
PON_OFFSET(hkCollisionDispatcher, m_qualityObjects, 0x000C);
PON_OFFSET(hkCollisionDispatcher, m_typeMasks, 0x010C);
PON_OFFSET(hkCollisionDispatcher, m_createFuncs, 0x018C);
PON_OFFSET(hkCollisionDispatcher, m_getPenetrationsFuncs, 0x118C);
PON_OFFSET(hkCollisionDispatcher, m_getClosestPointsFuncs, 0x218C);
PON_OFFSET(hkCollisionDispatcher, m_linearCastFuncs, 0x318C);
PON_OFFSET(hkCollisionDispatcher, m_entryInfo, 0x418C);
PON_OFFSET(hkCollisionDispatcher, m_tablesBuilt, 0x4D8C);
PON_OFFSET(hkCollisionDispatcher, m_shapeInheritance, 0x4D90);
PON_OFFSET(hkCollisionDispatcher, m_agentRegistrations, 0x4D9C);
PON_SIZE(hkCollisionDispatcher, 0x4DA8);
