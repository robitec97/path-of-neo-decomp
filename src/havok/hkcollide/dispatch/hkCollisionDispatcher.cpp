// hkCollisionDispatcher.cpp - Havok library (hkcollide): the collision
// dispatcher (0x001975B0-0x00197DA7): tables of agent functions for every pair
// of shape types, filled from agent registrations and alternate shape types.
// .rdata: the warning text 0x002B0E80 and the vftable 0x002B0F44.
//
// Not reconstructed: 0x00197BC0 (the registrations array's destructor, called
// only by this object's exception unwind funclet 0x0021753F).
#include "havok/hkcollide/hkCollisionDispatcher.h"

// The empty function every pair without an agent gets (hkFoldedStubs.cpp).
void hkEmptyFunction_001D66A0();

extern const char g_hkDispatcherOverrideWarning_002B0E80[];   // "Agent handling types <%s-%s> would override ..."
PON_REF(0x002B0E80, &g_hkDispatcherOverrideWarning_002B0E80);
PON_REF(0x00199850, &hkGetShapeTypeName);   // hkAgentRegisterUtil.cpp

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "rules": the alternate type rules (this+0x4D90) at 0x4D000000, 0-4 of capacity
// 4 or 8 (or not owned), entries (4,1) (5,1) (1,16) (11,2) (12,4) (4,1).
// PON_FIXTURE rules: poke=0x4F004E90:0x4D000000 poke=0x4F004E94:{0|2|4|5} poke=0x4F004E98:{5|8|0x80000005}
// PON_FIXTURE rules: poke=0x4D000000:4 poke=0x4D000004:1 poke=0x4D000008:5 poke=0x4D00000C:1
// PON_FIXTURE rules: poke=0x4D000010:1 poke=0x4D000014:16 poke=0x4D000018:11 poke=0x4D00001C:2
// PON_FIXTURE rules: poke=0x4D000020:12 poke=0x4D000024:4 poke=0x4D000028:4 poke=0x4D00002C:1
// "regs": the agent registrations (this+0x4D9C) at 0x4D100000, 0-3 of capacity
// 3 or 4 (or not owned): types (4,5) (1,1) (4,5), checks byte, functions.
// PON_FIXTURE regs: poke=0x4F004E9C:0x4D100000 poke=0x4F004EA0:{0|1|3} poke=0x4F004EA4:{3|4|0x80000004}
// PON_FIXTURE regs: poke=0x4D100000:4 poke=0x4D100004:5 poke=0x4D100008:{0|1}
// PON_FIXTURE regs: poke=0x4D10001C:1 poke=0x4D100020:1 poke=0x4D100024:{1|0}
// PON_FIXTURE regs: poke=0x4D100038:4 poke=0x4D10003C:5 poke=0x4D100040:{0|0x101}
// "objects": two reference counted objects (fake vftables, slot 0 pops 4
// bytes: config/stub_stack_bytes.d/hkcollide_agents3.tsv) with counts 1 or more.
// PON_FIXTURE objects: poke=0x4C000000:0x4A610000 poke=0x4A610000:0x5A610000 poke=0x4C000004:0x10
// PON_FIXTURE objects: poke=0x4C000006:{1|2|0x7FFF} poke=0x4C000100:0x4A610000 poke=0x4C000104:0x10
// PON_FIXTURE objects: poke=0x4C000106:{2|1}

// ---- the tables -------------------------------------------------------------------------
// Every pair back to the default creation function and the empty query
// functions, no entry owner (depth 100).
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x001975B0) void hkCollisionDispatcher::resetCreationFunctions() {
    for (int a = 0; a < HK_SHAPE_MAX_ID; a++) {
        for (int b = 0; b < HK_SHAPE_MAX_ID; b++) {
            m_createFuncs[a][b] = m_defaultCreateFunc;
            m_getPenetrationsFuncs[a][b] = (hkAgentGetPenetrationsFunc)hkEmptyFunction_001D66A0;
            m_getClosestPointsFuncs[a][b] = (hkAgentGetClosestPointsFunc)hkEmptyFunction_001D66A0;
            m_linearCastFuncs[a][b] = (hkAgentLinearCastFunc)hkEmptyFunction_001D66A0;
            m_entryInfo[a][b].m_depth = 100;
        }
    }
}

// PON_TEST: conv=thiscall args={0|1|0x101|0x200} ret=void
PON_FUNC(0x00197630) void hkCollisionDispatcher::setEnableChecks(bool enable) {
    m_checkEnabled = enable;
}

