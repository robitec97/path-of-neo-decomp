// hkStreams.cpp - Havok library (hkbase): the stream defaults of
// hkStreamWriter / hkStreamReader and the buffered reader and writer
// (0x00184590-0x00184D1D). Class names hkStreamWriter, hkStreamReader,
// hkSeekableStreamReader are RTTI names; the buffered classes are the game's
// names for them (SX2BaseSystem.h); method names follow the vftable slots
// (hypotheses). Ghidra missed the reader's slots 1 and 4-9 and the writer's
// slot 1: config/function_overrides.d/hkStreams.tsv.
#include "havok/hkbase/hkbase.h"

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "stream": the stream behind the buffered object (0x4C000000) with a stub
// vftable (config/stub_stack_bytes.d/hkStreams.tsv): 0 deleting destructor,
// 1 isOk, 2 read / write, 3 flush, 7 seekTellSupported, 8 seek, 9 tell.
// PON_FIXTURE stream: poke=0x4F000108:0x4C000000 poke=0x4C000000:0x4A560000 poke=0x4A560000:0x5A560000
// PON_FIXTURE stream: poke=0x4A560004:0x5A560004 poke=0x4A560008:0x5A560008 poke=0x4A56000C:0x5A56000C
// PON_FIXTURE stream: poke=0x4A56001C:0x5A56001C poke=0x4A560020:0x5A560020 poke=0x4A560024:0x5A560024
// PON_FIXTURE stream: poke=0x4C000004:{0x10024|0x20024}
// "reader": a buffered reader's state (buffer 0x4D000000, capacity 0x40).
// PON_FIXTURE reader: poke=0x4F00010C:0x4D000000 poke=0x4F000110:{0|8|0x20|0x40} poke=0x4F000114:{0x20|0x40}
// PON_FIXTURE reader: poke=0x4F000118:{0x40|0} poke=0x4F00011C:{-1|0|4|0x10} poke=0x4F000120:{0x10|0x30|0x40|-1}
// "writer": a buffered writer's state (buffer 0x4D000000, capacity 0x20).
// PON_FIXTURE writer: poke=0x4F00010C:0x4D000000 poke=0x4F000110:{0|8|0x20} poke=0x4F000114:{0x20|0x10}
// PON_FIXTURE writer: poke=0x4F000118:{0|1}

// ---- defaults ----------------------------------------------------------------------------------
// hkStreamWriter's default seek: not supported (HK_FAILURE).
// PON_TEST: conv=thiscall args=int,int ret=int
PON_FUNC(0x00184590) int hkStreamWriter::seek(int, int) {
    return 1;
}

// hkStreamReader's default skip: reads into a scratch buffer, 0x200 bytes at a
// time, until done or nothing more comes; the bytes skipped.
// PON_TEST: conv=thiscall args={0|1|0x200|0x201|0x450} ret=int poke=0x4F000100:0x4A560000
// PON_TEST: poke=0x4A560008:0x5A560008 stub=0x5A560008:{0x200|0x100|1|0|0x200}
PON_FUNC(0x001849B0) int hkStreamReader::skip(int nbytes) {
    char buf[0x200];
    int left = nbytes;
    while (left) {
        int n = read(buf, left > 0x200 ? 0x200 : left);
        if (!n)
            break;
        left -= n;
    }
    return nbytes - left;
}

