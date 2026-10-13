// SU_DataSet.cpp - the data set registry (Z:\M3\Code\SU\SU_DataSet.cpp).
//
// The whole translation unit, 0x00114857-0x00117226, in link order:
//   - the map's key order and suDataSet / suDataSetRecord basics;
//   - the 70 creators of SU_DataSet_Registration.h (0x001148B5-0x00115C76),
//     interleaved with two shader constructors and a few library instances
//     that MSVC placed among them, and the 70 static registrations;
//   - the VC7.1 Dinkumware library instances the file uses (std::string,
//     std::vector, std::map, the logic_error family; 0x00114CD1-0x00116B3D),
//     some of them shared with other files through identical-code folding;
//   - the registration and manager code (0x00116CA4-0x001171ED).
// It is preceded by the vector math code (src/unknown/VectorMath.cpp, ends at
// 0x00114856) and followed by RimTrace (0x00117227).
// See SU_DataSet.h for the data layout, SU_DataSet_Registration.h for the
// registered types and DkString.h / DkStdexcept.h for the library mirrors.
#include "SU_DataSet.h"

#include <pon/crt.h>

#include "SU/DkStdexcept.h"
#include "SU/SUString.h"
#include "SU/SU_DataSet_Registration.h"
#include "unknown/RimTrace.h"

#define SU_DATASET_FILE "Z:\\M3\\Code\\SU\\SU_DataSet.cpp"   // __FILE__ of the original

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)
// The library's allocator uses the untracked operator new(size) (0x00046D72, SXAlloc.cpp).

// Placement new (constructs in given storage; no allocation).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

extern "C" void* memmove(void* dst, const void* src, unsigned int size);   // 0x001FBD60 (CRT)

PON_REF(0x0001B3D9, &DkString::_Eos);
PON_REF(0x0001B51B, &DkString::_Tidy);
PON_REF(0x001F9154, &DkString::_Xlen);
PON_REF(0x001F9114, &DkString::_Xran);
PON_REF(0x00168CAE, &DataSetRegVector::size);
PON_REF(0x00168CC1, &DataSetRegVector::capacity);
PON_REF(0x0011608C, &DataSetRegVector::_Tidy);
PON_REF(0x001691BE, static_cast<void (*)(DataSetRegEntry*, u32, const DataSetRegEntry&, DkAllocator&,
                                         DkNonscalarPtrTag)>(&Dk_Uninit_fill_n));
PON_REF(0x00168E85, static_cast<DataSetRegEntry* (*)(DataSetRegEntry*, DataSetRegEntry*, DataSetRegEntry*)>(
                        &Dk_copy_backward));
PON_REF(0x00168CF6, static_cast<void (*)(DataSetRegEntry*, const DataSetRegEntry&)>(&Dk_Construct));
PON_REF(0x0015E4FC, &DataSetRecordVector::size);
PON_REF(0x00171A00, &DataSetRecordVector::capacity);
PON_REF(0x0016D56B, static_cast<suDataSetRecord** (*)(suDataSetRecord**, suDataSetRecord**, suDataSetRecord**,
                                                      DkAllocator&)>(&Dk_Uninitialized_copy));
PON_REF(0x00150D11, &Dk_fill_n);
PON_REF(0x00171B63, static_cast<suDataSetRecord** (*)(suDataSetRecord**, suDataSetRecord**, suDataSetRecord**)>(
                        &Dk_copy_backward));
PON_REF(0x00171C19, &DataSetMapNode::DestroyValue);
PON_REF(0x00171A13, &DataSetMapIter::_Inc);
PON_REF(0x00171BF4, &DataSetMap::_Init);
PON_REF(0x00171ADD, &DataSetMap::_Lrotate);
PON_REF(0x00171B1F, &DataSetMap::_Rrotate);
PON_REF(0x00171AA4, &DataSetMap::_Lbound);
PON_REF(0x00171BA7, &DataSetMap::find);
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);
PON_REF(0x002C62E0, &g_throwInfo_out_of_range);
// Constructors and destructors (exception, the SG shader constructors) and the
// second name of 0x001161C8 (DataSetRecordVector::_Xlen; one PON_REF per
// address) are mapped by mangled name in config/symbols.d/SU_DataSet.tsv.

// MSVC 7.1 does not assume that `this` is non-null, so it keeps the null check
// of a new-expression whose result is then used to call a method. Clang would
// delete that check; a compiler barrier (forcing a reload) prevents it.
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// `throw E(message)` as MSVC emits it: the message string and the exception
// object are built in the thrower's frame and passed to _CxxThrowException
// with E's throw information. The objects are not destroyed (the throw leaves
// the frame). _CxxThrowException never returns, but it is not declared
// noreturn: MSVC emits no trap after the call when code follows it, and the
// harness stubs it and runs on.
template <class E>
__forceinline void DkThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// ---- data ----------------------------------------------------------------------------
PON_DATA(0x0030D428) DataSetRegVector* suDataSetRegistration::s_entries;
PON_DATA(0x0030D42C) suDataSetManager* suDataSetManager::s_instance;
PON_DATA(0x0030D430) suDataSetRecord* suDataSetManager::s_current;
PON_DATA(0x0030D434) s32 suDataSetRegistration::s_count;
PON_DATA(0x0030D450) DataSetMap suDataSetManager::s_dataSets;
PON_DATA(0x0030D55C) DataSetRecordVector suDataSetManager::s_records;
// The 70 registrations (0x0030D438-0x0030D558) follow the creators below.

