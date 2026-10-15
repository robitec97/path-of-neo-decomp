// IMS.h - CIMS, NoisePilot3's interactive music system: songs of looping
// "regular" segments with beginnings, ends and style-to-style jumps (through
// transitions), streamed as samples of their own WAD through one CNP3 sample
// instance; the next segment is queued on that instance while the current one
// plays.
//
// Class name and base from RTTI (.?AVCIMS@@, base CHeapBase, vftable
// 0x00289BCC with one slot: the vector deleting destructor 0x000C8779). Method
// names come from the "CIMS::<name>()" messages where a method has one
// (start, pause, resume, updateVolume, enqueueSample, callbackNP3,
// callbackAudioMan, callbackDiskMan, the state*() handlers, the play*()
// helpers, update); the others are descriptive. Code: IMS.cpp
// (0x000C78CC-0x000C9CA9; the file name follows the class, a hypothesis).
//
// Data (read at set-up, a state per step): "<name>VersionV3.BIN" holds the
// data version v; "<index>_<v>.IDX" a CNP3Index of the sample offsets in the
// WAD "<wad>_<v>.WAD" (made the CNP3 auxiliary source 1); "<name>_<v>.IMS" the
// size of the music data and the data (SIMSData, pointers fixed up in place).
#pragma once
#include "NoisePilot3/unknown/HeapBase.h"
#include "NoisePilot3/unknown/NP3Group.h"   // CNP3Index

// ---- the music data (read from "<name>_<v>.IMS"; field names descriptive) ------------------

// A jump from a regular segment to a song of another style (0x10 bytes).
struct SIMSJump {
    s32 m_style;        // 0x00 the style it serves
    s32 m_segment;      // 0x04 regular segment of the target song to go on with
    s32 m_transition;   // 0x08 transition of the current song to play first, -1 = none
    u32 m_0C;           // 0x0C
};

// A regular segment (0x18 bytes).
struct SIMSSegment {
    u32 m_sample;        // 0x00 sample id (index in the CNP3Index), set when loaded
    s32 m_beginning;     // 0x04 beginning to play when a song starts here, -1 = none
    s32 m_end;           // 0x08 end to play when the song stops here, -1 = none
    u32 m_numJumps;      // 0x0C
    SIMSJump* m_jumps;   // 0x10 set when loaded (when there are jumps)
    u32 m_14;            // 0x14
};

// A beginning, end or transition (8 bytes).
struct SIMSPiece {
    u32 m_sample;   // 0x00 sample id, set when loaded
    u32 m_04;       // 0x04
};

// A song (0x50 bytes). Each song owns 0x90 sample ids: regular segments from
// 0, beginnings from 0x48, ends from 0x60, transitions from 0x78.
struct SIMSSong {
    u8 m_00[0x20];               // 0x00
    s32 m_style;                 // 0x20
    u32 m_volume;                // 0x24 percent
    s32 m_loopSegment;           // 0x28 where the song loops to after its last segment, -1 = it ends
    u32 m_numSegments;           // 0x2C
    SIMSSegment* m_segments;     // 0x30
    u32 m_numTransitions;        // 0x34
    SIMSPiece* m_transitions;    // 0x38
    u32 m_numBeginnings;         // 0x3C
    SIMSPiece* m_beginnings;     // 0x40
    u32 m_numEnds;               // 0x44
    SIMSPiece* m_ends;           // 0x48
    u32 m_4C;                    // 0x4C
};

// The data header (0x10 bytes, 4 bytes into the load buffer; the songs follow
// it, then each song's segments (each segment's jumps after it),
// transitions, beginnings and ends).
struct SIMSData {
    u32 m_numSongs;       // 0x00
    SIMSSong* m_songs;    // 0x04 set when loaded
    u32 m_08;             // 0x08
    u32 m_0C;             // 0x0C
};

#define IMS_NUM_STYLES 0x2C

