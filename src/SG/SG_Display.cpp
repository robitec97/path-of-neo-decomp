// SG_Display.cpp - sgDisplay (Z:\M3\Code\SG\SG_Display.cpp), 0x0015F1B4-0x0015F4B8.
//
// Bounds (see docs/findings/SG_Display.md): it starts with the out-of-line
// constructors of its two arrays (0x0015F1B4, 0x0015F1C2: only the display's
// constructor uses them) after the sgCamera code (unknown/SG_Camera.cpp) and
// ends with the deleting destructor 0x0015F49D; SG_FastInstanceDraw.cpp starts
// at 0x0015F4B9. .rdata 0x002AD380-0x002AD3B7 (the __FILE__ string and the
// sgDisplay vftable), .bss 0x003272AC-0x003272B7. The functions are in link order.
#include "SG/SG_Display.h"

#include "Matrix/Shared/General/SXCamera.h"
#include "unknown/SG_Camera.h"

#define SG_DISPLAY_FILE "Z:\\M3\\Code\\SG\\SG_Display.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();

// =====================================================================================
// Externals
// =====================================================================================
// The compiler's vector constructor iterator and the empty constructor it is
// given for the matrices (identical-code folded with hkVector4's).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);
// The two constructors below, by their original addresses (for the iterator).
void sgRenderEntry_Ctor_0015F1B4();
PON_REF(0x0015F1B4, &sgRenderEntry_Ctor_0015F1B4);
void sgRenderListSlot_Ctor_0015F1C2();
PON_REF(0x0015F1C2, &sgRenderListSlot_Ctor_0015F1C2);

PON_REF(0x0030BF80, &g_mat4Identity);

extern SXViewport* g_viewport;   // the current viewport (SXCamera.cpp's name)
PON_REF(0x002EEC5C, &g_viewport);

PON_REF(0x0016FCAC, &sgSceneNode::Render_0016FCAC);

// suSafeDelete (SU_DataSet.h): the instance for polymorphic types, shared by
// identical-code folding (deletes through the virtual destructor, clears).
void suSafeDeleteCamera_00114D44(sgCamera*& p);
PON_REF(0x00114D44, &suSafeDeleteCamera_00114D44);

// The skinned part being drawn (SG_Shader_Skeleton.cpp), cleared after each list.
extern void* g_sgSkinPart_00367D74;
PON_REF(0x00367D74, &g_sgSkinPart_00367D74);

// sgRenderList (SG_RenderList.cpp, vftable 0x002ADDE8) as the display uses it.
class sgDisplayRenderListView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void Draw(sgDisplay* display);   // 3 (0x0C): 0x00168D49 and the subclasses' own
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();                     // 7: Add (0x00168829)
    virtual void Reset();                    // 8 (0x20): 0x0016886F
};
static inline sgDisplayRenderListView* ListView(sgRenderList* list) {
    return (sgDisplayRenderListView*)list;
}

// What DrawObject is given: slot 2 returns a material whose slot 2 (sgMaterial's
// AddToRenderLists, SG_Material.cpp) files the object.
class sgDisplayMaterial {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void AddToRenderLists(int key, sgDisplayObject* object, void* extra);   // 2 (0x08)
};
class sgDisplayObject {
public:
    virtual void vf00();
    virtual void vf01();
    virtual sgDisplayMaterial* GetMaterial();   // 2 (0x08)
};

// =====================================================================================
// Data
// =====================================================================================
PON_DATA(0x003272AC) sgDisplay* sgDisplay::s_current;
PON_DATA(0x003272B0) sgRenderList* sgDisplay::s_currentList;
PON_DATA(0x003272B4) s32 sgDisplay::s_currentType;

// =====================================================================================
// Functions
// =====================================================================================
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015F1B4) sgRenderEntry* __thiscall sgRenderEntry_Construct(sgRenderEntry* self) {
    self->value = 0;
    self->key = 0;
    self->object = NULL;
    return self;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015F1C2) sgRenderListSlot* __thiscall sgRenderListSlot_Construct(sgRenderListSlot* self) {
    self->list = NULL;
    self->enabled = 0;
    return self;
}

