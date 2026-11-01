// SX2BaseSystem.h - start-up and shut-down of the Havok base system: memory
// (the game's allocator under Havok's malloc/free hooks and a pool memory
// manager), the stream buffer factory, the console and the error handler
// (SX2BaseSystem.cpp, Z:\M3\Code\Matrix\Shared\havok\SX2BaseSystem.cpp).
//
// The stream and console classes are Havok's (RTTI names); their inline code was
// compiled into this file. Layouts and virtual slots come from this code;
// method names are descriptive (hypotheses) unless given by RTTI.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"

// ---- singletons -------------------------------------------------------------------
// hkSingleton<T> (an RTTI base of the console, factory and error classes) holds
// the instance. The empty base is left out of the class layouts below.
template <class T>
class hkSingleton {
public:
    static T* s_instance;
    static void replaceInstance(T* instance);   // out-of-line copies here
};

class hkStreamWriter;
class hkStreamReader;

// ---- streams ------------------------------------------------------------------------
// Results: an hkResult (0 = success, 1 = failure) where noted.
class hkStreamWriter : public hkReferencedObject {
public:
    virtual hkBool* isOk(hkBool* result) const;                  // 1
    virtual int write(const void* buf, int nbytes);              // 2
    virtual void flush();                                        // 3
    virtual hkBool* seekTellSupported(hkBool* result) const;     // 4
    virtual int seek(int offset, int whence);                    // 5: hkResult
    virtual int tell() const;                                    // 6
};

class hkStreamReader : public hkReferencedObject {
public:
    virtual hkBool* isOk(hkBool* result) const;                  // 1
    virtual int read(void* buf, int nbytes);                     // 2
    virtual int skip(int nbytes);                                // 3 (library 0x001849B0)
    virtual hkBool* markSupported(hkBool* result) const;         // 4
    virtual int setMark(int markLimit);                          // 5: hkResult
    virtual int rewindToMark();                                  // 6: hkResult
    virtual hkBool* seekTellSupported(hkBool* result) const;     // 7
};

class hkSeekableStreamReader : public hkStreamReader {
public:
    virtual int seek(int offset, int whence);                    // 8: hkResult
    virtual int tell() const;                                    // 9
};

// Writes to the debug output through RIMTRACE (vftable 0x0029EB68).
class hkDebugConsoleStreamWriter : public hkStreamWriter {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkDebugConsoleStreamWriter() {}
    ~hkDebugConsoleStreamWriter();                               // 0x000FADDF (folded)
    hkBool* isOk(hkBool* result) const override;                 // 0x000FAA37: true (folded)
    int write(const void* buf, int nbytes) override;             // 0x000FADE6
};
PON_SIZE(hkDebugConsoleStreamWriter, 8);

struct FILE;

// Reads a file through the C runtime (vftable 0x0029EB88).
class hkStdioStreamReader : public hkSeekableStreamReader {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkStdioStreamReader(const char* name);                       // 0x000FAB12
    ~hkStdioStreamReader();                                      // 0x000FABEC
    hkBool* isOk(hkBool* result) const override;                 // 0x000FAB92
    int read(void* buf, int nbytes) override;                    // 0x000FAB6E
    hkBool* markSupported(hkBool* result) const override;        // 0x000FAA37 (folded)
    int setMark(int markLimit) override;                         // 0x000FAB4A
    int rewindToMark() override;                                 // 0x000FAB63
    hkBool* seekTellSupported(hkBool* result) const override;    // 0x000FAA37 (folded)
    int seek(int offset, int whence) override;                   // 0x000FAB9E
    int tell() const override;                                   // 0x000FABBA

    int m_mark;        // 0x08: position saved by setMark, -1 = none
    FILE* m_file;      // 0x0C
    hkBool m_isOk;     // 0x10: cleared by a failed open or read
};
PON_OFFSET(hkStdioStreamReader, m_file, 0x0C);
PON_SIZE(hkStdioStreamReader, 0x14);

// Writes a file through the C runtime (vftable 0x0029EBB8).
class hkStdioStreamWriter : public hkStreamWriter {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkStdioStreamWriter(const char* name);                       // 0x000FACB5
    ~hkStdioStreamWriter();                                      // 0x000FADA1
    hkBool* isOk(hkBool* result) const override;                 // 0x000FAD43
    int write(const void* buf, int nbytes) override;             // 0x000FACE1
    void flush() override;                                       // 0x000FAD34
    hkBool* seekTellSupported(hkBool* result) const override;    // 0x000FAA37 (folded)
    int seek(int offset, int whence) override;                   // 0x000FAD53
    int tell() const override;                                   // 0x000FAD6F
    void close();                                                // 0x000FAD17

    FILE* m_file;      // 0x08
    hkBool m_owns;     // 0x0C: closed by close() only when set
};
PON_OFFSET(hkStdioStreamWriter, m_owns, 0x0C);
PON_SIZE(hkStdioStreamWriter, 0x10);

