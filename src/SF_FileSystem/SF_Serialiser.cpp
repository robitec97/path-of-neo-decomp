// SF_Serialiser.cpp - Z:\M3\Code\SF_FileSystem\SF_Serialiser.cpp (0x00117B53-0x001189A5):
// the memory file sfFileDataBlock, the streams sfStream / sfStreamBinary /
// sfStreamText, sfSerialiser and sfFileHeader. See SF_Serialiser.h.
//
// Placement (observed): the __FILE__ string is used at 0x001181C6, 0x0011861F and
// 0x00118922. The .rdata of the unit is one run: sfFileDataBlock's vftable
// (0x002A0B4C), "%d ", "%f ", "{ ", "} ", the Label() message, the __FILE__
// string, the sfStream/sfStreamBinary/sfStreamText/sfSerialiser vftables and
// the sfFileHeader strings, followed by gameRimDialogLoader.cpp's strings. The
// code starts right after the SUTree code (0x00117B52) and ends before
// 0x001189A6, which belongs to gameRimDialogLoader.cpp (it deletes that file's
// singleton 0x0030F770).
//
// Flags declared bool in the original are u8 here: MSVC tests whole bytes,
// clang would test bit 0 of a bool.
#include "SF_Serialiser.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

#define SF_SERIALISER_FILE "Z:\\M3\\Code\\SF_FileSystem\\SF_Serialiser.cpp"   // __FILE__ of the original

extern "C" {
int sprintf(char* buffer, const char* format, ...);                  // 0x001FA2C8
int isspace(int c);                                                   // 0x001FA9CD
long strtol(const char* s, char** end, int base);                    // 0x001FC499 (config/symbols.d)
double atof(const char* s);                                           // 0x001FAA24 (config/symbols.d)
int memcmp(const void* a, const void* b, unsigned int size);         // 0x001FB050
}

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// MSVC's `vector constructor iterator` (runtime helper, stdcall) and the
// 12-byte constructor it is given (shared code: zeroes three words).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void ZeroThreeWords_00066A8B();
PON_REF(0x00066A8B, &ZeroThreeWords_00066A8B);

// Deletes through the virtual destructor and clears the pointer (a template
// instance shared with SU_DataSet.cpp's records; name descriptive).
void SafeDeleteStream_00114D44(sfStream*& stream);
PON_REF(0x00114D44, &SafeDeleteStream_00114D44);

// The date snapshot of RimTrace.cpp (0x00117326 / 0x00117343), declared as there.
struct SysDateTime {
    s32 day;         // 0x00
    s32 dayOfWeek;   // 0x04
    s32 month;       // 0x08
    s32 year;        // 0x0C
    s32 hour;        // 0x10
    s32 minute;      // 0x14
    s32 second;      // 0x18
    SysDateTime();
};
void SysDateTime_GetSystemTime(SysDateTime* out);

