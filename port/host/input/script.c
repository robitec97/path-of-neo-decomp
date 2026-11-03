// script.c - scripted input for unattended test runs: PON_INPUT_SCRIPT=FILE.
//
// The script drives controller port 0 (merged with the keyboard and the first
// gamepad, input.c) from a host thread of its own. One command per line, '#'
// starts a comment:
//
//   wait SECONDS              sleep
//   until TEXT                wait until a log line contains TEXT (gives up after
//                             `timeout` seconds and quits with exit code 3)
//   timeout SECONDS           for the following `until`s (default 300)
//   ontimeout continue|quit   what a timed-out until/pressuntil/untilmem does: go on with the
//                             next line (logged), or quit with exit code 3 (the default)
//   press BUTTON [SECONDS]    hold a button, then release it (default 0.15 s)
//   pressuntil BUTTON[,BUTTON...] INTERVAL TEXT   press the buttons in turn, one every
//                             INTERVAL seconds, until a log line contains TEXT
//                             (or TEXT = "mem ADDR STEP... OP VALUE": until memory says so, as untilmem)
//   hold BUTTON [VALUE]       hold it until `release`; VALUE for the axes
//   release BUTTON | all
//   watch FRAMES              log the player's position every FRAMES frames (0: off)
//   watchmem LABEL ADDR STEP... TYPE   also log memory: STEP *N reads the u32 at the
//                             current address and adds N, +N adds N; TYPE fK (K floats)
//                             or xK (K words). E.g. the player's position:
//                             watchmem pos 0x002EEC54 *0x144 *0xCC f3
//   untilmem ADDR STEP... OP VALUE   wait until memory says so (`timeout`): OP == or !=
//                             compare the u32 there, f> or f< the float there,
//                             `in LO HI` the float there within [LO, HI]
//   shot PATH                 save the next presented frame as PNG
//   actors [RADIUS]           log the actors (GamePointers lists) near the player
//   log TEXT                  write TEXT to the log (marks a step)
//   poke ADDR STEP... TYPE VALUE   write guest memory at the next frame (guest lock held);
//                             STEP as in watchmem, TYPE u8 u16 u32 f32. E.g. the debug
//                             setting that unlocks every move: poke 0x002EF594 *0x1AC u32 1
//   unlockall                 Level Select: marks every chapter as played (at the next frame;
//                             after LOAD GAME, which replaces the save game). The environment
//                             variable PON_UNLOCK_ALL=1 does the same without a script, in the
//                             front end (StartScreen) whenever a chapter is still locked.
//   untilcontrol [BUTTON[,BUTTON...] INTERVAL [any]]   wait (`timeout`) until the player has had
//                             control for 1 s (in_control() below); while the letterbox bars of a
//                             cutscene are on (`any`: whenever there is no control), press the
//                             buttons in turn, one every INTERVAL seconds (A skips cutscene lines)
//   quit [CODE]               exit the game
//
// PON_SCRIPT_ONLY=1: the script is port 0's only input (keyboard and gamepads ignored).
//
// Buttons: A B X Y BLACK WHITE LT RT (analog, 255 when held), UP DOWN LEFT RIGHT
// START BACK LS RS (digital), LX LY RX RY (thumb axes, VALUE -32768..32767; the
// Xbox's Y axes point up; `press LX` pushes right/up, LX- LY- RX- RY- the other way).
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "platform.h"

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;
static u16 g_buttons;
static u8 g_analog[8];
static s16 g_axes[4];
static bool g_active;

static char g_until[512];   // pending `until` text ("" = none)
static bool g_until_hit;
static u32 g_watch;
static u64 g_frames;
static char g_shot[1024];

// `watchmem` expressions: a start address, then steps: *N reads the u32 at the
// current address and adds N; +N adds N. The type: fK (K floats), xK (K words).
#define MAX_WATCHES 16
static struct {
    char label[32];
    u32 start;
    int nsteps;
    char op[8];
    u32 arg[8];
    char type;
    int count;
} g_watches[MAX_WATCHES];
static int g_nwatches;

typedef struct {
    u32 start;
    int nsteps;
    char op[8];
    u32 arg[8];
} MemExpr;

// Parses "START STEP..." tokens from strtok_r; stops at the first token that is
// not a step (returned, or NULL at the end of the line).
static char* parse_expr(MemExpr* e, const char* start, char** save) {
    memset(e, 0, sizeof *e);
    e->start = (u32)strtoul(start, NULL, 0);
    char* t;
    while ((t = strtok_r(NULL, " \t\r\n", save)) && (t[0] == '*' || t[0] == '+') && e->nsteps < 8) {
        e->op[e->nsteps] = t[0];
        e->arg[e->nsteps++] = (u32)strtoul(t + 1, NULL, 0);
    }
    return t;
}

