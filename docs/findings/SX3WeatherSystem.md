# Matrix\Shared\Rendering\SX3Prim.cpp and SX3WeatherSystem.cpp

Sources: `src/Matrix/Shared/Rendering/SX3Prim.cpp` (`0x000AB6C8`, 1 function) and
`SX3WeatherSystem.cpp` (`0x000AB706`–`0x000AB992`, 8 functions). All VALIDATED.

- **observed** SX3Prim.cpp: one function, `new SX3Primitive` (0xAC bytes, constructor `0x0016F1B0`,
  RTTI vftable `0x002AE5D4`) at line 0x34; called by the Louie render objects (`0x00144A6C`).
- **observed** The SX3WeatherSystem vftable (`0x00288FF8`, slot 0 `return 0` with five arguments,
  slot 1 empty) precedes "SX3WeatherSystem.cpp" in `.rdata` (as the library vftable precedes its
  file's path), so the file starts with `0x000AB706` (slot 0; the same code is SX3ResourceManager's
  slot 9). sgWeatherSystem (SG\SG_WeatherSystem.cpp) derives from it; its destructor `0x001711DE`
  jumps to `~SX3WeatherSystem` (`0x000AB70B`, frees `+0x0C` and the boxes `+0x34`).
- **observed** Up to 16 weather systems at `0x00306970` (count `0x003069B0`): `Create` (`0x000AB960`,
  `new sgWeatherSystem`, only the vptr is set), `UpdateAll` (`0x000AB91F`: `SetDepthRange(+0x10,
  +0x14)` then slot 1 = Draw), `FreeAll` (`0x000AB8E0`, called by SX2Game's unload).
- **observed** `AddBox(min, max)` (`0x000AB732`) stores a box while `count < capacity` (unsigned) and
  the diagonal (sum of squares on the x87 stack in the order z, y, x, then sqrt); `SetDepthRange`
  projects (0, 0, -(d + 60)) for both distances with the viewport projection (`+0x94`) and keeps z / w,
  and far * sqrt(3) (sqrt of 3 far^2 on the x87 stack). `0x000AB8DD` (ten arguments from the RIM
  command: the box scale and seven parameters) is empty in this build.
- **inferred** The RIM command (gameRimExeGlobal.cpp `0x00125C7D`) sets `+0x10`/`+0x14` from two
  parameters (near/far: hypothesis) and calls `Start` (slot 0) with the box count.
- **reconstruction** `SX3WeatherSystem.h` declares SX3WeatherSystem (0x3C bytes, offsets checked),
  SX3WeatherBox and the three list functions; sgWeatherSystem comes from `SG/SG_WeatherSystem.h`. The
  fields SG_WeatherSystem.cpp names (`+4` particles, `+8` maximum, `+0x38` started) replaced this file's
  padding. The other views were folded into it: gameRimExeGlobal.h's `RimWeather` (slot 0 `Start`,
  `AddBox_000AB732`, `Fn_000AB8DD` = SetParams, `m_10`/`m_14` = `m_near`/`m_far`, `Weather_Get_000AB960`
  = `SX3WeatherSystem_Create`), MG_Display.cpp's `SX3WeatherSystem_UpdateAll_000AB91F` and SX2Game.cpp's
  `Fn_000AB8E0` (FreeAll); those files include the headers now.
- **observed** Slot 0 returns a BOOL, as the RIM view had it: `0x000AB706` is `xor eax, eax`,
  sgWeatherSystem's `0x0017149E` returns 1 through `mov eax, edi`, and the RIM command tests EAX
  (`test eax, eax`). Declared `BOOL` (was `u8`); both tests compare all of EAX (`ret=int`).
- **observed** UpdateAll's only caller (`0x0015A59B`) pushes the frame step (`0x002EECC4`) and pops it;
  the body never reads it. **inferred** an unused float parameter: declared `UpdateAll(f32 frameStep)`
  (was `()`), as MG_Display.cpp's view already had it.
