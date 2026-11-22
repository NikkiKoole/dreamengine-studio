/* de:meta
{
  "slug": "nk-dev",
  "title": "NavKit sketch: dev layer (sandbox brushes + one palette)",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 6 (docs/design/navkit-ui-sketches.md), modelled on NavKit's TAB dev sidebar (src/render/ui_panels.c), settings table (src/core/settings.c) and console (src/ui/console.c); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "NavKit's dev UI is ~35 accordion sections over ~166 tunables. Can it be a summonable cheat layer instead: a brush bar, overlay toggles and ONE searchable palette (with pins) for every tunable and command?",
    "detail": "TAB lays the dev layer over the plain game view. Sandbox brushes paint water, fire, heat, cold, smoke, grass, trees, bushes and people into small fake sims (water flows and freezes, fire burns real fuel, spreads, heats and smokes, heat diffuses and ignites). Overlay chips show temperature, paths, needs, chunks and sources. Pause, single-step and speeds sit in the top bar. Every tunable and console command lives in one palette: press / and type ('fire', 'wind', 'clear'), drag a value, Enter to run, + to pin a tunable to the screen while you watch it act. FINDINGS: (1) NavKit's settings table is already a flat list with group paths, so one search palette over it plus the console commands costs almost nothing and replaces ~35 accordion sections. (2) Pins (up to 5) are what the accordion was really used for: the tunable next to its effect. (3) Brushes and overlays as a summonable layer over the plain game view keep dev tools out of the player UI. (4) A list driven by keyboard and mouse must let hover take the selection only on a real mouse move. (5) Played by the maker 2026-11-22: fine.",
    "controls": "TAB dev layer on/off · pick a brush on the left, left-drag to paint, right-drag to remove · Shift + water brush: source (right: drain) · [ ] brush size · / palette: type to filter, Up/Down, Left/Right or drag to change, Enter runs / toggles, + pins · Space pause, . step · WASD / middle-drag pan · hover anything for its raw values"
  }
}
de:meta */
#include <stdio.h>
#include <string.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-dev — NavKit UI sketch 6: the dev / sandbox layer.
//
// In NavKit, TAB opens a left sidebar: ~35 nested accordion sections (Pathfinding, World, Map
// editing, Trees, Entropy, Entities, Movers > Needs/Avoidance/Walls, Simulation > Water/Fire/
// Smoke/Steam/Temperature, each with an "Advanced", Weather & Time, Rendering & Debug ...) drawn
// from a ~166-row settings table, plus a console of commands. Its own redesign doc calls the
// sidebar "too many accordion sections". This sketch tries the other shape:
//   - a BRUSH BAR (sandbox elements), an OVERLAY strip, TIME controls (pause / step / speed),
//   - ONE PALETTE: the settings table is already a flat list with group paths, so search it,
//     and put the console's commands in the same list,
//   - PINS: whatever you are tuning right now stays on screen, next to the effect.
// The fake sims exist only so the tunables visibly do something.

#define TOPH 12
#define BOTH 9
#define BARW 19
#define TS   8

// ---- tunables: the settings table (group path, like NavKit's settings.c) -------------------
static float flow = 0.5f, evap = 0.03f;
static float spread = 0.8f, burn = 0.12f, extinguish = 0.15f, ignite_temp = 180;
static float smoke_amt = 2, smoke_drift = 0.8f, smoke_life = 3;
static float diffuse = 0.25f, cooling = 0.08f, fire_heat = 150;
static float wind_dir = 45, wind = 0.6f, ambient = 18;
static bool  raining;
static float people_time = 1, regrow = 0.02f;

static void cmd_clear_fire(void); static void cmd_clear_water(void); static void cmd_clear_smoke(void);
static void cmd_clear_heat(void); static void cmd_reset(void); static void cmd_spawn3(void);
static void cmd_winter(void); static void cmd_summer(void); static void cmd_storm(void);