// ---- test fixtures ----------------------------------------------------------------
// "getlen": the original pushes ESI/EDI before the indirect GetLength call
// (0x00162F17 when the file is a data block); the harness counts them as its
// arguments, but GetLength takes none.
// PON_FIXTURE getlen: argmask=0x00162F17:0:0 argmask=0x00162F17:1:0
// "block": `this` is an sfFileDataBlock over 0x4D000000.
// PON_FIXTURE block: poke=0x4F000100:0x002A0B4C poke=0x4F000104:0x4D000000 poke=0x4F000110:{5|6}
// "file": an sfFileDataBlock at 0x4E000000 (the stream's file) holding text at 0x4D000000.
// PON_FIXTURE file: poke=0x4E000000:0x002A0B4C poke=0x4E000004:0x4D000000 poke=0x4E000008:{0|12|23}
// PON_FIXTURE file: poke=0x4E00000C:0 poke=0x4E000010:{5|6} poke=0x4D000000:0x32342020 poke=0x4D000004:0x322E3120
// PON_FIXTURE file: poke=0x4D000008:0x200A0D35 poke=0x4D00000C:0x7820332D poke=0x4D000010:0x00002020
// "stream": `this` is a stream on that file with buffers at 0x4C000000 / 0x4C010000.
// PON_FIXTURE stream: use=file poke=0x4F000108:0x4E000000 poke=0x4F000110:0x4C000000 poke=0x4F00011C:0x4C010000
// "tw": a text stream writing into buffer 0 (buffered; Serialise runs for real, so
// the text lands in 0x4C000000).
// PON_FIXTURE tw: use=file execute=0x0011841E
// PON_FIXTURE tw: poke=0x4F000100:0x002A0CD4 poke=0x4F000104:0 poke=0x4F000108:0x4E000000 poke=0x4F00010C:1
// PON_FIXTURE tw: poke=0x4F000110:0x4C000000 poke=0x4F000114:{0|3} poke=0x4F000118:0 poke=0x4F00011C:0x4C010000
// PON_FIXTURE tw: poke=0x4F000120:0 poke=0x4F000124:0 poke=0x4F000128:0 poke=0x4F00012C:0 poke=0x4F000130:1
// PON_FIXTURE tw: poke=0x4F000134:{0|1|2}
// "tr": a text stream reading "12 -7 255 2.5 Pos: { x } 0x1F\t-0.75\n9 " from buffer 0
// (0, 6, 12 or 40 bytes of it), refilled from the file when it runs out.
// PON_FIXTURE tr: use=file execute=0x0011841E
// PON_FIXTURE tr: poke=0x4F000100:0x002A0CD4 poke=0x4F000104:1 poke=0x4F000108:0x4E000000 poke=0x4F00010C:1
// PON_FIXTURE tr: poke=0x4F000110:0x4C000000 poke=0x4F000114:{0|6|12|40} poke=0x4F000118:{0|3} poke=0x4F00011C:0x4C010000
// PON_FIXTURE tr: poke=0x4F000120:0 poke=0x4F000124:0 poke=0x4F000128:0 poke=0x4F00012C:{0|1} poke=0x4F000130:1
// PON_FIXTURE tr: poke=0x4F000134:{0|1} poke=0x4C000000:0x2D203231 poke=0x4C000004:0x35322037 poke=0x4C000008:0x2E322035
// PON_FIXTURE tr: poke=0x4C00000C:0x6F502035 poke=0x4C000010:0x7B203A73 poke=0x4C000014:0x7D207820
// PON_FIXTURE tr: poke=0x4C000018:0x31783020 poke=0x4C00001C:0x302D0946 poke=0x4C000020:0x0A35372E
// PON_FIXTURE tr: poke=0x4C000024:0x00002039
// "trw": either of them.
// PON_FIXTURE trw: use=file execute=0x0011841E
// PON_FIXTURE trw: poke=0x4F000100:0x002A0CD4 poke=0x4F000104:{0|1} poke=0x4F000108:0x4E000000 poke=0x4F00010C:1
// PON_FIXTURE trw: poke=0x4F000110:0x4C000000 poke=0x4F000114:{0|6|12|40} poke=0x4F000118:{0|3} poke=0x4F00011C:0x4C010000
// PON_FIXTURE trw: poke=0x4F000120:0 poke=0x4F000124:0 poke=0x4F000128:0 poke=0x4F00012C:{0|1} poke=0x4F000130:1
// PON_FIXTURE trw: poke=0x4F000134:{0|1} poke=0x4C000000:0x2D203231 poke=0x4C000004:0x35322037 poke=0x4C000008:0x2E322035
// PON_FIXTURE trw: poke=0x4C00000C:0x6F502035 poke=0x4C000010:0x7B203A73 poke=0x4C000014:0x7D207820
// PON_FIXTURE trw: poke=0x4C000018:0x31783020 poke=0x4C00001C:0x302D0946 poke=0x4C000020:0x0A35372E
// PON_FIXTURE trw: poke=0x4C000024:0x00002039

// =====================================================================================
// sfFileDataBlock
// =====================================================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00117B53) sfFileDataBlock::sfFileDataBlock() {
    m_data = NULL;
    m_size = 0;
    m_pos = 0;
    m_mode = 0;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000104:{0|0x4D000000|1}