// ---- test fixtures ----------------------------------------------------------------------
// "nodes": a three-node map at 0x4E000000 (head) with keys alpha (0x4E000100),
// beta (root, 0x4E000200) and gamma (0x4E000300); values 0x4D000100/200/300.
// PON_FIXTURE nodes: poke=0x4E000000:0x4E000100 poke=0x4E000004:0x4E000200 poke=0x4E000008:0x4E000300 poke=0x4E00002C:0x101
// PON_FIXTURE nodes: poke=0x4E000100:0x4E000000 poke=0x4E000104:0x4E000200 poke=0x4E000108:0x4E000000 poke=0x4E00012C:0
// PON_FIXTURE nodes: poke=0x4E000110:0x68706C61 poke=0x4E000114:0x61 poke=0x4E000120:5 poke=0x4E000124:15 poke=0x4E000128:0x4D000100
// PON_FIXTURE nodes: poke=0x4E000200:0x4E000100 poke=0x4E000204:0x4E000000 poke=0x4E000208:0x4E000300 poke=0x4E00022C:1
// PON_FIXTURE nodes: poke=0x4E000210:0x61746562 poke=0x4E000214:0 poke=0x4E000220:4 poke=0x4E000224:15 poke=0x4E000228:0x4D000200
// PON_FIXTURE nodes: poke=0x4E000300:0x4E000000 poke=0x4E000304:0x4E000200 poke=0x4E000308:0x4E000000 poke=0x4E00032C:0
// PON_FIXTURE nodes: poke=0x4E000310:0x6D6D6167 poke=0x4E000314:0x61 poke=0x4E000320:5 poke=0x4E000324:15 poke=0x4E000328:0x4D000300
// "map": `this` is a map with those nodes; "cmp": the comparator and iterator
// steps run for real (case-insensitive _stricmp of the keys).
// PON_FIXTURE map: use=nodes poke=0x4F000104:0x4E000000 poke=0x4F000108:{0|3|3|3}
// PON_FIXTURE cmp: execute=0x00114857,0x00171A13,0x00114D05
// Key strings (short-string buffer) for a DkString argument; words picked per seed:
// alph(a), BETA, delt(a), zeta, b, gamm(a), aaa.
// PON_FIXTURE key1: poke=0x40100118:15 poke=0x40100104:{0x68706C61|0x41544542|0x746C6564|0x6174657A|0x62|0x6D6D6167|0x616161}
// PON_FIXTURE key1: poke=0x40100108:{0x61|0}
// PON_FIXTURE key2: poke=0x40200118:15 poke=0x40200104:{0x68706C61|0x41544542|0x746C6564|0x6174657A|0x62|0x6D6D6167|0x616161}
// PON_FIXTURE key2: poke=0x40200108:{0x61|0}
// PON_FIXTURE key0: poke=0x40000118:15 poke=0x40000104:{0x68706C61|0x41544542|0x746C6564|0x6174657A|0x62|0x6D6D6167|0x616161}
// PON_FIXTURE key0: poke=0x40000108:{0x61|0}
//
// "tree": a binary search tree of 13 nodes at 0x4B000000 (head, black and
// nil), node n at 0x4B000n00, links (left, parent, right) and a colour picked
// per seed (red 0 / black 1), so that erasing or inserting at different nodes
// takes every branch of the red-black fix-ups. In key order:
// L(4) R2(6) R1(5) P(2) X(1) S1(8) S(7) S2(9) Y(3) Q1(B) Q2(C) Q3(E) M(A).
//              X
//         P          Y
//       L         S     M
//         R1    S1 S2  Q1
//       R2               Q2
//                          Q3
// The head's root / leftmost / rightmost are picked too (X or P, L or R2,
// M or Q3), to reach the root and leftmost/rightmost updates of every shape.
// PON_FIXTURE tree: poke=0x4B000000:{0x4B000400|0x4B000600} poke=0x4B000004:{0x4B000100|0x4B000200}
// PON_FIXTURE tree: poke=0x4B000008:{0x4B000A00|0x4B000E00} poke=0x4B00002C:0x101
// PON_FIXTURE tree: poke=0x4B000100:0x4B000200 poke=0x4B000104:0x4B000000 poke=0x4B000108:0x4B000300
// PON_FIXTURE tree: poke=0x4B000200:0x4B000400 poke=0x4B000204:0x4B000100 poke=0x4B000208:0x4B000000
// PON_FIXTURE tree: poke=0x4B000300:0x4B000700 poke=0x4B000304:0x4B000100 poke=0x4B000308:0x4B000A00
// PON_FIXTURE tree: poke=0x4B000400:0x4B000000 poke=0x4B000404:0x4B000200 poke=0x4B000408:0x4B000500
// PON_FIXTURE tree: poke=0x4B000500:0x4B000600 poke=0x4B000504:0x4B000400 poke=0x4B000508:0x4B000000
// PON_FIXTURE tree: poke=0x4B000600:0x4B000000 poke=0x4B000604:0x4B000500 poke=0x4B000608:0x4B000000
// PON_FIXTURE tree: poke=0x4B000700:0x4B000800 poke=0x4B000704:0x4B000300 poke=0x4B000708:0x4B000900
// PON_FIXTURE tree: poke=0x4B000800:0x4B000000 poke=0x4B000804:0x4B000700 poke=0x4B000808:0x4B000000
// PON_FIXTURE tree: poke=0x4B000900:0x4B000000 poke=0x4B000904:0x4B000700 poke=0x4B000908:0x4B000000
// PON_FIXTURE tree: poke=0x4B000A00:0x4B000B00 poke=0x4B000A04:0x4B000300 poke=0x4B000A08:0x4B000000
// PON_FIXTURE tree: poke=0x4B000B00:0x4B000000 poke=0x4B000B04:0x4B000A00 poke=0x4B000B08:0x4B000C00
// PON_FIXTURE tree: poke=0x4B000C00:0x4B000000 poke=0x4B000C04:0x4B000B00 poke=0x4B000C08:0x4B000E00
// PON_FIXTURE tree: poke=0x4B000E00:0x4B000000 poke=0x4B000E04:0x4B000C00 poke=0x4B000E08:0x4B000000 poke=0x4B000E2C:{0|1}
// PON_FIXTURE tree: poke=0x4B00012C:{0|1} poke=0x4B00022C:{0|1} poke=0x4B00032C:{0|1} poke=0x4B00042C:{0|1}
// PON_FIXTURE tree: poke=0x4B00052C:{0|1} poke=0x4B00062C:{0|1} poke=0x4B00072C:{0|1} poke=0x4B00082C:{0|1}
// PON_FIXTURE tree: poke=0x4B00092C:{0|1} poke=0x4B000A2C:{0|1} poke=0x4B000B2C:{0|1} poke=0x4B000C2C:{0|1}
// "treemap": `this` is a map whose head is that tree's; the iterator steps and
// rotations (pure functions of the links) run for real.
// PON_FIXTURE treemap: use=tree poke=0x4F000104:0x4B000000 poke=0x4F000108:{0|12} execute=0x00171A13,0x00171ADD,0x00171B1F
// Any of the tree's nodes, or the head.
// PON_FIXTURE treenode: {0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000500|0x4B000600|0x4B000700|0x4B000800|0x4B000900|0x4B000A00|0x4B000B00|0x4B000C00|0x4B000E00}
//
// "string": `this` is a std::string with a heap buffer (0x40F00000) or its
// short buffer; "text": both buffers hold "abcdefghijklmnop".
// PON_FIXTURE text: poke=0x40F00000:0x64636261 poke=0x40F00004:0x68676665 poke=0x40F00008:0x6C6B6A69 poke=0x40F0000C:0x706F6E6D
// PON_FIXTURE text: poke=0x40F00010:0 poke=0x4F000104:0x64636261 poke=0x4F000108:0x68676665 poke=0x4F00010C:0x6C6B6A69
// PON_FIXTURE text: poke=0x4F000110:0x00706F6E
// PON_FIXTURE string: use=text poke=0x4F000118:{15|16|0x40} poke=0x4F000104:{0x40F00000|0x64636261}
//
// "vftables": every shader vftable of this file starts with the same slot
// (0x00115719), and the harness takes two pointers to equal C strings as equal,
// so stores of different shader vftables would compare equal. Slot 0 of each
// gets a distinct zero-free value (address ^ 0x5A5A5A5A); no code here calls it.
// PON_FIXTURE vftables: poke=0x0029FEF0:0x5A73A4AA poke=0x0029FF28:0x5A73A572 poke=0x0029FF38:0x5A73A562 poke=0x0029FF48:0x5A73A512 poke=0x0029FF58:0x5A73A502
// PON_FIXTURE vftables: poke=0x0029FF68:0x5A73A532 poke=0x0029FF78:0x5A73A522 poke=0x0029FF88:0x5A73A5D2 poke=0x0029FF98:0x5A73A5C2 poke=0x0029FFA8:0x5A73A5F2
// PON_FIXTURE vftables: poke=0x0029FFB8:0x5A73A5E2 poke=0x0029FFC8:0x5A73A592 poke=0x0029FFD8:0x5A73A582 poke=0x0029FFE8:0x5A73A5B2 poke=0x0029FFF8:0x5A73A5A2
// PON_FIXTURE vftables: poke=0x002A0008:0x5A705A52 poke=0x002A0018:0x5A705A42 poke=0x002A0028:0x5A705A72 poke=0x002A0038:0x5A705A62 poke=0x002A0048:0x5A705A12
// PON_FIXTURE vftables: poke=0x002A0058:0x5A705A02 poke=0x002A0068:0x5A705A32 poke=0x002A0078:0x5A705A22 poke=0x002A0088:0x5A705AD2 poke=0x002A0098:0x5A705AC2
// PON_FIXTURE vftables: poke=0x002A00A8:0x5A705AF2 poke=0x002A00B8:0x5A705AE2 poke=0x002A00C8:0x5A705A92 poke=0x002A00D8:0x5A705A82 poke=0x002A00E8:0x5A705AB2
// PON_FIXTURE vftables: poke=0x002A00F8:0x5A705AA2 poke=0x002A0108:0x5A705B52 poke=0x002A0118:0x5A705B42 poke=0x002A0128:0x5A705B72 poke=0x002A0138:0x5A705B62
// PON_FIXTURE vftables: poke=0x002A0148:0x5A705B12 poke=0x002A0158:0x5A705B02 poke=0x002A0168:0x5A705B32 poke=0x002A0178:0x5A705B22 poke=0x002A0188:0x5A705BD2
// PON_FIXTURE vftables: poke=0x002A0198:0x5A705BC2 poke=0x002A01A8:0x5A705BF2 poke=0x002A01B8:0x5A705BE2 poke=0x002A01C8:0x5A705B92 poke=0x002A01D8:0x5A705B82
// PON_FIXTURE vftables: poke=0x002A01E8:0x5A705BB2 poke=0x002A01F8:0x5A705BA2 poke=0x002A0208:0x5A705852 poke=0x002A0220:0x5A70587A poke=0x002A0230:0x5A70586A
// PON_FIXTURE vftables: poke=0x002A0240:0x5A70581A poke=0x002A0250:0x5A70580A poke=0x002A0260:0x5A70583A poke=0x002A0270:0x5A70582A
// "creator": the allocation fails or returns 0x4C000000 (constructors return `this`).
// PON_FIXTURE creator: ret=ptr seeds=32 stub=0x00046D5B:{0|0x4C000000|0x4C000000} use=vftables

// ---- the map's key order --------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=bool stub=0x00117792:{-1|0|1|0x80000000|0x7FFFFFFF}
PON_FUNC(0x00114857) bool suDataSetNameLess::operator()(const DkString& a, const DkString& b) const {
    return SUString::CompareNoCase(a, b) < 0;
}

// 0x00114872: suDataSet's deleting destructor (compiler-generated,
// config/generated_functions.d/SU_DataSet.tsv).

// ---- shader constructors kept in this file ---------------------------------------------------
// Inline constructors (SG headers) that MSVC emitted here out of line because
// they are not empty; the creators call them.
// PON_TEST: conv=thiscall ret=ptr use=vftables
PON_FUNC(0x0011488F) sgShader_1Bone_ShadowReceiver::sgShader_1Bone_ShadowReceiver()
    : m_1C(0), m_20(0), m_24(0), m_28(0), m_2C(0), m_30(0) {}

// ---- creators (SU_DataSet_Registration.h) ------------------------------------------------------
// sgShader_Lit, line 23 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001148B5) suDataSet* suDataSetCreate<sgShader_Lit>() {
    return suDataSetNew<sgShader_Lit, 23>();
}
// sgShader_Unlit, line 24 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001148F0) suDataSet* suDataSetCreate<sgShader_Unlit>() {
    return suDataSetNew<sgShader_Unlit, 24>();
}
// sgShader_Screen, line 25 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011492B) suDataSet* suDataSetCreate<sgShader_Screen>() {
    return suDataSetNew<sgShader_Screen, 25>();
}
// sgShader_NeovisionScreenCopy, line 30 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114966) suDataSet* suDataSetCreate<sgShader_NeovisionScreenCopy>() {
    return suDataSetNew<sgShader_NeovisionScreenCopy, 30>();
}
// sgShader_TechnicolorScreenCopy, line 34 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001149A1) suDataSet* suDataSetCreate<sgShader_TechnicolorScreenCopy>() {
    return suDataSetNew<sgShader_TechnicolorScreenCopy, 34>();
}

// The destructor of every shader (sgShader and all classes derived from it, and
// sgCameraDataSet; all implicit): only suDataSet's destructor, inlined. The
// linker kept one copy of the identical functions. Called by their deleting
// destructor 0x00115719.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001149DC) sgShader::~sgShader() {}

// sgShader_1Bone_ShadowReceiver, line 85 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001149E3) suDataSet* suDataSetCreate<sgShader_1Bone_ShadowReceiver>() {
    return suDataSetNew<sgShader_1Bone_ShadowReceiver, 85>();
}
// sgShader_Background_Lit, line 97 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114A1E) suDataSet* suDataSetCreate<sgShader_Background_Lit>() {
    return suDataSetNew<sgShader_Background_Lit, 97>();
}
// sgShader_Background_Unlit, line 98 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114A59) suDataSet* suDataSetCreate<sgShader_Background_Unlit>() {
    return suDataSetNew<sgShader_Background_Unlit, 98>();
}
// sgShader_BackgroundCodeVision, line 99 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114A94) suDataSet* suDataSetCreate<sgShader_BackgroundCodeVision>() {
    return suDataSetNew<sgShader_BackgroundCodeVision, 99>();
}
// sgShader_Background_ShadowCaster, line 102 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114ACF) suDataSet* suDataSetCreate<sgShader_Background_ShadowCaster>() {
    return suDataSetNew<sgShader_Background_ShadowCaster, 102>();
}
// sgShader_Background_ShadowReceiver, line 103 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114B0A) suDataSet* suDataSetCreate<sgShader_Background_ShadowReceiver>() {
    return suDataSetNew<sgShader_Background_ShadowReceiver, 103>();
}
// sgShader_Background_ProjectedVertex, line 104 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114B45) suDataSet* suDataSetCreate<sgShader_Background_ProjectedVertex>() {
    return suDataSetNew<sgShader_Background_ProjectedVertex, 104>();
}
// sgShader_MotionVector, line 110 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114B80) suDataSet* suDataSetCreate<sgShader_MotionVector>() {
    return suDataSetNew<sgShader_MotionVector, 110>();
}
// sgShader_Particle, line 112 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114BBB) suDataSet* suDataSetCreate<sgShader_Particle>() {
    return suDataSetNew<sgShader_Particle, 112>();
}
// sgShader_ParticleCodevision, line 113 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114BF6) suDataSet* suDataSetCreate<sgShader_ParticleCodevision>() {
    return suDataSetNew<sgShader_ParticleCodevision, 113>();
}
// sgShader_ParticleVolume, line 114 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114C31) suDataSet* suDataSetCreate<sgShader_ParticleVolume>() {
    return suDataSetNew<sgShader_ParticleVolume, 114>();
}
// sgShader_Particle_BulletTrail, line 115 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114C6C) suDataSet* suDataSetCreate<sgShader_Particle_BulletTrail>() {
    return suDataSetNew<sgShader_Particle_BulletTrail, 115>();
}