enum { TF, TB, TC };
typedef struct { const char *group, *name; int type; float *f; bool *b; float lo, hi; void (*cmd)(void); const char *help; } Tun;
static const Tun TUN[] = {
    {"Simulation/Water", "flow rate",       TF, &flow, 0, 0, 1, 0, "how fast water evens out with its neighbours"},
    {"Simulation/Water", "evaporation",     TF, &evap, 0, 0, 0.3f, 0, "depth lost per second"},
    {"Simulation/Fire",  "spread chance",   TF, &spread, 0, 0, 3, 0, "tries per second to light each burnable neighbour"},
    {"Simulation/Fire",  "burn rate",       TF, &burn, 0, 0.01f, 1, 0, "fuel used per second (low = long fires)"},
    {"Simulation/Fire",  "extinguish depth",TF, &extinguish, 0, 0, 1, 0, "water this deep puts a fire out"},
    {"Simulation/Fire",  "ignite temp",     TF, &ignite_temp, 0, 40, 400, 0, "anything burnable this hot catches fire"},
    {"Simulation/Smoke", "amount",          TF, &smoke_amt, 0, 0, 8, 0, "puffs per burning tile per second"},
    {"Simulation/Smoke", "drift",           TF, &smoke_drift, 0, 0, 3, 0, "how far wind carries smoke"},
    {"Simulation/Smoke", "life",            TF, &smoke_life, 0, 0.5f, 8, 0, "seconds a puff lasts"},
    {"Simulation/Temperature", "diffusion", TF, &diffuse, 0, 0, 1, 0, "heat shared with neighbours"},
    {"Simulation/Temperature", "cooling",   TF, &cooling, 0, 0, 1, 0, "pull back toward the ambient temperature"},
    {"Simulation/Temperature", "fire heat", TF, &fire_heat, 0, 0, 400, 0, "degrees per second a fire adds"},
    {"Weather", "wind direction",    TF, &wind_dir, 0, 0, 359, 0, "degrees, 0 = east, 90 = south"},
    {"Weather", "wind strength",     TF, &wind, 0, 0, 2, 0, "pushes smoke and spreads fire downwind"},
    {"Weather", "ambient temp",      TF, &ambient, 0, -15, 40, 0, "below 0 water freezes"},
    {"Weather", "rain",              TB, 0, &raining, 0, 0, 0, "rain puts water on every open tile"},
    {"Entities/Movers", "time scale",       TF, &people_time, 0, 0, 4, 0, "speeds up walking and needs together"},
    {"World/Trees", "regrow",               TF, &regrow, 0, 0, 0.2f, 0, "chance per second burnt ground turns green"},
    {"Console", "clear fire",   TC, 0, 0, 0, 0, cmd_clear_fire,  "put out every fire"},
    {"Console", "clear water",  TC, 0, 0, 0, 0, cmd_clear_water, "remove all painted water, sources and drains"},
    {"Console", "clear smoke",  TC, 0, 0, 0, 0, cmd_clear_smoke, "remove all smoke"},
    {"Console", "clear heat",   TC, 0, 0, 0, 0, cmd_clear_heat,  "everything back to ambient"},
    {"Console", "spawn 3 movers", TC, 0, 0, 0, 0, cmd_spawn3,    "three more people at the house"},
    {"Console", "season winter",TC, 0, 0, 0, 0, cmd_winter,      "ambient -8, no rain"},
    {"Console", "season summer",TC, 0, 0, 0, 0, cmd_summer,      "ambient 30, dry"},
    {"Console", "weather storm",TC, 0, 0, 0, 0, cmd_storm,       "rain + strong wind"},
    {"Console", "reset world",  TC, 0, 0, 0, 0, cmd_reset,       "start over"},
};
#define NTUN ((int)(sizeof TUN / sizeof TUN[0]))

// ---- the fake sims ------------------------------------------------------------------------------
static float water[NK_H][NK_W], fire[NK_H][NK_W], temp[NK_H][NK_W];
static unsigned char src[NK_H][NK_W];                // 1 = water source, 2 = drain
#define MAXSMOKE 300
typedef struct { float x, y, life, max; } Puff;
static Puff smoke[MAXSMOKE];

static bool wall_at(int x, int y) {
    int b = nk_get(0, x, y, NKL_BUILD);
    return !nk_in(x, y) || b == NKP_STONEWALL || b == NKP_WOODWALL || b == NKP_BRICKWALL;
}
static float fuel_at(int x, int y) {
    switch (nk_get(0, x, y, NKL_PLANT)) { case NKP_TREE: return 1.0f; case NKP_BUSH: return 0.5f; }
    switch (nk_get(0, x, y, NKL_BUILD)) {
    case NKP_WOODWALL: return 0.8f; case NKP_PLANKFLOOR: return 0.5f; case NKP_DOOR: return 0.4f;
    case NKP_BED: return 0.6f; case NKP_CHAIR: return 0.4f;
    case NKP_STONEWALL: case NKP_BRICKWALL: case NKP_STONEFLOOR: case NKP_STOVE: return 0;
    }
    return nk_get(0, x, y, NKL_GROUND) == NKP_GRASS ? 0.25f : 0;
}
static void burn_out(int x, int y) {       // what fire leaves behind
    if (nk_get(0, x, y, NKL_PLANT)) nk_set(0, x, y, NKL_PLANT, NKP_NONE);
    else if (nk_get(0, x, y, NKL_BUILD) && fuel_at(x, y) > 0) nk_set(0, x, y, NKL_BUILD, NKP_NONE);
    if (nk_get(0, x, y, NKL_GROUND) == NKP_GRASS) nk_set(0, x, y, NKL_GROUND, NKP_DIRT);
}
static void puff(float x, float y) {
    for (int k = 0; k < MAXSMOKE; k++) if (smoke[k].life <= 0) { smoke[k] = (Puff){x, y, smoke_life, smoke_life}; return; }
}

