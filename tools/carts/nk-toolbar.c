/* de:meta
{
  "slug": "nk-toolbar",
  "title": "NavKit sketch: the player's toolbar (one tool table, a toolbar per game)",
  "status": "active",
  "created": "2026-11-25",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 11 (docs/design/navkit-ui-sketches.md), the player-side twin of nk-find. Modelled on NavKit's play HUD (src/render/play_hud.c: Huisje / Boompje / Beestje tabs) and GameDef.tools (src/core/games.c: a tab, a label, an action, a recipe, an available() unlock); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "nk-find gives the developer every tool. A player gets a small toolbar that a game mode or scenario hands out and that grows as you play. Can one table row per button (tab, tool, a fixed option or a chooser, what unlocks it) give every game its toolbar with no hand-made UI, and should a button you can't use yet be hidden or shown?",
    "detail": "Four games on one tool table (nk-find's, NavKit's action registry shape). SURVIVAL: one settler in the wild, everything costs materials, building unlocks as you gather. DOLLHOUSE: the house, two people, a furnishing kit, nothing locked. SANDBOX: every tool, free and instant (the one game whose toolbar works NOW, not as orders). HUT, a scenario: three people, the wild, build a hut (walls, a door, a bed) with five buttons. A toolbar button is a GameTool row: its tab, a label, a tool, and either a FIXED option (Campfire is the workshop tool with 'campfire', Grass bed is furniture with 'bed') or a CHOOSER limited to the options this game allows (Survival's wall: log or wattle; Dollhouse's wall: all ten). Its unlock is data too: 'needs 4 logs'. The game decides how tools work: orders the crew works off (costs taken when a job is done, a job without the materials waits, outlined red) or now. Two ways to show a locked button, V flips: A = NavKit today (hidden until available, and the test is live, so a button VANISHES when you spend below it), B = shown greyed with what it needs and a progress line, unlocked for good the first time, with a 'new' flash and a dot on its tab. D adds a dev tab with every tool working now: the same table as the toolbar, which is what nk-find searches. BUILD NOTES (scripted, before play): (1) A's live test flickers. In a Survival run, Wall and Door vanished as soon as building walls spent the logs below 4, and Campfire blinked in and out every time the crew chopped a tree and then built (about every 2 s), while the armed Wall stayed armed with no button under it. NavKit's available() asks 'can you afford it now', which is the job's question; the button's question is 'have you found it', which only ever goes one way. B splits the two: the unlock is sticky, and the cost belongs to the order (a job without its materials waits, outlined red, and the crew moves on). (2) All four games are 33 table rows and no per-game UI code; a fixed option (Campfire, Grass bed, Log wall) and a chooser limited to this game's options (Survival's wall: log or wattle) are the same row with one field different. (3) The game, not the tool, decides now or order and whether things cost: Sandbox is the only toolbar that builds NOW. (4) The dev tab is the same table unfiltered, so find (nk-find) is a search over exactly this. Not played yet.",
    "controls": "game chips on top (or G) · V: locked buttons hidden (A) or shown (B) · tabs at the bottom (or Tab): Huisje build, Boompje nature, Beestje people · click a button (or 1-9) to arm it, click again to put it away · left-drag on the map: mark (area tools) or click (door, furniture, workshop) · right-drag: cancel orders there; right-click on nothing: put the tool away · a chooser above the bar: click an option, or , . / the wheel · D: the dev tab (every tool, now, free) · R: restart this game"
  },
  "todo": ["play it: A (hidden, live) vs B (shown, sticky) for teaching what's next", "option-level unlocks (a stone wall once you have stones) in the same row shape", "per-button hotkeys from the registry's barKey instead of 1-9 by position"]
}
de:meta */
#include <stdio.h>
#include <string.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-toolbar — NavKit UI sketch 11: the player's toolbar.
//
// nk-find is the developer's layer: every tool, every option, now or as an order. A PLAYER gets a
// curated subset per game mode or scenario (NavKit's GameDef.tools), and it grows as you play
// (NavKit's available() predicates: HasSticks, HasRocks...). The question: can that toolbar be ONE
// table of rows over the same tool registry, with nothing hand-made per game? A row is
//   tab · label · tool · a fixed option or a chooser (limited to this game's options) · an unlock
// and the GAME decides how tools work (orders for a crew, or now) and whether they cost anything.
// Locked buttons are shown two ways (V): A hidden + live (NavKit today), B shown + sticky.

#define TS    5
#define TOPH  12
#define MAPX  0
#define MAPY  TOPH
#define MAPW  (NK_W * TS)
#define MAPH  (NK_H * TS)
#define SIDEX (MAPW + 3)
#define OPTY  (MAPY + MAPH + 1)
#define BARY  (OPTY + 9)
#define TABY  (BARY + 19)
#define BTN   18

// ================================================================= the tool table (nk-find's) ======
enum { TK_AREA, TK_FILL, TK_CLICK, TK_PAINT };
static const char *const O_WALL[] = {"rough stone", "stone blocks", "sandstone", "slate", "log", "plank", "wattle and daub", "cob", "mud brick", "fired brick"};
static const int P_WALL[] = {NKP_STONEWALL, NKP_STONEWALL, NKP_STONEWALL, NKP_STONEWALL, NKP_WOODWALL, NKP_WOODWALL, NKP_WOODWALL, NKP_BRICKWALL, NKP_BRICKWALL, NKP_BRICKWALL};
static const char *const O_FLOOR[] = {"plank", "stone"};          static const int P_FLOOR[] = {NKP_PLANKFLOOR, NKP_STONEFLOOR};
static const char *const O_FURN[] = {"stove", "bed", "chair"};    static const int P_FURN[] = {NKP_STOVE, NKP_BED, NKP_CHAIR};
static const char *const O_GROUND[] = {"grass", "dirt", "sand", "clay", "rock", "water"};
static const int P_GROUND[] = {NKP_GRASS, NKP_DIRT, NKP_SAND, NKP_CLAY, NKP_ROCK, NKP_WATER};
static const char *const O_PLANT[] = {"tree", "bush"};            static const int P_PLANT[] = {NKP_TREE, NKP_BUSH};
static const char *const O_WS[] = {"stonecutter", "sawmill", "kiln", "charcoal pit", "hearth", "drying rack", "rope maker", "carpenter", "campfire",
    "ground fire", "butcher", "compost", "quern", "loom", "tanning rack", "tailor", "mud mixer", "stove", "counter"};
