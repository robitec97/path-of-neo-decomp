// SG_RenderElement.cpp - sgRenderElement's constructors and destructor,
// 0x00168734-0x001687AF.
//
// File name: a hypothesis (no __FILE__; the class is sgRenderElement and the SG
// files link in ASCII order: after the particle element code, before
// SG_RenderList.cpp, whose first function 0x001687B0 uses that file's .bss).
// .rdata: the sgRenderElement vftable 0x002ADDD4 (between the particle
// messages and sgRenderList's vftable). See docs/findings/SG_RenderElement.md.
#include "unknown/SG_RenderElement.h"

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

PON_REF(0x001578F5, &suSharedObject_Release);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00168734) sgRenderElement::sgRenderElement() : m_material(NULL) {}

// Takes a reference on the material (when there is one).
// PON_TEST: conv=thiscall args={0|0x40000100} ret=ptr poke=0x40000104:{0|1|7}
PON_FUNC(0x00168741) sgRenderElement::sgRenderElement(suSharedObject* material) : m_material(material) {
    if (material)
        suSharedObject_AddRef(material);
}

// Releases the material; suNonCopyable's inline destructor stores its vftable last.
// The material is a real sgIndexBuffer_Xbox (Release stubbed).
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x40000100} poke=0x40000100:0x002AD9EC
PON_FUNC(0x0016875A) sgRenderElement::~sgRenderElement() {
    if (m_material)
        suSharedObject_Release(m_material);
}

// 0x00168794: sgRenderElement's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_RenderElement.tsv).
