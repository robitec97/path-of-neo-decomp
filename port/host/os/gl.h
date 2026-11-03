// gl.h - OpenGL 4.1 core for the renderer on every platform (port/host/d3d includes it).
//   macOS          Apple's OpenGL framework, linked directly.
//   Linux, Windows Khronos glcorearb.h (port/third_party/khronos, on the include path of
//                  tools/build_port_cross.py); every GL 1.0-4.1 function is a pointer
//                  pon_glXxx (os/gl_funcs.h; glXxx is #defined to it) that pon_gl_load
//                  (os/os.h) fills through SDL_GL_GetProcAddress once the context exists.
#pragma once
#include <stdbool.h>

#if defined(__APPLE__)
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif
#include <OpenGL/gl3.h>
#else
#if defined(_WIN32) && !defined(APIENTRY)
#define APIENTRY __stdcall   // (otherwise glcorearb.h includes <windows.h>)
#endif
#include <GL/glcorearb.h>
#define PON_GL(type, name) extern type pon_##name;
#include "gl_funcs.h"
#undef PON_GL
#include "gl_funcs.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

// The renderer lock's hooks (d3d_enter / d3d_leave; Linux and Windows). GLX, EGL and
// WGL let a context be current on one thread at a time, and two guest threads draw (the
// game loop and the loading screen), so the context follows the guest lock: a thread
// that gives the guest lock up releases it (pon_gl_on_block, os/os.h; at the end of the
// renderer section if it is inside one, e.g. Swap), and pon_gl_enter makes it current
// again on whichever thread draws next. CGL has no such rule: no-ops on macOS, where
// d3d_device.c switches the CGL context itself.
void pon_gl_enter(void);
void pon_gl_leave(void);

#ifdef __cplusplus
}
#endif
