// memory.c - the guest heaps: malloc-style memory and contiguous (GPU) memory.
//
// Every block has a 16-byte header in guest memory just before the payload:
//   +0 magic   +4 usable size   +8 block start (for aligned blocks)   +12 class
// Small blocks (up to 32 KB) come from per-class free lists (the link is the
// payload's first word); slabs and large blocks are page ranges handed out
// first-fit from a sorted list of free ranges kept on the host.
#include <pthread.h>
#include <stdlib.h>

#include "runtime.h"

#define MAGIC 0x484E4F50u   // "PONH"
#define HDR 16u
#define PAGE 4096u
#define LARGE_CLASS 0xFFFFFFFFu

typedef struct {
    u32 start, size;
} Range;

typedef struct {
    Range* free;
    size_t n, cap;
    u32 lo, hi;
    u64 used;
} Arena;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static Arena g_heap = {.lo = PON_HEAP_LO, .hi = PON_HEAP_HI};
static Arena g_contig = {.lo = PON_CONTIG_LO, .hi = PON_CONTIG_HI};

static void arena_init(Arena* a) {
    if (a->free) return;
    a->cap = 256;
    a->free = malloc(a->cap * sizeof(Range));
    a->free[0] = (Range){a->lo, a->hi - a->lo};
    a->n = 1;
}

static u32 align_up(u32 v, u32 al) { return (v + al - 1) & ~(al - 1); }

// First fit: `size` bytes (a multiple of PAGE), page aligned.
static u32 arena_take(Arena* a, u32 size) {
    arena_init(a);
    for (size_t i = 0; i < a->n; i++) {
        Range* r = &a->free[i];
        if (r->size < size) continue;
        u32 start = r->start;
        if (r->size == size) {
            memmove(&a->free[i], &a->free[i + 1], (a->n - i - 1) * sizeof(Range));
            a->n--;
        } else {
            r->start += size;
            r->size -= size;
        }
        a->used += size;
        return start;
    }
    return 0;
}

static void arena_give(Arena* a, u32 start, u32 size) {
    size_t i = 0;
    while (i < a->n && a->free[i].start < start) i++;
    bool merge_prev = i > 0 && a->free[i - 1].start + a->free[i - 1].size == start;
    bool merge_next = i < a->n && start + size == a->free[i].start;
    if (merge_prev && merge_next) {
        a->free[i - 1].size += size + a->free[i].size;
        memmove(&a->free[i], &a->free[i + 1], (a->n - i - 1) * sizeof(Range));
        a->n--;
    } else if (merge_prev) {
        a->free[i - 1].size += size;
    } else if (merge_next) {
        a->free[i].start = start;
        a->free[i].size += size;
    } else {
        if (a->n == a->cap) a->free = realloc(a->free, (a->cap *= 2) * sizeof(Range));
        memmove(&a->free[i + 1], &a->free[i], (a->n - i) * sizeof(Range));
        a->free[i] = (Range){start, size};
        a->n++;
    }
    a->used -= size;
}

// ---- small blocks ---------------------------------------------------------------------
#define NCLASS 48
static u32 g_class_size[NCLASS];
static u32 g_nclass;
static u32 g_free_list[NCLASS];
static u32 g_slab_cur[NCLASS], g_slab_end[NCLASS];
#define SMALL_MAX 32768u

static void classes_init(void) {
    if (g_nclass) return;
    u32 s = 16;
    while (s <= SMALL_MAX && g_nclass < NCLASS) {
        g_class_size[g_nclass++] = s;
        u32 next = s < 128 ? s + 16 : align_up(s + s / 4, 16);
        s = next;
    }
    g_class_size[g_nclass - 1] = SMALL_MAX;
}

static int class_of(u32 total) {
    for (u32 c = 0; c < g_nclass; c++)
        if (g_class_size[c] >= total) return (int)c;
    return -1;
}

static u32 small_alloc(int c) {
    u32 b = g_free_list[c];
    if (b) {
        g_free_list[c] = rd32(b);
        return b;
    }
    u32 sz = g_class_size[c];
    if (g_slab_cur[c] + sz > g_slab_end[c]) {
        u32 slab = sz * 64 < 256 * 1024 ? 256 * 1024 : align_up(sz * 16, PAGE);
        u32 at = arena_take(&g_heap, slab);
        if (!at) return 0;
        g_slab_cur[c] = at;
        g_slab_end[c] = at + slab;
    }
    b = g_slab_cur[c];
    g_slab_cur[c] += sz;
    return b;
}

