// dlfcn.h for Windows (port/host/os/win32/compat.h): LoadLibrary/GetProcAddress
// (port/host/os/os.c).
#pragma once
#define RTLD_LAZY 0x1
#define RTLD_NOW 0x2
#define RTLD_LOCAL 0x0
#define RTLD_GLOBAL 0x100
void* dlopen(const char* name, int flags);
void* dlsym(void* handle, const char* name);
int dlclose(void* handle);
char* dlerror(void);
