// soak.c - resource statistics for long play sessions (PON_SOAK_STATS=SECONDS).
//
// Every SECONDS (after a presented frame, guest lock held) one `soak` log line with what
// could grow over hours of play (docs/findings/port_soak.md):
//   frames      frames, fps and frame times over the interval (avg, max, count over 50 ms)
//   heap        the guest heap's pages in use (slabs included) and its live blocks, found by
//               their header magic (port/host/memory.c), small / large; contiguous memory too
//   np3         NoisePilot3's own heap (CHeap::s_heap 0x0030ACF4: bytes used, live allocations)
//   gl          textures (count, MB), render targets (count, MB), FBOs, shader programs
//   ds          DirectSound buffers alive / playing
//   handles     guest handles by type (files, events, threads, searches)
//   host        footprint and RSS (MB), host malloc in use (MB), host threads, open fds
// PON_SOAK_STATS_DETAIL=1 adds a line with the live small blocks per size class, and a census
// of NoisePilot3's heap: its allocations grouped by (size, first word: a vtable for objects),
// the groups that grew since the last line first.
// Off (no cost) unless PON_SOAK_STATS is set.
#include <stdlib.h>
#ifndef _WIN32
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <mach/mach.h>
#include <malloc/malloc.h>
#endif

#include "dsound/dsound_internal.h"
#include "runtime.h"
#include "threads.h"

void pon_soak_frame(void);

// port/host/memory.c (not in runtime.h)
u32 pon_heap_used_ranges(int contig, u32* out, u32 max_ranges);
// port/host/d3d (renderer lock taken inside)
void d3d_soak_totals(u32* textures, u64* tex_bytes, u32* targets, u64* target_bytes, u32* fbos, u32* programs);

#define HEAP_MAGIC 0x484E4F50u   // memory.c: "PONH"
#define LARGE_CLASS 0xFFFFFFFFu
#define NCLASS 48

static double g_interval;   // seconds; 0 = off
static bool g_detail;
static u64 g_next_us, g_last_us, g_t0_us;
static struct {
    u64 frames, sum_us, max_us, over50;
} g_ft;
static u64 g_frames_total;

typedef struct {
    u64 blocks, bytes;
    u64 small_blocks, small_bytes, large_blocks, large_bytes;
    u64 per_class[NCLASS];
    u64 used_pages;   // bytes in the arena's used ranges
} HeapScan;

// Walks the used page ranges of the guest heap (contig = 0) or contiguous memory and counts
// the block headers (16-byte aligned magic with a sane class and start). Pages the host never
// made resident are skipped (reading them would add them to the footprint).
static void heap_scan(int contig, HeapScan* s) {
    memset(s, 0, sizeof *s);
    static u32* ranges;
    static u32 cap;
    u32 n = pon_heap_used_ranges(contig, ranges, cap);
    if (n > cap) {
        cap = n + 1024;
        ranges = realloc(ranges, (size_t)cap * 2 * sizeof(u32));
        n = pon_heap_used_ranges(contig, ranges, cap);
        if (n > cap) n = cap;
    }
    const size_t page = 16384;   // the host page (arm64 macOS); 4 KB elsewhere is a multiple of it
    static char* vec;
    static size_t vec_cap;
    for (u32 i = 0; i < n; i++) {
        u32 a = ranges[2 * i], e = ranges[2 * i + 1];
        s->used_pages += e - a;
        uintptr_t lo = (uintptr_t)gptr(a) & ~(uintptr_t)(page - 1);
        uintptr_t hi = ((uintptr_t)gptr(e) + page - 1) & ~(uintptr_t)(page - 1);
        size_t np = (hi - lo) / page;
        if (np > vec_cap) {
            vec_cap = np + 256;
            vec = realloc(vec, vec_cap);
        }
#ifndef _WIN32
        if (mincore((void*)lo, hi - lo, (void*)vec) != 0) memset(vec, 1, np);
#else
        memset(vec, 1, np);
#endif
        for (u32 h = a; h + 16 <= e; h += 16) {
            uintptr_t hp = (uintptr_t)gptr(h);
            if (!vec[(hp - lo) / page]) {   // not resident: skip to the next host page
                uintptr_t next = (hp & ~(uintptr_t)(page - 1)) + page;
                h = (u32)(h + (next - hp)) - 16;
                continue;
            }
            if (rd32(h) != HEAP_MAGIC) continue;
            u32 size = rd32(h + 4), block = rd32(h + 8), c = rd32(h + 12);
            if (block > h || h - block > 0x10000) continue;
            if (c == LARGE_CLASS) {
                s->large_blocks++;
                s->large_bytes += size;
            } else if (c < NCLASS) {
                s->small_blocks++;
                s->small_bytes += size;
                s->per_class[c]++;
            } else {
                continue;
            }
            s->blocks++;
            s->bytes += size;
        }
    }
}

static int count_fds(void) {
#ifndef _WIN32
    int n = 0;
    for (int fd = 0; fd < 4096; fd++)
        if (fcntl(fd, F_GETFD) != -1) n++;
    return n;
#else
    return -1;
#endif
}

