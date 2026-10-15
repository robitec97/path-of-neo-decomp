# SG\SG_RenderElement.cpp (`0x00168734`–`0x001687AF`)

Source: `src/unknown/SG_RenderElement.{h,cpp}`; 4 functions incl. the generated deleting destructor
`0x00168794`, all VALIDATED. Config: `config/{names.manual,generated_functions}.d/SG_RenderElement.tsv`.
Kinds as in `docs/FINDINGS.md`.

## Bounds and file name

- **hypothesis** `SG\SG_RenderElement.cpp` (class name; no `__FILE__`). The SG files link in ASCII
  order: the unit follows the particle element code (whose last function is `0x00168031`) and
  precedes SG_RenderList.cpp, whose first function `0x001687B0` uses that file's .bss. .rdata:
  the sgRenderElement vftable `0x002ADDD4` between the particle messages and sgRenderList's
  vftable.

## Behaviour

- **observed** sgRenderElement (8 bytes, suNonCopyable, RTTI): `+4` a material (an sgMaterial),
  referenced by the second constructor (`0x00168741`, when not NULL) and released by the
  destructor (`0x001578F5`). Slot 1 (draw) is pure; slots 2/3 (get/set the material) are inline
  and were emitted with sgMesh (`0x00162EFA`, `0x00162EFE`). Its constructors are used by sgMesh,
  sgParticleElement and `0x0016F1B0`.

## Reconstruction notes

- Slot 1 is declared non-pure (clang traps the deleting destructor of an abstract class).
