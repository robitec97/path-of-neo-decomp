// MoviePlayer.cpp - the movie layer (0x0003DBA4-0x0003E49C, between the
// CLoadSaveManager code and the RPG interface): the player singleton, Movie2's
// sound handling, the queues of movie textures started once per frame, and the
// SU_LinkList instances the file emitted. See MoviePlayer.h for what is known
// and what is hypothesis.
#include "MoviePlayer.h"

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/RimTrace.h"

#define MOVIEPLAYER_FILE "Z:\\M3\\Code\\Matrix\\Shared\\General\\MoviePlayer.cpp"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strstr(const char* s, const char* find);

// ---- externals -----------------------------------------------------------------------------
PON_REF(0x000A896F, &MovieTexture::GetFrame);
PON_REF(0x001175EC, &MovieString::Compare);
PON_REF(0x0014A9F7, &SU_LinkList<MoviePending>::Clear);
PON_REF(0x0014A9F7, &SU_LinkList<Movie2*>::Clear);
PON_REF(0x0012BEE9, &SU_LinkList<MoviePending>::Remove);
PON_REF(0x0012BEE9, &SU_LinkList<Movie2*>::Remove);
PON_REF(0x000F924B, &SU_LinkList<MoviePending>::Find);

// The resource manager (0x0030FDE8): looks a resource up by id (flags 0); the
// texture frame is the resource's +8.
struct MovieResource {
    u8 m_00[8];
    MovieTextureFrame* frame;   // 0x08
};
class MovieResourceManager {
public:
    MovieResource* Find_0014B59D(s32 id, s32 a2, s32 flags);   // 0x0014B59D
};
PON_REF(0x0014B59D, &MovieResourceManager::Find_0014B59D);
extern MovieResourceManager* g_movieResources_0030FDE8;
PON_REF(0x0030FDE8, &g_movieResources_0030FDE8);

// The game object at GamePointers::m_140 as seen here: slots 14 and 15 (the
// game's sound pause, hypothesis).
class MovieGameSound {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void SetSoundPaused(s32 paused);   // slot 14 (+0x38)
    virtual void PrepareSoundPause();          // slot 15 (+0x3C)
};

// The NP3 sound engine (0x002EA6D8) and its mix manager (0x002EA6DC), created
// on first use by 0x00022E10 / 0x00022E2B (same names as SX2Game.cpp where it
// declares them). Method names are descriptive; the group ids 0, 4, 1, 5, 6, 3
// are the sound groups soundLoad() silences (hypothesis).
typedef void (*MovieSoundCallback)(s32 event, s32 a2, s32 a3, Movie2* movie);
class MovieSoundEngine {
public:
    bool Fn_000C9BB4(s32 group);                                     // 0x000C9BB4
    s32 Fn_000CB998(s32 group);                                      // 0x000CB998
    void Fn_000CEFF0(f32 a, f32 b);                                  // 0x000CEFF0
    s32 Prepare_000CB7B3(s32 sound, s32 a2, MovieSoundCallback callback, Movie2* user, s32 a5,
                         s32* handle);                               // 0x000CB7B3
    s32 Fn_000CACF9(s32 handle, s32 a2);                             // 0x000CACF9
    s32 Fn_000CAD68(s32 handle, s32 a2, s32 a3);                     // 0x000CAD68
    s32 Fn_000CB2B9(s32 handle, s32 a2, s32 a3, s32 a4, s32 a5);     // 0x000CB2B9
    s32 Fn_000CABF9(s32 handle, s32 a2);                             // 0x000CABF9
    s32 Fn_000C9BD1(s32 group, s32 a2);                              // 0x000C9BD1
    s32 Fn_000CBB4A(s32 group, s32 a2);                              // 0x000CBB4A
};
PON_REF(0x000C9BB4, &MovieSoundEngine::Fn_000C9BB4);
PON_REF(0x000CB998, &MovieSoundEngine::Fn_000CB998);
PON_REF(0x000CEFF0, &MovieSoundEngine::Fn_000CEFF0);
PON_REF(0x000CB7B3, &MovieSoundEngine::Prepare_000CB7B3);
PON_REF(0x000CACF9, &MovieSoundEngine::Fn_000CACF9);
PON_REF(0x000CAD68, &MovieSoundEngine::Fn_000CAD68);
PON_REF(0x000CB2B9, &MovieSoundEngine::Fn_000CB2B9);
PON_REF(0x000CABF9, &MovieSoundEngine::Fn_000CABF9);
PON_REF(0x000C9BD1, &MovieSoundEngine::Fn_000C9BD1);
PON_REF(0x000CBB4A, &MovieSoundEngine::Fn_000CBB4A);
class MovieMixMan {
public:
    s32 StartProgram_000D2F39(s32 id, s32 a2, s32 a3);   // 0x000D2F39: "CNP3MixMan::startProgram()"
    s32 Fn_000D2FB5(s32 id, s32 a2, s32 a3);             // 0x000D2FB5
};
PON_REF(0x000D2F39, &MovieMixMan::StartProgram_000D2F39);
PON_REF(0x000D2FB5, &MovieMixMan::Fn_000D2FB5);
extern MovieSoundEngine* g_movieNP3_002EA6D8;
extern MovieMixMan* g_movieMixMan_002EA6DC;
PON_REF(0x002EA6D8, &g_movieNP3_002EA6D8);
PON_REF(0x002EA6DC, &g_movieMixMan_002EA6DC);
bool NP3_Ensure_00022E10();
bool MixMan_Ensure_00022E2B();
PON_REF(0x00022E10, &NP3_Ensure_00022E10);
PON_REF(0x00022E2B, &MixMan_Ensure_00022E2B);

