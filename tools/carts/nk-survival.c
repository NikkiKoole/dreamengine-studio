/* de:meta
{
  "slug": "nk-survival",
  "title": "NavKit sketch: survival (one settler, steered by designating)",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 4 (docs/design/navkit-ui-sketches.md), modelled on NavKit's Survival game (src/core/games.c StartSurvival); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "One settler, steered only by designating: keep marks the settler picks up nearest-first, or make them a visible plan you reorder?",
    "detail": "NavKit's Survival as a sketch: one settler wakes in the wild on the shared map (before anyone built the house), fog of war, needs that kill (hunger, thirst, energy, warmth with a time-to-danger), and no direct control: you place designations (pick berries, gather branches, knap stone, campfire, leaf bed) and Explore (walk straight into the dark). The plan strip on top lists what the settler will do, in order, with needs cutting in. M flips between NavKit's model today (nearest mark first, strip only shows it) and MY ORDER (drag the strip to reorder). Tools appear as you discover what they need. FINDINGS: (1) with one settler every designation is an order, and the plan strip shows that order for one icon row of height (22 px); without it 'nearest first' is invisible. (2) Needs cutting in belong IN the strip (a red-bordered icon), or the settler seems to ignore you. (3) A tool tray that grows with discovery (? slots with a hint) turns NavKit's HasRocks gating into a goal. (4) Survival pressure makes the plan matter: unplanned, the settler survives night 1 and starves on day 2. (5) Played by the maker 2026-11-21: fine; which model wins (NEAREST vs MY ORDER) is still open.",
    "controls": "Pick a tool in the tray (bottom right), click the map to mark · Explore: click into the dark · right-click a mark: remove it, right-click elsewhere: drop the tool · M: nearest-first / my order · drag strip icons to reorder (my order) · F follow the settler · WASD pan · 1 2 3 speed, Space pause · R restart after death"
  }
}
de:meta */
#include <stdio.h>
#include <string.h>
#include "studio.h"
#include "cursor.h"
#include "endcard.h"
#include "nkdesign/world.h"

// nk-survival — NavKit UI sketch 4: one settler, steered by designating.
//
// NavKit's Survival is a ONE-character game played with COLONY tools: you never order the
// settler, you mark work on the map and a WorkGiver hands the nearest mark to them when they're
// idle. With one person every mark is really an order, but the ORDER of the orders is invisible.
// This sketch makes it visible (the plan strip) and lets you flip between:
//   NEAREST  — NavKit today: nearest mark first; the strip just shows what that will be.
//   MY ORDER — the strip is the plan; drag icons to reorder; the settler follows it.
// Needs cut in front either way, shown as their own icon in the strip.
//
//   [mode][ plan strip: 1 2 3 4 ...                                         ]
//   [ map: fog of war, follows the settler                                  ]
//   [ needs + time to danger | inventory | tool tray (grows with discovery) ]

#define STRIPH 22
#define MAPY   STRIPH
#define PANY   166
#define MAPH   (PANY - MAPY)

// ---- designations -----------------------------------------------------------------------------
enum { D_EXPLORE, D_BERRY, D_BRANCH, D_KNAP, D_FIRE, D_BED, D_COUNT };
typedef struct { const char *name, *ing; int icon, gmode; float secs; const char *what; } DesDef;
static const DesDef DES[D_COUNT] = {
    [D_EXPLORE] = {"explore",          "exploring", NKI_WALK,  NKG_TILE, 0, "dark"},
    [D_BERRY]   = {"pick berries",     "picking",   NKI_BERRY, NKG_NEXT, 2, "bush"},
    [D_BRANCH]  = {"gather branches",  "gathering", NKI_STICK, NKG_NEXT, 2.5f, "tree"},
    [D_KNAP]    = {"knap stone",       "knapping",  NKI_STONE, NKG_TILE, 3, "rock"},
    [D_FIRE]    = {"build campfire",   "building",  NKI_FIRE,  NKG_NEXT, 4, "fire spot"},
    [D_BED]     = {"build leaf bed",   "building",  NKI_LEAF,  NKG_NEXT, 3, "bed spot"},
};
#define MAXD 16
typedef struct { int kind, x, y; } Des;
static Des plan[MAXD]; static int nplan;          // in the order they were placed / reordered
static int cur = -1;                              // index into plan[] being worked on, or -1
static int cur_need = -1;                         // a need being handled (cuts in front)
static bool my_order = false;                     // false = NEAREST (NavKit today)

