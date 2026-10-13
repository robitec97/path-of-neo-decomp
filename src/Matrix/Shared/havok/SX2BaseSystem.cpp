// SX2BaseSystem.cpp - Z:\M3\Code\Matrix\Shared\havok\SX2BaseSystem.cpp
// (0x000FA7D2-0x000FAFA0): Havok's base system on the game's memory manager.
//
// The file is known from its __FILE__ string (0x0029EB0C, passed by the
// allocation callback and SX2BaseSystem_Init). Bounds: its .rdata starts at
// the per-file copy of pi (0x0029EAF4), then the hkBaseObject vftable, the
// strings and the console/stream vftables, up to the next file's marker at
// 0x0029EBD8 (SX2BroadPhaseBorder.cpp); in .text it starts with hkBaseObject's
// deleting destructor (first needed here) and ends before 0x000FAFA1, an
// operator delete used only by SX2BroadPhaseBorder's exception handlers. Most
// functions are Havok header code (console, streams, singletons) compiled into
// this file. See SX2BaseSystem.h.
#define HK_EMIT_BASESYSTEM_COPIES   // ~hkReferencedObject (0x000FADDF)
#include "Matrix/Shared/havok/SX2BaseSystem.h"

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

static const char kFile[] = "Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2BaseSystem.cpp";

// The game's tracked operator new (SXAlloc.cpp); declared non-throwing so that,
// as in the original, `new` tests the result before running a constructor.
void* operator new(unsigned int size, const char* file, int line) throw();

// Names an allocation for the memory tracker (empty in this build).
void DebugSetName_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &DebugSetName_00023ECD);
void DebugHook_00023ECD();
PON_REF(0x00023ECD, &DebugHook_00023ECD);

// C runtime (stdio).
extern "C" {
FILE* fopen(const char* name, const char* mode);                      // 0x001FB424 (_fsopen, share 0x40)
unsigned int fread(void* buf, unsigned int size, unsigned int n, FILE* f);         // 0x001FB52F
unsigned int fwrite(const void* buf, unsigned int size, unsigned int n, FILE* f);  // 0x001FB9AA
int fclose(FILE* f);
int fflush(FILE* f);
int fseek(FILE* f, long offset, int whence);
long ftell(FILE* f);
}

// Havok's allocation hooks (library data, 0x002E4704 / 0x002E4708): every
// Havok allocation and free goes through them.
typedef void* (*hkMallocFunc)(int size);
typedef void (*hkFreeFunc)(void* p);
extern hkMallocFunc g_hkSystemMalloc_002E4704;
PON_REF(0x002E4704, &g_hkSystemMalloc_002E4704);
extern hkFreeFunc g_hkSystemFree_002E4708;
PON_REF(0x002E4708, &g_hkSystemFree_002E4708);

// Library: sets the memory manager instance (0x0037B1A0) and the
// initialisation / shut-down steps around it (meanings unknown).
void hkMemory_replaceInstance_00182C00(hkMemory* memory);
PON_REF(0x00182C00, &hkMemory_replaceInstance_00182C00);
void hkBaseSystem_InitStep_00183610();
PON_REF(0x00183610, &hkBaseSystem_InitStep_00183610);
void hkBaseSystem_QuitStep_00183740();
PON_REF(0x00183740, &hkBaseSystem_QuitStep_00183740);

// The singletons (library data).
template <>
hkError* hkSingleton<hkError>::s_instance;
template <>
hkConsole* hkSingleton<hkConsole>::s_instance;
template <>
hkStreambufFactory* hkSingleton<hkStreambufFactory>::s_instance;
PON_REF(0x0037B1A4, &hkSingleton<hkError>::s_instance);
PON_REF(0x0037B1A8, &hkSingleton<hkConsole>::s_instance);
PON_REF(0x0037B1AC, &hkSingleton<hkStreambufFactory>::s_instance);

