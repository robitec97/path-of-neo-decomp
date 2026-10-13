// SG_Shader.cpp - the shader base class and the shader manager
// (Z:\M3\Code\SG\Shaders\SG_Shader.cpp, 0x00171943-0x00172A68).
//
// In link order: sgShader's constructor, the manager's creation, the pixel
// shader override, the library instances of the manager's containers
// (vector<sgShaderRecord*>, map<std::string, sgShaderRecord*>; several of
// them shared with SU_DataSet.cpp through identical-code folding), the
// manager's methods and its registration functions. Preceded by
// SG_WeatherSystem.cpp (sgWeatherSystem::Draw ends at 0x00171942), followed
// by the Xbox manager (SG_ShaderManager_Xbox.cpp, from 0x00172A69).
// See SG_Shader.h and docs/findings/SG_Shader.md.
#include "SG/Shaders/SG_Shader.h"

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderPrograms.h"
#include "SU/DkStdexcept.h"
#include "unknown/RimTrace.h"

#define SG_SHADER_FILE "Z:\\M3\\Code\\SG\\Shaders\\SG_Shader.cpp"   // __FILE__ of the original

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)
// The library's allocator uses the untracked operator new(size) (0x00046D72, SXAlloc.cpp).

// Placement new (constructs in given storage; no allocation).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// MSVC 7.1 keeps the null check of a new-expression whose result is then used;
// clang would delete it. A compiler barrier (forcing a reload) prevents that.
#define KEEP_NULL_CHECK() __asm__ volatile("" ::: "memory")

// `throw E(message)` as MSVC emits it (see SU_DataSet.cpp).
template <class E>
__forceinline void DkThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// ---- externals ------------------------------------------------------------------------
PON_REF(0x0015E4FC, &ShaderRecordVector::size);
PON_REF(0x00115E2E, &ShaderRecordVector::_Ufill);
PON_REF(0x0011608C, &ShaderRecordVector::_Tidy);
PON_REF(0x0016D56B, static_cast<sgShaderRecord** (*)(sgShaderRecord**, sgShaderRecord**, sgShaderRecord**,
                                                     DkAllocator&)>(&Dk_Uninitialized_copy));
PON_REF(0x00150CEE, static_cast<sgShaderRecord** (*)(sgShaderRecord**, sgShaderRecord**, sgShaderRecord**,
                                                     DkNonscalarPtrTag)>(&Dk_Copy_backward_opt));
PON_REF(0x00114D05, &ShaderMapIter::_Dec);
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);
PON_REF(0x002C62E0, &g_throwInfo_out_of_range);
// ShaderMapNode's constructor and ShaderMapValue's copy constructor (shared
// instances) and DkString() are mapped in config/symbols.d/SG_Shader.tsv.

// The device's screen shader switch (SG_GraphicsDevice.cpp): stores the flag at
// 0x002E1494 and, when set, binds sgShader_Screen's vertex shader. Called on
// the device pointer 0x0032C568 (name descriptive).
class sgGraphicsDevice_0032C568 {
public:
    void SetScreenShader_00160E6C(u8 enable);
};
PON_REF(0x00160E6C, &sgGraphicsDevice_0032C568::SetScreenShader_00160E6C);
extern sgGraphicsDevice_0032C568* g_sgDevice_0032C568;
PON_REF(0x0032C568, &g_sgDevice_0032C568);

extern "C" void __stdcall D3DDevice_SetPixelShader(u32 handle);   // XDK (D3D8)
PON_REF(0x0021D370, &D3DDevice_SetPixelShader);

// Deletes a block and clears the pointer (an suSafeDelete instance of another file).
void sgSafeDelete_0016A70A(void*& p);
PON_REF(0x0016A70A, &sgSafeDelete_0016A70A);

// The screen shader programs (SG_Shader_Screen.cpp, see SG_ShaderPrograms.h).
PON_REF(0x002E2308, &g_sgShader_Screen_id);
PON_REF(0x002E2340, &g_sgShader_Filter_id);
// sgShader_Unlit's program id (lit / unlit shader file).
extern u32 g_sgShader_Unlit_id;
PON_REF(0x002E2018, &g_sgShader_Unlit_id);

// ---- data ------------------------------------------------------------------------------
// The group word of the stand-alone shaders (each shader file has one; 1).
PON_DATA(0x002E1CC4) s32 g_sgShaderGroup_002E1CC4 = 1;
PON_DATA(0x0036788C) sgShaderManager* sgShaderManager::s_instance;