// The game's main state (SX2Game.cpp: SX2GameMain runs while 2); 3 asks the
// frame loop to start the queued exclusive movies.
extern s32 g_gameState_002EF238;
PON_REF(0x002EF238, &g_gameState_002EF238);

// Level 19 load point 2 (the front end, hypothesis) never pauses the game's sound.
static inline bool MoviePlayer_IsFrontEnd() {
    return g_gamePointers->level == 0x13 && g_gamePointers->loadpoint == 2;
}

// ---- globals -------------------------------------------------------------------------------
PON_DATA(0x002EEBA4) MovieAudio* g_movieAudio;
PON_DATA(0x002EEBA8) u32 g_movieAudioCount;
PON_DATA(0x002EEBAC) MoviePlayer* g_moviePlayer;
PON_DATA(0x002EEBB0) s32 g_movieHold;
PON_DATA(0x002EEBB4) SU_LinkList<MoviePending> g_moviesExclusive;
PON_DATA(0x002EEBC4) SU_LinkList<MoviePending> g_moviesPending;

// ---- test fixtures -------------------------------------------------------------------------
// "gp": gamepointers at 0x40900000 (level/load point poked per test).
// PON_FIXTURE gp: poke=0x002EEC54:0x40900000
// "player": the movie player at 0x40A00000 with MoviePlayer's vftable (its
// slots 1-3 are _purecall, which the harness stubs).
// PON_FIXTURE player: poke=0x002EEBAC:{0x40A00000|0x40A00000|0x40A00000|0} poke=0x40A00000:0x002836A4

// ---- header code emitted with this file ----------------------------------------------------
// SX3PlayerGoal's constructor (SX3Player.h). Its only caller is SX3Player.cpp's
// node constructor (0x00048675); the copy sits at the start of this file's code
// (hypothesis: an inline constructor emitted here, as SX2Game.cpp starts with
// header code).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003DBA4) SX3PlayerGoal::SX3PlayerGoal() {
    m_kind = -1;
    m_id = -1;
    m_value = -1;
    m_08 = 0;
    m_done = false;
}