// ---- API ---------------------------------------------------------------------------------
static u32 alloc_in(Arena* a, u32 size, u32 align, bool small_ok) {
    if (align < 16) align = 16;
    classes_init();
    u32 total = align_up(size ? size : 1, 16) + HDR + (align > 16 ? align : 0);
    int c = small_ok ? class_of(total) : -1;
    u32 block, block_size;
    if (c >= 0) {
        block = small_alloc(c);
        block_size = g_class_size[c];
    } else {
        // Large blocks: whole pages; a larger alignment is found inside the block.
        block_size = align_up(align_up(size ? size : 1, 16) + HDR + (align > 16 ? align : 0), PAGE);
        block = arena_take(a, block_size);
        c = -1;
    }
    if (!block) return 0;
    u32 payload = align_up(block + HDR, align);
    u32 h = payload - HDR;
    wr32(h + 0, MAGIC);
    wr32(h + 4, block + block_size - payload);
    wr32(h + 8, block);
    wr32(h + 12, c >= 0 ? (u32)c : LARGE_CLASS);
    if (c < 0) wr32(h + 4, block_size - (payload - block));
    return payload;
}

static bool header_ok(u32 p) {
    return p >= HDR && rd32(p - HDR) == MAGIC;
}

static void free_in(Arena* a, u32 p) {
    u32 h = p - HDR;
    u32 block = rd32(h + 8), c = rd32(h + 12);
    wr32(h, 0);
    if (c == LARGE_CLASS) {
        u32 size = rd32(h + 4) + (p - block);
        arena_give(a, block, align_up(size, PAGE));
    } else if (c < g_nclass) {
        wr32(block, g_free_list[c]);
        g_free_list[c] = block;
    }
}

u32 pon_heap_alloc(u32 size, u32 align) {
    pthread_mutex_lock(&g_lock);
    u32 p = alloc_in(&g_heap, size, align, true);
    pthread_mutex_unlock(&g_lock);
    if (!p) pon_log("heap", "out of guest heap (%u bytes requested)", size);
    return p;
}

void pon_heap_free(u32 p) {
    if (!p) return;
    pthread_mutex_lock(&g_lock);
    if (!header_ok(p)) {
        pthread_mutex_unlock(&g_lock);
        pon_log_once("heap-badfree", "free of 0x%08X: not a heap block (ignored)", p);
        return;
    }
    free_in(&g_heap, p);
    pthread_mutex_unlock(&g_lock);
}

u32 pon_heap_size(u32 p) { return p && header_ok(p) ? rd32(p - HDR + 4) : 0; }

u32 pon_heap_realloc(u32 p, u32 size) {
    if (!p) return pon_heap_alloc(size, 16);
    if (!size) {
        pon_heap_free(p);
        return 0;
    }
    u32 old = pon_heap_size(p);
    if (size <= old) return p;
    u32 n = pon_heap_alloc(size, 16);
    if (n) {
        memcpy(gptr(n), gptr(p), old);
        pon_heap_free(p);
    }
    return n;
}

u32 pon_contig_alloc(u32 size, u32 align) {
    pthread_mutex_lock(&g_lock);
    u32 p = alloc_in(&g_contig, size, align ? align : PAGE, false);
    pthread_mutex_unlock(&g_lock);
    if (!p) pon_log("heap", "out of contiguous memory (%u bytes requested)", size);
    return p;
}

void pon_contig_free(u32 p) {
    if (!p) return;
    pthread_mutex_lock(&g_lock);
    if (header_ok(p)) free_in(&g_contig, p);
    pthread_mutex_unlock(&g_lock);
}

void pon_heap_stats(u32* used, u32* free_bytes) {
    pthread_mutex_lock(&g_lock);
    arena_init(&g_heap);
    *used = (u32)g_heap.used;
    *free_bytes = (u32)((g_heap.hi - g_heap.lo) - g_heap.used);
    pthread_mutex_unlock(&g_lock);
}

// The page ranges in use (handed out, not free) of the guest heap (contig = 0) or
// contiguous memory (contig = 1), in address order: out[2i] = start, out[2i+1] =
// end (exclusive). Returns the number of ranges (up to max_ranges are written).
// For tools that snapshot guest memory (port/host/replay.c).
u32 pon_heap_used_ranges(int contig, u32* out, u32 max_ranges) {
    Arena* a = contig ? &g_contig : &g_heap;
    pthread_mutex_lock(&g_lock);
    arena_init(a);
    u32 n = 0, prev = a->lo;
    for (size_t i = 0; i <= a->n; i++) {
        u32 start = i < a->n ? a->free[i].start : a->hi;
        if (start > prev) {
            if (n < max_ranges) {
                out[2 * n] = prev;
                out[2 * n + 1] = start;
            }
            n++;
        }
        if (i < a->n) prev = a->free[i].start + a->free[i].size;
    }
    pthread_mutex_unlock(&g_lock);
    return n;
}
