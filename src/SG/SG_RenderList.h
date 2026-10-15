// SG_RenderList.h - the display's render lists (Z:\M3\Code\SG\SG_RenderList.cpp,
// 0x001687B0-0x00169B89).
//
// Class names and the hierarchy are RTTI: sgRenderList (suNonCopyable, vftable
// 0x002ADDE8), sgRenderList_ProjectedShadow (0x002ADE30), sgRenderList_Sorted<float>
// (0x002ADE58) and sgRenderList_DepthSorted (0x002ADE80); sgRenderList_Character
// and sgRenderList_Background (MG_Display.cpp's classes) have their draw slot
// here. Method, field and global names are descriptive hypotheses.
//
// A list keeps 16-bit indices of the display's render entries (sgDisplay::AddEntry):
// {element, matrix index, data}. Drawing an entry sets its matrix (when it
// changed), then runs every pass of the element's material: the material's
// slot 1 sets the device up (and may draw itself, setting m_handled), else the
// element's slot 1 draws.
//
// Do not include this header together with SG/MG_Display.h (an older partial
// view of the same classes).
#pragma once
#include <pon/pon.h>

#include "SG/SG_Display.h"
#include "unknown/SG_RenderElement.h"
#include "SU/SU_DataSet.h"   // DkAllocator, DkNonscalarPtrTag

class sgRenderSurface;   // SG_RenderSurface.cpp

// A material as the lists drive it (sgMaterial_SX3LayerMaterial's slots, SG_Material.cpp).
struct sgListSX3Material;   // SX3Material (SX3Material.cpp)
class sgListMaterial {
public:
    virtual void vf00();
    virtual void Apply(void* object, int pass);      // 1
    virtual void AddToRenderLists(u32 key, u32 value, void* object);   // 2
    virtual int CountPasses();                       // 3 (CountOpaqueLayers)

    s32 m_refCount;                  // 0x04 (suSharedObject)
    sgListSX3Material* m_material;   // 0x08: its SX3 material (the sort key)
};

class sgRenderList : public suNonCopyable {
public:
    sgRenderList(s32 capacity);                      // 0x001687C0
    virtual ~sgRenderList();                         // 0: 0x00168D2E (deleting 0x00168FE2)
    // Slots 1, 2 and 4 are the folded empty function 0x00023ECD; slots 5 and 6
    // the folded getters 0x00117B81 (+0x0C) and 0x00162F17 (+0x08).
    virtual void vf01();
    virtual void vf02();
    virtual void Draw(sgDisplay* display);           // 3: 0x00168D49
    virtual void vf04();
    virtual s32 GetCount();                          // 5
    virtual s32 GetCapacity();                       // 6
    virtual void Add(u16 key, u32 value, void* object);   // 7: 0x00168829
    virtual void Reset();                            // 8: 0x0016886F

    sgRenderEntry* GetEntry(s16 index);              // 0x0016880E
    void DrawEntry(sgRenderEntry* entry, sgDisplay* display);   // 0x00168874
    void DrawEntries();                              // 0x00168911

    // The element being drawn and the last material.
    static sgRenderElement* GetCurrentElement();     // 0x001687B0
    static void SetCurrentElement(sgRenderElement* element);   // 0x001687B6

    u8 m_handled;          // 0x04: set by a material that drew the element itself
    u8 m_05[3];
    s32 m_capacity;        // 0x08
    s32 m_count;           // 0x0C
    s16* m_entries;        // 0x10: display entry indices
};
PON_SIZE(sgRenderList, 0x14);
PON_OFFSET(sgRenderList, m_entries, 0x10);

class sgRenderList_Character : public sgRenderList {
public:
    virtual void Draw(sgDisplay* display);           // 3: 0x0016895F
};

class sgRenderList_Background : public sgRenderList {
public:
    virtual void Draw(sgDisplay* display);           // 3: 0x00168985
};

