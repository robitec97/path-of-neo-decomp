// SG_RenderList.cpp - the display's render lists (Z:\M3\Code\SG\SG_RenderList.cpp),
// 0x001687B0-0x00169B89.
//
// Bounds (see docs/findings/SG_RenderList.md): the __FILE__ is used by the
// list constructor (0x001687C0, line 0x30). The file starts with the current
// element's getter/setter (0x001687B0/0x001687B6, the first users of its .bss
// 0x0033EA3C) after sgRenderElement's code (SG_RenderElement.cpp) and ends with
// sgRenderList_DepthSorted's destructor thunk (0x00169B85); SG_RenderSurface.cpp
// follows at 0x00169B8A. .rdata 0x002ADDE4-0x002ADEA3 (the five vftables and
// the __FILE__), .data 0x002E179C, .bss 0x0033EA3C-0x0033EAAB. It holds the
// std::sort instances for the sorted lists and the vector<sgSortEntry> members
// with the out-of-line copies SU_DataSet.cpp's vector of 8-byte entries shares.
// The functions are in link order.
#include "SG/SG_RenderList.h"

#include "SG/SG_GraphicsDevice.h"
#include "SG/SG_RenderSurface.h"
#include "SG/Shaders/SG_ShaderPrograms.h"
#include "SU/DkStdexcept.h"
#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"

#define SG_RENDERLIST_FILE "Z:\\M3\\Code\\SG\\SG_RenderList.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B); `throw()`: null-checked as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void* operator new(unsigned int size);   // 0x00046D72 (SXAlloc.cpp)
void operator delete(void* p);           // 0x0004697B (SXAlloc.cpp)
// Placement new (constructs in given storage; no allocation).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// =====================================================================================
// Externals
// =====================================================================================
// The current display (mgDisplayGame, MG_Display.cpp) and its viewport setter.
extern sgDisplay* g_sgListDisplay_003126A8;
PON_REF(0x003126A8, &g_sgListDisplay_003126A8);
class sgListDisplayGame {
public:
    void SetViewport_00157966(u8 full);
};
PON_REF(0x00157966, &sgListDisplayGame::SetViewport_00157966);
PON_REF(0x0015F1CC, &sgDisplay::GetCurrent);
PON_REF(0x0015F2D4, &sgDisplay::AddEntry);
PON_REF(0x0015F365, &sgDisplay::GetEntry);

// SG_Shader_Background.cpp: the object of the next background draw.
void sgShader_SetObject_001735D7(void* object);
PON_REF(0x001735D7, &sgShader_SetObject_001735D7);
// The skeleton shader's light direction (SG_Shader_Skeleton.cpp).
void sgShader_SetSkinVector_00176834(const Vec3* v);
PON_REF(0x00176834, &sgShader_SetSkinVector_00176834);
// A device flag of another SG file (a byte at 0x002E1B14; hypothesis: viewport jitter on).
void sgSetViewFlag_0016FD1B(u8 on);
PON_REF(0x0016FD1B, &sgSetViewFlag_0016FD1B);
// Clears a surface to a colour and depth (SG_RenderSurface.cpp; cdecl, the colour by value).
void sgSurface_Fill_00169EE2(sgRenderSurface* surface, ColourF colour, f32 depth);
PON_REF(0x00169EE2, &sgSurface_Fill_00169EE2);

// SX3Material's sort key (SX3Material.cpp; thiscall).
struct sgListSX3Material {
    u32 GetSortKey_000A8942();   // 0 opaque, else 20 - the sort group
};
PON_REF(0x000A8942, &sgListSX3Material::GetSortKey_000A8942);

// The compiler's vector constructor iterator and the folded empty constructor.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// The colour white (1, 1, 1, 1; SG_GraphicsDevice_Xbox.cpp's name).
extern const ColourF g_colourWhite_002D6F40;
PON_REF(0x002D6F40, &g_colourWhite_002D6F40);

// SU_DataSet.cpp's array delete (identical code; SG_RenderSurface_Xbox.cpp's 0x0016A70A).
void sgListDeleteArray_0016A70A(s16*& p);
PON_REF(0x0016A70A, &sgListDeleteArray_0016A70A);

PON_REF(0x0011608C, &sgSortEntryVector::_Tidy);
PON_REF(0x00115FFC, &sgSortEntryVector::_Ufill);
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);

// SU_DataSet.cpp's algorithm instances for its 8-byte registration entries
// (identical code folded with the sort entries').
sgSortEntry* sgSort_Uninitialized_copy_00115E11(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest,
                                                DkAllocator& al);
PON_REF(0x00115E11, &sgSort_Uninitialized_copy_00115E11);
void sgSort_fill_00114D5A(sgSortEntry* first, sgSortEntry* last, const sgSortEntry& value);
PON_REF(0x00114D5A, &sgSort_fill_00114D5A);
sgSortEntry* sgSort_Copy_backward_opt_00114D7C(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest,
                                               DkNonscalarPtrTag);
PON_REF(0x00114D7C, &sgSort_Copy_backward_opt_00114D7C);

// The folded slots of the lists' vftables: the empty function and two getters.
PON_REF(0x00023ECD, &sgRenderList::vf01);
PON_REF(0x00023ECD, &sgRenderList::vf02);
PON_REF(0x00023ECD, &sgRenderList::vf04);
PON_REF(0x00117B81, &sgRenderList::GetCount);
PON_REF(0x00162F17, &sgRenderList::GetCapacity);

// `throw E(message)` as MSVC emits it (see SG_GraphicsDevice_Xbox.cpp).
template <class E>
__forceinline void sgListThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// One shadow-casting light (0x214 bytes) of the object at gamepointers +0x1B8,
// from its +0x1E8 (ShadowRenderList.cpp's mgShadowLight).
struct sgShadowLightRecord {
    u8 m_00[0x38];
    Vec3 m_38;            // the light's position (hypothesis)
    Vec3 m_44;            // the point it faces (hypothesis)
    u8 m_50[0x214 - 0x50];
};
PON_SIZE(sgShadowLightRecord, 0x214);

// The sort algorithms (cdecl templates of <algorithm>/<xutility>/<memory>
// instantiated for the sort entries and std::less; in link order below).
sgSortEntry* sgSort_Copy_opt(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest, DkNonscalarPtrTag);
void sgSort_Construct(sgSortEntry* ptr, const sgSortEntry& value);
void sgSort_iter_swap(sgSortEntry* a, sgSortEntry* b);
sgSortEntry* sgSort_copy(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest);
sgSortEntry* sgSort_copy_backward(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest);
void sgSort_Med3(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, sgSortLess pred);
void sgSort_Push_heap(sgSortEntry* first, s32 hole, s32 top, sgSortEntry value, sgSortLess pred);
void sgSort_Rotate(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, s32*, sgSortEntry*);
void sgSort_Uninit_fill_n(sgSortEntry* first, u32 count, const sgSortEntry& value, DkAllocator&, DkNonscalarPtrTag);
void sgSort_Median(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, sgSortLess pred);
void sgSort_Adjust_heap(sgSortEntry* first, s32 hole, s32 bottom, sgSortEntry value, sgSortLess pred);
void sgSort_Rotate_cat(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, sgRandomAccessTag);
void sgSort_Pop_heap(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest, sgSortEntry value, sgSortLess pred,
                     s32*);