// ---- the settler's world --------------------------------------------------------------------------
static unsigned char seen[NK_H][NK_W];            // fog of war: 1 = explored, forever
static float picked[NK_H][NK_W];                  // bush / tree cooldown (s)
static unsigned char fire[NK_H][NK_W], bed[NK_H][NK_W];
static int berries = 3, sticks = 2, stones = 0, leaves = 0, sips = 3;
static bool know_rock, know_water, know_bush, know_tree;
static float clock_min = 7 * 60; static int day = 1;
static int   speed = 1;
static float zero_t;  static int dead_of = -1; static float dead_t;
static int   ts = 8, camx, camy;
static bool  following = true;
static int   tool = -1;
static const char *tip;
static char  tipbuf[96];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)
static bool  sdrag; static int sdrag_k, sdrag_x;   // strip drag

typedef struct { float x, y, t; char txt[24]; int col; } Floater;
static Floater fl[8];
static void floater(float x, float y, int col, const char *txt) {
    for (int k = 0; k < 8; k++) if (fl[k].t <= 0) { fl[k] = (Floater){x, y, 2, "", col}; snprintf(fl[k].txt, 24, "%s", txt); return; }
}

#define ME (&nk_people[0])
static const char *NEED_LABEL[NKN_COUNT] = {"hunger", "thirst", "energy", "warmth"};   // slot 3 = warmth here
static const int   NEED_ICN[NKN_COUNT]   = {NKI_HUNGER, NKI_THIRST, NKI_ENERGY, NKI_FIRE};

static bool night(void) { return clock_min < 6 * 60 || clock_min >= 20 * 60; }
static bool near_fire(int x, int y, int r) {
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++)
        if (nk_in(x + i, y + j) && fire[y + j][x + i]) return true;
    return false;
}

// warmth (need slot 3): the sun warms a little by day, night drains it. Sleeping curls you up
// (x0.6), a leaf bed more (x0.3), a fire within 2 tiles warms fast. One function feeds both the
// drain and the "time to danger" label, so they can't disagree.
static float warmth_drain(void) {
    NkPerson *p = ME;
    int x = (int)p->x, y = (int)p->y;
    if (near_fire(x, y, 2)) return -0.05f;
    if (!night()) return -0.002f;
    float w = 0.008f;
    if (p->state == NKS_USE && p->goal_need == NKN_ENERGY) w *= bed[y][x] ? 0.3f : 0.6f;
    return w;
}

// ---- fog ----------------------------------------------------------------------------------------
static void discover(int x, int y) {
    if (seen[y][x]) return;
    seen[y][x] = 1;
    int g = nk_get(0, x, y, NKL_GROUND), pl = nk_get(0, x, y, NKL_PLANT);
    if (g == NKP_ROCK && !know_rock)   { know_rock = true;  floater(x, y, CLR_LIGHT_GREY, "found rock!"); }
    if (g == NKP_WATER && !know_water) { know_water = true; floater(x, y, CLR_BLUE, "found water!"); }
    if (pl == NKP_BUSH && !know_bush)  { know_bush = true;  floater(x, y, CLR_RED, "found berries!"); }
    if (pl == NKP_TREE && !know_tree)  { know_tree = true; }
}
static void reveal(float fx, float fy, int r) {
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++)
        if (i * i + j * j <= r * r + 1 && nk_in((int)fx + i, (int)fy + j)) discover((int)fx + i, (int)fy + j);
}

// ---- tools: which exist yet (NavKit gates them on HasRocks / HasLeaves too) ---------------------
static bool tool_known(int d) {
    switch (d) {
    case D_BERRY:  return know_bush;
    case D_BRANCH: return know_tree;
    case D_KNAP:   return know_rock;
    case D_FIRE:   return stones > 0 || sticks >= 3;
    case D_BED:    return leaves > 0;
    }
    return true;
}
static const char *tool_lock_hint(int d) {
    switch (d) {
    case D_BERRY: return "find a berry bush"; case D_BRANCH: return "find a tree"; case D_KNAP: return "find rock";
    case D_FIRE: return "carry sticks or a stone"; case D_BED: return "carry leaves";
    }
    return "";
}
static bool can_afford(int d) {
    if (d == D_FIRE) return sticks >= 3 && stones >= 1;
    if (d == D_BED)  return leaves >= 4;
    return true;
}
static bool target_ok(int d, int x, int y) {
    if (!nk_in(x, y)) return false;
    if (d == D_EXPLORE) return true;                        // the dark is the point
    if (!seen[y][x]) return false;                          // NavKit: no designations in the unknown
    int g = nk_get(0, x, y, NKL_GROUND), pl = nk_get(0, x, y, NKL_PLANT);
    switch (d) {
    case D_BERRY:  return pl == NKP_BUSH;
    case D_BRANCH: return pl == NKP_TREE;
    case D_KNAP:   return g == NKP_ROCK && !pl;
    case D_FIRE: case D_BED: return nk_walkable(x, y) && !fire[y][x] && !bed[y][x] && !pl;
    }
    return false;
}
static int mark_at(int x, int y) { for (int k = 0; k < nplan; k++) if (plan[k].x == x && plan[k].y == y) return k; return -1; }
static void remove_mark(int k) {
    if (k == cur) { nk_person_stop(0); cur = -1; }
    else if (cur > k) cur--;
    for (int j = k; j < nplan - 1; j++) plan[j] = plan[j + 1];
    nplan--;
}

