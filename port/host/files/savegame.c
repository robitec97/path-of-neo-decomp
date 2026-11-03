// savegame.c - XAPI save games and content signatures.
//
// The game keeps its settings and four game slots as XAPI save games on U:\
// (SF_MemoryCard_Xbox.cpp): XCreateSaveGame gives the save's directory, the
// game writes one file there that starts with a 20-byte signature of the data
// (XCalculateSignature*), and on load recomputes the signature and compares.
//
// Layout and errors follow the XDK 5849 XAPI in the XBE:
// - the directory name (0x0017CF9A) is 12 upper-case hex digits of
//   h = (h * 0x10000 + c) mod (2^48 - 59) over the name's UTF-16 characters,
//   so the folders match an Xbox hard disk's UDATA\4947007C;
// - SaveMeta.xbx (0x0017D3D4) is UTF-16LE: BOM, "Name=<name>\r\n" and, with
//   flag 1, "NoCopy=1\r\n";
// - XCreateSaveGame (0x0017D3D4): OPEN_EXISTING checks SaveMeta's name
//   (ERROR_PATH_NOT_FOUND without the directory, 0x491 ERROR_NO_MATCH for
//   another name); other dispositions create the directory and SaveMeta, or
//   accept an existing one with the same name (ERROR_CANNOT_MAKE otherwise;
//   CREATE_NEW gives ERROR_ALREADY_EXISTS); the path written is
//   "<root><dir>\";
// - XFindFirstSaveGame (0x0017D707) / XFindNextSaveGame (0x0017D811): the
//   root's directories with a SaveMeta name; none left: ERROR_NO_MORE_FILES.
//   The find data (XGAME_FIND_DATA, 0x344 bytes) is the directory's
//   WIN32_FIND_DATA, szSaveGameDirectory (+0x140, "<root><dir>\") and
//   szSaveGameName (+0x244, 128 WCHARs).
//
// Signatures: the Xbox computes HMAC-SHA1 of SHA1(data) with a key derived
// from the title's signature key and a key in the console's kernel
// (XboxCERTKey), which the port does not have. The port uses HMAC-SHA1 of
// SHA1(data) keyed with the certificate's title signature key itself: the game
// only compares signatures it made itself, so saves round-trip; saves copied
// from a real Xbox fail the check (the game then reports them as damaged).
#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "files.h"
#include "threads.h"

#define META_NAME "SaveMeta.xbx"
#define MAX_GAMENAME 128

// ---- names ---------------------------------------------------------------------------------
static u32 wlen(u32 w) {
    u32 n = 0;
    while (rd16(w + 2 * n)) n++;
    return n;
}

static void save_dir_name(u32 wname, char out[13]) {
    u64 h = 0;
    for (u32 a = wname;; a += 2) {
        u16 c = rd16(a);
        if (!c) break;
        h = (h * 0x10000u + c) % 0xFFFFFFFFFFC5ull;
    }
    for (int k = 0; k < 12; k++) {
        u32 d = (u32)(h >> (4 * k)) & 0xF;
        out[11 - k] = (char)(d <= 9 ? '0' + d : 'A' + d - 10);
    }
    out[12] = 0;
}

// The guest name as UTF-8, for logs.
static void name_utf8(u32 wname, char* out, size_t n) {
    size_t o = 0;
    for (u32 a = wname; o + 4 < n; a += 2) {
        u16 c = rd16(a);
        if (!c) break;
        if (c < 0x80) out[o++] = (char)c;
        else if (c < 0x800) out[o++] = (char)(0xC0 | c >> 6), out[o++] = (char)(0x80 | (c & 0x3F));
        else out[o++] = (char)(0xE0 | c >> 12), out[o++] = (char)(0x80 | ((c >> 6) & 0x3F)),
             out[o++] = (char)(0x80 | (c & 0x3F));
    }
    out[o] = 0;
}

