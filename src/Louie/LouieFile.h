// LouieFile.h - the Louie UI library's file ("screen") class and the types of
// Z:\M3\Code\Louie\LouieFile.cpp (0x001383B3-0x0013C2B1): resource lists (fonts, texts, materials),
// variables, messages, hooks, scenes / symbols (layer groups), the controller remapping, movies on
// materials and the loader.
//
// Class names from RTTI: LouieFile (bases LouieLayerGroup / LouieLayerGroupContext at +4),
// CLouieResourceElement and its Font / Text / Material list elements. The serialiser labels name
// most fields; everything else is descriptive. Overlays.h, LoadSaveManager.h and LouieManager.h
// have partial views of LouieFile of their own; this header is the file's own and is not
// included with them.
#pragma once
#include <pon/pon.h>

// This file's SU_LinkList instances were compiled with this spelling of the header's path.
#define SU_LINKLIST_FILE "z:/m3/code/SU/su_linklist.h"
// ... and its SUList instances with this one (the include path ran through SoGlo).
#define LOUIE_SULIST_FILE "z:\\m3\\code\\soglo\\..\\SU\\sulist.h"

#include "Matrix/Shared/General/MoviePlayer.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/SUString.h"
#include "SU/SU_LinkList.h"
#include "SU/SUList.h"
#include "Louie/LouieFont.h"
#include "Louie/LouieTree.h"
#include "Louie/LouieTextSource.h"

class LouieFile;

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
    LouieFontListElement();                           // 0x001391FF
    virtual void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x001389F3
    s32 m_fontId;                 // 0x18: the font's id in the shared table (not initialised)
};
PON_SIZE(LouieFontListElement, 0x1C);
class LouieTextListElement : public CLouieResourceElement {
public:
    LouieTextListElement();                           // 0x00138A25
    virtual void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00138A3B
    s32 m_18;                     // 0x18: -1; the text group id (0x0013AA66)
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
struct LouiePairArray;
// Frees the pairs (another file's code, 0x0016A70A; cdecl).
void LouiePairArray_Free_0016A70A(LouiePairArray* array);
struct LouiePairArray {
    LouiePair* m_data;            // 0x00
    s32 m_capacity;               // 0x04
    s32 m_count;                  // 0x08
    LouiePairArray(s32 capacity);                     // 0x00138ABB
    ~LouiePairArray() { LouiePairArray_Free_0016A70A(this); }
};
// The file's actor -> material map ("ActorIDToLMT Map": actor id, material CRC).
struct LouieActorMaterialMap : public LouiePairArray {
    LouieActorMaterialMap();                          // 0x00139A9A: 100 pairs
    void Reset(s32 capacity);                         // 0x00139238
    void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00139AA8: header versions > 27
};

// ---- the viewport (0x0030F8F0) ----------------------------------------------------------
struct LouieViewport {
    f32 m_00, m_04;               // 0x00
    u8 m_08[0x30 - 0x08];
    s32 m_30;                     // 0x30
    f32 m_34, m_38, m_3C, m_40, m_44, m_48;   // 0x34: 0.5, 0.2, 0.05, 0.1, 100, 45
    f32 m_4C, m_50;               // 0x4C
    u8 m_54[0xB0 - 0x54];
    LouieViewport(s32 a1, s32 a2);                    // 0x0014845D (LouieViewport.cpp)
    ~LouieViewport();                                 // 0x00148523
    void SetDefaults();                               // 0x0013847B
    void Refresh_001480CB();                          // 0x001480CB
    // Added for LouieKeyframe.cpp (LouieViewport.h has the same member).
    class LouieRenderObject* AddObject(class LouieRenderObject* object, class LouieFile* file,
                                       class LouieRenderObject* group, struct LouieBounds* bounds);   // 0x00148589
};
PON_SIZE(LouieViewport, 0xB0);

struct LouieRenderObjectView;

// ---- layer groups (Louie\LouieKeyframe.cpp) ----------------------------------------------
// The keyframe classes are declared in Louie/LouieKeyframe.h (LouieKeyframe.cpp's header).
class LouieLayer;
class LouieKeyframe;
class LouieKeyframeObject;
class LouieKeyframeCommand;
struct LouieFrameLabel;
class LouieRenderObject;

// An axis-aligned rectangle (min / max per axis; empty: min 1000, max 0). LouieViewport.h has
// the same struct.
struct LouieBounds {
    f32 m_y0;                          // 0x00
    f32 m_y1;                          // 0x04
    f32 m_x0;                          // 0x08
    f32 m_x1;                          // 0x0C

