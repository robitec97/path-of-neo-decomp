// main.c - The Matrix: Path of Neo on the Mac: startup and the event pump.
//
//   PathOfNeo [--iso PATH]      (or PON_ISO=PATH, or settings.ini disc_image; default
//                               ~/tools/pon-xbox/pon.iso)
//   PON_DATA=DIR                saves, settings and pon.log in DIR instead of
//                               ~/Library/Application Support/PathOfNeo (Linux:
//                               ~/.local/share/PathOfNeo, Windows: %APPDATA%\PathOfNeo;
//                               there the default disc image is pon.iso in it: os/os.h)
//   settings.ini in that folder (port/host/settings.c): fullscreen, window size,
//                               render scale, widescreen, language, volume, disc image
//   PON_INPUT_SCRIPT=FILE       scripted controller input (port/host/input/script.c)
//
// 1. SDL (window with an OpenGL 4.1 core context, gamepads, audio)
// 2. the game core (wasm2c module) on a 4 GB guest memory
// 3. default.xbe from the disc image at its original addresses
// 4. the original static initializers (the CRT's __xc table), then main()
//    on this thread; window events are pumped from the frame swap and waits.
#include <pthread.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "iso.h"
#include "os/os.h"
#include "platform.h"
#include "settings.h"
#include "threads.h"

SDL_Window* pon_window;
SDL_GLContext pon_gl;
static pthread_t g_main_thread;
static char g_iso[1024], g_data[1024];

void pon_module_init(void);
void pon_names_load(const char* path);
void pon_xbe_load(void);

__attribute__((weak)) void pon_input_on_event(const SDL_Event* e) { (void)e; }
__attribute__((weak)) void pon_render_on_resize(int w, int h) {
    (void)w;
    (void)h;
}
__attribute__((weak)) void pon_audio_init(void) {}

const char* pon_iso_path(void) { return g_iso; }
const char* pon_data_dir(void) { return g_data[0] ? g_data : NULL; }
bool pon_is_main_thread(void) { return pthread_equal(pthread_self(), g_main_thread); }

void pon_pump_events(void) {
    if (!pon_is_main_thread()) return;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (pon_window_on_event(&e)) continue;   // fullscreen shortcuts (settings.c)
        switch (e.type) {
        case SDL_EVENT_QUIT:   // Cmd+Q, the window's close button, SIGTERM
            pon_log("main", "quit");
            pon_settings_save();
            exit(0);
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            pon_render_on_resize(e.window.data1, e.window.data2);
            break;
        default:
            pon_input_on_event(&e);
            break;
        }
    }
}

static void paths_init(int argc, char** argv) {
    const char* data = getenv("PON_DATA");   // another data folder (test runs)
    if (data && *data) snprintf(g_data, sizeof g_data, "%s", data);
    else pon_os_default_data_dir(g_data, sizeof g_data);
    pon_os_mkdirs(g_data);
    pon_settings_load(g_data);   // settings.ini; sets PON_ISO from disc_image unless set
    const char* iso = getenv("PON_ISO");
    for (int i = 1; i + 1 < argc; i++)
        if (!strcmp(argv[i], "--iso")) iso = argv[i + 1];
    if (iso) snprintf(g_iso, sizeof g_iso, "%s", iso);
    else pon_os_default_iso(g_data, g_iso, sizeof g_iso);
}

// The CRT's static initializers (_cinit's two tables): C initializers (all CRT
// internals, replaced by the port), then C++ dynamic initializers. Library
// initializers (D3D, DSOUND, XGRAPHICS, XPP sections) are replaced by the host.
static bool is_library(u32 a) {
    return (a >= 0x0017BBAD && a < 0x00218D20) || a >= 0x0021BD00;
}

static void run_initializers(void* unused) {
    (void)unused;
    u32 ran = 0, skipped = 0, missing = 0;
    for (u32 at = 0x002CD030; at < 0x002CD580; at += 4) {
        u32 fn = rd32(at);
        if (!fn || fn == 0xFFFFFFFFu) continue;
        if (is_library(fn)) {
            skipped++;
            continue;
        }
        if (!pon_func(fn)) {
            missing++;
            continue;
        }
        pon_callv0(fn);
        ran++;
    }
    pon_log("main", "static initializers: %u ran, %u without source yet, %u library ones replaced by the host", ran,
            missing, skipped);
}

static void run_main(void* unused) {
    (void)unused;
    pon_callv0(0x0015672D);   // main() (src/unknown/XBMain.cpp)
}

int main(int argc, char** argv) {
    g_main_thread = pthread_self();
    paths_init(argc, argv);
    pon_log("main", "The Matrix: Path of Neo (port) - data folder %s", g_data);

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO))
        pon_fatal("SDL_Init: %s", SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    pon_window = SDL_CreateWindow("The Matrix: Path of Neo", pon_settings.window_w, pon_settings.window_h,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!pon_window) pon_fatal("SDL_CreateWindow: %s", SDL_GetError());
    pon_window_init();   // fits the window to the screen, then fullscreen if the settings say so
    pon_gl = SDL_GL_CreateContext(pon_window);
    if (!pon_gl) pon_fatal("SDL_GL_CreateContext: %s", SDL_GetError());
    pon_gl_load();   // Linux, Windows: the GL functions (os/gl.h)
    SDL_GL_SetSwapInterval(1);
    pon_audio_init();

    char names[1200];
    const char* exe_dir = SDL_GetBasePath();
    snprintf(names, sizeof names, "%snames.tsv", exe_dir ? exe_dir : "./");
    pon_names_load(names);

    pon_module_init();
    pon_thread_main_init();
    if (!pon_iso_open(g_iso)) pon_fatal("cannot open the disc image %s (set PON_ISO or pass --iso)", g_iso);
    pon_xbe_load();

    pon_script_start();
    pon_lock_guest();
    pon_guard(run_initializers, NULL, "static initializers");
    pon_log("main", "starting the game");
    pon_guard(run_main, NULL, "main()");
    pon_unlock_guest();
    pon_log("main", "main() returned");
    return 0;
}
