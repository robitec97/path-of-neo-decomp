// crt.h - C runtime functions from the XDK's statically linked LIBCMT.
// Their addresses are in config/symbols.tsv.
#pragma once

extern "C" {
void* malloc(unsigned int size);
void free(void* p);
void* memset(void* dst, int value, unsigned int size);
void* memcpy(void* dst, const void* src, unsigned int size);
unsigned int strlen(const char* s);
int strcmp(const char* a, const char* b);
double fabs(double x);
}