// This file's data (.bss).
PON_DATA(0x0030BBD8) u8 g_sx2BaseSystemInitialized;     // set by SX2BaseSystem_Init
PON_DATA(0x0030BBDC) hkMallocFunc* g_sx2HavokMallocHook;  // &g_hkSystemMalloc_002E4704 once initialised
PON_DATA(0x0030BBE0) hkFreeFunc* g_sx2HavokFreeHook;      // &g_hkSystemFree_002E4708

// ---- test fixtures --------------------------------------------------------------
// "mem": the Havok memory manager is the pool allocator (real vftable 0x002B045C);
// allocateChunk (0x00182EE0) returns 0x4D000000.
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C stub=0x00182EE0:0x4D000000
// "old": the singletons hold objects with real vftables (or nothing); a
// reference count of 1 deletes them through slot 0.
// PON_FIXTURE old: poke=0x0037B1A4:{0x4C000000|0} poke=0x4C000000:0x0029F814 poke=0x4C000004:{0x00010008|0x00020008}
// PON_FIXTURE old: poke=0x0037B1A8:{0x4C100000|0} poke=0x4C100000:0x0029EB44 poke=0x4C100004:{0x00010020|0x00030020}
// PON_FIXTURE old: poke=0x0037B1AC:{0x4C200000|0} poke=0x4C200000:0x0029EB54 poke=0x4C200004:{0x00010008|0x00020008}

// ---- allocation hooks -----------------------------------------------------------------
// Havok's malloc: tracked operator new on the main heap, then back to the
// thread's heap selection; the block is named for the memory tracker.
// PON_TEST: args={0x10|0x4340|0} ret=ptr
PON_FUNC(0x000FA7FB) void* SX2Havok_Malloc(int size) {
    SXAlloc_SetThreadHeap(0, 0);
    void* p = operator new(size, kFile, 0x2C);
    SXAlloc_SetThreadHeap(-1, 1);
    DebugSetName_00023ECD(p, "UsedByHavok");
    return p;
}

// Havok's free.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x000FA832) void SX2Havok_Free(void* p) {
    operator delete(p);
}

// Points Havok's malloc/free hooks at the game's.
// PON_TEST: ret=void poke=0x0030BBDC:0x4E000010 poke=0x0030BBE0:{0x4E000020|0x4E000010}
PON_FUNC(0x000FA837) void SX2BaseSystem_InstallAllocator() {
    *g_sx2HavokMallocHook = SX2Havok_Malloc;
    *g_sx2HavokFreeHook = SX2Havok_Free;
}

// ---- singletons -----------------------------------------------------------------------
// Releases the current instance (if any) and installs the new one.
// PON_TEST: args={0|0x40000100} ret=void use=old
template <> PON_FUNC(0x000FA84E) void hkSingleton<hkError>::replaceInstance(hkError* instance) {
    if (s_instance)
        s_instance->removeReference();
    s_instance = instance;
}

// Out-of-line class operator delete of memory class 0x13 (console, factory,
// error handler), called only by SX2BaseSystem_Init's exception handlers.
// PON_TEST: args=ptr ret=void use=mem poke=0x40000104:{0x8|0x20}
PON_FUNC(0x000FA875) void hkSystemObject_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, HK_MEMCLASS_SYSTEM);
}

// PON_TEST: args={0|0x40000100} ret=void use=old
template <> PON_FUNC(0x000FA88F) void hkSingleton<hkConsole>::replaceInstance(hkConsole* instance) {
    if (s_instance)
        s_instance->removeReference();
    s_instance = instance;
}

// PON_TEST: args={0|0x40000100} ret=void use=old
template <> PON_FUNC(0x000FA8B6) void hkSingleton<hkStreambufFactory>::replaceInstance(hkStreambufFactory* instance) {
    if (s_instance)
        s_instance->removeReference();
    s_instance = instance;
}