enum { WS_CAMPFIRE = 8 };
typedef struct { const char *name; int kind, icon; const char *optname; int nopt; const char *const *opt; const int *optp; } ToolDef;
static const ToolDef TOOL[] = {
    {"wall",            TK_AREA,  NKI_RECT,     "recipe",   10, O_WALL, P_WALL},
    {"floor",           TK_FILL,  NKI_RECTFILL, "material", 2, O_FLOOR, P_FLOOR},
    {"door",            TK_CLICK, NKI_BUILD,    "",         0, 0, 0},
    {"furniture",       TK_CLICK, NKI_COMFORT,  "recipe",   3, O_FURN, P_FURN},
    {"workshop",        TK_CLICK, NKI_FIRE,     "kind",     19, O_WS, 0},
    {"remove",          TK_FILL,  NKI_ERASER,   "",         0, 0, 0},
    {"ground",          TK_FILL,  NKI_FILL,     "terrain",  6, O_GROUND, P_GROUND},
    {"plants",          TK_PAINT, NKI_PENCIL,   "plant",    2, O_PLANT, P_PLANT},
    {"mine",            TK_FILL,  NKI_STONE,    "",         0, 0, 0},
    {"chop trees",      TK_FILL,  NKI_AXE,      "",         0, 0, 0},
    {"harvest berries", TK_FILL,  NKI_BERRY,    "",         0, 0, 0},
    {"gather grass",    TK_FILL,  NKI_GRASS,    "",         0, 0, 0},
    {"dig roots",       TK_FILL,  NKI_LEAF,     "",         0, 0, 0},
};
#define NTOOL ((int)(sizeof TOOL / sizeof TOOL[0]))
enum { TL_WALL, TL_FLOOR, TL_DOOR, TL_FURN, TL_WS, TL_REMOVE, TL_GROUND, TL_PLANTS, TL_MINE, TL_CHOP, TL_BERRY, TL_GRASS, TL_ROOTS };

// ================================================================= stock and costs =================
enum { S_LOG, S_STONE, S_FOOD, S_GRASS, S_COUNT };
static const char *S_NAME[S_COUNT] = {"logs", "stones", "food", "grass"};
static const int S_COL[S_COUNT] = {CLR_BROWN, CLR_LIGHT_GREY, CLR_PINK, CLR_LIME_GREEN};
static const int S_ICON[S_COUNT] = {NKI_STICK, NKI_STONE, NKI_BERRY, NKI_GRASS};
static int stock[S_COUNT];
static void cost(int t, int o, int *kind, int *n) {   // what a job takes from the stock when it is done
    *kind = -1; *n = 0;
    switch (t) {
    case TL_WALL:  *kind = P_WALL[o] == NKP_WOODWALL ? S_LOG : S_STONE; *n = 1; break;
    case TL_FLOOR: *kind = o == 0 ? S_LOG : S_STONE; *n = 1; break;
    case TL_DOOR:  *kind = S_LOG; *n = 1; break;
    case TL_FURN:  *kind = o == 0 ? S_STONE : o == 1 ? S_GRASS : S_LOG; *n = o == 1 ? 3 : o == 0 ? 2 : 1; break;
    case TL_WS:    *kind = S_LOG; *n = 2; break;
    }
}

