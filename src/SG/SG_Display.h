// SG_Display.h - sgDisplay (Z:\M3\Code\SG\SG_Display.cpp, the __FILE__ of the
// camera allocation in its constructor 0x0015F1D2), 0x0015F1B4-0x0015F4B8.
//
// Class name original (RTTI: sgDisplay, base suNonCopyable, vftable 0x002AD3A4;
// mgDisplayGame, SG\MG_Display.cpp, is its only derived class). Method and
// member names are descriptive (hypotheses from what the code does), except
// where they follow MG_Display.h's earlier view (Update, SetRenderList,
// GetRenderList, DrawRenderList, RenderScene, m_viewProj).
//
// The display collects one frame: 25 typed render lists (SG_RenderList.cpp's
// sgRenderList, filled by the materials' slot 2 through sgRenderList::Add, which
// stores 12-byte entries here and keeps their 16-bit index), up to 0x578
// transposed matrices referred to by 16-bit index, the view-projection matrix
// and the camera. One display is "current" (s_current, set by Update) and one
// list is being drawn (s_currentList / s_currentType, set by DrawRenderList).
#pragma once
#include <pon/pon.h>

#include "SG/Shaders/SG_Shader.h"   // suNonCopyable
#include "unknown/VectorMath.h"

class sgCamera;          // unknown/SG_Camera.h
class sgSceneNode;       // unknown/SG_Camera.h
class sgRenderList;      // SG_RenderList.cpp (vftable 0x002ADDE8)
class sgDisplayObject;   // what DrawObject is given (slot 2 returns its material)

// One of the 25 list slots (8 bytes; out-of-line constructor 0x0015F1C2 for the
// vector constructor iterator).
struct sgRenderListSlot {
    sgRenderList* list;    // 0x00
    u8 enabled;            // 0x04: list != NULL (SetRenderList)
    u8 m_05[3];
};
PON_SIZE(sgRenderListSlot, 8);

// A render entry (12 bytes; out-of-line constructor 0x0015F1B4): sgRenderList::Add
// (0x00168829) stores {value, key, object} here and keeps the returned index.
struct sgRenderEntry {
    u32 value;             // 0x00
    u16 key;               // 0x04
    u16 m_06;              // 0x06: not written by the constructor
    void* object;          // 0x08
};
PON_SIZE(sgRenderEntry, 12);

class sgDisplay : public suNonCopyable {
public:
    enum { kRenderLists = 0x19, kMatrices = 0x578, kEntries = 0x1C00 };

    sgDisplay();                                        // 0x0015F1D2
    virtual ~sgDisplay();                               // 0x0015F3F0 (deleting destructor 0x0015F49D)
    // 1: start a frame: no matrices, no entries, this display current, every list reset.
    virtual void Update();                              // 0x0015F42B
    // 2: draws a scene graph with m_viewProj (sgSceneNode 0x0016FCAC).
    virtual void DrawScene(sgSceneNode* root);          // 0x0015F2A0
    // 3: no display is current any more.
    virtual void EndUpdate();                           // 0x0015F298
    virtual void RenderScene();                         // 4: 0x00023ECD (empty)

    static sgDisplay* GetCurrent();                     // 0x0015F1CC
    // Files an object through its material (object slot 2, material slot 2).
    void DrawObject(s16 key, sgDisplayObject* object);  // 0x0015F2B4
    s16 AddEntry(const sgRenderEntry* entry);           // 0x0015F2D4: index, 0 when full
    s16 AddMatrix(const Mat4* m);                       // 0x0015F30D: index, 0 when full
    void ResetRenderLists();                            // 0x0015F349: slot 8 of every list
    sgRenderEntry* GetEntry(s16 index);                 // 0x0015F365
    void SetRenderList(int type, sgRenderList* list);   // 0x0015F378
    sgRenderList* GetRenderList(int type);              // 0x0015F39B
    static sgRenderList* GetCurrentRenderList();        // 0x0015F3A6
    static int GetCurrentRenderListType();              // 0x0015F3AC (SG_Material: the "pass")
    // Draws one list (slot 3) if it is enabled, with s_current* set meanwhile.
    void DrawRenderList(int type);                      // 0x0015F3B2
    // m_viewProj = camera matrix * projection; adds its transpose as a matrix.
    void SetupView();                                   // 0x0015F444

    sgRenderListSlot m_lists[kRenderLists];  // 0x00004
    Mat4 m_matrices[kMatrices];              // 0x000CC: identity at construction
    s32 m_matrixCount;                       // 0x15ECC
    sgRenderEntry m_entries[kEntries];       // 0x15ED0
    s32 m_entryCount;                        // 0x2AED0
    Mat4 m_viewProj;                         // 0x2AED4: camera matrix * projection
    Mat4 m_proj;                             // 0x2AF14: sgCamera_GetProjection
    sgCamera* m_camera;                      // 0x2AF54: new sgCamera (deleted by the destructor)

    static sgDisplay* s_current;             // 0x003272AC
    static sgRenderList* s_currentList;      // 0x003272B0
    static s32 s_currentType;                // 0x003272B4
};
PON_OFFSET(sgDisplay, m_matrices, 0xCC);
PON_OFFSET(sgDisplay, m_matrixCount, 0x15ECC);
PON_OFFSET(sgDisplay, m_entries, 0x15ED0);
PON_OFFSET(sgDisplay, m_entryCount, 0x2AED0);
PON_OFFSET(sgDisplay, m_viewProj, 0x2AED4);
PON_OFFSET(sgDisplay, m_proj, 0x2AF14);
PON_OFFSET(sgDisplay, m_camera, 0x2AF54);
PON_SIZE(sgDisplay, 0x2AF58);   // mgDisplayGame's own fields start at 0x2AF58

// The out-of-line constructors the display's constructor hands to the vector
// constructor iterator (thiscall, return this).
sgRenderEntry* __thiscall sgRenderEntry_Construct(sgRenderEntry* self);          // 0x0015F1B4
sgRenderListSlot* __thiscall sgRenderListSlot_Construct(sgRenderListSlot* self); // 0x0015F1C2