// the order the settler will take the marks in. NEAREST re-sorts live by distance (only the
// affordable ones count, like a WorkGiver skipping a job it can't do); MY ORDER is plan[] as is.
static int order[MAXD], norder;
static void build_order(void) {
    norder = 0;
    if (cur >= 0) order[norder++] = cur;
    int rest[MAXD], n = 0;
    for (int k = 0; k < nplan; k++) if (k != cur) rest[n++] = k;
    if (!my_order) {
        for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) {
            Des *A = &plan[rest[a]], *B = &plan[rest[b]];
            int da = abs(A->x - (int)ME->x) + abs(A->y - (int)ME->y) + (can_afford(A->kind) ? 0 : 1000);
            int db = abs(B->x - (int)ME->x) + abs(B->y - (int)ME->y) + (can_afford(B->kind) ? 0 : 1000);
            if (db < da) { int t = rest[a]; rest[a] = rest[b]; rest[b] = t; }
        }
    }
    for (int k = 0; k < n; k++) order[norder++] = rest[k];
}

// ---- the settler's brain --------------------------------------------------------------------------
static int nearest_seen(int what, int *ox, int *oy) {          // what: NKP_WATER or a bed
    int best = 1 << 30;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        if (!seen[y][x]) continue;
        bool hit = what == NKP_WATER ? nk_get(0, x, y, NKL_GROUND) == NKP_WATER : bed[y][x];
        int d = abs(x - (int)ME->x) + abs(y - (int)ME->y);
        if (hit && d < best) { best = d; *ox = x; *oy = y; }
    }
    return best < (1 << 30);
}

// a need cutting in. Returns true if it started something.
static bool try_need(void) {
    int sx = (int)ME->x, sy = (int)ME->y, x, y;
    if (ME->need[NKN_THIRST] < 0.35f) {
        if (know_water && nearest_seen(NKP_WATER, &x, &y) && nk_person_order(0, NKG_NEXT, x, y, NKN_THIRST, 3, "drinking", "water")) { cur_need = NKN_THIRST; return true; }
        if (sips > 0) { sips--; nk_person_order(0, NKG_TILE, sx, sy, NKN_THIRST, 1.5f, "sipping from the pot", "pot"); cur_need = NKN_THIRST; return true; }
    }
    if (ME->need[NKN_HUNGER] < 0.35f && berries > 0) {
        berries--; nk_person_order(0, NKG_TILE, sx, sy, NKN_HUNGER, 1.5f, "eating berries", "berries"); cur_need = NKN_HUNGER; return true;
    }
    if (ME->need[NKN_COMFORT] < 0.35f && near_fire(sx, sy, 8)) {
        for (int j = -8; j <= 8; j++) for (int i = -8; i <= 8; i++)
            if (nk_in(sx + i, sy + j) && fire[sy + j][sx + i] && nk_person_order(0, NKG_NEXT, sx + i, sy + j, NKN_COMFORT, 4, "warming up", "fire")) { cur_need = NKN_COMFORT; return true; }
    }
    // sleep when tired, and at night curl up early (sleeping halves the cold), for longer
    if (ME->need[NKN_ENERGY] < 0.25f || (night() && (ME->need[NKN_ENERGY] < 0.8f || ME->need[NKN_COMFORT] < 0.5f))) {
        float secs = night() ? 40 : 8;
        if (nearest_seen(-1, &x, &y) && nk_person_order(0, NKG_TILE, x, y, NKN_ENERGY, secs, "sleeping", "leaf bed")) { cur_need = NKN_ENERGY; return true; }
        nk_person_order(0, NKG_TILE, sx, sy, NKN_ENERGY, secs, "sleeping on the ground", "ground"); cur_need = NKN_ENERGY; return true;
    }
    return false;
}

