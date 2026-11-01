// string.h - the declarations port/libc's third-party code (zlib) includes.
// port/libc is compiled freestanding; this is the module's own C library.
#pragma once
#include "pon_libc.h"
void* memchr(const void* s, int c, size_t n);
char* strcat(char* dst, const char* src);
char* strncpy(char* dst, const char* src, size_t n);
int strncmp(const char* a, const char* b, size_t n);
char* strchr(const char* s, int c);
char* strrchr(const char* s, int c);
char* strstr(const char* s, const char* sub);
