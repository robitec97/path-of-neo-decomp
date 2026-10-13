// SG_ShaderManager_Xbox.cpp - the Xbox shader manager (sgShaderManager_Xbox)
// and the std::string members it instantiated, 0x00172A69-0x001732E7.
//
// File name: hypothesis. The code has no __FILE__ string. It is a translation
// unit of its own (it has its own copy of the header-defined static string,
// 0x002E1D4C, between SG_Shader.cpp's 0x002E1CC8 and SG_ShaderUtility.cpp's
// 0x002E1D88), linked between SG\Shaders\SG_Shader.cpp and
// SG\Shaders\SG_ShaderUtility.cpp; the SG\Shaders files are linked in ASCII
// name order (SG_Shader.cpp < SG_ShaderUtility.cpp < SG_Shader_Background ...
// < SG_Shader_Skeleton), so its name sorts between those two, e.g.
// SG_ShaderManager_Xbox.cpp. See docs/findings/SG_Shader.md.
//
// In link order: std::char_traits<char>::find, the vertex declaration parser
// (D3DVSD tokens), the manager's slots, std::string compare / find / append /
// operator+, the shader assembler's include resolver, and the loading of the
// shader files (Shaders\<name>.xvu / .xpu, or the .vsh / .psh sources
// assembled with XGAssembleShader when 0x00367890 is set).
#include "SG/Shaders/SG_Shader.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

extern "C" void* memchr(const void* p, int c, unsigned int size);   // CRT (transparent)
extern "C" int memcmp(const void* a, const void* b, unsigned int size);

// Placement new (constructs in given storage; no allocation).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// ---- externals ------------------------------------------------------------------------
// The disc file object (Matrix\xbox: sfFile_Xbox, vftable 0x002ABE1C, 0x2C bytes);
// its slots are called directly on a local object.
class sfFile_Xbox {
public:
    sfFile_Xbox();                                          // 0x001551B9
    ~sfFile_Xbox();                                         // 0x001551E2
    u8 Open_00154EF4(const char* name, int mode);           // slot 1
    int Read_001550E3(void* data, int size);                // slot 4
    int GetLength_00155092();                               // slot 8
    u8 m_data[0x2C];
};
PON_REF(0x00154EF4, &sfFile_Xbox::Open_00154EF4);
PON_REF(0x001550E3, &sfFile_Xbox::Read_001550E3);
PON_REF(0x00155092, &sfFile_Xbox::GetLength_00155092);
// The read mode constant (SF_Serialiser.h: SF_MODE_READ...).
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);

// Game file helpers (SX2Game.cpp's names): the size of a file, and its contents
// in a new block.
u32 File_GetSize_001572E0(const char* name, bool inWad);
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x001572E0, &File_GetSize_001572E0);
PON_REF(0x001576CD, &File_Incbin_001576CD);

// std::string operator+(const string&, const string&) (an earlier file's instance).
DkString* DkConcat_0016D061(DkString* ret, const DkString& left, const DkString& right);
PON_REF(0x0016D061, &DkConcat_0016D061);
PON_REF(0x0016CBCC, static_cast<DkString& (DkString::*)(const DkString&, u32, u32)>(&DkString::append));

// XGRAPHICS (XDK).
struct XGBuffer;
typedef long(__cdecl* SASM_ResolverCallback)(void* userData, int isSystemInclude, const char* dir,
                                              const char* name, int a5, int a6, XGBuffer** resolved);
extern "C" long __stdcall XGAssembleShader(const char* sourceFileName, const void* srcData, u32 srcDataLen,
                                           u32 flags, XGBuffer** constants, XGBuffer** compiledShader,
                                           XGBuffer** errorLog, XGBuffer** listing,
                                           SASM_ResolverCallback resolver, void* resolverUserData,
                                           u32* shaderType);
