# SG particle element (`0x0016616E`–`0x00168733`)

Source: `src/unknown/SG_ParticleElement.cpp`; 25 functions incl. the generated deleting destructor
`0x001665C4`, all VALIDATED. Config: `config/{names.manual,generated_functions}.d/SG_ParticleElement.tsv`.
Kinds as in `docs/FINDINGS.md`.

## Bounds and file name

- **hypothesis** `SG\SG_ParticleElement.cpp` (no `__FILE__`; RTTI sgParticleElement, messages
  "sgParticleElement::GetMaterial()" and "sgSetParticleMaterial()", the marker
  "sgUpdateParticles()"; it sorts between SG_NormalizationCubeMap.cpp and SG_RenderElement.cpp).
  One unit: the drawers share the batch (`0x0033E078`), its count (`0x0032C6DC`) and the UV block
  (`0x0032C6E8`). .rdata `0x002ADCF8`–`0x002ADDCF` (marker text, vftable `0x002ADD10`, the two
  messages), .data `0x002E173C` (-1), .bss `0x0032C6C0`–`0x0032C707`, the 6000 elements
  `0x0032C708`–`0x0033E047` and the batch `0x0033E078`–`0x0033E9D7`.

## Behaviour

- **observed** The platform hooks (XBRender.cpp's table): `0x00166310` stores the arguments of
  particleEngineUpdate and clears the counters, `0x001662DA` the particle WAD's texture library
  (also g_pfxTextures and the bullet trails), `0x00166302` clears the trails. sgUpdateParticles
  (mgDisplayGame::UpdateEffects) runs particleEngineUpdate.
- **observed** ParticleEffect::vf04 files each visible emitter with particles as one of 6000
  static sgParticleElements (`0x00167FF7`): its slot 4 adds it to display list 0xD with the
  emitter's view depth (`0x0033EA48`, the viewport's matrix +0x238), and to 0xF when the
  material's first property has type 0x22 (**hypothesis**: refraction). Slot 1 runs
  PfxEmitter::Render and flushes; slot 2 is the material of the first particle's texture frame.
- **observed** Drawing is immediate-mode emulation: a 100-vertex batch {xyz, ARGB, uv} filled by
  two helpers shaped like D3DDevice_SetVertexData2f(reg 9 = texcoord 0) / SetVertexData4f(reg 0
  = position, w unused) and drawn as quads (DrawPrimitiveUP type 5) when full or at a material
  change (only with more than 3 vertices). The colour is stored into the next vertex before the
  texcoord call, which may flush: on a full batch it goes to slot 100, past the batch
  (`0x0033E9E4`), and vertex 0 of the next batch keeps the previous batch's first colour (as coded).
- **observed** Per particle: UVs from the frame grid (definition +0x1E2 cells per row) or a
  sub-rectangle (+0x1DA/+0x1DE) for flags124 0x2000 emitters, mirrored by flags128 0x40000 /
  0x80000; attach-mode emitters (flags124 8) swap v and (unless 0x800) map v to the life left;
  then the particle shader and the frame's material when changed. Three drawers (selected by
  ParticleEffect.cpp): camera-facing quads (inverse view, spin), oriented quads (spin, tilt1
  about y or the emitter matrix's first row with flags130 0x20000, tilt0 about x, the emitter
  matrix unless def flags10 0x20000), streaks from the start position to the position (a
  direction matrix with flags130 0x200, a quarter turn with 0x40000).
- **observed** `0x00167840` draws SX2Game.cpp's swoosh ring buffers, `0x00167BAF` Goo.cpp's
  decals (quads in the surface plane, half the sampled light; the batch is left for the
  caller), `0x00168031` the emitters sharing one particle set: particles are placed
  analytically from Pfx_Rand values at their age (a random life), position + drift +
  (direction + velocity) * age + 0.5 - drag * age^2 (as coded: the 0.5 and the missing 1/2),
  then drawn as camera-facing quads; the emitter's four flag words are written back unchanged.

## Reconstruction notes

- `0x0016616E` (a Vec4 scaled, returned by value) is a member of a view derived from Vec4
  (VectorMath.h not edited); `0x00168031`'s test runs it (`execute=`), since the caller reads the
  result through the returned pointer.
- The Pfx_Rand arithmetic is x87 (`x87` type), each random value in its own statement (the call
  order matters); the streak and goo colour code mirrors the original's rounding points.
- The ARGB colour via ColourF::PackARGB (`0x00117251`); the definition's +0x1DA/+0x1DE words are
  read by offset (ParticleEffect.h leaves them unnamed; not edited).
