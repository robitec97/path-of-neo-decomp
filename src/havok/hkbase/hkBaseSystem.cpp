// hkBaseSystem.cpp - Havok library (hkbase): the base system's start-up and
// shut-down (singletons, memory, console, error handler) and the default error
// handler (0x00183510-0x00184285).
//
// The game starts Havok itself (SX2BaseSystem.cpp) and calls only
// initSingletons / quitSingletons from here; init (0x00184100) and quit
// (0x00183850) are reached through the function pointers at 0x002E470C /
// 0x002E4710. Strings: " Havok - Build (%d)", " Base system initialized.";
// the error handler's message format "file(line): [0xid] type : 'text'".
// Class and method names other than RTTI's hkError / hkConsole /
// hkStreambufFactory are hypotheses.
#include "havok/hkbase/hkbase.h"

// ---- globals ----------------------------------------------------------------------------------
extern u8 g_hkBaseSystemInitialized_0037B1B4;   // hkBool
extern u8 g_hkBaseSystemPrintBanner_0037B1B5;   // hkBool: print the banner on init
extern hkSingletonInitNode* g_hkSingletonList_0037B1B8;
PON_REF(0x0037B1B4, &g_hkBaseSystemInitialized_0037B1B4);
PON_REF(0x0037B1B5, &g_hkBaseSystemPrintBanner_0037B1B5);
PON_REF(0x0037B1B8, &g_hkSingletonList_0037B1B8);
// The instances (defined in SX2BaseSystem.cpp).
template <> hkError* hkSingleton<hkError>::s_instance;
template <> hkConsole* hkSingleton<hkConsole>::s_instance;
template <> hkStreambufFactory* hkSingleton<hkStreambufFactory>::s_instance;
PON_REF(0x0037B1A4, &hkSingleton<hkError>::s_instance);
PON_REF(0x0037B1A8, &hkSingleton<hkConsole>::s_instance);
PON_REF(0x0037B1AC, &hkSingleton<hkStreambufFactory>::s_instance);

extern const char g_hkBannerLine_002B0534[];       // "---------------------------\n"
extern const char g_hkBannerBuild_002B051C[];      // " Havok - Build (%d)\n"
extern const char g_hkBannerInit_002B04FC[];       // " Base system initialized.   \n"
extern const char g_hkBannerLine2_002B04DC[];      // "----------------------------\n"
extern const char g_hkErrorFmtId_002B05C8[];       // "0x%x"
extern const char g_hkErrorOpen_002B05B0[];        // "): ["
extern const char g_hkErrorIdClose_002B05B8[];     // "] "
extern const char g_hkErrorTextOpen_002B05BC[];    // " : '"
extern const char g_hkErrorTextClose_002B05C4[];   // "'\n"
extern const char g_hkErrorStackTrace_002B059C[];  // "Stack trace is:\n"
extern const char g_hkPathSeparators_002B0598[];   // "/\\"
PON_REF(0x002B0534, &g_hkBannerLine_002B0534);
PON_REF(0x002B051C, &g_hkBannerBuild_002B051C);
PON_REF(0x002B04FC, &g_hkBannerInit_002B04FC);
PON_REF(0x002B04DC, &g_hkBannerLine2_002B04DC);
PON_REF(0x002B05C8, &g_hkErrorFmtId_002B05C8);
PON_REF(0x002B05B0, &g_hkErrorOpen_002B05B0);
PON_REF(0x002B05B8, &g_hkErrorIdClose_002B05B8);
PON_REF(0x002B05BC, &g_hkErrorTextOpen_002B05BC);
PON_REF(0x002B05C4, &g_hkErrorTextClose_002B05C4);
PON_REF(0x002B059C, &g_hkErrorStackTrace_002B059C);
PON_REF(0x002B0598, &g_hkPathSeparators_002B0598);

extern const void* const g_hkBaseObjectVftable_0029EAFC[];   // RTTI hkBaseObject
PON_REF(0x0029EAFC, &g_hkBaseObjectVftable_0029EAFC);

// Placement new (constructs in given storage).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// The game's untracked operator new (SXAlloc.cpp).
void* SXAlloc_New_00046D72(unsigned int size);
PON_REF(0x00046D72, &SXAlloc_New_00046D72);

