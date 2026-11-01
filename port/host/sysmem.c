// sysmem.c - the memory imports: the CRT heap, XAPI virtual and physical memory,
// D3D contiguous memory, debug output.
#include "runtime.h"
#include "threads.h"

u32 w2c_pon_malloc(struct w2c_pon* ctx, u32 size) {
    (void)ctx;
    return pon_heap_alloc(size, 16);
}

void w2c_pon_free(struct w2c_pon* ctx, u32 p) {
    (void)ctx;
    pon_heap_free(p);
}

u32 w2c_pon_realloc(struct w2c_pon* ctx, u32 p, u32 size) {
    (void)ctx;
    return pon_heap_realloc(p, size);
}

// VirtualAlloc(address, size, type, protect): reserve+commit in one go; the
// guest heap hands out page-aligned zeroed memory.
#define MEM_COMMIT 0x1000u
#define MEM_RESERVE 0x2000u
u32 w2c_pon_VirtualAlloc(struct w2c_pon* ctx, u32 addr, u32 size, u32 type, u32 protect) {
    (void)ctx;
    (void)protect;
    if (addr) {
        // Committing pages of an earlier reservation: already usable.
        if (type & MEM_COMMIT) return addr & ~0xFFFu;
        pon_log_once("valloc-addr", "VirtualAlloc at a fixed address 0x%08X (size 0x%X) refused", addr, size);
        return 0;
    }
    u32 p = pon_heap_alloc(size, 4096);
    if (p) memset(gptr(p), 0, size);
    return p;
}

u32 w2c_pon_VirtualFree(struct w2c_pon* ctx, u32 addr, u32 size, u32 type) {
    (void)ctx;
    (void)size;
    if (type & 0x8000u) pon_heap_free(addr);   // MEM_RELEASE; MEM_DECOMMIT keeps the pages
    return 1;
}

// Physical (contiguous) memory: guest addresses from 0x80000000, so that
// `& 0x7FFFFFFF` (the GPU's view) and `| 0x80000000` (the CPU's) name the same bytes.
u32 w2c_pon_XPhysicalAlloc(struct w2c_pon* ctx, u32 size, u32 max_phys, u32 align, u32 protect) {
    (void)ctx;
    (void)max_phys;
    (void)protect;
    u32 p = pon_contig_alloc(size, align ? align : 4096);
    if (p) memset(gptr(p), 0, size);
    return p;
}

u32 w2c_pon_XPhysicalProtect(struct w2c_pon* ctx, u32 addr, u32 size, u32 protect) {
    (void)ctx;
    (void)addr;
    (void)size;
    (void)protect;
    return 0;   // returns the previous protection
}

u32 w2c_pon_D3D_AllocContiguousMemory(struct w2c_pon* ctx, u32 size, u32 align) {
    (void)ctx;
    u32 p = pon_contig_alloc(size, align ? align : 4096);
    if (p) memset(gptr(p), 0, size);
    return p;
}

void w2c_pon_D3D_FreeContiguousMemory(struct w2c_pon* ctx, u32 p) {
    (void)ctx;
    pon_contig_free(p);
}

// MEMORYSTATUS: the Xbox's 64 MB, with what the guest heap has in use.
void w2c_pon_GlobalMemoryStatus(struct w2c_pon* ctx, u32 out) {
    (void)ctx;
    u32 used, free_bytes;
    pon_heap_stats(&used, &free_bytes);
    u32 total = 64u << 20;
    u32 avail = used < total - (8u << 20) ? total - (8u << 20) - used : 4u << 20;
    wr32(out + 0, 32);          // dwLength
    wr32(out + 4, 0);           // dwMemoryLoad
    wr32(out + 8, total);       // dwTotalPhys
    wr32(out + 12, avail);      // dwAvailPhys
    wr32(out + 16, total);      // dwTotalPageFile
    wr32(out + 20, avail);      // dwAvailPageFile
    wr32(out + 24, 0x7FFE0000); // dwTotalVirtual
    wr32(out + 28, 0x7FFE0000 - used);
}

void w2c_pon_OutputDebugStringA(struct w2c_pon* ctx, u32 s) {
    (void)ctx;
    char buf[1024];
    snprintf(buf, sizeof buf, "%s", gstr(s) ? gstr(s) : "(null)");
    size_t n = strlen(buf);
    while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    pon_log("guest", "%s", buf);
}

// The CRT's _aligned_malloc/_aligned_free (Havok's hkSystemMemory uses them).
u32 w2c_pon_aligned_malloc(struct w2c_pon* ctx, u32 size, u32 align) {
    (void)ctx;
    if (align & (align - 1)) return 0;   // EINVAL: not a power of two
    return pon_heap_alloc(size, align ? align : 16);
}

void w2c_pon_aligned_free(struct w2c_pon* ctx, u32 p) {
    (void)ctx;
    pon_heap_free(p);
}