// ================================================================= the games =======================
// A GameTool row, NavKit's GameDef.tools shape: tab, label, tool, recipe (a FIXED option, or -1 for a
// chooser limited to `mask`), and the unlock (needs `needn` of stock `need`; -1 = always there).
enum { TAB_BUILD, TAB_NATURE, TAB_PEOPLE, TAB_DEV, TAB_COUNT };
static const char *TAB_NAME[TAB_COUNT] = {"Huisje", "Boompje", "Beestje", "Alles (dev)"};
typedef struct { int tab; const char *label; int tool, opt; unsigned mask; int need, needn; } GameTool;
#define ALL 0u
#define M(i) (1u << (i))
static const GameTool SURVIVAL[] = {
    {TAB_NATURE, "Chop trees",      TL_CHOP,  -1, ALL, -1, 0},
    {TAB_NATURE, "Harvest berries", TL_BERRY, -1, ALL, -1, 0},
    {TAB_NATURE, "Gather grass",    TL_GRASS, -1, ALL, -1, 0},
    {TAB_NATURE, "Dig roots",       TL_ROOTS, -1, ALL, -1, 0},
    {TAB_NATURE, "Mine",            TL_MINE,  -1, ALL, S_LOG, 2},
    {TAB_BUILD,  "Campfire",        TL_WS, WS_CAMPFIRE, ALL, S_LOG, 2},
    {TAB_BUILD,  "Grass bed",       TL_FURN,  1, ALL, S_GRASS, 3},
    {TAB_BUILD,  "Wall",            TL_WALL, -1, M(4) | M(6), S_LOG, 4},
    {TAB_BUILD,  "Door",            TL_DOOR, -1, ALL, S_LOG, 4},
    {TAB_BUILD,  "Stove",           TL_FURN,  0, ALL, S_STONE, 2},
    {TAB_BUILD,  "Remove",          TL_REMOVE, -1, ALL, -1, 0},
};
static const GameTool DOLLHOUSE[] = {
    {TAB_BUILD,  "Wall",            TL_WALL,  -1, ALL, -1, 0},
    {TAB_BUILD,  "Floor",           TL_FLOOR, -1, ALL, -1, 0},
    {TAB_BUILD,  "Door",            TL_DOOR,  -1, ALL, -1, 0},
    {TAB_BUILD,  "Furniture",       TL_FURN,  -1, ALL, -1, 0},
    {TAB_BUILD,  "Remove",          TL_REMOVE, -1, ALL, -1, 0},
    {TAB_NATURE, "Chop trees",      TL_CHOP,  -1, ALL, -1, 0},
    {TAB_NATURE, "Harvest berries", TL_BERRY, -1, ALL, -1, 0},
};
static const GameTool SANDBOX[] = {
    {TAB_BUILD,  "Wall",            TL_WALL,  -1, ALL, -1, 0},
    {TAB_BUILD,  "Floor",           TL_FLOOR, -1, ALL, -1, 0},
    {TAB_BUILD,  "Door",            TL_DOOR,  -1, ALL, -1, 0},
    {TAB_BUILD,  "Furniture",       TL_FURN,  -1, ALL, -1, 0},
    {TAB_BUILD,  "Workshop",        TL_WS,    -1, ALL, -1, 0},
    {TAB_BUILD,  "Remove",          TL_REMOVE, -1, ALL, -1, 0},
    {TAB_NATURE, "Ground",          TL_GROUND, -1, ALL, -1, 0},
    {TAB_NATURE, "Plants",          TL_PLANTS, -1, ALL, -1, 0},
    {TAB_NATURE, "Mine",            TL_MINE,  -1, ALL, -1, 0},
    {TAB_NATURE, "Chop trees",      TL_CHOP,  -1, ALL, -1, 0},
};
static const GameTool HUT[] = {
    {TAB_BUILD,  "Log wall",        TL_WALL,   4, ALL, -1, 0},
    {TAB_BUILD,  "Door",            TL_DOOR,  -1, ALL, S_LOG, 1},
    {TAB_BUILD,  "Grass bed",       TL_FURN,   1, ALL, S_GRASS, 3},
    {TAB_NATURE, "Chop trees",      TL_CHOP,  -1, ALL, -1, 0},
    {TAB_NATURE, "Gather grass",    TL_GRASS, -1, ALL, -1, 0},
};
#define GT(list) list, (int)(sizeof list / sizeof list[0])
typedef struct { const char *name, *desc, *goal; int people, wild, orders, costs; int start[S_COUNT]; const GameTool *tools; int ntools; } GameDef;
static const GameDef GAME[] = {
    {"Survival",  "One settler in the wild. Gather, and building unlocks as you go.", 0, 1, 1, 1, 1, {0, 0, 0, 0}, GT(SURVIVAL)},
    {"Dollhouse", "Two people and their house. A furnishing kit, nothing locked.",   0, 2, 0, 1, 1, {12, 6, 4, 6}, GT(DOLLHOUSE)},
    {"Sandbox",   "Every tool, free and instant: the one game that builds NOW.",     0, 5, 0, 0, 0, {0, 0, 0, 0}, GT(SANDBOX)},
    {"Hut",       "A scenario: three people, the wild, five buttons.",               "a hut: 8 walls, a door, a bed", 3, 1, 1, 1, {0, 0, 0, 0}, GT(HUT)},
};
#define NGAME ((int)(sizeof GAME / sizeof GAME[0]))

// ================================================================= state ===========================
static int game, variant;              // variant 0 = A (hidden, live), 1 = B (shown, sticky)
static int tab, armed = -1, armedDev;   // armed: a GameTool index (or a TOOL index when armedDev)
static int dev;                         // D: the dev tab is there
static int optv[32], devopt[NTOOL];     // a chooser's choice per button / per tool on the dev tab
static bool unlocked[32];               // B: unlocked for good
static float newt[32];                  // B: the 'new' flash
static bool tabdot[TAB_COUNT];
static unsigned char mark[NK_H][NK_W], mopt[NK_H][NK_W];   // an order: 1 + the tool, and its option
static bool waiting[NK_H][NK_W];
typedef struct { int x, y, kind; } Shop;
static Shop shops[48]; static int nshops;
static char msgs[4][48]; static float msgt;
static int selp = -1;
static bool tdrag; static int tbtn, tx0, ty0;
static const char *tip; static char tipbuf[96];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)
static void say(const char *s) { for (int i = 3; i > 0; i--) strcpy(msgs[i], msgs[i - 1]); snprintf(msgs[0], sizeof msgs[0], "%s", s); msgt = 4; }

static const GameDef *G(void) { return &GAME[game]; }
static int bt_tool_of(int k, bool dv) { return dv ? k : G()->tools[k].tool; }
static int bt_tool(int k) { return bt_tool_of(k, armedDev); }
static bool allowed(int k, int o) { unsigned m = G()->tools[k].mask; return m == ALL || (m & (1u << o)); }
static int bt_opt(int k) {   // the option this button builds with
    if (armedDev) return devopt[k];
    const GameTool *g = &G()->tools[k];
    return g->opt >= 0 ? g->opt : optv[k];
}
static bool avail(int k) { const GameTool *g = &G()->tools[k]; return g->need < 0 || stock[g->need] >= g->needn; }
static bool usable(int k) { return variant == 0 ? avail(k) : unlocked[k]; }
static bool orders_on(void) { return !armedDev && G()->orders; }
static bool costs_on(void) { return !armedDev && G()->costs; }