// The build number the banner prints.
enum { HK_BUILD_NUMBER = 0x0131CB47 };

// ---- classes -------------------------------------------------------------------------------------
// The singleton created last by the list (instance 0x0037B1B0, vftable
// 0x002B0554): init calls its slot 1 (the empty 0x001D66A0) once the
// singletons exist. Name hypothesis.
class hkBaseSystemHook : public hkReferencedObject {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    ~hkBaseSystemHook();          // the folded 0x001835D0
    virtual void onInit();        // slot 1
    static hkReferencedObject* create();
};
extern hkBaseSystemHook* g_hkBaseSystemHook_0037B1B0;
PON_REF(0x0037B1B0, &g_hkBaseSystemHook_0037B1B0);

// The default error handler's tables: messages disabled at a source position
// (file name without its path, line; with a count of disables) and by id.
struct hkErrorFileLine {
    const char* m_file;
    int m_line;
};
struct hkErrorFileLineEntry {
    const char* m_file;
    int m_line;
    int m_count;
};
struct hkErrorIdEntry {
    int m_id;
    int m_value;
};
// Out-of-line map methods over the arrays (linear search; file names compared
// case-insensitively, lines first).
struct hkErrorFileLineMap : public hkArray<hkErrorFileLineEntry> {
    int* find(const hkErrorFileLine& key);          // 0x00183C00
    int* getOrInsert(const hkErrorFileLine& key);   // 0x00183F20
    int remove(const hkErrorFileLine& key);         // 0x00184020: HK_FAILURE when absent
};
struct hkErrorIdMap : public hkArray<hkErrorIdEntry> {
    int remove(const int& id);                      // 0x00183D90
    int* getOrInsert(const int& id);                // 0x00183DE0
};

class hkDefaultError : public hkError {
public:
    HK_DECLARE_ALLOCATOR(HK_MEMCLASS_SYSTEM)
    hkDefaultError() {
        m_disabledAt.m_data = NULL;
        m_disabledAt.m_size = 0;
        m_disabledAt.m_capacityAndFlags = (s32)0x80000000;
        m_disabledIds.m_data = NULL;
        m_disabledIds.m_size = 0;
        m_disabledIds.m_capacityAndFlags = (s32)0x80000000;
    }
    ~hkDefaultError();
    void assertMessage(const char* type, int id, const char* text, const char* file, int line) override;
    void errorMessage(const char* type, int id, const char* text, const char* file, int line) override;
    void warningMessage(const char* type, int id, const char* text, const char* file, int line) override;
    void setEnabled(int id, hkBool enabled) override;
    hkBool* isEnabled(hkBool* result, int id) override;
    void disableAssertAt(const char* file, int line) override;
    void disableErrorAt(const char* file, int line) override;
    void disableWarningAt(const char* file, int line) override;
    void enableAssertAt(const char* file, int line) override;
    void enableErrorAt(const char* file, int line) override;
    void enableWarningAt(const char* file, int line) override;
    virtual void showMessage(const char* type, int id, const char* text, const char* file, int line,
                             hkBool withStackTrace);   // 12
    virtual void print(const char* text);              // 13
    virtual const char* stripPath(const char* file);   // 14
    // Callers read the result through the returned pointer: explicit.
    hkBool* isDisabled(hkBool* result, const char* file, int line, int id);   // 0x00183B70

    hkErrorFileLineMap m_disabledAt;   // 0x08
    hkErrorIdMap m_disabledIds;        // 0x14
};
PON_SIZE(hkDefaultError, 0x20);

