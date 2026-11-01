// HavokStaticInitializers.cpp - the Havok library's C++ dynamic initializers and
// their atexit destructors, 0x0021A540-0x0021AEFF and 0x0021BA60-0x0021BCFF
// (MSVC `??__E` / `??__F` functions; see StaticInitializers.cpp).
//
// Observed: the last 50 entries of the initializer table (0x002CD4B8-0x002CD57C,
// 16-byte aligned code: the library was built separately) build Havok's static
// reflection objects: 40 hkClass objects (constructor 0x001854F0: eight
// arguments stored at +0x08..+0x24 after the hkReferencedObject header, vftable
// 0x002B0624; destructor through the thunk 0x001B3D10 to
// hkSerializable::~hkSerializable), two other objects (constructors 0x0019CD20,
// 0x001B3310), two cos(2 degrees) constants (inlined as the x87 fcos
// instruction), and link six singleton nodes into the list hkBaseSystem walks
// (head 0x0037B1B8). The first hkClass takes its name from a global pointer
// ("hkSerializable", 0x002E46F4).
//
// The Havok code itself is reconstructed separately (src/havok/); the
// constructors and destructors are bound here by address. Argument names of the
// hkClass constructor beyond the name and the parent are not known (a2..a5,
// then the member table and its count).
#include <pon/pon.h>

extern "C" {
int atexit(void (*fn)());      // CRT 0x001F99F2 (config/symbols.tsv)
double cos(double x);          // CRT 0x001F9FF4 (the port computes fcos with it)
}

struct StaticObject;           // an object seen only through its constructor and destructor
// hkSingletonInitNode (src/havok/hkbase/hkbase.h): creation function, next node, instance pointer.
struct SingletonNodeInit {
    void* m_createFunc;        // 0x00
    SingletonNodeInit* m_next; // 0x04
    void* m_value;             // 0x08
};

// MSVC inlined cos() of a constant as the x87 fcos instruction (no CRT call).
static inline x87 X87Cos(x87 angle) {
#ifdef PON_PORT
    return cos(angle);
#else
    __asm__("fcos" : "+t"(angle));
    return angle;
#endif
}

// ---- functions of other files (bound by address) ----------------------------------------------
// a destructor that stores hkBaseObject's vftable
void __thiscall hkBaseObject_Dtor_001835D0(void* self);
PON_REF(0x001835D0, &hkBaseObject_Dtor_001835D0);
// hkClass::hkClass (Havok; 8 stack arguments, ret 0x20)
void* __thiscall hkClass_Ctor_001854F0(void* self, const char* name, const void* parent, const void* a2, s32 a3, const void* a4, s32 a5, const void* members, s32 numMembers);
PON_REF(0x001854F0, &hkClass_Ctor_001854F0);
// a Havok constructor: clears +8, stores the vftable 0x002B17D0
void* __thiscall HavokObject_Ctor_0019CD20(void* self);
PON_REF(0x0019CD20, &HavokObject_Ctor_0019CD20);
// a Havok constructor: reference count (+6) 1, vftable 0x002B314C
void* __thiscall HavokObject_Ctor_001B3310(void* self);
PON_REF(0x001B3310, &HavokObject_Ctor_001B3310);
// hkSerializable::~hkSerializable through a thunk
void __thiscall hkSerializable_Dtor_001B3D10(void* self);
PON_REF(0x001B3D10, &hkSerializable_Dtor_001B3D10);