// explore: walk a straight line toward the target, stop before water / trees / the edge
static bool explore_end(int tx, int ty, int *ex, int *ey) {
    int x0 = (int)ME->x, y0 = (int)ME->y, dx = abs(tx - x0), dy = -abs(ty - y0), sx = x0 < tx ? 1 : -1, sy = y0 < ty ? 1 : -1, e = dx + dy;
    *ex = x0; *ey = y0;
    for (int steps = 0; steps < 200; steps++) {
        if (x0 == tx && y0 == ty) break;
        int e2 = 2 * e, nx = x0, ny = y0;
        if (e2 >= dy) { e += dy; nx += sx; }
        if (e2 <= dx) { e += dx; ny += sy; }
        if (!nk_walkable(nx, ny)) break;
        x0 = nx; y0 = ny; *ex = x0; *ey = y0;
    }
    return *ex != (int)ME->x || *ey != (int)ME->y;
}

static bool start_mark(int k) {
    Des *d = &plan[k];
    if (!can_afford(d->kind)) return false;
    int tx = d->x, ty = d->y;
    if (d->kind == D_EXPLORE && !explore_end(d->x, d->y, &tx, &ty)) { remove_mark(k); return false; }
    if (!nk_person_order(0, DES[d->kind].gmode, tx, ty, -1, DES[d->kind].secs, DES[d->kind].ing, DES[d->kind].what)) {
        floater(d->x, d->y, CLR_ORANGE, "can't reach");
        remove_mark(k);
        return false;
    }
    cur = k;
    return true;
}

static void finish_mark(int k) {
    Des d = plan[k];
    switch (d.kind) {
    case D_BERRY:  if (picked[d.y][d.x] <= 0) { berries += 3; picked[d.y][d.x] = 90; floater(d.x, d.y, CLR_RED, "+3 berries"); } break;
    case D_BRANCH: if (picked[d.y][d.x] <= 0) { sticks += 2; leaves += 2; picked[d.y][d.x] = 60; floater(d.x, d.y, CLR_LIME_GREEN, "+2 sticks +2 leaves"); } break;
    case D_KNAP:   stones++; floater(d.x, d.y, CLR_LIGHT_GREY, "+1 sharp stone"); break;
    case D_FIRE:   if (can_afford(D_FIRE)) { sticks -= 3; stones--; fire[d.y][d.x] = 1; floater(d.x, d.y, CLR_ORANGE, "campfire!"); } break;
    case D_BED:    if (can_afford(D_BED)) { leaves -= 4; bed[d.y][d.x] = 1; floater(d.x, d.y, CLR_GREEN, "a bed of leaves"); } break;
    default: break;
    }
    cur = -1;
    for (int j = k; j < nplan - 1; j++) plan[j] = plan[j + 1];
    nplan--;
}

static void think(void) {
    NkPerson *p = ME;
    if (p->finished) {
        p->finished = 0;
        if (cur_need >= 0) cur_need = -1;
        else if (cur >= 0) finish_mark(cur);
    }
    if (!p->ordered) { if (cur >= 0) cur = -1; cur_need = -1; }
    if (p->ordered) {
        // a need that turns urgent interrupts a mark (not another need)
        if (cur >= 0 && cur_need < 0 && (p->need[NKN_THIRST] < 0.2f || p->need[NKN_HUNGER] < 0.2f)) { nk_person_stop(0); cur = -1; try_need(); }
        return;
    }
    if (try_need()) return;
    build_order();
    for (int k = 0; k < norder; k++) if (start_mark(order[k])) return;
}

// ---- update -------------------------------------------------------------------------------------
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int wcx(void) { return fdiv(mouse_x() - camx, ts); }
static int wcy(void) { return fdiv(mouse_y() - camy, ts); }
static bool on_map(void) { return mouse_y() >= MAPY && mouse_y() < PANY; }
static void clamp_cam(void) {
    camx = mid(SCREEN_W - NK_W * ts - 16, camx, 16);
    camy = mid(PANY - NK_H * ts - 16, camy, MAPY + 16);
}
static int strip_x(int k) { return 46 + k * 19; }
static int tray_x(int d) { return 208 + d * 18; }
#define TRAYY (PANY + 9)

static void restart(void) {
    nk_world_default(1);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {      // the wild: before anyone built here
        nk_set(0, x, y, NKL_BUILD, NKP_NONE);
        nk_set(1, x, y, NKL_BUILD, NKP_NONE);
        seen[y][x] = 0; picked[y][x] = 0; fire[y][x] = bed[y][x] = 0;
    }
    NkPerson *p = ME;
    p->x = 6.5f; p->y = 23.5f; p->state = NKS_IDLE;
    p->need[NKN_HUNGER] = 0.8f; p->need[NKN_THIRST] = 0.7f; p->need[NKN_ENERGY] = 0.9f; p->need[NKN_COMFORT] = 0.8f;
    // full -> empty in game hours (a game minute = 1/4 s at 1x): hunger 16h, thirst 10h, energy 18h
    p->rate[NKN_HUNGER] = 1.0f / (16 * 15); p->rate[NKN_THIRST] = 1.0f / (10 * 15); p->rate[NKN_ENERGY] = 1.0f / (18 * 15); p->rate[NKN_COMFORT] = 0;
    nplan = 0; cur = cur_need = -1; tool = -1;
    berries = 3; sticks = 2; stones = 0; leaves = 0; sips = 3;
    know_rock = know_water = know_bush = know_tree = false;
    clock_min = 7 * 60; day = 1; dead_of = -1; zero_t = 0; following = true;
    reveal(p->x, p->y, 5);
}

