// RimTypes.h - the parts of the RIM script runtime that gameRimDialogLoader.cpp
// and the CGameRimExe* command files (src/unknown/gameRimExeAI.cpp,
// gameRimExeBgObj.cpp, gameRimExeCamera.cpp, gameRimExeGlobal.cpp) use.
//
// RIM scripts are lists of commands per frame; executor classes derived from
// CRimExecuteClass (RTTI) register one handler per command id. The runtime
// itself (rimRunTime.cpp and the code before it, 0x0012B5F2-...) is another
// module. The header name and all type and member names are descriptive;
// layouts are observed from the code that reads them.
#pragma once
#include <pon/pon.h>

// One argument of a command (8 bytes). The handlers check `type` before they
// read `value` (1 = integer; the other kinds are noted where they are used).
struct RimParam {
    s32 type;        // 0x00
    union {          // 0x04
        s32 i;
        f32 f;
        const char* s;
    };
};
PON_SIZE(RimParam, 8);

// Static description of a command kind (pointed to by RimCommand::m_def).
struct RimCommandDef {
    u8 m_00[0x10];
    u8 m_flags;      // 0x10: 0x40 = the dialog loader may preload its dialog (hypothesis)
};

// One command of a script.
struct RimCommand {
    u16 m_00;
    u16 id;            // 0x02: index into the executor's handler table
    u16 m_04;
    u16 numParams;     // 0x06
    RimParam* params;  // 0x08
    RimCommandDef* m_def;  // 0x0C
};
PON_OFFSET(RimCommand, id, 0x02);
PON_OFFSET(RimCommand, numParams, 0x06);
PON_OFFSET(RimCommand, params, 0x08);
PON_OFFSET(RimCommand, m_def, 0x0C);

// The commands of one frame (8 bytes).
struct RimFrame {
    u16 frame;            // 0x00
    u16 numCommands;      // 0x02
    RimCommand* commands; // 0x04
};
PON_SIZE(RimFrame, 8);

struct RimLocals;   // gameRimExeAI.h
struct CRim;

// Identification block of a script: name first (printed with %s by the RIM
// log, 0x0012B5F2), an id at 0x68 and the objects the script declares.
struct RimHeader {
    char name[0x44];
    CRim* rim;            // 0x44: the running script (its frame is logged by HIDE / UNHIDE,
                          //       gameRimExeBgObj.cpp; hypothesis)
    u8 m_48[0x4C - 0x48];
    f32 pos[3];           // 0x4C: the script's position (critter commands of gameRimExeGlobal.cpp)
    u8 m_58[0x68 - 0x58];
    s32 id;               // 0x68
    RimLocals* locals;    // 0x6C: searched before the level's zones
};
PON_OFFSET(RimHeader, rim, 0x44);
PON_OFFSET(RimHeader, pos, 0x4C);
PON_OFFSET(RimHeader, id, 0x68);
PON_OFFSET(RimHeader, locals, 0x6C);

// A running script. The current one is at 0x0030F77C.
struct CRim {
    u8 m_00[0x04];
    u16 flags;            // 0x04: 0x1000: log movement commands
    u8 m_06[0x0C - 0x06];
    s16 frame;            // 0x0C: current frame (printed by the RIM log)
    s16 m_0E;             // 0x0E: set to the frame by RIM GLOBAL command 0x37 (go to frame)
    u16 frameIndex;       // 0x10: index into frames of the current frame (command 0x37)
    u8 m_12[0x16 - 0x12];
    u16 numFrames;        // 0x16
    u8 m_18[0x1C - 0x18];
    RimFrame* frames;     // 0x1C
    s32 m_20;             // 0x20: cleared by command 0x37
    RimHeader* header;    // 0x24
};
PON_OFFSET(CRim, flags, 0x04);
PON_OFFSET(CRim, frame, 0x0C);
PON_OFFSET(CRim, frameIndex, 0x10);
PON_OFFSET(CRim, numFrames, 0x16);
PON_OFFSET(CRim, m_20, 0x20);
PON_OFFSET(CRim, frames, 0x1C);
PON_OFFSET(CRim, header, 0x24);

extern CRim* g_currentRim;
PON_REF(0x0030F77C, &g_currentRim);