#define SIMDT 0.1f
static void sim_tick(void) {
    static float nw[NK_H][NK_W], nt[NK_H][NK_W];
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    float wx = cos_deg(wind_dir) * wind, wy = sin_deg(wind_dir) * wind;
    memcpy(nw, water, sizeof nw); memcpy(nt, temp, sizeof nt);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        // water: even out with open neighbours (frozen water stays put)
        if (water[y][x] > 0.001f && temp[y][x] > 0) {
            for (int k = 0; k < 4; k++) {
                int nx = x + D[k][0], ny = y + D[k][1];
                if (wall_at(nx, ny)) continue;
                float diff = water[y][x] - water[ny][nx];
                if (diff > 0) { float f = diff * flow * 0.25f; nw[y][x] -= f; nw[ny][nx] += f; }
            }
        }
        nw[y][x] -= evap * SIMDT;
        if (raining && !nk_get(0, x, y, NKL_BUILD) && rnd(40) == 0) nw[y][x] += 0.25f;
        // temperature: share with neighbours, relax to ambient
        float avg = 0; int n = 0;
        for (int k = 0; k < 4; k++) { int nx = x + D[k][0], ny = y + D[k][1]; if (nk_in(nx, ny)) { avg += temp[ny][nx]; n++; } }
        if (n) nt[y][x] += (avg / n - temp[y][x]) * diffuse;
        nt[y][x] += (ambient - temp[y][x]) * cooling * SIMDT;
        if (water[y][x] > 0.2f && nt[y][x] > ambient) nt[y][x] -= 40 * SIMDT;   // water cools
    }
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        if (nw[y][x] < 0) nw[y][x] = 0;
        if (nw[y][x] > 1) nw[y][x] = 1;
        if (src[y][x] == 1) nw[y][x] = 1;
        if (src[y][x] == 2 || nk_get(0, x, y, NKL_GROUND) == NKP_WATER) nw[y][x] = 0;   // drains + the pond swallow water
    }
    memcpy(water, nw, sizeof nw); memcpy(temp, nt, sizeof nt);
    // fire
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        if (fire[y][x] <= 0) {
            if (temp[y][x] > ignite_temp && fuel_at(x, y) > 0 && water[y][x] < extinguish) fire[y][x] = fuel_at(x, y);
            if (regrow > 0 && nk_get(0, x, y, NKL_GROUND) == NKP_DIRT && !nk_get(0, x, y, NKL_BUILD) && rnd_float() < regrow * SIMDT * 0.05f)
                nk_set(0, x, y, NKL_GROUND, NKP_GRASS);
            continue;
        }
        if (water[y][x] >= extinguish) { fire[y][x] = 0; continue; }
        fire[y][x] -= burn * SIMDT;
        temp[y][x] += fire_heat * SIMDT;
        if (rnd_float() < smoke_amt * SIMDT) puff(x + 0.5f, y + 0.5f);
        for (int k = 0; k < 4; k++) {
            int nx = x + D[k][0], ny = y + D[k][1];
            if (!nk_in(nx, ny) || fire[ny][nx] > 0 || fuel_at(nx, ny) <= 0 || water[ny][nx] >= extinguish) continue;
            float downwind = 1 + (D[k][0] * wx + D[k][1] * wy);          // wind fans it
            if (rnd_float() < spread * SIMDT * 0.25f * (downwind > 0.1f ? downwind : 0.1f)) fire[ny][nx] = fuel_at(nx, ny);
        }
        if (fire[y][x] <= 0) { fire[y][x] = 0; burn_out(x, y); }
    }
}

static void cmd_clear_fire(void)  { memset(fire, 0, sizeof fire); }
static void cmd_clear_water(void) { memset(water, 0, sizeof water); memset(src, 0, sizeof src); }
static void cmd_clear_smoke(void) { memset(smoke, 0, sizeof smoke); }
static void cmd_clear_heat(void)  { for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) temp[y][x] = ambient; }
static void cmd_winter(void) { ambient = -8; raining = false; }
static void cmd_summer(void) { ambient = 30; raining = false; }
static void cmd_storm(void)  { raining = true; wind = 1.6f; }
static void spawn_person(int x, int y) {
    if (nk_np >= NK_MAXP || !nk_walkable(x, y)) return;
    NkPerson *p = &nk_people[nk_np];
    *p = (NkPerson){0};
    p->name = NK_NAMES[nk_np]; p->shirt = NK_SHIRTS[nk_np % 8]; p->hair = NK_HAIRS[(nk_np * 3) % 4];
    p->x = x + 0.5f; p->y = y + 0.5f; p->goal_need = -1; p->t = 1;
    for (int k = 0; k < NKN_COUNT; k++) { p->need[k] = 0.8f; p->rate[k] = 0.01f; }
    nk_np++;
}
static void cmd_spawn3(void) { for (int k = 0; k < 3; k++) spawn_person(10 + k * 2, 12); }
static void cmd_reset(void) {
    nk_world_default(5);
    memset(water, 0, sizeof water); memset(fire, 0, sizeof fire); memset(src, 0, sizeof src); memset(smoke, 0, sizeof smoke);
    ambient = 18; raining = false;
    cmd_clear_heat();
}

// ---- UI state -----------------------------------------------------------------------------------
static bool dev = true;
enum { BR_NONE = -1, BR_WATER, BR_FIRE, BR_HEAT, BR_COLD, BR_SMOKE, BR_GRASS, BR_TREE, BR_BUSH, BR_MOVER, BR_CLEAR, BR_COUNT };
static const int   BR_ICON[BR_COUNT] = {NKI_DROP, NKI_FIRE, NKI_HEAT, NKI_COLD, NKI_SMOKE, NKI_GRASS, NKI_LEAF, NKI_BERRY, NKI_LIVE, NKI_ERASER};
static const char *BR_NAME[BR_COUNT] = {"water (Shift: source, Shift+right: drain)", "fire", "heat", "cold", "smoke", "grass", "tree", "bush", "spawn a mover", "clear everything"};
static int brush = BR_FIRE, bsize = 1;
enum { OV_TEMP, OV_PATHS, OV_NEEDS, OV_CHUNKS, OV_SOURCES, OV_COUNT };
static const char *OV_NAME[OV_COUNT] = {"temp", "paths", "needs", "chunks", "src"};
static bool ov[OV_COUNT];
static int  speed = 1;  static bool step_once;  static float acc;
static int  camx = -40, camy = TOPH - 16;
static bool panning; static int panmx, panmy, pancx, pancy;
static const char *tip; static char tipbuf[120];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)

