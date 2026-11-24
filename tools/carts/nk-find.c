/* de:meta
{
  "slug": "nk-find",
  "title": "NavKit sketch: find anything (one generated palette, three ways in)",
  "status": "active",
  "created": "2026-11-24",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 10 (docs/design/navkit-ui-sketches.md), briefed by navkit-3a; grows nk-dev's / palette. Tables shaped like NavKit's items (city-1999 inventory: hands, back, pockets, litres, kg), settings (src/core/settings.c), console commands (src/ui/console.c) and scenarios; shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "NavKit keeps growing tables (items, ~170 settings, commands, scenarios) and none of them should need hand-made UI. nk-dev's / palette reaches every row, but only if you know a name. Can one GENERATED palette stay discoverable for someone who was never told about / ? Three ways in, switchable: A bare search, B search + a browse tree, C right-click context.",
    "detail": "Every row of every table is one entry with a path (Items/Containers/Backpack, Settings/Simulation/Fire/spread chance, Commands/for a bin/empty bin, World/Bins/by the house/Empty Can), and each variant is just a different view of that one list. A: / or the find button, type to filter (nk-dev). B: opened empty, the same list is a tree with Recent and Pinned on top; typing turns it into search, with synonyms and did-you-mean. C: B plus right-click on a person, bin or place opens the palette filtered to what applies there; hover hints say so. Picking an item makes it a brush: click the ground to drop it, click a person and it goes where it fits (a backpack on the back, a jacket on the body, a can into the backpack, a pocket or a hand). A command that needs a target (empty a bin, heal a person) becomes a brush too. Commands with an ARGUMENT (NavKit's slider-plus-button UI, like spawn N movers) get their control from the argument's spec: a slider for a number, a < chooser > for a list. The value is remembered (Recent says 'spawn movers 5'), + pins it as your own button on screen, and a command brush carries its value on the cursor (x5) with the wheel changing it. The four test tasks are tracked per variant: found or not, how (typed / browsed / right-clicked) and in how many seconds. BUILD NOTES (before play): (1) context costs no UI: a row's context comes from data it already has (a setting's group path, a command's argument type), so a new table row shows up in all three variants untouched. (2) World objects are rows too (a bin's contents, what a person carries), so 'what's in the bin' is a search. (3) A command with an argument is a brush, the same gesture as an item. (5) Tools as rows (NavKit's action registry shape: a path, a hotkey, a gesture, options as arguments): a row ARMS any tool, the option rides on the cursor, left-drag builds, right-drag erases, and the row shows the key so the palette teaches it; a tool pinned with its option is a toolbar button you made. Work tools (chop, mine) mark designations a fake crew works off. (6) Options of any length: a short list is a < chooser > on the row; a long one (the wall's 10 recipes, the workshop's 19 kinds) is a branch of child rows, and every option is findable by search ('kiln', 'plank', 'cob'). While a tool is armed, Tab opens the palette narrowed to its options. So options and NavKit's child actions (its 19 workshop actions under one parent) are the same thing. (7) One tool, two ways: every tool works NOW (the developer's cheat, NavKit's Draw mode) or as an ORDER (a designation the crew works off, NavKit's Work mode); Q flips it. NavKit keeps two copies of every build tool (Draw/Build and Work/Build), here 'wall' is one row. Ordered builds are ghost blueprints the crew builds tile by tile; dig and harvest (mine, chop, berries, grass, roots, sapling) become marks; ordered remove is deconstruct; and dig and harvest get a NOW too. A 'jobs' count sits in the top bar, and in C right-click on an order gives cancel / do it now / do this first. (4) The slider-plus-button is a command with an argument: generated from the spec, remembered, and pinned with its value it becomes a button you made yourself, next to the pinned settings' sliders. Not played yet.",
    "controls": "1 / 2 / 3 or the A B C chips: variant (resets the world) · / or the find button: the palette (type, Up/Down, Enter, Left/Right on a header or a value, + pins, Esc) · click an item row: it becomes a brush, click the ground or a person · right-click: put the brush away (A, B: take the last thing off a person; C: what applies here) · click a person: their card (click a thing on it to take it off) · a tool row (or its key: W wall, F floor, O door, U furniture, K workshop, X remove, G ground, E plants, M mine, C chop, B berries, H grass, J roots, P sapling) arms it: left-drag builds, right-drag undoes, Q flips now / order, 1-9 / R / wheel change its option, Tab lists them all, right-click or its key again puts it away · a command's slider or < chooser >: Left/Right or drag, then run; + pins it (with its value) as a button · a command brush: the wheel changes its number · TASKS chip: the four test tasks and what each variant found"
  },
  "todo": ["the maker prefers B and C over A; scope: find replaces the dev / cheat layer, players get a per-game toolbar", "done: tools as rows with options and hotkeys", "done: long option lists as child rows + Tab on an armed tool", "done: one tool, two ways (now / order), job commands on orders", "next: a person's verbs as context rows; the player toolbar per game mode (always order) is its own sketch"]
}
de:meta */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-find — NavKit UI sketch 10: find anything.
//
// The question (navkit-3a's brief): NavKit grows tables (items, ~170 settings, console commands,
// scenarios, furniture) and nothing should need hand-made UI: a new row must be reachable by itself.
// nk-dev's "/" palette does that for settings + commands, but you must know a name to type it.
// Here every table row (and every world object's contents) is ONE entry with a path; the three
// variants are three views of that list:
//   A  bare palette: / or the find button, type to filter
//   B  + browse: empty = a tree (Recent, Pinned, Items, Settings, Commands, Scenarios, World),
//        typing = search with synonyms and did-you-mean
//   C  + context: right-click a person / bin / place = the palette filtered to what applies there
// Context is DERIVED (a setting's group path, a command's argument type), so it costs no UI work.

#define TS   6
#define TOPH 12
#define BOTH 8
#define MAPX 16
#define MAPY TOPH

// ================================================================= the tables =====================
enum { CAT_FOOD, CAT_DRINK, CAT_CONTAINER, CAT_CLOTHING, CAT_TRASH, CAT_TOOL, CAT_MATERIAL, CAT_COUNT };
static const char *CAT_NAME[CAT_COUNT] = {"Food", "Drink", "Containers", "Clothing", "Trash", "Tools", "Materials"};
enum { AT_BODY, AT_BACK, AT_HAND1, AT_HAND2 };   // worn on the body, on the back, one hand, two hands
static const char *AT_NAME[4] = {"worn", "on the back", "one hand", "two hands"};
typedef struct { const char *name, *syn; int cat, attach; float litres, kg, cap; int col; char glyph; } ItemDef;
static const ItemDef ITEM[] = {
    {"Bread",        "food loaf",            CAT_FOOD, AT_HAND1, 1.0f, 0.5f, 0, CLR_BROWN, 'b'},
    {"Apple",        "fruit food",           CAT_FOOD, AT_HAND1, 0.3f, 0.2f, 0, CLR_RED, 'a'},
    {"Berries",      "fruit food",           CAT_FOOD, AT_HAND1, 0.3f, 0.2f, 0, CLR_DARK_PURPLE, 'e'},
    {"Sandwich",     "food lunch",           CAT_FOOD, AT_HAND1, 0.4f, 0.3f, 0, CLR_PEACH, 's'},
    {"Cheese",       "food",                 CAT_FOOD, AT_HAND1, 0.5f, 0.5f, 0, CLR_YELLOW, 'c'},
    {"Soda",         "can cola pop drink",   CAT_DRINK, AT_HAND1, 0.33f, 0.35f, 0, CLR_RED, 'S'},
    {"Water Bottle", "drink",                CAT_DRINK, AT_HAND1, 1.0f, 1.0f, 0, CLR_BLUE, 'W'},
    {"Beer",         "can drink",            CAT_DRINK, AT_HAND1, 0.33f, 0.35f, 0, CLR_ORANGE, 'B'},
    {"Milk",         "carton drink",         CAT_DRINK, AT_HAND1, 1.0f, 1.0f, 0, CLR_WHITE, 'M'},
    {"Tea Flask",    "thermos drink",        CAT_DRINK, AT_HAND1, 0.5f, 0.6f, 0, CLR_DARK_GREEN, 'T'},
    {"Backpack",     "bag rucksack pack",    CAT_CONTAINER, AT_BACK, 3, 0.8f, 25, CLR_DARK_BROWN, 'P'},
    {"Plastic Bag",  "bag carrier",          CAT_CONTAINER, AT_HAND1, 0.2f, 0.05f, 10, CLR_LIGHT_GREY, 'G'},
    {"Basket",       "bag",                  CAT_CONTAINER, AT_HAND1, 3, 0.6f, 8, CLR_BROWN, 'K'},
    {"Chest",        "box crate trunk",      CAT_CONTAINER, AT_HAND2, 40, 8, 35, CLR_DARK_BROWN, 'C'},
    {"Pocket Jacket","coat pockets",         CAT_CLOTHING, AT_BODY, 2, 1.0f, 1.0f, CLR_DARK_BLUE, 'J'},
    {"Rain Coat",    "coat jacket",          CAT_CLOTHING, AT_BODY, 2, 1.0f, 0.6f, CLR_YELLOW, 'R'},
    {"Sunglasses",   "glasses shades",       CAT_CLOTHING, AT_HAND1, 0.1f, 0.05f, 0, CLR_BROWNISH_BLACK, 'g'},
    {"Empty Can",    "can rubbish litter",   CAT_TRASH, AT_HAND1, 0.33f, 0.02f, 0, CLR_MEDIUM_GREY, 'u'},
    {"Wrapper",      "paper rubbish litter", CAT_TRASH, AT_HAND1, 0.1f, 0.01f, 0, CLR_PINK, 'w'},
    {"Newspaper",    "paper rubbish",        CAT_TRASH, AT_HAND1, 0.5f, 0.3f, 0, CLR_LIGHT_GREY, 'n'},
    {"Apple Core",   "rubbish litter",       CAT_TRASH, AT_HAND1, 0.1f, 0.05f, 0, CLR_BROWN, 'o'},
    {"Bottle Cap",   "rubbish litter",       CAT_TRASH, AT_HAND1, 0.01f, 0.01f, 0, CLR_MEDIUM_GREY, '.'},
    {"Axe",          "chop tool",            CAT_TOOL, AT_HAND1, 2, 1.5f, 0, CLR_LIGHT_GREY, 'X'},
    {"Hammer",       "tool",                 CAT_TOOL, AT_HAND1, 0.5f, 0.8f, 0, CLR_LIGHT_GREY, 'H'},
    {"Flashlight",   "torch lamp light",     CAT_TOOL, AT_HAND1, 0.3f, 0.3f, 0, CLR_YELLOW, 'F'},
    {"Knife",        "tool",                 CAT_TOOL, AT_HAND1, 0.1f, 0.1f, 0, CLR_LIGHT_GREY, 'k'},
    {"Lighter",      "fire matches",         CAT_TOOL, AT_HAND1, 0.05f, 0.05f, 0, CLR_RED, 'l'},
    {"Log",          "wood timber",          CAT_MATERIAL, AT_HAND2, 30, 15, 0, CLR_BROWN, 'L'},
    {"Plank",        "wood board",           CAT_MATERIAL, AT_HAND2, 10, 5, 0, CLR_PEACH, '='},
    {"Stone",        "rock",                 CAT_MATERIAL, AT_HAND1, 1, 2, 0, CLR_MEDIUM_GREY, 'O'},
    {"Rope",         "cord string",          CAT_MATERIAL, AT_HAND1, 1, 1, 0, CLR_LIGHT_PEACH, 'r'},
};
#define NITEM ((int)(sizeof ITEM / sizeof ITEM[0]))
enum { IT_SODA = 5, IT_BACKPACK = 10 };

// settings: NavKit's settings.c shape (group path, name, type, range, default, help) + synonyms
enum { ST_F, ST_B };
typedef struct { const char *group, *name; int type; float lo, hi, def; const char *help, *syn; } SetDef;
static const SetDef SET[] = {
    {"Simulation/Water", "flow rate",          ST_F, 0, 1, 0.5f, "how fast water evens out", "speed"},
    {"Simulation/Water", "evaporation",        ST_F, 0, 0.3f, 0.03f, "depth lost per second", "dry"},
    {"Simulation/Fire",  "spread chance",      ST_F, 0, 3, 0.6f, "how often a fire jumps to a burnable neighbour", "faster speed quicker"},
    {"Simulation/Fire",  "burn rate",          ST_F, 0.02f, 1, 0.15f, "fuel used per second (low = long fires)", "slower longer"},
    {"Simulation/Fire",  "ignite temp",        ST_F, 40, 400, 180, "anything burnable this hot catches fire", "heat"},
    {"Simulation/Fire/Advanced", "wind influence", ST_F, 0, 2, 0.5f, "how much wind fans a fire downwind", ""},
    {"Simulation/Fire/Advanced", "grass fuel",  ST_F, 0, 1, 0.25f, "how long grass burns", ""},
    {"Simulation/Fire/Advanced", "tree fuel",   ST_F, 0, 2, 1.0f, "how long a tree burns", "wood"},
    {"Simulation/Smoke", "amount",             ST_F, 0, 8, 2, "puffs per burning tile per second", ""},
    {"Simulation/Smoke", "life",               ST_F, 0.5f, 8, 3, "seconds a puff lasts", ""},
    {"Simulation/Temperature", "diffusion",    ST_F, 0, 1, 0.25f, "heat shared with neighbours", "warm"},
    {"Simulation/Temperature", "cooling",      ST_F, 0, 1, 0.08f, "pull back toward ambient", "cold"},
    {"Weather", "rain amount",                 ST_F, 0, 1, 0.5f, "how hard it rains when it rains", "storm"},
    {"Weather", "wind strength",               ST_F, 0, 2, 0.6f, "pushes smoke, fans fire", "storm"},
    {"Weather", "wind direction",              ST_F, 0, 359, 45, "degrees, 0 = east", ""},
    {"Weather", "ambient temp",                ST_F, -15, 40, 18, "below 0 water freezes", "cold warm"},
    {"Weather", "seasons",                     ST_B, 0, 1, 1, "seasons turn by themselves", ""},
    {"Entities/Movers", "walk speed",          ST_F, 0.2f, 3, 1, "tiles per second", "fast slow"},
    {"Entities/Movers", "avoid radius",        ST_F, 0, 3, 1, "how far people keep apart", ""},
    {"Entities/Movers/Needs", "hunger rate",   ST_F, 0, 0.1f, 0.01f, "how fast people get hungry", "food eat"},
    {"Entities/Movers/Needs", "thirst rate",   ST_F, 0, 0.1f, 0.015f, "how fast people get thirsty", "drink"},
    {"Entities/Movers/Needs", "energy rate",   ST_F, 0, 0.1f, 0.008f, "how fast people tire", "sleep tired"},
    {"Entities/Movers/Needs", "comfort rate",  ST_F, 0, 0.1f, 0.005f, "how fast people want a chair", ""},
    {"Entities/Movers/Needs", "bladder rate",  ST_F, 0, 0.1f, 0.02f, "how fast people need the toilet", "toilet wc"},
    {"Entities/Movers/Inventory", "hand capacity", ST_F, 1, 30, 15, "kg one hand can carry", "carry"},
    {"Entities/Movers/Inventory", "pocket size",   ST_F, 0.1f, 2, 0.5f, "largest thing a pocket takes (litres)", ""},
    {"Entities/Movers/Inventory", "carry slowdown",ST_F, 0, 1, 0.3f, "how much a full load slows walking", "heavy"},
    {"Entities/Items", "spoil rate",           ST_F, 0, 0.2f, 0.02f, "how fast food goes off", "rot"},
    {"World/Trees", "regrow",                  ST_F, 0, 0.2f, 0.02f, "chance burnt ground turns green", "grow"},
    {"World/Bins", "trash spawn rate",         ST_F, 0, 1, 0.1f, "litter people throw away per minute", "rubbish"},
    {"World/Bins", "bin capacity",             ST_F, 4, 30, 12, "things a bin holds", "rubbish"},
    {"Rendering", "show paths",                ST_B, 0, 1, 0, "draw where people walk", "debug"},
    {"Rendering", "show grid",                 ST_B, 0, 1, 0, "draw the tile grid", "debug"},
    {"Time", "day length",                     ST_F, 60, 1200, 600, "seconds per day", "clock"},
    {"Time", "game speed",                     ST_F, 0, 4, 1, "how fast time runs", "fast slow pause"},
};
#define NSET ((int)(sizeof SET / sizeof SET[0]))
enum { SET_SPREAD = 2, SET_BURN = 3, SET_RAIN = 12, SET_GRID = 32 };
static float setv[NSET];

