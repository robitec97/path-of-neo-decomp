// RimTrace.cpp - the RIMTRACE debug print and the small utilities linked after
// it (0x00117227-0x00117478): colour packing, a date/time snapshot, and the
// suTimer stopwatch.
//
// Placement (observed): this code lies between SU_DataSet.cpp (ends at
// 0x00117226) and SUString.cpp (starts at 0x00117479), so it belongs to the SU
// module, but no __FILE__ string names its file(s). Whether it is one
// translation unit or several (e.g. a separate one for suTimer) is not known;
// the file name is descriptive. RimTrace's buffer (0x0030D570) is the next BSS
// object after SU_DataSet.cpp's; suTimer's seconds-per-tick (0x002D7A08, 1.0f)
// sits in .data right before suTimer's RTTI type descriptor.
#include <pon/pon.h>

#include "RimTrace.h"

typedef __builtin_va_list va_list;

extern "C" {
int vsprintf(char* buffer, const char* format, va_list args);   // CRT, 0x001FACF6 (config/symbols.tsv)

// XAPI (config/symbols.d/RimTrace.tsv).
struct SYSTEMTIME {
    u16 wYear;
    u16 wMonth;
    u16 wDayOfWeek;
    u16 wDay;
    u16 wHour;
    u16 wMinute;
    u16 wSecond;
    u16 wMilliseconds;
};
union LARGE_INTEGER {
    struct {
        u32 LowPart;
        s32 HighPart;
    };
    s64 QuadPart;
};
void __stdcall GetSystemTime(SYSTEMTIME* time);                     // 0x0017C274
BOOL __stdcall QueryPerformanceCounter(LARGE_INTEGER* count);       // 0x0017CF61
BOOL __stdcall QueryPerformanceFrequency(LARGE_INTEGER* frequency); // 0x0017CF72
}

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// ---- RIMTRACE -----------------------------------------------------------------------
// Formats into a buffer that nothing in this build reads (the output call is
// compiled out of the retail build). Size unknown: at most 0x2200 bytes (the next
// BSS object is at 0x0030F770).
PON_DATA(0x0030D570) static char s_rimTraceBuffer[0x2000];

// PON_TEST: args={0|0x40000100},int,int ret=void poke=0x40000100:0x00006425
PON_FUNC(0x00117227) void RimTrace(const char* format, ...) {
    if (format == NULL) {
        RimTrace("BUG! Some programmer made a mistake, and put an RIMTRACE(NULL) somewhere\n");
        return;
    }
    va_list args;
    __builtin_va_start(args, format);
    vsprintf(s_rimTraceBuffer, format, args);
    __builtin_va_end(args);
}

// ---- colour ------------------------------------------------------------------------------
// An RGBA colour of floats (type and member names descriptive).
struct ColourF {
    f32 r, g, b, a;
    u32 PackARGB() const;
};

static inline f32 Saturate(f32 v) {
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

// Clamps each channel to [0, 1] and packs it as 0xAARRGGBB. MSVC multiplies on
// the x87 stack and truncates with __ftol2 (the low 32 bits of a 64-bit
// conversion, so a NaN channel gives 0).
// PON_TEST: conv=thiscall ret=int seeds=256
// PON_TEST: poke=0x4F000100:{0x3F800000|0x3F000000|0x3F7FFFFF|0x3C000001|0xBF800000|0x40000000|0x7FC00000|0x00000001}
// PON_TEST: poke=0x4F000104:{0x3F800000|0x3F000000|0x3F7FFFFF|0x3C000001|0xBF800000|0x40000000|0x7FC00000|0x3E4CCCCD}
// PON_TEST: poke=0x4F000108:{0x3F800000|0x3F000000|0x3F7FFFFF|0x3C000001|0xBF800000|0x40000000|0xFFC00000|0x3F4CCCCD}
// PON_TEST: poke=0x4F00010C:{0x3F800000|0x3F000000|0x3F7FFFFF|0x3C000001|0xBF800000|0x40000000|0x7F800000|0x3DCCCCCD}
PON_FUNC(0x00117251) u32 ColourF::PackARGB() const {
    f32 ca = Saturate(a);
    f32 cr = Saturate(r);
    f32 cg = Saturate(g);
    f32 cb = Saturate(b);
    u32 argb = (u32)(s64)((x87)ca * 255.0f);
    argb = argb << 8 | (u32)(s64)((x87)cr * 255.0f);
    argb = argb << 8 | (u32)(s64)((x87)cg * 255.0f);
    return argb << 8 | (u32)(s64)((x87)cb * 255.0f);
}

// ---- date and time ------------------------------------------------------------------------
// A broken-down date (names descriptive; only users: 0x001186F6).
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
PON_SIZE(SysDateTime, 0x1C);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00117326) SysDateTime::SysDateTime()
    : day(0), dayOfWeek(0), month(0), year(2000), hour(0), minute(0), second(0) {}

