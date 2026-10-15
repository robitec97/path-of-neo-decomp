// Courier.h - CCourier, NoisePilot3's message queue between a front end (game
// thread) and a back end (worker thread): packets of a command type and id plus
// data, written into one ring buffer and handed to the partner courier.
//
// Reconstructed in Courier.cpp (0x000ED8A8-0x000EE28D, before Heap.cpp; see
// docs/findings/Courier.md). Class name and base from RTTI (.?AVCCourier@@, base
// CHeapBase, vftable 0x0029AB18: scalar deleting destructor 0x000EDB6F); method
// names from its messages (setup, sendMessage,
// enqueuePacketBegin/Data/DataU32/DataU32s/DataF32/End,
// dequeuePacketData/DataU32/DataU32s/DataF32). update, receivePacket, shutdown,
// the ring-buffer helpers and the members are descriptive.
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"

class CCourier : public CHeapBase {
public:
    // Packet command types, as the disk manager uses them (descriptive).
    enum {
        TYPE_SYSTEM = 0,
        TYPE_REQUEST = 1,
        TYPE_FILE = 2,
        TYPE_NOTIFY = 3,
    };

    CCourier();                                                // 0x000ED8A8
    virtual ~CCourier();                                       // 0x000EDA5B
    BOOL setup(u32 mode, u32 bufferSize, CCourier* partner);   // 0x000EDA93
    BOOL shutdown();                                           // 0x000ED974
    // Reports whether data is waiting (*pending) and sends the queued
    // packets to the partner when `send` is 1.
    BOOL update(BOOL* pending, BOOL send);                     // 0x000EDFBA
    BOOL sendMessage();                                        // 0x000EDEA3
    // Next received packet: its type, id and data size; FALSE when none.
    BOOL receivePacket(u32* type, u32* id, u32* size);         // 0x000EDCF7
    BOOL dequeuePacketData(void* data, u32 size);              // 0x000EDDC4: data NULL skips
    BOOL dequeuePacketDataU32(u32* value);                     // 0x000EDE03
    BOOL dequeuePacketDataU32s(u32 count, ...);                // 0x000EDE2D: u32* each (cdecl)
    BOOL enqueuePacketBegin(u32 type, u32 id);                 // 0x000EDFE7
    BOOL enqueuePacketData(const void* data, u32 size);        // 0x000EE0E9
    BOOL enqueuePacketDataU32(u32 value);                      // 0x000EE1EC
    BOOL enqueuePacketDataU32s(u32 count, ...);                // 0x000EE217: u32 each (cdecl)
    BOOL enqueuePacketEnd();                                   // 0x000ED9C2
    BOOL dequeuePacketDataF32(f32* value);                     // 0x000EDE79
    BOOL enqueuePacketDataF32(f32 value);                      // 0x000EE263

    // Packet header word: bits 0-9 data size, 10-13 command id, 14-15 command
    // type, 16-31 the length of the message it starts (set by sendMessage).
    static BOOL packHeader(u32 length, u32 type, u32 id, u32 size, u32* header);      // 0x000ED8EE
    static BOOL unpackHeader(u32 header, u32* length, u32* type, u32* id, u32* size); // 0x000ED910: NULL skips
    // Bytes waiting in the receive ring.
    u32 getReceivedSize();                                     // 0x000ED95A
    // Copies into the receive ring (the partner's sendMessage), waiting for room.
    BOOL writeReceived(const void* data, u32 size);            // 0x000EDB8B
    // Copies out of the receive ring (data NULL skips), waiting for data.
    BOOL readReceived(void* data, u32 size);                   // 0x000EDC32
    // writeReceived() if set up (called on the partner).
    BOOL receiveMessage(const void* data, u32 size);           // 0x000EDCDA

    u32 m_isSetup;         // 0x04
    u32 m_mode;            // 0x08 setup()'s first argument (-1 when shut down)
    u32 m_bufferSize;      // 0x0C
    u8* m_sendBuffer;      // 0x10 64-byte aligned, inside m_sendAlloc
    void* m_sendAlloc;     // 0x14
    u8* m_receiveBuffer;   // 0x18
    void* m_receiveAlloc;  // 0x1C
    // Send ring: packets are built at m_writePos (m_packetSize bytes so far,
    // header included); sendMessage hands m_sendPos..m_writePos (or ..m_sendEnd
    // when the writer has wrapped) to the partner as one message.
    u32 m_inFlight;        // 0x20 offset of the message being handed over, -1 when none
    u32 m_inFlightSize;    // 0x24 its size rounded up to 64
    u32 m_sendPos;         // 0x28 start of the data not sent yet
    u32 m_writePos;        // 0x2C end of the finished packets
    u32 m_packetSize;      // 0x30 0 when no packet is open
    u32 m_sendEnd;         // 0x34 end of the data before the writer wrapped
    // Receive ring.
    u32 m_receiveWrite;    // 0x38
    u32 m_receiveRead;     // 0x3C
    CCourier* m_partner;   // 0x40
};
PON_SIZE(CCourier, 0x44);

// Original addresses (also defined in Courier.cpp; the constructor and
// destructor, which cannot be named here, are in config/symbols.d/DiskManBack.tsv).
PON_REF(0x000EDA93, &CCourier::setup);
PON_REF(0x000ED974, &CCourier::shutdown);
PON_REF(0x000EDFBA, &CCourier::update);
PON_REF(0x000EDEA3, &CCourier::sendMessage);
PON_REF(0x000EDCF7, &CCourier::receivePacket);
PON_REF(0x000EDDC4, &CCourier::dequeuePacketData);
PON_REF(0x000EDE03, &CCourier::dequeuePacketDataU32);
PON_REF(0x000EDE2D, &CCourier::dequeuePacketDataU32s);
PON_REF(0x000EDFE7, &CCourier::enqueuePacketBegin);
PON_REF(0x000EE0E9, &CCourier::enqueuePacketData);
PON_REF(0x000EE1EC, &CCourier::enqueuePacketDataU32);
PON_REF(0x000EE217, &CCourier::enqueuePacketDataU32s);
PON_REF(0x000ED9C2, &CCourier::enqueuePacketEnd);
PON_REF(0x000EDE79, &CCourier::dequeuePacketDataF32);
PON_REF(0x000EE263, &CCourier::enqueuePacketDataF32);
