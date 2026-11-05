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
//   rimscan                   log the REQUESTLOADLEVEL commands (RIM GLOBAL 0x1E) of the level's
//                             loaded RIM scripts ("rim" lines: script, frame, target, running or not)
//   finish [N | LEVEL/LP] [now]   end the level the game's way (at the next frame): the script holding
//                             a REQUESTLOADLEVEL (the N-th of rimscan, the first to LEVEL/LP, default
//                             the first to another level that is not the front end 19/2) jumps to
//                             that command's frame and runs (`now`: the command alone, through its
//                             handler; also after 15 s without the request: a WAIT or IF earlier in
//                             the record held it). Level / load point changes and load requests are logged
//                             ("level" lines) whenever a script runs. Quits (code 3) when nothing
//                             matches, unless `ontimeout continue`.
//   loadlevel LEVEL/LP [via19]   ScheduleLoadLevel(LEVEL, LP) at the next frame, as REQUESTLOADLEVEL
//                             calls it (via19: through the chapter end 19/1, the target kept for it)
//   nextlevel [BUTTON[,BUTTON...] INTERVAL]   wait (`timeout`) until the game is in another level
//                             than the one `finish` ended (without `finish`: in a level other than
//                             the front end, e.g. after Continue Game), past the chapter end 19/1 (the upgrade
//                             screen: shot chapter_end.png; by default the upgrade points are spent
//                             on the first items that can be bought, then START leaves; with
//                             buttons: those in turn every INTERVAL s)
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
#if defined(__APPLE__) || defined(__linux__)
#include <execinfo.h>
#endif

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
#if defined(__APPLE__) || defined(__linux__)
    // Debugging (lv-late): a log line containing "PON-BT" (e.g. a guest OutputDebugStringA) gets the
    // game functions of the native stack that logged it ("bt" lines); so does the heap's "not a heap block".
    if (strstr(line, "PON-BT") || strstr(line, "not a heap block")) {
        void* frames[48];
        int n = backtrace(frames, 48);
        char** syms = backtrace_symbols(frames, n);
        for (int i = 1; i < n && syms; i++)
            if (strstr(syms[i], "w2c_game_")) pon_log("bt", "%s", syms[i]);
        free(syms);
    }
#endif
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
    if (g_actors_radius < 0) {
        // `actors -1` (lv-late, debugging): the resource manager's actor entries (g_resourceManager
        // 0x0030FDE8 +0xA8, SULinkNode<SX3ActorEntry>: next +0, the entry from +8: hash, kind, heap,
        // flags, ResActor* +8 whose +0x4C object ~SX3ActorEntry destroys through its vtable)
        u32 rm = rd32(0x0030FDE8);
        int n = 0, bad = 0;
        for (u32 node = rm ? rd32(rm + 0xA8) : 0; node >= 0x10000 && n < 1000; node = rd32(node), n++) {
            u32 actor = rd32(node + 0x10), obj = actor >= 0x10000 ? rd32(actor + 0x4C) : 0;
            u32 vt = obj >= 0x10000 ? rd32(obj) : 0;
            bool ok = actor >= 0x10000 && obj >= 0x10000 && vt >= 0x10000;
            bad += !ok;
            pon_log("actors", "res %3d node %08X hash %08X kind %u heap %u flags %04X actor %08X obj %08X vt %08X%s", n,
                    node, rd32(node + 8), rd8(node + 0xC), rd8(node + 0xD), rd16(node + 0xE), actor, obj, vt,
                    ok ? "" : "  <-- no object");
        }
        pon_log("actors", "res: %d actor entries, %d without an object", n, bad);
        return;
    }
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

