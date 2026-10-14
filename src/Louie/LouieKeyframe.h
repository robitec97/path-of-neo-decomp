// LouieKeyframe.h - Louie keyframe timelines (Z:\M3\Code\Louie\LouieKeyframe.cpp, from
// 0x0013EF94): layer groups (LouieFile.h declares LouieLayerGroup and its context), layers,
// keyframes, keyframe objects (render objects placed on a keyframe, optionally embedding a
// symbol's timeline), message handlers and the 28 keyframe command classes (RTTI names).
//
// The serialiser labels name most fields ("Begin Layer Group", "Begin Layer", "Begin Keyframe",
// "Begin Keyframe Object", "Begin Message Handler", "Begin Command List", "Begin Command ...");
// every other class, member and function name is descriptive.
#pragma once
#include <pon/pon.h>

#include "Louie/LouieFile.h"
#include "Louie/LouieRenderObject.h"

// ---- commands -------------------------------------------------------------------------------
class LouieKeyframeCommand;
// A list of commands (SU/SUList.h layout, 0xC-byte nodes: command, prev, next) with an
// out-of-line constructor, the command factory and the "Command List" serialiser.
struct LouieCommandList : public SUList<LouieKeyframeCommand*> {
    LouieCommandList();                               // 0x0014195D
    ~LouieCommandList() {}                            // inline; out-of-line copy 0x0014015C
    // Creates a command of a type, a copy of `from` when given (does not use `this`).
    LouieKeyframeCommand* CreateCommand(s32 type, LouieKeyframeCommand* from);   // 0x00143777
    void Copy(LouieCommandList* other, s32 share);    // 0x0014305A: copies (or shares) the commands
    void Assign(LouieCommandList* other);             // 0x0014309F: Copy(other, 0)
    void DeleteAll();                                 // 0x00141970
    BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00143D7A
};
PON_SIZE(LouieCommandList, 0x20);
PON_SIZE(LouieCommandList::Node, 0x0C);

// Command ids (the factory's switch, "Type:"): see LouieKeyframe.cpp's Louie_CreateCommand.
// Slot 0 runs the command for a keyframe of `group` (owned by `file`); `list` is the command
// list being run, `flag` non-zero for commands run by a message handler.
class LouieKeyframeCommand {
public:
    LouieKeyframeCommand() { m_type = -1; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag) = 0;                   // 0 (pure)
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header) = 0;          // 1 (pure)
    // Inline (the derived destructors inline it); the out-of-line copy is 0x0014042C and the
    // deleting destructor 0x00140265. The empty statement keeps the vptr store.
    virtual ~LouieKeyframeCommand() { ; }                                       // 2

    s32 m_type;                   // 0x04
};

// "Load Font" (id 0): FontID (Execute is the shared empty-return 0x0009C255).
class LouieKeyframeCommandLoadFont : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandLoadFont() { m_type = 0; }
    virtual void Execute(LouieKeyframe*, LouieFile*, LouieLayerGroup*, LouieCommandList*, s32);
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F79F
    s32 m_fontId;                 // 0x08
};
// "Load Text" (id 1): TextID.
class LouieKeyframeCommandLoadText : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandLoadText() { m_type = 1; }
    virtual void Execute(LouieKeyframe*, LouieFile*, LouieLayerGroup*, LouieCommandList*, s32);
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F80F
    s32 m_textId;                 // 0x08
};
// "Load Material" (id 2): MaterialID.
class LouieKeyframeCommandLoadMaterial : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandLoadMaterial() { m_type = 2; }
    virtual void Execute(LouieKeyframe*, LouieFile*, LouieLayerGroup*, LouieCommandList*, s32);
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F7D7
    s32 m_materialId;             // 0x08
};
// Stop (id 3): stops the timeline (no data; Serialise is the shared `return TRUE` 0x00146173).
class LouieKeyframeCommandStop : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandStop() { m_type = 3; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0013FA95
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);
};
// "Goto" (id 4): jump to a keyframe of a layer group (by index, variable, relative or label).
class LouieKeyframeCommandGoto : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandGoto();                                                 // 0x0013F35C
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x00141FE7
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F3B0
    virtual ~LouieKeyframeCommandGoto();                                        // 0x0013F157 (deleting 0x0013F18D)
    LouieKeyframeCommandGoto& operator=(const LouieKeyframeCommandGoto& other); // 0x00140282
    void Run(LouieFile* file);                                                  // 0x00141059

    s32 m_commandType;            // 0x08: "CommandType" (1 label, 2 variable, 3 next, 4 previous, else index)
    s32 m_varId;                  // 0x0C: "GotoVarID" (-1)
    s32 m_frame;                  // 0x10: "FrameIdx" (1)
    s32 m_groupId;                // 0x14: "LayerGroupID" (0; -1 this file's)
    s32 m_labelResolved;          // 0x18: the label was looked up (m_frame holds it)
    LouieFileString m_label;      // 0x1C: "Frame Label" (header version > 19)
};
PON_SIZE(LouieKeyframeCommandGoto, 0x20);

