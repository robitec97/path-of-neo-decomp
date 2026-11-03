// files.h - the Xbox file system on the Mac (port/host/files).
//
// Drives, as the game sees them:
//   D:\  (also d:\, \Device\Cdrom0\, \??\D:\, and names without a drive)
//        the owner's disc image, read-only (port/host/iso.h)
//   T:\  title data   -> <data dir>/T
//   U:\  user saves   -> <data dir>/U   (XCreateSaveGame directories)
//   Z:\  utility/cache -> <data dir>/Z
// where <data dir> is pon_data_dir() (~/Library/Application Support/PathOfNeo).
// Paths are case-insensitive, '/' and '\' both separate, "." and ".." are
// resolved (never above the drive root), repeated separators collapse.
//
// Open files and directory searches are guest handles (threads.h:
// PON_H_FILE, PON_H_FIND); CloseHandle closes both. The CRT's FILE* is a
// PON_H_FILE handle as well.
#pragma once
#include <pthread.h>

#include "runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

// Win32 error codes (GetLastError) the XAPI file functions set.
enum {
    PON_ERROR_SUCCESS = 0,
    PON_ERROR_INVALID_FUNCTION = 1,
    PON_ERROR_FILE_NOT_FOUND = 2,
    PON_ERROR_PATH_NOT_FOUND = 3,
    PON_ERROR_TOO_MANY_OPEN_FILES = 4,
    PON_ERROR_ACCESS_DENIED = 5,
    PON_ERROR_INVALID_HANDLE = 6,
    PON_ERROR_NOT_ENOUGH_MEMORY = 8,
    PON_ERROR_NO_MORE_FILES = 18,
    PON_ERROR_FILE_EXISTS = 80,
    PON_ERROR_CANNOT_MAKE = 82,
    PON_ERROR_INVALID_PARAMETER = 87,
    PON_ERROR_DISK_FULL = 112,
    PON_ERROR_INVALID_NAME = 123,
    PON_ERROR_NEGATIVE_SEEK = 131,
    PON_ERROR_DIR_NOT_EMPTY = 145,
    PON_ERROR_ALREADY_EXISTS = 183,
    PON_ERROR_NOACCESS = 998,
    PON_ERROR_NO_MATCH = 1169,
};

#define PON_INVALID_HANDLE 0xFFFFFFFFu
#define PON_PATH_MAX 1024

// A struct stat's times as struct timespec. Linux has no birth time in struct stat (the
// status change time instead); Windows has whole seconds (its st_ctime is the creation).
#if defined(__APPLE__)
#define PON_ST_BIRTHTIME(st) ((st).st_birthtimespec)
#define PON_ST_ATIME(st) ((st).st_atimespec)
#define PON_ST_MTIME(st) ((st).st_mtimespec)
#elif defined(_WIN32)
#define PON_ST_BIRTHTIME(st) ((struct timespec){(time_t)(st).st_ctime, 0})
#define PON_ST_ATIME(st) ((struct timespec){(time_t)(st).st_atime, 0})
#define PON_ST_MTIME(st) ((struct timespec){(time_t)(st).st_mtime, 0})
#else
#define PON_ST_BIRTHTIME(st) ((st).st_ctim)
#define PON_ST_ATIME(st) ((st).st_atim)
#define PON_ST_MTIME(st) ((st).st_mtim)
#endif

// Win32 values.
#define PON_GENERIC_READ 0x80000000u
#define PON_GENERIC_WRITE 0x40000000u
#define PON_GENERIC_ALL 0x10000000u
#define PON_FILE_READ_DATA 0x1u
#define PON_FILE_WRITE_DATA 0x2u
#define PON_FILE_APPEND_DATA 0x4u
#define PON_CREATE_NEW 1u
#define PON_CREATE_ALWAYS 2u
#define PON_OPEN_EXISTING 3u
#define PON_OPEN_ALWAYS 4u
#define PON_TRUNCATE_EXISTING 5u
#define PON_FILE_FLAG_BACKUP_SEMANTICS 0x02000000u
#define PON_FILE_ATTRIBUTE_READONLY 0x01u
#define PON_FILE_ATTRIBUTE_DIRECTORY 0x10u
#define PON_FILE_ATTRIBUTE_NORMAL 0x80u