// ---- the objects (bound by address) ------------------------------------------------------------
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B0658[];
PON_REF(0x002B0658, &g_hkClassData_002B0658);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B06B8[];
PON_REF(0x002B06B8, &g_hkClassData_002B06B8);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B0738[];
PON_REF(0x002B0738, &g_hkClassData_002B0738);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B12A0[];
PON_REF(0x002B12A0, &g_hkClassData_002B12A0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1354[];
PON_REF(0x002B1354, &g_hkClassData_002B1354);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B138C[];
PON_REF(0x002B138C, &g_hkClassData_002B138C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B13B4[];
PON_REF(0x002B13B4, &g_hkClassData_002B13B4);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B13E4[];
PON_REF(0x002B13E4, &g_hkClassData_002B13E4);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1428[];
PON_REF(0x002B1428, &g_hkClassData_002B1428);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1448[];
PON_REF(0x002B1448, &g_hkClassData_002B1448);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1470[];
PON_REF(0x002B1470, &g_hkClassData_002B1470);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1480[];
PON_REF(0x002B1480, &g_hkClassData_002B1480);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1704[];
PON_REF(0x002B1704, &g_hkClassData_002B1704);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1724[];
PON_REF(0x002B1724, &g_hkClassData_002B1724);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1768[];
PON_REF(0x002B1768, &g_hkClassData_002B1768);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1788[];
PON_REF(0x002B1788, &g_hkClassData_002B1788);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1914[];
PON_REF(0x002B1914, &g_hkClassData_002B1914);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B193C[];
PON_REF(0x002B193C, &g_hkClassData_002B193C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B194C[];
PON_REF(0x002B194C, &g_hkClassData_002B194C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B197C[];
PON_REF(0x002B197C, &g_hkClassData_002B197C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B199C[];
PON_REF(0x002B199C, &g_hkClassData_002B199C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1B38[];
PON_REF(0x002B1B38, &g_hkClassData_002B1B38);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B1C08[];
PON_REF(0x002B1C08, &g_hkClassData_002B1C08);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2008[];
PON_REF(0x002B2008, &g_hkClassData_002B2008);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2080[];
PON_REF(0x002B2080, &g_hkClassData_002B2080);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B20A0[];
PON_REF(0x002B20A0, &g_hkClassData_002B20A0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2148[];
PON_REF(0x002B2148, &g_hkClassData_002B2148);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B21B8[];
PON_REF(0x002B21B8, &g_hkClassData_002B21B8);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2268[];
PON_REF(0x002B2268, &g_hkClassData_002B2268);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2328[];
PON_REF(0x002B2328, &g_hkClassData_002B2328);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2458[];
PON_REF(0x002B2458, &g_hkClassData_002B2458);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B24F8[];
PON_REF(0x002B24F8, &g_hkClassData_002B24F8);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2788[];
PON_REF(0x002B2788, &g_hkClassData_002B2788);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2928[];
PON_REF(0x002B2928, &g_hkClassData_002B2928);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2CDC[];
PON_REF(0x002B2CDC, &g_hkClassData_002B2CDC);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2CFC[];
PON_REF(0x002B2CFC, &g_hkClassData_002B2CFC);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2DA0[];
PON_REF(0x002B2DA0, &g_hkClassData_002B2DA0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2E9C[];
PON_REF(0x002B2E9C, &g_hkClassData_002B2E9C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B2EC0[];
PON_REF(0x002B2EC0, &g_hkClassData_002B2EC0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B30A0[];
PON_REF(0x002B30A0, &g_hkClassData_002B30A0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B30BC[];
PON_REF(0x002B30BC, &g_hkClassData_002B30BC);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B3118[];
PON_REF(0x002B3118, &g_hkClassData_002B3118);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B341C[];
PON_REF(0x002B341C, &g_hkClassData_002B341C);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B3450[];
PON_REF(0x002B3450, &g_hkClassData_002B3450);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B34A0[];
PON_REF(0x002B34A0, &g_hkClassData_002B34A0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B3600[];
PON_REF(0x002B3600, &g_hkClassData_002B3600);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B3630[];
PON_REF(0x002B3630, &g_hkClassData_002B3630);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002B9FF4[];
PON_REF(0x002B9FF4, &g_hkClassData_002B9FF4);
extern const char* g_hkSerializableName_002E46F4;
PON_REF(0x002E46F4, &g_hkSerializableName_002E46F4);
extern SingletonNodeInit g_singletonNode_002E46F8;
PON_REF(0x002E46F8, &g_singletonNode_002E46F8);
extern SingletonNodeInit g_singletonNode_002E4714;
PON_REF(0x002E4714, &g_singletonNode_002E4714);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002E47A0[];
PON_REF(0x002E47A0, &g_hkClassData_002E47A0);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002E47A8[];
PON_REF(0x002E47A8, &g_hkClassData_002E47A8);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002E47AC[];
PON_REF(0x002E47AC, &g_hkClassData_002E47AC);
// Havok reflection data (.rdata/.data)
extern const u8 g_hkClassData_002E47B0[];
PON_REF(0x002E47B0, &g_hkClassData_002E47B0);
extern SingletonNodeInit g_singletonNode_002E4810;
PON_REF(0x002E4810, &g_singletonNode_002E4810);
extern SingletonNodeInit g_singletonNode_002E481C;
PON_REF(0x002E481C, &g_singletonNode_002E481C);
extern SingletonNodeInit g_singletonNode_002EA3F4;
PON_REF(0x002EA3F4, &g_singletonNode_002EA3F4);
extern SingletonNodeInit g_singletonNode_002EA400;
PON_REF(0x002EA400, &g_singletonNode_002EA400);
extern StaticObject g_hkSerializableClass_0037B178;
PON_REF(0x0037B178, &g_hkSerializableClass_0037B178);
extern SingletonNodeInit* g_hkSingletonList_0037B1B8;
PON_REF(0x0037B1B8, &g_hkSingletonList_0037B1B8);
extern StaticObject g_CinfoFunctionsClass_0037B1CC;
PON_REF(0x0037B1CC, &g_CinfoFunctionsClass_0037B1CC);
extern StaticObject g_hkClassClass_0037B1F4;
PON_REF(0x0037B1F4, &g_hkClassClass_0037B1F4);
extern StaticObject g_hkCollisionFilterClass_0037B220;
PON_REF(0x0037B220, &g_hkCollisionFilterClass_0037B220);
extern StaticObject g_hkBvTreeShapeClass_0037B248;
PON_REF(0x0037B248, &g_hkBvTreeShapeClass_0037B248);
extern StaticObject g_hkShapeCollectionClass_0037B270;
PON_REF(0x0037B270, &g_hkShapeCollectionClass_0037B270);
extern StaticObject g_hkShapeClass_0037B298;
PON_REF(0x0037B298, &g_hkShapeClass_0037B298);
extern StaticObject g_hkSphereRepShapeClass_0037B2C0;
PON_REF(0x0037B2C0, &g_hkSphereRepShapeClass_0037B2C0);
extern StaticObject g_hkConvexShapeClass_0037B2E8;
PON_REF(0x0037B2E8, &g_hkConvexShapeClass_0037B2E8);
extern StaticObject g_hkTriangleShapeClass_0037B310;
PON_REF(0x0037B310, &g_hkTriangleShapeClass_0037B310);
extern StaticObject g_hkCapsuleShapeClass_0037B338;
PON_REF(0x0037B338, &g_hkCapsuleShapeClass_0037B338);
extern StaticObject g_hkConvexWelderShapeClass_0037B360;
PON_REF(0x0037B360, &g_hkConvexWelderShapeClass_0037B360);
extern StaticObject g_hkTransformShapeClass_0037B388;
PON_REF(0x0037B388, &g_hkTransformShapeClass_0037B388);
extern StaticObject g_hkListShapeClass_0037B3B0;
PON_REF(0x0037B3B0, &g_hkListShapeClass_0037B3B0);
extern StaticObject g_hkObject_0037B3D8;
PON_REF(0x0037B3D8, &g_hkObject_0037B3D8);
extern StaticObject g_hkSphereShapeClass_0037B3E4;
PON_REF(0x0037B3E4, &g_hkSphereShapeClass_0037B3E4);
extern StaticObject g_hkBoxShapeClass_0037B40C;
PON_REF(0x0037B40C, &g_hkBoxShapeClass_0037B40C);
extern StaticObject g_hkConvexVerticesShapeClass_0037B434;
PON_REF(0x0037B434, &g_hkConvexVerticesShapeClass_0037B434);
extern f32 g_hkCos2Degrees_0037B45C;
PON_REF(0x0037B45C, &g_hkCos2Degrees_0037B45C);
extern f32 g_hkCos2DegreesB_0037B460;
PON_REF(0x0037B460, &g_hkCos2DegreesB_0037B460);
extern StaticObject g_hkRigidBodyClass_0037B464;
PON_REF(0x0037B464, &g_hkRigidBodyClass_0037B464);
extern StaticObject g_hkUnaryActionClass_0037B48C;
PON_REF(0x0037B48C, &g_hkUnaryActionClass_0037B48C);
extern StaticObject g_hkAabbPhantomClass_0037B4B4;
PON_REF(0x0037B4B4, &g_hkAabbPhantomClass_0037B4B4);
extern StaticObject g_hkSimpleShapePhantomClass_0037B4DC;
PON_REF(0x0037B4DC, &g_hkSimpleShapePhantomClass_0037B4DC);
extern StaticObject g_hkCachingShapePhantomClass_0037B504;
PON_REF(0x0037B504, &g_hkCachingShapePhantomClass_0037B504);
extern StaticObject g_hkRagdollConstraintClass_0037B52C;
PON_REF(0x0037B52C, &g_hkRagdollConstraintClass_0037B52C);
extern StaticObject g_hkLimitedHingeConstraintClass_0037B554;
PON_REF(0x0037B554, &g_hkLimitedHingeConstraintClass_0037B554);
extern StaticObject g_hkWorldClass_0037B57C;
PON_REF(0x0037B57C, &g_hkWorldClass_0037B57C);
extern StaticObject g_hkBallAndSocketConstraintClass_0037B5A4;
PON_REF(0x0037B5A4, &g_hkBallAndSocketConstraintClass_0037B5A4);
extern StaticObject g_hkEntityClass_0037B5CC;
PON_REF(0x0037B5CC, &g_hkEntityClass_0037B5CC);
extern StaticObject g_PropertyClass_0037B5F4;
PON_REF(0x0037B5F4, &g_PropertyClass_0037B5F4);
extern StaticObject g_hkWorldObjectClass_0037B61C;
PON_REF(0x0037B61C, &g_hkWorldObjectClass_0037B61C);
extern StaticObject g_hkActionClass_0037B644;
PON_REF(0x0037B644, &g_hkActionClass_0037B644);
extern StaticObject g_hkConstraintClass_0037B66C;
PON_REF(0x0037B66C, &g_hkConstraintClass_0037B66C);
extern StaticObject g_hkPhantomClass_0037B694;
PON_REF(0x0037B694, &g_hkPhantomClass_0037B694);
extern StaticObject g_hkShapePhantomClass_0037B6BC;
PON_REF(0x0037B6BC, &g_hkShapePhantomClass_0037B6BC);
extern StaticObject g_hkRigidConstraintClass_0037B6E4;
PON_REF(0x0037B6E4, &g_hkRigidConstraintClass_0037B6E4);
extern StaticObject g_hkObject_0037B70C;
PON_REF(0x0037B70C, &g_hkObject_0037B70C);
extern StaticObject g_hkEntityDeactivatorClass_0037B714;
PON_REF(0x0037B714, &g_hkEntityDeactivatorClass_0037B714);
extern StaticObject g_hkRigidBodyDeactivatorClass_0037B73C;
PON_REF(0x0037B73C, &g_hkRigidBodyDeactivatorClass_0037B73C);
extern StaticObject g_hkFakeRigidBodyDeactivatorClass_0037B764;
PON_REF(0x0037B764, &g_hkFakeRigidBodyDeactivatorClass_0037B764);
extern StaticObject g_hkSpatialRigidBodyDeactivatorClass_0037B78C;
PON_REF(0x0037B78C, &g_hkSpatialRigidBodyDeactivatorClass_0037B78C);
extern StaticObject g_hkConvexSweepShapeClass_0037B85C;
PON_REF(0x0037B85C, &g_hkConvexSweepShapeClass_0037B85C);
extern StaticObject g_hkNullCollisionFilterClass_003969F0;
PON_REF(0x003969F0, &g_hkNullCollisionFilterClass_003969F0);

// ---- the initializers in table order, each after its atexit destructor -------------------------

// The atexit destructor of g_hkSerializableClass_0037B178.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA60) void DynamicDtor_hkSerializableClass_0037B178() {
    hkSerializable_Dtor_001B3D10(&g_hkSerializableClass_0037B178);
}

// The reflection class of hkSerializable: its name comes from a (non-constant) global
// pointer to "hkSerializable" (0x002E46F4), so the constructor runs at start-up.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A540) void DynamicInit_hkSerializableClass_0037B178() {
    hkClass_Ctor_001854F0(&g_hkSerializableClass_0037B178, g_hkSerializableName_002E46F4, NULL, NULL, 0, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkSerializableClass_0037B178);
}

// Links the singleton node 0x002E46F8 (creation function 0x00182B70, hkSerializableRegistry::create)
// at the head of the singleton list (its other fields are initialised statically).
// PON_TEST: ret=void seeds=8 poke=0x0037B1B8:{0|0x4E000010}
PON_FUNC(0x0021A570) void DynamicInit_singletonNode_002E46F8() {
    g_singletonNode_002E46F8.m_next = g_hkSingletonList_0037B1B8;
    g_hkSingletonList_0037B1B8 = &g_singletonNode_002E46F8;
}

// Links the singleton node 0x002E4714 (creation function 0x001838E0, hkBaseSystemHook::create)
// at the head of the singleton list (its other fields are initialised statically).
// PON_TEST: ret=void seeds=8 poke=0x0037B1B8:{0|0x4E000010}
PON_FUNC(0x0021A590) void DynamicInit_singletonNode_002E4714() {
    g_singletonNode_002E4714.m_next = g_hkSingletonList_0037B1B8;
    g_hkSingletonList_0037B1B8 = &g_singletonNode_002E4714;
}

// The atexit destructor of g_CinfoFunctionsClass_0037B1CC: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA80) void DynamicDtor_CinfoFunctionsClass_0037B1CC() {
    hkSerializable_Dtor_001B3D10(&g_CinfoFunctionsClass_0037B1CC);
}

// Constructs the reflection class g_CinfoFunctionsClass_0037B1CC ("CinfoFunctions").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A5B0) void DynamicInit_CinfoFunctionsClass_0037B1CC() {
    hkClass_Ctor_001854F0(&g_CinfoFunctionsClass_0037B1CC, "CinfoFunctions", NULL, NULL, 0x18, NULL, 0, g_hkClassData_002B0658, 6);
    atexit(DynamicDtor_CinfoFunctionsClass_0037B1CC);
}

// The atexit destructor of g_hkClassClass_0037B1F4: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA70) void DynamicDtor_hkClassClass_0037B1F4() {
    hkSerializable_Dtor_001B3D10(&g_hkClassClass_0037B1F4);
}

// Constructs the reflection class g_hkClassClass_0037B1F4 ("hkClass").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A5E0) void DynamicInit_hkClassClass_0037B1F4() {
    hkClass_Ctor_001854F0(&g_hkClassClass_0037B1F4, "hkClass", &g_hkSerializableClass_0037B178, g_hkClassData_002B0738, 0x20, NULL, 0, g_hkClassData_002B06B8, 8);
    atexit(DynamicDtor_hkClassClass_0037B1F4);
}

// The atexit destructor of g_hkCollisionFilterClass_0037B220: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BA90) void DynamicDtor_hkCollisionFilterClass_0037B220() {
    hkSerializable_Dtor_001B3D10(&g_hkCollisionFilterClass_0037B220);
}

// Constructs the reflection class g_hkCollisionFilterClass_0037B220 ("hkCollisionFilter").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A620) void DynamicInit_hkCollisionFilterClass_0037B220() {
    hkClass_Ctor_001854F0(&g_hkCollisionFilterClass_0037B220, "hkCollisionFilter", &g_hkSerializableClass_0037B178, NULL, 1, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkCollisionFilterClass_0037B220);
}

// The atexit destructor of g_hkBvTreeShapeClass_0037B248: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BAA0) void DynamicDtor_hkBvTreeShapeClass_0037B248() {
    hkSerializable_Dtor_001B3D10(&g_hkBvTreeShapeClass_0037B248);
}

// Constructs the reflection class g_hkBvTreeShapeClass_0037B248 ("hkBvTreeShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A650) void DynamicInit_hkBvTreeShapeClass_0037B248() {
    hkClass_Ctor_001854F0(&g_hkBvTreeShapeClass_0037B248, "hkBvTreeShape", &g_hkShapeClass_0037B298, NULL, 8, NULL, 0, g_hkClassData_002B12A0, 1);
    atexit(DynamicDtor_hkBvTreeShapeClass_0037B248);
}

// The atexit destructor of g_hkShapeCollectionClass_0037B270: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BAB0) void DynamicDtor_hkShapeCollectionClass_0037B270() {
    hkSerializable_Dtor_001B3D10(&g_hkShapeCollectionClass_0037B270);
}

// Constructs the reflection class g_hkShapeCollectionClass_0037B270 ("hkShapeCollection").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A680) void DynamicInit_hkShapeCollectionClass_0037B270() {
    hkClass_Ctor_001854F0(&g_hkShapeCollectionClass_0037B270, "hkShapeCollection", &g_hkShapeClass_0037B298, NULL, 4, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkShapeCollectionClass_0037B270);
}

