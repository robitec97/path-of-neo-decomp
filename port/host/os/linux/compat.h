// compat.h - force-included into every host file built for Linux (glibc) by
// tools/build_port_cross.py (with -D_GNU_SOURCE). See port/host/os/os.h.
#pragma once
#ifdef __linux__
#include <pthread.h>

// glibc names the recursive initializer with _NP (macOS and winpthreads without).
#if !defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER) && defined(PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP)
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP
#endif
#endif