// Library wrappers with a buffer (the game uses 4 KB; src/havok/hkbase/hkStreams.cpp).
// The reader keeps a mark for rewinding (vftable 0x002B05E0), the writer
// flushes its buffer to the stream behind it (vftable 0x002B0608) or, without
// one, writes into a fixed memory buffer.
class hkBufferedStreamReader : public hkSeekableStreamReader {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkBufferedStreamReader(hkStreamReader* reader, int bufferSize);   // 0x00184930
    ~hkBufferedStreamReader();                                        // 0x00184890
    hkBool* isOk(hkBool* result) const override;                      // 0x00184770
    int read(void* buf, int nbytes) override;                         // 0x00184690
    int skip(int nbytes) override;                                    // 0x00184720
    hkBool* markSupported(hkBool* result) const override;             // 0x001847B0
    int setMark(int markLimit) override;                              // 0x001847D0
    int rewindToMark() override;                                      // 0x001847F0
    hkBool* seekTellSupported(hkBool* result) const override;         // 0x00184810
    int seek(int offset, int whence) override;                        // 0x00184850
    int tell() const override;                                        // 0x00184870
    int refillBuffer();                                               // 0x001845A0: hkResult

    hkSeekableStreamReader* m_stream;   // 0x08
    char* m_buf;                        // 0x0C: aligned, memory class 0x15
    int m_current;                      // 0x10: read position in the buffer
    int m_size;                         // 0x14: bytes in the buffer
    int m_capacity;                     // 0x18
    int m_markPos;                      // 0x1C: -1 = no mark
    int m_markLimit;                    // 0x20
};
PON_SIZE(hkBufferedStreamReader, 0x24);
class hkBufferedStreamWriter : public hkStreamWriter {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkBufferedStreamWriter(hkStreamWriter* writer, int bufferSize);   // 0x00184CA0
    hkBufferedStreamWriter(void* buffer, int bufferSize, hkBool isString);   // 0x00184C20
    ~hkBufferedStreamWriter();                                        // 0x00184B70
    hkBool* isOk(hkBool* result) const override;                      // 0x00184B30
    int write(const void* buf, int nbytes) override;                  // 0x00184A60
    void flush() override;                                            // 0x00184B20
    int flushBuffer();                                                // 0x00184A10: bytes written

    hkStreamWriter* m_stream;   // 0x08: NULL for a memory buffer
    char* m_buf;                // 0x0C
    int m_current;              // 0x10: bytes in the buffer
    int m_capacity;             // 0x14
    hkBool m_ownBuffer;         // 0x18
};
PON_SIZE(hkBufferedStreamWriter, 0x1C);

// An output stream on a writer (library: constructor 0x001844C0 takes a
// reference to the writer, destructor 0x00184290; src/havok/hkbase/hkOstream.cpp).
// Laid out like an hkReferencedObject (the size word at +4 is what its
// deleting destructor frees), but its constructors set no reference count.
class hkOstream : public hkBaseObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkOstream(hkStreamWriter* writer);                        // 0x001844C0
    hkOstream(void* buffer, int bufferSize, hkBool isString); // 0x00184510: on a memory writer
    ~hkOstream();                                             // 0x00184290
    hkOstream& operator<<(char c);                            // 0x001842F0
    hkOstream& operator<<(const char* s);                     // 0x00184310: NULL prints "(null)"
    hkOstream& operator<<(int i);                             // 0x00184360: "%i"
    hkOstream& operator<<(unsigned int u);                    // 0x001843B0: "%u"
    void printf(const char* fmt, ...);                        // 0x00184400 (cdecl, `this` first)
    void flush();                                             // 0x00184460
    u16 m_memSizeAndFlags;      // 0x04
    u16 m_06;
    hkStreamWriter* m_writer;   // 0x08
};
PON_SIZE(hkOstream, 0x0C);
hkOstream& hkEndl(hkOstream& os);    // 0x00184470: '\n', then flush
hkOstream& hkFlush(hkOstream& os);   // 0x001844A0

// ---- factory, console, error handler ----------------------------------------------------
class hkStreambufFactory : public hkReferencedObject {
public:
    virtual hkStreamWriter* openConsole(int stream);       // 1: 1 = output, 2 = errors (hypothesis)
    virtual hkStreamReader* openReader(const char* name);  // 2
    virtual hkStreamWriter* openWriter(const char* name);  // 3
};

// vftable 0x0029EB54.
class hkDefaultStreambufFactory : public hkStreambufFactory {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    hkDefaultStreambufFactory() {}
    ~hkDefaultStreambufFactory();                                  // 0x000FADDF (folded)
    hkStreamWriter* openConsole(int stream) override;              // 0x000FAA13
    hkStreamReader* openReader(const char* name) override;         // 0x000FAA69
    hkStreamWriter* openWriter(const char* name) override;         // 0x000FAC0B
};
PON_SIZE(hkDefaultStreambufFactory, 8);

class hkConsole : public hkReferencedObject {
public:
    virtual hkOstream* getOut();     // 1
    virtual hkOstream* getError();   // 2
};

