## SG_Texture_Xbox (`0x00170337`–`0x001707EC`, `src/Matrix/xbox/Code/Graphics/SG_Texture_Xbox.cpp`)

- **observed** __FILE__ `Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_Texture_Xbox.cpp` (cube faces, line
  376). RTTI sgTexture_Xbox (base sgTexture, vftable `0x002AE7D8`, 0x3C bytes: D3D texture header at
  +0x24, memory +0x38) and sgTextureCube_Xbox (base sgTextureCube : sgTexture, vftable `0x002AE884`,
  0x70 bytes: faces' memory +0x24, D3D cube header +0x28, six face textures +0x3C, six render surfaces
  +0x54, memory +0x6C; slots 10/11 give a face's texture / surface).
- **observed** The constructor warns ("SG PERFORMANCE WARNING ... texture size") for sizes ≥ 1024
  (unsigned compare), sets the header with XGSetTextureHeader (tiled textures: XB_TilePitch(width, 32)
  pitch, size pitch·height, 0x4000 alignment, else 0x80). Without given memory it takes the video heap
  region of the current category (sgGpu_*), else SXAlloc heap 2 with the GPU label; clears size+align
  bytes and aligns. The cube makes one level of six faces, each also an sgTexture_Xbox (flags 9) over
  its part, plus a render surface; AddRef of the cube runs under the device lock, the 2D one not.
- **original bug** sgTexture_Xbox::GetLevelData (`0x001705D4`) never returns for a level other than 0:
  the size-halving loop has no exit (its offset sum was optimised away; callee-saved registers are not
  even saved). The destructors free nothing (memory, D3D registration, cube faces and surfaces).
- **observed** The constructor's allocation pushes the size before sgGpu_GetCategory, an argument
  neither GetCategory nor TakeRegionAddress reads.
- **reconstruction** The endless loop is kept with an asm barrier; its runs end in the harness's
  timeout in both builds (inconclusive seeds) while the level 0 seeds pass. XDK entry points not yet
  mapped (D3DTexture_LockRect, D3DResource_AddRef, XGSetCubeTextureHeader, name a hypothesis) are in
  config/symbols.d/SG_Texture.tsv.
- **complete** 15 functions + 2 generated (`0x001705B8`, `0x001707CC`) VALIDATED.
