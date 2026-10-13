// SU_DataSet.h - the data set registry (Z:\M3\Code\SU\SU_DataSet.cpp).
//
// Class names are original (RTTI): suDataSet, suDataSetRecord,
// suDataSetRegistration, suDataSetManager. Member, static and method names are
// descriptive unless noted; "suDataSetRegistration()" and
// "suDataSetManager::GetDataSetCreator()" are named by their own RIMTRACE
// messages.
//
// How it works (observed): every data set type has a static
// suDataSetRegistration object (70 of them, 4 bytes each, in this file's BSS
// at 0x0030D438-0x0030D558, built by dynamic initialisers) whose constructor
// appends {name, create function} to a lazily allocated vector. The
// suDataSetManager constructor turns each entry into a suDataSetRecord, files
// it by name in a case-insensitive std::map and by index in a std::vector, and
// creates the data set through the create function. The registered types are
// the 70 shaders of SU_DataSet_Registration.h.
//
// The containers are VC7.1 Dinkumware STL instances. The reconstruction has no
// STL, so the instantiated classes are mirrored below with their exact layout
// (names prefixed "Dk"/"DataSet..."; the members keep the library's names).
// Members that return a class return it, as MSVC does, through a hidden
// pointer that the callee also returns in EAX and that callers read the result
// through; the mirrors make that pointer an explicit first argument so the
// reconstruction reads results the same way.
#pragma once
#include <pon/pon.h>

#include "SU/DkString.h"

// ---- data sets -------------------------------------------------------------------
class suDataSet {
public:
    suDataSet();                 // 0x00114CC4
    // Inline: suDataSet's deleting destructor (0x00114872) contains it. The empty
    // statement keeps the vftable store that MSVC makes (clang drops it for an
    // empty body).
    virtual ~suDataSet() { ; }   // slot 0 (vftable 0x0029FEE4)
    // Slot 1: pure in the original (_purecall in suDataSet's vftable); called once
    // after creation. Declared non-pure: clang makes the deleting destructor of
    // an abstract class a trap, MSVC emits a real one (0x00114872).
    virtual void vf01();

    u32 m_unknown04;             // 0x04: cleared by the constructor
};
PON_SIZE(suDataSet, 0x08);

typedef suDataSet* (*suDataSetCreateFn)();

// One registered data set type (0x14 bytes, vftable 0x002A0218).
class suDataSetRecord {
public:
    suDataSetRecord(const char* name);   // 0x00114CA7
    virtual ~suDataSetRecord() { ; }     // inline; deleting destructor 0x00115B17

    const char* m_name;                  // 0x04
    suDataSetCreateFn m_create;          // 0x08
    s32 m_index;                         // 0x0C: position in suDataSetManager::s_records
    suDataSet* m_dataSet;                // 0x10: instance made by m_create
};
PON_SIZE(suDataSetRecord, 0x14);
PON_OFFSET(suDataSetRecord, m_create, 0x08);
PON_OFFSET(suDataSetRecord, m_dataSet, 0x10);

// Deletes an object and clears the pointer (template instances; the one for
// polymorphic types, 0x00114D44, is shared through identical-code folding by
// 27 callers in many files). Name descriptive.
template <class T> void suSafeDelete(T*& p);

// ---- library helpers -----------------------------------------------------------------
struct DkAllocator {};              // std::allocator<T> (empty; 1 byte inside a container)
struct DkNonscalarPtrTag {};        // std::_Nonscalar_ptr_iterator_tag (passed by value, never read)

// ---- std::vector<std::pair<const char*, suDataSetCreateFn>> -------------------------
struct DataSetRegEntry {
    const char* name;
    suDataSetCreateFn create;
    DataSetRegEntry(const char* n, suDataSetCreateFn c) : name(n), create(c) {}
};

struct DataSetRegIter {
    DataSetRegEntry* m_ptr;
};

struct DataSetRegVector {
    DkAllocator m_alval;
    DataSetRegEntry* m_first;    // 0x04
    DataSetRegEntry* m_last;     // 0x08
    DataSetRegEntry* m_end;      // 0x0C
    DataSetRegVector() : m_first(0), m_last(0), m_end(0) {}
    ~DataSetRegVector() { _Tidy(); }
    static u32 max_size() { return 0x1FFFFFFF; }
    u32 size() const;                                             // 0x00168CAE (shared instance)
    u32 capacity() const;                                         // 0x00168CC1 (shared instance)
    void reserve(u32 count);                                      // 0x00116704
    void push_back(const DataSetRegEntry& value);                 // 0x00116A6D
    DataSetRegIter* insert(DataSetRegIter* ret, DataSetRegIter where,
                           const DataSetRegEntry& value);         // 0x001167EB
    void _Insert_n(DataSetRegIter where, u32 count, const DataSetRegEntry& value);   // 0x00116263
    DataSetRegEntry* _Ufill(DataSetRegEntry* ptr, u32 count, const DataSetRegEntry& value);  // 0x00115FFC
    void _Tidy();                     // 0x0011608C (identical code: DataSetRecordVector::_Tidy)
    void _Xlen() const;               // 0x001161C8 (shared with DataSetRecordVector)
};
PON_SIZE(DataSetRegVector, 0x10);