// ---- start-up and shut-down -------------------------------------------------------------
// Releases the singletons and the memory manager when initialised.
// PON_TEST: ret=int poke=0x0030BBD8:{1|0|2}
PON_FUNC(0x000FA8DD) s32 SX2BaseSystem_Quit() {
    DebugHook_00023ECD();
    if (g_sx2BaseSystemInitialized == 1) {
        hkBaseSystem_QuitStep_00183740();
        hkSingleton<hkError>::replaceInstance(NULL);
        hkSingleton<hkConsole>::replaceInstance(NULL);
        hkSingleton<hkStreambufFactory>::replaceInstance(NULL);
        hkMemory_replaceInstance_00182C00(NULL);
        g_sx2BaseSystemInitialized = 0;
    }
    return 0;
}

// Installs the allocation hooks and, the first time, a pool memory manager,
// the stream buffer factory, the console and the game's error handler.
// PON_TEST: ret=int use=mem poke=0x0030BBD8:{0|1|0|0} stub=0x00046D5B:{0x4D100000|0x4D100000|0}
PON_FUNC(0x000FAE92) s32 SX2BaseSystem_Init() {
    g_sx2HavokMallocHook = &g_hkSystemMalloc_002E4704;
    g_sx2HavokFreeHook = &g_hkSystemFree_002E4708;
    SX2BaseSystem_InstallAllocator();
    if (!g_sx2BaseSystemInitialized) {
        hkMemory_replaceInstance_00182C00(new (kFile, 0x50) hkPoolMemory());
        hkSingleton<hkStreambufFactory>::replaceInstance(new hkDefaultStreambufFactory());
        hkSingleton<hkConsole>::replaceInstance(new hkDefaultConsole());
        hkSingleton<hkError>::replaceInstance(new SX2PhysicsError());
        hkBaseSystem_InitStep_00183610();
        g_sx2BaseSystemInitialized = 1;
    }
    DebugHook_00023ECD();
    return 0;
}

// ---- hkDefaultConsole ---------------------------------------------------------------------
// Streams on the factory's consoles 1 and 2; the streams keep their own
// references to the writers.
// PON_TEST: conv=thiscall ret=ptr poke=0x0037B1AC:0x4C200000 poke=0x4C200000:0x0029EB54
// PON_TEST: stub=0x000FAA13:{0x4C300000|0x4C400000} poke=0x4C300004:{0x00010008|0x00020008} poke=0x4C300000:0x0029EB68
// PON_TEST: poke=0x4C400004:{0x00020008|0x00010008} poke=0x4C400000:0x0029EB68
// PON_TEST: poke=0x4F000110:0x4C300000 poke=0x4F00011C:0x4C400000
PON_FUNC(0x000FA918) hkDefaultConsole::hkDefaultConsole()
    : m_out(hkSingleton<hkStreambufFactory>::s_instance->openConsole(1)),
      m_error(hkSingleton<hkStreambufFactory>::s_instance->openConsole(2)) {
    m_out.m_writer->removeReference();
    m_error.m_writer->removeReference();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FA9A4) hkOstream* hkDefaultConsole::getOut() {
    return &m_out;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FA9A8) hkOstream* hkDefaultConsole::getError() {
    return &m_error;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FA9D4) hkDefaultConsole::~hkDefaultConsole() {}

// ---- hkDefaultStreambufFactory ------------------------------------------------------------
// Every console is the debug output.
// PON_TEST: conv=thiscall args={1|2} ret=ptr use=mem
PON_FUNC(0x000FAA13) hkStreamWriter* hkDefaultStreambufFactory::openConsole(int) {
    return new hkDebugConsoleStreamWriter();
}

// Slot 1 of hkDebugConsoleStreamWriter: always true (the same code is slot 4
// and 7 of hkStdioStreamReader and slot 4 of hkStdioStreamWriter).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000FAA37) hkBool* hkDebugConsoleStreamWriter::isOk(hkBool* result) const {
    result->m_bool = true;
    return result;
}

