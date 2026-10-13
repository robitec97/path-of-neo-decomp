// Thread.h - CThread, NoisePilot3's worker thread: calls a procedure once with
// mode 1, then with mode 2 after every wait on its event (signalled, or a
// period elapsed), and with mode 3 when asked to quit (functions
// 0x000F042A-0x000F061F).
//
// Class name and base from RTTI (.?AVCThread@@, base CHeapBase, vftable
// 0x0029B94C: scalar deleting destructor 0x000F0604); setup() from its messages
// ("CThread::setup():  Failed to create thread!"). Member names and the mode
// meanings (1 start, 2 update, 3 stop) are descriptive. File name after the
// class; directory unknown.
#pragma once
#include "NoisePilot3/unknown/NP3Xapi.h"
#include "NoisePilot3/unknown/HeapBase.h"

class CThread : public CHeapBase {
public:
    // The thread procedure (cdecl): mode 1 first, 2 on every wakeup, 3 last.
    typedef void (*Proc)(void* context, s32 mode);

    CThread();              // 0x000F042A
    virtual ~CThread();     // 0x000F052C: shutdown()
    BOOL shutdown();        // 0x000F0466
    BOOL setup(Proc proc, void* context, s32 priority, u32 period);   // 0x000F0564
    static DWORD __stdcall threadProc(void* thread);                  // 0x000F04C4

    u32 m_isSetup;      // 0x04
    s32 m_priority;     // 0x08 0x80000000 when not set up
    u32 m_period;       // 0x0C wait time in microseconds (-1 when not set up)
    u32 m_quit;         // 0x10 set by shutdown(); the thread then stops
    u32 m_finished;     // 0x14 set by the thread after its last call
    Proc m_proc;        // 0x18
    void* m_context;    // 0x1C
    HANDLE m_event;     // 0x20 wakes the thread
    HANDLE m_thread;    // 0x24
    DWORD m_threadId;   // 0x28 -1 when not set up
};
PON_SIZE(CThread, 0x2C);