// ---- Level transitions (`rimscan`, `finish`) ----------------------------------------------
// A level hands over to the next one through its RIM scripts: RIM GLOBAL command 0x1E
// REQUESTLOADLEVEL (RimGlb_RequestLoadLevel 0x001242B7, params level, load point, -, -, via19)
// calls ScheduleLoadLevel (0x001383B3), which sets the request 0x002EED4C / 0x002EED50; with
// via19 the target is kept in 0x002EFB54 / 0x002EFB58 and level 19 load point 1 (the chapter
// end: save prompt) loads it with command 0xAB (RimGlb_LoadStoredLevel 0x0012637A).
// The level's scripts (docs/findings/gameRimExeRim.md, rimRunTime.md): GamePointers +0x13C
// (level) +0x4C zones, +0x9C zone records (0xF0 bytes: +0x5C script count, +0x98 scripts of
// 0x7C bytes: name, +0x44 CRim, +0x68 handle); the global scripts at 0x0030F7B8 (count) /
// 0x0030F7BC; CRim +0x04 flags, +0x0C frame, +0x0E previous frame, +0x10 frame record,
// +0x16 record count, +0x1C records (8 bytes: frame, command count, commands), +0x20 the record
// executed last; commands 16 bytes (class type, id, flags, parameter count, parameters (8 bytes
// each: type, value), track). The runner (GamePointers +0x410): +0x04 active list (nodes next,
// prev, CRim), +0x28 executors by type (+0x04 handler count, +0x08 handlers).
#define RIM_MAX_REQ 32
typedef struct {
    u32 header, rim, cmd;   // script header, its CRim, the command
    u32 rec, ncmd;          // the frame record holding it (index), its command index
    u16 frame;
    s32 level, loadpoint, via19;
    int zone;               // -1: a global script, -2: the level's own
    bool active;
} RimReq;

static bool rim_active(u32 runner, u32 rim) {
    int n = 0;
    for (u32 node = rd32(runner + 4); node >= 0x10000 && n < 4096; node = rd32(node), n++)
        if (rd32(node + 8) == rim) return true;
    return false;
}

static void rim_scan_script(u32 runner, u32 header, int zone, RimReq* out, int* nout) {
    u32 rim = rd32(header + 0x44);
    if (rim < 0x10000) return;
    u32 frames = rd32(rim + 0x1C);
    u16 nframes = rd16(rim + 0x16);
    if (frames < 0x10000) return;
    for (u32 r = 0; r < nframes; r++) {
        u32 fr = frames + 8 * r, cmds = rd32(fr + 4);
        u16 n = rd16(fr + 2);
        if (cmds < 0x10000) continue;
        for (u32 c = 0; c < n; c++) {
            u32 cmd = cmds + 16 * c, params = rd32(cmd + 8);
            if (rd16(cmd) != 0 || rd16(cmd + 2) != 0x1E || params < 0x10000 || *nout >= RIM_MAX_REQ) continue;
            RimReq* q = &out[(*nout)++];
            q->header = header, q->rim = rim, q->cmd = cmd, q->rec = r, q->ncmd = c, q->frame = rd16(fr);
            q->level = (s32)rd32(params + 4), q->loadpoint = (s32)rd32(params + 12);
            q->via19 = rd16(cmd + 6) > 4 ? (s32)rd32(params + 4 * 8 + 4) : 0;
            q->zone = zone, q->active = rim_active(runner, rim);
        }
    }
}

// Every REQUESTLOADLEVEL of the level's loaded scripts and of the global scripts.
static int rim_scan(RimReq* out) {
    int n = 0;
    u32 gp = rd32(0x002EEC54);
    if (!gp) return 0;
    u32 runner = rd32(gp + 0x410), level = rd32(gp + 0x13C);
    if (runner < 0x10000) return 0;
    if (level >= 0x10000) {
        // the level's own scripts (+0x54 count, +0xB4 records: Level_Free 0x000C5124), then the zones'
        u32 own = rd32(level + 0xB4);
        s32 no = (s32)rd32(level + 0x54);
        for (s32 s = 0; own >= 0x10000 && s < no && s < 4096; s++) rim_scan_script(runner, own + 0x7C * (u32)s, -2, out, &n);
        u32 zones = rd32(level + 0x9C);
        s32 nz = (s32)rd32(level + 0x4C);
        for (s32 z = 0; zones >= 0x10000 && z < nz && z < 4096; z++) {
            u32 zone = zones + 0xF0 * (u32)z, scripts = rd32(zone + 0x98);
            s32 ns = (s32)rd32(zone + 0x5C);
            for (s32 s = 0; scripts >= 0x10000 && s < ns && s < 4096; s++)
                rim_scan_script(runner, scripts + 0x7C * (u32)s, z, out, &n);
        }
    }
    u32 globals = rd32(0x0030F7BC);
    s32 ng = (s32)rd32(0x0030F7B8);
    for (s32 s = 0; globals >= 0x10000 && s < ng && s < 4096; s++) rim_scan_script(runner, globals + 0x7C * (u32)s, -1, out, &n);
    return n;
}