// A file reader; one that cannot set marks is wrapped in a buffered reader.
// PON_TEST: conv=thiscall args=str:a.bin ret=ptr use=mem poke=0x4D000000:0x0029EB88
// PON_TEST: poke=0x4D000004:{0x00010014|0x00020014} stub=0x000FAA37:0x4E000100 poke=0x4E000100:{0|1|0x100}
PON_FUNC(0x000FAA69) hkStreamReader* hkDefaultStreambufFactory::openReader(const char* name) {
    hkStdioStreamReader* reader = new hkStdioStreamReader(name);
    hkBool supported;
    if (!*reader->markSupported(&supported)) {
        hkStreamReader* buffered = new hkBufferedStreamReader(reader, 0x1000);
        reader->removeReference();
        return buffered;
    }
    return reader;
}

// ---- hkStdioStreamReader ------------------------------------------------------------------
// PON_TEST: conv=thiscall args=str:levels.dat ret=ptr stub=0x001FB424:{0|0x4D200000}
PON_FUNC(0x000FAB12) hkStdioStreamReader::hkStdioStreamReader(const char* name) {
    m_mark = -1;
    m_isOk.m_bool = true;
    m_file = fopen(name, "rb");
    m_isOk.m_bool = m_file != NULL;
}

// Marks the current position (the limit is ignored).
// PON_TEST: conv=thiscall args=int ret=int poke=0x4F000100:0x0029EB88 stub=0x000FABBA:{-1|0|0x100|-2}
PON_FUNC(0x000FAB4A) int hkStdioStreamReader::setMark(int) {
    m_mark = tell();
    return m_mark == -1;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x0029EB88 poke=0x4F000108:{-1|0|0x100}
PON_FUNC(0x000FAB63) int hkStdioStreamReader::rewindToMark() {
    return seek(m_mark, 0);
}

// A read that returns nothing marks the stream as failed.
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=int stub=0x001FB52F:{0|1|0x100|-1}
PON_FUNC(0x000FAB6E) int hkStdioStreamReader::read(void* buf, int nbytes) {
    int n = (int)fread(buf, 1, nbytes, m_file);
    if (n <= 0)
        m_isOk.m_bool = false;
    return n;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000110:{0|1|0x101}
PON_FUNC(0x000FAB92) hkBool* hkStdioStreamReader::isOk(hkBool* result) const {
    *result = m_isOk;
    return result;
}

// PON_TEST: conv=thiscall args=int,{0|1|2} ret=int stub=0x001FB60A:{0|-1|1}
PON_FUNC(0x000FAB9E) int hkStdioStreamReader::seek(int offset, int whence) {
    return fseek(m_file, offset, whence) != 0;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000FABBA) int hkStdioStreamReader::tell() const {
    return ftell(m_file);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:{0|0x4D200000}
PON_FUNC(0x000FABEC) hkStdioStreamReader::~hkStdioStreamReader() {
    if (m_file)
        fclose(m_file);
}

// A file writer, always behind a buffered writer.
// PON_TEST: conv=thiscall args=str:save.bin ret=ptr use=mem poke=0x4D000000:0x0029EBB8
// PON_TEST: poke=0x4D000004:{0x00010010|0x00020010}
PON_FUNC(0x000FAC0B) hkStreamWriter* hkDefaultStreambufFactory::openWriter(const char* name) {
    hkStdioStreamWriter* writer = new hkStdioStreamWriter(name);
    hkStreamWriter* buffered = new hkBufferedStreamWriter(writer, 0x1000);
    writer->removeReference();
    return buffered;
}

// Out-of-line class operator delete of memory class 0x15 (streams), called
// only by the factory's exception handlers.
// PON_TEST: args=ptr ret=void use=mem poke=0x40000104:{0x10|0x14}
PON_FUNC(0x000FAC9B) void hkStreamObject_OperatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkReferencedObject*)p)->m_memSizeAndFlags, HK_MEMCLASS_STREAM);
}