static void host_stats(double* footprint_mb, double* rss_mb, double* malloc_mb, int* threads) {
    *footprint_mb = *rss_mb = *malloc_mb = -1;
    *threads = -1;
#ifdef __APPLE__
    task_vm_info_data_t vi;
    mach_msg_type_number_t cnt = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&vi, &cnt) == KERN_SUCCESS) {
        *footprint_mb = vi.phys_footprint / 1048576.0;
        *rss_mb = vi.resident_size / 1048576.0;
    }
    malloc_statistics_t ms;
    malloc_zone_statistics(NULL, &ms);
    *malloc_mb = ms.size_in_use / 1048576.0;
    thread_act_array_t th;
    mach_msg_type_number_t nth;
    if (task_threads(mach_task_self(), &th, &nth) == KERN_SUCCESS) {
        *threads = (int)nth;
        for (mach_msg_type_number_t i = 0; i < nth; i++) mach_port_deallocate(mach_task_self(), th[i]);
        vm_deallocate(mach_task_self(), (vm_address_t)th, nth * sizeof(thread_act_t));
    }
#elif defined(__linux__)
    FILE* f = fopen("/proc/self/statm", "r");
    if (f) {
        unsigned long size, res;
        if (fscanf(f, "%lu %lu", &size, &res) == 2) *rss_mb = res * (double)sysconf(_SC_PAGESIZE) / 1048576.0;
        fclose(f);
    }
#endif
}

// ---- NoisePilot3's heap (CHeap, src/NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.h) ----------
// The holes are the used links of the CTrain at +0x28 (CChain: +0x10 head; link +4 next,
// +0xC {start, size}); every other block of [pool +0x10, last +0x14] is an allocation whose
// first word is its total size, the payload m_align (+0x0C) bytes after it.
typedef struct {
    u32 size, word;
    u32 count, last;
} NpGroup;
#define NP_GROUPS 512
static NpGroup g_np[NP_GROUPS];
static int g_np_n;

static int cmp_u64(const void* a, const void* b) {
    u64 x = *(const u64*)a, y = *(const u64*)b;
    return x < y ? -1 : x > y;
}