// commands: NavKit's console shape (name + help), plus the argument type the command takes
enum { TG_NONE, TG_PERSON, TG_BIN, TG_CELL, TG_TOOL };   // (TG_TOOL: only a palette context, Tab on an armed tool)
static const char *TG_GROUP[4] = {"anywhere", "for a person", "for a bin", "for a place"};
// a command's ARGUMENT (NavKit's console: "spawn <n>") is data too: an int range or a list of choices.
// The palette draws the control from it (a slider, a < chooser >), so a new command costs no UI work.
enum { VA_NONE, VA_INT, VA_CHOICE };
static const char *const SEASONS[] = {"spring", "summer", "autumn", "winter"};
typedef struct { const char *name; int arg; const char *help, *syn; int vtype, vlo, vhi, vdef; const char *unit; const char *const *choice; } CmdDef;
static const CmdDef CMD[] = {
    {"rain",            TG_NONE,   "start or stop the rain", "weather storm wet"},
    {"weather storm",   TG_NONE,   "rain and strong wind", "rain wind"},
    {"season",          TG_NONE,   "spring, summer, autumn or winter", "winter summer cold warm snow", VA_CHOICE, 0, 3, 1, "", SEASONS},
    {"clear fire",      TG_NONE,   "put out every fire", "extinguish"},
    {"reset world",     TG_NONE,   "start over", "restart"},
    {"heal",            TG_PERSON, "all needs back to full", "fix"},
    {"send home",       TG_PERSON, "walk to the house", "go"},
    {"drop everything", TG_PERSON, "everything carried falls to the ground", "empty clear"},
    {"empty bin",       TG_BIN,    "the bin men take everything", "clear rubbish trash"},
    {"spawn trash",     TG_BIN,    "things thrown in", "rubbish litter", VA_INT, 1, 10, 3, "things"},
    {"light fire",      TG_CELL,   "set this spot alight", "burn", VA_INT, 0, 4, 0, "radius"},
    {"spawn movers",    TG_CELL,   "new people here", "person people add mover", VA_INT, 1, 10, 3, "people"},
    {"cancel order",    TG_CELL,   "take the order off this tile", "designation remove undo"},
    {"do it now",       TG_CELL,   "the ordered work happens at once", "instant finish cheat"},
    {"do this first",   TG_CELL,   "the crew takes it before the rest", "priority urgent first"},
};
#define NCMD ((int)(sizeof CMD / sizeof CMD[0]))
enum { CMD_RAIN, CMD_STORM, CMD_SEASON, CMD_CLEARFIRE, CMD_RESET, CMD_HEAL, CMD_HOME, CMD_DROP, CMD_EMPTY, CMD_TRASH, CMD_LIGHT, CMD_SPAWN, CMD_CANCEL, CMD_NOW, CMD_FIRST };
static bool job_cmd(int c) { return c == CMD_CANCEL || c == CMD_NOW || c == CMD_FIRST; }
static int cmdv[16];   // each command's argument: the last value used (remembered)
static const char *cmd_val(int c, int v, char *b, int n) {
    if (CMD[c].vtype == VA_CHOICE) return CMD[c].choice[v];
    snprintf(b, n, "%d", v); return b;
}

typedef struct { const char *name, *desc; } ScenDef;
static const ScenDef SCEN[] = {
    {"dollhouse", "two people in a small apartment"},
    {"survival",  "one settler, fog, steered by marks"},
    {"island",    "a raft and what washes up"},
    {"sandbox",   "paint anything"},
    {"city block","a 1999 street with bins and a night shop"},
};
#define NSCEN ((int)(sizeof SCEN / sizeof SCEN[0]))

// a setting's context comes from its group path (no per-row UI work)
static int set_target(int s) {
    if (!strncmp(SET[s].group, "Entities/Movers", 15)) return TG_PERSON;
    if (!strncmp(SET[s].group, "World/Bins", 10)) return TG_BIN;
    if (!strncmp(SET[s].group, "Simulation", 10)) return TG_CELL;
    return TG_NONE;
}

// ================================================================= the world's things =============
enum { L_NONE, L_GROUND, L_HAND, L_BACK, L_BODY, L_IN, L_BIN };
typedef struct { int def, loc, a, b, seq; } Inst;   // a, b: ground x,y / person, hand / container inst / bin
#define MAXI 400
static Inst inst[MAXI];
static int seqn;
typedef struct { const char *name; int x, y; } Bin;
static Bin bins[2] = {{"by the house", 12, 16}, {"by the pond", 26, 14}};
#define NBIN 2
static bool raining;
static float fire[NK_H][NK_W];

static int inst_new(int def, int loc, int a, int b) {
    for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_NONE) { inst[i] = (Inst){def, loc, a, b, ++seqn}; return i; }
    return -1;
}
static void inst_free(int i) {   // and everything inside it
    for (int k = 0; k < MAXI; k++) if (inst[k].loc == L_IN && inst[k].a == i) inst_free(k);
    inst[i].loc = L_NONE;
}
static int holder(int i) {       // the person carrying it (inside containers too), or -1
    for (int g = 0; g < 8 && inst[i].loc == L_IN; g++) i = inst[i].a;
    return (inst[i].loc == L_HAND || inst[i].loc == L_BACK || inst[i].loc == L_BODY) ? inst[i].a : -1;
}
static int slot_of(int p, int loc, int hand) {
    for (int i = 0; i < MAXI; i++) if (inst[i].loc == loc && inst[i].a == p && (loc != L_HAND || inst[i].b == hand)) return i;
    if (loc == L_HAND && hand == 1) { int h0 = slot_of(p, L_HAND, 0); if (h0 >= 0 && ITEM[inst[h0].def].attach == AT_HAND2) return h0; }
    return -1;
}
static float used(int c) { float v = 0; for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_IN && inst[i].a == c) v += ITEM[inst[i].def].litres; return v; }
static float load_kg(int p) { float k = 0; for (int i = 0; i < MAXI; i++) if (inst[i].loc != L_NONE && holder(i) == p) k += ITEM[inst[i].def].kg; return k; }
static bool fits(int c, int def) {
    if (c < 0) return false;
    const ItemDef *C = &ITEM[inst[c].def];
    if (C->cap <= 0) return false;
    if (C->cat == CAT_CLOTHING && ITEM[def].litres > setv[25]) return false;   // pockets: only small things
    return used(c) + ITEM[def].litres <= C->cap + 0.001f;
}
static char msg[96]; static float msgt;
#define SAY(...) (snprintf(msg, sizeof msg, __VA_ARGS__), msgt = 3)

// give a NEW item to person p: where it fits (backpack on the back, jacket on the body, small
// things into the backpack, a held bag, a pocket, else a free hand). Returns the instance or -1.
static int give(int p, int def) {
    const ItemDef *D = &ITEM[def]; const char *who = nk_people[p].name;
    int back = slot_of(p, L_BACK, 0), body = slot_of(p, L_BODY, 0), h0 = slot_of(p, L_HAND, 0), h1 = slot_of(p, L_HAND, 1);
    if (D->attach == AT_BACK) { if (back >= 0) { SAY("%s already has a %s on", who, ITEM[inst[back].def].name); return -1; }
        SAY("%s on %s's back", D->name, who); return inst_new(def, L_BACK, p, 0); }
    if (D->attach == AT_BODY) { if (body >= 0) { SAY("%s already wears a %s", who, ITEM[inst[body].def].name); return -1; }
        SAY("%s wears the %s", who, D->name); return inst_new(def, L_BODY, p, 0); }
    if (D->attach == AT_HAND2) { if (h0 >= 0 || h1 >= 0) { SAY("%s needs both hands free", D->name); return -1; }
        SAY("%s carries the %s in both hands", who, D->name); return inst_new(def, L_HAND, p, 0); }
    if (D->cap > 0) {   // a bag: into a free hand first
        if (h0 < 0) { SAY("%s holds the %s", who, D->name); return inst_new(def, L_HAND, p, 0); }
        if (h1 < 0) { SAY("%s holds the %s", who, D->name); return inst_new(def, L_HAND, p, 1); }
    }
    if (fits(back, def)) { SAY("%s into %s's %s", D->name, who, ITEM[inst[back].def].name); return inst_new(def, L_IN, back, 0); }
    for (int h = 0; h < 2; h++) { int b = h ? h1 : h0; if (b >= 0 && b != (h ? h0 : -2) && fits(b, def)) { SAY("%s into the %s %s holds", D->name, ITEM[inst[b].def].name, who); return inst_new(def, L_IN, b, 0); } }
    if (fits(body, def)) { SAY("%s into %s's pocket", D->name, who); return inst_new(def, L_IN, body, 0); }
    if (h0 < 0) { SAY("%s holds the %s", who, D->name); return inst_new(def, L_HAND, p, 0); }
    if (h1 < 0) { SAY("%s holds the %s", who, D->name); return inst_new(def, L_HAND, p, 1); }
    SAY("no room: %s's hands are full", who); return -1;
}
static void drop(int i, int x, int y) {   // to the ground (a container keeps what's in it)
    if (i < 0) return;
    inst[i].loc = L_GROUND; inst[i].a = x; inst[i].b = y;
    SAY("%s dropped", ITEM[inst[i].def].name);
}
static int person_at_cell(int p, int *x, int *y) { *x = (int)nk_people[p].x; *y = (int)nk_people[p].y; return 1; }
static void take_off(int i) { int p = holder(i), x = 0, y = 0; if (p >= 0) person_at_cell(p, &x, &y); drop(i, x, y); }
static int last_on(int p) { int best = -1; for (int i = 0; i < MAXI; i++) if (inst[i].loc != L_NONE && holder(i) == p && (best < 0 || inst[i].seq > inst[best].seq)) best = i; return best; }

// ================================================================= variants, tasks ================
enum { V_A, V_B, V_C };
static int variant;
static const char *V_NAME[3] = {"A bare palette", "B palette + browse", "C palette + context"};
enum { RT_NONE, RT_TYPED, RT_BROWSED, RT_CONTEXT, RT_DIRECT };
static const char *RT_NAME[5] = {"-", "typed", "browsed", "right-clicked", "clicked"};
#define NTASK 4
static const char *TASK[NTASK] = {"Give Kira a backpack and put a soda in it", "Make fire spread faster", "Find out what's in a bin, then empty it", "Start the rain"};
static int  res[3][NTASK]; static float rest[3][NTASK];
static float vclock;
static bool binSeen[NBIN];
static void task_done(int t, int how) { if (!res[variant][t]) { res[variant][t] = how; rest[variant][t] = vclock; SAY("task %d done (%s)", t + 1, RT_NAME[how]); } }
static void check_backpack(int how) {
    int bp = slot_of(0, L_BACK, 0);
    if (bp < 0 || inst[bp].def != IT_BACKPACK) return;
    for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_IN && inst[i].a == bp && inst[i].def == IT_SODA) { task_done(0, how); return; }
}