PON_REF(0x00236F88, &XGAssembleShader);
extern "C" long __stdcall XGBufferCreate(u32 size, XGBuffer** buffer);
PON_REF(0x00232F7A, &XGBufferCreate);
extern "C" void* __stdcall XGBuffer_GetBufferPointer(XGBuffer* buffer);
PON_REF(0x0022F3F4, &XGBuffer_GetBufferPointer);
extern "C" long __stdcall D3DDevice_CreatePixelShader(const void* function, u32* handle);   // D3D8
PON_REF(0x0021D320, &D3DDevice_CreatePixelShader);

// The header-defined static (empty) string of this translation unit.
extern DkString g_emptyString_002E1D4C;
PON_REF(0x002E1D4C, &g_emptyString_002E1D4C);

void sgSafeDelete_0016A70A(void*& p);
PON_REF(0x0016A70A, &sgSafeDelete_0016A70A);

// ---- data ------------------------------------------------------------------------------
PON_DATA(0x00367890) u8 sgShaderManager_Xbox::s_assembleSources;

// ---- std::char_traits<char>::find -----------------------------------------------------------
struct DkCharTraits {
    static const char* find(const char* first, u32 count, const char& ch);
};
// PON_TEST: args=ptr,{0|1|4|16},ptr ret=ptr poke=0x40000100:0x64636261 poke=0x40100100:{0x63|0x7A|0x61}
PON_FUNC(0x00172A69) const char* DkCharTraits::find(const char* first, u32 count, const char& ch) {
    return (const char*)memchr(first, ch, count);
}

// ---- the vertex declaration ------------------------------------------------------------------
// The size in bytes of a D3DVSDT_* vertex data type (/GL: the type in EAX).
// PON_TEST: args={0x11|0x12|0x14|0x15|0x16|0x21|0x22|0x24|0x25|0x31|0x32|0x34|0x35|0x40|0x41|0x42|0x44|0x45|0x72|0|0x13|0x23|0x33|0x43|0x73|0xFF} ret=int seeds=128
PON_FUNC(0x00172A82) int sgGetVertexDataTypeSize(u32 type) {
    switch (type) {
    case 0x11: return 2;   // D3DVSDT_FLOAT1
    case 0x12: return 4;
    case 0x14: return 1;
    case 0x15: return 2;
    case 0x16: return 4;
    case 0x21: return 4;
    case 0x22: return 8;
    case 0x24: return 2;
    case 0x25: return 4;
    case 0x31: return 6;
    case 0x32: return 0xC;
    case 0x34: return 3;
    case 0x35: return 6;
    case 0x40: return 4;
    case 0x41: return 8;
    case 0x42: return 0x10;
    case 0x44: return 4;
    case 0x45: return 8;
    case 0x72: return 8;
    }
    RimTrace("GetVertexDataTypeSize() - Unrecognised data type");
    return 0;
}

// One vertex register of a parsed declaration (0x10 bytes).
struct sgVertexElement {
    u32 stream;      // 0x00
    u32 offset;      // 0x04: byte offset in the stream's vertex
    u32 type;        // 0x08: D3DVSDT_* (2 when unused)
    u8 m_0C;         // 0x0C
    u8 m_0D;         // 0x0D
};
PON_SIZE(sgVertexElement, 0x10);

