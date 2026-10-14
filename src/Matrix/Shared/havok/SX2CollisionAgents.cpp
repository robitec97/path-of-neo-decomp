// SX2CollisionAgents.cpp - registers Havok's collision agents with the world's
// collision dispatcher (0x000FF0B5).
//
// One function, its own translation unit: SX2CharacterController.cpp ends at
// 0x000FF0B4, and this object's .rdata is only the per-file FLT_EPSILON /
// FLT_MAX / pi triple at 0x0029EF10 (the next triple, 0x0029EF1C, starts the
// collision filter file). No __FILE__ string: the file name is a hypothesis
// (alphabetical between SX2CharacterController and SX2CollisionFilter, like
// the other files of Matrix\Shared\havok). The registration functions are
// Havok library code (one per agent type; each calls the dispatcher's
// registration 0x00197A90 for pairs of shape types).
#include "Matrix/Shared/havok/HavokLib.h"

// The world's collision dispatcher (hkWorld+0xC8). Only the byte the
// registration toggles is known: 0x00197630 stores its argument at +0x4D8D
// (name hypothesis: the "check agents" switch).
class hkCollisionDispatcher {
public:
    void setEnableChecks_00197630(bool enable);   // thiscall, one byte argument (ret 4)
};
PON_REF(0x00197630, &hkCollisionDispatcher::setEnableChecks_00197630);

// Library agent registrations (cdecl, the dispatcher as the only argument).
void hkAgent_Register_001997C0(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00199750(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00198D90(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00197540(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00195070(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00194220(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_001936F0(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00192950(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00191D30(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00191400(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00190EB0(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_001900E0(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_0018F430(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_0018D9C0(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00189620(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_001881E0(hkCollisionDispatcher* dispatcher);
void hkAgent_Register_00187390(hkCollisionDispatcher* dispatcher);
PON_REF(0x001997C0, &hkAgent_Register_001997C0);
PON_REF(0x00199750, &hkAgent_Register_00199750);
PON_REF(0x00198D90, &hkAgent_Register_00198D90);
PON_REF(0x00197540, &hkAgent_Register_00197540);
PON_REF(0x00195070, &hkAgent_Register_00195070);
PON_REF(0x00194220, &hkAgent_Register_00194220);
PON_REF(0x001936F0, &hkAgent_Register_001936F0);
PON_REF(0x00192950, &hkAgent_Register_00192950);
PON_REF(0x00191D30, &hkAgent_Register_00191D30);
PON_REF(0x00191400, &hkAgent_Register_00191400);
PON_REF(0x00190EB0, &hkAgent_Register_00190EB0);
PON_REF(0x001900E0, &hkAgent_Register_001900E0);
PON_REF(0x0018F430, &hkAgent_Register_0018F430);
PON_REF(0x0018D9C0, &hkAgent_Register_0018D9C0);
PON_REF(0x00189620, &hkAgent_Register_00189620);
PON_REF(0x001881E0, &hkAgent_Register_001881E0);
PON_REF(0x00187390, &hkAgent_Register_00187390);

// Called by the SX2Physics constructor (0x0010A416) with the new world's
// dispatcher. The checks are switched off around two registrations.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x000FF0B5) void SX2RegisterCollisionAgents(hkCollisionDispatcher* dispatcher) {
    hkAgent_Register_001997C0(dispatcher);
    hkAgent_Register_00199750(dispatcher);
    hkAgent_Register_00198D90(dispatcher);
    dispatcher->setEnableChecks_00197630(false);
    hkAgent_Register_00197540(dispatcher);
    dispatcher->setEnableChecks_00197630(true);
    dispatcher->setEnableChecks_00197630(false);
    hkAgent_Register_00195070(dispatcher);
    dispatcher->setEnableChecks_00197630(true);
    hkAgent_Register_00194220(dispatcher);
    hkAgent_Register_001936F0(dispatcher);
    hkAgent_Register_00192950(dispatcher);
    hkAgent_Register_00191D30(dispatcher);
    hkAgent_Register_00191400(dispatcher);
    hkAgent_Register_00190EB0(dispatcher);
    hkAgent_Register_001900E0(dispatcher);
    hkAgent_Register_0018F430(dispatcher);
    hkAgent_Register_0018D9C0(dispatcher);
    hkAgent_Register_00189620(dispatcher);
    hkAgent_Register_001881E0(dispatcher);
    hkAgent_Register_00187390(dispatcher);
}