// ================================================================= commands =======================
static void bin_trash(int b, int n) { for (int k = 0; k < n; k++) inst_new(17 + rnd(5), L_BIN, b, 0); }
static unsigned char mark[NK_H][NK_W], bopt[NK_H][NK_W], prio[NK_H][NK_W];   // orders: the tool + 1, its option, 'do this first'
typedef struct { int x, y, kind; } Shop;   // a placed workshop (2x2)
static Shop shops[48]; static int nshops;
static void world_reset(void) {
    nk_world_default(5); memset(mark, 0, sizeof mark); memset(prio, 0, sizeof prio); nshops = 0;
    memset(inst, 0, sizeof inst); memset(fire, 0, sizeof fire);
    for (int s = 0; s < NSET; s++) setv[s] = SET[s].def;
    raining = false; seqn = 0;
    bin_trash(0, 3); bin_trash(1, 4);
    inst_new(7, L_GROUND, 22, 18); inst_new(28, L_GROUND, 24, 8);
    for (int y = 3; y <= 8; y++) for (int x = 38; x <= 45; x++) if (nk_get(0, x, y, NKL_PLANT)) { fire[y][x] = 1; goto lit; }
    lit:;
    memset(binSeen, 0, sizeof binSeen);
}
static void tool_do(int t, int x, int y, int o); static bool tool_ok(int t, int x, int y, int o);
static void run_cmd(int c, int target, int tx, int ty, int how) {
    switch (c) {
    case CMD_RAIN: raining = !raining; SAY(raining ? "it rains" : "the rain stops"); if (raining) task_done(3, how); break;
    case CMD_STORM: raining = true; setv[13] = 1.6f; SAY("a storm"); task_done(3, how); break;
    case CMD_SEASON: { static const float amb[4] = {12, 30, 10, -8}; setv[15] = amb[cmdv[c]]; if (cmdv[c] == 1) raining = false; SAY("%s", SEASONS[cmdv[c]]); } break;
    case CMD_CLEARFIRE: memset(fire, 0, sizeof fire); SAY("every fire out"); break;
    case CMD_RESET: world_reset(); SAY("world reset"); break;
    case CMD_HEAL: for (int n = 0; n < NKN_COUNT; n++) nk_people[target].need[n] = 1; SAY("%s healed", nk_people[target].name); break;
    case CMD_HOME: nk_person_order(target, NKG_TILE, 11, 9, -1, 0, "going", "home"); SAY("%s goes home", nk_people[target].name); break;
    case CMD_DROP: for (int i = 0; i < MAXI; i++) if (inst[i].loc != L_NONE && inst[i].loc != L_IN && holder(i) == target) take_off(i); SAY("%s dropped everything", nk_people[target].name); break;
    case CMD_EMPTY: {
        int n = 0; for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_BIN && inst[i].a == target) { inst_free(i); n++; }
        SAY("bin %s emptied (%d things)", bins[target].name, n);
        if (binSeen[target]) task_done(2, how); else SAY("bin emptied (you never looked inside)");
    } break;
    case CMD_CANCEL: if (mark[ty][tx]) { mark[ty][tx] = 0; prio[ty][tx] = 0; SAY("order cancelled"); } else SAY("no order there"); break;
    case CMD_NOW: if (mark[ty][tx]) { int t = mark[ty][tx] - 1; mark[ty][tx] = 0; prio[ty][tx] = 0; if (tool_ok(t, tx, ty, bopt[ty][tx])) tool_do(t, tx, ty, bopt[ty][tx]); SAY("done at once"); } else SAY("no order there"); break;
    case CMD_FIRST: if (mark[ty][tx]) { prio[ty][tx] = 1; SAY("the crew takes it first"); } else SAY("no order there"); break;
    case CMD_TRASH: bin_trash(target, cmdv[c]); SAY("%d things in the bin %s", cmdv[c], bins[target].name); break;
    case CMD_LIGHT: { int r = cmdv[c], n = 0;
        for (int y = ty - r; y <= ty + r; y++) for (int x = tx - r; x <= tx + r; x++)
            if (nk_in(x, y) && (x - tx) * (x - tx) + (y - ty) * (y - ty) <= r * r) { fire[y][x] = 1; n++; }
        SAY("fire lit (%d tiles)", n); } break;
    case CMD_SPAWN: { int want = cmdv[c], got = 0;   // around the spot, nearest first
        for (int r = 0; r <= 4 && got < want; r++) for (int y = ty - r; y <= ty + r && got < want; y++) for (int x = tx - r; x <= tx + r && got < want; x++) {
            if (max(abs(x - tx), abs(y - ty)) != r || !nk_walkable(x, y) || nk_np >= NK_MAXP) continue;
            bool taken = false; for (int i = 0; i < nk_np; i++) taken |= (int)nk_people[i].x == x && (int)nk_people[i].y == y; if (taken) continue;
            NkPerson *p = &nk_people[nk_np]; *p = (NkPerson){0};
            p->name = NK_NAMES[nk_np]; p->shirt = NK_SHIRTS[nk_np % 8]; p->hair = NK_HAIRS[(nk_np * 3) % 4];
            p->x = x + 0.5f; p->y = y + 0.5f; p->goal_need = -1; p->t = 1;
            for (int k = 0; k < NKN_COUNT; k++) { p->need[k] = 0.8f; p->rate[k] = 0.01f; }
            nk_np++; got++;
        }
        if (got < want) SAY("%d arrive (room for %d people in all)", got, NK_MAXP); else SAY("%d arrive", got); } break;
    }
}

// ================================================================= tools ===========================
// NavKit's action registry shape: a tool has a path, a hotkey (barKey), a gesture, and OPTIONS that are its
// arguments (material, recipe, terrain...). A developer arms ANY tool from the palette; a player's toolbar
// (per game mode) would be a curated subset of the same table.
// ONE TOOL, TWO WAYS: a tool happens NOW (the developer's cheat: NavKit's Draw mode) or as an ORDER (a
// designation the crew works off: NavKit's Work mode). NavKit keeps two copies of every build tool
// (Draw/Build and Work/Build); here it is one row with a "how" that Q flips. Dig and harvest get a NOW too.
enum { TK_AREA, TK_FILL, TK_CLICK, TK_PAINT };   // drag an outline / drag a filled area / click / paint while held
// options are a tool's ARGUMENT: any length. Short lists (<= LONGOPT) are a < chooser > on the row; long
// ones are child rows (browse and search them: "workshop kiln", "brick") and Tab opens them while armed.
#define LONGOPT 6
static const char *const O_WALL[] = {"rough stone", "stone blocks", "sandstone", "slate", "log", "plank", "wattle and daub", "cob", "mud brick", "fired brick"};
static const int P_WALL[] = {NKP_STONEWALL, NKP_STONEWALL, NKP_STONEWALL, NKP_STONEWALL, NKP_WOODWALL, NKP_WOODWALL, NKP_WOODWALL, NKP_BRICKWALL, NKP_BRICKWALL, NKP_BRICKWALL};
static const char *const O_FLOOR[] = {"plank", "stone"};          static const int P_FLOOR[] = {NKP_PLANKFLOOR, NKP_STONEFLOOR};
static const char *const O_FURN[] = {"stove", "bed", "chair"};    static const int P_FURN[] = {NKP_STOVE, NKP_BED, NKP_CHAIR};
static const char *const O_GROUND[] = {"grass", "dirt", "sand", "clay", "rock", "water"};
static const int P_GROUND[] = {NKP_GRASS, NKP_DIRT, NKP_SAND, NKP_CLAY, NKP_ROCK, NKP_WATER};
static const char *const O_PLANT[] = {"tree", "bush"};            static const int P_PLANT[] = {NKP_TREE, NKP_BUSH};
static const char *const O_WS[] = {"stonecutter", "sawmill", "kiln", "charcoal pit", "hearth", "drying rack", "rope maker", "carpenter", "campfire",
    "ground fire", "butcher", "compost", "quern", "loom", "tanning rack", "tailor", "mud mixer", "stove", "counter"};   // NavKit's WorkshopType
enum { HW_BOTH, HW_NOW };   // which ways a tool works: now or as an order / only now (painting the world is no job)
typedef struct { const char *name, *path; char key; int kind; const char *help, *syn, *optname; int nopt; const char *const *opt; const int *optp; int hows; } ToolDef;
static const ToolDef TOOL[] = {
    {"wall",            "Build",   'W', TK_AREA,  "a room's outline", "build house room", "recipe", 10, O_WALL, P_WALL, HW_BOTH},
    {"floor",           "Build",   'F', TK_FILL,  "floor an area", "build", "material", 2, O_FLOOR, P_FLOOR, HW_BOTH},
    {"door",            "Build",   'O', TK_CLICK, "put a door in a wall", "build entrance", "", 0, 0, 0, HW_BOTH},
    {"furniture",       "Build",   'U', TK_CLICK, "a stove, bed or chair", "stove bed chair cook sleep sit", "recipe", 3, O_FURN, P_FURN, HW_BOTH},
    {"workshop",        "Build",   'K', TK_CLICK, "a 2x2 workshop", "craft station make", "kind", 19, O_WS, 0, HW_BOTH},
    {"remove",          "Build",   'X', TK_FILL,  "clear what's built or growing (ordered: deconstruct)", "erase delete deconstruct clear demolish", "", 0, 0, 0, HW_BOTH},
    {"ground",          "Paint",   'G', TK_FILL,  "repaint the ground", "terrain soil water pond", "terrain", 6, O_GROUND, P_GROUND, HW_NOW},
    {"plants",          "Paint",   'E', TK_PAINT, "trees or bushes while you hold", "tree bush forest grow", "plant", 2, O_PLANT, P_PLANT, HW_NOW},
    {"mine",            "Dig",     'M', TK_FILL,  "dig out rock, a stone drops", "dig stone quarry rock", "", 0, 0, 0, HW_BOTH},
    {"chop trees",      "Harvest", 'C', TK_FILL,  "fell trees, a log drops", "cut wood axe lumber", "", 0, 0, 0, HW_BOTH},
    {"harvest berries", "Harvest", 'B', TK_FILL,  "pick bushes, berries drop", "food pick gather", "", 0, 0, 0, HW_BOTH},
    {"gather grass",    "Harvest", 'H', TK_FILL,  "cut grass, dirt is left", "hay cut", "", 0, 0, 0, HW_BOTH},
    {"dig roots",       "Harvest", 'J', TK_FILL,  "dig roots out of the soil", "food forage", "", 0, 0, 0, HW_BOTH},
    {"plant sapling",   "Harvest", 'P', TK_FILL,  "a tree grows here", "tree grow forest", "", 0, 0, 0, HW_BOTH},
};
#define NTOOL ((int)(sizeof TOOL / sizeof TOOL[0]))
enum { TL_WALL, TL_FLOOR, TL_DOOR, TL_FURN, TL_WS, TL_REMOVE, TL_GROUND, TL_PLANTS, TL_MINE, TL_CHOP, TL_BERRY, TL_GRASS, TL_ROOTS, TL_PLANT };
static int toolv[NTOOL], toolhow[NTOOL];   // its option, and how: 0 now, 1 as an order
static const char *HOWN[2] = {"now", "order"};
// (mark[y][x] = 1 + the tool ordered there, bopt = its option, prio = "do this first"; declared before world_reset)
static int shop_at(int x, int y) { for (int i = 0; i < nshops; i++) if (x >= shops[i].x && x <= shops[i].x + 1 && y >= shops[i].y && y <= shops[i].y + 1) return i; return -1; }
static bool is_wall(int x, int y) { int b = nk_get(0, x, y, NKL_BUILD); return b == NKP_STONEWALL || b == NKP_WOODWALL || b == NKP_BRICKWALL; }
static bool is_floor(int b) { return b == NKP_PLANKFLOOR || b == NKP_STONEFLOOR; }
static bool tool_ok(int t, int x, int y, int o) {   // can tool t do its thing here?
    (void)o; int b = nk_get(0, x, y, NKL_BUILD), pl = nk_get(0, x, y, NKL_PLANT), g = nk_get(0, x, y, NKL_GROUND);
    switch (t) {
    case TL_WALL:   return (!b || is_floor(b)) && !pl && g != NKP_WATER;
    case TL_FLOOR:  return (!b || is_floor(b)) && g != NKP_WATER;
    case TL_DOOR:   return is_wall(x, y);
    case TL_FURN:   return (!b || is_floor(b)) && !pl && g != NKP_WATER;
    case TL_WS:     for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) if (!nk_walkable(x + i, y + j) || shop_at(x + i, y + j) >= 0 || (nk_in(x + i, y + j) && mark[y + j][x + i])) return false; return true;
    case TL_REMOVE: return b || pl || shop_at(x, y) >= 0;
    case TL_MINE:   return g == NKP_ROCK && !b;
    case TL_CHOP:   return pl == NKP_TREE;
    case TL_BERRY:  return pl == NKP_BUSH;
    case TL_GRASS:  return g == NKP_GRASS && !b && !pl;
    case TL_ROOTS:  return (g == NKP_GRASS || g == NKP_DIRT) && !b && !pl;
    case TL_PLANT:  return (g == NKP_GRASS || g == NKP_DIRT) && !b && !pl && nk_walkable(x, y);
    case TL_PLANTS: return !b && g != NKP_WATER;
    }
    return true;
}
static void tool_do(int t, int x, int y, int o) {   // the tool's result: now, or when the crew works the order
    switch (t) {
    case TL_DOOR:   nk_put(0, x, y, NKP_DOOR); break;
    case TL_WS:     if (nshops < 48) shops[nshops++] = (Shop){x, y, o}; break;
    case TL_REMOVE: { int w = shop_at(x, y); if (w >= 0) shops[w] = shops[--nshops]; else nk_erase(0, x, y); } break;
    case TL_MINE:   nk_set(0, x, y, NKL_GROUND, NKP_DIRT); inst_new(29, L_GROUND, x, y); break;   // a Stone
    case TL_CHOP:   nk_set(0, x, y, NKL_PLANT, NKP_NONE); inst_new(27, L_GROUND, x, y); break;    // a Log
    case TL_BERRY:  inst_new(2, L_GROUND, x, y); break;                                           // Berries; the bush stays
    case TL_GRASS:  case TL_ROOTS: nk_set(0, x, y, NKL_GROUND, NKP_DIRT); break;
    case TL_PLANT:  nk_put(0, x, y, NKP_TREE); break;
    default:        nk_put(0, x, y, TOOL[t].optp[o]);
    }
}
static bool ordering(int t) { return TOOL[t].hows == HW_BOTH && toolhow[t] == 1; }
static void tool_apply(int t, int x, int y, bool erase) {
    if (!nk_in(x, y)) return;
    if (erase) {   // right-drag: an order here is cancelled; a tool working NOW also clears what's built there
        if (mark[y][x]) { mark[y][x] = 0; prio[y][x] = 0; return; }
        if (!ordering(t)) { int w = shop_at(x, y); if (w >= 0) shops[w] = shops[--nshops]; else nk_erase(0, x, y); }
        return;
    }
    int o = toolv[t];
    if (mark[y][x] || !tool_ok(t, x, y, o)) { if (t == TL_WS) SAY("a %s needs 2x2 free ground", O_WS[o]); return; }
    if (ordering(t)) { mark[y][x] = (unsigned char)(t + 1); bopt[y][x] = (unsigned char)o; return; }
    tool_do(t, x, y, o);
    if (t == TL_WS) SAY("a %s", O_WS[o]);
}
static int jobs(void) { int n = 0; for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) n += mark[y][x] != 0; return n; }
static void crew(float d) {   // the fake crew: one order every half second, "do this first" ones first, then nearest the house
    static float acc; acc += d; if (acc < 0.5f) return; acc = 0;
    int bx = -1, by = -1; long bd = 1L << 40;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) {
        long dd = (prio[y][x] ? 0 : 100000) + (x - 13) * (x - 13) + (y - 15) * (y - 15);
        if (dd < bd) { bd = dd; bx = x; by = y; } }
    if (bx < 0) return;
    int t = mark[by][bx] - 1, o = bopt[by][bx];
    mark[by][bx] = 0; prio[by][bx] = 0;
    if (tool_ok(t, bx, by, o)) tool_do(t, bx, by, o);   // (the world may have changed meanwhile)
}

