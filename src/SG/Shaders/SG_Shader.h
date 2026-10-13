// SG_Shader.h - the shader manager (Z:\M3\Code\SG\Shaders\SG_Shader.cpp) and its
// Xbox implementation (SG_ShaderManager_Xbox.cpp, file name a hypothesis).
//
// Class names are original (RTTI): sgShaderManager (base suNonCopyable),
// sgShaderManager_Xbox, sgPixelShaderOverride. Method names come from the
// RIMTRACE messages where there is one (RegisterShader, GetShader,
// GetShaderID, LoadShaderFile); all others, the record and field names are
// descriptive (hypotheses).
//
// How it works (observed): every shader program is registered once
// (sgRegisterShaders, 0x00175846, called by the manager's constructor) with a
// class name, vertex / pixel shader names and the address of a "group" word of
// its shader file. The manager gives it an id (its index in m_records) and
// files a 0x68-byte record by index and by class name (a case-insensitive
// std::map). The Xbox manager then loads every record's vertex shader
// microcode ("Shaders\<name>.xvu", or assembles the .vsh source) and creates
// its pixel shader ("Shaders\<name>.xpu" / .psh).
//
// The containers are VC7.1 Dinkumware instances mirrored with their exact
// layout, as in SU_DataSet.h: vector<sgShaderRecord*> and
// map<std::string, sgShaderRecord*, suDataSetNameLess>. Members without an EH
// frame were folded by the linker with the identical members of SU_DataSet.cpp's
// instances (the copies live here: 0x00171A00-0x00171C19); members with one were
// not (their unwind tables differ) and exist twice.
#pragma once
#include <pon/pon.h>

#include "SU/SU_DataSet.h"
#include "SU/SU_DataSet_Registration.h"

// ---- the record of one registered shader (0x68 bytes) -------------------------------
struct sgShaderRecord {
    sgShaderRecord(u32 id, s32* group);   // 0x00171C26
    ~sgShaderRecord();                    // 0x00171C5F

    s32* m_group;            // 0x00: the shader file's group word (Get/SetGroup)
    u32 m_id;                // 0x04: index in sgShaderManager::m_records
    DkString m_className;    // 0x08: "Stand-alone shader" for stand-alone records
    DkString m_vsName;       // 0x24: vertex shader name (empty: none)
    DkString m_psName;       // 0x40: pixel shader name (empty: none)
    void* m_vertexShader;    // 0x5C: Xbox: the loaded vertex shader microcode
    u32 m_pixelShader;       // 0x60: Xbox: the D3D pixel shader handle
    u8 m_standalone;         // 0x64: registered by RegisterStandalone (no data set)
};
PON_SIZE(sgShaderRecord, 0x68);
PON_OFFSET(sgShaderRecord, m_className, 0x08);
PON_OFFSET(sgShaderRecord, m_vsName, 0x24);
PON_OFFSET(sgShaderRecord, m_psName, 0x40);
PON_OFFSET(sgShaderRecord, m_vertexShader, 0x5C);
PON_OFFSET(sgShaderRecord, m_standalone, 0x64);

// ---- std::vector<sgShaderRecord*> ---------------------------------------------------------
struct ShaderRecordIter {
    sgShaderRecord** m_ptr;
};

struct ShaderRecordVector {
    DkAllocator m_alval;
    sgShaderRecord** m_first;    // 0x04
    sgShaderRecord** m_last;     // 0x08
    sgShaderRecord** m_end;      // 0x0C
    ShaderRecordVector() : m_first(0), m_last(0), m_end(0) {}
    ~ShaderRecordVector() { _Tidy(); }
    static u32 max_size() { return 0x3FFFFFFF; }
    ShaderRecordIter end() { ShaderRecordIter it = {m_last}; return it; }
    u32 size() const;                                          // 0x0015E4FC (shared instance)
    u32 capacity() const;                                      // 0x00171A00 (shared instance)
    void push_back(sgShaderRecord* const& value);              // 0x00172568
    ShaderRecordIter* insert(ShaderRecordIter* ret, ShaderRecordIter where,
                             sgShaderRecord* const& value);    // 0x00172371
    void _Insert_n(ShaderRecordIter where, u32 count, sgShaderRecord* const& value);   // 0x00172166
    sgShaderRecord** _Ufill(sgShaderRecord** ptr, u32 count, sgShaderRecord* const& value);  // 0x00115E2E (shared)
    void _Tidy();                                              // 0x0011608C (shared)
    void _Xlen() const;                                        // 0x00171D47
};
PON_SIZE(ShaderRecordVector, 0x10);