void init(void) { colorkey(0); restart(); }

void update(void) {
    int mx = mouse_x(), my = mouse_y();
    bool click = mouse_pressed(MOUSE_LEFT), rclick = mouse_pressed(MOUSE_RIGHT);
    tip = NULL;
    if (dead_of >= 0) { dead_t += dt(); if (dead_t > 1.5f && (click || keyp('R'))) restart(); return; }
    if (keyp('R') && key(340)) restart();

    float d = dt() * (speed == 3 ? 4 : speed);
    clock_min += d * 4;                                        // a day is 6 real minutes at 1x
    if (clock_min >= 24 * 60) { clock_min -= 24 * 60; day++; }
    NkPerson *p = ME;
    if (p->state == NKS_IDLE) p->t = 5;                        // no autonomy from the shared header: this cart decides
    p->need[NKN_COMFORT] = clamp(p->need[NKN_COMFORT] - warmth_drain() * d, 0, 1);
    nk_people_update(d);
    reveal(p->x, p->y, 3);
    if (speed) think();
#ifdef DE_TRACE
    watch("need", "%.2f %.2f %.2f %.2f", p->need[0], p->need[1], p->need[2], p->need[3]);
    watch("st", "%d ord=%d t=%.1f cn=%d cur=%d", p->state, p->ordered, p->t, cur_need, cur);
    watch("doing", "%s", nk_person_doing(0));
    { char b[64] = ""; for (int k = 0; k < nplan && k < 6; k++) snprintf(b + strlen(b), sizeof b - strlen(b), "%d@%d,%d ", plan[k].kind, plan[k].x, plan[k].y); watch("plan", "%s", b); }
#endif
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (picked[y][x] > 0) picked[y][x] -= d;
    for (int k = 0; k < 8; k++) if (fl[k].t > 0) { fl[k].t -= dt(); fl[k].y -= dt() * 0.7f; }
    // death: a need sitting at zero for a while
    int empty = -1;
    for (int n = 0; n < NKN_COUNT; n++) if (p->need[n] <= 0.001f) empty = n;
    zero_t = empty >= 0 ? zero_t + d : 0;
    if (zero_t > 12) { dead_of = empty; dead_t = 0; return; }

    // keys
    if (keyp('M')) my_order = !my_order;
    if (keyp('F')) following = true;
    if (keyp(KEY_SPACE)) speed = speed ? 0 : 1;
    for (int s = 1; s <= 3; s++) if (keyp('0' + s)) speed = s;
    if (keyp(KEY_ESCAPE)) tool = -1;
    int pan = (int)(160 * dt());
    if (key('A') || key(KEY_LEFT))  { camx += pan; following = false; }
    if (key('D') || key(KEY_RIGHT)) { camx -= pan; following = false; }
    if (key('W') || key(KEY_UP))    { camy += pan; following = false; }
    if (key('S') || key(KEY_DOWN))  { camy -= pan; following = false; }
    if (following) { camx = SCREEN_W / 2 - (int)(p->x * ts); camy = MAPY + MAPH / 2 - (int)(p->y * ts); }
    clamp_cam();

    // mode toggle
    if (point_in_box(mx, my, 1, 1, 42, 20)) {
        TIP(my_order ? "MY ORDER: the settler follows the strip. M to switch" : "NEAREST: NavKit today, nearest mark first. M to switch");
        if (click) { my_order = !my_order; return; }
    }
    // the plan strip: hover, drag to reorder (MY ORDER only), right-click removes
    build_order();
    int base = cur_need >= 0 ? 1 : 0;
    for (int k = 0; k < norder; k++)
        if (point_in_box(mx, my, strip_x(k + base), 2, 18, 18)) {
            Des *ds = &plan[order[k]];
            TIP("%d. %s%s%s", k + 1 + base, DES[ds->kind].name, can_afford(ds->kind) ? "" : " (missing materials)",
                my_order ? "  drag to reorder" : "  (nearest first: M to reorder)");
            if (rclick) { remove_mark(order[k]); return; }
            if (click && my_order && order[k] != cur) { sdrag = true; sdrag_k = order[k]; sdrag_x = mx; return; }
        }
    if (sdrag) {
        if (!mouse_down(MOUSE_LEFT)) {
            // the strip IS the plan in MY ORDER: take the dragged mark out, drop it at the slot,
            // write the strip back into plan[]. The one being worked on stays first.
            int slot = mid(cur >= 0 ? 1 : 0, (mx - strip_x(base) + 9) / 19, norder - 1);
            int seq[MAXD], n = 0;
            for (int k = 0; k < norder; k++) if (order[k] != sdrag_k) seq[n++] = order[k];
            for (int k = n; k > slot; k--) seq[k] = seq[k - 1];
            seq[slot] = sdrag_k; n++;
            Des copy[MAXD];
            for (int k = 0; k < n; k++) copy[k] = plan[seq[k]];
            for (int k = 0; k < n; k++) plan[k] = copy[k];
            if (cur >= 0) cur = 0;
            sdrag = false;
        }
        return;
    }
    // tool tray
    for (int t = 0; t < D_COUNT; t++)
        if (point_in_box(mx, my, tray_x(t), TRAYY, 17, 17)) {
            if (!tool_known(t)) { TIP("? %s", tool_lock_hint(t)); continue; }
            TIP("%s%s", DES[t].name, t == D_FIRE ? ": 3 sticks + 1 stone" : t == D_BED ? ": 4 leaves" : t == D_EXPLORE ? ": click into the dark" : "");
            if (click) { tool = tool == t ? -1 : t; return; }
        }

    // the map
    if (!on_map()) return;
    int cx = wcx(), cy = wcy();
    if (rclick) {
        int k = mark_at(cx, cy);
        if (k >= 0) remove_mark(k); else tool = -1;
        return;
    }
    if (click && tool >= 0) {
        if (!target_ok(tool, cx, cy)) { floater(cx, cy, CLR_RED, nk_in(cx, cy) && !seen[cy][cx] ? "unexplored" : "not here"); return; }
        if (mark_at(cx, cy) >= 0) return;
        if (nplan == MAXD) { floater(cx, cy, CLR_ORANGE, "too many plans"); return; }
        plan[nplan++] = (Des){tool, cx, cy};
        if (tool == D_EXPLORE && !key(340)) tool = -1;     // explore is one click at a time (shift keeps it)
    }
}

