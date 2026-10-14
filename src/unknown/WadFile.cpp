// WadFile.cpp - the game's batch file ("WAD", disc file wad1.dfu): its table of
// contents, open "slots" for files inside it and block loading with zlib
// decompression (functions 0x000F5967-0x000F5DB2, between CDiskManRequestFront
// and the HUD overlay file).
//
// File name and directory unknown (no __FILE__ string); the name follows the
// allocation names "Wadfile", "WADHeader", "WADDirectory" and the message prefix
// "InitWadFile():". Its .rdata starts with the file names "wad1_b.dfu",
// "wad1.dfu" (pointed to by the .data array 0x002D5D18), its BSS is
// 0x0030B760-0x0030B8F4.
//
// The file's first four functions, 0x000F5967 (returns the flag 0x002D5CF0),
// 0x000F596D (file name and offset of a directory entry), 0x000F59C4 (opens a
// slot) and 0x000F5A0F (closes a slot), were added later by the leftovers pass
// (docs/findings/WadFile.md, "Addition"). Evidence that they belong here: they
// follow CDiskManRequestFront::operator= (that class's file has no .data or BSS),
// the flag lies in this file's .data just before the name array 0x002D5D18, and
// the others use only this file's BSS.
#include <pon/pon.h>

#include "NoisePilot3/unknown/DiskManFront.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

// ---- the WAD directory (layout from NP3Batch_Find 0x000C9B2E and this file) ---------------
struct WadEntry {
    u32 hash;          // 0x00 name hash (NP3Batch_Hash 0x000C9ABF)
    u32 storedSize;    // 0x04 bytes in the WAD (compressed when different from size)
    u32 offset;        // 0x08 from the start of the data area
    u32 size;          // 0x0C uncompressed size
};
PON_SIZE(WadEntry, 0x10);

struct WadHeader {
    s32 count;         // 0x00 number of entries
    u8 m_04[0x0C];
    u32 dataStart;     // 0x10 set by InitWadFile: header and directory rounded up to 2 KB
    u8 m_14[0x04];
    WadEntry entries[1];   // 0x18 sorted by hash
};
PON_OFFSET(WadHeader, entries, 0x18);

// An open file inside the WAD (handle = 0x7FEE0000 | index, 0x000F59C4).
struct WadSlot {
    WadEntry* entry;   // 0x00 NULL = free
    u32 position;      // 0x04 bytes delivered so far
    u32 m_08;          // 0x08 cleared when opened
    u8 compressed;     // 0x0C entry->size != entry->storedSize
    u8 m_0D[3];
};
PON_SIZE(WadSlot, 0x10);

#define WAD_SLOT_COUNT 16
// Header (0x18 bytes) and directory, rounded up to the disc's 2 KB sectors.
#define WAD_DIRECTORY_SIZE(count) (((count) * sizeof(WadEntry) + 0x18 + 0x7FF) & ~0x7FFu)

// ---- globals ---------------------------------------------------------------------------------
// The names of the WAD files ("wad1.dfu", "wad1_b.dfu"); only the first is
// opened here. Owned by this file (.data), declared only.
extern const char* g_wadFileNames[2];
PON_REF(0x002D5D18, &g_wadFileNames);

PON_DATA(0x0030B760) WadSlot g_wadSlots[WAD_SLOT_COUNT];
PON_DATA(0x0030B860) WadHeader* g_wadDirectory;
PON_DATA(0x0030B868) char g_wadPath[0x40];        // full path of wad1.dfu
PON_DATA(0x0030B8A8) u32 g_wadBytesRead;          // directory and blocks read so far
PON_DATA(0x0030B8AC) s32 g_wadFileSize;           // size of the first WAD file
PON_DATA(0x0030B8B0) char g_wadPath2[0x40];       // full path of the second WAD file: never set (BSS, "")
PON_DATA(0x0030B8F4) u32 g_wadDataStart;          // offset of the data area
// Initialised to 1 (.data, the first word of this file's .data). Read only through
// Game_LowMemoryMode_000F5967; no code writes it.
PON_DATA(0x002D5CF0) s32 g_lowMemoryMode_002D5CF0 = 1;

// ---- other translation units ----------------------------------------------------------------
// Builds the full path of a game file ("D:\" + name with '/' turned into '\';
// names with a drive letter are copied). Returns out.
char* Path_MakeFull_00156F9D(const char* name, char* out);
PON_REF(0x00156F9D, &Path_MakeFull_00156F9D);
// File size (from the WAD directory when inWad and the WAD is open); 0 when missing.
s32 File_GetSize_001572E0(const char* name, bool inWad);
PON_REF(0x001572E0, &File_GetSize_001572E0);

