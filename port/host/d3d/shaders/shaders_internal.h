// shaders_internal.h - helpers shared by the shader translators (not an interface).
#pragma once
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shaders.h"

// Logging: port/host/core.c in the game; the test tool provides its own.
void pon_log(const char* sys, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
void pon_log_once(const char* key, const char* fmt, ...) __attribute__((format(printf, 2, 3)));

// A growing string.
typedef struct PonStr {
    char* p;
    size_t n, cap;
} PonStr;

static inline void pon_str_reserve(PonStr* s, size_t more) {
    if (s->n + more + 1 <= s->cap) return;
    size_t cap = s->cap ? s->cap : 1024;
    while (cap < s->n + more + 1) cap *= 2;
    char* p = (char*)realloc(s->p, cap);
    if (!p) abort();
    s->p = p;
    s->cap = cap;
}

static inline void pon_str_puts(PonStr* s, const char* text) {
    size_t len = strlen(text);
    pon_str_reserve(s, len);
    memcpy(s->p + s->n, text, len + 1);
    s->n += len;
}

static inline void pon_str_vprintf(PonStr* s, const char* fmt, va_list ap) {
    va_list ap2;
    va_copy(ap2, ap);
    int len = vsnprintf(NULL, 0, fmt, ap2);
    va_end(ap2);
    if (len < 0) return;
    pon_str_reserve(s, (size_t)len);
    vsnprintf(s->p + s->n, (size_t)len + 1, fmt, ap);
    s->n += (size_t)len;
}

static inline void pon_str_printf(PonStr* s, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
static inline void pon_str_printf(PonStr* s, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    pon_str_vprintf(s, fmt, ap);
    va_end(ap);
}

// The string (malloc'd, owned by the caller); the PonStr is reset.
static inline char* pon_str_take(PonStr* s) {
    if (!s->p) pon_str_puts(s, "");
    char* p = s->p;
    s->p = NULL;
    s->n = s->cap = 0;
    return p;
}

// FNV-1a 64.
static inline uint64_t pon_fnv1a(uint64_t h, const void* data, size_t n) {
    const uint8_t* p = (const uint8_t*)data;
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 0x100000001B3ull;
    }
    return h;
}
#define PON_FNV_SEED 0xCBF29CE484222325ull

// The GLSL that both stages share: the varyings.
#define PON_GLSL_VERSION "#version 410 core\n"
