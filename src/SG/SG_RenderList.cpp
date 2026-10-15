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
    s32 GetSortKey_000A8942();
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
// PON_FIXTURE de: out=0x001794C8:ecx@4:{0|1}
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

// The end of a light (command 3): with a shadow texture for the light, the
// light's texture is drawn over the temporary surface, then the shadow buffer
// blended over it (blend 3); without one only the blend mode is set (3). The
// viewport is restored either way.
// The device is the real one (its draw and state slots stubbed); the surfaces
// are real sgRenderSurface_Xbox objects; the two quad corner pairs are compared.
// PON_FIXTURE eb: conv=thiscall ret=void poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_FIXTURE eb: poke=0x0033EA54:{0|1|3} poke=0x4F000120:{0|0x46000000} poke=0x4F000124:{0x46100000|0}
// PON_FIXTURE eb: poke=0x4F00012C:{0|0x46200000} poke=0x4F000114:0x47000000 poke=0x4F000118:0x47100000
// PON_FIXTURE eb: poke=0x47000000:0x002ADF0C poke=0x47100000:0x002ADF0C poke=0x003126A8:0x48000000
// PON_FIXTURE eb: deref=0x001606F6:0:8 deref=0x001606F6:1:8
// PON_TEST: use=eb
PON_FUNC(0x00168A0A) void sgRenderList_ProjectedShadow::EndLightBlur() {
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

// Commands (entries without an element), through slot 7 (the real sgRenderList::Add, stubbed).
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168BB7) void sgRenderList_ProjectedShadow::Begin() {
    Add(0, 0, (void*)0);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168BC2) void sgRenderList_ProjectedShadow::End() {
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
PON_FUNC(0x00168C01) void sgRenderList_ProjectedShadow::Command3() {
    Add(0, 0, (void*)3);
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x002ADE30
PON_FUNC(0x00168C0D) void sgRenderList_ProjectedShadow::Command4() {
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
