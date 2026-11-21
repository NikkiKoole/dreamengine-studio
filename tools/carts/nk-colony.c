/* de:meta
{
  "slug": "nk-colony",
  "title": "NavKit sketch: colony (many people)",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 3 of 4 (docs/design/navkit-ui-sketches.md); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "Modern-RimWorld colony UI at 320x200: how much fits before it becomes a spreadsheet?",
    "detail": "Fourteen colonists on the shared fake world, and the UI is about the colony, not one person. Colonist bar on top (tiny portraits, mood underline, warning dot), an alert stack on the right (click: jump there), build categories as icon tabs at the bottom placing blueprints, drag-select, a selection panel with small tabs (needs / gear / log), and ONE role per colonist instead of a labour grid, set with one click in a small roles table. Roles do fake work: builders build blueprints with wood, cutters chop marked trees, haulers carry logs to the stockpile, cooks keep the meals up. FINDINGS: (1) it fits, just: 14 portraits fill the top bar (16 is the hard limit before scrolling or grouping), alerts take a 78 px column, the map keeps ~280x164 px at 6 px tiles. (2) The build tool row and the selection panel fight for the bottom-left corner, so opening a build tab clears the selection: at 320x200 you get the architect OR the inspector. (3) One role per colonist reads as a roster, not a spreadsheet, at 14 rows x 4 columns; a fifth column would tip it. (4) Roles only mean something when they visibly do work, and the alerts fall out of the economy (no wood, no builders, idle). (5) Played by the maker 2026-11-21: fine.",
    "controls": "Click a portrait or a colonist to select (Shift adds) · drag on the map to box-select · right-click: move the selection · bottom tabs: B build / F furnish / O orders / R roles · drag to place blueprints, right-click or Esc cancels · click an alert to jump there · Space or P pause, 1 2 3 speed · wheel zoom · WASD / middle-drag pan"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-colony — NavKit UI sketch 3: the colony.
//
// Survival has 10-30 movers and they are workers first, people second. RimWorld's modern answer
// is a colonist bar, an alert stack and an architect bar, with the character sheet one click
// away. This cart crams that into 320x200 to find where it breaks. Two NavKit-specific bets
// from ui-redesign.md: ONE role per mover (no 30-checkbox labour grid) and a population-sized
// roster table you change roles in with one click.
//
//   [ colonist bar: 14 tiny portraits                     | wood meals speed ]
//   [ map ....................................  | alerts  ]
//   [ selection panel (needs/gear/log)           |         ]
//   [ B F O R tabs | tool hint                    day/time ]

#define TOPH  18
#define BOTY  182
#define NCOL  14

// ---- roles + jobs -----------------------------------------------------------------------------
enum { R_NONE, R_BUILDER, R_CUTTER, R_HAULER, R_COOK, R_COUNT };
static const char *ROLE_NAME[R_COUNT] = {"none", "builder", "cutter", "hauler", "cook"};
static const int   ROLE_COL[R_COUNT]  = {CLR_DARK_GREY, CLR_ORANGE, CLR_GREEN, CLR_BLUE, CLR_PINK};
static const int   ROLE_ICON[R_COUNT] = {NKI_LIVE, NKI_BUILD, NKI_AXE, NKI_WALK, NKI_HUNGER};
static const char *ROLE_DOES[R_COUNT] = {"only looks after itself", "builds plans, uses wood",
                                         "chops marked trees", "hauls logs to stockpile", "cooks meals at a stove"};

enum { JK_NONE, JK_BUILD, JK_CHOP, JK_PICK, JK_HAUL, JK_COOK, JK_MOVE };
typedef struct { int kind, x, y; } Job;

static int  role[NK_MAXP];
static Job  job[NK_MAXP];
static bool carrying[NK_MAXP];
static char clog[NK_MAXP][4][40]; static int clogn[NK_MAXP];    // per-colonist log, newest last

// ---- colony state -------------------------------------------------------------------------------
static unsigned char bp[NK_H][NK_W];        // blueprint paint
static signed char   claim[NK_H][NK_W];     // which colonist (+1) reserved this cell's job
static unsigned char mark[NK_H][NK_W];      // tree marked for chopping
static unsigned char logs[NK_H][NK_W];      // logs lying on the ground
static int   wood = 5;
static float meals = 10;
#define SPX 21
#define SPY 15                              // stockpile zone, 3 x 2

static int   speed = 1;
static float clock_min = 8 * 60; static int day = 1;
static int   ts = 6, camx = 0, camy = TOPH;

static void addlog(int i, const char *txt) {
    if (clogn[i] == 4) { for (int k = 0; k < 3; k++) memcpy(clog[i][k], clog[i][k + 1], 40); clogn[i] = 3; }
    snprintf(clog[i][clogn[i]++], 40, "%02d:%02d %s", (int)clock_min / 60, (int)clock_min % 60, txt);
}

// ---- tools (architect) --------------------------------------------------------------------------
enum { TAB_BUILD, TAB_FURNISH, TAB_ORDERS, TAB_ROLES, TAB_COUNT };
static const int   TAB_ICON[TAB_COUNT] = {NKI_BUILD, NKI_COMFORT, NKI_AXE, NKI_LIVE};
static const char *TAB_NAME[TAB_COUNT] = {"build (B)", "furnish (F)", "orders (O)", "roles (R)"};
static const char  TAB_KEY[TAB_COUNT]  = {'B', 'F', 'O', 'R'};
enum { TL_NONE, TL_WALL, TL_FLOOR, TL_DOOR, TL_BED, TL_CHAIR, TL_STOVE, TL_CHOP, TL_CANCEL };
static const int TAB_TOOLS[TAB_COUNT][4] = {{TL_WALL, TL_FLOOR, TL_DOOR, 0}, {TL_BED, TL_CHAIR, TL_STOVE, 0}, {TL_CHOP, TL_CANCEL, 0}, {0}};
static const int   TL_PAINT[] = {0, NKP_STONEWALL, NKP_PLANKFLOOR, NKP_DOOR, NKP_BED, NKP_CHAIR, NKP_STOVE, 0, 0};
static const char *TL_NAME[]  = {"", "wall: drag a line", "floor: drag an area", "door: click a wall", "bed", "chair", "stove",
                                 "chop: drag over trees", "cancel: drag over plans"};
static int tab = -1, tl = TL_NONE;
static int cost_of(int p) { return p >= NKP_STOVE && p <= NKP_CHAIR ? 2 : 1; }

// ---- selection ----------------------------------------------------------------------------------
static bool sel[NK_MAXP];
static int  focus = -1;                     // the colonist the panel shows
enum { PT_NEEDS, PT_GEAR, PT_LOG };
static int  ptab = PT_NEEDS;
static bool dragging; static int dmx, dmy;  // box-select / tool drag start (screen)
static int  dcx, dcy;                       // tool drag start (cell)
static bool panning; static int panmx, panmy, pancx, pancy;
static const char *tip;
// tooltips are formatted into their OWN buffer: str() is shared and later calls would overwrite it
static char tipbuf[96];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)

static int nsel(void) { int n = 0; for (int i = 0; i < nk_np; i++) n += sel[i]; return n; }
static void select_only(int i) { for (int k = 0; k < nk_np; k++) sel[k] = false; if (i >= 0) sel[i] = true; focus = i; }

// ---- helpers ------------------------------------------------------------------------------------
static int  fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int  wcx(void) { return fdiv(mouse_x() - camx, ts); }
static int  wcy(void) { return fdiv(mouse_y() - camy, ts); }
static bool shift(void) { return key(340) || key(344); }
static bool on_map(void) { return mouse_y() >= TOPH && mouse_y() < BOTY; }
static int  person_at(int mx, int my) {
    float wx = (mx - camx) / (float)ts, wy = (my - camy) / (float)ts;
    float r = ts < 8 ? 1.0f : 0.7f;
    for (int i = 0; i < nk_np; i++) {
        float dx = nk_people[i].x - wx, dy = nk_people[i].y - 0.2f - wy;
        if (dx > -r && dx < r && dy > -r && dy < r) return i;
    }
    return -1;
}
static void clamp_cam(void) {
    int mw = NK_W * ts, mh = NK_H * ts, vh = BOTY - TOPH;
    camx = mw <= SCREEN_W ? (SCREEN_W - mw) / 2 : mid(SCREEN_W - mw - 20, camx, 20);
    camy = mh <= vh ? TOPH + (vh - mh) / 2 : mid(BOTY - mh - 20, camy, TOPH + 20);
}
static void jump_to(float x, float y) {
    camx = SCREEN_W / 2 - (int)(x * ts); camy = (TOPH + BOTY) / 2 - (int)(y * ts); clamp_cam();
}

// ---- jobs ---------------------------------------------------------------------------------------
static bool nearest(int i, int (*want)(int, int), int *ox, int *oy) {
    int best = 1 << 30, px = (int)nk_people[i].x, py = (int)nk_people[i].y;
    for (int y = 0; y < NK_H; y++)
        for (int x = 0; x < NK_W; x++) {
            if (claim[y][x] || !want(x, y)) continue;
            int d = abs(x - px) + abs(y - py);
            if (d < best) { best = d; *ox = x; *oy = y; }
        }
    return best < (1 << 30);
}
static int want_bp(int x, int y)    { return bp[y][x] && wood >= cost_of(bp[y][x]); }
static int want_chop(int x, int y)  { return mark[y][x] && nk_get(0, x, y, NKL_PLANT) == NKP_TREE; }
static int want_log(int x, int y)   { return logs[y][x] > 0; }
static int want_stove(int x, int y) { return nk_get(0, x, y, NKL_BUILD) == NKP_STOVE; }

static bool give_job(int i, int kind, int x, int y, int mode, float secs, const char *verb, const char *what) {
    if (!nk_person_order(i, mode, x, y, -1, secs, verb, what)) return false;
    job[i] = (Job){kind, x, y};
    if (kind != JK_HAUL && kind != JK_MOVE) claim[y][x] = (signed char)(i + 1);
    return true;
}
static void release(int i) {
    if (job[i].kind && claim[job[i].y][job[i].x] == i + 1) claim[job[i].y][job[i].x] = 0;
    job[i].kind = JK_NONE;
}

static void dispatch(int i) {
    NkPerson *p = &nk_people[i];
    if (job[i].kind || p->ordered || p->state == NKS_USE) return;
    if (p->state == NKS_WALK && p->goal_need >= 0) return;          // off to eat / sleep: let them
    if (p->need[nk_lowest_need(i)] < 0.3f) return;
    int x, y;
    if (carrying[i]) { give_job(i, JK_HAUL, SPX + rnd(3), SPY + rnd(2), NKG_TILE, 0.5f, "dropping off", "stockpile"); return; }
    switch (role[i]) {
    case R_BUILDER: if (nearest(i, want_bp, &x, &y)) give_job(i, JK_BUILD, x, y, NKG_NEXT, 2.5f, "building", NK_PAINT[bp[y][x]].name); break;
    case R_CUTTER:  if (nearest(i, want_chop, &x, &y)) give_job(i, JK_CHOP, x, y, NKG_NEXT, 4, "chopping", "tree"); break;
    case R_HAULER:  if (nearest(i, want_log, &x, &y)) give_job(i, JK_PICK, x, y, NKG_TILE, 0.6f, "picking up", "log"); break;
    case R_COOK:    if (meals < 3 * nk_np && nearest(i, want_stove, &x, &y)) give_job(i, JK_COOK, x, y, NKG_TILE, 5, "cooking", "stove"); break;
    }
}

static void finish(int i) {
    Job j = job[i];
    switch (j.kind) {
    case JK_BUILD:
        if (bp[j.y][j.x] && wood >= cost_of(bp[j.y][j.x])) {
            wood -= cost_of(bp[j.y][j.x]);
            addlog(i, str("built a %s", NK_PAINT[bp[j.y][j.x]].name));
            nk_put(0, j.x, j.y, bp[j.y][j.x]); bp[j.y][j.x] = 0;
        }
        break;
    case JK_CHOP:
        if (nk_get(0, j.x, j.y, NKL_PLANT) == NKP_TREE) {
            nk_set(0, j.x, j.y, NKL_PLANT, NKP_NONE); mark[j.y][j.x] = 0; logs[j.y][j.x]++;
            addlog(i, "chopped a tree");
        }
        break;
    case JK_PICK: if (logs[j.y][j.x]) { logs[j.y][j.x]--; carrying[i] = true; addlog(i, "picked up a log"); } break;
    case JK_HAUL: if (carrying[i]) { carrying[i] = false; wood++; addlog(i, "hauled a log in"); } break;
    case JK_COOK: meals += 4; addlog(i, "cooked 4 meals"); break;
    }
    release(i);
}

static void tick_jobs(void) {
    for (int i = 0; i < nk_np; i++) {
        NkPerson *p = &nk_people[i];
        if (job[i].kind && p->finished) { p->finished = 0; finish(i); }
        else if (job[i].kind && !p->ordered) release(i);   // path blocked or cancelled
        dispatch(i);
    }
}

// ---- alerts -------------------------------------------------------------------------------------
typedef struct { char txt[32]; const char *why; int col, who; float x, y; } Alert;
static Alert al[8]; static int nal;
static void alert(int col, int who, float x, float y, const char *why, const char *txt) {
    if (nal == 8) return;
    Alert *a = &al[nal++];
    snprintf(a->txt, 32, "%s", txt); a->why = why; a->col = col; a->who = who; a->x = x; a->y = y;
}
static void build_alerts(void) {
    nal = 0;
    static const char *BAD[NKN_COUNT] = {"starving", "parched", "exhausted", "miserable"};
    for (int i = 0; i < nk_np; i++) {
        int low = nk_lowest_need(i);
        if (nk_people[i].need[low] < 0.12f)
            alert(CLR_RED, i, nk_people[i].x, nk_people[i].y, "a need is nearly empty", str("%s %s", nk_people[i].name, BAD[low]));
    }
    if (meals < 1) alert(CLR_RED, -1, SPX, SPY, "nobody can eat: assign a cook", "Out of meals");
    int nbp = 0, bx = 0, by = 0, nmark = 0, mx = 0, my = 0, nlog = 0, lx = 0, ly = 0;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        if (bp[y][x]) { nbp++; bx = x; by = y; }
        if (want_chop(x, y)) { nmark++; mx = x; my = y; }
        if (logs[y][x]) { nlog += logs[y][x]; lx = x; ly = y; }
    }
    int has[R_COUNT] = {0};
    for (int i = 0; i < nk_np; i++) has[role[i]]++;
    if (nbp && wood == 0) alert(CLR_ORANGE, -1, bx, by, "blueprints wait for wood: chop + haul", "No wood");
    if (nbp && !has[R_BUILDER]) alert(CLR_ORANGE, -1, bx, by, "nobody has the builder role", "No builders");
    if (nmark && !has[R_CUTTER]) alert(CLR_ORANGE, -1, mx, my, "nobody has the cutter role", "No cutters");
    if (nlog > 2 && !has[R_HAULER]) alert(CLR_ORANGE, -1, lx, ly, "logs lie around: assign a hauler", str("%d loose logs", nlog));
    int beds = 0;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) beds += nk_get(0, x, y, NKL_BUILD) == NKP_BED;
    if (beds < nk_np) alert(CLR_YELLOW, -1, 16, 8, "colonists share or sleep on the floor", str("Beds %d / %d", beds, nk_np));
    int idle = 0, first = -1;
    for (int i = 0; i < nk_np; i++)
        if (!job[i].kind && !nk_people[i].ordered && nk_people[i].goal_need < 0 && role[i] != R_NONE) { idle++; if (first < 0) first = i; }
    if (idle > 2) alert(CLR_YELLOW, first, nk_people[first].x, nk_people[first].y, "they have a role but no work for it", str("%d idle", idle));
}

// ---- placing plans ------------------------------------------------------------------------------
static bool plan_ok(int t, int x, int y) {
    if (!nk_in(x, y)) return false;
    int g = nk_get(0, x, y, NKL_GROUND), b = nk_get(0, x, y, NKL_BUILD), pl = nk_get(0, x, y, NKL_PLANT);
    if (t == TL_CHOP) return pl == NKP_TREE;
    if (t == TL_CANCEL) return bp[y][x] || mark[y][x];
    if (g == NKP_WATER || pl == NKP_TREE) return false;
    if (t == TL_DOOR) return b == NKP_STONEWALL || b == NKP_WOODWALL || b == NKP_BRICKWALL || bp[y][x] == NKP_STONEWALL;
    if (t == TL_WALL || t == TL_FLOOR) return b == NKP_NONE || (t == TL_WALL && b == NKP_PLANKFLOOR);
    return b == NKP_NONE || b == NKP_PLANKFLOOR || b == NKP_STONEFLOOR;
}
typedef void (*CellFn)(int x, int y);
static void walk_plan(int x1, int y1, CellFn fn) {
    if (tl == TL_WALL) {
        bool h = abs(x1 - dcx) >= abs(y1 - dcy);
        int a = h ? dcx : dcy, b = h ? x1 : y1, s = a < b ? 1 : -1;
        for (int k = a;; k += s) { fn(h ? k : dcx, h ? dcy : k); if (k == b) break; }
    } else if (tl == TL_FLOOR || tl == TL_CHOP || tl == TL_CANCEL) {
        for (int y = min(dcy, y1); y <= max(dcy, y1); y++)
            for (int x = min(dcx, x1); x <= max(dcx, x1); x++) fn(x, y);
    } else fn(x1, y1);
}
static void commit_cell(int x, int y) {
    if (!plan_ok(tl, x, y)) return;
    if (tl == TL_CHOP) mark[y][x] = 1;
    else if (tl == TL_CANCEL) { bp[y][x] = 0; mark[y][x] = 0; }
    else bp[y][x] = (unsigned char)TL_PAINT[tl];
}
static void ghost_cell(int x, int y) {
    int sx = camx + x * ts, sy = camy + y * ts;
    if (!plan_ok(tl, x, y)) { if (tl != TL_CHOP && tl != TL_CANCEL) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, ts, ts, CLR_RED); fillp_reset(); } return; }
    rect(sx, sy, ts, ts, tl == TL_CANCEL ? CLR_RED : tl == TL_CHOP ? CLR_ORANGE : CLR_BLUE);
}
static int plan_count; static void count_cell(int x, int y) { if (plan_ok(tl, x, y)) plan_count++; }

// ---- init ---------------------------------------------------------------------------------------
void init(void) {
    colorkey(0);
    nk_world_default(NCOL);
    static const int START_ROLE[NCOL] = {R_BUILDER, R_CUTTER, R_HAULER, R_COOK, R_BUILDER, R_CUTTER, R_HAULER,
                                         R_NONE, R_CUTTER, R_BUILDER, R_HAULER, R_COOK, R_NONE, R_NONE};
    for (int i = 0; i < nk_np; i++) { role[i] = START_ROLE[i]; addlog(i, "arrived"); }
    // something to do from frame one: a hut planned east of the house, trees marked to the south
    for (int x = 25; x <= 30; x++) { bp[4][x] = NKP_WOODWALL; bp[8][x] = NKP_WOODWALL; }
    for (int y = 5; y <= 7; y++) { bp[y][25] = NKP_WOODWALL; bp[y][30] = NKP_WOODWALL; }
    bp[8][27] = NKP_DOOR;
    for (int y = 19; y < NK_H; y++) for (int x = 0; x < 22; x++) if (nk_get(0, x, y, NKL_PLANT) == NKP_TREE) mark[y][x] = 1;
    clamp_cam();
}

// ---- update -------------------------------------------------------------------------------------
static void set_tab(int t) {
    if (tab == t || t < 0) { tab = -1; tl = TL_NONE; return; }
    tab = t; tl = TAB_TOOLS[t][0] ? TAB_TOOLS[t][0] : TL_NONE;
    if (t != TAB_ROLES) select_only(-1);      // the architect and the inspector share the corner
}
static int portrait_x(int i) { return 2 + i * 18; }
static int alert_y(int k) { return TOPH + 3 + k * 11; }
#define ALX (SCREEN_W - 80)
static int tool_x(int k) { return 2 + k * 24; }
#define TOOLY (BOTY - 21)
#define PANX 2
#define PANW 152
#define PANH 62
#define PANY (BOTY - PANH - 2)
static int speed_x(int s) { return 278 + s * 10; }
// roles table geometry
#define RTX 22
#define RTY (TOPH + 4)
#define RTW 276
static int rt_row(int i) { return RTY + 20 + i * 9; }

void update(void) {
    float d = dt() * (speed == 3 ? 4 : speed);
    int mx = mouse_x(), my = mouse_y();
    bool click = mouse_pressed(MOUSE_LEFT), rclick = mouse_pressed(MOUSE_RIGHT);
    tip = NULL;

    clock_min += d * 10;
    if (clock_min >= 24 * 60) { clock_min -= 24 * 60; day++; }
    meals -= nk_np * 0.004f * d;
    if (meals < 0) meals = 0;
    nk_people_update(d);
    if (speed) tick_jobs();
    build_alerts();

    // keys
    if (keyp(KEY_SPACE) || keyp('P')) speed = speed ? 0 : 1;
    for (int s = 1; s <= 3; s++) if (keyp('0' + s)) speed = s;
    for (int t = 0; t < TAB_COUNT; t++) if (keyp(TAB_KEY[t])) set_tab(t);
    if (keyp(KEY_ESCAPE)) { if (tab >= 0) set_tab(-1); else select_only(-1); dragging = false; }
    int pan = (int)(200 * dt());
    if (key('A') || key(KEY_LEFT))  camx += pan;
    if (key('D') || key(KEY_RIGHT)) camx -= pan;
    if (key('W') || key(KEY_UP))    camy += pan;
    if (key('S') || key(KEY_DOWN))  camy -= pan;
    if (mouse_wheel() != 0 && on_map()) {
        static const int Z[] = {4, 6, 8, 12};
        int k = 0; while (k < 3 && Z[k] < ts) k++;
        k = mid(0, k + (mouse_wheel() > 0 ? 1 : -1), 3);
        float wx = (mx - camx) / (float)ts, wy = (my - camy) / (float)ts;
        ts = Z[k]; camx = mx - (int)(wx * ts); camy = my - (int)(wy * ts);
    }
    clamp_cam();
    if (!panning && on_map() && mouse_pressed(MOUSE_MIDDLE)) { panning = true; panmx = mx; panmy = my; pancx = camx; pancy = camy; }
    if (panning) { camx = pancx + mx - panmx; camy = pancy + my - panmy; clamp_cam(); if (!mouse_down(MOUSE_MIDDLE)) panning = false; return; }

    // ---- colonist bar
    for (int i = 0; i < nk_np; i++)
        if (point_in_box(mx, my, portrait_x(i), 1, 16, 16)) {
            TIP("%s, %s: %s", nk_people[i].name, ROLE_NAME[role[i]], nk_person_doing(i));
            if (click) {
                if (shift()) { sel[i] = !sel[i]; focus = sel[i] ? i : focus; }
                else { if (sel[i] && nsel() == 1) jump_to(nk_people[i].x, nk_people[i].y); select_only(i); }
                if (tab != TAB_ROLES) { tab = -1; tl = TL_NONE; }
                return;
            }
        }
    for (int s = 0; s < 4; s++)
        if (point_in_box(mx, my, speed_x(s), 9, 9, 8)) { tip = (const char *[]){"pause (Space)", "normal (1)", "fast (2)", "fastest (3)"}[s]; if (click) { speed = s; return; } }

    // ---- bottom tabs + tool row
    for (int t = 0; t < TAB_COUNT; t++)
        if (point_in_box(mx, my, 2 + t * 20, BOTY + 1, 18, 16)) { tip = TAB_NAME[t]; if (click) { set_tab(t); return; } }
    if (tab >= 0 && tab != TAB_ROLES)
        for (int k = 0; TAB_TOOLS[tab][k]; k++)
            if (point_in_box(mx, my, tool_x(k), TOOLY, 22, 19)) {
                int t = TAB_TOOLS[tab][k];
                tip = t >= TL_BED && t <= TL_STOVE ? str("%s: 2 wood", TL_NAME[t]) : TL_NAME[t];
                if (click) { tl = t; return; }
            }

    // ---- roles table (modal-ish: covers the map)
    if (tab == TAB_ROLES) {
        for (int i = 0; i < nk_np; i++) {
            int y = rt_row(i);
            if (point_in_box(mx, my, RTX + 74, y, 40, 9)) {
                TIP("%s: %s. click: next role, right-click: previous", ROLE_NAME[role[i]], ROLE_DOES[role[i]]);
                if (click || rclick) {
                    if (carrying[i]) { carrying[i] = false; logs[(int)nk_people[i].y][(int)nk_people[i].x]++; }
                    release(i); nk_person_stop(i);
                    role[i] = (role[i] + (click ? 1 : R_COUNT - 1)) % R_COUNT;
                    addlog(i, str("became a %s", ROLE_NAME[role[i]]));
                    return;
                }
            } else if (point_in_box(mx, my, RTX + 2, y, 70, 9)) {
                tip = "click: select and jump there";
                if (click) { select_only(i); jump_to(nk_people[i].x, nk_people[i].y); set_tab(-1); return; }
            }
        }
        if (click && !point_in_box(mx, my, RTX, RTY, RTW, rt_row(nk_np) - RTY + 14) && my < BOTY) set_tab(-1);
        return;
    }

    // ---- alerts
    for (int k = 0; k < nal; k++)
        if (point_in_box(mx, my, ALX, alert_y(k), 78, 10)) {
            tip = al[k].why;
            if (click) { jump_to(al[k].x, al[k].y); if (al[k].who >= 0) select_only(al[k].who); return; }
        }

    // ---- selection panel
    if (nsel() == 1 && focus >= 0 && point_in_box(mx, my, PANX, PANY, PANW, PANH)) {
        for (int t = 0; t < 3; t++) if (point_in_box(mx, my, PANX + 2 + t * 34, PANY + 19, 32, 9) && click) { ptab = t; return; }
        if (point_in_box(mx, my, PANX + 20, PANY + 9, 50, 8)) {
            tip = "role: click to change";
            if (click) { release(focus); nk_person_stop(focus); role[focus] = (role[focus] + 1) % R_COUNT; addlog(focus, str("became a %s", ROLE_NAME[role[focus]])); }
        }
        if (click) return;
    }

    // ---- the map
    if (!on_map()) return;
    int cx = wcx(), cy = wcy();
    if (tl != TL_NONE) {
        if (rclick) { tl = TL_NONE; tab = -1; dragging = false; return; }
        if (click) { dragging = true; dcx = cx; dcy = cy; }
        if (dragging && !mouse_down(MOUSE_LEFT)) {
            int need = 0;
            if (tl >= TL_WALL && tl <= TL_STOVE) { plan_count = 0; walk_plan(cx, cy, count_cell); need = plan_count; }
            walk_plan(cx, cy, commit_cell);
            (void)need;
            dragging = false;
        }
        return;
    }
    // right-click: move the selection there (a light "draft")
    if (rclick && nsel()) {
        static const int OFF[9][2] = {{0, 0}, {1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
        int k = 0;
        for (int i = 0; i < nk_np; i++) {
            if (!sel[i]) continue;
            int tx = cx + OFF[k % 9][0] * (1 + k / 9), ty = cy + OFF[k % 9][1] * (1 + k / 9); k++;
            release(i);
            if (nk_person_order(i, NKG_TILE, tx, ty, -1, 8, "standing by", "spot")) job[i] = (Job){JK_MOVE, tx, ty};
        }
        return;
    }
    if (click) { dragging = true; dmx = mx; dmy = my; }
    if (dragging && !mouse_down(MOUSE_LEFT)) {
        dragging = false;
        if (abs(mx - dmx) + abs(my - dmy) < 4) {           // a click: one colonist (or nobody)
            int who = person_at(mx, my);
            if (shift() && who >= 0) { sel[who] = !sel[who]; focus = who; }
            else select_only(who);
        } else {                                            // a box
            if (!shift()) select_only(-1);
            int x0 = min(dmx, mx), x1 = max(dmx, mx), y0 = min(dmy, my), y1 = max(dmy, my);
            for (int i = 0; i < nk_np; i++) {
                int px = camx + (int)(nk_people[i].x * ts), py = camy + (int)(nk_people[i].y * ts);
                if (px >= x0 && px <= x1 && py >= y0 && py <= y1) { sel[i] = true; focus = i; }
            }
        }
    }
}

// ---- draw ---------------------------------------------------------------------------------------
static void draw_world(void) {
    clip(0, TOPH, SCREEN_W, BOTY - TOPH);
    nk_draw_level(0, camx, camy, ts);
    // stockpile zone + its contents
    int sx = camx + SPX * ts, sy = camy + SPY * ts;
    fillp(FILL_DIAG, -1); rectfill(sx, sy, 3 * ts, 2 * ts, CLR_YELLOW); fillp_reset();
    rect(sx, sy, 3 * ts, 2 * ts, CLR_YELLOW);
    for (int k = 0; k < min(wood, 12); k++) rectfill(sx + 1 + (k % 6) * ts / 2, sy + 1 + (k / 6) * ts, ts / 2 - 1, ts / 2, CLR_BROWN);
    // logs, blueprints, chop marks
    for (int y = 0; y < NK_H; y++)
        for (int x = 0; x < NK_W; x++) {
            int px = camx + x * ts, py = camy + y * ts;
            if (logs[y][x]) { rectfill(px + 1, py + ts / 2, ts - 2, ts / 3 + 1, CLR_BROWN); pset(px + 1, py + ts / 2, CLR_LIGHT_YELLOW); }
            if (bp[y][x]) {
                fillp(FILL_CHECKER, -1); rectfill(px, py, ts, ts, NK_PAINT[bp[y][x]].col); fillp_reset();
                rect(px, py, ts, ts, claim[y][x] ? CLR_WHITE : CLR_BLUE);
            }
            if (mark[y][x] && nk_get(0, x, y, NKL_PLANT) == NKP_TREE) {
                line(px, py, px + 2, py + 2, CLR_RED); line(px + 2, py, px, py + 2, CLR_RED);
            }
        }
    for (int i = 0; i < nk_np; i++) {
        nk_person_draw(i, camx, camy, ts);
        int px = camx + (int)(nk_people[i].x * ts), py = camy + (int)(nk_people[i].y * ts);
        if (carrying[i]) rectfill(px - 2, py - ts - 1, 5, 2, CLR_BROWN);
        if (sel[i]) {   // corner brackets
            int r = ts / 2 + 2, c = CLR_WHITE;
            line(px - r, py - r - 1, px - r + 2, py - r - 1, c); line(px - r, py - r - 1, px - r, py - r + 1, c);
            line(px + r, py - r - 1, px + r - 2, py - r - 1, c); line(px + r, py - r - 1, px + r, py - r + 1, c);
            line(px - r, py + r - 1, px - r + 2, py + r - 1, c); line(px - r, py + r - 1, px - r, py + r - 3, c);
            line(px + r, py + r - 1, px + r - 2, py + r - 1, c); line(px + r, py + r - 1, px + r, py + r - 3, c);
        }
    }
    // tool ghost / drag box
    int mx = mouse_x(), my = mouse_y();
    if (tl != TL_NONE && on_map()) {
        if (dragging) walk_plan(wcx(), wcy(), ghost_cell);
        else { dcx = wcx(); dcy = wcy(); ghost_cell(dcx, dcy); }
        if (dragging && tl >= TL_WALL && tl <= TL_STOVE) {
            plan_count = 0; walk_plan(wcx(), wcy(), count_cell);
            int w = plan_count * cost_of(TL_PAINT[tl]);
            font(FONT_SMALL);
            print_outline(str("%d wood", w), mx + 8, my - 8, w > wood ? CLR_ORANGE : CLR_LIGHT_YELLOW, CLR_BROWNISH_BLACK);
            font(FONT_NORMAL);
        }
    } else if (dragging && abs(mx - dmx) + abs(my - dmy) >= 4) {
        rect(min(dmx, mx), min(dmy, my), abs(mx - dmx) + 1, abs(my - dmy) + 1, CLR_WHITE);
    }
    clip(0, 0, 0, 0);
}

static void draw_topbar(void) {
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    line(0, TOPH - 1, SCREEN_W, TOPH - 1, CLR_BROWNISH_BLACK);
    int mx = mouse_x(), my = mouse_y();
    for (int i = 0; i < nk_np; i++) {
        int x = portrait_x(i);
        nk_draw_face(i, x + 1, 1, 14);
        rectfill(x + 1, 15, 14, 2, nk_mood_col(nk_mood(i)));                  // mood underline
        if (sel[i]) rect(x, 0, 16, 18, CLR_WHITE);
        else if (point_in_box(mx, my, x, 1, 16, 16)) rect(x, 0, 16, 18, CLR_INDIGO);
        int low = nk_lowest_need(i);
        if (nk_people[i].need[low] < 0.12f) { circfill(x + 13, 3, 2, CLR_RED); circ(x + 13, 3, 2, CLR_BROWNISH_BLACK); }
        else if (carrying[i]) rectfill(x + 11, 2, 4, 2, CLR_BROWN);
    }
    // resources + speed
    font(FONT_SMALL);
    rectfill(256, 3, 6, 3, CLR_BROWN); pset(256, 3, CLR_LIGHT_YELLOW);
    print(str("%d", wood), 264, 2, CLR_WHITE);
    circfill(285, 4, 2, CLR_ORANGE); rectfill(282, 4, 7, 2, CLR_BROWN);
    print(str("%d", (int)meals), 291, 2, meals < 1 ? CLR_RED : CLR_WHITE);
    font(FONT_NORMAL);
    for (int s = 0; s < 4; s++) {
        int x = speed_x(s), on = s == speed, c = on ? CLR_WHITE : CLR_DARK_GREY;
        rectfill(x, 9, 9, 8, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        if (s == 0) { rectfill(x + 2, 11, 1, 4, c); rectfill(x + 5, 11, 1, 4, c); }
        else for (int k = 0; k < s; k++) { int bx = x + 1 + k * 2 + (3 - s); trifill(bx, 10, bx, 15, bx + 2, 12, c); }
    }
    font(FONT_TINY);
    print("SPD", 262, 11, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

static void draw_alerts(void) {
    font(FONT_SMALL);
    for (int k = 0; k < nal; k++) {
        int y = alert_y(k);
        bool hot = point_in_box(mouse_x(), mouse_y(), ALX, y, 78, 10);
        rectfill(ALX, y, 78, 10, hot ? CLR_DARK_BLUE : CLR_DARKER_BLUE);
        rectfill(ALX, y, 2, 10, al[k].col);
        print(al[k].txt, ALX + 4, y + 2, al[k].col == CLR_RED && blink(20) ? CLR_WHITE : al[k].col);
    }
    font(FONT_NORMAL);
}

static void need_bar(int x, int y, int w, float v) {
    rectfill(x, y, w, 4, CLR_BROWNISH_BLACK);
    rectfill(x, y, (int)(w * v), 4, v > 0.6f ? CLR_MEDIUM_GREEN : v > 0.3f ? CLR_ORANGE : CLR_RED);
}

static void draw_panel(void) {
    int n = nsel();
    if (!n || tab >= 0) return;
    rectfill(PANX, PANY, PANW, PANH, CLR_DARKER_BLUE);
    rect(PANX, PANY, PANW, PANH, CLR_INDIGO);
    if (n > 1) {
        font(FONT_SMALL);
        print(str("%d colonists", n), PANX + 3, PANY + 3, CLR_WHITE);
        int k = 0, cnt[R_COUNT] = {0};
        for (int i = 0; i < nk_np; i++) if (sel[i]) { nk_draw_face(i, PANX + 3 + (k % 9) * 16, PANY + 12 + (k / 9) * 16, 14); k++; cnt[role[i]]++; }
        int x = PANX + 3;
        font(FONT_TINY);
        for (int r = 0; r < R_COUNT; r++) if (cnt[r]) x = print(str("%d %s ", cnt[r], ROLE_NAME[r]), x, PANY + 46, ROLE_COL[r]);
        font(FONT_SMALL);
        print("right-click: move them", PANX + 3, PANY + 54, CLR_DARK_GREY);
        font(FONT_NORMAL);
        return;
    }
    int i = focus;
    if (i < 0) return;
    NkPerson *p = &nk_people[i];
    nk_draw_face(i, PANX + 2, PANY + 2, 16);
    font(FONT_SMALL);
    print(p->name, PANX + 21, PANY + 2, CLR_WHITE);
    print(ROLE_NAME[role[i]], PANX + 21, PANY + 10, ROLE_COL[role[i]]);
    print(nk_person_doing(i), PANX + 62, PANY + 10, CLR_LIGHT_GREY);
    need_bar(PANX + 62, PANY + 3, 50, nk_mood(i));
    print("mood", PANX + 116, PANY + 2, CLR_DARK_GREY);
    static const char *PT[3] = {"needs", "gear", "log"};
    for (int t = 0; t < 3; t++) {
        int x = PANX + 2 + t * 34;
        rectfill(x, PANY + 19, 32, 9, t == ptab ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        print(PT[t], x + 4, PANY + 21, t == ptab ? CLR_WHITE : CLR_DARK_GREY);
    }
    line(PANX + 1, PANY + 28, PANX + PANW - 2, PANY + 28, CLR_DARK_BLUE);
    int cy = PANY + 31;
    if (ptab == PT_NEEDS) {
        for (int k = 0; k < NKN_COUNT; k++) {
            int x = PANX + 4 + (k % 2) * 74, y = cy + (k / 2) * 14;
            print(NK_NEED_NAME[k], x, y, CLR_LIGHT_GREY);
            need_bar(x, y + 7, 66, p->need[k]);
        }
    } else if (ptab == PT_GEAR) {
        spr(ROLE_ICON[role[i]], PANX + 4, cy);
        print(ROLE_DOES[role[i]], PANX + 22, cy + 2, CLR_LIGHT_GREY);
        print(carrying[i] ? "carrying: 1 log" : "carrying: nothing", PANX + 22, cy + 12, carrying[i] ? CLR_LIGHT_YELLOW : CLR_DARK_GREY);
        print("(gear is fake in this sketch)", PANX + 4, cy + 22, CLR_DARKER_GREY);
    } else {
        font(FONT_TINY);
        for (int k = 0; k < clogn[i]; k++) print(clog[i][k], PANX + 4, cy + k * 7, k == clogn[i] - 1 ? CLR_WHITE : CLR_LIGHT_GREY);
    }
    font(FONT_NORMAL);
}

static void draw_roles(void) {
    if (tab != TAB_ROLES) return;
    int h = rt_row(nk_np) - RTY + 12;
    rectfill(RTX + 3, RTY + 3, RTW, h, CLR_BROWNISH_BLACK);
    rectfill(RTX, RTY, RTW, h, CLR_DARKER_BLUE);
    rect(RTX, RTY, RTW, h, CLR_INDIGO);
    font(FONT_SMALL);
    print("ROLES", RTX + 4, RTY + 3, CLR_ORANGE);
    print("one role each. click a role to change it", RTX + 36, RTY + 3, CLR_DARK_GREY);
    print("name", RTX + 14, RTY + 12, CLR_INDIGO); print("role", RTX + 76, RTY + 12, CLR_INDIGO);
    print("mood", RTX + 120, RTY + 12, CLR_INDIGO); print("doing", RTX + 158, RTY + 12, CLR_INDIGO);
    int mx = mouse_x(), my = mouse_y();
    for (int i = 0; i < nk_np; i++) {
        int y = rt_row(i);
        if (point_in_box(mx, my, RTX + 1, y, RTW - 2, 9)) rectfill(RTX + 1, y, RTW - 2, 9, CLR_DARK_BLUE);
        nk_draw_face(i, RTX + 3, y, 8);
        print(nk_people[i].name, RTX + 14, y + 2, sel[i] ? CLR_WHITE : CLR_LIGHT_GREY);
        bool hot = point_in_box(mx, my, RTX + 74, y, 40, 9);
        rectfill(RTX + 74, y + 1, 40, 7, hot ? ROLE_COL[role[i]] : CLR_BROWNISH_BLACK);
        print(ROLE_NAME[role[i]], RTX + 77, y + 2, hot ? CLR_BROWNISH_BLACK : ROLE_COL[role[i]]);
        need_bar(RTX + 120, y + 3, 32, nk_mood(i));
        const char *dd = nk_person_doing(i);
        char buf[28]; snprintf(buf, sizeof buf, "%s", dd);
        print(buf, RTX + 158, y + 2, CLR_LIGHT_GREY);
    }
    int cnt[R_COUNT] = {0};
    for (int i = 0; i < nk_np; i++) cnt[role[i]]++;
    int x = RTX + 4;
    for (int r = 0; r < R_COUNT; r++) x = print(str("%s %d   ", ROLE_NAME[r], cnt[r]), x, rt_row(nk_np) + 2, ROLE_COL[r]);
    font(FONT_NORMAL);
}

static void draw_bottom(void) {
    rectfill(0, BOTY, SCREEN_W, SCREEN_H - BOTY, CLR_DARKER_BLUE);
    line(0, BOTY, SCREEN_W, BOTY, CLR_INDIGO);
    int mx = mouse_x(), my = mouse_y();
    for (int t = 0; t < TAB_COUNT; t++) {
        int x = 2 + t * 20; bool on = tab == t, hot = point_in_box(mx, my, x, BOTY + 1, 18, 16);
        rectfill(x, BOTY + 1, 18, 16, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        rect(x, BOTY + 1, 18, 16, on ? CLR_BLUE : hot ? CLR_INDIGO : CLR_DARKER_GREY);
        spr(TAB_ICON[t], x + 1, BOTY + 1);
    }
    if (tab >= 0 && tab != TAB_ROLES) {
        rectfill(0, TOOLY - 2, 2 + 4 * 24, 23, CLR_DARKER_BLUE);
        for (int k = 0; TAB_TOOLS[tab][k]; k++) {
            int t = TAB_TOOLS[tab][k], x = tool_x(k); bool on = tl == t;
            rectfill(x, TOOLY, 22, 19, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
            rect(x, TOOLY, 22, 19, on ? CLR_BLUE : CLR_DARKER_GREY);
            if (TL_PAINT[t]) nk_draw_paint(TL_PAINT[t], x + 4, TOOLY + 3, 14, 1, 1);
            else spr(t == TL_CHOP ? NKI_AXE : NKI_ERASER, x + 3, TOOLY + 2);
        }
    }
    font(FONT_SMALL);
    const char *h = tl ? TL_NAME[tl] : nsel() ? "right-click the map: move selected" : "drag: box-select   click: one";
    print(h, 86, BOTY + 6, tl ? CLR_LIGHT_YELLOW : CLR_DARK_GREY);
    print(str("day %d  %02d:%02d", day, (int)clock_min / 60, (int)clock_min % 60), SCREEN_W - 62, BOTY + 6, speed ? CLR_WHITE : CLR_ORANGE);
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    draw_world();
    draw_topbar();
    if (tab != TAB_ROLES) draw_alerts();
    draw_panel();
    draw_roles();
    draw_bottom();
    int mx = mouse_x(), my = mouse_y();
    static bool moved; if (mx || my) moved = true;
    if (tip && moved) {
        font(FONT_SMALL);
        int w = text_width(tip) + 4, x = mid(0, mx + 8, SCREEN_W - w), y = my > TOPH + 12 ? my - 10 : my + 12;
        rectfill(x, y, w, 8, CLR_BROWNISH_BLACK);
        print(tip, x + 2, y + 1, CLR_LIGHT_YELLOW);
        font(FONT_NORMAL);
    }
    if (panning) cursor_draw(CUR_MOVE);
    else if (tl != TL_NONE && on_map()) cursor_draw_tint(CUR_CROSS, tl == TL_CANCEL ? CLR_RED : CLR_WHITE);
    else cursor_draw(CUR_ARROW);
}
