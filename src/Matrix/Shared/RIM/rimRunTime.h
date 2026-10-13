// rimRunTime.h - loading of RIM script files and the run-time object that holds
// the level's global scripts and the scripts actors run ("ActorRim").
//
// File: Z:\M3\Code\Matrix\Shared\RIM\rimRunTime.cpp (__FILE__ of the script copies
// allocated in 0x0012C744 and 0x0012CC6A). The running-script class is probably
// called CRimRunTime (its copies are allocated as "CRimRunTimeCpy"); RimTypes.h
// calls it CRim and RimExecute.cpp RimRun. The run-time object at 0x0030F7B4 has
// no RTTI and no name string: RimRunTimeManager is descriptive. Member names are
// descriptive unless noted; layouts are observed from the code.
//
// The file starts at 0x0012C522 (the script copy constructor) and ends at
// 0x0012CE66 (the run-time object's constructor).
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/RIM/RimTypes.h"
#include "SU/SU_LinkList.h"

// ---- script data -----------------------------------------------------------------------
// A track of a script (0x28 bytes; gameRimExeAI.h's RimContext): the object a
// command drives, or a group of tracks. In a script file `children` holds track
// indices; loading turns them into pointers.
struct RimRtTrack {
    char name[0x14];              // 0x00
    u16 numChildren;              // 0x14
    u8 m_16[0x24 - 0x16];
    RimRtTrack** children;        // 0x24
};
PON_SIZE(RimRtTrack, 0x28);
PON_OFFSET(RimRtTrack, numChildren, 0x14);
PON_OFFSET(RimRtTrack, children, 0x24);

// A command as stored in a script file (RimTypes.h's RimCommand): `track` is a
// track index until loading turns it into a pointer (RimCommand::m_def).
struct RimRtCommand {
    u16 m_00;
    u16 id;                       // 0x02
    u16 flags;                    // 0x04
    u16 numParams;                // 0x06
    RimParam* params;             // 0x08
    RimRtTrack* track;            // 0x0C
};
PON_SIZE(RimRtCommand, 0x10);

// The commands of one frame (RimTypes.h's RimFrame).
struct RimRtFrame {
    u16 frame;                    // 0x00
    u16 numCommands;              // 0x02
    RimRtCommand* commands;       // 0x04
};
PON_SIZE(RimRtFrame, 8);

struct RimRtHeader;

// A running script (RimTypes.h's CRim). A script file starts with one (0x28
// bytes), followed by its tracks, the tracks' child index lists, the frames,
// the commands of all frames and their parameters, in that order, and for
// scripts with header flag 0x200 a trigger record.
struct RimRtScript {
    // 0x0012C522 (thiscall, ret 4): a copy that shares the source's tracks and
    // frames: flag 0x800, time and frame counters cleared, frame before = -1.
    RimRtScript(const RimRtScript& src);
    // 0x0012C593 (thiscall, ret 4): keeps the frame as the previous one.
    void SetFrame(s16 frame);

    u16 m_00;                     // 0x00
    u16 m_02;                     // 0x02
    u16 flags;                    // 0x04: 0x800 a copy sharing another script's data (loading
                                  //       does not relocate it); 0x204 set on global scripts;
                                  //       0x10 / 0x04 cleared when an actor starts it; 0x1000 log;
                                  //       0x2000 sound bank loading (RimExecute.md has the others)
    u16 lastFrame;                // 0x06
    f32 time;                     // 0x08
    s16 frame;                    // 0x0C
    s16 prevFrame;                // 0x0E
    u16 frameIndex;               // 0x10
    u8 flags12;                   // 0x12: 1 = actor script (several actors may run copies)
    u8 m_13;
    u16 numTracks;                // 0x14
    u16 numFrames;                // 0x16
    RimRtTrack* tracks;           // 0x18: shared by a script and its copies
    RimRtFrame* frames;           // 0x1C
    RimRtFrame* executed;         // 0x20: the frame record executed last (RimExecute.cpp)
    RimRtHeader* header;          // 0x24
};
PON_SIZE(RimRtScript, 0x28);
PON_OFFSET(RimRtScript, flags, 0x04);
PON_OFFSET(RimRtScript, prevFrame, 0x0E);
PON_OFFSET(RimRtScript, flags12, 0x12);
PON_OFFSET(RimRtScript, numTracks, 0x14);
PON_OFFSET(RimRtScript, tracks, 0x18);
PON_OFFSET(RimRtScript, header, 0x24);

