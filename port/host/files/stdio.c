// stdio.c - the CRT's file streams: fopen, fread, fwrite, fseek, ftell, fclose, fflush.
//
// The Xbox CRT (fopen 0x001FB424 = _fsopen(name, mode, _SH_DENYNO)) opens
// through CreateFileA, so a stream is an XAPI file here too: the guest FILE* is
// a PON_H_FILE handle value (the game never looks inside a FILE). A failed
// fopen leaves CreateFileA's error in GetLastError, which XBResource::Create
// reads. Users: XBResource ("D:\Resources.xpr", "rb") and Havok's
// hkStdioStreamReader/Writer ("rb", "wb").
//
// Streams are unbuffered (every call goes to the file): the game's readers are
// buffered already (hkBufferedStreamReader, whole-block freads).
#include <stdlib.h>

#include "files.h"
#include "threads.h"

#define EOF_ (0xFFFFFFFFu)

static PonFile* stream(u32 fp) { return fp ? pon_file_get(fp) : NULL; }

u32 w2c_pon_fopen(struct w2c_pon* ctx, u32 name, u32 mode) {
    (void)ctx;
    const char* m = gstr(mode);
    const char* path = gstr(name);
    if (!m || !path) return 0;
    u32 access, disposition;
    bool append = false;
    switch (m[0]) {
    case 'r': access = PON_GENERIC_READ; disposition = PON_OPEN_EXISTING; break;
    case 'w': access = PON_GENERIC_WRITE; disposition = PON_CREATE_ALWAYS; break;
    case 'a': access = PON_GENERIC_WRITE; disposition = PON_OPEN_ALWAYS; append = true; break;
    default:
        pon_log_once("fopen-mode", "files: fopen(%s, \"%s\"): bad mode", path, m);
        return 0;
    }
    bool binary = false;
    for (const char* c = m + 1; *c; c++) {
        if (*c == '+') access = PON_GENERIC_READ | PON_GENERIC_WRITE;
        else if (*c == 'b') binary = true;
    }
    if (!binary)
        pon_log_once("fopen-text", "files: fopen(%s, \"%s\"): text mode is read as binary (no CRLF translation)",
                     path, m);
    u32 err = 0;
    PonFile* f = pon_file_open(path, access, disposition, 0, &err);
    pon_set_last_error(err);
    if (!f) return 0;
    f->append = append;
    return pon_handle_new(PON_H_FILE, f);
}

u32 w2c_pon_fread(struct w2c_pon* ctx, u32 buf, u32 size, u32 count, u32 fp) {
    (void)ctx;
    PonFile* f = stream(fp);
    if (!f || !size || !count) return 0;
    u64 total = (u64)size * count;
    if (total > 0xFFFFFFFFu) return 0;
    u32 done = 0, err = 0;
    pon_file_read(f, buf, (u32)total, &done, &err);
    if (done < total) f->eof = true;
    return done / size;
}

u32 w2c_pon_fwrite(struct w2c_pon* ctx, u32 buf, u32 size, u32 count, u32 fp) {
    (void)ctx;
    PonFile* f = stream(fp);
    if (!f || !size || !count) return 0;
    u64 total = (u64)size * count;
    if (total > 0xFFFFFFFFu) return 0;
    u32 done = 0, err = 0;
    pon_file_write(f, buf, (u32)total, &done, &err);
    return done / size;
}

u32 w2c_pon_fseek(struct w2c_pon* ctx, u32 fp, u32 offset, u32 whence) {
    (void)ctx;
    PonFile* f = stream(fp);
    if (!f || whence > 2) return EOF_;
    pthread_mutex_lock(&f->lock);
    s64 base = whence == 0 ? 0 : whence == 1 ? (s64)f->pos : (s64)pon_file_size(f);
    s64 np = base + (s32)offset;
    bool ok = np >= 0;
    if (ok) {
        f->pos = (u64)np;
        f->eof = false;
    }
    pthread_mutex_unlock(&f->lock);
    return ok ? 0 : EOF_;
}

u32 w2c_pon_ftell(struct w2c_pon* ctx, u32 fp) {
    (void)ctx;
    PonFile* f = stream(fp);
    if (!f) return EOF_;
    pthread_mutex_lock(&f->lock);
    u64 pos = f->append ? pon_file_size(f) : f->pos;
    pthread_mutex_unlock(&f->lock);
    return pos > 0x7FFFFFFFu ? EOF_ : (u32)pos;
}

u32 w2c_pon_fclose(struct w2c_pon* ctx, u32 fp) {
    (void)ctx;
    PonFile* f = stream(fp);
    if (!f) return EOF_;
    pon_handle_close(fp);
    pon_file_close(f);
    return 0;
}

u32 w2c_pon_fflush(struct w2c_pon* ctx, u32 fp) {
    (void)ctx;
    if (fp && !stream(fp)) return EOF_;
    return 0;   // nothing is buffered
}