// The address the expression names, or 0 when a pointer on the way is null or bad.
static u32 eval_expr(const MemExpr* e) {
    u32 a = e->start;
    for (int i = 0; i < e->nsteps; i++) {
        if (a < 0x10000 || a > 0xFFFFFFFCu) return 0;
        a = (e->op[i] == '*' ? rd32(a) : a) + e->arg[i];
    }
    return a < 0x10000 || a > 0xFFFFFFFCu ? 0 : a;
}

// A memory condition: "ADDR STEP... OP VALUE", OP == or != (the u32 there), f> or
// f< (the float there).
typedef struct {
    MemExpr e;
    char op;   // '=', '!', '>', '<', 'i' (in LO HI)
    u32 want;
    f32 fwant, fhigh;
} MemCond;

static bool parse_cond(const char* text, MemCond* c) {
    char copy[256], *msave = NULL;
    snprintf(copy, sizeof copy, "%s", text);
    char* first = strtok_r(copy, " \t\r\n", &msave);
    char* opr = first ? parse_expr(&c->e, first, &msave) : NULL;
    char* val = strtok_r(NULL, " \t\r\n", &msave);
    if (!opr || !val) return false;
    if (!strcmp(opr, "==")) c->op = '=';
    else if (!strcmp(opr, "!=")) c->op = '!';
    else if (!strcmp(opr, "f>")) c->op = '>';
    else if (!strcmp(opr, "f<")) c->op = '<';
    else if (!strcmp(opr, "in")) c->op = 'i';
    else return false;
    c->want = (u32)strtoul(val, NULL, 0);
    c->fwant = strtof(val, NULL);
    if (c->op == 'i') {
        char* hi = strtok_r(NULL, " \t\r\n", &msave);
        if (!hi) return false;
        c->fhigh = strtof(hi, NULL);
    }
    return true;
}

static bool cond_met(const MemCond* c) {
    u32 a = eval_expr(&c->e);
    if (!a) return false;
    switch (c->op) {
    case '=': return rd32(a) == c->want;
    case '!': return rd32(a) != c->want;
    case '>': return rdf32(a) > c->fwant;
    case 'i': return rdf32(a) >= c->fwant && rdf32(a) <= c->fhigh;
    default: return rdf32(a) < c->fwant;
    }
}

static void log_watches(void) {
    for (int w = 0; w < g_nwatches; w++) {
        u32 a = g_watches[w].start;
        bool ok = true;
        for (int i = 0; i < g_watches[w].nsteps && ok; i++) {
            if (g_watches[w].op[i] == '*') {
                if (a < 0x10000 || a > 0xFFFFFFFCu) ok = false;
                else a = rd32(a) + g_watches[w].arg[i];
            } else {
                a += g_watches[w].arg[i];
            }
            if (a < 0x10000) ok = false;
        }
        char buf[512];
        int n = snprintf(buf, sizeof buf, "%s", g_watches[w].label);
        if (!ok) {
            snprintf(buf + n, sizeof buf - n, " -");
        } else {
            n += snprintf(buf + n, sizeof buf - n, " @%08X", a);
            for (int i = 0; i < g_watches[w].count && n < (int)sizeof buf - 24; i++)
                n += g_watches[w].type == 'f' ? snprintf(buf + n, sizeof buf - n, " %.4f", rdf32(a + 4 * i))
                                              : snprintf(buf + n, sizeof buf - n, " %08X", rd32(a + 4 * i));
        }
        pon_log("watch", "frame %llu: %s", (unsigned long long)g_frames, buf);
    }
}

static const struct {
    const char* name;
    int kind;   // 0 digital (mask), 1 analog (index), 2 axis (index)
    u32 v;
} k_buttons[] = {
    {"A", 1, 0},       {"B", 1, 1},     {"X", 1, 2},       {"Y", 1, 3},     {"BLACK", 1, 4},
    {"WHITE", 1, 5},   {"LT", 1, 6},    {"RT", 1, 7},      {"UP", 0, 0x01}, {"DOWN", 0, 0x02},
    {"LEFT", 0, 0x04}, {"RIGHT", 0, 0x08}, {"START", 0, 0x10}, {"BACK", 0, 0x20}, {"LS", 0, 0x40},
    {"RS", 0, 0x80},   {"LX", 2, 0},    {"LY", 2, 1},      {"RX", 2, 2},    {"RY", 2, 3},
    {"LX-", 3, 0},     {"LY-", 3, 1},   {"RX-", 3, 2},     {"RY-", 3, 3},
};