// The algorithms instantiated for the entries (cdecl templates of <xutility>,
// <memory>, <algorithm>).
DataSetRegEntry* Dk_Uninit_copy(DataSetRegEntry* first, DataSetRegEntry* last, DataSetRegEntry* dest,
                                DkAllocator& al, DkNonscalarPtrTag);                      // 0x00115B34
DataSetRegEntry* Dk_Uninitialized_copy(DataSetRegEntry* first, DataSetRegEntry* last, DataSetRegEntry* dest,
                                       DkAllocator& al);                                  // 0x00115E11
void Dk_Uninit_fill_n(DataSetRegEntry* first, u32 count, const DataSetRegEntry& value, DkAllocator& al,
                      DkNonscalarPtrTag);                                                 // 0x001691BE (another file)
void Dk_Uninitialized_fill_n(DataSetRegEntry* first, u32 count, const DataSetRegEntry& value,
                             DkAllocator& al);                                            // 0x00115EAB
void Dk_fill(DataSetRegEntry* first, DataSetRegEntry* last, const DataSetRegEntry& value);   // 0x00114D5A
DataSetRegEntry* Dk_Copy_backward_opt(DataSetRegEntry* first, DataSetRegEntry* last, DataSetRegEntry* dest,
                                      DkNonscalarPtrTag);                                 // 0x00114D7C
DataSetRegEntry* Dk_copy_backward(DataSetRegEntry* first, DataSetRegEntry* last,
                                  DataSetRegEntry* dest);                                 // 0x00168E85 (another file)
void Dk_Construct(DataSetRegEntry* ptr, const DataSetRegEntry& value);                   // 0x00168CF6 (another file)

// ---- std::vector<suDataSetRecord*> -----------------------------------------------------
struct DataSetRecordIter {
    suDataSetRecord** m_ptr;
};

struct DataSetRecordVector {
    DkAllocator m_alval;
    suDataSetRecord** m_first;   // 0x04
    suDataSetRecord** m_last;    // 0x08
    suDataSetRecord** m_end;     // 0x0C
    DataSetRecordVector() : m_first(0), m_last(0), m_end(0) {}
    ~DataSetRecordVector() { _Tidy(); }
    static u32 max_size() { return 0x3FFFFFFF; }
    DataSetRecordIter end() { DataSetRecordIter it = {m_last}; return it; }
    u32 size() const;                                         // 0x0015E4FC (shared instance)
    u32 capacity() const;                                     // 0x00171A00 (shared instance)
    void push_back(suDataSetRecord* const& value);            // 0x00116D5D
    DataSetRecordIter* insert(DataSetRecordIter* ret, DataSetRecordIter where,
                              suDataSetRecord* const& value);  // 0x00116AAD
    void _Insert_n(DataSetRecordIter where, u32 count, suDataSetRecord* const& value);   // 0x00116828
    suDataSetRecord** _Ufill(suDataSetRecord** ptr, u32 count, suDataSetRecord* const& value);  // 0x00115E2E
    void swap(DataSetRecordVector& other);                    // 0x00116D9D
    void _Tidy();                                             // 0x0011608C (shared by many instances)
    void _Xlen() const;                                       // 0x001161C8
};
PON_SIZE(DataSetRecordVector, 0x10);

// Pointer algorithms (other files' shared instances).
suDataSetRecord** Dk_Uninitialized_copy(suDataSetRecord** first, suDataSetRecord** last, suDataSetRecord** dest,
                                        DkAllocator& al);                                 // 0x0016D56B
void Dk_fill_n(suDataSetRecord** first, u32 count, suDataSetRecord* const& value);        // 0x00150D11
suDataSetRecord** Dk_copy_backward(suDataSetRecord** first, suDataSetRecord** last,
                                   suDataSetRecord** dest);                               // 0x00171B63

// ---- std::map<std::string, suDataSetRecord*, case-insensitive less> -------------------
// Key order: CompareNoCase (SUString.cpp, 0x00117792) < 0.
struct suDataSetNameLess {
    bool operator()(const DkString& a, const DkString& b) const;   // 0x00114857
};

struct DataSetMapValue {
    DkString first;
    suDataSetRecord* second;
    DataSetMapValue(const DkString& key, suDataSetRecord* value) : first(key), second(value) {}
    DataSetMapValue(const DataSetMapValue& other);   // 0x00116101
};

enum { DK_RED = 0, DK_BLACK = 1 };   // node colours

