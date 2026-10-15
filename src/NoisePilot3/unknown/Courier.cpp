// Courier.cpp - CCourier (0x000ED8A8-0x000EE28D, between CAudioManWaveFront's
// file and Heap.cpp). See Courier.h and docs/findings/Courier.md.
//
// Each courier owns two rings of m_bufferSize bytes (64-byte aligned inside
// allocations 0x80 bytes larger, the first word of the 64 bytes before each
// pointing back at the courier). Packets are built in the send ring
// (enqueuePacketBegin / Data / End); sendMessage copies everything finished
// since the last message into the partner's receive ring in one piece, the
// first packet's header carrying the message length. The receiver takes
// packets out with receivePacket / dequeuePacketData*. Full or empty rings are
// waited on with one-second sleeps.
#include "NoisePilot3/unknown/Courier.h"

#include <pon/crt.h>

#include "NoisePilot3/unknown/Sleeper.h"
#include "NoisePilot3/unknown/Utility.h"
#include "unknown/RimTrace.h"

typedef __builtin_va_list va_list;

// ---- other translation units -------------------------------------------------------------
// NoisePilot3 heap blocks (cdecl; names descriptive, as in DiskManCache.cpp):
// *p = a block of `size` bytes; and its counterpart, which frees *p and clears it.
void NP3_AllocBlock_000C7D32(void** p, u32 size);
PON_REF(0x000C7D32, &NP3_AllocBlock_000C7D32);
void NP3_FreeBlock_000E3A19(void** p, BOOL flag);
PON_REF(0x000E3A19, &NP3_FreeBlock_000E3A19);
// Rounds up to a multiple of align.
u32 AlignUpU32(u32 value, u32 align);
PON_REF(0x00170432, &AlignUpU32);
PON_REF(0x000F07F4, &NP3_MemCopy);

// The rings are polled once a second while full (sender) or empty (receiver).
#define COURIER_WAIT_US 1000000
// Largest packet: 10 bits of data size plus the header word.
#define COURIER_MAX_PACKET_DATA 0x3FF
#define COURIER_MAX_PACKET (COURIER_MAX_PACKET_DATA + 4)
// Largest ring: message lengths are 16 bits, and the allocation adds 0x80.
#define COURIER_MAX_BUFFER 0xFF7F

// ---- test fixtures -----------------------------------------------------------------------
// "courier": a CCourier at `this` (set up or not) with rings of 0x400 bytes at
// 0x40A00040 (send) and 0x40B00040 (receive) and a partner at 0x4F000200.
// PON_FIXTURE courier: poke=0x4F000100:0x0029AB18 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:1
// PON_FIXTURE courier: poke=0x4F00010C:0x400 poke=0x4F000110:0x40A00040 poke=0x4F000114:0x40A00000
// PON_FIXTURE courier: poke=0x4F000118:0x40B00040 poke=0x4F00011C:0x40B00000 poke=0x4F000140:0x4F000200
// "big": the same courier with rings of 0x2000 bytes.
// PON_FIXTURE big: poke=0x4F000100:0x0029AB18 poke=0x4F000104:{0|1|1|1} poke=0x4F000108:1
// PON_FIXTURE big: poke=0x4F00010C:0x2000 poke=0x4F000110:0x40A00040 poke=0x4F000114:0x40A00000
// PON_FIXTURE big: poke=0x4F000118:0x40B00040 poke=0x4F00011C:0x40B00000 poke=0x4F000140:0x4F000200
// "unread": receive positions that leave at least 0xF0 bytes to read, with and
// without wrapping (write 0x100 / 0x200, read 0x10 / 0x3F0 / 0x3FE).
// PON_FIXTURE unread: poke=0x4F000138:{0x100|0x200} poke=0x4F00013C:{0x10|0x3F0|0x3FE}
// "wait": getReceivedSize() answers "empty" (0) or "full" (0x400) at random,
// so the waits end; the sleeps are stubbed.
// PON_FIXTURE wait: stub=0x000ED95A:{0|0x400}
// "copy": the memcpy wrapper and the header helpers run for real.
// PON_FIXTURE copy: execute=0x000F07F4,0x000ED910,0x000ED8EE,0x00170432

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000ED8A8) CCourier::CCourier() {
    m_isSetup = 0;
    m_mode = 0xFFFFFFFF;
    m_bufferSize = 0;
    m_sendBuffer = NULL;
    m_sendAlloc = NULL;
    m_receiveBuffer = NULL;
    m_receiveAlloc = NULL;
    m_inFlight = 0xFFFFFFFF;
    m_inFlightSize = 0;
    m_sendPos = 0;
    m_writePos = 0;
    m_packetSize = 0;
    m_sendEnd = 0;
    m_receiveWrite = 0;
    m_receiveRead = 0;
    m_partner = NULL;
}

