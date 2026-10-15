// MoviePlayer.h - the game's movie layer: MoviePlayer (the abstract player,
// one instance at 0x002EEBAC), Movie2 (a playing movie with its sound) and the
// queues of movie textures waiting to start (functions 0x0003DBA4-0x0003E49C).
//
// File: Z:\M3\Code\Matrix\Shared\General\MoviePlayer.cpp, the __FILE__ of the
// player's allocation in 0x0003DE52. Class names from RTTI (MoviePlayer,
// vftable 0x002836A4; Movie2, vftable 0x00283618); the implementation classes
// sgMoviePlayer_CRI / CRIMoviePlayer and sgMovie_CRI / CRIMovie live in
// SG\SG_MoviePlayer.cpp. Method names from messages:
// "MoviePlayer::GetMovieAudioByName()" and "Movie2::soundLoad()"; everything
// else is descriptive. Interpretations marked "hypothesis" are unconfirmed.
#pragma once
#include <pon/pon.h>

#include "SU/SU_LinkList.h"
#include "unknown/GamePointers.h"

// ---- SUString as this file's code calls it ---------------------------------------------
// The movie name is an SUString (SU/SUString.h, one char pointer). This file
// calls its constructors and its destructor out of line (0x00117671,
// 0x001176B5, 0x00117479), but SUString.h defines the destructor inline, so the
// code here sees it through this view; config/symbols.d/MoviePlayer.tsv maps
// the constructors and the destructor to SUString's.
class MovieString {
public:
    MovieString();                                 // 0x00117671 SUString::SUString()
    MovieString(const char* s);                    // 0x001176B5 SUString::SUString(const char*)
    ~MovieString();                                // 0x00117479 SUString::~SUString()
    int Compare(const MovieString& other);         // 0x001175EC SUString::Compare(const SUString&)

    char* m_str;
};
PON_SIZE(MovieString, 4);

// ---- the movie sound records ---------------------------------------------------------------
// Record of common\misc\FMVSoundsV2.bin (0x54 bytes; loaded by SX2Game.cpp's
// LoadEffectBins into g_movieAudio / g_movieAudioCount).
struct MovieAudio {
    char name[0x40];            // 0x00: matched (upper case) as a substring of the movie name
    s32 sound;                  // 0x40: sound id (its low 16 bits are played), -1 = none
    u8 m_44[0x4C - 0x44];
    s32 muteGameSound;          // 0x4C: non-zero (or no record at all): soundLoad() mutes the game's sound groups
    u8 m_50[0x54 - 0x50];
};
PON_SIZE(MovieAudio, 0x54);
PON_OFFSET(MovieAudio, sound, 0x40);
PON_OFFSET(MovieAudio, muteGameSound, 0x4C);

// ---- movie textures ------------------------------------------------------------------------
// The object a movie texture keeps at +0x5C until its movie starts (deleted
// through its virtual destructor).
class MovieFrameData {
public:
    virtual ~MovieFrameData();
};

// A texture frame (a resource record whose name is its first bytes).
struct MovieTextureFrame {
    char name[0x21];            // 0x00: the movie name (a C string)
    u8 flags21;                 // 0x21: bit 1: the frame is a movie
    u8 m_22[0x5C - 0x22];
    MovieFrameData* data;       // 0x5C
};
PON_OFFSET(MovieTextureFrame, flags21, 0x21);
PON_OFFSET(MovieTextureFrame, data, 0x5C);

// A texture with frames (RimBgTexture in gameRimExeBgObj.h); bit 0 of +0x25
// marks textures that may hold movies.
class MovieTexture {
public:
    MovieTextureFrame* GetFrame(u32 index);        // 0x000A896F: returns frames[index]