// palette
static bool pal_open; static char query[32]; static int qlen, psel, pscroll;
static int  hits[NTUN], nhits;
static int  pins[5], npins;
static int  vdrag = -1, vdrag_x0; static float vdrag_v0;
static int  lmx, lmy;                                   // last mouse pos, so hover only steals the selection on a real move
static void open_palette(void) { pal_open = true; qlen = 0; query[0] = 0; psel = pscroll = 0; lmx = mouse_x(); lmy = mouse_y(); }   // dragging a value (tunable index)

static bool is_pinned(int t) { for (int k = 0; k < npins; k++) if (pins[k] == t) return true; return false; }
static void toggle_pin(int t) {
    for (int k = 0; k < npins; k++) if (pins[k] == t) { for (int j = k; j < npins - 1; j++) pins[j] = pins[j + 1]; npins--; return; }
    if (npins < 5 && TUN[t].type != TC) pins[npins++] = t;
}
static char lower(char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static bool contains(const char *hay, const char *needle, int n) {
    for (int i = 0; hay[i]; i++) {
        int k = 0;
        while (k < n && hay[i + k] && lower(hay[i + k]) == lower(needle[k])) k++;
        if (k == n) return true;
    }
    return false;
}
static void run_filter(void) {        // every space-separated word must appear in "group name"
    nhits = 0;
    for (int t = 0; t < NTUN; t++) {
        char full[80]; snprintf(full, sizeof full, "%s %s", TUN[t].group, TUN[t].name);
        bool ok = true; int i = 0;
        while (i < qlen && ok) {
            while (i < qlen && query[i] == ' ') i++;
            int j = i; while (j < qlen && query[j] != ' ') j++;
            if (j > i && !contains(full, query + i, j - i)) ok = false;
            i = j;
        }
        if (ok) hits[nhits++] = t;
    }
    psel = mid(0, psel, nhits - 1 < 0 ? 0 : nhits - 1);
}
static void nudge(int t, float dir) {
    if (TUN[t].type == TF) *TUN[t].f = clamp(*TUN[t].f + dir * (TUN[t].hi - TUN[t].lo) / 40, TUN[t].lo, TUN[t].hi);
    if (TUN[t].type == TB) *TUN[t].b = !*TUN[t].b;
}
static void activate(int t) {
    if (TUN[t].type == TC) { TUN[t].cmd(); pal_open = false; }
    else if (TUN[t].type == TB) *TUN[t].b = !*TUN[t].b;
    else toggle_pin(t);
}

// palette geometry
#define PALX 30
#define PALY 26
#define PALW 260
#define PROWS 10
static int prow_y(int k) { return PALY + 14 + k * 11; }
// a value bar (float) / switch (bool) at x,y; returns the bar's left x
#define VBW 44
static void value_bar(int t, int x, int y, bool hot) {
    const Tun *u = &TUN[t];
    if (u->type == TF) {
        float f = (*u->f - u->lo) / (u->hi - u->lo);
        rectfill(x, y + 2, VBW, 5, CLR_BROWNISH_BLACK);
        rectfill(x, y + 2, (int)(VBW * f), 5, hot ? CLR_BLUE : CLR_TRUE_BLUE);
        font(FONT_TINY);
        print(*u->f >= 10 || *u->f <= -10 ? str("%.0f", *u->f) : str("%.2f", *u->f), x + VBW + 3, y + 2, CLR_WHITE);
    } else if (u->type == TB) {
        rectfill(x, y + 1, 18, 7, *u->b ? CLR_MEDIUM_GREEN : CLR_DARKER_GREY);
        font(FONT_TINY);
        print(*u->b ? "on" : "off", x + 3, y + 2, CLR_WHITE);
    } else {
        font(FONT_TINY);
        print("Enter: run", x, y + 2, CLR_ORANGE);
    }
    font(FONT_NORMAL);
}

// ---- helpers ------------------------------------------------------------------------------------
static int  fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int  wcx(void) { return fdiv(mouse_x() - camx, TS); }
static int  wcy(void) { return fdiv(mouse_y() - camy, TS); }
static bool on_world(void) {
    int mx = mouse_x(), my = mouse_y();
    if (!dev) return true;
    return mx >= BARW && my >= TOPH && my < SCREEN_H - BOTH;
}
static bool shift(void) { return key(340) || key(344); }
static int  pin_y(int k) { return TOPH + 2 + k * 10; }
#define PINX 206
static int  speed_x(int s) { return 30 + s * 12; }
static int  ov_x(int k) { return 104 + k * 26; }

void init(void) { colorkey(0); cmd_reset(); for (int k = 0; k < OV_COUNT; k++) ov[k] = false; }

static void paint(int cx, int cy, bool remove) {
    int lo = -(bsize - 1), hi = bsize - 1;
    for (int j = lo; j <= hi; j++) for (int i = lo; i <= hi; i++) {
        int x = cx + i, y = cy + j;
        if (!nk_in(x, y) || i * i + j * j > (bsize - 1) * (bsize - 1) + 1) continue;
        float d = dt();
        switch (brush) {
        case BR_WATER:
            if (shift()) { src[y][x] = remove ? 2 : 1; break; }
            water[y][x] = remove ? 0 : clamp(water[y][x] + 3 * d, 0, 1);
            if (remove) src[y][x] = 0;
            break;
        case BR_FIRE:  if (remove) fire[y][x] = 0; else if (fire[y][x] <= 0 && fuel_at(x, y) > 0) fire[y][x] = fuel_at(x, y); break;
        case BR_HEAT:  temp[y][x] += (remove ? -1 : 1) * 400 * d; break;
        case BR_COLD:  temp[y][x] -= (remove ? -1 : 1) * 400 * d; break;
        case BR_SMOKE: if (!remove && rnd(3) == 0) puff(x + rnd_float(), y + rnd_float()); break;
        case BR_GRASS: if (remove) nk_set(0, x, y, NKL_GROUND, NKP_DIRT); else nk_set(0, x, y, NKL_GROUND, NKP_GRASS); break;
        case BR_TREE:  if (remove) nk_set(0, x, y, NKL_PLANT, NKP_NONE); else if (nk_walkable(x, y)) nk_put(0, x, y, NKP_TREE); break;
        case BR_BUSH:  if (remove) nk_set(0, x, y, NKL_PLANT, NKP_NONE); else if (nk_walkable(x, y)) nk_put(0, x, y, NKP_BUSH); break;
        case BR_CLEAR: water[y][x] = 0; fire[y][x] = 0; src[y][x] = 0; temp[y][x] = ambient; break;
        }
    }
}

// ---- update -------------------------------------------------------------------------------------
void update(void) {
    int mx = mouse_x(), my = mouse_y();
    bool click = mouse_pressed(MOUSE_LEFT);
    tip = NULL;

    // time: the sims tick at a fixed 10 Hz of game time
    float d = speed == 0 ? 0 : dt() * (speed == 3 ? 4 : speed);
#ifdef DE_TRACE
    { int nf = 0; for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) nf += fire[y][x] > 0;
      watch("pal", "open%d sel%d pins%d first%d fires%d", pal_open, psel, npins, npins ? pins[0] : -1, nf); }
#endif
    acc += d;
    if (step_once) { acc += SIMDT; d += SIMDT; step_once = false; }
    while (acc >= SIMDT) { sim_tick(); acc -= SIMDT; }
    nk_people_update(d * people_time);
    float wx = cos_deg(wind_dir) * wind * smoke_drift, wy = sin_deg(wind_dir) * wind * smoke_drift;
    for (int k = 0; k < MAXSMOKE; k++) if (smoke[k].life > 0) {
        smoke[k].life -= d; smoke[k].x += (wx + rnd_float_between(-0.3f, 0.3f)) * d; smoke[k].y += (wy - 0.3f + rnd_float_between(-0.3f, 0.3f)) * d;
    }

    // ---- the palette owns the keyboard while it is open
    if (pal_open) {
        const char *in = text_input();
        for (int i = 0; in[i]; i++) if (qlen < 30 && in[i] != '/') { query[qlen++] = in[i]; query[qlen] = 0; }
        if (keyp(KEY_BACKSPACE) && qlen) query[--qlen] = 0;
        run_filter();
        if (keyp(KEY_DOWN)) psel = min(psel + 1, nhits - 1);
        if (keyp(KEY_UP)) psel = max(psel - 1, 0);
        if (psel < pscroll) pscroll = psel;
        if (psel >= pscroll + PROWS) pscroll = psel - PROWS + 1;
        if (nhits) {
            int t = hits[psel];
            if (keyp(KEY_LEFT)) nudge(t, -1);
            if (keyp(KEY_RIGHT)) nudge(t, 1);
            if (keyp(KEY_ENTER)) activate(t);
            if (keyp('=') || (keyp('+'))) toggle_pin(t);
        }
        if (keyp(KEY_ESCAPE)) pal_open = false;
        // the mouse only takes the selection when it MOVES (or clicks), so arrow keys aren't overridden
        bool moved = mx != lmx || my != lmy;
        lmx = mx; lmy = my;
        for (int k = 0; k < PROWS && pscroll + k < nhits; k++) {
            int t = hits[pscroll + k], y = prow_y(k);
            if (!point_in_box(mx, my, PALX, y, PALW, 11)) continue;
            if (moved || click) psel = pscroll + k;
            if (click) {
                if (point_in_box(mx, my, PALX + PALW - 12, y, 12, 11)) toggle_pin(t);
                else if (TUN[t].type == TF && mx >= PALX + 140) { vdrag = t; vdrag_x0 = mx; vdrag_v0 = *TUN[t].f; }
                else activate(t);
                return;
            }
        }
        if (mouse_wheel() != 0) pscroll = mid(0, pscroll - (int)mouse_wheel(), max(0, nhits - PROWS));
        if (click && !point_in_box(mx, my, PALX, PALY, PALW, prow_y(PROWS) - PALY + 10) && vdrag < 0) pal_open = false;
    } else {
        if (keyp(KEY_TAB)) dev = !dev;
        if (dev && (keyp('/') || (key(341) && keyp('K')) || (key(343) && keyp('K')))) { open_palette(); run_filter(); return; }
        if (keyp(KEY_SPACE)) speed = speed ? 0 : 1;
        if (keyp('.')) { speed = 0; step_once = true; }
        if (keyp('[')) bsize = max(1, bsize - 1);
        if (keyp(']')) bsize = min(4, bsize + 1);
        int pan = (int)(200 * dt());
        if (key('A') || key(KEY_LEFT))  camx += pan;
        if (key('D') || key(KEY_RIGHT)) camx -= pan;
        if (key('W') || key(KEY_UP))    camy += pan;
        if (key('S') || key(KEY_DOWN))  camy -= pan;
    }
    camx = mid(SCREEN_W - NK_W * TS - 10, camx, BARW + 10);
    camy = mid(SCREEN_H - NK_H * TS - 10, camy, TOPH + 10);

    // dragging a value (palette row or pin)
    if (vdrag >= 0) {
        const Tun *u = &TUN[vdrag];
        *u->f = clamp(vdrag_v0 + (mx - vdrag_x0) * (u->hi - u->lo) / 120, u->lo, u->hi);
        TIP("%s %s", u->group, u->name);
        if (!mouse_down(MOUSE_LEFT)) vdrag = -1;
        return;
    }
    if (pal_open) return;

    if (!panning && on_world() && mouse_pressed(MOUSE_MIDDLE)) { panning = true; panmx = mx; panmy = my; pancx = camx; pancy = camy; }
    if (panning) { camx = pancx + mx - panmx; camy = pancy + my - panmy; if (!mouse_down(MOUSE_MIDDLE)) panning = false; return; }
    if (!dev) return;

    // ---- top bar, brush bar, pins
    static const char *SPN[4] = {"pause (Space)", "1x", "2x", "4x"};
    for (int s = 0; s < 4; s++) if (point_in_box(mx, my, speed_x(s), 1, 11, 10)) { TIP("%s", SPN[s]); if (click) { speed = s; return; } }
    if (point_in_box(mx, my, 80, 1, 11, 10)) { TIP("step one tick (.)"); if (click) { speed = 0; step_once = true; return; } }
    for (int k = 0; k < OV_COUNT; k++) if (point_in_box(mx, my, ov_x(k), 1, 24, 10)) { TIP("overlay: %s", OV_NAME[k]); if (click) { ov[k] = !ov[k]; return; } }
    if (point_in_box(mx, my, SCREEN_W - 44, 1, 43, 10)) { TIP("every setting + command (/)"); if (click) { open_palette(); run_filter(); return; } }
    for (int b = 0; b < BR_COUNT; b++)
        if (point_in_box(mx, my, 1, TOPH + 1 + b * 17, 17, 16)) { TIP("%s", BR_NAME[b]); if (click) { brush = brush == b ? BR_NONE : b; return; } }
    for (int k = 0; k < npins; k++) {
        int t = pins[k], y = pin_y(k);
        if (!point_in_box(mx, my, PINX, y, SCREEN_W - PINX, 10)) continue;
        TIP("%s: %s", TUN[t].group, TUN[t].help);
        if (click) {
            if (mx >= SCREEN_W - 9) toggle_pin(t);
            else if (TUN[t].type == TB) *TUN[t].b = !*TUN[t].b;
            else { vdrag = t; vdrag_x0 = mx; vdrag_v0 = *TUN[t].f; }
            return;
        }
    }

    // ---- the world
    if (!on_world() || brush == BR_NONE) return;
    int cx = wcx(), cy = wcy();
    if (brush == BR_MOVER) { if (click) spawn_person(cx, cy); return; }
    if (mouse_down(MOUSE_LEFT)) paint(cx, cy, false);
    else if (mouse_down(MOUSE_RIGHT)) paint(cx, cy, true);
}