// vftable 0x0029EB44: two streams on the factory's consoles 1 and 2.
class hkDefaultConsole : public hkConsole {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    hkDefaultConsole();                    // 0x000FA918
    ~hkDefaultConsole();                   // 0x000FA9D4
    hkOstream* getOut() override;          // 0x000FA9A4
    hkOstream* getError() override;        // 0x000FA9A8

    hkOstream m_out;     // 0x08
    hkOstream m_error;   // 0x14
};
PON_OFFSET(hkDefaultConsole, m_error, 0x14);
PON_SIZE(hkDefaultConsole, 0x20);

// The error handler interface (RTTI hkError; 12 slots, from the game's
// SX2PhysicsError and the library's default handler 0x002B055C,
// src/havok/hkbase/hkBaseSystem.cpp). Slots 1-3 report a message (type
// string, id, text, file, line): the default handler treats 1 and 2 as fatal,
// 3 as a warning. Names are hypotheses.
class hkError : public hkReferencedObject {
public:
    virtual void assertMessage(const char* type, int id, const char* text, const char* file, int line);    // 1
    virtual void errorMessage(const char* type, int id, const char* text, const char* file, int line);     // 2
    virtual void warningMessage(const char* type, int id, const char* text, const char* file, int line);   // 3
    virtual void setEnabled(int id, hkBool enabled);                                                        // 4
    virtual hkBool* isEnabled(hkBool* result, int id);                                                      // 5
    virtual void disableAssertAt(const char* file, int line);    // 6
    virtual void disableErrorAt(const char* file, int line);     // 7
    virtual void disableWarningAt(const char* file, int line);   // 8
    virtual void enableAssertAt(const char* file, int line);     // 9
    virtual void enableErrorAt(const char* file, int line);      // 10
    virtual void enableWarningAt(const char* file, int line);    // 11
};

// The game's error handler (SX2PhysicsError, vftable 0x0029F814; another file).
class SX2PhysicsError : public hkError {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    SX2PhysicsError();   // 0x0010A6AA
};

// The memory manager Havok runs on (library: 0x4340 bytes, constructor
// 0x00183180, vftable 0x002B045C; src/havok/hkbase/hkPoolMemory.cpp). Chunks of
// up to 0x2000 bytes come from 17 free lists of fixed block sizes, carved from
// 0x2000-byte system blocks (0x40 bytes alignment slack each); bigger ones go
// to the system allocator (hook 0x002E4704 / 0x002E4708). Field names are
// descriptive.
class hkPoolMemory : public hkMemory {
public:
    hkPoolMemory();
    ~hkPoolMemory();                                                 // 0x00182D70
    void* allocate(int nbytes, int memClass) override;              // 0x00182E00
    void deallocate(void* p) override;                              // 0x00182E30
    void* alignedAllocate(int alignment, int nbytes, int memClass) override;   // 0x00182E60
    void alignedDeallocate(void* p) override;                       // 0x00182EB0
    void* allocateChunk(int nbytes, int memClass) override;         // 0x00182EE0
    void deallocateChunk(void* p, int nbytes, int memClass) override;   // 0x001830A0
    void printStatistics(hkOstream* os) override;                   // 0x00182DE0
    void calculateStatistics(hkMemoryStatistics& stats) override;   // 0x001830F0

    u8* m_systemBlocks;          // 0x18: the system blocks, linked through their first word
    u8* m_currentBlock;          // 0x1C
    u8* m_currentBlockEnd;       // 0x20
    u8* m_currentPos;            // 0x24
    void* m_freeList[17];        // 0x28
    s32 m_blockSize[17];         // 0x6C
    s8 m_smallIndex[0x201];      // 0xB0: free list of each size 0..0x200
    u8 m_2B1[3];
    s32 m_largeIndex[8];         // 0x2B4: free list of each (size - 1) >> 10, sizes up to 0x2000
    s32 m_numSystemBlocks;       // 0x2D4
    s32 m_2D8;
    s32 m_2DC;                   // 0x2DC / 0x2E0: copied by calculateStatistics
    s32 m_2E0;
    s32 m_systemBlockSize;       // 0x2E4: 0x2000
    s32 m_systemBlockOverhead;   // 0x2E8: 0x40
    s32 m_numInUse[17];          // 0x2EC: per free list: blocks handed out
    u8 m_330[0x4340 - 0x330];    // 0x330: the stack buffer (16-aligned, 0x4000 bytes)
};
PON_OFFSET(hkPoolMemory, m_largeIndex, 0x2B4);
PON_OFFSET(hkPoolMemory, m_numInUse, 0x2EC);
PON_SIZE(hkPoolMemory, 0x4340);

// ---- SX2BaseSystem ------------------------------------------------------------------------
s32 SX2BaseSystem_Init();   // 0x000FAE92: returns 0 (HK_SUCCESS)
s32 SX2BaseSystem_Quit();   // 0x000FA8DD: returns 0