static int find_button(const char* name) {
    for (size_t i = 0; i < sizeof k_buttons / sizeof k_buttons[0]; i++)
        if (!strcasecmp(name, k_buttons[i].name)) return (int)i;
    return -1;
}

static void set_button(int i, bool on, long value) {
    pthread_mutex_lock(&g_lock);
    switch (k_buttons[i].kind) {
    case 0:
        if (on) g_buttons |= (u16)k_buttons[i].v;
        else g_buttons &= (u16)~k_buttons[i].v;
        break;
    case 1:
        g_analog[k_buttons[i].v] = on ? 255 : 0;
        break;
    case 3:   // LX- etc.: the axis pushed fully the other way
        g_axes[k_buttons[i].v] = on ? -32768 : 0;
        break;
    default:
        if (value < -32768) value = -32768;
        if (value > 32767) value = 32767;
        g_axes[k_buttons[i].v] = on ? (s16)value : 0;
        break;
    }
    pthread_mutex_unlock(&g_lock);
}

static void sleep_s(double s) {
    if (s <= 0) return;
    struct timespec ts = {(time_t)s, (long)((s - (time_t)s) * 1e9)};
    while (nanosleep(&ts, &ts)) {}
}

// PON_SCRIPT_ONLY=1: port 0 is the script alone (the keyboard and gamepads are ignored), so
// keys typed into another window that the game's window took the focus from cannot disturb
// an unattended run.
static bool g_exclusive;

// Called by input.c for port 0: adds the script's state.
void pon_script_merge(u16* buttons, u8 analog[8], s16 axes[4]) {
    if (!g_active) return;
    pthread_mutex_lock(&g_lock);
    if (g_exclusive) {
        *buttons = 0;
        memset(analog, 0, 8);
        memset(axes, 0, 4 * sizeof axes[0]);
    }
    *buttons |= g_buttons;
    for (int i = 0; i < 8; i++)
        if (g_analog[i] > analog[i]) analog[i] = g_analog[i];
    for (int i = 0; i < 4; i++)
        if (g_axes[i]) axes[i] = g_axes[i];
    pthread_mutex_unlock(&g_lock);
}

// Called by core.c for every log line (outside the log lock).
void pon_script_on_log(const char* line) {
    if (!g_active) return;
    pthread_mutex_lock(&g_lock);
    if (g_until[0] && strstr(line, g_until)) {
        g_until_hit = true;
        pthread_cond_broadcast(&g_cond);
    }
    pthread_mutex_unlock(&g_lock);
}

// The PNG path the next presented frame should be saved to, or NULL (d3d_device.c).
const char* pon_script_take_shot(void) {
    static char path[1024];
    if (!g_active) return NULL;
    pthread_mutex_lock(&g_lock);
    const char* r = NULL;
    if (g_shot[0]) {
        memcpy(path, g_shot, sizeof path);
        g_shot[0] = 0;
        r = path;
    }
    pthread_mutex_unlock(&g_lock);
    return r;
}

// The player actor's position (GamePointers +0x144 -> SX2Actor +0xCC) and its world
// matrix translation (+0x70).
static void log_player(void) {
    u32 gp = rd32(0x002EEC54);
    u32 actor = gp ? rd32(gp + 0x144) : 0;
    if (!actor) {
        pon_log("watch", "frame %llu: no player", (unsigned long long)g_frames);
        return;
    }
    // The nearest other actor of GamePointers' lists (horizontal distance).
    f32 px = rdf32(actor + 0xCC), pz = rdf32(actor + 0xD4), best = 1e30f;
    u32 nearest = 0;
    int n = 0;
    for (u32 list = 0x14C; list <= 0x150; list += 4)
        for (u32 a = rd32(gp + list); a >= 0x10000 && n < 2000; a = rd32(a + 0x80), n++) {
            if (a == actor || !rd32(a + 0x178)) continue;   // the player; actors without AI
            f32 dx = rdf32(a + 0xCC) - px, dz = rdf32(a + 0xD4) - pz;
            f32 d = __builtin_sqrtf(dx * dx + dz * dz);
            if (d < best) best = d, nearest = a;
        }
    pon_log("watch", "frame %llu: player 0x%08X pos %.3f %.3f %.3f world %.3f %.3f %.3f buttons %08X nearest %08X %.1f",
            (unsigned long long)g_frames, actor, rdf32(actor + 0xCC), rdf32(actor + 0xD0), rdf32(actor + 0xD4),
            rdf32(actor + 0x70), rdf32(actor + 0x74), rdf32(actor + 0x78), rd32(actor + 0xA0), nearest,
            nearest ? best : -1.0f);
}

