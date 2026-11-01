// iso.c - read-only XDVDFS (the Xbox disc file system) straight from the
// owner's disc image: a plain XISO or a redump-style full image.
// Mirrors tools/xdvdfs.py.
#include <ctype.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

#include "iso.h"
#include "runtime.h"

#define SECTOR 2048u
#define ATTR_DIRECTORY 0x10
static const char MAGIC[] = "MICROSOFT*XBOX*MEDIA";
static const u64 PARTITION_OFFSETS[] = {0x0, 0x18300000, 0xFD90000, 0x2080000};

static int g_fd = -1;
static u64 g_base;
static PonIsoEntry g_root;

typedef struct {
    u32 sector;
    u32 count;
    PonIsoEntry* entries;
    char** names;
} Dir;
static Dir** g_dirs;   // pointers: a Dir stays put when the array grows (pon_iso_list)
static size_t g_ndirs, g_capdirs;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

size_t pon_iso_pread(void* buf, size_t n, u64 off) {
    size_t done = 0;
    while (done < n) {
        ssize_t r = pread(g_fd, (u8*)buf + done, n - done, (off_t)(off + done));
        if (r <= 0) break;
        done += (size_t)r;
    }
    return done;
}

bool pon_iso_open(const char* path) {
    g_fd = open(path, O_RDONLY);
    if (g_fd < 0) return false;
    u8 head[SECTOR];
    for (size_t i = 0; i < sizeof PARTITION_OFFSETS / sizeof *PARTITION_OFFSETS; i++) {
        u64 base = PARTITION_OFFSETS[i];
        if (pon_iso_pread(head, SECTOR, base + 32 * SECTOR) != SECTOR) continue;
        if (memcmp(head, MAGIC, 20) || memcmp(head + SECTOR - 20, MAGIC, 20)) continue;
        g_base = base;
        u32 root_sector, root_size;
        memcpy(&root_sector, head + 20, 4);
        memcpy(&root_size, head + 24, 4);
        g_root = (PonIsoEntry){.offset = base + (u64)root_sector * SECTOR, .size = root_size, .dir = true,
                               .sector = root_sector};
        pon_log("iso", "%s: XDVDFS partition at 0x%llX, root sector %u", path, (unsigned long long)base, root_sector);
        return true;
    }
    close(g_fd);
    g_fd = -1;
    return false;
}

// Every entry of a directory table (a binary tree of 4-byte aligned records).
static Dir* load_dir(const PonIsoEntry* d) {
    for (size_t i = 0; i < g_ndirs; i++)
        if (g_dirs[i]->sector == d->sector) return g_dirs[i];
    if (g_ndirs == g_capdirs) g_dirs = realloc(g_dirs, (g_capdirs = g_capdirs ? g_capdirs * 2 : 64) * sizeof *g_dirs);
    Dir* out = calloc(1, sizeof *out);
    g_dirs[g_ndirs++] = out;
    out->sector = d->sector;
    if (!d->size) return out;
    u8* table = malloc(d->size);
    pon_iso_pread(table, d->size, d->offset);
    u32 cap = 64;
    out->entries = malloc(cap * sizeof *out->entries);
    out->names = malloc(cap * sizeof *out->names);
    u32* stack = malloc(sizeof(u32) * (d->size / 4 + 1));
    u8* seen = calloc(d->size / 4 + 1, 1);
    u32 sp = 0;
    stack[sp++] = 0;
    while (sp) {
        u32 off = stack[--sp];
        if (off + 14 > d->size || seen[off / 4]) continue;
        seen[off / 4] = 1;
        u16 left, right;
        u32 start, length;
        memcpy(&left, table + off, 2);
        memcpy(&right, table + off + 2, 2);
        if (left == 0xFFFF && right == 0xFFFF) continue;
        memcpy(&start, table + off + 4, 4);
        memcpy(&length, table + off + 8, 4);
        u8 attr = table[off + 12], name_len = table[off + 13];
        if (off + 14 + name_len > d->size) continue;
        if (out->count == cap) {
            cap *= 2;
            out->entries = realloc(out->entries, cap * sizeof *out->entries);
            out->names = realloc(out->names, cap * sizeof *out->names);
        }
        char* name = malloc(name_len + 1u);
        memcpy(name, table + off + 14, name_len);
        name[name_len] = 0;
        out->names[out->count] = name;
        out->entries[out->count] = (PonIsoEntry){.offset = g_base + (u64)start * SECTOR, .size = length,
                                                 .dir = (attr & ATTR_DIRECTORY) != 0, .sector = start, .attr = attr};
        out->count++;
        if (left) stack[sp++] = left * 4u;
        if (right) stack[sp++] = right * 4u;
    }
    free(stack);
    free(seen);
    free(table);
    return out;
}

static bool name_eq(const char* a, const char* b, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (toupper((u8)a[i]) != toupper((u8)b[i])) return false;
    return a[n] == 0;
}

bool pon_iso_find(const char* path, PonIsoEntry* out) {
    if (g_fd < 0) return false;
    pthread_mutex_lock(&g_lock);
    PonIsoEntry cur = g_root;
    const char* p = path;
    bool ok = true;
    while (*p) {
        while (*p == '\\' || *p == '/') p++;
        if (!*p) break;
        const char* end = p;
        while (*end && *end != '\\' && *end != '/') end++;
        size_t n = (size_t)(end - p);
        if (n == 1 && p[0] == '.') {
            p = end;
            continue;
        }
        if (!cur.dir) {
            ok = false;
            break;
        }
        Dir* d = load_dir(&cur);
        bool found = false;
        for (u32 i = 0; i < d->count; i++)
            if (name_eq(d->names[i], p, n) && strlen(d->names[i]) == n) {
                cur = d->entries[i];
                found = true;
                break;
            }
        if (!found) {
            ok = false;
            break;
        }
        p = end;
    }
    pthread_mutex_unlock(&g_lock);
    if (ok && out) *out = cur;
    return ok;
}

bool pon_iso_list(const char* dirpath, pon_iso_dir_cb cb, void* user) {
    PonIsoEntry d;
    if (!pon_iso_find(dirpath, &d) || !d.dir) return false;
    pthread_mutex_lock(&g_lock);
    Dir* dir = load_dir(&d);
    pthread_mutex_unlock(&g_lock);
    for (u32 i = 0; i < dir->count; i++) cb(dir->names[i], &dir->entries[i], user);
    return true;
}

void* pon_iso_read_file(const char* path, u32* size) {
    PonIsoEntry e;
    if (!pon_iso_find(path, &e) || e.dir) return NULL;
    void* buf = malloc(e.size ? e.size : 1);
    if (pon_iso_pread(buf, e.size, e.offset) != e.size) {
        free(buf);
        return NULL;
    }
    if (size) *size = e.size;
    return buf;
}