// ---- test fixtures ------------------------------------------------------------------------
// The map fixtures are SU_DataSet.cpp's (same layout and key order):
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
// PON_FIXTURE key0: poke=0x40000118:15 poke=0x40000104:{0x68706C61|0x41544542|0x746C6564|0x6174657A|0x62|0x6D6D6167|0x616161}
// PON_FIXTURE key0: poke=0x40000108:{0x61|0}
// PON_FIXTURE key1: poke=0x40100118:15 poke=0x40100104:{0x68706C61|0x41544542|0x746C6564|0x6174657A|0x62|0x6D6D6167|0x616161}
// PON_FIXTURE key1: poke=0x40100108:{0x61|0}
// PON_FIXTURE key2: poke=0x40200118:15 poke=0x40200104:{0x68706C61|0x41544542|0x746C6564|0x6174657A|0x62|0x6D6D6167|0x616161}
// PON_FIXTURE key2: poke=0x40200108:{0x61|0}
//
// "tree": a binary search tree of 13 nodes at 0x4B000000 (head), node n at
// 0x4B000n00, colours picked per seed, so that erasing or inserting at
// different nodes takes every branch of the red-black fix-ups. In key order:
// L(4) R2(6) R1(5) P(2) X(1) S1(8) S(7) S2(9) Y(3) Q1(B) Q2(C) Q3(E) M(A).
//              X
//         P          Y
//       L         S     M
//         R1    S1 S2  Q1
//       R2               Q2
//                          Q3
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
// PON_FIXTURE treemap: use=tree poke=0x4F000104:0x4B000000 poke=0x4F000108:{0|12} execute=0x00171A13,0x00171ADD,0x00171B1F
// PON_FIXTURE treenode: {0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000500|0x4B000600|0x4B000700|0x4B000800|0x4B000900|0x4B000A00|0x4B000B00|0x4B000C00|0x4B000E00}
//
// "mgr": the manager (`this`, also the global) with three records
// (0x4C000000, 0x4C000100, 0x4C000200) in its vector (0x4D000000); record 1 is
// stand-alone; their class names are "alpha" (short buffer), a heap string
// "beta" (0x4A000000) and "gamma"; their group words 0x4B000000 / 0x4B000004.
// PON_FIXTURE mgr: poke=0x0036788C:0x4F000100 poke=0x4F000100:0x002AEBE0
// PON_FIXTURE mgr: poke=0x4F000108:0x4D000000 poke=0x4F00010C:0x4D00000C poke=0x4F000110:0x4D000010
// PON_FIXTURE mgr: poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C000100 poke=0x4D000008:0x4C000200
// PON_FIXTURE mgr: poke=0x4C000000:0x4B000000 poke=0x4C000004:0 poke=0x4C00000C:0x68706C61 poke=0x4C000010:0x61
// PON_FIXTURE mgr: poke=0x4C00001C:5 poke=0x4C000020:15 poke=0x4C000064:0
// PON_FIXTURE mgr: poke=0x4C000100:0x4B000004 poke=0x4C000104:1 poke=0x4C00010C:0x4A000000 poke=0x4A000000:0x61746562
// PON_FIXTURE mgr: poke=0x4A000004:0 poke=0x4C00011C:4 poke=0x4C000120:0x1F poke=0x4C000164:{0|1}
// PON_FIXTURE mgr: poke=0x4C000200:0x4B000000 poke=0x4C000204:2 poke=0x4C00020C:0x6D6D6167 poke=0x4C000210:0x61
// PON_FIXTURE mgr: poke=0x4C00021C:5 poke=0x4C000220:15 poke=0x4C000264:0

// ==== sgShader ===========================================================================
// The base of every shader (a data set): id 0xFFFFB000 until GetShader sets it.
// Slot 0 of the vftable is poked so that a wrong vftable would differ.
// PON_TEST: conv=thiscall ret=ptr poke=0x002AEA8C:0x5A5A5A5A
PON_FUNC(0x00171943) sgShader::sgShader() : m_08(0xFFFFB000), m_0C(0) {}

// ==== the manager's creation ================================================================
// PON_TEST: ret=void stub=0x00046D5B:{0|0x4C000000}
PON_FUNC(0x00171960) void sgShaderManager::Create() {
    s_instance = new (SG_SHADER_FILE, 0x61) sgShaderManager_Xbox;
}