PON_FUNC(0x00117B6A) bool sfFileDataBlock::IsOpen() {
    return m_data != NULL;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F000108:{0|5|-3|0x7FFFFFFF} poke=0x4F00010C:{0|5|6|-1|0x80000000}
PON_FUNC(0x00117B73) bool sfFileDataBlock::IsEOF() {
    return m_pos >= m_size;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x00117B81) int sfFileDataBlock::Tell() {
    return m_pos;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x00117B85) int sfFileDataBlock::GetMode() {
    return m_mode;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x00117B89) int sfFileDataBlock::GetFileType() {
    return 3;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00117B8D) u8* sfFileDataBlock::GetCurrentData() {
    return m_data + m_pos;
}

// PON_TEST: conv=thiscall args=ptr,int,{1|5|6} ret=bool
PON_FUNC(0x00117BB0) bool sfFileDataBlock::Open(u8* data, int size, int mode) {
    m_pos = 0;
    m_data = data;
    m_size = size;
    m_mode = mode;
    return true;
}

// PON_TEST: conv=thiscall ret=bool
PON_FUNC(0x00117BCE) bool sfFileDataBlock::Close() {
    m_data = NULL;
    m_size = 0;
    m_pos = 0;
    return true;
}

// Read only.
// PON_TEST: conv=thiscall args=ptr,int ret=int
PON_FUNC(0x00117BDC) int sfFileDataBlock::Write(const void* data, int size) {
    return 0;
}

// PON_TEST: conv=thiscall args=ptr,{0|1|4|50} ret=int use=block execute=0x00117B73
// PON_TEST: poke=0x4F000108:{10|100} poke=0x4F00010C:{0|3|10}
PON_FUNC(0x00117BE1) int sfFileDataBlock::Read(void* data, int size) {
    if (IsEOF())
        return 0;
    int available = m_size - m_pos;
    if (available < size)
        size = available;
    memcpy(data, m_data + m_pos, size);
    m_pos += size;
    return size;
}

// origin 0: from the current position, 1: back from the end, 2: absolute. The
// position is clamped to [0, size]. Nothing moves once the end is reached.
// PON_TEST: conv=thiscall args={-5|0|5|200|-200},{0|1|2|3} ret=int use=block execute=0x00117B73
// PON_TEST: poke=0x4F000108:{0|10|100} poke=0x4F00010C:{0|5|100}
PON_FUNC(0x00117C20) int sfFileDataBlock::Seek(int offset, int origin) {
    if (IsEOF())
        return 0;
    switch (origin) {
    case 0:
        m_pos += offset;
        break;
    case 1:
        m_pos = m_size - offset;
        break;
    case 2:
        m_pos = offset;
        break;
    }
    int pos = m_pos;
    if (pos < 0)
        pos = 0;
    if (pos > m_size)
        pos = m_size;
    m_pos = pos;
    return pos;
}

// =====================================================================================
// sfStream
// =====================================================================================
// The buffered branch is dead in the game (m_buffered was just cleared), but a
// virtual call separates the store from the test. Its test reaches the branch
// with a "file" that aliases the stream: at this + 0x10 a fake vftable whose
// GetMode is 0x00162E74 (sets byte [ecx + 0x20] = this + 0x30, returns 0:
// writing), at this + 0x1C one whose GetMode is 0x000ED607 (sets dword
// [ecx + 0x14] = this + 0x30 to 1 or 6, returns 1: reading). Both run for real.
// PON_TEST: conv=thiscall args={0x40000100|0x4F000110|0x4F00011C},{0|1},int ret=ptr seeds=128
// PON_TEST: poke=0x40000100:0x002A0B4C poke=0x4F000110:0x4D000000 poke=0x4F00011C:0x4D000100
// PON_TEST: poke=0x4D000038:0x00162E74 poke=0x4D000020:0x00162F17 poke=0x4D000138:0x000ED607 poke=0x4D000120:0x00162F17
// PON_TEST: execute=0x00162E74,0x000ED607 stub=0x00162F17:{0|0xC800|0xC801|-1|0x20000} stub=0x00046D5B:ptr use=getlen
PON_FUNC(0x001181C6) sfStream::sfStream(sfFileBase* file, int type, int unused) {
    m_file = file;
    m_type = type;
    VectorConstructorIterator_00011087(m_buffers, sizeof(sfStreamBuffer), 2, (void*)&ZeroThreeWords_00066A8B);
    m_current = 0;
    m_chunks = 0;
    m_buffered = false;
    m_isReading = (m_file->GetMode() & SF_MODE_READ) != 0;
    if (m_buffered) {
        if (m_isReading) {
            m_buffers[0].data = (u8*)operator new(SF_STREAM_CHUNK, SF_SERIALISER_FILE, 0x92);
            sfStream::FillBuffer(0);
            if (file->GetLength() > SF_STREAM_CHUNK) {
                m_buffers[1].data = (u8*)operator new(SF_STREAM_CHUNK, SF_SERIALISER_FILE, 0x98);
                sfStream::FillBuffer(1);
            }
        } else {
            m_buffers[0].data = (u8*)operator new(SF_STREAM_CHUNK, SF_SERIALISER_FILE, 0x9E);
            m_buffers[1].data = (u8*)operator new(SF_STREAM_CHUNK, SF_SERIALISER_FILE, 0x9F);
        }
    }
    m_current = 0;
}

// The buffers are freed without a NULL test (operator delete of a char array).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00118292) sfStream::~sfStream() {
    sfStream::Flush();
    operator delete(m_buffers[0].data);
    operator delete(m_buffers[1].data);
}

// MSVC's `scalar deleting destructor' of sfStream, written out (see the header).
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr
PON_FUNC(0x00118891) void* sfStream::ScalarDeletingDestructor(u32 flags) {
    this->sfStream::~sfStream();
    if (flags & 1)
        operator delete(this);
    return this;
}

// Reads the next chunk of the file into buffer `index`; a negative remainder
// marks the buffer with size -1.
// PON_TEST: conv=thiscall args={0|1} ret=void use=stream poke=0x4F00012C:{0|1|2|5|0x7FFFFFFF}
// PON_TEST: stub=0x00162F17:{0|100|0xC800|0xC801|0x19000|0x20000|-1|0x80000000} use=getlen
PON_FUNC(0x00117C70) void sfStream::FillBuffer(int index) {
    sfStreamBuffer* buffer = &m_buffers[index];
    m_chunks++;
    s32 length = m_file->GetLength();
    s32 done = (s32)((u32)m_chunks * SF_STREAM_CHUNK);   // wraps like the original imul
    s32 size;
    if (length > done) {
        size = SF_STREAM_CHUNK;
    } else {
        size = (s32)((u32)length + SF_STREAM_CHUNK - (u32)done);
        if (size < 0) {
            buffer->size = -1;
            buffer->pos = 0;
            return;
        }
    }
    buffer->size = m_file->Read(buffer->data, size);
    buffer->pos = 0;
}

