// SG_SXBackgroundObject.h - Z:\M3\Code\SG\SG_SXBackgroundObject.cpp (0x0016D3EB-0x0016E2D9):
// the scene graph objects of the level background.
//
// Class names from RTTI: sgObjectHeader (vftable 0x002AE2EC, the scene graph part
// of a placed object: its vertex colour buffer and light set) and sgBackgroundObject
// (vftable 0x002AE31C, a master object: its render elements (sgMesh) and lods).
// Both have only the deleting destructor in their vftable. Member names are
// serialiser labels where there is one ("SectionAndObjectID", "Lod Count",
// "MasterID"), otherwise descriptive (hypotheses).
#pragma once
#include <pon/pon.h>

#include "SU/SU_DataSet.h"   // DkAllocator

class sfSerialiser;
class suSharedObject;
class sgRenderElement;
class SX3MaterialLibrary;

// The light set of a placed object (0x90 bytes, cleared by sgObjectHeader's
// constructor after its two hkVector4[3] arrays are constructed).
struct SGLightSet {
    f32 m_pos[3][4];             // 0x00: light positions in object space (w = 1)
    f32 m_colour[3][4];          // 0x30
    f32 m_ambient[4];            // 0x60
    u8 m_70[0x90 - 0x70];
};
PON_SIZE(SGLightSet, 0x90);
SGLightSet* __thiscall SGLightSet_Construct(SGLightSet* set);   // 0x0016D406

class sgObjectHeader {
public:
    sgObjectHeader();                                    // 0x0016D4D2
    // Inline (the deleting destructor 0x0016D503 holds it).
    virtual ~sgObjectHeader();
    void SetVertices(suSharedObject* vertices);          // 0x0016D42D: takes a reference
    void Serialise(sfSerialiser* s);                     // 0x0016D52C

    suSharedObject* m_vertices;  // 0x04: the colour vertex buffer (sgVertexBuffer)
    s32 m_sectionAndObjectID;    // 0x08 "SectionAndObjectID"
    SGLightSet m_lights;         // 0x0C
};
PON_SIZE(sgObjectHeader, 0x9C);
PON_OFFSET(sgObjectHeader, m_lights, 0x0C);

// std::vector<sgRenderElement*> of a background object (VC7.1 layout).
struct sgElementIter {
    sgRenderElement** m_ptr;
};
struct sgElementVector {
    DkAllocator m_alval;
    sgRenderElement** m_first;   // 0x04
    sgRenderElement** m_last;    // 0x08
    sgRenderElement** m_end;     // 0x0C
    sgElementVector() : m_first(0), m_last(0), m_end(0) {}
    ~sgElementVector() { _Tidy(); }
    static u32 max_size() { return 0x3FFFFFFF; }
    u32 size() const;                                                        // 0x0015E4FC (shared)
    u32 capacity() const;                                                    // 0x00171A00 (shared)
    sgRenderElement** _Ufill(sgRenderElement** ptr, u32 count, sgRenderElement* const& value);   // 0x00115E2E (shared)
    void _Tidy();                                                            // 0x0011608C (shared)
    void _Xlen() const;                                                      // 0x0016D758
    void _Insert_n(sgElementIter where, u32 count, sgRenderElement* const& value);   // 0x0016D798
    sgElementIter* insert(sgElementIter* ret, sgElementIter where, sgRenderElement* const& value);   // 0x0016D912
    void push_back(sgRenderElement* const& value);                           // 0x0016D9C5
};
PON_SIZE(sgElementVector, 0x10);

class sgBackgroundObject {
public:
    sgBackgroundObject(s32 lodCount);                    // 0x0016D94F
    virtual ~sgBackgroundObject();                       // 0x0016D725 (deleting 0x0016D73C)
    s32 GetLodCount();                                   // 0x0016D3EB
    void FreeLods();                                     // 0x0016D3EF
    void Serialise(sfSerialiser* s);                     // 0x0016DAE6
    // Files the elements of a placed object (mode 0x12 / transparent / its material).
    void Draw(void* object, f32 depth, s32 mode);        // 0x0016D63C

    sgElementVector m_elements;  // 0x04: sgMesh elements
    sgBackgroundObject** m_lods; // 0x14
    s32 m_lodCount;              // 0x18 "Lod Count"
    s32 m_masterID;              // 0x1C "MasterID"
};
PON_SIZE(sgBackgroundObject, 0x20);
PON_OFFSET(sgBackgroundObject, m_lods, 0x14);
