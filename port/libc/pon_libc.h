// pon_libc.h - shared declarations of the game core's C runtime (port/libc).
//
// The reconstruction calls the XDK's LIBCMT (MSVC 7.1); in the port these
// functions are compiled into the wasm32 module (string, memory, formatting,
// sorting, zlib) or forwarded to the host (heap, files, maths, aborts) as `pon`
// imports. tools/build_port.py binds each function the game imports to a
// definition here by its IR name, its undecorated COFF name (`memset`,
// `_stricmp`) or its readable import name (`Crt_atan_001FA81C`).
//
// Everything here is a guest view: pointers are 32-bit guest addresses and
// `int`/`long` are 32 bits, as on the Xbox. The same sources also compile
// natively for port/libc/tests (PON_LIBC_TEST), where pointers are 64-bit.
#pragma once

typedef __SIZE_TYPE__ size_t;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef long long s64;
typedef unsigned short wchar16;     // MSVC's wchar_t
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(d, s) __builtin_va_copy(d, s)
#ifndef NULL
#define NULL ((void*)0)
#endif
#define INT_MAX 0x7FFFFFFF

#ifdef PON_LIBC_TEST
// Native test build (port/libc/tests): every public name gets a `t_` prefix so it
// does not clash with the host's C library, and host imports are plain functions.
#define PON_IMPORT(name)
#define PON_SYMBOL(name)
#define PON_NAME(name) t_##name
#else
// A host function (port/host): wasm import pon.NAME.
#define PON_IMPORT(name) __attribute__((import_module("pon"), import_name(#name)))
// Give a definition the symbol name the reconstruction's IR uses (MSVC names).
#define PON_SYMBOL(name) __asm__(name)
#define PON_NAME(name) name
#endif

// ---- host functions (port/host/crt) -----------------------------------------------------
PON_IMPORT(pon_abort) __attribute__((noreturn)) void host_abort(const char* why);
PON_IMPORT(pon_log) void host_log(const char* text);
// The calling thread's C runtime data (LIBCMT's _getptd): a block of 16 bytes in
// guest memory, created zeroed on first use with holdrand = 1 (port/host/crt).
struct pon_ptd {
    u32 holdrand;       // rand's seed
    char* token;        // strtok's position
};
PON_IMPORT(pon_crt_ptd) struct pon_ptd* host_ptd(void);
// The guest heap (port/host/sysmem.c), the same imports the game uses.
PON_IMPORT(malloc) void* PON_NAME(malloc)(size_t n);
PON_IMPORT(free) void PON_NAME(free)(void* p);

// ---- port/libc functions other port/libc files use ---------------------------------------
void* PON_NAME(memset)(void* dst, int c, size_t n);
void* PON_NAME(memcpy)(void* dst, const void* src, size_t n);
void* PON_NAME(memmove)(void* dst, const void* src, size_t n);
int PON_NAME(memcmp)(const void* a, const void* b, size_t n);
size_t PON_NAME(strlen)(const char* s);
char* PON_NAME(strcpy)(char* dst, const char* src);
int PON_NAME(strcmp)(const char* a, const char* b);
int PON_NAME(_vsnprintf)(char* buf, size_t count, const char* fmt, va_list ap);
int PON_NAME(sprintf)(char* buf, const char* fmt, ...);

// LIBCMT's ctype table for the "C" locale (the game never calls setlocale):
// flags of characters -1 (EOF) .. 255; other values read the original table's
// neighbours in guest memory, as LIBCMT does (port/libc/ctype.c).
enum { CT_UPPER = 0x1, CT_LOWER = 0x2, CT_DIGIT = 0x4, CT_SPACE = 0x8, CT_PUNCT = 0x10,
       CT_CONTROL = 0x20, CT_BLANK = 0x40, CT_HEX = 0x80, CT_ALPHA = 0x103 };
unsigned pon_ctype(int c);

// Formats a message (this file's printf) and logs it on the host, or ends the game
// with it (port/libc diagnostics).
void pon_libc_log(const char* fmt, ...);
__attribute__((noreturn)) void pon_libc_abort(const char* fmt, ...);
