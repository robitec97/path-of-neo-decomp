// paths.c - guest paths to the disc image and the host folders (files.h).
//
// Path forms the game and its libraries use (src/ and the XBE's strings):
//   "D:\Resources.xpr", "D:\common\Louie\%s", "D:\Shaders\..."  (XBMain, MG_Display)
//   "d:\Movies" (SG_MoviePlayer, CRI), "d:/sound/bank.wad" (NoisePilot3, '/' -> '\')
//   relative names: the game prefixes "D:\" itself (XBFile_FullPath, sfFile_Xbox::Open),
//   the CRT's fopen does not (Havok streams) -> taken relative to D:\ like the title's
//   default directory
//   "U:\" (saves, SF_MemoryCard_Xbox), "Z:\NS..WAD" (NoisePilot3's utility-drive probe)
//   "\Device\Cdrom0" and "\??\X:" (XAPI's own forms)
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "files.h"

static bool prefix_ci(const char* s, const char* prefix) {
    for (; *prefix; s++, prefix++)
        if (tolower((u8)*s) != tolower((u8)*prefix)) return false;
    return true;
}

static bool host_drive(char d) { return d == 'T' || d == 'U' || d == 'Z'; }

bool pon_path_parse(const char* guest, PonPath* out, u32* err) {
    memset(out, 0, sizeof *out);
    if (!guest || !*guest) {
        *err = PON_ERROR_PATH_NOT_FOUND;
        return false;
    }
    char buf[PON_PATH_MAX * 2];
    size_t len = strlen(guest);
    if (len >= sizeof buf) {
        *err = PON_ERROR_INVALID_NAME;
        return false;
    }
    for (size_t i = 0; i <= len; i++) buf[i] = guest[i] == '/' ? '\\' : guest[i];
    const char* s = buf;
    if (prefix_ci(s, "\\??\\")) s += 4;
    char drive = 0;
    if (prefix_ci(s, "\\Device\\Cdrom0") && (s[14] == 0 || s[14] == '\\')) {
        drive = 'D';
        s += 14;
    } else if (s[0] == '\\' && s[1] == '\\') {
        pon_log_once("files-unc", "files: UNC path %s: not supported", guest);
        *err = PON_ERROR_PATH_NOT_FOUND;
        return false;
    } else if (prefix_ci(s, "\\Device\\")) {
        pon_log_once(guest, "files: device path %s: not supported", guest);
        *err = PON_ERROR_PATH_NOT_FOUND;
        return false;
    } else if (isalpha((u8)s[0]) && s[1] == ':') {
        drive = (char)toupper((u8)s[0]);
        s += 2;
    } else {
        drive = 'D';   // no drive: the title's directory
    }
    if (drive != 'D' && !host_drive(drive)) {
        pon_log_once(guest, "files: drive %c: is not mapped (%s)", drive, guest);
        *err = PON_ERROR_PATH_NOT_FOUND;
        return false;
    }
    out->drive = drive;
    out->trailing_sep = len > 0 && buf[len - 1] == '\\';
    // Components: separators collapse, "." is dropped, ".." goes up (not above the root).
    size_t o = 0;
    int depth = 0;
    size_t starts[PON_PATH_MAX / 2];
    while (*s) {
        while (*s == '\\') s++;
        if (!*s) break;
        const char* e = s;
        while (*e && *e != '\\') e++;
        size_t n = (size_t)(e - s);
        if (n == 1 && s[0] == '.') {
            // nothing
        } else if (n == 2 && s[0] == '.' && s[1] == '.') {
            if (depth > 0) {
                depth--;
                o = starts[depth] ? starts[depth] - 1 : 0;
            }
        } else {
            if (o + n + 2 >= sizeof out->rel || depth >= (int)(sizeof starts / sizeof *starts)) {
                *err = PON_ERROR_INVALID_NAME;
                return false;
            }
            if (o) out->rel[o++] = '\\';
            starts[depth++] = o;
            memcpy(out->rel + o, s, n);
            o += n;
        }
        out->rel[o] = 0;
        s = e;
    }
    out->rel[o] = 0;
    out->depth = depth;
    return true;
}

void pon_path_format(const PonPath* p, char* out, size_t n) { snprintf(out, n, "%c:\\%s", p->drive, p->rel); }

void pon_path_parent(const PonPath* p, PonPath* out) {
    *out = *p;
    out->trailing_sep = false;
    if (!p->depth) return;
    char* sep = strrchr(out->rel, '\\');
    if (sep) *sep = 0;
    else out->rel[0] = 0;
    out->depth--;
}

bool pon_drive_root(char drive, char* out, size_t n) {
    static bool made[26];
    const char* data = pon_data_dir();
    if (!data || !host_drive(drive)) return false;
    snprintf(out, n, "%s/%c", data, drive);
    int i = drive - 'A';
    if (!__atomic_load_n(&made[i], __ATOMIC_ACQUIRE)) {
        if (mkdir(out, 0755) != 0 && errno != EEXIST) {
            pon_log("files", "cannot create %s: %s", out, strerror(errno));
            return false;
        }
        __atomic_store_n(&made[i], true, __ATOMIC_RELEASE);
    }
    return true;
}

