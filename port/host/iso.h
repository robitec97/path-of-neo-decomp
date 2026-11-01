// iso.h - the owner's disc image (XDVDFS), read-only.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t offset;   // byte offset of the data in the image file
    uint32_t size;
    bool dir;
    uint32_t sector;
    uint8_t attr;
} PonIsoEntry;

bool pon_iso_open(const char* path);
// Case-insensitive; '\\' or '/' separators; "" is the root.
bool pon_iso_find(const char* path, PonIsoEntry* out);
size_t pon_iso_pread(void* buf, size_t n, uint64_t off);   // thread-safe
typedef void (*pon_iso_dir_cb)(const char* name, const PonIsoEntry* e, void* user);
bool pon_iso_list(const char* dirpath, pon_iso_dir_cb cb, void* user);
// Whole file into host memory (malloc); NULL if missing.
void* pon_iso_read_file(const char* path, uint32_t* size);