// Installs `object` for every pair with quality `quality` (its row and its
// column), releasing what was there.
// PON_TEST: conv=thiscall args={0x4C000000|0x4C000100|ptr},{3|0|7} ret=void use=objects seeds=64
// PON_TEST: poke=0x4F00010C:0x4C000100 poke=0x4F000118:0x4C000000 poke=0x4F000138:0x4C000100
// PON_TEST: poke=0x4F000168:0x4C000100 poke=0x4F000170:0x4C000000 poke=0x4F000174:0x4C000100
// PON_TEST: poke=0x4F000178:0x4C000000 poke=0x4F000198:0x4C000100 poke=0x4F0001B8:0x4C000000
// PON_TEST: poke=0x4F0001D8:0x4C000100 poke=0x4F0001F8:0x4C000000 poke=0x4F000218:0x4C000100
// PON_TEST: poke=0x4F00016C:0x4C000000 poke=0x4F000164:0x4C000100 poke=0x4F000160:0x4C000100
// PON_TEST: poke=0x4F00017C:0x4C000000 poke=0x4F000168:0x4C000100
PON_FUNC(0x00197640) void hkCollisionDispatcher::setQualityObject(hkReferencedObject* object, int quality) {
    for (int i = 0; i < 8; i++) {
        object->addReference();
        m_qualityObjects[i][quality]->removeReference();
        m_qualityObjects[i][quality] = object;
        object->addReference();
        m_qualityObjects[quality][i]->removeReference();
        m_qualityObjects[quality][i] = object;
    }
}

// Installs an agent's functions for (typeA, typeB) and, through the alternate
// type rules, for every pair of types that inherit from them (depth: rule steps;
// -1 stands for all types and counts as a step). With the checks on, replacing
// an entry made by fewer steps formats a warning (the text is not used).
// PON_TEST: conv=thiscall args=ptr,{-1|1|4|-1},{-1|2|5|16},small,small,{0|1|2} ret=void use=rules
// PON_TEST: poke=0x4F004E8D:{0|1|1} seeds=48
PON_FUNC(0x001976B0) void hkCollisionDispatcher::updateTableWithAgent(const hkCollisionAgentFuncs* funcs, int typeA,
                                                                     int typeB, int registeredA, int registeredB,
                                                                     int depth) {
    m_tablesBuilt = 1;
    for (int i = 0; i < m_shapeInheritance.m_size; i++) {
        hkShapeInheritance& rule = m_shapeInheritance.m_data[i];
        if (rule.m_alternate == typeA)
            updateTableWithAgent(funcs, rule.m_type, typeB, registeredA, registeredB, depth + 1);
        else if (rule.m_alternate == typeB)
            updateTableWithAgent(funcs, typeA, rule.m_type, registeredA, registeredB, depth + 1);
    }
    int aStart = typeA, aEnd = typeA + 1;
    int bStart = typeB, bEnd = typeB + 1;
    if (typeA == HK_SHAPE_ALL) {
        depth++;
        aStart = 1;
        aEnd = HK_SHAPE_MAX_ID;
    }
    if (typeB == HK_SHAPE_ALL) {
        depth++;
        bStart = 1;
        bEnd = HK_SHAPE_MAX_ID;
    }
    for (int a = aStart; a < aEnd; a++) {
        for (int b = bStart; b < bEnd; b++) {
            m_createFuncs[a][b] = funcs->m_createFunc;
            m_getPenetrationsFuncs[a][b] = funcs->m_getPenetrationsFunc;
            m_getClosestPointsFuncs[a][b] = funcs->m_getClosestPointsFunc;
            m_linearCastFuncs[a][b] = funcs->m_linearCastFunc;
            hkAgentEntryInfo& info = m_entryInfo[a][b];
            if (m_checkEnabled && info.m_depth < depth) {
                char buf[1024];
                const char* oldA = hkGetShapeTypeName(info.m_typeA);
                const char* oldB = hkGetShapeTypeName(info.m_typeB);
                const char* newA = hkGetShapeTypeName(typeA);
                const char* newB = hkGetShapeTypeName(typeB);
                hkString::snprintf(buf, 1000, g_hkDispatcherOverrideWarning_002B0E80, newA, newB, oldA, oldB);
            }
            info.m_typeB = (s8)registeredB;
            info.m_depth = (s8)depth;
            info.m_typeA = (s8)registeredA;
        }
    }
}

// `type` takes the type bits of `alternate`, and so do the types whose
// alternate is `type`, recursively.
// PON_TEST: conv=thiscall args={4|1|11|0},{1|16|2},{0|1} ret=void use=rules seeds=48
PON_FUNC(0x00197900) void hkCollisionDispatcher::addTypeMask(int type, int alternate, int depth) {
    m_typeMasks[type] |= m_typeMasks[alternate];
    for (int i = 0; i < m_shapeInheritance.m_size; i++) {
        hkShapeInheritance& rule = m_shapeInheritance.m_data[i];
        if (rule.m_alternate == type)
            addTypeMask(rule.m_type, type, depth + 1);
    }
}

