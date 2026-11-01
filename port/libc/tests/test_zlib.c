// test_zlib.c - port/libc/zlib (zlib 1.1.4 inflate) as the game uses it
// (WadFile.cpp Wad_Inflate: inflateInit_(&s, "1.1.4", sizeof s), one inflate call
// with Z_FINISH or Z_SYNC_FLUSH, inflateEnd; its own zalloc/zfree), on streams made
// by the host's zlib (run_tests.sh writes them).
//
// Built natively by run_tests.sh; empty in the game core build (see test_libc.c).
#ifdef PON_LIBC_TEST_MAIN
// (zlib.h first: zconf.h of 1.1.4 does not define Byte when TARGET_OS_MAC is
// defined; run_tests.sh undefines Apple clang's predefinition)
#include "../zlib/zlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_allocs, g_live;
static voidpf zalloc_count(voidpf opaque, uInt items, uInt size) {
    (void)opaque;
    g_allocs++;
    g_live++;
    return malloc((size_t)items * size);
}
static void zfree_count(voidpf opaque, voidpf p) {
    (void)opaque;
    g_live--;
    free(p);
}

static unsigned char* load(const char* path, size_t* n) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char* p = malloc(*n + 1);
    *n = fread(p, 1, *n, f);
    fclose(f);
    return p;
}

int main(int argc, char** argv) {
    int fail = 0, total = 0;
    size_t nplain;
    char path[1024];
    snprintf(path, sizeof path, "%s/plain.bin", argv[1]);
    unsigned char* plain = load(path, &nplain);
    if (!plain) return 2;
    for (int level = 0; level <= 9; level += 3) {
        for (int finish = 0; finish <= 1; finish++) {
            size_t nz;
            snprintf(path, sizeof path, "%s/z%d.bin", argv[1], level);
            unsigned char* z = load(path, &nz);
            unsigned char* out = calloc(1, nplain + 64);
            z_stream s;
            memset(&s, 0xCD, sizeof s);   // the game leaves `opaque` and others uninitialised
            s.next_in = z;
            s.avail_in = (uInt)nz;
            s.next_out = out;
            s.avail_out = (uInt)nplain;
            s.zalloc = zalloc_count;
            s.zfree = zfree_count;
            g_allocs = g_live = 0;
            int r0 = inflateInit_(&s, "1.1.4", (int)sizeof s);
            int r1 = inflate(&s, finish ? Z_FINISH : Z_SYNC_FLUSH);
            unsigned long produced = s.total_out;
            int r2 = inflateEnd(&s);
            total++;
            if (r0 != Z_OK || r1 != Z_STREAM_END || r2 != Z_OK || produced != nplain || memcmp(out, plain, nplain) ||
                g_live != 0) {
                fprintf(stderr, "FAIL zlib level %d %s: init %d inflate %d end %d, %lu of %zu bytes, %d allocations live\n",
                        level, finish ? "Z_FINISH" : "Z_SYNC_FLUSH", r0, r1, r2, produced, nplain, g_live);
                fail++;
            }
            free(z);
            free(out);
        }
    }
    // A wrong version is refused, as the original refuses one.
    z_stream s;
    memset(&s, 0, sizeof s);
    total++;
    if (inflateInit_(&s, "2.0", (int)sizeof s) != Z_VERSION_ERROR) {
        fprintf(stderr, "FAIL zlib: version \"2.0\" accepted\n");
        fail++;
    }
    printf("zlib 1.1.4 inflate: %d of %d checks pass\n", total - fail, total);
    return fail ? 1 : 0;
}
#endif