// ---- the game's sound while movies play ----------------------------------------------------
// Pauses (1) or resumes (0) the game's sound through the object at
// GamePointers::m_140, except in the front end. Also called by 0x0016F8C2.
// The object's vftable is faked in the arena (slot 14: a `ret 4` function, slot 15: a plain `ret`).
// PON_FIXTURE gp140: poke=0x40B00000:0x40B10000 poke=0x40B10038:0x001384DA poke=0x40B1003C:0x00023ECD
// PON_TEST: args={1|0|2} ret=void use=gp use=gp140 poke=0x40900140:{0x40B00000|0x40B00000|0}
// PON_TEST: poke=0x002EEC54:{0x40900000|0x40900000|0x40900000|0}
// PON_TEST: poke=0x40900120:{0x13|0x13|5} poke=0x40900124:{2|1|2}
PON_FUNC(0x0003DBBA) void MoviePlayer_SetGameSoundPaused(s32 paused) {
    GamePointers* gp = g_gamePointers;
    if (gp == NULL || gp->m_140 == NULL)
        return;
    if (gp->level == 0x13 && gp->loadpoint == 2)
        return;
    ((MovieGameSound*)gp->m_140)->PrepareSoundPause();
    ((MovieGameSound*)g_gamePointers->m_140)->SetSoundPaused(paused);
}

// Starts the movies of a texture's frames: frames not resolved yet are looked
// up by id; each movie frame is passed to the player by name, and its +0x5C
// object is deleted once the movie exists. Returns 1 if a movie started.
// "tex": a movie texture at 0x40000100 with up to three frames.
// PON_FIXTURE tex: poke=0x40000125:{1|1|1|3|0} poke=0x40000154:{3|1|2|0}
// PON_FIXTURE tex: poke=0x400001C0:{0x40C00000|0|0x40C00000} poke=0x400001C4:{0|0x40C10000|0x40C10000}
// PON_FIXTURE tex: poke=0x400001C8:{0x40C20000|0} poke=0x40000160:{5|7} poke=0x40000164:{6|8}
// PON_FIXTURE tex: poke=0x40C00021:{2|0|3} poke=0x40C10021:{2|2|0} poke=0x40C20021:{0|2}
// PON_FIXTURE tex: poke=0x40C0005C:{0x40D00000|0} poke=0x40C1005C:{0|0x40D10000} poke=0x40C2005C:0x40D20000
// PON_FIXTURE tex: poke=0x40D00000:0x00283618 poke=0x40D10000:0x00283618 poke=0x40D20000:0x00283618
// The player's vftable is faked (slot 1 must pop its four arguments: 0x0015546B is a `ret 0x10`).
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0},{0|1},int ret=int seeds=128 use=tex
// PON_TEST: poke=0x002EEBAC:0x40A00000 poke=0x40A00000:0x40A10000 poke=0x40A10004:0x0015546B
// PON_TEST: execute=0x000A896F stub=0x0014B59D:{0x40E00000|0|0x40E00000} poke=0x40E00008:{0x40C10000|0x40C20000}
// PON_TEST: stub=0x0015546B:{0x40F00000|0|0x40F00000|0x40F10000}
PON_FUNC(0x0003DBFC) s32 StartTextureMovies(MovieTexture* texture, s32 exclusive, s32 value) {
    s32 started = 0;
    if (texture == NULL || !(texture->flags25 & 1))
        return started;
    for (u32 i = 0; i < texture->frameCount; i++) {
        MovieTextureFrame* frame = texture->GetFrame(i);
        if (frame == NULL) {
            MovieResource* resource = g_movieResources_0030FDE8->Find_0014B59D(texture->frameIds[i], 0, 0);
            if (resource == NULL)
                continue;
            frame = resource->frame;
            texture->frames[i] = frame;
        }
        if (frame->flags21 & 2) {
            MovieString name(frame->name);
            Movie2* movie = g_moviePlayer->Play(name, exclusive, frame, value);
            if (movie != NULL) {
                movie->m_18 = frame;
                started = 1;
                delete frame->data;
                frame->data = NULL;
            }
        }
    }
    return started;
}