// Replaces any registration for the same pair, records this one and fills
// the tables.
// PON_TEST: conv=thiscall args=ptr,{4|1|4},{5|1|-1} ret=void use=regs seeds=64
// PON_TEST: poke=0x4F004E8D:{0|1}
PON_FUNC(0x00197970) void hkCollisionDispatcher::registerCollisionAgent(const hkCollisionAgentFuncs* funcs, int typeA,
                                                                       int typeB) {
    for (int i = 0; i < m_agentRegistrations.m_size; i++) {
        hkAgentRegistration& r = m_agentRegistrations.m_data[i];
        if (r.m_typeA == typeA && r.m_typeB == typeB) {
            m_agentRegistrations.m_size--;
            for (int j = i; j < m_agentRegistrations.m_size; j++)
                m_agentRegistrations.m_data[j] = m_agentRegistrations.m_data[j + 1];
            i--;
        }
    }
    if (m_agentRegistrations.m_size == (m_agentRegistrations.m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(&m_agentRegistrations, sizeof(hkAgentRegistration));
    hkAgentRegistration& r = m_agentRegistrations.m_data[m_agentRegistrations.m_size++];
    r.m_typeA = typeA;
    r.m_typeB = typeB;
    r.m_funcs = *funcs;
    r.m_checkEnabled = m_checkEnabled;
    updateTableWithAgent(funcs, typeA, typeB, typeA, typeB, 0);
}

// Shapes of `type` are also handled as `alternate`: once agents are in the
// tables, they are rebuilt from the registrations (each with the checks
// switch it was made with) before the rule is recorded.
// PON_TEST: conv=thiscall args={4|1|5},{1|16|1} ret=void use=rules use=regs seeds=64
// PON_TEST: poke=0x4F004E8C:{0|1|1} poke=0x4F004E8D:{1|0}
PON_FUNC(0x00197A90) void hkCollisionDispatcher::registerAlternateShapeType(int type, int alternate) {
    if (m_tablesBuilt) {
        resetCreationFunctions();
        u8 checkEnabled = m_checkEnabled;
        for (int i = 0; i < m_agentRegistrations.m_size; i++) {
            hkAgentRegistration& r = m_agentRegistrations.m_data[i];
            m_checkEnabled = r.m_checkEnabled;
            registerCollisionAgent(&r.m_funcs, r.m_typeA, r.m_typeB);
        }
        m_checkEnabled = checkEnabled;
    }
    for (int i = 0; i < m_shapeInheritance.m_size; i++) {
        hkShapeInheritance& rule = m_shapeInheritance.m_data[i];
        if (rule.m_type == type && rule.m_alternate == alternate) {
            m_shapeInheritance.m_size--;
            for (int j = i; j < m_shapeInheritance.m_size; j++)
                m_shapeInheritance.m_data[j] = m_shapeInheritance.m_data[j + 1];
            i--;
        }
    }
    addTypeMask(type, alternate, 0);
    if (m_shapeInheritance.m_size == (m_shapeInheritance.m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(&m_shapeInheritance, sizeof(hkShapeInheritance));
    hkShapeInheritance& rule = m_shapeInheritance.m_data[m_shapeInheritance.m_size++];
    rule.m_type = type;
    rule.m_alternate = alternate;
}

// ---- construction -------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,{0|0x4C000000} ret=ptr use=objects seeds=16
PON_FUNC(0x00197BF0) hkCollisionDispatcher::hkCollisionDispatcher(hkAgentCreateFunc defaultCreateFunc,
                                                                  hkReferencedObject* qualityObject) {
    m_defaultCreateFunc = defaultCreateFunc;
    m_shapeInheritance.m_data = 0;
    m_shapeInheritance.m_size = 0;
    m_shapeInheritance.m_capacityAndFlags = 0x80000000;
    m_agentRegistrations.m_capacityAndFlags = 0x80000000;
    m_agentRegistrations.m_data = 0;
    m_agentRegistrations.m_size = 0;
    m_tablesBuilt = 0;
    m_checkEnabled = 1;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            m_qualityObjects[i][j] = qualityObject;
            if (qualityObject)
                qualityObject->addReference();
        }
    }
    for (int i = 0; i < HK_SHAPE_MAX_ID; i++)
        m_typeMasks[i] = 1u << i;
    resetCreationFunctions();
}

// Releases the quality objects; frees the arrays' storage when owned.
// PON_TEST: conv=thiscall ret=void use=mem use=objects seeds=32
// PON_TEST: poke=0x4F00010C:0x4C000100 poke=0x4F000110:0 poke=0x4F000114:0x4C000000
// PON_TEST: poke=0x4F000168:0x4C000100 poke=0x4F00020C:0x4C000000 poke=0x4F000208:0
// PON_TEST: poke=0x4F004E98:{4|0x80000004|0x10} poke=0x4F004EA4:{0x80000000|3|0x10}
PON_FUNC(0x00197CA0) hkCollisionDispatcher::~hkCollisionDispatcher() {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            hkReferencedObject* object = m_qualityObjects[i][j];
            if (object)
                object->removeReference();
        }
    }
    if ((s32)m_agentRegistrations.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_agentRegistrations.m_data,
                                             (m_agentRegistrations.m_capacityAndFlags & 0x7FFFFFFF) *
                                                 sizeof(hkAgentRegistration),
                                             HK_MEMCLASS_ARRAY);
    if ((s32)m_shapeInheritance.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_shapeInheritance.m_data,
                                             (m_shapeInheritance.m_capacityAndFlags & 0x7FFFFFFF) *
                                                 sizeof(hkShapeInheritance),
                                             HK_MEMCLASS_ARRAY);
}
// 0x00197D80 is the deleting destructor (memory class 0x22):
// config/generated_functions.d/hkCollisionDispatcher.tsv.