// PON_TEST: conv=thiscall args={0|1} ret=void use=stream poke=0x4F000104:{0|1|2}
// PON_TEST: poke=0x4F000114:{0|5} poke=0x4F000120:{7|0xC800}
PON_FUNC(0x00117CD7) void sfStream::FlushBuffer(int index) {
    sfStreamBuffer* buffer = &m_buffers[index];
    if (!m_isReading)
        m_file->Write(buffer->data, buffer->size);
    buffer->size = 0;
    buffer->pos = 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002A0C74 poke=0x4F000130:{0|1|2} poke=0x4F000114:{-1|0|5}
PON_FUNC(0x00117CC4) void sfStream::Flush() {
    if (m_buffered && m_buffers[0].size > 0)
        FlushBuffer(0);
}

// Copies from the current buffer and switches buffers when it is used up,
// refilling the old one; stops when the next buffer is empty.
// PON_TEST: conv=thiscall args=ptr,{0|1|7|40|0xD000} ret=int seeds=256 use=stream execute=0x00117C70
// PON_TEST: poke=0x4F000100:0x002A0C74 poke=0x4F000130:{0|1|1|1} poke=0x4F000128:{0|1} poke=0x4F00012C:{0|1}
// PON_TEST: poke=0x4F000114:{0|8|20} poke=0x4F000118:{0|4|8} poke=0x4F000120:{0|16} poke=0x4F000124:{0|16}
// PON_TEST: poke=0x4E000008:{0|30|0xC900} poke=0x4E00000C:{0|10}
PON_FUNC(0x001182B4) int sfStream::Read(void* data, int size) {
    if (!m_buffered)
        return m_file->Read(data, size);
    int left = size;
    while (left > 0) {
        sfStreamBuffer* buffer = &m_buffers[m_current];
        if (buffer->pos < buffer->size) {
            int n = buffer->size - buffer->pos;
            if (n > left)
                n = left;
            memcpy((u8*)data + (size - left), buffer->data + buffer->pos, n);
            buffer->pos += n;
            left -= n;
        } else {
            FillBuffer(m_current);
            m_current = !m_current;
            if (m_buffers[m_current].size <= 0)
                break;
        }
    }
    return size - left;
}

// Appends to the current buffer; a full buffer is written out, but always
// buffer 0 (as in the original). With buffer 1 current and full this would
// loop for ever, so the test keeps buffer 1 small.
// PON_TEST: conv=thiscall args=ptr,{0|5|0x20} ret=int seeds=256 use=stream execute=0x00117CD7
// PON_TEST: poke=0x4F000100:0x002A0C74 poke=0x4F000104:{0|1} poke=0x4F000130:{0|1|1|1} poke=0x4F000128:{0|1}
// PON_TEST: poke=0x4F000114:{0|10|0xC7F0|0xC800} poke=0x4F000120:{0|0x10}
PON_FUNC(0x00118348) int sfStream::Write(const void* data, int size) {
    if (!m_buffered)
        return m_file->Write(data, size);
    int left = size;
    sfStreamBuffer* buffer = &m_buffers[m_current];
    while (left > 0) {
        if (buffer->size >= SF_STREAM_CHUNK)
            FlushBuffer(0);
        int n = SF_STREAM_CHUNK - buffer->size;
        if (n > left)
            n = left;
        memcpy(buffer->data + buffer->size, (const u8*)data + (size - left), n);
        left -= n;
        buffer->size += n;
    }
    return size - left;
}

// PON_TEST: conv=thiscall args=ptr,int ret=int poke=0x4F000104:{0|1|2}
PON_FUNC(0x001183CE) int sfStream::Serialise(void* data, int size) {
    if (m_isReading)
        return Read(data, size);
    return Write(data, size);
}

// =====================================================================================
// sfStreamBinary: every value is its raw bytes
// =====================================================================================
// PON_TEST: conv=thiscall args=ptr,int ret=ptr stub=0x001181C6:this
PON_FUNC(0x001183DE) sfStreamBinary::sfStreamBinary(sfFileBase* file, int unused) : sfStream(file, 0, unused) {
}

// Empty; MSVC stores no vptr and jumps to ~sfStream. ~sfStreamText is the same
// code (folded), and so are the two deleting destructors (0x001188AD).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001188C9) sfStreamBinary::~sfStreamBinary() {
}

// PON_FIXTURE bin: poke=0x4F000100:0x002A0C74
// PON_TEST: conv=thiscall args=ptr ret=int use=bin
PON_FUNC(0x00117D48) int sfStreamBinary::SerialiseColour(f32* v) {
    return Serialise(v, 16);
}

int sfStreamBinary::SerialiseFloat4b(f32* v) {   // folded into 0x00117D48
    return Serialise(v, 16);
}