// The atexit destructor of g_hkShapeClass_0037B298: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BAC0) void DynamicDtor_hkShapeClass_0037B298() {
    hkSerializable_Dtor_001B3D10(&g_hkShapeClass_0037B298);
}

// Constructs the reflection class g_hkShapeClass_0037B298 ("hkShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A6B0) void DynamicInit_hkShapeClass_0037B298() {
    hkClass_Ctor_001854F0(&g_hkShapeClass_0037B298, "hkShape", &g_hkSerializableClass_0037B178, NULL, 4, NULL, 0, g_hkClassData_002B1354, 1);
    atexit(DynamicDtor_hkShapeClass_0037B298);
}

// The atexit destructor of g_hkSphereRepShapeClass_0037B2C0: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BAD0) void DynamicDtor_hkSphereRepShapeClass_0037B2C0() {
    hkSerializable_Dtor_001B3D10(&g_hkSphereRepShapeClass_0037B2C0);
}

// Constructs the reflection class g_hkSphereRepShapeClass_0037B2C0 ("hkSphereRepShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A6E0) void DynamicInit_hkSphereRepShapeClass_0037B2C0() {
    hkClass_Ctor_001854F0(&g_hkSphereRepShapeClass_0037B2C0, "hkSphereRepShape", &g_hkShapeClass_0037B298, NULL, 4, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkSphereRepShapeClass_0037B2C0);
}