sgSortEntryRange sgSort_Unguarded_partition(sgSortEntry* first, sgSortEntry* last, sgSortLess pred);
void sgSort_Make_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred, s32*, sgSortEntry*);
void sgSort_rotate(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last);
void sgSort_Pop_heap_0(sgSortEntry* first, sgSortEntry* last, sgSortLess pred, sgSortEntry*);
void sgSort_make_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred);
void sgSort_Insertion_sort(sgSortEntry* first, sgSortEntry* last, sgSortLess pred);
void sgSort_pop_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred);
void sgSort_sort_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred);
void sgSort_Sort(sgSortEntry* first, sgSortEntry* last, s32 ideal, sgSortLess pred);
void sgSort_sort(sgSortEntry* first, sgSortEntry* last, sgSortLess pred);

// =====================================================================================
// Data
// =====================================================================================
PON_DATA(0x0033EA3C) sgRenderElement* g_sgRenderElement;
PON_DATA(0x0033EA40) sgListMaterial* g_sgRenderMaterial;
PON_DATA(0x0033EA44) s32 g_sgRenderSortCounter;
PON_DATA(0x0033EA48) f32 g_sgRenderDepth;
PON_DATA(0x0033EA50) u8 g_sgRenderWireframe;
PON_DATA(0x0033EA54) s32 g_sgShadowLight;
PON_DATA(0x0033EA58) s32 g_sgShadowMatrix;
PON_DATA(0x0033EA5C) void* g_sgShadowLightRecord;
PON_DATA(0x0033EA60) sgRenderList_ProjectedShadow* g_sgProjectedShadowList;
PON_DATA(0x0033EAA8) f32 g_sgRenderSortKey;
PON_DATA(0x002E179C) s16 g_sgRenderMatrixKey = -1;

// =====================================================================================
// sgRenderList
// =====================================================================================
// PON_TEST: ret=ptr poke=0x0033EA3C:{0|0x40000000}
PON_FUNC(0x001687B0) sgRenderElement* sgRenderList::GetCurrentElement() {
    return g_sgRenderElement;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001687B6) void sgRenderList::SetCurrentElement(sgRenderElement* element) {
    g_sgRenderElement = element;
}

// The index array is allocated with the list (line 0x30), not NULL-checked.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=ptr stub=0x00046D5B:{0x40000000|0}
PON_FUNC(0x001687C0) sgRenderList::sgRenderList(s32 capacity) : m_handled(0), m_capacity(capacity), m_count(0) {
    m_entries = (s16*)operator new(capacity * sizeof(s16), SG_RENDERLIST_FILE, 0x30);
}

// PON_TEST: conv=thiscall args={0|1|-1|0x7FFF|0x18000} ret=ptr poke=0x4F000110:0x40000000
// PON_TEST: poke=0x40000000:0x00058003 poke=0x003126A8:0x41000000
PON_FUNC(0x0016880E) sgRenderEntry* sgRenderList::GetEntry(s16 index) {
    return g_sgListDisplay_003126A8->GetEntry(m_entries[index]);
}

// Slot 7: files an entry in the display and keeps its index (when there is room).
// The entry handed to AddEntry is compared; its index is stored.
// PON_TEST: conv=thiscall args={1|0x8001|0x12345},int,ptr ret=void poke=0x4F00010C:{0|3|4|5}
// PON_TEST: poke=0x4F000108:{4|5} poke=0x4F000110:0x40000000 poke=0x003126A8:0x41000000
// PON_TEST: deref=0x0015F2D4:0:4 deref=0x0015F2D4:0@4:2 deref=0x0015F2D4:0@8:4 stub=0x0015F2D4:{0|7|0x18000}
PON_FUNC(0x00168829) void sgRenderList::Add(u16 key, u32 value, void* object) {
    if (m_count < m_capacity) {
        sgRenderEntry entry;
        entry.value = value;
        entry.key = key;
        entry.object = object;
        m_entries[m_count] = g_sgListDisplay_003126A8->AddEntry(&entry);
        m_count++;
    }
}

// Slot 8.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016886F) void sgRenderList::Reset() {
    m_count = 0;
}

// Draws one entry: its matrix (when another than the last), then each pass of
// its element's material. The element and material are real objects whose
// slots read their arguments (sgMesh, sgMaterial_Louie; slots stubbed); the
// device is the real one.
// PON_FIXTURE de: conv=thiscall args=0x40000000,0x41000000 ret=void poke=0x40000000:0x42000000
// PON_FIXTURE de: poke=0x40000004:{0|1|0x8001} poke=0x40000008:0x43000000 poke=0x42000000:0x002ADA00
// PON_FIXTURE de: stub=0x00162EFA:0x44000000 poke=0x44000000:0x002AFA8C stub=0x0017898A:{0|1|3|-1}
// PON_FIXTURE de: poke=0x002E179C:{0|1|0xFFFF} poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE de: out=0x001794C8:*0x4F000104:{0|1}
// PON_TEST: use=de
PON_FUNC(0x00168874) void sgRenderList::DrawEntry(sgRenderEntry* entry, sgDisplay* display) {
    g_sgRenderElement = (sgRenderElement*)entry->value;
    s16 key = entry->key;
    if (g_sgRenderMatrixKey != key) {
        g_sgRenderMatrixKey = key;
        sgGraphicsDevice::s_instance->SetWorldViewProjection(&display->m_matrices[key]);
    }
    sgListMaterial* material = (sgListMaterial*)((sgRenderElement*)entry->value)->GetMaterial();
    s32 passes = material->CountPasses();
    for (s32 pass = 0; pass < passes; pass++) {
        m_handled = 0;
        sgShader_SetObject_001735D7(NULL);
        material->Apply(entry->object, pass);
        if (!m_handled)
            ((sgRenderElement*)entry->value)->Draw();
    }
    g_sgRenderMaterial = material;
}

// Draws every entry (stops at a missing one).
// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:{0|1|3|-1} stub=0x0016880E:{0x40000000|0x40000000|0}
// PON_TEST: stub=0x0015F1CC:0x41000000
PON_FUNC(0x00168911) void sgRenderList::DrawEntries() {
    if (m_count <= 0)
        return;
    g_sgRenderMatrixKey = -1;
    g_sgRenderMaterial = NULL;
    sgDisplay* display = sgDisplay::GetCurrent();
    g_sgRenderMaterial = NULL;
    for (s32 i = 0; i < m_count; i++) {
        sgRenderEntry* entry = GetEntry(i);
        if (!entry)
            break;
        DrawEntry(entry, display);
    }
}

