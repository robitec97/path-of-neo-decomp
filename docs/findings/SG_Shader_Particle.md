# SG\Shaders\SG_Shader_Particle.cpp (`0x00174427`–`0x00174F78`, file name hypothesis)

Source: `src/SG/Shaders/SG_Shader_Particle.cpp`; 30 functions, all VALIDATED. Config:
`config/names.manual.d/SG_Shader_Particle.tsv`.

## Bounds and data

- **observed** sgShader_Particle, _ParticleCodevision, _Particle_BulletTrail, _ParticleVolume (RTTI):
  .data `0x002E210C`–`0x002E2157` (programs, group word `0x002E2118`, the volume's changed flag
  `0x002E2138` (read by no code) and density `0x002E213C`, the trail's fade distances), static
  string `0x002E2158`, then the volume's size / velocity, type descriptors and constants up to
  `0x002E224F`. .bss `0x00367A80`–`0x00367CFF`.
- **inferred** `0x00174E2F` (draws the volume) and `0x00174E85` (creates its streak buffer) belong
  here: they use the volume's program and density and are called by the volume code of
  SG\MG_Display.cpp (`0x0015A4A3`, `0x0015BAEA`), which also calls the volume setters. The next
  function, `0x00174F79`, is a method of mgReflectionScene.

## Behaviour

- **observed** The volume (a box of random streaks around the camera; hypothesis rain/dust): 400 pairs
  of vertices at one random point of the unit box (SXRandom seeded with 0xA8EB in the dead argument
  slot; w = 0 / 1 per pair); slot 2 builds 18 registers at `0x00367B80`: (scale(size) *
  translate(centre - size/2)) * matrix and * previous matrix (the previous matrix is reset when the
  matrix moved more than 1000), offset + velocity * time / size, -velocity * step / size with the
  frame time clamped to [0.015, 1/15] (0.015 with game flag 1 of `0x002EED30`), 1/size, a static
  colour (7, 0, 0, 0), fade (1700, 1/1000). The draw call uses count * density / 2 primitives.
- **observed** The bullet trail: 6 registers at `0x00367A88` (start, end and |target - end|, colour,
  texture 3 size / render target size with the texture size rounded to float first, width, fade).
- **observed** The trail and volume upload through the second device pointer `0x0032C568`.

## Validation notes

- Rounding-sensitive sizes (0x01000001) make the trail's float rounding observable (a mutant that
  divides unrounded fails). The render target's slots 6/7 are stand-ins with the same `ret`.
- Harness pitfall met: a mutation tool that restores a file with an older mtime leaves the mutant's
  object in place (build.py rebuilds by mtime); touch restored files.
