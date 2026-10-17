// SG_SceneNode.h - the scene graph node sgSceneNode (SG_SceneNode.cpp, 0x0016FAE9-0x0016FD56;
// file name a hypothesis from the class) and the helpers that share that file.
//
// Class name original (RTTI sgSceneNode, vftable 0x002AE728: deleting destructor 0x0016FCD3,
// the folded empty function 0x00023ECD, slot 2 0x0016F10B). sgCamera (unknown/SG_Camera.h)
// derives from it; sgDisplay::DrawScene (SG_Display.cpp) draws a tree with Render. A node has
// a parent, a list of children (first child, next sibling) and an optional transform
// (VectorMath.h's MatrixTransform). Member names are descriptive (hypotheses).
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

class sgDisplay;

class sgSceneNode {
public:
    sgSceneNode();                                        // 0x0016FAE9: four words cleared
    virtual ~sgSceneNode();                               // 0: 0x0016FC83 (deleting 0x0016FCD3)
    virtual void vf01();                                  // 1: 0x00023ECD (empty)
    virtual void Draw(u32 matrix);                        // 2: 0x0016F10B (empty, ret 4; name a hypothesis)

    sgSceneNode* GetChild(s32 index);                     // 0x0016FB00
    void InsertChild(sgSceneNode* child, s32 index);      // 0x0016FB14: 0 first, 0x7FFFFFFF last
    void RemoveChild(sgSceneNode* child);                 // 0x0016FB60
    void Recurse(sgDisplay* display);                     // 0x0016FBA1
    void SetParent(sgSceneNode* parent, s32 index);       // 0x0016FC3A
    // Draws the node's tree for a display with a view matrix (thiscall, ret 8).
    void Render(sgDisplay* display, const Mat4* view);    // 0x0016FCAC

    // Transitional: the name unknown/SG_Camera.h's earlier view gave Render. SG_Display.cpp
    // (DrawScene and a PON_REF) still uses it; inline, so the call is Render's. Remove once
    // that file calls Render.
    void Render_0016FCAC(sgDisplay* display, const Mat4* view) { Render(display, view); }

    sgSceneNode* m_parent;        // 0x04
    sgSceneNode* m_firstChild;    // 0x08: the destructor deletes the children until it is NULL
    sgSceneNode* m_next;          // 0x0C: next sibling
    MatrixTransform* m_transform; // 0x10: optional (Recurse)
};
PON_SIZE(sgSceneNode, 0x14);
PON_OFFSET(sgSceneNode, m_parent, 0x04);
PON_OFFSET(sgSceneNode, m_firstChild, 0x08);
PON_OFFSET(sgSceneNode, m_next, 0x0C);
PON_OFFSET(sgSceneNode, m_transform, 0x10);

// ---- the pause flags and the viewport jitter (this file's BSS) ----------------------------------
u32 sgIsPaused();                                         // 0x0016FCEF
u32 sgViewportJitter_IsOn();                              // 0x0016FD01
void sgViewportJitter_Enable(u8 enable);                  // 0x0016FD1B
// Adds the jitter to a viewport's offsets (the scale is left alone).
void sgViewportJitter_Apply(f32* scaleX, f32* scaleY, f32* offsetX, f32* offsetY);   // 0x0016FD25
