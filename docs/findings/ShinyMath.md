# ShinyMath.cpp (`0x0010FDBD`–`0x001100F4`; colour and scalar helpers)

Source: `src/unknown/ShinyMath.cpp`. 7 functions, all VALIDATED. No `__FILE__` string; the file
and function names are descriptive (other files call the HSV pair `sgColour_FromHSV` /
`sgColour_ToHSV`, the packed colour constructor `HudColour(u32)`, the wrap `sgWrap`).

## Bounds

- **observed** `.rdata` after SX2SimpleSpaceWarp's data starts with "SHINYMATRIX2" (`0x0029FE88`,
  unreferenced) and float constants; e (`0x0029FEBC`) is read by `0x00110045`. Matrix.cpp starts at
  `0x001100F5`.

## Findings

- `SXColour_FromHSV`: hue in degrees (360 or more counts as 0) × 1/60 (0x3C888889), sector by
  truncation; sectors outside 0–5 (negative hues) give black with alpha 1.
- `SXColour_ToHSV`: hue 0 for greys; negative hues get 360 added; NaN channels fall through to
  hue 0 for the sector (no channel equals the maximum).
- `SXGaussian(x, σ)` = e^(−x²/(2σ²)) / max(√(2πσ), 0.001) — the normalisation uses σ, not σ²
  (as the original computes it).