static void rim_log_req(const RimReq* q, int i) {
    char name[0x45];
    memcpy(name, gptr(q->header), 0x44);
    name[0x44] = 0;
    u32 rim = q->rim;
    pon_log("rim", "#%d '%s' (handle %08X, %s %d) frame %u (record %u of %u, command %u): REQUESTLOADLEVEL %d/%d%s; "
            "script %s at frame %d",
            i, name, rd32(q->header + 0x68), q->zone == -1 ? "global" : q->zone == -2 ? "level" : "zone", q->zone, q->frame, q->rec,
            rd16(rim + 0x16), q->ncmd, q->level, q->loadpoint, q->via19 ? " via the chapter end (19/1)" : "",
            q->active ? "running" : "not running", (s16)rd16(rim + 0xC));
}

// `finish [N | LEVEL/LOADPOINT] [now]` at the next frame: picks a REQUESTLOADLEVEL (the N-th of
// rim_scan, the first to LEVEL/LOADPOINT, or by default the first whose target is neither the
// current level / load point nor the front end 19/2) and lets the game run it. Default: the
// script jumps to the frame record holding the command (as RIM GLOBAL 0x37 GOTOFRAME does) and is
// started if it is not running, so the runner executes that record from its first command (the
// level's own end: fades, goals, the request). When no request follows within FINISH_FALLBACK
// frames (a WAIT or IF earlier in the record holds it: B2_Scaffolding's B2SC_EndLevel), the
// command runs alone through its handler, as `now` does at once.
#define FINISH_FALLBACK 450   // frames (15 s at 30 fps)
static volatile int g_finish_pending;
static int g_finish_index = -1, g_finish_level = -1, g_finish_lp = -1;
static bool g_finish_now;
static volatile int g_finish_result;   // 1 done, -1 nothing found
static volatile s32 g_finish_from_level = -1, g_finish_from_lp = -1;   // the level `finish` ended (`nextlevel`)
static u32 g_finish_cmd, g_finish_rim, g_finish_frames;   // a jump waiting for its request
static s32 g_finish_watch_level, g_finish_watch_lp;         // in this level

// The handler of a command (0 when none): the runner's executor of its type, its id's slot.
static u32 rim_handler(u32 cmd) {
    u32 gp = rd32(0x002EEC54), runner = gp ? rd32(gp + 0x410) : 0;
    u32 type = rd16(cmd), exec = runner >= 0x10000 && type < 0x21 ? rd32(runner + 0x28 + 4 * type) : 0;
    return exec >= 0x10000 && rd16(cmd + 2) < rd32(exec + 4) ? rd32(rd32(exec + 8) + 4 * rd16(cmd + 2)) : 0;
}

// Runs one command through its handler (track, no object, the command, no result), with the
// current script set as while the runner executes it.
static bool rim_run_command(u32 cmd, u32 rim) {
    u32 handler = rim_handler(cmd);
    const wasm_rt_funcref_t* f = handler ? pon_func(handler) : NULL;
    if (!f) return false;
    u32 saved = rd32(0x0030F77C);
    wr32(0x0030F77C, rim);   // g_currentRim
    pon_log("rim", "finish: %s(track %08X, cmd %08X) alone", pon_name(handler), rd32(cmd + 12), cmd);
    ((u32(*)(void*, u32, u32, u32, u32))f->func)(f->module_instance, rd32(cmd + 12), 0, cmd, 0);
    wr32(0x0030F77C, saved);
    return true;
}