// The projected shadow list (one instance, 0x0033EA60): commands filed by
// mgBuildShadowRenderList (ShadowRenderList.cpp) as entries without an element
// (value 0): 0 begin a light (clear the shadow buffer, the light direction),
// 1 end it (next light), 2 next projection matrix, 3 casters done (leave the
// shadow buffer, combine it with the light's texture), 4 casters follow (draw
// into the shadow buffer); the shadow and temporary surfaces; per light a
// texture (or 0) and a float.
class sgRenderList_ProjectedShadow : public sgRenderList {
public:
    sgRenderList_ProjectedShadow(s32 capacity);      // 0x00168D60
    virtual ~sgRenderList_ProjectedShadow();         // 0: 0x00168DCB (deleting 0x00168FFE)
    virtual void Draw(sgDisplay* display);           // 3: 0x0016901A

    static sgRenderList_ProjectedShadow* GetInstance();   // 0x001689CE
    void SetLightValue(s32 light, s32 value);        // 0x001689D4
    void SetLightFloat(s32 light, f32 value);        // 0x001689E3
    void SetShadowBuffer(sgRenderSurface* surface);  // 0x001689F6
    void SetTempBuffer(sgRenderSurface* surface);    // 0x00168A00
    void CombineLightTexture();                      // 0x00168A0A
    void ResetStates();                              // 0x00168B93 (`this` unused)
    void BeginLight();                               // 0x00168BB7: Add(0, 0, 0)
    void EndLight();                                 // 0x00168BC2: Add(0, 0, 1)
    void PushMatrix(const Mat4* m);                  // 0x00168BCE: Add(0, 0, 2)
    void BeginReceivers();                           // 0x00168C01: Add(0, 0, 3)
    void BeginCasters();                             // 0x00168C0D: Add(0, 0, 4)
    void Clear();                                    // 0x00168C19
    void EndShadowTarget();                          // 0x00168C3C
    static void* GetLightRecord();                   // 0x00168C68
    Mat4* GetMatrix();                               // 0x00168C6E
    s32 GetLightValue();                             // 0x00168C7E
    sgRenderSurface* GetSurface();                   // 0x00168C88
    u8 IsIdle();                                     // 0x00168C9C
    x87 GetLightFloat();                             // 0x00168DDD (fld)
    void BeginShadowTarget();                        // 0x00168DE7

    sgRenderSurface* m_shadowBuffer;   // 0x14
    sgRenderSurface* m_tempBuffer;     // 0x18
    u8 m_active;                       // 0x1C: rendering into the shadow buffer
    u8 m_1D[3];
    s32 m_lightValues[16];             // 0x20
    f32 m_lightFloats[16];             // 0x60
    Mat4 m_matrices[0x202];            // 0xA0
    s32 m_matrixCount;                 // 0x8120
};
PON_SIZE(sgRenderList_ProjectedShadow, 0x8124);
PON_OFFSET(sgRenderList_ProjectedShadow, m_lightValues, 0x20);
PON_OFFSET(sgRenderList_ProjectedShadow, m_matrices, 0xA0);
PON_OFFSET(sgRenderList_ProjectedShadow, m_matrixCount, 0x8120);

// ---- the sorted lists ---------------------------------------------------------------------------
// An entry of a sorted list: the list position and the sort key.
struct sgSortEntry {
    s32 index;
    f32 key;
};
PON_SIZE(sgSortEntry, 8);
// The sort order: std::less on the keys (an empty function object passed by
// value). Declared with a 4-byte member so that clang copies the argument
// word like MSVC does (MSVC pushes the whole word, of which only the first
// byte is ever initialised); it is never read.
struct sgSortLess {
    u32 m_00;
    bool operator()(const sgSortEntry& a, const sgSortEntry& b) const { return a.key < b.key; }
};
// The two ends of the middle run (std::pair, returned through a hidden pointer:
// the user-provided constructor keeps clang from returning it in EDX:EAX).
struct sgSortEntryRange {
    sgSortEntry* first;
    sgSortEntry* second;
    sgSortEntryRange(sgSortEntry* a, sgSortEntry* b) : first(a), second(b) {}
};
// std::random_access_iterator_tag (empty, passed by value, never read).
struct sgRandomAccessTag {};

