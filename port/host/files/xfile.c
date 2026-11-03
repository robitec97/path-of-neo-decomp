// xfile.c - XAPI file functions: CreateFileA, ReadFile, WriteFile,
// SetFilePointer, GetFileSize, SetEndOfFile, FindFirstFileA, GetDiskFreeSpaceExA.
//
// Behaviour follows the XDK 5849 XAPI the game linked (its code is in the XBE:
// CreateFileA 0x0017C92D, ReadFile 0x0017CAB8, SetFilePointer 0x0017CCFF,
// GetFileSize 0x0017CF26, SetEndOfFile 0x0017CC7B):
// - CreateFileA: dispositions 1-5 (5 needs GENERIC_WRITE, else
//   ERROR_INVALID_PARAMETER); an existing file with CREATE_NEW gives
//   ERROR_FILE_EXISTS; a directory without FILE_FLAG_BACKUP_SEMANTICS gives
//   ERROR_PATH_NOT_FOUND when the name ends in '\', else ERROR_ACCESS_DENIED;
//   success leaves ERROR_ALREADY_EXISTS (CREATE_ALWAYS / OPEN_ALWAYS on an
//   existing file) or 0 in GetLastError. The disc is read-only: write access or
//   a creating disposition there gives ERROR_ACCESS_DENIED (the GDFX driver's
//   STATUS_ACCESS_DENIED).
// - ReadFile: synchronous; at or past the end it succeeds with 0 bytes (the
//   game's read loops retry for ever on failure, so this matters).
// - SetFilePointer: methods 0 begin, 2 end, anything else current; a negative
//   result fails with ERROR_NEGATIVE_SEEK, a result >= 4 GB without a high
//   word with ERROR_INVALID_PARAMETER; a low word of 0xFFFFFFFF clears the error.
// - GetFileSize: a size of 0xFFFFFFFF clears the error.
//
// Several game threads do file I/O (the async loader XBFile_AsyncThread,
// NoisePilot3's disk manager); each open file has its own lock, and reads and
// writes of 64 KB or more give up the guest lock while the host does them.
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include "files.h"
#include "iso.h"
#include "threads.h"

#define BIG_IO (64u * 1024u)

static bool guest_range_ok(u32 a, u32 n) { return (u64)a + n <= 0x100000000ull; }

static bool wants_read(u32 access) { return access & (PON_GENERIC_READ | PON_GENERIC_ALL | PON_FILE_READ_DATA); }
static bool wants_write(u32 access) {
    return access & (PON_GENERIC_WRITE | PON_GENERIC_ALL | PON_FILE_WRITE_DATA | PON_FILE_APPEND_DATA);
}

static PonFile* file_new(const PonPath* p) {
    PonFile* f = calloc(1, sizeof *f);
    pthread_mutex_init(&f->lock, NULL);
    f->fd = -1;
    pon_path_format(p, f->path, sizeof f->path);
    return f;
}

// ---- opening ---------------------------------------------------------------------------
static PonFile* open_disc(const PonPath* p, u32 access, u32 disposition, u32 flags, u32* err) {
    char shown[PON_PATH_MAX + 8];
    pon_path_format(p, shown, sizeof shown);
    PonIsoEntry e;
    if (!pon_iso_find(p->rel, &e)) {
        PonPath parent;
        PonIsoEntry pe;
        pon_path_parent(p, &parent);
        bool parent_ok = pon_iso_find(parent.rel, &pe) && pe.dir;
        if (wants_write(access) || disposition == PON_CREATE_NEW || disposition == PON_CREATE_ALWAYS) {
            *err = PON_ERROR_ACCESS_DENIED;
            pon_files_log_once("deny", shown, "(write to the disc)");
        } else {
            *err = parent_ok ? PON_ERROR_FILE_NOT_FOUND : PON_ERROR_PATH_NOT_FOUND;
            pon_files_log_once("missing", shown, "");
        }
        return NULL;
    }
    if (wants_write(access) || (disposition != PON_OPEN_EXISTING && disposition != PON_OPEN_ALWAYS)) {
        *err = PON_ERROR_ACCESS_DENIED;
        pon_files_log_once("deny", shown, "(write to the disc)");
        return NULL;
    }
    if (e.dir && !(flags & PON_FILE_FLAG_BACKUP_SEMANTICS)) {
        *err = p->trailing_sep ? PON_ERROR_PATH_NOT_FOUND : PON_ERROR_ACCESS_DENIED;
        return NULL;
    }
    if (!e.dir && p->trailing_sep) {
        *err = PON_ERROR_INVALID_NAME;
        return NULL;
    }
    PonFile* f = file_new(p);
    f->disc = true;
    f->dir = e.dir;
    f->disc_off = e.offset;
    f->disc_size = e.dir ? 0 : e.size;
    f->can_read = wants_read(access);
    *err = disposition == PON_OPEN_ALWAYS ? PON_ERROR_ALREADY_EXISTS : PON_ERROR_SUCCESS;
    pon_files_log_once("open", shown, "(disc, %u bytes)", e.size);
    return f;
}

