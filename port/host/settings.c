// settings.c - settings.ini in the data folder, and the window's fullscreen toggle.
//
// The file is plain `key = value` lines with `#` comments, created with the defaults
// on the first run (kTemplate). Environment variables override it; see settings.h.
// When the player toggles fullscreen or resizes the window, only those lines are
// rewritten, so comments and hand edits stay.
#include "settings.h"

#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>

PonSettings pon_settings = {
    .fullscreen = false,
    .window_w = 1280,
    .window_h = 960,
    .render_scale = 2,
    .widescreen = false,
    .language = "en",
    .audio_volume = 1.0f,
    .disc_image = "",
    .mouse_look = false,
    .mouse_sensitivity = 1.0f,
};

static char g_path[1100];
static PonSettings g_saved;   // the values in the file (to write only changes)

static const char kTemplate[] =
    "# The Matrix: Path of Neo (Mac port) - settings\n"
    "#\n"
    "# Created with the defaults on the first run. Edit it while the game is not running.\n"
    "# An environment variable (named in brackets) overrides a value for one run.\n"
    "\n"
    "# Fullscreen (black bars keep the picture's shape). Cmd+F or Option+Enter toggles it\n"
    "# in the game; the last choice is kept here. [PON_FULLSCREEN=1]\n"
    "fullscreen = false\n"
    "\n"
    "# Window size in points when not fullscreen (the last size is kept here).\n"
    "window_width = 1280\n"
    "window_height = 960\n"
    "\n"
    "# Internal resolution: the game's 640x480 picture (and its effects) rendered at N\n"
    "# times the size: 1 = the Xbox's resolution, 2 = 1280x960 (sharp on a Retina\n"
    "# screen), 3, 4. [PON_RENDER_SCALE]\n"
    "render_scale = 2\n"
    "\n"
    "# The game's 16:9 widescreen mode (the Xbox dashboard setting). [PON_WIDESCREEN=1]\n"
    "widescreen = false\n"
    "\n"
    "# Language of the game's text and speech: en, de, fr, es or it. [PON_LANGUAGE]\n"
    "language = en\n"
    "\n"
    "# Master volume: 0 = silent, 1 = as the game mixes it. [PON_AUDIO_VOLUME]\n"
    "audio_volume = 1.0\n"
    "\n"
    "# The disc image (European release, XISO or full image). Empty: the default,\n"
    "# ~/tools/pon-xbox/pon.iso. [PON_ISO, or the --iso PATH argument]\n"
    "disc_image =\n"
    "\n"
    "# Mouse look for keyboard players: the mouse turns the camera (the right stick),\n"
    "# left button X (attack), right button Y, middle button the right stick click.\n"
    "# The pointer is captured while the game window is in front (Cmd+Tab gives it\n"
    "# back). [PON_MOUSE_LOOK=1]\n"
    "mouse_look = false\n"
    "mouse_sensitivity = 1.0\n";

// ---- parsing ----------------------------------------------------------------------------
static char* trim(char* s) {
    while (*s == ' ' || *s == '\t') s++;
    char* e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
    return s;
}

static bool parse_bool(const char* v, bool* out) {
    if (!strcasecmp(v, "true") || !strcasecmp(v, "yes") || !strcasecmp(v, "on") || !strcmp(v, "1")) {
        *out = true;
        return true;
    }
    if (!strcasecmp(v, "false") || !strcasecmp(v, "no") || !strcasecmp(v, "off") || !strcmp(v, "0")) {
        *out = false;
        return true;
    }
    return false;
}

static bool parse_int(const char* v, int lo, int hi, int* out) {
    char* end;
    errno = 0;
    long n = strtol(v, &end, 10);
    if (errno || end == v || *trim(end)) return false;
    *out = n < lo ? lo : n > hi ? hi : (int)n;
    return true;
}

