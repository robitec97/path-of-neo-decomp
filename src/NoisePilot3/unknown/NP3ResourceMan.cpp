// NP3ResourceMan.cpp - CNP3ResourceMan (see NP3ResourceMan.h), 0x000D591D-
// 0x000D5DC6, with the CSingleton<CNP3ResourceMan> members and two
// CChain<CNP3ResourceManRequest> members the compiler emitted here.
//
// Bounds (no __FILE__ string): the .rdata of this unit holds the
// "CNP3ResourceMan::..." messages (0x0029044C-0x002907EF) with the
// CSingleton<CNP3ResourceMan> (0x002905B4) and CNP3ResourceMan (0x002906B8)
// vftables among them, after NP3PresetInstance.cpp's last message. The code
// starts with requestUnload (0x000D591D) and ends with requestLoad
// (0x000D5CE3). The request's code follows from 0x000D5DC7 (its load(), whose
// message says "CNP3ResourceMan::load()"); no .rdata gap separates the two
// classes, so the split into two files follows the classes (a hypothesis), as
// does the file name.
#include "NoisePilot3/unknown/NP3ResourceMan.h"

#include "unknown/RimTrace.h"

// ---- other translation units -------------------------------------------------------------
// CChain<CNP3ResourceManRequest>'s members are NP3.cpp's specializations
// (NP3Chains.h); getFirst is the folded 0x00013833 (config/symbols.d/NP3.tsv).

// The out-of-line copy of the inline ~CSingleton<CNP3ResourceMan> (a generated
// function), by address: the scalar deleting destructor calls it.
void __thiscall CSingleton_NP3ResourceMan_Dtor_000D5A04(void* self);
PON_REF(0x000D5A04, &CSingleton_NP3ResourceMan_Dtor_000D5A04);

// The list's virtual members are called through a pointer, so that clang keeps
// them virtual as MSVC did.
static inline CChain<CNP3ResourceManRequest>* np3Requests(CNP3ResourceMan* self) {
    return &self->m_requests;
}

// "rm": a set-up manager at `this` whose list has the real vftable.
// PON_FIXTURE rm: poke=0x4F000104:{0|1|1|1|1} poke=0x4F000108:0x0028D01C

// ==== CNP3ResourceMan (1/2) ==========================================================================

// Requests a request's unload.
// PON_TEST: conv=thiscall args={0|3} ret=int use=rm stub=0x000E4FD4:{0|0x40500100|0x40500100} stub=0x000D5DE9:{0|1}
PON_FUNC(0x000D591D) BOOL CNP3ResourceMan::requestUnload(s32 handle) {
    if (!m_isSetup)
        return FALSE;
    CNP3ResourceManRequest* request = np3Requests(this)->getElement(handle);
    if (!request) {
        RimTrace("CNP3ResourceMan::requestUnload():  Failed to get target Request!\n");
        return FALSE;
    }
    if (request->unload() == TRUE)
        RimTrace("CNP3ResourceMan::requestUnload():  Unloading file %s\n", request->m_name);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|3},ptr,int,int ret=int use=rm stub=0x000E4FD4:{0|0x40500100|0x40500100}
// PON_TEST: stub=0x000D5DF5:{0|1}
PON_FUNC(0x000D596C) BOOL CNP3ResourceMan::setRequestCallback(s32 handle, NP3ResourceCallback callback, u32 user1,
                                                              u32 user2) {
    if (!m_isSetup)
        return FALSE;
    CNP3ResourceManRequest* request = np3Requests(this)->getElement(handle);
    if (!request) {
        RimTrace("CNP3ResourceMan::setRequestCallback():  Failed to get target Request!\n");
        return FALSE;
    }
    if (!request->setCallback(callback, user1, user2)) {
        RimTrace("CNP3ResourceMan::setRequestCallback():  Failed to set Request callback params!\n");
        return FALSE;
    }
    return TRUE;
}

// Shuts the request down and removes it from the list.
// PON_TEST: conv=thiscall args={0|3} ret=int poke=0x4F000108:0x0028D01C stub=0x00014878:{0x40500100}
// PON_TEST: stub=0x000CDFCC:{0|1}
PON_FUNC(0x000D59B5) BOOL CNP3ResourceMan::removeRequest(s32 handle) {
    CChain<CNP3ResourceManRequest>* requests = np3Requests(this);
    (*requests)[handle]->shutdown();
    if (!requests->remove(handle, NULL)) {
        RimTrace("CNP3ResourceMan::removeRequest():  Failed to remove Request from list!\n");
        return FALSE;
    }
    return TRUE;
}