// ---- SaveMeta.xbx -------------------------------------------------------------------------------
// The value of "Name=" (UTF-16, at most MAX_GAMENAME - 1 characters); false if absent.
static bool meta_read_name(const char* hostdir, u16* name, u32* len) {
    char path[PON_PATH_MAX * 2];
    snprintf(path, sizeof path, "%s/%s", hostdir, META_NAME);
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    u16 text[1024];
    size_t n = fread(text, 2, sizeof text / 2 - 1, f);
    fclose(f);
    text[n] = 0;
    size_t i = n && text[0] == 0xFEFF ? 1 : 0;
    while (i < n) {
        size_t e = i;
        while (e < n && text[e] != '\r' && text[e] != '\n') e++;
        if (e - i >= 5 && text[i] == 'N' && text[i + 1] == 'a' && text[i + 2] == 'm' && text[i + 3] == 'e' &&
            text[i + 4] == '=') {
            u32 k = 0;
            for (size_t j = i + 5; j < e && k < MAX_GAMENAME - 1; j++) name[k++] = text[j];
            name[k] = 0;
            *len = k;
            return true;
        }
        i = e;
        while (i < n && (text[i] == '\r' || text[i] == '\n')) i++;
    }
    return false;
}

// 0 when the directory holds the save game `wname`; else the XAPI error.
static u32 meta_check(const char* hostdir, u32 wname) {
    struct stat st;
    if (stat(hostdir, &st) != 0 || !S_ISDIR(st.st_mode)) return PON_ERROR_PATH_NOT_FOUND;
    u16 name[MAX_GAMENAME];
    u32 len = 0;
    if (!meta_read_name(hostdir, name, &len)) return PON_ERROR_NO_MATCH;
    u32 n = wlen(wname);
    if (n != len) return PON_ERROR_NO_MATCH;
    for (u32 i = 0; i < n; i++)
        if (rd16(wname + 2 * i) != name[i]) return PON_ERROR_NO_MATCH;
    return 0;
}

static u32 meta_write(const char* hostdir, u32 wname, u32 flags) {
    u16 text[16 + 1024 + 16];
    u32 n = 0;
    text[n++] = 0xFEFF;
    for (const char* s = "Name="; *s; s++) text[n++] = (u16)*s;
    for (u32 a = wname; n < 16 + 1024; a += 2) {
        u16 c = rd16(a);
        if (!c) break;
        text[n++] = c;
    }
    text[n++] = '\r';
    text[n++] = '\n';
    if (flags & 1)
        for (const char* s = "NoCopy=1\r\n"; *s; s++) text[n++] = (u16)*s;
    char path[PON_PATH_MAX * 2];
    snprintf(path, sizeof path, "%s/%s", hostdir, META_NAME);
    FILE* f = fopen(path, "wb");
    if (!f) return pon_errno_to_win32(errno);
    size_t w = fwrite(text, 2, n, f);
    int bad = fclose(f) != 0 || w != n;
    return bad ? PON_ERROR_DISK_FULL : 0;
}

// The host folder of save `wname` under guest `root`; false (and *err) if the root is not a host folder.
static bool save_paths(u32 root, u32 wname, char* guestdir, size_t gn, char* hostdir, size_t hn, u32* err) {
    PonPath p;
    if (!pon_path_parse(gstr(root), &p, err)) return false;
    if (pon_path_on_disc(&p)) {
        *err = PON_ERROR_ACCESS_DENIED;
        return false;
    }
    char dir[13];
    save_dir_name(wname, dir);
    char full[PON_PATH_MAX + 16];
    snprintf(full, sizeof full, "%c:\\%s%s%s", p.drive, p.rel, p.rel[0] ? "\\" : "", dir);
    if (!pon_path_parse(full, &p, err)) return false;
    snprintf(guestdir, gn, "%s", full);
    if (pon_path_host(&p, hostdir, hn) == -2) {
        *err = PON_ERROR_PATH_NOT_FOUND;
        return false;
    }
    return true;
}

