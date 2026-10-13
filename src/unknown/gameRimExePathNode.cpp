// gameRimExePathNode.cpp - CGameRimExePathNode, the RIM script command for path
// nodes (0x0012865A-0x001286C4).
//
// Bounds (observed): the CGameRimExeParticle file ends with its
// RegisterFunctions at 0x00128659; this file's code is the constructor, one
// handler and CGameRimExePathNode::RegisterFunctions (0x001286B6-0x001286C4,
// RTTI vftable slot 5), followed by the CGameRimExeRim constructor
// (0x001286C5). Its .rdata ("PATHNODE" and one message, 0x002A5C34-0x002A5C71)
// follows the CGameRimExePathNode vftable (0x002A5C1C). No __FILE__ string;
// the file name is a hypothesis.
#include "gameRimExePathNode.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);

// ---- CGameRimExePathNode ---------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0012865A) CGameRimExePathNode::CGameRimExePathNode() : CRimExecuteClass("PATHNODE") {
    m_numFunctions = 2;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: "ActivateHideNode": enable (params[1] != 0: bit 0 of +1 cleared) or
// disable the path node as a hiding place; without a node the log names the
// script instance and params[0].
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool poke=0x40200108:0x40400000
// PON_TEST: poke=0x40000100:0x00787463 poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
// PON_TEST: poke=0x40100100:int
PON_FUNC(0x00128678) bool RimPathNode_ActivateHideNode(RimContext* ctx, void* data, RimCommand* cmd, RimParam*) {
    RimBgHideNode* node = (RimBgHideNode*)data;
    RimParam* params = cmd->params;
    bool on = params[1].i != 0;
    if (node == NULL) {
        RimLog_0012B5F2("RIM ActivateHideNode: unable to find node %s %x\n", ctx, params[0].i);
        return false;
    }
    if (on)
        node->m_flags01 &= ~1;
    else
        node->m_flags01 |= 1;
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the only PATHNODE command (id 1) through the
// virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A5C1C
PON_FUNC(0x001286B6) bool CGameRimExePathNode::RegisterFunctions() {
    SetFunction(0x01, RimPathNode_ActivateHideNode);
    return true;
}