// ==== CSingleton<CNP3ResourceMan> =====================================================================

// PON_TEST: conv=thiscall ret=ptr
template <> PON_FUNC(0x000D59F2) CSingleton<CNP3ResourceMan>::CSingleton() {}

// 0x000D5A04: inline, so that ~CNP3ResourceMan inlines it as MSVC did; its
// out-of-line copy is a generated function. The empty statement keeps clang
// from skipping the vptr store.
template <> inline __attribute__((used)) CSingleton<CNP3ResourceMan>::~CSingleton() {
    ;
}

// Slot 0 of the CSingleton<CNP3ResourceMan> vftable (compiler-generated).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
template <> PON_FUNC(0x000D5A0F) void* CSingleton<CNP3ResourceMan>::scalarDeletingDestructor(u32 flags) {
    CSingleton_NP3ResourceMan_Dtor_000D5A04(this);
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// ==== CNP3ResourceMan (2/2) ==========================================================================

// Appends a copy of the request; a failed append removes what it left.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int poke=0x4F000108:0x0028D01C stub=0x000F18C8:{0|0|1|1}
// PON_TEST: out=0x000F18C8:1:{-1|4|4} stub=0x000D59B5:{0|1}
PON_FUNC(0x000D5A2B) BOOL CNP3ResourceMan::addRequest(const CNP3ResourceManRequest* request, s32* outHandle) {
    s32 handle = -1;
    if (np3Requests(this)->append(request, &handle)) {
        *outHandle = handle;
        return TRUE;
    }
    RimTrace("CNP3ResourceMan::addRequest():  Failed to add Request to list!\n");
    if (handle != -1)
        removeRequest(handle);
    return FALSE;
}

// CChain<CNP3ResourceManRequest>::isFull (the kept copy of this instance's).
// PON_TEST: conv=thiscall ret=int poke=0x4F00011C:{0|0|0|2} poke=0x4F000104:{0|1|1} poke=0x4F000124:0x4F000100
// PON_TEST: poke=0x4F00010C:{3|4} stub=0x000CE4E0:{4}
template <> PON_FUNC(0x000D5A7A) BOOL CChain<CNP3ResourceManRequest>::isFull() const {
    if (m_growBy != 0)
        return FALSE;
    return getCount() == getCapacity();
}

// Requests every request's unload but one's.
// PON_TEST: conv=thiscall args={-1|3} ret=int use=rm stub=0x00013833:{-1|3|5} stub=0x000CE4F9:{5|3|-1|-1}
// PON_TEST: stub=0x000D591D:{0|1}
PON_FUNC(0x000D5AA1) BOOL CNP3ResourceMan::requestUnloadAll(s32 except) {
    if (!m_isSetup)
        return FALSE;
    CChain<CNP3ResourceManRequest>* requests = &m_requests;
    for (s32 i = requests->getFirst(); i != -1; i = requests->getNext(i)) {
        if (except != i) {
            if (!requestUnload(i))
                RimTrace("CNP3ResourceMan::requestUnloadAll():  Failed to unload request!\n");
        }
    }
    return TRUE;
}

// Updates every request; finished ones (no longer set up) are removed.
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000108:0x0028D01C stub=0x00013833:{-1|3|5}
// PON_TEST: stub=0x000CE4F9:{5|-1|3|-1} stub=0x00014878:{0x40500100} poke=0x40500104:{0|1} stub=0x000D6351:{1|1|1|0}
// PON_TEST: stub=0x000D59B5:{1}
PON_FUNC(0x000D5AF1) BOOL CNP3ResourceMan::updateRequests() {
    CChain<CNP3ResourceManRequest>* requests = np3Requests(this);
    s32 i = requests->getFirst();
    while (i != -1) {
        CNP3ResourceManRequest* request = (*requests)[i];
        if (!request->update()) {
            RimTrace("CNP3ResourceMan::updateRequests():  Failed to update Request!\n");
            return FALSE;
        }
        s32 next = requests->getNext(i);
        if (!request->m_isSetup)
            removeRequest(i);
        i = next;
    }
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|1} stub=0x000D5AF1:{0|1}
PON_FUNC(0x000D5B59) BOOL CNP3ResourceMan::update() {
    if (!m_isSetup)
        return FALSE;
    if (!updateRequests()) {
        RimTrace("CNP3ResourceMan::update():  Failed to update Requests!\n");
        return FALSE;
    }
    return TRUE;
}

// Unloads everything (one last update), removes every request and resets.
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|1|2} stub=0x00013833:{-1|3|5} stub=0x000CE4F9:{5|-1|3|-1}
PON_FUNC(0x000D5B7A) BOOL CNP3ResourceMan::shutdown() {
    if (m_isSetup == TRUE) {
        requestUnloadAll(-1);
        update();
    }
    CChain<CNP3ResourceManRequest>* requests = &m_requests;
    s32 i = requests->getFirst();
    while (i != -1) {
        s32 next = requests->getNext(i);
        removeRequest(i);
        i = next;
    }
    requests->shutdown();
    m_budget = 0xFFFFFFFF;
    m_isSetup = FALSE;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000D5BD5) CNP3ResourceMan::CNP3ResourceMan() {
    m_isSetup = FALSE;
    m_budget = 0xFFFFFFFF;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000D5BF7) CNP3ResourceMan::~CNP3ResourceMan() {
    shutdown();
}