static void rim_finish(void) {
    RimReq q[RIM_MAX_REQ];
    int n = rim_scan(q);
    u32 gp = rd32(0x002EEC54);
    s32 cur_level = (s32)rd32(gp + 0x120), cur_lp = (s32)rd32(gp + 0x124);
    for (int i = 0; i < n; i++) rim_log_req(&q[i], i);
    int pick = -1;
    for (int i = 0; i < n && pick < 0; i++) {
        if (g_finish_index >= 0) {
            if (i == g_finish_index) pick = i;
        } else if (g_finish_level >= 0) {
            if (q[i].level == g_finish_level && q[i].loadpoint == g_finish_lp) pick = i;
        } else if (!(q[i].level == cur_level && q[i].loadpoint == cur_lp) && !(q[i].level == 19 && q[i].loadpoint == 2)) {
            pick = i;
        }
    }
    if (pick < 0) {
        pon_log("rim", "finish: no matching REQUESTLOADLEVEL among %d in level %d/%d", n, cur_level, cur_lp);
        g_finish_result = -1;
        return;
    }
    RimReq* r = &q[pick];
    u32 runner = rd32(gp + 0x410), rim = r->rim;
    g_finish_from_level = cur_level, g_finish_from_lp = cur_lp;
    // the record's commands (type, id, flags, handler), for the log
    u32 rec = rd32(rim + 0x1C) + 8 * r->rec, cmds = rd32(rec + 4);
    for (u32 c = 0; c < rd16(rec + 2) && c < 24; c++) {
        u32 cmd = cmds + 16 * c, h = rim_handler(cmd);
        pon_log("rim", "  record %u command %u: type %u id 0x%X flags 0x%X %s", r->rec, c, rd16(cmd), rd16(cmd + 2),
                rd16(cmd + 4), rd16(cmd + 4) & 4 ? "(WAIT / SKIPNEXTWAIT)" : h ? pon_name(h) : "?");
    }
    if (g_finish_now) {
        if (!rim_run_command(r->cmd, rim)) {
            pon_log("rim", "finish: no handler for the command");
            g_finish_result = -1;
            return;
        }
    } else {
        // GOTOFRAME's state: frame, previous frame (no record search), record, nothing executed yet;
        // not waiting (2), not stopped (0x10), restartable (4).
        wr16(rim + 0xC, r->frame);
        wr16(rim + 0xE, r->frame);
        wr16(rim + 0x10, (u16)r->rec);
        wr32(rim + 0x20, 0);
        wr16(rim + 4, rd16(rim + 4) & (u16)~0x16);
        bool started = r->active || pon_call2(0x0012BF73, runner, rim);   // CRimExecute::Start
        pon_log("rim", "finish: #%d: the script jumps to frame %u (record %u)%s", pick, r->frame, r->rec,
                r->active ? "" : started ? ", started" : ", NOT started");
        g_finish_cmd = r->cmd, g_finish_rim = rim, g_finish_frames = 0;
        g_finish_watch_level = cur_level, g_finish_watch_lp = cur_lp;
    }
    g_finish_result = 1;
}

// After a jump: the request seen (or another level) ends the watch; none within FINISH_FALLBACK
// frames runs the command alone.
static void finish_watch(void) {
    u32 gp = rd32(0x002EEC54);
    if (!gp || rd32(0x002EED4C) != 0xFFFFFFFFu || rd32(0x002EFB54) != 0xFFFFFFFFu ||
        (s32)rd32(gp + 0x120) != g_finish_watch_level || (s32)rd32(gp + 0x124) != g_finish_watch_lp) {
        g_finish_cmd = 0;
        return;
    }
    if (++g_finish_frames < FINISH_FALLBACK) return;
    u32 rim = g_finish_rim, cmd = g_finish_cmd;
    g_finish_cmd = 0;
    pon_log("rim", "finish: no request %u frames after the jump (script at frame %d, record %u, flags 0x%X): the command alone",
            FINISH_FALLBACK, (s16)rd16(rim + 0xC), rd16(rim + 0x10), rd16(rim + 4));
    rim_run_command(cmd, rim);
}

// GamePointers level / load point and the load request, logged when they change (every frame
// while a script runs; "level" lines).
static void watch_level(void) {
    static s32 last_level = -2, last_lp = -2, last_req = -2, last_reqlp = -2, last_stored = -2;
    u32 gp = rd32(0x002EEC54);
    if (!gp) return;
    s32 level = (s32)rd32(gp + 0x120), lp = (s32)rd32(gp + 0x124);
    s32 req = (s32)rd32(0x002EED4C), reqlp = (s32)rd32(0x002EED50), stored = (s32)rd32(0x002EFB54);
    if (level != last_level || lp != last_lp)
        pon_log("level", "now %d/%d (was %d/%d)", level, lp, last_level, last_lp);
    if (req != last_req || reqlp != last_reqlp)
        pon_log("level", "load request %d/%d", req, reqlp);
    if (stored != last_stored)
        pon_log("level", "stored request (after 19/1) %d/%d", stored, (s32)rd32(0x002EFB58));
    last_level = level, last_lp = lp, last_req = req, last_reqlp = reqlp, last_stored = stored;
}