// States (m_state; names descriptive, after the handlers' messages).
enum {
    IMS_STATE_NONE = 0,
    IMS_STATE_READY = 1,                  // request the version
    IMS_STATE_LOADING_VERSION = 2,
    IMS_STATE_LOADED_VERSION = 3,         // request the index header (entry count)
    IMS_STATE_LOADING_INDEX_HEADER = 4,
    IMS_STATE_LOADED_INDEX_HEADER = 5,    // request the index body
    IMS_STATE_LOADING_INDEX_BODY = 6,
    IMS_STATE_LOADED_INDEX_BODY = 7,      // build the index entries
    IMS_STATE_LOADED_INDEX = 8,           // request the data size
    IMS_STATE_LOADING_DATA_HEADER = 9,
    IMS_STATE_LOADED_DATA_HEADER = 10,    // request the data
    IMS_STATE_LOADING_DATA = 11,
    IMS_STATE_LOADED_DATA = 12,           // fix up the data's pointers
    IMS_STATE_FIXED_UP = 13,
    IMS_STATE_LOADED = 14,
    IMS_STATE_STOPPED = 15,               // start a requested style
    IMS_STATE_STARTING = 16,              // waiting for the sample instance to play
    IMS_STATE_PLAYING = 17,
};

// What the sample instance plays (m_segmentType).
enum {
    IMS_SEGMENT_NONE = -1,
    IMS_SEGMENT_REGULAR = 0,
    IMS_SEGMENT_END = 1,
    IMS_SEGMENT_TRANSITION = 2,
    IMS_SEGMENT_BEGINNING = 3,
};

class CIMS : public CHeapBase {
public:
    CIMS();                                                   // 0x000C7928
    virtual ~CIMS();                                          // 0x000C84E9: shutdown()
    // The compiler's vector deleting destructor (vftable slot 0), written out.
    void* vectorDeletingDestructor(u32 flags);                // 0x000C8779

    // The instance (s_instance), created on first use.
    static BOOL create();                                     // 0x000C87C7
    static CIMS* getInstance();                               // 0x000C87EE (out of line)
    static BOOL destroy();                                    // 0x000C7A25

    BOOL setup(const char* name, const char* indexName, const char* wadName, s32 id);   // 0x000C8521
    BOOL shutdown();                                          // 0x000C842C
    BOOL update(f32 dt);                                      // 0x000C9840
    // Starts (or switches to) a style; `segment` is the regular segment to
    // start with, `maxLoops` how often the style's song may loop (-1 = always).
    BOOL start(s32 style, s32 segment, u32 maxLoops);         // 0x000C7EC8
    // 0: now; -1: at the end of the current segment (its end piece); else fade
    // out over that many updates.
    BOOL stop(s32 fade);                                      // 0x000C8342
    BOOL pause();                                             // 0x000C7F94
    BOOL resume(BOOL all);                                    // 0x000C7FD3

    BOOL getIsPlaying();                                      // 0x000C78CC
    BOOL findSong(s32 style, s32* out);                       // 0x000C7A40
    s32 getCurrentStyle();                                    // 0x000C7C6B
    BOOL updateVolume();                                      // 0x000C8018
    BOOL onSegmentStarted();                                  // 0x000C8275
    BOOL reset();                                             // 0x000C8289
    BOOL enqueueSample(u32 sample);                           // 0x000C8302

    // The loader's states.
    BOOL stateReady();                                        // 0x000C8A88
    BOOL stateLoadingVersion();                               // 0x000C7A8B
    BOOL stateLoadedVersion();                                // 0x000C8B12
    BOOL stateLoadingIndexHeader();                           // 0x000C7AA9
    BOOL stateLoadedIndexHeader();                            // 0x000C8C44
    BOOL stateLoadingIndexBody();                             // 0x000C7AC7
    BOOL stateLoadedIndexBody();                              // 0x000C81B9
    BOOL stateLoadedIndex();                                  // 0x000C8D63
    BOOL stateLoadingDataHeader();                            // 0x000C7AE5
    BOOL stateLoadedDataHeader();                             // 0x000C8DED
    BOOL stateLoadingData();                                  // 0x000C7B03
    BOOL stateLoadedData();                                   // 0x000C7B21
    BOOL stateLoaded();                                       // 0x000C7C4A