// PON_TEST: args=ptr ret=void out=0x0017C274:0@0:int out=0x0017C274:0@4:int out=0x0017C274:0@8:int out=0x0017C274:0@12:int
PON_FUNC(0x00117343) void SysDateTime_GetSystemTime(SysDateTime* out) {
    SYSTEMTIME st;
    GetSystemTime(&st);
    out->dayOfWeek = st.wDayOfWeek;
    out->day = st.wDay;
    out->month = st.wMonth;
    out->year = st.wYear;
    out->hour = st.wHour;
    out->minute = st.wMinute;
    out->second = st.wSecond;
}

// ---- suTimer -------------------------------------------------------------------------------
// A stopwatch in seconds (class name from RTTI, vftable 0x002A0AFC; method
// names descriptive). A global instance lives at 0x003126BC.
class suTimer {
public:
    suTimer();                       // 0x001173B2
    virtual ~suTimer();              // slot 0: 0x0011745C (deleting); out of line 0x001173FF
    virtual void Start();            // slot 1
    virtual void Stop();             // slot 2
    virtual x87 GetSeconds();        // slot 3: unrounded x87 result
    virtual x87 GetMilliseconds();   // slot 4: unrounded x87 result
    virtual bool IsRunning();        // slot 5

    f32 m_start;                     // 0x04: seconds
    f32 m_stop;                      // 0x08: seconds
    bool m_running;                  // 0x0C
};
PON_SIZE(suTimer, 0x10);

PON_DATA(0x002D7A08) static f32 s_secondsPerTick = 1.0f;

// The performance counter as a floating-point tick count (returned in ST0).
// Probably static in the original (only suTimer calls it); external here so
// the harness can validate it.
// PON_TEST: ret=double out=0x0017CF61:0@0:int out=0x0017CF61:0@4:int
PON_FUNC(0x00117387) x87 suTimer_PerformanceCount() {
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    return (x87)count.HighPart * 4294967296.0 + (x87)count.LowPart;
}

// PON_TEST: conv=thiscall ret=ptr out=0x0017CF72:0@0:int out=0x0017CF72:0@4:int
PON_FUNC(0x001173B2) suTimer::suTimer() : m_start(0.0f), m_stop(0.0f), m_running(false) {
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    s_secondsPerTick = (f32)(1.0f / (x87)frequency.LowPart);
}

// PON_TEST: conv=thiscall ret=bool
PON_FUNC(0x001173FB) bool suTimer::IsRunning() {
    return m_running;
}

// Inline: the deleting destructor (0x0011745C) contains it; the out-of-line
// copy (0x001173FF) is called from the global timer's atexit handler. The
// empty statement keeps clang from skipping the vptr store MSVC makes.
inline __attribute__((used)) suTimer::~suTimer() {
    ;
}

// PON_TEST: conv=thiscall ret=double poke=0x4F000104:{0x3F800000|0x47C35000|0x3DCCCCCD|0x4B000001|0x2EDBE6FF}
// PON_TEST: poke=0x4F000108:{0x40000000|0x3F800001|0x47C35001|0x00000000|0x4CBEBC20}
PON_FUNC(0x00117406) x87 suTimer::GetSeconds() {
    return (x87)m_stop - (x87)m_start;
}

// PON_TEST: conv=thiscall ret=double poke=0x4F000100:0x002A0AFC
PON_FUNC(0x0011740D) x87 suTimer::GetMilliseconds() {
    return GetSeconds() * 1000.0f;
}

// PON_TEST: conv=thiscall ret=void poke=0x002D7A08:{0x3F800000|0x30BB5D2F|0x3DCCCCCD}
PON_FUNC(0x00117419) void suTimer::Start() {
    m_running = true;
    m_start = 0.0f;
    m_stop = 0.0f;
    m_start = (f32)(suTimer_PerformanceCount() * s_secondsPerTick);
}

// PON_TEST: conv=thiscall ret=void poke=0x002D7A08:{0x3F800000|0x30BB5D2F|0x3DCCCCCD}
PON_FUNC(0x00117441) void suTimer::Stop() {
    m_stop = (f32)(suTimer_PerformanceCount() * s_secondsPerTick);
    m_running = false;
}