// Whether the player has control (read from the script thread; racy reads of words are fine):
// a player actor (GamePointers +0x144) controlled by a pad (actor +0x8A bit 2), none of the
// GamePointers flags a movie, a cutscene (NIM: 0x10) or loading / pausing (0x2000) set (seen in
// B2_Rat_Maze: 0x8009 during the level's movie, 0x8330 during its cutscene, 0x8000 in play), no
// letterbox bars (viewport +0x4C4 2.35:1, +0x4C8 16:9), and the frame not paused (0x002EED30
// bit 0: SX2Game_PauseFrame, e.g. under a tutorial prompt "Press A to continue" or the pause
// menu). Flags 0x100 / 0x200 (RIM GLOBAL 0x80 / 0x82, RimGlb_Flag100) do not count: B5_Helicopter
// keeps 0x100 on while the player shoots the chain gun (turret mode, 0x8100), and the game's own
// pad input test (SX2Game_UpdatePadInput 0x00040C5A: flags8A & 2 and not 0x10) reads only 0x10.
#define CONTROL_GP_MASK 0x2039u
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
    watch_level();
    if (g_finish_cmd) finish_watch();
    if (g_finish_pending) {
        g_finish_pending = 0;
        if (g_finish_index == -2) {   // `rimscan`
            RimReq q[RIM_MAX_REQ];
            int n = rim_scan(q);
            for (int i = 0; i < n; i++) rim_log_req(&q[i], i);
            pon_log("rim", "%d REQUESTLOADLEVEL commands", n);
            g_finish_result = 1;
        } else if (g_finish_index == -3) {   // `loadlevel L/P [via19]`: ScheduleLoadLevel as REQUESTLOADLEVEL calls it
            const wasm_rt_funcref_t* f = pon_func(0x001383B3);
            u32 gp = rd32(0x002EEC54);
            if (gp) g_finish_from_level = (s32)rd32(gp + 0x120), g_finish_from_lp = (s32)rd32(gp + 0x124);
            if (g_finish_now) {   // via19: the target kept in 0x002EFB54 / 0x002EFB58, level 19/1 first
                wr32(0x002EFB54, (u32)g_finish_level), wr32(0x002EFB58, (u32)g_finish_lp);
                if (f) ((void (*)(void*, u32, u32, u32, u32))f->func)(f->module_instance, 0x13, 1, 0, 0);
            } else if (f) {
                ((void (*)(void*, u32, u32, u32, u32))f->func)(f->module_instance, (u32)g_finish_level, (u32)g_finish_lp, 0, 0);
            }
            pon_log("rim", "loadlevel: ScheduleLoadLevel(%d, %d)%s", g_finish_level, g_finish_lp, g_finish_now ? " via 19/1" : "");
            g_finish_result = 1;
        } else {
            rim_finish();
        }
    }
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

// The chapter end's upgrade screen (level 19/1, RpgInterface g_rpgInterface 0x002EEC14: +0 points,
// +6 item menu open, +7 yes/no prompt, +8 exit prompt (START with points left: only B closes it),
// +9 locked prompt, +0xC prompt choice (1 yes), +0x10 item menu choice (1 buy), +0x34 the page node
// (+0x28 its current item node, data at +8: flag +0x14, prerequisite +0x18); pad indices 2 / 4 =
// UP / DOWN choose in the menus and change the page (ring) otherwise, 3 = RIGHT the next item).
// RpgInterface::Open (0x0003F504) gives one point when an item can be bought: its flag set in the
// player's flagsC0 (CSX3Player at *0x002CF220, +0xC0: 128 bits and an "all" byte at +0x10), its
// prerequisite (or -1) in flags98 (+0x98), the item itself not in flags98. The game lets the
// player leave (START) only once the points are spent. This buys such an item: RIGHT until the
// current one can be bought (DOWN, the next ring, after a full turn; UP once DOWN stops changing
// it), then A (its menu), DOWN ("buy"; special items have none), A, UP ("yes"), A; then START.
static struct {
    s32 last_points;
    int tries, moves, page_dir, menu_steps;
    u32 first_item, last_page, last_item;
} g_up;