// lstrcpynA, then a '\' when there is room (as the original).
static void copy_out_path(u32 out, u32 size, const char* path) {
    if (!out || !size) return;
    char* d = gptr(out);
    size_t n = strlen(path);
    if (n > size - 1) n = size - 1;
    memcpy(d, path, n);
    d[n] = 0;
    size_t len = strlen(path);
    if (len < size - 1) {
        d[len] = '\\';
        d[len + 1] = 0;
    }
}

// ---- XCreateSaveGame / XDeleteSaveGame ---------------------------------------------------------------
u32 w2c_pon_XCreateSaveGame(struct w2c_pon* ctx, u32 root, u32 wname, u32 disposition, u32 flags, u32 path,
                            u32 pathsize) {
    (void)ctx;
    char guestdir[PON_PATH_MAX + 16], hostdir[PON_PATH_MAX * 2], shown[300];
    u32 err = 0;
    name_utf8(wname, shown, sizeof shown);
    if (!save_paths(root, wname, guestdir, sizeof guestdir, hostdir, sizeof hostdir, &err)) return err;
    if (disposition == PON_OPEN_EXISTING) {
        err = meta_check(hostdir, wname);
        if (err) {
            pon_files_log_once("save-missing", guestdir, "(\"%s\": error %u)", shown, err);
            return err;
        }
    } else if (mkdir(hostdir, 0755) == 0) {
        err = meta_write(hostdir, wname, flags);
        if (err) {
            pon_log("save", "%s (\"%s\"): cannot write %s: error %u", guestdir, shown, META_NAME, err);
            return err;
        }
        pon_log("save", "created save game %s \"%s\" (%s)", guestdir, shown, hostdir);
    } else if (errno == EEXIST) {
        if (meta_check(hostdir, wname) != 0) return PON_ERROR_CANNOT_MAKE;
        if (disposition == PON_CREATE_NEW) return PON_ERROR_ALREADY_EXISTS;
    } else {
        err = errno == ENOENT ? PON_ERROR_PATH_NOT_FOUND : pon_errno_to_win32(errno);
        pon_log("save", "%s (\"%s\"): cannot create %s: %s", guestdir, shown, hostdir, strerror(errno));
        return err;
    }
    pon_files_log_once("save", guestdir, "(\"%s\")", shown);
    copy_out_path(path, pathsize, guestdir);
    return 0;
}

static int remove_tree(const char* dir) {
    DIR* d = opendir(dir);
    if (!d) return -1;
    struct dirent* de;
    int r = 0;
    while ((de = readdir(d))) {
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
        char p[PON_PATH_MAX * 2 + 260];
        snprintf(p, sizeof p, "%s/%s", dir, de->d_name);
        struct stat st;
        if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode)) r |= remove_tree(p);
        else r |= unlink(p);
    }
    closedir(d);
    return r | rmdir(dir);
}

u32 w2c_pon_XDeleteSaveGame(struct w2c_pon* ctx, u32 root, u32 wname) {
    (void)ctx;
    char guestdir[PON_PATH_MAX + 16], hostdir[PON_PATH_MAX * 2], shown[300];
    u32 err = 0;
    name_utf8(wname, shown, sizeof shown);
    if (!save_paths(root, wname, guestdir, sizeof guestdir, hostdir, sizeof hostdir, &err)) return err;
    err = meta_check(hostdir, wname);
    if (err) return err;
    if (remove_tree(hostdir) != 0) {
        err = pon_errno_to_win32(errno);
        pon_log("save", "cannot delete %s: %s", hostdir, strerror(errno));
        return err;
    }
    pon_log("save", "deleted save game %s \"%s\"", guestdir, shown);
    return 0;
}