    u8 m_00[0x25];
    u8 flags25;                 // 0x25
    u8 m_26[0x54 - 0x26];
    u32 frameCount;             // 0x54
    u8 m_58[0x60 - 0x58];
    s32 frameIds[0x18];         // 0x60: resource ids of the frames
    MovieTextureFrame* frames[0x18];   // 0xC0: resolved frames (NULL until looked up)
};
PON_OFFSET(MovieTexture, flags25, 0x25);
PON_OFFSET(MovieTexture, frameCount, 0x54);
PON_OFFSET(MovieTexture, frameIds, 0x60);
PON_OFFSET(MovieTexture, frames, 0xC0);

// ---- Movie2 --------------------------------------------------------------------------------
class Movie2 {
public:
    Movie2(s32 a1, u8 counted, s32 a3, s32 a4);    // 0x0003DCE6 (a bool tested as a byte)
    virtual ~Movie2();                             // 0x0003E419 (slot 0: 0x0003E481)
    bool soundLoad();                              // 0x0003E1CC: prepares the movie's sound
    bool soundStart();                             // 0x0003E2E8: starts it (name hypothesis)
    bool soundUnload();                            // 0x0003E325: frees it, restores the game's sound

    u8 m_counted;               // 0x04: counted in MoviePlayer::m_counted (bool)
    MovieString m_name;         // 0x08
    s32 m_0C;                   // 0x0C
    f32 m_10;                   // 0x10
    f32 m_14;                   // 0x14
    void* m_18;                 // 0x18: the texture frame playing it (StartTextureMovies)
    u32 m_1C;
    s32 m_20;                   // 0x20
    MovieAudio* m_audio;        // 0x24: set by the implementation (SG_MoviePlayer.cpp)
    s32 m_soundHandle;          // 0x28: -1 = none
    s32 m_soundState;           // 0x2C: 0 none, 1 prepared, 2 (sound event 0), 3 started
    s32 m_mutedGame;            // 0x30: 1 while soundLoad() has muted the game's sound
};
PON_OFFSET(Movie2, m_name, 0x08);
PON_OFFSET(Movie2, m_audio, 0x24);
PON_OFFSET(Movie2, m_mutedGame, 0x30);

// ---- MoviePlayer ---------------------------------------------------------------------------
class MoviePlayer {
public:
    MoviePlayer();                                 // 0x0003E0F2
    virtual ~MoviePlayer();                        // 0x0003E10C (slot 0: 0x0003E3FD)
    // Slots 1-3 are pure virtual in the original (_purecall in the vftable); the
    // CRI player implements them. They are declared non-pure here because clang
    // replaces the deleting destructor of an abstract class with a trap;
    // config/symbols.d/MoviePlayer.tsv maps them to _purecall (0x001FA474).
    // Starts a movie: the name, the "exclusive" flag of the queue, the texture
    // frame and the queued value (hypothesis from StartTextureMovies).
    virtual Movie2* Play(const MovieString& name, s32 exclusive, MovieTextureFrame* frame, s32 a4);
    virtual void Update();                         // slot 2: called every frame by MoviePlayer_Update
    virtual void StopAll();                        // slot 3: called before the player is deleted (hypothesis)

    MovieAudio* GetMovieAudioByName(const char* name);   // 0x0003DD83 (does not use `this`)
    Movie2* FindMovie(const MovieString& name);    // 0x0003DF00
    void StopMovie(const MovieString& name);       // 0x0003E11A

    s32 m_counted;              // 0x04: movies created with Movie2::m_counted
    SU_LinkList<Movie2*> m_movies;  // 0x08
};
PON_SIZE(MoviePlayer, 0x18);
PON_OFFSET(MoviePlayer, m_movies, 0x08);

// The CRI implementation (SG\SG_MoviePlayer.cpp, 0x18 bytes; RTTI
// sgMoviePlayer_CRI : CRIMoviePlayer : MoviePlayer). Only its constructor is
// used here; the overrides are SG_MoviePlayer.cpp's.
class CRIMoviePlayer : public MoviePlayer {
public:
    // Inline (empty): its out-of-line copy 0x0016561B (jmp ~MoviePlayer) is only
    // referenced by the unwind data of sgMoviePlayer_CRI's constructor
    // (SG_MoviePlayer.cpp writes it as a free function).
    ~CRIMoviePlayer() {}
};
PON_SIZE(CRIMoviePlayer, 0x18);