int sfStreamBinary::SerialiseFloat4c(f32* v) {   // folded into 0x00117D48
    return Serialise(v, 16);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=bin
PON_FUNC(0x00117D3A) int sfStreamBinary::SerialiseVec3(f32* v) {
    return Serialise(v, 12);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=bin
PON_FUNC(0x00117D2C) int sfStreamBinary::SerialiseVec2(f32* v) {
    return Serialise(v, 8);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=bin
PON_FUNC(0x00117D1E) int sfStreamBinary::SerialiseFloat(f32* v) {
    return Serialise(v, 4);
}

int sfStreamBinary::SerialiseInt(s32* v) {   // folded into 0x00117D1E
    return Serialise(v, 4);
}

int sfStreamBinary::SerialiseU32(u32* v) {   // folded into 0x00117D1E
    return Serialise(v, 4);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=bin
PON_FUNC(0x00117D10) int sfStreamBinary::SerialiseS16(s16* v) {
    return Serialise(v, 2);
}

int sfStreamBinary::SerialiseU16(u16* v) {   // folded into 0x00117D10
    return Serialise(v, 2);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=bin
PON_FUNC(0x00117D02) int sfStreamBinary::SerialiseS8(s8* v) {
    return Serialise(v, 1);
}

int sfStreamBinary::SerialiseU8(u8* v) {   // folded into 0x00117D02
    return Serialise(v, 1);
}

int sfStreamBinary::SerialiseBool(bool* v) {   // folded into 0x00117D02
    return Serialise(v, 1);
}

// =====================================================================================
// sfStreamText: "%d " / "%f " values, labels, braces and indented lines
// =====================================================================================
// PON_TEST: conv=thiscall args=ptr,int ret=ptr stub=0x001181C6:this
PON_FUNC(0x001183FC) sfStreamText::sfStreamText(sfFileBase* file, int unused) : sfStream(file, 1, unused) {
    m_indent = 0;
}

sfStreamText::~sfStreamText() {   // folded into 0x001188C9
}

// At most 256 bytes at a time (the size of the text helpers' buffers).
// PON_TEST: conv=thiscall args=ptr,{0|0x100|0x101|-1|0x7FFFFFFF} ret=int
PON_FUNC(0x0011841E) int sfStreamText::Serialise(void* data, int size) {
    if (size > 0x100)
        return 0;
    return sfStream::Serialise(data, size);
}

// sprintf runs for real: the text goes through Serialise into the buffer.
// PON_TEST: conv=thiscall args={0|1|-7|0x7FFFFFFF|0x80000000|12345} ret=int use=tw execute=0x001FA2C8
PON_FUNC(0x00117D56) int sfStreamText::WriteInt(int value) {
    char buffer[256];
    sprintf(buffer, "%d ", value);
    return Serialise(buffer, strlen(buffer));
}

// The CRT's "%f" formatting cannot run here (its conversion pointers are set up by
// _cinit), so the sprintf stub writes the text: "2.5 ", "-1.5 " or "    ".
// PON_TEST: conv=thiscall args=float ret=int use=tw
// PON_TEST: out=0x001FA2C8:0@0:{0x20352E32|0x352E312D|0x20202020} out=0x001FA2C8:0@4:{0|0x00000020|0}
PON_FUNC(0x00117D99) int sfStreamText::WriteFloat(f32 value) {
    char buffer[256];
    sprintf(buffer, "%f ", (f64)value);
    return Serialise(buffer, strlen(buffer));
}

// Reads characters up to and including a white-space character (or until a
// read fails) and converts them with strtol (base 0: decimal, 0x hex, 0 octal).
// Returns the number of characters consumed.
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 use=tr execute=0x001FC499
PON_FUNC(0x00117DE1) int sfStreamText::ReadInt(int* value) {
    char buffer[256];
    int count = 0;
    char* c;
    int read;
    do {
        c = &buffer[count];
        read = Serialise(c, 1);
        count++;
    } while (!isspace(*c) && read > 0);
    buffer[count] = 0;
    *value = strtol(buffer, NULL, 0);
    return count;
}

// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 use=tr
PON_FUNC(0x00117E42) int sfStreamText::ReadFloat(f32* value) {
    char buffer[256];
    int count = 0;
    char* c;
    int read;
    do {
        c = &buffer[count];
        read = Serialise(c, 1);
        count++;
    } while (!isspace(*c) && read > 0);
    buffer[count] = 0;
    *value = (f32)atof(buffer);
    return count;
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void use=tw poke=0x40000100:0x67616C66
PON_FUNC(0x00117E9D) void sfStreamText::BeginBlock(const char* name) {
    NewLine();
    Label("{ ");
    if (name != NULL)
        Label(name);
    m_indent++;
    NewLine();
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void use=tw poke=0x40000100:0x67616C66
PON_FUNC(0x00117ED1) void sfStreamText::EndBlock(const char* name) {
    m_indent--;
    NewLine();
    Label("} ");
    if (name != NULL)
        Label(name);
    NewLine();
}

// Writing: the label text. Reading: reads as many characters and complains
// when they differ (the read text is not terminated for the message).
// PON_TEST: conv=thiscall args=str:12|Pos:|-7|x ret=void use=trw
PON_FUNC(0x00117F05) void sfStreamText::Label(const char* label) {
    char buffer[256];
    int length = strlen(label);
    if (m_isReading) {
        Serialise(buffer, length);
        if (memcmp(label, buffer, length) != 0)
            RimTrace("sfStreamText::Label() \n Read label %s\n Expected label %s", buffer, label);
    } else {
        Serialise((void*)label, length);
    }
}

// "\r\n" and one tab per indentation level.
// PON_TEST: conv=thiscall ret=void use=tw poke=0x4F000134:{-1|0|1|3|9}
PON_FUNC(0x00117F6D) void sfStreamText::NewLine() {
    char buffer[256];
    buffer[0] = '\r';
    buffer[1] = '\n';
    int i;
    for (i = 0; i < m_indent; i++)
        buffer[2 + i] = '\t';
    buffer[2 + i] = 0;
    Serialise(buffer, strlen(buffer));
}

// ---- values: one number each, read back with ReadInt ----------------------------------
// PON_FIXTURE num: conv=thiscall args=ptr ret=int seeds=128 use=trw execute=0x00117DE1,0x00117D56,0x001FC499,0x001FA2C8
// PON_FIXTURE num: poke=0x40000100:{0|0xFFFFFF85|0x12345678}

// PON_TEST: use=num
PON_FUNC(0x00117FD8) int sfStreamText::SerialiseU8(u8* v) {
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *v = (u8)value;
        return n;
    }
    return WriteInt(*v);
}

// PON_TEST: use=num
PON_FUNC(0x00118009) int sfStreamText::SerialiseS8(s8* v) {
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *v = (s8)value;
        return n;
    }
    return WriteInt(*v);
}

// PON_TEST: use=num
PON_FUNC(0x0011803A) int sfStreamText::SerialiseU16(u16* v) {
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *v = (u16)value;
        return n;
    }
    return WriteInt(*v);
}

// PON_TEST: use=num
PON_FUNC(0x0011806D) int sfStreamText::SerialiseS16(s16* v) {
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *v = (s16)value;
        return n;
    }
    return WriteInt(*v);
}

// PON_TEST: use=num
PON_FUNC(0x001180A0) int sfStreamText::SerialiseInt(s32* v) {
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *v = value;
        return n;
    }
    return WriteInt(*v);
}

int sfStreamText::SerialiseU32(u32* v) {   // folded into 0x001180A0
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *v = value;
        return n;
    }
    return WriteInt(*v);
}

// Treats the bool as an int (writes four bytes when reading); folded into 0x001180A0.
int sfStreamText::SerialiseBool(bool* v) {
    if (m_isReading) {
        int value = 0;
        int n = ReadInt(&value);
        *(s32*)v = value;
        return n;
    }
    return WriteInt(*(s32*)v);
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x4F000104:{0|1|2} poke=0x40000100:{0|0x3FC00000|0xC2F70000}
PON_FUNC(0x00118162) int sfStreamText::SerialiseFloat(f32* v) {
    if (m_isReading)
        return ReadFloat(v);
    return WriteFloat(*v);
}

// PON_FIXTURE txt: poke=0x4F000100:0x002A0CD4
// PON_TEST: conv=thiscall args=ptr ret=int use=txt
PON_FUNC(0x001180CF) int sfStreamText::SerialiseVec2(f32* v) {
    int n = SerialiseFloat(&v[0]);
    return n + SerialiseFloat(&v[1]);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=txt
PON_FUNC(0x001180F3) int sfStreamText::SerialiseVec3(f32* v) {
    int n = SerialiseFloat(&v[0]);
    n += SerialiseFloat(&v[1]);
    return n + SerialiseFloat(&v[2]);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=txt
PON_FUNC(0x00118124) int sfStreamText::SerialiseColour(f32* v) {
    int n = SerialiseFloat(&v[0]);
    n += SerialiseFloat(&v[1]);
    n += SerialiseFloat(&v[2]);
    return n + SerialiseFloat(&v[3]);
}

int sfStreamText::SerialiseFloat4b(f32* v) {   // folded into 0x00118124
    int n = SerialiseFloat(&v[0]);
    n += SerialiseFloat(&v[1]);
    n += SerialiseFloat(&v[2]);
    return n + SerialiseFloat(&v[3]);
}

int sfStreamText::SerialiseFloat4c(f32* v) {   // folded into 0x00118124
    int n = SerialiseFloat(&v[0]);
    n += SerialiseFloat(&v[1]);
    n += SerialiseFloat(&v[2]);
    return n + SerialiseFloat(&v[3]);
}

// =====================================================================================
// sfSerialiser
// =====================================================================================
// "ser": `this` is a serialiser whose stream (0x4B000000) is a text stream.
// PON_FIXTURE ser: poke=0x4F000104:0x4B000000 poke=0x4B000000:{0x002A0CD4|0x002A0C74} poke=0x4B000004:{0|1|2}
// PON_FIXTURE ser: poke=0x4B00000C:{0|1|2}

// PON_TEST: conv=thiscall args=ptr,{0|1|2},int ret=void stub=0x00046D5B:{0|0x4A000000|0x4A000000}
PON_FUNC(0x0011861F) void sfSerialiser::Init(sfFileBase* file, int type, int unused) {
    m_file = file;
    if (type == 1)
        m_stream = new (SF_SERIALISER_FILE, 0x3CE) sfStreamText(file, unused);
    else
        m_stream = new (SF_SERIALISER_FILE, 0x3D3) sfStreamBinary(file, unused);
}

// PON_TEST: conv=thiscall args=ptr,{0|1},int ret=ptr
PON_FUNC(0x001188CE) sfSerialiser::sfSerialiser(sfFileBase* file, int type, int unused) {
    m_file = NULL;
    m_ownsFile = false;
    Init(file, type, unused);
    memset(m_name, 0, sizeof(m_name));
}

// Opens `name` with an sfFile_SXSystem for reading or writing (binary mode).
// The file is not tested for NULL before use: with a failed allocation the
// original calls through the word at address 0, which the test makes the
// sfFile_SXSystem vftable (a stub cannot guess how many bytes a garbage target pops).
// PON_TEST: conv=thiscall args=str:levels.bin,{0|1|2},{0|1},int ret=ptr
// PON_TEST: stub=0x00046D5B:{0|0x4A000000|0x4A000000|0x4A000000} poke=0x4A000000:0x002ABC74 poke=0x00000000:0x002ABC74
PON_FUNC(0x00118922) sfSerialiser::sfSerialiser(const char* name, int write, int type, int unused) {
    int mode = (write ? SF_MODE_WRITE : SF_MODE_READ) | SF_MODE_BINARY;
    sfFileBase* file = new (SF_SERIALISER_FILE, 0x305) sfFile_SXSystem;
    m_file = file;
    file->Open(name, mode);
    m_ownsFile = true;
    Init(m_file, type, unused);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4B000000} poke=0x4F000108:{0|0x4A000000}
// PON_TEST: poke=0x4F00014C:{0|1|2} poke=0x4A000000:0x002A0B4C
PON_FUNC(0x00118432) sfSerialiser::~sfSerialiser() {
    if (m_stream != NULL) {
        SafeDeleteStream_00114D44(m_stream);
        if (m_file != NULL && m_ownsFile)
            delete m_file;
    }
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void use=ser
PON_FUNC(0x0011817F) void sfSerialiser::BeginBlock(const char* name) {
    m_stream->BeginBlock(name);
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void use=ser
PON_FUNC(0x00118187) void sfSerialiser::EndBlock(const char* name) {
    m_stream->EndBlock(name);
}

// Returns the flag byte as stored (shared code: also sfFile_SXSystem::IsOpen).
// PON_TEST: conv=thiscall ret=bool use=ser
PON_FUNC(0x0011818F) u8 sfSerialiser::IsReading() {
    return m_stream->m_isReading;
}

// PON_TEST: conv=thiscall ret=bool use=ser
PON_FUNC(0x00118196) bool sfSerialiser::IsWriting() {
    return !m_stream->m_isReading;
}

// PON_TEST: conv=thiscall ret=bool use=ser
PON_FUNC(0x00118610) bool sfSerialiser::IsText() {
    return m_stream->m_type == 1;
}

// PON_FIXTURE wrap: conv=thiscall args=ptr,{0|0x40100100} ret=int use=ser poke=0x40100100:0x3A736F50
// PON_TEST: use=wrap
PON_FUNC(0x0011845F) int sfSerialiser::Serialise(u16* v, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->SerialiseU16(v);
        m_stream->NewLine();
        return n;
    }
    return m_stream->SerialiseU16(v);
}

// PON_TEST: use=wrap
PON_FUNC(0x0011849C) int sfSerialiser::Serialise(u32* v, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->SerialiseU32(v);
        m_stream->NewLine();
        return n;
    }
    return m_stream->SerialiseU32(v);
}

// PON_TEST: use=wrap
PON_FUNC(0x001184D9) int sfSerialiser::Serialise(s32* v, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->SerialiseInt(v);
        m_stream->NewLine();
        return n;
    }
    return m_stream->SerialiseInt(v);
}

// PON_TEST: use=wrap
PON_FUNC(0x00118516) int sfSerialiser::Serialise(f32* v, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->SerialiseFloat(v);
        m_stream->NewLine();
        return n;
    }
    return m_stream->SerialiseFloat(v);
}

// PON_TEST: use=wrap
PON_FUNC(0x00118553) int sfSerialiser::SerialiseVec3(f32* v, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->SerialiseVec3(v);
        m_stream->NewLine();
        return n;
    }
    return m_stream->SerialiseVec3(v);
}

// PON_TEST: use=wrap
PON_FUNC(0x00118590) int sfSerialiser::SerialiseColour(f32* v, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->SerialiseColour(v);
        m_stream->NewLine();
        return n;
    }
    return m_stream->SerialiseColour(v);
}