// zlib 1.1.4 (statically linked; config/symbols.d/WadFile.tsv).
extern "C" {
struct z_stream_s {
    const u8* next_in;    // 0x00
    u32 avail_in;         // 0x04
    u32 total_in;         // 0x08
    u8* next_out;         // 0x0C
    u32 avail_out;        // 0x10
    u32 total_out;        // 0x14
    char* msg;            // 0x18
    void* state;          // 0x1C
    void* (*zalloc)(void* opaque, u32 items, u32 size);   // 0x20
    void (*zfree)(void* opaque, void* address);           // 0x24
    void* opaque;         // 0x28
    s32 data_type;        // 0x2C
    u32 adler;            // 0x30
    u32 reserved;         // 0x34
};
int inflateInit_(z_stream_s* strm, const char* version, int stream_size);
int inflate(z_stream_s* strm, int flush);
int inflateEnd(z_stream_s* strm);
}
PON_SIZE(z_stream_s, 0x38);
#define Z_SYNC_FLUSH 2
#define Z_FINISH 4
#define Z_STREAM_END 1

// ---- the flag and the open files (added by the leftovers pass) -------------------------------
// The getter rimRunTime.cpp (Rim_Load) and 0x000C1F98 ("lowmemptrlist") call: when
// set, scripts of groups share the data of their first instance. "Low memory
// mode" is a hypothesis (rimRunTime.cpp's name, kept).
// PON_TEST: ret=int poke=0x002D5CF0:{0|1|-1}
PON_FUNC(0x000F5967) s32 Game_LowMemoryMode_000F5967() {
    return g_lowMemoryMode_002D5CF0;
}

// Where CDiskManFront reads a directory entry from: the WAD file's path and the
// entry's offset in it (*size = its size). Entries past the end of the first file
// continue in the second one, g_wadPath2 (empty in this build). A compressed
// entry cannot be read as a plain file: NULL, offset and size 0.
// (0x1000 + 0x800 = 0x1800 tests the boundary: that offset is in the second file.)
// PON_TEST: args=ptr,ptr,ptr ret=ptr seeds=256 poke=0x40000104:{0x100|0x100|0x200} poke=0x4000010C:{0x100|0x100|0x300}
// PON_TEST: poke=0x40000108:{0|0x1000|0x1000|0x7FFFF000|0xFFFFF800} poke=0x0030B8F4:{0x800|0x800|0x1000}
// PON_TEST: poke=0x0030B8AC:{0x1800|0x1800|0x10000|0x80001000|0x1000}
PON_FUNC(0x000F596D) const char* NP3Batch_GetLocation_000F596D(WadEntry* entry, u32* offset, u32* size) {
    if (entry->size != entry->storedSize) {
        *size = 0;
        *offset = 0;
        return NULL;
    }
    *size = entry->size;
    u32 position = entry->offset + g_wadDataStart;
    if (position < (u32)g_wadFileSize) {
        *offset = position;
        return g_wadPath;
    }
    *offset = entry->offset - g_wadFileSize + g_wadDataStart;
    return g_wadPath2;
}

// Opens a directory entry: the first free slot (there is no check for 16 open
// files: the 17th open writes over g_wadDirectory and the start of g_wadPath, an
// original bug). Returns the handle 0x7FEE0000 | index (File_Open 0x001570A5).
// "full": slot 0 free in a third of the runs, slots 1-15 used in 7 of 8, so all 16
// are used in about 9% of the runs.
// PON_FIXTURE full: poke=0x0030B760:{0|0x40500000|0x40500000}
// PON_FIXTURE full: poke=0x0030B770:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B780:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B790:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B7A0:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B7B0:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B7C0:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B7D0:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B7E0:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B7F0:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B800:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B810:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B820:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B830:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B840:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE full: poke=0x0030B850:{0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0x40500000|0}
// PON_TEST: args=ptr ret=int seeds=256 use=full poke=0x40000104:{0x100|0x200} poke=0x4000010C:{0x100|0x100|0x300}
PON_FUNC(0x000F59C4) u32 Wad_OpenFile(WadEntry* entry) {
    u32 index = 0;
    for (WadSlot* slot = g_wadSlots; slot < g_wadSlots + WAD_SLOT_COUNT; slot++) {
        if (slot->entry == NULL)
            break;
        index++;
    }
    g_wadSlots[index].entry = entry;
    g_wadSlots[index].position = 0;
    g_wadSlots[index].m_08 = 0;
    g_wadSlots[index].compressed = entry->size != entry->storedSize;
    return index | 0x7FEE0000;
}

