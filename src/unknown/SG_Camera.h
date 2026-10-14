// SG_Camera.h - the scene-graph camera (0x0015F0A3-0x0015F1B3).
//
// Class names are original (RTTI): sgCamera (base sgSceneNode, vftable
// 0x002AD374) and sgCameraDataSet (base suDataSet, vftable 0x002AD364). The
// file name is a hypothesis (SG_Camera.cpp: the code sits between the font
// texture unit and SG\SG_Display.cpp and has its own header-defined static
// string, see docs/findings/SG_Display.md); member names are descriptive.
// The display (SG_Display.h) owns one camera (new sgCamera, 0x44 bytes).
#pragma once
#include <pon/pon.h>

#include "SU/SU_DataSet.h"
#include "unknown/VectorMath.h"

class sgDisplay;

// sgSceneNode (another file of the SG library, around 0x0016FAE9-0x0016FCEE;
// vftable 0x002AE728): what the camera and the display use of it. Layout from
// its constructor (four words cleared).
class sgSceneNode {
public:
    sgSceneNode();                                  // 0x0016FAE9 (config/symbols.d/SG_Camera.tsv)
    virtual ~sgSceneNode();                         // 0x0016FC83 (deleting destructor 0x0016FCD3)
    virtual void vf01();                            // 0x00023ECD (empty)
    virtual void vf02(int a);                       // 0x0016F10B (empty, ret 4)

    // Draws the node's tree for a display with a view matrix (thiscall, ret 8;
    // name descriptive).
    void Render_0016FCAC(sgDisplay* display, const Mat4* view);

    u32 m_04;          // 0x04
    void* m_08;        // 0x08: the destructor deletes it until it is NULL (a child list)
    u32 m_0C;          // 0x0C
    void* m_10;        // 0x10: a transform (0x0016FBA1 reads it as MatrixTransform*)
};
PON_SIZE(sgSceneNode, 0x14);

// The camera's data set (0x30 bytes). Only +0x08 has a known meaning.
class sgCameraDataSet : public suDataSet {
public:
    sgCameraDataSet();                              // 0x0015F0A3
    // Implicit destructor: slot 0 is the deleting destructor shared by every
    // suDataSet subclass with an empty destructor (0x00115719).

    // Sets +0x08 (0x001593E3 passes the render callbacks' value at 0x002EF270,
    // which looks like the screen aspect: hypothesis).
    void SetAspect(f32 aspect);                     // 0x0015F0EF

    f32 m_aspect;      // 0x08: 0.5625 (9/16) at construction
    f32 m_0C;          // 0x0C: 1.0
    u32 m_10;          // 0x10: not set by the constructor
    u32 m_14;          // 0x14: not set by the constructor
    f32 m_18;          // 0x18: 0
    f32 m_1C;          // 0x1C: 0
    f32 m_20;          // 0x20: 0
    f32 m_24;          // 0x24: 0
    s32 m_28;          // 0x28: 0
    f32 m_2C;          // 0x2C: 1.0
};
PON_SIZE(sgCameraDataSet, 0x30);

class sgCamera : public sgSceneNode {
public:
    sgCamera();                                     // 0x0015F0FD
    // Implicit in the original (an empty body: no vftable store of its own);
    // out of line at 0x0015F1A8 (deleting destructor 0x0015F18C). Defined as
    // the free function sgCamera_Destruct (config/symbols.d/SG_Camera.tsv).
    virtual ~sgCamera();

    sgCameraDataSet m_data;    // 0x14
};
PON_SIZE(sgCamera, 0x44);
PON_OFFSET(sgCamera, m_data, 0x14);

// The projection matrix the display draws with: the current viewport's
// projection times a scale matrix (identity with the diagonal set to 1 again).
// The graphics device's two values for index 1 are fetched and not used.
void sgCamera_GetProjection(Mat4* out);             // 0x0015F134 (cdecl; name descriptive)

// sgCamera's destructor body (0x0015F1A8).
void __thiscall sgCamera_Destruct(sgCamera* self);