// PON_TEST: conv=thiscall args=ptr,int,{0|0x40200100} ret=int use=ser poke=0x40200100:0x3A736F50
PON_FUNC(0x001185CD) int sfSerialiser::Serialise(void* data, int size, const char* label) {
    if (label != NULL) {
        m_stream->Label(label);
        int n = m_stream->Serialise(data, size);
        m_stream->NewLine();
        return n;
    }
    return m_stream->Serialise(data, size);
}

// =====================================================================================
// sfFileHeader
// =====================================================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001181A4) sfFileHeader::sfFileHeader() {
    memset(m_id, ' ', 32);
    m_id[32] = 0;
    memset(m_machineName, ' ', 16);
    m_machineName[16] = 0;
}

// Copies at most 32 characters (the message says 16) and terminates at 31.
// PON_TEST: conv=thiscall args=str:LEVEL|ABCDEFGHIJKLMNOPQRSTUVWXYZ01234|ABCDEFGHIJKLMNOPQRSTUVWXYZ012345|ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789
// PON_TEST: ret=void
PON_FUNC(0x001186A9) void sfFileHeader::SetFileIdentifier(const char* id) {
    memset(m_id, ' ', 32);
    int length = strlen(id);
    if (length > 32)
        RimTrace("sfFileHeader::SetFileIdentifier() - ID %s too long. Only 16 chars allowed", id);
    memcpy(m_id, id, length < 32 ? length : 32);
    m_id[31] = 0;
}