    void Union(LouieBounds* other);    // 0x0013FC09
    x87 GetWidth();                    // 0x0013FC50: x1 - x0
    x87 GetHeight();                   // 0x0013FC57: y1 - y0
};

// The playback state of a timeline (RTTI base of LouieLayerGroup; 0x24 bytes, copied into
// the objects that embed a symbol's timeline, 0x000676F4).
class LouieLayerGroupContext {
public:
    LouieLayerGroupContext();                         // 0x0013FC5D
    LouieLayerGroupContext& operator=(const LouieLayerGroupContext& other);   // 0x000676F4 (folded)

    s32 m_time;                   // 0x00: ms since the timeline (re)started (-1: restart)
    s32 m_maxKeyframes;           // 0x04: "MaxNumKeyframes" (100)
    s32 m_loaded;                 // 0x08: the current keyframe (1; LouieFile::Load sets it)
    s32 m_fps;                    // 0x0C: "KeyframesPerSecond" (30)
    s32 m_10;                     // 0x10
    s32 m_14;                     // 0x14
    s32 m_stopped;                // 0x18: a Stop command ran (Continue clears it)
    s32 m_gotoFrame;              // 0x1C: the keyframe to jump to (-1 none)
    s32 m_20;                     // 0x20: updated this frame (cleared for every symbol before the update)
};
PON_SIZE(LouieLayerGroupContext, 0x24);

// The layer tree of a timeline; its constructor is out of line (0x001431F6).
template <> void LouieTree<LouieLayer>::Clear();      // 0x00142E5E (LouieKeyframe.cpp)
struct LouieLayerTree : public LouieTree<LouieLayer> {
    LouieLayerTree();                                 // 0x001431F6
    ~LouieLayerTree() { Clear(); }                    // Clear 0x00142E5E
};

// The keyframe timeline of a file, a scene or a symbol (0xD0 bytes; the file's own at +4).
class LouieLayerGroup : public LouieLayerGroupContext {
public:
    LouieLayerGroup();                                // 0x001434F6
    ~LouieLayerGroup();                               // 0x001435C9
    void Activate_001413EC();                         // 0x001413EC
    void Start_00142A4C();                            // 0x00142A4C
    void Restart_00142D7D(s32 a1);                    // 0x00142D7D
    void Stop_0014241A();                             // 0x0014241A
    void Prepare_00143E9F(s32 first);                 // 0x00143E9F
    void SendEvent_00140A52(s32 event, s32 a2);       // 0x00140A52
    u8 IsLinked_0013FC89(LouieLayerGroup* group);     // 0x0013FC89
    u8 ForwardEvent_0014231D(s32 event, LouieLayerGroup* group);   // 0x0014231D
    void Update_00141ACE();                           // 0x00141ACE
    s32 Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00144028
    // Added for LouieKeyframe.cpp (declared in LouieKeyframe.h's comments).
    u8 IsOwnerActive();                               // 0x0013FCA6 (callers test AL)
    s32 FindFrameLabel(SUString* label);              // 0x00140609
    void GotoFrame(s32 frame);                        // 0x001405C6
    LouieKeyframe* GetCurrentKeyframe(LouieLayer* layer);   // 0x00140927
    void CopyContextToObjects();                      // 0x0014099D
    s32 GetLastFrame();                               // 0x001409C6
    s32 GetFrameAtTime(s32* lastFrame, f32 msPerFrame);     // 0x00140A26
    BOOL HasTimeline(LouieLayerGroup* group);         // 0x001413AA
    void Render(LouieViewport* viewport, LouieRenderObject* parent);   // 0x00141D69
    void Reset();                                     // 0x00142241
    void GetBounds(LouieBounds* out);                 // 0x00142268
    void UpdateBounds();                              // 0x001422F5
    void BuildFrameLabels(SU_LinkList<LouieFrameLabel>* labels);   // 0x00142546
    void EnterFrame(s32 first);                       // 0x00142912
    void SetFrame(s32 frame);                         // 0x00142D28
    void AddTimeline(LouieLayerGroup* group);         // 0x00142D53
    void Finish(s32 first);                           // 0x00141A5F
    void ClearLayers();                               // 0x00143210
    void LinkObjects(u16* count);                     // 0x00143689
    LouieRenderObject* PlaceObject(LouieRenderObject* parent, LouieRenderObject* object);   // 0x00140472
    // Interpolates `out` between an object and the object with its id on the next keyframe
    // (does not use `this`).
    void Tween(LouieKeyframeObject* from, LouieKeyframe* next, f32 t, LouieRenderObject* out);   // 0x00141B97