    // The player's states and helpers.
    BOOL stateStopped();                                      // 0x000C9291
    BOOL statePlaying();                                      // 0x000C976B
    BOOL statePlayingRegular();                               // 0x000C940B
    BOOL statePlayingBeginning();                             // 0x000C96BC
    BOOL statePlayingTransition();                            // 0x000C9710
    BOOL playRegularSegment(s32 song, SIMSSegment* segment, BOOL start);   // 0x000C8EED
    BOOL playBeginning(s32 song, SIMSPiece* beginning);       // 0x000C9080
    BOOL playEnd(s32 song, SIMSPiece* end);                   // 0x000C91BE
    BOOL playTransition(s32 song, SIMSPiece* transition);     // 0x000C9227

    // Callbacks (cdecl): the sample instance's events, the audio manager's
    // capture events, the disk manager's reads.
    static void callbackNP3(s32 event, s32 type, s32 index, u32 user1, u32 user2);   // 0x000C87F9
    static void callbackAudioMan(s32 event, u32 sample, u32 type, u32 id);           // 0x000C8985
    static void callbackDiskMan(u32 bytesRead, void* context, u32 userData);         // 0x000C8A4F

    static CIMS* s_instance;   // 0x0030AC38

    u32 m_isSetup;                       // 0x004
    u32 m_isLoaded;                      // 0x008 the data is loaded (state 14 reached)
    char m_versionName[0x60];            // 0x00C name + "VersionV3"
    char m_dataName[0x60];               // 0x06C name + "_<version>"
    char m_indexName[0x60];              // 0x0CC index name + "_<version>"
    char m_wadName[0x60];                // 0x12C WAD name (base padded with '_' to 9 chars) + "_<version>"
    u32 m_version;                       // 0x18C read from the version file
    u32 m_dataSize;                      // 0x190 read from the data file
    s32 m_id;                            // 0x194 setup argument (0x80000000 = none)
    CNP3Index* m_index;                  // 0x198 sample offsets in the WAD
    u8* m_buffer;                        // 0x19C load buffer (NP3New<u8>)
    u8* m_alignedBuffer;                 // 0x1A0 m_buffer aligned to 0x40
    s32 m_sampleHandle;                  // 0x1A4 the CNP3 sample instance, -1 = none
    s32 m_capture;                       // 0x1A8 capture under way (captureSample's first out handle), -1 = none
    s32 m_captureVoice;                  // 0x1AC captureSample's second out handle
    s32 m_queuedSample;                  // 0x1B0 sample queued on the instance, -1 = none
    s32 m_playingSample;                 // 0x1B4 sample the instance plays (released when replaced), -1 = none
    f32 m_dt;                            // 0x1B8 update() argument
    SIMSData* m_data;                    // 0x1BC
    s32 m_state;                         // 0x1C0 IMS_STATE_*
    u32 m_ending;                        // 0x1C4 the song ends after the current segment
    s32 m_requestedStyle;                // 0x1C8 -1 = none
    s32 m_currentSong;                   // 0x1CC -1 = none
    s32 m_segmentType;                   // 0x1D0 IMS_SEGMENT_*
    s32 m_segment;                       // 0x1D4 current regular segment
    s32 m_startSegment;                  // 0x1D8 start() argument, -1 = none
    f32 m_volume;                        // 0x1DC current song's volume / 100
    s32 m_style;                         // 0x1E0 current song's style, -1 = none
    u32 m_fadeFrames;                    // 0x1E4 450
    u32 m_fadeCounter;                   // 0x1E8 counts down while fading out, -1 = not fading
    u32 m_loopCount[IMS_NUM_STYLES];     // 0x1EC per style
    u32 m_maxLoops[IMS_NUM_STYLES];      // 0x29C per style, -1 = no limit
    u16 m_readsDone;                     // 0x34C disk reads completed (callbackDiskMan)
    u16 m_readsRequested;                // 0x34E disk reads requested
};
PON_SIZE(CIMS, 0x350);
PON_OFFSET(CIMS, m_version, 0x18C);
PON_OFFSET(CIMS, m_state, 0x1C0);
PON_OFFSET(CIMS, m_loopCount, 0x1EC);
PON_OFFSET(CIMS, m_readsDone, 0x34C);
PON_SIZE(SIMSSong, 0x50);
PON_SIZE(SIMSSegment, 0x18);