// Pointer algorithms (shared instances).
sgShaderRecord** Dk_Uninitialized_copy(sgShaderRecord** first, sgShaderRecord** last, sgShaderRecord** dest,
                                       DkAllocator& al);                                 // 0x0016D56B (another file)
sgShaderRecord** Dk_copy_backward(sgShaderRecord** first, sgShaderRecord** last,
                                  sgShaderRecord** dest);                                // 0x00171B63
sgShaderRecord** Dk_Copy_backward_opt(sgShaderRecord** first, sgShaderRecord** last, sgShaderRecord** dest,
                                      DkNonscalarPtrTag);                                // 0x00150CEE (another file)

// ---- std::map<std::string, sgShaderRecord*, suDataSetNameLess> ----------------------------
struct ShaderMapValue {
    DkString first;
    sgShaderRecord* second;
    ShaderMapValue(const DkString& key, sgShaderRecord* value) : first(key), second(value) {}
    ShaderMapValue(const ShaderMapValue& other);   // 0x00116101 (shared instance)
};

struct ShaderMapNode {
    ShaderMapNode* left;         // 0x00
    ShaderMapNode* parent;       // 0x04
    ShaderMapNode* right;        // 0x08
    ShaderMapValue value;        // 0x0C
    char color;                  // 0x2C: DK_RED / DK_BLACK
    char isnil;                  // 0x2D: 1 for the head node

    ShaderMapNode(ShaderMapNode* l, ShaderMapNode* p, ShaderMapNode* r, const ShaderMapValue& v,
                  char c);       // 0x001166D1 (shared instance)
    void DestroyValue();         // 0x00171C19: destroys `value` (the key string)
};
PON_SIZE(ShaderMapNode, 0x30);
PON_OFFSET(ShaderMapNode, value, 0x0C);
PON_OFFSET(ShaderMapNode, color, 0x2C);
PON_OFFSET(ShaderMapNode, isnil, 0x2D);

struct ShaderMapIter {
    ShaderMapNode* m_node;
    void _Inc();                 // 0x00171A13
    void _Dec();                 // 0x00114D05 (shared instance)
};

struct ShaderMapPairIb {         // pair<iterator, bool>
    ShaderMapIter first;
    bool second;
};

struct ShaderMap {
    suDataSetNameLess comp;      // 0x00 (comparator and allocators, all empty)
    ShaderMapNode* m_head;       // 0x04: left = leftmost, parent = root, right = rightmost
    u32 m_size;                  // 0x08

    ShaderMap() { _Init(); }
    ~ShaderMap() { _Tidy(); }   // inline (an out-of-line copy is 0x00172829)
    static u32 max_size() { return 0x7FFFFFF; }
    ShaderMapIter begin() { ShaderMapIter it = {m_head->left}; return it; }
    void _Init();                                                         // 0x00171BF4
    void _Tidy();                                                         // 0x001725A8
    void clear();                                                         // 0x0017234B
    void _Erase(ShaderMapNode* root);                                     // 0x0017212D
    ShaderMapIter* erase(ShaderMapIter* ret, ShaderMapIter where);        // 0x00171D87
    ShaderMapIter* erase(ShaderMapIter* ret, ShaderMapIter first, ShaderMapIter last);   // 0x001723AE
    ShaderMapPairIb* insert(ShaderMapPairIb* ret, const ShaderMapValue& value);          // 0x001725D3
    ShaderMapIter* insert(ShaderMapIter* ret, ShaderMapIter where, const ShaderMapValue& value);   // 0x001726FE
    ShaderMapIter* _Insert(ShaderMapIter* ret, bool addLeft, ShaderMapNode* where,
                           const ShaderMapValue& value);                  // 0x00172401
    ShaderMapNode* _Buynode();                                            // 0x00171B7D (the head)
    ShaderMapNode* _Buynode(ShaderMapNode* left, ShaderMapNode* parent, ShaderMapNode* right,
                            const ShaderMapValue& value, char color);     // 0x001722E0
    void _Lrotate(ShaderMapNode* where);                                  // 0x00171ADD
    void _Rrotate(ShaderMapNode* where);                                  // 0x00171B1F
    ShaderMapNode* _Lbound(const DkString& key) const;                    // 0x00171AA4
    ShaderMapIter* find(ShaderMapIter* ret, const DkString& key);         // 0x00171BA7
    sgShaderRecord*& operator[](const DkString& key);                     // 0x001728C2
};
PON_SIZE(ShaderMap, 0x0C);