// The atexit destructor of g_hkConvexShapeClass_0037B2E8: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BAE0) void DynamicDtor_hkConvexShapeClass_0037B2E8() {
    hkSerializable_Dtor_001B3D10(&g_hkConvexShapeClass_0037B2E8);
}

// Constructs the reflection class g_hkConvexShapeClass_0037B2E8 ("hkConvexShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A710) void DynamicInit_hkConvexShapeClass_0037B2E8() {
    hkClass_Ctor_001854F0(&g_hkConvexShapeClass_0037B2E8, "hkConvexShape", &g_hkSphereRepShapeClass_0037B2C0, NULL, 8, NULL, 0, g_hkClassData_002B138C, 1);
    atexit(DynamicDtor_hkConvexShapeClass_0037B2E8);
}

// The atexit destructor of g_hkTriangleShapeClass_0037B310: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BAF0) void DynamicDtor_hkTriangleShapeClass_0037B310() {
    hkSerializable_Dtor_001B3D10(&g_hkTriangleShapeClass_0037B310);
}

// Constructs the reflection class g_hkTriangleShapeClass_0037B310 ("hkTriangleShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A740) void DynamicInit_hkTriangleShapeClass_0037B310() {
    hkClass_Ctor_001854F0(&g_hkTriangleShapeClass_0037B310, "hkTriangleShape", &g_hkConvexShapeClass_0037B2E8, g_hkClassData_002B13E4, 0x40, NULL, 0, g_hkClassData_002B13B4, 3);
    atexit(DynamicDtor_hkTriangleShapeClass_0037B310);
}

// The atexit destructor of g_hkCapsuleShapeClass_0037B338: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB00) void DynamicDtor_hkCapsuleShapeClass_0037B338() {
    hkSerializable_Dtor_001B3D10(&g_hkCapsuleShapeClass_0037B338);
}

// Constructs the reflection class g_hkCapsuleShapeClass_0037B338 ("hkCapsuleShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A780) void DynamicInit_hkCapsuleShapeClass_0037B338() {
    hkClass_Ctor_001854F0(&g_hkCapsuleShapeClass_0037B338, "hkCapsuleShape", &g_hkConvexShapeClass_0037B2E8, g_hkClassData_002B1448, 0x30, NULL, 0, g_hkClassData_002B1428, 2);
    atexit(DynamicDtor_hkCapsuleShapeClass_0037B338);
}

// The atexit destructor of g_hkConvexWelderShapeClass_0037B360: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB10) void DynamicDtor_hkConvexWelderShapeClass_0037B360() {
    hkSerializable_Dtor_001B3D10(&g_hkConvexWelderShapeClass_0037B360);
}

// Constructs the reflection class g_hkConvexWelderShapeClass_0037B360 ("hkConvexWelderShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A7C0) void DynamicInit_hkConvexWelderShapeClass_0037B360() {
    hkClass_Ctor_001854F0(&g_hkConvexWelderShapeClass_0037B360, "hkConvexWelderShape", &g_hkShapeClass_0037B298, g_hkClassData_002B1480, 8, NULL, 0, g_hkClassData_002B1470, 1);
    atexit(DynamicDtor_hkConvexWelderShapeClass_0037B360);
}