// ---- paths (paths.c) ------------------------------------------------------------------
typedef struct {
    char drive;               // 'D' (the disc), 'T', 'U', 'Z' (host folders)
    char rel[PON_PATH_MAX];   // below the drive root: components joined by '\', "" = the root
    int depth;                // number of components
    bool trailing_sep;        // the guest path ended with a separator
} PonPath;

// Maps and normalises a guest path. False (with a Win32 error) for an unknown
// drive, an unsupported device path, or a name that is too long.
bool pon_path_parse(const char* guest, PonPath* out, u32* err);
static inline bool pon_path_on_disc(const PonPath* p) { return p->drive == 'D'; }
// "X:\rel" (for logs and find data).
void pon_path_format(const PonPath* p, char* out, size_t n);
// The host folder of a host drive (created on first use); NULL without a data folder.
bool pon_drive_root(char drive, char* out, size_t n);
// Host path of a path on a host drive. Existing components are matched without
// case; missing ones keep the guest spelling. Returns the index of the first
// component that does not exist, -1 when the whole path exists, -2 when the
// drive has no host folder.
int pon_path_host(const PonPath* p, char* out, size_t n);
// The parent directory of `p` (p itself for the root).
void pon_path_parent(const PonPath* p, PonPath* out);
u32 pon_errno_to_win32(int e);
// Win32-style name match: case-insensitive, '*' and '?'; "*.*" matches everything.
bool pon_wildcard_match(const char* pattern, const char* name);
bool pon_has_wildcards(const char* s);

// ---- open files (xfile.c) -----------------------------------------------------------------
typedef struct PonFile {
    pthread_mutex_t lock;
    int fd;                   // host file; -1 for the disc and directories
    bool disc, dir;
    u64 disc_off;             // disc: the data's offset in the image
    u64 disc_size;
    u64 pos;
    bool can_read, can_write;
    bool append;              // stdio "a": every write goes to the end
    bool eof;                 // stdio end-of-file indicator
    char path[PON_PATH_MAX + 8];   // "D:\..." for logs
} PonFile;

// Opens like CreateFileA (Win32 access, disposition, flags). NULL and *err on
// failure; on success *err is what CreateFileA leaves in GetLastError (0 or
// ERROR_ALREADY_EXISTS).
PonFile* pon_file_open(const char* guest, u32 access, u32 disposition, u32 flags, u32* err);
void pon_file_close(PonFile* f);
// Reads/writes at the current position into/from guest memory and advances it.
bool pon_file_read(PonFile* f, u32 dst, u32 n, u32* done, u32* err);
bool pon_file_write(PonFile* f, u32 src, u32 n, u32* done, u32* err);
u64 pon_file_size(PonFile* f);
// The file behind a guest handle (CreateFileA or fopen), or NULL.
static inline PonFile* pon_file_get(u32 h) { return (PonFile*)pon_handle_get(h, PON_H_FILE); }

// Save-game searches (XFindFirstSaveGame) are PON_H_FIND handles too; CloseHandle
// on one ends up here (savegame.c).
void pon_savefind_free(void* obj);

// Logs a path the first time it is seen (PON_LOG_FILES=0 turns it off).
void pon_files_log_once(const char* what, const char* path, const char* fmt, ...)
    __attribute__((format(printf, 3, 4)));

// ---- for other modules -------------------------------------------------------------------------
// Path of a guest file on the disc image, relative to its root (for pon_iso_find),
// e.g. "d:\Movies\Atari.sfd" -> "Movies\Atari.sfd". False if it is not on D:\.
bool pon_files_disc_path(const char* guest, char* out, size_t n);

// ---- signatures (sha1.c) ------------------------------------------------------------------------
typedef struct {
    u32 h[5];
    u64 len;
    u8 buf[64];
    u32 n;
} PonSha1;
void pon_sha1_init(PonSha1* s);
void pon_sha1_update(PonSha1* s, const void* data, size_t n);
void pon_sha1_final(PonSha1* s, u8 out[20]);
void pon_hmac_sha1(const u8* key, size_t keylen, const void* data, size_t n, u8 out[20]);

#ifdef __cplusplus
}
#endif