// Platform callback (0x002EFB2C, set by 0x00177EEF): the player's per-frame update.
// PON_TEST: ret=void use=player
PON_FUNC(0x0003DCD6) void MoviePlayer_Update() {
    if (g_moviePlayer != NULL)
        g_moviePlayer->Update();
}

// ---- Movie2 ---------------------------------------------------------------------------------
// The flag is tested as a byte (u8 here so all of its bits count).
// PON_TEST: conv=thiscall args=int,{0|1|2|0x100},ptr,int ret=ptr use=player
PON_FUNC(0x0003DCE6) Movie2::Movie2(s32 a1, u8 counted, s32 a3, s32 a4) {
    m_20 = a4;
    m_18 = (void*)a3;
    m_counted = counted;
    if (m_counted)
        g_moviePlayer->m_counted++;
    m_soundHandle = -1;
    m_0C = a1;
    m_14 = 0.0f;
    m_10 = 0.0f;
    m_audio = NULL;
    m_soundState = 0;
    m_mutedGame = 0;
}

// Sound event callback given to the engine by soundLoad(): event 0 marks the
// sound (state 2, hypothesis: ready), event 9 forgets it (hypothesis: finished).
// PON_TEST: args={0|9|1|-1},int,int,0x40000100 ret=void
PON_FUNC(0x0003DD41) void Movie2_SoundEvent(s32 event, s32, s32, Movie2* movie) {
    if (event == 0) {
        movie->m_soundState = 2;
        return;
    }
    if (event == 9) {
        movie->m_soundState = 0;
        movie->m_soundHandle = -1;
    }
}

// ASCII upper case in place (signed chars: only 'a'..'z' change).
// PON_TEST: args=str:hello|Movie_01.sfd|abcxyz{}`|ZZz ret=void
PON_FUNC(0x0003DD68) void Movie_StrUpper(char* s) {
    for (; *s != 0; s++) {
        if (*s >= 'a' && *s <= 'z')
            *s -= 0x20;
    }
}

// Finds the movie's sound record: the first record whose name (upper case) is
// part of the movie name (upper case). The two 255-byte buffers are zeroed
// first, as in the original. A member that does not use `this` (the CRI
// player calls it on itself, 0x00165D4E).
// "audio": three records at 0x40100000 named "intro", "LOGO" and "x".
// PON_FIXTURE audio: poke=0x002EEBA4:{0x40100000|0x40100000|0x40100000|0} poke=0x002EEBA8:{3|3|1|2|0}
// PON_FIXTURE audio: poke=0x40100000:0x72746E69 poke=0x40100004:0x6F poke=0x40100054:0x4F474F4C poke=0x40100058:0
// PON_FIXTURE audio: poke=0x401000A8:{0x78|0x6F72746E} poke=0x401000AC:0
// A NULL table: the record at address 0 has an empty name, which every name contains.
// PON_FIXTURE audio: poke=0x00000000:0
// strcpy, the upper-casing and strstr run for real.
// PON_TEST: conv=thiscall args=str:Movies\intro01.sfd|logo.SFD|none|LOGO_intro|x ret=ptr seeds=96 use=audio
// PON_TEST: execute=0x001FA1D0,0x0003DD68,0x001FA490
PON_FUNC(0x0003DD83) MovieAudio* MoviePlayer::GetMovieAudioByName(const char* name) {
    char upperName[255] = {0};
    char upperEntry[255] = {0};
    strcpy(upperName, name);
    Movie_StrUpper(upperName);
    for (u32 i = 0; i < g_movieAudioCount; i++) {
        strcpy(upperEntry, g_movieAudio[i].name);
        Movie_StrUpper(upperEntry);
        if (strstr(upperName, upperEntry) != NULL) {
            // The record's address is tested (only NULL when the table is).
            u32 found = i * sizeof(MovieAudio) + (u32)g_movieAudio;
            if (found != 0)
                return (MovieAudio*)found;
            break;
        }
    }
    RimTrace("MoviePlayer::GetMovieAudioByName():  Failed to find sound data for movie %s!\n", name);
    return NULL;
}