// Slot 6: clears the record's group word.
// PON_TEST: conv=thiscall args={0|1|2|0xFFEEFFEE} ret=void poke=0x4F000100:0x002AEB84
PON_FUNC(0x001719A0) void sgShaderManager::ResetGroup(u32 id) {
    SetGroup(id, 0);
}

// ==== sgPixelShaderOverride =================================================================
// Ends the override: switches the device's screen shader on again and binds the
// screen, filter and screen vertex shaders.
// PON_TEST: conv=thiscall ret=void poke=0x0032C568:0x4D000000 poke=0x003282D8:0x4D000100
// PON_TEST: poke=0x4D000100:0x002AD89C poke=0x002E2308:{0|5} poke=0x002E2340:{3|0xFFFFB000}
PON_FUNC(0x001719AE) sgPixelShaderOverride::~sgPixelShaderOverride() {
    g_sgDevice_0032C568->SetScreenShader_00160E6C(1);
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    device->SetVertexShader(g_sgShader_Screen_id, 0);
    device->SetVertexShader(g_sgShader_Filter_id, 0);
    device->SetVertexShader(g_sgShader_Screen_id, 0);
}

// ==== the library instances (1) ===============================================================
// vector<T*>::capacity() (shared by every pointer vector).
// PON_TEST: conv=thiscall ret=int poke=0x4F000104:{0|0x4D000000} poke=0x4F00010C:{0x4D000000|0x4D000010|0x4D000400}
PON_FUNC(0x00171A00) u32 ShaderRecordVector::capacity() const {
    return m_first == 0 ? 0 : m_end - m_first;
}

// map iterator: operator++ (`this` is an iterator on a node of "tree").
// PON_TEST: conv=thiscall ret=void seeds=128 use=tree poke=0x4F000100:use=treenode
PON_FUNC(0x00171A13) void ShaderMapIter::_Inc() {
    if (m_node->isnil)
        return;   // end() stays
    if (!m_node->right->isnil) {
        ShaderMapNode* node = m_node->right;   // the smallest node of the right subtree
        while (!node->left->isnil)
            node = node->left;
        m_node = node;
    } else {
        ShaderMapNode* parent;   // climb while coming from a right child
        while (!(parent = m_node->parent)->isnil && m_node == parent->right)
            m_node = parent;
        m_node = parent;
    }
}

// Slot 3: the number of registered programs.
// PON_TEST: conv=thiscall ret=int poke=0x0036788C:{0x4F000100|0x4E000000}
PON_FUNC(0x00171A49) u32 sgShaderManager::GetShaderCount() {
    return s_instance->m_records.size();
}

// Binds the record's pixel shader and switches the device's screen shader off.
// The manager (0x4E000000, Xbox vftable) is not `this`: the constructor's vptr
// store would otherwise replace the manager's vftable.
// PON_TEST: conv=thiscall args={0|3|0xFFEEFFEE} ret=ptr poke=0x0032C568:0x4D000000
// PON_TEST: poke=0x0036788C:0x4E000000 poke=0x4E000000:0x002AEBE0 stub=0x00172BB1:{0|0x12345678}
PON_FUNC(0x00171A57) sgPixelShaderOverride::sgPixelShaderOverride(u32 id) {
    g_sgDevice_0032C568->SetScreenShader_00160E6C(0);
    D3DDevice_SetPixelShader(static_cast<sgShaderManager_Xbox*>(sgShaderManager::s_instance)->GetPixelShader(id));
}

// 0x00171A88: sgPixelShaderOverride's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_Shader.tsv).

