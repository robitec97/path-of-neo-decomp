// gameRimDialogLoader.cpp - CGameRimDialogLoader (0x001189A6-0x00118AEB).
//
// Bounds (observed): SF_Serialiser.cpp ends at 0x001189A5; this file's .rdata
// (three "Rim dialog loader: ..." messages, the allocation name and the
// __FILE__ string, 0x002A0DE8-0x002A0ECF) follows SF_Serialiser's and is
// followed by the CGameRimExeAI file's constants and vftable; the
// CGameRimExeAI constructor (0x00118AEC) follows this code. Its singleton
// pointer (0x0030F770) is the BSS object after RimTrace's buffer.
#include "gameRimDialogLoader.h"

#include "unknown/RimTrace.h"

#define GAMERIMDIALOGLOADER_FILE "Z:\\M3\\Code\\Matrix\\Shared\\RIM\\gameRimDialogLoader.cpp"

// SXAlloc.cpp (0x00046D5B, 0x0004697B). Non-throwing: MSVC tests the result
// of `new` before it runs the constructor.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);

// Debug hook that names an allocation; empty in this build (folded into the
// empty function 0x00023ECD).
void RimDialog_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &RimDialog_NameAllocation_00023ECD);

// Dialog manager (RTTI CDialogMan; Matrix\Shared\Dialog\DialogMan.cpp).
class CDialogMan {
public:
    // Creates the manager on first use (0x00149542) and returns it (0x0030FDE4).
    static CDialogMan* GetInstance_00149747();
    // Loads dialog `id` (index into its table); FALSE when there is no table,
    // a flag at 0x002EEC95 is set or the id is out of range.
    BOOL RequestDialog_00148D5F(s32 id);
};
PON_REF(0x00149747, &CDialogMan::GetInstance_00149747);
PON_REF(0x00148D5F, &CDialogMan::RequestDialog_00148D5F);

PON_DATA(0x0030F770) CGameRimDialogLoader* CGameRimDialogLoader::s_instance;

// PON_TEST: ret=void poke=0x0030F770:{0|0x40000100}
PON_FUNC(0x001189A6) void CGameRimDialogLoader::DestroyInstance() {
    if (s_instance != NULL) {
        delete s_instance;
        s_instance = NULL;
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001189BE) void CGameRimDialogLoader::Reset() {
    m_nextFrame = 0;
    m_rimId = 0;
}

// Scans the frames of `pRim` from m_nextFrame (the last frame is never
// scanned) for the first dialog command (ids 0x4E and 0x51 of CGameRimExeAI)
// whose description has flag 0x40, requests its dialog (first parameter) and
// remembers the frame after it. A new script (other header id) restarts at 0.
// Original quirk: the inner loop tests the frame's first command once per
// command of the frame (the index is never applied).
//
// Fixture: script at 0x40000100 with five frames at 0x41000000 (frames 2, 5,
// 8, 12, 15), header at 0x41100000; commands at 0x41200000 (id 0x10),
// 0x41300000 (dialog id / flags vary), 0x41500000 (id 0x4E, flag set),
// 0x41700000 (id 0x51, flag set); their parameters at 0x41600000.
// PON_FIXTURE rim: poke=0x4F000100:{0|2|3|5|8|9|12|13} poke=0x4F000104:{5|7}
// PON_FIXTURE rim: poke=0x40000114:{0x00000000|0x00010000|0x00030000|0x00040000|0x00050000}
// PON_FIXTURE rim: poke=0x4000011C:{0x41000000|0x41000000|0x41000000|0} poke=0x40000124:{0|0x41100000|0x41100000}
// PON_FIXTURE rim: poke=0x41100068:{5|7}
// PON_FIXTURE rim: poke=0x41000000:0x00010002 poke=0x41000004:0x41200000
// PON_FIXTURE rim: poke=0x41000008:{0x00000005|0x00010005} poke=0x4100000C:0x41300000
// PON_FIXTURE rim: poke=0x41000010:{0x00020008|0x00000008} poke=0x41000014:{0x41300000|0|0x41300000}
// PON_FIXTURE rim: poke=0x41000018:0x0001000C poke=0x4100001C:{0x41500000|0x41700000}
// PON_FIXTURE rim: poke=0x41000020:0x0001000F poke=0x41000024:0x41500000
// PON_FIXTURE rim: poke=0x41200000:0x00100000 poke=0x41200008:0x41600000 poke=0x4120000C:0x41400000
// PON_FIXTURE rim: poke=0x41300000:{0x004E0000|0x00510000|0x004F0000|0x00500000}
// PON_FIXTURE rim: poke=0x41300008:0x41600000 poke=0x4130000C:{0x41400000|0x41400000|0}
// PON_FIXTURE rim: poke=0x41400010:{0x40|0xC0|0x00|0xBF}
// PON_FIXTURE rim: poke=0x41500000:0x004E0000 poke=0x41500008:0x41600000 poke=0x4150000C:0x41410000
// PON_FIXTURE rim: poke=0x41410010:0x40
// PON_FIXTURE rim: poke=0x41700000:0x00510000 poke=0x41700008:0x41600000 poke=0x4170000C:0x41410000
// PON_FIXTURE rim: poke=0x41600000:1 poke=0x41600004:{3|17|42}
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0x40000100|0} ret=void seeds=128 use=rim
// PON_TEST: stub=0x00148D5F:{0|1|0x100}
PON_FUNC(0x001189C6) void CGameRimDialogLoader::LoadAhead(CRim* pRim) {
    if (pRim == NULL) {
        RimTrace("Rim dialog loader: pRim was NULL. wtf?\n");
        return;
    }
    if (pRim->header != NULL && pRim->header->id != m_rimId) {
        m_nextFrame = 0;
        m_rimId = pRim->header->id;
    }
    RimFrame* frame = pRim->frames;
    s32 last = pRim->numFrames - 1;
    for (s32 i = 0; i < last; i++, frame++) {
        if (frame == NULL || (s32)frame->frame < m_nextFrame || frame->numCommands == 0)
            continue;
        for (s32 j = 0; j < (s32)frame->numCommands; j++) {
            RimCommand* cmd = frame->commands;
            if (cmd == NULL || cmd->m_def == NULL || !(cmd->m_def->m_flags & 0x40))
                continue;
            if (cmd->id != 0x4E && cmd->id != 0x51)
                continue;
            s32 dialogID = cmd->params->i;
            m_nextFrame = frame->frame + 1;
            RimTrace("Rim dialog loader: requesting dialogID %d\n", dialogID);
            if (!CDialogMan::GetInstance_00149747()->RequestDialog_00148D5F(dialogID))
                RimTrace("Rim dialog loader: %d was requested but DialogMan returned FALSE\n", dialogID);
            return;
        }
    }
}

// PON_TEST: ret=ptr poke=0x0030F770:{0|0|0x40000100} stub=0x00046D5B:{0|0x4C000000}
PON_FUNC(0x00118AAB) CGameRimDialogLoader* CGameRimDialogLoader::GetInstance() {
    if (s_instance == NULL) {
        s_instance = new (GAMERIMDIALOGLOADER_FILE, 15) CGameRimDialogLoader;
        RimDialog_NameAllocation_00023ECD(s_instance, "CGameRimDialogLoader");
    }
    return s_instance;
}