// "SHINY", "BIN"/"TXT", the file id, version, date, time and machine name, each
// on its own line. Writing stamps the machine name "OC-MAJABURN" and the
// current date; the magic and type read back are not checked.
// The serialiser (argument, 0x40000100) has a buffered stream at 0x4B000000,
// binary or text, reading or writing; the stream methods run for real, so every
// field goes to or comes from buffer 0 (0x4C000000, which holds a binary header
// of 84 bytes, or 0x54 bytes of it are taken as already written). The date
// constructor runs for real; GetSystemTime's stub fills the date fields.
// PON_FIXTURE hdr: use=file poke=0x40000104:0x4B000000 poke=0x4B000000:{0x002A0C74|0x002A0C74|0x002A0CD4}
// PON_FIXTURE hdr: poke=0x4B000004:{0|1} poke=0x4B000008:0x4E000000 poke=0x4B00000C:{0|1} poke=0x4B000010:0x4C000000
// PON_FIXTURE hdr: poke=0x4B000014:{0|0x54} poke=0x4B000018:0 poke=0x4B00001C:0x4C010000 poke=0x4B000020:0
// PON_FIXTURE hdr: poke=0x4B000024:0 poke=0x4B000028:0 poke=0x4B00002C:0 poke=0x4B000030:1 poke=0x4B000034:{0|1}
// PON_FIXTURE hdr: poke=0x4C000000:0x4E494853 poke=0x4C000004:0x4E494259 poke=0x4C000008:0x4556454C
// PON_FIXTURE hdr: poke=0x4C00000C:0x2031304C poke=0x4C000010:0x20202020 poke=0x4C000014:0x20202020
// PON_FIXTURE hdr: poke=0x4C000018:0x20202020 poke=0x4C00001C:0x20202020 poke=0x4C000020:0x20202020
// PON_FIXTURE hdr: poke=0x4C000024:0x20202020 poke=0x4C000028:0x00000007 poke=0x4C00002C:0x0000000C
// PON_FIXTURE hdr: poke=0x4C000030:0x00000003 poke=0x4C000034:0x000007D5 poke=0x4C000038:0x0000000E
// PON_FIXTURE hdr: poke=0x4C00003C:0x00000019 poke=0x4C000040:0x00000024 poke=0x4C000044:0x4D2D434F
// PON_FIXTURE hdr: poke=0x4C000048:0x42414A41 poke=0x4C00004C:0x204E5255 poke=0x4C000050:0x20202020
// PON_FIXTURE hdr: poke=0x4F000100:0x45564F4D poke=0x4F000104:0x20203153 poke=0x4F000134:{3|0x10002}
// PON_FIXTURE hdr: execute=0x001183CE,0x00023ECD,0x0016F10B,0x00117D1E,0x0011841E,0x00117F6D,0x00117F05,0x001180A0
// PON_FIXTURE hdr: execute=0x00117326 out=0x00117343:0@0:{21|5} out=0x00117343:0@4:{1|6} out=0x00117343:0@8:{6|11}
// PON_FIXTURE hdr: out=0x00117343:0@12:{2004|2005} out=0x00117343:0@16:{9|23} out=0x00117343:0@20:{30|59}
// PON_FIXTURE hdr: out=0x00117343:0@24:{1|45}
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 use=hdr
PON_FUNC(0x001186F6) void sfFileHeader::Serialise(sfSerialiser* s) {
    SysDateTime date;
    if (!s->m_stream->m_isReading) {
        memset(m_machineName, ' ', 16);
        memcpy(m_machineName, "OC-MAJABURN", strlen("OC-MAJABURN"));
        SysDateTime_GetSystemTime(&date);
    }
    char magic[] = "SHINY";
    s->m_stream->Serialise(magic, strlen(magic));
    s->m_stream->NewLine();
    char type[4];
    memcpy(type, s->m_stream->m_type != 0 ? "TXT" : "BIN", 3);
    s->m_stream->Serialise(type, 3);
    s->m_stream->NewLine();
    s->m_stream->Label("FileID: ");
    s->m_stream->Serialise(m_id, 0x20);
    s->m_stream->NewLine();
    s->m_stream->Label("VersionNumber: ");
    s->m_stream->SerialiseInt(&m_version);
    s->m_stream->NewLine();
    s->m_stream->Label("Date (d m y): ");
    s->m_stream->SerialiseInt(&date.day);
    s->m_stream->SerialiseInt(&date.month);
    s->m_stream->SerialiseInt(&date.year);
    s->m_stream->NewLine();
    s->m_stream->Label("Time (h m s): ");
    s->m_stream->SerialiseInt(&date.hour);
    s->m_stream->SerialiseInt(&date.minute);
    s->m_stream->SerialiseInt(&date.second);
    s->m_stream->NewLine();
    s->m_stream->Label("MachineName: ");
    s->m_stream->Serialise(m_machineName, 0x10);
    s->m_stream->NewLine();
    m_machineName[16] = 0;
    m_id[32] = 0;
}