// Frees the slot of a handle (File_Close 0x00157266 checks the 0x7FEE0000 tag).
// PON_TEST: args={0x7FEE0003|0x7FEE000F|0x00010000|0x7FEE0000} ret=void
// PON_TEST: poke=0x0030B760:0x40500000 poke=0x0030B790:0x40500000 poke=0x0030B850:0x40500000
PON_FUNC(0x000F5A0F) void Wad_CloseFile(u32 handle) {
    g_wadSlots[handle & 0xFFFF].entry = NULL;
}

// ---- zlib allocator ----------------------------------------------------------------------------
// PON_TEST: args=ptr,{0|1|3|0x100},{1|4|0x1C00} ret=ptr poke=0x002EFB00:0x7C100000 stub=0x7C100000:ptr
PON_FUNC(0x000F5A23) void* Wad_ZAlloc(void* opaque, u32 items, u32 size) {
    return g_pfnAlloc(items * size, "Wadfile");
}

// PON_TEST: args=ptr,{0|0x40100000} ret=void poke=0x002EFB0C:0x7C100000
PON_FUNC(0x000F5A3B) void Wad_ZFree(void* opaque, void* address) {
    g_pfnFree(address);
}

// Inflates `sourceLen` bytes into dest (*destLen bytes of room). A partial block
// is inflated with Z_SYNC_FLUSH. The result of inflate is compared with
// Z_STREAM_END but not used; the zlib stream's `opaque` is left uninitialised.
// Returns inflateEnd's result (callers ignore it).
// PON_TEST: args=ptr,ptr,ptr,{0|0x40|0x12345},bool ret=int
// PON_TEST: poke=0x40100100:{0|0x200|0x10000}
PON_FUNC(0x000F5A47) int Wad_Inflate(void* dest, u32* destLen, const void* source, u32 sourceLen, bool finish) {
    z_stream_s stream;
    stream.next_in = (const u8*)source;
    stream.avail_in = sourceLen;
    stream.next_out = (u8*)dest;
    stream.avail_out = *destLen;
    stream.zalloc = Wad_ZAlloc;
    stream.zfree = Wad_ZFree;
    inflateInit_(&stream, "1.1.4", sizeof(stream));
    if (inflate(&stream, finish ? Z_FINISH : Z_SYNC_FLUSH) == Z_STREAM_END) {
    }
    return inflateEnd(&stream);
}

// ---- opening the WAD ---------------------------------------------------------------------------
// Reads the header (to learn the entry count), then header and directory in one
// block, and frees all slots.
// "wad": the name table points to "wad1.dfu"; allocations return 0x40300000
// with an entry count.
// PON_FIXTURE wad: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40300000} poke=0x002EFB0C:0x7C110000
// PON_FIXTURE wad: poke=0x40300000:{0|1|0x7F|0x80|0x1000}
// PON_FIXTURE wad: poke=0x0030B760:0x40400000 poke=0x0030B7F0:0x40400000 poke=0x0030B850:0x40400000
// PON_TEST: ret=void seeds=96 use=wad stub=0x001572E0:{0|-1|1|0x8000|0x7FFFFFFF}
// PON_TEST: stub=0x000F5044:{0|1|1|1} poke=0x002EB708:0x40800100
PON_FUNC(0x000F5AAD) void InitWadFile() {
    Path_MakeFull_00156F9D(g_wadFileNames[0], g_wadPath);
    s32 fileSize = File_GetSize_001572E0(g_wadPath, false);
    if (fileSize <= 0) {
        RimTrace("InitWadFile():  Failed to find WAD file %s!\n", g_wadPath);
        return;
    }
    g_wadDirectory = (WadHeader*)g_pfnAlloc(0x10, "WADHeader");
    if (!CSingleton<CDiskManFront>::getInstance()->requestRead(0xF, g_wadPath, 0, 0, g_wadDirectory, 0x10, 1,
                                                                NULL, NULL, 0, NULL, FALSE, 1)) {
        RimTrace("InitWadFile():  Failed to read WAD header from %s!\n", g_wadPath);
        return;
    }
    u32 size = WAD_DIRECTORY_SIZE(g_wadDirectory->count);
    g_pfnFree(g_wadDirectory);
    g_wadDirectory = (WadHeader*)g_pfnAlloc(size, "WADDirectory");
    if (!CSingleton<CDiskManFront>::getInstance()->requestRead(0xF, g_wadPath, 0, 0, g_wadDirectory, size, 1,
                                                                NULL, NULL, 0, NULL, FALSE, 1)) {
        RimTrace("InitWadFile():  Failed to read WAD header and directory from %s!\n", g_wadPath);
        return;
    }
    g_wadBytesRead = size;
    g_wadDirectory->dataStart = WAD_DIRECTORY_SIZE(g_wadDirectory->count);
    g_wadDataStart = WAD_DIRECTORY_SIZE(g_wadDirectory->count);
    g_wadFileSize = fileSize;
    for (WadSlot* slot = g_wadSlots; slot < g_wadSlots + WAD_SLOT_COUNT; slot++)
        slot->entry = NULL;
}