// std::vector<sgSortEntry> (Dinkumware VC7.1 layout). Its size, capacity and
// algorithms are the instances SU_DataSet.cpp's vector of 8-byte entries shares
// (identical code folded); those emitted here are defined in SG_RenderList.cpp.
struct sgSortEntryVector {
    DkAllocator m_alval;
    sgSortEntry* m_first;    // 0x04
    sgSortEntry* m_last;     // 0x08
    sgSortEntry* m_end;      // 0x0C
    sgSortEntryVector() : m_first(0), m_last(0), m_end(0) {}
    ~sgSortEntryVector() { _Tidy(); }
    static u32 max_size() { return 0x1FFFFFFF; }
    u32 size() const;                                                          // 0x00168CAE
    u32 capacity() const;                                                      // 0x00168CC1
    sgSortEntry** erase(sgSortEntry** ret, sgSortEntry* first, sgSortEntry* last);   // 0x001695F8
    void _Xlen() const;                                                        // 0x001696F5
    void _Insert_n(sgSortEntry* where, u32 count, const sgSortEntry& value);   // 0x00169820
    void resize(u32 count, sgSortEntry value);                                 // 0x00169A81
    void resize(u32 count);                                                    // 0x00169AD6
    sgSortEntry* _Ufill(sgSortEntry* ptr, u32 count, const sgSortEntry& value);   // 0x00115FFC (SU_DataSet.cpp)
    void _Tidy();                                                              // 0x0011608C (folded)
};
PON_SIZE(sgSortEntryVector, 0x10);

template <class T>
class sgRenderList_Sorted : public sgRenderList {
public:
    sgRenderList_Sorted(s32 capacity);               // 0x00169AF6
    // 0: 0x001697F1 (deleting 0x00169804); defined as the free function
    // sgRenderList_Sorted_Destruct (config/symbols.d/SG_RenderList.tsv).
    virtual ~sgRenderList_Sorted();
    virtual void Draw(sgDisplay* display);           // 3: 0x00169A05: sorted by key
    virtual void Add(u16 key, u32 value, void* object);   // 7: 0x0016932F: key g_sgRenderSortKey
    virtual void Reset();                            // 8: 0x00168CA5

    sgSortEntryVector m_sorted;   // 0x14
    s32 m_sortCapacity;           // 0x24
    s32 m_sortCount;              // 0x28
};
PON_SIZE(sgRenderList_Sorted<float>, 0x2C);
void __thiscall sgRenderList_Sorted_Destruct(sgRenderList_Sorted<float>* self);   // 0x001697F1

class sgRenderList_DepthSorted : public sgRenderList_Sorted<float> {
public:
    sgRenderList_DepthSorted(s32 capacity, u8 byMaterial);   // 0x00169B4A
    virtual ~sgRenderList_DepthSorted();             // 0: 0x00169B85 (deleting 0x00169B69)
    virtual void Add(u16 key, u32 value, void* object);   // 7: 0x0016955D

    u8 m_byMaterial;       // 0x2C: key from the material's sort key (else the depth)
    u8 m_2D[3];
};
PON_SIZE(sgRenderList_DepthSorted, 0x30);

// ---- the list globals (.bss 0x0033EA3C-0x0033EAAB, .data 0x002E179C) ------------------------------
extern sgRenderElement* g_sgRenderElement;     // 0x0033EA3C: the element being drawn
extern sgListMaterial* g_sgRenderMaterial;     // 0x0033EA40: the last material drawn with
extern s32 g_sgRenderSortCounter;              // 0x0033EA44: per-frame order of sort keys
extern f32 g_sgRenderDepth;                    // 0x0033EA48: the sort depth set by the callers
extern u8 g_sgRenderWireframe;                 // 0x0033EA50: background lists in wireframe
extern s32 g_sgShadowLight;                    // 0x0033EA54: the light being drawn
extern s32 g_sgShadowMatrix;                   // 0x0033EA58: its matrix
extern void* g_sgShadowLightRecord;            // 0x0033EA5C: its record (gamepointers +0x1B8)
extern sgRenderList_ProjectedShadow* g_sgProjectedShadowList;   // 0x0033EA60
extern f32 g_sgRenderSortKey;                  // 0x0033EAA8: the key of the next sorted entry
extern s16 g_sgRenderMatrixKey;                // 0x002E179C: matrix set on the device (-1: none)