// Creates the player (called once by SX2Game.cpp's engine start, 0x0003DE52 there).
// PON_TEST: ret=void stub=0x00046D5B:{0x40100000|0}
PON_FUNC(0x0003DE52) void MoviePlayer_Create() {
    g_moviePlayer = new (MOVIEPLAYER_FILE, 0x35D) sgMoviePlayer_CRI;
}

// ---- SU_LinkList<MoviePending> (SU_LinkList.h) ---------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr stub=0x00046D5B:{0x40100000|0x40200000}
template <> PON_FUNC(0x0003DE95) SULinkNode<MoviePending>* SU_LinkList<MoviePending>::NewNode(SULinkNode<MoviePending>* prev,
                                                                                  SULinkNode<MoviePending>* next,
                                                                                  const char* name) {
    return NewNodeBody(prev, next, name);
}

// The out-of-line destructor the queues' atexit handlers call (0x0021AF8D,
// 0x0021AF97); Clear() is a folded copy in another file.
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x0003DEC0) SU_LinkList<MoviePending>::~SU_LinkList() {
    Clear();
}

// Platform callback (0x002EFB30, set by 0x00177EEF): empties both queues and
// deletes the player.
// PON_TEST: ret=void use=player
PON_FUNC(0x0003DEC5) void MoviePlayer_Destroy() {
    g_moviesExclusive.Clear();
    g_moviesPending.Clear();
    if (g_moviePlayer != NULL) {
        g_moviePlayer->StopAll();
        delete g_moviePlayer;
        g_moviePlayer = NULL;
    }
}

// The playing movie of that name, or NULL.
// "movies": three nodes at 0x40100000 (+0x10, +0x20) holding Movie2s at 0x40200000 (+0x100, +0x200).
// PON_FIXTURE movies: poke=0x4F000108:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100010|0}
// PON_FIXTURE movies: poke=0x40100010:{0x40100020|0} poke=0x40100020:0
// PON_FIXTURE movies: poke=0x40100008:0x40200000 poke=0x40100018:0x40200100 poke=0x40100028:0x40200200
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=96 use=movies stub=0x001175EC:{1|0|-1|1|1|0}
PON_FUNC(0x0003DF00) Movie2* MoviePlayer::FindMovie(const MovieString& name) {
    for (SULinkNode<Movie2*>* node = m_movies.m_head; node != NULL;) {
        Movie2* movie = node->m_data;
        node = node->m_next;
        if (movie->m_name.Compare(name) == 0)
            return movie;
    }
    return NULL;
}

// PON_TEST: conv=thiscall args={0x40200000|0x40200100|0x40200200|7},{0|0|0x40100000|0x40100010} ret=ptr
// PON_TEST: seeds=96 poke=0x4F000100:{0x40100000|0x40100000|0} poke=0x40100000:{0x40100010|0}
// PON_TEST: poke=0x40100010:{0x40100020|0} poke=0x40100020:0
// PON_TEST: poke=0x40100008:0x40200000 poke=0x40100018:0x40200100 poke=0x40100028:0x40200200
template <> PON_FUNC(0x0003DF2D) SULinkNode<Movie2*>* SU_LinkList<Movie2*>::FindValue(Movie2* value, SULinkNode<Movie2*>* after) {
    return FindValueBody(value, after);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|0x40300000} stub=0x00046D5B:{0x40100000|0x40200000}
template <> PON_FUNC(0x0003DF4B) MoviePending* SU_LinkList<MoviePending>::AddTail(const char* name) {
    return AddTailBody(name);
}