// The 0x7C-byte script header placed in a level zone or loaded as a global
// script (RimTypes.h's RimHeader, gameRimExeAI.h's RimRimRef, gameRimExeRim.h's
// RimScript), with the fields loading uses.
struct RimRtHeader {
    char name[0x40];              // 0x00: the file is levels\rims\<name>.rim_5
    u32 flags;                    // 0x40: 0x200 the file ends with a trigger; 0x204 set on global
                                  //       scripts; 0x100 selects a variant (level loader 0x000C25AE)
    RimRtScript* rim;             // 0x44: the running script
    u8 m_48[0x68 - 0x48];
    s32 id;                       // 0x68: handle (hash of the name)
    void* group;                  // 0x6C: owning group (NULL: the zone or the run-time object)
    void* trigger;                // 0x70: the trigger record of the file (flag 0x200)
    void* objects;                // 0x74: data after the trigger (object table, RimExecute.cpp)
    s32 sound;                    // 0x78: sound bank handle (-1: none)
};
PON_SIZE(RimRtHeader, 0x7C);
PON_OFFSET(RimRtHeader, flags, 0x40);
PON_OFFSET(RimRtHeader, rim, 0x44);
PON_OFFSET(RimRtHeader, id, 0x68);
PON_OFFSET(RimRtHeader, group, 0x6C);
PON_OFFSET(RimRtHeader, trigger, 0x70);
PON_OFFSET(RimRtHeader, objects, 0x74);
PON_OFFSET(RimRtHeader, sound, 0x78);

// The level's script pack ("rimpack", levels\<level>.rmp_5, pointer at
// 0x0030F7A0 while the level loader runs): count, then one record per script
// file: hash of the script name, offset of its data in the pack and size.
struct RimPackEntry {
    u32 hash;                     // 0x00
    s32 offset;                   // 0x04
    u32 size;                     // 0x08
};
struct RimPack {
    s32 count;                    // 0x00
    RimPackEntry entries[1];      // 0x04
};

// A record of levels\_global.rmp_5: count, then these, then the scripts' data.
struct RimGlobalRecord {
    char name[0x20];              // 0x00
    s32 id;                       // 0x20
    RimRtScript* rim;             // 0x24: offset in the file until loading adds the file's address
};
PON_SIZE(RimGlobalRecord, 0x28);

// The actor fields the run-time object uses (SX3Player.h's SX2Actor,
// gameRimExeAI.h's RimActor).
struct RimRtActor {
    u8 m_000[0x494];
    s32 handle;                   // 0x494
    u8 m_498[0x4C8 - 0x498];
    u32 miscFlags;                // 0x4C8: 0x400 = runs no actor scripts
};
PON_OFFSET(RimRtActor, handle, 0x494);
PON_OFFSET(RimRtActor, miscFlags, 0x4C8);

// ---- the two lists ---------------------------------------------------------------------
// A cached script file ("RimLoadData", list at 0x0030F7A4), found by a hash: the
// script name's for pack entries, the file path's for files.
struct RimLoadData {
    RimLoadData() { data = NULL; }
    ~RimLoadData();               // 0x0012C5D1: frees `data` only when 0x002EEC64 is clear and the
                                  //   RIM debug mode (debugsettings +0x2EC) is 1-3
    u32 hash;                     // 0x00
    s32 users;                    // 0x04: further users of a cached file
    void* data;                   // 0x08
    u32 size;                     // 0x0C: 0 for pack entries
};
PON_SIZE(RimLoadData, 0x10);

