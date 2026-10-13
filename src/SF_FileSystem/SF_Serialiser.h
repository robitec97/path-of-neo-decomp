// SF_Serialiser.h - streams and the serialiser of Z:\M3\Code\SF_FileSystem\SF_Serialiser.cpp
// (0x00117B53-0x001189A5).
//
// Class names are original (RTTI): sfFileBase, sfFileDataBlock, sfStream,
// sfStreamBinary, sfStreamText, sfSerialiser, sfFile_SXSystem; sfFileHeader
// and its SetFileIdentifier are named by a RIMTRACE message, sfStreamText::Label
// by another. All other member names are descriptive (hypotheses).
//
// How it fits together (observed):
//   * sfFileBase is the file interface (vftable 0x00288D14, another file);
//     sfFileDataBlock reads a memory block through it, sfFile_SXSystem
//     (SF_File_SXSystem.cpp) a disc/hard-disk file.
//   * sfStream serialises values through a file: sfStreamBinary copies the raw
//     bytes, sfStreamText writes "%d " / "%f " text with labels, braces around
//     blocks and indented lines, and parses it back. Whether a stream reads or
//     writes comes from bit 0 of the file's mode. A stream can double-buffer
//     the file in 0xC800-byte chunks, but its constructor always switches the
//     buffering off (m_buffered = false), so the buffered code is dead in this
//     build.
//   * sfSerialiser owns a stream (binary or text) and optionally the file;
//     its helpers write "Label value newline" and are what the game calls.
//   * sfFileHeader is a 0x38-byte file header ("SHINY", "BIN"/"TXT", file id,
//     version, date, time and machine name).
#pragma once
#include <pon/pon.h>

// ---- sfFileBase (another file; only declared) -------------------------------------
// Slots whose base implementation is shared trivial code are not pure; their
// addresses are given for reference.
class sfFileBase {
public:
    virtual ~sfFileBase();                                // 0: out of line 0x000A8DAC (deleting 0x000A8D8F)
    virtual bool Open(const char* name, int mode) = 0;    // 1
    virtual bool Close() = 0;                             // 2
    virtual bool IsOpen();                                // 3: base 0x00018760 (false)
    virtual int Read(void* data, int size) = 0;           // 4
    virtual int Write(const void* data, int size) = 0;    // 5
    virtual void Flush();                                 // 6: base 0x00023ECD (empty)
    virtual int Seek(int offset, int origin) = 0;         // 7
    virtual int GetLength() = 0;                          // 8
    virtual bool IsEOF();                                 // 9: base 0x000A8D8C (true)
    virtual void vf10();                                  // 10: base empty
    virtual int Tell() = 0;                               // 11
    virtual void vf12(int);                               // 12: base 0x0016F10B (empty)
    virtual int GetFileType();                            // 13: base 0x000187A3 (0); data block 3
    virtual int GetMode();                                // 14: base 0; bit 0 = read, 1 = write, 2 = binary
    virtual u8* GetCurrentData();                         // 15: base 0; data block: data + position
    virtual int vf16();                                   // 16: base 0
};

// Open modes seen in callers (0x00118922, constants at 0x002A0B30..): read = 1,
// write = 2, binary = 4 (hypothesis: text = 8).
enum {
    SF_MODE_READ = 1,
    SF_MODE_WRITE = 2,
    SF_MODE_BINARY = 4,
};

// SF_File_SXSystem.cpp; only the constructor is used here (0x00154D07).
// Its overrides (vftable 0x002ABC74) live in that file and are only declared.
class sfFile_SXSystem : public sfFileBase {
public:
    sfFile_SXSystem();
    virtual ~sfFile_SXSystem();                           // 0: 0x00154ED8 (deleting)
    virtual bool Open(const char* name, int mode);        // 1: 0x00154D61
    virtual bool Close();                                 // 2: 0x00154DDF
    virtual bool IsOpen();                                // 3: 0x0011818F (shared with sfSerialiser::IsReading)
    virtual int Read(void* data, int size);               // 4: 0x00154E08
    virtual int Write(const void* data, int size);        // 5: 0x00154E3B
    virtual int Seek(int offset, int origin);             // 7: 0x00154E57
    virtual int GetLength();                              // 8: 0x00154E6E
    virtual int Tell();                                   // 11: 0x000187A3
    virtual int GetMode();                                // 14: 0x00154E95
    void* m_handle;        // 0x04: 0x14-byte handle record (its +4: open flag)
};
PON_SIZE(sfFile_SXSystem, 8);