static PonFile* open_host(const PonPath* p, u32 access, u32 disposition, u32 flags, u32* err) {
    char shown[PON_PATH_MAX + 8], host[PON_PATH_MAX * 2];
    pon_path_format(p, shown, sizeof shown);
    int missing = pon_path_host(p, host, sizeof host);
    if (missing == -2) {
        *err = PON_ERROR_PATH_NOT_FOUND;
        return NULL;
    }
    if (missing >= 0 && missing < p->depth - 1) {   // a directory on the way is missing
        *err = PON_ERROR_PATH_NOT_FOUND;
        pon_files_log_once("missing", shown, "");
        return NULL;
    }
    bool exists = missing < 0;
    struct stat st;
    if (exists && stat(host, &st) != 0) exists = false;
    if (!exists && p->depth == 0) {
        *err = PON_ERROR_PATH_NOT_FOUND;
        return NULL;
    }
    if (exists && S_ISDIR(st.st_mode)) {
        if (!(flags & PON_FILE_FLAG_BACKUP_SEMANTICS)) {
            *err = p->trailing_sep ? PON_ERROR_PATH_NOT_FOUND : PON_ERROR_ACCESS_DENIED;
            return NULL;
        }
        if (disposition == PON_CREATE_NEW) {
            *err = PON_ERROR_FILE_EXISTS;
            return NULL;
        }
        PonFile* f = file_new(p);
        f->dir = true;
        *err = disposition == PON_OPEN_ALWAYS ? PON_ERROR_ALREADY_EXISTS : PON_ERROR_SUCCESS;
        return f;
    }
    if (!exists) {
        // The parent must be a directory (a file in the way is a bad path).
        char parent[PON_PATH_MAX * 2];
        snprintf(parent, sizeof parent, "%s", host);
        char* slash = strrchr(parent, '/');
        if (slash) *slash = 0;
        struct stat ps;
        if (stat(parent, &ps) != 0 || !S_ISDIR(ps.st_mode)) {
            *err = PON_ERROR_PATH_NOT_FOUND;
            return NULL;
        }
        if (disposition == PON_OPEN_EXISTING || disposition == PON_TRUNCATE_EXISTING) {
            *err = PON_ERROR_FILE_NOT_FOUND;
            pon_files_log_once("missing", shown, "");
            return NULL;
        }
    } else if (disposition == PON_CREATE_NEW) {
        *err = PON_ERROR_FILE_EXISTS;
        return NULL;
    }
    if (p->trailing_sep) {
        *err = PON_ERROR_INVALID_NAME;
        return NULL;
    }
    bool rd = wants_read(access), wr = wants_write(access);
    int oflags = wr ? (rd ? O_RDWR : O_WRONLY) : O_RDONLY;
    if (!exists) oflags |= O_CREAT | O_EXCL;
    if (exists && (disposition == PON_CREATE_ALWAYS || disposition == PON_TRUNCATE_EXISTING)) {
        // FILE_OVERWRITE(_IF) truncates even when only read access was asked for.
        if (!wr) oflags = O_RDWR;
        oflags |= O_TRUNC;
    }
    // A creating disposition without write access still creates the file.
    if (!exists && !wr) oflags = (oflags & ~O_ACCMODE) | O_RDWR;
    int fd = open(host, oflags | O_CLOEXEC, 0644);
    if (fd < 0) {
        *err = pon_errno_to_win32(errno);
        pon_log("files", "open %s (%s) failed: %s", shown, host, strerror(errno));
        return NULL;
    }
    PonFile* f = file_new(p);
    f->fd = fd;
    f->can_read = rd;
    f->can_write = wr;
    *err = exists && (disposition == PON_CREATE_ALWAYS || disposition == PON_OPEN_ALWAYS) ? PON_ERROR_ALREADY_EXISTS
                                                                                           : PON_ERROR_SUCCESS;
    pon_files_log_once(exists ? "open" : "create", shown, "(%s%s, %s)", rd ? "r" : "", wr ? "w" : "", host);
    return f;
}

