// Thread.cpp - CThread (0x000F042A-0x000F061F, between CSleeper's file and
// CTicker's). See Thread.h.
#include "NoisePilot3/unknown/Thread.h"

#include "NoisePilot3/unknown/Sleeper.h"
#include "unknown/RimTrace.h"


// One frame at 60 Hz, in microseconds.
#define NP3_THREAD_POLL_US 16666

// "thread": a set-up CThread at `this` (procedure and context pointers, event
// and thread handles); the quit/finished flags vary.
// PON_FIXTURE thread: poke=0x4F000100:0x0029B94C poke=0x4F000104:{0|1|1} poke=0x4F000108:{0x80000000|2}
// PON_FIXTURE thread: poke=0x4F00010C:{0xFFFFFFFF|16666} poke=0x4F000110:{0|1} poke=0x4F000114:{0|1|1}
// PON_FIXTURE thread: poke=0x4F000118:0x00402000 poke=0x4F00011C:0x40500100
// PON_FIXTURE thread: poke=0x4F000120:{0|0x1234|0x1234} poke=0x4F000124:{0|0x5678} poke=0x4F000128:{0xFFFFFFFF|7}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000F042A) CThread::CThread() {
    m_period = 0xFFFFFFFF;
    m_threadId = 0xFFFFFFFF;
    m_isSetup = 0;
    m_quit = 0;
    m_proc = NULL;
    m_context = NULL;
    m_event = NULL;
    m_thread = NULL;
    m_priority = (s32)0x80000000;
    m_finished = 1;
}

// Wakes the thread and waits until its last call (mode 3) is done. The stub of
// sleep() writes 1 through its argument (16666) plus an offset, i.e. into
// m_finished (0x4F000114): the thread finishes while this one sleeps.
// PON_TEST: conv=thiscall ret=int use=thread seeds=128 execute=0x0002BEFB poke=0x002EB6A4:0x40600100
// PON_TEST: out=0x000F0405:0@0x4EFFBFFA:1
PON_FUNC(0x000F0466) BOOL CThread::shutdown() {
    m_quit = 1;
    if (m_event) {
        SetEvent(m_event);
        while (m_finished == 0)
            CSleeper::getInstance()->sleep(NP3_THREAD_POLL_US);
        CloseHandle(m_event);
        m_event = NULL;
        m_thread = NULL;
    }
    m_period = 0xFFFFFFFF;
    m_proc = NULL;
    m_context = NULL;
    m_isSetup = 0;
    m_priority = (s32)0x80000000;
    return TRUE;
}

// The thread start routine (CreateThread's argument in setup). It ends with
// ExitThread(0), which never returns (config/noreturn.tsv: the run ends at that
// call). The test drives both loops through the stubs: the sleep stub writes
// m_isSetup (its microseconds argument 0x411A plus 0x3FFFBFEA is &m_isSetup),
// m_event points at m_quit so the wait stub writes it, and m_proc is an address
// without code (the XBE header), stubbed as a plain callback.
// PON_TEST: conv=stdcall args=ptr ret=int seeds=128
// PON_TEST: poke=0x40000104:{0|1|1} out=0x000F0405:0@0x3FFFBFEA:{0|1|1}
// PON_TEST: poke=0x4000010C:{0|999|1000|1999|16666|0xFFFFFFFF} poke=0x40000118:0x00010000
// PON_TEST: poke=0x40000120:0x40000110 out=0x0017C0CB:0@0:{0|1|1} poke=0x40000110:{0|1|1}
PON_FUNC(0x000F04C4) DWORD __stdcall CThread::threadProc(void* param) {
    CThread* thread = (CThread*)param;
    while (thread->m_isSetup == 0)
        CSleeper::getInstance()->sleep(NP3_THREAD_POLL_US);
    s32 mode = 1;
    for (;;) {
        thread->m_proc(thread->m_context, mode);
        u32 ms = thread->m_period / 1000;
        WaitForSingleObject(thread->m_event, ms > 1 ? ms : 1);
        if (thread->m_quit == 1)
            break;
        mode = 2;
    }
    thread->m_proc(thread->m_context, 3);
    thread->m_finished = 1;
    ExitThread(0);
    return 0;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000F052C) CThread::~CThread() {
    shutdown();
}

// PON_TEST: conv=thiscall args=ptr,ptr,{0|2|-2},{0|16666|33333} ret=int seeds=128 use=thread
// PON_TEST: stub=0x0017BFB4:{0|0x1234|0x1234|0x1234} stub=0x0017BF39:{0|0x5678|0x5678} stub=0x0017BC57:{0|1|1}
PON_FUNC(0x000F0564) BOOL CThread::setup(Proc proc, void* context, s32 priority, u32 period) {
    BOOL result = FALSE;
    const char* error;
    if (m_isSetup == 1)
        return TRUE;
    m_priority = priority;
    m_period = period;
    m_proc = proc;
    m_quit = 0;
    m_context = context;
    m_event = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (m_event == NULL) {
        error = "CThread::setup():  Failed to setup thread event!\n";
    } else {
        m_thread = CreateThread(NULL, 0, threadProc, this, 0, &m_threadId);
        if (m_thread == NULL) {
            error = "CThread::setup():  Failed to create thread!\n";
        } else if (!SetThreadPriority(m_thread, priority)) {
            error = "CThread::setup():  Failed to boost secondary thread priority!\n";
        } else {
            m_finished = 0;
            m_isSetup = 1;
            return TRUE;
        }
    }
    RimTrace(error);
    shutdown();
    return result;
}