// ---- hkBufferedStreamReader ------------------------------------------------------------------
// The buffer is used up: keeps the marked bytes (moved to a 0x200-aligned
// position), then reads as much as fits. HK_FAILURE when the stream is bad or
// gives nothing.
// (The mark and position pairs: kept = position - mark is -8..0x230; the limit
// decides between dropping and keeping.)
// PON_TEST: conv=thiscall ret=int use=stream seeds=192 stub=0x5A560004:{0x4B000010|0x4B000010|0x4B000010|0x4B000000}
// PON_TEST: poke=0x4B000000:0 poke=0x4B000010:1 stub=0x5A560008:{0x40|0x10|0|0x20}
// PON_TEST: poke=0x4F00010C:0x4D000000 poke=0x4F000114:{0x20|0x40} poke=0x4F000118:{0x400|0x40}
// PON_TEST: poke=0x4F00011C:{-1|0|4|0x10} poke=0x4F000110:{0x8|0x10|0x20|0x230} poke=0x4F000120:{0x10|0x400|-1}
PON_FUNC(0x001845A0) int hkBufferedStreamReader::refillBuffer() {
    hkBool ok;
    if (!m_stream->isOk(&ok)->m_bool)
        return 1;
    if (m_markPos < 0) {
        m_current = 0;
        m_size = 0;
    } else {
        int kept = m_current - m_markPos;
        if (kept > m_markLimit) {
            m_current = 0;
            m_size = 0;
            m_markPos = -1;
            m_markLimit = -1;
        } else if (m_markPos > 0) {
            int rem = kept % 0x200;
            int pad = rem ? 0x200 - rem : 0;
            hkString::memMove(m_buf + pad, m_buf + m_markPos, kept);
            int pos = ((rem != 0) + kept / 0x200) * 0x200;
            m_markPos = pad;
            m_current = pos;
            m_size = pos;
        }
    }
    int toRead = m_capacity - m_size;
    int total = 0;
    while (total < toRead) {
        int n = m_stream->read(m_buf + m_current, toRead);
        m_size += n;
        total += n;
        if (n != toRead)
            return total == 0;
    }
    return 0;
}

// Slot 2: from the buffer, refilling it while more is wanted.
// PON_TEST: conv=thiscall args=ptr,{0|4|0x20|0x41|0x90} ret=int use=reader seeds=128
// PON_TEST: stub=0x001845A0:{0|0|1|0}
PON_FUNC(0x00184690) int hkBufferedStreamReader::read(void* buf, int nbytes) {
    char* out = (char*)buf;
    int left = nbytes;
    int avail = m_size - m_current;
    while (left > avail) {
        hkString::memCpy(out, m_buf + m_current, avail);
        m_current += avail;
        out += avail;
        left -= avail;
        if (refillBuffer() != 0)
            return nbytes - left;
        avail = m_size - m_current;
    }
    hkString::memCpy(out, m_buf + m_current, left);
    m_current += left;
    return nbytes;
}

// Slot 3.
// PON_TEST: conv=thiscall args={0|4|0x20|0x41|0x90} ret=int use=reader seeds=128
// PON_TEST: stub=0x001845A0:{0|0|1|0}
PON_FUNC(0x00184720) int hkBufferedStreamReader::skip(int nbytes) {
    int left = nbytes;
    int avail = m_size - m_current;
    while (left > avail) {
        left -= avail;
        if (refillBuffer() != 0)
            return nbytes - left;
        avail = m_size - m_current;
    }
    m_current += left;
    return nbytes;
}

// Slot 1: bytes left in the buffer, or a good stream.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=stream use=reader stub=0x5A560004:{0x4B000000|0x4B000010}
// PON_TEST: poke=0x4B000000:0 poke=0x4B000010:1
PON_FUNC(0x00184770) hkBool* hkBufferedStreamReader::isOk(hkBool* result) const {
    if (m_current == m_size) {
        hkBool ok;
        if (!m_stream->isOk(&ok)->m_bool) {
            result->m_bool = false;
            return result;
        }
    }
    result->m_bool = true;
    return result;
}

// Slot 4.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=reader
PON_FUNC(0x001847B0) hkBool* hkBufferedStreamReader::markSupported(hkBool* result) const {
    result->m_bool = m_capacity != 0;
    return result;
}

// Slot 5: HK_FAILURE when the limit exceeds the buffer.
// PON_TEST: conv=thiscall args={0|0x10|0x40|0x41} ret=int use=reader
PON_FUNC(0x001847D0) int hkBufferedStreamReader::setMark(int markLimit) {
    m_markPos = m_current;
    m_markLimit = markLimit;
    return markLimit > m_capacity;
}