struct hkBaseSystem {
    static void printBanner();         // 0x00183510
    static void initSingletons();      // 0x00183610
    static void quitSingletons();      // 0x00183740
    static int quit();                 // 0x00183850: HK_SUCCESS
    static int init();                 // 0x00184100: HK_SUCCESS
};

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "console": the console singleton (0x4C000000) with a stub vftable whose
// getOut / getError (slots 1 / 2) return the stream 0x4C100000 (config/stub_stack_bytes.d/hkBaseSystem.tsv).
// PON_FIXTURE console: poke=0x0037B1A8:0x4C000000 poke=0x4C000000:0x4A570000 poke=0x4A570004:0x5A570004
// PON_FIXTURE console: poke=0x4A570008:0x5A570008 stub=0x5A570004:0x4C100000 stub=0x5A570008:0x4C100000
// "self": the default error handler (its vftable, so the slots 12-14 run as calls into the original).
// PON_FIXTURE self: poke=0x4F000100:0x002B055C
// "maps": its tables: positions at 0x4D000000 (12-byte entries), ids at 0x4D100000.
// PON_FIXTURE maps: poke=0x4F000108:0x4D000000 poke=0x4F00010C:{0|1|2} poke=0x4F000110:{2|0x80000002}
// PON_FIXTURE maps: poke=0x4D000000:0x40400100 poke=0x4D000004:{7|10} poke=0x4D000008:{0|1|3}
// PON_FIXTURE maps: poke=0x4D00000C:0x40400100 poke=0x4D000010:{10|12} poke=0x4D000014:{0|2}
// PON_FIXTURE maps: poke=0x4F000114:0x4D100000 poke=0x4F000118:{0|1|2} poke=0x4F00011C:{2|0x80000002}
// PON_FIXTURE maps: poke=0x4D100000:{5|9} poke=0x4D100004:1 poke=0x4D100008:{9|0x77} poke=0x4D10000C:1
// "map": `this` is the position table itself (the map methods).
// PON_FIXTURE map: poke=0x4F000100:0x4D000000 poke=0x4F000104:{0|1|2} poke=0x4F000108:{2|0x80000002|1|0}
// PON_FIXTURE map: poke=0x4D000000:0x40400100 poke=0x4D000004:{7|10} poke=0x4D000008:{0|1|3}
// PON_FIXTURE map: poke=0x4D00000C:0x40400100 poke=0x4D000010:{10|12} poke=0x4D000014:{0|2}

// ---- the folded empty destructor ------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001835D0) void __thiscall hkBaseObject_emptyDestructor_001835D0(hkBaseObject* self) {
    *(const void* const**)self = g_hkBaseObjectVftable_0029EAFC;
}

// ---- base system ----------------------------------------------------------------------------------
// (The getOut stub takes no argument: the format pushed before it is masked.)
// PON_TEST: ret=void use=console poke=0x0037B1B5:{0|1|2} argmask=0x5A570004:0:0 argmask=0x5A570004:1:0
PON_FUNC(0x00183510) void hkBaseSystem::printBanner() {
    if (g_hkBaseSystemPrintBanner_0037B1B5 == 1) {
        hkSingleton<hkConsole>::s_instance->getOut()->printf(g_hkBannerLine_002B0534);
        hkSingleton<hkConsole>::s_instance->getOut()->printf(g_hkBannerBuild_002B051C, HK_BUILD_NUMBER);
        hkSingleton<hkConsole>::s_instance->getOut()->printf(g_hkBannerInit_002B04FC);
        hkSingleton<hkConsole>::s_instance->getOut()->printf(g_hkBannerLine2_002B04DC);
        hkSingleton<hkConsole>::s_instance->getOut()->flush();
    }
}