// ---- suDataSetRecord / suDataSet ----------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00114CA7) suDataSetRecord::suDataSetRecord(const char* name)
    : m_name(name), m_create(NULL), m_index(0), m_dataSet(NULL) {}

// Called by the constructors of the data set classes (sgShader 0x00171943,
// sgCameraDataSet 0x0015F0A3).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00114CC4) suDataSet::suDataSet() : m_unknown04(0) {}

// ---- std::string::_Inside --------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=bool seeds=128 use=text poke=0x4F000118:{15|16} poke=0x4F000114:{0|4|16}
// PON_TEST: poke=0x4F000104:{0x40F00000|0x64636261}
// PON_TEST: args={0x40EFFFFF|0x40F00000|0x40F00003|0x40F00004|0x40F0000F|0x40F00010|0x4F000103|0x4F000104|0x4F000107|0x4F000108|0x4F000114|0x4F000200}
PON_FUNC(0x00114CD1) bool DkString::_Inside(const char* p) {
    if (p < _Myptr() || _Myptr() + m_size <= p)
        return false;
    return true;
}

// ---- std::map iterator: operator-- -------------------------------------------------------------
// `this` is an iterator on a node of "tree" (the head is end()).
// PON_TEST: conv=thiscall ret=void seeds=128 use=tree poke=0x4F000100:use=treenode
PON_FUNC(0x00114D05) void DataSetMapIter::_Dec() {
    if (m_node->isnil) {
        m_node = m_node->right;   // end(): the rightmost node
    } else if (!m_node->left->isnil) {
        DataSetMapNode* node = m_node->left;   // the largest node of the left subtree
        while (!node->right->isnil)
            node = node->right;
        m_node = node;
    } else {
        DataSetMapNode* parent;   // climb while coming from a left child
        while (!(parent = m_node->parent)->isnil && m_node == parent->left)
            m_node = parent;
        if (!parent->isnil)
            m_node = parent;
    }
}

// ---- deleting through a pointer and clearing it -----------------------------------------------
// The polymorphic instance (virtual deleting destructor, flag 1). The record's
// fake vftable (0x4C000000) points slot 0 at a `ret 4` function.
// PON_TEST: args=ptr ret=void poke=0x40000100:{0|0x4D000000} poke=0x4D000000:0x4C000000 poke=0x4C000000:0x00114CA7
template <> PON_FUNC(0x00114D44) void suSafeDelete<suDataSetRecord>(suDataSetRecord*& p) {
    if (p) {
        delete p;
        p = NULL;
    }
}

// ---- algorithms on the registration entries ----------------------------------------------------
// std::fill
// PON_TEST: args=ptr,{0x40000100|0x40000108|0x40000120},ptr ret=void seeds=32
PON_FUNC(0x00114D5A) void Dk_fill(DataSetRegEntry* first, DataSetRegEntry* last, const DataSetRegEntry& value) {
    for (; first != last; ++first)
        *first = value;
}

// std::_Copy_backward_opt (the tag selects the element-wise version)
// PON_TEST: args=ptr,{0x40000100|0x40000108|0x40000120},{0x40200140},int ret=ptr seeds=32
PON_FUNC(0x00114D7C) DataSetRegEntry* Dk_Copy_backward_opt(DataSetRegEntry* first, DataSetRegEntry* last,
                                                           DataSetRegEntry* dest, DkNonscalarPtrTag) {
    while (first != last)
        *--dest = *--last;
    return dest;
}

// PON_TEST: conv=thiscall ret=ptr use=vftables
PON_FUNC(0x00114DA1) sgShader_1Bone_DOF::sgShader_1Bone_DOF() : m_1C(0) {}

// sgShader_DepthMap, line 27 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114DB7) suDataSet* suDataSetCreate<sgShader_DepthMap>() {
    return suDataSetNew<sgShader_DepthMap, 27>();
}
// sgShader_Screen_DOF, line 28 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114DFE) suDataSet* suDataSetCreate<sgShader_Screen_DOF>() {
    return suDataSetNew<sgShader_Screen_DOF, 28>();
}
// sgShader_Screen_NormalMap_Pass2, line 29 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114E45) suDataSet* suDataSetCreate<sgShader_Screen_NormalMap_Pass2>() {
    return suDataSetNew<sgShader_Screen_NormalMap_Pass2, 29>();
}
// sgShader_ScreenColorConvert, line 31 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114E8C) suDataSet* suDataSetCreate<sgShader_ScreenColorConvert>() {
    return suDataSetNew<sgShader_ScreenColorConvert, 31>();
}
// sgShader_ScreenColorSaturation, line 32 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114ED3) suDataSet* suDataSetCreate<sgShader_ScreenColorSaturation>() {
    return suDataSetNew<sgShader_ScreenColorSaturation, 32>();
}
// sgShader_Filter, line 33 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114F1A) suDataSet* suDataSetCreate<sgShader_Filter>() {
    return suDataSetNew<sgShader_Filter, 33>();
}
// sgShader_Screen_SXColorControl, line 35 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114F61) suDataSet* suDataSetCreate<sgShader_Screen_SXColorControl>() {
    return suDataSetNew<sgShader_Screen_SXColorControl, 35>();
}
// sgShader_Screen_PossessionTextureBlender, line 36 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114FA8) suDataSet* suDataSetCreate<sgShader_Screen_PossessionTextureBlender>() {
    return suDataSetNew<sgShader_Screen_PossessionTextureBlender, 36>();
}
// sgShader_1BoneLit, line 38 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00114FEF) suDataSet* suDataSetCreate<sgShader_1BoneLit>() {
    return suDataSetNew<sgShader_1BoneLit, 38>();
}
// sgShader_2BoneLit, line 39 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115036) suDataSet* suDataSetCreate<sgShader_2BoneLit>() {
    return suDataSetNew<sgShader_2BoneLit, 39>();
}
// sgShader_4BoneLit, line 40 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011507D) suDataSet* suDataSetCreate<sgShader_4BoneLit>() {
    return suDataSetNew<sgShader_4BoneLit, 40>();
}
// sgShader_1BoneLitMapped, line 42 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001150C4) suDataSet* suDataSetCreate<sgShader_1BoneLitMapped>() {
    return suDataSetNew<sgShader_1BoneLitMapped, 42>();
}
// sgShader_2BoneLitMapped, line 43 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011510B) suDataSet* suDataSetCreate<sgShader_2BoneLitMapped>() {
    return suDataSetNew<sgShader_2BoneLitMapped, 43>();
}
// sgShader_4BoneLitMapped, line 44 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115152) suDataSet* suDataSetCreate<sgShader_4BoneLitMapped>() {
    return suDataSetNew<sgShader_4BoneLitMapped, 44>();
}
// sgShader_1BoneUnlit, line 46 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115199) suDataSet* suDataSetCreate<sgShader_1BoneUnlit>() {
    return suDataSetNew<sgShader_1BoneUnlit, 46>();
}
// sgShader_2BoneUnlit, line 47 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001151E0) suDataSet* suDataSetCreate<sgShader_2BoneUnlit>() {
    return suDataSetNew<sgShader_2BoneUnlit, 47>();
}
// sgShader_4BoneUnlit, line 48 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115227) suDataSet* suDataSetCreate<sgShader_4BoneUnlit>() {
    return suDataSetNew<sgShader_4BoneUnlit, 48>();
}
// sgShader_1Bone_DOF, line 50 (calls the constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011526E) suDataSet* suDataSetCreate<sgShader_1Bone_DOF>() {
    return suDataSetNew<sgShader_1Bone_DOF, 50>();
}
// sgShader_SkeletonFast_Codevision, line 56 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001152A9) suDataSet* suDataSetCreate<sgShader_SkeletonFast_Codevision>() {
    return suDataSetNew<sgShader_SkeletonFast_Codevision, 56>();
}
// sgShader_1Bone_Ghosted, line 58 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001152F0) suDataSet* suDataSetCreate<sgShader_1Bone_Ghosted>() {
    return suDataSetNew<sgShader_1Bone_Ghosted, 58>();
}
// sgShader_2Bone_Ghosted, line 59 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115337) suDataSet* suDataSetCreate<sgShader_2Bone_Ghosted>() {
    return suDataSetNew<sgShader_2Bone_Ghosted, 59>();
}
// sgShader_4Bone_Ghosted, line 60 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011537E) suDataSet* suDataSetCreate<sgShader_4Bone_Ghosted>() {
    return suDataSetNew<sgShader_4Bone_Ghosted, 60>();
}
// sgShader_1Bone_Possession, line 62 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001153C5) suDataSet* suDataSetCreate<sgShader_1Bone_Possession>() {
    return suDataSetNew<sgShader_1Bone_Possession, 62>();
}
// sgShader_2Bone_Possession, line 63 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011540C) suDataSet* suDataSetCreate<sgShader_2Bone_Possession>() {
    return suDataSetNew<sgShader_2Bone_Possession, 63>();
}
// sgShader_4Bone_Possession, line 64 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115453) suDataSet* suDataSetCreate<sgShader_4Bone_Possession>() {
    return suDataSetNew<sgShader_4Bone_Possession, 64>();
}
// sgShader_1Bone_DepthOnly, line 68 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011549A) suDataSet* suDataSetCreate<sgShader_1Bone_DepthOnly>() {
    return suDataSetNew<sgShader_1Bone_DepthOnly, 68>();
}
// sgShader_4Bone_DepthOnly, line 70 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001154E1) suDataSet* suDataSetCreate<sgShader_4Bone_DepthOnly>() {
    return suDataSetNew<sgShader_4Bone_DepthOnly, 70>();
}
// sgShader_1Bone_NM_Pass0, line 72 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115528) suDataSet* suDataSetCreate<sgShader_1Bone_NM_Pass0>() {
    return suDataSetNew<sgShader_1Bone_NM_Pass0, 72>();
}
// sgShader_2Bone_NM_Pass0, line 73 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011556F) suDataSet* suDataSetCreate<sgShader_2Bone_NM_Pass0>() {
    return suDataSetNew<sgShader_2Bone_NM_Pass0, 73>();
}
// sgShader_4Bone_NM_Pass0, line 74 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001155B6) suDataSet* suDataSetCreate<sgShader_4Bone_NM_Pass0>() {
    return suDataSetNew<sgShader_4Bone_NM_Pass0, 74>();
}
// sgShader_1Bone_NM_Pass1, line 76 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001155FD) suDataSet* suDataSetCreate<sgShader_1Bone_NM_Pass1>() {
    return suDataSetNew<sgShader_1Bone_NM_Pass1, 76>();
}
// sgShader_2Bone_NM_Pass1, line 77 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115644) suDataSet* suDataSetCreate<sgShader_2Bone_NM_Pass1>() {
    return suDataSetNew<sgShader_2Bone_NM_Pass1, 77>();
}
// sgShader_4Bone_NM_Pass1, line 78 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011568B) suDataSet* suDataSetCreate<sgShader_4Bone_NM_Pass1>() {
    return suDataSetNew<sgShader_4Bone_NM_Pass1, 78>();
}
// sgShader_1Bone_NM_Pass2, line 80 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001156D2) suDataSet* suDataSetCreate<sgShader_1Bone_NM_Pass2>() {
    return suDataSetNew<sgShader_1Bone_NM_Pass2, 80>();
}