// ================================================================= the palette ====================
// every row of every table as one ENTRY with a path; the views (search, tree, context) all read it
enum { K_HEAD, K_ITEM, K_SET, K_CMD, K_SCEN, K_HELD, K_BINIT, K_MEAN, K_NOTE, K_TOOL };
typedef struct { char path[64]; int kind, idx, val, srch; } Ent;   // srch: only in search results, not in the tree
static Ent ents[MAXI + 128]; static int nents;
typedef struct { int kind, idx, val, depth; char label[44]; char path[64]; int count, open; } Row;
static Row rows[600]; static int nrows;

static bool pal_open; static char query[32]; static int qlen, psel, pscroll;
static int ctx = TG_NONE, ctxi, ctxx, ctxy;   // the palette's context (C): a person, a bin, a cell
static char toggled[96][64]; static int ntog;
typedef struct { int kind, idx, val; } Ref;   // a row remembered (Recent) or pinned: a setting, or a command with its argument
static Ref recent[6]; static int nrecent;
static Ref pins[6]; static int npins;
static int lmx, lmy;
static char mean[24];                         // did-you-mean suggestion

static bool is_toggled(const char *p) { for (int k = 0; k < ntog; k++) if (!strcmp(toggled[k], p)) return true; return false; }
static void toggle(const char *p) {
    for (int k = 0; k < ntog; k++) if (!strcmp(toggled[k], p)) { memmove(toggled[k], toggled[k + 1], (size_t)(ntog - k - 1) * 64); ntog--; return; }
    if (ntog < 96) snprintf(toggled[ntog++], 64, "%s", p);
}
static bool def_open(const char *p) { return (p[0] == '@' && strncmp(p, "@Give", 5) && strncmp(p, "@Put", 4)) || !strcmp(p, "Recent") || !strcmp(p, "Pinned"); }
static bool is_open(const char *p) { return def_open(p) != is_toggled(p); }

static void entv(const char *path, int kind, int idx, int val) { if (nents < (int)(sizeof ents / sizeof ents[0])) { snprintf(ents[nents].path, 64, "%s", path); ents[nents].kind = kind; ents[nents].idx = idx; ents[nents].val = val; ents[nents++].srch = 0; } }
static void ent(const char *path, int kind, int idx) { entv(path, kind, idx, -1); }
static void add_items(const char *base) { char p[64]; for (int i = 0; i < NITEM; i++) { snprintf(p, 64, "%s/%s", base, CAT_NAME[ITEM[i].cat]); ent(p, K_ITEM, i); } }
static void add_held(const char *base, int person) {
    for (int i = 0; i < MAXI; i++) if (inst[i].loc != L_NONE && holder(i) == person) ent(base, K_HELD, i);
}
static void add_bin(const char *base, int b) {
    int n = 0; for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_BIN && inst[i].a == b) { ent(base, K_BINIT, i); n++; }
    if (!n) ent(base, K_NOTE, b);
}
static void build_ents(void) {
    nents = 0; char p[64];
    if (ctx == TG_PERSON) {
        const char *nm = nk_people[ctxi].name;
        snprintf(p, 64, "@On %s", nm); add_held(p, ctxi);
        if (last_on(ctxi) < 0) ent(p, K_NOTE, -1);
        snprintf(p, 64, "@Give %s", nm); add_items(p);
        snprintf(p, 64, "@Settings for people"); for (int s = 0; s < NSET; s++) if (set_target(s) == TG_PERSON) ent(p, K_SET, s);
        snprintf(p, 64, "@Do"); for (int c = 0; c < NCMD; c++) if (CMD[c].arg == TG_PERSON) ent(p, K_CMD, c);
        return;
    }
    if (ctx == TG_BIN) {
        snprintf(p, 64, "@In the bin %s", bins[ctxi].name); add_bin(p, ctxi);
        for (int c = 0; c < NCMD; c++) if (CMD[c].arg == TG_BIN) ent("@Do", K_CMD, c);
        for (int s = 0; s < NSET; s++) if (set_target(s) == TG_BIN) ent("@Settings for bins", K_SET, s);
        return;
    }
    if (ctx == TG_TOOL) {   // Tab while a tool is armed: just its options
        snprintf(p, 64, "@%s", TOOL[ctxi].name); for (int k = 0; k < TOOL[ctxi].nopt; k++) entv(p, K_TOOL, ctxi, k);
        return;
    }
    if (ctx == TG_CELL) {
        if (mark[ctxy][ctxx]) { snprintf(p, 64, "@This order: %s", TOOL[mark[ctxy][ctxx] - 1].name); for (int c = 0; c < NCMD; c++) if (job_cmd(c)) ent(p, K_CMD, c); }
        for (int c = 0; c < NCMD; c++) if (CMD[c].arg == TG_CELL && !job_cmd(c)) ent("@Do here", K_CMD, c);
        for (int s = 0; s < NSET; s++) if (set_target(s) == TG_CELL) ent("@Settings for places", K_SET, s);
        add_items("@Put here");
        return;
    }
    if (variant != V_A) {
        for (int r = 0; r < nrecent; r++) entv("Recent", recent[r].kind, recent[r].idx, recent[r].val);
        for (int k = 0; k < npins; k++) entv("Pinned", pins[k].kind, pins[k].idx, pins[k].val);
    }
    for (int t = 0; t < NTOOL; t++) {
        const ToolDef *T = &TOOL[t];
        if (T->nopt > LONGOPT) { snprintf(p, 64, "Tools/%s/%s", T->path, T->name); for (int k = 0; k < T->nopt; k++) entv(p, K_TOOL, t, k); continue; }   // a branch of its options
        snprintf(p, 64, "Tools/%s", T->path); ent(p, K_TOOL, t);
        for (int k = 0; k < T->nopt; k++) { entv(p, K_TOOL, t, k); ents[nents - 1].srch = 1; }   // "brick" still finds "wall brick"
    }
    add_items("Items");
    for (int s = 0; s < NSET; s++) { snprintf(p, 64, "Settings/%s", SET[s].group); ent(p, K_SET, s); }
    for (int c = 0; c < NCMD; c++) { snprintf(p, 64, "Commands/%s", TG_GROUP[CMD[c].arg]); ent(p, K_CMD, c); }
    for (int s = 0; s < NSCEN; s++) ent("Scenarios", K_SCEN, s);
    for (int b = 0; b < NBIN; b++) { snprintf(p, 64, "World/Bins/%s", bins[b].name); add_bin(p, b); }
    for (int i = 0; i < nk_np; i++) { snprintf(p, 64, "World/People/%s", nk_people[i].name); add_held(p, i); }
}
static const char *ent_label(int kind, int idx, int val, char *buf, int n) {
    if (kind == K_CMD && val >= 0) { char v[12]; snprintf(buf, n, "%s %s", CMD[idx].name, cmd_val(idx, val, v, sizeof v)); return buf; }
    if (kind == K_TOOL) { if (val >= 0 && TOOL[idx].nopt) { snprintf(buf, n, "%s %s", TOOL[idx].name, TOOL[idx].opt[val]); return buf; } return TOOL[idx].name; }
    switch (kind) {
    case K_ITEM: return ITEM[idx].name;
    case K_SET: return SET[idx].name;
    case K_CMD: return CMD[idx].name;
    case K_SCEN: return SCEN[idx].name;
    case K_HELD: { int c = inst[idx].loc == L_IN ? inst[idx].a : -1;
        if (c >= 0) snprintf(buf, n, "%s (in the %s)", ITEM[inst[idx].def].name, ITEM[inst[c].def].name);
        else snprintf(buf, n, "%s (%s)", ITEM[inst[idx].def].name, inst[idx].loc == L_BACK ? "on the back" : inst[idx].loc == L_BODY ? "worn" : "in a hand");
        return buf; }
    case K_BINIT: return ITEM[inst[idx].def].name;
    case K_NOTE: return idx >= -1 && ctx == TG_PERSON ? "(carries nothing)" : "(empty)";
    }
    return "?";
}
// the text a search looks in: the path's words + the label (+ synonyms and help in B and C)
static void ent_text(const Ent *e, char *t, int n) {
    char lb[48]; int k = snprintf(t, n, "%s %s", e->path, ent_label(e->kind, e->idx, e->val, lb, sizeof lb));
    if (variant == V_A) return;
    const char *syn = e->kind == K_ITEM ? ITEM[e->idx].syn : e->kind == K_SET ? SET[e->idx].syn : e->kind == K_CMD ? CMD[e->idx].syn : e->kind == K_SCEN ? SCEN[e->idx].desc : e->kind == K_TOOL ? TOOL[e->idx].syn : "";
    const char *help = e->kind == K_SET ? SET[e->idx].help : e->kind == K_CMD ? CMD[e->idx].help : e->kind == K_TOOL ? TOOL[e->idx].help : "";
    snprintf(t + k, (size_t)(n - k), " %s %s", syn, help);
}
static char lower(char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static bool contains(const char *hay, const char *needle, int n) {
    for (int i = 0; hay[i]; i++) { int k = 0; while (k < n && hay[i + k] && lower(hay[i + k]) == lower(needle[k])) k++; if (k == n) return true; }
    return false;
}
static bool matches(const Ent *e) {
    char t[256]; ent_text(e, t, sizeof t);
    int i = 0;
    while (i < qlen) {
        while (i < qlen && query[i] == ' ') i++;
        int j = i; while (j < qlen && query[j] != ' ') j++;
        if (j > i && !contains(t, query + i, j - i)) return false;
        i = j;
    }
    return true;
}
static int edist(const char *a, int na, const char *b, int nb) {   // Levenshtein, short words
    int d[20][20]; if (na > 19) na = 19; if (nb > 19) nb = 19;
    for (int i = 0; i <= na; i++) d[i][0] = i;
    for (int j = 0; j <= nb; j++) d[0][j] = j;
    for (int i = 1; i <= na; i++) for (int j = 1; j <= nb; j++) {
        int c = lower(a[i - 1]) != lower(b[j - 1]);
        d[i][j] = min(min(d[i - 1][j] + 1, d[i][j - 1] + 1), d[i - 1][j - 1] + c);
    }
    return d[na][nb];
}
static void did_you_mean(void) {     // the nearest word of any label to the typed word
    mean[0] = 0; int best = 3;
    for (int e = 0; e < nents; e++) {
        char lb[48]; const char *l = ent_label(ents[e].kind, ents[e].idx, ents[e].val, lb, sizeof lb);
        for (int i = 0; l[i]; ) {
            while (l[i] == ' ' || l[i] == '(') i++;
            int j = i; while (l[j] && l[j] != ' ' && l[j] != '(' && l[j] != ')') j++;
            if (j - i >= 3) { int d = edist(query, qlen, l + i, j - i); if (d < best && d > 0) { best = d; snprintf(mean, sizeof mean, "%.*s", j - i, l + i); } }
            i = j; if (l[i]) i++;
        }
    }
}
static void add_row(int kind, int idx, int depth, const char *label, const char *path, int count, int open) {
    if (nrows >= 600) return;
    Row *r = &rows[nrows++]; r->kind = kind; r->idx = idx; r->val = -1; r->depth = depth; r->count = count; r->open = open;
    snprintf(r->label, sizeof r->label, "%s", label); snprintf(r->path, sizeof r->path, "%s", path ? path : "");
}
static int nseg(const char *p) { int n = 1; for (int i = 0; p[i]; i++) n += p[i] == '/'; return n; }
static void prefix(const char *p, int d, char *out) { int s = 0, i = 0; for (; p[i]; i++) { if (p[i] == '/' && ++s == d) break; } snprintf(out, 64, "%.*s", i, p); }
static bool visible(const char *p) { char q[64]; int n = nseg(p); for (int d = 1; d <= n; d++) { prefix(p, d, q); if (!is_open(q)) return false; } return true; }
static void build_rows(void) {
    build_ents(); nrows = 0;
    if (qlen || variant == V_A) {            // search (A always: a flat list, as nk-dev)
        for (int e = 0; e < nents; e++) if ((!qlen || matches(&ents[e])) && !(ents[e].srch && !qlen) && strcmp(ents[e].path, "Recent") && strcmp(ents[e].path, "Pinned")) {
            char lb[48]; add_row(ents[e].kind, ents[e].idx, 0, ent_label(ents[e].kind, ents[e].idx, ents[e].val, lb, sizeof lb), ents[e].path, 0, 0); rows[nrows - 1].val = ents[e].val; }
        if (variant != V_A && qlen) {   // forgiving search ranks: the name IS the query, starts with it, has it, then the rest
            int score[600]; for (int k = 0; k < nrows; k++) { const char *l = rows[k].label; int n = (int)strlen(l);
                score[k] = (n == qlen && contains(l, query, qlen)) ? 0 : contains(l, query, qlen) ? (lower(l[0]) == lower(query[0]) ? 1 : 2) : 3; }
            for (int a = 1; a < nrows; a++) for (int b = a; b > 0 && score[b] < score[b - 1]; b--) {   // stable insertion sort
                Row t = rows[b]; rows[b] = rows[b - 1]; rows[b - 1] = t; int u = score[b]; score[b] = score[b - 1]; score[b - 1] = u; }
        }
        if (!nrows && qlen && variant != V_A) { did_you_mean(); if (mean[0]) add_row(K_MEAN, 0, 0, mean, "", 0, 0); }
        return;
    }
    // the tree: a header for every path prefix, the leaves under open ones
    static char done[160][64]; int ndone = 0;
    for (int e = 0; e < nents; e++) {
        if (ents[e].srch) continue;
        const char *p = ents[e].path; int n = nseg(p);
        for (int d = 1; d <= n; d++) {
            char q[64]; prefix(p, d, q);
            bool seen = false; for (int k = 0; k < ndone; k++) if (!strcmp(done[k], q)) { seen = true; break; }
            if (seen) continue;
            if (ndone < 160) snprintf(done[ndone++], 64, "%s", q);
            char par[64]; if (d > 1) prefix(p, d - 1, par);
            if (d > 1 && !visible(par)) continue;
            int cnt = 0; size_t ql = strlen(q);
            for (int k = 0; k < nents; k++) if (!ents[k].srch && !strncmp(ents[k].path, q, ql) && (ents[k].path[ql] == 0 || ents[k].path[ql] == '/') && ents[k].kind != K_NOTE) cnt++;
            const char *lab = strrchr(q, '/'); lab = lab ? lab + 1 : q; if (*lab == '@') lab++;
            add_row(K_HEAD, 0, d - 1, lab, q, cnt, is_open(q));
        }
        if (visible(p)) { char lb[48]; const char *last = strrchr(p, '/'); last = last ? last + 1 : p; if (*last == '@') last++;
                          bool under = ents[e].kind == K_TOOL && ents[e].val >= 0 && !strcmp(last, TOOL[ents[e].idx].name);   // in its own branch: just the option
                          const char *l = under ? TOOL[ents[e].idx].opt[ents[e].val] : ent_label(ents[e].kind, ents[e].idx, ents[e].val, lb, sizeof lb);
                          add_row(ents[e].kind, ents[e].idx, n, l, p, 0, 0); rows[nrows - 1].val = ents[e].val; }
    }
}

// ================================================================= the brush ======================
enum { BR_NONE, BR_ITEM, BR_CMD, BR_TOOL };
static int brush, brushi, brushHow;
static bool tdrag; static int tbtn, tx0, ty0;   // an armed tool's drag (left builds, right erases)
static int selp = -1;   // the person whose card is open
static void open_palette(int c, int i, int x, int y) {
    pal_open = true; qlen = 0; query[0] = 0; psel = pscroll = 0; lmx = mouse_x(); lmy = mouse_y();
    ctx = c; ctxi = i; ctxx = x; ctxy = y;
    if (c == TG_BIN) binSeen[i] = true;
}
static int route(void) { return ctx != TG_NONE ? RT_CONTEXT : qlen ? RT_TYPED : RT_BROWSED; }
static void remember(int kind, int idx, int val) {
    if (variant == V_A) return;
    for (int r = 0; r < nrecent; r++) if (recent[r].kind == kind && recent[r].idx == idx) { memmove(&recent[r], &recent[r + 1], sizeof recent[0] * (size_t)(nrecent - r - 1)); nrecent--; break; }
    memmove(&recent[1], &recent[0], sizeof recent[0] * 5); recent[0] = (Ref){kind, idx, val}; if (nrecent < 6) nrecent++;
}
static int find_pin(int kind, int idx, int val) { for (int k = 0; k < npins; k++) if (pins[k].kind == kind && pins[k].idx == idx && pins[k].val == val) return k; return -1; }
static bool is_pinned(int s) { return find_pin(K_SET, s, -1) >= 0; }
static void toggle_pinv(int kind, int idx, int val) {   // a setting pins as a slider, a command (with its argument) as a button
    int k = find_pin(kind, idx, val);
    if (k >= 0) { memmove(&pins[k], &pins[k + 1], sizeof pins[0] * (size_t)(npins - k - 1)); npins--; return; }
    if (npins < 6) pins[npins++] = (Ref){kind, idx, val}; else SAY("six pins at most");
}
static void toggle_pin(int s) { toggle_pinv(K_SET, s, -1); }
static int cmd_pinval(int c) { return CMD[c].vtype ? cmdv[c] : -1; }
static void set_value(int s, float v, int how) {
    setv[s] = clamp(v, SET[s].lo, SET[s].hi);
    if (s == SET_SPREAD && setv[s] > SET[s].def + 0.01f) task_done(1, how);
}
static void activate(const Row *r) {
    int how = route();
    switch (r->kind) {
    case K_HEAD: toggle(r->path); return;
    case K_MEAN: snprintf(query, sizeof query, "%s", mean); qlen = (int)strlen(query); return;
    case K_NOTE: return;
    case K_ITEM:
        remember(K_ITEM, r->idx, -1);
        if (ctx == TG_PERSON) { give(ctxi, r->idx); check_backpack(how); pal_open = false; return; }
        if (ctx == TG_CELL) { inst_new(r->idx, L_GROUND, ctxx, ctxy); SAY("%s put down", ITEM[r->idx].name); pal_open = false; return; }
        brush = BR_ITEM; brushi = r->idx; brushHow = how; pal_open = false; return;
    case K_SET:
        remember(K_SET, r->idx, -1);
        if (SET[r->idx].type == ST_B) set_value(r->idx, setv[r->idx] > 0.5f ? 0 : 1, how); else toggle_pin(r->idx);
        return;
    case K_CMD:
        if (r->val >= 0) cmdv[r->idx] = r->val;   // a remembered or pinned argument
        remember(K_CMD, r->idx, cmd_pinval(r->idx));
        if (CMD[r->idx].arg == TG_NONE) { run_cmd(r->idx, 0, 0, 0, how); pal_open = false; return; }
        if (ctx == CMD[r->idx].arg) { run_cmd(r->idx, ctxi, ctxx, ctxy, how); pal_open = false; return; }
        brush = BR_CMD; brushi = r->idx; brushHow = how; pal_open = false; return;
    case K_TOOL:
        if (r->val >= 0) toolv[r->idx] = r->val;
        remember(K_TOOL, r->idx, TOOL[r->idx].nopt ? toolv[r->idx] : -1);
        brush = BR_TOOL; brushi = r->idx; brushHow = how; pal_open = false; return;
    case K_SCEN: world_reset(); SAY("scenario '%s' (a fake load: the world resets)", SCEN[r->idx].name); pal_open = false; return;
    case K_HELD: take_off(r->idx); pal_open = false; return;
    case K_BINIT: { int b = inst[r->idx].a; drop(r->idx, bins[b].x, bins[b].y + 1); SAY("%s taken out of the bin", ITEM[inst[r->idx].def].name); pal_open = false; return; }
    }
}

// ================================================================= sim ============================
static float fuel_at(int x, int y) {
    switch (nk_get(0, x, y, NKL_PLANT)) { case NKP_TREE: return setv[7]; case NKP_BUSH: return 0.5f; }
    int b = nk_get(0, x, y, NKL_BUILD); if (b == NKP_WOODWALL || b == NKP_BED || b == NKP_CHAIR || b == NKP_PLANKFLOOR) return 0.5f;
    if (b) return 0;
    return nk_get(0, x, y, NKL_GROUND) == NKP_GRASS ? setv[6] : 0;
}
static void sim(float d) {
    static float acc; acc += d;
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (acc >= 0.1f) {
        acc -= 0.1f;
        for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
            if (fire[y][x] <= 0) continue;
            if (raining && rnd_float() < setv[SET_RAIN] * 0.05f) { fire[y][x] = 0; continue; }
            fire[y][x] -= setv[SET_BURN] * 0.1f;
            for (int k = 0; k < 4; k++) {
                int nx = x + D[k][0], ny = y + D[k][1];
                if (!nk_in(nx, ny) || fire[ny][nx] > 0 || fuel_at(nx, ny) <= 0) continue;
                if (rnd_float() < setv[SET_SPREAD] * 0.1f * 0.2f) fire[ny][nx] = fuel_at(nx, ny);
            }
            if (fire[y][x] <= 0) { fire[y][x] = 0; nk_set(0, x, y, NKL_PLANT, NKP_NONE); if (nk_get(0, x, y, NKL_GROUND) == NKP_GRASS) nk_set(0, x, y, NKL_GROUND, NKP_DIRT); }
        }
    }
}