// ---- the queues -------------------------------------------------------------------------------
// Starts the queued movie textures (end of MoviePlayer_Frame). Exclusive ones
// first ask the frame loop for state 3 (unless in the front end) and start on
// the next call with the game's sound paused; when the state is still 3
// afterwards the sound is resumed only if no counted movie plays.
// "queues": two nodes in each queue (0x40100000/+0x10 exclusive, 0x40110000/+0x10 pending).
// PON_FIXTURE queues: poke=0x002EEBB4:{0x40100000|0|0x40100010} poke=0x002EEBBC:{2|0|1}
// PON_FIXTURE queues: poke=0x40100000:{0x40100010|0} poke=0x40100010:0
// PON_FIXTURE queues: poke=0x40100008:0x40000100 poke=0x4010000C:5 poke=0x40100018:0x40000200 poke=0x4010001C:6
// PON_FIXTURE queues: poke=0x002EEBC4:{0x40110000|0|0x40110010} poke=0x40110000:{0x40110010|0} poke=0x40110010:0
// PON_FIXTURE queues: poke=0x40110008:0x40000300 poke=0x4011000C:7 poke=0x40110018:0x40000400 poke=0x4011001C:8
// PON_TEST: ret=void seeds=128 use=gp use=player use=queues poke=0x002EF238:{3|2|3|0|3}
// PON_TEST: poke=0x40900120:{0x13|5|0x13|0x13} poke=0x40900124:{2|2|1} poke=0x40A00004:{0|1|2}
// PON_TEST: poke=0x40900000:{0xFFFFFFFF|4|0}
// The push-count heuristic takes the register saves (push ebx/esi/edi before
// the first call, whose `pop ecx` comes one instruction later) as three more
// arguments of 0x0003DBBA; only its real argument (word 0) is compared.
// PON_TEST: argmask=0x0003DBBA:1:0 argmask=0x0003DBBA:2:0 argmask=0x0003DBBA:3:0
// The harness does not compare 0x0003DBBA's argument at all (its indirect call
// hides the later read of [esp+4] from the argument-read scan), so it runs for
// real and the argument reaches the faked slot 14 (0x001384DA, which reads it).
// PON_TEST: execute=0x0003DBBA use=gp140 poke=0x40900140:0x40B00000
PON_FUNC(0x0003DF73) void MoviePlayer_StartPending() {
    if (g_moviesExclusive.m_count != 0) {
        if (g_gameState_002EF238 != 3 && !MoviePlayer_IsFrontEnd()) {
            g_gameState_002EF238 = 3;
            return;
        }
        MoviePlayer_SetGameSoundPaused(1);
        g_gameState_002EF238 = 2;
        for (SULinkNode<MoviePending>* node = g_moviesExclusive.m_head; node != NULL;) {
            SULinkNode<MoviePending>* next = node->m_next;
            StartTextureMovies(node->m_data.texture, 1, node->m_data.value);
            g_moviesExclusive.Remove(node);
            node = next;
        }
    }
    for (SULinkNode<MoviePending>* node = g_moviesPending.m_head; node != NULL;) {
        SULinkNode<MoviePending>* next = node->m_next;
        StartTextureMovies(node->m_data.texture, 0, node->m_data.value);
        g_moviesPending.Remove(node);
        node = next;
    }
    if (g_gameState_002EF238 == 3) {
        MoviePlayer_SetGameSoundPaused(g_moviePlayer != NULL && g_moviePlayer->m_counted != 0);
        g_gameState_002EF238 = 2;
        g_gamePointers->m_000 &= ~4u;
    }
}

// Queues a movie texture's movies (gameRimExeBgObj.cpp, Louie and 0x001386C9):
// exclusive ones only once (by texture, Find compares the texture).
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0},{0|1|0x100|1},int ret=void seeds=96
// PON_TEST: poke=0x40000125:{1|1|0|3} stub=0x000F924B:{0|0x40300000} stub=0x0003DF4B:{0x40100000|0x40200000}
PON_FUNC(0x0003E04D) void Texture_StartMovie(MovieTexture* texture, u8 exclusive, s32 value) {
    if (texture == NULL || !(texture->flags25 & 1))
        return;
    MoviePending entry;
    entry.texture = texture;
    entry.value = value;
    if (!exclusive) {
        MoviePending* pending = g_moviesPending.AddTail("List_PendingMovies");
        pending->texture = texture;
        pending->value = value;
    } else if (g_moviesExclusive.Find(entry, NULL) == NULL) {
        MoviePending* pending = g_moviesExclusive.AddTail("List_PendingMovies");
        pending->texture = texture;
        pending->value = value;
    }
}