// 0x00115719: the deleting destructor of every shader (and sgCameraDataSet),
// one copy kept by the linker (compiler-generated, generated_functions.d).

// sgShader_2Bone_NM_Pass2, line 81 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115735) suDataSet* suDataSetCreate<sgShader_2Bone_NM_Pass2>() {
    return suDataSetNew<sgShader_2Bone_NM_Pass2, 81>();
}
// sgShader_4Bone_NM_Pass2, line 82 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011577C) suDataSet* suDataSetCreate<sgShader_4Bone_NM_Pass2>() {
    return suDataSetNew<sgShader_4Bone_NM_Pass2, 82>();
}
// sgShader_2Bone_ShadowReceiver, line 86 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001157C3) suDataSet* suDataSetCreate<sgShader_2Bone_ShadowReceiver>() {
    return suDataSetNew<sgShader_2Bone_ShadowReceiver, 86>();
}
// sgShader_4Bone_ShadowReceiver, line 87 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011580A) suDataSet* suDataSetCreate<sgShader_4Bone_ShadowReceiver>() {
    return suDataSetNew<sgShader_4Bone_ShadowReceiver, 87>();
}
// sgShader_1BoneCodevision, line 89 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115851) suDataSet* suDataSetCreate<sgShader_1BoneCodevision>() {
    return suDataSetNew<sgShader_1BoneCodevision, 89>();
}
// sgShader_2BoneCodevision, line 90 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115898) suDataSet* suDataSetCreate<sgShader_2BoneCodevision>() {
    return suDataSetNew<sgShader_2BoneCodevision, 90>();
}
// sgShader_4BoneCodevision, line 91 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001158DF) suDataSet* suDataSetCreate<sgShader_4BoneCodevision>() {
    return suDataSetNew<sgShader_4BoneCodevision, 91>();
}
// sgShader_1BoneCel, line 93 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115926) suDataSet* suDataSetCreate<sgShader_1BoneCel>() {
    return suDataSetNew<sgShader_1BoneCel, 93>();
}
// sgShader_2BoneCel, line 94 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x0011596D) suDataSet* suDataSetCreate<sgShader_2BoneCel>() {
    return suDataSetNew<sgShader_2BoneCel, 94>();
}
// sgShader_4BoneCel, line 95 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001159B4) suDataSet* suDataSetCreate<sgShader_4BoneCel>() {
    return suDataSetNew<sgShader_4BoneCel, 95>();
}
// sgShader_Background_DepthOnly, line 101 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x001159FB) suDataSet* suDataSetCreate<sgShader_Background_DepthOnly>() {
    return suDataSetNew<sgShader_Background_DepthOnly, 101>();
}
// sgShader_Background_NM_Pass0, line 106 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115A42) suDataSet* suDataSetCreate<sgShader_Background_NM_Pass0>() {
    return suDataSetNew<sgShader_Background_NM_Pass0, 106>();
}
// sgShader_Background_NM_Pass1, line 107 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115A89) suDataSet* suDataSetCreate<sgShader_Background_NM_Pass1>() {
    return suDataSetNew<sgShader_Background_NM_Pass1, 107>();
}
// sgShader_Background_NM_Specular, line 108 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115AD0) suDataSet* suDataSetCreate<sgShader_Background_NM_Specular>() {
    return suDataSetNew<sgShader_Background_NM_Specular, 108>();
}

// 0x00115B17: suDataSetRecord's deleting destructor (compiler-generated).

// std::_Uninit_copy for the registration entries: constructs copies in place.
// PON_TEST: args=ptr,{0x40000100|0x40000108|0x40000118},{0x40200100},ptr,int ret=ptr seeds=32
PON_FUNC(0x00115B34) DataSetRegEntry* Dk_Uninit_copy(DataSetRegEntry* first, DataSetRegEntry* last,
                                                     DataSetRegEntry* dest, DkAllocator& al, DkNonscalarPtrTag) {
    for (; first != last; ++dest, ++first)
        Dk_Construct(dest, *first);   // al.construct(dest, *first)
    return dest;
}

// sgShader_Screen4x, line 26 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115B5A) suDataSet* suDataSetCreate<sgShader_Screen4x>() {
    return suDataSetNew<sgShader_Screen4x, 26>();
}
// sgShader_2Bone_DOF, line 51 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115BA1) suDataSet* suDataSetCreate<sgShader_2Bone_DOF>() {
    return suDataSetNew<sgShader_2Bone_DOF, 51>();
}
// sgShader_4Bone_DOF, line 52 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115BE8) suDataSet* suDataSetCreate<sgShader_4Bone_DOF>() {
    return suDataSetNew<sgShader_4Bone_DOF, 52>();
}
// sgShader_2Bone_DepthOnly, line 69 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115C2F) suDataSet* suDataSetCreate<sgShader_2Bone_DepthOnly>() {
    return suDataSetNew<sgShader_2Bone_DepthOnly, 69>();
}
// sgShader_Background_DOF, line 100 (inline constructor)
// PON_TEST: use=creator
template <> PON_FUNC(0x00115C76) suDataSet* suDataSetCreate<sgShader_Background_DOF>() {
    return suDataSetNew<sgShader_Background_DOF, 100>();
}