// "Int Conditional" (id 5): runs one of two command lists by comparing an int variable
// ("LValueID") with "CompareValue" (types 0-4) or with the group's current keyframe (types
// 5-9): 0/5 <, 1/6 <=, 2/7 ==, 3/8 >, 4/9 >=; other types run the first list (files up to
// version 5 are converted when read: 3 -> 4, 4 -> 3, 5 -> 8, 6 -> 7).
class LouieKeyframeCommandIntConditional : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandIntConditional();                                       // 0x00142889
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0014199A
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x00143F73
    virtual ~LouieKeyframeCommandIntConditional();                              // 0x001419F4 (deleting 0x001428EA)
    LouieKeyframeCommandIntConditional& operator=(const LouieKeyframeCommandIntConditional& other);   // 0x0014327D
    void Run(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group); // 0x0014085D

    s32 m_compareType;            // 0x08: "CompareType"
    s32 m_lvalueId;               // 0x0C: "LValueID" (0)
    LouieIntVariable m_compare;   // 0x10: its value is "CompareValue"
    LouieCommandList m_true;      // 0x1C
    LouieCommandList m_false;     // 0x3C
};
PON_SIZE(LouieKeyframeCommandIntConditional, 0x5C);

// "Call Hook" (id 6): HookID (an index into the hook list 0x0030F8F4).
class LouieKeyframeCommandCallHook : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandCallHook() { m_type = 6; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x00141FD1
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F1AE
    void CallHook(LouieFile* file);                                             // 0x00140B07
    s32 m_hookId;                 // 0x08
};
// "Set Variable Object Int" (id 7): DestinationID, NewValue.
class LouieKeyframeCommandSetVariableObjectInt : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetVariableObjectInt() { m_type = 7; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0014130B
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013FA4D
    s32 m_varId;                  // 0x08
    s32 m_value;                  // 0x0C
};
// "Continue" (id 8): LayerGroupID (Execute restarts a stopped timeline).
class LouieKeyframeCommandContinue : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandContinue() {
        m_groupId = 0;
        m_type = 8;
    }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0013F33D
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F305
    s32 m_groupId;                // 0x08
};
// Quit (id 9): stops the file (no data).
class LouieKeyframeCommandQuit : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandQuit() { m_type = 9; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0013F847
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);
};
// "Remove Object" (id 10): ObjectID.
class LouieKeyframeCommandRemoveObject : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandRemoveObject() { m_type = 0xA; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x001420C8
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F88B
    s32 m_objectId;               // 0x08
};
// "Set Text" (id 11): ObjectID, VariableID, "Variable Type" (0 string, 1 int: a text id).
class LouieKeyframeCommandSetText : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetText();                                              // 0x0013F8C3
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x001420DA
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F8FB
    LouieKeyframeCommandSetText& operator=(const LouieKeyframeCommandSetText& other);   // 0x00140377 (folded)
    s32 m_objectId;               // 0x08 (-1)
    s32 m_varId;                  // 0x0C (-1)
    s32 m_varType;                // 0x10 (0)
};
// "Change Material" (id 12): KFObjectID, MaterialID, MaterialPath, CommandType, StringVarID.
class LouieKeyframeCommandChangeMaterial : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandChangeMaterial();                                       // 0x0013F65B
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x00142A26
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F6BD
    virtual ~LouieKeyframeCommandChangeMaterial();                              // 0x0013F105 (deleting 0x0013F13B)
    LouieKeyframeCommandChangeMaterial& operator=(const LouieKeyframeCommandChangeMaterial& other);   // 0x001402BF
    BOOL GetMaterialId(LouieFile* file, SUString* path, s32* crc);              // 0x0013F785
    BOOL FindMaterial(LouieFile* file, SUString* path, s32* crc);               // 0x001411E0
    void Run(LouieKeyframe* keyframe, LouieFile* file);                         // 0x00142035

    s32 m_objectId;               // 0x08: "KFObjectID" (-1; "LayerGroupID" up to version 6, then 0)
    s32 m_materialId;             // 0x0C: "MaterialID" (-1)
    LouieFileString m_path;       // 0x10: "MaterialPath" ("")
    s32 m_commandType;            // 0x14: "CommandType" (1 string variable: a path, 2 int variable, else the id)
    s32 m_stringVarId;            // 0x18: "StringVarID" (-1)
};
PON_SIZE(LouieKeyframeCommandChangeMaterial, 0x1C);
// "Set Variable Object String" (id 13): DestinationID, NewValue.
class LouieKeyframeCommandSetVariableObjectString : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetVariableObjectString();                              // 0x001400EA
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x001410F4
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F47A
    virtual ~LouieKeyframeCommandSetVariableObjectString();                     // 0x0013F0CF (deleting 0x00140140)
    LouieKeyframeCommandSetVariableObjectString& operator=(const LouieKeyframeCommandSetVariableObjectString& other);   // 0x001402F8
    s32 m_varId;                  // 0x08 (-1)
    LouieFileString m_value;      // 0x0C ("")
};
PON_SIZE(LouieKeyframeCommandSetVariableObjectString, 0x10);
// "Set Position" (id 16; SetXPosition 14 and SetYPosition 15 derive from it): KFObjectID,
// XPos, YPos, CommandType, VarID (float variables id, id + 1, id + 2 for type 16).
class LouieKeyframeCommandSetPosition : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetPosition();                                          // 0x0013F4F4
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x00142A05
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F527
    LouieKeyframeCommandSetPosition& operator=(const LouieKeyframeCommandSetPosition& other);   // 0x0014031D
    void Apply(LouieKeyframeObject* object);                                    // 0x0013F5BE
    void ApplyVariables(LouieKeyframeObject* object, LouieFile* file);          // 0x00141117
    void Run(LouieKeyframe* keyframe, LouieFile* file);                         // 0x00142004

    s32 m_objectId;               // 0x08: "KFObjectID" (-1)
    f32 m_pos[3];                 // 0x0C: "XPos", "YPos" (-1.0)
    s32 m_commandType;            // 0x18: "CommandType" (1: from variables)
    s32 m_varId;                  // 0x1C: "VarID" (-1)
};
PON_SIZE(LouieKeyframeCommandSetPosition, 0x20);
class LouieKeyframeCommandSetXPosition : public LouieKeyframeCommandSetPosition {
public:
    LouieKeyframeCommandSetXPosition();                                         // 0x00140402
};
class LouieKeyframeCommandSetYPosition : public LouieKeyframeCommandSetPosition {
public:
    LouieKeyframeCommandSetYPosition();                                         // 0x00140417
};
// "Call Message" (id 17): MsgID (sent to the keyframe's group).
class LouieKeyframeCommandCallMessage : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandCallMessage() { m_type = 0x11; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0014252D
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013FCBD
    void Send(LouieLayerGroup* group);                                          // 0x0014152F
    s32 m_messageId;              // 0x08
};
// "Random Number" (id 18): VarID, StartRange, EndRange.
class LouieKeyframeCommandRandomNumber : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandRandomNumber() { m_type = 0x12; }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x00141540
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013FCF5
    LouieKeyframeCommandRandomNumber& operator=(const LouieKeyframeCommandRandomNumber& other);   // 0x00140377 (folded)
    s32 m_varId;                  // 0x08
    s32 m_start;                  // 0x0C
    s32 m_end;                    // 0x10
};
// "Set Alpha" (id 19): Alpha (an RGBA colour, 0xFF), Object ID, Command Type, Variable ID.
class LouieKeyframeCommandSetAlpha : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetAlpha();                                             // 0x0013FE1B
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x001425FF
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013FE3E
    LouieKeyframeCommandSetAlpha& operator=(const LouieKeyframeCommandSetAlpha& other);   // 0x00140350
    void Apply(LouieKeyframeObject* object);                                    // 0x0013FEA6
    void ApplyVariable(LouieKeyframeObject* object, LouieFile* file);           // 0x00141590
    u32 m_colour;                 // 0x08 (0xFF)
    s32 m_objectId;               // 0x0C (-1)
    s32 m_commandType;            // 0x10 (0; 1 from the variable)
    s32 m_varId;                  // 0x14 (-1)
};
// "Play Sound" (id 20): SoundID (-1).
class LouieKeyframeCommandPlaySound : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandPlaySound() {
        m_type = 0x14;
        m_soundId = -1;
    }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x00142906
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F076
    s32 m_soundId;                // 0x08
};
// "Set Variable Object Float" (id 21): VariableID, NewValue.
class LouieKeyframeCommandSetVariableObjectFloat : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetVariableObjectFloat();                               // 0x0013F9D1
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0013FA35
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F9ED
    s32 m_varId;                  // 0x08 (0)
    f32 m_value;                  // 0x0C (0.0)
};
// "SetObjectSize" (id 22): HeightVariableID, WidthVariableID, KFObjID (float variables).
class LouieKeyframeCommandSetObjectSize : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetObjectSize();                                        // 0x0013F95D
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0014215C
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F979
    LouieKeyframeCommandSetObjectSize& operator=(const LouieKeyframeCommandSetObjectSize& other);   // 0x00140377 (folded)
    s32 m_heightVarId;            // 0x08 (-1)
    s32 m_widthVarId;             // 0x0C (-1)
    s32 m_objectId;               // 0x10 (-1)
};
// "Set Text Formatting" (id 23): VarID1, VarID2 (int variables for the text's "%d#"), TextObjectID.
class LouieKeyframeCommandSetTextFormatting : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandSetTextFormatting();                                    // 0x0013FD9B
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x001425AA
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013FDC3
    LouieKeyframeCommandSetTextFormatting& operator=(const LouieKeyframeCommandSetTextFormatting& other);   // 0x00140398
    s32 m_varIds[2];              // 0x08 (0)
    s32 m_objectId;               // 0x10 (-1)
};
// "LinkFile" (id 24): FileID (-1: stop at the end of the frame).
class LouieKeyframeCommandLinkFile : public LouieKeyframeCommand {
public:
    LouieKeyframeCommandLinkFile() {
        m_type = 0x18;
        m_fileId = -1;
    }
    virtual void Execute(LouieKeyframe* keyframe, LouieFile* file, LouieLayerGroup* group,
                         LouieCommandList* list, s32 flag);                     // 0x0013F2DD
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);              // 0x0013F2A5
    s32 m_fileId;                 // 0x08
};