// ---- XFindFirstSaveGame / XFindNextSaveGame / XFindClose ------------------------------------------------
#define SAVEFIND_MAGIC 0x53564644u   // "SVFD"
typedef struct {
    char dir[64];
    u16 name[MAX_GAMENAME];
    u64 ctime, atime, mtime;
} SaveEntry;

typedef struct {
    u32 magic;
    u32 count, next;
    SaveEntry* e;
    char root[PON_PATH_MAX];   // as the game passed it
} SaveFind;

void pon_savefind_free(void* obj) {
    SaveFind* s = obj;
    if (!s || s->magic != SAVEFIND_MAGIC) return;
    s->magic = 0;
    free(s->e);
    free(s);
}

static u64 filetime(struct timespec ts) {
    return ((u64)ts.tv_sec + 11644473600ull) * 10000000ull + (u64)ts.tv_nsec / 100u;
}

static void fill_save_data(u32 data, const SaveFind* s, const SaveEntry* e) {
    u8* d = gptr(data);
    memset(d, 0, 0x344);
    wr32(data + 0x00, PON_FILE_ATTRIBUTE_DIRECTORY);
    memcpy(d + 0x04, &e->ctime, 8);
    memcpy(d + 0x0C, &e->atime, 8);
    memcpy(d + 0x14, &e->mtime, 8);
    snprintf((char*)d + 0x2C, 260, "%s", e->dir);
    snprintf((char*)d + 0x140, 0x104, "%s%s\\", s->root, e->dir);
    memcpy(d + 0x244, e->name, sizeof e->name);
}

u32 w2c_pon_XFindFirstSaveGame(struct w2c_pon* ctx, u32 root, u32 data) {
    (void)ctx;
    PonPath p;
    u32 err = 0;
    if (!pon_path_parse(gstr(root), &p, &err)) {
        pon_set_last_error(err);
        return PON_INVALID_HANDLE;
    }
    char host[PON_PATH_MAX * 2];
    DIR* d = !pon_path_on_disc(&p) && pon_path_host(&p, host, sizeof host) == -1 ? opendir(host) : NULL;
    if (!d) {
        pon_set_last_error(PON_ERROR_PATH_NOT_FOUND);
        return PON_INVALID_HANDLE;
    }
    SaveFind* s = calloc(1, sizeof *s);
    s->magic = SAVEFIND_MAGIC;
    snprintf(s->root, sizeof s->root, "%s", gstr(root));
    u32 cap = 0, entries = 0;
    struct dirent* de;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.') continue;
        entries++;
        char dir[PON_PATH_MAX * 2 + 260];
        snprintf(dir, sizeof dir, "%s/%s", host, de->d_name);
        struct stat st;
        if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode) || strlen(de->d_name) >= sizeof s->e->dir) continue;
        SaveEntry e = {0};
        u32 len = 0;
        if (!meta_read_name(dir, e.name, &len)) continue;
        snprintf(e.dir, sizeof e.dir, "%s", de->d_name);
        e.ctime = filetime(PON_ST_BIRTHTIME(st));
        e.atime = filetime(PON_ST_ATIME(st));
        e.mtime = filetime(PON_ST_MTIME(st));
        if (s->count == cap) s->e = realloc(s->e, (cap = cap ? cap * 2 : 8) * sizeof *s->e);
        s->e[s->count++] = e;
    }
    closedir(d);
    if (!s->count) {
        pon_savefind_free(s);
        // FindFirstFileA on an empty root fails with ERROR_FILE_NOT_FOUND; else no save matched.
        pon_set_last_error(entries ? PON_ERROR_NO_MORE_FILES : PON_ERROR_FILE_NOT_FOUND);
        return PON_INVALID_HANDLE;
    }
    fill_save_data(data, s, &s->e[0]);
    s->next = 1;
    pon_log_once("save-find", "save: XFindFirstSaveGame(%s): %u save games", s->root, s->count);
    return pon_handle_new(PON_H_FIND, s);
}