// ================================================================= tools on the map ================
static int shop_at(int x, int y) { for (int i = 0; i < nshops; i++) if (x >= shops[i].x && x <= shops[i].x + 1 && y >= shops[i].y && y <= shops[i].y + 1) return i; return -1; }
static bool is_wall(int x, int y) { int b = nk_get(0, x, y, NKL_BUILD); return b == NKP_STONEWALL || b == NKP_WOODWALL || b == NKP_BRICKWALL; }
static bool is_floor(int b) { return b == NKP_PLANKFLOOR || b == NKP_STONEFLOOR; }
static bool tool_ok(int t, int x, int y) {
    int b = nk_get(0, x, y, NKL_BUILD), pl = nk_get(0, x, y, NKL_PLANT), g = nk_get(0, x, y, NKL_GROUND);
    switch (t) {
    case TL_WALL:   return (!b || is_floor(b)) && !pl && g != NKP_WATER;
    case TL_FLOOR:  return (!b || is_floor(b)) && g != NKP_WATER && !pl;
    case TL_DOOR:   return is_wall(x, y);
    case TL_FURN:   return (!b || is_floor(b)) && !pl && g != NKP_WATER;
    case TL_WS:     for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) if (!nk_walkable(x + i, y + j) || shop_at(x + i, y + j) >= 0 || (nk_in(x + i, y + j) && mark[y + j][x + i])) return false; return true;
    case TL_REMOVE: return b || pl || shop_at(x, y) >= 0;
    case TL_MINE:   return g == NKP_ROCK && !b;
    case TL_CHOP:   return pl == NKP_TREE;
    case TL_BERRY:  return pl == NKP_BUSH;
    case TL_GRASS:  return g == NKP_GRASS && !b && !pl;
    case TL_ROOTS:  return (g == NKP_GRASS || g == NKP_DIRT) && !b && !pl;
    case TL_PLANTS: return !b && g != NKP_WATER;
    case TL_GROUND: return true;
    }
    return true;
}
static void tool_do(int t, int x, int y, int o, bool pay) {
    if (pay) { int k, n; cost(t, o, &k, &n); if (k >= 0) stock[k] -= n; }
    switch (t) {
    case TL_DOOR:   nk_put(0, x, y, NKP_DOOR); break;
    case TL_WS:     if (nshops < 48) shops[nshops++] = (Shop){x, y, o}; break;
    case TL_REMOVE: { int w = shop_at(x, y); if (w >= 0) shops[w] = shops[--nshops]; else nk_erase(0, x, y); } break;
    case TL_MINE:   nk_set(0, x, y, NKL_GROUND, NKP_DIRT); stock[S_STONE] += 1; break;
    case TL_CHOP:   nk_set(0, x, y, NKL_PLANT, NKP_NONE); stock[S_LOG] += 2; break;
    case TL_BERRY:  stock[S_FOOD] += 1; break;
    case TL_GRASS:  nk_set(0, x, y, NKL_GROUND, NKP_DIRT); stock[S_GRASS] += 1; break;
    case TL_ROOTS:  nk_set(0, x, y, NKL_GROUND, NKP_DIRT); stock[S_FOOD] += 1; break;
    default:        nk_put(0, x, y, TOOL[t].optp[o]);
    }
}
static bool affordable(int t, int o) { int k, n; cost(t, o, &k, &n); return k < 0 || stock[k] >= n; }
static void apply_at(int x, int y) {
    if (!nk_in(x, y) || armed < 0) return;
    int t = bt_tool(armed), o = bt_opt(armed);
    if (mark[y][x] || !tool_ok(t, x, y)) return;
    if (orders_on()) { mark[y][x] = (unsigned char)(t + 1); mopt[y][x] = (unsigned char)o; return; }
    tool_do(t, x, y, o, costs_on());
}
static int jobs(int *wait) { int n = 0; *wait = 0; for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) { n++; *wait += waiting[y][x]; } return n; }
static void crew(float d) {   // the fake crew: more people, faster; the nearest job it can pay for
    static float acc; acc += d; if (acc < 1.2f / max(1, nk_np)) return; acc = 0;
    float px = nk_np ? nk_people[0].x : 13, py = nk_np ? nk_people[0].y : 15;
    int bx = -1, by = -1; float bd = 1e9f;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) {
        int t = mark[y][x] - 1;
        waiting[y][x] = G()->costs && !affordable(t, mopt[y][x]);
        if (waiting[y][x]) continue;
        float dd = (x - px) * (x - px) + (y - py) * (y - py);
        if (dd < bd) { bd = dd; bx = x; by = y; } }
    if (bx < 0) return;
    int t = mark[by][bx] - 1, o = mopt[by][bx];
    mark[by][bx] = 0; waiting[by][bx] = false;
    if (tool_ok(t, bx, by)) tool_do(t, bx, by, o, G()->costs);
}

// ================================================================= unlocks =========================
static void check_unlocks(void) {
    for (int k = 0; k < G()->ntools; k++) {
        if (unlocked[k] || !avail(k)) continue;
        unlocked[k] = true;
        if (G()->tools[k].need >= 0) { newt[k] = 5; tabdot[G()->tools[k].tab] = true; say(str("new: %s (%s)", G()->tools[k].label, TAB_NAME[G()->tools[k].tab])); }
    }
}
static int goal_done(void) {   // the Hut scenario: 8 walls, a door, a bed
    int w = 0, d = 0, b = 0;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) { int c = nk_get(0, x, y, NKL_BUILD); w += is_wall(x, y); d += c == NKP_DOOR; b += c == NKP_BED; }
    return (w >= 8) + (d >= 1) + (b >= 1);
}

static void start_game(int g) {
    game = g;
    nk_world_default(GAME[g].people);
    if (GAME[g].wild) {   // before anyone built the house
        for (int z = 0; z < NK_Z; z++) for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) nk_set(z, x, y, NKL_BUILD, NKP_NONE);
    }
    memcpy(stock, GAME[g].start, sizeof stock);
    memset(mark, 0, sizeof mark); memset(waiting, 0, sizeof waiting); nshops = 0;
    memset(unlocked, 0, sizeof unlocked); memset(newt, 0, sizeof newt); memset(tabdot, 0, sizeof tabdot); memset(optv, 0, sizeof optv);
    for (int k = 0; k < GAME[g].ntools; k++) {   // a chooser starts on the first option this game allows
        const GameTool *t = &GAME[g].tools[k];
        if (t->opt < 0 && TOOL[t->tool].nopt) for (int o = 0; o < TOOL[t->tool].nopt; o++) if (t->mask == ALL || (t->mask & (1u << o))) { optv[k] = o; break; }
        unlocked[k] = t->need < 0 || GAME[g].start[t->need] >= t->needn;
    }
    armed = -1; armedDev = 0; tab = TAB_BUILD; selp = -1; tdrag = false;
    memset(msgs, 0, sizeof msgs);
    say(str("%s", GAME[g].name));
}

