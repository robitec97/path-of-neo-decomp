// XBResource.cpp - Z:\M3\Code\Matrix\xbox\Code\General\XBResource.cpp (0x00156D4B-0x00156E90).
// See XBResource.h.
//
// Placement (observed): the __FILE__ string is used by Create (0x00156D5C); its
// .rdata is "XBSysMemData" and the __FILE__ string (0x002AC788-0x002AC7CB). The
// constructor 0x00156D4B precedes it (XBMain.cpp's dynamic initializer calls it
// for the bundle 0x00310308); the next unit (the XB file layer) starts at
// 0x00156E91.
#include "Matrix/xbox/Code/General/XBResource.h"

#define XBRESOURCE_FILE "Z:\\M3\\Code\\Matrix\\xbox\\Code\\General\\XBResource.cpp"   // __FILE__

extern "C" {
struct FILE;
FILE* fopen(const char* name, const char* mode);                       // 0x001FB424
unsigned int fread(void* buffer, unsigned int size, unsigned int count, FILE* file);   // 0x001FB52F
int fclose(FILE* file);                                                 // 0x001FB842
DWORD __stdcall GetLastError(void);
// D3D8 (config/symbols.d/SF_File_SXSystem.tsv).
void* __stdcall D3D_AllocContiguousMemory(u32 size, u32 alignment);
void __stdcall D3D_FreeContiguousMemory(void* pointer);
void __stdcall D3DResource_Register(void* resource, void* base);
}

void* operator new(unsigned int size, const char* file, int line) throw();     // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                                  // 0x0004697B

u32 XB_ResourceHeaderSize(void* resource);    // 0x00177A32 (XBFont.cpp)
PON_REF(0x00177A32, &XB_ResourceHeaderSize);
// The folded empty function: names an allocation in debug builds.
void XBResource_NameAllocation_00023ECD(const void* p, const char* name);
PON_REF(0x00023ECD, &XBResource_NameAllocation_00023ECD);

#define XPR_MAGIC 0x30525058   // "XPR0"
#define E_FAIL 0x80004005
#define E_INVALIDARG 0x80070057

struct XprHeader {
    u32 magic;              // "XPR0"
    u32 totalSize;          // header + data
    u32 headerSize;         // this header + the resource headers
};

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00156D4B) XBPackedResource::XBPackedResource() {
    m_sysMem = NULL;
    m_vidMem = NULL;
    m_count = 0;
    m_tags = NULL;
}

// Reads the bundle and registers its resources (user-data blocks, type bit 31,
// are skipped).
// PON_FIXTURE xpr: out=0x001FB52F:0:{0x30525058|0x30525058|0x30525057} out=0x001FB52F:0@4:{0x3000|0x2000|0}
// PON_FIXTURE xpr: out=0x001FB52F:0@8:{0x20C|0x40C|0}
// PON_TEST: conv=thiscall args=str:D:\\Resources.xpr,{0|1|3|4},ptr ret=int use=xpr
// PON_TEST: stub=0x001FB424:{0|0x4D000000|0x4D000000|0x4D000000} stub=0x00046D5B:0x4C000000
// PON_TEST: poke=0x4C000000:{0x00040001|0x80000000} poke=0x4C000004:{0x10|0}
// PON_TEST: poke=0x4C000018:{0x80000000|0x00040001} poke=0x4C00001C:{4|8}
// PON_TEST: stub=0x00177A32:{0x14|0x18} poke=0x4C00003C:0 poke=0x4C000040:0 poke=0x4C000044:0
PON_FUNC(0x00156D5C) s32 XBPackedResource::Create(const char* name, u32 count, void* tags) {
    FILE* file = fopen(name, "rb");
    if (file == NULL) {
        GetLastError();
        return (s32)E_FAIL;
    }
    XprHeader header;
    fread(&header, sizeof(header), 1, file);
    if (header.magic != XPR_MAGIC) {
        fclose(file);
        return (s32)E_INVALIDARG;
    }
    u32 sysSize = header.headerSize - sizeof(header);
    u32 vidSize = header.totalSize - header.headerSize;
    m_sysMem = (u8*)operator new(sysSize, XBRESOURCE_FILE, 0x5A);   // new u8[sysSize]
    XBResource_NameAllocation_00023ECD(m_sysMem, "XBSysMemData");
    m_vidMem = (u8*)D3D_AllocContiguousMemory(vidSize, 0x80);
    fread(m_sysMem, sysSize, 1, file);
    fread(m_vidMem, vidSize, 1, file);
    fclose(file);
    u8* resource = m_sysMem;
    for (u32 i = count; i != 0; i--) {
        if (resource[3] & 0x80) {
            resource += *(u32*)(resource + 4) + 8;   // user data: size, then the data
        } else {
            D3DResource_Register(resource, m_vidMem);
            resource += XB_ResourceHeaderSize(resource);
        }
    }
    m_count = count;
    m_tags = tags;
    return 0;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x4C000000} poke=0x4F000108:{0|0x4D000000}
PON_FUNC(0x00156E5C) void XBPackedResource::Destroy() {
    if (m_sysMem != NULL) {
        operator delete(m_sysMem);
        m_sysMem = NULL;
    }
    if (m_vidMem != NULL) {
        D3D_FreeContiguousMemory(m_vidMem);
        m_vidMem = NULL;
    }
    m_count = 0;
    m_tags = NULL;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00156E8C) XBPackedResource::~XBPackedResource() {
    Destroy();
}