// ---- sfFileDataBlock: a file in memory (vftable 0x002A0B4C) --------------------------
class sfFileDataBlock : public sfFileBase {
public:
    sfFileDataBlock();                                    // 0x00117B53
    // ~sfFileDataBlock is empty: the deleting destructor 0x00117B94 calls ~sfFileBase.
    virtual ~sfFileDataBlock() {}
    virtual bool Open(const char* name, int mode);        // 1: 0x000FA16F (false; shared code, another file)
    virtual bool Close();                                 // 2: 0x00117BCE
    virtual bool IsOpen();                                // 3: 0x00117B6A
    virtual int Read(void* data, int size);               // 4: 0x00117BE1
    virtual int Write(const void* data, int size);        // 5: 0x00117BDC (always 0)
    virtual int Seek(int offset, int origin);             // 7: 0x00117C20
    virtual int GetLength();                              // 8: 0x00162F17 (m_size; shared code, another file)
    virtual bool IsEOF();                                 // 9: 0x00117B73
    virtual int Tell();                                   // 11: 0x00117B81
    virtual int GetFileType();                            // 13: 0x00117B89 (3)
    virtual int GetMode();                                // 14: 0x00117B85
    virtual u8* GetCurrentData();                         // 15: 0x00117B8D
    virtual bool Open(u8* data, int size, int mode);      // 17: 0x00117BB0

    u8* m_data;            // 0x04
    s32 m_size;            // 0x08
    s32 m_pos;             // 0x0C
    s32 m_mode;            // 0x10
};
PON_SIZE(sfFileDataBlock, 0x14);

// ---- sfStream (vftable 0x002A0C14) ----------------------------------------------------
// One chunk buffer of a buffered stream (12 bytes). Its constructor is shared
// code at 0x00066A8B (zeroes three words), passed to the vector constructor
// iterator by sfStream's constructor.
struct sfStreamBuffer {
    u8* data;              // 0x00: 0xC800 bytes
    s32 size;              // 0x04: bytes held (reading: -1 after a failed refill)
    s32 pos;               // 0x08: read position
};
PON_SIZE(sfStreamBuffer, 12);

enum { SF_STREAM_CHUNK = 0xC800 };

class sfStream {
public:
    // `unused` is passed through from sfSerialiser (callers pass e.g. 1) but
    // not read (hypothesis: a "buffered" request the constructor overrides).
    sfStream(sfFileBase* file, int type, int unused);     // 0x001181C6
    virtual ~sfStream();                                  // 0: 0x00118292 (deleting 0x00118891)
    // Value serialisers; the return value is the stream's byte/character count.
    virtual int SerialiseColour(f32* v) = 0;              // 1: 4 floats ("Color: " in 0x000A897D)
    virtual int SerialiseFloat4b(f32* v) = 0;             // 2: 4 floats
    virtual int SerialiseFloat4c(f32* v) = 0;             // 3: 4 floats
    virtual int SerialiseVec3(f32* v) = 0;                // 4: 3 floats
    virtual int SerialiseVec2(f32* v) = 0;                // 5: 2 floats
    virtual int SerialiseFloat(f32* v) = 0;               // 6
    virtual int SerialiseInt(s32* v) = 0;                 // 7: ("Version: ", "NumAvailOverlays:")
    virtual int SerialiseU32(u32* v) = 0;                 // 8: ("Flags: ", "CRC: ")
    virtual int SerialiseS16(s16* v) = 0;                 // 9
    virtual int SerialiseU16(u16* v) = 0;                 // 10: ("TextureIndex: ")
    virtual int SerialiseS8(s8* v) = 0;                   // 11
    virtual int SerialiseU8(u8* v) = 0;                   // 12
    virtual int SerialiseBool(bool* v) = 0;               // 13: 1 byte in binary; the text stream treats it as an int
    virtual void BeginBlock(const char* name);            // 14: 0x0016F10B (empty, shared code)
    virtual void EndBlock(const char* name);              // 15: 0x0016F10B
    virtual void Label(const char* label);                // 16: 0x0016F10B
    virtual void NewLine();                               // 17: 0x00023ECD (empty, shared code)
    virtual int Serialise(void* data, int size);          // 18: 0x001183CE
    virtual void FillBuffer(int index);                   // 19: 0x00117C70
    virtual void FlushBuffer(int index);                  // 20: 0x00117CD7
    virtual void Flush();                                 // 21: 0x00117CC4

