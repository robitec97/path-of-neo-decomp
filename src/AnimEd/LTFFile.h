// LTFFile.h - lip-sync curve files (AnimEd\LTFFile.h / LTFFile.cpp,
// functions 0x00066A8B-0x0006729C).
//
// Names: LTFFile / LTBFile from RTTI (.?AVLTFFile@@ vftable 0x0028567C,
// .?AVLTBFile@@ vftable 0x00285748); the member names m_pPhonemes, m_pCurves,
// m_pEvalResults and m_Data from the allocation labels ("ltf m_pPhonemes",
// "ltb m_pCurves", "ltf m_Data", ...); "Num. Phonemes", "Num. Curves",
// "Curve 0" from the text parser. Other names are descriptive.
//
// An LTF file is text: "Num. Phonemes" n, n x (id start end), "Num. Curves" m,
// then per curve "Curve k" with a key count and (frame value) pairs, frames
// in milliseconds. An LTB file is the binary form (16-bit words in 1/256
// units) that LipSync.cpp loads through the sound engine. Evaluate() gives
// one smoothstep-interpolated value per curve at a time in seconds.
#pragma once
#include <pon/pon.h>

// One phoneme of a text file (12 bytes; parsed, never read in this file).
struct LTFPhoneme {
    s32 id;         // 0x00
    f32 start;      // 0x04
    f32 end;        // 0x08
};
PON_SIZE(LTFPhoneme, 0xC);

// A key-framed curve (LTFFile.h, line 0x2F/0x30: the two allocations).
class LTFCurve {
public:
    LTFCurve();                                     // 0x00066A8B (folded: three-word clear)
    ~LTFCurve();                                    // 0x00066A98
    // Allocates `count` (1..9999) times and values; returns their size in
    // bytes, or 0 (and m_count 0) for a bad count.
    s32 Init(s32 count, const char* label);         // 0x00066AC4
    // MSVC's vector deleting destructor, written out (called for delete[]).
    void* VecDelDtor(u32 flags);                    // 0x00066B5B

    // Index of the key segment [i, i+1) that contains t, or -1.
    inline s32 FindSegment(f32 t) const {
        if (m_times == NULL)
            return -1;
        f32 prev = m_times[0];
        for (s32 i = 0; i < m_count - 1; i++) {
            f32 next = m_times[i + 1];
            if (prev <= t && next > t)
                return i;
            prev = next;
        }
        return -1;
    }

    s32 m_count;    // 0x00
    f32* m_times;   // 0x04: seconds
    f32* m_values;  // 0x08
};
PON_SIZE(LTFCurve, 0xC);

class LTFFile;

// The 8-byte record passed to the sound engine's load callback ("ltf p"):
// only the file is set.
struct LTFLoadParam {
    LTFFile* file;  // 0x00
    u32 m_04;       // 0x04: never written
};
PON_SIZE(LTFLoadParam, 8);

// The dialog line a lip-sync file is loaded for (CDialogMan's request; only
// the fields used by the AnimEd files).
struct LipSyncAnim {
    u8 m_00[2];
    s16 action;     // 0x02: > 0: an action played instead of lip sync
};
struct LipSyncActorAI;
struct LipSyncActor;
struct DialogRequest {
    u8 m_00[8];
    s32 dialogId;           // 0x08
    LipSyncActor* actor;    // 0x0C: the speaker
    s32 m_10;               // 0x10
    LipSyncAnim* anim;      // 0x14 (its non-zero test picks the load priority)
    u8 m_18[0x1C - 0x18];
    s32 sound;              // 0x1C: the sound engine's handle
};
PON_OFFSET(DialogRequest, actor, 0x0C);
PON_OFFSET(DialogRequest, anim, 0x14);
PON_OFFSET(DialogRequest, sound, 0x1C);

class LTFFile {
public:
    LTFFile();                                          // 0x00066B2A
    // Slot 0: parses the loaded data (text; size unused). False when a
    // curve's key count is bad (everything is freed again).
    virtual bool Load(const char* data, s32 size);      // 0x00066CB8
    // Slot 1: 0x00067131 (deleting 0x000671A3).
    virtual ~LTFFile();

    // Deletes the file, or marks it for deletion by the load callback while
    // a load is under way.
    void Release();                                     // 0x00066BA6
    // One value per curve at time t (seconds); 0 outside a curve's keys.
    f32* Evaluate(f32 t);                               // 0x00066BD0
    // Asks the sound engine to load `size` bytes of lip-sync data of sound
    // `sound` into m_data; LoadDone runs when it arrives.
    bool RequestLoad(u32 size, s32 sound, DialogRequest* request);   // 0x000671DB
    static void LoadDone(s32 result, LTFLoadParam* param, DialogRequest* request);   // 0x00066F0E

    s32 m_numPhonemes;          // 0x04
    s32 m_numCurves;            // 0x08
    LTFPhoneme* m_pPhonemes;    // 0x0C
    LTFCurve* m_pCurves;        // 0x10: new[] (count in front)
    f32* m_pEvalResults;        // 0x14: m_numCurves floats
    f32 m_duration;             // 0x18: set by LTBFile::Load only
    u8 m_loading;               // 0x1C: RequestLoad succeeded
    u8 m_loaded;                // 0x1D: the data arrived (set before Load)
    u8 m_deletePending;         // 0x1E: Release() while loading
    u8 m_1F;
    u32 m_dataSize;             // 0x20: rounded up to 64 bytes
    void* m_Data;               // 0x24: platform memalign(64), freed after Load
};
PON_SIZE(LTFFile, 0x28);
PON_OFFSET(LTFFile, m_duration, 0x18);
PON_OFFSET(LTFFile, m_Data, 0x24);

class LTBFile : public LTFFile {
public:
    LTBFile();                                          // 0x00067188
    // Slot 0: binary data (16-bit words).
    virtual bool Load(const char* data, s32 size);      // 0x00066F88
    // Slot 1: 0x00067198 (deleting 0x000671BF).
    virtual ~LTBFile();
};
PON_SIZE(LTBFile, 0x28);
