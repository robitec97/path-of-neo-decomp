// pon_libc.h - shared declarations of the game core's C runtime (port/libc).
//
// The reconstruction calls the XDK's LIBCMT; in the port these functions are
// compiled into the wasm32 module (string, memory, formatting, sorting) or
// forwarded to the host (heap, files, maths, aborts) as `pon` imports.
#pragma once

typedef unsigned int size_t;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef int s32;
typedef long long s64;
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#define NULL ((void*)0)

// A host function (port/host): wasm import pon.NAME.
#define PON_IMPORT(name) __attribute__((import_module("pon"), import_name(#name)))
// Give a definition the symbol name the reconstruction's IR uses (MSVC names).
#define PON_SYMBOL(name) __asm__(name)

PON_IMPORT(pon_abort) __attribute__((noreturn)) void host_abort(const char* why);
PON_IMPORT(pon_log) void host_log(const char* text);