// Slot 3 of MG_Display.cpp's character list: only when it has entries (slot 5).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002AC950 stub=0x00117B81:{0|1|-1}
PON_FUNC(0x0016895F) void sgRenderList_Character::Draw(sgDisplay* display) {
    if (GetCount() > 0) {
        g_sgRenderMatrixKey = -1;
        g_sgRenderMaterial = NULL;
        DrawEntries();
    }
}

// Slot 3 of MG_Display.cpp's background list: in wireframe (fill mode 1) when
// the debug switch is on, then solid again.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x0033EA50:{0|1|0x100} poke=0x003282D8:0x45000000
// PON_TEST: poke=0x45000000:0x002AD89C
PON_FUNC(0x00168985) void sgRenderList_Background::Draw(sgDisplay* display) {
    g_sgRenderMatrixKey = -1;
    g_sgRenderMaterial = NULL;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    if (g_sgRenderWireframe)
        device->SetFillMode(1);
    DrawEntries();
    if (g_sgRenderWireframe)
        device->SetFillMode(2);
}

// =====================================================================================
// sgRenderList_ProjectedShadow (part 1)
// =====================================================================================
// PON_TEST: ret=ptr poke=0x0033EA60:{0|0x40000000}
PON_FUNC(0x001689CE) sgRenderList_ProjectedShadow* sgRenderList_ProjectedShadow::GetInstance() {
    return g_sgProjectedShadowList;
}

// PON_TEST: conv=thiscall args={0|1|15},int ret=void
PON_FUNC(0x001689D4) void sgRenderList_ProjectedShadow::SetLightValue(s32 light, s32 value) {
    m_lightValues[light] = value;
}

// PON_TEST: conv=thiscall args={0|1|15},float ret=void
PON_FUNC(0x001689E3) void sgRenderList_ProjectedShadow::SetLightFloat(s32 light, f32 value) {
    m_lightFloats[light] = value;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001689F6) void sgRenderList_ProjectedShadow::SetShadowBuffer(sgRenderSurface* surface) {
    m_shadowBuffer = surface;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00168A00) void sgRenderList_ProjectedShadow::SetTempBuffer(sgRenderSurface* surface) {
    m_tempBuffer = surface;
}

// After a light's casters (command 3): when the light has a texture, it is
// drawn into the temporary surface and the shadow buffer blended over it
// (blend 3), the receivers then use the temporary surface (GetSurface);
// without one only the blend mode is set (3). The viewport is restored either way.
// The device is the real one (its draw and state slots stubbed); the surfaces
// are real sgRenderSurface_Xbox objects; the two quad corner pairs are compared.
// PON_FIXTURE eb: conv=thiscall ret=void poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE eb: poke=0x0033EA54:{0|1|3} poke=0x4F000120:{0|0x46000000} poke=0x4F000124:{0x46100000|0}
// PON_FIXTURE eb: poke=0x4F00012C:{0|0x46200000} poke=0x4F000114:0x47000000 poke=0x4F000118:0x47100000
// PON_FIXTURE eb: poke=0x47000000:0x002ADF0C poke=0x47100000:0x002ADF0C poke=0x003126A8:0x48000000
// PON_FIXTURE eb: deref=0x001606F6:0:8 deref=0x001606F6:1:8
// PON_TEST: use=eb
PON_FUNC(0x00168A0A) void sgRenderList_ProjectedShadow::CombineLightTexture() {
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    device->SetZEnable(1);
    device->SetZWriteEnable(0);
    device->SetTextureAddress(0, 0, 0);
    if (m_lightValues[g_sgShadowLight] != 0) {
        device->SetZEnable(0);
        device->SetCullMode(0);
        device->SetDepthBias(0.0f);
        m_tempBuffer->Begin();
        device->SetShader(g_sgShader_Screen_id, 0);
        device->SetTexture(0, (sgTexture*)m_lightValues[g_sgShadowLight]);
        device->SetBlendMode(0);
        {
            f32 a[2] = {0.0f, 0.0f};
            f32 b[2] = {1.0f, 1.0f};
            device->DrawQuad(a, b, &g_colourWhite_002D6F40, 0.0f, 0.0f, 1.0f, 1.0f);
        }
        device->SetTexture(0, (sgTexture*)m_shadowBuffer->GetTexture());
        device->SetBlendMode(3);
        {
            f32 a[2] = {0.0f, 0.0f};
            f32 b[2] = {1.0f, 1.0f};
            device->DrawQuad(a, b, &g_colourWhite_002D6F40, 0.0f, 0.0f, 1.0f, 1.0f);
        }
        m_tempBuffer->End();
        device->SetZEnable(1);
        device->SetBlendMode(2);
    } else {
        device->SetBlendMode(3);
    }
    ((sgListDisplayGame*)g_sgListDisplay_003126A8)->SetViewport_00157966(0);
    sgSetViewFlag_0016FD1B(1);
}

// Z, z-write and blending off (`this` unused).
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
PON_FUNC(0x00168B93) void sgRenderList_ProjectedShadow::ResetStates() {
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    device->SetZEnable(0);
    device->SetZWriteEnable(0);
    device->SetBlendMode(0);
}

// Commands (entries without an element; see the Draw slot), through slot 7
// (the real sgRenderList::Add, stubbed).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168BB7) void sgRenderList_ProjectedShadow::BeginLight() {
    Add(0, 0, (void*)0);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168BC2) void sgRenderList_ProjectedShadow::EndLight() {
    Add(0, 0, (void*)1);
}

// The matrix is copied (Mat4::operator=, run for real) to the next slot.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000100:0x002ADE30 poke=0x4F008220:{0|1|0x201}
// PON_TEST: execute=0x001101ED poke=0x40000100:1 poke=0x40000104:2 poke=0x4000013C:3
PON_FUNC(0x00168BCE) void sgRenderList_ProjectedShadow::PushMatrix(const Mat4* m) {
    m_matrices[m_matrixCount] = *m;
    m_matrixCount++;
    Add(0, 0, (void*)2);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168C01) void sgRenderList_ProjectedShadow::BeginReceivers() {
    Add(0, 0, (void*)3);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168C0D) void sgRenderList_ProjectedShadow::BeginCasters() {
    Add(0, 0, (void*)4);
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00168C19) void sgRenderList_ProjectedShadow::Clear() {
    m_matrixCount = 0;
    g_sgShadowMatrix = -1;
    for (int i = 0; i < 16; i++)
        m_lightValues[i] = 0;
    sgSetViewFlag_0016FD1B(1);
}