    int Read(void* data, int size);                       // 0x001182B4
    int Write(const void* data, int size);                // 0x00118348
    // The scalar deleting destructor (vftable slot 0, compiler-generated). Clang
    // emits only a trap for it because sfStream is abstract, so it is spelled out.
    void* ScalarDeletingDestructor(u32 flags);            // 0x00118891

    u8 m_isReading;                  // 0x04: bool
    sfFileBase* m_file;              // 0x08
    s32 m_type;                      // 0x0C: 0 binary, 1 text
    sfStreamBuffer m_buffers[2];     // 0x10
    s32 m_current;                   // 0x28: buffer being read or written
    s32 m_chunks;                    // 0x2C: chunks read from the file so far
    u8 m_buffered;                   // 0x30: bool
};
PON_SIZE(sfStream, 0x34);
PON_OFFSET(sfStream, m_file, 0x08);
PON_OFFSET(sfStream, m_buffers, 0x10);
PON_OFFSET(sfStream, m_current, 0x28);
PON_OFFSET(sfStream, m_buffered, 0x30);

// ---- sfStreamBinary (vftable 0x002A0C74) ------------------------------------------------
class sfStreamBinary : public sfStream {
public:
    sfStreamBinary(sfFileBase* file, int unused);         // 0x001183DE
    virtual ~sfStreamBinary();                            // 0x001188C9 (deleting 0x001188AD)
    virtual int SerialiseColour(f32* v);                  // 1: 0x00117D48
    virtual int SerialiseFloat4b(f32* v);                 // 2: = 0x00117D48 (identical code folded)
    virtual int SerialiseFloat4c(f32* v);                 // 3: = 0x00117D48
    virtual int SerialiseVec3(f32* v);                    // 4: 0x00117D3A
    virtual int SerialiseVec2(f32* v);                    // 5: 0x00117D2C
    virtual int SerialiseFloat(f32* v);                   // 6: 0x00117D1E
    virtual int SerialiseInt(s32* v);                     // 7: = 0x00117D1E
    virtual int SerialiseU32(u32* v);                     // 8: = 0x00117D1E
    virtual int SerialiseS16(s16* v);                     // 9: 0x00117D10
    virtual int SerialiseU16(u16* v);                     // 10: = 0x00117D10
    virtual int SerialiseS8(s8* v);                       // 11: 0x00117D02
    virtual int SerialiseU8(u8* v);                       // 12: = 0x00117D02
    virtual int SerialiseBool(bool* v);                   // 13: = 0x00117D02
};
PON_SIZE(sfStreamBinary, 0x34);