static bool player_flag(u32 off, s32 bit) {
    u32 pl = rd32(0x002CF220);
    if (pl < 0x10000 || bit < 0 || bit >= 128) return false;
    return rd8(pl + off + 0x10) || (rd32(pl + off + 4 * (u32)(bit >> 5)) >> (bit & 31)) & 1;
}

static const char* upgrade_step_(void) {
    const u32 r = 0x002EEC14;
    s32 points = (s32)rd32(r);
    u32 page = rd32(r + 0x34), node = page >= 0x10000 ? rd32(page + 0x28) : 0, item = node >= 0x10000 ? node + 8 : 0;
    if (points != g_up.last_points) {
        pon_log("script", "chapter end: %d upgrade point%s to spend", points, points == 1 ? "" : "s");
        g_up.last_points = points;
        g_up.tries = g_up.moves = 0;
        g_up.first_item = 0;
    }
    if (rd8(r + 8) || rd8(r + 9)) return "B";                  // exit / locked prompt
    if (rd8(r + 7)) return rd32(r + 0xC) == 0 ? "UP" : "A";   // yes / no: yes, then accept
    if (rd8(r + 6)) {                                         // the item's menu
        if (points <= 0 || ++g_up.menu_steps > 4) return "B";
        return rd32(r + 0x10) == 0 && g_up.menu_steps == 1 ? "DOWN" : "A";
    }
    g_up.menu_steps = 0;
    if (points <= 0) return "START";
    s32 flag = item ? (s32)rd32(item + 0x14) : -1, prereq = item ? (s32)rd32(item + 0x18) : -1;
    bool buyable = item && player_flag(0xC0, flag) && (prereq == -1 || player_flag(0x98, prereq)) && !player_flag(0x98, flag);
    if (buyable && g_up.tries < 4) {
        g_up.tries++;
        return "A";
    }
    g_up.tries = 0;
    bool moved = item != g_up.last_item;   // RIGHT does nothing while the ring's camera still moves
    g_up.last_item = item;
    if (!g_up.first_item) g_up.first_item = item;
    else if (moved && item == g_up.first_item && g_up.moves > 1) {   // a full turn of this ring: the next ring
        g_up.first_item = 0;
        g_up.moves = 0;
        if (page == g_up.last_page) g_up.page_dir = !g_up.page_dir;   // the last ring: back the other way
        g_up.last_page = page;
        return g_up.page_dir ? "UP" : "DOWN";
    }
    if (moved) g_up.moves++;
    return "RIGHT";
}