// ---- draw ---------------------------------------------------------------------------------------
static void draw_campfire(int sx, int sy) {
    rectfill(sx + 1, sy + ts - 3, ts - 2, 2, CLR_DARK_BROWN);
    int f = (int)(now() * 8) & 1;
    circfill(sx + ts / 2, sy + ts / 2 + 1, ts / 3 + f, CLR_DARK_ORANGE);
    circfill(sx + ts / 2, sy + ts / 2 + 1 - f, ts / 5, CLR_YELLOW);
}

static void draw_map(void) {
    clip(0, MAPY, SCREEN_W, MAPH);
    nk_draw_level(0, camx, camy, ts);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        int sx = camx + x * ts, sy = camy + y * ts;
        if (sx < -ts || sy < MAPY - ts || sx > SCREEN_W || sy > PANY) continue;
        if (picked[y][x] > 0 && nk_get(0, x, y, NKL_PLANT) == NKP_BUSH) circfill(sx + ts / 2, sy + ts / 2 + 1, ts / 4 + 1, CLR_DARK_GREEN);
        if (bed[y][x]) { rectfill(sx + 1, sy + 2, ts - 2, ts - 3, CLR_MEDIUM_GREEN); pset(sx + 2, sy + 3, CLR_LIME_GREEN); pset(sx + ts - 3, sy + ts - 3, CLR_LIME_GREEN); }
        if (fire[y][x]) draw_campfire(sx, sy);
    }
    // marks
    for (int k = 0; k < nplan; k++) {
        int sx = camx + plan[k].x * ts, sy = camy + plan[k].y * ts, c = k == cur ? CLR_WHITE : can_afford(plan[k].kind) ? CLR_YELLOW : CLR_ORANGE;
        if (plan[k].kind == D_EXPLORE) { line(sx, sy, sx + ts - 1, sy + ts - 1, c); line(sx + ts - 1, sy, sx, sy + ts - 1, c); }
        else rect(sx, sy, ts, ts, c);
    }
    nk_person_draw(0, camx, camy, ts);
    // night: dark everywhere except around a fire
    if (night()) {
        fillp(FILL_CHECKER, -1);
        for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++)
            if (!near_fire(x, y, 3)) rectfill(camx + x * ts, camy + y * ts, ts, ts, CLR_DARKER_BLUE);
        fillp_reset();
    }
    // fog: black where unexplored, a soft dithered edge where explored meets the unknown
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        int sx = camx + x * ts, sy = camy + y * ts;
        if (!seen[y][x]) { rectfill(sx, sy, ts, ts, CLR_BLACK); continue; }
        bool edge = (x > 0 && !seen[y][x - 1]) || (x < NK_W - 1 && !seen[y][x + 1]) || (y > 0 && !seen[y - 1][x]) || (y < NK_H - 1 && !seen[y + 1][x]);
        if (edge) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, ts, ts, CLR_BLACK); fillp_reset(); }
    }
    // hover ghost + the explore line
    if (on_map() && tool >= 0) {
        int cx = wcx(), cy = wcy(), sx = camx + cx * ts, sy = camy + cy * ts;
        bool ok = target_ok(tool, cx, cy);
        rect(sx, sy, ts, ts, ok ? CLR_WHITE : CLR_RED);
        if (tool == D_EXPLORE) {
            int ex, ey;
            explore_end(cx, cy, &ex, &ey);
            fillp(FILL_CHECKER, -1);
            line(camx + (int)(ME->x * ts), camy + (int)(ME->y * ts), camx + ex * ts + ts / 2, camy + ey * ts + ts / 2, CLR_WHITE);
            fillp_reset();
            circ(camx + ex * ts + ts / 2, camy + ey * ts + ts / 2, 2, CLR_WHITE);
        }
    }
    font(FONT_SMALL);
    for (int k = 0; k < 8; k++)
        if (fl[k].t > 0) print_outline(fl[k].txt, camx + (int)(fl[k].x * ts) - text_width(fl[k].txt) / 2, camy + (int)(fl[k].y * ts) - 6, fl[k].col, CLR_BROWNISH_BLACK);
    font(FONT_NORMAL);
    clip(0, 0, 0, 0);
}