// ================================================================= the bar =========================
// the buttons shown on the open tab: GameTool indices (or TOOL indices on the dev tab)
static int shown[32], nshown;
static bool shown_locked(int i) { return tab != TAB_DEV && !usable(shown[i]); }
static void build_bar(void) {
    nshown = 0;
    if (tab == TAB_DEV) { for (int t = 0; t < NTOOL; t++) shown[nshown++] = t; return; }
    if (tab == TAB_PEOPLE) return;
    for (int k = 0; k < G()->ntools; k++) {
        if (G()->tools[k].tab != tab) continue;
        if (variant == 0 && !avail(k)) continue;   // A: NavKit today, hidden until available (live)
        shown[nshown++] = k;
    }
}
static int btn_x(int i) { return 2 + i * (BTN + 2); }
static void arm(int i) {
    int k = shown[i];
    bool dv = tab == TAB_DEV;
    if (!dv && !usable(k)) { const GameTool *g = &G()->tools[k]; say(str("%s needs %d %s", g->label, g->needn, S_NAME[g->need])); return; }
    if (armed == k && armedDev == dv) { armed = -1; return; }
    armed = k; armedDev = dv; if (!dv) newt[k] = 0;
}
// the chooser above the bar: the armed button's options (only those this game allows)
static int optlist[24], noptl;
static void build_opts(void) {
    noptl = 0;
    if (armed < 0) return;
    int t = bt_tool(armed);
    if (!TOOL[t].nopt || (!armedDev && G()->tools[armed].opt >= 0)) return;
    for (int o = 0; o < TOOL[t].nopt; o++) if (armedDev || allowed(armed, o)) optlist[noptl++] = o;
}
static int opt_cur(void) { for (int i = 0; i < noptl; i++) if (optlist[i] == bt_opt(armed)) return i; return 0; }
static void opt_set(int i) { int o = optlist[(i + noptl) % noptl]; if (armedDev) devopt[armed] = o; else optv[armed] = o; }
static const char *btn_label(int k, bool dv) { return dv ? TOOL[k].name : G()->tools[k].label; }

// ================================================================= helpers =========================
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int wcx(void) { return fdiv(mouse_x() - MAPX, TS); }
static int wcy(void) { return fdiv(mouse_y() - MAPY, TS); }
static bool on_map(void) { int mx = mouse_x(), my = mouse_y(); return mx >= MAPX && mx < MAPX + MAPW && my >= MAPY && my < MAPY + MAPH; }
static int chip_w(int g) { font(FONT_SMALL); int w = text_width(GAME[g].name) + 6; font(FONT_NORMAL); return w; }
static int chip_x(int g) { int x = 2; for (int i = 0; i < g; i++) x += chip_w(i) + 2; return x; }
#define VCHIPX (SCREEN_W - 58)

// ================================================================= update ==========================
void update(void) {
    int mx = mouse_x(), my = mouse_y();
    bool click = mouse_pressed(MOUSE_LEFT), rclick = mouse_pressed(MOUSE_RIGHT);
    float d = dt();
    tip = NULL;
    if (msgt > 0) msgt -= d;
    for (int k = 0; k < 32; k++) if (newt[k] > 0) newt[k] -= d;
    nk_people_update(d);
    crew(d);
    check_unlocks();
    build_bar(); build_opts();
#ifdef DE_TRACE
    { char b[160] = ""; for (int i = 0; i < nshown; i++) { strncat(b, btn_label(shown[i], tab == TAB_DEV), 40); strcat(b, shown_locked(i) ? "(L)," : ","); } watch("bar", "%s %s", TAB_NAME[tab], b); }
    { int w; int j = jobs(&w); watch("stock", "logs %d stones %d food %d grass %d jobs %d wait %d", stock[0], stock[1], stock[2], stock[3], j, w); }
    watch("game", "%s v%d armed %d dev %d opt %d", G()->name, variant, armed, armedDev, armed >= 0 ? bt_opt(armed) : -1);
    watch("msg", "%s", msgs[0]);
    { int w = 0; for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) w += is_wall(x, y); watch("walls", "%d goal %d", w, goal_done()); }