// The atexit destructor of g_hkTransformShapeClass_0037B388: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB20) void DynamicDtor_hkTransformShapeClass_0037B388() {
    hkSerializable_Dtor_001B3D10(&g_hkTransformShapeClass_0037B388);
}

// Constructs the reflection class g_hkTransformShapeClass_0037B388 ("hkTransformShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A800) void DynamicInit_hkTransformShapeClass_0037B388() {
    hkClass_Ctor_001854F0(&g_hkTransformShapeClass_0037B388, "hkTransformShape", &g_hkShapeClass_0037B298, g_hkClassData_002B1724, 0x50, NULL, 0, g_hkClassData_002B1704, 2);
    atexit(DynamicDtor_hkTransformShapeClass_0037B388);
}

// The atexit destructor of g_hkListShapeClass_0037B3B0: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB30) void DynamicDtor_hkListShapeClass_0037B3B0() {
    hkSerializable_Dtor_001B3D10(&g_hkListShapeClass_0037B3B0);
}

// Constructs the reflection class g_hkListShapeClass_0037B3B0 ("hkListShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A840) void DynamicInit_hkListShapeClass_0037B3B0() {
    hkClass_Ctor_001854F0(&g_hkListShapeClass_0037B3B0, "hkListShape", &g_hkShapeCollectionClass_0037B270, g_hkClassData_002B1788, 0x1C, NULL, 0, g_hkClassData_002B1768, 2);
    atexit(DynamicDtor_hkListShapeClass_0037B3B0);
}

// The atexit destructor of g_hkObject_0037B3D8: a destructor that stores hkBaseObject's vftable.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB40) void DynamicDtor_hkObject_0037B3D8() {
    hkBaseObject_Dtor_001835D0(&g_hkObject_0037B3D8);
}

// Constructs g_hkObject_0037B3D8 (a Havok constructor: clears +8, stores the vftable 0x002B17D0) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A880) void DynamicInit_hkObject_0037B3D8() {
    HavokObject_Ctor_0019CD20(&g_hkObject_0037B3D8);
    atexit(DynamicDtor_hkObject_0037B3D8);
}

// The atexit destructor of g_hkSphereShapeClass_0037B3E4: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB50) void DynamicDtor_hkSphereShapeClass_0037B3E4() {
    hkSerializable_Dtor_001B3D10(&g_hkSphereShapeClass_0037B3E4);
}

// Constructs the reflection class g_hkSphereShapeClass_0037B3E4 ("hkSphereShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A8A0) void DynamicInit_hkSphereShapeClass_0037B3E4() {
    hkClass_Ctor_001854F0(&g_hkSphereShapeClass_0037B3E4, "hkSphereShape", &g_hkConvexShapeClass_0037B2E8, g_hkClassData_002B1914, 8, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkSphereShapeClass_0037B3E4);
}

// The atexit destructor of g_hkBoxShapeClass_0037B40C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB60) void DynamicDtor_hkBoxShapeClass_0037B40C() {
    hkSerializable_Dtor_001B3D10(&g_hkBoxShapeClass_0037B40C);
}

// Constructs the reflection class g_hkBoxShapeClass_0037B40C ("hkBoxShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A8D0) void DynamicInit_hkBoxShapeClass_0037B40C() {
    hkClass_Ctor_001854F0(&g_hkBoxShapeClass_0037B40C, "hkBoxShape", &g_hkConvexShapeClass_0037B2E8, g_hkClassData_002B194C, 0x20, NULL, 0, g_hkClassData_002B193C, 1);
    atexit(DynamicDtor_hkBoxShapeClass_0037B40C);
}

// The atexit destructor of g_hkConvexVerticesShapeClass_0037B434: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB70) void DynamicDtor_hkConvexVerticesShapeClass_0037B434() {
    hkSerializable_Dtor_001B3D10(&g_hkConvexVerticesShapeClass_0037B434);
}

// Constructs the reflection class g_hkConvexVerticesShapeClass_0037B434 ("hkConvexVerticesShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A910) void DynamicInit_hkConvexVerticesShapeClass_0037B434() {
    hkClass_Ctor_001854F0(&g_hkConvexVerticesShapeClass_0037B434, "hkConvexVerticesShape", &g_hkConvexShapeClass_0037B2E8, g_hkClassData_002B199C, 0x20, NULL, 0, g_hkClassData_002B197C, 2);
    atexit(DynamicDtor_hkConvexVerticesShapeClass_0037B434);
}

// g_hkCos2Degrees_0037B45C = cos(2 degrees), inlined by MSVC as the x87 fcos instruction (the angle,
// a double, is not the exact 2 degrees).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A950) void DynamicInit_hkCos2Degrees_0037B45C() {
    g_hkCos2Degrees_0037B45C = (f32)X87Cos(0.034906586856492394);
}

// g_hkCos2DegreesB_0037B460 = cos(2 degrees), inlined by MSVC as the x87 fcos instruction (the angle,
// a double, is not the exact 2 degrees).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A960) void DynamicInit_hkCos2DegreesB_0037B460() {
    g_hkCos2DegreesB_0037B460 = (f32)X87Cos(0.034906586856492394);
}

// The atexit destructor of g_hkRigidBodyClass_0037B464: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB80) void DynamicDtor_hkRigidBodyClass_0037B464() {
    hkSerializable_Dtor_001B3D10(&g_hkRigidBodyClass_0037B464);
}

// Constructs the reflection class g_hkRigidBodyClass_0037B464 ("hkRigidBody").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A970) void DynamicInit_hkRigidBodyClass_0037B464() {
    hkClass_Ctor_001854F0(&g_hkRigidBodyClass_0037B464, "hkRigidBody", &g_hkEntityClass_0037B5CC, g_hkClassData_002B1C08, 0xC0, g_hkClassData_002E47A0, 2, g_hkClassData_002B1B38, 0xD);
    atexit(DynamicDtor_hkRigidBodyClass_0037B464);
}

// The atexit destructor of g_hkUnaryActionClass_0037B48C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BB90) void DynamicDtor_hkUnaryActionClass_0037B48C() {
    hkSerializable_Dtor_001B3D10(&g_hkUnaryActionClass_0037B48C);
}

// Constructs the reflection class g_hkUnaryActionClass_0037B48C ("hkUnaryAction").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A9B0) void DynamicInit_hkUnaryActionClass_0037B48C() {
    hkClass_Ctor_001854F0(&g_hkUnaryActionClass_0037B48C, "hkUnaryAction", &g_hkActionClass_0037B644, NULL, 8, NULL, 0, g_hkClassData_002B2008, 1);
    atexit(DynamicDtor_hkUnaryActionClass_0037B48C);
}

