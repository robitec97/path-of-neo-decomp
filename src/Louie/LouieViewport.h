// LouieViewport.h - the Louie viewport (Z:\M3\Code\Louie\LouieViewport.cpp,
// 0x001480CB-0x00148635): the render objects of the files drawn this frame,
// copied into a growing cache of objects and sorted by depth in an SUTree
// ("LouieRenderObjects"). The UI's viewport is 0x0030F8F0. Names descriptive.
#pragma once
#include <pon/pon.h>

#include "Louie/LouieRenderObject.h"
#include "Louie/LouieTree.h"

// The bounds of a layer group the objects are placed in: y0, y1, x0, x1
// (GetWidth / GetHeight return ST0 unrounded).
struct LouieBounds {
    f32 m_y0;                          // 0x00
    f32 m_y1;                          // 0x04
    f32 m_x0;                          // 0x08
    f32 m_x1;                          // 0x0C

    x87 GetWidth();                    // 0x0013FC50: x1 - x0
    x87 GetHeight();                   // 0x0013FC57: y1 - y0
};

typedef LouieTree<LouieRenderObject*> LouieRenderTree;
PON_SIZE(LouieTreeNode<LouieRenderObject*>, 0x18);

struct LouieViewport {
    LouieViewport(s32 cacheSize, s32 growBy);           // 0x0014845D
    ~LouieViewport();                                   // 0x00148523

    void FreeCachePrims();                              // 0x001480CB
    void ReallocCache();                                // 0x001480F4
    LouieRenderObject* GetCacheObject(LouieRenderObject* object);   // 0x00148159
    BOOL IsVisible(LouieRenderObject* object);          // 0x001481A2 (does not use `this`)
    void RenderText(LouieRenderObjectText* text, LouieFile* file);  // 0x001481E8
    void TransformObject(LouieRenderObject* object, LouieRenderObject* group, LouieBounds* bounds);  // 0x001481F9
    void ReleaseAll();                                  // 0x001484CC
    LouieRenderObject* AddObject(LouieRenderObject* object, LouieFile* file, LouieRenderObject* group,
                                 LouieBounds* bounds);  // 0x00148589
    void SetDefaults();                                 // 0x0013847B (LouieFile.cpp area)

    u8 m_00[8];
    LouieRenderTree m_tree;            // 0x08: render objects by depth (key = z)
    LouieRenderObject** m_cache;       // 0x28
    s32 m_cacheSize;                   // 0x2C
    s32 m_cacheUsed;                   // 0x30
    u8 m_34[0xAC - 0x34];
    s32 m_cacheGrowBy;                 // 0xAC
};
PON_OFFSET(LouieViewport, m_tree, 0x08);
PON_OFFSET(LouieViewport, m_cache, 0x28);
PON_OFFSET(LouieViewport, m_cacheGrowBy, 0xAC);