// Turns a D3D vertex shader declaration (tokens up to D3DVSD_END) into 16
// register elements: D3DVSD_STREAM selects the stream, each D3DVSD_REG gives
// its register the stream, the stream's running offset and the data type.
// Neither the stream (0-15) nor the register (0-31) is range-checked: a stream
// above 3 makes the original write its running offset past the 4-entry local
// array into its caller's frame (and a register above 15 past the 16
// elements). The test keeps streams in 0-3 (stack layouts differ); registers up
// to 31 land in arena memory.
// PON_TEST: args=ptr,ptr ret=void seeds=128 stub=0x00172A82:{4|8|12|0}
// PON_TEST: poke=0x40100100:{0x20000000|0x20000003|0x40020000} poke=0x40100104:{0x40120000|0x40420001|0xFFFFFFFF}
// PON_TEST: poke=0x40100108:{0x40220005|0x20000002|0x6000000F} poke=0x4010010C:{0x400A001F|0x40720002}
// PON_TEST: poke=0x40100110:{0x20000001|0x40450003} poke=0x40100114:{0x40110004|0xFFFFFFFF} poke=0x40100118:0xFFFFFFFF
PON_FUNC(0x00172B05) void sgParseVertexDeclaration(sgVertexElement* elements, const u32* declaration) {
    u32 stream = 0;
    memset(elements, 0, 0x100);
    for (int i = 0; i < 16; i++)
        elements[i].type = 2;
    u32 offsets[4];
    offsets[0] = 0;
    offsets[1] = 0;
    offsets[2] = 0;
    offsets[3] = 0;
    while (*declaration != 0xFFFFFFFF) {
        u32 token = *declaration++;
        if (token >> 29 == 1) {
            stream = token & 0xF;
        } else if (token >> 29 == 2) {
            u32 type = (token >> 16) & 0xFF;
            int size = sgGetVertexDataTypeSize(type);
            sgVertexElement* element = &elements[token & 0x1F];
            u32 offset = offsets[stream];
            element->offset = offset;
            element->stream = stream;
            element->type = type;
            element->m_0C = 0;
            element->m_0D = 0;
            offsets[stream] = offset + size;
        }
    }
}

// ---- the manager ---------------------------------------------------------------------------
// The record fixture: the manager (`this`) with records 0x4C000000 / 0x4C000100.
// PON_FIXTURE recs: poke=0x4F000108:0x4D000000 poke=0x4D000000:0x4C000000 poke=0x4D000004:0x4C000100
// PON_FIXTURE recs: poke=0x4C00005C:{0|0x4A000000} poke=0x4C000060:{0x12345678|0}
// PON_FIXTURE recs: poke=0x4C00015C:{0x4A000100|0} poke=0x4C000160:{0|0x87654321}

// PON_TEST: conv=thiscall ret=void poke=0x002AEB84:0x5A5A5A5A
PON_FUNC(0x00172BA6) sgShaderManager_Xbox::~sgShaderManager_Xbox() {
    ;   // keeps the vptr store (clang drops it in an empty destructor)
}

// Slots 9-12: the record's pixel shader handle and vertex shader microcode.
// PON_TEST: conv=thiscall args={0|1} ret=int use=recs
PON_FUNC(0x00172BB1) u32 sgShaderManager_Xbox::GetPixelShader(u32 id) {
    return GetRecord(id)->m_pixelShader;
}

// PON_TEST: conv=thiscall args={0|1} ret=ptr use=recs
PON_FUNC(0x00172BC0) void* sgShaderManager_Xbox::GetVertexShader(u32 id) {
    return GetRecord(id)->m_vertexShader;
}

// PON_TEST: conv=thiscall args={0|1} ret=bool use=recs
PON_FUNC(0x00172BCF) u8 sgShaderManager_Xbox::HasPixelShader(u32 id) {
    return GetRecord(id)->m_pixelShader != 0;
}

// PON_TEST: conv=thiscall args={0|1} ret=bool use=recs
PON_FUNC(0x00172BE5) u8 sgShaderManager_Xbox::HasVertexShader(u32 id) {
    return GetRecord(id)->m_vertexShader != NULL;
}

// ---- std::string members ---------------------------------------------------------------------
// "string": `this` is a std::string with a heap buffer (0x40F00000) or its short
// buffer; both hold "abcdefghijklmnop" (and the heap one ".vsh" after it).
// PON_FIXTURE text: poke=0x40F00000:0x64636261 poke=0x40F00004:0x68676665 poke=0x40F00008:0x6C6B6A69 poke=0x40F0000C:0x706F6E6D
// PON_FIXTURE text: poke=0x40F00010:0x6873762E poke=0x40F00014:0 poke=0x4F000104:0x64636261 poke=0x4F000108:0x68676665
// PON_FIXTURE text: poke=0x4F00010C:0x6C6B6A69 poke=0x4F000110:0x00706F6E
// PON_FIXTURE string: use=text poke=0x4F000118:{15|16|0x40} poke=0x4F000104:{0x40F00000|0x64636261}
// PON_FIXTURE string: poke=0x4F000114:{0|3|15|20}

