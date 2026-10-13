// gameRimDialogLoader.h - CGameRimDialogLoader: looks ahead in the running RIM
// script for dialog commands and asks the dialog manager to load their dialog
// before it is needed.
//
// File: Z:\M3\Code\Matrix\Shared\RIM\gameRimDialogLoader.cpp (__FILE__ of the
// allocation in GetInstance); class name from the allocation name
// "CGameRimDialogLoader". Method and member names are descriptive.
#pragma once
#include <pon/pon.h>

#include "RimTypes.h"

class CGameRimDialogLoader {
public:
    // Inline: its two stores are part of GetInstance.
    CGameRimDialogLoader() {
        m_nextFrame = 0;
        m_rimId = 0;
    }

    static void DestroyInstance();               // 0x001189A6
    void Reset();                                // 0x001189BE
    void LoadAhead(CRim* pRim);                  // 0x001189C6
    static CGameRimDialogLoader* GetInstance();  // 0x00118AAB

    s32 m_nextFrame;   // 0x00: frames before this one were already scanned
    s32 m_rimId;       // 0x04: RimHeader::id of the script being scanned

    static CGameRimDialogLoader* s_instance;     // 0x0030F770
};
PON_SIZE(CGameRimDialogLoader, 8);