// The atexit destructor of g_hkAabbPhantomClass_0037B4B4: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BBA0) void DynamicDtor_hkAabbPhantomClass_0037B4B4() {
    hkSerializable_Dtor_001B3D10(&g_hkAabbPhantomClass_0037B4B4);
}

// Constructs the reflection class g_hkAabbPhantomClass_0037B4B4 ("hkAabbPhantom").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021A9E0) void DynamicInit_hkAabbPhantomClass_0037B4B4() {
    hkClass_Ctor_001854F0(&g_hkAabbPhantomClass_0037B4B4, "hkAabbPhantom", &g_hkPhantomClass_0037B694, g_hkClassData_002B20A0, 0x40, NULL, 0, g_hkClassData_002B2080, 2);
    atexit(DynamicDtor_hkAabbPhantomClass_0037B4B4);
}

// The atexit destructor of g_hkSimpleShapePhantomClass_0037B4DC: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BBB0) void DynamicDtor_hkSimpleShapePhantomClass_0037B4DC() {
    hkSerializable_Dtor_001B3D10(&g_hkSimpleShapePhantomClass_0037B4DC);
}

// Constructs the reflection class g_hkSimpleShapePhantomClass_0037B4DC ("hkSimpleShapePhantom").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AA20) void DynamicInit_hkSimpleShapePhantomClass_0037B4DC() {
    hkClass_Ctor_001854F0(&g_hkSimpleShapePhantomClass_0037B4DC, "hkSimpleShapePhantom", &g_hkShapePhantomClass_0037B6BC, g_hkClassData_002B2148, 0x60, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkSimpleShapePhantomClass_0037B4DC);
}

// The atexit destructor of g_hkCachingShapePhantomClass_0037B504: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BBC0) void DynamicDtor_hkCachingShapePhantomClass_0037B504() {
    hkSerializable_Dtor_001B3D10(&g_hkCachingShapePhantomClass_0037B504);
}

// Constructs the reflection class g_hkCachingShapePhantomClass_0037B504 ("hkCachingShapePhantom").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AA50) void DynamicInit_hkCachingShapePhantomClass_0037B504() {
    hkClass_Ctor_001854F0(&g_hkCachingShapePhantomClass_0037B504, "hkCachingShapePhantom", &g_hkShapePhantomClass_0037B6BC, g_hkClassData_002B21B8, 0x60, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkCachingShapePhantomClass_0037B504);
}

// The atexit destructor of g_hkRagdollConstraintClass_0037B52C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BBD0) void DynamicDtor_hkRagdollConstraintClass_0037B52C() {
    hkSerializable_Dtor_001B3D10(&g_hkRagdollConstraintClass_0037B52C);
}

// Constructs the reflection class g_hkRagdollConstraintClass_0037B52C ("hkRagdollConstraint").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AA80) void DynamicInit_hkRagdollConstraintClass_0037B52C() {
    hkClass_Ctor_001854F0(&g_hkRagdollConstraintClass_0037B52C, "hkRagdollConstraint", &g_hkRigidConstraintClass_0037B6E4, g_hkClassData_002B2328, 0x90, NULL, 0, g_hkClassData_002B2268, 0xC);
    atexit(DynamicDtor_hkRagdollConstraintClass_0037B52C);
}

// The atexit destructor of g_hkLimitedHingeConstraintClass_0037B554: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BBE0) void DynamicDtor_hkLimitedHingeConstraintClass_0037B554() {
    hkSerializable_Dtor_001B3D10(&g_hkLimitedHingeConstraintClass_0037B554);
}

// Constructs the reflection class g_hkLimitedHingeConstraintClass_0037B554 ("hkLimitedHingeConstraint").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AAC0) void DynamicInit_hkLimitedHingeConstraintClass_0037B554() {
    hkClass_Ctor_001854F0(&g_hkLimitedHingeConstraintClass_0037B554, "hkLimitedHingeConstraint", &g_hkRigidConstraintClass_0037B6E4, g_hkClassData_002B24F8, 0x90, NULL, 0, g_hkClassData_002B2458, 0xA);
    atexit(DynamicDtor_hkLimitedHingeConstraintClass_0037B554);
}

// The atexit destructor of g_hkWorldClass_0037B57C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BBF0) void DynamicDtor_hkWorldClass_0037B57C() {
    hkSerializable_Dtor_001B3D10(&g_hkWorldClass_0037B57C);
}

// Constructs the reflection class g_hkWorldClass_0037B57C ("hkWorld").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AB00) void DynamicInit_hkWorldClass_0037B57C() {
    hkClass_Ctor_001854F0(&g_hkWorldClass_0037B57C, "hkWorld", &g_hkSerializableClass_0037B178, g_hkClassData_002B2928, 0x90, g_hkClassData_002E47A8, 1, g_hkClassData_002B2788, 0x1A);
    atexit(DynamicDtor_hkWorldClass_0037B57C);
}

// The atexit destructor of g_hkBallAndSocketConstraintClass_0037B5A4: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC00) void DynamicDtor_hkBallAndSocketConstraintClass_0037B5A4() {
    hkSerializable_Dtor_001B3D10(&g_hkBallAndSocketConstraintClass_0037B5A4);
}

// Constructs the reflection class g_hkBallAndSocketConstraintClass_0037B5A4 ("hkBallAndSocketConstraint").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AB40) void DynamicInit_hkBallAndSocketConstraintClass_0037B5A4() {
    hkClass_Ctor_001854F0(&g_hkBallAndSocketConstraintClass_0037B5A4, "hkBallAndSocketConstraint", &g_hkRigidConstraintClass_0037B6E4, g_hkClassData_002B2CFC, 0x30, NULL, 0, g_hkClassData_002B2CDC, 2);
    atexit(DynamicDtor_hkBallAndSocketConstraintClass_0037B5A4);
}

// The atexit destructor of g_hkEntityClass_0037B5CC: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC10) void DynamicDtor_hkEntityClass_0037B5CC() {
    hkSerializable_Dtor_001B3D10(&g_hkEntityClass_0037B5CC);
}