struct DataSetMapNode {
    DataSetMapNode* left;        // 0x00
    DataSetMapNode* parent;      // 0x04
    DataSetMapNode* right;       // 0x08
    DataSetMapValue value;       // 0x0C
    char color;                  // 0x2C: DK_RED / DK_BLACK
    char isnil;                  // 0x2D: 1 for the head node

    DataSetMapNode(DataSetMapNode* l, DataSetMapNode* p, DataSetMapNode* r, const DataSetMapValue& v,
                   char c);      // 0x001166D1
    void DestroyValue();         // 0x00171C19 (shared instance): destroys `value` (the key string)
};
PON_SIZE(DataSetMapNode, 0x30);
PON_OFFSET(DataSetMapNode, value, 0x0C);
PON_OFFSET(DataSetMapNode, color, 0x2C);
PON_OFFSET(DataSetMapNode, isnil, 0x2D);

struct DataSetMapIter {
    DataSetMapNode* m_node;
    void _Inc();                 // 0x00171A13 (shared instance)
    void _Dec();                 // 0x00114D05
};

struct DataSetMapPairIb {        // pair<iterator, bool>
    DataSetMapIter first;
    bool second;
};

struct DataSetMap {
    suDataSetNameLess comp;      // 0x00 (comparator and allocators, all empty)
    DataSetMapNode* m_head;      // 0x04: head node: left = leftmost, parent = root, right = rightmost
    u32 m_size;                  // 0x08

    DataSetMap();                                                         // 0x00117067
    ~DataSetMap();                                                        // 0x00117046
    // max_size() - 1 of allocator<value_type> (0x20-byte values): the _Insert limit
    static u32 max_size() { return 0x7FFFFFF; }
    DataSetMapIter begin() { DataSetMapIter it = {m_head->left}; return it; }
    void _Init();                                                         // 0x00171BF4 (shared instance)
    void _Tidy();                                                         // 0x00116DCA
    void clear();                                                         // 0x00116A47
    void _Erase(DataSetMapNode* root);                                    // 0x001167B2
    DataSetMapIter* erase(DataSetMapIter* ret, DataSetMapIter where);     // 0x00116428
    DataSetMapIter* erase(DataSetMapIter* ret, DataSetMapIter first, DataSetMapIter last);  // 0x00116AEA
    DataSetMapPairIb* insert(DataSetMapPairIb* ret, const DataSetMapValue& value);          // 0x00116DF5
    DataSetMapIter* insert(DataSetMapIter* ret, DataSetMapIter where, const DataSetMapValue& value);  // 0x00116F1B
    DataSetMapIter* _Insert(DataSetMapIter* ret, bool addLeft, DataSetMapNode* where,
                            const DataSetMapValue& value);                // 0x00116B3D
    DataSetMapNode* _Buynode(DataSetMapNode* left, DataSetMapNode* parent, DataSetMapNode* right,
                             const DataSetMapValue& value, char color);   // 0x001169A2
    void _Lrotate(DataSetMapNode* where);                                 // 0x00171ADD (shared instance)
    void _Rrotate(DataSetMapNode* where);                                 // 0x00171B1F (shared instance)
    DataSetMapNode* _Lbound(const DkString& key) const;                   // 0x00171AA4 (shared instance)
    DataSetMapIter* find(DataSetMapIter* ret, const DkString& key);       // 0x00171BA7 (shared instance)
    suDataSetRecord*& operator[](const DkString& key);                    // 0x00117073
};
PON_SIZE(DataSetMap, 0x0C);
PON_OFFSET(DataSetMap, m_head, 0x04);

// ---- registration / manager -----------------------------------------------------------
class suDataSetRegistration {
public:
    suDataSetRegistration(const char* name, suDataSetCreateFn create);   // 0x00116CA4
    virtual ~suDataSetRegistration();      // 0x00116A2D (vftable 0x002A0318 slot 0: 0x00116D41)

    static DataSetRegVector* s_entries;    // 0x0030D428: allocated by the first registration
    static s32 s_count;                    // 0x0030D434: live registrations; the last one frees s_entries
};

class suDataSetManager {
public:
    suDataSetManager();                    // 0x001170E9
    virtual ~suDataSetManager();           // 0x00116E96 (vftable 0x002A0388 slot 0: 0x0011704B)
    static void Create();                  // 0x001171ED (name descriptive)
    static suDataSetCreateFn GetDataSetCreator(const DkString& name);   // 0x00115F0F (name from its message)
    static suDataSet* CreateDataSet(const DkString& name);              // 0x001160AB (name descriptive)

    static suDataSetManager* s_instance;   // 0x0030D42C
    static suDataSetRecord* s_current;     // 0x0030D430: record being built by the constructor
    static DataSetMap s_dataSets;          // 0x0030D450: by name
    static DataSetRecordVector s_records;  // 0x0030D55C: by index
};
