## SG_WeatherSystem (`0x001711DE`–`0x00171943`, `src/SG/SG_WeatherSystem.cpp`, __FILE__ `Z:\M3\Code\SG\SG_WeatherSystem.cpp`)

- **observed** RTTI sgWeatherSystem : SX3WeatherSystem (vftable `0x00289004`: slot 0 Start, slot 1
  Draw); no virtual destructor: `0x001711DE` (vftable store, jump to ~SX3WeatherSystem) is what
  SX3WeatherSystem.cpp's delete calls.
- **observed** Start (only the box count argument is used) clears the old pointers without freeing them,
  sets 2000 / 20000 (particles / maximum), allocates the box array (`new SX3WeatherBox[n]` through the
  vector constructor helper), the near distance from the viewport (+0x70), far 3000 (.data
  `0x002E1C88`), radius sqrt(3·far²) and the depth range; returns 1.
- **observed** ClassifyBox culls a box: centre farther than (diagonal + radius) from the camera → 0;
  else its eight corners against the six world frustum planes: all outside one plane → 0, none outside
  any → 2, else 1. Draw only tests for non-zero.
- **observed** Draw (enable byte `0x002E1CA0`): time += max(frame time, 1/3000) (0 while paused, bit 0
  of `0x002EED30`); the particle volume shader gets size 10, the time, a velocity (0, −11.76, 0) kept in
  a function-local static, offset 0; device line width 3.2, no texture, z test on, z write off, blend
  mode 2. With the display's particle buffer: count = min(particles × 0.8, maximum); two colours from
  the base (90/255, 1, 65/255) in HSV with saturation 1 − clamp(code vision pulse) and value
  clamp(0.12) (× 0.23 for the second); per visible box the volume size is the box extent and the
  display draws `count` particles at the box centre. A scale/translation matrix is built per box and
  never used. ResetPrevious once the time exceeds 0.001.
- **reconstruction** sgWeatherSystem is declared once in `src/SG/SG_WeatherSystem.h`, its base and the
  box in `src/Matrix/Shared/Rendering/SX3WeatherSystem.h` (both files include them; the two local views
  had the same layout: this file's names for `+4`, `+8`, `+0x38` replace the other's padding). Start
  returns a BOOL (all of EAX; the RIM command tests EAX, see SX3WeatherSystem.md). The static
  velocity is written out as globals with its guard bit (the pointer passed to the shader is the
  original static's address).
- **tests** ClassifyBox runs the distance functions on a real frustum (one plane tilted) and five boxes
  (inside, one corner outside, crossing, out of range / outside, all corners outside three planes).
- **complete** 4 functions VALIDATED.