#endif
    // ---- keys ----
    if (keyp('G')) start_game((game + 1) % NGAME);
    if (keyp('R')) start_game(game);
    if (keyp('V')) { variant ^= 1; say(variant ? "B: locked buttons shown" : "A: locked buttons hidden"); }
    if (keyp('D')) { dev ^= 1; if (!dev && tab == TAB_DEV) tab = TAB_BUILD; if (!dev && armedDev) armed = -1; }
    if (keyp(KEY_TAB)) { do tab = (tab + 1) % TAB_COUNT; while (tab == TAB_DEV && !dev); tabdot[tab] = false; }
    if (keyp(KEY_ESCAPE)) armed = -1;
    for (int n = 1; n <= 9; n++) if (keyp('0' + n) && n <= nshown) arm(n - 1);
    if (noptl && (keyp(',') || keyp('.'))) opt_set(opt_cur() + (keyp('.') ? 1 : -1));
    if (noptl && mouse_wheel() != 0) opt_set(opt_cur() + (mouse_wheel() < 0 ? 1 : -1));
    // ---- top chips ----
    if (my < TOPH) {
        for (int g = 0; g < NGAME; g++) if (mx >= chip_x(g) && mx < chip_x(g) + chip_w(g)) { TIP("%s", GAME[g].desc); if (click) start_game(g); }
        if (mx >= VCHIPX) { TIP("V: %s", variant ? "B shows locked buttons (what they need), unlocked for good" : "A hides a button until it's available, and again when it isn't (NavKit today)"); if (click) variant ^= 1; }
        return;
    }
    // ---- tabs ----
    if (my >= TABY) {
        int x = 2;
        for (int t = 0; t < TAB_COUNT; t++) {
            if (t == TAB_DEV && !dev) continue;
            int w = (int)strlen(TAB_NAME[t]) * 4 + 8 + (t == TAB_PEOPLE ? 10 : 0);
            if (mx >= x && mx < x + w && click) { tab = t; tabdot[t] = false; }
            x += w + 2;
        }
        return;
    }
    // ---- the bar ----
    if (my >= BARY) {
        if (tab == TAB_PEOPLE) {
            for (int i = 0; i < nk_np; i++) if (mx >= btn_x(i) && mx < btn_x(i) + BTN) { TIP("%s: %s", nk_people[i].name, nk_person_doing(i)); if (click) selp = selp == i ? -1 : i; }
            return;
        }
        for (int i = 0; i < nshown; i++) if (mx >= btn_x(i) && mx < btn_x(i) + BTN) {
            int k = shown[i]; bool dv = tab == TAB_DEV;
            if (dv) TIP("%s (dev: now, free)", TOOL[k].name);
            else {
                const GameTool *g = &G()->tools[k]; int ck, cn; cost(g->tool, bt_opt(k), &ck, &cn);
                if (shown_locked(i)) TIP("%s: needs %d %s (you have %d)", g->label, g->needn, S_NAME[g->need], stock[g->need]);
                else if (G()->costs && ck >= 0) TIP("%s: %d %s each", g->label, cn, S_NAME[ck]);
                else TIP("%s", g->label);
            }
            if (click) arm(i);
        }
        return;
    }
    // ---- the chooser ----
    if (my >= OPTY && noptl) {
        int x = 2 + text_width(btn_label(armed, armedDev)) + 6;
        font(FONT_TINY);
        for (int i = 0; i < noptl; i++) { int w = text_width(TOOL[bt_tool(armed)].opt[optlist[i]]) + 4; if (mx >= x && mx < x + w && click) opt_set(i); x += w + 1; if (x > MAPW) break; }
        font(FONT_NORMAL);
        return;
    }
    // ---- the map ----
    if (!on_map()) return;
    int cx = mid(0, wcx(), NK_W - 1), cy = mid(0, wcy(), NK_H - 1);
    if (nk_in(cx, cy) && mark[cy][cx]) { int t = mark[cy][cx] - 1, k, n; cost(t, mopt[cy][cx], &k, &n); TIP("order: %s%s", TOOL[t].name, waiting[cy][cx] ? str(", waiting for %s", S_NAME[k]) : ""); }
    if (armed >= 0) {
        int t = bt_tool(armed);
        if ((click || rclick) && !tdrag) { tdrag = true; tbtn = rclick; tx0 = cx; ty0 = cy; }
        if (tdrag && !tbtn && TOOL[t].kind == TK_PAINT) apply_at(cx, cy);
        bool up = tdrag && (tbtn ? mouse_released(MOUSE_RIGHT) : mouse_released(MOUSE_LEFT));
        if (up) {
            tdrag = false;
            int x0 = min(tx0, cx), x1 = max(tx0, cx), y0 = min(ty0, cy), y1 = max(ty0, cy), cancelled = 0;
            if (tbtn) {   // right-drag cancels orders; a right-click on nothing puts the tool away
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (mark[y][x]) { mark[y][x] = 0; cancelled++; }
                if (!cancelled && x0 == x1 && y0 == y1) armed = -1;
            } else if (TOOL[t].kind == TK_CLICK) apply_at(cx, cy);
            else if (TOOL[t].kind != TK_PAINT)
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++)
                    if (TOOL[t].kind == TK_FILL || x == x0 || x == x1 || y == y0 || y == y1) apply_at(x, y);
        }
    } else if (rclick && nk_in(cx, cy) && mark[cy][cx]) mark[cy][cx] = 0;
}

