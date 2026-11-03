// xbe.c - loads the owner's default.xbe into guest memory at its original
// addresses: the data the reconstruction expects (globals, vtables, tables).
// Its code is never run.
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#endif
#include <stdlib.h>

#include "iso.h"
#include "os/os.h"
#include "runtime.h"

// The Europe release (title 4947007C, version 3) the reconstruction was made from.
static const char kXbeSha256[] = "7237512d0d2b8828d64b043a0ded9a056bae09f3595b46f1b3c68896ffc5a817";

static u32 le32(const u8* p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

void pon_xbe_load(void) {
    u32 size = 0;
    u8* x = pon_iso_read_file("default.xbe", &size);
    if (!x) pon_fatal("default.xbe not found on the disc image %s", pon_iso_path());
    u8 digest[32];
#ifdef __APPLE__
    CC_SHA256(x, size, digest);
#else
    pon_sha256(x, size, digest);   // (os/sha256.c)
#endif
    char hex[65];
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
    if (strcmp(hex, kXbeSha256) != 0)
        pon_fatal("default.xbe has SHA-256 %s; this port needs the Europe release (%s). "
                  "Use the original, unpatched disc image.", hex, kXbeSha256);
    u32 base = le32(x + 0x104), hdr_size = le32(x + 0x108);
    u32 nsec = le32(x + 0x11C), sh = le32(x + 0x120);
    if (base != PON_XBE_BASE) pon_fatal("default.xbe base 0x%08X", base);
    memcpy(gptr(base), x, hdr_size);
    for (u32 i = 0; i < nsec; i++) {
        const u8* h = x + (sh - base) + i * 0x38;
        u32 va = le32(h + 4), vsize = le32(h + 8), raw = le32(h + 12), rsize = le32(h + 16);
        memset(gptr(va), 0, vsize);
        memcpy(gptr(va), x + raw, rsize < vsize ? rsize : vsize);
    }
    pon_log("xbe", "default.xbe loaded: %u sections, 0x%08X-0x%08X", nsec, base, base + le32(x + 0x10C));
    free(x);
}