// Slot 6.
// PON_TEST: conv=thiscall ret=int use=reader
PON_FUNC(0x001847F0) int hkBufferedStreamReader::rewindToMark() {
    if (m_markPos >= 0) {
        m_current = m_markPos;
        return 0;
    }
    return 1;
}

// Slot 7: only when the stream behind can seek.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=stream use=reader stub=0x5A56001C:{0x4B000000|0x4B000010}
// PON_TEST: poke=0x4B000000:0 poke=0x4B000010:1 poke=0x4F000108:{0x4C000000|0}
PON_FUNC(0x00184810) hkBool* hkBufferedStreamReader::seekTellSupported(hkBool* result) const {
    if (m_stream) {
        hkBool ok;
        if (m_stream->seekTellSupported(&ok)->m_bool) {
            result->m_bool = true;
            return result;
        }
    }
    result->m_bool = false;
    return result;
}

// Slot 8: drops the buffer and the mark, then seeks the stream.
// PON_TEST: conv=thiscall args=int,int ret=int use=stream use=reader
PON_FUNC(0x00184850) int hkBufferedStreamReader::seek(int offset, int whence) {
    m_markPos = -1;
    m_markLimit = -1;
    m_current = 0;
    m_size = 0;
    return m_stream->seek(offset, whence);
}

// Slot 9: the stream's position minus what is still buffered.
// PON_TEST: conv=thiscall ret=int use=stream use=reader stub=0x5A560024:{-1|0|0x100}
PON_FUNC(0x00184870) int hkBufferedStreamReader::tell() const {
    int buffered = m_size - m_current;
    int t = m_stream->tell();
    if (t >= 0)
        return t - buffered;
    return -1;
}

// PON_TEST: conv=thiscall ret=void use=stream use=mem poke=0x4F000108:{0x4C000000|0} poke=0x4F00010C:0x4D000000
PON_FUNC(0x00184890) hkBufferedStreamReader::~hkBufferedStreamReader() {
    if (m_stream)
        m_stream->removeReference();
    g_hkMemory_0037B1A0->alignedDeallocate(m_buf);
}
// 0x00184900 is the deleting destructor (memory class 0x15):
// config/generated_functions.d/hkStreams.tsv.

// PON_TEST: conv=thiscall args=ptr,{0x1000|0x40} ret=ptr use=mem poke=0x40000104:{0x10024|0x20024}
// PON_TEST: stub=0x00182E60:{0x4D000000}
PON_FUNC(0x00184930) hkBufferedStreamReader::hkBufferedStreamReader(hkStreamReader* reader, int bufferSize) {
    m_current = 0;
    m_size = 0;
    m_stream = (hkSeekableStreamReader*)reader;
    m_capacity = bufferSize;
    m_markPos = -1;
    m_markLimit = -1;
    reader->addReference();
    m_buf = (char*)g_hkMemory_0037B1A0->alignedAllocate(0x40, bufferSize, HK_MEMCLASS_STREAM);
}

// ---- hkBufferedStreamWriter ------------------------------------------------------------------
// Writes the buffer to the stream; the bytes written (the buffer is emptied
// only when all went out). A memory buffer (no stream) writes nothing.
// PON_TEST: conv=thiscall ret=int use=stream use=writer poke=0x4F000108:{0x4C000000|0}
// PON_TEST: stub=0x5A560008:{8|0x20|0|4}
PON_FUNC(0x00184A10) int hkBufferedStreamWriter::flushBuffer() {
    if (!m_stream)
        return 0;
    int n = m_current;
    int written = 0;
    while (written < n) {
        int w = m_stream->write(m_buf + written, n - written);
        written += w;
        if (!w)
            return written;
    }
    m_current = 0;
    return written;
}