static void np3_census(u32 heap) {
    u32 align = rd32(heap + 0x0C), pool = rd32(heap + 0x10), last = rd32(heap + 0x14);
    u32 holes = rd32(heap + 0x28), max = rd32(heap + 0x20);
    if (!pool || !holes || last <= pool || align < 4 || align > 4096 || max > 1000000) return;
    static u64* hv;
    static u32 hcap;
    if (max + 1 > hcap) {
        hcap = max + 1;
        hv = realloc(hv, hcap * sizeof(u64));
    }
    u32 n = 0;
    for (u32 l = rd32(holes + 0x10); l && n < hcap; l = rd32(l + 4))
        hv[n++] = (u64)rd32(l + 0xC) << 32 | rd32(l + 0x10);
    qsort(hv, n, sizeof(u64), cmp_u64);
    for (int g = 0; g < g_np_n; g++) g_np[g].count = 0;
    u32 at = pool, h = 0, blocks = 0, bad = 0;
    while (at <= last) {
        while (h < n && (u32)(hv[h] >> 32) < at) h++;
        if (h < n && (u32)(hv[h] >> 32) == at) {
            at += (u32)hv[h];
            h++;
            continue;
        }
        u32 total = rd32(at);
        if (total < align || total > last - at + 1 || total % align) {
            bad++;
            break;
        }
        u32 word = rd32(at + align);
        if (word < 0x00010000u || word >= 0x004B0000u) word = 1;   // not in the XBE: data, not a vtable
        int g = 0;
        while (g < g_np_n && !(g_np[g].size == total && g_np[g].word == word)) g++;
        if (g == g_np_n && g_np_n < NP_GROUPS) g_np[g_np_n++] = (NpGroup){total, word, 0, 0};
        if (g < g_np_n) g_np[g].count++;
        blocks++;
        at += total;
    }
    // the groups that grew most since the last census, then the largest
    int order[NP_GROUPS];
    for (int g = 0; g < g_np_n; g++) order[g] = g;
    for (int i = 0; i < g_np_n; i++)
        for (int j = i + 1; j < g_np_n; j++) {
            NpGroup *a = &g_np[order[i]], *b = &g_np[order[j]];
            long da = (long)a->count - (long)a->last, db = (long)b->count - (long)b->last;
            if (db > da || (db == da && (u64)b->count * b->size > (u64)a->count * a->size)) {
                int t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    char buf[1024];
    size_t o = 0;
    for (int i = 0; i < g_np_n && i < 14 && o < sizeof buf - 64; i++) {
        NpGroup* a = &g_np[order[i]];
        o += (size_t)snprintf(buf + o, sizeof buf - o, " %ux%u@%08X(%+d)", a->count, a->size, a->word,
                              (int)a->count - (int)a->last);
    }
    pon_log("soak", "np3 census: %u blocks, %u holes%s; count x size @ first word (change):%s", blocks, n,
            bad ? " (walk stopped at a bad header)" : "", buf);
    for (int g = 0; g < g_np_n; g++) g_np[g].last = g_np[g].count;
}

void pon_soak_frame(void) {
    static bool inited;
    if (!inited) {
        inited = true;
        const char* v = getenv("PON_SOAK_STATS");
        g_interval = v ? atof(v) : 0;
        const char* d = getenv("PON_SOAK_STATS_DETAIL");
        g_detail = d && *d && strcmp(d, "0") != 0;
        if (g_interval > 0) {
            g_t0_us = pon_ticks_us();
            g_next_us = g_t0_us;   // a first line at once
            pon_log("soak", "resource statistics every %.0f s (PON_SOAK_STATS)", g_interval);
        }
    }
    if (g_interval <= 0) return;
    u64 now = pon_ticks_us();
    g_frames_total++;
    if (g_last_us) {
        u64 dt = now - g_last_us;
        g_ft.frames++;
        g_ft.sum_us += dt;
        if (dt > g_ft.max_us) g_ft.max_us = dt;
        if (dt > 50000) g_ft.over50++;
    }
    g_last_us = now;
    if (now < g_next_us) return;
    g_next_us = now + (u64)(g_interval * 1e6);

    HeapScan heap, contig;
    heap_scan(0, &heap);
    heap_scan(1, &contig);
    u32 used, free_bytes;
    pon_heap_stats(&used, &free_bytes);

    u32 np3 = rd32(0x0030ACF4), np3_used = 0, np3_count = 0, np3_cap = 0;
    if (np3 >= PON_HEAP_LO) {
        np3_cap = rd32(np3 + 0x18);
        np3_used = rd32(np3 + 0x1C);
        np3_count = rd32(np3 + 0x24);
    }

    u32 ntex = 0, nrt = 0, nfbo = 0, nprog = 0;
    u64 tex_bytes = 0, rt_bytes = 0;
    d3d_soak_totals(&ntex, &tex_bytes, &nrt, &rt_bytes, &nfbo, &nprog);

    int ds_used = 0, ds_playing = 0;
    pthread_mutex_lock(&g_ds.lock);
    for (int i = 0; i < DS_MAX_BUFFERS; i++) {
        ds_used += g_ds.buffers[i].used;
        ds_playing += g_ds.buffers[i].used && g_ds.buffers[i].playing;
    }
    pthread_mutex_unlock(&g_ds.lock);

    int hn[8] = {0};
    for (u32 i = 1; i < 4096; i++) {
        int t = pon_handle_type(0x1000 + 4 * i);
        if (t > 0 && t < 8) hn[t]++;
    }

    double fp, rss, mal;
    int threads;
    host_stats(&fp, &rss, &mal, &threads);
    int fds = count_fds();

    double secs = (now - g_t0_us) / 1e6;
    double avg = g_ft.frames ? g_ft.sum_us / 1000.0 / g_ft.frames : 0;
    double fps = g_ft.sum_us ? g_ft.frames * 1e6 / g_ft.sum_us : 0;
    pon_log("soak",
            "t %.0f frame %llu | fps %.1f avg %.1f max %.1f ms over50 %llu | heap pages %.1f MB live %llu blocks "
            "%.1f MB (small %llu %.1f MB, large %llu %.1f MB) | contig pages %.1f MB live %llu %.1f MB | np3 %u/%u "
            "bytes %u allocs | gl tex %u %.1f MB rt %u %.1f MB fbo %u prog %u | ds %d buffers %d playing | handles "
            "file %d event %d thread %d find %d other %d | host footprint %.1f rss %.1f malloc %.1f MB threads %d "
            "fds %d",
            secs, (unsigned long long)g_frames_total, fps, avg, g_ft.max_us / 1000.0,
            (unsigned long long)g_ft.over50, used / 1048576.0, (unsigned long long)heap.blocks,
            heap.bytes / 1048576.0, (unsigned long long)heap.small_blocks, heap.small_bytes / 1048576.0,
            (unsigned long long)heap.large_blocks, heap.large_bytes / 1048576.0, contig.used_pages / 1048576.0,
            (unsigned long long)contig.blocks, contig.bytes / 1048576.0, np3_used, np3_cap, np3_count, ntex,
            tex_bytes / 1048576.0, nrt, rt_bytes / 1048576.0, nfbo, nprog, ds_used, ds_playing, hn[PON_H_FILE],
            hn[PON_H_EVENT], hn[PON_H_THREAD], hn[PON_H_FIND], hn[PON_H_OTHER], fp, rss, mal, threads, fds);
    if (g_detail) {
        char buf[1024];
        size_t o = 0;
        for (int c = 0; c < NCLASS && o < sizeof buf - 16; c++)
            o += (size_t)snprintf(buf + o, sizeof buf - o, " %llu", (unsigned long long)heap.per_class[c]);
        pon_log("soak", "small blocks per class:%s", buf);
        if (np3 >= PON_HEAP_LO) np3_census(np3);
    }
    memset(&g_ft, 0, sizeof g_ft);
    g_last_us = pon_ticks_us();   // the scan's own time is not a frame time
}