// Leaves the shadow buffer (when drawing into it): its End, the full viewport.
// PON_TEST: conv=thiscall ret=void poke=0x4F00011C:{0|1|0x100} poke=0x4F000114:0x47000000
// PON_TEST: poke=0x47000000:0x002ADF0C poke=0x003126A8:0x48000000
PON_FUNC(0x00168C3C) void sgRenderList_ProjectedShadow::EndShadowTarget() {
    if (m_active) {
        sgSetViewFlag_0016FD1B(1);
        m_shadowBuffer->End();
        m_active = 0;
        ((sgListDisplayGame*)g_sgListDisplay_003126A8)->SetViewport_00157966(0);
    }
}

// PON_TEST: ret=ptr poke=0x0033EA5C:{0|0x40000000}
PON_FUNC(0x00168C68) void* sgRenderList_ProjectedShadow::GetLightRecord() {
    return g_sgShadowLightRecord;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x0033EA58:{0|1|-1|0x201}
PON_FUNC(0x00168C6E) Mat4* sgRenderList_ProjectedShadow::GetMatrix() {
    return &m_matrices[g_sgShadowMatrix];
}

// PON_TEST: conv=thiscall ret=int poke=0x0033EA54:{0|1|15}
PON_FUNC(0x00168C7E) s32 sgRenderList_ProjectedShadow::GetLightValue() {
    return m_lightValues[g_sgShadowLight];
}

// The surface a light's shadow is drawn into: the shadow buffer, or the
// temporary one when the light has a texture.
// PON_TEST: conv=thiscall ret=ptr poke=0x0033EA54:{0|1|15} poke=0x4F000124:{0|5}
PON_FUNC(0x00168C88) sgRenderSurface* sgRenderList_ProjectedShadow::GetSurface() {
    return m_lightValues[g_sgShadowLight] == 0 ? m_shadowBuffer : m_tempBuffer;
}

// PON_TEST: conv=thiscall ret=bool poke=0x4F00011C:{0|1|0x100}
PON_FUNC(0x00168C9C) u8 sgRenderList_ProjectedShadow::IsIdle() {
    return m_active == 0;
}

// sgRenderList_Sorted<float>'s slot 8 (Reset).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x00168CA5) void sgRenderList_Sorted<float>::Reset() {
    m_sortCount = 0;
    m_count = 0;
}

// =====================================================================================
// vector<sgSortEntry> and the sort algorithms (part 1)
// =====================================================================================
// The vector's size and capacity (also SU_DataSet.cpp's vector of 8-byte
// registration entries: identical code folded).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x40000000} poke=0x4F000108:{0x40000000|0x40000008|0x40000100}
PON_FUNC(0x00168CAE) u32 sgSortEntryVector::size() const {
    return m_first == 0 ? 0 : m_last - m_first;
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x40000000} poke=0x4F00010C:{0x40000000|0x40000008|0x40000100}
PON_FUNC(0x00168CC1) u32 sgSortEntryVector::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// std::_Copy_opt (element by element: the entry is a class type).
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000128},0x40200100,int ret=ptr
PON_FUNC(0x00168CD4) sgSortEntry* sgSort_Copy_opt(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest,
                                                  DkNonscalarPtrTag) {
    for (; first != last; ++dest, ++first)
        *dest = *first;
    return dest;
}

// std::_Construct (placement copy; MSVC tests the pointer).
// PON_TEST: args={0|0x40000100},ptr ret=void
PON_FUNC(0x00168CF6) void sgSort_Construct(sgSortEntry* ptr, const sgSortEntry& value) {
    if (ptr != 0) {
        ptr->index = value.index;
        ptr->key = value.key;
    }
}

// std::iter_swap
// PON_TEST: args=0x40000100,{0x40100100|0x40000100} ret=void
PON_FUNC(0x00168D0D) void sgSort_iter_swap(sgSortEntry* a, sgSortEntry* b) {
    sgSortEntry tmp = *a;
    *a = *b;
    *b = tmp;
}

// =====================================================================================
// sgRenderList (part 2) and sgRenderList_ProjectedShadow (part 2)
// =====================================================================================
// Frees the index array; suNonCopyable's inline destructor stores its vftable last.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00168D2E) sgRenderList::~sgRenderList() {
    sgListDeleteArray_0016A70A(m_entries);
}

// Slot 3.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00168D49) void sgRenderList::Draw(sgDisplay* display) {
    g_sgRenderMatrixKey = -1;
    g_sgRenderMaterial = NULL;
    DrawEntries();
}

// The matrices are built by the compiler's array constructor iterator (the
// folded empty Mat4 constructor). The list registers itself as the instance.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=ptr
PON_FUNC(0x00168D60) sgRenderList_ProjectedShadow::sgRenderList_ProjectedShadow(s32 capacity)
    : sgRenderList(capacity), m_shadowBuffer(NULL), m_tempBuffer(NULL), m_active(0) {
    VectorConstructorIterator_00011087(m_matrices, sizeof(Mat4), 0x202, (void*)&EmptyCtor_000FA33B);
    m_matrixCount = 0;
    g_sgProjectedShadowList = this;
    Clear();
}

// PON_TEST: conv=thiscall ret=void poke=0x0033EA60:{0|0x4F000100}
PON_FUNC(0x00168DCB) sgRenderList_ProjectedShadow::~sgRenderList_ProjectedShadow() {
    g_sgProjectedShadowList = NULL;
}

// The current light's float (returned unrounded in ST0).
// PON_TEST: conv=thiscall ret=float poke=0x0033EA54:{0|1|15} poke=0x4F000160:float poke=0x4F000164:float
// PON_TEST: poke=0x4F00019C:float
PON_FUNC(0x00168DDD) x87 sgRenderList_ProjectedShadow::GetLightFloat() {
    return m_lightFloats[g_sgShadowLight];
}

// Enters the shadow buffer (unless already drawing into it): the viewport is
// the buffer's rectangle shrunk by a texel on each side (the border stays
// lit: hypothesis, for clamped lookups).
// The surface is a real sgRenderSurface_Xbox whose GetRect (stubbed) fills the
// rectangle; the viewport handed to the device is compared.
// PON_TEST: conv=thiscall ret=void poke=0x4F00011C:{0|1|2} poke=0x4F000114:0x47000000
// PON_TEST: poke=0x47000000:0x002ADF0C poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_TEST: out=0x00169C26:0@0:float out=0x00169C26:0@4:float out=0x00169C26:0@8:float
// PON_TEST: out=0x00169C26:0@12:float deref=0x00161D01:0:16
PON_FUNC(0x00168DE7) void sgRenderList_ProjectedShadow::BeginShadowTarget() {
    if (m_active != 1) {
        sgSetViewFlag_0016FD1B(0);
        m_shadowBuffer->Begin();
        m_active = 1;
        sgRect rect;
        m_shadowBuffer->GetRect(&rect);
        rect.right -= 1.0f;
        rect.bottom -= 1.0f;
        rect.left += 1.0f;
        rect.top += 1.0f;
        sgGraphicsDevice::s_instance->SetViewport(&rect);
    }
}