static const char* upgrade_step(void) {
    const u32 r = 0x002EEC14;
    const char* b = upgrade_step_();
    u32 page = rd32(r + 0x34), node = page >= 0x10000 ? rd32(page + 0x28) : 0, item = node >= 0x10000 ? node + 8 : 0;
    s32 flag = item ? (s32)rd32(item + 0x14) : -1;
    pon_log("script", "upgrade: points %d menu %d yes/no %d exit %d locked %d choice %d/%d page %08X item %08X flag %d "
            "(C0 %d 98 %d) -> %s", (s32)rd32(r), rd8(r + 6), rd8(r + 7), rd8(r + 8), rd8(r + 9), (s32)rd32(r + 0xC),
            (s32)rd32(r + 0x10), page, item, flag, player_flag(0xC0, flag), player_flag(0x98, flag), b);
    return b;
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
    } else if (!strcmp(cmd, "rimscan") || !strcmp(cmd, "finish") || !strcmp(cmd, "loadlevel")) {
        // rimscan: log the level's REQUESTLOADLEVEL commands; finish [N | LEVEL/LP] [now];
        // loadlevel LEVEL/LP [via19]
        g_finish_index = !strcmp(cmd, "rimscan") ? -2 : !strcmp(cmd, "loadlevel") ? -3 : -1;
        g_finish_level = g_finish_lp = -1;
        g_finish_now = false;
        for (char* a = arg; a; a = a == arg ? arg2 : NULL) {
            int l, p;
            if (!strcmp(a, "now") || !strcmp(a, "via19")) g_finish_now = true;
            else if (sscanf(a, "%d/%d", &l, &p) == 2) g_finish_level = l, g_finish_lp = p;
            else if (g_finish_index == -1) g_finish_index = atoi(a);
        }
        if (g_finish_index == -3 && g_finish_level < 0) {
            pon_log("script", "line %d: loadlevel LEVEL/LOADPOINT [via19]", lineno);
            return;
        }
        g_finish_result = 0;
        g_finish_pending = 1;
        for (int i = 0; i < 100 && g_finish_pending; i++) sleep_s(0.05);
        if (g_finish_result < 0 && !g_timeout_continue) {
            pon_log("script", "line %d: %s found nothing; quitting", lineno, cmd);
            exit(3);
        }
    } else if (!strcmp(cmd, "nextlevel")) {
        // nextlevel [BUTTON[,BUTTON...] INTERVAL]: wait (`timeout`) until the game is in a level other
        // than the one `finish` ended (without `finish`: the front end 19/2) and other than the chapter
        // end 19/1, with no load request pending. In 19/1
        // (the upgrade screen after a chapter, RpgInterface.cpp), after a shot chapter_end.png: by
        // default upgrade_step() every second (spends the points, then START), else the buttons in
        // turn every INTERVAL (4) s.
        int list[8], nlist = 0, turn = 0;
        memset(&g_up, 0, sizeof g_up);
        g_up.last_points = -1000;
        for (char *bsave = NULL, *bn = arg ? strtok_r(arg, ",", &bsave) : NULL; bn && nlist < 8; bn = strtok_r(NULL, ",", &bsave))
            if ((list[nlist] = find_button(bn)) >= 0) nlist++;
        double every = arg2 ? atof(arg2) : nlist ? 4 : 1, since = 0;
        u32 gp = rd32(0x002EEC54);
        s32 from_level = g_finish_from_level, from_lp = g_finish_from_lp;
        if (from_level < 0) from_level = 19, from_lp = 2;   // without `finish`: past the front end too
        g_finish_from_level = g_finish_from_lp = -1;
        u64 t0 = pon_ticks_us();
        int shots = 0, steps = 0;
        for (;;) {
            gp = rd32(0x002EEC54);
            s32 level = gp ? (s32)rd32(gp + 0x120) : -1, lp = gp ? (s32)rd32(gp + 0x124) : -1;
            if (gp && !(level == from_level && lp == from_lp) && !(level == 19 && lp == 1) && rd32(0x002EED4C) == 0xFFFFFFFFu)
                break;
            if (level == 19 && lp == 1 && (since += 0.05) >= every) {
                since = 0;
                if (shots < 8 && steps++ % 6 == 0) {   // chapter_end.png, then every 6 steps _1.._7
                    pthread_mutex_lock(&g_lock);
                    if (shots) snprintf(g_shot, sizeof g_shot, "chapter_end_%d.png", shots);
                    else snprintf(g_shot, sizeof g_shot, "chapter_end.png");
                    pthread_mutex_unlock(&g_lock);
                    shots++;
                    sleep_s(0.5);
                }
                int b = nlist ? list[turn++ % nlist] : find_button(upgrade_step());
                set_button(b, true, 32767);
                sleep_s(0.15);
                set_button(b, false, 0);
            }
            if ((pon_ticks_us() - t0) / 1e6 >= timeout) {
                pon_log("script", "line %d: still in level %d/%d after %.0f s (from %d/%d); %s", lineno, level, lp, timeout,
                        from_level, from_lp, g_timeout_continue ? "continuing" : "quitting");
                if (g_timeout_continue) return;
                exit(3);
            }
            sleep_s(0.05);
        }
        pon_log("script", "line %d: next level %d/%d after %.1f s (from %d/%d)", lineno, (s32)rd32(gp + 0x120),
                (s32)rd32(gp + 0x124), (pon_ticks_us() - t0) / 1e6, from_level, from_lp);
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