// Constructs the reflection class g_hkEntityClass_0037B5CC ("hkEntity").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AB80) void DynamicInit_hkEntityClass_0037B5CC() {
    hkClass_Ctor_001854F0(&g_hkEntityClass_0037B5CC, "hkEntity", &g_hkWorldObjectClass_0037B61C, NULL, 0x1C, g_hkClassData_002E47AC, 1, g_hkClassData_002B2DA0, 2);
    atexit(DynamicDtor_hkEntityClass_0037B5CC);
}

// The atexit destructor of g_PropertyClass_0037B5F4: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC30) void DynamicDtor_PropertyClass_0037B5F4() {
    hkSerializable_Dtor_001B3D10(&g_PropertyClass_0037B5F4);
}

// Constructs the reflection class g_PropertyClass_0037B5F4 ("Property").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021ABC0) void DynamicInit_PropertyClass_0037B5F4() {
    hkClass_Ctor_001854F0(&g_PropertyClass_0037B5F4, "Property", NULL, NULL, 8, NULL, 0, g_hkClassData_002B2E9C, 2);
    atexit(DynamicDtor_PropertyClass_0037B5F4);
}

// The atexit destructor of g_hkWorldObjectClass_0037B61C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC20) void DynamicDtor_hkWorldObjectClass_0037B61C() {
    hkSerializable_Dtor_001B3D10(&g_hkWorldObjectClass_0037B61C);
}

// Constructs the reflection class g_hkWorldObjectClass_0037B61C ("hkWorldObject").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021ABF0) void DynamicInit_hkWorldObjectClass_0037B61C() {
    hkClass_Ctor_001854F0(&g_hkWorldObjectClass_0037B61C, "hkWorldObject", &g_hkSerializableClass_0037B178, NULL, 0x18, g_hkClassData_002E47B0, 1, g_hkClassData_002B2EC0, 4);
    atexit(DynamicDtor_hkWorldObjectClass_0037B61C);
}

// The atexit destructor of g_hkActionClass_0037B644: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC40) void DynamicDtor_hkActionClass_0037B644() {
    hkSerializable_Dtor_001B3D10(&g_hkActionClass_0037B644);
}

// Constructs the reflection class g_hkActionClass_0037B644 ("hkAction").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AC30) void DynamicInit_hkActionClass_0037B644() {
    hkClass_Ctor_001854F0(&g_hkActionClass_0037B644, "hkAction", &g_hkSerializableClass_0037B178, NULL, 4, NULL, 0, g_hkClassData_002B30A0, 1);
    atexit(DynamicDtor_hkActionClass_0037B644);
}

// The atexit destructor of g_hkConstraintClass_0037B66C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC50) void DynamicDtor_hkConstraintClass_0037B66C() {
    hkSerializable_Dtor_001B3D10(&g_hkConstraintClass_0037B66C);
}

// Constructs the reflection class g_hkConstraintClass_0037B66C ("hkConstraint").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AC60) void DynamicInit_hkConstraintClass_0037B66C() {
    hkClass_Ctor_001854F0(&g_hkConstraintClass_0037B66C, "hkConstraint", &g_hkSerializableClass_0037B178, NULL, 0xC, NULL, 0, g_hkClassData_002B30BC, 3);
    atexit(DynamicDtor_hkConstraintClass_0037B66C);
}

// The atexit destructor of g_hkPhantomClass_0037B694: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC60) void DynamicDtor_hkPhantomClass_0037B694() {
    hkSerializable_Dtor_001B3D10(&g_hkPhantomClass_0037B694);
}

// Constructs the reflection class g_hkPhantomClass_0037B694 ("hkPhantom").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AC90) void DynamicInit_hkPhantomClass_0037B694() {
    hkClass_Ctor_001854F0(&g_hkPhantomClass_0037B694, "hkPhantom", &g_hkWorldObjectClass_0037B61C, NULL, 0x18, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkPhantomClass_0037B694);
}

// The atexit destructor of g_hkShapePhantomClass_0037B6BC: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC70) void DynamicDtor_hkShapePhantomClass_0037B6BC() {
    hkSerializable_Dtor_001B3D10(&g_hkShapePhantomClass_0037B6BC);
}

// Constructs the reflection class g_hkShapePhantomClass_0037B6BC ("hkShapePhantom").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021ACC0) void DynamicInit_hkShapePhantomClass_0037B6BC() {
    hkClass_Ctor_001854F0(&g_hkShapePhantomClass_0037B6BC, "hkShapePhantom", &g_hkPhantomClass_0037B694, NULL, 0x60, NULL, 0, g_hkClassData_002B3118, 1);
    atexit(DynamicDtor_hkShapePhantomClass_0037B6BC);
}

// The atexit destructor of g_hkRigidConstraintClass_0037B6E4: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC80) void DynamicDtor_hkRigidConstraintClass_0037B6E4() {
    hkSerializable_Dtor_001B3D10(&g_hkRigidConstraintClass_0037B6E4);
}

// Constructs the reflection class g_hkRigidConstraintClass_0037B6E4 ("hkRigidConstraint").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021ACF0) void DynamicInit_hkRigidConstraintClass_0037B6E4() {
    hkClass_Ctor_001854F0(&g_hkRigidConstraintClass_0037B6E4, "hkRigidConstraint", &g_hkConstraintClass_0037B66C, NULL, 0xC, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkRigidConstraintClass_0037B6E4);
}

// The atexit destructor of g_hkObject_0037B70C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BC90) void DynamicDtor_hkObject_0037B70C() {
    hkSerializable_Dtor_001B3D10(&g_hkObject_0037B70C);
}

// Constructs g_hkObject_0037B70C (a Havok constructor: reference count (+6) 1, vftable 0x002B314C) and registers its destructor.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AD20) void DynamicInit_hkObject_0037B70C() {
    HavokObject_Ctor_001B3310(&g_hkObject_0037B70C);
    atexit(DynamicDtor_hkObject_0037B70C);
}

// The atexit destructor of g_hkEntityDeactivatorClass_0037B714: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BCA0) void DynamicDtor_hkEntityDeactivatorClass_0037B714() {
    hkSerializable_Dtor_001B3D10(&g_hkEntityDeactivatorClass_0037B714);
}

// Constructs the reflection class g_hkEntityDeactivatorClass_0037B714 ("hkEntityDeactivator").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AD40) void DynamicInit_hkEntityDeactivatorClass_0037B714() {
    hkClass_Ctor_001854F0(&g_hkEntityDeactivatorClass_0037B714, "hkEntityDeactivator", &g_hkSerializableClass_0037B178, NULL, 1, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkEntityDeactivatorClass_0037B714);
}