// ---- keyframe objects ------------------------------------------------------------------------
// A render object on a keyframe ("Keyframe Object", 0x4C bytes): types 1 quad, 2 blit, 3 text,
// 4 line; an object can embed a symbol's timeline ("Embedded Timeline ID").
class LouieKeyframeObject {
public:
    LouieKeyframeObject();                            // 0x00140433
    void UpdateText();                                // 0x0013FBCE
    void ApplyLayerFlags(u32 flags);                  // 0x0013FBEE
    void DeleteObject();                              // 0x0014132A
    void ExtendBounds(LouieBounds* bounds);           // 0x00141361
    void LinkTimeline(u16* count);                    // 0x001434A9
    BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x0014420D

    s32 m_id;                     // 0x00: "ID" (-1)
    LouieRenderObject* m_object;  // 0x04
    s32 m_08;                     // 0x08
    f32 m_boundsX, m_boundsY, m_boundsZ;   // 0x0C: "BoundsX/Y/Z"
    s32 m_materialList;           // 0x18: "MaterialListsIdx" (-1)
    LouieLayerGroup* m_group;     // 0x1C: the group the object's keyframe belongs to
    LouieLayerGroup* m_timeline;  // 0x20: the embedded symbol (found by m_timelineId)
    s32 m_timelineId;             // 0x24: "Embedded Timeline ID" (-1)
    LouieLayerGroupContext m_context;   // 0x28: the embedded timeline's state
};
PON_SIZE(LouieKeyframeObject, 0x4C);

