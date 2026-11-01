// stdlib.h - the declarations port/libc's third-party code (zlib) includes.
#pragma once
#include "pon_libc.h"
void* calloc(size_t n, size_t size);
int abs(int x);
long atol(const char* s);
int atoi(const char* s);
double atof(const char* s);
long strtol(const char* s, char** end, int base);