// ---- the static registrations (SU_DataSet_Registration.h, lines 23-115) ----------------------
// In the order of their dynamic initialisers (0x002192AA-0x00219B4A), which is
// the order of the header's lines; the objects' addresses are scattered.
SU_DATASET_REGISTRATION(0x0030D4C4, sgShader_Lit)   // line 23
SU_DATASET_REGISTRATION(0x0030D4CC, sgShader_Unlit)   // line 24
SU_DATASET_REGISTRATION(0x0030D444, sgShader_Screen)   // line 25
SU_DATASET_REGISTRATION(0x0030D518, sgShader_Screen4x)   // line 26
SU_DATASET_REGISTRATION(0x0030D54C, sgShader_DepthMap)   // line 27
SU_DATASET_REGISTRATION(0x0030D514, sgShader_Screen_DOF)   // line 28
SU_DATASET_REGISTRATION(0x0030D47C, sgShader_Screen_NormalMap_Pass2)   // line 29
SU_DATASET_REGISTRATION(0x0030D4FC, sgShader_NeovisionScreenCopy)   // line 30
SU_DATASET_REGISTRATION(0x0030D440, sgShader_ScreenColorConvert)   // line 31
SU_DATASET_REGISTRATION(0x0030D44C, sgShader_ScreenColorSaturation)   // line 32
SU_DATASET_REGISTRATION(0x0030D524, sgShader_Filter)   // line 33
SU_DATASET_REGISTRATION(0x0030D4A0, sgShader_TechnicolorScreenCopy)   // line 34
SU_DATASET_REGISTRATION(0x0030D508, sgShader_Screen_SXColorControl)   // line 35
SU_DATASET_REGISTRATION(0x0030D504, sgShader_Screen_PossessionTextureBlender)   // line 36
SU_DATASET_REGISTRATION(0x0030D530, sgShader_1BoneLit)   // line 38
SU_DATASET_REGISTRATION(0x0030D45C, sgShader_2BoneLit)   // line 39
SU_DATASET_REGISTRATION(0x0030D500, sgShader_4BoneLit)   // line 40
SU_DATASET_REGISTRATION(0x0030D4DC, sgShader_1BoneLitMapped)   // line 42
SU_DATASET_REGISTRATION(0x0030D50C, sgShader_2BoneLitMapped)   // line 43
SU_DATASET_REGISTRATION(0x0030D4A4, sgShader_4BoneLitMapped)   // line 44
SU_DATASET_REGISTRATION(0x0030D470, sgShader_1BoneUnlit)   // line 46
SU_DATASET_REGISTRATION(0x0030D4F0, sgShader_2BoneUnlit)   // line 47
SU_DATASET_REGISTRATION(0x0030D490, sgShader_4BoneUnlit)   // line 48
SU_DATASET_REGISTRATION(0x0030D4B0, sgShader_1Bone_DOF)   // line 50
SU_DATASET_REGISTRATION(0x0030D4E0, sgShader_2Bone_DOF)   // line 51
SU_DATASET_REGISTRATION(0x0030D4AC, sgShader_4Bone_DOF)   // line 52
SU_DATASET_REGISTRATION(0x0030D4BC, sgShader_SkeletonFast_Codevision)   // line 56
SU_DATASET_REGISTRATION(0x0030D484, sgShader_1Bone_Ghosted)   // line 58
SU_DATASET_REGISTRATION(0x0030D460, sgShader_2Bone_Ghosted)   // line 59
SU_DATASET_REGISTRATION(0x0030D554, sgShader_4Bone_Ghosted)   // line 60
SU_DATASET_REGISTRATION(0x0030D468, sgShader_1Bone_Possession)   // line 62
SU_DATASET_REGISTRATION(0x0030D4B8, sgShader_2Bone_Possession)   // line 63
SU_DATASET_REGISTRATION(0x0030D4D4, sgShader_4Bone_Possession)   // line 64
SU_DATASET_REGISTRATION(0x0030D438, sgShader_1Bone_DepthOnly)   // line 68
SU_DATASET_REGISTRATION(0x0030D4C0, sgShader_2Bone_DepthOnly)   // line 69
SU_DATASET_REGISTRATION(0x0030D4D8, sgShader_4Bone_DepthOnly)   // line 70
SU_DATASET_REGISTRATION(0x0030D53C, sgShader_1Bone_NM_Pass0)   // line 72
SU_DATASET_REGISTRATION(0x0030D548, sgShader_2Bone_NM_Pass0)   // line 73
SU_DATASET_REGISTRATION(0x0030D43C, sgShader_4Bone_NM_Pass0)   // line 74
SU_DATASET_REGISTRATION(0x0030D51C, sgShader_1Bone_NM_Pass1)   // line 76
SU_DATASET_REGISTRATION(0x0030D48C, sgShader_2Bone_NM_Pass1)   // line 77
SU_DATASET_REGISTRATION(0x0030D550, sgShader_4Bone_NM_Pass1)   // line 78
SU_DATASET_REGISTRATION(0x0030D540, sgShader_1Bone_NM_Pass2)   // line 80
SU_DATASET_REGISTRATION(0x0030D4E4, sgShader_2Bone_NM_Pass2)   // line 81
SU_DATASET_REGISTRATION(0x0030D544, sgShader_4Bone_NM_Pass2)   // line 82
SU_DATASET_REGISTRATION(0x0030D46C, sgShader_1Bone_ShadowReceiver)   // line 85
SU_DATASET_REGISTRATION(0x0030D52C, sgShader_2Bone_ShadowReceiver)   // line 86
SU_DATASET_REGISTRATION(0x0030D4A8, sgShader_4Bone_ShadowReceiver)   // line 87
SU_DATASET_REGISTRATION(0x0030D528, sgShader_1BoneCodevision)   // line 89
SU_DATASET_REGISTRATION(0x0030D464, sgShader_2BoneCodevision)   // line 90
SU_DATASET_REGISTRATION(0x0030D4D0, sgShader_4BoneCodevision)   // line 91
SU_DATASET_REGISTRATION(0x0030D49C, sgShader_1BoneCel)   // line 93
SU_DATASET_REGISTRATION(0x0030D4B4, sgShader_2BoneCel)   // line 94
SU_DATASET_REGISTRATION(0x0030D534, sgShader_4BoneCel)   // line 95
SU_DATASET_REGISTRATION(0x0030D558, sgShader_Background_Lit)   // line 97
SU_DATASET_REGISTRATION(0x0030D448, sgShader_Background_Unlit)   // line 98
SU_DATASET_REGISTRATION(0x0030D4E8, sgShader_BackgroundCodeVision)   // line 99
SU_DATASET_REGISTRATION(0x0030D474, sgShader_Background_DOF)   // line 100
SU_DATASET_REGISTRATION(0x0030D480, sgShader_Background_DepthOnly)   // line 101
SU_DATASET_REGISTRATION(0x0030D520, sgShader_Background_ShadowCaster)   // line 102
SU_DATASET_REGISTRATION(0x0030D538, sgShader_Background_ShadowReceiver)   // line 103
SU_DATASET_REGISTRATION(0x0030D510, sgShader_Background_ProjectedVertex)   // line 104
SU_DATASET_REGISTRATION(0x0030D494, sgShader_Background_NM_Pass0)   // line 106
SU_DATASET_REGISTRATION(0x0030D4F4, sgShader_Background_NM_Pass1)   // line 107
SU_DATASET_REGISTRATION(0x0030D478, sgShader_Background_NM_Specular)   // line 108
SU_DATASET_REGISTRATION(0x0030D488, sgShader_MotionVector)   // line 110
SU_DATASET_REGISTRATION(0x0030D4F8, sgShader_Particle)   // line 112
SU_DATASET_REGISTRATION(0x0030D4EC, sgShader_ParticleCodevision)   // line 113
SU_DATASET_REGISTRATION(0x0030D498, sgShader_ParticleVolume)   // line 114
SU_DATASET_REGISTRATION(0x0030D4C8, sgShader_Particle_BulletTrail)   // line 115

// ---- std::string ------------------------------------------------------------------------------
// erase(pos, count). A position beyond the end calls _Xran (stubbed, so the
// code runs on: with a count of 0 or npos the move stays empty; with another
// count both versions copy ~4 GB and time out, so that case is kept rare).
// PON_TEST: conv=thiscall ret=ptr seeds=128 use=string poke=0x4F000114:{5|9}
// PON_TEST: args={0|1|2|3|4|5|12},{0|0xFFFFFFFF|2|7}
PON_FUNC(0x00115CBD) DkString& DkString::erase(u32 pos, u32 count) {
    if (m_size < pos)
        _Xran();
    if (m_size - pos < count)
        count = m_size - pos;
    if (0 < count) {
        memmove(_Myptr() + pos, _Myptr() + pos + count, m_size - pos - count);
        _Eos(m_size - count);
    }
    return *this;
}

// _Copy(newSize, oldLength): a new buffer of newSize | 15 bytes (or 1.5 times
// the old capacity), keeping oldLength characters. The original wraps the
// allocation in try/catch: on failure it retries with exactly newSize + 1
// (catch block 0x00115D88, resuming at 0x00115DA6) and otherwise frees the
// string and rethrows (0x00115DFC). The reconstruction has no exceptions; the
// game's operator new does not throw.
// PON_TEST: conv=thiscall ret=void seeds=256 use=string stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000118:{15|16|0x1E|0x30|0x40|0xAAAAAAA9|0xAAAAAAAA|0xFFFFFFF0} args={1|5|15|16|17|0x20|0x40|0xFFFFFFF8},{0|3|5}
PON_FUNC(0x00115D29) void DkString::_Copy(u32 newSize, u32 oldLength) {
    u32 newRes = newSize | ALLOC_MASK;
    if (max_size() < newRes)
        newRes = newSize;
    else if (newRes / 3 < m_res / 2 && m_res <= max_size() - m_res / 2)
        newRes = m_res + m_res / 2;   // grow by half
    char* ptr = (char*)::operator new(newRes + 1);
    if (0 < oldLength)
        memcpy(ptr, _Myptr(), oldLength);
    _Tidy(true, 0);
    m_bx.ptr = ptr;
    m_res = newRes;
    _Eos(oldLength);
}

// ---- library instances (entries / records) ----------------------------------------------------
// std::_Uninitialized_copy: dispatches on the iterator category (an empty tag
// that MSVC passes uninitialised).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr argmask=0x00115B34:4:0
PON_FUNC(0x00115E11) DataSetRegEntry* Dk_Uninitialized_copy(DataSetRegEntry* first, DataSetRegEntry* last,
                                                            DataSetRegEntry* dest, DkAllocator& al) {
    return Dk_Uninit_copy(first, last, dest, al, DkNonscalarPtrTag());
}

// vector<suDataSetRecord*>::_Ufill: fills count copies (std::fill_n for pointers).
// PON_TEST: conv=thiscall args=ptr,{0|1|3|0x100},ptr ret=ptr
PON_FUNC(0x00115E2E) suDataSetRecord** DataSetRecordVector::_Ufill(suDataSetRecord** ptr, u32 count,
                                                                  suDataSetRecord* const& value) {
    Dk_fill_n(ptr, count, value);
    return ptr + count;
}

// std::string::_Grow(newSize, trim): makes room for newSize characters;
// returns whether the string is not empty.
// PON_TEST: conv=thiscall ret=bool seeds=128 use=string poke=0x4F000114:{0|3|0x18}
// PON_TEST: args={0|1|5|15|16|0x20|0x41|0xFFFFFFFF},{0|1}
PON_FUNC(0x00115E4E) bool DkString::_Grow(u32 newSize, bool trim) {
    if (max_size() < newSize)
        _Xlen();
    if (m_res < newSize)
        _Copy(newSize, m_size);
    else if (trim && newSize < BUF_SIZE)
        _Tidy(true, newSize < m_size ? newSize : m_size);
    else if (newSize == 0)
        _Eos(0);
    return 0 < newSize;
}

// std::_Uninitialized_fill_n for the entries.
// PON_TEST: args=ptr,{0|1|3},ptr,ptr ret=void argmask=0x001691BE:4:0
PON_FUNC(0x00115EAB) void Dk_Uninitialized_fill_n(DataSetRegEntry* first, u32 count, const DataSetRegEntry& value,
                                                  DkAllocator& al) {
    Dk_Uninit_fill_n(first, count, value, al, DkNonscalarPtrTag());
}

// ---- std::logic_error ---------------------------------------------------------------------------
// The empty statements keep the vftable stores MSVC makes in these
// destructors (clang drops them for an empty body).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00115EC8) std::logic_error::~logic_error() {
    ;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000124:{15|16}
PON_FUNC(0x00115EE5) const char* std::logic_error::what() const {
    return m_str.c_str();
}

// 0x00115EF3: logic_error's deleting destructor (compiler-generated).

// ---- suDataSetManager: looking up a data set by name ----------------------------------------------
// The second RIMTRACE has a NULL format (RimTrace prints its "BUG!" message);
// the source behind it is unknown (an assertion macro?).
// PON_TEST: args=ptr ret=ptr seeds=128 out=0x00171BA7:0:{0x4E000000|0x4E000100} poke=0x0030D454:0x4E000000
// PON_TEST: poke=0x4E000128:0x4D000000 poke=0x4D000008:{0|0x00023ECD} poke=0x40000118:{15|16}
PON_FUNC(0x00115F0F) suDataSetCreateFn suDataSetManager::GetDataSetCreator(const DkString& name) {
    DataSetMapIter it;
    s_dataSets.find(&it, name);
    if (it.m_node != s_dataSets.m_head)
        return it.m_node->value.second->m_create;
    RimTrace("suDataSetManager::GetDataSetCreator() - DataSet name %s not found", name.c_str());
    RimTrace(NULL, name.c_str());
    return NULL;
}