PonFile* pon_file_open(const char* guest, u32 access, u32 disposition, u32 flags, u32* err) {
    if (disposition < PON_CREATE_NEW || disposition > PON_TRUNCATE_EXISTING ||
        (disposition == PON_TRUNCATE_EXISTING && !(access & PON_GENERIC_WRITE))) {
        *err = PON_ERROR_INVALID_PARAMETER;
        return NULL;
    }
    PonPath p;
    if (!pon_path_parse(guest, &p, err)) {
        pon_files_log_once("bad-path", guest ? guest : "(null)", "(error %u)", *err);
        return NULL;
    }
    if (pon_has_wildcards(p.rel)) {
        *err = PON_ERROR_INVALID_NAME;
        return NULL;
    }
    return pon_path_on_disc(&p) ? open_disc(&p, access, disposition, flags, err)
                                : open_host(&p, access, disposition, flags, err);
}

void pon_file_close(PonFile* f) {
    if (!f) return;
    if (f->fd >= 0) close(f->fd);
    pthread_mutex_destroy(&f->lock);
    free(f);
}

u64 pon_file_size(PonFile* f) {
    if (f->disc) return f->disc_size;
    if (f->fd < 0) return 0;
    struct stat st;
    return fstat(f->fd, &st) == 0 ? (u64)st.st_size : 0;
}

// ---- reading and writing ---------------------------------------------------------------------
bool pon_file_read(PonFile* f, u32 dst, u32 n, u32* done, u32* err) {
    *done = 0;
    if (!f->can_read) {
        *err = PON_ERROR_ACCESS_DENIED;
        return false;
    }
    if (f->dir) {
        *err = PON_ERROR_INVALID_FUNCTION;
        return false;
    }
    if (!guest_range_ok(dst, n)) {
        *err = PON_ERROR_NOACCESS;
        return false;
    }
    if (!n) return true;
    int depth = n >= BIG_IO ? pon_block_begin() : 0;
    pthread_mutex_lock(&f->lock);
    bool ok = true;
    if (f->disc) {
        u64 size = f->disc_size;
        u64 count = f->pos < size ? size - f->pos : 0;
        if (count > n) count = n;
        size_t got = count ? pon_iso_pread(gptr(dst), (size_t)count, f->disc_off + f->pos) : 0;
        if (got != count) {
            pon_log("files", "%s: short read from the disc image (%zu of %llu bytes at %llu)", f->path, got,
                    (unsigned long long)count, (unsigned long long)f->pos);
            *err = 23;   // ERROR_CRC (a bad sector)
            ok = false;
        }
        f->pos += got;
        *done = (u32)got;
    } else {
        u32 total = 0;
        while (total < n) {
            ssize_t r = pread(f->fd, gptr(dst + total), n - total, (off_t)(f->pos + total));
            if (r < 0) {
                if (errno == EINTR) continue;
                *err = pon_errno_to_win32(errno);
                ok = false;
                break;
            }
            if (r == 0) break;
            total += (u32)r;
        }
        f->pos += total;
        *done = total;
    }
    pthread_mutex_unlock(&f->lock);
    if (n >= BIG_IO) pon_block_end(depth);
    return ok;
}

bool pon_file_write(PonFile* f, u32 src, u32 n, u32* done, u32* err) {
    *done = 0;
    if (f->disc || f->dir || !f->can_write) {
        *err = PON_ERROR_ACCESS_DENIED;
        return false;
    }
    if (!guest_range_ok(src, n)) {
        *err = PON_ERROR_NOACCESS;
        return false;
    }
    if (!n) return true;
    int depth = n >= BIG_IO ? pon_block_begin() : 0;
    pthread_mutex_lock(&f->lock);
    bool ok = true;
    if (f->append) f->pos = pon_file_size(f);
    u32 total = 0;
    while (total < n) {
        ssize_t r = pwrite(f->fd, gptr(src + total), n - total, (off_t)(f->pos + total));
        if (r < 0) {
            if (errno == EINTR) continue;
            *err = pon_errno_to_win32(errno);
            ok = false;
            break;
        }
        total += (u32)r;
    }
    f->pos += total;
    *done = total;
    pthread_mutex_unlock(&f->lock);
    if (n >= BIG_IO) pon_block_end(depth);
    return ok;
}