// ---- hkStdioStreamWriter ------------------------------------------------------------------
// PON_TEST: conv=thiscall args=str:save.bin ret=ptr stub=0x001FB424:{0|0x4D200000}
PON_FUNC(0x000FACB5) hkStdioStreamWriter::hkStdioStreamWriter(const char* name) {
    m_owns.m_bool = true;
    m_file = fopen(name, "wb");
}

// A failed write closes the file.
// PON_TEST: conv=thiscall args=ptr,{0|1|0x100} ret=int poke=0x4F000108:{0|0x4D200000|0x4D200000}
// PON_TEST: stub=0x001FB9AA:{0|1|0x100|-1} stub=0x000FAD17:0
PON_FUNC(0x000FACE1) int hkStdioStreamWriter::write(const void* buf, int nbytes) {
    if (!m_file)
        return 0;
    int n = (int)fwrite(buf, 1, nbytes, m_file);
    if (n <= 0)
        close();
    return n;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x4D200000|0x4D200000} poke=0x4F00010C:{0|1|0x100}
PON_FUNC(0x000FAD17) void hkStdioStreamWriter::close() {
    if (m_file && m_owns)
        fclose(m_file);
    m_file = NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x4D200000}
PON_FUNC(0x000FAD34) void hkStdioStreamWriter::flush() {
    if (m_file)
        fflush(m_file);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000108:{0|0x4D200000}
PON_FUNC(0x000FAD43) hkBool* hkStdioStreamWriter::isOk(hkBool* result) const {
    result->m_bool = m_file != NULL;
    return result;
}

// PON_TEST: conv=thiscall args=int,{0|1|2} ret=int stub=0x001FB60A:{0|-1|1}
PON_FUNC(0x000FAD53) int hkStdioStreamWriter::seek(int offset, int whence) {
    return fseek(m_file, offset, whence) != 0;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000FAD6F) int hkStdioStreamWriter::tell() const {
    return ftell(m_file);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FADA1) hkStdioStreamWriter::~hkStdioStreamWriter() {
    close();
}

// ---- hkDebugConsoleStreamWriter -----------------------------------------------------------
// Prints the text through RIMTRACE; text that is not NUL-terminated is copied
// into a terminated temporary array first. Returns the byte count.
// PON_TEST: conv=thiscall args=str:hello|str:abc,{0|1|2|4|6} ret=int use=mem
PON_FUNC(0x000FADE6) int hkDebugConsoleStreamWriter::write(const void* buf, int nbytes) {
    if (nbytes) {
        const char* text = (const char*)buf;
        if (text[nbytes - 1] == '\0') {
            RimTrace("%s", text);
        } else {
            hkArray<char> copy;
            copy.m_data = (char*)g_hkMemory_0037B1A0->allocateChunk(nbytes + 1, HK_MEMCLASS_ARRAY);
            copy.m_size = nbytes + 1;
            copy.m_capacityAndFlags = nbytes + 1;
            for (int i = 0; i < nbytes; i++)
                copy.m_data[i] = text[i];
            copy.m_data[nbytes] = '\0';
            RimTrace("%s", copy.m_data);
            if (copy.m_capacityAndFlags >= 0)
                g_hkMemory_0037B1A0->deallocateChunk(copy.m_data, copy.m_capacityAndFlags & 0x7FFFFFFF,
                                                     HK_MEMCLASS_ARRAY);
        }
    }
    return nbytes;
}
// Compiler-generated / folded (config/generated_functions.d): 0x000FA7D2
// hkBaseObject's deleting destructor, 0x000FA9AC hkDefaultConsole's, 0x000FAA41
// hkDebugConsoleStreamWriter's, 0x000FABC4 hkStdioStreamReader's, 0x000FAD79
// hkStdioStreamWriter's, 0x000FADB7 hkDefaultStreambufFactory's (also
// SX2PhysicsError's slot 0), 0x000FADDF the folded empty destructor
// (~hkReferencedObject, ~hkDebugConsoleStreamWriter, ~hkDefaultStreambufFactory).