// One key's value into `s`; false (and a log line) when the key or value is unknown.
static bool set_value(PonSettings* s, const char* key, const char* v, const char* where) {
    bool ok = true;
    float f;
    char* end;
    if (!strcmp(key, "fullscreen")) ok = parse_bool(v, &s->fullscreen);
    else if (!strcmp(key, "window_width")) ok = parse_int(v, 320, 16384, &s->window_w);
    else if (!strcmp(key, "window_height")) ok = parse_int(v, 240, 16384, &s->window_h);
    else if (!strcmp(key, "render_scale")) ok = parse_int(v, 1, 4, &s->render_scale);
    else if (!strcmp(key, "widescreen")) ok = parse_bool(v, &s->widescreen);
    else if (!strcmp(key, "language")) {
        static const char* codes[] = {"en", "de", "fr", "es", "it"};
        ok = false;
        for (size_t i = 0; i < sizeof codes / sizeof *codes; i++)
            if (!strcasecmp(v, codes[i])) {
                snprintf(s->language, sizeof s->language, "%s", codes[i]);
                ok = true;
            }
    } else if (!strcmp(key, "audio_volume")) {
        f = strtof(v, &end);
        ok = end != v && !*trim(end) && f >= 0.0f;
        if (ok) s->audio_volume = f > 4.0f ? 4.0f : f;
    } else if (!strcmp(key, "mouse_look")) {
        ok = parse_bool(v, &s->mouse_look);
    } else if (!strcmp(key, "mouse_sensitivity")) {
        f = strtof(v, &end);
        ok = end != v && !*trim(end) && f > 0.0f;
        if (ok) s->mouse_sensitivity = f < 0.1f ? 0.1f : f > 10.0f ? 10.0f : f;
    } else if (!strcmp(key, "disc_image")) {
        const char* home = getenv("HOME");
        if (v[0] == '~' && v[1] == '/' && home) snprintf(s->disc_image, sizeof s->disc_image, "%s%s", home, v + 1);
        else snprintf(s->disc_image, sizeof s->disc_image, "%s", v);
    } else {
        pon_log("settings", "%s: unknown key \"%s\" ignored", where, key);
        return false;
    }
    if (!ok) pon_log("settings", "%s: \"%s = %s\" is not a valid value; the default is kept", where, key, v);
    return ok;
}

// "key = value" (quotes around the value removed); false for blank and comment lines.
static bool split_line(char* line, char** key, char** value) {
    char* s = trim(line);
    if (!*s || *s == '#' || *s == ';' || *s == '[') return false;
    char* eq = strchr(s, '=');
    if (!eq) return false;
    *eq = 0;
    *key = trim(s);
    char* v = trim(eq + 1);
    size_t n = strlen(v);
    if (n >= 2 && (v[0] == '"' || v[0] == '\'') && v[n - 1] == v[0]) {
        v[n - 1] = 0;
        v++;
    }
    *value = v;
    return true;
}

static void read_file(void) {
    FILE* f = fopen(g_path, "r");
    if (!f) {
        f = fopen(g_path, "w");
        if (f) {
            fputs(kTemplate, f);
            fclose(f);
            pon_log("settings", "created %s with the defaults", g_path);
        } else {
            pon_log("settings", "cannot create %s: %s", g_path, strerror(errno));
        }
        return;
    }
    char line[1400];
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        n++;
        char *key, *value;
        if (!split_line(line, &key, &value)) continue;
        char where[64];
        snprintf(where, sizeof where, "settings.ini line %d", n);
        set_value(&pon_settings, key, value, where);
    }
    fclose(f);
}

// ---- the environment ------------------------------------------------------------------------
static const struct {
    const char* key;
    const char* env;
} kEnv[] = {
    {"fullscreen", "PON_FULLSCREEN"}, {"render_scale", "PON_RENDER_SCALE"}, {"widescreen", "PON_WIDESCREEN"},
    {"language", "PON_LANGUAGE"},     {"audio_volume", "PON_AUDIO_VOLUME"}, {"disc_image", "PON_ISO"},
    {"mouse_look", "PON_MOUSE_LOOK"},
};

