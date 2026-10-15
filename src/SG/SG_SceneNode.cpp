// SG_SceneNode.cpp - the scene graph node sgSceneNode and the scene's matrix stack
// (0x0016FAE9-0x0016FD56; file name a hypothesis from the class, RTTI sgSceneNode,
// vftable 0x002AE728: deleting destructor, two empty slots).
//
// A node has a parent, a list of children (first child, next sibling) and an optional
// transform (VectorMath.h's MatrixTransform). Rendering walks the tree from a view
// matrix, keeping the accumulated (transposed) transforms on a 32-entry matrix stack
// (0x00366F18) for the nodes with children, and calls each node's slot 2 with the
// index of the display's last matrix. Four small helpers that follow (a pause flag
// pair and a viewport jitter, used by the display effects and the Xbox device) share
// this file's BSS.
//
// unknown/SG_Camera.h declares the part of sgSceneNode the camera and the display use
// (same layout; its constructor and destructor symbols map to the functions defined
// here). The class is declared here in full instead of extending that header, which
// belongs to the display files. Member names are descriptive (hypotheses).
//
// Bounds: follows SG_SXPrim (0x0016FAE8); .rdata: the sgSceneNode vftable
// (0x002AE728); .data 0x002E1B14 (jitter enabled); BSS 0x00366F18-0x0036776A.
// SG_Texture.cpp follows at 0x0016FD57.
#include <pon/pon.h>

#include "unknown/VectorMath.h"

class sgDisplay;

// ---- other files' code ---------------------------------------------------------------------------
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// ---- classes -------------------------------------------------------------------------------------
class sgSceneNode {
public:
    sgSceneNode();                                        // 0x0016FAE9
    virtual ~sgSceneNode();                               // 0: 0x0016FC83 (deleting 0x0016FCD3)
    virtual void vf01();                                  // 1: 0x00023ECD (empty)
    virtual void Draw(u32 matrix);                        // 2: 0x0016F10B (empty, ret 4; name a hypothesis)

    sgSceneNode* GetChild(s32 index);                     // 0x0016FB00
    void InsertChild(sgSceneNode* child, s32 index);      // 0x0016FB14: 0 first, 0x7FFFFFFF last
    void RemoveChild(sgSceneNode* child);                 // 0x0016FB60
    void Recurse(sgDisplay* display);                     // 0x0016FBA1
    void SetParent(sgSceneNode* parent, s32 index);       // 0x0016FC3A
    void Render(sgDisplay* display, const Mat4* view);    // 0x0016FCAC

    sgSceneNode* m_parent;        // 0x04
    sgSceneNode* m_firstChild;    // 0x08
    sgSceneNode* m_next;          // 0x0C
    MatrixTransform* m_transform; // 0x10
};
PON_SIZE(sgSceneNode, 0x14);

// The matrix stack (0x844 bytes; the first 0x40 bytes are never referenced, the
// constructor builds only the 32 matrices).
struct sgMatrixStack {
    u8 m_00[0x40];
    Mat4 m_matrices[0x20];        // 0x40
    s32 m_top;                    // 0x840: -1 when empty

    void Push(const Mat4* m);     // 0x0016FB88
};
PON_SIZE(sgMatrixStack, 0x844);
sgMatrixStack* __thiscall sgMatrixStack_Construct(sgMatrixStack* stack);   // 0x0016FC63

// ---- data ----------------------------------------------------------------------------------------
PON_DATA(0x00366F18) sgMatrixStack g_sgMatrixStack;   // constructed by the initializer 0x0021A140
PON_DATA(0x00367760) f32 g_sgJitter[2];         // x, y offsets (no code writes them)
PON_DATA(0x00367768) u8 g_sgPaused[2];          // two pause sources (hypothesis; no code writes them)
PON_DATA(0x002E1B14) u8 g_sgJitterEnabled = 1;  // set by 0x0016FD1B (the render list)
// Byte 0x0036775C: the jitter is not applied (MG_Display.cpp sets it around its passes
// and defines it; the slot lies in this file's BSS).
extern u8 g_mg_0036775C;
PON_REF(0x0036775C, &g_mg_0036775C);