// =====================================================================================
// The sort algorithms (part 2)
// =====================================================================================
// std::copy (the iterator tag is an uninitialised empty object).
// PON_TEST: args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x00168E6B) sgSortEntry* sgSort_copy(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest) {
    return sgSort_Copy_opt(first, last, dest, DkNonscalarPtrTag());
}

// std::copy_backward (to SU_DataSet.cpp's _Copy_backward_opt, identical code folded).
// PON_TEST: args=ptr,ptr,ptr ret=ptr
PON_FUNC(0x00168E85) sgSortEntry* sgSort_copy_backward(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest) {
    return sgSort_Copy_backward_opt_00114D7C(first, last, dest, DkNonscalarPtrTag());
}

// std::_Med3: orders three entries (the swaps run for real).
// PON_TEST: args=0x40000100,0x40100100,0x40200100,int ret=void execute=0x00168D0D
// PON_TEST: poke=0x40000104:{0x3F800000|0x40000000|0x40400000|0x7FC00000}
// PON_TEST: poke=0x40100104:{0x3F800000|0x40000000|0x40400000|0xBF800000}
// PON_TEST: poke=0x40200104:{0x3F800000|0x40000000|0x40400000|0x7FC00000}
PON_FUNC(0x00168E9F) void sgSort_Med3(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, sgSortLess pred) {
    if (pred(*mid, *first))
        sgSort_iter_swap(mid, first);
    if (pred(*last, *mid))
        sgSort_iter_swap(last, mid);
    if (pred(*mid, *first))
        sgSort_iter_swap(mid, first);
}

// The keys of a 10-entry array at 0x40000100 (the heap and insertion sort tests).
// PON_FIXTURE keys: poke=0x40000104:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x4000010C:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x40000114:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x4000011C:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x40000124:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x4000012C:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x40000134:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x4000013C:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x40000144:{0x3F800000|0x40000000|0x40400000|0x40800000}
// PON_FIXTURE keys: poke=0x4000014C:{0x3F800000|0x40000000|0x40400000|0x40800000}

// std::_Push_heap: moves the hole up while the parent orders before the value.
// PON_TEST: args=0x40000100,{0|1|2|5|9},{0|1|3},int,{0x3F000000|0x40000000|0x40A00000},int ret=void use=keys
PON_FUNC(0x00168EEC) void sgSort_Push_heap(sgSortEntry* first, s32 hole, s32 top, sgSortEntry value,
                                           sgSortLess pred) {
    for (s32 idx = (hole - 1) / 2; top < hole && pred(*(first + idx), value); idx = (hole - 1) / 2) {
        *(first + hole) = *(first + idx);
        hole = idx;
    }
    *(first + hole) = value;
}

// std::_Rotate for random-access iterators: cycles of the gcd of the lengths.
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000118|0x40000130},{0x40000130|0x40000150},int,int
// PON_TEST: ret=void
PON_FUNC(0x00168F34) void sgSort_Rotate(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, s32*,
                                        sgSortEntry*) {
    s32 shift = mid - first;
    s32 count = last - first;
    for (s32 factor = shift; factor != 0;) {
        s32 tmp = count % factor;
        count = factor;
        factor = tmp;
    }
    if (count < last - first) {
        for (; 0 < count; --count) {
            sgSortEntry* hole = first + count;
            sgSortEntry* next = hole;
            sgSortEntry holeval = *hole;
            sgSortEntry* next1 = next + shift == last ? first : next + shift;
            while (next1 != hole) {
                *next = *next1;
                next = next1;
                next1 = shift < last - next1 ? next1 + shift : first + (shift - (last - next1));
            }
            *next = holeval;
        }
    }
}

// 0x00168FE2, 0x00168FFE: the deleting destructors of sgRenderList and
// sgRenderList_ProjectedShadow (compiler-generated, config/generated_functions.d).

// Slot 3: runs the commands (see the class) and draws the casters and
// receivers in between; afterwards colour writes on and the list cleared.
// Command 0 clears the shadow buffer to white (depth 1) and hands the shader
// the light's direction (from its +0x38 to its +0x44, normalized).
// Entries come from GetEntry (stubbed): a missing one, an element (drawn) and
// each command; the device is the real one (slots stubbed).
// PON_FIXTURE pd: conv=thiscall args=ptr ret=void seeds=128 poke=0x4F000100:0x002ADE30
// PON_FIXTURE pd: stub=0x00117B81:{0|1|4|7} poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE pd: stub=0x0016880E:{0x40000000|0x40000010|0x40000020|0x40000030|0x40000040|0x40000050|0}
// PON_FIXTURE pd: poke=0x40000000:0 poke=0x40000008:0 poke=0x40000010:0 poke=0x40000018:1
// PON_FIXTURE pd: poke=0x40000020:0 poke=0x40000028:2 poke=0x40000030:0 poke=0x40000038:3
// PON_FIXTURE pd: poke=0x40000040:0 poke=0x40000048:{4|5} poke=0x40000050:0x41000000
// PON_FIXTURE pd: poke=0x4F00011C:{0|1} poke=0x0033EA58:{0|5} poke=0x002EEC54:0x49000000
// PON_FIXTURE pd: poke=0x490001B8:0x48000000 poke=0x48000220:float poke=0x48000224:float
// PON_FIXTURE pd: poke=0x48000228:float poke=0x4800022C:float poke=0x48000230:float poke=0x48000234:float
// PON_FIXTURE pd: poke=0x48000434:float poke=0x48000440:float stub=0x00023E46:f{1.0}
// PON_FIXTURE pd: deref=0x00176834:0:12 deref=0x00169EE2:1:16
// PON_TEST: use=pd
PON_FUNC(0x0016901A) void sgRenderList_ProjectedShadow::Draw(sgDisplay* display) {
    if (GetCount() <= 0)
        return;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    g_sgRenderMatrixKey = -1;
    g_sgRenderMaterial = NULL;
    device->SetTextureAddress(0, 0, 0);
    s32 count = GetCount();
    g_sgShadowLight = 0;
    for (s32 i = 0; i < count; i++) {
        sgRenderEntry* entry = GetEntry(i);
        if (entry == NULL)
            continue;
        if (entry->value != 0) {
            DrawEntry(entry, display);
            continue;
        }
        switch ((s32)entry->object) {
        case 0: {
            sgSurface_Fill_00169EE2(m_shadowBuffer, g_colourWhite_002D6F40, 1.0f);
            sgShadowLightRecord* light = (sgShadowLightRecord*)(g_gamePointers->m_1B8 + 0x1E8) + g_sgShadowLight;
            Vec3 dir;
            dir.x = light->m_38.x - light->m_44.x;
            dir.y = light->m_38.y - light->m_44.y;
            dir.z = light->m_38.z - light->m_44.z;
            g_sgShadowLightRecord = light;
            dir.Normalize_00023E46();
            sgShader_SetSkinVector_00176834(&dir);
            break;
        }
        case 1:
            if (m_active)
                EndShadowTarget();
            g_sgShadowLight++;
            break;
        case 2:
            g_sgShadowMatrix++;
            break;
        case 3:
            EndShadowTarget();
            CombineLightTexture();
            break;
        case 4:
            BeginShadowTarget();
            ResetStates();
            break;
        }
    }
    device->SetColourWriteMask(0xF);
    Clear();
}