// Per-frame entry (SX2Game_Frame): while held, only finishes a pending
// state 3; otherwise starts the queued movies.
// PON_TEST: ret=void use=player poke=0x002EEBB0:{1|1|0|1} poke=0x002EF238:{3|2|3}
// The list count (+0x10) and the counted movies (+4) differ, as the queue starter tests the latter.
// PON_TEST: poke=0x40A00010:{0|1|5|0} poke=0x40A00004:{1|0|0|2|1}
// 0x0003DBBA runs for real (see MoviePlayer_StartPending) outside the front end.
// PON_TEST: execute=0x0003DBBA use=gp use=gp140 poke=0x40900140:0x40B00000
// PON_TEST: poke=0x40900120:{5|0x13} poke=0x40900124:{1|2}
PON_FUNC(0x0003E0B3) void MoviePlayer_Frame() {
    if (g_movieHold != 0) {
        if (g_gameState_002EF238 == 3) {
            MoviePlayer_SetGameSoundPaused(g_moviePlayer != NULL && g_moviePlayer->m_movies.m_count != 0);
            g_gameState_002EF238 = 2;
        }
        return;
    }
    MoviePlayer_StartPending();
}

// ---- MoviePlayer ------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0003E0F2) MoviePlayer::MoviePlayer() {
    m_counted = 0;
}

// The empty statement keeps the vftable store MSVC makes; the list's inline
// destructor tail-calls Clear().
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0003E10C) MoviePlayer::~MoviePlayer() {
    ;
}

// Deletes the movie of that name.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=96 stub=0x0003DF00:{0x40200000|0|0x40200000}
// PON_TEST: stub=0x0003DF2D:{0x40100000|0} poke=0x40200000:0x00283618
PON_FUNC(0x0003E11A) void MoviePlayer::StopMovie(const MovieString& name) {
    Movie2* movie = FindMovie(name);
    if (movie == NULL)
        return;
    SULinkNode<Movie2*>* node = m_movies.FindValue(movie, NULL);
    if (node != NULL)
        m_movies.Remove(node);
    delete movie;
}

// PON_TEST: args=ptr ret=void use=player
PON_FUNC(0x0003E153) void MoviePlayer_StopMovie(const MovieString& name) {
    if (g_moviePlayer != NULL)
        g_moviePlayer->StopMovie(name);
}

// Stops the movies of a texture's movie frames (by name).
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0} ret=void seeds=96 use=tex execute=0x000A896F
PON_FUNC(0x0003E167) void Texture_StopMovie(MovieTexture* texture) {
    if (texture == NULL || !(texture->flags25 & 1))
        return;
    for (u32 i = 0; i < texture->frameCount; i++) {
        MovieTextureFrame* frame = texture->GetFrame(i);
        if (frame->flags21 & 2) {
            MovieString name(frame->name);
            MoviePlayer_StopMovie(name);
        }
    }
}