// PON_TEST: ret=ptr poke=0x003272AC:{0|0x4C000000|0x40100000}
PON_FUNC(0x0015F1CC) sgDisplay* sgDisplay::GetCurrent() {
    return s_current;
}

// Every matrix starts as the identity (0x578 assignments); the camera is
// allocated last (line 0x23), or not (the NULL path of new).
// PON_TEST: conv=thiscall ret=ptr seeds=16 stub=0x00046D5B:{0|0x4C000000}
PON_FUNC(0x0015F1D2) sgDisplay::sgDisplay() {
    VectorConstructorIterator_00011087(m_lists, sizeof(sgRenderListSlot), kRenderLists,
                                       (void*)&sgRenderListSlot_Ctor_0015F1C2);
    VectorConstructorIterator_00011087(m_matrices, sizeof(Mat4), kMatrices, (void*)&EmptyCtor_000FA33B);
    m_matrixCount = 0;
    VectorConstructorIterator_00011087(m_entries, sizeof(sgRenderEntry), kEntries,
                                       (void*)&sgRenderEntry_Ctor_0015F1B4);
    m_entryCount = 0;
    m_camera = NULL;
    for (int i = 0; i < kMatrices; i++)
        m_matrices[i] = g_mat4Identity;
    m_camera = new (SG_DISPLAY_FILE, 0x23) sgCamera;
}

// Slot 3.
// PON_TEST: conv=thiscall ret=void poke=0x003272AC:{0|0x4F000100|0x40100000}
PON_FUNC(0x0015F298) void sgDisplay::EndUpdate() {
    s_current = NULL;
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0015F2A0) void sgDisplay::DrawScene(sgSceneNode* root) {
    root->Render_0016FCAC(this, &m_viewProj);
}

// The object's slot 2 returns a fake material whose slot 2 takes three words;
// both slots are real ones (sgMesh's GetMaterial 0x00162EFA, stubbed;
// sgMaterial_Louie's AddToRenderLists 0x001794B2, which reads its three words)
// so that the harness compares the arguments. The key is read as 16 bits.
// PON_TEST: conv=thiscall args={0|1|0x7FFF|0x18000|-1},0x40100000 ret=void
// PON_TEST: poke=0x40100000:0x002ADA00 stub=0x00162EFA:0x40300000 poke=0x40300000:0x002AFA8C
PON_FUNC(0x0015F2B4) void sgDisplay::DrawObject(s16 key, sgDisplayObject* object) {
    object->GetMaterial()->AddToRenderLists(key, object, NULL);
}

// The count is poked around the limit (0x1C00); the index is returned in AX.
// PON_TEST: conv=thiscall args=ptr ret=int16 poke=0x4F02AFD0:{0|5|0x1BFF|0x1C00|0x2000}
// PON_TEST: poke=0x40000100:0x11111111 poke=0x40000104:0x22223333 poke=0x40000108:0x44444444
PON_FUNC(0x0015F2D4) s16 sgDisplay::AddEntry(const sgRenderEntry* entry) {
    if (m_entryCount >= kEntries)
        return 0;
    m_entries[m_entryCount] = *entry;
    m_entryCount++;
    return m_entryCount - 1;
}

// The count is read again after the copy (an out-of-line call): the copy's
// stub changes it to show that.
// PON_TEST: conv=thiscall args=ptr ret=int16 poke=0x4F015FCC:{0|5|0x577|0x578|0x600}
// PON_TEST: out=0x001101ED:*0x4F015FCC:{0|7|0x100}
PON_FUNC(0x0015F30D) s16 sgDisplay::AddMatrix(const Mat4* m) {
    if (m_matrixCount >= kMatrices)
        return 0;
    m_matrices[m_matrixCount++] = *m;
    return m_matrixCount - 1;
}

// Slots 0 and 1 hold a real list (sgRenderList vftable; slot 8 stubbed), the
// others whatever the seed gives.
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4A000000} poke=0x4F00010C:{0x4A000000|0}
// PON_TEST: poke=0x4A000000:0x002ADDE8
PON_FUNC(0x0015F349) void sgDisplay::ResetRenderLists() {
    sgRenderListSlot* slot = m_lists;
    for (int i = kRenderLists; i != 0; i--, slot++) {
        if (slot->list)
            ListView(slot->list)->Reset();
    }
}

