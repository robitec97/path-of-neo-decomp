// threads.h - the guest lock and helpers for host functions that block.
//
// Only one guest thread runs guest code at a time (the Xbox had one CPU). A host
// function that can block (waits, sleeps, file reads, presenting a frame, audio
// fences) must give the guest lock up while it blocks:
//
//     int d = pon_block_begin();
//     ... block ...
//     pon_block_end(d);
#pragma once
#include "runtime.h"

void pon_lock_guest(void);
void pon_unlock_guest(void);
int pon_block_begin(void);
void pon_block_end(int depth);
void pon_yield(void);
void pon_thread_main_init(void);
void pon_set_last_error(u32 e);
void pon_handle_set_closer(int type, void (*fn)(u32 h, void* obj));
u64 pon_xbox_tsc(void);