// compare(pos, count, s, sCount): memcmp of the common part, then the lengths.
// PON_TEST: conv=thiscall ret=int seeds=256 use=string stub=0x001F9114:0
// PON_TEST: args={0|1|3|16|21},{0|2|15|0xFFFFFFFF},{0x40F00000|0x40F00001|0x40F00003},{0|1|3|15|20}
PON_FUNC(0x00172BFB) int DkString::compare(u32 pos, u32 count, const char* s, u32 sCount) const {
    if (m_size < pos)
        _Xran();
    u32 n = m_size - pos;
    if (n < count)
        count = n;
    if (count != 0) {
        u32 len = count < sCount ? count : sCount;
        int result = memcmp(c_str() + pos, s, len);
        if (result != 0)
            return result;
    }
    return count < sCount ? -1 : count != sCount;
}

// find(s, pos, count): memchr for the first character, then memcmp.
// The memchr helper runs for real (a stubbed one returns pointers the search
// would walk from forever).
// PON_TEST: conv=thiscall ret=int seeds=256 use=string execute=0x00172A69
// PON_TEST: args={0x40F00000|0x40F00002|0x40F00010|0x40100100},{0|1|4|16|20},{0|1|2|4}
// PON_TEST: poke=0x40100100:0x6E6D6C6B
PON_FUNC(0x00172C7F) u32 DkString::find(const char* s, u32 pos, u32 count) const {
    if (count == 0 && pos <= m_size)
        return pos;
    u32 n;
    if (pos < m_size && count <= (n = m_size - pos)) {
        n -= count - 1;   // possible first positions
        const char* p = c_str() + pos;
        const char* q;
        while ((q = DkCharTraits::find(p, n, *s)) != NULL) {
            if (memcmp(q, s, count) == 0)
                return q - c_str();
            n -= q - p + 1;
            p = q + 1;
        }
    }
    return npos;
}

// PON_TEST: conv=thiscall args=ptr ret=int use=string stub=0x00172BFB:{0|1|0xFFFFFFFF}
// PON_TEST: poke=0x40000118:{15|16} poke=0x40000114:{0|7}
PON_FUNC(0x00172D1A) int DkString::compare(const DkString& right) const {
    return compare(0, m_size, right.c_str(), right.m_size);
}

// PON_TEST: conv=thiscall args=str:.vsh|abc|,{0|3|15} ret=int stub=0x00172C7F:{0|0xFFFFFFFF|5}
PON_FUNC(0x00172D3E) u32 DkString::find(const char* s, u32 pos) const {
    return find(s, pos, strlen(s));
}

// append(s, count): when s points into the string itself, appends that part
// of itself. The too-long case (_Xlen, stubbed: it throws) is reached with a
// size of 0xFFFFFFF8 and a count of 8, so the copy that follows stays small.
// PON_TEST: conv=thiscall ret=ptr seeds=256 use=string execute=0x00114CD1 stub=0x00115E4E:{0|1|1}
// PON_TEST: poke=0x4F000114:{0|3|20|0xFFFFFFF8} args={0x40F00002|0x4F000105|0x40100100},{0|1|3|8}
PON_FUNC(0x00172D5F) DkString& DkString::append(const char* s, u32 count) {
    if (_Inside(s))
        return append(*this, s - _Myptr(), count);
    if (npos - m_size <= count)
        _Xlen();
    if (count != 0) {
        u32 newSize = m_size + count;
        if (_Grow(newSize, false)) {
            memcpy(_Myptr() + m_size, s, count);
            _Eos(newSize);
        }
    }
    return *this;
}

// PON_TEST: conv=thiscall args=str:.vsh|Shaders\|xyz ret=ptr
PON_FUNC(0x00172DEF) DkString& DkString::append(const char* s) {
    return append(s, strlen(s));
}

// std::string operator+(const string&, const char*).
// PON_TEST: args=ptr,ptr,str:.vsh|.xpu ret=ptr stub=0x00172DEF:0x40300100
PON_FUNC(0x00172E0C) DkString* DkConcat(DkString* ret, const DkString& left, const char* right) {
    DkString result(left);
    new (ret) DkString(result.append(right));
    return ret;
}