void pon_settings_load(const char* data_dir) {
    snprintf(g_path, sizeof g_path, "%s/settings.ini", data_dir);
    read_file();
    g_saved = pon_settings;
    // the environment wins over the file
    char overrides[256] = "";
    for (size_t i = 0; i < sizeof kEnv / sizeof *kEnv; i++) {
        const char* v = getenv(kEnv[i].env);
        if (!v || !*v) continue;
        char where[64];
        snprintf(where, sizeof where, "environment %s", kEnv[i].env);
        if (set_value(&pon_settings, kEnv[i].key, v, where)) {
            strncat(overrides, " ", sizeof overrides - strlen(overrides) - 1);
            strncat(overrides, kEnv[i].env, sizeof overrides - strlen(overrides) - 1);
        }
    }
    // values other modules read from the environment (an existing variable stays)
    char buf[32];
    setenv("PON_WIDESCREEN", pon_settings.widescreen ? "1" : "0", 0);
    setenv("PON_LANGUAGE", pon_settings.language, 0);
    snprintf(buf, sizeof buf, "%g", (double)pon_settings.audio_volume);
    setenv("PON_AUDIO_VOLUME", buf, 0);
    if (pon_settings.disc_image[0]) setenv("PON_ISO", pon_settings.disc_image, 0);
    pon_log("settings",
            "%s: fullscreen %d, window %dx%d, render scale %d, widescreen %d, language %s, volume %g, disc image %s%s%s",
            g_path, pon_settings.fullscreen, pon_settings.window_w, pon_settings.window_h, pon_settings.render_scale,
            pon_settings.widescreen, pon_settings.language, (double)pon_settings.audio_volume,
            pon_settings.disc_image[0] ? pon_settings.disc_image : "(default)",
            overrides[0] ? "; from the environment:" : "", overrides);
}

// ---- writing back -----------------------------------------------------------------------------
// Replaces the lines of the given keys (or appends them), keeping everything else.
static void write_keys(const char* const* keys, const char* const* values, int n) {
    FILE* f = fopen(g_path, "r");
    size_t cap = 1 << 16, len = 0;
    char* out = malloc(cap);
    if (!out) {
        if (f) fclose(f);
        return;
    }
    out[0] = 0;
    bool done[8] = {0};
    char line[1400], copy[1400];
    while (f && fgets(line, sizeof line, f)) {
        memcpy(copy, line, sizeof copy);
        char *key, *value;
        const char* repl = NULL;
        int k = -1;
        if (split_line(copy, &key, &value))
            for (int i = 0; i < n; i++)
                if (!done[i] && !strcmp(key, keys[i])) k = i;
        char rl[1400];
        if (k >= 0) {
            snprintf(rl, sizeof rl, "%s = %s\n", keys[k], values[k]);
            repl = rl;
            done[k] = true;
        }
        const char* s = repl ? repl : line;
        size_t sl = strlen(s);
        if (len + sl + 1 > cap) {
            cap = (len + sl + 1) * 2;
            char* nb = realloc(out, cap);
            if (!nb) break;
            out = nb;
        }
        memcpy(out + len, s, sl + 1);
        len += sl;
    }
    if (f) fclose(f);
    for (int i = 0; i < n; i++) {
        if (done[i]) continue;
        char rl[1400];
        int sl = snprintf(rl, sizeof rl, "%s%s = %s\n", len && out[len - 1] != '\n' ? "\n" : "", keys[i], values[i]);
        if (len + (size_t)sl + 1 > cap) {
            cap = (len + sl + 1) * 2;
            char* nb = realloc(out, cap);
            if (!nb) break;
            out = nb;
        }
        memcpy(out + len, rl, (size_t)sl + 1);
        len += (size_t)sl;
    }
    char tmp[1200];
    snprintf(tmp, sizeof tmp, "%s.tmp", g_path);
    FILE* w = fopen(tmp, "w");
    if (w && fwrite(out, 1, len, w) == len && fclose(w) == 0) {
        rename(tmp, g_path);
    } else {
        if (w) fclose(w);
        pon_log("settings", "cannot write %s: %s", g_path, strerror(errno));
    }
    free(out);
}

// The window's size when it is a normal window (not fullscreen, not zoomed).
static void note_window_size(void) {
    if (!pon_window) return;
    SDL_WindowFlags fl = SDL_GetWindowFlags(pon_window);
    if (fl & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)) return;
    int w = 0, h = 0;
    if (!SDL_GetWindowSize(pon_window, &w, &h) || w < 320 || h < 240) return;
    pon_settings.window_w = w;
    pon_settings.window_h = h;
}

