// rimRunTime.cpp - running-script objects, loading of RIM script files, the
// level's global scripts and the scripts actors run (0x0012C522-0x0012CE66 of
// Z:\M3\Code\Matrix\Shared\RIM\rimRunTime.cpp).
//
// Bounds (observed): the file's __FILE__ string (0x002A7514) is used by the
// script copies of 0x0012C744 and 0x0012CC6A; its .rdata starts at 0x002A7494
// (FLT_EPSILON, FLT_MAX, pi, "RimFile" ... "REMOVEACTORRIM, %x from %x\n") and
// its .bss holds 0x0030F784-0x0030F7D7 (memory counters, the script pack, the
// RimLoadData list, the run-time object). The code starts after the RIM
// execution core (RimExecute.cpp ends with CRimExecute::Run, 0x0012C521) with
// the script copy constructor whose copies this file allocates as
// "CRimRunTimeCpy", and ends with the run-time object's constructor 0x0012CE48;
// 0x0012CE67 starts the particle engine's WAD code (SoGlo, globals from
// 0x0030F7D8, "SPACEWARP %d NOT IN WAD").
//
// Loading: a script header (0x7C bytes) gets its running script from, in this
// order, a cached copy (scripts of groups in low-memory mode share the data of
// the first instance), the level's script pack (0x0030F7A0) or the file
// levels\rims\<name>.rim_5 (cached by path for scripts of groups). A script
// file is relocated in place: tracks, child lists, frames, commands and
// parameters follow the 0x28-byte script object, indices become pointers.
#define SU_LINKLIST_FILE "z:/m3/code/SG/..\\SU\\SU_LinkList.h"
#include "rimRunTime.h"

#include "unknown/GamePointers.h"
#include "unknown/RimExecute.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include <pon/crt.h>

#define RIMRUNTIME_FILE "Z:\\M3\\Code\\Matrix\\Shared\\RIM\\rimRunTime.cpp"

extern "C" {
int sprintf(char* buffer, const char* format, ...);   // CRT 0x001FA2C8
char* strcpy(char* dst, const char* src);              // CRT 0x001FA1D0
}

// ---- globals ---------------------------------------------------------------------------
// Memory statistics of the loaded scripts (written only).
PON_DATA(0x0030F784) u32 g_rimBytes;          // script objects and file data
PON_DATA(0x0030F788) u32 g_rimTrackBytes;
PON_DATA(0x0030F78C) u32 g_rimFrameBytes;
PON_DATA(0x0030F790) u32 g_rimCommandBytes;
PON_DATA(0x0030F794) u32 g_rimParamBytes;
PON_DATA(0x0030F798) s32 g_rimLoads;          // calls of Rim_Load
PON_DATA(0x0030F79C) s32 g_rimCopies;         // shared copies made by Rim_Load
// The level's script pack while the level loader loads the scripts (set and
// freed by 0x000C43E0 / 0x0014F196 around the level loader 0x000C25AE).
PON_DATA(0x0030F7A0) RimPack* g_rimPack;
PON_DATA(0x0030F7A4) SU_LinkList<RimLoadData> g_rimLoadData;
PON_DATA(0x0030F7B4) RimRunTimeManager g_rimRunTime;