// ---- message handlers ------------------------------------------------------------------------
// "Message Handler": the commands run when a message is sent to the group.
struct LouieMessageHandler {
    s32 m_messageId;              // 0x00: "MessageID" (not initialised)
    LouieCommandList m_commands;  // 0x04
    ~LouieMessageHandler();       // 0x001415BF
    BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x00143E5D
};
PON_SIZE(LouieMessageHandler, 0x24);
typedef SUList<LouieMessageHandler> LouieMessageHandlerList;
PON_SIZE(LouieMessageHandlerList::Node, 0x2C);

// ---- keyframes -------------------------------------------------------------------------------
typedef LouieTree<LouieKeyframeObject> LouieKeyframeObjectTree;
PON_SIZE(LouieKeyframeObjectTree::Node, 0x60);
// A keyframe's object tree: its constructor is out of line (0x00141943).
struct LouieObjectTree : public LouieKeyframeObjectTree {
    LouieObjectTree();                                // 0x00141943
};

class LouieKeyframe {
public:
    LouieKeyframe();                                  // 0x001430BE
    ~LouieKeyframe();                                 // 0x00142D9F
    void RunCommands(LouieLayerGroup* group, LouieCommandList* list, s32 flag);   // 0x001403C8
    LouieKeyframeObject* FindObject(s32 id);          // 0x001414F0
    void VisitObjects();                              // 0x0014145D
    void GetBounds(LouieBounds* bounds);              // 0x00141488
    void Clear();                                     // 0x00142476
    BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x0014448A
    BOOL PlaySound();                                 // 0x00142509
    void LinkObjects(u16* count);                     // 0x0014364E