// ---- std::string::assign ------------------------------------------------------------------------
// assign(right, pos, count). `this` or a second string (0x40000100, heap
// buffer 0x40E00000 "0123456789").
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=string stub=0x00115E4E:{0|1}
// PON_TEST: poke=0x40E00000:0x33323130 poke=0x40E00004:0x37363534 poke=0x40E00008:0x3938
// PON_TEST: poke=0x40000104:0x40E00000 poke=0x40000114:{3|10} poke=0x40000118:{15|0x10|0x20} poke=0x4F000114:{3|10}
// PON_TEST: args={0x4F000100|0x40000100},{0|1|3|11},{0|2|4|9}
PON_FUNC(0x00115F6E) DkString& DkString::assign(const DkString& right, u32 pos, u32 count) {
    if (right.m_size < pos)
        _Xran();
    u32 num = right.m_size - pos;
    if (count < num)
        num = count;
    if (this == &right) {
        erase(pos + num, npos);   // keep [pos, pos + num)
        erase(0, pos);
    } else if (_Grow(num, false)) {
        memcpy(_Myptr(), right.c_str() + pos, num);
        _Eos(num);
    }
    return *this;
}

// vector<entries>::_Ufill: constructs count copies at ptr.
// PON_TEST: conv=thiscall args=ptr,{0|1|3},ptr ret=ptr
PON_FUNC(0x00115FFC) DataSetRegEntry* DataSetRegVector::_Ufill(DataSetRegEntry* ptr, u32 count,
                                                              const DataSetRegEntry& value) {
    Dk_Uninitialized_fill_n(ptr, count, value, m_alval);
    return ptr + count;
}

// assign(s, count): a source inside the string is assigned from itself.
// PON_TEST: conv=thiscall ret=ptr seeds=128 use=string stub=0x00114CD1:{0|1} stub=0x00115E4E:{0|1}
// PON_TEST: poke=0x40000100:0x6E6F6D61 args={0x40000100|0x40F00002|0x4F000106},{0|3|5}
PON_FUNC(0x0011601D) DkString& DkString::assign(const char* s, u32 count) {
    if (_Inside(s))
        return assign(*this, s - _Myptr(), count);
    if (_Grow(count, false)) {
        memcpy(_Myptr(), s, count);
        _Eos(count);
    }
    return *this;
}

// vector::_Tidy for pointer elements: frees the array. Identical code is
// shared by many vectors (40 callers), DataSetRegVector's included.
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4D000000}
PON_FUNC(0x0011608C) void DataSetRecordVector::_Tidy() {
    if (m_first != 0)
        ::operator delete(m_first);
    m_first = 0;
    m_last = 0;
    m_end = 0;
}

// Creates a data set by name (sgShaderManager, 0x00172018).
// PON_TEST: args=ptr ret=ptr stub=0x00115F0F:{0|0x00023ECD}
PON_FUNC(0x001160AB) suDataSet* suDataSetManager::CreateDataSet(const DkString& name) {
    suDataSetCreateFn create = GetDataSetCreator(name);
    if (create)
        return create();
    return NULL;
}

// The std::string constructors start with the inline _Tidy() (not built):
// capacity of the short buffer, empty contents.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001160BE) DkString::DkString(const DkString& other) {
    m_res = BUF_SIZE - 1;
    _Eos(0);
    assign(other, 0, npos);
}

// PON_TEST: conv=thiscall args=str:abc|hello|0123456789abcdefghij ret=ptr
PON_FUNC(0x001160E4) DkString& DkString::assign(const char* s) {
    return assign(s, strlen(s));
}

// The map's value_type (pair<const std::string, suDataSetRecord*>) copy constructor.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00116101) DataSetMapValue::DataSetMapValue(const DataSetMapValue& other)
    : first(other.first), second(other.second) {}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0011611C) std::logic_error::logic_error(const DkString& message) : m_str(message) {}

// 0x00116158: length_error's deleting destructor (compiler-generated).

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00116174) std::length_error::~length_error() {
    ;
}

// 0x0011617F: out_of_range's deleting destructor (compiler-generated).

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0011619B) std::out_of_range::~out_of_range() {
    ;
}

// PON_TEST: conv=thiscall args=str:abc|hello|0123456789abcdefghij ret=ptr
PON_FUNC(0x001161A6) DkString::DkString(const char* s) {
    m_res = BUF_SIZE - 1;
    _Eos(0);
    assign(s);
}

// vector<T>::_Xlen() (shared by both vector instances; the second name is mapped
// in config/symbols.d/SU_DataSet.tsv). _CxxThrowException never returns: the
// run ends at that call (config/noreturn.tsv), and the original's `int3` after
// it cannot run.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001161C8) void DataSetRegVector::_Xlen() const {
    DkThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

// The copy constructors (referenced by the throw information).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00116208) std::logic_error::logic_error(const logic_error& other) : exception(other), m_str(other.m_str) {}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0011624B) std::length_error::length_error(const length_error& other) : logic_error(other) {}

// vector<entries>::_Insert_n(where, count, value). The value is copied first
// (it may be an element). The size and capacity instances run for real; the
// grow path takes the stubbed allocation 0x4C000000. Before freeing the old
// array MSVC loops over it without doing anything (trivial destructors), so the
// fixtures keep first <= last.
// PON_TEST: conv=thiscall ret=void seeds=512 execute=0x00168CAE,0x00168CC1 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000008|0x4D000018}
// PON_TEST: poke=0x4F00010C:{0x4D000010|0x4D000040|0x40000000}
// PON_TEST: args={0x4D000000|0x4D000008},{0|1|2|3|0x1FFFFFFF|0xFFFFFFF0},ptr
PON_FUNC(0x00116263) void DataSetRegVector::_Insert_n(DataSetRegIter where, u32 count, const DataSetRegEntry& value) {
    DataSetRegEntry tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        DataSetRegEntry* newVec = (DataSetRegEntry*)::operator new(cap * sizeof(DataSetRegEntry));
        // try: (catch block 0x0011636E frees newVec and rethrows)
        DataSetRegEntry* ptr = Dk_Uninitialized_copy(m_first, where.m_ptr, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        Dk_Uninitialized_copy(where.m_ptr, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where.m_ptr) < count) {
        // the new elements reach past the old end
        Dk_Uninitialized_copy(where.m_ptr, m_last, where.m_ptr + count, m_alval);
        _Ufill(m_last, count - (m_last - where.m_ptr), tmp);
        m_last += count;
        Dk_fill(where.m_ptr, m_last - count, tmp);
    } else {
        DataSetRegEntry* oldEnd = m_last;
        m_last = Dk_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        Dk_copy_backward(where.m_ptr, oldEnd - count, oldEnd);
        Dk_fill(where.m_ptr, where.m_ptr + count, tmp);
    }
}

// ---- std::map: erase(where) ------------------------------------------------------------------------
static inline DataSetMapNode* DkMin(DataSetMapNode* node) {
    while (!node->left->isnil)
        node = node->left;
    return node;
}
static inline DataSetMapNode* DkMax(DataSetMapNode* node) {
    while (!node->right->isnil)
        node = node->right;
    return node;
}

// Unlinks the node, rebalances the red-black tree, frees the node and returns
// its successor. Erasing end() throws out_of_range (stubbed here, so the test
// runs on as the original's code does).
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=treemap args=ptr,use=treenode
PON_FUNC(0x00116428) DataSetMapIter* DataSetMap::erase(DataSetMapIter* ret, DataSetMapIter where) {
    DataSetMapNode* erased = where.m_node;
    if (erased->isnil)
        DkThrow<std::out_of_range>("invalid map/set<T> iterator", &g_throwInfo_out_of_range);
    where._Inc();

    DataSetMapNode* fix;         // the node taking the erased node's place
    DataSetMapNode* fixParent;
    DataSetMapNode* node = erased;
    if (node->left->isnil)
        fix = node->right;
    else if (node->right->isnil)
        fix = node->left;
    else {
        node = where.m_node;     // two children: splice in the successor
        fix = node->right;
    }

    if (node == erased) {        // at most one child
        fixParent = erased->parent;
        if (!fix->isnil)
            fix->parent = fixParent;
        if (m_head->parent == erased)
            m_head->parent = fix;
        else if (fixParent->left == erased)
            fixParent->left = fix;
        else
            fixParent->right = fix;
        if (m_head->left == erased)
            m_head->left = fix->isnil ? fixParent : DkMin(fix);
        if (m_head->right == erased)
            m_head->right = fix->isnil ? fixParent : DkMax(fix);
    } else {                     // the successor takes the erased node's place
        erased->left->parent = node;
        node->left = erased->left;
        if (node == erased->right)
            fixParent = node;
        else {
            fixParent = node->parent;
            if (!fix->isnil)
                fix->parent = fixParent;
            fixParent->left = fix;
            node->right = erased->right;
            erased->right->parent = node;
        }
        if (m_head->parent == erased)
            m_head->parent = node;
        else if (erased->parent->left == erased)
            erased->parent->left = node;
        else
            erased->parent->right = node;
        node->parent = erased->parent;
        char color = node->color;
        node->color = erased->color;
        erased->color = color;
    }

    if (erased->color == DK_BLACK) {   // a black node is gone: rebalance
        for (; fix != m_head->parent && fix->color == DK_BLACK; fix = fixParent, fixParent = fix->parent) {
            if (fix == fixParent->left) {
                DataSetMapNode* sibling = fixParent->right;
                if (sibling->color == DK_RED) {
                    sibling->color = DK_BLACK;
                    fixParent->color = DK_RED;
                    _Lrotate(fixParent);
                    sibling = fixParent->right;
                }
                if (sibling->isnil) {
                    // (cannot happen in a valid tree) climb
                } else if (sibling->left->color == DK_BLACK && sibling->right->color == DK_BLACK) {
                    sibling->color = DK_RED;
                } else {
                    if (sibling->right->color == DK_BLACK) {
                        sibling->left->color = DK_BLACK;
                        sibling->color = DK_RED;
                        _Rrotate(sibling);
                        sibling = fixParent->right;
                    }
                    sibling->color = fixParent->color;
                    fixParent->color = DK_BLACK;
                    sibling->right->color = DK_BLACK;
                    _Lrotate(fixParent);
                    break;
                }
            } else {
                DataSetMapNode* sibling = fixParent->left;
                if (sibling->color == DK_RED) {
                    sibling->color = DK_BLACK;
                    fixParent->color = DK_RED;
                    _Rrotate(fixParent);
                    sibling = fixParent->left;
                }
                if (sibling->isnil) {
                    // (cannot happen in a valid tree) climb
                } else if (sibling->right->color == DK_BLACK && sibling->left->color == DK_BLACK) {
                    sibling->color = DK_RED;
                } else {
                    if (sibling->left->color == DK_BLACK) {
                        sibling->right->color = DK_BLACK;
                        sibling->color = DK_RED;
                        _Lrotate(sibling);
                        sibling = fixParent->left;
                    }
                    sibling->color = fixParent->color;
                    fixParent->color = DK_BLACK;
                    sibling->left->color = DK_BLACK;
                    _Rrotate(fixParent);
                    break;
                }
            }
        }
        fix->color = DK_BLACK;
    }

    erased->value.~DataSetMapValue();   // the allocator's destroy
    ::operator delete(erased);
    if (0 < m_size)
        --m_size;
    *ret = where;
    return ret;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001166B9) std::out_of_range::out_of_range(const out_of_range& other) : logic_error(other) {}