// ---- externals -------------------------------------------------------------------------
u32 Hash_String(const char* s);
PON_REF(0x0004C8F1, &Hash_String);
void RimLog_0012B5F2(const char* format, ...);
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
// The empty function every compiled-out debug hook is folded into: here the
// allocation tracking of the loaded scripts (pointer, name).
void MemTrack_00023ECD(void* p, const char* name);
PON_REF(0x00023ECD, &MemTrack_00023ECD);
// Returns the global at 0x002D5CF0: when set, scripts of groups share the data
// of their first instance and 0x000C1F98 allocates a "lowmemptrlist"
// (low-memory mode, hypothesis).
s32 Game_LowMemoryMode_000F5967();
PON_REF(0x000F5967, &Game_LowMemoryMode_000F5967);
// The level's files (SX2Game.cpp's declarations): exists, size, load.
bool File_Exists_00157291(const char* name, bool inWad);
u32 File_GetSize_001572E0(const char* name, bool inWad);
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x00157291, &File_Exists_00157291);
PON_REF(0x001572E0, &File_GetSize_001572E0);
PON_REF(0x001576CD, &File_Incbin_001576CD);
// Sets up a trigger record that follows its data (planes and the like at
// `data`) and returns the address after it.
void* Trigger_Setup_000C0617(void* trigger, void* data);
PON_REF(0x000C0617, &Trigger_Setup_000C0617);
// Binds a loaded script's tracks to the level's objects (also called by the
// level loader 0x000C25AE with the level and the zone).
void Rim_BindObjects_000C1F98(RimRtHeader* header, void* level, void* zone);
PON_REF(0x000C1F98, &Rim_BindObjects_000C1F98);
// Set while the level loads in streamed mode (SX2Game.cpp's g_flag_002EEC64).
extern s32 g_flag_002EEC64;
PON_REF(0x002EEC64, &g_flag_002EEC64);
// The ActorRim list's Clear and Remove are gameRimExeGlobal.cpp's RimNimList
// methods (identical instances, emitted there).
PON_REF(0x00126CB3, &SU_LinkList<RimActorRim>::Clear);
PON_REF(0x00126CD5, &SU_LinkList<RimActorRim>::Remove);

// ---- test fixtures ---------------------------------------------------------------------
// "image": a script file image at 0x40600100 (0x100 bytes): 3 tracks (2, 0, 1
// children: 2, 1 / - / 0), 2 frames (2 commands / none), commands with 1 / 0
// parameters on tracks 2 / 1, then the trigger count (0 or 1). Flag 0x800
// (a shared copy) skips the relocation.
// PON_FIXTURE image: poke=0x40600104:{0|0|0|0x800} poke=0x40600114:0x00020003
// PON_FIXTURE image: poke=0x4060013C:2 poke=0x40600164:0 poke=0x4060018C:1
// PON_FIXTURE image: poke=0x406001A0:2 poke=0x406001A4:1 poke=0x406001A8:0
// PON_FIXTURE image: poke=0x406001AC:0x00020007 poke=0x406001B4:0x00000009
// PON_FIXTURE image: poke=0x406001C0:0x00010000 poke=0x406001C8:2 poke=0x406001D0:0 poke=0x406001D8:1
// PON_FIXTURE image: poke=0x406001E4:{0|1}
// "pack": the level's script pack 0x40600000 (or none): 0-2 entries (hashes
// 0x3333 and 0x2222, both the image at offset 0x100, 0x100 bytes).
// PON_FIXTURE pack: poke=0x0030F7A0:{0|0x40600000|0x40600000} poke=0x40600000:{0|1|2}
// PON_FIXTURE pack: poke=0x40600004:0x3333 poke=0x40600008:0x100 poke=0x4060000C:0x100
// PON_FIXTURE pack: poke=0x40600010:0x2222 poke=0x40600014:0x100 poke=0x40600018:0x100
// "cache": the RimLoadData list 0x0030F7A4: none, or nodes with hashes 0x1111
// and 0x2222 (data: the image or not loaded yet).
// PON_FIXTURE cache: poke=0x0030F7A4:{0|0x40700000|0x40700000} poke=0x40700000:{0|0x40700100}
// PON_FIXTURE cache: poke=0x40700008:0x1111 poke=0x4070000C:int poke=0x40700010:{0x40600100|0} poke=0x40700014:0x100
// PON_FIXTURE cache: poke=0x40700100:0 poke=0x40700108:0x2222 poke=0x4070010C:int poke=0x40700110:0x40600100
// PON_FIXTURE cache: poke=0x40700114:0x100
// "scripts": the run-time object's global scripts (0x40800000: ids 5, 6, 5;
// the first may have no running script, the third may be absent) and its
// ActorRim list (nodes 0x40900000.., their copies 0x40910000.. share the
// scripts' tracks 0x40880000 / 0x40890000).
// PON_FIXTURE scripts: poke=0x4F000104:{3|2|1|0} poke=0x4F000108:0x40800000
// PON_FIXTURE scripts: poke=0x40800068:{5|6} poke=0x40800044:{0x40810000|0|0x40810000}
// PON_FIXTURE scripts: poke=0x408000E4:6 poke=0x408000C0:0x40820000
// PON_FIXTURE scripts: poke=0x40800160:5 poke=0x4080013C:{0x40830000|0}
// PON_FIXTURE scripts: poke=0x40810004:int poke=0x40810010:{0|0x00010000|0x01010000} poke=0x40810018:0x40880000
// PON_FIXTURE scripts: poke=0x40820004:int poke=0x40820010:{0x00010000|0} poke=0x40820018:0x40890000
// PON_FIXTURE scripts: poke=0x40830004:int poke=0x40830010:{0x00010000|0} poke=0x40830018:0x40880000
// PON_FIXTURE actors: poke=0x4F000110:{0|0x40900000|0x40900000} poke=0x4F000114:0x40900200 poke=0x4F000118:3
// PON_FIXTURE actors: poke=0x40900000:{0x40900100|0} poke=0x40900004:0 poke=0x40900008:{0x40100100|0x40200100}
// PON_FIXTURE actors: poke=0x40900010:{0x40910000|0x40920000}
// PON_FIXTURE actors: poke=0x40900100:0x40900200 poke=0x40900104:0x40900000 poke=0x40900108:{0x40100100|0x40300100}
// PON_FIXTURE actors: poke=0x40900110:{0x40920000|0x40930000}
// PON_FIXTURE actors: poke=0x40900200:0 poke=0x40900204:0x40900100 poke=0x40900208:{0x40100100|0x40200100}
// PON_FIXTURE actors: poke=0x40900210:{0x40930000|0x40910000}
// PON_FIXTURE actors: poke=0x40910004:{0|0x1000} poke=0x40910018:{0x40880000|0x40890000} poke=0x40910024:0x40800000
// PON_FIXTURE actors: poke=0x40920004:{0x1000|0} poke=0x40920018:0x40890000 poke=0x40920024:0x4080007C
// PON_FIXTURE actors: poke=0x40930004:{0|0x1000} poke=0x40930018:0x40880000 poke=0x40930024:0x408000F8