// ================================================================= helpers ========================
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int wcx(void) { return fdiv(mouse_x() - MAPX, TS); }
static int wcy(void) { return fdiv(mouse_y() - MAPY, TS); }
static bool on_map(void) { int my = mouse_y(); return my >= TOPH && my < SCREEN_H - BOTH && nk_in(wcx(), wcy()); }
static int person_under(void) {
    float mx = (mouse_x() - MAPX) / (float)TS, my = (mouse_y() - MAPY) / (float)TS; int best = -1; float bd = 0.8f;
    for (int i = 0; i < nk_np; i++) { float dx = nk_people[i].x - mx, dy = nk_people[i].y - 0.3f - my, d = dx * dx + dy * dy; if (d < bd * bd) { bd = sqrt(d); best = i; } }
    return best;
}
static int bin_under(void) { for (int b = 0; b < NBIN; b++) if (wcx() == bins[b].x && wcy() == bins[b].y) return b; return -1; }
static int bin_count(int b) { int n = 0; for (int i = 0; i < MAXI; i++) n += inst[i].loc == L_BIN && inst[i].a == b; return n; }
static const char *tip; static char tipbuf[120];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)
static bool tasks_open;
static void set_variant(int v) {
    variant = v; world_reset(); vclock = 0; nrecent = 0; npins = 0; ntog = 0;
    for (int c = 0; c < NCMD; c++) cmdv[c] = CMD[c].vdef;
    memset(toolv, 0, sizeof toolv); memset(toolhow, 0, sizeof toolhow);
    for (int t = 0; t < NTASK; t++) { res[v][t] = 0; rest[v][t] = 0; }
    brush = BR_NONE; selp = -1; pal_open = false; SAY("%s (the world starts over)", V_NAME[v]);
}
// geometry
#define PALX 22
#define PALY 18
#define PALW 276
#define PROWS 13
#define RH 10
static int prow_y(int k) { return PALY + 14 + k * RH; }
#define FINDX (SCREEN_W - 50)
#define TASKX (SCREEN_W - 86)
static int vchip_x(int v) { return 3 + v * 14; }

// the person card: bottom-left over the map
static int CARDX = 2;
#define CARDY 128
#define CARDW 146
#define CARDH 62
typedef struct { int i, x, y; } Chip;
static Chip chips[24]; static int nchips;

void init(void) { colorkey(0); set_variant(V_A); msgt = 0; }

// ================================================================= update =========================
void update(void) {
    int mx = mouse_x(), my = mouse_y();
    bool click = mouse_pressed(MOUSE_LEFT), rclick = mouse_pressed(MOUSE_RIGHT);
    tip = NULL;
    float d = dt();
    vclock += d; if (msgt > 0) msgt -= d;
    nk_people_update(d * setv[34]);
    sim(d * setv[34]);
    crew(d * setv[34]);
#ifdef DE_TRACE
    watch("pal", "open%d ctx%d q[%s] rows%d sel%d", pal_open, ctx, query, nrows, psel);
    watch("brush", "%d %d", brush, brushi);
    { int w = 0, tr = 0; for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) { w += is_wall(x, y); tr += nk_get(0, x, y, NKL_PLANT) == NKP_TREE; } watch("tools", "walls %d jobs %d trees %d opt %d how %d", w, jobs(), tr, brush == BR_TOOL ? toolv[brushi] : -1, brush == BR_TOOL ? toolhow[brushi] : -1); }
    watch("top", "%s | %s | %s", nrows > 0 ? rows[0].label : "", nrows > 1 ? rows[1].label : "", nrows > 2 ? rows[2].label : "");
    watch("tasks", "A %d%d%d%d B %d%d%d%d C %d%d%d%d", res[0][0], res[0][1], res[0][2], res[0][3], res[1][0], res[1][1], res[1][2], res[1][3], res[2][0], res[2][1], res[2][2], res[2][3]);
    watch("kira", "back %d load %.2f", slot_of(0, L_BACK, 0), load_kg(0));
    watch("kirapos", "%d %d", MAPX + (int)(nk_people[0].x * TS), MAPY + (int)(nk_people[0].y * TS) - 1);
    watch("msg", "%s", msgt > 0 ? msg : "");
