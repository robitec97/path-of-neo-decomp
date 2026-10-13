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

// Library wrappers with a 4 KB buffer.
class hkBufferedStreamReader : public hkStreamReader {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkBufferedStreamReader(hkStreamReader* reader, int bufferSize);   // 0x00184930
    u8 m_08[0x24 - 0x08];
};
class hkBufferedStreamWriter : public hkStreamWriter {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_STREAM)
    hkBufferedStreamWriter(hkStreamWriter* writer, int bufferSize);   // 0x00184CA0
    u8 m_08[0x1C - 0x08];
};

// An output stream on a writer (library: constructor 0x001844C0 takes a
// reference to the writer, destructor 0x00184290).
class hkOstream : public hkReferencedObject {
public:
    hkOstream(hkStreamWriter* writer);
    ~hkOstream();
    hkStreamWriter* m_writer;   // 0x08
};
PON_SIZE(hkOstream, 0x0C);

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

class hkError : public hkReferencedObject {};

// The game's error handler (SX2PhysicsError, vftable 0x0029F814; another file).
class SX2PhysicsError : public hkError {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    SX2PhysicsError();   // 0x0010A6AA
};

// The memory manager Havok runs on (library: 0x4340 bytes, constructor
// 0x00183180, vftable 0x002B045C).
class hkPoolMemory : public hkMemory {
public:
    hkPoolMemory();
    u8 m_04[0x4340 - 4];
};

// ---- SX2BaseSystem ------------------------------------------------------------------------
s32 SX2BaseSystem_Init();   // 0x000FAE92: returns 0 (HK_SUCCESS)
s32 SX2BaseSystem_Quit();   // 0x000FA8DD: returns 0