class sgMoviePlayer_CRI : public CRIMoviePlayer {
public:
    sgMoviePlayer_CRI();                           // 0x0016590F (config/symbols.d)
    virtual ~sgMoviePlayer_CRI();                  // 0: 0x00165620 (deleting 0x001659BD)
    virtual Movie2* Play(const MovieString& name, s32 exclusive, MovieTextureFrame* frame, s32 a4);   // 1: 0x00165CAE
    // Slot 2 (0x00165A99) returns 1; it is written as the non-virtual UpdateMovies.
    virtual void Update();
    virtual void StopAll();                        // 3: 0x001659D9
    s32 UpdateMovies();                            // 0x00165A99 (slot 2)
};
PON_SIZE(sgMoviePlayer_CRI, 0x18);

// ---- the queues of movie textures ----------------------------------------------------------
// Element of the two queues at 0x002EEBB4 and 0x002EEBC4 ("List_PendingMovies").
struct MoviePending {
    MovieTexture* texture;
    s32 value;                  // passed on to MoviePlayer::Play (argument 4)
};

// Instances of SU_LinkList.h this file emitted (defined in MoviePlayer.cpp) and
// the folded copies it calls.
template <> SULinkNode<MoviePending>* SU_LinkList<MoviePending>::NewNode(SULinkNode<MoviePending>* prev,
                                                                         SULinkNode<MoviePending>* next,
                                                                         const char* name);   // 0x0003DE95
template <> SU_LinkList<MoviePending>::~SU_LinkList();                                      // 0x0003DEC0
template <> SULinkNode<Movie2*>* SU_LinkList<Movie2*>::FindValue(Movie2* value, SULinkNode<Movie2*>* after);  // 0x0003DF2D
template <> MoviePending* SU_LinkList<MoviePending>::AddTail(const char* name);             // 0x0003DF4B
template <> void SU_LinkList<MoviePending>::Clear();                                        // 0x0014A9F7
template <> void SU_LinkList<Movie2*>::Clear();                                             // 0x0014A9F7
template <> void SU_LinkList<MoviePending>::Remove(SULinkNode<MoviePending>* node);         // 0x0012BEE9
template <> void SU_LinkList<Movie2*>::Remove(SULinkNode<Movie2*>* node);                   // 0x0012BEE9
template <> SULinkNode<MoviePending>* SU_LinkList<MoviePending>::Find(const MoviePending& value,
                                                                      SULinkNode<MoviePending>* after);   // 0x000F924B

// ---- globals -------------------------------------------------------------------------------
extern MovieAudio* g_movieAudio;                // 0x002EEBA4
extern u32 g_movieAudioCount;                   // 0x002EEBA8
extern MoviePlayer* g_moviePlayer;              // 0x002EEBAC
extern s32 g_movieHold;                         // 0x002EEBB0: set by a RIM command (0x00123E1F)
extern SU_LinkList<MoviePending> g_moviesExclusive;   // 0x002EEBB4
extern SU_LinkList<MoviePending> g_moviesPending;     // 0x002EEBC4

// ---- functions -----------------------------------------------------------------------------
void MoviePlayer_SetGameSoundPaused(s32 paused);                                   // 0x0003DBBA
s32 StartTextureMovies(MovieTexture* texture, s32 exclusive, s32 value);           // 0x0003DBFC
void MoviePlayer_Update();                                                         // 0x0003DCD6
void MoviePlayer_Create();                                                         // 0x0003DE52
void MoviePlayer_Destroy();                                                        // 0x0003DEC5
void MoviePlayer_StartPending();                                                   // 0x0003DF73
void Texture_StartMovie(MovieTexture* texture, u8 exclusive, s32 value);           // 0x0003E04D
void MoviePlayer_Frame();                                                          // 0x0003E0B3
void MoviePlayer_StopMovie(const MovieString& name);                               // 0x0003E153
void Texture_StopMovie(MovieTexture* texture);                                     // 0x0003E167
