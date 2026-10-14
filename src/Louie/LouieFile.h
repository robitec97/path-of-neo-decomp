// LouieFile.h - the Louie UI library's file ("screen") class and the types of
// Z:\M3\Code\Louie\LouieFile.cpp (0x001383B3-...): resource lists (fonts, texts, materials),
// variables, hooks, the controller remapping, movies on materials and the loader.
//
// Class names from RTTI: LouieFile (bases LouieLayerGroup / LouieLayerGroupContext at +4),
// CLouieResourceElement and its Font / Text / Material list elements. Everything else is
// descriptive. Overlays.h, LoadSaveManager.h and LouieManager.h have partial views of
// LouieFile of their own; this header is the file's own and is not included with them.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/General/MoviePlayer.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/SUString.h"
#include "SU/SU_LinkList.h"

// ---- resource list elements (vftable slot 0: Serialise) ---------------------------------
class CLouieResourceElement {
public:
    CLouieResourceElement();                          // 0x001388AB
    virtual void Serialise(sfSerialiser* s, sfFileHeader* header) = 0;   // pure (_purecall 0x001FA474)
    // The file name with the text path rule applied once (0x001388D0).
    SUString* GetPath();                              // 0x0013890E
    void GetName(char* out);                          // 0x00138922: strcpy of the path
    // ID, file name; with headers newer than version 26 also CRC, loadpoint (0), language
    // (0) and platform (-1 unless 0..6 when reading).
    void SerialiseCommon(sfSerialiser* s, sfFileHeader* header);   // 0x00138933

    s32 m_id;                     // 0x04: -1
    SUString m_path;              // 0x08
    s32 m_pathResolved;           // 0x0C
    s32 m_crc;                    // 0x10
    s32 m_platform;               // 0x14: -1
};
PON_SIZE(CLouieResourceElement, 0x18);

class LouieFontListElement : public CLouieResourceElement {
public:
    virtual void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x001389F3
};
class LouieTextListElement : public CLouieResourceElement {
public:
    LouieTextListElement();                           // 0x00138A25
    virtual void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00138A3B
    s32 m_18;                     // 0x18: -1
};
PON_SIZE(LouieTextListElement, 0x1C);
class LouieMaterialListElement : public CLouieResourceElement {
public:
    LouieMaterialListElement();                       // 0x00138A6D
    virtual void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00138A7F
};

// ---- (key, value) pairs in a growable array (SU_CommonFunctions.h) -----------------------
struct LouiePair {
    s32 m_key;
    s32 m_value;
    LouiePair();                                      // 0x00138AB1: (-1, -1)
};
struct LouiePairArray {
    LouiePair* m_data;            // 0x00
    s32 m_capacity;               // 0x04
    s32 m_count;                  // 0x08
    LouiePairArray(s32 capacity);                     // 0x00138ABB
};

// ---- the viewport (0x0030F8F0) ----------------------------------------------------------
struct LouieViewport {
    f32 m_00, m_04;               // 0x00
    u8 m_08[0x30 - 0x08];
    s32 m_30;                     // 0x30
    f32 m_34, m_38, m_3C, m_40, m_44, m_48;   // 0x34: 0.5, 0.2, 0.05, 0.1, 100, 45
    void SetDefaults();                               // 0x0013847B
};

struct LouieRenderObjectView;

// ---- the file ---------------------------------------------------------------------------
class LouieLayerGroupContext {
};
// The keyframe timeline (Louie\LouieKeyframe.cpp; 0xD0 bytes as a base of LouieFile).
class LouieLayerGroup : public LouieLayerGroupContext {
public:
    u8 m_lg[0xD0];
};

// The controller configuration selected / previously selected (0x002FBE10 / 0x002FBE14):
// two button indices (0..24) swapped in every file's remap table.
struct LouieControllerConfig {
    u8 m_00[0x28];
    s32 m_button0;                // 0x28
    s32 m_button1;                // 0x2C
};

// A layer group of the timeline (pending at +0x284).
struct LouieGroupRef {
    void Activate_001413EC();                         // 0x001413EC (LouieKeyframe.cpp)
    void Start_00142A4C();                            // 0x00142A4C (LouieKeyframe.cpp)
};

class LouieFile : public LouieLayerGroup {
public:
    virtual ~LouieFile();                             // 0: 0x0013C296 (scalar deleting)
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void OnFinished();                        // 4: 0x00138582
    virtual void OnUpdateControllerConfig();          // 5: 0x001384FB
    virtual void vf06();
    virtual void vf07();

    void SetActive(s32 active);                       // 0x001384DA
    void SetLinkedFile(LouieFile* file);              // 0x001385BB
    void AddMovie(LouieRenderObjectView* object);     // 0x00138615
    void StopOldMovies();                             // 0x001386D8
    void StopAllMovies();                             // 0x0013875A
    void ApplyPendingGroup();                         // 0x00138816

    u8 m_0D4[0xF4 - 0xD4];                            // 0x0D4: list (labels)
    MovieTextureFrame* m_movies[5];                   // 0x0F4: movie frames started this frame
    MovieTextureFrame* m_oldMovies[5];                // 0x108: ... last frame
    u8 m_11C[0x1EC - 0x11C];
    LouieGroupRef* m_currentGroup;                    // 0x1EC
    struct LouieMaterialLib* m_materials;             // 0x1F0: the file's texture library
    u8 m_1F4[0x210 - 0x1F4];
    s32 m_210;                                        // 0x210: cleared when deactivated
    LouieFile* m_linkedFile;                          // 0x214
    s32 m_218;                                        // 0x218: the linked file's +0x288
    u8 m_21C[0x25C - 0x21C];
    u32 m_flags;                                      // 0x25C: 1 active, 0x100, 0x400 restart when finished
    u8 m_260[0x284 - 0x260];
    LouieGroupRef* m_pendingGroup;                    // 0x284
    LouieGroupRef* m_group;                           // 0x288
    s16 m_buttonMap[25];                              // 0x28C: controller remapping
    u8 m_2BE[2];
};
PON_OFFSET(LouieFile, m_movies, 0xF4);
PON_OFFSET(LouieFile, m_currentGroup, 0x1EC);
PON_OFFSET(LouieFile, m_linkedFile, 0x214);
PON_OFFSET(LouieFile, m_flags, 0x25C);
PON_OFFSET(LouieFile, m_buttonMap, 0x28C);
PON_SIZE(LouieFile, 0x2C0);

// The texture library of a file (MoviePlayer.h's MovieTexture records).
struct LouieMaterialLib {
    u8 m_00[0x74];
    s32 m_count;                  // 0x74
    MovieTexture* FindByCrc(s32 crc, s32 a2);        // 0x000A8F8A
    MovieTexture* GetAt(s32 index, s32 a2);          // 0x000A8DD9
};

// ---- free functions ---------------------------------------------------------------------
void ScheduleLoadLevel(s32 level, s32 loadpoint, s32 unused, s32 loadGame);   // 0x001383B3
const char* Louie_GetLanguageName(s32 language);    // 0x00138460
void Louie_StripToFirstBackslash(SUString* path, char* out);   // 0x001385D4
void Louie_FormatTextPath(char* out, const char* path);        // 0x00138844
void Louie_ResolveTextPath(SUString* path, s32* resolved);     // 0x001388D0

// A render object of the timeline (LouieRenderObject.cpp): its material CRC at +0x1C.
struct LouieRenderObjectView {
    u8 m_00[0x1C];
    s32 m_material;               // 0x1C
};