// Creates the singletons of the list in order; one whose creation function
// returns NULL (it needs another singleton) is taken out of the list and
// retried after the others until all exist, being linked back in creation
// order.
// "list": three nodes at 0x4B000000 / 10 / 20 with instance slots at 0x4B100000..08.
// PON_TEST: ret=void use=mem seeds=128 poke=0x0037B1B8:{0|0x4B000000}
// PON_TEST: poke=0x4B000000:0x5A580000 poke=0x4B000004:{0|0x4B000010} poke=0x4B000008:0x4B100000
// PON_TEST: poke=0x4B000010:0x5A580010 poke=0x4B000014:{0|0x4B000020} poke=0x4B000018:0x4B100004
// PON_TEST: poke=0x4B000020:0x5A580020 poke=0x4B000024:0 poke=0x4B000028:0x4B100008
// PON_TEST: poke=0x4B100000:{0|0x4C000000} poke=0x4B100004:0 poke=0x4B100008:{0|0x4C000008}
// PON_TEST: stub=0x5A580000:{0|0x4C200000} stub=0x5A580010:0/0/0x4C200010 stub=0x5A580020:{0x4C200020|0}/0x4C200020
// PON_TEST: out=0x00184D90:0@0:0x4B300000 out=0x00184D90:0@8:{4|0x80000004}
// PON_TEST: argmask=0x5A580000:0:0 argmask=0x5A580000:1:0 argmask=0x5A580000:2:0 argmask=0x5A580000:3:0
// PON_TEST: argmask=0x5A580000:4:0 argmask=0x5A580000:5:0 argmask=0x5A580010:0:0 argmask=0x5A580010:1:0
// PON_TEST: argmask=0x5A580010:2:0 argmask=0x5A580010:3:0 argmask=0x5A580010:4:0 argmask=0x5A580010:5:0
// PON_TEST: argmask=0x5A580020:0:0 argmask=0x5A580020:1:0 argmask=0x5A580020:2:0 argmask=0x5A580020:3:0
// PON_TEST: argmask=0x5A580020:4:0 argmask=0x5A580020:5:0
PON_FUNC(0x00183610) void hkBaseSystem::initSingletons() {
    hkArray<hkSingletonInitNode*> retry;
    retry.m_data = NULL;
    retry.m_size = 0;
    retry.m_capacityAndFlags = (s32)0x80000000;
    hkSingletonInitNode** prev = &g_hkSingletonList_0037B1B8;
    hkSingletonInitNode* node = g_hkSingletonList_0037B1B8;
    while (node) {
        if (*node->m_value == NULL) {
            hkReferencedObject* object = node->m_createFunc();
            if (object == NULL) {
                if (retry.m_size == (retry.m_capacityAndFlags & 0x7FFFFFFF))
                    hkArrayUtil::reserveMore(&retry, 4);
                retry.m_data[retry.m_size] = node;
                retry.m_size++;
                hkSingletonInitNode* next = node->m_next;
                (*prev)->m_next = NULL;
                *prev = next;
                node = next;
                continue;
            }
            *node->m_value = object;
        }
        prev = &node->m_next;
        node = *prev;
    }
    while (retry.m_size != 0) {
        for (int i = retry.m_size - 1; i >= 0; i--) {
            hkSingletonInitNode* n = retry.m_data[i];
            hkReferencedObject* object = n->m_createFunc();
            if (object) {
                *n->m_value = object;
                *prev = n;
                retry.m_size--;
                retry.m_data[i] = retry.m_data[retry.m_size];
                prev = &n->m_next;
            }
        }
    }
    if (retry.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(retry.m_data, (retry.m_capacityAndFlags & 0x7FFFFFFF) * 4,
                                             HK_MEMCLASS_ARRAY);
}

// Releases the singletons in reverse list order and clears their slots.
// PON_TEST: ret=void use=mem poke=0x0037B1B8:{0|0x4B000000}
// PON_TEST: poke=0x4B000004:{0|0x4B000010} poke=0x4B000008:0x4B100000 poke=0x4B000014:0 poke=0x4B000018:0x4B100004
// PON_TEST: poke=0x4B100000:0x4C000000 poke=0x4B100004:0x4C000010 poke=0x4C000000:0x4A540000
// PON_TEST: poke=0x4C000010:0x4A540000 poke=0x4A540000:0x5A540000 poke=0x4C000004:{0x10008|0x20008}
// PON_TEST: poke=0x4C000014:{0x10008|0x20008} out=0x00184D20:0@0:0x4B300000 out=0x00184D20:0@8:{1|0x10|0x80000010}
// PON_TEST: out=0x00184D90:0@0:0x4B300000 out=0x00184D90:0@8:0x20
PON_FUNC(0x00183740) void hkBaseSystem::quitSingletons() {
    hkArray<hkSingletonInitNode*> nodes;
    nodes.m_data = NULL;
    nodes.m_size = 0;
    nodes.m_capacityAndFlags = (s32)0x80000000;
    hkArrayUtil::reserve(&nodes, 0x10, 4);
    for (hkSingletonInitNode* node = g_hkSingletonList_0037B1B8; node; node = node->m_next) {
        if (nodes.m_size == (nodes.m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(&nodes, 4);
        nodes.m_data[nodes.m_size] = node;
        nodes.m_size++;
    }
    for (int i = nodes.m_size - 1; i >= 0; i--) {
        (*nodes.m_data[i]->m_value)->removeReference();
        *nodes.m_data[i]->m_value = NULL;
    }
    if (nodes.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(nodes.m_data, (nodes.m_capacityAndFlags & 0x7FFFFFFF) * 4,
                                             HK_MEMCLASS_ARRAY);
}

// The inline hkSingleton<T>::replaceInstance.
template <class T>
static inline void hkBaseSystem_replaceSingleton(T*& instance, T* object) {
    if (instance)
        instance->removeReference();
    instance = object;
}

// PON_TEST: ret=int poke=0x0037B1B4:{0|1|2} poke=0x0037B1A4:{0|0x4C000000} poke=0x0037B1A8:{0|0x4C000010}
// PON_TEST: poke=0x0037B1AC:{0|0x4C000020} poke=0x4C000000:0x4A540000 poke=0x4C000010:0x4A540000
// PON_TEST: poke=0x4C000020:0x4A540000 poke=0x4A540000:0x5A540000 poke=0x4C000004:{0x10008|0x20008}
// PON_TEST: poke=0x4C000014:{0x10008|0x20008} poke=0x4C000024:{0x10008|0x20008}
PON_FUNC(0x00183850) int hkBaseSystem::quit() {
    if (g_hkBaseSystemInitialized_0037B1B4 == 1) {
        quitSingletons();
        hkBaseSystem_replaceSingleton<hkError>(hkSingleton<hkError>::s_instance, NULL);
        hkBaseSystem_replaceSingleton<hkConsole>(hkSingleton<hkConsole>::s_instance, NULL);
        hkBaseSystem_replaceSingleton<hkStreambufFactory>(hkSingleton<hkStreambufFactory>::s_instance, NULL);
        hkMemory::replaceInstance(NULL);
        g_hkBaseSystemInitialized_0037B1B4 = 0;
    }
    return 0;
}

// The hook singleton's creation function (list node 0x002E4714).
// PON_TEST: ret=ptr use=mem stub=0x00182EE0:0x4C000000
PON_FUNC(0x001838E0) hkReferencedObject* hkBaseSystemHook::create() {
    return new hkBaseSystemHook;
}

// Starts the base system: the pool memory, the stream factory, the console and
// the default error handler (each replacing a previous one), the listed
// singletons, then the hook and the banner.
// PON_TEST: ret=int use=mem poke=0x0037B1B4:{0|0|1} poke=0x0037B1A4:{0|0x4C000000} poke=0x0037B1A8:{0|0x4C000010}
// PON_TEST: poke=0x0037B1AC:{0|0x4C000020} poke=0x4C000000:0x4A540000 poke=0x4C000010:0x4A540000
// PON_TEST: poke=0x4C000020:0x4A540000 poke=0x4A540000:0x5A540000 poke=0x4C000004:{0x10008|0x20008}
// PON_TEST: poke=0x4C000014:{0x10008|0x20008} poke=0x4C000024:{0x10008|0x20008}
// PON_TEST: poke=0x0037B1B0:0x4C000030 poke=0x4C000030:0x4A590000 poke=0x4A590004:0x5A590004
// PON_TEST: stub=0x00046D72:{0x4B000000|0} stub=0x00182EE0:0x4B100000/0x4B200000/0x4B300000
PON_FUNC(0x00184100) int hkBaseSystem::init() {
    if (g_hkBaseSystemInitialized_0037B1B4 == 0) {
        void* p = SXAlloc_New_00046D72(sizeof(hkPoolMemory));
        hkMemory::replaceInstance(p ? new (p) hkPoolMemory() : NULL);
        hkBaseSystem_replaceSingleton<hkStreambufFactory>(hkSingleton<hkStreambufFactory>::s_instance,
                                                          new hkDefaultStreambufFactory());
        hkBaseSystem_replaceSingleton<hkConsole>(hkSingleton<hkConsole>::s_instance, new hkDefaultConsole());
        hkBaseSystem_replaceSingleton<hkError>(hkSingleton<hkError>::s_instance, new hkDefaultError());
        initSingletons();
        g_hkBaseSystemHook_0037B1B0->onInit();
        g_hkBaseSystemInitialized_0037B1B4 = 1;
        printBanner();
    }
    return 0;
}

// ---- the default error handler -------------------------------------------------------------------
// Slot 14: the file name without its directories ('/' and '\\').
// PON_TEST: conv=thiscall args=str:a/b\\c.cpp|x.cpp|d\\e/f.h| ret=ptr
PON_FUNC(0x00183910) const char* hkDefaultError::stripPath(const char* file) {
    for (int i = 0; i < 2; i++) {
        const char* p = hkString::strRchr(file, g_hkPathSeparators_002B0598[i]);
        if (p)
            file = p + 1;
    }
    return file;
}

// The stack trace lines go to slot 13 (a callback of the tracer).
// PON_TEST: args=ptr,ptr ret=void poke=0x40100100:0x4A5A0000 poke=0x4A5A0034:0x5A5A0034
PON_FUNC(0x00183AE0) void hkDefaultError_printLine(const char* line, void* context) {
    ((hkDefaultError*)context)->print(line);
}

// Slot 12: "file(line): [0xid] type : 'text'" (formatted in a 0x200-byte
// buffer), then, for fatal messages, the stack (frames 2 and up).
// PON_TEST: conv=thiscall args=ptr,int,ptr,ptr,int,{0|1|0x100} ret=void use=self
// PON_TEST: stub=0x00184510:this stub=0x00184310:0x4C000000 stub=0x001842F0:0x4C000000 stub=0x00184360:0x4C000000
// PON_TEST: stub=0x00185620:this stub=0x001855E0:{0|2|3|20} argmask=0x00184510:2:0xFF
PON_FUNC(0x00183950) void hkDefaultError::showMessage(const char* type, int id, const char* text, const char* file,
                                                      int line, hkBool withStackTrace) {
    char idBuf[16];
    hkString::sprintf(idBuf, g_hkErrorFmtId_002B05C8, id);
    char buf[0x200];
    hkOstream os(buf, 0x200, true);
    os << file << '(' << line << g_hkErrorOpen_002B05B0 << idBuf << g_hkErrorIdClose_002B05B8 << type
       << g_hkErrorTextOpen_002B05BC << text << g_hkErrorTextClose_002B05C4;
    print(buf);
    if (withStackTrace.m_bool) {
        hkStackTracer tracer;
        u32 trace[20];
        int n = tracer.getStackTrace(trace, 20);
        if (n > 2) {
            print(g_hkErrorStackTrace_002B059C);
            tracer.dumpStackTrace(trace + 2, n - 2, hkDefaultError_printLine, this);
        }
    }
}

// Slot 13: to the console's error stream.
// PON_TEST: conv=thiscall args=ptr ret=void use=console stub=0x00184310:0x4C100000 argmask=0x5A570008:0:0
PON_FUNC(0x00183AF0) void hkDefaultError::print(const char* text) {
    hkFlush(*hkSingleton<hkConsole>::s_instance->getError() << text);
}

static inline int* hkDefaultError_findId(hkErrorIdMap& ids, int id) {
    for (int i = 0; i < ids.m_size; i++) {
        if (ids.m_data[i].m_id == id)
            return &ids.m_data[i].m_value;
    }
    return NULL;
}

// Slot 5: enabled unless the id is in the table.
// PON_TEST: conv=thiscall args=ptr,{5|9|0x77|0} ret=ptr use=maps
PON_FUNC(0x00183B20) hkBool* hkDefaultError::isEnabled(hkBool* result, int id) {
    result->m_bool = hkDefaultError_findId(m_disabledIds, id) == NULL;
    return result;
}

// Whether a message is suppressed: by its position or by its id.
// PON_TEST: conv=thiscall args=ptr,ptr,{7|10|12},{5|9|0x77} ret=ptr use=maps
// PON_TEST: poke=0x4F000100:0x4A5B0000 poke=0x4A5B0038:0x5A5B0038 stub=0x5A5B0038:0x40400100 stub=0x00183C00:{0|0x4D000008}
PON_FUNC(0x00183B70) hkBool* hkDefaultError::isDisabled(hkBool* result, const char* file, int line, int id) {
    hkErrorFileLine key;
    key.m_file = stripPath(file);
    key.m_line = line;
    if (m_disabledAt.find(key) || hkDefaultError_findId(m_disabledIds, id))
        result->m_bool = true;
    else
        result->m_bool = false;
    return result;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr use=map poke=0x40000100:0x40400100 poke=0x40000104:{7|10|12}
// PON_TEST: stub=0x00185180:{0|1|0}
PON_FUNC(0x00183C00) int* hkErrorFileLineMap::find(const hkErrorFileLine& key) {
    for (int i = 0; i < m_size; i++) {
        if (m_data[i].m_line == key.m_line && hkString::strCasecmp(m_data[i].m_file, key.m_file) == 0)
            return &m_data[i].m_count;
    }
    return NULL;
}

// Slots 1 and 2 (one function): a message that is not suppressed is shown
// with the stack, then the program stops (a write to address 0).
// PON_TEST: conv=thiscall args=ptr,int,ptr,ptr,int ret=void
// PON_TEST: poke=0x4F000100:0x4A5B0000 poke=0x4A5B0030:0x5A5B0030 stub=0x00183B70:{0x40500100}
// PON_TEST: poke=0x40500100:{0|1|0x101} argmask=0x5A5B0030:5:0xFF
PON_FUNC(0x00183C60) void hkDefaultError::assertMessage(const char* type, int id, const char* text, const char* file,
                                                        int line) {
    hkBool disabled;
    if (!isDisabled(&disabled, file, line, id)->m_bool) {
        showMessage(type, id, text, file, line, true);
#ifdef PON_PORT
        __builtin_trap();
#else
        *(volatile int*)0 = 0;
#endif
    }
}

// Slot 3: shown without the stack; execution goes on.
// PON_TEST: conv=thiscall args=ptr,int,ptr,ptr,int ret=void
// PON_TEST: poke=0x4F000100:0x4A5B0000 poke=0x4A5B0030:0x5A5B0030 stub=0x00183B70:{0x40500100}
// PON_TEST: poke=0x40500100:{0|1|0x101} argmask=0x5A5B0030:5:0xFF
PON_FUNC(0x00183CB0) void hkDefaultError::warningMessage(const char* type, int id, const char* text,
                                                         const char* file, int line) {
    hkBool disabled;
    if (!isDisabled(&disabled, file, line, id)->m_bool)
        showMessage(type, id, text, file, line, false);
}

// Slot 4: an enabled id leaves the table, a disabled one enters it.
// PON_TEST: conv=thiscall args={5|9|0x77|0},{0|1|0x100} ret=void use=maps
PON_FUNC(0x00183D00) void hkDefaultError::setEnabled(int id, hkBool enabled) {
    if (enabled.m_bool) {
        if (hkDefaultError_findId(m_disabledIds, id))
            m_disabledIds.remove(id);
    } else {
        if (!hkDefaultError_findId(m_disabledIds, id))
            *m_disabledIds.getOrInsert(id) = 1;
    }
}

// Removes an id (searching from the end; the last entry takes its place).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x40000100:{5|9|0x77|0}
// PON_TEST: poke=0x4F000100:0x4D100000 poke=0x4F000104:{0|1|2} poke=0x4D100000:{5|9} poke=0x4D100004:1
// PON_TEST: poke=0x4D100008:{9|0x77} poke=0x4D10000C:3
PON_FUNC(0x00183D90) int hkErrorIdMap::remove(const int& id) {
    for (int i = m_size - 1; i >= 0; i--) {
        if (m_data[i].m_id == id) {
            m_size--;
            m_data[i] = m_data[m_size];
            return 0;
        }
    }
    return 1;
}

// The value of an id, a new uninitialised one when absent (the array grows to
// twice its capacity or at least by one).
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000100:{5|9|0x77|0}
// PON_TEST: poke=0x4F000100:0x4D100000 poke=0x4F000104:{0|1|2} poke=0x4F000108:{2|0x80000002|1|0}
// PON_TEST: poke=0x4D100000:{5|9} poke=0x4D100008:{9|0x77} out=0x00184D20:0@0:0x4D200000
PON_FUNC(0x00183DE0) int* hkErrorIdMap::getOrInsert(const int& id) {
    int size = m_size;
    for (int i = 0; i < m_size; i++) {
        if (m_data[i].m_id == id)
            return &m_data[i].m_value;
    }
    int newSize = size + 1;
    int capacity = m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < newSize) {
        capacity *= 2;
        if (newSize >= capacity)
            capacity = newSize;
        hkArrayUtil::reserve(this, capacity, sizeof(hkErrorIdEntry));
    }
    m_size = newSize;
    m_data[size].m_id = id;
    return &m_data[size].m_value;
}

// Frees both tables' storage.
// PON_TEST: conv=thiscall ret=void use=mem use=maps
PON_FUNC(0x00183E90) hkDefaultError::~hkDefaultError() {
    if (m_disabledIds.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_disabledIds.m_data,
                                             (m_disabledIds.m_capacityAndFlags & 0x7FFFFFFF) * 8, HK_MEMCLASS_ARRAY);
    if (m_disabledAt.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_disabledAt.m_data,
                                             (m_disabledAt.m_capacityAndFlags & 0x7FFFFFFF) * 0xC, HK_MEMCLASS_ARRAY);
}
// 0x00183E60 is the deleting destructor (memory class 0x13).

// PON_TEST: conv=thiscall args=ptr ret=ptr use=map poke=0x40000100:0x40400100 poke=0x40000104:{7|10|12}
// PON_TEST: stub=0x00185180:{0|1|0} out=0x00184D20:0@0:0x4D200000
PON_FUNC(0x00183F20) int* hkErrorFileLineMap::getOrInsert(const hkErrorFileLine& key) {
    for (int i = 0; i < m_size; i++) {
        if (m_data[i].m_line == key.m_line && hkString::strCasecmp(m_data[i].m_file, key.m_file) == 0)
            return &m_data[i].m_count;
    }
    int size = m_size;
    int newSize = size + 1;
    int capacity = m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < newSize) {
        capacity *= 2;
        if (newSize >= capacity)
            capacity = newSize;
        hkArrayUtil::reserve(this, capacity, sizeof(hkErrorFileLineEntry));
    }
    m_size = newSize;
    hkErrorFileLineEntry* e = &m_data[size];
    e->m_file = key.m_file;
    e->m_line = key.m_line;
    return &e->m_count;
}

// Slots 6-8 (one function): disables a position (counts repeated disables).
// PON_TEST: conv=thiscall args=ptr,int ret=void poke=0x4F000100:0x4A5B0000 poke=0x4A5B0038:0x5A5B0038
// PON_TEST: stub=0x5A5B0038:0x40400100 stub=0x00183C00:{0|0x4D000008} stub=0x00183F20:0x4D000008
PON_FUNC(0x00183FC0) void hkDefaultError::disableAssertAt(const char* file, int line) {
    hkErrorFileLine key;
    key.m_file = stripPath(file);
    key.m_line = line;
    if (!m_disabledAt.find(key))
        *m_disabledAt.getOrInsert(key) = 1;
    else
        ++*m_disabledAt.getOrInsert(key);
}

// PON_TEST: conv=thiscall args=ptr ret=int use=map poke=0x40000100:0x40400100 poke=0x40000104:{7|10|12}
// PON_TEST: stub=0x00185180:{0|1|0}
PON_FUNC(0x00184020) int hkErrorFileLineMap::remove(const hkErrorFileLine& key) {
    for (int i = m_size - 1; i >= 0; i--) {
        if (m_data[i].m_line == key.m_line && hkString::strCasecmp(m_data[i].m_file, key.m_file) == 0) {
            m_size--;
            m_data[i] = m_data[m_size];
            return 0;
        }
    }
    return 1;
}

// Slots 9-11 (one function): re-enables a disabled position; the entry goes
// when its count was already 0.
// PON_TEST: conv=thiscall args=ptr,int ret=void poke=0x4F000100:0x4A5B0000 poke=0x4A5B0038:0x5A5B0038
// PON_TEST: stub=0x5A5B0038:0x40400100 stub=0x00183C00:{0|0x4D000008} stub=0x00183F20:0x4D000008
// PON_TEST: poke=0x4D000008:{0|1|2}
PON_FUNC(0x001840A0) void hkDefaultError::enableAssertAt(const char* file, int line) {
    hkErrorFileLine key;
    key.m_file = stripPath(file);
    key.m_line = line;
    if (m_disabledAt.find(key)) {
        int* count = m_disabledAt.getOrInsert(key);
        if ((*count)-- == 0)
            m_disabledAt.remove(key);
    }
}