// map::_Lbound(key): the first node whose key is not less than `key`.
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=256 use=map use=key0 execute=0x00114857
PON_FUNC(0x00171AA4) ShaderMapNode* ShaderMap::_Lbound(const DkString& key) const {
    ShaderMapNode* node = m_head->parent;
    ShaderMapNode* where = m_head;
    while (!node->isnil) {
        if (comp(node->value.first, key)) {
            node = node->right;
        } else {
            where = node;
            node = node->left;
        }
    }
    return where;
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=treemap args={0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000700|0x4B000A00|0x4B000B00|0x4B000C00}
PON_FUNC(0x00171ADD) void ShaderMap::_Lrotate(ShaderMapNode* where) {
    ShaderMapNode* node = where->right;
    where->right = node->left;
    if (!node->left->isnil)
        node->left->parent = where;
    node->parent = where->parent;
    if (where == m_head->parent)
        m_head->parent = node;
    else if (where == where->parent->left)
        where->parent->left = node;
    else
        where->parent->right = node;
    node->left = where;
    where->parent = node;
}

// PON_TEST: conv=thiscall ret=void seeds=256 use=treemap args={0x4B000100|0x4B000200|0x4B000300|0x4B000500|0x4B000700|0x4B000A00|0x4B000B00}
PON_FUNC(0x00171B1F) void ShaderMap::_Rrotate(ShaderMapNode* where) {
    ShaderMapNode* node = where->left;
    where->left = node->right;
    if (!node->right->isnil)
        node->right->parent = where;
    node->parent = where->parent;
    if (where == m_head->parent)
        m_head->parent = node;
    else if (where == where->parent->right)
        where->parent->right = node;
    else
        where->parent->left = node;
    node->right = where;
    where->parent = node;
}

// std::copy_backward for pointers: the tag argument is an empty struct passed by
// value, never initialised (its stack word is not compared).
// PON_TEST: args=ptr,ptr,ptr ret=ptr argmask=0x00150CEE:3:0
PON_FUNC(0x00171B63) sgShaderRecord** Dk_copy_backward(sgShaderRecord** first, sgShaderRecord** last,
                                                       sgShaderRecord** dest) {
    return Dk_Copy_backward_opt(first, last, dest, DkNonscalarPtrTag());
}

// The head node: links NULL (each constructed with a null-checked placement
// new), black, not nil (_Init sets that).
// PON_TEST: conv=thiscall ret=ptr stub=0x00046D72:{0|0x4C000000}
PON_FUNC(0x00171B7D) ShaderMapNode* ShaderMap::_Buynode() {
    ShaderMapNode* node = (ShaderMapNode*)::operator new(sizeof(ShaderMapNode));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes new(size) is never NULL
    if (node != NULL)
        node->left = NULL;
    node->parent = NULL;
    node->right = NULL;
    node->color = DK_BLACK;
    node->isnil = 0;
    return node;
}

// map::find(key): end() unless the key is there.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=256 use=map use=cmp use=key1 execute=0x00171AA4
PON_FUNC(0x00171BA7) ShaderMapIter* ShaderMap::find(ShaderMapIter* ret, const DkString& key) {
    ShaderMapIter where = {_Lbound(key)};
    if (where.m_node == m_head || comp(key, where.m_node->value.first))
        ret->m_node = m_head;
    else
        *ret = where;
    return ret;
}

// The out-of-line std::string destructor; only EH unwind funclets call it.
struct DkStringOutOfLine : DkString {
    ~DkStringOutOfLine();
};
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00171BEA) DkStringOutOfLine::~DkStringOutOfLine() {}

// The map's constructor: an empty tree (the head is its own root and ends).
// PON_TEST: conv=thiscall ret=void stub=0x00171B7D:0x4C000000
PON_FUNC(0x00171BF4) void ShaderMap::_Init() {
    m_head = _Buynode();
    m_head->isnil = 1;
    m_head->parent = m_head;
    m_head->left = m_head;
    m_head->right = m_head;
    m_size = 0;
}

// The allocator's destroy for a node's value.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00171C19) void ShaderMapNode::DestroyValue() {
    value.~ShaderMapValue();
}

// ==== the shader record =======================================================================
// PON_TEST: conv=thiscall args=int,ptr ret=ptr
PON_FUNC(0x00171C26) sgShaderRecord::sgShaderRecord(u32 id, s32* group)
    : m_group(group), m_id(id), m_vertexShader(NULL), m_pixelShader(0), m_standalone(0) {}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00171C5F) sgShaderRecord::~sgShaderRecord() {
    sgSafeDelete_0016A70A(m_vertexShader);
}

// PON_TEST: conv=thiscall args={0|1|2} ret=ptr use=mgr
PON_FUNC(0x00171C92) sgShaderRecord* sgShaderManager::GetRecord(u32 id) {
    return m_records.m_first[id];
}

// ==== the manager's slots ===================================================================
// Slot 1: the shader of a program id (0xFFEEFFEE: sgShader_Unlit); NULL for a
// stand-alone program, else GetShader by class name (both through the vftable).
// The manager's vftable is a fake one whose slots 1 and 2 are other functions
// (the original's slot 1 is this function itself, which the harness would run
// as recursion in the original only).
// PON_TEST: conv=thiscall args={0|1|2|0xFFEEFFEE} ret=ptr seeds=64 use=mgr
// PON_TEST: poke=0x4F000100:0x4A100000 poke=0x4A100004:0x00171D04 poke=0x4A100008:0x00172018
PON_FUNC(0x00171CA1) sgShader* sgShaderManager::GetShaderByID(u32 id) {
    if (id == 0xFFEEFFEE)
        return GetShaderByID(g_sgShader_Unlit_id);
    sgShaderRecord* record = s_instance->m_records.m_first[id];
    if (record->m_standalone)
        return NULL;
    return GetShader(record->m_className.c_str());
}