#endif

    if (pal_open) {
        const char *in = text_input();
        for (int i = 0; in[i]; i++) if (qlen < 30 && in[i] != '/') { query[qlen++] = in[i]; query[qlen] = 0; psel = pscroll = 0; }
#ifdef DE_TRACE
        if (!in[0]) { for (int c = 'A'; c <= 'Z'; c++) if (keyp(c) && qlen < 30) { query[qlen++] = (char)(c + 32); query[qlen] = 0; psel = pscroll = 0; }
                      if (keyp(KEY_SPACE) && qlen < 30) { query[qlen++] = ' '; query[qlen] = 0; } }
#endif
        if (keyp(KEY_BACKSPACE)) { if (qlen) query[--qlen] = 0; else if (ctx != TG_NONE) ctx = TG_NONE; psel = pscroll = 0; }
        build_rows();
        for (int k = 0; k < nrows; k++) if (rows[k].kind == K_BINIT) binSeen[inst[rows[k].idx].a] = true;   // the bin's contents were on show
        if (keyp(KEY_DOWN)) psel = min(psel + 1, nrows - 1);
        if (keyp(KEY_UP)) psel = max(psel - 1, 0);
        psel = mid(0, psel, max(0, nrows - 1));
        if (psel < pscroll) pscroll = psel;
        if (psel >= pscroll + PROWS) pscroll = psel - PROWS + 1;
        if (nrows) {
            Row *r = &rows[psel];
            if (r->kind == K_HEAD && (keyp(KEY_RIGHT) && !r->open)) toggle(r->path);
            else if (r->kind == K_HEAD && (keyp(KEY_LEFT) && r->open)) toggle(r->path);
            else if (r->kind == K_SET && SET[r->idx].type == ST_F && (keyp(KEY_LEFT) || keyp(KEY_RIGHT)))
                set_value(r->idx, setv[r->idx] + (keyp(KEY_RIGHT) ? 1 : -1) * (SET[r->idx].hi - SET[r->idx].lo) / 30, route());
            else if (r->kind == K_CMD && CMD[r->idx].vtype && r->val < 0 && (keyp(KEY_LEFT) || keyp(KEY_RIGHT))) {
                const CmdDef *C = &CMD[r->idx]; int v = cmdv[r->idx] + (keyp(KEY_RIGHT) ? 1 : -1);
                cmdv[r->idx] = C->vtype == VA_CHOICE ? (v + C->vhi + 1) % (C->vhi + 1) : mid(C->vlo, v, C->vhi);
            }
            else if (r->kind == K_TOOL && TOOL[r->idx].nopt && r->val < 0 && (keyp(KEY_LEFT) || keyp(KEY_RIGHT))) {
                int n = TOOL[r->idx].nopt; toolv[r->idx] = (toolv[r->idx] + (keyp(KEY_RIGHT) ? 1 : n - 1)) % n;
            }
            if (keyp(KEY_ENTER)) { Row cp = *r; activate(&cp); }
            if (r->kind == K_TOOL && (keyp('=') || keyp('+'))) toggle_pinv(K_TOOL, r->idx, r->val >= 0 ? r->val : TOOL[r->idx].nopt ? toolv[r->idx] : -1);
            if (r->kind == K_SET && (keyp('=') || keyp('+'))) toggle_pin(r->idx);
            if (r->kind == K_CMD && (keyp('=') || keyp('+'))) toggle_pinv(K_CMD, r->idx, r->val >= 0 ? r->val : cmd_pinval(r->idx));
        }
        if (keyp(KEY_ESCAPE)) pal_open = false;
        bool moved = mx != lmx || my != lmy; lmx = mx; lmy = my;
        static int vdrag = -1, vx0, cdrag = -1, cv0; static float vv0;
        if (vdrag >= 0) { set_value(vdrag, vv0 + (mx - vx0) * (SET[vdrag].hi - SET[vdrag].lo) / 100, route()); if (!mouse_down(MOUSE_LEFT)) vdrag = -1; return; }
        if (cdrag >= 0) { const CmdDef *C = &CMD[cdrag]; cmdv[cdrag] = mid(C->vlo, cv0 + (mx - vx0) * (C->vhi - C->vlo + 1) / 40, C->vhi); if (!mouse_down(MOUSE_LEFT)) cdrag = -1; return; }
        for (int k = 0; k < PROWS && pscroll + k < nrows; k++) {
            int y = prow_y(k);
            if (!point_in_box(mx, my, PALX, y, PALW, RH)) continue;
            if (moved || click) psel = pscroll + k;
            if (click) {
                Row cp = rows[pscroll + k];
                if (cp.kind == K_SET && point_in_box(mx, my, PALX + PALW - 12, y, 12, RH)) toggle_pin(cp.idx);
                else if (cp.kind == K_CMD && point_in_box(mx, my, PALX + PALW - 12, y, 12, RH)) toggle_pinv(K_CMD, cp.idx, cp.val >= 0 ? cp.val : cmd_pinval(cp.idx));
                else if (cp.kind == K_TOOL && point_in_box(mx, my, PALX + PALW - 12, y, 12, RH)) toggle_pinv(K_TOOL, cp.idx, cp.val >= 0 ? cp.val : TOOL[cp.idx].nopt ? toolv[cp.idx] : -1);
                else if (cp.kind == K_TOOL && TOOL[cp.idx].hows == HW_BOTH && mx >= PALX + PALW - 76 && mx < PALX + PALW - 48) toolhow[cp.idx] ^= 1;   // the now / order badge
                else if (cp.kind == K_TOOL && TOOL[cp.idx].nopt && cp.val < 0 && mx >= PALX + 148 && mx < PALX + PALW - 76) toolv[cp.idx] = (toolv[cp.idx] + 1) % TOOL[cp.idx].nopt;
                else if (cp.kind == K_CMD && CMD[cp.idx].vtype && cp.val < 0 && mx >= PALX + 148 && mx < PALX + PALW - 38) {   // the argument's control
                    const CmdDef *C = &CMD[cp.idx];
                    if (C->vtype == VA_CHOICE) cmdv[cp.idx] = (cmdv[cp.idx] + 1) % (C->vhi + 1);
                    else { cdrag = cp.idx; vx0 = mx; cv0 = mid(C->vlo, C->vlo + (mx - (PALX + 148)) * (C->vhi - C->vlo + 1) / 40, C->vhi); cmdv[cp.idx] = cv0; }
                }
                else if (cp.kind == K_SET && SET[cp.idx].type == ST_F && mx >= PALX + 170) { vdrag = cp.idx; vx0 = mx; vv0 = setv[cp.idx]; }
                else activate(&cp);
                return;
            }
        }
        if (mouse_wheel() != 0) pscroll = mid(0, pscroll - (int)mouse_wheel(), max(0, nrows - PROWS));
        if ((click || rclick) && !point_in_box(mx, my, PALX, PALY, PALW, prow_y(PROWS) - PALY + 12)) pal_open = false;
        return;
    }

    // ---- not in the palette
    if (brush == BR_TOOL && TOOL[brushi].nopt) {   // an armed tool's option: 1..n, R or the wheel
        const ToolDef *T = &TOOL[brushi];
        for (int k = 0; k < T->nopt && k < 9; k++) if (keyp('1' + k)) toolv[brushi] = k;
        if (keyp('R') || mouse_wheel() > 0) toolv[brushi] = (toolv[brushi] + 1) % T->nopt;
        if (mouse_wheel() < 0) toolv[brushi] = (toolv[brushi] + T->nopt - 1) % T->nopt;
    } else {
        if (keyp('1')) set_variant(V_A);
        if (keyp('2')) set_variant(V_B);
        if (keyp('3')) set_variant(V_C);
    }
    if (brush == BR_TOOL && TOOL[brushi].nopt && keyp(KEY_TAB)) { open_palette(TG_TOOL, brushi, 0, 0); return; }
    if (brush == BR_TOOL && keyp('Q')) {   // one tool, two ways
        if (TOOL[brushi].hows == HW_BOTH) { toolhow[brushi] ^= 1; SAY("%s: %s", TOOL[brushi].name, toolhow[brushi] ? "as an order (the crew does it)" : "now (at once)"); }
        else SAY("%s only works now (painting the world is no job)", TOOL[brushi].name);
    }
    for (int t = 0; t < NTOOL; t++) if (keyp(TOOL[t].key)) {   // the tool's own key (NavKit's barKey): arm it, again to put it away
        if (brush == BR_TOOL && brushi == t) brush = BR_NONE; else { brush = BR_TOOL; brushi = t; brushHow = RT_DIRECT; }
    }
    if (keyp('/')) { open_palette(TG_NONE, 0, 0, 0); return; }
    if (keyp(KEY_ESCAPE)) { brush = BR_NONE; selp = -1; tasks_open = false; }
    if (keyp('T')) tasks_open = !tasks_open;

    // top bar
    for (int v = 0; v < 3; v++) if (point_in_box(mx, my, vchip_x(v), 1, 12, 10)) { TIP("%s (%d)", V_NAME[v], v + 1); if (click) { set_variant(v); return; } }
    if (point_in_box(mx, my, FINDX, 1, 48, 10)) { TIP("find anything: items, settings, commands, scenarios"); if (click) { open_palette(TG_NONE, 0, 0, 0); return; } }
    if (point_in_box(mx, my, TASKX, 1, 34, 10)) { TIP("the four test tasks"); if (click) { tasks_open = !tasks_open; return; } }
    for (int k = 0; k < npins; k++) {
        int y = TOPH + 2 + k * 9; Ref pk = pins[k];
        if (!point_in_box(mx, my, SCREEN_W - 96, y, 96, 9)) continue;
        if (pk.kind == K_TOOL) {
            TIP("arm %s (%c) | x: unpin", TOOL[pk.idx].name, TOOL[pk.idx].key);
            if (click) { if (mx >= SCREEN_W - 8) { toggle_pinv(pk.kind, pk.idx, pk.val); return; }
                if (pk.val >= 0) toolv[pk.idx] = pk.val;
                brush = BR_TOOL; brushi = pk.idx; brushHow = RT_DIRECT; return; }
            continue;
        }
        if (pk.kind == K_CMD) {
            const CmdDef *C = &CMD[pk.idx];
            TIP("%s%s | x: unpin", C->help, C->arg != TG_NONE ? (C->arg == TG_PERSON ? ", then click a person" : C->arg == TG_BIN ? ", then click a bin" : ", then click a place") : "");
            if (click) { if (mx >= SCREEN_W - 8) { toggle_pinv(pk.kind, pk.idx, pk.val); return; }
                if (pk.val >= 0) cmdv[pk.idx] = pk.val;
                if (C->arg == TG_NONE) run_cmd(pk.idx, 0, 0, 0, RT_DIRECT); else { brush = BR_CMD; brushi = pk.idx; brushHow = RT_DIRECT; }
                return; }
            continue;
        }
        int s = pk.idx;
        TIP("%s: %s", SET[s].group, SET[s].help);
        if (click) { if (mx >= SCREEN_W - 8) toggle_pin(s); else if (SET[s].type == ST_B) set_value(s, setv[s] > 0.5f ? 0 : 1, RT_DIRECT);
                     else set_value(s, SET[s].lo + (mx - (SCREEN_W - 56)) / 44.0f * (SET[s].hi - SET[s].lo), RT_DIRECT); return; }
    }
    // the card: click a thing on it to take it off
    if (selp >= 0 && point_in_box(mx, my, CARDX, CARDY, CARDW, CARDH)) {
        for (int c = 0; c < nchips; c++) if (point_in_box(mx, my, chips[c].x, chips[c].y, 9, 9)) {
            TIP("%s: click to take it off", ITEM[inst[chips[c].i].def].name);
            if (click) { take_off(chips[c].i); return; }
        }
        if (click || rclick) return;
    }

    if (brush == BR_TOOL) {
        const ToolDef *T = &TOOL[brushi];
        int cx = mid(0, wcx(), NK_W - 1), cy = mid(0, wcy(), NK_H - 1);
        if (!tdrag && on_map() && (click || rclick)) { tdrag = true; tbtn = rclick; tx0 = cx; ty0 = cy; }
        if (tdrag) {
            bool held = mouse_down(tbtn ? MOUSE_RIGHT : MOUSE_LEFT);
            if (T->kind == TK_PAINT && !tbtn) tool_apply(brushi, cx, cy, false);
            if (!held) {
                tdrag = false;
                if (tbtn && cx == tx0 && cy == ty0 && T->kind != TK_CLICK) { brush = BR_NONE; return; }   // a plain right-click: put it away
                if (T->kind == TK_CLICK) { if (tbtn && cx == tx0 && cy == ty0 && !nk_get(0, cx, cy, NKL_BUILD) && shop_at(cx, cy) < 0) { brush = BR_NONE; return; } tool_apply(brushi, cx, cy, tbtn); return; }
                if (T->kind == TK_PAINT && !tbtn) return;
                int x0 = min(tx0, cx), x1 = max(tx0, cx), y0 = min(ty0, cy), y1 = max(ty0, cy), n = 0;
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++)
                    if (tbtn || T->kind != TK_AREA || x == x0 || x == x1 || y == y0 || y == y1) { tool_apply(brushi, x, y, tbtn); n++; }
                if (ordering(brushi) && !tbtn) SAY("%d jobs waiting for the crew", jobs());
            }
        }
        return;
    }
    if (!on_map()) return;
    int cx = wcx(), cy = wcy(), p = person_under(), b = bin_under();
    // hover: what's here (C hints at the right-click)
    if (p >= 0) { int n = 0; for (int i = 0; i < MAXI; i++) n += inst[i].loc != L_NONE && holder(i) == p;
        if (variant == V_C) TIP("%s, carrying %d | right-click: things for %s | / for everything", nk_people[p].name, n, nk_people[p].name);
        else TIP("%s, carrying %d", nk_people[p].name, n); }
    else if (b >= 0) { if (variant == V_C) TIP("bin %s (%d things) | right-click: what's in it", bins[b].name, bin_count(b)); else TIP("bin %s (%d things)", bins[b].name, bin_count(b)); }
    else { int g = -1; for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_GROUND && inst[i].a == cx && inst[i].b == cy) g = i;
        if (g >= 0) TIP("%s on the ground", ITEM[inst[g].def].name);
        else if (shop_at(cx, cy) >= 0) TIP("%s (workshop)", O_WS[shops[shop_at(cx, cy)].kind]);
        else if (fire[cy][cx] > 0) TIP("burning%s", variant == V_C ? " | right-click: what you can do here" : "");
        else if (variant == V_C) TIP("%s | right-click: what you can do here", NK_PAINT[nk_top(0, cx, cy)].name); }

    if (brush == BR_ITEM) {
        if (rclick) { brush = BR_NONE; return; }
        if (click) { if (p >= 0) { give(p, brushi); if (p == 0) check_backpack(brushHow); selp = p; }
                     else { inst_new(brushi, L_GROUND, cx, cy); SAY("%s put down", ITEM[brushi].name); } }
        return;
    }
    if (brush == BR_CMD) {
        int a = CMD[brushi].arg; const CmdDef *C = &CMD[brushi];
        if (rclick) { brush = BR_NONE; return; }
        if (C->vtype == VA_INT && mouse_wheel() != 0) cmdv[brushi] = mid(C->vlo, cmdv[brushi] + (mouse_wheel() > 0 ? 1 : -1), C->vhi);
        if (click) {
            if (a == TG_PERSON && p >= 0) { run_cmd(brushi, p, 0, 0, brushHow); brush = BR_NONE; }
            else if (a == TG_BIN && b >= 0) { run_cmd(brushi, b, 0, 0, brushHow); brush = BR_NONE; }
            else if (a == TG_CELL) { run_cmd(brushi, 0, cx, cy, brushHow); brush = BR_NONE; }
            else SAY("click %s", a == TG_PERSON ? "a person" : a == TG_BIN ? "a bin" : "a place");
        }
        return;
    }
    if (click) selp = p;
    if (rclick) {
        if (variant == V_C) {
            if (p >= 0) open_palette(TG_PERSON, p, 0, 0);
            else if (b >= 0) open_palette(TG_BIN, b, 0, 0);
            else open_palette(TG_CELL, 0, cx, cy);
        } else if (p >= 0) { int l = last_on(p); if (l >= 0) take_off(l); else SAY("%s carries nothing", nk_people[p].name); }
    }
}

