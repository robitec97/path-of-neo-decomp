# Matrix\xbox\Code\Graphics\XBRender.cpp (`0x00177D71`–`0x0017811A`)

Source: `src/Matrix/xbox/Code/Graphics/XBRender.cpp`; 12 functions, all VALIDATED. Config:
`config/{names.manual,symbols,callee_types}.d/XBRender.tsv`.

- **observed** `__FILE__` only in `XBRender_Init` (`0x00177EEF`, `new mgDisplayGame` 0x2B060 bytes at
  line 0x1B5); the eleven functions from `0x00177D71` are only reached through the platform slots
  it fills (or each other). .bss `0x00374E08` (critical section), `0x00374E28` (display),
  `0x00374E48` (frame timer, initialised by `0x0021A473`).
- **observed** `XBRender_Init(arg)`: RtlInitializeCriticalSection, `[0x002EF424](arg)`, two 1.0
  floats and 46 function pointers into the platform interface (many the folded empty function
  `0x00023ECD`), then the display.
- **observed** Callbacks: forwarders to platform slots `0x2EF554/558/434/43C` (tail calls pass the
  caller's arguments on), z-write on + device slot 4 (0.0), frame time = (rdtsc - start - paused)
  / 733 MHz * 60 (x87), time of day (GetLocalTime) as three floats, screen size from the viewport
  (+32 bpp), and "present" (unless byte `0x002EEC80`: screen size, display slot 1).
- **note** Executing the timer for real makes the two runs differ (rdtsc); it is stubbed with
  `ret=double` in callee_types.