// The atexit destructor of g_hkRigidBodyDeactivatorClass_0037B73C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BCB0) void DynamicDtor_hkRigidBodyDeactivatorClass_0037B73C() {
    hkSerializable_Dtor_001B3D10(&g_hkRigidBodyDeactivatorClass_0037B73C);
}

// Constructs the reflection class g_hkRigidBodyDeactivatorClass_0037B73C ("hkRigidBodyDeactivator").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AD70) void DynamicInit_hkRigidBodyDeactivatorClass_0037B73C() {
    hkClass_Ctor_001854F0(&g_hkRigidBodyDeactivatorClass_0037B73C, "hkRigidBodyDeactivator", &g_hkEntityDeactivatorClass_0037B714, NULL, 1, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkRigidBodyDeactivatorClass_0037B73C);
}

// The atexit destructor of g_hkFakeRigidBodyDeactivatorClass_0037B764: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BCC0) void DynamicDtor_hkFakeRigidBodyDeactivatorClass_0037B764() {
    hkSerializable_Dtor_001B3D10(&g_hkFakeRigidBodyDeactivatorClass_0037B764);
}

// Constructs the reflection class g_hkFakeRigidBodyDeactivatorClass_0037B764 ("hkFakeRigidBodyDeactivator").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021ADA0) void DynamicInit_hkFakeRigidBodyDeactivatorClass_0037B764() {
    hkClass_Ctor_001854F0(&g_hkFakeRigidBodyDeactivatorClass_0037B764, "hkFakeRigidBodyDeactivator", &g_hkRigidBodyDeactivatorClass_0037B73C, g_hkClassData_002B341C, 1, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkFakeRigidBodyDeactivatorClass_0037B764);
}

// The atexit destructor of g_hkSpatialRigidBodyDeactivatorClass_0037B78C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BCD0) void DynamicDtor_hkSpatialRigidBodyDeactivatorClass_0037B78C() {
    hkSerializable_Dtor_001B3D10(&g_hkSpatialRigidBodyDeactivatorClass_0037B78C);
}

// Constructs the reflection class g_hkSpatialRigidBodyDeactivatorClass_0037B78C ("hkSpatialRigidBodyDeactivator").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021ADD0) void DynamicInit_hkSpatialRigidBodyDeactivatorClass_0037B78C() {
    hkClass_Ctor_001854F0(&g_hkSpatialRigidBodyDeactivatorClass_0037B78C, "hkSpatialRigidBodyDeactivator", &g_hkRigidBodyDeactivatorClass_0037B73C, g_hkClassData_002B34A0, 0x14, NULL, 0, g_hkClassData_002B3450, 5);
    atexit(DynamicDtor_hkSpatialRigidBodyDeactivatorClass_0037B78C);
}

// The atexit destructor of g_hkConvexSweepShapeClass_0037B85C: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BCE0) void DynamicDtor_hkConvexSweepShapeClass_0037B85C() {
    hkSerializable_Dtor_001B3D10(&g_hkConvexSweepShapeClass_0037B85C);
}

// Constructs the reflection class g_hkConvexSweepShapeClass_0037B85C ("hkConvexSweepShape").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AE10) void DynamicInit_hkConvexSweepShapeClass_0037B85C() {
    hkClass_Ctor_001854F0(&g_hkConvexSweepShapeClass_0037B85C, "hkConvexSweepShape", &g_hkConvexShapeClass_0037B2E8, g_hkClassData_002B3630, 0x14, NULL, 0, g_hkClassData_002B3600, 3);
    atexit(DynamicDtor_hkConvexSweepShapeClass_0037B85C);
}

// Links the singleton node 0x002E4810 (creation function 0x001BF570)
// at the head of the singleton list (its other fields are initialised statically).
// PON_TEST: ret=void seeds=8 poke=0x0037B1B8:{0|0x4E000010}
PON_FUNC(0x0021AE50) void DynamicInit_singletonNode_002E4810() {
    g_singletonNode_002E4810.m_next = g_hkSingletonList_0037B1B8;
    g_hkSingletonList_0037B1B8 = &g_singletonNode_002E4810;
}

// Links the singleton node 0x002E481C (creation function 0x001BF5E0)
// at the head of the singleton list (its other fields are initialised statically).
// PON_TEST: ret=void seeds=8 poke=0x0037B1B8:{0|0x4E000010}
PON_FUNC(0x0021AE70) void DynamicInit_singletonNode_002E481C() {
    g_singletonNode_002E481C.m_next = g_hkSingletonList_0037B1B8;
    g_hkSingletonList_0037B1B8 = &g_singletonNode_002E481C;
}

// Links the singleton node 0x002EA3F4 (creation function 0x002064D0)
// at the head of the singleton list (its other fields are initialised statically).
// PON_TEST: ret=void seeds=8 poke=0x0037B1B8:{0|0x4E000010}
PON_FUNC(0x0021AE90) void DynamicInit_singletonNode_002EA3F4() {
    g_singletonNode_002EA3F4.m_next = g_hkSingletonList_0037B1B8;
    g_hkSingletonList_0037B1B8 = &g_singletonNode_002EA3F4;
}

// Links the singleton node 0x002EA400 (creation function 0x00206920)
// at the head of the singleton list (its other fields are initialised statically).
// PON_TEST: ret=void seeds=8 poke=0x0037B1B8:{0|0x4E000010}
PON_FUNC(0x0021AEB0) void DynamicInit_singletonNode_002EA400() {
    g_singletonNode_002EA400.m_next = g_hkSingletonList_0037B1B8;
    g_hkSingletonList_0037B1B8 = &g_singletonNode_002EA400;
}

// The atexit destructor of g_hkNullCollisionFilterClass_003969F0: hkSerializable::~hkSerializable (through the thunk 0x001B3D10).
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021BCF0) void DynamicDtor_hkNullCollisionFilterClass_003969F0() {
    hkSerializable_Dtor_001B3D10(&g_hkNullCollisionFilterClass_003969F0);
}

// Constructs the reflection class g_hkNullCollisionFilterClass_003969F0 ("hkNullCollisionFilter").
// PON_TEST: ret=void seeds=8
PON_FUNC(0x0021AED0) void DynamicInit_hkNullCollisionFilterClass_003969F0() {
    hkClass_Ctor_001854F0(&g_hkNullCollisionFilterClass_003969F0, "hkNullCollisionFilter", &g_hkCollisionFilterClass_0037B220, g_hkClassData_002B9FF4, 1, NULL, 0, NULL, 0);
    atexit(DynamicDtor_hkNullCollisionFilterClass_003969F0);
}
