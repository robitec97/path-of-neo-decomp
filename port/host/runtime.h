// runtime.h - the host side of the port: what every platform module uses.
//
// The game core is the reconstruction compiled to wasm32 and translated to C by
// wasm2c (tools/build_port.py). It runs on one 4 GB guest memory: guest address
// A is host address pon_mem + A. The original XBE is loaded at its original
// addresses, so original globals, vtables and tables are where the game expects
// them; every reconstructed function sits in the indirect-call table at its
// original address, so a guest function pointer is the original address.
//
// Each library function the game calls (XAPI, D3D8, DSOUND, XINPUT, CRI, Havok,
// parts of the CRT) is a wasm import `pon.NAME`, which wasm2c turns into a call
// to the host function
//
//     RET w2c_pon_NAME(struct w2c_pon* ctx, ARGS...)
//
// (names with characters outside [A-Za-z0-9_] are escaped as 0xNN by wasm2c;
// the exact prototypes are in the generated game.h). Arguments and results are
// u32/u64/f32/f64; guest pointers are u32 guest addresses. port/host/stubs.c
// (generated) has a weak default for every import that logs its first call
// and returns 0; a module overrides it with a normal definition.
//
// Guest memory map (docs/PORTING.md):
//   0x00010000 - 0x004AA760   default.xbe, sections at their original addresses
//   0x00500000 - __heap_base  the module's own data, then the main shadow stack
//   PON_HEAP_LO - PON_HEAP_HI malloc / VirtualAlloc / thread stacks
//   0x80000000 - PON_CONTIG_HI contiguous memory (XPhysicalAlloc,
//                             D3D_AllocContiguousMemory): GPU address = A & 0x7FFFFFFF
#pragma once
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "game.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PON_XBE_BASE 0x00010000u
#define PON_HEAP_LO 0x01000000u
#define PON_HEAP_HI 0x70000000u
#define PON_CONTIG_LO 0x80000000u
#define PON_CONTIG_HI 0x88000000u   // 128 MB (the Xbox has 64 MB in all)

// ---- the module ----------------------------------------------------------------
extern uint8_t* pon_mem;              // guest memory base
extern w2c_game pon_game;             // the one module instance (all threads)
struct w2c_pon {
    int unused;
};
extern struct w2c_pon pon_ctx;
extern _Thread_local u32 pon_guest_sp;   // this thread's shadow stack pointer

// ---- guest memory ------------------------------------------------------------------
static inline void* gptr(u32 a) { return pon_mem + a; }
static inline u32 gaddr(const void* p) { return (u32)((const uint8_t*)p - pon_mem); }
static inline const char* gstr(u32 a) { return a ? (const char*)(pon_mem + a) : NULL; }
static inline u8 rd8(u32 a) { return pon_mem[a]; }
static inline u16 rd16(u32 a) { u16 v; memcpy(&v, pon_mem + a, 2); return v; }
static inline u32 rd32(u32 a) { u32 v; memcpy(&v, pon_mem + a, 4); return v; }
static inline f32 rdf32(u32 a) { f32 v; memcpy(&v, pon_mem + a, 4); return v; }
static inline void wr8(u32 a, u8 v) { pon_mem[a] = v; }
static inline void wr16(u32 a, u16 v) { memcpy(pon_mem + a, &v, 2); }
static inline void wr32(u32 a, u32 v) { memcpy(pon_mem + a, &v, 4); }
static inline void wrf32(u32 a, f32 v) { memcpy(pon_mem + a, &v, 4); }

// Guest heap (port/host/memory.c). 0 on failure.
u32 pon_heap_alloc(u32 size, u32 align);
void pon_heap_free(u32 a);
u32 pon_heap_realloc(u32 a, u32 size);
u32 pon_heap_size(u32 a);
u32 pon_contig_alloc(u32 size, u32 align);   // >= 0x80000000
void pon_contig_free(u32 a);
void pon_heap_stats(u32* used, u32* free_bytes);

// ---- calling guest code --------------------------------------------------------------
// The table entry of the guest function at `addr` (an original address), or
// NULL (and a log line) if the module has no function there.
const wasm_rt_funcref_t* pon_func(u32 addr);
// Typed calls through the table. The guest's calling conventions are gone in
// the port: `this` and every argument are plain parameters.
u32 pon_call0(u32 addr);
u32 pon_call1(u32 addr, u32 a);
u32 pon_call2(u32 addr, u32 a, u32 b);
u32 pon_call3(u32 addr, u32 a, u32 b, u32 c);
void pon_callv0(u32 addr);
void pon_callv1(u32 addr, u32 a);
void pon_callv2(u32 addr, u32 a, u32 b);
// Name of an original address (config/names.tsv), for diagnostics.
const char* pon_name(u32 addr);
// The signature of a wasm2c function type, e.g. "(i32,f32)->f64" (generated c/game_functypes.c).
const char* pon_func_type_name(const char* type);

// Runs fn(arg) with a trap handler: a wasm trap (bad memory access, missing
// table entry, unreachable) is reported with the host backtrace (the generated
// C keeps the game's function names) and returns false.
bool pon_guard(void (*fn)(void*), void* arg, const char* what);

// ---- threads (port/host/threads.c) -------------------------------------------------
// Per host thread that runs guest code: wasm2c thread state and a shadow stack.
void pon_thread_enter(u32 stack_size);
void pon_thread_leave(void);
// Handles: the guest sees u32 values; objects live on the host.
enum { PON_H_NONE, PON_H_FILE, PON_H_EVENT, PON_H_THREAD, PON_H_FIND, PON_H_OTHER };
u32 pon_handle_new(int type, void* obj);
void* pon_handle_get(u32 h, int type);
int pon_handle_type(u32 h);
void pon_handle_close(u32 h);

// ---- the host ------------------------------------------------------------------------
void pon_log(const char* sys, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
void pon_vlog(const char* sys, const char* fmt, va_list ap);
// Sees every log line (port/host/input/script.c: `until`).
void pon_script_on_log(const char* line);
// Logs once per (key) — for stubs and unexpected arguments.
void pon_log_once(const char* key, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
_Noreturn void pon_fatal(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
// Pumps window/input events. Call from the main thread only (D3D Swap, input polls,
// long waits); a no-op elsewhere.
void pon_pump_events(void);
bool pon_is_main_thread(void);
// Monotonic time.
u64 pon_ticks_us(void);
// Paths: the disc image, the folder for saves and settings.
const char* pon_iso_path(void);
const char* pon_data_dir(void);

#ifdef __cplusplus
}
#endif