// std::_Uninit_fill_n (SU_DataSet.cpp's registration entries share it).
// PON_TEST: args=0x40000100,{0|1|3},ptr,ptr,int ret=void
PON_FUNC(0x001691BE) void sgSort_Uninit_fill_n(sgSortEntry* first, u32 count, const sgSortEntry& value, DkAllocator&,
                                               DkNonscalarPtrTag) {
    for (; 0 < count; --count, ++first)
        sgSort_Construct(first, value);
}

// std::_Median: the median of three, or of nine (Tukey's ninther) above 40 entries.
// PON_TEST: args=0x40000100,0x40000180,{0x40000150|0x40000248|0x40000420|0x40000108},int ret=void
PON_FUNC(0x001691E0) void sgSort_Median(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last, sgSortLess pred) {
    if (40 < last - first) {
        s32 step = (last - first + 1) / 8;
        sgSort_Med3(first, first + step, first + 2 * step, pred);
        sgSort_Med3(mid - step, mid, mid + step, pred);
        sgSort_Med3(last - 2 * step, last - step, last, pred);
        sgSort_Med3(first + step, mid, last - step, pred);
    } else
        sgSort_Med3(first, mid, last, pred);
}

// std::_Adjust_heap: moves the hole down to a leaf, then pushes the value up.
// PON_TEST: args=0x40000100,{0|1|3},{1|2|5|10},int,{0x3F000000|0x40000000|0x40A00000},int ret=void use=keys
PON_FUNC(0x00169276) void sgSort_Adjust_heap(sgSortEntry* first, s32 hole, s32 bottom, sgSortEntry value,
                                             sgSortLess pred) {
    s32 top = hole;
    s32 idx = 2 * hole + 2;
    for (; idx < bottom; idx = 2 * idx + 2) {
        if (pred(*(first + idx), *(first + (idx - 1))))
            --idx;
        *(first + hole) = *(first + idx);
        hole = idx;
    }
    if (idx == bottom) {
        *(first + hole) = *(first + (bottom - 1));
        hole = bottom - 1;
    }
    sgSort_Push_heap(first, hole, top, value, pred);
}

// std::_Rotate(first, mid, last, random_access_iterator_tag)
// PON_TEST: args=ptr,ptr,ptr,int ret=void
PON_FUNC(0x001692E4) void sgSort_Rotate_cat(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last,
                                            sgRandomAccessTag) {
    sgSort_Rotate(first, mid, last, (s32*)0, (sgSortEntry*)0);
}

// std::_Pop_heap(first, last, dest, value, pred, diff*)
// PON_TEST: args=0x40000100,{0x40000108|0x40000150},0x40200100,int,float,int,int ret=void
PON_FUNC(0x001692FD) void sgSort_Pop_heap(sgSortEntry* first, sgSortEntry* last, sgSortEntry* dest, sgSortEntry value,
                                          sgSortLess pred, s32*) {
    *dest = *first;
    sgSort_Adjust_heap(first, 0, last - first, value, pred);
}

// Slot 7 of sgRenderList_Sorted<float>: files the entry (sgRenderList::Add,
// stubbed) and records its position with the key the caller set.
// PON_TEST: conv=thiscall args={1|0x8001|0x12345},int,ptr ret=void poke=0x4F000128:{0|3|4|5}
// PON_TEST: poke=0x4F000124:{4|5} poke=0x4F000118:0x40000000 poke=0x0033EAA8:float
template <> PON_FUNC(0x0016932F) void sgRenderList_Sorted<float>::Add(u16 key, u32 value, void* object) {
    s32 n = m_sortCount;
    if (n < m_sortCapacity) {
        sgRenderList::Add(key, value, object);
        sgSortEntry* entry = &m_sorted.m_first[m_sortCount++];
        entry->index = n;
        entry->key = g_sgRenderSortKey;
    }
}

// The keys of a 12-entry array at 0x40100100 (the partition test): three
// values, so that runs of equal keys occur.
// PON_FIXTURE pkeys: poke=0x40100104:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x4010010C:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x40100114:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x4010011C:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x40100124:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x4010012C:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x40100134:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x4010013C:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x40100144:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x4010014C:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x40100154:{0x3F800000|0x40000000|0x40400000}
// PON_FIXTURE pkeys: poke=0x4010015C:{0x3F800000|0x40000000|0x40400000}

// std::_Unguarded_partition: the median (stubbed) becomes the pivot; the run
// of entries equal to it grows from the middle and the rest is partitioned
// around it; returns the run (through the hidden pointer). The swaps run for real.
// PON_TEST: args=ptr,0x40100100,{0x40100110|0x40100128|0x40100160},int ret=ptr seeds=256
// PON_TEST: use=pkeys execute=0x00168D0D
PON_FUNC(0x00169378) sgSortEntryRange sgSort_Unguarded_partition(sgSortEntry* first, sgSortEntry* last,
                                                                 sgSortLess pred) {
    sgSortEntry* mid = first + (last - first) / 2;
    sgSort_Median(first, mid, last - 1, pred);
    sgSortEntry* pfirst = mid;
    sgSortEntry* plast = pfirst + 1;
    while (first < pfirst && !pred(*(pfirst - 1), *pfirst) && !pred(*pfirst, *(pfirst - 1)))
        --pfirst;
    while (plast < last && !pred(*plast, *pfirst) && !pred(*pfirst, *plast))
        ++plast;
    sgSortEntry* gfirst = plast;
    sgSortEntry* glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (pred(*pfirst, *gfirst))
                ;
            else if (pred(*gfirst, *pfirst))
                break;
            else
                sgSort_iter_swap(plast++, gfirst);
        }
        for (; first < glast; --glast) {
            if (pred(*(glast - 1), *pfirst))
                ;
            else if (pred(*pfirst, *(glast - 1)))
                break;
            else
                sgSort_iter_swap(--pfirst, glast - 1);
        }
        if (glast == first && gfirst == last)
            return sgSortEntryRange(pfirst, plast);
        if (glast == first) {
            if (plast != gfirst)
                sgSort_iter_swap(pfirst, plast);
            ++plast;
            sgSort_iter_swap(pfirst++, gfirst++);
        } else if (gfirst == last) {
            if (--glast != --pfirst)
                sgSort_iter_swap(glast, pfirst);
            sgSort_iter_swap(pfirst, --plast);
        } else
            sgSort_iter_swap(gfirst++, --glast);
    }
}

