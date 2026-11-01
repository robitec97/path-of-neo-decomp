// hkSolverBuffer.cpp - Havok library: the constraint solver's scratch buffer
// singleton (0x00206920-0x00206955).
//
// Library code reconstructed from the binary (no RTTI, no strings). A
// 0x4020-byte reference-counted object (singleton list node 0x002EA400,
// instance 0x003969EC, vftable 0x002B9FE0) holding a 16-byte aligned
// 0x4000-byte buffer. The solver step 0x001B5D30 (timer "MiNumJacobians",
// then the solver 0x0020D040) marks it in use (+0x10), lays its Jacobians and
// accumulators out in it (+8, +0xC) and takes stack memory from hkMemory when
// they do not fit. Class and field names are hypotheses.
#include "havok/hkbase/hkbase.h"

class hkSolverBuffer : public hkReferencedObject {
public:
    // The class operator delete (memory class 0x13) is the folded deleting
    // destructor 0x001835A0, slot 0 of the vftable.
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    hkSolverBuffer() {
        m_buffer = m_storage;
        m_bufferSize = sizeof(m_storage);
        m_inUse = false;
    }
    ~hkSolverBuffer();   // the folded empty destructor 0x001835D0
    static hkReferencedObject* create();

    char* m_buffer;      // 0x08: m_storage
    s32 m_bufferSize;    // 0x0C: 0x4000
    hkBool m_inUse;      // 0x10: set by the solver step while it uses the buffer
    __attribute__((aligned(16))) char m_storage[0x4000];   // 0x20
};
PON_OFFSET(hkSolverBuffer, m_inUse, 0x10);
PON_OFFSET(hkSolverBuffer, m_storage, 0x20);
PON_SIZE(hkSolverBuffer, 0x4020);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// The singleton's creation function (list node 0x002EA400): no NULL test of
// the allocation, like the other singletons.
// PON_TEST: ret=ptr use=mem stub=0x00182EE0:0x4C100000
PON_FUNC(0x00206920) hkReferencedObject* hkSolverBuffer::create() {
    return new hkSolverBuffer;
}