// ---- sgSceneNode ---------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0016FAE9) sgSceneNode::sgSceneNode() {
    m_parent = NULL;
    m_firstChild = NULL;
    m_next = NULL;
    m_transform = NULL;
}

// "kids": `this` has three children 0x40100000 -> 0x40200000 -> 0x40300000.
// PON_FIXTURE kids: poke=0x4F000108:{0|0x40100000|0x40100000} poke=0x4010000C:{0|0x40200000}
// PON_FIXTURE kids: poke=0x4020000C:0x40300000 poke=0x4030000C:0

// PON_TEST: conv=thiscall args={0|1|2} ret=ptr use=kids
PON_FUNC(0x0016FB00) sgSceneNode* sgSceneNode::GetChild(s32 index) {
    sgSceneNode* node = m_firstChild;
    for (s32 n = index; n > 0; n--)
        node = node->m_next;
    return node;
}

// PON_TEST: conv=thiscall args=0x40500000,{0|1|2|0x7FFFFFFF} ret=void use=kids execute=0x0016FB00
PON_FUNC(0x0016FB14) void sgSceneNode::InsertChild(sgSceneNode* child, s32 index) {
    if (index == 0 || m_firstChild == NULL) {
        child->m_next = m_firstChild;
        m_firstChild = child;
        return;
    }
    if (index == 0x7FFFFFFF) {
        sgSceneNode* node = m_firstChild;
        while (node->m_next != NULL)
            node = node->m_next;
        node->m_next = child;
        return;
    }
    sgSceneNode* previous = GetChild(index - 1);
    child->m_next = previous->m_next;
    previous->m_next = child;
}

// PON_TEST: conv=thiscall args={0x40100000|0x40200000|0x40300000|0x40500000} ret=void use=kids
PON_FUNC(0x0016FB60) void sgSceneNode::RemoveChild(sgSceneNode* child) {
    sgSceneNode** link = &m_firstChild;
    if (*link == NULL)
        return;
    do {
        sgSceneNode* node = *link;
        if (node == child) {
            *link = child->m_next;
            child->m_next = NULL;
            return;
        }
        link = &node->m_next;
    } while (*link != NULL);
}

// ---- the matrix stack ----------------------------------------------------------------------------
// PON_TEST: conv=thiscall this=0x00366F18 args=ptr ret=void poke=0x00367758:{-1|0|5}
PON_FUNC(0x0016FB88) void sgMatrixStack::Push(const Mat4* m) {
    m_top++;
    m_matrices[m_top] = *m;
}

// Draws the node and its children: a node with a transform and children pushes
// transform * parent (transposed) for them. The test's vftable (0x40800000) has
// GetChild in slot 2, a function that reads its argument, so the argument is compared.
// PON_TEST: conv=thiscall args=0x40600000 ret=void seeds=64 use=kids poke=0x00367758:{0|3}
// PON_TEST: poke=0x4F000110:{0|0x40700000} poke=0x40700050:{0|1} poke=0x4F000100:0x40800000
// PON_TEST: poke=0x40800008:0x0016FB00
// PON_TEST: poke=0x40100000:0x002AE728 poke=0x40200000:0x002AE728 poke=0x40300000:0x002AE728
// PON_TEST: poke=0x40100010:0 poke=0x40200010:0 poke=0x40300010:0 poke=0x40100008:0 poke=0x40200008:0
// PON_TEST: poke=0x40300008:0 poke=0x40615ECC:{0|1|0x10005}
PON_FUNC(0x0016FBA1) void sgSceneNode::Recurse(sgDisplay* display) {
    Mat4* top = &g_sgMatrixStack.m_matrices[g_sgMatrixStack.m_top];
    MatrixTransform* transform = m_transform;
    bool pushed = false;
    if (transform != NULL) {
        if (!*((u8*)transform + 0x50))
            transform->Update();
        Mat4 m;
        m.SetProduct((const Mat4*)transform, top);
        m.Transpose();
        if (m_firstChild != NULL) {
            g_sgMatrixStack.Push(&m);
            pushed = true;
        }
    }
    Draw((u16)(*(u16*)((u8*)display + 0x15ECC) - 1));
    for (sgSceneNode* child = m_firstChild; child != NULL; child = child->m_next)
        child->Recurse(display);
    if (pushed)
        g_sgMatrixStack.m_top--;
}