int pon_path_host(const PonPath* p, char* out, size_t n) {
    if (!pon_drive_root(p->drive, out, n)) return -2;
    int missing = -1;
    const char* s = p->rel;
    for (int idx = 0; *s; idx++) {
        const char* e = strchr(s, '\\');
        size_t len = e ? (size_t)(e - s) : strlen(s);
        char comp[256];
        if (len >= sizeof comp) len = sizeof comp - 1;
        memcpy(comp, s, len);
        comp[len] = 0;
        size_t cur = strlen(out);
        snprintf(out + cur, n - cur, "/%s", comp);
        if (missing < 0) {
            struct stat st;
            if (lstat(out, &st) != 0) {
                // Not there with this spelling: look for it without case (case-sensitive volumes).
                out[cur] = 0;
                bool found = false;
                DIR* d = opendir(out);
                if (d) {
                    struct dirent* de;
                    while ((de = readdir(d)))
                        if (strcasecmp(de->d_name, comp) == 0) {
                            snprintf(out + cur, n - cur, "/%s", de->d_name);
                            found = true;
                            break;
                        }
                    closedir(d);
                }
                if (!found) {
                    snprintf(out + cur, n - cur, "/%s", comp);
                    missing = idx;
                }
            }
        }
        s = e ? e + 1 : s + strlen(s);
    }
    return missing;
}

u32 pon_errno_to_win32(int e) {
    switch (e) {
    case 0: return PON_ERROR_SUCCESS;
    case ENOENT: return PON_ERROR_FILE_NOT_FOUND;
    case ENOTDIR: return PON_ERROR_PATH_NOT_FOUND;
    case EEXIST: return PON_ERROR_FILE_EXISTS;
    case ENOSPC:
    case EDQUOT: return PON_ERROR_DISK_FULL;
    case EMFILE:
    case ENFILE: return PON_ERROR_TOO_MANY_OPEN_FILES;
    case ENAMETOOLONG: return PON_ERROR_INVALID_NAME;
    case ENOTEMPTY: return PON_ERROR_DIR_NOT_EMPTY;
    case ENOMEM: return PON_ERROR_NOT_ENOUGH_MEMORY;
    case EINVAL: return PON_ERROR_INVALID_PARAMETER;
    default: return PON_ERROR_ACCESS_DENIED;
    }
}

bool pon_has_wildcards(const char* s) { return strpbrk(s, "*?") != NULL; }

static bool match(const char* p, const char* s) {
    for (;;) {
        if (*p == 0) return *s == 0;
        if (*p == '*') {
            while (*p == '*') p++;
            if (!*p) return true;
            for (; *s; s++)
                if (match(p, s)) return true;
            // "*." also matches a name without a dot (Win32 rule for "x*.")
            return *p == '.' && p[1] == 0;
        }
        if (*s == 0) return *p == '.' && p[1] == 0;   // "name." matches "name"
        if (*p != '?' && tolower((u8)*p) != tolower((u8)*s)) return false;
        p++;
        s++;
    }
}

bool pon_wildcard_match(const char* pattern, const char* name) {
    if (strcmp(pattern, "*.*") == 0 || strcmp(pattern, "*") == 0) return true;
    return match(pattern, name);
}

bool pon_files_disc_path(const char* guest, char* out, size_t n) {
    PonPath p;
    u32 err;
    if (!pon_path_parse(guest, &p, &err) || !pon_path_on_disc(&p)) return false;
    snprintf(out, n, "%s", p.rel);
    return true;
}

// ---- the open log: each path once -------------------------------------------------------
static pthread_mutex_t g_seen_lock = PTHREAD_MUTEX_INITIALIZER;
static u64* g_seen;
static u32 g_seen_cap, g_seen_n;

static bool seen_first(const char* what, const char* path) {
    u64 h = 1469598103934665603ull;
    for (const char* p = what; *p; p++) h = (h ^ (u8)*p) * 1099511628211ull;
    for (const char* p = path; *p; p++) h = (h ^ (u8)tolower((u8)*p)) * 1099511628211ull;
    if (!h) h = 1;
    pthread_mutex_lock(&g_seen_lock);
    if (2 * (g_seen_n + 1) > g_seen_cap) {
        u32 cap = g_seen_cap ? g_seen_cap * 2 : 1024;
        u64* t = calloc(cap, sizeof *t);
        for (u32 i = 0; i < g_seen_cap; i++)
            if (g_seen[i]) {
                u32 j = (u32)(g_seen[i] % cap);
                while (t[j]) j = (j + 1) % cap;
                t[j] = g_seen[i];
            }
        free(g_seen);
        g_seen = t;
        g_seen_cap = cap;
    }
    u32 j = (u32)(h % g_seen_cap);
    bool first = true;
    while (g_seen[j]) {
        if (g_seen[j] == h) {
            first = false;
            break;
        }
        j = (j + 1) % g_seen_cap;
    }
    if (first) {
        g_seen[j] = h;
        g_seen_n++;
    }
    pthread_mutex_unlock(&g_seen_lock);
    return first;
}

void pon_files_log_once(const char* what, const char* path, const char* fmt, ...) {
    static int enabled = -1;
    if (enabled < 0) {
        const char* e = getenv("PON_LOG_FILES");
        enabled = !(e && e[0] == '0');
    }
    if (!enabled || !seen_first(what, path)) return;
    char msg[1536];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    pon_log("files", "%s %s%s%s", what, path, msg[0] ? " " : "", msg);
}