// ---- Movie2 sound -------------------------------------------------------------------------------
// "snd": the movie at 0x4F000100 with its sound record at 0x40100000.
// PON_FIXTURE snd: poke=0x002EF594:0x40800000 poke=0x408002E0:{1|1|1|0} poke=0x002EA6D8:0x40B00000
// PON_FIXTURE snd: poke=0x002EA6DC:0x40B10000 poke=0x4F000124:{0x40100000|0x40100000|0}
// PON_FIXTURE snd: poke=0x4010004C:{0|1} poke=0x40100040:{0x12345|-1|7}
// The sound id's low 16 bits are pushed zero-extended (movzx).
// PON_TEST: conv=thiscall ret=bool seeds=96 use=snd stub=0x000CB7B3:{1|0|1}
PON_FUNC(0x0003E1CC) bool Movie2::soundLoad() {
    NP3_Ensure_00022E10();
    MovieSoundEngine* np3 = g_movieNP3_002EA6D8;
    if (g_debugSettings->m_2E0 == 0)
        return true;
    if (m_audio == NULL || m_audio->muteGameSound != 0) {
        np3->Fn_000C9BB4(0);
        np3->Fn_000C9BB4(4);
        np3->Fn_000C9BB4(1);
        np3->Fn_000C9BB4(5);
        np3->Fn_000C9BB4(6);
        np3->Fn_000C9BB4(3);
        np3->Fn_000CEFF0(0.0f, 1.0f);
        MixMan_Ensure_00022E2B();
        g_movieMixMan_002EA6DC->StartProgram_000D2F39(0x5F, -1, 0);
        np3->Fn_000CB998(0);
        np3->Fn_000CB998(4);
        np3->Fn_000CB998(1);
        np3->Fn_000CB998(5);
        np3->Fn_000CB998(6);
        np3->Fn_000CB998(3);
        m_mutedGame = 1;
    }
    if (m_audio != NULL && m_audio->sound != -1) {
        if (!np3->Prepare_000CB7B3((u16)m_audio->sound, 1, Movie2_SoundEvent, this, 0, &m_soundHandle)) {
            RimTrace("Movie2::soundLoad():  Failed to prep sound!\n");
            return false;
        }
        np3->Fn_000CACF9(m_soundHandle, 1);
        m_soundState = 1;
    }
    return true;
}

// PON_TEST: conv=thiscall ret=bool use=snd
PON_FUNC(0x0003E2E8) bool Movie2::soundStart() {
    NP3_Ensure_00022E10();
    MovieSoundEngine* np3 = g_movieNP3_002EA6D8;
    np3->Fn_000CAD68(m_soundHandle, 1, 0);
    np3->Fn_000CEFF0(0.0f, 1.0f);
    m_soundState = 3;
    return true;
}

// PON_TEST: conv=thiscall ret=bool use=snd poke=0x4F000128:{5|-1|0} poke=0x4F000130:{1|0|2|1}
PON_FUNC(0x0003E325) bool Movie2::soundUnload() {
    NP3_Ensure_00022E10();
    MovieSoundEngine* np3 = g_movieNP3_002EA6D8;
    if (m_soundHandle != -1) {
        np3->Fn_000CB2B9(m_soundHandle, 1, 0, 0, 0);
        np3->Fn_000CABF9(m_soundHandle, 1);
        m_soundHandle = -1;
    }
    if (m_mutedGame == 1) {
        np3->Fn_000C9BD1(0, 0);
        np3->Fn_000C9BD1(4, 0);
        np3->Fn_000C9BD1(1, 0);
        np3->Fn_000C9BD1(5, 0);
        np3->Fn_000C9BD1(6, 0);
        np3->Fn_000C9BD1(3, 0);
        np3->Fn_000CBB4A(0, 0);
        np3->Fn_000CBB4A(4, 0);
        np3->Fn_000CBB4A(1, 0);
        np3->Fn_000CBB4A(5, 0);
        np3->Fn_000CBB4A(6, 0);
        np3->Fn_000CBB4A(3, 0);
        MixMan_Ensure_00022E2B();
        g_movieMixMan_002EA6DC->Fn_000D2FB5(0x5F, -1, 0);
        m_mutedGame = 0;
    }
    m_soundState = 0;
    return true;
}

// Frees the sound; a counted movie also leaves the player's count and asks
// the frame loop for state 3 (outside the front end). The name's destructor
// is the out-of-line ~SUString.
// PON_TEST: conv=thiscall ret=void use=gp use=player poke=0x4F000104:{1|0|2|0x100}
// PON_TEST: poke=0x40900120:{0x13|0x13|4} poke=0x40900124:{2|1|2} stub=0x0003E325:{1|0}
PON_FUNC(0x0003E419) Movie2::~Movie2() {
    soundUnload();
    if (m_counted) {
        g_moviePlayer->m_counted--;
        if (!MoviePlayer_IsFrontEnd())
            g_gameState_002EF238 = 3;
    }
}