    s32 m_type;                                       // 0x24: 1 symbol, 2 scene
    LouieFile* m_owner;                               // 0x28
    LouieBounds m_bounds;                             // 0x2C (empty: 1000, 0, 1000, 0)
    LouieLayerTree m_layers;                          // 0x3C: "NumLayers" (key: position)
    LouieLayer* m_firstLayer;                         // 0x5C
    s32 m_nextLayerId;                                // 0x60: "NextLayerID"
    LouieFileString m_name;                           // 0x64: "Name"
    s32 m_id;                                         // 0x68: "ID" (a running count, 0x0030F978)
    LouieRenderObject* m_object;                      // 0x6C: the group's own render object
    SUList<LouieKeyframeObject*> m_embedders;         // 0x70: objects that embed this timeline
    s32 m_tabOrder;                                   // 0x90: "Tab Order" (-1)
    s32 m_keyMap;                                     // 0x94: "Key Map" (4 bytes: the next tab per direction)
    s32 m_tab;                                        // 0x98: the current tab (-1 none)
    LouieTree<LouieLayerGroup*> m_timelines;          // 0x9C: embedded timelines with a tab order
    SU_LinkList<LouieFrameLabel> m_frameLabels;       // 0xBC: "LouieFrameLabel"
    u16 m_linkCount;                                  // 0xCC
    u8 m_CE[2];
};
PON_OFFSET(LouieLayerGroup, m_type, 0x24);
PON_OFFSET(LouieLayerGroup, m_layers, 0x3C);
PON_OFFSET(LouieLayerGroup, m_id, 0x68);
PON_OFFSET(LouieLayerGroup, m_embedders, 0x70);
PON_OFFSET(LouieLayerGroup, m_timelines, 0x9C);
PON_OFFSET(LouieLayerGroup, m_frameLabels, 0xBC);
PON_SIZE(LouieLayerGroup, 0xD0);


// ---- variables, messages, hooks ---------------------------------------------------------
// A variable object ("VariableObjID", "Name"); the lists at +0x17C / +0x19C / +0x1BC hold the
// int, string and float kinds ("hook values").
template <class T>
struct LouieVariable {
    LouieFileString m_name;       // 0x00
    T m_value;                    // 0x04
    s32 m_id;                     // 0x08: -1
    LouieVariable() { m_id = -1; }
    s32 Serialise(sfSerialiser* s);                   // 0x00138B97 (one body for every kind)
};
// The string kind has an out-of-line constructor (0x00138CB5) and destructor (0x00138C16).
struct LouieStringVariable {
    LouieFileString m_name;       // 0x00
    LouieFileString m_value;      // 0x04
    s32 m_id;                     // 0x08: -1
    LouieStringVariable();                            // 0x00138CB5
    ~LouieStringVariable();                           // 0x00138C16
};
typedef LouieVariable<s32> LouieIntVariable;
typedef LouieVariable<f32> LouieFloatVariable;
PON_SIZE(LouieIntVariable, 0x0C);
PON_SIZE(LouieStringVariable, 0x0C);

// A message (name -> id; the "input..." ones map buttons to messages).
struct LouieMessage {
    LouieFileString m_name;       // 0x00
    s32 m_id;                     // 0x04: read as s16
    s32 Serialise(sfSerialiser* s);                   // 0x0013FAB7 (LouieKeyframe.cpp area)
};
PON_SIZE(LouieMessage, 8);

// A hook (the shared list 0x0030F8F4, read from "common\Louie\Hooks.hok_28").
struct LouieHook {
    LouieFileString m_name;       // 0x00
    s32 m_id;                     // 0x04
    s32 m_returnVariableType;     // 0x08
    s32 m_returnVariableId;       // 0x0C
    s32 m_returnMessage;          // 0x10
    s32 Serialise(sfSerialiser* s);                   // 0x0013FB27 (LouieKeyframe.cpp area)
};
PON_SIZE(LouieHook, 0x14);

typedef SUList<LouieMessage> LouieMessageList;
typedef SUList<LouieIntVariable> LouieIntVariableList;
typedef SUList<LouieStringVariable> LouieStringVariableList;
typedef SUList<LouieFloatVariable> LouieFloatVariableList;
typedef SUList<LouieHook> LouieHookList;
PON_SIZE(LouieMessageList::Node, 0x10);
PON_SIZE(LouieIntVariableList::Node, 0x14);
PON_SIZE(LouieHookList::Node, 0x1C);

typedef LouieTree<LouieFontListElement> LouieFontListTree;
typedef LouieTree<LouieTextListElement> LouieTextListTree;
typedef LouieTree<LouieMaterialListElement> LouieMaterialListTree;
typedef LouieTree<LouieLayerGroup> LouieSymbolTree;
PON_SIZE(LouieTreeNode<LouieFontListElement>, 0x30);
PON_SIZE(LouieTreeNode<LouieMaterialListElement>, 0x2C);
PON_SIZE(LouieTreeNode<LouieLayerGroup>, 0xE4);

typedef SU_LinkList<LouieLayerGroup> LouieSceneList;
// The names of the available overlays (0x0030F960; strings allocated by the loader).
typedef SU_LinkList<char*> LouieNameList;

// The controller configuration selected / previously selected (0x002FBE10 / 0x002FBE14):
// two button indices (0..24) swapped in every file's remap table.
struct LouieControllerConfig {
    u8 m_00[0x28];
    s32 m_button0;                // 0x28: "select" (inputselect, inputrbdown)
    s32 m_button1;                // 0x2C: "cancel" (inputcancel)
};

// The pad a file's Update gets (Pad.h's Pad).
struct LouiePadView {
    u8 IsPressed(s32 button);                         // 0x0003A84C
};

// ---- the file ---------------------------------------------------------------------------
class LouieFile : public LouieLayerGroup {
public:
    LouieFile();                                      // 0x0013B110
    virtual ~LouieFile();                             // 0: 0x0013C296 (scalar deleting), 0x0013C168
    virtual void Update(LouiePadView* pad);           // 1: 0x0013B255
    virtual void OnStart();                           // 2: 0x00023ECD (empty)
    virtual BOOL OnStop();                            // 3: 0x000D4240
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
    SUString* GetResourceFilePath(CLouieResourceElement* element, s32 plain);   // 0x00138D07
    void Reset();                                     // 0x00138DCA
    void ApplyInputMessages();                        // 0x00138EBA
    LouieLayerGroup* FindLayerGroup(s32 id);          // 0x001391C7
    s32* GetHookValue(s32 index);                     // 0x001396D9
    f32* GetFloatHookValue(s32 index);                // 0x001396EE
    void PrepareGroups();                             // 0x001397EC
    s32 FindFontId(SUString* path);                   // 0x0013987B
    void Restart(s32 a1);                             // 0x001398EC
    void ClearSymbolStates();                         // 0x00139960
    void StopGroups();                                // 0x001399A2
    void SendEvent(s32 event, s32 a2);                // 0x00139A0F
    void ResolveFonts();                              // 0x0013A379
    void ResolveTextFont(s32 group);                  // 0x0013A40C
    LouieLayerGroup* FindSymbol(s32 key);             // 0x0013A465
    void Tick();                                      // 0x0013A48E
    void Idle();                                      // 0x0013A4B5
    void SerialiseScenes(sfSerialiser* s, sfFileHeader* header);   // 0x0013A4C8
    void OnButton(s32 button);                        // 0x0013A56F
    void HandleInput(LouiePadView* pad);              // 0x0013AA36
    void ResolveTexts();                              // 0x0013AA66
    void ResolveResources();                          // 0x0013AAF4
    s32 SerialiseSymbols(sfSerialiser* s, sfFileHeader* header);   // 0x0013B52F
    void SerialiseMaterials(sfSerialiser* s, sfFileHeader* header, s32 a3);   // 0x0013B813
    void SerialiseTexts(sfSerialiser* s, sfFileHeader* header, s32 a3);       // 0x0013B8D7
    void SerialiseFonts(sfSerialiser* s, sfFileHeader* header, s32 a3);       // 0x0013B99B
    s32 Load(SUString* path, s32 write, s32 a3, s32 a4, sfSerialiser* s);   // 0x0013BBCA