// ---- XAPI ---------------------------------------------------------------------------------------
u32 w2c_pon_CreateFileA(struct w2c_pon* ctx, u32 name, u32 access, u32 share, u32 security, u32 disposition,
                        u32 flags, u32 templ) {
    (void)ctx;
    (void)share;
    (void)security;
    (void)templ;
    u32 err = 0;
    PonFile* f = pon_file_open(gstr(name), access, disposition, flags, &err);
    pon_set_last_error(err);
    if (!f) return PON_INVALID_HANDLE;
    return pon_handle_new(PON_H_FILE, f);
}

// OVERLAPPED: Internal (status) +0, InternalHigh (bytes) +4, Offset +8, OffsetHigh +0xC, hEvent +0x10.
static void overlapped_begin(PonFile* f, u32 ov, const char* what) {
    pon_log_once("files-overlapped", "files: %s with an OVERLAPPED (%s): done synchronously", what, f->path);
    pthread_mutex_lock(&f->lock);
    f->pos = (u64)rd32(ov + 8) | (u64)rd32(ov + 12) << 32;
    pthread_mutex_unlock(&f->lock);
}

static void overlapped_end(u32 ov, bool ok, u32 done) {
    wr32(ov, ok ? 0 : 0xC0000001u);
    wr32(ov + 4, done);
    u32 ev = rd32(ov + 16);
    if (ev) pon_log_once("files-overlapped-event", "files: OVERLAPPED event 0x%X not signalled", ev);
}

u32 w2c_pon_ReadFile(struct w2c_pon* ctx, u32 h, u32 buf, u32 n, u32 nread, u32 ov) {
    (void)ctx;
    if (nread) wr32(nread, 0);
    PonFile* f = pon_file_get(h);
    if (!f) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        return 0;
    }
    if (ov) overlapped_begin(f, ov, "ReadFile");
    u32 done = 0, err = 0;
    bool ok = pon_file_read(f, buf, n, &done, &err);
    if (nread) wr32(nread, done);
    if (ov) overlapped_end(ov, ok, done);
    if (!ok) {
        pon_set_last_error(err);
        return 0;
    }
    return 1;
}

u32 w2c_pon_WriteFile(struct w2c_pon* ctx, u32 h, u32 buf, u32 n, u32 nwritten, u32 ov) {
    (void)ctx;
    if (nwritten) wr32(nwritten, 0);
    PonFile* f = pon_file_get(h);
    if (!f) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        return 0;
    }
    if (ov) overlapped_begin(f, ov, "WriteFile");
    u32 done = 0, err = 0;
    bool ok = pon_file_write(f, buf, n, &done, &err);
    if (nwritten) wr32(nwritten, done);
    if (ov) overlapped_end(ov, ok, done);
    if (!ok) {
        pon_set_last_error(err);
        return 0;
    }
    return 1;
}

u32 w2c_pon_SetFilePointer(struct w2c_pon* ctx, u32 h, u32 dist, u32 high_ptr, u32 method) {
    (void)ctx;
    PonFile* f = pon_file_get(h);
    if (!f) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        if (high_ptr) wr32(high_ptr, 0xFFFFFFFFu);
        return 0xFFFFFFFFu;
    }
    s64 d = high_ptr ? (s64)((u64)rd32(high_ptr) << 32 | dist) : (s64)(s32)dist;
    pthread_mutex_lock(&f->lock);
    s64 base = method == 0 ? 0 : method == 2 ? (s64)pon_file_size(f) : (s64)f->pos;
    s64 np = base + d;
    u32 err = 0;
    if (np < 0) err = PON_ERROR_NEGATIVE_SEEK;
    else if (!high_ptr && (np >> 32) & 0x7FFFFFFF) err = PON_ERROR_INVALID_PARAMETER;
    else f->pos = (u64)np;
    if (!err) f->eof = false;
    pthread_mutex_unlock(&f->lock);
    if (err) {
        pon_set_last_error(err);
        return 0xFFFFFFFFu;
    }
    if (high_ptr) wr32(high_ptr, (u32)((u64)np >> 32));
    if ((u32)np == 0xFFFFFFFFu) pon_set_last_error(0);
    return (u32)np;
}

u32 w2c_pon_GetFileSize(struct w2c_pon* ctx, u32 h, u32 high_ptr) {
    (void)ctx;
    PonFile* f = pon_file_get(h);
    if (!f) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        return 0xFFFFFFFFu;
    }
    u64 size = pon_file_size(f);
    if (high_ptr) wr32(high_ptr, (u32)(size >> 32));
    if ((u32)size == 0xFFFFFFFFu) pon_set_last_error(0);
    return (u32)size;
}