static SaveFind* savefind_get(u32 h) {
    SaveFind* s = pon_handle_get(h, PON_H_FIND);
    return s && s->magic == SAVEFIND_MAGIC ? s : NULL;
}

u32 w2c_pon_XFindNextSaveGame(struct w2c_pon* ctx, u32 h, u32 data) {
    (void)ctx;
    SaveFind* s = savefind_get(h);
    if (!s) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        return 0;
    }
    if (s->next >= s->count) {
        pon_set_last_error(PON_ERROR_NO_MORE_FILES);
        return 0;
    }
    fill_save_data(data, s, &s->e[s->next++]);
    return 1;
}

u32 w2c_pon_XFindClose(struct w2c_pon* ctx, u32 h) {
    (void)ctx;
    if (pon_handle_type(h) != PON_H_FIND) {
        pon_set_last_error(PON_ERROR_INVALID_HANDLE);
        return 0;
    }
    return w2c_pon_CloseHandle(ctx, h);   // the PON_H_FIND closer frees either kind of search
}

// ---- XCalculateSignature* -----------------------------------------------------------------------------
#define SIG_MAGIC 0x5349474Eu   // "SIGN"
typedef struct {
    u32 magic;
    u32 flags;
    PonSha1 sha;
} SigCtx;

// The certificate's title signature key (XBE certificate +0xC0), from the loaded XBE header.
static void title_key(u8 key[16], bool non_roamable) {
    u32 cert = rd32(PON_XBE_BASE + 0x118);
    memcpy(key, gptr(cert + 0xC0), 16);
    if (non_roamable) {   // XCALCSIG_FLAG_NON_ROAMABLE: another key, as a console-bound one would be
        u8 d[20];
        PonSha1 s;
        pon_sha1_init(&s);
        pon_sha1_update(&s, "PathOfNeo port: non-roamable", 28);
        pon_sha1_update(&s, key, 16);
        pon_sha1_final(&s, d);
        memcpy(key, d, 16);
    }
}

u32 w2c_pon_XCalculateSignatureBegin(struct w2c_pon* ctx, u32 flags) {
    (void)ctx;
    SigCtx* c = calloc(1, sizeof *c);
    if (!c) {
        pon_set_last_error(PON_ERROR_NOT_ENOUGH_MEMORY);
        return PON_INVALID_HANDLE;
    }
    c->magic = SIG_MAGIC;
    c->flags = flags;
    if (flags & ~1u) pon_log_once("sig-flags", "save: XCalculateSignatureBegin flags 0x%X", flags);
    pon_sha1_init(&c->sha);
    return pon_handle_new(PON_H_OTHER, c);
}

static SigCtx* sig_get(u32 h) {
    SigCtx* c = pon_handle_get(h, PON_H_OTHER);
    return c && c->magic == SIG_MAGIC ? c : NULL;
}

u32 w2c_pon_XCalculateSignatureUpdate(struct w2c_pon* ctx, u32 h, u32 data, u32 size) {
    (void)ctx;
    SigCtx* c = sig_get(h);
    if (!c) return PON_ERROR_INVALID_HANDLE;
    if ((u64)data + size > 0x100000000ull) return PON_ERROR_INVALID_PARAMETER;
    pon_sha1_update(&c->sha, gptr(data), size);
    return 0;
}

u32 w2c_pon_XCalculateSignatureEnd(struct w2c_pon* ctx, u32 h, u32 sig) {
    (void)ctx;
    SigCtx* c = sig_get(h);
    if (!c) return PON_ERROR_INVALID_HANDLE;
    u8 digest[20], key[16];
    pon_sha1_final(&c->sha, digest);
    if (sig) {
        title_key(key, c->flags & 1);
        u8 out[20];
        pon_hmac_sha1(key, 16, digest, 20, out);
        memcpy(gptr(sig), out, 20);
    }
    c->magic = 0;
    free(c);
    pon_handle_close(h);
    return 0;
}
