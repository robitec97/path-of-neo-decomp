// zlib_layout.c - checks that port/libc/zlib's z_stream has the layout of the one
// the game passes (WadFile.cpp's z_stream_s, 0x38 bytes: zlib 1.1.4 on a 32-bit
// target). inflateInit_ refuses a stream whose size differs (Z_VERSION_ERROR).
#include "zlib/zlib.h"

_Static_assert(sizeof(z_stream) == 0x38, "z_stream size");
_Static_assert(__builtin_offsetof(z_stream, msg) == 0x18, "z_stream.msg");
_Static_assert(__builtin_offsetof(z_stream, zalloc) == 0x20, "z_stream.zalloc");
_Static_assert(__builtin_offsetof(z_stream, adler) == 0x30, "z_stream.adler");