// PON_TEST: conv=thiscall args={0|1|-1|0x7FFF|0x8000|0x12345} ret=ptr
PON_FUNC(0x0015F365) sgRenderEntry* sgDisplay::GetEntry(s16 index) {
    return &m_entries[index];
}

// PON_TEST: conv=thiscall args={0|3|24},{0|0x40100000|0x40200000} ret=void
PON_FUNC(0x0015F378) void sgDisplay::SetRenderList(int type, sgRenderList* list) {
    if (list) {
        m_lists[type].list = list;
        m_lists[type].enabled = 1;
    } else {
        m_lists[type].list = NULL;
        m_lists[type].enabled = 0;
    }
}

// PON_TEST: conv=thiscall args={0|5|24} ret=ptr
PON_FUNC(0x0015F39B) sgRenderList* sgDisplay::GetRenderList(int type) {
    return m_lists[type].list;
}

// PON_TEST: ret=ptr poke=0x003272B0:{0|0x4C000000|0x40100000}
PON_FUNC(0x0015F3A6) sgRenderList* sgDisplay::GetCurrentRenderList() {
    return s_currentList;
}

// PON_TEST: ret=int poke=0x003272B4:{0|5|19|-1}
PON_FUNC(0x0015F3AC) int sgDisplay::GetCurrentRenderListType() {
    return s_currentType;
}

// Slot 1 of the display holds a real list (sgRenderList's vftable, or
// sgRenderList_ProjectedShadow's, whose slot 3 reads the display argument; slot
// 3 stubbed); the enabled flag is a byte (0x100 is off).
// PON_TEST: conv=thiscall args={1|1|1|0} ret=void poke=0x4F00010C:{0x4A000000|0x4A000000|0}
// PON_TEST: poke=0x4F000110:{1|0x100|0|1} poke=0x4A000000:{0x002ADDE8|0x002ADE30}
// PON_TEST: poke=0x003272B0:0x40500000 poke=0x003272B4:7 poke=0x00367D74:0x40600000
PON_FUNC(0x0015F3B2) void sgDisplay::DrawRenderList(int type) {
    if (m_lists[type].enabled && m_lists[type].list) {
        s_currentType = type;
        s_currentList = m_lists[type].list;
        ListView(s_currentList)->Draw(this);
    }
    s_currentList = NULL;
    s_currentType = 0;
    g_sgSkinPart_00367D74 = NULL;
}

// The camera is deleted through suSafeDelete; the base's inline destructor
// stores suNonCopyable's vftable last.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015F3F0) sgDisplay::~sgDisplay() {
    suSafeDeleteCamera_00114D44(m_camera);
}

// Slot 1. The list reset is a tail call.
// PON_TEST: conv=thiscall ret=void poke=0x003272AC:0x40500000
PON_FUNC(0x0015F42B) void sgDisplay::Update() {
    m_matrixCount = 0;
    m_entryCount = 0;
    s_current = this;
    ResetRenderLists();
}

// The matrix helpers run for real on a poked camera matrix; the projection
// (0x0015F134) is a stub, so m_proj keeps the seed's contents. The transposed
// matrix handed to AddMatrix is compared.
// PON_TEST: conv=thiscall ret=void poke=0x002EEC5C:0x4C000000 poke=0x4C000238:float poke=0x4C00023C:float
// PON_TEST: poke=0x4C000240:float poke=0x4C00024C:float poke=0x4C000258:float poke=0x4C000270:float
// PON_TEST: poke=0x4C000274:0x3F800000 execute=0x001101ED,0x0011012B,0x0011066E,0x0011209F
// PON_TEST: deref=0x0015F30D:0:64
PON_FUNC(0x0015F444) void sgDisplay::SetupView() {
    m_viewProj = g_viewport->camera.matrix;
    sgCamera_GetProjection(&m_proj);
    m_viewProj.Concatenate(&m_proj);
    Mat4 transposed(m_viewProj);
    transposed.Transpose();
    AddMatrix(&transposed);
}

// 0x0015F49D: sgDisplay's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_Display.tsv).
