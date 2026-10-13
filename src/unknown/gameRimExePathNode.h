// gameRimExePathNode.h - CGameRimExePathNode, the RIM command executor for path
// nodes ("PATHNODE").
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExePathNode@@, vftable 0x002A5C1C, base CRimExecuteClass). The
// path node is seen through gameRimExeBgObj.h's RimBgHideNode (the BGOBJ
// command 0x18 changes the same flag).
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"
#include "unknown/gameRimExeBgObj.h"

class CGameRimExePathNode : public CRimExecuteClass {
public:
    CGameRimExePathNode();                                 // 0x0012865A
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x001286B6
};