    s32 m_index;                  // 0x00: "Idx"
    LouieLayer* m_layer;          // 0x04
    LouieCommandList m_commands;  // 0x08: "Begin Command List"
    s32 m_tween;                  // 0x28: "Tween"
    LouieObjectTree m_objects;    // 0x2C: "NumObjects" (key: the object's id)
    LouieMessageHandlerList m_handlers;  // 0x4C: "NumMessageHandlers"
    u8 m_6C;                      // 0x6C: (0)
    u8 m_6D[3];
    s32 m_soundId;                // 0x70: "Sound ID" (version > 18)
    LouieFileString m_label;      // 0x74: "FrameLabel" (version > 19)
};
PON_SIZE(LouieKeyframe, 0x78);

// ---- layers ----------------------------------------------------------------------------------
typedef LouieTree<LouieKeyframe*> LouieKeyframeTree;

class LouieLayer {
public:
    LouieLayer();                                     // 0x001419AE
    ~LouieLayer();                                    // 0x00141660
    void AddFrameLabels(SU_LinkList<struct LouieFrameLabel>* labels);   // 0x00142546
    void LinkObjects(u16* count);                     // 0x00143689
    BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x001432C2

    LouieKeyframeTree m_keyframes;   // 0x00: "NumKeyframes" (key: the keyframe's index)
    s32 m_id;                     // 0x20: "ID"
    LouieLayerGroup* m_group;     // 0x24
    LouieFileString m_name;       // 0x28: "Name"
    s32 m_depth;                  // 0x2C: "TreeDepth"
    s32 m_row;                    // 0x30: "TimelineGridRow"
    u32 m_flags;                  // 0x34: "LayerFlags" (1)
};
PON_SIZE(LouieLayer, 0x38);

// ---- frame labels ----------------------------------------------------------------------------
// A keyframe's label and index ("LouieFrameLabel" list at group +0xBC).
struct LouieFrameLabel {
    LouieFileString m_name;       // 0x00
    s32 m_frame;                  // 0x04 (1)
    LouieFrameLabel();            // 0x0013FEEC
};
typedef SU_LinkList<LouieFrameLabel> LouieFrameLabelList;