// ================================================================= draw ===========================
static void item_glyph(int def, int x, int y, int s) {
    rectfill(x, y, s, s, ITEM[def].col);
    rect(x, y, s, s, CLR_BROWNISH_BLACK);
    if (s >= 7) { char g[2] = {ITEM[def].glyph, 0}; font(FONT_TINY); print(g, x + 2, y + 1, ITEM[def].col == CLR_WHITE || ITEM[def].col == CLR_YELLOW || ITEM[def].col == CLR_LIGHT_GREY || ITEM[def].col == CLR_LIGHT_PEACH || ITEM[def].col == CLR_PEACH ? CLR_BROWNISH_BLACK : CLR_WHITE); }
}
static void draw_world(void) {
    nk_draw_level(0, MAPX, MAPY, TS);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (fire[y][x] > 0) {
        int sx = MAPX + x * TS, sy = MAPY + y * TS, f = ((int)(now() * 10) + x * 3 + y) & 1;
        circfill(sx + 3, sy + 3, 2 + f, CLR_DARK_ORANGE); pset(sx + 3, sy + 2 - f, CLR_YELLOW);
    }
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) {   // orders: a blueprint is a ghost, work is a mark
        int t = mark[y][x] - 1, sx = MAPX + x * TS, sy = MAPY + y * TS;
        if (t <= TL_FURN) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, TS, TS, t == TL_WALL ? CLR_LIGHT_GREY : t == TL_FLOOR ? CLR_PEACH : t == TL_DOOR ? CLR_ORANGE : CLR_BROWN); fillp_reset(); rect(sx, sy, TS, TS, CLR_TRUE_BLUE); }
        else if (t == TL_WS) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, 2 * TS, 2 * TS, CLR_BROWN); fillp_reset(); rect(sx, sy, 2 * TS, 2 * TS, CLR_TRUE_BLUE); }
        else {
            int c = t == TL_REMOVE ? CLR_RED : t == TL_MINE ? CLR_LIGHT_GREY : t == TL_CHOP ? CLR_ORANGE : t == TL_BERRY ? CLR_PINK : t == TL_GRASS ? CLR_LIME_GREEN : t == TL_ROOTS ? CLR_BROWN : CLR_GREEN;
            if (t == TL_PLANT) { line(sx + 3, sy + 1, sx + 3, sy + 5, c); line(sx + 1, sy + 3, sx + 5, sy + 3, c); }
            else { line(sx + 1, sy + 1, sx + TS - 2, sy + TS - 2, c); line(sx + TS - 2, sy + 1, sx + 1, sy + TS - 2, c); }
        }
        if (prio[y][x]) pset(sx, sy, CLR_YELLOW);
    }
    for (int i = 0; i < MAXI; i++) if (inst[i].loc == L_GROUND) item_glyph(inst[i].def, MAPX + inst[i].a * TS + 1, MAPY + inst[i].b * TS + 1, 4);
    for (int i = 0; i < nshops; i++) {   // workshops: 2x2, brown, their initial
        int sx = MAPX + shops[i].x * TS, sy = MAPY + shops[i].y * TS;
        rectfill(sx, sy, 2 * TS, 2 * TS, CLR_BROWN); rect(sx, sy, 2 * TS, 2 * TS, CLR_DARK_BROWN);
        char g[2] = {(char)(O_WS[shops[i].kind][0] - 32), 0}; font(FONT_TINY); print(g, sx + 4, sy + 3, CLR_LIGHT_PEACH); font(FONT_NORMAL);
    }
    for (int b = 0; b < NBIN; b++) {   // a green bin with a lid
        int sx = MAPX + bins[b].x * TS, sy = MAPY + bins[b].y * TS;
        rectfill(sx + 1, sy + 1, 5, 5, CLR_DARK_GREEN); rectfill(sx, sy, 7, 2, CLR_GREEN);
    }
    for (int i = 0; i < nk_np; i++) {
        nk_person_draw(i, MAPX, MAPY, TS);
        int px = MAPX + (int)(nk_people[i].x * TS), py = MAPY + (int)(nk_people[i].y * TS);
        int bk = slot_of(i, L_BACK, 0), bd = slot_of(i, L_BODY, 0), h0 = slot_of(i, L_HAND, 0), h1 = slot_of(i, L_HAND, 1);
        if (bd >= 0) rectfill(px - 1, py - 1, 3, 2, ITEM[inst[bd].def].col);
        if (bk >= 0) rectfill(px + 2, py - 2, 2, 3, ITEM[inst[bk].def].col);
        if (h0 >= 0) pset(px - 2, py + 1, ITEM[inst[h0].def].col);
        if (h1 >= 0 && h1 != h0) pset(px + 2, py + 1, ITEM[inst[h1].def].col);
        if (i == selp) rect(px - 3, py - 5, 7, 9, CLR_WHITE);
    }
    if (raining) for (int k = 0; k < 20 + (int)(setv[SET_RAIN] * 40); k++) {
        int x = (k * 53 + (int)(now() * 300)) % SCREEN_W, y = TOPH + (k * 97 + (int)(now() * 400)) % (SCREEN_H - TOPH - BOTH);
        line(x, y, x - 1, y + 3, CLR_BLUE);
    }
    if (brush == BR_TOOL && !pal_open) {   // what the drag will do: white builds, red erases
        int cx = mid(0, wcx(), NK_W - 1), cy = mid(0, wcy(), NK_H - 1);
        if (tdrag && TOOL[brushi].kind != TK_CLICK && !(TOOL[brushi].kind == TK_PAINT && !tbtn)) {
            int x0 = min(tx0, cx), x1 = max(tx0, cx), y0 = min(ty0, cy), y1 = max(ty0, cy);
            int pc = tbtn ? CLR_RED : ordering(brushi) ? CLR_YELLOW : CLR_WHITE;   // white: now, yellow: as an order, red: erase
            fillp(FILL_CHECKER, -1); rectfill(MAPX + x0 * TS, MAPY + y0 * TS, (x1 - x0 + 1) * TS, (y1 - y0 + 1) * TS, pc); fillp_reset();
            rect(MAPX + x0 * TS, MAPY + y0 * TS, (x1 - x0 + 1) * TS, (y1 - y0 + 1) * TS, pc);
        } else if (on_map()) rect(MAPX + cx * TS, MAPY + cy * TS, TS, TS, CLR_WHITE);
    }
    if (setv[SET_GRID] > 0.5f) { fillp(FILL_CHECKER, -1); for (int x = 0; x <= NK_W; x++) line(MAPX + x * TS, MAPY, MAPX + x * TS, MAPY + NK_H * TS, CLR_DARKER_GREY); fillp_reset(); }
}
static void card(void) {
    nchips = 0;
    if (selp < 0 || selp >= nk_np) return;
    NkPerson *p = &nk_people[selp];
    if (MAPX + p->x * TS < SCREEN_W / 2) CARDX = SCREEN_W - CARDW - 2; else if (MAPX + p->x * TS > SCREEN_W / 2 + 20) CARDX = 2;   // away from them
    rectfill(CARDX, CARDY, CARDW, CARDH, CLR_DARKER_BLUE); rect(CARDX, CARDY, CARDW, CARDH, CLR_INDIGO);
    nk_draw_face(selp, CARDX + 2, CARDY + 2, 14);
    font(FONT_SMALL); print(p->name, CARDX + 19, CARDY + 3, CLR_WHITE);
    font(FONT_TINY); print(str("%.1f kg", load_kg(selp)), CARDX + 19, CARDY + 11, CLR_LIGHT_GREY);
    static const char *SL[4] = {"left hand", "right hand", "back", "body"};
    for (int s = 0; s < 4; s++) {
        int y = CARDY + 19 + s * 10, i = s < 2 ? slot_of(selp, L_HAND, s) : slot_of(selp, s == 2 ? L_BACK : L_BODY, 0);
        font(FONT_TINY); print(SL[s], CARDX + 3, y + 2, CLR_DARK_GREY);
        int x = CARDX + 40;
        rect(x, y, 9, 9, CLR_DARKER_GREY);
        if (i < 0) continue;
        item_glyph(inst[i].def, x, y, 9); if (nchips < 24) chips[nchips++] = (Chip){i, x, y};
        const ItemDef *D = &ITEM[inst[i].def];
        if (s == 1 && D->attach == AT_HAND2) { print("(both hands)", x + 12, y + 2, CLR_DARK_GREY); continue; }
        x += 12;
        if (D->cap > 0) {
            font(FONT_TINY); print(str("%.1f/%.0f L", used(i), D->cap), CARDX + CARDW - 32, y + 2, CLR_DARK_GREY);
            for (int k = 0; k < MAXI && x < CARDX + CARDW - 42; k++) if (inst[k].loc == L_IN && inst[k].a == i) {
                item_glyph(inst[k].def, x, y + 1, 7); if (nchips < 24) chips[nchips++] = (Chip){k, x, y + 1}; x += 8; }
        } else { font(FONT_TINY); print(D->name, x, y + 2, CLR_LIGHT_GREY); }
    }
}
static void draw_palette(void) {
    if (!pal_open) return;
    fillp(FILL_CHECKER, -1); rectfill(0, 0, SCREEN_W, SCREEN_H, CLR_BROWNISH_BLACK); fillp_reset();
    int h = prow_y(PROWS) - PALY + 20;
    rectfill(PALX + 3, PALY + 3, PALW, h, CLR_BLACK);
    rectfill(PALX, PALY, PALW, h, CLR_DARKER_BLUE); rect(PALX, PALY, PALW, h, CLR_INDIGO);
    rectfill(PALX + 2, PALY + 2, PALW - 4, 10, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    int x = PALX + 4;
    if (ctx != TG_NONE) {
        const char *on = ctx == TG_PERSON ? nk_people[ctxi].name : ctx == TG_BIN ? "the bin" : ctx == TG_TOOL ? TOOL[ctxi].name : "here";
        x = print(on, x, PALY + 4, CLR_ORANGE) + 3;
    } else x = print("/", x, PALY + 4, CLR_INDIGO) + 3;
    x = print(query, x, PALY + 4, CLR_WHITE);
    if (blink(16)) rectfill(x + 1, PALY + 3, 1, 7, CLR_WHITE);
    if (!qlen) { font(FONT_TINY); print(ctx != TG_NONE ? "type to narrow | Backspace: everything" : variant == V_A ? "type to filter" : "type to search, or browse", x + 6, PALY + 5, CLR_DARK_GREY); }
    font(FONT_TINY); print(str("%d", nrows), PALX + PALW - 14, PALY + 5, CLR_DARK_GREY);
    for (int k = 0; k < PROWS && pscroll + k < nrows; k++) {
        const Row *r = &rows[pscroll + k]; int y = prow_y(k); bool on = pscroll + k == psel;
        if (on) rectfill(PALX + 1, y, PALW - 2, RH, CLR_DARK_BLUE);
        int ix = PALX + 4 + r->depth * 7;
        font(FONT_SMALL);
        switch (r->kind) {
        case K_HEAD:
            print(r->open ? "-" : "+", ix, y + 2, CLR_INDIGO);
            ix = print(r->label, ix + 7, y + 2, CLR_LIGHT_YELLOW);
            font(FONT_TINY); print(str("%d", r->count), ix + 4, y + 3, CLR_DARK_GREY);
            break;
        case K_MEAN: print(str("did you mean '%s'?", r->label), ix, y + 2, CLR_ORANGE); break;
        case K_NOTE: print(r->label, ix, y + 2, CLR_DARK_GREY); break;
        default: {
            int idef = r->kind == K_ITEM ? r->idx : (r->kind == K_HELD || r->kind == K_BINIT) ? inst[r->idx].def : -1;
            if (idef >= 0) { item_glyph(idef, ix, y + 1, 8); ix += 10; }
            else { font(FONT_TINY); print(r->kind == K_SET ? "set" : r->kind == K_CMD ? "cmd" : r->kind == K_TOOL ? "tool" : "scn", ix, y + 3, r->kind == K_CMD ? CLR_ORANGE : r->kind == K_SCEN ? CLR_PINK : r->kind == K_TOOL ? CLR_GREEN : CLR_INDIGO); ix += r->kind == K_TOOL ? 18 : 14; font(FONT_SMALL); }
            print(r->label, ix, y + 2, on ? CLR_WHITE : CLR_LIGHT_GREY);
            if (qlen || variant == V_A) {   // where it lives, faint, on the right (search shows no tree)
                const char *p = r->path; if (*p == '@') p++;
                font(FONT_TINY); int w = text_width(p); if (r->kind != K_SET && r->kind != K_TOOL && !(r->kind == K_CMD && CMD[r->idx].vtype && r->val < 0) && w < 120) print(p, PALX + PALW - (r->kind == K_CMD ? 40 : 6) - w, y + 3, CLR_DARK_GREY);
            }
            if (r->kind == K_SET) {
                int bx = PALX + 170; const SetDef *S = &SET[r->idx];
                if (S->type == ST_F) {
                    float f = (setv[r->idx] - S->lo) / (S->hi - S->lo);
                    rectfill(bx, y + 3, 50, 4, CLR_BROWNISH_BLACK); rectfill(bx, y + 3, (int)(50 * f), 4, on ? CLR_BLUE : CLR_TRUE_BLUE);
                    font(FONT_TINY); print(fabs(setv[r->idx]) >= 10 ? str("%.0f", setv[r->idx]) : str("%.2f", setv[r->idx]), bx + 53, y + 3, CLR_WHITE);
                } else { rectfill(bx, y + 2, 16, 7, setv[r->idx] > 0.5f ? CLR_MEDIUM_GREEN : CLR_DARKER_GREY); font(FONT_TINY); print(setv[r->idx] > 0.5f ? "on" : "off", bx + 2, y + 3, CLR_WHITE); }
                font(FONT_SMALL); print(is_pinned(r->idx) ? "x" : "+", PALX + PALW - 9, y + 2, is_pinned(r->idx) ? CLR_ORANGE : CLR_DARK_GREY);
            }
            if (r->kind == K_TOOL) {   // its option (chooser), its hotkey (the palette teaches it), an arm box, the pin
                const ToolDef *T = &TOOL[r->idx]; int bx = PALX + 148;
                if (T->nopt && r->val < 0) { font(FONT_TINY); print(str("< %s >", T->opt[toolv[r->idx]]), bx, y + 3, CLR_WHITE); }
                font(FONT_TINY); print(str("%c", T->key), PALX + PALW - 46, y + 3, CLR_DARK_GREY);
                if (T->hows == HW_BOTH) print(HOWN[toolhow[r->idx]], PALX + PALW - 74, y + 3, toolhow[r->idx] ? CLR_YELLOW : CLR_LIGHT_GREY);
                int rx = PALX + PALW - 36;
                rectfill(rx, y + 1, 22, 8, on ? CLR_DARK_GREEN : CLR_BROWNISH_BLACK);
                print("arm", rx + 4, y + 3, on ? CLR_WHITE : CLR_GREEN);
                bool pinned = find_pin(K_TOOL, r->idx, r->val >= 0 ? r->val : T->nopt ? toolv[r->idx] : -1) >= 0;
                font(FONT_SMALL); print(pinned ? "x" : "+", PALX + PALW - 9, y + 2, pinned ? CLR_ORANGE : CLR_DARK_GREY);
            }
            if (r->kind == K_CMD) {   // the argument's control (generated from its spec), a run box, the pin
                const CmdDef *C = &CMD[r->idx]; int bx = PALX + 148;
                if (C->vtype == VA_INT && r->val < 0) {
                    float f = (cmdv[r->idx] - C->vlo) / (float)(C->vhi - C->vlo);
                    rectfill(bx, y + 3, 40, 4, CLR_BROWNISH_BLACK); rectfill(bx, y + 3, (int)(40 * f) + 1, 4, on ? CLR_ORANGE : CLR_DARK_ORANGE);
                    font(FONT_TINY); print(str("%d %s", cmdv[r->idx], C->unit), bx + 43, y + 3, CLR_WHITE);
                } else if (C->vtype == VA_CHOICE && r->val < 0) {
                    font(FONT_TINY); print(str("< %s >", C->choice[cmdv[r->idx]]), bx, y + 3, CLR_WHITE);
                }
                int rx = PALX + PALW - 36;
                rectfill(rx, y + 1, 22, 8, on ? CLR_DARK_ORANGE : CLR_BROWNISH_BLACK);
                font(FONT_TINY); print(C->arg == TG_NONE || ctx == C->arg ? "run" : "pick", rx + 3, y + 3, on ? CLR_WHITE : CLR_ORANGE);
                bool pinned = find_pin(K_CMD, r->idx, r->val >= 0 ? r->val : cmd_pinval(r->idx)) >= 0;
                font(FONT_SMALL); print(pinned ? "x" : "+", PALX + PALW - 9, y + 2, pinned ? CLR_ORANGE : CLR_DARK_GREY);
            }
        } }
    }
    // the selected row's help
    font(FONT_TINY);
    int hy = prow_y(PROWS) + 2;
    if (nrows) {
        const Row *r = &rows[psel];
        const char *h = r->kind == K_SET ? SET[r->idx].help : r->kind == K_CMD ? CMD[r->idx].help : r->kind == K_SCEN ? SCEN[r->idx].desc : NULL;
        char b[96];
        if (r->kind == K_ITEM) { snprintf(b, sizeof b, "%s, %s, %.2f L, %.2f kg%s", CAT_NAME[ITEM[r->idx].cat], AT_NAME[ITEM[r->idx].attach], ITEM[r->idx].litres, ITEM[r->idx].kg, ctx == TG_PERSON ? " | Enter: give" : ctx == TG_CELL ? " | Enter: put here" : " | Enter: pick it up as a brush"); h = b; }
        if (r->kind == K_HELD || r->kind == K_BINIT) h = r->kind == K_HELD ? "Enter: take it off" : "Enter: take it out";
        if (r->kind == K_CMD) { const CmdDef *C = &CMD[r->idx];
            snprintf(b, sizeof b, "%s%s", C->help, C->arg != TG_NONE && ctx == TG_NONE ? (C->arg == TG_PERSON ? " | then click a person" : C->arg == TG_BIN ? " | then click a bin" : " | then click a place") : ""); h = b; }
        if (r->kind == K_TOOL) h = TOOL[r->idx].help;
        if (r->kind == K_HEAD) h = r->open ? "Enter / Left: fold" : "Enter / Right: open";
        if (h) print(h, PALX + 4, hy, CLR_LIGHT_YELLOW);
    } else print(qlen ? "nothing matches" : "", PALX + 4, hy, CLR_DARK_GREY);
    if (nrows && rows[psel].kind == K_TOOL) { const ToolDef *T = &TOOL[rows[psel].idx];
        print(T->nopt && rows[psel].val < 0 ? str("Enter or key %c: arm it | Left/Right: %s | +: pin as a button", T->key, T->optname) : str("Enter or key %c: arm it | +: pin as a button", T->key), PALX + 4, hy + 8, CLR_LIGHT_GREY); }
    else if (nrows && rows[psel].kind == K_CMD) print(CMD[rows[psel].idx].vtype && rows[psel].val < 0 ? "Left/Right or drag: how much | Enter: run | +: pin it as your own button" : "Enter: run | +: pin it as your own button", PALX + 4, hy + 8, CLR_LIGHT_GREY);
    else print(str("%d items | %d settings | %d commands | %d scenarios, every row generated", NITEM, NSET, NCMD, NSCEN), PALX + 4, hy + 8, CLR_DARK_GREY);
    font(FONT_NORMAL);
}
static void draw_tasks(void) {
    if (!tasks_open) return;
    int x = 40, y = 24, w = 240, h = 92;
    rectfill(x + 2, y + 2, w, h, CLR_BLACK); rectfill(x, y, w, h, CLR_DARKER_BLUE); rect(x, y, w, h, CLR_INDIGO);
    font(FONT_SMALL); print(str("TASKS  (%s, %.0f s)", V_NAME[variant], vclock), x + 4, y + 3, CLR_WHITE);
    for (int t = 0; t < NTASK; t++) {
        int ty = y + 14 + t * 10; bool ok = res[variant][t] != 0;
        print(ok ? "x" : "-", x + 4, ty, ok ? CLR_GREEN : CLR_DARK_GREY);
        print(str("%d %s", t + 1, TASK[t]), x + 12, ty, ok ? CLR_LIGHT_GREY : CLR_WHITE);
    }
    font(FONT_TINY);
    print("found how, per variant (seconds):", x + 4, y + 58, CLR_DARK_GREY);
    for (int v = 0; v < 3; v++) {
        int ty = y + 66 + v * 8, tx = print(str("%c", 'A' + v), x + 4, ty, v == variant ? CLR_ORANGE : CLR_LIGHT_GREY) + 4;
        for (int t = 0; t < NTASK; t++)
            print(res[v][t] ? str("%d %s %.0f", t + 1, RT_NAME[res[v][t]], rest[v][t]) : str("%d -", t + 1), tx + t * 56, ty, res[v][t] ? CLR_GREEN : CLR_DARK_GREY);
    }
    font(FONT_NORMAL);
}
static void draw_bars(void) {
    int mx = mouse_x(), my = mouse_y();
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    for (int v = 0; v < 3; v++) {
        int x = vchip_x(v); bool on = v == variant;
        rectfill(x, 1, 12, 10, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        print(str("%c", 'A' + v), x + 4, 3, on ? CLR_WHITE : CLR_DARK_GREY);
    }
    print(V_NAME[variant] + 2, 48, 3, CLR_LIGHT_GREY);
    int nd = 0; for (int t = 0; t < NTASK; t++) nd += res[variant][t] != 0;
    { int nj = jobs(); if (nj) { font(FONT_TINY); print(str("%d jobs", nj), TASKX - 30, 4, CLR_YELLOW); font(FONT_SMALL); } }
    rectfill(TASKX, 1, 34, 10, point_in_box(mx, my, TASKX, 1, 34, 10) || tasks_open ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
    print(str("tasks %d", nd), TASKX + 3, 3, nd == NTASK ? CLR_GREEN : CLR_LIGHT_GREY);
    bool fh = point_in_box(mx, my, FINDX, 1, 48, 10);
    rectfill(FINDX, 1, 48, 10, fh ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
    circ(FINDX + 6, 5, 3, CLR_LIGHT_YELLOW); line(FINDX + 8, 8, FINDX + 10, 10, CLR_LIGHT_YELLOW);   // a magnifier
    print("/ find", FINDX + 14, 3, CLR_LIGHT_YELLOW);
    // pins (B, C keep them; A pins too, as nk-dev)
    for (int k = 0; k < npins; k++) {
        int y = TOPH + 2 + k * 9, s = pins[k].idx;
        if (pins[k].kind == K_TOOL) {   // a tool pinned with its option: a toolbar button you made
            bool h = point_in_box(mx, my, SCREEN_W - 96, y, 88, 9), armed = brush == BR_TOOL && brushi == s && (pins[k].val < 0 || toolv[s] == pins[k].val);
            rectfill(SCREEN_W - 96, y, 96, 9, CLR_DARKER_BLUE);
            rectfill(SCREEN_W - 95, y + 1, 86, 7, armed ? CLR_DARK_GREEN : h ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK); rect(SCREEN_W - 95, y + 1, 86, 7, CLR_GREEN);
            char lb[48]; font(FONT_TINY); print(str("%s  %c", ent_label(K_TOOL, s, pins[k].val, lb, sizeof lb), TOOL[s].key), SCREEN_W - 92, y + 2, armed || h ? CLR_WHITE : CLR_GREEN);
            print("x", SCREEN_W - 6, y + 2, CLR_DARK_GREY);
            continue;
        }
        if (pins[k].kind == K_CMD) {   // a command pinned with its argument: your own button
            bool h = point_in_box(mx, my, SCREEN_W - 96, y, 88, 9);
            rectfill(SCREEN_W - 96, y, 96, 9, CLR_DARKER_BLUE);
            rectfill(SCREEN_W - 95, y + 1, 86, 7, h ? CLR_DARK_ORANGE : CLR_BROWNISH_BLACK); rect(SCREEN_W - 95, y + 1, 86, 7, CLR_DARK_ORANGE);
            char lb[48]; font(FONT_TINY); print(ent_label(K_CMD, s, pins[k].val, lb, sizeof lb), SCREEN_W - 92, y + 2, h ? CLR_WHITE : CLR_ORANGE);
            print("x", SCREEN_W - 6, y + 2, CLR_DARK_GREY);
            continue;
        }
        rectfill(SCREEN_W - 96, y, 96, 9, CLR_DARKER_BLUE);
        font(FONT_TINY); print(SET[s].name, SCREEN_W - 94, y + 2, CLR_LIGHT_GREY);
        if (SET[s].type == ST_F) { float f = (setv[s] - SET[s].lo) / (SET[s].hi - SET[s].lo); rectfill(SCREEN_W - 56, y + 3, 44, 3, CLR_BROWNISH_BLACK); rectfill(SCREEN_W - 56, y + 3, (int)(44 * f), 3, CLR_TRUE_BLUE); }
        else print(setv[s] > 0.5f ? "on" : "off", SCREEN_W - 56, y + 2, CLR_WHITE);
        print("x", SCREEN_W - 6, y + 2, CLR_DARK_GREY);
    }
    // bottom: what's under the pointer, the brush, a message
    rectfill(0, SCREEN_H - BOTH, SCREEN_W, BOTH, CLR_DARKER_BLUE);
    font(FONT_TINY);
    if (msgt > 0) print(msg, 3, SCREEN_H - 6, CLR_GREEN);
    else if (tip) print(tip, 3, SCREEN_H - 6, CLR_LIGHT_YELLOW);
    else if (brush == BR_ITEM) print(str("brush: %s | click the ground or a person | right-click: put it away", ITEM[brushi].name), 3, SCREEN_H - 6, CLR_ORANGE);
    else if (brush == BR_TOOL) { const ToolDef *T = &TOOL[brushi];
        const char *how = T->kind == TK_AREA ? "drag an outline" : T->kind == TK_FILL ? "drag an area" : T->kind == TK_PAINT ? "hold to paint" : "click";
        const char *way = T->hows == HW_BOTH ? (ordering(brushi) ? "ORDER (Q: now)" : "NOW (Q: order)") : "now";
        print(T->nopt ? str("%s %s | %s | %s | wheel or Tab: %s | right-drag: undo", T->name, T->opt[toolv[brushi]], way, how, T->optname)
                      : str("%s | %s | %s | right-drag: undo | right-click: put away", T->name, way, how), 3, SCREEN_H - 6, ordering(brushi) ? CLR_YELLOW : CLR_GREEN); }
    else if (brush == BR_CMD) { char v[12], lb[48]; const char *nm = CMD[brushi].vtype ? ent_label(K_CMD, brushi, cmdv[brushi], lb, sizeof lb) : CMD[brushi].name; (void)v;
        print(str("%s: click %s%s | right-click: cancel", nm, CMD[brushi].arg == TG_PERSON ? "a person" : CMD[brushi].arg == TG_BIN ? "a bin" : "a place", CMD[brushi].vtype == VA_INT ? " | wheel: how much" : ""), 3, SCREEN_H - 6, CLR_ORANGE); }
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    draw_world();
    card();
    draw_bars();
    draw_tasks();
    draw_palette();
    if (!pal_open && brush == BR_ITEM && on_map()) { item_glyph(brushi, mouse_x() + 4, mouse_y() + 4, 7); cursor_draw(CUR_ARROW); }
    else if (!pal_open && brush == BR_TOOL && on_map()) {   // the tool and its option ride on the cursor
        const ToolDef *T = &TOOL[brushi]; font(FONT_SMALL);
        print_outline(str("%s%s", T->nopt ? T->opt[toolv[brushi]] : T->name, ordering(brushi) ? " (order)" : ""), mouse_x() + 6, mouse_y() + 4, tdrag && tbtn ? CLR_RED : ordering(brushi) ? CLR_YELLOW : CLR_GREEN, CLR_BROWNISH_BLACK);
        font(FONT_NORMAL); cursor_draw_tint(CUR_CROSS, CLR_WHITE);
    }
    else if (!pal_open && brush == BR_CMD && on_map()) {   // the argument rides on the cursor
        if (CMD[brushi].vtype == VA_INT) { font(FONT_SMALL); print_outline(str("%s%d", brushi == CMD_LIGHT ? "r" : "x", cmdv[brushi]), mouse_x() + 5, mouse_y() + 4, CLR_ORANGE, CLR_BROWNISH_BLACK); font(FONT_NORMAL); }
        cursor_draw_tint(CUR_CROSS, CLR_ORANGE);
    }
    else cursor_draw(CUR_ARROW);
}