// ---- the running script and the list instances (0x0012C522-0x0012C743) -----------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0012C522) RimRtScript::RimRtScript(const RimRtScript& src) {
    m_00 = src.m_00;
    m_02 = src.m_02;
    flags = src.flags;
    prevFrame = -1;
    lastFrame = src.lastFrame;
    time = 0.0f;
    frame = 0;
    frameIndex = 0;
    flags12 = src.flags12;
    m_13 = src.m_13;
    numTracks = src.numTracks;
    numFrames = src.numFrames;
    tracks = src.tracks;
    frames = src.frames;
    executed = NULL;
    flags |= 0x800;
    header = src.header;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0012C593) void RimRtScript::SetFrame(s16 newFrame) {
    prevFrame = frame;
    frame = newFrame;
}

// PON_TEST: args={0|1|2|3|-1},int,ptr ret=void poke=0x40200124:0x40300000 poke=0x40200104:int
PON_FUNC(0x0012C5A7) void Rim_SoundBankCallback(s32 state, s32, RimRtScript* rim) {
    if (state == 0 || state == 1) {
        rim->flags &= ~0x2000;
    } else if (state == 2) {
        rim->header->sound = -1;
        rim->flags &= ~0x2000;
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x002EEC64:{0|0|1} poke=0x002EF594:0x40500000
// PON_TEST: poke=0x405002EC:{0|1|3|4|-1} poke=0x4F000108:{0x40600000|0} poke=0x002EFB0C:0x0004696D
PON_FUNC(0x0012C5D1) RimLoadData::~RimLoadData() {
    if (g_flag_002EEC64 == 0) {
        s32 mode = g_debugSettings->m_2EC;
        if (mode > 0 && mode < 4 && data != NULL)
            g_pfnFree(data);
    }
}

// The running script of the global script `id` (NULL: none).
// PON_TEST: conv=thiscall args={5|6|7} ret=ptr use=scripts
PON_FUNC(0x0012C5FE) RimRtScript* RimRunTimeManager::FindRim(s32 id) {
    RimRtHeader* header = m_scripts;
    for (s32 i = 0; i < m_numScripts; i++, header++) {
        if (header->id == id && header->rim != NULL)
            return header->rim;
    }
    return NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0x40600000|0} poke=0x002EEC64:0 poke=0x002EF594:0x40500000
// PON_TEST: poke=0x405002EC:{1|2|0} poke=0x002EFB0C:0x0004696D
template <> PON_FUNC(0x0012C62D) SULinkNode<RimLoadData>::~SULinkNode() {
}

// Runs every actor's script copy (CGameRimExecute::Update calls it after the
// level's scripts); +0x0C names the entry being run (0x0030F7C0).
// PON_TEST: conv=thiscall ret=void use=actors poke=0x002EEC54:0x40980000 poke=0x40980410:0x40990000
// PON_TEST: poke=0x40990000:0x00283B3C
PON_FUNC(0x0012C635) void RimRunTimeManager::RunActorRims() {
    SULinkNode<RimActorRim>* node = m_actorRims.m_head;
    while (node != NULL) {
        RimActorRim* entry = &node->m_data;
        node = node->m_next;
        m_current = entry;
        g_gamePointers->rimExecute->Run((CRim*)entry->rim);
    }
    m_current = NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0x40600000|0}
PON_FUNC(0x0012C666) RimActorRim::~RimActorRim() {
    delete rim;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000108:int stub=0x00046D5B:{0x40300000|0x40300100|0}
template <> PON_FUNC(0x0012C675) SULinkNode<RimLoadData>* SU_LinkList<RimLoadData>::NewNode(Node* prev, Node* next,
                                                                                              const char* name) {
    return NewNodeBody(prev, next, name);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40500000|0x40500000} poke=0x40500000:{0|0x40510000}
// PON_TEST: poke=0x40510000:0 poke=0x40500010:{0|0x40600000} poke=0x40510010:0x40610000
template <> PON_FUNC(0x0012C6AC) void SU_LinkList<RimLoadData>::Clear() {
    ClearBody();
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40500000} stub=0x0012C675:0x40600000
template <> PON_FUNC(0x0012C6DC) RimLoadData* SU_LinkList<RimLoadData>::AddTail(const char* name) {
    return AddTailBody(name);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr poke=0x4F000108:int stub=0x00046D5B:{0x40300000|0x40300100|0}
template <> PON_FUNC(0x0012C704) SULinkNode<RimActorRim>* SU_LinkList<RimActorRim>::NewNode(Node* prev, Node* next,
                                                                                              const char* name) {
    return NewNodeBody(prev, next, name);
}

// The out-of-line copy of the inline list destructor (atexit thunk 0x0021B522
// of g_rimLoadData): a tail call to Clear.
template <> inline __attribute__((used)) SU_LinkList<RimLoadData>::~SU_LinkList() {
    Clear();
}

// ---- loading ---------------------------------------------------------------------------
// Gives the header its running script and relocates it (unless it is a copy
// sharing another script's data, flag 0x800): `inPlace` (global scripts) only
// relocates the data the header already points to; `reload` loads the file
// again without the cache. False when the file does not exist. A cached file
// that fails to load leaves the header's previous script in place.
// The header 0x40000100 (group or none, flags 0x200 or not) points to the image
// first; the copy constructor runs (it sets flag 0x800); operator new, the
// allocator and Incbin return fresh memory or the image.
// PON_TEST: args=ptr,{0|1|0x100},{0|0|1|0x100} ret=bool seeds=160 use=image use=pack use=cache
// PON_TEST: poke=0x40000144:0x40600100 poke=0x4000016C:{0|0x40E00000} poke=0x40000140:{0|0x200|0x204}
// PON_TEST: stub=0x0004C8F1:{0x1111|0x2222|0x3333} stub=0x000F5967:{0|1} stub=0x00046D5B:{0x40A00000|0x40A00000|0}
// PON_TEST: execute=0x0012C522 poke=0x002EFB00:0x00046B8A stub=0x00046B8A:0x40B00000
// PON_TEST: stub=0x0012C6DC:0x40D00000 stub=0x00157291:{0|1|1|1} stub=0x001576CD:{0x40600100|0x40600100|0}
// PON_TEST: stub=0x001572E0:0x100
PON_FUNC(0x0012C744) bool Rim_Load(RimRtHeader* header, bool reload, bool inPlace) {
    g_rimLoads++;
    if (!inPlace) {
        bool loaded = false;
        u32 hash = Hash_String(header->name);
        if (header->group != NULL && Game_LowMemoryMode_000F5967() != 0) {
            for (SULinkNode<RimLoadData>* node = g_rimLoadData.m_head; node != NULL; node = node->m_next) {
                if (node->m_data.hash == hash) {
                    RimRtScript* rim = new (RIMRUNTIME_FILE, 0x13A) RimRtScript(*(RimRtScript*)node->m_data.data);
                    header->rim = rim;
                    MemTrack_00023ECD(rim, "CRimRunTimeCpy");
                    g_rimBytes += sizeof(RimRtScript);
                    g_rimCopies++;
                    loaded = true;
                    break;
                }
            }
        }
        if (g_rimPack != NULL && !loaded) {
            RimPackEntry* entry = g_rimPack->entries;
            for (s32 i = 0; i < g_rimPack->count; i++, entry++) {
                if (hash == entry->hash) {
                    s32 offset = entry->offset;
                    u32 size = entry->size;
                    SXAlloc_SetThreadHeap(0, 0);
                    header->rim = (RimRtScript*)g_pfnAlloc(size, "Rimruntime");
                    SXAlloc_SetThreadHeap(-1, 1);
                    memcpy(header->rim, (u8*)g_rimPack + offset, size);
                    g_rimBytes += size;
                    loaded = true;
                    RimLoadData* data = g_rimLoadData.AddTail("RimLoadData");
                    data->users = 0;
                    data->hash = hash;
                    data->size = 0;
                    data->data = header->rim;
                    break;
                }
            }
        }
        if (!loaded) {
            char path[256];
            sprintf(path, "levels\\rims\\%s.rim_%d", header->name, 5);
            if (!File_Exists_00157291(path, true))
                return false;
            RimTrace("Loading: %s\n", path);
            if (reload) {
                header->rim = (RimRtScript*)File_Incbin_001576CD(path, true, false);
                MemTrack_00023ECD(header->rim, "RimFileReload");
            } else if (header->group != NULL) {
                u32 pathHash = Hash_String(path);
                RimLoadData* data = NULL;
                for (SULinkNode<RimLoadData>* node = g_rimLoadData.m_head; node != NULL; node = node->m_next) {
                    if (node->m_data.hash == pathHash) {
                        data = &node->m_data;
                        break;
                    }
                }
                if (data != NULL) {
                    data->users++;
                } else {
                    data = g_rimLoadData.AddTail("RimLoadData");
                    data->users = 0;
                    data->data = NULL;
                    data->size = 0;
                    data->hash = pathHash;
                }
                if (data->data == NULL) {
                    data->data = File_Incbin_001576CD(path, true, false);
                    data->size = File_GetSize_001572E0(path, true);
                }
                if (data->data != NULL) {
                    header->rim = (RimRtScript*)g_pfnAlloc(data->size, "RimCache");
                    memcpy(header->rim, data->data, data->size);
                }
            } else {
                header->rim = (RimRtScript*)File_Incbin_001576CD(path, true, false);
                MemTrack_00023ECD(header->rim, "RimFile");
            }
        }
    }

    RimRtScript* rim = header->rim;
    rim->header = header;
    header->sound = -1;
    if (!(rim->flags & 0x800)) {
        RimRtTrack* tracks = (RimRtTrack*)(header->rim + 1);
        rim->tracks = tracks;
        g_rimTrackBytes += rim->numTracks * sizeof(RimRtTrack);
        g_rimFrameBytes += rim->numFrames * sizeof(RimRtFrame);
        u8* next = (u8*)(tracks + rim->numTracks);
        RimRtTrack* track = tracks;
        for (s32 i = 0; i < rim->numTracks; i++, track++) {
            track->children = (RimRtTrack**)next;
            for (s32 j = 0; j < track->numChildren; j++)
                track->children[j] = &rim->tracks[(s32)track->children[j]];
            next += track->numChildren * sizeof(RimRtTrack*);
        }
        RimRtFrame* frame = (RimRtFrame*)next;
        rim->frames = frame;
        RimRtCommand* commands = (RimRtCommand*)(frame + rim->numFrames);
        for (s32 i = 0; i < rim->numFrames; i++, frame++) {
            if (frame->numCommands != 0) {
                g_rimCommandBytes += frame->numCommands * sizeof(RimRtCommand);
                frame->commands = commands;
                commands += frame->numCommands;
            }
        }
        RimParam* params = (RimParam*)commands;
        frame = rim->frames;
        for (s32 i = 0; i < rim->numFrames; i++, frame++) {
            RimRtCommand* cmd = frame->commands;
            for (s32 j = 0; j < frame->numCommands; j++, cmd++) {
                cmd->track = &rim->tracks[(s32)cmd->track];
                if (cmd->numParams != 0) {
                    g_rimParamBytes += cmd->numParams * sizeof(RimParam);
                    cmd->params = params;
                    params += cmd->numParams;
                }
            }
        }
        if (header->flags & 0x200) {
            s32* count = (s32*)params;
            void* after = count + 1;
            if (*count != 0) {
                header->trigger = after;
                after = Trigger_Setup_000C0617(after, (u8*)after + 0x88);
            }
            header->objects = after;
        }
    }
    return true;
}

// Called by 0x000C5124 (level unload, hypothesis).
// PON_TEST: ret=void
PON_FUNC(0x0012CB32) void Rim_FreeLoadData() {
    g_rimLoadData.Clear();
}

// ---- the run-time object ---------------------------------------------------------------
// Loads levels\_global.rmp_5 (count, records, scripts' data; on the system heap)
// and sets up a header per record ("globalsx2rim", flags 0x204): the data is
// relocated in place and bound to the level's objects.
// The file 0x40600000 holds 0-2 records whose scripts are the image at +0x100.
// PON_TEST: conv=thiscall ret=void seeds=96 stub=0x00157291:{0|1|1|1} stub=0x001576CD:{0x40600000|0x40600000|0}
// PON_TEST: poke=0x40600000:{2|1|0} poke=0x40600024:5 poke=0x40600028:0x100 poke=0x4060004C:6 poke=0x40600050:0x100
// PON_TEST: poke=0x002EFB00:0x00046B8A stub=0x00046B8A:0x40B00000 stub=0x0012C744:{0|1|0x100}
PON_FUNC(0x0012CB3C) void RimRunTimeManager::LoadGlobals() {
    char path[128];
    sprintf(path, "levels\\_global.rmp_%d", 5);
    if (!File_Exists_00157291(path, true))
        return;
    SXAlloc_SetThreadHeap(0, 0);
    m_file = File_Incbin_001576CD(path, true, false);
    SXAlloc_SetThreadHeap(-1, 1);
    if (m_file == NULL)
        return;
    m_numScripts = *(s32*)m_file;
    if (m_numScripts == 0)
        return;
    m_records = (RimGlobalRecord*)((s32*)m_file + 1);
    m_scripts = (RimRtHeader*)g_pfnAlloc(m_numScripts * sizeof(RimRtHeader), "globalsx2rim");
    memset(m_scripts, 0, m_numScripts * sizeof(RimRtHeader));
    RimGlobalRecord* record = m_records;
    RimRtHeader* header = m_scripts;
    for (s32 i = 0; i < m_numScripts; i++, header++, record++) {
        strcpy(header->name, record->name);
        header->id = record->id;
        record->rim = (RimRtScript*)((u8*)m_file + (s32)record->rim);
        header->flags |= 0x204;
        header->rim = record->rim;
        record->rim->flags |= 0x204;
        if (Rim_Load(header, false, true))
            Rim_BindObjects_000C1F98(header, NULL, NULL);
    }
}

// SU_LinkList<RimActorRim>::AddTail.
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40500000} stub=0x0012C704:0x40600000
template <> PON_FUNC(0x0012CC42) RimActorRim* SU_LinkList<RimActorRim>::AddTail(const char* name) {
    return AddTailBody(name);
}

// Starts a copy of the global script `id` for an actor (unless the actor runs
// no scripts, or, for an actor script, it already runs it). The script's 0x10
// (stopped) and 0x04 flags are cleared first.
// PON_TEST: conv=thiscall args={5|6|7|5},ptr,int ret=void seeds=128 use=scripts use=actors
// PON_TEST: poke=0x401005C8:{0|0x400|0xFFFFFBFF|0x100} stub=0x0012CC42:0x40D00000 stub=0x00046D5B:{0x40A00000|0}
PON_FUNC(0x0012CC6A) void RimRunTimeManager::AddActorRim(s32 id, RimRtActor* actor, s32 param) {
    if (actor->miscFlags & 0x400)
        return;
    RimRtScript* rim = NULL;
    RimRtHeader* header = m_scripts;
    for (s32 i = 0; i < m_numScripts; i++, header++) {
        if (header->id == id && header->rim != NULL) {
            rim = header->rim;
            break;
        }
    }
    if (rim == NULL) {
        RimTrace("ADDACTORRIM ERROR, %x not found\n", id);
        return;
    }
    if (rim->flags12 & 1) {
        for (SULinkNode<RimActorRim>* node = m_actorRims.m_head; node != NULL; node = node->m_next) {
            if (node->m_data.actor == actor && node->m_data.rim->header->id == id)
                return;
        }
    }
    rim->flags &= ~0x14;
    RimActorRim* entry = m_actorRims.AddTail("ActorRim");
    entry->actor = actor;
    entry->param = param;
    entry->rim = new (RIMRUNTIME_FILE, 0x28C) RimRtScript(*rim);
}

// The out-of-line copy of the inline list destructor (referenced by the unwind
// table of ~RimRunTimeManager): a tail call to Clear.
template <> inline __attribute__((used)) SU_LinkList<RimActorRim>::~SU_LinkList() {
    Clear();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40500000} poke=0x4F000108:{0|0x40600000}
// PON_TEST: poke=0x002EFB0C:0x0004696D
PON_FUNC(0x0012CD24) RimRunTimeManager::~RimRunTimeManager() {
    if (m_file != NULL)
        g_pfnFree(m_file);
    if (m_scripts != NULL)
        g_pfnFree(m_scripts);
}

// Stops the actor's copy of the global script `id` (the entry whose copy shares
// that script's tracks).
// PON_TEST: conv=thiscall args=int,ptr ret=bool seeds=96 use=scripts use=actors
// PON_TEST: stub=0x0012C5FE:{0|0x40810000|0x40820000|0x40830000} poke=0x40100594:int
PON_FUNC(0x0012CD6B) bool RimRunTimeManager::RemoveActorRim(s32 id, RimRtActor* actor) {
    RimRtScript* rim = FindRim(id);
    if (rim == NULL) {
        RimTrace("REMOVEACTORRIM ERROR, %x not found\n", id);
        return false;
    }
    for (SULinkNode<RimActorRim>* node = m_actorRims.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.actor == actor && node->m_data.rim->tracks == rim->tracks) {
            if (node->m_data.rim->flags & 0x1000)
                RimLog_0012B5F2("REMOVEACTORRIM, %x from %x\n", id, actor->handle);
            m_actorRims.Remove(node);
            return true;
        }
    }
    return false;
}

// Drops the entry of a script copy (CRimExecute::Stop for scripts it does not run).
// PON_TEST: conv=thiscall args={0x40910000|0x40920000|0x40930000|0x40940000} ret=bool use=actors
PON_FUNC(0x0012CDF2) bool RimRunTimeManager::RemoveRim(RimRtScript* rim) {
    for (SULinkNode<RimActorRim>* node = m_actorRims.m_head; node != NULL; node = node->m_next) {
        if (node->m_data.rim == rim) {
            m_actorRims.Remove(node);
            return true;
        }
    }
    return false;
}

// Drops every entry of an actor (called when the actor is removed, 0x000B4160).
// PON_TEST: conv=thiscall args={0x40100100|0x40200100|0x40300100|0x40400100} ret=bool use=actors
PON_FUNC(0x0012CE1D) bool RimRunTimeManager::RemoveActor(RimRtActor* actor) {
    SULinkNode<RimActorRim>* node = m_actorRims.m_head;
    while (node != NULL) {
        SULinkNode<RimActorRim>* next = node->m_next;
        if (node->m_data.actor == actor)
            m_actorRims.Remove(node);
        node = next;
    }
    return true;
}

// Called by the dynamic initializer at 0x00219BFD.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0012CE48) RimRunTimeManager::RimRunTimeManager() {
    m_file = NULL;
    m_numScripts = 0;
    m_records = NULL;
    m_scripts = NULL;
    m_current = NULL;
}