// ---- draw ---------------------------------------------------------------------------------------
static void draw_world(void) {
    nk_draw_level(0, camx, camy, TS);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        int sx = camx + x * TS, sy = camy + y * TS;
        if (sx < -TS || sy < -TS || sx > SCREEN_W || sy > SCREEN_H) continue;
        float w = water[y][x];
        if (w > 0.03f) {
            bool ice = temp[y][x] <= 0;
            fillp(w < 0.25f ? 0x8421 : w < 0.6f ? FILL_CHECKER : FILL_SOLID, -1);   // deeper = denser
            rectfill(sx, sy, TS, TS, ice ? CLR_LIGHT_GREY : CLR_BLUE);
            fillp_reset();
            if (ice && w > 0.2f) pset(sx + 2, sy + 2, CLR_WHITE);
        }
        if (fire[y][x] > 0) {
            int f = ((int)(now() * 10) + x * 3 + y) & 3;
            circfill(sx + TS / 2, sy + TS / 2 + 1, 2 + (f & 1), CLR_DARK_ORANGE);
            circfill(sx + TS / 2, sy + TS / 2 - (f >> 1), 1, CLR_YELLOW);
        }
        if (dev && ov[OV_TEMP]) {
            float t = temp[y][x];
            if (t < 5 || t > 30) {
                fillp((t - 18 > 60 || t - 18 < -60) ? FILL_CHECKER : 0x8421, -1);
                rectfill(sx, sy, TS, TS, t < 5 ? CLR_BLUE : t > 120 ? CLR_RED : CLR_ORANGE);
                fillp_reset();
            }
        }
        if (dev && ov[OV_SOURCES] && src[y][x]) {
            rect(sx, sy, TS, TS, src[y][x] == 1 ? CLR_BLUE : CLR_DARK_PURPLE);
            print(src[y][x] == 1 ? "+" : "-", sx + 1, sy, CLR_WHITE);
        }
    }
    for (int i = 0; i < nk_np; i++) {
        NkPerson *p = &nk_people[i];
        if (dev && ov[OV_PATHS] && p->state == NKS_WALK) {
            int px = camx + (int)(p->x * TS), py = camy + (int)(p->y * TS);
            for (int k = p->pi; k < p->plen; k++) {
                int c = p->path[k], qx = camx + (c % NK_W) * TS + TS / 2, qy = camy + (c / NK_W) * TS + TS / 2;
                line(px, py, qx, qy, p->shirt); px = qx; py = qy;
            }
        }
        nk_person_draw(i, camx, camy, TS);
        if (dev && ov[OV_NEEDS]) {
            int px = camx + (int)(p->x * TS) - 5, py = camy + (int)(p->y * TS) - TS - 6;
            for (int n = 0; n < NKN_COUNT; n++) {
                rectfill(px, py + n * 2, 10, 1, CLR_BROWNISH_BLACK);
                rectfill(px, py + n * 2, (int)(10 * p->need[n]), 1, p->need[n] > 0.5f ? CLR_GREEN : p->need[n] > 0.25f ? CLR_ORANGE : CLR_RED);
            }
        }
    }
    for (int k = 0; k < MAXSMOKE; k++) if (smoke[k].life > 0) {
        float a = smoke[k].life / smoke[k].max;
        int sx = camx + (int)(smoke[k].x * TS), sy = camy + (int)(smoke[k].y * TS);
        if (a < 0.4f) fillp(FILL_CHECKER, -1);
        circfill(sx, sy, 1 + (int)((1 - a) * 3), a > 0.6f ? CLR_LIGHT_GREY : CLR_MEDIUM_GREY);
        fillp_reset();
    }
    if (raining) for (int k = 0; k < 40; k++) {
        int x = (k * 53 + (int)(now() * 300)) % SCREEN_W, y = (k * 97 + (int)(now() * 400)) % SCREEN_H;
        line(x, y, x - 1, y + 3, CLR_BLUE);
    }
    if (dev && ov[OV_CHUNKS]) {
        fillp(FILL_CHECKER, -1);
        for (int x = 0; x <= NK_W; x += 8) line(camx + x * TS, camy, camx + x * TS, camy + NK_H * TS, CLR_PINK);
        for (int y = 0; y <= NK_H; y += 8) line(camx, camy + y * TS, camx + NK_W * TS, camy + y * TS, CLR_PINK);
        fillp_reset();
    }
}

