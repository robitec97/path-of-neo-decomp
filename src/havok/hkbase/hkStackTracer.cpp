// hkStackTracer.cpp - Havok library (hkbase): the stack tracer the default
// error handler uses for fatal messages (0x00185570-0x00185655). vftable
// 0x002B0654 (the deleting destructor 0x00185630 only); its destructor is the
// folded empty destructor 0x001835D0. Name hypothesis (the handler prints
// "Stack trace is:" before the frames).
//
// getStackTrace walks the x86 frame-pointer chain of its caller; the port has
// no such chain (wasm), so its variant reports no frames.
#include "havok/hkbase/hkbase.h"

extern const char g_hkStackTraceFmt_002B064C[];   // "0x%x\n"
PON_REF(0x002B064C, &g_hkStackTraceFmt_002B064C);

// Prints each address through the callback.
// PON_TEST: conv=thiscall args=ptr,{0|1|3},ptr,ptr ret=void poke=0x40000100:0x00183C60 poke=0x40000104:0x12345678
// PON_TEST: poke=0x40000108:0x00010000 deref=0x00185140:0:12 argmask=0x00185140:4:0 argmask=0x00185140:5:0
PON_FUNC(0x00185570) void hkStackTracer::dumpStackTrace(const u32* trace, int depth, PrintFunc func, void* context) {
    char buf[0x100];
    for (int i = 0; i < depth; i++) {
        hkString::snprintf(buf, 0x100, g_hkStackTraceFmt_002B064C, trace[i]);
        func(buf, context);
    }
}

// The return addresses of the caller's frames (EBP chain), at most maxDepth,
// while the frames lie above the current stack pointer.
// PON_TEST: conv=thiscall args=ptr,{0|1|20} ret=int
PON_FUNC(0x001855E0) int hkStackTracer::getStackTrace(u32* trace, int maxDepth) {
#ifdef PON_PORT
    (void)trace;
    (void)maxDepth;
    return 0;
#else
    const u32* frame;
    const u8* stack;
    __asm__ volatile("movl %%ebp, %0" : "=r"(frame));
    __asm__ volatile("movl %%esp, %0" : "=r"(stack));
    int n = 0;
    if (maxDepth > 0) {
        do {
            if ((u32)stack >= (u32)frame || frame == NULL)
                break;
            trace[n] = frame[1];
            frame = (const u32*)frame[0];
            n++;
        } while (n < maxDepth);
    }
    return n;
#endif
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00185620) hkStackTracer::hkStackTracer() {}
// 0x00185630 is the deleting destructor (hkBaseObject's operator delete,
// memory class 0x10): config/generated_functions.d/hkStackTracer.tsv.