static void save_values(bool with_size) {
    if (!g_path[0]) return;
    if (with_size) note_window_size();
    const char* keys[3];
    const char* values[3];
    char vw[16], vh[16];
    int n = 0;
    if (pon_settings.fullscreen != g_saved.fullscreen) {
        keys[n] = "fullscreen";
        values[n++] = pon_settings.fullscreen ? "true" : "false";
    }
    if (pon_settings.window_w != g_saved.window_w || pon_settings.window_h != g_saved.window_h) {
        snprintf(vw, sizeof vw, "%d", pon_settings.window_w);
        snprintf(vh, sizeof vh, "%d", pon_settings.window_h);
        keys[n] = "window_width";
        values[n++] = vw;
        keys[n] = "window_height";
        values[n++] = vh;
    }
    if (!n) return;
    write_keys(keys, values, n);
    g_saved.fullscreen = pon_settings.fullscreen;
    g_saved.window_w = pon_settings.window_w;
    g_saved.window_h = pon_settings.window_h;
}

void pon_settings_save(void) { save_values(true); }

// ---- the window ----------------------------------------------------------------------------------
// The window is created as a normal window (so leaving fullscreen returns to its size),
// fitted to the screen, then made fullscreen when the settings say so.
void pon_window_init(void) {
    SDL_SetWindowMinimumSize(pon_window, 320, 240);
    // A window larger than the screen's usable area (the 1280x960 default on a 13" screen,
    // where macOS would cut it to another shape) shrinks to fit, keeping its shape.
    SDL_Rect ub;
    SDL_DisplayID d = SDL_GetDisplayForWindow(pon_window);
    int w = pon_settings.window_w, h = pon_settings.window_h;
    int max_w = 0, max_h = 0;
    if (d && SDL_GetDisplayUsableBounds(d, &ub)) {
        max_w = ub.w;
        max_h = ub.h - 32;   // the title bar
    }
    if (max_w > 0 && max_h > 0 && (w > max_w || h > max_h)) {
        double f = (double)max_w / w < (double)max_h / h ? (double)max_w / w : (double)max_h / h;
        w = (int)(w * f);
        h = (int)(h * f);
        SDL_SetWindowSize(pon_window, w, h);
        SDL_SetWindowPosition(pon_window, SDL_WINDOWPOS_CENTERED_DISPLAY(d), SDL_WINDOWPOS_CENTERED_DISPLAY(d));
        pon_log("main", "window %dx%d (the screen's usable area is %dx%d)", w, h, ub.w, ub.h);
    }
    if (pon_settings.fullscreen) {
        if (SDL_SetWindowFullscreen(pon_window, true)) SDL_HideCursor();
        else pon_log("main", "SDL_SetWindowFullscreen: %s", SDL_GetError());
    }
}

static void toggle_fullscreen(void) {
    bool on = !(SDL_GetWindowFlags(pon_window) & SDL_WINDOW_FULLSCREEN);
    if (on) note_window_size();   // the size to come back to
    pon_log("main", "%s fullscreen", on ? "entering" : "leaving");
    if (!SDL_SetWindowFullscreen(pon_window, on)) pon_log("main", "SDL_SetWindowFullscreen: %s", SDL_GetError());
    // The game polls the keyboard state: the F (Black) or Return (A) of the shortcut must
    // not reach it.
    SDL_ResetKeyboard();
}

bool pon_window_on_event(const SDL_Event* e) {
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN: {
        SDL_Keymod m = e->key.mod;
        bool cmd_f = e->key.key == SDLK_F && (m & SDL_KMOD_GUI) && !(m & (SDL_KMOD_CTRL | SDL_KMOD_ALT));
        bool alt_enter = (e->key.key == SDLK_RETURN || e->key.key == SDLK_KP_ENTER) && (m & SDL_KMOD_ALT) &&
                         !(m & (SDL_KMOD_CTRL | SDL_KMOD_GUI));
        if (!cmd_f && !alt_enter) return false;
        if (!e->key.repeat) toggle_fullscreen();
        else SDL_ResetKeyboard();
        return true;
    }
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
        // also the green button and the Window menu's Toggle Full Screen
        pon_settings.fullscreen = true;
        SDL_HideCursor();
        save_values(false);
        return false;
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
        pon_settings.fullscreen = false;
        SDL_ShowCursor();
        save_values(false);   // the window may still be on its way back to its size
        return false;
    default:
        return false;
    }
}
