# SG\SG_NormalizationCubeMap.cpp (`0x00165EB6`–`0x0016616D`)

Source: `src/SG/SG_NormalizationCubeMap.cpp`; 5 functions incl. the generated deleting
destructor `0x00166152`, all VALIDATED. Config: `config/{names.manual,generated_functions,
custom_conventions,symbols}.d/SG_NormalizationCubeMap.tsv`. Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_NormalizationCubeMap.cpp" (`0x002ADCCC`) in the
  constructor (`0x001660ED`, line 0x19). Starts with the texel helper after SG_MoviePlayer.cpp;
  the particle element code follows at `0x0016616E`. .rdata `0x002ADCC4`–`0x002ADCF7`
  (vftable `0x002ADCC8`, one slot), .data `0x002E1710` (0.5), .bss `0x0032C6BC`.

## Behaviour

- **observed** sgNormalizationCubeMap (RTTI): mgDisplayGame makes it with the size at
  `0x002E1224`; it holds an sgTextureCube_Xbox (0x70 bytes, GPU label "NormalizationCubeMap") and
  fills the six faces texel by texel in swizzled order (the swizzler `0x00157864`). A texel is
  the direction (u, v) = (x, y) * 1 / (size - 1) - 0.5 (`0x0032C6BC`, `0x002E1710`) on the face
  (the face's axis at +-0.5, u/v mirrored per face), normalized and packed 0xFFrrggbb with each
  component c * 127 + 128 (x87, truncated). The movie player rebuilds it after a movie.

## Reconstruction notes

- The texel helper `0x00165EB6` gets the face in EAX (/GL custom convention).
- The x87 expression keeps the components unrounded until the truncation.