// The actors of GamePointers' two lists (+0x14C, +0x150; linked through actor +0x80)
// within `radius` of the player: address, id (+0x14C), flags (+0x88), position
// (+0xCC), distance. Runs at the next frame (guest lock held).
static volatile int g_actors_pending;
static float g_actors_radius;

static void log_actors(void) {
    u32 gp = rd32(0x002EEC54);
    if (!gp) return;
    u32 player = rd32(gp + 0x144);
    f32 px = player ? rdf32(player + 0xCC) : 0, py = player ? rdf32(player + 0xD0) : 0,
        pz = player ? rdf32(player + 0xD4) : 0;
    int n = 0, shown = 0;
    for (u32 list = 0x14C; list <= 0x150; list += 4)
        for (u32 a = rd32(gp + list); a >= 0x10000 && n < 2000; a = rd32(a + 0x80), n++) {
            f32 x = rdf32(a + 0xCC), y = rdf32(a + 0xD0), z = rdf32(a + 0xD4);
            f32 dx = x - px, dy = y - py, dz = z - pz;
            f32 d = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
            if (d > g_actors_radius) continue;
            shown++;
            pon_log("actors", "%s 0x%08X id %d flags %08X ai %08X pos %.1f %.1f %.1f dist %.1f%s", list == 0x14C ? "A" : "B",
                    a, (s32)rd32(a + 0x14C), rd32(a + 0x88), rd32(a + 0x178), x, y, z, d, a == player ? " PLAYER" : "");
        }
    pon_log("actors", "%d actors, %d within %.0f", n, shown, g_actors_radius);
}

// ---- Level Select -----------------------------------------------------------------------
// The save game (SaveGame, 0x002EFB60, src/Matrix/Shared/General/SX2Game.h) holds one record per
// chapter: levels[51] at +0x98C, 0x8C bytes each (SaveGameLevelSpecific: s16 pending level,
// pending load point, level, load point, then the player's state). A record whose level (+4)
// is 0 is a chapter not played yet (LouieHook_IsChapterPlayed 0x0013D7EC); choosing a chapter
// (LouieHook_LoadChapter 0x0013D917) restores its record and loads its level / load point.
// The game's chapter table (g_loadSaveLevels 0x00282A50, LoadSaveManager.cpp: 50 x {s16 text
// id, level, load point, pad; s32 chapter}) names each chapter's level and load point.
// unlock_all() fills every unplayed record as SaveGame_Init (0x00042878) fills the first one:
// no pending level (-1, -1), the chapter's level and load point, the rest 0 (no weapons or
// health carried over: the level starts with its defaults). Returns the records filled.
#define SAVEGAME_LEVELS (0x002EFB60u + 0x98Cu)
#define SAVEGAME_RECORD 0x8Cu
#define CHAPTER_TABLE 0x00282A50u
#define CHAPTER_COUNT 50

static int unlock_all(void) {
    int filled = 0;
    for (int i = 0; i < CHAPTER_COUNT; i++) {
        u32 t = CHAPTER_TABLE + 12u * (u32)i;
        u16 level = rd16(t + 2), loadpoint = rd16(t + 4);
        s32 chapter = (s32)rd32(t + 8);
        if (chapter < 0 || chapter >= 51 || level == 0) continue;
        u32 r = SAVEGAME_LEVELS + SAVEGAME_RECORD * (u32)chapter;
        if (rd16(r + 4) != 0) continue;   // played (or filled by an earlier table row: chapter 34 twice)
        memset(gptr(r), 0, SAVEGAME_RECORD);
        wr16(r + 0, 0xFFFF);
        wr16(r + 2, 0xFFFF);
        wr16(r + 4, level);
        wr16(r + 6, loadpoint);
        filled++;
    }
    return filled;
}

// PON_UNLOCK_ALL=1: in the front end (GamePointers level 19, load point 2: StartScreen), fill
// the unplayed chapters whenever there are any (LOAD GAME and NEW GAME replace the save game).
static bool g_unlock_env;
static void unlock_env_frame(void) {
    u32 gp = rd32(0x002EEC54);
    if (!gp || rd32(gp + 0x120) != 19 || rd32(gp + 0x124) != 2) return;
    int n = unlock_all();
    if (n) pon_log("script", "PON_UNLOCK_ALL: %d chapters unlocked", n);
}