// ================================================================= draw ============================
static void draw_world(void) {
    nk_draw_level(0, MAPX, MAPY, TS);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {   // at 5 px a tree and a bush need their own glyph
        int pl = nk_get(0, x, y, NKL_PLANT), sx = MAPX + x * TS, sy = MAPY + y * TS;
        if (pl == NKP_TREE) { rectfill(sx, sy, TS, TS, CLR_DARK_GREEN); circfill(sx + 2, sy + 2, 2, CLR_MEDIUM_GREEN); pset(sx + 1, sy + 1, CLR_GREEN); }
        else if (pl == NKP_BUSH) { circfill(sx + 2, sy + 2, 2, CLR_DARK_GREEN); pset(sx + 1, sy + 2, CLR_PINK); pset(sx + 3, sy + 1, CLR_PINK); }
    }
    for (int i = 0; i < nshops; i++) {
        int sx = MAPX + shops[i].x * TS, sy = MAPY + shops[i].y * TS;
        rectfill(sx, sy, 2 * TS, 2 * TS, shops[i].kind == WS_CAMPFIRE ? CLR_DARK_ORANGE : CLR_BROWN); rect(sx, sy, 2 * TS, 2 * TS, CLR_DARK_BROWN);
        if (shops[i].kind == WS_CAMPFIRE) { int f = ((int)(now() * 8) + i) & 1; circfill(sx + TS, sy + TS, 2 + f, CLR_YELLOW); }
    }
    bool blink = ((int)(now() * 3)) & 1;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) {
        int t = mark[y][x] - 1, sx = MAPX + x * TS, sy = MAPY + y * TS, edge = waiting[y][x] && blink ? CLR_RED : CLR_TRUE_BLUE;
        if (t <= TL_WS) { int s = t == TL_WS ? 2 * TS : TS; fillp(FILL_CHECKER, -1); rectfill(sx, sy, s, s, t == TL_WALL ? CLR_LIGHT_GREY : t == TL_FLOOR ? CLR_PEACH : t == TL_DOOR ? CLR_ORANGE : CLR_BROWN); fillp_reset(); rect(sx, sy, s, s, edge); }
        else { int c = t == TL_REMOVE ? CLR_RED : t == TL_MINE ? CLR_LIGHT_GREY : t == TL_CHOP ? CLR_ORANGE : t == TL_BERRY ? CLR_PINK : t == TL_GRASS ? CLR_LIME_GREEN : CLR_BROWN;
               line(sx, sy, sx + TS - 1, sy + TS - 1, c); line(sx + TS - 1, sy, sx, sy + TS - 1, c); }
    }
    for (int i = 0; i < nk_np; i++) {
        int qx = MAPX + (int)(nk_people[i].x * TS), qy = MAPY + (int)(nk_people[i].y * TS);
        rectfill(qx - 1, qy - 1, 3, 3, nk_people[i].shirt); pset(qx, qy - 2, CLR_PEACH);
        if (i == selp) { int px = MAPX + (int)(nk_people[i].x * TS), py = MAPY + (int)(nk_people[i].y * TS); rect(px - 3, py - 5, 7, 9, CLR_WHITE); }
    }
    if (armed >= 0 && on_map()) {   // the drag: white = now, yellow = as orders, red = cancel
        int t = bt_tool(armed), cx = mid(0, wcx(), NK_W - 1), cy = mid(0, wcy(), NK_H - 1);
        int pc = tdrag && tbtn ? CLR_RED : orders_on() ? CLR_YELLOW : CLR_WHITE;
        if (tdrag && TOOL[t].kind != TK_CLICK && TOOL[t].kind != TK_PAINT) {
            int x0 = min(tx0, cx), x1 = max(tx0, cx), y0 = min(ty0, cy), y1 = max(ty0, cy);
            fillp(FILL_CHECKER, -1); rectfill(MAPX + x0 * TS, MAPY + y0 * TS, (x1 - x0 + 1) * TS, (y1 - y0 + 1) * TS, pc); fillp_reset();
            rect(MAPX + x0 * TS, MAPY + y0 * TS, (x1 - x0 + 1) * TS, (y1 - y0 + 1) * TS, pc);
        } else { int s = t == TL_WS ? 2 * TS : TS; rect(MAPX + cx * TS, MAPY + cy * TS, s, s, pc); }
    }
}
static void wrap(const char *s, int x, int y, int w, int col, int *outy) {   // tiny-font word wrap
    char line_[64]; int n = 0, cy = y; const char *p = s;
    font(FONT_TINY);
    while (*p) {
        const char *e = p; while (*e && *e != ' ') e++;
        char word[40]; int wl = (int)(e - p) < 39 ? (int)(e - p) : 39; memcpy(word, p, wl); word[wl] = 0;
        char trial[64]; snprintf(trial, sizeof trial, "%s%s%s", n ? line_ : "", n ? " " : "", word);
        if (n && text_width(trial) > w) { print(line_, x, cy, col); cy += 6; snprintf(line_, sizeof line_, "%s", word); }
        else snprintf(line_, sizeof line_, "%s", trial);
        n = 1; p = *e ? e + 1 : e;
    }
    if (n) { print(line_, x, cy, col); cy += 6; }
    font(FONT_NORMAL); *outy = cy;
}
static void draw_side(void) {
    rectfill(MAPW, MAPY, SCREEN_W - MAPW, MAPH, CLR_BROWNISH_BLACK);
    int y = MAPY + 2;
    print(G()->name, SIDEX, y, CLR_WHITE); y += 10;
    wrap(G()->desc, SIDEX, y, SCREEN_W - SIDEX - 2, CLR_LIGHT_GREY, &y); y += 2;
    font(FONT_TINY);
    if (G()->goal) {
        int g = goal_done();
        print(g == 3 ? "goal: done!" : "goal:", SIDEX, y, g == 3 ? CLR_GREEN : CLR_YELLOW); y += 6;
        if (g < 3) { font(FONT_NORMAL); wrap(G()->goal, SIDEX, y, SCREEN_W - SIDEX - 2, CLR_YELLOW, &y); font(FONT_TINY); }
        y += 2;
    }
    font(FONT_NORMAL); wrap(G()->orders ? "tools make orders, a crew works them" : "tools work now", SIDEX, y, SCREEN_W - SIDEX - 2, CLR_MEDIUM_GREY, &y); font(FONT_TINY);
    if (G()->costs) {
        for (int k = 0; k < S_COUNT; k++) { rectfill(SIDEX, y + 1, 3, 3, S_COL[k]); print(str("%s %d", S_NAME[k], stock[k]), SIDEX + 5, y, CLR_WHITE); y += 6; }
    } else { print("free: nothing costs", SIDEX, y, CLR_MEDIUM_GREY); y += 6; }
    int w, j = jobs(&w);
    if (G()->orders) { print(str("jobs %d", j), SIDEX, y, CLR_BLUE); if (w) print(str("%d waiting", w), SIDEX + 30, y, CLR_RED); y += 8; }
    for (int i = 0; i < 4; i++) if (msgs[i][0]) {
        print(msgs[i], SIDEX, y, i == 0 && msgt > 0 ? CLR_YELLOW : CLR_DARK_GREY);
        y += 6; if (y > MAPY + MAPH - 6) break;
    }
    font(FONT_NORMAL);
}
static void draw_bottom(void) {
    rectfill(0, OPTY - 1, SCREEN_W, SCREEN_H - OPTY + 1, CLR_DARKER_BLUE);
    // the chooser (or the armed tool's name) above the bar
    if (armed >= 0) {
        const char *nm = btn_label(armed, armedDev);
        print(nm, 2, OPTY, CLR_YELLOW);
        int x = 2 + text_width(nm) + 6;
        font(FONT_TINY);
        if (noptl) for (int i = 0; i < noptl; i++) {
            const char *o = TOOL[bt_tool(armed)].opt[optlist[i]]; int ow = text_width(o) + 4;
            if (x + ow > MAPW) { print("..", x, OPTY + 1, CLR_MEDIUM_GREY); break; }
            bool cur = optlist[i] == bt_opt(armed);
            rectfill(x, OPTY, ow, 7, cur ? CLR_TRUE_BLUE : CLR_DARK_BLUE);
            print(o, x + 2, OPTY + 1, cur ? CLR_WHITE : CLR_LIGHT_GREY);
            x += ow + 1;
        } else if (!armedDev && G()->tools[armed].opt >= 0) print(str("(%s)", TOOL[bt_tool(armed)].opt[bt_opt(armed)]), x, OPTY + 1, CLR_LIGHT_GREY);
        print(orders_on() ? "order" : "now", SCREEN_W - 24, OPTY + 1, orders_on() ? CLR_YELLOW : CLR_WHITE);
        font(FONT_NORMAL);
    } else { font(FONT_TINY); print(tab == TAB_PEOPLE ? "click someone to find them" : "pick a tool", 2, OPTY + 1, CLR_MEDIUM_GREY); font(FONT_NORMAL); }
    // the bar
    if (tab == TAB_PEOPLE) {
        for (int i = 0; i < nk_np; i++) { int x = btn_x(i); rectfill(x, BARY, BTN, BTN, CLR_DARK_BLUE); nk_draw_face(i, x + 1, BARY + 1, 16); rect(x, BARY, BTN, BTN, i == selp ? CLR_WHITE : CLR_DARK_GREY); }
    } else {
        for (int i = 0; i < nshown; i++) {
            int k = shown[i], x = btn_x(i); bool dv = tab == TAB_DEV, lock = shown_locked(i), on = armed == k && armedDev == dv;
            rectfill(x, BARY, BTN, BTN, CLR_DARK_BLUE);
            spr(TOOL[bt_tool_of(k, dv)].icon, x + 1, BARY + 1);
            if (lock) {   // B: greyed, what it needs, how far along
                const GameTool *g = &G()->tools[k];
                fillp(FILL_CHECKER, -1); rectfill(x, BARY, BTN, BTN, CLR_BROWNISH_BLACK); fillp_reset();
                font(FONT_TINY); rectfill(x + BTN - 9, BARY + BTN - 7, 9, 7, CLR_BROWNISH_BLACK);
                rectfill(x + BTN - 8, BARY + BTN - 5, 2, 2, S_COL[g->need]); print(str("%d", g->needn), x + BTN - 5, BARY + BTN - 6, CLR_WHITE); font(FONT_NORMAL);
                int pw = (BTN - 2) * min(stock[g->need], g->needn) / g->needn; line(x + 1, BARY + BTN, x + BTN - 2, BARY + BTN, CLR_DARK_GREY); if (pw) line(x + 1, BARY + BTN, x + pw, BARY + BTN, S_COL[g->need]);
            }
            bool fresh = !dv && newt[k] > 0 && ((int)(now() * 4) & 1);
            rect(x, BARY, BTN, BTN, on ? CLR_YELLOW : fresh ? CLR_ORANGE : lock ? CLR_DARKER_GREY : CLR_MEDIUM_GREY);
            if (!dv && newt[k] > 0) { font(FONT_TINY); print("new", x + 1, BARY + 1, CLR_ORANGE); font(FONT_NORMAL); }
            if (i < 9) { font(FONT_TINY); print(str("%d", i + 1), x + 1, BARY + BTN - 6, CLR_MEDIUM_GREY); font(FONT_NORMAL); }
        }
        if (!nshown) { font(FONT_TINY); print(variant == 0 ? "nothing yet: gather some materials first" : "nothing here", 4, BARY + 6, CLR_MEDIUM_GREY); font(FONT_NORMAL); }
    }
    // the tabs (NavKit's play HUD: Huisje / Boompje / Beestje)
    int x = 2;
    font(FONT_TINY);
    for (int t = 0; t < TAB_COUNT; t++) {
        if (t == TAB_DEV && !dev) continue;
        int w = (int)strlen(TAB_NAME[t]) * 4 + 8 + (t == TAB_PEOPLE ? 10 : 0);
        rectfill(x, TABY, w, SCREEN_H - TABY, t == tab ? CLR_TRUE_BLUE : CLR_DARK_BLUE);
        print(t == TAB_PEOPLE ? str("%s (%d)", TAB_NAME[t], nk_np) : TAB_NAME[t], x + 4, TABY + 2, t == TAB_DEV ? CLR_ORANGE : CLR_WHITE);
        if (tabdot[t] && t != tab) circfill(x + w - 3, TABY + 2, 1, CLR_ORANGE);
        x += w + 2;
    }
    print("D: dev", SCREEN_W - 26, TABY + 2, dev ? CLR_ORANGE : CLR_DARK_GREY);
    font(FONT_NORMAL);
}
static void draw_top(void) {
    rectfill(0, 0, SCREEN_W, TOPH, CLR_BROWNISH_BLACK);
    for (int g = 0; g < NGAME; g++) {
        int x = chip_x(g), w = chip_w(g);
        rectfill(x, 1, w, 10, g == game ? CLR_TRUE_BLUE : CLR_DARK_BLUE);
        font(FONT_SMALL); print(GAME[g].name, x + 3, 3, g == game ? CLR_WHITE : CLR_LIGHT_GREY); font(FONT_NORMAL);
    }
    rectfill(VCHIPX, 1, 56, 10, CLR_DARK_PURPLE);
    font(FONT_SMALL); print(variant ? "B: shown" : "A: hidden", VCHIPX + 3, 3, CLR_WHITE); font(FONT_NORMAL);
}
void draw(void) {
    build_bar(); build_opts();   // update() may have armed another tool after building them: never draw last tool's options
    cls(CLR_BLACK);
    draw_world();
    draw_side();
    draw_bottom();
    draw_top();
    if (tip) {
        font(FONT_SMALL);
        int w = text_width(tip) + 6, x = mid(0, mouse_x() + 6, SCREEN_W - w), y = mouse_y() > 100 ? mouse_y() - 12 : mouse_y() + 10;
        rectfill(x, y, w, 9, CLR_BROWNISH_BLACK); rect(x, y, w, 9, CLR_DARK_GREY); print(tip, x + 3, y + 2, CLR_WHITE);
        font(FONT_NORMAL);
    }
    if (armed >= 0 && on_map()) cursor_draw_tint(CUR_CROSS, orders_on() ? CLR_YELLOW : CLR_WHITE);
    else cursor_draw(CUR_ARROW);
}
void init(void) { colorkey(0); start_game(0); }