static void icon_slot(int x, int y, int icon, int border, int num) {
    rectfill(x, y, 18, 18, CLR_DARKER_BLUE);
    rect(x, y, 18, 18, border);
    spr(icon, x + 1, y + 1);
    if (num > 0) { font(FONT_TINY); rectfill(x, y, 5, 6, CLR_BROWNISH_BLACK); print(str("%d", num), x + 1, y, CLR_WHITE); font(FONT_NORMAL); }
}

static void draw_strip(void) {
    rectfill(0, 0, SCREEN_W, STRIPH, CLR_BROWNISH_BLACK);
    bool hot = point_in_box(mouse_x(), mouse_y(), 1, 1, 42, 20);
    rectfill(1, 1, 42, 20, my_order ? CLR_DARK_PURPLE : CLR_DARK_BLUE);
    rect(1, 1, 42, 20, hot ? CLR_WHITE : CLR_INDIGO);
    font(FONT_SMALL);
    print(my_order ? "MY" : "NEAREST", 4, 4, CLR_WHITE);
    print(my_order ? "ORDER" : "first", 4, 12, my_order ? CLR_WHITE : CLR_LIGHT_GREY);
    font(FONT_TINY); print("M", 36, 14, CLR_DARK_GREY); font(FONT_NORMAL);
    build_order();
    int k0 = 0;
    if (cur_need >= 0) { icon_slot(strip_x(0), 2, NEED_ICN[cur_need], CLR_RED, 0); k0 = 1; }
    for (int k = 0; k < norder; k++) {
        Des *ds = &plan[order[k]];
        int x = strip_x(k + k0);
        if (sdrag && order[k] == sdrag_k) x = mouse_x() - 9;
        int border = order[k] == cur ? CLR_WHITE : can_afford(ds->kind) ? CLR_INDIGO : CLR_ORANGE;
        icon_slot(x, 2, DES[ds->kind].icon, border, k + 1 + k0);
    }
    if (!norder && cur_need < 0) {
        font(FONT_SMALL);
        print(tool >= 0 ? "click the map to mark work" : "nothing planned. pick a tool below right", 48, 8, CLR_DARK_GREY);
        font(FONT_NORMAL);
    }
}

