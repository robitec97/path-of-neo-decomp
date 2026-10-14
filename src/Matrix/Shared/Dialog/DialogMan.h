// DialogMan.h - CDialogMan (Z:\M3\Code\Matrix\Shared\Dialog\DialogMan.cpp,
// 0x00148636-0x0014A137): characters' spoken lines ("shouts"). Default lines
// are per voice (67 voices, common\Dialog\DefaultLines\<voice>_1.bin) and
// dialog id (137 ids, each with a global repeat timeout from
// RepeatTimeouts.bin); custom lines (CustomLinesV2.bin) are presets played by
// scripts. Running shouts are CDialogTracker records in an SUList.
//
// Class names from RTTI (CDialogMan, CDialogTracker) and the messages' method
// names (registerCallback, resetDefaultRepeatTimeoutGlobal,
// resetDefaultRepeatTimeout, stifleCustom, stifleCustomActorless,
// getIsShoutingCustom, loadLines, setup, shout, shoutDefault,
// shoutCustomActorless); other names are descriptive.
#pragma once
#include <pon/pon.h>

#include "SU/SUList.h"

#define DIALOG_VOICE_COUNT 0x43
#define DIALOG_ID_COUNT 0x89

// A default line (0x14 bytes, records of the voice files, terminated by voice -1).
struct DialogLine {
    s8 m_voice;            // 0x00
    s8 m_dialogId;         // 0x01
    s8 m_priority;         // 0x02
    s8 m_chance;           // 0x03: added to the caller's chance (0..100)
    u16 m_timer;           // 0x04: reset when spoken (the repeat test compares it with its own sign)
    s16 m_maxDistance;     // 0x06
    s16 m_preset1;         // 0x08
    s16 m_weight1;         // 0x0A: weights sum to 100; negated while the preset was the last one used
    s16 m_preset2;         // 0x0C
    s16 m_weight2;         // 0x0E
    s16 m_preset3;         // 0x10
    s16 m_weight3;         // 0x12
};
PON_SIZE(DialogLine, 0x14);

// A custom line (8 bytes, CustomLinesV2.bin).
struct DialogCustomLine {
    s16 m_preset;          // 0x00
    s16 m_02;
    u32 m_priority;        // 0x04
};
PON_SIZE(DialogCustomLine, 8);

class CDialogTracker {
public:
    CDialogTracker();                              // 0x00148636
    virtual ~CDialogTracker() { __asm__ volatile(""); }   // inline; deleting destructor 0x001488A9
    CDialogTracker& operator=(const CDialogTracker& other);   // 0x00148663

    u32 m_flags;           // 0x04: bit 0 started
    s32 m_dialogId;        // 0x08
    void* m_actor;         // 0x0C: SX2Actor (+0xCC position, +0x4E4 distance scale)
    DialogLine* m_line;    // 0x10: default line, or
    DialogCustomLine* m_custom;   // 0x14: custom line
    s32 m_subtitle;        // 0x18: subtitle text, -1
    s32 m_sound;           // 0x1C: sound handle, -1 when finished
    s32 m_frames;          // 0x20: frames since it finished, -1 while playing
    s32 m_state;           // 0x24: callback state (2 at creation)
};
PON_SIZE(CDialogTracker, 0x28);

// The sound callback (passed to the engine's play).
typedef void (*DialogSoundCallback)(s32 event, s32 a2, s32 sound, SUListNode<CDialogTracker>* tracker, s32 a5);
// The game's callback (+0x260): (state, tracker, a3).
typedef void (*DialogCallback)(s32 state, SUListNode<CDialogTracker>* tracker, s32 a3);

class CDialogMan {
public:
    CDialogMan();                                  // 0x001494A0
    virtual ~CDialogMan();                         // 0x0014970E (deleting 0x001498A4)

    static BOOL Create();                          // 0x00149542
    static CDialogMan* GetInstance();              // 0x00149747
    BOOL registerCallback(DialogCallback callback);         // 0x001486A6
    BOOL resetDefaultRepeatTimeoutGlobal(s32 dialogId);     // 0x001486CB
    BOOL resetDefaultRepeatTimeout(s32 dialogId, s32 voice);   // 0x001488C6
    BOOL Update();                                 // 0x00148C1F
    bool IsCustomLoaded(s32 dialogId);             // 0x00148D5F
    BOOL PauseShout(SUListNode<CDialogTracker>* tracker);   // 0x00148DA7 (does not use `this`)
    BOOL StopShout(SUListNode<CDialogTracker>* tracker);    // 0x00148DD6
    BOOL UpdateShout(SUListNode<CDialogTracker>* tracker);  // 0x00148E7E (does not use `this`)
    BOOL stifleDefault(void* actor, s32 voice, s32 dialogId);  // 0x00148F78
    BOOL stifleCustom(void* actor, s32 dialogId);  // 0x00148FDE
    BOOL stifleCustomActorless(s32 dialogId);      // 0x00149062
    BOOL getIsShoutingCustom(void* actor, s32 dialogId, BOOL* shouting);   // 0x001490D8
    BOOL getIsShoutingCustomActorless(s32 dialogId, BOOL* shouting);       // 0x00149182
    BOOL loadLines(s32 voice, u8* buffer, u32 size);   // 0x0014932A
    BOOL unloadLines(s32 voice);                   // 0x00149456
    BOOL shutdown();                               // 0x001495B5
    BOOL loadLines(s32 voice);                     // 0x00149622
    BOOL setup(BOOL loadDefaultLines);             // 0x00149752
    static void SoundCallback(s32 event, s32 a2, s32 sound, SUListNode<CDialogTracker>* tracker, s32 a5);  // 0x001498C0
    BOOL shout(s32 dialogId, DialogLine* line, DialogCustomLine* custom, s32 preset, void* actor);   // 0x00149B5A
    BOOL shoutDefault(void* actor, s32 voice, s32 dialogId, s32 chance, f32 distance);   // 0x00149CD3
    bool shoutCustom(void* actor, s32 dialogId);   // 0x00149FF9
    bool shoutCustomActorless(s32 dialogId);       // 0x0014A0B2
    BOOL IsVoiceLoaded(s32 voice);                 // 0x00148B11

    BOOL m_isSetup;                                // 0x004
    SUList<CDialogTracker> m_trackers;             // 0x008
    SUList<DialogLine>* m_lines;                   // 0x028: [DIALOG_VOICE_COUNT]
    DialogCustomLine* m_customLines;               // 0x02C
    u32 m_customLineCount;                         // 0x030
    s32 m_customShouts;                            // 0x034: custom shouts playing (the music ducks while > 0)
    u32* m_repeatTimeouts;                         // 0x038: [DIALOG_ID_COUNT]
    u32 m_timers[DIALOG_ID_COUNT];                 // 0x03C
    DialogCallback m_callback;                     // 0x260
};
PON_OFFSET(CDialogMan, m_trackers, 0x08);
PON_OFFSET(CDialogMan, m_lines, 0x28);
PON_OFFSET(CDialogMan, m_timers, 0x3C);
PON_OFFSET(CDialogMan, m_callback, 0x260);
PON_SIZE(CDialogMan, 0x264);

extern CDialogMan* g_dialogMan;                    // 0x0030FDE4
