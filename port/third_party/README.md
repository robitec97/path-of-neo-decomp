# Third-party code in the port

Code from other projects, with its licence file next to it. The port, tooling,
and host platform layer are released under **GPL-3.0** (see root [`LICENSE`](../../LICENSE)),
which is compatible with all third-party licences listed below.

| Directory | Project | Version / commit | URL | Licence |
|---|---|---|---|---|
| `chupathingy/` (xbox_texels.c/.h, adapted) | Chupathingy (`port/linux/src/xbox_textures.c`) | 9990568507eede8b81edd5437a4860de5465c408 | https://github.com/ChupathingyCE/chupathingyce | GPL-3.0 |
| `port/host/d3d/shaders/` (`vsh.c`, `psh.c`, adapted/rewritten) | xemu (`hw/xbox/nv2a/pgraph/glsl/{vsh,vsh-prog,psh}.c`) | dc10b4ce | https://github.com/xemu-project/xemu | GPL-2.0-or-later |
| `stb/` (stb_dxt.h) | stb_dxt v1.12 | 003501f6d7a8668ce8b6d875e34dd97ad0d5d5b5 | https://github.com/nothings/stb | MIT or public domain |
| `pl_mpeg/` (pl_mpeg.h) | pl_mpeg (MPEG-1 video decoder, MPEG-PS demuxer) | c871f2be022ece7ef4f64230b4fb8e1fb9eb6023 | https://github.com/phoboslab/pl_mpeg | MIT |
| (in `port/host/dsound/dsound_mixer.c`: the Xbox ADPCM block layout, 64 samples with the last nibble as padding) | OpenCE (`port/linux/src/dsound_sdl.c`) | 81a768bc81fadfdaa8a1a78141e7fc2efe69a07f | https://github.com/OpenCommunityEdition/OpenCE | CC0-1.0 (up to that commit) |
| `port/libc/zlib` | zlib (inflate only: adler32, infblock, infcodes, inffast, inflate, inftrees, infutil, zutil; unmodified) | 1.1.4 (the version the XBE links: "inflate 1.1.4 Copyright 1995-2002 Mark Adler" at 0x002B9C29); zlib-1.1.4.tar.gz SHA-256 9e3e973174f9910fd51539ef9ce94c86a3943d4f897fab8e9adf4b19e6a8291e | https://zlib.net/fossils/zlib-1.1.4.tar.gz | zlib (`port/libc/zlib/LICENSE`) |
| `khronos/` (GL/glcorearb.h, KHR/khrplatform.h; unmodified) | Khronos OpenGL and EGL registries: the OpenGL core profile header used on Linux and Windows (port/host/os/gl.h) | downloaded 2026-11-03; glcorearb.h SHA-256 65fae555a8b3b5709099837001e0c14228b3e45651e2d0fa2ad22649833921e1, khrplatform.h 7b1e01aaa7ad8f6fc34b5c7bdf79ebf5189bb09e2c4d2e79fc5d350623d11e83 | https://registry.khronos.org/OpenGL/api/GL/glcorearb.h, https://registry.khronos.org/EGL/api/KHR/khrplatform.h | MIT (`khronos/LICENSE`) |
