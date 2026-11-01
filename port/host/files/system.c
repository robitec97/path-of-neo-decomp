// system.c - the remaining XAPI system queries, answered like a European Xbox:
// XGetVideoStandard, XGetVideoFlags, XGetAudioFlags, XGetLanguage,
// XGetGameRegion, GetLocalTime, GetSystemTime, XLaunchNewImageA.
//
// Video: PAL-I with the PAL-60 flag. sgGraphicsDevice_Xbox::Init (0x0016218C)
// then sets up a 640x480 back buffer at 60 Hz, and IsPal50Hz (0x0003FA81) is
// false, so the game runs its 60 Hz timing. The other choices are worse for the
// port: PAL without PAL-60 runs the game at 50 Hz; NTSC with 480p (flag 8)
// makes the front buffer 720x480 (non-square pixels) and is not what a European
// console reports; the region (Europe) and the PAL standard belong together.
// Widescreen (flag 1) is off: the game's 4:3 image; PON_WIDESCREEN=1 turns it on.
//
// Language: English (XC_LANGUAGE_ENGLISH 1); PON_LANGUAGE=en|de|fr|es|it picks
// another of the European disc's languages (SetXboxLanguage 0x00156CF7 maps
// them in region 4 only). Audio: stereo, no AC-3/DTS.
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "files.h"
#include "threads.h"

#define XC_VIDEO_STANDARD_PAL_I 3
#define XC_VIDEO_FLAGS_WIDESCREEN 0x01
#define XC_VIDEO_FLAGS_PAL_60Hz 0x40
#define XC_AUDIO_FLAGS_STEREO 0
#define XC_LANGUAGE_ENGLISH 1
#define XC_GAME_REGION_RESTOFWORLD 4   // Europe (the certificate's region 0x4)

u32 w2c_pon_XGetVideoStandard(struct w2c_pon* ctx) {
    (void)ctx;
    return XC_VIDEO_STANDARD_PAL_I;
}

u32 w2c_pon_XGetVideoFlags(struct w2c_pon* ctx) {
    (void)ctx;
    static int wide = -1;
    if (wide < 0) {
        const char* e = getenv("PON_WIDESCREEN");
        wide = e && e[0] == '1';
        pon_log("sys", "video: PAL-I, PAL-60, 640x480%s", wide ? ", widescreen" : "");
    }
    return XC_VIDEO_FLAGS_PAL_60Hz | (wide ? XC_VIDEO_FLAGS_WIDESCREEN : 0);
}

u32 w2c_pon_XGetAudioFlags(struct w2c_pon* ctx) {
    (void)ctx;
    return XC_AUDIO_FLAGS_STEREO;
}

u32 w2c_pon_XGetLanguage(struct w2c_pon* ctx) {
    (void)ctx;
    static int lang;
    if (!lang) {
        static const struct {
            const char* code;
            int value;
        } langs[] = {{"en", 1}, {"ja", 2}, {"de", 3}, {"fr", 4}, {"es", 5}, {"it", 6}};
        const char* e = getenv("PON_LANGUAGE");
        lang = XC_LANGUAGE_ENGLISH;
        for (size_t i = 0; e && i < sizeof langs / sizeof *langs; i++)
            if (!strcasecmp(e, langs[i].code)) lang = langs[i].value;
        pon_log("sys", "language %d%s", lang, e ? " (PON_LANGUAGE)" : " (English)");
    }
    return (u32)lang;
}

u32 w2c_pon_XGetGameRegion(struct w2c_pon* ctx) {
    (void)ctx;
    return XC_GAME_REGION_RESTOFWORLD;
}

// SYSTEMTIME: wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds.
static void systemtime(u32 out, bool local) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    time_t t = ts.tv_sec;
    struct tm tm;
    if (local) localtime_r(&t, &tm);
    else gmtime_r(&t, &tm);
    wr16(out + 0, (u16)(tm.tm_year + 1900));
    wr16(out + 2, (u16)(tm.tm_mon + 1));
    wr16(out + 4, (u16)tm.tm_wday);
    wr16(out + 6, (u16)tm.tm_mday);
    wr16(out + 8, (u16)tm.tm_hour);
    wr16(out + 10, (u16)tm.tm_min);
    wr16(out + 12, (u16)tm.tm_sec);
    wr16(out + 14, (u16)(ts.tv_nsec / 1000000));
}

void w2c_pon_GetLocalTime_0017C77C(struct w2c_pon* ctx, u32 out) {
    (void)ctx;
    systemtime(out, true);
}

void w2c_pon_GetSystemTime(struct w2c_pon* ctx, u32 out) {
    (void)ctx;
    systemtime(out, false);
}

// The game launches only the dashboard's memory screen (sfMemoryCard_LaunchDashboard,
// 0x001553C6: reason 2, drive 'U', blocks needed) when the saves do not fit; the
// Xbox then leaves the game. The port reports enough free space, so this does
// not happen in practice; if it does, the game ends cleanly like on the console.
u32 w2c_pon_XLaunchNewImageA(struct w2c_pon* ctx, u32 image, u32 launch) {
    (void)ctx;
    const char* name = gstr(image);
    if (launch)
        pon_log("sys", "XLaunchNewImageA(%s): reason %u, parameters %u, %u", name ? name : "dashboard", rd32(launch),
                rd32(launch + 8), rd32(launch + 12));
    else
        pon_log("sys", "XLaunchNewImageA(%s)", name ? name : "dashboard");
    if (name) {
        pon_set_last_error(PON_ERROR_FILE_NOT_FOUND);
        return PON_ERROR_FILE_NOT_FOUND;
    }
    pon_log("sys", "the game asked for the Xbox dashboard: exiting");
    fflush(NULL);
    _exit(0);
}
