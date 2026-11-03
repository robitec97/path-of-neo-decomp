// gl.c - the OpenGL loader and the GL context's thread on Linux and Windows (os/gl.h).
#include "gl.h"

#include "os.h"
#include "platform.h"

#ifdef __APPLE__
bool pon_gl_load(void) { return true; }
void pon_gl_enter(void) {}
void pon_gl_leave(void) {}
void pon_gl_on_block(void) {}
#else

#define PON_GL(type, name) type pon_##name;
#include "gl_funcs.h"
#undef PON_GL

static _Thread_local bool t_current;   // the context is current on this thread
static _Thread_local int t_depth;      // renderer sections open on this thread
static _Thread_local bool t_release;   // the guest lock was given up inside one: release at its end

bool pon_gl_load(void) {
    unsigned all = 0, missing = 0;
    const char* first = NULL;
#define PON_GL(type, name)                                                     \
    all++;                                                                     \
    if (!(pon_##name = (type)SDL_GL_GetProcAddress(#name)) && !missing++) first = #name;
#include "gl_funcs.h"
#undef PON_GL
    t_current = true;   // SDL_GL_CreateContext made it current on this thread
    const char* vendor = glGetString ? (const char*)glGetString(GL_VENDOR) : NULL;
    const char* renderer = glGetString ? (const char*)glGetString(GL_RENDERER) : NULL;
    const char* version = glGetString ? (const char*)glGetString(GL_VERSION) : NULL;
    pon_log("gl", "%s %s: %s / %s / %s; %u of %u GL 1.0-4.1 functions%s%s", pon_os_name(), pon_os_arch(),
            vendor ? vendor : "?", renderer ? renderer : "?", version ? version : "?", all - missing, all,
            missing ? ", first missing: " : "", missing ? first : "");
    return missing == 0;
}

static void release(void) {
    if (!SDL_GL_MakeCurrent(pon_window, NULL))
        pon_log_once("gl-release", "gl: releasing the context failed: %s", SDL_GetError());
    t_current = false;
}

void pon_gl_enter(void) {
    t_depth++;
    if (t_current) return;
    // Every other thread released it when it gave the guest lock up; a driver may still
    // be finishing that, so a failure is retried briefly before it is reported.
    for (int i = 0; !SDL_GL_MakeCurrent(pon_window, pon_gl); i++) {
        if (i == 200) {
            pon_log_once("gl-current", "gl: the context cannot be made current on this thread: %s", SDL_GetError());
            return;
        }
        SDL_Delay(1);
    }
    t_current = true;
}

void pon_gl_leave(void) {
    if (--t_depth == 0 && t_release) {
        t_release = false;
        if (t_current) release();
    }
}

void pon_gl_on_block(void) {
    if (!t_current) return;
    if (t_depth > 0) t_release = true;   // e.g. Swap: presents with the guest lock given up
    else release();
}
#endif