// A script an actor runs ("ActorRim", RimRunTimeManager::m_actorRims): the
// actor, a value given by the caller (-1 or 10 at the call sites) and the actor's
// copy of the script, deleted with the entry (0x0012C666).
struct RimActorRim {
    RimActorRim() {
        actor = NULL;
        rim = NULL;
    }
    ~RimActorRim();               // 0x0012C666
    RimRtActor* actor;            // 0x00
    s32 param;                    // 0x04
    RimRtScript* rim;             // 0x08
};
PON_SIZE(RimActorRim, 0x0C);

// The SU_LinkList instances of this file: the RimLoadData node destructor,
// NewNode, Clear, AddTail and the list destructor; the ActorRim list's NewNode
// and AddTail. The ActorRim list's Clear / Remove (and its node destructor) are
// gameRimExeGlobal.cpp's RimNimList instances (0x00126CB3 / 0x00126CD5).
template <> SULinkNode<RimLoadData>::~SULinkNode();                                                     // 0x0012C62D
template <> SULinkNode<RimLoadData>* SU_LinkList<RimLoadData>::NewNode(Node* prev, Node* next, const char* name);   // 0x0012C675
template <> void SU_LinkList<RimLoadData>::Clear();                                                     // 0x0012C6AC
template <> RimLoadData* SU_LinkList<RimLoadData>::AddTail(const char* name);                           // 0x0012C6DC
template <> SULinkNode<RimActorRim>* SU_LinkList<RimActorRim>::NewNode(Node* prev, Node* next, const char* name);   // 0x0012C704
template <> RimActorRim* SU_LinkList<RimActorRim>::AddTail(const char* name);   // 0x0012CC42
template <> void SU_LinkList<RimActorRim>::Clear();
template <> void SU_LinkList<RimActorRim>::Remove(Node* node);
// ~SU_LinkList<RimLoadData> and ~SU_LinkList<RimActorRim> are inline (Clear);
// their out-of-line copies (0x0012C73F, 0x0012CD1F) are defined in rimRunTime.cpp.

// ---- the run-time object ---------------------------------------------------------------
class RimRunTimeManager {
public:
    RimRunTimeManager();                                    // 0x0012CE48
    ~RimRunTimeManager();                                   // 0x0012CD24

    void LoadGlobals();                                     // 0x0012CB3C: levels\_global.rmp_5
    void AddActorRim(s32 id, RimRtActor* actor, s32 param); // 0x0012CC6A: "ADDACTORRIM"
    bool RemoveActorRim(s32 id, RimRtActor* actor);         // 0x0012CD6B: "REMOVEACTORRIM"
    bool RemoveRim(RimRtScript* rim);                       // 0x0012CDF2: drops the entry of an actor's copy
    bool RemoveActor(RimRtActor* actor);                    // 0x0012CE1D: drops every entry of an actor
    RimRtScript* FindRim(s32 id);                           // 0x0012C5FE: running script of a global script
    void RunActorRims();                                    // 0x0012C635: runs each actor's copy

    void* m_file;                       // 0x00: levels\_global.rmp_5
    s32 m_numScripts;                   // 0x04
    RimRtHeader* m_scripts;             // 0x08: "globalsx2rim"
    RimActorRim* m_current;             // 0x0C (0x0030F7C0): the entry RunActorRims is running
    SU_LinkList<RimActorRim> m_actorRims;   // 0x10 (0x0030F7C4)
    RimGlobalRecord* m_records;         // 0x20: the records in m_file
};
PON_SIZE(RimRunTimeManager, 0x24);
PON_OFFSET(RimRunTimeManager, m_current, 0x0C);
PON_OFFSET(RimRunTimeManager, m_actorRims, 0x10);
PON_OFFSET(RimRunTimeManager, m_records, 0x20);

extern RimRunTimeManager g_rimRunTime;  // 0x0030F7B4

// 0x0012C744: loads (or, with `inPlace`, only relocates) the script of a header.
bool Rim_Load(RimRtHeader* header, bool reload, bool inPlace);
// 0x0012CB32: frees the cached script files.
void Rim_FreeLoadData();
// 0x0012C5A7: the callback of a script's sound bank load (gameRimExeSound.cpp's
// RimWadCallback): states 0-2 end the loading (flag 0x2000), state 2 also
// forgets the bank.
void Rim_SoundBankCallback(s32 state, s32 a2, RimRtScript* rim);
