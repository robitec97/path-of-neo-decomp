// pon.h - project-wide annotations and basic types.
//
// Every reconstructed definition carries the original address it replaces.
// The address is encoded in the COFF section name, so the validation harness
// can read it straight from the object file:
//
//   PON_FUNC(0x0015672D) int main(...) { ... }        -> section .text$PON_0x0015672D
//   PON_DATA(0x002EEC88) Platform g_platform;          -> section .data$PON_0x002EEC88
//
// Code that calls a function or uses a global which is not reconstructed yet
// declares it normally and records its address once with PON_REF:
//
//   void PollInputPorts();
//   PON_REF(0x0015610C, &PollInputPorts);
//
// PON_REF must not name a virtual member function (MSVC emits a vcall thunk
// for &Class::VirtualMethod); virtual calls go through the original vftables.
#pragma once

// `weak`: callers must not specialise on a reconstructed body (e.g. skip storing
// an argument the reconstruction ignores); the original callee may still read it.
#define PON_FUNC(addr) __attribute__((section(".text$PON_" #addr), weak))
// `used`: other (not yet reconstructed) code reads and writes these variables,
// so the compiler must not drop stores or fold loads of file-local data.
#define PON_DATA(addr) __attribute__((section(".data$PON_" #addr), used))
#define PON_RDATA(addr) __attribute__((section(".rdata$PON_" #addr), used))

#define PON_CAT2(a, b) a##b
#define PON_CAT(a, b) PON_CAT2(a, b)
#define PON_REF(addr, sym)                                                     \
    __attribute__((section(".ponref$" #addr), used)) static const auto PON_CAT( \
        pon_ref_, __COUNTER__) = (sym)

// Compile-time layout checks against the original binary.
#define PON_SIZE(type, size) static_assert(sizeof(type) == (size), "sizeof(" #type ")")
#define PON_OFFSET(type, field, off) \
    static_assert(__builtin_offsetof(type, field) == (off), "offsetof(" #type ", " #field ")")

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef long long s64;
typedef float f32;
typedef double f64;

// x87 extended precision (80-bit; tools/build.py passes -mlong-double-80).
// MSVC 7.1 /arch:SSE does float math in SSE, except that a float returned in
// ST0 stays on the x87 stack, unrounded, and the expression using it is
// finished there and rounded once when stored. Reconstructions write such
// expressions in x87 so they round the same way; functions that return an
// unrounded ST0 value are declared to return x87.
typedef long double x87;
#ifndef PON_PORT
static_assert(sizeof(x87) >= 10, "x87 needs -mlong-double-80");
#endif
// The port (PON_PORT, tools/build_port.py) compiles with -mlong-double-64: x87
// expressions are computed in double there.

#ifdef PON_PORT
// Builtins the port's newer clang no longer has (the i386 build's clang does).
typedef float pon_f32x4 __attribute__((vector_size(16)));
static inline pon_f32x4 pon_sqrtss(pon_f32x4 v) {
    v[0] = __builtin_sqrtf(v[0]);
    return v;
}
#define __builtin_ia32_sqrtss pon_sqrtss
#endif

typedef int BOOL;
#define FALSE 0
#define TRUE 1
typedef unsigned long DWORD;
#ifndef NULL
#define NULL 0
#endif

static_assert(sizeof(void*) == 4, "reconstruction targets 32-bit x86");