// Slots 7 and 8: the program's group word.
// PON_TEST: conv=thiscall args={0|1|2},int ret=void use=mgr
PON_FUNC(0x00171CE8) void sgShaderManager::SetGroup(u32 id, s32 value) {
    *s_instance->m_records.m_first[id]->m_group = value;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=int use=mgr
PON_FUNC(0x00171D04) s32 sgShaderManager::GetGroup(u32 id) {
    return *s_instance->m_records.m_first[id]->m_group;
}

// Slot 5: a copy of the program's class name.
// PON_TEST: conv=thiscall args=ptr,{0|1|2} ret=ptr use=mgr
PON_FUNC(0x00171D1C) DkString* sgShaderManager::GetShaderName(DkString* ret, u32 id) {
    new (ret) DkString(s_instance->m_records.m_first[id]->m_className);
    return ret;
}

// ==== the library instances (2) ==================================================================
// vector<T>::_Xlen() (the twin of SU_DataSet.cpp's 0x001161C8): throws
// length_error("vector<T> too long"). _CxxThrowException never returns: the run
// ends at that call (config/noreturn.tsv; the thrown object's vftable is compared,
// config/deref.tsv), and the original's `int3` after it cannot run.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00171D47) void ShaderRecordVector::_Xlen() const {
    DkThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

static inline ShaderMapNode* DkMin(ShaderMapNode* node) {
    while (!node->left->isnil)
        node = node->left;
    return node;
}
static inline ShaderMapNode* DkMax(ShaderMapNode* node) {
    while (!node->right->isnil)
        node = node->right;
    return node;
}

// map::erase(where): unlinks the node, rebalances the red-black tree, frees the
// node and returns its successor. Erasing end() throws out_of_range (stubbed
// here, so the test runs on as the original's code does).
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=treemap args=ptr,use=treenode
PON_FUNC(0x00171D87) ShaderMapIter* ShaderMap::erase(ShaderMapIter* ret, ShaderMapIter where) {
    ShaderMapNode* erased = where.m_node;
    if (erased->isnil)
        DkThrow<std::out_of_range>("invalid map/set<T> iterator", &g_throwInfo_out_of_range);
    where._Inc();

    ShaderMapNode* fix;          // the node taking the erased node's place
    ShaderMapNode* fixParent;
    ShaderMapNode* node = erased;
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
                ShaderMapNode* sibling = fixParent->right;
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
                ShaderMapNode* sibling = fixParent->left;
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

    erased->value.~ShaderMapValue();   // the allocator's destroy
    ::operator delete(erased);
    if (0 < m_size)
        --m_size;
    *ret = where;
    return ret;
}

// ==== the manager's slots (2) ==================================================================
// Slot 2: creates the shader (a data set) by class name and gives it the
// program's id. When the name is not registered, the new data set is left
// as it is and NULL is returned.
// PON_TEST: conv=thiscall args=str:alpha|beta|delta ret=ptr seeds=64 use=mgr
// PON_TEST: stub=0x001160AB:0x49000000 stub=0x00171BA7:this out=0x00171BA7:0:{0x4F000100|0x4E000200}
// PON_TEST: poke=0x4F000118:{0x4F000100|0x4E000000} poke=0x4E000228:0x4C000200
PON_FUNC(0x00172018) sgShader* sgShaderManager::GetShader(const char* name) {
    sgShader* shader = (sgShader*)suDataSetManager::CreateDataSet(DkString(name));
    sgShaderManager* manager = s_instance;
    ShaderMapIter it;
    manager->m_byName.find(&it, DkString(name));
    if (it.m_node == manager->m_byName.m_head) {
        RimTrace("sgShaderManager::GetShader() - shader %s not found\n", name);
        return NULL;
    }
    shader->m_08 = it.m_node->value.second->m_id;
    return shader;
}

// Slot 4: the program id of a class name (0 when it is not registered).
// PON_TEST: conv=thiscall args=str:alpha|beta|delta ret=int seeds=64 use=mgr
// PON_TEST: stub=0x00171BA7:this out=0x00171BA7:0:{0x4F000100|0x4E000200}
// PON_TEST: poke=0x4F000118:{0x4F000100|0x4E000000} poke=0x4E000228:0x4C000200
PON_FUNC(0x001720BD) u32 sgShaderManager::GetShaderID(const char* name) {
    sgShaderManager* manager = s_instance;
    ShaderMapIter it;
    manager->m_byName.find(&it, DkString(name));
    if (it.m_node == manager->m_byName.m_head) {
        RimTrace("sgShaderManager::GetShaderID() - shader %s not found\n", name);
        return 0;
    }
    return it.m_node->value.second->m_id;
}

// ==== the library instances (3) ==================================================================
// map::_Erase: frees a subtree (recursively on the right, iteratively on the left).
// PON_TEST: conv=thiscall ret=void use=tree args={0x4B000000|0x4B000100|0x4B000200|0x4B000300|0x4B000400|0x4B000700}
PON_FUNC(0x0017212D) void ShaderMap::_Erase(ShaderMapNode* root) {
    for (ShaderMapNode* node = root; !node->isnil; root = node) {
        _Erase(node->right);
        node = node->left;
        root->DestroyValue();
        ::operator delete(root);
    }
}

// vector<sgShaderRecord*>::_Insert_n(where, count, value); std::fill is inline here.
// The size and capacity instances run for real; the grow path takes the stubbed
// allocation 0x4C000000.
// PON_TEST: conv=thiscall ret=void seeds=512 execute=0x0015E4FC,0x00171A00 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D00000C}
// PON_TEST: poke=0x4F00010C:{0x4D000008|0x4D000020|0x40000000}
// PON_TEST: args={0x4D000000|0x4D000004},{0|1|2|3|0xFFFFFFF0},ptr
PON_FUNC(0x00172166) void ShaderRecordVector::_Insert_n(ShaderRecordIter where, u32 count,
                                                       sgShaderRecord* const& value) {
    sgShaderRecord* tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        sgShaderRecord** newVec = (sgShaderRecord**)::operator new(cap * sizeof(sgShaderRecord*));
        // try: (catch block frees newVec and rethrows)
        sgShaderRecord** ptr = Dk_Uninitialized_copy(m_first, where.m_ptr, newVec, m_alval);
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
        sgShaderRecord** end = m_last - count;
        for (sgShaderRecord** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    } else {
        sgShaderRecord** oldEnd = m_last;
        m_last = Dk_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        Dk_copy_backward(where.m_ptr, oldEnd - count, oldEnd);
        sgShaderRecord** end = where.m_ptr + count;
        for (sgShaderRecord** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    }
}

// map::_Buynode(...): allocates and constructs a node (the construction is
// null-checked). Its catch block (0x00172338: frees the node and rethrows) is
// not reconstructed.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|1} ret=ptr stub=0x00046D72:{0|0x4C000000}
PON_FUNC(0x001722E0) ShaderMapNode* ShaderMap::_Buynode(ShaderMapNode* left, ShaderMapNode* parent,
                                                        ShaderMapNode* right, const ShaderMapValue& value,
                                                        char color) {
    ShaderMapNode* node = (ShaderMapNode*)::operator new(sizeof(ShaderMapNode));
    __asm__("" : "+r"(node));   // MSVC tests the result; clang assumes new(size) is never NULL
    if (node != NULL)
        new (node) ShaderMapNode(left, parent, right, value, color);
    return node;
}

// PON_TEST: conv=thiscall ret=void use=treemap
PON_FUNC(0x0017234B) void ShaderMap::clear() {
    _Erase(m_head->parent);
    m_head->parent = m_head;
    m_size = 0;
    m_head->left = m_head;
    m_head->right = m_head;
}

// vector<sgShaderRecord*>::insert(where, value).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000004|0x4D000010},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000004} stub=0x0015E4FC:{0|1|3}
PON_FUNC(0x00172371) ShaderRecordIter* ShaderRecordVector::insert(ShaderRecordIter* ret, ShaderRecordIter where,
                                                                 sgShaderRecord* const& value) {
    u32 off = size() == 0 ? 0 : where.m_ptr - m_first;
    _Insert_n(where, 1, value);
    ret->m_ptr = m_first + off;
    return ret;
}

// map::erase(first, last): everything is cleared at once. The iterator steps run
// for real over "tree" (unchanged: erase(where) is stubbed); `last` is end()
// or the rightmost node, so the walk always ends.
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=treemap
// PON_TEST: args=ptr,{0x4B000400|0x4B000600|0x4B000200|0x4B000100|0x4B000C00|0x4B000A00},{0x4B000000|0x4B000A00}
PON_FUNC(0x001723AE) ShaderMapIter* ShaderMap::erase(ShaderMapIter* ret, ShaderMapIter first, ShaderMapIter last) {
    if (first.m_node == m_head->left && last.m_node == m_head) {
        clear();
        ret->m_node = m_head->left;
        return ret;
    }
    while (first.m_node != last.m_node) {
        ShaderMapIter where = first;
        first._Inc();
        ShaderMapIter ignored;
        erase(&ignored, where);
    }
    *ret = first;
    return ret;
}

// map::_Insert: links a new red node below `where` (left or right) and
// rebalances. The new node (0x4B000D00, stubbed _Buynode) hangs below one of
// the tree's leaves.
// PON_TEST: conv=thiscall ret=ptr seeds=1024 use=treemap stub=0x001722E0:0x4B000D00
// PON_TEST: poke=0x4B000D00:0x4B000000 poke=0x4B000D08:0x4B000000 poke=0x4B000D2C:0
// PON_TEST: poke=0x4B000D04:{0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000500|0x4B000B00}
// PON_TEST: poke=0x4F000108:{0|5|0x7FFFFFE}
// PON_TEST: args=ptr,{0|1},{0x4B000000|0x4B000600|0x4B000800|0x4B000900|0x4B000C00|0x4B000400|0x4B000A00},ptr
PON_FUNC(0x00172401) ShaderMapIter* ShaderMap::_Insert(ShaderMapIter* ret, bool addLeft, ShaderMapNode* where,
                                                       const ShaderMapValue& value) {
    if (max_size() - 1 <= m_size)
        DkThrow<std::length_error>("map/set<T> too long", &g_throwInfo_length_error);
    ShaderMapNode* newNode = _Buynode(m_head, where, m_head, value, DK_RED);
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

    for (ShaderMapNode* node = newNode; node->parent->color == DK_RED;) {
        if (node->parent == node->parent->parent->left) {
            ShaderMapNode* uncle = node->parent->parent->right;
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
            ShaderMapNode* uncle = node->parent->parent->left;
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

// vector<sgShaderRecord*>::push_back.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 execute=0x0015E4FC,0x00171A00,0x00115E2E
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D000008}
// PON_TEST: poke=0x4F00010C:{0x4D000004|0x4D000008|0x4D000010} poke=0x40000100:{0x4C000000|0x4C000100}
PON_FUNC(0x00172568) void ShaderRecordVector::push_back(sgShaderRecord* const& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        ShaderRecordIter ignored;
        insert(&ignored, end(), value);
    }
}

// PON_TEST: conv=thiscall ret=void use=map
PON_FUNC(0x001725A8) void ShaderMap::_Tidy() {
    ShaderMapIter ignored;
    erase(&ignored, begin(), ShaderMapIter{m_head});
    operator delete(m_head);
    m_head = NULL;
    m_size = 0;
}

// map::insert(value): pair<iterator, bool>; an equal key is not inserted again.
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=256 use=map use=cmp use=key1
PON_FUNC(0x001725D3) ShaderMapPairIb* ShaderMap::insert(ShaderMapPairIb* ret, const ShaderMapValue& value) {
    ShaderMapNode* tryNode = m_head->parent;
    ShaderMapNode* whereNode = m_head;
    bool addLeft = true;
    while (!tryNode->isnil) {
        whereNode = tryNode;
        addLeft = comp(value.first, tryNode->value.first);
        tryNode = addLeft ? tryNode->left : tryNode->right;
    }
    ShaderMapIter where = {whereNode};
    ShaderMapIter inserted;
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

// ==== registration ===============================================================================
// A program without a data set ("Stand-alone shader"): its name goes into the
// pixel or vertex shader name; group word 0x002E1CC4.
// PON_TEST: args=ptr,str:SG_Shader_Background|SG_Shader_Screen,{0|1|0x100} ret=void seeds=64 use=mgr
// PON_TEST: stub=0x00046D5B:{0|0x4A000000|0x4A000000} execute=0x00171C26 stub=0x0015E4FC:{0|3|0x48}
PON_FUNC(0x00172674) void sgShaderManager::RegisterStandalone(u32* id, const char* name, u8 pixel) {
    sgShaderManager* manager = s_instance;
    u32 count = manager->m_records.size();
    *id = count;
    RimTrace("sgShaderManager::RegisterShader() - %s has shader ID: %d\n", name, count);
    sgShaderRecord* record = new (SG_SHADER_FILE, 0x9E) sgShaderRecord(*id, &g_sgShaderGroup_002E1CC4);
    KEEP_NULL_CHECK();
    record->m_className.assign("Stand-alone shader");
    record->m_standalone = 1;
    (pixel ? record->m_psName : record->m_vsName).assign(name);
    manager->m_records.push_back(record);
}

// map::insert(hint, value): uses the hint when the value belongs right next to it.
// PON_TEST: conv=thiscall args=ptr,{0x4E000000|0x4E000100|0x4E000200|0x4E000300},ptr ret=ptr seeds=512
// PON_TEST: use=map use=cmp use=key2
PON_FUNC(0x001726FE) ShaderMapIter* ShaderMap::insert(ShaderMapIter* ret, ShaderMapIter where,
                                                      const ShaderMapValue& value) {
    ShaderMapIter next;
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
    ShaderMapPairIb result;
    *ret = insert(&result, value)->first;
    return ret;
}

// The out-of-line ~map (a jump to _Tidy); only EH unwind funclets call it.
struct ShaderMapOutOfLine : ShaderMap {
    ~ShaderMapOutOfLine();
};
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00172829) ShaderMapOutOfLine::~ShaderMapOutOfLine() {}

// ==== the manager ================================================================================
// Deletes every record, empties both indexes and clears the global; the
// members' destructors free the containers again.
// PON_TEST: conv=thiscall ret=void seeds=64 use=mgr stub=0x0015E4FC:{0|1|3}
// PON_TEST: poke=0x4D000004:{0x4C000100|0} poke=0x4F000118:0x4E000000
PON_FUNC(0x0017282E) sgShaderManager::~sgShaderManager() {
    int count = m_records.size();
    for (int i = 0; i < count; i++) {
        sgShaderRecord* record = m_records.m_first[i];
        if (record != NULL)
            delete record;
    }
    m_records._Tidy();
    m_byName.clear();
    s_instance = NULL;
}

// map::operator[]: inserts {key, NULL} when the key is missing.
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=256 use=map use=cmp use=key0 execute=0x00171AA4
// PON_TEST: stub=0x001726FE:0x40300100 poke=0x40300100:{0x4E000200|0x4E000300}
PON_FUNC(0x001728C2) sgShaderRecord*& ShaderMap::operator[](const DkString& key) {
    ShaderMapIter where = {_Lbound(key)};
    if (where.m_node == m_head || comp(key, where.m_node->value.first)) {
        ShaderMapIter inserted;
        where = *insert(&inserted, where, ShaderMapValue(key, NULL));
    }
    return where.m_node->value.second;
}

// Publishes itself and registers every program.
// PON_TEST: conv=thiscall ret=ptr poke=0x002AEB84:0x5A5A5A5A
PON_FUNC(0x00172938) sgShaderManager::sgShaderManager() {
    s_instance = this;
    sgRegisterShaders();
}

// 0x00172987: sgShaderManager's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_Shader.tsv).

// Registers a program: its id is its index; the record goes into the vector
// and into the map under its class name.
// PON_TEST: conv=thiscall args=str:sgShader_Screen|sgShader_Lit,str:SG_Shader_Screen,ptr,str:SG_Shader_Filter,ptr
// PON_TEST: ret=void seeds=64 use=mgr stub=0x00046D5B:{0|0x4A000000|0x4A000000} execute=0x00171C26
// PON_TEST: stub=0x0015E4FC:{0|3|0x48} stub=0x001728C2:0x49000000
PON_FUNC(0x001729A3) void sgShaderManager::RegisterShader(const char* className, const char* vsName, u32* id,
                                                       const char* psName, s32* group) {
    sgShaderManager* manager = s_instance;
    u32 count = manager->m_records.size();
    *id = count;
    RimTrace("sgShaderManager::RegisterShader() - %s has shader ID: %d\n", className, count);
    sgShaderRecord* record = new (SG_SHADER_FILE, 0x87) sgShaderRecord(*id, group);
    KEEP_NULL_CHECK();
    record->m_className.assign(className);
    record->m_vsName.assign(vsName);
    record->m_psName.assign(psName);
    manager->m_records.push_back(record);
    manager->m_byName[DkString(className)] = record;
}