static void draw_palette(void) {
    if (!pal_open) return;
    fillp(FILL_CHECKER, -1); rectfill(0, 0, SCREEN_W, SCREEN_H, CLR_BROWNISH_BLACK); fillp_reset();
    int h = prow_y(PROWS) - PALY + 12;
    rectfill(PALX + 3, PALY + 3, PALW, h, CLR_BLACK);
    rectfill(PALX, PALY, PALW, h, CLR_DARKER_BLUE);
    rect(PALX, PALY, PALW, h, CLR_INDIGO);
    rectfill(PALX + 2, PALY + 2, PALW - 4, 10, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    int x = print("/", PALX + 4, PALY + 4, CLR_INDIGO);
    x = print(query, x + 3, PALY + 4, CLR_WHITE);
    if (blink(16)) rectfill(x + 1, PALY + 3, 1, 7, CLR_WHITE);
    print(str("%d / %d", nhits, NTUN), PALX + PALW - 30, PALY + 4, CLR_DARK_GREY);
    for (int k = 0; k < PROWS && pscroll + k < nhits; k++) {
        int t = hits[pscroll + k], y = prow_y(k);
        bool on = pscroll + k == psel;
        if (on) rectfill(PALX + 1, y, PALW - 2, 11, CLR_DARK_BLUE);
        const char *g = strrchr(TUN[t].group, '/');          // the last segment is enough in a list
        font(FONT_TINY);
        print(g ? g + 1 : TUN[t].group, PALX + 4, y + 3, TUN[t].type == TC ? CLR_ORANGE : CLR_INDIGO);
        font(FONT_SMALL);
        print(TUN[t].name, PALX + 54, y + 3, on ? CLR_WHITE : CLR_LIGHT_GREY);
        value_bar(t, PALX + 140, y + 1, on);
        if (TUN[t].type != TC) { font(FONT_SMALL); print(is_pinned(t) ? "x" : "+", PALX + PALW - 9, y + 3, is_pinned(t) ? CLR_ORANGE : CLR_DARK_GREY); }
    }
    font(FONT_TINY);
    if (nhits) print(TUN[hits[psel]].help, PALX + 4, prow_y(PROWS) + 2, CLR_LIGHT_YELLOW);
    else print("nothing matches", PALX + 4, prow_y(PROWS) + 2, CLR_DARK_GREY);
    print("Up/Down  Left/Right or drag: value  Enter: run/toggle/pin  Esc", PALX + 4, PALY + h - 0 + 2, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

static void draw_dev(void) {
    int mx = mouse_x(), my = mouse_y();
    // top bar
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    print("DEV", 3, 3, CLR_ORANGE);
    for (int s = 0; s < 4; s++) {
        int x = speed_x(s); bool on = s == speed;
        rectfill(x, 1, 11, 10, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        int c = on ? CLR_WHITE : CLR_LIGHT_GREY;
        if (s == 0) { rectfill(x + 3, 3, 1, 6, c); rectfill(x + 6, 3, 1, 6, c); }
        else for (int k = 0; k < s; k++) { int bx = x + 2 + k * 2 + (3 - s); trifill(bx, 3, bx, 8, bx + 2, 5, c); }
    }
    rectfill(80, 1, 11, 10, CLR_BROWNISH_BLACK);
    trifill(83, 3, 83, 8, 86, 5, CLR_LIGHT_GREY); rectfill(87, 3, 1, 6, CLR_LIGHT_GREY);
    for (int k = 0; k < OV_COUNT; k++) {
        int x = ov_x(k);
        rectfill(x, 1, 24, 10, ov[k] ? CLR_DARK_PURPLE : CLR_BROWNISH_BLACK);
        font(FONT_TINY);
        print(OV_NAME[k], x + 2, 4, ov[k] ? CLR_WHITE : CLR_DARK_GREY);
    }
    font(FONT_SMALL);
    bool phot = point_in_box(mx, my, SCREEN_W - 44, 1, 43, 10);
    rectfill(SCREEN_W - 44, 1, 43, 10, phot ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
    print("/ find", SCREEN_W - 40, 3, CLR_LIGHT_YELLOW);
    // brush bar
    rectfill(0, TOPH, BARW, SCREEN_H - TOPH - BOTH, CLR_DARKER_BLUE);
    for (int b = 0; b < BR_COUNT; b++) {
        int y = TOPH + 1 + b * 17; bool on = brush == b;
        rectfill(1, y, 17, 16, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        rect(1, y, 17, 16, on ? CLR_BLUE : CLR_DARKER_GREY);
        spr(BR_ICON[b], 1, y);
    }
    // pins
    for (int k = 0; k < npins; k++) {
        int t = pins[k], y = pin_y(k);
        rectfill(PINX, y, SCREEN_W - PINX, 10, CLR_DARKER_BLUE);
        font(FONT_TINY);
        print(TUN[t].name, PINX + 2, y + 3, CLR_LIGHT_GREY);
        value_bar(t, PINX + 52, y, vdrag == t);
        font(FONT_SMALL);
        print("x", SCREEN_W - 7, y + 2, CLR_DARK_GREY);
    }
    // inspector: raw values of what's under the pointer
    rectfill(0, SCREEN_H - BOTH, SCREEN_W, BOTH, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    if (tip) print(tip, 3, SCREEN_H - 7, CLR_LIGHT_YELLOW);
    else if (on_world()) {
        int cx = wcx(), cy = wcy(), who = -1;
        for (int i = 0; i < nk_np; i++) if ((int)nk_people[i].x == cx && (int)nk_people[i].y == cy) who = i;
        if (who >= 0) {
            NkPerson *p = &nk_people[who];
            print(str("%s st%d path %d/%d  hun %.2f thi %.2f ene %.2f com %.2f  %s", p->name, p->state, p->pi, p->plen,
                      p->need[0], p->need[1], p->need[2], p->need[3], nk_person_doing(who)), 3, SCREEN_H - 7, CLR_PINK);
        } else if (nk_in(cx, cy)) {
            print(str("(%d,%d) %s  water %.2f  fire %.2f  fuel %.2f  %.0fC%s", cx, cy, NK_PAINT[nk_top(0, cx, cy)].name,
                      water[cy][cx], fire[cy][cx], fuel_at(cx, cy), temp[cy][cx], src[cy][cx] ? (src[cy][cx] == 1 ? "  source" : "  drain") : ""),
                  3, SCREEN_H - 7, CLR_WHITE);
        }
    } else print(str("brush %s  size %d ([ ])", brush >= 0 ? BR_NAME[brush] : "none", bsize), 3, SCREEN_H - 7, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    draw_world();
    if (dev) {
        draw_dev();
        if (brush >= 0 && on_world() && !pal_open) {
            int r = (bsize - 1) * TS + TS / 2;
            circ(camx + wcx() * TS + TS / 2, camy + wcy() * TS + TS / 2, r, CLR_WHITE);
        }
    } else {
        font(FONT_SMALL);
        print_outline("TAB: dev layer", SCREEN_W - 60, SCREEN_H - 9, CLR_LIGHT_GREY, CLR_BROWNISH_BLACK);
        font(FONT_NORMAL);
    }
    draw_palette();
    if (false && pal_open && tip) {
        font(FONT_SMALL);
        int w = text_width(tip) + 4, x = mid(0, mouse_x() + 8, SCREEN_W - w);
        rectfill(x, mouse_y() + 10, w, 8, CLR_BROWNISH_BLACK);
        print(tip, x + 2, mouse_y() + 11, CLR_LIGHT_YELLOW);
        font(FONT_NORMAL);
    }
    if (dev && brush >= 0 && on_world() && !pal_open) cursor_draw_tint(CUR_CROSS, CLR_WHITE);
    else cursor_draw(CUR_ARROW);
}