// ---- shader assembly ----------------------------------------------------------------------------
// Storage for a std::string that a callee constructs: operator+ returns its
// result by value straight into the caller's object, which is therefore never
// default-constructed (destroyed explicitly where the original's scope ends).
struct DkStringStorage {
    alignas(4) char bytes[sizeof(DkString)];
    DkString* get() { return (DkString*)bytes; }
};

// The include resolver of XGAssembleShader: reads `dir + name` into a new
// XGBuffer. S_OK, or E_FAIL when the file cannot be opened or Read returns
// a positive value. The "failed to load" trace passes the std::string itself
// (by value) for its %s (an original slip).
struct DkStringBits {
    u32 w[7];
};
// PON_TEST: args=ptr,int,str:Shaders\|a,str:inc.vsh|b,int,int,ptr ret=int seeds=64
// PON_TEST: stub=0x00154EF4:{0|1|1} stub=0x00155092:{0|0x40} stub=0x001550E3:{0|0|4|0xFFFFFFFF}
// PON_TEST: stub=0x0016D061:0x40400100 out=0x0016D061:0@0x18:{15|16} out=0x0016D061:0@4:{0x41000000}
// PON_TEST: out=0x00232F7A:1:0x48000000
PON_FUNC(0x00172E5A) long sgSASM_ResolverCallbackFunction(void* userData, int isSystemInclude, const char* dir,
                                                         const char* name, int a5, int a6, XGBuffer** resolved) {
    sfFile_Xbox file;
    DkStringStorage pathStorage;
    DkConcat_0016D061(pathStorage.get(), DkString(dir), DkString(name));
    DkString& path = *pathStorage.get();
    long result;
    if (!file.Open_00154EF4(path.c_str(), g_sfOpenModeRead_002A0B30)) {
        RimTrace("sgSASM_ResolverCallbackFunction() - could not find include file %s", path.c_str());
        result = 0x80004005;   // E_FAIL
    } else {
        int size = file.GetLength_00155092();
        XGBufferCreate(size, resolved);
        if (file.Read_001550E3(XGBuffer_GetBufferPointer(*resolved), size) > 0) {
            RimTrace("sgSASM_ResolverCallbackFunction() - failed to load %s", *(DkStringBits*)&path);
            result = 0x80004005;
        } else {
            result = 0;
        }
    }
    path.~DkString();
    return result;
}

// Loads a shader file: NULL for the empty name or a missing file; else the
// file's contents, or (with s_assembleSources) the assembled microcode of the
// source (flags 0x800 when ".vsh" is found at any position other than 0, else
// 0x400), the source block being freed.
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=128 stub=0x00172D1A:{1|0|1|1}
// PON_TEST: stub=0x00172D3E:{0|0xFFFFFFFF|3} stub=0x001572E0:{0|0x40|0x40} stub=0x001576CD:{0x48000000}
// PON_TEST: poke=0x00367890:{0|1|1} stub=0x00236F88:{0|0|0x80004005} out=0x00236F88:5:0x47000000
// PON_TEST: poke=0x40000114:{0|4|9} poke=0x40000118:{15|16} poke=0x40000104:{0x41000000|0x64636261}
// PON_TEST: poke=0x002EFB0C:0x00023ECD
PON_FUNC(0x00172F80) void* sgShaderManager_Xbox::LoadShaderFile(const DkString& path) {
    if (path.compare(g_emptyString_002E1D4C) == 0)
        return NULL;
    int start = path.m_size - 5;
    if (start < 0)
        start = 0;
    u8 vertex = path.find(".vsh", start) != 0;
    sfFile_Xbox file;   // unused
    void* result;
    u32 size = File_GetSize_001572E0(path.c_str(), false);
    if (size == 0) {
        result = NULL;
    } else {
        void* source = File_Incbin_001576CD(path.c_str(), false, false);
        result = source;
        if (s_assembleSources) {
            u8 userData = 0;
            XGBuffer* compiled;
            XGBuffer* errors;
            long hr = XGAssembleShader(path.c_str(), source, size, vertex ? 0x800 : 0x400, NULL, &compiled,
                                       &errors, NULL, sgSASM_ResolverCallbackFunction, &userData, NULL);
            g_pfnFree(source);
            if (hr != 0) {
                RimTrace("sgShaderManager::LoadShaderFile() - Failed to compile %s", path.c_str());
                result = NULL;
            } else {
                result = XGBuffer_GetBufferPointer(compiled);
            }
        }
    }
    return result;
}

