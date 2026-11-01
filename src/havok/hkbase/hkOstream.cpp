// hkOstream.cpp - Havok library (hkbase): hkOstream, the formatted output
// stream on an hkStreamWriter (0x00184290-0x00184585). Class name from RTTI
// (the game's console streams, SX2BaseSystem.h); vftable 0x002B05D8 (no RTTI
// entry of its own: one slot, the deleting destructor 0x001844E0). Method
// names are hypotheses (operators by their formats).
#include "havok/hkbase/hkbase.h"

extern const char g_hkStrNull_002B05D0[];    // "(null)"
extern const char g_hkFmtInt_002B05DC[];     // "%i"
extern const char g_hkFmtUint_002AFB3C[];    // "%u"
PON_REF(0x002B05D0, &g_hkStrNull_002B05D0);
PON_REF(0x002B05DC, &g_hkFmtInt_002B05DC);
PON_REF(0x002AFB3C, &g_hkFmtUint_002AFB3C);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "writer": the stream's writer (0x4C000000) has a stub vftable (fake slots,
// config/stub_stack_bytes.d/hkOstream.tsv): 0 deleting destructor, 2 write, 3 flush.
// PON_FIXTURE writer: poke=0x4F000108:0x4C000000 poke=0x4C000000:0x4A550000 poke=0x4A550000:0x5A550000
// PON_FIXTURE writer: poke=0x4A550008:0x5A550008 poke=0x4A55000C:0x5A55000C poke=0x4C000004:{0x10001|0x20001|0x00001}

// The writer loses its reference.
// PON_TEST: conv=thiscall ret=void use=writer poke=0x4F000108:{0|0x4C000000}
PON_FUNC(0x00184290) hkOstream::~hkOstream() {
    if (m_writer)
        m_writer->removeReference();
}

// PON_TEST: conv=thiscall args={0x41|0x28|0x10A} ret=ptr use=writer deref=0x5A550008:0:1
PON_FUNC(0x001842F0) hkOstream& hkOstream::operator<<(char c) {
    m_writer->write(&c, 1);
    return *this;
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=ptr use=writer poke=0x40000100:0x61766148
PON_FUNC(0x00184310) hkOstream& hkOstream::operator<<(const char* s) {
    if (s)
        m_writer->write(s, hkString::strLen(s));
    else
        m_writer->write(g_hkStrNull_002B05D0, 6);
    return *this;
}

// PON_TEST: conv=thiscall args=int ret=ptr use=writer
PON_FUNC(0x00184360) hkOstream& hkOstream::operator<<(int i) {
    char buf[0x400];
    hkString::snprintf(buf, 0x400, g_hkFmtInt_002B05DC, i);
    m_writer->write(buf, hkString::strLen(buf));
    return *this;
}

// PON_TEST: conv=thiscall args=int ret=ptr use=writer
PON_FUNC(0x001843B0) hkOstream& hkOstream::operator<<(unsigned int u) {
    char buf[0x400];
    hkString::snprintf(buf, 0x400, g_hkFmtUint_002AFB3C, u);
    m_writer->write(buf, hkString::strLen(buf));
    return *this;
}

// cdecl (a variadic member function): `this` is the first stack argument.
// PON_TEST: args=ptr,str:x=%d,int ret=void poke=0x40000108:0x4C000000 poke=0x4C000000:0x4A550000
// PON_TEST: poke=0x4A550008:0x5A550008
PON_FUNC(0x00184400) void hkOstream::printf(const char* fmt, ...) {
    char buf[0x400];
    hk_va_list ap;
    hk_va_start(ap, fmt);
    hkString::vsnprintf(buf, 0x400, fmt, ap);
    hk_va_end(ap);
    m_writer->write(buf, hkString::strLen(buf));
}

// PON_TEST: conv=thiscall ret=void use=writer
PON_FUNC(0x00184460) void hkOstream::flush() {
    m_writer->flush();
}

// The manipulators (cdecl).
// PON_TEST: args=ptr ret=ptr poke=0x40000108:0x4C000000 poke=0x4C000000:0x4A550000
// PON_TEST: poke=0x4A550008:0x5A550008 poke=0x4A55000C:0x5A55000C deref=0x5A550008:0:1
PON_FUNC(0x00184470) hkOstream& hkEndl(hkOstream& os) {
    char c = '\n';
    os.m_writer->write(&c, 1);
    os.m_writer->flush();
    return os;
}

// PON_TEST: args=ptr ret=ptr poke=0x40000108:0x4C000000 poke=0x4C000000:0x4A550000
// PON_TEST: poke=0x4A55000C:0x5A55000C
PON_FUNC(0x001844A0) hkOstream& hkFlush(hkOstream& os) {
    os.m_writer->flush();
    return os;
}

// A stream on a writer: the stream takes a reference.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000104:{0x10001|0x20001}
PON_FUNC(0x001844C0) hkOstream::hkOstream(hkStreamWriter* writer) {
    m_writer = writer;
    writer->addReference();
}
// 0x001844E0 is the deleting destructor (memory class 0x15):
// config/generated_functions.d/hkOstream.tsv.

// A stream into a memory buffer (a buffered writer with no stream behind it;
// with isString the buffer is cleared and keeps a terminating zero).
// PON_TEST: conv=thiscall args=ptr,{0x200|0x10},{0|1|0x101} ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
// PON_TEST: argmask=0x00184C20:2:0xFF
PON_FUNC(0x00184510) hkOstream::hkOstream(void* buffer, int bufferSize, hkBool isString) {
    m_writer = new hkBufferedStreamWriter(buffer, bufferSize, isString);
}
