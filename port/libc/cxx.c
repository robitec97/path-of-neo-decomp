// cxx.c - the C++ runtime support of LIBCMT the game calls: the "eh vector
// constructor/destructor iterators", _purecall, _CxxThrowException, the class
// `exception`, and the Dinkumware string's _Xran/_Xlen.
//
// The reconstruction is built without C++ exceptions and the game never catches
// one in practice (DisplayEffects.cpp has the one catch(...) of the original,
// around code that cannot throw). A throw therefore ends the game with a log line
// naming the exception, as an uncaught exception did on the Xbox.
#include "pon_libc.h"

// ---- eh vector constructor iterator (0x001F93BA) ----------------------------------------------
// Constructs `count` objects of `size` bytes at p in order. (LIBCMT destroys the
// constructed ones if a constructor throws; nothing throws here.) In the port a
// guest function pointer is the function's original address, which is its index
// in the module's table, and `this` is a plain first parameter. Constructors return
// `this` (MSVC ABI); destructors return nothing.
typedef void* (*ctor_fn)(void*);
typedef void (*dtor_fn)(void*);

static void vec_ctor(void* p, u32 size, s32 count, ctor_fn ctor) {
    char* q = p;
    for (s32 i = 0; i < count; i++, q += size) ctor(q);
}

// ---- eh vector destructor iterator (0x001F92F8) -----------------------------------------------
// Destroys `count` objects of `size` bytes at p, the last one first.
static void vec_dtor(void* p, u32 size, s32 count, dtor_fn dtor) {
    char* q = (char*)p + size * (u32)count;
    while (--count >= 0) {
        q -= size;
        dtor(q);
    }
}

// The reconstruction declares these under three names each.
void PON_NAME(eh_vector_constructor_iterator_001F93BA)(void* p, u32 size, s32 count, ctor_fn ctor, dtor_fn dtor) {
    (void)dtor;
    vec_ctor(p, size, count, ctor);
}
void PON_NAME(LtfVecCtor_001F93BA)(void* p, u32 size, s32 count, ctor_fn ctor, dtor_fn dtor) {
    (void)dtor;
    vec_ctor(p, size, count, ctor);
}
void PON_NAME(SU_EhVectorConstructorIterator)(void* p, u32 size, s32 count, ctor_fn ctor, dtor_fn dtor) {
    (void)dtor;
    vec_ctor(p, size, count, ctor);
}
void PON_NAME(eh_vector_destructor_iterator_001F92F8)(void* p, u32 size, s32 count, dtor_fn dtor) {
    vec_dtor(p, size, count, dtor);
}
void PON_NAME(LtfVecDtor_001F92F8)(void* p, u32 size, s32 count, dtor_fn dtor) {
    vec_dtor(p, size, count, dtor);
}
void PON_NAME(SU_EhVectorDestructorIterator)(void* p, u32 size, s32 count, dtor_fn dtor) {
    vec_dtor(p, size, count, dtor);
}

// ---- _purecall (0x001FA474) -------------------------------------------------------------------
// The vftable slot of a pure virtual function (the build gives this function the
// table slot at 0x001FA474, so original vftables reach it). LIBCMT: _amsg_exit(R6025).
void PON_NAME(_purecall)(void) {
    host_abort("runtime error R6025: pure virtual function call (_purecall)");
}

#ifndef PON_LIBC_TEST
// ---- class exception (LIBCMT) ------------------------------------------------------------------
#define EXCEPTION_VFTABLE 0x002B8E5Cu   // exception::`vftable' in the original data

struct exception {
    u32 vftable;
    char* what;      // _m_what
    s32 do_free;     // _m_doFree: `what` was allocated by the copy constructor
};

void* exception_ctor(struct exception* self) PON_SYMBOL("??0exception@@QAE@XZ");
void* exception_copy(struct exception* self, const struct exception* other) PON_SYMBOL("??0exception@@QAE@ABV0@@Z");
void exception_dtor(struct exception* self) PON_SYMBOL("??1exception@@UAE@XZ");

// exception::exception() (0x001FC0D6)
void* exception_ctor(struct exception* self) {
    self->what = NULL;
    self->do_free = 0;
    self->vftable = EXCEPTION_VFTABLE;
    return self;
}

// exception::exception(const exception&) (0x001FC0E7): copies an owned message.
void* exception_copy(struct exception* self, const struct exception* other) {
    self->vftable = EXCEPTION_VFTABLE;
    self->do_free = other->do_free;
    if (other->do_free) {
        self->what = malloc(strlen(other->what) + 1);
        if (self->what) strcpy(self->what, other->what);
    } else {
        self->what = other->what;
    }
    return self;
}

// exception::~exception() (0x001FC136)
void exception_dtor(struct exception* self) {
    self->vftable = EXCEPTION_VFTABLE;
    if (self->do_free) free(self->what);
}

// ---- _CxxThrowException (0x001FC09D) -----------------------------------------------------------
// MSVC's throw information (32-bit layout):
//   _ThrowInfo         { attributes, pmfnUnwind, pForwardCompat, pCatchableTypeArray }
//   _CatchableTypeArray { count, CatchableType* types[] }
//   _CatchableType     { properties, TypeDescriptor* type, PMD (12 bytes), size, copy }
//   TypeDescriptor     { vftable, spare, char name[] }   (".?AVout_of_range@std@@")
static const char* type_name(const u32* type) {
    return type ? (const char*)(type + 2) : "?";
}

void PON_NAME(_CxxThrowException)(void* object, const u32* throw_info) {
    const char* name = "?";
    const char* what = NULL;
    if (throw_info && throw_info[3]) {
        const u32* cta = (const u32*)throw_info[3];
        if (cta[0]) name = type_name((const u32*)((const u32*)cta[1])[1]);
        // Anything derived from `exception`: ask its what() (vftable slot 1).
        for (u32 i = 0; i < cta[0] && i < 16; i++) {
            const char* n = type_name((const u32*)((const u32*)cta[1 + i])[1]);
            if (strcmp(n, ".?AVexception@@") == 0 && object) {
                const u32* vftable = (const u32*)*(const u32*)object;
                const char* (*fn)(void*) = (const char* (*)(void*))vftable[1];
                what = fn(object);
                break;
            }
        }
    }
    pon_libc_abort("uncaught C++ exception %s (%s), object %p, throw info %p", name, what ? what : "no message",
                   object, (const void*)throw_info);
}

// ---- DkString::_Xran / _Xlen (0x001F9114 / 0x001F9154) ----------------------------------------
// The Dinkumware string's range and length errors: they throw out_of_range("invalid
// string position") and length_error("string too long").
void DkString__Xran(void* self) {
    (void)self;
    host_abort("uncaught C++ exception .?AVout_of_range@std@@ (invalid string position) from DkString::_Xran");
}

void DkString__Xlen(void* self) {
    (void)self;
    host_abort("uncaught C++ exception .?AVlength_error@std@@ (string too long) from DkString::_Xlen");
}
#endif