static void draw_panel(void) {
    rectfill(0, PANY, SCREEN_W, SCREEN_H - PANY, CLR_DARKER_BLUE);
    line(0, PANY, SCREEN_W, PANY, CLR_INDIGO);
    NkPerson *p = ME;
    font(FONT_SMALL);
    // needs + time to danger
    for (int n = 0; n < NKN_COUNT; n++) {
        int x = 2 + (n % 2) * 74, y = PANY + 2 + (n / 2) * 16;
        spr(NEED_ICN[n], x, y);
        float v = p->need[n];
        int c = v > 0.5f ? CLR_MEDIUM_GREEN : v > 0.25f ? CLR_ORANGE : CLR_RED;
        rectfill(x + 17, y + 9, 34, 4, CLR_BROWNISH_BLACK);
        rectfill(x + 17, y + 9, (int)(34 * v), 4, c);
        float rate = n == NKN_COMFORT ? warmth_drain() : p->rate[n];
        float hours = rate > 0 ? v / rate * 4 / 60 : 99;               // real seconds -> game hours
        print(NEED_LABEL[n], x + 17, y + 2, CLR_LIGHT_GREY);
        if (v < 0.5f) print(str("%dh", (int)hours), x + 54, y + 7, v < 0.25f && blink(15) ? CLR_WHITE : c);
    }
    // inventory
    static const int INV_ICN[5] = {NKI_BERRY, NKI_STICK, NKI_STONE, NKI_LEAF, NKI_THIRST};
    int inv[5] = {berries, sticks, stones, leaves, sips};
    for (int k = 0; k < 5; k++) {
        int x = 150 + (k % 3) * 18, y = PANY + 1 + (k / 3) * 16;
        spr(INV_ICN[k], x, y);
        print_outline(str("%d", inv[k]), x + 10, y + 10, inv[k] ? CLR_WHITE : CLR_DARK_GREY, CLR_BROWNISH_BLACK);
    }
    // tool tray
    print("TOOLS", 208, PANY + 2, CLR_INDIGO);
    print(str("day %d %02d:%02d", day, (int)clock_min / 60, (int)clock_min % 60), 246, PANY + 2, night() ? CLR_BLUE : CLR_LIGHT_YELLOW);
    for (int t = 0; t < D_COUNT; t++) {
        int x = tray_x(t);
        if (!tool_known(t)) {
            rectfill(x, TRAYY, 17, 17, CLR_BROWNISH_BLACK); rect(x, TRAYY, 17, 17, CLR_DARKER_GREY);
            print("?", x + 7, TRAYY + 6, CLR_DARKER_GREY);
            continue;
        }
        bool on = tool == t, hot = point_in_box(mouse_x(), mouse_y(), x, TRAYY, 17, 17);
        rectfill(x, TRAYY, 17, 17, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        rect(x, TRAYY, 17, 17, on ? CLR_BLUE : hot ? CLR_INDIGO : CLR_DARKER_GREY);
        spr(DES[t].icon, x + 1, TRAYY + 1);
    }
    // what the settler is doing, over the map's bottom edge
    print_outline(str("%s: %s", p->name, nk_person_doing(0)), 3, PANY - 8, CLR_WHITE, CLR_BROWNISH_BLACK);
    if (speed == 0) print_outline("PAUSED", SCREEN_W - 30, PANY - 8, CLR_ORANGE, CLR_BROWNISH_BLACK);
    else if (!following) print_outline("F: follow", SCREEN_W - 38, PANY - 8, CLR_LIGHT_GREY, CLR_BROWNISH_BLACK);
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BLACK);
    draw_map();
    draw_strip();
    draw_panel();
    int mx = mouse_x(), my = mouse_y();
    static bool moved; if (mx || my) moved = true;
    if (tip && moved && dead_of < 0) {
        font(FONT_SMALL);
        int w = text_width(tip) + 4, x = mid(0, mx + 8, SCREEN_W - w), y = my > 30 ? my - 10 : my + 14;
        rectfill(x, y, w, 8, CLR_BROWNISH_BLACK);
        print(tip, x + 2, y + 1, CLR_LIGHT_YELLOW);
        font(FONT_NORMAL);
    }
    if (dead_of >= 0) {
        static const char *OF[NKN_COUNT] = {"hunger", "thirst", "exhaustion", "cold"};
        EndCard c = endcard(dead_t, 220, 56, 70, CLR_BROWNISH_BLACK, CLR_DARK_RED, CLR_DARK_GREY);
        if (c.settled) {
            print_centered(str("%s died of %s", ME->name, OF[dead_of]), SCREEN_W / 2, c.y + 12, CLR_WHITE);
            font(FONT_SMALL);
            print_centered(str("on day %d, %02d:%02d", day, (int)clock_min / 60, (int)clock_min % 60), SCREEN_W / 2, c.y + 26, CLR_LIGHT_GREY);
            if (blink(20)) print_centered("click or R to wake up again", SCREEN_W / 2, c.y + 40, CLR_DARK_GREY);
            font(FONT_NORMAL);
        }
    }
    if (tool >= 0 && on_map()) cursor_draw_tint(CUR_CROSS, CLR_WHITE);
    else cursor_draw(CUR_ARROW);
}