// ---- std::map nodes ------------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr
PON_FUNC(0x001166D1) DataSetMapNode::DataSetMapNode(DataSetMapNode* l, DataSetMapNode* p, DataSetMapNode* r,
                                                    const DataSetMapValue& v, char c)
    : left(l), parent(p), right(r), value(v), color(c), isnil(0) {}

// vector<entries>::reserve(count).
// PON_TEST: conv=thiscall ret=void seeds=256 execute=0x00168CAE,0x00168CC1 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000008|0x4D000018}
// PON_TEST: poke=0x4F00010C:{0x4D000018|0x4D000040} args={0|1|3|5|8|0x20000000}
PON_FUNC(0x00116704) void DataSetRegVector::reserve(u32 count) {
    if (max_size() < count)
        _Xlen();
    if (capacity() < count) {
        DataSetRegEntry* ptr = (DataSetRegEntry*)::operator new(count * sizeof(DataSetRegEntry));
        // try: (catch block 0x0011679F frees ptr and rethrows)
        Dk_Uninitialized_copy(m_first, m_last, ptr, m_alval);
        u32 n = size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = ptr + count;
        m_last = ptr + n;
        m_first = ptr;
    }
}

// Frees a subtree (recursively on the right, iteratively on the left).
// PON_TEST: conv=thiscall ret=void use=tree args={0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000700}
PON_FUNC(0x001167B2) void DataSetMap::_Erase(DataSetMapNode* root) {
    for (DataSetMapNode* node = root; !node->isnil; root = node) {
        _Erase(node->right);
        node = node->left;
        root->DestroyValue();
        ::operator delete(root);
    }
}

// vector<entries>::insert(where, value): returns an iterator to the new element.
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000008|0x4D000010},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000008} stub=0x00168CAE:{0|1|3}
PON_FUNC(0x001167EB) DataSetRegIter* DataSetRegVector::insert(DataSetRegIter* ret, DataSetRegIter where,
                                                             const DataSetRegEntry& value) {
    u32 off = size() == 0 ? 0 : where.m_ptr - m_first;
    _Insert_n(where, 1, value);
    ret->m_ptr = m_first + off;
    return ret;
}

// vector<suDataSetRecord*>::_Insert_n(where, count, value); std::fill is inline here.
// PON_TEST: conv=thiscall ret=void seeds=512 execute=0x0015E4FC,0x00171A00 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D00000C}
// PON_TEST: poke=0x4F00010C:{0x4D000008|0x4D000020|0x40000000}
// PON_TEST: args={0x4D000000|0x4D000004},{0|1|2|3|0xFFFFFFF0},ptr
PON_FUNC(0x00116828) void DataSetRecordVector::_Insert_n(DataSetRecordIter where, u32 count,
                                                        suDataSetRecord* const& value) {
    suDataSetRecord* tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        suDataSetRecord** newVec = (suDataSetRecord**)::operator new(cap * sizeof(suDataSetRecord*));
        suDataSetRecord** ptr = Dk_Uninitialized_copy(m_first, where.m_ptr, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        Dk_Uninitialized_copy(where.m_ptr, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where.m_ptr) < count) {
        // the new elements reach past the old end
        Dk_Uninitialized_copy(where.m_ptr, m_last, where.m_ptr + count, m_alval);
        _Ufill(m_last, count - (m_last - where.m_ptr), tmp);
        m_last += count;
        suDataSetRecord** end = m_last - count;
        for (suDataSetRecord** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    } else {
        suDataSetRecord** oldEnd = m_last;
        m_last = Dk_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        Dk_copy_backward(where.m_ptr, oldEnd - count, oldEnd);
        suDataSetRecord** end = where.m_ptr + count;
        for (suDataSetRecord** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    }
}

// Allocates and constructs a node (the construction is null-checked).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr stub=0x00046D72:{0|0x4C000000}
PON_FUNC(0x001169A2) DataSetMapNode* DataSetMap::_Buynode(DataSetMapNode* left, DataSetMapNode* parent,
                                                          DataSetMapNode* right, const DataSetMapValue& value,
                                                          char color) {
    DataSetMapNode* node = (DataSetMapNode*)::operator new(sizeof(DataSetMapNode));
    // try: (catch block 0x001169FA frees the node and rethrows)
    // MSVC tests the result (its placement new may return NULL); clang assumes
    // that operator new(size) never returns NULL, so the pointer is laundered.
    __asm__("" : "+r"(node));
    if (node != NULL)
        new (node) DataSetMapNode(left, parent, right, value, color);
    return node;
}

// The instance for the registration vector (non-polymorphic: ~vector inline).
// PON_TEST: args=ptr ret=void poke=0x40000100:{0|0x4D000000}
template <> PON_FUNC(0x00116A0D) void suSafeDelete<DataSetRegVector>(DataSetRegVector*& p) {
    if (p) {
        delete p;
        p = NULL;
    }
}

// The last registration to go frees the entry vector.
// PON_TEST: conv=thiscall ret=void poke=0x0030D434:{1|2|5} poke=0x0030D428:{0|0x4D000000}
PON_FUNC(0x00116A2D) suDataSetRegistration::~suDataSetRegistration() {
    if (--s_count == 0)
        suSafeDelete(s_entries);
}

// ---- std::map: clear / erase(first, last) --------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void use=treemap
PON_FUNC(0x00116A47) void DataSetMap::clear() {
    _Erase(m_head->parent);
    m_head->parent = m_head;
    m_size = 0;
    m_head->left = m_head;
    m_head->right = m_head;
}

// vector<entries>::push_back.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 execute=0x00168CAE,0x00168CC1
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000008} poke=0x4F00010C:{0x4D000008|0x4D000010}
// PON_TEST: stub=0x00115FFC:{0x4D000008|0x4D000010}
PON_FUNC(0x00116A6D) void DataSetRegVector::push_back(const DataSetRegEntry& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        DataSetRegIter ignored;
        DataSetRegIter where = {m_last};
        insert(&ignored, where, value);
    }
}

// vector<suDataSetRecord*>::insert(where, value).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000004|0x4D000010},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000004} stub=0x0015E4FC:{0|1|3}
PON_FUNC(0x00116AAD) DataSetRecordIter* DataSetRecordVector::insert(DataSetRecordIter* ret, DataSetRecordIter where,
                                                                   suDataSetRecord* const& value) {
    u32 off = size() == 0 ? 0 : where.m_ptr - m_first;
    _Insert_n(where, 1, value);
    ret->m_ptr = m_first + off;
    return ret;
}

// erase(first, last): everything is cleared at once. The iterator steps run
// for real over "tree" (unchanged: erase(where) is stubbed); `last` is end()
// or the rightmost node, so the walk always ends.
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=treemap
// PON_TEST: args=ptr,{0x4B000400|0x4B000600|0x4B000200|0x4B000100|0x4B000C00|0x4B000A00},{0x4B000000|0x4B000A00}
PON_FUNC(0x00116AEA) DataSetMapIter* DataSetMap::erase(DataSetMapIter* ret, DataSetMapIter first, DataSetMapIter last) {
    if (first.m_node == m_head->left && last.m_node == m_head) {
        clear();
        ret->m_node = m_head->left;
        return ret;
    }
    while (first.m_node != last.m_node) {
        DataSetMapIter where = first;
        first._Inc();
        DataSetMapIter ignored;
        erase(&ignored, where);
    }
    *ret = first;
    return ret;
}

// ---- std::map::_Insert -----------------------------------------------------------------------------------
// Links a new red node below `where` (left or right) and rebalances. The new
// node (0x4B000D00, stubbed _Buynode) hangs below one of the tree's leaves.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=treemap stub=0x001169A2:0x4B000D00
// PON_TEST: poke=0x4B000D00:0x4B000000 poke=0x4B000D08:0x4B000000 poke=0x4B000D2C:0
// PON_TEST: poke=0x4B000D04:{0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000500|0x4B000B00}
// PON_TEST: poke=0x4F000108:{0|5|0x7FFFFFE}
// PON_TEST: args=ptr,{0|1},{0x4B000000|0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000400|0x4B000A00},ptr
PON_FUNC(0x00116B3D) DataSetMapIter* DataSetMap::_Insert(DataSetMapIter* ret, bool addLeft, DataSetMapNode* where,
                                                         const DataSetMapValue& value) {
    if (max_size() - 1 <= m_size)
        DkThrow<std::length_error>("map/set<T> too long", &g_throwInfo_length_error);
    DataSetMapNode* newNode = _Buynode(m_head, where, m_head, value, DK_RED);
    m_size++;
    if (where == m_head) {       // first node
        m_head->parent = newNode;
        m_head->left = newNode;
        m_head->right = newNode;
    } else if (addLeft) {
        where->left = newNode;
        if (where == m_head->left)
            m_head->left = newNode;
    } else {
        where->right = newNode;
        if (where == m_head->right)
            m_head->right = newNode;
    }

    for (DataSetMapNode* node = newNode; node->parent->color == DK_RED;) {
        if (node->parent == node->parent->parent->left) {
            DataSetMapNode* uncle = node->parent->parent->right;
            if (uncle->color == DK_RED) {
                node->parent->color = DK_BLACK;
                uncle->color = DK_BLACK;
                node->parent->parent->color = DK_RED;
                node = node->parent->parent;
            } else {
                if (node == node->parent->right) {
                    node = node->parent;
                    _Lrotate(node);
                }
                node->parent->color = DK_BLACK;
                node->parent->parent->color = DK_RED;
                _Rrotate(node->parent->parent);
            }
        } else {
            DataSetMapNode* uncle = node->parent->parent->left;
            if (uncle->color == DK_RED) {
                node->parent->color = DK_BLACK;
                uncle->color = DK_BLACK;
                node->parent->parent->color = DK_RED;
                node = node->parent->parent;
            } else {
                if (node == node->parent->left) {
                    node = node->parent;
                    _Rrotate(node);
                }
                node->parent->color = DK_BLACK;
                node->parent->parent->color = DK_RED;
                _Lrotate(node->parent->parent);
            }
        }
    }
    m_head->parent->color = DK_BLACK;   // the root is black
    ret->m_node = newNode;
    return ret;
}