// Moves the node under another parent (removing it from the old one).
// PON_TEST: conv=thiscall args={0|0x40500000},{0|1} ret=void poke=0x4F000104:{0|0x40600000}
PON_FUNC(0x0016FC3A) void sgSceneNode::SetParent(sgSceneNode* parent, s32 index) {
    if (m_parent != NULL)
        m_parent->RemoveChild(this);
    m_parent = parent;
    if (parent != NULL)
        parent->InsertChild(this, index);
}

// PON_TEST: conv=thiscall this=0x00366F18 ret=ptr
PON_FUNC(0x0016FC63) sgMatrixStack* __thiscall sgMatrixStack_Construct(sgMatrixStack* stack) {
    VectorConstructorIterator_00011087(stack->m_matrices, 0x40, 0x20, (void*)EmptyCtor_000FA33B);
    stack->m_top = -1;
    return stack;
}

// The destructor: leaves the parent and deletes the children (each removes itself: the
// stubbed deleting destructor of a child stores the next first child).
// PON_TEST: conv=thiscall ret=void stub=0x0016FC3A:{0} use=kids poke=0x40100000:0x002AE728
// PON_TEST: poke=0x40200000:0x002AE728 poke=0x40300000:0x002AE728
// PON_TEST: out=0x0016FCD3:*0x4F000108:{0|0x40200000|0x40300000}
PON_FUNC(0x0016FC83) sgSceneNode::~sgSceneNode() {
    SetParent(NULL, 0);
    while (m_firstChild != NULL)
        delete m_firstChild;
}

// Draws the tree under a view matrix.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void stub=0x0016FB88:{0} stub=0x0016FBA1:{0}
PON_FUNC(0x0016FCAC) void sgSceneNode::Render(sgDisplay* display, const Mat4* view) {
    g_sgMatrixStack.m_top = -1;
    g_sgMatrixStack.Push(view);
    Recurse(display);
}

// ---- pause flags and viewport jitter -------------------------------------------------------------
// PON_TEST: ret=int poke=0x00367768:{0|1|0x100|0x101}
PON_FUNC(0x0016FCEF) u32 sgIsPaused() {
    return g_sgPaused[0] | g_sgPaused[1];
}

// PON_TEST: ret=int poke=0x00367768:{0|1|0x100|0x101} poke=0x002E1B14:{0|1|0x100}
PON_FUNC(0x0016FD01) u32 sgViewportJitter_IsOn() {
    return g_sgJitterEnabled != 0 && (g_sgPaused[0] | g_sgPaused[1]) != 0;
}

// PON_TEST: args={0|1|0x100} ret=void
PON_FUNC(0x0016FD1B) void sgViewportJitter_Enable(u8 enable) {
    g_sgJitterEnabled = enable;
}

// Adds the jitter to a viewport's offsets (SG_GraphicsDevice_Xbox.cpp passes the
// viewport scale and offset; the scale is left alone).
// PON_TEST: args=ptr,ptr,0x40000100,0x40100100 ret=void poke=0x0036775C:{0|1|0x100}
// PON_TEST: poke=0x40000100:float poke=0x40100100:float poke=0x00367760:float poke=0x00367764:float
PON_FUNC(0x0016FD25) void sgViewportJitter_Apply(f32* scaleX, f32* scaleY, f32* offsetX, f32* offsetY) {
    if (g_mg_0036775C)
        return;
    *offsetX += g_sgJitter[0];
    *offsetY += g_sgJitter[1];
}