// Whether the player has control (read from the script thread; racy reads of words are fine):
// a player actor (GamePointers +0x144) controlled by a pad (actor +0x8A bit 2), none of the
// GamePointers flags a movie, a cutscene (NIM: 0x10, its camera 0x100/0x200) or loading /
// pausing (0x2000) set (seen in B2_Rat_Maze: 0x8009 during the level's movie, 0x8330 during
// its cutscene, 0x8000 in play), no letterbox bars (viewport +0x4C4 2.35:1, +0x4C8 16:9), and
// the frame not paused (0x002EED30 bit 0: SX2Game_PauseFrame, e.g. under a tutorial prompt
// "Press A to continue" or the pause menu).
#define CONTROL_GP_MASK 0x2339u
static bool in_control(u32* gp_flags) {
    u32 gp = rd32(0x002EEC54), vp = rd32(0x002EEC5C);
    if (!gp || !vp) return false;
    u32 player = rd32(gp + 0x144);
    *gp_flags = rd32(gp);
    return player >= 0x10000 && (rd8(player + 0x8A) & 2) && !(*gp_flags & CONTROL_GP_MASK) && !rd32(vp + 0x4C4) &&
           !rd32(vp + 0x4C8) && !(rd32(0x002EED30) & 1);
}

// `poke`s waiting for the next frame.
#define MAX_POKES 16
static struct {
    MemExpr e;
    char type;   // 'b' u8, 'h' u16, 'w' u32, 'f' f32
    u32 value;
    f32 fvalue;
} g_pokes[MAX_POKES];
static volatile int g_npokes;
static volatile unsigned g_poke_queued, g_poke_applied;   // sequence numbers
static volatile int g_unlock_pending;

static void apply_pending(void) {
    // Copied out first: pon_log runs pon_script_on_log, which takes g_lock.
    pthread_mutex_lock(&g_lock);
    int n = g_npokes;
    __typeof__(g_pokes[0]) pokes[MAX_POKES];
    memcpy(pokes, g_pokes, sizeof(pokes[0]) * (size_t)n);
    g_npokes = 0;
    unsigned seq = g_poke_queued;
    pthread_mutex_unlock(&g_lock);
    for (int i = 0; i < n; i++) {
        u32 a = eval_expr(&pokes[i].e);
        if (!a) {
            pon_log("script", "poke: null pointer on the way (start 0x%08X); nothing written", pokes[i].e.start);
            continue;
        }
        switch (pokes[i].type) {
        case 'b': wr8(a, (u8)pokes[i].value); break;
        case 'h': wr16(a, (u16)pokes[i].value); break;
        case 'f': wrf32(a, pokes[i].fvalue); break;
        default: wr32(a, pokes[i].value); break;
        }
        pon_log("script", "poke 0x%08X = 0x%X", a, pokes[i].value);
    }
    g_poke_applied = seq;   // the script thread waits for this
    if (g_unlock_pending) {
        g_unlock_pending = 0;
        pon_log("script", "unlockall: %d chapters unlocked", unlock_all());
    }
}

// Called by d3d_device.c after each presented frame (guest lock held).
void pon_script_on_frame(void) {
    if (g_unlock_env) unlock_env_frame();
    if (!g_active) return;
    if (g_npokes || g_unlock_pending) apply_pending();
    g_frames++;
    if (g_actors_pending) {
        g_actors_pending = 0;
        log_actors();
    }
    if (g_watch && g_frames % g_watch == 0) {
        log_player();
        log_watches();
    }
}

// `ontimeout continue`: an `until`, `pressuntil` or `untilmem` that times out logs it and the
// script goes on (`ontimeout quit`, the default: the game exits with code 3).
static bool g_timeout_continue;