// A list of 0x30 requests (fixed).
// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000104:{0|0|1} stub=0x000CEDE0:{0|1}
PON_FUNC(0x000D5C4A) BOOL CNP3ResourceMan::setup(u32 budget) {
    BOOL ok = FALSE;
    if (m_isSetup == TRUE)
        return TRUE;
    if (m_requests.setup(0x30, 0, NULL, NULL)) {
        m_budget = budget;
        m_isSetup = TRUE;
        ok = TRUE;
    } else {
        RimTrace("CNP3ResourceMan::setup():  Failed to setup Request list!\n");
        shutdown();
    }
    return ok;
}

// The index the next added link will get (the chain grows when it is full and
// has a growth step), -1 when there is none. Descriptive name; a
// CChain<CNP3ResourceManRequest> member emitted here (bound as a free
// function, it is not in Chain.h; NP3.cpp's 0x000CF513 is CNP3Preset's).
// PON_TEST: conv=thiscall ret=int seeds=128 poke=0x4F000104:{0|1|1|1} poke=0x4F000124:{0x4F000100|0x4F800100}
// PON_TEST: poke=0x4F000118:{0|0x40000100} poke=0x4F800118:{0|0x40100100} poke=0x40000100:5 poke=0x40100100:9
// PON_TEST: poke=0x4F800104:{0|1} poke=0x4F800124:0x4F000100 poke=0x4F00010C:{2|4} stub=0x000CE4E0:{4}
// PON_TEST: poke=0x4F00011C:{0|2} stub=0x000CFBC3:{0|1}
PON_FUNC(0x000D5C96) s32 __thiscall CChain_NP3ResourceManRequest_GetFreeIndex_000D5C96(
    CChain<CNP3ResourceManRequest>* chain) {
    if (!chain->m_isSetup)
        return -1;
    if (!chain->m_root->m_free) {
        if (chain->m_root->getCount() == chain->m_root->getCapacity() && chain->m_growBy != 0)
            chain->grow();
        if (!chain->m_root->m_free)
            return -1;
    }
    return chain->m_root->m_free->m_index;
}

// Starts loading a local WAD: a new request (set up with the next free index)
// is added and its load started.
// PON_TEST: conv=thiscall args=ptr,ptr,int,int,ptr ret=int seeds=128 use=rm stub=0x000D5A7A:{0|0|0|0|1}
// PON_TEST: stub=0x000D5C96:{3|-1} stub=0x000D653F:{1|1|1|0} stub=0x000D5A2B:{1|1|0} out=0x000D5A2B:1:{4|7}
// PON_TEST: stub=0x00014878:{0x40500100} stub=0x000D5DC7:{0|1}
PON_FUNC(0x000D5CE3) BOOL CNP3ResourceMan::requestLoad(const char* name, NP3ResourceCallback callback, u32 user1,
                                                      u32 user2, s32* outHandle) {
    CNP3ResourceManRequest request;
    s32 handle = -1;
    if (!m_isSetup)
        return FALSE;
    CChain<CNP3ResourceManRequest>* requests = np3Requests(this);
    if (requests->isFull() == TRUE) {
        RimTrace("CNP3ResourceMan::requestLoad():  Request list is full!\n");
        return FALSE;
    }
    if (!request.setup(CChain_NP3ResourceManRequest_GetFreeIndex_000D5C96(requests), name, callback, user1, user2)) {
        RimTrace("CNP3ResourceMan::requestLoad():  Failed to setup new Request!\n");
        return FALSE;
    }
    if (!addRequest(&request, &handle)) {
        RimTrace("CNP3ResourceMan::requestLoad():  Failed to add new Request!\n");
        return FALSE;
    }
    (*requests)[handle]->load();
    RimTrace("CNP3ResourceMan::requestLoad():  Loading file %s, handle %u\n", request.m_name, handle);
    *outHandle = handle;
    return TRUE;
}
