// platform.h - the window and the hooks platform modules provide to main.c.
#pragma once
#include <SDL3/SDL.h>

#include "runtime.h"

extern SDL_Window* pon_window;
extern SDL_GLContext pon_gl;

// Optional hooks (weak; a module defines them to receive events from the pump).
void pon_input_on_event(const SDL_Event* e);     // gamepads, keyboard (port/host/input.c)
void pon_render_on_resize(int w, int h);         // drawable size changed (renderer)
void pon_audio_init(void);                       // after SDL_Init (audio)

// Scripted input for test runs (port/host/input/script.c, PON_INPUT_SCRIPT=FILE).
void pon_script_start(void);
void pon_script_merge(u16* buttons, u8 analog[8], s16 axes[4]);
void pon_script_on_frame(void);          // after each presented frame (guest lock held)
const char* pon_script_take_shot(void);  // PNG path for the frame being presented, or NULL