// std::_Make_heap: adjusts every inner node, the last first.
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000118|0x40000150},int,int,int ret=void
PON_FUNC(0x001694D5) void sgSort_Make_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred, s32*,
                                           sgSortEntry*) {
    s32 bottom = last - first;
    for (s32 hole = bottom / 2; 0 < hole;) {
        --hole;
        sgSort_Adjust_heap(first, hole, bottom, *(first + hole), pred);
    }
}

// std::rotate
// PON_TEST: args={0x40000100|0x40000108},{0x40000108|0x40000110},{0x40000110|0x40000118} ret=void
PON_FUNC(0x00169518) void sgSort_rotate(sgSortEntry* first, sgSortEntry* mid, sgSortEntry* last) {
    if (first != mid && mid != last)
        sgSort_Rotate_cat(first, mid, last, sgRandomAccessTag());
}

// std::_Pop_heap_0(first, last, pred, T*)
// PON_TEST: args=0x40000100,0x40000150,int,int ret=void
PON_FUNC(0x0016953C) void sgSort_Pop_heap_0(sgSortEntry* first, sgSortEntry* last, sgSortLess pred, sgSortEntry*) {
    sgSort_Pop_heap(first, last - 1, last - 1, *(last - 1), pred, (s32*)0);
}

// Slot 7 of sgRenderList_DepthSorted: the key is the depth the caller set, or
// (by material) the material's sort group plus a fraction: the depth for
// group 20 (front to back within it: 1 - depth / 10^6), else the filing order
// (the counter, reset by Draw, / 10^5). The element is a real sgMesh (its
// GetMaterial stubbed).
// PON_TEST: conv=thiscall args={1|0x8001},0x40000000,ptr ret=void seeds=128 poke=0x40000000:0x002ADA00
// PON_TEST: stub=0x00162EFA:0x41000000 poke=0x41000008:0x42000000 poke=0x4F00012C:{0|1|0x100}
// PON_TEST: stub=0x000A8942:{0|1|0x14|0x13|0xFFFFFFFF|0x80000001} poke=0x0033EA48:{0x3F800000|0x447A0000|0x49742400}
// PON_TEST: poke=0x0033EA44:{0|5|100|-3}
PON_FUNC(0x0016955D) void sgRenderList_DepthSorted::Add(u16 key, u32 value, void* object) {
    sgListMaterial* material = (sgListMaterial*)((sgRenderElement*)value)->GetMaterial();
    f32 sortKey;
    if (m_byMaterial) {
        u32 group = material->m_material->GetSortKey_000A8942();
        f32 base = (f32)group;
        if (group == 0x14) {
            sortKey = 1.0f - g_sgRenderDepth * 1e-6f + base;
        } else {
            sortKey = (f32)g_sgRenderSortCounter * 1e-5f + base;
            g_sgRenderSortCounter++;
        }
    } else
        sortKey = g_sgRenderDepth;
    g_sgRenderSortKey = sortKey;
    sgRenderList_Sorted<float>::Add(key, value, object);
}

// vector::erase(first, last) (returns the iterator through the hidden pointer).
// PON_TEST: conv=thiscall args=ptr,{0x40000100|0x40000110},{0x40000110|0x40000130} ret=ptr
// PON_TEST: poke=0x4F000108:0x40000150 stub=0x00168E6B:{0x40000120|0x40000140}
PON_FUNC(0x001695F8) sgSortEntry** sgSortEntryVector::erase(sgSortEntry** ret, sgSortEntry* first, sgSortEntry* last) {
    if (first != last)
        m_last = sgSort_copy(last, m_last, first);
    *ret = first;
    return ret;
}

// std::make_heap
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000110|0x40000150},int ret=void
PON_FUNC(0x00169624) void sgSort_make_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred) {
    if (1 < last - first)
        sgSort_Make_heap(first, last, pred, (s32*)0, (sgSortEntry*)0);
}

// std::_Insertion_sort: each entry is rotated into place (the rotations run for real).
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000128|0x40000150},int ret=void use=keys
// PON_TEST: execute=0x00169518,0x001692E4,0x00168F34
PON_FUNC(0x0016964C) void sgSort_Insertion_sort(sgSortEntry* first, sgSortEntry* last, sgSortLess pred) {
    if (first != last)
        for (sgSortEntry* next = first; ++next != last;) {
            if (pred(*next, *first))
                sgSort_rotate(first, next, next + 1);
            else {
                sgSortEntry* next1 = next;
                for (sgSortEntry* next0 = next1; pred(*next, *--next0);)
                    next1 = next0;
                if (next1 != next)
                    sgSort_rotate(next1, next, next + 1);
            }
        }
}

// std::pop_heap
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000110|0x40000150},int ret=void
PON_FUNC(0x001696A4) void sgSort_pop_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred) {
    if (1 < last - first)
        sgSort_Pop_heap_0(first, last, pred, (sgSortEntry*)0);
}

// std::sort_heap
// PON_TEST: args=0x40000100,{0x40000100|0x40000108|0x40000110|0x40000150},int ret=void
PON_FUNC(0x001696CA) void sgSort_sort_heap(sgSortEntry* first, sgSortEntry* last, sgSortLess pred) {
    for (; 1 < last - first; --last)
        sgSort_pop_heap(first, last, pred);
}

// vector<T>::_Xlen(): throws length_error("vector<T> too long"); _CxxThrowException
// never returns (config/noreturn.tsv).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001696F5) void sgSortEntryVector::_Xlen() const {
    sgListThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

// std::_Sort: quicksort while the budget lasts (it shrinks to 3/4 per
// partition), the smaller half recursively; heap sort when it runs out, an
// insertion sort for 32 entries or fewer. The partition (stubbed) returns its
// run through the hidden pointer (filled by out=).
// PON_TEST: args=0x40000100,{0x40000108|0x40000200|0x40000210|0x40000400},{0|1|5|60},int ret=void
// PON_TEST: out=0x00169378:0@0:{0x40000100|0x40000110|0x40000180} out=0x00169378:0@4:{0x40000110|0x40000180|0x40000400}
PON_FUNC(0x00169735) void sgSort_Sort(sgSortEntry* first, sgSortEntry* last, s32 ideal, sgSortLess pred) {
    s32 count;
    for (; 32 < (count = last - first) && 0 < ideal;) {
        sgSortEntryRange mid = sgSort_Unguarded_partition(first, last, pred);
        ideal /= 2, ideal += ideal / 2;
        if (mid.first - first < last - mid.second) {
            sgSort_Sort(first, mid.first, ideal, pred);
            first = mid.second;
        } else {
            sgSort_Sort(mid.second, last, ideal, pred);
            last = mid.first;
        }
    }
    if (32 < count) {
        sgSort_make_heap(first, last, pred);
        sgSort_sort_heap(first, last, pred);
    } else if (1 < count)
        sgSort_Insertion_sort(first, last, pred);
}