// Slot 2: into the buffer, flushing it whenever it is full (inline flush);
// a flush that fails ends the write with the bytes taken so far.
// PON_TEST: conv=thiscall args=ptr,{0|4|0x18|0x20|0x50} ret=int use=stream use=writer seeds=128
// PON_TEST: poke=0x4F000108:{0x4C000000|0x4C000000|0} stub=0x5A560008:{0x20|8|0x18|0|0x20}
PON_FUNC(0x00184A60) int hkBufferedStreamWriter::write(const void* buf, int nbytes) {
    const char* in = (const char*)buf;
    int left = nbytes;
    int avail = m_capacity - m_current;
    while (left > avail) {
        hkString::memCpy(m_buf + m_current, in, avail);
        in += avail;
        m_current += avail;
        left -= avail;
        int n = m_current;
        int written = 0;
        if (m_stream) {
            while (written < n) {
                int w = m_stream->write(m_buf + written, n - written);
                written += w;
                if (!w)
                    goto flushed;
            }
            m_current = 0;
        }
    flushed:
        if (written != n)
            return nbytes - left;
        avail = m_capacity - m_current;
    }
    hkString::memCpy(m_buf + m_current, in, left);
    m_current += left;
    return nbytes;
}

// Slot 3.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00184B20) void hkBufferedStreamWriter::flush() {
    flushBuffer();
}

// Slot 1: the stream's state, else whether the memory buffer has room.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=stream use=writer poke=0x4F000108:{0x4C000000|0}
// PON_TEST: stub=0x5A560004:{0x4B000000|0x4B000010} poke=0x4B000000:0 poke=0x4B000010:1
PON_FUNC(0x00184B30) hkBool* hkBufferedStreamWriter::isOk(hkBool* result) const {
    hkBool ok;
    if (m_stream)
        ok = *m_stream->isOk(&ok);
    else
        ok.m_bool = m_current != m_capacity;
    *result = ok;
    return result;
}

// PON_TEST: conv=thiscall ret=void use=stream use=writer use=mem poke=0x4F000108:{0x4C000000|0}
PON_FUNC(0x00184B70) hkBufferedStreamWriter::~hkBufferedStreamWriter() {
    flushBuffer();
    if (m_stream)
        m_stream->removeReference();
    if (m_ownBuffer.m_bool)
        g_hkMemory_0037B1A0->alignedDeallocate(m_buf);
}
// 0x00184BF0 is the deleting destructor (memory class 0x15).

// A writer into a fixed buffer; a string buffer is cleared and keeps room
// for the terminating zero.
// PON_TEST: conv=thiscall args=ptr,{0x10|0x200},{0|1|0x100|0x101} ret=ptr
PON_FUNC(0x00184C20) hkBufferedStreamWriter::hkBufferedStreamWriter(void* buffer, int bufferSize, hkBool isString) {
    m_stream = NULL;
    m_buf = (char*)buffer;
    m_current = 0;
    m_capacity = isString.m_bool ? bufferSize - 1 : bufferSize;
    m_ownBuffer.m_bool = false;
    if (isString.m_bool)
        hkString::memSet(buffer, 0, bufferSize);
}

// A buffer in front of a writer (the buffer is the writer's own).
// PON_TEST: conv=thiscall args={0|0x40000100},{0x1000|0x40} ret=ptr use=mem poke=0x40000104:{0x10024|0x20024}
// PON_TEST: stub=0x00182E60:{0x4D000000}
PON_FUNC(0x00184CA0) hkBufferedStreamWriter::hkBufferedStreamWriter(hkStreamWriter* writer, int bufferSize) {
    m_stream = writer;
    m_ownBuffer.m_bool = true;
    if (m_stream)
        m_stream->addReference();
    m_buf = (char*)g_hkMemory_0037B1A0->alignedAllocate(0x40, bufferSize, HK_MEMCLASS_STREAM);
    m_capacity = bufferSize;
    m_current = 0;
}