static void run_line(char* line, int lineno) {
    char* hash = strchr(line, '#');
    if (hash) *hash = 0;
    char* save = NULL;
    char* cmd = strtok_r(line, " \t\r\n", &save);
    if (!cmd) return;
    char* arg = strtok_r(NULL, " \t\r\n", &save);
    char* arg2 = strtok_r(NULL, " \t\r\n", &save);
    static double timeout = 300;
    if (!strcmp(cmd, "wait")) {
        sleep_s(arg ? atof(arg) : 1);
    } else if (!strcmp(cmd, "timeout")) {
        timeout = arg ? atof(arg) : 300;
    } else if (!strcmp(cmd, "until")) {
        // The rest of the line is the text (strtok split it; join it back).
        char text[512] = "";
        if (arg) {
            snprintf(text, sizeof text, "%s", arg);
            for (char* p = arg2; p; p = strtok_r(NULL, " \t\r\n", &save)) {
                strncat(text, " ", sizeof text - strlen(text) - 1);
                strncat(text, p, sizeof text - strlen(text) - 1);
            }
        }
        pthread_mutex_lock(&g_lock);
        snprintf(g_until, sizeof g_until, "%s", text);
        g_until_hit = false;
        struct timespec dl;
        clock_gettime(CLOCK_REALTIME, &dl);
        dl.tv_sec += (time_t)timeout;
        int rc = 0;
        while (!g_until_hit && rc == 0) rc = pthread_cond_timedwait(&g_cond, &g_lock, &dl);
        bool hit = g_until_hit;
        g_until[0] = 0;
        pthread_mutex_unlock(&g_lock);
        if (!hit) {
            pon_log("script", "line %d: no log line with \"%s\" within %.0f s; %s", lineno, text, timeout,
                    g_timeout_continue ? "continuing" : "quitting");
            if (g_timeout_continue) return;
            exit(3);
        }
        pon_log("script", "line %d: seen \"%s\"", lineno, text);
    } else if (!strcmp(cmd, "ontimeout")) {
        g_timeout_continue = arg && !strcmp(arg, "continue");
    } else if (!strcmp(cmd, "pressuntil")) {
        // pressuntil BUTTON INTERVAL TEXT: press BUTTON every INTERVAL seconds until a log
        // line contains TEXT.
        char* text_start = strtok_r(NULL, "\r\n", &save);
        int list[8], nlist = 0;   // BUTTON may be a comma list: pressed in turn
        for (char *bsave = NULL, *bn = arg ? strtok_r(arg, ",", &bsave) : NULL; bn && nlist < 8;
             bn = strtok_r(NULL, ",", &bsave))
            if ((list[nlist] = find_button(bn)) >= 0) nlist++;
        int b = nlist ? list[0] : -1;
        double every = arg2 ? atof(arg2) : 1;
        if (b < 0 || !text_start) {
            pon_log("script", "line %d: pressuntil BUTTON INTERVAL TEXT", lineno);
            return;
        }
        while (*text_start == ' ' || *text_start == '\t') text_start++;
        // "mem EXPR ==|!= VALUE" instead of a log text: a memory condition.
        MemCond mc;
        bool use_mem = false;
        if (!strncmp(text_start, "mem ", 4)) {
            if (!parse_cond(text_start + 4, &mc)) {
                pon_log("script", "line %d: pressuntil ... mem ADDR STEP... ==|!=|f>|f< VALUE", lineno);
                return;
            }
            use_mem = true;
        }
        pthread_mutex_lock(&g_lock);
        snprintf(g_until, sizeof g_until, "%s", text_start);
        g_until_hit = false;
        pthread_mutex_unlock(&g_lock);
        u64 t0 = pon_ticks_us();
        bool hit = false;
        for (int turn = 0; !hit && (pon_ticks_us() - t0) / 1e6 < timeout; turn++) {
            b = list[turn % nlist];
            set_button(b, true, 32767);
            sleep_s(0.15);
            set_button(b, false, 0);
            pthread_mutex_lock(&g_lock);
            struct timespec dl;
            clock_gettime(CLOCK_REALTIME, &dl);
            double w = every > 0.15 ? every - 0.15 : 0.01;
            dl.tv_sec += (time_t)w;
            dl.tv_nsec += (long)((w - (time_t)w) * 1e9);
            if (dl.tv_nsec >= 1000000000L) dl.tv_sec++, dl.tv_nsec -= 1000000000L;
            int rc = 0;
            if (use_mem) {
                pthread_mutex_unlock(&g_lock);
                for (double waited = 0; waited < w && !hit; waited += 0.05) {
                    hit = cond_met(&mc);
                    if (!hit) sleep_s(0.05);
                }
                continue;
            }
            while (!g_until_hit && rc == 0) rc = pthread_cond_timedwait(&g_cond, &g_lock, &dl);
            hit = g_until_hit;
            pthread_mutex_unlock(&g_lock);
        }
        pthread_mutex_lock(&g_lock);
        g_until[0] = 0;
        pthread_mutex_unlock(&g_lock);
        if (!hit) {
            pon_log("script", "line %d: no log line with \"%s\" within %.0f s; %s", lineno, text_start, timeout,
                    g_timeout_continue ? "continuing" : "quitting");
            if (g_timeout_continue) return;
            exit(3);
        }
        pon_log("script", "line %d: seen \"%s\"", lineno, text_start);
    } else if (!strcmp(cmd, "press") || !strcmp(cmd, "hold") || !strcmp(cmd, "release")) {
        if (!arg) return;
        if (!strcmp(cmd, "release") && !strcasecmp(arg, "all")) {
            pthread_mutex_lock(&g_lock);
            g_buttons = 0;
            memset(g_analog, 0, sizeof g_analog);
            memset(g_axes, 0, sizeof g_axes);
            pthread_mutex_unlock(&g_lock);
            return;
        }
        int b = find_button(arg);
        if (b < 0) {
            pon_log("script", "line %d: unknown button %s", lineno, arg);
            return;
        }
        if (!strcmp(cmd, "release")) {
            set_button(b, false, 0);
        } else if (!strcmp(cmd, "hold")) {
            set_button(b, true, arg2 ? strtol(arg2, NULL, 0) : 32767);
        } else {
            set_button(b, true, 32767);
            sleep_s(arg2 ? atof(arg2) : 0.15);
            set_button(b, false, 0);
        }
    } else if (!strcmp(cmd, "watch")) {
        g_watch = arg ? (u32)atoi(arg) : 30;
    } else if (!strcmp(cmd, "watchmem")) {
        // watchmem LABEL START [*N | +N]... fK|xK
        if (!arg || !arg2 || g_nwatches >= MAX_WATCHES) return;
        int w = g_nwatches;
        memset(&g_watches[w], 0, sizeof g_watches[w]);
        snprintf(g_watches[w].label, sizeof g_watches[w].label, "%s", arg);
        g_watches[w].start = (u32)strtoul(arg2, NULL, 0);
        g_watches[w].type = 'x';
        g_watches[w].count = 1;
        for (char* t = strtok_r(NULL, " \t\r\n", &save); t; t = strtok_r(NULL, " \t\r\n", &save)) {
            if ((t[0] == '*' || t[0] == '+') && g_watches[w].nsteps < 8) {
                g_watches[w].op[g_watches[w].nsteps] = t[0];
                g_watches[w].arg[g_watches[w].nsteps++] = (u32)strtoul(t + 1, NULL, 0);
            } else if (t[0] == 'f' || t[0] == 'x') {
                g_watches[w].type = t[0];
                g_watches[w].count = atoi(t + 1) > 0 ? atoi(t + 1) : 1;
            }
        }
        g_nwatches++;
    } else if (!strcmp(cmd, "untilmem")) {
        // untilmem ADDR STEP... ==|!= VALUE: polls every 50 ms (the u32 at the address)
        if (!arg) return;
        char text[256];
        char* rest = strtok_r(NULL, "\r\n", &save);
        snprintf(text, sizeof text, "%s %s %s", arg, arg2 ? arg2 : "", rest ? rest : "");
        MemCond c;
        if (!parse_cond(text, &c)) {
            pon_log("script", "line %d: untilmem ADDR STEP... ==|!=|f>|f< VALUE", lineno);
            return;
        }
        u64 t0 = pon_ticks_us();
        for (;;) {
            if (cond_met(&c)) break;
            if ((pon_ticks_us() - t0) / 1e6 >= timeout) {
                pon_log("script", "line %d: untilmem not met within %.0f s; %s", lineno, timeout,
                        g_timeout_continue ? "continuing" : "quitting");
                if (g_timeout_continue) return;
                exit(3);
            }
            sleep_s(0.05);
        }
        pon_log("script", "line %d: memory condition met", lineno);
    } else if (!strcmp(cmd, "untilcontrol")) {
        // untilcontrol [BUTTON[,BUTTON...] INTERVAL [any]]: the buttons in turn while the bars
        // are on (or, with `any`, whenever the player has no control)
        int list[8], nlist = 0, turn = 0;
        for (char *bsave = NULL, *bn = arg ? strtok_r(arg, ",", &bsave) : NULL; bn && nlist < 8;
             bn = strtok_r(NULL, ",", &bsave))
            if ((list[nlist] = find_button(bn)) >= 0) nlist++;
        char* mode = strtok_r(NULL, " \t\r\n", &save);
        bool any = mode && !strcmp(mode, "any");
        double every = arg2 ? atof(arg2) : 2, since_press = 0, held = 0;
        u64 t0 = pon_ticks_us();
        u32 flags = 0;
        for (;;) {
            if (in_control(&flags)) {
                if ((held += 0.05) >= 1.0) break;
            } else {
                held = 0;
                u32 vp = rd32(0x002EEC5C);
                bool bars = vp && (rd32(vp + 0x4C4) || rd32(vp + 0x4C8));
                if (nlist && (bars || any) && (since_press += 0.05) >= every) {
                    since_press = 0;
                    int b = list[turn++ % nlist];
                    set_button(b, true, 32767);
                    sleep_s(0.15);
                    set_button(b, false, 0);
                }
            }
            if ((pon_ticks_us() - t0) / 1e6 >= timeout) {
                pon_log("script", "line %d: no player control within %.0f s (GamePointers flags %08X); %s", lineno,
                        timeout, flags, g_timeout_continue ? "continuing" : "quitting");
                if (g_timeout_continue) return;
                exit(3);
            }
            sleep_s(0.05);
        }
        pon_log("script", "line %d: player control after %.1f s (GamePointers flags %08X)", lineno,
                (pon_ticks_us() - t0) / 1e6, flags);
    } else if (!strcmp(cmd, "actors")) {
        g_actors_radius = arg ? strtof(arg, NULL) : 1e9f;
        g_actors_pending = 1;
        for (int i = 0; i < 40 && g_actors_pending; i++) sleep_s(0.05);
    } else if (!strcmp(cmd, "shot")) {
        if (!arg) return;
        pthread_mutex_lock(&g_lock);
        snprintf(g_shot, sizeof g_shot, "%s", arg);
        pthread_mutex_unlock(&g_lock);
    } else if (!strcmp(cmd, "log")) {
        char text[512] = "";
        if (arg) {
            snprintf(text, sizeof text, "%s", arg);
            for (char* p = arg2; p; p = strtok_r(NULL, " \t\r\n", &save)) {
                strncat(text, " ", sizeof text - strlen(text) - 1);
                strncat(text, p, sizeof text - strlen(text) - 1);
            }
        }
        pon_log("script", "%s", text);
    } else if (!strcmp(cmd, "poke")) {
        // poke ADDR STEP... TYPE VALUE
        if (!arg) return;
        char text[256];
        char* rest = strtok_r(NULL, "\r\n", &save);
        snprintf(text, sizeof text, "%s %s %s", arg, arg2 ? arg2 : "", rest ? rest : "");
        char *psave = NULL, *first = strtok_r(text, " \t\r\n", &psave);
        MemExpr e;
        char* type = first ? parse_expr(&e, first, &psave) : NULL;
        char* val = strtok_r(NULL, " \t\r\n", &psave);
        char t = !type ? 0 : !strcmp(type, "u8") ? 'b' : !strcmp(type, "u16") ? 'h' : !strcmp(type, "u32") ? 'w'
                                                       : !strcmp(type, "f32") ? 'f' : 0;
        if (!t || !val) {
            pon_log("script", "line %d: poke ADDR STEP... u8|u16|u32|f32 VALUE", lineno);
            return;
        }
        pthread_mutex_lock(&g_lock);
        if (g_npokes < MAX_POKES) {
            g_pokes[g_npokes].e = e;
            g_pokes[g_npokes].type = t;
            g_pokes[g_npokes].value = (u32)strtoul(val, NULL, 0);
            g_pokes[g_npokes].fvalue = strtof(val, NULL);
            g_npokes++;
        }
        unsigned seq = ++g_poke_queued;
        pthread_mutex_unlock(&g_lock);
        for (int i = 0; i < 40 && (int)(g_poke_applied - seq) < 0; i++) sleep_s(0.05);   // written at the next frame
    } else if (!strcmp(cmd, "unlockall")) {
        g_unlock_pending = 1;
        for (int i = 0; i < 40 && g_unlock_pending; i++) sleep_s(0.05);
    } else if (!strcmp(cmd, "quit")) {
        if (g_shot[0]) {   // a pending `shot` first (taken at the next frame, then written)
            for (int i = 0; i < 40 && g_shot[0]; i++) sleep_s(0.05);
            sleep_s(0.5);
        }
        pon_log("script", "quit");
        exit(arg ? atoi(arg) : 0);
    } else {
        pon_log("script", "line %d: unknown command %s", lineno, cmd);
    }
}

static void* script_thread(void* arg) {
    FILE* f = (FILE*)arg;
    char line[1024];
    int n = 0;
    while (fgets(line, sizeof line, f)) run_line(line, ++n);
    fclose(f);
    pon_log("script", "end of script (%d lines)", n);
    return NULL;
}

void pon_script_start(void) {
    const char* unlock = getenv("PON_UNLOCK_ALL");
    g_unlock_env = unlock && *unlock && strcmp(unlock, "0") != 0;
    if (g_unlock_env) pon_log("script", "PON_UNLOCK_ALL: every chapter of Level Select is unlocked in the front end");
    const char* path = getenv("PON_INPUT_SCRIPT");
    if (!path || !*path) return;
    FILE* f = fopen(path, "r");
    if (!f) {
        pon_log("script", "cannot open %s", path);
        return;
    }
    g_active = true;
    const char* only = getenv("PON_SCRIPT_ONLY");
    g_exclusive = only && *only && strcmp(only, "0") != 0;
    pon_log("script", "running %s%s", path, g_exclusive ? " (script input only)" : "");
    pthread_t t;
    pthread_create(&t, NULL, script_thread, f);
    pthread_detach(t);
}
