# Port: Phase 4 polish — settings, fullscreen, render scale, frame pacing

Owner: polish agent (2026-11-03). Files: `port/host/settings.[ch]` (new),
`port/host/d3d/**` (render scale, vertical blank, icon, pacing statistics),
`port/host/main.c` (wiring only), README "Settings".

## Settings (`settings.ini`)

`pon_settings_load()` runs in `paths_init` once the data folder is known
(`pon_data_dir()`: `~/Library/Application Support/PathOfNeo`, or `PON_DATA`).
The file is created with the defaults and a comment per key on the first run;
plain `key = value` lines, `#` comments; unknown keys and bad values are logged
and the default kept.

| Key | Default | Environment override |
|---|---|---|
| `fullscreen` | `false` | `PON_FULLSCREEN` |
| `window_width`, `window_height` | `1280`, `960` (points) | |
| `render_scale` | `2` (1..4) | `PON_RENDER_SCALE` |
| `widescreen` | `false` | `PON_WIDESCREEN` |
| `language` | `en` (en de fr es it) | `PON_LANGUAGE` |
| `audio_volume` | `1.0` (0..4) | `PON_AUDIO_VOLUME` |
| `disc_image` | empty = `~/tools/pon-xbox/pon.iso` (`~/` expanded) | `PON_ISO`; `--iso PATH` wins over both |

Environment variables win over the file. For the keys other modules already
read from the environment (widescreen: `files/system.c`; language:
`files/system.c`; volume: `dsound/dsound.c`; disc image: `main.c`) the file's
value is exported with `setenv(..., 0)` at startup when the variable is not
set, so those modules needed no change. The game writes back only what the
player changes in the window (`fullscreen`, `window_width/height`), rewriting
just those lines (comments and hand edits stay; written through a `.tmp` +
rename). The window size is taken when the player quits or enters fullscreen
with the shortcut, and only for a normal window (not fullscreen, zoomed or
minimized).

## Window

- **Fullscreen**: Cmd+F or Option+Enter (`pon_window_on_event`, called first in
  the event pump) toggles `SDL_SetWindowFullscreen` (desktop fullscreen, a
  Space of its own on macOS). The green button and the Window menu's "Toggle
  Full Screen" (Ctrl+Cmd+F, SDL's menu) work too; `SDL_EVENT_WINDOW_ENTER/
  LEAVE_FULLSCREEN` record the state in the settings and hide/show the mouse
  pointer. The window is created fullscreen when the setting says so.
- The shortcuts' keys would reach the game (input.c polls
  `SDL_GetKeyboardState`: F = Black, Return = A): `SDL_ResetKeyboard()` after the
  toggle clears them before the game's next poll (same thread).
- **Aspect**: present (d3d_device.c) letterboxes 4:3, or 16:9 with the game's
  widescreen flag (D3DPRESENTFLAG_WIDESCREEN), into the drawable; black bars.
- **Cmd+Q / close button / SIGTERM** arrive as `SDL_EVENT_QUIT`: the pump logs
  `quit`, writes the settings and exits with 0.
- **App icon**: the game's dashboard title image (the XBE's `$$XTIMAGE`
  section, XPR0 with a 128x128 DXT1 texture with transparent corners: the round
  "The Matrix / Path of Neo" badge) is decoded at CreateDevice and set with
  `SDL_SetWindowIcon` (the Dock icon while the game runs). The `.app`'s Finder
  icon needs an `.icns` and `CFBundleIconFile` from `tools/build_port.py`.
- Minimum window size 320x240.

## Render scale

Every render target's GL texture is `g_d3d_scale` (= `render_scale`) times the
surface's size (`RtEntry.sw/sh`); the game, the shaders and guest memory keep
the guest sizes:

| What depends on target sizes | How it is handled |
|---|---|
| vertex programs write guest pixels; `pon_surface` = guest size | unchanged: NDC = 2 x pixel / guest size - 1 is the same at any GL size |
| `glViewport` (whole target) | guest size x N |
| D3D viewport as scissor, Clear rectangles and the viewport clear | x N |
| `glPolygonOffset` slope term (per pixel) | factor x N (units unchanged) |
| textures sampled from targets (post effects, back buffer copy, shadow and quarter-size buffers) | normalized coordinates; linear (rect) textures keep `texel_scale` = 1 / guest size, so texel coordinates still address the whole target |
| COPY swap blit back -> front | GL sizes |
| depth read as colour (`depth_as_colour`), colour written back as depth (`colour_to_depth`) | the conversion targets at GL size; `texelFetch(gl_FragCoord)` pairs pixels 1:1 (both views of one memory have the same scale) |
| mip chains assembled from level targets | GL level sizes follow GL's rule from the scaled level 0 (differs from N x guest level once a side reaches 1); levels blitted with scaling |
| cube maps assembled from face targets | edge = N x guest edge |
| guest memory -> target (`rt_upload_from_memory`; levels/faces not drawn) | `put_pixels`: uploaded at guest size and blitted with GL_NEAREST (each pixel replicated, values exact) |
| target -> guest memory (`d3d_rt_readback`, LockRect) | read at GL size, box-filtered N x N to the guest size; the GL texture then stays the (sharper) picture until the CPU writes the memory (at scale 1 the old behaviour) |
| frame dumps, script shots | the GL size (1280x960 at scale 2) |

Not scaled: textures from disc/CPU memory (they keep their resolution),
points/lines (not used by the game).

RESULTS_RENDER_SCALE

## Frame pacing

RESULTS_PACING

## Debugging aids added

- `PON_D3D_PACING=1`: one `[pacing]` line per 300 frames: fps, present
  interval (avg/sd/min/max, frames over 41.7 ms), game blank to present
  latency, `CGLFlushDrawable` time, game blanks per frame.
- `PON_VBLANK=timer`: the old free-running 60 Hz timer instead of the display
  link.
- `PON_SHOT_WINDOW=1`: a script `shot X.png` also saves the window's
  framebuffer as `X_window.png` (black bars included).
- `PON_RENDER_SCALE=N`, `PON_FULLSCREEN=0|1` for test runs.

OPEN_PROBLEMS