// sgRenderList_Sorted<float>'s destructor (an empty body in the original:
// no vftable store of its own): the vector is emptied (_Tidy, folded), then
// sgRenderList's destructor (a jump). A free function, because clang stores the
// class's own vftable before destroying a member with a destructor; the
// destructor symbol is mapped to this address (config/symbols.d/SG_RenderList.tsv)
// for the deleting destructor and sgRenderList_DepthSorted's.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001697F1) void __thiscall sgRenderList_Sorted_Destruct(sgRenderList_Sorted<float>* self) {
    self->m_sorted.~sgSortEntryVector();
    self->sgRenderList::~sgRenderList();
}

// 0x00169804: the deleting destructor (compiler-generated).

// vector::_Insert_n(where, count, value). Its catch block (0x0016992B: frees
// the new array, rethrows) is EH code, not a function (config/not_functions.d,
// function_overrides.d). size() and capacity() are stubbed with values per call
// (a capacity of 0x16000000 overflows the growth by half to 0); the copies are
// SU_DataSet.cpp's (stubbed).
// PON_FIXTURE in: conv=thiscall ret=void seeds=512 stub=0x00046D72:0x4C000000
// PON_FIXTURE in: stub=0x00168CAE:{0|1|3|0x0B000000} stub=0x00168CC1:{0|2|8|0x16000000}
// PON_FIXTURE in: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000010|0x4D000030}
// PON_FIXTURE in: poke=0x4F00010C:{0x4D000020|0x4D000040|0x4D000100} deref=0x00115FFC:2:8 deref=0x00114D5A:2:8
// PON_TEST: use=in args={0x4D000000|0x4D000010},{0|1|2|3|0x0FFFFFFF|0xFFFFFFF0},ptr
PON_FUNC(0x00169820) void sgSortEntryVector::_Insert_n(sgSortEntry* where, u32 count, const sgSortEntry& value) {
    sgSortEntry tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        sgSortEntry* newVec = (sgSortEntry*)::operator new(cap * sizeof(sgSortEntry));
        // try: (catch block 0x0016992B frees newVec and rethrows)
        sgSortEntry* ptr = sgSort_Uninitialized_copy_00115E11(m_first, where, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        sgSort_Uninitialized_copy_00115E11(where, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where) < count) {
        sgSort_Uninitialized_copy_00115E11(where, m_last, where + count, m_alval);
        _Ufill(m_last, count - (m_last - where), tmp);
        m_last += count;
        sgSort_fill_00114D5A(where, m_last - count, tmp);
    } else {
        sgSortEntry* oldEnd = m_last;
        m_last = sgSort_Uninitialized_copy_00115E11(oldEnd - count, oldEnd, oldEnd, m_alval);
        sgSort_copy_backward(where, oldEnd - count, oldEnd);
        sgSort_fill_00114D5A(where, where + count, tmp);
    }
}

// std::sort: _Sort with a budget of the entry count.
// Harness limitation: Ghidra gives _Sort (0x00169735) an ECX argument (its
// prologue reserves locals with `push ecx`), so the harness compares ECX at the
// call; the original passes its caller's ECX through, the reconstruction holds
// `last` there. The stack arguments match.
// PON_TEST: args=0x40000100,{0x40000108|0x40000110|0x40000200|0x40000210|0x40000308|0x400004C0},int ret=void
PON_FUNC(0x001699E5) void sgSort_sort(sgSortEntry* first, sgSortEntry* last, sgSortLess pred) {
    sgSort_Sort(first, last, last - first, pred);
}

// Slot 3 of sgRenderList_Sorted<float>: sorts the filed positions by key and
// draws them in that order; the filing counter of the depth-sorted lists is
// reset. The less-than object is a byte MSVC zeroes in an otherwise
// uninitialised argument word (argmask).
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F000128:{0|1|3|5} poke=0x4F000124:{3|5}
// PON_TEST: poke=0x4F000118:0x40000000 stub=0x0016880E:{0x41000000|0} argmask=0x001699E5:2:0xFF
template <> PON_FUNC(0x00169A05) void sgRenderList_Sorted<float>::Draw(sgDisplay* display) {
    if (m_sortCount <= 0)
        return;
    g_sgRenderMatrixKey = -1;
    g_sgRenderMaterial = NULL;
    s32 n = m_sortCount < m_sortCapacity ? m_sortCount : m_sortCapacity;
    sgSortLess pred;
    pred.m_00 = 0;
    sgSort_sort(m_sorted.m_first, m_sorted.m_first + n, pred);
    s32 count = m_sortCount;
    for (s32 i = 0; i < count; i++) {
        sgRenderEntry* entry = GetEntry((s16)m_sorted.m_first[i].index);
        if (entry)
            DrawEntry(entry, display);
    }
    g_sgRenderSortCounter = 0;
}

// vector::resize(count, value): grows with copies of the value or erases the tail.
// PON_TEST: conv=thiscall args={0|1|3|8},int,float ret=void stub=0x00168CAE:{0|3|5}
// PON_TEST: poke=0x4F000104:0x40000000 poke=0x4F000108:0x40000018 deref=0x00169820:2:8
PON_FUNC(0x00169A81) void sgSortEntryVector::resize(u32 count, sgSortEntry value) {
    if (size() < count) {
        sgSortEntry* end = m_last;
        _Insert_n(end, count - size(), value);
    } else if (count < size()) {
        sgSortEntry* ret;
        erase(&ret, m_first + count, m_last);
    }
}

// vector::resize(count): with zeroed entries.
// PON_TEST: conv=thiscall args={0|1|5} ret=void
PON_FUNC(0x00169AD6) void sgSortEntryVector::resize(u32 count) {
    sgSortEntry value = sgSortEntry();
    resize(count, value);
}

// One sort entry per index slot.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=ptr
template <> PON_FUNC(0x00169AF6) sgRenderList_Sorted<float>::sgRenderList_Sorted(s32 capacity)
    : sgRenderList(capacity), m_sortCapacity(capacity), m_sortCount(0) {
    m_sorted.resize(capacity);
}

// PON_TEST: conv=thiscall args={1|0x100},{0|1|0x101} ret=ptr
PON_FUNC(0x00169B4A) sgRenderList_DepthSorted::sgRenderList_DepthSorted(s32 capacity, u8 byMaterial)
    : sgRenderList_Sorted<float>(capacity), m_byMaterial(byMaterial) {}

// 0x00169B69: the deleting destructor (compiler-generated).

// Only sgRenderList_Sorted<float>'s destructor (a jump).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00169B85) sgRenderList_DepthSorted::~sgRenderList_DepthSorted() {}
