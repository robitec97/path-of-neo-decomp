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