// "Shaders\" + name + (".vsh" or ".xvu").
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x00367890:{0|1} stub=0x00172E0C:this
// PON_TEST: stub=0x0016D061:0x40400100 stub=0x00172F80:{0|0x48000000}
PON_FUNC(0x001730B2) void* sgShaderManager_Xbox::LoadVertexShader(const DkString& name) {
    DkStringStorage pathStorage;
    DkConcat(pathStorage.get(), name, s_assembleSources ? ".vsh" : ".xvu");
    DkString& path = *pathStorage.get();
    {
        DkString shaders("Shaders\\");
        DkStringStorage prefixed;
        path.assign(*DkConcat_0016D061(prefixed.get(), shaders, path), 0, DkString::npos);   // operator= (the returned object)
        prefixed.get()->~DkString();
    }
    void* result = LoadShaderFile(path);
    path.~DkString();
    return result;
}

// path + (".psh" or ".xpu") (assigned to itself), then a D3D pixel shader from
// the microcode after its 4-byte header (0 when there is no file).
// PON_TEST: conv=thiscall args=ptr ret=int poke=0x00367890:{0|1} stub=0x00172F80:{0|0x48000000}
// PON_TEST: out=0x0021D320:1:{0x12345678|0x87654321}
PON_FUNC(0x0017315F) u32 sgShaderManager_Xbox::LoadPixelShader(const DkString& path) {
    DkStringStorage fileStorage;
    DkConcat(fileStorage.get(), path, s_assembleSources ? ".psh" : ".xpu");
    DkString& file = *fileStorage.get();
    file.assign(file, 0, DkString::npos);
    u8* data = (u8*)LoadShaderFile(file);
    u32 handle;   // the original keeps it in the `path` argument slot
    if (data != NULL) {
        D3DDevice_CreatePixelShader(data + 4, &handle);
    } else {
        handle = 0;
    }
    file.~DkString();
    return handle;
}

// (Re)loads every record's shaders: the vertex shader microcode when the
// record has a vertex shader name, the pixel shader from "Shaders\" + its name.
// PON_TEST: conv=thiscall ret=void seeds=64 use=recs poke=0x4F000100:0x002AEBE0 stub=0x00171A49:{0|1|2}
// PON_TEST: poke=0x4C000038:{0|5} poke=0x4C000054:{0|7} poke=0x4C000138:{3|0} poke=0x4C000154:{4|0}
// PON_TEST: stub=0x001730B2:{0x48000000|0} stub=0x0017315F:{0x12345678|0} stub=0x0016D061:this
PON_FUNC(0x001731E6) void sgShaderManager_Xbox::LoadShaders() {
    int count = GetShaderCount();
    for (int i = 0; i < count; i++) {
        sgShaderRecord* record = GetRecord(i);
        sgSafeDelete_0016A70A(record->m_vertexShader);
        if (record->m_vsName.m_size != 0)
            record->m_vertexShader = LoadVertexShader(record->m_vsName);
        else
            record->m_vertexShader = NULL;
        if (record->m_psName.m_size != 0) {
            DkStringStorage path;
            DkConcat_0016D061(path.get(), DkString("Shaders\\"), record->m_psName);
            record->m_pixelShader = LoadPixelShader(*path.get());
            path.get()->~DkString();
        } else {
            record->m_pixelShader = 0;
        }
    }
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AEBE0:0x5A5A5A5A
PON_FUNC(0x001732B2) sgShaderManager_Xbox::sgShaderManager_Xbox() {
    LoadShaders();
}

// 0x00172C63: sgShaderManager_Xbox's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_ShaderManager_Xbox.tsv).