    LouieMessageList m_messages;                      // 0x0D4: "Message Data"
    MovieTextureFrame* m_movies[5];                   // 0x0F4: movie frames started this frame
    MovieTextureFrame* m_oldMovies[5];                // 0x108: ... last frame
    LouieFontListTree m_fonts;                        // 0x11C: "Font Data"
    LouieTextListTree m_texts;                        // 0x13C: "Text Data"
    LouieMaterialListTree m_materialList;             // 0x15C: "Material Data"
    LouieIntVariableList m_intVars;                   // 0x17C: "Integer Object Data"
    LouieStringVariableList m_stringVars;             // 0x19C: "String Object Data"
    LouieFloatVariableList m_floatVars;               // 0x1BC: "Float Object Data"
    s32 m_version;                                    // 0x1DC: of the file header (28)
    u32 m_backgroundColor;                            // 0x1E0: "Background Color" (0x7F3F14)
    s32 m_1E4;                                        // 0x1E4
    s32 m_1E8;                                        // 0x1E8
    LouieLayerGroup* m_currentGroup;                  // 0x1EC
    struct LouieMaterialLib* m_materials;             // 0x1F0: the file's texture library
    f32 m_1F4, m_1F8, m_1FC;                          // 0x1F4
    s32 m_200;                                        // 0x200
    s32 m_inputMapped;                                // 0x204: the input messages changed the map
    s32 m_fileId;                                     // 0x208: -1
    s32 m_fileSubId;                                  // 0x20C: -1; > 0 shares the file's textures
    s32 m_210;                                        // 0x210: cleared when deactivated
    LouieFile* m_linkedFile;                          // 0x214
    s32 m_218;                                        // 0x218: the linked file's +0x288
    LouieActorMaterialMap m_pairs;                    // 0x21C: "ActorIDToLMT Map"
    s32 m_loadIndex;                                  // 0x228: -1
    LouieSymbolTree m_symbols;                        // 0x22C: "Symbol Data"
    s32 m_lastSymbolSuffix;                           // 0x24C: 1
    s32 m_width;                                      // 0x250: "Document Width" (640)
    s32 m_height;                                     // 0x254: "Document Height" (480)
    s32 m_hasDirections;                              // 0x258: all four input direction messages
    u32 m_flags;                                      // 0x25C: 1 active, 2 full screen, 0x100, 0x400 restart when finished
    f32 m_minX, m_minY, m_maxX, m_maxY;               // 0x260: "MinX Safe" ... (0, 0, 1, 1)
    LouieFileString m_name;                           // 0x270: the path it was loaded from
    LouieSceneList m_scenes;                          // 0x274: "Scenes Data"
    LouieLayerGroup* m_pendingGroup;                  // 0x284
    LouieLayerGroup* m_group;                         // 0x288
    s16 m_buttonMap[25];                              // 0x28C: button -> message (-1 none)
    u8 m_2BE[2];
};
PON_OFFSET(LouieFile, m_messages, 0xD4);
PON_OFFSET(LouieFile, m_movies, 0xF4);
PON_OFFSET(LouieFile, m_fonts, 0x11C);
PON_OFFSET(LouieFile, m_floatVars, 0x1BC);
PON_OFFSET(LouieFile, m_currentGroup, 0x1EC);
PON_OFFSET(LouieFile, m_linkedFile, 0x214);
PON_OFFSET(LouieFile, m_pairs, 0x21C);
PON_OFFSET(LouieFile, m_symbols, 0x22C);
PON_OFFSET(LouieFile, m_flags, 0x25C);
PON_OFFSET(LouieFile, m_scenes, 0x274);
PON_OFFSET(LouieFile, m_buttonMap, 0x28C);
PON_SIZE(LouieFile, 0x2C0);


// ---- free functions ---------------------------------------------------------------------
void ScheduleLoadLevel(s32 level, s32 loadpoint, s32 unused, s32 loadGame);   // 0x001383B3
const char* Louie_GetLanguageName(s32 language);    // 0x00138460
void Louie_StripToFirstBackslash(SUString* path, char* out);   // 0x001385D4
void Louie_FormatTextPath(char* out, const char* path);        // 0x00138844
void Louie_ResolveTextPath(SUString* path, s32* resolved);     // 0x001388D0
void Louie_LoadMaterials(SUString* path, LouieMaterialLib** out, s32 index, s32 strip);  // 0x0013910A: strip is a byte
s32 Louie_FindAvailableOverlay(const char* name);  // 0x0013917B
const char* Louie_GetAvailableOverlay(s32 index);   // 0x001391AD
void Louie_LoadMaterialsForPath(const char* path, LouieMaterialLib** out, s32* index);   // 0x00139703
void Louie_RemapFontIcons();                        // 0x001397A5
void Louie_LoadAvailableOverlays(const char* name, s32 a2);   // 0x0013A22A
void Louie_LoadHooks(const char* name, s32 a2);    // 0x0013AB04
void Louie_InitHooks(s32 a1);                       // 0x0013B266
void Louie_FreeShared();                            // 0x0013C154

// A render object of the timeline (LouieRenderObject.cpp): its material CRC at +0x1C.
struct LouieRenderObjectView {
    u8 m_00[0x1C];
    s32 m_material;               // 0x1C
};