u32 w2c_pon_SetEndOfFile(struct w2c_pon* ctx, u32 h) {
    (void)ctx;
    PonFile* f = pon_file_get(h);
    if (!f) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        return 0;
    }
    if (f->disc || f->dir || !f->can_write) {
        pon_set_last_error(PON_ERROR_ACCESS_DENIED);
        return 0;
    }
    pthread_mutex_lock(&f->lock);
    int r = ftruncate(f->fd, (off_t)f->pos);
    int e = errno;
    pthread_mutex_unlock(&f->lock);
    if (r != 0) {
        pon_set_last_error(pon_errno_to_win32(e));
        return 0;
    }
    return 1;
}

// ---- FindFirstFileA ------------------------------------------------------------------------------
// The matches are collected when the search starts; the handle is a PON_H_FIND
// (CloseHandle closes it, as the game does in FileExists_SanityCheck).
typedef struct {
    char name[260];
    u32 attr;
    u64 size;
    u64 ctime, atime, mtime;   // FILETIME: 100 ns since 1601
} FindEntry;

#define FIND_MAGIC 0x46494E44u   // "FIND"
typedef struct {
    u32 magic;
    u32 count, next;
    FindEntry* e;
} FindState;

static u64 filetime(struct timespec ts) {
    return ((u64)ts.tv_sec + 11644473600ull) * 10000000ull + (u64)ts.tv_nsec / 100u;
}

typedef struct {
    const char* pattern;
    FindEntry* e;
    u32 n, cap;
} Collect;

static void collect_add(Collect* c, const char* name, u32 attr, u64 size, u64 ct, u64 at, u64 mt) {
    if (!pon_wildcard_match(c->pattern, name)) return;
    if (c->n == c->cap) c->e = realloc(c->e, (c->cap = c->cap ? c->cap * 2 : 16) * sizeof *c->e);
    FindEntry* e = &c->e[c->n++];
    memset(e, 0, sizeof *e);
    snprintf(e->name, sizeof e->name, "%s", name);
    e->attr = attr;
    e->size = size;
    e->ctime = ct;
    e->atime = at;
    e->mtime = mt;
}

static void collect_iso(const char* name, const PonIsoEntry* e, void* user) {
    u32 attr = e->attr & 0x37;   // read-only, hidden, system, directory, archive
    if (!attr) attr = PON_FILE_ATTRIBUTE_NORMAL;
    collect_add(user, name, attr, e->dir ? 0 : e->size, 0, 0, 0);
}

static void fill_find_data(u32 data, const FindEntry* e) {
    u8* d = gptr(data);
    memset(d, 0, 0x140);
    wr32(data + 0x00, e->attr);
    memcpy(d + 0x04, &e->ctime, 8);
    memcpy(d + 0x0C, &e->atime, 8);
    memcpy(d + 0x14, &e->mtime, 8);
    wr32(data + 0x1C, (u32)(e->size >> 32));
    wr32(data + 0x20, (u32)e->size);
    snprintf((char*)d + 0x2C, 260, "%s", e->name);
}

// Lists the directory `dir` (a parsed path) into `c`; false (and *err) if it is not a directory.
static bool list_dir(const PonPath* dir, Collect* c, u32* err) {
    if (pon_path_on_disc(dir)) {
        PonIsoEntry de;
        if (!pon_iso_find(dir->rel, &de) || !de.dir) {
            *err = PON_ERROR_PATH_NOT_FOUND;
            return false;
        }
        // Copy the entries first: pon_iso_list's callback runs outside the image's lock.
        pon_iso_list(dir->rel, collect_iso, c);
        return true;
    }
    char host[PON_PATH_MAX * 2];
    int missing = pon_path_host(dir, host, sizeof host);
    DIR* d = missing == -1 ? opendir(host) : NULL;
    if (!d) {
        *err = PON_ERROR_PATH_NOT_FOUND;
        return false;
    }
    struct dirent* de;
    while ((de = readdir(d))) {
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..") || !strcmp(de->d_name, ".DS_Store")) continue;
        char full[PON_PATH_MAX * 2 + 260];
        snprintf(full, sizeof full, "%s/%s", host, de->d_name);
        struct stat st;
        if (stat(full, &st) != 0) continue;
        bool isdir = S_ISDIR(st.st_mode);
        collect_add(c, de->d_name, isdir ? PON_FILE_ATTRIBUTE_DIRECTORY : PON_FILE_ATTRIBUTE_NORMAL,
                    isdir ? 0 : (u64)st.st_size, filetime(PON_ST_BIRTHTIME(st)), filetime(PON_ST_ATIME(st)),
                    filetime(PON_ST_MTIME(st)));
    }
    closedir(d);
    return true;
}