// ---- sfStreamText (vftable 0x002A0CD4) ----------------------------------------------------
class sfStreamText : public sfStream {
public:
    sfStreamText(sfFileBase* file, int unused);           // 0x001183FC
    virtual ~sfStreamText();                              // = 0x001188C9 (deleting = 0x001188AD)
    virtual int SerialiseColour(f32* v);                  // 1: 0x00118124
    virtual int SerialiseFloat4b(f32* v);                 // 2: = 0x00118124
    virtual int SerialiseFloat4c(f32* v);                 // 3: = 0x00118124
    virtual int SerialiseVec3(f32* v);                    // 4: 0x001180F3
    virtual int SerialiseVec2(f32* v);                    // 5: 0x001180CF
    virtual int SerialiseFloat(f32* v);                   // 6: 0x00118162
    virtual int SerialiseInt(s32* v);                     // 7: 0x001180A0
    virtual int SerialiseU32(u32* v);                     // 8: = 0x001180A0
    virtual int SerialiseS16(s16* v);                     // 9: 0x0011806D
    virtual int SerialiseU16(u16* v);                     // 10: 0x0011803A
    virtual int SerialiseS8(s8* v);                       // 11: 0x00118009
    virtual int SerialiseU8(u8* v);                       // 12: 0x00117FD8
    virtual int SerialiseBool(bool* v);                   // 13: = 0x001180A0 (4 bytes through the pointer)
    virtual void BeginBlock(const char* name);            // 14: 0x00117E9D
    virtual void EndBlock(const char* name);              // 15: 0x00117ED1
    virtual void Label(const char* label);                // 16: 0x00117F05
    virtual void NewLine();                               // 17: 0x00117F6D
    virtual int Serialise(void* data, int size);          // 18: 0x0011841E

    int WriteInt(int value);                              // 0x00117D56
    int WriteFloat(f32 value);                            // 0x00117D99
    int ReadInt(int* value);                              // 0x00117DE1
    int ReadFloat(f32* value);                            // 0x00117E42

    s32 m_indent;          // 0x34: tabs after each line break
};
PON_SIZE(sfStreamText, 0x38);

// ---- sfSerialiser (vftable 0x002A0D30) -----------------------------------------------------
class sfSerialiser {
public:
    sfSerialiser(sfFileBase* file, int type, int unused);                // 0x001188CE
    sfSerialiser(const char* name, int write, int type, int unused);     // 0x00118922: opens an sfFile_SXSystem
    virtual ~sfSerialiser();                                             // 0x00118432 (deleting 0x00118906)

    void Init(sfFileBase* file, int type, int unused);   // 0x0011861F: type 1 = text, else binary
    void BeginBlock(const char* name);                   // 0x0011817F
    void EndBlock(const char* name);                     // 0x00118187
    u8 IsReading();                                      // 0x0011818F: the flag byte as stored (shared with sfFile_SXSystem::IsOpen)
    bool IsWriting();                                    // 0x00118196
    bool IsText();                                       // 0x00118610
    // Label (when not NULL), value, line break.
    int Serialise(u16* v, const char* label);            // 0x0011845F
    int Serialise(u32* v, const char* label);            // 0x0011849C
    int Serialise(s32* v, const char* label);            // 0x001184D9
    int Serialise(f32* v, const char* label);            // 0x00118516
    int SerialiseVec3(f32* v, const char* label);        // 0x00118553
    int SerialiseColour(f32* v, const char* label);      // 0x00118590
    int Serialise(void* data, int size, const char* label);   // 0x001185CD

    sfStream* m_stream;    // 0x04
    sfFileBase* m_file;    // 0x08
    char m_name[0x40];     // 0x0C: cleared by the file constructor only (use unknown)
    u8 m_ownsFile;         // 0x4C: bool; the file was opened here and is deleted with the serialiser
};
PON_SIZE(sfSerialiser, 0x50);
PON_OFFSET(sfSerialiser, m_ownsFile, 0x4C);

// ---- sfFileHeader (0x38 bytes) ---------------------------------------------------------------
class sfFileHeader {
public:
    sfFileHeader();                                      // 0x001181A4
    void SetFileIdentifier(const char* id);              // 0x001186A9
    void Serialise(sfSerialiser* s);                     // 0x001186F6

    char m_id[0x21];           // 0x00: blank padded, NUL at 0x20 (SetFileIdentifier puts one at 0x1F)
    char m_machineName[0x11];  // 0x21: blank padded, NUL at 0x31
    s32 m_version;             // 0x34
};
PON_SIZE(sfFileHeader, 0x38);
PON_OFFSET(sfFileHeader, m_machineName, 0x21);
PON_OFFSET(sfFileHeader, m_version, 0x34);