// ---- suDataSetRegistration ----------------------------------------------------------------
// Appends {name, create} to the registration list, allocating it (room for
// 0x80 entries) on the first registration.
// PON_TEST: conv=thiscall args=str:sgCameraDataSet|sgShader,int ret=ptr seeds=128
// PON_TEST: poke=0x0030D434:{0|0|1|5} poke=0x0030D428:0x4D000000 stub=0x00046D5B:{0|0x4C000000|0x4C000000}
PON_FUNC(0x00116CA4) suDataSetRegistration::suDataSetRegistration(const char* name, suDataSetCreateFn create) {
    if (s_count == 0) {
        s_entries = new (SU_DATASET_FILE, 0x230) DataSetRegVector;
        KEEP_NULL_CHECK();
        s_entries->reserve(0x80);
    }
    s_count++;
    s_entries->push_back(DataSetRegEntry(name, create));
    RimTrace("suDataSetRegistration() - Registered data set: %s\n", name);
}

// ---- std::vector<suDataSetRecord*> --------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 execute=0x0015E4FC,0x00171A00,0x00115E2E
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D000008}
// PON_TEST: poke=0x4F00010C:{0x4D000004|0x4D000008|0x4D000010} poke=0x40000100:{0x4C000000|0x4C000100}
PON_FUNC(0x00116D5D) void DataSetRecordVector::push_back(suDataSetRecord* const& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        DataSetRecordIter ignored;
        insert(&ignored, end(), value);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=void
PON_FUNC(0x00116D9D) void DataSetRecordVector::swap(DataSetRecordVector& other) {
    suDataSetRecord** t = m_first;
    m_first = other.m_first;
    other.m_first = t;
    t = m_last;
    m_last = other.m_last;
    other.m_last = t;
    t = m_end;
    m_end = other.m_end;
    other.m_end = t;
}

// ---- std::map<std::string, suDataSetRecord*> ------------------------------------------------
// PON_TEST: conv=thiscall ret=void use=map
PON_FUNC(0x00116DCA) void DataSetMap::_Tidy() {
    DataSetMapIter ignored;
    erase(&ignored, begin(), DataSetMapIter{m_head});
    operator delete(m_head);
    m_head = NULL;
    m_size = 0;
}

// insert(value): pair<iterator, bool>; an equal key is not inserted again.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=256 use=map use=cmp use=key1
PON_FUNC(0x00116DF5) DataSetMapPairIb* DataSetMap::insert(DataSetMapPairIb* ret, const DataSetMapValue& value) {
    DataSetMapNode* tryNode = m_head->parent;
    DataSetMapNode* whereNode = m_head;
    bool addLeft = true;
    while (!tryNode->isnil) {
        whereNode = tryNode;
        addLeft = comp(value.first, tryNode->value.first);
        tryNode = addLeft ? tryNode->left : tryNode->right;
    }
    DataSetMapIter where = {whereNode};
    DataSetMapIter inserted;
    if (addLeft) {
        if (where.m_node == m_head->left) {   // begin()
            ret->first = *_Insert(&inserted, true, whereNode, value);
            ret->second = true;
            return ret;
        }
        where._Dec();
    }
    if (comp(where.m_node->value.first, value.first)) {
        ret->first = *_Insert(&inserted, addLeft, whereNode, value);
        ret->second = true;
        return ret;
    }
    ret->first = where;
    ret->second = false;
    return ret;
}

// insert(hint, value): uses the hint when the value belongs right next to it.
// PON_TEST: conv=thiscall args=ptr,{0x4E000000|0x4E000100|0x4E000200|0x4E000300},ptr ret=ptr seeds=512
// PON_TEST: use=map use=cmp use=key2
PON_FUNC(0x00116F1B) DataSetMapIter* DataSetMap::insert(DataSetMapIter* ret, DataSetMapIter where,
                                                       const DataSetMapValue& value) {
    DataSetMapIter next;
    if (m_size == 0) {
        _Insert(ret, true, m_head, value);
        return ret;
    }
    if (where.m_node == m_head->left) {   // begin()
        if (comp(value.first, where.m_node->value.first)) {
            _Insert(ret, true, where.m_node, value);
            return ret;
        }
    } else if (where.m_node == m_head) {   // end()
        if (comp(m_head->right->value.first, value.first)) {
            _Insert(ret, false, m_head->right, value);
            return ret;
        }
    } else if (comp(value.first, where.m_node->value.first) &&
               (next = where, next._Dec(), comp(next.m_node->value.first, value.first))) {
        if (next.m_node->right->isnil)
            _Insert(ret, false, next.m_node, value);
        else
            _Insert(ret, true, where.m_node, value);
        return ret;
    } else if (comp(where.m_node->value.first, value.first) &&
               ((next = where, next._Inc(), next.m_node == m_head) ||
                comp(value.first, next.m_node->value.first))) {
        if (where.m_node->right->isnil)
            _Insert(ret, false, where.m_node, value);
        else
            _Insert(ret, true, next.m_node, value);
        return ret;
    }
    DataSetMapPairIb result;
    *ret = insert(&result, value)->first;
    return ret;
}

// ~map
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00117046) DataSetMap::~DataSetMap() {
    _Tidy();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00117067) DataSetMap::DataSetMap() {
    _Init();
}

// operator[]: inserts {key, NULL} when the key is missing.
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=256 use=map use=cmp use=key0 execute=0x00171AA4
// PON_TEST: stub=0x00116F1B:0x40300100 poke=0x40300100:{0x4E000200|0x4E000300}
PON_FUNC(0x00117073) suDataSetRecord*& DataSetMap::operator[](const DkString& key) {
    DataSetMapIter where = {_Lbound(key)};
    if (where.m_node == m_head || comp(key, where.m_node->value.first)) {
        DataSetMapIter inserted;
        where = *insert(&inserted, where, DataSetMapValue(key, NULL));
    }
    return where.m_node->value.second;
}

// ---- suDataSetManager -------------------------------------------------------------------
// Deletes every record (and with it its data set) and empties both indexes.
// The records' fake vftable (0x4C000000) points slot 0 at a harmless
// `ret 4` function (suDataSetRecord's constructor) so that the deletions,
// run for real, leave a visible trace in the record.
// PON_TEST: conv=thiscall ret=void seeds=128 use=nodes execute=0x00171A13,0x00114D44,0x00116D9D
// PON_TEST: poke=0x0030D454:0x4E000000 poke=0x4E000000:{0x4E000100|0x4E000100|0x4E000000} poke=0x4E000228:{0|0x4D000200}
// PON_TEST: poke=0x4D000100:0x4C000000 poke=0x4D000200:0x4C000000 poke=0x4D000300:0x4C000000 poke=0x4C000000:0x00114CA7
// PON_TEST: poke=0x0030D560:{0|0x49000000} poke=0x0030D564:{0x49000000|0x49000008} poke=0x0030D568:0x49000010
PON_FUNC(0x00116E96) suDataSetManager::~suDataSetManager() {
    s_instance = NULL;
    for (DataSetMapIter it = s_dataSets.begin(); it.m_node != s_dataSets.m_head; it._Inc()) {
        suDataSetRecord* record = it.m_node->value.second;
        suSafeDelete(record);
    }
    s_dataSets.clear();
    DataSetRecordVector().swap(s_records);
}

// Builds a record and a data set for every registration.
// PON_TEST: conv=thiscall ret=ptr seeds=128 execute=0x00114CA7
// PON_TEST: poke=0x0030D428:0x4D000000 poke=0x4D000004:0x4D000100 poke=0x4D000008:{0x4D000100|0x4D000108|0x4D000110}
// PON_TEST: poke=0x4D000100:0x4D000200 poke=0x4D000104:0x00115B5A poke=0x4D000108:0x4D000300 poke=0x4D00010C:0x00115BA1
// PON_TEST: poke=0x4D000200:0x61616161 poke=0x4D000204:0 poke=0x4D000300:0x62626262 poke=0x4D000304:0
// PON_TEST: stub=0x00046D5B:{0|0x4C000000|0x4C000000|0x4C000000} stub=0x00117073:0x4B000000
// PON_TEST: stub=0x00115B5A:0x4A000000 stub=0x00115BA1:0x4A000100 poke=0x4A000000:0x002AD364 poke=0x4A000100:0x002AEA8C
// PON_TEST: poke=0x0030D560:{0|0x49000000} poke=0x0030D564:{0x49000000|0x49000008}
PON_FUNC(0x001170E9) suDataSetManager::suDataSetManager() {
    s_instance = this;
    for (DataSetRegEntry* it = suDataSetRegistration::s_entries->m_first;
         it != suDataSetRegistration::s_entries->m_last; it++) {
        const char* name = it->name;
        s_current = new (SU_DATASET_FILE, 0x7F) suDataSetRecord(name);
        s_current->m_create = it->create;
        s_dataSets[DkString(name)] = s_current;
        // s_records.size(), inlined here
        s_current->m_index = s_records.m_first ? s_records.m_last - s_records.m_first : 0;
        s_records.push_back(s_current);
        s_current->m_dataSet = it->create();
        s_current->m_dataSet->vf01();
        s_current = NULL;
    }
}

// Creates the manager; its constructor publishes it in s_instance.
// PON_TEST: ret=void stub=0x00046D5B:{0|0x4C000000}
PON_FUNC(0x001171ED) void suDataSetManager::Create() {
    new (SU_DATASET_FILE, 0x58) suDataSetManager;
}