// ---- the managers -------------------------------------------------------------------------
// suNonCopyable (SU, RTTI; vftable 0x00288D0C): the base's destructor is inline.
class suNonCopyable {
public:
    suNonCopyable() {}
    virtual ~suNonCopyable() { ; }   // the empty statement keeps the vptr store
};

class sgShaderManager : public suNonCopyable {   // vftable 0x002AEB84, 0x20 bytes
public:
    sgShaderManager();                                      // 0x00172938
    virtual ~sgShaderManager();                             // 0: 0x0017282E (deleting 0x00172987)
    virtual sgShader* GetShaderByID(u32 id);                // 1: 0x00171CA1 (0xFFEEFFEE: sgShader_Unlit)
    virtual sgShader* GetShader(const char* name);          // 2: 0x00172018
    virtual u32 GetShaderCount();                           // 3: 0x00171A49
    virtual u32 GetShaderID(const char* name);              // 4: 0x001720BD
    virtual DkString* GetShaderName(DkString* ret, u32 id); // 5: 0x00171D1C (returns the class name by value)
    virtual void ResetGroup(u32 id);                        // 6: 0x001719A0
    virtual void SetGroup(u32 id, s32 value);               // 7: 0x00171CE8
    virtual s32 GetGroup(u32 id);                           // 8: 0x00171D04

    static void Create();                                   // 0x00171960
    void RegisterShader(const char* className, const char* vsName, u32* id, const char* psName,
                        s32* group);                        // 0x001729A3
    static void RegisterStandalone(u32* id, const char* name, u8 pixel);   // 0x00172674
    sgShaderRecord* GetRecord(u32 id);                      // 0x00171C92

    ShaderRecordVector m_records;   // 0x04: by id
    ShaderMap m_byName;             // 0x14: by class name

    static sgShaderManager* s_instance;   // 0x0036788C
};
PON_SIZE(sgShaderManager, 0x20);
PON_OFFSET(sgShaderManager, m_records, 0x04);
PON_OFFSET(sgShaderManager, m_byName, 0x14);

class sgShaderManager_Xbox : public sgShaderManager {   // vftable 0x002AEBE0
public:
    sgShaderManager_Xbox();                                 // 0x001732B2
    virtual ~sgShaderManager_Xbox();                        // 0: 0x00172BA6 (deleting 0x00172C63)
    virtual u8 HasPixelShader(u32 id);                      // 9: 0x00172BCF
    virtual u8 HasVertexShader(u32 id);                     // 10: 0x00172BE5
    virtual u32 GetPixelShader(u32 id);                     // 11: 0x00172BB1 (D3D handle)
    virtual void* GetVertexShader(u32 id);                  // 12: 0x00172BC0 (microcode)

    void LoadShaders();                                     // 0x001731E6
    void* LoadVertexShader(const DkString& name);           // 0x001730B2
    u32 LoadPixelShader(const DkString& path);              // 0x0017315F
    void* LoadShaderFile(const DkString& path);             // 0x00172F80

    static u8 s_assembleSources;   // 0x00367890: load .vsh/.psh sources and assemble them
};
PON_SIZE(sgShaderManager_Xbox, 0x20);

// Sets a pixel shader for its lifetime (only 4 bytes: the vptr).
class sgPixelShaderOverride {   // vftable 0x002AEAC0
public:
    sgPixelShaderOverride(u32 id);          // 0x00171A57
    virtual ~sgPixelShaderOverride();       // 0x001719AE (deleting 0x00171A88)
};

// sgRegisterShaders (0x00175846, SG_ShaderRegistration.cpp): registers every program.
void sgRegisterShaders();
