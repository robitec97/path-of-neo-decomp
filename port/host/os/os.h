// os.h - what differs between the platforms the host runs on (macOS, Linux, Windows).
//
// The host is POSIX C on SDL3. macOS and Linux (glibc) provide everything it uses;
// Windows builds use mingw-w64 (winpthreads, the UCRT) and the shims in
// port/host/os/win32/ (force-included compat.h plus the headers mingw lacks:
// execinfo.h, dlfcn.h, sys/statvfs.h), so most host files need no #ifdefs.
// The rest is here and in os/gl.h (OpenGL headers, loader, context ownership).
// Building for Linux and Windows: tools/build_port_cross.py, docs/PORTING.md.
#pragma once
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// "macOS", "Linux" or "Windows", and the CPU ("arm64", "x86_64").
const char* pon_os_name(void);
const char* pon_os_arch(void);

// The default folder for saves, settings and pon.log (without a trailing separator):
//   macOS    ~/Library/Application Support/PathOfNeo
//   Linux    $XDG_DATA_HOME/PathOfNeo (default ~/.local/share/PathOfNeo)
//   Windows  %APPDATA%\PathOfNeo
void pon_os_default_data_dir(char* out, size_t n);
// The default disc image: macOS ~/tools/pon-xbox/pon.iso (the owner's); elsewhere
// pon.iso in the data folder.
void pon_os_default_iso(const char* data_dir, char* out, size_t n);
// Creates a directory and any missing parents (mode 0755 where that applies);
// 0 if it exists afterwards, else -1.
int pon_os_mkdirs(const char* path);

// SHA-256 (os/sha256.c; xbe.c uses CommonCrypto on macOS).
void pon_sha256(const void* data, size_t n, unsigned char out[32]);

// Right after SDL_GL_CreateContext, on that thread (main.c): loads the GL functions
// (Linux, Windows: os/gl.h) and logs the GL implementation. False if any is missing.
bool pon_gl_load(void);

// The GL context follows the guest lock on Linux and Windows (os/gl.c): a thread that
// gives the guest lock up also gives the context up, so the next guest thread that
// draws can make it current (GLX, EGL and WGL bind a context to one thread at a
// time; CGL does not, so this is a no-op on macOS). Called by threads.c.
void pon_gl_on_block(void);

#ifdef __cplusplus
}
#endif