u32 w2c_pon_FindFirstFileA(struct w2c_pon* ctx, u32 name, u32 data) {
    (void)ctx;
    PonPath p;
    u32 err = 0;
    if (!pon_path_parse(gstr(name), &p, &err)) {
        pon_set_last_error(err);
        return PON_INVALID_HANDLE;
    }
    char shown[PON_PATH_MAX + 8];
    pon_path_format(&p, shown, sizeof shown);
    if (p.trailing_sep || p.depth == 0) {   // "dir\" or a drive root: nothing to match
        pon_set_last_error(PON_ERROR_FILE_NOT_FOUND);
        return PON_INVALID_HANDLE;
    }
    PonPath dir;
    pon_path_parent(&p, &dir);
    const char* slash = strrchr(p.rel, '\\');
    Collect c = {.pattern = slash ? slash + 1 : p.rel};
    if (!list_dir(&dir, &c, &err)) {
        pon_set_last_error(err);
        return PON_INVALID_HANDLE;
    }
    if (!c.n) {
        free(c.e);
        pon_files_log_once("find-none", shown, "");
        pon_set_last_error(PON_ERROR_FILE_NOT_FOUND);
        return PON_INVALID_HANDLE;
    }
    pon_files_log_once("find", shown, "(%u matches)", c.n);
    FindState* s = calloc(1, sizeof *s);
    s->magic = FIND_MAGIC;
    s->e = c.e;
    s->count = c.n;
    s->next = 1;
    fill_find_data(data, &c.e[0]);
    pon_set_last_error(0);
    return pon_handle_new(PON_H_FIND, s);
}

// ---- GetDiskFreeSpaceExA -----------------------------------------------------------------------------
// The disc: no free space, its files' size in all. Host drives: the Mac's free
// space, capped at 4 GB (the Xbox's data partition was smaller), so that the
// game's block counts stay small numbers.
#define FREE_CAP 0x100000000ull

u32 w2c_pon_GetDiskFreeSpaceExA(struct w2c_pon* ctx, u32 root, u32 free_caller, u32 total, u32 free_total) {
    (void)ctx;
    PonPath p;
    u32 err = 0;
    if (!pon_path_parse(gstr(root), &p, &err)) {
        pon_set_last_error(err);
        return 0;
    }
    u64 avail = 0, all = 0;
    if (pon_path_on_disc(&p)) {
        all = 0x1E0000000ull;   // a dual-layer game partition
    } else {
        char host[PON_PATH_MAX * 2];
        struct statvfs vs;
        if (!pon_drive_root(p.drive, host, sizeof host) || statvfs(host, &vs) != 0) {
            pon_set_last_error(PON_ERROR_PATH_NOT_FOUND);
            return 0;
        }
        avail = (u64)vs.f_bavail * vs.f_frsize;
        all = (u64)vs.f_blocks * vs.f_frsize;
        if (avail > FREE_CAP) avail = FREE_CAP;
        if (all > FREE_CAP) all = FREE_CAP;
    }
    if (free_caller) memcpy(gptr(free_caller), &avail, 8);
    if (total) memcpy(gptr(total), &all, 8);
    if (free_total) memcpy(gptr(free_total), &avail, 8);
    pon_log_once("files-diskfree", "files: GetDiskFreeSpaceExA(%s): %llu bytes free of %llu", gstr(root),
                 (unsigned long long)avail, (unsigned long long)all);
    return 1;
}

// ---- CloseHandle -------------------------------------------------------------------------------------
static void close_file(u32 h, void* obj) {
    (void)h;
    pon_file_close(obj);
}

static void close_find(u32 h, void* obj) {
    (void)h;
    FindState* s = obj;
    if (s && s->magic == FIND_MAGIC) {
        s->magic = 0;
        free(s->e);
        free(s);
    } else if (s) {
        pon_savefind_free(obj);   // a save-game search (savegame.c)
    }
}

__attribute__((constructor)) static void files_init(void) {
    pon_handle_set_closer(PON_H_FILE, close_file);
    pon_handle_set_closer(PON_H_FIND, close_find);
}