// ---- reading -----------------------------------------------------------------------------------
// Delivers up to `size` more bytes of an open file into *buffer (allocated,
// 64-byte aligned, when NULL) and returns the count (0 on a read error).
// Compressed files read at most 2 * size + 0x40 stored bytes for a partial
// block (the whole stored entry otherwise) to the end of a freshly allocated
// buffer and inflate them in place. With a caller-supplied buffer the stored
// bytes are read to address 0 and that pointer is freed after inflating (an
// original bug: the scratch buffer is never allocated in that case).
// "slots": slot 3 (handle 0x7FEE0003) on a directory entry (0x40500000) that is
// compressed or not, read from the start or the middle.
// PON_FIXTURE slots: poke=0x0030B790:0x40500000 poke=0x0030B794:{0|0x100|0x7F00} poke=0x0030B79C:{0|1|1}
// PON_FIXTURE slots: poke=0x40500004:{0x40|0x900|0x40000|0x50000} poke=0x40500008:{0|0x800} poke=0x4050000C:{0x200|0x8000|0x50000}
// PON_FIXTURE slots: poke=0x0030B8F4:{0x800|0x1000} poke=0x002EFB04:0x7C100000 stub=0x7C100000:{0x40600000|0x40600010|0x40600008}
// PON_FIXTURE slots: poke=0x002EFB0C:0x7C110000 poke=0x002EB708:0x40800100
// PON_TEST: args={0x7FEE0003|0x00010003},ptr,{0x10|0x50|0x100|0x460|0x8000|0x40000|0x7FFFFFFF|-1} ret=int seeds=512 use=slots
// PON_TEST: poke=0x40100100:{0|0|0x40700000} stub=0x000F5044:{0|1|1|1|1}
PON_FUNC(0x000F5BE9) s32 Wad_LoadBlock(u32 handle, void** buffer, s32 size) {
    WadSlot* slot = &g_wadSlots[handle & 0xFFFF];
    WadEntry* entry = slot->entry;
    s32 count = size;
    if (count > (s32)(entry->size - slot->position))
        count = entry->size - slot->position;
    u32 offset = entry->offset + slot->position + g_wadDataStart;
    if (slot->compressed) {
        u32 readSize = entry->storedSize;
        bool finish = true;
        if (entry->size != (u32)count) {
            finish = false;
            if ((u32)(count * 2 + 0x40) < readSize)
                readSize = count * 2 + 0x40;
        }
        u8* source = NULL;
        bool allocated;
        if (*buffer == NULL) {
            allocated = true;
            u32 total = count;
            if (readSize > (u32)count)
                total = readSize;
            total += 0x10;
            if ((total - readSize) & 0x3F)
                total += 0x40;
            *buffer = g_pfnMemAlign(0x40, total, "SorenWad");
            source = (u8*)((u32)((u8*)*buffer - readSize + total) & ~0x3Fu);
        } else {
            allocated = false;
        }
        if (CSingleton<CDiskManFront>::getInstance()->requestRead(0, g_wadPath, offset, 0, source, readSize,
                                                                   readSize < 0x40000, NULL, NULL, 0, NULL,
                                                                   FALSE, 1)) {
            g_wadBytesRead += readSize;
            u32 destLen = count;
            RimTrace(": Decompression...");
            Wad_Inflate(*buffer, &destLen, source, readSize, finish);
            slot->position += count;
            RimTrace("Done");
            if (!allocated)
                g_pfnFree(source);
            return count;
        }
    } else {
        if (*buffer == NULL)
            *buffer = g_pfnMemAlign(0x40, count, "SorenWad");
        if (CSingleton<CDiskManFront>::getInstance()->requestRead(0, g_wadPath, offset, 0, *buffer, count,
                                                                   count < 0x40000, NULL, NULL, 0, NULL, FALSE,
                                                                   1)) {
            g_wadBytesRead += count;
            slot->position += count;
            return count;
        }
    }
    RimTrace("WadLoadBlock():  Failed to read data from %s!\n", g_wadPath);
    return 0;
}
