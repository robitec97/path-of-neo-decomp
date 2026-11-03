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
  pointer. With `fullscreen = true` the window is created as a normal window and
  made fullscreen right after (`pon_window_init`): created fullscreen, macOS
  returned to a screen-wide window when leaving fullscreen.
- **Window size**: a saved size larger than the screen's usable area (the
  1280x960 default on the owner's 13" screen, 1470x856 points usable) shrinks
  to fit keeping its shape (1098x824); before, macOS cut it to 1280x824 (side
  bars). Minimum 320x240.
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

Checked (scripted runs, `tools/port_run.py`, scratch evidence in the session
scratchpad `polish/`): menus (`menu_s1`/`menu_s2`: start movie, main menu),
the title/main-menu frames dumped by frame number (`dump_s1`/`dump_s2`, frame
440: same frame at both scales, "Load Successful" over the pill with its glow
post effect), and the level's in-engine cutscenes (Morpheus close-up, the
pill hands; `g_s1`/`g_s2`). A comparison script box-downscales the scale-2
image and searches the best shift: **0,0 in every case** (nothing misplaced);
the mean differences (1.6-5/255) come from animation between the two runs.
Scale 2 is visibly sharper (edges, text, the pill's specular highlight); no GL
errors, no new log lines. Not checked: shadow buffers in a lit outdoor scene,
the depth of field in gameplay (no scripted moment for them yet), and
LockRect read-backs of drawn targets (none logged in these runs).

Approximate by design:
- Passes that average neighbouring texels with fixed guest-texel offsets
  (downsampling to the quarter-size buffers, blurs) average over a smaller
  footprint at scale N (they sample N x more pixels than they read): the blur
  and glow are slightly tighter/noisier than on the Xbox, not displaced.
- Read-backs box-filter N x N pixels; data in colour targets (depth packed in
  colour bytes) would be averaged too (only the DOF's depth view does that, and
  it is converted on the GPU, not read back).

## Frame pacing

The game paces itself on its own vertical-blank counter (SwapBackBuffer spins
until two blanks have passed, then presents); `CGLFlushDrawable` does not block
on macOS (0.2-0.4 ms), so the present time is the blank's time + ~0.2 ms.
Speed is right (30.00 fps; the game's frame time is blanks / 60). The problem
was the blank source: a free-running 60 Hz timer is not in phase with the
display (60.00 Hz on the owner's MacBook Air M4, no ProMotion), and the
phase drifts, so presents land sometimes just before and sometimes just after
a display refresh: frames are then shown for 1 or 3 refreshes instead of 2.

Fix: the blanks follow a CoreVideo display link on the main display (every
refresh at 60 Hz, every second at 120 Hz; other rates keep the timer; if the
link stops, e.g. display asleep, the timer takes over until it runs again).

Measured with `PON_D3D_PACING=1` (300-frame windows, steady parts of the same
script, display refreshes counted between consecutive presents):

| Blank source | present interval sd | frames 2 refreshes apart | frames 1 or 3 apart (judder) |
|---|---|---|---|
| 60 Hz timer (before; `PON_VBLANK=timer`) | 0.7 ms | 253-298 of 300 | 2-30 of 300, varying as the phase drifts |
| display link (now) | 0.3-0.7 ms | **300 of 300** | 0 |

Loading phases (movie start, level load) have long frames in both (game
work, not pacing). The script's `shot` PNG encoding stalls the main thread
0.4-0.6 s per shot (two shots: window + target), so do not measure pacing in
runs with shots.

### In a fight (coordinator's question, build with commit 344dba7)

`to_gameplay.txt`, then `hold LY 32767` 8 s and X every 0.6 s for 45 s, no
shots, render scale 2, `PON_D3D_PACING=30`: **30.0 fps in 45 of 46 one-second
windows**; one window had 2 long frames (max 117 ms, consistent with a one-off
pipeline compile, below). `sample` 10 s into the fight (separate run): the main
thread spends ~77 % of its samples in SwapBackBuffer's busy-wait for the blank,
i.e. a fight frame takes ~8 ms of its 33 ms; the fight code runs
(`PushBonesOutOfCapsule`/`FightBoneGroup` in the profile). Other costs seen:
- first use of a draw-state combination compiles a Metal pipeline inside
  Apple's GL (`AGX::Compiler::compileProgram`, ~100 samples): one-off hitches of
  tens of ms when new effects appear;
- `glBlitFramebuffer` for the cube maps / mip chains assembled from targets
  (the specular cube is redrawn every frame): each blit flushes Apple's GL
  command buffer (~1.7 % of the main thread); a shader copy would avoid it;
- `d3d_hash` (per-frame texture checks) ~4.5 %.
The 7-15 fps dips seen in scripted runs come from what the runs do, not the
game: each `shot` encodes PNGs on the main thread (0.4-0.6 s at scale 2), and
attaching `sample` stalls the game ~1 s.

The busy-wait holds the guest lock and keeps one core at 100 % (battery and
heat on a fanless MacBook Air; other guest threads cannot run meanwhile). A
`PON_PORT` variant of SwapBackBuffer's loop calling a host wait (XDK
`D3DDevice_BlockUntilVerticalBlank`, which would release the guest lock and
wait on a condition the blank thread signals after the game's callback) would
fix both; it is a change in `src/` (coordinator) plus a small host function.
Risk: another guest thread holding the lock when the blank arrives delays the
present (measure with `PON_D3D_PACING` refreshes-per-frame).

## Debugging aids added

- `PON_D3D_PACING=1` (or `=N` frames per line, default 300): `[pacing]` lines
  with fps, present interval (avg/sd/min/max, frames over 41.7 ms), game blank
  to present latency, `CGLFlushDrawable` time, game blanks per frame and
  display refreshes per frame (2 = even pacing at 30 fps on 60 Hz).
- `PON_VBLANK=timer`: the old free-running 60 Hz timer instead of the display
  link.
- `PON_SHOT_WINDOW=1`: a script `shot X.png` also saves the window's
  framebuffer as `X_window.png` (black bars included).
- `PON_RENDER_SCALE=N`, `PON_FULLSCREEN=0|1` for test runs.

## Open problems and requests

- **input.c** (not mine): keys pressed together with Cmd still reach the game
  through `SDL_GetKeyboardState` (Cmd+Tab presses BACK, Cmd+H/M their
  letters). Suggest ignoring the keyboard while `SDL_GetModState() & SDL_KMOD_GUI`
  or while the window has no keyboard focus. The fullscreen shortcuts are
  handled (SDL_ResetKeyboard).
- **core.c** (not mine): log lines before `pon_module_init` show the time since
  boot (`[6820.585 settings]`): `g_t0` is set later; setting it at the first
  log line would fix it.
- **tools/build_port.py** (not mine): the Finder icon of `PathOfNeo.app` needs an
  `.icns` (from the title image, e.g. `sips` + `iconutil`) and
  `CFBundleIconFile`; the Dock icon is already set at run time. Optional:
  `-framework CoreVideo` (the display link is loaded with `dlopen` now).
- The display link follows the main display (the one with the menu bar). With
  the window on a second display of another refresh rate the phase lock is
  lost (speed stays right). Not tried with a 120 Hz display (the code takes
  every second refresh) or with a display asleep (timer fallback).
- Fullscreen is macOS's Space fullscreen (an animation of ~0.7 s; Cmd+Tab and
  Mission Control work as for other apps).
- Script shots encode PNGs on the main thread (0.4-0.6 s each).
- Testing the shortcuts unattended needs the game window to be active:
  `postkey`/`activate` helpers (CGEventPostToPid with the modifier keys pressed
  as their own events; NSRunningApplication activate) in the session
  scratchpad; posted keys are dropped while another app is active (Cmd+Q, a
  menu shortcut, still works).

