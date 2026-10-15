// SG_RenderElement.h - sgRenderElement, the base of drawable SG objects
// (sgMesh in SG_MeshDatabase.cpp, sgParticleElement), and the reference-count
// helpers of suSharedObject used with it.
//
// Class names and the hierarchy are RTTI (sgRenderElement : suNonCopyable,
// vftable 0x002ADDD4); method names are descriptive hypotheses. Its
// constructors and destructor are in SG_RenderElement.cpp (0x00168734-0x001687AF);
// its two inline virtual accessors were emitted with sgMesh's vftable
// (0x00162EFA, 0x00162EFE, SG_MeshDatabase.cpp).
#pragma once
#include <pon/pon.h>

#include "SG/SG_Material.h"            // suSharedObject
#include "SG/Shaders/SG_Shader.h"      // suNonCopyable

// suSharedObject's reference counting: the increment is inline everywhere;
// the release is an out-of-line inline function (MG_Display.cpp, 0x001578F5:
// decrements, deletes through slot 0 at 0, returns the count or 0).
inline void suSharedObject_AddRef(suSharedObject* object) {
    object->m_04++;
}
s32 __thiscall suSharedObject_Release(suSharedObject* object);   // 0x001578F5

class sgRenderElement : public suNonCopyable {
public:
    sgRenderElement();                                   // 0x00168734
    sgRenderElement(suSharedObject* material);           // 0x00168741: takes a reference
    virtual ~sgRenderElement();                          // 0: 0x0016875A (deleting 0x00168794)
    // Slot 1 is pure (_purecall): draws the element (sgMesh 0x001634DC,
    // sgParticleElement 0x0016664B). Declared non-pure: clang makes the deleting
    // destructor of an abstract class a trap.
    virtual void Draw();                                 // 1
    virtual suSharedObject* GetMaterial();               // 2: 0x00162EFA (+4)
    virtual void SetMaterial(suSharedObject* material);  // 3: 0x00162EFE (no reference taken)

    suSharedObject* m_material;   // 0x04: an sgMaterial (SG_Material.cpp)
};
PON_SIZE(sgRenderElement, 0x08);
