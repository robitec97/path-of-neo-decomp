// settings.h - the player's settings (settings.ini in the data folder) and the window
// controls that change them (fullscreen).
//
// settings.ini is created with the defaults and comments on the first run. Every key
// has an environment variable that overrides the file (PON_FULLSCREEN, PON_RENDER_SCALE,
// PON_WIDESCREEN, PON_LANGUAGE, PON_AUDIO_VOLUME, PON_ISO); for the keys other modules
// read from the environment (widescreen, language, volume, disc image) the file's value
// is put into the environment at startup when the variable is not set, so those modules
// need nothing else. The game writes back what the player changes in the window
// (fullscreen, window size).
#pragma once
#include <stdbool.h>

#include "platform.h"

typedef struct {
    bool fullscreen;
    int window_w, window_h;    // points, when not fullscreen
    int render_scale;          // 1..4: render targets at N x the game's size
    bool widescreen;
    char language[8];
    float audio_volume;
    char disc_image[1024];     // "" = the default
    bool mouse_look;           // the mouse moves the camera (right stick), buttons attack
    float mouse_sensitivity;   // 0.1..10
} PonSettings;

extern PonSettings pon_settings;

// Reads DATA_DIR/settings.ini (creating it with the defaults), applies the environment
// overrides and exports the values other modules read from the environment.
void pon_settings_load(const char* data_dir);
// Writes values the player changed (fullscreen, window size) back to settings.ini,
// keeping the rest of the file (comments, other keys) as it is.
void pon_settings_save(void);

// The window: call after it exists (cursor in fullscreen); then every event goes to
// pon_window_on_event first, which returns true for the ones it consumed (Cmd+F and
// Option+Enter toggle fullscreen).
void pon_window_init(void);
bool pon_window_on_event(const SDL_Event* e);