// The header packing is an inline helper of the original: enqueuePacketBegin
// and enqueuePacketEnd inline it, sendMessage calls the out-of-line copy.
static inline __attribute__((always_inline)) u32 Courier_Pack(u32 length, u32 type, u32 id, u32 size) {
    return (((length << 2 | type) << 4 | id) << 10) | size;
}

// PON_TEST: args=int,int,int,int,ptr ret=int
PON_FUNC(0x000ED8EE) BOOL CCourier::packHeader(u32 length, u32 type, u32 id, u32 size, u32* header) {
    *header = Courier_Pack(length, type, id, size);
    return TRUE;
}

// PON_TEST: args=int,{0|0x40100100},{0|0x40200100},{0|0x40300100},{0|0x40400100} ret=int
PON_FUNC(0x000ED910) BOOL CCourier::unpackHeader(u32 header, u32* length, u32* type, u32* id, u32* size) {
    if (size)
        *size = header & 0x3FF;
    if (id)
        *id = (header >> 10) & 0xF;
    if (type)
        *type = (header >> 14) & 3;
    if (length)
        *length = header >> 16;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F00010C:{0x400|0x2000}
// PON_TEST: poke=0x4F000138:{0|0x10|0x200|0x3F0} poke=0x4F00013C:{0|0x10|0x200|0x3F0}
PON_FUNC(0x000ED95A) u32 CCourier::getReceivedSize() {
    u32 write = m_receiveWrite;
    u32 read = m_receiveRead;
    if (write >= read)
        return write - read;
    return m_bufferSize - read + write;
}

// PON_TEST: conv=thiscall ret=int use=courier
PON_FUNC(0x000ED974) BOOL CCourier::shutdown() {
    NP3_FreeBlock_000E3A19(&m_sendAlloc, TRUE);
    m_sendBuffer = NULL;
    NP3_FreeBlock_000E3A19(&m_receiveAlloc, TRUE);
    m_mode = 0xFFFFFFFF;
    m_inFlight = 0xFFFFFFFF;
    m_receiveBuffer = NULL;
    m_bufferSize = 0;
    m_inFlightSize = 0;
    m_sendPos = 0;
    m_writePos = 0;
    m_packetSize = 0;
    m_sendEnd = 0;
    m_receiveWrite = 0;
    m_receiveRead = 0;
    m_isSetup = 0;
    return TRUE;
}

// Writes the open packet's data size into its header (keeping type and id,
// dropping the length bits) and closes it.
// PON_TEST: conv=thiscall ret=int use=courier use=copy
// PON_TEST: poke=0x4F000130:{0|4|0x14|0x14|0x403} poke=0x4F00012C:{0|0x100|0x3EC|0x3EC}
PON_FUNC(0x000ED9C2) BOOL CCourier::enqueuePacketEnd() {
    u32 header = 0;
    u32 type = 0;
    u32 id = 0;
    if (!m_isSetup)
        return FALSE;
    if (m_packetSize == 0) {
        RimTrace("CCourier::enqueuePacketEnd():  Cannot end packet without first beginning a new packet!\n");
        return FALSE;
    }
    NP3_MemCopy(&header, m_sendBuffer + m_writePos, 4);
    unpackHeader(header, NULL, &type, &id, NULL);
    header = Courier_Pack(0, type, id, m_packetSize - 4);
    NP3_MemCopy(m_sendBuffer + m_writePos, &header, 4);
    m_writePos += m_packetSize;
    if (m_writePos == m_bufferSize)
        m_writePos = 0;
    m_packetSize = 0;
    return TRUE;
}

// PON_TEST: conv=thiscall ret=void use=courier
PON_FUNC(0x000EDA5B) CCourier::~CCourier() {
    shutdown();
}

// PON_TEST: conv=thiscall args={0|2},{0|0x40|0x3C0|0xFF7F|0xFF80|0xFFFFFFFF},ptr ret=int
// PON_TEST: poke=0x4F000100:0x0029AB18 poke=0x4F000104:{0|0|1|2} poke=0x4F000108:7
// PON_TEST: out=0x000C7D32:0:{0x40A00000|0x40A00010|0x40A0003F} execute=0x00170432
PON_FUNC(0x000EDA93) BOOL CCourier::setup(u32 mode, u32 bufferSize, CCourier* partner) {
    if (bufferSize > COURIER_MAX_BUFFER) {
        RimTrace("CCourier::setup():  Buffer size larger than %u!\n", COURIER_MAX_BUFFER);
        return FALSE;
    }
    if (m_isSetup == 1)
        return TRUE;
    m_mode = mode;
    NP3_AllocBlock_000C7D32(&m_sendAlloc, bufferSize + 0x80);
    memset(m_sendAlloc, 0, bufferSize + 0x80);
    m_sendBuffer = (u8*)AlignUpU32((u32)m_sendAlloc, 0x40) + 0x40;
    NP3_AllocBlock_000C7D32(&m_receiveAlloc, bufferSize + 0x80);
    memset(m_receiveAlloc, 0, bufferSize + 0x80);
    m_receiveBuffer = (u8*)AlignUpU32((u32)m_receiveAlloc, 0x40) + 0x40;
    m_bufferSize = bufferSize;
    *(CCourier**)(m_sendBuffer - 0x40) = this;
    *(CCourier**)(m_receiveBuffer - 0x40) = this;
    m_inFlight = 0xFFFFFFFF;
    m_sendEnd = m_bufferSize;
    m_partner = partner;
    m_inFlightSize = 0;
    m_sendPos = 0;
    m_writePos = 0;
    m_packetSize = 0;
    m_receiveWrite = 0;
    m_receiveRead = 0;
    m_isSetup = 1;
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x40100100,{0|4|0x20|0x1F0|0x400} ret=int use=courier use=wait
// PON_TEST: poke=0x4F000138:{0|0x100|0x3F0} poke=0x4F00013C:{0|0x10|0x200|0x3F0} execute=0x000F07F4
PON_FUNC(0x000EDB8B) BOOL CCourier::writeReceived(const void* data, u32 size) {
    if (size == 0)
        return TRUE;
    while (getReceivedSize() + size > m_bufferSize)
        CSleeper::getInstance()->sleep(COURIER_WAIT_US);
    u32 remaining = size;
    u32 write = m_receiveWrite;
    u32 read = m_receiveRead;
    do {
        u32 chunk;
        if (write >= read) {
            chunk = m_bufferSize - write;
            if (chunk >= remaining)
                chunk = remaining;
        } else {
            chunk = read - write;
            if (chunk >= remaining)
                chunk = remaining;
        }
        NP3_MemCopy(m_receiveBuffer + write, (const u8*)data + size - remaining, chunk);
        remaining -= chunk;
        write += chunk;
        if (write == m_bufferSize)
            write = 0;
    } while (remaining > 0);
    m_receiveWrite = write;
    return TRUE;
}

// readReceived's body; receivePacket inlines it (the original's readReceived is
// an inline member with an out-of-line copy for dequeuePacketData).
static inline __attribute__((always_inline)) void Courier_Read(CCourier* self, void* data, u32 size) {
    u32 remaining = size;
    u32 write = self->m_receiveWrite;
    u32 read = self->m_receiveRead;
    do {
        while (self->getReceivedSize() == 0)
            CSleeper::getInstance()->sleep(COURIER_WAIT_US);
        u32 chunk;
        if (write >= read) {
            chunk = write - read;
            if (chunk >= remaining)
                chunk = remaining;
        } else {
            chunk = remaining;
            if (self->m_bufferSize - read < chunk)
                chunk = self->m_bufferSize - read;
        }
        if (data)
            NP3_MemCopy((u8*)data + size - remaining, self->m_receiveBuffer + read, chunk);
        remaining -= chunk;
        read += chunk;
        if (read == self->m_bufferSize)
            read = 0;
    } while (remaining > 0);
    self->m_receiveRead = read;
}

// PON_TEST: conv=thiscall args={0|0x40100100},{0|4|0x20|0xF0} ret=int
// PON_TEST: use=courier use=unread use=wait execute=0x000F07F4
PON_FUNC(0x000EDC32) BOOL CCourier::readReceived(void* data, u32 size) {
    if (size != 0)
        Courier_Read(this, data, size);
    return TRUE;
}

// PON_TEST: conv=thiscall args=0x40100100,{0|4|0x3FF} ret=int use=courier
PON_FUNC(0x000EDCDA) BOOL CCourier::receiveMessage(const void* data, u32 size) {
    if (!m_isSetup)
        return FALSE;
    writeReceived(data, size);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=int use=courier use=unread use=copy
// PON_TEST: stub=0x000ED95A:{0|2|0x400|0x400}
PON_FUNC(0x000EDCF7) BOOL CCourier::receivePacket(u32* type, u32* id, u32* size) {
    u32 header = 0;
    if (!m_isSetup || getReceivedSize() < 4)
        return FALSE;
    Courier_Read(this, &header, 4);
    unpackHeader(header, NULL, type, id, size);
    return TRUE;
}

// PON_TEST: conv=thiscall args={0|0x40100100},{0|4|0x20|0x1F0|0x500} ret=int use=courier use=unread
// PON_TEST: execute=0x000ED95A
PON_FUNC(0x000EDDC4) BOOL CCourier::dequeuePacketData(void* data, u32 size) {
    if (!m_isSetup)
        return FALSE;
    if (getReceivedSize() < size) {
        RimTrace("CCourier::dequeuePacketData():  Attempted to retrieve too much data (wanted %i bytes, only have %i)!\n",
                 size, getReceivedSize());
        return FALSE;
    }
    readReceived(data, size);
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int use=courier stub=0x000EDDC4:{0|1}
PON_FUNC(0x000EDE03) BOOL CCourier::dequeuePacketDataU32(u32* value) {
    if (!m_isSetup)
        return FALSE;
    if (!dequeuePacketData(value, 4)) {
        RimTrace("CCourier::dequeuePacketDataU32():  Failed to dequeue packet data!\n");
        return FALSE;
    }
    return TRUE;
}

// cdecl (variadic member): `this` is the first stack argument.
// PON_TEST: args=0x4F000100,{0|1|2|5},ptr,ptr,ptr,ptr,ptr ret=int use=courier stub=0x000EDE03:{0|1|1|1}
PON_FUNC(0x000EDE2D) BOOL CCourier::dequeuePacketDataU32s(u32 count, ...) {
    if (!m_isSetup)
        return FALSE;
    if (count > 0) {
        va_list args;
        __builtin_va_start(args, count);
        u32 i;
        for (i = 0; i < count; i++) {
            if (!dequeuePacketDataU32(__builtin_va_arg(args, u32*)))
                break;
        }
        __builtin_va_end(args);
        if (i < count) {
            RimTrace("CCourier::dequeuePacketDataU32s():  Failed to dequeue packet param %i!\n", i);
            return FALSE;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr ret=int use=courier stub=0x000EDDC4:{0|1}
PON_FUNC(0x000EDE79) BOOL CCourier::dequeuePacketDataF32(f32* value) {
    if (!m_isSetup)
        return FALSE;
    if (!dequeuePacketData(value, 4)) {
        RimTrace("CCourier::dequeuePacketDataF32():  Failed to dequeue packet data!\n");
        return FALSE;
    }
    return TRUE;
}

// Hands the finished packets since the last message (up to the wrap point when
// the writer has wrapped) to the partner. The first header gets the message
// length; the write position (or the wrap point) moves to the next 64 bytes.
// PON_TEST: conv=thiscall ret=int use=courier use=copy stub=0x000EDCDA:{0|1|1}
// PON_TEST: poke=0x4F000128:{0|0x40|0x380|0x400} poke=0x4F00012C:{0|0x40|0x3C0|0x3D0|0x100}
// PON_TEST: poke=0x4F000134:{0x400|0x380|0x3C0} poke=0x4F000120:{0xFFFFFFFF|0xFFFFFFFF|0x40}
// PON_TEST: poke=0x4F000124:{0|0x40}
PON_FUNC(0x000EDEA3) BOOL CCourier::sendMessage() {
    u32 header = 0;
    u32 type = 0;
    u32 id = 0;
    u32 size = 0;
    if (m_sendPos == m_sendEnd) {
        m_sendPos = 0;
        m_sendEnd = m_bufferSize;
    }
    u32 end = m_writePos;
    if (m_sendPos > end)
        end = m_sendEnd;
    u32 length = end - m_sendPos;
    if (length == 0 || m_inFlight != 0xFFFFFFFF)
        return TRUE;
    NP3_MemCopy(&header, m_sendBuffer + m_sendPos, 4);
    unpackHeader(header, NULL, &type, &id, &size);
    packHeader(length, type, id, size, &header);
    NP3_MemCopy(m_sendBuffer + m_sendPos, &header, 4);
    u32 aligned = AlignUpU32(length, 0x40);
    u32 start = m_sendPos;
    m_inFlightSize = aligned;
    m_inFlight = start;
    if (start > m_writePos) {
        m_sendEnd = AlignUpU32(m_sendEnd, 0x40);
    } else {
        m_writePos = AlignUpU32(m_writePos, 0x40);
        if (m_writePos == m_bufferSize)
            m_writePos = 0;
    }
    m_sendPos = start + aligned;
    if (!m_partner->receiveMessage(m_sendBuffer + m_inFlight, length)) {
        RimTrace("CCourier::sendMessage():  Back-end courier failed to accept message!\n");
        return FALSE;
    }
    m_inFlightSize = 0;
    m_inFlight = 0xFFFFFFFF;
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,{0|1|2} ret=int use=courier stub=0x000ED95A:{0|5}
PON_FUNC(0x000EDFBA) BOOL CCourier::update(BOOL* pending, BOOL send) {
    if (!m_isSetup)
        return FALSE;
    *pending = getReceivedSize() != 0;
    if (send == 1)
        sendMessage();
    return TRUE;
}

// Opens a packet at the write position: wraps to the start of the ring when a
// full packet might not fit before the end (once everything before the wrap
// point has been sent), and waits while a message being handed over lies
// within a packet's reach.
// The sleep stub ends both waits: it marks the ring sent up to its end and no
// message in flight. The one-argument message shares the two-argument ones'
// stack cleanup, so the original's second RimTrace word is stale: argmask.
// PON_TEST: conv=thiscall args={0|1|3|4},{0|7|15|16} ret=int use=big use=copy argmask=0x00117227:1:0
// PON_TEST: poke=0x4F000130:{0|0|0|4} poke=0x4F00012C:{0|0x100|0x1BFD|0x1C00|0x1FF0}
// PON_TEST: poke=0x4F000134:{0x2000|0x2000|0x1F00} poke=0x4F000120:{0xFFFFFFFF|0x100|0x500|0x1FFF|0}
// PON_TEST: out=0x000F0405:*0x4F000134:0x2000 out=0x000F0405:*0x4F000120:0xFFFFFFFF
PON_FUNC(0x000EDFE7) BOOL CCourier::enqueuePacketBegin(u32 type, u32 id) {
    u32 header = 0;
    if (!m_isSetup)
        return FALSE;
    if (type > 3) {
        RimTrace("CCourier::enqueuePacketBegin():  Command type is larger than %u!\n", 3);
        return FALSE;
    }
    if (id > 15) {
        RimTrace("CCourier::enqueuePacketBegin():  Command ID is larger than %u!\n", 15);
        return FALSE;
    }
    if (m_packetSize != 0) {
        RimTrace("CCourier::enqueuePacketBegin():  Cannot enqueue new packet until current one is ended!\n");
        return FALSE;
    }
    if (m_writePos + COURIER_MAX_PACKET >= m_bufferSize) {
        while (m_bufferSize != m_sendEnd) {
            sendMessage();
            CSleeper::getInstance()->sleep(COURIER_WAIT_US);
            sendMessage();
        }
        m_sendEnd = m_writePos;
        m_writePos = 0;
    }
    while (m_writePos <= m_inFlight && m_writePos + COURIER_MAX_PACKET >= m_inFlight) {
        sendMessage();
        CSleeper::getInstance()->sleep(COURIER_WAIT_US);
        sendMessage();
    }
    header = Courier_Pack(0, type, id, 0);
    NP3_MemCopy(m_sendBuffer + m_writePos, &header, 4);
    m_packetSize += 4;
    return TRUE;
}

// Appends data to the open packet; a packet that would run past the end of the
// ring is moved to its start first (once everything before the wrap point has
// been sent).
// argmask: as in enqueuePacketBegin (shared RimTrace cleanup, stale second word).
// PON_TEST: conv=thiscall args=0x40100100,{0|4|0x20|0x3FC|0x400} ret=int use=big argmask=0x00117227:1:0
// PON_TEST: poke=0x4F000130:{0|4|0x10|0x3F0} poke=0x4F00012C:{0|0x100|0x1FF0|0x1FE0}
// PON_TEST: poke=0x4F000134:{0x2000|0x2000|0x1000} poke=0x4F000120:{0xFFFFFFFF|0x10|0x150|0}
// PON_TEST: out=0x000F0405:*0x4F000134:0x2000 out=0x000F0405:*0x4F000120:0xFFFFFFFF
// PON_TEST: execute=0x000F07F4
PON_FUNC(0x000EE0E9) BOOL CCourier::enqueuePacketData(const void* data, u32 size) {
    if (!m_isSetup)
        return FALSE;
    if (m_packetSize + size > COURIER_MAX_PACKET_DATA) {
        RimTrace("CCourier::enqueuePacketData():  Packet data cannot grow beyond %u bytes!\n", COURIER_MAX_PACKET_DATA);
        return FALSE;
    }
    if (m_packetSize == 0) {
        RimTrace("CCourier::enqueuePacketData():  Cannot enqueue packet data without first beginning a new packet!\n");
        return FALSE;
    }
    if (m_writePos + m_packetSize + size >= m_bufferSize) {
        while (m_packetSize >= m_inFlight || m_bufferSize != m_sendEnd) {
            sendMessage();
            CSleeper::getInstance()->sleep(COURIER_WAIT_US);
            sendMessage();
        }
        NP3_MemCopy(m_sendBuffer, m_sendBuffer + m_writePos, m_packetSize);
        m_sendEnd = m_writePos;
        m_writePos = 0;
    }
    while (m_writePos <= m_inFlight && m_writePos + size + m_packetSize >= m_inFlight) {
        sendMessage();
        CSleeper::getInstance()->sleep(COURIER_WAIT_US);
        sendMessage();
    }
    NP3_MemCopy(m_sendBuffer + m_writePos + m_packetSize, data, size);
    m_packetSize += size;
    return TRUE;
}

// PON_TEST: conv=thiscall args=int ret=int use=courier stub=0x000EE0E9:{0|1} deref=0x000EE0E9:0:4
PON_FUNC(0x000EE1EC) BOOL CCourier::enqueuePacketDataU32(u32 value) {
    if (!m_isSetup)
        return FALSE;
    if (!enqueuePacketData(&value, 4)) {
        RimTrace("CCourier::enqueuePacketDataU32():  Failed to enqueue packet data!\n");
        return FALSE;
    }
    return TRUE;
}

// cdecl (variadic member): `this` is the first stack argument.
// PON_TEST: args=0x4F000100,{0|1|2|5},int,int,int,int,int ret=int use=courier stub=0x000EE1EC:{0|1|1|1}
PON_FUNC(0x000EE217) BOOL CCourier::enqueuePacketDataU32s(u32 count, ...) {
    if (!m_isSetup)
        return FALSE;
    if (count > 0) {
        va_list args;
        __builtin_va_start(args, count);
        u32 i;
        for (i = 0; i < count; i++) {
            if (!enqueuePacketDataU32(__builtin_va_arg(args, u32)))
                break;
        }
        __builtin_va_end(args);
        if (i < count) {
            RimTrace("CCourier::enqueuePacketDataU32s():  Failed to enqueue packet param %i!\n", i);
            return FALSE;
        }
    }
    return TRUE;
}

// PON_TEST: conv=thiscall args=float ret=int use=courier stub=0x000EE0E9:{0|1} deref=0x000EE0E9:0:4
PON_FUNC(0x000EE263) BOOL CCourier::enqueuePacketDataF32(f32 value) {
    if (!m_isSetup)
        return FALSE;
    if (!enqueuePacketData(&value, 4)) {
        RimTrace("CCourier::enqueuePacketDataF32():  Failed to enqueue packet data!\n");
        return FALSE;
    }
    return TRUE;
}
